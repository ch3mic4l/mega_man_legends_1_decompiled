/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, message and effect ids, flag masks and the expected values derived by hand from the asm. */
/* Equivalence test of `Start_down_menu_step` (src/main/game_8005ECE0.c): the START screen's "START-DOWN" step, a step routine of the table Start_menu_step_handlers (StateStepFn) over the
 * state word Start_menu_step (byte 1 the sub-step, byte 4 the choice, byte 5 the list position). The expectation comes from the original asm, read instruction by instruction (Start_down_menu_step.s of the
 * matching build's split, the jump table jtbl_8001134C). At entry the pad halfword Pad_state_port1_edge is loaded (kept in a register for sub-step 3), then the signed byte +1 picks one of seven sub-steps
 * (an unsigned compare with 7: a negative byte and 7 and above leave at once). Always returns 0.
 *
 *   - 0: Moji_work_stop_all(); Screen_fx_stop(-1); Cd_enqueue_6(0xCD); byte +5 = 0; byte +1 (read AFTER the calls) + 1.
 *   - 1: Cd_is_busy() nonzero: leave. Else Cd_enqueue_7_file(0x16); the text 0x5C (player byte +0x170 nonzero) or 0x5D in slot 0 (Moji_start_slot_message(0, 0x801F2000, n)); the word D_80098A58 (read AFTER
 *     that call) with bit 26 clear: text 0x2F in slot 1, Screen_fx_start(0, 0x2001C) only when the player byte +0x172 (read after) is 0, (1, 0x20009), (2, 0x20017), (3, 0x20008), Start_load_bar_targets(state, 0);
 *     then in every case Start_buster_bars_blend(state, 1) and byte +1 (read AFTER it) + 1.
 *   - 2: the word D_80098A58 (read at the sub-step's entry): bit 30 clear: Start_choice_cycle(state). Set: its low byte picks: 0: Sound_queue_command(0x82, 1, 0), byte +1 + 1; 1: the player's signed byte +0x172
 *     is 0: text 0x61; else the signed byte +0x44E at most 0: text 0x60; else the byte +0x44F zero: Moji_set_call_index(slot + 0x80) (the sum, not narrowed), text 0x5E, byte +0x44F = 1 and byte +0x170 =
 *     byte +0x172 (read again, after the calls); else text 0x5F, +0x44F = 0, +0x170 = 0; then byte +1 + 3; 2: Sound_queue_command(0x83, 1, 0), Moji_work_stop_all(), Screen_fx_stop(-1), Cd_enqueue_6(0x16), byte
 *     +1 + 4; any other low byte: nothing. In every case then Start_buster_bars_blend(state, 1).
 *   - 3: Start_choice_index (a byte) is stored in byte +4 and +5, and +5 is stored again as the value + 1 when it is not 0; with byte +4 below 0xD Sce_flag_test(byte +5 + 0x4C0) is asked, nonzero: the effect
 *     Screen_fx_start(1, (byte +4 (read after the call) + 9) | 0x20000), then when the signed player byte +0x172 equals byte +5 Screen_fx_start(0, 0x2001C) else Screen_fx_stop(0), then Start_load_bar_targets(state,
 *     byte +5); zero (or +4 at least 0xD): byte +5 = 0, Screen_fx_start(1, 0x20016), Screen_fx_stop(0), Start_load_bar_targets(state, -1). Then Moji_choice_word (read after) bit 18: Start_buster_bars_begin_blend(state). Then D_80098A58
 *     (read after) bit 30: byte +4 equal to 0xD: Sound_queue_command(0x82, 1, 0), byte +1 + 2; else Sce_flag_test(byte +5 + 0x4C0): nonzero: Sound_queue_command(0x82, 1, 0), the text 0xE4 + byte +4 (read after the
 *     call) in slot 0, byte +1 + 1; zero: Sound_queue_command(0x83, 1, 0). Bit 30 clear: pad (read at entry) & 0x1008: Sound_queue_command(0x83, 1, 0), byte +1 + 2; else Start_choice_cycle(state). Then
 *     Start_buster_bars_blend(state, 1).
 *   - 4: D_80098A58 bit 27 clear: byte +1 = 3, byte +2 = 0. 5: the same with byte +1 = 1. Then Start_buster_bars_blend(state, 1).
 *   - 6: Cd_is_busy() zero: the word at the state = 0.
 *
 * The callees are recording doubles (wraps.h, all through the generic hook, Sce_flag_test and Cd_is_busy answer from the case): each call logs its kind and arguments and the bytes of every window as they
 * are at the call, then WRITES: a scripted write of the case (after the n-th call) and a pseudo-random one (also on and off per case) into the state bytes (+1, +4, +5 and the tail +0x10 .. +0x37),
 * the flag words, the pad and the player bytes, so that an early read of any of them is seen (the model replays the same writes). The scratchpad is filled with a pattern before the snapshot and
 * compared with RAM after every run (sf_diff, with a stray-byte control in each), and a control runs the C with a double that writes one scratchpad byte: the compare must fail at that byte.
 *
 * What the callees read (the audit of the doubles' inputs; a double replaces the callee, so whatever the real one reads must be in the call's snapshot or the call-time sweep, else a caller that changes
 * it for the length of the call and puts it back is not seen):
 *   - Start_buster_bars_begin_blend (C, FTG_D: the hook replaces it in this test): the ten source bytes of the record (+0x12, +0x15, +0x1A, +0x1D, +0x22, +0x25, +0x2A, +0x2D, +0x32, +0x35); writes +6 and the ten bytes +0x10 .. +0x33;
 *   - Start_buster_bars_blend (C, FTG_D: the hook replaces it in this test): +5, +6 and the record's bytes in +0x10 .. +0x36 (the first branch reads the pairs below +0x35, the second +0x12 .. +0x36); it writes +0x12 .. +0x35 and +6; its callees
 *     Start_bar_draw / Start_buster_bar_draw / Start_weapon_charge_draw draw;
 *   - Start_choice_cycle (C, FTG_D: the hook replaces it in this test): the pad halfword Pad_state_port1_edge and the record's byte +0 (writes +0 .. +3);
 *   - Start_load_bar_targets (C, FTG_D: the hook replaces it in this test): Player_work + 8 * slot + 0x4F4 .. 0x4F8 and two static tables (Start_bar_row_by_slot, D_8008D7E8), the slot argument; it writes record bytes +0x11 .. +0x36 and reads back only those;
 *   - Screen_fx_stop, Cd_enqueue_6, Cd_enqueue_7_file, Cd_is_busy, Sound_queue_command, Sce_flag_test, Moji_start_slot_message, Moji_work_stop_all, Screen_fx_start: the screen-effect table, the CD queue, the sound queue,
 *     the message windows: state this caller never writes. Moji_set_call_index: its argument only (it stores the byte Moji_call_index).
 * So the windows are the record through +0x37 (every byte the three asm routines and Start_buster_bars_begin_blend touch), the player bytes +0x170 .. +0x172 and +0x44E, +0x44F (the ones the caller reads and writes),
 * the flag words D_80098A58 / Moji_choice_word / Start_choice_index and the pad; and every call also sweeps all other RAM and the scratchpad against the entry image (out_find: a byte outside the windows that
 * differs at a call fails the run, g_out_bad), which closes the gap for the callees whose reads this list does not enumerate (the text engine, the effect table...).
 * Controls (transient_controls): for each double with an input in or outside the windows a byte is XORed for the length of that call only (the double does what a mutant caller would: change before,
 * restore after), and the run must show the right record (the call log's snapshot for a window byte; the sweep for a byte outside) while the final image stays equal to the model's.
 * The reviewer's mutant (XOR byte +0x12 of the record before Start_buster_bars_begin_blend(state_word), back after) fails this test, and so do the same edit around Start_buster_bars_blend at +0x30 (a window byte), around
 * Start_load_bar_targets at +0x1000 and around Start_buster_bars_blend at +0x38 (just outside the window: the sweep) -- evidence in docs/hard-ptrorder.md.
 * Limits: the log and the sweep see RAM at the moments of the calls (and the final image the end); a change made and undone between two calls, with no call in between, cannot be seen by any callee
 * and is no difference; the byte-level sweep and the windows say nothing about the VALUES a real callee would compute from what it reads (the doubles do not compute), only that the caller left every
 * byte it reads as the model has it.
 *
 * Expectations: (1) the literal rows, written down by hand from the list above: the bytes changed, the events (kind and arguments), every other byte of every window unchanged, the answer 0; (2) `model()`, the
 * asm above over an image of the windows with the same doubles: model == the literal rows, C == model on the whole of ps1ram and the scratchpad, the event list (with the bytes at each call) and the
 * answer; the model-only controls (`g_wrong` 1..35, each rejected by a literal row); (3) seeded random cases with the paths counted. */
#include "functest.h"
#include "screenfix.h"
#include "wraps.h"
#include "gamehelpers.h"
#include "startscr.h"

