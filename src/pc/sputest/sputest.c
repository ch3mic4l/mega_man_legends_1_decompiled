/* Test of the software SPU core (`make pc-test`, `make pc-san-test`; docs/pc-port.md, "Software SPU (D9)"; D9 step S3). No
 * SDL3, no game data: every ADPCM block is built here by hand. The expected samples are hand-worked from psx-spx "SPU" (the
 * numbers are in the comments) or come from ref_decode below, a second decoder written independently of src/pc/spu/adpcm.c
 * (divisions with an explicit floor in place of shifts, its own filter table). The Gaussian table entries the voice checks name
 * are psx-spx's, quoted in hex. Prints one summary line; exit 0 if every check passed, 1 otherwise. */
#include "runtime.h"
#include "spu.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

static int n_checks, n_failed;

static void check_eq(int64_t got, int64_t want, const char *what, int line) {
    n_checks++;
    if (got != want) {
        n_failed++;
        fprintf(stderr, "sputest.c:%d: FAILED: %s = %lld, want %lld\n", line, what, (long long)got, (long long)want);
    }
}

#define EQ(got, want) check_eq((int64_t)(got), (int64_t)(want), #got, __LINE__)

/* The mask of all 24 voices, and the key-on mask bits above them (bits 24..31), which key on and key off ignore */
#define ALL_VOICES ((1u << PC_SPU_VOICES) - 1u)
#define NOT_A_VOICE (~ALL_VOICES)

/* psx-spx "4-Point Gaussian Interpolation" table entries the voice checks read (hex as psx-spx writes them) */
#define G_000 (-1)          /* entries 000h..00Fh are -0001h */
#define G_080 0x01A8
#define G_0FF 0x12C7
#define G_100 0x1307
#define G_180 0x3E4C
#define G_1FF 0x59B3

/* ---- ADPCM blocks -------------------------------------------------------------------------------------------------------- */

/* A block: header byte 0 = shift | filter << 4, byte 1 the flags, then the 28 nibbles of `nib` (low nibble first). */
static void make_block(u8 *b, int shift, int filter, u8 flags, const u8 *nib) {
    int j;

    memset(b, 0, PC_SPU_BLOCK_BYTES);
    /* PS1-layout: an SPU-ADPCM block, byte 0 the header, byte 1 the flags, bytes 2..15 the nibbles */
    b[0] = (u8)((shift & 0x0F) | (filter & 7) << 4);
    b[1] = flags;
    for (j = 0; j < PC_SPU_BLOCK_SAMPLES; j++) {
        b[2 + j / 2] |= (u8)((nib[j] & 0x0F) << ((j & 1) * 4));
    }
}

/* A block whose nibbles are all `fill` except nibble `at` (if 0 <= at < 28), which is `val`. */
static void make_block1(u8 *b, int shift, int filter, u8 flags, u8 fill, int at, u8 val) {
    u8 nib[PC_SPU_BLOCK_SAMPLES];
    int j;

    for (j = 0; j < PC_SPU_BLOCK_SAMPLES; j++) {
        nib[j] = (j == at) ? val : fill;
    }
    make_block(b, shift, filter, flags, nib);
}

/* ---- the independent reference decoder ----------------------------------------------------------------------------------- */

/* floor(a / d) for d > 0, by division (C rounds toward zero; correct the negative remainders) */
static int64_t floor_div(int64_t a, int64_t d) {
    int64_t q = a / d;

    return (a % d != 0 && a < 0) ? q - 1 : q;
}

/* psx-spx "Pos/neg Tables" as (f0, f1) pairs; filters 5..7 decode as filter 0 (the core's [A] choice, docs/pc-port.md) */
static const int ref_filters[8][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}, {0, 0}, {0, 0}, {0, 0}};

static void ref_decode(const u8 *b, int64_t *old, int64_t *older, int64_t *out) {
    /* PS1-layout: an SPU-ADPCM block, byte 0 = shift | filter << 4, bytes 2..15 the nibbles */
    int shift = b[0] & 0x0F;
    int filter = (b[0] >> 4) & 7;
    int64_t div = (int64_t)1 << (shift >= 13 ? 9 : shift);  /* psx-spx: 13..15 "Same as 9" */
    int j;

    for (j = 0; j < PC_SPU_BLOCK_SAMPLES; j++) {
        int nib = (b[2 + j / 2] >> ((j & 1) * 4)) & 0x0F;
        int64_t t = nib < 8 ? nib : nib - 16;
        int64_t s = floor_div(t * 4096, div)
                    + floor_div(*old * ref_filters[filter][0] + *older * ref_filters[filter][1] + 32, 64);

        if (s > 32767) {
            s = 32767;
        }
        if (s < -32768) {
            s = -32768;
        }
        out[j] = s;
        *older = *old;
        *old = s;
    }
}

/* ---- ADPCM: hand-worked cases -------------------------------------------------------------------------------------------- */

static u8 decode_one(const u8 *b, s32 *old, s32 *older, s16 *out) {
    return pc_spu_adpcm_decode(b, old, older, out);
}

/* Filter 0, shift 12: s = t * 4096 >> 12 = t, so nibbles 0..15 give 0..7, -8..-1; the flags byte comes back. */
static void test_adpcm_nibbles(void) {
    u8 b[16], nib[28];
    s16 out[28];
    s32 old = 0, older = 0;
    int j;

    for (j = 0; j < 28; j++) {
        nib[j] = (u8)(j & 15);
    }
    make_block(b, 12, 0, 0x06, nib);
    EQ(decode_one(b, &old, &older, out), 0x06);
    for (j = 0; j < 16; j++) {
        EQ(out[j], j < 8 ? j : j - 16);
    }
    EQ(out[27], -5);                /* sample 27: nibble 27 & 15 = 0xB, t = 11 - 16 */
}

/* Every shift with filter 0: nibble 1 (t = 1) gives 4096 >> shift, nibble 8 (t = -8) gives -32768 >> shift; shifts 13..15 act
 * as 9 (psx-spx, "13..15=Reserved/Same as 9"). Nibble 0xF (t = -1) checks the floor: -4096 >> 12 = -1, >> 9 = -8. */
static void test_adpcm_shifts(void) {
    static const s32 pos1[16] = {4096, 2048, 1024, 512, 256, 128, 64, 32, 16, 8, 4, 2, 1, 8, 8, 8};
    static const s32 neg8[16] = {-32768, -16384, -8192, -4096, -2048, -1024, -512, -256,
                                 -128, -64, -32, -16, -8, -64, -64, -64};
    static const s32 neg1[16] = {-4096, -2048, -1024, -512, -256, -128, -64, -32, -16, -8, -4, -2, -1, -8, -8, -8};
    int shift;

    for (shift = 0; shift < 16; shift++) {
        u8 b[16], nib[28];
        s16 out[28];
        s32 old = 0, older = 0;
        int j;

        for (j = 0; j < 28; j++) {
            nib[j] = (j % 3 == 0) ? 1 : ((j % 3 == 1) ? 8 : 15);
        }
        make_block(b, shift, 0, 0, nib);
        decode_one(b, &old, &older, out);
        EQ(out[0], pos1[shift]);
        EQ(out[1], neg8[shift]);
        EQ(out[2], neg1[shift]);
        EQ(out[27], pos1[shift]);
        EQ(old, out[27]);           /* the history is the last two samples */
        EQ(older, out[26]);
    }
}

