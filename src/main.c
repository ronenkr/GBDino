/*
 * DUSK FOX - an endless forest runner for the Game Boy (GBDK-2020).
 *
 * A/UP jump (hold for higher), DOWN/B duck (or fast-fall in the air),
 * START pause. Speed rises over time; dusk turns to night every 700 points.
 */
#include <gb/gb.h>
#include <rand.h>
#include <stdint.h>
#include "game.h"
#include "player.h"
#include "obstacles.h"
#include "hud.h"
#include "sound.h"
#include "save.h"
#include "scroll.h"

enum { ST_TITLE, ST_PLAY, ST_PAUSE, ST_OVER };

uint8_t joy, joy_prev;
uint16_t speed;
uint16_t world;
uint16_t score_num;

uint8_t state;            /* global so it shows up in the .sym for debugging */
static uint8_t frame_count;
static uint8_t state_t;        /* frames since entering current state */
static uint8_t dist_acc;       /* 1/16 px towards the next point */
static uint8_t ramp_t;         /* frames towards the next speed step */
static uint8_t blink_t;        /* score blink after each 100 */
static uint8_t score_dirty;
uint16_t night_cnt;

/* dusk -> night fade: BG darkens then inverts, sprites switch to a light body */
static const uint8_t bgp_fade[4] = {0xE4, 0xF9, 0xFE, 0x1B};
static const uint8_t obp_fade[4] = {0xE0, 0xE0, 0xD0, 0xD0};
uint8_t pal_level, pal_target, pal_t;

#define TEXT_SKY_X(col) ((uint8_t)((scx_sky >> 3) + (col)))

static void restore_span(uint8_t x, uint8_t y, uint8_t len) {
    while (len--) {
        set_bkg_tile_xy(x & 31, y, bg_play_map[(uint16_t)y * 32 + (x & 31)]);
        x++;
    }
}

static void set_scroll_from_world(uint8_t sky_moves) {
    scx_ground = (uint8_t)(world >> 4);
    scx_tree = (uint8_t)(world >> 5);
    scx_sky = sky_moves ? (uint8_t)(world >> 7) : 0;
}

/* ------------------------------------------------------------------ title */
static void title_enter(void) {
    CRITICAL {
        hud_restore_rows(SKY_ROW, SKY_ROWS);
        set_bkg_tiles(2, 4, logo_TILES_WIDTH, logo_TILES_HEIGHT, logo_map);
    }
    pal_level = pal_target = 0;
    BGP_REG = bgp_fade[0];
    OBP0_REG = obp_fade[0];
    speed = 16;
    player_reset();
    obstacles_reset();
    hud_draw_hi();
    hud_draw_score(0);
    sfx_title();
    state = ST_TITLE;
    state_t = 0;
}

static void play_enter(void);

static void title_update(void) {
    if ((frame_count & 31) == 0) {
        if (frame_count & 32) hud_text(4, 8, "PRESS START");
        else set_bkg_tiles(4, 8, 11, 1, bg_play_map + 8 * 32 + 4);
    }
    world += speed;
    set_scroll_from_world(0);
    player_animate_run();
    player_draw();
    if (PRESSED(J_START) || PRESSED(J_A)) {
        initrand(((uint16_t)DIV_REG << 8) | frame_count);
        play_enter();
    }
}

/* ------------------------------------------------------------------- play */
static void play_enter(void) {
    CRITICAL {
        hud_restore_rows(SKY_ROW, SKY_ROWS);
    }
    score_reset();
    score_num = 0;
    speed = SPEED_START;
    dist_acc = 0;
    ramp_t = 0;
    blink_t = 0;
    night_cnt = 0;
    pal_level = pal_target = 0;
    BGP_REG = bgp_fade[0];
    OBP0_REG = obp_fade[0];
    player_reset();
    obstacles_reset();
    hud_draw_hi();
    hud_draw_score(1);
    state = ST_PLAY;
    state_t = 0;
}

static void game_over(void) {
    player_set_hurt();
    player_draw();
    obstacles_draw();
    sfx_death();
    if (score_beats_hi()) {
        uint8_t i;
        for (i = 0; i < 5; i++) hi_score[i] = score[i];
        save_store_hi(hi_score);
    }
    state = ST_OVER;
    state_t = 0;
}

