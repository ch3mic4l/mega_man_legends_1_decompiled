/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag masks, halfword values and expected stores derived by hand from the asm. */
/* Equivalence test of `Contact_test_object` (src/main/collide_moji_hud.c, include/actorhit.h): the contact test of the target actor record against an object. The
 * expectation comes from the original asm, read instruction by instruction (Contact_test_object.s of the matching build's split):
 *
 *   - fp = (s8)t[0x74] is kept for the end; Contact_read_part_positions(obj, object_pos, object_prev, arg) (the production C, run for real) sets the two vectors from the object record; Map_set_probe_vector (+0x78 word of the target, a vector address or 0) writes the three
 *     scratchpad words 0x124..0x12C; the flip is (Pool_class_of_id(t[1]) == 0) << 15; the probe Contact_probe_floor(t, o, object_pos, flag, flip) decides the branch;
 *   - probe 0: nothing held (byte +0x76 zero) or held by another id (+0xC0 != obj2) returns 0; else the object's displacement (halfwords o+0x44/46/48, sign-extended) is turned by
 *     RotMatrixYXZ of the relative angles (flag 0: o+0x54.. minus t+0x54.., plus t+0x114.. for a class-zero target (t[1] == 0); flag 1: only for t[1] == 0, the angles t+0x114..) and
 *     Math_rotate_point_about_pivot (matrix, the displacement, a zero vector), added into t+0x44, t+0x48 and t+0x46 (less 0x200 when the mode byte +0x74 is 0), +0x76 and +0xC0 cleared, result 0x4000;
 *   - probe nonzero: cur = words t+0x1C..0x28, sav = t+0x34..0x40, gaps d = cur - sav (three words), e = object_pos - object_prev (three words); scratchpad bytes 0xF6/0xF7 = t[0x74]/t[0x76];
 *     Contact_carry_position(o, t, object_pos, object_prev, cur, sav); r = Contact_push_out(o, object_pos, cur, sav, flag, flip); r > 0: when one axis passes (d == 0 or d and e differ in sign, and |d| < |e - d| - 0x80000),
 *     a class-zero target (t[1] == 0) whose scratchpad byte 0xF7 is 0 gets +0x188 += val & 0xFF | val & ~0xFF and +0x71 = 0x80 | ((((o.ang - t.ang + t+0x116) & 0xFFF) + 0x200 >> 10 & 3) + 1);
 *     then a scratchpad byte 0xF6 of 0 with 0xF7 nonzero sets t[0x74] = 0, +0xC0 = obj2, t[0x76] = scratchpad 0xF7; r < 0 returns 0; then +0x1C and +0x24 take cur[0] and cur[2], and the
 *     probe runs again: nonzero: if Contact_probe_height - 0x40000 < t+0x20 < Contact_probe_height + 0x200000 and t[0x74] == 0: +0x20 = Contact_probe_height, +0x76 = 1, +0xC0 = obj2, else +0x20 = cur[1];
 *     zero: +0x20 = cur[1] and, with +0x76 nonzero, +0x74 = fp, +0x76 = 0, +0xC0 = 0; Math_round_fixed_to_s16(t+0x1C, t+0x14); returns r.
 *
 * Every callee that is asm or in another unit is a **recording double** (wraps.h: own hooks for Contact_probe_floor, Contact_carry_position, Contact_push_out, RotMatrixYXZ and
 * Math_rotate_point_about_pivot, the generic hook for Math_round_fixed_to_s16; test doubles of pc_functest only). Map_set_probe_vector and Pool_class_of_id run for real: the first one's effect is read on the
 * scratchpad (the doubles' snapshots see the words, so its position in the order is observed), the second is a pure function. A double logs one record at entry: its arguments (a
 * PS1 address as the word, a stack array as a role number: the array the first helper that defines it received, so a call with the wrong array shows), a snapshot of the target
 * record (0x200 bytes), the object record (0x80 bytes from +0x40... all 0x100), the scratchpad window 0xE0..0x140 and the arrays that are valid at that call; then applies the case's
 * scripted effect (the vectors, the new cur, the scratchpad bytes, the matrix, the moved vector; a byte stored into a record or the scratchpad after the n-th call of a callee) and
 * returns the case's scripted value. A pointer argument that is a stack array must not point into ps1ram.
 *
 * Two expectations per case: `model()`, the asm in its order on the same start image (calling the same doubles; registers and branch order as in the listing), and for the literal
 * rows the expected call list and the expected stores as numbers (the expected image is the initial image plus those stores, compared byte for byte; a copy with one byte changed
 * is rejected). For every case the C and the model must give the same result, the same call log (arguments and snapshots), the same RAM image (all 2 MiB) and scratchpad; the bytes
 * outside the function's written ranges are unchanged. Placements: target and object at several offsets, also overlapping and identical. Flawed models (a skipped or swapped call,
 * a wrong flip, a wrong axis threshold, a skipped axis, a dropped mask, ...) run on the same cases and **must each be rejected** at least once. */
#include "functest.h"
#include "pagediff.h"
#include "wraps.h"

#include "actorhit.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgte.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define S32_MIN (-0x7FFFFFFF - 1)
#define T0 0x00140000u   /* the target record */
#define O0 0x00150000u   /* the object record */
#define VEC_OFF 0x001C0000u /* the vector Map_set_probe_vector reads */
#define G_OFF 0x00098AC4u   /* Contact_probe_height */
#define NOPOS 0xFFFFFFFFu
#define TSN 0x200u
#define OSN 0x100u
#define LIST_OFF 0x001D0000u /* the box list the object's +0x88 word leads to (a valid fixture: setup() writes it for every case) */
#define LISTN 0x100u
#define MAXCALL 12
#define MAXMUT 3

#define A_(off) ((u32)(PS1_KSEG0_BASE | (off)))

enum { K_BOX = 1, K_PROBE, K_PRE, K_MOVE, K_ROT, K_APPLY, K_RND, K_N };
enum { R_NONE, R_V1, R_V2, R_CUR, R_SAV, R_ROT, R_M, R_MV, R_ZR, R_N };

typedef struct {
    int kind;
    long long v[7];
    u8 t[TSN];
    u8 o[OSN];
    u8 sp[PS1_SCRATCH_SIZE]; /* the whole scratchpad: the callees read 0xC0.. and 0xE0.. and more */
    u8 lst[LISTN];           /* the list fixture the object's +0x88 pointer leads to */
    s32 object_pos[4], object_prev[4], cur[4], sav[4];
    s16 rot[3];
    s32 mv[3], zr[3];
    u8 m[32];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    int kind;
    u32 nth;
    int base; /* 0: the target record, 1: the object record, 2: the scratchpad */
    u32 off;
    u8 val;
} Mut;

typedef struct {
    const char *name;
    u32 t, o;
    u32 obj2, val;
    s32 arg, flag;
    s32 pr[2];         /* what the probe returns, first and second call */
    s32 object_pos[4], object_prev[4];  /* the object's current / previous position when arg < 0 (what Contact_read_part_positions then returns) */
    s32 cur1[4];       /* Contact_carry_position's new cur (cur1_w) */
    int cur1_w;
    s32 cur2[4];       /* Contact_push_out's new cur (cur2_w) */
    int cur2_w;
    s32 mvret;
    int f67_w;         /* Contact_push_out overwrites the scratchpad bytes 0xF6 / 0xF7 */
    u8 f6, f7;
    int pre_w;         /* Contact_carry_position does it */
    u8 pf6, pf7;
    int vw;            /* 1: Contact_carry_position overwrites object_pos, 2: it overwrites object_prev, 4: Contact_push_out overwrites object_pos */
    s32 vwv[4];
    s32 out[3];        /* Math_rotate_point_about_pivot's moved vector */
    s32 g;             /* Contact_probe_height */
    Mut mut[MAXMUT];
    u32 nmut;
} Case;

typedef unsigned long long U64;
typedef struct {
    u32 off, len;
    U64 val;
    int rel; /* 0: RAM offset, 1: relative to the target, 2: scratchpad offset, 3: relative to the object */
} St;
typedef struct {
    int kind;
    long long v[7];
    u32 nv;
    int has_rot, has_mv;
    s16 rot[3];
    s32 mv[3];
} Ex;
typedef struct {
    Case cs;
    int has_exp;
    u32 npre;
    St pre[40];
    u32 nex;
    Ex ex[MAXCALL];
    u32 nst;
    St st[40];
    s32 ret;
} Lit;

enum {
    F_NONE, F_NO_3C0, F_FLIP_INV, F_NO_HELD, F_PROBE_SWAP, F_ROT_T1, F_ROT_SWAP, F_NO_SUB200, F_RET4001, F_SIGN_GT, F_THR_8000, F_NO_Z, F_LE, F_NO_188, F_NO_80,
    F_VAL_FULL, F_F6_NE, F_NO_T74, F_WIN_NARROW, F_NO_T74_WIN, F_NO_PROBE2, F_FP_CUR, F_NO_1C, F_C_FOR_24, F_NO_NEG_RET, F_NO_30150, F_RET_R2, F_MV_VY, F_STRAY,
    F_GAP_LATE, F_REL_LATE, F_MOVE_V2, F_ZERO_VEC, F_FIVE, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "none", "Map_set_probe_vector skipped", "flip inverted", "hold test skipped", "probe arguments swapped", "flag-0 rotation only for a class-zero target", "relative angle swapped",
    "+0x46 without the 0x200", "result 0x4001", "sign test > 0", "threshold 0x8000", "Z axis skipped", "<= for <", "+0x188 not added", "+0x71 without 0x80", "val without the mask",
    "F6 test != 0", "+0x74 not cleared", "height window narrowed", "mode byte not tested", "second probe skipped", "saved mode from the current byte", "+0x1C not written",
    "+0x24 from cur[3]", "negative result continues", "Math_round_fixed_to_s16 skipped", "result of the second probe", "+0x48 from vy", "stray RAM store", "gap taken after the callees",
    "relative vector taken after the callees", "Contact_push_out gets object_prev", "zero vector not cleared", "class bit 0x10 only"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], tmp2_ram[PS1_RAM_SIZE],
    keep_ram[PS1_RAM_SIZE];
