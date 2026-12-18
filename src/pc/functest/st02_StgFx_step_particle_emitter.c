/* DATA-OK: synthetic records and table bytes only. m7-sceneuse1 r3 (the d16sweep8 item): st02 StgFx_step_particle_emitter, the particle emitter step (the same 133-instruction asm as st00 StgFx_step_particle_emitter, whose test this mirrors).
 * ASM: read the parent record (the PS1 address at +0x28) and its yaw (+0x56); build a matrix (0x1000, 0, 0x1000, 0,
 * 0x1000, 0, 0, 0 as words), RotMatrixY(yaw), ApplyMatrixSV on the halfwords +0x2C/+0x2E/+0x30; store the parent's
 * position high halves plus the result in +0x1C/+0x1E/+0x20; while the word +0x34 is at most 0x8FFFFF (signed) add
 * 0x170A3 to it, 0x8000 to the word +0x38 and -0x147A to the word +0x3C (the two D16 sites: STG_SET_HALF_PAIR_WORD
 * over f38.x/y and f38.z/w); step +0x26 mod 4, +0x24 = word +0x34 >> 16, +0x22/+0x23 from the tables St02_particle_emitter_frames /
 * St02_particle_emitter_frames_second at +0x26 * 4; +0xE++; when it reaches 4 (signed), take a record from Pool_take_small_effect and, if one comes,
 * fill it (kind 1, the constants, two rand() values, the yaw, and the words +0x34/+0x38 copied from the emitter's
 * +0x38/+0x3C: the third D16 site, STG_SET_HALF_PAIR_WORD over the new record's f38.x/y), then +0xE = 0.
 * The test hooks RotMatrixY, ApplyMatrixSV (a synthetic result), rand (FTG_RAND) and the allocator (ft_hook_debris),
 * checks each call's arguments, and compares the emitter, the parent and the new record (bytes +0..+0x4F each) with a
 * model. Negative controls: models that update only the low halfword of +0x38 / +0x3C (16-bit sums), or copy only the
 * low halfword into the new record's +0x38, or write past +0x40, must each differ from the C's image (each counted).
 * Saved and put back: the three record windows and the table bytes (16 from St02_particle_emitter_frames: +0x26 * 4 + 1 reaches 13). */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st02__StgFx_step_particle_emitter(StgFx *);
extern u8 St02_particle_emitter_frames[];
extern u8 St02_particle_emitter_frames_second[];

#define E_SELF 0x140000u
#define E_SRC 0x140100u
#define E_FX 0x140200u
#define E_WIN 0x50u

static u8 e_want_self[E_WIN], e_want_src[E_WIN], e_want_fx[E_WIN];
static unsigned e_rot, e_apply, e_alloc, e_rands;
static s16 e_yaw;
static SVECTOR e_in, e_out;
static int e_give;
static s32 e_rand[2];

static u32 rd32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }
static u16 rd16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static void wr32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static void wr16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }

static MATRIX *e_rot_hook(s32 r, MATRIX *m) {
    static const s32 init[8] = {0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0};
    e_rot++;
    FT_CHECK(r == e_yaw);
    FT_CHECK(memcmp(m, init, sizeof init) == 0);
    return m;
}
static SVECTOR *e_apply_hook(MATRIX *m, SVECTOR *in, SVECTOR *out) {
    (void)m;
    e_apply++;
    FT_CHECK(in->vx == e_in.vx && in->vy == e_in.vy && in->vz == e_in.vz);
    out->vx = e_out.vx; out->vy = e_out.vy; out->vz = e_out.vz;
    return out;
}
static long long e_gen(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_RAND);
    FT_CHECK(e_alloc == 1 && e_rands < 2);
    return e_rands < 2 ? e_rand[e_rands++] : 0;
}
static long long e_pool(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    e_alloc++;
    /* the emitter's stores before the call are all made (+0xE already 4) */
    FT_CHECK(memcmp(ps1ram + E_SELF, e_want_self, 0xE) == 0 && ps1ram[E_SELF + 0xE] == 4);
    FT_CHECK(memcmp(ps1ram + E_SELF + 0xF, e_want_self + 0xF, E_WIN - 0xF) == 0);
    return e_give ? (long long)(intptr_t)(ps1ram + E_FX) : 0;
}

