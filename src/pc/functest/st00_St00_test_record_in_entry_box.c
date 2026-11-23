/* Equivalence test of `St00_test_record_in_entry_box` of the st00 overlay (src/ovl/st00/text_80111718.c, MATCHING since m7-swfix13; the C symbol of the PC build is
 * st00__St00_test_record_in_entry_box): the point-in-box test of a stage object's table entry. The expectation comes from the original asm, read instruction by
 * instruction (St00_test_record_in_entry_box.s of the matching build's split): the record's halfword at +0x38 minus the entry's signed byte at +2, as a 16-bit number,
 * below the entry's halfword at +4 (unsigned); only if so, the record's halfword at +0x3A minus the entry's signed byte at +3, as a 16-bit number, below
 * the entry's halfword at +6; the result is that last comparison (1 or 0), or 0 when the first failed. Nothing is stored.
 *
 * (1) Hand-derived rows (the edges of both ranges, the wrap of the 16-bit subtraction, a negative byte, the maximum extents, a zero extent). (2) `model()`, the
 * asm's steps, over 6,000 seeded cases with the paths counted; 9 model-only controls (a wrong offset, a wrong width, signedness, a swapped axis, a comparison
 * the other way, the first test dropped) are each rejected by the rows or the first 300 cases; the whole of ps1ram must stay as it was (a stray store in the
 * C is seen by the comparison, and the control with a stray store in the expectation is rejected). Synthetic data only. */
#include "functest.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

s32 st00__St00_test_record_in_entry_box(StgRec *rec, u8 *ent);

#define REC 0x001F0000u
#define ENT 0x001F4000u

static u8 base[PS1_RAM_SIZE], work[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];

static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static unsigned g_wrong;

typedef struct {
    s16 rx, ry;
    s8 ox, oy;
    u16 w, h;
} Case;

static s32 model(const Case *c) {
    u32 dx = (u16)(c->rx - (g_wrong == 1 ? (s32)(u8)c->ox : (s32)c->ox));
    u32 dy = (u16)(c->ry - (g_wrong == 2 ? (s32)(u8)c->oy : (s32)c->oy));

    if (g_wrong == 3)
        dx = (u16)(c->rx - c->oy);
    if (g_wrong == 4)
        dy = (u16)(c->ry - c->ox);
    if (g_wrong == 8)
        dy = (u16)(c->rx - c->oy);
    if (g_wrong == 9)
        dx = (u16)(c->ry - c->ox);
    if (g_wrong != 5 && !(dx < c->w))
        return 0;
    if (g_wrong == 6)
        return dy <= c->h;
    if (g_wrong == 7)
        return dy < c->w;
    return dy < c->h;
}

static void put(const Case *c) {
    memcpy(ps1ram, base, sizeof(base));
    wr16(ps1ram + REC + 0x38, (u16)c->rx);
    wr16(ps1ram + REC + 0x3A, (u16)c->ry);
    ps1ram[ENT + 2] = (u8)c->ox;
    ps1ram[ENT + 3] = (u8)c->oy;
    wr16(ps1ram + ENT + 4, c->w);
    wr16(ps1ram + ENT + 6, c->h);
}

/* the C against the model, with the image unchanged; returns 1 when both agree */
static int run(const Case *c) {
    s32 r;

    put(c);
    memcpy(work, ps1ram, sizeof(work));
    r = st00__St00_test_record_in_entry_box((StgRec *)(ps1ram + REC), ps1ram + ENT);
    return r == model(c) && memcmp(work, ps1ram, sizeof(work)) == 0;
}

typedef struct {
    const char *name;
    Case c;
    s32 want;
} Row;

