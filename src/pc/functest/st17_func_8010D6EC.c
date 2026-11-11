/* DATA-OK: synthetic record, counter record and wave table; no game data.
 * PS1-layout: assembly model of st17 func_8010D6EC, the 0xC0-step counter ramp. State 0
 * (both f09 bytes, the 0x40 early return), every switch case and its neighbours, the signed
 * f18 < 0xC0 test, the 0xC0 latch, the 0x40/0x3F restart and the lh/sra-6 wave. Each call to
 * func_8010ECD4 / func_8010EE0C is checked against the full pre-call image, and the callees
 * alter f18, f14, f1C, f140 and f144 to test the asm's reloads.
 * Its sibling func_8010D908 (the 0x100-step ramp) shares the doubles: model_d908 below. */
#include "functest.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st17__func_8010D6EC(StgRec *, void *);
void st17__func_8010D908(StgRec *, void *);
void __real_st17__func_8010EFC8(StgRec *, StgRec *, s32);
void __real_st17__func_8010ECD4(StgRec *, void *);
void __real_st17__func_8010EE0C(StgRec *, StgRec *, s32);
#define BASE 0x140000u
#define SIZE 0x300u
#define C 0x100u        /* the counter record */
#define TAB 0xBBCF8u    /* D_800BBCF8, 64 halfwords */
#define RESET (-1)
#define PICK (-2)
#define PICK24 (-3)  /* func_8010EFC8 */
typedef struct { int id; long long a, b, c; u8 image[SIZE]; } Call;
static u8 expected[SIZE]; static Call calls[4];
static unsigned count, seen, seed; static int active;
static void p16(u8 *p, unsigned o, u32 v) { u16 h = (u16)v; memcpy(p + o, &h, 2); }
static u32 g16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void p32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static u32 g32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }
static long long ptr(unsigned off) { return (long long)(intptr_t)(ps1ram + BASE + off); }
/* What the n-th stub call changes; applied to the model image and to RAM alike. */
static void effect(u8 *p, unsigned n) {
    static const u16 f18[] = {0xC0, 0x40, 0x41, 0x80, 0xBF, 0xC1, 0xFFFF, 0x8000};
    unsigned h = (seed * 0x9E3779B1u + n * 0x85EBCA6Bu) >> 7;
    if (h & 1) p16(p, C + 0x18, f18[(h >> 8) & 7]);
    if (h & 2) p32(p, C + 0x144, (h & 4) ? 0 : 0x10000u);
    if (h & 8) p[C + 0x140] ^= 4;
    if (h & 0x10) p16(p, C + 0x14, g16(p, C + 0x14) ^ 0x40);
    if (h & 0x20) p16(p, C + 0x1C, h >> 12);
}
static void logcall(int id, long long a, long long b, long long c) {
    Call *p = &calls[count]; FT_CHECK(count < 4);
    if (count >= 4) return;
    p->id = id; p->a = a; p->b = b; p->c = c; memcpy(p->image, expected, SIZE);
    effect(expected, count++);
}
static void consume(int id, long long a, long long b, long long c) {
    FT_CHECK(seen < count);
    if (seen < count) {
        Call *p = &calls[seen];
        FT_CHECK(id == p->id && a == p->a && b == p->b && c == p->c);
        FT_CHECK(memcmp(ps1ram + BASE, p->image, SIZE) == 0);
    }
    effect(ps1ram + BASE, seen++);
}
void st17__func_8010ECD4(StgRec *obj, void *ctr) {
    if (active) consume(RESET, (intptr_t)obj, (intptr_t)ctr, 0);
    else __real_st17__func_8010ECD4(obj, ctr);
}
void st17__func_8010EE0C(StgRec *obj, StgRec *src, s32 sel) {
    if (active) consume(PICK, (intptr_t)obj, (intptr_t)src, sel);
    else __real_st17__func_8010EE0C(obj, src, sel);
}
void st17__func_8010EFC8(StgRec *obj, StgRec *src, s32 sel) {
    if (active) consume(PICK24, (intptr_t)obj, (intptr_t)src, sel);
    else __real_st17__func_8010EFC8(obj, src, sel);
}
static void model(void) {
    u8 *e = expected; int sel = -1; s32 f, y;
    if (e[0xA] == 0) { /* PS1-layout */
        u32 py, fl;
        p32(e, C + 0x144, 0);
        /* PS1-layout: +9 the kind byte, C + 0x13C/0x13D the two counters */
        if (e[9] == 7) e[C + 0x13C]++; else e[C + 0x13D]++;
        py = g16(e, 0x16); fl = g16(e, C + 0x14);
        p16(e, C + 0x18, 0); p16(e, C + 0x1C, py);
        if (fl & 0x40) { p16(e, C + 0x14, fl | 1); return; }
        /* PS1-layout: +0xA is the step byte */
        e[0xA]++;
    }
    f = (s16)g16(e, C + 0x18);
    if (f < 0xC0) {
        if (f == 0x14 || f == 0x74) sel = 0;
        else if (f == 0x28 || f == 0x88) sel = 1;
        else if (f == 0x3C || f == 0x9C) sel = 2;
        p16(e, C + 0x18, g16(e, C + 0x18) + 1);
    } else {
        p16(e, C + 0x18, 0);
        logcall(RESET, ptr(0), ptr(C), 0);
    }
    if (sel != -1) logcall(PICK, ptr(0), ptr(C), sel);
    if ((s16)g16(e, C + 0x18) == 0xC0) {
        u8 b = e[C + 0x140];
        if (!(b & 4) && g32(e, C + 0x144)) e[C + 0x140] = b | 4;
    }
    if ((g16(e, C + 0x14) & 0x40) && !(g16(e, C + 0x18) & 0x3F)) {
        u32 fl = g16(e, C + 0x14);
        p16(e, C + 0x18, 0); p16(e, C + 0x14, fl | 1);
    }
    y = (s32)g16(e, C + 0x1C) + ((s16)g16(ps1ram, TAB + (g16(e, C + 0x18) & 0x3F) * 2) >> 6);
    p16(e, 0x16, (u32)y); p32(e, 0x20, (u32)y << 16);
}
void functest_st17_func_8010D6EC(void) {
    static const u16 f18s[] = {0x14, 0x28, 0x3C, 0x74, 0x88, 0x9C, 0x13, 0x15, 0x27, 0x29, 0x3B, 0x3D, 0x73, 0x75,
                               0x87, 0x89, 0x9B, 0x9D, 0, 0x3F, 0x40, 0x7F, 0xBF, 0xC0, 0xC1, 0x7FFF, 0x8000, 0xFFFF};
    static const u8 states[] = {0, 1, 0xFF};
    static const u16 f14s[] = {0, 0x40, 0x41, 0xFFBF, 0xFFFF};
    static const u32 f144s[] = {0, 1, (1u << 31)};
    u8 saved[SIZE], tab[0x80];
    unsigned i, s, k, j;
    memcpy(saved, ps1ram + BASE, SIZE); memcpy(tab, ps1ram + TAB, sizeof(tab));
    for (i = 0; i < 64; i++) p16(ps1ram, TAB + i * 2, (i * 0x1C3Bu) ^ (i & 1 ? 0x8001u : 0x2A));
    active = 1;
    for (i = 0; i < sizeof(f18s) / sizeof(f18s[0]); i++)
        for (s = 0; s < 3; s++)
            for (k = 0; k < 5; k++)
                for (j = 0; j < 24; j++) {
                    unsigned n;
                    seed = i * 1000 + s * 100 + k * 30 + j;
                    for (n = 0; n < SIZE; n++) expected[n] = (u8)(n * 43 + seed * 31 + (n >> 3));
                    expected[0xA] = states[s]; expected[9] = (j & 1) ? 7 : (u8)(7 ^ (j >> 1));
                    p16(expected, C + 0x18, f18s[i]); p16(expected, C + 0x14, f14s[k]);
                    p32(expected, C + 0x144, f144s[j % 3]);
                    expected[C + 0x140] = (j & 2) ? 4 : (u8)(0xFB & seed);
                    if (j & 4) expected[C + 0x13C] = expected[C + 0x13D] = 0xFF;
                    memcpy(ps1ram + BASE, expected, SIZE);
                    count = seen = 0; model();
                    st17__func_8010D6EC((StgRec *)(ps1ram + BASE), ps1ram + BASE + C);
                    FT_CHECK(seen == count && memcmp(ps1ram + BASE, expected, SIZE) == 0);
                }
    active = 0;
    memcpy(ps1ram + BASE, saved, SIZE); memcpy(ps1ram + TAB, tab, sizeof(tab));
}
/* func_8010D908's asm: state 0 (step byte +0xA): load pos.y (+0x16), the byte C+0x13E and C+0x14; store C+0x18 = 0, C+0x1C = pos.y,
 * C+0x13E + 1; with mask 0x40 of the loaded C+0x14 store it | 1 and return, else step + 1. Then f = (s16)C+0x18: f < 0x100: when
 * f < 0xC0 and the signed remainder f % 24 is 0, sel = f / 24 (truncated, so -24 gives -1: no call); C+0x18 reloaded + 1; else
 * C+0x18 = 0 and func_8010ECD4(obj, ctr). sel != -1: func_8010EFC8(obj, ctr, sel). Mask 0x40 of C+0x14 (reloaded) and C+0x18 & 0x3F
 * zero: C+0x18 = 0, C+0x14 | 1. Then the lh/sra-6 wave of D_800BBCF8 on C+0x1C into pos.y and +0x20 (<< 16). */
