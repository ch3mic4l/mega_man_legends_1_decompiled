/* DATA-OK: synthetic bytes. Assembly-derived event sequence and byte stores;
 * snapshots check the complete record before each call and at return. Callee
 * effects distinguish pre-call stores from post-call clears and byte reloads. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>
void st17__func_80109E5C(StgRec *);
extern s32 D_800C4C58;
#define REC 0x140000u
#define SIZE 0x580u
static u8 expected[SIZE];
static struct { int kind, row; s32 scene; u8 image[SIZE]; } events[4];
static unsigned count, seen, mode;
static s32 model_scene, scene_after;
static void effects(u8 *p, unsigned n) {
    p[0xA] = mode ? 0xFF : 0x37; /* PS1-layout: state byte +A */
    p[0xD] = mode ? 0xFF : 0x51; /* PS1-layout: flag byte +D */
    p[0x4E2] = (u8)(0x81 + n); /* PS1-layout: script cursor byte +4E2 */
}
static void emit(int kind, int row) {
    FT_CHECK(count < 4);
    events[count].kind = kind; events[count].row = row;
    events[count].scene = model_scene;
    memcpy(events[count].image, expected, SIZE);
    effects(expected, count++); model_scene = scene_after;
}
static long long hook(int kind, long long a, long long b, long long c) {
    FT_CHECK(seen < count);
    if (seen >= count) return 0;
    FT_CHECK(kind == events[seen].kind && (void *)(intptr_t)a == ps1ram + REC);
    if (kind == FTG_ST17_A364) {
        FT_CHECK((void *)(intptr_t)b == ps1ram + REC + 0x4E0 && c == events[seen].row); /* PS1-layout */
    } else { FT_CHECK(b == events[seen].row && c == 0); }
    FT_CHECK(D_800C4C58 == events[seen].scene);
    FT_CHECK(memcmp(ps1ram + REC, events[seen].image, SIZE) == 0);
    effects(ps1ram + REC, seen++); D_800C4C58 = scene_after;
    return 0;
}
static void exercise(u8 state, u8 flag, s32 scene, s32 after, unsigned m) {
    unsigned i;
    for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 29 + m * 71);
    expected[0xA] = state; expected[0xD] = flag;
    memcpy(ps1ram + REC, expected, SIZE);
    D_800C4C58 = scene; model_scene = scene; scene_after = after;
    mode = m; count = seen = 0;
    if (state == 0) {
        expected[0xD] = 0; expected[0xA] = 1;
        emit(FTG_ST17_A364, 0);
    }
    if (model_scene == 0x14) expected[0xD]++;
    if (model_scene == 0x23) emit(FTG_ST17_A364, 1);
    else if (model_scene == 0x122) emit(FTG_ST17_A364, 2);
    st17__func_80109E5C((StgRec *)(ps1ram + REC));
    FT_CHECK(count == seen && D_800C4C58 == model_scene);
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
}
void functest_st17_func_80109E5C(void) {
    static const u8 states[] = {0, 1, 0x80, 0xFF};
    static const u8 flags[] = {0, 1, 0x7F, 0xFE, 0xFF};
    static const s32 scenes[] = {-1, 0, 0x13, 0x14, 0x15, 0x22, 0x23, 0x24, 0x121, 0x122, 0x123, 0x10014, 0x10023, 0x10122};
    u8 saved[SIZE]; s32 saved_scene = D_800C4C58;
    unsigned i, j, k, f, m;
    memcpy(saved, ps1ram + REC, SIZE); ft_gen_hook = hook;
    for (i = 0; i < sizeof(states); i++)
        for (f = 0; f < sizeof(flags); f++)
            for (j = 0; j < sizeof(scenes)/sizeof(*scenes); j++)
                for (k = 0; k < sizeof(scenes)/sizeof(*scenes); k++)
                    for (m = 0; m < 2; m++) exercise(states[i], flags[f], scenes[j], scenes[k], m);
    ft_gen_hook = NULL; D_800C4C58 = saved_scene; memcpy(ps1ram + REC, saved, SIZE);
}
