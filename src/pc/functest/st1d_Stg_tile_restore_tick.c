/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the fixture, record offsets and values derived by hand from the asm. */
/* Equivalence test of `Stg_tile_restore_tick` of the st1d overlay (src/ovl/st1d/text_801108AC.c; the C symbol of the PC build is st1d__Stg_tile_restore_tick): the tick of an object that
 * Stg_spawn_pass_nodes made (class 0x35). The asm (Stg_tile_restore_tick.s of the matching build's split, 184 bytes), step by step, R the record (a0):
 *   - the words at R + 0x18, + 0x20, + 0x28 = 0x1000 and the words at + 0x1C, + 0x24 = 0 (a 3x3 matrix of halfwords: the identity with the first halfword and its neighbour);
 *   - a0 = lb R[0xC] << 10; the halfword at R + 0x18 = lbu R[0xB] << 8 (stored in the delay slot of the call, so before it); RotMatrixY(a0, R + 0x18) (a real library routine: it multiplies the
 *     matrix by the turn, so the halfword written above is the m00 it turns);
 *   - R[0xB] = lbu R[0xB] - 1; when that byte is 0: Sound_key_off_voice(0x10) (the sound stub, run for real), R[8] += 1, R[0] &= 0xFD, and the word at D_8015C008 + 12 * (lw R[0x44]) = lw R[0x30]
 *     (the tile record's node word: the retargeted node put back).
 * Nothing else is written but the stack.
 *
 * Expectations. (1) The literal rows `lits`: records with the expected fields written as numbers. (2) `model()`: the asm above on a register copy over the same image, then the C on the same
 * image: the two final 2 MiB images and scratchpads must be equal. (3) Model-only controls (each flaw must differ from the asm model on at least three cases). The hand mutants of the C
 * that this test fails are listed in the report of m7-sweep74-r1. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "snd.h"
#include "ovl/stgrec.h"
#include "psyq/libgte.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void st1d__Stg_tile_restore_tick(StgRec *obj);
void Sound_key_off_voice(s16 voice);

#define O_REC 0x0016D000u /* the record (0x50 bytes) */
#define O_IDX8 0x0015C008u /* D_8015C008: the node words of the 12-byte tile records */
#define NCASE 400

static u32 af0_rd8(u32 off) { return ps1ram[off]; }
static u32 af0_rd32(u32 off) { u32 v; memcpy(&v, ps1ram + off, 4); return v; }
static void af0_wr8(u32 off, u32 v) { ps1ram[off] = (u8)v; }
static void af0_wr16(u32 off, u32 v) { ps1ram[off] = (u8)v; ps1ram[off + 1] = (u8)(v >> 8); }
static void af0_wr32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }

static u8 *snap, *img_c, *img_m;
static u8 snap_scr[PS1_SCRATCH_SIZE], scr_c[PS1_SCRATCH_SIZE], scr_m[PS1_SCRATCH_SIZE];
static u8 pat_ram[PS1_RAM_SIZE];

/* the flaws of the model-only controls (flaw 0 is the asm) */
enum {
    F_NONE,
    F_FIRE1,     /* fires when the new byte is 1 (not 0) */
    F_SHNEW,     /* the halfword takes the decremented byte */
    F_MASKFE,    /* f00 &= 0xFE */
    F_STATE2,    /* f08 += 2 */
    F_STRIDE8,   /* the tile record stride 8 */
    F_ANGLE9,    /* the turn << 9 */
    F_ANGLEU,    /* the turn read unsigned */
    F_SRC2C,     /* the node put back is f2C */
    F_KEEP1C,    /* the word at + 0x1C left alone */
    F_NODELAY,   /* the byte not decremented */
    F_NLAST
};
#define NFLAW (F_NLAST - 1)

