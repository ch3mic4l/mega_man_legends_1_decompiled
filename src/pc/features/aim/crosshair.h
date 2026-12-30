#ifndef PC_CROSSHAIR_H
#define PC_CROSSHAIR_H

#include "../overlay/overlay.h"

#include "../options/option_table.h"

/* Both the live sight and the sample read the same effective options: the one place a mark is drawn from, also for the pictures in between. */
static inline void pc_crosshair_mark(PcOverlay *overlay, PcOverlayPlace centre) {
    static const PcOverlayColor colors[] = {
        {255, 255, 255, 255}, {255, 48, 48, 255}, {255, 144, 0, 255}, {255, 240, 0, 255},
        {48, 255, 64, 255}, {0, 255, 255, 255}, {64, 112, 255, 255}, {255, 112, 192, 255}};
    if (!pc_option(PC_OPT_CROSSHAIR)) return;   /* turned off: no mark anywhere, and nothing but the mark asks */
    PcOverlayColor color = colors[pc_option(PC_OPT_CROSSHAIR_COLOR)];
    color.a = (u8)(((pc_option(PC_OPT_CROSSHAIR_OPACITY) + 1) * 255 + 5) / 10);
    pc_overlay_cross(overlay, centre, pc_option(PC_OPT_CROSSHAIR_SIZE), color);
}

void pc_crosshair_capture(void);
void pc_crosshair_clear(void);
void pc_crosshair_draw(PcOverlay *overlay, unsigned page);
/* Where the mark of the pass drawn in that page is; 0: it has none. */
int pc_crosshair_place(unsigned page, PcOverlayPlace *centre);

#endif
