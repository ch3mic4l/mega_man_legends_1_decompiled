/* DATA-OK: synthetic table words and record bytes. PS1-layout.
 * Assembly: F9C4 -> 6478(group+0x24, table byte 0xF, -0x60) -> one of two height
 * probes by f03 low 7 bits -> 22A8. The second table lookup reloads kind,
 * signed selector and global root after 6478. Check every store at calls and
 * return; the final f15E store must follow 22A8. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st13__func_801119CC(StgRec *);
extern u32 D_8009884C;
extern u8 D_8011860C[];
#define BASE 0x140000u
#define WIN 0x580u
#define DATA 0x120000u
#define DSIZE 0x5000u
static u8 expected[WIN];
static unsigned calls, seed, bank;
static u8 kind_byte, selector, flags;
static s32 height;
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u8 table_byte(unsigned off) {
    return ps1ram[DATA + 0x2000 + bank * 0x1000 + expected[2] * 16 + (s8)expected[0xD] * 16 + off];
}
static void perturb(void) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] ^= (u8)(i * 19 + seed * 7 + calls);
    memcpy(ps1ram + BASE, expected, WIN);
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, WIN) == 0);
    FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE + (calls == 1 ? 0x504 : 0));
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4 && b == 0 && c == 0);
        calls++; perturb();
        expected[2] = ps1ram[BASE + 2] = kind_byte; expected[0xD] = ps1ram[BASE + 0xD] = selector;
        put32(0x158, 0x02000200); put32(0x15C, 0x200); put16(0x4E0, 0x2E);
        put32(0x4E4, 0); put32(0x4E8, 0); put32(0x4F4, 0); put32(0x4F8, 0);
        return 0;
    }
    if (calls == 1) {
        FT_CHECK(kind == FTG_6478 && b == table_byte(0xF) && (u32)c == (u32)-0x60);
        calls++; perturb(); bank = 1;
        D_8009884C = PS1_A(ps1ram + DATA + 0x400);
        expected[2] = ps1ram[BASE + 2] = (u8)(kind_byte ^ 0x43);
        expected[0xD] = ps1ram[BASE + 0xD] = (u8)(selector ^ 0xA5);
        expected[3] = ps1ram[BASE + 3] = flags;
        put32(0x514, 0); put32(0x518, 0); memcpy(expected + 0x51C, expected + 0x1A, 2);
        put32(0x78, PS1_A(D_8011860C)); put32(0x10, 0);
        put16(0x6E, (u32)table_byte(8) << 4); put16(0xB0, (u32)table_byte(8) << 4); put16(0xB2, (u32)table_byte(8) << 4);
        return 0;
    }
    if (calls == 2) {
        FT_CHECK(kind == ((flags & 0x7F) ? FTG_8E6C : FTG_49448) && b == 0 && c == 0);
        calls++; perturb();
        put16(0x51E, (u16)height); put16(0x16, (u16)height); put32(0x20, (u32)height << 16);
        expected[8] = 1; expected[9] = (flags & 0x7F) ? 0 : 1; put16(0xA, 0);
        return height;
    }
    FT_CHECK(calls == 3 && kind == FTG_22A8 && b == ((flags & 0x7F) ? 0 : 1) && c == 0);
    calls++; perturb(); put16(0x15E, 0x4210); return 0;
}
void functest_st13_func_801119CC(void) {
    static const u32 heights[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x12345678, 0xFFFF8001u, 0xFFFF0000u};
    u8 saved[WIN], data_saved[DSIZE], data_expected[DSIZE];
    FtGenHook *old = ft_gen_hook; FtProbeRec *oldprobe = ft_hook_func_80048E6C;
    u32 oldroot = D_8009884C; unsigned k, s, i, b;
    memcpy(saved, ps1ram + BASE, WIN); memcpy(data_saved, ps1ram + DATA, DSIZE);
    for (i = 0; i < DSIZE; i++) ps1ram[DATA + i] = (u8)(i * 29 + (i >> 5) * 17);
    for (b = 0; b < 2; b++) for (k = 0; k < 256; k++) {
        u32 address = PS1_A(ps1ram + DATA + 0x2000 + b * 0x1000 + k * 16);
        memcpy(ps1ram + DATA + b * 0x400 + k * 4, &address, 4);
    }
    memcpy(data_expected, ps1ram + DATA, DSIZE);
    ft_gen_hook = hook; ft_hook_func_80048E6C = NULL;
    for (k = 0; k < 256; k++) for (s = 0; s < 256; s++) {
        seed = k + s; kind_byte = (u8)k; selector = (u8)s; flags = (u8)(k + s); height = (s32)heights[(k + s) % 8]; bank = 0;
        D_8009884C = PS1_A(ps1ram + DATA);
        for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + seed * 13 + (i >> 4));
        expected[0] = (u8)k; memcpy(ps1ram + BASE, expected, WIN);
        put16(0x54, 0); put16(0x58, 0); put32(0x64, 0); expected[0] |= 2; calls = 0;
        st13__func_801119CC((StgRec *)(ps1ram + BASE));
        FT_CHECK(calls == 4 && memcmp(ps1ram + BASE, expected, WIN) == 0);
        FT_CHECK(D_8009884C == PS1_A(ps1ram + DATA + 0x400));
        FT_CHECK(memcmp(ps1ram + DATA, data_expected, DSIZE) == 0);
    }
    ft_gen_hook = old; ft_hook_func_80048E6C = oldprobe; D_8009884C = oldroot;
    memcpy(ps1ram + BASE, saved, WIN); memcpy(ps1ram + DATA, data_saved, DSIZE);
}
