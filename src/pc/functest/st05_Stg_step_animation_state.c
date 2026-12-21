/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets, frame counts and table values derived by hand from the asm. */
/* Equivalence test of the `Stg_step_animation_state` (MATCHING since m7-stagesingle1-r6) of the st05 overlay (src/ovl/st05/stage_objects.c; the C symbol of the PC build is st05__Stg_step_animation_state; m7-card-t9zn): the
 * animation-block step of a stage object (entry 1 of the state-handler table, the sibling of Stg_step_actor_anim_timeline; the record R, the block B = R + 0x500). The expectation comes from the
 * original asm (Stg_step_animation_state.s of the matching build's split), read instruction by instruction:
 *
 *   - restart: a nonzero signed byte R[0xD] is cleared, R[0xB] is cleared and R[0xA] (the mode) takes R[0xE] (an unsigned byte);
 *   - first frame (R[0xB] == 0): R[0xB] = 1, B.f04 (the halfword at B + 4) = 0, then by the mode (jump table of ten, any other mode does nothing more):
 *       0: R[0xAC] = 4, B.f0C = 7, bit 0 of B.f00 cleared, B.f10 = 0xC, B.f0E = B.f12 = 0xFF, St05_anim_cue_table = the word St05_anim_cue_table_cell_d;
 *       3: R[0xAC] = 5, B.f0C = 8;     5: R[0xAC] = 6, R[0x108] = 0x13, B.f10 = 0xF, B.f0C = 9, St05_anim_cue_table = St05_anim_cue_table_cell_e;     6: R[0xAC] = 7, R[0x108] = 4;
 *       8: B.f10 = 4, B.f0C = 0xB, St05_anim_cue_table = St05_anim_cue_table_cell_d;     9: B.f0C = 7, bit 2 of B.f00 set, St05_anim_cue_table = St05_anim_cue_table_cell_c;     1, 2, 4, 7: nothing;
 *   - every later frame: B.f04 = (u16)(B.f04 + 1), then the mode's events at fixed values of B.f04 (read as a signed halfword), the table EV below (one row per case of the asm's
 *     compare trees): SET4 sets bit 2 of B.f00, CLR4 clears it and stores the value in B.f10, F0C stores B.f0C, FAC stores R[0xAC], FAD0 clears R[0xAD], BIT0 sets bit 0 of
 *     B.f00 and R[9] = 1. Mode 8 runs two compare trees one after the other (the second after the first has acted); a row for a value in neither tree does nothing.
 *
 * Two independent expectations: (1) the literal rows (numbers worked out by hand); (2) `model()`, the asm's list over a copy of the whole RAM, for the rows and for a sweep of
 * every mode (0..11 and 255) against every counter value from 0xFFFD to 0x300, restarts, random fillings and random flags. Flawed models run on the same cases and **must each be rejected**
 * at least once. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void st05__Stg_step_animation_state(StgRec *actor);

#define REC 0x00180000u /* a record, away from every table */
#define W8C 0x00131B8Cu /* St05_anim_cue_table_cell_c */
#define W90 0x00131B90u /* St05_anim_cue_table_cell_d */
#define W94 0x00131B94u /* St05_anim_cue_table_cell_e */
#define OUT 0x00137F84u /* St05_anim_cue_table */
#define BLK 0x500u      /* the animation block in the record */
#define WIN 0x600u      /* the record's window the sweep compares and restores */

static u8 base[PS1_RAM_SIZE], want[PS1_RAM_SIZE];

static u32 get16(const u8 *p) {
    u16 h;
    memcpy(&h, p, 2);
    return h;
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}
static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

