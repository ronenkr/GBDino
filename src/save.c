/* Battery-backed hi-score in cartridge SRAM (MBC1 + RAM + BATTERY). */
#include <gb/gb.h>
#include <stdint.h>
#include "save.h"

#define SRAM ((volatile uint8_t *)0xA000)
static const uint8_t magic[4] = {'D', 'F', 'O', 'X'};

void save_load_hi(uint8_t *hi) {
    uint8_t i, ok = 1;
    ENABLE_RAM;
    SWITCH_RAM(0);
    for (i = 0; i < 4; i++)
        if (SRAM[i] != magic[i]) ok = 0;
    for (i = 0; i < 5; i++) {
        uint8_t d = SRAM[4 + i];
        if (d > 9) ok = 0;
        hi[i] = d;
    }
    DISABLE_RAM;
    if (!ok)
        for (i = 0; i < 5; i++) hi[i] = 0;
}

void save_store_hi(const uint8_t *hi) {
    uint8_t i;
    ENABLE_RAM;
    SWITCH_RAM(0);
    for (i = 0; i < 4; i++) SRAM[i] = magic[i];
    for (i = 0; i < 5; i++) SRAM[4 + i] = hi[i];
    DISABLE_RAM;
}
