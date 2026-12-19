/* DATA-OK: synthetic record and six-row tables. Assembly model: choose the
 * last radius from +560, clear each collision word, copy one complete
 * vector, call 341BC in row order. Vector indices include the live indices 12 and 13. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void __real_st14__St14_boss_update_near_slots(StgRec *);
extern s8 St14_boss_near_joint_indices[6];
extern s16 St14_boss_near_radii[6];
#define BASE 0x140000u
#define SIZE 0x600u
static u8 expected[SIZE];
static s16 radii[6];
static unsigned row, seed;
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static u32 get32(unsigned off) { u32 v; memcpy(&v, expected + off, 4); return v; }
static void prepare(void) {
    if (row < 6) {
        put32(0x51C + row * 8, 0);
        memcpy(expected + 0x4EC + row * 8, expected + 0x180 + (unsigned)St14_boss_near_joint_indices[row] * 8, 8);
    }
}
static s32 effect(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i) {
    FT_CHECK(row < 6 && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    FT_CHECK(memcmp(St14_boss_near_radii, radii, sizeof(radii)) == 0);
    FT_CHECK(a == ps1ram + BASE + 0x4EC + row * 8 && b == radii[row] && c == 0 && d == 0x8000);
    FT_CHECK(e == expected[1] && f == ps1ram + BASE + 0x51C + row * 8);
    FT_CHECK((u32)g == (get32(0x54C + row * 4) | 0x04080000u) && h == 0 && i == (row == 0 ? 0 : 0x80));
    /* A callee's collision result must survive the remaining five rows. */
    { u32 v = 0x5A000000u + seed * 19 + row; memcpy(f, &v, 4); put32(0x51C + row * 8, v); }
    expected[1] ^= (u8)(0x89 + row); ps1ram[BASE + 1] = expected[1];
    row++; prepare();
    return (s32)seed;
}
void functest_st14_St14_boss_update_near_slots(void) {
    static const u32 states[] = {0, 1, 0x10000, (1u << 31), 0xFFFFFFFFu};
    static const s16 values[] = {0, 1, -1, -32768, 32767, 0x1234};
    u8 saved[SIZE]; s8 savedidx[6]; s16 savedrad[6];
    FtEffect41BC *old = ft_hook_Nearobj_append_single;
    unsigned s, variant, j, k;
    memcpy(saved, ps1ram + BASE, SIZE); memcpy(savedidx, St14_boss_near_joint_indices, 6); memcpy(savedrad, St14_boss_near_radii, 12);
    ft_hook_Nearobj_append_single = effect;
    for (s = 0; s < 5; s++) for (variant = 0; variant < 66; variant++) {
        seed = s + variant;
        for (j = 0; j < SIZE; j++) expected[j] = (u8)(j * 43 + seed * 31 + (j >> 3));
        for (k = 0; k < 6; k++) { St14_boss_near_joint_indices[k] = (s8)((variant + k * 3) % 14); radii[k] = values[(variant + k) % 6]; }
        memcpy(St14_boss_near_radii, radii, 12); put32(0x560, states[s]);
        memcpy(ps1ram + BASE, expected, SIZE); radii[5] = states[s] == 0 ? 0x48 : 0xC0;
        row = 0; prepare(); __real_st14__St14_boss_update_near_slots((StgRec *)(ps1ram + BASE));
        FT_CHECK(row == 6 && memcmp(ps1ram + BASE, expected, SIZE) == 0);
    }
    ft_hook_Nearobj_append_single = old; memcpy(ps1ram + BASE, saved, SIZE);
    memcpy(St14_boss_near_joint_indices, savedidx, 6); memcpy(St14_boss_near_radii, savedrad, 12);
}
