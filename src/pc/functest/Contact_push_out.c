/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, scratchpad offsets, halfword values and expected stores derived by hand from the asm. */
/* Equivalence test of `Contact_push_out` (src/main/collide_moji_hud.c, include/actorhit.h): the push-out of the contact test Contact_test_object. The expectation comes from the
 * original asm, read instruction by instruction (Contact_push_out.s of the matching build's split); S is the scratchpad, o the object record, object_pos / cur / sav the three vectors of the caller:
 *
 *   - 0x60(sp) is the pass counter n, s6 the hit (both start 0), S+0xFF is cleared; flag 0: rot = {-lhu(o+0x54), -lhu(o+0x56), -lhu(o+0x58)} (halfwords), RotMatrix(rot, m),
 *     Math_rotate_point_about_pivot(m, sav, object_pos), Math_rotate_point_about_pivot(m, cur, object_pos);
 *   - Math_round_fixed_to_s16(object_pos, S+0xE0), Math_round_fixed_to_s16(sav, S+0xC8), Math_round_fixed_to_s16(cur, S+0xC0); the 8 bytes at S+0xC0 are kept (the start point, loc); S+0x100..0x116 (twelve halfwords) are cleared;
 *   - a pass: S+0xD0 = S+0xC0 - S+0xC8, S+0xD4 = S+0xC4 - S+0xCC, S+0xD2 = S+0xC2 - S+0xCA (16-bit); the list is the table whose address is the word at **(o+0x88): ent = **(o+0x88); an entry
 *     whose word +8 is zero ends the list (also the first); each entry (0x10 bytes: halfwords x0 x1 z0 z1, word +8 the part list, word +0xC the part count): box = {S+0xE0 + x0, S+0xE0 + x1,
 *     S+0xE4 + z0, S+0xE4 + z1}; the first part's halfword type (+4) picks the test Map_box_tests[(type & 0xF0) >> 4], called as test(box, type); a zero result sets the hit to 0 and skips the entry;
 *     else for each of the cnt parts (8 bytes: halfwords y0 y1 type param) whose halfword +6 AND (mode ^ 0x8000) AND 0x8000 is zero: box[4] = S+0xE2 + y0, box[5] = S+0xE2 + y1, hit =
 *     Map_part_collide(box, that part's type, the box test's result); a nonzero hit leaves both loops (the hit is not reset by a pass, only by a box test or a call);
 *   - with a hit: the corrections move on (S+0xC0 += 0x106, S+0xC4 += 0x10A, S+0xC2 += 0x108; 0x106.. = old 0x100.., 0x112.. = old 0x10C..; 0x100.., 0x10C.. = 0), n = n + 1, and the pass
 *     repeats when the old n was below 8, else the result is 0x80000000 (nothing else is done, flag 0's final turn included);
 *   - without: dx = loc.x - S+0xC0, dz = loc.z - S+0xC4, dy = loc.y - S+0xC2 (signed halfwords); all zero: the result is 0; else the dominant axis (|dz| < |dx|: |dy| < |dx| ? x : y; else
 *     |dy| < |dz| ? z : y; positive x 1, negative 2, z 3 / 4, y 5 / 6) and for each axis that differs cur.x = (S+0xC0 -/+ 2) << 16 (moving back towards loc), cur.z from S+0xC4, cur.y from
 *     S+0xC2, and 0x100/0x200, 0x400/0x800, 0x1000/0x2000 into the result; flag 0: the rotation halfwords are negated again, RotMatrixYXZ(rot, m), Math_rotate_point_about_pivot(m, cur, object_pos).
 *
 * Every callee is a **recording double** (wraps.h: own hooks for RotMatrix, RotMatrixYXZ, Math_rotate_point_about_pivot and Map_part_collide, the generic hook for Math_round_fixed_to_s16, the table Map_box_tests filled with
 * eight recording box tests; test doubles of pc_functest only). A double logs its arguments (a vector as a role number, the box and matrix by role, a RAM or scratchpad pointer as its
 * offset), the halfwords of the box, the matrix, the scratchpad window 0xC0..0x117 and the three vectors at entry, then applies the case's scripted effect (the halfwords Math_round_fixed_to_s16 stores,
 * the vector Math_rotate_point_about_pivot writes, the scratchpad corrections Map_part_collide stores) and returns the case's scripted value.
 *
 * Two expectations per case: `model()`, the asm in its order (the registers and labels of the listing) on the same start image, calling the same doubles, and for the literal rows the
 * expected call list, the final scratchpad and vectors as numbers worked out by hand. For every case the C and the model must give the same result, the same call log, the same
 * scratchpad, the same three vectors and the same RAM image (all 2 MiB, unchanged but for the scripted poke). Flawed models (a swapped argument, a wrong offset, a changed comparison, a
 * skipped call, ...) run on the same cases and **must each be rejected** at least once. */
#include "functest.h"
#include "wraps.h"

#include "actorhit.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "stgmove.h"
#include "stgpos.h"
#include "r4.h"
#include "psyq/libgte.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define O0 0x00150000u
#define CELL0 0x00158000u
#define ENT0 0x00160000u
#define PARTS0 0x00161000u
#define TAB 0x0008AA24u /* Map_box_tests */
#define SPW 0xC0u
#define SPN 0x58u /* the scratchpad window 0xC0..0x117 */
#define NOPOS 0xFFFFFFFFu
#define S32_MIN (-0x7FFFFFFF - 1)
#define NSCR 220
#define MAXCALL 420
#define MASK 0x1FFFFFFFu
#define NOPOKE 0xFFFFFFFFu
#define A_(off) ((u32)(PS1_KSEG0_BASE | (off)))

enum { K_ROT = 1, K_ROTY, K_APPLY, K_RND, K_BOX, K_BDC8, K_N };
enum { R_V1 = 1, R_CUR, R_SAV, R_ROT, R_M, R_BOX, R_N };

typedef s32 BoxFn(s16 *box, s32 type);

typedef struct {
    s16 y0, y1;
    u16 type, param;
} Part;
typedef struct {
    s16 x0, x1, z0, z1;
    s32 cnt, np;
    Part p[4];
} Ent;
typedef struct {
    s32 ret;
    u16 w[12]; /* the halfwords the double stores at S+0x100..0x116 ... */
    u16 mask;  /* ... those whose bit is set (the game's function stores 0x100.., 0x10C.. and sometimes clears 0x106..) */
} Bd;

typedef struct {
    const char *name;
    u32 o, cell, ent, parts;
    s32 flag;
    u32 mode;
    s32 object_pos[4], cur[4], sav[4];
    u16 h54, h56, h58;
    s16 sp30150[3][4]; /* what Math_round_fixed_to_s16 stores at S+0xC0, S+0xC8, S+0xE0 */
    s32 ap[3][3];      /* the vector Math_rotate_point_about_pivot's first, second and third call store */
    s32 nent;
    Ent e[5];
    s32 bt[NSCR];
    Bd bd[NSCR];
    u32 poke_call, poke_off, poke_val;
} Case;

typedef struct {
    int kind;
    long long v[4];
    s16 box[6];
    s16 rot[3];
    u8 m[32];
    u8 sp[SPN];
    s32 vec[12];
    s32 src[3];
    s32 dst[3];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    int kind;
    long long v[4];
    u32 nv;
    int has_box, has_rot;
    s16 box[6], rot[3];
} Ex;

typedef struct {
    u16 off, val, len; /* len 1: the byte at off */
} SpPair;
typedef struct {
    Case cs;
    int has_exp;
    s32 ret;
    s32 exp_v1[4], exp_cur[4], exp_sav[4];
    u32 nsp;
    SpPair sp[40];
    u32 nex;
    Ex ex[MAXCALL];
} Lit;

