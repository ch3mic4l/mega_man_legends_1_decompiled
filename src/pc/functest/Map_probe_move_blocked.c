/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived grid cells, tile bits, record offsets, scratchpad offsets and expected values of the truth table. */
/* Equivalence test of `Map_probe_move_blocked`, FAKEMATCH(ps1-split) since m7-fableswarm2, FUNCTIONAL before (src/main/collide_moji_hud.c): the move probe, "is the step from the point `pos` to the point `pos2` blocked?" (the callee of
 * Chase_step_toward_object and Player_reset_weapon_slots). The asm is read from Map_probe_move_blocked.s of the matching build's split (0x40C bytes). The callees are the production ones, nothing is replaced:
 * Map_cell_tile, Map_cells_around_point, Map_set_probe_vector, Pool_class_of_id, Map_tile_by_index, Map_cell_index, Map_part_slope_height and the box tests through the table Map_box_tests (E304 at the indices 0 and 1,
 * E490, E750, EA10, ECD0, EF90, F150 at 2..7, all C). The indices 8..15 of the table (the 16-entry window the type byte can reach: (type & 0xF0) >> 4) hold three recording test
 * callbacks of this test (accept with 1, reject with 0, accept with -1; they are the table's data, not a replacement of a game function; they write nothing but their own
 * counters). S is the scratchpad, R the record table at S+0x4C:
 *
 *   - the 8 bytes at pos go to S+0xC0 (both words loaded before either store: lwl/lwr x4, swl/swr x4), then the 8 bytes at pos2 to S+0xC8 (loaded after the first two stores,
 *     both words before either of the next two: pos2 can lie on S+0xBC..0xCB, or be pos itself);
 *   - the x gate: the halfwords S+0xC0 and S+0xC8 differ in the sign bit and |(s16) S+0xC0| >= 0x4001: result 0x80000000 (nothing else stored). The z gate the same with S+0xC4 and
 *     S+0xCC. Map_cell_tile(S+0xC0) == 0 (the point is outside the grid or its cell holds the tile 0): result 0x40000000;
 *   - n = Map_cells_around_point(S+0xC0, 1) (mode 1: every corner cell is listed, the tile 0 ones too, except a positive tile equal to one already listed); Map_set_probe_vector(vec) (the three
 *     words S+0x124, 0x128, 0x12C, zeros for NULL); flip = 0x8000 when Pool_class_of_id(arg3) is 0. n == 0 is unreachable (the first corner is the point's own cell, which Map_cell_tile
 *     found inside the grid). The cells are walked from the last listed to the first;
 *   - a cell with tile = Map_tile_by_index(cell) <= 0 (a floor): when cell == Map_cell_index(S+0xC0) (the point's own cell), base = -((tile & 0x1F00) >> 1): the result is tile & 0xFFFF
 *     when base - 1 - [S+0x12E] < [S+0xC2] (halfwords, signed), or, when tile & 0x6000 is non-zero, [S+0xC2] < base - 0x180 * ((tile & 0x6000) >> 13) + 1 - [S+0x12C]; else on to
 *     the next cell;
 *   - a positive tile selects the 12-byte record R + tile * 12 (position halfwords +0, +2, +4, flags +6, the word at +8: its low 24 bits address a chain block whose word +4 (when
 *     the flags' low 12 bits are non-zero) or +8 addresses the box list); boxes are 0x10 bytes (halfwords x0 x1 z0 z1, the part list address at +8, the count at +0xC), the list
 *     ends at a box whose +8 is zero (a list with none is skipped). Per box: box[0..3] = the record's x + x0, x + x1, z + z0, z + z1 (halfwords, the sums wrap); the first part's type
 *     halfword a1 (+4): a1 >= 0x100 skips the box; else the word Map_box_tests + ((a1 & 0xF0) >> 2) is called with (box, a1) and a zero answer skips the box; else per part (8 bytes:
 *     y0 y1 type param; a do-while over the box's count): skipped when the param has a bit of (flip ^ 0x8000); else box[4] = record height (+2) + y0, box[5] = height + y1,
 *     Map_part_slope_height(box, the part's type), and when box[4] < [S+0xC2] < box[5] (strict, signed) the result is (tile & 0xFFFF) | ((param & 0xF) << 16);
 *   - after the first cell: result 0.
 *
 * Two independent expectations: (1) the truth table `fixtures` (literal scenes; the expected result, the marker byte S+0xFE (what Map_part_slope_height leaves), the trimmed box the
 * accepted E304 leaves at S+0xF0 (x0), 0xF4 (z0), 0xF8 (x1), 0xFC (z1), the cell list, and the complete expected image: `build_want` takes the initial image and applies only the
 * changes listed above, so a collateral store of the C is a difference). The image is the scratchpad window 0x30..0x13F, the scene area TS_AREA (0x8000 bytes), the argument
 * area and the table window (16 words); (2) `model()`, the asm instruction by instruction in its order (separate temporaries, every load and store of the image in the asm's order)
 * over the real callees, run on the same input before the C: for every fixture row model == literal == C on the result, the complete image and the recording callbacks' calls.
 * The collateral-store control (`big_control`) applies one stray store to both results in every window: they stay equal, the literal image must reject them; the stray-store
 * controls (`stray_controls`) put one store after the model and after the C, outside the windows (ps1ram and scratchpad, against the machine's original state taken at the start) and
 * inside them; the model-only controls (`model_controls`) run every fixture row through the actual row runner with each of several deliberately wrong models: each must be rejected
 * by at least one row. After every model and every C run all of `ps1ram` and the scratchpad outside the windows are compared with the machine's original state; a run that left a
 * byte changed gets the whole original restored. Everything the test installs (the scene area, the arguments, the table window, the scratchpad window) lies in the checked image and is installed again by every case.
 * The arguments' 8 bytes lie at ARGS (aligned), ARGS + 1 (odd), on S+0xBC (overlapping the copy's destination); pos2 at ARGS + 0x10, ARGS + 0x11, on S+0xC4 (overlapping the second
 * copy's destination and the first copy's second word), on S+0xC0 (reading the first copy), or is pos itself (the game's own call: Chase_step_toward_object passes one pointer twice).
 * Random scenes (seeded): positions, pos2 near or far (the gates), grids of tiles (empty, floors, positive), records with a list in either slot, boxes around the point or away
 * from it, parts of the shapes 0x00..0x7F (the real box tests), 0x80..0xFF (the recording callbacks) and >= 0x100, the vector NULL or with small halfwords, arg3 in both classes,
 * record and part heights at the ends of the signed halfword. Named paths are counted and asserted (`FT_COUNTS=1` prints them).
 * What no scene can show, and why: n == 0 (see above); the do-while over a part count of 0 (it would loop 2^32 times; the generators give counts from 1). */
#include "functest.h"
#include "actorhit.h"
#include "fullimg.h"
#include "trigscene.h"
#include "vec3i.h"

#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "r4.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "movecheck.h"

s32 Map_cell_tile(s16 *point);
s32 Map_cells_around_point(SVECTOR *, s32);
s32 Map_tile_by_index(s32 cell);
s32 Map_cell_index(s16 *point);
s32 Pool_class_of_id(u32 id);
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
#define ARGS_LEN 0x40u
#define TAB_LEN 0x40u /* Map_box_tests: 16 words */
#define OFF_AREA SP_LEN
#define OFF_ARGS (OFF_AREA + TS_AREA_LEN)
#define OFF_TAB (OFF_ARGS + ARGS_LEN)
#define IMG_LEN (OFF_TAB + TAB_LEN)
#define ORG 62
#define RET_JUMP ((s32)(1u << 31))
#define RET_NOCELL 0x40000000

typedef struct {
    u8 b[IMG_LEN];
} Img;

#define LAUNDER(sym) ({ u8 *p_ = (u8 *)(sym); __asm__("" : "+r"(p_)); p_; })
#define P_TAB ((u8 *)LAUNDER(Map_box_tests))

/* the recording test callbacks of the table's indices 8..15 */
static unsigned sb_calls;
static u32 sb_type;
static s16 sb_box[4];
static s32 sb_note(s16 *box, s32 type, s32 ret) {
    sb_calls++;
    sb_type = (u32)type;
    memcpy(sb_box, box, 8);
    return ret;
}
static s32 sb_accept(s16 *box, s32 type) {
    return sb_note(box, type, 1);
}
static s32 sb_reject(s16 *box, s32 type) {
    return sb_note(box, type, 0);
}
static s32 sb_accept2(s16 *box, s32 type) {
    return sb_note(box, type, -1);
}

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))Map_clip_box}, {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))Map_clip_wall_right_top},
    {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))Map_clip_wall_left_top}, {PS1_KSEG0_BASE + 0x4EA10u, (void (*)(void))Map_clip_wall_right_bottom},
    {PS1_KSEG0_BASE + 0x4ECD0u, (void (*)(void))Map_clip_wall_left_bottom}, {PS1_KSEG0_BASE + 0x4EF90u, (void (*)(void))Map_clip_diamond},
    {PS1_KSEG0_BASE + 0x4F150u, (void (*)(void))Map_clip_octagon}, {PS1_KSEG0_BASE + 0x4F200u, (void (*)(void))sb_accept},
    {PS1_KSEG0_BASE + 0x4F240u, (void (*)(void))sb_reject},    {PS1_KSEG0_BASE + 0x4F280u, (void (*)(void))sb_accept2}};
static const char *const r4_n[] = {"Map_clip_box", "Map_clip_wall_right_top", "Map_clip_wall_left_top", "Map_clip_wall_right_bottom", "Map_clip_wall_left_bottom",
                                   "Map_clip_diamond", "Map_clip_octagon", "sb_accept",     "sb_reject",     "sb_accept2"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 10, NULL, 0};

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

static u32 rng_state = 0x49C54u;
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
static u32 ps1off(const u8 *p) {
    return (u32)(p - ps1ram);
}

/* the table's second half: the recording callbacks, in the order accept, reject, accept2, reject, accept, reject, accept2, accept */
static void put_table_hi(void) {
    static const u32 hi[8] = {PS1_KSEG0_BASE + 0x4F200u, PS1_KSEG0_BASE + 0x4F240u, PS1_KSEG0_BASE + 0x4F280u, PS1_KSEG0_BASE + 0x4F240u,
                              PS1_KSEG0_BASE + 0x4F200u, PS1_KSEG0_BASE + 0x4F240u, PS1_KSEG0_BASE + 0x4F280u, PS1_KSEG0_BASE + 0x4F200u};
    unsigned k;

    for (k = 0; k < 8; k++)
        wr32(P_TAB, 32u + 4u * k, hi[k]);
}

/* the decoy of the record slot 0 (the record of a tile of 0, which the walk must not take for a record: a tile 0 cell is listed in mode 1): a box that holds every point with
 * a part that holds every height, in both lists, param 5 (the scene writer leaves slot 0 empty); a walk that took a tile of 0 for a record would return 5 << 16 */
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
    l.box[0].part[0].param = 5;
    ts_put32(TS_CELLS + 8, TS_CHAIN);
    ts_put32(TS_CHAIN + 4, PS1_KSEG0_BASE + ts_list_off(0, 0));
    ts_put32(TS_CHAIN + 8, PS1_KSEG0_BASE + ts_list_off(0, 1));
    ts_write_list(&l, ts_list_off(0, 0), 0, 0);
    ts_write_list(&l, ts_list_off(0, 1), 0, 1);
}

