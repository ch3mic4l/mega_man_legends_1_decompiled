/* DATA-OK: synthetic packet, record and texture-coordinate fixtures. */
/* The original assembly reads five pairs of table bytes and five pairs of
 * position words, allocating one 0x28-byte primitive per iteration. */
#include "functest.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include <string.h>

void st0b__func_80113324(StgRec *rec);
#define REC 0x140000u
#define PRIMS 0x150000u
#define TABLE 0x11BC4Du
#define COUNT 0x988FCu
#define LIST 0xBE6D8u
static u32 rd(u32 p) { u32 v; memcpy(&v, ps1ram + p, 4); return v; }
static void wr(u32 p, u32 v) { memcpy(ps1ram + p, &v, 4); }

void functest_st0b_func_80113324(void) {
    u8 oldrec[0x100], oldprim[0x100], oldtable[11], oldlist[20], expected[0x100];
    u32 *cursor = MEMMAP_PTR(SCRATCHPAD(0x70));
    u32 oldcursor = *cursor, oldcount = rd(COUNT), trial, i, k;
    memcpy(oldrec, ps1ram + REC, sizeof(oldrec));
    memcpy(oldprim, ps1ram + PRIMS, sizeof(oldprim));
    memcpy(oldtable, ps1ram + TABLE, sizeof(oldtable));
    memcpy(oldlist, ps1ram + LIST, sizeof(oldlist));
    for (trial = 0; trial < 128; trial++) {
        for (k = 0; k < sizeof(expected); k++) expected[k] = (u8)(k * 29u + trial * 17u);
        memcpy(ps1ram + REC, expected, sizeof(expected));
        memset(ps1ram + PRIMS, 0xCD, 0x100);
        for (k = 0; k < 11; k++) ps1ram[TABLE + k] = (u8)(trial * 53u + k * 37u);
        wr(COUNT, 0);
        *cursor = PS1_A(ps1ram + PRIMS);
        st0b__func_80113324((StgRec *)(ps1ram + REC));
        FT_CHECK(rd(COUNT) == 5);
        FT_CHECK(*cursor == PS1_A(ps1ram + PRIMS) + 5 * 0x28);
        for (i = 0; i < 5; i++) {
            u32 p = PRIMS + i * 0x28, u = ps1ram[TABLE + 2*i + 1], v = ps1ram[TABLE + 2*i + 2];
            u32 pos0, pos1;
            memcpy(&pos0, expected + 0xCC + i*8, 4);
            memcpy(&pos1, expected + 0xD0 + i*8, 4);
            FT_CHECK(rd(LIST + 4*i) == PS1_A(ps1ram + p));
            FT_CHECK(rd(p) == 0xCDCDCDCDu);
            FT_CHECK(rd(p+4) == 0x2E808080u);
            FT_CHECK(rd(p+8) == pos0);
            FT_CHECK(rd(p+12) == (0x3DC80000u | (v << 8) | u));
            FT_CHECK(rd(p+16) == pos1);
            FT_CHECK(rd(p+20) == (0x2A0000u | (v << 8) | (u + 31)));
            FT_CHECK(rd(p+24) == 0x64);
            FT_CHECK(rd(p+28) == (((v + 31) << 8) | u));
            FT_CHECK(rd(p+32) == 0xCDCDCDCDu);
            FT_CHECK(rd(p+36) == (((v + 31) << 8) | (u + 31)));
        }
        FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
        for (k = 5*0x28; k < 0x100; k++) FT_CHECK(ps1ram[PRIMS+k] == 0xCD);
    }
    *cursor = oldcursor;
    wr(COUNT, oldcount);
    memcpy(ps1ram + REC, oldrec, sizeof(oldrec));
    memcpy(ps1ram + PRIMS, oldprim, sizeof(oldprim));
    memcpy(ps1ram + TABLE, oldtable, sizeof(oldtable));
    memcpy(ps1ram + LIST, oldlist, sizeof(oldlist));
}
