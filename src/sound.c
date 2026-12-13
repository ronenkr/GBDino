/* Sound effects on the raw APU registers. Channel 2 plays short note sequences. */
#include <gb/gb.h>
#include <stdint.h>
#include "sound.h"

/* GB frequency register values: 2048 - 131072 / Hz */
#define N_C5 1798
#define N_E5 1849
#define N_G5 1881
#define N_A5 1899
#define N_C6 1923
#define N_E6 1949
#define SEQ_END 0

static const uint16_t seq_title[]     = {N_C5, N_E5, N_G5, N_C6, SEQ_END};
static const uint16_t seq_milestone[] = {N_A5, N_E6, SEQ_END};

static const uint16_t *seq;
static uint8_t seq_timer, seq_len;

void sound_init(void) {
    NR52_REG = 0x80;   /* APU on */
    NR50_REG = 0x77;   /* full volume both sides */
    NR51_REG = 0xFF;   /* every channel to both speakers */
    seq = 0;
}

static void ch2_note(uint16_t f) {
    NR21_REG = 0x80;               /* 50% duty */
    NR22_REG = 0xA3;               /* vol 10, fade out */
    NR23_REG = (uint8_t)f;
    NR24_REG = 0x80 | (uint8_t)(f >> 8);
}

static void play_seq(const uint16_t *s, uint8_t len) {
    seq = s;
    seq_len = len;
    seq_timer = 0;
}

void sound_update(void) {
    if (!seq) return;
    if (seq_timer == 0) {
        if (*seq == SEQ_END) { seq = 0; NR22_REG = 0x00; NR24_REG = 0x80; return; }
        ch2_note(*seq++);
        seq_timer = seq_len;
    }
    seq_timer--;
}

void sfx_jump(void) {
    NR10_REG = 0x15;   /* sweep up */
    NR11_REG = 0x80;
    NR12_REG = 0x82;   /* vol 8, quick fade */
    NR13_REG = 0x73;   /* ~330 Hz start */
    NR14_REG = 0x86;
}

void sfx_milestone(void) {
    play_seq(seq_milestone, 5);
}

void sfx_death(void) {
    NR10_REG = 0x1E;   /* sweep down */
    NR11_REG = 0x80;
    NR12_REG = 0xF3;
    NR13_REG = 0xA4;
    NR14_REG = 0x86;
    NR41_REG = 0x00;   /* noise thump */
    NR42_REG = 0xF2;
    NR43_REG = 0x55;
    NR44_REG = 0x80;
}

void sfx_title(void) {
    play_seq(seq_title, 7);
}
