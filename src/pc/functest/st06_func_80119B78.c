/* DATA-OK: synthetic RAM images and offsets. The model follows the original's
 * allocation, group-slot update, bidirectional links and field copies. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <string.h>

void st06__func_80119B78(StgRec *, s16, u16);
#define ACT 0x1F0000u
#define POOL 0x9F108u
#define INUSE 0x987E8u
#define PEND 0x9880Cu
#define MASK 0x12BAA0u
#define TABLE 0x12BAACu
#define SLOT 0x3C0u
#define LEN (16u * SLOT)
typedef struct { u8 act[SLOT], pool[LEN], inuse[4], pend[4], mask[2], table[28]; } Image;
static void get(Image *p) {
    memcpy(p->act, ps1ram + ACT, SLOT); memcpy(p->pool, ps1ram + POOL, LEN);
    memcpy(p->inuse, ps1ram + INUSE, 4); memcpy(p->pend, ps1ram + PEND, 4);
    memcpy(p->mask, ps1ram + MASK, 2); memcpy(p->table, ps1ram + TABLE, 28);
}
static void put(const Image *p) {
    memcpy(ps1ram + ACT, p->act, SLOT); memcpy(ps1ram + POOL, p->pool, LEN);
    memcpy(ps1ram + INUSE, p->inuse, 4); memcpy(ps1ram + PEND, p->pend, 4);
    memcpy(ps1ram + MASK, p->mask, 2); memcpy(ps1ram + TABLE, p->table, 28);
}
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 r32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void model(Image *p, int index, int kind, int mutant) {
    u32 used = r32(p->inuse); int i; u8 *c; u16 mask;
    for (i = 0; i < 16 && (used & ((1u << 31) >> i)); i++) {}
    if (i == 16) return;
    c = p->pool + i * SLOT;
    w32(p->inuse, used | ((1u << 31) >> i));
    memset(c + 2, 0, 2); /* PS1-layout */
        w32(c + 4, 0); /* PS1-layout */
    w32(c + 8, 0); /* PS1-layout */
    w32(c + 12, 0); /* PS1-layout */
    w32(c + 16, 0); /* PS1-layout */
    w32(c + 0x74, 0); /* PS1-layout */
    w32(c + 0x78, 0); /* PS1-layout */
    c[6] = 3; /* PS1-layout */
    w32(p->table + index * 4, PS1_A(ps1ram + POOL + i * SLOT));
    w32(c + 0x328, PS1_A(ps1ram + ACT)); w32(p->act + 0x328, PS1_A(ps1ram + POOL + i * SLOT)); /* PS1-layout */
    memcpy(&mask, p->mask, 2); mask |= 1u << index; memcpy(p->mask, &mask, 2);
    c[0] = 1; c[2] = mutant ? 0x21 : 0x20; c[3] = kind; c[4] = 0; /* PS1-layout */
    c[12] = 2; c[13] = index - 3; c[14] = 0; c[15] = 1; /* PS1-layout */
        memcpy(c + 0x14, p->act + 0x14, 6); /* PS1-layout */
    memcpy(c + 0x1c, p->act + 0x1c, 12); /* PS1-layout */
        memset(c + 0x54, 0, 2); /* PS1-layout */
    memcpy(c + 0x56, p->act + 0x56, 2); /* PS1-layout */
    memset(c + 0x58, 0, 2); /* PS1-layout */
}
void functest_st06_func_80119B78(void) {
    Image saved, in, want, got, mut; int index, scenario, i, killed = 0;
    get(&saved);
    for (index = 3; index < 7; index++) for (scenario = 0; scenario < 4; scenario++) {
        u32 used = scenario == 0 ? 0 : scenario == 1 ? (1u << 31) : scenario == 2 ? 0xFFFE0000u : 0xFFFF0000u;
        memset(&in, 0xA5, sizeof(in));
        for (i = 0; i < (int)SLOT; i++) in.act[i] = (u8)(i * 17 + index);
        w32(in.inuse, used); w32(in.pend, 0);
        want = in; model(&want, index, 0x9B, 0);
        mut = in; model(&mut, index, 0x9B, 1);
        killed += memcmp(&mut, &want, sizeof(want)) != 0;
        put(&in); st06__func_80119B78((StgRec *)(ps1ram + ACT), index, 0x9B); got = in; get(&got);
        FT_CHECK(memcmp(&got, &want, sizeof(got)) == 0);
    }
    FT_CHECK(killed >= 3); put(&saved);
}
