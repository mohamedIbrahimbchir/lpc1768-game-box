// tetris.cpp - sideways Tetris (board 10 x 20, 4x3 px cells, falls left -> right)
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

const int W  = 10;              // board width  (screen vertical)
const int H  = 20;              // board length (screen horizontal)
const int CW = 4;               // cell size along screen x
const int CH = 3;               // cell size along screen y
const int OY = 1;
const int FIELD_END = H * CW;   // x of the line at the bottom of the well
const int PANEL_X   = FIELD_END + 4;

bool board[W][H];

// I, O, T, S, Z, J, L - four (x, y) cells in a 4x4 box
const int8_t SHAPES[7][4][2] = {
    {{0,1},{1,1},{2,1},{3,1}},
    {{1,1},{2,1},{1,2},{2,2}},
    {{1,0},{0,1},{1,1},{2,1}},
    {{1,1},{2,1},{0,2},{1,2}},
    {{0,1},{1,1},{1,2},{2,2}},
    {{0,0},{0,1},{1,1},{2,1}},
    {{2,0},{0,1},{1,1},{2,1}}
};

int cur, nxt, rot, posX, posY;
uint32_t score, lines;

void getCell(int p, int r, int i, int &x, int &y)
{
    x = SHAPES[p][i][0];
    y = SHAPES[p][i][1];
    for (int k = 0; k < (r & 3); k++) {   // (x, y) -> (3 - y, x)
        int t = x;
        x = 3 - y;
        y = t;
    }
}

bool fits(int p, int r, int ox, int oy)
{
    for (int i = 0; i < 4; i++) {
        int x, y;
        getCell(p, r, i, x, y);
        int bx = ox + x, by = oy + y;
        if (bx < 0 || bx >= W || by < 0 || by >= H) return false;
        if (board[bx][by]) return false;
    }
    return true;
}

void drawCell(int bx, int by)
{
    fillRect(by * CW, OY + (W - 1 - bx) * CH, CW - 1, CH - 1);
}

void draw()
{
    char buf[16];
    clearFb();

    vLine(FIELD_END, 0, 31);
    hLine(0, FIELD_END, 0);
    hLine(0, FIELD_END, 31);

    for (int x = 0; x < W; x++)
        for (int y = 0; y < H; y++)
            if (board[x][y]) drawCell(x, y);

    for (int i = 0; i < 4; i++) {
        int x, y;
        getCell(cur, rot, i, x, y);
        drawCell(posX + x, posY + y);
    }

    drawText(PANEL_X, 0, "SCORE");
    sprintf(buf, "%lu", (unsigned long)score);
    drawText(PANEL_X, 8, buf);
    drawText(PANEL_X, 17, "LINES");
    sprintf(buf, "%lu", (unsigned long)lines);
    drawText(PANEL_X, 25, buf);

    for (int i = 0; i < 4; i++) {          // next piece
        int x, y;
        getCell(nxt, 0, i, x, y);
        fillRect(PANEL_X + 31 + y * 3, 17 + (3 - x) * 3, 2, 2);
    }
    lcdFlush();
}

void lockPiece()
{
    for (int i = 0; i < 4; i++) {
        int x, y;
        getCell(cur, rot, i, x, y);
        board[posX + x][posY + y] = true;
    }
}

int clearLines()
{
    static const uint32_t POINTS[5] = {0, 100, 300, 500, 800};
    int n = 0;
    for (int y = H - 1; y >= 0; y--) {
        bool full = true;
        for (int x = 0; x < W; x++)
            if (!board[x][y]) { full = false; break; }
        if (!full) continue;
        for (int yy = y; yy > 0; yy--)
            for (int x = 0; x < W; x++) board[x][yy] = board[x][yy - 1];
        for (int x = 0; x < W; x++) board[x][0] = false;
        n++;
        y++;
    }
    score += POINTS[n];
    lines += n;
    return n;
}

bool spawn()
{
    cur = nxt;
    nxt = rand() % 7;
    rot = 0;
    posX = (W - 4) / 2;
    posY = 0;
    return fits(cur, rot, posX, posY);
}

void newGame()
{
    memset(board, 0, sizeof(board));
    score = 0;
    lines = 0;
    nxt = rand() % 7;
    spawn();
}

// returns true on game over, false when the player chose the menu
bool run()
{
    uint32_t lastFall = ms, lastMove = 0, lastDrop = 0;
    bool dirty = true;

    while (true) {
        keysPoll();
        PauseResult p = checkPause();
        if (p == PAUSE_MENU) return false;
        if (p == PAUSE_RESUMED) { lastFall = ms; dirty = true; }

        uint32_t now = ms;
        bool up = keyHeld(K_UP), down = keyHeld(K_DOWN);

        if ((up || down) && now - lastMove >= 110) {
            int dx = up ? 1 : -1;
            if (fits(cur, rot, posX + dx, posY)) { posX += dx; dirty = true; }
            lastMove = now;
        }
        if (!up && !down) lastMove = now - 110;

        if (keyHeld(K_RIGHT) && now - lastDrop >= 40) {
            if (fits(cur, rot, posX, posY + 1)) {
                posY++;
                lastFall = now;
                dirty = true;
            }
            lastDrop = now;
        }

        if (keyPressed(K_LEFT | K_CENTER)) {
            int nr = (rot + 1) & 3;
            static const int KICKS[5] = {0, -1, 1, -2, 2};
            for (int k = 0; k < 5; k++) {
                if (fits(cur, nr, posX + KICKS[k], posY)) {
                    rot = nr;
                    posX += KICKS[k];
                    dirty = true;
                    beep(1500, 8);
                    break;
                }
            }
        }

        int interval = 600 - 20 * (int)lines;
        if (interval < 120) interval = 120;
        if (now - lastFall >= (uint32_t)interval) {
            lastFall = now;
            if (fits(cur, rot, posX, posY + 1)) {
                posY++;
            } else {
                lockPiece();
                int n = clearLines();
                if (n == 4) {
                    static const uint16_t T4[] = {880, 1109, 1319, 1760};
                    draw();
                    ledFlash(LED_WHITE, 400);
                    jingle(T4, 4, 60);
                } else if (n > 0) {
                    beep(900 + 200 * n, 120);
                    ledFlash(LED_GREEN, 150);
                } else {
                    beep(300, 15);
                }
                if (!spawn()) { draw(); return true; }
            }
            dirty = true;
        }

        if (dirty) { draw(); dirty = false; }
        wait_us(2000);
    }
}

} // namespace

void playTetris()
{
    static const uint16_t OVER[] = {659, 587, 523, 392, 0, 262};
    char l2[24];
    bool rec = false;
    do {
        newGame();
        if (!run()) return;
        rec = submitScore(save.tetris, score);
        ledFlash(rec ? LED_CYAN : LED_RED, 1200);
        jingle(OVER, 6, 110);
        sprintf(l2, "SCORE %lu HI %lu", (unsigned long)score, (unsigned long)save.tetris);
    } while (endScreen(rec ? "NEW RECORD!" : "GAME OVER", l2));
}
