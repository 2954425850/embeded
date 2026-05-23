#include "lcd_st7789.h"
#include "app_config.h"
#include "spi.h"
#include "cmsis_os.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Internal state */
static pFONT *LCD_AsciiFont;
static uint16_t LCD_FG_Color = 0xFFFF;
static uint16_t LCD_BG_Color = 0x0000;
static uint16_t LCD_W = LCD_WIDTH;
static uint16_t LCD_H = LCD_HEIGHT;
static uint8_t  LCD_X_Off = 0;
static uint8_t  LCD_Y_Off = 0;

/* Pixel buffer for batch writes */
static uint16_t LCD_Buff[1024];

/* ---- Low-level SPI helpers ---- */

static void LCD_CS_L(void) { HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_RESET); }
static void LCD_CS_H(void) { HAL_GPIO_WritePin(LCD_CS_PORT, LCD_CS_PIN, GPIO_PIN_SET); }
static void LCD_DC_Cmd(void) { HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_RESET); }
static void LCD_DC_Dat(void) { HAL_GPIO_WritePin(LCD_DC_PORT, LCD_DC_PIN, GPIO_PIN_SET); }

static void LCD_WriteCmd(uint8_t cmd)
{
    uint8_t d = cmd;
    LCD_DC_Cmd();
    LCD_CS_L();
    HAL_SPI_Transmit(&hspi3, &d, 1, HAL_MAX_DELAY);
    LCD_CS_H();
    LCD_DC_Dat();
}

static void LCD_WriteData8(uint8_t data)
{
    uint8_t d = data;
    LCD_CS_L();
    HAL_SPI_Transmit(&hspi3, &d, 1, HAL_MAX_DELAY);
    LCD_CS_H();
}

static void LCD_WriteData16(uint16_t data)
{
    uint8_t buf[2] = { data >> 8, data & 0xFF };
    LCD_CS_L();
    HAL_SPI_Transmit(&hspi3, buf, 2, HAL_MAX_DELAY);
    LCD_CS_H();
}

static void LCD_WriteBuff16(uint16_t *buff, uint32_t len)
{
    /* Send as 16-bit: HAL SPI is configured as 8-bit, so send byte pairs */
    LCD_CS_L();
    for (uint32_t i = 0; i < len; i++) {
        uint8_t buf[2] = { buff[i] >> 8, buff[i] & 0xFF };
        HAL_SPI_Transmit(&hspi3, buf, 2, HAL_MAX_DELAY);
    }
    LCD_CS_H();
}

/* ---- Public API ---- */

void LCD_BacklightOn(void)  { HAL_GPIO_WritePin(LCD_BL_PORT, LCD_BL_PIN, GPIO_PIN_SET); }
void LCD_BacklightOff(void) { HAL_GPIO_WritePin(LCD_BL_PORT, LCD_BL_PIN, GPIO_PIN_RESET); }

void LCD_SetAddress(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    LCD_CS_L();
    LCD_WriteCmd(0x2A);
    LCD_WriteData16(x1 + LCD_X_Off);
    LCD_WriteData16(x2 + LCD_X_Off);
    LCD_WriteCmd(0x2B);
    LCD_WriteData16(y1 + LCD_Y_Off);
    LCD_WriteData16(y2 + LCD_Y_Off);
    LCD_WriteCmd(0x2C);
    LCD_CS_H();
}

static inline uint16_t LCD_ToRGB565(uint32_t color)
{
    uint16_t r = (uint16_t)((color & 0x00F80000) >> 8);
    uint16_t g = (uint16_t)((color & 0x0000FC00) >> 5);
    uint16_t b = (uint16_t)((color & 0x000000F8) >> 3);
    return r | g | b;
}

void LCD_SetColor(uint32_t color)
{
    LCD_FG_Color = LCD_ToRGB565(color);
}

void LCD_SetBackColor(uint32_t color)
{
    LCD_BG_Color = LCD_ToRGB565(color);
}

void LCD_SetDirection(uint8_t dir)
{
    LCD_CS_L();
    switch (dir) {
    case DIR_H:
        LCD_WriteCmd(0x36); LCD_WriteData8(0x70);
        LCD_X_Off = 0; LCD_Y_Off = 0;
        LCD_W = LCD_HEIGHT; LCD_H = LCD_WIDTH;
        break;
    case DIR_V:
        LCD_WriteCmd(0x36); LCD_WriteData8(0x00);
        LCD_X_Off = 0; LCD_Y_Off = 0;
        LCD_W = LCD_WIDTH; LCD_H = LCD_HEIGHT;
        break;
    case DIR_H_FLIP:
        LCD_WriteCmd(0x36); LCD_WriteData8(0xA0);
        LCD_X_Off = 80; LCD_Y_Off = 0;
        LCD_W = LCD_HEIGHT; LCD_H = LCD_WIDTH;
        break;
    case DIR_V_FLIP:
        LCD_WriteCmd(0x36); LCD_WriteData8(0xC0);
        LCD_X_Off = 0; LCD_Y_Off = 80;
        LCD_W = LCD_WIDTH; LCD_H = LCD_HEIGHT;
        break;
    }
    LCD_CS_H();
}

