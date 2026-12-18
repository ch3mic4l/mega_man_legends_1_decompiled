/* DATA-OK: synthetic records and table bytes only. m7-d16sweep6 r1: st0b Stg_fx_spawn_arc_burst, the spark ring spawner.
 * ASM: step = (end - start) / count; for each of the count sparks take a record from Pool_take_small_effect and, if one comes,
 * store kind 1, +2 = 0x11, +3 = kind, +0xC = idx, the word +0x18 = 0x2E808080, +0x1C/+0x1E/+0x20 = pos[0..2]; with
 * kind != 0 the row is St0b_spark_burst_rows[idx] (0x14 bytes): the words +0x34 = row +8, +0x38 = row +0xC and +0x3C = row +0x10
 * (the two D16 sites: STG_SET_HALF_PAIR_WORD over f38.x/y and f38.z/w); with kind 0 the row is St0b_spark_burst_kind_0_rows[idx] (0x10
 * bytes): the word +0x14 = row +8, +0x22/+0x23 = row bytes +0xC/+0xD; then +0x28 = (rsin(angle) * speed) >> 12, +0x2C =
 * (rcos(angle) * speed) >> 12, +0x2A/+0x2E = row halfwords +2/+4, +0x24 = row +6; after each spark (a missing record
 * too) angle += step + (rand() & 0x3F).
 * Kept beside the asm-derived functest_st0b_Stg_fx_spawn_arc_burst (whole-image model); this one pins the D16 pair. The test hooks the allocator, rsin and rcos (ft_hook_debris) and rand (FTG_RAND), checks the call order and the
 * angles, and compares every spark record (bytes +0..+0x4F) with a model. Negative controls: models that store only the
 * low halfword of each D16 word (the high one kept), or that write +0x40 (past the pair), must each differ from the C's
 * image (each counted). Saved and put back: the spark windows and the table rows used. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <string.h>

void st0b__Stg_fx_spawn_arc_burst(s32 kind, s32 idx, s32 count, s16 *pos, s32 start, s32 end);
extern u8 St0b_spark_burst_kind_0_rows[];
extern u8 St0b_spark_burst_rows[];

#define P_FX 0x140200u
#define P_WIN 0x50u
#define P_MAX 5u

static unsigned p_alloc, p_trig, p_rands, p_give_mask, p_bad;
static s32 p_angle[2 * P_MAX], p_rand[P_MAX];
static unsigned p_nangle;

static u16 rd16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; }
static u32 rd32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; }
static void wr32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }
static void wr16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }
static s32 p_sin(s32 a) { return (s32)((a * 7 + 0x123) & 0x1FFF) - 0x1000; }
static s32 p_cos(s32 a) { return (s32)((a * 5 + 0x77) & 0x1FFF) - 0x1000; }

static long long p_debris(int kind, long long a, long long b, long long c) {
    (void)b; (void)c;
    if (kind == FTG_31618) {
        unsigned k = p_alloc++;
        if (p_trig != 0 || p_rands != k) p_bad++; /* one record per spark, after the previous spark's rand */
        return k < P_MAX && (p_give_mask >> k & 1) ? (long long)(intptr_t)(ps1ram + P_FX + k * P_WIN) : 0;
    }
    if (p_nangle < 2 * P_MAX) p_angle[p_nangle++] = (s32)a;
    p_trig++;
    if (kind == FTG_RSIN) { if (p_trig != 1) p_bad++; return p_sin((s32)a); }
    if (kind == FTG_RCOS) { if (p_trig != 2) p_bad++; return p_cos((s32)a); }
    p_bad++;
    return 0;
}
static long long p_gen(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_RAND);
    p_trig = 0;
    return p_rands < P_MAX ? p_rand[p_rands++] : 0;
}

