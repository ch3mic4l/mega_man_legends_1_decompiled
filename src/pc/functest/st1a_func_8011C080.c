/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table addresses and constants read from the asm. */
/* Equivalence test of the FUNCTIONAL `func_8011C080(rec)` of the st1a overlay (src/ovl/st1a/text_80117BCC.c; the C symbol of the PC build is st1a__func_8011C080), a weighted
 * pick of one of five values. The block B is at rec+0x440. When the halfword flag word at B+0 has bit 0x40 clear, the weight row is D_80132EBC and the bit is set; otherwise the row is
 * D_80132ECC, or D_80132EC4 when the halfword at rec+0x6E (signed) is >= the halfword at rec+0xB0 shifted left 16 and right 17 (arithmetic), and the bit is cleared. Five weights are
 * copied to D_80132ED4 (0 for a value D_80132EDC[i] equal to the last pick B[0x7C] when the repeat count B[0x7D] is >= 2) and summed (s16). The roll, the halfword at B+2, modulo the
 * sum is walked over the running weights of the row until it is below them; the halfword at rec+0x0A becomes 0, f09 (rec+0x09) is D_80132EDC[that index], a pick of 5 stores the
 * halfword 1 at B+0x70, B[0x7D] counts repeats (else 0) and B[0x7C] is the pick. Returns 1. The whole of ps1ram, the scratchpad and the return value are compared. Model-only controls
 * (each must differ from the asm model on at least three cases): the rows of the two branches swapped, flag 0x80, shift 16, shift logical, > instead of >=, repeat limit 3, the
 * exclusion without the value match, an excluded weight still summed, D_80132ED4 not zeroed, <= in the walk, the modulus sum + 1, the 0x70 store skipped, its value 2, the pick 6,
 * the repeat step 2, the repeat count not reset, the last pick not stored, a byte store at 0x0A, the return 0, the flag not cleared, the first value always, the walk starting at 1. */
#include "functest.h"

#include "common.h"
#include "ovl/stgrec.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

s32 st1a__func_8011C080(StgRec *rec);

#define REC 0x001F0000u      /* a free-standing record */
#define REC_LEN 0x4C0u
#define ROW_A 0x00132EBCu    /* D_80132EBC: the rows are 8 bytes apart */
#define ROW_B 0x00132EC4u    /* D_80132EC4 */
#define ROW_C 0x00132ECCu    /* D_80132ECC */
#define INUSE 0x00132ED4u    /* D_80132ED4: the weights in use */
#define VALS 0x00132EDCu     /* D_80132EDC: the values the picks stand for */
#define NFLAW 22
#define NCASE 400

static s16 g16(const u8 *p, u32 off) {
    s16 v;

    memcpy(&v, p + off, 2);
    return v;
}
static u16 gu16(const u8 *p, u32 off) { return (u16)g16(p, off); }
static void p16(u8 *p, u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}

/* the asm written out; flaw 0 = the asm */
static s32 model(u8 *ram, u32 rec, int flaw) {
    u8 *r = ram + rec, *b = r + 0x440; /* PS1-layout */
    const u8 *tb, *vals = ram + VALS;
    u32 flag = flaw == 2 ? 0x80u : 0x40u, fl = gu16(r, 0x440), roll = gu16(b, 2);
    s16 sum = 0, acc = flaw == 22 ? 1 : 0;
    int i, j;

    if (!(fl & flag)) {
        tb = ram + (flaw == 1 ? ROW_C : ROW_A);
        p16(r, 0x440, fl | flag);
    } else {
        s32 thr, w = (s32)((u32)gu16(r, 0xB0) << 16);

        tb = ram + (flaw == 1 ? ROW_A : ROW_C);
        thr = flaw == 3 ? w >> 16 : flaw == 5 ? (s32)((u32)w >> 17) : w >> 17;
        if (flaw == 4 ? g16(r, 0x6E) > thr : g16(r, 0x6E) >= thr) {
            tb = ram + ROW_B;
        }
        p16(r, 0x440, fl & (flaw == 20 ? 0xFFFFu : 0xFFBFu));
    }
    for (i = 0; i < 5; i++) {
        int ex = flaw == 7 ? (b[0x7D] >= 2 && i < 4) : (b[0x7C] == vals[i] && b[0x7D] >= (flaw == 6 ? 3 : 2)); /* PS1-layout */

        if (ex) {
            if (flaw != 9) {
                ram[INUSE + (u32)i] = 0;
            }
            if (flaw == 8) {
                sum = (s16)(sum + tb[i]);
            }
        } else {
            ram[INUSE + (u32)i] = tb[i];
            sum = (s16)(sum + tb[i]);
        }
    }
    for (j = 0; j < 5; j++) {
        u32 m = roll % (u32)(flaw == 11 ? sum + 1 : sum);

        acc = (s16)(acc + tb[j]);
        if (flaw == 10 ? (s32)m <= acc : (s32)m < acc) {
            break;
        }
    }
    if (flaw == 18) {
        r[0x0A] = 0; /* PS1-layout */
    } else {
        p16(r, 0x0A, 0);
    }
    r[9] = flaw == 21 ? vals[0] : vals[j]; /* PS1-layout */
    if (r[9] == (flaw == 14 ? 6 : 5) && flaw != 12) { /* PS1-layout */
        p16(b, 0x70, flaw == 13 ? 2 : 1);
    }
    if (b[0x7C] == r[9]) { /* PS1-layout */
        b[0x7D] = (u8)(b[0x7D] + (flaw == 15 ? 2 : 1)); /* PS1-layout */
    } else if (flaw != 16) {
        b[0x7D] = 0; /* PS1-layout */
    }
    if (flaw != 17) {
        b[0x7C] = r[9]; /* PS1-layout */
    }
    return flaw == 19 ? 0 : 1;
}

