/*
 * button_task.c
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 */

#include "button_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "../../message.h"

#include "../../../driver/button/button.h"

void button_task(void const *argument)
{
	(void)argument;
	button_t mode_button, start_stop_button, speed_button;
	button_init(&mode_button, GPIOC, GPIO_PIN_0);
	button_init(&start_stop_button, GPIOC, GPIO_PIN_1);
	button_init(&speed_button, GPIOC, GPIO_PIN_2);
	mode_button.prevState = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_0);
	start_stop_button.prevState = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_1);
	speed_button.prevState = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_2);

	for (;;)
	{
		if (button_getState(&mode_button) == ACT_PUSH)
		{
			osMessagePut(btnQueHandle, BUTTON_EVENT_MODE, 0);
		}
		if (button_getState(&start_stop_button) == ACT_PUSH)
		{
			osMessagePut(btnQueHandle, BUTTON_EVENT_START_STOP, 0);
		}
		if (button_getState(&speed_button) == ACT_PUSH)
		{
			osMessagePut(btnQueHandle, BUTTON_EVENT_SPEED, 0);
		}
		osDelay(10);
	}
}
