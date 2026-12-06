/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived grid cells, record offsets, scratchpad offsets and expected values of the truth table. */
/* Equivalence test of the FAKEMATCH(ps1-split) `Map_wall_probe` (MC-Q1, user 2026-12-04: the point copy through PS1_COPY_OVERLAP; the scratchpad-0xBC rows exercise the overlap) (src/main/game_800485E4.c): the wall probe of a point (the callee of Map_wall_probe_actor, which Actor_try_ledge_step
 * calls: stage rung of `build/pc/fncov/default.json`). The callee chain is the production one, nothing is replaced: Map_cells_around_point, Map_tile_by_index, Map_set_probe_vector,
 * Pool_class_of_id and Map_part_slope_height, all C. The asm is read from Map_wall_probe.s of the matching build's split. S is the scratchpad, R the record table at S+0x4C:
 *
 *   - the best starts at -0x7FFF, or 0x7FFF when `dir` has the bit 2; the 8 bytes at the first argument are copied to S+0xC0 (both words loaded before either is
 *     stored); n = Map_cells_around_point(S+0xC0, 0); Map_set_probe_vector(vec) puts the vector's three words at S+0x124, 0x128, 0x12C (zeros for NULL); flip = 0x8000 when
 *     Pool_class_of_id(arg3) is 0, else 0; n == 0 returns the best at once; the cells are walked from the last listed to the first;
 *   - a cell with tile = Map_tile_by_index(cell) <= 0 is skipped; a positive tile selects the 12-byte record R + tile * 12 (position halfwords +0, +2, +4, flags +6, the
 *     word at +8: its low 24 bits address a chain block whose word +4 (when the flags' low 12 bits are nonzero) or +8 addresses the box list); boxes are 0x10 bytes
 *     (halfwords x0 x1 z0 z1, the part list address at +8, the count at +0xC), the list ends at a box whose +8 is zero (a list with none is skipped);
 *   - per box: box[0] = record x + x0 - [S+0x126], box[1] = record x + x1 - [S+0x124], box[2] = record z + z0 - [S+0x12A], box[3] = record z + z1 - [S+0x128]
 *     (halfwords, the sums wrap); the box is taken when dir is 0 or 2 and box[0] < the halfword S+0xC0 < box[1], or dir is 1 or 3 and box[2] < the halfword S+0xC4 <
 *     box[3] (strict), or dir is any other value (negative, 4 and up: always); a box not taken runs no part;
 *   - per part (8 bytes: halfwords y0 y1 type param; a do-while over the box's count): skipped when the param has a bit of (flip ^ 0x8000); else box[4] = record
 *     height (+2) + y0, box[5] = record height + y1, Map_part_slope_height(box, type) (the marker S+0xFE), and when box[4] < the halfword S+0xC2 < box[5] (strict) the best
 *     moves: dir 0: to box[3] when best < box[3] and box[2] < S+0xC4; dir 1: to box[1] when best < box[1] and box[0] < S+0xC0; dir 2: to box[2] when box[2] < best and
 *     S+0xC4 < box[3]; dir 3: to box[0] when box[0] < best and S+0xC0 < box[1]; any other dir: not at all;
 *   - the result is the best.
 *
 * Two independent expectations: (1) the truth table `fixtures` (literal scenes, the expected result, the marker byte S+0xFE (what Map_part_slope_height leaves) and the
 * complete expected scratchpad window 0x30..0x13F: `build_want` takes the initial window (the 0xA6 fill, the scene's bytes) and applies only the changes the
 * description above lists: the point copy S+0xC0..0xC7, the cell list S+0x118, the vector's words at S+0x124..0x12F (zeros without a vector), the marker; every
 * other byte stays as it was, so a collateral store of the C is a difference; the markers of the shapes 0x0C / 0x0D at x = z = 0 of a box [-5, 5]: 1 and 4 are
 * derived from Map_part_slope_height's own doc and code); (2) `model()`, the asm's code above with its own registers (s4 the best, s7 the cell index, s5 / s1 the box and its
 * part-list word, s2 / s0 / s6 the part walk, t1 the flip) over the bytes of ps1ram and the scratchpad, run on the same input before the C: the result and the
 * whole window; for every fixture row the model must equal the literal row and image, and the C too. The collateral-store control (`fi_control`, fullimg.h)
 * applies one stray store to both results of every fixture row: they stay equal, the literal image must reject them. The model-only control (`model_controls`):
 * every fixture row is run through the actual row runner with each of several deliberately wrong models (the production C and the literal row unchanged); the
 * runner must reject every one. The argument's 8 bytes lie at ARGS (aligned), at ARGS + 1 (odd) and on S+0xBC (overlapping the copy's destination S+0xC0): both words
 * are loaded before either store; fixtures with literal images pin all three (the point z is read from the second word) and the random cases use them too.
 * Random scenes (seeded): positions, grids of tiles (empty, positive, negative), records with a list in either slot, boxes around the point or away from it (the
 * point strictly inside or not), parts of the shapes the markers know and unknown ones, the vector NULL or with small halfwords, `dir` 0..3 mostly and sometimes
 * -3..7, `arg3` in both classes of Pool_class_of_id, record heights and parts' heights at the ends of the signed halfword half the time. Named paths are counted and
 * asserted. The scene is only read (checked). The random domain's bounds (no division by zero in Map_part_slope_height, which divides by the box's extents): the boxes'
 * extents are 16..60 before the vector's halfwords (each -4..4) take at most 8 off, so every extent stays at least 8; positions within +-0x3F0.
 * What no scene can show, and why: the do-while over a part count of 0 (it would loop 2^32 times; the generators give counts from 1); a function pointer is never
 * called (the asm has no box-test table: the types only reach Map_part_slope_height). */
#include "functest.h"
#include "actorhit.h"
#include "fullimg.h"
#include "vec3i.h"
#include "trigscene.h"

#include "psyq/libgte.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

s32 Map_wall_probe(u8 *pos, s32 *vec, s32 dir, u32 arg3);
s32 Map_cells_around_point(SVECTOR *, s32);
s32 Map_tile_by_index(s32 arg0);
s32 Pool_class_of_id(u32 arg0);

#define SP_LO 0x30u
#define SP_LEN 0x110u
#define ARGS 0x00123000u
#define ORG 62

static u32 rng_state = 0x497CCu;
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
/* the decoy of the record slot 0 (the record of a tile of 0, which the walk must skip): a box that holds every point with a part that holds every height, in both lists
 * (the scene writer leaves slot 0 empty); a walk that took a tile of 0 for a record would find it */
static void put_decoy0(void) {
    TsList l;

    memset(&l, 0, sizeof(l));
    l.nbox = 1;
    l.box[0].x0 = (u16)-0x2000;
    l.box[0].x1 = 0x2000;
    l.box[0].z0 = (u16)-0x2000;
    l.box[0].z1 = 0x2000;
    l.box[0].cnt = 1;
    l.box[0].part[0].y0 = (u16)-0x4000;
    l.box[0].part[0].y1 = 0x4000;
    ts_put32(TS_CELLS + 8, TS_CHAIN);
    ts_put32(TS_CHAIN + 4, PS1_KSEG0_BASE + ts_list_off(0, 0));
    ts_put32(TS_CHAIN + 8, PS1_KSEG0_BASE + ts_list_off(0, 1));
    ts_write_list(&l, ts_list_off(0, 0), 0, 0);
    ts_write_list(&l, ts_list_off(0, 1), 0, 1);
}

