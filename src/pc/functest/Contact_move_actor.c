/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived record offsets, grid cells, tile bits and expected values of the truth table. */
/* Equivalence test of the FAKEMATCH `Contact_move_actor` (src/main/collide_moji_hud.c): the position update of an actor record after its collision move. Stage rung of
 * `build/pc/fncov/default.json` (the stop at pass 7339). The callee chain is the production one, nothing is replaced: Map_set_probe_vector, Pool_class_of_id, Map_collide_move
 * (C, its own test Map_collide_move.c) with Map_cells_around_point, Map_tile_by_index, Map_cell_index, Map_part_collide (C, its own test Map_part_collide.c, with its callees Map_edge_move,
 * F8BC, FBE8, FF14 and 501E8) and the box tests through the table Map_box_tests as the game has it: indices 0 and 1 Map_clip_box, 2 Map_clip_wall_right_top, 3 Map_clip_wall_left_top (all C),
 * 4..7 the FUNCTIONAL callees Map_clip_wall_right_bottom, ECD0, EF90, F150 (448 to 764 bytes, each with its own test; the scenes use only the first-part types 0x00..0x3F and >= 0x100, so
 * they do not exercise indices 4..7). Map_collide_move hands a sub-part with a nonzero box test and no skip to Map_part_collide, so the scenes reach it: its corrections
 * of the working position give the result bits 0x300 (x), 0xC00 (z) and 0x3000 (y) of Contact_move_actor's branches, alone and combined (rows below and the sweeps).
 * The expectation comes from the original asm, read instruction by instruction (Contact_move_actor.s of the matching build's split), record R (a byte pointer),
 * S the scratchpad:
 *
 *   - Map_set_probe_vector(the word at R+0x78: zero gives NULL, else that PS1 address); the class c = Pool_class_of_id(R[1]) (zero exactly for R[1] < 0x10);
 *     flag = (c == 0) << 15; r = Map_collide_move(R+0x14, R+0x2C, (signed byte R[0x74]), flag); zero returns 0 at once;
 *   - r > 0: when r & 0x300: the halfword R+0x14 = the halfword S+0xC0 and the word R+0x1C = (signed S+0xC0) << 16; when r & 0xC00: R+0x18 = S+0xC4 and
 *     R+0x24 = (signed S+0xC4) << 16; when r & 0x3000: R+0x16 = S+0xC2 and R+0x20 = (signed S+0xC2) << 16; then, unless the signed byte R[0x74] is 2,
 *     R[0x74] = the byte S+0xF6; returns r;
 *   - r < 0 (only 0x80000000 occurs: nine adjustments): flag nonzero: the halfwords R+0x48 and R+0x44 = 0, R+0x14 = the halfword R+0x2C, R+0x18 = R+0x30,
 *     the words R+0x1C = R+0x34, R+0x24 = R+0x3C; the byte R[0x74] (read before) nonzero: R[0x74] = 0, the halfword R+0x46 = 0, R+0x16 = R+0x2E, the word
 *     R+0x20 = R+0x38. flag zero: the 8 bytes R+0x14.. = R+0x2C.. and the four words R+0x1C, 0x20, 0x24, 0x28 = R+0x34, 0x38, 0x3C, 0x40. Returns r.
 *
 * Two independent expectations: (1) the truth table `fixtures` (predetermined rows: literal records, grid cells, tiles, vectors; the expected return, the changed
 * bytes of R and the scratchpad's working position and S+0xF6, written from the description above, not from the model or the C: the cells give the y clamps
 * (Map_collide_move.c's fixtures), the ping-pong the 0x80000000 return, the box rows the three real box tests with skipped sub-parts, the BDC8 rows the x, z and combined moves); (2) `model()`, the asm's code above over
 * the bytes of R and S after a real run of the callee chain with arguments it computes itself (the callee state is saved, the inputs restored, then the C runs on the
 * same input), compared on the return, the whole record window 0x00..0xFF and the scratchpad window 0x30..0x13F; for every fixture row the model must equal the
 * literal row, and the C too. Random cases (seeded): records with random bytes, R[1] on both sides of 0x10, R[0x74] 0 / 1 / 2 / 0xFF / 0x7F / random, a vector or
 * none (its words give the box offsets, kept within 2 so that the boxes keep a nonzero extent for the box tests' divisions, and the height offsets), scenes of
 * tiles (heights and records), boxes around the point with the types 0x00..0x3F or >= 0x100 for the first part and BDC8's types for the others, every part skipped or not by the flag. Named paths are counted and asserted. The scene and the vector are only read (checked).
 * Hand mutations of the C under test that this test fails are listed in the commit that added it. */
#include "functest.h"
#include "trigscene.h"

#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "r4.h"

#include <limits.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>

s32 Contact_move_actor(u8 *rec);
s32 Map_collide_move(SVECTOR *pos, SVECTOR *dst, s32 mode, u32 flag);
s32 Map_cells_around_point(SVECTOR *, s32);
s32 Map_clip_box(s16 *box, s32 unused_type);
s32 Map_clip_wall_right_top(s16 *box, s32 type);
s32 Map_clip_wall_left_top(s16 *box, s32 type);
typedef struct {
    s32 x, y, z;
} Vec3i; /* the game file's own typedef, for the callee's declaration */
void Map_set_probe_vector(Vec3i *vec);
s32 Pool_class_of_id(u32 id);

#define SP_LO 0x30u
#define SP_LEN 0x110u
#define REC 0x00124000u
#define REC_LEN 0x100u
#define VEC 0x00125000u
#define ORG 62

/* the control of the trap checks (trap_control): index 0 of the box tests raises SIGFPE, the asm's `break 7`, in the phase `ctl_raise` names (1 the callee chain that is the
 * model, 2 the C) and is Map_clip_box otherwise and always outside the control */
