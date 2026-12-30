/* The virtual clock (docs/pc-port/clock-and-pad.md, "Clock and pad"; the contract is in clock.h). */
#include "clock.h"

#include "cd_drive.h"
#include "cd_model.h"
#include "pad.h"
#include "runtime.h"
#include "sound_clock.h"

#include <stdint.h>

_Static_assert(PC_CLOCK_VBLANK_TICKS * 60u == PC_CD_TICKS_PER_SECOND, "a vblank is 1/60 s of CD ticks");

static struct {
    u32 vblanks;
    uint64_t next_vblank;    /* the tick of the next boundary to handle */
    int enabled;
    PcVblankFn fn;
    PcVblankObserver observer;   /* set by the program, survives pc_clock_reset */
    int in_fn;               /* a vblank callback is running */
    int fn_pending;          /* a vblank fell due while it ran */
    unsigned depth;          /* pc_clock_advance calls inside one another */
} c;

void pc_clock_reset(void) {
    c.vblanks = 0;
    c.next_vblank = (pc_cd_now() / PC_CLOCK_VBLANK_TICKS + 1u) * PC_CLOCK_VBLANK_TICKS;
    c.enabled = 1;
    c.fn = NULL;
    c.in_fn = 0;
    c.fn_pending = 0;
    c.depth = 0;
    pc_sound_clock_reset();
    pc_cd_set_time_hook(pc_clock_advance);
}

void pc_clock_release(void) {
    pc_cd_set_time_hook(NULL);
}

uint64_t pc_clock_now(void) {
    return pc_cd_now();
}

u32 pc_clock_vblanks(void) {
    return c.vblanks;
}

u32 pc_clock_ticks_to_vblank(void) {
    uint64_t now = pc_cd_now();

    return c.next_vblank > now ? (u32)(c.next_vblank - now) : 0u;
}

u32 pc_clock_lines(void) {
    return (u32)(pc_cd_now() * PC_CLOCK_LINES_PER_FRAME / PC_CLOCK_VBLANK_TICKS);
}

PcVblankObserver pc_clock_set_vblank_observer(PcVblankObserver fn) {
    PcVblankObserver old = c.observer;

    c.observer = fn;
    return old;
}

PcVblankFn pc_clock_set_vblank_fn(PcVblankFn fn) {
    PcVblankFn old = c.fn;

    c.fn = fn;
    return old;
}

int pc_clock_set_vblank_enabled(int enabled) {
    int old = c.enabled;

    c.enabled = enabled != 0;
    return old;
}

int pc_clock_vblank_enabled(void) {
    return c.enabled;
}

/* One boundary: steps 2 to 5 of clock.h, with the sound side (sound_clock.h) around them: the frames up to the boundary are
 * rendered first, and the sequencer ticks after the game's callback has returned. While callbacks are suppressed only the
 * rendering goes on; the tick follows pc_sound_seq_suppressed(). */
static void vblank(void) {
    pc_sound_sync();
    pc_sound_vblank(c.enabled);
    if (!c.enabled) {
        return;
    }
    c.vblanks++;
    pc_pad_vblank();
    if (c.observer != NULL) {
        c.observer(c.vblanks);
    }
    if (c.in_fn) {
        c.fn_pending = 1;
        return;
    }
    c.in_fn = 1;
    do {
        c.fn_pending = 0;
        pc_sound_vblank_cover();
        if (c.fn != NULL) {
            c.fn();
        }
        pc_sound_vblank_seq();
    } while (c.fn_pending);
    c.in_fn = 0;
}

void pc_clock_advance(u32 ticks) {
    uint64_t target = pc_cd_now() + ticks;

    if (c.depth >= PC_CLOCK_NEST_LIMIT) {
        ps1_fatal("clock: time moved from %u calls nested in one another (a callback keeps waiting inside a callback)", c.depth);
    }
    c.depth++;
    for (;;) {
        uint64_t now;
        uint64_t stop;

        /* What the CD model already has due goes first, also in a span of 0 ticks (the CD layer's wait loop asks for one when
         * an event is due) and before a vblank due at this very tick (clock.h, step 1). A callback may move time, so `now` is
         * read after. */
        pc_cd_advance(0);
        now = pc_cd_now();
        if (c.next_vblank <= now) {
            c.next_vblank += PC_CLOCK_VBLANK_TICKS;
            vblank();
            continue;
        }
        if (now >= target) {
            break;
        }
        stop = target < c.next_vblank ? target : c.next_vblank;
        pc_cd_advance((u32)(stop - now));
    }
    pc_sound_sync();
    c.depth--;
}
