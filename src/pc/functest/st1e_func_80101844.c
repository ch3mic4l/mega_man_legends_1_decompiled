/* DATA-OK: synthetic records. Assembly model for st1e func_80101844:
 * initialize only at f08 == 0, then independently dispatch f09 == 0/nonzero
 * and state(+A) == 0/nonzero. The animation call precedes a reloaded byte increment.
 * Always 30150, 2488, and conditionally C8CC after the flags reload.
 * Guarded full images at every call check stores, call order and callee effects. */
#include "functest.h"
#include "wraps.h"
#include "objhdr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st1e__func_80101844(ObjHdr *);
#define BASE 0x140000u
#define SIZE 0x220u
#define R (ps1ram + BASE + 0x10)
static u8 expected[SIZE];
static unsigned pending, change;
static u8 *e(void) { return expected + 0x10; }
static void word(unsigned off, u32 v) { memcpy(e() + off, &v, 4); }
static void poke(unsigned off, u8 v) { R[off] = e()[off] = v; }
static void image(void) { FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0); }
static void dispatch(void) { pending = e()[0xA] == 0 ? 1 : 2; }
static long long call(int kind, long long a, long long b, long long c) {
    image();
    if (kind == FTG_30150) {
        FT_CHECK(pending == 2 && (void *)(intptr_t)a == R + 0x1C && (void *)(intptr_t)b == R + 0x14);
        poke(0x1F, e()[0x1F] ^ 0xA5); pending = 3; return 0;
    }
    FT_CHECK((void *)(intptr_t)a == R);
    if (kind == FTG_F9C4) {
        FT_CHECK(pending == 0 && b == 0);
        if (change) { poke(8, 0xFF); poke(9, e()[9] ^ 0x80); poke(0xA, e()[0xA] ^ 1); }
        word(0x158, 0x02000200); word(0x15C, 0x42100200); e()[8]++; dispatch();
    } else if (kind == FTG_22A8) {
        FT_CHECK(pending == 1 && b == (e()[9] != 0) && c == 0);
        if (change) poke(0xA, 0xFF);
        poke(0x15F, 0x96); e()[0xA]++; pending = 2;
    } else if (kind == FTG_2488) {
        FT_CHECK(pending == 3);
        if (change) poke(0, e()[0] ^ 2);
        poke(0x159, e()[0x159] ^ 0x67); pending = e()[0] & 2 ? 4 : 5;
    } else {
        FT_CHECK(kind == FTG_C8CC && pending == 4 && b == 0x32 && c == 0x2AB);
        poke(0xAD, 0x9D); pending = 5;
    }
    return 0;
}
void functest_st1e_func_80101844(void) {
    static const u8 values[] = {0, 1, 0x80, 0xFF};
    static const u8 flags[] = {0, 1, 2, 0xFD, 0xFF};
    unsigned i, j, k, l, n;
    u8 saved[SIZE];
    memcpy(saved, ps1ram + BASE, SIZE);
    ft_gen_hook = call;
    for (change = 0; change < 2; change++) for (i = 0; i < sizeof(values); i++)
    for (j = 0; j < sizeof(values); j++) for (k = 0; k < sizeof(values); k++) for (l = 0; l < sizeof(flags); l++) {
        for (n = 0; n < SIZE; n++) expected[n] = (u8)(n * 37 + i * 13 + j * 7 + k * 11 + l);
        e()[8] = values[i]; e()[9] = values[j]; e()[0xA] = values[k]; e()[0] = flags[l];
        memcpy(ps1ram + BASE, expected, SIZE);
        dispatch(); if (values[i] == 0) pending = 0;
        st1e__func_80101844((ObjHdr *)R);
        FT_CHECK(pending == 5); image();
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + BASE, saved, SIZE);
}
