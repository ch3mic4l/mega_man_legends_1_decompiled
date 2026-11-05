/* DATA-OK: synthetic inputs. Asm F24C..F2A8 copies 8/16/8 motion bytes on
 * every entry. State zero: bit 2, F9EC(rec,0), size words, 78=0, 22A8(rec,0,0),
 * reload/increment byte 8. Nonzero: if byte 9==1 subtract 24 from halfword 18
 * and store signed halfword 14 shifted 16 to word 1C; then 2488(rec).
 * Reset/animation doubles modify state to detect missing post-call reloads. */
#include "st17_fixture.h"
void st17__func_8010F23C(ObjHdr *);
static unsigned state, counter;
static long long call(int kind, long long a, long long b, long long c) {
    f_args(a, b, c, 0, 0, 0);
    if (state == 0 && f_phase == 0) {
        FT_CHECK(kind == FTG_F9EC);
        f_both8(8, 0x71);
        f_put32(0x158, 0x0c000c00);
        f_put32(0x15c, 0x42100c00);
        f_put32(0x78, 0);
    } else if (state == 0) {
        FT_CHECK(kind == FTG_22A8 && f_phase == 1);
        f_both8(8, (u8)counter);
    } else {
        FT_CHECK(kind == FTG_2488 && f_phase == 0);
    }
    f_phase++;
    return 0;
}
void functest_st17_func_8010F23C(void) {
    static const u8 states[] = {0, 1, 2, 127, 255};
    static const u8 subs[] = {0, 1, 2, 255};
    static const u16 coords[] = {0, 1, 23, 24, 0x7fff, 0x8000, 0xffff};
    f_save(call);
    for (unsigned i = 0; i < 256; i++) for (unsigned j = 0; j < 5; j++) for (unsigned k = 0; k < 4; k++) {
        state = states[j]; counter = i;
        f_seed(i + j + k);
        f_both8(0, (u8)i);
        f_both8(8, (u8)state);
        f_both8(9, subs[k]);
        f_both16(0x14, coords[i % 7]);
        f_both16(0x18, coords[(i + 2) % 7]);
        f_copy_motion();
        if (state == 0) f_expected[0] |= 2;
        else if (subs[k] == 1) {
            f_put16(0x18, (u16)(f_get16(0x18) - 24));
            f_put32(0x1c, (u32)f_get16(0x14) << 16);
        }
        st17__func_8010F23C((ObjHdr *)f_ptr(0));
        if (state == 0) f_expected[8]++;
        FT_CHECK(f_phase == (state == 0 ? 2u : 1u));
        f_check();
    }
    f_restore();
}
