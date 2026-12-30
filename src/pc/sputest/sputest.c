/* Test of the software SPU core (`make pc-test`, `make pc-san-test`; docs/pc-port/software-spu-d9.md, "Software SPU (D9)"; D9 step S3). No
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
    EQ(st.envx, PC_SPU_ENV_MAX);    /* ADSR words 0: attack, decay to 800h, then sustain climbs back to the top */
    EQ(got[0], 0);
    EQ(got[27], 0);
    for (; t < 3 * 28 + 8; t++) {
        got[t] = step0(3);
        if (t == 3 * 28 - 1) {
            st = pc_spu_voice_state(3);
            EQ(st.current, 0x1010); /* C left: back to B */
            EQ(st.endx, 1);
            EQ(st.phase, PC_SPU_PHASE_SUSTAIN); /* the loop does not touch the envelope */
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
 * the envelope ends on the next tick (phase OFF, out[1] zero) while the voice keeps decoding. */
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

/* R-Q3 disc v3 (docs/sound-d9-reverb.md). The native API applies KON immediately;
 * align the sample grid with the observed attack peak at guest poll +4 (native tick 3).
 * Check the terminal transition itself in native ticks as well as the console poll rows. */
static void test_voice_console_terminal_readback(void) {
    const PcSpuVoice voice = {
        .set = PC_SPU_SET_ALL,
        .vol_l = 0x2000,
        .vol_r = 0x2000,
        .pitch = 0x1000,
        .start = 0x2000,
        .repeat = 0x2000,
        .adsr1 = 0x000f,
        .adsr2 = 0x1fc0,
    };
    u8 blocks[2][PC_SPU_BLOCK_BYTES];
    u8 nibbles[PC_SPU_BLOCK_SAMPLES];
    int16_t out[2];

    pc_spu_reset();
    for (int i = 0; i < PC_SPU_BLOCK_SAMPLES; i++) {
        nibbles[i] = i % 2 == 0 ? 1 : 7;
    }
    make_block(blocks[0], 4, 0, 0, nibbles);
    make_block(blocks[1], 4, 0, PC_SPU_FLAG_END, nibbles);
    EQ(pc_spu_write(voice.start, blocks, sizeof(blocks)), 0);
    EQ(pc_spu_voice_set(0, &voice), 0);
    pc_spu_key_on(1);
    EQ(pc_spu_voice_state(0).endx, 0);
    EQ(pc_spu_voice_state(0).envx, 0);

    for (int ticks = 1; ticks <= 2047; ticks++) {
        const int end = 2 * PC_SPU_BLOCK_SAMPLES;
        const int offset = ticks + 1;
        const s32 renderedEnv = pc_spu_voice_step(0, out);
        const PcSpuVoiceState state = pc_spu_voice_state(0);

        if (ticks == end) {
            EQ(renderedEnv, 0x3fff);
            EQ(state.endx, 1);
            EQ(state.envx, 0);
        }
        if (ticks == end + 1) {
            EQ(renderedEnv, 0);
            EQ(out[1], 0);
        }
        if ((offset <= 128 && offset % 4 == 0) || offset % 256 == 0) {
            check_eq(state.endx, offset >= 60, "R-Q3 ENDX at guest sample offset", offset);
            check_eq(state.envx, offset == 4 ? 0x7fff : offset < 60 ? 0x3fff : 0,
                     "R-Q3 ENVX at guest sample offset", offset);
        }
    }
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
    EQ(pc_spu_voice_state(0).phase, PC_SPU_PHASE_SUSTAIN);    /* ADSR words 0: 3 ticks of attack, 4 of decay to 7FFh */
    pc_spu_voice_step(5, (int16_t[2]){0, 0});              /* linear release shift 0: -4000h, from 7FFh to zero */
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
/* ---- the ADSR envelope: an independent reference ------------------------------------------------------------------------- */

/* Where each phase's rate sits in its word (psx-spx "SPU Volume and ADSR Generator"), as bit positions in the word with bit 16
 * set and bit 17 clear: a field at 16 reads 1 (decay's fixed exponential mode, its and release's fixed decrease), at 17 reads
 * 0 (attack's fixed increase, the step of 0 that gives decay and release their "fixed -8"). */
typedef struct RefField {
    int word;           /* 0 = ADSR1, 1 = ADSR2 */
    int exp_bit, dec_bit, shift_lo, shift_bits, step_lo;
} RefField;

static const RefField ref_fields[5] = {
    [PC_SPU_PHASE_ATTACK] = {0, 15, 17, 10, 5, 8},
    [PC_SPU_PHASE_DECAY] = {0, 16, 16, 4, 4, 17},
    [PC_SPU_PHASE_SUSTAIN] = {1, 15, 14, 8, 5, 6},
    [PC_SPU_PHASE_RELEASE] = {1, 5, 16, 0, 5, 17},
};

typedef struct RefEnv {
    int phase;
    int64_t level, acc;
} RefEnv;

static void ref_on(RefEnv *e) {
    e->phase = PC_SPU_PHASE_ATTACK;
    e->level = 0;
    e->acc = 0;
}

static void ref_off(RefEnv *e) {
    if (e->phase != PC_SPU_PHASE_RELEASE && e->phase != PC_SPU_PHASE_OFF) {
        e->phase = PC_SPU_PHASE_RELEASE;
        e->acc = 0;
    }
}

/* One tick: the level moves by `delta` each time the accumulator passes 8000h. Rates (shift s, step k): delta 7 - k up or
 * k - 8 down, times 2^(11 - s) below shift 11; above, the accumulator gains 8000h / 2^(s - 11) a tick (at least 1). The
 * exponential increase over 6000h slows by 4 (shift 10: half the delta, half the gain); the exponential decrease scales the
 * delta by level / 8000h, rounded down. Never stepping: attack and sustain with shift and step all ones, decay and release
 * with shift 1Fh. The [A] choices of docs/pc-port.md: the accumulator restarts at each phase, and the phase changes are
 * tested against the phase that supplied the step. */
static void ref_tick(RefEnv *e, u16 adsr1, u16 adsr2) {
    const RefField *f;
    u32 w;
    int phase = e->phase;
    int exp, dec, shift, k, never;
    int64_t delta, gain;

    if (e->phase == PC_SPU_PHASE_OFF) {
        return;
    }
    f = &ref_fields[e->phase];
    w = (u32)(f->word ? adsr2 : adsr1) | 0x10000u;
    exp = (int)(w >> f->exp_bit) & 1;
    dec = (int)(w >> f->dec_bit) & 1;
    shift = (int)(w >> f->shift_lo) & ((1 << f->shift_bits) - 1);
    k = (int)(w >> f->step_lo) & 3;
    never = f->step_lo == 17 ? shift == 31 : shift == 31 && k == 3;
    if (!never) {
        delta = dec ? k - 8 : 7 - k;
        gain = 0x8000;
        if (shift < 11) {
            delta *= (int64_t)1 << (11 - shift);
        } else {
            gain = 0x8000 / ((int64_t)1 << (shift - 11));
        }
        if (exp && !dec && e->level > 0x6000) {
            if (shift < 10) {
                delta /= 4;
            } else if (shift == 10) {
                delta /= 2;
                gain /= 2;
            } else {
                gain /= 4;
            }
        }
        if (exp && dec) {
            delta = floor_div(delta * e->level, 0x8000);
        }
        e->acc += gain > 0 ? gain : 1;
        if (e->acc >= 0x8000) {
            e->acc -= 0x8000;
            e->level += delta;
            e->level = e->level < 0 ? 0 : e->level > 0x7FFF ? 0x7FFF : e->level;
        }
    }
    if (phase == PC_SPU_PHASE_ATTACK && e->level == 0x7FFF) {
        e->phase = PC_SPU_PHASE_DECAY;
        e->acc = 0;
    }
    if (phase == PC_SPU_PHASE_DECAY && e->level <= 0x800 * (1 + (adsr1 & 15))) {
        e->phase = PC_SPU_PHASE_SUSTAIN;
        e->acc = 0;
    }
    if (phase == PC_SPU_PHASE_RELEASE && e->level == 0) {
        e->phase = PC_SPU_PHASE_OFF;
        e->acc = 0;
    }
}

/* ---- the ADSR envelope: hand-worked cases -------------------------------------------------------------------------------- */

/* Voice v from `start` (pitch 1000h) with the ADSR words a1/a2, keyed on. */
static void env_voice_at(int v, u32 start, u16 a1, u16 a2) {
    PcSpuVoice p;

    set_voice(v, start, 0, 0x1000);
    memset(&p, 0, sizeof(p));
    p.set = PC_SPU_SET_ADSR;
    p.adsr1 = a1;
    p.adsr2 = a2;
    EQ(pc_spu_voice_set(v, &p), 0);
    pc_spu_key_on(1u << v);
}

/* The same on silence (sound RAM zero after pc_spu_reset: normal blocks only, so no Loop End to end the envelope) */
static void env_voice(int v, u16 a1, u16 a2) {
    env_voice_at(v, 0x40000, a1, a2);
}

static void env_steps(int v, int n) {
    int16_t out[2];

    while (n-- > 0) {
        pc_spu_voice_step(v, out);
    }
}

/* Ticks until voice v leaves `phase` (at most max; max + 1 if it never does) */
static int env_ticks_in(int v, int phase, int max) {
    int t;

    for (t = 1; t <= max; t++) {
        env_steps(v, 1);
        if (pc_spu_voice_state(v).phase != phase) {
            return t;
        }
    }
    return max + 1;
}

/* Steps voice v while its level is above `level` (at most max ticks, so a broken envelope fails rather than hangs); returns
 * the level before the last step (-1 if no step was taken) */
static int env_steps_above(int v, int level, int max) {
    int prev = -1;

    while (max-- > 0 && pc_spu_voice_state(v).envx > level) {
        prev = pc_spu_voice_state(v).envx;
        env_steps(v, 1);
    }
    return prev;
}

#define ENVX(v) pc_spu_voice_state(v).envx
#define PHASE(v) pc_spu_voice_state(v).phase

/* ADSR1 field values: attack rate (shift << 2 | step) at bits 14-8, the exponential bit 15, decay shift 7-4, sustain level
 * 3-0. ADSR2: the sustain mode bit 15, the decrease bit 14, its rate at 12-6, the release mode bit 5, its shift 4-0. */
#define A1(exp, rate, decay, sl) ((u16)((exp) << 15 | (rate) << 8 | (decay) << 4 | (sl)))
#define A2(exp, dec, rate, rexp, rshift) ((u16)((exp) << 15 | (dec) << 14 | (rate) << 6 | (rexp) << 5 | (rshift)))

/* Attack. Linear rate 00h: +3800h (7 << 11) a tick, 3800h, 7000h, 7FFFh (clamped): 3 ticks, and with the sustain level 15
 * (8000h) decay still gets its own tick. Linear rate 2Ch (shift 11, step 0): +7 a tick, 32767 = 7 * 4681 ticks.
 * Exponential rate 00h: 3800h, 7000h, then over 6000h a quarter step, +E00h: 7E00h, 7FFFh = 4 ticks. Exponential rate 2Ch: +7 a tick to 24577 (tick 3511, the first level over 6000h), then +7 every 4 ticks (the increment quartered):
 * 24584 at tick 3515, the top after (32767 - 24577) / 7 rounded up = 1170 more steps, tick 8191. Exponential rate 28h (shift
 * 10): +14 a tick to 24584 (tick 1756), then +7 every 2 ticks: 1169 steps, tick 4094. The slowest rate that steps, 7Eh
 * (shift 31, step 2): the increment 8000h >> 20 is raised to 1, so +5 at tick 32768. Rate 7Fh never steps, in either mode. */
static void test_env_attack(void) {
    pc_spu_reset();
    env_voice(0, A1(0, 0x00, 0, 15), 0);
    EQ(env_ticks_in(0, PC_SPU_PHASE_ATTACK, 10), 3);
    EQ(ENVX(0), 0x7FFF);
    EQ(PHASE(0), PC_SPU_PHASE_DECAY);

    env_voice(0, A1(0, 0x00, 0, 15), 0);
    env_steps(0, 1);
    EQ(ENVX(0), 0x3800);
    env_steps(0, 1);
    EQ(ENVX(0), 0x7000);

    env_voice(0, A1(0, 0x2C, 0, 15), 0);
    env_steps(0, 100);
    EQ(ENVX(0), 700);
    EQ(env_ticks_in(0, PC_SPU_PHASE_ATTACK, 10000) + 100, 4681);
    EQ(ENVX(0), 0x7FFF);

    env_voice(0, A1(1, 0x00, 0, 15), 0);
    env_steps(0, 3);
    EQ(ENVX(0), 0x7E00);
    EQ(env_ticks_in(0, PC_SPU_PHASE_ATTACK, 10) + 3, 4);

    env_voice(0, A1(1, 0x2C, 0, 15), 0);
    env_steps(0, 3511);
    EQ(ENVX(0), 24577);
    env_steps(0, 3);
    EQ(ENVX(0), 24577);
    env_steps(0, 1);
    EQ(ENVX(0), 24584);
    EQ(env_ticks_in(0, PC_SPU_PHASE_ATTACK, 10000) + 3515, 8191);

    env_voice(0, A1(1, 0x28, 0, 15), 0);
    env_steps(0, 1756);
    EQ(ENVX(0), 24584);
    env_steps(0, 1);
    EQ(ENVX(0), 24584);
    env_steps(0, 1);
    EQ(ENVX(0), 24591);
    EQ(env_ticks_in(0, PC_SPU_PHASE_ATTACK, 10000) + 1758, 4094);

    env_voice(0, A1(0, 0x7E, 0, 15), 0);
    env_steps(0, 32767);
    EQ(ENVX(0), 0);
    env_steps(0, 1);
    EQ(ENVX(0), 5);
    EQ(PHASE(0), PC_SPU_PHASE_ATTACK);

    env_voice(0, A1(0, 0x7F, 0, 15), 0);
    env_steps(0, 70000);
    EQ(ENVX(0), 0);
    EQ(PHASE(0), PC_SPU_PHASE_ATTACK);
    env_voice(0, A1(1, 0x7F, 0, 15), 0);
    env_steps(0, 70000);
    EQ(ENVX(0), 0);
    EQ(PHASE(0), PC_SPU_PHASE_ATTACK);
}

/* Decay (exponential, step -8) and the sustain level (N + 1) * 800h. Shift 0: the delta is -16384 * level / 8000h rounded
 * down, so 7FFFh, 3FFFh, 1FFFh, FFFh, 7FFh: 4 ticks to sustain level 0 (800h), 1 to level 7 (4000h: 3FFFh is below it), 2 to
 * level 3 (2000h). Shift 15 (the slowest): -8 every 16 ticks while the level is over 7000h, so sustain level 14 (7800h) is
 * passed after 256 steps (32767 - 2048 = 30719 = 77FFh), 4096 ticks. Shift 11 with level 0: -1 a tick once the level is
 * 4096 or less, so it lands on 800h exactly, the tick it turns to sustain (the test is level <= sustain level); at 801h it
 * is still decay. Level 15 still takes one decay step after attack ends (R-Q3 disc v3). */
static void test_env_decay(void) {
    static const struct {
        int sl, ticks;
        u16 envx;
    } shift0[] = {{0, 4, 0x07FF}, {7, 1, 0x3FFF}, {3, 2, 0x1FFF}, {1, 3, 0x0FFF}};
    size_t i;

    pc_spu_reset();
    for (i = 0; i < sizeof(shift0) / sizeof(shift0[0]); i++) {
        env_voice(1, A1(0, 0x00, 0, shift0[i].sl), A2(0, 0, 0x7F, 0, 0));
        EQ(env_ticks_in(1, PC_SPU_PHASE_ATTACK, 10), 3);
        EQ(PHASE(1), PC_SPU_PHASE_DECAY);
        EQ(env_ticks_in(1, PC_SPU_PHASE_DECAY, 100), shift0[i].ticks);
        EQ(PHASE(1), PC_SPU_PHASE_SUSTAIN);
        EQ(ENVX(1), shift0[i].envx);
    }

    env_voice(1, A1(0, 0x00, 15, 14), A2(0, 0, 0x7F, 0, 0));
    env_steps(1, 3 + 15);
    EQ(ENVX(1), 0x7FFF);
    env_steps(1, 1);
    EQ(ENVX(1), 0x7FF7);
    EQ(env_ticks_in(1, PC_SPU_PHASE_DECAY, 10000) + 16, 4096);
    EQ(ENVX(1), 0x77FF);

    env_voice(1, A1(0, 0x00, 11, 0), A2(0, 0, 0x7F, 0, 0));
    env_steps(1, 3);
    env_steps_above(1, 0x801, 40000);
    EQ(ENVX(1), 0x801);
    EQ(PHASE(1), PC_SPU_PHASE_DECAY);
    env_steps(1, 1);
    EQ(ENVX(1), 0x800);
    EQ(PHASE(1), PC_SPU_PHASE_SUSTAIN);

    env_voice(1, A1(0, 0x00, 0, 15), A2(0, 0, 0x7F, 0, 0));
    env_steps(1, 3);
    EQ(PHASE(1), PC_SPU_PHASE_DECAY);
    EQ(ENVX(1), 0x7FFF);
    env_steps(1, 1);
    EQ(PHASE(1), PC_SPU_PHASE_SUSTAIN);
    EQ(ENVX(1), 0x3FFF);
}

/* Sustain holds until key off. From 7FFh (attack rate 0, decay shift 0, level 0: sustain from tick 7): linear increase rate
 * 0 +3800h, 3FFFh, 77FFh, then the top, where it stays; linear decrease rate 0 (-8 << 11 = -4000h) to zero at once, where
 * it stays. From the top (level 15 and decay shift 15: sustain from tick 4), the exponential decrease rate 0 halves the level (delta -16384 *
 * level / 8000h, rounded down): 15 ticks to zero; shift 11 takes -8 at the top (the 6000h knee is the increase's alone).
 * Rate 7Fh never steps, in every mode. */
static void test_env_sustain(void) {
    int m;

    pc_spu_reset();
    env_voice(2, A1(0, 0, 0, 0), A2(0, 0, 0x00, 0, 0));
    env_steps(2, 7);
    EQ(ENVX(2), 0x7FF);
    EQ(PHASE(2), PC_SPU_PHASE_SUSTAIN);
    env_steps(2, 1);
    EQ(ENVX(2), 0x3FFF);
    env_steps(2, 1);
    EQ(ENVX(2), 0x77FF);
    env_steps(2, 1);
    EQ(ENVX(2), 0x7FFF);
    env_steps(2, 1000);
    EQ(ENVX(2), 0x7FFF);
    EQ(PHASE(2), PC_SPU_PHASE_SUSTAIN);

    env_voice(2, A1(0, 0, 0, 0), A2(0, 1, 0x00, 0, 0));
    env_steps(2, 8);
    EQ(ENVX(2), 0);
    env_steps(2, 1000);
    EQ(ENVX(2), 0);
    EQ(PHASE(2), PC_SPU_PHASE_SUSTAIN);

    env_voice(2, A1(0, 0, 15, 15), A2(1, 1, 0x00, 0, 0));
    env_steps(2, 5);
    EQ(ENVX(2), 0x3FFF);
    env_steps(2, 13);
    EQ(ENVX(2), 1);
    env_steps(2, 1);
    EQ(ENVX(2), 0);
    EQ(PHASE(2), PC_SPU_PHASE_SUSTAIN);

    env_voice(2, A1(0, 0, 15, 15), A2(1, 1, 0x2C, 0, 0));
    env_steps(2, 5);
    EQ(ENVX(2), 0x7FF7);

    for (m = 0; m < 4; m++) {
        env_voice(2, A1(0, 0, 0, 0), A2(m >> 1, m & 1, 0x7F, 0, 0));
        env_steps(2, 7 + 70000);
        EQ(ENVX(2), 0x7FF);
        EQ(PHASE(2), PC_SPU_PHASE_SUSTAIN);
    }
}

/* Release from the top (sustain never steps: key off at tick 3). Linear shift 0: -4000h a tick, 3FFFh, 0: then off.
 * Exponential shift 0: the level halves, rounded down, 15 ticks from 7FFFh to zero. Exponential shift 11: -8 at the top,
 * and below 4097 a step of -1 (floor(-8 * 4096 / 8000h) = -1; at 4097 it is -2), so the last steps are 2, 1, 0 [A] (with
 * rounding toward zero a level under 4096 would never fall). Linear shift 1Eh (the slowest): -8 at tick 32768. Shift 1Fh
 * never steps, in either mode. */
static void test_env_release(void) {
    int x;

    pc_spu_reset();
    env_voice(3, A1(0, 0, 0, 15), A2(0, 0, 0x7F, 0, 0));
    env_steps(3, 3);
    pc_spu_key_off(1u << 3);
    EQ(PHASE(3), PC_SPU_PHASE_RELEASE);
    EQ(env_ticks_in(3, PC_SPU_PHASE_RELEASE, 10), 2);
    EQ(PHASE(3), PC_SPU_PHASE_OFF);
    EQ(ENVX(3), 0);

    env_voice(3, A1(0, 0, 0, 15), A2(0, 0, 0x7F, 1, 0));
    env_steps(3, 3);
    pc_spu_key_off(1u << 3);
    env_steps(3, 1);
    EQ(ENVX(3), 0x3FFF);
    EQ(env_ticks_in(3, PC_SPU_PHASE_RELEASE, 100) + 1, 15);

    env_voice(3, A1(0, 0, 0, 15), A2(0, 0, 0x7F, 1, 11));
    env_steps(3, 3);
    pc_spu_key_off(1u << 3);
    env_steps(3, 1);
    EQ(ENVX(3), 0x7FF7);
    x = env_steps_above(3, 4096, 40000);
    EQ(x - ENVX(3), 2);             /* the last step from above 4096 is still -2: floor(-8 * 4097 / 8000h) */
    x = ENVX(3);
    EQ(env_ticks_in(3, PC_SPU_PHASE_RELEASE, 5000), x);    /* then -1 a tick: x ticks to zero */
    EQ(ENVX(3), 0);
    EQ(PHASE(3), PC_SPU_PHASE_OFF);

    env_voice(3, A1(0, 0, 0, 15), A2(0, 0, 0x7F, 1, 11));
    env_steps(3, 3);
    pc_spu_key_off(1u << 3);
    env_steps_above(3, 2, 40000);
    EQ(ENVX(3), 2);
    env_steps(3, 1);
    EQ(ENVX(3), 1);
    EQ(PHASE(3), PC_SPU_PHASE_RELEASE);
    env_steps(3, 1);
    EQ(ENVX(3), 0);
    EQ(PHASE(3), PC_SPU_PHASE_OFF);

    env_voice(3, A1(0, 0, 0, 15), A2(0, 0, 0x7F, 0, 0x1E));
    env_steps(3, 3);
    pc_spu_key_off(1u << 3);
    env_steps(3, 32767);
    EQ(ENVX(3), 0x7FFF);
    env_steps(3, 1);
    EQ(ENVX(3), 0x7FF7);

    for (x = 0; x < 2; x++) {
        env_voice(3, A1(0, 0, 0, 15), A2(0, 0, 0x7F, x, 0x1F));
        env_steps(3, 3);
        pc_spu_key_off(1u << 3);
        env_steps(3, 70000);
        EQ(ENVX(3), 0x7FFF);
        EQ(PHASE(3), PC_SPU_PHASE_RELEASE);
    }
}

/* Key off in each phase: release starts from the current level with a fresh counter (linear shift 11: -8 a tick; shift 13:
 * -8 every 4 ticks). In attack at 700 (rate 2Ch, 100 ticks): 692, zero after 88 ticks (700 / 8 rounded up). In decay
 * (shift 15, one step at tick 19: 7FF7h): 7FEFh. In release a second key off does not restart the counter: shift 13 keyed
 * off twice, 2 ticks apart, still steps on the 4th tick. In off nothing changes; key on restarts attack from zero. */
static void test_env_key_off(void) {
    pc_spu_reset();
    env_voice(4, A1(0, 0x2C, 0, 15), A2(0, 0, 0x7F, 0, 11));
    env_steps(4, 100);
    EQ(PHASE(4), PC_SPU_PHASE_ATTACK);
    pc_spu_key_off(1u << 4);
    EQ(PHASE(4), PC_SPU_PHASE_RELEASE);
    EQ(ENVX(4), 700);
    env_steps(4, 1);
    EQ(ENVX(4), 692);
    EQ(env_ticks_in(4, PC_SPU_PHASE_RELEASE, 1000) + 1, 88);
    EQ(PHASE(4), PC_SPU_PHASE_OFF);

    env_voice(4, A1(0, 0x00, 15, 0), A2(0, 0, 0x7F, 0, 11));
    env_steps(4, 3 + 16);
    EQ(PHASE(4), PC_SPU_PHASE_DECAY);
    EQ(ENVX(4), 0x7FF7);
    pc_spu_key_off(1u << 4);
    env_steps(4, 1);
    EQ(ENVX(4), 0x7FEF);
    EQ(PHASE(4), PC_SPU_PHASE_RELEASE);

    env_voice(4, A1(0, 0x00, 15, 15), A2(0, 0, 0x7F, 0, 13));
    env_steps(4, 4);
    EQ(PHASE(4), PC_SPU_PHASE_SUSTAIN);
    pc_spu_key_off(1u << 4);
    env_steps(4, 2);
    pc_spu_key_off(1u << 4);
    env_steps(4, 1);
    EQ(ENVX(4), 0x7FFF);
    env_steps(4, 1);
    EQ(ENVX(4), 0x7FF7);

    env_voice(4, A1(0, 0x00, 0, 15), A2(0, 0, 0x7F, 0, 0));
    env_steps(4, 3);
    pc_spu_key_off(1u << 4);
    env_steps(4, 2);
    EQ(PHASE(4), PC_SPU_PHASE_OFF);
    pc_spu_key_off(1u << 4);
    env_steps(4, 1);
    EQ(PHASE(4), PC_SPU_PHASE_OFF);
    EQ(ENVX(4), 0);
    pc_spu_key_on(1u << 4);
    EQ(PHASE(4), PC_SPU_PHASE_ATTACK);
    EQ(ENVX(4), 0);
    env_steps(4, 1);
    EQ(ENVX(4), 0x3800);

    /* key on in release (shift 1Fh, never steps) restarts attack from zero too */
    env_voice(4, A1(0, 0x2C, 0, 15), A2(0, 0, 0x7F, 0, 0x1F));
    env_steps(4, 10);
    pc_spu_key_off(1u << 4);
    pc_spu_key_on(1u << 4);
    EQ(PHASE(4), PC_SPU_PHASE_ATTACK);
    EQ(ENVX(4), 0);
}

/* Flag code 1 in release with the shift that never steps: the level is set to zero, so the next tick ends it anyway. */
static void test_env_end_mute_never(void) {
    u8 b[16];

    pc_spu_reset();
    make_block1(b, 0, 0, PC_SPU_FLAG_END, 0, -1, 0);
    put_block(0x3000, b);
    env_voice_at(5, 0x3000, A1(0, 0x00, 0, 15), A2(0, 0, 0x7F, 0, 0x1F));
    env_steps(5, 3);
    pc_spu_key_off(1u << 5);
    env_steps(5, 24);
    EQ(ENVX(5), 0x7FFF);
    EQ(PHASE(5), PC_SPU_PHASE_RELEASE);
    env_steps(5, 1);                /* leaving the block: code 1 */
    EQ(ENVX(5), 0);
    EQ(PHASE(5), PC_SPU_PHASE_RELEASE);
    env_steps(5, 1);
    EQ(PHASE(5), PC_SPU_PHASE_OFF);
}

/* out[1] is out[0] times the level, / 8000h rounded down, with the level of the same tick (the envelope ticks first): on
 * samples of +28672 and -28672 (shift 0, nibbles 7 and 9) under a linear attack, rate 2Ch (+7 a tick). At level 0 it is 0;
 * at the top it is out[0] * 7FFFh >> 15. */
static void test_env_out(void) {
    u8 b[16];
    int16_t out[2];
    RefEnv ref;
    u32 a;
    int t, nonzero = 0, bad = 0;

    pc_spu_reset();
    for (a = 0; a < 16; a++) {
        make_block1(b, 0, 0, 0, (a & 1) ? 9 : 7, -1, 0);
        put_block(0x1000 + a * 16, b);
    }
    env_voice_at(6, 0x1000, A1(0, 0x2C, 0, 15), A2(0, 0, 0x7F, 0, 0));
    ref_on(&ref);
    for (t = 0; t < 16 * 28; t++) {
        pc_spu_voice_step(6, out);
        ref_tick(&ref, A1(0, 0x2C, 0, 15), A2(0, 0, 0x7F, 0, 0));
        bad += ENVX(6) != ref.level;
        bad += out[1] != floor_div((int64_t)out[0] * ref.level, 0x8000);
        nonzero += out[1] != 0;
    }
    EQ(bad, 0);
    EQ(nonzero > 16 * 28 / 2, 1);   /* the test saw real products, of both signs (the blocks alternate) */

    env_voice_at(6, 0x1000, A1(0, 0x7F, 0, 15), 0);
    for (t = 0; t < 60; t++) {
        pc_spu_voice_step(6, out);
        bad += out[1] != 0;
    }
    EQ(bad, 0);

    env_voice_at(6, 0x1000, A1(0, 0x00, 15, 15), A2(0, 0, 0x7F, 0, 0));
    for (t = 0; t < 60; t++) {
        pc_spu_voice_step(6, out);
        if (t >= 2) {
            bad += out[1] != (int16_t)floor_div((int64_t)out[0] * 0x7FFF, 0x8000);
        }
    }
    EQ(bad, 0);
}

/* ---- the ADSR envelope: every rate against the reference ----------------------------------------------------------------- */

/* Voice 8 and the reference, keyed on together, key off at tick koff (-1: never), n ticks: the first tick whose ENVX or phase
 * differs (-1 if none), then the final level and phase. */
static void env_sweep_one(u16 a1, u16 a2, int koff, int n) {
    RefEnv ref;
    int t, first = -1;

    env_voice(8, a1, a2);
    ref_on(&ref);
    for (t = 0; t < n; t++) {
        PcSpuVoiceState st;

        if (t == koff) {
            pc_spu_key_off(1u << 8);
            ref_off(&ref);
        }
        env_steps(8, 1);
        ref_tick(&ref, a1, a2);
        st = pc_spu_voice_state(8);
        if (first < 0 && (st.envx != ref.level || st.phase != ref.phase)) {
            first = t;
        }
    }
    EQ(first, -1);
    EQ(ENVX(8), ref.level);
    EQ(PHASE(8), ref.phase);
}

/* The ticks a rate is followed for: 4096, plus two steps' worth for the slow rates (a step every 2^(shift - 11) ticks, at
 * most 32768 once the increment is raised to 1) */
static int env_sweep_len(int shift) {
    return 4096 + (shift > 11 ? 2 << (shift - 11 > 15 ? 15 : shift - 11) : 0);
}

static void test_env_sweep(void) {
    int rate, e, d, sl;

    pc_spu_reset();
    for (e = 0; e < 2; e++) {
        for (rate = 0; rate < 128; rate++) {
            env_sweep_one(A1(e, rate, 0, 15), 0, -1, env_sweep_len(rate >> 2));
        }
    }
    for (d = 0; d < 16; d++) {
        for (sl = 0; sl < 16; sl += 5) {
            env_sweep_one(A1(0, 0, d, sl), A2(0, 0, 0x7F, 0, 0), -1, env_sweep_len(d));
        }
    }
    for (e = 0; e < 4; e++) {
        for (rate = 0; rate < 128; rate++) {
            /* increase from 7FFh (sustain level 0), decrease from the top (level 15) */
            env_sweep_one(A1(0, 0, 0, (e & 1) ? 15 : 0), A2(e >> 1, e & 1, rate, 0, 0), -1, env_sweep_len(rate >> 2));
        }
    }
    for (e = 0; e < 2; e++) {
        for (rate = 0; rate < 32; rate++) {
            env_sweep_one(A1(0, 0, 0, 15), A2(0, 0, 0x7F, e, rate), 3, env_sweep_len(rate));
            env_sweep_one(A1(0, 0x2C, 0, 15), A2(0, 0, 0x7F, e, rate), 500, env_sweep_len(rate));   /* from 3500 */
        }
    }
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
        PcSpuReverb r = { 5, -0x4000, 0x7FFF, ALL_VOICES, 0 };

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
 * and then by the volume gives -998 and 999. The envelope (adsr.c) is held at 7FFFh by its ADSR words: ADSR1 00FFh attacks
 * linearly at shift 0, step 7 (+3800h a tick: 3800h, 7000h, then 7FFFh on tick 3), sustain level (15 + 1) * 800h = 8000h,
 * and decay shift 15 holds 7FFFh on tick 4 before sustain. ADSR2 1FC0h is sustain rate 7Fh, which never steps. */
#define ENV_ORDER_ADSR1 0x00FF
#define ENV_ORDER_ADSR2 0x1FC0
static void test_mix_env_order(void) {
    u8 b[16];
    int16_t o[2], frames[5][2];
    PcSpuVoice p;
    s32 env = 0;
    int t;

    pc_spu_reset();
    make_block1(b, 0, 0, PC_SPU_FLAG_START | PC_SPU_FLAG_END | PC_SPU_FLAG_REPEAT, 0, 0, 3);
    put_block(BLK_HIGH, b);
    memset(&p, 0, sizeof(p));
    p.set = PC_SPU_SET_ALL;
    p.vol_l = p.vol_r = 0x3FFF;
    p.pitch = 0x0CA0;
    p.start = p.repeat = BLK_HIGH;
    p.adsr1 = ENV_ORDER_ADSR1;
    p.adsr2 = ENV_ORDER_ADSR2;
    EQ(pc_spu_voice_set(5, &p), 0);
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
    p.adsr1 = ENV_ORDER_ADSR1;
    p.adsr2 = ENV_ORDER_ADSR2;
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

/* The CD queue as a ring (F = PC_SPU_CD_FIFO_FRAMES; F = 4096 gives the original 4000 / 3000 figures): F - 96 frames in, a
 * 3000-frame prefix drained, then 3000 more and an overfill of 200 (96 taken) that wrap past the ring's end; the F queued frames
 * come out in order through the boundary, then silence. A reset with frames queued empties the queue, and the next input plays
 * from its first frame. */
static void test_mix_cd_ring(void) {
    const u32 f = PC_SPU_CD_FIFO_FRAMES;

    pc_spu_reset();
    pc_spu_main_volume(0x3FFF, 0x3FFF);
    fifo_feed(0, f - 96u, f - 96u);
    EQ(fifo_drain(0, 3000, 0), -1);
    EQ(pc_spu_cd_queued(), f - 3096u);
    fifo_feed(f - 96u, 3000, 3000);         /* writes F - 96..F - 1, then 0..2903 */
    fifo_feed(f + 2904u, 200, 96);
    EQ(pc_spu_cd_queued(), f);
    EQ(fifo_drain(3000, f, 50), -1);        /* reads 3000..F - 1, 0..2999, then dry */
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

/* The reverb settings: stored and read back (EON masked to the 24 voices), cleared by reset; with the master enable clear and a
 * zero work area the render is the dry one. */
static void test_mix_reverb(void) {
    MixScene s = scene_two;
    PcSpuReverb r = { 3, -100, 200, 0xFFFFFFFFu, 0 };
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

/* ---- the reverb unit (D9 S14): vectors from tools/pc/spu_reverb_ref.py ------------------------------------------------- */

#include "reverb_vectors.h"

/* The 44,100 Hz input of a vector's stimulus (the reference's own generator) */
static void reverb_stimulus(int kind, int n, u32 *seed, s32 *left, s32 *right) {
    *left = *right = 0;
    if (kind == RV_IMPULSE_L) {
        *left = n == 0 ? 0x4000 : 0;
    } else if (kind == RV_IMPULSE_R) {
        *right = n == 1 ? 0x4000 : 0;
    } else {
        *seed = *seed * 1103515245u + 12345u;
        *left = (int16_t)(u16)(*seed >> 8);
        *right = (int16_t)(u16)(*seed >> 14);
    }
}

static void reverb_start(u32 mode, int vol_l, int vol_r, u32 on_mask, u32 enable) {
    PcSpuReverb r;

    pc_spu_reset();
    r.mode = mode;
    r.vol_l = (int16_t)vol_l;
    r.vol_r = (int16_t)vol_r;
    r.on_mask = on_mask;
    r.enable = enable;
    pc_spu_reverb_set(&r);
}

/* Every vector: the first RV_HEAD non-silent frames and a digest of all RV_FRAMES stereo frames against the Python reference. */
static void test_reverb_vectors(void) {
    unsigned i;

    for (i = 0; i < sizeof(reverb_vectors) / sizeof(reverb_vectors[0]); i++) {
        const ReverbVector *t = &reverb_vectors[i];
        uint64_t digest = 0xCBF29CE484222325ull;
        u32 seed = 7;
        int first = -1;
        int n, b;

        reverb_start(t->mode, t->vol_l, t->vol_r, ALL_VOICES, 1);
        for (n = 0; n < RV_FRAMES; n++) {
            s32 left, right, wet[2];

            reverb_stimulus(t->stimulus, n, &seed, &left, &right);
            pc_spu_reverb_frame(left, right, wet);
            if (first < 0 && (wet[0] != 0 || wet[1] != 0)) {
                first = n;
            }
            if (first >= 0 && n - first < RV_HEAD) {
                EQ(wet[0], t->head[n - first][0]);
                EQ(wet[1], t->head[n - first][1]);
            }
            for (b = 0; b < 2; b++) {
                digest = (digest ^ (u8)(wet[b] & 0xFF)) * 0x100000001B3ull;
                digest = (digest ^ (u8)((wet[b] >> 8) & 0xFF)) * 0x100000001B3ull;
            }
        }
        EQ(first, t->first);
        EQ(digest, t->digest);
    }
}

/* Silence in, silence out, on every preset, and the work area stays zero; the types with no preset do nothing. */
static void test_reverb_silence(void) {
    static u8 area[PC_SPU_RAM_SIZE];
    u32 mode;
    u32 k;

    for (mode = 0; mode < PC_SPU_REVERB_MODES + 2; mode++) {
        int n;
        int any = 0;

        reverb_start(mode, 0x7FFF, 0x7FFF, ALL_VOICES, 1);
        EQ(pc_spu_reverb_active(), mode >= 1 && mode < PC_SPU_REVERB_MODES);
        for (n = 0; n < 20000; n++) {
            s32 wet[2];

            pc_spu_reverb_frame(0, 0, wet);
            any |= wet[0] | wet[1];
        }
        EQ(any, 0);
        EQ(pc_spu_read(0, area, PC_SPU_RAM_SIZE), 0);
        for (k = 0; k < PC_SPU_RAM_SIZE && area[k] == 0; k++) {
        }
        EQ(k, PC_SPU_RAM_SIZE);
    }
}

/* Reverb off is bit-identical to the dry render: scene_check compares against its independent dry model each time. */
/* The scene's voices keyed on again (before any render: the same start), so that they latch the reverb settings just stored. */
static void scene_rekey(const MixScene *s) {
    u32 mask = 0;
    int i;

    for (i = 0; i < s->n; i++) {
        mask |= 1u << s->voice[i].v;
    }
    pc_spu_key_on(mask);
}

static void test_reverb_off_dry(void) {
    static const struct { u32 mode; int vol; u32 on, enable; } off[] = {
        { 0, 0x4000, ALL_VOICES, 1 },       /* type 0 */
        { 2, 0, ALL_VOICES, 1 },            /* output volume 0 */
        { 2, 0x4000, 0, 1 },                /* no voice in EON */
        { 2, 0x4000, ALL_VOICES, 0 },       /* master off, zero work area */
    };
    static int16_t plain[MIX_FRAMES][2];
    unsigned i;

    scene_check(&scene_two);
    memcpy(plain, mix_got, sizeof(plain));
    for (i = 0; i < sizeof(off) / sizeof(off[0]); i++) {
        PcSpuReverb r;

        scene_apply(&scene_two);
        r.mode = off[i].mode;
        r.vol_l = r.vol_r = (int16_t)off[i].vol;
        r.on_mask = off[i].on;
        r.enable = off[i].enable;
        pc_spu_reverb_set(&r);
        scene_rekey(&scene_two);
        pc_spu_render(&mix_got[0][0], MIX_FRAMES);
        EQ(memcmp(plain, mix_got, sizeof(plain)), 0);
    }
}

/* The path through pc_spu_render, over a window longer than Studio Small's delay: an EON voice leaves the render dry until the
 * first echo can arrive and changes it after; a different EON voice gives a different result (only EON voices feed the unit). */
static void wet_render(u32 on_mask, int vol, int16_t (*out)[2], unsigned frames) {
    PcSpuReverb r;

    scene_apply(&scene_two);
    r.mode = 2;
    r.vol_l = r.vol_r = (int16_t)vol;
    r.on_mask = on_mask;
    r.enable = 1;
    pc_spu_reverb_set(&r);
    scene_rekey(&scene_two);
    pc_spu_render(&out[0][0], frames);
}

static void test_reverb_wet_path(void) {
    enum { FRAMES = 4096 };
    static int16_t plain[FRAMES][2], only0[FRAMES][2], only1[FRAMES][2];
    int f, c;
    int first = -1;

    wet_render(0, 0x4000, plain, FRAMES);
    wet_render(1u << scene_two.voice[0].v, 0x4000, only0, FRAMES);
    wet_render(1u << scene_two.voice[1].v, 0x4000, only1, FRAMES);
    for (f = 0; f < FRAMES && first < 0; f++) {
        for (c = 0; c < 2; c++) {
            if (only0[f][c] != plain[f][c]) {
                first = f;
            }
        }
    }
    EQ(first >= reverb_vectors[1].first - 8, 1);
    EQ(first >= 0 && first < FRAMES, 1);
    EQ(memcmp(only0, only1, sizeof(only0)) != 0, 1);
}

/* [R] the reverb send is latched at the key on's sample (voice.c; user ruling 2026-11-27): the voice's first frame after the
 * key on takes EON and SPUCNT bit 7, so a store between the key on and that frame counts; an EON bit set after that frame does
 * not send until the next key on, an EON bit cleared after it keeps sending (a key off too), and SPUCNT bit 7 clear then latches
 * no send. Each run is compared with wet_render's, whose EON is in place from the key on. */
static void latch_run(u32 eon_at_key, int enable_at_key, u32 eon_after, int key_off, int16_t (*out)[2], unsigned frames) {
    PcSpuReverb r;

    scene_apply(&scene_two);
    r.mode = 2;
    r.vol_l = r.vol_r = 0x4000;
    r.on_mask = eon_at_key;
    r.enable = (u32)enable_at_key;
    pc_spu_reverb_set(&r);
    scene_rekey(&scene_two);
    pc_spu_render(&out[0][0], 1);
    pc_spu_reverb_reg_write(PC_SPU_REG_SPUCNT, 0x80);
    pc_spu_reverb_reg_write(PC_SPU_REG_EON_LO, (u16)eon_after);
    pc_spu_reverb_reg_write(PC_SPU_REG_EON_HI, (u16)(eon_after >> 16));
    if (key_off) {
        pc_spu_key_off(1u << scene_two.voice[0].v);
    }
    pc_spu_render(&out[1][0], frames - 1);
}

static void test_reverb_send_latch(void) {
    enum { FRAMES = 4096 };
    static int16_t plain[FRAMES][2], only0[FRAMES][2], got[FRAMES][2];
    u32 v0 = 1u << scene_two.voice[0].v;
    PcSpuReverb r;

    wet_render(0, 0x4000, plain, FRAMES);
    wet_render(v0, 0x4000, only0, FRAMES);
    EQ(memcmp(plain, only0, sizeof(plain)) != 0, 1);
    /* EON set one frame after the key on: no send (the register holds the bit, the latch does not) */
    latch_run(0, 1, v0, 0, got, FRAMES);
    EQ(pc_spu_reverb_get().on_mask, v0);
    EQ(pc_spu_voice_send_mask(), 0);
    EQ(memcmp(got, plain, sizeof(got)), 0);
    /* ... until the next key on, which latches it at its sample */
    pc_spu_key_on(v0);
    EQ(pc_spu_voice_send_mask(), 0);
    EQ(pc_spu_voice_latch_sends(), v0);
    /* EON cleared after the key on's frame: the voice keeps sending */
    latch_run(v0, 1, 0, 0, got, FRAMES);
    EQ(pc_spu_voice_send_mask(), v0);
    EQ(memcmp(got, only0, sizeof(got)), 0);
    pc_spu_key_on(v0);
    EQ(pc_spu_voice_latch_sends(), 0);
    /* a key off leaves the latch */
    latch_run(v0, 1, v0, 1, got, 2);
    EQ(pc_spu_voice_send_mask(), v0);
    /* SPUCNT bit 7 clear at the key on's frame: no send, though it is set and EON holds the bit afterwards */
    latch_run(v0, 0, v0, 0, got, FRAMES);
    EQ(pc_spu_voice_send_mask(), 0);
    EQ(memcmp(got, plain, sizeof(got)), 0);
    /* the same tick: the key on, then the EON store, then the first frame: it sends (the sequencer's order, libsnd_seq.c) */
    scene_apply(&scene_two);
    r.mode = 2;
    r.vol_l = r.vol_r = 0x4000;
    r.on_mask = 0;
    r.enable = 1;
    pc_spu_reverb_set(&r);
    scene_rekey(&scene_two);
    pc_spu_reverb_reg_write(PC_SPU_REG_EON_LO, (u16)v0);
    pc_spu_reverb_reg_write(PC_SPU_REG_EON_HI, (u16)(v0 >> 16));
    pc_spu_render(&got[0][0], FRAMES);
    EQ(pc_spu_voice_send_mask(), v0);
    EQ(memcmp(got, only0, sizeof(got)), 0);
    /* the test shortcut pc_spu_reverb_voice changes the register only; a reset clears the latch */
    pc_spu_reverb_voice(scene_two.voice[0].v, 0);
    EQ(pc_spu_voice_latch_sends(), v0);
    EQ(pc_spu_reverb_get().on_mask & v0, 0);
    pc_spu_key_on(v0);
    EQ(pc_spu_voice_latch_sends(), 0);
    pc_spu_reset();
    EQ(pc_spu_voice_send_mask(), 0);
}

/* psx-spx: with the master enable clear nothing is written and the reads still reach the output. Enabled, writes stay inside
 * mBASE..7FFFEh across several wraps of the buffer address. Writing the same type again does not restart the address. */
static void test_reverb_area(void) {
    static u8 before[PC_SPU_RAM_SIZE], after[PC_SPU_RAM_SIZE];
    const u32 base = PC_SPU_RAM_SIZE - 0x1F40;
    u32 seed = 7;
    u32 k;
    int n;
    int any = 0;
    int moved = 0;

    reverb_start(2, 0x7FFF, 0x7FFF, ALL_VOICES, 0);
    for (k = base; k < PC_SPU_RAM_SIZE; k++) {
        before[k] = (u8)(k * 37 + 11);
    }
    EQ(pc_spu_write(base, before + base, PC_SPU_RAM_SIZE - base), 0);
    EQ(pc_spu_read(0, before, PC_SPU_RAM_SIZE), 0);
    for (n = 0; n < 2000; n++) {
        s32 wet[2];

        pc_spu_reverb_frame(0x4000, -0x4000, wet);
        any |= wet[0] | wet[1];
    }
    EQ(pc_spu_read(0, after, PC_SPU_RAM_SIZE), 0);
    EQ(memcmp(before, after, PC_SPU_RAM_SIZE), 0);
    EQ(any != 0, 1);

    reverb_start(2, 0x7FFF, 0x7FFF, ALL_VOICES, 1);
    EQ(pc_spu_write(0, "\x55", 1), 0);
    EQ(pc_spu_read(0, before, PC_SPU_RAM_SIZE), 0);
    for (n = 0; n < 3 * 2 * 0x1F40; n++) {
        s32 left, right, wet[2];

        reverb_stimulus(RV_NOISE, n, &seed, &left, &right);
        pc_spu_reverb_frame(left, right, wet);
    }
    EQ(pc_spu_read(0, after, PC_SPU_RAM_SIZE), 0);
    EQ(memcmp(before, after, base), 0);
    for (k = base; k < PC_SPU_RAM_SIZE; k++) {
        moved += before[k] != after[k];
    }
    EQ(moved > 0x1000, 1);

    {
        static int32_t a[64][2], b[64][2];
        PcSpuReverb r;
        int pass;

        for (pass = 0; pass < 2; pass++) {
            reverb_start(2, 0x4000, 0x4000, ALL_VOICES, 1);
            for (n = 0; n < 1000; n++) {
                s32 wet[2];

                pc_spu_reverb_frame(n == 0 ? 0x4000 : 0, 0, wet);
            }
            if (pass) {
                r = pc_spu_reverb_get();
                pc_spu_reverb_set(&r);
            }
            for (n = 0; n < 64; n++) {
                pc_spu_reverb_frame(0, 0, pass ? b[n] : a[n]);
            }
        }
        EQ(memcmp(a, b, sizeof(a)), 0);
    }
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
    test_voice_console_terminal_readback();
    test_voice_pitch();
    test_voice_masks();
    test_voice_bounds();
    test_env_attack();
    test_env_decay();
    test_env_sustain();
    test_env_release();
    test_env_key_off();
    test_env_end_mute_never();
    test_env_out();
    test_env_sweep();
    test_mix_two_voices();
    test_mix_negative();
    test_mix_env_order();
    test_mix_clamp();
    test_mix_main();
    test_mix_cd();
    test_mix_cd_ring();
    test_mix_reverb();
    test_reverb_vectors();
    test_reverb_silence();
    test_reverb_off_dry();
    test_reverb_wet_path();
    test_reverb_send_latch();
    test_reverb_area();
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
