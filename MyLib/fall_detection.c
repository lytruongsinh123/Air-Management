#include "fall_detection.h"

#include <math.h>
#include <string.h>

/* ADXL346 register map */
#define ADXL346_REG_DEVID_AD       0x00U
#define ADXL346_REG_BW_RATE        0x2CU
#define ADXL346_REG_POWER_CTL      0x2DU
#define ADXL346_REG_DATA_FORMAT    0x31U
#define ADXL346_REG_DATAX0         0x32U

#define ADXL346_DEVID_VALUE        0xE6U

/* SPI command byte bits */
#define ADXL346_SPI_READ           0x80U   /* bit7: 1 = read, 0 = write */
#define ADXL346_SPI_MULTI_BYTE     0x40U   /* bit6: 1 = auto-increment address */
#define ADXL346_SPI_ADDR_MASK      0x3FU   /* bit5..0: register address */

/* Configuration values */
#define ADXL346_BW_RATE_100_HZ     0x0AU
/* SPI bit (bit6) = 0 -> 4-wire SPI, FULL_RES = 1, range = +/-8g */
#define ADXL346_DATA_FORMAT_8G_FULL_RES 0x0AU
#define ADXL346_POWER_MEASURE      0x08U

#define ADXL346_TIMEOUT_MS         100U
#define ADXL346_SENSITIVITY_G_LSB  0.004f

/* Debug: xem trong Live Expressions */
volatile uint8_t adxl_dbg_devid = 0U;          /* ADXL346 phai la 0xE6 */
volatile HAL_StatusTypeDef adxl_dbg_status = HAL_OK;
volatile uint8_t adxl_dbg_step = 0U;           /* buoc Init bi loi */

static inline void ADXL346_CS_Low(FallDetection_Handle_t *dev)
{
    HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_RESET);
}

static inline void ADXL346_CS_High(FallDetection_Handle_t *dev)
{
    HAL_GPIO_WritePin(dev->cs_port, dev->cs_pin, GPIO_PIN_SET);
}

static HAL_StatusTypeDef ADXL346_WriteReg(FallDetection_Handle_t *dev,
                                          uint8_t reg,
                                          uint8_t value)
{
    HAL_StatusTypeDef status;
    uint8_t tx[2];

    tx[0] = (uint8_t)(reg & ADXL346_SPI_ADDR_MASK);   /* R/W = 0, MB = 0 */
    tx[1] = value;

    ADXL346_CS_Low(dev);
    status = HAL_SPI_Transmit(dev->hspi, tx, 2U, ADXL346_TIMEOUT_MS);
    ADXL346_CS_High(dev);

    return status;
}

static HAL_StatusTypeDef ADXL346_ReadRegs(FallDetection_Handle_t *dev,
                                          uint8_t reg,
                                          uint8_t *data,
                                          uint16_t length)
{
    HAL_StatusTypeDef status;
    uint8_t cmd;

    if ((data == NULL) || (length == 0U))
    {
        return HAL_ERROR;
    }

    cmd = (uint8_t)(ADXL346_SPI_READ | (reg & ADXL346_SPI_ADDR_MASK));
    if (length > 1U)
    {
        cmd |= ADXL346_SPI_MULTI_BYTE;
    }

    ADXL346_CS_Low(dev);
    status = HAL_SPI_Transmit(dev->hspi, &cmd, 1U, ADXL346_TIMEOUT_MS);
    if (status == HAL_OK)
    {
        status = HAL_SPI_Receive(dev->hspi, data, length, ADXL346_TIMEOUT_MS);
    }
    ADXL346_CS_High(dev);

    return status;
}

static float FallDetection_VectorMagnitude(float x, float y, float z)
{
    return sqrtf((x * x) + (y * y) + (z * z));
}

void FallDetection_SetDefaultConfig(FallDetection_Handle_t *dev)
{
    if (dev == NULL)
    {
        return;
    }

    dev->config.free_fall_threshold_g = 0.50f;
    dev->config.impact_threshold_g = 2.0f;
    dev->config.inactivity_delta_g = 0.15f;

    dev->config.free_fall_min_ms = 50U;
    dev->config.impact_timeout_ms = 2000U;
    dev->config.inactivity_duration_ms = 1500U;
}

