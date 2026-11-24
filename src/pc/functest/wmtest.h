/* DATA-OK: test harness, not game data. The hex literals are scratchpad offsets, sentinel patterns and addresses of synthetic data. */
/* The shared harness of the equivalence tests of the wall-move functions `Map_wall_resolve_yz`, `Map_wall_resolve_xy`, `Map_wall_resolve_diagonal` and `Map_wall_resolve_corner` (src/pc/functest/
 * func_8004*.c, Map_wall_resolve_corner.c): callees of Map_edge_move that move a position record (halfwords x y z) against the contact edges the scratchpad holds. They run for
 * real on their production callees (the probes Map_wall_probe_side_x, Map_wall_probe_side_z, Map_wall_probe_side_y and the contact setters Map_record_move_x, Map_record_move_z, Map_record_move_y are C);
 * none of them calls the asm functions Map_edge_move or Map_edge_move_nearer.
 *
 * The memory they touch is one image of WM_IMG_LEN bytes: the position area in `ps1ram` (0x50 bytes around two position records, arg0 at WM_A0 and arg1 at WM_A1,
 * guard bytes between) and the scratchpad window 0xB0..0x11F (the working position S+0xC0, the contact flags S+0xD0/0xD2/0xD4, the edges S+0xF0..0xFC, the contact byte
 * S+0xFF and the words S+0x100..0x112 the setters clear and store). The initial snapshot is a sentinel fill plus the inputs; the expected image of a literal row is that
 * snapshot plus the changes the row lists (every other byte, unchanged ones included, stays as it was); the model's image is the snapshot plus what the model, the asm
 * read register by register with the callees written out again from their asm, does to it; the C's image is what the memory holds after the call. Per row:
 * literal == model == C on the return value and the complete image, and the collateral-store control (`fi_control`, fullimg.h). Swept and random cases: model == C.
 * A model that is deliberately wrong (`wm_model_broken`) must make the row runner fail: the model-only control. An input on which the asm traps (a division's
 * `break 7` / `break 6`; the model sets `*trap` to the code) is skipped (counted), except for a test whose C guards its divisions with PS1_DIV
 * (include/ps1ops.h; `WTest.run_traps`): there the C runs under the fatal hook and must stop with the asm's code, the image holding what the model stored
 * before the trap (`wm_trap_run`; the literal trap rows `wm_trap_row`, the negative control `wm_trap_control`). */
#ifndef WMTEST_H
#define WMTEST_H

#pragma GCC diagnostic ignored "-Wunused-function" /* each test uses the subset of the callee models it needs */

#include "functest.h"
#include "fullimg.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define WM_AREA 0x000C4120u
#define WM_A0 (WM_AREA + 0x10u)
#define WM_A1 (WM_AREA + 0x28u)
#define WM_AREA_LEN 0x50u
#define WM_SP_LO 0xB0u
#define WM_SP_LEN 0x70u
#define WM_IMG_LEN (WM_AREA_LEN + WM_SP_LEN)

typedef struct {
    s32 mode;
    s16 a[3], b[3];   /* arg0's and arg1's x y z */
    s16 d0, d2, d4;   /* S+0xD0, 0xD2, 0xD4 */
    u8 ff;            /* S+0xFF */
    u16 f0, f2, f4, f8, fa, fc; /* the edges */
    u16 c0, c2, c4;   /* the working position */
} WIn;

/* one change of a literal row: the image address (a ps1ram offset in the area, or a scratchpad address), the value, its width in bytes */
typedef struct {
    u32 a;
    u16 v;
    u8 w;
} WChg;

typedef struct {
    WIn in;
    s32 ret;
    WChg ch[12];
} WFix;

#define IN(mode, ax, ay, az, bx, by, bz, d0, d2, d4, ff, f0, f2, f4, f8, fa, fc, c0, c2, c4)                                                                \
    {(mode), {(ax), (ay), (az)}, {(bx), (by), (bz)}, (d0), (d2), (d4), (ff), (u16)(f0), (u16)(f2), (u16)(f4), (u16)(f8), (u16)(fa), (u16)(fc), (u16)(c0),    \
     (u16)(c2), (u16)(c4)}
#define CA(i, v) {WM_A0 + 2u * (u32)(i), (u16)(v), 2}
#define CB(i, v) {WM_B0 + 2u * (u32)(i), (u16)(v), 2}
#define CS(off, v) {(off), (u16)(v), 2}
#define CF(v) {0xFFu, (u16)(v), 1}
#define WM_B0 WM_A1

