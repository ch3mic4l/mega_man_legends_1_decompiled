/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived grid cells, tile bits, record offsets and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `Map_probe_trigger_part` (src/main/collide_moji_hud.c): the collision probe of a point (stage rung of `build/pc/fncov/default.json`,
 * the callee of Actor_action_step). The callee chain is the production one, nothing is replaced: Map_cells_around_point, Map_tile_by_index, Map_cell_index, the box tests
 * through the table Map_box_tests as the game has it (the indices 0 and 1 Map_clip_box, 2 Map_clip_wall_right_top, 3 Map_clip_wall_left_top, all C; 4..7 the asm functions, not
 * registered: the scenes use only the types 0x00..0x3F, so a call to one would abort) and Map_part_slope_height (C). The asm is read from Map_probe_trigger_part.s of the matching
 * build's split. S is the scratchpad, R the record table at S+0x4C:
 *
 *   - the 8 bytes at the argument are copied to S+0xC0; n = Map_cells_around_point(S+0xC0, 0); then the words S+0x124, 0x128, 0x12C are zeroed (after the call); n == 0
 *     returns 0; the cells are walked from the last listed to the first (s5 = n - 1 down to 0);
 *   - a cell with tile = Map_tile_by_index(cell) <= 0 (the signed halfword): when cell == Map_cell_index(S+0xC0) and the halfword S+0xC2 equals
 *     ~((tile & 0x1F00) >> 1) - (halfword S+0x12E) the result is 0 at once; else on to the next cell;
 *   - a tile > 0 selects the 12-byte record R + tile * 12 (position halfwords +0, +2, +4, flags +6, the word at +8): its low 24 bits address a chain block
 *     whose word +4 (when the flags' low 12 bits are nonzero) or +8 addresses the box list; boxes are 0x10 bytes (halfwords x0 x1 z0 z1, the part list address at
 *     +8, the count at +0xC) and the list ends at a box whose +8 is zero (a list with none is skipped). Per box: box[0..1] = record +0 plus x0, x1, box[2..3] =
 *     record +4 plus z0, z1, the type a1 = the first part's halfword +4; the test word Map_box_tests + ((a1 & 0xF0) >> 2) is called with (box, a1); a zero answer goes on
 *     to the next box; else per part (8 bytes: halfwords y0 y1 type param): box[4] = record +2 plus y0, box[5] = record +2 plus y1, Map_part_slope_height(box, the part's
 *     type) (a do-while over the box's count), then when the part's param has 0x4000 and the byte D_800B5224 is 0 and the byte S+0xFE is not 0 the result is
 *     that byte (signed); else on;
 *   - after the last cell the result is 0.
 *
 * Two independent expectations: (1) the truth table `fixtures` (literal scenes, the expected result, the marker byte S+0xFE (what Map_part_slope_height leaves) and the
 * complete expected scratchpad window 0x30..0x13F: `build_want` takes the initial window (the 0xA6 fill, the scene's bytes) and applies only the changes the
 * description above lists: the point copy S+0xC0..0xC7, the cell list S+0x118, the three words S+0x124/0x128/0x12C cleared (which also clears the offset halfword
 * S+0x12E: the flat-floor test reads 0 there), the trimmed box S+0xF0/0xF4 = -5, S+0xF8/0xFC = 5 when a box test accepted a box, the marker; every other byte
 * stays as it was, so a collateral store of the C is a difference; the markers of the shapes 0x0C / 0x0D at x = z = 0 of a box [-5, 5]: 1 and 4, and the ramp
 * type 8's marker (1 when 10 < the part's height difference as halfwords, else 0) are derived from Map_part_slope_height's own doc and code); (2) `model()`, the asm's
 * code above with its own registers (the box pointer pair s1/s4, the cell s5, the parts s0/s2/s3) over the bytes of ps1ram and the scratchpad, run on the same
 * input before the C: the result and the whole window; for every fixture row the model must equal the literal row and image, and the C too. The collateral-store
 * control (`fi_control`, fullimg.h) applies one stray store to both results of every fixture row: they stay equal, the literal image must reject them.
 * The argument's 8 bytes lie at ARGS (aligned), at ARGS + 1 (odd) and on S+0xBC (overlapping the copy's destination S+0xC0): both words are loaded before either
 * store, so the copy is the whole argument; fixtures with literal images pin all three and the random cases use them too.
 * Random scenes (seeded): positions, grids of tiles (empty, positive, negative), records with a list in either slot, boxes around the point or away from it, parts
 * of the shapes 0x00..0x3F, D_800B5224 zero or not, the record height and the parts' y0 / y1 half the time at the ends of the signed halfword (the sum wraps; the
 * fixtures give the exact crossing: height 32747 / 32748, -32768, with y0 = 0, y1 = 20 and the type 8 marker). Named paths are counted and asserted. The scene is
 * only read (checked). Hand mutations of the C under test that this test fails are listed in the commit (the copy's second word read after the first store; the
 * record's height dropped from the part heights).
 * What no scene can show, and why: the own cell (list index 0: Map_cells_around_point lists the cell of the point first, the three neighbours after it) is walked
 * LAST, so the flat-floor return of 0 and its conditions (tile <= 0, the cell equals the point's cell, the height formula) make the same result as walking on
 * and ending at 0; they are covered by the model-equals-C comparison only. The records' height is visible only through the wrapped difference of box[4] and box[5]
 * (Map_part_slope_height works on that difference, and the stack box is not read back): the fixtures above pin it. The random domain's bounds: positions within +-0x3F0
 * on a 16 x 16 grid whose origin is 61..63; the records' x / z within 20 of the point, boxes of extent 8..30 (the box tests divide by it); the box test
 * indices 0..3 (the asm tests 4..7 are not reachable: the types are below 0x40); a random part's heights within 100 of 0 or of an end of the halfword. */
#include "functest.h"
#include "actorhit.h"
#include "fullimg.h"
#include "trigscene.h"

#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "r4.h"

#include <stdio.h>
#include <string.h>

s32 Map_probe_trigger_part(SVECTOR *pos);
s32 Map_cells_around_point(SVECTOR *, s32);
s32 Map_tile_by_index(s32 cell);
s32 Map_cell_index(s16 *point);
s32 Map_clip_box(s16 *box, s32 unused_type);
s32 Map_clip_wall_right_top(s16 *box, s32 type);
s32 Map_clip_wall_left_top(s16 *box, s32 type);
typedef s32 BoxFn(s16 *box, s32 type);

#define SP_LO 0x30u
#define SP_LEN 0x110u
#define ARGS 0x00123000u
#define F5224 0x000B5224u
#define ORG 62

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box},
    {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))Map_clip_wall_right_top},
    {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))Map_clip_wall_left_top},
};
static const char *const r4_n[] = {"Map_clip_box", "Map_clip_wall_right_top", "Map_clip_wall_left_top"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 3, NULL, 0};

