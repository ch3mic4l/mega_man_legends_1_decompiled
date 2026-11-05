/* DATA-OK: synthetic PS1-layout bytes, no game data.
 * ASM: clear f54/f58, f64=0x40, f00|=2; F9C4(r,NULL), draw stores
 * and f78 table; 48E6C(r), truncated/shifted height and all remaining
 * halfword/word/byte resets including the sub-record. No branches.
 * Full images and guards are checked at both calls and return. */
#include "functest.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st0c__func_80105794(StgRec *);
extern u8 D_8010D65C[];
#define REC 0x140010u
#define WIN 0x420u
static u8 expected[WIN];
static unsigned phase;
static u32 height;
static void half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static int image_ok(void) { return memcmp(ps1ram + REC - 16, expected, WIN) == 0; }
static void poke(unsigned off, u8 v) { expected[16 + off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    static const int order[] = {FTG_F9C4, FTG_8E6C};
    FT_CHECK(phase < 2 && kind == order[phase] && image_ok());
    FT_CHECK((void *)(intptr_t)a == ps1ram + REC && c == 0);
    FT_CHECK(b == 0);
    if (phase++ == 0) {
        for (unsigned i = 0; i < 0x400; i++) poke(i, (u8)(i * 43 + height));
        word(0x158, 0x02000200); word(0x15C, 0x42100200);
        word(0x78, PS1_A(D_8010D65C));
    } else {
        poke(0x16, 0x37); poke(0x6E, 0x38); poke(0xB0, 0x39); poke(0xB2, 0x3A);
        poke(0x09, 0x3B); poke(0x78, 0x3C);
        half(0x16, (u16)height); word(0x20, height << 16);
        half(0x360, 0xA); half(0x44, 0x80);
        half(0x6E, 0); half(0xB0, 0); half(0xB2, 0); word(0x10, 0);
        half(0x362, 0); half(0x364, 0); expected[16 + 0x74] = 0;
        word(0x348, 0); word(0x34C, 0); half(0x46, 0); half(0x48, 0);
        word(0x350, 0); word(0x354, 0x80); expected[16 + 9] = expected[16 + 0xC] = 0;
    }
    return (s32)height;
}
void functest_st0c_func_80105794(void) {
    static const u32 heights[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x12348001, 0xFEDC7FFE, ~0u};
    ft_gen_hook = call;
    for (unsigned f = 0; f < 256; f++) for (unsigned h = 0; h < sizeof(heights)/sizeof(heights[0]); h++) {
        for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + f * 13 + h);
        expected[16] = (u8)f; expected[19] = (u8)(h * 31);
        memcpy(ps1ram + REC - 16, expected, WIN);
        expected[16] |= 2; half(0x54, 0); half(0x58, 0); half(0x64, 0x40); phase = 0; height = heights[h];
        st0c__func_80105794((StgRec *)(ps1ram + REC));
        FT_CHECK(phase == 2 && image_ok());
    }
    ft_gen_hook = NULL;
}
