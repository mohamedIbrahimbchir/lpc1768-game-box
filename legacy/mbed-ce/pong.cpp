// pong.cpp - 1 player (joystick vs CPU) or 2 players (the two knobs)
#include "mbed.h"
#include "lcd.h"
#include "input.h"
#include "sound.h"
#include "games.h"
#include <cstdio>
#include <cstdlib>

namespace {

AnalogIn pot1(p19);   // left knob  -> left paddle
AnalogIn pot2(p20);   // right knob -> right paddle

const int PH = 8;               // paddle height
const int LEFT_X = 1, RIGHT_X = 125;
const int WIN_SCORE = 5;
const int FRAME_MS = 20;
const float MAX_VX = 2.6f;

float ballX, ballY, vx, vy;
float p1, p2;                   // paddle top y
int s1, s2;
uint32_t serveAt;

float frand(float a, float b) { return a + (b - a) * (rand() % 1000) / 1000.0f; }

void serve(int toward)          // -1 = toward left player, +1 = toward right
{
    ballX = 63;
    ballY = frand(8, 22);
    vx = 1.2f * toward;
    vy = frand(-0.8f, 0.8f);
    serveAt = ms + 700;
}

float clampPaddle(float y)
{
    if (y < 0) return 0;
    if (y > 32 - PH) return 32 - PH;
    return y;
}

void bounceOff(float paddleY)
{
    float rel = (ballY + 1 - (paddleY + PH / 2.0f)) / (PH / 2.0f);   // -1 .. 1
    vx = -vx * 1.06f;
    if (vx > MAX_VX) vx = MAX_VX;
    if (vx < -MAX_VX) vx = -MAX_VX;
    vy = rel * 1.3f;
    beep(1000, 12);
}

void draw()
{
    char buf[4];
    clearFb();
    for (int y = 0; y < 32; y += 4) { setPx(63, y); setPx(63, y + 1); }
    snprintf(buf, sizeof(buf), "%d", s1);
    drawText(55, 0, buf);
    snprintf(buf, sizeof(buf), "%d", s2);
    drawText(68, 0, buf);
    fillRect(LEFT_X, (int)p1, 2, PH);
    fillRect(RIGHT_X, (int)p2, 2, PH);
    if ((int32_t)(ms - serveAt) >= 0 || (ms / 150) & 1)
        fillRect((int)ballX, (int)ballY, 2, 2);
    lcdFlush();
}

// returns 1 = left won, 2 = right won, 0 = menu
int run(bool two)
{
    s1 = s2 = 0;
    p1 = p2 = 12;
    serve(rand() & 1 ? 1 : -1);
    uint32_t lastFrame = ms;

    while (true) {
        keysPoll();
        PauseResult p = checkPause();
        if (p == PAUSE_MENU) return 0;
        if (p == PAUSE_RESUMED) serveAt = ms + 500;

        if (ms - lastFrame < FRAME_MS) { wait_us(1000); continue; }
        lastFrame = ms;

        // paddles
        if (two) {
            p1 = clampPaddle(pot1.read() * (32 - PH));
            p2 = clampPaddle(pot2.read() * (32 - PH));
        } else {
            if (keyHeld(K_UP))   p1 -= 1.6f;
            if (keyHeld(K_DOWN)) p1 += 1.6f;
            p1 = clampPaddle(p1);

            float target = (vx > 0 && ballX > 45) ? ballY + 1 - PH / 2.0f : 12;
            float d = target - p2;
            const float CPU_SPEED = 1.05f;
            if (d > CPU_SPEED) d = CPU_SPEED;
            if (d < -CPU_SPEED) d = -CPU_SPEED;
            p2 = clampPaddle(p2 + d);
        }

        // ball
        if ((int32_t)(ms - serveAt) >= 0) {
            ballX += vx;
            ballY += vy;
            if (ballY < 0)  { ballY = -ballY;      vy = -vy; beep(700, 8); }
            if (ballY > 30) { ballY = 60 - ballY;  vy = -vy; beep(700, 8); }

            if (vx < 0 && ballX <= LEFT_X + 2 && ballX >= LEFT_X - 1 &&
                ballY + 2 > p1 && ballY < p1 + PH) {
                ballX = LEFT_X + 2;
                bounceOff(p1);
            }
            if (vx > 0 && ballX + 2 >= RIGHT_X && ballX + 2 <= RIGHT_X + 3 &&
                ballY + 2 > p2 && ballY < p2 + PH) {
                ballX = RIGHT_X - 2;
                bounceOff(p2);
            }

            if (ballX < -3)  { s2++; beep(250, 150); serve(-1); }
            if (ballX > 128) { s1++; beep(250, 150); serve(1); }
        }

        draw();
        if (s1 >= WIN_SCORE) return 1;
        if (s2 >= WIN_SCORE) return 2;
    }
}

} // namespace

void playPong(bool twoPlayers)
{
    static const uint16_t WIN[]  = {523, 659, 784, 1047};
    static const uint16_t LOSE[] = {392, 330, 262};
    char l2[16];
    const char *l1;
    do {
        int r = run(twoPlayers);
        if (r == 0) return;
        if (twoPlayers) {
            l1 = (r == 1) ? "LEFT WINS!" : "RIGHT WINS!";
            jingle(WIN, 4, 110);
        } else if (r == 1) {
            l1 = "YOU WIN!";
            jingle(WIN, 4, 110);
        } else {
            l1 = "CPU WINS";
            jingle(LOSE, 3, 140);
        }
        snprintf(l2, sizeof(l2), "%d - %d", s1, s2);
    } while (endScreen(l1, l2));
}
