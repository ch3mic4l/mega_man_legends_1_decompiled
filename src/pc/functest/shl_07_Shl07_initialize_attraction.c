/* DATA-OK: synthetic shell record in ps1ram; assembly-derived callback trace. */
/* shl_07 Shl07_initialize_attraction (state 0 of the attraction shell), FAKEMATCH(frame-pad): Nearobj_mask_clear gets f0D sign-extended (lb), then
 * f0B = 0 and f08 + 1 are stored, then Sound_queue_command_at(0x12B, &pos) runs; every other byte of the record is left as it was. Two f0D
 * values (positive and negative) and f08 = 0xFF (wraps to 0) cover the byte widths. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void shl_07__Shl07_initialize_attraction(StgRec *rec);
#define REC 0x140000u
#define SIZE sizeof(StgRec) /* the whole record (0x574 bytes), so a stray write anywhere in it fails */
static int events[4], nevents;
static s8 want_mask;
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_NEARCLEAR && a == want_mask && b == 0 && c == 0);
    if (nevents < 4) events[nevents++] = kind;
    return 0;
}
static void sound(s16 id, void *pos) {
    FT_CHECK(id == 0x12B && pos == ps1ram + REC + 0x14);
    if (nevents < 4) events[nevents++] = -1;
}
void functest_shl_07_Shl07_initialize_attraction(void) {
    static const int want[] = {FTG_NEARCLEAR, -1};
    static const u8 masks[] = {0x05, 0x9D}, states[] = {0x00, 0xFF};
    u8 saved[SIZE], expected[SIZE];
    unsigned m, s, i;
    memcpy(saved, ps1ram + REC, SIZE);
    ft_gen_hook = hook; ft_hook_Sound_queue_command_at = sound;
    for (m = 0; m < 2; m++) for (s = 0; s < 2; s++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 7u + m * 3u + s + 1u);
        expected[0x0D] = masks[m]; expected[0x08] = states[s];
        memcpy(ps1ram + REC, expected, SIZE);
        want_mask = (s8)masks[m];
        expected[0x0B] = 0; expected[0x08] = (u8)(states[s] + 1u);
        nevents = 0;
        shl_07__Shl07_initialize_attraction((StgRec *)(ps1ram + REC));
        FT_CHECK(nevents == 2 && memcmp(events, want, sizeof(want)) == 0);
        FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    }
    ft_gen_hook = NULL; ft_hook_Sound_queue_command_at = NULL;
    memcpy(ps1ram + REC, saved, SIZE);
}
