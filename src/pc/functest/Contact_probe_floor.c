/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, scratchpad offsets, halfword values and expected stores derived by hand from the asm. */
/* Equivalence test of `Contact_probe_floor` (MATCHING since m7-swfix20; src/main/collide_moji_hud.c, include/actorhit.h): the ground probe of the contact test Contact_test_object. The expectation comes
 * from the original asm, read instruction by instruction (Contact_probe_floor.s of the matching build's split); S is the scratchpad, AC the three words Contact_probe_point.. (RAM 0x98AC0):
 *
 *   - s5 = 0x7FFF is the best (lowest) floor; the fourth argument is the flag, the fifth (the flip) is not read;
 *   - flag 0: AC+0 = word t+0x1C, AC+4 = word t+0x20, AC+8 = word t+0x24; rot = {-lhu(o+0x54), -lhu(o+0x56), -lhu(o+0x58)} (halfwords); RotMatrix(rot, m); Math_rotate_point_about_pivot(m, AC, vec);
 *     Math_round_fixed_to_s16(AC, S+0xC0); flag 1: the 8 bytes at t+0x14 go to S+0xC0 (unaligned copy);
 *   - Math_round_fixed_to_s16(vec, S+0xE0); the list is the table whose address is the word at *(o+0x88): ent = **(o+0x88); an entry whose word +8 is zero ends the list (also the first);
 *   - each entry (0x10 bytes: halfwords x0 x1 z0 z1, word +8 the part list, word +0xC the part count): box = {S+0xE0 + x0, S+0xE0 + x1, S+0xE4 + z0, S+0xE4 + z1} (16-bit); the first part's
 *     halfword type (+4) picks the test Map_box_tests[(type & 0xF0) >> 4], called as test(box, type); a zero result skips the entry; else for each of the cnt parts (8 bytes: halfwords y0 y1
 *     type param): box[4] = S+0xE2 + y0, box[5] = S+0xE2 + y1, Map_part_slope_height(box, that part's type); when the signed box[4] < s5 and not (signed box[5] < signed S+0xC2): s5 = box[4];
 *   - s5 == 0x7FFF or signed S+0xC2 < s5 - 0x20 returns 0; else AC+4 = s5 << 16 and, for flag 0, rot is negated again (halfwords), RotMatrixYXZ(rot, m), Math_rotate_point_about_pivot(m, AC, vec);
 *     returns 1.
 *
 * Every callee is a **recording double** (wraps.h: own hooks for RotMatrix, RotMatrixYXZ, Math_rotate_point_about_pivot and Map_part_slope_height, the generic hook for Math_round_fixed_to_s16, the table Map_box_tests
 * filled with eight recording box tests; test doubles of pc_functest only). A double logs its arguments (a stack array as a role number, a RAM or scratchpad pointer as its offset), the
 * halfwords of the box, the matrix, the 16 bytes at AC, the scratchpad window 0xC0..0xEF and the vector at entry, then applies the case's scripted effect (the new box heights, the moved
 * vector, the scratchpad halfwords the rounding writes) and returns the case's scripted value.
 *
 * Two expectations per case: `model()`, the asm in its order on the same start image (calling the same doubles), and for the literal rows the expected call list and the expected final
 * words as numbers. For every case the C and the model must give the same result, the same call log, the same RAM image (all 2 MiB) and scratchpad; the bytes outside AC and the two
 * scratchpad pairs the doubles write are unchanged. Flawed models (a swapped argument, a wrong offset, a changed comparison, a skipped call, ...) run on the same cases and **must each be
 * rejected** at least once. */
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

#define T0 0x00140000u
#define O0 0x00150000u
#define CELL0 0x00158000u
#define ENT0 0x00160000u
#define PARTS0 0x00161000u
#define AC 0x00098AC0u
#define TAB 0x0008AA24u /* Map_box_tests */
#define SPW 0xC0u
#define SPN 0x30u /* the scratchpad window 0xC0..0xEF */
#define NOPOS 0xFFFFFFFFu
#define S32_MIN (-0x7FFFFFFF - 1)
#define MAXCALL 40
#define MASK 0x1FFFFFFFu

#define A_(off) ((u32)(PS1_KSEG0_BASE | (off)))

enum { K_ROT = 1, K_ROTY, K_APPLY, K_RND, K_BOX, K_CUT, K_N };
enum { R_ROT = 1, R_M, R_BOX, R_VEC, R_N };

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
    const char *name;
    u32 t, o, cell, ent, parts;
    s32 flag;
    u32 mode;
    s32 vec[4];
    u32 w1c, w20, w24;
    u8 b14[8];
    u16 h54, h56, h58;
    s16 c0[4], e0[4]; /* what the rounding double stores at S+0xC0 and S+0xE0 */
    s32 nent;
    Ent e[5];
    s32 bt[24];
    s16 cb4[24], cb5[24];
    s32 out[2][3]; /* the vector Math_rotate_point_about_pivot's first and second call store into AC.. */
    u32 ac[4];
} Case;

typedef struct {
    int kind;
    long long v[4];
    s16 box[6];
    s16 rot[3];
    u8 m[32];
    u8 ac[16];
    u8 sp[SPN];
    s32 vec[4];
    s32 src[3];
} Call;

typedef struct {
    u32 n;
    Call c[MAXCALL];
} Log;

