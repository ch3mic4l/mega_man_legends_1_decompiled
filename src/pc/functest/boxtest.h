/* DATA-OK: test harness, not game data. The hex literals are scratchpad offsets, sentinel patterns and addresses of synthetic data. */
/* The shared harness of the equivalence tests of the box tests `Map_clip_wall_right_bottom`, `Map_clip_wall_left_bottom`, `Map_clip_diamond`, `Map_clip_octagon` (src/pc/functest/func_8004*.c;
 * the table Map_box_tests of Map_collide_move at the indices 4..7). All four have the same frame: a box of four halfwords at the first argument is moved by the four
 * unsigned scratchpad halfwords 0x126, 0x124, 0x12A, 0x128 (a sign pattern per function, flipped by one value of the second argument for the two-argument
 * functions), a point P (scratchpad halfwords 0xC0, 0xC4, signed) is tested against the trimmed box, on a pass the trimmed box goes to 0xF0, 0xF4, 0xF8, 0xFC and
 * a result is returned. The test files supply the model of the asm (the register sequence read from the asm, over a `BIn` already holding the inputs), the
 * construction (the same behaviour written as 64-bit arithmetic on coordinates, a second reading) and the literal rows (the hand-derived truth table); this header
 * supplies the memory images, the comparisons and the sweeps.
 *
 * The memory the functions touch is compared as one image of BT_IMG_LEN bytes: the box area in `ps1ram` (0x60 bytes around the box) and the scratchpad window
 * 0xA0..0x12F. The initial snapshot is a sentinel fill plus the inputs; the expected image of a row is that snapshot plus the changes its literal row lists (the four
 * box halfwords, and on a pass the four output words), every other byte unchanged; the model's image is the snapshot plus the model's result; the C's image is what
 * the memory holds after the call. Per fixture row: literal == model == C on the result and the complete image, and the collateral-store control (`fi_control`,
 * fullimg.h: one stray store applied identically to the model's and the C's image must be rejected by the literal image), and the model-only control (`bt_controls`: every
 * row run through the actual row runner with a deliberately wrong model, production C, construction and literal row unchanged, must fail; `bt_control_model` takes a test's
 * own wrong model). The aggregate counts the tests assert are return and pass totals, not a hit count per model path. Random and swept cases: model == C on
 * the image, and construction == model (where no product reaches 2^31; the overflowing cases, counted, are judged by the model alone: the asm's mult wraps and the
 * PC build is -fwrapv). A zero extent (the asm traps: `break 7` after the divisor test) and an INT_MIN dividend by -1 (`break 6`) are run only for a test whose C
 * guards its divisions with PS1_DIV (include/ps1ops.h; `BTest.run_traps`): the C must stop through the fatal hook with the asm's break code, after the box
 * stores and before any output (`bt_trap_run`, the literal trap rows `bt_trap_row`, the negative control `bt_trap_control`). For the others they are skipped
 * (counted): their C still divides by the zero. */
#ifndef BOXTEST_H
#define BOXTEST_H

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

#define BT_BOX_OFF 0x000C4100u
#define BT_AREA (BT_BOX_OFF - 0x20u)
#define BT_AREA_LEN 0x60u
#define BT_SP_LO 0xA0u /* the scratchpad halfwords used lie in 0xC0..0x12B */
#define BT_SP_LEN 0x90u
#define BT_IMG_LEN (BT_AREA_LEN + BT_SP_LEN)

#define BT_NOFLIP 0x7FFFFFFF /* `flip` of the one-argument functions: no mode is ever this value */

/* the inputs of one call: the raw box halfwords as stored, the four offsets (index: x0 at sp 0x126, x1 at 0x124, y0 at 0x12A, y1 at 0x128), the points */
typedef struct {
    s32 mode;  /* the second argument (ignored by the one-argument functions) */
    u16 bx[4]; /* x0 x1 y0 y1 as stored */
    u16 sx[4]; /* the offsets */
    s16 px, py, qx, qy;
} BIn;

