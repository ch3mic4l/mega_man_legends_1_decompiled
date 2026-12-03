/* Equivalence test of `Actor_pose_build` (MATCHING since m7-lane6big1, FUNCTIONAL before) (src/main/actor_anim.c): poses an actor record's fifteen bones from the two frames
 * Actor_anim_decode_frames unpacked into the scratchpad. The expectation comes from the original asm of the function and of its callees Actor_bone_pose_build,
 * Actor_pose_stack_push and Actor_pose_stack_pop (their .s files in the matching build's split), read instruction by instruction:
 *
 *   - Actor_pose_stack_reset sets the matrix stack's top word to the address of Actor_pose_stack_base; the matrix at scratchpad 0xC0 gets its translation (+0x14,
 *     +0x16, +0x18 of the record, halfwords, shifted left by the byte at scratchpad 0x74) and RotMatrix of {0, yaw, 0} with yaw = halfword +0x56
 *     minus halfword +0x116 (a 16-bit subtraction); the matrix is copied to the record's +0x1A8; the bone table's address is the word at
 *     0x800DD600;
 *   - a push (Actor_pose_stack_push) stores the 32-byte matrix 0x20 below the top and lowers the top; a pop (Actor_pose_stack_pop) loads it back and raises it;
 *   - a bone (Actor_bone_pose_build record, n, rot, pos): the position (three halfwords, each shifted left by the shift byte and cut to 16 bits) goes
 *     through ApplyMatrix with the scratchpad matrix, RotMatrix(rot) is multiplied into the scratchpad matrix (MulMatrix) and the vector added to its
 *     translation; the record gets halfwords (matrix translation + 7 * (own position <<shift, +0x14.. of the record) + 4) >> 3 at +0x3A8 + 8n (the
 *     three coordinates), the scratchpad matrix at +0x1C8 + 0x20n, then ScaleMatrix of that copy by the word Actor_pose_scale << shift in all three;
 *   - the call sequence: push; bone 0 (rot at 0x128, pos at 0x120); bone 8 (rot 0x168, table +0x40); push; bones 9, 10, 11 (rot 0x170, 0x178, 0x180,
 *     table +0x48, +0x50, +0x58); pop; bones 12, 13, 14 (rot 0x188, 0x190, 0x198, table +0x60, +0x68, +0x70); pop; then by the halfword +0x106
 *     (1: p0 = p3 = 0x1A0, p4 = 0x120; 2: p0 = p4 = 0x1A0, p3 = 0x120; 3: all three 0x1A0; anything else: all three 0x120): bone 0 (rot p0 + 8,
 *     pos 0x120); push; bone 1 (rot = the vector at p0 + 0x10 with its y halfword plus 5 * the halfword +0xB4; table +0x08); the vector {0, -0x96,
 *     0} through ApplyMatrix, the record's halfwords +0x420, +0x422, +0x424 = the matrix translation + that vector; pop; push; bones 2, 3, 4 (rot
 *     p3 + 0x18, +0x20, +0x28; table +0x10, +0x18, +0x20); pop; push; bones 5, 6, 7 (rot p4 + 0x30, +0x38, +0x40; table +0x28, +0x30, +0x38); pop.
 *
 * Two independent expectations per call: (1) the sequence as straight code on a shadow image (matrix, stack, record), the mode through a table;
 * (2) the same bones through one loop over a call list (bone, rotation address, table offset, push/pop marks) built from the list above. Both use
 * the libgte HLE for RotMatrix, ApplyMatrix, MulMatrix and ScaleMatrix (checked against Redux by `make pc-gtemat`), neither calls the C. Compared:
 * the record (0x430 bytes), the scratchpad 0xC0..0x200, the 0x60 bytes below the stack base and the top word. The data is synthetic, in `ps1ram`
 * and the scratchpad: the sine table filled from the formula, random record, random frames (any angle), a random bone table, shift bytes 0..4, scales including 0 and negative. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Actor_pose_build(void *rec);

extern s16 D_80092348[1025]; /* libgte's quarter-wave table: RotMatrix reads it, and it is zero in the test's RAM until filled */
extern s32 Actor_pose_scale;
extern u32 Actor_pose_stack_top;
extern u8 Actor_pose_stack_base[];