static u8 init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], m_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static Log c_log, m_log;
/* the C's and the model's results as changed pages against init_ram (pagediff.h: equal exactly when the full images are; m7-ftcap1); c_ram / m_ram are rebuilt from them where a full image is used */
static PdImg pd_c, pd_m;
static const Case *cur;
static Log *curlog;
static u32 nth_of[K_N + 2];
static void *role[R_N];
static int flaw;

static u32 rng_state = 0x51F08u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u32 rd16(u32 off) {
    u16 v;
    memcpy(&v, ps1ram + off, 2);
    return v;
}
static void wr16(u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(ps1ram + off, &h, 2);
}
static u32 rb(u32 off) {
    return ps1ram[off];
}
static void wb(u32 off, u32 v) {
    ps1ram[off] = (u8)v;
}
static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : NOPOS;
}

/* ---- the roles of the stack arrays ---- */
static int role_id(const void *p) {
    int r;

    for (r = 1; r < R_N; r++) {
        if (role[r] == p) {
            return r;
        }
    }
    return 100;
}
static int learn(int r, const void *p) {
    FT_CHECK(hoff(p) == NOPOS);
    if (role[r] == NULL) {
        role[r] = (void *)p;
    }
    return role_id(p);
}

/* ---- the controls that change a callee input across a call ----
 * pert_in() (before the entry log of the n-th call of a kind) flips bit 0 of one input byte (the scratchpad, the list fixture or the object record); pert_out() (at the double's return)
 * restores it: the final images stay identical, only a log that observes that input at entry can notice. */
typedef struct {
    int on, armed, kind, region, hits;
    u32 nth, off;
    u8 old;
} Pert;
static Pert pt;
static u8 *pert_ptr(void) {
    return pt.region == 0 ? g_scratch + pt.off : pt.region == 1 ? ps1ram + LIST_OFF + pt.off : ps1ram + cur->o + pt.off;
}
static void pert_in(int kind) {
    if (pt.on && pt.kind == kind && nth_of[kind] == pt.nth) {
        u8 *b = pert_ptr();

        pt.old = *b;
        *b ^= 1;
        pt.armed = 1;
        pt.hits++;
    }
}
static void pert_out(int kind) {
    if (pt.armed && pt.kind == kind) {
        *pert_ptr() = pt.old;
        pt.armed = 0;
    }
}

/* ---- the recording doubles ---- */
static Call *begin(int kind, u32 *n) {
    Call *c = NULL;

    *n = nth_of[kind]++;
    if (curlog->n < MAXCALL) {
        c = &curlog->c[curlog->n];
        memset(c, 0, sizeof(*c));
        c->kind = kind;
        memcpy(c->t, ps1ram + cur->t, TSN);
        memcpy(c->o, ps1ram + cur->o, OSN);
        memcpy(c->sp, g_scratch, PS1_SCRATCH_SIZE);
        memcpy(c->lst, ps1ram + LIST_OFF, LISTN);
    }
    curlog->n++;
    return c;
}
#define SN_V1 1
#define SN_V2 2
#define SN_CUR 4
#define SN_SAV 8
static void snap_arrays(Call *c, int mask) {
    if (c == NULL) {
        return;
    }
    if ((mask & SN_V1) && role[R_V1]) {
        memcpy(c->object_pos, role[R_V1], 12); /* the fourth word is not set when the table form of Contact_read_part_positions ran */
    }
    if ((mask & SN_V2) && role[R_V2]) {
        memcpy(c->object_prev, role[R_V2], 12);
    }
    if ((mask & SN_CUR) && role[R_CUR]) {
        memcpy(c->cur, role[R_CUR], 16);
    }
    if ((mask & SN_SAV) && role[R_SAV]) {
        memcpy(c->sav, role[R_SAV], 16);
    }
}
static void mutate(int kind, u32 n) {
    u32 i;

    for (i = 0; i < cur->nmut; i++) {
        const Mut *m = &cur->mut[i];

        if (m->kind == kind && m->nth == n) {
            if (m->base == 0) {
                ps1ram[cur->t + m->off] = m->val;
            } else if (m->base == 1) {
                ps1ram[cur->o + m->off] = m->val;
            } else {
                g_scratch[m->off] = m->val;
            }
        }
    }
}

static s32 d_probe(u32 target, u32 obj, s32 *vec, s32 flag, u32 mode) {
    u32 n;
    Call *c;
    s32 r;

    pert_in(K_PROBE);
    c = begin(K_PROBE, &n);
    r = cur->pr[n < 2 ? n : 1];

    learn(R_V1, vec);

    if (c) {
        c->v[0] = target;
        c->v[1] = obj;
        c->v[2] = role_id(vec);
        c->v[3] = flag;
        c->v[4] = mode;
        snap_arrays(c, SN_V1 | SN_V2 | SN_CUR | SN_SAV);
    }
    mutate(K_PROBE, n);
    pert_out(K_PROBE);
    return r;
}
static void d_pre(u32 obj, u32 target, s32 *object_pos, s32 *object_prev, s32 *cu, s32 *sa) {
    u32 n;
    Call *c;
    int rc, rs;

    pert_in(K_PRE);
    c = begin(K_PRE, &n);
    rc = learn(R_CUR, cu);
    rs = learn(R_SAV, sa);

    learn(R_V1, object_pos);
    learn(R_V2, object_prev);

    if (c) {
        c->v[0] = obj;
        c->v[1] = target;
        c->v[2] = role_id(object_pos);
        c->v[3] = role_id(object_prev);
        c->v[4] = rc;
        c->v[5] = rs;
        snap_arrays(c, SN_V1 | SN_V2 | SN_CUR | SN_SAV);
    }
    if (cur->cur1_w) {
        memcpy(cu, cur->cur1, 16);
    }
    if (cur->vw & 1) {
        memcpy(object_pos, cur->vwv, 16);
    }
    if (cur->vw & 2) {
        memcpy(object_prev, cur->vwv, 16);
    }
    if (cur->pre_w) {
        g_scratch[0xF6] = cur->pf6;
        g_scratch[0xF7] = cur->pf7;
    }
    mutate(K_PRE, n);
    pert_out(K_PRE);
}
static s32 d_move(u32 obj, s32 *object_pos, s32 *cu, s32 *sa, s32 flag, u32 mode) {
    u32 n;
    Call *c;

    pert_in(K_MOVE);
    c = begin(K_MOVE, &n);
    if (c) {
        c->v[0] = obj;
        c->v[1] = role_id(object_pos);
        c->v[2] = role_id(cu);
        c->v[3] = role_id(sa);
        c->v[4] = flag;
        c->v[5] = mode;
        snap_arrays(c, SN_V1 | SN_V2 | SN_CUR | SN_SAV);
    }
    if (cur->cur2_w) {
        memcpy(cu, cur->cur2, 16);
    }
    if (cur->vw & 4) {
        memcpy(object_pos, cur->vwv, 16);
    }
    if (cur->f67_w) {
        g_scratch[0xF6] = cur->f6;
        g_scratch[0xF7] = cur->f7;
    }
    mutate(K_MOVE, n);
    pert_out(K_MOVE);
    return cur->mvret;
}
static void d_rot(SVECTOR *r, MATRIX *m) {
    u32 n, i, j;
    Call *c;
    int rr, rm;
    s32 sum = r->vx * 3 + r->vy * 5 + r->vz * 7;

    pert_in(K_ROT);
    c = begin(K_ROT, &n);
    rr = learn(R_ROT, r);
    rm = learn(R_M, m);

    if (c) {
        c->v[0] = rr;
        c->v[1] = rm;
        c->rot[0] = r->vx;
        c->rot[1] = r->vy;
        c->rot[2] = r->vz;
    }
    memset(m, 0xA5, sizeof(*m));
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            m->m[i][j] = (s16)(sum + (s32)(i * 16 + j + 1));
        }
        m->t[i] = 0x1000 * ((s32)i + 1) + sum;
    }
    mutate(K_ROT, n);
    pert_out(K_ROT);
}
static void d_apply(MATRIX *m, VECTOR *a, VECTOR *b) {
    u32 n;
    Call *c;
    int rm, ra, rz;

    pert_in(K_APPLY);
    c = begin(K_APPLY, &n);
    rm = role_id(m);
    ra = learn(R_MV, a);
    rz = learn(R_ZR, b);

    if (c) {
        c->v[0] = rm;
        c->v[1] = ra;
        c->v[2] = rz;
        memcpy(c->m, m, sizeof(c->m));
        c->mv[0] = a->vx;
        c->mv[1] = a->vy;
        c->mv[2] = a->vz;
        c->zr[0] = b->vx;
        c->zr[1] = b->vy;
        c->zr[2] = b->vz;
    }
    a->vx = cur->out[0];
    a->vy = cur->out[1];
    a->vz = cur->out[2];
    mutate(K_APPLY, n);
    pert_out(K_APPLY);
}
static long long gen(int kind, long long a, long long b, long long c) {
    u32 n;
    Call *rec;

    (void)c;
    if (kind != FTG_30150) {
        FT_CHECK(0); /* no other generic-hook callee is expected */
        return 0;
    }
    pert_in(K_RND);
    rec = begin(K_RND, &n);
    if (rec) {
        rec->v[0] = hoff((const void *)(intptr_t)a);
        rec->v[1] = hoff((const void *)(intptr_t)b);
    }
    mutate(K_RND, n);
    pert_out(K_RND);
    return 0;
}

