#include <stdio.h>
#include <stdint.h>
#include "auto/auto.h"
#include "manual/manual.h"

static unsigned total, failed;
#define CHECK(name, condition) do { \
    ++total; \
    if (condition) printf("PASS %s\n", name); \
    else { ++failed; printf("FAIL %s\n", name); } \
} while (0)

static void sample_all(sensor_sample_t s[SENSOR_COUNT], uint32_t now,
                       uint32_t left, uint32_t center, uint32_t right)
{
    uint32_t distances[] = {left, center, right};
    for (unsigned i = 0; i < SENSOR_COUNT; ++i)
        s[i] = (sensor_sample_t){distances[i], now, SAMPLE_VALID, 0, 1};
}
static void test_auto(void)
{
    sensor_sample_t s[SENSOR_COUNT];
    auto_control_t a = {0};
    sample_all(s, 90, 50, 50, 50);
    auto_update_drive_state(&a, s, 100, 0);
    CHECK("A01 boot STOP", a.state == DRIVE_STOP);
    auto_update_drive_state(&a, s, 100, 1);
    CHECK("A02 start enters CHECK", a.state == DRIVE_CHECK);
    auto_update_drive_state(&a, s, 110, 0);
    CHECK("A03 old samples cannot resume", a.state == DRIVE_CHECK);
    sample_all(s, 120, 11, 26, 11);
    auto_update_drive_state(&a, s, 121, 0);
    CHECK("A04 clear distances resume FORWARD", a.state == DRIVE_FORWARD);
    sample_all(s, 130, 40, 25, 30);
    auto_update_drive_state(&a, s, 131, 0);
    CHECK("A05 front 25 cm enters CHECK", a.state == DRIVE_CHECK);
    sample_all(s, 140, 40, 25, 30);
    auto_update_drive_state(&a, s, 141, 0);
    CHECK("A06 wider left chosen", a.state == DRIVE_LEFT && a.turn_direction == DRIVE_LEFT);
    auto_update_drive_state(&a, s, 440, 0);
    CHECK("A07 turn persists at 299 ms", a.state == DRIVE_LEFT);
    auto_update_drive_state(&a, s, 441, 0);
    CHECK("A08 turn ends at 300 ms", a.state == DRIVE_CHECK);
    sample_all(s, 450, 20, 24, 50);
    auto_update_drive_state(&a, s, 451, 0);
    CHECK("A09 retained direction despite wider right", a.state == DRIVE_LEFT);
    auto_update_drive_state(&a, s, 751, 0);
    sample_all(s, 760, 20, 26, 20);
    auto_update_drive_state(&a, s, 761, 0);
    CHECK("A10 clear path resets turn direction", a.state == DRIVE_FORWARD && a.turn_direction == DRIVE_STOP);
    sample_all(s, 770, 10, 50, 40);
    auto_update_drive_state(&a, s, 771, 0);
    CHECK("A11 left 10 cm enters CHECK", a.state == DRIVE_CHECK);
    a.state = DRIVE_FORWARD;
    sample_all(s, 780, 40, 50, 10);
    auto_update_drive_state(&a, s, 781, 0);
    CHECK("A12 right 10 cm enters CHECK", a.state == DRIVE_CHECK);
    a.state = DRIVE_FORWARD;
    sample_all(s, 790, 50, 50, 50);
    auto_update_drive_state(&a, s, 1141, 0);
    CHECK("A13 stale samples stop forward", a.state == DRIVE_CHECK);
    sensor_sample_t n = {0, 1200, SAMPLE_NO_ECHO, 3, 1};
    CHECK("A14 qualified no echo uses 401 cm", sensor_get_valid_distance_cm(&n, 1201) == 401);
    n.has_valid_measurement = 0;
    CHECK("A15 no prior valid sample rejected", sensor_get_valid_distance_cm(&n, 1201) == 0);
    n = (sensor_sample_t){50, 1200, SAMPLE_VALID, 0, 1};
    CHECK("A16 valid age boundary 350/351 ms", sensor_get_valid_distance_cm(&n,1550)==50 && sensor_get_valid_distance_cm(&n,1551)==0);
    auto_update_drive_state(&a, s, 1200, 1);
    CHECK("A17 start-stop toggle stops", a.state == DRIVE_STOP);
}
static void test_manual(void)
{
    manual_control_t m;
    int16_t l, r, v;
    drive_command_t cmd;
    manual_reset_control(&m);
    manual_get_motor_pwm(&m, 0, &l, &r);
    CHECK("M01 reset zero PWM", l == 0 && r == 0);
    manual_apply_command(&m, COMM_THROTTLE, 100, 10);
    manual_get_motor_pwm(&m, 10, &l, &r);
    CHECK("M02 full throttle 999", l == 999 && r == 999);
    manual_apply_command(&m, COMM_STEER, 100, 20);
    manual_get_motor_pwm(&m, 20, &l, &r);
    CHECK("M03 steering reverses inner motor", l == 999 && r == -999);
    manual_get_motor_pwm(&m, 520, &l, &r);
    int before = l == 999 && r == -999;
    manual_get_motor_pwm(&m, 521, &l, &r);
    CHECK("M04 X/Y timeout >500 ms", before && l == 0 && r == 0);
    manual_apply_command(&m, COMM_RUN, 0, 530);
    manual_get_motor_pwm(&m, 2000, &l, &r);
    CHECK("M05 RUN persists without X/Y", l == 900 && r == 900);
    manual_stop_control(&m);
    manual_apply_command(&m, COMM_CONTROL_TYPE, 1, 2100);
    manual_apply_command(&m, COMM_STEER, -100, 2101);
    manual_get_motor_pwm(&m, 2101, &l, &r);
    CHECK("M06 key mode left spin", l == -900 && r == 900);
    int valid = manual_parse_command("X-30",&cmd,&v) && cmd == COMM_STEER && v == -30;
    CHECK("M07 parser accepts valid and rejects invalid", valid && !manual_parse_command("Y101",&cmd,&v) && !manual_parse_command("SPD1000",&cmd,&v) && !manual_parse_command("garbage",&cmd,&v));
}
int main(void)
{
    test_auto();
    test_manual();
    printf("TOTAL %u/%u PASS\n", total-failed,total);
    return failed ? 1 : 0;
}
