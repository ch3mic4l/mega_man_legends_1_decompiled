/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80117B0C(rec, sub)` of the st1a overlay (src/ovl/st1a/text_80113460.c; the C symbol of the PC build is st1a__func_80117B0C): a handler of
 * the StgFnSub table D_80132C18. In the order of the asm: func_80117AB4(rec), the byte at 8 of the record + 1 (loaded after the first call, stored in the delay slot of the second),
 * func_80118138(rec, sub). The callees are C and run for real (func_80117AB4 -> func_8002F9C4 on the empty class table, func_80118138 with the table D_80132BD4 indexed by the stage
 * byte D_800C4C51: an entry 0 does nothing, an entry that is a hook runs, with the position saves before it and func_80117950 / func_8002C8CC after it).
 *
 * Expectations: `model()` is the control flow of the asm written out by hand around those callees; the whole of ps1ram and the scratchpad must equal the C's afterwards. The cases
 * walk f08 over its edges (0, 0x7F, 0x80, 0xFE, 0xFF: the byte wraps) and the stage byte over entries 0 and non-0. Model-only controls (each must differ on at least three cases): no
 * increment, +2, the first call dropped, the second call dropped, its arguments swapped, the increment after the second call. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "r4.h"
#include "ovl/stgrec.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void st1a__func_80117B0C(void *arg0, void *arg1);
void st1a__func_80117AB4(StgRec *arg0);
void st1a__func_80118138(void *arg0, void *arg1);

#define ENT 0x0016C000u /* ENTRY_TABLE_STAGE: a count, then 16-byte entries */
#define REC 0x001F0000u   /* the record */
#define SUB 0x001F2000u   /* the sub-record: two script tracks at the start (tab0, tab1, pos0, wait0, pos1, wait1) */
#define TBL 0x00132BD4u   /* D_80132BD4: handlers by stage byte */
#define STAGE 0x000C4C51u /* D_800C4C51 */
#define REC_LEN 0x600u
#define NFLAW 6
#define NCASE 300

static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

/* the handler entered through D_80132BD4: it marks both records so that the call and its arguments show */
#define HOOK_ADDR (PS1_KSEG0_BASE + 0x11000u)
static void hook(StgRec *a, StgRec *b) {
    /* PS1-layout: bytes 0x20 and 8 of the record, byte 1 of the sub-record */
    ((u8 *)a)[0x20] = (u8)(((u8 *)a)[0x20] + 3 + ((u8 *)a)[8]); /* sees f08, so a late increment shows */
    ((u8 *)b)[1] ^= 0x5A;
}
static const Ps1FnEntry r4_e[] = {{HOOK_ADDR, (void (*)(void))hook}};
static const char *const r4_n[] = {"hook"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 1, NULL, 0};

/* the asm written out around the real callees; flaw 0 = the asm */
static void model(u8 *img, int flaw) {
    StgRec *rec = (StgRec *)(img + REC);
    void *sub = img + SUB;

    if (flaw != 3) {
        st1a__func_80117AB4(rec);
    }
    if (flaw != 6) {
        rec->f08 = (u8)(rec->f08 + (flaw == 1 ? 0 : flaw == 2 ? 2 : 1));
    }
    if (flaw != 4) {
        if (flaw == 5) {
            st1a__func_80118138(sub, rec);
        } else {
            st1a__func_80118138(rec, sub);
        }
    }
    if (flaw == 6) {
        rec->f08 = (u8)(rec->f08 + 1);
    }
}

void functest_st1a_func_80117B0C(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *base = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE], base_scr[PS1_SCRATCH_SIZE], exp_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x117B0Cu;
    int diff[NFLAW + 1] = {0};
    int c, f, k;

    FT_CHECK(saved != NULL && base != NULL && exp != NULL);
    if (saved == NULL || base == NULL || exp == NULL) {
        free(saved);
        free(base);
        free(exp);
        return;
    }
    pc_r4_install(&r4_t);
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < NCASE; c++) {
        static const u8 f08s[] = {0, 1, 0x7F, 0x80, 0xFE, 0xFF};

        memcpy(ps1ram, saved, PS1_RAM_SIZE);
        memcpy(g_scratch, saved_scr, PS1_SCRATCH_SIZE);
        for (k = 0; k < (int)REC_LEN; k += 4) { /* noise over the record */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + REC + k, s);
        }
        for (k = 0; k < 0x10; k += 4) { /* the script pair: frames left nonzero so that func_80117950 only counts down */
            s = s * 1664525u + 1013904223u;
            wr32(ps1ram + SUB + k, s);
        }
        ps1ram[SUB + 9] = (u8)(1 + (s >> 8) % 100u);
        ps1ram[SUB + 0xB] = (u8)(1 + (s >> 16) % 100u);
        ps1ram[REC + 8] = f08s[(u32)c % 6u];
        ps1ram[REC + 0x88] = 0;
        /* func_8002F9C4's lookup must hit (a miss returns the trap address): class 0 (rec byte 1 = 1), key 0x33, one entry of an inert class */
        ps1ram[REC + 1] = 1;
        ps1ram[REC + 2] = 0x33;
        ps1ram[REC + 0x76] = 1; /* func_8002C8CC then skips its height probe (it walks the stage collision) */
        wr32(ps1ram + ENT, 1u);
        memset(ps1ram + ENT + 4, 0, 16);
        ps1ram[ENT + 4 + 1] = 0x33;
        ps1ram[STAGE] = (u8)(c % 4);
        for (k = 0; k < 4; k++) { /* entry 0 for the stage bytes 0 and 2, the hook for 1 and 3 */
            wr32(ps1ram + TBL + 4 * k, (k & 1) ? HOOK_ADDR : 0u);
        }
        memcpy(base, ps1ram, PS1_RAM_SIZE);
        memcpy(base_scr, g_scratch, PS1_SCRATCH_SIZE);

        st1a__func_80117B0C(ps1ram + REC, ps1ram + SUB);
        memcpy(exp, ps1ram, PS1_RAM_SIZE); /* the C's result */
        memcpy(exp_scr, g_scratch, PS1_SCRATCH_SIZE);

        memcpy(ps1ram, base, PS1_RAM_SIZE);
        memcpy(g_scratch, base_scr, PS1_SCRATCH_SIZE);
        model(ps1ram, 0);
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(g_scratch, exp_scr, PS1_SCRATCH_SIZE) == 0);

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
    pc_r4_install(NULL);
    free(saved);
    free(base);
    free(exp);
}
