#ifndef OBSTACLES_H
#define OBSTACLES_H
#include <stdint.h>

void    obstacles_reset(void);
void    obstacles_update(void);   /* move, animate, spawn */
void    obstacles_draw(void);
uint8_t obstacles_hit(int16_t x0, int16_t y0, int16_t x1, int16_t y1);

#endif