static void install(void) {
    ft_hook_Contact_probe_floor = d_probe;
    ft_hook_Contact_carry_position = d_pre;
    ft_hook_Contact_push_out = d_move;
    ft_hook_RotMatrixYXZ = d_rot;
    ft_hook_Math_rotate_point_about_pivot = d_apply;
    ft_gen_hook = gen;
}
static void uninstall(void) {
    ft_hook_Contact_probe_floor = NULL;
    ft_hook_Contact_carry_position = NULL;
    ft_hook_Contact_push_out = NULL;
    ft_hook_RotMatrixYXZ = NULL;
    ft_hook_Math_rotate_point_about_pivot = NULL;
    ft_gen_hook = NULL;
}

/* ---- the model: the asm in its order ---- */
static u32 cls_of(u32 b) { /* Pool_class_of_id */
    if (b < 0x20) {
        return b & 0x10;
    }
    return (b & 0xE0) == 0xA0 ? 0x80 : (b & 0xE0);
}
static void model_3c0(u32 w) { /* Map_set_probe_vector */
    u32 i;

    if (flaw == F_NO_3C0) {
        return;
    }
    for (i = 0; i < 3; i++) {
        u32 v = w != 0 ? rd32((w & 0x1FFFFFFFu) + 4 * i) : 0;

        memcpy(g_scratch + 0x124 + 4 * i, &v, 4);
    }
}
/* the asm's axis test (80052244..80052378 and its two copies): the delay-slot subu runs on both paths */
static int axis_model(s32 a, s32 b) {
    s32 v0, object_pos = a, a0, v1b;

    if (object_pos != 0) {
        v0 = b ^ object_pos;
        if (flaw == F_SIGN_GT ? v0 > 0 : v0 >= 0) {
            return 0;
        }
    }
    v0 = b;
    a0 = (s32)((u32)v0 - (u32)object_pos);
    v1b = (s32)((u32)object_pos - (u32)v0);
    if (a0 >= 0) {
        object_pos = (s32)((u32)a0 + (flaw == F_THR_8000 ? 0xFFFF8000u : 0xFFF80000u));
    } else {
        object_pos = (s32)((u32)v1b + (flaw == F_THR_8000 ? 0xFFFF8000u : 0xFFF80000u));
    }
    v0 = a;
    if (v0 < 0) {
        v0 = (s32)(0u - (u32)v0);
    }
    return flaw == F_LE ? v0 <= object_pos : v0 < object_pos;
}
static s32 model(const Case *cs) {
    u32 s2 = cs->t, s3 = cs->o, s6 = cs->obj2, s7 = (u32)cs->flag, s5, val = cs->val, t1;
    s32 object_pos[4], object_prev[4], c38[4], c48[4], d58[3], d88[3];
    VECTOR sp98, spA8;
    SVECTOR spB8;
    MATRIX sp18;
    s32 fp, s0, v0;
    u32 a1;

    memset(object_pos, 0, sizeof(object_pos));
    fp = (s8)rb(s2 + 0x74);
    Contact_read_part_positions(A_(s3), object_pos, object_prev, cs->arg); /* the production C, verified against the asm: runs for real */
    model_3c0(rd32(s2 + 0x78));
    s5 = ((flaw == F_FIVE ? ((rb(s2 + 1) & 0x10) == 0) : (cls_of(rb(s2 + 1)) == 0)) ? 1u : 0u) << 15;
    if (flaw == F_FLIP_INV) {
        s5 ^= 0x8000;
    }
    v0 = flaw == F_PROBE_SWAP ? d_probe(A_(s3), A_(s2), object_pos, (s32)s7, s5) : d_probe(A_(s2), A_(s3), object_pos, (s32)s7, s5);
    if (v0 == 0) {
        if (flaw != F_NO_HELD && (s8)rb(s2 + 0x76) == 0) {
            return 0;
        }
        if (s6 != rd32(s2 + 0xC0)) {
            return 0;
        }
        sp98.vx = (s16)rd16(s3 + 0x44);
        sp98.vy = (s16)rd16(s3 + 0x46);
        sp98.vz = (s16)rd16(s3 + 0x48);
        if (s7 == 0) {
            a1 = flaw == F_ROT_SWAP ? rd16(s2 + 0x54) - rd16(s3 + 0x54) : rd16(s3 + 0x54) - rd16(s2 + 0x54);
            spB8.vx = (s16)a1;
            spB8.vy = (s16)(rd16(s3 + 0x56) - rd16(s2 + 0x56));
            spB8.vz = (s16)(rd16(s3 + 0x58) - rd16(s2 + 0x58));
            if (flaw == F_ROT_T1 ? rb(s2 + 1) != 0 : rb(s2 + 1) == 0) {
                spB8.vx = (s16)(a1 + rd16(s2 + 0x114));
                spB8.vy = (s16)((u32)(u16)spB8.vy + rd16(s2 + 0x116));
                spB8.vz = (s16)((u32)(u16)spB8.vz + rd16(s2 + 0x118));
            }
        } else {
            if (rb(s2 + 1) != 0) {
                goto L800520C0;
            }
            spB8.vx = (s16)rd16(s2 + 0x114);
            spB8.vy = (s16)rd16(s2 + 0x116);
            spB8.vz = (s16)rd16(s2 + 0x118);
        }
        d_rot(&spB8, &sp18);
        spA8.vx = 0;
        spA8.vy = 0;
        if (flaw != F_ZERO_VEC) {
            spA8.vz = 0;
        } else {
            spA8.vz = 1;
        }
        d_apply(&sp18, &sp98, &spA8);
    L800520C0:
        wr16(s2 + 0x44, rd16(s2 + 0x44) + (u32)sp98.vx);
        v0 = (s32)(rd16(s2 + 0x48) + (u32)(flaw == F_MV_VY ? sp98.vy : sp98.vz));
        wr16(s2 + 0x48, (u32)v0);
        if ((s8)rb(s2 + 0x74) != 0) {
            wr16(s2 + 0x46, rd16(s2 + 0x46) + (u32)sp98.vy);
        } else {
            wr16(s2 + 0x46, rd16(s2 + 0x46) - (flaw == F_NO_SUB200 ? 0u : 0x200u) + (u32)sp98.vy);
        }
        wb(s2 + 0x76, 0);
        wr32(s2 + 0xC0, 0);
        return flaw == F_RET4001 ? 0x4001 : 0x4000;
    }
    c38[0] = (s32)rd32(s2 + 0x1C);
    c38[1] = (s32)rd32(s2 + 0x20);
    c38[2] = (s32)rd32(s2 + 0x24);
    c38[3] = (s32)rd32(s2 + 0x28);
    c48[0] = (s32)rd32(s2 + 0x34);
    c48[1] = (s32)rd32(s2 + 0x38);
    c48[2] = (s32)rd32(s2 + 0x3C);
    c48[3] = (s32)rd32(s2 + 0x40);
    d58[0] = (s32)((u32)c38[0] - (u32)c48[0]);
    d58[1] = (s32)((u32)c38[1] - (u32)c48[1]);
    d58[2] = (s32)((u32)c38[2] - (u32)c48[2]);
    d88[0] = (s32)((u32)object_pos[0] - (u32)object_prev[0]);
    d88[1] = (s32)((u32)object_pos[1] - (u32)object_prev[1]);
    d88[2] = (s32)((u32)object_pos[2] - (u32)object_prev[2]);
    g_scratch[0xF6] = (u8)rb(s2 + 0x74);
    g_scratch[0xF7] = (u8)rb(s2 + 0x76);
    d_pre(A_(s3), A_(s2), object_pos, object_prev, c38, c48);
    s0 = flaw == F_MOVE_V2 ? d_move(A_(s3), object_prev, c38, c48, (s32)s7, s5) : d_move(A_(s3), object_pos, c38, c48, (s32)s7, s5);
    if (flaw == F_GAP_LATE) {
        d58[0] = (s32)((u32)c38[0] - (u32)c48[0]);
        d58[1] = (s32)((u32)c38[1] - (u32)c48[1]);
        d58[2] = (s32)((u32)c38[2] - (u32)c48[2]);
    }
    if (flaw == F_REL_LATE) {
        d88[0] = (s32)((u32)object_pos[0] - (u32)object_prev[0]);
        d88[1] = (s32)((u32)object_pos[1] - (u32)object_prev[1]);
        d88[2] = (s32)((u32)object_pos[2] - (u32)object_prev[2]);
    }
    if (s0 <= 0) {
        if (s0 >= 0 || flaw == F_NO_NEG_RET) {
            goto L80052440;
        }
        return 0;
    }
    if (axis_model(d58[0], d88[0]) || axis_model(d58[1], d88[1]) || (flaw != F_NO_Z && axis_model(d58[2], d88[2]))) {
        if (rb(s2 + 1) != 0 || (s8)g_scratch[0xF7] != 0) {
            goto L800523EC;
        }
        t1 = val;
        if (flaw != F_NO_188) {
            wr32(s2 + 0x188, (rd32(s2 + 0x188) + (flaw == F_VAL_FULL ? t1 : (t1 & 0xFF))) | (t1 & 0xFFFFFF00u));
        }
        v0 = (s32)((u32)(s32)(s16)rd16(s3 + 0x56) - (u32)(s32)(s16)rd16(s2 + 0x56) + (u32)(s32)(s16)rd16(s2 + 0x116));
        v0 = (s32)(((u32)v0 & 0xFFF) + 0x200) >> 10;
        v0 = (v0 & 3) + 1;
        wb(s2 + 0x71, flaw == F_NO_80 ? (u32)v0 : ((u32)v0 | 0x80));
    }
L800523EC:
    v0 = (s8)g_scratch[0xF6];
    if (flaw == F_F6_NE ? v0 == 0 : v0 != 0) {
        goto L80052440;
    }
    if ((s8)g_scratch[0xF7] == 0) {
        goto L80052440;
    }
    if (flaw != F_NO_T74) {
        wb(s2 + 0x74, (u32)v0);
    }
    wr32(s2 + 0xC0, s6);
    wb(s2 + 0x76, g_scratch[0xF7]);
L80052440:
    if (flaw != F_NO_1C) {
        wr32(s2 + 0x1C, (u32)c38[0]);
    }
    wr32(s2 + 0x24, flaw == F_C_FOR_24 ? (u32)c38[3] : (u32)c38[2]);
    v0 = flaw == F_NO_PROBE2 ? 0 : d_probe(A_(s2), A_(s3), object_pos, (s32)s7, s5);
    if (v0 != 0) {
        s32 g = (s32)rd32(G_OFF), a0 = (s32)rd32(s2 + 0x20);

        if ((s32)((u32)g - 0x40000u) < a0 && a0 < (s32)((u32)g + (flaw == F_WIN_NARROW ? 0x20000u : 0x200000u)) && (flaw == F_NO_T74_WIN || (s8)rb(s2 + 0x74) == 0)) {
            wr32(s2 + 0x20, (u32)g);
            wb(s2 + 0x76, 1);
            wr32(s2 + 0xC0, s6);
        } else {
            wr32(s2 + 0x20, (u32)c38[1]);
        }
        if (flaw == F_RET_R2) {
            s0 = v0;
        }
    } else {
        wr32(s2 + 0x20, (u32)c38[1]);
        if ((s8)rb(s2 + 0x76) != 0) {
            wb(s2 + 0x74, flaw == F_FP_CUR ? rb(s2 + 0x74) ^ 1 : (u32)fp);
            wb(s2 + 0x76, 0);
            wr32(s2 + 0xC0, 0);
        }
    }
    if (flaw != F_NO_30150) {
        gen(FTG_30150, (long long)(intptr_t)(ps1ram + s2 + 0x1C), (long long)(intptr_t)(ps1ram + s2 + 0x14), 0);
    }
    if (flaw == F_STRAY) {
        ps1ram[0x1F0010] ^= 1;
    }
    return s0;
}

