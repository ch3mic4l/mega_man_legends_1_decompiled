/* DATA-OK: synthetic records only. m7-mainname35 r1: st00 St00_emit_fx_every_eighth_call_then_free, the effect handler at D_8011CD6C that emits a
 * kind-3 effect every eighth call and frees its record after 0x10 calls. The model is written from the st00 asm
 * (PS1-layout offsets), never from the C:
 *   if ((lbu a+0x0B & 7) == 0): e = Pool_take_small_effect() (no NULL test); sb 3 e+0, 2 e+2, 1 e+3, 2 e+0x0C, 1 e+0x0D;
 *   sb lbu a+0x0E at e+0x0E; sh lhu a+0x1C/+0x20/+0x1E at e+0x1C/+0x20/+0x1E; the word e+0x14 = 0x3C880006 when
 *   lb e+0x0E == 7, else 0x3C880026; t = lw St00_pulse_effect_steps + (lb e+0x0E) * 4; sb 0x80 e+0x22; sh 1 e+0x24;
 *   sb 0x20 e+0x0B; sw 0x100 e+0x28; sb 0 e+0x23; sw (t sll 7) | 0x2E000000 at e+0x18 (a logical shift: the
 *   table word's top bits fall off); sw (lhu e+0x24) sll 8 at e+0x2C;
 *   then sb (lbu a+0x0B) + 1 at a+0x0B, and Pool_release_small_effect(a) when that byte (andi 0xFF) is not below 17.
 * The test hooks the allocator (ft_hook_debris) and the pool free (ft_hook_pool), logs both calls in order, and
 * compares the whole of PS1 RAM with the model's. The table index is the signed byte, so f0E = 0x80 and 0xFF read
 * words before St00_pulse_effect_steps; table words with the top bits set check the logical shift. Saved and put back: all RAM. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st00__St00_emit_fx_every_eighth_call_then_free(StgFx *a);

#define EF_SRC 0x150400u   /* the handler's record */
#define EF_NEW 0x150600u   /* the record the allocator gives */
#define EF_WIN 0x60u
#define EF_TBL 0x0011CD74u /* St00_pulse_effect_steps */

typedef struct {
    long long kind, a;
} EfCall;
static EfCall ef_want[3], ef_got[3], *ef_log;
static unsigned ef_n_want, ef_n_got, *ef_n;
static u8 *ef_ram;

static void ef_note(long long kind, long long a) {
    EfCall *c = &ef_log[*ef_n < 3 ? *ef_n : 2];
    (*ef_n)++;
    c->kind = kind;
    c->a = a;
}
static long long ef_take(int kind, long long a, long long b, long long c) {
    (void)a; (void)b; (void)c;
    FT_CHECK(kind == FTG_31618);
    ef_note(FTG_31618, 0);
    return (long long)(intptr_t)(ef_ram + EF_NEW);
}
static void ef_free(int kind, long long a) { ef_note(kind, (long long)((u8 *)(intptr_t)a - ef_ram)); }

static u32 rd32(const u8 *p, unsigned o) { u32 v; memcpy(&v, p + o, 4); return v; } /* PS1-layout */
static u16 rd16(const u8 *p, unsigned o) { u16 v; memcpy(&v, p + o, 2); return v; } /* PS1-layout */
static void wr32(u8 *p, unsigned o, u32 v) { memcpy(p + o, &v, 4); }                /* PS1-layout */
static void wr16(u8 *p, unsigned o, u16 v) { memcpy(p + o, &v, 2); }                /* PS1-layout */

/* the asm, over ef_ram (mutant != 0: a planted flaw, which the C's image must not equal) */
static void model(int mutant) {
    u8 *a = ef_ram + EF_SRC, *e;
    u32 t;

    if ((a[0x0B] & 7) == 0) { /* PS1-layout */
        ef_take(FTG_31618, 0, 0, 0);
        e = ef_ram + EF_NEW;
        e[0x00] = 3; /* PS1-layout */
        e[0x02] = 2; /* PS1-layout */
        e[0x03] = 1; /* PS1-layout */
        e[0x0C] = 2; /* PS1-layout */
        e[0x0D] = 1; /* PS1-layout */
        e[0x0E] = a[0x0E]; /* PS1-layout */
        wr16(e, 0x1C, rd16(a, 0x1C));
        wr16(e, 0x20, rd16(a, 0x20));
        wr16(e, 0x1E, rd16(a, 0x1E));
        wr32(e, 0x14, (s8)e[0x0E] == 7 ? 0x3C880006u : 0x3C880026u); /* PS1-layout */
        t = rd32(ef_ram, (u32)(EF_TBL + (s32)(s8)e[0x0E] * 4) & 0x1FFFFFu); /* PS1-layout */
        e[0x22] = 0x80; /* PS1-layout */
        wr16(e, 0x24, 1);
        e[0x0B] = 0x20; /* PS1-layout */
        wr32(e, 0x28, 0x100);
        e[0x23] = 0; /* PS1-layout */
        wr32(e, 0x18, (mutant == 1 ? t << 6 : t << 7) | 0x2E000000u);
        wr32(e, 0x2C, (u32)rd16(e, 0x24) << 8);
    }
    a[0x0B] = (u8)(a[0x0B] + 1); /* PS1-layout */
    if (a[0x0B] >= (mutant == 2 ? 16 : 17)) { /* PS1-layout */
        ef_free(FTP_1988, (long long)(intptr_t)a);
    }
}

