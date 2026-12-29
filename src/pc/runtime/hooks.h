#ifndef PC_RUNTIME_HOOKS_H
#define PC_RUNTIME_HOOKS_H

#include "common.h"

#include <stddef.h>

/* The handlers of the game code's PC_HOOK sites (include/pc_hooks.h; docs/pc-port/pc-game-start-up.md, "pc_game start-up"). */

typedef void (*PcHookFn)(void);
void pc_hooks_set_key_name(void (*fn)(void *, void *));

/* Installs the handler of PC_HOOK(checkpoint); NULL removes it. Returns the previous one. */
PcHookFn pc_hooks_set_checkpoint(PcHookFn fn);
/* Installs the handler of PC_HOOK(pads_update) (entry of Pads_update); NULL removes it. Returns the previous one. */
PcHookFn pc_hooks_set_pads_update(PcHookFn fn);

/* Installs the handler called first at every top of the frame loop, for the 2.0 features (the option table's area loads); NULL removes it.
 * Apart from the observers below, whose slots belong to the developer options. */
void pc_hooks_set_features_pass(PcHookFn fn);

/* Installs the function called at every top of the frame loop, before the observers below: the 2.0 features take their input of the pass
 * there (src/pc/features/). NULL removes it. Returns the previous one. The order at a top is pc_hook_frame's (hooks.c): what sets the
 * features up, this, the input observer, the pass observer, the frame bound. */
PcHookFn pc_hooks_set_pass_start(PcHookFn fn);

/* The handlers of the 2.0 aim hooks (src/pc/features/aim/aim.h): PC_HOOK(player_input), PC_HOOK(aim_pitch), PC_HOOK(shot_pitch),
 * PC_HOOK(manual_aim) and PC_HOOK(player_placed). The table is not copied: it must stay. NULL removes them: every hook then leaves the
 * game's own values alone. */
typedef struct {
    void (*player_input)(void *rec);
    void (*aim_pitch)(void *rec, int lock_on);
    int (*shot_pitch)(int *pitch);
    int (*manual_aim)(void *rec, int *manual);
    void (*player_placed)(void *rec);
} PcAimHooks;
void pc_hooks_set_aim(const PcAimHooks *hooks);

/* The handlers of PC_HOOK(solids_queued) and PC_HOOK(spheres_queued) (src/pc/features/aim/targets.h); NULL removes one. */
void pc_hooks_set_targets(PcHookFn solids, PcHookFn spheres);

/* The handler of PC_HOOK(walked) (src/pc/features/interp/frame_rate.h); NULL removes it. */
void pc_hooks_set_walked(void (*fn)(int walked));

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

/* The game's own moments (docs/pc-port/same-moment-frames.md, "Same-moment frames"): a moment is named by game events both the PS1 and the PC see, never by a
 * vblank number. The events are the two hooks: the top of a pass of the frame loop (PC_HOOK(frame)) and an entry of Cd_request_finish
 * (PC_HOOK(checkpoint)). A pass count is 1-based: top 1 is the first arrival at the loop top, before any wait of that pass. */
typedef struct {
    u32 pass;        /* the top just reached, counted from 1 since pc_hooks_set_frame_limit / start-up */
    u32 cd;          /* the entries of Cd_request_finish so far */
    u32 since;       /* the tops reached since the latest of them (0 before the first; this one included, so 1 is the first top after it) */
} PcPassEvent;

typedef void (*PcPassObserver)(const PcPassEvent *ev);

/* Installs the observer called at every top of the frame loop, after the counters are updated and before the frame bound; NULL removes it. */
void pc_hooks_set_pass_observer(PcPassObserver fn);
/* A second slot, called at the same top before the observer above: the scripted pad input (pad_script.h) sets its mask there, so the
 * dump observers and the input never compete for one slot. NULL removes it. */
void pc_hooks_set_input_observer(PcPassObserver fn);

/* The flicker capture's view of the game's drawing (include/pc_hooks.h, pc_hook_draw_*; src/pc/features/flickcap/): `top` at every top of the
 * frame loop, before the two observers above; `built` once the game's threads of the pass have run; the other two from the drawing code
 * (`id`: a map cell, or the PS1 address of the object's record). NULL (the default) removes it. */
typedef struct {
    void (*top)(const PcPassEvent *ev);
    void (*built)(void);
    void (*source)(int kind, u32 id, int depth);
    void (*reject)(int reason, int depth, u32 uv01, u32 uv23);
} PcDrawObserver;
void pc_hooks_set_draw_observer(const PcDrawObserver *o);

/* A moment: "pass:P" is the P-th top (P >= 1); "cd:N+K" is the K-th top after the N-th Cd_request_finish entry (N >= 1, K >= 1). */
typedef struct {
    int after_cd;    /* 0 = "pass:P", 1 = "cd:N+K" */
    u32 pass;        /* P */
    u32 cd, since;   /* N, K */
} PcMoment;

/* Parses `text` (digits only, each number 1..2147483647, no blank or sign); 0 and *out, or -1 and a message in err. */
int pc_moment_parse(const char *text, PcMoment *out, char *err, size_t err_size);
/* 1 when the event is the moment (a "cd:N+K" moment is met at the one top with cd == N and since == K) */
int pc_moment_met(const PcMoment *m, const PcPassEvent *ev);

#endif /* PC_RUNTIME_HOOKS_H */
