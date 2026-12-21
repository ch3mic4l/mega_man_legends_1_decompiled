/* DATA-OK: test file, not game data (record offsets and synthetic values only). */
/* Equivalence test of st17's St17_step_multi_phase_scene_actor (src/ovl/st17/multi_phase_actor.c; the C symbol of the PC build is
 * st17__St17_step_multi_phase_scene_actor), written for m7-stgapply69 r1, whose repair replaced the function's pad array and its
 * counter locals by plain `cursor->f00++` stores. The expectation is `model()` below, read from the original asm instruction by
 * instruction (the 13-entry jump table on the record byte f09, 0x80100268 in the matching build), independent of the C:
 *   A(n) = Stg_start_first_script_cursor_e: cursor bytes +0xE = 0, +0xC = 0, +0xD = 0xFF, word +4 = St17_first_script_cursor_scripts_e[n];
 *   B(n) = Stg_start_second_script_cursor_e: cursor bytes +0x11 = 0, +0xF = 0, +0x10 = 0xFF, word +8 = St17_second_script_cursor_scripts_e[n];
 *   step = record byte f09 + 1. The scene record's byte +9 (lbu) and word +0x10 (lw, compared whole) select the calls; the record's
 *   bytes fA4 (lbu) and fA7 (lb, signed) gate cases 0, 8, 10 and 3; the cursor halfword +0 (lh, signed) is the counter of cases 3 / 6.
 * The two callees run for real (they are C of the same overlay); their tables are seeded with distinct words. Every combination of
 * f09 (0..12 and three values past the table), fA4, fA7, the scene byte, the scene word (each compared constant, its neighbours, and
 * values with high bits set, since the compare is a full word) and the counter (both limits, their neighbours, the halfword extremes)
 * runs from the same random cursor bytes; the record, scene, cursor and table windows are compared after each call, and all of ps1ram
 * every 1,024th case. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "runtime.h"

#include <string.h>

void st17__St17_step_multi_phase_scene_actor(StgRec *obj, void *scene, void *cur);

#define REC 0x00170000u
#define SCENE 0x00170400u
#define CUR 0x00170800u
#define WIN 0x00170000u /* the record, scene and cursor window */
#define WIN_LEN 0x900u
#define TAB_A 0x0011B954u /* St17_first_script_cursor_scripts_e: A's script table */
#define TAB_B 0x0011B978u /* St17_second_script_cursor_scripts_e: B's script table */
#define TAB_WIN 0x0011B940u
#define TAB_LEN 0x80u

static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u32 rs = 0x1F2E3D4Cu;

static u32 rng(void) {
    rs ^= rs << 13;
    rs ^= rs >> 17;
    rs ^= rs << 5;
    return rs;
}

static u32 get32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}

static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }

static s16 get16(const u8 *p) {
    s16 v;

    memcpy(&v, p, 2);
    return v;
}

static void put16(u8 *p, s16 v) { memcpy(p, &v, 2); }

/* Stg_start_first_script_cursor_e and Stg_start_second_script_cursor_e, from their asm */
static void call_a(u8 *ram, unsigned n) {
    u8 *c = ram + CUR;

    c[0xE] = 0; /* PS1-layout */
    c[0xC] = 0; /* PS1-layout */
    c[0xD] = 0xFF; /* PS1-layout */
    put32(c + 4, get32(ram + TAB_A + n * 4)); /* PS1-layout */
}

static void call_b(u8 *ram, unsigned n) {
    u8 *c = ram + CUR;

    c[0x11] = 0; /* PS1-layout */
    c[0xF] = 0; /* PS1-layout */
    c[0x10] = 0xFF; /* PS1-layout */
    put32(c + 8, get32(ram + TAB_B + n * 4)); /* PS1-layout */
}

