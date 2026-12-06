/* DATA-OK: test file, not game data (synthetic vectors; the rows' numbers are hand-derived). */
/* Equivalence test of `Math_steer_direction` (FUNCTIONAL until m7-sbsscut1, MATCHING since; kept as the PC side's evidence) (src/main/actor_anim.c; asm: asm/us/main/nonmatchings/actor_anim/Math_steer_direction.s of the matching build's
 * split, 0x2B8 bytes): Math_steer_direction(out, dir, cur, a, b) steers the direction dir towards cur (halfword vectors) and returns out. From the asm:
 *   - dot = dir . cur from three halfword multiplies, added in 32 bits, shifted left by 4; **signed** `slt dot, b`: with dot >= b the 8 bytes of dir are copied to out
 *     (the pad halfword too: two word loads lwl/lwr, then two word stores swl/swr, so an out that overlaps dir gets the original dir) and nothing else is touched;
 *   - else, in the asm's order: the matrix halfword D_80098580 = the cur.vx loaded at entry, then D_80098586 and D_8009858C = cur.vy and cur.vz **loaded now**; the 32-bit
 *     vectors D_8009860C and D_8009861C = dir and cur, each halfword **loaded just before its word store** (sw of the sign-extended halfword: the word store of vx
 *     overwrites the halfword vy of a dir that lies on it, and so on: dir and cur are read again after every store); P = D_8009863C = OuterProduct12(dir, cur),
 *     Q = D_8009864C = OuterProduct12(cur, P); P and Q are loaded (six words); the SVECTORs D_800985FC = (a, 0, hi) and D_80098604 = (-a, 0, hi) with hi = the high
 *     halfword of b (srl 16, stored as a halfword); the matrix columns 1 and 0 = the halfwords of P and Q (the low halves of the words; D_8009857E, 84, 8A and
 *     D_8009857C, 82, 88); ApplyMatrix(D_8009857C, D_800985FC, D_8009860C), dot1 = dir . D_8009860C (halfwords of dir **loaded again**, 32-bit products and sum),
 *     ApplyMatrix(D_8009857C, D_80098604, D_8009861C), dot2 = dir . D_8009861C (dir loaded again); **dot2 < dot1 (signed): D_8009860C else D_8009861C** goes to
 *     VectorNormalS(., D_800985FC), and out gets the 8 bytes of D_800985FC (two word loads, then two word stores; the pad halfword at +6 stays whatever it was).
 * The libgte HLEs (OuterProduct12, ApplyMatrix, VectorNormalS) run for real, in both the C and the model (they are checked against Redux by `make pc-gtemat`); the
 * scratch globals are a window WLO..+WLEN (filled with a pattern, zero or random bytes): for the model a flat image, for the C the objects' native statics and
 * ps1ram around them (see "the window as the C sees it" below). **dir, cur and out are placed either in host memory (three
 * separate buffers; out may be dir or cur) or anywhere in the window, on any halfword offset: on the matrix, on the SVECTORs, on D_8009860C, D_8009861C, P, Q, or on
 * each other (partly)**. Two independent expectations: (1) the literal rows (hand-derived: the changes to the window image, the output vector; no model; exits,
 * steering cases built from axis vectors whose products, outer products and normalisations are exact, a dir lying on D_8009860C (the vector words overwrite its
 * halfwords before they are read), a cur lying on D_8009861C, the eight-byte copies with out half over dir and over D_800985FC); (2) `model()`, the asm's sequence
 * on a shadow copy of the window, access by access (individual loads and stores; the copies are two loads, then two stores, never an overlapping memcpy), with the
 * flaws FLAW_MAX flawed variants (one change each, among them dir or cur read once at entry, and a copy that stores its first word before loading the second)
 * that must each be rejected by the literal rows and by the seeded and directed sweeps. Compared after every call: the **complete** window image (it holds every
 * placed vector), the three host buffers, ALL of ps1ram outside the window and ALL of the scratchpad against the state before the call, the returned pointer. A case with
 * an input the library cannot normalise (a zero or beyond-31-bit sum of squares: the PC stops there as the original never returns) is not generated. */
#include "functest.h"

#include "common.h"
#include "hooks.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

SVECTOR *Math_steer_direction(SVECTOR *out, SVECTOR *dir, SVECTOR *cur, s32 a, s32 b);

#define WLO 0x00098570u
#define WLEN 0x100u
#define MAT 0x0009857Cu
#define VA 0x000985FCu
#define VB 0x00098604u
#define V0W 0x0009860Cu
#define V1W 0x0009861Cu
#define PW 0x0009863Cu
#define QW 0x0009864Cu
#define FLAW_MAX 13

/* placements: a window offset (even, 0 .. WLEN - 8) or one of these */
#define HOST (-1) /* its own host buffer */
#define ODIR (-2) /* out only: out is dir */
#define OCUR (-3) /* out only: out is cur */

typedef struct {
    SVECTOR dir, cur, out;
} Buf;

typedef struct {
    u8 win[WLEN];
    SVECTOR dir, cur, out;
} Res;

typedef struct {
    u8 *d, *c, *o;
} Ptr;

typedef struct {
    int steer, pick1;
} Info;

typedef struct {
    s16 dir[3], cur[3];
    s16 dpad, cpad;
    s32 a, b;
    int pd, pc, po;
} In;

#define MKIN(d0, d1, d2, c0, c1, c2, dp, cp, aa, bb, pd_, pc_, po_) {{d0, d1, d2}, {c0, c1, c2}, dp, cp, aa, bb, pd_, pc_, po_}

#define WP(sh, a) ((sh) + ((a) - WLO))

static s32 l16s(const u8 *p) {
    s16 v;

    memcpy(&v, p, 2);
    return v;
}
static u32 l32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static void w16(u8 *p, u32 v) {
    u16 h = (u16)v;

    memcpy(p, &h, 2);
}
static void w32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the asm's eight-byte copy: two word loads (lwl/lwr), then two word stores (swl/swr); `seq`: the flawed copy that stores its first word before loading the second */
static void copy8(u8 *dst, const u8 *src, int seq) {
    u32 v0, v1;

    v0 = l32(src);
    if (seq)
        w32(dst, v0);
    v1 = l32(src + 4); /* PS1-layout */
    if (!seq)
        w32(dst, v0);
    w32(dst + 4, v1); /* PS1-layout */
}