/* The filters by hand, all nibbles 0 so only the prediction is left: s = floor((old*f0 + older*f1 + 32) / 64). */
static void test_adpcm_filters(void) {
    u8 b[16];
    s16 out[28];
    s32 old, older;

    make_block1(b, 12, 1, 0, 0, -1, 0);         /* filter 1 (60, 0), old = 64 */
    old = 64, older = 0;
    decode_one(b, &old, &older, out);
    EQ(out[0], 60);                 /* (64*60 + 32) / 64 = 3872 / 64 = 60.5 -> 60 */
    EQ(out[1], 56);                 /* (60*60 + 32) / 64 = 3632 / 64 = 56.75 -> 56 */
    EQ(out[2], 53);                 /* (56*60 + 32) / 64 = 3392 / 64 = 53 */
    old = -1, older = 0;            /* the floor of a negative sum: (-60 + 32) / 64 = -0.44 -> -1, and stays -1 */
    decode_one(b, &old, &older, out);
    EQ(out[0], -1);
    EQ(out[27], -1);

    make_block1(b, 12, 2, 0, 0, -1, 0);         /* filter 2 (115, -52): (100*115 - 50*52 + 32) / 64 = 8932 / 64 -> 139 */
    old = 100, older = 50;
    decode_one(b, &old, &older, out);
    EQ(out[0], 139);
    EQ(out[1], 169);                /* (139*115 - 100*52 + 32) / 64 = 10817 / 64 -> 169 */

    make_block1(b, 12, 3, 0, 0, -1, 0);         /* filter 3 (98, -55): (9800 - 2750 + 32) / 64 = 7082 / 64 -> 110 */
    old = 100, older = 50;
    decode_one(b, &old, &older, out);
    EQ(out[0], 110);

    make_block1(b, 12, 4, 0, 0, -1, 0);         /* filter 4 (122, -60): (12200 - 3000 + 32) / 64 = 9232 / 64 -> 144 */
    old = 100, older = 50;
    decode_one(b, &old, &older, out);
    EQ(out[0], 144);

    make_block1(b, 12, 5, 0, 0, -1, 0);         /* [A] filters 5..7 act as filter 0: no prediction */
    old = 100, older = 50;
    decode_one(b, &old, &older, out);
    EQ(out[0], 0);
    make_block1(b, 12, 7, 0, 0, -1, 0);
    old = 100, older = 50;
    decode_one(b, &old, &older, out);
    EQ(out[0], 0);

    /* clamping: shift 0, nibble 7 (28672) with filter 1 and old = 28672: 28672 + (28672*60 + 32) / 64 = 28672 + 26880 = 55552
     * -> 32767; and with the history held clamped, the next sample is 28672 + (32767*60 + 32) / 64 = 28672 + 30719 -> 32767. */
    make_block1(b, 0, 1, 0, 7, -1, 0);
    old = 28672, older = 0;
    decode_one(b, &old, &older, out);
    EQ(out[0], 32767);
    EQ(out[1], 32767);
    EQ(old, 32767);
    make_block1(b, 0, 1, 0, 8, -1, 0);          /* nibble 8 (-32768) with old = -32768: -32768 + (-30720 + 0) -> -32768 */
    old = -32768, older = 0;
    decode_one(b, &old, &older, out);
    EQ(out[0], -32768);
    EQ(older, -32768);
}

/* Every filter (0..7) and shift (0..15) against the reference decoder, over chains of pseudo-random blocks so the history and
 * the clamps get exercised: one check per block (all 28 samples and both history values equal). */
static void test_adpcm_reference(void) {
    u32 seed = 0x12345678u;
    int filter, shift, k;

    for (filter = 0; filter < 8; filter++) {
        for (shift = 0; shift < 16; shift++) {
            s32 old = 0, older = 0;
            int64_t rold = 0, rolder = 0;

            for (k = 0; k < 4; k++) {
                u8 b[16], nib[28];
                s16 out[28];
                int64_t ref[28];
                int j, bad = 0;

                for (j = 0; j < 28; j++) {
                    seed = seed * 1103515245u + 12345u;
                    nib[j] = (u8)(seed >> 24);
                }
                make_block(b, shift, filter, (u8)k, nib);
                EQ(decode_one(b, &old, &older, out), k);
                ref_decode(b, &rold, &rolder, ref);
                for (j = 0; j < 28; j++) {
                    bad += out[j] != ref[j];
                }
                bad += old != rold;
                bad += older != rolder;
                EQ(bad, 0);
            }
        }
    }
}

/* ---- sound RAM ----------------------------------------------------------------------------------------------------------- */

static void test_ram(void) {
    static u8 big[1152 + 64];
    u8 one[4] = {0x11, 0x22, 0x33, 0x44}, got[4];
    u32 end = PC_SPU_RAM_SIZE;
    u32 k;
    int bad;

    pc_spu_reset();
    EQ(pc_spu_write(0x1000, one, 4), 0);
    EQ(pc_spu_read(0x1000, got, 4), 0);
    EQ(memcmp(got, one, 4), 0);
    EQ(pc_spu_write(end - 1, one, 1), 0);       /* the last byte */
    EQ(pc_spu_read(end - 1, got, 1), 0);
    EQ(got[0], 0x11);

    /* out of range: refused whole, nothing copied */
    EQ(pc_spu_write(end, one, 1), -1);
    EQ(pc_spu_write(end - 1, one, 2), -1);
    EQ(pc_spu_write(UINT32_MAX, one, 2), -1);   /* addr + n would wrap past 0 */
    EQ(pc_spu_write(2, one, UINT32_MAX), -1);
    EQ(pc_spu_write(0, big, end + 1), -1);
    EQ(pc_spu_read(end, got, 1), -1);
    EQ(pc_spu_read(end - 3, got, 4), -1);
    EQ(pc_spu_read(UINT32_MAX, got, 4), -1);
    EQ(pc_spu_write(0, NULL, 0), 0);
    EQ(pc_spu_write(0, NULL, 1), -1);
    EQ(pc_spu_read(0, NULL, 1), -1);
    EQ(pc_spu_write(end, one, 0), -1);          /* an empty span at the end is still outside */
    got[0] = 0;
    EQ(pc_spu_read(end - 2, got, 1), 0);
    EQ(got[0], 0);                              /* the refused end - 1 write of two bytes left end - 2 alone */

    /* the DMA span: whole 64-byte blocks (Redux-observed, docs/pc-port.md "Acknowledged deviations"): 1,120 -> 1,152 */
    EQ(pc_spu_dma_span(0), 0);
    EQ(pc_spu_dma_span(1), 64);
    EQ(pc_spu_dma_span(64), 64);
    EQ(pc_spu_dma_span(65), 128);
    EQ(pc_spu_dma_span(1120), 1152);
    EQ(pc_spu_dma_span(end), end);
    EQ(pc_spu_dma_span(end + 1) > end, 1);
    EQ(pc_spu_dma_span(UINT32_MAX) > end, 1);
    for (k = 0; k < sizeof(big); k++) {
        big[k] = (u8)(k * 7 + 1);
    }
    pc_spu_reset();
    EQ(pc_spu_dma_write(0x2000, big, 1120, 1120), -1);      /* the source must hold the whole span */
    EQ(pc_spu_dma_write(0x2000, big, 1152, 1120), 1152);
    bad = 0;
    for (k = 0; k < 1152 + 64; k++) {
        u8 c;

        pc_spu_read(0x2000 + k, &c, 1);
        bad += c != (k < 1152 ? big[k] : 0);
    }
    EQ(bad, 0);
    EQ(pc_spu_dma_write(end - 64, big, 64, 1), 64);         /* the last block */
    EQ(pc_spu_dma_write(end - 63, big, 64, 1), -1);
    EQ(pc_spu_dma_write(end - 64, big, 128, 65), -1);
    EQ(pc_spu_dma_write(0, big, sizeof(big), end + 1), -1);
}

/* ---- voices -------------------------------------------------------------------------------------------------------------- */

static void put_block(u32 addr, const u8 *b) {
    EQ(pc_spu_write(addr, b, PC_SPU_BLOCK_BYTES), 0);
}

static void set_voice(int v, u32 start, u32 repeat, u16 pitch) {
    PcSpuVoice p;

    memset(&p, 0, sizeof(p));
    p.set = PC_SPU_SET_ALL;
    p.vol_l = p.vol_r = 0x3FFF;
    p.pitch = pitch;
    p.start = start;
    p.repeat = repeat;
    EQ(pc_spu_voice_set(v, &p), 0);
}

static s16 step0(int v) {
    int16_t out[2];

    pc_spu_voice_step(v, out);
    return out[0];
}

/* An impulse of -32768 (shift 0, nibble 8) at a block's sample 0 with pitch 1000h: the interpolation reads the table entries
 * straight off, -(g * -32768 >> 15) = g: 1 (new = the impulse, g[000h] = -1), then -g[100h] (old), -g[1FFh] (older), -g[0FFh]
 * (oldest), then 0. With the impulse at sample 27, the same four values cross into the next block (the carried history).
 * Loop flags: block A (0x1000, flags 0), B (0x1010, Loop Start, impulse at 0), C (0x1020, End+Repeat, impulse at 27),
 * D (0x1030, flags 2 alone = normal). After C the voice restarts at B (latched), sets ENDX, keeps its envelope. */
