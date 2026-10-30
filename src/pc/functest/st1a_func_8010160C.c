/* DATA-OK: synthetic records and addresses for the script's asm model. */
#include "functest.h"
#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdlib.h>
#include <string.h>

void st1a__func_8010160C(StgRec *rec);
s32 func_8003AC9C(s32 slot, s32 key);
#define REC 0x1F0000u
#define ANCHOR 0x1F1000u
#define OBJ 0x1F2000u
#define IDX (STAGE_IDX - PS1_KSEG0_BASE)
#define HED (STAGE_HED - PS1_KSEG0_BASE)
#define TILE 0x1396F4u
#define SAVED 0x1396F8u
static u16 get16(u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void put16(u8 *p, u32 v) { u16 h = (u16)v; memcpy(p, &h, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }

/* Byte-offset model of the assembly, including the real node lookup. flaw changes the rise step. */
static void model(u8 *ram, s32 tick, int flaw) {
    u8 *r = ram + REC, *a = ram + ANCHOR;
    int i;
    if (tick == 0) {
        put16(a + 0x16 /* PS1-layout */, 0xFFFF); put16(a + 0x18 /* PS1-layout */, 0xFF40); /* PS1-layout */
        put32(a + 0x20 /* PS1-layout */, 0xFFFF0000u); put16(a + 0x14 /* PS1-layout */, 0); /* PS1-layout */
        put32(a + 0x1C /* PS1-layout */, 0); put32(a + 0x24 /* PS1-layout */, 0xFF400000u); /* PS1-layout */
        put16(a + 0x58 /* PS1-layout */, 0); put16(a + 0x54 /* PS1-layout */, 0); put16(a + 0x56 /* PS1-layout */, 0); /* PS1-layout */
        r[6] = 0; /* PS1-layout */
    }
    if (r[6] == 0) { /* PS1-layout */
        if (tick == 0x96) r[6]++; /* PS1-layout */
    } else if (r[6] == 1) { /* PS1-layout */
        put16(ram + IDX + 2, get16(ram + IDX + 2) + (flaw ? 3 : 4));
        for (i = 0; i < 3; i++) {
            u8 *o = ram + OBJ + 0x1000 * i;
            put16(o + 0x3A /* PS1-layout */, get16(o + 0x3A /* PS1-layout */) + (flaw ? 3 : 4)); /* PS1-layout */
        }
        if (tick == 0x116) r[6]++; /* PS1-layout */
    } else if (r[6] == 2) { /* PS1-layout */
        for (i = 0; i < 3; i++) ram[OBJ + 0x1000 * i] &= (u8)~2u;
        put16(ram + IDX + 2, get16(ram + SAVED));
        func_8003AC9C(0, 0x31500);
        r[6]++; /* PS1-layout */
    }
}
void functest_st1a_func_8010160C(void) {
    static const s32 ticks[] = {0, 1, 0x95, 0x96, 0x97, 0x115, 0x116, 0x117};
    u8 *saved = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE), *actual = malloc(PS1_RAM_SIZE);
    int c, i, killed = 0;
    FT_CHECK(saved && base && actual);
    if (!saved || !base || !actual) { free(saved); free(base); free(actual); return; }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    for (c = 0; c < 128; c++) {
        s32 tick = ticks[c % 8];
        memset(ps1ram + REC, 0xA5, 0x100);
        memset(ps1ram + ANCHOR, 0x39, 0x100);
        for (i = 0; i < 3; i++) memset(ps1ram + OBJ + i * 0x1000, 0x67 + c, 0x100);
        put32(ps1ram + REC + 0x10, (u32)tick);
        ps1ram[REC + 6] = (u8)((c / 8) % 4);
        put32(ps1ram + REC + 0x50, PS1_KSEG0_BASE + ANCHOR);
        put32(ps1ram + REC + 0x28, PS1_KSEG0_BASE + OBJ);
        put32(ps1ram + REC + 0x2C, PS1_KSEG0_BASE + OBJ + 0x1000);
        put32(ps1ram + REC + 0x4C, PS1_KSEG0_BASE + OBJ + 0x2000);
        put16(ps1ram + TILE, 0); put16(ps1ram + SAVED, 0x1234 + c);
        put16(ps1ram + IDX + 2, 0xFFFC + c); put32(ps1ram + HED, 0);
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        st1a__func_8010160C((StgRec *)(ps1ram + REC));
        memcpy(actual, ps1ram, PS1_RAM_SIZE);
        memcpy(ps1ram, base, PS1_RAM_SIZE); model(ps1ram, tick, 0);
        FT_CHECK(memcmp(ps1ram, actual, PS1_RAM_SIZE) == 0);
        memcpy(ps1ram, base, PS1_RAM_SIZE); model(ps1ram, tick, 1);
        if (memcmp(ps1ram, actual, PS1_RAM_SIZE) != 0) killed++;
    }
    FT_CHECK(killed >= 3);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved); free(base); free(actual);
}