typedef struct {
    s32 ret;
    u16 box[4]; /* the halfwords the box holds after the call */
    int wrote;  /* the four outputs are written */
    u16 out[4]; /* the words at sp 0xF0, 0xF4, 0xF8, 0xFC */
    int fits;   /* every product the path computes stays below 2^31 in size */
    int trap;   /* the asm would trap: 7 (zero divisor) or 6 (INT_MIN / -1) from bt_divtrap, or 1 from a model that does not tell the code */
} BRes;

/* one literal row: the inputs, and everything the call must do, written by hand */
typedef struct {
    BIn in;
    s32 ret;
    u16 box[4];
    int wrote;
    u16 out[4];
} BFix;

typedef struct {
    const char *name;
    s32 (*call)(s16 *box, s32 mode); /* the C under test (an adapter for the one-argument functions) */
    BRes (*model)(const BIn *);
    BRes (*construct)(const BIn *);
    s8 sgn[4];  /* the box halfword i is stored value + sgn[i] * offset[i] for the non-flipping modes */
    s32 flip;   /* the mode value that flips every sign (BT_NOFLIP: none) */
    u32 seed;
    int has_mode;
    int run_traps; /* the C guards its divisions (PS1_DIV): trapping inputs run and must stop with the asm's break code */
} BTest;

/* one literal trap row: the inputs, the break code the asm stops with, the box halfwords stored before the trap (nothing else is written) */
typedef struct {
    BIn in;
    int code;
    u16 box[4];
} BTrapFix;

static u32 bt_rng_state;
static u32 bt_rng(void) {
    bt_rng_state ^= bt_rng_state << 13;
    bt_rng_state ^= bt_rng_state >> 17;
    bt_rng_state ^= bt_rng_state << 5;
    return bt_rng_state;
}

static s16 bt_sx16(u32 v) {
    return (s16)(u16)(v & 0xFFFFu);
}

static void bt_put16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}

static int bt_ncalls, bt_noverflow, bt_ntrap, bt_npass, bt_nret[3];

/* the shared prologue of the models: the sign pattern applied to the stored halfwords and offsets in 32 bits, stored as the low 16 bits and read back
 * sign-extended (what the asm's `sh` and `sll`/`sra` do); mode flips every sign when it equals t->flip */
static void bt_prologue(const BTest *t, const BIn *in, s32 v[4], u16 box[4]) {
    int i, flip = in->mode == t->flip;

    for (i = 0; i < 4; i++) {
        s32 sign = flip ? -t->sgn[i] : t->sgn[i];
        u32 w = (u32)in->bx[i] + (u32)(sign * (s32)in->sx[i]);

        box[i] = (u16)w;
        v[i] = (s16)w;
    }
}

/* the construction's coordinates (64-bit, independent of the above): the box's halfwords moved by the offsets with the function's signs */
static void bt_coords(const BTest *t, const BIn *in, int64_t v[4], u16 box[4]) {
    int i, flip = in->mode == t->flip;

    for (i = 0; i < 4; i++) {
        int64_t sign = flip ? -t->sgn[i] : t->sgn[i];
        int64_t w = (int64_t)in->bx[i] + sign * (int64_t)in->sx[i];

        box[i] = (u16)(w & 0xFFFF);
        v[i] = bt_sx16((u32)(w & 0xFFFF));
    }
}

static int bt_fits32(int64_t p) {
    return p >= -((int64_t)1 << 31) && p < ((int64_t)1 << 31);
}

/* the 32-bit product of the asm (`mult`, `mflo`: the low word, wrapping) */
static s32 bt_mul(s32 a, s32 b) {
    return (s32)((u32)a * (u32)b);
}

/* nonzero when the asm's divide would trap: its break code, 7 for a zero divisor, 6 for INT_MIN / -1 */
static int __attribute__((unused)) bt_divtrap(s32 n, s32 d) {
    return d == 0 ? 7 : (d == -1 && n == INT32_MIN) ? 6 : 0;
}

static void bt_sentinels(u8 *img) {
    u32 i;

    for (i = 0; i < BT_AREA_LEN; i++)
        img[i] = (u8)(0xA0 | ((i * 5) & 0xF));
    for (i = 0; i < BT_SP_LEN; i++)
        img[BT_AREA_LEN + i] = (u8)(0xB0 | ((i * 3) & 0xF));
}