typedef struct {
    int kind;
    long long v[4];
    u32 nv;
    int has_box, has_rot, has_ac;
    s16 box[6], rot[3];
    u32 ac[4];
} Ex;

typedef struct {
    Case cs;
    int has_exp;
    s32 ret;
    u32 exp_ac[4];
    s16 exp_c0[4], exp_e0[4];
    u32 nex;
    Ex ex[MAXCALL];
} Lit;

enum {
    F_NONE, F_FLAG_INV, F_NO_AC0, F_AC4_24, F_AC8_20, F_ROT_SWAP, F_ROT_NONEG, F_APPLY_SWAP, F_NO_30150_A, F_COPY_OFF, F_E4_FOR_E0, F_BOX_X1, F_TYPE_NIBBLE, F_TYPE_ARG, F_BOX_IGNORE,
    F_Y_E0, F_BOX5_Y0, F_CUT_PARAM, F_C2_LE, F_NO_PART_STEP, F_MARGIN, F_NO_MARGIN, F_NO_SHIFT, F_ROT2_ALWAYS, F_YXZ_PLAIN, F_ROT2_NO_NEG, F_APPLY2_AC4, F_BEST_INIT,
    F_UNSIGNED, F_C2_UNSIGNED, F_NO_30150_B, F_CNT_ONE, F_FIRST_ONLY, F_STRAY, F_NFLAW
};
static const char *const FLAW_NAME[F_NFLAW] = {
    "none", "flag test inverted", "AC+0 not stored", "AC+4 from t+0x24", "AC+8 from t+0x20", "rotation x/y swapped", "rotation not negated", "Math_rotate_point_about_pivot arguments swapped",
    "first Math_round_fixed_to_s16 skipped", "flag-1 copy from t+0x1C", "box x from S+0xE4", "box x1 without S+0xE0", "table index from the low nibble", "box test gets the low byte of the type",
    "box test result ignored", "box heights from S+0xE0", "box[5] from y0", "Map_part_slope_height gets the param", "<= on the probe height", "part pointer not advanced",
    "margin 0x21", "margin dropped", "result not shifted", "second rotation for flag 1", "second rotation by RotMatrix", "second rotation not negated again", "second apply on AC+4",
    "best starts at 0x7FFE", "unsigned height compare", "unsigned probe compare", "second Math_round_fixed_to_s16 skipped", "one part only", "first entry only", "stray RAM store"};

static u8 base_ram[PS1_RAM_SIZE], init_ram[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], m_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], tmp_ram[PS1_RAM_SIZE], keep_ram[PS1_RAM_SIZE];
static u8 base_scr[PS1_SCRATCH_SIZE], init_scr[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], m_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static u32 keep_tab[8];
static Log c_log, m_log;
static const Case *cur;
static Log *curlog;
static u32 nth_of[K_N + 2];
static const void *role[R_N];
static int flaw;
static s32 vecarr[4];
static s32 vec_init[4];