static int ctl_raise, ctl_phase;
static s32 bt_raise(s16 *box, s32 type) {
    if (ctl_raise != 0 && ctl_raise == ctl_phase) {
        raise(SIGFPE);
    }
    return Map_clip_box(box, type);
}

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box},
    {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))Map_clip_wall_right_top},
    {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))Map_clip_wall_left_top},
    {PS1_KSEG0_BASE + 0x4E800u, (void (*)(void))bt_raise},
};
static const char *const r4_n[] = {"Map_clip_box", "Map_clip_wall_right_top", "Map_clip_wall_left_top", "bt_raise"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 4, NULL, 0};

/* Map_box_tests as the game has it: the box tests of the indices 4..7 (Map_clip_wall_right_bottom/ECD0/EF90/F150, FUNCTIONAL callees with their own tests) are not in this test's private table, a scene that reached one would abort */
static void set_table(TsScene *s) {
    s->table[0] = ctl_raise != 0 ? PS1_FN_ADDR(bt_raise) : PS1_FN_ADDR(Map_clip_box);
    s->table[1] = PS1_FN_ADDR(Map_clip_box);
    s->table[2] = PS1_FN_ADDR(Map_clip_wall_right_top);
    s->table[3] = PS1_FN_ADDR(Map_clip_wall_left_top);
    s->table[4] = PS1_KSEG0_BASE + 0x4EA10u;
    s->table[5] = PS1_KSEG0_BASE + 0x4ECD0u;
    s->table[6] = PS1_KSEG0_BASE + 0x4EF90u;
    s->table[7] = PS1_KSEG0_BASE + 0x4F150u;
}

static u32 rng_state = 0x4B414u;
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
    s32 ret;
    u8 rec[REC_LEN];
    u8 sc[0x200];
    int zero, pos_x, pos_z, pos_y, keep74, set74, reset, reset74, copy, flag0, flag8000, vec;
} Exp;

/* the asm's code on the bytes of the record `rec` (in/out) with the callee's result r and the scratchpad `sc` it left */
static void apply(Exp *e, s32 r) {
    u8 *rec = e->rec, *sc = e->sc;
    s32 mode = (s8)rec[0x74]; /* PS1-layout */

    e->ret = r;
    if (r == 0) {
        e->zero++;
        return;
    }
    if (r > 0) {
        if (r & 0x300) {
            wr16(rec, 0x14, rd16u(sc + 0xC0)); /* PS1-layout */
            wr32(rec, 0x1C, (u32)rd16s(sc + 0xC0) << 16); /* PS1-layout */
            e->pos_x++;
        }
        if (r & 0xC00) {
            wr16(rec, 0x18, rd16u(sc + 0xC4)); /* PS1-layout */
            wr32(rec, 0x24, (u32)rd16s(sc + 0xC4) << 16); /* PS1-layout */
            e->pos_z++;
        }
        if (r & 0x3000) {
            wr16(rec, 0x16, rd16u(sc + 0xC2)); /* PS1-layout */
            wr32(rec, 0x20, (u32)rd16s(sc + 0xC2) << 16); /* PS1-layout */
            e->pos_y++;
        }
        if (mode == 2) {
            e->keep74++;
        } else {
            rec[0x74] = sc[0xF6]; /* PS1-layout */
            e->set74++;
        }
        return;
    }
    e->reset++;
    if (((rec[1] < 0x10) << 15) != 0) { /* PS1-layout */
        e->flag8000++;
        wr16(rec, 0x48, 0);
        wr16(rec, 0x44, 0);
        wr16(rec, 0x14, rd16u(rec + 0x2C)); /* PS1-layout */
        wr16(rec, 0x18, rd16u(rec + 0x30)); /* PS1-layout */
        wr32(rec, 0x1C, rd32(rec + 0x34)); /* PS1-layout */
        wr32(rec, 0x24, rd32(rec + 0x3C)); /* PS1-layout */
        if (mode != 0) {
            e->reset74++;
            rec[0x74] = 0; /* PS1-layout */
            wr16(rec, 0x46, 0);
            wr16(rec, 0x16, rd16u(rec + 0x2E)); /* PS1-layout */
            wr32(rec, 0x20, rd32(rec + 0x38)); /* PS1-layout */
        }
    } else {
        u8 t[16];

        e->flag0++;
        e->copy++;
        memcpy(t, rec + 0x2C, 8); /* PS1-layout */
        memcpy(rec + 0x14, t, 8); /* PS1-layout */
        wr32(rec, 0x1C, rd32(rec + 0x34)); /* PS1-layout */
        wr32(rec, 0x20, rd32(rec + 0x38)); /* PS1-layout */
        wr32(rec, 0x24, rd32(rec + 0x3C)); /* PS1-layout */
        wr32(rec, 0x28, rd32(rec + 0x40)); /* PS1-layout */
    }
}

typedef struct {
    s16 y0, y1;
    u16 type, param;
} FxPart;
typedef struct {
    u16 x0, x1, z0, z1;
    int cnt;
    FxPart part[2];
} FxBox;
typedef struct {
    int nbox;
    FxBox box[2];
} FxRec;
typedef struct {
    u32 off, size, val;
} Patch;
typedef struct {
    const char *name;
    u8 b1, b74;
    s16 pos[4], sav[4]; /* R+0x14 and R+0x2C */
    int vec;            /* the vector words at VEC (x, y, z) are given */
    u32 vecw[3];
    s16 tile[4]; /* the cells 34, 33, 18, 17 */
    FxRec rec[2]; /* records 1, 2 */
    s32 ret;
    u32 sw[4]; /* the words R+0x34, 0x38, 0x3C, 0x40 when sw[0] is not zero */
    Patch patch[12];
    s16 c[3]; /* S+0xC0, 0xC2, 0xC4 after */
    u8 f6;
} Fx;