/* the original asm, case by case (the jump table on f09; f09 >= 13 returns at once) */
static void model(u8 *ram) {
    u8 *r = ram + REC, *s = ram + SCENE, *c = ram + CUR;
    u8 sf09 = s[9]; /* PS1-layout */
    s32 f10 = (s32)get32(s + 0x10); /* PS1-layout */
    s16 v;
    int step = 0;

    switch (r[9]) { /* PS1-layout */
    case 0:
        if (r[0xA4] == 14) { /* PS1-layout */
            r[0xAD] = 0xFF; /* PS1-layout */
            put16(c + 2, 14); /* PS1-layout */
            step = 1;
        }
        break;
    case 1:
        r[0xAD] = 0xFF; /* PS1-layout */
        if (sf09 != 0) {
            break;
        }
        switch (f10) {
        case 20: call_b(ram, 1); break;
        case 40: call_b(ram, 11); break;
        case 95: call_b(ram, 0); break;
        case 120: call_a(ram, 1); call_b(ram, 10); break;
        case 140: call_b(ram, 1); break;
        case 150: call_b(ram, 10); break;
        case 200: call_b(ram, 1); break;
        case 220: call_a(ram, 3); call_b(ram, 2); step = 1; break;
        }
        break;
    case 2:
        if (sf09 == 1 && f10 == 1) {
            r[0xAC] = 10; /* PS1-layout */
            put16(c + 2, 0); /* PS1-layout */
            call_a(ram, 2);
            call_b(ram, 6);
            step = 1;
        }
        break;
    case 3:
        if ((s8)r[0xA7] == -1) { /* PS1-layout */
            v = get16(c);
            if (v < 30) {
                put16(c, (s16)(v + 1));
            } else {
                put16(c, 0);
                step = 1;
            }
        }
        break;
    case 4:
        r[0xAC] = 11; /* PS1-layout */
        put16(c + 2, 0); /* PS1-layout */
        call_a(ram, 0);
        call_b(ram, 11);
        step = 1;
        break;
    case 5:
        if (sf09 == 2) {
            if (f10 == 25) {
                call_b(ram, 11);
            } else if (f10 == 10) {
                call_a(ram, 8);
                call_b(ram, 4);
            } else if (f10 == 48) {
                call_b(ram, 4);
            }
        } else if (sf09 == 4 && f10 == 1) {
            r[0xAC] = 12; /* PS1-layout */
            put16(c + 2, 0); /* PS1-layout */
            call_a(ram, 2);
            call_b(ram, 12);
            step = 1;
        }
        break;
    case 6:
        r[0xAD] = 0xFF; /* PS1-layout */
        v = get16(c);
        if (v < 10) {
            put16(c, (s16)(v + 1));
        } else {
            call_a(ram, 4);
            put16(c, 0);
            step = 1;
        }
        break;
    case 7:
        if (sf09 == 4) {
            switch (f10) {
            case 85: call_a(ram, 2); call_b(ram, 5); break;
            case 25: call_b(ram, 1); break;
            case 55: call_b(ram, 12); break;
            case 125: call_b(ram, 12); break;
            case 195: call_b(ram, 1); break;
            }
        } else if (sf09 == 5 && f10 == 1) {
            r[0xAC] = 13; /* PS1-layout */
            put16(c + 2, 0); /* PS1-layout */
            call_a(ram, 5);
            call_b(ram, 7);
            step = 1;
        }
        break;
    case 8:
        if (r[0xA4] == 14) { /* PS1-layout */
            r[0xAD] = 0xFF; /* PS1-layout */
            put16(c + 2, 14); /* PS1-layout */
            call_a(ram, 7);
            call_b(ram, 13);
            step = 1;
        }
        break;
    case 9:
        r[0xAD] = 0xFF; /* PS1-layout */
        switch (f10) {
        case 100: call_b(ram, 7); break;
        case 50: call_a(ram, 5); call_b(ram, 7); break;
        case 60: call_b(ram, 13); break;
        case 120: call_a(ram, 7); call_b(ram, 13); step = 1; break;
        }
        break;
    case 10:
        if (r[0xA4] == 32) { /* PS1-layout */
            r[0xAD] = 0xFF; /* PS1-layout */
            put16(c + 2, 32); /* PS1-layout */
            step = 1;
        }
        break;
    case 11:
        r[0xAD] = 0xFF; /* PS1-layout */
        if (f10 == 170) {
            call_a(ram, 5);
            call_b(ram, 7);
        } else if (f10 == 200) {
            call_a(ram, 7);
            call_b(ram, 13);
            step = 1;
        }
        break;
    case 12:
        if (f10 == 243) {
            call_a(ram, 5);
            call_b(ram, 8);
        }
        break;
    }
    if (step) {
        r[9] = (u8)(r[9] + 1); /* PS1-layout */
    }
}

