#include "bmp280.h"

#include "stm32f4xx_hal_i2c.h"


void BMP280_Init(BMP280_HandleTypedef* bmp, I2C_HandleTypeDef* hi2c)
{
    uint8_t chip_id;
    bmp->i2c = hi2c;
    HAL_StatusTypeDef status;
    /* ================= CHIP ID ================= */
    status = HAL_I2C_Mem_Read(hi2c, BMP280_ADDR, BMP280_ID, I2C_MEMADD_SIZE_8BIT, &chip_id, 1, 100);
    if (status != HAL_OK)
    {
        return;
    }
    if (chip_id != 0x58)
    {
        return;
    }
    /* ================= CALIBRATION ================= */
    BMP280_ReadCallibration(bmp);
    /* ================= CONFIG ================= */
    uint8_t t_sb     = 0;
    uint8_t filter   = 4;
    uint8_t spi3w_en = 0;
    uint8_t config = (t_sb << 5) | (filter << 2) | spi3w_en;
    status = HAL_I2C_Mem_Write(hi2c, BMP280_ADDR, BMP280_CONFIG, I2C_MEMADD_SIZE_8BIT, &config, 1, 100);
    if (status != HAL_OK)
    {
        return;
    }
    /* ================= CTRL_MEAS ================= */
    uint8_t mode   = 3;
    uint8_t osrs_p = 3;
    uint8_t osrs_t = 1;
    uint8_t ctrl_meas = (osrs_t << 5) | (osrs_p << 2) | mode;
    status = HAL_I2C_Mem_Write(hi2c, BMP280_ADDR, BMP280_CTRL_MEAS, I2C_MEMADD_SIZE_8BIT, &ctrl_meas, 1, 100);
    if (status != HAL_OK)
    {
        return;
    }
}

uint8_t ReadDig(BMP280_HandleTypedef* bmp, uint16_t address)
{
    uint8_t dig;
    HAL_I2C_Mem_Read(bmp->i2c, BMP280_ADDR, address, I2C_MEMADD_SIZE_8BIT, &dig, 1, 100);
    return dig;
}

