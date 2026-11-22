/* DATA-OK: synthetic inputs. Asm 1558..15C4 tests scene byte for 5, <6,
 * zero, 7 and A: modes 1/2 call 1990; zero/A write 58=20/40; default mode 0.
 * 15D0..15E8 sets (x,y,z)=(0,-8000,0),9=mode+1 before F9EC(rec,rec+3).
 * 15EC..1614 sets size/colour before 22A8(rec,0,0). All 256 scene values. */
#include "st17_fixture.h"
void st17__St17_init_flyby_actor(StgRec *);
static unsigned scene, mode, counter;
static void place(void) {
    f_put16(0x14, 0); f_put16(0x16, (u16)-8000); f_put16(0x18, 0);
    f_expected[9] = (u8)(mode + 1);
}
static long long call(int kind, long long a, long long b, long long c) {
    unsigned has_setup = scene == 5 || scene == 7;
    if (has_setup && f_phase == 0) {
        FT_CHECK(kind == FTG_ST17_1990); f_args(a, b, c, 0, 0, 0);
        /* Reset may clobber fields that the caller must subsequently replace. */
        f_both16(0x14, 0x1234); f_both16(0x16, 0x5678); f_both16(0x18, 0x9abc);
        f_both8(9, 0xf1); place();
    } else if (f_phase == has_setup) {
        FT_CHECK(kind == FTG_F9EC);
        f_args(a, b, c, 0, (intptr_t)f_ptr(3), 0);
        f_both8(8, (u8)counter);
        f_put32(0x158, 0x02000200); f_put32(0x15c, 0x42100200);
    } else {
        FT_CHECK(f_phase == has_setup + 1 && kind == FTG_22A8);
        f_args(a, b, c, 0, 0, 0);
    }
    f_phase++;
    return 0;
}
void functest_st17_St17_init_flyby_actor(void) {
    u8 saved_scene = ps1ram[0xc4c50];
    FtGenHook *old = ft_hook_st17_init;
    f_save(call); ft_hook_st17_init = call;
    for (scene = 0; scene < 256; scene++) for (unsigned flag = 0; flag < 256; flag++) {
        counter = flag;
        f_seed(scene + flag); f_both8(0, (u8)flag); ps1ram[0xc4c50] = (u8)scene;
        f_expected[0] |= 2;
        mode = scene == 5 ? 1 : scene == 7 ? 2 : scene == 10 ? 3 : 0;
        if (scene == 0 || scene == 10) f_put16(0x58, scene == 0 ? 0x20 : 0x40);
        if (scene != 5 && scene != 7) place();
        st17__St17_init_flyby_actor((StgRec *)f_ptr(0));
        FT_CHECK(f_phase == (scene == 5 || scene == 7 ? 3u : 2u));
        FT_CHECK(ps1ram[0xc4c50] == scene); f_check();
    }
    ft_hook_st17_init = old; f_restore(); ps1ram[0xc4c50] = saved_scene;
}