void FallDetection_SetConfig(FallDetection_Handle_t *dev,
                             const FallDetection_Config_t *config)
{
    if ((dev == NULL) || (config == NULL))
    {
        return;
    }

    if ((config->free_fall_threshold_g <= 0.0f) ||
        (config->impact_threshold_g <= config->free_fall_threshold_g) ||
        (config->inactivity_delta_g <= 0.0f) ||
        (config->free_fall_min_ms == 0U) ||
        (config->impact_timeout_ms == 0U) ||
        (config->inactivity_duration_ms == 0U))
    {
        return;
    }

    dev->config = *config;
}

HAL_StatusTypeDef FallDetection_Init(FallDetection_Handle_t *dev,
                                     SPI_HandleTypeDef *hspi,
                                     GPIO_TypeDef *cs_port,
                                     uint16_t cs_pin)
{
    uint8_t device_id = 0U;
    HAL_StatusTypeDef status;

    if ((dev == NULL) || (hspi == NULL) || (cs_port == NULL) || (cs_pin == 0U))
    {
        return HAL_ERROR;
    }

    memset(dev, 0, sizeof(*dev));

    dev->hspi = hspi;
    dev->cs_port = cs_port;
    dev->cs_pin = cs_pin;
    dev->state = FALL_STATE_IDLE;

    FallDetection_SetDefaultConfig(dev);

    /* Make sure CS idles high before the first transaction. */
    ADXL346_CS_High(dev);

    /*
     * Enable SPI so SCK is driven to its idle level (HIGH for CPOL=1)
     * before CS goes low. Then clock one dummy byte with CS high so
     * the first real transaction does not see a spurious SCK edge.
     */
    __HAL_SPI_ENABLE(dev->hspi);
    {
        uint8_t dummy = 0xFFU;
        (void)HAL_SPI_Transmit(dev->hspi, &dummy, 1U, ADXL346_TIMEOUT_MS);
    }
    HAL_Delay(2U);

    /* Verify that the connected IC is ADXL346 (DEVID_AD = 0xE6). */
    adxl_dbg_step = 1U;
    status = ADXL346_ReadRegs(dev, ADXL346_REG_DEVID_AD, &device_id, 1U);
    adxl_dbg_devid = device_id;
    adxl_dbg_status = status;
    if (status != HAL_OK)
    {
        return status;
    }

    adxl_dbg_step = 2U;
    if (device_id != ADXL346_DEVID_VALUE)
    {
        return HAL_ERROR;
    }

    /* Set output data rate to 100 Hz. */
    adxl_dbg_step = 3U;
    status = ADXL346_WriteReg(dev,
                              ADXL346_REG_BW_RATE,
                              ADXL346_BW_RATE_100_HZ);
    adxl_dbg_status = status;
    if (status != HAL_OK)
    {
        return status;
    }

    /*
     * SPI = 0 (4-wire), FULL_RES = 1, range = +/-8g.
     * In full-resolution mode, nominal scale factor is 4 mg/LSB.
     */
    status = ADXL346_WriteReg(dev,
                              ADXL346_REG_DATA_FORMAT,
                              ADXL346_DATA_FORMAT_8G_FULL_RES);
    if (status != HAL_OK)
    {
        return status;
    }

    /* Set measurement bit in POWER_CTL. */
    status = ADXL346_WriteReg(dev,
                              ADXL346_REG_POWER_CTL,
                              ADXL346_POWER_MEASURE);
    if (status != HAL_OK)
    {
        return status;
    }

    HAL_Delay(10U);
    dev->initialized = 1U;

    return HAL_OK;
}