static void test_voice_loop_repeat(void) {
    u8 b[16];
    PcSpuVoiceState st;
    s16 got[4 * 28 + 8];
    int t;

    pc_spu_reset();
    make_block1(b, 0, 0, 0, 0, -1, 0);
    put_block(0x1000, b);
    make_block1(b, 0, 0, PC_SPU_FLAG_START, 0, 0, 8);
    put_block(0x1010, b);
    make_block1(b, 0, 0, PC_SPU_FLAG_END | PC_SPU_FLAG_REPEAT, 0, 27, 8);
    put_block(0x1020, b);
    make_block1(b, 0, 0, PC_SPU_FLAG_REPEAT, 0, 0, 8);
    put_block(0x1030, b);
    set_voice(3, 0x1000, 0x3000, 0x1000);
    pc_spu_key_on(1u << 3);
    st = pc_spu_voice_state(3);
    EQ(st.current, 0x1000);
    EQ(st.repeat, 0x3000);          /* A has no Loop Start: the programmed repeat address stands */
    EQ(st.phase, PC_SPU_PHASE_ATTACK);
    EQ(st.envx, 0);                 /* key on starts the envelope from zero */
    EQ(st.endx, 0);

    for (t = 0; t < 28; t++) {
        got[t] = step0(3);
    }
    st = pc_spu_voice_state(3);
    EQ(st.current, 0x1010);         /* B loaded: its Loop Start latched the repeat address */
    EQ(st.repeat, 0x1010);
    EQ(st.counter, 0);
    EQ(st.envx, PC_SPU_ENV_MAX);    /* the placeholder envelope holds the maximum */
    EQ(got[0], 0);
    EQ(got[27], 0);
    for (; t < 3 * 28 + 8; t++) {
        got[t] = step0(3);
        if (t == 3 * 28 - 1) {
            st = pc_spu_voice_state(3);
            EQ(st.current, 0x1010); /* C left: back to B */
            EQ(st.endx, 1);
            EQ(st.phase, PC_SPU_PHASE_ATTACK);
        }
    }
    /* B: the impulse at sample 0 */
    EQ(got[28], 1);
    EQ(got[29], -G_100);
    EQ(got[30], -G_1FF);
    EQ(got[31], -G_0FF);
    EQ(got[32], 0);
    EQ(got[55], 0);
    /* C: the impulse at sample 27, its history carried into the next block (B again) */
    EQ(got[2 * 28 + 26], 0);
    EQ(got[2 * 28 + 27], 1);
    /* ... and B restarted: its impulse at sample 0 one sample behind C's, so each tick holds two table entries */
    EQ(got[3 * 28 + 0], -G_100 - G_000);        /* C's as old, B's as new */
    EQ(got[3 * 28 + 1], -G_1FF - G_100);        /* older, old */
    EQ(got[3 * 28 + 2], -G_0FF - G_1FF);        /* oldest, older */
    EQ(got[3 * 28 + 3], -G_0FF);                /* B's as oldest */
    EQ(got[3 * 28 + 4], 0);
    EQ(got[3 * 28 + 7], 0);
    st = pc_spu_voice_state(3);
    EQ(st.endx, 1);                 /* ENDX stays set until the next key on */
    pc_spu_key_on(1u << 3);
    st = pc_spu_voice_state(3);
    EQ(st.endx, 0);
    EQ(st.current, 0x1000);
    EQ(st.repeat, 0x1010);          /* key on keeps the latched repeat address */

    /* flags 2 alone is a normal block: D -> 0x1040 */
    set_voice(4, 0x1030, 0x3000, 0x1000);
    pc_spu_key_on(1u << 4);
    for (t = 0; t < 28; t++) {
        step0(4);
    }
    st = pc_spu_voice_state(4);
    EQ(st.current, 0x1040);
    EQ(st.repeat, 0x3000);
    EQ(st.endx, 0);
}

/* Code 1 (Loop End, no Loop Repeat): after the block, ENDX, the jump to the repeat address, the release with the level at zero;
 * the placeholder ends the envelope on the next tick (phase OFF, out[1] zero) while the voice keeps decoding. */
static void test_voice_end_mute(void) {
    u8 b[16];
    PcSpuVoiceState st;
    int16_t out[2];
    int t;

    pc_spu_reset();
    make_block1(b, 0, 0, PC_SPU_FLAG_END, 0, 27, 8);
    put_block(0x2000, b);
    make_block1(b, 0, 0, 0, 0, -1, 0);
    put_block(0x2800, b);
    set_voice(7, 0x2000, 0x2800, 0x1000);
    pc_spu_key_on(1u << 7);
    for (t = 0; t < 27; t++) {
        pc_spu_voice_step(7, out);
    }
    pc_spu_voice_step(7, out);      /* sample 27: the impulse as new; leaving the block after it */
    EQ(out[0], 1);
    EQ(out[1], 0);                  /* 1 * 7FFFh >> 15 = 0 */
    st = pc_spu_voice_state(7);
    EQ(st.endx, 1);
    EQ(st.current, 0x2800);
    EQ(st.phase, PC_SPU_PHASE_RELEASE);
    EQ(st.envx, 0);
    pc_spu_voice_step(7, out);
    EQ(out[0], -G_100);             /* the decoding goes on */
    EQ(out[1], 0);
    st = pc_spu_voice_state(7);
    EQ(st.phase, PC_SPU_PHASE_OFF);
    EQ(st.envx, 0);
}

/* The pitch counter: 4.12 fixed point, the step clamped to 4000h (psx-spx "IF Step>3FFFh then Step=4000h"). After k ticks the
 * position is k * min(pitch, 4000h) / 1000h samples: current = start + 16 * (pos / 28), counter = the rest (all normal
 * blocks). */
static void test_voice_pitch(void) {
    static const u16 pitches[] = {0, 1, 0x0800, 0x0FFF, 0x1000, 0x1001, 0x2000, 0x3FFF, 0x4000, 0x4001, 0x8000, 0xFFFF};
    u8 b[16];
    u32 a;
    int k;
    size_t n;

    pc_spu_reset();
    make_block1(b, 0, 0, 0, 0, -1, 0);
    for (a = 0x4000; a < 0x4000 + 64 * 16; a += 16) {
        put_block(a, b);
    }
    for (n = 0; n < sizeof(pitches) / sizeof(pitches[0]); n++) {
        u32 step = pitches[n] > 0x3FFF ? 0x4000 : pitches[n];

        set_voice(9, 0x4000, 0x4000, pitches[n]);
        pc_spu_key_on(1u << 9);
        for (k = 1; k <= 200; k++) {
            step0(9);
            if (k == 1 || k == 7 || k == 50 || k == 200) {
                u32 pos = (u32)k * step;
                PcSpuVoiceState st = pc_spu_voice_state(9);

                EQ(st.counter, pos % ((u32)28 << 12));
                EQ(st.current, 0x4000 + 16 * (pos / ((u32)28 << 12)));
            }
        }
    }

    /* the Gaussian index: pitch 800h, impulse at sample 0, counters 0, 800h, 1000h, 1800h, ...: i = 0, 80h, 0, 80h */
    make_block1(b, 0, 0, 0, 0, 0, 8);
    put_block(0x4000, b);
    set_voice(9, 0x4000, 0x4000, 0x0800);
    pc_spu_key_on(1u << 9);
    EQ(step0(9), 1);                /* n 0, i 0: -g[000h] */
    EQ(step0(9), -G_080);           /* n 0, i 80h: new * g[080h] */
    EQ(step0(9), -G_100);           /* n 1, i 0: old * g[100h] */
    EQ(step0(9), -G_180);           /* n 1, i 80h: old * g[180h] */
    EQ(step0(9), -G_1FF);           /* n 2, i 0: older * g[1FFh] */
    /* pitch 0: the counter never moves, the same sample every tick */
    set_voice(9, 0x4000, 0x4000, 0);
    pc_spu_key_on(1u << 9);
    for (k = 0; k < 5; k++) {
        EQ(step0(9), 1);
    }
    EQ(pc_spu_voice_state(9).counter, 0);
    EQ(pc_spu_voice_state(9).current, 0x4000);
    /* a pitch written while playing takes effect on the next tick; the start address does not move the voice */
    set_voice(9, 0x5000, 0x4000, 0x4000);
    step0(9);
    EQ(pc_spu_voice_state(9).counter, 0x4000);
    EQ(pc_spu_voice_state(9).current, 0x4000);
}

/* Key on / key off by mask: several voices at once, bits 24..31 ignored, ENDX per voice and cleared by key on. */
static void test_voice_masks(void) {
    u8 b[16];
    int v, t;

    pc_spu_reset();
    make_block1(b, 0, 0, PC_SPU_FLAG_END | PC_SPU_FLAG_REPEAT, 0, -1, 0);
    put_block(0x6000, b);
    for (v = 0; v < PC_SPU_VOICES; v++) {
        set_voice(v, 0x6000, 0x6000, 0x4000);
    }
    pc_spu_key_on(NOT_A_VOICE);
    for (v = 0; v < PC_SPU_VOICES; v++) {
        EQ(pc_spu_voice_state(v).phase, PC_SPU_PHASE_OFF);
    }
    pc_spu_key_on((1u << 0) | (1u << 5) | (1u << 23) | NOT_A_VOICE);
    for (v = 0; v < PC_SPU_VOICES; v++) {
        int on = v == 0 || v == 5 || v == 23;

        EQ(pc_spu_voice_state(v).phase, on ? PC_SPU_PHASE_ATTACK : PC_SPU_PHASE_OFF);
    }
    for (t = 0; t < 7; t++) {       /* 7 ticks of 4 samples: one block, Loop End left */
        pc_spu_voice_step(0, (int16_t[2]){0, 0});
        pc_spu_voice_step(5, (int16_t[2]){0, 0});
    }
    EQ(pc_spu_voice_state(0).endx, 1);
    EQ(pc_spu_voice_state(5).endx, 1);
    EQ(pc_spu_voice_state(23).endx, 0);         /* not stepped */
    pc_spu_key_off((1u << 5) | (1u << 6));      /* voice 6 never keyed on: stays off */
    EQ(pc_spu_voice_state(5).phase, PC_SPU_PHASE_RELEASE);
    EQ(pc_spu_voice_state(6).phase, PC_SPU_PHASE_OFF);
    EQ(pc_spu_voice_state(0).phase, PC_SPU_PHASE_ATTACK);
    pc_spu_voice_step(5, (int16_t[2]){0, 0});
    EQ(pc_spu_voice_state(5).phase, PC_SPU_PHASE_OFF);
    EQ(pc_spu_voice_state(5).envx, 0);
    pc_spu_key_on(1u << 0);
    EQ(pc_spu_voice_state(0).endx, 0);          /* cleared on key on ... */
    EQ(pc_spu_voice_state(5).endx, 1);          /* ... for that voice only */
    pc_spu_key_on(1u << 5);
    EQ(pc_spu_voice_state(5).phase, PC_SPU_PHASE_ATTACK);
    EQ(pc_spu_voice_state(5).endx, 0);
}