#include <stdint.h>
#include <stdlib.h>

/* the rows override single fields of the BASE initializer on purpose */
#pragma GCC diagnostic ignored "-Woverride-init"

_Static_assert(FT_SAME_TYPE(Start_down_menu_step, StateStepFn), "Start_down_menu_step is a START-screen step routine (StateStepFn)");

#define SW 0x000A38F0u    /* Start_menu_step: the state word's record */
#define P170 0x000B5320u  /* Player_work (0x800B51B0) + 0x170 */
#define P172 0x000B5322u
#define P44E 0x000B55FEu  /* + 0x44E */
#define P44F 0x000B55FFu
#define A58 0x00098A58u   /* D_80098A58 */
#define B30 0x00098B30u   /* Moji_choice_word */
#define B2D 0x00098B2Du   /* Start_choice_index */
#define PAD 0x000C0C2Au   /* Pad_state_port1_edge */
#define TXT ((long long)(u32)START_TEXT) /* as Moji_start_slot_message receives it (a PS1 address, zero-extended by the hook) */

static const struct {
    u32 lo, len;
} WIN[] = {
    {SW, 0x38u}, /* bytes 0..0x37: Start_buster_bars_blend and Start_buster_bars_begin_blend read the record through +0x36 */
    {P170 - 0x8u, 0x10u},
    {P44E - 0xEu, 0x10u},
    {A58 - 0x8u, 0x10u},
    {B2D - 0xDu, 0x30u},
    {PAD - 0xAu, 0x10u},
};
#define NWIN (sizeof(WIN) / sizeof(WIN[0]))
#define SNAPSZ (0x38 + 0x10 * 4 + 0x30) /* the sum of the window lengths (checked at the start of the test) */

#define EV_DA58 0x1000 /* Sce_flag_test has its own hook: its event kind */

typedef struct {
    int kind;
    long long a, b, c;
    u8 snap[SNAPSZ];
} Ev;
#define MAXEV 24
typedef struct {
    Ev e[MAXEV];
    unsigned n;
} Log;

typedef struct {
    int after; /* the write follows the call with this index (from 0); w == 0: unused */
    u32 off;
    int w;
    u32 v;
} Scr;

typedef struct {
    u8 st[8]; /* the state word's record: bytes 0..7 (1 the sub-step, 4 the choice, 5 the position) */
    u32 flags, b30;
    u8 b2d;
    u16 pad;
    u8 p170, p172, p44e, p44f;
    s32 busy, q[2]; /* Cd_is_busy's answer; Sce_flag_test's answers in call order */
    u32 pseed;
    int pert; /* the pseudo-random writes after each call */
    Scr sc[3];
} Case;

static int g_wrong;
static unsigned fx_fail;
static Log g_log;
static const Case *g_case;
static u32 g_ps;
static unsigned g_da;
static unsigned g_hook_bad;
static int g_inject_sp;
static unsigned g_out_bad; /* calls at which RAM outside every window, or the scratchpad, differed from the entry image */
static struct {
    int on;
    int kind;
    u32 off;
} g_tr; /* the transient-change control: a byte XORed for the duration of one kind of call, as a caller that changes an input of its callee and restores it would */
#define INJECT_SP 0x321u

#define RK(c) do { if (!(c)) { fx_fail++; if (!g_wrong) { fprintf(stderr, "Start_down_menu_step (%s): check failed: %s (line %d)\n", what, #c, __LINE__); } } } while (0)
#define W(n) (g_wrong == (n))

static void snap_ram(u8 *d) {
    unsigned i;

    for (i = 0; i < NWIN; i++) {
        memcpy(d, ps1ram + WIN[i].lo, WIN[i].len);
        d += WIN[i].len;
    }
}
static void snap_img(SfImg *m, u8 *d) {
    unsigned i;
    u32 j;

    for (i = 0; i < NWIN; i++) {
        for (j = 0; j < WIN[i].len; j++) {
            *d++ = sf_ld8(m, WIN[i].lo + j);
        }
    }
}

static u32 pnext(u32 *s) {
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}
typedef struct {
    u32 off;
    int w;
    u32 v;
} Wr;

/* the writes after the call with index `idx`: the case's scripted ones, then up to two pseudo-random ones */
static int writes_after(const Case *c, unsigned idx, u32 *ps, Wr *o) {
    int n = 0, k, i;

    for (i = 0; i < 3; i++) {
        if (c->sc[i].w != 0 && (unsigned)c->sc[i].after == idx) {
            o[n].off = c->sc[i].off;
            o[n].w = c->sc[i].w;
            o[n].v = c->sc[i].v;
            n++;
        }
    }
    if (!c->pert) {
        return n;
    }
    k = (int)(pnext(ps) % 3u);
    while (k-- > 0) {
        u32 a = pnext(ps), b = pnext(ps);

        switch (a % 12u) {
        case 0: o[n].off = SW + 1; o[n].w = 1; o[n].v = b % 9u; break;
        case 1: o[n].off = SW + 4; o[n].w = 1; o[n].v = b % 16u; break;
        case 2: o[n].off = SW + 5; o[n].w = 1; o[n].v = b % 16u; break;
        case 3:
            o[n].off = A58;
            o[n].w = 4;
            o[n].v = ((b & 1u) ? 0x40000000u : 0) | ((b & 2u) ? 0x08000000u : 0) | ((b & 4u) ? 0x04000000u : 0) | ((b >> 4) & 3u) | ((b & 8u) ? 0xF0u : 0) | ((b >> 8) & 0xFF00u);
            break;
        case 4: o[n].off = B30; o[n].w = 4; o[n].v = ((b & 1u) ? 0x40000u : 0) | ((b & 2u) ? 0x80000u : 0) | ((b >> 4) & 0xFFu); break;
        case 5: o[n].off = B2D; o[n].w = 1; o[n].v = b % 16u; break;
        case 6: {
            static const u16 pads[] = {0, 8, 0x1000, 0x1008};

            o[n].off = PAD;
            o[n].w = 2;
            o[n].v = b % 5u == 4 ? (b >> 8) & 0xFFFFu : pads[b % 5u];
            break;
        }
        case 7: o[n].off = P170; o[n].w = 1; o[n].v = b % 3u ? b % 4u : (b >> 8) & 0xFFu; break;
        case 8: o[n].off = P172; o[n].w = 1; o[n].v = b % 3u ? b % 8u : (b >> 8) & 0xFFu; break;
        case 9: {
            static const u8 vals[] = {0, 1, 0xFF, 0x7F};

            o[n].off = P44E;
            o[n].w = 1;
            o[n].v = b % 5u == 4 ? (b >> 8) & 0xFFu : vals[b % 5u];
            break;
        }
        case 10: o[n].off = P44F; o[n].w = 1; o[n].v = b % 3u ? b % 2u : (b >> 8) & 0xFFu; break;
        default: o[n].off = SW + 0x10 + (b >> 8) % 0x28u; o[n].w = 1; o[n].v = b & 0xFFu; break; /* the bytes the callees read (+0x10 .. +0x37) */
        }
        n++;
    }
    return n;
}
static void apply_ram(const Wr *w) {
    u32 v = w->v;

    memcpy(ps1ram + w->off, &v, (size_t)w->w);
}
static void apply_img(SfImg *m, const Wr *w) {
    if (w->w == 1) {
        sf_st8(m, w->off, (u8)w->v);
    } else if (w->w == 2) {
        sf_st16(m, w->off, (u16)w->v);
    } else {
        sf_st32(m, w->off, w->v);
    }
}

/* RAM outside every window, and the scratchpad, against the entry image (sf_shadow: the windows are overlaid on it only at the end of a run): 0 equal, else the first differing offset + 1.
 * The doubles stand for callees that read RAM the snapshot windows do not cover (the text engine, the effect table, the CD queue, the player table Start_load_bar_targets reads...); a caller that
 * changed any such byte for the length of a call and put it back would pass the final compare. */
static u32 out_find(void) {
    u32 cur = 0, i, best;
    unsigned k;

    for (;;) {
        best = 0xFFFFFFFFu;
        for (k = 0; k < NWIN; k++) {
            if (WIN[k].lo >= cur && WIN[k].lo < best) {
                best = WIN[k].lo;
            }
        }
        if (best == 0xFFFFFFFFu) {
            best = PS1_RAM_SIZE;
        }
        if (best > cur && memcmp(ps1ram + cur, sf_shadow + cur, best - cur) != 0) {
            for (i = cur; i < best; i++) {
                if (ps1ram[i] != sf_shadow[i]) {
                    return i + 1;
                }
            }
        }
        if (best == PS1_RAM_SIZE) {
            break;
        }
        for (k = 0; k < NWIN; k++) {
            if (WIN[k].lo == best) {
                cur = best + WIN[k].len;
            }
        }
    }
    i = sf_sp_find(sf_shadow_sp);
    return i ? PS1_RAM_SIZE + i : 0;
}

