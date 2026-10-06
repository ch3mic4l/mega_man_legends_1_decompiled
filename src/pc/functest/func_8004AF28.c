/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived grid cells, tile bits, record offsets and expected values of the truth table. */
/* Equivalence test of the FUNCTIONAL `func_8004AF28` (src/main/game_800485E4.c): the collision probe of a point (stage rung of `build/pc/fncov/default.json`,
 * the callee of func_8003C88C). The callee chain is the production one, nothing is replaced: func_8004B1E0, func_80048CEC, func_80048BEC, the box tests
 * through the table D_8008AA24 as the game has it (the indices 0 and 1 func_8004E304, 2 func_8004E490, 3 func_8004E750, all C; 4..7 the asm functions, not
 * registered: the scenes use only the types 0x00..0x3F, so a call to one would abort) and func_8004A060 (C). The asm is read from func_8004AF28.s of the matching
 * build's split. S is the scratchpad, R the record table at S+0x4C:
 *
 *   - the 8 bytes at the argument are copied to S+0xC0; n = func_8004B1E0(S+0xC0, 0); then the words S+0x124, 0x128, 0x12C are zeroed (after the call); n == 0
 *     returns 0; the cells are walked from the last listed to the first (s5 = n - 1 down to 0);
 *   - a cell with tile = func_80048CEC(cell) <= 0 (the signed halfword): when cell == func_80048BEC(S+0xC0) and the halfword S+0xC2 equals
 *     ~((tile & 0x1F00) >> 1) - (halfword S+0x12E) the result is 0 at once; else on to the next cell;
 *   - a tile > 0 selects the 12-byte record R + tile * 12 (position halfwords +0, +2, +4, flags +6, the word at +8): its low 24 bits address a chain block
 *     whose word +4 (when the flags' low 12 bits are nonzero) or +8 addresses the box list; boxes are 0x10 bytes (halfwords x0 x1 z0 z1, the part list address at
 *     +8, the count at +0xC) and the list ends at a box whose +8 is zero (a list with none is skipped). Per box: box[0..1] = record +0 plus x0, x1, box[2..3] =
 *     record +4 plus z0, z1, the type a1 = the first part's halfword +4; the test word D_8008AA24 + ((a1 & 0xF0) >> 2) is called with (box, a1); a zero answer goes on
 *     to the next box; else per part (8 bytes: halfwords y0 y1 type param): box[4] = record +2 plus y0, box[5] = record +2 plus y1, func_8004A060(box, the part's
 *     type) (a do-while over the box's count), then when the part's param has 0x4000 and the byte D_800B5224 is 0 and the byte S+0xFE is not 0 the result is
 *     that byte (signed); else on;
 *   - after the last cell the result is 0.
 *
 * Two independent expectations: (1) the truth table `fixtures` (literal scenes, the expected result and the byte S+0xFE (the marker func_8004A060 leaves), written
 * from the description above and the markers of the shapes 0x0C / 0x0D at the point x = z = 0 of a box [-5, 5]: 1 and 4, derived from func_8004A060's own doc;
 * the box tests' scratchpad words 0xF0.. are not literal, they are held by the model); (2) `model()`, the asm's code above with its own registers (the box
 * pointer pair s1/s4, the cell s5, the parts s0/s2/s3) over the bytes of ps1ram and the scratchpad, run on the same input before the C: the result and the whole
 * scratchpad window 0x30..0x13F; for every fixture row the model must equal the literal row, and the C too. Random scenes (seeded): positions, grids of tiles
 * (empty, positive, negative), records with a list in either slot, boxes around the point or away from it, parts of the shapes 0x00..0x3F, D_800B5224 zero or not.
 * Named paths are counted and asserted. The scene is only read (checked). Hand mutations of the C under test that this test fails are listed in the commit.
 * What no scene can show, and why: the own cell (list index 0: func_8004B1E0 lists the cell of the point first, the three neighbours after it) is walked
 * LAST, so the flat-floor return of 0 and its conditions (tile <= 0, the cell equals the point's cell, the height formula) make the same result as walking on
 * and ending at 0; they are covered by the model-equals-C comparison only. The records' height (+2) shifts box[4] and box[5] alike and nothing reads them
 * back (func_8004A060 works on their difference); the box test index uses (type & 0xF0) >> 2 of types below 0x40 (the asm tests 4..7 are not reachable). */
