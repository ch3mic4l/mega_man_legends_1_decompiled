/* DATA-OK: synthetic fixtures, expected calls derived from the asm. Family 332 (332 B, MATCHING, three copies:
 * st0b Stg_step_model_row_halfword_script_pair_rows_10_12 (was func_80102DD8) and its _b (was func_80103410), st19
 * Stg_step_model_row_halfword_script_pair_rows_10_12 (was func_80113A2C); the bodies changed in m7-stgunblock6 r1's
 * formlint repair: the u32 `entry` and the dropped (s16) casts on the last-value stores). The model is written from
 * the st0b asm with the block's asm offsets (PS1-layout), never from the C. For each of the two scripts (script
 * word +0x0C, index +0x04, current +0x00, last +0x02, id 0x10000F; then script word +0x10, index +0x0A, current +0x06, last +0x08, id 0x120011):
 *   i = lh index; n = lh script[i * 2 + 2]; n != 0x3FFF: sh (n == 0x7FFF ? 0 : i + 1) at index.
 *   c = lhu script[(lh index) * 2]; sh c at current; (s16)c != lh last: v = Math_pack_divmod_scaled((s16)c, 0x33, 0x37, 5),
 *   Model_rows_copy_with_delta(lw rec+0x88, id, v). Then sh (lhu current) at last (a reload after the calls). */
#include "functest.h"
#include "wraps.h"
#include "ovl/stgrec.h"
#include "runtime.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st0b__Stg_step_model_row_halfword_script_pair_rows_10_12(void *, void *);
void st0b__Stg_step_model_row_halfword_script_pair_rows_10_12_b(void *, void *);
void st19__Stg_step_model_row_halfword_script_pair_rows_10_12(void *, void *);

#define HP_BLK 0x150000u
#define HP_REC 0x150100u
#define HP_S1 0x158000u /* script bases with room for a negative (s16) index on either side */
#define HP_S2 0x168000u
typedef struct {
    long long kind, a, b, c, d;
    u8 blk[0x14];
} HpCall;
static HpCall hp_want[4], hp_got[4], *hp_log;
static unsigned hp_n_want, hp_n_got, *hp_n;
static u8 *hp_ram;
static unsigned hp_case;

static u16 rd16(const u8 *p) { u16 v; memcpy(&v, p, 2); return v; }
static void wr16(u8 *p, u16 v) { memcpy(p, &v, 2); }

/* Both callees: logged with the block; Math_pack_divmod_scaled returns a value from its argument, Model_rows_copy_with_delta rewrites the
 * two current halfwords so the stores to the last halfwords must reload them. */
static long long hp_hook(int kind, long long a, long long b, long long c, long long d) {
    u8 *blk = hp_ram + HP_BLK;
    HpCall *e = &hp_log[*hp_n < 4 ? *hp_n : 3];
    (*hp_n)++;
    e->kind = kind; e->a = a; e->b = b; e->c = c; e->d = d;
    memcpy(e->blk, blk, sizeof e->blk);
    if (kind == FTA_D404) return (long long)(s32)((u32)a * 0x10001u + hp_case);
    wr16(blk + 0x00 /* PS1-layout */, (u16)(rd16(blk + 0x00 /* PS1-layout */) + 0x1234));
    wr16(blk + 0x06 /* PS1-layout */, (u16)(rd16(blk + 0x06 /* PS1-layout */) + 0x4321));
    return 0;
}

static void script(u8 *blk, const u8 *rec, unsigned w, unsigned ix, unsigned now, unsigned last, u32 id) {
    u32 word, f88;
    s32 i, n;
    u16 c;
    memcpy(&word, blk + w, 4);
    i = (s16)rd16(blk + ix);
    n = (s16)rd16(hp_ram + ((word + (u32)(i * 2) + 2) & 0x1FFFFFu));
    if (n != 0x3FFF) wr16(blk + ix, (u16)(n == 0x7FFF ? 0 : i + 1));
    c = rd16(hp_ram + ((word + (u32)((s32)(s16)rd16(blk + ix) * 2)) & 0x1FFFFFu));
    wr16(blk + now, c);
    if ((s16)c != (s16)rd16(blk + last)) {
        long long v = hp_hook(FTA_D404, (long long)(u32)(s32)(s16)c, 0x33, 0x37, 5);
        memcpy(&f88, rec + 0x88 /* PS1-layout */, 4);
        hp_hook(FTA_D320, (long long)f88, (long long)id, (long long)(s32)v, 0);
    }
    wr16(blk + last, rd16(blk + now));
}

