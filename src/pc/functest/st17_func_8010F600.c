/* DATA-OK: synthetic records, scale vector and source vectors. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "common.h"
#include "psyq/libgte.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
void st17__func_8010F600(StgRec *obj, u8 *record_bytes);
#define REC 0x1a0000u     /* the object (a0) */
#define RB 0x1a0400u      /* record_bytes (a1), apart from the object */
#define SCALE 0x1003B0u   /* D_801003B0: 16 bytes copied to the stack */
#define SRC 0x11BEE8u     /* D_8011BEE8: 18 SVECTORs of 8 bytes */
#define NLOG 24u
/* Instruction-derived model (func_8010F600.s, 292 B; the one branch is the loop's). The 16 bytes of D_801003B0 are copied to the stack
 * (sp+0x30) first. The matrix sp+0x10 gets the words 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 (the m[2][2] word also writes the padding
 * halfword +0x12), then RotMatrixYXZ(a0 + 0x54, m) and ScaleMatrix(m, the stack copy). For i = 0 .. 17 (an s8 counter): ApplyMatrixSV(m,
 * D_8011BEE8 + i * 8, a1 + i * 8 + 8); then, after the call, per halfword in this order: lhu a1+i*8+8 and lhu a0+0x14, sum, sh; the same
 * for +0xA / +0x16; then +0xC / +0x18. The matrix is never reloaded or rewritten after its setup: each callee gets the same stack matrix
 * as the previous callee left it. Nothing else is written. The doubles below write the matrix, the record, the object and D_801003B0
 * after their checks, so a copy made late, a read hoisted above a call or a matrix rebuilt between calls changes the log or the RAM. */
