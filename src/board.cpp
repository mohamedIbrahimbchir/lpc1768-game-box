// board.cpp - clocks, 1 ms SysTick, microsecond delay, joystick, potentiometers
//
// mbed pin -> LPC1768 pin used by this project
//   p5  P0.9   LCD MOSI (SSP1)        p15 P0.23  joystick up
//   p6  P0.8   LCD reset              p12 P0.17  joystick down
//   p7  P0.7   LCD SCK  (SSP1)        p13 P0.15  joystick left
//   p8  P0.6   LCD A0                 p16 P0.24  joystick right
//   p11 P0.18  LCD chip select        p14 P0.16  joystick center
//   p19 P1.30  pot 1 (AD0.4)          p26 P2.0   speaker (PWM1.1)
//   p20 P1.31  pot 2 (AD0.5)          p23 P2.3   RGB LED red   (low = on)
//                                     p24 P2.2   RGB LED green
//                                     p25 P2.1   RGB LED blue
#include "board.h"
#include "led.h"

volatile uint32_t ms = 0;

extern "C" void SysTick_Handler(void)
{
    ms = ms + 1;
    soundTick();
    ledTick();
}

void boardInit()
{
    SystemCoreClockUpdate();

    // power: PWM1 (bit 6), SSP1 (bit 10), ADC (bit 12), GPIO (bit 15)
    LPC_SC->PCONP |= (1u << 6) | (1u << 10) | (1u << 12) | (1u << 15);

    // 1 ms tick
    SysTick_Config(SystemCoreClock / 1000);

    // cycle counter for wait_us()
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    // joystick P0.15, P0.16, P0.17, P0.23, P0.24: GPIO inputs with pull-down
    LPC_PINCON->PINSEL0  &= ~(3u << 30);
    LPC_PINCON->PINSEL1  &= ~((3u << 0) | (3u << 2) | (3u << 14) | (3u << 16));
    LPC_PINCON->PINMODE0 |=  (3u << 30);
    LPC_PINCON->PINMODE1 |=  (3u << 0) | (3u << 2) | (3u << 14) | (3u << 16);
    LPC_GPIO0->FIODIR    &= ~((1u << 15) | (1u << 16) | (1u << 17) | (1u << 23) | (1u << 24));

    // potentiometers P1.30 = AD0.4, P1.31 = AD0.5, no pull resistors
    LPC_PINCON->PINSEL3  |= (3u << 28) | (3u << 30);
    LPC_PINCON->PINMODE3 = (LPC_PINCON->PINMODE3 & ~((3u << 28) | (3u << 30))) | (2u << 28) | (2u << 30);
    // ADC on, clock = PCLK / 2 (PCLK = CCLK / 4 -> about 12.5 MHz, max 13 MHz)
    LPC_ADC->ADCR = (1u << 8) | (1u << 21);
}

void wait_us(uint32_t us)
{
    uint32_t start = DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000u);
    while (DWT->CYCCNT - start < ticks) { }
}

uint8_t joystickRaw()
{
    uint32_t p = LPC_GPIO0->FIOPIN;
    uint8_t k = 0;
    if (p & (1u << 23)) k |= 1;    // up
    if (p & (1u << 17)) k |= 2;    // down
    if (p & (1u << 15)) k |= 4;    // left
    if (p & (1u << 24)) k |= 8;    // right
    if (p & (1u << 16)) k |= 16;   // center
    return k;
}

float readPot(int n)
{
    uint32_t ch = (n == 2) ? 5 : 4;
    LPC_ADC->ADCR = (LPC_ADC->ADCR & ~(0xFFu | (7u << 24))) | (1u << ch) | (1u << 24);
    uint32_t r;
    do { r = LPC_ADC->ADGDR; } while (!(r & (1u << 31)));
    LPC_ADC->ADCR &= ~(7u << 24);
    return ((r >> 4) & 0xFFF) / 4095.0f;
}
