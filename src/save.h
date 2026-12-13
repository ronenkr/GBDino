#ifndef SAVE_H
#define SAVE_H
#include <stdint.h>

void save_load_hi(uint8_t *hi);          /* 5 BCD digits; zeros if no valid save */
void save_store_hi(const uint8_t *hi);

#endif
