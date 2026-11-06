/* DATA-OK: synthetic RAM and two descriptor rows per kind. Assembly model
 * checks the three flag gates, descriptor-row reload after 36478, health
 * multiplication, both height paths and the final colour store after 22A8.
 * Runs the st1a family copy func_801074DC too (same asm, its own row D_801315F8). */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>
void st00__func_80102410(StgRec *);
void st1a__func_801074DC(StgRec *);
extern u8 D_8011BED4[];
extern u8 D_801315F8[];
typedef struct { void (*fn)(StgRec *); u8 *row; } Member;
static const Member members[] = {{st00__func_80102410, D_8011BED4}, {st1a__func_801074DC, D_801315F8}};
static const Member *cur;
#define BASE 0x140000u
#define SIZE 0x400u
#define PT 0x180000u
#define DB 0x190000u
static u8 expected[SIZE];
static unsigned step, seed, kind, groupmode, index_after, row_after;
static s32 height;
static void put16(unsigned o, u16 v) { memcpy(expected + o, &v, 2); }
static void put32(unsigned o, u32 v) { memcpy(expected + o, &v, 4); }
static u16 get16(unsigned o) { u16 v; memcpy(&v, expected + o, 2); return v; }
static void poke(unsigned o, u8 v) { expected[o] = ps1ram[BASE + o] = v; }
static void state(unsigned flying) {
    expected[8] = 1; expected[9] = flying ? 8 : 0; put16(0xA, 0);
    if (flying) { put16(0x16, (u16)(get16(0x16) + 32)); put32(0x20, (u32)get16(0x16) << 16); }
    else { put16(0x16, (u16)height); put32(0x20, (u32)height << 16); }
}
static long long hook(int id, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0);
    if (step == 0) {
        FT_CHECK(id == FTG_F9C4 && (u8 *)(intptr_t)a == ps1ram + BASE && b == 0 && c == 0);
        poke(3, (u8)kind); poke(0xC, (u8)groupmode);
        put32(0x158, 0x02000200); put32(0x15C, 0x200);
        put16(0x328, (kind & 0x20) ? 0 : 14); put32(0x32C, 0);
        if (groupmode & 0x10) put16(0x32E, 1);
        put32(0x330, 0); put32(0x33C, 0); put32(0x340, 0);
    } else if (step == 1) {
        unsigned hp;
        FT_CHECK(id == FTG_6478 && (u8 *)(intptr_t)a == ps1ram + BASE + 0x34C);
        FT_CHECK(b == ps1ram[DB + expected[2] * 32 + get16(0x32E) * 16 + 15] && (u32)c == (u32)-0x60);
        poke(2, (u8)index_after); poke(0x32E, (u8)row_after); poke(0x1A, (u8)(seed * 73));
        put16(0x35C, 0); put16(0x35E, 0); put16(0x360, 4); put16(0x362, get16(0x1A));
        put32(0x368, 0); put16(0x36C, 0); put32(0x370, 0);
        hp = ps1ram[DB + index_after * 32 + row_after * 16 + 8] * 16 * ((expected[0xF] & 127) + 1);
        put32(0x10, 0); put32(0x78, PS1_A(cur->row)); put16(0x6E, (u16)hp); put16(0xB0, (u16)hp); put16(0xB2, (u16)hp);
        if (kind & 0x40) state(1);
    } else {
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + BASE && c == 0);
        if (step == 2 && !(kind & 0x40)) { FT_CHECK(id == FTG_8E6C && b == 0); state(0); }
        else {
            FT_CHECK(id == FTG_22A8 && b == ((kind & 0x40) ? 12 : 0));
            poke(0x15E, 0x99); poke(0x15F, 0xA5); put16(0x15E, 0x4210);
        }
    }
    step++; return height;
}
void functest_st00_func_80102410(void) {
    static const s32 heights[] = {-65536, -32768, -1, 0, 32767, 65535, 65536, 0x12345678};
    u8 saved[SIZE], tables[0x2400], globals[4]; FtGenHook *old = ft_gen_hook;
    unsigned k, h, g, i, j, m;
    memcpy(saved, ps1ram + BASE, SIZE); memcpy(tables, ps1ram + PT, 0x400); memcpy(tables + 0x400, ps1ram + DB, 0x2000);
    memcpy(globals, ps1ram + 0x98844, 4); ft_gen_hook = hook;
    for (i = 0; i < 256; i++) { u32 addr = PS1_A(ps1ram + DB + i * 32); memcpy(ps1ram + PT + i * 4, &addr, 4);
        for (j = 0; j < 32; j++) ps1ram[DB + i * 32 + j] = (u8)(i * 37 + j * 19); }
    { u32 addr = PS1_A(ps1ram + PT); memcpy(ps1ram + 0x98844, &addr, 4); }
    for (m = 0; m < sizeof members / sizeof members[0]; m++) for (k = 0; k < 256; k++) for (h = 0; h < 8; h++) for (g = 0; g < 2; g++) {
        cur = &members[m];
        kind = k; groupmode = g ? 0xFF : 0xEF; seed = k + h + g;
        index_after = (k * 73 + h) & 255; row_after = (h + g) & 1; height = heights[h];
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
        expected[3] = (u8)~k; expected[2] = (u8)(index_after ^ 0xFF); expected[0xF] = (u8)(k + h * 31);
        put16(0x16, (u16)heights[(h + 3) & 7]); memcpy(ps1ram + BASE, expected, SIZE);
        put16(0x54, 0); put16(0x58, 0); put32(0x64, 0); put32(0x44, 0); put32(0x48, 0); expected[0] |= 2; step = 0;
        cur->fn((StgRec *)(ps1ram + BASE));
        FT_CHECK(step == ((kind & 0x40) ? 3u : 4u) && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_gen_hook = old; memcpy(ps1ram + BASE, saved, SIZE); memcpy(ps1ram + PT, tables, 0x400); memcpy(ps1ram + DB, tables + 0x400, 0x2000);
    memcpy(ps1ram + 0x98844, globals, 4);
}
