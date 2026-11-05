/* DATA-OK: patterned synthetic record, group and descriptor table; offsets read from the asm.
 * Asm 8010D118(rec, grp): halves +0x14 = 2, +0x18 = +0x1A = 0, +0x1E = byte +0xA of the descriptor
 * (the word at D_80098844)[byte +2]; +0x26 = (s8)+0xD << 9 if (s8)+0xC is 1, else 0; +0x22 = +0x20 = 8,
 * words +0x2C..+0x3C = 0, +0x2A = -1, +0x28 = (s8)+0xE * 200 - 0x6A4; func_80036478(grp + 0x40, 0xB, 0);
 * byte +0 |= 2 (read after the call); func_8002F9C4(rec, 0); then 0x02000200 at +0x158, word 0x200 at
 * +0x15C, half 0x4210 at +0x15E, +0xAD = 0xFF, word +0x64 = 0, +0xAC = 0, word +0x78 = D_8011B454,
 * +8 = 1, +9 = +0xA = 0, halves +0x6E/+0xB0/+0xB2 = descriptor byte +0xB << 4, byte +2 read last. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0b__func_8010D118(StgRec *, s32 *);
#define REC 0x140000u
#define GRP 0x148000u  /* the second argument */
#define TB 0x149000u   /* the table D_80098844 points at: 256 descriptor addresses */
#define DESC 0x14A000u /* 256 descriptors of 16 bytes */
#define DW 0x98844u    /* D_80098844 */
#define DATA_B454 0x11B454u /* D_8011B454 (masked) */
static u8 expected[sizeof(StgRec)], expected_grp[0x80];
static unsigned calls;
static u8 idx[3], dbyte;
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    FT_CHECK(memcmp(ps1ram + GRP, expected_grp, sizeof(expected_grp)) == 0);
}
static void put16(u8 *p, unsigned off, u16 v) { memcpy(p + off, &v, 2); }
static void put32(u8 *p, unsigned off, u32 v) { memcpy(p + off, &v, 4); }
static void set_idx(u8 v) { expected[2] = ps1ram[REC + 2] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    snapshot();
    if (calls == 0) {
        FT_CHECK(kind == FTG_6478 && a == (long long)(uintptr_t)(ps1ram + GRP + 0x40) && b == 0xB && c == 0);
        expected[0] = ps1ram[REC] = (u8)(ps1ram[REC] ^ 0x5D); /* byte +0 is read after this call */
        set_idx(idx[1]);
        expected[0] |= 2;
    } else {
        FT_CHECK(calls == 1 && kind == FTG_F9C4 && a == rec && b == 0 && c == 0);
        set_idx(idx[2]); /* byte +2 is read after this call too */
        ps1ram[DESC + idx[2] * 16u + 0xB] = dbyte;
    }
    calls++;
    return 0;
}
void functest_st0b_func_8010D118(void) {
    static const u8 kinds[] = {0, 1, 2, 0xFF};
    static const u8 vals[] = {0, 1, 0x7F, 0x80, 0xFF};
    static u8 saved[sizeof(expected)], saved_grp[sizeof(expected_grp)], saved_tb[0x400], saved_desc[0x1000];
    u32 saved_dw;
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned c, k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved)); memcpy(saved_grp, ps1ram + GRP, sizeof(saved_grp));
    memcpy(saved_tb, ps1ram + TB, sizeof(saved_tb)); memcpy(saved_desc, ps1ram + DESC, sizeof(saved_desc));
    memcpy(&saved_dw, ps1ram + DW, 4);
    put32(ps1ram, DW, PS1_KSEG0_BASE + TB);
    for (i = 0; i < 256; i++) put32(ps1ram, TB + i * 4, PS1_KSEG0_BASE + DESC + i * 16);
    ft_gen_hook = call;
    for (c = 0; c < sizeof(kinds); c++) for (k = 0; k < sizeof(vals); k++) {
        const u8 f0D = vals[k], f0E = vals[(k + c) % 5];
        u16 v;
        for (i = 0; i < 0x1000; i++) ps1ram[DESC + i] = (u8)(i * 13 + c * 3 + k);
        idx[0] = (u8)(k * 50 + c); idx[1] = (u8)(idx[0] + 7); idx[2] = (u8)(idx[0] + 0x81);
        dbyte = vals[(k + 2 * c) % 5];
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + c * 11 + k * 5 + 3);
        for (i = 0; i < sizeof(expected_grp); i++) expected_grp[i] = (u8)(i * 29 + c * 7 + k + 0x40);
        expected[2] = idx[0]; expected[0xC] = kinds[c]; expected[0xD] = f0D; expected[0xE] = f0E;
        memcpy(ps1ram + REC, expected, sizeof(expected)); memcpy(ps1ram + GRP, expected_grp, sizeof(expected_grp));
        /* the stores before the first call */
        put16(expected_grp, 0x14, 2); put16(expected_grp, 0x18, 0); put16(expected_grp, 0x1A, 0);
        put16(expected_grp, 0x1E, ps1ram[DESC + idx[0] * 16u + 0xA]);
        put16(expected_grp, 0x26, kinds[c] == 1 ? (u16)((s32)(s8)f0D * 0x200) : 0);
        put16(expected_grp, 0x22, 8); put16(expected_grp, 0x20, 8);
        for (i = 0x2C; i < 0x40; i += 4) put32(expected_grp, i, 0);
        put16(expected_grp, 0x2A, 0xFFFF);
        put16(expected_grp, 0x28, (u16)((s32)(s8)f0E * 200 - 0x6A4));
        calls = 0;
        st0b__func_8010D118((StgRec *)(ps1ram + REC), (s32 *)(ps1ram + GRP));
        FT_CHECK(calls == 2);
        put32(expected, 0x158, 0x02000200u); put32(expected, 0x15C, 0x42100200u);
        expected[0xAD] = 0xFF; put32(expected, 0x64, 0); expected[0xAC] = 0;
        put32(expected, 0x78, PS1_KSEG0_BASE + DATA_B454);
        expected[8] = 1; expected[9] = 0; expected[0xA] = 0;
        v = (u16)(dbyte << 4);
        put16(expected, 0x6E, v); put16(expected, 0xB0, v); put16(expected, 0xB2, v);
        snapshot();
    }
    ft_gen_hook = saved_hook;
    memcpy(ps1ram + DW, &saved_dw, 4);
    memcpy(ps1ram + REC, saved, sizeof(saved)); memcpy(ps1ram + GRP, saved_grp, sizeof(saved_grp));
    memcpy(ps1ram + TB, saved_tb, sizeof(saved_tb)); memcpy(ps1ram + DESC, saved_desc, sizeof(saved_desc));
}
