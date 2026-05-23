#ifndef __LCD_ST7789_H
#define __LCD_ST7789_H

#include "main.h"
#include <stdint.h>
#include "lcd_fonts.h"

/* LCD dimensions */
#define LCD_WIDTH   240
#define LCD_HEIGHT  240

/* Direction constants */
#define DIR_V        0
#define DIR_H        1
#define DIR_V_FLIP   2
#define DIR_H_FLIP   3

/* Color definitions (RGB888) */
#define LCD_BLACK   0x000000
#define LCD_WHITE   0xFFFFFF
#define LCD_RED     0xFF0000
#define LCD_GREEN   0x00FF00
#define LCD_BLUE    0x0000FF
#define LCD_YELLOW  0xFFFF00
#define LCD_CYAN    0x00FFFF

/* Init and basic ops */
void LCD_Init(void);
void LCD_Clear(void);
void LCD_SetAddress(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void LCD_SetColor(uint32_t color);
void LCD_SetBackColor(uint32_t color);
void LCD_SetDirection(uint8_t dir);

/* Drawing primitives */
void LCD_DrawPoint(uint16_t x, uint16_t y);
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void LCD_DrawCircle(uint16_t x, uint16_t y, uint16_t r);
void LCD_FillCircle(uint16_t x, uint16_t y, uint16_t r);

/* Text display */
void LCD_SetAsciiFont(pFONT *font);
void LCD_DisplayChar(uint16_t x, uint16_t y, uint8_t c);
void LCD_DisplayString(uint16_t x, uint16_t y, const char *str);
void LCD_DisplayNumber(uint16_t x, uint16_t y, int32_t num, uint8_t len);
void LCD_DisplayDecimals(uint16_t x, uint16_t y, float val, uint8_t len, uint8_t decs);

/* Backlight control */
void LCD_BacklightOn(void);
void LCD_BacklightOff(void);

#endif /* __LCD_ST7789_H */