enum { SET4, CLR4, F0C, FAC, FAD0, BIT0 };
typedef struct {
    u8 mode;
    u16 count;
    u8 op;
    u16 arg;
} Ev;
static const Ev EV[] = {
    {0, 0x28, SET4, 0},  {0, 0x4B, CLR4, 0xC},  {0, 0x10, BIT0, 0},
    {1, 0xA, SET4, 0},   {1, 0x50, CLR4, 0xC},
    {3, 0x5, SET4, 0},   {3, 0x32, SET4, 0},    {3, 0x5A, SET4, 0},  {3, 0x1E, CLR4, 0xC}, {3, 0x55, CLR4, 0xC}, {3, 0x94, CLR4, 0xC},
    {5, 0xA, SET4, 0},   {5, 0xAA, CLR4, 0xF},  {5, 0x32, F0C, 0xA}, {5, 0xB4, F0C, 0xA},  {5, 0x36, F0C, 9},    {5, 0xB8, F0C, 9},
    {6, 0x5, SET4, 0},   {6, 0xAA, SET4, 0},    {6, 0x87, CLR4, 0xF}, {6, 0xFF, CLR4, 0xF}, {6, 0x28, F0C, 0xA}, {6, 0xC8, F0C, 0xA}, {6, 0x2C, F0C, 9}, {6, 0xCC, F0C, 9},
    /* mode 8: the first tree (flag 2 of B.f00 and B.f10), then the second (R[0xAC], B.f0C, R[0xAD]) */
    {8, 0x1E, SET4, 0},  {8, 0x46, SET4, 0},    {8, 0x78, SET4, 0},  {8, 0xC8, SET4, 0},
    {8, 0x41, CLR4, 0xC}, {8, 0x73, CLR4, 0xC}, {8, 0xB9, CLR4, 0xC}, {8, 0xFF, CLR4, 0xC},
    {8, 0x1E, FAC, 8},   {8, 0x1E, F0C, 7},     {8, 0x46, FAC, 9},   {8, 0x5A, FAD0, 0},   {8, 0x7D, FAD0, 0},  {8, 0xD2, FAC, 0xA},
    {9, 0x1, FAC, 0xB},  {9, 0xBE, FAC, 0xC},   {9, 0x113, FAC, 0xC}, {9, 0xF5, FAC, 0xD}, {9, 0xF5, F0C, 0xC}, {9, 0xF5, CLR4, 0x10},
};
#define NEV (sizeof EV / sizeof EV[0])

typedef enum {
    F_NONE,
    F_RESTART_KEEP_B,  /* a restart does not clear R[0xB] */
    F_RESTART_NO_MODE, /* a restart does not load the mode */
    F_RESTART_BIT0,    /* the restart byte tested by its bit 0 */
    F_SWAP_90_94,      /* mode 0 reads St05_anim_cue_table_cell_e and mode 5 St05_anim_cue_table_cell_d */
    F_F04_KEEP,        /* the first frame leaves f04 */
    F_F04_NOINC,       /* later frames do not count */
    F_SINGLE_TREE8,    /* mode 8 runs only its first compare tree */
    F_NO_BIT0,         /* mode 0's event at 0x10 missing */
    F_CLR4_KEEPS,      /* the clear events leave bit 2 */
    F_COUNT_BYTE,      /* the counter compared by its low byte */
    F_B8C_FOR_B90,     /* mode 8 reads St05_anim_cue_table_cell_c */
    F_MODE9_NO_FLAG,   /* mode 9's opening leaves bit 2 */
    F_MODE0_KEEP_BIT0, /* mode 0's opening leaves bit 0 */
    F_NFLAW
} Flaw;
static const char *const FLAW_NAME[F_NFLAW] = {"none", "restart keeps R[0xB]", "restart without the mode", "restart by bit 0", "tables 90/94 swapped", "first frame keeps f04",
                                               "later frames do not count", "mode 8 one tree", "no event 0x10", "clear keeps bit 2", "counter by its low byte", "mode 8 reads 8C",
                                               "mode 9 without bit 2", "mode 0 keeps bit 0"};