/* Bad voices, bad addresses, alignment and the block read that wraps at the end of sound RAM. */
static void test_voice_bounds(void) {
    PcSpuVoice p;
    PcSpuVoiceState st;
    int16_t out[2];
    u8 b[16];
    u32 end = PC_SPU_RAM_SIZE;

    pc_spu_reset();
    memset(&p, 0, sizeof(p));
    p.set = PC_SPU_SET_ALL;
    EQ(pc_spu_voice_set(-1, &p), -1);
    EQ(pc_spu_voice_set(PC_SPU_VOICES, &p), -1);
    EQ(pc_spu_voice_set(0, NULL), -1);
    st = pc_spu_voice_state(-1);
    EQ(st.envx + st.phase + st.endx + st.current + st.repeat + st.counter, 0);
    st = pc_spu_voice_state(PC_SPU_VOICES);
    EQ(st.envx + st.phase + st.endx + st.current + st.repeat + st.counter, 0);
    out[0] = out[1] = 0x5555;
    pc_spu_voice_step(PC_SPU_VOICES, out);
    EQ(out[0], 0);
    EQ(out[1], 0);
    out[0] = out[1] = 0x5555;
    pc_spu_voice_step(-7, out);
    EQ(out[0] | out[1], 0);
    pc_spu_voice_step(0, NULL);     /* no crash */
    out[0] = out[1] = 0x5555;
    pc_spu_voice_step(1, out);      /* never keyed on: silent */
    EQ(out[0] | out[1], 0);

    /* a refused set changes nothing, not even its good fields */
    set_voice(2, 0x1000, 0x1000, 0x1000);
    p.set = PC_SPU_SET_PITCH | PC_SPU_SET_START;
    p.pitch = 0x2000;
    p.start = end;
    EQ(pc_spu_voice_set(2, &p), -1);
    p.set = PC_SPU_SET_REPEAT | PC_SPU_SET_PITCH;
    p.repeat = UINT32_MAX;
    EQ(pc_spu_voice_set(2, &p), -1);
    pc_spu_key_on(1u << 2);
    step0(2);
    EQ(pc_spu_voice_state(2).counter, 0x1000);
    EQ(pc_spu_voice_state(2).current, 0x1000);

    /* the 8-byte units: 0x1007 -> 0x1000, 0x100F -> 0x1008 */
    set_voice(2, 0x1007, 0x100F, 0x1000);
    EQ(pc_spu_voice_state(2).repeat, 0x1008);
    pc_spu_key_on(1u << 2);
    EQ(pc_spu_voice_state(2).current, 0x1000);
    set_voice(2, end - 1, end - 8, 0x1000);     /* the last unit is still inside */
    pc_spu_key_on(1u << 2);
    EQ(pc_spu_voice_state(2).current, end - 8);

    /* a block at end - 8 reads its last 8 bytes (samples 12..27) from address 0 [A]: the impulse at sample 12 is byte 2 + 6 =
     * the 9th byte, address 0 */
    make_block1(b, 0, 0, 0, 0, 12, 8);
    EQ(pc_spu_write(end - 8, b, 8), 0);
    EQ(pc_spu_write(0, b + 8, 8), 0);
    set_voice(2, end - 8, 0, 0x1000);
    pc_spu_key_on(1u << 2);
    for (int t = 0; t < 12; t++) {
        EQ(step0(2), 0);
    }
    EQ(step0(2), 1);
    EQ(step0(2), -G_100);
    for (int t = 14; t < 28; t++) {
        step0(2);
    }
    EQ(pc_spu_voice_state(2).current, 8);       /* the next block: (end - 8 + 16) wrapped */
}

/* ---- the mixer: volumes, sweeps, the sum, the CD input, the reverb stub -------------------------------------------------- */

/* The reference level of a direct-mode volume register (psx-spx "Volume Left/Right (when Bit15=0)"): bits 0..14 a signed
 * 15-bit volume / 2, so -4000h..+3FFFh is -8000h..+7FFEh. */
static int64_t ref_level(u16 reg) {
    int64_t v = reg & 0x7FFF;

    return 2 * (v >= 0x4000 ? v - 0x8000 : v);
}

static int64_t ref_clamp(int64_t x) {
    return x < -32768 ? -32768 : x > 32767 ? 32767 : x;
}

/* sample * level / 8000h rounded down (the ">> 15" of psx-spx), saturated */
static int64_t ref_scale(int64_t sample, int64_t level) {
    return ref_clamp(floor_div(sample * level, 32768));
}

#define MIX_FRAMES 300
#define MIX_CHUNK 4096

/* A mixer scene: up to four keyed voices on the four looping test blocks, the main volume, an optional CD stream. */
typedef struct MixScene {
    int n;
    struct {
        int v;
        u32 addr;
        u16 pitch;
        u16 vol_l, vol_r;
    } voice[4];
    u16 main_l, main_r;
    unsigned cd_frames;         /* frames of mix_cd queued (0: none) */
    int16_t cd_l, cd_r;         /* the CD volume */
    int reverb;                 /* store reverb settings for every voice before the render */
} MixScene;

static int16_t mix_cd[MIX_FRAMES][2];
static int16_t mix_got[MIX_FRAMES][2];
static int16_t mix_want[MIX_FRAMES][2];

#define BLK_NOISE_A 0x1000u
#define BLK_NOISE_B 0x1010u
#define BLK_HIGH 0x1020u        /* constant +7000h (nibble 7, shift 0) */
#define BLK_LOW 0x1030u         /* constant -8000h (nibble 8, shift 0) */

static void scene_apply(const MixScene *s) {
    u8 b[16], nib[28];
    u32 seed = 7;
    u32 mask = 0;
    int i, j;

    pc_spu_reset();
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 28; j++) {
            seed = seed * 1103515245u + 12345u;
            nib[j] = (u8)(seed >> 24);
        }
        /* each block loops on itself: Loop Start | Loop End | Loop Repeat */
        make_block(b, 2 + i, 1 + i, PC_SPU_FLAG_START | PC_SPU_FLAG_END | PC_SPU_FLAG_REPEAT, nib);
        put_block(i ? BLK_NOISE_B : BLK_NOISE_A, b);
    }
    make_block1(b, 0, 0, PC_SPU_FLAG_START | PC_SPU_FLAG_END | PC_SPU_FLAG_REPEAT, 7, -1, 0);
    put_block(BLK_HIGH, b);
    make_block1(b, 0, 0, PC_SPU_FLAG_START | PC_SPU_FLAG_END | PC_SPU_FLAG_REPEAT, 8, -1, 0);
    put_block(BLK_LOW, b);
    for (i = 0; i < s->n; i++) {
        PcSpuVoice p;

        memset(&p, 0, sizeof(p));
        p.set = PC_SPU_SET_ALL;
        p.vol_l = s->voice[i].vol_l;
        p.vol_r = s->voice[i].vol_r;
        p.pitch = s->voice[i].pitch;
        p.start = p.repeat = s->voice[i].addr;
        EQ(pc_spu_voice_set(s->voice[i].v, &p), 0);
        mask |= 1u << s->voice[i].v;
    }
    pc_spu_key_on(mask);
    pc_spu_main_volume(s->main_l, s->main_r);
    if (s->cd_frames) {
        EQ(pc_spu_cd_input(&mix_cd[0][0], s->cd_frames, s->cd_l, s->cd_r), s->cd_frames);
    }
    if (s->reverb) {
        PcSpuReverb r = { 5, -0x4000, 0x7FFF, ALL_VOICES };

        pc_spu_reverb_set(&r);
    }
}

/* Render the scene with pc_spu_render (mix_got), then build it again and compute the same frames independently (mix_want):
 * each keyed voice stepped alone for its raw sample and envelope level, the sample times (envelope * reference level) >> 15
 * (psx-spx), plus the CD frame times its volume,
 * the sum saturated, times the main level, saturated. The voices' states after both runs must agree (the mixer leaves the
 * key-on state, ENDX and the playback position as the voices alone make them). */
