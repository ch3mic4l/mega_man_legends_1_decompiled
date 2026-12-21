/* DATA-OK: test file, not game data (scratchpad offsets and synthetic values only). */
/* Equivalence test of Map_part_collide (FUNCTIONAL C in src/main/collide_moji_hud.c; asm src: asm/us/main/nonmatchings/collide_moji_hud/Map_part_collide.s, jump table jtbl_80010EDC), a listed
 * big stop (9,532 B): the collision of the working position S+0xC0.. with one box part (halfwords x0 x1 z0 z1 ya yb, in `ps1ram`) by the part's type (arg1 & 0xFF; arg2 is never
 * read). The memory it touches is one image of BD_LEN bytes (bdmodel.h): the box area in `ps1ram` and the scratchpad window 0xB0..0x13F (the working position, the contact flags
 * and motion S+0xD0..0xDC, the edges S+0xF0..0xFC, the byte S+0xF6 and S+0xFF, the corrections S+0x106/0x108/0x10A, S+0x112/0x116, the slope parameters S+0x124..0x12E). Every
 * callee runs for real (Map_edge_move, Map_wall_resolve_yz, Map_wall_resolve_xy, Map_wall_resolve_diagonal, Map_wall_resolve_corner are C with their own tests; F44C reaches Map_edge_move_nearer and the probes).
 *
 * Three readings of every fixture row: the literal row (the initial snapshot, a sentinel fill plus the inputs, with the changes the row lists derived by hand from the asm and
 * the callees' own rows: every other byte, the unchanged ones included, stays as it was), the model (bdmodel.h: the asm in goto form, label by label, an independent reading) and
 * the C: ret, and the complete image, model == literal == C; the collateral-store control (fi_control) rejects a stray store both would make. Swept random cases (seeded, xorshift):
 * model == C, with the asm's division traps skipped (a zero divisor, INT_MIN / -1) and the model's path ids asserted (every branch of the asm that is reachable, bd_paths).
 * The model-only control runs one row through a model whose shared tail stores a wrong word: the row runner must fail. The jump table has 86 entries; the bodies the rows cover:
 *   0 (0x20 0x30 0x40 0x50): the y range test | 1: the fast move or F44C(1) | 2: F44C(0) | 3: the fast moves or F44C(3) | 0xF: C2 = hi | 4 5: F8BC | 6 7: FBE8 | 0x1C-0x1F: 501E8 |
 *   0x21 0x22 / 0x31 0x32 / 0x41 0x42 / 0x51 0x52: the diagonal walls (F8BC, FBE8 or FF14 by the products) | 0x23 0x33 0x43 0x53: the floor (fast, or FF14 by (type >> 4) - 2) |
 *   8 9 10 11: the four slopes | 12 13: the slopes split at the middle | 14: the diagonal (four selections) | 16-19: the ramps | 0x18 0x24, 0x25, 0x19 0x34, 0x35, 0x1A 0x44,
 *   0x45, 0x1B 0x54, 0x55: the eight diagonal slopes | 0x56 and above and the jump table's dead entries (0x14-0x17, 0x26-0x2F, 0x36-0x3F, 0x46-0x4F): return 0.
 * Hand mutations of the C this test fails are listed in the commit. */
#pragma GCC diagnostic ignored "-Woverride-init"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-label"

#include <setjmp.h>
#include <stdlib.h>
#include <signal.h>
#include "functest.h"
#include "fullimg.h"
#include "actorhit.h"
#include "bdmodel.h"

typedef struct {
    s16 box[6];
    u32 type;
    u16 c0, c2, c4;        /* the working position S+0xC0, 0xC2, 0xC4 */
    u16 r0, r1, r2;        /* the second record S+0xC8, 0xCA, 0xCC */
    u16 d0, d2, d4, d8, dc; /* S+0xD0, 0xD2, 0xD4, 0xD8, 0xDC */
    u16 f0, f2, f4, f8, fa, fc;
    u8 f6, ff;
    u16 s106, s108, s10a, s112, s116;
    u16 p124, p126, p128, p12a, p12c, p12e;
} BIn;

/* one change of a literal row: the image address (a scratchpad address), the value, the width */
typedef struct {
    u32 a;
    u16 v;
    u8 w;
} BChg;

typedef struct {
    BIn in;
    s32 ret;
    BChg ch[12];
} BFix;

#define CS(off, v) {(off), (u16)(v), 2}
#define CF(v) {0xFFu, (u16)(v), 1}
#define RNG CS(0xF2, 96), CS(0xFA, 214)
#define CLR3 CS(0x106, 0), CS(0x108, 0), CS(0x10A, 0)
#define F6S CS(0xF6, 0x0100)

/* the default scene G: box x 0..100, z 20..80, y 100..220 (ya yb), S+0x12E 4 and S+0x12C 6: lo = 96, hi = 214; the working position (30, 190, 40); the corrections start at
 * nonzero words so that every clear shows; everything else the sentinel or 0 */
#define BASE                                                                                                                                                \
    .box = {0, 100, 20, 80, 100, 220}, .c0 = 30, .c2 = 190, .c4 = 40, .r0 = 0x0111, .r1 = 0x0222, .r2 = 0x0333, .s106 = 0x0A06, .s108 = 0x0A08,             \
    .s10a = 0x0A0A, .s112 = 0x0112, .s116 = 0x0116, .p12c = 6, .p12e = 4
#define B(...) {BASE, __VA_ARGS__}
#define W .c0 = 50, .c2 = 150, .c4 = 50 /* the wall scenes: cy 150 is inside (96, 214), cx = cz = 50 */

static u32 bd_rng_state;
static u32 bd_rng(void) {
    bd_rng_state ^= bd_rng_state << 13;
    bd_rng_state ^= bd_rng_state >> 17;
    bd_rng_state ^= bd_rng_state << 5;
    return bd_rng_state;
}

static unsigned bd_fails;
static int bd_quiet;

