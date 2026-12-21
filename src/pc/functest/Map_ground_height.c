/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived grid cells, tile bits, record offsets and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `Map_ground_height` (src/main/collide_moji_hud.c): the ground height under a point (the callee of StgFx_init_effect, the play path's
 * stop after m7-userpath21). The callee chain is the production one, nothing is replaced: Map_cell_tile, the box tests through the table Map_box_tests as the game
 * has it (the indices 0 and 1 Map_clip_box, 2 Map_clip_wall_right_top, 3 Map_clip_wall_left_top, 4 Map_clip_wall_right_bottom, 5 Map_clip_wall_left_bottom, 6 Map_clip_diamond, 7 Map_clip_octagon, all C; the scenes use
 * the types 0x00..0x7F, the first part's type nibble picks the entry, and the entries 8..15 of the 16-entry window are not in the scene, so no type of 0x80 or more is
 * generated) and Map_part_slope_height (C). The asm is read from Map_ground_height.s of the matching build's split. S is the scratchpad,
 * R the record table at S+0x4C:
 *
 *   - tile = Map_cell_tile(arg0) (the arg's x and z halfwords; the signed tile of the point's map cell, 0 outside the map); tile <= 0 returns
 *     ~((tile & 0x1F00) >> 1) at once and touches nothing else (no copy, no clearing);
 *   - else the 8 bytes at the argument are copied to S+0xC0 (both words loaded before either store); R + tile * 12 is the record (position halfwords +0, +2,
 *     +4, flags +6, the word at +8): its low 24 bits address a chain block whose word +4 (when the flags' low 12 bits are nonzero) or +8 addresses the box
 *     list; the record's three halfwords are kept; then the words S+0x124, 0x128, 0x12C are cleared; a list whose first +8 word is 0 returns 0x7FFF;
 *   - boxes are 0x10 bytes (halfwords x0 x1 z0 z1, the part list address at +8, the count at +0xC); the list ends at a box whose +8 is zero. Per box: box[0..1] =
 *     record +0 plus x0, x1, box[2..3] = record +4 plus z0, z1, the type a1 = the first part's halfword +4; the test word Map_box_tests + ((a1 & 0xF0) >> 2) is
 *     called with (box, a1); a zero answer goes on to the next box; else per part (8 bytes: halfwords y0 y1 type param, a do-while over the box's count):
 *     box[4] = record +2 plus y0, box[5] = record +2 plus y1 (halfword sums), Map_part_slope_height(box, the part's type), and when box[4] < best (signed, best starts
 *     at 0x7FFF) and the halfword S+0xC2 < box[5] best = box[4];
 *   - the result is best.
 *
 * Two independent expectations: (1) the truth table `fixtures` (29 literal rows: scenes, the expected result, the marker byte S+0xFE (what Map_part_slope_height leaves) and the
 * complete expected scratchpad window 0x30..0x13F: `build_want` takes the initial window (the 0xA6 fill, the scene's bytes) and applies only the changes the
 * description above lists: the point copy S+0xC0..0xC7, the three words S+0x124/0x128/0x12C cleared, the trimmed box S+0xF0/0xF4 = -5, S+0xF8/0xFC = 5 when a
 * box test accepted a box, the marker; every other byte stays as it was, so a collateral store of the C is a difference; a flat floor (tile <= 0) leaves the whole
 * window as it was); (2) `model()`, the asm's code above with its own registers (the box pointer pair s1/s4, the best s5, the parts s0/s2/s3) over the bytes of
 * ps1ram and the scratchpad, run on the same input before the C: the result and the whole memory; for every fixture row the model must equal the literal row
 * and image, and the C too.
 *
 * The memory compared is **all of it**: the whole RAM (2 MiB) and the whole scratchpad (PS1_SCRATCH_SIZE) are snapshotted at entry, after the model and after the C
 * (fullmem.h) and put back between the runs and between the cases; the base image is a position-dependent pattern, so a stray store of any one constant changes a byte.
 * The literal expectation of the bytes the function does not store to is the entry image: all of RAM (the scene, the argument) and the scratchpad outside 0x30..0x13F
 * must equal it, for the C and the model, in every row and every random case. Controls: the collateral-store control (`fi_control`, fullimg.h, on the window) and
 * the far-store controls (`fm_far_controls`: one stray store at RAM +0x1F0010, then one at scratchpad +0x1F00, applied to both results, which still equal each other)
 * must be rejected by the literal image; the explicit flawed asm-order models `F_*` (the point copied word by word, the copy or the clearing after the walk, an empty
 * list returning before the clearing, the candidate compared unsigned, the list slots swapped, the point's height compared with the part's top) must each be rejected
 * (their result or whole memory differs from the C's) several times. The argument's 8 bytes lie at ARGS (aligned) and on S+0xBC (overlapping the copy's destination
 * S+0xC0): both words are loaded before either store, so the copy is the whole argument; the fixtures with literal images pin both placements and the random cases use
 * them too (an odd address would fault the original's halfword loads and is not run). Random scenes (seeded): positions, grids of tiles (empty, positive, negative; the
 * point's own cell mostly a record), records with a list in either slot, boxes around the point or away from it, parts of the types 0x00..0x7F (the box tests 0..7), the record height and
 * the parts' y0 / y1 half the time at the ends of the signed halfword (the sum wraps; the fixtures give the exact crossings). Named paths are counted and asserted.
 * The box tests 4..7 (EA10, ECD0, EF90, F150: the right and the left slanted wall, the diamond, the octagon) are in the private R4 registry and exercised by literal rows
 * (a passing and a rejected point each, with hand-derived trimmed boxes S+0xF0..0xFC) and by the random scenes (the first part's type nibble 0..7). Their second argument (the
 * modes 0x45 / 0x55, which flip the sign of the cell offsets S+0x124..0x12A) is exercised by rows and random scenes, but cannot be observed here: this function clears those
 * offset words before the walk, so the flipped sign of 0 changes nothing. The scenes keep every extent (x1 - x0, z1 - z0) at 16 or more, so the division by an extent never
 * traps, and the first part's type below 0x80, so the table index stays in the 8 entries.
 * Limits: the callees run for real (their own tests cover them), so their reads of memory outside the scene are not logged. */
#include "functest.h"
#include "fullimg.h"
#include "fullmem.h"
#include "trigscene.h"
#include "actorhit.h"

#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "r4.h"

#include <stdio.h>
#include <string.h>

s32 Map_cell_tile(s16 *point);
s32 Map_clip_box(s16 *box, s32 unused_type);
s32 Map_clip_wall_right_top(s16 *box, s32 type);
s32 Map_clip_wall_left_top(s16 *box, s32 type);
s32 Map_clip_wall_right_bottom(s16 *box, s32 type);
s32 Map_clip_wall_left_bottom(s16 *box, s32 type);
s32 Map_clip_diamond(s16 *box);
s32 Map_clip_octagon(s16 *box);
typedef s32 BoxFn(s16 *box, s32 type);

#define SP_LO 0x30u
#define SP_LEN 0x110u
#define ARGS 0x00123000u
#define ORG 62

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box},
    {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))Map_clip_wall_right_top},
    {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))Map_clip_wall_left_top},
    {PS1_KSEG0_BASE + 0x4EA10u, (void (*)(void))Map_clip_wall_right_bottom},
    {PS1_KSEG0_BASE + 0x4ECD0u, (void (*)(void))Map_clip_wall_left_bottom},
    {PS1_KSEG0_BASE + 0x4EF90u, (void (*)(void))Map_clip_diamond},
    {PS1_KSEG0_BASE + 0x4F150u, (void (*)(void))Map_clip_octagon},
};
static const char *const r4_n[] = {"Map_clip_box", "Map_clip_wall_right_top", "Map_clip_wall_left_top", "Map_clip_wall_right_bottom", "Map_clip_wall_left_bottom", "Map_clip_diamond", "Map_clip_octagon"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 7, NULL, 0};

