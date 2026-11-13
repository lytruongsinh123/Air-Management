#ifndef DUSTSENSOR_H_
#define DUSTSENSOR_H_

#include "main.h"
#include <stdint.h>

/* GP2Y1014AU0F: LED active LOW, as in the original project. */
#define DUST_LED_Pin1                 DUST_LED_Pin
#define DUST_LED_GPIO_Port1           DUST_LED_GPIO_Port

#define DUST_AVG_SAMPLES             10U
#define DUST_ADC_VREF                3.3f
#define DUST_ADC_MAX                 4095.0f
/* Vo sensor / voltage measured at ADC. Adjust if using a voltage divider. */
#define DUST_ADC_VOLTAGE_RATIO       1.0f
/* Calibration placeholders, NOT guaranteed sensor calibration. */
#define DUST_K                       0.5f   /* V per mg/m^3 */
#define DUST_VOC_DEFAULT             0.6f   /* zero-dust output voltage */

/* Filtering: at ~10 samples/s and 10 samples per reading, updates ~100 ms. */
#define DUST_EMA_ALPHA               0.20f
#define DUST_MAX_STEP                50.0f  /* ug/m^3 per completed reading */

typedef struct
{
    ADC_HandleTypeDef *hadc;
    uint32_t adc_raw;
    uint32_t adc_total;
    uint16_t adc_count;
    float adc_avg;
    float voltage;             /* Estimated sensor Vo in volts */
    float Voc;                 /* Calibrated baseline Vo in volts */
    float dust_density;        /* Smoothed/display value in ug/m^3 */
    float dust_density_raw;    /* Unfiltered estimate in ug/m^3 */
    float dust_density_ema;    /* EMA estimate in ug/m^3 */
    uint8_t filter_initialized;
    uint8_t initialized;
} Dust_HandleTypeDef;

void Dust_Init(Dust_HandleTypeDef *dust, ADC_HandleTypeDef *hadc);
/* Take one ADC sample; call approximately every 10 ms, from a task. */
uint8_t Dust_Sampling(Dust_HandleTypeDef *dust);
/* Return 1 when a fresh averaged reading was calculated, else 0. */
uint8_t Dust_Read(Dust_HandleTypeDef *dust);

#endif /* DUSTSENSOR_H_ */

