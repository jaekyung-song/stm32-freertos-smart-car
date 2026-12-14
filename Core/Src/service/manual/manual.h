/*
 * manual.h
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 *  Modified  : 2026. 11. 16. - 수동 조작을 20261113_Car 방식으로 변경
 *    - 정지 잠금 없음: 조이스틱을 움직이면 바로 반응
 *    - 신호가 0.5초 끊기면 조이스틱 입력만 0 으로 (다시 밀면 바로 동작)
 *    - 조이스틱 최대 999, 방향키 900 고정. SPD 는 RUN 직진 속도만 바꿈
 */

#ifndef SRC_SERVICE_MANUAL_MANUAL_H_
#define SRC_SERVICE_MANUAL_MANUAL_H_
#include <stdint.h>
#include "../drive_types.h"
#define MANUAL_TIMEOUT_MS 500U      // 이 시간 동안 X/Y 신호가 없으면 조이스틱 입력을 0 으로
#define MANUAL_RUN_PWM 900          // RUN 직진 기본 속도 (SPD 명령으로 변경)
#define MANUAL_JOY_MAX_PWM 999      // 조이스틱을 끝까지 밀었을 때 속도 (고정)
#define MANUAL_KEY_PWM 900          // 방향키 방식 전진/후진/제자리 회전 속도 (고정)
#define MANUAL_MIN_PWM 300          // 모터가 실제로 돌기 시작하는 최소 PWM
#define MANUAL_DEADZONE 10          // |값| 이 이하면 0 으로 봄 (손 떨림 무시)
#define MANUAL_KEY_THRESHOLD 30     // 방향키 방식: |값| 이 이보다 크면 "눌림"
#define MANUAL_CONTROL_JOYSTICK 0U
#define MANUAL_CONTROL_KEYS 1U
typedef struct {
    int16_t throttle_percent, steering_percent;   // Y, X 입력 (-100 ~ 100)
    int16_t maximum_pwm;                          // RUN 직진 속도 (SPD 명령)
    uint32_t input_time_ms;                       // X 또는 Y 를 마지막으로 받은 시각
    uint32_t control_type, forward_requested;     // 조종 방식, RUN 직진 중 여부
} manual_control_t;

void manual_reset_control(manual_control_t *control);
void manual_stop_control(manual_control_t *control);
void manual_apply_command(manual_control_t *control, drive_command_t command, int16_t value, uint32_t current_time_ms);
void manual_get_motor_pwm(manual_control_t *control, uint32_t current_time_ms, int16_t *left_pwm, int16_t *right_pwm);
uint32_t manual_parse_command(const char *text, drive_command_t *command, int16_t *value);
#endif /* SRC_SERVICE_MANUAL_MANUAL_H_ */