static void model(void) {
    u8 *blk = hp_ram + HP_BLK;
    const u8 *rec = hp_ram + HP_REC;
    script(blk, rec, 0x0C, 0x04, 0x00, 0x02, 0x10000Fu);
    script(blk, rec, 0x10, 0x0A, 0x06, 0x08, 0x120011u);
}

static void run(int which) {
    u8 *keep = malloc(PS1_RAM_SIZE), *want = malloc(PS1_RAM_SIZE);
    static const u16 idx[] = {0x0000, 0x0001, 0x0005, 0x7FFE, 0x7FFF, 0x8000, 0xFFFE, 0xFFFF, 0x0040, 0x3FFF};
    FT_CHECK(keep && want);
    if (!keep || !want) { free(keep); free(want); return; }
    memcpy(keep, ps1ram, PS1_RAM_SIZE);
    for (hp_case = 0; hp_case < 300; hp_case++) {
        unsigned j, k;
        u8 *blk = ps1ram + HP_BLK;
        u32 w, f88 = (PS1_KSEG0_BASE | 0x123450u) + hp_case;
        memset(blk, 0, 0x200);
        for (j = 0; j < 0x14; j++) blk[j] = (u8)(j * 151 + hp_case * 7 + 3);
        /* PS1-layout: the block's asm offsets */
        w = PS1_KSEG0_BASE | HP_S1; memcpy(blk + 0x0C, &w, 4);
        w = PS1_KSEG0_BASE | HP_S2; memcpy(blk + 0x10, &w, 4);
        wr16(blk + 0x04, idx[hp_case % 10]);
        wr16(blk + 0x0A, idx[(hp_case / 10) % 10]);
        memcpy(ps1ram + HP_REC + 0x88, &f88, 4);
        /* the script entries around each index (both sides of the base, for the negative ones) */
        for (k = 0; k < 2; k++) {
            u32 base = k ? HP_S2 : HP_S1;
            s32 i0 = (s16)rd16(blk + (k ? 0x0A : 0x04));
            s32 d;
            for (d = -2; d <= 3; d++) {
                u16 v = (u16)(d * 0x0101 + hp_case * 13 + k * 0x55);
                unsigned sel = (unsigned)(hp_case + k * 3 + (unsigned)(d + 2)) % 6;
                if ((hp_case + (unsigned)(d + 2)) % 4 == 0) v |= 0x8000; /* negative entries too */
                if (d == 1 && sel == 0) v = 0x3FFF;
                if (d == 1 && sel == 1) v = 0x7FFF;
                wr16(ps1ram + ((base + (u32)((i0 + d) * 2)) & 0x1FFFFFu), v);
            }
            wr16(ps1ram + base, (u16)(0x0BAD + hp_case + k));
            if (hp_case % 3 == k) /* last equal to the next current entry: no call */
                wr16(blk + (k ? 0x08 : 0x02), rd16(ps1ram + ((base + (u32)((i0 + 1) * 2)) & 0x1FFFFFu)));
        }
        memcpy(want, ps1ram, PS1_RAM_SIZE);
        memset(hp_want, 0, sizeof hp_want);
        memset(hp_got, 0, sizeof hp_got);
        hp_n_want = hp_n_got = 0;
        hp_ram = want; hp_log = hp_want; hp_n = &hp_n_want;
        model();
        hp_ram = ps1ram; hp_log = hp_got; hp_n = &hp_n_got;
        if (which == 0) {
            st0b__Stg_step_model_row_halfword_script_pair_rows_10_12(ps1ram + HP_REC, ps1ram + HP_BLK);
        } else if (which == 1) {
            st0b__Stg_step_model_row_halfword_script_pair_rows_10_12_b(ps1ram + HP_REC, ps1ram + HP_BLK);
        } else {
            st19__Stg_step_model_row_halfword_script_pair_rows_10_12(ps1ram + HP_REC, ps1ram + HP_BLK);
        }
        FT_CHECK(memcmp(ps1ram, want, PS1_RAM_SIZE) == 0);
        FT_CHECK(hp_n_got == hp_n_want);
        FT_CHECK(memcmp(hp_got, hp_want, sizeof hp_got) == 0);
        /* clear the script entries for the next case */
        memcpy(ps1ram, keep, PS1_RAM_SIZE);
    }
    memcpy(ps1ram, keep, PS1_RAM_SIZE);
    free(keep);
    free(want);
}

void functest_st0b_Stg_step_model_row_halfword_script_pair_rows_10_12(void) {
    FtAnimHook *old = ft_hook_anim;
    ft_hook_anim = hp_hook;
    run(0);
    run(1);
    run(2);
    ft_hook_anim = old;
}
