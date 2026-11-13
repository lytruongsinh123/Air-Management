// /*
//  * FALL DETECTION - ADXL346 (SPI) + LCD 16x2 I2C
//  * Board: ESP32-WROOM-32 DevKit 38 chân (Micro USB)
//  * Arduino IDE: Tools > Board > "ESP32 Dev Module"
//  *
//  * ===== SƠ ĐỒ ĐẤU DÂY (theo nhãn "G.." in trên board) =====
//  *  ADXL346            ESP32 DevKit 38 pin
//  *  VDD / VDDIO  ----> 3V3   (hàng trái, chân đầu tiên)
//  *  GND          ----> GND
//  *  SCL/SCLK     ----> G18   (GPIO18 - VSPI_CLK)
//  *  SDO          ----> G19   (GPIO19 - VSPI_MISO)
//  *  SDA/SDI      ----> G23   (GPIO23 - VSPI_MOSI)
//  *  CS           ----> G5    (GPIO5  - VSPI_CS)
//  *
//  *  LCD I2C (PCF8574)
//  *  VCC          ----> V5    (5V, hàng trái, chân cuối cạnh cổng USB)
//  *  GND          ----> GND
//  *  SDA          ----> G21   (GPIO21 - I2C_SDA)
//  *  SCL          ----> G22   (GPIO22 - I2C_SCL)
//  *
//  *  Nút reset cảnh báo: nút BOOT có sẵn trên board (G0)
//  *  LED báo ngã: LED xanh có sẵn trên board (G2)
//  *
//  *  Lưu ý:
//  *  - KHÔNG dùng SD2, SD3, CMD, SD1, SD0, CLK (GPIO 6..11) -> nối với flash.
//  *  - KHÔNG dùng TXD/RXD (GPIO1/GPIO3) -> cổng nạp code / Serial.
//  *  - SP(36), SN(39), 34, 35 chỉ là chân INPUT, không dùng làm CS/MOSI/SCK.
//  *  - GPIO 5, 0, 2, 12, 15 là chân strapping: không kéo xuống GND/lên 3V3 lúc cấp nguồn.
//  */

// #include <Arduino.h>
// #include <SPI.h>
// #include <Wire.h>
// #include <LiquidCrystal_I2C.h>
// #include "fall_detection.hpp"

// // ===== Cấu hình chân ESP32 DevKit 38 pin =====
// #define I2C_SDA_PIN   21
// #define I2C_SCL_PIN   22
// #define SPI_SCK_PIN   18
// #define SPI_MISO_PIN  19
// #define SPI_MOSI_PIN  23
// #define ADXL_CS_PIN   5
// #define RESET_BTN_PIN 0     // Nút BOOT
// #define LED_PIN       2     // LED onboard

// #define LCD_ADDR      0x27  // Đổi thành 0x3F nếu LCD dùng địa chỉ này

// // ===== Chu kỳ cập nhật =====
// #define SENSOR_PERIOD_MS  10    // 100 Hz, khớp ODR của ADXL346
// #define LCD_PERIOD_MS     250
// #define SERIAL_PERIOD_MS  200
// #define BLINK_PERIOD_MS   400

// SPIClass adxlSPI(VSPI);     // Dùng bus VSPI của ESP32
// LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
// FallDetection_Handle_t fall_sensor;

// unsigned long last_sensor_tick = 0;
// unsigned long last_lcd_tick    = 0;
// unsigned long last_print_tick  = 0;
// unsigned long last_blink_tick  = 0;
// bool backlight_on = true;
// bool sensor_ok    = false;

// FallDetection_State_t prev_state = (FallDetection_State_t)-1;

// const char* Fall_StateName(FallDetection_State_t s) {
//     switch (s) {
//         case FALL_STATE_IDLE:       return "IDLE";
//         case FALL_STATE_FREE_FALL:  return "FREE FALL";
//         case FALL_STATE_IMPACT:     return "IMPACT";
//         case FALL_STATE_INACTIVITY: return "INACTIVITY";
//         case FALL_STATE_DETECTED:   return "FALL DETECTED";
//         default:                    return "UNKNOWN";
//     }
// }