static void scene_check(const MixScene *s) {
    PcSpuVoiceState after[PC_SPU_VOICES];
    int first_bad = -1;
    int f, i, c, v;

    scene_apply(s);
    pc_spu_render(&mix_got[0][0], MIX_FRAMES);
    EQ(pc_spu_cd_queued(), 0);              /* each frame took one queued CD frame */
    for (v = 0; v < PC_SPU_VOICES; v++) {
        after[v] = pc_spu_voice_state(v);
    }
    scene_apply(s);
    for (f = 0; f < MIX_FRAMES; f++) {
        int64_t sum[2] = { 0, 0 };

        for (i = 0; i < s->n; i++) {
            int16_t o[2];
            int64_t env = pc_spu_voice_step(s->voice[i].v, o);

            /* psx-spx: the effective level is (ENVX * VOLX) >> 15, then it scales the raw sample */
            sum[0] += ref_scale(o[0], floor_div(env * ref_level(s->voice[i].vol_l), 32768));
            sum[1] += ref_scale(o[0], floor_div(env * ref_level(s->voice[i].vol_r), 32768));
        }
        if ((unsigned)f < s->cd_frames) {
            sum[0] += ref_scale(mix_cd[f][0], s->cd_l);
            sum[1] += ref_scale(mix_cd[f][1], s->cd_r);
        }
        mix_want[f][0] = (int16_t)ref_scale(ref_clamp(sum[0]), ref_level(s->main_l));
        mix_want[f][1] = (int16_t)ref_scale(ref_clamp(sum[1]), ref_level(s->main_r));
        for (c = 0; c < 2; c++) {
            if (first_bad < 0 && mix_got[f][c] != mix_want[f][c]) {
                first_bad = 2 * f + c;
                fprintf(stderr, "sputest.c: frame %d channel %d: got %d, want %d\n", f, c, mix_got[f][c], mix_want[f][c]);
            }
        }
    }
    EQ(first_bad, -1);
    for (v = 0; v < PC_SPU_VOICES; v++) {
        PcSpuVoiceState alone = pc_spu_voice_state(v);

        if (after[v].endx != alone.endx || after[v].phase != alone.phase || after[v].current != alone.current
            || after[v].counter != alone.counter) {
            break;
        }
    }
    EQ(v, PC_SPU_VOICES);
}

static int count_nonzero(void) {
    int f, n = 0;

    for (f = 0; f < MIX_FRAMES; f++) {
        n += (mix_got[f][0] != 0) + (mix_got[f][1] != 0);
    }
    return n;
}

/* Two voices on different blocks, pitches and volumes (one negative), voices 0 and 23 (the ends of the voice order). */
static const MixScene scene_two = {
    2, { { 0, BLK_NOISE_A, 0x1000, 0x3FFF, 0x1000 }, { 23, BLK_NOISE_B, 0x0C00, 0x4000, 0x2345 } },
    0x3FFF, 0x3000, 0, 0, 0, 0
};

static void test_mix_two_voices(void) {
    scene_check(&scene_two);
    EQ(count_nonzero() > MIX_FRAMES, 1);    /* not a silent pass */
    EQ(pc_spu_voice_state(0).endx, 1);       /* both looped (the one-block loops set ENDX each pass) */
    EQ(pc_spu_voice_state(23).endx, 1);
    EQ(pc_spu_voice_state(1).phase, PC_SPU_PHASE_OFF);
}

/* Negative volumes: 4000h is -8000h (the sample inverted), 6000h is -4000h, 7FFFh is -2; a negative main volume. */
static void test_mix_negative(void) {
    static const MixScene s = {
        3, { { 2, BLK_NOISE_A, 0x1000, 0x4000, 0x6000 }, { 9, BLK_NOISE_B, 0x0F00, 0x7FFF, 0x3FFF },
             { 17, BLK_NOISE_A, 0x2000, 0x1234, 0x5555 } },
        0x4000, 0x7000, 0, 0, 0, 0
    };
    MixScene inv = { 1, { { 4, BLK_NOISE_A, 0x1000, 0x4000, 0x3FFF } }, 0x3FFF, 0x3FFF, 0, 0, 0, 0 };
    int16_t lr[2];
    int f, bad = 0;

    scene_check(&s);
    scene_check(&inv);
    for (f = 0; f < MIX_FRAMES; f++) {         /* -8000h and 7FFEh: opposite signs wherever both are nonzero */
        bad += mix_got[f][0] != 0 && mix_got[f][1] != 0 && (mix_got[f][0] > 0) == (mix_got[f][1] > 0);
    }
    EQ(bad, 0);
    EQ(count_nonzero() > MIX_FRAMES, 1);
    scene_apply(&inv);                      /* the levels as the mixer holds them after one frame */
    pc_spu_render(&mix_got[0][0], 1);
    pc_spu_volume_level(4, lr);
    EQ(lr[0], -0x8000);
    EQ(lr[1], 0x7FFE);
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0], 0x7FFE);
    scene_apply(&s);
    pc_spu_render(&mix_got[0][0], 1);
    pc_spu_volume_level(2, lr);
    EQ(lr[0], -0x8000);
    EQ(lr[1], -0x4000);
    pc_spu_volume_level(9, lr);
    EQ(lr[0], -2);
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0], -0x8000);
    EQ(lr[1], -0x2000);
}

/* The envelope and volume order, numbers worked by hand from psx-spx: one looping block whose sample 0 is nibble 3 at shift 0
 * (12288), pitch CA0h. The fifth tick (counter 3280h: n = 3, Gaussian index 28h) puts the impulse on the oldest tap,
 * g[0FFh - 28h] = g[0D7h] = 0A6Ch = 2668, so the raw sample is 2668 * 12288 >> 15 = 1000, the envelope 7FFFh.
 *   left  VOLX 7FFEh (3FFFh): (7FFFh * 32766) >> 15 = 32765;  1000 * 32765 >> 15 = 999
 *   right VOLX -7FFEh (4001h): (7FFFh * -32766) >> 15 = -32766; 1000 * -32766 >> 15 = -1000
 * and the main volume 4000h (-8000h) negates both exactly: -999 and 1000. Scaling the sample by the envelope first (999)
 * and then by the volume gives -998 and 999. */
static void test_mix_env_order(void) {
    u8 b[16];
    int16_t o[2], frames[5][2];
    PcSpuVoice p;
    s32 env = 0;
    int t;

    pc_spu_reset();
    make_block1(b, 0, 0, PC_SPU_FLAG_START | PC_SPU_FLAG_END | PC_SPU_FLAG_REPEAT, 0, 0, 3);
    put_block(BLK_HIGH, b);
    set_voice(5, BLK_HIGH, BLK_HIGH, 0x0CA0);
    pc_spu_key_on(1u << 5);
    for (t = 0; t < 5; t++) {               /* the voice alone: the raw sample and the envelope of tick 5 */
        env = pc_spu_voice_step(5, o);
    }
    EQ(o[0], 1000);
    EQ(env, 0x7FFF);

    pc_spu_reset();
    put_block(BLK_HIGH, b);
    memset(&p, 0, sizeof(p));
    p.set = PC_SPU_SET_ALL;
    p.vol_l = 0x3FFF;
    p.vol_r = 0x4001;
    p.pitch = 0x0CA0;
    p.start = p.repeat = BLK_HIGH;
    EQ(pc_spu_voice_set(5, &p), 0);
    pc_spu_key_on(1u << 5);
    pc_spu_main_volume(0x4000, 0x4000);
    pc_spu_render(&frames[0][0], 5);
    EQ(frames[4][0], -999);
    EQ(frames[4][1], 1000);
}

/* Saturation both ways: three voices at full scale sum past 16 bits and clamp before the main volume, and the main volume's
 * own product clamps (-8000h times -8000h). */
static void test_mix_clamp(void) {
    static const MixScene high = {
        3, { { 1, BLK_HIGH, 0x1000, 0x3FFF, 0x3FFF }, { 2, BLK_HIGH, 0x1000, 0x3FFF, 0x3FFF },
             { 3, BLK_HIGH, 0x1000, 0x3FFF, 0x3FFF } },
        0x3FFF, 0x4000, 0, 0, 0, 0
    };
    static const MixScene low = {
        3, { { 1, BLK_LOW, 0x1000, 0x3FFF, 0x3FFF }, { 2, BLK_LOW, 0x1000, 0x3FFF, 0x3FFF },
             { 3, BLK_LOW, 0x1000, 0x3FFF, 0x3FFF } },
        0x3FFF, 0x4000, 0, 0, 0, 0
    };

    scene_check(&high);
    EQ(mix_got[MIX_FRAMES - 1][0], 32765);   /* 7FFFh * 7FFEh >> 15 */
    EQ(mix_got[MIX_FRAMES - 1][1], -32767);  /* 7FFFh * -8000h >> 15 */
    scene_check(&low);
    EQ(mix_got[MIX_FRAMES - 1][0], -32766);  /* -8000h * 7FFEh >> 15 */
    EQ(mix_got[MIX_FRAMES - 1][1], 32767);   /* -8000h * -8000h >> 15 = 8000h, saturated */
}

