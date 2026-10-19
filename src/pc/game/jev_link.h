#ifndef PC_GAME_JEV_LINK_H
#define PC_GAME_JEV_LINK_H

#include "common.h"
#include "hooks.h"

#include <stddef.h>

/* The Jev player's side of `pc_game` (tools/pc/jev_play.py `--backend pc`; docs/emulator.md, "The PC backend"): the protocol of redux/jev_probe.lua
 * on the PC build. At the top of every pass of the game's frame loop from --jev-from, every --jev-step passes, the program writes the **state
 * line** the probe writes (`S pass=<P> cd=<N> stage=.. win=.. x=.. y=.. z=.. yaw=.. hp=.. gmode=.. mode=.. msg=.. ask=.. sel=.. txt=.. stun=.. lock=..
 * fire=..`: the same numbers from the same RAM, read through ps1ram) to the log; with --jev-live it also sends the line to the state FIFO, **waits**
 * (the game does not run on) for one reply line on the action FIFO and goes on:
 *     A <BUTTON[+BUTTON...]|-> <hold>     press that chord now for <hold> passes (>= 4; `-` = nothing); added as a press of the pass, which the
 *                                         scripted pad (pad_script.h) fires at the same top
 *     Q <text>                            end the run
 * No reply (nor room in the state pipe) within --jev-wait seconds (default 120), a closed FIFO or a reply that is none of the two ends the run with an error. The pause is at
 * the input observer of the frame loop (hooks.h), not in game code.
 *
 * The log (--jev-log FILE, under build/) is the probe's: `jev 1 mode=<live|replay> backend=pc`, the `S` lines, an `act pass=<P> buttons=<chord|-> hold=<H>`
 * line for every action received, and a last `end pass=<P> errors=<n> midpass=0 reason=<text> <state pairs>` line (then `error <k> <text>` lines),
 * every line flushed as it is written. The run ends at the top of --jev-end-pass (reason `end_pass`), on a `Q` reply, on an error, or at exit() for any
 * other reason (`run_ended`, written at exit); an abort at a closure stub (`pc_missing_*`) writes no end line (abort() runs no exit function): the
 * runner reads the stop line from the program's output. */

typedef struct {
    const char *log;            /* --jev-log FILE (required) */
    const char *state_fifo;     /* --jev-live STATE_FIFO ACTION_FIFO: both or neither */
    const char *action_fifo;
    u32 from;                   /* --jev-from, default 0 */
    u32 step;                   /* --jev-step, default 6 */
    u32 end_pass;               /* --jev-end-pass, 0 = none */
    u32 wait_s;                 /* --jev-wait, default 120 */
    int have_step;
} PcJevOptions;

void pc_jev_options_init(PcJevOptions *o);

/* Opens the log (under <root>/build, no link followed) and the FIFOs (they must be FIFOs). 0, or -1 with a message. */
int pc_jev_start(const PcJevOptions *o, const char *root, char *err, size_t err_size);
/* 1 once pc_jev_start succeeded */
int pc_jev_active(void);

/* One top of the frame loop: the state line, the reply, the press it asks for, the end of the run. Called before the scripted pad's step. */
void pc_jev_top(const PcPassEvent *ev);

/* The state line's numbers (everything after `S pass=<P> cd=<N> `) into `buf`: `stage=.. win=.. ... fire=..`. For the tests and the end line. */
void pc_jev_state_text(char *buf, size_t size);

#endif /* PC_GAME_JEV_LINK_H */
