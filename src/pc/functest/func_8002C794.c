/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived record offsets, grid cells, tile bits and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `func_8002C794` (src/main/game_8001F23C.c): queues one 12-byte record at D_800ACE00[n] (n = the word D_800987D8, below 0x40)
 * for the drawing pass, from an actor record. Stage rung of `build/pc/fncov/default.json` (the stop after func_8004B414). The whole callee chain runs for real:
 * func_80048E6C (the height probe's wrapper) with func_80048EA4, func_8004B3C0, func_8002FE74, func_8004B1E0, func_80048CEC, func_80048BEC, the box tests
 * func_8004E304/E490/E750 through the table D_8008AA24 and func_8004A060 (all C; no asm function is reached). The expectation comes from the original asm, read
 * instruction by instruction (func_8002C794.s of the matching build's split), A the actor record (a byte pointer), n the word at D_800987D8, Q = D_800ACE00 + n * 12:
 *
 *   - n >= 0x40 (unsigned): nothing is touched (no store, not the count, not the scratchpad);
 *   - else halfword Q+0 = the halfword A+0x14; h = (the signed byte A+0x76 is nonzero) ? the signed halfword A+0x16 (the probe is not called)
 *     : func_80048E6C(A); halfword Q+2 = h; halfword Q+4 = the halfword A+0x18; halfword Q+8 = arg1 | (arg3 << 14); halfword Q+6 = ((the halfword A+0x56 - the
 *     halfword A+0x116) & 0xFFF) | ((arg2 >> 6, arithmetic) << 12); the word D_800987D8 = n + 1 (read again after the call); halfword Q+0xA = h - the halfword A+0x16
 *     (unsigned halfword); every halfword stored is the low 16 bits.
 *
 * Two independent expectations: (1) the truth table `fixtures` (predetermined rows: literal records, the cell of a negative tile, a vector, counts, arguments; the
 * six halfwords and the count written from the description above and the probe's documented results: no cell 0x7FFF + the offset at S+0x12E, a negative tile
 * 0x8300 -0x181, not from the model or the C); (2) `model()`, the asm's code above over the record's bytes after a real run of the callee chain (the callee state is
 * saved, the inputs restored, then the C runs on the same input), compared on the whole queue (slots 0..0x40 and a margin), the count, the record window and the
 * scratchpad window 0x30..0x13F, the grid area and the vector; for every fixture row the model must equal the literal row, and the C too. Random cases (seeded):
 * random records, tile grids with heights and box lists (every sub-part kind reaches func_8004A060), the byte +0x76 zero or not, a vector or none, random
 * arguments (negative ones too), counts below, at and above the limit. Named paths are counted and asserted.
 * Hand mutations of the C under test that this test fails are listed in the commit that added it. */
#include "functest.h"
#include "trigscene.h"

#include "psyq/libgte.h"
#include "r4.h"

#include <stdio.h>
#include <string.h>

void func_8002C794(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
s32 func_80048E6C(u8 *arg0);
s32 func_8004E304(s16 *box, s32 arg1);
s32 func_8004E490(s16 *box, s32 arg1);
s32 func_8004E750(s16 *box, s32 arg1);

#define SP_LO 0x30u
#define SP_LEN 0x110u
#define REC 0x00124000u
#define REC_LEN 0x200u
#define VEC 0x00125000u
#define QUEUE 0x000ACE00u  /* D_800ACE00: 0x40 records of 12 bytes */
#define QCOUNT 0x000987D8u /* D_800987D8 */
#define QLEN 0x340u        /* the queue and a margin behind it */
#define ORG 62

static int spy_trap;

static s32 bt_trap(s16 *box, s32 type) {
    (void)box;
    (void)type;
    spy_trap++;
    return 0;
}

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))func_8004E304},
    {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))func_8004E490},
    {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))func_8004E750},
    {PS1_KSEG0_BASE + 0x4EA10u, (void (*)(void))bt_trap},
};
static const char *const r4_n[] = {"func_8004E304", "func_8004E490", "func_8004E750", "bt_trap"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 4, NULL, 0};

