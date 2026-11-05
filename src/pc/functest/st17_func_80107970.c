/* DATA-OK: synthetic PS1-layout record and scene keys. Assembly selects
 * seven keys; 1E calls 22A8(2,0) before 7AA4(0), 78 only 22A8(3,0).
 * Other selected keys call 7AA4 with rows 1..5; defaults have no effects. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st17__func_80107970(StgRec *);
extern s32 D_800C4C58;
#define BASE 0x140000u
#define SIZE 0x600u
static u8 expected[SIZE];
static unsigned calls, count;
static int kinds[2], rows[2];
static s32 scene;
static u8 *rec(void) { return ps1ram + BASE + 16; }
static void image(void) {
    FT_CHECK(memcmp(ps1ram + BASE, expected, SIZE) == 0 && D_800C4C58 == scene);
}
static long long hook(int k, long long a, long long b, long long c) {
    if (calls >= count) { FT_CHECK(0); return 0; }
    image(); FT_CHECK(calls < count && k == kinds[calls] && (void *)(intptr_t)a == rec());
    if (k == FTG_22A8) FT_CHECK(b == rows[calls] && c == 0);
    else FT_CHECK(k == FTG_ST17_7AA4 && (void *)(intptr_t)b == rec() + 0x4E0 && c == rows[calls]);
    calls++;
    expected[16 + 8] = rec()[8] = (u8)(0x91 + calls);
    expected[16 + 0x4E2] = rec()[0x4E2] = (u8)(0x71 + calls);
    scene = D_800C4C58 = -127; /* selection is complete before the first call */
    return 0;
}
static void run(s32 key) {
    unsigned i;
    count = calls = 0;
    switch (key) {
    case 0x1E: kinds[count] = FTG_22A8; rows[count++] = 2; kinds[count] = FTG_ST17_7AA4; rows[count++] = 0; break;
    case 0x2D: kinds[count] = FTG_ST17_7AA4; rows[count++] = 1; break;
    case 0x5F: kinds[count] = FTG_ST17_7AA4; rows[count++] = 2; break;
    case 0x64: kinds[count] = FTG_ST17_7AA4; rows[count++] = 3; break;
    case 0x78: kinds[count] = FTG_22A8; rows[count++] = 3; break;
    case 0x8C: kinds[count] = FTG_ST17_7AA4; rows[count++] = 4; break;
    case 0xBE: kinds[count] = FTG_ST17_7AA4; rows[count++] = 5; break;
    }
    for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 23 + (u32)key);
    memcpy(ps1ram + BASE, expected, SIZE); scene = D_800C4C58 = key;
    st17__func_80107970((StgRec *)rec());
    image(); FT_CHECK(calls == count);
}
void functest_st17_func_80107970(void) {
    s32 key;
    ft_gen_hook = hook;
    for (key = -1; key <= 0x100; key++) run(key);
    run(0x1001E); run(0x7FFFFFFF); run(-0x7FFFFFFF - 1); run(-0x10000 + 0x2D);
    ft_gen_hook = NULL;
}