/* a vector the library can normalise: the sum of the squares of its low halfwords is in 1 .. 2^31 - 1 */
static int norm_ok(const VECTOR *v) {
    int64_t s = (int64_t)(s16)v->vx * (s16)v->vx + (int64_t)(s16)v->vy * (s16)v->vy + (int64_t)(s16)v->vz * (s16)v->vz;

    return s > 0 && s < ((int64_t)1 << 31);
}

/* the asm on a shadow window, access by access; *bad is set when a vector the asm could hand to VectorNormalS cannot be normalised (the case is not used) */
static void model(int flaw, u8 *sh, const Ptr *p, s32 a, s32 b, Info *inf, int *bad) {
    u32 t, dot1, dot2, hi, pw[3], qw[3];
    s32 ds[3], cs[3];
    VECTOR *v0 = (VECTOR *)WP(sh, V0W);
    VECTOR *v1 = (VECTOR *)WP(sh, V1W);
    VECTOR *pv = (VECTOR *)WP(sh, PW);
    VECTOR *qv = (VECTOR *)WP(sh, QW);
    MATRIX *mat = (MATRIX *)WP(sh, MAT);
    SVECTOR *va = (SVECTOR *)WP(sh, VA);
    SVECTOR *vb = (SVECTOR *)WP(sh, VB);
    int steer, i;
#define DIR(i) ((flaw == 11) ? ds[i] : l16s(p->d + 2 * (i)))
#define CUR(i) ((flaw == 12) ? cs[i] : l16s(p->c + 2 * (i)))
#define DOT(vp) ((u32)DIR(0) * l32(WP(sh, vp)) + (u32)DIR(1) * l32(WP(sh, vp) + 4) + (u32)DIR(2) * l32(WP(sh, vp) + 8))

    *bad = 0;
    inf->steer = 0;
    inf->pick1 = 0;
    for (i = 0; i < 3; i++) { /* the loads of the entry: dir and cur, all before any store */
        ds[i] = l16s(p->d + 2 * i);
        cs[i] = l16s(p->c + 2 * i);
    }
    t = (u32)(ds[0] * cs[0]) + (u32)(ds[1] * cs[1]) + (u32)(ds[2] * cs[2]);
    t <<= (flaw == 1) ? 3 : 4;
    if (flaw == 2) {
        steer = t < (u32)b;
    } else if (flaw == 7) {
        steer = (s32)t <= b;
    } else {
        steer = (s32)t < b;
    }
    if (!steer) {
        if (flaw == 10) { /* the flaw: only six bytes (no pad halfword) */
            u8 tmp[8];

            memcpy(tmp, p->d, 8);
            memcpy(p->o, tmp, 6);
        } else {
            copy8(p->o, p->d, flaw == 13);
        }
        return;
    }
    inf->steer = 1;
    w16(WP(sh, MAT + 4), (u32)cs[0]); /* the register loaded at entry */
    w16(WP(sh, MAT + 10), (u32)CUR(1));
    w16(WP(sh, MAT + 16), (u32)CUR(2));
    w32(WP(sh, V0W), (u32)DIR(0));
    w32(WP(sh, V0W + 4), (u32)DIR(1));
    w32(WP(sh, V0W + 8), (u32)DIR(2));
    w32(WP(sh, V1W), (u32)CUR(0));
    w32(WP(sh, V1W + 4), (u32)CUR(1));
    w32(WP(sh, V1W + 8), (u32)CUR(2));
    OuterProduct12(v0, v1, pv);
    OuterProduct12(v1, pv, qv);
    hi = (flaw == 4) ? ((u32)b >> 15) : ((u32)b >> 16);
    for (i = 0; i < 3; i++) { /* the six word loads, before the halfword stores */
        pw[i] = l32(WP(sh, (flaw == 6) ? QW + 4 * i : PW + 4 * i));
        qw[i] = l32(WP(sh, (flaw == 6) ? PW + 4 * i : QW + 4 * i));
    }
    w16(WP(sh, VA), (u32)a);
    w16(WP(sh, VB), (flaw == 8) ? (u32)a : (u32)(-a));
    w16(WP(sh, VB + 2), 0);
    w16(WP(sh, VA + 2), 0);
    w16(WP(sh, VB + 4), hi);
    w16(WP(sh, VA + 4), hi);
    w16(WP(sh, MAT + 2), pw[0]);
    w16(WP(sh, MAT + 8), pw[1]);
    w16(WP(sh, MAT + 14), pw[2]);
    w16(WP(sh, MAT + 0), qw[0]);
    w16(WP(sh, MAT + 6), qw[1]);
    w16(WP(sh, MAT + 12), qw[2]);
    ApplyMatrix(mat, va, v0);
    dot1 = DOT(V0W);
    ApplyMatrix(mat, vb, v1);
    dot2 = DOT((flaw == 9) ? V0W : V1W); /* flaw 9: the second dot product over the first vector */
    if (!norm_ok(v0) || !norm_ok(v1)) {
        *bad = 1;
        return;
    }
    inf->pick1 = !((s32)dot2 < (s32)dot1);
    if (flaw == 3) {
        VectorNormalS((s32)dot2 > (s32)dot1 ? v0 : v1, va);
    } else {
        VectorNormalS((s32)dot2 < (s32)dot1 ? v0 : v1, va);
    }
    copy8(p->o, WP(sh, VA), flaw == 13);
    if (flaw == 5)
        w16(p->o + 6, 0);
#undef DIR
#undef CUR
#undef DOT
}

/* ---- placing one input ---- */
static void fill_win(u8 *w, int mode, u32 *seed) {
    u32 i;

    for (i = 0; i < WLEN; i++) {
        if (mode == 0) {
            w[i] = (u8)(i * 37u + 11u);
        } else if (mode == 1) {
            w[i] = 0;
        } else {
            *seed ^= *seed << 13;
            *seed ^= *seed >> 17;
            *seed ^= *seed << 5;
            w[i] = (u8)*seed;
        }
    }
}