#define REC_OFF 0x00144000u /* an arbitrary record, 0x430 bytes used */
#define REC_SZ 0x430u
#define TAB_OFF 0x00145000u /* an arbitrary bone table of 0x80 bytes */
#define TAB_SZ 0x80u
#define SC_LO 0x0C0u
#define SC_HI 0x200u
#define STK 0x60u /* the stack bytes below its base compared */

static u32 rng_state = 0x325D4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 pose_get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void pose_put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void pose_put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}
static s32 get16s(const u8 *p) {
    s16 h;
    memcpy(&h, p, 2);
    return h;
}
static u32 get16u(const u8 *p) {
    u16 h;
    memcpy(&h, p, 2);
    return h;
}

/* the shadow image: the scratchpad's matrix, the stack and the record */
typedef struct {
    MATRIX m;
    u8 stack[STK]; /* the bytes below the base; the entry of depth d is at stack + STK - 0x20 * d */
    u32 depth;
    u8 rec[REC_SZ];
    u8 sc[SC_HI]; /* the scratchpad: the frames and the shift byte are only read, the matrix is kept in `m` */
    s32 scale;
    u8 tab[TAB_SZ];
} Shadow;

static void push(Shadow *s) {
    s->depth++;
    memcpy(s->stack + STK - 0x20 * s->depth, &s->m, 0x20);
}
static void pop(Shadow *s) {
    memcpy(&s->m, s->stack + STK - 0x20 * s->depth, 0x20);
    s->depth--;
}

/* a bone: `rot` and `pos` point at vectors of halfwords */
static void bone(Shadow *s, unsigned n, const u8 *rot, const u8 *pos) {
    unsigned sh = s->sc[0x74];
    SVECTOR p, r;
    VECTOR t, sc;
    MATRIX *copy;
    unsigned i;

    /* PS1-layout: the bone vector's halfwords +0, +2, +4 */
    p.vx = (s16)(get16s(pos + 0) << sh);
    p.vy = (s16)(get16s(pos + 2) << sh);
    p.vz = (s16)(get16s(pos + 4) << sh);
    ApplyMatrix(&s->m, &p, &t);
    memset(&r, 0, sizeof(r));
    memcpy(&r, rot, 6);
    {
        MATRIX m;
        RotMatrix(&r, &m);
        MulMatrix(&s->m, &m);
    }
    s->m.t[0] += t.vx;
    s->m.t[1] += t.vy;
    s->m.t[2] += t.vz;
    for (i = 0; i < 3; i++) {
        s32 q = (s16)(get16s(s->rec + 0x14 + 2 * i) << sh);
        pose_put16(s->rec + 0x3A8 + 8 * n + 2 * i, (u32)((s32)((u32)s->m.t[i] + (u32)q * 7u + 4u) >> 3));
    }
    copy = (MATRIX *)(s->rec + 0x1C8 + 0x20 * n);
    memcpy(copy, &s->m, 0x20);
    sc.vx = sc.vy = sc.vz = (s32)((u32)s->scale << sh);
    ScaleMatrix(copy, &sc);
}

static void start(Shadow *s) {
    unsigned i, sh = s->sc[0x74];
    SVECTOR r;

    for (i = 0; i < 3; i++)
        s->m.t[i] = (s32)((u32)get16s(s->rec + 0x14 + 2 * i) << sh);
    r.vx = 0;
    r.vy = (s16)(get16u(s->rec + 0x56) - get16u(s->rec + 0x116));
    r.vz = 0;
    RotMatrix(&r, &s->m);
    memcpy(s->rec + 0x1A8, &s->m, 0x20);
}