static u32 rng_state = 0x52674u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* RAM reads of the model: an address outside the RAM reads 0 (a flawed model can follow a garbage pointer) */
static u32 rd32(u32 off) {
    u32 v = 0;

    if (off + 4u <= PS1_RAM_SIZE) {
        memcpy(&v, ps1ram + off, 4);
    }
    return v;
}
static void wr32(u32 off, u32 v) {
    FT_CHECK(off + 4u <= PS1_RAM_SIZE);
    memcpy(ps1ram + off, &v, 4);
}
static u32 rd16(u32 off) {
    u16 v = 0;

    if (off + 2u <= PS1_RAM_SIZE) {
        memcpy(&v, ps1ram + off, 2);
    }
    return v;
}
static s32 sp16s(u32 off) {
    s16 v;

    memcpy(&v, g_scratch + off, 2);
    return v;
}
static u32 sp16u(u32 off) {
    u16 v;

    memcpy(&v, g_scratch + off, 2);
    return v;
}
static u32 hoff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= ps1ram && b < ps1ram + PS1_RAM_SIZE) ? (u32)(b - ps1ram) : NOPOS;
}
static u32 soff(const void *p) {
    const u8 *b = (const u8 *)p;

    return (b >= g_scratch && b < g_scratch + PS1_SCRATCH_SIZE) ? (u32)(b - g_scratch) : NOPOS;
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
        memcpy(c->ac, ps1ram + AC, 16);
        memcpy(c->sp, g_scratch + SPW, SPN);
        memcpy(c->vec, vecarr, 16);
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
    int rm = role_id(m);

    if (c) {
        c->v[0] = rm;
        c->v[1] = hoff(a);
        c->v[2] = (const void *)b == (const void *)vecarr ? R_VEC : (long long)hoff(b);
        memcpy(c->m, m, sizeof(c->m));
        memcpy(c->src, b, 12);
    }
    if (hoff(a) == AC) {
        a->vx = cur->out[n < 2 ? n : 1][0];
        a->vy = cur->out[n < 2 ? n : 1][1];
        a->vz = cur->out[n < 2 ? n : 1][2];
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
        rec->v[0] = pa == (const void *)vecarr ? R_VEC : (long long)hoff(pa);
        rec->v[1] = so;
        memcpy(rec->src, pa, 12);
    }
    if (so == 0xC0u) {
        memcpy(g_scratch + so, cur->c0, 8);
    } else if (so == 0xE0u) {
        memcpy(g_scratch + so, cur->e0, 8);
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
    return cur->bt[n < 24 ? n : 23];
}
#define BTF(k) static s32 bt##k(s16 *box, s32 type) { return bt_common(k, box, type); }
BTF(0) BTF(1) BTF(2) BTF(3) BTF(4) BTF(5) BTF(6) BTF(7)
static void d_cut(s16 *box, u16 type) {
    u32 n;
    Call *c = begin(K_CUT, &n);
    int rb = learn(R_BOX, box);

    if (c) {
        c->v[0] = type;
        c->v[2] = rb;
        memcpy(c->box, box, 12);
    }
    box[4] = cur->cb4[n < 24 ? n : 23];
    box[5] = cur->cb5[n < 24 ? n : 23];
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
    ft_hook_Map_part_slope_height = d_cut;
    ft_gen_hook = gen;
}
static void uninstall(void) {
    ft_hook_RotMatrix = NULL;
    ft_hook_RotMatrixYXZ = NULL;
    ft_hook_Math_rotate_point_about_pivot = NULL;
    ft_hook_Map_part_slope_height = NULL;
    ft_gen_hook = NULL;
}

/* ---- the model: the asm in its order ---- */
#define LIMIT 100
static s32 model(const Case *cs) {
    u32 t = cs->t, o = cs->o, s1, s3, s4, s0, a1, ent, k;
    s32 s5 = flaw == F_BEST_INIT ? 0x7FFE : 0x7FFF, s2, a0, c2, r;
    int f0 = flaw == F_FLAG_INV ? cs->flag != 0 : cs->flag == 0;
    SVECTOR rot;
    MATRIX mm;
    s16 box[6];

    memset(&rot, 0, sizeof(rot));
    memset(&mm, 0, sizeof(mm));
    memset(box, 0, sizeof(box));
    if (f0) {
        if (flaw != F_NO_AC0) {
            wr32(AC, rd32(t + 0x1C));
        }
        wr32(AC + 4, flaw == F_AC4_24 ? rd32(t + 0x24) : rd32(t + 0x20));
        wr32(AC + 8, flaw == F_AC8_20 ? rd32(t + 0x20) : rd32(t + 0x24));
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
        if (flaw == F_APPLY_SWAP) {
            Math_rotate_point_about_pivot(&mm, (VECTOR *)vecarr, (VECTOR *)(ps1ram + AC));
        } else {
            Math_rotate_point_about_pivot(&mm, (VECTOR *)(ps1ram + AC), (VECTOR *)vecarr);
        }
        if (flaw != F_NO_30150_A) {
            Math_round_fixed_to_s16(((StgPos32Arr *)(ps1ram + AC))->values, ((StgPosArr *)(g_scratch + 0xC0))->values);
        }
    } else {
        memcpy(g_scratch + 0xC0, ps1ram + t + (flaw == F_COPY_OFF ? 0x1C : 0x14), 8);
    }
    if (flaw != F_NO_30150_B) {
        Math_round_fixed_to_s16(vecarr, ((StgPosArr *)(g_scratch + 0xE0))->values);
    }
    ent = rd32(rd32(o + 0x88) & MASK) & MASK;
    if (rd32(ent + 8) != 0) {
        u32 outer = 0;

        s4 = ent;
        s1 = ent + 8;
        do {
            u32 v1 = sp16u(flaw == F_E4_FOR_E0 ? 0xE4u : 0xE0u);
            u32 inner = 0;

            box[0] = (s16)(v1 + rd16(s4 + 0));
            box[1] = flaw == F_BOX_X1 ? (s16)rd16(s4 + 2) : (s16)(v1 + rd16(s4 + 2));
            v1 = sp16u(0xE4);
            box[2] = (s16)(v1 + rd16(s4 + 4));
            box[3] = (s16)(v1 + rd16(s4 + 6));
            s3 = rd32(s1) & MASK;
            a1 = rd16(s3 + 4);
            k = flaw == F_TYPE_NIBBLE ? (a1 & 0x0F) : ((a1 & 0xF0) >> 4);
            r = k < 8 ? PS1_FN(BoxFn, rd32(TAB + 4 * k))(box, flaw == F_TYPE_ARG ? (s32)(a1 & 0xFF) : (s32)a1) : 0; /* only the flawed index can leave the table */
            if (flaw == F_BOX_IGNORE) {
                r = 1;
            }
            if (r != 0) {
                s2 = flaw == F_CNT_ONE ? 1 : (s32)rd32(s1 + 4);
                s0 = s3 + 4;
                do {
                    u32 v2 = sp16u(flaw == F_Y_E0 ? 0xE0u : 0xE2u);

                    box[4] = (s16)(v2 + rd16(s3 + 0));
                    box[5] = flaw == F_BOX5_Y0 ? (s16)(v2 + rd16(s3 + 0)) : (s16)(v2 + rd16(s0 - 2));
                    Map_part_slope_height(box, (u16)(flaw == F_CUT_PARAM ? rd16(s0 + 2) : rd16(s0)));
                    a0 = box[4];
                    if (flaw == F_UNSIGNED ? (u32)a0 < (u32)s5 : a0 < s5) { /* a0 <= s5 would be equivalent: the tie stores the same value */
                        c2 = sp16s(0xC2);
                        if (flaw == F_C2_UNSIGNED ? !((u32)box[5] < (u32)c2) : flaw == F_C2_LE ? !(box[5] <= c2) : !(box[5] < c2)) {
                            s5 = a0;
                        }
                    }
                    s0 += 8;
                    s2 -= 1;
                    if (flaw != F_NO_PART_STEP) {
                        s3 += 8;
                    }
                } while (s2 != 0 && ++inner < LIMIT);
            }
            s1 += 0x10;
            s4 += 0x10;
            if (flaw == F_FIRST_ONLY) {
                break;
            }
        } while (rd32(s1) != 0 && ++outer < LIMIT);
    }
    c2 = sp16s(0xC2);
    if (s5 == 0x7FFF || c2 < s5 - (flaw == F_MARGIN ? 0x21 : flaw == F_NO_MARGIN ? 0 : 0x20)) {
        return 0;
    }
    wr32(AC + 4, flaw == F_NO_SHIFT ? (u32)s5 : (u32)s5 << 16);
    if (f0 || flaw == F_ROT2_ALWAYS) {
        if (flaw != F_ROT2_NO_NEG) {
            rot.vx = (s16)(0u - (u16)rot.vx);
            rot.vz = (s16)(0u - (u16)rot.vz);
            rot.vy = (s16)(0u - (u16)rot.vy);
        }
        if (flaw == F_YXZ_PLAIN) {
            RotMatrix(&rot, &mm);
        } else {
            RotMatrixYXZ(&rot, &mm);
        }
        Math_rotate_point_about_pivot(&mm, (VECTOR *)(ps1ram + AC + (flaw == F_APPLY2_AC4 ? 4 : 0)), (VECTOR *)vecarr);
    }
    return 1;
}

/* ---- the harness ---- */
static void setup(const Case *cs) {
    u32 i, k;

    memcpy(ps1ram, base_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
    for (i = 0; i < 8; i++) {
        wr32(TAB + 4 * i, PS1_FN_ADDR(btf[i]));
    }
    wr32(cs->t + 0x1C, cs->w1c);
    wr32(cs->t + 0x20, cs->w20);
    wr32(cs->t + 0x24, cs->w24);
    memcpy(ps1ram + cs->t + 0x14, cs->b14, 8);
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
    for (k = 0; k < 4; k++) {
        wr32(AC + 4 * k, cs->ac[k]);
    }
    memcpy(vec_init, cs->vec, 16);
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
        for (j = 0; j < 3; j++) {
            fprintf(stderr, "%lld%s", l->c[i].v[j], j < 2 ? "," : "");
        }
        fprintf(stderr, ")");
    }
    fprintf(stderr, "\n");
}
static void report_diff(const char *what, const char *which, const u8 *a, const u8 *b) {
    u32 i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (a[i] != b[i]) {
            fprintf(stderr, "Contact_probe_floor: %s: %s: ram differs at 0x%X: 0x%02X vs 0x%02X\n", what, which, i, a[i], b[i]);
            return;
        }
    }
}

