/*
 * bluetooth.h
 *
 *  Created on: Sep 21, 2026
 *      Author: HUNG
 */

#ifndef BLUETOOTH_H_
#define BLUETOOTH_H_

#include "main.h"

typedef struct
{
    UART_HandleTypeDef* huart;
} HC06_HandleTypeDef;
void HC06_Init(HC06_HandleTypeDef* hc06, UART_HandleTypeDef* huart);
HAL_StatusTypeDef HC06_Send(HC06_HandleTypeDef* hc06, uint8_t* data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef HC06_SendString(HC06_HandleTypeDef* hc06, char* str);
HAL_StatusTypeDef HC06_Receive(HC06_HandleTypeDef* hc06, uint8_t* data, uint16_t size, uint32_t timeout);
HAL_StatusTypeDef HC06_ReceiveByte(HC06_HandleTypeDef* hc06, uint8_t* data, uint32_t timeout);
uint8_t HC06_IsAvailable(HC06_HandleTypeDef* hc06);

#endif /* BLUETOOTH_H_ */
