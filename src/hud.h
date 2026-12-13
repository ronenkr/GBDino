#ifndef HUD_H
#define HUD_H
#include <stdint.h>

extern uint8_t score[5], hi_score[5];   /* BCD digits, most significant first */

void    hud_text(uint8_t x, uint8_t y, const char *s);   /* map coords, x wraps at 32 */
void    hud_restore_rows(uint8_t y, uint8_t h);           /* put the scene back */
void    score_reset(void);
uint8_t score_inc(void);                                  /* returns 1 on each 100 */
uint8_t score_beats_hi(void);
void    hud_draw_hi(void);
void    hud_draw_score(uint8_t visible);

#endif