/* Map_box_tests as the game has it (the indices 8..15 of its 16-entry window are not in the scene: a type of 0x80 or more would reach an empty entry) */
static void set_table(TsScene *s) {
    s->table[0] = PS1_FN_ADDR(Map_clip_box);
    s->table[1] = PS1_FN_ADDR(Map_clip_box);
    s->table[2] = PS1_FN_ADDR(Map_clip_wall_right_top);
    s->table[3] = PS1_FN_ADDR(Map_clip_wall_left_top);
    s->table[4] = PS1_FN_ADDR(Map_clip_wall_right_bottom);
    s->table[5] = PS1_FN_ADDR(Map_clip_wall_left_bottom);
    s->table[6] = PS1_FN_ADDR(Map_clip_diamond);
    s->table[7] = PS1_FN_ADDR(Map_clip_octagon);
}

static u32 rng_state = 0x4920Cu;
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
static void wr32(u8 *p, u32 off, u32 v) {
    memcpy(p + off, &v, 4);
}
/* a PS1 address (KSEG0, KUSEG or a bare 24-bit one) into ps1ram */
static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}


typedef struct {
    int flat, boxes_tested, boxes_taken, parts_run, l4, l8, lowered;
    int nib_tested[8], nib_taken[8]; /* by the first part's type nibble */
} Stat;

/* The deliberately flawed asm-order models: the model with one order or width changed the way a careless reading of the asm would; every one must be rejected (its result or its whole image
 * differs from the C's and from the literal image on some rows). F_NONE is the model itself. */
enum {
    F_NONE,
    F_SPLIT_COPY,    /* the argument copied word by word: the first store before the second load (the asm loads both words first) */
    F_COPY_LATE,     /* the point copy to S+0xC0 after the walk instead of before it */
    F_CLEAR_LATE,    /* the three words S+0x124.. cleared after the walk instead of before it */
    F_EMPTY_NOCLEAR, /* an empty box list returns before the words are cleared */
    F_UNSIGNED_BEST, /* the candidate compared unsigned */
    F_LIST_SLOT,     /* the flags select the other list slot */
    F_Y_VS_TOP,      /* the point's height compared with the part's top instead of its bottom */
    F_NFLAW
};
static int flaw;

static void m_copy(const u8 *src) {
    u8 *sc = g_scratch;
    u32 p0, p4;

    if (flaw == F_SPLIT_COPY) {
        memcpy(&p0, src, 4);
        wr32(sc, 0xC0, p0);
        memcpy(&p4, src + 4, 4); /* PS1-layout */
        wr32(sc, 0xC4, p4);
        return;
    }
    memcpy(&p0, src, 4); /* lwl/lwr of both words first, then the two stores (the source may lie on 0xBC..0xC3) */
    memcpy(&p4, src + 4, 4); /* PS1-layout */
    wr32(sc, 0xC0, p0);
    wr32(sc, 0xC4, p4);
}
static void m_clear(void) {
    wr32(g_scratch, 0x124, 0);
    wr32(g_scratch, 0x128, 0);
    wr32(g_scratch, 0x12C, 0);
}

