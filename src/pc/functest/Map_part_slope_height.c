/* Equivalence test of the FUNCTIONAL `Map_part_slope_height` (src/main/collide_moji_hud.c). Two parts:
 *
 * 1. The epilogue (a type byte no shape handles, so the marker t7 is 0): the box's two heights lose the cell's offsets and the marker byte goes to
 *    scratchpad 0xFE. The expectation comes from the original asm (Map_part_slope_height.s of the matching build's split):
 *   - box[4] is loaded, the halfword at scratchpad 0x12E is loaded, box[4] = box[4] - it is stored; then **box[5] is loaded and the halfword at 0x12C is loaded BEFORE the
 *     marker byte is stored to scratchpad 0xFE**, then box[5] = box[5] - that is stored;
 *   - with the box at scratchpad 0xF4 (box[5] is the halfword at 0xFE..0xFF) the marker's store lands on box[5]'s low byte: the asm has already read it (the pre-fix C read box[5]
 *     after the marker's store, with its low byte replaced by the marker: the result differed in the low byte).
 *    Cases: the box on the scratchpad (box[0..5] at 0xF4..0xFF) and the box in `ps1ram` (the marker 0 lands on the scratchpad byte 0xFE, nothing else). Expected values by
 *    construction (the difference of the two halfwords, modulo 0x10000).
 * 2. The shapes (types 8..0xE, 0x10..0x13, the twelve diagonals 0x18..0x55): 21 literal rows whose results were derived by hand from the asm's arithmetic, then 6,000 random
 *    cases against `asm_model`, written from the asm block by block (the jump table jtbl_80010DA4, the four ramp blocks and their shared marker tails in case 0xE's arms, the
 *    halves of 0xC / 0xD with the clamp on the stored halfword, 0xE's quadrant index, the eight diagonal blocks), the box in `ps1ram` and on the scratchpad at 0xF4, arg1's high
 *    byte random (the asm masks it). The random domain keeps every product and quotient inside 32 bits and every divisor nonzero (the original traps on a zero divisor):
 *    heights within +-0x400, the cell offsets 0x124..0x12A within +-0x200, extents 16..0x400 of either sign, the probe within +-0x800.
 * Data is synthetic. */
#include "functest.h"

#include "actorhit.h"
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>


#define BOX_RAM 0x000C8000u
#define TYPE 0x30u /* no shape handles it: t7 = 0 */

static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}
static u32 get16(const u8 *p) {
    u16 h;
    memcpy(&h, p, 2);
    return h;
}

static void run_case(const char *what, u8 *box, u32 b4, u32 b5, u32 o12e, u32 o12c, int on_scratch) {
    u32 k;
    int ok;

    for (k = 0; k < 4; k++)
        put16(box + 2 * k, 0x1111u * (k + 1));
    put16(box + 8, b4);
    put16(box + 10, b5);
    put16(g_scratch + 0x12E, o12e);
    put16(g_scratch + 0x12C, o12c);
    g_scratch[0xFE] = on_scratch ? (u8)b5 : 0x77; /* on the scratchpad this is box[5]'s low byte; elsewhere a sentinel the marker overwrites */
    if (on_scratch)
        put16(box + 10, b5);
    Map_part_slope_height((s16 *)box, TYPE);
    ok = get16(box + 8) == ((b4 - o12e) & 0xFFFFu) && get16(box + 10) == ((b5 - o12c) & 0xFFFFu);
    if (!on_scratch)
        ok = ok && g_scratch[0xFE] == 0;
    if (!ok)
        /* PS1-layout: box +8 / +10 are the halfwords box[4] / box[5] the message names */
        fprintf(stderr, "Map_part_slope_height(%s): box[4] 0x%04X want 0x%04X, box[5] 0x%04X want 0x%04X, marker 0x%02X\n", what, (unsigned)get16(box + 8), (unsigned)((b4 - o12e) & 0xFFFFu),
                (unsigned)get16(box + 10), (unsigned)((b5 - o12c) & 0xFFFFu), g_scratch[0xFE]);
    FT_CHECK(ok);
}

#define SPW(o) ((s32)(s16)get16(g_scratch + (o)))

/* The asm, block by block: in[] = box[0..5] (t0 x0, t3 x1, t4 z0, t5 z1, a2, a3), type = arg1 & 0xFF (t9); out[4], out[5] and the marker t7 as it leaves them before
 * the epilogue (which subtracts the offsets 0x12E / 0x12C). */
