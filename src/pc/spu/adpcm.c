/* The SPU-ADPCM decoder (docs/pc-port/software-spu-d9.md, "Software SPU (D9)"), from psx-spx alone: "SPU ADPCM Samples" (the 16-byte block,
 * the flag bits; "Shift/Filter (reportedly same as for CD-XA)") and "CDROM XA Audio ADPCM Compression" (decode_28_nibbles,
 * "Pos/neg Tables", the reserved shifts "13..15=Reserved/Same as 9"). No other implementation was read. Where psx-spx is silent
 * the choice is marked [A] and listed in the doc. */
#include "spu.h"

/* psx-spx "Pos/neg Tables": SPU-ADPCM has five filters (0..4) */
static const s32 pos_table[5] = {0, 60, 115, 98, 122};
static const s32 neg_table[5] = {0, 0, -52, -55, -60};

static s32 clamp16(s32 v) {
    return v < -0x8000 ? -0x8000 : (v > 0x7FFF ? 0x7FFF : v);
}

/* Arithmetic shift right, spelled out so the floor of a negative value is the intent and not an accident of the compiler. */
static s32 asr(s32 v, int n) {
    return v >= 0 ? (v >> n) : ~(~v >> n);
}

/* Byte 0: bits 0-3 the shift ("range"), 0..12, 13..15 acting as 9 (psx-spx, the XA header the SPU's "reportedly" matches);
 * bits 4-6 the filter, 0..4. [A] psx-spx lists only filters 0..4 and does not say what 5..7 do: here they act as filter 0. */
static void block_params(u8 header, int *range, int *filter) {
    int r = header & 0x0F;
    int f = (header >> 4) & 7;

    *range = r > 12 ? 9 : r;
    *filter = f > 4 ? 0 : f;
}

/* decode_28_nibbles for one SPU block: nibble j is byte 2 + j/2, the low nibble first ("LSBs=1st Sample, MSBs=2nd Sample");
 * `s = (t SHL 12 SAR shift) + ((old*f0 + older*f1 + 32) / 64)`, `s = MinMax(s, -8000h, +7FFFh)`, `older = old, old = s`.
 * [A] the "/64" is a floor (an arithmetic shift), as in the XA decoder (src/pc/cd/xa.c): psx-spx does not say how a negative
 * sum rounds. */
u8 pc_spu_adpcm_decode(const u8 *block, s32 *old, s32 *older, s16 *out) {
    int range, filter, j;
    s32 f0, f1;

    /* PS1-layout: the SPU-ADPCM block, byte 0 the header, byte 1 the flags, bytes 2..15 the nibbles */
    block_params(block[0], &range, &filter);
    f0 = pos_table[filter];
    f1 = neg_table[filter];
    for (j = 0; j < PC_SPU_BLOCK_SAMPLES; j++) {
        u32 nib = (block[2 + j / 2] >> ((j & 1) * 4)) & 0x0Fu;
        s32 t = nib >= 8 ? (s32)nib - 16 : (s32)nib;
        s32 s = asr(t * 4096, range) + asr(*old * f0 + *older * f1 + 32, 6);

        s = clamp16(s);
        out[j] = (s16)s;
        *older = *old;
        *old = s;
    }
    return block[1];        /* PS1-layout */
}