/* the asm, with its registers: a2 the tile, s5 the best, then s4 / s1 the box and its part-list word, s2 / s0 / s3 the part walk */
static s32 model(const u8 *src, Stat *st) {
    u8 *sc = g_scratch;
    u16 sp20[3];
    s16 sp10[6];
    s32 a2, s5, v0;
    u32 a1, v1, s4, s1;

    a2 = Map_cell_tile((s16 *)src);
    s5 = 0x7FFF;
    if (a2 <= 0) {
        st->flat++;
        return ~(((u32)a2 & 0x1F00u) >> 1);
    }
    if (flaw != F_COPY_LATE)
        m_copy(src);
    a1 = rd32(sc + 0x4C) + (u32)(a2 * 2 + a2) * 4u; /* PS1-layout */
    v1 = rd32(at(a1) + 8) & PSX_TAG_ADDR_MASK;
    if (((rd16u(at(a1) + 6) & 0xFFF) != 0) != (flaw == F_LIST_SLOT)) {
        s4 = rd32(at(v1) + 4);
        st->l4++;
    } else {
        s4 = rd32(at(v1) + 8);
        st->l8++;
    }
    sp20[0] = (u16)rd16u(at(a1) + 0);
    sp20[1] = (u16)rd16u(at(a1) + 2);
    sp20[2] = (u16)rd16u(at(a1) + 4);
    v0 = (s32)rd32(at(s4) + 8);
    if (flaw != F_CLEAR_LATE && flaw != F_EMPTY_NOCLEAR)
        m_clear();
    if (v0 == 0) {
        if (flaw == F_COPY_LATE)
            m_copy(src);
        if (flaw == F_CLEAR_LATE)
            m_clear();
        return s5;
    }
    if (flaw == F_EMPTY_NOCLEAR)
        m_clear();
    s1 = s4 + 8;
    for (;;) {
        u32 s3 = rd32(at(s1));
        u32 a1t = rd16u(at(s3) + 4);
        u32 fn = Map_box_tests[(a1t & 0xF0u) >> 4];
        u32 b;

        sp10[0] = (s16)(sp20[0] + rd16u(at(s4) + 0));
        sp10[1] = (s16)(sp20[0] + rd16u(at(s1 - 6)));
        sp10[2] = (s16)(sp20[2] + rd16u(at(s1 - 4)));
        sp10[3] = (s16)(sp20[2] + rd16u(at(s1 - 2)));
        st->boxes_tested++;
        st->nib_tested[(a1t >> 4) & 7]++;
        v0 = PS1_FN(BoxFn, fn)(sp10, (s32)a1t);
        if (v0 != 0) {
            st->nib_taken[(a1t >> 4) & 7]++;
            s32 s2 = (s32)rd32(at(s1) + 4);
            u32 s0 = s3 + 4;

            st->boxes_taken++;
            do {
                s32 a0;

                sp10[4] = (s16)(sp20[1] + rd16u(at(s3) + 0));
                sp10[5] = (s16)(sp20[1] + rd16u(at(s0 - 2)));
                Map_part_slope_height(sp10, (u16)rd16u(at(s0)));
                st->parts_run++;
                a0 = sp10[4];
                if ((flaw == F_UNSIGNED_BEST ? (u32)a0 < (u32)s5 : a0 < s5) && (s16)rd16s(sc + 0xC2) < (flaw == F_Y_VS_TOP ? sp10[4] : sp10[5])) { /* PS1-layout */
                    s5 = a0;
                    st->lowered++;
                }
                s0 += 8;
                s2 -= 1;
                s3 += 8;
            } while (s2 != 0);
        }
        s1 += 0x10;
        b = rd32(at(s1));
        s4 += 0x10;
        if (b == 0)
            break;
    }
    if (flaw == F_COPY_LATE)
        m_copy(src);
    if (flaw == F_CLEAR_LATE)
        m_clear();
    return s5;
}

typedef struct {
    s16 y0, y1;
    u16 type, param;
} FxPart;
typedef struct {
    s16 x0, x1, z0, z1;
    int cnt;
    FxPart part[2];
} FxBox;
typedef struct {
    int use_l4; /* the flags' low 12 bits nonzero: the list at the chain's +4; the decoy goes into the other */
    u8 hi;
    int nbox;
    FxBox box[2];
    s16 oy; /* the record's height, its second position halfword (0 unless the row says) */
    u16 flags; /* the record's flags halfword when the row sets it (else 1 for use_l4, 0 otherwise) */
} FxRec;
typedef struct {
    const char *name;
    s16 pos[3];  /* x, y, z of the point: x = z = 0 is the map cell 34 */
    s16 tile34;  /* the tile of the point's cell */
    FxRec rec[2]; /* records 1, 2 */
    s32 ret;
    u8 fe;        /* the byte S+0xFE afterwards (0xA6 when never written) */
    u8 box_taken; /* a box test accepted a box (the point strictly inside x and z of [-5, 5]): S+0xF0, 0xF4, 0xF8, 0xFC = -5, -5, 5, 5 (Map_clip_box's trimmed box), or `tr` when has_tr */
    u8 has_tr;
    s16 tr[4];    /* the trimmed box the upper-nibble tests leave, S+0xF0, 0xF4, 0xF8, 0xFC (hand-derived in the row) */
    int src;      /* where the 8 bytes of the argument lie: 0 at ARGS, 2 at S+0xBC (1, an odd address, would fault the original's halfword loads and is not run) (overlapping the copy's destination S+0xC0) */
} Fx;

/* a box around the point (x = z = 0) holding the given parts */
#define P(type, param) {-5, 5, (type), (param)}
#define PY(y0, y1, type, param) {(y0), (y1), (type), (param)}
#define BOX1(type, param) {-5, 5, -5, 5, 1, {P(type, param)}}
#define BOXY(y0, y1, type, param) {-5, 5, -5, 5, 1, {PY(y0, y1, type, param)}}
#define BOXY2(a0, a1, b0, b1) {-5, 5, -5, 5, 2, {PY(a0, a1, 0, 0), PY(b0, b1, 0, 0)}}
#define BOXFAR(type, param) {0x400, 0x40A, -5, 5, 1, {P(type, param)}}
#define R1(l4, ...) {.use_l4 = (l4), .hi = 0x80, .nbox = 1, .box = {__VA_ARGS__}}
#define RH(oy_, ...) {.use_l4 = 0, .hi = 0x80, .nbox = 1, .box = {__VA_ARGS__}, .oy = (oy_)}
/* a box test accepted a box: the halfwords S+0xF0, 0xF4 = -5 and 0xF8, 0xFC = 5 (Map_clip_box's trimmed box [-5, 5] x [-5, 5]) */
#define BT .box_taken = 1
#define TR(a, b, c, d) .has_tr = 1, .tr = {(a), (b), (c), (d)}

/* the parts are of the type 0 (the box test 0, Map_clip_box; Map_part_slope_height only subtracts the offsets, which are 0 once the words are cleared, and leaves the
 * marker 0), the heights y0 .. y1 */
