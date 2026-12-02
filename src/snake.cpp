// snake.cpp - classic Snake, 32 x 10 grid of 3x3 px cells
#include "board.h"
#include "lcd.h"
#include "input.h"
#include "sound.h"
#include "games.h"
#include "led.h"
#include "storage.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

namespace {

const int COLS = 32, ROWS = 10, CELL = 3, OX = 1, OY = 1;
const int N = COLS * ROWS;
const int PANEL_X = 99;

int8_t bodyX[N], bodyY[N];      // ring buffer, head at index 'head'
int head, len;
bool occ[COLS][ROWS];
int foodX, foodY;
int dir;                        // 0 right, 1 down, 2 left, 3 up
int queue[2], qLen;             // buffered turns
uint32_t score;

const int DX[4] = {1, 0, -1, 0};
const int DY[4] = {0, 1, 0, -1};

int tailIndex() { return (head - len + 1 + N) % N; }

bool placeFood()
{
    if (len >= N) return false;
    int free = N - len;
    int pick = rand() % free;
    for (int x = 0; x < COLS; x++)
        for (int y = 0; y < ROWS; y++)
            if (!occ[x][y] && pick-- == 0) { foodX = x; foodY = y; return true; }
    return false;
}

void newGame()
{
    memset(occ, 0, sizeof(occ));
    len = 3;
    head = 2;
    for (int i = 0; i < 3; i++) {
        bodyX[i] = (int8_t)(4 + i);
        bodyY[i] = 4;
        occ[4 + i][4] = true;
    }
    dir = 0;
    qLen = 0;
    score = 0;
    placeFood();
}

void draw()
{
    char buf[12];
    clearFb();
    drawRect(0, 0, OX + COLS * CELL + 1, 32);

    for (int i = 0; i < len; i++) {
        int k = (head - i + N) % N;
        fillRect(OX + bodyX[k] * CELL, OY + bodyY[k] * CELL, CELL, CELL);
    }
    // food: hollow square
    int fx = OX + foodX * CELL, fy = OY + foodY * CELL;
    fillRect(fx, fy, 3, 3);
    clrPx(fx + 1, fy + 1);

    drawText(PANEL_X, 0, "SCORE");
    sprintf(buf, "%lu", (unsigned long)score);
    drawText(PANEL_X, 9, buf);
    drawText(PANEL_X, 17, "BEST");
    sprintf(buf, "%lu", (unsigned long)save.snake);
    drawText(PANEL_X, 25, buf);
    lcdFlush();
}

void readTurns()
{
    int want = -1;
    if (keyPressed(K_RIGHT)) want = 0;
    else if (keyPressed(K_DOWN)) want = 1;
    else if (keyPressed(K_LEFT)) want = 2;
    else if (keyPressed(K_UP)) want = 3;
    if (want < 0 || qLen >= 2) return;

    int last = qLen ? queue[qLen - 1] : dir;
    if (want == last || want == (last + 2) % 4) return;
    queue[qLen++] = want;
}

// returns 0 = still alive, 1 = dead, 2 = board full (win)
int step()
{
    if (qLen) {
        dir = queue[0];
        queue[0] = queue[1];
        qLen--;
    }
    int nx = bodyX[head] + DX[dir];
    int ny = bodyY[head] + DY[dir];
    if (nx < 0 || nx >= COLS || ny < 0 || ny >= ROWS) return 1;

    bool eat = (nx == foodX && ny == foodY);
    if (!eat) {
        int t = tailIndex();
        occ[bodyX[t]][bodyY[t]] = false;
    }
    if (occ[nx][ny]) return 1;

    head = (head + 1) % N;
    bodyX[head] = (int8_t)nx;
    bodyY[head] = (int8_t)ny;
    occ[nx][ny] = true;

    if (eat) {
        len++;
        score += 10;
        beep(1200, 25);
        ledFlash(LED_GREEN, 60);
        if (!placeFood()) return 2;
    }
    return 0;
}

// returns 1 dead, 2 win, 0 menu
int run()
{
    uint32_t lastStep = ms;
    bool dirty = true;

    while (true) {
        keysPoll();
        PauseResult p = checkPause();
        if (p == PAUSE_MENU) return 0;
        if (p == PAUSE_RESUMED) { lastStep = ms; dirty = true; }

        readTurns();

        int interval = 150 - 2 * (len - 3);
        if (interval < 60) interval = 60;
        if (ms - lastStep >= (uint32_t)interval) {
            lastStep = ms;
            int r = step();
            if (r) { draw(); return r; }
            dirty = true;
        }
        if (dirty) { draw(); dirty = false; }
        wait_us(2000);
    }
}

} // namespace

void playSnake()
{
    static const uint16_t OVER[] = {523, 392, 330, 262};
    static const uint16_t WIN[]  = {523, 659, 784, 1047};
    char l2[24];
    bool rec = false;
    int r;
    do {
        newGame();
        r = run();
        if (r == 0) return;
        rec = submitScore(save.snake, score);
        ledFlash(r == 2 ? LED_WHITE : (rec ? LED_CYAN : LED_RED), 1200);
        jingle(r == 2 ? WIN : OVER, 4, 120);
        sprintf(l2, "SCORE %lu HI %lu", (unsigned long)score, (unsigned long)save.snake);
    } while (endScreen(r == 2 ? "YOU WIN!" : (rec ? "NEW RECORD!" : "GAME OVER"), l2));
}