static void ev_add(Log *lg, int kind, long long a, long long b, long long c, const u8 *snap) {
    Ev *e;

    if (lg->n >= MAXEV) {
        g_hook_bad++;
        return;
    }
    e = &lg->e[lg->n++];
    e->kind = kind;
    e->a = a;
    e->b = b;
    e->c = c;
    memcpy(e->snap, snap, SNAPSZ);
}

/* the double of the C run: log, then the case's writes; the answer of the two that have one */
static s32 dcall(int kind, long long a, long long b, long long c) {
    u8 snap[SNAPSZ];
    Wr w[8];
    unsigned idx = g_log.n, i;
    int n;
    s32 ret = 0;

    if (g_tr.on && kind == g_tr.kind) {
        ps1ram[g_tr.off] ^= 0x5Au; /* the caller's change before the call */
    }
    snap_ram(snap);
    ev_add(&g_log, kind, a, b, c, snap);
    if (out_find() != 0) {
        g_out_bad++;
    }
    if (g_inject_sp) {
        g_scratch[INJECT_SP] ^= 0x5Au;
    }
    if (kind == FTG_CDBUSY) {
        ret = g_case->busy;
    } else if (kind == EV_DA58) {
        ret = g_case->q[g_da < 2 ? g_da : 1];
        g_da++;
    }
    n = writes_after(g_case, idx, &g_ps, w);
    for (i = 0; i < (unsigned)n; i++) {
        apply_ram(&w[i]);
    }
    if (g_tr.on && kind == g_tr.kind) {
        ps1ram[g_tr.off] ^= 0x5Au; /* put back after it */
    }
    return ret;
}
static long long h_gen(int kind, long long a, long long b, long long c) {
    switch (kind) {
    case FTG_602A4:
    case FTG_61840:
    case FTG_60EC0:
    case FTG_60248:
        return dcall(kind, (long long)((u8 *)(intptr_t)a - ps1ram) - (long long)SW, b, c);
    case FTG_53A30:
    case FTG_63F28:
    case FTG_ENQ6:
    case FTG_CDBUSY:
    case FTG_ENQ7:
    case FTG_5382C:
    case FTG_SCRFX:
    case FTG_5C218:
    case FTG_A008:
        return dcall(kind, a, b, c);
    default:
        g_hook_bad++;
        return 0;
    }
}
static s32 h_da58(u32 n) {
    return dcall(EV_DA58, (long long)n, 0, 0);
}

static void build(SfImg *m, const Case *c) {
    unsigned i;

    sf_reset(m);
    for (i = 0; i < NWIN; i++) {
        sf_add(m, WIN[i].lo, WIN[i].len);
    }
    sf_random(m);
    for (i = 0; i < 8; i++) {
        sf_st8(m, SW + i, c->st[i]);
    }
    sf_st32(m, A58, c->flags);
    sf_st32(m, B30, c->b30);
    sf_st8(m, B2D, c->b2d);
    sf_st16(m, PAD, c->pad);
    sf_st8(m, P170, c->p170);
    sf_st8(m, P172, c->p172);
    sf_st8(m, P44E, c->p44e);
    sf_st8(m, P44F, c->p44f);
}

/* ---- the model: the asm over an image, with the doubles ---- */
typedef struct {
    SfImg *m;
    Log *lg;
    const Case *c;
    u32 ps;
    unsigned da;
} Mc;

static s32 mcall(Mc *x, int kind, long long a, long long b, long long c) {
    u8 snap[SNAPSZ];
    Wr w[8];
    unsigned idx = x->lg->n, i;
    int n;
    s32 ret = 0;

    snap_img(x->m, snap);
    ev_add(x->lg, kind, a, b, c, snap);
    if (kind == FTG_CDBUSY) {
        ret = x->c->busy;
    } else if (kind == EV_DA58) {
        ret = x->c->q[x->da < 2 ? x->da : 1];
        x->da++;
    }
    n = writes_after(x->c, idx, &x->ps, w);
    for (i = 0; i < (unsigned)n; i++) {
        apply_img(x->m, &w[i]);
    }
    return ret;
}

static void st1_add(Mc *x, u32 k) {
    SfImg *m = x->m;

    sf_st8(m, SW + 1, (u8)(sf_ld8(m, SW + 1) + k));
}

static s32 model(SfImg *m, const Case *c, Log *lg) {
    Mc x;
    u32 pad, step, fl, v, b, s2, st4, ans;
    s32 r;

    x.m = m;
    x.lg = lg;
    x.c = c;
    x.ps = c->pseed;
    x.da = 0;
    lg->n = 0;
    pad = sf_ld16(m, PAD);
    step = sf_ld8(m, SW + 1);
    if (W(1) ? step >= 6 : step >= 7) {
        return 0;
    }
    switch (step) {
    case 0: {
        u32 early = sf_ld8(m, SW + 1);

        mcall(&x, FTG_53A30, 0, 0, 0);
        mcall(&x, FTG_63F28, W(33) ? 0 : -1, 0, 0);
        mcall(&x, FTG_ENQ6, 0xCD, 0, 0);
        if (!W(2)) {
            sf_st8(m, SW + 5, 0);
        }
        v = W(3) ? early : sf_ld8(m, SW + 1);
        sf_st8(m, SW + 1, (u8)(v + 1));
        return W(32) ? 1 : 0;
    }
    case 1: {
        int nz;
        u32 early, mask = W(6) ? 0x08000000u : 0x04000000u;

        r = mcall(&x, FTG_CDBUSY, 0, 0, 0);
        if (r != 0 && !W(4)) {
            return 0;
        }
        mcall(&x, FTG_ENQ7, 0x16, 0, 0);
        nz = sf_ld8(m, P170) != 0;
        if (W(5)) {
            nz = !nz;
        }
        mcall(&x, FTG_5382C, 0, TXT, nz ? 0x5C : 0x5D);
        fl = sf_ld32(m, A58);
        if (!(fl & mask)) {
            int z;

            mcall(&x, FTG_5382C, 1, TXT, 0x2F);
            z = sf_ld8(m, P172) == 0;
            if (W(8)) {
                z = !z;
            }
            if (z) {
                mcall(&x, FTG_SCRFX, 0, 0x2001C, 0);
            }
            mcall(&x, FTG_SCRFX, 1, 0x20009, 0);
            mcall(&x, FTG_SCRFX, 2, 0x20017, 0);
            if (!W(7)) {
                mcall(&x, FTG_SCRFX, 3, 0x20008, 0);
            }
            mcall(&x, FTG_61840, 0, 0, 0);
        }
        early = sf_ld8(m, SW + 1);
        mcall(&x, FTG_602A4, 0, 1, 0);
        v = W(9) ? early : sf_ld8(m, SW + 1);
        sf_st8(m, SW + 1, (u8)(v + 1));
        return 0;
    }
    case 2: {
        fl = sf_ld32(m, A58);
        if (!(fl & (W(10) ? 0x20000000u : 0x40000000u))) {
            mcall(&x, FTG_60EC0, 0, 0, 0);
            mcall(&x, FTG_602A4, 0, 1, 0);
            return 0;
        }
        ans = fl & (W(11) ? 0xFu : 0xFFu);
        if (ans == 0) {
            mcall(&x, FTG_A008, 0x82, 1, 0);
            st1_add(&x, W(18) ? 2u : 1u);
        } else if (ans == 1) {
            s32 slot = (s8)sf_ld8(m, P172);

            if (slot == 0) {
                mcall(&x, FTG_5382C, W(34) ? 1 : 0, TXT, 0x61);
            } else if (W(12) ? (s8)sf_ld8(m, P44E) < 0 : (s8)sf_ld8(m, P44E) <= 0) {
                mcall(&x, FTG_5382C, 0, TXT, 0x60);
            } else if (W(13) ? sf_ld8(m, P44F) != 0 : sf_ld8(m, P44F) == 0) {
                mcall(&x, FTG_5C218, slot + (W(14) ? 0x81 : 0x80), 0, 0);
                mcall(&x, FTG_5382C, 0, TXT, 0x5E);
                sf_st8(m, P44F, 1);
                sf_st8(m, P170, W(15) ? (u8)slot : sf_ld8(m, P172));
            } else {
                mcall(&x, FTG_5382C, 0, TXT, 0x5F);
                sf_st8(m, P44F, 0);
                sf_st8(m, P170, 0);
            }
            st1_add(&x, W(16) ? 2u : 3u);
        } else if (ans == 2) {
            mcall(&x, FTG_A008, 0x83, 1, 0);
            mcall(&x, FTG_53A30, 0, 0, 0);
            mcall(&x, FTG_63F28, -1, 0, 0);
            mcall(&x, FTG_ENQ6, 0x16, 0, 0);
            st1_add(&x, W(17) ? 3u : 4u);
        }
        mcall(&x, FTG_602A4, 0, 1, 0);
        return 0;
    }
    case 3: {
        int a_path = 0;
        u32 fl_early;

        b = sf_ld8(m, B2D);
        sf_st8(m, SW + 4, (u8)b);
        sf_st8(m, SW + 5, (u8)b);
        if (W(19) ? b > 1 : b != 0) {
            sf_st8(m, SW + 5, (u8)(b + 1));
        }
        st4 = sf_ld8(m, SW + 4);
        s2 = sf_ld8(m, SW + 5);
        if (st4 < (W(20) ? 0xEu : 0xDu)) {
            r = mcall(&x, EV_DA58, (long long)(s2 + (W(21) ? 0x4C1u : 0x4C0u)), 0, 0);
            a_path = r != 0;
        }
        if (a_path) {
            u32 st4b = W(35) ? st4 : sf_ld8(m, SW + 4);

            mcall(&x, FTG_SCRFX, 1, (long long)((st4b + 9) | (W(22) ? 0x10000u : 0x20000u)), 0);
            if ((s32)(s8)sf_ld8(m, P172) == (s32)s2) {
                mcall(&x, FTG_SCRFX, 0, 0x2001C, 0);
            } else {
                mcall(&x, FTG_63F28, 0, 0, 0);
            }
            fl_early = sf_ld32(m, A58);
            mcall(&x, FTG_61840, 0, s2, 0);
        } else {
            sf_st8(m, SW + 5, 0);
            mcall(&x, FTG_SCRFX, 1, 0x20016, 0);
            mcall(&x, FTG_63F28, 0, 0, 0);
            fl_early = sf_ld32(m, A58);
            mcall(&x, FTG_61840, 0, -1, 0);
        }
        v = sf_ld32(m, B30);
        if (v & (W(24) ? 0x80000u : 0x40000u)) {
            mcall(&x, FTG_60248, 0, 0, 0);
        }
        fl = W(25) ? fl_early : sf_ld32(m, A58);
        if (W(23)) {
            pad = sf_ld16(m, PAD);
        }
        if (fl & 0x40000000u) {
            if (sf_ld8(m, SW + 4) == (W(26) ? 0xCu : 0xDu)) {
                mcall(&x, FTG_A008, 0x82, 1, 0);
                st1_add(&x, 2);
            } else {
                r = mcall(&x, EV_DA58, (long long)(s2 + 0x4C0u), 0, 0);
                if (r != 0) {
                    mcall(&x, FTG_A008, 0x82, 1, 0);
                    mcall(&x, FTG_5382C, 0, TXT, (long long)(sf_ld8(m, SW + 4) + (W(28) ? 0xE5u : 0xE4u)));
                    st1_add(&x, 1);
                } else {
                    mcall(&x, FTG_A008, 0x83, 1, 0);
                }
            }
        } else if (pad & (W(27) ? 0x1000u : 0x1008u)) {
            mcall(&x, FTG_A008, 0x83, 1, 0);
            st1_add(&x, 2);
        } else {
            mcall(&x, FTG_60EC0, 0, 0, 0);
        }
        mcall(&x, FTG_602A4, 0, 1, 0);
        return 0;
    }
    case 4:
    case 5:
        fl = sf_ld32(m, A58);
        if (!(fl & (W(29) ? 0x04000000u : 0x08000000u))) {
            sf_st8(m, SW + 1, step == 4 ? 3 : 1);
            if (!W(30)) {
                sf_st8(m, SW + 2, 0);
            }
        }
        mcall(&x, FTG_602A4, 0, 1, 0);
        return 0;
    default: /* 6 */
        r = mcall(&x, FTG_CDBUSY, 0, 0, 0);
        if (W(31) ? r != 0 : r == 0) {
            sf_st32(m, SW, 0);
        }
        return 0;
    }
}

