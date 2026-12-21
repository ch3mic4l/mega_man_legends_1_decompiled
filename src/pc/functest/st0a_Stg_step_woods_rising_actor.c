/* DATA-OK: synthetic record bytes and scene globals, no game data.
 * st0a Stg_step_woods_rising_actor (asm). Copies 8 bytes +0x14 -> +0x2C, 16 bytes +0x1C -> +0x34, 8 bytes +0x54 -> +0x5C,
 * fAD = fAC, then switch on f08 (read once). 0: f00 |= 2; F9EC(r, 0); word +0x158 = 0x02000200, word +0x15C =
 * 0x200, halfword +0x15E = 0x4210, fAC = 0, fAD = 0xFF, f44 = f46 = 0, f08 = reread f08 + 1. 1: byte D_800C4C51
 * == 4 -> f44 = 6, f46 = 0xC, f08++. 2: word D_800C4C58 == 0x96 -> f08++. 3: (s16)f44 < 0xC -> f44 += 2; then
 * (s16)f44 < 0x18 -> f46 += 3. Tail: FEA4(r, (s16)(f44 << 4), (s16)(-f46 << 4), 0); fAC/fAD reread: differ ->
 * 22A8(r, fAC, 0), else 2488(r). Hooks change fields to prove the rereads; complete images at every call. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "objhdr.h"
#include <stdint.h>
#include <string.h>
void st0a__Stg_step_woods_rising_actor(ObjHdr *);
#define REC 0x140000u
#define WIN 0x180u
#define SC51 0xC4C51u
#define SC58 0xC4C58u
static u8 expected[WIN];
static unsigned phase, mode;
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u16 get16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static int image_ok(void) { return memcmp(ps1ram + REC, expected, WIN) == 0; }
static void move(u8 *rec, s32 a, s32 b, s32 c) {
    FT_CHECK(phase == 1 && image_ok() && rec == ps1ram + REC && c == 0);
    FT_CHECK(a == (s16)(get16(expected + 0x44) << 4) && b == (s16)(-(s32)get16(expected + 0x46) << 4));
    poke(0x44, (u8)(expected[0x44] ^ 0x21)); poke(0x08, (u8)(expected[0x08] + 0x40));
    if (mode == 1) { poke(0xAC, 0x33); poke(0xAD, 0x33); }
    if (mode == 2) { poke(0xAC, 0x40); poke(0xAD, 0x41); }
    phase = 2;
}
static long long call(int kind, long long a, long long b, long long c) {
    FT_CHECK(image_ok() && (u8 *)(intptr_t)a == ps1ram + REC);
    if (kind == FTG_SOLSW100_F9EC) {
        unsigned i;
        FT_CHECK(phase == 0 && b == 0 && c == 0);
        /* the stores after the call land on changed bytes; f08 is reread, the copies are not redone */
        poke(0x08, mode == 1 ? 0xFF : (u8)(expected[0x08] ^ 0x37));
        for (i = 0x158; i < 0x160; i++) poke(i, (u8)(0xC0 + i));
        poke(0x44, 0x81); poke(0x45, 0x82); poke(0x46, 0x83); poke(0x47, 0x84); poke(0xAC, 0x85); poke(0xAD, 0x85);
        poke(0x00, (u8)(expected[0x00] ^ 0x10)); poke(0x14, (u8)(expected[0x14] ^ 0x5A)); poke(0x1C, 0x86); poke(0x54, 0x87);
        put32(expected + 0x158, 0x02000200u); put32(expected + 0x15C, 0x200); put16(expected + 0x15E, 0x4210);
        expected[0xAC] = 0; expected[0xAD] = 0xFF; put16(expected + 0x44, 0); put16(expected + 0x46, 0);
        expected[0x08] = (u8)(expected[0x08] + 1);
        phase = 1;
        return 0;
    }
    FT_CHECK(phase == 2);
    if (expected[0xAC] != expected[0xAD]) FT_CHECK(kind == FTG_22A8 && b == expected[0xAC] && c == 0);
    else FT_CHECK(kind == FTG_2488);
    poke(0x08, (u8)(expected[0x08] ^ 0xFF)); poke(0xAC, (u8)(expected[0xAC] + 1));
    phase = 3;
    return 0;
}
static void exercise(unsigned f08, u8 s51, s32 s58, u16 f44, u16 f46, u8 ac, u8 ad, unsigned m, unsigned seed) {
    unsigned i;
    for (i = 0; i < WIN; i++) expected[i] = (u8)(i * 41 + seed * 13 + (i >> 4));
    expected[0x08] = (u8)f08; put16(expected + 0x44, f44); put16(expected + 0x46, f46);
    expected[0xAC] = ac; expected[0xAD] = ad;
    memcpy(ps1ram + REC, expected, WIN);
    ps1ram[SC51] = s51; memcpy(ps1ram + SC58, &s58, 4);
    mode = m; phase = 0;
    memcpy(expected + 0x2C, expected + 0x14, 8); memcpy(expected + 0x34, expected + 0x1C, 16);
    memcpy(expected + 0x5C, expected + 0x54, 8);
    expected[0xAD] = expected[0xAC];
    switch (f08) {
    case 0: expected[0] |= 2; break; /* the rest is modelled in the F9EC hook */
    case 1:
        if (s51 == 4) { put16(expected + 0x44, 6); put16(expected + 0x46, 0xC); expected[0x08]++; }
        break;
    case 2:
        if (s58 == 0x96) expected[0x08]++;
        break;
    case 3:
        if ((s16)get16(expected + 0x44) < 0xC) put16(expected + 0x44, (u16)(get16(expected + 0x44) + 2));
        if ((s16)get16(expected + 0x44) < 0x18) put16(expected + 0x46, (u16)(get16(expected + 0x46) + 3));
        break;
    }
    if (f08 != 0) phase = 1;
    st0a__Stg_step_woods_rising_actor((ObjHdr *)(ps1ram + REC));
    FT_CHECK(phase == 3 && image_ok());
}
void functest_st0a_Stg_step_woods_rising_actor(void) {
    static const u8 s51s[] = {3, 4, 5};
    static const s32 s58s[] = {0x95, 0x96, 0x97, 0x10096};
    static const u16 f44s[] = {0, 0xA, 0xB, 0xC, 0xD, 0x16, 0x17, 0x18, 0x19, 0x7FFF, 0x8000, 0xFFF6, 0xFFFF};
    static const u16 f46s[] = {0, 3, 0x7FFF, 0xFFFE, 0x0800};
    u8 saved[WIN], s51 = ps1ram[SC51], s58[4];
    FtGenHook *oldhook = ft_gen_hook;
    FtMove *oldmove = ft_hook_Actor_move_by_heading;
    int oldwrap = ft_solsw100_entry_wrap;
    unsigned f08, a, b, c, d, e, m, cases = 0;
    memcpy(saved, ps1ram + REC, WIN); memcpy(s58, ps1ram + SC58, 4);
    ft_gen_hook = call; ft_hook_Actor_move_by_heading = move; ft_solsw100_entry_wrap = 1;
    for (f08 = 0; f08 < 256; f08++)
        for (m = 0; m < 3; m++) { exercise(f08, 4, 0x96, 0x10, 0x20, 7, (u8)(7 + m), m, f08 + m); cases++; }
    for (f08 = 0; f08 < 4; f08++) for (a = 0; a < 3; a++) for (b = 0; b < 4; b++) for (c = 0; c < 13; c++)
        for (d = 0; d < 5; d++) for (e = 0; e < 2; e++) for (m = 0; m < 3; m++) {
            exercise(f08, s51s[a], s58s[b], f44s[c], f46s[d], 9, (u8)(9 + e), m, f08 * 7 + c * 3 + d + m);
            cases++;
        }
    FT_CHECK(cases == 256 * 3 + 4 * 3 * 4 * 13 * 5 * 2 * 3);
    ft_gen_hook = oldhook; ft_hook_Actor_move_by_heading = oldmove; ft_solsw100_entry_wrap = oldwrap;
    memcpy(ps1ram + REC, saved, WIN); ps1ram[SC51] = s51; memcpy(ps1ram + SC58, s58, 4);
}