// const char* Fall_StateShort(FallDetection_State_t s) {
//     switch (s) {
//         case FALL_STATE_IDLE:       return "IDLE";
//         case FALL_STATE_FREE_FALL:  return "FREEFALL";
//         case FALL_STATE_IMPACT:     return "IMPACT!";
//         case FALL_STATE_INACTIVITY: return "INACTIVE";
//         case FALL_STATE_DETECTED:   return "FALL!!!";
//         default:                    return "UNKNOWN";
//     }
// }

// void LCD_PrintLine(uint8_t row, const char* text) {
//     char buf[17];
//     snprintf(buf, sizeof(buf), "%-16s", text);
//     lcd.setCursor(0, row);
//     lcd.print(buf);
// }

// void setup() {
//     Serial.begin(115200);
//     delay(500);
//     Serial.println("\n=== FALL DETECTION - ESP32 DevKit 38 pin ===");

//     pinMode(RESET_BTN_PIN, INPUT_PULLUP);
//     pinMode(LED_PIN, OUTPUT);
//     digitalWrite(LED_PIN, LOW);

//     // ---- I2C + LCD ----
//     Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
//     Wire.setClock(100000);
//     Wire.setTimeOut(20);
//     lcd.init();
//     lcd.backlight();
//     LCD_PrintLine(0, "Fall Detection");
//     LCD_PrintLine(1, "Starting...");

//     // ---- SPI + ADXL346 (CS điều khiển bằng phần mềm -> truyền -1) ----
//     adxlSPI.begin(SPI_SCK_PIN, SPI_MISO_PIN, SPI_MOSI_PIN, -1);

//     bool init_ok = false;
//     for (int i = 1; i <= 5 && !init_ok; i++) {
//         init_ok = FallDetection_Init(&fall_sensor, &adxlSPI, ADXL_CS_PIN);
//         Serial.printf("Init ADXL346 lan %d: %s\n", i, init_ok ? "OK" : "ERROR");
//         if (!init_ok) delay(300);
//     }

//     Wire.beginTransmission(LCD_ADDR);
//     uint8_t i2c_err = Wire.endTransmission();
//     Serial.printf("LCD I2C: %s\n", i2c_err == 0 ? "OK" : "LOI (kiem tra SDA=21 / SCL=22)");

//     if (!init_ok) {
//         Serial.println("ADXL346 INIT FAILED -> kiem tra day SPI 18/19/23/5 va nguon 3.3V");
//         LCD_PrintLine(0, "ADXL346 ERROR");
//         LCD_PrintLine(1, "Check Sensor");
//         while (true) {
//             digitalWrite(LED_PIN, !digitalRead(LED_PIN));
//             delay(200);
//         }
//     }

//     LCD_PrintLine(0, "ADXL346: OK");
//     LCD_PrintLine(1, "System Ready");
//     delay(1000);

//     Serial.println("ax\tay\taz\t|a|\tstate");
// }

// void loop() {
//     unsigned long now = millis();

//     // ---- Đọc cảm biến ----
//     if (now - last_sensor_tick >= SENSOR_PERIOD_MS) {
//         last_sensor_tick = now;
//         sensor_ok = FallDetection_Update(&fall_sensor);
//     }

//     FallDetection_State_t state = FallDetection_GetState(&fall_sensor);

//     // ---- Nhấn BOOT để xoá cảnh báo ----
//     if (digitalRead(RESET_BTN_PIN) == LOW && state == FALL_STATE_DETECTED) {
//         FallDetection_Reset(&fall_sensor);
//         state = FALL_STATE_IDLE;
//         lcd.backlight();
//         backlight_on = true;
//         digitalWrite(LED_PIN, LOW);
//         Serial.println(">>> Da reset trang thai nga");
//         delay(200);
//     }

//     if (state != prev_state) {
//         Serial.print(">>> STATE: ");
//         Serial.println(Fall_StateName(state));
//     }

//     // ---- LCD ----
//     if (now - last_lcd_tick >= LCD_PERIOD_MS || state != prev_state) {
//         last_lcd_tick = now;
//         char line[17];

//         if (sensor_ok) {
//             snprintf(line, sizeof(line), "%+5.2f%+5.2f%+5.2f",
//                      fall_sensor.ax_g, fall_sensor.ay_g, fall_sensor.az_g);
//         } else {
//             snprintf(line, sizeof(line), "SENSOR ERROR");
//         }
//         LCD_PrintLine(0, line);