static void asm_model(const s32 in[6], u32 type, s32 out[6], s32 *marker) {
    s32 t0 = in[0], t3 = in[1], t4 = in[2], t5 = in[3], a2 = in[4], a3 = in[5];
    s32 t1 = a2, t2 = 0, t7 = 0, a1, a0, v0, v1, t8, x, k;
    s32 b4 = in[4], b5 = in[5];

    switch (type) {
    case 0x8: case 0x10: /* .L8004A0B8 -> tail .L8004A824 (marker 1) */
        a1 = t5 - t4;
        a2 -= ((a3 - a2) * (SPW(0x12A) - SPW(0x128))) / a1;
        a0 = a3 - a2;
        t2 = a2 + (a0 * (t5 - SPW(0xC4))) / a1;
        if (t2 < t1)
            t2 = t1;
        if (a1 < a0)
            t7 = 1;
        break;
    case 0x9: case 0x11: /* .L8004A17C -> .L8004A888 (marker 2) */
        a1 = t5 - t4;
        a2 -= ((a3 - a2) * (SPW(0x12A) - SPW(0x128))) / a1;
        a0 = a3 - a2;
        t2 = a2 + (a0 * (SPW(0xC4) - t4)) / a1;
        if (t2 < t1)
            t2 = t1;
        if (a1 < a0)
            t7 = 2;
        break;
    case 0xA: case 0x12: /* .L8004A240 -> .L8004A7C0 (marker 3) */
        a1 = t3 - t0;
        a2 -= ((a3 - a2) * (SPW(0x126) - SPW(0x124))) / a1;
        a0 = a3 - a2;
        t2 = a2 + (a0 * (SPW(0xC0) - t0)) / a1;
        if (t2 < t1)
            t2 = t1;
        if (a1 < a0)
            t7 = 3;
        break;
    case 0xB: case 0x13: /* .L8004A304 -> .L8004A8EC (marker 4) */
        a0 = t3 - t0;
        a2 -= ((a3 - a2) * (SPW(0x126) - SPW(0x124))) / a0;
        a1 = a3 - a2;
        t2 = a2 + (a1 * (t3 - SPW(0xC0))) / a0;
        if (t2 < t1)
            t2 = t1;
        if (a0 < a1)
            t7 = 4;
        break;
    case 0xC: /* .L8004A3C8: the store comes first, the clamp compares the stored halfword */
    case 0xD: /* .L8004A51C */
        if (type == 0xC) {
            a0 = t5 - t4;
            v1 = ((a3 - a2) * (SPW(0x12A) - SPW(0x128))) / a0;
            a1 = SPW(0xC4);
            k = t4;
            x = t5;
        } else {
            a0 = t3 - t0;
            v1 = ((a3 - a2) * (SPW(0x126) - SPW(0x124))) / a0;
            a1 = SPW(0xC0);
            k = t0;
            x = t3;
        }
        t2 = (a2 + (a2 - a3)) - v1;
        v1 = a3 - t2;
        if (k + a0 / 2 < a1) {
            b4 = (s16)(t2 + (v1 * (a1 - k)) / a0);
            t7 = type == 0xC ? 2 : 3;
        } else {
            b4 = (s16)(t2 + (v1 * (x - a1)) / a0);
            t7 = type == 0xC ? 1 : 4;
        }
        if (b4 < a2)
            b4 = (s16)a2;
        break;
    case 0xE: /* .L8004A670 */
        v0 = SPW(0xC4);
        t1 = t3 - t0;
        t8 = v0 - t4;
        a1 = t5 - t4;
        v1 = (t8 * t1) / a1;
        t5 = t5 - v0;
        a0 = (t5 * t1) / a1;
        x = SPW(0xC0);
        t2 = a2 + (a2 - a3);
        k = ((x < t0 + v1) << 1) | (x < t0 + a0);
        v1 = a3 - t2;
        if (k == 1) { /* .L8004A7D0 */
            b4 = (s16)(t2 + (v1 * t5) / a1);
            if (a1 < a3 - a2)
                t7 = 1;
        } else if (k == 0) { /* .L8004A76C */
            b4 = (s16)(t2 + (v1 * (x - t0)) / t1);
            if (t1 < a3 - a2)
                t7 = 3;
        } else if (k == 2) { /* .L8004A834 */
            b4 = (s16)(t2 + (v1 * t8) / a1);
            if (a1 < a3 - a2)
                t7 = 2;
        } else { /* .L8004A898 */
            b4 = (s16)(t2 + (v1 * (t3 - x)) / t1);
            if (t1 < a3 - a2)
                t7 = 4;
        }
        break;
    /* the diagonals: v = (a3 - a2) * (dx + dz) / (x1 - x0); .L8004AC2C stores a2 + v, .L8004AC28 a3 - v */
    case 0x18: case 0x24: v0 = (SPW(0xC0) - t0) + (t5 - SPW(0xC4)); t7 = 5; b4 = (s16)(a2 + ((a3 - a2) * v0) / (t3 - t0)); break;
    case 0x25:            v0 = (SPW(0xC0) - t0) + (t5 - SPW(0xC4)); t7 = 6; b4 = (s16)(a3 - ((a3 - a2) * v0) / (t3 - t0)); break;
    case 0x19: case 0x34: v0 = (t3 - SPW(0xC0)) + (t5 - SPW(0xC4)); t7 = 7; b4 = (s16)(a2 + ((a3 - a2) * v0) / (t3 - t0)); break;
    case 0x35:            v0 = (t3 - SPW(0xC0)) + (t5 - SPW(0xC4)); t7 = 8; b4 = (s16)(a3 - ((a3 - a2) * v0) / (t3 - t0)); break;
    case 0x1A: case 0x44: v0 = (SPW(0xC0) - t0) + (SPW(0xC4) - t4); t7 = 8; b4 = (s16)(a2 + ((a3 - a2) * v0) / (t3 - t0)); break;
    case 0x45:            v0 = (SPW(0xC0) - t0) + (SPW(0xC4) - t4); t7 = 7; b4 = (s16)(a3 - ((a3 - a2) * v0) / (t3 - t0)); break;
    case 0x1B: case 0x54: v0 = (t3 - SPW(0xC0)) + (SPW(0xC4) - t4); t7 = 6; b4 = (s16)(a2 + ((a3 - a2) * v0) / (t3 - t0)); break;
    case 0x55:            v0 = (t3 - SPW(0xC0)) + (SPW(0xC4) - t4); t7 = 5; b4 = (s16)(a3 - ((a3 - a2) * v0) / (t3 - t0)); break;
    default:              break;
    }
    if (type - 8 < 4)
        b4 = (s16)t2;
    if (type - 0x10 < 4)
        b5 = (s16)t2;
    out[4] = b4;
    out[5] = b5;
    *marker = t7;
}