static void model_d908(void) {
    u8 *e = expected; s32 sel = -1, f, y;
    if (e[0xA] == 0) { /* PS1-layout: +0xA the step byte, C+0x13E the counter byte */
        u32 py = g16(e, 0x16), fl = g16(e, C + 0x14);
        p16(e, C + 0x18, 0); p16(e, C + 0x1C, py); e[C + 0x13E]++;
        if (fl & 0x40) { p16(e, C + 0x14, fl | 1); return; }
        e[0xA]++; /* PS1-layout: the step byte */
    }
    f = (s16)g16(e, C + 0x18);
    if (f < 0x100) {
        if (f < 0xC0 && f % 24 == 0) sel = (s16)(f / 24);
        p16(e, C + 0x18, g16(e, C + 0x18) + 1);
    } else {
        p16(e, C + 0x18, 0);
        logcall(RESET, ptr(0), ptr(C), 0);
    }
    if (sel != -1) logcall(PICK24, ptr(0), ptr(C), sel);
    if ((g16(e, C + 0x14) & 0x40) && !(g16(e, C + 0x18) & 0x3F)) {
        u32 fl = g16(e, C + 0x14);
        p16(e, C + 0x18, 0); p16(e, C + 0x14, fl | 1);
    }
    y = (s32)g16(e, C + 0x1C) + ((s16)g16(ps1ram, TAB + (g16(e, C + 0x18) & 0x3F) * 2) >> 6);
    p16(e, 0x16, (u32)y); p32(e, 0x20, (u32)y << 16);
}
void functest_st17_func_8010D908(void) {
    /* every multiple of 24 below 0xC0 and its neighbours, the 0xC0 and 0x100 bounds, negative multiples (-24: sel -1, no call) */
    static const u16 f18s[] = {0, 1, 0x17, 0x18, 0x19, 0x30, 0x48, 0x60, 0x78, 0x90, 0xA8, 0xA9, 0xBF, 0xC0, 0xC1, 0xD8, 0xFF,
                               0x100, 0x101, 0x3F, 0x40, 0x7FFF, 0x8000, 0xFFE8, 0xFFD0, 0xFFFF, 0xFF00};
    static const u8 states[] = {0, 1, 0xFF};
    static const u16 f14s[] = {0, 0x40, 0x41, 0xFFBF, 0xFFFF};
    u8 saved[SIZE], tab[0x80];
    unsigned i, s, k, j;
    memcpy(saved, ps1ram + BASE, SIZE); memcpy(tab, ps1ram + TAB, sizeof(tab));
    for (i = 0; i < 64; i++) p16(ps1ram, TAB + i * 2, (i * 0x2D17u) ^ (i & 1 ? 0x8003u : 0x51));
    active = 1;
    for (i = 0; i < sizeof(f18s) / sizeof(f18s[0]); i++)
        for (s = 0; s < 3; s++)
            for (k = 0; k < 5; k++)
                for (j = 0; j < 12; j++) {
                    unsigned n;
                    seed = 7 + i * 1000 + s * 100 + k * 30 + j;
                    for (n = 0; n < SIZE; n++) expected[n] = (u8)(n * 41 + seed * 29 + (n >> 4));
                    expected[0xA] = states[s];
                    p16(expected, C + 0x18, f18s[i]); p16(expected, C + 0x14, f14s[k]);
                    if (j & 4) expected[C + 0x13E] = 0xFF;
                    memcpy(ps1ram + BASE, expected, SIZE);
                    count = seen = 0; model_d908();
                    st17__func_8010D908((StgRec *)(ps1ram + BASE), ps1ram + BASE + C);
                    FT_CHECK(seen == count && memcmp(ps1ram + BASE, expected, SIZE) == 0);
                }
    active = 0;
    memcpy(ps1ram + BASE, saved, SIZE); memcpy(ps1ram + TAB, tab, sizeof(tab));
}