/* only the 16 bytes at AC may change in RAM, and only S+0xC0..0xC7 and S+0xE0..0xE7 on the scratchpad; every other byte equals the start image */
static int outside_unchanged(const u8 *res, const u8 *init) {
    memcpy(tmp_ram, res, PS1_RAM_SIZE);
    memcpy(tmp_ram + AC, init + AC, 16);
    return memcmp(tmp_ram, init, PS1_RAM_SIZE) == 0;
}
static int scratch_ok(const u8 *res, const u8 *init) {
    u8 t[PS1_SCRATCH_SIZE];

    memcpy(t, res, sizeof(t));
    memcpy(t + 0xC0, init + 0xC0, 8); /* PS1-layout: the scratchpad image, 0xC0 and 0xE0 */
    memcpy(t + 0xE0, init + 0xE0, 8); /* PS1-layout */
    return memcmp(t, init, sizeof(t)) == 0;
}

static int ncases, nlit, ncontrols;
static int rejected[F_NFLAW];
static int stray_pos;
static s32 c_ret, m_ret;
static int n_f0, n_f1, n_empty, n_ret0, n_ret1, n_multi, n_ent3, n_high, n_cut;

static void stray_controls(const u8 *res, const u8 *want, const Case *cs, int all) {
    u32 pos[6], k, lo, hi;

    pos[0] = 0x1F0010u;
    pos[1] = AC - 1u;
    pos[2] = AC + 0x10u;
    pos[3] = cs->t + 0x13u;
    pos[4] = 0;
    pos[5] = PS1_RAM_SIZE - 1u;
    lo = all ? 0u : (u32)(stray_pos++ % 6);
    hi = all ? 6u : lo + 1u;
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
    memcpy(vecarr, vec_init, 16);
}
static void run_c(const Case *cs) {
    memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
    reset_run(cs, &c_log);
    install();
    c_ret = Contact_probe_floor(A_(cs->t), A_(cs->o), vecarr, cs->flag, cs->mode);
    uninstall();
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(vecarr, vec_init, 16) == 0); /* the vector is only passed on */
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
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
    memcpy(m_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(m_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(ps1ram, init_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, init_scr, PS1_SCRATCH_SIZE);
}

static void count_case(const Case *cs) {
    u32 i;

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
        if (cs->e[i].p[0].type >= 0x100) {
            n_high++;
        }
    }
    if (c_ret == 0) {
        n_ret0++;
    } else {
        n_ret1++;
    }
    for (i = 0; i < c_log.n && i < MAXCALL; i++) {
        if (c_log.c[i].kind == K_CUT) {
            n_cut++;
        }
    }
}