//         snprintf(line, sizeof(line), "A:%4.2fg %s",
//                  fall_sensor.magnitude_g, Fall_StateShort(state));
//         LCD_PrintLine(1, line);
//     }

//     prev_state = state;

//     // ---- Nhấp nháy đèn nền LCD + LED onboard khi ngã ----
//     if (state == FALL_STATE_DETECTED) {
//         if (now - last_blink_tick >= BLINK_PERIOD_MS) {
//             last_blink_tick = now;
//             backlight_on = !backlight_on;
//             if (backlight_on) lcd.backlight(); else lcd.noBacklight();
//             digitalWrite(LED_PIN, backlight_on ? HIGH : LOW);
//         }
//     } else {
//         if (!backlight_on) {
//             lcd.backlight();
//             backlight_on = true;
//         }
//         digitalWrite(LED_PIN, LOW);
//     }

//     // ---- Serial (mở được bằng Serial Plotter) ----
//     if (now - last_print_tick >= SERIAL_PERIOD_MS) {
//         last_print_tick = now;
//         Serial.print(fall_sensor.ax_g, 2);        Serial.print('\t');
//         Serial.print(fall_sensor.ay_g, 2);        Serial.print('\t');
//         Serial.print(fall_sensor.az_g, 2);        Serial.print('\t');
//         Serial.print(fall_sensor.magnitude_g, 2); Serial.print('\t');
//         Serial.println(Fall_StateName(state));
//     }
// }

/*
 * FALL DETECTION - ADXL346 (SPI) + LCD 16x2 I2C + CẢNH BÁO QUA BLYNK IoT
 * Board: ESP32-WROOM-32 DevKit 38 chân (Micro USB)
 * Arduino IDE: Tools > Board > "ESP32 Dev Module"
 * Thư viện cần cài (Library Manager): "Blynk" (Volodymyr Shymanskyy), "LiquidCrystal I2C"
 *
 * ===== SƠ ĐỒ ĐẤU DÂY (theo nhãn "G.." in trên board) =====
 *  ADXL346            ESP32 DevKit 38 pin
 *  VDD / VDDIO  ----> 3V3   (hàng trái, chân đầu tiên)
 *  GND          ----> GND
 *  SCL/SCLK     ----> G18   (GPIO18 - VSPI_CLK)
 *  SDO          ----> G19   (GPIO19 - VSPI_MISO)
 *  SDA/SDI      ----> G23   (GPIO23 - VSPI_MOSI)
 *  CS           ----> G5    (GPIO5  - VSPI_CS)
 *
 *  LCD I2C (PCF8574)
 *  VCC          ----> 5V (nên lấy từ nguồn 5V riêng, GND nối chung)
 *  GND          ----> GND
 *  SDA          ----> G21   (GPIO21 - I2C_SDA)
 *  SCL          ----> G22   (GPIO22 - I2C_SCL)
 *
 *  Nút reset cảnh báo: nút BOOT có sẵn trên board (G0) hoặc nút V3 trên app Blynk
 *  LED báo ngã: LED xanh có sẵn trên board (G2)
 *
 * ===== CẤU HÌNH TRÊN BLYNK CONSOLE (blynk.cloud) =====
 *  Datastreams (Virtual Pin):
 *    V0  Gia toc |a|   Double   0..8      (đơn vị g)
 *    V1  Trang thai    String
 *    V2  Nga           Integer  0..1      (1 = đang báo ngã)
 *    V3  Reset         Integer  0..1      (nút bấm trên app, chế độ Push)
 *  Events:
 *    Event code: fall_detected   Type: Critical
 *    -> tab Notifications: bật "Enable notifications" + "Push notifications"
 *
 *  Lưu ý:
 *  - KHÔNG dùng SD2, SD3, CMD, SD1, SD0, CLK (GPIO 6..11) -> nối với flash.
 *  - KHÔNG dùng TXD/RXD (GPIO1/GPIO3) -> cổng nạp code / Serial.
 *  - WiFi làm ESP32 hút dòng cao hơn (đỉnh ~250 mA): cần nguồn 5V tốt.
 */

