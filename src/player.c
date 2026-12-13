/* The fox: jump physics (8.8 fixed point), ducking, animation, hitbox. */
#define ART_META_FOX_BBOX
#include "game.h"
#include "player.h"

#define GRAVITY    48      /* 0.1875 px/frame^2 */
#define FAST_FALL  96      /* extra gravity while holding DOWN in the air */
#define JUMP_V     (-1088) /* -4.25 px/frame: ~48px peak */
#define JUMP_CUT   (-384)  /* releasing A early caps upward speed at -1.5 */
#define GROUND_FP  ((int16_t)FOX_GROUND_Y << 8)

int16_t fy, vy;   /* global: visible in the .sym for debugging */
static uint8_t on_ground, ducking, frame, anim_t, jump_buf;

void player_reset(void) {
    fy = GROUND_FP;
    vy = 0;
    on_ground = 1;
    ducking = 0;
    frame = FOX_RUN_A;
    anim_t = 0;
    jump_buf = 0;
}

static void animate(void) {
    uint8_t period = (speed > 44) ? 4 : (speed > 32) ? 5 : 6;
    if (++anim_t >= period) {
        anim_t = 0;
        if (ducking)
            frame = (frame == FOX_DUCK_A) ? FOX_DUCK_B : FOX_DUCK_A;
        else
            frame = (frame == FOX_RUN_A) ? FOX_RUN_B : FOX_RUN_A;
    }
}

void player_animate_run(void) {
    ducking = 0;
    animate();
}

uint8_t player_update(void) {
    uint8_t jumped = 0;
    uint8_t want_jump = PRESSED(J_A) || PRESSED(J_UP);

    if (want_jump) jump_buf = 6;            /* small input buffer before landing */
    else if (jump_buf) jump_buf--;

    if (on_ground) {
        ducking = (joy & (J_DOWN | J_B)) ? 1 : 0;
        if (jump_buf && !ducking) {
            vy = JUMP_V;
            on_ground = 0;
            jump_buf = 0;
            jumped = 1;
        }
    } else {
        ducking = 0;
    }

    if (!on_ground) {
        if (!(joy & (J_A | J_UP)) && vy < JUMP_CUT) vy = JUMP_CUT;
        vy += GRAVITY;
        if (joy & (J_DOWN | J_B)) vy += FAST_FALL;
        fy += vy;
        if (fy >= GROUND_FP) {
            fy = GROUND_FP;
            vy = 0;
            on_ground = 1;
        }
    }

    if (!on_ground) {
        frame = FOX_JUMP;
    } else if (ducking) {
        if (frame != FOX_DUCK_A && frame != FOX_DUCK_B) { frame = FOX_DUCK_A; anim_t = 0; }
        animate();
    } else {
        if (frame != FOX_RUN_A && frame != FOX_RUN_B) { frame = FOX_RUN_A; anim_t = 0; }
        animate();
    }
    return jumped;
}

void player_set_hurt(void) {
    frame = FOX_HURT;
}

void player_draw(void) {
    uint8_t n = move_metasprite_ex(fox_metasprites[frame], FOX_TILE_BASE, 0, OAM_FOX,
                                   FOX_X + DEVICE_SPRITE_PX_OFFSET_X,
                                   (uint8_t)(fy >> 8) + DEVICE_SPRITE_PX_OFFSET_Y);
    hide_sprites_range(OAM_FOX + n, OAM_FOX + OAM_FOX_COUNT);
}

/* Forgiving hitbox: the opaque bounding box shrunk by 5px sideways / 5px on top. */
void player_hitbox(int16_t *x0, int16_t *y0, int16_t *x1, int16_t *y1) {
    const uint8_t *b = fox_bbox[frame];
    int16_t top = (fy >> 8);
    *x0 = FOX_X + b[0] + 5;
    *x1 = FOX_X + b[0] + b[2] - 5;
    *y0 = top + b[1] + 5;
    *y1 = top + b[1] + b[3] - 1;
}
