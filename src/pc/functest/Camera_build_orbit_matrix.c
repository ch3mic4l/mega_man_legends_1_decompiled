/* DATA-OK: synthetic camera vectors, matrices and library answers; no game data.
 * Assembly oracle: record the view inputs, rotation/transpose/apply call order,
 * 32-bit low products rounded down at 12 fractional bits, two offset vectors,
 * the previous negated vector, and every RAM/scratchpad store. Library hooks
 * verify each boundary independently and run only during this fixture. */
#include "functest.h"
#include "common.h"
#include "runtime.h"
#include "wraps.h"
#include <stdint.h>
#include <string.h>
#include <stdint.h>
void Camera_build_orbit_matrix(s32 *, s32, s32, s32);
static u8 saved[PS1_RAM_SIZE], expected[PS1_RAM_SIZE];
static u8 saved_sp[PS1_SCRATCH_SIZE], expected_sp[PS1_SCRATCH_SIZE];
static MATRIX rotation, inverse;
static s32 eye[4], distance, yaw, pitch, shifted[3], raw[3], answer[2][3];
static unsigned phase, trig_count;
static u32 seed = 0x37FB4;
static u32 rng(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static s32 signed_word(u32 x) { return x <= 0x7FFFFFFFu ? (s32)x : (s32)((int64_t)x - 4294967296LL); }
static s32 q12(s32 a, s32 b) {
    s32 product = signed_word((u32)((uint64_t)(u32)a * (u32)b));
    return product >= 0 ? product / 4096 : (s32)(-((-(int64_t)product + 4095) / 4096));
}
static s32 trig_value(s32 angle, int cosine) {
    return (s32)((((u32)angle ^ (cosine ? 0x2468u : 0x1357u)) * 17) % 8192) - 4096;
}
static void images(void) {
    FT_CHECK(memcmp(ps1ram, expected, PS1_RAM_SIZE) == 0);
    FT_CHECK(memcmp(g_scratch, expected_sp, PS1_SCRATCH_SIZE) == 0);
}
static void rot_hook(SVECTOR *angles, MATRIX *out) {
    FT_CHECK(phase == 0); FT_CHECK(out == (MATRIX *)(g_scratch + 0xC0));
    FT_CHECK(angles == (SVECTOR *)(ps1ram + 0xA3A10));
    FT_CHECK(angles->vx == (s32)((0u - (u32)pitch) % 4096));
    FT_CHECK(angles->vy == (s32)((u32)yaw % 4096)); FT_CHECK(angles->vz == 0);
    images(); memcpy(out, &rotation, sizeof rotation); memcpy(expected_sp + 0xC0, &rotation, sizeof rotation); phase = 1;
}
static MATRIX *transpose_hook(MATRIX *in, MATRIX *out) {
    FT_CHECK(phase == 1); FT_CHECK(in == (MATRIX *)(g_scratch + 0xC0));
    FT_CHECK(out == (MATRIX *)(g_scratch + 0xE0)); FT_CHECK(memcmp(in, &rotation, sizeof rotation) == 0);
    images(); memcpy(out, &inverse, sizeof inverse); memcpy(expected_sp + 0xE0, &inverse, sizeof inverse); phase = 2; return out;
}
static long long trig_hook(int id, long long a, long long b, long long c) {
    static const int kinds[] = {0,1,0,1,1,0,1,0,1,1};
    static const int is_yaw[] = {1,0,0,1,0,1,0,0,1,0};
    unsigned n = trig_count < 10 ? trig_count : 0; (void)b; (void)c;
    FT_CHECK(trig_count < 10); FT_CHECK(phase == (trig_count < 5 ? 2u : 3u));
    FT_CHECK(id == (kinds[n] ? FTG_RCOS : FTG_RSIN)); FT_CHECK((s32)a == (is_yaw[n] ? yaw : pitch));
    if (trig_count == 5) memcpy(expected_sp + 8, expected_sp + 0xE0, 32);
    images();
    ++trig_count; return trig_value((s32)a, kinds[n]);
}
static VECTOR *apply_hook(MATRIX *matrix, VECTOR *in, VECTOR *out) {
    unsigned pass = phase == 2 ? 0 : 1, i;
    FT_CHECK(phase == 2 || phase == 3); FT_CHECK(trig_count == (pass ? 10u : 5u));
    FT_CHECK(matrix == (MATRIX *)(g_scratch + 0xE0));
    FT_CHECK(memcmp(matrix, expected_sp + 0xE0, sizeof *matrix) == 0);
    if (pass) {
        memcpy(expected_sp + 8, expected_sp + 0xE0, 32);
        memcpy(expected + 0xA3A00, expected + 0xA39F0, 16);
        for (i = 0; i < 3; ++i) {
            s16 neg = (s16)(0u - (u32)raw[i]); s32 wide = neg;
            memcpy(expected_sp + 0x28 + i * 2, &neg, 2); memcpy(expected + 0xA39F0 + i * 4, &wide, 4);
        }
    }
    FT_CHECK(in->vx == (pass ? raw[0] : shifted[0]));
    FT_CHECK(in->vy == (pass ? raw[1] : shifted[1])); FT_CHECK(in->vz == (pass ? raw[2] : shifted[2]));
    FT_CHECK(pass ? out == in : out == (VECTOR *)(g_scratch + 0xF4));
    images(); out->vx = answer[pass][0]; out->vy = answer[pass][1]; out->vz = answer[pass][2];
    if (!pass) memcpy(expected_sp + 0xF4, answer[0], 12);
    ++phase; return out;
}
static void one(unsigned amount, u32 address) {
    unsigned i; s32 ds, sin_y, cos_y, sin_p, cos_p;
    memset(ps1ram, 0xA5, PS1_RAM_SIZE); memset(g_scratch, 0x5A, PS1_SCRATCH_SIZE);
    for (i = 0; i < 4; ++i) eye[i] = (s32)(rng() % 12001) - 6000;
    distance = (s32)(rng() % 16001) - 8000; yaw = (s32)(rng() % 16385) - 8192; pitch = (s32)(rng() % 16385) - 8192;
    if (amount == 0) { eye[0] = 1; eye[1] = -2; eye[2] = 3; eye[3] = 0x13579; distance = 0; yaw = pitch = 0; }
    if (amount >= 32) {
        for (i = 0; i < 4; ++i) eye[i] = signed_word(rng());
        distance = signed_word(rng()); yaw = signed_word(rng()); pitch = signed_word(rng());
        if (amount == 32) { eye[0] = INT32_MIN; eye[1] = 0x7FFFFFFF; pitch = INT32_MIN; distance = pitch; }
    }
    if (address) memcpy(ps1ram + address, eye, 16);
    g_scratch[0x74] = amount;
    for (i = 0; i < sizeof rotation; ++i) ((u8 *)&rotation)[i] = (u8)rng();
    for (i = 0; i < sizeof inverse; ++i) ((u8 *)&inverse)[i] = (u8)rng();
    for (i = 0; i < 6; ++i) answer[i / 3][i % 3] = signed_word(rng());
    memcpy(expected, ps1ram, PS1_RAM_SIZE); memcpy(expected_sp, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(expected + 0x98678, eye, 16); memcpy(expected + 0x98688, &distance, 4); memcpy(expected + 0x9868C, &yaw, 4); memcpy(expected + 0x98690, &pitch, 4);
    { s16 angles[3] = {(s16)((0u - (u32)pitch) % 4096), (s16)((u32)yaw % 4096), 0}; memcpy(expected + 0xA3A10, angles, 6); }
    ds = signed_word((u32)distance * (1u << (amount % 32)));
    sin_y = trig_value(yaw, 0); cos_y = trig_value(yaw, 1); sin_p = trig_value(pitch, 0); cos_p = trig_value(pitch, 1);
    shifted[0] = signed_word((0u - (u32)eye[0]) * (1u << (amount % 32)) + (u32)q12(q12(ds, sin_y), cos_p));
    shifted[1] = signed_word((0u - (u32)eye[1]) * (1u << (amount % 32)) + (u32)q12(ds, sin_p));
    shifted[2] = signed_word((0u - (u32)eye[2]) * (1u << (amount % 32)) + (u32)q12(q12(ds, cos_y), cos_p));
    raw[0] = signed_word((u32)q12(q12(distance, sin_y), cos_p) - (u32)eye[0]);
    raw[1] = signed_word((u32)q12(distance, sin_p) - (u32)eye[1]);
    raw[2] = signed_word((u32)q12(q12(distance, cos_y), cos_p) - (u32)eye[2]);
    if (amount == 0) { FT_CHECK(shifted[0] == -1 && shifted[1] == 2 && shifted[2] == -3); FT_CHECK(raw[0] == -1 && raw[1] == 2 && raw[2] == -3); }
    phase = trig_count = 0;
    ft_hook_RotMatrixYXZ = rot_hook; ft_hook_TransposeMatrix = transpose_hook; ft_hook_ApplyMatrixLV = apply_hook; ft_hook_debris = trig_hook;
    Camera_build_orbit_matrix(address ? (s32 *)(ps1ram + address) : eye, distance, yaw, pitch);
    ft_hook_RotMatrixYXZ = NULL; ft_hook_TransposeMatrix = NULL; ft_hook_ApplyMatrixLV = NULL; ft_hook_debris = NULL;
    memcpy(expected_sp + 0x30, answer[1], 12); FT_CHECK(phase == 4 && trig_count == 10); images();
}
void functest_Camera_build_orbit_matrix(void) {
    unsigned i; memcpy(saved, ps1ram, PS1_RAM_SIZE); memcpy(saved_sp, g_scratch, PS1_SCRATCH_SIZE);
    FT_CHECK(q12(-1, 1) == -1); FT_CHECK(q12(65536, 65536) == 0); FT_CHECK(q12(-4096, 4096) == -4096);
    for (i = 0; i < 32; ++i) one(i, 0);
    for (i = 0; i < 200; ++i) one(i % 13, 0);
    one(32, 0); one(33, 0); one(63, 0); one(255, 0);
    for (i = 0; i < 32; ++i) one(32 + (i * 7) % 224, 0);
    one(1, 0xA39F0); one(1, 0xA3A00);
    memcpy(ps1ram, saved, PS1_RAM_SIZE); memcpy(g_scratch, saved_sp, PS1_SCRATCH_SIZE);
}