/* the asm over `img` (the whole RAM) for the record at `r` */
static void model(u8 *img, u32 r, Flaw f) {
    u8 *R = img + r, *B = img + r + BLK;
    u32 flags;
    u32 mode;

    if (f == F_RESTART_BIT0 ? (R[0xD] & 1) != 0 : (s8)R[0xD] != 0) { /* PS1-layout */
        R[0xD] = 0; /* PS1-layout */
        if (f != F_RESTART_KEEP_B) {
            R[0xB] = 0; /* PS1-layout */
        }
        if (f != F_RESTART_NO_MODE) {
            R[0xA] = R[0xE]; /* PS1-layout */
        }
    }
    mode = R[0xA]; /* PS1-layout */
    if (R[0xB] == 0) { /* PS1-layout */
        R[0xB] = 1; /* PS1-layout */
        if (f != F_F04_KEEP) {
            put16(B + 4, 0); /* PS1-layout */
        }
        flags = get16(B);
        switch (mode) {
        case 0:
            R[0xAC] = 4; /* PS1-layout */
            put16(B + 0xC, 7); /* PS1-layout */
            put16(B, f == F_MODE0_KEEP_BIT0 ? flags : flags & ~1u);
            put16(B + 0x10, 0xC); /* PS1-layout */
            put16(B + 0xE, 0xFF); /* PS1-layout */
            put16(B + 0x12, 0xFF); /* PS1-layout */
            put32(img + OUT, get32(img + (f == F_SWAP_90_94 ? W94 : W90)));
            break;
        case 3:
            R[0xAC] = 5; /* PS1-layout */
            put16(B + 0xC, 8); /* PS1-layout */
            break;
        case 5:
            R[0xAC] = 6; /* PS1-layout */
            R[0x108] = 0x13; /* PS1-layout */
            put16(B + 0x10, 0xF); /* PS1-layout */
            put16(B + 0xC, 9); /* PS1-layout */
            put32(img + OUT, get32(img + (f == F_SWAP_90_94 ? W90 : W94)));
            break;
        case 6:
            R[0xAC] = 7; /* PS1-layout */
            R[0x108] = 4; /* PS1-layout */
            break;
        case 8:
            put16(B + 0x10, 4); /* PS1-layout */
            put16(B + 0xC, 0xB); /* PS1-layout */
            put32(img + OUT, get32(img + (f == F_B8C_FOR_B90 ? W8C : W90)));
            break;
        case 9:
            put16(B + 0xC, 7); /* PS1-layout */
            put16(B, f == F_MODE9_NO_FLAG ? flags : flags | 4);
            put32(img + OUT, get32(img + W8C));
            break;
        default:
            break;
        }
    } else {
        u32 n;
        s32 c;
        u32 i;

        if (f != F_F04_NOINC) {
            put16(B + 4 /* PS1-layout */, get16(B + 4 /* PS1-layout */) + 1);
        }
        n = get16(B + 4); /* PS1-layout */
        c = f == F_COUNT_BYTE ? (s32)(n & 0xFF) : (s16)n;
        for (i = 0; i < NEV; i++) {
            const Ev *e = &EV[i];

            if (e->mode != mode || e->count != c) {
                continue;
            }
            if (f == F_SINGLE_TREE8 && mode == 8 && (e->op == FAC || e->op == F0C || e->op == FAD0)) {
                continue;
            }
            if (f == F_NO_BIT0 && e->op == BIT0) {
                continue;
            }
            flags = get16(B);
            switch (e->op) {
            case SET4:
                put16(B, flags | 4);
                break;
            case CLR4:
                put16(B + 0x10, e->arg); /* PS1-layout */
                put16(B, f == F_CLR4_KEEPS ? flags : flags & ~4u);
                break;
            case F0C:
                put16(B + 0xC, e->arg); /* PS1-layout */
                break;
            case FAC:
                R[0xAC] = (u8)e->arg; /* PS1-layout */
                break;
            case FAD0:
                R[0xAD] = 0; /* PS1-layout */
                break;
            case BIT0:
                put16(B, flags | 1);
                R[9] = 1; /* PS1-layout */
                break;
            }
        }
    }
}

static void fill_image(u32 seed) {
    u32 k, x = seed * 2654435761u + 1;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        put32(base + k, x);
    }
}

static int diff_report(const char *what, const u8 *g, const u8 *e) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++) {
        if (g[k] != e[k]) {
            fprintf(stderr, "Stg_step_animation_state(%s): RAM byte 0x%X: got 0x%02X want 0x%02X\n", what, (unsigned)k, g[k], e[k]);
            return 1;
        }
    }
    return 0;
}

