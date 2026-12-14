/*
 * message.c
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 */

#include "message.h"

sensor_sample_t shared_sensor_samples[SENSOR_COUNT];
uint32_t shared_drive_state = DRIVE_STOP;
uint32_t shared_auto_pwm = AUTO_MOTOR_PWM;

uint32_t shared_drive_mode = DRIVE_MODE_AUTO;
volatile uint32_t shared_stop_requested = 0U;