#define BASE(i) ((u8)((i) * 7 + 3))
/* one box around the point (the cell 34 at x = z = 0) holding one part of the given type; param 0x8000: skipped for the flag 0 */
#define BOX_AT(type, param) {.nbox = 1, .box = {{-5, 5, -5, 5, 1, {{-5, 5, (type), (param)}}}}}
/* the same box 0x400 to the right of the point, where the three box tests answer 0 */
/* the same box with the part's y range */
#define BOX_Y(type, param, y0, y1) {.nbox = 1, .box = {{-5, 5, -5, 5, 1, {{(y0), (y1), (type), (param)}}}}}
#define BOX_FAR(type) {.nbox = 1, .box = {{0x400, 0x40A, -5, 5, 1, {{-5, 5, (type), 0x0000}}}}}

static const Fx fixtures[] = {
    {.name = "no cells: nothing changes", .b1 = 0x40, .b74 = 1, .pos = {0, 0x40, 0, 0x1234}, .sav = {0x11, 0x22, 0x33, 0x44}, .ret = 0, .c = {0, 0x40, 0}, .f6 = 1},
    {.name = "ceiling clamp (12E 0): y and its 16.16 word, R+0x74 = F6 = 0 (S+0xD2 positive)", .b1 = 0x40, .b74 = 1, .pos = {0, 0x40, 0, 0x1234},
     .sav = {0, 0x20, 0, 0x44}, .tile = {(s16)0x8300}, .ret = 0x1005, .patch = {{0x16, 2, 0xFE7F}, {0x20, 4, 0xFE7F0000u}, {0x74, 1, 0}}, .c = {0, -0x181, 0}, .f6 = 0},
    {.name = "ceiling clamp with R+0x74 = 2: it stays", .b1 = 0x40, .b74 = 2, .pos = {0, 0x40, 0, 0x1234}, .sav = {0, 0x20, 0, 0x44}, .tile = {(s16)0x8300},
     .ret = 0x1005, .patch = {{0x16, 2, 0xFE7F}, {0x20, 4, 0xFE7F0000u}}, .c = {0, -0x181, 0}, .f6 = 0},
    {.name = "ceiling clamp, S+0xD2 not positive: F6 keeps the mode", .b1 = 0x40, .b74 = 1, .pos = {0, 0x40, 0, 0x1234}, .sav = {0, 0x80, 0, 0x44},
     .tile = {(s16)0x8300}, .ret = 0x1005, .patch = {{0x16, 2, 0xFE7F}, {0x20, 4, 0xFE7F0000u}}, .c = {0, -0x181, 0}, .f6 = 1},
    {.name = "ceiling clamp, the vector gives 12E = 0x10: the vector words reach the call (z word 0x00100010)", .b1 = 0x40, .b74 = 1, .pos = {0, 0x40, 0, 0x1234},
     .sav = {0, 0x20, 0, 0x44}, .vec = 1, .vecw = {0x11111111u, 0x22222222u, 0x00100010u}, .tile = {(s16)0x8300}, .ret = 0x1005,
     .patch = {{0x16, 2, 0xFE6F}, {0x20, 4, 0xFE6F0000u}, {0x74, 1, 0}}, .c = {0, -0x191, 0}, .f6 = 0},
    {.name = "floor raise (tile 0xC100, 12C 0): ret 0x2006, y 0xFC81", .b1 = 0x40, .b74 = 1, .pos = {0, -0x400, 0, 0x1234}, .sav = {0, -0x3F0, 0, 0x44},
     .tile = {(s16)0xC100}, .ret = 0x2006, .patch = {{0x16, 2, 0xFC81}, {0x20, 4, 0xFC810000u}}, .c = {0, -0x37F, 0}, .f6 = 1},
    /* the three real box tests behind the table, a record cell (tile 2 = record 2) holding a box around the point: the point is inside, the test answers nonzero, every
     * sub-part is skipped (flag 0: R+1 >= 0x10, parameter bit 15), nothing moves: result 0, the record and the working position as they were */
    {.name = "real Map_clip_box (type 0x05): inside, sub-part skipped: nothing moves", .b1 = 0x40, .b74 = 1, .pos = {0, 0x40, 0, 0x1234}, .sav = {0, 0x20, 0, 0x44}, .tile = {2},
     .rec = {{0}, BOX_AT(0x05, 0x8000)}, .ret = 0, .c = {0, 0x40, 0}, .f6 = 1},
    {.name = "real Map_clip_box by the table's index 1 (type 0x15)", .b1 = 0x40, .b74 = 1, .pos = {0, 0x40, 0, 0x1234}, .sav = {0, 0x20, 0, 0x44}, .tile = {2},
     .rec = {{0}, BOX_AT(0x15, 0x8000)}, .ret = 0, .c = {0, 0x40, 0}, .f6 = 1},
    {.name = "real Map_clip_wall_right_top (type 0x25): inside, sub-part skipped", .b1 = 0x40, .b74 = 1, .pos = {0, 0x40, 0, 0x1234}, .sav = {0, 0x20, 0, 0x44}, .tile = {2},
     .rec = {{0}, BOX_AT(0x25, 0x8000)}, .ret = 0, .c = {0, 0x40, 0}, .f6 = 1},
    {.name = "real Map_clip_wall_left_top (type 0x35): inside, sub-part skipped", .b1 = 0x40, .b74 = 1, .pos = {0, 0x40, 0, 0x1234}, .sav = {0, 0x20, 0, 0x44}, .tile = {2},
     .rec = {{0}, BOX_AT(0x35, 0x8000)}, .ret = 0, .c = {0, 0x40, 0}, .f6 = 1},
    /* the flag 0x8000 (R+1 = 5) skips nothing: only a box the test answers 0 for is safe (a nonzero answer would call Map_part_collide) */
    {.name = "flag 0x8000, real Map_clip_box (type 0x05), the box 0x400 to the right: 0, nothing moves", .b1 = 5, .b74 = 1, .pos = {0, 0x40, 0, 0x1234},
     .sav = {0, 0x20, 0, 0x44}, .tile = {2}, .rec = {{0}, BOX_FAR(0x05)}, .ret = 0, .c = {0, 0x40, 0}, .f6 = 1},
    {.name = "flag 0x8000, real Map_clip_wall_right_top (type 0x25), the box to the right: 0", .b1 = 5, .b74 = 1, .pos = {0, 0x40, 0, 0x1234}, .sav = {0, 0x20, 0, 0x44}, .tile = {2},
     .rec = {{0}, BOX_FAR(0x25)}, .ret = 0, .c = {0, 0x40, 0}, .f6 = 1},
    {.name = "flag 0x8000, real Map_clip_wall_left_top (type 0x35), the box to the right: 0", .b1 = 5, .b74 = 1, .pos = {0, 0x40, 0, 0x1234}, .sav = {0, 0x20, 0, 0x44}, .tile = {2},
     .rec = {{0}, BOX_FAR(0x35)}, .ret = 0, .c = {0, 0x40, 0}, .f6 = 1},
    /* Map_part_collide reached through the real box tests (box 5 5 5 5 around the point, the sub-part y 0x30..0x60 around the working y 0x40, S+0x12C = S+0x12E = 0), derived by hand from
     * Map_collide_move.c's rows: the move of x to the left edge (the type 2 body, F44C mode 0): R+0x14 = 0xFFFB and R+0x1C = -5 << 16, nothing else changes; the right edge; z; x and z in one
     * result (two boxes, one probe per pass); y and x */
    {.name = "BDC8 type 2: x moves to the left edge: result 0x101, R+0x14 and R+0x1C", .b1 = 0x40, .b74 = 0x55, .pos = {0, 0x40, 0, 0x1234}, .sav = {-8, 0x40, 0, 0x44}, .tile = {2},
     .rec = {{0}, BOX_Y(0x02, 0, 0x30, 0x60)}, .ret = 0x101, .patch = {{0x14, 2, 0xFFFB}, {0x1C, 4, 0xFFFB0000u}}, .c = {-5, 0x40, 0}, .f6 = 0x55},
    {.name = "BDC8 type 2: x moves to the right edge: result 0x202", .b1 = 0x40, .b74 = 0x55, .pos = {0, 0x40, 0, 0x1234}, .sav = {8, 0x40, 0, 0x44}, .tile = {2},
     .rec = {{0}, BOX_Y(0x02, 0, 0x30, 0x60)}, .ret = 0x202, .patch = {{0x14, 2, 5}, {0x1C, 4, 0x00050000u}}, .c = {5, 0x40, 0}, .f6 = 0x55},
    {.name = "BDC8 type 2: z moves to the near edge: result 0x403, R+0x18 and R+0x24", .b1 = 5, .b74 = 0x55, .pos = {0, 0x40, 0, 0x1234}, .sav = {0, 0x40, -8, 0x44}, .tile = {2},
     .rec = {{0}, BOX_Y(0x02, 0, 0x30, 0x60)}, .ret = 0x403, .patch = {{0x18, 2, 0xFFFB}, {0x24, 4, 0xFFFB0000u}}, .c = {0, 0x40, -5}, .f6 = 0x55},
    {.name = "BDC8: x, then z after the adjustment (box A z -8..8, box B x -10..10 z -3..3): result 0x501, x and z both copied", .b1 = 0x40, .b74 = 0x55, .pos = {0, 0x40, 0, 0x1234},
     .sav = {-8, 0x40, -4, 0x44}, .tile = {2},
     .rec = {{0}, {.nbox = 2, .box = {{-5, 5, -8, 8, 1, {{0x30, 0x60, 0x0002, 0}}}, {-10, 10, -3, 3, 1, {{0x30, 0x60, 0x0002, 0}}}}}}, .ret = 0x501,
     .patch = {{0x14, 2, 0xFFFB}, {0x1C, 4, 0xFFFB0000u}, {0x18, 2, 0xFFFD}, {0x24, 4, 0xFFFD0000u}}, .c = {-5, 0x40, -3}, .f6 = 0x55},
    {.name = "BDC8: y fast move (type 1, box A), then x (type 2, box B): result 0x1101, x and y both copied", .b1 = 5, .b74 = 0, .pos = {0, 0x24, 0, 0x1234}, .sav = {-8, 0x24, 0, 0x44},
     .tile = {2},
     .rec = {{0}, {.nbox = 2, .box = {{-5, 5, -5, 5, 1, {{0x20, 0x50, 0x0001, 0}}}, {-5, 5, -5, 5, 1, {{0x10, 0x40, 0x0002, 0}}}}}}, .ret = 0x1101,
     .patch = {{0x14, 2, 0xFFFB}, {0x1C, 4, 0xFFFB0000u}, {0x16, 2, 0x20}, {0x20, 4, 0x00200000u}}, .c = {-5, 0x20, 0}, .f6 = 0},
    /* 0x80000000: the ceiling/floor ping-pong (z word 0x0000FC00: 12C = -0x400, 12E = 0), tile 0xC100 */
    {.name = "ping-pong, R+1 = 5 (flag 0x8000), R+0x74 = 1: reset to the saved position and the state cleared", .b1 = 5, .b74 = 1, .pos = {0, 0, 0, 0x1234},
     .sav = {0x1111, 0x2222, 0x3333, 0x4444}, .vec = 1, .vecw = {0, 0, 0x0000FC00u}, .tile = {(s16)0xC100}, .ret = INT_MIN, .sw = {0xA1A2A3A4u, 0xB1B2B3B4u, 0xC1C2C3C4u, 0xD1D2D3D4u},
     .patch = {{0x48, 2, 0}, {0x44, 2, 0}, {0x14, 2, 0x1111}, {0x18, 2, 0x3333}, {0x1C, 4, 0xA1A2A3A4u}, {0x24, 4, 0xC1C2C3C4u}, {0x74, 1, 0}, {0x46, 2, 0}, {0x16, 2, 0x2222}, {0x20, 4, 0xB1B2B3B4u}},
     .c = {0, -0x81, 0}, .f6 = 1},
    {.name = "ping-pong, flag 0x8000, R+0x74 = 0: only the first half", .b1 = 0x0F, .b74 = 0, .pos = {0, 0, 0, 0x1234}, .sav = {0x1111, 0x2222, 0x3333, 0x4444}, .vec = 1,
     .vecw = {0, 0, 0x0000FC00u}, .tile = {(s16)0xC100}, .ret = INT_MIN, .sw = {0xA1A2A3A4u, 0xB1B2B3B4u, 0xC1C2C3C4u, 0xD1D2D3D4u}, .patch = {{0x48, 2, 0}, {0x44, 2, 0}, {0x14, 2, 0x1111}, {0x18, 2, 0x3333}, {0x1C, 4, 0xA1A2A3A4u}, {0x24, 4, 0xC1C2C3C4u}},
     .c = {0, -0x81, 0}, .f6 = 0},
    {.name = "ping-pong, R+1 = 0x10 (class 0x10: flag 0): the 8 bytes and four words copied", .b1 = 0x10, .b74 = 1, .pos = {0, 0, 0, 0x1234}, .sav = {0x1111, 0x2222, 0x3333, 0x4444},
     .vec = 1, .vecw = {0, 0, 0x0000FC00u}, .tile = {(s16)0xC100}, .ret = INT_MIN, .sw = {0xA1A2A3A4u, 0xB1B2B3B4u, 0xC1C2C3C4u, 0xD1D2D3D4u},
     .patch = {{0x14, 2, 0x1111}, {0x16, 2, 0x2222}, {0x18, 2, 0x3333}, {0x1A, 2, 0x4444}, {0x1C, 4, 0xA1A2A3A4u}, {0x20, 4, 0xB1B2B3B4u}, {0x24, 4, 0xC1C2C3C4u}, {0x28, 4, 0xD1D2D3D4u}}, .c = {0, -0x81, 0}, .f6 = 1},
    {.name = "ping-pong, R+1 = 0x00 (class 0, flag 0x8000)", .b1 = 0x00, .b74 = 1, .pos = {0, 0, 0, 0x1234}, .sav = {0x1111, 0x2222, 0x3333, 0x4444}, .vec = 1,
     .vecw = {0, 0, 0x0000FC00u}, .tile = {(s16)0xC100}, .ret = INT_MIN, .sw = {0xA1A2A3A4u, 0xB1B2B3B4u, 0xC1C2C3C4u, 0xD1D2D3D4u},
     .patch = {{0x48, 2, 0}, {0x44, 2, 0}, {0x14, 2, 0x1111}, {0x18, 2, 0x3333}, {0x1C, 4, 0xA1A2A3A4u}, {0x24, 4, 0xC1C2C3C4u}, {0x74, 1, 0}, {0x46, 2, 0}, {0x16, 2, 0x2222}, {0x20, 4, 0xB1B2B3B4u}},
     .c = {0, -0x81, 0}, .f6 = 1},
    {.name = "ping-pong, R+1 = 0x1F (class 0x10, flag 0)", .b1 = 0x1F, .b74 = 1, .pos = {0, 0, 0, 0x1234}, .sav = {0x1111, 0x2222, 0x3333, 0x4444}, .vec = 1,
     .vecw = {0, 0, 0x0000FC00u}, .tile = {(s16)0xC100}, .ret = INT_MIN, .sw = {0xA1A2A3A4u, 0xB1B2B3B4u, 0xC1C2C3C4u, 0xD1D2D3D4u}, .patch = {{0x14, 2, 0x1111}, {0x16, 2, 0x2222}, {0x18, 2, 0x3333}, {0x1A, 2, 0x4444}, {0x1C, 4, 0xA1A2A3A4u}, {0x20, 4, 0xB1B2B3B4u}, {0x24, 4, 0xC1C2C3C4u}, {0x28, 4, 0xD1D2D3D4u}},
     .c = {0, -0x81, 0}, .f6 = 1},
    {.name = "ping-pong, R+1 = 0xA0 (class 0x80, flag 0)", .b1 = 0xA0, .b74 = 0, .pos = {0, 0, 0, 0x1234}, .sav = {0x1111, 0x2222, 0x3333, 0x4444}, .vec = 1,
     .vecw = {0, 0, 0x0000FC00u}, .tile = {(s16)0xC100}, .ret = INT_MIN, .sw = {0xA1A2A3A4u, 0xB1B2B3B4u, 0xC1C2C3C4u, 0xD1D2D3D4u}, .patch = {{0x14, 2, 0x1111}, {0x16, 2, 0x2222}, {0x18, 2, 0x3333}, {0x1A, 2, 0x4444}, {0x1C, 4, 0xA1A2A3A4u}, {0x20, 4, 0xB1B2B3B4u}, {0x24, 4, 0xC1C2C3C4u}, {0x28, 4, 0xD1D2D3D4u}},
     .c = {0, -0x81, 0}, .f6 = 0},
};