/* Map_box_tests as the game has it: the asm box tests of the indices 4..7 are not registered, a scene that reached one would abort */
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

static u32 rng_state = 0x4AF28u;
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
/* a PS1 address (KSEG0, KUSEG or a bare 24-bit one) into ps1ram */
static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}

typedef struct {
    int cells, parts_run, boxes_tested, boxes_taken, flat, l4, l8, stop, blocked_b5224, blocked_marker;
} Stat;

/* the asm, with its registers: s5 the cell index, s1 the tile, then s4 / s1 the box and its part-list word, s2 / s0 / s3 the part walk */
static s32 model(const u8 *src, Stat *st) {
    u8 *sc = g_scratch;
    u16 sp20[3];
    s16 sp10[6];
    s32 s5, s1, v0;
    u32 p0, p4;

    memcpy(&p0, src, 4); /* lwl/lwr of both words first, then the two stores (the source may lie on 0xBC..0xC3) */
    /* PS1-layout: point */
    memcpy(&p4, src + 4, 4);
    wr32(sc, 0xC0, p0);
    wr32(sc, 0xC4, p4);
    s5 = Map_cells_around_point((SVECTOR *)(sc + 0xC0), 0); /* PS1-layout */
    wr32(sc, 0x124, 0);
    wr32(sc, 0x128, 0);
    wr32(sc, 0x12C, 0);
    if (s5 == 0)
        return 0;
    s5 -= 1;
    for (;;) {
        /* PS1-layout: scratchpad */
        s16 cell = (s16)rd16s(sc + 0x118 + s5 * 2);
        s16 t = Map_tile_by_index(cell);

        s1 = t;
        st->cells++;
        if (s1 <= 0) {
            /* PS1-layout: scratchpad */
            s32 s0 = (s16)rd16s(sc + 0x118 + s5 * 2);

            /* PS1-layout: scratchpad */
            if (s0 == Map_cell_index((s16 *)(sc + 0xC0))) {
                s32 want = ~(((u32)s1 & 0x1F00u) >> 1);
                /* PS1-layout: scratchpad */
                s32 v1 = rd16s(sc + 0x12E);
                /* PS1-layout: scratchpad */
                s32 a0 = rd16s(sc + 0xC2);

                if (a0 == want - v1) {
                    st->flat++;
                    return 0;
                }
            }
        } else {
            /* PS1-layout: scratchpad */
            u32 a1 = rd32(sc + 0x4C) + (u32)(s1 * 2 + s1) * 4u;
            u32 v1 = rd32(at(a1) + 8) & PSX_TAG_ADDR_MASK;
            u32 s4, s1p;
            u32 b;

            if ((rd16u(at(a1) + 6) & 0xFFF) != 0) {
                s4 = rd32(at(v1) + 4);
                st->l4++;
            } else {
                s4 = rd32(at(v1) + 8);
                st->l8++;
            }
            sp20[0] = (u16)rd16u(at(a1) + 0);
            sp20[1] = (u16)rd16u(at(a1) + 2);
            sp20[2] = (u16)rd16u(at(a1) + 4);
            if (rd32(at(s4) + 8) != 0) {
                s1p = s4 + 8;
                for (;;) {
                    u32 s2 = rd32(at(s1p));
                    u32 a1t = rd16u(at(s2) + 4);
                    u32 fn = Map_box_tests[(a1t & 0xF0u) >> 4];

                    sp10[0] = (s16)(sp20[0] + rd16u(at(s4) + 0));
                    sp10[1] = (s16)(sp20[0] + rd16u(at(s1p - 6)));
                    sp10[2] = (s16)(sp20[2] + rd16u(at(s1p - 4)));
                    sp10[3] = (s16)(sp20[2] + rd16u(at(s1p - 2)));
                    st->boxes_tested++;
                    v0 = PS1_FN(BoxFn, fn)(sp10, (s32)a1t);
                    if (v0 != 0) {
                        s32 s3 = (s32)rd32(at(s1p) + 4);
                        u32 s0 = s2 + 6;

                        st->boxes_taken++;
                        do {
                            sp10[4] = (s16)(sp20[1] + rd16u(at(s2) + 0));
                            sp10[5] = (s16)(sp20[1] + rd16u(at(s0 - 4)));
                            Map_part_slope_height(sp10, (u16)rd16u(at(s0 - 2)));
                            st->parts_run++;
                            if ((rd16u(at(s0)) & 0x4000u) != 0) {
                                if ((s8)ps1ram[F5224] == 0) {
                                    /* PS1-layout: scratchpad */
                                    v0 = (s8)sc[0xFE];
                                    if (v0 != 0) {
                                        st->stop++;
                                        return v0;
                                    }
                                    st->blocked_marker++;
                                } else {
                                    st->blocked_b5224++;
                                }
                            }
                            s0 += 8;
                            s3 -= 1;
                            s2 += 8;
                        } while (s3 != 0);
                    }
                    s1p += 0x10;
                    b = rd32(at(s1p));
                    s4 += 0x10;
                    if (b == 0)
                        break;
                }
            }
        }
        v0 = s5;
        s5 -= 1;
        if (v0 == 0)
            return 0;
    }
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
} FxRec;
typedef struct {
    const char *name;
    s16 pos[3]; /* x, y, z of the point */
    s16 w12e;
    u8 b5224;
    s16 tile[4]; /* the cells 34, 33, 18, 17 */
    FxRec rec[2]; /* records 1, 2 */
    s32 ret;
    u8 fe; /* the byte S+0xFE afterwards (0xA6 when never written) */
    u8 box_taken; /* a box test accepted a box (the point strictly inside x and z of [-5, 5]): S+0xF0, 0xF4, 0xF8, 0xFC = -5, -5, 5, 5 */
    u8 ncell; /* the cells Map_cells_around_point lists at S+0x118 (halfwords), in the order the corners are tried (the list is walked from its last entry) */
    s16 cells[4];
    int src; /* where the 8 bytes of the argument lie: 0 at ARGS, 1 at ARGS + 1 (odd), 2 at S+0xBC (overlapping the copy's destination S+0xC0) */
} Fx;

