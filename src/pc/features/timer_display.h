#ifndef PC_TIMER_DISPLAY_H
#define PC_TIMER_DISPLAY_H

#include "overlay/overlay.h"

int pc_timer_visible(void);
/* The ending's clear-time screen: the line "Real time" beside the game's own time. Nothing anywhere else. */
void pc_timer_display(PcOverlay *overlay);

#endif
