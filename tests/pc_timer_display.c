/* The real timer and overlay: our line stands on the ending's clear-time screen and nowhere else, whatever the menus and the card screen do. */
#include "features/timer_display.h"
#include "features/play_timer.h"
#include "features/options/option_table.h"
#include <assert.h>
#include <string.h>

static int enabled;
static uint64_t now;
static uint64_t clock_ms(void) { return now; }
int pc_option(PcOptionId id) {
    assert(id == PC_OPT_PLAY_TIMER);
    return enabled;
}

static void expect(const char *text) {
    static PcOverlayFont font = {.version = 1};
    PcOverlay layer;
    memset(font.advance, 8, sizeof(font.advance));
    pc_overlay_clear(&layer, &font);
    pc_timer_display(&layer);
    if (!text) {
        assert(!layer.count);
        return;
    }
    assert(layer.count == 2 && layer.item[0].look.kind == PC_OVERLAY_WINDOW);
    assert(layer.item[1].look.kind == PC_OVERLAY_TEXT);
    assert(!strcmp(layer.item[1].look.text, text));
    PcOverlayRect picture = {0, 0, 320, 240}, box, ink;
    pc_overlay_item_rect(layer.item, &picture, &box);
    pc_overlay_item_rect(layer.item + 1, &picture, &ink);
    assert(box.x >= 0 && box.x + box.w <= 320 && box.y + box.h <= 240);
    assert(ink.x >= box.x && ink.x + ink.w <= box.x + box.w);
    assert(ink.y >= box.y && ink.y + ink.h <= box.y + box.h);
}

int main(void) {
    static uint8_t save[MCD_BLOCK];
    Card20Extra kept;
    pc_timer_init(clock_ms);
    enabled = 1;
    pc_hook_clear_time_screen();        /* nothing reaches the ending without a game (play_timer.c: `playing`); cheap to hold */
    expect(NULL);                       /* no game yet */
    pc_hook_timer_start(0x80);
    expect(NULL);                       /* the title's intro and demo */
    pc_hook_timer_start(0);
    for (int i = 0; i < 2000; i++) {    /* play, START, the save and load lists, loads: the clock runs, nothing is drawn */
        now += 33;
        if (i % 97 == 0) pc_hook_timer_loading(i % 2);
        if (i % 131 == 0) pc_hook_timer_file(i % 2);
        expect(NULL);
    }
    pc_hook_timer_loading(0);
    pc_hook_timer_file(0);
    assert(pc_timer_save(&kept) && kept.milliseconds > 0 && kept.flags == 0);     /* and it is what a save takes */
    pc_hook_timer_quit();
    expect(NULL);

    save[0x180] = 90;                   /* an old save: 90 passes of the game's own counter, three seconds */
    pc_timer_stage(save, NULL);
    pc_hook_timer_start(1);
    expect(NULL);
    now += 2000;
    expect(NULL);
    pc_hook_clear_time_screen();
    now += 5000;                        /* the ending's screen stands: the time no longer runs */
    expect("Real time 00:00:05 (imported)");
    enabled = 0;
    expect(NULL);                       /* game.play_timer=off hides it */
    enabled = 1;
    expect("Real time 00:00:05 (imported)");
    pc_hook_timer_quit();
    expect(NULL);
    pc_hook_timer_start(0);             /* a new game after the ending: nothing again */
    now += 3600000;
    expect(NULL);
    pc_hook_clear_time_screen();
    expect("Real time 01:00:00");
    return 0;
}