void functest_st00_St00_emit_fx_every_eighth_call_then_free(void) {
    static const u8 counts[] = {0, 1, 7, 8, 0x0F, 0x10, 0x11, 0x18, 0x20, 0x7F, 0x80, 0xF8, 0xFF};
    static const u8 kinds[] = {0, 7, 3, 0x1F, 0x80, 0x87, 0xFF};
    static const u32 words[] = {0, 1, 0x01FFFFFFu, 0x02000000u, 0x00FFFFFFu, 1u << 31, 0xFFFFFFFFu, 0x12345678u};
    FtGenHook *old_take = ft_hook_debris;
    FtPoolHook *old_pool = ft_hook_pool;
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE), *bad = malloc(PS1_RAM_SIZE);
    unsigned c, k, w, j, n = 0, killed[3] = {0, 0, 0}, spawned = 0, freed = 0;

    FT_CHECK(keep && want && bad);
    if (!keep || !want || !bad) { free(keep); free(want); free(bad); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    ft_hook_debris = ef_take;
    ft_hook_pool = ef_free;
    for (c = 0; c < sizeof counts; c++)
    for (k = 0; k < sizeof kinds; k++)
    for (w = 0; w < sizeof words / sizeof words[0]; w++) {
        int m;

        n++;
        for (j = 0; j < EF_WIN; j++) {
            ps1ram[EF_SRC + j] = (u8)(j * 29 + n * 7 + 0x5A);
            ps1ram[EF_NEW + j] = (u8)(j * 13 + n * 3 + 0xA5);
        }
        ps1ram[EF_SRC + 0x0B] = counts[c]; /* PS1-layout */
        ps1ram[EF_SRC + 0x0E] = kinds[k];  /* PS1-layout */
        wr32(ps1ram, (u32)(EF_TBL + (s32)(s8)kinds[k] * 4), words[w] ^ (n << 9));
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memcpy(bad, ps1ram, PS1_RAM_SIZE);
        memset(ef_want, 0, sizeof ef_want);
        memset(ef_got, 0, sizeof ef_got);
        ef_n_want = ef_n_got = 0;
        ef_ram = want; ef_log = ef_want; ef_n = &ef_n_want;
        model(0);
        ef_ram = ps1ram; ef_log = ef_got; ef_n = &ef_n_got;
        st00__St00_emit_fx_every_eighth_call_then_free((StgFx *)(ps1ram + EF_SRC));
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(ef_n_got == ef_n_want);
        FT_CHECK(memcmp(ef_got, ef_want, sizeof ef_got) == 0);
        spawned += (counts[c] & 7) == 0;
        freed += (u8)(counts[c] + 1) >= 17;
        /* negative controls: each planted flaw must differ from the C's result wherever it can show */
        for (m = 1; m <= 2; m++) {
            EfCall log[3];
            unsigned nl = 0;

            memcpy(want, bad, PS1_RAM_SIZE);
            memset(log, 0, sizeof log);
            ef_ram = want; ef_log = log; ef_n = &nl;
            model(m);
            if (memcmp(ps1ram, want, PS1_RAM_SIZE) != 0 || nl != ef_n_got || memcmp(log, ef_got, sizeof log) != 0) {
                killed[m]++;
            }
        }
    }
    FT_CHECK(spawned > 0 && freed > 0 && spawned < n && freed < n);
    FT_CHECK(killed[1] > 0); /* the shift by 6 */
    FT_CHECK(killed[2] > 0); /* the free at 16 */
    ft_hook_debris = old_take;
    ft_hook_pool = old_pool;
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
    free(bad);
}