void functest_d16sweep6_spark_pair(void) {
    static const s32 counts[] = {1, 2, 5};
    static const u32 w38s[] = {0, 0x12345678, 0xFFFF0000u, 0x0000FFFFu};
    u8 save_fx[P_MAX * P_WIN], save_a[3 * 0x10], save_b[3 * 0x14], want[P_MAX * P_WIN], before[P_MAX * P_WIN], alt[P_MAX * P_WIN];
    FtGenHook *old_gen = ft_gen_hook, *old_debris = ft_hook_debris;
    unsigned kd, ci, w, idx, mask, seed = 0, i, lo38 = 0, lo3C = 0, spill = 0, sparks = 0;

    memcpy(save_fx, ps1ram + P_FX, sizeof save_fx);
    memcpy(save_a, St0b_spark_burst_kind_0_rows, sizeof save_a); memcpy(save_b, St0b_spark_burst_rows, sizeof save_b);
    ft_gen_hook = p_gen; ft_hook_debris = p_debris;
    for (kd = 0; kd < 3; kd++)
    for (ci = 0; ci < sizeof counts / sizeof counts[0]; ci++)
    for (w = 0; w < sizeof w38s / sizeof w38s[0]; w++)
    for (idx = 0; idx < 3; idx++) /* St0b_spark_burst_rows has three rows (St0b_emitter_variant_handlers follows at +0x3C) */
    for (mask = 0; mask < 2; mask++) {
        s32 kind = kd == 0 ? 0 : (kd == 1 ? 1 : 0x7F), count = counts[ci], start, end, step, angle;
        s16 pos[3];
        const u8 *row;
        seed++;
        for (i = 0; i < sizeof before; i++) {
            ps1ram[P_FX + i] = (u8)(i * 29 + seed * 13 + 1) | 0x40;
        }
        for (i = 0; i < sizeof save_a; i++) St0b_spark_burst_kind_0_rows[i] = (u8)(i * 17 + seed);
        for (i = 0; i < sizeof save_b; i++) St0b_spark_burst_rows[i] = (u8)(i * 23 + seed * 3);
        wr32(St0b_spark_burst_rows, idx * 0x14 + 0xC, w38s[w]); wr32(St0b_spark_burst_rows, idx * 0x14 + 0x10, ~w38s[w] ^ seed);
        pos[0] = (s16)(seed * 3 - 0x100); pos[1] = (s16)(seed * 0x41); pos[2] = (s16)-seed;
        start = (s32)(seed * 0x31) - 0x200; end = start + (s32)(seed * 0x97 % 0x1000) - 0x400;
        for (i = 0; i < P_MAX; i++) p_rand[i] = (s32)(seed * 0x9E3779B1u + i * 0x85EBCA6Bu);
        p_give_mask = mask ? 0x1F : 0x15; /* every record, or records 0, 2 and 4 only */
        /* the model */
        memcpy(before, ps1ram + P_FX, sizeof before); memcpy(want, before, sizeof want);
        row = kind != 0 ? St0b_spark_burst_rows + idx * 0x14 : St0b_spark_burst_kind_0_rows + idx * 0x10;
        step = (end - start) / count; angle = start;
        for (i = 0; i < (unsigned)count; i++) {
            if (p_give_mask >> i & 1) {
                u8 *m = want + i * P_WIN;
                s16 speed = (s16)rd16(row, 0);
                m[0] = 1; m[2] = 0x11; m[3] = (u8)kind; m[0xC] = (u8)idx;
                wr32(m, 0x18, 0x2E808080);
                wr16(m, 0x1C, (u16)pos[0]); wr16(m, 0x1E, (u16)pos[1]); wr16(m, 0x20, (u16)pos[2]);
                if (kind != 0) {
                    wr32(m, 0x34, rd32(row, 8)); wr32(m, 0x38, rd32(row, 0xC)); wr32(m, 0x3C, rd32(row, 0x10));
                } else {
                    wr32(m, 0x14, rd32(row, 8)); m[0x22] = row[0xC]; m[0x23] = row[0xD]; /* PS1-layout */
                }
                wr16(m, 0x28, (u16)((p_sin(angle) * speed) >> 12));
                wr16(m, 0x2C, (u16)((p_cos(angle) * speed) >> 12));
                wr16(m, 0x2A, rd16(row, 2)); wr16(m, 0x2E, rd16(row, 4));
                wr16(m, 0x24, rd16(row, 6));
            }
            angle += step + (p_rand[i] & 0x3F);
        }
        p_alloc = p_trig = p_rands = p_bad = p_nangle = 0;
        st0b__Stg_fx_spawn_arc_burst(kind, (s32)idx, count, pos, start, end);
        FT_CHECK(p_bad == 0 && p_alloc == (unsigned)count && p_rands == (unsigned)count);
        FT_CHECK(memcmp(ps1ram + P_FX, want, sizeof want) == 0);
        /* the angles rsin and rcos got: the model's, for each record that came */
        {
            unsigned k = 0;
            angle = start;
            for (i = 0; i < (unsigned)count; i++) {
                if (p_give_mask >> i & 1) {
                    FT_CHECK(k + 1 < p_nangle + 1 && p_angle[k] == angle && p_angle[k + 1] == angle);
                    k += 2;
                }
                angle += step + (p_rand[i] & 0x3F);
            }
            FT_CHECK(k == p_nangle);
        }
        /* negative controls */
        if (kind != 0) {
            for (i = 0; i < (unsigned)count; i++) {
                if (!(p_give_mask >> i & 1)) continue;
                sparks++;
                memcpy(alt, want, sizeof alt);
                memcpy(alt + i * P_WIN + 0x3A, before + i * P_WIN + 0x3A, 2); /* only f38.x of the first word */
                if (memcmp(alt, want, sizeof alt) != 0) { FT_CHECK(memcmp(ps1ram + P_FX, alt, sizeof alt) != 0); lo38++; }
                memcpy(alt, want, sizeof alt);
                memcpy(alt + i * P_WIN + 0x3E, before + i * P_WIN + 0x3E, 2); /* only f38.z of the second word */
                if (memcmp(alt, want, sizeof alt) != 0) { FT_CHECK(memcmp(ps1ram + P_FX, alt, sizeof alt) != 0); lo3C++; }
                memcpy(alt, want, sizeof alt);
                alt[i * P_WIN + 0x40] ^= 0xFF; /* a store past the pair */
                FT_CHECK(memcmp(ps1ram + P_FX, alt, sizeof alt) != 0); spill++;
            }
        }
    }
    FT_CHECK(lo38 > 0 && lo3C > 0 && spill > 0 && sparks > 0);
    ft_gen_hook = old_gen; ft_hook_debris = old_debris;
    memcpy(ps1ram + P_FX, save_fx, sizeof save_fx);
    memcpy(St0b_spark_burst_kind_0_rows, save_a, sizeof save_a); memcpy(St0b_spark_burst_rows, save_b, sizeof save_b);
}
