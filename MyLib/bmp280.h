/*
 * bme280.h
 *
 *  Created on: Sep 21, 2026
 *      Author: HUNG
 */

#ifndef BMP280_H_
#define BMP280_H_

#include "stm32f4xx_hal.h"
//===============I2C ADDRESS==================
#define BMP280_ADDR (0x76 << 1)
//===============REGISTER MAP=================
#define BMP280_ID 0xD0
#define BMP280_RESET 0xE0
#define BMP280_STATUS 0xF3
#define BMP280_CTRL_MEAS 0xF4
#define BMP280_CONFIG 0xF5

#define TEMP_XLSB 0xFC
#define TEMP_LSB 0xFB
#define TEMP_MSB 0xFA

#define PRESS_XLSP 0xF9
#define PRESS_LSB 0xF8
#define PRESS_MSB 0xF7

#define BMP280_REG_DIG_T1_LSB 0x88
#define BMP280_REG_DIG_T1_MSB 0x89
#define BMP280_REG_DIG_T2_LSB 0x8A
#define BMP280_REG_DIG_T2_MSB 0x8B
#define BMP280_REG_DIG_T3_LSB 0x8C
#define BMP280_REG_DIG_T3_MSB 0x8D

#define BMP280_REG_DIG_P1_LSB 0x8E
#define BMP280_REG_DIG_P1_MSB 0x8F
#define BMP280_REG_DIG_P2_LSB 0x90
#define BMP280_REG_DIG_P2_MSB 0x91
#define BMP280_REG_DIG_P3_LSB 0x92
#define BMP280_REG_DIG_P3_MSB 0x93
#define BMP280_REG_DIG_P4_LSB 0x94
#define BMP280_REG_DIG_P4_MSB 0x95
#define BMP280_REG_DIG_P5_LSB 0x96
#define BMP280_REG_DIG_P5_MSB 0x97
#define BMP280_REG_DIG_P6_LSB 0x98
#define BMP280_REG_DIG_P6_MSB 0x99
#define BMP280_REG_DIG_P7_LSB 0x9A
#define BMP280_REG_DIG_P7_MSB 0x9B
#define BMP280_REG_DIG_P8_LSB 0x9C
#define BMP280_REG_DIG_P8_MSB 0x9D
#define BMP280_REG_DIG_P9_LSB 0x9E
#define BMP280_REG_DIG_P9_MSB 0x9F

//===============STRUCT=================
typedef struct {
  I2C_HandleTypeDef *i2c;
  // Calibration parameters
  uint16_t dig_T1;
  int16_t dig_T2;
  int16_t dig_T3;

  uint16_t dig_P1;
  int16_t dig_P2;
  int16_t dig_P3;
  int16_t dig_P4;
  int16_t dig_P5;
  int16_t dig_P6;
  int16_t dig_P7;
  int16_t dig_P8;
  int16_t dig_P9;

  int32_t t_fine;
  int32_t adc_t;
  int32_t adc_p;
  double temp;
  double press;
} BMP280_HandleTypedef;

//===============FUNCTION=================
void BMP280_Init(BMP280_HandleTypedef *bmp, I2C_HandleTypeDef *i2c);
uint8_t ReadDig(BMP280_HandleTypedef *bmp, uint16_t address);
void BMP280_ReadCallibration(BMP280_HandleTypedef *bmp);
void BMP280_ReadTempRaw(BMP280_HandleTypedef *bmp);
void BMP280_ReadPressRaw(BMP280_HandleTypedef *bmp);
void BMP280_ReadTemperature(BMP280_HandleTypedef *bmp);
void BMP280_ReadPressure(BMP280_HandleTypedef *bmp);

#endif /* BMP280_H_ */
