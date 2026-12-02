// storage.h - high scores and settings kept in the LPC1768 flash (last sector)
#pragma once
#include <stdint.h>

struct SaveData {
    uint32_t tetris;      // best scores
    uint32_t snake;
    uint32_t dino;
    uint32_t pongWins;    // 1 player games against the CPU
    uint32_t pongLosses;
};

extern SaveData save;

void storageLoad();       // read the newest record (or defaults) - call once at start
bool storageStore();      // write save + sound/light settings, true if OK
void storageReset();      // clear all scores and store

// Helper for the games: updates 'best' and stores it; returns true on a new record
bool submitScore(uint32_t &best, uint32_t score);