/* ---- fixtures ---- */
static void apply_st(u8 *ram, u8 *scr, const Case *cs, const St *x) {
    u32 o = x->off + (x->rel == 1 ? cs->t : x->rel == 3 ? cs->o : 0), k;
    u8 *dst = x->rel == 2 ? scr : ram;

    for (k = 0; k < x->len; k++) {
        dst[o + k] = (u8)(x->val >> (8 * k));
    }
}
/* the fixture is a valid list: +0x88 leads to it, each entry's part table lies inside it and holds cnt parts, every part's type selector (type & 0xF0) >> 4 is inside the eight-entry
 * Map_box_tests table (0..7), and the walk ends at the entry with a zero part table within LISTN bytes */
static void list_valid(const Case *cs) {
    u32 ent = rd32(rd32(cs->o + 0x88) & 0x1FFFFFFFu) & 0x1FFFFFFFu, k, n = 0;

    FT_CHECK(rd32(cs->o + 0x88) == A_(LIST_OFF));
    FT_CHECK(ent >= LIST_OFF && ent < LIST_OFF + LISTN);
    while (rd32(ent + 8) != 0) {
        u32 part = rd32(ent + 8) & 0x1FFFFFFFu, cnt = rd32(ent + 0xC);

        FT_CHECK(cnt >= 1 && part >= LIST_OFF && part + 8 * cnt <= LIST_OFF + LISTN);
        for (k = 0; k < cnt; k++) {
            FT_CHECK(((rd16(part + 8 * k + 4) & 0xF0u) >> 4) < 8);
        }
        ent += 0x10;
        FT_CHECK(ent + 0x10 <= LIST_OFF + LISTN);
        n++;
    }
    FT_CHECK(n == 2);
}
/* a valid box list for the object's +0x88 word: +0x88 -> LIST_OFF, whose word leads to the entries (16 bytes: four halfwords, the part table, the count) up to the one with a zero
 * part table; the parts are 8-byte entries (two halfwords, a type halfword and one more). Every byte carries a distinct value, so a callee input that changes is seen. */
static void seed_list(const Case *cs) {
    u32 i;

    for (i = 0; i < LISTN; i++) {
        ps1ram[LIST_OFF + i] = (u8)(0x40u + 7u * i);
    }
    wr32(LIST_OFF, A_(LIST_OFF + 0x10));
    wr32(LIST_OFF + 0x10 + 8, A_(LIST_OFF + 0x60));
    wr32(LIST_OFF + 0x10 + 0xC, 2);
    wr32(LIST_OFF + 0x20 + 8, A_(LIST_OFF + 0x80));
    wr32(LIST_OFF + 0x20 + 0xC, 1);
    wr32(LIST_OFF + 0x30 + 8, 0);
    wr16(LIST_OFF + 0x64, 0x34); /* the patterned fill gave these part types selectors 15 and 13: set supported ones (selector 3, 5, 7) */
    wr16(LIST_OFF + 0x6C, 0x56);
    wr16(LIST_OFF + 0x84, 0x72);
    wr32(cs->o + 0x88, A_(LIST_OFF));
    list_valid(cs);
}
static void setup(const Lit *l) {
    const Case *cs = &l->cs;
    u32 i;

    pd_epoch(base_ram); /* ps1ram = base_ram (only the pages written since the last setup are copied) */
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    wr32(G_OFF, (u32)cs->g);
    seed_list(cs);
    for (i = 0; i < l->npre; i++) {
        apply_st(ps1ram, g_scratch, cs, &l->pre[i]);
    }
    if (cs->arg < 0) { /* Contact_read_part_positions copies the object's current and previous positions: object_pos and object_prev come from them */
        memcpy(ps1ram + cs->o + 0x1C, cs->object_pos, 16);
        memcpy(ps1ram + cs->o + 0x34, cs->object_prev, 16);
    }
}

