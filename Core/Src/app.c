/*
 * app.c - CÀI ĐẶT NGƯỠNG CẢNH BÁO eCO2 & BỤI BẰNG NÚT NHẤN - TFT ST7789 - STM32 HAL
 * Chip: STM32F407VGT6 (cũng chạy được với STM32F103), STM32CubeIDE
 * Thư viện TFT: Floyd-Fish/ST7789-STM32 (st7789.c/.h, fonts.c/.h)
 * Màn: LCD 1.54" 240x240 IPS ST7789, có chân CS.
 *
 * Nối dây (chân nút/còi khai báo trong app.h, chân LCD qua User Label trong CubeMX):
 *   TFT  : SCL=PA5, SDA=PA7 (SPI1, CPOL=Low, CPHA=1 Edge)
 *          RST/DC/CS = User Label ST7789_RST / ST7789_DC / ST7789_CS
 *   Nút  : SET=PC7, UP=PC9, DOWN=PA9 -> GPIO_Input, Pull-up, nút nối xuống GND
 *   Còi  : APP_USE_BUZZER = 0 -> file này KHÔNG điều khiển còi;
 *          còi PD12 do LcdTask trong main.c bật/tắt theo App_IsAlarm()
 *
 * Cách dùng:
 *   SET lần 1: chỉnh ngưỡng eCO2 (ppm)    | SET lần 2: chỉnh ngưỡng bụi (ug/m3)
 *   SET lần 3: lưu vào Flash, thoát        | UP/DOWN: eCO2 +/-50, bụi +/-5; giữ nút để chạy nhanh
 *   15 s không bấm: tự thoát, không lưu
 */

#include "app.h"
#include "main.h"
#include "st7789.h"
#include "fonts.h"
#include <stdio.h>
#include <string.h>

/* Chân, ngưỡng, bước chỉnh, địa chỉ Flash: xem app.h */

#define CFG_MAGIC      0xA55B

typedef struct {
    uint16_t magic;
    uint16_t co2Max;    /* ngưỡng eCO2, ppm    */
    uint16_t dustMax;   /* ngưỡng bụi, ug/m3   */
    uint16_t reserved;  /* cho đủ số halfword  */
} Config;

/* ---------------- Màu RGB565 ---------------- */
#define C_BG     0x0000
#define C_WHITE  0xFFFF
#define C_YELLOW 0xFFE0
#define C_CYAN   0x07FF
#define C_RED    0xF800
#define C_BLUE   0x001F
#define C_GREY   0x7BEF
#define C_DGREEN 0x03E0

/* ---------------- Bố cục 240x240 ---------------- */
#define SCR_W     240
#define X_LABEL   8
#define X_VALUE   70       /* số to Font_16x26, 5 ký tự = 80 px */
#define X_UNIT    156
#define X_TH      134      /* số ngưỡng Font_11x18, 5 ký tự = 55 px */
#define X_TH_UNIT 192
#define Y_CO2     42
#define Y_DUST    80
#define Y_TH_CO2  125
#define Y_TH_DUST 152
#define Y_STATUS  200
#define H_STATUS  40

/* ---------------- Trạng thái ---------------- */
typedef enum { MODE_RUN, MODE_SET_CO2, MODE_SET_DUST } Mode;

static Config   cfg, cfgBackup;
static Mode     mode = MODE_RUN;
static uint16_t co2 = VAL_INVALID, dust = VAL_INVALID;
static uint8_t  alarmOn = 0, blinkShow = 1;
static uint8_t  co2AlarmOn = 0;     /* cảnh báo riêng eCO2 (dùng cho còi) */
static int8_t   lastStatus = -1;
static uint32_t lastKey, lastBlink;

/* ================= NÚT NHẤN ================= */
typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t  stable, last;          /* 1 = nhả, 0 = nhấn */
    uint32_t tChange, tPress, tRepeat;
} Button;

static Button bSet  = { BTN_SET_PORT,  BTN_SET_PIN,  1, 1, 0, 0, 0 };
static Button bUp   = { BTN_UP_PORT,   BTN_UP_PIN,   1, 1, 0, 0, 0 };
static Button bDown = { BTN_DOWN_PORT, BTN_DOWN_PIN, 1, 1, 0, 0, 0 };

/* Trả 1 khi vừa nhấn (đã chống dội 30 ms).
 * allowRepeat: giữ nút > 600 ms thì cứ 120 ms trả 1 lần. */
