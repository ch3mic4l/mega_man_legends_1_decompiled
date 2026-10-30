/* DATA-OK: synthetic records and expectations derived from the PS1 instructions. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void st03__func_8010B6D0(StgRec *rec);
#define REC 0x140000u
#define SIZE 0x400u
static unsigned calls;
static u8 snapshots[2][SIZE];
static long long hook(int kind, long long a, long long b, long long c) {
    u8 *p = ps1ram + REC;
    FT_CHECK(a == (long long)p);
    if (calls == 0) FT_CHECK(kind == FTG_F9C4 && b == (long long)(p + 3)); /* PS1-layout */
    else FT_CHECK(kind == FTG_22A8 && b == 0 && c == 0);
    if (calls < 2) memcpy(snapshots[calls], p, SIZE);
    calls++;
    if (kind == FTG_22A8) p[8] = 0xff; /* PS1-layout */
    return 0;
}
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_st03_func_8010B6D0(void) {
    u8 saved[SIZE], expected[SIZE], atcall[SIZE];
    StgRec *rec = (StgRec *)(ps1ram + REC);
    unsigned seed, j;
    memcpy(saved, rec, SIZE);
    ft_gen_hook = hook;
    for (seed = 0; seed < 64; seed++) {
        for (j = 0; j < SIZE; j++) expected[j] = (u8)(j * 29u + seed * 11u);
        memcpy(rec, expected, SIZE);
        expected[3] = 1; expected[0] |= 2;
        w32(expected + 0x158, 0x02000200); w16(expected + 0x15c, 0x200); w16(expected + 0x15e, 0x4210);
        memset(expected + 0x44, 0, 8); memset(expected + 0x54, 0, 16);
        w16(expected + 0x56, 0x800); w16(expected + 0x5e, 0x800);
        memset(expected + 0x64, 0, 4); memset(expected + 0x70, 0, 8);
        w16(expected + 0x14, (u16)-0x9c0); w16(expected + 0x16, (u16)-1); w16(expected + 0x18, (u16)-0x5277);
        w32(expected + 0x1c, 0xf6400000u); w32(expected + 0x34, 0xf6400000u);
        w32(expected + 0x20, 0xffff0000u); w32(expected + 0x38, 0xffff0000u);
        w32(expected + 0x24, 0xad890000u); w32(expected + 0x3c, 0xad890000u);
        memcpy(atcall, expected, SIZE); expected[8] = 0;
        calls = 0; st03__func_8010B6D0(rec);
        FT_CHECK(calls == 2);
        FT_CHECK(memcmp(snapshots[0], atcall, SIZE) == 0);
        FT_CHECK(memcmp(snapshots[1], atcall, SIZE) == 0);
        FT_CHECK(memcmp(rec, expected, SIZE) == 0);
    }
    ft_gen_hook = NULL;
    memcpy(rec, saved, SIZE);
}