static void set_table(TsScene *s) {
    int i;

    s->table[0] = PS1_FN_ADDR(func_8004E304);
    s->table[1] = PS1_FN_ADDR(func_8004E490);
    s->table[2] = PS1_FN_ADDR(func_8004E750);
    for (i = 3; i < 8; i++)
        s->table[i] = PS1_FN_ADDR(bt_trap);
}

static u32 rng_state = 0x2C794u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

static u32 rd32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static u32 rd16u(const u8 *p) {
    u16 v;

    memcpy(&v, p, 2);
    return v;
}
static s32 rd16s(const u8 *p) {
    s16 v;

    memcpy(&v, p, 2);
    return v;
}
static void wr16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static void wr32(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}

typedef struct {
    u8 q[QLEN];
    u32 count;
    int skipped, direct, probed, neg_a2, hi_a1, a3;
} Exp;

/* the asm's code: the queue bytes q (in/out) and the count, the actor record `a`, the probe's result h when the byte +0x76 is zero (the real call, made by the caller) */
static void apply(Exp *e, const u8 *a, s32 arg1, s32 arg2, s32 arg3, s32 probe) {
    u32 n = e->count;
    u8 *q;
    s32 h;

    if (n >= 0x40) {
        e->skipped++;
        return;
    }
    q = e->q + n * 12;
    wr16(q, 0, rd16u(a + 0x14));
    if ((s8)a[0x76] != 0) {
        h = rd16s(a + 0x16);
        e->direct++;
    } else {
        h = probe;
        e->probed++;
    }
    wr16(q, 2, (u32)h);
    wr16(q, 4, rd16u(a + 0x18));
    wr16(q, 8, (u32)arg1 | ((u32)arg3 << 14));
    wr16(q, 6, ((rd16u(a + 0x56) - rd16u(a + 0x116)) & 0xFFFu) | (u32)((arg2 >> 6) << 12));
    e->count = n + 1;
    wr16(q, 0xA, (u32)h - rd16u(a + 0x16));
    e->neg_a2 += arg2 < 0;
    e->hi_a1 += (arg1 & ~0x3FFF) != 0;
    e->a3 += arg3 != 0;
}

typedef struct {
    s32 a1, a2, a3;
    u32 n;
} Args;

typedef struct {
    const char *name;
    u8 b1, b76;
    s16 pos[4]; /* A+0x14: x, y, z, and the halfword at +0x1A */
    u16 w56, w116;
    int vec;
    u32 vecw[3];
    s16 tile; /* the cell 34 (the point x = 0, z = 0) */
    Args a;
    int wrote;
    u16 e[6]; /* the halfwords Q+0, 2, 4, 6, 8, 0xA */
} Fx;

#define BASE(i) ((u8)((i) * 7 + 3))

