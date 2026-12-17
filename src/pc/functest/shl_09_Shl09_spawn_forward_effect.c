/* DATA-OK: synthetic effect records, aim inputs and constants. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "common.h"
#include "ovl/shlrec.h"
#include <stdlib.h>
#include <string.h>
void shl_09__Shl09_spawn_forward_effect(ShlSrc *rec);
extern u8 D_800B5558[];
extern s16 D_800B5206[];
#define REC 0x1a0000u
#define FX 0x1b0000u
#define FLAG 0x000A3960u /* Camera_shot_pitch_enabled (byte): Camera_get_shot_pitch's camera flag */
#define WORD 0x000A396Cu /* D_800A396C (word): the aim it returns */
#define FXSIZE 0x100u
static unsigned step, available, seed;
static s32 aim, vec[3];
static void put16(u8 *p, unsigned n, u16 v) { memcpy(p + n, &v, 2); }
static s16 get16(const u8 *p, unsigned n) { s16 v; memcpy(&v, p + n, 2); return v; }
/* Shl09_calculate_forward_step (the forward step, length 0x64): RotMatrixYXZ of (aim, player yaw, 0), ScaleMatrix by 0x1000s, ApplyMatrix of
 * (0, 0, -0x1000); the hooks check those inputs and return seeded vector words. */
static void rotate(SVECTOR *r, MATRIX *m) {
    FT_CHECK(step == 0 && r->vx == (s16)aim && r->vy == D_800B5206[0] && r->vz == 0); step = 1;
    memset(m, 0, sizeof *m);
}
static MATRIX *scale(MATRIX *m, VECTOR *v) {
    FT_CHECK(step == 1 && v->vx == 0x1000 && v->vy == 0x1000 && v->vz == 0x1000); step = 2;
    return m;
}
static VECTOR *apply(MATRIX *m, SVECTOR *v, VECTOR *out) {
    (void)m;
    FT_CHECK(step == 2 && v->vx == 0 && v->vy == 0 && v->vz == -0x1000); step = 3;
    out->vx = vec[0]; out->vy = vec[1]; out->vz = vec[2];
    return out;
}
static u8 *allocate(void) { FT_CHECK(step == 3); step = 4; return available ? ps1ram + FX : NULL; }
/* Instruction-derived model: the 8 bytes of D_800B5558 copied (unaligned), the forward step taken, each of its three halfwords
 * (lh, signed) << 8 added to the source halfword (lh) << 16; then the allocation. With a record: byte +0 = 1, +3 = 2, +2 = the
 * caller's b2, +0xC = its b1, and the upper halfwords of the three sums at +0x90/+0x92/+0x94. Nothing else is written. */
void functest_shl_09_Shl09_spawn_forward_effect(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *initial = malloc(PS1_RAM_SIZE), want[FXSIZE];
    FtRotYXZ *old_rot = ft_hook_RotMatrixYXZ; FtScaleMat *old_scale = ft_hook_ScaleMatrix;
    FtApplyMatrix *old_apply = ft_hook_ApplyMatrix; FtFxAlloc *old_alloc = ft_hook_Pool_take_child_effect_slot;
    u8 *r = ps1ram + REC, *fx = ps1ram + FX; unsigned i;
    FT_CHECK(saved != NULL && initial != NULL); if (!saved || !initial) { free(saved); free(initial); return; }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_hook_RotMatrixYXZ = rotate; ft_hook_ScaleMatrix = scale; ft_hook_ApplyMatrix = apply; ft_hook_Pool_take_child_effect_slot = allocate;
    for (available = 0; available < 2; available++) for (seed = 0; seed < 128; seed++) {
        s16 out[3];
        for (i = 0; i < 0x20; i++) r[i] = (u8)(seed * 11u + i * 37u + 1u);
        memset(fx, 0x5a, FXSIZE);
        for (i = 0; i < 8; i++) D_800B5558[i] = (u8)(seed * 23u + i * 71u + 5u);
        aim = (s32)(seed * 0x10301u) - 0x400000; D_800B5206[0] = (s16)(seed * 0x1d3u - 0x7000);
        ps1ram[FLAG] = 1; memcpy(ps1ram + WORD, &aim, 4);
        for (i = 0; i < 3; i++) vec[i] = (s32)((seed * 97u + i * 0x2f1u) & 0x1fffu) - 0x1000;
        memcpy(want, fx, FXSIZE);
        for (i = 0; i < 3; i++) out[i] = (s16)((vec[i] * 0x64) >> 4);
        if (available) {
            want[0] = 1; want[3] = 2; want[2] = r[2]; want[0xc] = r[1]; /* PS1-layout */
            for (i = 0; i < 3; i++) {
                u32 sum = ((u32)(s32)get16(D_800B5558, 2 * i) << 16) + ((u32)out[i] << 8);
                put16(want, 0x90 + 2 * i, (u16)(sum >> 16)); /* PS1-layout */
            }
        }
        memcpy(initial, ps1ram, PS1_RAM_SIZE); step = 0;
        shl_09__Shl09_spawn_forward_effect((ShlSrc *)r);
        FT_CHECK(step == 4);
        FT_CHECK(memcmp(fx, want, FXSIZE) == 0);
        memcpy(fx, initial + FX, FXSIZE);
        FT_CHECK(memcmp(ps1ram, initial, PS1_RAM_SIZE) == 0); /* the caller's record and the source are only read */
    }
    ft_hook_RotMatrixYXZ = old_rot; ft_hook_ScaleMatrix = old_scale; ft_hook_ApplyMatrix = old_apply; ft_hook_Pool_take_child_effect_slot = old_alloc;
    memcpy(ps1ram, saved, PS1_RAM_SIZE); free(saved); free(initial);
}
