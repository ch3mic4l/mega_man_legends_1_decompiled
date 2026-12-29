/* The PC_HOOK dispatch (include/pc_hooks.h): a hook calls its handler when one is installed and returns. */
#include "hooks.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "clock.h"
#include "cpu_time.h"
#include "pc_hooks.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "support.h"
#include "psyq/libgte.h"
#include "gte_state.h"

static void (*key_name)(void *, void *);

void pc_hooks_set_key_name(void (*fn)(void *, void *)) {
    key_name = fn;
}

void pc_hook_key_name(void *slot, void *sprite) {
    if (key_name) key_name(slot, sprite);
}

static PcHookFn checkpoint_fn;
static PcHookFn pads_update_fn;
static PcHookFn pass_start_fn;
static const PcAimHooks *aim_hooks;
static PcHookFn solids_fn, spheres_fn;
static PcHookFn features_pass_fn;
static PcPassObserver pass_observer;
static PcPassObserver input_observer;
static const PcDrawObserver *draw_observer;
static u32 cd_finishes;                 /* entries of Cd_request_finish */
static u32 tops_since_finish;           /* loop tops reached since the latest one */

PcHookFn pc_hooks_set_checkpoint(PcHookFn fn) {
    PcHookFn old = checkpoint_fn;

    checkpoint_fn = fn;
    return old;
}

PcHookFn pc_hooks_set_pads_update(PcHookFn fn) {
    PcHookFn old = pads_update_fn;

    pads_update_fn = fn;
    return old;
}

void pc_hooks_set_features_pass(PcHookFn fn) {
    features_pass_fn = fn;
}

PcHookFn pc_hooks_set_pass_start(PcHookFn fn) {
    PcHookFn old = pass_start_fn;

    pass_start_fn = fn;
    return old;
}

void pc_hooks_set_aim(const PcAimHooks *hooks) {
    aim_hooks = hooks;
}

void pc_hook_player_input(void *rec) {
    if (aim_hooks != NULL) aim_hooks->player_input(rec);
}

void pc_hook_aim_pitch(void *rec, int lock_on) {
    if (aim_hooks != NULL) aim_hooks->aim_pitch(rec, lock_on);
}

int pc_hook_shot_pitch(int *pitch) {
    return aim_hooks != NULL && aim_hooks->shot_pitch(pitch);
}

int pc_hook_manual_aim(void *rec, int *manual) {
    return aim_hooks != NULL && aim_hooks->manual_aim(rec, manual);
}

void pc_hook_player_placed(void *rec) {
    if (aim_hooks != NULL) aim_hooks->player_placed(rec);
}

void pc_hooks_set_targets(PcHookFn solids, PcHookFn spheres) {
    solids_fn = solids;
    spheres_fn = spheres;
}

void pc_hook_solids_queued(void) {
    if (solids_fn != NULL) solids_fn();
}

void pc_hook_spheres_queued(void) {
    if (spheres_fn != NULL) spheres_fn();
}

static void (*walked_fn)(int walked);

void pc_hooks_set_walked(void (*fn)(int walked)) {
    walked_fn = fn;
}

void pc_hook_walked(int walked) {
    if (walked_fn != NULL) {
        walked_fn(walked);
    }
}

void pc_hook_pads_update(void) {
    if (pads_update_fn != NULL) {
        pads_update_fn();
    }
}