static const Fx fixtures[] = {
    {.name = "no cell, no vector, +0x76 = 0: the probe's 0x7FFF", .b1 = 0x40, .b76 = 0, .pos = {0x100, 0x40, 0x200, 0}, .w56 = 0x1234, .w116 = 0x0111,
     .a = {0x32, 0x3C0, 2, 5}, .wrote = 1, .e = {0x100, 0x7FFF, 0x200, 0xF123, 0x8032, 0x7FBF}},
    {.name = "cell 34 with the tile 0x8300: the probe's -0x181; a1 above 16 bits, a2 negative, A+0x56 below A+0x116", .b1 = 0x40, .b76 = 0, .pos = {0, 0x20, 0, 0x1234},
     .w56 = 0x0010, .w116 = 0x0020, .tile = (s16)0x8300, .a = {0x12345, -0x40, 0, 7}, .wrote = 1, .e = {0, 0xFE7F, 0, 0xFFF0, 0x2345, 0xFE5F}},
    {.name = "no cell, the vector's z word 0x00100010: the probe's 0x7FFF + 0x10; a3 = 3 fills bits 14, 15", .b1 = 0x40, .b76 = 0, .pos = {0x100, 0x40, 0x200, 0},
     .w56 = 0xFFFF, .w116 = 0x0001, .vec = 1, .vecw = {0x11111111u, 0x22222222u, 0x00100010u}, .a = {0x3FFF, 0x3F, 3, 0}, .wrote = 1,
     .e = {0x100, 0x800F, 0x200, 0x0FFE, 0xFFFF, 0x7FCF}},
    {.name = "+0x76 = 1: no probe, the height is the signed halfword +0x16 (-0x80); the tile is not consulted", .b1 = 0x40, .b76 = 1, .pos = {0, (s16)0xFF80, 0, 0},
     .w56 = 0x0ABC, .w116 = 0x0ABC, .tile = (s16)0x8300, .a = {0, 0x40, 0, 1}, .wrote = 1, .e = {0, 0xFF80, 0, 0x1000, 0, 0}},
    {.name = "+0x76 = 0xFF (nonzero as a signed byte): height 0x7FFF, the difference 0", .b1 = 0x40, .b76 = 0xFF, .pos = {0x10, 0x7FFF, 0x20, 0},
     .w56 = 0x0001, .w116 = 0x0002, .a = {0x1F, 0x100, 1, 2}, .wrote = 1, .e = {0x10, 0x7FFF, 0x20, 0x4FFF, 0x401F, 0}},
    {.name = "+0x76 = 0x80 (the other end of the signed byte)", .b1 = 0x00, .b76 = 0x80, .pos = {0, 5, 0, 0}, .w56 = 0, .w116 = 0, .a = {0, 0, 0, 3}, .wrote = 1,
     .e = {0, 5, 0, 0, 0, 0}},
    {.name = "n = 0: the first slot", .b1 = 0x40, .b76 = 0, .pos = {0x100, 0x40, 0x200, 0}, .w56 = 0x1234, .w116 = 0x0111, .a = {0x32, 0x3C0, 2, 0}, .wrote = 1,
     .e = {0x100, 0x7FFF, 0x200, 0xF123, 0x8032, 0x7FBF}},
    {.name = "n = 0x3F: the last slot (count 0x40)", .b1 = 0x40, .b76 = 0, .pos = {0x100, 0x40, 0x200, 0}, .w56 = 0x1234, .w116 = 0x0111, .a = {0x32, 0x3C0, 2, 0x3F},
     .wrote = 1, .e = {0x100, 0x7FFF, 0x200, 0xF123, 0x8032, 0x7FBF}},
    {.name = "n = 0x40: nothing", .b1 = 0x40, .b76 = 0, .pos = {0x100, 0x40, 0x200, 0}, .w56 = 0x1234, .w116 = 0x0111, .a = {0x32, 0x3C0, 2, 0x40}, .wrote = 0},
    {.name = "n = 0x41: nothing", .b1 = 0x40, .b76 = 1, .pos = {0x100, 0x40, 0x200, 0}, .w56 = 0x1234, .w116 = 0x0111, .a = {0x32, 0x3C0, 2, 0x41}, .wrote = 0},
    {.name = "n = 0x80000000: nothing (the compare is unsigned)", .b1 = 0x40, .b76 = 0, .pos = {0x100, 0x40, 0x200, 0}, .w56 = 0x1234, .w116 = 0x0111,
     .a = {0x32, 0x3C0, 2, (1u << 31)}, .wrote = 0},
    {.name = "n = 0xFFFFFFFF: nothing", .b1 = 0x40, .b76 = 1, .pos = {0x100, 0x40, 0x200, 0}, .w56 = 0x1234, .w116 = 0x0111, .a = {0x32, 0x3C0, 2, 0xFFFFFFFFu},
     .wrote = 0},
};

typedef struct {
    u32 n_cases, n_skipped, n_direct, n_probed, n_neg_a2, n_hi_a1, n_a3, n_vec, n_edge;
} Counts;
static Counts ct;
static unsigned fx_fail;

static void fill_scratch(void) {
    u32 k;

    for (k = SP_LO; k < SP_LO + SP_LEN; k++)
        g_scratch[k] = (u8)rng();
}

static const char *diff_bytes(const char *what, const u8 *a, const u8 *b, u32 lo, u32 len) {
    static char buf[64];
    u32 k;

    for (k = lo; k < lo + len; k++)
        if (a[k] != b[k]) {
            snprintf(buf, sizeof(buf), "%s 0x%X (0x%02X vs 0x%02X)", what, k, a[k], b[k]);
            return buf;
        }
    return NULL;
}

