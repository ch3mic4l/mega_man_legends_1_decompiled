/* DATA-OK: synthetic bytes and descriptors. Assembly model checks the stage
 * halfword bank selection, kind 0/1/other branches, exact sub-record store
 * widths, unsigned descriptor height, animation and tail in that order. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "memmap.h"
#include <stdint.h>
#include <string.h>
void st0a__func_801094F8(u8 *);
extern u8 Game_stage[];
extern u32 D_80098844; /* stored descriptor-table address word, as in the PC fixtures */
extern u8 D_80116188[];
#define REC 0x140000u
#define SIZE 0x580u
#define TAB 0x150000u
#define DESC 0x151000u
static u8 expected[SIZE];
static unsigned calls, selected, row, bank_kind;
static void p16(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static void p32(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static void poke(unsigned o, u8 v) { expected[o] = ps1ram[REC + o] = v; }
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    if (calls == 0) {
        FT_CHECK(kind == (int)bank_kind && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(3, (u8)selected); poke(0x15E, 0xD2); poke(0x44, 0xC3);
        p32(0x158, 0x03000300); p32(0x15C, 0x300);
        expected[0x332] = 8; p16(0x310, 2); p16(0x312, 9);
        p16(0x32C, 0); p32(0x2F0, 0); p32(0x2F4, 0); p16(0x314, 4);
        expected[0x338] = expected[0x33B] = expected[0x33C] = expected[0x336] = 0;
        expected[0x330] = expected[0x331] = 0; p16(0x328, 0);
        if (selected == 1) p16(0x44, 0xA0);
        p16(0x32A, 0);
    } else if (calls == 1) {
        unsigned value = (u8)(row * 71 + 0x80) * 16;
        FT_CHECK(kind == FTG_6478 && (void *)(intptr_t)a == ps1ram + REC + 0x300 && b == 11 && (u32)c == (u32)-96); /* PS1-layout */
        poke(2, (u8)row); poke(0xAC, 0xF1); poke(0xAD, 0xB2); poke(0x15F, 0xC3);
        expected[0xAC] = 0; expected[8] = 1; p16(0x15E, 0x4210);
        expected[0xAD] = expected[9] = expected[0x74] = 0;
        p32(0x78, PS1_A(D_80116188)); p16(0x6E, value); p16(0xB0, value); p16(0xB2, value);
    } else if (calls == 2) {
        FT_CHECK(kind == FTG_2304 && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(8, 0xFA); poke(0xAC, 0xEF); poke(0x15E, 0xBC);
    } else {
        FT_CHECK(calls == 3 && kind == FTG_346C && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(9, 0xDE); poke(0x32C, 0x7B);
    }
    calls++;
    return 0;
}
void functest_st0a_func_801094F8(void) {
    static const u16 stages[] = {0, 9, 10, 11, 0x10A, 0xFFFF};
    u8 saved[SIZE], saved_tab[0x3000], table_image[0x3000], saved_stage[2]; u32 saved_root = D_80098844;
    unsigned s, k, i;
    memcpy(saved, ps1ram + REC, SIZE); memcpy(saved_tab, ps1ram + TAB, sizeof(saved_tab)); memcpy(saved_stage, Game_stage, 2);
    D_80098844 = PS1_KSEG0_BASE + TAB; memset(ps1ram + TAB, 0xC6, sizeof(saved_tab));
    for (i = 0; i < 256; i++) {
        u32 address = PS1_KSEG0_BASE + DESC + i * 32;
        memcpy(ps1ram + TAB + i * 4, &address, 4); ps1ram[DESC + i * 32 + 8] = (u8)(i * 71 + 0x80);
    }
    memcpy(table_image, ps1ram + TAB, sizeof(table_image));
    ft_gen_hook = hook; ft_solsw100_entry_wrap = 1;
    for (s = 0; s < sizeof(stages)/sizeof(*stages); s++) for (k = 0; k < 256; k++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 41 + s * 13 + k * 73);
        selected = k; row = (k * 17 + s * 61) & 255; expected[2] = (u8)(row ^ 0xFF); expected[3] = (u8)(k ^ 0xF3);
        memcpy(ps1ram + REC, expected, SIZE); memcpy(Game_stage, &stages[s], 2);
        p16(0x54, 0); p16(0x58, 0); expected[0] |= 2;
        bank_kind = stages[s] == 10 ? FTG_SOLSW100_F9EC : FTG_F9C4; calls = 0;
        st0a__func_801094F8(ps1ram + REC);
        FT_CHECK(calls == 4 && memcmp(ps1ram + REC, expected, SIZE) == 0);
        FT_CHECK(D_80098844 == PS1_KSEG0_BASE + TAB && memcmp(Game_stage, &stages[s], 2) == 0);
        FT_CHECK(memcmp(ps1ram + TAB, table_image, sizeof(table_image)) == 0);
    }
    ft_gen_hook = NULL; ft_solsw100_entry_wrap = 0; D_80098844 = saved_root;
    memcpy(ps1ram + REC, saved, SIZE); memcpy(ps1ram + TAB, saved_tab, sizeof(saved_tab)); memcpy(Game_stage, saved_stage, 2);
}
