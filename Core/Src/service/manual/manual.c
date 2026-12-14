/*
 * manual.c
 *

 */

#include "manual.h"
#include <string.h>
static int absolute_value(int value) { return value < 0 ? -value : value; }
void manual_reset_control(manual_control_t *control)
{
    memset(control, 0, sizeof(*control));
    control->maximum_pwm = MANUAL_RUN_PWM;
}

void manual_stop_control(manual_control_t *control)
{
    control->forward_requested = 0U;
    control->throttle_percent = 0;
    control->steering_percent = 0;
}
void manual_apply_command(manual_control_t *control, drive_command_t command, int16_t value, uint32_t current_time_ms)
{
    switch(command) {
    case COMM_STOP: control->forward_requested = 0U; break;
    case COMM_RUN:  control->forward_requested = 1U; break;
    case COMM_SPEED:
        if(value >= 0 && value <= 999) control->maximum_pwm = value;
        break;
    case COMM_CONTROL_TYPE:
        if(control->control_type != (uint32_t)value) {   // 앱이 주기적으로 보내므로 바뀔 때만 처리
            control->control_type = (uint32_t)value;
            control->throttle_percent = 0;               // 방식 바꿀 때는 일단 정지
            control->steering_percent = 0;
        }
        break;
    case COMM_THROTTLE:
        control->throttle_percent = value;
        control->input_time_ms = current_time_ms;
        break;
    case COMM_STEER:
        control->steering_percent = value;
        control->input_time_ms = current_time_ms;
        break;
    default: break;
    }
}

void manual_get_motor_pwm(manual_control_t *control, uint32_t current_time_ms, int16_t *left_pwm, int16_t *right_pwm)
{
    int left = 0, right = 0;
    if((control->throttle_percent || control->steering_percent) &&
       (uint32_t)(current_time_ms-control->input_time_ms)>MANUAL_TIMEOUT_MS) {
        control->throttle_percent = 0;
        control->steering_percent = 0;
    }
    int throttle = control->throttle_percent, steering = control->steering_percent;
    if(absolute_value(throttle) > MANUAL_DEADZONE || absolute_value(steering) > MANUAL_DEADZONE) {
        control->forward_requested = 0U;
        if(control->control_type == MANUAL_CONTROL_KEYS) {
            if(steering > MANUAL_KEY_THRESHOLD) { left=MANUAL_KEY_PWM; right=-MANUAL_KEY_PWM; }
            else if(steering < -MANUAL_KEY_THRESHOLD) { left=-MANUAL_KEY_PWM; right=MANUAL_KEY_PWM; }
            else if(throttle > MANUAL_KEY_THRESHOLD) left=right=MANUAL_KEY_PWM;
            else if(throttle < -MANUAL_KEY_THRESHOLD) left=right=-MANUAL_KEY_PWM;
        } else {
            int magnitude=absolute_value(throttle), speed=0;
            if(magnitude>MANUAL_DEADZONE)
                speed=MANUAL_MIN_PWM+(magnitude-MANUAL_DEADZONE)*(MANUAL_JOY_MAX_PWM-MANUAL_MIN_PWM)/(100-MANUAL_DEADZONE);
            left=right=speed;
            if(steering>MANUAL_DEADZONE) right=speed*(100-2*steering)/100;
            else if(steering < -MANUAL_DEADZONE) left=speed*(100+2*steering)/100;
            if(throttle<0) { left=-left; right=-right; }
        }
    } else if(control->forward_requested) {
        left = right = control->maximum_pwm;
    }
    *left_pwm=(int16_t)left; *right_pwm=(int16_t)right;
}
uint32_t manual_parse_command(const char *text, drive_command_t *command, int16_t *value)
{
    const char *number;
    int sign=1, parsed=0, minimum, maximum;
    *command=COMM_NONE; *value=0;
    if(strcmp(text,"RUN")==0) { *command=COMM_RUN; return 1; }
    if(strcmp(text,"STOP")==0) { *command=COMM_STOP; return 1; }
    if(strcmp(text,"M")==0) { *command=COMM_MODE; return 1; }
    if(text[0]=='X' || text[0]=='Y') {
        *command=text[0]=='X'?COMM_STEER:COMM_THROTTLE;
        number=text+1; minimum=-100; maximum=100;
    } else if(text[0]=='K') {
        *command=COMM_CONTROL_TYPE; number=text+1; minimum=0; maximum=1;
    } else if(strncmp(text,"SPD",3)==0) {
        *command=COMM_SPEED; number=text+3; minimum=0; maximum=999;
    } else return 0;
    if(*number=='-') { sign=-1; number++; }
    if(!*number) return 0;
    while(*number) {
        if(*number<'0' || *number>'9') return 0;
        parsed=parsed*10+(*number++-'0');
        if(parsed>999) return 0;
    }
    parsed*=sign;
    if(parsed<minimum || parsed>maximum) return 0;
    *value=(int16_t)parsed; return 1;
}