void functest_st17_St17_step_multi_phase_scene_actor(void) {
    static const u8 f09s[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 0xFF};
    static const u8 a4s[] = {14, 32, 0, 15};
    static const u8 a7s[] = {0xFF, 0xFE, 0, 0x7F};
    static const u8 sf09s[] = {0, 1, 2, 3, 4, 5, 6};
    static const s32 f10s[] = {1, 10, 20, 25, 40, 48, 50, 55, 60, 85, 95, 100, 120, 125, 140, 150, 170, 195, 200, 220, 243,
                               0, -1, 2, 121, 119, 0x10001, 0x100000F3, 0x7FFFFFFF, -120, -0x7FFFFF38};
    static const s16 f00s[] = {0, 9, 10, 11, 29, 30, 31, -1, -32768, 0x7FFF};
    unsigned i1, i2, i3, i4, i5, i6, k;
    unsigned long n = 0;

    memcpy(saved, ps1ram, sizeof saved);
    for (k = 0; k < TAB_LEN; k += 4) {
        put32(ps1ram + TAB_WIN + k, 0x5A150000u + k * 0x101u); /* synthetic words: the callees only copy them */
    }
    for (k = 0; k < WIN_LEN; k++) {
        ps1ram[WIN + k] = (u8)rng();
    }
    memcpy(expected, ps1ram, sizeof expected);
    for (i1 = 0; i1 < sizeof f09s; i1++)
    for (i2 = 0; i2 < sizeof a4s; i2++)
    for (i3 = 0; i3 < sizeof a7s; i3++)
    for (i4 = 0; i4 < sizeof sf09s; i4++)
    for (i5 = 0; i5 < sizeof f10s / sizeof f10s[0]; i5++)
    for (i6 = 0; i6 < sizeof f00s / sizeof f00s[0]; i6++) {
        u8 *r = ps1ram + REC, *s = ps1ram + SCENE, *c = ps1ram + CUR;

        /* fresh cursor and record bytes for each case, then the inputs */
        for (k = 0; k < 0x14; k++) {
            c[k] = (u8)rng();
        }
        r[0xAC] = (u8)rng(); /* PS1-layout */
        r[0xAD] = (u8)rng(); /* PS1-layout */
        r[9] = f09s[i1]; /* PS1-layout */
        r[0xA4] = a4s[i2]; /* PS1-layout */
        r[0xA7] = a7s[i3]; /* PS1-layout */
        s[9] = sf09s[i4]; /* PS1-layout */
        put32(s + 0x10, (u32)f10s[i5]); /* PS1-layout */
        put16(c, f00s[i6]);
        memcpy(expected + WIN, ps1ram + WIN, WIN_LEN);
        model(expected);
        st17__St17_step_multi_phase_scene_actor((StgRec *)r, s, c);
        FT_CHECK(memcmp(ps1ram + WIN, expected + WIN, WIN_LEN) == 0);
        FT_CHECK(memcmp(ps1ram + TAB_WIN, expected + TAB_WIN, TAB_LEN) == 0);
        if ((n++ & 1023) == 0) {
            FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
        }
    }
    FT_CHECK(memcmp(ps1ram, expected, sizeof expected) == 0);
    memcpy(ps1ram, saved, sizeof saved);
}