static void FallDetection_UpdateStateMachine(FallDetection_Handle_t *dev,
                                             uint32_t now_ms)
{
    uint32_t elapsed_ms;

    switch (dev->state)
    {
        case FALL_STATE_IDLE:
        {
            if (dev->magnitude_g <= dev->config.free_fall_threshold_g)
            {
                dev->free_fall_start_ms = now_ms;
                dev->state = FALL_STATE_FREE_FALL;
            }
            break;
        }

        case FALL_STATE_FREE_FALL:
        {
            elapsed_ms = now_ms - dev->free_fall_start_ms;

            if (dev->magnitude_g >= dev->config.impact_threshold_g)
            {
                if (elapsed_ms >= dev->config.free_fall_min_ms)
                {
                    dev->impact_start_ms = now_ms;
                    dev->inactivity_timer_started = 0U;
                    dev->state = FALL_STATE_IMPACT;
                }
                else
                {
                    dev->state = FALL_STATE_IDLE;
                }
            }
            else if (elapsed_ms > dev->config.impact_timeout_ms)
            {
                dev->state = FALL_STATE_IDLE;
            }
            else if ((dev->magnitude_g > dev->config.free_fall_threshold_g) &&
                     (elapsed_ms < dev->config.free_fall_min_ms))
            {
                /* Low acceleration did not last long enough to be free-fall. */
                dev->state = FALL_STATE_IDLE;
            }
            break;
        }

        case FALL_STATE_IMPACT:
        {
            /* Save the first post-impact sample before checking inactivity. */
            dev->prev_ax_g = dev->ax_g;
            dev->prev_ay_g = dev->ay_g;
            dev->prev_az_g = dev->az_g;
            dev->inactivity_timer_started = 0U;
            dev->state = FALL_STATE_INACTIVITY;
            break;
        }

        case FALL_STATE_INACTIVITY:
        {
            float dx = dev->ax_g - dev->prev_ax_g;
            float dy = dev->ay_g - dev->prev_ay_g;
            float dz = dev->az_g - dev->prev_az_g;
            float delta_g = FallDetection_VectorMagnitude(dx, dy, dz);

            dev->prev_ax_g = dev->ax_g;
            dev->prev_ay_g = dev->ay_g;
            dev->prev_az_g = dev->az_g;

            if ((now_ms - dev->impact_start_ms) >
                dev->config.impact_timeout_ms)
            {
                dev->state = FALL_STATE_IDLE;
                dev->inactivity_timer_started = 0U;
                break;
            }

            if (delta_g <= dev->config.inactivity_delta_g)
            {
                if (dev->inactivity_timer_started == 0U)
                {
                    dev->inactivity_start_ms = now_ms;
                    dev->inactivity_timer_started = 1U;
                }
                else if ((now_ms - dev->inactivity_start_ms) >=
                         dev->config.inactivity_duration_ms)
                {
                    dev->state = FALL_STATE_DETECTED;
                }
            }
            else
            {
                /* Any significant movement restarts the inactivity timer. */
                dev->inactivity_timer_started = 0U;
            }
            break;
        }

        case FALL_STATE_DETECTED:
        default:
        {
            /* Alarm remains latched until FallDetection_Reset(). */
            break;
        }
    }
}

HAL_StatusTypeDef FallDetection_Update(FallDetection_Handle_t *dev)
{
    uint8_t raw[6];
    int16_t raw_x;
    int16_t raw_y;
    int16_t raw_z;
    HAL_StatusTypeDef status;

    if ((dev == NULL) || (dev->initialized == 0U))
    {
        return HAL_ERROR;
    }

    /*
     * Read DATAX0..DATAZ1 in one burst (multi-byte SPI read, MB = 1).
     * ADXL346 data registers are signed 16-bit, little-endian.
     */
    status = ADXL346_ReadRegs(dev, ADXL346_REG_DATAX0, raw, sizeof(raw));
    if (status != HAL_OK)
    {
        return status;
    }

    raw_x = (int16_t)((uint16_t)raw[0] | ((uint16_t)raw[1] << 8));
    raw_y = (int16_t)((uint16_t)raw[2] | ((uint16_t)raw[3] << 8));
    raw_z = (int16_t)((uint16_t)raw[4] | ((uint16_t)raw[5] << 8));

    dev->ax_g = (float)raw_x * ADXL346_SENSITIVITY_G_LSB;
    dev->ay_g = (float)raw_y * ADXL346_SENSITIVITY_G_LSB;
    dev->az_g = (float)raw_z * ADXL346_SENSITIVITY_G_LSB;

    dev->magnitude_g = FallDetection_VectorMagnitude(dev->ax_g,
                                                      dev->ay_g,
                                                      dev->az_g);

    FallDetection_UpdateStateMachine(dev, HAL_GetTick());

    return HAL_OK;
}

uint8_t FallDetection_IsDetected(const FallDetection_Handle_t *dev)
{
    return ((dev != NULL) && (dev->state == FALL_STATE_DETECTED)) ? 1U : 0U;
}

FallDetection_State_t FallDetection_GetState(const FallDetection_Handle_t *dev)
{
    return (dev != NULL) ? dev->state : FALL_STATE_IDLE;
}

float FallDetection_GetMagnitudeG(const FallDetection_Handle_t *dev)
{
    return (dev != NULL) ? dev->magnitude_g : 0.0f;
}

void FallDetection_Reset(FallDetection_Handle_t *dev)
{
    if (dev == NULL)
    {
        return;
    }

    dev->state = FALL_STATE_IDLE;
    dev->free_fall_start_ms = 0U;
    dev->impact_start_ms = 0U;
    dev->inactivity_start_ms = 0U;
    dev->inactivity_timer_started = 0U;
}