/* runs the model (the real callee chain with the asm's arguments, then the asm's own code) and the C on the same input; compares them (and the row `fx`) */
static void run_one(const Fx *fx, const Args *ar, const char *what) {
    static Exp e;
    static u8 area_before[TS_AREA_LEN], vec_before[16];
    u8 rec0[REC_LEN], sc0[0x200], q0[QLEN];
    u32 count0;
    const char *d;
    int ok;
    s32 probe = 0;

    memcpy(rec0, ps1ram + REC, REC_LEN);
    memset(sc0, 0, sizeof(sc0));
    memcpy(sc0 + SP_LO, g_scratch + SP_LO, SP_LEN);
    memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(vec_before, ps1ram + VEC, 16);
    memcpy(q0, ps1ram + QUEUE, QLEN);
    count0 = rd32(ps1ram + QCOUNT);
    /* the model: the callee chain as the asm calls it (the probe only when the byte +0x76 is zero and the count is below the limit) */
    memset(&e, 0, sizeof(e));
    spy_trap = 0;
    memcpy(e.q, q0, QLEN);
    e.count = count0;
    if (count0 < 0x40 && (s8)rec0[0x76] == 0)
        probe = func_80048E6C(ps1ram + REC);
    {
        static u8 sc_model[0x200];

        memset(sc_model, 0, sizeof(sc_model));
        memcpy(sc_model + SP_LO, g_scratch + SP_LO, SP_LEN);
        apply(&e, rec0, ar->a1, ar->a2, ar->a3, probe);
        /* the C on the same input */
        memcpy(g_scratch + SP_LO, sc0 + SP_LO, SP_LEN);
        memcpy(ps1ram + REC, rec0, REC_LEN);
        memcpy(ps1ram + QUEUE, q0, QLEN);
        wr32(ps1ram, QCOUNT, count0);
        spy_trap = 0;
        func_8002C794(ps1ram + REC, ar->a1, ar->a2, ar->a3);
        d = diff_bytes("queue byte", ps1ram + QUEUE, e.q, 0, QLEN);
        if (d == NULL)
            d = diff_bytes("record byte", ps1ram + REC, rec0, 0, REC_LEN);
        if (d == NULL)
            d = diff_bytes("scratchpad", g_scratch, sc_model, SP_LO, SP_LEN);
        ok = d == NULL && rd32(ps1ram + QCOUNT) == e.count;
        if (!ok)
            fprintf(stderr, "func_8002C794 %s: count 0x%X model 0x%X; %s differs\n", what, rd32(ps1ram + QCOUNT), e.count, d != NULL ? d : "nothing");
        FT_CHECK(ok);
        FT_CHECK(memcmp(ps1ram + TS_AREA, area_before, TS_AREA_LEN) == 0);
        FT_CHECK(memcmp(ps1ram + VEC, vec_before, 16) == 0);
    }
    if (fx != NULL) {
        static u8 want[QLEN];
        u32 j, slot = fx->a.n;

        memcpy(want, q0, QLEN);
        if (fx->wrote)
            for (j = 0; j < 6; j++)
                wr16(want + slot * 12, 2 * j, fx->e[j]);
        d = diff_bytes("queue byte", e.q, want, 0, QLEN);
        ok = d == NULL && e.count == count0 + (u32)(fx->wrote != 0);
        if (!ok) {
            fprintf(stderr, "func_8002C794 fixture \"%s\": the asm model disagrees with the row: count 0x%X want 0x%X; %s differs\n", what, e.count,
                    count0 + (u32)(fx->wrote != 0), d != NULL ? d : "nothing");
            fx_fail++;
        }
        FT_CHECK(ok);
        d = diff_bytes("queue byte", ps1ram + QUEUE, want, 0, QLEN);
        ok = d == NULL && rd32(ps1ram + QCOUNT) == count0 + (u32)(fx->wrote != 0);
        if (!ok) {
            fprintf(stderr, "func_8002C794 fixture \"%s\": count 0x%X want 0x%X; %s differs\n", what, rd32(ps1ram + QCOUNT), count0 + (u32)(fx->wrote != 0),
                    d != NULL ? d : "nothing");
            fx_fail++;
        }
        FT_CHECK(ok);
    } else {
        ct.n_cases++;
        ct.n_skipped += e.skipped;
        ct.n_direct += e.direct;
        ct.n_probed += e.probed;
        ct.n_neg_a2 += e.neg_a2;
        ct.n_hi_a1 += e.hi_a1;
        ct.n_a3 += e.a3;
        ct.n_vec += rd32(rec0 + 0x78) != 0 && e.probed;
        ct.n_edge += count0 == 0x3F || count0 == 0x40 || count0 == 0;
    }
}

