/* Logs, stumps, rocks, mushrooms and bats: a small pool of sprite objects. */
#define ART_META_OBST_BBOX
#include <rand.h>
#include "game.h"
#include "obstacles.h"

#define SPAWN_X      (160 << 4)       /* just past the right edge, in 1/16 px */
#define BAT_Y_LOW    (FEET_Y - 11)    /* skims the ground: must jump       */
#define BAT_Y_MID    (FEET_Y - 29)    /* head height: duck under           */
#define BAT_Y_HIGH   (FEET_Y - 51)    /* above the fox: keep running       */

typedef struct {
    uint8_t active;
    uint8_t type;
    uint8_t y;        /* screen y of frame top */
    uint8_t anim;
    int16_t x;        /* screen x of frame left, 1/16 px */
} obstacle_t;

static obstacle_t ob[OBST_SLOTS];
static int16_t spawn_dist;            /* 1/16 px left until next spawn */

void obstacles_reset(void) {
    uint8_t i;
    for (i = 0; i < OBST_SLOTS; i++) ob[i].active = 0;
    spawn_dist = 40 << 4;
    hide_sprites_range(OAM_OBST, OAM_OBST + OBST_SLOTS * 4);
}

static obstacle_t *free_slot(void) {
    uint8_t i;
    for (i = 0; i < OBST_SLOTS; i++)
        if (!ob[i].active) return &ob[i];
    return 0;
}

static void place(obstacle_t *o, uint8_t type, int16_t x) {
    o->active = 1;
    o->type = type;
    o->x = x;
    o->anim = 0;
    o->y = OB_GROUND_Y;
    if (type == OB_BAT) {
        uint8_t r = rand() % 3;
        o->y = (r == 0) ? BAT_Y_LOW : (r == 1) ? BAT_Y_MID : BAT_Y_HIGH;
    }
}

static void spawn(void) {
    obstacle_t *o = free_slot();
    uint8_t type;
    uint16_t gap;

    if (!o) { spawn_dist = 8 << 4; return; }   /* pool busy: retry shortly */

    if (score_num >= 300 && (rand() & 3) == 0) {
        type = OB_BAT;
    } else {
        type = rand() & 3;                         /* LOG, STUMP, ROCKS, MUSH */
    }
    place(o, type, SPAWN_X);

    /* small ground obstacles sometimes come in pairs once you get going */
    if (type != OB_BAT && type != OB_STUMP && score_num >= 200 && (rand() & 3) == 0) {
        obstacle_t *o2 = free_slot();
        if (o2) place(o2, (type == OB_LOG) ? OB_ROCKS : OB_LOG, SPAWN_X + (14 << 4));
    }

    /* minimum gap scales with speed so that every gap can be cleared */
    gap = speed * 3u + 24u + (rand() % (32u + (speed >> 1)));
    spawn_dist = (int16_t)(gap << 4);
}

void obstacles_update(void) {
    uint8_t i;
    for (i = 0; i < OBST_SLOTS; i++) {
        obstacle_t *o = &ob[i];
        if (!o->active) continue;
        o->x -= (o->type == OB_BAT) ? (int16_t)(speed + 4) : (int16_t)speed;
        if (o->x < -(24 << 4)) o->active = 0;
        if (o->type == OB_BAT) o->anim++;
    }
    spawn_dist -= (int16_t)speed;
    if (spawn_dist <= 0) spawn();
}

void obstacles_draw(void) {
    uint8_t i, n, oam = OAM_OBST;
    for (i = 0; i < OBST_SLOTS; i++, oam += 4) {
        obstacle_t *o = &ob[i];
        if (!o->active) { hide_sprites_range(oam, oam + 4); continue; }
        {
            /* negative x wraps to OAM x >= 168, which is off-screen: fine */
            uint8_t sx = (uint8_t)((o->x >> 4) + DEVICE_SPRITE_PX_OFFSET_X);
            uint8_t sy = o->y + DEVICE_SPRITE_PX_OFFSET_Y;
            if (o->type == OB_BAT)
                n = move_metasprite_ex(bat_metasprites[(o->anim >> 3) & 1], BAT_TILE_BASE, 0, oam, sx, sy);
            else
                n = move_metasprite_ex(obst_metasprites[o->type], OBST_TILE_BASE, 0, oam, sx, sy);
            hide_sprites_range(oam + n, oam + 4);
        }
    }
}

uint8_t obstacles_hit(int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
    uint8_t i;
    for (i = 0; i < OBST_SLOTS; i++) {
        obstacle_t *o = &ob[i];
        const uint8_t *b;
        int16_t ox0, oy0, ox1, oy1;
        if (!o->active) continue;
        b = obst_bbox[o->type];
        ox0 = (o->x >> 4) + b[0] + 2;
        ox1 = (o->x >> 4) + b[0] + b[2] - 2;
        oy0 = (int16_t)o->y + b[1] + 2;
        oy1 = (int16_t)o->y + b[1] + b[3] - 2;
        if (x0 < ox1 && x1 > ox0 && y0 < oy1 && y1 > oy0) return 1;
    }
    return 0;
}
