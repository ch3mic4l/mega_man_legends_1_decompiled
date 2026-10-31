/* DATA-OK: synthetic records and expectations derived from the original instructions. */
#include "functest.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <string.h>

void shl_05__func_800D935C(StgRec *rec);

static u16 r16(const u8 *p) { u16 x; memcpy(&x, p, 2); return x; }
static u32 r32(const u8 *p) { u32 x; memcpy(&x, p, 4); return x; }
static void w16(u8 *p, u16 x) { memcpy(p, &x, 2); }
static void w32(u8 *p, u32 x) { memcpy(p, &x, 4); }

void functest_shl_05_func_800D935C(void) {
    static const u16 inputs[] = {0, 1, 0x5fff, 0x6000, 0x6001, 0x7fff, 0x8000, 0x9fff, 0xa000, 0xa001, 0xffff};
    StgRec *rec = (StgRec *)(ps1ram + 0x140000u);
    u8 saved[sizeof(StgRec)], expected[sizeof(StgRec)];
    unsigned a, b, j, axis;
    memcpy(saved, rec, sizeof(saved));
    for (a = 0; a < sizeof(inputs)/sizeof(inputs[0]); a++) {
        for (b = 0; b < sizeof(inputs)/sizeof(inputs[0]); b++) {
            for (j = 0; j < sizeof(expected); j++) expected[j] = (u8)(j * 37u + a * 11u + b);
            for (axis = 0; axis < 3; axis++) {
                u16 sum;
                s32 v;
                w16(expected + 0x44 + 2 * axis, inputs[(a + axis) % (sizeof(inputs)/sizeof(inputs[0]))]);
                w16(expected + 0x4c + 2 * axis, inputs[(b + axis) % (sizeof(inputs)/sizeof(inputs[0]))]);
                sum = (u16)(r16(expected + 0x44 + 2 * axis) + r16(expected + 0x4c + 2 * axis));
                v = sum < 0x8000 ? sum : (s32)sum - 0x10000;
                if (v < -0x6000) v = -0x6000;
                if (v > 0x6000) v = 0x6000;
                w16(expected + 0x44 + 2 * axis, (u16)v);
                w32(expected + 0x1c + 4 * axis, r32(expected + 0x1c + 4 * axis) + ((u32)v << 8));
            }
            /* Set up the input separately from the already computed expected state. */
            for (j = 0; j < sizeof(saved); j++) ((u8 *)rec)[j] = (u8)(j * 37u + a * 11u + b);
            for (axis = 0; axis < 3; axis++) {
                w16((u8 *)rec + 0x44 + 2 * axis, inputs[(a + axis) % (sizeof(inputs)/sizeof(inputs[0]))]); /* PS1-layout */
                w16((u8 *)rec + 0x4c + 2 * axis, inputs[(b + axis) % (sizeof(inputs)/sizeof(inputs[0]))]); /* PS1-layout */
            }
            shl_05__func_800D935C(rec);
            FT_CHECK(memcmp(rec, expected, sizeof(expected)) == 0);
        }
    }
    memcpy(rec, saved, sizeof(saved));
}
