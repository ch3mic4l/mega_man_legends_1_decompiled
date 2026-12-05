/* DATA-OK: synthetic PS1-layout bytes, no game data.
 * ASM: f64=0x80, f00|=2; F9C4(r,r+3), draw/clear stores, 48E6C(r),
 * truncate height to +0x16 and shift its low half into +0x20; clear three
 * halfwords, install table, 22A8(r,0,0), then clear f09. No branches.
 * Every call checks the whole record and guards; callbacks dirty later stores. */
#include "functest.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st04__St04_init_north_gate_actor(StgRec *);
extern u8 St04_north_gate_actor_reach_box[];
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
    static const int order[] = {FTG_F9C4, FTG_8E6C, FTG_22A8};
    FT_CHECK(phase < 3 && kind == order[phase] && image_ok());
    FT_CHECK((void *)(intptr_t)a == ps1ram + REC && c == 0);
    FT_CHECK(b == (phase == 0 ? (long long)(intptr_t)(ps1ram + REC + 3) : 0));
    if (phase++ == 0) {
        for (unsigned i = 0x158; i < 0x160; i++) poke(i, (u8)(i ^ 0xA5));
        poke(0x64, 0x31); poke(0x00, 0x81); poke(0x78, 0x47);
        word(0x158, 0x02000200); word(0x15C, 0x42100200); word(0x78, 0);
    } else if (phase == 2) {
        for (unsigned i = 0; i < 4; i++) poke(0x20 + i, (u8)(0xC0 + i));
        poke(0x16, 0x37); poke(0x6E, 0x38); poke(0xB0, 0x39); poke(0xB2, 0x3A);
        poke(0x09, 0x3B); poke(0x78, 0x3C);
        half(0x16, (u16)height); word(0x20, height << 16);
        half(0x6E, 0); half(0xB0, 0); half(0xB2, 0); word(0x10, PS1_A(St04_north_gate_actor_reach_box));
    } else {
        poke(0x09, 0xA7); poke(0x6E, 0x55); poke(0x20, 0x56);
        expected[16 + 9] = 0;
    }
    return (s32)height;
}
void functest_st04_St04_init_north_gate_actor(void) {
    static const u32 heights[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x10000, 0x12348001, 0xFEDC7FFE, ~0u};
    ft_gen_hook = call;
    for (unsigned f = 0; f < 256; f++) for (unsigned h = 0; h < sizeof(heights)/sizeof(heights[0]); h++) {
        for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + f * 13 + h);
        expected[16] = (u8)f; expected[19] = (u8)(h * 31);
        memcpy(ps1ram + REC - 16, expected, WIN);
        expected[16] |= 2; half(0x64, 0x80); phase = 0; height = heights[h];
        st04__St04_init_north_gate_actor((StgRec *)(ps1ram + REC));
        FT_CHECK(phase == 3 && image_ok());
    }
    ft_gen_hook = NULL;
}