// ===== THÔNG TIN BLYNK (copy từ Blynk Console > Device > Device Info) =====
// 3 dòng này PHẢI đặt trước #include <BlynkSimpleEsp32.h>
#define BLYNK_TEMPLATE_ID   "TMPL6rW6QiPOz"
#define BLYNK_TEMPLATE_NAME "fall detection"
#define BLYNK_AUTH_TOKEN    "CeEyObNHu_wlTMqmotK3ujcxTVx7BZss"

#define BLYNK_PRINT Serial   // In log Blynk ra Serial (xoá dòng này nếu không cần)

// ===== WIFI (chỉ hỗ trợ WiFi 2.4 GHz) =====
const char WIFI_SSID[] = "AIO";
const char WIFI_PASS[] = "20072005";

#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <LiquidCrystal_I2C.h>
#include "fall_detection.hpp"

// ===== Cấu hình chân ESP32 DevKit 38 pin =====
#define I2C_SDA_PIN   21
#define I2C_SCL_PIN   22
#define SPI_SCK_PIN   18
#define SPI_MISO_PIN  19
#define SPI_MOSI_PIN  23
#define ADXL_CS_PIN   5
#define RESET_BTN_PIN 0     // Nút BOOT
#define LED_PIN       2     // LED onboard

#define LCD_ADDR      0x27  // Đổi thành 0x3F nếu LCD dùng địa chỉ này

// ===== Blynk Virtual Pin =====
#define VPIN_MAGNITUDE  V0
#define VPIN_STATE      V1
#define VPIN_FALL       V2
#define VPIN_RESET      V3
#define BLYNK_EVENT_FALL "fall_detected"

// ===== Chu kỳ cập nhật =====
#define SENSOR_PERIOD_MS  10    // 100 Hz, khớp ODR của ADXL346
#define LCD_PERIOD_MS     250
#define SERIAL_PERIOD_MS  200
#define BLINK_PERIOD_MS   400
#define BLYNK_PERIOD_MS   1000  // Gửi dữ liệu lên app 1 lần/giây (tránh vượt giới hạn Blynk)
#define WIFI_RETRY_MS     10000 // Thử kết nối lại WiFi/Blynk mỗi 10 giây

SPIClass adxlSPI(VSPI);     // Dùng bus VSPI của ESP32
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);
FallDetection_Handle_t fall_sensor;

unsigned long last_sensor_tick = 0;
unsigned long last_lcd_tick    = 0;
unsigned long last_print_tick  = 0;
unsigned long last_blink_tick  = 0;
unsigned long last_blynk_tick  = 0;
unsigned long last_wifi_retry  = 0;
bool backlight_on = true;
bool sensor_ok    = false;
bool fall_alert_sent   = false;  // Đã gửi thông báo cho lần ngã hiện tại chưa
bool app_reset_request = false;  // Người dùng bấm nút Reset trên app
float peak_mag_g = 0.0f;         // Gia tốc lớn nhất trong chu kỳ gửi Blynk

FallDetection_State_t prev_state = (FallDetection_State_t)-1;

const char* Fall_StateName(FallDetection_State_t s) {
    switch (s) {
        case FALL_STATE_IDLE:       return "IDLE";
        case FALL_STATE_FREE_FALL:  return "FREE FALL";
        case FALL_STATE_IMPACT:     return "IMPACT";
        case FALL_STATE_INACTIVITY: return "INACTIVITY";
        case FALL_STATE_DETECTED:   return "FALL DETECTED";
        default:                    return "UNKNOWN";
    }
}

const char* Fall_StateShort(FallDetection_State_t s) {
    switch (s) {
        case FALL_STATE_IDLE:       return "IDLE";
        case FALL_STATE_FREE_FALL:  return "F.FALL";
        case FALL_STATE_IMPACT:     return "IMPACT!";
        case FALL_STATE_INACTIVITY: return "STILL";
        case FALL_STATE_DETECTED:   return "FALL!!!";
        default:                    return "UNKNOWN";
    }
}

void LCD_PrintLine(uint8_t row, const char* text) {
    char buf[17];
    snprintf(buf, sizeof(buf), "%-16s", text);
    lcd.setCursor(0, row);
    lcd.print(buf);
}

// ===== Blynk: nút Reset trên app (V3) =====
BLYNK_WRITE(VPIN_RESET) {
    if (param.asInt() == 1) {
        app_reset_request = true;
    }
}

