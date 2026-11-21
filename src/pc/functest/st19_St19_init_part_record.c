/* DATA-OK: patterned synthetic record and descriptor table; offsets read from the asm.
 * Asm 801039B8: halves +0x54/+0x58 = 0, byte +0 |= 0x42 (jal delay slot); func_8002F9C4(rec, 0);
 * 0x02000200 at +0x158, word 0x200 at +0x15C, words +0x64/+0x70/+0x74 = 0; func_80036478(rec + 0x300,
 * 0, -0x60); then (the word at D_80098844, read after the call) + 0x104 gives a descriptor: halves +0x330/
 * +0x332 = 0, word +0x78 = D_801179CC, +0x73 = descriptor +0xA, half +0x32C = descriptor +0xC << 4 (read
 * after the +0x73 store), +0x34B = +0x34C = 0, words +0x2C8/+0x2CC = 0, +8 = 1, half +0x15E = 0, half
 * +0x32E = descriptor +0xC << 4 again, halves +0x186 + 8i (i < 5) = 0x4210, +0xAC = 0; func_800322A8(rec, 0,
 * 0); then halves +0x334 = 0x960, +0x344 = 0xB4, +0x349 = +0x34A = 0, halves +0x336..+0x33A = 0, +0x34D =
 * 0, words +0x2E8 + 8i (i < 3) = 0. One case points the descriptor into the record (+0x67) so that +0xC is
 * the +0x73 byte just stored. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st19__St19_init_part_record(u8 *);
#define REC 0x140000u
#define TB 0x149000u   /* the table D_80098844 points at */
#define DESC 0x14A000u /* the descriptor */
#define DW 0x98844u    /* D_80098844 */
#define T_9CC 0x1179CCu /* D_801179CC (masked) */
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static u32 desc; /* masked descriptor address */
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void put16(unsigned off, u16 v) { memcpy(expected + off, &v, 2); }
static void put32(unsigned off, u32 v) { memcpy(expected + off, &v, 4); }
static long long call(int kind, long long a, long long b, long long c) {
    const long long rec = (long long)(uintptr_t)(ps1ram + REC);
    unsigned i;
    snapshot();
    if (calls == 0) {
        FT_CHECK(kind == FTG_F9C4 && a == rec && b == 0 && c == 0);
        put32(0x158, 0x02000200u); put32(0x15C, 0x200u); put32(0x64, 0); put32(0x70, 0); put32(0x74, 0);
    } else if (calls == 1) {
        u8 dc;
        FT_CHECK(kind == FTG_6478 && a == (long long)(uintptr_t)(ps1ram + REC + 0x300) && b == 0);
        FT_CHECK(c == (long long)(u32)-0x60);
        /* the table word and its descriptor slot are read after this call */
        { const u32 t = PS1_KSEG0_BASE + TB, d = PS1_KSEG0_BASE + desc; memcpy(ps1ram + DW, &t, 4); memcpy(ps1ram + TB + 0x104, &d, 4); }
        put16(0x330, 0); put16(0x332, 0); put32(0x78, PS1_KSEG0_BASE + T_9CC);
        expected[0x73] = ps1ram[desc + 0xA];
        if (desc == REC + 0x67) dc = expected[0x73]; /* +0xC is +0x73 itself */
        else dc = ps1ram[desc + 0xC];
        put16(0x32C, (u16)(dc << 4));
        expected[0x34B] = expected[0x34C] = 0; put32(0x2C8, 0); put32(0x2CC, 0); expected[8] = 1;
        put16(0x15E, 0); put16(0x32E, (u16)(dc << 4));
        for (i = 0; i < 5; i++) put16(0x186 + i * 8, 0x4210);
        expected[0xAC] = 0;
    } else {
        FT_CHECK(calls == 2 && kind == FTG_22A8 && a == rec && b == 0 && c == 0);
    }
    calls++;
    return 0;
}
void functest_st19_St19_init_part_record(void) {
    static const u8 vals[] = {0, 1, 0x0F, 0x10, 0x80, 0xFF};
    static u8 saved[sizeof(expected)], saved_tb[0x108], saved_desc[0x10];
    u32 saved_dw;
    FtGenHook *saved_hook = ft_gen_hook;
    unsigned k, a, i;
    memcpy(saved, ps1ram + REC, sizeof(saved)); memcpy(saved_tb, ps1ram + TB, sizeof(saved_tb));
    memcpy(saved_desc, ps1ram + DESC, sizeof(saved_desc)); memcpy(&saved_dw, ps1ram + DW, 4);
    ft_gen_hook = call;
    for (a = 0; a < 2; a++) for (k = 0; k < sizeof(vals); k++) {
        desc = a ? REC + 0x67 : DESC;
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + k * 11 + a * 5 + 3);
        for (i = 0; i < 0x10; i++) ps1ram[DESC + i] = (u8)(i * 13 + k + 0x20);
        ps1ram[DESC + 0xA] = vals[k]; ps1ram[DESC + 0xC] = vals[(k + 3) % sizeof(vals)];
        expected[0x71] = vals[(k + 1) % sizeof(vals)]; /* descriptor +0xA in the aliased case */
        memcpy(ps1ram + REC, expected, sizeof(expected));
        /* stale table words: replaced by the second hook */
        { const u32 t = PS1_KSEG0_BASE + TB + 0x40; memcpy(ps1ram + DW, &t, 4); }
        memset(ps1ram + TB, 0, sizeof(saved_tb));
        put16(0x54, 0); put16(0x58, 0); expected[0] |= 0x42;
        calls = 0;
        st19__St19_init_part_record(ps1ram + REC);
        FT_CHECK(calls == 3);
        put16(0x334, 0x960); put16(0x344, 0xB4); expected[0x349] = expected[0x34A] = 0;
        put16(0x336, 0); put16(0x338, 0); put16(0x33A, 0); expected[0x34D] = 0;
        for (i = 0; i < 3; i++) put32(0x2E8 + i * 8, 0);
        snapshot();
    }
    ft_gen_hook = saved_hook;
    memcpy(ps1ram + DW, &saved_dw, 4);
    memcpy(ps1ram + REC, saved, sizeof(saved)); memcpy(ps1ram + TB, saved_tb, sizeof(saved_tb));
    memcpy(ps1ram + DESC, saved_desc, sizeof(saved_desc));
}