static const Fx fixtures[] = {
    {.name = "tile 0: flat floor ~0 = -1", .pos = {0, 0x40, 0}, .tile34 = 0, .ret = -1, .fe = 0xA6},
    {.name = "tile 0x8300: ~(0x300 >> 1) = -0x181", .pos = {0, 0x40, 0}, .tile34 = (s16)0x8300, .ret = -0x181, .fe = 0xA6},
    {.name = "tile 0x9F00: ~(0x1F00 >> 1) = -0xF81", .pos = {0, 0x40, 0}, .tile34 = (s16)0x9F00, .ret = -0xF81, .fe = 0xA6},
    {.name = "tile -1 (0xFFFF): only bits 8..12 count: -0xF81", .pos = {0, 0x40, 0}, .tile34 = -1, .ret = -0xF81, .fe = 0xA6},
    {.name = "tile 0x8001: bits 8..12 zero: ~0 = -1", .pos = {0, 0x40, 0}, .tile34 = (s16)0x8001, .ret = -1, .fe = 0xA6},
    {.name = "record 1: one part y 0x10..0x100, point y 0x50: the part's top 0x10", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {R1(0, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x10, .fe = 0},
    {.name = "point y 0x100 = the part's bottom: not below it, 0x7FFF", .pos = {0, 0x100, 0}, .tile34 = 1, BT, .rec = {R1(0, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x7FFF, .fe = 0},
    {.name = "point y 0xFF: below the bottom, 0x10", .pos = {0, 0xFF, 0}, .tile34 = 1, BT, .rec = {R1(0, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x10, .fe = 0},
    {.name = "an empty list: 0x7FFF, no box tested", .pos = {0, 0x50, 0}, .tile34 = 1, .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 0}}, .ret = 0x7FFF, .fe = 0xA6},
    {.name = "the box 0x400 to the right: the test answers 0, no part runs: 0x7FFF", .pos = {0, 0x50, 0}, .tile34 = 1, .rec = {R1(0, BOXFAR(0, 0))}, .ret = 0x7FFF, .fe = 0xA6},
    {.name = "two parts, the first higher (0x30, 0x20): 0x20", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {R1(0, BOXY2(0x30, 0x100, 0x20, 0x100))}, .ret = 0x20, .fe = 0},
    {.name = "two parts, the first lower (0x20, 0x30): the second does not lower: 0x20", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {R1(0, BOXY2(0x20, 0x100, 0x30, 0x100))}, .ret = 0x20, .fe = 0},
    {.name = "two parts, the second's bottom 0x50 = the point's y: skipped: 0x30", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {R1(0, BOXY2(0x30, 0x100, 0x10, 0x50))}, .ret = 0x30, .fe = 0},
    {.name = "two parts, equal tops 0x30: 0x30 (not lowered twice)", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {R1(0, BOXY2(0x30, 0x100, 0x30, 0x100))}, .ret = 0x30, .fe = 0},
    {.name = "two boxes: the first far (the test 0), the second taken: 0x10", .pos = {0, 0x50, 0}, .tile34 = 1, BT,
     .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 2, .box = {BOXFAR(0, 0), BOXY(0x10, 0x100, 0, 0)}}}, .ret = 0x10, .fe = 0},
    {.name = "two boxes both taken: tops 0x40 and 0x18: 0x18", .pos = {0, 0x50, 0}, .tile34 = 1, BT,
     .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 2, .box = {BOXY(0x40, 0x100, 0, 0), BOXY(0x18, 0x100, 0, 0)}}}, .ret = 0x18, .fe = 0},
    {.name = "record height 100: the top is 100 + 0x10 = 0x74", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {RH(100, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x74, .fe = 0},
    {.name = "the flags' low bits nonzero: the list at the chain's +4 (the decoy at +8 holds a decoy)", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {R1(1, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x10, .fe = 0},
    {.name = "the flags zero: the list at +8 (the decoy at +4 holds a decoy)", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {R1(0, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x10, .fe = 0},
    {.name = "tile 2: record 2 is the one used (record 1 has a lower part)", .pos = {0, 0x50, 0}, .tile34 = 2, BT, .rec = {R1(0, BOXY(0x08, 0x100, 0, 0)), R1(0, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x10, .fe = 0},
    {.name = "the record word's high byte 0 (a bare 24-bit address): the same result", .pos = {0, 0x50, 0}, .tile34 = 1, BT,
     .rec = {{.use_l4 = 0, .hi = 0, .nbox = 1, .box = {BOXY(0x10, 0x100, 0, 0)}}}, .ret = 0x10, .fe = 0},
    /* the flags halfword: only the low 12 bits choose the list */
    {.name = "flags 0x0800 (only bit 11 of the low 12): the list at +4", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {{.use_l4 = 1, .hi = 0x80, .nbox = 1, .flags = 0x0800, .box = {BOXY(0x10, 0x100, 0, 0)}}}, .ret = 0x10, .fe = 0},
    {.name = "flags 0x0001: the list at +4", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {{.use_l4 = 1, .hi = 0x80, .nbox = 1, .flags = 0x0001, .box = {BOXY(0x10, 0x100, 0, 0)}}}, .ret = 0x10, .fe = 0},
    {.name = "flags 0xF000 (the low 12 bits zero): the list at +8", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 1, .flags = 0xF000, .box = {BOXY(0x10, 0x100, 0, 0)}}}, .ret = 0x10, .fe = 0},
    /* the argument's 8 bytes on the scratchpad's 0xBC..0xC3 (overlapping the copy's destination 0xC0..0xC7): both words are loaded
     * before either is stored (the asm: lwl/lwr x4, then two sw), so the copy at 0xC0 is the whole argument whatever its place. The point is (0, 0x50, 0) and
     * the pad word 0x1234 */
    {.name = "source on S+0xBC (overlapping 0xC0): the copy is whole, the y at 0xC2 is read after it: 0x10", .pos = {0, 0x50, 0}, .src = 2, .tile34 = 1, BT,
     .rec = {R1(0, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x10, .fe = 0},
    {.name = "source on S+0xBC, point y 0x100 = the bottom: 0x7FFF", .pos = {0, 0x100, 0}, .src = 2, .tile34 = 1, BT, .rec = {R1(0, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x7FFF, .fe = 0},
    /* signed heights: the box heights are the record's height (+2) plus y0 / y1 as halfword sums. Height 32767 with y0 = 0x10: the top wraps to -32753, the bottom
     * 32767 + 0x100 to -32513: a point at y = -32600 is below that bottom (signed compare) and the top is lower than 0x7FFF: -32753; a point at y = 0x50 is not
     * below the wrapped bottom: 0x7FFF */
    {.name = "record height 32767, y 0x10..0x100, point y -32600: the wrapped top -32753", .pos = {0, -32600, 0}, .tile34 = 1, BT, .rec = {RH(32767, BOXY(0x10, 0x100, 0, 0))}, .ret = -32753, .fe = 0},
    {.name = "the same with the point y 0x50: above the wrapped bottom: 0x7FFF", .pos = {0, 0x50, 0}, .tile34 = 1, BT, .rec = {RH(32767, BOXY(0x10, 0x100, 0, 0))}, .ret = 0x7FFF, .fe = 0},
    /* the box tests of the upper nibbles (indices 4..7), the box [-5, 5] x [-5, 5] around the record origin, the part y 0x10..0x100 (point y 0x50: the part's top 0x10 wins when the box is
     * taken), the offsets S+0x124.. cleared (so the trimmed box is the test's own cut): the type 0x40 test (Map_clip_wall_right_bottom, x to the cut right edge xr = x1 - ((py - y0) * dx) / dy + 4,
     * y to yb = y1 - ((px - x0) * dy) / dx + 4: at (0, 0) both 4), 0x50 (Map_clip_wall_left_bottom: xl = x0 + (...) - 4 = -4, yb = 4), 0x60 (Map_clip_diamond, the diamond: at (1, 3) the cuts cx = 3, cy = 1 give
     * [-2, 2] x [-4, 4]), 0x70 (Map_clip_octagon, the octagon: at (1, 1) cx = cy = 1 (the 5793 / 4096 scaling), grown by 2 (53 / 256 of 10) and clamped: F0 = -5, F8 = 5, FC = 5, but F4 = -6, since the
     * asm keeps the low cut when the low edge is not above it). A point on a cut edge is rejected: no part runs, 0x7FFF, the window unchanged */
    {.name = "type 0x40 (EA10): point (0, 0): the right and bottom edges cut to 4", .pos = {0, 0x50, 0}, .tile34 = 1, BT, TR(-5, -5, 4, 4), .rec = {R1(0, BOXY(0x10, 0x100, 0x40, 0))}, .ret = 0x10, .fe = 0},
    {.name = "type 0x40: point (4, 0) on the cut right edge: rejected, 0x7FFF", .pos = {4, 0x50, 0}, .tile34 = 1, .rec = {R1(0, BOXY(0x10, 0x100, 0x40, 0))}, .ret = 0x7FFF, .fe = 0xA6},
    {.name = "type 0x40: point (0, 4) on the cut bottom edge: rejected", .pos = {0, 0x50, 4}, .tile34 = 1, .rec = {R1(0, BOXY(0x10, 0x100, 0x40, 0))}, .ret = 0x7FFF, .fe = 0xA6},
    {.name = "type 0x45 (EA10, the flip mode; the offsets are zero): the same cut, the part's diagonal 0x45: box[4] = 0x100 - 240 * 10 / 10 = 0x10, marker 7", .pos = {0, 0x50, 0}, .tile34 = 1, BT,
     TR(-5, -5, 4, 4), .rec = {R1(0, BOXY(0x10, 0x100, 0x45, 0))}, .ret = 0x10, .fe = 7},
    {.name = "type 0x50 (ECD0): point (0, 0): the left and bottom edges cut to -4 and 4", .pos = {0, 0x50, 0}, .tile34 = 1, BT, TR(-4, -5, 5, 4), .rec = {R1(0, BOXY(0x10, 0x100, 0x50, 0))}, .ret = 0x10, .fe = 0},
    {.name = "type 0x50: point (0, 4): on the cut bottom edge yb = 4 (and on the cut left edge xl = 0): rejected", .pos = {0, 0x50, 4}, .tile34 = 1, .rec = {R1(0, BOXY(0x10, 0x100, 0x50, 0))}, .ret = 0x7FFF, .fe = 0xA6},
    {.name = "type 0x55 (ECD0, the flip mode): the same cut, the part's diagonal 0x55: marker 5", .pos = {0, 0x50, 0}, .tile34 = 1, BT, TR(-4, -5, 5, 4), .rec = {R1(0, BOXY(0x10, 0x100, 0x55, 0))},
     .ret = 0x10, .fe = 5},
    {.name = "type 0x60 (EF90, the diamond): point (1, 3): the box cut to [-2, 2] x [-4, 4]", .pos = {1, 0x50, 3}, .tile34 = 1, BT, TR(-2, -4, 2, 4), .rec = {R1(0, BOXY(0x10, 0x100, 0x60, 0))},
     .ret = 0x10, .fe = 0},
    {.name = "type 0x60: point (2, 3) on the cut edge x = 2: rejected", .pos = {2, 0x50, 3}, .tile34 = 1, .rec = {R1(0, BOXY(0x10, 0x100, 0x60, 0))}, .ret = 0x7FFF, .fe = 0xA6},
    {.name = "type 0x70 (F150, the octagon): point (1, 1): the cut box, grown and clamped", .pos = {1, 0x50, 1}, .tile34 = 1, BT, TR(-5, -6, 5, 5), .rec = {R1(0, BOXY(0x10, 0x100, 0x70, 0))},
     .ret = 0x10, .fe = 0},
    {.name = "type 0x70: point (1, 3), cuts cx = 4, cy = 1: the point is on the cut edge x = 1: rejected", .pos = {1, 0x50, 3}, .tile34 = 1, .rec = {R1(0, BOXY(0x10, 0x100, 0x70, 0))}, .ret = 0x7FFF, .fe = 0xA6},
    {.name = "record height -32768, y -16..32767, point y -100: the top wraps to 32752, the bottom is -1: 32752", .pos = {0, -100, 0}, .tile34 = 1, BT,
     .rec = {RH(-32768, BOXY(-16, 32767, 0, 0))}, .ret = 32752, .fe = 0},
};

typedef struct {
    unsigned n_cases, n_flat, n_pos, n_l4, n_l8, n_boxes_taken, n_boxes_far, n_parts2, n_lowered, n_unchanged, n_hi_edge, n_src[3], n_empty, nib_tested[8], nib_taken[8];
} Counts;
static Counts ct;
static unsigned fx_fail;

static void fill_scratch(void) {
    u32 k;

    for (k = SP_LO; k < SP_LO + SP_LEN; k++)
        g_scratch[k] = 0xA6;
}

/* the 8 bytes of the argument: x, y, z, 0x1234 as little-endian halfwords */
static void lit_args(const s16 *pos, u8 *out) {
    u16 v[4];

    v[0] = (u16)pos[0];
    v[1] = (u16)pos[1];
    v[2] = (u16)pos[2];
    v[3] = 0x1234;
    memcpy(out, v, 8);
}

/* the expected scratchpad window of a fixture row, written from the asm's description above: the initial window `init` (the 0xA6 fill, the scene's bytes, the
 * argument where `src` puts it) with exactly these changes, every other byte as it was: for a tile above 0 the point copy S+0xC0..0xC7 (x, y, z, 0x1234), the
 * three words S+0x124, 0x128, 0x12C cleared (so the offset halfword S+0x12E too), the trimmed box S+0xF0 / 0xF4 = -5, S+0xF8 / 0xFC = 5 when a box test accepted
 * a box, and the marker byte S+0xFE when a part ran; a flat floor changes nothing */
static void build_want(const Fx *fx, const u8 *init, u8 *want) {
    u8 lit[8];
    u32 k;
    int j;

    memcpy(want, init, SP_LEN);
    if (fx->tile34 <= 0)
        return;
    lit_args(fx->pos, lit);
    for (k = 0; k < 8; k++)
        want[0xC0 + k - SP_LO] = lit[k];
    for (k = 0x124; k < 0x130; k++)
        want[k - SP_LO] = 0;
    if (fx->box_taken) {
        static const s16 dflt[4] = {-5, -5, 5, 5}; /* S+0xF0, 0xF4, 0xF8, 0xFC */
        static const u32 at4[4] = {0xF0, 0xF4, 0xF8, 0xFC};

        for (j = 0; j < 4; j++) {
            u16 h = (u16)(fx->has_tr ? fx->tr[j] : dflt[j]);

            want[at4[j] - SP_LO] = (u8)h;
            want[at4[j] + 1 - SP_LO] = (u8)(h >> 8);
        }
    }
    if (fx->fe != 0xA6)
        want[0xFE - SP_LO] = fx->fe;
}

/* whole RAM and scratchpad: the base (pattern fill), the entry image of a run, the results of the C and the model, the literal image, a flawed model's result */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static unsigned rej[F_NFLAW], flawruns[F_NFLAW];
static unsigned n_far, n_far_ok, n_untouched;

/* the literal expectation of the bytes the function does not store to: the whole RAM, and the scratchpad outside the window 0x30..0x13F, equal the entry image */
static int untouched_ok(const FmImg *e, const FmImg *c) {
    return memcmp(e->ram, c->ram, PS1_RAM_SIZE) == 0 && memcmp(e->scr, c->scr, SP_LO) == 0 &&
           memcmp(e->scr + SP_LO + SP_LEN, c->scr + SP_LO + SP_LEN, PS1_SCRATCH_SIZE - SP_LO - SP_LEN) == 0;
}

/* a flawed model on the entry image: rejected when its result or its whole image differs from the C's (im_c, ret); the entry image is put back */
static void run_flawed(const u8 *argp, s32 ret, int f) {
    static Stat st;
    s32 fret;

    memset(&st, 0, sizeof(st));
    flaw = f;
    fret = model(argp, &st);
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (fret != ret || !fm_equal(&im_f, &im_c))
        rej[f]++;
}

/* runs the model and the C on the same input (a fixture row also against its literal result and image); `argp` is where the 8 argument bytes lie. The entry image is the whole RAM and
 * scratchpad as the caller set them; it is put back after the model and after the C. */
static void run_one(const Fx *fx, const char *what, const s16 *pos, u8 *argp, int with_flaws) {
    static Stat st;
    static u8 want_win[SP_LEN];
    u8 lit[8];
    s32 ret, mret;
    int ok, f;

    lit_args(pos, lit);
    fm_save(&im_entry);
    memset(&st, 0, sizeof(st));
    flaw = F_NONE;
    mret = model(argp, &st);
    fm_save(&im_m);
    fm_load(&im_entry);
    ret = Map_ground_height((s16 *)argp);
    fm_save(&im_c);
    fm_load(&im_entry);
    ok = ret == mret && fm_equal(&im_c, &im_m);
    if (!ok) {
        fprintf(stderr, "Map_ground_height %s: result %d model %d\n", what, (int)ret, (int)mret);
        (void)fm_cmp(what, "the C", &im_m, &im_c);
    }
    FT_CHECK(ok);
    /* everything but the window stays as it was: RAM completely (the scene, the argument), the scratchpad outside 0x30..0x13F */
    ok = untouched_ok(&im_entry, &im_c) && untouched_ok(&im_entry, &im_m);
    if (!ok)
        fprintf(stderr, "Map_ground_height %s: a byte outside the scratchpad window 0x30..0x13F changed\n", what);
    n_untouched += ok;
    FT_CHECK(ok);
    if (st.flat == 0) {
        /* what the function itself leaves when it gets past the flat floor, whatever the scene: the point copy (the whole argument, from the literal bytes)
         * and the three cleared words */
        ok = memcmp(im_c.scr + 0xC0, lit, 8) == 0 && rd32(im_c.scr + 0x124) == 0 && rd32(im_c.scr + 0x128) == 0 && rd32(im_c.scr + 0x12C) == 0;
        FT_CHECK(ok);
    } else {
        FT_CHECK(memcmp(im_c.scr, im_entry.scr, PS1_SCRATCH_SIZE) == 0); /* a flat floor leaves the scratchpad untouched */
    }
    if (fx != NULL) {
        ok = mret == fx->ret && ret == fx->ret && im_c.scr[0xFE] == fx->fe;
        if (!ok) {
            fprintf(stderr, "Map_ground_height fixture \"%s\": model %d C %d want %d; S+0xFE = 0x%02X want 0x%02X\n", what, (int)mret, (int)ret, (int)fx->ret, im_c.scr[0xFE], fx->fe);
            fx_fail++;
        }
        FT_CHECK(ok);
        /* the whole RAM and scratchpad against the literal image (the entry image + the described changes of the window), for the model and for the C */
        fm_copy(&im_want, &im_entry);
        build_want(fx, im_entry.scr + SP_LO, want_win);
        memcpy(im_want.scr + SP_LO, want_win, SP_LEN);
        ok = !fm_cmp(what, "the model", &im_want, &im_m) && !fm_cmp(what, "the C", &im_want, &im_c);
        if (!ok)
            fx_fail++;
        FT_CHECK(ok);
        FT_CHECK(fi_control(want_win, im_c.scr + SP_LO, im_m.scr + SP_LO, SP_LEN));
        /* the far stray stores (RAM +0x1F0010, scratchpad +0x1F00) in both results must be rejected by the literal image */
        n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
    } else {
        ct.n_cases++;
        ct.n_flat += st.flat > 0;
        ct.n_pos += mret > 0;
        ct.n_l4 += st.l4 > 0;
        ct.n_l8 += st.l8 > 0;
        ct.n_boxes_taken += st.boxes_taken > 0;
        ct.n_boxes_far += st.boxes_tested > st.boxes_taken;
        ct.n_parts2 += st.parts_run > 1;
        ct.n_lowered += st.lowered > 0;
        ct.n_unchanged += st.flat == 0 && mret == 0x7FFF;
        for (f = 0; f < 8; f++) {
            ct.nib_tested[f] += (unsigned)st.nib_tested[f];
            ct.nib_taken[f] += (unsigned)st.nib_taken[f];
        }
        ct.n_src[argp == ps1ram + ARGS ? 0 : argp == ps1ram + ARGS + 1 ? 1 : 2]++;
        if (ct.n_cases % 8 == 0) {
            fm_copy(&im_want, &im_m); /* the model's image as the reference: the same far stray stores in both results must differ from it */
            n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
        }
    }
    if (with_flaws) {
        for (f = F_NONE + 1; f < F_NFLAW; f++)
            run_flawed(argp, ret, f);
    }
}

static void fx_list(TsList *l, const FxRec *f, int taken) {
    int b, j;

    l->nbox = taken ? f->nbox : 1;
    for (b = 0; b < l->nbox; b++) {
        TsBox *t = &l->box[b];
        const FxBox *x = taken ? &f->box[b] : &(const FxBox){-5, 5, -5, 5, 1, {P(0x0D, 0x4000)}}; /* the decoy: a part of the shape 0x0D, y 0 .. 0 */

        t->x0 = (u16)x->x0;
        t->x1 = (u16)x->x1;
        t->z0 = (u16)x->z0;
        t->z1 = (u16)x->z1;
        t->cnt = x->cnt;
        for (j = 0; j < 2; j++) {
            t->part[j].y0 = (u16)x->part[j].y0;
            t->part[j].y1 = (u16)x->part[j].y1;
            t->part[j].type = x->part[j].type;
            t->part[j].param = x->part[j].param;
        }
    }
}

/* the argument at the place `src` says (0 ARGS, 1 ARGS + 1, 2 S+0xBC), and the pointer to it */
static u8 *put_args(const s16 *pos, int src) {
    u8 lit[8], *p = src == 0 ? ps1ram + ARGS : src == 1 ? ps1ram + ARGS + 1 : g_scratch + 0xBC;

    lit_args(pos, lit);
    memcpy(p, lit, 8);
    return p;
}

static void fx_run(const Fx *x) {
    static TsScene s;
    int r;

    memset(&s, 0, sizeof(s));
    s.orgx = ORG;
    s.orgz = ORG;
    s.tile[34] = x->tile34;
    for (r = 1; r <= 2; r++) {
        const FxRec *f = &x->rec[r - 1];
        TsRec *q = &s.rec[r];

        q->hi = f->hi != 0 || f->nbox != 0 || f->use_l4 ? f->hi : 0x80;
        q->flags = f->flags != 0 ? f->flags : f->use_l4 ? 1 : 0;
        q->org[1] = (u16)f->oy;
        fx_list(f->use_l4 ? &q->l4 : &q->l8, f, 1);
        fx_list(f->use_l4 ? &q->l8 : &q->l4, f, 0);
        if (f->nbox == 0 && !f->use_l4) {
            q->l8.nbox = 0; /* the empty list row */
        }
    }
    set_table(&s);
    fill_scratch();
    ts_write(&s);
    run_one(x, x->name, x->pos, put_args(x->pos, x->src), 1);
}

/* a height: mostly small, often at the ends of the signed halfword (where the record height plus a part's y wraps), so the boundary is crossed in both directions */
static s32 edge_h(void) {
    static const s16 e[] = {0, 1, -1, 20, -20, 32767, -32768, 32747, 32748, -32748, 32700, -32700};
    u32 r = rng() % 6;

    if (r < 3)
        return rnd(-100, 100);
    if (r == 3)
        return e[rng() % (sizeof(e) / sizeof(e[0]))];
    if (r == 4)
        return 32767 - rnd(0, 100);
    return -32768 + rnd(0, 100);
}

static void gen_case(TsScene *s, s16 *pos) {
    int i, r, b, j;
    s32 px, pz, cx, cz;

    memset(s, 0, sizeof(*s));
    px = rnd(-0x3F0, 0x3F0);
    pz = rnd(-0x3F0, 0x3F0);
    s->orgx = (u8)(61 + (int)(rng() % 3));
    s->orgz = (u8)(61 + (int)(rng() % 3));
    pos[0] = (s16)px;
    pos[1] = (s16)rnd(-0x800, 0x200);
    pos[2] = (s16)pz;
    for (i = 0; i < TS_W * TS_H; i++) {
        u32 t = rng() % 20;

        s->tile[i] = t < 8 ? 0 : t < 12 ? (s16)(0x8000 | (rng() & 0x7FFF)) : (s16)(1 + (int)(rng() % TS_MAXREC));
    }
    for (r = 1; r <= TS_MAXREC; r++) {
        TsRec *q = &s->rec[r];

        q->org[0] = (u16)(px + rnd(-20, 20));
        q->org[1] = (u16)edge_h();
        ct.n_hi_edge += (s16)q->org[1] >= 32000 || (s16)q->org[1] <= -32000;
        q->org[2] = (u16)(pz + rnd(-20, 20));
        q->flags = (u16)((rng() % 2 ? (rng() % 3 == 0 ? 1u << (rng() % 12) : (u32)rnd(1, 0xFFF)) : 0u) | (rng() & 0xF000u));
        q->hi = (u8)(rng() % 2 ? 0x80 : rng() % 0x80);
        for (j = 0; j < 2; j++) {
            TsList *l = j ? &q->l8 : &q->l4;

            l->nbox = (int)(rng() % 3);
            for (b = 0; b < l->nbox; b++) {
                TsBox *x = &l->box[b];
                int far = rng() % 5 == 0, k;

                /* an extent of at least 8 around the point (the box tests and the shapes divide by it); `far` boxes lie 0x400 to the right */
                x->x0 = (u16)(px - (s16)q->org[0] + rnd(-30, -8) + (far ? 0x400 : 0));
                x->x1 = (u16)(px - (s16)q->org[0] + rnd(8, 30) + (far ? 0x400 : 0));
                x->z0 = (u16)(pz - (s16)q->org[2] + rnd(-30, -8));
                x->z1 = (u16)(pz - (s16)q->org[2] + rnd(8, 30));
                x->cnt = 1 + (int)(rng() % TS_MAXPART);
                if (x->cnt > TS_MAXPART)
                    x->cnt = TS_MAXPART;
                for (k = 0; k < TS_MAXPART; k++) {
                    x->part[k].y0 = (u16)edge_h();
                    x->part[k].y1 = (u16)edge_h();
                    x->part[k].type = (u16)((rng() % 8) * 16 + rng() % 16); /* the box tests 0..7 (types 0x00..0x7F; the 16-entry window past 7 is not in the scene) */
                    if (rng() % 3 == 0)
                        x->part[k].type = (u16)(0x0C + (rng() % 2));
                    x->part[k].param = (u16)((rng() & 0xBFFF) | (rng() % 2 ? 0x4000 : 0));
                }
            }
        }
    }
    /* the point's own cell: mostly a record (the walk happens), sometimes a flat floor or empty */
    cx = ((px + 0x8000) >> 9) - s->orgx;
    cz = ((pz + 0x8000) >> 9) - s->orgz;
    if (cx >= 0 && cx < TS_W && cz >= 0 && cz < TS_H && rng() % 5 != 0)
        s->tile[cx + cz * TS_W] = (s16)(1 + (int)(rng() % TS_MAXREC));
    if (rng() % 2 == 0) { /* the point's height inside a record's own y range */
        pos[1] = (s16)((s16)s->rec[1 + (int)(rng() % TS_MAXREC)].org[1] + rnd(-100, 100));
    }
    set_table(s);
}

static void run_case(void) {
    static TsScene s;
    s16 pos[3];
    char what[32];
    int src = (int)(rng() % 8);

    src = src < 6 ? 0 : 2; /* mostly the plain place, sometimes the overlapping one (an odd address would fault the original's halfword loads) */
    gen_case(&s, pos);
    fill_scratch();
    ts_write(&s);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what, pos, put_args(pos, src), ct.n_cases < 1200);
}

void functest_Map_ground_height(void) {
    static FmImg saved;
    int i, f;
    unsigned row_far, row_far_ok;

    pc_r4_install(&r4_t);
    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++) {
        fx_run(&fixtures[i]);
        fm_load(&im_base);
    }
    FT_CHECK(fx_fail == 0);
    row_far = n_far;
    row_far_ok = n_far_ok;
    FT_CHECK(row_far == 2 * (sizeof(fixtures) / sizeof(fixtures[0])) && row_far_ok == row_far);
    for (i = 0; i < 4000; i++) {
        run_case();
        fm_load(&im_base);
    }
    FT_CHECK(ct.n_flat > 300 && ct.n_pos > 100 && ct.n_unchanged > 100);
    FT_CHECK(ct.n_l4 > 300 && ct.n_l8 > 300);
    FT_CHECK(ct.n_boxes_taken > 500 && ct.n_boxes_far > 300 && ct.n_parts2 > 200 && ct.n_lowered > 500);
    for (i = 0; i < 8; i++)
        FT_CHECK(ct.nib_taken[i] > 100 && ct.nib_tested[i] > ct.nib_taken[i] + 30);
    FT_CHECK(ct.n_hi_edge > 1000 && ct.n_src[2] > 200);
    FT_CHECK(n_untouched == ct.n_cases + sizeof(fixtures) / sizeof(fixtures[0]) && n_far > 500 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Map_ground_height: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Map_ground_height: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", (unsigned)(sizeof(fixtures) / sizeof(fixtures[0])), ct.n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    printf("Map_ground_height: box tests accepted / tested by the first part's type nibble:");
    for (i = 0; i < 8; i++)
        printf(" %u/%u", ct.nib_taken[i], ct.nib_tested[i]);
    printf("\n");
    fm_load(&saved);
    pc_r4_install(NULL);
}