#include "functest.h"
#include "trigscene.h"

#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "r4.h"

#include <stdio.h>
#include <string.h>

s32 func_8004AF28(SVECTOR *pos);
s32 func_8004B1E0(SVECTOR *, s32);
s16 func_80048CEC(s32 arg0);
s32 func_80048BEC(s16 *arg0);
void func_8004A060(s16 *box, u16 arg1);
s32 func_8004E304(s16 *box, s32 arg1);
s32 func_8004E490(s16 *box, s32 arg1);
s32 func_8004E750(s16 *box, s32 arg1);
typedef s32 BoxFn(s16 *box, s32 type);

#define SP_LO 0x30u
#define SP_LEN 0x110u
#define ARGS 0x00123000u
#define F5224 0x000B5224u
#define ORG 62

static const Ps1FnEntry r4_e[] = {
    {PS1_KSEG0_BASE + 0x4E304u, (void (*)(void))func_8004E304},
    {PS1_KSEG0_BASE + 0x4E490u, (void (*)(void))func_8004E490},
    {PS1_KSEG0_BASE + 0x4E750u, (void (*)(void))func_8004E750},
};
static const char *const r4_n[] = {"func_8004E304", "func_8004E490", "func_8004E750"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 3, NULL, 0};

/* D_8008AA24 as the game has it: the asm box tests of the indices 4..7 are not registered, a scene that reached one would abort */
static void set_table(TsScene *s) {
    s->table[0] = PS1_FN_ADDR(func_8004E304);
    s->table[1] = PS1_FN_ADDR(func_8004E304);
    s->table[2] = PS1_FN_ADDR(func_8004E490);
    s->table[3] = PS1_FN_ADDR(func_8004E750);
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
static s32 model(const u8 *pos8, Stat *st) {
    u8 *sc = g_scratch;
    u16 sp20[3];
    s16 sp10[6];
    s32 s5, s1, v0;

    memcpy(sc + 0xC0, pos8, 8);
    s5 = func_8004B1E0((SVECTOR *)(sc + 0xC0), 0);
    wr32(sc, 0x124, 0);
    wr32(sc, 0x128, 0);
    wr32(sc, 0x12C, 0);
    if (s5 == 0)
        return 0;
    s5 -= 1;
    for (;;) {
        s16 cell = (s16)rd16s(sc + 0x118 + s5 * 2);
        s16 t = func_80048CEC(cell);

        s1 = t;
        st->cells++;
        if (s1 <= 0) {
            s32 s0 = (s16)rd16s(sc + 0x118 + s5 * 2);

            if (s0 == func_80048BEC((s16 *)(sc + 0xC0))) {
                s32 want = ~(((u32)s1 & 0x1F00u) >> 1);
                s32 v1 = rd16s(sc + 0x12E);
                s32 a0 = rd16s(sc + 0xC2);

                if (a0 == want - v1) {
                    st->flat++;
                    return 0;
                }
            }
        } else {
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
                    u32 fn = D_8008AA24[(a1t & 0xF0u) >> 4];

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
                            func_8004A060(sp10, (u16)rd16u(at(s0 - 2)));
                            st->parts_run++;
                            if ((rd16u(at(s0)) & 0x4000u) != 0) {
                                if ((s8)ps1ram[F5224] == 0) {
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
} Fx;

/* a box around the point (x = z = 0) holding the given parts; the shapes 0x0C / 0x0D give the markers 1 / 4 there */
#define P(type, param) {-5, 5, (type), (param)}
#define BOX1(type, param) {-5, 5, -5, 5, 1, {P(type, param)}}
#define BOX2(t0, p0, t1, p1) {-5, 5, -5, 5, 2, {P(t0, p0), P(t1, p1)}}
#define BOXFAR(type, param) {0x400, 0x40A, -5, 5, 1, {P(type, param)}}
#define R1(l4, ...) {.use_l4 = (l4), .hi = 0x80, .nbox = 1, .box = {__VA_ARGS__}}

static const Fx fixtures[] = {
    {.name = "no cells: nothing run", .pos = {0, 0x40, 0}, .ret = 0, .fe = 0xA6},
    {.name = "a flat floor at the point's cell, y = -0x181: result 0", .pos = {0, -0x181, 0}, .tile = {(s16)0x8300}, .ret = 0, .fe = 0xA6},
    {.name = "a flat floor, y off by one: on, nothing else listed: 0", .pos = {0, -0x180, 0}, .tile = {(s16)0x8300}, .ret = 0, .fe = 0xA6},
    {.name = "flat floor with the offset 12E = 0x10: y = -0x191", .pos = {0, -0x191, 0}, .w12e = 0x10, .tile = {(s16)0x8300}, .ret = 0, .fe = 0xA6},
    {.name = "cell 17: part 0x0C, no flag: marker 1 left, result 0", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX1(0x0C, 0))}, .ret = 0, .fe = 1},
    {.name = "cell 17: part 0x0C flagged 0x4000: result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX1(0x0C, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "flagged, D_800B5224 = 1: result 0, marker 1", .pos = {0, 0, 0}, .b5224 = 1, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX1(0x0C, 0x4000))}, .ret = 0, .fe = 1},
    {.name = "flagged, D_800B5224 = 0x80 (negative byte): result 0", .pos = {0, 0, 0}, .b5224 = 0x80, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX1(0x0C, 0x4000))}, .ret = 0, .fe = 1},
    {.name = "flagged, the marker is 0 (shape 0x07): result 0, marker 0", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX1(0x07, 0x4000))}, .ret = 0, .fe = 0},
    {.name = "flag bits other than 0x4000 do not stop (0xBFFF)", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX1(0x0C, 0xBFFF))}, .ret = 0, .fe = 1},
    {.name = "shape 0x0D, flagged: marker 4 is the result", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX1(0x0D, 0x4000))}, .ret = 4, .fe = 4},
    {.name = "the box 0x400 to the right: the test answers 0, no part runs", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOXFAR(0x0C, 0x4000))}, .ret = 0, .fe = 0xA6},
    {.name = "two parts, the first flagged: the second does not run, result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX2(0x0C, 0x4000, 0x0D, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "two parts, D_800B5224 = 1: both run, the second's marker 4 stays, result 0", .pos = {0, 0, 0}, .b5224 = 1, .tile = {0, 0, 0, 1},
     .rec = {R1(0, BOX2(0x0C, 0x4000, 0x0D, 0x4000))}, .ret = 0, .fe = 4},
    {.name = "two parts, the first unflagged: the second (flagged, marker 4) is the result", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX2(0x0C, 0, 0x0D, 0x4000))}, .ret = 4, .fe = 4},
    {.name = "two cells, 17 and 34: the cell listed last (17) is walked first: result 1", .pos = {0, 0, 0}, .tile = {2, 0, 0, 1},
     .rec = {R1(0, BOX1(0x0C, 0x4000)), R1(0, BOX1(0x0D, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "two cells, 17 unflagged, 34 flagged: the walk goes on to 34: result 4", .pos = {0, 0, 0}, .tile = {2, 0, 0, 1},
     .rec = {R1(0, BOX1(0x0C, 0)), R1(0, BOX1(0x0D, 0x4000))}, .ret = 4, .fe = 4},
    {.name = "the flags' low bits nonzero: the list at the chain's +4 (the decoy at +8 has marker 4)", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(1, BOX1(0x0C, 0x4000))}, .ret = 1, .fe = 1},
    {.name = "the flags zero: the list at +8 (the decoy at +4 has marker 1)", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {R1(0, BOX1(0x0D, 0x4000))}, .ret = 4, .fe = 4},
    {.name = "two boxes: the first far (the test 0), the second taken: result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1},
     .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 2, .box = {BOXFAR(0x0D, 0x4000), BOX1(0x0C, 0x4000)}}}, .ret = 1, .fe = 1},
    {.name = "two boxes: the first taken but unflagged (marker 4), the second flagged (marker 1): result 1", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1},
     .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 2, .box = {BOX1(0x0D, 0), BOX1(0x0C, 0x4000)}}}, .ret = 1, .fe = 1},
    {.name = "the record word's high byte 0 (a bare 24-bit address): the same result", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1},
     .rec = {{.use_l4 = 0, .hi = 0, .nbox = 1, .box = {BOX1(0x0C, 0x4000)}}}, .ret = 1, .fe = 1},
    {.name = "an empty list: skipped, 0", .pos = {0, 0, 0}, .tile = {0, 0, 0, 1}, .rec = {{.use_l4 = 0, .hi = 0x80, .nbox = 0}}, .ret = 0, .fe = 0xA6},
};

