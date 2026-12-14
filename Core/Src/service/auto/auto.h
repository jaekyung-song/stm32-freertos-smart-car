/*
 * auto.h
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 */

#ifndef SRC_SERVICE_AUTO_AUTO_H_
#define SRC_SERVICE_AUTO_AUTO_H_

#include <stdint.h>
#include "../drive_types.h"
typedef struct {
	uint32_t distance_cm;
	uint32_t measurement_time_ms;
	uint32_t status;
	uint32_t no_echo_count;
	uint32_t has_valid_measurement;
} sensor_sample_t;
typedef struct {
	uint32_t state;
	uint32_t state_start_time_ms;
	uint32_t avoidance_start_time_ms;
	uint32_t turn_direction;
} auto_control_t;

#define AUTO_MOTOR_PWM 500
#define AUTO_MOTOR_PWM_MIN 300
#define AUTO_MOTOR_PWM_MAX 700
#define AUTO_MOTOR_PWM_STEP 50
#define SENSOR_INTERVAL_MS 60U
#define SENSOR_LEFT 0
#define SENSOR_CENTER 1
#define SENSOR_RIGHT 2
#define SENSOR_COUNT 3
#define SAMPLE_VALID 0
#define SAMPLE_NO_ECHO 1
#define SAMPLE_FAULT 2
#define AUTO_FRONT_STOP_DISTANCE_CM 25U
#define AUTO_FRONT_RESUME_DISTANCE_CM 25U
#define AUTO_SIDE_STOP_DISTANCE_CM 10U
#define AUTO_TURN_DURATION_MS 300U
#define SENSOR_DATA_MAX_AGE_MS 350U
#define AUTO_AVOIDANCE_TIMEOUT_MS 10000U

uint32_t sensor_get_valid_distance_cm(const sensor_sample_t *sample, uint32_t current_time_ms);
void auto_update_drive_state(auto_control_t *auto_control, const sensor_sample_t sensor_samples[SENSOR_COUNT], uint32_t current_time_ms, uint32_t run_stop_requested);
#endif /* SRC_SERVICE_AUTO_AUTO_H_ */
