// lcd.h - C12832 128x32 LCD (ST7565R) on the mbed Application Board
#pragma once
#include <stdint.h>

void lcdInit();
void lcdFlush();
void clearFb();

void setPx(int x, int y);
void clrPx(int x, int y);
void fillRect(int x, int y, int w, int h, bool on = true);
void drawRect(int x, int y, int w, int h);
void hLine(int x0, int x1, int y);
void vLine(int x, int y0, int y1);

// 5x7 font, upper case, 6 px per character
void drawText(int x, int y, const char *s, bool on = true);
void drawCentered(int y, const char *s, bool on = true);
int  textWidth(const char *s);

// Sprite from strings: any non-space character is a pixel
void drawSprite(int x, int y, const char *const *rows, int h);
