/* Parallax: the screen is split into 4 bands, each with its own SCX.
 *   lines   0..15  HUD     (SCX 0)       set in VBlank
 *   lines  16..79  sky     (slowest)     set at LYC 15
 *   lines  80..103 trees   (half speed)  set at LYC 79
 *   lines 104..143 ground  (full speed)  set at LYC 103
 * The line on which each split happens is a uniform colour in the art
 * (blank HUD row / blank sky row / solid undergrowth), so a late write is invisible.
 */
#include <gb/gb.h>
#include <gb/hardware.h>
#include "scroll.h"

#define LY_SKY    15
#define LY_TREES  79
#define LY_GROUND 103

volatile uint8_t scx_sky, scx_tree, scx_ground;

static void lcd_isr(void) {
    if (LYC_REG == LY_SKY) {
        SCX_REG = scx_sky;
        LYC_REG = LY_TREES;
    } else if (LYC_REG == LY_TREES) {
        SCX_REG = scx_tree;
        LYC_REG = LY_GROUND;
    } else {
        SCX_REG = scx_ground;
        LYC_REG = LY_SKY;
    }
}

static void vbl_isr(void) {
    SCX_REG = 0;
    LYC_REG = LY_SKY;
}

void scroll_init(void) {
    CRITICAL {
        STAT_REG = STATF_LYC;
        LYC_REG = LY_SKY;
        add_LCD(lcd_isr);
        add_VBL(vbl_isr);
    }
    set_interrupts(VBL_IFLAG | LCD_IFLAG);
}