typedef struct {
    u32 n_cases, n_zero, n_x, n_z, n_y, n_keep, n_set, n_reset, n_reset74, n_copy, n_f8000, n_f0, n_vec, n_xz_both, n_xz;
} Counts;
static Counts ct;
static unsigned fx_fail;

static sigjmp_buf fpe_jmp;
static volatile sig_atomic_t fpe_armed;

/* a division trap (the asm's `break 7`) in the callee chain or in the C: a failed check, never a skipped input. The generator and the fixtures keep every divisor of the chain
 * (Map_part_collide's box extents and y ranges, Map_wall_resolve_diagonal's denominator) away from zero, so a trap here is an input the game cannot produce or a divisor the C lost. The
 * handler only gets back to the check: a sanitized build stops at the division itself (UBSan reports before the CPU traps), which is a failure too. */
static void on_fpe(int sig) {
    (void)sig;
    if (fpe_armed)
        siglongjmp(fpe_jmp, 1);
    signal(SIGFPE, SIG_DFL);
}

static int ctl_on;        /* the trap control is running: a detected trap is counted, not a failed check */
static int ctl_seen[3];   /* by phase (1 model, 2 C) */

static void trap_failed(const char *what, int phase) {
    if (ctl_on) {
        ctl_seen[phase]++;
        return;
    }
    fprintf(stderr, "Contact_move_actor %s: %s trapped (division by zero: the asm would break)\n", what, phase == 1 ? "the callee chain" : "the C");
    FT_CHECK(0);
}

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
static int run_one(const Fx *fx, const char *what) {
    static Exp e;
    static u8 area_before[TS_AREA_LEN], vec_before[16];
    u8 rec0[REC_LEN], sc0[0x200];
    const char *d;
    s32 ret, r;
    u32 vecw;
    int ok;

    memcpy(rec0, ps1ram + REC, REC_LEN);
    memset(sc0, 0, sizeof(sc0));
    memcpy(sc0 + SP_LO, g_scratch + SP_LO, SP_LEN);
    memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(vec_before, ps1ram + VEC, 16);
    /* the model: the callee chain as the asm calls it */
    memset(&e, 0, sizeof(e));
    vecw = rd32(rec0 + 0x78);
    if (sigsetjmp(fpe_jmp, 1) != 0) {
        fpe_armed = 0;
        trap_failed(what, 1);
        return 0;
    }
    ctl_phase = 1;
    fpe_armed = 1;
    Map_set_probe_vector(vecw != 0 ? PS1_P(Vec3i, vecw) : NULL);
    r = Map_collide_move((SVECTOR *)(ps1ram + REC + 0x14), (SVECTOR *)(ps1ram + REC + 0x2C), (s8)rec0[0x74], (u32)(rec0[1] < 0x10) << 15);
    fpe_armed = 0;
    memcpy(e.sc + SP_LO, g_scratch + SP_LO, SP_LEN);
    memcpy(e.rec, rec0, REC_LEN);
    apply(&e, r);
    e.vec = vecw != 0;
    /* the C on the same input */
    memcpy(g_scratch + SP_LO, sc0 + SP_LO, SP_LEN);
    memcpy(ps1ram + REC, rec0, REC_LEN);
    if (sigsetjmp(fpe_jmp, 1) != 0) {
        fpe_armed = 0;
        trap_failed(what, 2);
        return 0;
    }
    ctl_phase = 2;
    fpe_armed = 1;
    ret = Contact_move_actor(ps1ram + REC);
    fpe_armed = 0;
    ctl_phase = 0;
    d = diff_bytes("record byte", ps1ram + REC, e.rec, 0, REC_LEN);
    if (d == NULL)
        d = diff_bytes("scratchpad", g_scratch, e.sc, SP_LO, SP_LEN);
    ok = ret == e.ret && d == NULL;
    if (!ok)
        fprintf(stderr, "Contact_move_actor %s: result 0x%X model 0x%X; %s differs\n", what, (unsigned)ret, (unsigned)e.ret, d != NULL ? d : "nothing");
    FT_CHECK(ok);
    FT_CHECK(memcmp(ps1ram + TS_AREA, area_before, TS_AREA_LEN) == 0);
    FT_CHECK(memcmp(ps1ram + VEC, vec_before, 16) == 0);
    if (fx != NULL) {
        static u8 want[REC_LEN];
        u32 j;

        memcpy(want, rec0, REC_LEN);
        for (j = 0; j < 12 && fx->patch[j].size != 0; j++) {
            if (fx->patch[j].size == 1)
                want[fx->patch[j].off] = (u8)fx->patch[j].val;
            else if (fx->patch[j].size == 2)
                wr16(want, fx->patch[j].off, fx->patch[j].val);
            else
                wr32(want, fx->patch[j].off, fx->patch[j].val);
        }
        d = diff_bytes("record byte", e.rec, want, 0, REC_LEN);
        ok = e.ret == fx->ret && d == NULL && (s16)rd16s(e.sc + 0xC0) == fx->c[0] && rd16s(e.sc + 0xC2) == fx->c[1] && rd16s(e.sc + 0xC4) == fx->c[2] && e.sc[0xF6] == fx->f6;
        if (!ok) {
            fprintf(stderr, "Contact_move_actor fixture \"%s\": the asm model disagrees with the row: result 0x%X want 0x%X; %s differs; S 0xC0/C2/C4/F6 = %d %d %d 0x%X\n", what,
                    (unsigned)e.ret, (unsigned)fx->ret, d != NULL ? d : "nothing", rd16s(e.sc + 0xC0), rd16s(e.sc + 0xC2), rd16s(e.sc + 0xC4), e.sc[0xF6]);
            fx_fail++;
        }
        FT_CHECK(ok);
        d = diff_bytes("record byte", ps1ram + REC, want, 0, REC_LEN);
        ok = ret == fx->ret && d == NULL && rd16s(g_scratch + 0xC0) == fx->c[0] && rd16s(g_scratch + 0xC2) == fx->c[1] && rd16s(g_scratch + 0xC4) == fx->c[2] &&
             g_scratch[0xF6] == fx->f6;
        if (!ok) {
            fprintf(stderr, "Contact_move_actor fixture \"%s\": result 0x%X want 0x%X; %s differs; S 0xC0/C2/C4/F6 = %d %d %d 0x%X\n", what, (unsigned)ret, (unsigned)fx->ret,
                    d != NULL ? d : "nothing", rd16s(g_scratch + 0xC0), rd16s(g_scratch + 0xC2), rd16s(g_scratch + 0xC4), g_scratch[0xF6]);
            fx_fail++;
        }
        FT_CHECK(ok);
    } else {
        ct.n_cases++;
        ct.n_zero += e.zero;
        ct.n_x += e.pos_x > 0;
        ct.n_z += e.pos_z > 0;
        ct.n_xz_both += e.pos_x > 0 && e.pos_z > 0 && e.pos_y > 0;
        ct.n_y += e.pos_y > 0;
        ct.n_keep += e.keep74;
        ct.n_set += e.set74;
        ct.n_reset += e.reset;
        ct.n_reset74 += e.reset74;
        ct.n_copy += e.copy;
        ct.n_f8000 += e.flag8000;
        ct.n_f0 += e.flag0;
        ct.n_vec += e.vec;
        ct.n_xz += e.pos_x > 0 && e.pos_z > 0;
    }
    return 0;
}