/* the asm on a register copy over the image */
static void af0_model(unsigned flaw) {
    u32 r = O_REC;
    s32 a0;
    u32 v0;

    af0_wr32(r + 0x18, 0x1000);
    af0_wr32(r + 0x20, 0x1000);
    af0_wr32(r + 0x28, 0x1000);
    if (flaw != F_KEEP1C)
        af0_wr32(r + 0x1C, 0);
    af0_wr32(r + 0x24, 0);
    a0 = (flaw == F_ANGLEU) ? (s32)af0_rd8(r + 0xC) : (s32)(s8)af0_rd8(r + 0xC);
    v0 = af0_rd8(r + 0xB);
    af0_wr16(r + 0x18, v0 << 8);
    RotMatrixY((s32)((u32)a0 << (flaw == F_ANGLE9 ? 9 : 10)), (MATRIX *)(ps1ram + r + 0x18));
    v0 = af0_rd8(r + 0xB);
    if (flaw != F_NODELAY)
        v0 = v0 - 1;
    af0_wr8(r + 0xB, v0);
    if (flaw == F_SHNEW)
        af0_wr16(r + 0x18, (af0_rd8(r + 0xB) << 8));
    if (flaw == F_FIRE1 ? ((v0 & 0xFF) == 1) : ((v0 & 0xFF) == 0)) {
        u32 cell = af0_rd32(r + 0x44);

        Sound_key_off_voice(0x10);
        af0_wr8(r + 8, af0_rd8(r + 8) + (flaw == F_STATE2 ? 2 : 1));
        af0_wr8(r + 0, af0_rd8(r + 0) & (flaw == F_MASKFE ? 0xFE : 0xFD));
        af0_wr32(O_IDX8 + cell * (flaw == F_STRIDE8 ? 8 : 12), af0_rd32(r + (flaw == F_SRC2C ? 0x2C : 0x30)));
    }
}