typedef struct {
    unsigned n_cases, n_nonzero, n_zero, n_cells2, n_l4, n_l8, n_stop, n_flat, n_boxes_taken, n_boxes_far, n_parts2, n_blocked_b5224, n_blocked_marker, n_tile_neg, n_marker;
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

/* runs the model and the C on the same input (the row `fx` also against the literal result); `pos` is 4 halfwords at ARGS */
static void run_one(const Fx *fx, const char *what) {
    static u8 area_before[TS_AREA_LEN], sc_in[SP_LEN], sc_model[SP_LEN];
    static Stat st;
    u8 args0[8];
    const char *d;
    s32 ret, mret;
    int ok;

    memcpy(args0, ps1ram + ARGS, 8);
    memcpy(area_before, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(sc_in, g_scratch + SP_LO, SP_LEN);
    memset(&st, 0, sizeof(st));
    mret = model(args0, &st);
    memcpy(sc_model, g_scratch + SP_LO, SP_LEN);
    memcpy(g_scratch + SP_LO, sc_in, SP_LEN);
    ret = func_8004AF28((SVECTOR *)(ps1ram + ARGS));
    d = diff_bytes(g_scratch + SP_LO, sc_model, 0, SP_LEN);
    ok = ret == mret && d == NULL;
    if (!ok)
        fprintf(stderr, "func_8004AF28 %s: result %d model %d; %s differs\n", what, (int)ret, (int)mret, d != NULL ? d : "nothing");
    FT_CHECK(ok);
    FT_CHECK(memcmp(ps1ram + TS_AREA, area_before, TS_AREA_LEN) == 0);
    FT_CHECK(memcmp(ps1ram + ARGS, args0, 8) == 0);
    /* what the function itself leaves: the point copy and the three cleared words */
    ok = memcmp(g_scratch + 0xC0, args0, 8) == 0 && rd32(g_scratch + 0x124) == 0 && rd32(g_scratch + 0x128) == 0 && rd32(g_scratch + 0x12C) == 0;
    FT_CHECK(ok);
    if (fx != NULL) {
        ok = mret == fx->ret && g_scratch[0xFE] == fx->fe;
        ok = ok && ret == fx->ret;
        if (!ok) {
            fprintf(stderr, "func_8004AF28 fixture \"%s\": model %d C %d want %d; S+0xFE = 0x%02X want 0x%02X\n", what, (int)mret, (int)ret, (int)fx->ret, g_scratch[0xFE],
                    fx->fe);
            fx_fail++;
        }
        FT_CHECK(ok);
        ok = sc_model[0xFE - SP_LO] == fx->fe;
        FT_CHECK(ok);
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

static void put_args(const s16 *pos) {
    s16 v[4];

    v[0] = pos[0];
    v[1] = pos[1];
    v[2] = pos[2];
    v[3] = 0x1234;
    memcpy(ps1ram + ARGS, v, 8);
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
    put_args(x->pos);
    run_one(x, x->name);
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
        q->org[1] = (u16)rnd(-100, 100);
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
                    x->part[k].y0 = (u16)rnd(-100, 100);
                    x->part[k].y1 = (u16)rnd(-100, 100);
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

    gen_case(&s, pos, &b5224, &w12e);
    fill_scratch();
    ts_write(&s);
    wr16(g_scratch, 0x12E, (u32)w12e);
    ps1ram[F5224] = b5224;
    put_args(pos);
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what);
}

void functest_func_8004AF28(void) {
    int i;
    u32 old_table[8];
    u8 old_sc[SP_LEN], old_area[TS_AREA_LEN], old_args[8], old_f;

    pc_r4_install(&r4_t);
    memcpy(old_table, D_8008AA24, sizeof(old_table));
    memcpy(old_sc, g_scratch + SP_LO, SP_LEN);
    memcpy(old_area, ps1ram + TS_AREA, TS_AREA_LEN);
    memcpy(old_args, ps1ram + ARGS, 8);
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
    memcpy(D_8008AA24, old_table, sizeof(old_table));
    memcpy(g_scratch + SP_LO, old_sc, SP_LEN);
    memcpy(ps1ram + TS_AREA, old_area, TS_AREA_LEN);
    memcpy(ps1ram + ARGS, old_args, 8);
    ps1ram[F5224] = old_f;
    pc_r4_install(NULL);
}