/* the rotation-and-point step of bone 1 and the vector {0, -0x96, 0} */
static void bone1(Shadow *s, const u8 *p0, const u8 *tab) {
    u8 rot[8];
    SVECTOR v;
    VECTOR o;

    /* PS1-layout: the frame's vector +0x10 (bone 1), the record's turn +0xB4 */
    memcpy(rot, p0 + 0x10, 8);
    pose_put16(rot + 2, get16u(rot + 2) + (u32)(get16s(s->rec + 0xB4) * 5));
    bone(s, 1, rot, tab + 8);
    v.vx = 0;
    v.vy = -0x96;
    v.vz = 0;
    ApplyMatrix(&s->m, &v, &o);
    pose_put16(s->rec + 0x420, (u32)s->m.t[0] + (u32)o.vx);
    pose_put16(s->rec + 0x422, (u32)s->m.t[1] + (u32)o.vy);
    pose_put16(s->rec + 0x424, (u32)s->m.t[2] + (u32)o.vz);
}

/* (1) the sequence as straight code */
static void model_a(Shadow *s) {
    const u8 *sc = s->sc, *tab = s->tab;
    unsigned mode = get16u(s->rec + 0x106);
    unsigned p0, p3, p4;

    /* PS1-layout: scratchpad offsets of the frame's 8-byte vectors (0x120..0x198) and of the bone-vector table */
    start(s);
    push(s);
    bone(s, 0, sc + 0x128, sc + 0x120);
    bone(s, 8, sc + 0x168, tab + 0x40);
    push(s);
    bone(s, 9, sc + 0x170, tab + 0x48);
    bone(s, 10, sc + 0x178, tab + 0x50);
    bone(s, 11, sc + 0x180, tab + 0x58);
    pop(s);
    bone(s, 12, sc + 0x188, tab + 0x60);
    bone(s, 13, sc + 0x190, tab + 0x68);
    bone(s, 14, sc + 0x198, tab + 0x70);
    pop(s);
    if (mode == 1) {
        p0 = p3 = 0x1A0;
        p4 = 0x120;
    } else if (mode == 2) {
        p0 = p4 = 0x1A0;
        p3 = 0x120;
    } else if (mode == 3) {
        p0 = p3 = p4 = 0x1A0;
    } else {
        p0 = p3 = p4 = 0x120;
    }
    /* PS1-layout: scratchpad offsets of the frames' 8-byte vectors and of the bone-vector table */
    bone(s, 0, sc + p0 + 8, sc + 0x120);
    push(s);
    bone1(s, sc + p0, tab);
    pop(s);
    push(s);
    bone(s, 2, sc + p3 + 0x18, tab + 0x10);
    bone(s, 3, sc + p3 + 0x20, tab + 0x18);
    bone(s, 4, sc + p3 + 0x28, tab + 0x20);
    pop(s);
    push(s);
    bone(s, 5, sc + p4 + 0x30, tab + 0x28);
    bone(s, 6, sc + p4 + 0x38, tab + 0x30);
    bone(s, 7, sc + p4 + 0x40, tab + 0x38);
    pop(s);
}

/* (2) the same as a list: op 0 push, 1 pop, 2 bone, 3 bone 1 with the point; `rotbase` 0 = absolute scratchpad offset, 1/2/3 = p0/p3/p4 plus
 * the offset; `pos` the table offset, or 0xFFFF for the vector at 0x120 */
typedef struct {
    u8 op, bone, rotbase;
    u16 rot, pos;
} Step;

static const Step steps[] = {
    {0, 0, 0, 0, 0},         {2, 0, 0, 0x128, 0xFFFF}, {2, 8, 0, 0x168, 0x40}, {0, 0, 0, 0, 0},         {2, 9, 0, 0x170, 0x48},
    {2, 10, 0, 0x178, 0x50}, {2, 11, 0, 0x180, 0x58},  {1, 0, 0, 0, 0},        {2, 12, 0, 0x188, 0x60}, {2, 13, 0, 0x190, 0x68},
    {2, 14, 0, 0x198, 0x70}, {1, 0, 0, 0, 0},         {2, 0, 1, 8, 0xFFFF},  {0, 0, 0, 0, 0},         {3, 1, 1, 0, 0x08},
    {1, 0, 0, 0, 0},         {0, 0, 0, 0, 0},         {2, 2, 2, 0x18, 0x10}, {2, 3, 2, 0x20, 0x18},   {2, 4, 2, 0x28, 0x20},
    {1, 0, 0, 0, 0},         {0, 0, 0, 0, 0},         {2, 5, 3, 0x30, 0x28}, {2, 6, 3, 0x38, 0x30},   {2, 7, 3, 0x40, 0x38},
    {1, 0, 0, 0, 0},
};

