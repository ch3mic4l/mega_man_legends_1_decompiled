#ifndef PC_TIMER_DISPLAY_H
#define PC_TIMER_DISPLAY_H

#include "overlay/overlay.h"

int pc_timer_visible(void);
/* At the top of every pass: the clock is for START, and only once START's own picture is on show. */
void pc_timer_display_pass(void);
void pc_timer_display(PcOverlay *overlay);

#endif
