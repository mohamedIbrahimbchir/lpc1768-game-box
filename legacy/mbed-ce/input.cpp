// input.cpp - joystick, clock, pause / end / menu screens
#include "mbed.h"
#include "input.h"
#include "lcd.h"
#include "sound.h"

using namespace std::chrono_literals;

static DigitalIn jUp(p15), jDown(p12), jLeft(p13), jRight(p16), jCenter(p14);
static Ticker tick;
volatile uint32_t ms = 0;

static uint8_t keysNow = 0, keysPrev = 0;
static uint32_t centerSince = 0;

static void onTick() { ms = ms + 1; }

void inputInit()
{
    jUp.mode(PullDown);
    jDown.mode(PullDown);
    jLeft.mode(PullDown);
    jRight.mode(PullDown);
    jCenter.mode(PullDown);
    tick.attach(&onTick, 1ms);
}

uint8_t keysRaw()
{
    uint8_t k = 0;
    if (jUp)     k |= K_UP;
    if (jDown)   k |= K_DOWN;
    if (jLeft)   k |= K_LEFT;
    if (jRight)  k |= K_RIGHT;
    if (jCenter) k |= K_CENTER;
    return k;
}

void keysPoll()
{
    keysPrev = keysNow;
    keysNow = keysRaw();
}

bool keyHeld(uint8_t mask)    { return (keysNow & mask) != 0; }
bool keyPressed(uint8_t mask) { return (keysNow & mask) && !(keysPrev & mask); }

void delayMs(uint32_t t)
{
    uint32_t start = ms;
    while (ms - start < t) wait_us(500);
}

void waitAllReleased()
{
    while (keysRaw()) wait_us(1000);
    delayMs(30);
    keysNow = keysPrev = keysRaw();
    centerSince = ms;
}

PauseResult checkPause()
{
    if (!(keysNow & K_CENTER)) { centerSince = ms; return PAUSE_NONE; }
    if (ms - centerSince < 1500) return PAUSE_NONE;

    fillRect(12, 3, 104, 26, false);
    drawRect(12, 3, 104, 26);
    drawCentered(7, "PAUSED");
    drawCentered(18, "C:RESUME L:MENU");
    lcdFlush();
    beep(600, 60);
    waitAllReleased();

    while (true) {
        keysPoll();
        if (keyPressed(K_CENTER)) { waitAllReleased(); return PAUSE_RESUMED; }
        if (keyPressed(K_LEFT))   { waitAllReleased(); return PAUSE_MENU; }
        wait_us(5000);
    }
}

bool endScreen(const char *line1, const char *line2)
{
    delayMs(300);
    waitAllReleased();
    clearFb();
    drawCentered(1, line1);
    drawCentered(12, line2);
    drawCentered(24, "C:AGAIN  L:MENU");
    lcdFlush();

    while (true) {
        keysPoll();
        if (keyPressed(K_CENTER)) { waitAllReleased(); return true; }
        if (keyPressed(K_LEFT))   { waitAllReleased(); return false; }
        wait_us(5000);
    }
}

int menuSelect(const char *title, const char *const *items, int n, int sel)
{
    const int firstY  = title ? 8 : 0;
    const int visible = title ? 3 : 4;
    int top = 0;
    uint32_t lastMove = 0;
    bool dirty = true;

    waitAllReleased();
    while (true) {
        keysPoll();
        uint32_t now = ms;

        if (keyHeld(K_UP | K_DOWN)) {
            bool fresh = keyPressed(K_UP | K_DOWN);
            if (fresh || now - lastMove >= 200) {
                sel += keyHeld(K_UP) ? -1 : 1;
                if (sel < 0) sel = n - 1;
                if (sel >= n) sel = 0;
                lastMove = now;
                beep(1400, 8);
                dirty = true;
            }
        }
        if (keyPressed(K_CENTER)) { beep(1800, 25); waitAllReleased(); return sel; }
        if (keyPressed(K_LEFT))   { waitAllReleased(); return -1; }

        if (dirty) {
            if (sel < top) top = sel;
            if (sel >= top + visible) top = sel - visible + 1;

            clearFb();
            if (title) {
                drawCentered(0, title);
                hLine(0, 127, 7);
            }
            for (int i = 0; i < visible && top + i < n; i++) {
                int y = firstY + i * 8;
                if (top + i == sel) {
                    fillRect(0, y, 122, 8);
                    drawText(4, y + 1, items[top + i], false);
                } else {
                    drawText(4, y + 1, items[top + i]);
                }
            }
            // scroll bar
            if (n > visible) {
                int barH = 32 - firstY;
                int h = barH * visible / n;
                int y = firstY + (barH - h) * top / (n - visible);
                fillRect(125, y, 2, h);
            }
            lcdFlush();
            dirty = false;
        }
        wait_us(5000);
    }
}