// ===== Blynk: khi vừa kết nối xong, đồng bộ trạng thái lên app =====
BLYNK_CONNECTED() {
    Serial.println(">>> Blynk: da ket noi");
    FallDetection_State_t s = FallDetection_GetState(&fall_sensor);
    Blynk.virtualWrite(VPIN_FALL, (s == FALL_STATE_DETECTED) ? 1 : 0);
    Blynk.virtualWrite(VPIN_STATE, Fall_StateName(s));
}

// Kết nối WiFi/Blynk KHÔNG chặn: nếu mất mạng, phát hiện ngã vẫn chạy bình thường
void Network_Begin() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Blynk.config(BLYNK_AUTH_TOKEN);   // Không dùng Blynk.begin() vì hàm đó chặn đến khi có mạng

    // Chờ WiFi tối đa 10 giây lúc khởi động
    unsigned long t0 = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t0 < 10000) {
        delay(250);
        Serial.print('.');
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("WiFi OK, IP: ");
        Serial.println(WiFi.localIP());
        Blynk.connect(3000);          // Chờ Blynk tối đa 3 giây
    } else {
        Serial.println("WiFi CHUA KET NOI -> van chay phat hien nga offline");
    }
}

void Network_Run(unsigned long now) {
    if (WiFi.status() == WL_CONNECTED) {
        Blynk.run();
    } else if (now - last_wifi_retry >= WIFI_RETRY_MS) {
        last_wifi_retry = now;
        Serial.println("WiFi mat ket noi -> thu ket noi lai");
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
}

void Clear_Fall_Alert(const char* source) {
    FallDetection_Reset(&fall_sensor);
    lcd.backlight();
    backlight_on = true;
    digitalWrite(LED_PIN, LOW);
    fall_alert_sent = false;
    if (Blynk.connected()) {
        Blynk.virtualWrite(VPIN_FALL, 0);
        Blynk.virtualWrite(VPIN_RESET, 0);
    }
    Serial.print(">>> Da reset trang thai nga tu ");
    Serial.println(source);
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n=== FALL DETECTION - ESP32 DevKit 38 pin + Blynk ===");

    pinMode(RESET_BTN_PIN, INPUT_PULLUP);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);

    // ---- I2C + LCD ----
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    Wire.setClock(100000);
    Wire.setTimeOut(20);
    lcd.init();
    lcd.backlight();
    LCD_PrintLine(0, "Fall Detection");
    LCD_PrintLine(1, "Starting...");

    // ---- SPI + ADXL346 (CS điều khiển bằng phần mềm -> truyền -1) ----
    adxlSPI.begin(SPI_SCK_PIN, SPI_MISO_PIN, SPI_MOSI_PIN, -1);

    bool init_ok = false;
    for (int i = 1; i <= 5 && !init_ok; i++) {
        init_ok = FallDetection_Init(&fall_sensor, &adxlSPI, ADXL_CS_PIN);
        Serial.printf("Init ADXL346 lan %d: %s\n", i, init_ok ? "OK" : "ERROR");
        if (!init_ok) delay(300);
    }

    Wire.beginTransmission(LCD_ADDR);
    uint8_t i2c_err = Wire.endTransmission();
    Serial.printf("LCD I2C: %s\n", i2c_err == 0 ? "OK" : "LOI (kiem tra SDA=21 / SCL=22)");

    if (!init_ok) {
        Serial.println("ADXL346 INIT FAILED -> kiem tra day SPI 18/19/23/5 va nguon 3.3V");
        LCD_PrintLine(0, "ADXL346 ERROR");
        LCD_PrintLine(1, "Check Sensor");
        while (true) {
            digitalWrite(LED_PIN, !digitalRead(LED_PIN));
            delay(200);
        }
    }

    // ---- WiFi + Blynk ----
    LCD_PrintLine(0, "ADXL346: OK");
    LCD_PrintLine(1, "WiFi...");
    Network_Begin();
    LCD_PrintLine(1, Blynk.connected() ? "Blynk: OK" :
                     (WiFi.status() == WL_CONNECTED ? "Blynk: LOI" : "WiFi: OFFLINE"));
    delay(1000);

    Serial.println("ax\tay\taz\t|a|\tstate");
}