/* ---- the literal rows ---- */
typedef struct {
    u32 off;
    int w;
    u32 v;
} Exp;
typedef struct {
    int kind;
    long long a, b, c;
} XEv;
typedef struct {
    const char *name;
    Case c;
    Exp e[10];
    XEv ev[14];
} Row;

#define X(o, w_, v_) {(o), (w_), (v_)}
#define E(k, a_, b_, c_) {(k), (a_), (b_), (c_)}
#define SC(after_, off_, w_, v_) {(after_), (off_), (w_), (v_)}
/* every row starts from: sub-step 0, the state bytes 0x11 .. 0x88, nothing in the flag words, the pad and the player bytes, an idle CD, the flag queries answering 0 */
#define BASE .st = {0x11, 0, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88}
#define STEP(n) .st[1] = (n)
/* the events */
#define E_ENQ6(n) E(FTG_ENQ6, (n), 0, 0)
#define E_TXT(slot, n) E(FTG_5382C, (slot), TXT, (n))
#define E_FX(slot, v) E(FTG_SCRFX, (slot), (v), 0)
#define E_A008(id) E(FTG_A008, (id), 1, 0)
#define E_62A4 E(FTG_602A4, 0, 1, 0)
#define E_EC0 E(FTG_60EC0, 0, 0, 0)
#define E_BUSY E(FTG_CDBUSY, 0, 0, 0)
#define E_ENQ7 E(FTG_ENQ7, 0x16, 0, 0)
#define E_53A30 E(FTG_53A30, 0, 0, 0)
#define E_63F28(n) E(FTG_63F28, (n), 0, 0)
#define E_DA(n) E(EV_DA58, (n), 0, 0)
#define E_1840(n) E(FTG_61840, 0, (n), 0)
#define E_60248 E(FTG_60248, 0, 0, 0)
/* the start-up block of sub-step 1 after a nonzero player byte +0x170 (text 0x5C) / zero (0x5D), with the flag bit 26 clear and +0x172 zero */
#define S1_FULL(txt) E_BUSY, E_ENQ7, E_TXT(0, txt), E_TXT(1, 0x2F), E_FX(0, 0x2001C), E_FX(1, 0x20009), E_FX(2, 0x20017), E_FX(3, 0x20008), E_1840(0), E_62A4
#define F30 0x40000000u

