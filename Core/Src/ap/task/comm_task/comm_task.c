/*
 * comm_task.c
 *
 *  Created on: 2026. 11. 15.
 *      Author: moly
 */

#include "comm_task.h"
#include "../../message.h"
#include "usart.h"
#include "FreeRTOS.h"
#include "task.h"

static uint8_t bluetooth_rx_data;
static volatile uint32_t bluetooth_rx_fault;
static void request_stop(void)
{
	taskENTER_CRITICAL();
	shared_stop_requested = 1U;
	taskEXIT_CRITICAL();
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *uart)
{
	if(uart->Instance != USART6) return;
	if(osMessagePut(bluetoothRxQueueHandle, bluetooth_rx_data, 0) != osOK)
		bluetooth_rx_fault=1U;
	if(HAL_UART_Receive_IT(&huart6, &bluetooth_rx_data, 1) != HAL_OK)
		bluetooth_rx_fault=1U;
}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
	if(uart->Instance != USART6) return;
	bluetooth_rx_fault=1U;
}
void comm_task(void const *argument)
{
	(void)argument;
	char command_text[32];
	uint32_t command_length=0U, discard_command=0U, last_byte_time_ms=0U;
	if(HAL_UART_Receive_IT(&huart6, &bluetooth_rx_data, 1)!=HAL_OK) Error_Handler();
	for(;;) {
		uint32_t fault;
		taskENTER_CRITICAL(); fault=bluetooth_rx_fault; bluetooth_rx_fault=0; taskEXIT_CRITICAL();
		if(fault) {
			request_stop();
			HAL_NVIC_DisableIRQ(USART6_IRQn);
			HAL_UART_AbortReceive(&huart6);
			while(osMessageGet(bluetoothRxQueueHandle,0).status==osEventMessage) {}
			command_length=0; discard_command=1;
			if(HAL_UART_Receive_IT(&huart6,&bluetooth_rx_data,1)!=HAL_OK) bluetooth_rx_fault=1;
			HAL_NVIC_EnableIRQ(USART6_IRQn);
		}
		osEvent event=osMessageGet(bluetoothRxQueueHandle,10);
		if(event.status!=osEventMessage) {
			if(command_length && (uint32_t)(HAL_GetTick()-last_byte_time_ms)>100U) {
				command_length=0; discard_command=1;
				request_stop();
			}
			continue;
		}
		last_byte_time_ms=HAL_GetTick();
		char received=(char)event.value.v;
		if(received=='*' || received=='\r' || received=='\n') {
			if(!discard_command && command_length) {
				drive_command_t command; int16_t value;
				command_text[command_length]='\0';
				if(!manual_parse_command(command_text,&command,&value)) request_stop();
				else if(command==COMM_STOP) request_stop();
				else if(osMessagePut(commQueueHandle,DRIVE_COMMAND_PACK(command,value),0)!=osOK)
					request_stop();
			}
			command_length=0; discard_command=0;
		} else if(!discard_command) {
			if(command_length<sizeof(command_text)-1U) command_text[command_length++]=received;
			else { command_length=0; discard_command=1; request_stop(); }
		}
	}
}
