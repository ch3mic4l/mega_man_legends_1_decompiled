/* DATA-OK: synthetic PS1-layout record and pointer/descriptor tables.
 * ASM: bank, draw/sub resets, 6478(r+36C,0,-96); reload type/table and byte
 * descriptor+18 for three halfwords. f03=0/1/2 initializes modes 0/2/3 and
 * animates; others preserve state bytes. Mode 1 masks reloaded sub flags after
 * animation. Overlay step always last. Exhaust f03/type bytes and compare
 * all record bytes/guards at every call; hooks retarget table/type/mode. */
#include "functest.h"
#include "memmap.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
void st0c__func_80101D04(u8 *);
extern u32 D_80098844;
extern u8 D_8010CE94[];
#define REC 0x140010u
#define WIN 0x420u
#define TABA 0x150000u
#define TABB 0x150400u
#define ROWS 0x160000u
static u8 expected[WIN];
static unsigned phase, mode, type_byte;
static void half(unsigned off, u16 v) { memcpy(expected + 16 + off, &v, 2); }
static void word(unsigned off, u32 v) { memcpy(expected + 16 + off, &v, 4); }
static int image_ok(void) { return memcmp(ps1ram + REC - 16, expected, WIN) == 0; }
static void poke(unsigned off, u8 v) { expected[16 + off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok());
    if (phase == 0) {
        FT_CHECK(kind == FTG_F9C4 && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        for (unsigned i = 0; i < 0x400; i++) poke(i, (u8)(i * 43 + mode));
        word(0x158, 0x02000200); word(0x15C, 0x42100200);
        half(0x54, 0); half(0x58, 0); word(0x64, 0); word(0x44, 0); word(0x48, 0);
        half(0x348, 0x10E); word(0x34C, 0); word(0x350, 0); word(0x35C, 0); word(0x360, 0); half(0x37C, 0);
        phase = 1;
    } else if (phase == 1) {
        FT_CHECK(kind == FTG_6478 && (void *)(intptr_t)a == ps1ram + REC + 0x36C && b == 0 && c == (u32)-0x60);
        D_80098844 = PS1_A(ps1ram + TABB); poke(2, (u8)type_byte); poke(3, (u8)mode);
        poke(0x37E, 0x66); poke(0x6E, 0x67); poke(0xB0, 0x68); poke(0xB2, 0x69); poke(0x10, 0x6A);
        half(0x37E, 0x12C); word(0x78, PS1_A(D_8010CE94));
        half(0x6E, (u8)(type_byte ^ 0x95)); half(0xB0, (u8)(type_byte ^ 0x95)); half(0xB2, (u8)(type_byte ^ 0x95));
        word(0x10, 0);
        if (mode < 3) { expected[16 + 8] = 1; expected[16 + 9] = mode == 0 ? 0 : mode + 1; half(0xA, 0); }
        phase = mode < 3 ? 2 : 3;
    } else if (phase == 2) {
        FT_CHECK(kind == FTG_22A8 && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        static const u16 flags[] = {0, 0x100, 0xFEFF, 0xFFFF, 0xA55A, 0x5AA5, 0x10E, 0x8001};
        u16 bits = flags[type_byte & 7];
        poke(0x348, (u8)bits); poke(0x349, (u8)(bits >> 8)); poke(3, 0x7E); poke(8, 0x73);
        if (mode == 1) half(0x348, (u16)(bits & 0xFEFF));
        phase = 3;
    } else {
        FT_CHECK(phase == 3 && kind == FTG_ST0C_1E90 && (void *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(0x348, 0x35); poke(8, 0x36); phase = 4;
    }
    return 0;
}
void functest_st0c_func_80101D04(void) {
    u32 saved_table = D_80098844;
    for (unsigned i = 0; i < 256; i++) {
        u32 a = PS1_A(ps1ram + ROWS + (i ^ 0x55) * 0x20), b = PS1_A(ps1ram + ROWS + i * 0x20);
        memcpy(ps1ram + TABA + i * 4, &a, 4); memcpy(ps1ram + TABB + i * 4, &b, 4);
        memset(ps1ram + ROWS + i * 0x20, (u8)(i ^ 0x35), 0x20);
        ps1ram[ROWS + i * 0x20 + 0x18] = (u8)(i ^ 0x95);
    }
    ft_gen_hook = call; ft_hook_solsw118 = call;
    for (mode = 0; mode < 256; mode++) for (type_byte = 0; type_byte < 256; type_byte++) {
        for (unsigned i = 0; i < WIN; i++) expected[i] = (u8)(i * 37 + type_byte * 13 + mode);
        expected[16] = (u8)type_byte; expected[18] = (u8)(type_byte ^ 0xA5); expected[19] = (u8)(mode ^ 0xA5);
        memcpy(ps1ram + REC - 16, expected, WIN); expected[16] |= 2; phase = 0; D_80098844 = PS1_A(ps1ram + TABA);
        st0c__func_80101D04(ps1ram + REC);
        FT_CHECK(phase == 4 && image_ok() && D_80098844 == PS1_A(ps1ram + TABB));
    }
    ft_gen_hook = NULL; ft_hook_solsw118 = NULL; D_80098844 = saved_table;
}