static const Row rows[] = {
    {"0: close the windows, stop the effects, queue 0xCD, byte +5 = 0, byte +1 = 1", {BASE, STEP(0)}, {X(SW + 1, 1, 1), X(SW + 5, 1, 0)}, {E_53A30, E_63F28(-1), E_ENQ6(0xCD)}},
    {"0: byte +1 is read after the calls (a call writes 0x40 there)", {BASE, STEP(0), .sc = {SC(2, SW + 1, 1, 0x40)}}, {X(SW + 1, 1, 0x41), X(SW + 5, 1, 0)}, {E_53A30, E_63F28(-1), E_ENQ6(0xCD)}},
    {"0: byte +5 is zero after the call (the double does not write it: it is stored after)", {BASE, STEP(0), .sc = {SC(2, SW + 5, 1, 0x99)}}, {X(SW + 1, 1, 1), X(SW + 5, 1, 0)}, {E_53A30, E_63F28(-1), E_ENQ6(0xCD)}},
    {"1: the CD is busy: nothing", {BASE, STEP(1), .busy = 1}, {X(SW + 1, 1, 1)}, {E_BUSY}},
    {"1: the CD is busy (an answer of 0x100): nothing", {BASE, STEP(1), .busy = 0x100}, {X(SW + 1, 1, 1)}, {E_BUSY}},
    {"1: idle, +0x170 = 0, no window: text 0x5D, the whole start-up, +1 = 2", {BASE, STEP(1)}, {X(SW + 1, 1, 2)}, {S1_FULL(0x5D)}},
    {"1: +0x170 = 5: text 0x5C", {BASE, STEP(1), .p170 = 5}, {X(SW + 1, 1, 2)}, {S1_FULL(0x5C)}},
    {"1: +0x170 = 0x80: text 0x5C", {BASE, STEP(1), .p170 = 0x80}, {X(SW + 1, 1, 2)}, {S1_FULL(0x5C)}},
    {"1: +0x172 = 3: no effect in slot 0", {BASE, STEP(1), .p172 = 3},
     {X(SW + 1, 1, 2)}, {E_BUSY, E_ENQ7, E_TXT(0, 0x5D), E_TXT(1, 0x2F), E_FX(1, 0x20009), E_FX(2, 0x20017), E_FX(3, 0x20008), E_1840(0), E_62A4}},
    {"1: flag bit 26 set: only the first text, then the call", {BASE, STEP(1), .flags = 0x04000000u}, {X(SW + 1, 1, 2)}, {E_BUSY, E_ENQ7, E_TXT(0, 0x5D), E_62A4}},
    {"1: flag bit 27 only: the start-up runs", {BASE, STEP(1), .flags = 0x08000000u}, {X(SW + 1, 1, 2)}, {S1_FULL(0x5D)}},
    {"1: the flag word is read after the first text (the double sets bit 26)", {BASE, STEP(1), .sc = {SC(2, A58, 4, 0x04000000u)}}, {X(SW + 1, 1, 2), X(A58, 4, 0x04000000u)}, {E_BUSY, E_ENQ7, E_TXT(0, 0x5D), E_62A4}},
    {"1: +0x172 is read after the second text (the double sets 7)", {BASE, STEP(1), .sc = {SC(3, P172, 1, 7)}}, {X(SW + 1, 1, 2), X(P172, 1, 7)},
     {E_BUSY, E_ENQ7, E_TXT(0, 0x5D), E_TXT(1, 0x2F), E_FX(1, 0x20009), E_FX(2, 0x20017), E_FX(3, 0x20008), E_1840(0), E_62A4}},
    {"1: byte +1 is read after Start_buster_bars_blend (a call writes 0x20 there)", {BASE, STEP(1), .sc = {SC(9, SW + 1, 1, 0x20)}}, {X(SW + 1, 1, 0x21)}, {S1_FULL(0x5D)}},
    {"2: no answer: Start_choice_cycle, then the call", {BASE, STEP(2)}, {X(SW + 1, 1, 2)}, {E_EC0, E_62A4}},
    {"2: bit 29 only: no answer", {BASE, STEP(2), .flags = 0x20000000u}, {X(SW + 1, 1, 2)}, {E_EC0, E_62A4}},
    {"2: low bits without bit 30: no answer", {BASE, STEP(2), .flags = 0x00000001u}, {X(SW + 1, 1, 2)}, {E_EC0, E_62A4}},
    {"2: answer 0: sound 0x82, +1 = 3", {BASE, STEP(2), .flags = F30}, {X(SW + 1, 1, 3)}, {E_A008(0x82), E_62A4}},
    {"2: answer 0 with other high bits", {BASE, STEP(2), .flags = F30 | 0x0A00FF00u}, {X(SW + 1, 1, 3)}, {E_A008(0x82), E_62A4}},
    {"2: byte +1 read after the sound (a call writes 0x50)", {BASE, STEP(2), .flags = F30, .sc = {SC(0, SW + 1, 1, 0x50)}}, {X(SW + 1, 1, 0x51)}, {E_A008(0x82), E_62A4}},
    {"2: answer 0xFF: nothing but the call", {BASE, STEP(2), .flags = F30 | 0xFF}, {X(SW + 1, 1, 2)}, {E_62A4}},
    {"2: answer 0x12: nothing but the call (the low byte, not the low nibble)", {BASE, STEP(2), .flags = F30 | 0x12}, {X(SW + 1, 1, 2)}, {E_62A4}},
    {"2: answer 3: nothing but the call", {BASE, STEP(2), .flags = F30 | 3}, {X(SW + 1, 1, 2)}, {E_62A4}},
    {"2: answer 2: sound 0x83, close, stop, queue 0x16, +1 = 6", {BASE, STEP(2), .flags = F30 | 2}, {X(SW + 1, 1, 6)}, {E_A008(0x83), E_53A30, E_63F28(-1), E_ENQ6(0x16), E_62A4}},
    {"2: answer 2: byte +1 read after the calls (a call writes 0x30)", {BASE, STEP(2), .flags = F30 | 2, .sc = {SC(3, SW + 1, 1, 0x30)}}, {X(SW + 1, 1, 0x34)},
     {E_A008(0x83), E_53A30, E_63F28(-1), E_ENQ6(0x16), E_62A4}},
    {"2: answer 1, +0x172 = 0: text 0x61, +1 = 5", {BASE, STEP(2), .flags = F30 | 1}, {X(SW + 1, 1, 5)}, {E_TXT(0, 0x61), E_62A4}},
    {"2: answer 1, +0x172 = 4, +0x44E = 0: text 0x60", {BASE, STEP(2), .flags = F30 | 1, .p172 = 4}, {X(SW + 1, 1, 5)}, {E_TXT(0, 0x60), E_62A4}},
    {"2: answer 1, +0x44E = -1: text 0x60", {BASE, STEP(2), .flags = F30 | 1, .p172 = 4, .p44e = 0xFF}, {X(SW + 1, 1, 5)}, {E_TXT(0, 0x60), E_62A4}},
    {"2: answer 1, +0x44E = 0x80: text 0x60 (signed)", {BASE, STEP(2), .flags = F30 | 1, .p172 = 4, .p44e = 0x80}, {X(SW + 1, 1, 5)}, {E_TXT(0, 0x60), E_62A4}},
    {"2: answer 1, +0x44E = 1, +0x44F = 0: effect sum 0x84, text 0x5E, +0x44F = 1, +0x170 = 4",
     {BASE, STEP(2), .flags = F30 | 1, .p172 = 4, .p44e = 1}, {X(SW + 1, 1, 5), X(P44F, 1, 1), X(P170, 1, 4)}, {E(FTG_5C218, 0x84, 0, 0), E_TXT(0, 0x5E), E_62A4}},
    {"2: answer 1, +0x172 = -4: the sum 0x7C, +0x170 = 0xFC",
     {BASE, STEP(2), .flags = F30 | 1, .p172 = 0xFC, .p44e = 0x7F}, {X(SW + 1, 1, 5), X(P44F, 1, 1), X(P170, 1, 0xFC)}, {E(FTG_5C218, 0x7C, 0, 0), E_TXT(0, 0x5E), E_62A4}},
    {"2: answer 1, +0x172 = 0x7F: the sum 0xFF", {BASE, STEP(2), .flags = F30 | 1, .p172 = 0x7F, .p44e = 1}, {X(SW + 1, 1, 5), X(P44F, 1, 1), X(P170, 1, 0x7F)},
     {E(FTG_5C218, 0xFF, 0, 0), E_TXT(0, 0x5E), E_62A4}},
    {"2: answer 1: +0x170 = +0x172 is read after the calls (the text call writes 9 to +0x172)",
     {BASE, STEP(2), .flags = F30 | 1, .p172 = 4, .p44e = 1, .sc = {SC(1, P172, 1, 9)}}, {X(SW + 1, 1, 5), X(P44F, 1, 1), X(P170, 1, 9), X(P172, 1, 9)}, {E(FTG_5C218, 0x84, 0, 0), E_TXT(0, 0x5E), E_62A4}},
    {"2: answer 1, +0x44F = 7: text 0x5F, +0x44F = 0, +0x170 = 0", {BASE, STEP(2), .flags = F30 | 1, .p172 = 4, .p44e = 1, .p44f = 7, .p170 = 4},
     {X(SW + 1, 1, 5), X(P44F, 1, 0), X(P170, 1, 0)}, {E_TXT(0, 0x5F), E_62A4}},
    {"2: answer 1: +0x44E read after nothing (a text writes it, but it was read first)", {BASE, STEP(2), .flags = F30 | 1, .p172 = 4, .p44e = 0, .sc = {SC(0, P44E, 1, 5)}},
     {X(SW + 1, 1, 5), X(P44E, 1, 5)}, {E_TXT(0, 0x60), E_62A4}},
    {"3: choice 0, the flag query answers 0: byte +5 = 0, effect 0x20016, stop 0, Start_load_bar_targets(-1), then Start_choice_cycle",
     {BASE, STEP(3)}, {X(SW + 4, 1, 0), X(SW + 5, 1, 0)}, {E_DA(0x4C0), E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_EC0, E_62A4}},
    {"3: choice 0, the flag query answers 1, +0x172 = 0: effect 0x20009, 0x2001C, Start_load_bar_targets(0)",
     {BASE, STEP(3), .q = {1, 0}}, {X(SW + 4, 1, 0), X(SW + 5, 1, 0)}, {E_DA(0x4C0), E_FX(1, 0x20009), E_FX(0, 0x2001C), E_1840(0), E_EC0, E_62A4}},
    {"3: choice 5 (+5 = 6), +0x172 = 0: the queries use 0x4C6, effect 0x2000E, stop 0, Start_load_bar_targets(6)",
     {BASE, STEP(3), .b2d = 5, .q = {1, 0}}, {X(SW + 4, 1, 5), X(SW + 5, 1, 6)}, {E_DA(0x4C6), E_FX(1, 0x2000E), E_63F28(0), E_1840(6), E_EC0, E_62A4}},
    {"3: choice 5, +0x172 = 6: effect 0x2001C",
     {BASE, STEP(3), .b2d = 5, .p172 = 6, .q = {1, 0}}, {X(SW + 4, 1, 5), X(SW + 5, 1, 6)}, {E_DA(0x4C6), E_FX(1, 0x2000E), E_FX(0, 0x2001C), E_1840(6), E_EC0, E_62A4}},
    {"3: choice 5, +0x172 = 5 (the choice, not the position): stop 0",
     {BASE, STEP(3), .b2d = 5, .p172 = 5, .q = {1, 0}}, {X(SW + 4, 1, 5), X(SW + 5, 1, 6)}, {E_DA(0x4C6), E_FX(1, 0x2000E), E_63F28(0), E_1840(6), E_EC0, E_62A4}},
    {"3: choice 1 (+5 = 2), +0x172 = 2: effect 0x2001C", {BASE, STEP(3), .b2d = 1, .p172 = 2, .q = {1, 0}}, {X(SW + 4, 1, 1), X(SW + 5, 1, 2)},
     {E_DA(0x4C2), E_FX(1, 0x2000A), E_FX(0, 0x2001C), E_1840(2), E_EC0, E_62A4}},
    {"3: choice 12 (the last below 0xD): +5 = 13, effect 0x20015", {BASE, STEP(3), .b2d = 12, .q = {1, 0}}, {X(SW + 4, 1, 12), X(SW + 5, 1, 13)},
     {E_DA(0x4CD), E_FX(1, 0x20015), E_63F28(0), E_1840(13), E_EC0, E_62A4}},
    {"3: choice 13 is not below 13: no query, byte +5 = 0, window answer, sound 0x82, +1 = 5",
     {BASE, STEP(3), .b2d = 13, .flags = F30}, {X(SW + 4, 1, 13), X(SW + 5, 1, 0), X(SW + 1, 1, 5)}, {E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_A008(0x82), E_62A4}},
    {"3: choice 0xFF: +5 stored as 0 (0x100 truncated), then 0", {BASE, STEP(3), .b2d = 0xFF}, {X(SW + 4, 1, 0xFF), X(SW + 5, 1, 0)}, {E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_EC0, E_62A4}},
    {"3: choice 1 (the lowest nonzero): +5 = 2", {BASE, STEP(3), .b2d = 1, .q = {0, 0}}, {X(SW + 4, 1, 1), X(SW + 5, 1, 0)}, {E_DA(0x4C2), E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_EC0, E_62A4}},
    {"3: byte +4 is read after the query (it writes 3): effect 0x2000C", {BASE, STEP(3), .b2d = 5, .q = {1, 0}, .sc = {SC(0, SW + 4, 1, 3)}},
     {X(SW + 4, 1, 3), X(SW + 5, 1, 6)}, {E_DA(0x4C6), E_FX(1, 0x2000C), E_63F28(0), E_1840(6), E_EC0, E_62A4}},
    {"3: the pad word of the choices has bit 18: Start_buster_bars_begin_blend runs", {BASE, STEP(3), .b30 = 0x40000}, {X(SW + 4, 1, 0), X(SW + 5, 1, 0)}, {E_DA(0x4C0), E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_60248, E_EC0, E_62A4}},
    {"3: bit 19 only: it does not", {BASE, STEP(3), .b30 = 0x80000}, {X(SW + 4, 1, 0), X(SW + 5, 1, 0)}, {E_DA(0x4C0), E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_EC0, E_62A4}},
    {"3: Moji_choice_word is read after Start_load_bar_targets (it writes bit 18)", {BASE, STEP(3), .sc = {SC(3, B30, 4, 0x40000)}}, {X(B30, 4, 0x40000), X(SW + 4, 1, 0), X(SW + 5, 1, 0)},
     {E_DA(0x4C0), E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_60248, E_EC0, E_62A4}},
    {"3: window answer, choice 5, the query answers 1 twice: sound 0x82, text 0xE9, +1 = 4",
     {BASE, STEP(3), .b2d = 5, .flags = F30, .q = {1, 1}}, {X(SW + 4, 1, 5), X(SW + 5, 1, 6), X(SW + 1, 1, 4)},
     {E_DA(0x4C6), E_FX(1, 0x2000E), E_63F28(0), E_1840(6), E_DA(0x4C6), E_A008(0x82), E_TXT(0, 0xE9), E_62A4}},
    {"3: window answer, choice 5, the second query answers 0: sound 0x83, +1 stays 3",
     {BASE, STEP(3), .b2d = 5, .flags = F30, .q = {1, 0}}, {X(SW + 4, 1, 5), X(SW + 5, 1, 6)},
     {E_DA(0x4C6), E_FX(1, 0x2000E), E_63F28(0), E_1840(6), E_DA(0x4C6), E_A008(0x83), E_62A4}},
    {"3: window answer, the text index reads +4 after the sound (it writes 7): text 0xEB",
     {BASE, STEP(3), .b2d = 5, .flags = F30, .q = {1, 1}, .sc = {SC(5, SW + 4, 1, 7)}}, {X(SW + 4, 1, 7), X(SW + 5, 1, 6), X(SW + 1, 1, 4)},
     {E_DA(0x4C6), E_FX(1, 0x2000E), E_63F28(0), E_1840(6), E_DA(0x4C6), E_A008(0x82), E_TXT(0, 0xEB), E_62A4}},
    {"3: window answer, choice 0xD stays (no second query): +1 = 5", {BASE, STEP(3), .b2d = 0xD, .flags = F30 | 0x20}, {X(SW + 4, 1, 0xD), X(SW + 5, 1, 0), X(SW + 1, 1, 5)},
     {E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_A008(0x82), E_62A4}},
    {"3: D_80098A58 is read after Start_load_bar_targets (it writes bit 30): the window path", {BASE, STEP(3), .b2d = 0xD, .sc = {SC(2, A58, 4, F30)}},
     {X(SW + 4, 1, 0xD), X(SW + 5, 1, 0), X(SW + 1, 1, 5), X(A58, 4, F30)}, {E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_A008(0x82), E_62A4}},
    {"3: no window, pad 8: sound 0x83, +1 = 5", {BASE, STEP(3), .pad = 8}, {X(SW + 1, 1, 5), X(SW + 4, 1, 0), X(SW + 5, 1, 0)}, {E_DA(0x4C0), E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_A008(0x83), E_62A4}},
    {"3: no window, pad 0x1000: the same", {BASE, STEP(3), .pad = 0x1000}, {X(SW + 1, 1, 5), X(SW + 4, 1, 0), X(SW + 5, 1, 0)}, {E_DA(0x4C0), E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_A008(0x83), E_62A4}},
    {"3: no window, pad 0x0001: Start_choice_cycle", {BASE, STEP(3), .pad = 1}, {X(SW + 4, 1, 0), X(SW + 5, 1, 0)}, {E_DA(0x4C0), E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_EC0, E_62A4}},
    {"3: the pad is read at the entry (a call clears it): pad 8 still counts", {BASE, STEP(3), .pad = 8, .sc = {SC(0, PAD, 2, 0)}}, {X(SW + 1, 1, 5), X(PAD, 2, 0), X(SW + 4, 1, 0), X(SW + 5, 1, 0)},
     {E_DA(0x4C0), E(FTG_SCRFX, 1, 0x20016, 0), E_63F28(0), E_1840(-1), E_A008(0x83), E_62A4}},
    {"4: bit 27 clear: +1 = 3, +2 = 0", {BASE, STEP(4)}, {X(SW + 1, 1, 3), X(SW + 2, 1, 0)}, {E_62A4}},
    {"4: bit 27 set: only the call", {BASE, STEP(4), .flags = 0x08000000u}, {}, {E_62A4}},
    {"4: bit 26 only: +1 = 3", {BASE, STEP(4), .flags = 0x04000000u}, {X(SW + 1, 1, 3), X(SW + 2, 1, 0)}, {E_62A4}},
    {"5: bit 27 clear: +1 = 1, +2 = 0", {BASE, STEP(5)}, {X(SW + 1, 1, 1), X(SW + 2, 1, 0)}, {E_62A4}},
    {"5: bit 27 set: only the call", {BASE, STEP(5), .flags = 0x08000000u}, {}, {E_62A4}},
    {"6: the CD is busy: nothing", {BASE, STEP(6), .busy = 1}, {}, {E_BUSY}},
    {"6: the CD is idle: the word at the state is cleared", {BASE, STEP(6)}, {X(SW, 4, 0)}, {E_BUSY}},
    {"7: nothing", {BASE, STEP(7)}, {}, {}},
    {"0x80: nothing (negative)", {BASE, STEP(0x80)}, {}, {}},
    {"0xFF: nothing", {BASE, STEP(0xFF)}, {}, {}},
};

