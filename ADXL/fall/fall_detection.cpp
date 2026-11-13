#include <Arduino.h>
#include <SPI.h>
#include <string.h>
#include <math.h>
#include "fall_detection.hpp"

/* ADXL346 Register Map */
#define ADXL346_REG_DEVID_AD       0x00U
#define ADXL346_REG_BW_RATE        0x2CU
#define ADXL346_REG_POWER_CTL      0x2DU
#define ADXL346_REG_DATA_FORMAT    0x31U
#define ADXL346_REG_DATAX0         0x32U

#define ADXL346_DEVID_VALUE        0xE6U

/* SPI Command Bits */
#define ADXL346_SPI_READ           0x80U
#define ADXL346_SPI_MULTI_BYTE     0x40U
#define ADXL346_SPI_ADDR_MASK      0x3FU

#define ADXL346_BW_RATE_100_HZ     0x0AU
#define ADXL346_DATA_FORMAT_8G_FULL_RES 0x0AU   /* SPI 4 dây, FULL_RES, +/-8g */
#define ADXL346_POWER_MEASURE      0x08U
#define ADXL346_SENSITIVITY_G_LSB  0.004f

/* SPI Mode 3 (CPOL=1, CPHA=1), 2 MHz (ADXL346 tối đa 5 MHz) */
static SPISettings adxlSpiSettings(2000000, MSBFIRST, SPI_MODE3);

static inline void ADXL346_CS_Low(FallDetection_Handle_t *dev)  { digitalWrite(dev->cs_pin, LOW); }
static inline void ADXL346_CS_High(FallDetection_Handle_t *dev) { digitalWrite(dev->cs_pin, HIGH); }

static bool ADXL346_WriteReg(FallDetection_Handle_t *dev, uint8_t reg, uint8_t value) {
    uint8_t cmd = reg & ADXL346_SPI_ADDR_MASK;

    dev->spi->beginTransaction(adxlSpiSettings);
    ADXL346_CS_Low(dev);
    dev->spi->transfer(cmd);
    dev->spi->transfer(value);
    ADXL346_CS_High(dev);
    dev->spi->endTransaction();
    return true;
}

static bool ADXL346_ReadRegs(FallDetection_Handle_t *dev, uint8_t reg, uint8_t *data, uint16_t length) {
    if (data == NULL || length == 0) return false;

    uint8_t cmd = ADXL346_SPI_READ | (reg & ADXL346_SPI_ADDR_MASK);
    if (length > 1U) cmd |= ADXL346_SPI_MULTI_BYTE;

    dev->spi->beginTransaction(adxlSpiSettings);
    ADXL346_CS_Low(dev);
    dev->spi->transfer(cmd);
    for (uint16_t i = 0; i < length; i++) {
        data[i] = dev->spi->transfer(0x00);
    }
    ADXL346_CS_High(dev);
    dev->spi->endTransaction();
    return true;
}

static float FallDetection_VectorMagnitude(float x, float y, float z) {
    return sqrtf((x * x) + (y * y) + (z * z));
}

void FallDetection_SetDefaultConfig(FallDetection_Handle_t *dev) {
    if (dev == NULL) return;
    dev->config.free_fall_threshold_g  = 0.50f;
    dev->config.impact_threshold_g     = 2.0f;
    dev->config.inactivity_delta_g     = 0.15f;
    dev->config.free_fall_min_ms       = 50U;
    dev->config.impact_timeout_ms      = 2000U;
    dev->config.inactivity_duration_ms = 1500U;
}

/* Đã khai báo trong .hpp nhưng bản gốc chưa viết -> bổ sung */
void FallDetection_SetConfig(FallDetection_Handle_t *dev, const FallDetection_Config_t *config) {
    if (dev == NULL || config == NULL) return;
    dev->config = *config;
}

bool FallDetection_Init(FallDetection_Handle_t *dev, SPIClass *spiBus, uint8_t csPin) {
    uint8_t device_id = 0U;

    if (dev == NULL || spiBus == NULL) return false;

    memset(dev, 0, sizeof(*dev));
    dev->spi = spiBus;
    dev->cs_pin = csPin;
    dev->state = FALL_STATE_IDLE;

    pinMode(dev->cs_pin, OUTPUT);
    ADXL346_CS_High(dev);

    FallDetection_SetDefaultConfig(dev);
    delay(10);

    /* Kiểm tra ID ADXL346 (0xE6) */
    ADXL346_ReadRegs(dev, ADXL346_REG_DEVID_AD, &device_id, 1U);
    if (device_id != ADXL346_DEVID_VALUE) {
        Serial.printf("[ADXL346] DEVID = 0x%02X (mong doi 0xE6)\n", device_id);
        return false;
    }

    /* ODR 100 Hz, +/-8g Full Res, bật đo */
    ADXL346_WriteReg(dev, ADXL346_REG_BW_RATE, ADXL346_BW_RATE_100_HZ);
    ADXL346_WriteReg(dev, ADXL346_REG_DATA_FORMAT, ADXL346_DATA_FORMAT_8G_FULL_RES);
    ADXL346_WriteReg(dev, ADXL346_REG_POWER_CTL, ADXL346_POWER_MEASURE);

    delay(10);
    dev->initialized = 1U;
    return true;
}

