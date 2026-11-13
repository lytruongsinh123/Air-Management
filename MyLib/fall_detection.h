#ifndef FALL_DETECTION_H
#define FALL_DETECTION_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f4xx_hal.h"
#include <stdint.h>

/*
 * Fall detection using ADXL346 over SPI (4-wire).
 * Target: STM32F411 + STM32 HAL.
 *
 * IMPORTANT:
 * The pictured breakout is marked ADXL362/346 and is a shared PCB design.
 * This driver is for the ADXL346 IC only.
 *
 * SPI requirements (ADXL346):
 *   - Mode 3: CPOL = 1 (High), CPHA = 1 (2nd edge)
 *   - MSB first, 8-bit data
 *   - SCLK <= 5 MHz
 *   - CS is driven by software (GPIO output, idle HIGH)
 *
 * Wiring (example, SPI1 on STM32F411):
 *   ADXL346 CS        -> PA4 (GPIO output)
 *   ADXL346 SCL/SCLK  -> PA5 (SPI1_SCK)
 *   ADXL346 SDO       -> PA6 (SPI1_MISO)
 *   ADXL346 SDA/SDI   -> PA7 (SPI1_MOSI)
 */

typedef enum
{
    FALL_STATE_IDLE = 0,
    FALL_STATE_FREE_FALL,
    FALL_STATE_IMPACT,
    FALL_STATE_INACTIVITY,
    FALL_STATE_DETECTED
} FallDetection_State_t;

typedef struct
{
    float free_fall_threshold_g;       /* Default: 0.50 g */
    float impact_threshold_g;          /* Default: 2.00 g */
    float inactivity_delta_g;          /* Default: 0.15 g/sample */

    uint32_t free_fall_min_ms;         /* Default: 50 ms */
    uint32_t impact_timeout_ms;        /* Default: 2000 ms */
    uint32_t inactivity_duration_ms;   /* Default: 1500 ms */
} FallDetection_Config_t;

typedef struct
{
    SPI_HandleTypeDef *hspi;
    GPIO_TypeDef *cs_port;
    uint16_t cs_pin;

    FallDetection_Config_t config;
    FallDetection_State_t state;

    float ax_g;
    float ay_g;
    float az_g;
    float magnitude_g;

    float prev_ax_g;
    float prev_ay_g;
    float prev_az_g;

    uint32_t free_fall_start_ms;
    uint32_t impact_start_ms;
    uint32_t inactivity_start_ms;

    uint8_t inactivity_timer_started;
    uint8_t initialized;
} FallDetection_Handle_t;

/**
 * @brief Initialize ADXL346 over SPI.
 * @param dev      Module handle.
 * @param hspi     Pointer to SPI handle, e.g. &hspi1 (Mode 3, <= 5 MHz).
 * @param cs_port  GPIO port of the CS pin, e.g. GPIOA.
 * @param cs_pin   GPIO pin of the CS pin, e.g. GPIO_PIN_4.
 */
HAL_StatusTypeDef FallDetection_Init(FallDetection_Handle_t *dev,
                                     SPI_HandleTypeDef *hspi,
                                     GPIO_TypeDef *cs_port,
                                     uint16_t cs_pin);

/**
 * @brief Read XYZ acceleration and update fall state machine.
 *        Call periodically, preferably every 10 ms (100 Hz).
 */
HAL_StatusTypeDef FallDetection_Update(FallDetection_Handle_t *dev);

/** @brief Return 1 when a fall is confirmed, otherwise 0. */
uint8_t FallDetection_IsDetected(const FallDetection_Handle_t *dev);

/** @brief Return current state. */
FallDetection_State_t FallDetection_GetState(const FallDetection_Handle_t *dev);

/** @brief Read latest acceleration magnitude in g. */
float FallDetection_GetMagnitudeG(const FallDetection_Handle_t *dev);

/** @brief Load default thresholds and durations. */
void FallDetection_SetDefaultConfig(FallDetection_Handle_t *dev);

/** @brief Apply a valid user configuration. */
void FallDetection_SetConfig(FallDetection_Handle_t *dev,
                             const FallDetection_Config_t *config);

/** @brief Clear latched alarm and restart detection. */
void FallDetection_Reset(FallDetection_Handle_t *dev);

#ifdef __cplusplus
}
#endif

#endif /* FALL_DETECTION_H */
