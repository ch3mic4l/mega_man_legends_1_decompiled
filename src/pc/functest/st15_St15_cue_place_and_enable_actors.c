/* DATA-OK: synthetic parent and child objects; model follows the PS1 stores. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void st15__St15_cue_place_and_enable_actors(StgHdlRec *rec);
#define PARENT 0x140000u
#define CHILD 0x150000u
#define SIZE 0x400u
static unsigned calls, alter;
static u8 atcall[SIZE];
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_ST15_02B8 && a == 0 && b == 0 && c == 0);
    calls++; memcpy(atcall, ps1ram + PARENT, SIZE);
    if (alter) w32(ps1ram + PARENT + 0x10, 0x96);
    return 0;
}
void functest_st15_St15_cue_place_and_enable_actors(void) {
    u8 saved_parent[SIZE], saved_child[6 * SIZE], parent[SIZE], children[6 * SIZE];
    unsigned state, alias, mutate, j, i, idx[6];
    StgHdlRec *rec = (StgHdlRec *)(ps1ram + PARENT);
    memcpy(saved_parent, rec, SIZE); memcpy(saved_child, ps1ram + CHILD, sizeof(saved_child));
    ft_gen_hook = hook;
    for (state = 0; state < 3; state++) for (alias = 0; alias < 2; alias++) for (mutate = 0; mutate < 2; mutate++) {
        for (j = 0; j < SIZE; j++) parent[j] = (u8)(j * 23u + state);
        for (j = 0; j < sizeof(children); j++) children[j] = (u8)(j * 19u + alias);
        for (i = 0; i < 6; i++) { idx[i] = alias ? i % 2 : i; w32(parent + 0x24 + i * 4, (1u << 31) + CHILD + idx[i] * SIZE); }
        w32(parent + 0x10, state == 0 ? 0 : state == 1 ? 0x96 : 1);
        memcpy(rec, parent, SIZE); memcpy(ps1ram + CHILD, children, sizeof(children));
        calls = 0; alter = mutate;
        if (state == 0) {
            children[idx[4] * SIZE] &= (u8)~2u;
            children[idx[2] * SIZE] &= (u8)~2u;
            children[idx[5] * SIZE + 9] = 1; children[idx[5] * SIZE] &= (u8)~2u;
            w32(children + idx[0] * SIZE + 0x1C, 0xFF380000u);
            children[idx[0] * SIZE + 9] = 0; children[idx[0] * SIZE + 10] = 0;
            w32(children + idx[0] * SIZE + 0x24, 0xFF9C0000u);
            children[idx[0] * SIZE] |= 2; children[idx[1] * SIZE] |= 2; children[idx[3] * SIZE] |= 2;
            if (mutate) w32(parent + 0x10, 0x96);
        }
        if (state == 1 || (state == 0 && mutate)) { children[idx[0] * SIZE + 9] = 1; children[idx[0] * SIZE + 10] = 0; }
        st15__St15_cue_place_and_enable_actors(rec);
        FT_CHECK(calls == (state == 0));
        if (state == 0) { u8 before[SIZE]; memcpy(before, parent, SIZE); w32(before + 0x10, 0); FT_CHECK(memcmp(atcall, before, SIZE) == 0); }
        FT_CHECK(memcmp(rec, parent, SIZE) == 0);
        FT_CHECK(memcmp(ps1ram + CHILD, children, sizeof(children)) == 0);
    }
    ft_gen_hook = NULL; memcpy(rec, saved_parent, SIZE); memcpy(ps1ram + CHILD, saved_child, sizeof(saved_child));
}
