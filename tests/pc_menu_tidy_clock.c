/* m7-menutidy20afix1: the play timer around an ending, by the hooks the game calls in that order (no game: src/pc/features/play_timer.c itself,
 * on a clock this file moves). The question: after an ending the title's value is the loaded card's, lower than the ending screen's. Does any
 * card or any later game get a time lower than a card held? Each line printed is a value read back; tests/test_menu_tidy.py holds what they
 * have to be. The word given says what is done after the ending: `plain`, `saved` (a save in the run, before the ending) or `late` (a save
 * while the ending's screen is up, which the game does not offer). */
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include "features/play_timer.h"

static uint64_t now_ms;
static uint64_t clock_ms(void) { return now_ms; }
static uint8_t image[0x2000], block[0x2000];

static void say(const char *what) {
    char text[32];
    Card20Extra time = pc_timer_read();
    pc_timer_format(text, sizeof(text), time);
    printf("%s %s %" PRIu64 " imported=%u playing=%d finished=%d\n", what, text, time.milliseconds, time.flags & CARD20_IMPORTED, pc_timer_playing(), pc_timer_finished());
}

int main(int argc, char **argv) {
    const char *way = argc > 1 ? argv[1] : "plain";
    Card20Extra card = {0}, kept;
    uint32_t passes = 236970;      /* 02:11:39 at 30 passes a second: the old save's own counter, image +0x180 */
    int held = 0;

    memcpy(image + 0x180, &passes, 4);
    pc_timer_init(clock_ms);
    now_ms = 1000;
    pc_timer_stage(image, NULL);    /* Continue on the title: the card's file is read, an old save without a 2.0 record */
    pc_hook_timer_start(1);         /* Game_init_state with the restore bit */
    say("loaded");
    now_ms += 400000;
    if (!strcmp(way, "saved")) {    /* a save in the run: this is what the card holds from now on */
        held = pc_timer_save(&card);
        card20_seal(block, card);
        say("saved");
    }
    now_ms += 396000;
    pc_hook_clear_time_screen();    /* the epilogue's clear-time screen comes up: 13:16 after the load */
    say("ending");
    now_ms += 50000;                /* the screen stays up */
    say("screen");
    if (!strcmp(way, "late")) {
        held = pc_timer_save(&card);
        card20_seal(block, card);
        say("late");
    }
    pc_hook_timer_quit();           /* Title_run_task */
    say("title");
    now_ms += 9000;
    printf("title-save %d\n", pc_timer_save(&kept));    /* nothing can be saved from the title: the timer is not playing */
    if (argc > 2 && !strcmp(argv[2], "new")) {
        pc_hook_timer_start(0);     /* New Game (the fourth tab after a clear, or the first) */
        say("new");
    } else {
        pc_timer_stage(image, held ? block : NULL);     /* Continue again: the same card */
        pc_hook_timer_start(1);
        say("continue");
    }
    now_ms += 1000;
    say("later");
    return 0;
}