/* the machine's original state: the baseline of every comparison and every recovery; the windows of the image */
typedef struct {
    u32 lo, len;
} Win;
static Win rwin[8];
static unsigned nrwin;
static u8 orig_ram[PS1_RAM_SIZE], orig_sp[PS1_SCRATCH_SIZE];
static int g_dirty;

static void add_win(u32 lo, u32 len) {
    unsigned i = nrwin++;

    FT_CHECK(i < sizeof(rwin) / sizeof(rwin[0]));
    while (i > 0 && rwin[i - 1].lo > lo) {
        rwin[i] = rwin[i - 1];
        i--;
    }
    rwin[i].lo = lo;
    rwin[i].len = len;
}

/* a byte of ps1ram outside the windows, or of the scratchpad outside its window, that differs from the original state: 1 ps1ram, 2 scratchpad, else 0 */
static int outside_diff(u32 *off) {
    u32 pos = 0, i, k;

    for (i = 0; i <= nrwin; i++) {
        u32 end = i < nrwin ? rwin[i].lo : PS1_RAM_SIZE;

        if (end > pos && memcmp(ps1ram + pos, orig_ram + pos, end - pos) != 0) {
            for (k = pos; k < end; k++)
                if (ps1ram[k] != orig_ram[k]) {
                    *off = k;
                    return 1;
                }
        }
        if (i < nrwin)
            pos = rwin[i].lo + rwin[i].len;
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        if ((k < SP_LO || k >= SP_LO + SP_LEN) && g_scratch[k] != orig_sp[k]) {
            *off = k;
            return 2;
        }
    return 0;
}
static void restore_orig(void) {
    memcpy(ps1ram, orig_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, orig_sp, PS1_SCRATCH_SIZE);
}

static void img_get(Img *m) {
    memcpy(m->b, g_scratch + SP_LO, SP_LEN);
    memcpy(m->b + OFF_AREA, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(m->b + OFF_ARGS, ps1ram + ARGS, ARGS_LEN);
    memcpy(m->b + OFF_TAB, P_TAB, TAB_LEN);
}
static void img_put(const Img *m) {
    memcpy(g_scratch + SP_LO, m->b, SP_LEN);
    memcpy(ps1ram + TS_AREA, m->b + OFF_AREA, TS_AREA_LEN);
    memcpy(ps1ram + ARGS, m->b + OFF_ARGS, ARGS_LEN);
    memcpy(P_TAB, m->b + OFF_TAB, TAB_LEN);
}

/* the collateral-store control over the big image: a stray byte store in each window of the image, applied to both results (they stay equal); the literal image must reject every one */
static int big_control(const u8 *want, const u8 *got_c, const u8 *got_m) {
    static u8 c[IMG_LEN], m[IMG_LEN];
    static const u32 sites[] = {SP_LEN / 2, OFF_AREA + TS_AREA_LEN / 2, OFF_ARGS + ARGS_LEN / 2, OFF_TAB + TAB_LEN / 2, OFF_AREA, OFF_ARGS - 1, IMG_LEN - 1};
    unsigned k;

    if (memcmp(got_c, got_m, IMG_LEN) != 0)
        return 0;
    for (k = 0; k < sizeof(sites) / sizeof(sites[0]); k++) {
        memcpy(c, got_c, IMG_LEN);
        memcpy(m, got_m, IMG_LEN);
        c[sites[k]] ^= 0x5A;
        m[sites[k]] ^= 0x5A;
        if (memcmp(c, m, IMG_LEN) != 0 || !fi_differs(want, c, IMG_LEN) || !fi_differs(want, m, IMG_LEN))
            return 0;
    }
    return 1;
}

typedef struct {
    int gate_x, gate_z, nocell, cells, floor_own, floor_other, floor_hit1, floor_hit2, rec, l4, l8, box_in, box_out, box_big, box_rej, parts_run, parts_flag, parts_ymiss, hit, hi_idx;
} Stat;
static int model_wrong;

/* the asm, with its registers: s7 the cell index, s6 the tile, fp the flip, s4 / s1 the box and its part-list word, s2 / s0 / s3 the part walk, s5 the part's param */
static s32 model(const u8 *p, const u8 *q, const s32 *vec, u32 arg3, Stat *st) {
    u8 *sc = g_scratch;
    u16 sp20[3];
    s16 sp10[6];
    s32 s7, s6, fp, v0, v1, n0, t;
    u32 w0, w1, q0 = 0, q1 = 0;

    if (model_wrong == 22) {
        q0 = rd32(q);
        q1 = rd32(q + 4); /* PS1-layout */
    }
    w0 = rd32(p); /* lwl/lwr of both words first, then the two stores (the source may lie on 0xBC..0xC3) */
    w1 = rd32(p + 4); /* PS1-layout */
    wr32(sc, 0xC0, w0);
    if (model_wrong == 23)
        w1 = rd32(p + 4); /* PS1-layout */
    wr32(sc, 0xC4, w1);
    if (model_wrong != 22) {
        q0 = rd32(q); /* pos2: loaded after the first two stores, both words before either of the next two */
        q1 = rd32(q + 4); /* PS1-layout */
    }
    wr32(sc, 0xC8, q0);
    wr32(sc, 0xCC, q1);
    v1 = rd16u(sc + 0xC0); /* PS1-layout */
    v0 = rd16u(sc + 0xC8); /* PS1-layout */
    if (model_wrong == 3 || ((v1 ^ v0) & 0x8000) != 0) {
        t = (s16)(model_wrong == 5 ? v0 : v1);
        if (t < 0)
            t = -t;
        if (model_wrong == 2 ? !(t < 0x4000) : !(t < 0x4001)) {
            st->gate_x++;
            return RET_JUMP;
        }
    }
    v1 = rd16u(sc + (model_wrong == 4 ? 0xC0 : 0xC4));
    v0 = rd16u(sc + (model_wrong == 4 ? 0xC8 : 0xCC));
    if (((v1 ^ v0) & 0x8000) != 0) {
        t = (s16)v1;
        if (t < 0)
            t = -t;
        if (!(t < 0x4001)) {
            st->gate_z++;
            return RET_JUMP;
        }
    }
    if (model_wrong != 6 && Map_cell_tile((s16 *)(sc + 0xC0)) == 0) { /* PS1-layout */
        st->nocell++;
        return RET_NOCELL;
    }
    s7 = Map_cells_around_point((SVECTOR *)(sc + 0xC0), model_wrong == 7 ? 0 : 1); /* PS1-layout */
    Map_set_probe_vector((Vec3i *)vec);
    t = Pool_class_of_id(arg3);
    v1 = s7;
    n0 = s7;
    s7 -= 1;
    v0 = t == 0;
    fp = (u32)v0 << 15;
    if (model_wrong == 1)
        fp ^= 0x8000;
    if (v1 == 0)
        return 0;
    for (;;) {
        s32 idx = model_wrong == 8 ? n0 - 1 - s7 : s7;
        s32 cell = rd16s(sc + 0x118 + idx * 2); /* PS1-layout */

        s6 = Map_tile_by_index(cell);
        st->cells++;
        if (s6 > 0) {
            u32 a1 = rd32(sc + 0x4C) + (u32)s6 * (model_wrong == 24 ? 16u : 12u); /* PS1-layout */
            u32 w = rd32(at(a1) + 8) & PSX_TAG_ADDR_MASK;
            u32 s4, s1;
            int sel = (rd16u(at(a1) + 6) & 0xFFF) != 0;

            st->rec++;
            if (model_wrong == 14)
                sel = !sel;
            if (sel) {
                s4 = rd32(at(w) + 4);
                st->l4++;
            } else {
                s4 = rd32(at(w) + 8);
                st->l8++;
            }
            sp20[0] = (u16)rd16u(at(a1) + 0);
            sp20[1] = (u16)rd16u(at(a1) + 2);
            sp20[2] = (u16)rd16u(at(a1) + 4);
            if (rd32(at(s4) + 8) != 0) {
                s1 = s4 + 8;
                for (;;) {
                    u32 s2, a1t, fn;
                    s32 acc;

                    sp10[0] = (s16)(sp20[0] + rd16u(at(s4) + 0));
                    sp10[1] = (s16)(sp20[0] + rd16u(at(s1 - 6)));
                    sp10[2] = (s16)(sp20[2] + rd16u(at(s1 - 4)));
                    sp10[3] = (s16)(sp20[2] + rd16u(at(s1 - 2)));
                    s2 = rd32(at(s1)); /* 0x80049F3C: the part pointer, then its type (0x80049F44), after the four coordinates */
                    a1t = rd16u(at(s2) + 4);
                    if (model_wrong != 15 && !(a1t < 0x100)) {
                        st->box_big++;
                    } else {
                        fn = rd32(P_TAB + ((a1t & (model_wrong == 16 ? 0xE0u : 0xF0u)) >> 2));
                        st->hi_idx += (a1t & 0xF0u) >= 0x80u;
                        acc = PS1_FN(BoxFn, fn)(sp10, (s32)a1t);
                        if (model_wrong == 17 ? acc > 0 : acc != 0) {
                            s32 s3 = (s32)rd32(at(s1) + 4);
                            u32 s0 = s2 + 4;

                            st->box_in++;
                            do {
                                u32 s5 = rd16u(at(s0) + 2);

                                if ((s5 & (model_wrong == 18 ? (u32)fp : ((u32)fp ^ 0x8000u))) == 0) {
                                    s32 c2, b4, b5;

                                    sp10[4] = (s16)(sp20[1] + rd16u(at(s2) + 0));
                                    sp10[5] = (s16)(sp20[1] + rd16u(at(s0 - 2)));
                                    Map_part_slope_height(sp10, (u16)rd16u(at(s0)));
                                    st->parts_run++;
                                    c2 = rd16s(sc + 0xC2); /* PS1-layout */
                                    b4 = sp10[4];
                                    b5 = sp10[5];
                                    if ((model_wrong == 20 ? b4 <= c2 : b4 < c2) && (model_wrong == 21 ? c2 <= b5 : c2 < b5)) {
                                        st->hit++;
                                        return (s32)(((u32)s6 & 0xFFFFu) | ((s5 & (model_wrong == 19 ? 7u : 0xFu)) << 16));
                                    }
                                    st->parts_ymiss++;
                                } else {
                                    st->parts_flag++;
                                }
                                s0 += 8;
                                s3 -= 1;
                                s2 += 8;
                            } while (s3 != 0);
                        } else {
                            st->box_rej++;
                        }
                    }
                    s1 += 0x10;
                    v0 = (s32)rd32(at(s1));
                    s4 += 0x10;
                    if (v0 == 0)
                        break;
                }
            }
        } else {
            s32 s0 = rd16s(sc + 0x118 + idx * 2); /* PS1-layout */
            s32 here = Map_cell_index((s16 *)(sc + 0xC0)); /* PS1-layout */

            if (s0 == here || model_wrong == 13) {
                s32 a0 = -((s6 & 0x1F00) >> 1), a1, off;

                st->floor_own++;
                v0 = a0 - 1;
                v1 = model_wrong == 9 ? 0 : rd16s(sc + 0x12E); /* PS1-layout */
                a1 = rd16s(sc + 0xC2); /* PS1-layout */
                v0 = v0 - v1;
                if (v0 < a1) {
                    st->floor_hit1++;
                    return model_wrong == 12 ? s6 : (s32)((u32)s6 & 0xFFFFu);
                }
                v0 = s6 & 0x6000;
                if (v0 != 0) {
                    v0 = v0 >> (model_wrong == 11 ? 12 : 13);
                    v1 = (((u32)v0 << 1) + v0) << 7;
                    v1 = a0 - v1;
                    off = rd16s(sc + (model_wrong == 10 ? 0x12E : 0x12C));
                    v1 += 1;
                    v1 -= off;
                    if (a1 < v1) {
                        st->floor_hit2++;
                        return model_wrong == 12 ? s6 : (s32)((u32)s6 & 0xFFFFu);
                    }
                }
            } else {
                st->floor_other++;
            }
        }
        v0 = s7;
        s7 -= 1;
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
    u16 fl; /* the flags +6: the low 12 bits non-zero choose the chain's +4 list, else +8; the other list holds a decoy */
    u8 hi;  /* the top byte of the record word +8 */
    int nbox;
    FxBox box[2];
    s16 ox, oy, oz; /* the record's position halfwords (0 unless the row says) */
} FxRec;
typedef struct {
    const char *name;
    s16 pos[3], pos2[3]; /* x, y, z of the points; pos2 = pos unless has2 */
    int has2, src, src2; /* pos at: 0 ARGS, 1 ARGS + 1, 2 S+0xBC. pos2 at: 0 ARGS + 0x10, 1 ARGS + 0x11, 2 S+0xC4, 3 S+0xC0, 4 pos itself */
    int hasvec;
    u32 vw[3]; /* the vector's words (S+0x124, 0x128, 0x12C): each two halfwords, low first */
    u32 arg3;
    s16 tile[4]; /* the cells 34, 33, 18, 17 */
    FxRec rec[4]; /* the records 1..4 */
    s32 ret;
    u8 fe;         /* the byte S+0xFE afterwards (0xA6 when never written) */
    u8 box_taken;  /* an E304 test accepted a box: S+0xF0, 0xF4, 0xF8, 0xFC = bto[0], bto[2], bto[1], bto[3] */
    s16 bto[4];
    u8 ncell; /* the cells Map_cells_around_point lists at S+0x118 (halfwords), in the order the corners are tried (the list is walked from its last entry) */
    s16 cells[4];
    u8 sbc;     /* the recording callbacks' calls in all */
    u16 sbt;    /* the last call's type */
    s16 sbb[4]; /* and its box */
} Fx;

/* the standard box [-5, 5] x [-5, 5] with the part heights [-5, 5] */
#define P(type, param) {-5, 5, (type), (param)}
#define PY(y0, y1, type, param) {(y0), (y1), (type), (param)}
#define BOX(x0, x1, z0, z1, ...) {(x0), (x1), (z0), (z1), 1, {__VA_ARGS__}}
#define BOXN(cnt, ...) {-5, 5, -5, 5, (cnt), {__VA_ARGS__}}
#define BOX2(...) BOXN(2, __VA_ARGS__)
#define SB(type, param) BOX(-5, 5, -5, 5, P(type, param))
#define SBY(y0, y1, type, param) BOX(-5, 5, -5, 5, PY(y0, y1, type, param))
#define FAR(type, param) BOX(0x400, 0x40A, -5, 5, P(type, param))
#define RF(fl_, hi_, ...) {.fl = (fl_), .hi = (hi_), .nbox = 1, .box = {__VA_ARGS__}}
#define R1(l4, ...) RF((l4) ? 1 : 0, 0x80, __VA_ARGS__)
#define RB2(b0, b1) {.fl = 0, .hi = 0x80, .nbox = 2, .box = {b0, b1}}
#define RO(ox_, oy_, oz_, ...) {.fl = 0, .hi = 0x80, .nbox = 1, .box = {__VA_ARGS__}, .ox = (ox_), .oy = (oy_), .oz = (oz_)}
#define REMPTY {.fl = 0, .hi = 0x80, .nbox = 0}
#define T1 .tile = {1, 0, 0, 0}
#define C4 .ncell = 4, .cells = {34, 33, 18, 17}
#define BT .box_taken = 1, .bto = {-5, 5, -5, 5}
#define STD .pos = {0, 0, 0}, T1, C4
#define ROW(nm, ...) {.name = nm, __VA_ARGS__}
/* a floor row: the own cell holds a floor tile, y and the vector word 2 (high half [0x12E], low half [0x12C]) as given; the other cells are empty */
#define FL(nm, tile_, y_, w2_, ret_) ROW(nm, .pos = {0, (y_), 0}, .tile = {(s16)(tile_), 0, 0, 0}, C4, .hasvec = 1, .vw = {0, 0, (w2_)}, .ret = (ret_), .fe = 0xA6)
/* a gate row: the points as given, the scene the standard one */
#define GR(nm, px, py, pz, qx, qy, qz, ret_, ...) ROW(nm, .pos = {(px), (py), (pz)}, .pos2 = {(qx), (qy), (qz)}, .has2 = 1, T1, .ret = (ret_), .fe = 0xA6, __VA_ARGS__)

static const Fx fixtures[] = {
    /* the x gate: |(s16) S+0xC0| >= 0x4001 with the sign bits of S+0xC0 and S+0xC8 different */
    GR("x gate: 0x4001 vs -1: 0x80000000", 0x4001, 0, 0, -1, 0, 0, RET_JUMP),
    GR("x gate: 0x4000 vs -1 passes (the point lies outside the grid): 0x40000000", 0x4000, 0, 0, -1, 0, 0, RET_NOCELL),
    GR("x gate: -0x4001 vs 1: 0x80000000", -0x4001, 0, 0, 1, 0, 0, RET_JUMP),
    GR("x gate: -0x4000 vs 1 passes: 0x40000000", -0x4000, 0, 0, 1, 0, 0, RET_NOCELL),
    GR("x gate: -0x8000 vs 1: 0x80000000 (the magnitude 0x8000)", -0x8000, 0, 0, 1, 0, 0, RET_JUMP),
    GR("x gate: 0x7000 vs 0x7001, the same sign: no gate, outside the grid: 0x40000000", 0x7000, 0, 0, 0x7001, 0, 0, RET_NOCELL),
    GR("x gate: -0x7000 vs -0x7001, the same sign: 0x40000000", -0x7000, 0, 0, -0x7001, 0, 0, RET_NOCELL),
    GR("x gate with a vector: its words are not stored", 0x4001, 0, 0, -1, 0, 0, RET_JUMP, .hasvec = 1, .vw = {0x00030002, 0x00060001, 0x00070004}),
    /* the z gate: the same with S+0xC4 and S+0xCC */
    GR("z gate: 0x4001 vs -1: 0x80000000", 0, 0, 0x4001, 0, 0, -1, RET_JUMP),
    GR("z gate: 0x4000 vs -1 passes: 0x40000000", 0, 0, 0x4000, 0, 0, -1, RET_NOCELL),
    GR("z gate: -0x4001 vs 1: 0x80000000", 0, 0, -0x4001, 0, 0, 1, RET_JUMP),
    GR("z gate: -0x4000 vs 1 passes: 0x40000000", 0, 0, -0x4000, 0, 0, 1, RET_NOCELL),
    GR("z gate: -0x8000 vs 1: 0x80000000", 0, 0, -0x8000, 0, 0, 1, RET_JUMP),
    GR("z gate: 0x7000 vs 0x7001 (no sign difference): 0x40000000", 0, 0, 0x7000, 0, 0, 0x7001, RET_NOCELL),
    GR("x passes (5 vs -5), z gate 0x5000 vs -1: 0x80000000", 5, 0, 0x5000, -5, 0, -1, RET_JUMP),
    GR("x gate 0x5000 vs -1, z fine: 0x80000000", 0x5000, 0, 5, -1, 0, 5, RET_JUMP),
    /* only the first point's magnitude counts */
    ROW("pos2.x = -0x7000, pos.x = 1: the gate passes (|1| < 0x4001); the walk finds nothing: 0", .pos = {1, 0, 0}, .pos2 = {-0x7000, 0, 0}, .has2 = 1, T1, C4, .rec = {REMPTY}, .ret = 0, .fe = 0xA6),
    ROW("both points small with different signs: the walk finds nothing: 0", .pos = {5, 0, 5}, .pos2 = {-5, 0, -5}, .has2 = 1, T1, C4, .rec = {REMPTY}, .ret = 0, .fe = 0xA6),
    /* pos2's place: loaded after the first copy, both words before the stores */
    ROW("pos2 on S+0xC4: S+0xC8 = pos's second word, S+0xCC = pos2's: x test pos.x vs pos.z (same sign): no gate; outside: 0x40000000", .pos = {0x4001, 0, 5}, .pos2 = {-1, 0, 7},
        .has2 = 1, .src2 = 2, T1, .ret = RET_NOCELL, .fe = 0xA6),
    ROW("pos2 on S+0xC4: z test pos.z = 0x4002 vs pos2.z = -3: 0x80000000", .pos = {0x4001, 0, 0x4002}, .pos2 = {7, 0, -3}, .has2 = 1, .src2 = 2, T1, .ret = RET_JUMP, .fe = 0xA6),
    ROW("pos2 on S+0xC0 reads the copy of pos: C8.. = pos, no sign difference: 0x40000000", .pos = {0x4001, 0, 0}, .pos2 = {-1, 0, 0}, .has2 = 1, .src2 = 3, T1, .ret = RET_NOCELL,
        .fe = 0xA6),
    ROW("pos2 is pos: no sign difference, in the grid: the walk finds nothing: 0", .pos = {0, 0, 0}, T1, C4, .src2 = 4, .rec = {REMPTY}, .ret = 0, .fe = 0xA6),
    ROW("pos at S+0xBC and pos2 the same pointer: pos2 reads (pos.x, pos.y) twice; z gate pos.z = -0x4001 vs pos.x = 3: 0x80000000", .pos = {3, 0, -0x4001}, .src = 2, .src2 = 4, T1,
        .ret = RET_JUMP, .fe = 0xA6),
    ROW("pos at S+0xBC and pos2 the same pointer: the copy of pos: normal walk, nothing found: 0", .pos = {0, 0, 0}, .src = 2, .src2 = 4, T1, C4, .rec = {REMPTY}, .ret = 0, .fe = 0xA6),
    ROW("pos at an odd address, pos2 odd too: normal walk, nothing found: 0", .pos = {0, 0, 0}, .src = 1, .src2 = 1, T1, C4, .rec = {REMPTY}, .ret = 0, .fe = 0xA6),
    /* the tile at the point's cell, Map_cell_tile */
    ROW("the point's cell holds the tile 0 (the neighbours hold records): 0x40000000", .pos = {0, 0, 0}, .tile = {0, 1, 1, 1}, .ret = RET_NOCELL, .fe = 0xA6),
    ROW("the point lies left of the grid: 0x40000000", .pos = {-0x3000, 0, 0}, T1, .ret = RET_NOCELL, .fe = 0xA6),
    ROW("the point lies behind the grid (z): 0x40000000", .pos = {0, 0, 0x3000}, T1, .ret = RET_NOCELL, .fe = 0xA6),
    ROW("the early outs store neither the cells nor the vector: a vector with the tile 0 at the cell", .pos = {0, 0, 0}, .tile = {0, 1, 1, 1}, .hasvec = 1, .vw = {1, 2, 3},
        .ret = RET_NOCELL, .fe = 0xA6),
    /* floors in the point's own cell: tile 0x8300: base -0x180 */
    FL("floor 0x8300, y = -0x180: blocked, the tile's low 16 bits", 0x8300, -0x180, 0, 0x8300),
    FL("floor 0x8300, y = -0x181: not blocked (strict), no steps: 0", 0x8300, -0x181, 0, 0),
    FL("floor 0x8300, offset [0x12E] = 0x10, y = -0x190: blocked", 0x8300, -0x190, 0x00100000, 0x8300),
    FL("floor 0x8300, offset [0x12E] = 0x10, y = -0x191: not blocked", 0x8300, -0x191, 0x00100000, 0),
    FL("floor 0x8300, offset [0x12E] = -16, y = -0x170: blocked", 0x8300, -0x170, 0xFFF00000, 0x8300),
    FL("floor 0x8300, offset [0x12E] = -16, y = -0x171: not blocked", 0x8300, -0x171, 0xFFF00000, 0),
    FL("floor 0xA300 (1 step): y = -0x300: blocked", 0xA300, -0x300, 0, 0xA300),
    FL("floor 0xA300: y = -0x2FF: not blocked", 0xA300, -0x2FF, 0, 0),
    FL("floor 0xC300 (2 steps): y = -0x480: blocked", 0xC300, -0x480, 0, 0xC300),
    FL("floor 0xC300: y = -0x47F: not blocked", 0xC300, -0x47F, 0, 0),
    FL("floor 0xE300 (3 steps): y = -0x600: blocked", 0xE300, -0x600, 0, 0xE300),
    FL("floor 0xE300: y = -0x5FF: not blocked", 0xE300, -0x5FF, 0, 0),
    FL("floor 0xA300, offset [0x12C] = 0x10: y = -0x310: blocked", 0xA300, -0x310, 0x00000010, 0xA300),
    FL("floor 0xA300, offset [0x12C] = 0x10: y = -0x30F: not blocked", 0xA300, -0x30F, 0x00000010, 0),
    FL("floor 0xA300, [0x12E] = 2, [0x12C] = 3: y = -0x303: blocked (the 12C test)", 0xA300, -0x303, 0x00020003, 0xA300),
    FL("floor 0xA300, [0x12E] = 2, [0x12C] = 3: y = -0x302: not blocked", 0xA300, -0x302, 0x00020003, 0),
    FL("floor 0x9F00: base -0xF80, y = -0xF80: blocked", 0x9F00, -0xF80, 0, 0x9F00),
    FL("floor 0x9F00: y = -0xF81: not blocked", 0x9F00, -0xF81, 0, 0),
    FL("floor 0x80FF: base 0, y = 0: blocked", 0x80FF, 0, 0, 0x80FF),
    FL("floor 0x80FF: y = -1: not blocked", 0x80FF, -1, 0, 0),
    FL("floor 0xFFFF (base -0xF80, 3 steps): y = 0: blocked at once, the low 16 bits", 0xFFFF, 0, 0, 0xFFFF),
    ROW("a floor in another cell does not block (cell 18 = 0x8300, y = -0x180); the own cell holds the empty record 1", .pos = {0, -0x180, 0}, .tile = {1, 0, (s16)0x8300, 0}, C4,
        .rec = {REMPTY}, .ret = 0, .fe = 0xA6),
    ROW("floors in all four cells, y inside none of the own cell's: 0 (negative tiles are not duplicates: all four listed)", .pos = {0, -0x181, 0},
        .tile = {(s16)0x8300, (s16)0x8300, (s16)0x8300, (s16)0x8300}, C4, .ret = 0, .fe = 0xA6),
    ROW("the own floor blocks after the record cell 17 missed: 0x8300", .pos = {0, -0x180, 0}, .tile = {(s16)0x8300, 0, 0, 1}, C4, BT, .rec = {R1(0, SB(0, 3))}, .ret = 0x8300,
        .fe = 0),
    ROW("cell 17's record hits first (walked before the own cell): 0x30001 although the floor would block", .pos = {0, -0x180, 0}, .tile = {(s16)0x8300, 0, 0, 1}, C4, BT,
        .rec = {R1(0, SBY(-0x200, -0x100, 0, 3))}, .ret = 0x30001, .fe = 0),
    /* the record walk: one cell, one box, one part */
    ROW("hit: type 0, param 0: 1", STD, BT, .rec = {R1(0, SB(0, 0))}, .ret = 1, .fe = 0),
    ROW("param 0xA: 0xA0001", STD, BT, .rec = {R1(0, SB(0, 0xA))}, .ret = 0xA0001, .fe = 0),
    ROW("param 0xF: 0xF0001", STD, BT, .rec = {R1(0, SB(0, 0xF))}, .ret = 0xF0001, .fe = 0),
    ROW("param 0x10: the nibble is 0: 1", STD, BT, .rec = {R1(0, SB(0, 0x10))}, .ret = 1, .fe = 0),
    ROW("param 0x4005: 0x50001", STD, BT, .rec = {R1(0, SB(0, 0x4005))}, .ret = 0x50001, .fe = 0),
    ROW("param 0x8003, arg3 0 (class 0): not skipped: 0x30001", STD, BT, .arg3 = 0, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0x30001, .fe = 0),
    ROW("param 0x8003, arg3 0x0F (class 0): 0x30001", STD, BT, .arg3 = 0x0F, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0x30001, .fe = 0),
    ROW("param 0x8003, arg3 0x10: skipped, no part runs: 0", STD, BT, .arg3 = 0x10, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0, .fe = 0xA6),
    ROW("param 0x8003, arg3 0x20: skipped", STD, BT, .arg3 = 0x20, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0, .fe = 0xA6),
    ROW("param 0x8003, arg3 0xA0 (the class 0x80): skipped", STD, BT, .arg3 = 0xA0, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0, .fe = 0xA6),
    ROW("param 0x8003, arg3 0xFF: skipped", STD, BT, .arg3 = 0xFF, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0, .fe = 0xA6),
    ROW("param 0x8003, arg3 0xFFFF: skipped", STD, BT, .arg3 = 0xFFFF, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0, .fe = 0xA6),
    ROW("param 0x8003, arg3 0x1E0: skipped (class 0xE0)", STD, BT, .arg3 = 0x1E0, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0, .fe = 0xA6),
    ROW("param 0x8003, arg3 0x100 (class 0: no bit in 0xE0): 0x30001", STD, BT, .arg3 = 0x100, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0x30001, .fe = 0),
    ROW("param 0x8003, arg3 0x11F (class 0): 0x30001", STD, BT, .arg3 = 0x11F, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0x30001, .fe = 0),
    ROW("param 0x8003, arg3 0x1000 (class 0): 0x30001", STD, BT, .arg3 = 0x1000, .rec = {R1(0, SB(0, 0x8003))}, .ret = 0x30001, .fe = 0),
    ROW("param 0x7FFF, arg3 0x10: not skipped: 0xF0001", STD, BT, .arg3 = 0x10, .rec = {R1(0, SB(0, 0x7FFF))}, .ret = 0xF0001, .fe = 0),
    ROW("param 0x4003, arg3 0x10: not skipped", STD, BT, .arg3 = 0x10, .rec = {R1(0, SB(0, 0x4003))}, .ret = 0x30001, .fe = 0),
    ROW("y = 4: in", .pos = {0, 4, 0}, T1, C4, BT, .rec = {R1(0, SB(0, 0))}, .ret = 1, .fe = 0),
    ROW("y = 5: out (5 < 5), the part ran (marker 0): 0", .pos = {0, 5, 0}, T1, C4, BT, .rec = {R1(0, SB(0, 0))}, .ret = 0, .fe = 0),
    ROW("y = -4: in", .pos = {0, -4, 0}, T1, C4, BT, .rec = {R1(0, SB(0, 0))}, .ret = 1, .fe = 0),
    ROW("y = -5: out (-5 < -5): 0", .pos = {0, -5, 0}, T1, C4, BT, .rec = {R1(0, SB(0, 0))}, .ret = 0, .fe = 0),
    ROW("shape 0x0C: marker 1, the heights stay [-5, 5]: 1", STD, BT, .rec = {R1(0, SB(0x0C, 0))}, .ret = 1, .fe = 1),
    ROW("shape 0x0D: marker 4: 1", STD, BT, .rec = {R1(0, SB(0x0D, 0))}, .ret = 1, .fe = 4),
    ROW("two parts, the first hits (marker 1): 0x50001, the second never runs", STD, BT, .rec = {R1(0, BOX2(P(0x0C, 5), P(0x0D, 7)))}, .ret = 0x50001, .fe = 1),
    ROW("two parts, the first misses the height (10..20, marker 4), the second hits: 0x70001", STD, BT, .rec = {R1(0, BOX2(PY(10, 20, 0x0D, 5), P(0x0C, 7)))}, .ret = 0x70001,
        .fe = 1),
    ROW("two parts, both miss: 0, the last marker (1) stays", STD, BT, .rec = {R1(0, BOX2(PY(10, 20, 0x0D, 5), PY(10, 20, 0x0C, 7)))}, .ret = 0, .fe = 1),
    ROW("two parts, the first flagged and skipped (arg3 0x10), the second hits: 0x70001", STD, BT, .arg3 = 0x10, .rec = {R1(0, BOX2(P(0x0D, 0x8005), P(0x0C, 7)))}, .ret = 0x70001,
        .fe = 1),
    ROW("two parts, both skipped (arg3 0x10): 0, no marker", STD, BT, .arg3 = 0x10, .rec = {R1(0, BOX2(P(0x0D, 0x8001), P(0x0C, 0x8002)))}, .ret = 0, .fe = 0xA6),
    ROW("two parts but the box's count is 1: the second never runs: 0", STD, BT, .rec = {R1(0, BOXN(1, PY(10, 20, 0x0D, 5), P(0x0C, 7)))}, .ret = 0, .fe = 4),
    ROW("the box far to the right: E304 answers 0, no part runs: 0", STD, .rec = {R1(0, FAR(0, 3))}, .ret = 0, .fe = 0xA6),
    ROW("two boxes: the first far, the second taken: 0x30001", STD, BT, .rec = {RB2(FAR(0x0D, 5), SB(0x0C, 3))}, .ret = 0x30001, .fe = 1),
    ROW("two boxes: the first taken and missing (marker 4), the second hits (marker 1): 0x70001", STD, BT, .rec = {RB2(SBY(10, 20, 0x0D, 5), SB(0x0C, 7))}, .ret = 0x70001, .fe = 1),
    ROW("two boxes: both would hit, the first answers: 0x30001", STD, BT, .rec = {RB2(SB(0x0C, 3), SB(0x0D, 9))}, .ret = 0x30001, .fe = 1),
    ROW("two boxes, both missing: 0, the last box's marker (4)", STD, BT, .rec = {RB2(SBY(10, 20, 0x0C, 5), SBY(10, 20, 0x0D, 7))}, .ret = 0, .fe = 4),
    ROW("an empty list: skipped: 0", STD, .rec = {REMPTY}, .ret = 0, .fe = 0xA6),
    /* the list choice: the flags' low 12 bits; the decoy list (param 7, shape 0x0D, every height) holds the other */
    ROW("flags 1: the list at the chain's +4 (the decoy at +8): 0x20001", STD, BT, .rec = {RF(1, 0x80, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    ROW("flags 0: the list at +8 (the decoy at +4): 0x20001", STD, BT, .rec = {RF(0, 0x80, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    ROW("flags 0xF000 (the low 12 bits zero): the list at +8", STD, BT, .rec = {RF(0xF000, 0x80, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    ROW("flags 0xF001: the list at +4", STD, BT, .rec = {RF(0xF001, 0x80, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    ROW("flags 0x0FFF: the list at +4", STD, BT, .rec = {RF(0x0FFF, 0x80, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    ROW("flags 0x0800: the list at +4", STD, BT, .rec = {RF(0x0800, 0x80, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    ROW("flags 0x1000: the list at +8", STD, BT, .rec = {RF(0x1000, 0x80, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    /* the record word's top byte is masked off */
    ROW("record word top byte 0 (a bare 24-bit address): the same", STD, BT, .rec = {RF(0, 0x00, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    ROW("record word top byte 0xA0 (KSEG1): the same", STD, BT, .rec = {RF(0, 0xA0, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    ROW("record word top byte 0xFF: the same", STD, BT, .rec = {RF(1, 0xFF, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    ROW("record word top byte 0x01: the same", STD, BT, .rec = {RF(0, 0x01, SB(0, 2))}, .ret = 0x20001, .fe = 0),
    /* several cells: walked from the last listed to the first; the record is selected by the tile (stride 12) */
    ROW("cells 34 (rec 2) and 17 (rec 1) both hit: cell 17 is walked first: 0x30001", .pos = {0, 0, 0}, .tile = {2, 0, 0, 1}, C4, BT,
        .rec = {R1(0, SB(0, 3)), R1(0, SB(0, 4))}, .ret = 0x30001, .fe = 0),
    ROW("cell 17's record misses (far box), cell 34's (record 2) hits: 0x40002", .pos = {0, 0, 0}, .tile = {2, 0, 0, 1}, C4, BT, .rec = {R1(0, FAR(0, 3)), R1(0, SB(0, 4))},
        .ret = 0x40002, .fe = 0),
    ROW("cell 17's record misses (height), cell 34's hits: 0x40002", .pos = {0, 0, 0}, .tile = {2, 0, 0, 1}, C4, BT, .rec = {R1(0, SBY(10, 20, 0x0D, 3)), R1(0, SB(0, 4))},
        .ret = 0x40002, .fe = 0),
    ROW("four records in the four cells, all hit: cell 17 (record 4) first: 0x40004", .pos = {0, 0, 0}, .tile = {1, 2, 3, 4}, C4, BT,
        .rec = {R1(0, SB(0, 1)), R1(0, SB(0, 2)), R1(0, SB(0, 3)), R1(0, SB(0, 4))}, .ret = 0x40004, .fe = 0),
    ROW("four records, 4 misses: cell 18 (record 3) answers: 0x30003", .pos = {0, 0, 0}, .tile = {1, 2, 3, 4}, C4, BT,
        .rec = {R1(0, SB(0, 1)), R1(0, SB(0, 2)), R1(0, SB(0, 3)), R1(0, FAR(0, 4))}, .ret = 0x30003, .fe = 0),
    ROW("four records, 4 and 3 miss: cell 33 (record 2) answers: 0x20002", .pos = {0, 0, 0}, .tile = {1, 2, 3, 4}, C4, BT,
        .rec = {R1(0, SB(0, 1)), R1(0, SB(0, 2)), R1(0, FAR(0, 3)), R1(0, FAR(0, 4))}, .ret = 0x20002, .fe = 0),
    ROW("four records, only the own cell's (record 1) hits: 0x10001", .pos = {0, 0, 0}, .tile = {1, 2, 3, 4}, C4, BT,
        .rec = {R1(0, SB(0, 1)), R1(0, FAR(0, 2)), R1(0, FAR(0, 3)), R1(0, FAR(0, 4))}, .ret = 0x10001, .fe = 0),
    /* the cell list: a positive tile equal to one already listed is dropped */
    ROW("tiles {1, 0, 0, 1}: cell 17 is a duplicate: 3 cells", .pos = {0, 0, 0}, .tile = {1, 0, 0, 1}, .ncell = 3, .cells = {34, 33, 18}, BT, .rec = {R1(0, SB(0, 1))}, .ret = 0x10001,
        .fe = 0),
    ROW("tiles {1, 1, 1, 1}: only cell 34 is listed", .pos = {0, 0, 0}, .tile = {1, 1, 1, 1}, .ncell = 1, .cells = {34}, BT, .rec = {R1(0, SB(0, 1))}, .ret = 0x10001, .fe = 0),
    ROW("tiles {1, 1, 0, 0}: cell 33 is a duplicate: {34, 18, 17}", .pos = {0, 0, 0}, .tile = {1, 1, 0, 0}, .ncell = 3, .cells = {34, 18, 17}, BT, .rec = {R1(0, SB(0, 1))},
        .ret = 0x10001, .fe = 0),
    ROW("tiles {2, 1, 0, 1}: cell 17 duplicates cell 33's tile: {34, 33, 18}, cell 33 (record 1) is walked first: 0x10001", .pos = {0, 0, 0}, .tile = {2, 1, 0, 1}, .ncell = 3, .cells = {34, 33, 18}, BT,
        .rec = {R1(0, SB(0, 1)), R1(0, SB(0, 2))}, .ret = 0x10001, .fe = 0),
    ROW("tiles {1, 0, 0, 2}: different tiles: all four", .pos = {0, 0, 0}, .tile = {1, 0, 0, 2}, C4, BT, .rec = {R1(0, FAR(0, 1)), R1(0, SB(0, 2))}, .ret = 0x20002, .fe = 0),
    /* the record's own position and the wrap of the halfword sums */
    ROW("record at (10, 20, 30), box [-15, -5] x [-35, -25], part y -25..-15: box [-5, 5]^2, heights [-5, 5]: hit", STD, BT,
        .rec = {RO(10, 20, 30, BOX(-15, -5, -35, -25, PY(-25, -15, 0, 0)))}, .ret = 1, .fe = 0),
    ROW("record x 32765, x0 = 32766, x1 = -32760: box [-5, 5] after the wrap: hit", STD, BT, .rec = {RO(32765, 0, 0, BOX(32766, -32760, -5, 5, P(0, 0)))}, .ret = 1, .fe = 0),
    ROW("record z 32765, z0 = 32766, z1 = -32760: box [-5, 5] after the wrap: hit", STD, BT, .rec = {RO(0, 0, 32765, BOX(-5, 5, 32766, -32760, P(0, 0)))}, .ret = 1, .fe = 0),
    ROW("record height 100, part -105..-95: heights [-5, 5]: hit", STD, BT, .rec = {RO(0, 100, 0, BOX(-5, 5, -5, 5, PY(-105, -95, 0, 0)))}, .ret = 1, .fe = 0),
    ROW("record height 32760, part 0..20: box[5] wraps to -32756, y = 32765: out: 0", .pos = {0, 32765, 0}, T1, C4, BT, .rec = {RO(0, 32760, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))},
        .ret = 0, .fe = 0),
    ROW("record height 32747, part 0..20: box[5] = 32767, y = 32760: in", .pos = {0, 32760, 0}, T1, C4, BT, .rec = {RO(0, 32747, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))}, .ret = 1,
        .fe = 0),
    ROW("record height 32748, part 0..20: box[5] wraps, y = 32760: out", .pos = {0, 32760, 0}, T1, C4, BT, .rec = {RO(0, 32748, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))}, .ret = 0,
        .fe = 0),
    ROW("record height -32768, part 0..20: y = -32760: in", .pos = {0, -32760, 0}, T1, C4, BT, .rec = {RO(0, -32768, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))}, .ret = 1, .fe = 0),
    /* the vector: [0x126], [0x124] move the box's x range, [0x12A], [0x128] its z range (E304 trims it), [0x12E], [0x12C] the heights (Map_part_slope_height) */
    ROW("vector word 0 = (3 << 16) | 2: box x [-8, 3]: the trimmed box is stored", STD, .hasvec = 1, .vw = {0x00030002, 0, 0}, .box_taken = 1, .bto = {-8, 3, -5, 5},
        .rec = {R1(0, SB(0, 0))}, .ret = 1, .fe = 0),
    ROW("the same at x = 3: out (3 < 3): 0", .pos = {3, 0, 0}, T1, C4, .hasvec = 1, .vw = {0x00030002, 0, 0}, .rec = {R1(0, SB(0, 0))}, .ret = 0, .fe = 0xA6),
    ROW("the same at x = 2: in", .pos = {2, 0, 0}, T1, C4, .hasvec = 1, .vw = {0x00030002, 0, 0}, .box_taken = 1, .bto = {-8, 3, -5, 5}, .rec = {R1(0, SB(0, 0))}, .ret = 1,
        .fe = 0),
    ROW("vector word 1 = (4 << 16) | 1: box z [-9, 4]", STD, .hasvec = 1, .vw = {0, 0x00040001, 0}, .box_taken = 1, .bto = {-5, 5, -9, 4}, .rec = {R1(0, SB(0, 0))}, .ret = 1,
        .fe = 0),
    ROW("both words: box [-8, 3] x [-9, 4]", STD, .hasvec = 1, .vw = {0x00030002, 0x00040001, 0}, .box_taken = 1, .bto = {-8, 3, -9, 4}, .rec = {R1(0, SB(0, 0))}, .ret = 1,
        .fe = 0),
    ROW("vector word 2 = (2 << 16) | 3: heights [-7, 2]: y = 1 in", .pos = {0, 1, 0}, T1, C4, BT, .hasvec = 1, .vw = {0, 0, 0x00020003}, .rec = {R1(0, SB(0, 0))}, .ret = 1,
        .fe = 0),
    ROW("the same, y = 2: out (2 < 2)", .pos = {0, 2, 0}, T1, C4, BT, .hasvec = 1, .vw = {0, 0, 0x00020003}, .rec = {R1(0, SB(0, 0))}, .ret = 0, .fe = 0),
    ROW("the same, y = -6: in", .pos = {0, -6, 0}, T1, C4, BT, .hasvec = 1, .vw = {0, 0, 0x00020003}, .rec = {R1(0, SB(0, 0))}, .ret = 1, .fe = 0),
    ROW("the same, y = -7: out (-7 < -7)", .pos = {0, -7, 0}, T1, C4, BT, .hasvec = 1, .vw = {0, 0, 0x00020003}, .rec = {R1(0, SB(0, 0))}, .ret = 0, .fe = 0),
    /* the box test table: the first part's type chooses the entry ((type & 0xF0) >> 4); a type of 0x100 and up skips the box without a call */
    ROW("type 0x100: the box is skipped, no callback called: 0", STD, .rec = {R1(0, SB(0x100, 5))}, .ret = 0, .fe = 0xA6),
    ROW("type 0x1F0 (index 15 if it were looked up): skipped: 0", STD, .rec = {R1(0, SB(0x1F0, 5))}, .ret = 0, .fe = 0xA6),
    ROW("type 0x80: index 8 (accept): the callback sees (box [-5, 5]^2, 0x80); the part runs (marker 0): 0x60001", STD, .rec = {R1(0, SB(0x80, 6))}, .ret = 0x60001, .fe = 0, .sbc = 1,
        .sbt = 0x80, .sbb = {-5, 5, -5, 5}),
    ROW("type 0x90: index 9 (reject): no part: 0", STD, .rec = {R1(0, SB(0x90, 6))}, .ret = 0, .fe = 0xA6, .sbc = 1, .sbt = 0x90, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xA0: index 10 (accept with -1: non-zero): 0x60001", STD, .rec = {R1(0, SB(0xA0, 6))}, .ret = 0x60001, .fe = 0, .sbc = 1, .sbt = 0xA0, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xB0: index 11 (reject): 0", STD, .rec = {R1(0, SB(0xB0, 6))}, .ret = 0, .fe = 0xA6, .sbc = 1, .sbt = 0xB0, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xC0: index 12 (accept): 0x60001", STD, .rec = {R1(0, SB(0xC0, 6))}, .ret = 0x60001, .fe = 0, .sbc = 1, .sbt = 0xC0, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xE0: index 14 (accept with -1): 0x60001", STD, .rec = {R1(0, SB(0xE0, 6))}, .ret = 0x60001, .fe = 0, .sbc = 1, .sbt = 0xE0, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xFF: index 15 (accept): the whole type 0xFF is passed: 0x60001", STD, .rec = {R1(0, SB(0xFF, 6))}, .ret = 0x60001, .fe = 0, .sbc = 1, .sbt = 0xFF,
        .sbb = {-5, 5, -5, 5}),
    ROW("two parts: the first's type 0x90 (reject) decides, the second is never looked at: 0", STD, .rec = {R1(0, BOX2(P(0x90, 1), P(0x00, 2)))}, .ret = 0, .fe = 0xA6, .sbc = 1,
        .sbt = 0x90, .sbb = {-5, 5, -5, 5}),
    ROW("two parts: the first's type 0 (E304 accepts), the second's 0x90 is only the part type: 0x10001", STD, BT, .rec = {R1(0, BOX2(P(0x00, 1), P(0x90, 2)))}, .ret = 0x10001,
        .fe = 0),
    ROW("type 0x10 (index 1, E304), a ramp: box[5] = -5 + 10 * 5 / 10 = 0 at z = 0, y = -1: -5 < -1 < 0: 0x10001", .pos = {0, -1, 0}, T1, C4, BT, .rec = {R1(0, SB(0x10, 1))},
        .ret = 0x10001, .fe = 0),
    ROW("type 0x10 at y = 0: 0 < 0 is false: 0 (the ramp's marker 0: the far end is not exceeded)", STD, BT, .rec = {R1(0, SB(0x10, 1))}, .ret = 0, .fe = 0),
    ROW("two boxes: the first rejected by a callback (0x90), the second hits: 0x30001", STD, BT, .rec = {RB2(SB(0x90, 1), SB(0x00, 3))}, .ret = 0x30001, .fe = 0, .sbc = 1,
        .sbt = 0x90, .sbb = {-5, 5, -5, 5}),
    /* the vector reaches the callbacks' box too: E304 is not involved at the indices 8..15, so the box is the raw one */
    ROW("type 0x80 with the vector word 0 = (3 << 16) | 2: the callback gets the untrimmed box [-5, 5]^2", STD, .hasvec = 1, .vw = {0x00030002, 0, 0}, .rec = {R1(0, SB(0x80, 6))},
        .ret = 0x60001, .fe = 0, .sbc = 1, .sbt = 0x80, .sbb = {-5, 5, -5, 5}),
};

typedef struct {
    s16 pos[3], pos2[3];
    int src, src2, hasvec;
    u32 vw[3], arg3;
} In;

typedef struct {
    unsigned n_cases, n_early_x, n_early_z, n_nocell, n_full, n_floor_own, n_floor_other, n_floor1, n_floor2, n_rec, n_l4, n_l8, n_box_in, n_box_out, n_box_big, n_box_rej, n_parts2, n_flag, n_ymiss,
        n_hit, n_hi_idx, n_cells2, n_vec, n_novec, n_cls0, n_cls1, n_src[3], n_src2[5], n_hi_edge, n_dup, n_nonzero, n_zero;
} Counts;
static Counts ct;
static unsigned fx_fail;

static void fill_scratch(void) {
    u32 k;

    for (k = SP_LO; k < SP_LO + SP_LEN; k++)
        g_scratch[k] = 0xA6;
}

/* the 8 bytes of a point: x, y, z, 0x1234 as little-endian halfwords */
static void lit8(const s16 *pos, u8 *out) {
    u16 v[4];

    v[0] = (u16)pos[0];
    v[1] = (u16)pos[1];
    v[2] = (u16)pos[2];
    v[3] = 0x1234;
    memcpy(out, v, 8);
}

static void locate(const In *in, u8 **p, u8 **q) {
    *p = in->src == 0 ? ps1ram + ARGS : in->src == 1 ? ps1ram + ARGS + 1 : g_scratch + 0xBC;
    switch (in->src2) {
    case 0:
        *q = ps1ram + ARGS + 0x10;
        break;
    case 1:
        *q = ps1ram + ARGS + 0x11;
        break;
    case 2:
        *q = g_scratch + 0xC4;
        break;
    case 3:
        *q = g_scratch + 0xC0;
        break;
    default:
        *q = *p;
        break;
    }
}
/* the arguments' bytes at their places (pos first, then pos2: the combinations that would overwrite pos are not generated) */
static void place(const In *in) {
    u8 lit[8], *p, *q;

    locate(in, &p, &q);
    lit8(in->pos, lit);
    memcpy(p, lit, 8);
    if (in->src2 != 4) {
        lit8(in->pos2, lit);
        memcpy(q, lit, 8);
    }
}

/* S+0xC0..0xCF after the copies, derived by hand from the places (not by running the loads): see the header */
static void lit_copy(const In *in, u8 *out) {
    u8 a[8], b[8];

    lit8(in->pos, a);
    lit8(in->pos2, b);
    memcpy(out, a, 8);
    switch (in->src2) {
    case 0:
    case 1:
        memcpy(out + 8, b, 8); /* PS1-layout */
        break;
    case 2: /* the bytes 0xC4..0xCB after the first copy: pos's second word, then pos2's second word as it lay */
        memcpy(out + 8, a + 4, 4); /* PS1-layout */
        memcpy(out + 12, b + 4, 4); /* PS1-layout */
        break;
    case 3: /* the bytes 0xC0..0xC7 after the first copy: pos */
        memcpy(out + 8, a, 8); /* PS1-layout */
        break;
    default:
        if (in->src == 2) { /* pos2 = S+0xBC: 0xBC..0xBF (pos's first word, untouched), 0xC0..0xC3 (the first copy's first word, again pos's) */
            memcpy(out + 8, a, 4); /* PS1-layout */
            memcpy(out + 12, a, 4); /* PS1-layout */
        } else {
            memcpy(out + 8, a, 8); /* PS1-layout */
        }
        break;
    }
}

/* the expected image of a fixture row: the initial image with exactly these changes, every other byte as it was */
static void build_want(const Fx *fx, const In *in, const Img *init, Img *want) {
    u8 *sp = want->b; /* the image of the scratchpad window: index = scratchpad offset - SP_LO */
    u8 cp[16];
    u32 k;
    int j, early = fx->ret == RET_JUMP || fx->ret == RET_NOCELL;
    static const u32 w_at[3] = {0x124, 0x128, 0x12C};

    memcpy(want, init, sizeof(Img));
    lit_copy(in, cp);
    memcpy(sp + (0xC0 - SP_LO), cp, 16);
    if (early)
        return;
    for (j = 0; j < fx->ncell; j++)
        wr16(sp + (0x118 - SP_LO), 2u * (u32)j, (u16)fx->cells[j]);
    for (j = 0; j < 3; j++) {
        u32 v = fx->hasvec ? fx->vw[j] : 0;

        for (k = 0; k < 4; k++)
            sp[w_at[j] + k - SP_LO] = (u8)(v >> (8 * k));
    }
    if (fx->box_taken) {
        wr16(sp + (0xF0 - SP_LO), 0, (u16)fx->bto[0]);
        wr16(sp + (0xF4 - SP_LO), 0, (u16)fx->bto[2]);
        wr16(sp + (0xF8 - SP_LO), 0, (u16)fx->bto[1]);
        wr16(sp + (0xFC - SP_LO), 0, (u16)fx->bto[3]);
    }
    if (fx->fe != 0xA6)
        sp[0xFE - SP_LO] = fx->fe;
}

#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            fails_now++;                                                                                                                                      \
        if (!quiet)                                                                                                                                           \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)
static unsigned fails_now;
static int quiet;

static struct {
    int on, sp;
    u32 off;
} g_stray;
static void stray_store(void) {
    if (g_stray.on) {
        if (g_stray.sp)
            g_scratch[g_stray.off] ^= 0x5A;
        else
            ps1ram[g_stray.off] ^= 0x5A;
    }
}

static void check_outside(const char *what, const char *who) {
    u32 off = 0;
    int w = outside_diff(&off);

    if (w) {
        fails_now++;
        if (!quiet) {
            fprintf(stderr, "%s: %s left %s byte 0x%X changed outside the windows\n", what, who, w == 1 ? "ps1ram" : "scratchpad", off);
            functest_check(0, "no byte outside the windows changed", __FILE__, __LINE__);
        }
        g_dirty = 1;
    }
}

/* runs the model and the C on the same input (a fixture row also against its literal result and image) */
static void run_one(const Fx *fx, const char *what, const In *in) {
    static Img init, img_m, img_c, want;
    static Stat st;
    u8 *p, *q;
    s32 mret, ret;
    unsigned m_calls, c_calls;
    u32 m_type, c_type;
    s16 m_box[4], c_box[4];
    s32 *vec = in->hasvec ? (s32 *)(ps1ram + TS_VEC) : NULL;
    int ok;

    locate(in, &p, &q);
    if (g_dirty) {
        Img keep;

        img_get(&keep);
        restore_orig();
        img_put(&keep);
        g_dirty = 0;
    }
    img_get(&init);
    memset(&st, 0, sizeof(st));
    sb_calls = 0;
    mret = model(p, q, vec, in->arg3, &st);
    stray_store();
    check_outside(what, "the model");
    m_calls = sb_calls;
    m_type = sb_type;
    memcpy(m_box, sb_box, 8);
    img_get(&img_m);
    if (g_dirty) {
        restore_orig();
        g_dirty = 0;
    }
    img_put(&init);
    sb_calls = 0;
    ret = Map_probe_move_blocked(p, q, vec, in->arg3);
    stray_store();
    check_outside(what, "the C");
    c_calls = sb_calls;
    c_type = sb_type;
    memcpy(c_box, sb_box, 8);
    img_get(&img_c);
    if (g_dirty) {
        restore_orig();
        g_dirty = 0;
    }
    ok = ret == mret && memcmp(&img_m, &img_c, sizeof(Img)) == 0 && m_calls == c_calls && (m_calls == 0 || (m_type == c_type && memcmp(m_box, c_box, 8) == 0));
    if (!ok && !quiet)
        fprintf(stderr, "Map_probe_move_blocked %s: C %d (0x%X) model %d (0x%X); callbacks %u/%u; the images %s\n", what, (int)ret, (unsigned)ret, (int)mret, (unsigned)mret, c_calls, m_calls,
                memcmp(&img_m, &img_c, sizeof(Img)) == 0 ? "equal" : "differ");
    RK(ok);
    if (fx != NULL) {
        ok = mret == fx->ret && ret == fx->ret && c_calls == fx->sbc && (fx->sbc == 0 || (c_type == fx->sbt && memcmp(c_box, fx->sbb, 8) == 0));
        if (!ok) {
            if (!quiet)
                fprintf(stderr, "Map_probe_move_blocked fixture \"%s\": model 0x%X C 0x%X want 0x%X; callbacks %u want %u\n", what, (unsigned)mret, (unsigned)ret, (unsigned)fx->ret, c_calls,
                        (unsigned)fx->sbc);
            fx_fail++;
        }
        RK(ok);
        build_want(fx, in, &init, &want);
        ok = quiet ? (!fi_differs(want.b, img_m.b, IMG_LEN) && !fi_differs(want.b, img_c.b, IMG_LEN))
                   : (!fi_cmp(what, "the model", want.b, img_m.b, 0, IMG_LEN) && !fi_cmp(what, "the C", want.b, img_c.b, 0, IMG_LEN));
        if (!ok)
            fx_fail++;
        RK(ok);
        RK(big_control(want.b, img_c.b, img_m.b) && fi_control(want.b, img_c.b, img_m.b, SP_LEN));
    } else {
        ct.n_cases++;
        ct.n_early_x += st.gate_x > 0;
        ct.n_early_z += st.gate_z > 0;
        ct.n_nocell += st.nocell > 0;
        ct.n_full += st.cells > 0;
        ct.n_floor_own += st.floor_own > 0;
        ct.n_floor_other += st.floor_other > 0;
        ct.n_floor1 += st.floor_hit1 > 0;
        ct.n_floor2 += st.floor_hit2 > 0;
        ct.n_rec += st.rec > 0;
        ct.n_l4 += st.l4 > 0;
        ct.n_l8 += st.l8 > 0;
        ct.n_box_in += st.box_in > 0;
        ct.n_box_out += st.box_rej > 0;
        ct.n_box_big += st.box_big > 0;
        ct.n_box_rej += st.box_rej > 0 && st.box_in > 0;
        ct.n_parts2 += st.parts_run > 1;
        ct.n_flag += st.parts_flag > 0;
        ct.n_ymiss += st.parts_ymiss > 0;
        ct.n_hit += st.hit > 0;
        ct.n_hi_idx += st.hi_idx > 0;
        ct.n_cells2 += st.cells > 1;
        ct.n_vec += in->hasvec != 0;
        ct.n_novec += in->hasvec == 0;
        ct.n_cls0 += Pool_class_of_id(in->arg3) == 0;
        ct.n_cls1 += Pool_class_of_id(in->arg3) != 0;
        ct.n_src[in->src]++;
        ct.n_src2[in->src2]++;
        ct.n_nonzero += mret != 0;
        ct.n_zero += mret == 0;
    }
}

static void fx_list(TsList *l, const FxRec *f, int taken) {
    int b, j;

    l->nbox = taken ? f->nbox : 1;
    for (b = 0; b < l->nbox; b++) {
        TsBox *t = &l->box[b];
        const FxBox *x = taken ? &f->box[b] : &(const FxBox){-5, 5, -5, 5, 1, {PY(-100, 100, 0x0D, 7)}};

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

static void put_vec(int hasvec, const u32 *w) {
    int j;

    if (hasvec)
        for (j = 0; j < 3; j++)
            wr32(ps1ram + TS_VEC, 4u * (u32)j, w[j]);
}

static void fx_run(const Fx *x) {
    static TsScene s;
    static const int cell[4] = {34, 33, 18, 17};
    In in;
    int i, r;

    memset(&s, 0, sizeof(s));
    s.orgx = ORG;
    s.orgz = ORG;
    for (i = 0; i < 4; i++)
        s.tile[cell[i]] = x->tile[i];
    for (r = 1; r <= 4; r++) {
        const FxRec *f = &x->rec[r - 1];
        TsRec *q = &s.rec[r];
        int l4 = (f->fl & 0xFFF) != 0;

        q->hi = f->hi;
        q->flags = f->fl;
        q->org[0] = (u16)f->ox;
        q->org[1] = (u16)f->oy;
        q->org[2] = (u16)f->oz;
        fx_list(l4 ? &q->l4 : &q->l8, f, 1);
        fx_list(l4 ? &q->l8 : &q->l4, f, 0);
    }
    set_table(&s);
    fill_scratch();
    ts_write(&s);
    put_decoy0();
    put_table_hi();
    put_vec(x->hasvec, x->vw);
    memset(&in, 0, sizeof(in));
    memcpy(in.pos, x->pos, sizeof(in.pos));
    memcpy(in.pos2, x->has2 ? x->pos2 : x->pos, sizeof(in.pos2));
    in.src = x->src;
    in.src2 = x->src2;
    in.hasvec = x->hasvec;
    memcpy(in.vw, x->vw, sizeof(in.vw));
    in.arg3 = x->arg3;
    place(&in);
    run_one(x, x->name, &in);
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

/* the types the markers know (the ramps, the two-sided and four-quadrant shapes, the diagonals), unknown ones, the callbacks' indices 8..15 and >= 0x100 */
static u16 rnd_type(void) {
    static const u16 known[] = {0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x10, 0x11, 0x12, 0x13, 0x18, 0x19, 0x1A, 0x1B, 0x24, 0x25, 0x34, 0x35, 0x44, 0x45, 0x54, 0x55};
    u32 r = rng() % 12;

    if (r == 0)
        return (u16)rnd(0x80, 0xFF);
    if (r == 1)
        return (u16)rnd(0x100, 0x1FF);
    if (r < 5)
        return known[rng() % (sizeof(known) / sizeof(known[0]))];
    return (u16)rnd(0, 0x7F);
}

static void gen_case(TsScene *s, In *in, int *srcsel) {
    int i, r, b, j;
    s32 px, pz, cx, cz;
    s32 vh[6];
    int own_floor = 0;

    memset(s, 0, sizeof(*s));
    memset(in, 0, sizeof(*in));
    px = rnd(-0x3F0, 0x3F0);
    pz = rnd(-0x3F0, 0x3F0);
    s->orgx = (u8)(61 + (int)(rng() % 3));
    s->orgz = (u8)(61 + (int)(rng() % 3));
    in->pos[0] = (s16)px;
    in->pos[1] = (s16)rnd(-0x800, 0x200);
    in->pos[2] = (s16)pz;
    /* pos2: near pos mostly; 1 in 12 a large point with the gates' sign difference; 1 in 12 any */
    {
        u32 g = rng() % 12;

        in->pos2[0] = (s16)(px + rnd(-40, 40));
        in->pos2[1] = (s16)(in->pos[1] + rnd(-40, 40));
        in->pos2[2] = (s16)(pz + rnd(-40, 40));
        if (g == 0) { /* the x gate */
            s32 big = (rng() % 2 ? 1 : -1) * (0x4000 + rnd(-2, 2));

            in->pos[0] = (s16)big;
            in->pos2[0] = (s16)(big > 0 ? -rnd(1, 5) : rnd(1, 5));
        } else if (g == 1) { /* the z gate */
            s32 big = (rng() % 2 ? 1 : -1) * (0x4000 + rnd(-2, 2));

            in->pos[2] = (s16)big;
            in->pos2[2] = (s16)(big > 0 ? -rnd(1, 5) : rnd(1, 5));
        } else if (g == 2) {
            in->pos2[0] = (s16)rnd(-0x8000, 0x7FFF);
            in->pos2[1] = (s16)rnd(-0x8000, 0x7FFF);
            in->pos2[2] = (s16)rnd(-0x8000, 0x7FFF);
        } else if (g == 3) { /* small points across zero */
            in->pos[0] = (s16)rnd(-6, 6);
            in->pos[2] = (s16)rnd(-6, 6);
            in->pos2[0] = (s16)rnd(-6, 6);
            in->pos2[2] = (s16)rnd(-6, 6);
        }
        px = in->pos[0];
        pz = in->pos[2];
    }
    for (i = 0; i < TS_W * TS_H; i++) {
        u32 t = rng() % 20;

        s->tile[i] = t < 8 ? 0 : t < 12 ? (s16)(0x8000 | (rng() & 0x7FFF)) : (s16)(1 + (int)(rng() % TS_MAXREC));
    }
    cx = ((px + 0x8000) >> 9) - s->orgx;
    cz = ((pz + 0x8000) >> 9) - s->orgz;
    if (cx >= 0 && cx < TS_W && cz >= 0 && cz < TS_H && rng() % 10 != 0) { /* the own cell is usually not 0 (else the early 0x40000000) */
        int t = (int)(rng() % 10);

        if (t < 3) {
            s->tile[cx + cz * TS_W] = (s16)(0x8000 | (rng() & 0x7FFF));
            own_floor = 1;
        } else {
            s->tile[cx + cz * TS_W] = (s16)(1 + (int)(rng() % TS_MAXREC));
        }
    }
    in->hasvec = rng() % 2 == 0;
    for (j = 0; j < 6; j++)
        vh[j] = in->hasvec ? rnd(-4, 4) : 0;
    for (j = 0; j < 3; j++)
        in->vw[j] = (u32)(u16)vh[2 * j] | ((u32)(u16)vh[2 * j + 1] << 16);
    if (rng() % 8 == 0) { /* strongly signed floor offsets */
        in->hasvec = 1;
        in->vw[2] = (u32)(u16)rnd(-40, 40) | ((u32)(u16)rnd(-40, 40) << 16);
    }
    in->arg3 = rng() % 2 ? (u32)rnd(0, 0x0F) : (rng() % 2 ? (u32)rnd(0x10, 0xFF) : (u32)(rng() & 0x1FFF));
    for (r = 1; r <= TS_MAXREC; r++) {
        TsRec *q = &s->rec[r];

        q->org[0] = (u16)(px + rnd(-20, 20));
        q->org[1] = (u16)edge_h();
        ct.n_hi_edge += (s16)q->org[1] >= 32000 || (s16)q->org[1] <= -32000;
        q->org[2] = (u16)(pz + rnd(-20, 20));
        q->flags = (u16)((rng() % 2 ? (u32)rnd(1, 0xFFF) : 0u) | (rng() & 0xF000u));
        q->hi = (u8)(rng() % 2 ? 0x80 : rng() % 0x100);
        for (j = 0; j < 2; j++) {
            TsList *l = j ? &q->l8 : &q->l4;

            l->nbox = (int)(rng() % 3);
            for (b = 0; b < l->nbox; b++) {
                TsBox *x = &l->box[b];
                int far = rng() % 6 == 0, k;
                s32 x0 = px - (s16)q->org[0] + rnd(-40, 20) + (far ? 0x400 : 0);
                s32 z0 = pz - (s16)q->org[2] + rnd(-40, 20);

                /* an extent of 16..60 around the point's side (the box tests and Map_part_slope_height divide by the extent minus the vector's difference) */
                x->x0 = (u16)x0;
                x->x1 = (u16)(x0 + rnd(16, 60));
                x->z0 = (u16)z0;
                x->z1 = (u16)(z0 + rnd(16, 60));
                x->cnt = 1 + (int)(rng() % TS_MAXPART);
                for (k = 0; k < TS_MAXPART; k++) {
                    if (rng() % 5 < 3) { /* straddling the point's height */
                        s32 rel = (s16)in->pos[1] - (s16)q->org[1];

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
    if (own_floor) { /* the point at the floor's edge, or inside the stepped band */
        s16 t = s->tile[cx + cz * TS_W];
        s32 base = -((t & 0x1F00) >> 1), off = (s16)(in->vw[2] >> 16), off2 = (s16)(in->vw[2] & 0xFFFF), steps = (t & 0x6000) >> 13;
        u32 w = rng() % 4;

        if (w == 0)
            in->pos[1] = (s16)(base - 1 - off + rnd(-2, 2));
        else if (w == 1 && steps)
            in->pos[1] = (s16)(base - steps * 0x180 + 1 - off2 + rnd(-2, 2));
    } else if (rng() % 3 == 0) { /* the point's height on a record's own height: the shapes cut by it */
        in->pos[1] = (s16)((s16)s->rec[1 + (int)(rng() % TS_MAXREC)].org[1] + rnd(-30, 30));
    }
    set_table(s);
    {
        u32 a = rng() % 16;

        in->src = a < 11 ? 0 : a < 14 ? 1 : 2;
        a = rng() % 16;
        in->src2 = a < 6 ? 0 : a < 8 ? 1 : a < 10 ? 2 : a < 12 ? 3 : 4;
        if (in->src == 2 && (in->src2 == 2 || in->src2 == 3))
            in->src2 = 4;
        *srcsel = in->src;
    }
}

static void run_case(void) {
    static TsScene s;
    In in;
    char what[32];
    int srcsel;

    gen_case(&s, &in, &srcsel);
    fill_scratch();
    ts_write(&s);
    put_decoy0();
    put_table_hi();
    put_vec(in.hasvec, in.vw);
    place(&in);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what, &in);
}

/* the model-only control: every fixture row through the actual row runner with each deliberately wrong model (the production C and the literal row unchanged): the runner must
 * reject every one. The wrong models: 1 the flip inverted, 2 the gates' bound 0x4000, 3 the x gate without the sign test, 4 the z gate reading the x halfwords, 5 the x gate on
 * pos2's magnitude, 6 the grid test dropped, 7 mode 0 for the cell list, 8 the cells walked first to last, 9 the floor ignores [0x12E], 10 the steps use [0x12E], 11 the steps
 * shift by 12, 12 the floor result not masked to 16 bits, 13 every floor cell blocks (the own-cell test dropped), 14 the lists swapped, 15 the >= 0x100 test dropped, 16 the table
 * index drops bit 4 of the type, 17 the callbacks' answer must be positive, 18 the part flag test without the xor, 19 the nibble mask 7, 20 the height test box[4] <= y, 21 the
 * height test y <= box[5], 22 pos2 loaded before the first stores, 23 pos's second word loaded after the first store, 24 the record stride 16 */
#define N_WRONG 24
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= N_WRONG; w++) {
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
            if (g_dirty) {
                restore_orig();
                g_dirty = 0;
            }
        }
        if (rejected < 1)
            fprintf(stderr, "model control %d rejected %u\n", w, rejected);
        FT_CHECK(rejected >= 1);
    }
}

/* the stray-store controls: one byte store after the model and after the C on a fixture row, outside the windows (ps1ram, scratchpad) and inside them */
static void stray_controls(void) {
    u32 tab_lo = ps1off(P_TAB);
    struct {
        int sp;
        u32 off;
    } sites[] = {{0, 0x1000}, {0, 0x100000}, {0, PS1_RAM_SIZE - 1}, {0, TS_AREA - 1}, {0, TS_AREA + TS_AREA_LEN}, {0, ARGS - 1}, {0, ARGS + ARGS_LEN}, {0, tab_lo - 1},
                 {0, tab_lo + TAB_LEN}, {1, 0}, {1, SP_LO - 1}, {1, SP_LO + SP_LEN}, {1, PS1_SCRATCH_SIZE - 1},
                 /* inside the windows: only the literal image can see them */
                 {0, TS_AREA}, {0, TS_AREA + TS_AREA_LEN - 1}, {0, ARGS}, {0, ARGS + ARGS_LEN - 1}, {0, tab_lo}, {0, tab_lo + TAB_LEN - 1}, {1, SP_LO}, {1, SP_LO + SP_LEN - 1}, {1, 0xC0},
                 {1, 0x118}, {1, 0xFE}};
    unsigned k, outside = 13;

    for (k = 0; k < sizeof(sites) / sizeof(sites[0]); k++) {
        unsigned before = fails_now;

        g_stray.on = 1;
        g_stray.sp = sites[k].sp;
        g_stray.off = sites[k].off;
        quiet = 1;
        fx_run(&fixtures[45]);
        quiet = 0;
        g_stray.on = 0;
        FT_CHECK(fails_now >= before + (k < outside ? 2u : 1u)); /* outside the windows both runs report it; inside the literal image does */
        fails_now = before;
        if (g_dirty) {
            restore_orig();
            g_dirty = 0;
        }
    }
}

void functest_Map_probe_move_blocked(void) {
    int i;
    static Img saved;

    memcpy(orig_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(orig_sp, g_scratch, PS1_SCRATCH_SIZE);
    img_get(&saved);
    pc_r4_install(&r4_t);
    nrwin = 0;
    add_win(ps1off(P_TAB), TAB_LEN);
    add_win(ARGS, ARGS_LEN);
    add_win(TS_AREA, TS_AREA_LEN);
    for (i = 1; i < (int)nrwin; i++)
        FT_CHECK(rwin[i - 1].lo + rwin[i - 1].len <= rwin[i].lo); /* ascending and disjoint */
    /* Pool_class_of_id's classes the fixtures rely on */
    FT_CHECK(Pool_class_of_id(0) == 0 && Pool_class_of_id(0x0F) == 0 && Pool_class_of_id(0x10) != 0 && Pool_class_of_id(0x1F) != 0 && Pool_class_of_id(0x20) != 0 && Pool_class_of_id(0xA0) != 0 &&
             Pool_class_of_id(0xFF) != 0 && Pool_class_of_id(0xFFFF) != 0 && Pool_class_of_id(0x1E0) != 0 && Pool_class_of_id(0x100) == 0 && Pool_class_of_id(0x11F) == 0 &&
             Pool_class_of_id(0x1000) == 0);
    FT_CHECK(fixtures[45].ret != RET_JUMP && fixtures[45].ret != RET_NOCELL);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    stray_controls();
    memset(&ct, 0, sizeof(ct));
    for (i = 0; i < 4000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "49C54 counts: cases %u gate-x %u gate-z %u nocell %u full %u floor-own %u floor-other %u floor1 %u floor2 %u rec %u l4 %u l8 %u box-in %u box-rej %u box-big %u parts2 %u "
                "flag %u ymiss %u hit %u hi-idx %u cells2 %u vec %u novec %u cls0 %u cls1 %u src %u %u %u src2 %u %u %u %u %u hi-edge %u nonzero %u zero %u\n",
                ct.n_cases, ct.n_early_x, ct.n_early_z, ct.n_nocell, ct.n_full, ct.n_floor_own, ct.n_floor_other, ct.n_floor1, ct.n_floor2, ct.n_rec, ct.n_l4, ct.n_l8, ct.n_box_in,
                ct.n_box_out, ct.n_box_big, ct.n_parts2, ct.n_flag, ct.n_ymiss, ct.n_hit, ct.n_hi_idx, ct.n_cells2, ct.n_vec, ct.n_novec, ct.n_cls0, ct.n_cls1, ct.n_src[0],
                ct.n_src[1], ct.n_src[2], ct.n_src2[0], ct.n_src2[1], ct.n_src2[2], ct.n_src2[3], ct.n_src2[4], ct.n_hi_edge, ct.n_nonzero, ct.n_zero);
    FT_CHECK(ct.n_early_x > 50 && ct.n_early_z > 50 && ct.n_nocell > 100 && ct.n_full > 2000 && ct.n_floor_own > 300 && ct.n_floor_other > 300);
    FT_CHECK(ct.n_floor1 > 100 && ct.n_floor2 > 20 && ct.n_rec > 1500 && ct.n_l4 > 800 && ct.n_l8 > 800 && ct.n_box_in > 500 && ct.n_box_out > 300 && ct.n_box_big > 100);
    FT_CHECK(ct.n_parts2 > 200 && ct.n_flag > 100 && ct.n_ymiss > 300 && ct.n_hit > 300 && ct.n_hi_idx > 100 && ct.n_cells2 > 1500 && ct.n_vec > 1000 && ct.n_novec > 1000);
    FT_CHECK(ct.n_cls0 > 800 && ct.n_cls1 > 800 && ct.n_src[1] > 300 && ct.n_src[2] > 300 && ct.n_src2[1] > 300 && ct.n_src2[2] > 300 && ct.n_src2[3] > 300 && ct.n_src2[4] > 300);
    FT_CHECK(ct.n_hi_edge > 3000 && ct.n_nonzero > 500 && ct.n_zero > 500);
    img_put(&saved);
    pc_r4_install(NULL);
    FT_CHECK(memcmp(ps1ram, orig_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, orig_sp, PS1_SCRATCH_SIZE) == 0);
}
