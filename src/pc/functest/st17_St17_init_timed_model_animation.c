/* DATA-OK: synthetic inputs. Asm 303C..304C stores both size words and flag
 * before F9C4(rec,0), then 22A8(rec,1,0); 3060 reloads byte 9 and adds one.
 * No conditional branches. The animation double changes byte 9 to prove the
 * post-call reload and modulo-256 increment, for every incoming flag byte. */
#include "st17_fixture.h"
void st17__St17_init_timed_model_animation(StgRec *);
static unsigned counter;
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(f_phase < 2 && kind == (f_phase == 0 ? FTG_F9C4 : FTG_22A8));
    f_args(a, b, c, 0, f_phase == 0 ? 0 : 1, 0);
    if (f_phase == 1) f_both8(9, (u8)counter);
    f_phase++;
    return 0;
}
void functest_st17_St17_init_timed_model_animation(void) {
    f_save(call);
    for (unsigned i = 0; i < 256; i++) {
        f_seed(i);
        f_both8(0, (u8)i);
        f_both8(9, (u8)(i ^ 0x5a));
        counter = i;
        f_put32(0x158, 0x02000200);
        f_put32(0x15c, 0x42100200);
        f_expected[0] |= 2;
        st17__St17_init_timed_model_animation((StgRec *)f_ptr(0));
        f_expected[9]++;
        FT_CHECK(f_phase == 2);
        f_check();
    }
    f_restore();
}
