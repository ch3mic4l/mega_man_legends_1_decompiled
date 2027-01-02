/* Psy-Q LIBETC, natively (docs/pc-port/clock-and-pad.md, "Clock and pad"): the vertical blank counter, VSync and the interrupt-callback calls the
 * game makes, over the virtual clock (src/pc/runtime/clock.c). The sources are psx-spx (the video timing) and the way the game
 * calls these functions (the inventory in the doc); every value neither gives is marked [A] and listed in the doc.
 *
 * What the game does with them: it calls ResetCallback once at start-up and again after a memory-card pass, installs a one-line
 * VSyncCallback function that adds 1 to a counter its main loop spins on (the spin, a plain load loop, is not a call: the main
 * loop must reach the clock through its idle hook), calls VSync(0) twice (waits), VSync(0x48) once (a long wait, in the card code), and VSync(1) 23
 * times as a free-running timer: `t = VSync(1); work(); elapsed = (VSync(1) - t) & 0xFFFF`. StopCallback once, SetVideoMode(0) twice. */
#include "psyq/libetc.h"

#include "clock.h"
#include "cpu_time.h"
#include "runtime.h"

/* [A] one VSync(1) takes this long, in ticks (cd_model.h's unit), while the CPU-time model is off: the game's polls of it must see time
 * pass, and the CD layer's busy poll already uses one tick for the same reason (PC_CD_POLL_TICKS). With the model on, a call charges
 * Redux's measured cost instead (PC_CPU_VSYNC_POLL_DECICYCLES, 65 cycles: m7-inphase5). */
#define VSYNC_POLL_TICKS 1u

static struct {
    u32 base;            /* the counter at the last wait (ResetCallback, VSync(0), VSync(n >= 2)): VSync(n) counts n from there */
    u32 lines_at_wait;   /* pc_clock_lines() when the last wait returned */
} e;

/* VSync(n) for n >= 2 waits until `base + n` vblanks have passed. */
static void wait_vblanks(u32 until) {
    if (!pc_clock_vblank_enabled()) {
        ps1_fatal("VSync: the callbacks are stopped (StopCallback) and no vblank will come; ResetCallback first");
    }
    while ((s32)(pc_clock_vblanks() - until) < 0) {
        pc_clock_advance(pc_clock_ticks_to_vblank());
    }
}

/* mode 0 and mode n >= 2 return [A] the scanlines since the previous wait returned, counted from the clock (263 per frame); the game
 * never uses it. */
static s32 waited(void) {
    u32 now = pc_clock_lines();
    s32 lines = (s32)(now - e.lines_at_wait);

    e.lines_at_wait = now;
    e.base = pc_clock_vblanks();
    return lines;
}

/* mode 0: waits for the next vertical blank, then returns (see waited).
 * mode 1: returns at once with the free-running scanline counter, [A] pc_clock_lines(): a 32-bit value counting 263 per frame from
 *         power-on (the game subtracts two of them and keeps 16 bits: a frame is 263 of it, a profile section a few); each call takes
 *         VSYNC_POLL_TICKS of model time, or with the CPU-time model on charges PC_CPU_VSYNC_POLL_DECICYCLES (cpu_time.h).
 * mode n >= 2: waits until n vertical blanks have passed since the last wait [A], returns at once if they already have (see waited).
 * Anything below 0 is a loud failure: the game's own code never passes it (the memory-card code inside the library reads VSync(-1) as a
 * vertical-blank count for its time-outs; that code is not run on the PC, and its HLE, if there is one, decides). */
void (*pc_card_delay)(int active);

s32 VSync(s32 mode) {
    if (mode < 0) {
        ps1_fatal("VSync(%d): only 0, 1 and n >= 2 are implemented (the game passes 0, 1 and 0x48)", (int)mode);
    }
    if (mode == 1) {
        if (pc_cpu_time_enabled()) {
            pc_cpu_time_charge(PC_CPU_VSYNC_POLL_DECICYCLES);
        } else {
            pc_clock_advance(VSYNC_POLL_TICKS);
        }
        return (s32)pc_clock_lines();
    }
    /* Card_ready_check is the only caller of the long wait. */
    if (mode == 72 && pc_card_delay) pc_card_delay(1);
    wait_vblanks(mode == 0 ? pc_clock_vblanks() + 1u : e.base + (u32)mode);
    if (mode == 72 && pc_card_delay) pc_card_delay(0);
    return waited();
}

/* Turns the vertical-blank handling on, removes the VSyncCallback function and starts VSync's count (and the line count VSync(0) returns)
 * again from here [A]. The vsync counter itself keeps counting (it is the clock's). It is safe to call at any time: the game calls it before it has installed anything, and
 * LOGO calls VSync(0) before it ever calls it, so the handling is on from power-on. */
void ResetCallback(void) {
    pc_clock_set_vblank_enabled(1);
    pc_clock_set_vblank_fn(NULL);
    e.base = pc_clock_vblanks();
    e.lines_at_wait = pc_clock_lines();
}

/* Installs the function the clock calls at every vertical blank, after the counter and the pad (clock.h); NULL removes it. The
 * function's return value is ignored. */
void VSyncCallback(s32 (*func)(void)) {
    pc_clock_set_vblank_fn(func);
}

/* Turns the whole vertical-blank handling off: no counter, no pad refresh, no callback, until ResetCallback [A: the real call
 * masks the interrupts; whether the pad keeps going is not in psx-spx]. A VSync(0) or VSync(n) in that state is a loud failure. */
void StopCallback(void) {
    pc_clock_set_vblank_enabled(0);
}

/* Video mode 0 is NTSC (150 ticks per frame, the clock's only one). PAL (1) would be 180 and 314 lines (cd_model.h): the game
 * never asks for it, so it is a loud failure rather than a silent NTSC. */
void SetVideoMode(s32 mode) {
    if (mode != 0) {
        ps1_fatal("SetVideoMode(%d): only 0 (NTSC) is implemented (the game passes 0)", (int)mode);
    }
}