void functest_st02_StgFx_step_particle_emitter(void) {
    static const u32 f34s[] = {0, 1, 0x8FFFFF, 0x900000, 0x8FFF00, 0x7FFFFFFF, 1u << 31, 0xFFFFFFFFu, 0x123456};
    static const u32 w38s[] = {0, 0x7FFF, 0x8000, 0xFFFF8000u, 0x12345678, 0xFFFFFFFFu};
    static const u32 w3Cs[] = {0, 0x147A, 0x1479, 0x10000, (1u << 31) | 0x147A, 0xABCD0000u};
    static const u8 f0Es[] = {0, 2, 3, 4, 0xFF, 0x83};
    u8 save_self[E_WIN], save_src[E_WIN], save_fx[E_WIN], save_t70[16], save_t71[16], fx_before[E_WIN], alt[E_WIN];
    FtGenHook *old_gen = ft_gen_hook, *old_pool = ft_hook_debris;
    FtRotY *old_rot = ft_hook_RotMatrixY;
    FtApplySV *old_apply = ft_hook_ApplyMatrixSV;
    unsigned a, b, c, d, g, i, seed = 0, lo38 = 0, lo3C = 0, lofx = 0, spill = 0, spawned = 0;

    FT_CHECK(St02_particle_emitter_frames_second == St02_particle_emitter_frames + 1);
    memcpy(save_self, ps1ram + E_SELF, E_WIN); memcpy(save_src, ps1ram + E_SRC, E_WIN); memcpy(save_fx, ps1ram + E_FX, E_WIN);
    memcpy(save_t70, St02_particle_emitter_frames, 16); memcpy(save_t71, St02_particle_emitter_frames_second, 16);
    ft_gen_hook = e_gen; ft_hook_debris = e_pool; ft_hook_RotMatrixY = e_rot_hook; ft_hook_ApplyMatrixSV = e_apply_hook;
    for (a = 0; a < sizeof f34s / sizeof f34s[0]; a++)
    for (b = 0; b < sizeof w38s / sizeof w38s[0]; b++)
    for (c = 0; c < sizeof w3Cs / sizeof w3Cs[0]; c++)
    for (d = 0; d < sizeof f0Es / sizeof f0Es[0]; d++)
    for (g = 0; g < 2; g++) {
        u8 *self = ps1ram + E_SELF, *src = ps1ram + E_SRC, *fx = ps1ram + E_FX;
        u32 f34, w38, w3C;
        u16 f26;
        seed++;
        for (i = 0; i < E_WIN; i++) {
            self[i] = (u8)(i * 37 + seed * 11 + 3);
            src[i] = (u8)(i * 53 + seed * 7 + 5);
            fx[i] = (u8)(i * 29 + seed * 13 + 1) | 0x40;
        }
        for (i = 0; i < 16; i++) {
            St02_particle_emitter_frames[i] = (u8)(i * 17 + seed);
        }
        wr32(self, 0x28, PS1_KSEG0_BASE + E_SRC);
        wr32(self, 0x34, f34s[a]); wr32(self, 0x38, w38s[b]); wr32(self, 0x3C, w3Cs[c]);
        self[0xE] = f0Es[d]; /* PS1-layout: the emitter record's +0xE counter */
        e_yaw = (s16)rd16(src, 0x56);
        e_in.vx = (s16)rd16(self, 0x2C); e_in.vy = (s16)rd16(self, 0x2E); e_in.vz = (s16)rd16(self, 0x30);
        e_out.vx = (s16)(seed * 97 + 0x1234); e_out.vy = (s16)(seed * 61 - 0x4321); e_out.vz = (s16)(seed * 13 + 7);
        e_rand[0] = (s32)(seed * 0x9E3779B1u); e_rand[1] = (s32)(seed * 0x85EBCA6Bu + 0x1F);
        e_give = g;
        /* the model */
        memcpy(e_want_self, self, E_WIN); memcpy(e_want_src, src, E_WIN); memcpy(e_want_fx, fx, E_WIN); memcpy(fx_before, fx, E_WIN);
        wr16(e_want_self, 0x1C, (u16)(((s32)rd32(src, 0x1C) >> 16) + (u16)e_out.vx));
        wr16(e_want_self, 0x1E, (u16)(((s32)rd32(src, 0x20) >> 16) + (u16)e_out.vy));
        wr16(e_want_self, 0x20, (u16)(((s32)rd32(src, 0x24) >> 16) + (u16)e_out.vz));
        f34 = f34s[a]; w38 = w38s[b]; w3C = w3Cs[c];
        if ((s32)f34 <= 0x8FFFFF) {
            f34 += 0x170A3; w38 += 0x8000; w3C -= 0x147A;
        }
        wr32(e_want_self, 0x34, f34); wr32(e_want_self, 0x38, w38); wr32(e_want_self, 0x3C, w3C);
        f26 = (u16)((rd16(self, 0x26) + 1) & 3);
        wr16(e_want_self, 0x26, f26);
        wr16(e_want_self, 0x24, (u16)((s32)f34 >> 16));
        e_want_self[0x22] = St02_particle_emitter_frames[f26 * 4];
        e_want_self[0x23] = St02_particle_emitter_frames_second[f26 * 4];
        e_want_self[0xE] = (u8)(f0Es[d] + 1);
        if ((s8)e_want_self[0xE] == 4) {
            if (g) {
                e_want_fx[0] = 1; e_want_fx[2] = 6; e_want_fx[3] = 0; e_want_fx[0xC] = 6; e_want_fx[0xD] = 1;
                wr32(e_want_fx, 0x14, 0x3C48002E); wr16(e_want_fx, 0x24, 0x12); e_want_fx[0x22] = 0x80;
                wr32(e_want_fx, 0x18, 0x2E202020); e_want_fx[0x23] = 0xA0; wr32(e_want_fx, 0x28, PS1_KSEG0_BASE + E_SELF);
                wr16(e_want_fx, 0x2C, (u16)(e_rand[0] & 0xFFF)); wr16(e_want_fx, 0x2E, (u16)((e_rand[1] & 0x1F) + 0x64));
                wr16(e_want_fx, 0x30, (u16)e_yaw);
                wr32(e_want_fx, 0x34, w38); wr32(e_want_fx, 0x38, w3C);
            }
            e_want_self[0xE] = 0;
        }
        e_rot = e_apply = e_alloc = e_rands = 0;
        st02__StgFx_step_particle_emitter((StgFx *)self);
        FT_CHECK(e_rot == 1 && e_apply == 1);
        if ((s8)(u8)(f0Es[d] + 1) == 4) {
            FT_CHECK(e_alloc == 1 && e_rands == (g ? 2u : 0u));
        } else {
            FT_CHECK(e_alloc == 0 && e_rands == 0);
        }
        FT_CHECK(memcmp(self, e_want_self, E_WIN) == 0);
        FT_CHECK(memcmp(src, e_want_src, E_WIN) == 0);
        FT_CHECK(memcmp(fx, e_want_fx, E_WIN) == 0);
        /* negative controls */
        if ((s32)f34s[a] <= 0x8FFFFF) {
            memcpy(alt, e_want_self, E_WIN);
            wr16(alt, 0x38, (u16)(w38s[b] + 0x8000)); wr16(alt, 0x3A, (u16)(w38s[b] >> 16)); /* a 16-bit sum, no carry */
            if (memcmp(alt, e_want_self, E_WIN) != 0) { FT_CHECK(memcmp(self, alt, E_WIN) != 0); lo38++; }
            memcpy(alt, e_want_self, E_WIN);
            wr16(alt, 0x3C, (u16)(w3Cs[c] - 0x147A)); wr16(alt, 0x3E, (u16)(w3Cs[c] >> 16));
            if (memcmp(alt, e_want_self, E_WIN) != 0) { FT_CHECK(memcmp(self, alt, E_WIN) != 0); lo3C++; }
            memcpy(alt, e_want_self, E_WIN);
            alt[0x40] ^= 0xFF; /* a store past the pair */
            FT_CHECK(memcmp(self, alt, E_WIN) != 0); spill++;
        }
        if (g && (s8)(u8)(f0Es[d] + 1) == 4) {
            spawned++;
            memcpy(alt, e_want_fx, E_WIN);
            wr16(alt, 0x3A, rd16(fx_before, 0x3A)); /* only the low half copied: the high half kept from before */
            if (memcmp(alt, e_want_fx, E_WIN) != 0) { FT_CHECK(memcmp(fx, alt, E_WIN) != 0); lofx++; }
        }
    }
    FT_CHECK(lo38 > 0 && lo3C > 0 && spill > 0 && lofx > 0 && spawned > 0);
    ft_gen_hook = old_gen; ft_hook_debris = old_pool; ft_hook_RotMatrixY = old_rot; ft_hook_ApplyMatrixSV = old_apply;
    memcpy(ps1ram + E_SELF, save_self, E_WIN); memcpy(ps1ram + E_SRC, save_src, E_WIN); memcpy(ps1ram + E_FX, save_fx, E_WIN);
    memcpy(St02_particle_emitter_frames, save_t70, 16); memcpy(St02_particle_emitter_frames_second, save_t71, 16);
}