#define BD_OK(c)                                                                                                                                            \
    do {                                                                                                                                                    \
        int bd_ok_ = (c) != 0;                                                                                                                              \
        if (!bd_ok_)                                                                                                                                        \
            bd_fails++;                                                                                                                                     \
        if (!bd_quiet)                                                                                                                                      \
            functest_check(bd_ok_, #c, __FILE__, __LINE__);                                                                                                 \
    } while (0)

static void bd_sentinels(u8 *img) {
    u32 i;

    for (i = 0; i < BD_AREA_LEN; i++)
        img[i] = (u8)(0xA0 | ((i * 5) & 0xF));
    for (i = 0; i < BD_SP_LEN; i++)
        img[BD_AREA_LEN + i] = (u8)(0xB0 | ((i * 3) & 0xF));
}

static void bd_snapshot(u8 *img, const BIn *in) {
    int i;

    bd_sentinels(img);
    for (i = 0; i < 6; i++)
        bd_w16(img, BD_BOX + 2u * (u32)i, (u16)in->box[i]);
    bd_w16(img, 0xC0, in->c0);
    bd_w16(img, 0xC2, in->c2);
    bd_w16(img, 0xC4, in->c4);
    bd_w16(img, 0xC8, in->r0);
    bd_w16(img, 0xCA, in->r1);
    bd_w16(img, 0xCC, in->r2);
    bd_w16(img, 0xD0, in->d0);
    bd_w16(img, 0xD2, in->d2);
    bd_w16(img, 0xD4, in->d4);
    bd_w16(img, 0xD8, in->d8);
    bd_w16(img, 0xDC, in->dc);
    bd_w16(img, 0xF0, in->f0);
    bd_w16(img, 0xF2, in->f2);
    bd_w16(img, 0xF4, in->f4);
    bd_w16(img, 0xF8, in->f8);
    bd_w16(img, 0xFA, in->fa);
    bd_w16(img, 0xFC, in->fc);
    img[bd_idx(0xF6)] = in->f6;
    img[bd_idx(0xFF)] = in->ff;
    bd_w16(img, 0x106, in->s106);
    bd_w16(img, 0x108, in->s108);
    bd_w16(img, 0x10A, in->s10a);
    bd_w16(img, 0x112, in->s112);
    bd_w16(img, 0x116, in->s116);
    bd_w16(img, 0x124, in->p124);
    bd_w16(img, 0x126, in->p126);
    bd_w16(img, 0x128, in->p128);
    bd_w16(img, 0x12A, in->p12a);
    bd_w16(img, 0x12C, in->p12c);
    bd_w16(img, 0x12E, in->p12e);
}

static s32 bd_call(const u8 *snap, u32 type, u8 *out) {
    s32 r;

    bd_load(snap);
    r = Map_part_collide((s16 *)(ps1ram + BD_BOX), type, 0x5A5A5A5A);
    bd_read(out);
    return r;
}

static int bd_nrows;

/* one literal row: `lit` is the expected image (a copy of the snapshot plus the changes) */
static void bd_row_img(const char *what, const BIn *in, s32 ret, const u8 *lit, const u8 *snap) {
    u8 mi[BD_LEN], ci[BD_LEN];
    int trap = 0;
    s32 mr, cr;

    memcpy(mi, snap, BD_LEN);
    mr = bd_model(mi, in->type, &trap);
    cr = bd_call(snap, in->type, ci);
    bd_nrows++;
    if (trap || mr != ret || cr != ret)
        fprintf(stderr, "%s: row %d (type 0x%X): literal %d model %d (trap %d) C %d\n", what, bd_nrows - 1, in->type, (int)ret, (int)mr, trap, (int)cr);
    BD_OK(!trap && mr == ret && cr == ret);
    if (!bd_quiet) {
        char tag[64];

        snprintf(tag, sizeof(tag), "%s row %d (type 0x%X)", what, bd_nrows - 1, in->type);
        fi_cmp(tag, "the model", lit, mi, 0, BD_LEN);
        fi_cmp(tag, "the C", lit, ci, 0, BD_LEN);
    }
    BD_OK(!fi_differs(lit, mi, BD_LEN));
    BD_OK(!fi_differs(lit, ci, BD_LEN));
    BD_OK(fi_control(lit, ci, mi, BD_LEN));
}

static void bd_row(const BFix *f) {
    u8 snap[BD_LEN], lit[BD_LEN];
    int k;

    bd_snapshot(snap, &f->in);
    memcpy(lit, snap, BD_LEN);
    for (k = 0; k < 12 && f->ch[k].w != 0; k++) {
        if (f->ch[k].w == 2)
            bd_w16(lit, f->ch[k].a, f->ch[k].v);
        else
            lit[bd_idx(f->ch[k].a)] = (u8)f->ch[k].v;
    }
    bd_row_img("Map_part_collide", &f->in, f->ret, lit, snap);
}

/* a row where nothing may change */
static void bd_row_same(const BIn *in, s32 ret) {
    u8 snap[BD_LEN];

    bd_snapshot(snap, in);
    bd_row_img("Map_part_collide", in, ret, snap, snap);
}

/* the model-only control: the same row with the broken model must fail the runner (quiet: the failures are expected) */
static void bd_control(const BFix *f) {
    unsigned before = bd_fails;
    int q = bd_quiet;
    int n = bd_nrows;

    bd_quiet = 1;
    bd_model_broken = 1;
    bd_row(f);
    bd_model_broken = 0;
    bd_quiet = q;
    bd_nrows = n;
    FT_CHECK(bd_fails > before);
    bd_fails = before;
}

/* Rows. Scene G (BASE) unless said; the wall scenes W (cx = cz = 50, cy = 150; lo 96, hi 214). RNG = F2 = lo, FA = hi stored after the range test. The callee effects are the
 * callees' own fixture rows (Map_edge_move.c etc.) moved to the working position (50, 150, 50): an x move by D0 = 100 and F0 = 80 (e0 = 30: C0 80, S+0x10C = -30, FF 1),
 * a z move by D4 and F4 = 80 (C4 80, S+0x110 = -30, FF 4); Map_wall_resolve_yz/FBE8: z/x wall (S+0x104/0x100 = -30, FF 4/1), y wall (e1 = lo - cy = -54: C2 = lo, S+0x102 = 54,
 * FF 0x20, result 1); Map_wall_resolve_diagonal mode 0 with F8 = 76, F4 = 94 (dx 30, dz 40: e0 19, e2 14: C0 69, C4 64, S+0x10C = -19, S+0x110 = -14, FF 4) and the three other modes
 * (F0 = 24 and FC = 6 take the other signs); Map_wall_resolve_corner mode 0 with F8 = 80, F4 = 90 (C0 = C4 = 80, FF 4). */
static const BFix fixtures[] = {
    /* ---- type 0 (and 0x20 0x30 0x40 0x50): only the y range test: lo 96 < cy < hi 214 ---- */
    {B(W, .type = 0x00), 1, {{0}}},
    {B(W, .type = 0x00, .c2 = 96), 0, {{0}}},
    {B(W, .type = 0x00, .c2 = 214), 0, {{0}}},
    {B(W, .type = 0x20, .c2 = 97), 1, {{0}}},
    {B(W, .type = 0x30, .c2 = 213), 1, {{0}}},
    {B(W, .type = 0x40, .c2 = 150), 1, {{0}}},
    {B(W, .type = 0x50, .c2 = 214), 0, {{0}}},
    {B(W, .type = 0x100), 1, {{0}}}, /* only the low byte is the type */
    {B(W, .type = 0xFFFFFF00u), 1, {{0}}},
    /* ---- 0x56 and above, and the dead entries of the jump table: result 0, nothing changes ---- */
    {B(W, .type = 0x56), 0, {{0}}},
    {B(W, .type = 0x156), 0, {{0}}},
    {B(W, .type = 0xFF), 0, {{0}}},
    {B(W, .type = 0x14), 0, {{0}}},
    {B(W, .type = 0x17), 0, {{0}}},
    {B(W, .type = 0x26), 0, {{0}}},
    {B(W, .type = 0x2F), 0, {{0}}},
    {B(W, .type = 0x36), 0, {{0}}},
    {B(W, .type = 0x3F), 0, {{0}}},
    {B(W, .type = 0x46), 0, {{0}}},
    {B(W, .type = 0x4F), 0, {{0}}},
    /* ---- type 1: F6 = 0, cy - lo = 4 < 8 and FF = 0: C2 = lo, F6 word 0x0100, the corrections cleared ---- */
    {B(W, .type = 1, .c2 = 100), 1, {RNG, CS(0xC2, 96), F6S, CLR3}},
    /* cy - lo = 8: F44C(1): x move (D0 100, F0 80): result 0: nothing else */
    {B(W, .type = 1, .c2 = 104, .d0 = 100, .f0 = 80), 1, {RNG, CS(0xC0, 80), CS(0x10C, 0xFFE2), CF(1)}},
    /* F6 byte 1: the call too */
    {B(W, .type = 1, .c2 = 100, .f6 = 1, .d0 = 100, .f0 = 80), 1, {RNG, CS(0xC0, 80), CS(0x10C, 0xFFE2), CF(1)}},
    /* FF 1: the call; the x move's b74 clears S+0x106 (FF & 3) and sets FF 1 */
    {B(W, .type = 1, .c2 = 100, .ff = 1, .d0 = 100, .f0 = 80), 1, {RNG, CS(0xC0, 80), CS(0x10C, 0xFFE2), CS(0x106, 0), CF(1)}},
    /* the y move (D2 100, e1 = 96 - 104 = -8, third = 1 & 1): result 1: S+0xF6 word 0x0100 (D2 >= 0), the corrections cleared */
    {B(W, .type = 1, .c2 = 104, .d2 = 100), 1, {RNG, CS(0xC2, 96), CS(0x102, 8), CF(0x20), F6S, CLR3}},
    /* ---- type 2: F44C(0): the x move, the z move ---- */
    {B(W, .type = 2, .d0 = 100, .f0 = 80), 1, {RNG, CS(0xC0, 80), CS(0x10C, 0xFFE2), CF(1)}},
    {B(W, .type = 2, .d4 = 100, .f4 = 80), 1, {RNG, CS(0xC4, 80), CS(0x110, 0xFFE2), CF(4)}},
    /* ---- type 3: D2 >= 0, or D2 < 0 and F6 = 0: the fast move; D2 < 0 and F6 != 0: F44C(3) ---- */
    {B(W, .type = 3, .d2 = 1), 1, {RNG, CS(0xC2, 96), F6S, CLR3}},
    {B(W, .type = 3, .d2 = -5), 1, {RNG, CS(0xC2, 96), F6S, CLR3}},
    /* F44C(3), D2 -100: e1 = F2 - cy = -54 (bit 1 of the flags: F2), the x move wins (|e0| 30 < 54): result 0 */
    {B(W, .type = 3, .d2 = -100, .f6 = 1, .d0 = 100, .f0 = 80), 1, {RNG, CS(0xC0, 80), CS(0x10C, 0xFFE2), CF(1)}},
    /* the y move (result 1): the corrections cleared, F6 untouched (D2 < 0) */
    {B(W, .type = 3, .d2 = -100, .f6 = 1), 1, {RNG, CS(0xC2, 96), CS(0x102, 54), CF(0x20), CLR3}},
    /* ---- type 0xF: C2 = hi ---- */
    {B(W, .type = 0x0F), 1, {RNG, CS(0xC2, 214), CLR3}},
    /* ---- types 4, 5: Map_wall_resolve_yz(mode 0 = F4, 1 = FC): the z wall (result 0: S+0x106 and 0x10A cleared, S+0x108 kept) ---- */
    {B(W, .type = 4, .d4 = 1, .f4 = 80), 1, {RNG, CS(0xC4, 80), CS(0x104, 0xFFE2), CF(4), CS(0x106, 0), CS(0x10A, 0)}},
    {B(W, .type = 5, .d4 = 1, .fc = 20), 1, {RNG, CS(0xC4, 20), CS(0x104, 30), CF(8), CS(0x106, 0), CS(0x10A, 0)}},
    /* the y wall (result 1; D2 >= 0: F6 word 0x0100; S+0x108 cleared too) */
    {B(W, .type = 4, .d2 = 1, .f4 = 200), 1, {RNG, CS(0xC2, 96), CS(0x102, 54), CF(0x20), F6S, CLR3}},
    /* no wall (D4 = 0, the y probe blocked by FF 0x20): the nearer edges (y: F2 96 is 4 below cy 100; z: FC 100 is 50 from 50): the y move on both records, result 1 with D2 < 0:
     * no F6 word; C2 96, S+0xCA 0x0222 - 4 = 0x021E */
    {B(W, .type = 4, .c0 = 50, .c2 = 100, .c4 = 50, .d2 = -1, .ff = 0x20, .f4 = 250, .fc = 100), 1, {RNG, CS(0xC2, 96), CS(0xCA, 0x021E), CF(0x20), CLR3}},
    /* ---- types 6, 7: Map_wall_resolve_xy(mode 0 = F8, 1 = F0): the x wall ---- */
    {B(W, .type = 6, .d0 = 1, .f8 = 80), 1, {RNG, CS(0xC0, 80), CS(0x100, 0xFFE2), CF(1), CS(0x106, 0), CS(0x10A, 0)}},
    {B(W, .type = 7, .d0 = 1, .f0 = 20), 1, {RNG, CS(0xC0, 20), CS(0x100, 30), CF(2), CS(0x106, 0), CS(0x10A, 0)}},
    {B(W, .type = 6, .d2 = 1, .f8 = 200), 1, {RNG, CS(0xC2, 96), CS(0x102, 54), CF(0x20), F6S, CLR3}},
    {B(W, .type = 7, .c2 = 100, .d2 = -1, .ff = 0x20, .f0 = 250, .f8 = 100), 1, {RNG, CS(0xC2, 96), CS(0xCA, 0x021E), CF(0x20), CLR3}},
    /* ---- types 0x1C .. 0x1F: Map_wall_resolve_corner modes 0 .. 3 (result 0: nothing cleared) ---- */
    {B(W, .type = 0x1C, .f8 = 80, .f4 = 90), 1, {RNG, CS(0xC0, 80), CS(0xC4, 80), CF(4)}},
    {B(W, .type = 0x1D, .f0 = 10, .f4 = 80), 1, {RNG, CS(0xC0, 20), CS(0xC4, 80), CF(4)}},
    {B(W, .type = 0x1E, .f8 = 80, .fc = 10), 1, {RNG, CS(0xC0, 80), CS(0xC4, 20), CF(8)}},
    {B(W, .type = 0x1F, .f0 = 10, .fc = 20), 1, {RNG, CS(0xC0, 20), CS(0xC4, 20), CF(8)}},
    /* the y move (result 1), D2 > 0: e1 = F2 - cy = -54, |e0| 100: F6 word 0x0100, cleared; D2 < 0: e1 = FA - cy = 64: C2 = hi, S+0x102 = -64, no F6 word */
    {B(W, .type = 0x1C, .d2 = 1, .f8 = 150, .f4 = 200), 1, {RNG, CS(0xC2, 96), CS(0x102, 54), CF(0x20), F6S, CLR3}},
    {B(W, .type = 0x1C, .d2 = -1, .f8 = 150, .f4 = 200), 1, {RNG, CS(0xC2, 214), CS(0x102, 0xFFC0), CF(0x20), CLR3}},
    /* ---- the diagonal walls. box x 0..100, z 0..100 (or 0..50), S+0x124/126/128/12A = 10; P1 = a * (x1 - x0), P2 = b * (z1 - z0) ----
     * 0x21 (z span 100): a = 10 + |D8| = 30, b = |DC| - 10; P2 < P1 with FF & 1: F8BC(0); P1 < P2 with FF & 8: FBE8(0); else FF14(mode 0) */
#define DW .box = {0, 100, 0, 100, 100, 220}, .p124 = 10, .p126 = 10, .p128 = 10, .p12a = 10, W
#define DW5 .box = {0, 100, 0, 50, 100, 220}, .p124 = 10, .p126 = 10, .p128 = 10, .p12a = 10, W
    {B(DW, .type = 0x21, .d8 = -20, .dc = 25, .ff = 1, .d4 = 1, .f4 = 80), 1, {RNG, CS(0xC4, 80), CS(0x104, 0xFFE2), CF(4), CS(0x106, 0), CS(0x10A, 0)}},
    {B(DW, .type = 0x21, .d8 = -20, .dc = -50, .ff = 8, .d0 = 1, .f8 = 80), 1, {RNG, CS(0xC0, 80), CS(0x100, 0xFFE2), CF(1), CS(0x106, 0), CS(0x10A, 0)}},
    {B(DW, .type = 0x21, .d8 = -20, .dc = 25, .f8 = 76, .f4 = 94), 1, {RNG, CS(0xC0, 69), CS(0xC4, 64), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CF(4)}},
    {B(DW, .type = 0x21, .d8 = -20, .dc = -50, .f8 = 76, .f4 = 94), 1, {RNG, CS(0xC0, 69), CS(0xC4, 64), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CF(4)}},
    {B(DW, .type = 0x22, .d8 = -20, .dc = 40, .f8 = 76, .f4 = 94), 1, {RNG, CS(0xC0, 69), CS(0xC4, 64), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CF(4)}},
    /* FF14 reaching the y move (D2 100: e1 = F2 - cy = -54; dx 300, dz 400: |e0| 192, |e2| 144): result 1, F6 word, cleared */
    {B(DW, .type = 0x21, .d8 = -20, .dc = 40, .d2 = 100, .f8 = 346, .f4 = 454), 1, {RNG, CS(0xC2, 96), CS(0x102, 54), CF(0x20), F6S, CLR3}},
    /* 0x31 (z span 50): a = |D8| - 10 = 30, b = |DC| - 10: P2 < P1 with FF & 2: F8BC(0); P1 < P2 with FF & 8: FBE8(1); else FF14(mode 1) */
    {B(DW5, .type = 0x31, .d8 = 40, .dc = 25, .ff = 2, .d4 = 1, .f4 = 80), 1, {RNG, CS(0xC4, 80), CS(0x104, 0xFFE2), CF(4), CS(0x106, 0), CS(0x10A, 0)}},
    {B(DW5, .type = 0x31, .d8 = 40, .dc = 80, .ff = 8, .d0 = 1, .f0 = 20), 1, {RNG, CS(0xC0, 20), CS(0x100, 30), CF(2), CS(0x106, 0), CS(0x10A, 0)}},
    {B(DW5, .type = 0x31, .d8 = 40, .dc = 25, .f0 = 24, .f4 = 94), 1, {RNG, CS(0xC0, 31), CS(0xC4, 64), CS(0x10C, 0x13), CS(0x110, 0xFFF2), CF(4)}},
    {B(DW5, .type = 0x31, .d8 = 40, .dc = 80, .f0 = 24, .f4 = 94), 1, {RNG, CS(0xC0, 31), CS(0xC4, 64), CS(0x10C, 0x13), CS(0x110, 0xFFF2), CF(4)}},
    {B(DW5, .type = 0x32, .d8 = 40, .dc = 70, .f0 = 24, .f4 = 94), 1, {RNG, CS(0xC0, 31), CS(0xC4, 64), CS(0x10C, 0x13), CS(0x110, 0xFFF2), CF(4)}},
    /* 0x41 (z span 100): a = 10 + |D8| = 30, b = 10 + |DC|: P2 < P1 with FF & 1: F8BC(1); P1 < P2 with FF & 4: FBE8(0); else FF14(mode 2) */
    {B(DW, .type = 0x41, .d8 = 20, .dc = -5, .ff = 1, .d4 = 1, .fc = 20), 1, {RNG, CS(0xC4, 20), CS(0x104, 30), CF(8), CS(0x106, 0), CS(0x10A, 0)}},
    {B(DW, .type = 0x41, .d8 = 20, .dc = 30, .ff = 4, .d0 = 1, .f8 = 80), 1, {RNG, CS(0xC0, 80), CS(0x100, 0xFFE2), CF(1), CS(0x106, 0), CS(0x10A, 0)}},
    {B(DW, .type = 0x41, .d8 = 20, .dc = -5, .f8 = 76, .fc = 6), 1, {RNG, CS(0xC0, 69), CS(0xC4, 36), CS(0x10C, 0xFFED), CS(0x110, 0x0E), CF(8)}},
    {B(DW, .type = 0x41, .d8 = 20, .dc = 30, .f8 = 76, .fc = 6), 1, {RNG, CS(0xC0, 69), CS(0xC4, 36), CS(0x10C, 0xFFED), CS(0x110, 0x0E), CF(8)}},
    {B(DW, .type = 0x42, .d8 = 20, .dc = -20, .f8 = 76, .fc = 6), 1, {RNG, CS(0xC0, 69), CS(0xC4, 36), CS(0x10C, 0xFFED), CS(0x110, 0x0E), CF(8)}},
    /* 0x51 (z span 50): a = 10 + |D8| = 30, b = |DC| - 10: P2 < P1 with FF & 2: F8BC(1); P1 < P2 with FF & 4: FBE8(1); else FF14(mode 3) */
    {B(DW5, .type = 0x51, .d8 = -20, .dc = 25, .ff = 2, .d4 = 1, .fc = 20), 1, {RNG, CS(0xC4, 20), CS(0x104, 30), CF(8), CS(0x106, 0), CS(0x10A, 0)}},
    {B(DW5, .type = 0x51, .d8 = -20, .dc = 80, .ff = 4, .d0 = 1, .f0 = 20), 1, {RNG, CS(0xC0, 20), CS(0x100, 30), CF(2), CS(0x106, 0), CS(0x10A, 0)}},
    {B(DW5, .type = 0x51, .d8 = -20, .dc = 25, .f0 = 24, .fc = 6), 1, {RNG, CS(0xC0, 31), CS(0xC4, 36), CS(0x10C, 0x13), CS(0x110, 0x0E), CF(8)}},
    {B(DW5, .type = 0x51, .d8 = -20, .dc = 80, .f0 = 24, .fc = 6), 1, {RNG, CS(0xC0, 31), CS(0xC4, 36), CS(0x10C, 0x13), CS(0x110, 0x0E), CF(8)}},
    {B(DW5, .type = 0x52, .d8 = -20, .dc = -70, .f0 = 24, .fc = 6), 1, {RNG, CS(0xC0, 31), CS(0xC4, 36), CS(0x10C, 0x13), CS(0x110, 0x0E), CF(8)}},
    /* ---- 0x23 (0x33 0x43 0x53): D2 >= 0: C2 = lo, F6 word 0x0100 (nothing cleared); D2 < 0: FF14 mode (type >> 4) - 2 ---- */
    {B(W, .type = 0x23), 1, {RNG, CS(0xC2, 96), F6S}},
    {B(W, .type = 0x33, .d2 = 1), 1, {RNG, CS(0xC2, 96), F6S}},
    {B(W, .type = 0x43, .d2 = 0x7FFF), 1, {RNG, CS(0xC2, 96), F6S}},
    {B(W, .type = 0x53), 1, {RNG, CS(0xC2, 96), F6S}},
    {B(W, .type = 0x23, .d2 = -1, .f8 = 76, .f4 = 94), 1, {RNG, CS(0xC0, 69), CS(0xC4, 64), CS(0x10C, 0xFFED), CS(0x110, 0xFFF2), CF(4)}},
    {B(W, .type = 0x33, .d2 = -1, .f0 = 24, .f4 = 94), 1, {RNG, CS(0xC0, 31), CS(0xC4, 64), CS(0x10C, 0x13), CS(0x110, 0xFFF2), CF(4)}},
    {B(W, .type = 0x43, .d2 = -1, .f8 = 76, .fc = 6), 1, {RNG, CS(0xC0, 69), CS(0xC4, 36), CS(0x10C, 0xFFED), CS(0x110, 0x0E), CF(8)}},
    {B(W, .type = 0x53, .d2 = -1, .f0 = 24, .fc = 6), 1, {RNG, CS(0xC0, 31), CS(0xC4, 36), CS(0x10C, 0x13), CS(0x110, 0x0E), CF(8)}},
    /* FF14 y move (result 1): D2 < 0: e1 = FA - cy = 64, |e0| 192, |e2| 144: C2 = hi, S+0x102 = -64, no F6 word */
    {B(W, .type = 0x23, .d2 = -1, .f8 = 346, .f4 = 454), 1, {RNG, CS(0xC2, 214), CS(0x102, 0xFFC0), CF(0x20), CLR3}},
};

/* the slopes, ramps and diagonal slopes: scene G with the position set per row; no callee unless said. lo = 96, hi = 214, ya 100, yb 220, dy 120, x 0..100 (dx 100), z 20..80 (dz 60). */
static const BFix fixtures2[] = {
    /* ---- the entry step (F6 = 0, FF & mask, cy - lo < 0x20): C2 = lo, S+0x108 = 0, FF = 0x20, S+0x106 = S+0x112 (0x0112), S+0x10A = S+0x116 (0x0116), result 1.
     * The masks: type 8: 8, 9: 4, 10: 1, 11: 2, 0x18 0x24: 9, 0x25: 6, 0x19 0x34: 0xA, 0x35: 5, 0x1A 0x44: 5, 0x45: 0xA, 0x1B 0x54: 6, 0x55: 9 ---- */
#define STEP(t, m) {B(.type = (t), .c2 = 100, .ff = (m)), 1, {CS(0xC2, 96), CS(0x108, 0), CF(0x20), CS(0x106, 0x0112), CS(0x10A, 0x0116)}}
    STEP(8, 8), STEP(9, 4), STEP(10, 1), STEP(11, 2), STEP(0x18, 9), STEP(0x24, 9), STEP(0x25, 6), STEP(0x19, 0xA), STEP(0x34, 0xA), STEP(0x35, 5), STEP(0x1A, 5),
    STEP(0x44, 5), STEP(0x45, 0xA), STEP(0x1B, 6), STEP(0x54, 6), STEP(0x55, 9),
    /* the step is refused outside the range: cy = lo (0), and with FF = 0 the slope runs (below) */
    {B(.type = 8, .c2 = 96, .ff = 8), 0, {{0}}},
    /* (cy 214: not below lo + 0x20: the slope runs and moves the edge F4 by q = 60 * (220 - 214) / 120 = 3, the finish refuses: result 0) */
    {B(.type = 8, .c2 = 214, .ff = 8, .f6 = 0), 0, {CS(0xF4, 3)}},
    /* ---- type 8 (z, edge F4): t1 = 120, t0 = 100 + 120 * (z1 - cz = 40) / 60 = 180; cy 190: t0 - 4 = 176 < 190, 14 below; F4 -60: lim = cz - F4 = 100 > cy - lo = 94: near:
     * q = 60 * (220 - 190) / 120 = 15, F4 = -45; C2 = 176, S+0x108 = 0, result 1 ---- */
    {B(.type = 8, .f4 = -60), 1, {CS(0xF4, 0xFFD3), CS(0xC2, 176), CS(0x108, 0)}},
    /* cz 90 > z1: t0 = 100 + 120 * (80 - 90) / 60 = 80 < ya: 100; t0 - 4 = 96; cy 105: q = 60 * 115 / 120 = 57, F4 = 50 + 57 = 107, lim = 90 - 50 = 40 > 9; C2 = 96 */
    {B(.type = 8, .c4 = 90, .c2 = 105, .f4 = 50), 1, {CS(0xF4, 107), CS(0xC2, 96), CS(0x108, 0)}},
    /* the call: F4 -20: lim 60 <= 94: F4 = -20 + 15 = -5; F2 = t0 - 4 = 176, FA = hi; F44C(0x63): e1 = 176 - 190 = -14 (D0 = D4 = 0: y move), result 1: C2 176, S+0x102 14, FF 0x20,
     * the corrections cleared, F6 word 0x0100 (D2 = 0) */
    {B(.type = 8, .f4 = -20), 1, {CS(0xF4, 0xFFFB), CS(0xF2, 176), CS(0xFA, 214), CS(0xC2, 176), CS(0x102, 14), CF(0x20), CLR3, F6S}},
    /* cy 170 <= t0 - 4: the finish refuses (result 0) after the edge moved: q = 60 * 50 / 120 = 25: F4 = -60 + 25 = -35 */
    {B(.type = 8, .c2 = 170, .f4 = -60), 0, {CS(0xF4, 0xFFDD)}},
    /* cy 214 = hi: refused: q = 60 * 6 / 120 = 3: F4 = -57 */
    {B(.type = 8, .c2 = 214, .f4 = -60), 0, {CS(0xF4, 0xFFC7)}},
    /* ---- type 9 (z, edge FC, cz - z0 = 20): t0 = 100 + 120 * 20 / 60 = 140; cy 150: t0 - 4 = 136, 14 below; FC 100: lim = FC - cz = 60 > 54: near; q = 60 * 70 / 120 = 35: FC = 65 ---- */
    {B(.type = 9, .c2 = 150, .fc = 100), 1, {CS(0xFC, 65), CS(0xC2, 136), CS(0x108, 0)}},
    /* ---- type 10 (x, edge F8, cx - x0 = 30): t0 = 100 + 120 * 30 / 100 = 136; cy 145: t0 - 4 = 132; F8 100: lim = 100 - 30 = 70 > 49; q = 100 * 75 / 120 = 62, F8 = 38 ---- */
    {B(.type = 10, .c2 = 145, .f8 = 100), 1, {CS(0xF8, 38), CS(0xC2, 132), CS(0x108, 0)}},
    /* the call for the x slopes: flag 0x53 (t1 = 0x10): F8 60: lim 30 <= 49: F8 = 60 - 62 = -2; F2 = 132, F44C(0x53): e1 = 132 - 145 = -13: y move; C2 132, S+0x102 13 */
    {B(.type = 10, .c2 = 145, .f8 = 60), 1, {CS(0xF8, 0xFFFE), CS(0xF2, 132), CS(0xFA, 214), CS(0xC2, 132), CS(0x102, 13), CF(0x20), CLR3, F6S}},
    /* ---- type 11 (x, edge F0, x1 - cx = 70): t0 = 100 + 120 * 70 / 100 = 184; cy 190: t0 - 4 = 180; F0 -70: lim = cx - F0 = 100 > 94; q = 100 * 30 / 120 = 25: F0 = -45 ---- */
    {B(.type = 11, .f0 = -70), 1, {CS(0xF0, 0xFFD3), CS(0xC2, 180), CS(0x108, 0)}},
    /* ---- type 12 (z, split at the middle z0 + 30 = 50): a3 = 2 * ya - yb - q = -20 (q = 0), a0 = yb - a3 = 240. cz 40 < 50 (the F4 side): t0 = -20 + 240 * (z1 - cz = 40) / 60 = 140;
     * cy 150: t0 - 4 = 136; q = 60 * 70 / 240 = 17: F4 = -40 + 17 = -23; lim = cz - F4 = 63 > 54: near ---- */
    {B(.type = 12, .c2 = 150, .f4 = -40), 1, {CS(0xF4, 0xFFE9), CS(0xC2, 136), CS(0x108, 0)}},
    /* cz 50 (not below the middle: the FC side): t0 = -20 + 240 * 30 / 60 = 100; t0 - 4 = 96, cy 100; q = 60 * 120 / 240 = 30 -> hmm 28: 60 * (220 - 105) / 240 = 28 with cy 105; FC 100: FC = 72 */
    {B(.type = 12, .c4 = 50, .c2 = 105, .fc = 100), 1, {CS(0xFC, 72), CS(0xC2, 96), CS(0x108, 0)}},
    /* ---- type 13 (x, split at 50): cx 60 > 50 (the F8 side): t0 = -20 + 240 * 60 / 100 = 124; cy 130: t0 - 4 = 120; q = 100 * 90 / 240 = 37: F8 = 150 - 37 = 113; lim = F8 - cx = 53 > 34 ---- */
    {B(.type = 13, .c0 = 60, .c2 = 130, .f8 = 150), 1, {CS(0xF8, 113), CS(0xC2, 120), CS(0x108, 0)}},
    /* cx 50 (not above the middle: the F0 side): t0 = -20 + 240 * 50 / 100 = 100; t0 - 4 = 96; cy 100: q = 100 * 120 / 240 = 50: F0 = -30 + 50 = 20; lim = 50 - (-30) = 80 > 4 */
    {B(.type = 13, .c0 = 50, .c2 = 100, .f0 = -30), 1, {CS(0xF0, 20), CS(0xC2, 96), CS(0x108, 0)}},
    /* ---- type 14 (diagonal): a3 = -20, v1 = yb - a3 = 240; p1 = x0 + (cz - z0) * 100 / 60, p2 = x0 + (z1 - cz) * 100 / 60; the selection 2 * (cx < p1) + (cx < p2):
     * selection 0 (cz 50, p1 = p2 = 50, cx 70): t0 = -20 + 240 * 70 / 100 = 148; cy 150: t0 - 4 = 144; q = 100 * 70 / 240 = 29: F8 = 140 - 29 = 111, lim = F8 - cz = 61 > 54 ---- */
    {B(.type = 14, .c0 = 70, .c2 = 150, .c4 = 50, .f8 = 140), 1, {CS(0xF8, 111), CS(0xC2, 144), CS(0x108, 0)}},
    /* selection 1 (cz 30: p1 = 16, p2 = 83, cx 40): t0 = -20 + 240 * (80 - 30) / 60 = 180; cy 190: 176; q = 60 * 30 / 240 = 7: F4 = -80 + 7 = -73; lim = cz - F4 = 103 > 94 */
    {B(.type = 14, .c0 = 40, .c2 = 190, .c4 = 30, .f4 = -80), 1, {CS(0xF4, 0xFFB7), CS(0xC2, 176), CS(0x108, 0)}},
    /* selection 2 (cz 70: p1 = 83, p2 = 16, cx 40): t0 = -20 + 240 * (70 - 20) / 60 = 180; cy 190; q = 7: FC = 100 - 7 = 93; lim = cz + FC = 163 > 94 (the asm adds) */
    {B(.type = 14, .c0 = 40, .c2 = 190, .c4 = 70, .fc = 100), 1, {CS(0xFC, 93), CS(0xC2, 176), CS(0x108, 0)}},
    /* selection 3 (cz 50, cx 30 < 50): t0 = -20 + 240 * (100 - 30) / 100 = 148; cy 150: 144; q = 29: F0 = -60 + 29 = -31; lim = cx - F0 = 61 > 54 */
    {B(.type = 14, .c0 = 30, .c2 = 150, .c4 = 50, .f0 = -60), 1, {CS(0xF0, 0xFFE1), CS(0xC2, 144), CS(0x108, 0)}},
    /* ---- the ramps 16 .. 19: a3 = ya (q = 0), a0 = yb - a3 = 120; t0 = a3 + a0 * (span part) / (span), capped at yb; the new y = t0 - 6 + 1 when lo < cy < t0 - 6 ---- */
    {B(.type = 16, .c4 = 40, .c2 = 120), 1, {CS(0xC2, 175), CLR3}},  /* t0 = 100 + 120 * (80 - 40) / 60 = 180, 174 */
    {B(.type = 17, .c4 = 40, .c2 = 120), 1, {CS(0xC2, 135), CLR3}},  /* t0 = 100 + 120 * (40 - 20) / 60 = 140, 134 */
    {B(.type = 18, .c0 = 30, .c2 = 120), 1, {CS(0xC2, 131), CLR3}},  /* t0 = 100 + 120 * 30 / 100 = 136, 130 */
    {B(.type = 19, .c0 = 30, .c2 = 120), 1, {CS(0xC2, 179), CLR3}},  /* t0 = 100 + 120 * 70 / 100 = 184, 178 */
    {B(.type = 16, .c4 = -60, .c2 = 120), 1, {CS(0xC2, 215), CLR3}}, /* t0 = 100 + 120 * 140 / 60 = 380, capped at 220, 214 */
    {B(.type = 16, .c4 = 40, .c2 = 200), 0, {{0}}},                  /* cy 200 >= 174: refused */
    {B(.type = 16, .c4 = 40, .c2 = 96), 0, {{0}}},                   /* cy = lo: refused */
    /* ---- the eight diagonal slopes. cx 30, cz 40: num = (cx - x0) + (z1 - cz) = 70 (0x18, 0x24, 0x25), cy 190 or 140; other bodies set their own position. lim = min of the two
     * edge distances, here 120 > cy - lo; the skip types (0x18 .. 0x1B) finish with t0 alone; the others first move both edges by q2 = 100 * a3 / 120, q3 = 60 * a3 / 120
     * (a3 = yb - cy) ---- */
    /* 0x18: t0 = 100 + 120 * 70 / 100 = 184, 180 */
    {B(.type = 0x18, .f8 = 150, .f4 = -80), 1, {CS(0xC2, 180), CS(0x108, 0)}},
    /* 0x24: a3 = 30: q2 = 25: F8 = 125; q3 = 15: F4 = -65 */
    {B(.type = 0x24, .f8 = 150, .f4 = -80), 1, {CS(0xF8, 125), CS(0xF4, 0xFFBF), CS(0xC2, 180), CS(0x108, 0)}},
    /* 0x25 (up): t0 = 220 - 84 = 136, 132; cy 140: a3 = 80: q2 = 66: F8 = 84; q3 = 40: F4 = -40 */
    {B(.type = 0x25, .c2 = 140, .f8 = 150, .f4 = -80), 1, {CS(0xF8, 84), CS(0xF4, 0xFFD8), CS(0xC2, 132), CS(0x108, 0)}},
    /* 0x19 / 0x34 (x edge F0, z edge F4): cx 60, cz 60: num = (x1 - cx) + (z1 - cz) = 60: t0 = 100 + 72 = 172, 168; cy 180: lim = 110 > 84; skip / a3 = 40: q2 = 33: F0 = -17; q3 = 20: F4 = -30 */
    {B(.type = 0x19, .c0 = 60, .c4 = 60, .c2 = 180, .f0 = -50, .f4 = -50), 1, {CS(0xC2, 168), CS(0x108, 0)}},
    {B(.type = 0x34, .c0 = 60, .c4 = 60, .c2 = 180, .f0 = -50, .f4 = -50), 1, {CS(0xF0, 0xFFEF), CS(0xF4, 0xFFE2), CS(0xC2, 168), CS(0x108, 0)}},
    /* 0x35 (up): num = 60: t0 = 220 - 72 = 148, 144; cy 150: a3 = 70: q2 = 58: F0 = 8; q3 = 35: F4 = -15 */
    {B(.type = 0x35, .c0 = 60, .c4 = 60, .c2 = 150, .f0 = -50, .f4 = -50), 1, {CS(0xF0, 8), CS(0xF4, 0xFFF1), CS(0xC2, 144), CS(0x108, 0)}},
    /* 0x1A / 0x44 (x edge F8, z edge FC): cx 30, cz 50: num = (cx - x0) + (cz - z0) = 60: 168 (cy 180); a1 = min(F8 - cx, FC - cz) = 100 > 84: skip / q2 = 33: F8 = 117; q3 = 20: FC = 130 */
    {B(.type = 0x1A, .c0 = 30, .c4 = 50, .c2 = 180, .f8 = 150, .fc = 150), 1, {CS(0xC2, 168), CS(0x108, 0)}},
    {B(.type = 0x44, .c0 = 30, .c4 = 50, .c2 = 180, .f8 = 150, .fc = 150), 1, {CS(0xF8, 117), CS(0xFC, 130), CS(0xC2, 168), CS(0x108, 0)}},
    /* 0x45 (up): num 60: 148 -> 144; cy 150: q2 = 58: F8 = 92; q3 = 35: FC = 115 */
    {B(.type = 0x45, .c0 = 30, .c4 = 50, .c2 = 150, .f8 = 150, .fc = 150), 1, {CS(0xF8, 92), CS(0xFC, 115), CS(0xC2, 144), CS(0x108, 0)}},
    /* 0x1B / 0x54 (x edge F0, z edge FC): cx 60, cz 40: num = (x1 - cx) + (cz - z0) = 60: 168 (cy 180): skip / q2 = 33: F0 = -17; q3 = 20: FC = 130 */
    {B(.type = 0x1B, .c0 = 60, .c4 = 40, .c2 = 180, .f0 = -50, .fc = 150), 1, {CS(0xC2, 168), CS(0x108, 0)}},
    {B(.type = 0x54, .c0 = 60, .c4 = 40, .c2 = 180, .f0 = -50, .fc = 150), 1, {CS(0xF0, 0xFFEF), CS(0xFC, 130), CS(0xC2, 168), CS(0x108, 0)}},
    /* 0x55 (up): 148 -> 144; cy 150: q2 = 58: F0 = 8; q3 = 35: FC = 115 */
    {B(.type = 0x55, .c0 = 60, .c4 = 40, .c2 = 150, .f0 = -50, .fc = 150), 1, {CS(0xF0, 8), CS(0xFC, 115), CS(0xC2, 144), CS(0x108, 0)}},
    /* the diagonal slope's call (flag 0x73): 0x24 with F8 50: lim = 20 <= 94: F8 = 25, F4 = -65; F2 = 180: e1 = 180 - 190 = -10: y move, result 1: C2 180, S+0x102 10, F6 word */
    {B(.type = 0x24, .f8 = 50, .f4 = -80), 1, {CS(0xF8, 25), CS(0xF4, 0xFFBF), CS(0xF2, 180), CS(0xFA, 214), CS(0xC2, 180), CS(0x102, 10), CF(0x20), CLR3, F6S}},
};

/* every wall type: the y range refuses at cy = lo and at cy = hi, nothing changes */
static const u8 wall_types[] = {1, 2, 3, 0xF, 4, 5, 6, 7, 0x1C, 0x1D, 0x1E, 0x1F, 0x21, 0x22, 0x23, 0x31, 0x32, 0x33, 0x41, 0x42, 0x43, 0x51, 0x52, 0x53};

static void bd_range_rows(void) {
    unsigned i;

    for (i = 0; i < sizeof(wall_types); i++) {
        BIn lo = {BASE, W}, hi = {BASE, W};

        lo.type = hi.type = wall_types[i];
        lo.c2 = 96;
        hi.c2 = 214;
        bd_row_same(&lo, 0);
        bd_row_same(&hi, 0);
    }
}

/* ---- the random cases ---- */
static int bd_dead(u32 t) {
    return (t >= 20 && t <= 23) || (t >= 38 && t <= 47) || (t >= 54 && t <= 63) || (t >= 70 && t <= 79);
}
static u32 bd_r(u32 n) {
    return bd_rng() % n;
}
static s32 bd_rs(s32 lo, s32 hi) {
    return lo + (s32)bd_r((u32)(hi - lo + 1));
}
static s32 bd_iabs(s32 v) {
    return v < 0 ? -v : v;
}

static BIn bd_random(void) {
    static const u8 FFV[] = {0, 0, 1, 2, 3, 4, 5, 6, 8, 9, 0xA, 0xC, 0x10, 0x20, 0x30, 0xFF};
    BIn in;
    u32 t, k;
    s32 lo, hi, x0, x1, z0, z1, ya, yb, cy, a, dx, dz, fam;

    memset(&in, 0, sizeof(in));
    k = bd_r(100);
    if (k < 4) {
        t = 0x56 + bd_r(0xAA);
    } else if (k < 8) {
        do
            t = bd_r(0x56);
        while (!bd_dead(t));
    } else {
        do
            t = bd_r(0x56);
        while (bd_dead(t));
    }
    in.type = t | (bd_r(8) == 0 ? bd_r(0x100) << 8 : 0) | (bd_r(16) == 0 ? bd_rng() & 0xFFFF0000u : 0);
    x0 = bd_rs(-120, 120);
    x1 = x0 + (bd_r(12) == 0 ? bd_rs(-100, 0) : bd_rs(1, 200));
    z0 = bd_rs(-120, 120);
    z1 = z0 + (bd_r(12) == 0 ? bd_rs(-100, 0) : bd_rs(1, 200));
    ya = bd_rs(-100, 100);
    yb = ya + (bd_r(12) == 0 ? bd_rs(-50, 0) : bd_rs(0, 250));
    in.box[0] = (s16)x0;
    in.box[1] = (s16)x1;
    in.box[2] = (s16)z0;
    in.box[3] = (s16)z1;
    in.box[4] = (s16)ya;
    in.box[5] = (s16)yb;
    in.p12e = (u16)bd_rs(0, 8);
    in.p12c = (u16)bd_rs(0, 8);
    in.p124 = (u16)bd_rs(-40, 40);
    in.p126 = (u16)bd_rs(-40, 40);
    in.p128 = (u16)bd_rs(-40, 40);
    in.p12a = (u16)bd_rs(-40, 40);
    lo = ya - (s16)in.p12e;
    hi = yb - (s16)in.p12c;
    k = bd_r(100);
    if (k < 25)
        cy = lo + 1 + (s32)bd_r(0x24);
    else if (k < 80 && hi - lo > 2)
        cy = lo + 1 + (s32)bd_r((u32)(hi - lo - 1));
    else if (k < 90)
        cy = bd_rs(lo - 3, lo + 3);
    else
        cy = bd_rs(hi - 3, hi + 3);
    in.c2 = (u16)cy;
    in.c0 = (u16)bd_rs((x0 < x1 ? x0 : x1) - 30, (x0 < x1 ? x1 : x0) + 30);
    in.c4 = (u16)bd_rs((z0 < z1 ? z0 : z1) - 30, (z0 < z1 ? z1 : z0) + 30);
    in.r0 = (u16)bd_rng();
    in.r1 = (u16)bd_rng();
    in.r2 = (u16)bd_rng();
    in.f0 = (u16)(bd_r(4) == 0 ? (s32)bd_rng() : (s16)in.c0 + bd_rs(-150, 150));
    in.f8 = (u16)(bd_r(4) == 0 ? (s32)bd_rng() : (s16)in.c0 + bd_rs(-150, 150));
    in.f4 = (u16)(bd_r(4) == 0 ? (s32)bd_rng() : (s16)in.c4 + bd_rs(-150, 150));
    in.fc = (u16)(bd_r(4) == 0 ? (s32)bd_rng() : (s16)in.c4 + bd_rs(-150, 150));
    in.f2 = (u16)(s16)(cy + bd_rs(-100, 100));
    in.fa = (u16)(s16)(cy + bd_rs(-100, 100));
    k = bd_r(10);
    in.d0 = (u16)(k < 3 ? 0 : k < 5 ? bd_rs(-3, 3) : bd_rs(-300, 300));
    k = bd_r(10);
    in.d2 = (u16)(k < 3 ? 0 : k < 5 ? bd_rs(-3, 3) : bd_rs(-300, 300));
    k = bd_r(10);
    in.d4 = (u16)(k < 3 ? 0 : k < 5 ? bd_rs(-3, 3) : bd_rs(-300, 300));
    in.d8 = (u16)bd_rs(-60, 60);
    in.dc = (u16)bd_rs(-60, 60);
    in.ff = bd_r(4) == 0 ? (u8)bd_rng() : FFV[bd_r(sizeof(FFV))];
    in.f6 = bd_r(4) == 0 ? (u8)(1 + bd_r(255)) : 0;
    in.s106 = (u16)bd_rng();
    in.s108 = (u16)bd_rng();
    in.s10a = (u16)bd_rng();
    in.s112 = (u16)bd_rng();
    in.s116 = (u16)bd_rng();
    /* the diagonal walls: sometimes equal products (a tie): equal spans and b = a */
    fam = (s32)(t >> 4);
    if ((t & 0xF) == 1 || (t & 0xF) == 2) {
        if (fam >= 2 && fam <= 5 && bd_r(5) == 0) {
            dx = x1 - x0;
            dz = z1 - z0;
            if (dx > 0 && dz > 0 && bd_r(2) == 0) {
                in.box[3] = (s16)(z0 + dx);
                dz = dx;
            }
            a = fam == 3 ? bd_iabs((s16)in.d8) - (s16)in.p124 : (s16)in.p126 + bd_iabs((s16)in.d8);
            if (dz == dx || (dz != 0 && (a * dx) % dz == 0)) {
                s32 b = dz == dx ? a : a * dx / dz;
                s32 m = fam == 4 ? b - (s16)in.p12a : b + (s16)in.p128;

                if (m >= 0 && m < 32000)
                    in.dc = (u16)(bd_r(2) ? m : -m);
            }
        }
    }
    return in;
}

static int bd_ncalls, bd_ntrap;
static sigjmp_buf bd_jmp;
static volatile sig_atomic_t bd_armed;

/* a division trap that nothing predicted: the model's own divisions and Map_wall_resolve_diagonal's denominator (the model reaches that callee for real) set the model's trap flag before
 * anything is run (bd_ff14_trap, bdmodel.h), so a trap that still happens, in the model or in the C, is a failed check, never a skipped input. The handler only gets back to the
 * check; a sanitized build stops at the division itself, which is a failure too. */
static void bd_on_fpe(int sig) {
    (void)sig;
    if (bd_armed)
        siglongjmp(bd_jmp, 1);
    signal(SIGFPE, SIG_DFL);
}

/* control only: raise a division trap in the production phase, after a model run that did not trap */
static int bd_inject_prod_fpe;

static void bd_case(const BIn *in, u32 res) {
    u8 snap[BD_LEN], want[BD_LEN], got[BD_LEN];
    int trap = 0;
    s32 mr, cr;

    (void)res;
    bd_snapshot(snap, in);
    memcpy(want, snap, BD_LEN);
    if (sigsetjmp(bd_jmp, 1) != 0) {
        bd_armed = 0;
        if (!bd_quiet)
            fprintf(stderr, "Map_part_collide: type 0x%X: the model trapped without its trap flag\n", in->type);
        BD_OK(0);
        return;
    }
    bd_armed = 1;
    mr = bd_model(want, in->type, &trap);
    bd_armed = 0;
    if (trap) {
        bd_ntrap++;
        return;
    }
    /* the production call has its own region: the model did not trap, so a trap in the C is a failed check, never a skipped input */
    if (sigsetjmp(bd_jmp, 1) != 0) {
        bd_armed = 0;
        if (!bd_quiet)
            fprintf(stderr, "Map_part_collide: type 0x%X: the C trapped where the model did not\n", in->type);
        BD_OK(0);
        return;
    }
    bd_armed = 1;
    if (bd_inject_prod_fpe)
        raise(SIGFPE);
    cr = bd_call(snap, in->type, got);
    bd_armed = 0;
    bd_ncalls++;
    if (cr != mr || memcmp(got, want, BD_LEN) != 0)
        fprintf(stderr, "Map_part_collide: type 0x%X box (%d %d %d %d %d %d) C (%d %d %d): got %d want %d (image %s)\n", in->type, in->box[0], in->box[1], in->box[2],
                in->box[3], in->box[4], in->box[5], (s16)in->c0, (s16)in->c2, (s16)in->c4, (int)cr, (int)mr, memcmp(got, want, BD_LEN) == 0 ? "same" : "differs");
    BD_OK(cr == mr && memcmp(got, want, BD_LEN) == 0);
}

/* the production-phase trap control: a trap raised in the C after a non-trapping model run must fail the case (not count as a skipped input), the model and the
 * expectation untouched; a case whose model traps stays a skip */
static void bd_trap_control(void) {
    BIn in = fixtures[20].in; /* a literal row: its model does not trap */
    unsigned before = bd_fails;
    int q = bd_quiet, nt = bd_ntrap, nc = bd_ncalls;

    bd_quiet = 1;
    bd_inject_prod_fpe = 1;
    bd_case(&in, 0);
    bd_inject_prod_fpe = 0;
    bd_quiet = q;
    FT_CHECK(bd_fails == before + 1); /* a model trap on this input would be a skip and leave it unchanged: the input must not be one */
    FT_CHECK(bd_ntrap == nt && bd_ncalls == nc);
    bd_fails = before;
}

/* the paths the random sweeps do not have to reach: the asm's unreachable code after the type-14 selection (D044, D060: a1 outside 0..3) */
static int bd_optional(int p) {
    return p == P_S14_UNREACH;
}

void functest_Map_part_collide(void) {
    int i, missing = 0;
    int nrows = (int)(sizeof(fixtures) / sizeof(fixtures[0])), nrows2 = (int)(sizeof(fixtures2) / sizeof(fixtures2[0]));

    signal(SIGFPE, bd_on_fpe);
    bd_rng_state = 0xBDC8u;
    bd_nrows = 0;
    memset(bd_paths, 0, sizeof(bd_paths));
    for (i = 0; i < nrows; i++)
        bd_row(&fixtures[i]);
    for (i = 0; i < nrows2; i++)
        bd_row(&fixtures2[i]);
    bd_range_rows();
    FT_CHECK(bd_nrows == nrows + nrows2 + 2 * (int)sizeof(wall_types));
    bd_trap_control();
    bd_control(&fixtures[20]); /* the type-1 fast row ends in the shared tail (S+0x106..0x10A cleared) */
    fprintf(stderr, "Map_part_collide: %d rows\n", bd_nrows);
    if (getenv("BDC8_ROWPATHS"))
        for (i = 0; i < BD_NPATHS; i++)
            if (bd_paths[i] == 0)
                fprintf(stderr, "Map_part_collide: not in a fixture row: %s\n", bd_pnames[i]);
    memset(bd_paths, 0, sizeof(bd_paths));
    bd_ncalls = bd_ntrap = 0;
    for (i = 0; i < 400000; i++) {
        BIn in = bd_random();

        bd_case(&in, 0);
    }
    for (i = 0; i < BD_NPATHS; i++)
        if (bd_paths[i] < 10 && !bd_optional(i)) {
            fprintf(stderr, "Map_part_collide: path %s reached only %d times\n", bd_pnames[i], bd_paths[i]);
            missing++;
        }
    FT_CHECK(missing == 0);
    FT_CHECK(bd_ncalls > 200000);
    signal(SIGFPE, SIG_DFL);
    fprintf(stderr, "Map_part_collide: %d cases (%d skipped as traps)\n", bd_ncalls, bd_ntrap);
}
