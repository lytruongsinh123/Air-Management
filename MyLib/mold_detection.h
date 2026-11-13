/*
 * mold_detection.h
 *
 *  Created on: Nov 2, 2026
 *      Author: HUNG
 */

#ifndef MOLD_DETECTION_H_
#define MOLD_DETECTION_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

/* Các mức độ cảnh báo nấm mốc */
typedef enum {
    MOLD_ERROR   = -1, /* Lỗi thực thi AI */
    MOLD_SAFE    =  0, /* Mức An toàn */
    MOLD_WARNING =  1, /* Mức Cảnh báo */
    MOLD_DANGER  =  2  /* Mức Nguy hiểm */
} MoldStatus_t;

/**
  * @brief  Khởi tạo bộ máy AI X-CUBE-AI và cấp phát buffer.
  * @retval 0: Khởi tạo thành công
  *        <0: Mã lỗi khởi tạo
  */
int Mold_AI_Init(void);

/**
  * @brief  Thực hiện suy luận dự đoán nguy cơ nấm mốc.
  * @param  temp: Nhiệt độ (°C)
  * @param  hum: Độ ẩm (%)
  * @param  press: Áp suất (hPa)
  * @retval MoldStatus_t (MOLD_SAFE, MOLD_WARNING, MOLD_DANGER hoặc MOLD_ERROR)
  */
MoldStatus_t Mold_AI_Predict(float temp, float hum, float press);

/**
  * @brief  Lấy xác suất chi tiết của từng lớp dự đoán (tùy chọn).
  * @param  prob_array: Mảng float 3 phần tử để lưu xác suất [Safe, Warning, Danger]
  */
void Mold_AI_GetProbabilities(float prob_array[3]);

#ifdef __cplusplus
}
#endif

#endif /* MOLD_DETECTION_H_ */