/* the initial snapshot of a call: sentinels plus the inputs */
static void bt_snapshot(u8 *img, const BIn *in) {
    int i;
    u8 *sp = img + BT_AREA_LEN;
    static const u32 sxoff[4] = {0x126, 0x124, 0x12A, 0x128};

    bt_sentinels(img);
    for (i = 0; i < 4; i++) {
        bt_put16(img, BT_BOX_OFF - BT_AREA + 2u * (u32)i, in->bx[i]);
        bt_put16(sp, sxoff[i] - BT_SP_LO, in->sx[i]);
    }
    bt_put16(sp, 0xC0 - BT_SP_LO, (u16)in->px);
    bt_put16(sp, 0xC4 - BT_SP_LO, (u16)in->py);
    bt_put16(sp, 0xC8 - BT_SP_LO, (u16)in->qx);
    bt_put16(sp, 0xCC - BT_SP_LO, (u16)in->qy);
}

/* the snapshot's image after a result: the four box halfwords, and on a pass the four output words (sp 0xF0, 0xF4, 0xF8, 0xFC) */
static void bt_apply(u8 *img, const u16 box[4], int wrote, const u16 out[4]) {
    int i;

    for (i = 0; i < 4; i++)
        bt_put16(img, BT_BOX_OFF - BT_AREA + 2u * (u32)i, box[i]);
    if (wrote)
        for (i = 0; i < 4; i++)
            bt_put16(img + BT_AREA_LEN, 0xF0u + 4u * (u32)i - BT_SP_LO, out[i]);
}

static void bt_load(const u8 *img) {
    memcpy(ps1ram + BT_AREA, img, BT_AREA_LEN);
    memcpy(g_scratch + BT_SP_LO, img + BT_AREA_LEN, BT_SP_LEN);
}

static void bt_read(u8 *img) {
    memcpy(img, ps1ram + BT_AREA, BT_AREA_LEN);
    memcpy(img + BT_AREA_LEN, g_scratch + BT_SP_LO, BT_SP_LEN);
}

/* a box x0..x1 by y0..y1 (the coordinates AFTER the offsets): the stored halfwords are what the function's sign pattern turns back into them */
static BIn bt_mk(const BTest *t, s32 mode, s32 x0, s32 x1, s32 y0, s32 y1, u16 sx0, u16 sx1, u16 sy0, u16 sy1, s32 px, s32 py, s32 qx, s32 qy) {
    BIn i;
    int k, flip = mode == t->flip;
    s32 want[4];

    want[0] = x0;
    want[1] = x1;
    want[2] = y0;
    want[3] = y1;
    i.mode = mode;
    i.sx[0] = sx0;
    i.sx[1] = sx1;
    i.sx[2] = sy0;
    i.sx[3] = sy1;
    for (k = 0; k < 4; k++) {
        s32 sign = flip ? -t->sgn[k] : t->sgn[k];

        i.bx[k] = (u16)(want[k] - sign * (s32)i.sx[k]);
    }
    i.px = (s16)px;
    i.py = (s16)py;
    i.qx = (s16)qx;
    i.qy = (s16)qy;
    return i;
}

static jmp_buf bt_trap_jb;
static char bt_trap_msg[320];
static int bt_ntraprun;

static void bt_on_fatal(const char *msg) {
    snprintf(bt_trap_msg, sizeof(bt_trap_msg), "%s", msg);
    longjmp(bt_trap_jb, 1);
}

/* the C on the loaded image under the fatal hook: 1 when it stopped through ps1_fatal (PS1_DIV's PS1_BREAK), its message in bt_trap_msg; 0 when it returned */
static __attribute__((noinline)) int bt_call_trapped(const BTest *t, s32 mode) {
    Ps1FatalHook old = ps1_set_fatal_hook(bt_on_fatal);
    volatile int stopped = 0;

    bt_trap_msg[0] = 0;
    if (setjmp(bt_trap_jb) == 0)
        (void)t->call((s16 *)(ps1ram + BT_BOX_OFF), mode);
    else
        stopped = 1;
    ps1_set_fatal_hook(old);
    return stopped;
}

