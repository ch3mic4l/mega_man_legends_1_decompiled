/* DATA-OK: synthetic inputs. Asm F434..F480 sets flag, calls F9EC, then
 * writes size/colour and clears 78,C,44,48. F47C/F490 build from h+8/h+50
 * with kind 1; their words reach h/h+4 before 22A8(rec,0,0). F4AC reloads
 * and increments byte 8. No conditional branches; every call is observed. */
#include "st17_fixture.h"
void st17__func_8010F41C(StgRec *, s32 *);
static unsigned counter;
static u32 result[2];
static long long call(int kind, long long a, long long b, long long c) {
    if (f_phase == 0) {
        FT_CHECK(kind == FTG_F9EC); f_args(a, b, c, 0, 0, 0);
        f_put32(0x158, 0x0c000c00); f_put32(0x15c, 0x42100c00);
        f_put32(0x78, 0); f_expected[0xc] = 0;
        f_put16(0x44, 0); f_put16(0x48, 0);
    } else if (f_phase == 1 || f_phase == 2) {
        unsigned n = f_phase - 1;
        FT_CHECK(kind == FTG_ST17_5A0C);
        f_args(a, b, c, 0, 1, (intptr_t)f_ptr(F_BLK + (n == 0 ? 8 : 0x50)));
        f_both8(8, (u8)(counter ^ 0x55));
        f_put32(F_BLK + n * 4, result[n]);
        f_phase++;
        return (s32)result[n];
    } else {
        FT_CHECK(f_phase == 3 && kind == FTG_22A8);
        f_args(a, b, c, 0, 0, 0);
        f_both8(8, (u8)counter);
    }
    f_phase++;
    return 0;
}
void functest_st17_func_8010F41C(void) {
    static const u32 results[] = {0, 1, 0x89abcdefu, 1u << 31, 0xffffffffu};
    FtGenHook *old = ft_hook_st17_init;
    f_save(call); ft_hook_st17_init = call;
    for (unsigned i = 0; i < 256; i++) for (unsigned j = 0; j < 5; j++) {
        counter = i; result[0] = results[j]; result[1] = results[(j + 2) % 5];
        f_seed(i + j); f_both8(0, (u8)i); f_both8(8, (u8)(i + 37));
        f_expected[0] |= 2;
        st17__func_8010F41C((StgRec *)f_ptr(0), (s32 *)f_ptr(F_BLK));
        f_expected[8]++;
        FT_CHECK(f_phase == 4); f_check();
    }
    ft_hook_st17_init = old; f_restore();
}