static void put_rec(const u8 *base, u8 b1, u8 b74, const s16 *pos, const s16 *sav, u32 vecaddr) {
    memcpy(ps1ram + REC, base, REC_LEN);
    ps1ram[REC + 1] = b1;
    ps1ram[REC + 0x74] = b74;
    memcpy(ps1ram + REC + 0x14, pos, 8);
    memcpy(ps1ram + REC + 0x2C, sav, 8);
    wr32(ps1ram + REC, 0x78, vecaddr);
}

static void fx_run(const Fx *x) {
    static TsScene s;
    static u8 base[REC_LEN];
    static const int cell[4] = {34, 33, 18, 17};
    u32 i;
    int r, b, j;

    memset(&s, 0, sizeof(s));
    s.orgx = ORG;
    s.orgz = ORG;
    for (i = 0; i < 4; i++)
        s.tile[cell[i]] = x->tile[i];
    for (r = 1; r <= 2; r++) {
        const FxRec *f = &x->rec[r - 1];
        TsRec *q = &s.rec[r];

        q->hi = 0x80;
        q->l8.nbox = f->nbox;
        for (b = 0; b < f->nbox; b++) {
            TsBox *t = &q->l8.box[b];

            t->x0 = f->box[b].x0;
            t->x1 = f->box[b].x1;
            t->z0 = f->box[b].z0;
            t->z1 = f->box[b].z1;
            t->cnt = f->box[b].cnt;
            for (j = 0; j < 2; j++) {
                t->part[j].y0 = (u16)f->box[b].part[j].y0;
                t->part[j].y1 = (u16)f->box[b].part[j].y1;
                t->part[j].type = f->box[b].part[j].type;
                t->part[j].param = f->box[b].part[j].param;
            }
        }
    }
    set_table(&s);
    for (i = 0; i < REC_LEN; i++)
        base[i] = BASE(i);
    memset(g_scratch + SP_LO, 0xA6, SP_LEN);
    ts_write(&s);
    if (x->vec) {
        for (i = 0; i < 3; i++)
            wr32(ps1ram + VEC, 4 * i, x->vecw[i]);
    }
    put_rec(base, x->b1, x->b74, x->pos, x->sav, x->vec ? PS1_KSEG0_BASE + VEC : 0);
    if (x->sw[0] != 0)
        for (i = 0; i < 4; i++)
            wr32(ps1ram + REC, 0x34 + 4 * i, x->sw[i]);
    FT_CHECK(run_one(x, x->name) == 0);
}

