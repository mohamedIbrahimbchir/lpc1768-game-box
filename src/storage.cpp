// storage.cpp - non-volatile high scores using the LPC1768 IAP flash routines
//
// Sector 29 (0x00078000 - 0x0007FFFF, 32 KB) holds up to 128 records of 256 bytes.
// Each save writes the next empty record; the sector is erased only when it is full,
// so the flash is erased once every 128 saves instead of every save.
#include "board.h"
#include "storage.h"
#include "sound.h"
#include "led.h"
#include <string.h>

SaveData save;

namespace {

const uint32_t SECTOR      = 29;
const uint32_t BASE        = 0x00078000;
const uint32_t RECORD_SIZE = 256;
const uint32_t RECORDS     = 32768 / RECORD_SIZE;
const uint32_t MAGIC       = 0x584F4247;   // "GBOX"

const uint32_t FLAG_SOUND  = 1;
const uint32_t FLAG_LIGHTS = 2;

struct Record {                 // exactly 256 bytes
    uint32_t magic;
    uint32_t seq;
    SaveData data;
    uint32_t flags;
    uint32_t check;
    uint32_t pad[64 - 9];
};

uint32_t nextSlot = 0;          // first empty record
uint32_t lastSeq  = 0;
uint32_t buf[64];               // word-aligned RAM copy of one record

typedef void (*IapFn)(uint32_t *cmd, uint32_t *result);
const IapFn iap = (IapFn)0x1FFF1FF1;

uint32_t checksum(const Record *r)
{
    const uint32_t *w = (const uint32_t *)r;
    uint32_t s = 0x1234ABCD;
    for (int i = 0; i < 8; i++) s = (s ^ w[i]) * 16777619u;   // magic .. flags
    return s;
}

const Record *slot(uint32_t i) { return (const Record *)(BASE + i * RECORD_SIZE); }

bool slotEmpty(uint32_t i)
{
    const uint32_t *w = (const uint32_t *)slot(i);
    for (int k = 0; k < 64; k++)
        if (w[k] != 0xFFFFFFFFu) return false;
    return true;
}

// Runs one IAP command with interrupts off (the flash is busy during the call)
uint32_t iapCall(uint32_t c0, uint32_t c1, uint32_t c2, uint32_t c3, uint32_t c4)
{
    uint32_t cmd[5] = {c0, c1, c2, c3, c4};
    uint32_t res[5] = {0, 0, 0, 0, 0};
    __disable_irq();
    iap(cmd, res);
    __enable_irq();
    return res[0];              // 0 = CMD_SUCCESS
}

bool prepare() { return iapCall(50, SECTOR, SECTOR, 0, 0) == 0; }

bool eraseSector()
{
    if (!prepare()) return false;
    return iapCall(52, SECTOR, SECTOR, SystemCoreClock / 1000, 0) == 0;
}

bool writeRecord(uint32_t i)
{
    if (!prepare()) return false;
    return iapCall(51, BASE + i * RECORD_SIZE, (uint32_t)buf, RECORD_SIZE,
                   SystemCoreClock / 1000) == 0;
}

void defaults()
{
    memset(&save, 0, sizeof(save));
    soundOn  = true;
    lightsOn = true;
}

} // namespace

void storageLoad()
{
    defaults();
    nextSlot = RECORDS;
    lastSeq  = 0;
    bool found = false;

    for (uint32_t i = 0; i < RECORDS; i++) {
        const Record *r = slot(i);
        if (r->magic == MAGIC && r->check == checksum(r)) {
            if (!found || r->seq > lastSeq) {
                found   = true;
                lastSeq = r->seq;
                save    = r->data;
                soundOn  = (r->flags & FLAG_SOUND) != 0;
                lightsOn = (r->flags & FLAG_LIGHTS) != 0;
            }
        } else if (nextSlot == RECORDS && slotEmpty(i)) {
            nextSlot = i;
        }
    }
}

bool storageStore()
{
    if (nextSlot >= RECORDS) {          // sector full (or damaged): start over
        if (!eraseSector()) return false;
        nextSlot = 0;
    }

    Record *r = (Record *)buf;
    memset(buf, 0xFF, sizeof(buf));
    r->magic = MAGIC;
    r->seq   = lastSeq + 1;
    r->data  = save;
    r->flags = (soundOn ? FLAG_SOUND : 0) | (lightsOn ? FLAG_LIGHTS : 0);
    r->check = checksum(r);

    if (!writeRecord(nextSlot)) {
        nextSlot = RECORDS;             // force an erase on the next attempt
        return false;
    }
    lastSeq = r->seq;
    nextSlot++;
    return true;
}

void storageReset()
{
    memset(&save, 0, sizeof(save));
    storageStore();
}

bool submitScore(uint32_t &best, uint32_t score)
{
    if (score <= best) return false;
    best = score;
    storageStore();
    return true;
}
