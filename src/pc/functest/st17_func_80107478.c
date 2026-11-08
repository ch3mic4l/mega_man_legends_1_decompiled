/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values read by hand from the asm. */
/* Equivalence test of the 32-byte FUNCTIONAL table helpers `f(rec, i)` of st17 (func_80107478, func_80107498, func_801084C4, func_801084E4, func_801098B4,
 * func_801098D4: src/ovl/st17/text_8010702C.c, text_80109334.c) and st1a (func_80111F40, func_80111F60, func_80117910, func_80117930: src/ovl/st1a/text_8010C530.c,
 * text_80113460.c). The asm of each, with a byte pair B and a word offset W of its own:
 *   byte rec+B = 0; v = the word TAB[i] (i shifted left by 2 and added to the table, so i is signed); byte rec+B+1 = 0; word rec+W = v.
 * Shapes: (B 4, W 8) 80107478, 801084C4, 801098B4; (B 6, W 0xC) 80107498, 801084E4, 801098D4; (B 8, W 0) 80111F40, 80117910; (B 0xA, W 4) 80111F60, 80117930.
 * The members of one shape have the same asm but for the table (the run_cases below).
 * Expectations: `model()` replays the asm on a copy of ps1ram; the whole image must equal the C's. Model-only controls (each must differ from the asm on at least three
 * cases): byte B+1 left alone, byte B left alone, the word from TAB[i + 1], the word at W + 4, i scaled by 2, the word stored as a halfword. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"

void st17__func_80107478(u8 *, s32);
void st17__func_80107498(u8 *, s32);
void st17__func_801084C4(u8 *, s32);
void st17__func_801084E4(u8 *, s32);
void st17__func_801098B4(u8 *, s32);
void st17__func_801098D4(u8 *, s32);
void st1a__func_80111F40(StgRec *, s32);
void st1a__func_80111F60(StgRec *, s32);
void st1a__func_80117910(StgRec *, s32);
void st1a__func_80117930(StgRec *, s32);

extern u32 D_8011B618[], D_8011B63C[], D_8011B820[], D_8011B83C[], D_8011BACC[], D_8011BAEC[];
extern u32 D_80132164[], D_801321B8[], D_80132B2C[], D_80132BAC[];

#define REC 0x001F0000u
#define NFLAW 7
#define NCASE 400

typedef void Fn(u8 *rec, s32 i);

static void w_7478(u8 *r, s32 i) { st17__func_80107478(r, i); }
static void w_7498(u8 *r, s32 i) { st17__func_80107498(r, i); }
static void w_84C4(u8 *r, s32 i) { st17__func_801084C4(r, i); }
static void w_84E4(u8 *r, s32 i) { st17__func_801084E4(r, i); }
static void w_98B4(u8 *r, s32 i) { st17__func_801098B4(r, i); }
static void w_98D4(u8 *r, s32 i) { st17__func_801098D4(r, i); }
static void w_1F40(u8 *r, s32 i) { st1a__func_80111F40((StgRec *)r, i); }
static void w_1F60(u8 *r, s32 i) { st1a__func_80111F60((StgRec *)r, i); }
static void w_7910(u8 *r, s32 i) { st1a__func_80117910((StgRec *)r, i); }
static void w_7930(u8 *r, s32 i) { st1a__func_80117930((StgRec *)r, i); }

static u32 rd32(const u8 *p) {
    return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24;
}

static void wr32(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
    p[2] = (u8)(v >> 16);
    p[3] = (u8)(v >> 24);
}

/* the asm on the image `ram`, flaw 0 = the asm; `tab` is the table's ps1ram offset */
static void model(u8 *ram, u32 tab, u32 b, u32 w, s32 i, int flaw) {
    s32 t = i * (flaw == 5 ? 2 : 4) + (flaw == 3 ? 4 : 0);
    u32 v = rd32(ram + tab + (ptrdiff_t)t);
    u32 wo = w + (flaw == 4 ? 4u : 0u);

    if (flaw != 2)
        ram[REC + b] = 0;
    if (flaw != 1)
        ram[REC + b + 1] = 0;
    if (flaw == 6) {
        ram[REC + wo] = (u8)v;
        ram[REC + wo + 1] = (u8)(v >> 8);
    } else {
        wr32(ram + REC + wo, v);
    }
}

static void run_case(Fn *fn, const u32 *table, u32 b, u32 w, u32 seed) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u32 tab = (u32)((const u8 *)table - ps1ram);
    u32 s = seed;
    int diff[NFLAW] = {0};
    int c, f, k, neg = 0;

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    FT_CHECK(tab < PS1_RAM_SIZE - 0x100u);
    if (saved == NULL || exp == NULL || fl == NULL || tab >= PS1_RAM_SIZE - 0x100u) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < NCASE; c++) {
        s32 i;

        for (k = -24; k < 100; k++) { /* table entries -6..24: noise */
            s = s * 1664525u + 1013904223u;
            ps1ram[tab + (ptrdiff_t)k] = (u8)(s >> 16);
        }
        for (k = 0; k < 0x14; k++) {
            s = s * 1664525u + 1013904223u;
            ps1ram[REC + (u32)k] = (u8)(s >> 16) | 1; /* never zero, so a skipped clear shows */
        }
        s = s * 1664525u + 1013904223u;
        i = (s32)((s >> 16) % 26u) - 5;
        neg += i < 0;

        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        model(exp, tab, b, w, i, 0);
        for (f = 1; f < NFLAW; f++) {
            memcpy(fl, ps1ram, PS1_RAM_SIZE);
            model(fl, tab, b, w, i, f);
            if (memcmp(fl, exp, PS1_RAM_SIZE) != 0)
                diff[f]++;
        }

        fn(ps1ram + REC, i);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f < NFLAW; f++)
        FT_CHECK(diff[f] >= 3);
    FT_CHECK(neg >= 20);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(fl);
}

void functest_st17_func_80107478(void) { run_case(w_7478, D_8011B618, 4, 8, 0x107478u); }
void functest_st17_func_80107498(void) { run_case(w_7498, D_8011B63C, 6, 0xC, 0x107498u); }
void functest_st17_func_801084C4(void) { run_case(w_84C4, D_8011B820, 4, 8, 0x1084C4u); }
void functest_st17_func_801084E4(void) { run_case(w_84E4, D_8011B83C, 6, 0xC, 0x1084E4u); }
void functest_st17_func_801098B4(void) { run_case(w_98B4, D_8011BACC, 4, 8, 0x1098B4u); }
void functest_st17_func_801098D4(void) { run_case(w_98D4, D_8011BAEC, 6, 0xC, 0x1098D4u); }
void functest_st1a_func_80111F40(void) { run_case(w_1F40, D_80132164, 8, 0, 0x111F40u); }
void functest_st1a_func_80111F60(void) { run_case(w_1F60, D_801321B8, 0xA, 4, 0x111F60u); }
void functest_st1a_func_80117910(void) { run_case(w_7910, D_80132B2C, 8, 0, 0x117910u); }
void functest_st1a_func_80117930(void) { run_case(w_7930, D_80132BAC, 0xA, 4, 0x117930u); }
