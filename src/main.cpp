// ARM GAME BOX - mbed NXP LPC1768 + mbed Application Board (Keil, no mbed library)
// Menu: Up/Down choose, Center start. In a game, hold Center 1.5 s to pause.
#include "board.h"
#include "lcd.h"
#include "input.h"
#include "sound.h"
#include "led.h"
#include "storage.h"
#include "games.h"
#include <stdio.h>
#include <stdlib.h>

static void drawRow(int y, const char *label, const char *value)
{
    drawText(0, y, label);
    drawText(128 - textWidth(value), y, value);
}

static void showHighScores()
{
    char buf[20];
    clearFb();
    sprintf(buf, "%lu", (unsigned long)save.tetris);
    drawRow(0, "TETRIS", buf);
    sprintf(buf, "%lu", (unsigned long)save.snake);
    drawRow(8, "SNAKE", buf);
    sprintf(buf, "%lu", (unsigned long)save.dino);
    drawRow(16, "DINO RUN", buf);
    sprintf(buf, "W%lu L%lu", (unsigned long)save.pongWins, (unsigned long)save.pongLosses);
    drawRow(24, "PONG VS CPU", buf);
    lcdFlush();

    waitAllReleased();
    while (true) {
        keysPoll();
        if (keyPressed(K_CENTER | K_LEFT)) break;
        wait_us(5000);
    }
    waitAllReleased();
}

static void resetScores()
{
    static const char *const answers[2] = {"NO", "YES, ERASE ALL"};
    if (menuSelect("RESET SCORES?", answers, 2, 0) != 1) return;
    storageReset();
    clearFb();
    drawCentered(12, "SCORES CLEARED");
    lcdFlush();
    ledFlash(LED_RED, 500);
    delayMs(1000);
}

int main()
{
    inputInit();               // board, SysTick, joystick, ADC
    soundInit();
    ledInit();
    lcdInit();
    storageLoad();             // scores + sound/light settings from flash

    // splash screen with a small colour sweep
    clearFb();
    drawCentered(1, "ARM GAME BOX");
    hLine(20, 107, 10);
    drawCentered(14, "LPC1768");
    drawCentered(24, "PRESS CENTER");
    lcdFlush();
    static const uint16_t HELLO[] = {523, 659, 784};
    static const uint8_t SWEEP[3] = {LED_RED, LED_GREEN, LED_BLUE};
    for (int i = 0; i < 3; i++) {
        ledFlash(SWEEP[i], 90);
        jingle(&HELLO[i], 1, 90);
    }
    while (!keysRaw()) wait_us(1000);
    srand(ms);                 // different games every time
    waitAllReleased();

    int sel = 0;
    while (true) {
        const char *items[8];
        items[0] = "TETRIS";
        items[1] = "SNAKE";
        items[2] = "DINO RUN";
        items[3] = "PONG";
        items[4] = "HIGH SCORES";
        items[5] = soundOn  ? "SOUND: ON"  : "SOUND: OFF";
        items[6] = lightsOn ? "LIGHTS: ON" : "LIGHTS: OFF";
        items[7] = "RESET SCORES";

        int c = menuSelect(0, items, 8, sel);
        if (c < 0) continue;
        sel = c;

        switch (c) {
        case 0: playTetris(); break;
        case 1: playSnake();  break;
        case 2: playDino();   break;
        case 3: {
            static const char *const modes[2] = {"1 PLAYER", "2 PLAYERS KNOBS"};
            int m = menuSelect("PONG", modes, 2, 0);
            if (m >= 0) playPong(m == 1);
            break;
        }
        case 4: showHighScores(); break;
        case 5:
            soundOn = !soundOn;
            storageStore();
            if (soundOn) beep(1200, 60);
            break;
        case 6:
            lightsOn = !lightsOn;
            storageStore();
            ledFlash(LED_WHITE, 300);
            break;
        case 7: resetScores(); break;
        }
        ledSet(LED_OFF);
    }
}