static void gen_case(TsScene *s, u8 *b1, u8 *b74, s16 *pos, s16 *sav, int *vec, u32 *vecw, int mode) {
    static const s16 xs[] = {0x0900, 0x0A80, 0x0B00, 0x0C00, 0x0D00, 0x0E80, 0x0F00};
    int i, r, b, j, flag8000;
    s32 px, pz;

    memset(s, 0, sizeof(*s));
    px = mode ? rnd(-0x800, 0x3000) : xs[rng() % 7] + (s32)(rng() % 64);
    pz = mode ? rnd(-0x800, 0x3000) : xs[rng() % 7] + (s32)(rng() % 64);
    s->orgx = (u8)(61 + (int)(rng() % 3));
    s->orgz = (u8)(61 + (int)(rng() % 3));
    pos[0] = (s16)px;
    pos[1] = (s16)(rng() % 4 ? rnd(-50, 50) : rnd(-0x1000, 0x200));
    pos[2] = (s16)pz;
    pos[3] = (s16)rng();
    for (i = 0; i < 3; i++)
        sav[i] = (s16)(pos[i] + rnd(-0x40, 0x40));
    sav[3] = (s16)rng();
    flag8000 = rng() % 2;
    *b1 = (u8)(flag8000 ? rnd(0, 0xF) : rnd(0x10, 0xFF));
    switch (rng() % 6) {
    case 0: *b74 = 0; break;
    case 1: *b74 = 1; break;
    case 2: *b74 = 2; break;
    case 3: *b74 = 0xFF; break;
    case 4: *b74 = 0x7F; break;
    default: *b74 = (u8)rng(); break;
    }
    *vec = rng() % 2;
    {
        s32 lo = rng() % 3 ? rnd(-0x30, 0x30) : rnd(-0x500, 0x500), hi = rng() % 3 ? rnd(-0x30, 0x30) : rnd(-0x500, 0x500);

        vecw[0] = (u32)(u16)rnd(-2, 2) | ((u32)(u16)rnd(-2, 2) << 16); /* the box offsets S+0x124..0x12A: small, the boxes keep a nonzero extent */
        vecw[1] = (u32)(u16)rnd(-2, 2) | ((u32)(u16)rnd(-2, 2) << 16);
        vecw[2] = (u32)(u16)lo | ((u32)(u16)hi << 16);
    }
    for (i = 0; i < TS_W * TS_H; i++) {
        u32 t = rng() % 20;

        s->tile[i] = t < 4 ? 0 : t < 10 ? (s16)(0x8000 | (rng() & 0x7FFF)) : (s16)(1 + (int)(rng() % 2));
    }
    for (r = 1; r <= 2; r++) {
        TsRec *q = &s->rec[r];
        TsList *l = &q->l8;

        q->org[0] = (u16)rnd(-200, 200);
        q->org[1] = (u16)(rng() % 4 ? rnd(-20, 20) : rnd(-200, 200));
        q->org[2] = (u16)rnd(-200, 200);
        q->flags = 0;
        q->hi = 0x80;
        l->nbox = (int)(rng() % 3);
        for (b = 0; b < l->nbox; b++) {
            TsBox *x = &l->box[b];

            /* a box of an extent of at least 10: the box tests divide by it, and the offsets (S+0x124..0x12A, each -2..2) leave Map_part_collide the extent plus s with |s| <= 4
             * (the slope along the axis), so it stays above |s| (extent > 2 * 4) and q = height * s / extent is below the height: every divisor of Map_part_collide is nonzero for
             * a part of nonzero height. Around the point, so that the tests answer nonzero and Map_part_collide runs for the sub-parts that are not skipped */
            x->x0 = (u16)(px - (s16)q->org[0] + rnd(-8, -5));
            x->x1 = (u16)(px - (s16)q->org[0] + rnd(5, 8));
            x->z0 = (u16)(pz - (s16)q->org[2] + rnd(-8, -5));
            x->z1 = (u16)(pz - (s16)q->org[2] + rnd(5, 8));
            x->cnt = 1 + (int)(rng() % 2);
            for (j = 0; j < TS_MAXPART; j++) {
                x->part[j].y0 = (u16)(rng() % 4 ? rnd(-50, 0) : rnd(-50, 50));
                x->part[j].y1 = (u16)(rng() % 4 ? rnd(0, 50) : rnd(-50, 50));
                /* Map_part_collide divides by the part's height yb - ya (the diagonals, directly), by 2 * (yb - ya) + q and by (yb - ya) + q (the slopes: q = (yb - ya) * s / extent is
                 * smaller than the height, s = the vector's S+0x12A - S+0x128 or S+0x126 - S+0x124 at most 4 against an extent of at least 6): zero for a flat part and only for one */
                if (x->part[j].y1 == x->part[j].y0) {
                    x->part[j].y1++;
                }
                x->part[j].param = (u16)rng(); /* the flag 0 skips the parts with bit 15 set */
                if (j == 0) {
                    x->part[j].type = rng() % 5 == 0 ? (u16)(0x100 + rng() % 0x300) : (u16)((rng() % 4) * 16 + rng() % 16); /* the types 0x00..0x3F: the real tests */
                } else {
                    x->part[j].type = rng() % 8 ? (u16)(rng() % 0x56) : (u16)rng(); /* BDC8's types, mostly */
                }
            }
        }
    }
    set_table(s);
}

