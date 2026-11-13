#include "dustsensor.h"
#include <stddef.h>

static uint32_t dust_cycles_per_us = 0U;

static void Dust_WaitFrom(uint32_t start, uint32_t microseconds)
{
    const uint32_t target = dust_cycles_per_us * microseconds;
    while ((uint32_t)(DWT->CYCCNT - start) < target)
    {
        __NOP();
    }
}

void Dust_Init(Dust_HandleTypeDef *dust, ADC_HandleTypeDef *hadc)
{
    if (dust == NULL || hadc == NULL) return;

    dust->hadc = hadc;
    dust->adc_raw = 0U;
    dust->adc_total = 0U;
    dust->adc_count = 0U;
    dust->adc_avg = 0.0f;
    dust->voltage = 0.0f;
    dust->Voc = DUST_VOC_DEFAULT;
    dust->dust_density = 0.0f;
    dust->dust_density_raw = 0.0f;
    dust->dust_density_ema = 0.0f;
    dust->filter_initialized = 0U;
    dust->initialized = 0U;

    /* Switch LED off while idle. */
    HAL_GPIO_WritePin(DUST_LED_GPIO_Port, DUST_LED_Pin, GPIO_PIN_SET);

    dust_cycles_per_us = SystemCoreClock / 1000000U;
    if (dust_cycles_per_us == 0U) return;

    /* STM32F407 Cortex-M4 DWT cycle counter. */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    dust->initialized =
        (DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk) ? 1U : 0U;
}

uint8_t Dust_Sampling(Dust_HandleTypeDef *dust)
{
    uint32_t value = 0U;
    uint8_t valid = 0U;

    if (dust == NULL || dust->hadc == NULL || !dust->initialized)
        return 0U;

    /* Avoid unnecessary ADC work until the current average is consumed. */
    if (dust->adc_count >= DUST_AVG_SAMPLES)
        return 0U;

    /* LED ON (active LOW). Sample around 280 us from the pulse start. */
    HAL_GPIO_WritePin(DUST_LED_GPIO_Port, DUST_LED_Pin, GPIO_PIN_RESET);
    const uint32_t start = DWT->CYCCNT;
    Dust_WaitFrom(start, 280U);

    if (HAL_ADC_Start(dust->hadc) == HAL_OK)
    {
        if (HAL_ADC_PollForConversion(dust->hadc, 1U) == HAL_OK)
        {
            value = HAL_ADC_GetValue(dust->hadc);
            valid = 1U;
        }
        HAL_ADC_Stop(dust->hadc);
    }

    /* LED ON for at least 320 us; HAL ADC calls may extend this pulse. */
    Dust_WaitFrom(start, 320U);
    HAL_GPIO_WritePin(DUST_LED_GPIO_Port, DUST_LED_Pin, GPIO_PIN_SET);

    if (!valid) return 0U;

    dust->adc_raw = value;
    dust->adc_total += value;
    dust->adc_count++;
    return 1U;
}

uint8_t Dust_Read(Dust_HandleTypeDef *dust)
{
    if (dust == NULL || !dust->initialized ||
        dust->adc_count < DUST_AVG_SAMPLES)
        return 0U;

    dust->adc_avg = (float)dust->adc_total / (float)dust->adc_count;
    dust->voltage =
        (dust->adc_avg * DUST_ADC_VREF / DUST_ADC_MAX)
        * DUST_ADC_VOLTAGE_RATIO;

    float delta_voltage = dust->voltage - dust->Voc;
    if (delta_voltage < 0.0f) delta_voltage = 0.0f;

    /* Estimate only: GP2Y1014AU0F is not a calibrated PM2.5 sensor. */
    dust->dust_density_raw = (delta_voltage / DUST_K) * 1000.0f;

    if (!dust->filter_initialized)
    {
        /* Start display at zero, avoiding a first-reading jump. */
        dust->dust_density_ema = dust->dust_density_raw;
        dust->dust_density = 0.0f;
        dust->filter_initialized = 1U;
    }
    else
    {
        dust->dust_density_ema =
            DUST_EMA_ALPHA * dust->dust_density_raw +
            (1.0f - DUST_EMA_ALPHA) * dust->dust_density_ema;
    }

    float step = dust->dust_density_ema - dust->dust_density;
    if (step > DUST_MAX_STEP) step = DUST_MAX_STEP;
    if (step < -DUST_MAX_STEP) step = -DUST_MAX_STEP;

    dust->dust_density += step;
    if (dust->dust_density < 0.0f) dust->dust_density = 0.0f;

    dust->adc_total = 0U;
    dust->adc_count = 0U;
    return 1U;
}

