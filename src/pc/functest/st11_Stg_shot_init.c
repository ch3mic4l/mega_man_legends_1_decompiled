/* DATA-OK: synthetic records and matrix outputs. The oracle uses byte offsets,
 * modular MIPS word arithmetic, and the assembly's signed-halfword velocities.
 * Library calls are boundaries: this tests their arguments/order, not GTE math. */
#include "functest.h"
#include "wraps.h"
#include "common.h"
#include "ovl/stgrec.h"
#include "plwork.h"
#include "runtime.h"
#include <string.h>
void st11__Stg_shot_init(StgRec *);
extern u8 St11_aimed_shot_collision_bounds[];
extern s8 D_800B56B7, D_800B56B8;
#define REC 0x140000u
#define SIZE 0x400u
static unsigned event, random_calls, special;
static s16 angle_x, angle_y;
static s32 vector_out[3], random_values[2];
static u8 expected[SIZE];
static void w16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void w32(u8 *p, u32 v) { memcpy(p, &v, 4); }
static u32 r32(const u8 *p) { u32 v; memcpy(&v, p, 4); return v; }
static void next(unsigned n) { FT_CHECK(event++ == n); }
static MATRIX *matrix(void) { return (MATRIX *)(ps1ram + REC + 0x8c); }
static long long generic(int kind, long long a, long long b, long long c) {
    StgRec *r = (StgRec *)(ps1ram + REC);
    FT_CHECK(c == 0);
    switch (kind) {
    case FTG_NEARCLEAR:
        next(0); FT_CHECK(!special && a == -7 && b == 0); return 0;
    case FTG_39B80:
        next(1); FT_CHECK(a == 0 && b == 0); return -32765;
    case FTG_RAND:
        next(2 + random_calls); FT_CHECK(a == 0 && b == 0 && random_calls < 2);
        return random_values[(random_calls++) % 2];
    case FTG_F9C4:
        next(7); FT_CHECK(a == (long long)r && b == 0);
        expected[2] = 0x82;
        FT_CHECK(memcmp(r, expected, SIZE) == 0);
        return 0;
    case FTG_37634:
        next(8); FT_CHECK(a == (long long)Player_work && b == 2);
        FT_CHECK(r->f02 == 0x2e); return 0x1ab;
    default: FT_CHECK(0); return 0;
    }
}
static void rotate(SVECTOR *v, MATRIX *m) {
    next(4); FT_CHECK(m == matrix());
    FT_CHECK(v->vx == angle_x && v->vy == angle_y && v->vz == 0);
    memset(m, 0x3c, sizeof(*m));
}
static MATRIX *scale(MATRIX *m, VECTOR *v) {
    u8 want[sizeof(MATRIX)]; memset(want, 0x3c, sizeof(want));
    next(5); FT_CHECK(m == matrix() && memcmp(m, want, sizeof(want)) == 0);
    FT_CHECK(v->vx == 4096 && v->vy == 4096 && v->vz == 4096);
    memset(m, 0x5a, sizeof(*m)); return m;
}
static VECTOR *apply(MATRIX *m, SVECTOR *v, VECTOR *out) {
    next(6); FT_CHECK(m == matrix());
    FT_CHECK(v->vx == 0 && v->vy == 0 && v->vz == -4096);
    out->vx = vector_out[0]; out->vy = vector_out[1]; out->vz = vector_out[2];
    return out;
}
static long long overlay(int kind, long long a, long long b, long long c) {
    next(kind == FT_STAGEFIX_ROLL_STEP ? 9 : 10);
    FT_CHECK(kind == FT_STAGEFIX_ROLL_STEP || kind == FT_STAGEFIX_REGISTER);
    FT_CHECK(a == (long long)(ps1ram + REC) && b == 0 && c == 0);
    expected[2] = 0x2e; expected[8] = 0; expected[11] = 0xab;
    FT_CHECK(memcmp(ps1ram + REC, expected, SIZE) == 0);
    return 0;
}
static void sound(s16 id, void *pos) {
    next(11); FT_CHECK(id == 0x120 && pos == ps1ram + REC + 0x14);
}
void functest_st11_Stg_shot_init(void) {
    static const s8 modes[] = {-1, 0, 1, 2, 3};
    static const s8 difficulties[] = {-1, 2, 3, 127};
    static const s32 vectors[3][3] = {{-4095, 2047, -33}, {1, -1, 0},
        {2147483647, (-2147483647 - 1), 0x12345678}};
    u8 saved[SIZE]; s8 saved_mode = D_800B56B8, saved_difficulty = D_800B56B7;
    StgRec *r = (StgRec *)(ps1ram + REC);
    unsigned mode, difficulty, v, edge, i, axis, width, shift;
    memcpy(saved, r, SIZE);
    ft_gen_hook = generic; ft_hook_stagefix1 = overlay;
    ft_hook_RotMatrixYXZ = rotate; ft_hook_ScaleMatrix = scale;
    ft_hook_ApplyMatrix = apply; ft_hook_Sound_queue_command_at = sound;
    for (special = 0; special < 2; special++) for (mode = 0; mode < 5; mode++)
    for (difficulty = 0; difficulty < 4; difficulty++) for (v = 0; v < 3; v++) for (edge = 0; edge < 2; edge++) {
        for (i = 0; i < SIZE; i++) expected[i] = (u8)(i * 17u + v);
        expected[3] = special ? 0xc0 : 0x80; expected[8] = 255; expected[13] = (u8)-7;
        w16(expected + 0x64, 0xffff); w16(expected + 0x66, 32764);
        w32(expected + 0x1c, edge ? 0x7ffffff0 : 0x01234567);
        w32(expected + 0x20, edge ? 2147483664u : 0xfedcba98); /* INT32_MIN + 16, as a word. */
        w32(expected + 0x24, 0x0000ffff);
        memcpy(r, expected, SIZE); memcpy(vector_out, vectors[v], sizeof(vector_out));
        D_800B56B8 = modes[mode]; D_800B56B7 = difficulties[difficulty];
        random_values[0] = edge ? 0x12f : 0x120;
        random_values[1] = edge ? 0x230 : 0x23f;
        width = special || modes[mode] == 1 ? 8 : modes[mode] == 0 ? 4 : 16;
        angle_x = (s16)((special ? 32764 : -32765) + 2 * ((random_values[0] % width) - (s32)(width / 2)));
        angle_y = (s16)(4095 + 2 * ((random_values[1] % width) - (s32)(width / 2)));
        /* The two velocity arms implement 15*x / 2 and 25*x / 4 with
         * SRL, followed by SH; position advance uses the signed LH result. */
        shift = !special && difficulties[difficulty] >= 3 ? 1 : 2;
        for (axis = 0; axis < 3; axis++) {
            u32 word = (u32)vector_out[axis];
            u32 product = shift == 1 ? (word << 4) - word : (word << 4) + (word << 3) + word;
            s16 velocity = (s16)(product >> shift);
            unsigned fix = 0x1c + 4 * axis;
            w16(expected + 0x44 + 2 * axis, velocity);
            if (special) w32(expected + fix, r32(expected + fix) + (u32)((s32)velocity * 448));
            w16(expected + 0x14 + 2 * axis, r32(expected + fix) >> 16);
            w16(expected + 0xac + 2 * axis, r32(expected + fix) >> 16);
        }
        expected[0] |= 6; expected[6] |= 0x20;
        w32(expected + 0xc4, 0); w32(expected + 0xc8, 0);
        w32(expected + 0x78, PS1_A(St11_aimed_shot_collision_bounds));
        w16(expected + 0x4c, 0); w16(expected + 0x4e, 0);
        w16(expected + 0x50, 0); w16(expected + 0x7c, 0);
        memcpy(expected + 0x2c, expected + 0x14, 24);
        memset(expected + 0x8c, 0x5a, sizeof(MATRIX));
        w32(expected + 0xb4, 0x02808080);
        event = special ? 2 : 0; random_calls = 0;
        st11__Stg_shot_init(r);
        FT_CHECK(event == 12 && random_calls == 2);
        FT_CHECK(memcmp(r, expected, SIZE) == 0);
    }
    ft_gen_hook = NULL; ft_hook_stagefix1 = NULL; ft_hook_RotMatrixYXZ = NULL;
    ft_hook_ScaleMatrix = NULL; ft_hook_ApplyMatrix = NULL; ft_hook_Sound_queue_command_at = NULL;
    D_800B56B8 = saved_mode; D_800B56B7 = saved_difficulty; memcpy(r, saved, SIZE);
}