static int logs_equal(const Log *a, const Log *b) {
    u32 i;

    if (a->n != b->n) {
        return 0;
    }
    for (i = 0; i < a->n && i < MAXCALL; i++) {
        if (memcmp(&a->c[i], &b->c[i], sizeof(Call)) != 0) {
            return 0;
        }
    }
    return 1;
}
static void dump_log(const char *who, const Log *l) {
    u32 i, j;

    fprintf(stderr, "  %s: %u calls:", who, l->n);
    for (i = 0; i < l->n && i < MAXCALL; i++) {
        fprintf(stderr, " %d(", l->c[i].kind);
        for (j = 0; j < 6; j++) {
            fprintf(stderr, "%lld%s", l->c[i].v[j], j < 5 ? "," : "");
        }
        fprintf(stderr, ")");
    }
    fprintf(stderr, "\n");
}
static void report_diff(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "Contact_test_object: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* the bytes the function may change: the target record's written ranges and the bytes a scripted effect names; every other byte of `res` equals `init` */
static int outside_unchanged(const u8 *res, const u8 *init, const Case *cs) {
    u32 i, t = cs->t;

    memcpy(tmp2_ram, res, PS1_RAM_SIZE);
    memcpy(tmp2_ram + t + 0x14, init + t + 0x14, 6);
    memcpy(tmp2_ram + t + 0x1C, init + t + 0x1C, 12);
    memcpy(tmp2_ram + t + 0x44, init + t + 0x44, 6);
    memcpy(tmp2_ram + t + 0x71, init + t + 0x71, 1);
    memcpy(tmp2_ram + t + 0x74, init + t + 0x74, 1);
    memcpy(tmp2_ram + t + 0x76, init + t + 0x76, 1);
    memcpy(tmp2_ram + t + 0xC0, init + t + 0xC0, 4);
    memcpy(tmp2_ram + t + 0x188, init + t + 0x188, 4);
    for (i = 0; i < cs->nmut; i++) {
        if (cs->mut[i].base == 0) {
            tmp2_ram[t + cs->mut[i].off] = init[t + cs->mut[i].off];
        } else if (cs->mut[i].base == 1) {
            tmp2_ram[cs->o + cs->mut[i].off] = init[cs->o + cs->mut[i].off];
        }
    }
    return memcmp(tmp2_ram, init, PS1_RAM_SIZE) == 0;
}
static int scratch_ok(const u8 *res, const u8 *init, const Case *cs) {
    u8 t[PS1_SCRATCH_SIZE];
    u32 i;

    memcpy(t, res, sizeof(t));
    memcpy(t + 0x124, init + 0x124, 12);
    t[0xF6] = init[0xF6];
    t[0xF7] = init[0xF7];
    for (i = 0; i < cs->nmut; i++) {
        if (cs->mut[i].base == 2) {
            t[cs->mut[i].off] = init[cs->mut[i].off];
        }
    }
    return memcmp(t, init, sizeof(t)) == 0;
}

static int ncases, nlit, ncontrols;
static int rejected[F_NFLAW];
static int stray_pos;
static s32 c_ret, m_ret;

static void stray_controls(const u8 *res, const u8 *want, const Case *cs, int all) {
    u32 pos[8], k, lo, hi;

    pos[0] = 0x1F0010u;
    pos[1] = cs->t - 1u;
    pos[2] = cs->t + TSN;
    pos[3] = cs->t + 0x28;
    pos[4] = cs->t + 0x43;
    pos[5] = cs->t + 0x188 + 4;
    pos[6] = 0;
    pos[7] = PS1_RAM_SIZE - 1u;
    lo = all ? 0u : (u32)(stray_pos++ % 8);
    hi = all ? 8u : lo + 1u;
    for (k = lo; k < hi; k++) {
        memcpy(tmp_ram, res, PS1_RAM_SIZE);
        tmp_ram[pos[k]] ^= 1;
        ncontrols++;
        FT_CHECK(memcmp(tmp_ram, want, PS1_RAM_SIZE) != 0);
    }
}

static void reset_run(const Case *cs, Log *lg) {
    cur = cs;
    curlog = lg;
    memset(lg, 0, sizeof(*lg));
    memset(nth_of, 0, sizeof(nth_of));
    memset(role, 0, sizeof(role));
}
/* the entry image init_ram/init_scr, the C's run, its result into pd_c and c_ram/c_scr, ps1ram and g_scratch back to the entry */
static void run_c(const Case *cs) {
    pd_snap(init_ram, init_scr);
    reset_run(cs, &c_log);
    install();
    c_ret = Contact_test_object(A_(cs->o), A_(cs->t), cs->obj2, cs->arg, cs->val, cs->flag);
    uninstall();
    pd_take(&pd_c, init_ram, init_scr);
    pd_expand(c_ram, c_scr, &pd_c);
}
/* the model's run from the entry (ps1ram and g_scratch equal init_ram/init_scr), its result into pd_m, both back to the entry; m_ram/m_scr are rebuilt by the caller where used */
static void run_model(const Case *cs, int f) {
    reset_run(cs, &m_log);
    flaw = f;
    m_ret = model(cs);
    flaw = 0;
    pd_take(&pd_m, init_ram, init_scr);
}

/* The change-then-restore controls: for every call of the baseline log, flip one input byte just before the callee's entry log and restore it on return (so the images stay equal): the
 * log must differ from the baseline. Inputs: every scratchpad byte, every byte of the list fixture, the object's +0x88 word. */
static Log p_log;
static int nctl, nctl_rows;
static void input_controls(const Lit *lit) {
    const Case *cs = &lit->cs;
    u32 i, k, n;
    int region;
    int seen[K_N + 2];

    memset(seen, 0, sizeof(seen));
    for (i = 0; i < c_log.n && i < MAXCALL; i++) {
        int kind = c_log.c[i].kind;
        u32 nth = (u32)seen[kind]++;

        for (region = 0; region < 3; region++) {
            u32 cnt = region == 0 ? PS1_SCRATCH_SIZE : region == 1 ? LISTN : 4;

            for (k = 0; k < cnt; k++) {
                memset(&pt, 0, sizeof(pt));
                pt.on = 1;
                pt.kind = kind;
                pt.nth = nth;
                pt.region = region;
                pt.off = region == 2 ? 0x88 + k : k;
                setup(lit);
                reset_run(cs, &p_log);
                install();
                (void)Contact_test_object(A_(cs->o), A_(cs->t), cs->obj2, cs->arg, cs->val, cs->flag);
                uninstall();
                n = (u32)pt.hits;
                memset(&pt, 0, sizeof(pt));
                FT_CHECK(n == 1);
                nctl++;
                if (logs_equal(&c_log, &p_log)) {
                    fprintf(stderr, "Contact_test_object: row \"%s\": a changed-and-restored input (call %u of kind %d, region %d, byte 0x%X) was not seen by the entry log\n", cs->name, (unsigned)i, kind,
                            region, region == 2 ? 0x88 + k : k);
                }
                FT_CHECK(!logs_equal(&c_log, &p_log));
            }
        }
    }
    nctl_rows++;
}

static void check_case(const Lit *lit, int with_flaws) {
    const Case *cs = &lit->cs;
    int f;

    setup(lit);
    run_c(cs);
    ncases++;
    FT_CHECK(c_log.n <= MAXCALL);
    FT_CHECK(outside_unchanged(c_ram, init_ram, cs));
    FT_CHECK(scratch_ok(c_scr, init_scr, cs));

    if (lit->has_exp) {
        u32 i, j;
        int ok = c_log.n == lit->nex && c_ret == lit->ret;

        for (i = 0; ok && i < lit->nex; i++) {
            ok = c_log.c[i].kind == lit->ex[i].kind;
            for (j = 0; ok && j < lit->ex[i].nv; j++) {
                ok = c_log.c[i].v[j] == lit->ex[i].v[j];
            }
            if (ok && lit->ex[i].has_rot) {
                ok = memcmp(c_log.c[i].rot, lit->ex[i].rot, 6) == 0;
            }
            if (ok && lit->ex[i].has_mv) {
                ok = memcmp(c_log.c[i].mv, lit->ex[i].mv, 12) == 0;
            }
        }
        if (!ok) {
            fprintf(stderr, "Contact_test_object: literal row \"%s\": the call list or the result (%d, want %d) differs\n", cs->name, (int)c_ret, (int)lit->ret);
            dump_log("C", &c_log);
        }
        FT_CHECK(ok);
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        memcpy(exp_scr, init_scr, PS1_SCRATCH_SIZE);
        for (i = 0; i < lit->nst; i++) {
            apply_st(exp_ram, exp_scr, cs, &lit->st[i]);
        }
        if (memcmp(c_ram, exp_ram, PS1_RAM_SIZE) != 0) {
            report_diff(cs->name, "C vs the literal image", c_ram, exp_ram);
        }
        FT_CHECK(memcmp(c_ram, exp_ram, PS1_RAM_SIZE) == 0);
        if (memcmp(c_scr, exp_scr, PS1_SCRATCH_SIZE) != 0) {
            fprintf(stderr, "Contact_test_object: literal row \"%s\": the scratchpad differs\n", cs->name);
        }
        FT_CHECK(memcmp(c_scr, exp_scr, PS1_SCRATCH_SIZE) == 0);
        stray_controls(c_ram, exp_ram, cs, 1);
        nlit++;
        if (c_log.n >= 3 && nctl_rows < 4) {
            input_controls(lit);
            /* back to the entry: setup() is deterministic, and the check proves it (the flawed runs below start from init_ram and compare with pd_c, held against it) */
            setup(lit);
            FT_CHECK(memcmp(ps1ram, init_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, init_scr, PS1_SCRATCH_SIZE) == 0);
            pd_snap(init_ram, init_scr);
        }
    }

    for (f = 0; f < F_NFLAW; f++) {
        if (f != F_NONE && (!with_flaws || rejected[f] > 40)) {
            continue;
        }
        /* every run starts from the entry: until m7-ftcap1 by setup() and a new copy of init_ram (the same bytes: setup() is deterministic); now pd_take() has put
         * ps1ram and g_scratch back to init_ram/init_scr byte for byte after the previous run; the list fixture's checks setup() made are kept, on those same bytes */
        list_valid(cs);
        run_model(cs, f);
        if (f == F_NONE) {
            int eq;

            pd_expand(m_ram, m_scr, &pd_m);
            eq = logs_equal(&c_log, &m_log) && c_ret == m_ret && memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0 && memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) == 0;
            if (!eq) {
                fprintf(stderr, "Contact_test_object: %s (t 0x%X, o 0x%X, flag %d): the C and the asm model differ (result %d vs %d)\n", cs->name, cs->t, cs->o, cs->flag, (int)c_ret, (int)m_ret);
                dump_log("C", &c_log);
                dump_log("model", &m_log);
                report_diff(cs->name, "model vs C", m_ram, c_ram);
            }
            FT_CHECK(eq);
            FT_CHECK(outside_unchanged(m_ram, init_ram, cs));
            FT_CHECK(scratch_ok(m_scr, init_scr, cs));
            if (lit->has_exp) {
                FT_CHECK(memcmp(m_ram, exp_ram, PS1_RAM_SIZE) == 0);
                FT_CHECK(m_ret == lit->ret);
            }
            stray_controls(c_ram, m_ram, cs, 0);
        } else if (!logs_equal(&c_log, &m_log) || c_ret != m_ret || !pd_equal(&pd_m, &pd_c)) {
            rejected[f]++;
        }
    }
    pd_epoch(base_ram);
}

