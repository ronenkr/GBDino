#ifndef PLAYER_H
#define PLAYER_H
#include <stdint.h>

void    player_reset(void);
uint8_t player_update(void);          /* returns 1 on the frame a jump starts */
void    player_animate_run(void);     /* title screen: run in place */
void    player_set_hurt(void);
void    player_draw(void);
void    player_hitbox(int16_t *x0, int16_t *y0, int16_t *x1, int16_t *y1);

#endif
