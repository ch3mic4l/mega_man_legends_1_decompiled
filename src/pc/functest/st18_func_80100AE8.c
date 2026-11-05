/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values read by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80100AE8(rec)` of the st18 overlay (src/ovl/st18/text.c; the C symbol of the PC build is st18__func_80100AE8): the init handler of a stage record.
 * The asm (140 bytes), in order:
 *   - func_8002F9C4(rec, 0) (the bank wrapper: clears the record's scratch state);
 *   - word +0x158 = 0x02000200, word +0x15C = 0x200;
 *   - word Stg_vertex5_schedule_10 = 0x801023C8, word Stg_vertex5_schedule_12 = 0x80102418 (the two schedule cursors);
 *   - 24 halfwords at +0x186 + 8 * i (i = 23 down to 0) = 0x4210;
 *   - v = byte +8 (read AFTER the call), halfword +0xE = 0 (a halfword over the bytes +0xE and +0xF), byte +8 = v + 1.
 *
 * The callee is a **recording double** (wraps.h: the generic hook `ft_gen_hook`, FTG_F9C4; a test double of pc_functest only): it logs the call (record offset, key offset) and applies a scripted
 * effect (it stores bytes at +8, +0xE, +0xF and +0x158..+0x15F), so that the order of the reads and stores shows. The expectation is `model()`, the asm in its order, on a copy of the whole of
 * ps1ram; the C's whole image and the call log must equal it. Independent of the model: `lits`, the stores as numbers (the expected image = the initial image plus those stores, byte for byte).
 * Flawed models (the byte +8 read before the call, 22 or 25 halfwords, a byte store at +0xE, a halfword store at +0x15C, a wrong constant at +0x158, the two cursors swapped, +8 += 2, the
 * value 0x4211, the stores before the call) run on the same cases and each must differ from the asm model on at least three cases. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
void st18__func_80100AE8(StgRec *arg0);

#define REC 0x001F0000u
#define O_CUR0 0x001078C4u /* Stg_vertex5_schedule_10 */
#define O_CUR1 0x001078C8u /* Stg_vertex5_schedule_12 */
#define NFLAW 10
#define NCASE 3000

static u8 pat_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], keep_scr[PS1_SCRATCH_SIZE];
static unsigned ncalls;
static long long call_rec, call_key;
static u8 eff_f08, eff_val;

static void wr32(u8 *ram, u32 off, u32 v) {
    ram[off] = (u8)v;
    ram[off + 1] = (u8)(v >> 8);
    ram[off + 2] = (u8)(v >> 16);
    ram[off + 3] = (u8)(v >> 24);
}

/* the callee's scripted effect */
static void effect(u8 *ram, u32 rec) {
    u32 k;

    ram[rec + 8] = eff_f08;
    ram[rec + 0xE] = eff_val;
    ram[rec + 0xF] = eff_val;
    for (k = 0; k < 8; k++)
        ram[rec + 0x158 + k] = eff_val;
}

/* the asm on a copy of the image; flaw 0 is the asm */
static void model(u8 *ram, u32 rec, unsigned flaw) {
    u32 i, n = flaw == 2 ? 22 : flaw == 3 ? 25 : 24;
    u8 v = 0;

    if (flaw == 1)
        v = ram[rec + 8];
    if (flaw != 10)
        effect(ram, rec);
    wr32(ram, rec + 0x158, flaw == 6 ? 0x02000000u : 0x02000200u);
    if (flaw == 5) {
        ram[rec + 0x15C] = 0x00;
        ram[rec + 0x15D] = 0x02;
    } else {
        wr32(ram, rec + 0x15C, 0x200);
    }
    wr32(ram, flaw == 7 ? O_CUR1 : O_CUR0, PS1_KSEG0_BASE | 0x1023C8u);
    wr32(ram, flaw == 7 ? O_CUR0 : O_CUR1, PS1_KSEG0_BASE | 0x102418u);
    for (i = 0; i < n; i++) {
        u32 a = rec + 0x186 + i * 8;
        u16 h = flaw == 9 ? 0x4211 : 0x4210;

        ram[a] = (u8)h;
        ram[a + 1] = (u8)(h >> 8);
    }
    if (flaw != 1)
        v = ram[rec + 8];
    ram[rec + 0xE] = 0;
    if (flaw != 4)
        ram[rec + 0xF] = 0;
    ram[rec + 8] = (u8)(v + (flaw == 8 ? 2 : 1));
    if (flaw == 10)
        effect(ram, rec);
}

static u32 hoff(long long p) {
    return (u32)((const u8 *)(intptr_t)p - ps1ram);
}

static long long gen(int kind, long long a, long long b, long long c) {
    (void)c;
    if (kind == FTG_F9C4) {
        ncalls++;
        call_rec = hoff(a);
        call_key = b == 0 ? 0 : (long long)hoff(b);
        effect(ps1ram, REC);
    }
    return 0;
}

static int sf_run(const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    static u8 alt[PS1_RAM_SIZE];

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(exp_ram, ps1ram, PS1_RAM_SIZE);
    model(exp_ram, REC, 0);
    ncalls = 0;
    ft_gen_hook = gen;
    st18__func_80100AE8((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
    if (ncalls != 1 || call_rec != REC || call_key != 0) {
        fprintf(stderr, "st18 func_80100AE8(%s): callee calls %u, rec %llX, key %llX\n", what, ncalls, call_rec, call_key);
        ok = 0;
    }
    if (memcmp(exp_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (exp_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st18 func_80100AE8(%s): first difference at %X: got %02X, model %02X\n", what, k, ps1ram[k], exp_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st18 func_80100AE8(%s): the scratchpad changed\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, pat_ram, PS1_RAM_SIZE);
            model(alt, REC, f);
            if (memcmp(alt, exp_ram, PS1_RAM_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

/* the literal rows: no effect (eff_val = the noise's own bytes are not used: the effect writes 0x5A), f08 as given */
static int lit_row(u8 f08) {
    static u8 want[PS1_RAM_SIZE];
    u32 i;
    int ok = 1;

    eff_f08 = f08;
    eff_val = 0x5A;
    memcpy(want, pat_ram, PS1_RAM_SIZE);
    /* the effect, by hand */
    want[REC + 0xE] = 0x5A;
    want[REC + 0xF] = 0x5A;
    for (i = 0; i < 8; i++)
        want[REC + 0x158 + i] = 0x5A;
    /* the stores, by hand */
    want[REC + 0x158] = 0x00, want[REC + 0x159] = 0x02, want[REC + 0x15A] = 0x00, want[REC + 0x15B] = 0x02;
    want[REC + 0x15C] = 0x00, want[REC + 0x15D] = 0x02, want[REC + 0x15E] = 0x00, want[REC + 0x15F] = 0x00;
    for (i = 0; i < 24; i++) {
        want[REC + 0x186 + i * 8] = 0x10;
        want[REC + 0x187 + i * 8] = 0x42;
    }
    want[O_CUR0] = 0xC8, want[O_CUR0 + 1] = 0x23, want[O_CUR0 + 2] = 0x10, want[O_CUR0 + 3] = 0x80;
    want[O_CUR1] = 0x18, want[O_CUR1 + 1] = 0x24, want[O_CUR1 + 2] = 0x10, want[O_CUR1 + 3] = 0x80;
    want[REC + 0xE] = 0;
    want[REC + 0xF] = 0;
    want[REC + 8] = (u8)(f08 + 1);
    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    ncalls = 0;
    ft_gen_hook = gen;
    st18__func_80100AE8((StgRec *)(ps1ram + REC));
    ft_gen_hook = NULL;
    if (memcmp(want, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (want[k] != ps1ram[k]) {
                fprintf(stderr, "st18 func_80100AE8 literal row f08 %02X: first difference at %X: got %02X, want %02X\n", f08, k, ps1ram[k], want[k]);
                break;
            }
        ok = 0;
    }
    return ok;
}

void functest_st18_func_80100AE8(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x2B7E1516u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    FT_CHECK(lit_row(0x00));
    FT_CHECK(lit_row(0x7F));
    FT_CHECK(lit_row(0xFF)); /* the byte wraps to 0 */
    for (i = 0; i < NCASE; i++) {
        char name[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        eff_f08 = (u8)NEXT();
        eff_val = (u8)NEXT();
        for (k = 0; k < 0x600; k++)
            pat_ram[REC + k] = (u8)NEXT();
        if (NEXT() % 8u == 0)
            eff_f08 = 0xFF;
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st18 func_80100AE8: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
