/* DATA-OK: synthetic fixtures. Family 806 (328 B, MATCHING, two copies: st0d Stg_step_model_row_script_pair_3F, st1a Stg_step_model_row_script_pair_3F; the
 * st1a body changed in m7-stgunblock4 r1's formlint repair). The model is written from the st1a asm with the cursor's
 * asm offsets (PS1-layout), never from the C. For each of the two cursors (script word +0x04, index +0x0E, current
 * +0x0C, last +0x0D, id 0x110010; then script word +0x08, index +0x11, current +0x0F, last +0x10, id 0x130012):
 *   i = lb index; n = lb script[i + 1]; n != 0x3F: sb (n == 0x7F ? 0 : i + 1) at index.
 *   c = lbu script[lb index]; sb c at current; (s8)c != lb last: v = Math_pack_divmod_scaled((s8)c, 0x33, 0x37, 5),
 *   Model_rows_copy_with_delta(lw rec+0x88, id, v). Then sb (lbu current) at last (a reload after the calls). */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st0d__Stg_step_model_row_script_pair_3F(StgRec *, StgInitA *);
void st1a__Stg_step_model_row_script_pair_3F(StgRec *, void *);

#define SP3_CUR 0x150000u
#define SP3_REC 0x150100u
#define SP3_S1 0x150280u /* script bases with room for a negative (s8) index */
#define SP3_S2 0x150480u
typedef struct {
    long long kind, a, b, c, d;
    u8 cur[0x14];
} Sp3Call;
static Sp3Call sp3_want[4], sp3_got[4], *sp3_log;
static unsigned sp3_n_want, sp3_n_got, *sp3_n;
static u8 *sp3_ram;
static unsigned sp3_case;

/* Both callees: logged with the cursor; Math_pack_divmod_scaled returns a value from its argument, Model_rows_copy_with_delta rewrites the
 * two current bytes so the stores to the last bytes must reload them. */
static long long sp3_hook(int kind, long long a, long long b, long long c, long long d) {
    u8 *cur = sp3_ram + SP3_CUR;
    Sp3Call *e = &sp3_log[*sp3_n < 4 ? *sp3_n : 3];
    (*sp3_n)++;
    e->kind = kind; e->a = a; e->b = b; e->c = c; e->d = d;
    memcpy(e->cur, cur, sizeof e->cur);
    if (kind == FTA_D404) return (long long)(s32)((u32)a * 0x10001u + sp3_case);
    cur[0x0C] /* PS1-layout */ = (u8)(cur[0x0C] /* PS1-layout */ + 0x21);
    cur[0x0F] /* PS1-layout */ = (u8)(cur[0x0F] /* PS1-layout */ + 0x43);
    return 0;
}

static void cursor(u8 *cur, const u8 *rec, unsigned w, unsigned ix, unsigned now, unsigned last, u32 id) {
    u32 word;
    s32 i, n;
    u8 c;
    memcpy(&word, cur + w, 4);
    i = (s8)cur[ix];
    n = (s8)sp3_ram[(word & 0x1FFFFFu) + (u32)(i + 1)];
    if (n != 0x3F) cur[ix] = (u8)(n == 0x7F ? 0 : i + 1);
    c = sp3_ram[(word & 0x1FFFFFu) + (u32)(s32)(s8)cur[ix]];
    cur[now] = c;
    if ((s8)c != (s8)cur[last]) {
        u32 f88;
        long long v = sp3_hook(FTA_D404, (long long)(u32)(s32)(s8)c, 0x33, 0x37, 5);
        memcpy(&f88, rec + 0x88 /* PS1-layout */, 4);
        sp3_hook(FTA_D320, (long long)f88, (long long)id, (long long)(s32)v, 0);
    }
    cur[last] = cur[now];
}

static void model(void) {
    u8 *cur = sp3_ram + SP3_CUR;
    const u8 *rec = sp3_ram + SP3_REC;
    cursor(cur, rec, 0x04, 0x0E, 0x0C, 0x0D, 0x110010u);
    cursor(cur, rec, 0x08, 0x11, 0x0F, 0x10, 0x130012u);
}

static void run(int which) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    static const u8 idx[] = {0x00, 0x01, 0x05, 0x7E, 0x7F, 0x80, 0xFE, 0xFF, 0x40, 0x3F};
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (sp3_case = 0; sp3_case < 300; sp3_case++) {
        unsigned j;
        u8 *cur = ps1ram + SP3_CUR;
        u32 w;
        for (j = 0; j < 0x600; j++) {
            u8 v = (u8)(j * 151 + sp3_case * 7 + 3);
            if ((j + sp3_case) % 5 == 0) v = 0x3F;
            if ((j + sp3_case) % 7 == 0) v = 0x7F;
            ps1ram[SP3_CUR + j] = v;
        }
        /* PS1-layout: the cursor's asm offsets */
        w = PS1_KSEG0_BASE | SP3_S1; memcpy(cur + 0x04 /* PS1-layout */, &w, 4);
        w = PS1_KSEG0_BASE | SP3_S2; memcpy(cur + 0x08 /* PS1-layout */, &w, 4);
        cur[0x0E] /* PS1-layout */ = idx[sp3_case % 10];
        cur[0x11] /* PS1-layout */ = idx[(sp3_case / 10) % 10];
        if (sp3_case % 3 == 0) cur[0x0D] /* PS1-layout */ = ps1ram[SP3_S1 + (u32)(s32)(s8)(u8)(idx[sp3_case % 10] + 1)];
        if (sp3_case % 4 == 0) cur[0x10] /* PS1-layout */ = ps1ram[SP3_S2 + (u32)(s32)(s8)cur[0x11] /* PS1-layout */];
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(sp3_want, 0, sizeof sp3_want);
        memset(sp3_got, 0, sizeof sp3_got);
        sp3_n_want = sp3_n_got = 0;
        sp3_ram = want; sp3_log = sp3_want; sp3_n = &sp3_n_want;
        model();
        sp3_ram = ps1ram; sp3_log = sp3_got; sp3_n = &sp3_n_got;
        if (which == 0) {
            st0d__Stg_step_model_row_script_pair_3F((StgRec *)(ps1ram + SP3_REC), (StgInitA *)(ps1ram + SP3_CUR));
        } else {
            st1a__Stg_step_model_row_script_pair_3F((StgRec *)(ps1ram + SP3_REC), ps1ram + SP3_CUR);
        }
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(sp3_n_got == sp3_n_want);
        FT_CHECK(memcmp(sp3_got, sp3_want, sizeof sp3_got) == 0);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st1a_Stg_step_model_row_script_pair_3F(void) {
    FtAnimHook *old = ft_hook_anim;
    ft_hook_anim = sp3_hook;
    run(0);
    run(1);
    ft_hook_anim = old;
}