void loop() {
    unsigned long now = millis();

    // ---- Đọc cảm biến ----
    if (now - last_sensor_tick >= SENSOR_PERIOD_MS) {
        last_sensor_tick = now;
        sensor_ok = FallDetection_Update(&fall_sensor);
        // Giữ giá trị lớn nhất trong 1 giây để biểu đồ không bỏ lỡ cú va chạm ngắn
        if (sensor_ok && fall_sensor.magnitude_g > peak_mag_g) {
            peak_mag_g = fall_sensor.magnitude_g;
        }
    }

    // ---- WiFi / Blynk ----
    Network_Run(now);

    FallDetection_State_t state = FallDetection_GetState(&fall_sensor);

    // ---- Xoá cảnh báo: nút BOOT hoặc nút Reset trên app ----
    if (state == FALL_STATE_DETECTED) {
        if (digitalRead(RESET_BTN_PIN) == LOW) {
            Clear_Fall_Alert("nut BOOT");
            state = FALL_STATE_IDLE;
            delay(200);
        } else if (app_reset_request) {
            Clear_Fall_Alert("app Blynk");
            state = FALL_STATE_IDLE;
        }
    }
    app_reset_request = false;

    if (state != prev_state) {
        Serial.print(">>> STATE: ");
        Serial.println(Fall_StateName(state));
    }

    // ---- Gửi cảnh báo ngã về điện thoại (1 lần cho mỗi lần ngã) ----
    if (state == FALL_STATE_DETECTED && !fall_alert_sent && Blynk.connected()) {
        Blynk.logEvent(BLYNK_EVENT_FALL, "PHAT HIEN NGA! Kiem tra nguoi dung ngay.");
        Blynk.virtualWrite(VPIN_FALL, 1);
        Blynk.virtualWrite(VPIN_STATE, Fall_StateName(state));
        fall_alert_sent = true;
        Serial.println(">>> Da gui canh bao nga len Blynk");
    }

    // ---- Gửi dữ liệu định kỳ lên app ----
    if (Blynk.connected() && now - last_blynk_tick >= BLYNK_PERIOD_MS) {
        last_blynk_tick = now;
        Blynk.virtualWrite(VPIN_MAGNITUDE, peak_mag_g);   // Đỉnh gia tốc trong 1 giây vừa qua
        Blynk.virtualWrite(VPIN_STATE, Fall_StateName(state));
        peak_mag_g = 0.0f;
    }

    // ---- LCD ----
    if (now - last_lcd_tick >= LCD_PERIOD_MS || state != prev_state) {
        last_lcd_tick = now;
        char line[17];

        if (sensor_ok) {
            snprintf(line, sizeof(line), "%+5.2f%+5.2f%+5.2f",
                     fall_sensor.ax_g, fall_sensor.ay_g, fall_sensor.az_g);
        } else {
            snprintf(line, sizeof(line), "SENSOR ERROR");
        }
        LCD_PrintLine(0, line);

        // Ký tự cuối dòng 2: '*' = đã kết nối Blynk, ' ' = offline
        snprintf(line, sizeof(line), "A:%4.2fg %-7.7s%c",
                 fall_sensor.magnitude_g, Fall_StateShort(state),
                 Blynk.connected() ? '*' : ' ');
        LCD_PrintLine(1, line);
    }

    prev_state = state;

    // ---- Nhấp nháy đèn nền LCD + LED onboard khi ngã ----
    if (state == FALL_STATE_DETECTED) {
        if (now - last_blink_tick >= BLINK_PERIOD_MS) {
            last_blink_tick = now;
            backlight_on = !backlight_on;
            if (backlight_on) lcd.backlight(); else lcd.noBacklight();
            digitalWrite(LED_PIN, backlight_on ? HIGH : LOW);
        }
    } else {
        if (!backlight_on) {
            lcd.backlight();
            backlight_on = true;
        }
        digitalWrite(LED_PIN, LOW);
    }

    // ---- Serial (mở được bằng Serial Plotter) ----
    if (now - last_print_tick >= SERIAL_PERIOD_MS) {
        last_print_tick = now;
        Serial.print(fall_sensor.ax_g, 2);        Serial.print('\t');
        Serial.print(fall_sensor.ay_g, 2);        Serial.print('\t');
        Serial.print(fall_sensor.az_g, 2);        Serial.print('\t');
        Serial.print(fall_sensor.magnitude_g, 2); Serial.print('\t');
        Serial.println(Fall_StateName(state));
    }
}

