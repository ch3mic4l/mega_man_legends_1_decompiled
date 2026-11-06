/* DATA-OK: patterned synthetic record and stage words; offsets read from the asm.
 * Asm 80107724: byte +0 |= 2 (jal delay slot); func_8002F9C4(rec, 0); then 0x02000200 at +0x158, word 0x200
 * at +0x15C, half 0x4210 at +0x15E, word 0x04800000 at +0x37C, +0x35C = 0, half +0x35E = 0, word +0x360 = 0,
 * +0x35D = 1, words +0x388/+0x38C = 0, +0x358 = D_80117BF6, +0x354 = D_80117C94 + +3 * 0x38; D_8011F494 = 1
 * if the byte D_800C1B88 is not 0 and its word & 0xFFFF00 is 0x31900; the bytes +0x14..+0x1B to +0x348, half
 * +0x56 to +0x350; halves +0x54/+0x58/+0x44/+0x48/+0x6E/+0xB0/+0xB2 = 0, word +0x78 = D_80117EB0, word +0x10
 * = 0, +9..+0xB = +0xAC = 0, +8 += 1; func_800322A8(rec, 0, 0); func_80107DD4(rec). Bytes +3, +8, +0x14..+0x1B,
 * half +0x56 and the stage word are read after the first call: its hook rewrites them. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st19__func_80107724(StgRec *);
#define REC 0x140000u
#define STAGEW 0x0C1B88u /* D_800C1B88 (masked) */
#define FLAG 0x11F494u   /* D_8011F494 (masked) */
#define T_BF6 0x117BF6u  /* D_80117BF6 */
#define T_C94 0x117C94u  /* D_80117C94 */
#define T_EB0 0x117EB0u  /* D_80117EB0 */
static u8 expected[sizeof(StgRec)], expected_flag;
static unsigned calls;
static u32 late_word;
static u8 late_f03, late_f08;
static void snapshot(void) {
    FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0);
    FT_CHECK(ps1ram[FLAG] == expected_flag);
}
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static void poke(unsigned off, u8 v) { expected[off] = ps1ram[REC + off] = v; }
static long long call(int kind, long long a, long long b, long long c) {
    static const unsigned h0[] = {0x54, 0x58, 0x44, 0x48, 0x6E, 0xB0, 0xB2};
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    unsigned i;
    FT_CHECK(a == rec && b == 0 && c == 0);
    snapshot();
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4);
        poke(3, late_f03); poke(8, late_f08);
        for (i = 0x14; i < 0x1C; i++) poke(i, (u8)(ps1ram[REC + i] * 5 + 0x21));
        poke(0x56, (u8)(late_f03 ^ 0xC3)); poke(0x57, (u8)(late_f08 + 0x3D));
        memcpy(ps1ram + STAGEW, &late_word, 4);
        /* the stores after this call */
        put32(0x158, 0x02000200u); put32(0x15C, 0x42100200u); put32(0x37C, 0x04800000u);
        expected[0x35C] = 0; put16(0x35E, 0); put32(0x360, 0); expected[0x35D] = 1;
        put32(0x388, 0); put32(0x38C, 0);
        put32(0x358, PS1_KSEG0_BASE + T_BF6); put32(0x354, PS1_KSEG0_BASE + T_C94 + late_f03 * 0x38u);
        if ((s8)(u8)late_word != 0 && (late_word & 0xFFFF00u) == 0x31900u) expected_flag = 1;
        memcpy(expected + 0x348, expected + 0x14, 8); memcpy(expected + 0x350, expected + 0x56, 2);
        for (i = 0; i < sizeof(h0) / sizeof(h0[0]); i++) put16(h0[i], 0);
        put32(0x78, PS1_KSEG0_BASE + T_EB0); put32(0x10, 0);
        expected[9] = expected[0xA] = expected[0xB] = expected[0xAC] = 0;
        expected[8] = (u8)(late_f08 + 1);
    } else if (calls == 1) {
        FT_CHECK(kind == FTG_22A8);
    } else {
        FT_CHECK(calls == 2 && kind == FTG_ST19_7DD4);
    }
    calls++;
    return 0;
}
void functest_st19_func_80107724(void) {
    static const u32 words[] = {0x00031900u, 0x00031901u, 0x00031980u, 0xFF0319FFu, 0x00031A01u, 0x00041901u, 0x00031801u, 0x01000001u};
    static const u8 vals[] = {0, 1, 0x7F, 0xFF};
    static u8 saved[sizeof(expected)];
    u32 saved_word;
    const u8 saved_flag = ps1ram[FLAG];
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned w, k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved)); memcpy(&saved_word, ps1ram + STAGEW, 4);
    ft_gen_hook = call;
    for (w = 0; w < sizeof(words) / sizeof(words[0]); w++) for (k = 0; k < sizeof(vals); k++) {
        late_word = words[w]; late_f03 = vals[k]; late_f08 = vals[(k + w) % 4];
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + w * 11 + k * 5 + 3);
        expected[3] = (u8)(late_f03 ^ 0x11); expected[8] = (u8)(late_f08 ^ 0x22);
        memcpy(ps1ram + REC, expected, sizeof(expected));
        expected_flag = ps1ram[FLAG] = (u8)(0x5A + w + k);
        { const u32 entry = late_word ^ 0x00011900u; memcpy(ps1ram + STAGEW, &entry, 4); } /* the entry word is never the final one */
        expected[0] |= 2;
        calls = 0;
        st19__func_80107724((StgRec *)(ps1ram + REC));
        FT_CHECK(calls == 3);
        snapshot();
    }
    ft_gen_hook = saved_hook;
    ps1ram[FLAG] = saved_flag; memcpy(ps1ram + STAGEW, &saved_word, 4);
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
