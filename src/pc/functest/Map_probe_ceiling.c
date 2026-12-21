/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived grid cells, tile bits, record offsets, scratchpad offsets and expected values of the truth table. */
/* Equivalence test of the FAKEMATCH(ps1-split) `Map_probe_ceiling` (MC-Q1, user 2026-12-04: the point copy through PS1_COPY_OVERLAP; the scratchpad-0xBC rows exercise the overlap) (src/main/collide_moji_hud.c): the ceiling probe, "what is the highest top of a part that lies below the point?" (the callee
 * of Map_probe_record_ceiling, which passes a record's position, vector and class byte). The asm is read from Map_probe_ceiling.s of the matching build's split (0x2FC bytes). The callees are
 * the production ones, nothing is replaced: Map_cells_around_point, Map_set_probe_vector, Pool_class_of_id, Map_tile_by_index, Map_cell_index and the box tests through the table Map_box_tests (E304
 * at the indices 0 and 1, E490, E750, EA10, ECD0, EF90, F150 at 2..7, all C). The indices 8..15 of the table (the 16-entry window the type byte can reach: (type & 0xF0) >> 4)
 * hold three recording test callbacks of this test (accept with 1, reject with 0, accept with -1; they are the table's data, not a replacement of a game function; they write
 * nothing but their own counters). S is the scratchpad, R the record table at S+0x4C:
 *
 *   - the 8 bytes at pos go to S+0xC0 (both words loaded before either store: lwl/lwr x2, swl/swr x2; pos can lie on S+0xBC..0xCB);
 *   - n = Map_cells_around_point(S+0xC0, 0) (mode 0: a cell is listed when its tile is not 0, except a positive tile equal to one already listed); Map_set_probe_vector(vec) (the three words
 *     S+0x124, 0x128, 0x12C, zeros for NULL); mask = 0x8000 when Pool_class_of_id(arg2) is not 0, else 0. The best candidate starts at -0x7FFF and is the result. n == 0 returns it
 *     at once. The cells are walked from the last listed to the first, all of them (nothing ends the walk early);
 *   - a cell with tile = Map_tile_by_index(cell) <= 0 (a floor): only when cell == Map_cell_index(S+0xC0) (the point's own cell) and tile & 0x6000 is non-zero, h = -((tile &
 *     0x1F00) >> 1) - 0x180 * ((tile & 0x6000) >> 13) + 1 - [S+0x12C] (the halfword, signed); best = h when best < h (32-bit, no wrap);
 *   - a positive tile selects the 12-byte record R + tile * 12 (position halfwords +0, +2, +4, flags +6, the word at +8: its low 24 bits address a chain block whose word +4 (when
 *     the flags' low 12 bits are non-zero) or +8 addresses the box list); boxes are 0x10 bytes (halfwords x0 x1 z0 z1, the part list address at +8, the count at +0xC), the list
 *     ends at a box whose +8 is zero (a list with none is skipped). Per box: box[0..3] = the record's x + x0, x + x1, z + z0, z + z1 (halfwords, the sums wrap); the first part's type
 *     halfword a1 (+4): a1 >= 0x100 skips the box; else the word Map_box_tests + ((a1 & 0xF0) >> 2) is called with (box, a1) and a zero answer skips the box; else per part (8 bytes:
 *     y0 y1 type param; a do-while over the box's count): skipped when the param has a bit of the mask; else box[4] = (s16)(record height (+2) + y0 - [S+0x12E]) (the halfword,
 *     unsigned), box[5] = (s16)(height + y1 - [S+0x12C]) and, when box[4] < [S+0xC2] (signed) and best < box[5], best = box[5]. Map_part_slope_height is not called.
 *
 * Two independent expectations: (1) the truth table `fixtures` (literal scenes; the expected result, the trimmed box the last accepted E304 leaves at S+0xF0 (x0), 0xF4 (z0),
 * 0xF8 (x1), 0xFC (z1), the cell list, and the complete expected image: `build_want` takes the initial image and applies only the changes listed above, so a collateral store of
 * the C is a difference). The image is the scratchpad window 0x30..0x13F, the scene area TS_AREA (0x8000 bytes), the argument area and the table window (16 words); (2) `model()`,
 * the asm instruction by instruction in its order (separate temporaries, every load and store of the image in the asm's order) over the real callees, run on the same input
 * before the C: for every fixture row model == literal == C on the result, the complete image and the recording callbacks' calls. The collateral-store control (`big_control`)
 * applies one stray store to both results in every window: they stay equal, the literal image must reject them; the stray-store controls (`stray_controls`) put one store after
 * the model and after the C, outside the windows (ps1ram and scratchpad, against the machine's original state taken at the start) and inside them; the model-only controls
 * (`model_controls`) run every fixture row through the actual row runner with each of several deliberately wrong models: each must be rejected by at least one row. After every
 * model and every C run all of `ps1ram` and the scratchpad outside the windows are compared with the machine's original state; a run that left a byte changed gets the whole
 * original restored. Everything the test installs (the scene area, the argument, the table window, the scratchpad window) lies in the checked image and is installed again by every case.
 * The argument's 8 bytes lie at ARGS (aligned), ARGS + 1 (odd), on S+0xBC (overlapping the copy's destination), on S+0xC0 (the copy onto itself) or on S+0xC4 (the second word
 * is the copy's destination's first). Random scenes (seeded): positions (small ones across zero, ones at the grid's edges), grids of tiles (empty, floors, positive), records with
 * a list in either slot, boxes around the point or away from it, parts of the shapes 0x00..0x7F (the real box tests), 0x80..0xFF (the recording callbacks) and >= 0x100, the vector
 * NULL or with small halfwords, arg2 in both classes, record and part heights at the ends of the signed halfword. Named paths are counted and asserted (`FT_COUNTS=1` prints them).
 * What no scene can show, and why: the do-while over a part count of 0 (it would loop 2^32 times; the generators give counts from 1). */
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

s32 Map_probe_ceiling(SVECTOR *pos, s32 *vec, u32 cls);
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
#define NONE (-0x7FFF) /* the best candidate's start: the result when nothing is found */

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

static u32 rng_state = 0x49470u;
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

/* the decoy of the record slot 0 (the record of a tile of 0: mode 0 never lists such a cell, so a walk that took a tile of 0 for a record cannot happen from the listing, but
 * the slot is kept armed): a box that holds every point with a part that holds every height, in both lists, param 5; a walk that took it would return a top of 0x4000 */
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
static u8 orig_ram[PS1_RAM_SIZE], orig_sp[PS1_SCRATCH_SIZE]; /* the fixture baseline: the entry state with nonzero preservation words outside the windows */
static u8 entry_ram[PS1_RAM_SIZE], entry_sp[PS1_SCRATCH_SIZE]; /* the machine's state at entry, put back on exit */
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

/* the preservation fixture: every byte of ps1ram outside the windows and of the scratchpad outside its window gets a nonzero value that depends on its address (never 0, and
 * no two neighbours alike), so a store of zero, of a constant or of a stray word anywhere outside the windows differs from the baseline whatever the entry state held */