static void FallDetection_UpdateStateMachine(FallDetection_Handle_t *dev, uint32_t now_ms) {
    uint32_t elapsed_ms;

    switch (dev->state) {
        case FALL_STATE_IDLE:
            if (dev->magnitude_g <= dev->config.free_fall_threshold_g) {
                dev->free_fall_start_ms = now_ms;
                dev->state = FALL_STATE_FREE_FALL;
            }
            break;

        case FALL_STATE_FREE_FALL:
            elapsed_ms = now_ms - dev->free_fall_start_ms;
            if (dev->magnitude_g >= dev->config.impact_threshold_g) {
                if (elapsed_ms >= dev->config.free_fall_min_ms) {
                    dev->impact_start_ms = now_ms;
                    dev->inactivity_timer_started = 0U;
                    dev->state = FALL_STATE_IMPACT;
                } else {
                    dev->state = FALL_STATE_IDLE;
                }
            } else if (elapsed_ms > dev->config.impact_timeout_ms) {
                dev->state = FALL_STATE_IDLE;
            } else if ((dev->magnitude_g > dev->config.free_fall_threshold_g) &&
                       (elapsed_ms < dev->config.free_fall_min_ms)) {
                dev->state = FALL_STATE_IDLE;
            }
            break;

        case FALL_STATE_IMPACT:
            dev->prev_ax_g = dev->ax_g;
            dev->prev_ay_g = dev->ay_g;
            dev->prev_az_g = dev->az_g;
            dev->inactivity_timer_started = 0U;
            dev->state = FALL_STATE_INACTIVITY;
            break;

        case FALL_STATE_INACTIVITY: {
            float dx = dev->ax_g - dev->prev_ax_g;
            float dy = dev->ay_g - dev->prev_ay_g;
            float dz = dev->az_g - dev->prev_az_g;
            float delta_g = FallDetection_VectorMagnitude(dx, dy, dz);

            dev->prev_ax_g = dev->ax_g;
            dev->prev_ay_g = dev->ay_g;
            dev->prev_az_g = dev->az_g;

            if ((now_ms - dev->impact_start_ms) > dev->config.impact_timeout_ms) {
                dev->state = FALL_STATE_IDLE;
                dev->inactivity_timer_started = 0U;
                break;
            }

            if (delta_g <= dev->config.inactivity_delta_g) {
                if (dev->inactivity_timer_started == 0U) {
                    dev->inactivity_start_ms = now_ms;
                    dev->inactivity_timer_started = 1U;
                } else if ((now_ms - dev->inactivity_start_ms) >= dev->config.inactivity_duration_ms) {
                    dev->state = FALL_STATE_DETECTED;
                }
            } else {
                dev->inactivity_timer_started = 0U;
            }
            break;
        }

        case FALL_STATE_DETECTED:
        default:
            break;
    }
}

bool FallDetection_Update(FallDetection_Handle_t *dev) {
    uint8_t raw[6];
    int16_t raw_x, raw_y, raw_z;

    if (dev == NULL || dev->initialized == 0U) return false;

    if (!ADXL346_ReadRegs(dev, ADXL346_REG_DATAX0, raw, sizeof(raw))) return false;

    raw_x = (int16_t)((uint16_t)raw[0] | ((uint16_t)raw[1] << 8));
    raw_y = (int16_t)((uint16_t)raw[2] | ((uint16_t)raw[3] << 8));
    raw_z = (int16_t)((uint16_t)raw[4] | ((uint16_t)raw[5] << 8));

    dev->ax_g = (float)raw_x * ADXL346_SENSITIVITY_G_LSB;
    dev->ay_g = (float)raw_y * ADXL346_SENSITIVITY_G_LSB;
    dev->az_g = (float)raw_z * ADXL346_SENSITIVITY_G_LSB;

    dev->magnitude_g = FallDetection_VectorMagnitude(dev->ax_g, dev->ay_g, dev->az_g);

    FallDetection_UpdateStateMachine(dev, millis());
    return true;
}

uint8_t FallDetection_IsDetected(const FallDetection_Handle_t *dev) {
    return ((dev != NULL) && (dev->state == FALL_STATE_DETECTED)) ? 1U : 0U;
}

FallDetection_State_t FallDetection_GetState(const FallDetection_Handle_t *dev) {
    return (dev != NULL) ? dev->state : FALL_STATE_IDLE;
}

float FallDetection_GetMagnitudeG(const FallDetection_Handle_t *dev) {
    return (dev != NULL) ? dev->magnitude_g : 0.0f;
}

void FallDetection_Reset(FallDetection_Handle_t *dev) {
    if (dev == NULL) return;
    dev->state = FALL_STATE_IDLE;
    dev->free_fall_start_ms = 0U;
    dev->impact_start_ms = 0U;
    dev->inactivity_start_ms = 0U;
    dev->inactivity_timer_started = 0U;
}