/* ---- the literal rows ---- */
static void pre(Lit *l, u32 off, u32 len, U64 val, int rel) {
    l->pre[l->npre++] = (St){off, len, val, rel};
}
static void st(Lit *l, u32 off, u32 len, U64 val, int rel) {
    l->st[l->nst++] = (St){off, len, val, rel};
}
static Ex *ex(Lit *l, int kind, long long a, long long b, long long c, long long d, long long e, long long f, u32 nv) {
    Ex *x = &l->ex[l->nex++];

    memset(x, 0, sizeof(*x));
    x->kind = kind;
    x->nv = nv;
    x->v[0] = a;
    x->v[1] = b;
    x->v[2] = c;
    x->v[3] = d;
    x->v[4] = e;
    x->v[5] = f;
    return x;
}
#define EX_PROBE(l, t, o, flag, flip) ex(l, K_PROBE, A_(t), A_(o), R_V1, flag, flip, 0, 5)
#define EX_PRE(l, t, o) ex(l, K_PRE, A_(o), A_(t), R_V1, R_V2, R_CUR, R_SAV, 6)
#define EX_MOVE(l, t, o, flag, flip) ex(l, K_MOVE, A_(o), R_V1, R_CUR, R_SAV, flag, flip, 6)
#define EX_RND(l, t) ex(l, K_RND, (t) + 0x1C, (t) + 0x14, 0, 0, 0, 0, 2)

static void lit_start(Lit *l, const char *name, s32 flag) {
    memset(l, 0, sizeof(*l));
    l->has_exp = 1;
    l->cs.name = name;
    l->cs.t = T0;
    l->cs.o = O0;
    l->cs.obj2 = 0x1234;
    l->cs.val = 0x12345678;
    l->cs.arg = -1;
    l->cs.flag = flag;
    l->cs.g = 0x00300000;
    l->cs.mvret = 1;
    pre(l, 0x78, 4, 0, 1);
    pre(l, 0x1C, 4, 0x1000, 1);
    pre(l, 0x20, 4, 0x2000, 1);
    pre(l, 0x24, 4, 0x3000, 1);
    pre(l, 0x34, 4, 0x1000, 1);
    pre(l, 0x38, 4, 0x2000, 1);
    pre(l, 0x3C, 4, 0x3000, 1);
}
/* the three scratchpad words Map_set_probe_vector stores when the target's +0x78 word is zero */
static void st_zero_vec(Lit *l) {
    st(l, 0x124, 4, 0, 2);
    st(l, 0x128, 4, 0, 2);
    st(l, 0x12C, 4, 0, 2);
}

