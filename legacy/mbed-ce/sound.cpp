// sound.cpp - simple square-wave sounds on the Application Board speaker
#include "mbed.h"
#include "sound.h"

static PwmOut  spk(p26);
static Timeout stopper;
bool soundOn = true;

static const float VOLUME = 0.3f;   // PWM duty cycle

static void silence() { spk.write(0.0f); }

void soundInit()
{
    spk.period_us(1000);
    spk.write(0.0f);
}

void beep(int freqHz, int durMs)
{
    if (!soundOn || freqHz <= 0) return;
    stopper.detach();
    spk.period_us(1000000 / freqHz);
    spk.write(VOLUME);
    stopper.attach(&silence, std::chrono::milliseconds(durMs));
}

void jingle(const uint16_t *notes, int n, int noteMs)
{
    if (!soundOn) return;
    stopper.detach();
    for (int i = 0; i < n; i++) {
        if (notes[i]) {
            spk.period_us(1000000 / notes[i]);
            spk.write(VOLUME);
        } else {
            spk.write(0.0f);
        }
        wait_us(noteMs * 1000);
    }
    spk.write(0.0f);
}
