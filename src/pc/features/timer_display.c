#include "timer_display.h"
#include "play_timer.h"
#include "options/option_table.h"
#include "../card/pc_card.h"
#include "cardwork.h"
#include "mojislot.h"

#include <stdio.h>

extern ScreenWork Card_screen_work;
extern MojiSlot Moji_work[];
extern u8 Card_selected_port, Save_slot_records[], Game_work[];

#define WINDOW_ACTIVE (1u << 31)
#define WINDOW_LIST_READY (WINDOW_ACTIVE | (1u << 11))

int pc_timer_visible(void) {
    return pc_option(PC_OPT_PLAY_TIMER);
}

/* Window 2 owns the live list. Save_selected_slot only changes on confirmation.
 * The list reads just the headers, so look up the time in the attached card. */
static int selected_time(Card20Extra *time) {
    const ScreenWork *screen = &Card_screen_work;
    const MojiSlot *list = &Moji_work[2];
    unsigned slot = (unsigned)list->b71;
    if ((screen->state != 1 && screen->state != 2) || screen->sub != 5 || screen->step != 1 ||
        (list->flags & WINDOW_LIST_READY) != WINDOW_LIST_READY || Card_selected_port >= CARD_SLOTS ||
        slot >= 5 || Save_slot_records[slot * 0x180 + 0x109] != 0) return 0;
    return card20_slot_time(pc_card_model()->slot[Card_selected_port].img, slot, time);
}

void pc_timer_display(PcOverlay *overlay) {
    Card20Extra time;
    char digits[32], line[PC_OVERLAY_MAX_TEXT];
    const char *label = "";
    if (!pc_timer_visible()) return;
    if (Card_screen_work.active) {
        if (!selected_time(&time)) return;
        label = "Play time ";
    } else {
        if (!pc_timer_playing()) return;
        if (pc_timer_finished()) {
            label = "Real time ";
        } else if (Game_work[0] != 4) {
            /* Leave dialogue, choices and scripted text the full picture. */
            for (int i = 0; i < 5; ++i)
                if (Moji_work[i].flags & WINDOW_ACTIVE) return;
        }
        time = pc_timer_read();
    }
    pc_timer_format(digits, sizeof(digits), time);
    snprintf(line, sizeof(line), "%s%s%s", label, digits,
             *label && (time.flags & CARD20_IMPORTED) ? " (imported)" : "");

    const float px = PC_OVERLAY_GAME_PIXEL;
    /* The weapon gauge extends into the bottom strip, even behind Save.
     * Leave both gauges clear when the game picture is still visible. */
    int hud = pc_timer_playing() && !pc_timer_finished() && Game_work[0] != 4;
    float right = (hud ? 52 : 3) * px;
    float limit = (hud ? 206 : 300) * px;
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
