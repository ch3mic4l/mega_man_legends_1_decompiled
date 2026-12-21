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
 * runner reads the stop line from the program's output.
 *
 * --jev-foe adds ` foe=<life> fx=<x> fy=<y> fz=<z> fm=<mode>` to the state line: the object of the first taken enemy row (rows 2..4) of the HUD block Hud_work
 * (Hud_row_take, src/main/collide_moji_hud.c; a boss's life bar, e.g. the first ruin's area-3 boss in the big-actor pool Pool_class40_records), its life halfword
 * +0x6E, point +0x14/+0x16/+0x18 (the PL_WORK offsets) and `fm` = byte +8 << 8 | byte +9 (StgRec f08, f09: its handler row and mode), or ` foe=-1` when no row is taken. jev_run's comparisons ignore the extra keys.
 * --jev-foe-sel LIST (implies --jev-foe; LIST: selectors 0..255, comma-separated, decimal or 0x hex; m7-pcplay11, P18) takes the foe from the pool
 * D_8009F108 instead of the HUD: the nearest (x/z) record in use and run whose selector (byte +2) is in LIST and whose life is above 0 (jev_foe.h),
 * ` foe=<life> fx=.. fy=.. fz=.. fm=.. fk=<selector> fn=<live records of LIST>`, or ` foe=-1 fn=0` when none is left (enemies with no life bar:
 * st05 area 1's robots, selector 0x1C). m7-pcplay37: the big-actor pool Pool_class40_records is scanned with the same rules and the nearer pick wins
 * (st13's boss: three bodies of selector 0x11 there); fn counts both pools.
 * --jev-ramdump LIST (m7-replaydiv1; LIST: up to 64 comma-separated passes P or ranges A-B) writes the whole 2 MiB of ps1ram, raw, to
 * `<log>.<pass>.ram` at every state step (--jev-from/--jev-step) on a listed pass,
 * before the state line (the same loop top as redux/route_state.lua's samples): the PC half of a RAM bisection against Redux. Game output
 * under build/, never committed.
 * --jev-recs (m7-segroute60) adds ` lk=<f|b><index>|-|?` (the R2 lock target Nearobj_target as a pool record) and ` recs=<items>|-`: every in-use
 * record of D_8009F108 (`f`) and Pool_class40_records (`b`), `<tag><index>:<selector>:<life>:<x>:<y>:<z>:<mode>:<sub>:<run>` comma-separated (jev_foe.h).
 * m7-segroute114: it also ends with ` pieces=p<R>:<x>:<z>:<d>,...|-`, the stage pieces the save would clear once worn down (jev_link.c,
 * append_pieces; tools/pc/livewalk.py's "keep").
 *
 * --jev-record (mode=record, also with --window; not with --jev-live): the recorder of redux/jev_probe.lua on the PC build. At the first pad
 * refresh (vertical blank) after each top of the frame loop it reads the mask the game is shown and logs `pad <pass> 0x<mask>` when it differs from
 * the last one logged (bits as pad.h, 1 = down); a later refresh of the same pass that differs from the pass's first is only counted (`midpass=`
 * of the end line): the script has the resolution of a pass. The mask is the window's keyboard or gamepad, ORed with the scripted presses
 * (--press, --press-file) and with --jev-synth's feed. Closing the window ends the run (exit, the end line says `run ended`). */

#define JEV_WREC_MAX 8 /* --jev-wrec: the most records named */
#define JEV_RAMDUMP_MAX 64 /* --jev-ramdump: the most passes or ranges named */

typedef struct {
    const char *log;            /* --jev-log FILE (required) */
    const char *state_fifo;     /* --jev-live STATE_FIFO ACTION_FIFO: both or neither */
    const char *action_fifo;
    u32 from;                   /* --jev-from, default 0 */
    u32 step;                   /* --jev-step, default 6 */
    u32 end_pass;               /* --jev-end-pass, 0 = none */
    u32 wait_s;                 /* --jev-wait, default 120 */
    int have_step;
    int record;                 /* --jev-record: log the pad the game sees (`pad <pass> 0x<mask>`), also with --window */
    const char *synth;          /* --jev-synth "PASS|BUTTON[+BUTTON]|HOLD;...": a synthetic pad source for a headless --jev-record (tests) */
    int foe;                    /* --jev-foe: the state line ends with the HUD's enemy, ` foe=<life> fx=.. fy=.. fz=.. fm=..` (foe=-1 and no position when
                                 * no HUD enemy row is taken); the route walker's fights (tools/pc/doorroute.py, FIGHT legs). Not in Redux's probe. */
    int foe_records;            /* --jev-foe-sel given: the foe is the nearest live pool record of foe_sel (jev_foe.h) */
    u32 foe_sel[8];             /* --jev-foe-sel: the selector set, bit k & 31 of word k >> 5 */
    int recs;                   /* --jev-recs: the lock target and every in-use pool record on each state line (jev_link.c, append_recs) */
    u16 wrec[JEV_WREC_MAX];     /* --jev-wrec G:R[,G:R...] (m7-uptown2): stage window records whose 2-bit state ends the state line, group << 11 | record */
    int wrec_n;
    u32 ram_from[JEV_RAMDUMP_MAX], ram_to[JEV_RAMDUMP_MAX]; /* --jev-ramdump (m7-replaydiv1): pass ranges; ps1ram to <log>.<pass>.ram */
    int ram_n;
} PcJevOptions;

void pc_jev_options_init(PcJevOptions *o);

/* Opens the log (under <root>/build, no link followed) and the FIFOs (they must be FIFOs). 0, or -1 with a message. */
int pc_jev_start(const PcJevOptions *o, const char *root, char *err, size_t err_size);
/* 1 once pc_jev_start succeeded */
int pc_jev_active(void);
/* 1 when --jev-record is on: the pad source of the pad core is the recorder's (it ORs the window's keyboard, the synthetic feed and the scripted
 * presses), so the caller hands the scripted mask over with pc_jev_script_mask instead of pc_pad_set_mask */
int pc_jev_recording(void);
void pc_jev_script_mask(u16 mask);

/* One top of the frame loop: the state line, the reply, the press it asks for, the end of the run. Called before the scripted pad's step. */
void pc_jev_top(const PcPassEvent *ev);

/* The state line's numbers (everything after `S pass=<P> cd=<N> `) into `buf`: `stage=.. win=.. ... fire=..`. For the tests and the end line. */
void pc_jev_state_text(char *buf, size_t size);

#endif /* PC_GAME_JEV_LINK_H */
