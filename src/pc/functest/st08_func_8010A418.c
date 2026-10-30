/* DATA-OK: synthetic cases; expectations follow the original's two probes and pitch arithmetic. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include <string.h>

void st08__func_8010A418(StgRec *, s32);
static s16 points[2][4];
static int calls;
static s32 heights[2] = {-71, 83};
static s32 height(s16 *p) {
    if (calls < 2) memcpy(points[calls], p, sizeof(points[0]));
    return heights[calls++];
}
void functest_st08_func_8010A418(void) {
    StgRec rec, initial;
    int axis, sign, speed, step;
    ft_hook_terrain_probe = height;
    for (axis = 0; axis < 2; axis++) for (sign = 0; sign < 2; sign++)
    for (speed = -80; speed <= 80; speed += 80) for (step = 0; step <= 256; step += 256) {
        s32 expected;
        memset(&rec, 0, sizeof(rec));
        rec.pos.x = 300; rec.pos.y = 400; rec.pos.z = -500;
        rec.f56 = ((u32)axis << 10) | ((u32)sign << 11);
        rec.f54 = 1000; rec.f4C = speed;
        initial = rec;
        calls = 0; memset(points, 0x55, sizeof(points));
        st08__func_8010A418(&rec, step);
        FT_CHECK(calls == (step ? 2 : 0));
        if (!step) { FT_CHECK(memcmp(&rec, &initial, sizeof(rec)) == 0); continue; }
        FT_CHECK(points[0][0] == 300 - (axis ? step / 2 : 0));
        FT_CHECK(points[1][0] == 300 + (axis ? step / 2 : 0));
        FT_CHECK(points[0][1] == 272 && points[1][1] == 272);
        FT_CHECK(points[0][2] == -500 - (axis ? 0 : step / 2));
        FT_CHECK(points[1][2] == -500 + (axis ? 0 : step / 2));
        FT_CHECK(points[0][3] == 0 && points[1][3] == 0);
        expected = 1000 + (sign ? 1 : -1) * (83 - (-71)) * 3;
        expected -= speed > 0 ? speed / 2 : speed * 2;
        FT_CHECK(rec.f54 == (s16)expected);
        initial.f54 = (s16)expected;
        FT_CHECK(memcmp(&rec, &initial, sizeof(rec)) == 0);
        /* Mutant: reversing the height difference must be rejected. */
        FT_CHECK(rec.f54 != (s16)(1000 - (sign ? 1 : -1) * 154 * 3 - (speed > 0 ? speed / 2 : speed * 2)));
    }
    /* Assembly truncates each height to s16, and tests only the low half of step. */
    memset(&rec, 0, sizeof(rec));
    rec.f56 = (s16)0x8800; rec.f54 = 0x7ff0;
    initial = rec; calls = 0;
    st08__func_8010A418(&rec, 0x10000);
    FT_CHECK(calls == 0 && memcmp(&rec, &initial, sizeof(rec)) == 0);
    heights[0] = -32768; heights[1] = 0x18000;
    calls = 0;
    st08__func_8010A418(&rec, 0x100);
    FT_CHECK(calls == 2);
    FT_CHECK(rec.f54 == (s16)0x7ff0);
    heights[0] = -32768; heights[1] = 32767;
    rec.f54 = 0x7ff0; initial = rec; calls = 0;
    st08__func_8010A418(&rec, 0x100);
    FT_CHECK(calls == 2 && rec.f54 == (s16)(0x7ff0 + 65535 * 3));
    initial.f54 = (s16)(0x7ff0 + 65535 * 3);
    FT_CHECK(memcmp(&rec, &initial, sizeof(rec)) == 0);
    heights[0] = -71; heights[1] = 83;
    ft_hook_terrain_probe = NULL;
}