/* a trapping input on the C: it must stop with `break <code>, 0`, the image holding the snapshot plus the box halfwords `box` and nothing else */
static int bt_trap_run(const BTest *t, const BIn *in, int code, const u16 box[4]) {
    u8 snap[BT_IMG_LEN], want[BT_IMG_LEN], got[BT_IMG_LEN];
    char needle[24];
    int stopped, ok;

    bt_snapshot(snap, in);
    memcpy(want, snap, BT_IMG_LEN);
    bt_apply(want, box, 0, NULL);
    bt_load(snap);
    stopped = bt_call_trapped(t, in->mode);
    bt_read(got);
    bt_ntraprun++;
    snprintf(needle, sizeof(needle), "break %d, 0", code);
    ok = stopped && strstr(bt_trap_msg, needle) != NULL && memcmp(got, want, BT_IMG_LEN) == 0;
    if (!ok)
        fprintf(stderr, "%s: trap case mode 0x%X box raw 0x%X 0x%X 0x%X 0x%X P (%d, %d) Q (%d, %d): %s (want break %d), image %s\n", t->name, (unsigned)in->mode,
                in->bx[0], in->bx[1], in->bx[2], in->bx[3], in->px, in->py, in->qx, in->qy, stopped ? bt_trap_msg : "returned", code,
                memcmp(got, want, BT_IMG_LEN) == 0 ? "same" : "differs");
    return ok;
}

/* a literal trap row: the model traps with the row's code and box, the construction traps, the C stops the same way */
static void __attribute__((unused)) bt_trap_row(const BTest *t, const BTrapFix *f) {
    BRes m = t->model(&f->in), w = t->construct(&f->in);

    FT_CHECK(m.trap == f->code && w.trap != 0);
    FT_CHECK(memcmp(m.box, f->box, sizeof(m.box)) == 0);
    FT_CHECK(bt_trap_run(t, &f->in, f->code, f->box));
}

/* the negative control of the trap check: a row that does not trap returns through the same harness, with no message */
static void __attribute__((unused)) bt_trap_control(const BTest *t, const BIn *in) {
    u8 snap[BT_IMG_LEN];

    bt_snapshot(snap, in);
    bt_load(snap);
    FT_CHECK(bt_call_trapped(t, in->mode) == 0 && bt_trap_msg[0] == 0);
}

/* one swept or random case: model == C on the result and the complete image, construction == model where no product overflows */
static void bt_case(const BTest *t, const BIn *in) {
    BRes m = t->model(in), w = t->construct(in);
    u8 snap[BT_IMG_LEN], want[BT_IMG_LEN], got[BT_IMG_LEN];
    s32 ret;
    int ok;

    if (w.trap || m.trap) {
        FT_CHECK(w.trap && m.trap);
        bt_ntrap++;
        if (t->run_traps) {
            FT_CHECK(m.trap == 6 || m.trap == 7);
            FT_CHECK(bt_trap_run(t, in, m.trap, m.box));
        }
        return;
    }
    if (!w.fits) {
        w = m;
        bt_noverflow++;
    }
    FT_CHECK(w.ret == m.ret && w.wrote == m.wrote && memcmp(w.box, m.box, sizeof(w.box)) == 0 && (!w.wrote || memcmp(w.out, m.out, sizeof(w.out)) == 0));

    bt_snapshot(snap, in);
    memcpy(want, snap, BT_IMG_LEN);
    bt_apply(want, m.box, m.wrote, m.out);
    bt_load(snap);
    ret = t->call((s16 *)(ps1ram + BT_BOX_OFF), in->mode);
    bt_read(got);
    bt_ncalls++;
    bt_nret[m.ret]++;
    bt_npass += m.wrote;

    ok = ret == m.ret && memcmp(got, want, BT_IMG_LEN) == 0;
    if (!ok)
        fprintf(stderr,
                "%s: mode 0x%X box raw 0x%X 0x%X 0x%X 0x%X offsets 0x%X 0x%X 0x%X 0x%X P (%d, %d) Q (%d, %d): got %d want %d (image %s)\n", t->name,
                (unsigned)in->mode, in->bx[0], in->bx[1], in->bx[2], in->bx[3], in->sx[0], in->sx[1], in->sx[2], in->sx[3], in->px, in->py, in->qx, in->qy, ret,
                m.ret, memcmp(got, want, BT_IMG_LEN) == 0 ? "same" : "differs");
    FT_CHECK(ok);
}

