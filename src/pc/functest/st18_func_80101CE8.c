/* DATA-OK: synthetic stage record and expectations from the assembly. */
#include "functest.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include <string.h>
void st18__func_80101CE8(ObjHdr *);
s32 *__real_func_8002DC84(s32 *, s32, s32, s32);
void __real_func_8002DE04(s32 (*)[2], s32, s32 *);
void __real_func_800319F4(u8 *);
static int active, gets, draws, frees;
static s32 expected_arg;
static u32 expected_table;
s32 *__wrap_func_8002DC84(s32 *out, s32 arg, s32 index, s32 count) {
    if (!active) return __real_func_8002DC84(out, arg, index, count);
    FT_CHECK(arg == expected_arg && index == 0 && count == 5);
    gets++; out[0] = 1; out[1] = 2; out[2] = PS1_A(ps1ram + 0x151000); out[3] = 4;
    return out;
}
void __wrap_func_8002DE04(s32 (*dst)[2], s32 index, s32 *table) {
    if (!active) { __real_func_8002DE04(dst, index, table); return; }
    FT_CHECK((u8 *)dst == ps1ram + 0x151000 && index == 0);
    FT_CHECK((u8 *)table == ps1ram + expected_table);
    draws++;
}
void __wrap_func_800319F4(u8 *rec) {
    if (!active) { __real_func_800319F4(rec); return; }
    FT_CHECK(rec == ps1ram + 0x150000);
    frees++;
}
void functest_st18_func_80101CE8(void) {
    static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
    unsigned tick, frame;
    const u32 r = 0x150000;
    memcpy(saved, ps1ram, sizeof saved); active = 1;
    for (tick = 0; tick < 256; tick++) for (frame = 0; frame < 256; frame++) {
        u8 next_tick = (u8)(tick + 1), next_frame = frame;
        int release = 0;
        memset(ps1ram + r, 0xA5, 0x574);
        ps1ram[r + 0x0C] = tick; ps1ram[r + 0x0D] = frame;
        expected_arg = 0x12345678;
        memcpy(ps1ram + r + 0x1C, &expected_arg, 4);
        memcpy(expected, ps1ram + r, 0x574);
        if (next_tick == 4) {
            next_tick = 0;
            next_frame = (u8)(frame + 1);
            release = next_frame == 4;
        }
        expected[0x0C] = next_tick; expected[0x0D] = next_frame;
        expected_table = 0x1027F4 + ((s8)next_frame) * 8;
        gets = draws = frees = 0;
        st18__func_80101CE8((ObjHdr *)(ps1ram + r));
        FT_CHECK(memcmp(ps1ram + r, expected, 0x574) == 0);
        FT_CHECK(gets == !release && draws == !release && frees == release);
    }
    active = 0; memcpy(ps1ram, saved, sizeof saved);
}
