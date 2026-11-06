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

/* The key-on mask bits above the 24 voices (bits 24..31), which key on and key off ignore */
#define NOT_A_VOICE (~((1u << PC_SPU_VOICES) - 1u))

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

/* Determinism: the same calls give the same samples (a checksum of a long run, twice). */
static u32 run_checksum(void) {
    u8 b[16], nib[28];
    u32 sum = 0, seed = 99;
    u32 a;
    int t, j;

    pc_spu_reset();
    for (a = 0; a < 0x800; a += 16) {
        for (j = 0; j < 28; j++) {
            seed = seed * 1103515245u + 12345u;
            nib[j] = (u8)(seed >> 24);
        }
        make_block(b, (int)(seed >> 8) % 13, (int)(seed >> 12) % 5, a == 0x7F0 ? 3 : (a == 0x400 ? 4 : 0), nib);
        put_block(a, b);
    }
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
    test_determinism();
    test_ps1ram_untouched();
    if (n_failed) {
        printf("pc-sputest: FAIL (%d of %d checks)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-sputest: PASS (%d checks)\n", n_checks);
    return 0;
}
