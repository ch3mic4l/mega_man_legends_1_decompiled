/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, packet words and fixture addresses read from the asm. */
/* Equivalence test of the FUNCTIONAL `func_801091F0(spark, color)` and `func_80109294(spark, color)` of the st0a overlay (src/ovl/st0a/text_80108794.c; the C symbols of the PC build are
 * st0a__func_801091F0 and st0a__func_80109294), two spark packet fillers. Both take the next primitive from the real `func_8002D464` (cursor at scratchpad 0x70, count at 0x988FC, queue at 0xBE6D8: not
 * doubled; its effect on the count, the queue and the cursor is part of the expectation) and fill its words 1..9 (word 0 is left alone): [1] = color - step * 0x10101, [2] = fA (u16) | fC << 16,
 * [4] = fE (sign-extended), [6] = f8 (u16), [8] = 8; 801091F0 has [3] = 0x3D480040, [5] = 0x4E005F, [7] = 0x1F40, [9] = 0x1F5F; 80109294 reads the byte t = D_80116174[life >> 2] (life >= 0: a
 * negative life indexes before the table) and has [3] = t | 0x3D480000, [5] = (t + 0x1F) | 0x4E0000, [7] = t | 0x1F00, [9] = (t + 0x1F) | 0x1F00. The expectation is that model over the fixtures; the
 * whole of ps1ram (so a store anywhere else is seen) and the scratchpad are compared. Model-only controls (each must differ from the asm model on at least three cases, per function): the step
 * factor 0x10100, color + step * 0x10101, fA sign-extended, fA and fC swapped, fE as u16, f8 sign-extended, [8] = 9, [0] also written, a word written past [9], [3] and [7] swapped, [5] and [9]
 * swapped, [4] and [6] swapped, and for 801091F0 four constants changed, for 80109294 the table index life >> 3, end = t + 0x20, [5] with 0x2E0000, [9] from t instead of t + 0x1F. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__func_801091F0(u8 *spark, s32 color);
void st0a__func_80109294(u8 *spark, s32 color);
extern u8 D_80116174[];

#define COUNT 0x000988FCu
#define LIST 0x000BE6D8u
#define SPK 0x001F0000u    /* the spark record */
#define PKOFF 0x001F1000u  /* the first packet fixture, + 4 * (0..63) */
#define TBLN 0x2000u       /* table bytes reachable by life 0..0x7FFF */
#define NFLAW 16
#define NCASE 400

typedef struct {
    u32 count, cursor, listent;
    u32 pk[11]; /* the packet's words 0..10 (the 0x28-byte primitive and the word after it) */
} Out;

static u32 get32(const u8 *p, u32 off) {
    u32 v;

    memcpy(&v, p + off, 4);
    return v;
}
static void put32(u8 *p, u32 off, u32 v) { memcpy(p + off, &v, 4); }
static s32 gets16(const u8 *p, u32 off) {
    s16 v;

    memcpy(&v, p + off, 2);
    return v;
}
static u32 getu16(const u8 *p, u32 off) { return (u16)gets16(p, off); }

static void model(const u8 *ram, u32 cursor, u32 pkoff, s32 color, int fn, int flaw, Out *o) {
    const u8 *sp = ram + SPK;
    u32 step = sp[5], t, w[11], end; /* PS1-layout */
    s32 life = gets16(sp, 6);
    int i;

    for (i = 0; i < 11; i++) {
        w[i] = get32(ram, pkoff + 4 * (u32)i);
    }
    o->count = get32(ram, COUNT) + 1;
    o->cursor = cursor + 0x28;
    o->listent = cursor;
    w[1] = flaw == 1 ? color - step * 0x10100u : flaw == 2 ? color + step * 0x10101u : color - step * 0x10101u;
    w[2] = getu16(sp, 0xA) | ((u32)gets16(sp, 0xC) << 16);
    if (flaw == 3) {
        w[2] = (u32)gets16(sp, 0xA) | ((u32)gets16(sp, 0xC) << 16);
    } else if (flaw == 4) {
        w[2] = getu16(sp, 0xC) | ((u32)gets16(sp, 0xA) << 16);
    }
    w[4] = flaw == 5 ? getu16(sp, 0xE) : (u32)gets16(sp, 0xE);
    w[6] = flaw == 6 ? (u32)gets16(sp, 8) : getu16(sp, 8);
    w[8] = flaw == 7 ? 9u : 8u;
    if (fn == 0) {
        w[3] = flaw == 13 ? 0x3D480000u : 0x3D480040u;
        w[5] = flaw == 14 ? 0x2E005Fu : 0x4E005Fu;
        w[7] = flaw == 15 ? 0x1F00u : 0x1F40u;
        w[9] = flaw == 16 ? 0x1F1Fu : 0x1F5Fu;
    } else {
        t = D_80116174[(flaw == 13 ? life >> 3 : life >> 2)];
        end = t + (flaw == 14 ? 0x20u : 0x1Fu);
        w[3] = t | 0x3D480000u;
        w[5] = end | (flaw == 15 ? 0x2E0000u : 0x4E0000u);
        w[7] = t | 0x1F00u;
        w[9] = (flaw == 16 ? t : end) | 0x1F00u;
    }
    if (flaw == 8) {
        w[0] = 0;
    }
    if (flaw == 9) {
        w[10] = 0x55AA55AAu;
    }
    if (flaw == 10) {
        t = w[3];
        w[3] = w[7];
        w[7] = t;
    }
    if (flaw == 11) {
        t = w[5];
        w[5] = w[9];
        w[9] = t;
    }
    if (flaw == 12) {
        t = w[4];
        w[4] = w[6];
        w[6] = t;
    }
    memcpy(o->pk, w, sizeof w);
}

