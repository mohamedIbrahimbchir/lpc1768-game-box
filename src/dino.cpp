// dino.cpp - endless runner: jump over cacti, duck under birds
#include "board.h"
#include "lcd.h"
#include "input.h"
#include "sound.h"
#include "games.h"
#include "led.h"
#include "storage.h"
#include <stdio.h>
#include <stdlib.h>

namespace {

const int GROUND = 28;          // y of the ground line
const int DINO_X = 8;
const int FRAME_MS = 25;

const char *const DINO_A[10] = {
    "    ####", "    # ##", "    ####", "    ##  ", "#  #### ",
    "######  ", " #####  ", "  ###   ", "  #  #  ", "  ##    "
};
const char *const DINO_B[10] = {
    "    ####", "    # ##", "    ####", "    ##  ", "#  #### ",
    "######  ", " #####  ", "  ###   ", "  #  #  ", "     ## "
};
const char *const DINO_DUCK_A[6] = {
    "        ###", "#  ########", "#########  ", " #######   ", "  #  #     ", "  ##       "
};
const char *const DINO_DUCK_B[6] = {
    "        ###", "#  ########", "#########  ", " #######   ", "  #  #     ", "     ##    "
};
const char *const CACTUS_S[9] = {
    "  ##  ", "  ## #", "# ## #", "# ####", "####  ",
    "  ##  ", "  ##  ", "  ##  ", "  ##  "
};
const char *const CACTUS_B[11] = {
    "   ##   ", "   ##  #", "#  ##  #", "#  ##  #", "#  ## ##", "## #### ",
    " #####  ", "   ##   ", "   ##   ", "   ##   ", "   ##   "
};
const char *const BIRD_A[5] = {
    "   ##    ", "   ###   ", "#########", " ####### ", "         "
};
const char *const BIRD_B[5] = {
    "         ", "         ", "#########", " ####### ", "   ###   "
};

enum ObsType { SMALL, BIG, DOUBLE, BIRD };
struct ObsInfo { int w, h, y; };
const ObsInfo INFO[4] = {
    {6, 9, GROUND - 9},    // small cactus
    {8, 11, GROUND - 11},  // big cactus
    {13, 9, GROUND - 9},   // two small cacti
    {9, 5, 16}             // bird: must duck
};

struct Obs { int x; int type; bool on; };
Obs obs[4];

float height, vel;
int pxPerSec, dist, gapLeft;
uint32_t score;
bool ducking;
int frame;

void newGame()
{
    for (int i = 0; i < 4; i++) obs[i].on = false;
    height = 0;
    vel = 0;
    pxPerSec = 45;
    dist = 0;
    gapLeft = 60;
    score = 0;
    ducking = false;
    frame = 0;
}

void spawnObstacle()
{
    for (int i = 0; i < 4; i++) {
        Obs &o = obs[i];
        if (o.on) continue;
        int r = rand() % 10;
        int t;
        if (score >= 150 && r < 2) t = BIRD;
        else if (r < 6)            t = SMALL;
        else if (r < 8)            t = BIG;
        else                       t = DOUBLE;
        o.x = 128;
        o.type = t;
        o.on = true;
        gapLeft = 50 + rand() % 60 + pxPerSec / 3;
        return;
    }
}

bool overlap(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh)
{
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

bool hitTest()
{
    int dx, dy, dw, dh;
    int top = GROUND - (int)height;
    if (ducking) { dx = DINO_X + 1; dy = top - 5; dw = 9; dh = 5; }
    else         { dx = DINO_X + 1; dy = top - 9; dw = 5; dh = 8; }

    for (int i = 0; i < 4; i++) {
        Obs &o = obs[i];
        if (!o.on) continue;
        const ObsInfo &in = INFO[o.type];
        if (overlap(dx, dy, dw, dh, o.x + 1, in.y + 1, in.w - 2, in.h - 1)) return true;
    }
    return false;
}

void draw(bool started)
{
    char buf[24];
    clearFb();

    hLine(0, 127, GROUND);
    int off = dist;
    for (int i = 0; i < 6; i++) {          // scrolling pebbles
        int x = ((i * 23 + (i % 3) * 7 - off) % 128 + 128) % 128;
        setPx(x, GROUND + 2);
        if (i & 1) setPx(x + 1, GROUND + 3);
    }

    for (int i = 0; i < 4; i++) {
        Obs &o = obs[i];
        if (!o.on) continue;
        int x = o.x;
        switch (o.type) {
        case SMALL:  drawSprite(x, INFO[SMALL].y, CACTUS_S, 9); break;
        case BIG:    drawSprite(x, INFO[BIG].y, CACTUS_B, 11); break;
        case DOUBLE: drawSprite(x, INFO[DOUBLE].y, CACTUS_S, 9);
                     drawSprite(x + 7, INFO[DOUBLE].y, CACTUS_S, 9); break;
        case BIRD:   drawSprite(x, INFO[BIRD].y, (frame / 8) & 1 ? BIRD_B : BIRD_A, 5); break;
        }
    }

    int top = GROUND - (int)height;
    bool legA = (frame / 4) & 1 || height > 0;
    if (ducking) drawSprite(DINO_X, top - 6, legA ? DINO_DUCK_A : DINO_DUCK_B, 6);
    else         drawSprite(DINO_X, top - 10, legA ? DINO_A : DINO_B, 10);

    sprintf(buf, "HI %05lu %05lu", (unsigned long)save.dino, (unsigned long)score);
    drawText(128 - textWidth(buf), 0, buf);
    if (!started) drawCentered(10, "UP TO JUMP");
    lcdFlush();
}

// returns true on crash, false when the player chose the menu
bool run()
{
    bool started = false;
    uint32_t lastFrame = ms, lastStep = ms;

    while (true) {
        keysPoll();
        PauseResult p = checkPause();
        if (p == PAUSE_MENU) return false;
        if (p == PAUSE_RESUMED) { lastFrame = lastStep = ms; }

        bool jumpKey = keyHeld(K_UP | K_CENTER);
        bool onGround = height <= 0;

        if (keyPressed(K_UP | K_CENTER) && onGround) {
            vel = 3.0f;
            height = 0.01f;
            started = true;
            beep(900, 25);
        }
        if (!started) {
            if (ms - lastFrame >= FRAME_MS) { lastFrame = ms; frame++; draw(false); }
            lastStep = ms;
            wait_us(2000);
            continue;
        }
        ducking = keyHeld(K_DOWN) && height <= 0;
        bool redraw = false;

        // dino physics: fixed 25 ms steps
        if (ms - lastFrame >= FRAME_MS) {
            lastFrame += FRAME_MS;
            frame++;
            if (height > 0) {   // short hop if released early, fast fall with Down
                if (!jumpKey && vel > 1.0f) vel = 1.0f;
                height += vel;
                vel -= keyHeld(K_DOWN) ? 0.8f : 0.3f;
                if (height <= 0) { height = 0; vel = 0; }
            }
            redraw = true;
        }

        // world: always moves exactly 1 px, the step time sets the speed
        uint32_t stepMs = 1000 / pxPerSec;
        if (ms - lastStep >= stepMs) {
            lastStep = ms;
            dist++;
            for (int i = 0; i < 4; i++) {
                Obs &o = obs[i];
                if (!o.on) continue;
                o.x--;
                if (o.x < -14) o.on = false;
            }
            if (--gapLeft <= 0) spawnObstacle();

            uint32_t newScore = (uint32_t)(dist / 5);
            if (newScore / 100 != score / 100) { beep(1600, 40); ledFlash(LED_YELLOW, 80); }
            score = newScore;
            pxPerSec = 45 + (int)(score / 5);
            if (pxPerSec > 115) pxPerSec = 115;
            redraw = true;
        }

        if (redraw) {
            if (hitTest()) { draw(true); return true; }
            draw(true);
        }
        wait_us(500);
    }
}

} // namespace

void playDino()
{
    static const uint16_t OVER[] = {392, 0, 262};
    char l2[24];
    bool rec = false;
    do {
        newGame();
        if (!run()) return;
        rec = submitScore(save.dino, score);
        ledFlash(rec ? LED_CYAN : LED_RED, 1200);
        jingle(OVER, 3, 120);
        sprintf(l2, "SCORE %lu HI %lu", (unsigned long)score, (unsigned long)save.dino);
    } while (endScreen(rec ? "NEW RECORD!" : "GAME OVER", l2));
}
