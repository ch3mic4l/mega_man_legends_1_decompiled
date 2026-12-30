#include "timer_display.h"
#include "play_timer.h"
#include "options/option_table.h"

#include <stdio.h>

int pc_timer_visible(void) {
    return pc_option(PC_OPT_PLAY_TIMER);
}

/* The kept play time is shown in one place: beside the game's own time on the ending's clear-time screen. START and the save and load lists
 * show the game's own time and nothing of ours (the user, 2026-12-29); the counting and the saved time do not depend on this file. */
void pc_timer_display(PcOverlay *overlay) {
    Card20Extra time;
    char digits[32], line[PC_OVERLAY_MAX_TEXT];
    if (!pc_timer_visible() || !pc_timer_playing() || !pc_timer_finished()) return;
    time = pc_timer_read();
    pc_timer_format(digits, sizeof(digits), time);
    snprintf(line, sizeof(line), "Real time %s%s", digits, (time.flags & CARD20_IMPORTED) ? " (imported)" : "");

    const float px = PC_OVERLAY_GAME_PIXEL;
    const float right = 3 * px, limit = 300 * px;
    float size = 10 * px;
    float width = pc_overlay_text_width(overlay->font, size, line);
    if (width > limit) {
        size *= limit / width;
        width = limit;
    }
    pc_overlay_window(overlay, (PcOverlayPlace){PC_OVERLAY_BOTTOM_RIGHT, right, px}, width + 10 * px, 16 * px);
    pc_overlay_text(overlay, (PcOverlayPlace){PC_OVERLAY_BOTTOM_RIGHT, right + 5 * px, 4 * px}, size,
                    (PcOverlayColor){255, 255, 255, 255}, line);
}
