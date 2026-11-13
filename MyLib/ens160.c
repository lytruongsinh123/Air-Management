#include "ens160.h"
#include <stddef.h>

#define ENS160_I2C_TIMEOUT_MS 100U
#define ENS160_PART_ID_VALUE  0x0160U
#define AHT21_TIMEOUT_MS      100U

static HAL_StatusTypeDef ENS160_WriteReg(ENS160_HandleTypeDef *dev,
                                         uint8_t reg, uint8_t val)
{
    return HAL_I2C_Mem_Write(dev->hi2c, dev->i2c_addr, reg,
                             I2C_MEMADD_SIZE_8BIT, &val, 1,
                             ENS160_I2C_TIMEOUT_MS);
}

static HAL_StatusTypeDef ENS160_ReadReg(ENS160_HandleTypeDef *dev,
                                        uint8_t reg, uint8_t *val, uint16_t len)
{
    return HAL_I2C_Mem_Read(dev->hi2c, dev->i2c_addr, reg,
                            I2C_MEMADD_SIZE_8BIT, val, len,
                            ENS160_I2C_TIMEOUT_MS);
}

static uint8_t ENS160_CheckPartID(ENS160_HandleTypeDef *dev)
{
    uint8_t id[2] = {0, 0};
    if (ENS160_ReadReg(dev, ENS160_REG_PART_ID, id, 2) != HAL_OK)
        return 0;
    return (((uint16_t)id[0] | ((uint16_t)id[1] << 8)) ==
            ENS160_PART_ID_VALUE) ? 1U : 0U;
}

/* CRC-8: polynomial 0x31, initial value 0xFF. */
static uint8_t AHT21_CRC8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFFU;
    for (uint8_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (uint8_t bit = 0; bit < 8; ++bit)
            crc = (crc & 0x80U) ? (uint8_t)((crc << 1) ^ 0x31U)
                                : (uint8_t)(crc << 1);
    }
    return crc;
}

void ENS160_Init(ENS160_HandleTypeDef *dev, I2C_HandleTypeDef *hi2c)
{
    if (dev == NULL) return;

    dev->hi2c = hi2c;
    dev->i2c_addr = 0;
    dev->aqi = 0;
    dev->tvoc = 0;
    dev->eco2 = 0;
    dev->status = ENS160_STATUS_INVALID;
    dev->initialized = 0;
    dev->data_valid = 0;
    dev->humidity = 0.0f;
    dev->aht21_initialized = 0;
    dev->aht21_data_valid = 0;

    if (hi2c == NULL) return;

    /* Probe AHT21 independently: still usable if ENS160 init fails. */
    if (HAL_I2C_IsDeviceReady(hi2c, AHT21_I2C_ADDR, 3, 100) == HAL_OK) {
        uint8_t status = 0;
        if (HAL_I2C_Master_Receive(hi2c, AHT21_I2C_ADDR,
                                   &status, 1, AHT21_TIMEOUT_MS) == HAL_OK) {
            /* AHT21 calibration bit is bit 3. */
            if ((status & 0x08U) != 0U)
                dev->aht21_initialized = 1;
        }
    }

    dev->i2c_addr = ENS160_I2C_ADDR_1;
    if (!ENS160_CheckPartID(dev)) {
        dev->i2c_addr = ENS160_I2C_ADDR_0;
        if (!ENS160_CheckPartID(dev)) {
            dev->i2c_addr = 0;
            return;
        }
    }

    if (ENS160_WriteReg(dev, ENS160_REG_OPMODE,
                        ENS160_OPMODE_RESET) != HAL_OK) return;
    HAL_Delay(50);

    if (ENS160_WriteReg(dev, ENS160_REG_OPMODE,
                        ENS160_OPMODE_IDLE) != HAL_OK) return;
    HAL_Delay(10);

    if (ENS160_WriteReg(dev, ENS160_REG_COMMAND, 0xCCU) != HAL_OK)
        return;
    HAL_Delay(10);

    if (ENS160_WriteReg(dev, ENS160_REG_OPMODE,
                        ENS160_OPMODE_STD) != HAL_OK) return;
    HAL_Delay(20);

    uint8_t opmode = 0;
    if (ENS160_ReadReg(dev, ENS160_REG_OPMODE, &opmode, 1) != HAL_OK)
        return;
    if (opmode != ENS160_OPMODE_STD) return;

    dev->initialized = 1;
}

