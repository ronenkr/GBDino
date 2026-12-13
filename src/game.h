#ifndef GAME_H
#define GAME_H

#include <gb/gb.h>
#include <stdint.h>
#include "art_meta.h"
#include "fox.h"
#include "obst.h"
#include "bat.h"
#include "bg_play.h"
#include "font.h"
#include "logo.h"

/* ---- screen geometry ------------------------------------------------- */
#define FOX_X          16                 /* screen x of the fox frame's left edge   */
#define FOX_GROUND_Y   (FEET_Y - 31)      /* fox frame top when standing (32px tall)  */
#define OB_GROUND_Y    (FEET_Y - 31)      /* obstacle frame top (frames are 16x32)   */

/* map rows of the parallax bands (BG is 32x18 tiles) */
#define SKY_ROW        2
#define SKY_ROWS       8

/* ---- VRAM layout ----------------------------------------------------- */
#define FOX_TILE_BASE  0
#define OBST_TILE_BASE (FOX_TILE_BASE + fox_TILE_COUNT)
#define BAT_TILE_BASE  (OBST_TILE_BASE + obst_TILE_COUNT)
#define FONT_TILE_BASE 128

/* ---- OAM layout ------------------------------------------------------ */
#define OAM_FOX        0                  /* 8 entries (32x32 = 4x2 sprites of 8x16) */
#define OAM_FOX_COUNT  8
#define OAM_OBST       8                  /* 4 entries per slot */
#define OBST_SLOTS     3                  /* fox 4 + 3 obstacles x 2 = 10 sprites/line max */

/* ---- speeds are in 1/16 pixel per frame ------------------------------ */
#define SPEED_START    24                 /* 1.5  px/frame */
#define SPEED_MAX      60                 /* 3.75 px/frame */

/* ---- shared state (main.c) ------------------------------------------- */
extern uint8_t joy, joy_prev;
#define PRESSED(b) ((joy & (b)) && !(joy_prev & (b)))

extern uint16_t speed;   /* 1/16 px per frame */
extern uint16_t world;   /* distance in 1/16 px, wraps (4096 px, multiple of 256) */
extern uint16_t score_num;

#endif
