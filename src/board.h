// board.h - bare-metal hardware layer for mbed NXP LPC1768 + mbed Application Board
// No mbed library: registers only (CMSIS LPC17xx.h from the Keil device pack).
#pragma once
#include "LPC17xx.h"
#include <stdint.h>

extern volatile uint32_t ms;       // milliseconds since start (SysTick)

void  boardInit();                 // clocks, SysTick, DWT, joystick, ADC
void  wait_us(uint32_t us);        // busy wait

uint8_t joystickRaw();             // bit0 up, bit1 down, bit2 left, bit3 right, bit4 center
float   readPot(int n);            // n = 1 or 2, returns 0.0 .. 1.0

// Called from SysTick_Handler every 1 ms (used by sound.cpp to stop beeps)
void  soundTick();
