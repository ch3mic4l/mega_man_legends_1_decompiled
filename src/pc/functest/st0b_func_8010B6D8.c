/* DATA-OK: patterned synthetic record, group and descriptor table; offsets read from the asm.
 * Asm 8010B6D8(rec, grp): halves +0x14 = +0x18 = 0, +0x1A = (+0x56 + 0x800) & 0xFFF, +0x1E = (s8)+0xC << 4,
 * +0x1C = (s8)+0xD * 100; +0x14 |= 0x80 if byte +0xE bit 0, else 0x100 if bit 1; if +0x14 & 0x180:
 * +0x20/+0x22 = 1/0x200 if bit 2 else 2/0x100, otherwise 0/0; +0x24 = 0x2D, +0x26 = 0, words +0x34/+0x38
 * = 0, +0x28 = (s8)+0xF * 20, +0x14 |= 8; func_80036478(grp + 0x3C, 0xA, 0); func_8002F9C4(rec, rec + 3);
 * 0x02000200 at +0x158, word 0x200 at +0x15C, word +0x64 = 0; func_8010B8D4(rec, 0x4210); then +0x107 =
 * 0xFF if byte +3 is 1, +0xAD = 0xFF, +0xAC = 0, word +0x78 = 0, half +0x44 = 0, +9..+0xB = 0, half +0x16
 * += 0x100 and word +0x20 = it << 16, +8 = 1, halves +0x6E/+0xB0/+0xB2 = descriptor[+2] byte +8 << 2. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0b__func_8010B6D8(StgRec *, s32 *);
#define REC 0x140000u
#define GRP 0x148000u  /* the second argument */
#define TB 0x149000u   /* the table D_80098844 points at: 256 descriptor addresses */
#define DESC 0x14A000u /* 256 descriptors of 16 bytes */
#define DW 0x98844u    /* D_80098844 */
static u8 expected[sizeof(StgRec)], expected_grp[0x80];
static unsigned calls;
static u8 late_idx, late_f03, dbyte;
static u16 late_h16;
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    FT_CHECK(memcmp(ps1ram + GRP, expected_grp, sizeof(expected_grp)) == 0);
}
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p + off, &v, 2); }
static void put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    snapshot();
    if (calls == 0) {
        FT_CHECK(kind == FTG_6478 && a == (long long)(uintptr_t)(ps1ram + GRP + 0x3C) && b == 0xA && c == 0);
    } else if (calls == 1) {
        FT_CHECK(kind == FTG_F9C4 && a == rec && b == (long long)(uintptr_t)(ps1ram + REC + 3) && c == 0);
        put32(expected, 0x158, 0x02000200u); put32(expected, 0x15C, 0x200u); put32(expected, 0x64, 0);
    } else {
        FT_CHECK(calls == 2 && kind == FTG_ST0B_B8D4 && a == rec && b == 0x4210 && c == 0);
        /* bytes +2, +3 and half +0x16 are read after this call */
        poke(2, late_idx); poke(3, late_f03);
        put16(expected, 0x16, late_h16); memcpy(ps1ram + REC + 0x16, &late_h16, 2);
        ps1ram[DESC + late_idx * 16u + 8] = dbyte;
    }
    calls++;
    return 0;
}
void functest_st0b_func_8010B6D8(void) {
    static const u8 bits[] = {0, 1, 2, 3, 4, 5, 6, 0xFF};
    static const u8 vals[] = {0, 1, 0x7F, 0x80, 0xFF};
    static const u8 f03s[] = {1, 0, 2, 0xFF};
    static const u16 halves[] = {0, 1, 0x7FF, 0xF800, 0xFFFF};
    static u8 saved[sizeof(expected)], saved_grp[sizeof(expected_grp)], saved_tb[0x400], saved_desc[0x1000];
    u32 saved_dw;
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned e, k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved)); memcpy(saved_grp, ps1ram + GRP, sizeof(saved_grp));
    memcpy(saved_tb, ps1ram + TB, sizeof(saved_tb)); memcpy(saved_desc, ps1ram + DESC, sizeof(saved_desc));
    memcpy(&saved_dw, ps1ram + DW, 4);
    put32(ps1ram, DW, PS1_KSEG0_BASE + TB);
    for (i = 0; i < 256; i++) put32(ps1ram, TB + i * 4, PS1_KSEG0_BASE + DESC + i * 16);
    ft_gen_hook = call;
    for (e = 0; e < sizeof(bits); e++) for (k = 0; k < sizeof(vals); k++) {
        const u8 f0C = vals[k], f0D = vals[(k + 1) % 5], f0F = vals[(k + e) % 5];
        const u16 h56 = halves[(k + e) % 5];
        u16 h14 = 0;
        for (i = 0; i < 0x1000; i++) ps1ram[DESC + i] = (u8)(i * 13 + e * 3 + k);
        late_idx = (u8)(k * 50 + e * 3 + 1); late_f03 = f03s[(k + e) % 4]; dbyte = vals[(k + 2 * e) % 5];
        late_h16 = halves[(k + 3 * e) % 5];
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + e * 11 + k * 5 + 3);
        for (i = 0; i < sizeof(expected_grp); i++) expected_grp[i] = (u8)(i * 29 + e * 7 + k + 0x40);
        expected[2] = (u8)(late_idx ^ 0x55); expected[3] = (u8)(late_f03 ^ 1);
        expected[0xC] = f0C; expected[0xD] = f0D; expected[0xE] = bits[e]; expected[0xF] = f0F;
        put16(expected, 0x56, h56);
        memcpy(ps1ram + REC, expected, sizeof(expected)); memcpy(ps1ram + GRP, expected_grp, sizeof(expected_grp));
        /* the group stores before the first call */
        if (bits[e] & 1) h14 = 0x80;
        else if (bits[e] & 2) h14 = 0x100;
        put16(expected_grp, 0x18, 0);
        put16(expected_grp, 0x1A, (u16)((h56 + 0x800) & 0xFFF));
        put16(expected_grp, 0x1E, (u16)((s32)(s8)f0C * 16));
        put16(expected_grp, 0x1C, (u16)((s32)(s8)f0D * 100));
        if (h14 != 0) {
            put16(expected_grp, 0x20, (bits[e] & 4) ? 1 : 2);
            put16(expected_grp, 0x22, (bits[e] & 4) ? 0x200 : 0x100);
        } else {
            put16(expected_grp, 0x20, 0); put16(expected_grp, 0x22, 0);
        }
        put16(expected_grp, 0x24, 0x2D); put16(expected_grp, 0x26, 0);
        put32(expected_grp, 0x34, 0); put32(expected_grp, 0x38, 0);
        put16(expected_grp, 0x28, (u16)((s32)(s8)f0F * 20));
        put16(expected_grp, 0x14, (u16)(h14 | 8));
        calls = 0;
        st0b__func_8010B6D8((StgRec *)(ps1ram + REC), (s32 *)(ps1ram + GRP));
        FT_CHECK(calls == 3);
        if (late_f03 == 1) expected[0x107] = 0xFF;
        expected[0xAD] = 0xFF; expected[0xAC] = 0;
        put32(expected, 0x78, 0); put16(expected, 0x44, 0);
        expected[9] = expected[0xA] = expected[0xB] = 0;
        put16(expected, 0x16, (u16)(late_h16 + 0x100));
        put32(expected, 0x20, (u32)(u16)(late_h16 + 0x100) << 16);
        expected[8] = 1;
        put16(expected, 0x6E, (u16)(dbyte << 2)); put16(expected, 0xB0, (u16)(dbyte << 2));
        put16(expected, 0xB2, (u16)(dbyte << 2));
        snapshot();
    }
    ft_gen_hook = saved_hook;
    memcpy(ps1ram + DW, &saved_dw, 4);
    memcpy(ps1ram + REC, saved, sizeof(saved)); memcpy(ps1ram + GRP, saved_grp, sizeof(saved_grp));
    memcpy(ps1ram + TB, saved_tb, sizeof(saved_tb)); memcpy(ps1ram + DESC, saved_desc, sizeof(saved_desc));
}
