/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values read by hand from the asm. */
/* Equivalence test of the FUNCTIONAL step handlers `Title_disable_scene_actors(h)` and `Title_disable_scene_actors_b(h)` of the st07 overlay (src/ovl/st07/attract_demo.c; the C symbols of the PC build are
 * st07__Title_disable_scene_actors and st07__Title_disable_scene_actors_b): two 188-byte twins that differ only in their callee (Stg_request_stage_7_entry_b and Stg_request_stage_7_entry_c, two copies of one body).
 * The asm, in order:
 *   - if the word at +0x10 is not 0: return;
 *   - callee(5), which writes the block at 0x800C3560: halfwords +0, +2, +4, +0xA = 0, byte +0xC = 0xFF, +0xD = 0, +0xE = 7, +0xF = 5, +0x10 = +0x11 = 0xFF;
 *   - the byte whose address is the word at +0x24 (read AFTER the call): &= 0xFD;
 *   - byte 0 of the title records at 0x800BBA90, 0x800BBB00, 0x800BBB70, 0x800BBBA8 and 0x800BBBE0 (a 0x38-byte stride: records 0, 2, 4, 5, 6): each &= 0xFC.
 * The callees are local C functions of the overlay, so they run for real; the model replays their effect on the block. The expectation is `model()`, the asm in its order, on a copy of the
 * whole of ps1ram; the C's whole image must equal it, and the scratchpad must not change. Independent of the model: `lit_row`, the stores as numbers.
 * Flawed models (the argument 6 or 7, the byte at f24 &= 0xFE or left alone, the title records &= 0xFE, record 6 or record 5 left alone, record 5 replaced by record 1, the block not reset,
 * the condition inverted, the byte at f24 read before the callee) run on the same cases and each must differ from the asm model on at least three cases. */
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
void st07__Title_disable_scene_actors(StgHdlRec *h);
void st07__Title_disable_scene_actors_b(StgHdlRec *h);

#define REC 0x001F0000u
#define TGT 0x001E8000u   /* the byte f24 points to (random, away from the title records and the block) */
#define BLK 0x000C3560u   /* the block the callee resets */
#define TIT 0x000BBA90u   /* title record 0 */
#define NFLAW 10
#define NCASE 3000

static u8 pat_ram[PS1_RAM_SIZE], exp_ram[PS1_RAM_SIZE], keep_scr[PS1_SCRATCH_SIZE];

static u32 rd32(const u8 *ram, u32 off) {
    return ram[off] | (u32)ram[off + 1] << 8 | (u32)ram[off + 2] << 16 | (u32)ram[off + 3] << 24;
}

static void wr32(u8 *ram, u32 off, u32 v) {
    ram[off] = (u8)v;
    ram[off + 1] = (u8)(v >> 8);
    ram[off + 2] = (u8)(v >> 16);
    ram[off + 3] = (u8)(v >> 24);
}

/* the callee's effect: the block reset with the argument arg */
static void block(u8 *ram, u8 arg) {
    ram[BLK + 0] = ram[BLK + 1] = 0;
    ram[BLK + 2] = ram[BLK + 3] = 0;
    ram[BLK + 4] = ram[BLK + 5] = 0;
    ram[BLK + 0xA] = ram[BLK + 0xB] = 0;
    ram[BLK + 0xC] = 0xFF;
    ram[BLK + 0xD] = 0;
    ram[BLK + 0xE] = 7;
    ram[BLK + 0xF] = arg;
    ram[BLK + 0x10] = 0xFF;
    ram[BLK + 0x11] = 0xFF;
}

/* the asm on a copy of the image; flaw 0 is the asm */
static void model(u8 *ram, u32 rec, unsigned flaw) {
    u32 target = rd32(ram, rec + 0x24) & 0x1FFFFFu;
    u8 f24byte = 0;
    u8 tmask = flaw == 3 ? 0xFE : 0xFC;
    u32 f10 = rd32(ram, rec + 0x10);

    if (flaw == 9)
        f24byte = ram[target];
    if ((f10 == 0) == (flaw == 8))
        return;
    if (flaw != 7)
        block(ram, flaw == 1 ? 6 : flaw == 2 ? 7 : 5);
    if (flaw != 9)
        f24byte = ram[target];
    if (flaw != 5)
        ram[target] = f24byte & (flaw == 4 ? 0xFE : 0xFD);
    ram[TIT] &= tmask;
    ram[TIT + 0x70] &= tmask;
    ram[TIT + 0xE0] &= tmask;
    ram[TIT + 0x118] &= flaw == 6 ? 0xFF : tmask;
    if (flaw != 10)
        ram[TIT + 0x150] &= tmask;
}