void functest_st1a_func_8011C080(void) {
    static const u8 reps[] = {0, 1, 2, 3, 0xFF, 2};
    u8 *saved = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], base_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x11C080u;
    int diff[NFLAW + 1] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL && base != NULL && exp != NULL);
    if (saved == NULL || base == NULL || exp == NULL) {
        free(saved);
        free(base);
        free(exp);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < NCASE; c++) {
        static const u8 vsets[2][5] = {{3, 5, 1, 4, 2}, {3, 6, 1, 4, 2}};
        u8 *r;
        s32 thr, ret, mret;
        u32 fl;

        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < (int)REC_LEN; k += 4) { /* a free-standing record with its block, */
            s = s * 1664525u + 1013904223u;
            memcpy(ps1ram + REC + (u32)k, &s, 4);
        }
        for (k = 0; k < 0x28; k += 4) { /* the tables, */
            s = s * 1664525u + 1013904223u;
            memcpy(ps1ram + ROW_A + (u32)k, &s, 4);
        }
        for (k = 0; k < 15; k++) { /* three rows of weights (1..20), */
            s = s * 1664525u + 1013904223u;
            ps1ram[ROW_A + (u32)(k / 5) * 8u + (u32)(k % 5)] = (u8)(1 + (s >> 12) % 20u);
        }
        for (k = 0; k < 5; k++) { /* and the values, rotated so that the pick of 5 lands anywhere */
            ps1ram[VALS + (u32)k] = vsets[c % 7 == 0][(k + c / 3) % 5];
        }
        r = ps1ram + REC;
        fl = (gu16(r, 0x440) & ~0x40u) | (c % 2 ? 0x40u : 0u);
        p16(r, 0x440, fl);
        thr = ((s32)((u32)gu16(r, 0xB0) << 16)) >> 17;
        switch ((c / 3) % 4) { /* the roll's cut against the threshold */
        case 0: p16(r, 0x6E, (u32)thr); break;
        case 1: p16(r, 0x6E, (u32)(thr - 1)); break;
        case 2: p16(r, 0x6E, (u32)(thr + 1)); break;
        default: break;
        }
        if ((c / 4) % 3 != 2) { /* the last pick is one of the values, or noise */
            r[0x440 + 0x7C] = ps1ram[VALS + (u32)((c / 5) % 5)];
        }
        r[0x440 + 0x7D] = reps[(c / 2) % 6];
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        memcpy(base_scr, g_scratch, PS1_SCRATCH_SIZE);

        ret = st1a__func_8011C080((StgRec *)(ps1ram + REC));
        memcpy(exp, ps1ram, PS1_RAM_SIZE); /* the C's result */
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
        mret = model(ps1ram, REC, 0);
        FT_CHECK(ret == mret);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);

        for (f = 1; f <= NFLAW; f++) {
            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
            mret = model(ps1ram, REC, f);
            if (mret != ret || memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
                diff[f]++;
            }
        }
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
    free(saved);
    free(base);
    free(exp);
}
