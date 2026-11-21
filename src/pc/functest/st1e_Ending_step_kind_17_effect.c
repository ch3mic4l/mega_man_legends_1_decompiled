/* DATA-OK: synthetic bytes only. Assembly model for st1e Ending_step_kind_17_effect:
 * f08 == 0: F9C4(r,0), words +158/+15C, 22A8(r,1,0), reread/increment f08.
 * Always 30150(r+1C,r+14), 2488(r), then C8CC(r,32,2AB,0) iff reread f00 & 2.
 * Complete guarded images at call boundaries verify all stores and their ordering
 * relative to calls; hook writes test reloads and preservation of callee changes. */
#include "functest.h"
#include "wraps.h"
#include "objhdr.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st1e__Ending_step_kind_17_effect(ObjHdr *);
#define BASE 0x140000u
#define SIZE 0x220u
#define R (ps1ram + BASE + 0x10)
static u8 expected[SIZE];
static unsigned pending, change;
static u8 *e(void) { return expected + 0x10; }
static void word(unsigned off, u32 v) { memcpy(e() + off, &v, 4); }
static void poke(unsigned off, u8 v) { R[off] = e()[off] = v; }
static void image(void) { FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0); }
static long long call(int kind, long long a, long long b, long long c) {
    image();
    if (kind == FTG_30150) {
        FT_CHECK(pending == 2 && (void *)(intptr_t)a == R + 0x1C && (void *)(intptr_t)b == R + 0x14);
        poke(0x1D, e()[0x1D] ^ 0xA5); pending = 3; return 0;
    }
    FT_CHECK((void *)(intptr_t)a == R);
    if (kind == FTG_F9C4) {
        FT_CHECK(pending == 0 && b == 0);
        if (change) poke(8, 0xFE);
        poke(0x15E, 0x55);
        word(0x158, 0x02000200); word(0x15C, 0x42100200); pending = 1;
    } else if (kind == FTG_22A8) {
        FT_CHECK(pending == 1 && b == 1 && c == 0);
        if (change) poke(8, 0xFF);
        poke(0x15F, 0x76); e()[8]++; pending = 2;
    } else if (kind == FTG_2488) {
        FT_CHECK(pending == 3);
        if (change) poke(0, e()[0] ^ 2);
        poke(0x159, e()[0x159] ^ 0x87);
        pending = e()[0] & 2 ? 4 : 5;
    } else {
        FT_CHECK(kind == FTG_C8CC && pending == 4 && b == 0x32 && c == 0x2AB);
        poke(0xAC, 0x9D); pending = 5;
    }
    return 0;
}
void functest_st1e_Ending_step_kind_17_effect(void) {
    static const u8 states[] = {0, 1, 0x80, 0xFF};
    static const u8 flags[] = {0, 1, 2, 0xFD, 0xFF};
    unsigned i, j, k;
    u8 saved[SIZE];
    memcpy(saved, ps1ram + BASE, SIZE);
    ft_gen_hook = call;
    for (change = 0; change < 2; change++) for (i = 0; i < sizeof(states); i++) for (j = 0; j < sizeof(flags); j++) {
        for (k = 0; k < SIZE; k++) expected[k] = (u8)(k * 37 + i * 13 + j * 7);
        e()[8] = states[i]; e()[0] = flags[j];
        memcpy(ps1ram + BASE, expected, SIZE);
        pending = states[i] == 0 ? 0 : 2;
        st1e__Ending_step_kind_17_effect((ObjHdr *)R);
        FT_CHECK(pending == 5); image();
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + BASE, saved, SIZE);
}