static const Row ROWS[] = {
    {"inside (dx 20, dy 30)", {30, 50, 10, 20, 50, 60}, 1},
    {"x at the low edge (dx = 0)", {10, 50, 10, 20, 50, 60}, 1},
    {"x below (dx = -1 wraps to 0xFFFF)", {9, 50, 10, 20, 50, 60}, 0},
    {"x at the high edge (dx = w - 1)", {59, 50, 10, 20, 50, 60}, 1},
    {"x one past (dx = w)", {60, 50, 10, 20, 50, 60}, 0},
    {"y at the low edge", {30, 20, 10, 20, 50, 60}, 1},
    {"y below", {30, 19, 10, 20, 50, 60}, 0},
    {"y at the high edge", {30, 79, 10, 20, 50, 60}, 1},
    {"y one past", {30, 80, 10, 20, 50, 60}, 0},
    {"negative offsets add (dx 35, dy 57)", {30, 50, -5, -7, 50, 60}, 1},
    {"negative offsets, both high edges (dx 49, dy 59)", {44, 52, -5, -7, 50, 60}, 1},
    {"negative offset, x just out (dx 50)", {45, 50, -5, -7, 50, 60}, 0},
    {"negative offset, y just out (dy 60)", {30, 53, -5, -7, 50, 60}, 0},
    {"negative record coordinates", {-100, -110, -110, -120, 20, 25}, 1},
    {"16-bit wrap: -0x8000 - 0x7F", {-0x8000, 0, 0x7F, 0, 0xFFFF, 1}, 1},
    {"16-bit wrap: 0x7FFF + 0x80", {0x7FFF, 0, -0x80, 0, 0xFFFF, 1}, 1},
    {"width 0x8000 or more is unsigned", {0x7000, 0, 0, 0, 0x8001, 1}, 1},
    {"height 0xFFFF (dy = 0xFFFE)", {0, -2, 0, 0, 1, 0xFFFF}, 1},
    {"zero width", {5, 5, 5, 5, 0, 10}, 0},
    {"zero height", {5, 5, 5, 5, 10, 0}, 0},
    {"first test fails, second would pass", {200, 5, 5, 5, 10, 10}, 0},
    {"first test passes, second fails", {5, 200, 5, 5, 10, 10}, 0},
};

