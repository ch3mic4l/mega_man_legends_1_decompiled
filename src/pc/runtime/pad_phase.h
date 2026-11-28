#ifndef PC_PAD_PHASE_H
#define PC_PAD_PHASE_H

#include "common.h"

#include <stddef.h>

/* Opt-in scripted pad-phase replay alignment (`pc_game --pad-phase-trace FILE`, off by default; docs/pc-reduxchain.md).
 *
 * Reads the measured Redux sample boundary (`P pass=<P> raw=0x<HEX> ...` rows) from a Redux replay trace and commits
 * scripted button masks at Redux's `Pads_update` sample boundary in either direction:
 *   - When Redux still sees the old mask at pass P, keep the old mask through pass P's `Pads_update` and apply the
 *     pending mask before the next sample.
 *   - When Redux already sees the new mask at pass P, make the new mask visible before pass P's `Pads_update`
 *     (refreshing the pad buffer at PC_HOOK(pads_update) even when zero vblanks elapsed since the loop top).
 *
 * Only scripted masks (never unscripted trace bits) are presented to the pad core. When no trace is loaded, none of
 * this runs and the default replay path is untouched. */

/* Loads `P pass=<P> raw=0x<HEX>` rows from a Redux trace file. Returns 0 on success, or -1 with an error message
 * in `err` (leaving any prior state untouched). */
int pc_pad_phase_load(const char *path, char *err, size_t err_size);

/* 1 if a pad-phase trace is loaded, 0 otherwise. */
int pc_pad_phase_active(void);

/* Number of `P` sample rows loaded (0 when inactive). */
int pc_pad_phase_count(void);

/* Looks up Redux's active-high button mask (`~raw & 0xFFFF`) at `pass`. Returns 1 and sets `*out_mask` if found, 0 otherwise. */
int pc_pad_phase_lookup(u32 pass, u16 *out_mask);

/* Called at the top of pass `pass` (PC_HOOK(frame)) with the scripted mask `want_mask` from pc_pad_script_step.
 * Stages or defers `want_mask` according to the trace's sample at `pass`. */
void pc_pad_phase_step(u32 pass, u16 want_mask);

/* Called right before `Pads_update` reads the pad buffer (PC_HOOK(pads_update)). If the current pass needs the new
 * mask visible before sampling, refreshes the pad buffer immediately without advancing vblanks. */
void pc_pad_phase_before_sample(void);

/* Diagnostic counts for tests: how many edges kept the old mask through `Pads_update`, and how many committed the
 * new mask before `Pads_update`. */
u32 pc_pad_phase_kept_old(void);
u32 pc_pad_phase_early_new(void);

/* Frees the loaded trace and returns to the default inactive state. */
void pc_pad_phase_reset(void);

#endif /* PC_PAD_PHASE_H */
