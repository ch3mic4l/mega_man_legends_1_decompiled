/* DATA-OK: synthetic inputs. Asm 988..9DC tests byte A: zero writes sizes,
 * flag, F9C4(rec,0), 22A8(rec,byte3,0), reload/increment A. 9E0..A4C tests
 * signed C against 2, <3, 1, 3: x+=1/z-=6/z+=2/default. A50..AB4 copies
 * 8/16/8 motion bytes before 2488(rec). Doubles alter reloaded inputs. */
#include "st17_fixture.h"
void st17__St17_step_actor_axis_motion(StgRec *);
static unsigned state, direction, counter;
static void move(void) {
    if (direction == 1) f_put16(0x14, (u16)(f_get16(0x14) + 1));
    if (direction == 2) f_put16(0x18, (u16)(f_get16(0x18) - 6));
    if (direction == 3) f_put16(0x18, (u16)(f_get16(0x18) + 2));
    f_copy_motion();
}
static long long call(int kind, long long a, long long b, long long c) {
    if (state == 0 && f_phase == 0) {
        FT_CHECK(kind == FTG_F9C4); f_args(a, b, c, 0, 0, 0);
        f_both8(3, (u8)(counter ^ 0xa5));
    } else if (state == 0 && f_phase == 1) {
        FT_CHECK(kind == FTG_22A8);
        f_args(a, b, c, 0, counter ^ 0xa5, 0);
        f_both8(10, (u8)counter); f_expected[10]++;
        f_both8(0xc, (u8)direction);
        f_both16(0x14, (u16)(counter * 257 ^ 0x1357));
        f_both16(0x18, (u16)(counter * 257 ^ 0x2468));
        move();
    } else {
        FT_CHECK(kind == FTG_2488 && f_phase == (state == 0 ? 2u : 0u));
        f_args(a, b, c, 0, 0, 0);
    }
    f_phase++;
    return 0;
}
static void exercise(unsigned s, unsigned d, unsigned value) {
    state = s; direction = d; counter = value;
    f_seed(s + d + value); f_both8(0, (u8)value); f_both8(10, (u8)s);
    f_both8(0xc, (u8)(s == 0 ? d ^ 0xff : d));
    f_both16(0x14, (u16)(value * 257)); f_both16(0x18, (u16)(value * 257));
    if (s == 0) {
        f_put32(0x158, 0x02000200); f_put32(0x15c, 0x42100200); f_expected[0] |= 2;
    } else move();
    st17__St17_step_actor_axis_motion((StgRec *)f_ptr(0));
    FT_CHECK(f_phase == (s == 0 ? 3u : 1u)); f_check();
}
void functest_st17_St17_step_actor_axis_motion(void) {
    f_save(call);
    for (unsigned d = 0; d < 256; d++) for (unsigned v = 0; v < 256; v++) {
        exercise(0, d, v); exercise(1, d, v);
    }
    for (unsigned s = 2; s < 256; s++) for (unsigned d = 0; d < 5; d++) exercise(s, d, s);
    f_restore();
}