/* ---- the window as the C sees it ----
 * Since m7-sbsscut1 (SBSS-Q1 (a)) the seven scratch objects are file statics of actor_anim.c: on the PS1 they are main's .sbss at their old
 * addresses (the byte-identical build proves it), on PC native statics that ps1ram no longer holds. The C's window is therefore a map: the bytes
 * of an object are its native static (the addresses pc_hook_steer_scratch hands on, src/pc/runtime/hooks.h), every other byte of the window is
 * ps1ram as before (the fillers and the neighbours' bytes, which the function never touches). The model and the literal rows keep the flat
 * window image. A vector placed in the window is handed to the C as the host address of its first byte; that is only possible when its eight
 * bytes are eight consecutive host bytes (inside one object, inside the ps1ram part, or across two objects the PC compiler happened to put
 * next to each other). A placement that is not (a vector across the edge of a native object) is a pointer no PC caller can form, the objects
 * being file statics: such a case still runs the model and the flawed models (the literal rows, the flaw rejections and the coverage counts
 * are unchanged), only the C run is skipped and counted (`c_skips`).
 * Of the literal rows only steer-first-out-over-va can be such a case (out across the two SVECTORs, which gcc 13 does not place side by side). */
static const u32 obj_lo[PC_STEER_SCRATCH_N] = {MAT, VA, VB, V0W, V1W, PW, QW};
static const u32 obj_len[PC_STEER_SCRATCH_N] = {0x20, 8, 8, 0x10, 0x10, 0x10, 0x10};
static u8 *obj_host[PC_STEER_SCRATCH_N];

/* the host byte that holds window byte `off` for the C */
static u8 *hp(u32 off) {
    u32 a = WLO + off;
    unsigned k;

    for (k = 0; k < PC_STEER_SCRATCH_N; k++)
        if (a >= obj_lo[k] && a < obj_lo[k] + obj_len[k])
            return obj_host[k] + (a - obj_lo[k]);
    return ps1ram + a;
}
static int in_obj(u32 off) {
    return hp(off) != ps1ram + WLO + off;
}
/* 1 when the C can be handed a vector at placement `pos` (host buffers always) */
static int contig(int pos) {
    u8 *b;
    int k;

    if (pos < 0)
        return 1;
    b = hp((u32)pos);
    for (k = 1; k < 8; k++)
        if (hp((u32)pos + (u32)k) != b + k)
            return 0;
    return 1;
}
/* 1 when a vector at placement `pos` covers a byte of a native object */
static int on_obj(int pos) {
    int k;

    if (pos < 0)
        return 0;
    for (k = 0; k < 8; k++)
        if (in_obj((u32)pos + (u32)k))
            return 1;
    return 0;
}
static int c_can(const In *in) {
    return contig(in->pd) && contig(in->pc) && contig(in->po);
}
/* the addresses of the native statics: one call on host vectors that exits at once (the hook runs at the function's entry) */
static int obj_init(void) {
    SVECTOR d = {1, 0, 0, 0}, c = {1, 0, 0, 0}, o;
    unsigned k;

    for (k = 0; k < PC_STEER_SCRATCH_N; k++)
        pc_steer_scratch[k] = NULL;
    Math_steer_direction(&o, &d, &c, 0, 0);
    for (k = 0; k < PC_STEER_SCRATCH_N; k++) {
        obj_host[k] = (u8 *)pc_steer_scratch[k];
        if (obj_host[k] == NULL)
            return 0;
    }
    return 1;
}

/* the vectors of `in` into the window image `win` (native: the C's mapped window, `win` unused) and the host buffers, in the order out, cur, dir (dir wins where
 * they overlap); the pointers they have */
static u8 *at(u8 *win, int native, int pos) {
    return native ? hp((u32)pos) : win + pos;
}
static void setup_at(u8 *win, int native, Buf *bf, const In *in, Ptr *p) {
    SVECTOR dv = {in->dir[0], in->dir[1], in->dir[2], in->dpad};
    SVECTOR cv = {in->cur[0], in->cur[1], in->cur[2], in->cpad};
    SVECTOR ov = {0x5151, 0x5252, 0x5353, 0x7777};

    bf->dir = dv;
    bf->cur = cv;
    bf->out = ov;
    p->d = in->pd >= 0 ? at(win, native, in->pd) : (u8 *)&bf->dir;
    p->c = in->pc >= 0 ? at(win, native, in->pc) : (u8 *)&bf->cur;
    p->o = in->po == ODIR ? p->d : in->po == OCUR ? p->c : in->po >= 0 ? at(win, native, in->po) : (u8 *)&bf->out;
    if (in->po >= 0)
        memcpy(at(win, native, in->po), &ov, 8);
    if (in->pc >= 0)
        memcpy(at(win, native, in->pc), &cv, 8);
    if (in->pd >= 0)
        memcpy(at(win, native, in->pd), &dv, 8);
}
static void setup(u8 *win, Buf *bf, const In *in, Ptr *p) {
    setup_at(win, 0, bf, in, p);
}
static void res_of(Res *r, const u8 *win, const Buf *bf) {
    memcpy(r->win, win, WLEN);
    r->dir = bf->dir;
    r->cur = bf->cur;
    r->out = bf->out;
}

static const char *same(const Res *a, const Res *b) {
    static char buf[96];
    u32 k;

    for (k = 0; k < WLEN; k++)
        if (a->win[k] != b->win[k]) {
            snprintf(buf, sizeof(buf), "window byte 0x%X (0x%02X vs 0x%02X)", WLO + k, a->win[k], b->win[k]);
            return buf;
        }
    if (memcmp(&a->dir, &b->dir, 8) != 0)
        return "the dir vector";
    if (memcmp(&a->cur, &b->cur, 8) != 0)
        return "the cur vector";
    if (memcmp(&a->out, &b->out, 8) != 0)
        return "the out vector";
    return NULL;
}

static u8 pre_ram[PS1_RAM_SIZE];
static u8 pre_sp[PS1_SCRATCH_SIZE];

/* the C on the window `fill` (written into the mapped window first, the vectors set up on it); checks the return value and everything outside the window:
 * all of ps1ram but the window bytes the map gives to ps1ram (the old ps1ram bytes of the objects must stay as they were too) and the scratchpad */
