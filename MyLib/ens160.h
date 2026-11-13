#ifndef ENS160_H_
#define ENS160_H_

#include "main.h"
#include <stdint.h>

#define ENS160_I2C_ADDR_0       (0x52U << 1)
#define ENS160_I2C_ADDR_1       (0x53U << 1)
#define AHT21_I2C_ADDR         (0x38U << 1)

#define ENS160_REG_PART_ID      0x00U
#define ENS160_REG_OPMODE       0x10U
#define ENS160_REG_COMMAND      0x12U
#define ENS160_REG_TEMP_IN      0x13U
#define ENS160_REG_RH_IN        0x15U
#define ENS160_REG_DATA_STATUS  0x20U
#define ENS160_REG_DATA_AQI     0x21U
#define ENS160_REG_DATA_TVOC    0x22U
#define ENS160_REG_DATA_ECO2    0x24U

#define ENS160_OPMODE_RESET     0xF0U
#define ENS160_OPMODE_IDLE      0x01U
#define ENS160_OPMODE_STD       0x02U

#define ENS160_STATUS_NORMAL    0U
#define ENS160_STATUS_WARMUP    1U
#define ENS160_STATUS_STARTUP   2U
#define ENS160_STATUS_INVALID   3U

typedef struct {
    I2C_HandleTypeDef *hi2c;
    uint8_t i2c_addr;
    uint8_t aqi;
    uint16_t tvoc;
    uint16_t eco2;
    uint8_t status;
    uint8_t initialized;
    uint8_t data_valid;

    /* AHT21 on the same I2C bus */
    float humidity;
    uint8_t aht21_initialized;
    uint8_t aht21_data_valid;
} ENS160_HandleTypeDef;

void ENS160_Init(ENS160_HandleTypeDef *dev, I2C_HandleTypeDef *hi2c);
void ENS160_Read(ENS160_HandleTypeDef *dev);
uint8_t ENS160_SetTempHum(ENS160_HandleTypeDef *dev, float temp_c, float hum_rh);

/* Returns 0 on success, 1 on failure. */
void ENS160_ReadAHT21(ENS160_HandleTypeDef *dev);

#endif /* ENS160_H_ */

