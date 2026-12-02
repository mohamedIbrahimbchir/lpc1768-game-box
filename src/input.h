// input.h - joystick, millisecond clock, pause and end screens
#pragma once
#include <stdint.h>

extern volatile uint32_t ms;     // milliseconds since start

const uint8_t K_UP     = 1;
const uint8_t K_DOWN   = 2;
const uint8_t K_LEFT   = 4;
const uint8_t K_RIGHT  = 8;
const uint8_t K_CENTER = 16;

void    inputInit();               // also sets up the whole board
uint8_t keysRaw();                 // direct read of the joystick
void    keysPoll();                // call once per loop
bool    keyHeld(uint8_t mask);     // any key in mask is down
bool    keyPressed(uint8_t mask);  // a key in mask went down this poll
void    waitAllReleased();
void    delayMs(uint32_t t);

// Hold Center 1.5 s during a game to open the pause screen
enum PauseResult { PAUSE_NONE, PAUSE_RESUMED, PAUSE_MENU };
PauseResult checkPause();

// End screen: returns true = play again (Center), false = menu (Left)
bool endScreen(const char *line1, const char *line2);

// List menu: Up/Down to move, Center to pick, Left to go back (-1)
int menuSelect(const char *title, const char *const *items, int n, int sel);
