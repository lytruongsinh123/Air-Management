#include "ctrl_fan.h"
#include <stddef.h>
#include <string.h>

HAL_StatusTypeDef Fan_Init(Fan_HandleTypeDef *fan,
                           TIM_HandleTypeDef *htim,
                           uint32_t channel,
                           HC06_HandleTypeDef *bluetooth)
{
    if (fan == NULL || htim == NULL || bluetooth == NULL ||
        bluetooth->huart == NULL)
        return HAL_ERROR;

    fan->htim = htim;
    fan->bluetooth = bluetooth;
    fan->channel = channel;
    fan->ccr = 0;
    fan->mode = FAN_MODE_MANUAL;  /* Nhan lan 1 -> AUTO */
    fan->rx_length = 0;
    fan->rx_discard = 0;
    HAL_GPIO_WritePin(MANUAL_LED_GPIO_Port, MANUAL_LED_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(AUTO_LED_GPIO_Port, AUTO_LED_Pin, GPIO_PIN_RESET);
    fan->button_raw = HAL_GPIO_ReadPin(FAN_BUTTON_GPIO_Port, FAN_BUTTON_Pin);
    fan->button_stable = fan->button_raw;
    fan->button_change_tick = HAL_GetTick();

    __HAL_TIM_SET_COMPARE(htim, channel, 0);
    return HAL_TIM_PWM_Start(htim, channel);
}

void Fan_SetCCR(Fan_HandleTypeDef *fan, uint16_t ccr)
{
    if (fan == NULL || fan->htim == NULL) return;
    if (ccr > FAN_PWM_MAX_CCR) ccr = FAN_PWM_MAX_CCR;
    fan->ccr = ccr;
    __HAL_TIM_SET_COMPARE(fan->htim, fan->channel, ccr);
}

void Fan_On(Fan_HandleTypeDef *fan)  { Fan_SetCCR(fan, FAN_PWM_MAX_CCR); }
void Fan_Off(Fan_HandleTypeDef *fan) { Fan_SetCCR(fan, 0); }

void Fan_SetMode(Fan_HandleTypeDef *fan, Fan_Mode mode)
{
    if (fan == NULL) return;
    if (mode != FAN_MODE_AUTO && mode != FAN_MODE_MANUAL) return;
    fan->mode = mode;
    /* Bat den theo mode hien tai */
    if (fan->mode == FAN_MODE_AUTO)
    {
    	HAL_GPIO_WritePin(AUTO_LED_GPIO_Port,AUTO_LED_Pin, GPIO_PIN_SET);
    	HAL_GPIO_WritePin(MANUAL_LED_GPIO_Port,MANUAL_LED_Pin, GPIO_PIN_RESET);
    }
    else
    {
    	HAL_GPIO_WritePin(MANUAL_LED_GPIO_Port, MANUAL_LED_Pin, GPIO_PIN_SET);
    	HAL_GPIO_WritePin(AUTO_LED_GPIO_Port, AUTO_LED_Pin, GPIO_PIN_RESET);
    }
    /* Giu CCR cu cho den khi co lenh dieu khien tiep theo. */
}

void Fan_ButtonProcess(Fan_HandleTypeDef *fan)
{
    GPIO_PinState current;
    uint32_t now;

    if (fan == NULL) return;

    current = HAL_GPIO_ReadPin(FAN_BUTTON_GPIO_Port, FAN_BUTTON_Pin);
    now = HAL_GetTick();

    if (current != fan->button_raw) {
        fan->button_raw = current;
        fan->button_change_tick = now;
    }

    if ((uint32_t)(now - fan->button_change_tick) >= FAN_DEBOUNCE_MS &&
        current != fan->button_stable) {
        fan->button_stable = current;

        /* Pull-up: nhan nut = LOW. Moi lan nhan chi dao 1 lan. */
        if (current == GPIO_PIN_RESET) {
            Fan_SetMode(fan, (fan->mode == FAN_MODE_MANUAL)
                              ? FAN_MODE_AUTO : FAN_MODE_MANUAL);
        }
    }
}

//void Fan_AutoControl(Fan_HandleTypeDef *fan, float dust_density, float threshold)
//{
//    uint16_t target;
//
//    if (fan == NULL || fan->mode != FAN_MODE_AUTO) return;
//    if (!(dust_density >= 0.0f)) return; /* Am/NaN: bo qua */
//
//    /* Nguong VI DU: can chinh theo don vi va hieu chuan cam bien. */
//    if      (dust_density < threshold - 135.0f)  target = 0;
//    else if (dust_density < threshold - 115.0f)  target = 250;
//    else if (dust_density < threshold - 75.0f)   target = 500;
//    else if (dust_density < threshold)           target = 750;
//    else                                                      target = 999;
//
//    if (fan->ccr != target)
//        Fan_SetCCR(fan, target);
//}
void Fan_AutoControl(Fan_HandleTypeDef *fan, float dust_density, float threshold)
{
    uint16_t target;

    if (fan == NULL || fan->mode != FAN_MODE_AUTO) return;
    if (!(dust_density >= 0.0f)) return; /* Am/NaN: bo qua */

    if (!(threshold > 0.0f)) return;     /* nguong khong hop le: bo qua */

    /* Toc do quat theo TI LE bui / nguong (nguong cai bang nut tren man).
     * Dung ti le thay vi tru hang so -> nguong nho (vd 50 ug/m3) van chay dung.
     *   < 10% nguong  -> tat
     *   < 25% nguong  -> 25%
     *   < 50% nguong  -> 50%
     *   < 100% nguong -> 75%
     *   >= nguong     -> 100% */
    if      (dust_density < threshold * 0.10f)  target = 0;
    else if (dust_density < threshold * 0.25f)  target = 250;
    else if (dust_density < threshold * 0.50f)  target = 500;
    else if (dust_density < threshold)          target = 750;
    else                                        target = FAN_PWM_MAX_CCR;

    if (fan->ccr != target)
        Fan_SetCCR(fan, target);
}

/* Nhan "500\n" hoac "CCR:500\n".
   Chi nhan CCR khi MANUAL. Chuyen mode chi bang nut nhan. */
static void Fan_ParseCommand(Fan_HandleTypeDef *fan)
{
    const char *p;
    uint32_t value = 0;

    if (fan->mode != FAN_MODE_MANUAL) return;

    fan->rx_buffer[fan->rx_length] = '\0';
    p = fan->rx_buffer;
    if (strncmp(p, "CCR:", 4) == 0) p += 4;
    if (*p == '\0') return;

    while (*p != '\0') {
        if (*p < '0' || *p > '9') return;
        value = value * 10U + (uint32_t)(*p - '0');
        if (value > FAN_PWM_MAX_CCR) return;
        p++;
    }
    Fan_SetCCR(fan, (uint16_t)value);
}

void Fan_ProcessBluetooth(Fan_HandleTypeDef *fan)
{
    uint8_t ch;

    if (fan == NULL || fan->bluetooth == NULL)
        return;

    HAL_StatusTypeDef status =
        HC06_ReceiveByte(fan->bluetooth, &ch, 1);

    if (status != HAL_OK)
        return;

    /* Tạm thời đặt breakpoint tại đây */
    if (ch == '\n' || ch == '\r')
    {
        if (!fan->rx_discard && fan->rx_length > 0)
            Fan_ParseCommand(fan);

        fan->rx_length = 0;
        fan->rx_discard = 0;
        return;
    }

    if (fan->rx_discard)
        return;

    if (fan->rx_length < FAN_RX_SIZE - 1U)
    {
        fan->rx_buffer[fan->rx_length++] = (char)ch;
    }
    else
    {
        fan->rx_length = 0;
        fan->rx_discard = 1;
    }
}

