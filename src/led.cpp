// led.cpp - RGB LED, common anode: a LOW pin turns the colour on
//   p23 = P2.3 red, p24 = P2.2 green, p25 = P2.1 blue
#include "board.h"
#include "led.h"

bool lightsOn = true;

static volatile uint8_t  steady  = LED_OFF;
static volatile uint32_t flashTo = 0;      // ms time when the flash ends (0 = none)

static const uint32_t PIN_R = 1u << 3;
static const uint32_t PIN_G = 1u << 2;
static const uint32_t PIN_B = 1u << 1;

static void output(uint8_t c)
{
    if (!lightsOn) c = LED_OFF;
    uint32_t on = 0;
    if (c & LED_RED)   on |= PIN_R;
    if (c & LED_GREEN) on |= PIN_G;
    if (c & LED_BLUE)  on |= PIN_B;
    LPC_GPIO2->FIOSET = (PIN_R | PIN_G | PIN_B) & ~on;   // off = high
    LPC_GPIO2->FIOCLR = on;                              // on  = low
}

void ledInit()
{
    LPC_PINCON->PINSEL4 &= ~((3u << 2) | (3u << 4) | (3u << 6));   // P2.1..P2.3 GPIO
    LPC_GPIO2->FIODIR   |= PIN_R | PIN_G | PIN_B;
    output(LED_OFF);
}

void ledSet(uint8_t color)
{
    steady = color;
    if (!flashTo) output(color);
}

void ledFlash(uint8_t color, int durMs)
{
    flashTo = 0;
    output(color);
    uint32_t t = ms + (uint32_t)durMs;
    flashTo = t ? t : 1;
}

void ledTick()
{
    if (flashTo && (int32_t)(ms - flashTo) >= 0) {
        flashTo = 0;
        output(steady);
    }
}
