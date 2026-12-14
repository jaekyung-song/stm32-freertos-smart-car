/*
 * message.h
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 */

#ifndef SRC_AP_MESSAGE_H_
#define SRC_AP_MESSAGE_H_

#include "cmsis_os.h"
#include "../service/drive_types.h"
#include "../service/auto/auto.h"
#include "../service/manual/manual.h"

extern osMessageQId btnQueHandle;

extern sensor_sample_t shared_sensor_samples[SENSOR_COUNT];
extern uint32_t shared_drive_state;
extern uint32_t shared_auto_pwm;
extern osMessageQId commQueueHandle;
extern osMessageQId bluetoothRxQueueHandle;
extern uint32_t shared_drive_mode;
extern volatile uint32_t shared_stop_requested;
#endif /* SRC_AP_MESSAGE_H_ */