static void put_rec(const u8 *base, u8 b1, u8 b76, const s16 *pos, u32 w56, u32 w116, u32 vecaddr) {
    memcpy(ps1ram + REC, base, REC_LEN);
    ps1ram[REC + 1] = b1;
    ps1ram[REC + 0x76] = b76;
    memcpy(ps1ram + REC + 0x14, pos, 8);
    wr16(ps1ram + REC, 0x56, w56);
    wr16(ps1ram + REC, 0x116, w116);
    wr32(ps1ram + REC, 0x78, vecaddr);
}

static void fill_queue(u32 n) {
    u32 k;

    for (k = 0; k < QLEN; k++)
        ps1ram[QUEUE + k] = (u8)(0x5A ^ (k * 13));
    wr32(ps1ram, QCOUNT, n);
}

static void fx_run(const Fx *x) {
    static TsScene s;
    static u8 base[REC_LEN];
    u32 i;

    memset(&s, 0, sizeof(s));
    s.orgx = ORG;
    s.orgz = ORG;
    s.tile[34] = x->tile;
    set_table(&s);
    for (i = 0; i < REC_LEN; i++)
        base[i] = BASE(i);
    memset(g_scratch + SP_LO, 0xA6, SP_LEN);
    ts_write(&s);
    if (x->vec) {
        for (i = 0; i < 3; i++)
            wr32(ps1ram + VEC, 4 * i, x->vecw[i]);
    }
    put_rec(base, x->b1, x->b76, x->pos, x->w56, x->w116, x->vec ? PS1_KSEG0_BASE + VEC : 0);
    fill_queue(x->a.n);
    run_one(x, &x->a, x->name);
}

static void gen_case(TsScene *s, u8 *b1, u8 *b76, s16 *pos, int *vec, u32 *vecw, Args *ar, int mode) {
    static const s16 xs[] = {0x0900, 0x0A80, 0x0B00, 0x0C00, 0x0D00, 0x0E80, 0x0F00};
    int i, r, b, j;
    s32 px, pz;

    memset(s, 0, sizeof(*s));
    px = mode ? rnd(-0x800, 0x3000) : xs[rng() % 7] + (s32)(rng() % 64);
    pz = mode ? rnd(-0x800, 0x3000) : xs[rng() % 7] + (s32)(rng() % 64);
    s->orgx = (u8)(61 + (int)(rng() % 3));
    s->orgz = (u8)(61 + (int)(rng() % 3));
    pos[0] = (s16)px;
    pos[1] = (s16)rnd(-0x1000, 0x200);
    pos[2] = (s16)pz;
    pos[3] = (s16)rng();
    *b1 = (u8)(rng() % 2 ? rnd(0, 0xF) : rnd(0x10, 0xFF));
    *b76 = (u8)(rng() % 3 == 0 ? (rng() % 2 ? 0xFF : (rng() % 2 ? 0x80 : 1 + (int)(rng() % 0x7F))) : 0);
    *vec = rng() % 2;
    {
        s32 lo = rng() % 3 ? rnd(-0x30, 0x30) : rnd(-0x500, 0x500), hi = rng() % 3 ? rnd(-0x30, 0x30) : rnd(-0x500, 0x500);

        vecw[0] = rng();
        vecw[1] = rng();
        vecw[2] = (u32)(u16)lo | ((u32)(u16)hi << 16);
    }
    switch (rng() % 8) {
    case 0: ar->n = 0; break;
    case 1: ar->n = 0x3F; break;
    case 2: ar->n = 0x40; break;
    case 3: ar->n = rng() % 2 ? 0x41 + rng() % 0x100 : rng(); break;
    default: ar->n = rng() % 0x40; break;
    }
    ar->a1 = rng() % 4 ? (s32)(rng() % 0x4000) : (s32)rng();
    ar->a2 = rng() % 3 ? rnd(-0x2000, 0x2000) : (s32)rng();
    ar->a3 = rng() % 3 ? rnd(0, 3) : rnd(-4, 5);
    for (i = 0; i < TS_W * TS_H; i++) {
        u32 t = rng() % 20;

        s->tile[i] = t < 4 ? 0 : t < 10 ? (s16)(0x8000 | (rng() & 0x7FFF)) : (s16)(1 + (int)(rng() % 2));
    }
    for (r = 1; r <= 2; r++) {
        TsRec *q = &s->rec[r];
        TsList *l = &q->l8;

        q->org[0] = (u16)rnd(-200, 200);
        q->org[1] = (u16)rnd(-200, 200);
        q->org[2] = (u16)rnd(-200, 200);
        q->flags = 0;
        q->hi = 0x80;
        l->nbox = (int)(rng() % 3);
        for (b = 0; b < l->nbox; b++) {
            TsBox *x = &l->box[b];

            x->x0 = (u16)(px - (s16)q->org[0] + rnd(-5, -1));
            x->x1 = (u16)(px - (s16)q->org[0] + rnd(1, 5));
            x->z0 = (u16)(pz - (s16)q->org[2] + rnd(-5, -1));
            x->z1 = (u16)(pz - (s16)q->org[2] + rnd(1, 5)); /* a box of nonzero extent: func_8004E750 divides by it */
            x->cnt = 1 + (int)(rng() % 2);
            for (j = 0; j < TS_MAXPART; j++) {
                x->part[j].y0 = (u16)rnd(-50, 50);
                x->part[j].y1 = (u16)rnd(-50, 50);
                x->part[j].param = (u16)rng();
                if (j == 0)
                    x->part[j].type = rng() % 5 == 0 ? (u16)(0x100 + rng() % 0x300) : (u16)((rng() % 3) * 16 + rng() % 16);
                else
                    x->part[j].type = (u16)rng();
            }
        }
    }
    set_table(s);
}