static uint8_t Button_Pressed(Button *b, uint8_t allowRepeat)
{
    uint8_t  r   = (HAL_GPIO_ReadPin(b->port, b->pin) == GPIO_PIN_SET);
    uint32_t now = HAL_GetTick();

    if (r != b->last) { b->last = r; b->tChange = now; }

    if ((now - b->tChange) > 30 && r != b->stable) {
        b->stable = r;
        if (r == 0) { b->tPress = b->tRepeat = now; return 1; }
    }
    if (allowRepeat && b->stable == 0 &&
        (now - b->tPress) > 600 && (now - b->tRepeat) > 120) {
        b->tRepeat = now;
        return 1;
    }
    return 0;
}

/* Quét nút ở task nhanh (FanTask, ~2 ms/lần), ghi nhận sự kiện vào bộ đếm.
 * LcdTask vẽ màn chậm cũng không làm mất lần bấm nào.
 * evX chỉ App_ButtonScan ghi, seenX chỉ App_Loop ghi -> không cần mutex. */
static volatile uint8_t evSet, evUp, evDown;
static uint8_t seenSet, seenUp, seenDown;

void App_ButtonScan(void)
{
    if (Button_Pressed(&bSet, 0))  evSet++;
    if (Button_Pressed(&bUp, 1))   evUp++;     /* giữ nút: tự lặp */
    if (Button_Pressed(&bDown, 1)) evDown++;
}

static uint8_t Take_Event(volatile uint8_t *ev, uint8_t *seen)
{
    uint8_t n = (uint8_t)(*ev - *seen);
    *seen = (uint8_t)(*seen + n);
    return n;
}

/* ================= FLASH ================= */
static void Config_Save(void)
{
    FLASH_EraseInitTypeDef erase = {0};
    uint32_t pageError;
    uint16_t *p = (uint16_t *)&cfg;

#if defined(FLASH_CFG_SECTOR)
    /* Dòng F2/F4: xóa theo sector (sector 128 KB mất khoảng 1-2 giây) */
    erase.TypeErase    = FLASH_TYPEERASE_SECTORS;
    erase.Sector       = FLASH_CFG_SECTOR;
    erase.NbSectors    = 1;
    erase.VoltageRange = FLASH_VOLTAGE_RANGE_3;   /* nguồn 2.7 - 3.6 V */
#else
    /* Dòng F1: xóa theo trang */
    erase.TypeErase   = FLASH_TYPEERASE_PAGES;
    erase.PageAddress = FLASH_CFG_ADDR;
    erase.NbPages     = 1;
#endif

    HAL_FLASH_Unlock();
#if defined(FLASH_CFG_SECTOR)
    /* Xóa cờ lỗi cũ (hay bị kẹt sau khi nạp/debug), nếu không Erase sẽ báo lỗi */
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
#endif
    if (HAL_FLASHEx_Erase(&erase, &pageError) == HAL_OK) {
        for (uint32_t i = 0; i < sizeof(Config) / 2; i++) {
            HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, FLASH_CFG_ADDR + i * 2, p[i]);
        }
    }
    HAL_FLASH_Lock();
}

static void Config_Load(void)
{
    memcpy(&cfg, (const void *)FLASH_CFG_ADDR, sizeof(Config));
    if (cfg.magic != CFG_MAGIC ||
        cfg.co2Max  < CO2_MIN  || cfg.co2Max  > CO2_MAX ||
        cfg.dustMax < DUST_MIN || cfg.dustMax > DUST_MAX) {
        cfg.magic    = CFG_MAGIC;
        cfg.co2Max   = CO2_DEFAULT;
        cfg.dustMax  = DUST_DEFAULT;
        cfg.reserved = 0;
        /* KHÔNG xóa/ghi Flash lúc khởi động: dùng giá trị mặc định trong RAM.
         * Chỉ ghi Flash khi người dùng bấm SET lưu ngưỡng. */
    }
}

/* ================= HIỂN THỊ ================= */
/* In số nguyên 5 ký tự có màu nền -> ghi đè số cũ, không cần xóa, không nháy */
static void Print_Num(uint16_t x, uint16_t y, uint16_t v, FontDef font,
                      uint16_t fg, uint16_t bg, uint8_t show)
{
    char buf[8];
    if (!show)                 strcpy(buf, "     ");
    else if (v == VAL_INVALID) strcpy(buf, "  ---");
    else                       sprintf(buf, "%5u", (unsigned)v);
    ST7789_WriteString(x, y, buf, font, fg, bg);
}