static unsigned c_fails, c_runs, c_skips, c_on_obj;
static void run_c(Res *r, const u8 *fill, const In *in, const char *what) {
    Buf bf;
    Ptr p;
    SVECTOR *ret;
    u32 k;

    c_runs++;
    c_on_obj += (unsigned)(on_obj(in->pd) || on_obj(in->pc) || on_obj(in->po));
    for (k = 0; k < WLEN; k++)
        *hp(k) = fill[k];
    setup_at(NULL, 1, &bf, in, &p);
    memcpy(pre_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(pre_sp, g_scratch, PS1_SCRATCH_SIZE);
    ret = Math_steer_direction((SVECTOR *)p.o, (SVECTOR *)p.d, (SVECTOR *)p.c, in->a, in->b);
    if ((u8 *)ret != p.o) {
        fprintf(stderr, "Math_steer_direction %s: the returned pointer is not out\n", what);
        c_fails++;
    }
    for (k = 0; k < WLEN; k++)
        r->win[k] = *hp(k);
    r->dir = bf.dir;
    r->cur = bf.cur;
    r->out = bf.out;
    for (k = 0; k < WLEN; k++)
        if (in_obj(k) && ps1ram[WLO + k] != pre_ram[WLO + k]) {
            fprintf(stderr, "Math_steer_direction %s: ps1ram byte 0x%X (an object's old PS1 address, not the C's storage any more) changed\n", what, WLO + k);
            c_fails++;
            break;
        }
    if (memcmp(pre_ram, ps1ram, WLO) != 0 || memcmp(pre_ram + WLO + WLEN, ps1ram + WLO + WLEN, PS1_RAM_SIZE - WLO - WLEN) != 0) {
        fprintf(stderr, "Math_steer_direction %s: ps1ram outside the window changed\n", what);
        c_fails++;
    }
    if (memcmp(pre_sp, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "Math_steer_direction %s: the scratchpad changed\n", what);
        c_fails++;
    }
}

static void run_m(Res *r, const u8 *fill, const In *in, int flaw, int *bad, Info *inf) {
    Buf bf;
    Ptr p;
    u8 sh[WLEN] __attribute__((aligned(16)));

    memcpy(sh, fill, WLEN);
    setup(sh, &bf, in, &p);
    model(flaw, sh, &p, in->a, in->b, inf, bad);
    res_of(r, sh, &bf);
}

/* ---- the literal rows ---- */
typedef struct {
    u32 addr, size, val;
} Chg;

#define R_ZERO 1u  /* the window starts zeroed (else the pattern) */
#define R_NOOUT 2u /* no expected out vector: the changes to the window say it all (out lies in the window, over another vector) */
#define R_PADVA 4u /* the pad halfword of the expected out vector is the one the window has at D_800985FC + 6 at the start */

typedef struct {
    const char *name;
    In in;
    SVECTOR out; /* the expected output vector (R_PADVA: its pad is the halfword at D_800985FC + 6 of the start image) */
    unsigned flags;
    const Chg *chg;
    unsigned nchg;
} Row;

static u8 pat(u32 i) {
    return (u8)(i * 37u + 11u);
}
static u16 init16(u32 addr) {
    u32 i = addr - WLO;

    return (u16)(pat(i) | (pat(i + 1) << 8));
}

/* the matrix and the vectors after the steering of an axis pair, as hand-derived in the comment of each row */
#define MAT_S1 {MAT + 0, 2, 0x1000}, {MAT + 2, 2, 0}, {MAT + 4, 2, 0}, {MAT + 6, 2, 0}, {MAT + 8, 2, 0}, {MAT + 10, 2, 0x1000}, {MAT + 12, 2, 0}, {MAT + 14, 2, 0x1000}, {MAT + 16, 2, 0}
/* dir (4096, 0, 0), cur (0, 4096, 0): P = dir x cur >> 12 = (0, 0, 4096), Q = cur x P >> 12 = (4096, 0, 0); the columns Q, P, cur */
#define PQ_S1 {PW, 4, 0}, {PW + 4, 4, 0}, {PW + 8, 4, 0x1000}, {QW, 4, 0x1000}, {QW + 4, 4, 0}, {QW + 8, 4, 0}
/* a = 4096, hi = 0: (4096, 0, 0) -> the first column (4096, 0, 0), (-4096, 0, 0) -> (-4096, 0, 0); dot1 = +2^24, dot2 = -2^24: the first one, already of length 4096 */
#define S1_BODY \
    MAT_S1, PQ_S1, {V0W, 4, 0x1000}, {V0W + 4, 4, 0}, {V0W + 8, 4, 0}, {V1W, 4, 0xFFFFF000u}, {V1W + 4, 4, 0}, {V1W + 8, 4, 0}, \
    {VA, 2, 0x1000}, {VA + 2, 2, 0}, {VA + 4, 2, 0}, {VB, 2, 0xF000}, {VB + 2, 2, 0}, {VB + 4, 2, 0}
static const Chg c_s1[] = {S1_BODY};
/* the same, with out at D_800985FC + 2 (halfword offset 0x8E): the final copy loads (0x1000, 0, 0, pad) from D_800985FC, where the pad halfword D_800985FC + 6 is the
 * z halfword of out's initial value (0x5353, written there by the set-up), then stores it from +2: +2 = 0x1000, +4 = 0, +6 = 0, +8 (D_80098604, the x of the
 * second SVECTOR) = 0x5353; D_800985FC itself keeps 0x1000 */
static const Chg c_s1o[] = {S1_BODY, {VA + 2, 2, 0x1000}, {VA + 4, 2, 0}, {VA + 6, 2, 0}, {VA + 8, 2, 0x5353}};
/* dir (-4096, 0, 0), cur (0, 4096, 0): P = (0, 0, -4096), Q = (-4096, 0, 0); the columns Q, P, cur; V0 = (-4096, 0, 0), V1 = (4096, 0, 0); dot1 = +2^24 > dot2 = -2^24: V0 */
static const Chg c_s2[] = {
    {MAT + 0, 2, 0xF000}, {MAT + 2, 2, 0}, {MAT + 4, 2, 0}, {MAT + 6, 2, 0}, {MAT + 8, 2, 0}, {MAT + 10, 2, 0x1000}, {MAT + 12, 2, 0}, {MAT + 14, 2, 0xF000}, {MAT + 16, 2, 0},
    {PW, 4, 0}, {PW + 4, 4, 0}, {PW + 8, 4, 0xFFFFF000u}, {QW, 4, 0xFFFFF000u}, {QW + 4, 4, 0}, {QW + 8, 4, 0},
    {V0W, 4, 0xFFFFF000u}, {V0W + 4, 4, 0}, {V0W + 8, 4, 0}, {V1W, 4, 0x1000}, {V1W + 4, 4, 0}, {V1W + 8, 4, 0},
    {VA, 2, 0xF000}, {VA + 2, 2, 0}, {VA + 4, 2, 0}, {VB, 2, 0xF000}, {VB + 2, 2, 0}, {VB + 4, 2, 0},
};
/* the s1 matrix again, a = 0, b = 0x10000000 (hi = 4096): both SVECTORs are (0, 0, 4096), which go to the third column (0, 4096, 0) of length 4096; a tie, both
 * vectors equal */
static const Chg c_s3[] = {
    MAT_S1, PQ_S1,
    {V0W, 4, 0}, {V0W + 4, 4, 0x1000}, {V0W + 8, 4, 0}, {V1W, 4, 0}, {V1W + 4, 4, 0x1000}, {V1W + 8, 4, 0},
    {VA, 2, 0}, {VA + 2, 2, 0x1000}, {VA + 4, 2, 0}, {VB, 2, 0}, {VB + 2, 2, 0}, {VB + 4, 2, 0x1000},
};
/* **dir on D_8009860C** (the window zeroed): dir = (4096, 1024, 2048, pad 0x1234) at D_8009860C, cur = (0, 4096, 0, 0), a = 4096, b = 0x10000000; dot = 1024 * 4096,
 * << 4 = 0x4000000 < b: steering. The matrix halfwords D_80098580.. = cur = (0, 4096, 0). `sw D_8009860C <- dir.vx`: the word (4096) overwrites the halfword dir.vy
 * (the high half of that word: 0), so `lh dir.vy` = 0 and `sw D_80098610 <- 0` overwrites dir.vz (0), so `lh dir.vz` = 0 and `sw D_80098614 <- 0`: D_8009860C =
 * (4096, 0, 0), D_8009861C = cur = (0, 4096, 0). P = (0, 0, 4096), Q = (4096, 0, 0): the s1 matrix; hi = 4096; the SVECTORs (4096, 0, 4096) and (-4096, 0, 4096) give
 * V0 = (4096, 4096, 0) and V1 = (-4096, 4096, 0) (the rows (4096 0 0), (0 0 4096), (0 4096 0)). dot1: dir is read again, from D_8009860C, which now holds (4096, 4096, 0):
 * as halfwords (4096, 0, 4096): dot1 = 4096 * 4096 + 0 * 4096 + 4096 * 0 = 2^24, dot2 (the same halfwords with V1) = -2^24: V0, normalised to length 4096:
 * (2896, 2896, 0) = out. A dir read once at entry would give V0 = (-2048, ...) instead. */
static const Chg c_wd[] = {
    MAT_S1, PQ_S1,
    {V0W, 4, 0x1000}, {V0W + 4, 4, 0x1000}, {V0W + 8, 4, 0}, {V1W, 4, 0xFFFFF000u}, {V1W + 4, 4, 0x1000}, {V1W + 8, 4, 0},
    {VA, 2, 0xB50}, {VA + 2, 2, 0xB50}, {VA + 4, 2, 0}, {VB, 2, 0xF000}, {VB + 2, 2, 0}, {VB + 4, 2, 0x1000},
};
/* **cur on D_8009861C** (the window zeroed): dir = (4096, 0, 0) host, cur = (4096, 4096, 0) at D_8009861C, a = 4096, b = 0x20000000 (hi = 8192); dot << 4 = 2^28 < b. The
 * matrix halfwords D_80098580.. = cur.vx (loaded at entry) 4096, cur.vy 4096, cur.vz 0. `sw D_8009861C <- cur.vx` makes the halfword cur.vy (its high half) 0, so
 * `lh cur.vy` = 0 and `sw D_80098620 <- 0` makes cur.vz 0: D_8009861C = (4096, 0, 0) = dir, P = Q = 0; the matrix is zero except the third column (4096, 4096, 0);
 * the SVECTORs (4096, 0, 8192) and (-4096, 0, 8192) give V0 = V1 = (8192, 8192, 0); dot1 = dot2 = 2^25: not smaller, V1; normalised: (2896, 2896, 0) = out.
 * A cur read once at entry would have P = (0, 0, 4096). */
static const Chg c_wc[] = {
    {MAT + 0, 2, 0}, {MAT + 2, 2, 0}, {MAT + 4, 2, 0x1000}, {MAT + 6, 2, 0}, {MAT + 8, 2, 0}, {MAT + 10, 2, 0x1000}, {MAT + 12, 2, 0}, {MAT + 14, 2, 0}, {MAT + 16, 2, 0},
    {PW, 4, 0}, {PW + 4, 4, 0}, {PW + 8, 4, 0}, {QW, 4, 0}, {QW + 4, 4, 0}, {QW + 8, 4, 0},
    {V0W, 4, 0x2000}, {V0W + 4, 4, 0x2000}, {V0W + 8, 4, 0}, {V1W, 4, 0x2000}, {V1W + 4, 4, 0x2000}, {V1W + 8, 4, 0},
    {VA, 2, 0xB50}, {VA + 2, 2, 0xB50}, {VA + 4, 2, 0}, {VB, 2, 0xF000}, {VB + 2, 2, 0}, {VB + 4, 2, 0x2000},
};
/* the exits with out half over dir (the zeroed window; dir = (0x0101, 0x0202, 0x0303, pad 0x0404) at offset 0x20, cur = 0, a = b = 0: dot 0 >= 0): out at +0x22: the
 * two word loads (bytes 0x20..0x27) come first, so the stores put dir at 0x22..0x29 (the first halfword at 0x20 stays 0x0101); out at +0x1E: dir at 0x1E..0x25, and
 * 0x26 (dir's own pad) stays 0x0404 */
static const Chg c_xf[] = {{WLO + 0x22, 2, 0x0101}, {WLO + 0x24, 2, 0x0202}, {WLO + 0x26, 2, 0x0303}, {WLO + 0x28, 2, 0x0404}};
static const Chg c_xb[] = {{WLO + 0x1E, 2, 0x0101}, {WLO + 0x20, 2, 0x0202}, {WLO + 0x22, 2, 0x0303}, {WLO + 0x24, 2, 0x0404}};

#define EXIT_ROW(nm, d0, d1, d2, c0, c1, c2, aa, bb, al) {nm, MKIN(d0, d1, d2, c0, c1, c2, 0x1234, 0x2345, aa, bb, HOST, HOST, al), {d0, d1, d2, 0x1234}, 0, NULL, 0}
#define NCHG(c) (sizeof(c) / sizeof((c)[0]))
static const Row rows[] = {
    /* dot << 4 = 2^28 = b: the equal case exits; the pad halfword of dir is copied */
    EXIT_ROW("exit-equal", 4096, 0, 0, 4096, 0, 0, 7, 0x10000000, HOST),
    /* dot = -1, << 4 = -16 = b */
    EXIT_ROW("exit-negative", 1, 0, 0, -1, 0, 0, 3, -16, HOST),
    /* 3 * 0x7FFF^2 = 0xBFFD0003, << 4 wraps to 0xFFD00030 = -0x2FFFD0 */
    EXIT_ROW("exit-wrap", 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 1, -0x2FFFD0, HOST),
    /* dot = 0 >= b = -1 as signed values */
    EXIT_ROW("exit-signed", 4096, 0, 0, 0, 4096, 0, 5, -1, HOST),
    /* 140000 << 4 = 2240000 = b; out is dir */
    EXIT_ROW("exit-alias-dir", 100, 200, 300, 100, 200, 300, 9, 2240000, ODIR),
    /* out is cur */
    EXIT_ROW("exit-alias-cur", 100, -200, 300, 50, 50, -300, 0, -50000000, OCUR),
    {"exit-overlap-fwd", MKIN(0x0101, 0x0202, 0x0303, 0, 0, 0, 0x0404, 0x2345, 0, 0, 0x20, HOST, 0x22), {0, 0, 0, 0}, R_ZERO | R_NOOUT, c_xf, NCHG(c_xf)},
    {"exit-overlap-back", MKIN(0x0101, 0x0202, 0x0303, 0, 0, 0, 0x0404, 0x2345, 0, 0, 0x20, HOST, 0x1E), {0, 0, 0, 0}, R_ZERO | R_NOOUT, c_xb, NCHG(c_xb)},
    {"steer-first", MKIN(4096, 0, 0, 0, 4096, 0, 0x1234, 0x2345, 4096, 1, HOST, HOST, HOST), {4096, 0, 0, 0}, R_PADVA, c_s1, NCHG(c_s1)},
    {"steer-first-alias-cur", MKIN(4096, 0, 0, 0, 4096, 0, 0x1234, 0x2345, 4096, 1, HOST, HOST, OCUR), {4096, 0, 0, 0}, R_PADVA, c_s1, NCHG(c_s1)},
    {"steer-first-out-over-va", MKIN(4096, 0, 0, 0, 4096, 0, 0x1234, 0x2345, 4096, 1, HOST, HOST, 0x8E), {0, 0, 0, 0}, R_NOOUT, c_s1o, NCHG(c_s1o)},
    {"steer-second", MKIN(-4096, 0, 0, 0, 4096, 0, 0x1234, 0x2345, 4096, 1, HOST, HOST, HOST), {-4096, 0, 0, 0}, R_PADVA, c_s2, NCHG(c_s2)},
    {"steer-second-alias-dir", MKIN(-4096, 0, 0, 0, 4096, 0, 0x1234, 0x2345, 4096, 1, HOST, HOST, ODIR), {-4096, 0, 0, 0}, R_PADVA, c_s2, NCHG(c_s2)},
    {"steer-hi", MKIN(4096, 0, 0, 0, 4096, 0, 0x1234, 0x2345, 0, 0x10000000, HOST, HOST, HOST), {0, 4096, 0, 0}, R_PADVA, c_s3, NCHG(c_s3)},
    {"steer-dir-on-v0", MKIN(4096, 1024, 2048, 0, 4096, 0, 0x1234, 0, 4096, 0x10000000, 0x9C, HOST, HOST), {2896, 2896, 0, 0}, R_ZERO, c_wd, NCHG(c_wd)},
    {"steer-cur-on-v1", MKIN(4096, 0, 0, 4096, 4096, 0, 0x1234, 0, 4096, 0x20000000, HOST, 0xAC, HOST), {2896, 2896, 0, 0}, R_ZERO, c_wc, NCHG(c_wc)},
};
#define NROWS (sizeof(rows) / sizeof(rows[0]))

static void want_of(Res *w, const Row *r) {
    Buf bf;
    Ptr p;
    unsigned k;
    u32 seed = 1;
    SVECTOR o = r->out;

    fill_win(w->win, (r->flags & R_ZERO) ? 1 : 0, &seed);
    if (r->flags & R_PADVA)
        o.pad = (s16)((r->flags & R_ZERO) ? 0 : init16(VA + 6));
    setup(w->win, &bf, &r->in, &p);
    for (k = 0; k < r->nchg; k++) {
        u32 v = r->chg[k].val;

        if (r->chg[k].size == 2)
            w16(WP(w->win, r->chg[k].addr), v);
        else
            w32(WP(w->win, r->chg[k].addr), v);
    }
    if (!(r->flags & R_NOOUT))
        memcpy(p.o, &o, 8);
    res_of(w, w->win, &bf);
}

static unsigned fails, row_skips;

static void rows_run(unsigned *mismatch_per_flaw) {
    static Res cs, ms, want, cm, cc;
    unsigned i;
    int flaw, bad;
    Info inf;
    u8 win[WLEN];

    for (i = 0; i < NROWS; i++) {
        const Row *r = &rows[i];
        const char *d;
        u32 seed = 1;

        want_of(&want, r);
        fill_win(win, (r->flags & R_ZERO) ? 1 : 0, &seed);
        run_m(&ms, win, &r->in, 0, &bad, &inf);
        if (c_can(&r->in)) {
            run_c(&cs, win, &r->in, r->name);
        } else { /* see "the window as the C sees it": the model alone */
            /* only the row whose out lies across the two SVECTORs may be skipped: whether the PC compiler puts them next to each other is its
             * choice (gcc 13 does not); every other row has its vectors inside one object, in the ps1ram part or in host buffers */
            c_skips++;
            row_skips++;
            if (strcmp(r->name, "steer-first-out-over-va") != 0) {
                fprintf(stderr, "Math_steer_direction %s: the C cannot be handed this row's vectors\n", r->name);
                fails++;
            }
            cs = ms;
        }
        if (bad) {
            fprintf(stderr, "Math_steer_direction %s: the model's vectors cannot be normalised\n", r->name);
            fails++;
        }
        if ((d = same(&cs, &want)) != NULL) {
            fprintf(stderr, "Math_steer_direction %s: C differs from the literal row in the %s\n", r->name, d);
            fails++;
        }
        if ((d = same(&ms, &want)) != NULL) {
            fprintf(stderr, "Math_steer_direction %s: model differs from the literal row in the %s\n", r->name, d);
            fails++;
        }
        /* the collateral-store control: the same stray store into both results agrees between them, the literal row must reject it */
        cm = ms;
        cc = cs;
        cm.win[0x80] ^= 0x5A;
        cc.win[0x80] ^= 0x5A;
        if (same(&cm, &cc) != NULL || same(&cm, &want) == NULL || same(&cc, &want) == NULL) {
            fprintf(stderr, "Math_steer_direction %s: the collateral-store control was not rejected\n", r->name);
            fails++;
        }
        for (flaw = 1; flaw <= FLAW_MAX; flaw++) {
            run_m(&cm, win, &r->in, flaw, &bad, &inf);
            if (bad || same(&cm, &want) != NULL)
                mismatch_per_flaw[flaw]++;
        }
    }
}

/* ---- the sweeps ---- */
static u32 rng_state = 0x33F04u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s16 rcomp(int mode) {
    switch (mode) {
    case 0:
        return (s16)((int)(rng() % 8193u) - 4096);
    case 1:
        return (s16)rng();
    default: {
        static const s16 e[] = {0, 1, -1, 4096, -4096, 0x7FFF, -0x8000, 2048};

        return e[rng() % 8u];
    }
    }
}
static int rpos(void) {
    return (int)((rng() % ((WLEN - 8) / 2 + 1)) * 2);
}

typedef struct {
    unsigned valid, early, steered, pick0, pick1, aliased, negb;
    unsigned ov_d, ov_c, ov_o; /* steered cases whose dir / cur / out lies (partly) on the matrix or the vector scratch storage */
    unsigned ov_do, ov_co, ov_dc, ov_exit;  /* cases whose dir and out / cur and out / dir and cur overlap in the window (partly, not equal), and of those the early exits */
    unsigned mism[FLAW_MAX + 1];
} Stats;

/* the scratch storage: the matrix, the two SVECTORs, the four 12-byte vectors */
static int hits_scratch(int pos) {
    static const u32 lo[] = {MAT, VA, V0W, V1W, PW, QW};
    static const u32 len[] = {18, 16, 12, 12, 12, 12};
    unsigned k;

    if (pos < 0)
        return 0;
    for (k = 0; k < 6; k++)
        if (WLO + (u32)pos < lo[k] + len[k] && lo[k] < WLO + (u32)pos + 8)
            return 1;
    return 0;
}
static int partial(int x, int y) {
    return x >= 0 && y >= 0 && x != y && (x < y ? y - x : x - y) < 8;
}

/* one case on the window `fill`: the model, the C, the comparison, the flawed models */
static int check_case(Stats *st, const In *in, const u8 *fill, const char *tag, unsigned k) {
    static Res cs, ms, fm;
    Info inf, inf2;
    int bad, flaw;
    const char *d;

    run_m(&ms, fill, in, 0, &bad, &inf);
    if (bad)
        return 0;
    st->valid++;
    if (!c_can(in)) {
        c_skips++;
    } else if (run_c(&cs, fill, in, tag), (d = same(&cs, &ms)) != NULL) {
        fprintf(stderr, "Math_steer_direction %s %u (dir %d %d %d cur %d %d %d a %d b %d at %d %d %d): C differs from the model in the %s\n", tag, k, in->dir[0], in->dir[1], in->dir[2],
                in->cur[0], in->cur[1], in->cur[2], in->a, in->b, in->pd, in->pc, in->po, d);
        fails++;
    }
    if (!inf.steer) {
        st->early++;
    } else {
        st->steered++;
        if (inf.pick1)
            st->pick1++;
        else
            st->pick0++;
        st->ov_d += (unsigned)hits_scratch(in->pd);
        st->ov_c += (unsigned)hits_scratch(in->pc);
        st->ov_o += (unsigned)hits_scratch(in->po);
    }
    if (in->po == ODIR || in->po == OCUR)
        st->aliased++;
    if (in->b < 0)
        st->negb++;
    if (partial(in->pd, in->po) || partial(in->pc, in->po) || partial(in->pd, in->pc)) {
        st->ov_do += (unsigned)partial(in->pd, in->po);
        st->ov_co += (unsigned)partial(in->pc, in->po);
        st->ov_dc += (unsigned)partial(in->pd, in->pc);
        st->ov_exit += !inf.steer;
    }
    for (flaw = 1; flaw <= FLAW_MAX; flaw++) {
        run_m(&fm, fill, in, flaw, &bad, &inf2);
        if (bad || same(&fm, &ms) != NULL)
            st->mism[flaw]++;
    }
    return 1;
}

/* the bases of the directed sweeps: an exact steering pair, its mirror, the witness' dir, a general steering case, an exit, a steering case with a negative a and a large hi */
static const struct {
    s16 d[3], c[3];
    s32 a, b;
} bases[6] = {
    {{4096, 0, 0}, {0, 4096, 0}, 4096, 0x10000000},
    {{-4096, 0, 0}, {0, 4096, 0}, 4096, 0x10000000},
    {{4096, 1024, 2048}, {0, 4096, 0}, 4096, 0x10000000},
    {{3000, -2000, 1000}, {-500, 1500, 2500}, 1000, 0x7FFFFFFF},
    {{100, 200, 300}, {100, 200, 300}, 7, 2240000},
    {{1, 2, 3}, {4, 5, 6}, -5000, 0x40000000},
};

static In base_in(int v, int pd, int pc, int po) {
    In in = MKIN(bases[v].d[0], bases[v].d[1], bases[v].d[2], bases[v].c[0], bases[v].c[1], bases[v].c[2], 0, 0, bases[v].a, bases[v].b, pd, pc, po);

    in.dpad = (s16)rng();
    in.cpad = (s16)rng();
    return in;
}

void functest_Math_steer_direction(void) {
    static Stats sa, sd;
    static u8 win[WLEN];
    unsigned mism[FLAW_MAX + 1] = {0};
    unsigned k, i, v, vec, which;
    int flaw, off, delta;
    u32 fseed = 0x1F00Du;

    fails = c_fails = 0;
    c_runs = c_skips = c_on_obj = row_skips = 0;
    FT_CHECK(obj_init());
    if (obj_host[0] == NULL)
        return;
    memset(&sa, 0, sizeof(sa));
    memset(&sd, 0, sizeof(sd));
    rows_run(mism);
    for (flaw = 1; flaw <= FLAW_MAX; flaw++)
        if (mism[flaw] == 0) {
            fprintf(stderr, "Math_steer_direction: the flawed model %d was not rejected by the literal rows\n", flaw);
            fails++;
        }

    /* A: seeded random inputs, random placements (host, or anywhere in the window), random window contents */
    for (k = 0; k < 20000 && sa.valid < 3000; k++) {
        In in;
        int mode = (int)(rng() % 3u);
        s32 dot;
        unsigned r;

        for (i = 0; i < 3; i++) {
            in.dir[i] = rcomp(mode);
            in.cur[i] = rcomp((int)(rng() % 3u));
        }
        in.dpad = (s16)rng();
        in.cpad = (s16)rng();
        dot = (s32)((u32)(in.dir[0] * in.cur[0]) + (u32)(in.dir[1] * in.cur[1]) + (u32)(in.dir[2] * in.cur[2]));
        dot = (s32)((u32)dot << 4);
        in.a = (s32)(rng() % 140001u) - 70000;
        switch (rng() % 5u) {
        case 0:
            in.b = dot; /* the equal case */
            break;
        case 1:
            in.b = dot + 1;
            break;
        case 2:
            in.b = dot - 1;
            break;
        case 3:
            in.b = (s32)((rng() % 0x10u) << 24) + (s32)(rng() & 0xFFFFu);
            break;
        default:
            in.b = (s32)rng();
        }
        in.pd = (rng() & 1u) ? HOST : rpos();
        in.pc = (rng() & 1u) ? HOST : rpos();
        r = rng() % 8u;
        in.po = r < 2 ? HOST : r == 2 ? ODIR : r == 3 ? OCUR : rpos();
        fill_win(win, (int)(rng() % 3u), &fseed);
        check_case(&sa, &in, win, "sweep", k);
    }

    /* D1: directed, one vector at every halfword offset of the window (over the matrix, the SVECTORs, both 32-bit vectors, P, Q), the others in host memory */
    for (vec = 0; vec < 3; vec++)
        for (off = 0; off <= (int)WLEN - 8; off += 2)
            for (v = 0; v < 6; v++) {
                In in = base_in((int)v, vec == 0 ? off : HOST, vec == 1 ? off : HOST, vec == 2 ? off : HOST);

                fill_win(win, (off / 2 + (int)v) % 3, &fseed);
                check_case(&sd, &in, win, "directed", (unsigned)(vec * 1000 + (unsigned)off * 6 + v));
            }

    /* D2: directed, two vectors in the window half over each other (every halfword shift up to 3 halfwords either way), at spots on and off the scratch storage */
    {
        static const int xs[] = {0x10, 0x30, 0x84, 0x88, 0x98, 0xA8, 0xC8, 0xD8, 0xE8};

        for (which = 0; which < 3; which++)
            for (i = 0; i < sizeof(xs) / sizeof(xs[0]); i++)
                for (delta = -6; delta <= 6; delta += 2) {
                    if (delta == 0)
                        continue;
                    for (v = 0; v < 6; v++) {
                        int x = xs[i], y = xs[i] + delta;
                        In in = which == 0   ? base_in((int)v, x, HOST, y)  /* out over dir */
                                : which == 1 ? base_in((int)v, HOST, x, y) /* out over cur */
                                             : base_in((int)v, x, y, HOST); /* cur over dir */

                        fill_win(win, ((int)i + (int)v + delta / 2 + 6) % 3, &fseed);
                        check_case(&sd, &in, win, "overlap", which * 100000u + i * 1000u + (unsigned)(delta + 6) * 10u + v);
                    }
                }
    }

    FT_CHECK(fails == 0);
    FT_CHECK(c_fails == 0);
    /* the C ran on the native statics: every literal row, and many sweep cases with a vector on an object */
    fprintf(stderr, "Math_steer_direction: C runs %u (%u with a vector on a native static), skipped %u (a vector across a native static's edge), literal rows skipped %u\n",
            c_runs, c_on_obj, c_skips, row_skips);
    FT_CHECK(row_skips <= 1);
    FT_CHECK(c_on_obj >= 1000);
    for (flaw = 1; flaw <= FLAW_MAX; flaw++) {
        if (sa.mism[flaw] + sd.mism[flaw] == 0)
            fprintf(stderr, "Math_steer_direction: the flawed model %d was not rejected by the sweeps\n", flaw);
        FT_CHECK(sa.mism[flaw] + sd.mism[flaw] != 0);
    }
    /* the dir/cur snapshots and the sequential copy are what the directed overlap sweeps are for */
    for (flaw = 11; flaw <= 13; flaw++) {
        if (sd.mism[flaw] == 0)
            fprintf(stderr, "Math_steer_direction: the flawed model %d was not rejected by the directed sweeps\n", flaw);
        FT_CHECK(sd.mism[flaw] != 0);
    }
    /* coverage */
    FT_CHECK(sa.valid >= 2000);
    FT_CHECK(sa.early >= 100 && sa.steered >= 200);
    FT_CHECK(sa.pick0 >= 50 && sa.pick1 >= 50);
    FT_CHECK(sa.aliased >= 200 && sa.negb >= 200);
    FT_CHECK(sd.steered >= 1000 && sd.early >= 500);
    FT_CHECK(sd.pick0 >= 100 && sd.pick1 >= 100);
    FT_CHECK(sd.ov_d >= 100 && sd.ov_c >= 100 && sd.ov_o >= 100);
    FT_CHECK(sd.ov_do >= 100 && sd.ov_co >= 100 && sd.ov_dc >= 100 && sd.ov_exit >= 100);
}