static int bt_nrows;
static unsigned bt_fails; /* failed row checks (counted also when quiet) */
static int bt_quiet;      /* the model-only controls expect failures: nothing is reported */
static int bt_ncontrols;  /* deliberately wrong models the row runner rejected */

#define BT_OK(c)                                                                                                                                            \
    do {                                                                                                                                                    \
        int bt_ok_ = (c) != 0;                                                                                                                              \
        if (!bt_ok_)                                                                                                                                        \
            bt_fails++;                                                                                                                                     \
        if (!bt_quiet)                                                                                                                                      \
            functest_check(bt_ok_, #c, __FILE__, __LINE__);                                                                                                 \
    } while (0)

/* one literal row: the expected image is the snapshot plus the row's own changes; the model and the C must both equal it, and the control must reject a shared
 * stray store */
static void bt_row(const BTest *t, const BFix *f) {
    BRes m = t->model(&f->in), w = t->construct(&f->in);
    u8 snap[BT_IMG_LEN], lit[BT_IMG_LEN], mi[BT_IMG_LEN], ci[BT_IMG_LEN];
    s32 ret;

    bt_snapshot(snap, &f->in);
    memcpy(lit, snap, BT_IMG_LEN);
    bt_apply(lit, f->box, f->wrote, f->out);
    memcpy(mi, snap, BT_IMG_LEN);
    bt_apply(mi, m.box, m.wrote, m.out);
    bt_load(snap);
    ret = t->call((s16 *)(ps1ram + BT_BOX_OFF), f->in.mode);
    bt_read(ci);
    bt_nrows++;

    BT_OK(!m.trap && !w.trap && w.fits);
    if (!bt_quiet && !(m.ret == f->ret && w.ret == f->ret && ret == f->ret))
        fprintf(stderr, "%s: row %d (mode 0x%X P (%d, %d) Q (%d, %d)): literal %d model %d construction %d C %d\n", t->name, bt_nrows - 1, (unsigned)f->in.mode,
                f->in.px, f->in.py, f->in.qx, f->in.qy, f->ret, m.ret, w.ret, ret);
    BT_OK(m.ret == f->ret && w.ret == f->ret && ret == f->ret);
    BT_OK(w.wrote == f->wrote && m.wrote == f->wrote);
    if (!bt_quiet) {
        fi_cmp(t->name, "the model", lit, mi, 0, BT_IMG_LEN);
        fi_cmp(t->name, "the C", lit, ci, 0, BT_IMG_LEN);
    }
    BT_OK(!fi_differs(lit, mi, BT_IMG_LEN) && !fi_differs(lit, ci, BT_IMG_LEN));
    if (w.wrote)
        BT_OK(memcmp(w.out, f->out, sizeof(w.out)) == 0);
    BT_OK(memcmp(w.box, f->box, sizeof(w.box)) == 0);
    BT_OK(fi_control(lit, ci, mi, BT_IMG_LEN));
}

/* the model-only control (the stage21 fixture rule): a deliberately wrong model run through the actual row runner, with the production C, the construction and
 * the literal row unchanged, must be rejected. A test passes its own wrong model (`bad`), or the generic ones below wrap the test's model and spoil one field of
 * its result: the return value, the `wrote` flag, one of the four output words, one of the four box halfwords. The runner is quiet: failures are expected. */
static BRes (*bt_inner)(const BIn *);
static int bt_mut; /* which field the generic wrong model spoils: 0 ret, 1 wrote, 2..5 out[0..3], 6..9 box[0..3] */

static BRes bt_model_spoiled(const BIn *in) {
    BRes r = bt_inner(in);

    if (bt_mut == 0)
        r.ret ^= 1;
    else if (bt_mut == 1)
        r.wrote ^= 1;
    else if (bt_mut < 6)
        r.out[bt_mut - 2] ^= 1;
    else
        r.box[bt_mut - 6] ^= 1;
    return r;
}

/* one wrong model through the row runner: 1 when the runner rejected it (more failed checks than before), and the failure count is put back */
static int bt_rejects(const BTest *t, BRes (*bad)(const BIn *), const BFix *f) {
    BTest tc = *t;
    unsigned before = bt_fails;
    int q = bt_quiet, n = bt_nrows, rejected;

    tc.model = bad;
    bt_quiet = 1;
    bt_row(&tc, f);
    bt_quiet = q;
    bt_nrows = n;
    rejected = bt_fails > before;
    bt_fails = before;
    return rejected;
}

/* every row through every generic wrong model that changes what the row compares (an output word only counts when the row writes the outputs) */
static void bt_controls(const BTest *t, const BFix *rows, int nrows) {
    int i, k;

    bt_inner = t->model;
    for (i = 0; i < nrows; i++)
        for (k = 0; k < 10; k++) {
            if (k >= 2 && k < 6 && !rows[i].wrote)
                continue;
            bt_mut = k;
            FT_CHECK(bt_rejects(t, bt_model_spoiled, &rows[i]));
            bt_ncontrols++;
        }
}

/* a test's own wrong model (`bad`) must be rejected by the row runner on the row `f`, and the right model must pass it */
static void __attribute__((unused)) bt_control_model(const BTest *t, BRes (*bad)(const BIn *), const BFix *f) {
    FT_CHECK(bt_rejects(t, bad, f));
    FT_CHECK(!bt_rejects(t, t->model, f));
    bt_ncontrols++;
}

/* the sweeps shared by the four tests; `strides` is how the small boxes' probe points are chosen (every P around the box, every Q for a passing P) */
static void bt_sweeps(const BTest *t) {
    static const u16 OFFS[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1234};
    static const s32 MODES[] = {0, 0x25, 0x24, 0x26, -1, 0x125};
    static const u16 RAW[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x4000};
    static const s16 PT[] = {0, -1, 1, 0x7FFF, (s16)0x8000};
    int a, b, c, d, e, f, g, h, m;
    u32 k;
    BIn in;
    s32 modes[2];

    modes[0] = 0;
    modes[1] = t->flip == BT_NOFLIP ? 1 : t->flip;

    /* every box up to 6 wide and tall at two positions (the second negative) with offsets, in both modes, every P from -1 to 7 around it; each P that
     * passes gets every Q from -1 to 7, the others one Q */
    for (m = 0; m < 2; m++)
        for (a = 0; a < 2; a++)
            for (b = 1; b <= 6; b++)
                for (c = 1; c <= 6; c++)
                    for (e = -1; e <= 7; e++)
                        for (f = -1; f <= 7; f++) {
                            s32 x0 = a ? -3 : 0, y0 = a ? 2 : 0;
                            u16 o = OFFS[(m * 3 + a * 2 + b) % 6];

                            in = bt_mk(t, modes[m], x0, x0 + b, y0, y0 + c, o, (u16)(o + 1), (u16)(o ^ 0x55), (u16)(o + 0x100), x0 + e, y0 + f, x0, y0);
                            if (t->model(&in).wrote) {
                                for (g = -1; g <= 7; g++)
                                    for (h = -1; h <= 7; h++) {
                                        in.qx = (s16)(x0 + g);
                                        in.qy = (s16)(y0 + h);
                                        bt_case(t, &in);
                                    }
                            } else {
                                bt_case(t, &in);
                            }
                        }

    /* inverted and degenerate boxes (x1 < x0, y1 < y0, a side of zero extent), P and Q a few steps around: the zero extent traps in the asm and is not run */
    for (m = 0; m < 2; m++)
        for (a = -3; a <= 3; a++)
            for (b = -3; b <= 3; b++)
                for (e = -4; e <= 4; e += 2)
                    for (f = -4; f <= 4; f += 2) {
                        in = bt_mk(t, modes[m], 0, a, 0, b, 7, 9, 11, 13, e, f, f, e);
                        bt_case(t, &in);
                    }

    /* the raw halfwords and offsets at their edges: the combination wraps modulo 2^16 and the result is sign-extended; every mode that is not the flipping
     * one takes the first sign choice */
    for (a = 0; a < 6; a++)
        for (b = 0; b < 6; b++)
            for (c = 0; c < 6; c++)
                for (d = 0; d < 6; d++)
                    for (e = 0; e < 3; e++) {
                        in.mode = MODES[(a + b + c + d + e) % 6];
                        in.bx[0] = RAW[a];
                        in.bx[1] = RAW[b];
                        in.bx[2] = RAW[c];
                        in.bx[3] = RAW[d];
                        in.sx[0] = OFFS[e];
                        in.sx[1] = OFFS[(e + 1) % 6];
                        in.sx[2] = OFFS[(e + 2) % 6];
                        in.sx[3] = OFFS[(e + 3) % 6];
                        for (g = 0; g < 4; g++) {
                            in.px = PT[g];
                            in.qx = PT[(g + 2) % 5];
                            for (h = 0; h < 4; h++) {
                                in.py = PT[(h + g) % 5];
                                in.qy = PT[(h + 1) % 5];
                                bt_case(t, &in);
                            }
                        }
                    }

    /* wide boxes at the extremes of the 16-bit range */
    in = bt_mk(t, modes[0], -32768, 32767, -3, 3, 0, 0, 0, 0, 100, 1, 0, 0);
    bt_case(t, &in);
    in = bt_mk(t, modes[0], -32768, 32767, -3, 3, 0, 0, 0, 0, 0, 1, -32768, -2);
    bt_case(t, &in);
    in = bt_mk(t, modes[1], -3, 3, -32768, 32767, 0, 0, 0, 0, 1, 20000, 2, 32767);
    bt_case(t, &in);
    in = bt_mk(t, modes[0], -32768, -32767, -32768, -32767, 0, 0, 0, 0, -32768, -32768, 0, 0); /* dx 1, dy 1 */
    bt_case(t, &in);
    in = bt_mk(t, modes[0], -100, 100, 0, 2, 0, 0, 0, 0, 99, 1, 99, 1); /* dy 2, P in the middle row */
    bt_case(t, &in);

    /* random boxes, offsets, modes and points: moderate sizes (every case a hit or a near miss) and wide ones whose products may overflow 32 bits (the model
     * judges those alone, counted); P near the box, Q around it and out to twice its size either way */
    for (k = 0; k < 40000; k++) {
        s32 x0 = (s32)(bt_rng() % 4001) - 2000, y0 = (s32)(bt_rng() % 4001) - 2000;
        s32 bw = (s32)(bt_rng() % (k % 5 == 0 ? 30000 : 1500)) + 1, bh = (s32)(bt_rng() % (k % 7 == 0 ? 30000 : 900)) + 1;
        s32 px, py, qx, qy, mode;

        if (x0 + bw > 32767)
            bw = 32767 - x0;
        if (y0 + bh > 32767)
            bh = 32767 - y0;
        px = x0 + (s32)(bt_rng() % (u32)(bw + 4)) - 2;
        py = y0 + (s32)(bt_rng() % (u32)(bh + 4)) - 2;
        qx = x0 + (s32)(bt_rng() % (u32)(3 * bw + 4)) - bw - 2;
        qy = y0 + (s32)(bt_rng() % (u32)(3 * bh + 4)) - bh - 2;
        mode = (k & 1) ? modes[1] : (s32)(bt_rng() % 3 == 0 ? 0x30 : 0);
        in = bt_mk(t, mode, x0, x0 + bw, y0, y0 + bh, (u16)bt_rng(), (u16)bt_rng(), (u16)bt_rng(), (u16)bt_rng(), px, py, qx, qy);
        bt_case(t, &in);
    }
}

#endif