static void model_b(Shadow *s) {
    static const u16 P[4][3] = {{0x120, 0x120, 0x120}, {0x1A0, 0x1A0, 0x120}, {0x1A0, 0x120, 0x1A0}, {0x1A0, 0x1A0, 0x1A0}};
    unsigned mode = get16u(s->rec + 0x106);
    const u16 *p = P[mode >= 1 && mode <= 3 ? mode : 0];
    unsigned i;

    start(s);
    for (i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        const Step *st = &steps[i];
        unsigned base = st->rotbase ? p[st->rotbase - 1] : 0;

        if (st->op == 0)
            push(s);
        else if (st->op == 1)
            pop(s);
        else if (st->op == 2)
            bone(s, st->bone, s->sc + base + st->rot, st->pos == 0xFFFF ? s->sc + 0x120 : s->tab + st->pos);
        else
            bone1(s, s->sc + base, s->tab);
    }
}

static void pose_run_case(unsigned mode, unsigned shift, s32 scale) {
    u8 *rec = ps1ram + REC_OFF, *tab = ps1ram + TAB_OFF;
    u8 *word = (u8 *)MEMMAP_PTR(POSE_BONES_PTR);
    u8 *stk = (u8 *)MEMMAP_PTR(PS1_A(Actor_pose_stack_base)) - STK; /* the stack's bytes below its base */
    u8 old_rec[REC_SZ], old_tab[TAB_SZ], old_sc[SC_HI - SC_LO], old_stk[STK];
    u32 old_word = pose_get32(word), old_top = Actor_pose_stack_top;
    s32 old_scale = Actor_pose_scale;
    u8 old_shift = g_scratch[0x74];
    Shadow *a = (Shadow *)malloc(sizeof(Shadow)), *b = (Shadow *)malloc(sizeof(Shadow));
    unsigned i;
    int ok;

    memcpy(old_rec, rec, REC_SZ);
    memcpy(old_tab, tab, TAB_SZ);
    memcpy(old_sc, g_scratch + SC_LO, sizeof(old_sc));
    memcpy(old_stk, stk, STK);

    for (i = 0; i < REC_SZ; i++)
        rec[i] = (u8)rng();
    for (i = 0; i < TAB_SZ; i += 2)
        pose_put16(tab + i, (u32)(rng() % 0x600) - 0x300);
    for (i = SC_LO; i < SC_HI; i++)
        g_scratch[i] = (u8)rng();
    for (i = 0x120; i < 0x1F0; i += 2)
        pose_put16(g_scratch + i, rng() >> 8); /* any angle */
    for (i = 0; i < STK; i++)
        stk[i] = (u8)rng();
    /* PS1-layout: the record's position halfwords +0x14..+0x18, the turn +0xB4 and the mode +0x106 */
    pose_put16(rec + 0x14, (u32)(rng() % 0x400) - 0x200);
    pose_put16(rec + 0x16, (u32)(rng() % 0x400) - 0x200);
    pose_put16(rec + 0x18, (u32)(rng() % 0x400) - 0x200);
    pose_put16(rec + 0xB4, (u32)(rng() % 0x100) - 0x80);
    pose_put16(rec + 0x106, mode); /* PS1-layout */
    pose_put32(word, PS1_KSEG0_BASE + TAB_OFF);
    g_scratch[0x74] = (u8)shift;
    Actor_pose_scale = scale;
    Actor_pose_stack_top = 0xDEADBEEFu; /* the function sets it */

    memset(a, 0, sizeof(*a));
    memcpy(a->rec, rec, REC_SZ);
    memcpy(a->sc, g_scratch, SC_HI);
    memcpy(a->tab, tab, TAB_SZ);
    memcpy(a->stack, stk, STK);
    memcpy(&a->m, g_scratch + 0xC0, 0x20);
    a->scale = scale;
    memcpy(b, a, sizeof(*a));

    Actor_pose_build(rec);

    model_a(a);
    model_b(b);
    memcpy(a->sc + 0xC0, &a->m, 0x20);
    memcpy(b->sc + 0xC0, &b->m, 0x20);

    ok = memcmp(a->rec, rec, REC_SZ) == 0;
    if (!ok)
        for (i = 0; i < REC_SZ; i++)
            if (a->rec[i] != rec[i]) {
                fprintf(stderr, "Actor_pose_build(mode %u, shift %u, scale %d): record +0x%X: got 0x%02X, want 0x%02X\n", mode, shift, scale, i, rec[i], a->rec[i]);
                break;
            }
    FT_CHECK(ok);
    ok = memcmp(a->sc + SC_LO, g_scratch + SC_LO, SC_HI - SC_LO) == 0;
    if (!ok)
        for (i = SC_LO; i < SC_HI; i++)
            if (a->sc[i] != g_scratch[i]) {
                fprintf(stderr, "Actor_pose_build(mode %u, shift %u, scale %d): scratchpad 0x%X: got 0x%02X, want 0x%02X\n", mode, shift, scale, i, g_scratch[i], a->sc[i]);
                break;
            }
    FT_CHECK(ok);
    ok = memcmp(a->stack, stk, STK) == 0;
    if (!ok)
        for (i = 0; i < STK; i++)
            if (a->stack[i] != stk[i]) {
                fprintf(stderr, "Actor_pose_build(mode %u, shift %u, scale %d): stack byte -0x%X: got 0x%02X, want 0x%02X\n", mode, shift, scale, STK - i, stk[i],
                        a->stack[i]);
                break;
            }
    FT_CHECK(ok);
    FT_CHECK(Actor_pose_stack_top == PS1_A(Actor_pose_stack_base)); /* the top is back at the base, after two levels of pushes */
    FT_CHECK(a->depth == 0 && b->depth == 0);
    FT_CHECK(memcmp(a->rec, b->rec, REC_SZ) == 0 && memcmp(a->sc + SC_LO, b->sc + SC_LO, SC_HI - SC_LO) == 0 && memcmp(a->stack, b->stack, STK) == 0); /* the two models agree */
    FT_CHECK(memcmp(tab, a->tab, TAB_SZ) == 0 && pose_get32(word) == PS1_KSEG0_BASE + TAB_OFF); /* the table is only read */

    memcpy(rec, old_rec, REC_SZ);
    memcpy(tab, old_tab, TAB_SZ);
    memcpy(g_scratch + SC_LO, old_sc, sizeof(old_sc));
    memcpy(stk, old_stk, STK);
    pose_put32(word, old_word);
    g_scratch[0x74] = old_shift;
    Actor_pose_scale = old_scale;
    Actor_pose_stack_top = old_top;
    free(a);
    free(b);
}

void functest_Actor_pose_build(void) {
    static const unsigned modes[] = {0, 1, 2, 3, 4, 5, 0x100, 0x102, 0xFFFF};
    static const s32 scales[] = {0x1000, 0, 1, -0x1000, 0x7FFF, 0x1234, -3};
    unsigned m, sh, k;
    s16 old_table[1025];

    memcpy(old_table, D_80092348, sizeof(old_table));
    for (k = 0; k <= 1024; k++)
        D_80092348[k] = (s16)lround(4096.0 * sin((double)k * 2.0 * M_PI / 4096.0));

    /* every mode value (the four named ones and values around them), every shift byte, scales including zero and negative; each with fresh
     * random records, frames and tables */
    for (m = 0; m < sizeof(modes) / sizeof(modes[0]); m++)
        for (sh = 0; sh < 5; sh++)
            for (k = 0; k < 7; k++)
                pose_run_case(modes[m], sh, scales[k]);
    for (k = 0; k < 200; k++)
        pose_run_case(rng() % 5, rng() % 5, (s32)rng() >> (rng() % 24));
    memcpy(D_80092348, old_table, sizeof(old_table));
}