static void literal_rows(void) {
    Lit l;
    u32 T = T0, O = O0;
    u32 i;

    memset(base_ram, 0, PS1_RAM_SIZE);
    pd_ref_changed();

    /* A: no contact, flag 0, class zero (t[1] = 0), mode byte 1, held by 0x1234: the displacement (0x10, -0x10, 0x20) is turned by the angles
     * (0x0100 - 0x0040 + 1, 0x0050 - 0x0060 + 0x10, 0 - 1 + 1) = (0xC1, 0, 0), the double returns (0x100, 0x200, -0x100): +0x44 0x0F00 -> 0x1000, +0x48 0x0010 -> 0xFF10,
     * +0x46 0x2000 -> 0x2200 (mode byte nonzero: no 0x200), the hold released, result 0x4000 */
    lit_start(&l, "A release, flag 0", 0);
    l.cs.pr[0] = 0;
    l.cs.out[0] = 0x100;
    l.cs.out[1] = 0x200;
    l.cs.out[2] = -0x100;
    pre(&l, 1, 1, 0, 1);
    pre(&l, 0x74, 1, 1, 1);
    pre(&l, 0x76, 1, 1, 1);
    pre(&l, 0xC0, 4, 0x1234, 1);
    pre(&l, 0x44, 2, 0x0F00, 1);
    pre(&l, 0x46, 2, 0x2000, 1);
    pre(&l, 0x48, 2, 0x0010, 1);
    pre(&l, 0x44, 2, 0x0010, 3);
    pre(&l, 0x46, 2, 0xFFF0, 3);
    pre(&l, 0x48, 2, 0x0020, 3);
    pre(&l, 0x54, 2, 0x0100, 3);
    pre(&l, 0x56, 2, 0x0050, 3);
    pre(&l, 0x58, 2, 0x0000, 3);
    pre(&l, 0x54, 2, 0x0040, 1);
    pre(&l, 0x56, 2, 0x0060, 1);
    pre(&l, 0x58, 2, 0x0001, 1);
    pre(&l, 0x114, 2, 0x0001, 1);
    pre(&l, 0x116, 2, 0x0010, 1);
    pre(&l, 0x118, 2, 0x0001, 1);
    EX_PROBE(&l, T, O, 0, 0x8000);
    ex(&l, K_ROT, R_ROT, R_M, 0, 0, 0, 0, 2);
    l.ex[l.nex - 1].has_rot = 1;
    l.ex[l.nex - 1].rot[0] = 0xC1;
    l.ex[l.nex - 1].rot[1] = 0;
    l.ex[l.nex - 1].rot[2] = 0;
    ex(&l, K_APPLY, R_M, R_MV, R_ZR, 0, 0, 0, 3);
    l.ex[l.nex - 1].has_mv = 1;
    l.ex[l.nex - 1].mv[0] = 0x10;
    l.ex[l.nex - 1].mv[1] = -0x10;
    l.ex[l.nex - 1].mv[2] = 0x20;
    st_zero_vec(&l);
    st(&l, 0x44, 2, 0x1000, 1);
    st(&l, 0x48, 2, 0xFF10, 1);
    st(&l, 0x46, 2, 0x2200, 1);
    st(&l, 0x76, 1, 0, 1);
    st(&l, 0xC0, 4, 0, 1);
    l.ret = 0x4000;
    check_case(&l, 1);

    /* B: no contact, flag 1, class 0x20 (t[1] = 0x20: no rotation, the mode byte 0 takes the extra -0x200): +0x44 += 0x10, +0x48 += 0x20, +0x46 = 0x2000 - 0x200 - 0x10 = 0x1DF0 */
    lit_start(&l, "B release, flag 1, no rotation", 1);
    pre(&l, 1, 1, 0x20, 1);
    pre(&l, 0x74, 1, 0, 1);
    pre(&l, 0x76, 1, 3, 1);
    pre(&l, 0xC0, 4, 0x1234, 1);
    pre(&l, 0x44, 2, 0x0F00, 1);
    pre(&l, 0x46, 2, 0x2000, 1);
    pre(&l, 0x48, 2, 0x0010, 1);
    pre(&l, 0x44, 2, 0x0010, 3);
    pre(&l, 0x46, 2, 0xFFF0, 3);
    pre(&l, 0x48, 2, 0x0020, 3);
    EX_PROBE(&l, T, O, 1, 0);
    st_zero_vec(&l);
    st(&l, 0x44, 2, 0x0F10, 1);
    st(&l, 0x48, 2, 0x0030, 1);
    st(&l, 0x46, 2, 0x1DF0, 1);
    st(&l, 0x76, 1, 0, 1);
    st(&l, 0xC0, 4, 0, 1);
    l.ret = 0x4000;
    check_case(&l, 1);

    /* C: not held (+0x76 = 0): result 0, nothing stored; D: held by another id: result 0 */
    lit_start(&l, "C not held", 0);
    pre(&l, 0x76, 1, 0, 1);
    pre(&l, 0xC0, 4, 0x1234, 1);
    EX_PROBE(&l, T, O, 0, 0x8000);
    st_zero_vec(&l);
    l.ret = 0;
    check_case(&l, 1);
    lit_start(&l, "D held by another", 1);
    pre(&l, 0x76, 1, 0x80, 1);
    pre(&l, 1, 1, 0x10, 1);
    pre(&l, 0xC0, 4, 0x1235, 1);
    EX_PROBE(&l, T, O, 1, 0);
    st_zero_vec(&l);
    l.ret = 0;
    check_case(&l, 1);

    /* E: contact, the move returns 1; X axis: gap -0x40 (cur 0xFC0 - sav 0x1000), relative +0x100000: the signs differ, |gap| 0x40 < 0x100040 - 0x80000: passes; class zero and scratchpad
     * 0xF7 = +0x76 = 0: +0x188 = (0x10 + 0x78) | 0x12345600, +0x71 = 0x80 | (((0x0300 - 0x0100 + 0x10 & 0xFFF) + 0x200 >> 10 & 3) + 1) = 0x82; no hold (0xF7 is 0); the double's cur
     * goes to +0x1C and +0x24, +0x20 takes cur[1]; the second probe is 0 and +0x76 is 0: nothing released; Math_round_fixed_to_s16 recorded */
    lit_start(&l, "E contact, X axis", 0);
    l.cs.pr[0] = 1;
    l.cs.pr[1] = 0;
    l.cs.mvret = 1;
    l.cs.object_prev[0] = 0x100;
    l.cs.object_pos[0] = 0x100100;
    l.cs.object_prev[1] = 0x100;
    l.cs.object_pos[1] = 0x100;
    l.cs.object_prev[2] = 0x100;
    l.cs.object_pos[2] = 0x100;
    l.cs.cur2_w = 1;
    l.cs.cur2[0] = 0x11111111;
    l.cs.cur2[1] = 0x22222222;
    l.cs.cur2[2] = 0x33333333;
    l.cs.cur2[3] = 0x44444444;
    pre(&l, 1, 1, 0, 1);
    pre(&l, 0x74, 1, 0, 1);
    pre(&l, 0x76, 1, 0, 1);
    pre(&l, 0x1C, 4, 0xFC0, 1);
    pre(&l, 0x188, 4, 0x10, 1);
    pre(&l, 0x56, 2, 0x0300, 3);
    pre(&l, 0x56, 2, 0x0100, 1);
    pre(&l, 0x116, 2, 0x0010, 1);
    EX_PROBE(&l, T, O, 0, 0x8000);
    EX_PRE(&l, T, O);
    EX_MOVE(&l, T, O, 0, 0x8000);
    EX_PROBE(&l, T, O, 0, 0x8000);
    EX_RND(&l, T);
    st_zero_vec(&l);
    st(&l, 0xF6, 1, 0, 2);
    st(&l, 0xF7, 1, 0, 2);
    st(&l, 0x188, 4, 0x12345688, 1);
    st(&l, 0x71, 1, 0x82, 1);
    st(&l, 0x1C, 4, 0x11111111, 1);
    st(&l, 0x24, 4, 0x33333333, 1);
    st(&l, 0x20, 4, 0x22222222, 1);
    l.ret = 1;
    check_case(&l, 1);

    /* F: contact, the move returns 2; no axis passes (the gaps and the relative vector have the same sign); a hold: scratchpad 0xF6 = t[0x74] = 0 and 0xF7 = t[0x76] = 5:
     * +0x74 = 0, +0xC0 = 0x1234, +0x76 = 5; then +0x1C/+0x24 = cur[0]/cur[2]; the second probe is nonzero and +0x20 = 0x2FFFFF is inside (Contact_probe_height 0x300000 - 0x40000 .. + 0x200000)
     * with the mode byte 0: +0x20 = 0x300000, +0x76 = 1, +0xC0 = 0x1234 */
    lit_start(&l, "F contact, hold, height window", 1);
    l.cs.pr[0] = 1;
    l.cs.pr[1] = 1;
    l.cs.mvret = 2;
    l.cs.cur2_w = 1;
    l.cs.cur2[0] = 0x55;
    l.cs.cur2[1] = 0x66;
    l.cs.cur2[2] = 0x77;
    l.cs.cur2[3] = 0x88;
    l.cs.object_prev[0] = 0x100;
    l.cs.object_pos[0] = 0x1100;
    l.cs.object_prev[1] = 0x100;
    l.cs.object_pos[1] = 0x1100;
    l.cs.object_prev[2] = 0x100;
    l.cs.object_pos[2] = 0x1100;
    pre(&l, 1, 1, 0, 1);
    pre(&l, 0x74, 1, 0, 1);
    pre(&l, 0x76, 1, 5, 1);
    pre(&l, 0xC0, 4, 0x9999, 1);
    pre(&l, 0x1C, 4, 0x2000, 1);
    pre(&l, 0x20, 4, 0x2FFFFF, 1);
    pre(&l, 0x24, 4, 0x2000, 1);
    EX_PROBE(&l, T, O, 1, 0x8000);
    EX_PRE(&l, T, O);
    EX_MOVE(&l, T, O, 1, 0x8000);
    EX_PROBE(&l, T, O, 1, 0x8000);
    EX_RND(&l, T);
    st_zero_vec(&l);
    st(&l, 0xF6, 1, 0, 2);
    st(&l, 0xF7, 1, 5, 2);
    st(&l, 0x1C, 4, 0x55, 1);
    st(&l, 0x24, 4, 0x77, 1);
    st(&l, 0x20, 4, 0x300000, 1);
    st(&l, 0x76, 1, 1, 1);
    st(&l, 0xC0, 4, 0x1234, 1);
    st(&l, 0x74, 1, 0, 1);
    l.ret = 2;
    check_case(&l, 1);

    /* G: the move returns -1: result 0 with nothing written to the target (the scratchpad bytes 0xF6/0xF7 were) */
    lit_start(&l, "G negative move", 0);
    l.cs.pr[0] = 1;
    l.cs.mvret = -1;
    pre(&l, 0x74, 1, 4, 1);
    pre(&l, 0x76, 1, 6, 1);
    EX_PROBE(&l, T, O, 0, 0x8000);
    EX_PRE(&l, T, O);
    EX_MOVE(&l, T, O, 0, 0x8000);
    st_zero_vec(&l);
    st(&l, 0xF6, 1, 4, 2);
    st(&l, 0xF7, 1, 6, 2);
    l.ret = -1 & 0; /* 0 */
    l.ret = 0;
    check_case(&l, 1);

    /* H: the move returns 0 (no axis test, no hold); the second probe is 0 and +0x76 is nonzero: the saved mode byte 3 (the callee changed +0x74 to 9 after Contact_push_out's call) is restored,
     * +0x76 and +0xC0 cleared; +0x1C/+0x24 = cur[0]/cur[2] (cur unchanged by the doubles: the words 0x1000, 0x3000), +0x20 = cur[1] = 0x2000 */
    lit_start(&l, "H zero move, release", 0);
    l.cs.pr[0] = 7;
    l.cs.pr[1] = 0;
    l.cs.mvret = 0;
    l.cs.nmut = 1;
    l.cs.mut[0] = (Mut){K_MOVE, 0, 0, 0x74, 9};
    pre(&l, 1, 1, 0x40, 1);
    pre(&l, 0x74, 1, 3, 1);
    pre(&l, 0x76, 1, 2, 1);
    pre(&l, 0xC0, 4, 0xABCD, 1);
    EX_PROBE(&l, T, O, 0, 0x8000 * 0);
    EX_PRE(&l, T, O);
    EX_MOVE(&l, T, O, 0, 0);
    EX_PROBE(&l, T, O, 0, 0);
    EX_RND(&l, T);
    st_zero_vec(&l);
    st(&l, 0xF6, 1, 3, 2);
    st(&l, 0xF7, 1, 2, 2);
    st(&l, 0x1C, 4, 0x1000, 1);
    st(&l, 0x24, 4, 0x3000, 1);
    st(&l, 0x20, 4, 0x2000, 1);
    st(&l, 0x74, 1, 3, 1);
    st(&l, 0x76, 1, 0, 1);
    st(&l, 0xC0, 4, 0, 1);
    l.ret = 0;
    check_case(&l, 1);
    /* The rotation takes signed halfwords. Its result can overflow a signed sum on X and Z,
     * or underflow when the release subtracts 0x200 from Y. Only the low halfwords survive. */
    lit_start(&l, "I release at both displacement limits", 1);
    l.cs.out[0] = 0x7FFFFFFF;
    l.cs.out[1] = S32_MIN;
    l.cs.out[2] = 0x7FFFFFFF;
    pre(&l, 0x76, 1, 0x80, 1);
    pre(&l, 0xC0, 4, 0x1234, 1);
    pre(&l, 0x44, 2, 1, 1);
    pre(&l, 0x46, 2, 0xFFFF, 1);
    pre(&l, 0x48, 2, 0x8000, 1);
    pre(&l, 0x44, 2, 0x8000, 3);
    pre(&l, 0x46, 2, 0x7FFF, 3);
    pre(&l, 0x48, 2, 0xFFFF, 3);
    EX_PROBE(&l, T, O, 1, 0x8000);
    ex(&l, K_ROT, R_ROT, R_M, 0, 0, 0, 0, 2);
    l.ex[l.nex - 1].has_rot = 1;
    ex(&l, K_APPLY, R_M, R_MV, R_ZR, 0, 0, 0, 3);
    l.ex[l.nex - 1].has_mv = 1;
    l.ex[l.nex - 1].mv[0] = -32768;
    l.ex[l.nex - 1].mv[1] = 32767;
    l.ex[l.nex - 1].mv[2] = -1;
    st_zero_vec(&l);
    st(&l, 0x44, 2, 0, 1);
    st(&l, 0x48, 2, 0x7FFF, 1);
    st(&l, 0x46, 2, 0xFDFF, 1);
    st(&l, 0x76, 1, 0, 1);
    st(&l, 0xC0, 4, 0, 1);
    l.ret = 0x4000;
    check_case(&l, 1);

    /* At either signed limit the floor equals the old height but a bound wraps.
     * The signed comparisons reject the window and the pushed height wins. */
    for (i = 0; i < 2; i++) {
        lit_start(&l, i ? "J upper bound wraps" : "J lower bound wraps", 0);
        l.cs.g = i ? 0x7FFFFFFF : S32_MIN;
        l.cs.pr[0] = l.cs.pr[1] = 1;
        l.cs.mvret = 0;
        l.cs.cur2_w = 1;
        l.cs.cur2[0] = 0x11;
        l.cs.cur2[1] = 0x22;
        l.cs.cur2[2] = 0x33;
        pre(&l, 0x20, 4, (u32)l.cs.g, 1);
        EX_PROBE(&l, T, O, 0, 0x8000);
        EX_PRE(&l, T, O);
        EX_MOVE(&l, T, O, 0, 0x8000);
        EX_PROBE(&l, T, O, 0, 0x8000);
        EX_RND(&l, T);
        st_zero_vec(&l);
        st(&l, 0xF6, 1, 0, 2);
        st(&l, 0xF7, 1, 0, 2);
        st(&l, 0x1C, 4, 0x11, 1);
        st(&l, 0x24, 4, 0x33, 1);
        st(&l, 0x20, 4, 0x22, 1);
        l.ret = 0;
        check_case(&l, 1);
    }
}