/* Sets up the scratchpad and the box, runs the production function, checks box[0..3] unchanged, box[4], box[5] and the marker byte (or, with the box at
 * scratchpad 0xF4, the halfword 0xFE..0xFF, which the epilogue's last store overwrites after the marker). */
static int run_shape(u8 *box, const s32 in[6], u32 arg1, const s32 sp[8], u32 w4, u32 w5, u32 wmark) {
    static const u32 OFF[8] = {0xC0, 0xC4, 0x124, 0x126, 0x128, 0x12A, 0x12C, 0x12E};
    int on_scratch = box == g_scratch + 0xF4, ok = 1;
    u32 k;

    for (k = 0; k < 8; k++)
        put16(g_scratch + OFF[k], (u32)sp[k]);
    g_scratch[0xFE] = 0x5A;
    /* PS1-layout: the box's six halfwords x0 +0, x1 +2, z0 +4, z1 +6, box[4] +8, box[5] +0xA */
    for (k = 0; k < 6; k++)
        put16(box + 2 * k, (u32)in[k]);
    Map_part_slope_height((s16 *)box, (u16)arg1);
    for (k = 0; k < 4; k++)
        ok = ok && get16(box + 2 * k) == ((u32)in[k] & 0xFFFFu);
    ok = ok && get16(box + 8) == (w4 & 0xFFFFu) && get16(box + 10) == (w5 & 0xFFFFu);
    if (!on_scratch)
        ok = ok && g_scratch[0xFE] == wmark;
    if (!ok)
        fprintf(stderr, "Map_part_slope_height(type 0x%02X, box %s): box[4] 0x%04X want 0x%04X, box[5] 0x%04X want 0x%04X, marker 0x%02X want 0x%02X\n", (unsigned)(arg1 & 0xFF),
                on_scratch ? "S+0xF4" : "ps1ram", (unsigned)get16(box + 8), (unsigned)(w4 & 0xFFFFu), (unsigned)get16(box + 10), (unsigned)(w5 & 0xFFFFu), g_scratch[0xFE],
                (unsigned)wmark);
    FT_CHECK(ok);
    return ok;
}