static void check_case(const Lit *lit, int with_flaws) {
    const Case *cs = &lit->cs;
    int f;

    setup(cs);
    run_c(cs);
    ncases++;
    FT_CHECK(c_log.n <= MAXCALL);
    FT_CHECK(outside_unchanged(c_ram, init_ram));
    FT_CHECK(scratch_ok(c_scr, init_scr));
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
            if (ok && x->has_ac) {
                ok = memcmp(c->ac, x->ac, 16) == 0;
            }
        }
        if (!ok) {
            fprintf(stderr, "Contact_probe_floor: literal row \"%s\": the call list or the result (%d, want %d) differs\n", cs->name, (int)c_ret, (int)lit->ret);
            dump_log("C", &c_log);
        }
        FT_CHECK(ok);
        memcpy(exp_ram, init_ram, PS1_RAM_SIZE);
        memcpy(exp_scr, init_scr, PS1_SCRATCH_SIZE);
        memcpy(exp_ram + AC, lit->exp_ac, 16);
        memcpy(exp_scr + 0xC0, lit->exp_c0, 8);
        memcpy(exp_scr + 0xE0, lit->exp_e0, 8);
        if (memcmp(c_ram, exp_ram, PS1_RAM_SIZE) != 0) {
            report_diff(cs->name, "C vs the literal image", c_ram, exp_ram);
        }
        FT_CHECK(memcmp(c_ram, exp_ram, PS1_RAM_SIZE) == 0);
        if (memcmp(c_scr, exp_scr, PS1_SCRATCH_SIZE) != 0) {
            fprintf(stderr, "Contact_probe_floor: literal row \"%s\": the scratchpad differs\n", cs->name);
        }
        FT_CHECK(memcmp(c_scr, exp_scr, PS1_SCRATCH_SIZE) == 0);
        stray_controls(c_ram, exp_ram, cs, 1);
        nlit++;
    }

    for (f = 0; f < F_NFLAW; f++) {
        if (f != F_NONE && (!with_flaws || rejected[f] > 40)) {
            continue;
        }
        setup(cs);
        memcpy(init_ram, ps1ram, PS1_RAM_SIZE);
        memcpy(init_scr, g_scratch, PS1_SCRATCH_SIZE);
        run_model(cs, f);
        if (f == F_NONE) {
            int eq = logs_equal(&c_log, &m_log) && c_ret == m_ret && memcmp(c_ram, m_ram, PS1_RAM_SIZE) == 0 && memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) == 0;

            if (!eq) {
                fprintf(stderr, "Contact_probe_floor: %s (t 0x%X, o 0x%X, flag %d): the C and the asm model differ (result %d vs %d)\n", cs->name, cs->t, cs->o, cs->flag, (int)c_ret, (int)m_ret);
                dump_log("C", &c_log);
                dump_log("model", &m_log);
                report_diff(cs->name, "model vs C", m_ram, c_ram);
            }
            FT_CHECK(eq);
            FT_CHECK(outside_unchanged(m_ram, init_ram));
            FT_CHECK(scratch_ok(m_scr, init_scr));
            if (lit->has_exp) {
                FT_CHECK(memcmp(m_ram, exp_ram, PS1_RAM_SIZE) == 0);
                FT_CHECK(m_ret == lit->ret);
            }
            stray_controls(c_ram, m_ram, cs, 0);
        } else if (!logs_equal(&c_log, &m_log) || c_ret != m_ret || memcmp(c_ram, m_ram, PS1_RAM_SIZE) != 0 || memcmp(c_scr, m_scr, PS1_SCRATCH_SIZE) != 0) {
            rejected[f]++;
        }
    }
}