static void run_case(int mode) {
    static TsScene s;
    static u8 base[REC_LEN];
    u8 b1, b74;
    s16 pos[4], sav[4];
    int vec;
    u32 vecw[3], i;
    char what[32];

    gen_case(&s, &b1, &b74, pos, sav, &vec, vecw, mode);
    fill_scratch();
    ts_write(&s);
    for (i = 0; i < REC_LEN; i++)
        base[i] = (u8)rng();
    if (vec)
        for (i = 0; i < 3; i++)
            wr32(ps1ram + VEC, 4 * i, vecw[i]);
    put_rec(base, b1, b74, pos, sav, vec ? PS1_KSEG0_BASE + VEC : 0);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what);
}

/* the control of the trap checks: a division trap raised in the callee chain (the model) and one raised only in the C, on a fixture that reaches Map_part_collide's box test
 * table entry 0, must each be detected as a trap in its own phase (in a real run: a failed check), and a run without a raise must see none. The failed check itself is
 * not run here (it would fail the test), `ctl_on` counts instead. */
static void trap_control(void) {
    const Fx *x = NULL;
    unsigned i;
    int m;

    for (i = 0; i < sizeof(fixtures) / sizeof(fixtures[0]); i++)
        if (strncmp(fixtures[i].name, "BDC8 type 2: x moves to the left edge", 37) == 0)
            x = &fixtures[i];
    FT_CHECK(x != NULL);
    if (x == NULL)
        return;
    ctl_on = 1;
    memset(ctl_seen, 0, sizeof(ctl_seen));
    fx_run(x);
    FT_CHECK(ctl_seen[1] == 0 && ctl_seen[2] == 0);
    for (m = 1; m <= 2; m++) {
        memset(ctl_seen, 0, sizeof(ctl_seen));
        ctl_raise = m;
        fx_run(x);
        ctl_raise = 0;
        FT_CHECK(ctl_seen[m] == 1 && ctl_seen[3 - m] == 0);
    }
    ctl_on = 0;
}

