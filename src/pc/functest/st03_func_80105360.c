/* DATA-OK: synthetic records and descriptor table. Expectations follow the asm:
 * bank/component/ground/animation/allocation order, all mode arms, signed-byte
 * nonzero allocation gate, NULL/success, child stores and final tint. Complete
 * parent/child images at call boundaries; callbacks change values later reread. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st03__func_80105360(StgRec *);
extern u32 D_80098844;
#define REC 0x140000u
#define CHILD 0x148000u
#define SIZE 0x580u
#define TAB 0x150000u
#define DESC 0x151000u
static u8 expected[SIZE], child[SIZE];
static unsigned pending, calls, selected, row, gate, alloc_ok, variant;
static s32 height;
static void p16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }
static void p32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static u16 g16(u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void poke(unsigned o, u8 v) { expected[o] = ps1ram[REC + o] = v; }
static void after_animation(void) {
    p16(expected, 0xA, 0); expected[3] &= 15;
    if (expected[0xC]) pending = 4;
    else { p16(expected, 0x15E, 0x4210); pending = 5; }
}
static void select_animation(void) {
    static const int anim[] = {0, 1, 12, 10, 0, 37};
    static const u8 mode[] = {0, 14, 13, 16, 15, 11};
    unsigned nibble = expected[3] >> 4;
    expected[8] = 1;
    if (nibble >= 6) { after_animation(); return; }
    expected[9] = mode[nibble];
    if (nibble == 3 || nibble == 4) {
        expected[0] &= 0xFD;
        p16(expected, 0x348, (g16(expected, 0x348) & 0xFFF9) | 0x20);
        if (nibble == 4) expected[0xD] = 0;
    }
    pending = 3;
    /* Save only the expected argument; the selector is read again after this call. */
    row = (unsigned)anim[nibble];
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    FT_CHECK(memcmp(ps1ram + CHILD, child, SIZE) == 0);
    calls++;
    if (pending == 0) {
        FT_CHECK(kind == FTG_F9C4 && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(3, (u8)(selected ^ 0xA0)); poke(0xC, (u8)gate);
        p32(expected, 0x158, 0x02000200); p32(expected, 0x15C, 0x200); p16(expected, 0x348, 14);
        p32(expected, 0x34C, 0); p32(expected, 0x350, 0); p32(expected, 0x35C, 0); p32(expected, 0x360, 0);
        pending = 1;
    } else if (pending == 1) {
        unsigned value = (u8)(((selected * 17 & 255) * 71) + 0x80);
        FT_CHECK(kind == FTG_6478 && (void *)(intptr_t)a == ps1ram + REC + 0x36C && b == 0 && (u32)c == (u32)-96); /* PS1-layout */
        poke(3, (u8)selected); poke(2, (u8)(selected * 17)); poke(0x349, 0xD7);
        p32(expected, 0x37C, 0x7FFFFFFF); p32(expected, 0x78, 0);
        p16(expected, 0x6E, value); p16(expected, 0xB0, value); p16(expected, 0xB2, value);
        if ((selected & 0xF0) != 0x50) pending = 2;
        else { select_animation(); }
    } else if (pending == 2) {
        FT_CHECK(kind == FTG_8E6C && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(3, (u8)(selected ^ (variant ? 0x70 : 0)));
        p16(expected, 0x16, (u16)height); p32(expected, 0x20, (u32)height << 16);
        select_animation(); return height;
    } else {
        FT_CHECK(pending == 3 && kind == FTG_22A8 && (void *)(intptr_t)a == ps1ram + REC && b == row && c == 0);
        poke(3, (u8)(selected ^ 0xF5)); poke(0xC, (u8)gate); poke(0xA, 0xF1); poke(0xB, 0xC7);
        after_animation();
    }
    return 0;
}
static u8 *allocate(void) {
    unsigned o;
    FT_CHECK(pending == 4 && memcmp(ps1ram + REC, expected, SIZE) == 0);
    FT_CHECK(memcmp(ps1ram + CHILD, child, SIZE) == 0); calls++;
    poke(0x15E, 0x9F); poke(0x14, 0xFE); poke(0x15, 0x7F); poke(0x16, 0x10); poke(0x17, 0x80);
    p32(expected, 0x380, alloc_ok ? PS1_KSEG0_BASE + CHILD : 0);
    if (alloc_ok) {
        child[0] = 1; child[2] = 6; child[3] = 0x80;
        p16(child, 0x14, g16(expected, 0x14)); p16(child, 0x16, (u16)(g16(expected, 0x16) - 100)); p16(child, 0x18, g16(expected, 0x18));
        for (o = 0; o < 3; o++) p32(child, 0x1C + 4 * o, (u32)g16(child, 0x14 + 2 * o) << 16);
        child[8] = 4; p32(child, 0x9C, 32); p32(child, 0xA0, 16);
    }
    p16(expected, 0x15E, 0x4210); pending = 5;
    return alloc_ok ? ps1ram + CHILD : NULL;
}
void functest_st03_func_80105360(void) {
    static const u8 gates[] = {0, 1, 0x10, 0x80, 0xFF};
    static const s32 heights[] = {0, -32768, 0x7FFF, 0x12345678};
    u8 saved[SIZE], saved_child[SIZE], saved_tab[0x3000], table_image[0x3000]; u32 saved_root = D_80098844;
    unsigned s, g, h, v, a, i;
    memcpy(saved, ps1ram + REC, SIZE); memcpy(saved_child, ps1ram + CHILD, SIZE); memcpy(saved_tab, ps1ram + TAB, sizeof(saved_tab));
    D_80098844 = PS1_KSEG0_BASE + TAB; memset(ps1ram + TAB, 0xC6, sizeof(saved_tab));
    for (i = 0; i < 256; i++) { u32 address = PS1_KSEG0_BASE + DESC + i * 32; memcpy(ps1ram + TAB + 4 * i, &address, 4); ps1ram[DESC + i * 32 + 8] = (u8)(i * 71 + 0x80); }
    memcpy(table_image, ps1ram + TAB, sizeof(table_image));
    ft_gen_hook = hook; ft_hook_func_80031518 = allocate;
    for (s = 0; s < 256; s++) for (g = 0; g < sizeof(gates); g++)
        for (h = 0; h < sizeof(heights)/sizeof(*heights); h++) for (v = 0; v < 2; v++) for (a = 0; a < 2; a++) {
            for (i = 0; i < SIZE; i++) { expected[i] = (u8)(i * 41 + s * 13 + g * 73); child[i] = (u8)(i * 31 + h * 17 + v * 71); }
            expected[3] = (u8)(s ^ (v ? 0x90 : 0)); expected[0xC] = (u8)(s * 31 + g);
            memcpy(ps1ram + REC, expected, SIZE); memcpy(ps1ram + CHILD, child, SIZE);
            expected[0] |= 2;
            if ((expected[3] & 0xF0) != 0x50) { p16(expected, 0x54, 0); p16(expected, 0x58, 0); p16(expected, 0x56, ((u32)expected[0xC] << 9) & 0xE00); }
            p32(expected, 0x64, 0); expected[0xC] &= 0xF0;
            selected = s; gate = gates[g]; height = heights[h]; variant = v; alloc_ok = a; calls = pending = 0;
            st03__func_80105360((StgRec *)(ps1ram + REC));
            FT_CHECK(pending == 5 && calls >= 2 && calls <= 5);
            FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0 && memcmp(ps1ram + CHILD, child, SIZE) == 0);
            FT_CHECK(D_80098844 == PS1_KSEG0_BASE + TAB && memcmp(ps1ram + TAB, table_image, sizeof(table_image)) == 0);
        }
    ft_gen_hook = NULL; ft_hook_func_80031518 = NULL; D_80098844 = saved_root;
    memcpy(ps1ram + REC, saved, SIZE); memcpy(ps1ram + CHILD, saved_child, SIZE); memcpy(ps1ram + TAB, saved_tab, sizeof(saved_tab));
}
