/* DATA-OK: synthetic record and descriptor rows. The 496-byte asm at
 * st1a:801074DC..801076C8 differs from st00:80102410 only in the handler
 * relocation (D_801315F8). Check that relocation with this separate entry.
 * Expectations below follow the asm stores, including jal delay slots. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include <stdint.h>
#include <string.h>

void st1a__func_801074DC(StgRec *);
extern u8 D_801315F8[];

#define REC 0x140000u
#define SIZE 0x400u
#define PTRS 0x180000u
#define ROWS 0x190000u

static u8 expected[SIZE];
static unsigned step, seed, flags, group_flags, index_after, row_after;
static s32 height;

static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u16 get16(unsigned off) { u16 v; memcpy(&v, expected + off, 2); return v; }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }

static void set_state(unsigned flying) {
    expected[8] = 1;
    expected[9] = flying ? 8 : 0;
    put16(0xA, 0);
    if (flying) {
        put16(0x16, (u16)(get16(0x16) + 32));
        put32(0x20, (u32)get16(0x16) << 16);
    } else {
        put16(0x16, (u16)height);
        put32(0x20, (u32)height << 16);
    }
}

/* Each invocation checks the entire record at the call boundary. The two
 * descriptor reads straddle 36478, which changes their index and row.
 * 22A8 poisons the colour halfword to prove the final store follows it. */
static long long hook(int id, long long a, long long b, long long c) {
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    if (step == 0) {
        FT_CHECK(id == FTG_F9C4);
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && b == 0 && c == 0);
        poke(3, (u8)flags);
        poke(0xC, (u8)group_flags);
        /* 7518..7578: flag 0x20, group flag 0x10, then 36478. */
        put32(0x158, 0x02000200);
        put32(0x15C, 0x200);
        put16(0x328, (flags & 0x20) ? 0 : 14);
        put32(0x32C, 0);
        if (group_flags & 0x10) put16(0x32E, 1);
        put32(0x330, 0);
        put32(0x33C, 0);
        put32(0x340, 0);
    } else if (step == 1) {
        unsigned hp;
        FT_CHECK(id == FTG_6478);
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC + 0x34C);
        FT_CHECK(b == ps1ram[ROWS + expected[2] * 32 + get16(0x32E) * 16 + 15]);
        FT_CHECK((u32)c == (u32)-0x60);
        poke(2, (u8)index_after);
        poke(0x32E, (u8)row_after);
        poke(0x1A, (u8)(seed * 73));
        /* 75AC..7638: halfword widths, descriptor reload, HP truncation,
         * handler relocation, and the B2 store in the beqz delay slot. */
        put16(0x35C, 0);
        put16(0x35E, 0);
        put16(0x360, 4);
        put16(0x362, get16(0x1A));
        put32(0x368, 0);
        put16(0x36C, 0);
        put32(0x370, 0);
        hp = ps1ram[ROWS + index_after * 32 + row_after * 16 + 8]
             * 16 * ((expected[0xF] & 127) + 1);
        put32(0x10, 0);
        put32(0x78, PS1_A(D_801315F8));
        put16(0x6E, (u16)hp);
        put16(0xB0, (u16)hp);
        put16(0xB2, (u16)hp);
        if (flags & 0x40) set_state(1);
    } else {
        FT_CHECK((u8 *)(intptr_t)a == ps1ram + REC && c == 0);
        if (step == 2 && !(flags & 0x40)) {
            FT_CHECK(id == FTG_8E6C && b == 0);
            set_state(0);
        } else {
            FT_CHECK(id == FTG_22A8 && b == ((flags & 0x40) ? 12 : 0));
            poke(0x15E, 0x99);
            poke(0x15F, 0xA5);
            put16(0x15E, 0x4210);
        }
    }
    step++;
    return height;
}

void functest_st1a_func_801074DC(void) {
    static const s32 heights[] = {-65536, -32768, -1, 0, 32767, 65535, 65536, 0x12345678};
    u8 saved[SIZE], tables[0x2400], global[4];
    FtGenHook *old_hook = ft_gen_hook;
    unsigned k, h, g, i, j;

    memcpy(saved, ps1ram + REC, SIZE);
    memcpy(tables, ps1ram + PTRS, 0x400);
    memcpy(tables + 0x400, ps1ram + ROWS, 0x2000);
    memcpy(global, ps1ram + 0x98844, 4);
    ft_gen_hook = hook;
    for (i = 0; i < 256; i++) {
        u32 addr = PS1_A(ps1ram + ROWS + i * 32);
        memcpy(ps1ram + PTRS + i * 4, &addr, 4);
        for (j = 0; j < 32; j++) ps1ram[ROWS + i * 32 + j] = (u8)(i * 37 + j * 19);
    }
    { u32 addr = PS1_A(ps1ram + PTRS); memcpy(ps1ram + 0x98844, &addr, 4); }

    /* All flag bytes, both group-row choices, all multiplier bytes, and
     * signed/truncated heights. 4096 cases exercise all three branches. */
    for (k = 0; k < 256; k++) for (h = 0; h < 8; h++) for (g = 0; g < 2; g++) {
        flags = k;
        group_flags = g ? 0xFF : 0xEF;
        seed = k + h + g;
        index_after = (k * 73 + h) & 255;
        row_after = (h + g) & 1;
        height = heights[h];
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 43 + seed * 31 + (i >> 3));
        expected[3] = (u8)~k;
        expected[2] = (u8)(index_after ^ 0xFF);
        expected[0xF] = (u8)(k + h * 31);
        put16(0x16, (u16)heights[(h + 3) & 7]);
        memcpy(ps1ram + REC, expected, SIZE);
        /* 74F8..7514: five stores and flag 2 before the first call. */
        put16(0x54, 0);
        put16(0x58, 0);
        put32(0x64, 0);
        put32(0x44, 0);
        put32(0x48, 0);
        expected[0] |= 2;
        step = 0;
        st1a__func_801074DC((StgRec *)(ps1ram + REC));
        FT_CHECK(step == ((flags & 0x40) ? 3u : 4u));
        FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    }
    ft_gen_hook = old_hook;
    memcpy(ps1ram + REC, saved, SIZE);
    memcpy(ps1ram + PTRS, tables, 0x400);
    memcpy(ps1ram + ROWS, tables + 0x400, 0x2000);
    memcpy(ps1ram + 0x98844, global, 4);
}