/* a box around the point (x = z = 0) holding the given parts; the shapes 0x0C / 0x0D give the markers 1 / 4 there */
#define P(type, param) {-5, 5, (type), (param)}
#define PY(y0, y1, type, param) {(y0), (y1), (type), (param)}
#define BOX1(type, param) {-5, 5, -5, 5, 1, {P(type, param)}}
#define BOXY(y0, y1, type, param) {-5, 5, -5, 5, 1, {PY(y0, y1, type, param)}}
#define BOX2(t0, p0, t1, p1) {-5, 5, -5, 5, 2, {P(t0, p0), P(t1, p1)}}
#define BOXFAR(type, param) {0x400, 0x40A, -5, 5, 1, {P(type, param)}}
#define R1(l4, ...) {.use_l4 = (l4), .hi = 0x80, .nbox = 1, .box = {__VA_ARGS__}}

/* the cells the probe lists (S+0x118): the point (0, 0) tries the corners in the order 34, 33, 18, 17; a cell is listed when its tile is not 0; the point (x, -2) in the order 18, 17, 34, 33 */
#define NC .ncell = 0
#define C34 .ncell = 1, .cells = {34}
#define C17 .ncell = 1, .cells = {17}
#define C34_17 .ncell = 2, .cells = {34, 17}
/* a box test accepted a box: the halfwords S+0xF0, 0xF4 = -5 and 0xF8, 0xFC = 5 (Map_clip_box's trimmed box [-5, 5] x [-5, 5]) */
#define BT .box_taken = 1
#define RH(oy_, ...) {.use_l4 = 0, .hi = 0x80, .nbox = 1, .box = {__VA_ARGS__}, .oy = (oy_)}

