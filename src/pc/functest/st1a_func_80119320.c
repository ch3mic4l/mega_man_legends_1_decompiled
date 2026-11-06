/* DATA-OK: 80119320..80119710 assembly model: 16 tint halfwords,
 * four independent nullable allocations, effect stores, descriptor-byte HP,
 * signed division thresholds, and registration/animation/HUD/tail order. */
#include "ftcov1k_model.h"
void st1a__func_80119320(void *);
extern s32 D_80139738[5];
enum { KALLOC = 8102, KHUD = 8103 };
static u8 *alloc_effect(void) { return (u8 *)(intptr_t)khook(KALLOC, 0, 0, 0); }
static void hud(u8 *r, s32 a, s32 b, s32 c, s32 d) {
    FT_CHECK(a == 0 && b == 0); khook(KHUD, (intptr_t)r, c, d);
}
void functest_st1a_func_80119320(void) {
    static const u8 hpbytes[] = {0,1,127,128,255};
    static const unsigned attachments[] = {5,10,6,11}, marks[] = {0x10F,0x123,0x113,0x127};
    FtAlloc *oldalloc = ft_hook_func_80031518;
    FtHudTake *oldhud = ft_hook_Hud_row_take;
    unsigned mask, h, change, j, n;
    if (!kbegin()) return;
    ft_hook_func_80031518 = alloc_effect; ft_hook_Hud_row_take = hud;
    kglobal = (u8 *)D_80139738;
    for (j = 0; j < 256; j++) {
        u32 addr = PS1_A(ps1ram + 0x190000 + j * 16);
        memcpy(ps1ram + 0x180000 + j * 4, &addr, 4);
    }
    { u32 addr = PS1_A(ps1ram + 0x180000); memcpy(ps1ram + 0x9884C, &addr, 4); }
    for (mask = 0; mask < 16; mask++) for (h = 0; h < 5; h++) for (change = 0; change < 2; change++) {
        unsigned hp;
        kseed(mask + h + change); kb(1, 0xE3); kb(2, h * 57);
        for (j = 0; j < 256; j++) ps1ram[0x190008 + j * 16] = hpbytes[(j + h) % 5];
        memcpy(kg, kglobal, 20); kinput();
        kb(0, ke[0] | 2); kevent(FTG_F9C4, kp(0), 0, 0);
        kw(0x158, 0x02000200); kw(0x15C, 0x200);
        for (j = 0; j < 16; j++) kh(0x186 + j * 8, 0x4210);
        kh(0x54, 0); kh(0x58, 0); kw(0x64, 0); kw(0x44, 0); kw(0x48, 0);
        kh(0x440, 0x26); kw(0x444, 0); kw(0x448, 0); kw(0x458, 0); kw(0x45C, 0);
        kevent(FTG_6478, kp(0x468), 0, (u32)-0x60);
        kw(0x44C, 0); kb(0x492, 0); kb(0x493, 0); kw(0x494, 0);
        kh(0x4B0, 0); kb(0x4B2, 0); kb(0x4B3, 0); kh(0x4BA, 0xFFFF);
        kh(0x4B8, 0); kw(0x4BC, 0);
        for (n = 0; n < 4; n++) {
            unsigned off = KEFF + n * 32, slot = 0x498 + n * 4;
            kevent(KALLOC, 0, 0, 0);
            if (change) { kpoke(1, 0x91 + n); if (n == 3) kpoke(2, 0xFF); }
            kev[kn - 1].result = (mask & (1u << n)) ? kp(off) : 0;
            kw(slot, (mask & (1u << n)) ? PS1_A(ps1ram + KBASE + off) : 0);
            if (mask & (1u << n)) {
                kb(off, 1); kb(off + 2, 0x34); kb(off + 0xC, ke[1]); kb(off + 0xD, attachments[n]);
                kb(marks[n], 0xFF); kb(off + 6, ke[off + 6] | 0x20);
            }
        }
        hp = (unsigned)ps1ram[0x190008 + ke[2] * 16] << 7;
        kh(0x6E, hp); kw(0x78, 0); kw(0x10, 0); kh(0xB0, hp); kh(0xB2, hp);
        kgw(0, (s16)hp / 10 * 9); kgw(4, (s16)hp / 10 * 6);
        kgw(8, (s16)hp / 10 * 4); kgw(12, (s16)hp / 10); kgw(16, -1);
        kw(0x4B4, PS1_A(D_80139738)); kb(8, 1); kb(9, 0); kh(0xA, 0);
        kevent(FTG_22A8, kp(0), 0, 0);
        kevent(KHUD, kp(0), 0x81, 0x805058);
        kevent(FTG_K_19714, kp(0), 0, 0);
        st1a__func_80119320(ps1ram + KBASE); kfinish();
    }
    ft_hook_func_80031518 = oldalloc; ft_hook_Hud_row_take = oldhud; kend();
}
