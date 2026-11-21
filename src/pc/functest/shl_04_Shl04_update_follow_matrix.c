/* DATA-OK: assembly-derived matrix/call trace with synthetic records. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "common.h"
#include <string.h>

void shl_04__Shl04_update_follow_matrix(u8 *obj, SVECTOR *rot);
#define OBJ 0x140000u
#define SOURCE 0x141000u
#define PTR 0x0dd600u
static u8 original[32], rotation[20];
static SVECTOR expected_offset, expected_rot;
static unsigned events;
static VECTOR *apply(MATRIX *m, SVECTOR *v, VECTOR *out) {
    FT_CHECK(events++ == 0);
    FT_CHECK(memcmp(m, original, 32) == 0);
    FT_CHECK(v->vx == expected_offset.vx && v->vy == expected_offset.vy && v->vz == expected_offset.vz);
    out->vx = (s32)0x7ffffff0u; out->vy = (s32)((1u << 31) + 0x10u); out->vz = 0x12345678;
    return out;
}
static MATRIX *rotate(SVECTOR *v, MATRIX *m) {
    FT_CHECK(events++ == 1);
    FT_CHECK(v->vx == expected_rot.vx && v->vy == expected_rot.vy && v->vz == expected_rot.vz);
    memcpy(m, rotation, 20);
    return m;
}
static MATRIX *multiply(MATRIX *a, MATRIX *b) {
    FT_CHECK(events++ == 2);
    FT_CHECK(memcmp(a, original, 32) == 0 && memcmp(b, rotation, 20) == 0);
    memcpy(a, rotation, 18);
    return a;
}
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
void functest_shl_04_Shl04_update_follow_matrix(void) {
    u8 saved[0x400], saved_src[0x26], expected[0x400];
    u32 saved_ptr, sums[3];
    unsigned i, seed;
    SVECTOR rot;
    memcpy(saved, ps1ram + OBJ, sizeof(saved)); memcpy(saved_src, ps1ram + SOURCE, sizeof(saved_src));
    memcpy(&saved_ptr, ps1ram + PTR, 4);
    ft_hook_ApplyMatrix = apply; ft_hook_RotMatrix = rotate; ft_hook_MulMatrix = multiply;
    for (seed = 0; seed < 16; seed++) {
        for (i = 0; i < sizeof(expected); i++) expected[i] = (u8)(seed * 19u + i * 31u);
        for (i = 0; i < sizeof(rotation); i++) rotation[i] = (u8)(seed * 7u + i * 11u);
        expected_offset.vx = 1000 + seed; expected_offset.vy = -2000 - seed; expected_offset.vz = 3000 - seed;
        rot.vx = 0x100 + seed; rot.vy = 0x200 + seed; rot.vz = -300 - seed; rot.pad = 0; expected_rot = rot;
        w16(ps1ram + SOURCE + 0x20, expected_offset.vx); w16(ps1ram + SOURCE + 0x22, expected_offset.vy); w16(ps1ram + SOURCE + 0x24, expected_offset.vz);
        w32(ps1ram + PTR, (1u << 31) + SOURCE);
        w16(expected + 0x3c0, 0x7ff0 + seed); w16(expected + 0x3c2, 0x8010 + seed); w16(expected + 0x3c4, 100 + seed);
        memcpy(ps1ram + OBJ, expected, sizeof(expected)); memcpy(original, expected + 0x228, 32);
        sums[0] = 0x7ffffff0u + (u32)(s32)(s16)(0x7ff0 + seed);
        sums[1] = ((1u << 31) + 0x10u) + (u32)(s32)(s16)(0x8010 + seed);
        sums[2] = 0x12345678u + 100 + seed;
        memcpy(expected + 0x248, original, 32); memcpy(expected + 0x248, rotation, 18);
        for (i = 0; i < 3; i++) { w16(expected + 0x3c8 + i * 2, sums[i]); w32(expected + 0x248 + 20 + i * 4, sums[i]); }
        events = 0;
        shl_04__Shl04_update_follow_matrix(ps1ram + OBJ, &rot);
        FT_CHECK(events == 3); FT_CHECK(memcmp(ps1ram + OBJ, expected, sizeof(expected)) == 0);
    }
    ft_hook_ApplyMatrix = NULL; ft_hook_RotMatrix = NULL; ft_hook_MulMatrix = NULL;
    memcpy(ps1ram + OBJ, saved, sizeof(saved)); memcpy(ps1ram + SOURCE, saved_src, sizeof(saved_src)); memcpy(ps1ram + PTR, &saved_ptr, 4);
}