static void set_rec(u8 *img, u32 r, u32 mode, u32 b, u32 d, u32 e, u32 f04) {
    img[r + 0xA] = mode;
    img[r + 0xB] = b;
    img[r + 0xD] = d;
    img[r + 0xE] = e;
    put16(img + r + BLK + 4, f04);
}

static void run_c(u32 r) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    st05__Stg_step_animation_state((StgRec *)(ps1ram + r));
}

/* the windows the function can touch: the record, the globals it reads and writes; the sweep restores them in `img` from `base` */
static void restore(u8 *img, u32 r) {
    memcpy(img + r, base + r, WIN);
    memcpy(img + 0x00131B80, base + 0x00131B80, 0x20); /* PS1-layout */
    memcpy(img + 0x00137F80, base + 0x00137F80, 0x10); /* PS1-layout */
}
static int window_equal(const u8 *a, const u8 *b, u32 r) {
    return memcmp(a + r, b + r, WIN) == 0 && memcmp(a + 0x00131B80 /* PS1-layout */, b + 0x00131B80 /* PS1-layout */, 0x20) == 0 && memcmp(a + 0x00137F80 /* PS1-layout */, b + 0x00137F80 /* PS1-layout */, 0x10) == 0;
}

static int rejected[F_NFLAW];

/* one case on the full image: the C against the model with flaw `flaw` */
static int one_case(const char *what, u32 r, Flaw flaw, int report) {
    int ok;

    run_c(r);
    memcpy(want, base, PS1_RAM_SIZE);
    model(want, r, flaw);
    ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0;
    if (report && !ok) {
        fprintf(stderr, "Stg_step_animation_state(%s)\n", what);
        diff_report(what, ps1ram, want);
    }
    return ok;
}
static void reject_flaws(u32 r) {
    int f;

    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (!one_case("flawed", r, (Flaw)f, 0)) {
            rejected[f]++;
        }
    }
}

typedef struct {
    const char *name;
    u8 mode, b, d, e;
    u16 f04;
    u16 f00;
    /* the expected record after the call: the bytes and halfwords that change (offset in the record, value, width) */
    struct {
        u16 off, val;
        u8 w;
    } ch[8];
    u32 out; /* 0: St05_anim_cue_table untouched, else the word it must receive */
} Row;

