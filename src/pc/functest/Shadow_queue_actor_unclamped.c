/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived record offsets, grid cells, tile bits and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `Shadow_queue_actor_unclamped` (src/main/game_8002C794.c): queues one 12-byte record at Shadow_queue[n] (n = the word Shadow_queue_count, below 0x40)
 * for the drawing pass, from an actor record. Stage rung of `build/pc/fncov/default.json` (the stop after Contact_move_actor). The whole callee chain runs for real:
 * Record_height_probe (the height probe's wrapper) with Map_probe_floor, Map_set_probe_vector, Pool_class_of_id, Map_cells_around_point, Map_tile_by_index, Map_cell_index, the box tests
 * Map_clip_box/E490/E750 through the table Map_box_tests and Map_part_slope_height (all C; no asm function is reached). The expectation comes from the original asm, read
 * instruction by instruction (Shadow_queue_actor_unclamped.s of the matching build's split), A the actor record (a byte pointer), n the word at Shadow_queue_count, Q = Shadow_queue + n * 12:
 *
 *   - n >= 0x40 (unsigned): nothing is touched (no store, not the count, not the scratchpad);
 *   - else halfword Q+0 = the halfword A+0x14; h = (the signed byte A+0x76 is nonzero) ? the signed halfword A+0x16 (the probe is not called)
 *     : Record_height_probe(A); halfword Q+2 = h; halfword Q+4 = the halfword A+0x18; halfword Q+8 = arg1 | (arg3 << 14); halfword Q+6 = ((the halfword A+0x56 - the
 *     halfword A+0x116) & 0xFFF) | ((arg2 >> 6, arithmetic) << 12); the word Shadow_queue_count = n + 1 (read again after the call); halfword Q+0xA = h - the halfword A+0x16
 *     (unsigned halfword); every halfword stored is the low 16 bits.
 *
 * Two independent expectations: (1) the truth table `fixtures` (predetermined rows: literal records, the cell of a negative tile, a vector, counts, arguments; the
 * six halfwords and the count written from the description above and the probe's documented results: no cell 0x7FFF + the offset at S+0x12E, a negative tile
 * 0x8300 -0x181, not from the model or the C); (2) `model()`, the asm's code above over the record's bytes after a real run of the callee chain (the callee state is
 * saved, the inputs restored, then the C runs on the same input), compared on the whole queue (slots 0..0x40 and a margin), the count, the record window and the
 * scratchpad window 0x30..0x13F, the grid area and the vector; for every fixture row the model must equal the literal row, and the C too. Random cases (seeded):
 * random records, tile grids with heights and box lists (every sub-part kind reaches Map_part_slope_height), the byte +0x76 zero or not, a vector or none, random
 * arguments (negative ones too), counts below, at and above the limit. Named paths are counted and asserted.
 * Hand mutations of the C under test that this test fails are listed in the commit that added it. */
#include "functest.h"
#include "trigscene.h"

#include "psyq/libgte.h"
#include "r4.h"

#include <stdio.h>
#include <string.h>

void Shadow_queue_actor_unclamped(u8 *actor, s32 flags8, s32 div64, s32 top2);
s32 Record_height_probe(u8 *rec);
s32 Map_clip_box(s16 *box, s32 unused_type);
s32 Map_clip_wall_right_top(s16 *box, s32 type);
s32 Map_clip_wall_left_top(s16 *box, s32 type);

#define SP_LO 0x30u
#define SP_LEN 0x110u
#define REC 0x00124000u
#define REC_LEN 0x200u
#define VEC 0x00125000u
#define QUEUE 0x000ACE00u  /* Shadow_queue: 0x40 records of 12 bytes */
#define QCOUNT 0x000987D8u /* Shadow_queue_count */
#define QLEN 0x340u        /* the queue and a margin behind it */
#define ORG 62

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box},
    {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))Map_clip_wall_right_top},
    {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))Map_clip_wall_left_top},
};
static const char *const r4_n[] = {"Map_clip_box", "Map_clip_wall_right_top", "Map_clip_wall_left_top"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 3, NULL, 0};