/* Hand rows: box x0, x1, z0, z1, a2, a3; scratchpad 0xC0, 0xC4, 0x124, 0x126, 0x128, 0x12A, 0x12C, 0x12E; the type; box[4], box[5] and the marker worked out by hand. */
static const struct {
    s32 in[6], sp[8];
    u32 type, w4, w5, wmark;
} ROWS[] = {
    {{0, 100, 0, 100, 0, 100}, {0, 30, 0, 0, 0, 0, 0, 0}, 0x08, 70, 100, 0},       /* 100 * (100 - 30) / 100 */
    {{0, 100, 0, 100, 0, 100}, {0, 30, 0, 0, 0, 0, 0, 0}, 0x10, 0, 70, 0},         /* the same into box[5] */
    {{0, 100, 0, 100, 0, 100}, {0, 30, 0, 0, 0, 0, 0, 0}, 0x09, 30, 100, 0},       /* 100 * 30 / 100 */
    {{0, 100, 0, 100, 0, 200}, {0, 30, 0, 0, 0, 0, 0, 0}, 0x08, 140, 200, 1},      /* 200 * 70 / 100; 100 < 200: marker 1 */
    {{0, 100, 0, 100, 0, 100}, {0, 90, 0, 0, 0, 50, 0, 0}, 0x08, 0, 100, 1},       /* start -50, -50 + 150 * 10 / 100 = -35, clamped to 0; 100 < 150 */
    {{0, 100, 0, 100, 10, 110}, {25, 0, 0, 0, 0, 0, 0, 0}, 0x0A, 35, 110, 0},      /* 10 + 100 * 25 / 100 */
    {{0, 100, 0, 100, 10, 110}, {25, 0, 0, 0, 0, 0, 0, 0}, 0x13, 10, 85, 0},       /* 10 + 100 * 75 / 100 into box[5] */
    {{0, 100, 0, 100, 0, 100}, {0, 80, 0, 0, 0, 0, 0, 0}, 0x0C, 60, 100, 2},       /* t2 = -100, -100 + 200 * 80 / 100 */
    {{0, 100, 0, 100, 0, 100}, {0, 30, 0, 0, 0, 0, 0, 0}, 0x0C, 40, 100, 1},       /* -100 + 200 * 70 / 100 */
    {{0, 100, 0, 100, 0, 100}, {0, 55, 0, 0, 0, 50, 0, 0}, 0x0C, 0, 100, 2},       /* t2 = -150, -150 + 250 * 55 / 100 = -13, clamped to 0 */
    {{0, 100, 0, 100, 0, 100}, {80, 0, 0, 0, 0, 0, 0, 0}, 0x0D, 60, 100, 3},       /* the x axis: -100 + 200 * 80 / 100 */
    {{0, 100, 0, 100, 0, 100}, {30, 0, 0, 0, 0, 0, 0, 0}, 0x0D, 40, 100, 4},       /* -100 + 200 * 70 / 100 */
    {{0, 100, 0, 100, 0, 100}, {10, 30, 0, 0, 0, 0, 0, 0}, 0x0E, 80, 100, 0},      /* k 3: -100 + 200 * 90 / 100 */
    {{0, 100, 0, 100, 0, 100}, {50, 30, 0, 0, 0, 0, 0, 0}, 0x0E, 40, 100, 0},      /* k 1: -100 + 200 * 70 / 100 */
    {{0, 100, 0, 100, 0, 100}, {80, 30, 0, 0, 0, 0, 0, 0}, 0x0E, 60, 100, 0},      /* k 0: -100 + 200 * 80 / 100 */
    {{0, 100, 0, 100, 0, 150}, {50, 80, 0, 0, 0, 0, 0, 0}, 0x0E, 90, 150, 2},      /* k 2: -150 + 300 * 80 / 100; 100 < 150 */
    {{0, 100, 0, 100, 0, 100}, {20, 90, 0, 0, 0, 0, 0, 0}, 0x18, 30, 100, 5},      /* 100 * (20 + 10) / 100 */
    {{0, 100, 0, 100, 0, 100}, {20, 90, 0, 0, 0, 0, 0, 0}, 0x25, 70, 100, 6},      /* 100 - 30 */
    {{0, 100, 0, 100, 0, 100}, {20, 90, 0, 0, 0, 0, 0, 0}, 0x55, 0xFFBA, 100, 5},  /* 100 - (80 + 90) = -70 */
    {{0, 100, 0, 100, 0, 100}, {20, 90, 0, 0, 0, 0, 7, 5}, 0x18, 25, 93, 5},       /* 30 - 5, 100 - 7 */
    {{0, 100, 0, 100, 0, 100}, {20, 90, 0, 0, 0, 0, 0, 0}, 0x0F, 0, 100, 0},       /* no shape */
};

static u32 rng_state = 0x1234A060u; /* any nonzero seed */
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd_in(s32 lo, s32 hi) { return lo + (s32)(rnd() % (u32)(hi - lo + 1)); }
static s32 rnd_ext(void) { return (rnd() & 1) ? rnd_in(16, 0x400) : -rnd_in(16, 0x400); }

