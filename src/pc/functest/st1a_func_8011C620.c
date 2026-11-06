/* DATA-OK: 8011C620..8011C78C assembly model. Signed global >= 2,
 * complete position/fixed-point copies (including pad words), init stores,
 * and four ordered calls. The final <=0 test cannot be taken: +4D8 was
 * just set to 1 with no intervening call or external write. */
#include "ftcov1k_model.h"
void st1a__func_8011C620(void *);
static s8 after_mode;
static long long hook(int id, long long a, long long b, long long c) {
    long long result = khook(id, a, b, c);
    if (id == FTG_K_177CC) ps1ram[0xC1B6B] = (u8)after_mode;
    return result;
}
void functest_st1a_func_8011C620(void) {
    static const s8 modes[] = {-128,-1,0,1,2,3,127};
    unsigned m, seed;
    if (!kbegin()) return;
    ft_gen_hook = hook;
    for (m = 0; m < 7; m++) for (seed = 0; seed < 4; seed++) {
        kseed(seed + m); ps1ram[0xC1B6B] = modes[m]; kinput();
        after_mode = modes[(m + seed) % 7];
        kb(0, ke[0] | 0x42); kevent(FTG_F9C4, kp(0), 0, 0);
        kevent(FTG_K_33500, kp(0), 0, 0);
        kevent(FTG_K_177CC, kp(0x440), kp(0x520), 0);
        /* An opaque fill may change the pad words copied later and the global
         * is loaded after the call. Alternate initial values remain sentinels. */
        kpoke(0x1A, 0xD1 + seed); kpoke(0x28, 0xE7 + seed);
        kw(0x158, 0x02000200); kw(0x15C, 0x42100200); kw(0x51C, 0);
        kw(0x520, after_mode >= 2);
        kh(0x14, 0); kh(0x16, (u16)-0x33); kh(0x18, 0x400);
        memcpy(ke + 0x2C, ke + 0x14, 8);
        kw(0x1C, 0); kw(0x20, (u32)-0x330000); kw(0x24, 0x04000000);
        memcpy(ke + 0x34, ke + 0x1C, 16);
        kb(8, 1); kh(0x54, 0); kh(0x58, 0); kw(0x64, 0); kw(0x44, 0); kw(0x48, 0);
        kh(0x56, 0); kw(0x78, 0); kw(0x10, 0); kb(9, 0);
        kh(0x4D8, 0); kh(0x4DA, 0);
        kevent(FTG_22A8, kp(0), 0, 0);
        st1a__func_8011C620(ps1ram + KBASE); kfinish();
    }
    kend();
}