/* how many literal rows the image `m` (a model's), its events and its answer differ from; `pre` is the case's pre-image */
static unsigned check_row(const Row *r, SfImg *m, SfImg *pre, const Log *lg, s32 ret, const char *what) {
    unsigned before = fx_fail, i, k, nev = 0;
    static u8 cov[SF_BUF];

    memset(cov, 0, sizeof(cov));
    RK(ret == 0);
    for (i = 0; i < 10 && r->e[i].w != 0; i++) {
        u32 v = r->e[i].w == 1 ? sf_ld8(m, r->e[i].off) : r->e[i].w == 2 ? sf_ld16(m, r->e[i].off) : sf_ld32(m, r->e[i].off);
        u32 j;

        if (!g_wrong && v != r->e[i].v) {
            fprintf(stderr, "  at 0x%X (%d bytes): got 0x%X, wanted 0x%X\n", (unsigned)r->e[i].off, r->e[i].w, v, r->e[i].v);
        }
        RK(v == r->e[i].v);
        for (j = 0; j < (u32)r->e[i].w; j++) {
            u8 *p = sf_p(m, r->e[i].off + j);

            if (p != NULL) {
                cov[p - m->buf] = 1;
            }
        }
    }
    for (i = 0; i < m->used; i++) { /* every byte not named above is as it was, unless a double wrote it */
        if (!cov[i]) {
            RK(m->buf[i] == pre->buf[i]);
        }
    }
    while (nev < 14 && r->ev[nev].kind != 0) {
        nev++;
    }
    RK(lg->n == nev);
    for (k = 0; k < nev && k < lg->n; k++) {
        if (!g_wrong && (lg->e[k].kind != r->ev[k].kind || lg->e[k].a != r->ev[k].a || lg->e[k].b != r->ev[k].b || lg->e[k].c != r->ev[k].c)) {
            fprintf(stderr, "  event %u: got kind %d (%lld, %lld, %lld), wanted kind %d (%lld, %lld, %lld)\n", k, lg->e[k].kind, lg->e[k].a, lg->e[k].b, lg->e[k].c, r->ev[k].kind, r->ev[k].a,
                    r->ev[k].b, r->ev[k].c);
        }
        RK(lg->e[k].kind == r->ev[k].kind);
        RK(lg->e[k].a == r->ev[k].a);
        RK(lg->e[k].b == r->ev[k].b);
        RK(lg->e[k].c == r->ev[k].c);
    }
    return fx_fail - before;
}