static void shape_tests(void) {
    static const u8 TYPES[] = {0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x10, 0x11, 0x12, 0x13, 0x18, 0x19, 0x1A, 0x1B, 0x24, 0x25, 0x34, 0x35, 0x44, 0x45, 0x54, 0x55,
                               0x00, 0x07, 0x0F, 0x14, 0x17, 0x1C, 0x26, 0x56, 0x80, 0xFF};
    u32 seen_type[0x100] = {0}, seen_mark[9] = {0};
    unsigned i, k;
    int fails = 0;

    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        fails += !run_shape(ps1ram + BOX_RAM, ROWS[i].in, ROWS[i].type, ROWS[i].sp, ROWS[i].w4, ROWS[i].w5, ROWS[i].wmark);
        fails += !run_shape(g_scratch + 0xF4, ROWS[i].in, ROWS[i].type, ROWS[i].sp, ROWS[i].w4, ROWS[i].w5, ROWS[i].wmark);
    }
    for (i = 0; i < 6000; i++) {
        s32 in[6], sp[8], out[6], mark;
        u32 type = TYPES[rnd() % sizeof(TYPES)], arg1 = type | (rnd() & 0xFF00u);

        in[0] = rnd_in(-0x400, 0x400);
        in[1] = in[0] + rnd_ext();
        in[2] = rnd_in(-0x400, 0x400);
        in[3] = in[2] + rnd_ext();
        in[4] = rnd_in(-0x400, 0x400);
        in[5] = (rnd() & 3) ? in[4] + rnd_in(0, 0x400) : rnd_in(-0x400, 0x400);
        sp[0] = rnd_in(-0x800, 0x800);
        sp[1] = rnd_in(-0x800, 0x800);
        if (rnd() & 1) { /* most probes inside the box, so 0xE's four quadrants all come up */
            sp[0] = in[0] + (s32)(rnd() % (u32)(in[1] > in[0] ? in[1] - in[0] : in[0] - in[1])) * (in[1] > in[0] ? 1 : -1);
            sp[1] = in[2] + (s32)(rnd() % (u32)(in[3] > in[2] ? in[3] - in[2] : in[2] - in[3])) * (in[3] > in[2] ? 1 : -1);
        }
        for (k = 2; k < 6; k++)
            sp[k] = rnd_in(-0x200, 0x200);
        sp[6] = (s32)(rnd() & 0xFFFFu);
        sp[7] = (s32)(rnd() & 0xFFFFu);
        for (k = 2; k < 8; k++) /* the model reads the scratchpad halfwords */
            put16(g_scratch + (k < 6 ? 0x124 + 2 * (k - 2) : (k == 6 ? 0x12C : 0x12E)), (u32)sp[k]);
        put16(g_scratch + 0xC0, (u32)sp[0]);
        put16(g_scratch + 0xC4, (u32)sp[1]);
        asm_model(in, type, out, &mark);
        seen_type[type]++;
        seen_mark[mark]++;
        fails += !run_shape((rnd() & 3) ? ps1ram + BOX_RAM : g_scratch + 0xF4, in, arg1, sp, (u32)(out[4] - (s32)(u16)sp[7]), (u32)(out[5] - (s32)(u16)sp[6]), (u32)mark);
        if (fails > 10)
            break;
    }
    for (i = 0; i < 23; i++) /* every shape type drawn */
        FT_CHECK(seen_type[TYPES[i]] > 50);
    for (i = 0; i < 9; i++) /* every marker value came up */
        FT_CHECK(seen_mark[i] > 20);
}
#undef SPW

void functest_Map_part_slope_height(void) {
    static const u32 B5[] = {0x0000u, 0x00ABu, 0x7FFFu, 0x8001u, 0xBBABu, 0xFFFFu, 0x1234u};
    unsigned i;

    for (i = 0; i < sizeof(B5) / sizeof(B5[0]); i++) {
        run_case("box on the scratchpad", g_scratch + 0xF4, 0x0300u + i, B5[i], 0x0020u + i, 0x0010u, 1);
        run_case("box in ps1ram", ps1ram + BOX_RAM, 0x0300u + i, B5[i], 0x0020u + i, 0x0010u, 0);
    }
    shape_tests();
    memset(g_scratch + 0xC0, 0, 8);
    memset(g_scratch + 0x124, 0, 8);
    memset(g_scratch + 0xF4, 0, 12);
    memset(g_scratch + 0x12C, 0, 4);
    g_scratch[0xFE] = 0;
    memset(ps1ram + BOX_RAM, 0, 12);
}
