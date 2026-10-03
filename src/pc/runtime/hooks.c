/* The PC_HOOK dispatch (include/pc_hooks.h): a hook calls its handler when one is installed and returns. */
#include "hooks.h"

#include <stddef.h>
#include <stdint.h>

#include "clock.h"
#include "pc_hooks.h"

static PcHookFn checkpoint_fn;

PcHookFn pc_hooks_set_checkpoint(PcHookFn fn) {
    PcHookFn old = checkpoint_fn;

    checkpoint_fn = fn;
    return old;
}

void pc_hook_checkpoint(void) {
    if (checkpoint_fn != NULL) {
        checkpoint_fn();
    }
}

/* The wait loop's pass: while the wait is open, time to the next boundary, so the vblank (and with it the callback that ends the wait)
 * happens inside this call; a wait already satisfied spends nothing. pc_clock_ticks_to_vblank() is 0 when a boundary is due and not
 * handled yet, and a span of 0 ticks handles it (clock.h). */
void pc_hook_idle(int waiting) {
    if (waiting) {
        pc_clock_advance(pc_clock_ticks_to_vblank());
    }
}

static u32 frame_limit;
static PcHookFn frame_limit_fn;
static u32 frame_calls;

void pc_hooks_set_frame_limit(u32 limit, PcHookFn on_limit) {
    frame_limit = limit;
    frame_limit_fn = on_limit;
    frame_calls = 0;
}

int pc_hooks_parse_frames(const char *text, u32 *out) {
    uint64_t v = 0;

    if (text == NULL || *text == 0) {
        return -1;
    }
    for (; *text != 0; text++) {
        if (*text < '0' || *text > '9') {
            return -1;
        }
        v = v * 10 + (uint64_t)(*text - '0');
        if (v > 0x7FFFFFFFu) {
            return -1;
        }
    }
    if (v < 1) {
        return -1;
    }
    *out = (u32)v;
    return 0;
}

u32 pc_hooks_frames_completed(void) {
    return frame_calls == 0 ? 0 : frame_calls - 1;
}

void pc_hook_frame(void) {
    frame_calls++;
    if (frame_limit != 0 && frame_calls - 1 == frame_limit && frame_limit_fn != NULL) {
        frame_limit_fn();
    }
}
