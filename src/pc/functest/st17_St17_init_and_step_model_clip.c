/* DATA-OK: synthetic inputs. Asm 838..894 copies 8/16/8 motion bytes, then
 * copies AC to AD even in the nonzero-state branch delay slot (8A8). State
 * zero sets bit 2, F9C4(rec,0), sizes/colour, clears 78 and AC, AD=255,
 * increments byte 8. Finally AC!=AD selects 22A8(rec,unsigned AC,0), else 2488.
 * Initial and active states exercise unequal and equal animation bytes. */
#include "st17_fixture.h"
void st17__St17_init_and_step_model_clip(ObjHdr *);
static unsigned state, anim, equal, counter;
static void after_reset(void) {
    f_put32(0x158, 0x02000200);
    f_put32(0x15c, 0x42100200);
    f_put32(0x78, 0);
    f_expected[0xac] = 0;
    f_expected[0xad] = 255;
    f_expected[8]++;
}
static long long call(int kind, long long a, long long b, long long c) {
    if (state == 0 && f_phase == 0) {
        FT_CHECK(kind == FTG_F9C4);
        f_args(a, b, c, 0, 0, 0);
        /* The asm reloads state at 8E0 after the reset. */
        f_both8(8, (u8)counter);
        after_reset();
    } else {
        unsigned start = f_expected[0xac] != f_expected[0xad];
        FT_CHECK(f_phase == (state == 0 ? 1u : 0u));
        FT_CHECK(kind == (start ? FTG_22A8 : FTG_2488));
        f_args(a, b, c, 0, start ? f_expected[0xac] : 0, 0);
    }
    f_phase++;
    return 0;
}
void functest_st17_St17_init_and_step_model_clip(void) {
    f_save(call);
    for (unsigned i = 0; i < 256; i++) for (unsigned j = 0; j < 3; j++) {
        state = j == 0 ? 0 : (j == 1 ? 1 : 255);
        anim = i;
        equal = j & 1;
        counter = i;
        f_seed(i + j);
        f_both8(0, (u8)i);
        f_both8(8, (u8)state);
        f_both8(0xac, (u8)anim);
        f_both8(0xad, (u8)(equal ? anim : anim ^ 255));
        f_copy_motion();
        f_expected[0xad] = (u8)anim;
        if (state == 0) f_expected[0] |= 2;
        st17__St17_init_and_step_model_clip((ObjHdr *)f_ptr(0));
        FT_CHECK(f_phase == (state == 0 ? 2u : 1u));
        f_check();
    }
    f_restore();
}
