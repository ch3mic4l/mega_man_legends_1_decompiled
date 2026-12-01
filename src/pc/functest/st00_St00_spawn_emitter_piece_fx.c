/* DATA-OK: synthetic records only. m7-d16sweep6 r1: st00 St00_spawn_emitter_piece_fx, the drifting effect spawn.
 * ASM: take a record from Pool_take_class80_object; if one comes, store kind 1, +2 = 9, +3 = subtype, +0xC = 9, +0xD = 1,
 * +0xE = 0x1E, the word +0x14 = 0x3D48002E, +0x22 = ((rand() & 3) << 5) + 0x20, +0x23 = 0, the word +0x18 =
 * 0x2E202020, the halfword +0x24 = 6; add rand() & 3 to each of the caller's three halfwords position[0..2] (three
 * more rand() calls, in order); the words +0x28/+0x2C/+0x30 = those halfwords (sign-extended) << 16; the halfwords
 * +0x38/+0x3A = pos38_x/pos38_y and the word +0x3C = word3C (the D16 site: STG_SET_HALF_PAIR_WORD over f38.z/w).
 * The test hooks rand (FTG_RAND) and the allocator (ft_hook_debris), and compares the new record (bytes +0..+0x4F)
 * and the position array with a model. Negative controls: models that store only the low halfword of word3C, or
 * only its high halfword, or that write past +0x40, must each differ from the C's image (each counted); with no
 * record from the pool, nothing is written and rand is not called.
 * Saved and put back: the record window. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st00__St00_spawn_emitter_piece_fx(s16 *position, s16 pos38_x, s16 pos38_y, s32 word3C, u8 subtype);

#define S_FX 0x140200u
#define S_WIN 0x50u

static unsigned s_alloc, s_rands;
static int s_give;
static s32 s_rand[4];

static void wr32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static void wr16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }

static long long s_gen(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_RAND);
    FT_CHECK(s_alloc == 1 && s_rands < 4);
    return s_rands < 4 ? s_rand[s_rands++] : 0;
}
static long long s_pool(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    FT_CHECK(s_rands == 0);
    s_alloc++;
    return s_give ? (long long)(intptr_t)(ps1ram + S_FX) : 0;
}

void functest_st00_St00_spawn_emitter_piece_fx(void) {
    static const u32 words[] = {0, 1, 0xFFFF, 0x10000, 0x7FFF8000u, 1u << 31 /* the sign bit alone */, 0xFFFFFFFFu, 0x12345678, 0xABCD0001u};
    static const s16 halves[] = {0, 1, -1, 0x7FFF, -0x8000, 0x1234};
    static const s16 posv[] = {0, 3, -2, 0x7FFE, -0x8000, 0x7FFF};
    static const u8 subs[] = {0, 7, 0xFF};
    u8 save_fx[S_WIN], want[S_WIN], before[S_WIN], alt[S_WIN];
    FtGenHook *old_gen = ft_gen_hook, *old_pool = ft_hook_debris;
    unsigned a, b, c, d, g, i, seed = 0, lo = 0, hi = 0, spill = 0, empty = 0;

    memcpy(save_fx, ps1ram + S_FX, S_WIN);
    ft_gen_hook = s_gen; ft_hook_debris = s_pool;
    for (a = 0; a < sizeof words / sizeof words[0]; a++)
    for (b = 0; b < sizeof halves / sizeof halves[0]; b++)
    for (c = 0; c < sizeof posv / sizeof posv[0]; c++)
    for (d = 0; d < sizeof subs / sizeof subs[0]; d++)
    for (g = 0; g < 2; g++) {
        u8 *fx = ps1ram + S_FX;
        s16 pos[3], want_pos[3];
        s16 px = halves[b], py = halves[(b + 2) % (sizeof halves / sizeof halves[0])];
        seed++;
        for (i = 0; i < S_WIN; i++) {
            fx[i] = (u8)(i * 29 + seed * 13 + 1) | 0x40;
        }
        pos[0] = posv[c]; pos[1] = (s16)(posv[c] + 0x111 * (s16)seed); pos[2] = (s16)~posv[c];
        for (i = 0; i < 4; i++) {
            s_rand[i] = (s32)(seed * 0x9E3779B1u + i * 0x85EBCA6Bu);
        }
        s_give = g;
        /* the model */
        memcpy(want, fx, S_WIN);
        memcpy(before, fx, S_WIN);
        memcpy(want_pos, pos, sizeof pos);
        if (g) {
            want[0] = 1; want[2] = 9; want[3] = subs[d]; want[0xC] = 9; want[0xD] = 1; want[0xE] = 0x1E;
            wr32(want, 0x14, 0x3D48002E);
            want[0x22] = (u8)(((s_rand[0] & 3) << 5) + 0x20);
            want[0x23] = 0;
            wr32(want, 0x18, 0x2E202020);
            wr16(want, 0x24, 6);
            for (i = 0; i < 3; i++) {
                want_pos[i] = (s16)((u16)want_pos[i] + (s_rand[1 + i] & 3));
            }
            wr32(want, 0x28, (u32)(s32)want_pos[0] << 16);
            wr32(want, 0x2C, (u32)(s32)want_pos[1] << 16);
            wr32(want, 0x30, (u32)(s32)want_pos[2] << 16);
            wr16(want, 0x38, (u16)px); wr16(want, 0x3A, (u16)py);
            wr32(want, 0x3C, words[a]);
        }
        s_alloc = s_rands = 0;
        st00__St00_spawn_emitter_piece_fx(pos, px, py, (s32)words[a], subs[d]);
        FT_CHECK(s_alloc == 1 && s_rands == (g ? 4u : 0u));
        FT_CHECK(memcmp(fx, want, S_WIN) == 0);
        FT_CHECK(memcmp(pos, want_pos, sizeof pos) == 0);
        /* negative controls */
        if (g) {
            memcpy(alt, want, S_WIN);
            memcpy(alt + 0x3E, before + 0x3E, 2); /* only the low half (f38.z) stored: f38.w kept from before */
            if (memcmp(alt, want, S_WIN) != 0) { FT_CHECK(memcmp(fx, alt, S_WIN) != 0); lo++; }
            memcpy(alt, want, S_WIN);
            memcpy(alt + 0x3C, before + 0x3C, 2); /* only the high half (f38.w) stored: f38.z kept from before */
            if (memcmp(alt, want, S_WIN) != 0) { FT_CHECK(memcmp(fx, alt, S_WIN) != 0); hi++; }
            memcpy(alt, want, S_WIN);
            alt[0x40] ^= 0xFF; /* a store past the pair */
            FT_CHECK(memcmp(fx, alt, S_WIN) != 0); spill++;
        } else {
            empty++;
        }
    }
    FT_CHECK(lo > 0 && hi > 0 && spill > 0 && empty > 0);
    ft_gen_hook = old_gen; ft_hook_debris = old_pool;
    memcpy(ps1ram + S_FX, save_fx, S_WIN);
}
