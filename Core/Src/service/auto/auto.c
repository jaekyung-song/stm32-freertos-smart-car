/*
 * auto.c
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 */

#include "auto.h"

uint32_t sensor_get_valid_distance_cm(const sensor_sample_t *sample, uint32_t current_time_ms)
{
	if ((uint32_t)(current_time_ms - sample->measurement_time_ms) > SENSOR_DATA_MAX_AGE_MS)
		return 0U;
	if (sample->status == SAMPLE_VALID)
		return sample->distance_cm;

	if (sample->status == SAMPLE_NO_ECHO && sample->has_valid_measurement && sample->no_echo_count >= 3U)
		return 401U;
	return 0U;
}

void auto_update_drive_state(auto_control_t *auto_control, const sensor_sample_t sensor_samples[SENSOR_COUNT], uint32_t current_time_ms, uint32_t run_stop_requested)
{
	uint32_t sensor_distances_cm[3], all_distances_valid = 1U, all_samples_after_stop = 1U, obstacle_detected = 0U;
	static const uint32_t sensor_check_order[3] = {1,0,2};
	for (uint32_t i = 0; i < 3; i++) {
		uint32_t sensor_index = sensor_check_order[i];
		sensor_distances_cm[sensor_index] = sensor_get_valid_distance_cm(&sensor_samples[sensor_index], current_time_ms);
		if (!sensor_distances_cm[sensor_index]) all_distances_valid = 0U;
		if ((uint32_t)(current_time_ms - sensor_samples[sensor_index].measurement_time_ms) >= (uint32_t)(current_time_ms - auto_control->state_start_time_ms))
			all_samples_after_stop = 0U;
		uint32_t stop_distance_cm = sensor_index == SENSOR_CENTER ? AUTO_FRONT_STOP_DISTANCE_CM : AUTO_SIDE_STOP_DISTANCE_CM;
		if (sensor_distances_cm[sensor_index] && sensor_distances_cm[sensor_index] <= stop_distance_cm && !obstacle_detected)
			obstacle_detected = 1U;
	}
	if (run_stop_requested) {
		if (auto_control->state == DRIVE_STOP) {
			auto_control->state = DRIVE_CHECK;
			auto_control->state_start_time_ms = current_time_ms; auto_control->avoidance_start_time_ms = current_time_ms;
			auto_control->turn_direction = DRIVE_STOP;
		} else {
			auto_control->state = DRIVE_STOP;
		}
		return;
	}
	switch (auto_control->state) {
	case DRIVE_STOP:
		break;
	case DRIVE_FORWARD:
		if (!all_distances_valid || obstacle_detected) {
			auto_control->state = DRIVE_CHECK;
			auto_control->state_start_time_ms = current_time_ms; auto_control->avoidance_start_time_ms = current_time_ms;
			auto_control->turn_direction = DRIVE_STOP;
		}
		break;
	case DRIVE_CHECK:
		if ((uint32_t)(current_time_ms - auto_control->avoidance_start_time_ms) >= AUTO_AVOIDANCE_TIMEOUT_MS) {

			 auto_control->state_start_time_ms = current_time_ms; auto_control->avoidance_start_time_ms = current_time_ms;

			break;
		}
		if (!all_distances_valid || !all_samples_after_stop) {

			break;
		}

		if (sensor_distances_cm[SENSOR_CENTER] > AUTO_FRONT_RESUME_DISTANCE_CM &&
				sensor_distances_cm[SENSOR_LEFT] > AUTO_SIDE_STOP_DISTANCE_CM &&
				sensor_distances_cm[SENSOR_RIGHT] > AUTO_SIDE_STOP_DISTANCE_CM) {
			auto_control->state = DRIVE_FORWARD;

			auto_control->turn_direction = DRIVE_STOP;
			break;
		}

		if (auto_control->turn_direction != DRIVE_LEFT && auto_control->turn_direction != DRIVE_RIGHT) {
			auto_control->turn_direction = sensor_distances_cm[SENSOR_LEFT] >= sensor_distances_cm[SENSOR_RIGHT] ?
					DRIVE_LEFT : DRIVE_RIGHT;
		}
		auto_control->state=auto_control->turn_direction; auto_control->state_start_time_ms=current_time_ms;

		break;
	case DRIVE_LEFT:
	case DRIVE_RIGHT:
		if ((uint32_t)(current_time_ms - auto_control->state_start_time_ms) >= AUTO_TURN_DURATION_MS) {
			auto_control->state=DRIVE_CHECK; auto_control->state_start_time_ms=current_time_ms;
		}
		break;
	default:
		auto_control->state=DRIVE_STOP;
		break;
	}
}
