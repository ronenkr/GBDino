#ifndef SCROLL_H
#define SCROLL_H
#include <stdint.h>

/* per-band horizontal scroll, applied mid-frame by the LYC interrupt */
extern volatile uint8_t scx_sky, scx_tree, scx_ground;

void scroll_init(void);

#endif
