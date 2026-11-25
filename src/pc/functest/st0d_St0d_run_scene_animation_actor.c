/* DATA-OK: synthetic record/table bytes. PS1-layout offsets follow the asm:
 * copy +14..2B to +2C..43, +54..5B to +5C..63, fAC to fAD; dispatch
 * 390C(rec, scene address, sub), then 3CB8. Reread fAC/fAD: unequal -> 22A8(rec, u8 fAC,
 * 0), equal -> 2488(rec). Check full images and ordered calls. */
#include "functest.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "runtime.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st0d__St0d_run_scene_animation_actor(ObjHdr *);
extern u8 D_800C4C48[];
#define REC 0x140000u
#define WIN 0x600u
static u8 expected[WIN];
static unsigned step, mode, seed;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(expected, ps1ram + REC, WIN) == 0 && (u8 *)(intptr_t)a == ps1ram + REC);
    if (step == 0) {
        FT_CHECK(kind == FTG_ST0D_390C && (u32)b == PS1_A(D_800C4C48) && (u8 *)(intptr_t)c == ps1ram + REC + 0x4E0);
        poke(0x14, (u8)(seed ^ 0x81)); poke(0x54, (u8)(seed ^ 0x92));
        poke(0x2C, 0xB6); poke(0x5C, 0xC7);
        if (mode != 0) poke(0xAC, (u8)(seed + 1));
    } else if (step == 1) {
        FT_CHECK(kind == FTG_ST0D_3CB8 && (u8 *)(intptr_t)b == ps1ram + REC + 0x4E0 && c == 0);
        if (mode == 2) poke(0xAC, expected[0xAD]);
        if (mode == 3) { poke(0xAD, (u8)(expected[0xAC] ^ 0x80)); poke(0xAC, (u8)(seed ^ 0xFF)); }
        poke(0x4E2, (u8)(expected[0x4E2] ^ 0xF3));
        poke(0x4E3, (u8)(expected[0x4E3] ^ 0xA7));
        poke(0x34, 0xA7); poke(0x55, 0xA8);
    } else {
        FT_CHECK(step == 2);
        if (expected[0xAC] == expected[0xAD]) FT_CHECK(kind == FTG_2488 && b == 0 && c == 0);
        else {
            FT_CHECK(kind == FTG_22A8 && b == expected[0xAC] && c == 0);
        }
        poke(0xAD, 0x73); poke(0x3C, 0x74);
    }
    step++;
    return 0;
}
void functest_st0d_St0d_run_scene_animation_actor(void) {
    static const u16 hs[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x80F3, 0xA7F3};
    u8 saved[WIN];
    FtGenHook *oldhook = ft_gen_hook;
    unsigned i, n, m, h;
    memcpy(saved, ps1ram + REC, WIN);
    ft_gen_hook = call;
    for (n = 0; n < 256; n++) for (m = 0; m < 4; m++) for (h = 0; h < sizeof hs / sizeof hs[0]; h++) {
        seed = n; mode = m;
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 43 + n * 17 + h * 11 + (i >> 3));
        expected[8] = (u8)n; expected[0xAC] = (u8)n;
        expected[0xAD] = (u8)(n ^ 0x80); put16(0x4E2, hs[h]);
        memcpy(ps1ram + REC, expected, WIN);
        memcpy(expected + 0x2C, expected + 0x14, 0x18);
        memcpy(expected + 0x5C, expected + 0x54, 8); expected[0xAD] = expected[0xAC]; step = 0;
        st0d__St0d_run_scene_animation_actor((ObjHdr *)(ps1ram + REC));
        FT_CHECK(step == 3 && memcmp(expected, ps1ram + REC, WIN) == 0);
    }
    ft_gen_hook = oldhook;
    memcpy(ps1ram + REC, saved, WIN);
}