/* the paths the seeded cases reach: the sub-steps and the arms of the callees' arguments */
enum {
    N_STEP = 8, /* 0..6, other */
    N_BUSY1 = 8, N_BUSY0, N_T5C, N_T5D, N_T60, N_T61, N_T5E, N_T5F, N_TE4, N_FX0, N_FX3, N_FX16, N_FXA, N_A82, N_A83, N_1840M, N_1840P, N_60248, N_60EC0, N_5C218, N_DA, N_PERT, N_ANSDEF, N_NN
};
static unsigned c_seen[N_NN];

static void count_paths(const Log *lg, const Case *c) {
    unsigned i;

    c_seen[c->st[1] < 7 ? c->st[1] : 7]++;
    c_seen[N_PERT] += (unsigned)c->pert;
    if (c->st[1] == 2 && (c->flags & 0x40000000u) && (c->flags & 0xFFu) > 2) {
        c_seen[N_ANSDEF]++;
    }
    for (i = 0; i < lg->n; i++) {
        const Ev *e = &lg->e[i];

        switch (e->kind) {
        case FTG_CDBUSY: c_seen[c->busy != 0 ? N_BUSY1 : N_BUSY0]++; break;
        case FTG_5382C:
            c_seen[e->c == 0x5C ? N_T5C : e->c == 0x5D ? N_T5D : e->c == 0x60 ? N_T60 : e->c == 0x61 ? N_T61 : e->c == 0x5E ? N_T5E : e->c == 0x5F ? N_T5F : e->c >= 0xE4 ? N_TE4 : N_NN - 1]++;
            break;
        case FTG_SCRFX:
            c_seen[e->b == 0x2001C ? N_FX0 : e->b == 0x20008 ? N_FX3 : e->b == 0x20016 ? N_FX16 : (e->b & ~0xFFLL) == 0x20000 ? N_FXA : N_NN - 1]++;
            break;
        case FTG_A008: c_seen[e->a == 0x82 ? N_A82 : N_A83]++; break;
        case FTG_61840: c_seen[e->b == -1 ? N_1840M : N_1840P]++; break;
        case FTG_60248: c_seen[N_60248]++; break;
        case FTG_60EC0: c_seen[N_60EC0]++; break;
        case FTG_5C218: c_seen[N_5C218]++; break;
        case EV_DA58: c_seen[N_DA]++; break;
        default: break;
        }
    }
}

/* the reasons a run can fail the comparison with the model (bits of run_cmp's result) */
enum { BAD_RAM = 1, BAD_HOOK = 2, BAD_RET = 4, BAD_NEV = 8, BAD_EV = 16, BAD_SNAP = 32, BAD_OUT = 64 };

/* One run of the C over the case's pre-image against the model: with `report` set each comparison is a counted check (a failure fails the test); without, the failing
 * comparisons only come back as a mask (the controls expect some). */
static unsigned run_cmp(const Case *c, const char *what, int report) {
    SfImg pre, want;
    Log mlog;
    s32 mret, cret;
    u32 d;
    unsigned i, bad = 0;

#define CK(bit, cond)                 \
    do {                              \
        if (report) {                 \
            FT_CHECK(cond);           \
        }                             \
        if (!(cond)) {                \
            bad |= (bit);             \
        }                             \
    } while (0)
    build(&pre, c);
    want = pre;
    g_wrong = 0;
    mret = model(&want, c, &mlog);
    sf_to_ram(&pre);
    g_log.n = 0;
    g_case = c;
    g_ps = c->pseed;
    g_da = 0;
    g_out_bad = 0;
    g_hook_bad = 0;
    cret = Start_down_menu_step((u32 *)(ps1ram + SW));
    d = sf_diff(&want);
    if (d != 0 && report) {
        fprintf(stderr, "Start_down_menu_step: %s: %s differs at 0x%X\n", what, d > PS1_RAM_SIZE ? "the scratchpad" : "ps1ram", d > PS1_RAM_SIZE ? d - 1 - PS1_RAM_SIZE : d - 1);
    }
    CK(BAD_RAM, d == 0);
    CK(BAD_HOOK, g_hook_bad == 0);
    CK(BAD_OUT, g_out_bad == 0); /* at every call, RAM outside the windows and the scratchpad were as at entry */
    CK(BAD_RET, cret == mret);
    CK(BAD_NEV, g_log.n == mlog.n);
    if (g_log.n == mlog.n) {
        for (i = 0; i < mlog.n; i++) {
            CK(BAD_EV, g_log.e[i].kind == mlog.e[i].kind && g_log.e[i].a == mlog.e[i].a && g_log.e[i].b == mlog.e[i].b && g_log.e[i].c == mlog.e[i].c);
            CK(BAD_SNAP, memcmp(g_log.e[i].snap, mlog.e[i].snap, SNAPSZ) == 0); /* the bytes of every window at the call */
        }
    }
#undef CK
    if (report) {
        count_paths(&mlog, c);
    }
    g_hook_bad = 0;
    return bad;
}
static void run_case(const Case *c, const char *what) {
    run_cmp(c, what, 1);
}

/* The transient-change controls (finding 1 of the userpath37 r1 review): a caller that changes one byte a callee reads, for the length of the call only, and puts it back leaves the same final
 * image. The control does that from the double (g_tr: XOR 0x5A at the call's entry and again after it) on the path of a real caller, and the run against the model must fail on exactly the
 * kind of record that catches it: the call's window snapshot for a byte inside a window (the state record's tail +0x12 .. +0x36 among them: Start_buster_bars_begin_blend and Start_buster_bars_blend read it), the
 * call-time sweep for a byte outside (the player table Start_load_bar_targets reads, a text-engine byte, the scratchpad), the final image still equal. */
