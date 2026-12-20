/* DATA-OK: patterned synthetic record; offsets and words read from the asm.
 * Asm 80101350 (twin 801016EC, same asm): when byte +8 is 0, calls Table_lookup_entry_stage(rec, NULL),
 * stores 0x02000200 at +0x158 and 0x42100200 at +0x15C, calls Actor_anim_select_yaw_pose(rec, 1, 0),
 * then reloads byte +8 and bumps it. Always: Math_round_fixed_to_s16(rec+0x1C, rec+0x14), Actor_anim_tick_b(rec),
 * then reads byte +0 and, if bit 2 is set, calls Shadow_queue_actor(rec, 0x32, 0x2AB, 0). */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "runtime.h"
#include "objhdr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>
void st1e__Ending_step_kind_09_effect(ObjHdr *);
void st1e__Ending_step_kind_34_effect(ObjHdr *);
#define REC 0x140000u
#define P(o) ((long long)(uintptr_t)(ps1ram + REC + (o)))
static u8 expected[sizeof(StgRec)];
static unsigned calls;
static int first; /* byte +8 was 0 on entry */
static u8 f00_after, f08_after;
static void snapshot(void) { FT_CHECK(memcmp(ps1ram + REC, expected, sizeof(expected)) == 0); }
static long long call(int kind, long long a, long long b, long long c) {
    unsigned n = ++calls;
    unsigned base = first ? 2 : 0;
    if (first && n == 2) { /* both words are stored before Actor_anim_select_yaw_pose */
        const u32 w158 = 0x02000200u, w15C = 0x42100200u;
        memcpy(expected + 0x158, &w158, 4); memcpy(expected + 0x15C, &w15C, 4);
    }
    snapshot();
    if (first && n == 1) {
        FT_CHECK(kind == FTG_F9C4 && a == P(0) && b == 0 && c == 0);
    } else if (first && n == 2) {
        FT_CHECK(kind == FTG_22A8 && a == P(0) && b == 1 && c == 0);
        /* the bump must reload byte +8 after this call */
        ps1ram[REC + 8] = f08_after; expected[8] = (u8)(f08_after + 1);
    } else if (n == base + 1) {
        FT_CHECK(kind == FTG_30150 && a == P(0x1C) && b == P(0x14) && c == 0);
    } else if (n == base + 2) {
        FT_CHECK(kind == FTG_2488 && a == P(0) && b == 0 && c == 0);
        /* the bit-2 test must read byte +0 after this call */
        ps1ram[REC] = f00_after; expected[0] = f00_after;
    } else if (n == base + 3) {
        FT_CHECK(kind == FTG_C8CC && a == P(0) && b == 0x32 && c == 0x2AB);
    } else {
        FT_CHECK(0);
    }
    return 0;
}
static void run(void (*fn)(ObjHdr *)) {
    static const u8 counts[] = {0, 1, 0x7F, 0xFF};
    static const u8 f00s[] = {0x00, 0x02, 0xFD, 0xFF, 0x03};
    u8 saved[sizeof(expected)]; unsigned k, j, i;
    memcpy(saved, ps1ram + REC, sizeof(saved));
    ft_gen_hook = call;
    for (k = 0; k < sizeof(counts); k++) {
        for (j = 0; j < sizeof(f00s); j++) {
            for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(i * 47 + k * 13 + j * 5 + 7);
            expected[8] = counts[k];
            f00_after = f00s[j];
            expected[0] = (u8)(f00_after ^ 2); /* entry bit 2 is the opposite of the post-2488 one */
            f08_after = (u8)(0x40 + j * 0x30);
            first = counts[k] == 0;
            memcpy(ps1ram + REC, expected, sizeof(expected));
            calls = 0;
            fn((ObjHdr *)(ps1ram + REC));
            FT_CHECK(calls == (first ? 2u : 0u) + 2u + ((f00_after & 2) ? 1u : 0u));
            snapshot();
        }
    }
    ft_gen_hook = NULL;
    memcpy(ps1ram + REC, saved, sizeof(saved));
}
void functest_st1e_Ending_step_kind_09_effect(void) { run(st1e__Ending_step_kind_09_effect); }
void functest_st1e_Ending_step_kind_34_effect(void) { run(st1e__Ending_step_kind_34_effect); }