/* ---- the sweep ---- */
static const u32 PLACE_T[] = {T0, 0x00100000u, 0x0010FF00u, 0x001A0000u, 0x001B0200u};
static const u32 PLACE_O[] = {O0, 0x00101000u, 0x00180000u, 0x001A1000u, 0x001A0080u, 0x001B0040u};
static const s32 AX[] = {0, 1, -1, 0x7F, -0x7F, 0x7FFFF, -0x7FFFF, 0x80000, -0x80000, 0x80001, -0x80001, 0x100000, -0x100000, 0x7FFFFFFF, S32_MIN, 0x40000000, -0x40000000};
static const u8 B1[] = {0, 0x0F, 0x10, 0x1F, 0x20, 0x80, 0xA0, 0xE0, 0xFF, 0x40, 0x01};
static const u8 BYTES[] = {0, 1, 2, 0x7F, 0x80, 0xFF, 0x55};

static s32 pick_s32(void) {
    u32 r = rng();

    return (r & 3u) == 0 ? (s32)rng() : AX[(r >> 4) % (sizeof(AX) / sizeof(AX[0]))];
}

static void sweep(u32 n) {
    u32 i, k;
    static const int KINDS[] = {K_PROBE, K_PRE, K_MOVE, K_ROT, K_APPLY, K_RND};

    for (i = 0; i < n; i++) {
        Lit l;
        Case *cs = &l.cs;
        u32 r = rng(), r2 = rng(), r3 = rng(), tt, oo;
        s32 sav[3], a[3], b[3], object_prev[3];
        int force = 0;

        memset(&l, 0, sizeof(l));
        cs->name = "sweep";
        tt = PLACE_T[r % 5u];
        oo = PLACE_O[(r >> 4) % 6u];
        if (((r >> 8) & 15u) == 0) {
            oo = tt; /* the object is the target */
        } else if (((r >> 8) & 15u) == 1) {
            oo = ((r >> 12) & 1u) ? tt + 0x2C : tt - 0x20; /* overlapping records (not over the +0x78 word: the object's vectors are stored into the record) */
        }
        cs->t = tt;
        cs->o = oo;
        cs->obj2 = (r2 & 1u) ? 0x1234u : rng();
        cs->val = rng();
        cs->arg = ((r >> 20) & 3u) != 0 ? -1 : (s32)((r >> 22) & 3u);
        cs->flag = (s32)((r >> 12) & 1u);
        cs->pr[0] = ((r >> 13) & 3u) == 0 ? 0 : ((r >> 15) & 1u) ? 1 : (s32)rng();
        cs->pr[1] = ((r >> 16) & 3u) == 0 ? 0 : ((r >> 18) & 1u) ? 1 : (s32)rng();
        {
            static const s32 MV[] = {1, 5, 0, -1, -7, 0x7FFFFFFF, S32_MIN, 2};

            cs->mvret = MV[(r >> 19) % 8u];
        }
        for (k = 0; k < 3; k++) {
            a[k] = pick_s32();
            b[k] = pick_s32();
            object_prev[k] = (s32)rng();
            sav[k] = (s32)rng();
            cs->object_prev[k] = object_prev[k];
            cs->object_pos[k] = (s32)((u32)object_prev[k] + (u32)b[k]);
        }
        cs->object_pos[3] = (s32)rng();
        cs->object_prev[3] = (s32)rng();
        cs->cur1_w = (int)((r2 >> 1) & 1u);
        cs->cur2_w = (int)((r2 >> 2) & 1u);
        for (k = 0; k < 4; k++) {
            cs->cur1[k] = (s32)rng();
            cs->cur2[k] = (s32)rng();
        }
        cs->vw = ((r3 >> 28) & 3u) == 0 ? (int)(rng() & 7u) : 0;
        for (k = 0; k < 4; k++) {
            cs->vwv[k] = pick_s32();
        }
        for (k = 0; k < 3; k++) {
            if ((((r2 >> (24 + k)) & 7u) == 0 || a[k] == S32_MIN) && a[k] != 0) {
                cs->object_pos[k] = (s32)((u32)object_prev[k] + (u32)a[k]); /* the relative vector equals the gap on this axis */
                if (a[k] == S32_MIN) {
                    force = 1; /* the one value where an equal-sign pair still passes the test: |a| overflows */
                }
            }
        }
        cs->f67_w = (int)((r2 >> 3) & 1u);
        cs->f6 = BYTES[(r2 >> 4) % 7u];
        cs->f7 = BYTES[(r2 >> 8) % 7u];
        cs->pre_w = (int)((r2 >> 11) & 1u);
        cs->pf6 = BYTES[(r2 >> 12) % 7u];
        cs->pf7 = BYTES[(r2 >> 16) % 7u];
        cs->out[0] = (s32)rng();
        cs->out[1] = (s32)rng();
        cs->out[2] = (s32)rng();
        cs->g = (s32)rng();
        /* the target's fields */
        pre(&l, 1, 1, B1[(r3 >> 0) % 11u], 1);
        pre(&l, 0x74, 1, BYTES[(r3 >> 4) % 7u], 1);
        pre(&l, 0x76, 1, BYTES[(r3 >> 7) % 7u], 1);
        pre(&l, 0xC0, 4, ((r3 >> 10) & 3u) == 0 ? rng() : ((r3 >> 12) & 1u) ? cs->obj2 : cs->obj2 + 1u, 1);
        pre(&l, 0x78, 4, ((r3 >> 13) & 1u) ? A_(VEC_OFF) : 0u, 1);
        pre(&l, VEC_OFF, 4, rng(), 0);
        pre(&l, VEC_OFF + 4, 4, rng(), 0);
        pre(&l, VEC_OFF + 8, 4, rng(), 0);
        for (k = 0; k < 3; k++) {
            pre(&l, 0x34 + 4 * k, 4, (u32)sav[k], 1);
            pre(&l, 0x1C + 4 * k, 4, (u32)sav[k] + (u32)a[k], 1);
        }
        {
            /* the height: around the window's edges, relative to Contact_probe_height */
            static const s32 H[] = {-0x40001, -0x40000, -0x3FFFF, 0, 0x1FFFFF, 0x200000, 0x200001, 1, -1, 0x7FFFFFFF, S32_MIN};

            if (((r3 >> 14) & 3u) != 0) {
                pre(&l, 0x20, 4, (u32)cs->g + (u32)H[(r3 >> 16) % 11u], 1);
            }
        }
        /* a near hit for the displacement halfwords and the angles: random bytes are already there; make some of them extreme */
        if (((r3 >> 20) & 3u) == 0) {
            pre(&l, 0x44, 2, 0x8000, 3);
            pre(&l, 0x46, 2, 0x7FFF, 3);
            pre(&l, 0x48, 2, 0xFFFF, 3);
        }
        if (((r3 >> 22) & 3u) == 0) {
            pre(&l, 0x54, 2, 0xFFFF, 3);
            pre(&l, 0x54, 2, 0x0001, 1);
            pre(&l, 0x116, 2, 0xFFFF, 1);
            pre(&l, 0x56, 2, 0x8000, 3);
        }
        /* a callee changes a byte of a record or the scratchpad after its n-th call */
        if ((r3 & 0x1000000u) != 0u) {
            static const u32 TOFF[] = {1, 0x74, 0x76, 0x1C, 0x20, 0x24, 0x44, 0xC0, 0x188, 0x56, 0x116, 0x5F};
            static const u32 OOFF[] = {0x44, 0x46, 0x56, 0x54, 0x58};
            Mut *m = &cs->mut[cs->nmut++];

            m->kind = KINDS[(r3 >> 26) % 6u];
            m->nth = (r2 >> 20) & 1u;
            m->base = (int)((r2 >> 21) % 3u);
            m->off = m->base == 0 ? TOFF[(r2 >> 23) % 12u] : m->base == 1 ? OOFF[(r2 >> 23) % 5u] : ((r2 >> 23) & 1u) ? 0xF6u : 0xF7u;
            m->val = BYTES[(r2 >> 27) % 7u];
        }
        if (force) {
            cs->pr[0] = 1;
            cs->mvret = 1;
            cs->f67_w = 1;
            cs->f7 = 0;
            cs->pre_w = 0;
            pre(&l, 1, 1, 0, 1);
        }
        l.has_exp = 0;
        check_case(&l, 1);
    }
}

void functest_Contact_test_object(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    literal_rows();
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    pd_ref_changed(); /* base_ram has new bytes: the next setup() copies all of it */
    sweep(6000);
    FT_CHECK(ft_gen_hook == NULL && ft_hook_Contact_probe_floor == NULL && ft_hook_Contact_carry_position == NULL && ft_hook_Contact_push_out == NULL &&
             ft_hook_RotMatrixYXZ == NULL && ft_hook_Math_rotate_point_about_pivot == NULL);
    printf("Contact_test_object: %d cases (%d literal rows); %d stray-byte controls; %d input-restore controls (%d rows); flawed models rejected:", ncases, nlit, ncontrols, nctl, nctl_rows);
    for (i = F_NO_3C0; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_NO_3C0; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Contact_test_object: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    pd_end();
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, keep_scr, PS1_SCRATCH_SIZE) == 0);
}