#define W90V 0x11111111u
#define W94V 0x22222222u
#define W8CV 0x33333333u
static const Row rows[] = {
    /* first frame, mode 0: R[0xB] = 1, f04 = 0, R[0xAC] = 4, f0C = 7, bit 0 of f00 cleared (0x00FF -> 0x00FE), f10 = 0xC, f0E = f12 = 0xFF, St05_anim_cue_table = the word St05_anim_cue_table_cell_d */
    {"first 0", 0, 0, 0, 0, 0x77, 0x00FF, {{0xB, 1, 1}, {BLK + 4, 0, 2}, {0xAC, 4, 1}, {BLK + 0xC, 7, 2}, {BLK, 0x00FE, 2}, {BLK + 0x10, 0xC, 2}, {BLK + 0xE, 0xFF, 2}, {BLK + 0x12, 0xFF, 2}}, W90V},
    /* first frame, mode 5 */
    {"first 5", 5, 0, 0, 0, 0x9, 0x0005, {{0xB, 1, 1}, {BLK + 4, 0, 2}, {0xAC, 6, 1}, {0x108, 0x13, 1}, {BLK + 0x10, 0xF, 2}, {BLK + 0xC, 9, 2}}, W94V},
    /* first frame, mode 9: bit 2 set (0x0001 -> 0x0005), St05_anim_cue_table = the word St05_anim_cue_table_cell_c */
    {"first 9", 9, 0, 0, 0, 0x1, 0x0001, {{0xB, 1, 1}, {BLK + 4, 0, 2}, {BLK + 0xC, 7, 2}, {BLK, 0x0005, 2}}, W8CV},
    /* a restart: R[0xD] = 0x80 (negative, nonzero), R[0xE] = 3: the mode becomes 3, R[0xB] = 0 then 1, R[0xAC] = 5, f0C = 8 */
    {"restart to 3", 8, 1, 0x80, 3, 0x40, 0x0000, {{0xD, 0, 1}, {0xA, 3, 1}, {0xB, 1, 1}, {BLK + 4, 0, 2}, {0xAC, 5, 1}, {BLK + 0xC, 8, 2}}, 0},
    /* later frame, mode 0, count 0x27 -> 0x28: bit 2 set */
    {"0 at 0x28", 0, 1, 0, 0, 0x27, 0x0000, {{BLK + 4, 0x28, 2}, {BLK, 0x0004, 2}}, 0},
    /* mode 0 at 0x10: bit 0 set and R[9] = 1 */
    {"0 at 0x10", 0, 1, 0, 0, 0x0F, 0x0000, {{BLK + 4, 0x10, 2}, {BLK, 0x0001, 2}, {9, 1, 1}}, 0},
    /* mode 8 at 0x1E: bit 2 set by the first tree, then R[0xAC] = 8 and f0C = 7 by the second */
    {"8 at 0x1E", 8, 1, 0, 0, 0x1D, 0x0000, {{BLK + 4, 0x1E, 2}, {BLK, 0x0004, 2}, {0xAC, 8, 1}, {BLK + 0xC, 7, 2}}, 0},
    /* mode 8 at 0x73: f10 = 0xC and bit 2 cleared (0x0007 -> 0x0003) */
    {"8 at 0x73", 8, 1, 0, 0, 0x72, 0x0007, {{BLK + 4, 0x73, 2}, {BLK + 0x10, 0xC, 2}, {BLK, 0x0003, 2}}, 0},
    /* mode 9 at 0x113: R[0xAC] = 0xC; at 0xF5: R[0xAC] = 0xD, f0C = 0xC, f10 = 0x10, bit 2 cleared */
    {"9 at 0x113", 9, 1, 0, 0, 0x112, 0x0000, {{BLK + 4, 0x113, 2}, {0xAC, 0xC, 1}}, 0},
    {"9 at 0xF5", 9, 1, 0, 0, 0xF4, 0x0004, {{BLK + 4, 0xF5, 2}, {0xAC, 0xD, 1}, {BLK + 0xC, 0xC, 2}, {BLK + 0x10, 0x10, 2}, {BLK, 0x0000, 2}}, 0},
    /* a mode with no events (2) and the counter wrapping: 0xFFFF -> 0 */
    {"2 wraps", 2, 1, 0, 0, 0xFFFF, 0x1234, {{BLK + 4, 0, 2}}, 0},
    /* an unknown mode (7 and 200) on the first frame: only R[0xB] and f04 */
    {"first 200", 200, 0, 0, 0, 0x55, 0x1234, {{0xB, 1, 1}, {BLK + 4, 0, 2}}, 0},
};
#define NROWS (sizeof rows / sizeof rows[0])