void pc_hook_checkpoint(void) {
    cd_finishes++;
    tops_since_finish = 0;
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

/* The CPU-time model's charges (cpu_time.h): nothing while the model is off (`--cd-timing off`, the function tests). */
void pc_hook_cpu_copy_byte(void) {
    pc_cpu_time_charge(PC_CPU_COPY_BYTE_DECICYCLES);
}

/* The ring loop of Cd_state_read_chunks works on the sectors one at a time and looks at the ring again after each, so a sector that the drive delivers
 * while the loop copies is taken in the same pass, as on the PS1 (m7-inphase4, Main Gate's pass 5088). */
void pc_hook_cpu_sector_copy(void) {
    pc_cpu_time_charge(PC_CPU_SECTOR_COPY_DECICYCLES);
}

void pc_hook_cpu_vab_body(void) {
    pc_cpu_time_charge(PC_CPU_VAB_BODY_DECICYCLES);
}

void pc_hook_cpu_clear_word(void) {
    pc_cpu_time_charge(PC_CPU_CLEAR_WORD_DECICYCLES);
}

void pc_hook_cpu_idx_record(void) {
    if (pc_cpu_setup_charge_enabled()) {
        pc_cpu_time_charge(PC_CPU_IDX_RECORD_DECICYCLES);
    }
}

void pc_hook_cpu_idx_hed_step(void) {
    if (pc_cpu_setup_charge_enabled()) {
        pc_cpu_time_charge(PC_CPU_IDX_HED_STEP_DECICYCLES);
    }
}

void pc_hook_cpu_light_item(void) {
    if (pc_cpu_setup_charge_enabled()) {
        pc_cpu_time_charge(PC_CPU_LIGHT_ITEM_DECICYCLES);
    }
}

void pc_hook_cpu_light_skip(void) {
    if (pc_cpu_setup_charge_enabled()) {
        pc_cpu_time_charge(PC_CPU_LIGHT_SKIP_DECICYCLES);
    }
}

void pc_hook_cpu_light_prim(void) {
    if (pc_cpu_setup_charge_enabled()) {
        pc_cpu_time_charge(PC_CPU_LIGHT_PRIM_DECICYCLES);
    }
}

void pc_hook_cpu_mask_halfword(int set) {
    if (pc_cpu_setup_charge_enabled()) {
        pc_cpu_time_charge(set ? PC_CPU_MASK_SET_DECICYCLES : PC_CPU_MASK_ZERO_DECICYCLES);
    }
}

/* After Thread_slots_run: the threads' pass, the quiet base plus a cost per RTPT run since the previous pass (m7-inphase2: on the three routes
 * measured every RTPT of a pass ran inside Thread_slots_run). A play pass long enough to cross the second vblank then makes the next loop top
 * skip its wait, as on the PS1 (docs/pc-port.md, "The CPU-time switch"). The count is read even while the model is off, so switching it
 * on never charges a backlog. */
void pc_hook_cpu_threads(void) {
    static u32 rtpt_seen;
    u32 rtpt = pc_gte_rtpt_count();

    if (draw_observer != NULL) {
        draw_observer->built();
    }

    pc_cpu_time_charge(PC_CPU_THREADS_PASS_DECICYCLES);
    pc_cpu_time_charge_n(rtpt - rtpt_seen, PC_CPU_RTPT_DECICYCLES);
    rtpt_seen = rtpt;
}

/* libpcrt.a is linked by programs without the game; the hook is called only from game code, which defines Sound_queue_command (src/main/cd_loader.c), so the reference is weak:
 * the programs that never call the hook link without it. Same signature as the definition (include/actorhelpers.h). */
extern void Sound_queue_command(u16 id, s32 word_a, s32 word_b) __attribute__((weak));

/* Sound_queue_command(cmd, 0, 0) for a call that passes the command alone. The consumer of command 0x41 (kind 1 in Sound_command_records, Sound_command_start_sep) reads the queued word +4 only for
 * being nonzero (nonzero: skip the shortcut that, for a slot already playing this command, sets the volume 0x7F and returns) and never the word +8; 0 and 0 are the plain
 * choice, the same as the callers of other commands that pass (cmd, 0, 0). The reason is this command's: other callers pass nonzero payloads for their commands. */
void pc_hook_sound_request(int cmd) {
    Sound_queue_command((s16)cmd, 0, 0);
}

void pc_hook_break_trap(int hi, int lo) {
    ps1_fatal("break %d, %d: the game's break trap (PS1_BREAK: Cpu_break_1_6, or a PS1_DIV divide check) was reached", hi, lo);
}

void pc_hook_support_init(void) {
    PS1_FN(Support_init_fn, SUPPORT_INIT_FN)();
}

int pc_hook_support_frame(void) {
    return PS1_FN(Support_frame_fn, SUPPORT_FRAME_FN)();
}

/* Stg_particle_emitter_spawn_warmed (func_8010E99C) of the stage-19 overlay, through the R4 lookup (the overlay is loaded: the callers are its own functions). The sixth argument, `flag`, is 0: the PS1 callee reads the
 * unwritten outgoing-argument word at the caller's sp+0x14, old stack content with no constant value; 0 is the native residue policy (PS1_RESIDUE sets such words to 0), and
 * means the object's byte +6 bit 0x20 is cleared. */
typedef u8 *Marker_make_fn(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);

void *pc_hook_marker_make(void *pos, unsigned a, unsigned b, int n, unsigned w) {
    return PS1_FN(Marker_make_fn, ST19_MARKER_MAKE_FN)((u16 *)pos, (u8)a, (u8)b, (s16)n, (u32)w, 0);
}

/* func_80118708 of the stage-6 overlay, through the R4 lookup (the callers are the overlay's own). Its definition takes the stage record alone; the PS1 callers in St06_run_ray_hit_fx_sequence pass a
 * second argument (the player record) that it never reads, so the typed call here has one parameter and nothing is lost. */
typedef s32 St06_ray_hit_fn(struct StgRec *rec);

int pc_hook_st06_ray_hit(void *rec) {
    return PS1_FN(St06_ray_hit_fn, ST06_RAY_HIT_FN)((struct StgRec *)rec);
}

/* The chain-head word of Model_draw_entry_mode0 / mode1 / mode2 / mode3 while no head face has been drawn (include/pc_hooks.h): its start value 1 is no primitive's address. */
int pc_hook_model_chain_no_head(unsigned head) {
    return head == 1;
}

/* Stg_spawn_type_0B of the stage-18 overlay, through the R4 lookup. */
typedef void St18_pool_slot_make_fn(void);

void pc_hook_st18_pool_slot_make(void) {
    PS1_FN(St18_pool_slot_make_fn, ST18_POOL_SLOT_MAKE_FN)();
}

/* Hit_queue_test of main (collide_moji_hud.c), weak like Sound_queue_command above: libpcrt.a is linked by programs without the game. Same signature as the definition. */
extern void Hit_queue_test(u8 *rec, s32 kind, s32 arg, u32 val) __attribute__((weak));

/* Hit_queue_test(rec, kind, arg, 0) for the class handler that passes three arguments. The PS1 caller (st03 St03_eighth_scale_actor_run) leaves a3 as the object's first handler (D_80117414[f08]) and
 * rand left it: not a constant (ScaleMatrix, called just before, touches only t0..t5 and v0), so no PS1 value can be reproduced. 0 is the native residue policy (PS1_RESIDUE sets such
 * words to 0): the hit record's value 0 leaves the target's word +0x188 as it was (Contact_test_object adds `val & 0xFF` and ORs `val & ~0xFF`), the collision still runs. */
void pc_hook_hit_queue(void *rec, int kind, int arg) {
    Hit_queue_test((u8 *)rec, (s32)kind, (s32)arg, 0);
}

/* libpcrt.a is linked by programs without the game; the hook is called only from game code, which defines Table_lookup_entry_stage (src/main/actor_math.c), so the reference is weak. */
extern void Table_lookup_entry_stage(u8 *rec, u8 *key) __attribute__((weak));

void pc_hook_stage_entry_register(void *rec) {
    Table_lookup_entry_stage((u8 *)rec, NULL);
}

void pc_hook_matrix_trans_zero(void *m) {
    MATRIX *mat = (MATRIX *)m;

    mat->t[0] = 0;
    mat->t[1] = 0;
    mat->t[2] = 0;
}

static u32 frame_limit;
static PcHookFn frame_limit_fn;
static u32 frame_calls;

void pc_hooks_set_frame_limit(u32 limit, PcHookFn on_limit) {
    frame_limit = limit;
    frame_limit_fn = on_limit;
    frame_calls = 0;
    cd_finishes = 0;
    tops_since_finish = 0;
}

void pc_hooks_set_pass_observer(PcPassObserver fn) {
    pass_observer = fn;
}

void pc_hooks_set_input_observer(PcPassObserver fn) {
    input_observer = fn;
}

void pc_hooks_set_draw_observer(const PcDrawObserver *o) {
    draw_observer = o;
}

void pc_hook_draw_tile(unsigned cell, int depth) {
    if (draw_observer != NULL) {
        draw_observer->source(PC_DRAW_TILE, cell, depth);
    }
}

void pc_hook_draw_source(int kind, const void *obj, int depth) {
    if (draw_observer != NULL) {
        draw_observer->source(kind, PS1_A(obj), depth);
    }
}

void pc_hook_draw_reject(int reason, int depth, unsigned uv01, unsigned uv23) {
    if (draw_observer != NULL) {
        draw_observer->reject(reason, depth, uv01, uv23);
    }
}

/* digits only, 1 .. 2^31 - 1; *end is left after the number */
static int parse_number(const char *s, const char **end, u32 *out) {
    uint64_t v = 0;
    const char *p = s;

    for (; *p >= '0' && *p <= '9'; p++) {
        v = v * 10 + (uint64_t)(*p - '0');
        if (v > 0x7FFFFFFFu) {
            return -1;
        }
    }
    if (p == s || v < 1) {
        return -1;
    }
    *end = p;
    *out = (u32)v;
    return 0;
}

int pc_moment_parse(const char *text, PcMoment *out, char *err, size_t err_size) {
    const char *p = text, *end;
    PcMoment m = {0, 0, 0, 0};

    if (strncmp(p, "pass:", 5) == 0 && parse_number(p + 5, &end, &m.pass) == 0 && *end == 0) {
        *out = m;
        return 0;
    }
    if (strncmp(p, "cd:", 3) == 0 && parse_number(p + 3, &end, &m.cd) == 0 && *end == '+' && parse_number(end + 1, &end, &m.since) == 0 &&
        *end == 0) {
        m.after_cd = 1;
        *out = m;
        return 0;
    }
    if (err != NULL && err_size != 0) {
        snprintf(err, err_size, "the moment is not pass:P or cd:N+K with counts of at least 1: %s", text);
    }
    return -1;
}

int pc_moment_met(const PcMoment *m, const PcPassEvent *ev) {
    return m->after_cd ? (ev->cd == m->cd && ev->since == m->since) : ev->pass == m->pass;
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
    tops_since_finish++;
    /* The order at the top of a pass, for every hook that shares it:
     *   1. what sets the features up (the option table's slot, pc_hooks_set_features_pass: it may switch a feature on or off for this pass);
     *   2. the pass start: the features take the pass's input (pc_game: 2.0 aim closes its last pass, then the input layer takes the look);
     *   3. the observers, which see the pass as 1 and 2 left it: the scripted pad input first, then the pass observer (dumps, traces);
     *   4. the frame bound. */
    if (features_pass_fn != NULL) {
        features_pass_fn();
    }
    if (pass_start_fn != NULL) {
        pass_start_fn();
    }
    if (pass_observer != NULL || input_observer != NULL || draw_observer != NULL) {
        PcPassEvent ev;

        ev.pass = frame_calls;
        ev.cd = cd_finishes;
        ev.since = cd_finishes == 0 ? 0 : tops_since_finish;
        if (draw_observer != NULL) {
            draw_observer->top(&ev);
        }
        if (input_observer != NULL) {
            input_observer(&ev);
        }
        if (pass_observer != NULL) {
            pass_observer(&ev);
        }
    }
    if (frame_limit != 0 && frame_calls - 1 == frame_limit && frame_limit_fn != NULL) {
        frame_limit_fn();
    }
}

/* actor_anim.c's .sbss window in ps1ram: config/splat.us.main.yaml links that file's .sbss (Math_steer_direction's scratch objects) from here */
#define STEER_SBSS_OFF 0x0009857Cu

void *pc_hook_steer_scratch(void) {
    return PS1_P(u8, PS1_KSEG0_BASE + STEER_SBSS_OFF);
}