static u32 rng_state = 0x1159F8u;
static u32 rnd(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static struct {
    unsigned both, only_x, only_y, none, edge, wrap, negoff, bigw;
} cnt;

static void gen(Case *c) {
    u32 k = rnd() % 6;

    c->ox = (s8)rnd();
    c->oy = (s8)rnd();
    c->w = (u16)rnd();
    c->h = (u16)rnd();
    if (rnd() % 3 == 0) {
        c->w = (u16)(rnd() % 200u);
        c->h = (u16)(rnd() % 200u);
    }
    c->rx = (s16)rnd();
    c->ry = (s16)rnd();
    if (k < 4) {
        /* near the boxes: x or y (or both) inside or on an edge */
        s32 dx = (s32)(rnd() % (u32)(c->w + 3)) - 1;
        s32 dy = (s32)(rnd() % (u32)(c->h + 3)) - 1;

        if (rnd() % 3 == 0) {
            /* exactly on an edge: dx (dy) = 0, -1, w - 1 or w (h - 1, h) */
            u32 sx = rnd() & 3, sy = rnd() & 3;

            dx = sx == 0 ? 0 : sx == 1 ? -1 : sx == 2 ? (s32)c->w - 1 : (s32)c->w;
            dy = sy == 0 ? 0 : sy == 1 ? -1 : sy == 2 ? (s32)c->h - 1 : (s32)c->h;
        }
        if (k != 1)
            c->rx = (s16)(c->ox + dx);
        if (k != 2)
            c->ry = (s16)(c->oy + dy);
    } else if (k == 4) {
        /* the 16-bit wrap: a record coordinate at one end of the range and an offset of the other sign */
        c->rx = (s16)((rnd() & 1) ? 0x7F80 + (s32)(rnd() % 0x80u) : -0x8000 + (s32)(rnd() % 0x80u));
        c->ry = (s16)((rnd() & 1) ? 0x7F80 + (s32)(rnd() % 0x80u) : -0x8000 + (s32)(rnd() % 0x80u));
        c->ox = (s8)(c->rx < 0 ? 0x7F - (s32)(rnd() % 4u) : -0x80 + (s32)(rnd() % 4u));
        c->oy = (s8)(c->ry < 0 ? 0x7F - (s32)(rnd() % 4u) : -0x80 + (s32)(rnd() % 4u));
    }
}

static void count(const Case *c) {
    u32 dx = (u16)(c->rx - c->ox), dy = (u16)(c->ry - c->oy);
    int ix = dx < c->w, iy = dy < c->h;

    if (ix && iy)
        cnt.both++;
    else if (ix)
        cnt.only_x++;
    else if (iy)
        cnt.only_y++;
    else
        cnt.none++;
    if (dx == 0 || dx + 1 == c->w || dy == 0 || dy + 1 == c->h || dx == c->w || dy == c->h)
        cnt.edge++;
    if ((s32)c->rx - c->ox > 0x7FFF || (s32)c->rx - c->ox < -0x8000 || (s32)c->ry - c->oy > 0x7FFF || (s32)c->ry - c->oy < -0x8000)
        cnt.wrap++;
    if (c->ox < 0 || c->oy < 0)
        cnt.negoff++;
    if (c->w >= 0x8000)
        cnt.bigw++;
}

#define NCASE 6000
#define NCTRL 300
static Case cases[NCASE];

void functest_st00_St00_test_record_in_entry_box(void) {
    unsigned i, w, bad = 0;

    memcpy(saved, ps1ram, sizeof(saved));
    for (i = 0; i < sizeof(base); i++)
        base[i] = (u8)(rnd() >> 7);

    for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        s32 r;

        put(&ROWS[i].c);
        memcpy(work, ps1ram, sizeof(work));
        r = st00__St00_test_record_in_entry_box((StgRec *)(ps1ram + REC), ps1ram + ENT);
        if (r != ROWS[i].want || memcmp(work, ps1ram, sizeof(work)) != 0) {
            fprintf(stderr, "st00 St00_test_record_in_entry_box: the row \"%s\" returned %d, want %d\n", ROWS[i].name, r, ROWS[i].want);
            bad++;
        }
        /* the model agrees with the literal row */
        if (model(&ROWS[i].c) != ROWS[i].want) {
            fprintf(stderr, "st00 St00_test_record_in_entry_box: the model differs from the row \"%s\"\n", ROWS[i].name);
            bad++;
        }
    }
    FT_CHECK(bad == 0);

    /* the collateral-store control: a stray store in the image after the call must be seen by the comparison */
    put(&ROWS[0].c);
    memcpy(work, ps1ram, sizeof(work));
    (void)st00__St00_test_record_in_entry_box((StgRec *)(ps1ram + REC), ps1ram + ENT);
    ps1ram[0x123456] ^= 0x10;
    FT_CHECK(memcmp(work, ps1ram, sizeof(work)) != 0);

    for (i = 0; i < NCASE; i++)
        gen(&cases[i]);

    for (w = 1; w <= 9; w++) {
        unsigned rejected = 0;

        for (i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
            g_wrong = w;
            if (model(&ROWS[i].c) != ROWS[i].want)
                rejected++;
            g_wrong = 0;
        }
        for (i = 0; i < NCTRL; i++) {
            g_wrong = w;
            if (!run(&cases[i]))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "st00 St00_test_record_in_entry_box: the wrong model %u is not rejected\n", w);
        FT_CHECK(rejected > 0);
    }

    memset(&cnt, 0, sizeof(cnt));
    for (i = 0; i < NCASE; i++) {
        count(&cases[i]);
        if (!run(&cases[i])) {
            fprintf(stderr, "st00 St00_test_record_in_entry_box: the case %u differs (r %d %d e %d %d %u %u)\n", i, cases[i].rx, cases[i].ry, cases[i].ox, cases[i].oy, cases[i].w, cases[i].h);
            bad++;
        }
    }
    FT_CHECK(bad == 0);
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "st00 St00_test_record_in_entry_box: both %u only_x %u only_y %u none %u edge %u wrap %u negoff %u bigw %u\n", cnt.both, cnt.only_x, cnt.only_y, cnt.none, cnt.edge, cnt.wrap, cnt.negoff, cnt.bigw);
    FT_CHECK(cnt.both > 150 && cnt.only_x > 150 && cnt.only_y > 150 && cnt.none > 150 && cnt.edge > 150 && cnt.wrap > 150 && cnt.negoff > 150 && cnt.bigw > 150);

    memcpy(ps1ram, saved, sizeof(saved));
}