/* a PS1 address (KSEG0, KUSEG or a bare 24-bit one) into ps1ram */
static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}

typedef struct {
    int cells, boxes_in, boxes_out, parts_run, parts_flag, parts_ymiss, upd[4], upd_other, l4, l8;
} Stat;

/* wrong-model switches of the model-only control (0 = the right model) */
static int model_wrong;

/* the asm, with its registers */
static s32 model(const u8 *src, const s32 *vec, s32 s3, u8 arg3, Stat *st) {
    u8 *sc = g_scratch;
    u16 sp20[3];
    s16 sp10[6];
    s32 s4, s7, t1, n;
    u32 p0, p4;

    s4 = (s3 & 2) != 0 ? 0x7FFF : -0x7FFF;
    if (model_wrong == 3)
        s4 = -s4;
    memcpy(&p0, src, 4); /* lwl/lwr of both words first, then the two stores (the source may lie on 0xBC..0xC3) */
    memcpy(&p4, src + 4, 4);
    wr32(sc, 0xC0, p0);
    if (model_wrong == 8)
        memcpy(&p4, src + 4, 4);
    wr32(sc, 0xC4, p4);
    s7 = Map_cells_around_point((SVECTOR *)(sc + 0xC0), 0); /* PS1-layout */
    Map_set_probe_vector((Vec3i *)vec);
    t1 = (Pool_class_of_id(arg3) == 0) << 15;
    if (model_wrong == 1)
        t1 ^= 0x8000;
    if (s7 == 0)
        return s4;
    n = s7;
    s7 -= 1;
    for (;;) {
        s16 cell = (s16)rd16s(sc + 0x118 + (model_wrong == 7 ? n - 1 - s7 : s7) * 2);
        s32 v1 = Map_tile_by_index(cell);

        st->cells++;
        if (v1 > 0) {
            u32 a1 = rd32(sc + 0x4C) + (u32)(v1 * 2 + v1) * 4u;
            u32 w = rd32(at(a1) + 8) & 0x00FFFFFFu; /* the record word's 24-bit chain address (no ordering-table link) */
            u32 s5, s1;

            if (((rd16u(at(a1) + 6) & 0xFFF) != 0) != (model_wrong == 9)) {
                s5 = rd32(at(w) + 4);
                st->l4++;
            } else {
                s5 = rd32(at(w) + 8);
                st->l8++;
            }
            sp20[0] = (u16)rd16u(at(a1) + 0);
            sp20[1] = (u16)rd16u(at(a1) + 2);
            sp20[2] = (u16)rd16u(at(a1) + 4);
            if (rd32(at(s5) + 8) != 0) {
                s1 = s5 + 8;
                for (;;) {
                    u32 s2 = rd32(at(s1));
                    int taken;

                    sp10[0] = (s16)(sp20[0] + rd16u(at(s5) + 0) - (model_wrong == 6 ? 0 : rd16u(sc + 0x126)));
                    sp10[1] = (s16)(sp20[0] + rd16u(at(s1 - 6)) - rd16u(sc + 0x124));
                    sp10[2] = (s16)(sp20[2] + rd16u(at(s1 - 4)) - rd16u(sc + 0x12A));
                    sp10[3] = (s16)(sp20[2] + rd16u(at(s1 - 2)) - rd16u(sc + 0x128));
                    /* the asm's compare chain on s3: 1 -> z test; < 2: 0 -> x test, else (negative) always; 2 -> x test; 3 -> z test; else always */
                    if (s3 == 1 || s3 == 3) {
                        s32 c4 = rd16s(sc + 0xC4);

                        taken = sp10[2] < c4 && c4 < sp10[3];
                    } else if (s3 == 0 || s3 == 2) {
                        s32 c0 = rd16s(sc + 0xC0);

                        taken = sp10[0] < c0 && c0 < sp10[1];
                    } else {
                        taken = 1;
                    }
                    if (model_wrong == 2)
                        taken = 1;
                    if (taken) {
                        s32 s6 = (s32)rd32(at(s1) + 4);
                        u32 s0 = s2 + 4;

                        st->boxes_in++;
                        do {
                            if ((rd16u(at(s0) + 2) & ((u32)t1 ^ 0x8000u)) == 0) {
                                s32 c2;

                                sp10[4] = (s16)(sp20[1] + rd16u(at(s2) + 0));
                                sp10[5] = (s16)(sp20[1] + rd16u(at(s0 - 2)));
                                Map_part_slope_height(sp10, (u16)rd16u(at(s0)));
                                st->parts_run++;
                                c2 = rd16s(sc + 0xC2);
                                if ((model_wrong == 4 ? sp10[4] <= c2 : sp10[4] < c2) && c2 < sp10[5]) {
                                    s32 a0;

                                    if (s3 == 1) {
                                        a0 = sp10[1];
                                        if (s4 < a0 && sp10[0] < rd16s(sc + 0xC0)) {
                                            s4 = a0;
                                            st->upd[1]++;
                                        }
                                    } else if (s3 == 0) {
                                        a0 = sp10[3];
                                        if (s4 < a0 && (model_wrong == 5 || sp10[2] < rd16s(sc + 0xC4))) {
                                            s4 = a0;
                                            st->upd[0]++;
                                        }
                                    } else if (s3 == 2) {
                                        a0 = sp10[2];
                                        if (a0 < s4 && rd16s(sc + 0xC4) < sp10[3]) {
                                            s4 = a0;
                                            st->upd[2]++;
                                        }
                                    } else if (s3 == 3) {
                                        a0 = sp10[0];
                                        if (a0 < s4 && rd16s(sc + 0xC0) < sp10[1]) {
                                            s4 = a0;
                                            st->upd[3]++;
                                        }
                                    } else {
                                        st->upd_other++;
                                    }
                                } else {
                                    st->parts_ymiss++;
                                }
                            } else {
                                st->parts_flag++;
                            }
                            s0 += 8;
                            s6 -= 1;
                            s2 += 8;
                        } while (s6 != 0);
                    } else {
                        st->boxes_out++;
                    }
                    s1 += 0x10;
                    s5 += 0x10;
                    if (rd32(at(s1)) == 0)
                        break;
                }
            }
        }
        {
            s32 v0 = s7;

            s7 -= 1;
            if (v0 == 0)
                return s4;
        }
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
    s16 ox, oy, oz; /* the record's position halfwords (0 unless the row says) */
} FxRec;
typedef struct {
    const char *name;
    s16 pos[3]; /* x, y, z of the point */
    int hasvec;
    u32 vw[3]; /* the vector's words (S+0x124, 0x128, 0x12C): each two halfwords, low first */
    s32 dir;
    u8 arg3;
    s16 tile[4]; /* the cells 34, 33, 18, 17 */
    FxRec rec[2]; /* records 1, 2 */
    s32 ret;
    u8 fe; /* the byte S+0xFE afterwards (0xA6 when never written) */
    u8 ncell; /* the cells Map_cells_around_point lists at S+0x118 (halfwords), in the order the corners are tried (the list is walked from its last entry) */
    s16 cells[4];
    int src; /* where the 8 bytes of the argument lie: 0 at ARGS, 1 at ARGS + 1 (odd), 2 at S+0xBC (overlapping the copy's destination S+0xC0) */
} Fx;

/* the standard box [-5, 5] x [-5, 5] with the part heights [-5, 5] */
#define P(type, param) {-5, 5, (type), (param)}
#define PY(y0, y1, type, param) {(y0), (y1), (type), (param)}
#define BOX(x0, x1, z0, z1, ...) {(x0), (x1), (z0), (z1), 1, {__VA_ARGS__}}
#define BOX2(x0, x1, z0, z1, p0, p1) {(x0), (x1), (z0), (z1), 2, {p0, p1}}
#define SB(type, param) BOX(-5, 5, -5, 5, P(type, param))
#define R1(l4, ...) {.use_l4 = (l4), .hi = 0x80, .nbox = 1, .box = {__VA_ARGS__}}
#define R2(...) {.use_l4 = 0, .hi = 0x80, .nbox = 2, .box = {__VA_ARGS__}}
#define RO(ox_, oy_, oz_, ...) {.use_l4 = 0, .hi = 0x80, .nbox = 1, .box = {__VA_ARGS__}, .ox = (ox_), .oy = (oy_), .oz = (oz_)}
#define NC .ncell = 0
#define C17 .ncell = 1, .cells = {17}
#define C34_17 .ncell = 2, .cells = {34, 17}
#define T17 .tile = {0, 0, 0, 1}
/* one row: the same scene probed in the four directions with the same result for the pair (dir, ret) */
#define ROW(nm, ...) {.name = nm, __VA_ARGS__}

static const Fx fixtures[] = {
    /* n == 0: the best at once; the vector still lands in the window */
    ROW("no cells, dir 0: -0x7FFF", .pos = {0, 0x40, 0}, .dir = 0, NC, .ret = -0x7FFF, .fe = 0xA6),
    ROW("no cells, dir 1: -0x7FFF", .pos = {0, 0x40, 0}, .dir = 1, NC, .ret = -0x7FFF, .fe = 0xA6),
    ROW("no cells, dir 2: 0x7FFF", .pos = {0, 0x40, 0}, .dir = 2, NC, .ret = 0x7FFF, .fe = 0xA6),
    ROW("no cells, dir 3: 0x7FFF", .pos = {0, 0x40, 0}, .dir = 3, NC, .ret = 0x7FFF, .fe = 0xA6),
    ROW("no cells, dir 4: -0x7FFF (bit 1 clear)", .pos = {0, 0x40, 0}, .dir = 4, NC, .ret = -0x7FFF, .fe = 0xA6),
    ROW("no cells, dir 5: -0x7FFF", .pos = {0, 0x40, 0}, .dir = 5, NC, .ret = -0x7FFF, .fe = 0xA6),
    ROW("no cells, dir 6: 0x7FFF (bit 1 set)", .pos = {0, 0x40, 0}, .dir = 6, NC, .ret = 0x7FFF, .fe = 0xA6),
    ROW("no cells, dir -1: 0x7FFF (bit 1 set)", .pos = {0, 0x40, 0}, .dir = -1, NC, .ret = 0x7FFF, .fe = 0xA6),
    ROW("no cells, dir -2: 0x7FFF (bit 1 set)", .pos = {0, 0x40, 0}, .dir = -2, NC, .ret = 0x7FFF, .fe = 0xA6),
    ROW("no cells, dir -3: -0x7FFF (bit 1 clear)", .pos = {0, 0x40, 0}, .dir = -3, NC, .ret = -0x7FFF, .fe = 0xA6),
    ROW("no cells, a vector: its words land at S+0x124.., result -0x7FFF", .pos = {0, 0x40, 0}, .dir = 0, .hasvec = 1, .vw = {0x00030002, 0x00060001, 0x00070004}, NC,
        .ret = -0x7FFF, .fe = 0xA6),
    /* the standard box [-5, 5]^2, one part [-5, 5] of type 0 (marker 0), the point (0, 0, 0): the four directions */
    ROW("dir 0: result the box's z1 = 5", .pos = {0, 0, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("dir 1: result the box's x1 = 5", .pos = {0, 0, 0}, .dir = 1, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("dir 2: result the box's z0 = -5", .pos = {0, 0, 0}, .dir = 2, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -5, .fe = 0),
    ROW("dir 3: result the box's x0 = -5", .pos = {0, 0, 0}, .dir = 3, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -5, .fe = 0),
    /* any other dir: every box taken, every part cut (marker 1 of the shape 0x0C), no move */
    ROW("dir 4: part cut (marker 1), result -0x7FFF", .pos = {0, 0, 0}, .dir = 4, T17, C17, .rec = {R1(0, SB(0x0C, 0))}, .ret = -0x7FFF, .fe = 1),
    ROW("dir 5: part cut, result -0x7FFF", .pos = {0, 0, 0}, .dir = 5, T17, C17, .rec = {R1(0, SB(0x0C, 0))}, .ret = -0x7FFF, .fe = 1),
    ROW("dir 6: part cut, result 0x7FFF", .pos = {0, 0, 0}, .dir = 6, T17, C17, .rec = {R1(0, SB(0x0C, 0))}, .ret = 0x7FFF, .fe = 1),
    ROW("dir 7: part cut, result 0x7FFF", .pos = {0, 0, 0}, .dir = 7, T17, C17, .rec = {R1(0, SB(0x0C, 0))}, .ret = 0x7FFF, .fe = 1),
    ROW("dir -1: part cut, result 0x7FFF", .pos = {0, 0, 0}, .dir = -1, T17, C17, .rec = {R1(0, SB(0x0C, 0))}, .ret = 0x7FFF, .fe = 1),
    ROW("dir -3: part cut, result -0x7FFF", .pos = {0, 0, 0}, .dir = -3, T17, C17, .rec = {R1(0, SB(0x0C, 0))}, .ret = -0x7FFF, .fe = 1),
    ROW("dir 4, the box far to the right: still taken (no range tested), marker 4 of the shape 0x0D", .pos = {0, 0, 0}, .dir = 4, T17, C17,
        .rec = {R1(0, BOX(0x400, 0x40A, -5, 5, P(0x0D, 0)))}, .ret = -0x7FFF, .fe = 4),
    ROW("dir 0, the box far to the right: x range fails, no part runs", .pos = {0, 0, 0}, .dir = 0, T17, C17, .rec = {R1(0, BOX(0x400, 0x40A, -5, 5, P(0x0D, 0)))},
        .ret = -0x7FFF, .fe = 0xA6),
    ROW("dir 1, the box far to the right: z range holds, the part runs (marker 4), x0 = 0x400 not below x: no move", .pos = {0, 0, 0}, .dir = 1, T17, C17,
        .rec = {R1(0, BOX(0x400, 0x40A, -5, 5, P(0x0D, 0)))}, .ret = -0x7FFF, .fe = 4),
    /* the part flags: arg3 class 0 (0..0x0F) skips nothing; any other class skips a part with the bit 0x8000 */
    ROW("param 0x8000, arg3 0: not skipped, result 5, marker 1", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0, T17, C17, .rec = {R1(0, SB(0x0C, 0x8000))}, .ret = 5, .fe = 1),
    ROW("param 0x8000, arg3 0x0F: not skipped", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0x0F, T17, C17, .rec = {R1(0, SB(0x0C, 0x8000))}, .ret = 5, .fe = 1),
    ROW("param 0x8000, arg3 0x10: skipped, nothing runs", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0x10, T17, C17, .rec = {R1(0, SB(0x0C, 0x8000))}, .ret = -0x7FFF,
        .fe = 0xA6),
    ROW("param 0x8000, arg3 0xFF: skipped", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0xFF, T17, C17, .rec = {R1(0, SB(0x0C, 0x8000))}, .ret = -0x7FFF, .fe = 0xA6),
    ROW("param 0x8001, arg3 0x20: skipped", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0x20, T17, C17, .rec = {R1(0, SB(0x0C, 0x8001))}, .ret = -0x7FFF, .fe = 0xA6),
    ROW("param 0x7FFF, arg3 0x20: not skipped", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0x20, T17, C17, .rec = {R1(0, SB(0x0C, 0x7FFF))}, .ret = 5, .fe = 1),
    ROW("param 0x4000, arg3 0x10: not skipped", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0x10, T17, C17, .rec = {R1(0, SB(0x0C, 0x4000))}, .ret = 5, .fe = 1),
    ROW("param 0x0001, arg3 0: not skipped", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0, T17, C17, .rec = {R1(0, SB(0x0C, 1))}, .ret = 5, .fe = 1),
    ROW("two parts [0x0D flagged, 0x0C], arg3 0x10: the first skipped, the second's marker 1 is the last", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0x10, T17, C17,
        .rec = {R1(0, BOX2(-5, 5, -5, 5, P(0x0D, 0x8000), P(0x0C, 0)))}, .ret = 5, .fe = 1),
    ROW("two parts [0x0C, 0x0D flagged], arg3 0x10: the first runs (marker 1), the second skipped", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0x10, T17, C17,
        .rec = {R1(0, BOX2(-5, 5, -5, 5, P(0x0C, 0), P(0x0D, 0x8000)))}, .ret = 5, .fe = 1),
    ROW("two parts [0x0C, 0x0D flagged], arg3 0: both run, the last marker 4", .pos = {0, 0, 0}, .dir = 0, .arg3 = 0, T17, C17,
        .rec = {R1(0, BOX2(-5, 5, -5, 5, P(0x0C, 0), P(0x0D, 0x8000)))}, .ret = 5, .fe = 4),
    /* range boundaries, strict: the box [-5, 5] */
    ROW("dir 0, x = 5: the x range fails (5 < 5), nothing runs", .pos = {5, 0, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0xA6),
    ROW("dir 0, x = 4: in, result 5", .pos = {4, 0, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("dir 0, x = -5: the x range fails (-5 < -5)", .pos = {-5, 0, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0xA6),
    ROW("dir 0, x = -4: in, result 5", .pos = {-4, 0, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("dir 0, z = -5: the part runs but box[2] < z fails (-5 < -5): no move", .pos = {0, 0, -5}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF,
        .fe = 0),
    ROW("dir 0, z = -4: moves to 5", .pos = {0, 0, -4}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("dir 2, x = 5: fails", .pos = {5, 0, 0}, .dir = 2, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 0x7FFF, .fe = 0xA6),
    ROW("dir 2, x = 4: -5", .pos = {4, 0, 0}, .dir = 2, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -5, .fe = 0),
    ROW("dir 2, z = 5: runs but z < box[3] fails (5 < 5): no move", .pos = {0, 0, 5}, .dir = 2, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 0x7FFF, .fe = 0),
    ROW("dir 2, z = 4: moves to -5", .pos = {0, 0, 4}, .dir = 2, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -5, .fe = 0),
    ROW("dir 1, z = 5: the z range fails", .pos = {0, 0, 5}, .dir = 1, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0xA6),
    ROW("dir 1, z = -5: the z range fails", .pos = {0, 0, -5}, .dir = 1, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0xA6),
    ROW("dir 1, z = 4: in, result 5", .pos = {0, 0, 4}, .dir = 1, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("dir 1, x = -5: runs but box[0] < x fails: no move", .pos = {-5, 0, 0}, .dir = 1, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0),
    ROW("dir 3, z = 5: the z range fails", .pos = {0, 0, 5}, .dir = 3, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 0x7FFF, .fe = 0xA6),
    ROW("dir 3, x = 5: runs but x < box[1] fails: no move", .pos = {5, 0, 0}, .dir = 3, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 0x7FFF, .fe = 0),
    ROW("dir 3, x = 4: moves to -5", .pos = {4, 0, 0}, .dir = 3, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -5, .fe = 0),
    /* the height: box[4] < y < box[5], strict */
    ROW("y = 4: in, result 5", .pos = {0, 4, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("y = 5: out (5 < 5), the part ran, no move", .pos = {0, 5, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0),
    ROW("y = -4: in", .pos = {0, -4, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("y = -5: out (-5 < -5)", .pos = {0, -5, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0),
    ROW("dir 2, y = 5: out, result 0x7FFF", .pos = {0, 5, 0}, .dir = 2, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 0x7FFF, .fe = 0),
    ROW("dir 1, y = -5: out", .pos = {0, -5, 0}, .dir = 1, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0),
    ROW("dir 3, y = -5: out", .pos = {0, -5, 0}, .dir = 3, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 0x7FFF, .fe = 0),
    ROW("two parts, the first misses the height (10..20), the second hits: result 5", .pos = {0, 0, 0}, .dir = 0, T17, C17,
        .rec = {R1(0, BOX2(-5, 5, -5, 5, PY(10, 20, 0x0D, 0), PY(-5, 5, 0x0C, 0)))}, .ret = 5, .fe = 1),
    ROW("two parts, the first hits, the second misses: result 5, the second's marker (4) is the last", .pos = {0, 0, 0}, .dir = 0, T17, C17,
        .rec = {R1(0, BOX2(-5, 5, -5, 5, PY(-5, 5, 0x0C, 0), PY(10, 20, 0x0D, 0)))}, .ret = 5, .fe = 4),
    /* the record's height and the parts' heights wrap as halfwords */
    ROW("record height 32760, part 0..20: box[5] wraps to -32756, y = 32765 is not below it: no move", .pos = {0, 32765, 0}, .dir = 0, T17, C17,
        .rec = {RO(0, 32760, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))}, .ret = -0x7FFF, .fe = 0),
    ROW("record height 32747, part 0..20: box[5] = 32767 does not wrap, y = 32760: in, result 5", .pos = {0, 32760, 0}, .dir = 0, T17, C17,
        .rec = {RO(0, 32747, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))}, .ret = 5, .fe = 0),
    ROW("record height 32748, part 0..20: box[5] wraps, y = 32760: out", .pos = {0, 32760, 0}, .dir = 0, T17, C17,
        .rec = {RO(0, 32748, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))}, .ret = -0x7FFF, .fe = 0),
    ROW("record height -32768, part 0..20: y = -32760 in, result 5", .pos = {0, -32760, 0}, .dir = 0, T17, C17,
        .rec = {RO(0, -32768, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))}, .ret = 5, .fe = 0),
    ROW("record x 32765, x0 = 32766, x1 = -32760: box[0] = -5, box[1] = 5 after the wrap: in, result 5", .pos = {0, 0, 0}, .dir = 0, T17, C17,
        .rec = {RO(32765, 0, 0, BOX(32766, -32760, -5, 5, P(0, 0)))}, .ret = 5, .fe = 0),
    ROW("record z 32765, z0 = 32766, z1 = -32760: box[2] = -5, box[3] = 5: dir 2 result -5", .pos = {0, 0, 0}, .dir = 2, T17, C17,
        .rec = {RO(0, 0, 32765, BOX(-5, 5, 32766, -32760, P(0, 0)))}, .ret = -5, .fe = 0),
    ROW("the record's own x, y, z shift the box: record (10, 20, 30), box [-15, -5] x [-35, -25], part y -25..-15, point (-8, -20, -28): dir 3 result -15", .pos = {-8, -20, -28},
        .dir = 3, T17, C17, .rec = {RO(10, 20, 30, BOX(-25, -15, -65, -55, PY(-45, -35, 0, 0)))}, .ret = -15, .fe = 0),
    /* the vector's words: box[0] = x + x0 - [0x126], box[1] = x + x1 - [0x124], box[2] = z + z0 - [0x12A], box[3] = z + z1 - [0x128], and Map_part_slope_height takes [0x12E] off
     * box[4] and [0x12C] off box[5] (the type 0 leaves them alone otherwise) */
    ROW("vector word0 = (3 << 16) | 2: box[0] = -8, box[1] = 3: dir 3 result -8", .pos = {0, 0, 0}, .dir = 3, .hasvec = 1, .vw = {0x00030002, 0, 0}, T17, C17,
        .rec = {R1(0, SB(0, 0))}, .ret = -8, .fe = 0),
    ROW("the same, dir 1: result box[1] = 3", .pos = {0, 0, 0}, .dir = 1, .hasvec = 1, .vw = {0x00030002, 0, 0}, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 3, .fe = 0),
    ROW("the same, dir 0, x = 3: the x range fails (3 < 3)", .pos = {3, 0, 0}, .dir = 0, .hasvec = 1, .vw = {0x00030002, 0, 0}, T17, C17, .rec = {R1(0, SB(0, 0))},
        .ret = -0x7FFF, .fe = 0xA6),
    ROW("the same, dir 0, x = 2: in, result 5", .pos = {2, 0, 0}, .dir = 0, .hasvec = 1, .vw = {0x00030002, 0, 0}, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("the same, dir 0, x = -8: fails (-8 < -8), x = -7 would hold", .pos = {-8, 0, 0}, .dir = 0, .hasvec = 1, .vw = {0x00030002, 0, 0}, T17, C17,
        .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0xA6),
    ROW("vector word1 = (6 << 16) | 1: box[2] = -11, box[3] = 4: dir 2 result -11", .pos = {0, 0, 0}, .dir = 2, .hasvec = 1, .vw = {0, 0x00060001, 0}, T17, C17,
        .rec = {R1(0, SB(0, 0))}, .ret = -11, .fe = 0),
    ROW("the same, dir 0: result box[3] = 4", .pos = {0, 0, 0}, .dir = 0, .hasvec = 1, .vw = {0, 0x00060001, 0}, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 4, .fe = 0),
    ROW("the same, dir 1, z = 4: the z range fails (4 < 4)", .pos = {0, 0, 4}, .dir = 1, .hasvec = 1, .vw = {0, 0x00060001, 0}, T17, C17, .rec = {R1(0, SB(0, 0))},
        .ret = -0x7FFF, .fe = 0xA6),
    ROW("the same, dir 1, z = -10: in (-11 < -10), result 5", .pos = {0, 0, -10}, .dir = 1, .hasvec = 1, .vw = {0, 0x00060001, 0}, T17, C17, .rec = {R1(0, SB(0, 0))},
        .ret = 5, .fe = 0),
    ROW("vector word2 = (7 << 16) | 4: box[4] = y0 - 7 = -12, box[5] = y1 - 4 = 1; y = 0: in, result 5", .pos = {0, 0, 0}, .dir = 0, .hasvec = 1, .vw = {0, 0, 0x00070004},
        T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("the same, y = 1: out (1 < 1)", .pos = {0, 1, 0}, .dir = 0, .hasvec = 1, .vw = {0, 0, 0x00070004}, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF, .fe = 0),
    ROW("the same, y = -11: in (-12 < -11)", .pos = {0, -11, 0}, .dir = 0, .hasvec = 1, .vw = {0, 0, 0x00070004}, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = 5, .fe = 0),
    ROW("the same, y = -12: out (-12 < -12)", .pos = {0, -12, 0}, .dir = 0, .hasvec = 1, .vw = {0, 0, 0x00070004}, T17, C17, .rec = {R1(0, SB(0, 0))}, .ret = -0x7FFF,
        .fe = 0),
    /* several boxes: the best keeps the extreme, whatever the order */
    ROW("dir 0, boxes z1 = 8 then 5: 8", .pos = {0, 0, 0}, .dir = 0, T17, C17, .rec = {R2(BOX(-5, 5, -5, 8, P(0, 0)), BOX(-5, 5, -5, 5, P(0, 0)))}, .ret = 8, .fe = 0),
    ROW("dir 0, boxes z1 = 5 then 8: 8", .pos = {0, 0, 0}, .dir = 0, T17, C17, .rec = {R2(BOX(-5, 5, -5, 5, P(0, 0)), BOX(-5, 5, -5, 8, P(0, 0)))}, .ret = 8, .fe = 0),
    ROW("dir 2, boxes z0 = -9 then -5: -9", .pos = {0, 0, 0}, .dir = 2, T17, C17, .rec = {R2(BOX(-5, 5, -9, 5, P(0, 0)), BOX(-5, 5, -5, 5, P(0, 0)))}, .ret = -9, .fe = 0),
    ROW("dir 2, boxes z0 = -5 then -9: -9", .pos = {0, 0, 0}, .dir = 2, T17, C17, .rec = {R2(BOX(-5, 5, -5, 5, P(0, 0)), BOX(-5, 5, -9, 5, P(0, 0)))}, .ret = -9, .fe = 0),
    ROW("dir 1, boxes x1 = 9 then 5: 9", .pos = {0, 0, 0}, .dir = 1, T17, C17, .rec = {R2(BOX(-5, 9, -5, 5, P(0, 0)), BOX(-5, 5, -5, 5, P(0, 0)))}, .ret = 9, .fe = 0),
    ROW("dir 1, boxes x1 = 5 then 9: 9", .pos = {0, 0, 0}, .dir = 1, T17, C17, .rec = {R2(BOX(-5, 5, -5, 5, P(0, 0)), BOX(-5, 9, -5, 5, P(0, 0)))}, .ret = 9, .fe = 0),
    ROW("dir 3, boxes x0 = -9 then -5: -9", .pos = {0, 0, 0}, .dir = 3, T17, C17, .rec = {R2(BOX(-9, 5, -5, 5, P(0, 0)), BOX(-5, 5, -5, 5, P(0, 0)))}, .ret = -9, .fe = 0),
    ROW("dir 3, boxes x0 = -5 then -9: -9", .pos = {0, 0, 0}, .dir = 3, T17, C17, .rec = {R2(BOX(-5, 5, -5, 5, P(0, 0)), BOX(-9, 5, -5, 5, P(0, 0)))}, .ret = -9, .fe = 0),
    ROW("two boxes: the first far (not taken: its marker 4 never written), the second standard with marker 1: result 5, marker 1", .pos = {0, 0, 0}, .dir = 0, T17, C17,
        .rec = {R2(BOX(0x400, 0x40A, -5, 5, P(0x0D, 0)), BOX(-5, 5, -5, 5, P(0x0C, 0)))}, .ret = 5, .fe = 1),
    ROW("two boxes: the first standard with marker 1, the second far with marker 4 not run: marker 1", .pos = {0, 0, 0}, .dir = 0, T17, C17,
        .rec = {R2(BOX(-5, 5, -5, 5, P(0x0C, 0)), BOX(0x400, 0x40A, -5, 5, P(0x0D, 0)))}, .ret = 5, .fe = 1),
    /* the cell walk: from the last listed to the first */
    ROW("cells 34 and 17: 17 is walked first, 34 last (marker 4 of 34's shape 0x0D is the last): result 8", .pos = {0, 0, 0}, .dir = 0, .tile = {2, 0, 0, 1}, C34_17,
        .rec = {R1(0, SB(0x0C, 0)), R1(0, BOX(-5, 5, -5, 8, P(0x0D, 0)))}, .ret = 8, .fe = 4),
    ROW("cells 34 and 17, the shapes swapped: 34 (walked last) has marker 1: result 8", .pos = {0, 0, 0}, .dir = 0, .tile = {2, 0, 0, 1}, C34_17,
        .rec = {R1(0, BOX(-5, 5, -5, 8, P(0x0D, 0))), R1(0, SB(0x0C, 0))}, .ret = 8, .fe = 1),
    ROW("cells 34 (negative tile) and 17: the negative cell is skipped, 17 runs: 5, marker 1", .pos = {0, 0, 0}, .dir = 0, .tile = {(s16)0x8300, 0, 0, 1}, C34_17,
        .rec = {R1(0, SB(0x0C, 0)), R1(0, SB(0x0D, 0))}, .ret = 5, .fe = 1),
    ROW("only a negative tile listed: nothing runs", .pos = {0, 0, 0}, .dir = 0, .tile = {(s16)0x8300, 0, 0, 0}, .ncell = 1, .cells = {34}, .ret = -0x7FFF, .fe = 0xA6),
    /* the list choice and the record word's high byte */
    ROW("the flags' low bits nonzero: the list at the chain's +4 (the decoy at +8 has z1 = 99 and marker 4)", .pos = {0, 0, 0}, .dir = 0, T17, C17,
        .rec = {R1(1, SB(0x0C, 0))}, .ret = 5, .fe = 1),
    ROW("the flags zero: the list at +8 (the decoy at +4)", .pos = {0, 0, 0}, .dir = 0, T17, C17, .rec = {R1(0, SB(0x0C, 0))}, .ret = 5, .fe = 1),
    ROW("the record word's high byte 0 (a bare 24-bit address): the same result", .pos = {0, 0, 0}, .dir = 0, T17, C17,
        .rec = {{.use_l4 = 0, .hi = 0, .nbox = 1, .box = {SB(0x0C, 0)}}}, .ret = 5, .fe = 1),
    ROW("an empty list: skipped", .pos = {0, 0, 0}, .dir = 0, T17, C17, .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 0}}, .ret = -0x7FFF, .fe = 0xA6),
    /* the argument's 8 bytes at an odd address, and on S+0xBC (overlapping the copy's destination 0xC0..0xC7): both words are loaded before either is stored. The point
     * is (0, 0x0102, -2): dir 2 moves to box[2] = -5 only when z = -2 < box[3] = -1; had the second word been read after the first store, z would be x = 0 */
    ROW("aligned source, point (0, 0x0102, -2), box z [-5, -1], dir 2: moves to -5", .pos = {0, 0x0102, -2}, .dir = 2, T17, C17,
        .rec = {R1(0, BOX(-5, 5, -5, -1, PY(0x100, 0x110, 0, 0)))}, .ret = -5, .fe = 0),
    ROW("odd source (ARGS + 1), the same: -5", .pos = {0, 0x0102, -2}, .dir = 2, .src = 1, T17, C17, .rec = {R1(0, BOX(-5, 5, -5, -1, PY(0x100, 0x110, 0, 0)))}, .ret = -5,
        .fe = 0),
    ROW("source on S+0xBC (overlapping 0xC0), the same: -5", .pos = {0, 0x0102, -2}, .dir = 2, .src = 2, T17, C17,
        .rec = {R1(0, BOX(-5, 5, -5, -1, PY(0x100, 0x110, 0, 0)))}, .ret = -5, .fe = 0),
    ROW("source on S+0xBC, dir 0 (the height 0x0102 read from the first word): moves to 5", .pos = {0, 0x0102, -2}, .dir = 0, .src = 2, T17, C17,
        .rec = {R1(0, BOX(-5, 5, -5, 5, PY(0x100, 0x110, 0, 0)))}, .ret = 5, .fe = 0),
};

typedef struct {
    unsigned n_cases, n_dir[8], n_upd[4], n_upd_other, n_cells2, n_l4, n_l8, n_in, n_out, n_parts2, n_flag, n_ymiss, n_vec, n_novec, n_cls0, n_cls1, n_src[3], n_hi_edge,
        n_marker, n_n0, n_neg;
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

/* the expected scratchpad window of a fixture row, from the description above: the initial window `init` with exactly these changes, every other byte as it was:
 * the point copy S+0xC0..0xC7, the cell list S+0x118 (n halfwords), the three words S+0x124, 0x128, 0x12C (the vector's, or zeros), the marker byte S+0xFE when a
 * part ran */
static void build_want(const Fx *fx, const u8 *init, u8 *want) {
    u8 lit[8];
    u32 k;
    int j;
    static const u32 w_at[3] = {0x124, 0x128, 0x12C};

    memcpy(want, init, SP_LEN);
    lit_args(fx->pos, lit);
    for (k = 0; k < 8; k++)
        want[0xC0 + k - SP_LO] = lit[k];
    for (j = 0; j < fx->ncell; j++) {
        want[0x118 + 2 * j - SP_LO] = (u8)((u16)fx->cells[j] & 0xFF);
        want[0x119 + 2 * j - SP_LO] = (u8)((u16)fx->cells[j] >> 8);
    }
    for (j = 0; j < 3; j++) {
        u32 v = fx->hasvec ? fx->vw[j] : 0;

        for (k = 0; k < 4; k++)
            want[w_at[j] + k - SP_LO] = (u8)(v >> (8 * k));
    }
    if (fx->fe != 0xA6)
        want[0xFE - SP_LO] = fx->fe;
}

static s32 *vec_ptr(int hasvec) {
    return hasvec ? (s32 *)(ps1ram + TS_VEC) : NULL;
}

/* runs the model and the C on the same input (a fixture row also against its literal result and image); `argp` is where the 8 argument bytes lie. Returns the number of
 * failed checks of this row (the model-only controls count them) */
static unsigned fails_now;
#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            fails_now++;                                                                                                                                      \
        if (!quiet)                                                                                                                                           \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)
static int quiet;

static void run_one(const Fx *fx, const char *what, const s16 *pos, u8 *argp, int hasvec, s32 dir, u8 arg3) {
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
    mret = model(argp, vec_ptr(hasvec), dir, arg3, &st);
    memcpy(sc_model, g_scratch + SP_LO, SP_LEN);
    memcpy(g_scratch + SP_LO, sc_in, SP_LEN);
    ret = Map_wall_probe(argp, vec_ptr(hasvec), dir, arg3);
    memcpy(sc_c, g_scratch + SP_LO, SP_LEN);
    d = diff_bytes(sc_c, sc_model, 0, SP_LEN);
    ok = ret == mret && d == NULL;
    if (!ok && !quiet)
        fprintf(stderr, "Map_wall_probe %s: result %d model %d; %s differs\n", what, (int)ret, (int)mret, d != NULL ? d : "nothing");
    RK(ok);
    RK(memcmp(ps1ram + TS_AREA, area_before, TS_AREA_LEN) == 0);
    RK(memcmp(ps1ram + ARGS, args0, 16) == 0);
    /* what the function itself leaves, whatever the scene: the point copy (the whole argument, from the literal bytes) */
    RK(memcmp(g_scratch + 0xC0, lit, 8) == 0);
    if (fx != NULL) {
        ok = mret == fx->ret && ret == fx->ret && g_scratch[0xFE] == fx->fe;
        if (!ok) {
            if (!quiet)
                fprintf(stderr, "Map_wall_probe fixture \"%s\": model %d C %d want %d; S+0xFE = 0x%02X want 0x%02X\n", what, (int)mret, (int)ret, (int)fx->ret,
                        g_scratch[0xFE], fx->fe);
            fx_fail++;
        }
        RK(ok);
        /* the whole window against the literal image (initial snapshot + the described changes), for the model and for the C */
        build_want(fx, sc_in, want);
        ok = quiet ? (!fi_differs(want, sc_model, SP_LEN) && !fi_differs(want, sc_c, SP_LEN))
                   : (!fi_cmp(what, "the model", want, sc_model, SP_LO, SP_LEN) && !fi_cmp(what, "the C", want, sc_c, SP_LO, SP_LEN));
        if (!ok)
            fx_fail++;
        RK(ok);
        RK(fi_control(want, sc_c, sc_model, SP_LEN));
    } else {
        ct.n_cases++;
        ct.n_dir[dir >= 0 && dir < 8 ? dir : 7]++;
        ct.n_upd[0] += st.upd[0] > 0;
        ct.n_upd[1] += st.upd[1] > 0;
        ct.n_upd[2] += st.upd[2] > 0;
        ct.n_upd[3] += st.upd[3] > 0;
        ct.n_upd_other += st.upd_other > 0;
        ct.n_cells2 += st.cells > 1;
        ct.n_l4 += st.l4 > 0;
        ct.n_l8 += st.l8 > 0;
        ct.n_in += st.boxes_in > 0;
        ct.n_out += st.boxes_out > 0;
        ct.n_parts2 += st.parts_run > 1;
        ct.n_flag += st.parts_flag > 0;
        ct.n_ymiss += st.parts_ymiss > 0;
        ct.n_vec += hasvec != 0;
        ct.n_novec += hasvec == 0;
        ct.n_cls0 += Pool_class_of_id(arg3) == 0;
        ct.n_cls1 += Pool_class_of_id(arg3) != 0;
        ct.n_marker += g_scratch[0xFE] != 0xA6;
        ct.n_n0 += st.cells == 0;
        ct.n_neg += mret < 0;
        ct.n_src[argp == ps1ram + ARGS ? 0 : argp == ps1ram + ARGS + 1 ? 1 : 2]++;
    }
}

static void fx_list(TsList *l, const FxRec *f, int taken) {
    int b, j;

    l->nbox = taken ? f->nbox : 1;
    for (b = 0; b < l->nbox; b++) {
        TsBox *t = &l->box[b];
        const FxBox *x = taken ? &f->box[b] : &(const FxBox){-5, 5, -5, 99, 1, {PY(-100, 100, 0x0D, 0)}};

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

static void put_vec(int hasvec, const u32 *w) {
    int j;

    if (hasvec)
        for (j = 0; j < 3; j++)
            wr32(ps1ram + TS_VEC, 4u * (u32)j, w[j]);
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
        q->org[0] = (u16)f->ox;
        q->org[1] = (u16)f->oy;
        q->org[2] = (u16)f->oz;
        fx_list(f->use_l4 ? &q->l4 : &q->l8, f, 1);
        fx_list(f->use_l4 ? &q->l8 : &q->l4, f, 0);
        if (f->nbox == 0 && !f->use_l4) {
            q->l8.nbox = 0; /* the empty list row */
        }
    }
    fill_scratch();
    ts_write(&s);
    put_decoy0();
    put_vec(x->hasvec, x->vw);
    run_one(x, x->name, x->pos, put_args(x->pos, x->src), x->hasvec, x->dir, x->arg3);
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

/* the types the markers know (the ramps, the two-sided and four-quadrant shapes, the diagonals) and unknown ones */
static u16 rnd_type(void) {
    static const u16 known[] = {0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x10, 0x11, 0x12, 0x13, 0x18, 0x19, 0x1A, 0x1B, 0x24, 0x25, 0x34, 0x35, 0x44, 0x45, 0x54, 0x55};

    if (rng() % 3 == 0)
        return known[rng() % (sizeof(known) / sizeof(known[0]))];
    return (u16)rnd(0, 0x7F);
}

static void gen_case(TsScene *s, s16 *pos, int *hasvec, u32 *vw, s32 *dir, u8 *arg3) {
    int i, r, b, j;
    s32 px, pz;
    s32 vh[6];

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
    /* the vector's six halfwords, small: each box's extent (16..60) loses at most 8 */
    *hasvec = rng() % 2 == 0;
    for (j = 0; j < 6; j++)
        vh[j] = *hasvec ? rnd(-4, 4) : 0;
    for (j = 0; j < 3; j++)
        vw[j] = (u32)(u16)vh[2 * j] | ((u32)(u16)vh[2 * j + 1] << 16);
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
                int far = rng() % 6 == 0, k;
                s32 x0 = px - (s16)q->org[0] + rnd(-40, 20) + (far ? 0x400 : 0);
                s32 z0 = pz - (s16)q->org[2] + rnd(-40, 20);

                /* an extent of 16..60 around the point's side (Map_part_slope_height divides by the extent minus the vector's difference) */
                x->x0 = (u16)x0;
                x->x1 = (u16)(x0 + rnd(16, 60));
                x->z0 = (u16)z0;
                x->z1 = (u16)(z0 + rnd(16, 60));
                x->cnt = 1 + (int)(rng() % TS_MAXPART);
                for (k = 0; k < TS_MAXPART; k++) {
                    if (rng() % 5 < 3) { /* straddling the point's height */
                        s32 rel = (s16)pos[1] - (s16)q->org[1];

                        x->part[k].y0 = (u16)(rel - rnd(0, 40));
                        x->part[k].y1 = (u16)(rel + rnd(0, 40));
                    } else {
                        x->part[k].y0 = (u16)edge_h();
                        x->part[k].y1 = (u16)edge_h();
                    }
                    x->part[k].type = rnd_type();
                    x->part[k].param = (u16)(rng() & 0xFFFF);
                    if (rng() % 3 != 0)
                        x->part[k].param &= 0x7FFF;
                }
            }
        }
    }
    if (rng() % 3 == 0) { /* the point on the record's own height */
        pos[1] = (s16)((s16)s->rec[1 + (int)(rng() % TS_MAXREC)].org[1] + rnd(-30, 30));
    }
    *dir = rng() % 8 != 0 ? rnd(0, 3) : (s32[]){-3, -2, -1, 4, 5, 6, 7, 0x7FFFFFFF}[rng() % 8];
    *arg3 = rng() % 2 ? (u8)rnd(0, 0x0F) : (u8)rnd(0x10, 0xFF);
}

static void run_case(void) {
    static TsScene s;
    s16 pos[3];
    int hasvec;
    u32 vw[3];
    s32 dir;
    u8 arg3;
    char what[32];
    int src = (int)(rng() % 8);

    src = src < 6 ? 0 : src - 5; /* mostly the plain place, sometimes the odd one and the overlapping one */
    gen_case(&s, pos, &hasvec, vw, &dir, &arg3);
    fill_scratch();
    ts_write(&s);
    put_decoy0();
    put_vec(hasvec, vw);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what, pos, put_args(pos, src), hasvec, dir, arg3);
}

/* the model-only control: every fixture row through the actual row runner with each deliberately wrong model (the production C and the literal row unchanged):
 * the runner must reject every one. The wrong models: 1 the flip inverted (the skipped parts swap classes), 2 every box taken whatever the range, 3 the start value's
 * sign inverted, 4 the height compare box[4] <= y, 5 the dir 0 guard box[2] < z dropped, 6 the x0 offset [0x126] ignored, 7 the cells walked first to last, 8 the second
 * argument word read after the first store, 9 the two lists swapped. A wrong model that does not change a row's result or image cannot be rejected there: every wrong
 * model must be rejected by at least one row (three for the first two), so the controls are not vacuous */
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= 9; w++) {
        unsigned rejected = 0;

        for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++) {
            unsigned before = fails_now, fx_before = fx_fail;

            model_wrong = w;
            quiet = 1;
            fx_run(&fixtures[i]);
            quiet = 0;
            model_wrong = 0;
            rejected += fails_now > before;
            fails_now = before;
            fx_fail = fx_before;
        }
        FT_CHECK(rejected >= (w <= 2 ? 3u : 1u));
    }
}

void functest_Map_wall_probe(void) {
    int i;
    u8 old_sc[SP_LEN], old_area[TS_AREA_LEN], old_args[16];

    memcpy(old_sc, g_scratch + SP_LO, SP_LEN);
    memcpy(old_area, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(old_args, ps1ram + ARGS, 16);
    /* Pool_class_of_id's classes the fixtures rely on: 0 for the arg3 below 0x10, nonzero from there */
    FT_CHECK(Pool_class_of_id(0) == 0 && Pool_class_of_id(0x0F) == 0 && Pool_class_of_id(0x10) != 0 && Pool_class_of_id(0x20) != 0 && Pool_class_of_id(0xFF) != 0);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    for (i = 0; i < 4000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "800497CC counts: cases %u dir[0..7] %u %u %u %u %u %u %u %u upd %u %u %u %u other %u cells2 %u l4 %u l8 %u in %u out %u parts2 %u flag %u ymiss %u vec %u "
                "novec %u cls0 %u cls1 %u src %u %u %u hi_edge %u marker %u n0 %u neg %u\n",
                ct.n_cases, ct.n_dir[0], ct.n_dir[1], ct.n_dir[2], ct.n_dir[3], ct.n_dir[4], ct.n_dir[5], ct.n_dir[6], ct.n_dir[7], ct.n_upd[0], ct.n_upd[1], ct.n_upd[2],
                ct.n_upd[3], ct.n_upd_other, ct.n_cells2, ct.n_l4, ct.n_l8, ct.n_in, ct.n_out, ct.n_parts2, ct.n_flag, ct.n_ymiss, ct.n_vec, ct.n_novec, ct.n_cls0,
                ct.n_cls1, ct.n_src[0], ct.n_src[1], ct.n_src[2], ct.n_hi_edge, ct.n_marker, ct.n_n0, ct.n_neg);
    FT_CHECK(ct.n_upd[0] > 50 && ct.n_upd[1] > 50 && ct.n_upd[2] > 50 && ct.n_upd[3] > 50 && ct.n_upd_other > 80);
    FT_CHECK(ct.n_dir[0] > 500 && ct.n_dir[1] > 500 && ct.n_dir[2] > 500 && ct.n_dir[3] > 500 && ct.n_dir[4] > 30 && ct.n_dir[5] > 30 && ct.n_dir[6] > 30 &&
             ct.n_dir[7] > 150);
    FT_CHECK(ct.n_cells2 > 1000 && ct.n_l4 > 800 && ct.n_l8 > 800 && ct.n_in > 700 && ct.n_out > 600 && ct.n_parts2 > 500);
    FT_CHECK(ct.n_flag > 150 && ct.n_ymiss > 600 && ct.n_vec > 900 && ct.n_novec > 900 && ct.n_cls0 > 900 && ct.n_cls1 > 900);
    FT_CHECK(ct.n_src[1] > 250 && ct.n_src[2] > 250 && ct.n_hi_edge > 3000 && ct.n_marker > 700 && ct.n_n0 > 400 && ct.n_neg > 900);
    memcpy(g_scratch + SP_LO, old_sc, SP_LEN);
    memcpy(ps1ram + TS_AREA, old_area, TS_AREA_LEN);
    memcpy(ps1ram + ARGS, old_args, 16);
}
