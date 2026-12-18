/* DATA-OK: synthetic state. Model of 8010FDE0..8010FFD4: dispatch on
 * unsigned +8, signed +C table index, fixed-point copies, signed timer
 * decrement and ordered init/move/animation/collision calls. Callback pokes
 * cover both +C arms and the +8 reload before the state increment. */
#include "ftcov1k_model.h"
void st1a__St1a_step_table_object(void *);
enum { KMOVE = 8101 };
static void move(u8 *r, s32 a, s32 b, s32 c) {
    FT_CHECK(c == 0); khook(KMOVE, (intptr_t)r, a, b);
}
static void fixed(void) {
    unsigned j;
    for (j = 0; j < 3; j++) {
        u32 value = (u32)krh(0x14 + j * 2) << 16;
        kw(0x1C + j * 4, value); kw(0x34 + j * 4, value);
    }
}
void functest_st1a_St1a_step_table_object(void) {
    static const u8 states[] = {0,1,2,3,0x80,0xFF};
    static const u8 timers[] = {0,1,2,0x7F,0x80,0xFF};
    static const s8 indices[] = {-2,-1,0,3,4,5};
    FtMove *oldmove = ft_hook_Actor_move_by_heading;
    unsigned s, t, x, change, j;
    if (!kbegin()) return;
    ft_hook_Actor_move_by_heading = move;
    for (j = 0; j < 24; j++) ps1ram[0x131EF6 + j] = (u8)(j * 29 + 0x81);
    for (s = 0; s < 6; s++) for (t = 0; t < 6; t++)
    for (x = 0; x < 6; x++) for (change = 0; change < 2; change++) {
        unsigned state = states[s]; int ix = indices[x];
        kseed(s + t + x + change); kb(8, state); kb(0xC, (u8)ix); kb(0xD, timers[t]);
        kh(0x14, 0x8001); kh(0x16, 0xFFFF); kh(0x18, 0x7FFF); kinput();
        if (state == 0) {
            kb(0, ke[0] | 2);
            kb(3, ps1ram[0x131EFD + ix * 3]); kb(2, ps1ram[0x131EFC + ix * 3]);
            kevent(FTG_F9C4, kp(0), kp(3), 0);
            if (change) { kpoke(0x14, 0x23); kpoke(0x15, 0x81); }
            kb(2, 0x49); kh(0x54, 0); kw(0x64, 0); kw(0x44, 0); kw(0x48, 0);
            kw(0x70, 0); kw(0x74, 0); kw(0x158, 0x02000200); kw(0x15C, 0x42100200); fixed();
            kevent(FTG_22A8, kp(0), 0, 0);
            if (change) { kpoke(0xC, (x & 1) ? 4 : 5); kpoke(8, 0x7F); }
            if ((s8)ke[0xC] == 4) { kb(0xD, 0x40); kb(8, 2); }
            else kb(8, ke[8] + 1);
        } else if (state == 1 || state == 2) {
            if (state == 1) fixed();
            else {
                kb(0xD, ke[0xD] - 1); kevent(KMOVE, kp(0), 0x20, 0);
                if (change) kpoke(0xD, 0);
                if (ke[0xD] == 0) kb(8, 1);
            }
            kevent(FTG_2488, kp(0), 0, 0);
            if (change) kpoke(0xC, 5);
            ix = (s8)ke[0xC];
            kevent(FTG_C8CC, kp(0), ps1ram[0x131EFE + ix * 3], 0x200);
        }
        st1a__St1a_step_table_object(ps1ram + KBASE); kfinish();
    }
    ft_hook_Actor_move_by_heading = oldmove; kend();
}
