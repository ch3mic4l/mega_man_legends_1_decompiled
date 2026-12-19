/* DATA-OK: patterned synthetic record and a synthetic handler table; offsets and words read from the asm.
 * Asm 80101B94: when byte +8 is 0, calls Table_lookup_entry_stage(rec, NULL), stores 0x00C800C8 at +0x158 and 0x421000C8 at +0x15C,
 * calls Actor_anim_select_yaw_pose(rec, 0, 0), then reloads byte +8 and bumps it. Always: reads byte +9 (after that block) and calls
 * the handler at St15_kind_0A_epilogue_phases[byte 9] with rec, then Math_round_fixed_to_s16(rec+0x1C, rec+0x14) and Actor_anim_tick_b(rec). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "memmap.h"
#include "r4.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st15__Stg_step_kind_0a_epilogue_actor(ObjHdr *);
#define REC 0x140000u
#define TAB 0x102EB4u /* St15_kind_0A_epilogue_phases, 256 entries reachable through a byte index */
#define FN_PHASE (PS1_KSEG0_BASE | 0x026700u)
#define FN_OTHER (PS1_KSEG0_BASE | 0x026704u)
#define P(o) ((long long)(uintptr_t)(ps1ram + REC + (o)))
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static int first;
static u8 f08_after, f09_after;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static void phase(StgRec *r) {
    unsigned n = ++calls;
    FT_CHECK(n == (first ? 3u : 1u));
    FT_CHECK((u8 *)r == ps1ram + REC);
    snapshot();
}
static void other(StgRec *r) { (void)r; FT_CHECK(0); }
static const Ps1FnEntry entries[] = {{FN_PHASE, (void (*)(void))phase}, {FN_OTHER, (void (*)(void))other}};
static const char *const names[] = {"phase", "other"};
static const Ps1FnTable table = {entries, names, 2, NULL, 0};
static long long call(int kind, long long a, long long b, long long c) {
    unsigned n = ++calls;
    unsigned base = first ? 3 : 1;
    if (first && n == 2) { /* both words are stored before Actor_anim_select_yaw_pose */
        const u32 w158 = 0x00C800C8u, w15C = 0x421000C8u;
        memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
    }
    snapshot();
    if (first && n == 1) {
        FT_CHECK(kind == FTG_F9C4 && a == P(0) && b == 0 && c == 0);
    } else if (first && n == 2) {
        FT_CHECK(kind == FTG_22A8 && a == P(0) && b == 0 && c == 0);
        /* byte +8 must be reloaded and byte +9 read after this call */
        ps1ram[REC + 8] = f08_after; expected[8] = (u8)(f08_after + 1);
        ps1ram[REC + 9] = f09_after; expected[9] = f09_after;
    } else if (n == base + 1) {
        FT_CHECK(kind == FTG_30150 && a == P(0x1C) && b == P(0x14) && c == 0);
    } else if (n == base + 2) {
        FT_CHECK(kind == FTG_2488 && a == P(0) && b == 0 && c == 0);
    } else {
        FT_CHECK(0);
    }
    return 0;
}
void functest_st15_Stg_step_kind_0a_epilogue_actor(void) {
    static const u8 counts[] = {0, 1, 0x7F, 0xFF};
    static const u8 phases[] = {0, 1, 2, 7, 0x80, 0xFF};
    u8 saved[sizeof(expected)], savedtab[256 * 4]; unsigned k, j, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    memcpy(savedtab, ps1ram + TAB, sizeof(savedtab));
    pc_r4_install(&table);
    ft_gen_hook = call;
    for (k = 0; k < sizeof(counts); k++) {
        for (j = 0; j < sizeof(phases); j++) {
            u8 entry_f09 = (u8)(phases[j] ^ 0x55); /* only read after the first-time block, which rewrites it */
            u8 idx = counts[k] == 0 ? phases[j] : entry_f09;
            const u32 ph = FN_PHASE, ot = FN_OTHER;
            for (i = 0; i < 256; i++) memcpy(ps1ram + TAB + i * 4, &ot, 4);
            memcpy(ps1ram + TAB + idx * 4u, &ph, 4);
            for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 31 + k * 11 + j * 3 + 5);
            expected[8] = counts[k];
            expected[9] = entry_f09;
            first = counts[k] == 0;
            f08_after = (u8)(0x20 + j * 0x2F);
            f09_after = phases[j];
            memcpy(ps1ram + REC, expected, sizeof(expected));
            calls = 0;
            st15__Stg_step_kind_0a_epilogue_actor((ObjHdr *)(ps1ram + REC));
            FT_CHECK(calls == (first ? 5u : 3u));
            snapshot();
        }
    }
    ft_gen_hook = NULL;
    pc_r4_install(NULL);
    memcpy(ps1ram + TAB, savedtab, sizeof(savedtab));
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
