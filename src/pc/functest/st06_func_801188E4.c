/* DATA-OK: synthetic PS1-layout records and pool words.
 * Equivalence test of st06 `func_801188E4` (FUNCTIONAL: carry temp across a store), modelled on its asm (208 B):
 *   - func_80031498() (the real pool allocator: first record of the 4-record pool D_800C3580 whose in-use bit of D_80098B20 is clear);
 *     none: return 1 and no store;
 *   - else on the new record n, in this order: byte +0 = 1, +2 = 0xD, +4 = 1, +3 = 0; byte +0xC = the owner's byte +0xA4, +0xF = 1;
 *     words +0x1C/+0x20/+0x24 = the owner's halfwords +0x14/+0x16/+0x18 << 16; halfword +0x56 = the owner's +0x56;
 *     func_80030150(n + 0x1C, n + 0x14); halfwords +0xB0 and +0x6E = 0; Hud_row_take(n, 0, 0, 0x50, 0x305880); return 0.
 * The owner record is never written. Every byte of the owner, the pool (with margins) and the in-use word is a sentinel, and the
 * full images are compared at each callee and at the end; each double changes bytes the later stores must overwrite or keep. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
s32 st06__func_801188E4(StgRec *);
#define OWNER 0x140000u
#define OWNER_LEN 0x100u
#define INUSE 0x00098B20u            /* D_80098B20 */
#define POOL 0x000C3580u             /* D_800C3580: 4 records of 0x5A4 bytes */
#define STRIDE 0x5A4u
#define AREA (POOL - 0x40u)
#define AREA_LEN (4u * STRIDE + 0x80u)
static u8 want_owner[OWNER_LEN], want_area[AREA_LEN];
static u32 want_inuse;
static unsigned stage, slot;
static u8 *rec(void) { return ps1ram + POOL + slot * STRIDE; }
static u8 *w(void) { return want_area + (POOL - AREA) + slot * STRIDE; }
static void p16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void p32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u16 g16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void image(void) {
    u32 inuse; memcpy(&inuse, ps1ram + INUSE, 4);
    FT_CHECK(memcmp(ps1ram + OWNER, want_owner, OWNER_LEN) == 0);
    FT_CHECK(memcmp(ps1ram + AREA, want_area, AREA_LEN) == 0);
    FT_CHECK(inuse == want_inuse);
}
static void poke(unsigned off, u8 v) { w()[off] = rec()[off] = v; }
/* func_80030150 (generic hook): called after every store but +0xB0/+0x6E; it writes the position (+0x14..) and dirties +0xB0/+0x6E. */
static long long gen(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_30150 && stage == 1 && c == 0);
    FT_CHECK((u8 *)(intptr_t)a == rec() + 0x1C && (u8 *)(intptr_t)b == rec() + 0x14);
    image();
    poke(0x14, 0xC1); poke(0x17, 0xC2); poke(0xB0, 0xC3); poke(0xB1, 0xC4); poke(0x6E, 0xC5); poke(0x6F, 0xC6);
    p16(w() + 0xB0, 0); p16(w() + 0x6E, 0); /* the asm clears them after this call */
    stage = 2; return 0;
}
static void hud(u8 *r, s32 a, s32 b, s32 c, s32 d) {
    FT_CHECK(stage == 2 && r == rec() && a == 0 && b == 0 && c == 0x50 && d == 0x305880);
    image(); poke(0x30, 0xD7); stage = 3;
}
static void run(unsigned free_slot, u16 x, u16 y, u16 z, u8 fa4, u16 f56, unsigned seed) {
    u32 inuse = free_slot < 4 ? (0xF0000000u & ~((1u << 31) >> free_slot)) | (0xFFFFFFFu & (seed * 0x9E3779B1u)) : 0xF0000000u | seed;
    unsigned i; s32 got;
    for (i = 0; i < OWNER_LEN; i++) want_owner[i] = (u8)(i * 13u + seed);
    for (i = 0; i < AREA_LEN; i++) want_area[i] = (u8)(i * 7u + seed * 3u + 1u) | 0x10;
    p16(want_owner + 0x14, x); p16(want_owner + 0x16, y); p16(want_owner + 0x18, z); want_owner[0xA4] = fa4; p16(want_owner + 0x56, f56);
    memcpy(ps1ram + OWNER, want_owner, OWNER_LEN); memcpy(ps1ram + AREA, want_area, AREA_LEN); memcpy(ps1ram + INUSE, &inuse, 4);
    want_inuse = inuse; stage = 0; slot = free_slot;
    if (free_slot < 4) {
        u8 *n = w();
        want_inuse |= (1u << 31) >> free_slot; /* the allocator: in-use bit, then its header clears */
        /* PS1-layout: the new record's +0x10, +0x78, +2, +4, +0xC, +8, +6, +0x74 (allocator), then +0, +2, +4, +3, +0xC, +0xF, +0x1C, +0x20, +0x24, +0x56 */
        p32(n + 0x10, 0); p32(n + 0x78, 0); p16(n + 2, 0); p32(n + 4, 0); p32(n + 0xC, 0); p32(n + 8, 0); n[6] = 3; p32(n + 0x74, 0);
        n[0] = 1; n[2] = 0xD; n[4] = 1; n[3] = 0; n[0xC] = fa4; n[0xF] = 1;
        p32(n + 0x1C, (u32)x << 16); p32(n + 0x20, (u32)y << 16); p32(n + 0x24, (u32)z << 16); p16(n + 0x56, g16(want_owner + 0x56));
        stage = 1;
    }
    got = st06__func_801188E4((StgRec *)(ps1ram + OWNER));
    FT_CHECK(got == (free_slot < 4 ? 0 : 1));
    FT_CHECK(stage == (free_slot < 4 ? 3u : 0u));
    image();
}
void functest_st06_func_801188E4(void) {
    static const u16 pos[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF, 0x1234};
    static const u8 bytes[] = {0, 1, 0x7F, 0x80, 0xFF};
    u8 save_owner[OWNER_LEN], save_area[AREA_LEN]; u32 save_inuse;
    FtGenHook *old_gen = ft_gen_hook; FtHudTake *old_hud = ft_hook_Hud_row_take;
    unsigned s, i, k = 0;
    memcpy(save_owner, ps1ram + OWNER, OWNER_LEN); memcpy(save_area, ps1ram + AREA, AREA_LEN); memcpy(&save_inuse, ps1ram + INUSE, 4);
    ft_gen_hook = gen; ft_hook_Hud_row_take = hud;
    for (s = 0; s <= 4; s++)
        for (i = 0; i < 6; i++, k++)
            run(s, pos[i], pos[(i + 2) % 6], pos[(i + 4) % 6], bytes[k % 5], (u16)(pos[(i + 1) % 6] ^ 0x0F0F), k);
    ft_gen_hook = old_gen; ft_hook_Hud_row_take = old_hud;
    memcpy(ps1ram + OWNER, save_owner, OWNER_LEN); memcpy(ps1ram + AREA, save_area, AREA_LEN); memcpy(ps1ram + INUSE, &save_inuse, 4);
}