enum {
    F_NONE, F_FLAG_INV, F_ROT_NONEG, F_ROT_SWAP, F_APPLY_ONE, F_APPLY_ORDER, F_APPLY_TRANS, F_NO_30150_E0, F_30150_CSWAP, F_ORG_C8, F_NO_ZERO_10C, F_MOTION_SIGN, F_BOX_E4, F_TYPE_NIBBLE,
    F_TYPE_ARG, F_BOX_IGNORE, F_NO_RESET, F_SKIP_INV, F_SKIP_NEVER, F_BOX5_Y0, F_RES_ZERO, F_BDC8_PARAM, F_ADJ_NO_SHIFT, F_ADJ_SWAP, F_ADJ_NOADD, F_LIMIT_7, F_LIMIT_9, F_RET_NEG1, F_DX_SIGN,
    F_TIE, F_PLUS2, F_NO_SHIFT16, F_BITS_SWAP, F_ORG_UNSIGNED, F_FIN_NONEG, F_FIN_ROTMATRIX, F_FIN_ALWAYS, F_CNT_ONE, F_FIRST_ENT, F_FF_KEPT, F_E2_E0, F_MOTION_Y, F_Y_FROM_Z, F_ZERO_CUR_ONLY,
    F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "none", "flag test inverted", "rotation not negated", "rotation x/y swapped", "only the first Math_rotate_point_about_pivot", "sav and cur applied in the other order",
    "Math_rotate_point_about_pivot's translation is sav", "Math_round_fixed_to_s16(object_pos) skipped", "Math_round_fixed_to_s16 C8 / C0 swapped", "start point from S+0xC8", "S+0x10C not cleared", "motion sign reversed",
    "box x from S+0xE4", "table index from the low nibble", "box test gets the low byte of the type", "box test result ignored", "box test failure keeps the hit", "skip bit sense inverted",
    "no part is ever skipped", "box[5] from y0", "Map_part_collide gets res 0", "Map_part_collide gets the param", "S+0x10C not shifted to 0x112", "S+0x108 / 0x10A added to the other axis",
    "S+0xC0 not advanced", "pass limit 7", "pass limit 9", "limit result -1", "dx sign reversed", "tie goes to the other axis", "back-off sign reversed", "cur not shifted", "x bits swapped",
    "start point unsigned", "final rotation not negated again", "final rotation by RotMatrix", "final turn for flag 1", "one part only", "first entry only", "S+0xFF kept",
    "part heights from S+0xE0", "motion y from S+0xC4", "y word from S+0xC4", "only the first axis moves cur", "stray RAM store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 base_scr[PS1_SCRATCH_SIZE], init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], m_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static u32 keep_tab[8];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[K_N + 2];
static const void *role[R_N];
static int flaw;
static s32 va[4], ca[4], sa[4];
static s32 c_vec[12], m_vec[12];
static u32 poke_old;
static int poked;

static u32 rng_state = 0x52B04u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* RAM reads of the model: a PS1 address (KSEG0 or not) is masked; an address outside the RAM reads 0 (a flawed model can follow a garbage pointer) */
static u32 rd32(u32 a) {
    u32 v = 0;

    a &= MASK;
    if (a + 4u <= PS1_RAM_SIZE) {
        memcpy(&v, ps1ram + a, 4);
    }
    return v;
}
static void wr32(u32 off, u32 v) {
    FT_CHECK(off + 4u <= PS1_RAM_SIZE);
    memcpy(ps1ram + off, &v, 4);
}
static u32 rd16(u32 a) {
    u16 v = 0;

    a &= MASK;
    if (a + 2u <= PS1_RAM_SIZE) {
        memcpy(&v, ps1ram + a, 2);
    }
    return v;
}
static u32 sp16u(u32 off) {
    u16 v;

    memcpy(&v, g_scratch + off, 2);
    return v;
}
static s32 sp16s(u32 off) {
    s16 v;

    memcpy(&v, g_scratch + off, 2);
    return v;
}
static void sp16w(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(g_scratch + off, &h, 2);
}
static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : NOPOS;
}
static u32 soff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= g_scratch && b < g_scratch + PS1_SCRATCH_SIZE) ? (u32)(b - g_scratch) : NOPOS;
}

/* ---- the roles of the vectors and of the stack arrays ---- */
static int role_id(const void *p) {
    int r;

    if (p == va) {
        return R_V1;
    }
    if (p == ca) {
        return R_CUR;
    }
    if (p == sa) {
        return R_SAV;
    }
    for (r = R_ROT; r < R_N; r++) {
        if (role[r] == p) {
            return r;
        }
    }
    return 100;
}
static int learn(int r, const void *p) {
    FT_CHECK(hoff(p) == NOPOS && soff(p) == NOPOS);
    if (role[r] == NULL) {
        role[r] = p;
    }
    return role_id(p);
}

/* ---- the recording doubles ---- */
static Call *begin(int kind, u32 *n) {
    Call *c = NULL;

    *n = nth_of[kind]++;
    if (curlog->n < MAXCALL) {
        c = &curlog->c[curlog->n];
        memset(c, 0, sizeof(*c));
        c->kind = kind;
        memcpy(c->sp, g_scratch + SPW, SPN);
        memcpy(c->vec + 0, va, 16);
        memcpy(c->vec + 4, ca, 16);
        memcpy(c->vec + 8, sa, 16);
    }
    curlog->n++;
    return c;
}
static MATRIX *d_rot(SVECTOR *r, MATRIX *m) {
    u32 n, i, j;
    Call *c = begin(K_ROT, &n);
    int rr = learn(R_ROT, r), rm = learn(R_M, m);
    s32 sum = r->vx * 3 + r->vy * 5 + r->vz * 7;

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
            m->m[i][j] = (s16)(sum + 0x100 + (s32)(i * 16 + j));
        }
        m->t[i] = 0x10000 + (s32)i + sum;
    }
    return m;
}
static void d_roty(SVECTOR *r, MATRIX *m) {
    u32 n, i, j;
    Call *c = begin(K_ROTY, &n);
    int rr = learn(R_ROT, r), rm = learn(R_M, m);
    s32 sum = r->vx * 3 + r->vy * 5 + r->vz * 7;

    if (c) {
        c->v[0] = rr;
        c->v[1] = rm;
        c->rot[0] = r->vx;
        c->rot[1] = r->vy;
        c->rot[2] = r->vz;
    }
    memset(m, 0x5A, sizeof(*m));
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            m->m[i][j] = (s16)(sum + 0x300 + (s32)(i * 32 + j));
        }
        m->t[i] = 0x30000 + (s32)i * 3 + sum;
    }
}
static void d_apply(MATRIX *m, VECTOR *a, VECTOR *b) {
    u32 n;
    Call *c = begin(K_APPLY, &n);
    int rm = role_id(m), ra = role_id(a), rb = role_id(b);

    if (c) {
        c->v[0] = rm;
        c->v[1] = ra;
        c->v[2] = rb;
        memcpy(c->m, m, sizeof(c->m));
        memcpy(c->src, a, 12);
        memcpy(c->dst, b, 12);
    }
    if (ra >= R_V1 && ra <= R_SAV) {
        memcpy(a, cur->ap[n < 3 ? n : 2], 12);
    }
}
static long long gen(int kind, long long a, long long b, long long c) {
    u32 n, so = soff((const void *)(intptr_t)b);
    Call *rec;
    const void *pa = (const void *)(intptr_t)a;

    (void)c;
    if (kind != FTG_30150) {
        FT_CHECK(0); /* no other generic-hook callee is expected */
        return 0;
    }
    rec = begin(K_RND, &n);
    if (rec) {
        rec->v[0] = role_id(pa);
        rec->v[1] = so;
        memcpy(rec->src, pa, 12);
    }
    if (so == 0xC0u) {
        memcpy(g_scratch + so, cur->sp30150[0], 8);
    } else if (so == 0xC8u) {
        memcpy(g_scratch + so, cur->sp30150[1], 8);
    } else if (so == 0xE0u) {
        memcpy(g_scratch + so, cur->sp30150[2], 8);
    }
    return 0;
}
static s32 bt_common(int k, s16 *box, s32 type) {
    u32 n;
    Call *c = begin(K_BOX, &n);
    int rb = learn(R_BOX, box);

    if (c) {
        c->v[0] = k;
        c->v[1] = type;
        c->v[2] = rb;
        memcpy(c->box, box, 8);
    }
    return cur->bt[n < NSCR ? n : NSCR - 1];
}
#define BTF(k) static s32 bt##k(s16 *box, s32 type) { return bt_common(k, box, type); }
BTF(0) BTF(1) BTF(2) BTF(3) BTF(4) BTF(5) BTF(6) BTF(7)
static s32 d_bdc8(s16 *box, u32 type, s32 res) {
    u32 n, i;
    Call *c = begin(K_BDC8, &n);
    int rb = learn(R_BOX, box);
    const Bd *e = &cur->bd[n < NSCR ? n : NSCR - 1];

    if (c) {
        c->v[0] = type;
        c->v[1] = res;
        c->v[2] = rb;
        memcpy(c->box, box, 12);
    }
    for (i = 0; i < 12; i++) {
        if ((e->mask >> i) & 1u) {
            sp16w(0x100u + 2u * i, e->w[i]);
        }
    }
    if (cur->poke_call == n) {
        poke_old = rd32(cur->poke_off);
        poked = 1;
        wr32(cur->poke_off, cur->poke_val);
    }
    return e->ret;
}

