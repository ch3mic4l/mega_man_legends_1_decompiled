#ifndef PC_CLOCK_H
#define PC_CLOCK_H

#include "common.h"

#include <stdint.h>

/* The virtual clock (docs/pc-port/clock-and-pad.md, "Clock and pad"): the one model time of the PC runtime. There is no interrupt system, no
 * thread and no wall clock; time moves only inside pc_clock_advance(), and everything that happens "at a time" (a CD response, a
 * sector, a vertical blank) happens inside it, in time order, at a safe point.
 *
 * The time base is the CD model's (src/pc/cd/cd_model.h): one tick = 1/9000 s, the model's own count pc_cd_now(). There is
 * not a second counter: the clock owns no time, it moves the CD model and watches the boundaries go by. Vertical blank
 * number k falls at tick k * PC_CLOCK_VBLANK_TICKS, counted from the start of the process.
 *
 * [P] = psx-spx (GPU: 59.94 Hz NTSC is taken as exactly 60 Hz = 150 ticks, 263 lines per frame), [A] = chosen where psx-spx is
 * silent (listed in the doc). */

/* [P] one NTSC vertical blank every 1/60 s: 150 ticks (cd_model.h) */
#define PC_CLOCK_VBLANK_TICKS 150u
/* [P] psx-spx, "GPU": 263 scanlines per NTSC frame (non-interlaced); a line is 150/263 ticks, so the counter below is exact per
 * frame and not per line */
#define PC_CLOCK_LINES_PER_FRAME 263u
/* [A] vblank callbacks nested deeper than this (a callback that waits through the clock, whose wait delivers a CD callback that
 * waits...) are a loud failure, not a stack overflow */
#define PC_CLOCK_NEST_LIMIT 16u

/* The function VSyncCallback installs. Called once per vertical blank, with the vsync counter already incremented and the pad
 * buffers already refreshed. Its return value is ignored. */
typedef s32 (*PcVblankFn)(void);

/* The program's own observer of the vertical blank (the window and the frame dumps of `pc_game`, src/pc/game/frontend.c): called with the
 * counter's new value once for every vblank that is counted, in order, right after the counter and the pad refresh and before the
 * VSyncCallback function of that vblank (also for a vblank that fell due while the callback ran). Not for the game: it must not change what
 * the game sees, and it may not call pc_clock_advance. Survives pc_clock_reset. */
typedef void (*PcVblankObserver)(u32 vblank);
PcVblankObserver pc_clock_set_vblank_observer(PcVblankObserver fn);   /* NULL removes it; returns the previous one */

/* Power-on: the counter is 0, the next vblank is the first multiple of PC_CLOCK_VBLANK_TICKS after the CD model's current
 * time, no callback, vblank handling on, and the clock installs itself as the CD layer's time hook (pc_cd_set_time_hook) so that
 * the time the CD calls spend counts too. */
void pc_clock_reset(void);
/* Removes the hook again (tests, a program that stops using the clock); the counter and the callback stay. */
void pc_clock_release(void);

/* Moves time forward by `ticks`: the CD model (pc_cd_advance, in pieces that end at the vblank boundaries) and, at every boundary
 * it reaches, a vertical blank. A boundary that falls exactly on the end of the span belongs to it (a span of ticks starting at
 * tick t contains floor((t + ticks) / 150) - floor(t / 150) vblanks); one at the start does not.
 *
 * At a boundary, in this order:
 *   1. everything the CD model has due up to that tick (responses, sectors, their callbacks) is delivered first, as part of
 *      moving the model to the boundary [A];
 *   2. the vsync counter is incremented;
 *   3. the pad refresh (pc_pad_vblank: the buffers InitPAD recorded, while the pad is started);
 *   4. the observer, if one is set (pc_clock_set_vblank_observer);
 *   5. the VSyncCallback function.
 * Steps 2 to 5 are skipped, not delayed, while vblank handling is off (StopCallback).
 * Sound (sound_clock.h): the output is rendered up to the boundary before step 2, and the sequencer tick follows step 5
 * (after the callback returns); voices render through a suppressed stretch. pc_clock_advance renders up to its end.
 *
 * Re-entrancy. A callback, CD or vblank, may call the library, and a blocking library call moves time through here again:
 *   * a nested call moves time to its own end and delivers what falls due on the way, vblanks included, inside the callback;
 *     the outer call, when control returns to it, finds the time already there and continues from where it is (the
 *     outer span ends at its own target, or at the nested one's end if that is later);
 *   * a vblank that falls due while a vblank callback is running is counted (step 2) and refreshes the pad (step 3), but its
 *     callback does not nest: it runs once, after the current one returns, however many came [A] (a pending interrupt is one bit);
 *   * the nesting depth is limited to PC_CLOCK_NEST_LIMIT, a loud failure beyond it.
 * Time moved by calling pc_cd_advance() directly (a test, a program that does not use the hook) crosses boundaries unseen: the
 * clock delivers those vblanks late, at the time of its next call, one per missed boundary.
 *
 * A span of 0 ticks is still a move of the model: what the CD model has due at the current tick is delivered (and then a vblank due at
 * that tick, in the order above). The CD layer's wait loop asks for 0 ticks when an event is already due, so a hook that returned
 * without doing that would leave the wait stuck. */
void pc_clock_advance(u32 ticks);

uint64_t pc_clock_now(void);                  /* ticks, = pc_cd_now() */
u32 pc_clock_vblanks(void);                   /* the vsync counter: vblanks handled since pc_clock_reset */
u32 pc_clock_ticks_to_vblank(void);           /* ticks until the next boundary: 0 when one is due and not yet handled */
u32 pc_clock_lines(void);                     /* scanlines since the clock's time zero, floor(now * 263 / 150) */

PcVblankFn pc_clock_set_vblank_fn(PcVblankFn fn);   /* NULL removes it; returns the previous one */
/* Turns vblank handling (counter, pad refresh, callback) on or off; boundaries still pass. Returns the previous state. */
int pc_clock_set_vblank_enabled(int enabled);
int pc_clock_vblank_enabled(void);

#endif /* PC_CLOCK_H */
