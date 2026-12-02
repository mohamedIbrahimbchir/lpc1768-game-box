// sound.h - onboard speaker (p26)
#pragma once
#include <stdint.h>

extern bool soundOn;

void soundInit();
void beep(int freqHz, int durMs);                          // non-blocking
void jingle(const uint16_t *notes, int n, int noteMs);     // blocking, 0 = rest