/* The main volume: zero silences, a level scales the clamped sum, a direct write applies from the next frame. */
static void test_mix_main(void) {
    MixScene s = scene_two;
    int16_t lr[2];
    int f, left = 0;

    s.main_l = 0;
    s.main_r = 0x2000;
    scene_check(&s);
    for (f = 0; f < MIX_FRAMES; f++) {
        left += mix_got[f][0] != 0;
    }
    EQ(left, 0);
    EQ(count_nonzero() > 0, 1);
    scene_apply(&s);
    pc_spu_render(&mix_got[0][0], 1);
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0], 0);
    EQ(lr[1], 0x4000);
    pc_spu_main_volume(0x1000, 0x7FFF);
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0], 0);                           /* not applied yet */
    EQ(lr[1], 0x4000);
    pc_spu_render(&mix_got[0][0], 1);
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0], 0x2000);
    EQ(lr[1], -2);
    pc_spu_reset();                         /* reset: main volume 0 */
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0], 0);
    EQ(lr[1], 0);
}

/* The CD input: mixed after its volume and clamped with the voices; the queue's limit and count; an empty queue is silent. */
static void test_mix_cd(void) {
    MixScene s = { 1, { { 0, BLK_LOW, 0x1000, 0x3FFF, 0x3FFF } }, 0x3FFF, 0x3FFF, MIX_FRAMES, -0x8000, 0x7FFF, 0 };
    MixScene up = { 1, { { 6, BLK_HIGH, 0x1000, 0x3FFF, 0x3FFF } }, 0x3FFF, 0x7000, MIX_FRAMES / 2, 0x7FFF, 0x4000, 0 };
    MixScene alone = { 0, { { 0, 0, 0, 0, 0 } }, 0x3FFF, 0x2000, MIX_FRAMES / 3, 0x2000, -0x6000, 0 };
    static int16_t big[PC_SPU_CD_FIFO_FRAMES + 100][2];
    int16_t out[2];
    int f;

    for (f = 0; f < MIX_FRAMES; f++) {
        mix_cd[f][0] = -0x8000;             /* times -8000h: 8000h, saturated to 7FFFh before the sum */
        mix_cd[f][1] = (int16_t)(f * 219 - 0x8000);
    }
    scene_check(&s);
    for (f = 0; f < MIX_FRAMES; f++) {
        mix_cd[f][0] = 30000;
        mix_cd[f][1] = (int16_t)(-f * 97);
    }
    scene_check(&up);                       /* the CD and a full-scale voice past 7FFFh; the queue runs dry half way */
    EQ(mix_got[MIX_FRAMES / 2 - 1][0], 32765);
    for (f = 0; f < MIX_FRAMES; f++) {
        mix_cd[f][0] = (int16_t)(f * 331);
        mix_cd[f][1] = (int16_t)(0x7FFF - f * 113);
    }
    scene_check(&alone);
    EQ(mix_got[1][0], (int16_t)ref_scale(ref_scale(331, 0x2000), 0x7FFE));
    EQ(mix_got[MIX_FRAMES / 3][0], 0);
    EQ(count_nonzero() > 0, 1);

    pc_spu_reset();
    EQ(pc_spu_cd_queued(), 0);
    EQ(pc_spu_cd_input(&big[0][0], PC_SPU_CD_FIFO_FRAMES + 100, 0x7FFF, 0x7FFF), PC_SPU_CD_FIFO_FRAMES);
    EQ(pc_spu_cd_queued(), PC_SPU_CD_FIFO_FRAMES);
    EQ(pc_spu_cd_input(&big[0][0], 1, 0x7FFF, 0x7FFF), 0);
    pc_spu_render(out, 1);
    EQ(pc_spu_cd_queued(), PC_SPU_CD_FIFO_FRAMES - 1);
    EQ(pc_spu_cd_input(NULL, 5, 0, 0), 0);  /* NULL: only the volume changes */
    EQ(pc_spu_cd_queued(), PC_SPU_CD_FIFO_FRAMES - 1);
    EQ(pc_spu_cd_input(&big[0][0], 0, 0, 0), 0);
}

/* The CD queue's frame k (a running count over every input): distinct values on each side. */
static int16_t fifo_frame(u32 k, int c) {
    return c == 0 ? (int16_t)(100 + 3 * k) : (int16_t)(-7 - 3 * (s32)k);
}

static void fifo_feed(u32 k0, unsigned n, unsigned want) {
    static int16_t in[PC_SPU_CD_FIFO_FRAMES][2];
    unsigned i;

    for (i = 0; i < n; i++) {
        in[i][0] = fifo_frame(k0 + i, 0);
        in[i][1] = fifo_frame(k0 + i, 1);
    }
    EQ(pc_spu_cd_input(&in[0][0], n, 0x7FFF, 0x7FFF), want);
}

/* Render n frames (no voice keyed, main volume 3FFFh) and check them against CD frames k0.. in order, then `silent` frames of
 * silence (the queue dry). Returns the index of the first wrong frame, or -1. */
static int fifo_drain(u32 k0, unsigned n, unsigned silent) {
    static int16_t out[PC_SPU_CD_FIFO_FRAMES + 64][2];
    unsigned i;
    int c;

    pc_spu_render(&out[0][0], n + silent);
    for (i = 0; i < n + silent; i++) {
        for (c = 0; c < 2; c++) {
            int64_t cd = i < n ? fifo_frame(k0 + i, c) : 0;

            if (out[i][c] != ref_scale(ref_clamp(ref_scale(cd, 0x7FFF)), ref_level(0x3FFF))) {
                printf("sputest.c: fifo frame %u channel %d: got %d\n", i, c, out[i][c]);
                return (int)i;
            }
        }
    }
    return -1;
}

/* The CD queue as a ring: 4000 frames in, a 3000-frame prefix drained, then 3000 more and an overfill of 200 (96 taken) that
 * wrap past the ring's end; the 4096 queued frames come out in order through the boundary, then silence. A reset with frames
 * queued empties the queue, and the next input plays from its first frame. */
static void test_mix_cd_ring(void) {
    pc_spu_reset();
    pc_spu_main_volume(0x3FFF, 0x3FFF);
    fifo_feed(0, 4000, 4000);
    EQ(fifo_drain(0, 3000, 0), -1);
    EQ(pc_spu_cd_queued(), 1000);
    fifo_feed(4000, 3000, 3000);            /* writes 4000..4095, then 0..2903 */
    fifo_feed(7000, 200, PC_SPU_CD_FIFO_FRAMES - 4000);
    EQ(pc_spu_cd_queued(), PC_SPU_CD_FIFO_FRAMES);
    EQ(fifo_drain(3000, PC_SPU_CD_FIFO_FRAMES, 50), -1);    /* reads 3000..4095, 0..2999, then dry */
    EQ(pc_spu_cd_queued(), 0);

    fifo_feed(9000, 10, 10);
    EQ(pc_spu_cd_queued(), 10);
    pc_spu_reset();
    EQ(pc_spu_cd_queued(), 0);
    pc_spu_main_volume(0x3FFF, 0x3FFF);
    EQ(fifo_drain(0, 0, 4), -1);            /* nothing left from before the reset */
    fifo_feed(9500, 5, 5);
    EQ(fifo_drain(9500, 5, 3), -1);
}

/* The reverb stub: settings stored and read back (EON masked to the 24 voices), cleared by reset, and the render the same. */
static void test_mix_reverb(void) {
    MixScene s = scene_two;
    PcSpuReverb r = { 3, -100, 200, 0xFFFFFFFFu };
    PcSpuReverb got;
    static int16_t plain[MIX_FRAMES][2];

    scene_check(&scene_two);
    memcpy(plain, mix_got, sizeof(plain));
    s.reverb = 1;
    scene_check(&s);
    EQ(memcmp(plain, mix_got, sizeof(plain)), 0);
    got = pc_spu_reverb_get();
    EQ(got.mode, 5);
    EQ(got.on_mask, ALL_VOICES);
    pc_spu_reverb_set(&r);
    got = pc_spu_reverb_get();
    EQ(got.mode, 3);
    EQ(got.vol_l, -100);
    EQ(got.vol_r, 200);
    EQ(got.on_mask, ALL_VOICES);
    pc_spu_reverb_set(NULL);
    EQ(pc_spu_reverb_get().mode, 3);
    pc_spu_reset();
    got = pc_spu_reverb_get();
    EQ(got.mode, 0);
    EQ(got.vol_l, 0);
    EQ(got.on_mask, 0);
}