static void play_update(void) {
    int16_t x0, y0, x1, y1;

    /* VRAM first, while still in VBlank */
    if (blink_t) {
        blink_t--;
        hud_draw_score(!(blink_t & 8));
        score_dirty = 0;
    } else if (score_dirty) {
        hud_draw_score(1);
        score_dirty = 0;
    }

    if (PRESSED(J_START)) {
        hud_draw_score(1);
        hud_text(TEXT_SKY_X(7), 6, "PAUSED");
        state = ST_PAUSE;
        return;
    }

    world += speed;
    set_scroll_from_world(1);

    if (player_update()) sfx_jump();
    obstacles_update();

    player_hitbox(&x0, &y0, &x1, &y1);
    if (obstacles_hit(x0, y0, x1, y1)) {
        game_over();
        return;
    }

    /* one point per 8 px travelled */
    dist_acc += (uint8_t)speed;
    while (dist_acc >= 128) {
        dist_acc -= 128;
        if (score_num != 0xFFFF) score_num++;
        score_dirty = 1;
        if (score_inc()) {
            sfx_milestone();
            blink_t = 48;
        }
        if (++night_cnt >= 700) {
            night_cnt = 0;
            pal_target = pal_target ? 0 : 3;
        }
    }

    if (++ramp_t >= 128) {
        ramp_t = 0;
        if (speed < SPEED_MAX) speed++;
    }

    if (pal_level != pal_target && (++pal_t & 7) == 0) {
        pal_level += (pal_target > pal_level) ? 1 : -1;
        BGP_REG = bgp_fade[pal_level];
        OBP0_REG = obp_fade[pal_level];
    }

    player_draw();
    obstacles_draw();
}

/* ------------------------------------------------------------------ pause */
static void pause_update(void) {
    if (PRESSED(J_START)) {
        restore_span(TEXT_SKY_X(7), 6, 6);
        state = ST_PLAY;
    }
}

/* -------------------------------------------------------------- game over */
static void over_update(void) {
    if (state_t == 1) {
        hud_draw_score(1);
        hud_draw_hi();
        hud_text(TEXT_SKY_X(5), 5, "GAME OVER");
    } else if (state_t == 2) {
        hud_text(TEXT_SKY_X(6), 7, "PRESS A");
    }
    if (state_t > 30 && (PRESSED(J_A) || PRESSED(J_START))) play_enter();
}

/* ------------------------------------------------------------------- main */
void main(void) {
    DISPLAY_OFF;
    SPRITES_8x16;
    set_sprite_data(FOX_TILE_BASE, fox_TILE_COUNT, fox_tiles);
    set_sprite_data(OBST_TILE_BASE, obst_TILE_COUNT, obst_tiles);
    set_sprite_data(BAT_TILE_BASE, bat_TILE_COUNT, bat_tiles);
    set_bkg_data(0, bg_play_TILE_COUNT, bg_play_tiles);
    set_bkg_data(FONT_TILE_BASE, font_TILE_COUNT, font_tiles);
    set_bkg_data(logo_TILE_ORIGIN, logo_TILE_COUNT, logo_tiles);
    set_bkg_tiles(0, 0, 32, 18, bg_play_map);
    BGP_REG = bgp_fade[0];
    OBP0_REG = obp_fade[0];   /* sprite idx1 -> white, idx2 -> dark grey, idx3 -> black */
    OBP1_REG = obp_fade[0];
    hide_sprites_range(0, 40);

    sound_init();
    save_load_hi(hi_score);
    score_reset();

    SHOW_BKG;
    HIDE_WIN;
    SHOW_SPRITES;
    DISPLAY_ON;
    scroll_init();

    title_enter();

    while (1) {
        vsync();
        frame_count++;
        if (state_t != 255) state_t++;
        joy_prev = joy;
        joy = joypad();

        switch (state) {
            case ST_TITLE: title_update(); break;
            case ST_PLAY:  play_update();  break;
            case ST_PAUSE: pause_update(); break;
            default:       over_update();  break;
        }
        sound_update();
    }
}
