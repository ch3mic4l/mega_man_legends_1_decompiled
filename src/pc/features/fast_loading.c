/* Game_entry_state and Game_spawn_state can yield for many passes. A stage
 * transition runs both, an area door just the second. Sample the option once
 * across the pair, including any sound fade before the bank reads. */
#include "fast_loading.h"
#include "options/option_table.h"
#include "cd_drive.h"
#include "cdqueue.h"
#include "cpu_time.h"
#include "snd.h"

extern u8 D_80098788; /* Sound_wait_for_fade_and_key_off */
extern s16 Fade_timer[];

static int loading, fast, saved_cpu, saved_seek;
static u32 last_xa;
static int card_delay, restoring_save, changed_timing;

int pc_fast_card_delay(int active) {
    card_delay = active && pc_option(PC_OPT_FAST_LOADING);
    return card_delay;
}

void pc_fast_loading_restore(int restoring) {
    restoring_save = restoring;
}

void pc_fast_loading_pass(int state, int stage) {
    PcCdStats stats;
    /* Stage 1 is the title. Leave the opening movie and menu timing alone. */
    int entering = (state == 1 || state == 2) && stage != 1;

    if (!entering) {
        if (changed_timing) {
            pc_cd_set_seek_bit(saved_seek);
            if (saved_cpu) pc_cpu_time_enable(1);
        }
        changed_timing = fast = loading = 0;
        return;
    }
    if (!loading) {
        loading = 1;
        fast = pc_option(PC_OPT_FAST_LOADING);
        if (fast) {
            /* Keep the virtual drive and CPU schedule identical for Continue. */
            pc_cd_get_stats(&stats);
            last_xa = stats.xa_to_sink;
            if (restoring_save) return;
            changed_timing = 1;
            saved_cpu = pc_cpu_time_enabled();
            saved_seek = pc_cd_set_seek_bit(1);
            if (saved_cpu) pc_cpu_time_enable(0);
        }
    }
}

/* Suppress only window presentation and its wall-clock wait. Keep the
 * callbacks, CD transfers, virtual clock, input and frame dumps running. */
int pc_fast_loading_skip(void) {
    PcCdStats stats;
    if (card_delay) return 1;
    if (!fast) return 0;
    /* A sector may arrive between the pass observer and this vblank. */
    pc_cd_get_stats(&stats);
    return stats.xa_to_sink == last_xa && !D_80098788 && !Fade_timer[0] &&
           !pc_snd_seq_playing(0, 0) && Cd_is_busy();
}