/* A 0-frame render writes nothing and steps nothing; NULL out does nothing; with every voice off the output is silence. */
static void test_mix_empty(void) {
    MixScene off = { 0, { { 0, 0, 0, 0, 0 } }, 0x3FFF, 0x3FFF, 0, 0, 0, 0 };
    int16_t buf[8];
    PcSpuVoiceState before;
    int16_t lr[2];
    int k, v;

    scene_apply(&scene_two);
    before = pc_spu_voice_state(0);
    memset(buf, 0x5A, sizeof(buf));
    pc_spu_render(buf, 0);
    for (k = 0; k < 8; k++) {
        EQ(buf[k], 0x5A5A);
    }
    pc_spu_render(NULL, 100);
    EQ(pc_spu_voice_state(0).counter, before.counter);
    EQ(pc_spu_voice_state(0).current, before.current);
    pc_spu_volume_level(0, lr);
    EQ(lr[0], 0);                           /* no frame ran: the written volume not applied yet */

    scene_check(&off);                      /* main volume up, no voice keyed */
    EQ(count_nonzero(), 0);
    scene_apply(&off);                      /* every voice's volume up, none keyed */
    for (v = 0; v < PC_SPU_VOICES; v++) {
        PcSpuVoice p;

        memset(&p, 0, sizeof(p));
        p.set = PC_SPU_SET_VOL;
        p.vol_l = 0x3FFF;
        p.vol_r = 0x4000;
        EQ(pc_spu_voice_set(v, &p), 0);
    }
    pc_spu_render(&mix_got[0][0], MIX_FRAMES);
    EQ(count_nonzero(), 0);
    pc_spu_volume_level(PC_SPU_VOICES, lr);  /* the main volume */
    EQ(lr[0], 0x7FFE);
    pc_spu_volume_level(-1, lr);
    EQ(lr[0], 0);
    pc_spu_volume_level(PC_SPU_VOICES + 1, lr);
    EQ(lr[1], 0);
    pc_spu_volume_level(0, NULL);
}

/* ---- the sweeps ---- */

/* Render n frames (the sweeps clock once per frame, keyed voices or not). */
static void run_frames(u32 n) {
    static int16_t sink[MIX_CHUNK][2];

    while (n > 0) {
        u32 k = n < MIX_CHUNK ? n : MIX_CHUNK;

        pc_spu_render(&sink[0][0], k);
        n -= k;
    }
}

static s32 main_left(void) {
    int16_t lr[2];

    pc_spu_volume_level(PC_SPU_MAIN, lr);
    return lr[0];
}

/* Start the left main volume at a direct level (one frame to apply it), then write the sweep register: it starts there. */
static void sweep_from(u16 direct, u16 sweep) {
    pc_spu_reset();
    pc_spu_main_volume(direct, 0);
    run_frames(1);
    pc_spu_main_volume(sweep, 0);
}

/* A linear sweep, by the period: the counter gains 8000h >> max(0, shift - 11) (at least 1) per frame and steps when it
 * reaches 8000h, so the level moves once every 1 << max(0, shift - 11) frames by the step (7 - step increasing, -(8 - step)
 * decreasing; "phase negative" flips the sign of an increase) << max(0, 11 - shift), saturated to the mode's range. Checked
 * just before and at the first steps, and after many. */
static void check_linear(u16 start_reg, int dec, int neg, int shift, int stepv) {
    u16 reg = (u16)(PC_SPU_VOL_SWEEP | (dec ? PC_SPU_VOL_DEC : 0) | (neg ? PC_SPU_VOL_NEG : 0) | PC_SPU_VOL_SHIFT(shift)
                    | PC_SPU_VOL_STEP(stepv));
    int64_t inc = shift > 11 ? 0x8000 >> (shift - 11) : 0x8000;
    int64_t period = 0x8000 / (inc < 1 ? 1 : inc);
    int64_t mag = (int64_t)(dec != neg ? 8 - stepv : 7 - stepv) << (shift < 11 ? 11 - shift : 0);
    int64_t delta = (((u32)shift << 2) | stepv) == 0x7F ? 0 : dec != neg ? -mag : mag;     /* all ones: never steps */
    int64_t lo = !dec ? -32768 : neg ? -32768 : 0;
    int64_t hi = !dec ? 32767 : neg ? 0 : 0x7FFFFFFF;
    int64_t level = ref_level(start_reg);
    int64_t frames = 0;
    static const int64_t at[] = { 1, 2, 3, 5 };
    int k;

    sweep_from(start_reg, reg);
    for (k = 0; k < 4; k++) {
        int64_t target = at[k] * period;    /* the k-th step's frame */
        int64_t want;

        run_frames((u32)(target - 1 - frames));
        frames = target - 1;
        want = level + (target / period - 1) * delta;
        want = want < lo ? lo : want > hi ? hi : want;
        if (period > 1) {
            EQ(main_left(), want);
        }
        run_frames(1);
        frames++;
        want = level + (target / period) * delta;
        want = want < lo ? lo : want > hi ? hi : want;
        EQ(main_left(), want);
    }
}

/* Exponential sweeps and the all-ones rate, frame by frame against hand-worked values from psx-spx's rule. */
static void test_sweep_exponential(void) {
    static const s32 inc0[] = { 0x3800, 0x7000, 0x7E00, 0x7FFF, 0x7FFF };   /* shift 0, step 0: +3800h, /4 above 6000h */
    static const s32 dec0[] = { 16383, 8192, 4096, 2048, 1024 };            /* shift 0, step 0: -4000h * level / 8000h */
    u16 r;
    int k;

    sweep_from(0, (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_EXP));
    for (k = 0; k < 5; k++) {
        run_frames(1);
        EQ(main_left(), inc0[k]);
    }
    /* shift 11 (increment 8000h, step +7): one step per frame up to 6000h, then the increment /4: a step every 4 frames */
    sweep_from(0x3000, (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_EXP | PC_SPU_VOL_SHIFT(11)));
    run_frames(1);
    EQ(main_left(), 0x6007);
    run_frames(3);
    EQ(main_left(), 0x6007);
    run_frames(1);
    EQ(main_left(), 0x600E);
    run_frames(40);
    EQ(main_left(), 0x600E + 7 * 10);
    /* shift 10 (step +0Eh, increment 8000h): above 6000h both halved: +7 every 2 frames (0x3001 starts at 6002h) */
    sweep_from(0x3001, (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_EXP | PC_SPU_VOL_SHIFT(10)));
    run_frames(1);
    EQ(main_left(), 0x6002);
    run_frames(1);
    EQ(main_left(), 0x6002 + 7);
    run_frames(1);
    EQ(main_left(), 0x6002 + 7);
    run_frames(1);
    EQ(main_left(), 0x6002 + 14);
    /* below 6000h the exponential increase is linear: shift 10 step 0 from 0 is +0Eh per frame */
    sweep_from(0, (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_EXP | PC_SPU_VOL_SHIFT(10)));
    run_frames(100);
    EQ(main_left(), 1400);
    /* exponential decrease from 7FFEh, shift 0 step 0 */
    sweep_from(0x3FFF, (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_EXP | PC_SPU_VOL_DEC));
    for (k = 0; k < 5; k++) {
        run_frames(1);
        EQ(main_left(), dec0[k]);
    }
    /* exponential decrease, slow: shift 15 step 3 (increment 800h, step -5): -5 * 7FFEh / 8000h = -4 every 16 frames */
    sweep_from(0x3FFF, (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_EXP | PC_SPU_VOL_DEC | PC_SPU_VOL_SHIFT(15) | 3));
    run_frames(15);
    EQ(main_left(), 0x7FFE);
    run_frames(1);
    EQ(main_left(), 0x7FFA);
    /* all ones (bits 0..6 = 7Fh): the increment stays 0, the level never moves, increasing or decreasing */
    for (r = 0; r < 4; r++) {
        sweep_from(0x2000, (u16)(PC_SPU_VOL_SWEEP | (r & 1 ? PC_SPU_VOL_EXP : 0) | (r & 2 ? PC_SPU_VOL_DEC : 0) | 0x7F));
        run_frames(70000);
        EQ(main_left(), 0x4000);
    }
}

static void test_sweep_linear(void) {
    int st;

    for (st = 0; st < 4; st++) {
        check_linear(0x0000, 0, 0, 0, st);      /* fastest: a step of (7 - step) << 11 every frame, to 7FFFh */
        check_linear(0x3FFF, 1, 0, 0, st);      /* decreasing, to 0 */
        check_linear(0x0000, 0, 1, 0, st);      /* phase negative increase: downwards, to -8000h */
        check_linear(0x4000, 1, 1, 0, st);      /* phase negative decrease: upwards from -8000h, to 0 */
        check_linear(0x1234, 0, 0, 31, st);     /* slowest: increment 1, a step every 8000h frames (step 3: all ones) */
        check_linear(0x1234, 1, 0, 31, st);
    }
    check_linear(0x0100, 0, 0, 11, 0);          /* middle: increment 8000h, step 7 */
    check_linear(0x0100, 1, 0, 11, 3);
    check_linear(0x2000, 0, 0, 5, 1);           /* step 6 << 6 every frame */
    check_linear(0x2000, 1, 0, 15, 2);          /* -6 every 16 frames */
    check_linear(0x6000, 1, 1, 13, 0);          /* phase negative decrease: +7 every 4 frames from -4000h */
    check_linear(0x2000, 0, 1, 20, 1);          /* phase negative increase: -7 every 512 frames */

    /* [A] a write restarts the counter: shift 12 steps every 2 frames, but a rewrite after 1 frame delays the step */
    sweep_from(0x1000, PC_SPU_VOL_SWEEP | PC_SPU_VOL_SHIFT(12));
    run_frames(1);
    EQ(main_left(), 0x2000);
    pc_spu_main_volume(PC_SPU_VOL_SWEEP | PC_SPU_VOL_SHIFT(12), 0);
    run_frames(1);
    EQ(main_left(), 0x2000);
    run_frames(1);
    EQ(main_left(), 0x2007);
}

