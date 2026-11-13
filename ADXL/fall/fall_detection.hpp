#ifndef FALL_DETECTION_HPP
#define FALL_DETECTION_HPP

#include <Arduino.h>
#include <SPI.h>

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
    SPIClass *spi;
    uint8_t cs_pin;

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

bool FallDetection_Init(FallDetection_Handle_t *dev, SPIClass *spiBus, uint8_t csPin);
bool FallDetection_Update(FallDetection_Handle_t *dev);
uint8_t FallDetection_IsDetected(const FallDetection_Handle_t *dev);
FallDetection_State_t FallDetection_GetState(const FallDetection_Handle_t *dev);
float FallDetection_GetMagnitudeG(const FallDetection_Handle_t *dev);
void FallDetection_SetDefaultConfig(FallDetection_Handle_t *dev);
void FallDetection_SetConfig(FallDetection_Handle_t *dev, const FallDetection_Config_t *config);
void FallDetection_Reset(FallDetection_Handle_t *dev);

#endif /* FALL_DETECTION_HPP */