/* Game_entry_state and Game_spawn_state can yield for many passes. A stage
 * transition runs both, an area door just the second. Sample the option once
 * across the pair, including any sound fade before the bank reads. */
#include "fast_loading.h"
#include "cd_drive.h"
#include "cdqueue.h"
#include "cpu_time.h"
#include "snd.h"

extern u8 D_80098788; /* Sound_wait_for_fade_and_key_off */
extern s16 Fade_timer[];

static int requested, loading, fast, saved_cpu, saved_seek;
static u32 last_xa;
static int streaming;

void pc_fast_loading_set(int on) {
    requested = on != 0;
}

static int fast_loading_option(void) {
    return requested;
}

void pc_fast_loading_pass(int state, int stage) {
    PcCdStats stats;
    /* Stage 1 is the title. Leave the opening movie and menu timing alone. */
    int entering = (state == 1 || state == 2) && stage != 1;

    if (!entering) {
        if (fast) {
            pc_cd_set_seek_bit(saved_seek);
            if (saved_cpu) pc_cpu_time_enable(1);
        }
        fast = loading = 0;
        return;
    }
    if (!loading) {
        loading = 1;
        fast = fast_loading_option();
        if (fast) {
            saved_cpu = pc_cpu_time_enabled();
            saved_seek = pc_cd_set_seek_bit(1);
            if (saved_cpu) pc_cpu_time_enable(0);
            pc_cd_get_stats(&stats);
            last_xa = stats.xa_to_sink;
            streaming = 0;
        }
    }
    if (fast) {
        pc_cd_get_stats(&stats);
        if (stats.xa_to_sink != last_xa) streaming = 1;
    }
}

/* Suppress only window presentation and its wall-clock wait. Keep the
 * callbacks, CD transfers, virtual clock, input and frame dumps running. */
int pc_fast_loading_skip(void) {
    return fast && !streaming && !D_80098788 && !Fade_timer[0] &&
           !pc_snd_seq_playing(0, 0) && Cd_is_busy();
}
