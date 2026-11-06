/* DATA-OK: independent model of 801131DC..80113444. The signed word
 * comparisons are crossed with neighbors and high bits. Every state edge,
 * ordered call, reset store, and post-callee reload is checked. */
#include "ftcov1k_model.h"
void st1a__func_801131DC(void *, void *, void *);
void functest_st1a_func_801131DC(void) {
    static const s32 frames[] = {-1,0,1,2,0x13,0x14,0x15,0x22,0x23,0x24,
        0x40,0x41,0x42,0x4F,0x50,0x51,0x86,0x87,0x88,0xD1,0xD2,0xD3,
        0xE5,0xE6,0xE7,0xFE,0xFF,0x100,0x12B,0x12C,0x12D,0x10001,0x100E6};
    static const u8 states[] = {0,1,2,3,0x80,0xFF};
    static const u8 other[] = {0,1,2,7,8,9,0xFF};
    unsigned s, o, f, change;
    if (!kbegin()) return;
    for (s = 0; s < 6; s++) for (o = 0; o < 7; o++)
    for (f = 0; f < sizeof frames / sizeof *frames; f++) for (change = 0; change < 2; change++) {
        int value = -1, advance = 0; s32 frame = frames[f];
        kseed(s + o + f + change); kb(8, 0xFF); kb(9, states[s]);
        kb(KOTHER + 9, other[o]); kw(KOTHER + 0x10, frame); kinput();
        if (states[s] == 0) {
            kb(KAUX + 0x12, 0); kevent(FTG_ST1A_4478, kp(0), kp(KAUX), 0);
            kevent(FTG_ST1A_44A0, kp(0), kp(KAUX), 0);
            kevent(FTG_K_14610, kp(0), kp(KAUX), 0);
            if (change) kpoke(9, 0xFF);
            kb(9, ke[9] + 1);
        } else if (states[s] == 1) {
            if (other[o] == 1) {
                if (frame == 1) value = 0x11;
                if (frame == 0x23) value = 0;
            }
            if (other[o] == 2) {
                if (frame == 0xE6 || frame == 0x87 || frame == 0x41 || frame == 0x12C) value = 0;
                if (frame == 0xFF || frame == 0xD2 || frame == 0x50 || frame == 0x14) value = 0x11;
                advance = frame == 0x12C;
            }
            if (value >= 0) {
                kevent(FTG_ST1A_44A0, kp(0), kp(KAUX), value);
                if (change) kpoke(9, 0xFF);
                if (advance) kb(9, ke[9] + 1);
            }
            kevent(FTG_K_14610, kp(0), kp(KAUX), 0);
        } else if (states[s] == 2 && other[o] == 8) {
            kb(0, ke[0] | 2); kevent(FTG_F9C4, kp(0), 0, 0);
            kw(0x158, 0x02000200); kw(0x15C, 0x200); kh(0x15E, 0x4210);
            kb(0xAC, 0x10); kw(0x78, 0); kb(0xAD, 0xFF); kh(KAUX + 2, 0);
            kevent(FTG_ST1A_4478, kp(0), kp(KAUX), 1);
            kevent(FTG_ST1A_44A0, kp(0), kp(KAUX), 0);
            kevent(FTG_ST1A_44C8, kp(0), kp(KAUX), 0);
            if (change) { kpoke(0xAC, 0xE1); kpoke(KAUX + 2, 0x01); kpoke(KAUX + 3, 0x80); kpoke(8, 0x7F); }
            kb(KAUX + 0x12, 1); kb(9, 0); kb(0xA, 0); kb(0xB, 0); kb(8, ke[8] + 1);
            kevent(FTG_22A8, kp(0), ke[0xAC], (s16)krh(KAUX + 2));
        }
        st1a__func_801131DC(ps1ram + KBASE, ps1ram + KBASE + KOTHER, ps1ram + KBASE + KAUX); kfinish();
    }
    kend();
}
