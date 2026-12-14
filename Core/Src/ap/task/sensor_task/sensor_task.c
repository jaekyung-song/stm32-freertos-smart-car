/*
 * sensor_task.c
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 */

#include "sensor_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "../../message.h"

#include "tim.h"
#include "../../../driver/HCSR04/HCSR04.h"

typedef struct {
	uint16_t trig_pin;
	GPIO_TypeDef *echo_port;
	uint16_t echo_pin;
} sensor_pins_t;

static const sensor_pins_t sensors[SENSOR_COUNT] = {
		{GPIO_PIN_10, GPIOA, GPIO_PIN_8},
		{GPIO_PIN_5, GPIOB, GPIO_PIN_4},
		{GPIO_PIN_3, GPIOA, GPIO_PIN_10}
};
static volatile uint16_t active_echo_pin = 0;

void sensor_task(void const *argument)
{
	(void)argument;
	static const uint32_t sensor_measurement_order[] = {SENSOR_CENTER, SENSOR_LEFT, SENSOR_CENTER, SENSOR_RIGHT};
	uint32_t measurement_order_index = 0;

	for (;;)
	{
		uint32_t selected_sensor_index = sensor_measurement_order[measurement_order_index];
		const sensor_pins_t *sensor = &sensors[selected_sensor_index];
		active_echo_pin = 0;
		HCSR04_init(GPIOB, sensor->trig_pin, sensor->echo_port, sensor->echo_pin, &htim2);
		active_echo_pin = sensor->echo_pin;
		uint32_t trigger_start_time_ms = HAL_GetTick(), echo_us = 0;
		hcsr04_status_t status = HCSR04_start();
		if (status == HCSR04_OK)
		{
			do
			{
				osDelay(1);
				status = HCSR04_getResult(&echo_us);
			} while (status == HCSR04_IN_PROGRESS);
		}
		active_echo_pin = 0;
		sensor_sample_t new_sensor_sample = shared_sensor_samples[selected_sensor_index];
		new_sensor_sample.measurement_time_ms = trigger_start_time_ms;
		new_sensor_sample.distance_cm = 0;
		new_sensor_sample.status = SAMPLE_FAULT;
		if (status == HCSR04_OK && echo_us > 0U && echo_us <= 400U * 58U)
		{
			new_sensor_sample.distance_cm = echo_us / 58U;
			if (new_sensor_sample.distance_cm == 0U) new_sensor_sample.distance_cm = 1U;
			new_sensor_sample.status = SAMPLE_VALID;
			new_sensor_sample.has_valid_measurement = 1;
			new_sensor_sample.no_echo_count = 0;
		}
		else if (status == HCSR04_ERR_NO_ECHO &&
				HAL_GPIO_ReadPin(sensor->echo_port, sensor->echo_pin) == GPIO_PIN_RESET)
		{
			new_sensor_sample.status = SAMPLE_NO_ECHO;
			if (new_sensor_sample.no_echo_count < 3U) new_sensor_sample.no_echo_count++;
		}
		else
		{
			new_sensor_sample.no_echo_count = 0;
		}
		taskENTER_CRITICAL();
		shared_sensor_samples[selected_sensor_index] = new_sensor_sample;
		taskEXIT_CRITICAL();

		measurement_order_index = (measurement_order_index + 1U) % 4U;
		uint32_t measurement_elapsed_ms = HAL_GetTick() - trigger_start_time_ms;
		if (measurement_elapsed_ms < SENSOR_INTERVAL_MS) osDelay(SENSOR_INTERVAL_MS - measurement_elapsed_ms);
	}
	}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if (GPIO_Pin == active_echo_pin)
	{
		HCSR04_echoISR();
	}
}