void LCD_Init(void)
{
    osDelay(5);
    LCD_CS_L();

    LCD_WriteCmd(0x36); LCD_WriteData8(0x00);
    LCD_WriteCmd(0x3A); LCD_WriteData8(0x05); /* 16-bit RGB565 */

    LCD_WriteCmd(0xB2);
    LCD_WriteData8(0x0C); LCD_WriteData8(0x0C);
    LCD_WriteData8(0x00); LCD_WriteData8(0x33); LCD_WriteData8(0x33);

    LCD_WriteCmd(0xB7); LCD_WriteData8(0x35);
    LCD_WriteCmd(0xBB); LCD_WriteData8(0x19);
    LCD_WriteCmd(0xC0); LCD_WriteData8(0x2C);
    LCD_WriteCmd(0xC2); LCD_WriteData8(0x01);
    LCD_WriteCmd(0xC3); LCD_WriteData8(0x12);
    LCD_WriteCmd(0xC4); LCD_WriteData8(0x20);
    LCD_WriteCmd(0xC6); LCD_WriteData8(0x0F);
    LCD_WriteCmd(0xD0); LCD_WriteData8(0xA4); LCD_WriteData8(0xA1);

    /* Gamma positive */
    LCD_WriteCmd(0xE0);
    LCD_WriteData8(0xD0); LCD_WriteData8(0x04); LCD_WriteData8(0x0D);
    LCD_WriteData8(0x11); LCD_WriteData8(0x13); LCD_WriteData8(0x2B);
    LCD_WriteData8(0x3F); LCD_WriteData8(0x54); LCD_WriteData8(0x4C);
    LCD_WriteData8(0x18); LCD_WriteData8(0x0D); LCD_WriteData8(0x0B);
    LCD_WriteData8(0x1F); LCD_WriteData8(0x23);

    /* Gamma negative */
    LCD_WriteCmd(0xE1);
    LCD_WriteData8(0xD0); LCD_WriteData8(0x04); LCD_WriteData8(0x0C);
    LCD_WriteData8(0x11); LCD_WriteData8(0x13); LCD_WriteData8(0x2C);
    LCD_WriteData8(0x3F); LCD_WriteData8(0x44); LCD_WriteData8(0x51);
    LCD_WriteData8(0x2F); LCD_WriteData8(0x1F); LCD_WriteData8(0x1F);
    LCD_WriteData8(0x20); LCD_WriteData8(0x23);

    LCD_WriteCmd(0x21); /* Inversion on */
    LCD_WriteCmd(0x11); /* Sleep out */
    osDelay(120);
    LCD_WriteCmd(0x29); /* Display on */

    LCD_CS_H();

    LCD_SetDirection(DIR_V);
    LCD_SetBackColor(LCD_BLACK);
    LCD_SetColor(LCD_WHITE);
    LCD_Clear();
    LCD_SetAsciiFont(&ASCII_Font24);
    LCD_BacklightOn();
}

void LCD_Clear(void)
{
    LCD_SetAddress(0, 0, LCD_W - 1, LCD_H - 1);
    uint32_t total = (uint32_t)LCD_W * LCD_H;
    LCD_CS_L();
    for (uint32_t i = 0; i < total; i++) {
        uint8_t buf[2] = { LCD_BG_Color >> 8, LCD_BG_Color & 0xFF };
        HAL_SPI_Transmit(&hspi3, buf, 2, HAL_MAX_DELAY);
    }
    LCD_CS_H();
}

void LCD_DrawPoint(uint16_t x, uint16_t y)
{
    LCD_SetAddress(x, y, x, y);
    LCD_WriteData16(LCD_FG_Color);
}

void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    LCD_SetAddress(x, y, x + w - 1, y + h - 1);
    uint32_t total = (uint32_t)w * h;
    LCD_CS_L();
    for (uint32_t i = 0; i < total; i++) {
        uint8_t buf[2] = { LCD_FG_Color >> 8, LCD_FG_Color & 0xFF };
        HAL_SPI_Transmit(&hspi3, buf, 2, HAL_MAX_DELAY);
    }
    LCD_CS_H();
}