static u8 poison(u32 k) {
    u32 v = (k * 0x9E3779B1u) >> 24;

    return (u8)(v | 1u);
}
static void install_poison(void) {
    u32 i, k, pos = 0;

    for (i = 0; i <= nrwin; i++) {
        u32 end = i < nrwin ? rwin[i].lo : PS1_RAM_SIZE;

        for (k = pos; k < end; k++)
            ps1ram[k] = poison(k);
        if (i < nrwin)
            pos = rwin[i].lo + rwin[i].len;
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k++)
        if (k < SP_LO || k >= SP_LO + SP_LEN)
            g_scratch[k] = poison(0x1000000u + k);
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
    int nolist, cells, floor_own, floor_other, floor_upd, floor_flat, rec, l4, l8, box_in, box_out, box_big, box_rej, parts_run, parts_flag, parts_ymiss, parts_low, upd, hi_idx;
} Stat;
static int model_wrong;

/* the asm, with its registers: s4 the cell index, s1 the tile (then the part pointer), s5 the mask, s3 the best, s2 / s0 the box and its part-list word, a1 / a2 / a3 the part walk */
static s32 model(const u8 *p, const s32 *vec, u32 arg2, Stat *st) {
    u8 *sc = g_scratch;
    u16 sp20[3];
    s16 sp10[6];
    s32 s3 = NONE, s4, s5, s1, v0, v1, n0, t;
    u32 w0, w1;

    if (model_wrong == 2)
        s3 = 0;
    w0 = rd32(p); /* lwl/lwr of both words first, then the two stores (the source may lie on 0xBC..0xCB) */
    w1 = rd32(p + 4); /* PS1-layout */
    wr32(sc, 0xC0, w0);
    if (model_wrong == 18)
        w1 = rd32(p + 4); /* PS1-layout */
    wr32(sc, 0xC4, w1);
    s4 = Map_cells_around_point((SVECTOR *)(sc + 0xC0), model_wrong == 3 ? 1 : 0); /* PS1-layout */
    if (model_wrong != 26)
        Map_set_probe_vector((Vec3i *)vec);
    t = Pool_class_of_id(arg2);
    v1 = s4;
    n0 = s4;
    s4 -= 1;
    v0 = (t == 0) << 15;
    s5 = model_wrong == 1 ? v0 : (v0 ^ 0x8000);
    if (v1 == 0) {
        st->nolist++;
        return s3;
    }
    for (;;) {
        s32 idx = model_wrong == 4 ? n0 - 1 - s4 : s4;
        s32 cell = rd16s(sc + 0x118 + idx * 2); /* PS1-layout */

        s1 = Map_tile_by_index(cell);
        st->cells++;
        if (s1 > 0) {
            u32 a1 = rd32(sc + 0x4C) + (u32)s1 * (model_wrong == 19 ? 16u : 12u); /* PS1-layout */
            u32 w = rd32(at(a1) + 8) & PSX_TAG_ADDR_MASK;
            u32 s2;
            int sel = (rd16u(at(a1) + 6) & (model_wrong == 25 ? 0x7FFu : 0xFFFu)) != 0;

            st->rec++;
            if (model_wrong == 9)
                sel = !sel;
            if (sel) {
                s2 = rd32(at(w) + 4);
                st->l4++;
            } else {
                s2 = rd32(at(w) + 8);
                st->l8++;
            }
            sp20[0] = (u16)rd16u(at(a1) + 0);
            sp20[1] = (u16)rd16u(at(a1) + 2);
            sp20[2] = (u16)rd16u(at(a1) + 4);
            if (rd32(at(s2) + 8) != 0) {
                u32 s0 = s2 + 8;

                for (;;) {
                    u32 pt, a1t, fn;
                    s32 acc;

                    sp10[0] = (s16)(sp20[0] + rd16u(at(s2) + 0));
                    sp10[1] = (s16)(sp20[0] + rd16u(at(s0 - 6)));
                    sp10[2] = (s16)(sp20[2] + rd16u(at(s0 - 4)));
                    sp10[3] = (s16)(sp20[2] + rd16u(at(s0 - 2)));
                    pt = rd32(at(s0)); /* the part pointer, then its type (0x80049658), after the four coordinates */
                    a1t = rd16u(at(pt) + 4);
                    if (model_wrong != 10 && !(a1t < 0x100)) {
                        st->box_big++;
                    } else {
                        fn = rd32(P_TAB + ((a1t & (model_wrong == 11 ? 0xE0u : 0xF0u)) >> 2));
                        st->hi_idx += (a1t & 0xF0u) >= 0x80u;
                        acc = PS1_FN(BoxFn, fn)(sp10, (s32)a1t);
                        if (model_wrong == 12 ? acc > 0 : acc != 0) {
                            s32 a2 = (s32)rd32(at(s0) + 4);
                            u32 q = pt + 2;
                            s32 a3 = (s32)rd16u((u8 *)&sp20[1]);

                            st->box_in++;
                            do {
                                u32 v = rd16u(at(q) + 4) & (model_wrong == 13 ? 0xFFFFu : (u32)s5);

                                if (v == 0) {
                                    s32 e12E = (s32)rd16u(sc + (model_wrong == 14 ? 0x12C : 0x12E));
                                    s32 e12C = model_wrong == 15 ? 0 : (s32)rd16u(sc + 0x12C); /* PS1-layout */
                                    s32 y0 = (s32)rd16u(at(pt) + 0), y1 = (s32)rd16u(at(q) + 0), c2, b4, b5;

                                    if (model_wrong == 24)
                                        a3 = 0;
                                    b4 = (s16)(a3 + y0 - e12E);
                                    sp10[4] = (s16)b4;
                                    b5 = (s16)(a3 + y1 - e12C);
                                    c2 = model_wrong == 22 ? (s32)rd16u(sc + 0xC2) : rd16s(sc + 0xC2); /* PS1-layout */
                                    st->parts_run++;
                                    if (model_wrong == 16 ? b4 <= c2 : b4 < c2) {
                                        sp10[5] = (s16)b5;
                                        if (model_wrong == 17 || s3 < b5) {
                                            s3 = b5;
                                            st->upd++;
                                        } else {
                                            st->parts_low++;
                                        }
                                    } else {
                                        st->parts_ymiss++;
                                    }
                                } else {
                                    st->parts_flag++;
                                }
                                q += 8;
                                a2 -= 1;
                                pt += 8;
                            } while (a2 != 0);
                        } else {
                            st->box_rej++;
                        }
                    }
                    s0 += 0x10;
                    v0 = (s32)rd32(at(s0));
                    s2 += 0x10;
                    if (v0 == 0)
                        break;
                }
            }
        } else {
            s32 s0 = rd16s(sc + 0x118 + idx * 2); /* PS1-layout */
            s32 here = Map_cell_index((s16 *)(sc + 0xC0)); /* PS1-layout */

            if (s0 == here || model_wrong == 8) {
                s32 a0 = s1 & 0x6000;

                st->floor_own++;
                if (a0 != 0) {
                    s32 h;

                    v1 = s1 & 0x1F00;
                    v1 >>= 1;
                    v1 = -v1;
                    a0 >>= (model_wrong == 6 ? 12 : 13);
                    v0 = ((((u32)a0 << 1) + a0) << 7);
                    if (model_wrong == 20)
                        v0 = (u32)a0 << 8;
                    v1 -= v0;
                    v0 = model_wrong == 21 ? (s32)rd16u(sc + 0x12C) : rd16s(sc + (model_wrong == 5 ? 0x12E : 0x12C)); /* PS1-layout */
                    v1 += model_wrong == 7 ? 0 : 1;
                    v1 -= v0;
                    h = v1;
                    if (s3 < h) {
                        s3 = h;
                        st->floor_upd++;
                    }
                } else {
                    st->floor_flat++;
                }
            } else {
                st->floor_other++;
            }
        }
        v0 = s4;
        s4 -= 1;
        if (v0 == 0)
            return s3;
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
    s16 pos[3];
    int src; /* pos at: 0 ARGS, 1 ARGS + 1, 2 S+0xBC, 3 S+0xC0, 4 S+0xC4 */
    int hasvec;
    u32 vw[3]; /* the vector's words (S+0x124, 0x128, 0x12C): each two halfwords, low first */
    u32 arg2;
    s16 tile[4]; /* the cells 34, 33, 18, 17 */
    FxRec rec[4]; /* the records 1..4 */
    s32 ret;
    u8 box_taken; /* an E304 test accepted a box: S+0xF0, 0xF4, 0xF8, 0xFC = bto[0], bto[2], bto[1], bto[3] (the last one accepted) */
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
#define SBH(y1) SBY(-5, y1, 0, 0)
#define BH(x, y1) BOX(-(x), (x), -5, 5, PY(-5, y1, 0, 0))
#define FAR(type, param) BOX(0x400, 0x40A, -5, 5, P(type, param))
#define RF(fl_, hi_, ...) {.fl = (fl_), .hi = (hi_), .nbox = 1, .box = {__VA_ARGS__}}
#define R1(l4, ...) RF((l4) ? 1 : 0, 0x80, __VA_ARGS__)
#define RB2(b0, b1) {.fl = 0, .hi = 0x80, .nbox = 2, .box = {b0, b1}}
#define RO(ox_, oy_, oz_, ...) {.fl = 0, .hi = 0x80, .nbox = 1, .box = {__VA_ARGS__}, .ox = (ox_), .oy = (oy_), .oz = (oz_)}
#define REMPTY {.fl = 0, .hi = 0x80, .nbox = 0}
#define T1 .tile = {1, 0, 0, 0}
#define L1 .ncell = 1, .cells = {34}
#define L4 .ncell = 4, .cells = {34, 33, 18, 17}
#define BTB(a, b, c, d) .box_taken = 1, .bto = {(a), (b), (c), (d)}
#define BT BTB(-5, 5, -5, 5)
#define STD .pos = {0, 0, 0}, T1, L1
#define ROW(nm, ...) {.name = nm, __VA_ARGS__}
/* a floor row: the own cell holds a floor tile, the vector word 2 (high half [0x12E], low half [0x12C]) as given; the other cells are empty */
#define FL(nm, tile_, w2_, ret_) ROW(nm, .pos = {0, 0, 0}, .tile = {(s16)(tile_), 0, 0, 0}, L1, .hasvec = 1, .vw = {0, 0, (w2_)}, .ret = (ret_))
/* a row with the point at a y */
#define AT_Y(nm, y_, w2_, ret_, ...) ROW(nm, .pos = {0, (y_), 0}, T1, L1, BT, .hasvec = (w2_) != 0, .vw = {0, 0, (w2_)}, .rec = {R1(0, SB(0, 0))}, .ret = (ret_), __VA_ARGS__)
/* the point (4, -1, 3) at the argument's place `src_` */
#define PLACE(nm, src_) ROW(nm, .pos = {4, -1, 3}, .src = (src_), T1, L1, BT, .rec = {R1(0, SB(0, 0))}, .ret = 5)

static const Fx fixtures[] = {
    /* what is listed */
    ROW("all four cells empty: nothing listed: -0x7FFF", .pos = {0, 0, 0}, .tile = {0, 0, 0, 0}, .ret = NONE),
    ROW("nothing listed still stores the vector words", .pos = {0, 0, 0}, .tile = {0, 0, 0, 0}, .hasvec = 1, .vw = {0x00030002, 0x00060001, 0x00070004}, .ret = NONE),
    ROW("the own cell holds the tile 0, cell 33 a record: it is listed and walked: 5", .pos = {0, 0, 0}, .tile = {0, 1, 0, 0}, .ncell = 1, .cells = {33}, BT,
        .rec = {R1(0, SB(0, 0))}, .ret = 5),
    ROW("left of the grid: the first corner ends the scan: -0x7FFF", .pos = {-0x3000, 0, 0}, T1, .rec = {R1(0, SB(0, 0))}, .ret = NONE),
    ROW("behind the grid (z): -0x7FFF", .pos = {0, 0, 0x3000}, T1, .rec = {R1(0, SB(0, 0))}, .ret = NONE),
    ROW("tiles {1, 0, 0, 1}: cell 17 repeats cell 34's tile: only cell 34 listed", .pos = {0, 0, 0}, .tile = {1, 0, 0, 1}, L1, BT, .rec = {R1(0, SB(0, 0))}, .ret = 5),
    ROW("tiles {1, 1, 1, 1}: only cell 34 is listed", .pos = {0, 0, 0}, .tile = {1, 1, 1, 1}, L1, BT, .rec = {R1(0, SB(0, 0))}, .ret = 5),
    ROW("tiles {2, 1, 0, 1}: cell 17 duplicates cell 33's tile: {34, 33}; cell 33 (record 1, top 3) wins over cell 34 (record 2, top 2)", .pos = {0, 0, 0},
        .tile = {2, 1, 0, 1}, .ncell = 2, .cells = {34, 33}, BT, .rec = {R1(0, SBH(3)), R1(0, SBH(2))}, .ret = 3),
    /* floors in the point's own cell (the result does not depend on the point's height): tile 0x8300 has no step bits */
    FL("floor 0x8300 (no step bits): nothing", 0x8300, 0, NONE),
    FL("floor 0xA300 (1 step): -0x180 - 0x180 + 1", 0xA300, 0, -0x2FF),
    FL("floor 0xC300 (2 steps): -0x180 - 0x300 + 1", 0xC300, 0, -0x47F),
    FL("floor 0xE300 (3 steps): -0x180 - 0x480 + 1", 0xE300, 0, -0x5FF),
    FL("floor 0xA000 (base 0, 1 step)", 0xA000, 0, -0x17F),
    FL("floor 0xC000 (base 0, 2 steps)", 0xC000, 0, -0x2FF),
    FL("floor 0xBF00 (base -0xF80, 1 step)", 0xBF00, 0, -0x10FF),
    FL("floor 0xA300, [0x12C] = 3: 3 lower", 0xA300, 3, -0x302),
    FL("floor 0xA300, [0x12C] = -16: 16 higher (the halfword is signed)", 0xA300, 0xFFF0, -0x2EF),
    FL("floor 0xA300, [0x12E] = 0x10 only: unchanged", 0xA300, 0x00100000, -0x2FF),
    FL("floor 0xFF00, [0x12C] = 0x7FFF: below the start: nothing", 0xFF00, 0x7FFF, NONE),
    FL("floor 0xFF00, [0x12C] = 0x6BFF: -0x7FFE, just above the start", 0xFF00, 0x6BFF, -0x7FFE),
    FL("floor 0xFF00, [0x12C] = 0x8000 (-32768): 0x6C01", 0xFF00, 0x8000, 0x6C01),
    ROW("a floor in another cell (18) is listed but not the own cell's: ignored; the own cell is empty", .pos = {0, 0, 0}, .tile = {0, 0, (s16)0xA300, 0}, .ncell = 1, .cells = {18},
        .ret = NONE),
    ROW("floors in all four cells: only the own cell's counts (-0x2FF; the others would give -0x17F at best)", .pos = {0, 0, 0},
        .tile = {(s16)0xA300, (s16)0xE300, (s16)0xC300, (s16)0xA000}, L4, .ret = -0x2FF),
    ROW("floor 0xA300 in the own cell, a record hit (5) in cell 33: the higher is 5", .pos = {0, 0, 0}, .tile = {(s16)0xA300, 1, 0, 0}, .ncell = 2, .cells = {34, 33}, BT,
        .rec = {R1(0, SB(0, 0))}, .ret = 5),
    ROW("floor 0xFF00 with [0x12C] = 0x8000 (0x6C01) above a record's top (5 - 0x8000 = -32763): 0x6C01", .pos = {0, 0, 0}, .tile = {(s16)0xFF00, 1, 0, 0}, .ncell = 2, .cells = {34, 33}, BT,
        .hasvec = 1, .vw = {0, 0, 0x8000}, .rec = {R1(0, SB(0, 0))}, .ret = 0x6C01),
    /* the record walk: one cell, one box, one part; the result is the part's top */
    ROW("hit: type 0: the top 5", STD, BT, .rec = {R1(0, SB(0, 0))}, .ret = 5),
    ROW("param does not matter (class 0): 5", STD, BT, .rec = {R1(0, SB(0, 0x7FFF))}, .ret = 5),
    ROW("param 0x8003, arg2 0 (class 0): not skipped: 5", STD, BT, .arg2 = 0, .rec = {R1(0, SB(0, 0x8003))}, .ret = 5),
    ROW("param 0x8003, arg2 0x0F (class 0): 5", STD, BT, .arg2 = 0x0F, .rec = {R1(0, SB(0, 0x8003))}, .ret = 5),
    ROW("param 0x8003, arg2 0x10: skipped", STD, BT, .arg2 = 0x10, .rec = {R1(0, SB(0, 0x8003))}, .ret = NONE),
    ROW("param 0x8003, arg2 0x20: skipped", STD, BT, .arg2 = 0x20, .rec = {R1(0, SB(0, 0x8003))}, .ret = NONE),
    ROW("param 0x8003, arg2 0xA0 (the class 0x80): skipped", STD, BT, .arg2 = 0xA0, .rec = {R1(0, SB(0, 0x8003))}, .ret = NONE),
    ROW("param 0x8003, arg2 0xFF: skipped", STD, BT, .arg2 = 0xFF, .rec = {R1(0, SB(0, 0x8003))}, .ret = NONE),
    ROW("param 0x8003, arg2 0xFFFF: skipped", STD, BT, .arg2 = 0xFFFF, .rec = {R1(0, SB(0, 0x8003))}, .ret = NONE),
    ROW("param 0x8003, arg2 0x1E0: skipped (class 0xE0)", STD, BT, .arg2 = 0x1E0, .rec = {R1(0, SB(0, 0x8003))}, .ret = NONE),
    ROW("param 0x8003, arg2 0x100 (class 0): 5", STD, BT, .arg2 = 0x100, .rec = {R1(0, SB(0, 0x8003))}, .ret = 5),
    ROW("param 0x8003, arg2 0x11F (class 0): 5", STD, BT, .arg2 = 0x11F, .rec = {R1(0, SB(0, 0x8003))}, .ret = 5),
    ROW("param 0x8003, arg2 0x1000 (class 0): 5", STD, BT, .arg2 = 0x1000, .rec = {R1(0, SB(0, 0x8003))}, .ret = 5),
    ROW("param 0x7FFF, arg2 0x10: only bit 15 is masked: 5", STD, BT, .arg2 = 0x10, .rec = {R1(0, SB(0, 0x7FFF))}, .ret = 5),
    AT_Y("y = 4: in (the part's bottom -5 is below it): 5", 4, 0, 5),
    AT_Y("y = 100: in: 5", 100, 0, 5),
    AT_Y("y = 32767: in: 5", 32767, 0, 5),
    AT_Y("y = -4: in: 5", -4, 0, 5),
    AT_Y("y = -5: out (-5 < -5): nothing", -5, 0, NONE),
    AT_Y("y = -6: out", -6, 0, NONE),
    AT_Y("y = -32768: out", -32768, 0, NONE),
    AT_Y("[0x12E] = 2, [0x12C] = 3: bottom -7, top 2; y = -6: in: 2", -6, 0x00020003, 2),
    AT_Y("the same, y = -7: out (-7 < -7)", -7, 0x00020003, NONE),
    AT_Y("the same, y = 100: in: 2", 100, 0x00020003, 2),
    AT_Y("[0x12E] = 0, [0x12C] = 3: bottom -5, top 2; y = -4: in: 2", -4, 0x00000003, 2),
    AT_Y("[0x12E] = 2, [0x12C] = 0: bottom -7, top 5; y = -6: in: 5", -6, 0x00020000, 5),
    AT_Y("[0x12E] = 0xFFF0: the bottom wraps to 11; y = 12: in: 5", 12, 0xFFF00000, 5),
    AT_Y("the same, y = 11: out (11 < 11)", 11, 0xFFF00000, NONE),
    AT_Y("[0x12C] = 0xFFF0: the top is 21; y = 0: in: 21", 0, 0x0000FFF0, 21),
    /* several parts of a box: every part counts, the highest top wins */
    ROW("two parts, tops 5 and 9: 9", STD, BT, .rec = {R1(0, BOX2(P(0, 1), PY(-5, 9, 0, 2)))}, .ret = 9),
    ROW("two parts, tops 9 and 5: 9 (a later lower top does not replace)", STD, BT, .rec = {R1(0, BOX2(PY(-5, 9, 0, 1), P(0, 2)))}, .ret = 9),
    ROW("two parts, the second flagged and skipped (arg2 0x10): 5", STD, BT, .arg2 = 0x10, .rec = {R1(0, BOX2(P(0, 1), PY(-5, 9, 0, 0x8002)))}, .ret = 5),
    ROW("two parts, the first flagged and skipped (arg2 0x10): 9", STD, BT, .arg2 = 0x10, .rec = {R1(0, BOX2(P(0, 0x8001), PY(-5, 9, 0, 2)))}, .ret = 9),
    ROW("two parts, both flagged and skipped: nothing", STD, BT, .arg2 = 0x10, .rec = {R1(0, BOX2(P(0, 0x8001), P(0, 0x8002)))}, .ret = NONE),
    ROW("two parts, the second's bottom 10 is above the point: 5", STD, BT, .rec = {R1(0, BOX2(P(0, 1), PY(10, 20, 0, 2)))}, .ret = 5),
    ROW("two parts, the first's bottom 10 is above the point: 9", STD, BT, .rec = {R1(0, BOX2(PY(10, 20, 0, 1), PY(-5, 9, 0, 2)))}, .ret = 9),
    ROW("two parts but the box's count is 1: the second never runs: 5", STD, BT, .rec = {R1(0, BOXN(1, P(0, 1), PY(-5, 9, 0, 2)))}, .ret = 5),
    ROW("two parts, both bottoms above the point: nothing", STD, BT, .rec = {R1(0, BOX2(PY(10, 20, 0, 1), PY(10, 30, 0, 2)))}, .ret = NONE),
    /* several boxes: every box counts */
    ROW("the box far to the right: E304 answers 0, no part runs: nothing", STD, .rec = {R1(0, FAR(0, 3))}, .ret = NONE),
    ROW("two boxes: the first far, the second taken: 5", STD, BT, .rec = {RB2(FAR(0, 5), SB(0, 3))}, .ret = 5),
    ROW("two boxes, tops 3 and 8: 8", STD, BT, .rec = {RB2(SBH(3), SBH(8))}, .ret = 8),
    ROW("two boxes, tops 8 and 3: 8 (the walk goes on after a taken box)", STD, BT, .rec = {RB2(SBH(8), SBH(3))}, .ret = 8),
    ROW("two boxes, the first's bottom above the point, the second's top 3: 3", STD, BT, .rec = {RB2(SBY(10, 20, 0, 5), SBH(3))}, .ret = 3),
    ROW("an empty list: skipped: nothing", STD, .rec = {REMPTY}, .ret = NONE),
    /* the list choice: the flags' low 12 bits; the decoy list (every height, top 100) holds the other */
    ROW("flags 1: the list at the chain's +4 (the decoy at +8): 2", STD, BT, .rec = {RF(1, 0x80, SBH(2))}, .ret = 2),
    ROW("flags 0: the list at +8 (the decoy at +4): 2", STD, BT, .rec = {RF(0, 0x80, SBH(2))}, .ret = 2),
    ROW("flags 0xF000 (the low 12 bits zero): the list at +8", STD, BT, .rec = {RF(0xF000, 0x80, SBH(2))}, .ret = 2),
    ROW("flags 0xF001: the list at +4", STD, BT, .rec = {RF(0xF001, 0x80, SBH(2))}, .ret = 2),
    ROW("flags 0x0FFF: the list at +4", STD, BT, .rec = {RF(0x0FFF, 0x80, SBH(2))}, .ret = 2),
    ROW("flags 0x0800: the list at +4", STD, BT, .rec = {RF(0x0800, 0x80, SBH(2))}, .ret = 2),
    ROW("flags 0x1000: the list at +8", STD, BT, .rec = {RF(0x1000, 0x80, SBH(2))}, .ret = 2),
    /* the record word's top byte is masked off */
    ROW("record word top byte 0 (a bare 24-bit address): the same", STD, BT, .rec = {RF(0, 0x00, SBH(2))}, .ret = 2),
    ROW("record word top byte 0xA0 (KSEG1): the same", STD, BT, .rec = {RF(0, 0xA0, SBH(2))}, .ret = 2),
    ROW("record word top byte 0xFF: the same", STD, BT, .rec = {RF(1, 0xFF, SBH(2))}, .ret = 2),
    ROW("record word top byte 0x01: the same", STD, BT, .rec = {RF(0, 0x01, SBH(2))}, .ret = 2),
    /* several cells: walked from the last listed to the first; the record is selected by the tile (stride 12); the highest top wins; the trimmed box left is the last walked box's */
    ROW("cells 34 (rec 2) and 17 (rec 1): tops 3 and 4: 4; cell 34's box is walked last", .pos = {0, 0, 0}, .tile = {2, 0, 0, 1}, .ncell = 2, .cells = {34, 17}, BTB(-6, 6, -5, 5),
        .rec = {R1(0, BH(5, 3)), R1(0, BH(6, 4))}, .ret = 4),
    ROW("the same with the tops swapped: 4", .pos = {0, 0, 0}, .tile = {2, 0, 0, 1}, .ncell = 2, .cells = {34, 17}, BTB(-6, 6, -5, 5),
        .rec = {R1(0, BH(5, 4)), R1(0, BH(6, 3))}, .ret = 4),
    ROW("four records in the four cells, tops 1..4: 4; the box left is cell 34's (record 1)", .pos = {0, 0, 0}, .tile = {1, 2, 3, 4}, L4, BTB(-5, 5, -5, 5),
        .rec = {R1(0, BH(5, 1)), R1(0, BH(6, 2)), R1(0, BH(7, 3)), R1(0, BH(8, 4))}, .ret = 4),
    ROW("four records, tops 4..1: 4", .pos = {0, 0, 0}, .tile = {1, 2, 3, 4}, L4, BTB(-5, 5, -5, 5),
        .rec = {R1(0, BH(5, 4)), R1(0, BH(6, 3)), R1(0, BH(7, 2)), R1(0, BH(8, 1))}, .ret = 4),
    ROW("four records, 4 and 3 far: cells 33 and 34 are taken, the box left is cell 34's: top 2", .pos = {0, 0, 0}, .tile = {1, 2, 3, 4}, L4, BTB(-5, 5, -5, 5),
        .rec = {R1(0, BH(5, 1)), R1(0, BH(6, 2)), R1(0, FAR(0, 3)), R1(0, FAR(0, 4))}, .ret = 2),
    ROW("four records, only the own cell's (record 1) hits: 1", .pos = {0, 0, 0}, .tile = {1, 2, 3, 4}, L4, BTB(-5, 5, -5, 5),
        .rec = {R1(0, BH(5, 1)), R1(0, FAR(0, 2)), R1(0, FAR(0, 3)), R1(0, FAR(0, 4))}, .ret = 1),
    ROW("tiles {1, 0, 0, 2}: different tiles, cells 34 and 17: 6", .pos = {0, 0, 0}, .tile = {1, 0, 0, 2}, .ncell = 2, .cells = {34, 17}, BTB(-5, 5, -5, 5),
        .rec = {R1(0, BH(5, 1)), R1(0, BH(5, 6))}, .ret = 6),
    /* the record's own position and the wrap of the halfword sums */
    ROW("record at (10, 20, 30), box [-15, -5] x [-35, -25], part y -25..-15: box [-5, 5]^2, heights [-5, 5]: 5", STD, BT,
        .rec = {RO(10, 20, 30, BOX(-15, -5, -35, -25, PY(-25, -15, 0, 0)))}, .ret = 5),
    ROW("record x 32765, x0 = 32766, x1 = -32760: box [-5, 5] after the wrap: 5", STD, BT, .rec = {RO(32765, 0, 0, BOX(32766, -32760, -5, 5, P(0, 0)))}, .ret = 5),
    ROW("record z 32765, z0 = 32766, z1 = -32760: box [-5, 5] after the wrap: 5", STD, BT, .rec = {RO(0, 0, 32765, BOX(-5, 5, 32766, -32760, P(0, 0)))}, .ret = 5),
    ROW("record height 100, part -105..-95: heights [-5, 5]: 5", STD, BT, .rec = {RO(0, 100, 0, BOX(-5, 5, -5, 5, PY(-105, -95, 0, 0)))}, .ret = 5),
    ROW("record height 32760, part 0..20: the top wraps to -32756, the bottom 32760 < y = 32765: -32756", .pos = {0, 32765, 0}, T1, L1, BT,
        .rec = {RO(0, 32760, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))}, .ret = -32756),
    ROW("record height 32747, part 0..20: top 32767, y = 32760: 32767", .pos = {0, 32760, 0}, T1, L1, BT, .rec = {RO(0, 32747, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))},
        .ret = 32767),
    ROW("record height 32748, part 0..20: the top wraps to -32768, below the start: nothing", .pos = {0, 32760, 0}, T1, L1, BT,
        .rec = {RO(0, 32748, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))}, .ret = NONE),
    ROW("record height -32768, part 0..20: y = -32760: top -32748", .pos = {0, -32760, 0}, T1, L1, BT, .rec = {RO(0, -32768, 0, BOX(-5, 5, -5, 5, PY(0, 20, 0, 0)))},
        .ret = -32748),
    /* the vector: [0x126], [0x124] move the box's x range, [0x12A], [0x128] its z range (E304 trims it), [0x12E], [0x12C] the heights */
    ROW("vector word 0 = (3 << 16) | 2: box x [-8, 3]: the trimmed box is stored", STD, .hasvec = 1, .vw = {0x00030002, 0, 0}, BTB(-8, 3, -5, 5), .rec = {R1(0, SB(0, 0))}, .ret = 5),
    ROW("the same at x = 3: out (3 < 3): nothing", .pos = {3, 0, 0}, T1, L1, .hasvec = 1, .vw = {0x00030002, 0, 0}, .rec = {R1(0, SB(0, 0))}, .ret = NONE),
    ROW("the same at x = 2: in", .pos = {2, 0, 0}, T1, L1, .hasvec = 1, .vw = {0x00030002, 0, 0}, BTB(-8, 3, -5, 5), .rec = {R1(0, SB(0, 0))}, .ret = 5),
    ROW("vector word 1 = (4 << 16) | 1: box z [-9, 4]", STD, .hasvec = 1, .vw = {0, 0x00040001, 0}, BTB(-5, 5, -9, 4), .rec = {R1(0, SB(0, 0))}, .ret = 5),
    ROW("both words: box [-8, 3] x [-9, 4]", STD, .hasvec = 1, .vw = {0x00030002, 0x00040001, 0}, BTB(-8, 3, -9, 4), .rec = {R1(0, SB(0, 0))}, .ret = 5),
    /* the box test table: the first part's type chooses the entry ((type & 0xF0) >> 4); a type of 0x100 and up skips the box without a call */
    ROW("type 0x100: the box is skipped, no callback called: nothing", STD, .rec = {R1(0, SB(0x100, 5))}, .ret = NONE),
    ROW("type 0x1F0 (index 15 if it were looked up): skipped: nothing", STD, .rec = {R1(0, SB(0x1F0, 5))}, .ret = NONE),
    ROW("type 0x80: index 8 (accept): the callback sees (box [-5, 5]^2, 0x80); the part runs: 5", STD, .rec = {R1(0, SB(0x80, 6))}, .ret = 5, .sbc = 1, .sbt = 0x80,
        .sbb = {-5, 5, -5, 5}),
    ROW("type 0x90: index 9 (reject): no part: nothing", STD, .rec = {R1(0, SB(0x90, 6))}, .ret = NONE, .sbc = 1, .sbt = 0x90, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xA0: index 10 (accept with -1: non-zero): 5", STD, .rec = {R1(0, SB(0xA0, 6))}, .ret = 5, .sbc = 1, .sbt = 0xA0, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xB0: index 11 (reject): nothing", STD, .rec = {R1(0, SB(0xB0, 6))}, .ret = NONE, .sbc = 1, .sbt = 0xB0, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xC0: index 12 (accept): 5", STD, .rec = {R1(0, SB(0xC0, 6))}, .ret = 5, .sbc = 1, .sbt = 0xC0, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xE0: index 14 (accept with -1): 5", STD, .rec = {R1(0, SB(0xE0, 6))}, .ret = 5, .sbc = 1, .sbt = 0xE0, .sbb = {-5, 5, -5, 5}),
    ROW("type 0xFF: index 15 (accept): the whole type 0xFF is passed: 5", STD, .rec = {R1(0, SB(0xFF, 6))}, .ret = 5, .sbc = 1, .sbt = 0xFF, .sbb = {-5, 5, -5, 5}),
    ROW("two parts: the first's type 0x90 (reject) decides, the second is never looked at: nothing", STD, .rec = {R1(0, BOX2(P(0x90, 1), P(0x00, 2)))}, .ret = NONE, .sbc = 1,
        .sbt = 0x90, .sbb = {-5, 5, -5, 5}),
    ROW("two parts: the first's type 0 (E304 accepts), the second's 0x90 is only the part type: 5", STD, BT, .rec = {R1(0, BOX2(P(0x00, 1), P(0x90, 2)))}, .ret = 5),
    ROW("type 0x10 (index 1, E304): 5", STD, BT, .rec = {R1(0, SB(0x10, 1))}, .ret = 5),
    ROW("two boxes: the first rejected by a callback (0x90), the second (top 3) hits: 3", STD, BT, .rec = {RB2(SB(0x90, 1), SBH(3))}, .ret = 3, .sbc = 1, .sbt = 0x90,
        .sbb = {-5, 5, -5, 5}),
    ROW("type 0x80 with the vector word 0 = (3 << 16) | 2: the callback gets the untrimmed box [-5, 5]^2", STD, .hasvec = 1, .vw = {0x00030002, 0, 0}, .rec = {R1(0, SB(0x80, 6))},
        .ret = 5, .sbc = 1, .sbt = 0x80, .sbb = {-5, 5, -5, 5}),
    /* where the argument lies: the copy takes both words before either store */
    PLACE("pos (4, -1, 3) at the aligned argument", 0),
    PLACE("pos at an odd address (ARGS + 1)", 1),
    PLACE("pos on S+0xBC (the copy's destination overlaps the source: the second word is the first store's)", 2),
    PLACE("pos on S+0xC0 (the copy onto itself)", 3),
    PLACE("pos on S+0xC4 (the second word's source is the first word's destination's neighbour)", 4),
};