static void transient_controls(void) {
    static const struct {
        const char *name;
        Case c;
        int kind;
        u32 off;
        unsigned want; /* the bit the run must show (and the final image must stay equal: no BAD_RAM) */
    } T[] = {
        {"Start_buster_bars_begin_blend, state +0x12 (its first source byte)", {BASE, STEP(3), .b30 = 0x40000}, FTG_60248, SW + 0x12, BAD_SNAP},
        {"Start_buster_bars_begin_blend, state +0x35 (its last source byte)", {BASE, STEP(3), .b30 = 0x40000}, FTG_60248, SW + 0x35, BAD_SNAP},
        {"Start_buster_bars_begin_blend, state +6 (the byte it writes)", {BASE, STEP(3), .b30 = 0x40000}, FTG_60248, SW + 6, BAD_SNAP},
        {"Start_buster_bars_blend, state +0x20", {BASE, STEP(3)}, FTG_602A4, SW + 0x20, BAD_SNAP},
        {"Start_buster_bars_blend, state +0x36 (read by its second branch)", {BASE, STEP(3)}, FTG_602A4, SW + 0x36, BAD_SNAP},
        {"Start_buster_bars_blend, state +5", {BASE, STEP(4)}, FTG_602A4, SW + 5, BAD_SNAP},
        {"Start_choice_cycle, the pad halfword", {BASE, STEP(2)}, FTG_60EC0, PAD, BAD_SNAP},
        {"Start_load_bar_targets, the player table byte it reads (slot 0: Player_work + 0x4F4)", {BASE, STEP(3), .b2d = 0, .q = {1, 0}}, FTG_61840, 0x000B51B0u + 0x4F4u, BAD_OUT},
        {"Moji_start_slot_message, a byte outside the windows", {BASE, STEP(1)}, FTG_5382C, 0x00120000u, BAD_OUT},
        {"Screen_fx_start, a byte outside the windows", {BASE, STEP(1)}, FTG_SCRFX, 0x00130001u, BAD_OUT},
        {"Sound_queue_command, a byte outside the windows", {BASE, STEP(2), .flags = F30}, FTG_A008, 0x00140002u, BAD_OUT},
    };
    unsigned i;

    for (i = 0; i < sizeof(T) / sizeof(T[0]); i++) {
        unsigned bad;

        g_tr.on = 1;
        g_tr.kind = T[i].kind;
        g_tr.off = T[i].off;
        bad = run_cmp(&T[i].c, T[i].name, 0);
        g_tr.on = 0;
        if ((bad & T[i].want) == 0 || (bad & BAD_RAM) != 0) {
            fprintf(stderr, "Start_down_menu_step: transient control %u (%s): mask 0x%X, wanted 0x%X without the final image differing\n", i, T[i].name, bad, T[i].want);
        }
        FT_CHECK((bad & T[i].want) != 0);
        FT_CHECK((bad & BAD_RAM) == 0);
    }
    /* and with no transient change the same cases pass */
    for (i = 0; i < sizeof(T) / sizeof(T[0]); i++) {
        FT_CHECK(run_cmp(&T[i].c, T[i].name, 0) == 0);
    }
}

/* The scratchpad control: the C run with a double that writes one scratchpad byte must fail the whole-image compare at exactly that byte. */
static void scratch_write_control(void) {
    SfImg pre, want;
    Log mlog;
    Case c = {BASE, .st[1] = 0};
    u32 d;

    build(&pre, &c);
    want = pre;
    g_wrong = 0;
    model(&want, &c, &mlog);
    sf_to_ram(&pre);
    g_log.n = 0;
    g_case = &c;
    g_ps = 0;
    g_da = 0;
    g_inject_sp = 1;
    Start_down_menu_step((u32 *)(ps1ram + SW));
    g_inject_sp = 0;
    FT_CHECK(g_out_bad != 0); /* the call-time sweep saw the scratchpad write too */
    g_out_bad = 0;
    d = sf_diff(&want);
    FT_CHECK(d == PS1_RAM_SIZE + INJECT_SP + 1u);
}

void functest_Start_down_menu_step(void) {
    static u8 ram_save[PS1_RAM_SIZE], sp_save[PS1_SCRATCH_SIZE];
    FtGenHook *old_gen = ft_gen_hook;
    FtFlagQuery *old_flag = ft_hook_Sce_flag_test;
    Case c;
    unsigned i, w, flawed, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));

    {
        unsigned sum = 0;

        for (i = 0; i < NWIN; i++) {
            sum += WIN[i].len;
        }
        FT_CHECK(sum == SNAPSZ);
    }
    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(sp_save, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        g_scratch[i] = (u8)(i * 29u + 5u); /* a pattern, not zeros: a store of zero into the scratchpad shows */
    }
    sf_snapshot();
    ft_gen_hook = h_gen;
    ft_hook_Sce_flag_test = h_da58;

    /* (1) the literal rows against the model, and C == model on each */
    for (i = 0; i < nrows; i++) {
        SfImg pre, m;
        Log lg;
        const char *what = rows[i].name;
        s32 ret;

        build(&pre, &rows[i].c);
        m = pre;
        g_wrong = 0;
        ret = model(&m, &rows[i].c, &lg);
        if (check_row(&rows[i], &m, &pre, &lg, ret, what) != 0) {
            fprintf(stderr, "Start_down_menu_step: literal row %u (%s) fails\n", i, what);
        }
        FT_CHECK(fx_fail == 0);
        run_case(&rows[i].c, what);
    }
    scratch_write_control();
    transient_controls();

    /* the flawed models: each must be rejected by at least one literal row */
    for (w = 1; w <= 35; w++) {
        flawed = 0;
        for (i = 0; i < nrows; i++) {
            SfImg pre, m;
            Log lg;
            s32 ret;

            build(&pre, &rows[i].c);
            m = pre;
            g_wrong = (int)w;
            sf_quiet = 1;
            ret = model(&m, &rows[i].c, &lg);
            sf_quiet = 0;
            if (check_row(&rows[i], &m, &pre, &lg, ret, rows[i].name) != 0) {
                flawed++;
            }
        }
        g_wrong = 0;
        if (flawed == 0) {
            fprintf(stderr, "Start_down_menu_step: flawed model %u was not rejected by any literal row\n", w);
        }
        FT_CHECK(flawed > 0);
    }
    fx_fail = 0;
    memset(c_seen, 0, sizeof(c_seen));

    /* (3) seeded random cases */
    memset(&c, 0, sizeof(c));
    for (i = 0; i < 12000; i++) {
        static const u16 pads[] = {0, 8, 0x1000, 0x1008, 1, 0x8000};
        static const u8 st1[] = {0, 1, 2, 3, 4, 5, 6, 7, 0x80, 0xFF};
        unsigned k;

        memset(&c, 0, sizeof(c));
        for (k = 0; k < 8; k++) {
            c.st[k] = (u8)sf_rng();
        }
        c.st[1] = sf_rng() % 10u == 0 ? st1[sf_rng() % 10u] : (u8)(sf_rng() % 7u);
        c.flags = (sf_rng() % 4u != 0 ? F30 : 0) | (sf_rng() & 1u ? 0x08000000u : 0) | (sf_rng() & 1u ? 0x04000000u : 0) | (sf_rng() % 3u ? sf_rng() % 4u : sf_rng() & 0xFFu) | ((sf_rng() & 3u) ? 0 : sf_rng() & 0xFF00u);
        c.b30 = (sf_rng() & 1u ? 0x40000u : 0) | (sf_rng() & 1u ? 0x80000u : 0) | (sf_rng() & 0xFFu);
        c.b2d = sf_rng() % 4u ? (u8)(sf_rng() % 16u) : (u8)sf_rng();
        c.pad = sf_rng() % 3u ? pads[sf_rng() % 6u] : (u16)sf_rng();
        c.p170 = sf_rng() % 3u ? (u8)(sf_rng() % 3u) : (u8)sf_rng();
        c.p172 = sf_rng() % 4u == 0 ? 0 : sf_rng() % 3u ? (u8)(sf_rng() % 8u) : (u8)sf_rng();
        c.p44e = sf_rng() % 3u ? (u8)(sf_rng() % 3u) : (u8)sf_rng();
        c.p44f = sf_rng() % 3u ? (u8)(sf_rng() % 2u) : (u8)sf_rng();
        if (i % 8u == 0) { /* the answer-1 arms of sub-step 2 */
            c.st[1] = 2;
            c.flags = (c.flags & ~0xFFu) | F30 | 1u;
            c.p172 = (u8)(1u + sf_rng() % 7u);
            c.p44e = (u8)(1u + sf_rng() % 100u);
            c.p44f = sf_rng() % 2u ? 0 : (u8)(1u + sf_rng() % 3u);
        }
        c.busy = sf_rng() % 2u ? 0 : (s32)(sf_rng() % 3u ? 1 : sf_rng());
        c.q[0] = sf_rng() % 2u ? 0 : (s32)(sf_rng() % 3u ? 1 : sf_rng());
        c.q[1] = sf_rng() % 2u ? 0 : (s32)(sf_rng() % 3u ? 1 : sf_rng());
        c.pseed = sf_rng();
        c.pert = (int)(sf_rng() % 2u);
        {
            Case *cp = &c;

            if (cp->pert && sf_rng() % 4u == 0) { /* a scripted write too */
                cp->sc[0].after = (int)(sf_rng() % 6u);
                cp->sc[0].off = SW + 1;
                cp->sc[0].w = 1;
                cp->sc[0].v = sf_rng() % 8u;
            }
        }
        run_case(&c, "seeded");
    }
    if (getenv("FT_COUNTS") != NULL) {
        fprintf(stderr, "Start_down_menu_step paths:");
        for (i = 0; i < N_NN; i++) {
            fprintf(stderr, " %u", c_seen[i]);
        }
        fprintf(stderr, "\n");
    }
    for (i = 0; i < N_NN - 1; i++) {
        FT_CHECK(c_seen[i] > (i < 7 ? 300u : 40u));
    }
    ft_gen_hook = old_gen;
    ft_hook_Sce_flag_test = old_flag;
    /* Restore RAM and scratchpad from the entry snapshots. */
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch, sp_save, PS1_SCRATCH_SIZE);
}