static const Ps1FnEntry r4_e[] = { /* sorted by address */
    {PS1_KSEG0_BASE + 0x4E000u, (void (*)(void))bt0}, {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))bt1}, {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))bt2},
    {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))bt3}, {PS1_KSEG0_BASE + 0x4EA10u, (void (*)(void))bt4}, {PS1_KSEG0_BASE + 0x4ECD0u, (void (*)(void))bt5},
    {PS1_KSEG0_BASE + 0x4EF90u, (void (*)(void))bt6}, {PS1_KSEG0_BASE + 0x4F150u, (void (*)(void))bt7},
};
static const char *const r4_n[] = {"bt0", "bt1", "bt2", "bt3", "bt4", "bt5", "bt6", "bt7"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 8, NULL, 0};
static BoxFn *const btf[8] = {bt0, bt1, bt2, bt3, bt4, bt5, bt6, bt7};

static void install(void) {
    ft_hook_RotMatrix = d_rot;
    ft_hook_RotMatrixYXZ = d_roty;
    ft_hook_Math_rotate_point_about_pivot = d_apply;
    ft_hook_Map_part_collide = d_bdc8;
    ft_gen_hook = gen;
}
static void uninstall(void) {
    ft_hook_RotMatrix = NULL;
    ft_hook_RotMatrixYXZ = NULL;
    ft_hook_Math_rotate_point_about_pivot = NULL;
    ft_hook_Map_part_collide = NULL;
    ft_gen_hook = NULL;
}

/* ---- the model: the asm in its order (registers and labels of the listing) ---- */
#define LIMIT 4000
static s32 model(const Case *cs) {
    u32 o = cs->o, s5, s1, s3, s0u, s7, a1u;
    s32 *a1save = va, *fp = ca, *s0v = sa;
    s32 v0, object_pos, a0, a1, a2, s0r = 0, s2, s4, s6 = 0, n = 0, steps = 0;
    u32 t1, t3, t4, t5, t6, t7, s0h;
    SVECTOR rot;
    MATRIX mm;
    s16 box[6], loc[4];

    memset(&rot, 0, sizeof(rot));
    memset(&mm, 0, sizeof(mm));
    memset(box, 0, sizeof(box));
    if (flaw != F_FF_KEPT) {
        g_scratch[0xFF] = 0;
    }
    if (flaw == F_FLAG_INV ? cs->flag != 0 : cs->flag == 0) {
        if (flaw == F_ROT_NONEG) {
            rot.vx = (s16)rd16(o + 0x54);
            rot.vy = (s16)rd16(o + 0x56);
            rot.vz = (s16)rd16(o + 0x58);
        } else if (flaw == F_ROT_SWAP) {
            rot.vx = (s16)(0u - rd16(o + 0x56));
            rot.vy = (s16)(0u - rd16(o + 0x54));
            rot.vz = (s16)(0u - rd16(o + 0x58));
        } else {
            rot.vx = (s16)(0u - rd16(o + 0x54));
            rot.vy = (s16)(0u - rd16(o + 0x56));
            rot.vz = (s16)(0u - rd16(o + 0x58));
        }
        RotMatrix(&rot, &mm);
        if (flaw == F_APPLY_ORDER) {
            Math_rotate_point_about_pivot(&mm, (VECTOR *)fp, (VECTOR *)a1save);
            Math_rotate_point_about_pivot(&mm, (VECTOR *)s0v, (VECTOR *)a1save);
        } else {
            Math_rotate_point_about_pivot(&mm, (VECTOR *)s0v, flaw == F_APPLY_TRANS ? (VECTOR *)s0v : (VECTOR *)a1save);
            if (flaw != F_APPLY_ONE) {
                Math_rotate_point_about_pivot(&mm, (VECTOR *)fp, (VECTOR *)a1save);
            }
        }
    }
    if (flaw != F_NO_30150_E0) {
        Math_round_fixed_to_s16(a1save, ((StgPosArr *)(g_scratch + 0xE0))->values);
    }
    Math_round_fixed_to_s16(s0v, ((StgPosArr *)(g_scratch + (flaw == F_30150_CSWAP ? 0xC0 : 0xC8)))->values);
    Math_round_fixed_to_s16(fp, ((StgPosArr *)(g_scratch + (flaw == F_30150_CSWAP ? 0xC8 : 0xC0)))->values);
    memcpy(loc, g_scratch + (flaw == F_ORG_C8 ? 0xC8 : 0xC0), 8);
    sp16w(0x100, 0);
    sp16w(0x102, 0);
    sp16w(0x104, 0);
    sp16w(0x106, 0);
    sp16w(0x108, 0);
    sp16w(0x10A, 0);
    if (flaw != F_NO_ZERO_10C) {
        sp16w(0x10C, 0);
    }
    sp16w(0x10E, 0);
    sp16w(0x110, 0);
    sp16w(0x112, 0);
    sp16w(0x114, 0);
    sp16w(0x116, 0);
L80052C6C:
    if (++steps > LIMIT) {
        FT_CHECK(0);
        return 0;
    }
    v0 = (s32)sp16u(0xC0);
    object_pos = (s32)sp16u(flaw == F_MOTION_SIGN ? 0xC0 : 0xC8);
    a1 = (s32)sp16u(0xCC);
    v0 = flaw == F_MOTION_SIGN ? (s32)(sp16u(0xC8) - sp16u(0xC0)) : (s32)((u32)v0 - (u32)object_pos);
    a0 = (s32)rd32(o + 0x88);
    object_pos = (s32)sp16u(0xC4);
    s5 = rd32((u32)a0);
    sp16w(0xD0, (u32)v0);
    v0 = (s32)sp16u(0xC2);
    a0 = (s32)sp16u(0xCA);
    object_pos = (s32)((u32)object_pos - (u32)a1);
    sp16w(0xD4, (u32)object_pos);
    v0 = (s32)((u32)v0 - (u32)(flaw == F_MOTION_Y ? sp16u(0xCC) : (u32)a0));
    sp16w(0xD2, (u32)v0);
    if (rd32(s5 + 8) == 0) {
        goto L80052E00;
    }
    s7 = flaw == F_SKIP_INV ? cs->mode : cs->mode ^ 0x8000u;
    s1 = s5 + 8;
L80052CEC : {
    u32 vv1 = sp16u(flaw == F_BOX_E4 ? 0xE4u : 0xE0u);
    u32 vv0 = rd16(s5 + 0);

    box[0] = (s16)(vv1 + vv0);
    vv0 = rd16(s1 - 6);
    box[1] = (s16)(vv1 + vv0);
    vv1 = sp16u(0xE4);
    vv0 = rd16(s1 - 4);
    box[2] = (s16)(vv1 + vv0);
    vv0 = rd16(s1 - 2);
    box[3] = (s16)(vv1 + vv0);
}
    s3 = rd32(s1);
    a1u = rd16(s3 + 4);
    {
        u32 k = flaw == F_TYPE_NIBBLE ? (a1u & 0x0F) : ((a1u & 0xF0) >> 4);

        s4 = k < 8 ? PS1_FN(BoxFn, rd32(TAB + 4 * k))(box, flaw == F_TYPE_ARG ? (s32)(a1u & 0xFF) : (s32)a1u) : 0; /* only the flawed index can leave the table */
        if (flaw == F_BOX_IGNORE) {
            s4 = 1;
        }
    }
    s0u = s3 + 4;
    if (s4 != 0) {
        goto L80052D80;
    }
    if (flaw != F_NO_RESET) {
        s6 = 0;
    }
    goto L80052DEC;
L80052D80:
    s2 = flaw == F_CNT_ONE ? 1 : (s32)rd32(s1 + 4);
L80052D84 : {
    u32 vv0 = rd16(s0u + 2);

    vv0 = vv0 & (flaw == F_SKIP_NEVER ? 0u : s7);
    vv0 = vv0 & 0x8000u;
    if (vv0 != 0) {
        goto L80052DDC;
    }
    vv0 = sp16u(flaw == F_E2_E0 ? 0xE0u : 0xE2u);
    box[4] = (s16)(vv0 + rd16(s3 + 0));
    box[5] = flaw == F_BOX5_Y0 ? (s16)(vv0 + rd16(s3 + 0)) : (s16)(vv0 + rd16(s0u - 2));
    a1u = flaw == F_BDC8_PARAM ? rd16(s0u + 2) : rd16(s0u);
    s6 = Map_part_collide(box, a1u, flaw == F_RES_ZERO ? 0 : s4);
    if (s6 != 0) {
        goto L80052E08;
    }
}
L80052DDC:
    s0u += 8;
    s2 -= 1;
    s3 += 8;
    if (++steps > LIMIT) {
        FT_CHECK(0);
        return 0;
    }
    if (s2 != 0) {
        goto L80052D84;
    }
L80052DEC:
    s1 += 0x10;
    v0 = (s32)rd32(s1);
    s5 += 0x10;
    if (flaw == F_FIRST_ENT) {
        goto L80052E00;
    }
    if (v0 != 0) {
        goto L80052CEC;
    }
L80052E00:
    if (s6 == 0) {
        goto L80052F10;
    }
L80052E08:
    a2 = n;
    v0 = (s32)sp16u(0xC0);
    t1 = sp16u(0x106);
    t3 = sp16u(0x100);
    t4 = sp16u(0x102);
    t5 = sp16u(0x104);
    t6 = sp16u(0x10C);
    t7 = sp16u(0x10E);
    s0h = sp16u(0x110);
    n = a2 + 1;
    if (flaw != F_ADJ_NOADD) {
        v0 = (s32)((u32)v0 + t1);
    }
    a2 = a2 < (flaw == F_LIMIT_7 ? 7 : flaw == F_LIMIT_9 ? 9 : 8);
    sp16w(0x100, 0);
    sp16w(0x102, 0);
    sp16w(0x104, 0);
    sp16w(0x10C, 0);
    sp16w(0x10E, 0);
    sp16w(0x110, 0);
    sp16w(0xC0, (u32)v0);
    v0 = (s32)sp16u(0xC4);
    a0 = (s32)sp16u(flaw == F_ADJ_SWAP ? 0x108u : 0x10Au);
    object_pos = (s32)sp16u(0xC2);
    a1 = (s32)sp16u(flaw == F_ADJ_SWAP ? 0x10Au : 0x108u);
    v0 = (s32)((u32)v0 + (u32)a0);
    object_pos = (s32)((u32)object_pos + (u32)a1);
    sp16w(0xC4, (u32)v0);
    sp16w(0xC2, (u32)object_pos);
    sp16w(0x106, t3);
    sp16w(0x108, t4);
    sp16w(0x10A, t5);
    if (flaw != F_ADJ_NO_SHIFT) {
        sp16w(0x112, t6);
    }
    sp16w(0x114, t7);
    sp16w(0x116, s0h);
    if (a2 != 0) {
        goto L80052C6C;
    }
    return flaw == F_RET_NEG1 ? -1 : S32_MIN;
L80052F10:
    object_pos = flaw == F_ORG_UNSIGNED ? (s32)(u16)loc[0] : (s32)loc[0];
    v0 = sp16s(0xC0);
    a1 = (s32)loc[2];
    a0 = (s32)loc[1];
    a2 = object_pos - v0;
    object_pos = sp16s(0xC4);
    v0 = sp16s(0xC2);
    a1 = a1 - object_pos;
    a0 = a0 - v0;
    if (flaw == F_DX_SIGN) {
        a2 = -a2;
    }
    if (a2 != 0) {
        goto L80052F54;
    }
    if (a1 != 0) {
        goto L80052F54;
    }
    s0r = 0;
    if (a0 == 0) {
        goto L800530D0;
    }
L80052F54:
    object_pos = a2 < 0 ? -a2 : a2;
    if (a1 < 0) {
        goto L80052F78;
    }
    v0 = flaw == F_TIE ? a1 <= object_pos : a1 < object_pos;
    if (v0 == 0) {
        goto L80052FCC;
    }
    goto L80052F94;
L80052F78:
    v0 = -a1;
    v0 = v0 < object_pos;
    if (v0 == 0) {
        goto L80052FCC;
    }
    object_pos = a2 < 0 ? -a2 : a2;
L80052F94:
    if (a0 < 0) {
        goto L80052FAC;
    }
    v0 = a0 < object_pos;
    if (v0 == 0) {
        goto L80053010;
    }
    goto L80052FBC;
L80052FAC:
    v0 = -a0;
    v0 = v0 < object_pos;
    if (v0 == 0) {
        goto L80053010;
    }
L80052FBC:
    s0r = 2;
    if (a2 <= 0) {
        goto L8005301C;
    }
    s0r = 1;
    goto L8005301C;
L80052FCC:
    object_pos = a1 < 0 ? -a1 : a1;
    if (a0 < 0) {
        goto L80052FF0;
    }
    v0 = a0 < object_pos;
    if (v0 == 0) {
        goto L80053010;
    }
    goto L80053000;
L80052FF0:
    v0 = -a0;
    v0 = v0 < object_pos;
    if (v0 == 0) {
        goto L80053010;
    }
L80053000:
    s0r = 4;
    if (a1 <= 0) {
        goto L8005301C;
    }
    s0r = 3;
    goto L8005301C;
L80053010:
    s0r = 6;
    if (a0 <= 0) {
        goto L8005301C;
    }
    s0r = 5;
L8005301C:
    if (a2 == 0) {
        goto L80053058;
    }
    v0 = sp16s(0xC0);
    if (a2 <= 0) {
        v0 = v0 + (flaw == F_PLUS2 ? -2 : 2);
    } else {
        v0 = v0 + (flaw == F_PLUS2 ? 2 : -2);
    }
    v0 = (s32)((u32)v0 << (flaw == F_NO_SHIFT16 ? 0 : 16));
    fp[0] = v0;
    if (flaw == F_ZERO_CUR_ONLY) {
        goto L800530D0;
    }
    if (a2 <= 0) {
        s0r |= flaw == F_BITS_SWAP ? 0x100 : 0x200;
    } else {
        s0r |= flaw == F_BITS_SWAP ? 0x200 : 0x100;
    }
L80053058:
    if (a1 == 0) {
        goto L80053094;
    }
    v0 = sp16s(flaw == F_Y_FROM_Z ? 0xC2 : 0xC4);
    if (a1 <= 0) {
        v0 = v0 + 2;
    } else {
        v0 = v0 - 2;
    }
    v0 = (s32)((u32)v0 << 16);
    fp[2] = v0;
    if (a1 <= 0) {
        s0r |= 0x800;
    } else {
        s0r |= 0x400;
    }
L80053094:
    if (a0 == 0) {
        goto L800530D0;
    }
    v0 = sp16s(0xC2);
    if (a0 <= 0) {
        v0 = v0 + 2;
    } else {
        v0 = v0 - 2;
    }
    v0 = (s32)((u32)v0 << 16);
    fp[1] = v0;
    if (a0 <= 0) {
        s0r |= 0x2000;
    } else {
        s0r |= 0x1000;
    }
L800530D0:
    if (flaw == F_FIN_ALWAYS ? 0 : cs->flag != 0) {
        return s0r;
    }
    if (flaw != F_FIN_NONEG) {
        rot.vx = (s16)(0u - (u16)rot.vx);
        rot.vz = (s16)(0u - (u16)rot.vz);
        rot.vy = (s16)(0u - (u16)rot.vy);
    }
    if (flaw == F_FIN_ROTMATRIX) {
        RotMatrix(&rot, &mm);
    } else {
        RotMatrixYXZ(&rot, &mm);
    }
    Math_rotate_point_about_pivot(&mm, (VECTOR *)fp, (VECTOR *)a1save);
    return s0r;
}

