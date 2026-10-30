/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80102DD8(rec)` of the st1a overlay (src/ovl/st1a/text.c; the C symbol of the PC build is st1a__func_80102DD8): with f10 the word at 0x10
 * of the record it ends in the fade call func_801025F4(0xAA, 0x6C, 0x1E, a3) (24 gouraud triangles into the scratchpad cursor at 0x70 and the table head of the display buffer
 * D_80098934[0], then one draw mode) with the halfword a3 =
 *   f10 == 0:        0, after func_80031988(PS1_P(fA0)) (the 0x48-byte pool free), func_8010282C(rec, 1) (a fresh pool object whose address goes to fA0), D_800BBA90 = 0 (a byte) and
 *                    the halfword at 0x56 of the record whose address is the word at 0x28 set to 0x80;
 *   0 < f10 < 0x20:  f10 * 8 (as a halfword; negative f10 gives a negative halfword);  0x20 <= f10 < 0x40: 0xFF;  0x40 <= f10 < 0x60: 0xFF - (f10 - 0x40) * 8;  f10 >= 0x60: 0.
 *
 * Expectations. The callees (func_80031988, func_8010282C, func_801025F4 with the libgte table) are real and run in both the model and the C; `model()` is the control flow of the
 * asm written out by hand around them, and the whole of ps1ram and the scratchpad must equal the C's afterwards. The pool words, the record, the display buffer and the
 * primitive area are noise. The cases walk the f10 edges (0, 1, 0x1F, 0x20, 0x3F, 0x40, 0x5F, 0x60, 0x7FFFFFFF, negatives) and the pool states (empty, partly used, full).
 * Model-only controls (each must differ from the asm model on at least three cases): the thresholds 0x1F, 0x21, 0x3F, 0x5F, 0x61, f10 * 4, 0xFE, the ramp sign and step, a3 = 1 on
 * the zero path, the halfword 0x7F, D_800BBA90 left alone, the call arguments 0xA9, 0x6D, 0x1F, either pool call dropped, f10 <= 0 as the zero path, the halfword written to the record itself. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st1a__func_80102DD8(StgRec *arg0);
void st1a__func_8010282C(StgRec *arg0, s32 arg1);
void st1a__func_801025F4(s16 x, s16 y, s16 radius, s16 red);
void func_80031988(u8 *rec);

#define REC 0x001F0000u    /* the record */
#define REC2 0x001F1000u   /* the record at its word 0x28 */
#define DB 0x001F2000u     /* the display buffer: the table head at 0x74 */
#define PRIM 0x001F4000u   /* the first primitive */
#define POOL 0x000A3B40u   /* D_800A3B40: the 64 records of 0x48 bytes */
#define DBPTR 0x00098934u  /* D_80098934 */
#define INUSE 0x00098838u  /* D_80098838: the two in-use words */
#define PEND 0x000988C8u   /* D_800988C8: the two pending words */
#define FLAG 0x000BBA90u   /* D_800BBA90 */
#define TAB_OFF 0x00092348u /* libgte's quarter-wave table (1025 halfwords): zero in the test's RAM, 4096 * sin(2 pi i / 4096) is written there */
#define CUR_OFF 0x70u      /* the cursor in the scratchpad */
#define NFLAW 20
#define NCASE 400

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}

static void wr16(u8 *p, u32 v) {
    u16 h = (u16)v;
    memcpy(p, &h, 2);
}

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the asm written out around the real callees; flaw 0 = the asm */
static void model(u8 *img, int flaw) {
    s32 f10 = (s32)rd32(img + REC + 0x10);
    s32 a3;
    int zero = flaw == 19 ? f10 <= 0 : f10 == 0;

    if (zero) {
        if (flaw != 14) {
            func_80031988(ps1ram + (rd32(img + REC + 0xA0) - PS1_KSEG0_BASE));
        }
        if (flaw != 15) {
            st1a__func_8010282C((StgRec *)(img + REC), 1);
        }
        if (flaw != 11) {
            img[FLAG] = 0;
        }
        wr16(img + (flaw == 20 ? REC : rd32(img + REC + 0x28) - PS1_KSEG0_BASE) + 0x56, flaw == 10 ? 0x7Fu : 0x80u);
        a3 = flaw == 9 ? 1 : 0;
    } else {
        a3 = (s16)((u32)f10 * (flaw == 7 ? 4u : 8u));
        if (f10 >= (flaw == 1 ? 0x1F : flaw == 2 ? 0x21 : 0x20)) {
            a3 = flaw == 8 ? 0xFE : 0xFF;
            if (f10 >= (flaw == 3 ? 0x3F : 0x40)) {
                if (f10 < (flaw == 4 ? 0x5F : flaw == 5 ? 0x61 : 0x60)) {
                    a3 = flaw == 6 ? 0xFF + ((f10 - 0x40) * 8) : flaw == 18 ? 0xFF - ((f10 - 0x40) * 4) : 0xFF - ((f10 - 0x40) * 8);
                } else {
                    a3 = flaw == 17 ? 1 : 0;
                }
            }
        }
    }
    st1a__func_801025F4(flaw == 12 ? 0xA9 : 0xAA, flaw == 13 ? 0x6D : 0x6C, flaw == 16 ? 0x1F : 0x1E, (s16)a3);
}

void functest_st1a_func_80102DD8(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *cur = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], base_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x102DD8u;
    int diff[NFLAW + 1] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL && cur != NULL && exp != NULL && base != NULL);
    if (saved == NULL || cur == NULL || exp == NULL || base == NULL) {
        free(saved);
        free(cur);
        free(exp);
        free(base);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < 1025; k++) {
        wr16(ps1ram + TAB_OFF + 2 * k, (u32)(s32)lround(4096.0 * sin((double)k * 2.0 * M_PI / 4096.0)));
    }
    memcpy(cur, ps1ram, PS1_RAM_SIZE); /* the table in */

    for (c = 0; c < NCASE; c++) {
        static const s32 f10s[] = {0, 1, 2, 0x0F, 0x1E, 0x1F, 0x20, 0x21, 0x3E, 0x3F, 0x40, 0x41, 0x5E, 0x5F, 0x60, 0x61, 0x7F, 0x1000, 0x7FFFFFFF, -1, -2, -0x20, -0x1000, (s32)(1u << 31)};
        s32 f10 = f10s[(u32)c % 24u];
        u32 pool = (u32)c % 8u; /* in-use pattern: empty .. full */

        memcpy(ps1ram, cur, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < 0x100; k += 4) { /* noise over the records */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + REC + k, s);
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + REC2 + k, s);
        }
        s = s * 1664525u + 1013904223u;
        if (c % 5 == 4) {
            f10 = (s32)s;
        }
        wr32(ps1ram + REC + 0x10, (u32)f10);
        wr32(ps1ram + REC + 0x28, PS1_KSEG0_BASE + REC2);
        s = s * 1664525u + 1013904223u;
        wr32(ps1ram + REC + 0xA0, PS1_KSEG0_BASE + POOL + 0x48u * ((s >> 8) % 64u));
        wr32(ps1ram + DBPTR, PS1_KSEG0_BASE + DB);
        wr32(ps1ram + DB + 0x74, s * 7u);
        wr32(g_scratch + CUR_OFF, PS1_KSEG0_BASE + PRIM + 4u * ((s >> 4) % 16u));
        s = s * 1664525u + 1013904223u;
        wr32(ps1ram + INUSE, pool == 0 ? 0u : pool == 7 ? 0xFFFFFFFFu : s);
        s = s * 1664525u + 1013904223u;
        wr32(ps1ram + INUSE + 4, pool == 0 ? 0u : pool == 7 ? 0xFFFFFFFFu : pool == 6 ? 0u : s);
        s = s * 1664525u + 1013904223u;
        wr32(ps1ram + PEND, s);
        s = s * 1664525u + 1013904223u;
        wr32(ps1ram + PEND + 4, s);
        s = s * 1664525u + 1013904223u;
        ps1ram[FLAG] = (u8)(s >> 8);
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        memcpy(base_scr, g_scratch, PS1_SCRATCH_SIZE);

        st1a__func_80102DD8((StgRec *)(ps1ram + REC));
        memcpy(exp, ps1ram, PS1_RAM_SIZE); /* the C's result */
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
        model(ps1ram, 0);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);
        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        for (f = 1; f <= NFLAW; f++) {
            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
            model(ps1ram, f);
            if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) != 0) {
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
    free(cur);
    free(exp);
    free(base);
}