void ENS160_Read(ENS160_HandleTypeDef *dev)
{
    if (dev == NULL || dev->hi2c == NULL || !dev->initialized)
        return;

    uint8_t st = 0;
    if (ENS160_ReadReg(dev, ENS160_REG_DATA_STATUS, &st, 1) != HAL_OK) {
        dev->data_valid = 0;
        return;
    }

    dev->status = (uint8_t)((st >> 2) & 0x03U);
    if ((st & 0x02U) == 0U) return;

    if (dev->status == ENS160_STATUS_INVALID) {
        dev->data_valid = 0;
        return;
    }

    uint8_t buf[5] = {0};
    if (ENS160_ReadReg(dev, ENS160_REG_DATA_AQI, buf, 5) != HAL_OK) {
        dev->data_valid = 0;
        return;
    }

    dev->aqi = buf[0];
    dev->tvoc = (uint16_t)buf[1] | ((uint16_t)buf[2] << 8);
    dev->eco2 = (uint16_t)buf[3] | ((uint16_t)buf[4] << 8);
    dev->data_valid = (dev->status == ENS160_STATUS_NORMAL) ? 1U : 0U;
}

uint8_t ENS160_SetTempHum(ENS160_HandleTypeDef *dev,
                          float temp_c, float hum_rh)
{
    if (dev == NULL || dev->hi2c == NULL || !dev->initialized)
        return 1;

    if (temp_c != temp_c || hum_rh != hum_rh) return 1;
    if (temp_c < -273.15f) temp_c = -273.15f;
    if (temp_c > 750.0f) temp_c = 750.0f;
    if (hum_rh < 0.0f) hum_rh = 0.0f;
    if (hum_rh > 100.0f) hum_rh = 100.0f;

    uint16_t t_raw = (uint16_t)((temp_c + 273.15f) * 64.0f);
    uint16_t h_raw = (uint16_t)(hum_rh * 512.0f);

    uint8_t payload[4] = {
        (uint8_t)(t_raw & 0xFFU),
        (uint8_t)(t_raw >> 8),
        (uint8_t)(h_raw & 0xFFU),
        (uint8_t)(h_raw >> 8)
    };

    return (HAL_I2C_Mem_Write(dev->hi2c, dev->i2c_addr,
                              ENS160_REG_TEMP_IN, I2C_MEMADD_SIZE_8BIT,
                              payload, 4, ENS160_I2C_TIMEOUT_MS)
            == HAL_OK) ? 0U : 1U;
}

void ENS160_ReadAHT21(ENS160_HandleTypeDef *dev)
{
    if (dev == NULL || dev->hi2c == NULL || !dev->aht21_initialized)
        return;

    uint8_t cmd[3] = {0xACU, 0x33U, 0x00U};
    uint8_t data[7] = {0};
    dev->aht21_data_valid = 0;

    if (HAL_I2C_Master_Transmit(dev->hi2c, AHT21_I2C_ADDR,
                                cmd, 3, AHT21_TIMEOUT_MS) != HAL_OK)
        return;

    /* Never call this function while interrupts are disabled. */
    HAL_Delay(80);

    if (HAL_I2C_Master_Receive(dev->hi2c, AHT21_I2C_ADDR,
                               data, 7, AHT21_TIMEOUT_MS) != HAL_OK)
        return;

    if ((data[0] & 0x80U) != 0U) return;
    if ((data[0] & 0x08U) == 0U) return;
    if (AHT21_CRC8(data, 6) != data[6]) return;

    uint32_t raw_humidity = ((uint32_t)data[1] << 12) |
                            ((uint32_t)data[2] << 4) |
                            ((uint32_t)data[3] >> 4);

    float humidity = (float)raw_humidity * 100.0f / 1048576.0f;
    if (humidity < 0.0f || humidity > 100.0f)
        return;

    dev->humidity = humidity;
    dev->aht21_data_valid = 1U;
    return;
}