static void apply(u8 *ram, u8 *scr, u32 pkoff, const Out *o) {
    u32 oldcount = o->count - 1;
    int i;

    put32(ram, COUNT, o->count);
    put32(ram, LIST + 4 * oldcount, o->listent);
    put32(scr, 0x70, o->cursor);
    for (i = 0; i < 11; i++) {
        put32(ram, pkoff + 4 * (u32)i, o->pk[i]);
    }
}

void functest_st0a_func_801091F0(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE], fl_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x1091F0u;
    int diff[2][NFLAW + 1];
    int c, f, k, fn;

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    if (saved == NULL || exp == NULL || fl == NULL) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memset(diff, 0, sizeof diff);
    FT_CHECK((u32)((u8 *)D_80116174 - ps1ram) == 0x116174u); /* the overlay table's host address is its PS1 offset */
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (fn = 0; fn < 2; fn++) {
        for (c = 0; c < NCASE; c++) {
            u32 pkoff, cursor, count;
            s32 color;
            Out eo, fo;

            /* noise over the spark, the table, the queue and the packet fixtures */
            for (k = 0; k < 0x10; k += 4) {
                s = s * 1664525u + 1013904223u;
                put32(ps1ram, SPK + (u32)k, s);
            }
            for (k = 0; k < (int)TBLN; k += 4) {
                s = s * 1664525u + 1013904223u;
                put32(ps1ram, 0x116174u + (u32)k, s);
            }
            for (k = 0; k < 0x400; k += 4) {
                s = s * 1664525u + 1013904223u;
                put32(ps1ram, LIST + (u32)k, s);
            }
            for (k = 0; k < 0x200; k += 4) {
                s = s * 1664525u + 1013904223u;
                put32(ps1ram, PKOFF + (u32)k, s);
            }
            s = s * 1664525u + 1013904223u;
            ps1ram[SPK + 7] &= 0x7F; /* life >= 0 */
            if (c < 8) {
                ps1ram[SPK + 5] = (u8)(c == 0 ? 0 : c == 1 ? 0xFF : ps1ram[SPK + 5]);
                put32(ps1ram, SPK + 8, c == 2 ? 0 : c == 3 ? 0xFFFFFFFFu : get32(ps1ram, SPK + 8));
                put32(ps1ram, SPK + 0xC, c == 4 ? 0xFFFF8000u : c == 5 ? 0x00007FFFu : get32(ps1ram, SPK + 0xC));
            }
            count = (s >> 8) & 0xFFu;
            pkoff = PKOFF + 4 * ((s >> 20) & 0x3Fu);
            color = (s32)(s * 2654435761u);
            cursor = PS1_A(ps1ram + pkoff);
            put32(ps1ram, COUNT, count);
            *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = cursor;
            memcpy(fl, ps1ram, PS1_RAM_SIZE);
            memcpy(fl_scr, g_scratch, PS1_SCRATCH_SIZE);

            model(ps1ram, cursor, pkoff, color, fn, 0, &eo);
            memcpy(exp, fl, PS1_RAM_SIZE);
            memcpy(exp_scr, fl_scr, PS1_SCRATCH_SIZE);
            apply(exp, exp_scr, pkoff, &eo);
            for (f = 1; f <= NFLAW; f++) {
                model(ps1ram, cursor, pkoff, color, fn, f, &fo);
                if (memcmp(&fo, &eo, sizeof fo) != 0) {
                    diff[fn][f]++;
                }
            }
            if (fn == 0) {
                st0a__func_801091F0(ps1ram + SPK, color);
            } else {
                st0a__func_80109294(ps1ram + SPK, color);
            }
            FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
            FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);
            memcpy(ps1ram, saved, PS1_RAM_SIZE);
            memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        }
        for (f = 1; f <= NFLAW; f++) {
            FT_CHECK(diff[fn][f] >= 3);
        }
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(exp);
    free(fl);
}
