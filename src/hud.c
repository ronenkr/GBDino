/* Text, score and hi-score drawn with the font tiles (BG tiles 128+). */
#include "game.h"
#include "hud.h"

uint8_t score[5], hi_score[5];

/* FONT_CHARS = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ!-.:" */
static uint8_t char_tile(char c) {
    if (c >= '0' && c <= '9') return FONT_TILE_BASE + 1 + (c - '0');
    if (c >= 'A' && c <= 'Z') return FONT_TILE_BASE + 11 + (c - 'A');
    if (c == '!') return FONT_TILE_BASE + 37;
    if (c == '-') return FONT_TILE_BASE + 38;
    if (c == '.') return FONT_TILE_BASE + 39;
    if (c == ':') return FONT_TILE_BASE + 40;
    return FONT_TILE_BASE;
}

void hud_text(uint8_t x, uint8_t y, const char *s) {
    uint8_t t;
    while (*s) {
        t = char_tile(*s++);
        set_bkg_tile_xy(x & 31, y, t);
        x++;
    }
}

void hud_restore_rows(uint8_t y, uint8_t h) {
    set_bkg_tiles(0, y, 32, h, bg_play_map + (uint16_t)y * 32);
}

void score_reset(void) {
    uint8_t i;
    for (i = 0; i < 5; i++) score[i] = 0;
}

uint8_t score_inc(void) {
    int8_t i = 4;
    while (i >= 0) {
        if (++score[i] < 10) break;
        score[i] = 0;
        i--;
    }
    if (i < 0) { score[0] = score[1] = score[2] = score[3] = score[4] = 9; }  /* cap 99999 */
    return (score[3] == 0 && score[4] == 0);
}

uint8_t score_beats_hi(void) {
    uint8_t i;
    for (i = 0; i < 5; i++) {
        if (score[i] != hi_score[i]) return score[i] > hi_score[i];
    }
    return 0;
}

static void draw_digits(uint8_t x, const uint8_t *d) {
    uint8_t buf[5], i;
    for (i = 0; i < 5; i++) buf[i] = FONT_TILE_BASE + 1 + d[i];
    set_bkg_tiles(x, 0, 5, 1, buf);
}

void hud_draw_hi(void) {
    hud_text(5, 0, "HI");
    draw_digits(8, hi_score);
}

void hud_draw_score(uint8_t visible) {
    static const uint8_t blank[5] = {FONT_TILE_BASE, FONT_TILE_BASE, FONT_TILE_BASE, FONT_TILE_BASE, FONT_TILE_BASE};
    if (visible) draw_digits(15, score);
    else set_bkg_tiles(15, 0, 5, 1, blank);
}
