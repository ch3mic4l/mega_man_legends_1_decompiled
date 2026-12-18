/* DATA-OK: patterned synthetic record; offsets and words read from the asm.
 * Asm 8010AE94 ORs 2 into byte +0 (delay slot), calls Table_lookup_entry_stage(rec, NULL), then reads
 * byte +3 (after the call), stores 0x01000100 at +0x158, 0x100 at +0x15C, halfword 0x4210 at
 * +0x15E, 5 at +0xD, word 0 at +0x78, 0x14 at +0xE; byte +3 nonzero: +0xC = 0x1C, +0xF = 0xF0,
 * else +0xC = 0x20, +0xF = 0x10. Then fills arg1: +0 = lb(+0xC) * 10, +2 = lb(+0xD) * 10,
 * +4 = lb(+0xE) * 10, +6 = sign-extended byte +0xF, +8 = 0, +0xA = halfword +0x16 of rec.
 * The hook rewrites byte +3 to prove the branch reads it after the call. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st0b__St0b_init_oscillating_actor(StgRec *, StgTabRec *);
#define REC 0x140000u
#define TAB 0x141000u
static u8 expected[sizeof(StgRec)];
static u8 post03;
static unsigned calls;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static long long call(int kind, long long a, long long b, long long c) {
    calls++;
    FT_CHECK(calls == 1 && kind == FTG_F9C4);
    FT_CHECK(a == (long long)(uintptr_t)(ps1ram + REC) && b == 0 && c == 0);
    snapshot();
    expected[3] = post03; ps1ram[REC + 3] = post03;
    return 0;
}
void functest_st0b_St0b_init_oscillating_actor(void) {
    /* {byte +3 before the call, byte +3 after the call} */
    static const u8 f03s[][2] = {{0, 0}, {1, 1}, {0x80, 0xFF}, {1, 0}, {0, 0x80}};
    const u32 w158 = 0x01000100u, w78 = 0;
    u8 saved[sizeof(expected)], savedt[0x20], tab[0x20]; unsigned k, i;
    memcpy(saved, ps1ram + REC, sizeof(saved)); memcpy(savedt, ps1ram + TAB, sizeof(savedt));
    ft_gen_hook = call;
    for (k = 0; k < sizeof(f03s) / sizeof(f03s[0]); k++) {
        u16 y;
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 37 + k * 11 + 5);
        for (i = 0; i < sizeof(tab); i++) tab[i] = (u8)(i * 7 + k + 0x41);
        expected[3] = f03s[k][0]; post03 = f03s[k][1];
        memcpy(ps1ram + REC, expected, sizeof(expected)); memcpy(ps1ram + TAB, tab, sizeof(tab));
        expected[0] |= 2;
        calls = 0;
        st0b__St0b_init_oscillating_actor((StgRec *)(ps1ram + REC), (StgTabRec *)(ps1ram + TAB));
        FT_CHECK(calls == 1);
        memcpy(expected + 0x158, &w158, 4);
        put16(expected + 0x15C, 0x100); put16(expected + 0x15E, 0x4210);
        expected[0xD] = 5; memcpy(expected + 0x78, &w78, 4); expected[0xE] = 0x14;
        expected[0xC] = post03 ? 0x1C : 0x20; expected[0xF] = post03 ? 0xF0 : 0x10;
        snapshot();
        memcpy(&y, expected + 0x16, 2);
        put16(tab + 0, post03 ? 280 : 320); put16(tab + 2, 50); put16(tab + 4, 200);
        put16(tab + 6, post03 ? 0xFFF0 : 0x10); put16(tab + 8, 0); put16(tab + 0xA, y);
        FT_CHECK(memcmp(ps1ram + TAB, tab, sizeof(tab)) == 0);
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved)); memcpy(ps1ram + TAB, savedt, sizeof(savedt));
}
