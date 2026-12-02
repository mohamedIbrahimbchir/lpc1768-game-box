// led.h - RGB LED on the mbed Application Board (p23 red, p24 green, p25 blue)
#pragma once
#include <stdint.h>

const uint8_t LED_OFF     = 0;
const uint8_t LED_RED     = 1;
const uint8_t LED_GREEN   = 2;
const uint8_t LED_YELLOW  = 3;   // red + green
const uint8_t LED_BLUE    = 4;
const uint8_t LED_MAGENTA = 5;   // red + blue
const uint8_t LED_CYAN    = 6;   // green + blue
const uint8_t LED_WHITE   = 7;

extern bool lightsOn;

void ledInit();
void ledSet(uint8_t color);              // stays on until changed
void ledFlash(uint8_t color, int durMs); // non-blocking, then back to the steady color
void ledTick();                          // called every 1 ms from SysTick