typedef struct { unsigned kind; u32 a, b, c; u8 m[32], in[16]; } Call;
static Call actual[NLOG], expected[NLOG];
static unsigned n_actual, n_expected, seed;
static u32 obj_off, rb_off;
static MATRIX *first_m;
static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }
static void fill(u8 *p, unsigned n, unsigned k) { unsigned i; for (i = 0; i < n; i++) p[i] = (u8)(k * 29u + i * 113u + 7u); }
static void log_call(Call *l, unsigned *n, unsigned kind, u32 a, u32 b, u32 c, const void *m, const void *in, unsigned in_n) {
    if (*n < NLOG) {
        Call *x = &l[*n];
        memset(x, 0, sizeof *x);
        x->kind = kind; x->a = a; x->b = b; x->c = c;
        memcpy(x->m, m, 32);
        memset(x->m + 0x12, 0, 2); /* MATRIX padding: the PS1's word store writes it, the PC body has no field there (ps1-split) */
        memcpy(x->in, in, in_n);
    }
    ++*n;
}
/* The callees' effects, the same on the PC run (ram = ps1ram) and on the model's image. */
static void rotate_effect(u8 *ram, u8 *m) {
    fill(m, 32, seed + 3u);
    fill(ram + SCALE, 16, seed + 41u); /* a copy taken after this call would see these bytes */
}
static void scale_effect(u8 *m) { fill(m, 32, seed + 5u); }
static void apply_effect(u8 *ram, u8 *m, u32 out, unsigned k) {
    unsigned j;
    for (j = 0; j < 3; j++) wr16(ram + out + 2 * j, (u16)(seed * 0x3D1u + k * 0x1F7u + j * 0x9E5u));
    for (j = 0; j < 3; j++) wr16(ram + obj_off + 0x14 + 2 * j, (u16)(seed * 0x2B3u + k * 0x611u + j * 0x4C3u)); /* PS1-layout */
    fill(m, 32, seed * 7u + k + 11u);
}
static void rotate(SVECTOR *r, MATRIX *m) {
    first_m = m;
    log_call(actual, &n_actual, 1, (u32)((u8 *)r - ps1ram), 0, 0, m, r, 8);
    rotate_effect(ps1ram, (u8 *)m);
}
static MATRIX *scale(MATRIX *m, VECTOR *v) {
    FT_CHECK(m == first_m);
    { /* the stack copy, not D_801003B0: its address lies outside RAM (integer compare: unrelated objects) */
        uintptr_t va = (uintptr_t)v, lo = (uintptr_t)ps1ram;
        FT_CHECK(va < lo || va - lo >= PS1_RAM_SIZE);
    }
    log_call(actual, &n_actual, 2, 0, 0, 0, m, v, 16);
    scale_effect((u8 *)m);
    return m;
}
static SVECTOR *apply(MATRIX *m, SVECTOR *in, SVECTOR *out) {
    FT_CHECK(m == first_m);
    log_call(actual, &n_actual, 3, (u32)((u8 *)in - ps1ram), (u32)((u8 *)out - ps1ram), 0, m, in, 8);
    apply_effect(ps1ram, (u8 *)m, (u32)((u8 *)out - ps1ram), n_actual);
    return out;
}
/* The asm on a copy of RAM: same order of loads and stores, so an aliased record and object are followed too. */
static void model(u8 *image) {
    static const u32 identity[8] = { 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 };
    u8 m[32], copy[16];
    s8 i;
    memcpy(copy, image + SCALE, 16);
    memcpy(m, identity, 32);
    log_call(expected, &n_expected, 1, obj_off + 0x54, 0, 0, m, image + obj_off + 0x54, 8);
    rotate_effect(image, m);
    log_call(expected, &n_expected, 2, 0, 0, 0, m, copy, 16);
    scale_effect(m);
    for (i = 0; i < 0x12; i++) {
        u32 p = rb_off + (u32)i * 8u;
        log_call(expected, &n_expected, 3, SRC + (u32)i * 8u, p + 8, 0, m, image + SRC + (u32)i * 8u, 8);
        apply_effect(image, m, p + 8, n_expected);
        wr16(image + p + 8, (u16)(rd16(image + p + 8) + rd16(image + obj_off + 0x14)));
        wr16(image + p + 0xA, (u16)(rd16(image + p + 0xA) + rd16(image + obj_off + 0x16)));
        wr16(image + p + 0xC, (u16)(rd16(image + p + 0xC) + rd16(image + obj_off + 0x18)));
    }
}
void functest_st17_func_8010F600(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *image = malloc(PS1_RAM_SIZE);
    FtRotYXZ *old_rot = ft_hook_RotMatrixYXZ; FtScaleMat *old_scale = ft_hook_ScaleMatrix; FtApplySV *old_apply = ft_hook_ApplyMatrixSV;
    FT_CHECK(saved != NULL && image != NULL); if (!saved || !image) { free(saved); free(image); return; }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_hook_RotMatrixYXZ = rotate; ft_hook_ScaleMatrix = scale; ft_hook_ApplyMatrixSV = apply;
    for (seed = 0; seed < 256; seed++) {
        obj_off = REC;
        /* every fourth seed: record_bytes = object + 0xC, so the first pass's sums land on the object's own +0x14..+0x18 */
        rb_off = (seed & 3) == 3 ? REC + 0xC : RB;
        fill(ps1ram + REC, 0x200, seed);
        fill(ps1ram + RB, 0xA0, seed + 17u);
        fill(ps1ram + SCALE, 16, seed + 23u);
        fill(ps1ram + SRC, 0x90, seed + 31u);
        memcpy(image, ps1ram, PS1_RAM_SIZE);
        n_actual = n_expected = 0; first_m = NULL;
        model(image);
        st17__func_8010F600((StgRec *)(ps1ram + obj_off), ps1ram + rb_off);
        FT_CHECK(n_actual == 20 && n_expected == 20);
        FT_CHECK(memcmp(actual, expected, sizeof actual) == 0);
        FT_CHECK(memcmp(ps1ram, image, PS1_RAM_SIZE) == 0); /* the stores of the model and nothing else */
    }
    ft_hook_RotMatrixYXZ = old_rot; ft_hook_ScaleMatrix = old_scale; ft_hook_ApplyMatrixSV = old_apply;
    memcpy(ps1ram, saved, PS1_RAM_SIZE); free(saved); free(image);
}
