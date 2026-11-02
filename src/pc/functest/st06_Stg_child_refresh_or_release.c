/* DATA-OK: synthetic child/parent records and matrix callback results. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st06__Stg_child_refresh_or_release(StgRec *);
static u8 *active, *parent, *other;
static u8 expected[sizeof(StgRec)], parent_expected[sizeof(StgRec)], other_expected[sizeof(StgRec)];
static MATRIX *rotation;
static unsigned index_value, live;
static int phase;
static void put32(u8 *p, u32 value) { memcpy(p, &value, 4); }
static void rotate(SVECTOR *angles, MATRIX *out) {
    unsigned i;
    FT_CHECK(phase == 0 && (u8 *)angles == active + 0x54);
    FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
    rotation = out;
    for (i = 0; i < sizeof *out; i++) ((u8 *)out)[i] = (u8)(i * 7 + 3);
    active[3] = expected[3] = (u8)(index_value + 33);
    put32(active + 0xB8, PS1_A(other));
    put32(expected + 0xB8, PS1_A(other));
    put32(parent + 0x2DC, 0xDEADBEEFu);
    put32(parent_expected + 0x2DC, 0xDEADBEEFu);
    phase = 1;
}
static MATRIX *multiply(MATRIX *a, MATRIX *b) {
    unsigned i;
    u8 final_index = (u8)(index_value + 65);
    u32 mask = 1u << (final_index % 32);
    FT_CHECK(phase == 1 && a == rotation && (u8 *)b == active + 0x8C);
    FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
    for (i = 0; i < sizeof *a; i++) FT_CHECK(((u8 *)a)[i] == (u8)(i * 7 + 3));
    for (i = 0; i < sizeof *b; i++) ((u8 *)b)[i] = expected[0x8C + i] = (u8)(i * 11 + 17);
    active[3] = expected[3] = final_index;
    put32(parent + 0x2D8, live ? mask : 0);
    put32(parent_expected + 0x2D8, live ? mask : 0);
    put32(other + 0x2D8, live ? 0 : mask);
    put32(other_expected + 0x2D8, live ? 0 : mask);
    phase = 2;
    return b;
}
static void release(int kind, long long a) {
    FT_CHECK(kind == FTP_18D8 && (u8 *)(intptr_t)a == active);
    FT_CHECK(phase == 0 || phase == 2);
    FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
    FT_CHECK(memcmp(parent, parent_expected, sizeof parent_expected) == 0);
    phase = 3;
}
void functest_st06_Stg_child_refresh_or_release(void) {
    static const unsigned offsets[] = {0x170000, 0x184000};
    u8 saved[sizeof(StgRec)], saved_parent[sizeof(StgRec)], saved_other[sizeof(StgRec)];
    FtRotYXZ *oldrot = ft_hook_RotMatrixYXZ;
    FtMulMatrix *oldmul = ft_hook_MulMatrix2;
    FtPoolHook *oldpool = ft_hook_pool;
    unsigned place, mode, i;
    parent = ps1ram + 0x190000;
    other = ps1ram + 0x198000;
    memcpy(saved_parent, parent, sizeof saved_parent);
    memcpy(saved_other, other, sizeof saved_other);
    ft_hook_RotMatrixYXZ = rotate;
    ft_hook_MulMatrix2 = multiply;
    ft_hook_pool = release;
    for (place = 0; place < 2; place++) {
        active = ps1ram + offsets[place];
        memcpy(saved, active, sizeof saved);
        for (index_value = 0; index_value < 256; index_value++) for (mode = 0; mode < 3; mode++) for (live = 0; live < 2; live++) {
            u32 mask = 1u << (index_value % 32);
            u32 flags = ((index_value + (mode == 2)) << 1) | (mode != 0);
            for (i = 0; i < sizeof expected; i++) {
                expected[i] = (u8)(i * 23 + index_value);
                parent_expected[i] = (u8)(i * 19 + 5);
                other_expected[i] = (u8)(i * 3 + 9);
            }
            expected[3] = index_value;
            put32(expected + 0xB8, PS1_A(parent));
            put32(parent_expected + 0x2DC, flags);
            put32(parent_expected + 0x2D8, live ? mask : 0);
            memcpy(active, expected, sizeof expected);
            memcpy(parent, parent_expected, sizeof parent_expected);
            memcpy(other, other_expected, sizeof other_expected);
            if (mode == 1) {
                put32(expected + 0x8C, 0x200);
                put32(expected + 0x90, 0);
                put32(expected + 0x94, 0x200);
                put32(expected + 0x98, 0);
                put32(expected + 0x9C, 0x200);
            }
            phase = 0;
            st06__Stg_child_refresh_or_release((StgRec *)active);
            FT_CHECK(phase == (live ? (mode == 1 ? 2 : 0) : 3));
            FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
            FT_CHECK(memcmp(parent, parent_expected, sizeof parent_expected) == 0);
            FT_CHECK(memcmp(other, other_expected, sizeof other_expected) == 0);
        }
        memcpy(active, saved, sizeof saved);
    }
    memcpy(parent, saved_parent, sizeof saved_parent);
    memcpy(other, saved_other, sizeof saved_other);
    ft_hook_RotMatrixYXZ = oldrot;
    ft_hook_MulMatrix2 = oldmul;
    ft_hook_pool = oldpool;
}
