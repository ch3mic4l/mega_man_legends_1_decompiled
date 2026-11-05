/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `func_80100D84` of the st1e overlay (src/ovl/st1e/text.c; the C symbol of the PC build is st1e__func_80100D84): the asm (220 bytes), step by step:
 *   - a frame of 0x20, s0 = a0 (the record), ra saved; v0 = lw 0x10(s0); non-zero: nothing else happens.
 *   - zero: Stg_request_entry(5) [plain C of the same file: D_800C356C = 0xFF (byte), D_800C356E = 0x1E, D_800C356F = 5, the halfwords D_800C3560, 3562, 3564 and 356A = 0, the byte 356D = 0, D_800C3571 and
 *     D_800C3570 = 0xFF]. Then, for the pointers at 0x2C, 0x28 and 0x30 in this order: byte = byte & 0xFD.
 *   - a0 = lw 0x24(s0), the second record: byte 9 = 3; halfwords at 0x15C, 0x15A and 0x158 = 0x20; word 0x1C = 0xFED40000; word 0x20 = 0xFE700000; byte 0xA = 0; word 0x24 = 0; halfword 0x56 = 0xDAC;
 *     byte 0 = byte 0 | 2. Then three dead halfword stores into the frame (the original source's local position), which nothing reads.
 *
 * Expectations. (1) `lits`: literal rows written by hand (gate value, whether the three byte pointers share a byte). (2) `model()`: the asm on a copy of ps1ram; the whole of ps1ram and the scratchpad
 * of the C's run must equal the model's. Model-only controls (each must differ from the asm model on at least three cases): the byte at f2C / f28 / f30 not cleared, the mask 0xFB, byte 9 = 2,
 * halfword 0x15C = 0x30, the halfword 0x15A / 0x158 not stored, word 0x1C or 0x20 off by one bit, state not cleared, word 0x24 not cleared, halfword 0x56 = 0xDAB, byte 0 | 1, the call with 4,
 * the gate inverted, the call's stores dropped. */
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
void st1e__func_80100D84(StgRec *arg0);

#define O_ARG 0x001F0000u  /* the record passed in */
#define O_REC 0x001F2000u  /* the second record (f24) */
#define O_B1 0x001F4000u   /* the byte behind f2C */
#define O_B2 0x001F4010u   /* behind f28 */
#define O_B3 0x001F4020u   /* behind f30 */
#define O_C3560 0x000C3560u
#define O_C3562 0x000C3562u
#define O_C3564 0x000C3564u
#define O_C356A 0x000C356Au
#define O_C356C 0x000C356Cu
#define O_C356D 0x000C356Du
#define O_C356E 0x000C356Eu
#define O_C356F 0x000C356Fu
#define O_C3570 0x000C3570u
#define O_C3571 0x000C3571u

static u8 keep_ram[PS1_RAM_SIZE], pat_ram[PS1_RAM_SIZE], model_ram[PS1_RAM_SIZE];
static u8 keep_scr[PS1_SCRATCH_SIZE];

static void w16(u8 *ram, u32 o, u16 v) {
    ram[o] = (u8)v;
    ram[o + 1] = (u8)(v >> 8);
}

static void w32(u8 *ram, u32 o, u32 v) {
    w16(ram, o, (u16)v);
    w16(ram, o + 2, (u16)(v >> 16));
}

static u32 r32(const u8 *ram, u32 o) {
    return (u32)ram[o] | (u32)ram[o + 1] << 8 | (u32)ram[o + 2] << 16 | (u32)ram[o + 3] << 24;
}

/* the asm on a ram copy; flaw 0 is the asm, 1.. the model-only controls */
static void model(u8 *ram, unsigned flaw) {
    u32 gate = r32(ram, O_ARG + 0x10);
    u32 p2c = r32(ram, O_ARG + 0x2C) & 0x1FFFFFu, p28 = r32(ram, O_ARG + 0x28) & 0x1FFFFFu;
    u32 p30 = r32(ram, O_ARG + 0x30) & 0x1FFFFFu, rec = r32(ram, O_ARG + 0x24) & 0x1FFFFFu;
    u8 mask = flaw == 4 ? 0xFBu : 0xFDu;

    if (flaw == 12 ? gate == 0 : gate != 0)
        return;
    if (flaw != 16) {
        ram[O_C356C] = 0xFF;
        ram[O_C356E] = 0x1E;
        ram[O_C356F] = flaw == 15 ? 4 : 5;
        w16(ram, O_C3560, 0);
        w16(ram, O_C3562, 0);
        w16(ram, O_C3564, 0);
        w16(ram, O_C356A, 0);
        ram[O_C356D] = 0;
        ram[O_C3571] = 0xFF;
        ram[O_C3570] = 0xFF;
    }
    if (flaw != 1)
        ram[p2c] &= mask;
    if (flaw != 2)
        ram[p28] &= mask;
    if (flaw != 3)
        ram[p30] &= mask;
    ram[rec + 9] = flaw == 5 ? 2 : 3;
    w16(ram, rec + 0x15C, flaw == 6 ? 0x30 : 0x20);
    if (flaw != 7)
        w16(ram, rec + 0x15A, 0x20);
    if (flaw != 8)
        w16(ram, rec + 0x158, 0x20);
    w32(ram, rec + 0x1C, flaw == 9 ? 0xFED40001u : 0xFED40000u);
    w32(ram, rec + 0x20, flaw == 10 ? 0xFE700001u : 0xFE700000u);
    if (flaw != 11)
        ram[rec + 0xA] = 0;
    if (flaw != 13)
        w32(ram, rec + 0x24, 0);
    w16(ram, rec + 0x56, flaw == 14 ? 0xDAB : 0xDAC);
    ram[rec] |= flaw == 17 ? 1 : 2;
}

#define NFLAW 17

typedef struct {
    u32 gate;
    int shared; /* 1: f28 and f2C point at the same byte */
} Lit;

/* written by hand */
static const Lit lits[] = {
    {0, 0}, {0, 1}, {1, 0}, {1u << 31, 0}, {0xFFFFFFFFu, 1}, {0x100, 0},
};

static int sf_run(const char *what, u32 gate, int shared, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    w32(ps1ram, O_ARG + 0x10, gate);
    w32(ps1ram, O_ARG + 0x2C, PS1_KSEG0_BASE | O_B1);
    w32(ps1ram, O_ARG + 0x28, PS1_KSEG0_BASE | (shared ? O_B1 : O_B2));
    w32(ps1ram, O_ARG + 0x30, PS1_KSEG0_BASE | O_B3);
    w32(ps1ram, O_ARG + 0x24, PS1_KSEG0_BASE | O_REC);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(model_ram, ps1ram, PS1_RAM_SIZE);
    model(model_ram, 0);
    st1e__func_80100D84((StgRec *)(ps1ram + O_ARG));
    if (memcmp(model_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (model_ram[k] != ps1ram[k]) {
                fprintf(stderr, "st1e func_80100D84(%s) gate %08X: ram[%06X] got %02X, model %02X\n", what, gate, k, ps1ram[k], model_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "st1e func_80100D84(%s): a scratchpad store\n", what);
        ok = 0;
    }
    if (seen)
        for (f = 1; f <= NFLAW; f++) {
            memcpy(model_ram, keep_ram, PS1_RAM_SIZE);
            model(model_ram, f);
            {
                static u8 asmram[PS1_RAM_SIZE];

                memcpy(asmram, keep_ram, PS1_RAM_SIZE);
                model(asmram, 0);
                if (memcmp(asmram, model_ram, PS1_RAM_SIZE) != 0)
                    seen[f]++;
            }
        }
    return ok;
}

void functest_st1e_func_80100D84(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x2B6D1F47u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)NEXT();
    for (i = 0; i < sizeof lits / sizeof lits[0]; i++) {
        char name[32];

        snprintf(name, sizeof name, "row %u", i);
        FT_CHECK(sf_run(name, lits[i].gate, lits[i].shared, NULL));
    }
    for (i = 0; i < 400; i++) {
        char name[32];
        u32 gate = NEXT() % 3u == 0 ? NEXT() : 0;
        int shared = NEXT() % 4u == 0;

        /* a fresh pattern for the bytes the function touches: both values of every bit */
        for (k = 0; k < 0x40; k++) {
            pat_ram[O_B1 + k] = (u8)NEXT();
            pat_ram[O_REC + k] = (u8)NEXT();
        }
        snprintf(name, sizeof name, "random %u", i);
        FT_CHECK(sf_run(name, gate, shared, seen));
    }
#undef NEXT
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1e func_80100D84: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}