static int af0_same_run(const char *what, unsigned seen[NFLAW + 1]) {
    int ok = 1;
    unsigned f;
    PcSndRecord kc, km;

    memcpy(snap, ps1ram, PS1_RAM_SIZE);
    memcpy(snap_scr, g_scratch, PS1_SCRATCH_SIZE);
    pc_snd_reset();
    st1d__Stg_tile_restore_tick((StgRec *)(ps1ram + O_REC));
    kc = *pc_snd_record(PC_SND_SsUtKeyOffV);
    memcpy(img_c, ps1ram, PS1_RAM_SIZE);
    memcpy(scr_c, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    pc_snd_reset();
    af0_model(F_NONE);
    km = *pc_snd_record(PC_SND_SsUtKeyOffV);
    memcpy(img_m, ps1ram, PS1_RAM_SIZE);
    memcpy(scr_m, g_scratch, PS1_SCRATCH_SIZE);
    if (kc.calls != km.calls || (km.calls != 0 && kc.arg[0] != km.arg[0])) {
        fprintf(stderr, "st1d Stg_tile_restore_tick (%s): the sound calls differ (C %u calls, voice %d; asm %u calls, voice %d)\n", what, kc.calls, kc.arg[0], km.calls, km.arg[0]);
        ok = 0;
    }
    if (memcmp(img_c, img_m, PS1_RAM_SIZE) != 0 || memcmp(scr_c, scr_m, PS1_SCRATCH_SIZE) != 0) {
        u32 k;

        for (k = 0; k < PS1_RAM_SIZE; k++)
            if (img_c[k] != img_m[k])
                break;
        fprintf(stderr, "st1d Stg_tile_restore_tick (%s): the C and the asm model differ (first image byte 0x%X)\n", what, (unsigned)k);
        ok = 0;
    }
    for (f = 1; f <= NFLAW; f++) {
        memcpy(ps1ram, snap, PS1_RAM_SIZE);
        memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
        af0_model(f);
        if (memcmp(ps1ram, img_m, PS1_RAM_SIZE) != 0 || memcmp(g_scratch, scr_m, PS1_SCRATCH_SIZE) != 0)
            seen[f]++;
    }
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    memcpy(g_scratch, snap_scr, PS1_SCRATCH_SIZE);
    return ok;
}

static unsigned long long rng_s;
static u32 af0_rnd(void) {
    rng_s = rng_s * 6364136223846793005ull + 1442695040888963407ull;
    return (u32)(rng_s >> 33);
}

/* a seeded case: the whole image patterned (so every byte of the record and the tile table is a known random value), the byte +0xB mostly small so that the countdown ends often,
 * the cell index up to 1,000 */
static void af0_gen(u32 seed) {
    u32 k;

    rng_s = seed;
    for (k = 0; k < PS1_RAM_SIZE; k++)
        ps1ram[k] = (u8)(pat_ram[k] ^ (u8)seed);
    for (k = 0; k < 0x50; k++)
        ps1ram[O_REC + k] = (u8)af0_rnd();
    switch (af0_rnd() % 4) {
    case 0: af0_wr8(O_REC + 0xB, 1); break;
    case 1: af0_wr8(O_REC + 0xB, af0_rnd() % 4); break;
    default: break;
    }
    af0_wr32(O_REC + 0x44, af0_rnd() % 1000);
    if (af0_rnd() % 3 == 0)
        af0_wr8(O_REC + 0xC, 0x80 | (af0_rnd() % 0x80)); /* a negative turn */
    for (k = 0; k < 6; k++)
        ps1ram[O_REC + 0x50 + k] = (u8)af0_rnd();
}

/* the rows: a record that fires, written as numbers */
static int lits(void) {
    int ok = 1;
    u32 k;
    MATRIX ref;
    s16 *rw = (s16 *)&ref;

    memcpy(snap, ps1ram, PS1_RAM_SIZE);
    for (k = 0; k < 0x50; k++)
        ps1ram[O_REC + k] = (u8)(0xA0 + k);
    af0_wr8(O_REC + 0, 0xFF);
    af0_wr8(O_REC + 8, 3);
    af0_wr8(O_REC + 0xB, 1);
    af0_wr8(O_REC + 0xC, 0x0C);
    af0_wr32(O_REC + 0x30, (PS1_KSEG0_BASE + 0x00123456u));
    af0_wr32(O_REC + 0x44, 2);
    af0_wr32(O_IDX8 + 24, 0);
    pc_snd_reset();
    st1d__Stg_tile_restore_tick((StgRec *)(ps1ram + O_REC));
    if (pc_snd_record(PC_SND_SsUtKeyOffV)->calls != 1 || pc_snd_record(PC_SND_SsUtKeyOffV)->arg[0] != 0x10) {
        fprintf(stderr, "st1d Stg_tile_restore_tick: literal (fires): the sound 0x10 is not played once\n");
        ok = 0;
    }
    if (af0_rd8(O_REC + 0xB) != 0 || af0_rd8(O_REC + 8) != 4 || af0_rd8(O_REC + 0) != 0xFD || af0_rd32(O_IDX8 + 24) != (PS1_KSEG0_BASE + 0x00123456u)) {
        fprintf(stderr, "st1d Stg_tile_restore_tick: literal (fires): +B %02X +8 %02X +0 %02X node word %08X\n", af0_rd8(O_REC + 0xB), af0_rd8(O_REC + 8), af0_rd8(O_REC + 0), af0_rd32(O_IDX8 + 24));
        ok = 0;
    }
    memset(&ref, 0, sizeof ref);
    rw[0] = 0x1000;
    rw[4] = 0x1000;
    rw[8] = 0x1000;
    rw[0] = (s16)(1 << 8);
    RotMatrixY((s32)(0x0Cu << 10), &ref);
    if (memcmp(&ref, ps1ram + O_REC + 0x18, 18) != 0) {
        fprintf(stderr, "st1d Stg_tile_restore_tick: literal (fires): the matrix is not the identity with m00 = 0x100 turned by 0xC * 0x400\n");
        ok = 0;
    }
    /* byte +B = 3: counts down to 2, nothing else but the matrix changes */
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    for (k = 0; k < 0x50; k++)
        ps1ram[O_REC + k] = (u8)(0xA0 + k);
    af0_wr8(O_REC + 0xB, 3);
    af0_wr32(O_REC + 0x44, 2);
    af0_wr32(O_IDX8 + 24, 0);
    pc_snd_reset();
    st1d__Stg_tile_restore_tick((StgRec *)(ps1ram + O_REC));
    if (pc_snd_record(PC_SND_SsUtKeyOffV)->calls != 0) {
        fprintf(stderr, "st1d Stg_tile_restore_tick: literal (counts): a sound is played\n");
        ok = 0;
    }
    if (af0_rd8(O_REC + 0xB) != 2 || af0_rd8(O_REC + 8) != 0xA8 || af0_rd8(O_REC + 0) != 0xA0 || af0_rd32(O_IDX8 + 24) != 0) {
        fprintf(stderr, "st1d Stg_tile_restore_tick: literal (counts): +B %02X +8 %02X +0 %02X\n", af0_rd8(O_REC + 0xB), af0_rd8(O_REC + 8), af0_rd8(O_REC + 0));
        ok = 0;
    }
    /* byte +B = 0: wraps to 0xFF, nothing fires */
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    for (k = 0; k < 0x50; k++)
        ps1ram[O_REC + k] = (u8)(0xA0 + k);
    af0_wr8(O_REC + 0xB, 0);
    af0_wr32(O_REC + 0x44, 2);
    st1d__Stg_tile_restore_tick((StgRec *)(ps1ram + O_REC));
    if (af0_rd8(O_REC + 0xB) != 0xFF || af0_rd8(O_REC + 8) != 0xA8 || af0_rd8(O_REC + 0) != 0xA0) {
        fprintf(stderr, "st1d Stg_tile_restore_tick: literal (wraps): +B %02X +8 %02X +0 %02X\n", af0_rd8(O_REC + 0xB), af0_rd8(O_REC + 8), af0_rd8(O_REC + 0));
        ok = 0;
    }
    memcpy(ps1ram, snap, PS1_RAM_SIZE);
    return ok;
}

void functest_st1d_Stg_tile_restore_tick(void) {
    u8 *old_ram = malloc(PS1_RAM_SIZE);
    u8 old_scr[PS1_SCRATCH_SIZE];
    unsigned i, f, seen[NFLAW + 1] = {0};
    u32 k;
    char what[32];

    FT_CHECK(old_ram != NULL);
    snap = malloc(PS1_RAM_SIZE);
    img_c = malloc(PS1_RAM_SIZE);
    img_m = malloc(PS1_RAM_SIZE);
    FT_CHECK(snap != NULL && img_c != NULL && img_m != NULL);
    memcpy(old_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(old_scr, g_scratch, PS1_SCRATCH_SIZE);
    for (k = 0; k < PS1_RAM_SIZE; k++)
        pat_ram[k] = (u8)((k * 131u + 7u) >> 3);
    FT_CHECK(lits());
    for (i = 0; i < NCASE; i++) {
        af0_gen(9000u + i);
        snprintf(what, sizeof what, "case %u", i);
        FT_CHECK(af0_same_run(what, seen));
    }
    for (f = 1; f <= NFLAW; f++) {
        if (seen[f] < 3)
            fprintf(stderr, "st1d_Stg_tile_restore_tick: the model-only control %u differs from the asm on %u cases\n", f, seen[f]);
        FT_CHECK(seen[f] >= 3);
    }
    memcpy(ps1ram, old_ram, PS1_RAM_SIZE);
    memcpy(g_scratch, old_scr, PS1_SCRATCH_SIZE);
    free(old_ram);
    free(snap);
    free(img_c);
    free(img_m);
}
