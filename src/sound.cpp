// sound.cpp - square-wave sounds on the speaker (p26 = P2.0 = PWM1.1)
#include "board.h"
#include "sound.h"

bool soundOn = true;

static const float VOLUME = 0.3f;          // PWM duty cycle
static volatile uint32_t stopAt = 0;       // ms time to stop the current beep (0 = none)

static uint32_t pclk() { return SystemCoreClock / 4; }

static void toneOn(int freqHz)
{
    uint32_t period = pclk() / (uint32_t)freqHz;
    LPC_PWM1->MR0 = period;
    LPC_PWM1->MR1 = (uint32_t)(period * VOLUME);
    LPC_PWM1->LER = (1u << 0) | (1u << 1);
}

static void toneOff()
{
    LPC_PWM1->MR1 = 0;
    LPC_PWM1->LER = (1u << 1);
}

void soundInit()
{
    LPC_PINCON->PINSEL4 = (LPC_PINCON->PINSEL4 & ~3u) | 1u;   // P2.0 = PWM1.1
    LPC_PWM1->TCR = 2;                      // reset
    LPC_PWM1->PR  = 0;
    LPC_PWM1->MCR = (1u << 1);              // reset counter on MR0
    LPC_PWM1->MR0 = pclk() / 1000;
    LPC_PWM1->MR1 = 0;
    LPC_PWM1->LER = (1u << 0) | (1u << 1);
    LPC_PWM1->PCR = (1u << 9);              // PWM1.1 output on
    LPC_PWM1->TCR = (1u << 0) | (1u << 3);  // counter + PWM mode on
}

void soundTick()                            // called every 1 ms from SysTick
{
    if (stopAt && (int32_t)(ms - stopAt) >= 0) {
        toneOff();
        stopAt = 0;
    }
}

void beep(int freqHz, int durMs)
{
    if (!soundOn || freqHz <= 0) return;
    stopAt = 0;
    toneOn(freqHz);
    uint32_t t = ms + (uint32_t)durMs;
    stopAt = t ? t : 1;
}

void jingle(const uint16_t *notes, int n, int noteMs)
{
    if (!soundOn) return;
    stopAt = 0;
    for (int i = 0; i < n; i++) {
        if (notes[i]) toneOn(notes[i]);
        else          toneOff();
        wait_us((uint32_t)noteMs * 1000);
    }
    toneOff();
}
