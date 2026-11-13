#ifndef CTRL_FAN_H_
#define CTRL_FAN_H_

#include "main.h"
#include "bluetooth.h"

#define FAN_PWM_MAX_CCR       999U
#define FAN_RX_SIZE           20U
#define FAN_DEBOUNCE_MS       50U

/* Sua theo chan nut nhan thuc te trong CubeMX.
   Noi PA0 voi GND, cau hinh GPIO Input + Pull-up. */
#define FAN_BUTTON_GPIO_Port  FAN_MODE_GPIO_Port
#define FAN_BUTTON_Pin        FAN_MODE_Pin

#define AUTO_LED_GPIO_Port    AUTO_MODE_GPIO_Port
#define AUTO_LED_Pin          AUTO_MODE_Pin

#define MANUAL_LED_GPIO_Port  MANUAL_MODE_GPIO_Port
#define MANUAL_LED_Pin        MANUAL_MODE_Pin

/* Chi dung du phong khi nguong truyen vao khong hop le.
   Nguong thuc te lay tu LCD: App_GetDustThreshold(). */
#define DUST_DENSITY_THRESHOLD 150.0f
typedef enum {
    FAN_MODE_AUTO = 0,
    FAN_MODE_MANUAL = 1
} Fan_Mode;

extern UART_HandleTypeDef huart4;

typedef struct {
    TIM_HandleTypeDef *htim;
    HC06_HandleTypeDef *bluetooth;
    uint32_t channel;
    uint16_t ccr;
    Fan_Mode mode;
    char rx_buffer[FAN_RX_SIZE];
    uint8_t rx_length;
    uint8_t rx_discard;

    GPIO_PinState button_raw;
    GPIO_PinState button_stable;
    uint32_t button_change_tick;
} Fan_HandleTypeDef;

HAL_StatusTypeDef Fan_Init(Fan_HandleTypeDef *fan,
                           TIM_HandleTypeDef *htim,
                           uint32_t channel,
                           HC06_HandleTypeDef *bluetooth);
void Fan_SetCCR(Fan_HandleTypeDef *fan, uint16_t ccr);
void Fan_On(Fan_HandleTypeDef *fan);
void Fan_Off(Fan_HandleTypeDef *fan);
void Fan_SetMode(Fan_HandleTypeDef *fan, Fan_Mode mode);
void Fan_ButtonProcess(Fan_HandleTypeDef *fan);
/* threshold: nguong bui (ug/m3) cai bang nut tren LCD */
void Fan_AutoControl(Fan_HandleTypeDef *fan, float dust_density, float threshold);
void Fan_ProcessBluetooth(Fan_HandleTypeDef *fan);

#endif
