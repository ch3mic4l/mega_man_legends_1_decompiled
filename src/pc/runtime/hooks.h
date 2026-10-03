#ifndef PC_RUNTIME_HOOKS_H
#define PC_RUNTIME_HOOKS_H

#include "common.h"

/* The handlers of the game code's PC_HOOK sites (include/pc_hooks.h; docs/pc-port.md, "pc_game start-up"). */

typedef void (*PcHookFn)(void);

/* Installs the handler of PC_HOOK(checkpoint); NULL removes it. Returns the previous one. */
PcHookFn pc_hooks_set_checkpoint(PcHookFn fn);

/* PC_HOOK(idle) has no handler to install: it moves the virtual clock (src/pc/runtime/clock.c) to the next vertical blank, so one call is
 * exactly one vblank (the counter, the pad refresh, the VSyncCallback function, and the CD events due up to it), whatever the time of day
 * in the tick (a vblank already due and not yet handled is the one it handles). No wall-clock sleep, no window. */

/* The frame bound. PC_HOOK(frame) is called at the top of every pass of the game's frame loop; the first call is the start of pass 0, so
 * the n-th call finds n - 1 passes completed. With a limit of N, the call that finds N passes completed calls `on_limit` (once) and, if it
 * returns, goes on counting (pc_game's exits). `limit` 0 removes the bound. Resets the count. */
void pc_hooks_set_frame_limit(u32 limit, PcHookFn on_limit);
/* Parses the value of `--frames`: a decimal count from 1 to 2147483647, digits only (no sign, no blank, no suffix). Returns 0 and sets *out,
 * or -1 and leaves it. */
int pc_hooks_parse_frames(const char *text, u32 *out);
/* The passes of the frame loop completed since pc_hooks_set_frame_limit (or since start-up): calls of PC_HOOK(frame) minus one, 0 before any. */
u32 pc_hooks_frames_completed(void);

#endif /* PC_RUNTIME_HOOKS_H */