void functest_Contact_move_actor(void) {
    int i;
    u32 old_table[8];
    u8 old_sc[SP_LEN], old_area[TS_AREA_LEN], old_rec[REC_LEN], old_vec[16];

    signal(SIGFPE, on_fpe);
    pc_r4_install(&r4_t);
    memcpy(old_table, Map_box_tests, sizeof(old_table));
    memcpy(old_sc, g_scratch + SP_LO, SP_LEN);
    memcpy(old_area, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(old_rec, ps1ram + REC, REC_LEN);
    memcpy(old_vec, ps1ram + VEC, 16);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    trap_control();
    for (i = 0; i < 3000; i++)
        run_case(0);
    for (i = 0; i < 1500; i++)
        run_case(1);
    FT_CHECK(ct.n_zero > 100 && ct.n_y > 200);
    FT_CHECK(ct.n_x > 30 && ct.n_z > 30 && ct.n_xz > 3); /* the x and z branches, alone and in one result */
    FT_CHECK(ct.n_keep > 30 && ct.n_set > 100);
    FT_CHECK(ct.n_reset > 20 && ct.n_reset74 > 5 && ct.n_copy > 5 && ct.n_f8000 > 5 && ct.n_f0 > 5 && ct.n_vec > 500);
    memcpy(Map_box_tests, old_table, sizeof(old_table));
    memcpy(g_scratch + SP_LO, old_sc, SP_LEN);
    memcpy(ps1ram + TS_AREA, old_area, TS_AREA_LEN);
    memcpy(ps1ram + REC, old_rec, REC_LEN);
    memcpy(ps1ram + VEC, old_vec, 16);
    pc_r4_install(NULL);
}
