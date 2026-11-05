/* DATA-OK: synthetic inputs. Asm C02C..C090: flag before F9C4(rec,0),
 * then sizes/colour, AD=FF, cleared motion/counters, and 5A0C(rec,2,sub+4).
 * C094..C0A4 stores the returned word, clears 9 and reloads/increments 8.
 * No conditional branches. Doubles verify each call boundary and change 8. */
#include "st17_fixture.h"
void st17__func_8010C014(StgRec *, StgRec *, u32 *);
static unsigned counter;
static u32 result;
static long long call(int kind, long long a, long long b, long long c) {
    if (f_phase == 0) {
        FT_CHECK(kind == FTG_F9C4);
        f_args(a, b, c, 0, 0, 0);
        f_both8(8, (u8)(counter ^ 0x55));
        f_put32(0x158, 0x02000200);
        f_put32(0x15c, 0x42100200);
        f_expected[0xad] = 0xff;
        f_put32(0x78, 0); f_expected[0xac] = 0;
        f_put16(0x44, 0x300); f_put16(0x46, 0); f_put16(0x48, 0);
        f_expected[0xc] = 0; f_expected[0xd] = 0;
    } else {
        FT_CHECK(f_phase == 1 && kind == FTG_ST17_5A0C);
        f_args(a, b, c, 0, 2, (intptr_t)f_ptr(F_BLK + 4));
        f_both8(8, (u8)counter);
        f_both8(9, 0x9d);
        f_put32(F_BLK, result);
    }
    f_phase++;
    return (s32)result;
}
void functest_st17_func_8010C014(void) {
    static const u32 results[] = {0, 1, 0x12345678, 1u << 31, 0xffffffffu};
    FtGenHook *old = ft_hook_st17_init;
    f_save(call); ft_hook_st17_init = call;
    for (unsigned i = 0; i < 256; i++) for (unsigned j = 0; j < 5; j++) {
        counter = i; result = results[j];
        f_seed(i + j); f_both8(0, (u8)i); f_both8(8, (u8)(i + 37));
        f_expected[0] |= 2;
        st17__func_8010C014((StgRec *)f_ptr(0), (StgRec *)f_ptr(F_CHILD), (u32 *)f_ptr(F_BLK));
        f_expected[9] = 0; f_expected[8]++;
        FT_CHECK(f_phase == 2); f_check();
    }
    ft_hook_st17_init = old; f_restore();
}