/* ---- the harness ---- */
static void setup(const Case *cs) {
    u32 i, k;

    memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
    for (i = 0; i < 8; i++) {
        wr32(TAB + 4 * i, PS1_FN_ADDR(btf[i]));
    }
    memcpy(ps1ram + cs->o + 0x54, &cs->h54, 2);
    memcpy(ps1ram + cs->o + 0x56, &cs->h56, 2);
    memcpy(ps1ram + cs->o + 0x58, &cs->h58, 2);
    wr32(cs->o + 0x88, A_(cs->cell));
    wr32(cs->cell, A_(cs->ent));
    for (i = 0; i < (u32)cs->nent; i++) {
        const Ent *e = &cs->e[i];
        u32 b = cs->ent + 0x10 * i, pb = cs->parts + 0x40 * i;

        memcpy(ps1ram + b + 0, &e->x0, 2);
        memcpy(ps1ram + b + 2, &e->x1, 2);
        memcpy(ps1ram + b + 4, &e->z0, 2);
        memcpy(ps1ram + b + 6, &e->z1, 2);
        wr32(b + 8, A_(pb));
        wr32(b + 0xC, (u32)e->cnt);
        for (k = 0; k < (u32)e->np; k++) {
            memcpy(ps1ram + pb + 8 * k + 0, &e->p[k].y0, 2);
            memcpy(ps1ram + pb + 8 * k + 2, &e->p[k].y1, 2);
            memcpy(ps1ram + pb + 8 * k + 4, &e->p[k].type, 2);
            memcpy(ps1ram + pb + 8 * k + 6, &e->p[k].param, 2);
        }
    }
    wr32(cs->ent + 0x10 * (u32)cs->nent + 8, 0); /* the terminator */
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
    for (i = 0; i < l->n && i < 60; i++) {
        fprintf(stderr, " %d(", l->c[i].kind);
        for (j = 0; j < 3; j++) {
            fprintf(stderr, "%lld%s", l->c[i].v[j], j < 2 ? "," : "");
        }
        fprintf(stderr, ")");
    }
    fprintf(stderr, "\n");
}
static void report_ram(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "Contact_push_out: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}
static void report_scr(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "Contact_push_out: %s: %s: scratchpad differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

static int ncases, nlit, ncontrols;
static int rejected[F_NFLAW];
static int stray_pos;
static s32 c_ret, m_ret;
static int n_f0, n_f1, n_empty, n_lim, n_ret0, n_dir, n_multi, n_ent3, n_hit, n_poke;

/* one stray byte in the RAM image must be noticed by the comparison (a collateral store the C or the model could make) */
static void stray_controls(const Case *cs, int all) {
    u32 pos[6], k, lo, hi;

    pos[0] = 0x1F0010u;
    pos[1] = cs->o + 0x53u;
    pos[2] = cs->o + 0x5Au;
    pos[3] = cs->ent + 0x10u * (u32)cs->nent + 9u;
    pos[4] = 0;
    pos[5] = PS1_RAM_SIZE - 1u;
    lo = all ? 0u : (u32)(stray_pos++ % 6);
    hi = all ? 6u : lo + 1u;
    for (k = lo; k < hi; k++) {
        ps1ram[pos[k]] ^= 1;
        ncontrols++;
        FT_CHECK(memcmp(ps1ram, init_ram, PS1_RAM_SIZE) != 0);
        ps1ram[pos[k]] ^= 1;
    }
}

static void reset_run(const Case *cs, Log *lg) {
    cur = cs;
    curlog = lg;
    memset(lg, 0, sizeof(*lg));
    memset(nth_of, 0, sizeof(nth_of));
    memset(role, 0, sizeof(role));
    memcpy(va, cs->object_pos, 16);
    memcpy(ca, cs->cur, 16);
    memcpy(sa, cs->sav, 16);
    poked = 0;
}
static void unpoke(const Case *cs) {
    if (poked) {
        wr32(cs->poke_off, poke_old);
        poked = 0;
        n_poke++;
    }
}
static void run_c(const Case *cs) {
    reset_run(cs, &c_log);
    install();
    c_ret = Contact_push_out(A_(cs->o), va, ca, sa, cs->flag, cs->mode);
    uninstall();
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(c_vec + 0, va, 16);
    memcpy(c_vec + 4, ca, 16);
    memcpy(c_vec + 8, sa, 16);
    unpoke(cs);
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
}
static void run_model(const Case *cs, int f) {
    reset_run(cs, &m_log);
    flaw = f;
    install();
    m_ret = model(cs);
    uninstall();
    flaw = 0;
    if (f == F_STRAY) {
        ps1ram[0x1F0010u] ^= 1;
    }
    memcpy(m_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(m_vec + 0, va, 16);
    memcpy(m_vec + 4, ca, 16);
    memcpy(m_vec + 8, sa, 16);
    unpoke(cs);
    if (memcmp(ps1ram, init_ram, PS1_RAM_SIZE) != 0) { /* a stray store of the flawed model */
        memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
        m_ret ^= 0x40000000; /* never equal to the C's result */
    }
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
}

static void count_case(const Case *cs) {
    u32 i;
    int calls_bdc8 = 0;

    if (cs->flag == 0) {
        n_f0++;
    } else {
        n_f1++;
    }
    if (cs->nent == 0) {
        n_empty++;
    }
    if (cs->nent >= 3) {
        n_ent3++;
    }
    for (i = 0; i < (u32)cs->nent; i++) {
        if (cs->e[i].np > 1) {
            n_multi++;
        }
    }
    if (c_ret == S32_MIN) {
        n_lim++;
    } else if (c_ret == 0) {
        n_ret0++;
    } else {
        n_dir++;
    }
    for (i = 0; i < c_log.n && i < MAXCALL; i++) {
        if (c_log.c[i].kind == K_BDC8) {
            calls_bdc8++;
        }
    }
    if (calls_bdc8 > 0) {
        n_hit++;
    }
}

static void check_case(const Lit *lit, int with_flaws) {
    const Case *cs = &lit->cs;
    int f;

    setup(cs);
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    run_c(cs);
    ncases++;
    FT_CHECK(c_log.n <= MAXCALL);
    if (memcmp(ps1ram, init_ram, PS1_RAM_SIZE) != 0) {
        report_ram(cs->name, "C vs the start image", ps1ram, init_ram);
    }
    FT_CHECK(memcmp(ps1ram, init_ram, PS1_RAM_SIZE) == 0); /* nothing in RAM is written by the C (after the poke is undone) */
    count_case(cs);

    if (lit->has_exp) {
        u32 i, j;
        int ok = c_log.n == lit->nex && c_ret == lit->ret;

        for (i = 0; ok && i < lit->nex; i++) {
            const Ex *x = &lit->ex[i];
            const Call *c = &c_log.c[i];

            ok = c->kind == x->kind;
            for (j = 0; ok && j < x->nv; j++) {
                ok = c->v[j] == x->v[j];
            }
            if (ok && x->has_box) {
                ok = memcmp(c->box, x->box, 12) == 0;
            }
            if (ok && x->has_rot) {
                ok = memcmp(c->rot, x->rot, 6) == 0;
            }
        }
        if (!ok) {
            fprintf(stderr, "Contact_push_out: literal row \"%s\": the call list or the result (%d, want %d; %u calls, want %u) differs\n", cs->name, (int)c_ret, (int)lit->ret, c_log.n,
                    lit->nex);
            dump_log("C", &c_log);
        }
        FT_CHECK(ok);
        memcpy(exp_scr, init_scr, PS1_SCRATCH_SIZE);
        for (i = 0; i < lit->nsp; i++) {
            memcpy(exp_scr + lit->sp[i].off, &lit->sp[i].val, lit->sp[i].len);
        }
        if (memcmp(c_scr, exp_scr, PS1_SCRATCH_SIZE) != 0) {
            fprintf(stderr, "Contact_push_out: literal row \"%s\": the scratchpad differs\n", cs->name);
            report_scr(cs->name, "C vs the literal image", c_scr, exp_scr);
        }
        FT_CHECK(memcmp(c_scr, exp_scr, PS1_SCRATCH_SIZE) == 0);
        FT_CHECK(memcmp(c_vec + 0, lit->exp_v1, 12) == 0 && memcmp(c_vec + 4, lit->exp_cur, 12) == 0 && memcmp(c_vec + 8, lit->exp_sav, 12) == 0);
        /* the fourth words of the vectors are never touched */
        FT_CHECK(c_vec[3] == cs->object_pos[3] && c_vec[7] == cs->cur[3] && c_vec[11] == cs->sav[3]);
        stray_controls(cs, 1);
        nlit++;
    }

    for (f = 0; f < F_NFLAW; f++) {
        if (f != F_NONE && (!with_flaws || rejected[f] > 40)) {
            continue;
        }
        run_model(cs, f);
        if (f == F_NONE) {
            int eq = logs_equal(&c_log, &m_log) && c_ret == m_ret && memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) == 0 && memcmp(c_vec, m_vec, sizeof(c_vec)) == 0;

            if (!eq) {
                fprintf(stderr, "Contact_push_out: %s (o 0x%X, flag %d, mode 0x%X): the C and the asm model differ (result %d vs %d)\n", cs->name, cs->o, cs->flag, cs->mode, (int)c_ret,
                        (int)m_ret);
                dump_log("C", &c_log);
                dump_log("model", &m_log);
                report_scr(cs->name, "model vs C", m_scr, c_scr);
            }
            FT_CHECK(eq);
            if (lit->has_exp) {
                FT_CHECK(m_ret == lit->ret);
                FT_CHECK(memcmp(m_scr, exp_scr, PS1_SCRATCH_SIZE) == 0);
            }
            stray_controls(cs, 0);
        } else if (!logs_equal(&c_log, &m_log) || c_ret != m_ret || memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) != 0 || memcmp(c_vec, m_vec, sizeof(c_vec)) != 0) {
            rejected[f]++;
        }
    }
}


/* ---- the literal rows ---- */
static void sp_set(Lit *l, u32 off, int val, u16 len) {
    FT_CHECK(l->nsp < 40);
    l->sp[l->nsp].off = (u16)off;
    l->sp[l->nsp].val = (u16)val;
    l->sp[l->nsp].len = len;
    l->nsp++;
}
static void sp_h(Lit *l, u32 off, int val) { /* a halfword; a later pair for the same place overrides an earlier one */
    sp_set(l, off, val, 2);
}
static void lit_start(Lit *l, const char *name, s32 flag) {
    u32 k;

    memset(l, 0, sizeof(*l));
    l->has_exp = 1;
    l->cs.name = name;
    l->cs.o = O0;
    l->cs.cell = CELL0;
    l->cs.ent = ENT0;
    l->cs.parts = PARTS0;
    l->cs.flag = flag;
    l->cs.mode = 0x77;
    for (k = 0; k < 4; k++) {
        l->cs.object_pos[k] = (s32)(0x11 * (k + 1));
        l->cs.cur[k] = (s32)(0xAAAA0001u + k);
        l->cs.sav[k] = (s32)(0xBBBB0001u + k);
    }
    l->cs.h54 = 0x0100;
    l->cs.h56 = 0x0200;
    l->cs.h58 = 0x0300;
    l->cs.sp30150[0][0] = 100; /* the start point and working position S+0xC0.. */
    l->cs.sp30150[0][1] = 200;
    l->cs.sp30150[0][2] = 300;
    l->cs.sp30150[1][0] = 90; /* the previous position S+0xC8.. */
    l->cs.sp30150[1][1] = 190;
    l->cs.sp30150[1][2] = 290;
    l->cs.sp30150[2][0] = 0x10; /* S+0xE0.. */
    l->cs.sp30150[2][1] = 0x20;
    l->cs.sp30150[2][2] = 0x30;
    l->cs.sp30150[2][3] = 0x40;
    for (k = 0; k < 3; k++) {
        l->cs.ap[0][k] = (s32)(0xA1 + k);
        l->cs.ap[1][k] = (s32)(0xB1 + k);
        l->cs.ap[2][k] = (s32)(0xC1 + k);
    }
    for (k = 0; k < NSCR; k++) {
        l->cs.bt[k] = 1;
        l->cs.bd[k].mask = 0x1C7; /* S+0x100..0x104 and S+0x10C..0x110 */
    }
    l->cs.poke_call = NOPOKE;
    /* defaults of the expectation: the doubles' stores, the first pass's motion (100 - 90 = 10 on every axis), S+0xFF and S+0x100..0x116 cleared, the vectors unchanged */
    for (k = 0; k < 4; k++) {
        sp_h(l, 0xC0 + 2 * k, l->cs.sp30150[0][k]);
        sp_h(l, 0xC8 + 2 * k, l->cs.sp30150[1][k]);
        sp_h(l, 0xE0 + 2 * k, l->cs.sp30150[2][k]);
    }
    sp_h(l, 0xD0, 10);
    sp_h(l, 0xD2, 10);
    sp_h(l, 0xD4, 10);
    for (k = 0; k < 12; k++) {
        sp_h(l, 0x100 + 2 * k, 0);
    }
    sp_set(l, 0xFF, 0, 1);
    memcpy(l->exp_v1, l->cs.object_pos, 16);
    memcpy(l->exp_cur, l->cs.cur, 16);
    memcpy(l->exp_sav, l->cs.sav, 16);
}
static Ent *add_ent(Lit *l, int x0, int x1, int z0, int z1) {
    Ent *e = &l->cs.e[l->cs.nent++];

    e->x0 = (s16)x0;
    e->x1 = (s16)x1;
    e->z0 = (s16)z0;
    e->z1 = (s16)z1;
    return e;
}
static void add_part(Ent *e, int y0, int y1, int type, int param) {
    e->p[e->np].y0 = (s16)y0;
    e->p[e->np].y1 = (s16)y1;
    e->p[e->np].type = (u16)type;
    e->p[e->np].param = (u16)param;
    e->np++;
    e->cnt = e->np;
}
static Ex *exk(Lit *l, int kind, long long a, long long b, long long c, u32 nv) {
    Ex *x = &l->ex[l->nex++];

    memset(x, 0, sizeof(*x));
    x->kind = kind;
    x->nv = nv;
    x->v[0] = a;
    x->v[1] = b;
    x->v[2] = c;
    return x;
}
static void ex_box(Ex *x, int a, int b, int c, int d, int e, int f) {
    x->has_box = 1;
    x->box[0] = (s16)a;
    x->box[1] = (s16)b;
    x->box[2] = (s16)c;
    x->box[3] = (s16)d;
    x->box[4] = (s16)e;
    x->box[5] = (s16)f;
}
/* the calls before the first pass: flag 0's rotation and two turns, then the three roundings */
static void ex_prologue(Lit *l) {
    Ex *x;

    if (l->cs.flag == 0) {
        x = exk(l, K_ROT, R_ROT, R_M, 0, 2);
        x->has_rot = 1;
        x->rot[0] = (s16)-0x100;
        x->rot[1] = (s16)-0x200;
        x->rot[2] = (s16)-0x300;
        exk(l, K_APPLY, R_M, R_SAV, R_V1, 3);
        exk(l, K_APPLY, R_M, R_CUR, R_V1, 3);
        l->exp_sav[0] = 0xA1;
        l->exp_sav[1] = 0xA2;
        l->exp_sav[2] = 0xA3;
        l->exp_cur[0] = 0xB1;
        l->exp_cur[1] = 0xB2;
        l->exp_cur[2] = 0xB3;
    }
    exk(l, K_RND, R_V1, 0xE0, 0, 2);
    exk(l, K_RND, R_SAV, 0xC8, 0, 2);
    exk(l, K_RND, R_CUR, 0xC0, 0, 2);
}
/* flag 0's last step: the rotation turned back and the applied vector (not after the pass limit) */
static void ex_epilogue(Lit *l) {
    Ex *x;

    if (l->cs.flag == 0) {
        x = exk(l, K_ROTY, R_ROT, R_M, 0, 2);
        x->has_rot = 1;
        x->rot[0] = 0x100;
        x->rot[1] = 0x200;
        x->rot[2] = 0x300;
        exk(l, K_APPLY, R_M, R_CUR, R_V1, 3);
        l->exp_cur[0] = 0xC1;
        l->exp_cur[1] = 0xC2;
        l->exp_cur[2] = 0xC3;
    }
}
/* one pass over the one-part entry of add_one_ent: the box test (table index 1, box {8, 0x18, 0x28, 0x38}) and the call of Map_part_collide (box heights -0x20, 0x30, the part's type 0x12, res 1) */
static void ex_pass(Lit *l, int with_bdc8) {
    Ex *x = exk(l, K_BOX, 1, 0x12, R_BOX, 3);

    ex_box(x, 8, 0x18, 0x28, 0x38, 0, 0);
    if (with_bdc8) {
        x = exk(l, K_BDC8, 0x12, 1, R_BOX, 3);
        ex_box(x, 8, 0x18, 0x28, 0x38, -0x20, 0x30);
    }
}
static void add_one_ent(Lit *l) {
    Ent *e = add_ent(l, -8, 8, -8, 8);

    add_part(e, -0x40, 0x10, 0x12, 0x1999);
}
/* the working position after the corrections (a, b, c) were added once: S+0xC0 = 100 + a, S+0xC2 = 200 + b, S+0xC4 = 300 + c, the motion 10 + each */
static void moved_to(Lit *l, int a, int b, int c) {
    sp_h(l, 0xC0, 100 + a);
    sp_h(l, 0xC2, 200 + b);
    sp_h(l, 0xC4, 300 + c);
    sp_h(l, 0xD0, 10 + a);
    sp_h(l, 0xD2, 10 + b);
    sp_h(l, 0xD4, 10 + c);
}
/* hit scripts: call 0 returns 1 and stores the corrections (a, b, c) at S+0x100.. and (8, 9, 10) at S+0x10C.. ; the following hits store zeros */
static void script_move(Lit *l, int a, int b, int c, int nhit) {
    int k;

    l->cs.bd[0].w[0] = (u16)a;
    l->cs.bd[0].w[1] = (u16)b;
    l->cs.bd[0].w[2] = (u16)c;
    l->cs.bd[0].w[6] = 8;
    l->cs.bd[0].w[7] = 9;
    l->cs.bd[0].w[8] = 10;
    for (k = 0; k < nhit; k++) {
        l->cs.bd[k].ret = 1;
    }
}
static void run_lit(Lit *l) {
    check_case(l, 1);
}
/* the direction rows: flag 1, the motion (a, b, c) (x, y, z) reached by two hits and a third call that returns 0; ret and the three words of cur by hand */
static void dir_row(const char *name, int a, int b, int c, s32 ret, u32 cx, u32 cy, u32 cz) {
    Lit l;
    int k;

    lit_start(&l, name, 1);
    add_one_ent(&l);
    script_move(&l, a, b, c, 2);
    ex_prologue(&l);
    for (k = 0; k < 3; k++) {
        ex_pass(&l, 1);
    }
    moved_to(&l, a, b, c);
    l.ret = ret;
    if (cx != 0) {
        l.exp_cur[0] = (s32)cx;
    }
    if (cy != 0) {
        l.exp_cur[1] = (s32)cy;
    }
    if (cz != 0) {
        l.exp_cur[2] = (s32)cz;
    }
    run_lit(&l);
}

static void literal_rows(void) {
    Lit l;
    Ex *x;
    int k;

    /* A: flag 1, empty list: three roundings, nothing else, result 0 */
    lit_start(&l, "flag 1, empty list", 1);
    ex_prologue(&l);
    l.ret = 0;
    run_lit(&l);

    /* B: flag 1, two hits then none: (5, 6, 7) is added to the working position by the second adjustment; start (100, 200, 300), now (105, 206, 307): dx = -5, dz = -7, dy = -6:
     * |dz| < |dx| no, |dy| < |dz| yes: the z axis, dz < 0: 4; cur = ((105 + 2) << 16, (206 + 2) << 16, (307 + 2) << 16); 4 | 0x200 | 0x800 | 0x2000 */
    lit_start(&l, "flag 1, three passes", 1);
    add_one_ent(&l);
    script_move(&l, 5, 6, 7, 2);
    ex_prologue(&l);
    for (k = 0; k < 3; k++) {
        ex_pass(&l, 1);
    }
    moved_to(&l, 5, 6, 7);
    l.ret = 0x2A04;
    l.exp_cur[0] = 0x6B0000;
    l.exp_cur[1] = 0xD00000;
    l.exp_cur[2] = 0x1350000;
    run_lit(&l);

    /* C: the same with flag 0: the rotation, the two turns and, last, the turn back (cur ends as the third vector the double stores) */
    lit_start(&l, "flag 0, three passes", 0);
    add_one_ent(&l);
    script_move(&l, 5, 6, 7, 2);
    ex_prologue(&l);
    for (k = 0; k < 3; k++) {
        ex_pass(&l, 1);
    }
    ex_epilogue(&l);
    moved_to(&l, 5, 6, 7);
    l.ret = 0x2A04;
    run_lit(&l);

    /* D: nine hits: the pass limit; the result is 0x80000000 and flag 0's last turn is not made */
    lit_start(&l, "flag 0, nine hits", 0);
    add_one_ent(&l);
    script_move(&l, 5, 6, 7, 9);
    ex_prologue(&l);
    for (k = 0; k < 9; k++) {
        ex_pass(&l, 1);
    }
    moved_to(&l, 5, 6, 7);
    l.ret = S32_MIN;
    run_lit(&l);

    /* D2: eight hits and a ninth call that returns 0: the walk ends normally (same position as B) */
    lit_start(&l, "flag 1, eight hits", 1);
    add_one_ent(&l);
    script_move(&l, 5, 6, 7, 8);
    ex_prologue(&l);
    for (k = 0; k < 9; k++) {
        ex_pass(&l, 1);
    }
    moved_to(&l, 5, 6, 7);
    l.ret = 0x2A04;
    l.exp_cur[0] = 0x6B0000;
    l.exp_cur[1] = 0xD00000;
    l.exp_cur[2] = 0x1350000;
    run_lit(&l);

    /* E1: a part whose halfword +6 has bit 15 set is skipped when mode has bit 15 clear (the first part), the second part is passed on */
    lit_start(&l, "skip bit, mode 0", 1);
    {
        Ent *e = add_ent(&l, -8, 8, -8, 8);

        add_part(e, -0x40, 0x10, 0x12, 0x8000);
        add_part(e, -0x30, 0x20, 0x77, 0x0001);
    }
    ex_prologue(&l);
    x = exk(&l, K_BOX, 1, 0x12, R_BOX, 3);
    ex_box(x, 8, 0x18, 0x28, 0x38, 0, 0);
    x = exk(&l, K_BDC8, 0x77, 1, R_BOX, 3);
    ex_box(x, 8, 0x18, 0x28, 0x38, -0x10, 0x40);
    l.ret = 0;
    run_lit(&l);

    /* E2: with bit 15 of mode set both parts are passed on (the other bits of mode are not read) */
    lit_start(&l, "skip bit, mode bit 15", 1);
    l.cs.mode = 0x12348000u;
    {
        Ent *e = add_ent(&l, -8, 8, -8, 8);

        add_part(e, -0x40, 0x10, 0x12, 0x8000);
        add_part(e, -0x30, 0x20, 0x77, 0x0001);
    }
    ex_prologue(&l);
    x = exk(&l, K_BOX, 1, 0x12, R_BOX, 3);
    ex_box(x, 8, 0x18, 0x28, 0x38, 0, 0);
    x = exk(&l, K_BDC8, 0x12, 1, R_BOX, 3);
    ex_box(x, 8, 0x18, 0x28, 0x38, -0x20, 0x30);
    x = exk(&l, K_BDC8, 0x77, 1, R_BOX, 3);
    ex_box(x, 8, 0x18, 0x28, 0x38, -0x10, 0x40);
    l.ret = 0;
    run_lit(&l);

    /* E3: bit 15 clear and every other bit set: the first part is skipped as for mode 0 */
    lit_start(&l, "skip bit, mode 0xFFFF7FFF", 1);
    l.cs.mode = 0xFFFF7FFFu;
    {
        Ent *e = add_ent(&l, -8, 8, -8, 8);

        add_part(e, -0x40, 0x10, 0x12, 0x8000);
        add_part(e, -0x30, 0x20, 0x77, 0x0001);
    }
    ex_prologue(&l);
    x = exk(&l, K_BOX, 1, 0x12, R_BOX, 3);
    ex_box(x, 8, 0x18, 0x28, 0x38, 0, 0);
    x = exk(&l, K_BDC8, 0x77, 1, R_BOX, 3);
    ex_box(x, 8, 0x18, 0x28, 0x38, -0x10, 0x40);
    l.ret = 0;
    run_lit(&l);

    /* F: a box test that refuses (second pass) clears the hit: the walk ends with the position of the first adjustment (no motion: S+0x106.. were zero), result 0; S+0x106.. hold the first call's
     * corrections */
    lit_start(&l, "refusing box test clears the hit", 1);
    add_one_ent(&l);
    script_move(&l, 5, 6, 7, 1);
    l.cs.bt[1] = 0;
    ex_prologue(&l);
    ex_pass(&l, 1);
    ex_pass(&l, 0);
    sp_h(&l, 0x106, 5);
    sp_h(&l, 0x108, 6);
    sp_h(&l, 0x10A, 7);
    sp_h(&l, 0x112, 8);
    sp_h(&l, 0x114, 9);
    sp_h(&l, 0x116, 10);
    l.ret = 0;
    run_lit(&l);

    /* G: the hit survives a pass that never calls Map_part_collide: the double ends the list after the first call (a store the game's function does not make), the next passes find it empty
     * with the hit still set and run on to the pass limit */
    lit_start(&l, "stale hit, emptied list", 1);
    add_one_ent(&l);
    script_move(&l, 5, 6, 7, 1);
    l.cs.poke_call = 0;
    l.cs.poke_off = ENT0 + 8;
    l.cs.poke_val = 0;
    ex_prologue(&l);
    ex_pass(&l, 1);
    moved_to(&l, 5, 6, 7);
    l.ret = S32_MIN;
    run_lit(&l);

    /* the direction rows; start (100, 200, 300); (a, b, c) = the position moved by; dx = -a, dy = -b, dz = -c. cur words: (C - dx's sign * 2) << 16 by hand */
    dir_row("dir 0 0 0", 0, 0, 0, 0, 0, 0, 0);
    dir_row("dir 3 3 3", 3, 3, 3, 0x2A06, 0x690000, 0xCD0000, 0x1310000);
    dir_row("dir -3 -3 -3", -3, -3, -3, 0x1505, 0x5F0000, 0xC30000, 0x1270000);
    dir_row("dir 5 1 2", 5, 1, 2, 0x2A02, 0x6B0000, 0xCB0000, 0x1300000);
    dir_row("dir -5 1 2", -5, 1, 2, 0x2901, 0x5D0000, 0xCB0000, 0x1300000);
    dir_row("dir 1 6 2", 1, 6, 2, 0x2A06, 0x670000, 0xD00000, 0x1300000);
    dir_row("dir 1 1 4", 1, 1, 4, 0x2A04, 0x670000, 0xCB0000, 0x1320000);
    dir_row("dir 2 0 1", 2, 0, 1, 0x0A02, 0x680000, 0, 0x12F0000);
    dir_row("dir 0 0 5", 0, 0, 5, 0x0804, 0, 0, 0x1330000);
    dir_row("dir 0 7 0", 0, 7, 0, 0x2006, 0, 0xD10000, 0);
    dir_row("dir 0 -7 0", 0, -7, 0, 0x1005, 0, 0xBF0000, 0);
    dir_row("dir 4 1 4", 4, 1, 4, 0x2A04, 0x6A0000, 0xCB0000, 0x1320000);
}

/* ---- the random sweep ---- */
static const u32 PLACE_O[] = {O0, 0x00101000u, 0x00180000u, 0x001A1000u, 0x001A0080u};
static const u32 PLACE_E[] = {ENT0, 0x00104000u, 0x001C0000u, 0x001D0000u};
static const s16 SMALL[] = {0, 1, -1, 2, -2, 3, -3, 0x7FFF, -0x8000, 0x7FFE, 0x100, -0x100, 0x7FF0};

static s16 rs16(void) {
    u32 r = rng();

    return (r & 3u) == 0 ? (s16)(r >> 8) : SMALL[(r >> 4) % 13u];
}
static s16 rsmall(void) {
    return (s16)((s32)(rng() % 41u) - 20);
}

static void gen_case(Case *cs, u32 style) {
    u32 r = rng(), r2 = rng(), i, k;
    u32 hitmode = (r >> 20) & 7u;

    memset(cs, 0, sizeof(*cs));
    cs->name = "sweep";
    cs->o = PLACE_O[r % 5u];
    cs->ent = PLACE_E[(r >> 12) % 4u];
    cs->cell = cs->ent - 0x40;
    cs->parts = cs->ent + 0x100;
    cs->flag = (s32)((r >> 14) & 1u);
    cs->mode = (r2 & 1u) ? 0x8000u : 0u;
    if ((r2 & 6u) == 0) {
        cs->mode = rng();
    } else {
        cs->mode |= (r2 >> 8) & 0x7FFFu & ((r2 & 8u) ? ~0u : 0u);
    }
    for (k = 0; k < 4; k++) {
        cs->object_pos[k] = (s32)rng();
        cs->cur[k] = (s32)rng();
        cs->sav[k] = (s32)rng();
    }
    cs->h54 = (u16)rng();
    cs->h56 = (u16)rng();
    cs->h58 = (u16)rng();
    for (k = 0; k < 4; k++) {
        cs->sp30150[0][k] = rs16();
        cs->sp30150[1][k] = ((rng() & 3u) == 0) ? rs16() : (s16)(cs->sp30150[0][k] - rsmall());
        cs->sp30150[2][k] = (s16)(((rng() >> 5) & 3u) == 0 ? rs16() : rsmall());
    }
    for (k = 0; k < 9; k++) {
        cs->ap[k / 3][k % 3] = (s32)rng();
    }
    cs->nent = (s32)(1 + rng() % 3u);
    if (((r >> 16) & 7u) == 0) {
        cs->nent = 0;
    } else if (((r >> 16) & 15u) == 1) {
        cs->nent = 4;
    }
    for (i = 0; i < (u32)cs->nent; i++) {
        Ent *e = &cs->e[i];
        u32 q = rng();

        e->x0 = rs16();
        e->x1 = rs16();
        e->z0 = rs16();
        e->z1 = rs16();
        e->np = (s32)(1 + (q & 3u));
        e->cnt = ((q >> 4) & 3u) == 0 ? 1 : e->np;
        for (k = 0; k < (u32)e->np; k++) {
            u32 q2 = rng();

            e->p[k].y0 = ((q2 & 3u) == 0) ? rs16() : rsmall();
            e->p[k].y1 = ((q2 & 12u) == 0) ? rs16() : rsmall();
            e->p[k].type = (u16)(q2 >> 16);
            e->p[k].param = (u16)(q2 >> 3);
        }
        e->p[0].type = (u16)((e->p[0].type & ~0xF0u) | ((rng() & 7u) << 4)); /* the table has eight entries */
    }
    for (i = 0; i < NSCR; i++) {
        u32 q = rng();

        cs->bt[i] = (q & 3u) == 0 ? 0 : ((q >> 2) & 3u) == 0 ? (s32)rng() : ((q >> 4) & 1u) ? 1 : -1;
        cs->bd[i].ret = 0;
        cs->bd[i].mask = (q & 0x1000u) ? 0xFFFu : 0x1C7u;
        for (k = 0; k < 12; k++) {
            u32 q2 = rng();

            cs->bd[i].w[k] = (u16)(((q2 & 7u) == 0) ? 0u : ((q2 & 24u) == 0) ? (q2 >> 8) : (u32)(u16)rsmall());
        }
        switch (hitmode) {
        case 0:
            break;
        case 1:
        case 2:
            cs->bd[i].ret = ((q >> 8) % 10u) == 0 ? (s32)((q >> 12) | 1u) : 0;
            break;
        case 3:
        case 4:
            cs->bd[i].ret = ((q >> 8) % 3u) == 0 ? -1 : 0;
            break;
        case 5:
            cs->bd[i].ret = 1;
            break;
        default:
            cs->bd[i].ret = 0;
            break;
        }
    }
    cs->poke_call = NOPOKE;
    if (style == 1) {
        /* one entry, one part, the hits for the first `k` calls and none after: the pass limit's boundary (k 0..11), the position is moved by small steps */
        u32 hits = rng() % 12u;

        cs->nent = 1;
        cs->e[0].np = 1;
        cs->e[0].cnt = 1;
        cs->e[0].p[0].param = (u16)(cs->e[0].p[0].param & 0x7FFF);
        cs->mode = cs->mode & ~0x8000u;
        for (i = 0; i < NSCR; i++) {
            cs->bt[i] = 1;
            cs->bd[i].ret = i < hits ? 1 : 0;
        }
    } else if (style == 2) {
        /* a hit on a part, then the double empties the list: the stale hit */
        cs->nent = 1 + (s32)(rng() % 2u);
        cs->bt[0] = 1;
        cs->bd[0].ret = 1;
        cs->poke_call = 0;
        cs->poke_off = cs->ent + 8u;
        cs->poke_val = 0;
    } else if (style == 3) {
        /* small moves around zero, every direction */
        for (k = 0; k < 4; k++) {
            cs->sp30150[0][k] = (s16)(rsmall());
        }
        for (i = 0; i < NSCR; i++) {
            for (k = 0; k < 12; k++) {
                cs->bd[i].w[k] = (u16)(rsmall() / 4);
            }
        }
        cs->nent = 1;
        cs->e[0].np = 1;
        cs->e[0].cnt = 1;
        cs->e[0].p[0].param = (u16)(cs->e[0].p[0].param & 0x7FFF);
        cs->mode = 0;
        for (i = 0; i < NSCR; i++) {
            cs->bt[i] = 1;
            cs->bd[i].ret = i < 3 ? 1 : 0;
        }
    }
}

static void sweep(u32 n) {
    u32 i;
    static Lit l;

    for (i = 0; i < n; i++) {
        memset(&l, 0, sizeof(l));
        gen_case(&l.cs, (i & 7u) == 0 ? 1u : (i & 7u) == 1 ? 2u : (i & 7u) == 2 || (i & 7u) == 3 ? 3u : 0u);
        l.has_exp = 0;
        check_case(&l, 1);
    }
}

void functest_Contact_push_out(void) {
    u32 i;

    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(keep_tab, ps1ram + TAB, sizeof(keep_tab));
    pc_r4_install(&r4_t);
    for (i = 0; i < PS1_RAM_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_ram + i, &w, 4);
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i += 4) {
        u32 w = rng();

        memcpy(base_scr + i, &w, 4);
    }
    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    literal_rows();
    sweep(6000);
    FT_CHECK(ft_gen_hook == NULL && ft_hook_RotMatrix == NULL && ft_hook_RotMatrixYXZ == NULL && ft_hook_Math_rotate_point_about_pivot == NULL && ft_hook_Map_part_collide == NULL);
    printf("Contact_push_out: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_FLAG_INV; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_FLAG_INV; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Contact_push_out: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    FT_CHECK(n_f0 > 500 && n_f1 > 500 && n_empty > 50 && n_lim > 100 && n_ret0 > 500 && n_dir > 500 && n_multi > 300 && n_ent3 > 200 && n_hit > 1000 && n_poke > 100);
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    memcpy(ps1ram + TAB, keep_tab, sizeof(keep_tab));
    pc_r4_install(NULL);
}
