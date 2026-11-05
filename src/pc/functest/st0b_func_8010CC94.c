/* DATA-OK: patterned synthetic record and overlay vector; offsets read from the asm.
 * Asm 8010CC94: func_8002F9C4(rec, 0); then 0x02000200 at +0x158, word 0x200 at +0x15C, half 0x4210
 * at +0x15E, half 0 at +0x348, word 0 at +0x34C; the words +0x1C..+0x2B to D_80120350, the bytes
 * +0x14..+0x1B to +0x354; func_8002FFC4(rec + 0x354, D_80120350, (s16)+0x56, 0x100, 0, 0); halves
 * +0x54, +0x58, +0x6E, +0xB0, +0xB2, +0xA and words +0x44, +0x48, +0x78, +0x10 = 0, +8 = 1, +9 = 0;
 * func_800322A8(rec, 0, 0); func_8010CD90(rec). The first hook rewrites the bytes copied later. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0b__func_8010CC94(StgRec *);
#define REC 0x140000u
#define VEC 0x120350u /* D_80120350 (masked) */
static u8 expected[sizeof(StgRec)], expected_vec[16];
static unsigned calls;
static u16 h56;
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    FT_CHECK(memcmp(ps1ram + VEC, expected_vec, sizeof(expected_vec)) == 0);
}
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    unsigned i;
    FT_CHECK(a == rec && b == 0 && c == 0);
    snapshot();
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4);
        /* the copied bytes and +0x56 are read after this call */
        for (i = 0x14; i < 0x2C; i++) expected[i] = ps1ram[REC + i] = (u8)(ps1ram[REC + i] * 3 + 0x11);
        memcpy(ps1ram + REC + 0x56, &h56, 2); put16(0x56, h56);
        put32(0x158, 0x02000200u); put32(0x15C, 0x42100200u); put16(0x348, 0); put32(0x34C, 0);
        memcpy(expected_vec, expected + 0x1C, 16);
        memcpy(expected + 0x354, expected + 0x14, 8);
    } else if (calls == 2) {
        FT_CHECK(kind == FTG_22A8);
    } else {
        FT_CHECK(calls == 3 && kind == FTG_ST0B_CD90);
    }
    calls++;
    return 0;
}
static void move(s16 *pos, s32 *fix, s32 ang, s32 a, s32 b, s32 c) {
    static const unsigned h[] = {0x54, 0x58, 0x6E, 0xB0, 0xB2, 0xA};
    static const unsigned w[] = {0x44, 0x48, 0x78, 0x10};
    unsigned i;
    FT_CHECK(calls == 1 && pos == (s16 *)(ps1ram + REC + 0x354) && fix == (s32 *)(ps1ram + VEC));
    FT_CHECK(ang == (s16)h56 && a == 0x100 && b == 0 && c == 0);
    snapshot();
    for (i = 0; i < sizeof(h) / sizeof(h[0]); i++) put16(h[i], 0);
    for (i = 0; i < sizeof(w) / sizeof(w[0]); i++) put32(w[i], 0);
    expected[8] = 1; expected[9] = 0;
    calls++;
}
void functest_st0b_func_8010CC94(void) {
    static const u16 angs[] = {0, 1, 0x7FFF, 0x8000, 0xFFFF};
    u8 saved[sizeof(expected)], saved_vec[sizeof(expected_vec)];
    FtGenHook *saved_hook = ft_gen_hook;
    FtPosMove *saved_move = ft_hook_func_8002FFC4;
    unsigned k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved)); memcpy(saved_vec, ps1ram + VEC, sizeof(saved_vec));
    ft_gen_hook = call; ft_hook_func_8002FFC4 = move;
    for (k = 0; k < sizeof(angs) / sizeof(angs[0]); k++) {
        h56 = angs[k];
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + k * 11 + 5);
        for (i = 0; i < sizeof(expected_vec); i++) expected_vec[i] = (u8)(i * 7 + k + 0x90);
        put16(0x56, (u16)(h56 ^ 0x5A5A)); /* replaced by the first hook */
        memcpy(ps1ram + REC, expected, sizeof(expected)); memcpy(ps1ram + VEC, expected_vec, sizeof(expected_vec));
        calls = 0;
        st0b__func_8010CC94((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 4);
        snapshot();
    }
    ft_gen_hook = saved_hook; ft_hook_func_8002FFC4 = saved_move;
    memcpy(ps1ram + REC, saved, sizeof(saved)); memcpy(ps1ram + VEC, saved_vec, sizeof(saved_vec));
}
