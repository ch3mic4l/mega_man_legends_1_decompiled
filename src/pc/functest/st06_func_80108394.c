/* DATA-OK: synthetic record/table. Assembly: bank, component setup, unsigned
 * descriptor byte +18, mode 0/1/2/default, optional animation, tail. Compare
 * full record images at each call; animation changes flags before mode-1 mask. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st06__func_80108394(StgRec *);
extern u32 D_80098844;
extern u8 D_80124978[];
#define REC 0x140000u
#define SIZE 0x580u
#define TAB 0x150000u
#define DESC 0x151000u
static u8 expected[SIZE];
static unsigned calls, selected, row, pending;
static void p16(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static void p32(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static void poke(unsigned o, u8 v) { expected[o] = ps1ram[REC + o] = v; }
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    calls++;
    if (pending == 0) {
        FT_CHECK(kind == FTG_F9C4 && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(3, (u8)(selected ^ 0xF3)); poke(0x15E, 0xF1); poke(0x37D, 0xA1);
        p32(0x158, 0x02000200); p32(0x15C, 0x200); p16(0x15E, 0x4210);
        p16(0x54, 0); p16(0x58, 0); p32(0x64, 0); p32(0x44, 0); p32(0x48, 0);
        p16(0x348, 0x10E); p32(0x34C, 0); p32(0x350, 0); p32(0x35C, 0); p32(0x360, 0); p16(0x37C, 0);
        pending = 1;
    } else if (pending == 1) {
        unsigned value = (u8)(row * 71 + 0x80);
        FT_CHECK(kind == FTG_6478 && (void *)(intptr_t)a == ps1ram + REC + 0x36C && b == 0 && (u32)c == (u32)-96); /* PS1-layout */
        poke(3, (u8)selected); poke(2, (u8)row); poke(0x37E, 0xD7); poke(0x349, 0xF7);
        p16(0x37E, 300); p32(0x78, PS1_A(D_80124978)); p16(0x6E, value); p16(0xB0, value); p16(0xB2, value); p32(0x10, 0);
        if (selected < 3) {
            expected[8] = 1; expected[9] = selected == 0 ? 0 : selected + 1; p16(0xA, 0); pending = 2;
        } else pending = 3;
    } else if (pending == 2) {
        FT_CHECK(kind == FTG_22A8 && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(3, (u8)(selected ^ 0xFF)); poke(0x348, 0xD3); poke(0x349, 0xF7);
        if (selected == 1) p16(0x348, 0xF6D3);
        pending = 3;
    } else {
        FT_CHECK(pending == 3 && kind == FTG_ST06_8520 && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(8, 0xDA); poke(0x15E, 0xBC); pending = 4;
    }
    return 0;
}
void functest_st06_func_80108394(void) {
    u8 saved[SIZE], saved_tab[0x3000], table_image[0x3000]; u32 saved_root = D_80098844;
    unsigned s, i, j;
    memcpy(saved, ps1ram + REC, SIZE); memcpy(saved_tab, ps1ram + TAB, sizeof(saved_tab));
    D_80098844 = PS1_KSEG0_BASE + TAB;
    memset(ps1ram + TAB, 0xC6, sizeof(saved_tab));
    for (i = 0; i < 256; i++) {
        u32 address = PS1_KSEG0_BASE + DESC + i * 32;
        memcpy(ps1ram + TAB + i * 4, &address, 4);
        ps1ram[DESC + i * 32 + 0x18] = (u8)(i * 71 + 0x80);
    }
    memcpy(table_image, ps1ram + TAB, sizeof(table_image));
    ft_gen_hook = hook;
    for (s = 0; s < 256; s++) for (j = 0; j < 4; j++) {
        selected = s; row = (s * 17 + j * 61) & 255;
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 41 + s * 13 + j * 73);
        expected[2] = (u8)(row ^ 0xFF); expected[3] = (u8)(s ^ 0x7D);
        memcpy(ps1ram + REC, expected, SIZE); expected[0] |= 2;
        calls = pending = 0; st06__func_80108394((StgRec *)(ps1ram + REC));
        FT_CHECK(pending == 4 && calls == (s < 3 ? 4u : 3u));
        FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
        FT_CHECK(D_80098844 == PS1_KSEG0_BASE + TAB && memcmp(ps1ram + TAB, table_image, sizeof(table_image)) == 0);
    }
    ft_gen_hook = NULL; D_80098844 = saved_root;
    memcpy(ps1ram + REC, saved, SIZE); memcpy(ps1ram + TAB, saved_tab, sizeof(saved_tab));
}
