/*
 * motor_control_task.c
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 */

#include "motor_control_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "../../message.h"
#include "tim.h"
#include "../../../driver/buzzer/buzzer.h"
#include "../../../driver/dc_motor/dc_motor.h"

#define BUZZ_FREQ_HZ 1568U
#define BUZZ_BEEP_MS 100U

static void mode_led_update(uint32_t drive_mode)
{
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13,
        drive_mode == DRIVE_MODE_MANUAL ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14,
        drive_mode == DRIVE_MODE_AUTO ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void proximity_buzzer(uint8_t warn)
{
	static uint8_t sounding = 0;
	uint8_t should_sound = warn && (((HAL_GetTick() / BUZZ_BEEP_MS) % 2) == 0);

	if (should_sound != sounding) {
		sounding = should_sound;
		if (should_sound) buzzer_on(BUZZ_FREQ_HZ);
		else      buzzer_off();
	}
}

static void auto_rotate_in_place(motor_t *left, motor_t *right, uint32_t state, uint16_t pwm)
{
	GPIO_PinState left_forward = state == DRIVE_RIGHT ? GPIO_PIN_SET : GPIO_PIN_RESET;
	GPIO_PinState right_forward = state == DRIVE_LEFT ? GPIO_PIN_SET : GPIO_PIN_RESET;
	HAL_GPIO_WritePin(left->GPIO1, left->GPIO1_Pin, left_forward);
	HAL_GPIO_WritePin(left->GPIO2, left->GPIO2_Pin,
			left_forward == GPIO_PIN_SET ? GPIO_PIN_RESET : GPIO_PIN_SET);
	HAL_GPIO_WritePin(right->GPIO1, right->GPIO1_Pin, right_forward);
	HAL_GPIO_WritePin(right->GPIO2, right->GPIO2_Pin,
			right_forward == GPIO_PIN_SET ? GPIO_PIN_RESET : GPIO_PIN_SET);
	__HAL_TIM_SET_COMPARE(left->htim, left->Ch, pwm);
	__HAL_TIM_SET_COMPARE(right->htim, right->Ch, pwm);
	HAL_TIM_PWM_Start(left->htim, left->Ch);
	HAL_TIM_PWM_Start(right->htim, right->Ch);
}

static void manual_write_motor_pwm(motor_t *motor, int16_t pwm)
{
    HAL_TIM_PWM_Stop(motor->htim,motor->Ch);
    if(!pwm) return;
    HAL_GPIO_WritePin(motor->GPIO1,motor->GPIO1_Pin,pwm>0?GPIO_PIN_SET:GPIO_PIN_RESET);
    HAL_GPIO_WritePin(motor->GPIO2,motor->GPIO2_Pin,pwm>0?GPIO_PIN_RESET:GPIO_PIN_SET);
    __HAL_TIM_SET_COMPARE(motor->htim,motor->Ch,pwm>0?pwm:-pwm);
    HAL_TIM_PWM_Start(motor->htim,motor->Ch);
}
void motor_control_task(void const *argument)
{
    (void)argument;
    motor_t left_motor,right_motor;
    auto_control_t auto_control={0};
    manual_control_t manual_control;
    uint32_t drive_mode=DRIVE_MODE_AUTO;
    mode_led_update(drive_mode);
    int16_t auto_pwm=AUTO_MOTOR_PWM;
    int16_t previous_left_pwm=0,previous_right_pwm=0;
    buzzer_init(&htim4, TIM_CHANNEL_2);
    manual_reset_control(&manual_control);
    motor_init(&left_motor,&htim3,TIM_CHANNEL_3,GPIOA,GPIO_PIN_5,GPIOA,GPIO_PIN_6);
    motor_init(&right_motor,&htim3,TIM_CHANNEL_1,GPIOB,GPIO_PIN_6,GPIOA,GPIO_PIN_7);
    motor_set_speed(auto_pwm);
    motor_stop(&left_motor,&right_motor);
    for(;;) {
        osEvent event=osMessageGet(btnQueHandle,10);
        uint32_t button_event=event.status==osEventMessage?event.value.v:0U;
        uint32_t run_stop_requested=button_event==BUTTON_EVENT_START_STOP;
        uint32_t current_time_ms=HAL_GetTick(), force_stop;
        sensor_sample_t sensor_snapshot[SENSOR_COUNT];
        taskENTER_CRITICAL();
        force_stop=shared_stop_requested; shared_stop_requested=0;
        for(uint32_t i=0;i<SENSOR_COUNT;i++) sensor_snapshot[i]=shared_sensor_samples[i];
        taskEXIT_CRITICAL();

        for(uint32_t i=0;i<32U && !force_stop;i++) {
            drive_command_t command;
            int16_t value = 0;

            if(i == 0U && button_event == BUTTON_EVENT_MODE) {
                command = COMM_MODE;
            } else {
                event=osMessageGet(commQueueHandle,0);
                if(event.status!=osEventMessage) break;
                command=DRIVE_COMMAND_TYPE(event.value.v);
                value=DRIVE_COMMAND_VALUE(event.value.v);
            }
            if(command==COMM_MODE) {
                motor_stop(&left_motor,&right_motor);
                drive_mode=drive_mode==DRIVE_MODE_AUTO?DRIVE_MODE_MANUAL:DRIVE_MODE_AUTO;

                uint32_t saved_manual_pwm = manual_control.maximum_pwm;
                auto_control=(auto_control_t){0}; manual_reset_control(&manual_control);
                manual_control.maximum_pwm = saved_manual_pwm;
                mode_led_update(drive_mode);
                auto_pwm=AUTO_MOTOR_PWM;
                motor_set_speed(auto_pwm);
                previous_left_pwm=previous_right_pwm=0; run_stop_requested=0; button_event=0U;

                while(osMessageGet(commQueueHandle,0).status==osEventMessage) {}
                break;
            }
            if(drive_mode==DRIVE_MODE_AUTO) {
                if(command==COMM_RUN && auto_control.state==DRIVE_STOP) run_stop_requested=1;
            } else manual_apply_command(&manual_control,command,value,current_time_ms);
        }

        taskENTER_CRITICAL();
        if(shared_stop_requested) { force_stop=shared_stop_requested; shared_stop_requested=0; }
        taskEXIT_CRITICAL();
        if(force_stop) {
            while(osMessageGet(commQueueHandle,0).status==osEventMessage) {}
            auto_control=(auto_control_t){0};
            manual_stop_control(&manual_control);
            motor_stop(&left_motor,&right_motor);
            previous_left_pwm=previous_right_pwm=0; run_stop_requested=0; button_event=0U;
        }
        if(drive_mode==DRIVE_MODE_AUTO) {

            if(button_event == BUTTON_EVENT_SPEED) {
                auto_pwm = auto_pwm >= AUTO_MOTOR_PWM_MAX
                    ? AUTO_MOTOR_PWM_MIN : auto_pwm + AUTO_MOTOR_PWM_STEP;
            }
            motor_set_speed(auto_pwm);

            if(auto_control.state==DRIVE_FORWARD || auto_control.state==DRIVE_LEFT ||
                    auto_control.state==DRIVE_RIGHT) {
                __HAL_TIM_SET_COMPARE(left_motor.htim,left_motor.Ch,auto_pwm);
                __HAL_TIM_SET_COMPARE(right_motor.htim,right_motor.Ch,auto_pwm);
            }
            uint32_t previous_drive_state=auto_control.state;
            auto_update_drive_state(&auto_control,sensor_snapshot,current_time_ms,run_stop_requested);
            if(previous_drive_state!=auto_control.state) {
                motor_stop(&left_motor,&right_motor);
                if(auto_control.state==DRIVE_FORWARD) motor_forward(&left_motor,&right_motor);
                else if(auto_control.state==DRIVE_LEFT || auto_control.state==DRIVE_RIGHT)
                    auto_rotate_in_place(&left_motor,&right_motor,auto_control.state,(uint16_t)auto_pwm);
            }
        } else {
            int16_t left_pwm,right_pwm;
            if(run_stop_requested) {
                if(!manual_control.forward_requested) manual_apply_command(&manual_control,COMM_RUN,0,current_time_ms);
                else manual_apply_command(&manual_control,COMM_STOP,0,current_time_ms);
            }
            manual_get_motor_pwm(&manual_control,current_time_ms,&left_pwm,&right_pwm);
            if(left_pwm!=previous_left_pwm) manual_write_motor_pwm(&left_motor,left_pwm);
            if(right_pwm!=previous_right_pwm) manual_write_motor_pwm(&right_motor,right_pwm);
            previous_left_pwm=left_pwm; previous_right_pwm=right_pwm;
            auto_control.state=!left_pwm && !right_pwm?DRIVE_STOP:
                left_pwm<0 && right_pwm<0?DRIVE_REVERSE:left_pwm<right_pwm?DRIVE_LEFT:left_pwm>right_pwm?DRIVE_RIGHT:DRIVE_FORWARD;

        }

        uint8_t buzzer_warning = 0U;
        if (drive_mode == DRIVE_MODE_AUTO && auto_control.state != DRIVE_STOP) {
            for (uint32_t i = 0; i < SENSOR_COUNT; i++) {
                uint32_t distance_cm = sensor_get_valid_distance_cm(&sensor_snapshot[i], current_time_ms);
                uint32_t warning_distance_cm = (i == SENSOR_CENTER)
                    ? AUTO_FRONT_STOP_DISTANCE_CM : AUTO_SIDE_STOP_DISTANCE_CM;
                if (distance_cm > 0U && distance_cm <= warning_distance_cm)
                    buzzer_warning = 1U;
            }
        }
        proximity_buzzer(buzzer_warning);
        taskENTER_CRITICAL();
        shared_drive_mode=drive_mode;
        shared_drive_state=auto_control.state;
        shared_auto_pwm=(uint32_t)auto_pwm;
        taskEXIT_CRITICAL();
    }
}