static void Draw_Static(void)
{
    ST7789_Fill_Color(C_BG);
    ST7789_WriteString(10, 6, "GIAM SAT KHONG KHI", Font_11x18, C_CYAN, C_BG);
    ST7789_DrawFilledRectangle(0, 30, SCR_W, 1, C_GREY);

    ST7789_WriteString(X_LABEL, Y_CO2 + 4,  "eCO2:", Font_11x18, C_WHITE, C_BG);
    ST7789_WriteString(X_UNIT,  Y_CO2 + 4,  "ppm",   Font_11x18, C_WHITE, C_BG);
    ST7789_WriteString(X_LABEL, Y_DUST + 4, "Bui:",  Font_11x18, C_WHITE, C_BG);
    ST7789_WriteString(X_UNIT,  Y_DUST + 4, "ug/m3", Font_11x18, C_WHITE, C_BG);

    ST7789_DrawFilledRectangle(0, 115, SCR_W, 1, C_GREY);
    ST7789_WriteString(X_LABEL,   Y_TH_CO2,  "Nguong CO2:", Font_11x18, C_GREY, C_BG);
    ST7789_WriteString(X_TH_UNIT, Y_TH_CO2,  "ppm",         Font_11x18, C_GREY, C_BG);
    ST7789_WriteString(X_LABEL,   Y_TH_DUST, "Nguong Bui:", Font_11x18, C_GREY, C_BG);
    ST7789_WriteString(X_TH_UNIT, Y_TH_DUST, "ug",          Font_11x18, C_GREY, C_BG);
    lastStatus = -1;
}

/* Chỉ vẽ 2 số ngưỡng (nhanh) -> dùng khi vừa bấm nút */
static void Draw_Thresholds(void)
{
    uint8_t editC = (mode == MODE_SET_CO2), editD = (mode == MODE_SET_DUST);

    /* Ô đang chỉnh: chữ đen nền vàng, nhấp nháy */
    Print_Num(X_TH, Y_TH_CO2, cfg.co2Max, Font_11x18,
              editC ? C_BG : C_YELLOW, editC ? C_YELLOW : C_BG, !editC || blinkShow);
    Print_Num(X_TH, Y_TH_DUST, cfg.dustMax, Font_11x18,
              editD ? C_BG : C_YELLOW, editD ? C_YELLOW : C_BG, !editD || blinkShow);
}

static void Draw_Values(void)
{
    /* Giá trị đo: đỏ nếu vượt ngưỡng, trắng nếu bình thường */
    uint16_t cCo2  = (co2  != VAL_INVALID && co2  > cfg.co2Max)  ? C_RED : C_WHITE;
    uint16_t cDust = (dust != VAL_INVALID && dust > cfg.dustMax) ? C_RED : C_WHITE;
    Print_Num(X_VALUE, Y_CO2,  co2,  Font_16x26, cCo2,  C_BG, 1);
    Print_Num(X_VALUE, Y_DUST, dust, Font_16x26, cDust, C_BG, 1);

    Draw_Thresholds();
}

/* 0 = bình thường, 1 = cảnh báo, 2 = đang cài đặt. Chỉ vẽ lại khi đổi. */
static void Draw_Status(void)
{
    int8_t status = (mode != MODE_RUN) ? 2 : (alarmOn ? 1 : 0);
    if (status == lastStatus) return;
    lastStatus = status;

    uint16_t bg = (status == 1) ? C_RED : (status == 2) ? C_BLUE : C_DGREEN;
    const char *txt = (status == 1) ? "!!! CANH BAO !!!"
                    : (status == 2) ? "SET:tiep UP/DN:chinh"
                    :                 "BINH THUONG";

    ST7789_DrawFilledRectangle(0, Y_STATUS, SCR_W, H_STATUS, bg);
    ST7789_WriteString(10, Y_STATUS + 11, txt, Font_11x18, C_WHITE, bg);
}

/* ================= XỬ LÝ NÚT ================= */
static uint16_t Adjust(uint16_t v, int32_t delta, uint16_t lo, uint16_t hi)
{
    int32_t n = (int32_t)v + delta;
    if (n < lo) n = lo;
    if (n > hi) n = hi;
    return (uint16_t)n;
}