void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)
{
    int16_t dx = abs(x2 - x1);
    int16_t dy = abs(y2 - y1);
    int16_t sx = (x1 < x2) ? 1 : -1;
    int16_t sy = (y1 < y2) ? 1 : -1;
    int16_t err = dx - dy;
    int16_t e2;

    while (1) {
        LCD_DrawPoint(x1, y1);
        if (x1 == x2 && y1 == y2) break;
        e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx)  { err += dx; y1 += sy; }
    }
}

void LCD_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    LCD_DrawLine(x, y, x + w - 1, y);
    LCD_DrawLine(x, y + h - 1, x + w - 1, y + h - 1);
    LCD_DrawLine(x, y, x, y + h - 1);
    LCD_DrawLine(x + w - 1, y, x + w - 1, y + h - 1);
}

void LCD_DrawCircle(uint16_t x0, uint16_t y0, uint16_t r)
{
    int16_t f = 1 - r;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * r;
    int16_t cx = 0;
    int16_t cy = r;

    LCD_DrawPoint(x0, y0 + r);
    LCD_DrawPoint(x0, y0 - r);
    LCD_DrawPoint(x0 + r, y0);
    LCD_DrawPoint(x0 - r, y0);

    while (cx < cy) {
        if (f >= 0) { cy--; ddF_y += 2; f += ddF_y; }
        cx++; ddF_x += 2; f += ddF_x;
        LCD_DrawPoint(x0 + cx, y0 + cy);
        LCD_DrawPoint(x0 - cx, y0 + cy);
        LCD_DrawPoint(x0 + cx, y0 - cy);
        LCD_DrawPoint(x0 - cx, y0 - cy);
        LCD_DrawPoint(x0 + cy, y0 + cx);
        LCD_DrawPoint(x0 - cy, y0 + cx);
        LCD_DrawPoint(x0 + cy, y0 - cx);
        LCD_DrawPoint(x0 - cy, y0 - cx);
    }
}

void LCD_FillCircle(uint16_t x0, uint16_t y0, uint16_t r)
{
    int16_t f = 1 - r;
    int16_t ddF_x = 1;
    int16_t ddF_y = -2 * r;
    int16_t cx = 0;
    int16_t cy = r;

    for (int16_t i = y0 - r; i <= y0 + r; i++)
        LCD_DrawPoint(x0, i);

    while (cx < cy) {
        if (f >= 0) { cy--; ddF_y += 2; f += ddF_y; }
        cx++; ddF_x += 2; f += ddF_x;
        for (int16_t i = y0 - cy; i <= y0 + cy; i++) {
            LCD_DrawPoint(x0 + cx, i);
            LCD_DrawPoint(x0 - cx, i);
        }
        for (int16_t i = y0 - cx; i <= y0 + cx; i++) {
            LCD_DrawPoint(x0 + cy, i);
            LCD_DrawPoint(x0 - cy, i);
        }
    }
}

void LCD_SetAsciiFont(pFONT *font)
{
    LCD_AsciiFont = font;
}

void LCD_DisplayChar(uint16_t x, uint16_t y, uint8_t c)
{
    uint16_t idx = 0, cnt = 0, i = 0, w = 0;
    uint8_t ch;

    c = c - 32;
    if (c >= 96) c = 0;  /* clamp to space for out-of-range chars */
    for (idx = 0; idx < LCD_AsciiFont->Sizes; idx++) {
        ch = LCD_AsciiFont->pTable[c * LCD_AsciiFont->Sizes + idx];
        for (cnt = 0; cnt < 8; cnt++) {
            LCD_Buff[i++] = (ch & 0x01) ? LCD_FG_Color : LCD_BG_Color;
            ch >>= 1;
            w++;
            if (w == LCD_AsciiFont->Width) { w = 0; break; }
        }
    }
    LCD_SetAddress(x, y, x + LCD_AsciiFont->Width - 1, y + LCD_AsciiFont->Height - 1);
    LCD_WriteBuff16(LCD_Buff, LCD_AsciiFont->Width * LCD_AsciiFont->Height);
}

void LCD_DisplayString(uint16_t x, uint16_t y, const char *str)
{
    while (*str && x < LCD_W) {
        LCD_DisplayChar(x, y, *str);
        x += LCD_AsciiFont->Width;
        str++;
    }
}

void LCD_DisplayNumber(uint16_t x, uint16_t y, int32_t num, uint8_t len)
{
    char buf[16];
    snprintf(buf, sizeof(buf), "%*d", len, num);
    LCD_DisplayString(x, y, buf);
}

void LCD_DisplayDecimals(uint16_t x, uint16_t y, float val, uint8_t len, uint8_t decs)
{
    char buf[24];
    snprintf(buf, sizeof(buf), "%*.*f", len, decs, (double)val);
    LCD_DisplayString(x, y, buf);
}