/* A voice's volume sweeps the same way through pc_spu_voice_set, on both sides, keyed or not; a direct write ends it. */
static void test_sweep_voice(void) {
    PcSpuVoice p;
    int16_t lr[2];

    pc_spu_reset();
    memset(&p, 0, sizeof(p));
    p.set = PC_SPU_SET_VOL;
    p.vol_l = (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_SHIFT(12) | 1);           /* +6 every 2 frames */
    p.vol_r = (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_NEG | PC_SPU_VOL_SHIFT(0)); /* -4000h per frame */
    EQ(pc_spu_voice_set(13, &p), 0);
    run_frames(20);
    pc_spu_volume_level(13, lr);
    EQ(lr[0], 60);
    EQ(lr[1], -0x8000);
    p.vol_l = 0x1000;
    p.vol_r = 0x7000;
    EQ(pc_spu_voice_set(13, &p), 0);
    run_frames(3);
    pc_spu_volume_level(13, lr);
    EQ(lr[0], 0x2000);
    EQ(lr[1], -0x2000);
    pc_spu_volume_level(12, lr);
    EQ(lr[0], 0);
}

/* Sound RAM 0..7FFh as pseudo-random blocks (seed 99): a Loop Start at 400h, an end with repeat at 7F0h. */
static void random_blocks(void) {
    u8 b[16], nib[28];
    u32 seed = 99;
    u32 a;
    int j;

    for (a = 0; a < 0x800; a += 16) {
        for (j = 0; j < 28; j++) {
            seed = seed * 1103515245u + 12345u;
            nib[j] = (u8)(seed >> 24);
        }
        make_block(b, (int)(seed >> 8) % 13, (int)(seed >> 12) % 5, a == 0x7F0 ? 3 : (a == 0x400 ? 4 : 0), nib);
        put_block(a, b);
    }
}

/* Determinism of the voice alone: pc_spu_voice_step's left sample over a long run, checksummed, twice. It does not reach the
 * mixer (no volumes, no CD, no main volume): test_mix_determinism does. */
static u32 run_checksum(void) {
    u32 sum = 0;
    int t;

    pc_spu_reset();
    random_blocks();
    set_voice(11, 0, 0, 0x1234);
    pc_spu_key_on(1u << 11);
    for (t = 0; t < 5000; t++) {
        int16_t out[2];

        pc_spu_voice_step(11, out);
        sum = sum * 31u + (u16)out[0];
    }
    return sum;
}

static void test_determinism(void) {
    u32 first = run_checksum();

    EQ(run_checksum(), first);
    EQ(pc_spu_voice_state(11).endx, 1);
}

/* Determinism of the mixer: one program (three looping voices, direct and sweeping voice volumes on both sides, a sweeping main
 * volume, 3,000 CD frames) rendered as one call, in uneven chunks, and as one call again gives the same stereo output. */
#define DET_FRAMES 6000
#define DET_CD 3000

static int16_t det_out[3][DET_FRAMES * 2];

static void set_vol(int v, u16 vol_l, u16 vol_r) {
    PcSpuVoice p;

    memset(&p, 0, sizeof(p));
    p.set = PC_SPU_SET_VOL;
    p.vol_l = vol_l;
    p.vol_r = vol_r;
    EQ(pc_spu_voice_set(v, &p), 0);
}

static void det_program(void) {
    static int16_t cd[DET_CD * 2];
    int16_t first[2];
    u32 seed = 7;
    int k;

    pc_spu_reset();
    random_blocks();
    set_voice(11, 0, 0, 0x1234);
    set_voice(3, 0x200, 0x200, 0x0800);
    set_voice(20, 0x400, 0x400, 0x2000);
    set_vol(11, 0x0800, 0x2000);
    set_vol(3, 0x3FFF, 0x5000);                                 /* right: direct, negative */
    set_vol(20, 0x2000, 0x3FFF);
    pc_spu_main_volume(0x3800, 0x3000);
    for (k = 0; k < DET_CD * 2; k++) {
        seed = seed * 1103515245u + 12345u;
        cd[k] = (int16_t)(seed >> 16);
    }
    EQ(pc_spu_cd_input(cd, DET_CD, 0x5000, -0x3000), DET_CD);
    pc_spu_key_on((1u << 11) | (1u << 3) | (1u << 20));
    pc_spu_render(first, 1);
    set_vol(11, (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_SHIFT(12) | 1), 0x2000);                       /* +6 every 2 frames */
    set_vol(3, (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_EXP | PC_SPU_VOL_DEC | PC_SPU_VOL_SHIFT(10)), 0x5000);
    set_vol(20, (u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_NEG | PC_SPU_VOL_SHIFT(11)), 0x3FFF);         /* -8 per frame */
    pc_spu_main_volume((u16)(PC_SPU_VOL_SWEEP | PC_SPU_VOL_EXP | PC_SPU_VOL_DEC | PC_SPU_VOL_SHIFT(14)), 0x3000);
}

static void test_mix_determinism(void) {
    static const unsigned chunks[] = { 1, 7, 64, 333, 1000, 2 };
    unsigned done, n, i = 0;
    int k, diff_b = 0, diff_c = 0, live_l = 0, live_r = 0;
    int16_t lr[2];

    det_program();
    pc_spu_render(det_out[0], DET_FRAMES);
    pc_spu_volume_level(PC_SPU_MAIN, lr);
    EQ(lr[0] > 0 && lr[0] < 0x7000, 1);                         /* the main sweep moved and is still audible */
    pc_spu_volume_level(20, lr);
    EQ(lr[0] < 0, 1);                                           /* voice 20's sweep crossed zero */
    EQ(pc_spu_cd_queued(), 0);
    det_program();
    for (done = 0; done < DET_FRAMES; done += n) {
        n = chunks[i++ % (sizeof(chunks) / sizeof(chunks[0]))];
        if (n > DET_FRAMES - done) {
            n = DET_FRAMES - done;
        }
        pc_spu_render(det_out[1] + 2 * done, n);
    }
    det_program();
    pc_spu_render(det_out[2], DET_FRAMES);
    for (k = 0; k < DET_FRAMES * 2; k++) {
        diff_b += det_out[1][k] != det_out[0][k];
        diff_c += det_out[2][k] != det_out[0][k];
    }
    for (k = 0; k < DET_FRAMES; k++) {
        live_l += det_out[0][2 * k] != 0;
        live_r += det_out[0][2 * k + 1] != 0;
    }
    EQ(diff_b, 0);
    EQ(diff_c, 0);
    EQ(live_l > DET_FRAMES / 2, 1);
    EQ(live_r > DET_FRAMES / 2, 1);
}

/* The core never touches ps1ram (spu.h): after every test above, the PS1 RAM image is still all zero, as it started (.bss). */
static void test_ps1ram_untouched(void) {
    u32 k, nonzero = 0;

    for (k = 0; k < PS1_RAM_SIZE; k++) {
        nonzero += ps1ram[k] != 0;
    }
    EQ(nonzero, 0);
}

int main(int argc, char **argv) {
    (void)argv;
    if (argc != 1) {
        fprintf(stderr, "usage: pc_sputest\n");
        return 2;
    }
    test_adpcm_nibbles();
    test_adpcm_shifts();
    test_adpcm_filters();
    test_adpcm_reference();
    test_ram();
    test_voice_loop_repeat();
    test_voice_end_mute();
    test_voice_pitch();
    test_voice_masks();
    test_voice_bounds();
    test_mix_two_voices();
    test_mix_negative();
    test_mix_env_order();
    test_mix_clamp();
    test_mix_main();
    test_mix_cd();
    test_mix_cd_ring();
    test_mix_reverb();
    test_mix_empty();
    test_sweep_linear();
    test_sweep_exponential();
    test_sweep_voice();
    test_determinism();
    test_mix_determinism();
    test_ps1ram_untouched();
    if (n_failed) {
        printf("pc-sputest: FAIL (%d of %d checks)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-sputest: PASS (%d checks)\n", n_checks);
    return 0;
}
