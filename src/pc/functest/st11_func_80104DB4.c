/* DATA-OK: synthetic PS1-layout records and descriptor tables.
 * ASM: unsigned stage halfword chooses F9EC only for 10, else F9C4;
 * initialize draw/sub fields; only f03==1 sets f44=0xA0. 6478(sub+18,11,-96)
 * precedes the reloaded descriptor+8 byte scaled by 16, animation 2304(r,0,0)
 * and 346C(r). Exercise all kind/type bytes and stage boundary/high bytes;
 * compare complete guarded images at every call and preserve callee stores. */
#include "functest.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st11__func_80104DB4(StgRec *);
extern u32 D_80098844;
extern u8 Game_stage[], D_8010A410[];
#define REC 0x140010u
#define WIN 0x420u
#define TABA 0x150000u
#define TABB 0x150400u
#define ROWS 0x160000u
static u8 expected[WIN];
static unsigned phase, kind_byte, type_byte;
static u16 stage;
static void half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static int image_ok(void) { return memcmp(ps1ram + REC - 16, expected, WIN) == 0; }
static void poke(unsigned off, u8 v) { expected[16 + off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok());
    if (phase == 0) {
        FT_CHECK(kind == (stage == 10 ? FTG_SOLSW100_F9EC : FTG_F9C4));
        FT_CHECK((void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        for (unsigned i = 0; i < 0x400; i++) poke(i, (u8)(i * 43 + kind_byte));
        poke(3, (u8)kind_byte);
        word(0x158, 0x03000300); word(0x15C, 0x300);
        expected[16 + 0x332] = 8; half(0x310, 2); half(0x312, 9);
        half(0x32C, 0); word(0x2F0, 0); word(0x2F4, 0); half(0x314, 4);
        expected[16 + 0x338] = expected[16 + 0x33B] = expected[16 + 0x33C] = 0;
        expected[16 + 0x336] = expected[16 + 0x330] = expected[16 + 0x331] = 0;
        half(0x328, 0); half(0x32A, 0);
        if (kind_byte == 1) half(0x44, 0xA0);
    } else if (phase == 1) {
        FT_CHECK(kind == FTG_6478 && (void *)(intptr_t)a == ps1ram + REC + 0x300 && b == 0xB && c == (u32)-0x60);
        D_80098844 = PS1_A(ps1ram + TABB); poke(2, (u8)type_byte); poke(3, (u8)(kind_byte ^ 0xA5));
        poke(0xAC, 0x46); poke(0xAD, 0x47); poke(0x15E, 0x48); poke(0x44, 0x49);
        expected[16 + 0xAC] = 0; expected[16 + 8] = 1; half(0x15E, 0x4210);
        expected[16 + 0xAD] = expected[16 + 9] = expected[16 + 0x74] = 0;
        word(0x78, PS1_A(D_8010A410));
        half(0x6E, (u16)((u8)(type_byte ^ 0x95) * 16));
        half(0xB0, (u16)((u8)(type_byte ^ 0x95) * 16));
        half(0xB2, (u16)((u8)(type_byte ^ 0x95) * 16));
    } else {
        FT_CHECK((phase == 2 && kind == FTG_2304) || (phase == 3 && kind == FTG_346C));
        FT_CHECK((void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(0xAC, 0x7F); poke(0x158, (u8)(0xA0 + phase)); poke(8, (u8)(0xB0 + phase));
    }
    phase++;
    return 0;
}
void functest_st11_func_80104DB4(void) {
    static const u16 stages[] = {0, 9, 10, 11, 0x10A, 0x800A, 0xFF0A, 0xFFFF};
    u32 saved_table = D_80098844;
    u8 saved_stage[2]; memcpy(saved_stage, Game_stage, 2);
    for (unsigned i = 0; i < 256; i++) {
        u32 a = PS1_A(ps1ram + ROWS + (i ^ 0x55) * 0x20), b = PS1_A(ps1ram + ROWS + i * 0x20);
        memcpy(ps1ram + TABA + i * 4, &a, 4); memcpy(ps1ram + TABB + i * 4, &b, 4);
        memset(ps1ram + ROWS + i * 0x20, (u8)(i ^ 0x35), 0x20);
        ps1ram[ROWS + i * 0x20 + 8] = (u8)(i ^ 0x95);
    }
    ft_gen_hook = call; ft_solsw100_entry_wrap = 1;
    for (kind_byte = 0; kind_byte < 256; kind_byte++) for (type_byte = 0; type_byte < 256; type_byte++)
    for (unsigned st = 0; st < sizeof(stages)/sizeof(stages[0]); st++) {
        for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + type_byte * 13 + kind_byte);
        expected[16] = (u8)type_byte; expected[19] = (u8)(kind_byte ^ 0xA5); expected[18] = (u8)(type_byte ^ 0x55);
        memcpy(ps1ram + REC - 16, expected, WIN); expected[16] |= 2; half(0x54, 0); half(0x58, 0);
        phase = 0; D_80098844 = PS1_A(ps1ram + TABA); stage = stages[st]; memcpy(Game_stage, &stage, 2);
        st11__func_80104DB4((StgRec *)(ps1ram + REC));
        FT_CHECK(phase == 4 && image_ok() && D_80098844 == PS1_A(ps1ram + TABB));
    }
    ft_solsw100_entry_wrap = 0; ft_gen_hook = NULL; D_80098844 = saved_table; memcpy(Game_stage, saved_stage, 2);
}