/* ---- the literal rows ---- */
static void put16(u8 *p, int v) {
    u16 h = (u16)v;

    memcpy(p, &h, 2);
}
static void lit_start(Lit *l, const char *name, s32 flag) {
    u32 k;

    memset(l, 0, sizeof(*l));
    l->has_exp = 1;
    l->cs.name = name;
    l->cs.t = T0;
    l->cs.o = O0;
    l->cs.cell = CELL0;
    l->cs.ent = ENT0;
    l->cs.parts = PARTS0;
    l->cs.flag = flag;
    l->cs.mode = 0x77;
    l->cs.vec[0] = 0x11;
    l->cs.vec[1] = 0x22;
    l->cs.vec[2] = 0x33;
    l->cs.vec[3] = 0x44;
    l->cs.w1c = 0x1000;
    l->cs.w20 = 0x2000;
    l->cs.w24 = 0x3000;
    for (k = 0; k < 8; k++) {
        l->cs.b14[k] = (u8)(0x10 + k);
    }
    l->cs.h54 = 0x0100;
    l->cs.h56 = 0x0200;
    l->cs.h58 = 0x0300;
    l->cs.out[0][0] = 0xA1;
    l->cs.out[0][1] = 0xA2;
    l->cs.out[0][2] = 0xA3;
    l->cs.out[1][0] = 0xB1;
    l->cs.out[1][1] = 0xB2;
    l->cs.out[1][2] = 0xB3;
    l->cs.ac[0] = 0xAAAA0001u;
    l->cs.ac[1] = 0xAAAA0002u;
    l->cs.ac[2] = 0xAAAA0003u;
    l->cs.ac[3] = 0xAAAA0004u;
    l->cs.c0[0] = 5;
    l->cs.c0[1] = -60;
    l->cs.c0[2] = 7;
    l->cs.c0[3] = 0;
    l->cs.e0[0] = 0x10;
    l->cs.e0[1] = 0x20;
    l->cs.e0[2] = 0x30;
    l->cs.e0[3] = 0x40;
    /* defaults of the expectation: nothing written by the asm itself (the doubles' stores are the scripted halfwords) */
    memcpy(l->exp_ac, l->cs.ac, 16);
    memcpy(l->exp_c0, l->cs.c0, 8);
    memcpy(l->exp_e0, l->cs.e0, 8);
}
static Ent *add_ent(Lit *l, int x0, int x1, int z0, int z1) {
    Ent *e = &l->cs.e[l->cs.nent++];

    e->x0 = (s16)x0;
    e->x1 = (s16)x1;
    e->z0 = (s16)z0;
    e->z1 = (s16)z1;
    return e;
}
static void add_part(Ent *e, int y0, int y1, int type) {
    e->p[e->np].y0 = (s16)y0;
    e->p[e->np].y1 = (s16)y1;
    e->p[e->np].type = (u16)type;
    e->p[e->np].param = 0x9999;
    e->np++;
    e->cnt = e->np;
}
static void set_c2(Lit *l, int c2) { /* the probe height: the rounding double's S+0xC2 (flag 0) or the copied bytes t+0x16 (flag 1) */
    l->cs.c0[1] = (s16)c2;
    put16(l->cs.b14 + 2, c2);
    if (l->cs.flag != 0) { /* the copy is the final C0..C7 */
        memcpy(l->exp_c0, l->cs.b14, 8);
    } else {
        l->exp_c0[1] = (s16)c2;
    }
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
/* one candidate box on a one-entry list: bt[0] = bt, cut result (b4, b5), the probe height c2; flag 1 */
static void one_part(Lit *l, const char *name, s32 bt, int b4, int b5, int c2, s32 ret, s32 best_ac4) {
    Ent *e;
    Ex *x;

    lit_start(l, name, 1);
    set_c2(l, c2);
    e = add_ent(l, -8, 8, -8, 8);
    add_part(e, -0x40, 0x10, 0x12);
    l->cs.bt[0] = bt;
    l->cs.cb4[0] = (s16)b4;
    l->cs.cb5[0] = (s16)b5;
    exk(l, K_RND, R_VEC, 0xE0, 0, 2);
    x = exk(l, K_BOX, 1, 0x12, R_BOX, 3);
    ex_box(x, 8, 0x18, 0x28, 0x38, 0, 0);
    if (bt != 0) {
        x = exk(l, K_CUT, 0x12, 0, R_BOX, 3);
        ex_box(x, 8, 0x18, 0x28, 0x38, -0x20, 0x30);
    }
    l->ret = ret;
    if (ret != 0) {
        l->exp_ac[1] = (u32)best_ac4;
    }
}

static void literal_rows(void) {
    Lit l;
    Ent *e;
    Ex *x;

    /* A: flag 0, one box, one part: the whole call list */
    lit_start(&l, "flag 0, one part", 0);
    e = add_ent(&l, -8, 8, -8, 8);
    add_part(e, -0x40, 0x10, 0x12);
    l.cs.bt[0] = 1;
    l.cs.cb4[0] = -50;
    l.cs.cb5[0] = 40;
    x = exk(&l, K_ROT, R_ROT, R_M, 0, 2);
    x->has_rot = 1;
    x->rot[0] = -0x100;
    x->rot[1] = -0x200;
    x->rot[2] = -0x300;
    x = exk(&l, K_APPLY, R_M, AC, R_VEC, 3);
    x->has_ac = 1;
    x->ac[0] = 0x1000;
    x->ac[1] = 0x2000;
    x->ac[2] = 0x3000;
    x->ac[3] = 0xAAAA0004u;
    exk(&l, K_RND, AC, 0xC0, 0, 2);
    exk(&l, K_RND, R_VEC, 0xE0, 0, 2);
    x = exk(&l, K_BOX, 1, 0x12, R_BOX, 3);
    x->has_box = 1;
    ex_box(x, 8, 0x18, 0x28, 0x38, 0, 0);
    x = exk(&l, K_CUT, 0x12, 0, R_BOX, 3);
    ex_box(x, 8, 0x18, 0x28, 0x38, -0x20, 0x30);
    x = exk(&l, K_ROTY, R_ROT, R_M, 0, 2);
    x->has_rot = 1;
    x->rot[0] = 0x100;
    x->rot[1] = 0x200;
    x->rot[2] = 0x300;
    x = exk(&l, K_APPLY, R_M, AC, R_VEC, 3);
    x->has_ac = 1;
    x->ac[0] = 0xA1;
    x->ac[1] = 0xFFCE0000u;
    x->ac[2] = 0xA3;
    x->ac[3] = 0xAAAA0004u;
    l.ret = 1;
    l.exp_ac[0] = 0xB1;
    l.exp_ac[1] = 0xB2;
    l.exp_ac[2] = 0xB3;
    check_case(&l, 1);

    /* B: flag 1, two boxes, the second with two parts; the first test says no */
    lit_start(&l, "flag 1, two boxes", 1);
    put16(l.cs.b14 + 0, 0x10);
    put16(l.cs.b14 + 2, -60);
    l.cs.e0[0] = 0x100;
    l.cs.e0[2] = 0x200;
    e = add_ent(&l, 0x10, 0x20, -4, 4);
    add_part(e, 0x11, 0x12, 5);
    e = add_ent(&l, -0x100, 0x100, 0, 0x10);
    add_part(e, 0x10, 0x20, 0x31);
    add_part(e, -0x30, -0x10, 0x77);
    l.cs.bt[0] = 0;
    l.cs.bt[1] = 5;
    l.cs.cb4[0] = -40;
    l.cs.cb5[0] = 0;
    l.cs.cb4[1] = -40;
    l.cs.cb5[1] = 100;
    memcpy(l.exp_c0, l.cs.b14, 8);
    memcpy(l.exp_e0, l.cs.e0, 8);
    exk(&l, K_RND, R_VEC, 0xE0, 0, 2);
    x = exk(&l, K_BOX, 0, 5, R_BOX, 3);
    x->has_box = 1;
    ex_box(x, 0x110, 0x120, 0x1FC, 0x204, 0, 0);
    x = exk(&l, K_BOX, 3, 0x31, R_BOX, 3);
    x->has_box = 1;
    ex_box(x, 0, 0x200, 0x200, 0x210, 0, 0);
    x = exk(&l, K_CUT, 0x31, 0, R_BOX, 3);
    ex_box(x, 0, 0x200, 0x200, 0x210, 0x30, 0x40);
    x = exk(&l, K_CUT, 0x77, 0, R_BOX, 3);
    ex_box(x, 0, 0x200, 0x200, 0x210, -0x10, 0x10);
    l.ret = 1;
    l.exp_ac[1] = 0xFFD80000u;
    check_case(&l, 1);

    /* C: the list is empty */
    lit_start(&l, "empty list, flag 0", 0);
    exk(&l, K_ROT, R_ROT, R_M, 0, 2);
    exk(&l, K_APPLY, R_M, AC, R_VEC, 3);
    exk(&l, K_RND, AC, 0xC0, 0, 2);
    exk(&l, K_RND, R_VEC, 0xE0, 0, 2);
    l.ret = 0;
    l.exp_ac[0] = 0xA1;
    l.exp_ac[1] = 0xA2;
    l.exp_ac[2] = 0xA3;
    check_case(&l, 1);

    /* D: the box test says no: no candidate */
    one_part(&l, "no candidate", 0, 0, 0, -60, 0, 0);
    check_case(&l, 1);

    /* E: the probe height exactly 0x20 under the floor: returns 1; one under: returns 0 */
    one_part(&l, "margin exact", 1, -50, 0, -82, 1, (s32)0xFFCE0000u);
    check_case(&l, 1);
    one_part(&l, "margin one under", 1, -50, 0, -83, 0, 0);
    check_case(&l, 1);

    /* G, H: the part's top below the probe height does not count, level with it does */
    one_part(&l, "top one below the probe", 1, 10, -6, -5, 0, 0);
    check_case(&l, 1);
    one_part(&l, "top level with the probe", 1, 10, -5, -5, 1, (s32)0x000A0000u);
    check_case(&l, 1);

    /* I: the lowest floor, -0x8000: AC+4 = 0x80000000 */
    one_part(&l, "lowest floor", 1, -0x8000, -0x8000, -0x8000, 1, S32_MIN);
    check_case(&l, 1);

    /* J: 0x7FFE is a floor, 0x7FFF is none */
    one_part(&l, "floor 0x7FFE", 1, 0x7FFE, 0x7FFF, 0x7000, 0, 0);
    check_case(&l, 1);
    one_part(&l, "floor 0x7FFE, probe above", 1, 0x7FFE, 0x7FFF, 0x7FF0, 1, (s32)0x7FFE0000u);
    check_case(&l, 1);
    one_part(&l, "floor 0x7FFF", 1, 0x7FFF, 0x7FFF, 0x7FFF, 0, 0);
    check_case(&l, 1);
}

/* ---- the sweep ---- */
static const u32 PLACE_T[] = {T0, 0x00100000u, 0x0010FF00u, 0x001A0000u};
static const u32 PLACE_O[] = {O0, 0x00101000u, 0x00180000u, 0x001A1000u, 0x001A0080u};
static const u32 PLACE_E[] = {ENT0, 0x00104000u, 0x001C0000u, 0x001D0000u};
static const s16 SMALL[] = {0, 1, -1, 0x20, -0x20, 0x21, -0x21, 0x7FFF, -0x8000, 0x7FFE, 0x100, -0x100, 0x7FF0};

static s16 rs16(void) {
    u32 r = rng();

    return (r & 3u) == 0 ? (s16)(r >> 8) : SMALL[(r >> 4) % 13u];
}
static s16 rsmall(void) {
    return (s16)((s32)(rng() % 401u) - 200);
}

static void gen_case(Case *cs, int single) {
    u32 r = rng(), r2 = rng(), i, k, c2;

    memset(cs, 0, sizeof(*cs));
    cs->name = "sweep";
    cs->t = PLACE_T[r % 4u];
    cs->o = PLACE_O[(r >> 3) % 5u];
    if (((r >> 8) & 15u) == 0) {
        cs->o = cs->t; /* the object is the target */
    } else if (((r >> 8) & 15u) == 1) {
        cs->o = cs->t + 0x20; /* overlapping records */
    }
    cs->ent = PLACE_E[(r >> 12) % 4u];
    cs->cell = cs->ent - 0x40;
    cs->parts = cs->ent + 0x100;
    cs->flag = (s32)((r >> 14) & 1u);
    cs->mode = rng();
    for (k = 0; k < 4; k++) {
        cs->vec[k] = (s32)rng();
        cs->ac[k] = rng();
    }
    cs->w1c = rng();
    cs->w20 = rng();
    cs->w24 = rng();
    for (k = 0; k < 8; k++) {
        cs->b14[k] = (u8)rng();
    }
    cs->h54 = (u16)((r2 & 3u) == 0 ? (u32)(u16)rs16() : rng());
    cs->h56 = (u16)(((r2 >> 2) & 3u) == 0 ? (u32)(u16)rs16() : rng());
    cs->h58 = (u16)(((r2 >> 4) & 3u) == 0 ? (u32)(u16)rs16() : rng());
    for (k = 0; k < 4; k++) {
        cs->c0[k] = rs16();
        cs->e0[k] = (s16)(((rng() >> 5) & 3u) == 0 ? rs16() : rsmall());
    }
    for (k = 0; k < 6; k++) {
        cs->out[k / 3][k % 3] = (s32)rng();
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
        if ((q & 0x100u) == 0) {
            e->p[0].type &= 0xFF;
        }
    }
    for (i = 0; i < 24; i++) {
        u32 q = rng();

        cs->bt[i] = (q & 3u) == 0 ? 0 : ((q >> 2) & 3u) == 0 ? (s32)rng() : ((q >> 4) & 1u) ? 1 : -1;
        cs->cb4[i] = ((q >> 8) & 3u) == 0 ? rs16() : rsmall();
        cs->cb5[i] = ((q >> 12) & 3u) == 0 ? rs16() : rsmall();
    }
    c2 = rng();
    {
        s16 v = ((c2 & 3u) == 0) ? rs16() : rsmall();

        cs->c0[1] = v;
        put16(cs->b14 + 2, v);
    }
    if (single) {
        /* one candidate with the probe height at the margin, level with the top or tied with a second floor */
        Ent *e = &cs->e[0];
        s32 b4 = rsmall();
        static const s32 D[] = {-2, -1, 0, 1, 2};

        cs->nent = 1;
        e->np = (s32)(1 + (rng() & 1u));
        e->cnt = e->np;
        e->p[0].type = (u16)(e->p[0].type & 0xFF);
        cs->bt[0] = 1;
        cs->cb4[0] = (s16)b4;
        cs->cb5[0] = (s16)(b4 + D[rng() % 5u]);
        if (e->np == 2) {
            cs->cb4[1] = ((rng() & 1u) != 0) ? (s16)b4 : (s16)(b4 - 1);
            cs->cb5[1] = (s16)(b4 + 5);
        }
        {
            s32 v = b4 - 0x20 + D[rng() % 5u];

            if ((rng() & 7u) == 0) {
                v = ((rng() & 1u) != 0) ? 0x7FF0 : -0x7FF0;
            }
            if ((rng() & 1u) != 0) {
                v = cs->cb5[0] + D[rng() % 3u] - 1;
            }
            cs->c0[1] = (s16)v;
            put16(cs->b14 + 2, v);
        }
    }
}

static void sweep(u32 n) {
    u32 i;

    for (i = 0; i < n; i++) {
        Lit l;

        memset(&l, 0, sizeof(l));
        gen_case(&l.cs, (i & 3u) == 0);
        l.has_exp = 0;
        check_case(&l, 1);
    }
}

void functest_Contact_probe_floor(void) {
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
    literal_rows();
    sweep(6000);
    FT_CHECK(ft_gen_hook == NULL && ft_hook_RotMatrix == NULL && ft_hook_RotMatrixYXZ == NULL && ft_hook_Math_rotate_point_about_pivot == NULL && ft_hook_Map_part_slope_height == NULL);
    printf("Contact_probe_floor: %d cases (%d literal rows); %d stray-byte controls; flawed models rejected:", ncases, nlit, ncontrols);
    for (i = F_FLAG_INV; i < F_NFLAW; i++) {
        printf(" %d", rejected[i]);
    }
    printf("\n");
    for (i = F_FLAG_INV; i < F_NFLAW; i++) {
        if (rejected[i] == 0) {
            fprintf(stderr, "Contact_probe_floor: the flawed model \"%s\" was never rejected\n", FLAW_NAME[i]);
        }
        FT_CHECK(rejected[i] > 0);
    }
    FT_CHECK(n_f0 > 500 && n_f1 > 500 && n_empty > 50 && n_ret0 > 500 && n_ret1 > 500 && n_multi > 300 && n_ent3 > 200 && n_high > 20 && n_cut > 1000);
    memcpy(ps1ram, keep_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, keep_scr, PS1_SCRATCH_SIZE);
    memcpy(ps1ram + TAB, keep_tab, sizeof(keep_tab));
    pc_r4_install(NULL);
}