typedef struct {
    const char *name;
    s32 (*call)(s16 *a0, s16 *a1, s32 mode); /* the C under test (an adapter for the one-record functions) */
    s32 (*model)(u8 *img, s32 mode, int *trap, int *path);
    int two; /* the function has the second record */
    u32 seed;
    u32 cover; /* the path ids the random cases must reach */
    int run_traps; /* the C guards its divisions (PS1_DIV): trapping inputs run and must stop with the asm's break code */
} WTest;

/* optional hooks of a test, set before wm_run and cleared after: a nonzero wm_modes makes the random mode rng & wm_modes (flag words) instead of -1..5, wm_tweak reshapes
 * a random input (edges around the record, say) */
static u32 wm_modes;
static void (*wm_tweak)(WIn *in);

static u32 wm_rng_state;
static u32 wm_rng(void) {
    wm_rng_state ^= wm_rng_state << 13;
    wm_rng_state ^= wm_rng_state >> 17;
    wm_rng_state ^= wm_rng_state << 5;
    return wm_rng_state;
}

static int wm_model_broken; /* control: the model stores a wrong contact byte */
static unsigned wm_fails;
static int wm_quiet;

#define WM_OK(c)                                                                                                                                            \
    do {                                                                                                                                                    \
        int wm_ok_ = (c) != 0;                                                                                                                              \
        if (!wm_ok_)                                                                                                                                        \
            wm_fails++;                                                                                                                                     \
        if (!wm_quiet)                                                                                                                                      \
            functest_check(wm_ok_, #c, __FILE__, __LINE__);                                                                                                 \
    } while (0)

/* image access: an address is a ps1ram offset (>= 0x100000) in the area, else a scratchpad address in the window */
static u32 wm_idx(u32 a) {
    return a >= 0x1000u ? a - WM_AREA : WM_AREA_LEN + (a - WM_SP_LO);
}
static u16 wm_r16(const u8 *img, u32 a) {
    u16 v;

    memcpy(&v, img + wm_idx(a), 2);
    return v;
}
static s16 wm_rs16(const u8 *img, u32 a) {
    return (s16)wm_r16(img, a);
}
static void wm_w16(u8 *img, u32 a, u16 v) {
    memcpy(img + wm_idx(a), &v, 2);
}
static void wm_add16(u8 *img, u32 a, s16 d) {
    wm_w16(img, a, (u16)(wm_r16(img, a) + (u16)d));
}
static u8 wm_r8(const u8 *img, u32 a) {
    return img[wm_idx(a)];
}
static void wm_wff(u8 *img, u8 v) {
    img[wm_idx(0xFF)] = (u8)(v ^ (wm_model_broken ? 0x40 : 0));
}

/* the callees, from their asm (Map_wall_probe_side_x.s etc.): the probes read the flag word and the contact byte, the setters store the byte and clear one word */
static s32 wm_a24(const u8 *img, const s16 *e) {
    return wm_rs16(img, 0xD0) != 0 && !(wm_r8(img, 0xFF) & (e[0] > 0 ? 2 : 1));
}
static s32 wm_a90(const u8 *img, const s16 *e) {
    return wm_rs16(img, 0xD4) != 0 && !(wm_r8(img, 0xFF) & (e[2] > 0 ? 8 : 4));
}
static s32 wm_afc(const u8 *img, const s16 *e) {
    return wm_rs16(img, 0xD2) != 0 && !(wm_r8(img, 0xFF) & (e[1] > 0 ? 0x20 : 0x10));
}
static void wm_b74(u8 *img, const s16 *e) {
    if (wm_r8(img, 0xFF) & 3)
        wm_w16(img, 0x106, 0);
    wm_wff(img, e[0] > 0 ? 1 : 2);
}
static void wm_bb4(u8 *img, const s16 *e) {
    if (wm_r8(img, 0xFF) & 0xC)
        wm_w16(img, 0x10A, 0);
    wm_wff(img, e[2] > 0 ? 4 : 8);
}
static s32 wm_bf4(u8 *img, const s16 *e) {
    if (e[1] > 0) {
        wm_wff(img, 0x10);
        return 0;
    }
    wm_wff(img, 0x20);
    return 1;
}

static s32 wm_abs(s32 v) {
    return v < 0 ? -v : v;
}

static void wm_sentinels(u8 *img) {
    u32 i;

    for (i = 0; i < WM_AREA_LEN; i++)
        img[i] = (u8)(0xA0 | ((i * 5) & 0xF));
    for (i = 0; i < WM_SP_LEN; i++)
        img[WM_AREA_LEN + i] = (u8)(0xB0 | ((i * 3) & 0xF));
}

static void wm_snapshot(u8 *img, const WIn *in) {
    int i;

    wm_sentinels(img);
    for (i = 0; i < 3; i++) {
        wm_w16(img, WM_A0 + 2u * (u32)i, (u16)in->a[i]);
        wm_w16(img, WM_A1 + 2u * (u32)i, (u16)in->b[i]);
    }
    wm_w16(img, 0xD0, (u16)in->d0);
    wm_w16(img, 0xD2, (u16)in->d2);
    wm_w16(img, 0xD4, (u16)in->d4);
    img[wm_idx(0xFF)] = in->ff;
    wm_w16(img, 0xF0, in->f0);
    wm_w16(img, 0xF2, in->f2);
    wm_w16(img, 0xF4, in->f4);
    wm_w16(img, 0xF8, in->f8);
    wm_w16(img, 0xFA, in->fa);
    wm_w16(img, 0xFC, in->fc);
    wm_w16(img, 0xC0, in->c0);
    wm_w16(img, 0xC2, in->c2);
    wm_w16(img, 0xC4, in->c4);
}

static void wm_load(const u8 *img) {
    memcpy(ps1ram + WM_AREA, img, WM_AREA_LEN);
    memcpy(g_scratch + WM_SP_LO, img + WM_AREA_LEN, WM_SP_LEN);
}
static void wm_read(u8 *img) {
    memcpy(img, ps1ram + WM_AREA, WM_AREA_LEN);
    memcpy(img + WM_AREA_LEN, g_scratch + WM_SP_LO, WM_SP_LEN);
}

static s32 wm_call(const WTest *t, const u8 *snap, s32 mode, u8 *out) {
    s32 r;

    wm_load(snap);
    r = t->call((s16 *)(ps1ram + WM_A0), (s16 *)(ps1ram + WM_A1), mode);
    wm_read(out);
    return r;
}

static int wm_ncalls, wm_ntrap, wm_ntraprun;
static int wm_paths[16];

static jmp_buf wm_trap_jb;
static char wm_trap_msg[320];

static void wm_on_fatal(const char *msg) {
    snprintf(wm_trap_msg, sizeof(wm_trap_msg), "%s", msg);
    longjmp(wm_trap_jb, 1);
}

/* the C on the image `snap` under the fatal hook, the memory afterwards in `out`: 1 when it stopped through ps1_fatal (PS1_DIV's PS1_BREAK), its message in
 * wm_trap_msg; 0 when it returned */
static __attribute__((noinline)) int wm_call_trapped(const WTest *t, const u8 *snap, s32 mode, u8 *out) {
    Ps1FatalHook old = ps1_set_fatal_hook(wm_on_fatal);
    volatile int stopped = 0;

    wm_trap_msg[0] = 0;
    wm_load(snap);
    if (setjmp(wm_trap_jb) == 0)
        (void)t->call((s16 *)(ps1ram + WM_A0), (s16 *)(ps1ram + WM_A1), mode);
    else
        stopped = 1;
    ps1_set_fatal_hook(old);
    wm_read(out);
    return stopped;
}

/* a trapping input on the C: it must stop with `break <code>, 0` and leave the image `want` (the snapshot plus what is stored before the trap) */
static int wm_trap_run(const WTest *t, const WIn *in, const u8 *snap, const u8 *want, int code) {
    u8 got[WM_IMG_LEN];
    char needle[24];
    int stopped, ok;

    stopped = wm_call_trapped(t, snap, in->mode, got);
    wm_ntraprun++;
    snprintf(needle, sizeof(needle), "break %d, 0", code);
    ok = stopped && strstr(wm_trap_msg, needle) != NULL && memcmp(got, want, WM_IMG_LEN) == 0;
    if (!ok)
        fprintf(stderr, "%s: trap case mode %d a (%d, %d, %d) F0 0x%X F4 0x%X F8 0x%X FC 0x%X: %s (want break %d), image %s\n", t->name, (int)in->mode, in->a[0],
                in->a[1], in->a[2], in->f0, in->f4, in->f8, in->fc, stopped ? wm_trap_msg : "returned", code, memcmp(got, want, WM_IMG_LEN) == 0 ? "same" : "differs");
    return ok;
}

/* one swept or random case: model == C on the result and the complete image */
static void wm_case(const WTest *t, const WIn *in) {
    u8 snap[WM_IMG_LEN], want[WM_IMG_LEN], got[WM_IMG_LEN];
    int trap = 0, path = 0;
    s32 mr, cr;

    wm_snapshot(snap, in);
    memcpy(want, snap, WM_IMG_LEN);
    mr = t->model(want, in->mode, &trap, &path);
    if (trap) {
        wm_ntrap++;
        if (t->run_traps) {
            WM_OK(trap == 6 || trap == 7);
            WM_OK(wm_trap_run(t, in, snap, want, trap));
        }
        return;
    }
    cr = wm_call(t, snap, in->mode, got);
    wm_ncalls++;
    wm_paths[path]++;
    if (cr != mr || memcmp(got, want, WM_IMG_LEN) != 0) {
        fprintf(stderr, "%s: mode %d a (%d, %d, %d) b (%d, %d, %d) D (%d, %d, %d) FF 0x%X F0 0x%X F2 0x%X F4 0x%X F8 0x%X FA 0x%X FC 0x%X C (0x%X, 0x%X, 0x%X): got %d want %d (image %s)\n",
                t->name, (int)in->mode, in->a[0], in->a[1], in->a[2], in->b[0], in->b[1], in->b[2], in->d0, in->d2, in->d4, in->ff, in->f0, in->f2, in->f4, in->f8,
                in->fa, in->fc, in->c0, in->c2, in->c4, (int)cr, (int)mr, memcmp(got, want, WM_IMG_LEN) == 0 ? "same" : "differs");
    }
    WM_OK(cr == mr && memcmp(got, want, WM_IMG_LEN) == 0);
}

static int wm_nrows;

/* one literal row */
static void wm_row(const WTest *t, const WFix *f) {
    u8 snap[WM_IMG_LEN], lit[WM_IMG_LEN], mi[WM_IMG_LEN], ci[WM_IMG_LEN];
    int trap = 0, path = 0, k;
    s32 mr, cr;

    wm_snapshot(snap, &f->in);
    memcpy(lit, snap, WM_IMG_LEN);
    for (k = 0; k < 12 && f->ch[k].w != 0; k++) {
        if (f->ch[k].w == 2)
            wm_w16(lit, f->ch[k].a, f->ch[k].v);
        else
            lit[wm_idx(f->ch[k].a)] = (u8)f->ch[k].v;
    }
    memcpy(mi, snap, WM_IMG_LEN);
    mr = t->model(mi, f->in.mode, &trap, &path);
    cr = wm_call(t, snap, f->in.mode, ci);
    wm_nrows++;
    if (trap || mr != f->ret || cr != f->ret)
        fprintf(stderr, "%s: row %d: literal %d model %d (trap %d) C %d\n", t->name, wm_nrows - 1, (int)f->ret, (int)mr, trap, (int)cr);
    WM_OK(!trap && mr == f->ret && cr == f->ret);
    if (!wm_quiet) {
        char what[64];

        snprintf(what, sizeof(what), "%s row %d", t->name, wm_nrows - 1);
        fi_cmp(what, "the model", lit, mi, 0, WM_IMG_LEN);
        fi_cmp(what, "the C", lit, ci, 0, WM_IMG_LEN);
    }
    WM_OK(!fi_differs(lit, mi, WM_IMG_LEN));
    WM_OK(!fi_differs(lit, ci, WM_IMG_LEN));
    WM_OK(fi_control(lit, ci, mi, WM_IMG_LEN));
}

/* a literal trap row: the model traps with `code` and stores nothing (the literal image is the snapshot), the C stops the same way */
static void wm_trap_row(const WTest *t, const WIn *in, int code) {
    u8 snap[WM_IMG_LEN], mi[WM_IMG_LEN];
    int trap = 0, path = 0;

    wm_snapshot(snap, in);
    memcpy(mi, snap, WM_IMG_LEN);
    (void)t->model(mi, in->mode, &trap, &path);
    FT_CHECK(trap == code && memcmp(mi, snap, WM_IMG_LEN) == 0);
    FT_CHECK(wm_trap_run(t, in, snap, snap, code));
}

/* the negative control of the trap check: a row that does not trap returns through the same harness, with no message */
static void wm_trap_control(const WTest *t, const WIn *in) {
    u8 snap[WM_IMG_LEN], got[WM_IMG_LEN];

    wm_snapshot(snap, in);
    FT_CHECK(wm_call_trapped(t, snap, in->mode, got) == 0 && wm_trap_msg[0] == 0);
}

/* the model-only control: the same row run with the broken model must fail the runner (quiet: the failures are expected) */
static void wm_control(const WTest *t, const WFix *f) {
    unsigned before = wm_fails;
    int q = wm_quiet;
    int n = wm_nrows;

    wm_quiet = 1;
    wm_model_broken = 1;
    wm_row(t, f);
    wm_model_broken = 0;
    wm_quiet = q;
    wm_nrows = n;
    FT_CHECK(wm_fails > before);
    wm_fails = before;
}

/* a random input: coordinates small (most cases land in every branch) or anywhere in the 16-bit range; edges near the working position or anywhere */
static WIn wm_random(const WTest *t) {
    WIn in;
    u32 r = wm_rng();
    int i, wide = (r & 7u) == 0, near = (r & 8u) != 0;
    static const s16 DV[] = {0, 1, -1, 5, -5, 0x7FFF, (s16)0x8000};
    static const u8 FFV[] = {0, 1, 2, 3, 4, 8, 0xC, 0x10, 0x20, 0x30, 0x3F, 0xFF, 5, 0xA};

    memset(&in, 0, sizeof(in));
    in.mode = (s32)(wm_rng() % 7u) - 1; /* -1..5: the invalid ones included */
    in.c0 = (u16)(wide ? (s32)wm_rng() : (s32)(wm_rng() % 201u) - 100);
    in.c2 = (u16)(wide ? (s32)wm_rng() : (s32)(wm_rng() % 201u) - 100);
    in.c4 = (u16)(wide ? (s32)wm_rng() : (s32)(wm_rng() % 201u) - 100);
    for (i = 0; i < 3; i++) {
        in.a[i] = wide ? (s16)wm_rng() : (s16)((s32)(wm_rng() % 201u) - 100);
        in.b[i] = wide ? (s16)wm_rng() : (s16)((s32)(wm_rng() % 201u) - 100);
    }
    in.d0 = DV[wm_rng() % 7u];
    in.d2 = DV[wm_rng() % 7u];
    in.d4 = DV[wm_rng() % 7u];
    in.ff = FFV[wm_rng() % (sizeof(FFV))];
    {
        u16 *e[6] = {&in.f0, &in.f2, &in.f4, &in.f8, &in.fa, &in.fc};
        u16 bc[6] = {in.c0, in.c2, in.c4, in.c0, in.c2, in.c4};
        u16 ba[6] = {(u16)in.a[0], in.c2, (u16)in.a[2], (u16)in.a[0], in.c2, (u16)in.a[2]};
        int kind = (int)(wm_rng() % 3u);

        for (i = 0; i < 6; i++) {
            u16 b = kind == 1 ? ba[i] : bc[i];

            *e[i] = (u16)(kind == 2 || wide ? (s32)wm_rng() : (s32)(wm_rng() % (near ? 41u : 401u)) - (near ? 20 : 200) + (s16)b);
        }
    }
    (void)t;
    if (wm_modes != 0)
        in.mode = (s32)(wm_rng() & wm_modes);
    if (wm_tweak != 0)
        wm_tweak(&in);
    return in;
}

/* the whole test of one function: the literal rows (the row `ctl` also runs through the model-only control), the random cases, the coverage of the model's paths */
static void wm_run(const WTest *t, const WFix *rows, int nrows, int ctl, int ncases) {
    int i;

    wm_rng_state = t->seed;
    wm_nrows = 0;
    wm_ncalls = wm_ntrap = wm_ntraprun = 0;
    memset(wm_paths, 0, sizeof(wm_paths));
    for (i = 0; i < nrows; i++)
        wm_row(t, &rows[i]);
    FT_CHECK(wm_nrows == nrows);
    wm_control(t, &rows[ctl]);
    memset(wm_paths, 0, sizeof(wm_paths));
    for (i = 0; i < ncases; i++) {
        WIn in = wm_random(t);

        wm_case(t, &in);
    }
    for (i = 0; i < 16; i++)
        if (t->cover & (1u << i)) {
            if (wm_paths[i] < 200)
                fprintf(stderr, "%s: path %d reached only %d times\n", t->name, i, wm_paths[i]);
            FT_CHECK(wm_paths[i] >= 200);
        }
    FT_CHECK(wm_ncalls > ncases / 2);
    fprintf(stderr, "%s: %d rows, %d cases (%d traps, %s)\n", t->name, nrows, wm_ncalls, wm_ntrap, t->run_traps ? "run on the C" : "skipped");
}

#endif