/* Map_box_tests as the game has it: E304 twice, E490, E750, then the asm box tests (types 0x40..0x7F; not registered, so a scene that reached one would abort) */
static void set_table(TsScene *s) {
    s->table[0] = PS1_FN_ADDR(Map_clip_box);
    s->table[1] = PS1_FN_ADDR(Map_clip_box);
    s->table[2] = PS1_FN_ADDR(Map_clip_wall_right_top);
    s->table[3] = PS1_FN_ADDR(Map_clip_wall_left_top);
    s->table[4] = PS1_KSEG0_BASE + 0x4EA10u;
    s->table[5] = PS1_KSEG0_BASE + 0x4ECD0u;
    s->table[6] = PS1_KSEG0_BASE + 0x4EF90u;
    s->table[7] = PS1_KSEG0_BASE + 0x4F150u;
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

/* every address the function touches, as one image: the queue and its margin, the count word, the actor record at `aoff`, the scratchpad window the probe
 * works in, the grid area and the vector. The windows may overlap (the actor may lie in the queue or on the count): they are saved and restored from one
 * consistent snapshot. */
typedef struct {
    u8 q[QLEN];
    u32 count;
    u8 rec[REC_LEN];
    u8 sc[SP_LEN];
    u8 area[TS_AREA_LEN];
    u8 vec[16];
} Img;

static void img_save(Img *im, u32 aoff) {
    memcpy(im->q, ps1ram + QUEUE, QLEN);
    im->count = rd32(ps1ram + QCOUNT);
    memcpy(im->rec, ps1ram + aoff, REC_LEN);
    memcpy(im->sc, g_scratch + SP_LO, SP_LEN);
    memcpy(im->area, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(im->vec, ps1ram + VEC, 16);
}
static void img_restore(const Img *im, u32 aoff) {
    memcpy(ps1ram + QUEUE, im->q, QLEN);
    wr32(ps1ram, QCOUNT, im->count);
    memcpy(ps1ram + aoff, im->rec, REC_LEN);
    memcpy(g_scratch + SP_LO, im->sc, SP_LEN);
    memcpy(ps1ram + TS_AREA, im->area, TS_AREA_LEN);
    memcpy(ps1ram + VEC, im->vec, 16);
}
static const char *img_diff(const Img *a, const Img *b) {
    static char buf[64];
    const char *d;

    if (a->count != b->count) {
        snprintf(buf, sizeof(buf), "count 0x%X vs 0x%X", a->count, b->count);
        return buf;
    }
    if ((d = diff_bytes("queue byte", a->q, b->q, 0, QLEN)) != NULL || (d = diff_bytes("record byte", a->rec, b->rec, 0, REC_LEN)) != NULL ||
        (d = diff_bytes("scratchpad", a->sc, b->sc, 0, SP_LEN)) != NULL || (d = diff_bytes("grid area", a->area, b->area, 0, TS_AREA_LEN)) != NULL ||
        (d = diff_bytes("vector", a->vec, b->vec, 0, 16)) != NULL)
        return d;
    return NULL;
}

typedef struct {
    int skipped, direct, probed;
} Mc;
static Mc mc;

/* the asm's code, instruction by instruction on ps1ram itself (so every load sees the stores before it, whatever the addresses are): the actor record at
 * `aoff`; the probe is the real callee chain, called where the asm calls it (after the store of Q+0 and the load of the byte +0x76) */
static void model(u32 aoff, s32 arg1, s32 arg2, s32 arg3) {
    u8 *a = ps1ram + aoff;
    u32 n = rd32(ps1ram + QCOUNT), v0, v1, a1r;
    u8 *q;
    s32 h;

    if (n >= 0x40) {
        mc.skipped++;
        return;
    }
    q = ps1ram + QUEUE + n * 12;
    v1 = rd16u(a + 0x14); /* PS1-layout */
    wr16(q, 0, v1);
    if ((s8)a[0x76] != 0) { /* PS1-layout */
        h = rd16s(a + 0x16); /* PS1-layout */
        mc.direct++;
    } else {
        h = Record_height_probe(a);
        mc.probed++;
    }
    wr16(q, 2, (u32)h);
    v0 = rd16u(a + 0x18); /* PS1-layout */
    wr16(q, 4, v0);
    v1 = rd16u(a + 0x56); /* PS1-layout */
    a1r = rd16u(a + 0x116); /* PS1-layout */
    v0 = (u32)arg1 | ((u32)arg3 << 14);
    wr16(q, 8, v0);
    v1 = ((v1 - a1r) & 0xFFFu) | (u32)((arg2 >> 6) << 12);
    v0 = rd32(ps1ram + QCOUNT);
    wr16(q, 6, v1);
    v1 = rd16u(a + 0x16); /* PS1-layout */
    wr32(ps1ram, QCOUNT, v0 + 1);
    wr16(q, 0xA, (u32)h - v1);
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

/* the expected image of a fixture: a full copy of ps1ram taken after the set-up, with the literal patches of the row; compared on the three windows that
 * can change (the queue, the count, the actor record) */
static u8 want_img[PS1_RAM_SIZE];

static void want_start(void) {
    memcpy(want_img, ps1ram, PS1_RAM_SIZE);
}

static void check_want(u32 aoff, const char *what, const char *who) {
    const char *d = diff_bytes("queue byte", ps1ram + QUEUE, want_img + QUEUE, 0, QLEN);
    int ok;

    if (d == NULL)
        d = diff_bytes("count byte", ps1ram + QCOUNT, want_img + QCOUNT, 0, 4);
    if (d == NULL)
        d = diff_bytes("record byte", ps1ram + aoff, want_img + aoff, 0, REC_LEN);
    ok = d == NULL;
    if (!ok) {
        fprintf(stderr, "Shadow_queue_actor_unclamped fixture \"%s\": %s disagrees with the row: %s differs\n", what, who, d);
        fx_fail++;
    }
    FT_CHECK(ok);
}

/* runs the model (on ps1ram, over the real callee chain) and the C on the same input; compares them with each other and, when `want` is set, with the
 * fixture's expected image */
static void run_one(int want, u32 aoff, const Args *ar, const char *what) {
    static Img pre, mod, cres;
    const char *d;
    int ok;

    img_save(&pre, aoff);
    memset(&mc, 0, sizeof(mc));
        model(aoff, ar->a1, ar->a2, ar->a3);
    img_save(&mod, aoff);
    if (want)
        check_want(aoff, what, "the asm model");
    img_restore(&pre, aoff);
        Shadow_queue_actor_unclamped(ps1ram + aoff, ar->a1, ar->a2, ar->a3);
    img_save(&cres, aoff);
    d = img_diff(&mod, &cres);
    ok = d == NULL;
    if (!ok)
        fprintf(stderr, "Shadow_queue_actor_unclamped %s: model and C differ: %s\n", what, d);
    FT_CHECK(ok);
    FT_CHECK(memcmp(cres.area, pre.area, TS_AREA_LEN) == 0);
    FT_CHECK(memcmp(cres.vec, pre.vec, 16) == 0);
    if (want)
        check_want(aoff, what, "the C");
    else {
        ct.n_cases++;
        ct.n_skipped += mc.skipped;
        ct.n_direct += mc.direct;
        ct.n_probed += mc.probed;
        ct.n_neg_a2 += mc.skipped == 0 && ar->a2 < 0;
        ct.n_hi_a1 += mc.skipped == 0 && (ar->a1 & ~0x3FFF) != 0;
        ct.n_a3 += mc.skipped == 0 && ar->a3 != 0;
        ct.n_vec += rd32(pre.rec + 0x78) != 0 && mc.probed;
        ct.n_edge += pre.count == 0x3F || pre.count == 0x40 || pre.count == 0;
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
    want_start();
    if (x->wrote) {
        for (i = 0; i < 6; i++)
            wr16(want_img + QUEUE + x->a.n * 12, 2 * i, x->e[i]);
        wr32(want_img, QCOUNT, x->a.n + 1);
    }
    run_one(1, REC, &x->a, x->name);
}

/* Overlapping inputs: the actor record `aoff` lies on the queue or on the count word, so the order of the original's loads and stores shows. Written by
 * hand from the asm's order (Q the slot n: Q+0 stored after +0x14 is read and before +0x76 is read; Q+8 stored after +0x56 and +0x116 are read; the count
 * word stored after +0x16 is read for the last time). `init` is written after the actor's base pattern, the queue pattern and the count; `patch` is applied
 * to the image taken before the run. */
typedef struct {
    u32 addr, val;
    int size; /* 2 or 4 bytes */
} Wr;
typedef struct {
    const char *name;
    u32 aoff;
    Args a;
    Wr init[8];
    Wr patch[10];
} OvFx;

#define SLOT(n) (QUEUE + (n) * 12u)

static const OvFx overlaps[] = {
    {.name = "Q+8 on A+0x56 (n = 10, A = 0xACE2A): the halfword +0x56 is read before the store of Q+8",
     .aoff = SLOT(10) + 8 - 0x56,
     .a = {0x32, 0x3C0, 2, 10},
     /* A+0x14 0x100, +0x16 -0x80, +0x18 0x200, +0x56 0x1234, +0x116 0x111, the byte +0x76 = 1 */
     .init = {{SLOT(10) + 8 - 0x56 + 0x14, 0x0100, 2}, {SLOT(10) + 8 - 0x56 + 0x16, 0xFF80, 2}, {SLOT(10) + 8 - 0x56 + 0x18, 0x0200, 2},
              {SLOT(10) + 8 - 0x56 + 0x56, 0x1234, 2}, {SLOT(10) + 8 - 0x56 + 0x116, 0x0111, 2}, {SLOT(10) + 8 - 0x56 + 0x76, 0x0001, 2}},
     /* Q+0 0x100, +2 -0x80, +4 0x200, +6 ((0x1234 - 0x111) & 0xFFF) | (0x3C0 >> 6) << 12 = 0xF123, +8 0x32 | 2 << 14, +0xA 0, count 11 */
     .patch = {{SLOT(10) + 0, 0x0100, 2}, {SLOT(10) + 2, 0xFF80, 2}, {SLOT(10) + 4, 0x0200, 2}, {SLOT(10) + 6, 0xF123, 2}, {SLOT(10) + 8, 0x8032, 2},
               {SLOT(10) + 0xA, 0x0000, 2}, {QCOUNT, 11, 4}}},
    {.name = "A+0x16 on the count word (n = 5, A = 0x987C2): the halfword +0x16 is read before the count is stored",
     .aoff = QCOUNT - 0x16,
     .a = {0x10, 0x40, 1, 5},
     /* A+0x14 0x100, +0x16 and +0x18 are the count word (5), +0x56 = +0x116 = 0xABC, the byte +0x76 = 1 */
     .init = {{QCOUNT - 0x16 + 0x14, 0x0100, 2}, {QCOUNT - 0x16 + 0x56, 0x0ABC, 2}, {QCOUNT - 0x16 + 0x116, 0x0ABC, 2}, {QCOUNT - 0x16 + 0x76, 0x0001, 2}},
     /* Q+0 0x100, +2 5, +4 0, +6 (0 & 0xFFF) | (0x40 >> 6) << 12 = 0x1000, +8 0x10 | 1 << 14, +0xA 5 - 5 = 0, count 6 */
     .patch = {{SLOT(5) + 0, 0x0100, 2}, {SLOT(5) + 2, 0x0005, 2}, {SLOT(5) + 4, 0x0000, 2}, {SLOT(5) + 6, 0x1000, 2}, {SLOT(5) + 8, 0x4010, 2},
               {SLOT(5) + 0xA, 0x0000, 2}, {QCOUNT, 6, 4}}},
    {.name = "Q+0 on A+0x76 (n = 3, A = 0xACDAE): the byte +0x76 is read after the store of Q+0 (so the direct path)",
     .aoff = SLOT(3) - 0x76,
     .a = {0x7, 0x80, 0, 3},
     /* A+0x14 1 (stored at Q+0: its low byte is then the byte +0x76), +0x16 -0x100, +0x18 0x300, +0x56 5, +0x116 1; Q+0 itself starts at 0 */
     .init = {{SLOT(3) - 0x76 + 0x14, 0x0001, 2}, {SLOT(3) - 0x76 + 0x16, 0xFF00, 2}, {SLOT(3) - 0x76 + 0x18, 0x0300, 2}, {SLOT(3) - 0x76 + 0x56, 0x0005, 2},
              {SLOT(3) - 0x76 + 0x116, 0x0001, 2}, {SLOT(3), 0x0000, 2}},
     /* Q+0 1, +2 -0x100, +4 0x300, +6 ((5 - 1) & 0xFFF) | (0x80 >> 6) << 12 = 0x2004, +8 7, +0xA 0, count 4 */
     .patch = {{SLOT(3) + 0, 0x0001, 2}, {SLOT(3) + 2, 0xFF00, 2}, {SLOT(3) + 4, 0x0300, 2}, {SLOT(3) + 6, 0x2004, 2}, {SLOT(3) + 8, 0x0007, 2},
               {SLOT(3) + 0xA, 0x0000, 2}, {QCOUNT, 4, 4}}},
};

static void wr_apply(u8 *img, const Wr *w, int n) {
    int i;

    for (i = 0; i < n; i++) {
        if (w[i].size == 4)
            wr32(img, w[i].addr, w[i].val);
        else if (w[i].size == 2)
            wr16(img, w[i].addr, w[i].val);
    }
}

static void ov_run(const OvFx *x) {
    u32 i;

    memset(g_scratch + SP_LO, 0xA6, SP_LEN);
    fill_queue(x->a.n);
    for (i = 0; i < REC_LEN; i++)
        ps1ram[x->aoff + i] = BASE(i); /* over the queue pattern where they overlap */
    wr32(ps1ram, QCOUNT, x->a.n);
    wr_apply(ps1ram, x->init, 8);
    want_start();
    wr_apply(want_img, x->patch, 10);
    run_one(1, x->aoff, &x->a, x->name);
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

        vecw[0] = (u32)(u16)rnd(-2, 2) | ((u32)(u16)rnd(-2, 2) << 16); /* the box offsets S+0x124..0x12A (Map_set_probe_vector copies the three words): small */
        vecw[1] = (u32)(u16)rnd(-2, 2) | ((u32)(u16)rnd(-2, 2) << 16);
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

            /* an extent of at least 6; the four offsets (S+0x124..0x12A, each -2..2, or all 0 without a vector) change the extent a box test divides by
             * (Map_clip_wall_right_top, Map_clip_wall_left_top: x1 - x0 and y1 - y0 after the offsets) by at most 4, so it stays nonzero for every drawn scene */
            x->x0 = (u16)(px - (s16)q->org[0] + rnd(-8, -3));
            x->x1 = (u16)(px - (s16)q->org[0] + rnd(3, 8));
            x->z0 = (u16)(pz - (s16)q->org[2] + rnd(-8, -3));
            x->z1 = (u16)(pz - (s16)q->org[2] + rnd(3, 8));
            x->cnt = 1 + (int)(rng() % 2);
            for (j = 0; j < TS_MAXPART; j++) {
                x->part[j].y0 = (u16)rnd(-50, 50);
                x->part[j].y1 = (u16)rnd(-50, 50);
                x->part[j].param = (u16)rng();
                if (j == 0)
                    x->part[j].type = rng() % 5 == 0 ? (u16)(0x100 + rng() % 0x300) : (u16)((rng() % 4) * 16 + rng() % 16);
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
    run_one(0, REC, &ar, what);
}

void functest_Shadow_queue_actor_unclamped(void) {
    int i;
    static u8 ram_save[PS1_RAM_SIZE];
    u8 old_sc[SP_LEN];

    pc_r4_install(&r4_t);
    memcpy(ram_save, ps1ram, PS1_RAM_SIZE);
    memcpy(old_sc, g_scratch + SP_LO, SP_LEN);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    for (i = 0; i < (int)(sizeof(overlaps) / sizeof(overlaps[0])); i++)
        ov_run(&overlaps[i]);
    FT_CHECK(fx_fail == 0);
    for (i = 0; i < 3000; i++)
        run_case(0);
    for (i = 0; i < 1500; i++)
        run_case(1);
    FT_CHECK(ct.n_skipped > 300 && ct.n_direct > 300 && ct.n_probed > 1500 && ct.n_vec > 500);
    FT_CHECK(ct.n_neg_a2 > 500 && ct.n_hi_a1 > 100 && ct.n_a3 > 500 && ct.n_edge > 500);
    memcpy(ps1ram, ram_save, PS1_RAM_SIZE);
    memcpy(g_scratch + SP_LO, old_sc, SP_LEN);
    pc_r4_install(NULL);
}
