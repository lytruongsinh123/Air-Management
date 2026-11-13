/*
 * app.h - Cài đặt ngưỡng cảnh báo eCO2 & bụi bằng nút nhấn, hiển thị TFT ST7789
 * STM32 HAL (STM32F407VGT6 / F103), thư viện Floyd-Fish/ST7789-STM32
 *
 * Cách dùng trong main.c:
 *     #include "app.h"
 *     App_Init();                         // sau khi MX_..._Init() xong
 *     while (1) {
 *         App_UpdateSensor(co2, dust);    // mỗi khi đọc được giá trị mới
 *         App_Loop();                     // gọi liên tục, không dùng HAL_Delay dài
 *     }
 */
#ifndef APP_H
#define APP_H

#include <stdint.h>
#include "main.h"

/* ================== CHÂN (khớp với CubeMX) ==================
 * Cả 3 nút phải là GPIO_Input + Pull-up, nút nối giữa chân và GND. */
#define BTN_SET_PORT    BUTTON_SET_GPIO_Port
#define BTN_SET_PIN     BUTTON_SET_Pin
#define BTN_UP_PORT     BUTTON_UP_GPIO_Port
#define BTN_UP_PIN      BUTTON_UP_Pin
#define BTN_DOWN_PORT   BUTTON_DWN_GPIO_Port
#define BTN_DOWN_PIN    BUTTON_DWN_Pin

/* Còi báo vượt ngưỡng:
 * 1 = app.c tự điều khiển còi ở BUZZER_PORT/PIN (kêu ngắt quãng, mức HIGH = kêu).
 * 0 = app.c không đụng còi; LcdTask trong main.c dùng còi PD12 (buzzer.h). */
#define APP_USE_BUZZER  0       /* 0: dùng còi PD12 qua Buzzer_On/Off() trong main.c */
#define BUZZER_PORT     GPIOC   /* chỉ dùng khi APP_USE_BUZZER = 1 */
#define BUZZER_PIN      GPIO_PIN_6

/* ================== NGƯỠNG eCO2 (ppm) ================== */
#define CO2_MIN         400
#define CO2_MAX         5000
#define CO2_STEP        50      /* mỗi lần bấm UP/DOWN */
#define CO2_HYST        50      /* trễ tắt cảnh báo */
#define CO2_DEFAULT     1000    /* giá trị lần đầu chạy */

/* ================== NGƯỠNG BỤI (ug/m3) ================== */
#define DUST_MIN        5
#define DUST_MAX        500
#define DUST_STEP       5
#define DUST_HYST       5
#define DUST_DEFAULT    50

/* ================== KHÁC ================== */
#define EDIT_TIMEOUT    15000   /* ms không bấm -> thoát chế độ cài, không lưu */
#define VAL_INVALID     0xFFFF  /* truyền vào App_UpdateSensor khi cảm biến lỗi */

/* ================== VÙNG FLASH LƯU NGƯỠNG ==================
 * Tự chọn theo dòng chip (macro chip do CubeIDE định nghĩa sẵn).
 * Dùng vùng CUỐI Flash -> chương trình không được lớn tới vùng này.
 * Chip không có trong danh sách: tự điền FLASH_CFG_ADDR (và FLASH_CFG_SECTOR nếu xóa theo sector). */
#if defined(STM32F1)
  /* F103C8/CB: xóa theo trang 1 KB */
  #define FLASH_CFG_ADDR    0x0800FC00UL

#elif defined(STM32F401xC)
  /* F401CC 256 KB: sector 5 (128 KB) */
  #define FLASH_CFG_SECTOR  FLASH_SECTOR_5
  #define FLASH_CFG_ADDR    0x08020000UL

#elif defined(STM32F401xE) || defined(STM32F411xE) || defined(STM32F446xx) || \
      defined(STM32F405xx) || defined(STM32F407xx) || defined(STM32F415xx) || \
      defined(STM32F417xx) || defined(STM32F427xx) || defined(STM32F429xx)
  /* F401CE/F411CE/F446/F407... (>= 512 KB): sector 7 (128 KB) */
  #define FLASH_CFG_SECTOR  FLASH_SECTOR_7
  #define FLASH_CFG_ADDR    0x08060000UL

#else
  #error "Chua co dia chi Flash cho chip nay: tu dinh nghia FLASH_CFG_ADDR (va FLASH_CFG_SECTOR) trong app.h"
#endif

/* ================== HÀM ================== */
void     App_Init(void);
void     App_Loop(void);

/* Quét nút SET/UP/DOWN. Gọi đều đặn mỗi 1-5 ms từ task ưu tiên cao (FanTask),
 * KHÔNG gọi trong App_Loop -> vẽ màn chậm không làm mất lần bấm. */
void     App_ButtonScan(void);

/* Đưa giá trị đo mới vào để hiển thị và so ngưỡng.
 * Cảm biến nào lỗi thì truyền VAL_INVALID cho giá trị đó. */
void     App_UpdateSensor(uint16_t co2_ppm, uint16_t dust_ugm3);

/* Đọc ngưỡng hiện tại (nếu phần khác của chương trình cần dùng) */
uint16_t App_GetCo2Threshold(void);
uint16_t App_GetDustThreshold(void);
uint8_t  App_IsAlarm(void);         /* 1 = eCO2 HOẶC bụi vượt ngưỡng (thanh trạng thái) */
uint8_t  App_IsCo2Alarm(void);      /* 1 = chỉ riêng eCO2 vượt ngưỡng (dùng cho còi) */

#endif /* APP_H */
