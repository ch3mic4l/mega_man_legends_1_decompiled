/* DATA-OK: synthetic records. The asm calls the bearing twice, chooses an
 * arm from the first signed difference, then compares the fresh difference
 * strictly against 0x50. It writes no record bytes. */
#include "functest.h"
#include "wraps.h"
#include "memmap.h"
#include <string.h>
extern u8 D_800B51CC[];
s32 st0b__func_8010DB7C(StgRec *);
static u8 bytes[sizeof(StgRec) + 32] __attribute__((aligned(16))), expected[sizeof(StgRec) + 32];
static u8 player[0x30];
static s32 bearing[2];
static unsigned calls;
static s32 probe(VECTOR *a, VECTOR *b) {
    FT_CHECK(calls < 2 && a == (VECTOR *)(bytes + 16 + 0x1C) && b == (VECTOR *)D_800B51CC);
    FT_CHECK(memcmp(bytes, expected, sizeof(bytes)) == 0 && memcmp(player, D_800B51CC, sizeof(player)) == 0);
    return bearing[calls++];
}
static void exercise(s16 h0, s32 b0, s32 b1, unsigned seed) {
    unsigned i; s32 want;
    for (i = 0; i < sizeof(bytes); i++) bytes[i] = expected[i] = (u8)(i * 43 + seed * 29);
    for (i = 0; i < sizeof(player); i++) player[i] = D_800B51CC[i] = (u8)(i * 19 + seed);
    bearing[0] = b0; bearing[1] = b1; calls = 0;
    memcpy(bytes + 16 + 0x56, &h0, 2); memcpy(expected + 16 + 0x56, &h0, 2);
    want = ((s32)h0 - b0 < 0 ? b1 - (s32)h0 : (s32)h0 - b1) < 0x50;
    FT_CHECK(st0b__func_8010DB7C((StgRec *)(bytes + 16)) == want);
    FT_CHECK(calls == 2 && memcmp(bytes, expected, sizeof(bytes)) == 0);
    FT_CHECK(memcmp(player, D_800B51CC, sizeof(player)) == 0);
}
void functest_st0b_func_8010DB7C(void) {
    static const s32 diffs[] = {-32769, -81, -80, -79, -1, 0, 1, 79, 80, 81, 32768};
    static const s16 hs[] = {-32768, -1, 0, 1, 32767};
    unsigned h, b, d;
    u8 saved[sizeof(player)]; memcpy(saved,D_800B51CC,sizeof(saved));
    ft_hook_func_800310CC = probe;
    for (h = 0; h < sizeof(hs)/sizeof(*hs); h++) for (b = 0; b < 3; b++) for (d = 0; d < sizeof(diffs)/sizeof(*diffs); d++) {
        exercise(hs[h], (s32)hs[h] + (s32)b - 1, (s32)hs[h] + diffs[d], h*33+b*11+d);
    }
    ft_hook_func_800310CC = NULL; memcpy(D_800B51CC,saved,sizeof(saved));
}