static int sf_run(const char *name, void (*fn)(StgHdlRec *), const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    static u8 alt[PS1_RAM_SIZE];

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    memset(g_scratch, 0x6B, PS1_SCRATCH_SIZE);
    memcpy(keep_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(exp_ram, ps1ram, PS1_RAM_SIZE);
    model(exp_ram, REC, 0);
    fn((StgHdlRec *)(ps1ram + REC));
    if (memcmp(exp_ram, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (exp_ram[k] != ps1ram[k]) {
                fprintf(stderr, "%s(%s): first difference at %X: got %02X, model %02X\n", name, what, k, ps1ram[k], exp_ram[k]);
                break;
            }
        ok = 0;
    }
    if (memcmp(keep_scr, g_scratch, PS1_SCRATCH_SIZE) != 0) {
        fprintf(stderr, "%s(%s): the scratchpad changed\n", name, what);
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

/* the literal rows: f10 as given, the byte at f24 = 0xFF, the title records' byte 0 = 0xFF; with f10 == 0 the result is written out by hand */
static int lit_row(const char *name, void (*fn)(StgHdlRec *), u32 f10) {
    static u8 want[PS1_RAM_SIZE];
    int ok = 1;

    memcpy(ps1ram, pat_ram, PS1_RAM_SIZE);
    wr32(ps1ram, REC + 0x10, f10);
    wr32(ps1ram, REC + 0x24, PS1_KSEG0_BASE | TGT);
    ps1ram[TGT] = 0xFF;
    ps1ram[TIT] = ps1ram[TIT + 0x70] = ps1ram[TIT + 0xE0] = ps1ram[TIT + 0x118] = ps1ram[TIT + 0x150] = 0xFF;
    memcpy(want, ps1ram, PS1_RAM_SIZE);
    if (f10 == 0) {
        static const u8 blk[0x12] = {0, 0, 0, 0, 0, 0, 0x5A, 0x5A, 0x5A, 0x5A, 0, 0, 0xFF, 0, 7, 5, 0xFF, 0xFF};
        u32 i;

        for (i = 0; i < 0x12; i++)
            if (i < 6 || i >= 0xA)
                want[BLK + i] = blk[i];
        want[TGT] = 0xFD;
        want[TIT] = want[TIT + 0x70] = want[TIT + 0xE0] = want[TIT + 0x118] = want[TIT + 0x150] = 0xFC;
    }
    fn((StgHdlRec *)(ps1ram + REC));
    if (memcmp(want, ps1ram, PS1_RAM_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (want[k] != ps1ram[k]) {
                fprintf(stderr, "%s literal row f10 %X: first difference at %X: got %02X, want %02X\n", name, f10, k, ps1ram[k], want[k]);
                break;
            }
        ok = 0;
    }
    return ok;
}

static void run(const char *name, void (*fn)(StgHdlRec *)) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k, s = 0x3C6EF372u;

    FT_CHECK(old_ram != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    memset(pat_ram + BLK, 0x5A, 0x12); /* the literal rows keep the untouched halfwords 0x5A (bytes +6..+9) */
    memset(pat_ram + BLK, 0x77, 6);
    memset(pat_ram + BLK + 0xA, 0x77, 8);
    FT_CHECK(lit_row(name, fn, 0));
    FT_CHECK(lit_row(name, fn, 1));
    FT_CHECK(lit_row(name, fn, 1u << 31));
    for (i = 0; i < NCASE; i++) {
        char what[32];

#define NEXT() (s = s * 1664525u + 1013904223u, s >> 8)
        for (k = 0; k < 0x80; k++)
            pat_ram[REC + k] = (u8)NEXT();
        for (k = 0; k < 0x200; k++)
            pat_ram[TIT + k] = (u8)NEXT();
        for (k = 0; k < 0x20; k++)
            pat_ram[BLK + k] = (u8)NEXT();
        pat_ram[TGT] = (u8)NEXT();
        {
            u32 sel = NEXT() % 4u, tgt = TGT;

            if (sel == 1) /* f24 points into the block the callee resets (the byte is read after the call) */
                tgt = BLK + NEXT() % 0x12u;
            else if (sel == 2) /* f24 points at the byte 0 of a title record (the masks compose) */
                tgt = TIT + 0x38u * (NEXT() % 7u);
            wr32(pat_ram, REC + 0x24, PS1_KSEG0_BASE | tgt);
        }
        if (NEXT() % 4u != 0) /* f10 == 0 in three cases out of four */
            wr32(pat_ram, REC + 0x10, 0);
#undef NEXT
        snprintf(what, sizeof what, "random %u", i);
        FT_CHECK(sf_run(name, fn, what, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "%s: the model-only control %u differs from the asm on %u cases\n", name, f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
}

void functest_st07_Title_disable_scene_actors(void) {
    run("st07 Title_disable_scene_actors", st07__Title_disable_scene_actors);
}

void functest_st07_Title_disable_scene_actors_b(void) {
    run("st07 Title_disable_scene_actors_b", st07__Title_disable_scene_actors_b);
}
