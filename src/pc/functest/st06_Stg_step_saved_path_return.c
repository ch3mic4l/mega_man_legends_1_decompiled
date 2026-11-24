/* DATA-OK: synthetic records, arithmetic and call expectations derived from the 288-byte asm.
 * The negative fA7 path copies all eight position bytes, clears bit (old f0B / 2), decrements
 * the byte counter, and adds floor(velocity * (new counter * 50) / 4096) to the saved position.
 * Both paths save the counter before animation and pose calls. The real bit-clear helper runs;
 * counts on that path are bounded to 0..61 so its existing signed shift stays defined. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include <stdint.h>
#include <string.h>

void st06__Stg_step_saved_path_return(StgRec *);
static u8 *active;
static u8 expected[sizeof(StgRec)];
static unsigned phase;
static u16 get16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static u32 get32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void put16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void put32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static long long animate(int kind, long long a, long long b, long long c) {
    FT_CHECK(kind == FTG_2538 && (u8 *)(intptr_t)a == active && b == 0 && c == 0);
    FT_CHECK(phase == 0 && memcmp(active, expected, sizeof expected) == 0);
    /* The saved counter must precede this call, even when the callee changes it. */
    active[0xB] ^= 0xA5;
    expected[0xB] ^= 0xA5;
    phase = 1;
    return 0;
}
static void pose(u8 *rec) {
    FT_CHECK(rec == active && phase == 1);
    FT_CHECK(memcmp(active, expected, sizeof expected) == 0);
    put32(active + 0x2D0, 0xA17C0923u);
    put32(expected + 0x2D0, 0xA17C0923u);
    phase = 2;
}
static void model(void) {
    unsigned axis;
    if ((s8)expected[0xA7] < 0) {
        unsigned old = expected[0xB], left = (u8)(old - 1);
        memcpy(expected + 0x2C, expected + 0x14, 8);
        put32(expected + 0x2D8, get32(expected + 0x2D8) & ~(1u << (old / 2)));
        expected[0xB] = left;
        for (axis = 0; axis < 3; axis++) {
            s32 product = (s16)get16(expected + 0x44 + 2 * axis) * (s32)(left * 50);
            s32 delta = product >= 0 ? product / 4096 : -(s32)((-(int64_t)product + 4095) / 4096);
            put16(expected + 0x14 + 2 * axis, get16(expected + 0x2C8 + 2 * axis) + delta);
        }
        if (left == 0) expected[8]++;
    }
    put32(expected + 0x2DC, expected[0xB]);
}
void functest_st06_Stg_step_saved_path_return(void) {
    static const s8 signs[] = {-128, -1, 0, 1, 127};
    static const s16 speeds[] = {-32768, -4096, -1, 0, 1, 4096, 32767};
    u8 saved[sizeof(StgRec)];
    FtGenHook *oldgen = ft_gen_hook;
    FtPoseAngles *oldpose = ft_hook_Actor_pose_build_yxz;
    unsigned s, count, speed, i;
    active = ps1ram + 0x180000;
    memcpy(saved, active, sizeof saved);
    ft_gen_hook = animate;
    ft_hook_Actor_pose_build_yxz = pose;
    for (s = 0; s < sizeof signs / sizeof signs[0]; s++)
        for (count = 0; count < (signs[s] < 0 ? 62u : 256u); count++)
            for (speed = 0; speed < sizeof speeds / sizeof speeds[0]; speed++) {
                for (i = 0; i < sizeof expected; i++) expected[i] = (u8)(i * 37 + count * 11 + speed);
                expected[0xA7] = signs[s];
                expected[0xB] = count;
                expected[8] = (u8)(count & 1 ? 255 : 17);
                put32(expected + 0x2D8, 0xFFFFFFFFu);
                for (i = 0; i < 3; i++) {
                    put16(expected + 0x44 + i * 2, speeds[(speed + i) % 7]);
                    put16(expected + 0x2C8 + i * 2, (u16)(0x7FFF + count * 1023 + i * 113));
                }
                memcpy(active, expected, sizeof expected);
                model();
                phase = 0;
                st06__Stg_step_saved_path_return((StgRec *)active);
                FT_CHECK(phase == 2 && memcmp(active, expected, sizeof expected) == 0);
            }
    ft_gen_hook = oldgen;
    ft_hook_Actor_pose_build_yxz = oldpose;
    memcpy(active, saved, sizeof saved);
}
