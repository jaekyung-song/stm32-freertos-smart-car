/*
 * drive_types.h
 *
 *  Created on: 2026. 11. 16.
 *      Author: moly
 */

#ifndef SRC_SERVICE_DRIVE_TYPES_H_
#define SRC_SERVICE_DRIVE_TYPES_H_

#include <stdint.h>

#define BUTTON_EVENT_MODE 1U
#define BUTTON_EVENT_START_STOP 2U
#define BUTTON_EVENT_SPEED 3U

#define DRIVE_STOP 0
#define DRIVE_FORWARD 1
#define DRIVE_CHECK 2
#define DRIVE_LEFT 3
#define DRIVE_RIGHT 4
#define DRIVE_REVERSE 5U

#define DRIVE_MODE_AUTO 0U
#define DRIVE_MODE_MANUAL 1U

typedef enum {
    COMM_NONE, COMM_RUN, COMM_STOP, COMM_SPEED,
    COMM_THROTTLE, COMM_STEER, COMM_MODE, COMM_CONTROL_TYPE
} drive_command_t;

#define DRIVE_COMMAND_PACK(command,value) (((uint32_t)(command)<<16)|(uint16_t)(int16_t)(value))
#define DRIVE_COMMAND_TYPE(message) ((drive_command_t)((message)>>16))
#define DRIVE_COMMAND_VALUE(message) ((int16_t)((message)&0xffffU))

#endif /* SRC_SERVICE_DRIVE_TYPES_H_ */
