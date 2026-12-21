/* DATA-OK: synthetic animation rows and assembly-derived call snapshots. */
/* Test of st13 Stg_five_tile_anim_init (was func_8011465C), MATCHING in src/ovl/st13/tile_scripts_boss_trio.c. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void st13__Stg_five_tile_anim_init(StgRec *rec);
#define REC 0x140000u
#define SIZE 0x400u
static u8 snapshots[3][SIZE];
static s32 result[2], keys[2];
static unsigned nlookup, nfree;
static u8 *freed;
static s32 lookup(s32 key) {
    if (nlookup < 2) {
        keys[nlookup] = key;
        memcpy(snapshots[nlookup], ps1ram + REC, SIZE);
    }
    return result[nlookup++];
}
static void free_rec(u8 *p) {
    freed = p; nfree++;
    memcpy(snapshots[2], ps1ram + REC, SIZE);
}
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_st13_Stg_five_tile_anim_init(void) {
    u8 saved[SIZE], table[5], initial[SIZE], expected[SIZE], second[SIZE];
    unsigned scenario, seed, j, killed=0;
    memcpy(saved, ps1ram + REC, SIZE);
    for (j = 0; j < 5; j++) { table[j] = ps1ram[0x118AECu + j * 58 + 1]; ps1ram[0x118AECu + j * 58 + 1] = (u8)(0x21 + j * 7); }
    ft_hook_Stage_hed_find_node = lookup; ft_hook_Pool_defer_classC0_free = free_rec;
    for (scenario = 0; scenario < 3; scenario++) for (seed = 0; seed < 32; seed++) {
        for (j = 0; j < SIZE; j++) initial[j] = (u8)(j * 31u + seed);
        memcpy(expected, initial, SIZE); memcpy(second, initial, SIZE);
        result[0] = scenario == 0 ? 0 : 0x12345678;
        result[1] = scenario == 1 ? 0 : (s32)0x87654321u;
        w32(expected + 0x1C, (u32)result[0]); w32(second + 0x1C, (u32)result[0]);
        if (scenario != 0) w32(expected + 0x20, (u32)result[1]);
        if (scenario == 2) {
            for (j = 0xC; j <= 0x10; j++) expected[j] = 0;
            for (j = 0; j < 5; j++) expected[0x11 + j] = (u8)(0x21 + j * 7);
            /* Hand mutant: omitting the successful step increment leaves the old byte. */
            expected[8]++;
            if (expected[8] != initial[8]) killed++;
        }
        memcpy(ps1ram + REC, initial, SIZE); nlookup = nfree = 0; freed = NULL;
        st13__Stg_five_tile_anim_init((StgRec *)(ps1ram + REC));
        FT_CHECK(nlookup == (scenario == 0 ? 1u : 2u));
        FT_CHECK(keys[0] == 0x130000 && (scenario == 0 || keys[1] == 0x130200));
        FT_CHECK(memcmp(snapshots[0], initial, SIZE) == 0);
        if (scenario != 0) FT_CHECK(memcmp(snapshots[1], second, SIZE) == 0);
        FT_CHECK(nfree == (scenario != 2));
        if (scenario != 2) { FT_CHECK(freed == ps1ram + REC); FT_CHECK(memcmp(snapshots[2], expected, SIZE) == 0); }
        FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    }
    FT_CHECK(killed==32);
    ft_hook_Stage_hed_find_node = NULL; ft_hook_Pool_defer_classC0_free = NULL;
    for (j = 0; j < 5; j++) ps1ram[0x118AECu + j * 58 + 1] = table[j];
    memcpy(ps1ram + REC, saved, SIZE);
}
