/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values read by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stg_switch_linked_records(h)` of the st16 overlay (src/ovl/st16/flight_scene_cues.c; the C symbol of the PC build is st16__Stg_switch_linked_records): a state handler that closes a pair of records.
 * The asm (168 bytes), in order:
 *   - the gate: word h+0x10 != 0 skips everything (the whole word, not its low byte);
 *   - Stg_request_0A(2), a C callee run for real (it stores D_800C356C = -1, Stage_request_stage = 0xA, Stage_request_entry = 2, the halfwords D_800C3560, 3562, 3564 and 356A = 0,
 *     D_800C356D = 0 and D_800C3570 = D_800C3571 = 0xFF);
 *   - the record at word h+0x24 (A): byte +9 = 2, byte +0xA = 0, byte +0 |= 3;
 *   - the record at word h+0x28 (B), then the one at word h+0x2C (C): byte +0 &= 0xFD (each read after the stores before it, so aliased pointers show);
 *   - the player's byte Player_work &= 0xFE.
 * The expectation is `model()`, the asm in its order, on a copy of the whole of ps1ram; the C's whole image must equal it, and the scratchpad must be unchanged. Independent of the model:
 * `lit_row`, the stores as numbers. Flawed models (the gate on the low byte only, no gate, +9 = 1, +0xA kept, byte +0 = 3 instead of |= 3, B masked 0xFE, C skipped, player masked 0xFD,
 * player kept, the callee argument 1, B's step taken from A's pointer, B and C before A) run on the same cases and each must differ from the asm model on at least three cases. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ovl/stgrec.h"
void st16__Stg_switch_linked_records(StgStepHdl *h);

#define HREC 0x001F0000u
#define RA 0x001F1000u
#define RB 0x001F1100u
#define RC 0x001F1200u
#define O_PL 0x000B51B0u /* Player_work */
#define G 0x000C3560u    /* D_800C3560 .. D_800C3571 */
#define NFLAW 12
#define NCASE 2000

static u8 pat_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *ram, u32 off) {
    return (u32)ram[off] | ((u32)ram[off + 1] << 8) | ((u32)ram[off + 2] << 16) | ((u32)ram[off + 3] << 24);
}

static void wr32(u8 *ram, u32 off, u32 v) {
    ram[off] = (u8)v;
    ram[off + 1] = (u8)(v >> 8);
    ram[off + 2] = (u8)(v >> 16);
    ram[off + 3] = (u8)(v >> 24);
}

/* Stg_request_0A(arg) */
static void callee(u8 *ram, u8 arg) {
    ram[G + 0xC] = 0xFF;
    ram[G + 0xE] = 0x0A;
    ram[G + 0xF] = arg;
    ram[G + 0x4] = ram[G + 0x5] = 0;
    ram[G + 0x2] = ram[G + 0x3] = 0;
    ram[G + 0x0] = ram[G + 0x1] = 0;
    ram[G + 0xA] = ram[G + 0xB] = 0;
    ram[G + 0xD] = 0;
    ram[G + 0x11] = 0xFF;
    ram[G + 0x10] = 0xFF;
}

/* the asm on a copy of the image; flaw 0 is the asm */
static void model(u8 *ram, unsigned flaw) {
    u32 pa = rd32(ram, HREC + 0x24) & 0x1FFFFFu;
    u32 pb = rd32(ram, HREC + 0x28) & 0x1FFFFFu;
    u32 pc = rd32(ram, HREC + 0x2C) & 0x1FFFFFu;
    u32 gate = flaw == 1 ? (u32)ram[HREC + 0x10] : rd32(ram, HREC + 0x10);

    if (flaw == 2)
        gate = 0;
    if (gate != 0)
        return;
    if (flaw == 12) {
        ram[pb] &= 0xFD;
        ram[pc] &= 0xFD;
    }
    callee(ram, flaw == 10 ? 1 : 2);
    ram[pa + 9] = flaw == 3 ? 1 : 2;
    if (flaw != 4)
        ram[pa + 0xA] = 0;
    ram[pa] = flaw == 5 ? 3 : (u8)(ram[pa] | 3);
    if (flaw == 11)
        pb = pa;
    if (flaw != 12) {
        ram[pb] &= flaw == 6 ? 0xFE : 0xFD;
        if (flaw != 7)
            ram[pc] &= 0xFD;
    }
    if (flaw != 9)
        ram[O_PL] &= flaw == 8 ? 0xFD : 0xFE;
}

static int sf_run(const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    static u8 alt[PS1_RAM_SIZE];

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(exp_ram, ps1ram, PS1_RAM_SIZE);
    model(exp_ram, 0);
    st16__Stg_switch_linked_records((StgStepHdl *)(ps1ram + HREC));
    if (memcmp(exp_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (exp_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st16 Stg_switch_linked_records(%s): first difference at %X: got %02X, model %02X\n", what, k, ps1ram[k], exp_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st16 Stg_switch_linked_records(%s): the scratchpad changed\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(alt, pat_ram, PS1_RAM_SIZE);
            model(alt, f);
            if (memcmp(alt, exp_ram, PS1_RAM_SIZE) != 0)
                seen[f]++;
        }
    return ok;
}

/* the literal rows: three separate records, gate word f10 as given, f00 bytes as given */
static int lit_row(u32 f10, u8 a0, u8 b0, u8 c0, u8 pl) {
    static u8 want[PS1_RAM_SIZE];
    int ok = 1;

    memcpy(want, pat_ram, PS1_RAM_SIZE);
    wr32(want, HREC + 0x10, f10);
    wr32(want, HREC + 0x24, PS1_KSEG0_BASE | RA);
    wr32(want, HREC + 0x28, PS1_KSEG0_BASE | RB);
    wr32(want, HREC + 0x2C, PS1_KSEG0_BASE | RC);
    want[RA] = a0, want[RB] = b0, want[RC] = c0, want[O_PL] = pl;
    memcpy(ps1ram, want, PS1_RAM_SIZE);
    if (f10 == 0) {
        /* the stores, by hand */
        want[RA + 9] = 2, want[RA + 0xA] = 0, want[RA] = (u8)(a0 | 0x03);
        want[RB] = (u8)(b0 & 0xFD), want[RC] = (u8)(c0 & 0xFD), want[O_PL] = (u8)(pl & 0xFE);
        want[0xC356C] = 0xFF, want[0xC356D] = 0, want[0xC356E] = 0x0A, want[0xC356F] = 2;
        want[0xC3560] = want[0xC3561] = want[0xC3562] = want[0xC3563] = want[0xC3564] = want[0xC3565] = 0;
        want[0xC356A] = want[0xC356B] = 0;
        want[0xC3570] = want[0xC3571] = 0xFF;
    }
    st16__Stg_switch_linked_records((StgStepHdl *)(ps1ram + HREC));
    if (memcmp(want, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (want[k] != ps1ram[k]) {
                fprintf(stderr, "st16 Stg_switch_linked_records literal row f10 %X: first difference at %X: got %02X, want %02X\n", f10, k, ps1ram[k], want[k]);
                break;
            }
        ok = 0;
    }
    return ok;
}

void functest_st16_Stg_switch_linked_records(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x3243F6A8u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    FT_CHECK(lit_row(0, 0x00, 0xFF, 0x0F, 0xFF));
    FT_CHECK(lit_row(0, 0xFF, 0x02, 0xF2, 0x01));
    FT_CHECK(lit_row(0, 0x5C, 0xA3, 0x00, 0x00));
    FT_CHECK(lit_row(1, 0x00, 0xFF, 0x0F, 0xFF));
    FT_CHECK(lit_row(0x100, 0x00, 0xFF, 0x0F, 0xFF)); /* the low byte is 0, the word is not: the gate holds */
    FT_CHECK(lit_row(1u << 31, 0x10, 0x20, 0x30, 0x40));
    for (i = 0; i < NCASE; i++) {
        char name[32];
        u32 ra = RA, rb = RB, rc = RC, sel;

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        for (k = 0; k < 0x1400; k++)
            pat_ram[HREC + k] = (u8)NEXT();
        for (k = 0; k < 0x20; k++)
            pat_ram[G + k - 0x10] = (u8)NEXT();
        pat_ram[O_PL] = (u8)NEXT();
        sel = NEXT() % 8u;
        if (sel == 0)
            rb = ra;
        else if (sel == 1)
            rc = rb;
        else if (sel == 2)
            rc = ra;
        else if (sel == 3)
            ra = rb = rc;
        wr32(pat_ram, HREC + 0x24, PS1_KSEG0_BASE | ra);
        wr32(pat_ram, HREC + 0x28, PS1_KSEG0_BASE | rb);
        wr32(pat_ram, HREC + 0x2C, PS1_KSEG0_BASE | rc);
        sel = NEXT() % 8u;
        if (sel < 5)
            wr32(pat_ram, HREC + 0x10, 0);
        else if (sel == 5)
            wr32(pat_ram, HREC + 0x10, (u32)(NEXT() | 1u) << 8 & ~0xFFu); /* low byte 0, word not */
#undef NEXT
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st16 Stg_switch_linked_records: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
