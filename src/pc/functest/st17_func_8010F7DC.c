/* DATA-OK: synthetic inputs. Asm F854..F8C8 tests scene 9,<A,0,A: zero
 * sets 56=-30,58=40,C=0; 9 uses row 1; A uses row 2 and sets 58=30;
 * other values use row 0. F8D0..F900 copies x/y/z (8-byte stride), sets 9,
 * calls F9EC(rec,rec+3), then sizes/colour and 22A8(rec,0,0). */
#include "st17_fixture.h"
void st17__func_8010F7DC(StgRec *);
static long long call(int kind, long long a, long long b, long long c) {
    if (f_phase == 0) {
        FT_CHECK(kind == FTG_F9EC); f_args(a, b, c, 0, (intptr_t)f_ptr(3), 0);
        f_put32(0x158, 0x0c000c00); f_put32(0x15c, 0x42100c00);
    } else {
        FT_CHECK(f_phase == 1 && kind == FTG_22A8); f_args(a, b, c, 0, 0, 0);
    }
    f_phase++;
    return 0;
}
void functest_st17_func_8010F7DC(void) {
    u8 saved_scene = ps1ram[0xc4c50], saved_table[24], table[24];
    memcpy(saved_table, ps1ram + 0x1003c0, 24);
    f_save(call);
    for (unsigned scene = 0; scene < 256; scene++) for (unsigned flag = 0; flag < 256; flag++) {
        f_seed(scene + flag); f_both8(0, (u8)flag); ps1ram[0xc4c50] = (u8)scene;
        for (unsigned i = 0; i < 24; i++) table[i] = (u8)(flag + i * 43 + scene);
        memcpy(ps1ram + 0x1003c0, table, 24);
        f_expected[0] |= 2;
        unsigned row = scene == 9 ? 1 : scene == 10 ? 2 : 0;
        if (scene == 0) {
            f_put16(0x56, (u16)-0x30); f_put16(0x58, 0x40); f_expected[0xc] = 0;
        }
        if (scene == 10) f_put16(0x58, 0x30);
        memcpy(f_expected + 0x14, table + row * 8, 6); f_expected[9] = (u8)(row + 1);
        st17__func_8010F7DC((StgRec *)f_ptr(0));
        FT_CHECK(f_phase == 2); f_check();
        FT_CHECK(ps1ram[0xc4c50] == scene);
        FT_CHECK(memcmp(ps1ram + 0x1003c0, table, 24) == 0);
    }
    f_restore(); ps1ram[0xc4c50] = saved_scene;
    memcpy(ps1ram + 0x1003c0, saved_table, 24);
}
