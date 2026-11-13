/*
 * Based on Floyd-Fish/ST7789-STM32 (https://github.com/Floyd-Fish/ST7789-STM32), GPL-3.0.
 * Modified 2026-10: removed test image declarations.
 */
#ifndef __FONT_H
#define __FONT_H

#include "stdint.h"

typedef struct {
    const uint8_t width;
    uint8_t height;
    const uint16_t *data;
} FontDef;

//Font lib.
extern FontDef Font_7x10;
extern FontDef Font_11x18;
extern FontDef Font_16x26;

#endif