typedef struct {
    s16 pos[3];
    int src, hasvec;
    u32 vw[3], arg2;
} In;

typedef struct {
    unsigned n_cases, n_nolist, n_full, n_floor_own, n_floor_other, n_floor_upd, n_floor_flat, n_rec, n_l4, n_l8, n_box_in, n_box_out, n_box_big, n_box_rej, n_parts2, n_flag, n_ymiss,
        n_low, n_upd, n_hi_idx, n_cells2, n_vec, n_novec, n_cls0, n_cls1, n_src[5], n_hi_edge, n_nonzero, n_none, n_cells3;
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

static u8 *locate(const In *in) {
    switch (in->src) {
    case 0:
        return ps1ram + ARGS;
    case 1:
        return ps1ram + ARGS + 1;
    case 2:
        return g_scratch + 0xBC;
    case 3:
        return g_scratch + 0xC0;
    default:
        return g_scratch + 0xC4;
    }
}
/* the argument's bytes at their place */
static void place(const In *in) {
    u8 lit[8];

    lit8(in->pos, lit);
    memcpy(locate(in), lit, 8);
}

/* the expected image of a fixture row: the initial image with exactly these changes, every other byte as it was. S+0xC0..0xC7 are the point's 8 bytes whatever the place of
 * the argument was: both words are taken before either store, so even an overlapping source gives the point itself */
static void build_want(const Fx *fx, const In *in, const Img *init, Img *want) {
    u8 *sp = want->b; /* the image of the scratchpad window: index = scratchpad offset - SP_LO */
    u8 cp[8];
    u32 k;
    int j;
    static const u32 w_at[3] = {0x124, 0x128, 0x12C};

    memcpy(want, init, sizeof(Img));
    lit8(in->pos, cp);
    memcpy(sp + (0xC0 - SP_LO), cp, 8);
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
    int on, sp, zero;
    u32 off;
} g_stray;
static void stray_store(void) {
    if (g_stray.on) {
        u8 *base = g_stray.sp ? g_scratch : ps1ram;

        if (g_stray.zero)
            memset(base + g_stray.off, 0, 4); /* a zero word store, the store the reviewer's controls make */
        else
            base[g_stray.off] ^= 0x5A;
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
    u8 *p = locate(in);
    s32 mret, ret;
    unsigned m_calls, c_calls;
    u32 m_type, c_type;
    s16 m_box[4], c_box[4];
    s32 *vec = in->hasvec ? (s32 *)(ps1ram + TS_VEC) : NULL;
    int ok;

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
    mret = model(p, vec, in->arg2, &st);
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
    ret = Map_probe_ceiling((SVECTOR *)p, vec, in->arg2);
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
        fprintf(stderr, "Map_probe_ceiling %s: C %d (0x%X) model %d (0x%X); callbacks %u/%u; the images %s\n", what, (int)ret, (unsigned)ret, (int)mret, (unsigned)mret, c_calls, m_calls,
                memcmp(&img_m, &img_c, sizeof(Img)) == 0 ? "equal" : "differ");
    RK(ok);
    if (fx != NULL) {
        ok = mret == fx->ret && ret == fx->ret && c_calls == fx->sbc && (fx->sbc == 0 || (c_type == fx->sbt && memcmp(c_box, fx->sbb, 8) == 0));
        if (!ok) {
            if (!quiet)
                fprintf(stderr, "Map_probe_ceiling fixture \"%s\": model %d C %d want %d; callbacks %u want %u\n", what, (int)mret, (int)ret, (int)fx->ret, c_calls, (unsigned)fx->sbc);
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
        ct.n_nolist += st.nolist > 0;
        ct.n_full += st.cells > 0;
        ct.n_floor_own += st.floor_own > 0;
        ct.n_floor_other += st.floor_other > 0;
        ct.n_floor_upd += st.floor_upd > 0;
        ct.n_floor_flat += st.floor_flat > 0;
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
        ct.n_low += st.parts_low > 0;
        ct.n_upd += st.upd > 0;
        ct.n_hi_idx += st.hi_idx > 0;
        ct.n_cells2 += st.cells > 1;
        ct.n_cells3 += st.cells > 2;
        ct.n_vec += in->hasvec != 0;
        ct.n_novec += in->hasvec == 0;
        ct.n_cls0 += Pool_class_of_id(in->arg2) == 0;
        ct.n_cls1 += Pool_class_of_id(in->arg2) != 0;
        ct.n_src[in->src]++;
        ct.n_nonzero += mret != NONE;
        ct.n_none += mret == NONE;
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
    in.src = x->src;
    in.hasvec = x->hasvec;
    memcpy(in.vw, x->vw, sizeof(in.vw));
    in.arg2 = x->arg2;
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

/* the types the box tests know (the ramps, the two-sided and four-quadrant shapes, the diagonals), unknown ones, the callbacks' indices 8..15 and >= 0x100 */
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

static void gen_case(TsScene *s, In *in) {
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
    {
        u32 g = rng() % 12;

        if (g == 0) { /* small points across zero (the box edges) */
            px = rnd(-6, 6);
            pz = rnd(-6, 6);
        } else if (g == 1) { /* the grid's edges and beyond (the scan ends at the first corner outside) */
            px = rnd(-1100, 7400);
            pz = rnd(-1100, 7400);
        }
    }
    in->pos[0] = (s16)px;
    in->pos[1] = (s16)rnd(-0x800, 0x200);
    in->pos[2] = (s16)pz;
    for (i = 0; i < TS_W * TS_H; i++) {
        u32 t = rng() % 20;

        s->tile[i] = t < 8 ? 0 : t < 12 ? (s16)(0x8000 | (rng() & 0x7FFF)) : (s16)(1 + (int)(rng() % TS_MAXREC));
    }
    cx = ((px + 0x8000) >> 9) - s->orgx;
    cz = ((pz + 0x8000) >> 9) - s->orgz;
    if (cx >= 0 && cx < TS_W && cz >= 0 && cz < TS_H && rng() % 10 != 0) { /* the own cell is usually not 0 (else nothing may be listed there) */
        int t = (int)(rng() % 10);

        if (t < 4) {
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
    if (rng() % 8 == 0) { /* strongly signed offsets: the floor's and the heights' */
        in->hasvec = 1;
        in->vw[2] = (u32)(u16)rnd(-40, 40) | ((u32)(u16)rnd(-40, 40) << 16);
    }
    if (rng() % 8 == 0) { /* offsets of the size of a floor height, so a floor and a part compete */
        in->hasvec = 1;
        in->vw[2] = (u32)(u16)rnd(-3000, 3000) | ((u32)(u16)rnd(-40, 40) << 16);
    }
    in->arg2 = rng() % 2 ? (u32)rnd(0, 0x0F) : (rng() % 2 ? (u32)rnd(0x10, 0xFF) : (u32)(rng() & 0x1FFF));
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

                /* an extent of 16..60 around the point's side (the box tests divide by the extent minus the vector's difference) */
                x->x0 = (u16)x0;
                x->x1 = (u16)(x0 + rnd(16, 60));
                x->z0 = (u16)z0;
                x->z1 = (u16)(z0 + rnd(16, 60));
                x->cnt = 1 + (int)(rng() % TS_MAXPART);
                for (k = 0; k < TS_MAXPART; k++) {
                    if (rng() % 5 < 3) { /* around the point's height */
                        s32 rel = (s16)in->pos[1] - (s16)q->org[1];

                        x->part[k].y0 = (u16)(rel - rnd(-10, 40));
                        x->part[k].y1 = (u16)(rel + rnd(-40, 40));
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
    if (!own_floor && rng() % 3 == 0) { /* the point's height on a record's own height: the shapes cut by it */
        in->pos[1] = (s16)((s16)s->rec[1 + (int)(rng() % TS_MAXREC)].org[1] + rnd(-30, 30));
    }
    set_table(s);
    {
        u32 a = rng() % 16;

        in->src = a < 7 ? 0 : a < 10 ? 1 : a < 13 ? 2 : a < 15 ? 3 : 4;
    }
}

static void run_case(void) {
    static TsScene s;
    In in;
    char what[32];

    gen_case(&s, &in);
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
 * reject every one. The wrong models: 1 the mask not inverted, 2 the best starts at 0, 3 mode 1 for the cell list, 4 the cells walked first to last, 5 the floor reads [0x12E]
 * for [0x12C], 6 the steps shift by 12, 7 the floor without the +1, 8 every floor cell counts (the own-cell test dropped), 9 the lists swapped, 10 the >= 0x100 test dropped,
 * 11 the table index drops bit 4 of the type, 12 the callbacks' answer must be positive, 13 the part flag test with the unmasked value, 14 the bottom reads [0x12C] for [0x12E],
 * 15 the top ignores [0x12C], 16 the bottom test box[4] <= y, 17 the best taken by the last part not the highest, 18 pos's second word loaded after the first store, 19 the
 * record stride 16, 20 the step height 0x100, 21 the floor reads [0x12C] unsigned, 22 the point's height read unsigned, 24 the record height dropped from the part heights,
 * 25 the flags mask 0x7FF, 26 the vector words not stored */
#define N_WRONG 26
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= N_WRONG; w++) {
        unsigned rejected = 0;

        if (w == 23) /* unused */
            continue;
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
    const Fx *row = &fixtures[0];
    unsigned i;

    for (i = 0; i < sizeof(fixtures) / sizeof(fixtures[0]); i++)
        if (strncmp(fixtures[i].name, "hit: type 0", 11) == 0)
            row = &fixtures[i];
    FT_CHECK(row->ret == 5);
    for (k = 0; k < sizeof(sites) / sizeof(sites[0]); k++) {
        unsigned before = fails_now;

        g_stray.on = 1;
        g_stray.sp = sites[k].sp;
        g_stray.off = sites[k].off;
        quiet = 1;
        fx_run(row);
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

/* the zero-store controls: one zero word store after the model and after the C, outside the windows, where the preservation fixture holds nonzero words: both runs must report it */
static void zero_controls(void) {
    static const struct {
        int sp;
        u32 off;
    } sites[] = {{1, 0x0}, {1, 0x2C}, {1, 0x14C}, {1, 0x2F0}, {1, 0x1F00}, {1, PS1_SCRATCH_SIZE - 4}, {0, 0x1000}, {0, 0x100000}, {0, PS1_RAM_SIZE - 4}, {0, TS_AREA - 4},
                 {0, TS_AREA + TS_AREA_LEN}, {0, ARGS - 4}, {0, ARGS + ARGS_LEN}};
    const Fx *row = &fixtures[0];
    unsigned k, i;

    for (i = 0; i < sizeof(fixtures) / sizeof(fixtures[0]); i++)
        if (strncmp(fixtures[i].name, "hit: type 0", 11) == 0)
            row = &fixtures[i];
    for (k = 0; k < sizeof(sites) / sizeof(sites[0]); k++) {
        unsigned before = fails_now;
        u32 off = sites[k].off;

        FT_CHECK(rd32(sites[k].sp ? orig_sp + off : orig_ram + off) != 0); /* the fixture holds a nonzero word there */
        g_stray.on = 1;
        g_stray.sp = sites[k].sp;
        g_stray.zero = 1;
        g_stray.off = off;
        quiet = 1;
        fx_run(row);
        quiet = 0;
        g_stray.on = 0;
        g_stray.zero = 0;
        FT_CHECK(fails_now >= before + 2u);
        fails_now = before;
        if (g_dirty) {
            restore_orig();
            g_dirty = 0;
        }
    }
}

void functest_Map_probe_ceiling(void) {
    int i;
    u32 i_off;
    static Img saved;

    memcpy(entry_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(entry_sp, g_scratch, PS1_SCRATCH_SIZE);
    img_get(&saved);
    pc_r4_install(&r4_t);
    nrwin = 0;
    add_win(ps1off(P_TAB), TAB_LEN);
    add_win(ARGS, ARGS_LEN);
    add_win(TS_AREA, TS_AREA_LEN);
    for (i = 1; i < (int)nrwin; i++)
        FT_CHECK(rwin[i - 1].lo + rwin[i - 1].len <= rwin[i].lo); /* ascending and disjoint */
    install_poison();
    memcpy(orig_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(orig_sp, g_scratch, PS1_SCRATCH_SIZE);
    /* Pool_class_of_id's classes the fixtures rely on */
    FT_CHECK(Pool_class_of_id(0) == 0 && Pool_class_of_id(0x0F) == 0 && Pool_class_of_id(0x10) != 0 && Pool_class_of_id(0x1F) != 0 && Pool_class_of_id(0x20) != 0 && Pool_class_of_id(0xA0) != 0 &&
             Pool_class_of_id(0xFF) != 0 && Pool_class_of_id(0xFFFF) != 0 && Pool_class_of_id(0x1E0) != 0 && Pool_class_of_id(0x100) == 0 && Pool_class_of_id(0x11F) == 0 &&
             Pool_class_of_id(0x1000) == 0);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    stray_controls();
    zero_controls();
    memset(&ct, 0, sizeof(ct));
    for (i = 0; i < 4000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr,
                "49470 counts: cases %u nolist %u full %u floor-own %u floor-other %u floor-upd %u floor-flat %u rec %u l4 %u l8 %u box-in %u box-rej %u box-big %u parts2 %u flag %u "
                "ymiss %u low %u upd %u hi-idx %u cells2 %u cells3 %u vec %u novec %u cls0 %u cls1 %u src %u %u %u %u %u hi-edge %u nonzero %u none %u\n",
                ct.n_cases, ct.n_nolist, ct.n_full, ct.n_floor_own, ct.n_floor_other, ct.n_floor_upd, ct.n_floor_flat, ct.n_rec, ct.n_l4, ct.n_l8, ct.n_box_in, ct.n_box_out,
                ct.n_box_big, ct.n_parts2, ct.n_flag, ct.n_ymiss, ct.n_low, ct.n_upd, ct.n_hi_idx, ct.n_cells2, ct.n_cells3, ct.n_vec, ct.n_novec, ct.n_cls0, ct.n_cls1,
                ct.n_src[0], ct.n_src[1], ct.n_src[2], ct.n_src[3], ct.n_src[4], ct.n_hi_edge, ct.n_nonzero, ct.n_none);
    FT_CHECK(ct.n_nolist > 50 && ct.n_full > 2000 && ct.n_floor_own > 300 && ct.n_floor_other > 300 && ct.n_floor_upd > 50 && ct.n_floor_flat > 20);
    FT_CHECK(ct.n_rec > 1500 && ct.n_l4 > 800 && ct.n_l8 > 800 && ct.n_box_in > 500 && ct.n_box_out > 300 && ct.n_box_big > 100);
    FT_CHECK(ct.n_parts2 > 200 && ct.n_flag > 100 && ct.n_ymiss > 100 && ct.n_low > 50 && ct.n_upd > 300 && ct.n_hi_idx > 100 && ct.n_cells2 > 1500 && ct.n_vec > 1000 && ct.n_novec > 1000);
    FT_CHECK(ct.n_cls0 > 800 && ct.n_cls1 > 800 && ct.n_src[1] > 300 && ct.n_src[2] > 300 && ct.n_src[3] > 100 && ct.n_src[4] > 100);
    FT_CHECK(ct.n_hi_edge > 3000 && ct.n_nonzero > 500 && ct.n_none > 500);
    FT_CHECK(outside_diff(&i_off) == 0);
    memcpy(ps1ram, entry_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, entry_sp, PS1_SCRATCH_SIZE);
    img_put(&saved);
    pc_r4_install(NULL);
    FT_CHECK(memcmp(ps1ram, entry_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, entry_sp, PS1_SCRATCH_SIZE) == 0);
}
