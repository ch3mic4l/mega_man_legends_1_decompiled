/* DATA-OK: synthetic stage records. Assembly-derived snapshots at both calls.
 * Scripted callbacks change the state and draw fields; subsequent stores and
 * the final state-byte reload must observe those effects. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st15__func_80101DF8(StgRec *rec);
#define REC 0x140000u
#define SIZE 0x400u
static u8 snapshots[2][SIZE];
static int kinds[2], ncalls;
static long long args[2][3];
static long long hook(int kind, long long a, long long b, long long c) {
    if (ncalls < 2) {
        kinds[ncalls] = kind; args[ncalls][0] = a; args[ncalls][1] = b; args[ncalls][2] = c;
        memcpy(snapshots[ncalls], ps1ram + REC, SIZE);
    }
    ncalls++;
    if (kind == FTG_F9C4) {
        ps1ram[REC + 8] ^= 0x80;
        ps1ram[REC + 0xE] = 0xAA; ps1ram[REC + 0xF] = 0x55;
        memset(ps1ram + REC + 0x158, 0xB6, 8);
    } else if (kind == FTG_22A8) {
        ps1ram[REC + 8] += 7;
        memset(ps1ram + REC + 0x180, 0x93, 48);
    }
    return 0;
}
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_st15_func_80101DF8(void) {
    u8 saved[SIZE], initial[SIZE], second[SIZE], final[SIZE];
    unsigned seed, j;
    FtGenHook *old_hook = ft_gen_hook;
    memcpy(saved, ps1ram + REC, SIZE);
    ft_gen_hook = hook;
    for (seed = 0; seed < 256; seed++) {
        for (j = 0; j < SIZE; j++) initial[j] = (u8)(j * 41u + seed);
        initial[8] = (u8)seed;
        memcpy(second, initial, SIZE);
        second[8] ^= 0x80; second[0xE] = 0xAA; second[0xF] = 0x55;
        memset(second + 0x158, 0xB6, 8);
        w32(second + 0x158, 0x02000200); w32(second + 0x15C, 0x200);
        memcpy(final, second, SIZE);
        final[8] += 7; memset(final + 0x180, 0x93, 48);
        for (j = 0; j < 6; j++) w16(final + 0x186 + j * 8, j == 3 ? 0xC210 : 0x4210);
        w16(final + 0xE, 0); final[8] = (u8)(final[8] + 1);
        memcpy(ps1ram + REC, initial, SIZE); ncalls = 0;
        st15__func_80101DF8((StgRec *)(ps1ram + REC));
        FT_CHECK(ncalls == 2);
        FT_CHECK(kinds[0] == FTG_F9C4 && kinds[1] == FTG_22A8);
        FT_CHECK(args[0][0] == (long long)(intptr_t)(ps1ram + REC) && args[0][1] == 0);
        FT_CHECK(args[1][0] == (long long)(intptr_t)(ps1ram + REC) && args[1][1] == 0 && args[1][2] == 0);
        FT_CHECK(memcmp(snapshots[0], initial, SIZE) == 0);
        FT_CHECK(memcmp(snapshots[1], second, SIZE) == 0);
        FT_CHECK(memcmp(ps1ram + REC, final, SIZE) == 0);
    }
    ft_gen_hook = old_hook;
    memcpy(ps1ram + REC, saved, SIZE);
}