static const Fx fixtures[] = {
    {.name = "no cells: nothing run", .pos = {0, 0x40, 0}, NC, .ret = 0, .fe = 0xA6},
    {.name = "a flat floor at the point's cell, y = -0x181: result 0", .pos = {0, -0x181, 0}, .tile = {(s16)0x8300}, C34, .ret = 0, .fe = 0xA6},
    {.name = "a flat floor, y off by one: on, nothing else listed: 0", .pos = {0, -0x180, 0}, .tile = {(s16)0x8300}, C34, .ret = 0, .fe = 0xA6},
    {.name = "flat floor with the offset 12E = 0x10 (cleared before the walk): y = -0x191", .pos = {0, -0x191, 0}, .w12e = 0x10, .tile = {(s16)0x8300}, C34, .ret = 0, .fe = 0xA6},
    {.name = "cell 17: part 0x0C, no flag: marker 1 left, result 0", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX1(0x0C, 0))}, .ret = 0, .fe = 1},
    {.name = "cell 17: part 0x0C flagged 0x4000: result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX1(0x0C, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "flagged, D_800B5224 = 1: result 0, marker 1", .pos = {0, 0, 0}, .b5224 = 1, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX1(0x0C, 0x4000))}, .ret = 0, .fe = 1},
    {.name = "flagged, D_800B5224 = 0x80 (negative byte): result 0", .pos = {0, 0, 0}, .b5224 = 0x80, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX1(0x0C, 0x4000))}, .ret = 0, .fe = 1},
    {.name = "flagged, the marker is 0 (shape 0x07): result 0, marker 0", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX1(0x07, 0x4000))}, .ret = 0, .fe = 0},
    {.name = "flag bits other than 0x4000 do not stop (0xBFFF)", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX1(0x0C, 0xBFFF))}, .ret = 0, .fe = 1},
    {.name = "shape 0x0D, flagged: marker 4 is the result", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX1(0x0D, 0x4000))}, .ret = 4, .fe = 4},
    {.name = "the box 0x400 to the right: the test answers 0, no part runs", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, .rec = {R1(0, BOXFAR(0x0C, 0x4000))}, .ret = 0, .fe = 0xA6},
    {.name = "two parts, the first flagged: the second does not run, result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX2(0x0C, 0x4000, 0x0D, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "two parts, D_800B5224 = 1: both run, the second's marker 4 stays, result 0", .pos = {0, 0, 0}, .b5224 = 1, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {R1(0, BOX2(0x0C, 0x4000, 0x0D, 0x4000))}, .ret = 0, .fe = 4},
    {.name = "two parts, the first unflagged: the second (flagged, marker 4) is the result", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX2(0x0C, 0, 0x0D, 0x4000))}, .ret = 4, .fe = 4},
    {.name = "two cells, 17 and 34: the cell listed last (17) is walked first: result 1", .pos = {0, 0, 0}, .tile = {2, 0, 0, 1}, C34_17, BT,
     .rec = {R1(0, BOX1(0x0C, 0x4000)), R1(0, BOX1(0x0D, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "two cells, 17 unflagged, 34 flagged: the walk goes on to 34: result 4", .pos = {0, 0, 0}, .tile = {2, 0, 0, 1}, C34_17, BT,
     .rec = {R1(0, BOX1(0x0C, 0)), R1(0, BOX1(0x0D, 0x4000))}, .ret = 4, .fe = 4},
    {.name = "the flags' low bits nonzero: the list at the chain's +4 (the decoy at +8 has marker 4)", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(1, BOX1(0x0C, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "the flags zero: the list at +8 (the decoy at +4 has marker 1)", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {R1(0, BOX1(0x0D, 0x4000))}, .ret = 4, .fe = 4},
    {.name = "two boxes: the first far (the test 0), the second taken: result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 2, .box = {BOXFAR(0x0D, 0x4000), BOX1(0x0C, 0x4000)}}}, .ret = 1, .fe = 1},
    {.name = "two boxes: the first taken but unflagged (marker 4), the second flagged (marker 1): result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 2, .box = {BOX1(0x0D, 0), BOX1(0x0C, 0x4000)}}}, .ret = 1, .fe = 1},
    {.name = "the record word's high byte 0 (a bare 24-bit address): the same result", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {{.use_l4 = 0, .hi = 0, .nbox = 1, .box = {BOX1(0x0C, 0x4000)}}}, .ret = 1, .fe = 1},
    {.name = "an empty list: skipped, 0", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 0}}, .ret = 0, .fe = 0xA6},
    /* the argument's 8 bytes at an odd address, and on the scratchpad's 0xBC..0xC3 (overlapping the copy's destination 0xC0..0xC7): both words are loaded
     * before either is stored (the asm: lwl/lwr x4, then two sw), so the copy at 0xC0 is the whole argument whatever its place. The point is (0, 0x0102, -2): the
     * second word (z = -2, the pad 0x1234) would be the first word's again if it were read after the first store */
    {.name = "odd source (ARGS + 1): shape 0x07 flagged: 0, marker 0, the point copied whole", .pos = {0, 0x0102, -2}, .src = 1, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {R1(0, BOX1(0x07, 0x4000))}, .ret = 0, .fe = 0},
    {.name = "odd source (ARGS + 1): shape 0x0C flagged at the origin: result 1", .pos = {0, 0x0102, 0}, .src = 1, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {R1(0, BOX1(0x0C, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "source on S+0xBC (overlapping 0xC0): shape 0x07 flagged: 0, marker 0, z = -2 kept", .pos = {0, 0x0102, -2}, .src = 2, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {R1(0, BOX1(0x07, 0x4000))}, .ret = 0, .fe = 0},
    {.name = "source on S+0xBC: shape 0x0D flagged at the origin: result 4", .pos = {0, 0x0102, 0}, .src = 2, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {R1(0, BOX1(0x0D, 0x4000))}, .ret = 4, .fe = 4},
    /* signed heights: the part's box heights are the record's height (+2) plus y0 / y1 as halfwords. Type 8 at the point (0, 0): den = 10, h = a2, q = a3 - a2
     * (halfwords), the marker is 1 when 10 < q. A record at height 32767 with y0 = 0, y1 = 20: a3 = 32787 wraps to -32749, q = -65516: marker 0 (result 0);
     * the record at height 0: q = 20: marker 1 (result 1). The boundary: height 32747 gives a3 = 32767, q = 20 (marker 1); 32748 wraps, q = -65516 (0).
     * At the low end: height -32768 with y0 = 0, y1 = 20: q = 20 (1); with y0 = -20, y1 = 0: a2 = -32788 wraps to 32748, a3 = -32768, q = -65516 (0) */
    {.name = "record height 32767, part y 0..20, type 8, flagged: a3 wraps, q < 0: result 0, marker 0", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {RH(32767, BOXY(0, 20, 8, 0x4000))}, .ret = 0, .fe = 0},
    {.name = "the same with the record height 0: q = 20: result 1, marker 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {RH(0, BOXY(0, 20, 8, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "record height 32747: a3 = 32767 does not wrap: result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {RH(32747, BOXY(0, 20, 8, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "record height 32748: a3 wraps: result 0, marker 0", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {RH(32748, BOXY(0, 20, 8, 0x4000))}, .ret = 0, .fe = 0},
    {.name = "record height -32768, y 0..20: q = 20: result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT, .rec = {RH(-32768, BOXY(0, 20, 8, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "record height -32768, y -20..0: a2 wraps to 32748, q < 0: result 0, marker 0", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, C17, BT,
     .rec = {RH(-32768, BOXY(-20, 0, 8, 0x4000))}, .ret = 0, .fe = 0},
};


typedef struct {
    unsigned n_cases, n_nonzero, n_zero, n_cells2, n_l4, n_l8, n_stop, n_flat, n_boxes_taken, n_boxes_far, n_parts2, n_blocked_b5224, n_blocked_marker, n_tile_neg, n_marker, n_src[3], n_hi_edge;
} Counts;
static Counts ct;
static unsigned fx_fail;

static void fill_scratch(void) {
    u32 k;

    for (k = SP_LO; k < SP_LO + SP_LEN; k++)
        g_scratch[k] = 0xA6;
}

static const char *diff_bytes(const u8 *a, const u8 *b, u32 lo, u32 len) {
    static char buf[64];
    u32 k;

    for (k = lo; k < lo + len; k++)
        if (a[k] != b[k]) {
            snprintf(buf, sizeof(buf), "scratchpad 0x%X (0x%02X vs 0x%02X)", k, a[k], b[k]);
            return buf;
        }
    return NULL;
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
 * argument where `src` puts it) with exactly these changes, every other byte as it was: the point copy S+0xC0..0xC7 (x, y, z, 0x1234), the cell list S+0x118
 * (n halfwords), the three words S+0x124, 0x128, 0x12C cleared (so the offset halfword S+0x12E too), the trimmed box S+0xF0 / 0xF4 = -5, S+0xF8 / 0xFC = 5 when
 * a box test accepted a box, and the marker byte S+0xFE when a part ran */
static void build_want(const Fx *fx, const u8 *init, u8 *want) {
    u8 lit[8];
    u32 k;
    int j;

    memcpy(want, init, SP_LEN);
    lit_args(fx->pos, lit);
    for (k = 0; k < 8; k++)
        want[0xC0 + k - SP_LO] = lit[k];
    for (j = 0; j < fx->ncell; j++) {
        want[0x118 + 2 * j - SP_LO] = (u8)((u16)fx->cells[j] & 0xFF);
        want[0x119 + 2 * j - SP_LO] = (u8)((u16)fx->cells[j] >> 8);
    }
    for (k = 0x124; k < 0x130; k++)
        want[k - SP_LO] = 0;
    if (fx->box_taken) {
        static const u8 halves[4][2] = {{0xFB, 0xFF}, {0xFB, 0xFF}, {0x05, 0x00}, {0x05, 0x00}}; /* S+0xF0, 0xF4, 0xF8, 0xFC */
        static const u32 at4[4] = {0xF0, 0xF4, 0xF8, 0xFC};

        for (j = 0; j < 4; j++) {
            want[at4[j] - SP_LO] = halves[j][0];
            want[at4[j] + 1 - SP_LO] = halves[j][1];
        }
    }
    if (fx->fe != 0xA6)
        want[0xFE - SP_LO] = fx->fe;
}

/* runs the model and the C on the same input (a fixture row also against its literal result and image); `argp` is where the 8 argument bytes lie */
static void run_one(const Fx *fx, const char *what, const s16 *pos, u8 *argp) {
    static u8 area_before[TS_AREA_LEN], sc_in[SP_LEN], sc_model[SP_LEN], sc_c[SP_LEN], want[SP_LEN];
    static Stat st;
    u8 args0[16], lit[8];
    const char *d;
    s32 ret, mret;
    int ok;

    lit_args(pos, lit);
    memcpy(args0, ps1ram + ARGS, 16);
    memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(sc_in, g_scratch + SP_LO, SP_LEN);
    memset(&st, 0, sizeof(st));
    mret = model(argp, &st);
    memcpy(sc_model, g_scratch + SP_LO, SP_LEN);
    memcpy(g_scratch + SP_LO, sc_in, SP_LEN);
    ret = Map_probe_trigger_part((SVECTOR *)argp);
    memcpy(sc_c, g_scratch + SP_LO, SP_LEN);
    d = diff_bytes(sc_c, sc_model, 0, SP_LEN);
    ok = ret == mret && d == NULL;
    if (!ok)
        fprintf(stderr, "Map_probe_trigger_part %s: result %d model %d; %s differs\n", what, (int)ret, (int)mret, d != NULL ? d : "nothing");
    FT_CHECK(ok);
    FT_CHECK(memcmp(ps1ram + TS_AREA, area_before, TS_AREA_LEN) == 0);
    FT_CHECK(memcmp(ps1ram + ARGS, args0, 16) == 0);
    /* what the function itself leaves, whatever the scene: the point copy (the whole argument, from the literal bytes) and the three cleared words */
    ok = memcmp(g_scratch + 0xC0, lit, 8) == 0 && rd32(g_scratch + 0x124) == 0 && rd32(g_scratch + 0x128) == 0 && rd32(g_scratch + 0x12C) == 0;
    FT_CHECK(ok);
    if (fx != NULL) {
        ok = mret == fx->ret && ret == fx->ret && g_scratch[0xFE] == fx->fe;
        if (!ok) {
            fprintf(stderr, "Map_probe_trigger_part fixture \"%s\": model %d C %d want %d; S+0xFE = 0x%02X want 0x%02X\n", what, (int)mret, (int)ret, (int)fx->ret, g_scratch[0xFE],
                    fx->fe);
            fx_fail++;
        }
        FT_CHECK(ok);
        /* the whole window against the literal image (initial snapshot + the described changes), for the model and for the C */
        build_want(fx, sc_in, want);
        ok = !fi_cmp(what, "the model", want, sc_model, SP_LO, SP_LEN) && !fi_cmp(what, "the C", want, sc_c, SP_LO, SP_LEN);
        if (!ok)
            fx_fail++;
        FT_CHECK(ok);
        FT_CHECK(fi_control(want, sc_c, sc_model, SP_LEN));
    } else {
        ct.n_cases++;
        ct.n_nonzero += mret != 0;
        ct.n_zero += mret == 0;
        ct.n_cells2 += st.cells > 1;
        ct.n_l4 += st.l4 > 0;
        ct.n_l8 += st.l8 > 0;
        ct.n_stop += st.stop > 0;
        ct.n_flat += st.flat > 0;
        ct.n_boxes_taken += st.boxes_taken > 0;
        ct.n_boxes_far += st.boxes_tested > st.boxes_taken;
        ct.n_parts2 += st.parts_run > 1;
        ct.n_blocked_b5224 += st.blocked_b5224 > 0;
        ct.n_blocked_marker += st.blocked_marker > 0;
        ct.n_marker += g_scratch[0xFE] != 0xA6;
        ct.n_src[argp == ps1ram + ARGS ? 0 : argp == ps1ram + ARGS + 1 ? 1 : 2]++;
    }
}

static void fx_list(TsList *l, const FxRec *f, int taken) {
    int b, j;

    l->nbox = taken ? f->nbox : 1;
    for (b = 0; b < l->nbox; b++) {
        TsBox *t = &l->box[b];
        const FxBox *x = taken ? &f->box[b] : &(const FxBox){-5, 5, -5, 5, 1, {P(0x0D, 0x4000)}};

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
    static const int cell[4] = {34, 33, 18, 17};
    int i, r;

    memset(&s, 0, sizeof(s));
    s.orgx = ORG;
    s.orgz = ORG;
    for (i = 0; i < 4; i++)
        s.tile[cell[i]] = x->tile[i];
    for (r = 1; r <= 2; r++) {
        const FxRec *f = &x->rec[r - 1];
        TsRec *q = &s.rec[r];

        q->hi = f->hi != 0 || f->nbox != 0 || f->use_l4 ? f->hi : 0x80;
        q->flags = f->use_l4 ? 1 : 0;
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
    wr16(g_scratch, 0x12E, (u32)x->w12e);
    ps1ram[F5224] = x->b5224;
    run_one(x, x->name, x->pos, put_args(x->pos, x->src));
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

static void gen_case(TsScene *s, s16 *pos, u8 *b5224, s16 *w12e) {
    int i, r, b, j;
    s32 px, pz;

    memset(s, 0, sizeof(*s));
    px = rnd(-0x3F0, 0x3F0);
    pz = rnd(-0x3F0, 0x3F0);
    s->orgx = (u8)(61 + (int)(rng() % 3));
    s->orgz = (u8)(61 + (int)(rng() % 3));
    pos[0] = (s16)px;
    pos[1] = (s16)rnd(-0x800, 0x200);
    pos[2] = (s16)pz;
    *b5224 = rng() % 4 == 0 ? (u8)(rng() | 1) : 0;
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
        q->flags = (u16)((rng() % 2 ? (u32)rnd(1, 0xFFF) : 0u) | (rng() & 0xF000u));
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
                    x->part[k].type = (u16)((rng() % 4) * 16 + rng() % 16); /* the box tests 0..3: the real ones */
                    if (rng() % 3 == 0)
                        x->part[k].type = (u16)(0x0C + (rng() % 2));
                    x->part[k].param = (u16)((rng() & 0xBFFF) | (rng() % 2 ? 0x4000 : 0));
                }
            }
        }
    }
    *w12e = (s16)rnd(-4, 4);
    if (rng() % 3 == 0) { /* the point stands exactly on a flat floor of its own cell, the other cells mostly hold records */
        s32 cx = ((px + 0x8000) >> 9) - s->orgx, cz = ((pz + 0x8000) >> 9) - s->orgz;

        if (cx >= 0 && cx < TS_W && cz >= 0 && cz < TS_H) {
            s16 t = rng() % 4 == 0 ? (s16)0 : (s16)(0x8000 | (rng() & 0x7FFF));

            for (i = 0; i < TS_W * TS_H; i++)
                if (rng() % 3 != 0)
                    s->tile[i] = (s16)(1 + (int)(rng() % TS_MAXREC));
            s->tile[cx + cz * TS_W] = t;
            pos[1] = (s16)(~((t & 0x1F00) >> 1) - *w12e);
        }
    } else if (rng() % 2 == 0) { /* the point's height inside a record's own y range: the shapes clip by it */
        pos[1] = (s16)((s16)s->rec[1 + (int)(rng() % TS_MAXREC)].org[1] + rnd(-100, 100));
    }
    set_table(s);
}

static void run_case(void) {
    static TsScene s;
    s16 pos[3], w12e;
    u8 b5224;
    char what[32];
    int src = (int)(rng() % 8);

    src = src < 6 ? 0 : src - 5; /* mostly the plain place, sometimes the odd one and the overlapping one */
    gen_case(&s, pos, &b5224, &w12e);
    fill_scratch();
    ts_write(&s);
    wr16(g_scratch, 0x12E, (u32)w12e);
    ps1ram[F5224] = b5224;
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what, pos, put_args(pos, src));
}

void functest_Map_probe_trigger_part(void) {
    int i;
    u32 old_table[8];
    u8 old_sc[SP_LEN], old_area[TS_AREA_LEN], old_args[16], old_f;

    pc_r4_install(&r4_t);
    memcpy(old_table, Map_box_tests, sizeof(old_table));
    memcpy(old_sc, g_scratch + SP_LO, SP_LEN);
    memcpy(old_area, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(old_args, ps1ram + ARGS, 16);
    old_f = ps1ram[F5224];
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    for (i = 0; i < 4000; i++)
        run_case();
    FT_CHECK(ct.n_nonzero > 200 && ct.n_zero > 500 && ct.n_cells2 > 500);
    FT_CHECK(ct.n_l4 > 300 && ct.n_l8 > 300 && ct.n_stop > 200 && ct.n_flat > 5);
    FT_CHECK(ct.n_boxes_taken > 500 && ct.n_boxes_far > 300 && ct.n_parts2 > 200);
    FT_CHECK(ct.n_blocked_b5224 > 20 && ct.n_blocked_marker > 20 && ct.n_marker > 500);
    FT_CHECK(ct.n_hi_edge > 1000 && ct.n_src[1] > 200 && ct.n_src[2] > 200);
    memcpy(Map_box_tests, old_table, sizeof(old_table));
    memcpy(g_scratch + SP_LO, old_sc, SP_LEN);
    memcpy(ps1ram + TS_AREA, old_area, TS_AREA_LEN);
    memcpy(ps1ram + ARGS, old_args, 16);
    ps1ram[F5224] = old_f;
    pc_r4_install(NULL);
}
