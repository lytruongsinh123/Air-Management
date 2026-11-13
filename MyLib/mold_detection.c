/**
  ******************************************************************************
  * @file    mold_detection.c
  * @brief   Implement API dự đoán nấm mốc khớp với X-CUBE-AI
  ******************************************************************************
  */

#include "mold_detection.h"
#include "network.h"
#include "network_data.h"
#include "network_data_params.h"
#include <stddef.h>

/* Con trỏ quản lý Instance mạng AI */
static ai_handle network = AI_HANDLE_NULL;

/* Bộ nhớ RAM dành riêng cho X-CUBE-AI tính toán (Activations = 40 Bytes) */
AI_ALIGNED(4)
static ai_u8 activations[AI_NETWORK_DATA_ACTIVATIONS_SIZE];

/* Mảng chứa 3 dữ liệu đầu vào {Nhiệt độ, Độ ẩm, Áp suất} */
AI_ALIGNED(4)
static ai_float in_data[AI_NETWORK_IN_1_SIZE];

/* Mảng chứa nhãn đầu ra trả về (Int32: 0, 1, hoặc 2) */
AI_ALIGNED(4)
static ai_i32 out_label[AI_NETWORK_OUT_1_SIZE];

/* Mảng chứa xác suất chi tiết 3 lớp (Float) */
AI_ALIGNED(4)
static ai_float out_prob[AI_NETWORK_OUT_2_SIZE];

/* Struct Buffer truyền nhận của X-CUBE-AI */
static ai_buffer ai_input[AI_NETWORK_IN_NUM];
static ai_buffer ai_output[AI_NETWORK_OUT_NUM];

int Mold_AI_Init(void) {
    ai_error err;

    /* 1. Tạo instance cho mạng AI */
    err = ai_network_create(&network, AI_NETWORK_DATA_CONFIG);
    if (err.type != AI_ERROR_NONE) {
        return -1;
    }

    /* 2. Lấy cấu hình tham số Weights và Activations */
    ai_network_params params;
    if (!ai_network_data_params_get(&params)) {
        return -2;
    }

    /* Gán vùng nhớ RAM cho activations */
    AI_BUFFER_ARRAY_ITEM_SET_ADDRESS(&params.map_activations, 0, activations);

    /* 3. Khởi tạo mạng AI */
    if (!ai_network_init(network, &params)) {
        return -3;
    }

    /* 4. Đặt con trỏ buffer trỏ tới các mảng biến C */
    ai_input[0] = ai_network_inputs_get(network, NULL)[0];
    ai_input[0].data = AI_HANDLE_PTR(in_data);

    ai_output[0] = ai_network_outputs_get(network, NULL)[0];
    ai_output[0].data = AI_HANDLE_PTR(out_label);

    ai_output[1] = ai_network_outputs_get(network, NULL)[1];
    ai_output[1].data = AI_HANDLE_PTR(out_prob);

    return 0; // Thành công
}

MoldStatus_t Mold_AI_Predict(float temp, float hum, float press) {
    if (network == AI_HANDLE_NULL) {
        return MOLD_ERROR;
    }

    // Nạp dữ liệu cảm biến vào mảng Float đầu vào
    in_data[0] = temp;
    in_data[1] = hum;
    in_data[2] = press;

    // Chạy suy luận AI (Inference)
    ai_i32 n_batch = ai_network_run(network, &ai_input[0], &ai_output[0]);

    if (n_batch == 1) {
        return (MoldStatus_t)out_label[0];
    }

    return MOLD_ERROR;
}

void Mold_AI_GetProbabilities(float prob_array[3]) {
    if (prob_array != NULL) {
        prob_array[0] = out_prob[0]; // Xác suất An toàn
        prob_array[1] = out_prob[1]; // Xác suất Cảnh báo
        prob_array[2] = out_prob[2]; // Xác suất Nguy hiểm
    }
}
