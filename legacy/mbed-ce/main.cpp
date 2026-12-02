// ARM GAME BOX - mbed NXP LPC1768 + mbed Application Board
// Menu: Up/Down choose, Center start. In a game, hold Center 1.5 s to pause.
#include "mbed.h"
#include "lcd.h"
#include "input.h"
#include "sound.h"
#include "games.h"
#include <cstdlib>

int main()
{
    inputInit();
    soundInit();
    lcdInit();

    // splash screen
    clearFb();
    drawCentered(1, "ARM GAME BOX");
    hLine(20, 107, 10);
    drawCentered(14, "LPC1768");
    drawCentered(24, "PRESS CENTER");
    lcdFlush();
    static const uint16_t HELLO[] = {523, 659, 784};
    jingle(HELLO, 3, 90);
    while (!keysRaw()) wait_us(1000);
    srand(ms);                   // different games every time
    waitAllReleased();

    int sel = 0;
    while (true) {
        const char *items[5] = {
            "TETRIS", "SNAKE", "DINO RUN", "PONG",
            soundOn ? "SOUND: ON" : "SOUND: OFF"
        };
        int c = menuSelect(nullptr, items, 5, sel);
        if (c < 0) continue;
        sel = c;

        switch (c) {
        case 0: playTetris(); break;
        case 1: playSnake();  break;
        case 2: playDino();   break;
        case 3: {
            const char *modes[2] = {"1 PLAYER", "2 PLAYERS KNOBS"};
            int m = menuSelect("PONG", modes, 2, 0);
            if (m >= 0) playPong(m == 1);
            break;
        }
        case 4:
            soundOn = !soundOn;
            if (soundOn) beep(1200, 60);
            break;
        }
    }
}