static u32 rng_state = 0x1EFF8011u;
static u32 rng(void) { /* xorshift32, a fixed seed */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

void functest_st05_Stg_step_animation_state(void) {
    static u8 saved[PS1_RAM_SIZE];
    u32 k, j, mode;
    int cases = 0;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memset(rejected, 0, sizeof rejected);

    /* 1. the literal rows: the expected changes as numbers, the rest of RAM unchanged */
    for (k = 0; k < NROWS; k++) {
        const Row *w = &rows[k];
        int ok;

        fill_image(k + 1);
        set_rec(base, REC, w->mode, w->b, w->d, w->e, w->f04);
        put16(base + REC + BLK, w->f00);
        put32(base + W90, W90V);
        put32(base + W94, W94V);
        put32(base + W8C, W8CV);
        put32(base + OUT, 0xCAFEBABEu);
        run_c(REC);
        memcpy(want, base, PS1_RAM_SIZE);
        for (j = 0; j < 8 && w->ch[j].w; j++) {
            if (w->ch[j].w == 1) {
                want[REC + w->ch[j].off] = (u8)w->ch[j].val;
            } else {
                put16(want + REC + w->ch[j].off, w->ch[j].val);
            }
        }
        if (w->out) {
            put32(want + OUT, w->out);
        }
        ok = memcmp(ps1ram, want, PS1_RAM_SIZE) == 0;
        if (!ok) {
            fprintf(stderr, "Stg_step_animation_state row \"%s\"\n", w->name);
            diff_report(w->name, ps1ram, want);
        }
        FT_CHECK(ok);
        /* the model must give the same image as the literal row */
        memcpy(want, base, PS1_RAM_SIZE);
        model(want, REC, F_NONE);
        FT_CHECK(memcmp(want, ps1ram, PS1_RAM_SIZE) == 0);
        reject_flaws(REC);
    }

    /* 2. the grid: every mode (0..11 and 255) against restarts and every counter value from 0xFFFD (so the wrap) to 0x300; the record's window and the globals compared (and restored)
     * after each case, the whole image every 64th case (a stray store anywhere else shows there) */
    for (mode = 0; mode < 13; mode++) {
        u32 md = mode == 12 ? 255 : mode;

        fill_image(100 + mode);
        put32(base + W8C, 0x8C8C8C8Cu);
        put32(base + W90, 0x90909090u);
        put32(base + W94, 0x94949494u);
        put32(base + OUT, 0xCAFEBABEu);
        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(want, base, PS1_RAM_SIZE);
        for (k = 0; k < 0x303 + 3; k++) {
            u32 cnt = k < 3 ? 0xFFFD + k : k - 3; /* the counter before the call */
            u32 b;

            for (b = 0; b < 4; b++) {
                u32 d = b == 2 ? 0x80 + (cnt & 0x7F) : 0;
                u32 e = (cnt >> 2) % 13;
                u32 r = REC + 4 * (k % 16);
                int f;

                e = e == 12 ? 255 : e;
                set_rec(base, r, md, b == 0 ? 0 : (b == 1 ? 1 : (b == 2 ? 0x80 : 0x7F)), d, e, cnt);
                /* f00 all clear (a set-bit event shows), all set (a clear-bit event and the opening's clear show), every other case random */
                put16(base + r + BLK, b == 1 ? 0 : (b == 3 ? 0xFFFF : rng()));
                restore(ps1ram, r);
                restore(want, r);
                st05__Stg_step_animation_state((StgRec *)(ps1ram + r));
                model(want, r, F_NONE);
                FT_CHECK(window_equal(ps1ram, want, r));
                if (cases % 64 == 0) {
                    FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
                }
                for (f = F_NONE + 1; f < F_NFLAW; f++) {
                    restore(want, r);
                    model(want, r, (Flaw)f);
                    if (!window_equal(ps1ram, want, r)) {
                        rejected[f]++;
                    }
                }
                restore(want, r);
                restore(ps1ram, r);
                cases++;
            }
        }
    }
    /* 3. random fillings and flags, the whole image compared */
    for (k = 0; k < 600; k++) {
        u32 x = rng(), r = REC + 4 * ((x >> 4) % 0x400), md = (x & 15) < 10 ? (x & 15) : (rng() & 0xFF);
        u32 cnt = (rng() & 3) == 0 ? rng() & 0xFFFF : (u16)(EV[(rng() >> 3) % NEV].count - 1);
        int ok;

        fill_image(1000 + k);
        set_rec(base, r, md, (rng() & 3) == 0 ? 0 : (rng() & 0xFF), (rng() & 7) == 0 ? (rng() & 0xFF) : 0, rng() & 0xFF, cnt);
        put16(base + r + BLK, rng());
        ok = one_case("sweep", r, F_NONE, 1);
        FT_CHECK(ok);
        cases++;
        reject_flaws(r);
    }
    for (k = F_NONE + 1; k < F_NFLAW; k++) {
        if (rejected[k] == 0) {
            fprintf(stderr, "Stg_step_animation_state: flawed model %u (%s) was never rejected\n", (unsigned)k, FLAW_NAME[k]);
        }
        FT_CHECK(rejected[k] > 0);
    }
    FT_CHECK(cases > 800);

    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