/* Xử lý các lần bấm đã ghi nhận. Trả 1 nếu ngưỡng/chế độ thay đổi (cần vẽ lại). */
static uint8_t Handle_Buttons(void)
{
    uint8_t nSet  = Take_Event(&evSet,  &seenSet);
    uint8_t nUp   = Take_Event(&evUp,   &seenUp);
    uint8_t nDown = Take_Event(&evDown, &seenDown);
    uint8_t changed = 0;

    while (nSet--) {
        lastKey = HAL_GetTick();
        blinkShow = 1;
        changed = 1;
        if (mode == MODE_RUN)          { cfgBackup = cfg; mode = MODE_SET_CO2; }
        else if (mode == MODE_SET_CO2) { mode = MODE_SET_DUST; }
        else {
            /* Chỉ ghi Flash khi có thay đổi -> đỡ hao Flash */
            if (cfg.co2Max != cfgBackup.co2Max || cfg.dustMax != cfgBackup.dustMax) Config_Save();
            mode = MODE_RUN;
        }
    }

    if (mode == MODE_RUN) return changed;     /* UP/DOWN không tác dụng khi chạy */

    int32_t steps = (int32_t)nUp - (int32_t)nDown;   /* UP = tăng, DOWN = giảm */
    if (steps) {
        lastKey = HAL_GetTick();
        blinkShow = 1;               /* đang bấm thì hiện số */
        changed = 1;
        if (mode == MODE_SET_CO2)
            cfg.co2Max  = Adjust(cfg.co2Max,  steps * CO2_STEP,  CO2_MIN,  CO2_MAX);
        else
            cfg.dustMax = Adjust(cfg.dustMax, steps * DUST_STEP, DUST_MIN, DUST_MAX);
    }

    if ((HAL_GetTick() - lastKey) > EDIT_TIMEOUT) {   /* hết giờ: bỏ thay đổi */
        cfg  = cfgBackup;
        mode = MODE_RUN;
        changed = 1;
    }
    return changed;
}

/* ================= CẢNH BÁO ================= */
static void Check_Alarm(void)
{
    uint8_t co2Ok  = (co2  != VAL_INVALID);
    uint8_t dustOk = (dust != VAL_INVALID);

    uint8_t over = (co2Ok  && co2  > cfg.co2Max) ||
                   (dustOk && dust > cfg.dustMax);
    uint8_t clear = (!co2Ok  || co2  + CO2_HYST  < cfg.co2Max) &&
                    (!dustOk || dust + DUST_HYST < cfg.dustMax);

    if (!alarmOn && over)  alarmOn = 1;
    else if (alarmOn && clear) alarmOn = 0;

    /* Cảnh báo chỉ riêng eCO2 (có trễ CO2_HYST) -> còi chỉ kêu theo eCO2 */
    if (!co2AlarmOn && co2Ok && co2 > cfg.co2Max)                     co2AlarmOn = 1;
    else if (co2AlarmOn && (!co2Ok || co2 + CO2_HYST < cfg.co2Max))   co2AlarmOn = 0;

#if APP_USE_BUZZER
    /* Còi kêu ngắt quãng 300 ms; tắt khi đang cài đặt */
    GPIO_PinState s = (alarmOn && mode == MODE_RUN && ((HAL_GetTick() / 300) & 1))
                      ? GPIO_PIN_SET : GPIO_PIN_RESET;
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, s);
#endif
}

/* ================= API ================= */
void App_Init(void)
{
    ST7789_Init();       /* khởi tạo màn TRƯỚC, không phụ thuộc Flash */
    Config_Load();       /* chỉ đọc Flash, không xóa */
    Draw_Static();
    Draw_Values();
    Draw_Status();
}

void App_UpdateSensor(uint16_t co2_ppm, uint16_t dust_ugm3)
{
    co2  = co2_ppm;
    dust = dust_ugm3;
}

uint16_t App_GetCo2Threshold(void)  { return cfg.co2Max; }
uint16_t App_GetDustThreshold(void) { return cfg.dustMax; }
uint8_t  App_IsAlarm(void)          { return alarmOn; }
uint8_t  App_IsCo2Alarm(void)       { return co2AlarmOn; }

void App_Loop(void)
{
    uint32_t now = HAL_GetTick();

    if (Handle_Buttons()) {
        Draw_Status();               /* đổi chế độ -> đổi thanh trạng thái ngay */
        Draw_Thresholds();           /* vẽ lại số ngưỡng NGAY khi bấm */
        lastBlink = now;             /* để số hiện đủ 400 ms rồi mới nháy */
    }

    if ((now - lastBlink) >= 400) {
        lastBlink = now;
        if (mode != MODE_RUN) blinkShow = !blinkShow;
        Draw_Values();
    }

    Check_Alarm();
    Draw_Status();
}
