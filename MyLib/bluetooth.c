#include "bluetooth.h"

#include <string.h>
void HC06_Init(HC06_HandleTypeDef* hc06, UART_HandleTypeDef* huart)
{
    hc06->huart = huart;
}
HAL_StatusTypeDef HC06_Send(HC06_HandleTypeDef* hc06, uint8_t* data, uint16_t size, uint32_t timeout)
{
    return HAL_UART_Transmit(hc06->huart, data, size, timeout);
}
HAL_StatusTypeDef HC06_SendString(HC06_HandleTypeDef* hc06, char* str)
{
    return HAL_UART_Transmit(hc06->huart, (uint8_t*)str, strlen(str), 100);
}
HAL_StatusTypeDef HC06_Receive(HC06_HandleTypeDef* hc06, uint8_t* data, uint16_t size, uint32_t timeout)
{
    return HAL_UART_Receive(hc06->huart, data, size, timeout);
}
HAL_StatusTypeDef HC06_ReceiveByte(HC06_HandleTypeDef* hc06, uint8_t* data, uint32_t timeout)
{
    return HAL_UART_Receive(hc06->huart, data, 1, timeout);
}
uint8_t HC06_IsAvailable(HC06_HandleTypeDef* hc06)
{
    /*
     * Với HAL_UART_Receive() blocking,
     * không thể kiểm tra trực tiếp xem UART
     * có dữ liệu mà không thực hiện receive.
     *
     * Hàm này hiện chưa có cơ chế buffer/interrupt,
     * nên trả về 0.
     */
    (void)hc06;
    return 0;
}