static void run_case(int mode) {
    static TsScene s;
    static u8 base[REC_LEN];
    u8 b1, b76;
    s16 pos[4];
    int vec;
    u32 vecw[3], i;
    Args ar;
    char what[32];

    gen_case(&s, &b1, &b76, pos, &vec, vecw, &ar, mode);
    fill_scratch();
    ts_write(&s);
    for (i = 0; i < REC_LEN; i++)
        base[i] = (u8)rng();
    if (vec)
        for (i = 0; i < 3; i++)
            wr32(ps1ram + VEC, 4 * i, vecw[i]);
    put_rec(base, b1, b76, pos, rng(), rng(), vec ? PS1_KSEG0_BASE + VEC : 0);
    fill_queue(ar.n);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, &ar, what);
}

void functest_func_8002C794(void) {
    int i;
    u32 old_table[8];
    u8 old_sc[SP_LEN], old_area[TS_AREA_LEN], old_rec[REC_LEN], old_vec[16], old_q[QLEN];
    u32 old_count;

    pc_r4_install(&r4_t);
    memcpy(old_table, D_8008AA24, sizeof(old_table));
    memcpy(old_sc, g_scratch + SP_LO, SP_LEN);
    memcpy(old_area, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(old_rec, ps1ram + REC, REC_LEN);
    memcpy(old_vec, ps1ram + VEC, 16);
    memcpy(old_q, ps1ram + QUEUE, QLEN);
    old_count = rd32(ps1ram + QCOUNT);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    for (i = 0; i < 3000; i++)
        run_case(0);
    for (i = 0; i < 1500; i++)
        run_case(1);
    FT_CHECK(ct.n_skipped > 300 && ct.n_direct > 300 && ct.n_probed > 1500 && ct.n_vec > 500);
    FT_CHECK(ct.n_neg_a2 > 500 && ct.n_hi_a1 > 100 && ct.n_a3 > 500 && ct.n_edge > 500);
    memcpy(D_8008AA24, old_table, sizeof(old_table));
    memcpy(g_scratch + SP_LO, old_sc, SP_LEN);
    memcpy(ps1ram + TS_AREA, old_area, TS_AREA_LEN);
    memcpy(ps1ram + REC, old_rec, REC_LEN);
    memcpy(ps1ram + VEC, old_vec, 16);
    memcpy(ps1ram + QUEUE, old_q, QLEN);
    wr32(ps1ram, QCOUNT, old_count);
    pc_r4_install(NULL);
}
