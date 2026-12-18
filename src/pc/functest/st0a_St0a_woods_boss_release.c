/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, the byte value and fixture addresses read from the asm. */
/* Equivalence test of the FUNCTIONAL `St0a_woods_boss_release(rec)` of the st0a overlay (src/ovl/st0a/text_80108794.c; the C symbol of the PC build is st0a__St0a_woods_boss_release), a teardown. The asm: for the two
 * words at rec + 0x528 and rec + 0x52C, in this order, a nonzero word is a PS1 address and its byte +0xA is set to 2; then Pool_defer_class60_free(word) for a nonzero word at rec + 0x4C0, then for a nonzero
 * word at rec + 0x4C4; then Pool_defer_class40_free(rec). The expectation is that model over the whole of ps1ram (so a store anywhere else is seen) and the scratchpad, and the sequence of the calls: both callees
 * are recording doubles (wraps.h, ft_hook_pool; test doubles of pc_functest only) that change nothing else. Model-only controls (each must differ from the asm model on at least three cases): the
 * second word skipped, a third word at +0x530 handled, the value 1, the byte +0xB, the first call skipped, the second call skipped, the two calls swapped, Pool_defer_class40_free first, Pool_defer_class40_free missing, the
 * +0x528 word taken from +0x4C0, Pool_defer_class60_free also on the +0x528 words. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st0a__St0a_woods_boss_release(u8 *rec);

#define REC 0x001F0000u
#define TGT 0x001E0000u /* fixture records: TGT + 0x100 * n */
#define NFLAW 11
#define NCASE 600
#define MAXLOG 16

typedef struct {
    int n;
    int kind[MAXLOG];
    u32 off[MAXLOG];
} CallLog;

static CallLog *curlog;

static void put32(u8 *ram, u32 off, u32 v) { memcpy(ram + off, &v, 4); }
static u32 get32(const u8 *ram, u32 off) {
    u32 v;

    memcpy(&v, ram + off, 4);
    return v;
}
static void rec_call(int kind, u32 off) {
    if (curlog->n < MAXLOG) {
        curlog->kind[curlog->n] = kind;
        curlog->off[curlog->n] = off;
    }
    curlog->n++;
}
/* a pointer word of the record is the KSEG0 view of a fixture record */
static u32 w2off(u32 w) { return w & 0x1FFFFFFFu; }

static void model(u8 *ram, int flaw) {
    u32 a[3], c, d, e;
    int i, n = flaw == 1 ? 1 : 2;
    u32 ptr0 = flaw == 10 ? 0x4C0u : 0x528u;

    for (i = 0; i < n + (flaw == 2); i++) {
        a[i] = get32(ram, REC + ptr0 + 4 * i);
        if (a[i] != 0) {
            ram[w2off(a[i]) + (flaw == 4 ? 0xB : 0xA)] = flaw == 3 ? 1 : 2;
            if (flaw == 11) {
                rec_call(FTP_18D8, w2off(a[i]));
            }
        }
    }
    c = get32(ram, REC + 0x4C0);
    d = get32(ram, REC + 0x4C4);
    e = REC;
    if (flaw == 8) {
        rec_call(FTP_187C, e);
    }
    if (flaw == 7) {
        if (d != 0) {
            rec_call(FTP_18D8, w2off(d));
        }
        if (c != 0) {
            rec_call(FTP_18D8, w2off(c));
        }
    } else {
        if (c != 0 && flaw != 5) {
            rec_call(FTP_18D8, w2off(c));
        }
        if (d != 0 && flaw != 6) {
            rec_call(FTP_18D8, w2off(d));
        }
    }
    if (flaw != 8 && flaw != 9) {
        rec_call(FTP_187C, e);
    }
}

static void pool_hook(int kind, long long a) {
    FT_CHECK(kind == FTP_187C || kind == FTP_18D8);
    rec_call(kind, (u32)((u8 *)(intptr_t)a - ps1ram));
}

void functest_st0a_St0a_woods_boss_release(void) {
    u8 *saved = malloc(PS1_RAM_SIZE), *exp = malloc(PS1_RAM_SIZE), *fl = malloc(PS1_RAM_SIZE);
    u8 saved_scr[PS1_SCRATCH_SIZE];
    u32 s = 0x10CB1Cu;
    int diff[NFLAW + 1] = {0};
    CallLog explog, flog, clog;
    int c, f, k;

    FT_CHECK(saved != NULL && exp != NULL && fl != NULL);
    if (saved == NULL || exp == NULL || fl == NULL) {
        free(saved);
        free(exp);
        free(fl);
        return;
    }
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(saved_scr, g_scratch, PS1_SCRATCH_SIZE);

    for (c = 0; c < NCASE; c++) {
        static const u32 slot[5] = {0x528u, 0x52Cu, 0x530u, 0x4C0u, 0x4C4u};
        u32 mask;

        /* noise over the record and the fixture records, then the pointer words by the mask (the first 32 cases cover the 32 masks; later ones are random) */
        for (k = 0; k < 0x600; k += 4) {
            s = s * 1664525u + 1013904223u;
            put32(ps1ram, REC + (u32)k, s);
        }
        for (k = 0; k < 0x600; k += 4) {
            s = s * 1664525u + 1013904223u;
            put32(ps1ram, TGT + (u32)k, s);
        }
        s = s * 1664525u + 1013904223u;
        mask = c < 32 ? (u32)c : (s >> 16) & 31u;
        for (k = 0; k < 5; k++) {
            put32(ps1ram, REC + slot[k], (mask >> k) & 1u ? PS1_KSEG0_BASE + TGT + 0x100u * (u32)(k + 1) : 0u);
        }
        memcpy(fl, ps1ram, PS1_RAM_SIZE);
        curlog = &explog;
        memset(&explog, 0, sizeof explog);
        model(ps1ram, 0);
        memcpy(exp, ps1ram, PS1_RAM_SIZE);
        for (f = 1; f <= NFLAW; f++) {
            memcpy(ps1ram, fl, PS1_RAM_SIZE);
            curlog = &flog;
            memset(&flog, 0, sizeof flog);
            model(ps1ram, f);
            if (memcmp(ps1ram, exp, PS1_RAM_SIZE) != 0 || memcmp(&flog, &explog, sizeof flog) != 0) {
                diff[f]++;
            }
        }
        memcpy(ps1ram, fl, PS1_RAM_SIZE);
        curlog = &clog;
        memset(&clog, 0, sizeof clog);
        ft_hook_pool = pool_hook;
        st0a__St0a_woods_boss_release(ps1ram + REC);
        ft_hook_pool = NULL;
        FT_CHECK(memcmp(ps1ram, exp, PS1_RAM_SIZE) == 0);
        FT_CHECK(memcmp(&clog, &explog, sizeof clog) == 0);
        FT_CHECK(memcmp(g_scratch, saved_scr, PS1_SCRATCH_SIZE) == 0);
        memcpy(ps1ram, saved, PS1_RAM_SIZE);
    }
    for (f = 1; f <= NFLAW; f++) {
        FT_CHECK(diff[f] >= 3);
    }
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    free(saved);
    free(exp);
    free(fl);
}