void BMP280_ReadCallibration(BMP280_HandleTypedef* bmp)
{
    uint8_t T1_LSB = ReadDig(bmp, BMP280_REG_DIG_T1_LSB);
    uint8_t T1_MSB = ReadDig(bmp, BMP280_REG_DIG_T1_MSB);
    uint8_t T2_LSB = ReadDig(bmp, BMP280_REG_DIG_T2_LSB);
    uint8_t T2_MSB = ReadDig(bmp, BMP280_REG_DIG_T2_MSB);
    uint8_t T3_LSB = ReadDig(bmp, BMP280_REG_DIG_T3_LSB);
    uint8_t T3_MSB = ReadDig(bmp, BMP280_REG_DIG_T3_MSB);

    uint8_t P1_LSB = ReadDig(bmp, BMP280_REG_DIG_P1_LSB);
    uint8_t P1_MSB = ReadDig(bmp, BMP280_REG_DIG_P1_MSB);
    uint8_t P2_LSB = ReadDig(bmp, BMP280_REG_DIG_P2_LSB);
    uint8_t P2_MSB = ReadDig(bmp, BMP280_REG_DIG_P2_MSB);
    uint8_t P3_LSB = ReadDig(bmp, BMP280_REG_DIG_P3_LSB);
    uint8_t P3_MSB = ReadDig(bmp, BMP280_REG_DIG_P3_MSB);
    uint8_t P4_LSB = ReadDig(bmp, BMP280_REG_DIG_P4_LSB);
    uint8_t P4_MSB = ReadDig(bmp, BMP280_REG_DIG_P4_MSB);
    uint8_t P5_LSB = ReadDig(bmp, BMP280_REG_DIG_P5_LSB);
    uint8_t P5_MSB = ReadDig(bmp, BMP280_REG_DIG_P5_MSB);
    uint8_t P6_LSB = ReadDig(bmp, BMP280_REG_DIG_P6_LSB);
    uint8_t P6_MSB = ReadDig(bmp, BMP280_REG_DIG_P6_MSB);
    uint8_t P7_LSB = ReadDig(bmp, BMP280_REG_DIG_P7_LSB);
    uint8_t P7_MSB = ReadDig(bmp, BMP280_REG_DIG_P7_MSB);
    uint8_t P8_LSB = ReadDig(bmp, BMP280_REG_DIG_P8_LSB);
    uint8_t P8_MSB = ReadDig(bmp, BMP280_REG_DIG_P8_MSB);
    uint8_t P9_LSB = ReadDig(bmp, BMP280_REG_DIG_P9_LSB);
    uint8_t P9_MSB = ReadDig(bmp, BMP280_REG_DIG_P9_MSB);
    // ---- Temperature ----
    bmp->dig_T1 = (uint16_t)((T1_MSB << 8) | T1_LSB);
    bmp->dig_T2 = (int16_t)((T2_MSB << 8) | T2_LSB);
    bmp->dig_T3 = (int16_t)((T3_MSB << 8) | T3_LSB);

    // ---- Pressure ----
    bmp->dig_P1 = (uint16_t)((P1_MSB << 8) | P1_LSB);
    bmp->dig_P2 = (int16_t)((P2_MSB << 8) | P2_LSB);
    bmp->dig_P3 = (int16_t)((P3_MSB << 8) | P3_LSB);
    bmp->dig_P4 = (int16_t)((P4_MSB << 8) | P4_LSB);
    bmp->dig_P5 = (int16_t)((P5_MSB << 8) | P5_LSB);
    bmp->dig_P6 = (int16_t)((P6_MSB << 8) | P6_LSB);
    bmp->dig_P7 = (int16_t)((P7_MSB << 8) | P7_LSB);
    bmp->dig_P8 = (int16_t)((P8_MSB << 8) | P8_LSB);
    bmp->dig_P9 = (int16_t)((P9_MSB << 8) | P9_LSB);
}
void BMP280_ReadTempRaw(BMP280_HandleTypedef* bmp)
{
    uint8_t temp[3];
    HAL_I2C_Mem_Read(bmp->i2c, BMP280_ADDR, TEMP_MSB, I2C_MEMADD_SIZE_8BIT, temp, 3, 100);
    bmp->adc_t = ((int32_t)temp[0] << 12) | ((int32_t)temp[1] << 4) | ((int32_t)temp[2] >> 4);
}
void BMP280_ReadPressRaw(BMP280_HandleTypedef* bmp)
{
    uint8_t press[3];
    HAL_I2C_Mem_Read(bmp->i2c, BMP280_ADDR, PRESS_MSB, I2C_MEMADD_SIZE_8BIT, press, 3, 100);
    bmp->adc_p = ((int32_t)press[0] << 12) | ((int32_t)press[1] << 4) | ((int32_t)press[2] >> 4);
}
void BMP280_ReadTemperature(BMP280_HandleTypedef* bmp)
{
    int32_t var1, var2, T;

    var1 = ((((bmp->adc_t >> 3) - ((int32_t)bmp->dig_T1 << 1))) * ((int32_t)bmp->dig_T2)) >> 11;

    var2 = (((((bmp->adc_t >> 4) - ((int32_t)bmp->dig_T1)) * ((bmp->adc_t >> 4) - ((int32_t)bmp->dig_T1))) >> 12) * ((int32_t)bmp->dig_T3)) >> 14;

    bmp->t_fine = var1 + var2;

    T         = (bmp->t_fine * 5 + 128) >> 8;
    bmp->temp = (double)T / 100.0;
}
void BMP280_ReadPressure(BMP280_HandleTypedef* bmp)
{
    int64_t var1, var2, P;

    var1 = ((int64_t)bmp->t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)bmp->dig_P6;
    var2 = var2 + ((var1 * (int64_t)bmp->dig_P5) << 17);
    var2 = var2 + (((int64_t)bmp->dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)bmp->dig_P3) >> 8) + ((var1 * (int64_t)bmp->dig_P2) << 12);
    var1 = (((((int64_t)1) << 47) + var1)) * ((int64_t)bmp->dig_P1) >> 33;

    if (var1 == 0)
    {
        bmp->press = 0;
        return;
    }

    P    = 1048576 - bmp->adc_p;
    P    = (((P << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)bmp->dig_P9) * (P >> 13) * (P >> 13)) >> 25;
    var2 = (((int64_t)bmp->dig_P8) * P) >> 19;

    P = ((P + var1 + var2) >> 8) + (((int64_t)bmp->dig_P7) << 4);

    bmp->press = (double)P / 256.0;
}
