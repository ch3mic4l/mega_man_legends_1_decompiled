/* Test of the XA-ADPCM decoder (`make pc-test`): src/pc/cd/xa.c on hand-built sound groups, the CdMix matrix, and the path
 * from a synthetic disc image through the CD layer (Setmode, Setfilter, Setloc, ReadS) into the decoder. No SDL3, no game code,
 * no game data. Every expected value is derived by hand from psx-spx's text ("CDROM XA Audio ADPCM Compression", the formulas
 * in the comments) or from how a test sector is constructed, not by running the decoder under test. Prints one summary line;
 * exit 0 if every check passed, 1 otherwise. Also writes the image and the arguments of the player's headless run:
 *
 *     pc_xatest [WORKDIR]    (default build/pc/xatest-work: xa.bin, xa.cue, play.args) */
#include "psyq/libcd.h"

#include "cd_drive.h"
#include "cd_image.h"
#include "runtime.h"
#include "xa.h"
#include "xa_pace.h"

#include <errno.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "xatest.c:%d: FAILED: %s\n", line, what);
    }
}

static void on_fatal(const char *message) {
    fprintf(stderr, "xatest.c: unexpected ps1_fatal: %s\n", message);
    printf("pc-xatest: FAIL (unexpected fatal: %s)\n", message);
    exit(1);
}

/* ---- building sectors ---- */

/* One sound unit as the test thinks of it: the header byte (range in bits 0-3, filter in bits 4-5) and the 28 signed raw values
 * (-8..7 in the 4-bit format, -128..127 in the 8-bit one). A sector holds 18 groups of 8 units (4-bit) or 4 units (8-bit). */
typedef struct {
    u8 hdr;
    s32 t[28];
} Unit;

typedef Unit Sector[18][8];

static void put_le32(u8 *p, u32 v) {
    p[0] = (u8)v;
    p[1] = (u8)(v >> 8);
    p[2] = (u8)(v >> 16);
    p[3] = (u8)(v >> 24);
}

/* A raw 2352-byte audio sector (psx-spx, "CDROM Sector Encoding": sync, header with the mode byte 2, the subheader twice) with
 * the sound groups packed as psx-spx's "ADPCM Sectors" and "XA-ADPCM Data Words" say: bytes 00h..03h and 0Ch..0Fh of a group
 * copy the headers 04h..07h and 08h..0Bh, the 28 data words follow at 10h with unit k's value in nibble k (4-bit) or byte k
 * (8-bit) of word j. */
static void build_sector(u8 *raw, u8 file, u8 channel, u8 submode, u8 coding, const Sector units, int bits8) {
    int g, k, j, nunits = bits8 ? 4 : 8;

    memset(raw, 0, PC_CD_SECTOR_SIZE);
    raw[0] = 0;
    memset(raw + 1, 0xFF, 10);
    raw[15] = 2;
    raw[16] = raw[20] = file;
    raw[17] = raw[21] = channel;
    raw[18] = raw[22] = submode;
    raw[19] = raw[23] = coding;
    for (g = 0; g < 18; g++) {
        u8 *grp = raw + PC_CD_OFF_DATA + g * 128;

        for (k = 0; k < nunits; k++) {
            grp[4 + k] = units[g][k].hdr;
        }
        memcpy(grp, grp + 4, 4);
        memcpy(grp + 12, grp + 8, 4);
        for (j = 0; j < 28; j++) {
            u32 w = 0;

            for (k = 0; k < nunits; k++) {
                s32 t = units[g][k].t[j];

                w |= bits8 ? ((u32)t & 0xFFu) << (8 * k) : ((u32)t & 0xFu) << (4 * k);
            }
            put_le32(grp + 16 + 4 * j, w);
        }
    }
}

#define SUB_AUDIO_RT 0x64    /* Form 2, real-time, audio (psx-spx, submode bits 5, 6, 2) */
#define SUB_AUDIO_RT_EOF 0xE4

#define CODING_MONO_37800_4 0x00
#define CODING_STEREO_37800_4 0x01
#define CODING_MONO_18900_4 0x04
#define CODING_STEREO_18900_4 0x05
#define CODING_MONO_37800_8 0x10
#define CODING_STEREO_37800_8 0x11
#define CODING_MONO_18900_8 0x14
#define CODING_STEREO_18900_8 0x15

static u8 raw_buf[PC_CD_SECTOR_SIZE];
static s16 out_buf[PC_XA_MAX_SAMPLES];

/* decode `units` as a sector of (file 1, channel 1) with `coding`; returns the decode result */
static int decode_units(PcXaStream *st, const Sector units, u8 coding, PcXaInfo *info) {
    build_sector(raw_buf, 1, 1, SUB_AUDIO_RT, coding, units, (coding & 0x30) == 0x10);
    return pc_xa_decode_sector(st, raw_buf, out_buf, info);
}

/* ---- the unit tests: shifts, filters, clamping (mono 4-bit, one unit's worth of samples at the start of the sector) ---- */

static void clear(Sector units) {
    memset(units, 0, sizeof(Sector));
}

/* psx-spx: "The 4bit (or 8bit) samples are expanded to 16bit by left-shifting them by 12 (or 8), that 16bit value is then
 * right-shifted by the selected 'shift' amount ... reserved shift values 13..15 will act same as shift=9". With filter 0 the
 * history does not matter: a sample is (t << 12) >> range. The units of group 0 of a mono sector are 28 samples each, in order. */
static void test_shifts_4bit(void) {
    static Sector u;
    static const u8 ranges[8] = {0, 1, 4, 8, 9, 12, 13, 15};
    static const s32 t[5] = {7, -8, 1, -1, -5};
    /* (t << 12) >> range, by hand: range 0: 7 -> 0x7000 = 28672, -8 -> -0x8000, 1 -> 4096, -1 -> -4096, -5 -> -20480;
     * range 1 halves each; range 4 divides by 16 (7 -> 7*256 = 1792); range 8: 7 -> 112; range 9 (and 13, 14, 15): 7 -> 56,
     * -8 -> -64, 1 -> 8, -1 -> -8, -5 -> -40; range 12: the value itself */
    static const s16 want[8][5] = {
        {28672, -32768, 4096, -4096, -20480}, {14336, -16384, 2048, -2048, -10240}, {1792, -2048, 256, -256, -1280},
        {112, -128, 16, -16, -80},            {56, -64, 8, -8, -40},                {7, -8, 1, -1, -5},
        {56, -64, 8, -8, -40},                {56, -64, 8, -8, -40},
    };
    PcXaStream st;
    PcXaInfo info;
    int k, j;

    clear(u);
    for (k = 0; k < 8; k++) {
        u[0][k].hdr = ranges[k];    /* filter 0 */
        for (j = 0; j < 5; j++) {
            u[0][k].t[j] = t[j];
        }
    }
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, u, CODING_MONO_37800_4, &info) == 0);
    CHECK(info.channels == 1 && info.rate == 37800 && info.frames == 4032);
    for (k = 0; k < 8; k++) {
        for (j = 0; j < 5; j++) {
            CHECK(out_buf[k * 28 + j] == want[k][j]);
        }
        CHECK(out_buf[k * 28 + 5] == 0 && out_buf[k * 28 + 27] == 0);    /* the rest of the unit: raw 0 */
    }
    /* the unused header bits 6-7 do not matter (psx-spx: "Unused (should be 0)") */
    u[0][0].hdr = 0xC0;
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, u, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[0] == 28672 && out_buf[1] == -32768);
}

/* 8-bit: left-shift by 8, then right by the range: (t << 8) >> range. Four units a group, 28 samples each. */
static void test_shifts_8bit(void) {
    static Sector u;
    static const u8 ranges[4] = {0, 8, 9, 12};
    static const s32 t[5] = {127, -128, 1, -3, -1};
    /* range 0: 127 -> 32512, -128 -> -32768, 1 -> 256, -3 -> -768, -1 -> -256; range 8: the value itself; range 9: 127 -> 63
     * (63.5 floors), -128 -> -64, 1 -> 0, -3 -> -2 (-1.5 floors), -1 -> -1; range 12: 127 -> 7, -128 -> -8, 1 -> 0, -3 -> -1, -1 -> -1 */
    static const s16 want[4][5] = {
        {32512, -32768, 256, -768, -256}, {127, -128, 1, -3, -1}, {63, -64, 0, -2, -1}, {7, -8, 0, -1, -1},
    };
    PcXaStream st;
    PcXaInfo info;
    int k, j;

    clear(u);
    for (k = 0; k < 4; k++) {
        u[0][k].hdr = ranges[k];
        for (j = 0; j < 5; j++) {
            u[0][k].t[j] = t[j];
        }
    }
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, u, CODING_MONO_18900_8, &info) == 0);
    CHECK(info.channels == 1 && info.rate == 18900 && info.frames == 2016);
    for (k = 0; k < 4; k++) {
        for (j = 0; j < 5; j++) {
            CHECK(out_buf[k * 28 + j] == want[k][j]);
        }
    }
    /* range 13 acts as 9 in the 8-bit format too: (127 << 8) >> 9 = 63 */
    u[0][0].hdr = 13;
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, u, CODING_MONO_18900_8, &info) == 0);
    CHECK(out_buf[0] == 63 && out_buf[1] == -64);
}

/* the four filters (psx-spx "Pos/neg Tables": pos 0, +60, +115, +98; neg 0, 0, -52, -55): s = (t << shift) + ((old*f0 +
 * older*f1 + 32) / 64). One unit of the input 4, 0, 0, 0, 0, 0 with range 8 (shift 4, so the first sample is 4 << 4 = 64) from a
 * zero history; the sums by hand:
 *   filter 1: (64*60+32)>>6 = 3872>>6 = 60; (60*60+32)>>6 = 56; (56*60+32)>>6 = 53; 50; 47
 *   filter 2: (64*115+32)>>6 = 7392>>6 = 115; (115*115 - 64*52 + 32)>>6 = 9929>>6 = 155; (155*115 - 115*52 + 32)>>6 = 11877>>6 = 185;
 *             206; 220
 *   filter 3: (64*98+32)>>6 = 98; (98*98 - 64*55 + 32)>>6 = 6116>>6 = 95; (95*98 - 98*55 + 32)>>6 = 3952>>6 = 61; 12; -34 (-2.1 floors) */
static void test_filters(void) {
    static Sector u;
    static const s16 want[4][6] = {
        {64, 0, 0, 0, 0, 0}, {64, 60, 56, 53, 50, 47}, {64, 115, 155, 185, 206, 220}, {64, 98, 95, 61, 12, -34},
    };
    PcXaStream st;
    PcXaInfo info;
    int f, j;

    for (f = 0; f < 4; f++) {
        clear(u);
        u[0][0].hdr = (u8)(0x08 | (f << 4));
        u[0][0].t[0] = 4;
        pc_xa_stream_reset(&st);
        CHECK(decode_units(&st, u, CODING_MONO_37800_4, &info) == 0);
        for (j = 0; j < 6; j++) {
            CHECK(out_buf[j] == want[f][j]);
        }
    }
    /* the same in the 8-bit format: 8-bit raw 4 with range 4 is (4 << 8) >> 4 = 64 */
    clear(u);
    u[0][0].hdr = 0x04 | (3 << 4);
    u[0][0].t[0] = 4;
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, u, CODING_MONO_37800_8, &info) == 0);
    for (j = 0; j < 6; j++) {
        CHECK(out_buf[j] == want[3][j]);
    }
}

/* the 16-bit clamp at both ends (psx-spx: s = MinMax(s, -8000h, +7FFFh)): filter 3, range 0, raw 7 is 0x7000 = 28672, then
 * 28672 + ((28672*98 + 32)>>6) = 28672 + 43904 = 72576 -> 32767, then 28672 + ((32767*98 - 28672*55 + 32)>>6) = 28672 + 25534 -> 32767 ...;
 * raw -8 is -32768, then -32768 + ((-32768*98 + 32)>>6) = -32768 - 50176 = -82944 -> -32768. The history after a clamp is the clamped
 * value (psx-spx: "older=old, old=s" after the MinMax). */
static void test_clamp(void) {
    static Sector u;
    PcXaStream st;
    PcXaInfo info;
    int j;

    clear(u);
    u[0][0].hdr = 0x30;
    u[0][1].hdr = 0x30;
    for (j = 0; j < 4; j++) {
        u[0][0].t[j] = 7;
        u[0][1].t[j] = -8;
    }
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, u, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[0] == 28672 && out_buf[1] == 32767 && out_buf[2] == 32767 && out_buf[3] == 32767);
    /* after the last raw 7 (sample 3) comes raw 0 with the same filter, from old = 32767, older = 32767: the sample is
     * (32767*98 - 32767*55 + 32)>>6 = (32767*43 + 32)>>6 = 1409013>>6 = 22015 (22015.8 floors): the history is the clamped value */
    CHECK(out_buf[4] == 22015);
    {
        /* the negative end, from a zero history */
        static Sector v;

        clear(v);
        v[0][0].hdr = 0x30;
        for (j = 0; j < 3; j++) {
            v[0][0].t[j] = -8;
        }
        pc_xa_stream_reset(&st);
        CHECK(decode_units(&st, v, CODING_MONO_37800_4, &info) == 0);
        CHECK(out_buf[0] == -32768 && out_buf[1] == -32768 && out_buf[2] == -32768);
    }
}

/* ---- layout: which sample lands where ---- */

/* psx-spx, "XA-ADPCM Data Words": nibble k of data word j is the j-th sample of block k+1 (mono) or, for stereo, of the left
 * (k even) or right (k odd) of block k/2+1; the 8-bit format has bytes 0..3 the same way. The test's values: 4-bit
 * ((g*7 + k*5 + j*3) mod 16) - 8, 8-bit ((g*31 + k*17 + j*5) mod 256) - 128, filter 0 and range 12 (4-bit) or 8 (8-bit), so the
 * decoder's output is the value itself. */
static s32 val4(int g, int k, int j) {
    return ((g * 7 + k * 5 + j * 3) % 16) - 8;
}

static s32 val8(int g, int k, int j) {
    return ((g * 31 + k * 17 + j * 5) % 256) - 128;
}

static void fill_pattern(Sector u, int bits8) {
    int g, k, j;

    clear(u);
    for (g = 0; g < 18; g++) {
        for (k = 0; k < (bits8 ? 4 : 8); k++) {
            u[g][k].hdr = bits8 ? 0x08 : 0x0C;
            for (j = 0; j < 28; j++) {
                u[g][k].t[j] = bits8 ? val8(g, k, j) : val4(g, k, j);
            }
        }
    }
}

/* the sample at output index `i` of a pattern sector: mono: group g has 224 (4-bit) or 112 (8-bit) samples, unit k after unit k-1;
 * stereo: frame (g*112 + (k/2)*28 + j) (4-bit: 4 blocks of 28 frames a group; 8-bit: 2 blocks of 28 frames = 56 a group),
 * left = even unit, right = odd unit */
static s32 pattern_sample(int bits8, int stereo, int i) {
    int per_group = bits8 ? 112 : 224;
    int g, rem, k, j;

    if (!stereo) {
        g = i / per_group;
        rem = i % per_group;
        k = rem / 28;
        j = rem % 28;
    } else {
        int frame = i / 2, ch = i % 2, frames_per_group = per_group / 2;

        g = frame / frames_per_group;
        rem = frame % frames_per_group;
        k = (rem / 28) * 2 + ch;
        j = rem % 28;
    }
    return bits8 ? val8(g, k, j) : val4(g, k, j);
}

static void test_layout(void) {
    static Sector u;
    PcXaStream st;
    PcXaInfo info;
    int bits8, stereo, i, bad;

    for (bits8 = 0; bits8 < 2; bits8++) {
        for (stereo = 0; stereo < 2; stereo++) {
            u8 coding = (u8)((stereo ? 1 : 0) | (bits8 ? 0x10 : 0));    /* 37800 Hz */
            u32 want_frames = (bits8 ? 2016u : 4032u) / (stereo ? 2u : 1u);

            fill_pattern(u, bits8);
            pc_xa_stream_reset(&st);
            CHECK(decode_units(&st, u, coding, &info) == 0);
            CHECK(info.channels == (stereo ? 2 : 1) && info.rate == 37800 && info.frames == want_frames);
            bad = 0;
            for (i = 0; i < (int)want_frames * (stereo ? 2 : 1); i++) {
                bad += out_buf[i] != pattern_sample(bits8, stereo, i);
            }
            CHECK(bad == 0);
        }
    }
    /* a few spot values by hand: 4-bit mono, out[0] = unit 0 sample 0 of group 0 = (0 mod 16) - 8 = -8; out[28] = unit 1, sample 0 =
     * (5 mod 16) - 8 = -3; out[224] = group 1, unit 0, sample 0 = (7 mod 16) - 8 = -1; 4-bit stereo, frame 0 left -8 and right
     * (unit 1: 5) -3, frame 28 (block 2) left unit 2: (10) - 8 = 2, right unit 3: (15) - 8 = 7 */
    fill_pattern(u, 0);
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, u, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[0] == -8 && out_buf[28] == -3 && out_buf[224] == -1);
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, u, CODING_STEREO_37800_4, &info) == 0);
    CHECK(out_buf[0] == -8 && out_buf[1] == -3 && out_buf[56] == 2 && out_buf[57] == 7);
    /* the two rates and the coding byte's other bits: 18900 Hz, and emphasis (bit 6) changes nothing in the samples [A] */
    CHECK(decode_units(&st, u, CODING_STEREO_18900_4, &info) == 0 && info.rate == 18900 && info.channels == 2);
    CHECK(decode_units(&st, u, (u8)(CODING_STEREO_37800_4 | 0x40), &info) == 0 && info.rate == 37800);
    CHECK(out_buf[0] == -8 && out_buf[1] == -3 && out_buf[56] == 2 && out_buf[57] == 7);
}

/* the header copies are not used: a damaged copy at 00h..03h or 0Ch..0Fh changes nothing ([A]: psx-spx only says they "allow to
 * repair faulty headers"; the decoder reads 04h..0Bh) */
static void test_header_copies(void) {
    static Sector u;
    PcXaStream st;
    PcXaInfo info;
    static s16 first[PC_XA_MAX_SAMPLES];

    fill_pattern(u, 0);
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, u, CODING_MONO_37800_4, &info) == 0);
    memcpy(first, out_buf, sizeof(first));
    build_sector(raw_buf, 1, 1, SUB_AUDIO_RT, CODING_MONO_37800_4, u, 0);
    raw_buf[PC_CD_OFF_DATA + 0] ^= 0xFF;
    raw_buf[PC_CD_OFF_DATA + 3] ^= 0x55;
    raw_buf[PC_CD_OFF_DATA + 12] ^= 0xFF;
    raw_buf[PC_CD_OFF_DATA + 128 + 15] ^= 0xFF;
    pc_xa_stream_reset(&st);
    CHECK(pc_xa_decode_sector(&st, raw_buf, out_buf, &info) == 0);
    CHECK(memcmp(first, out_buf, sizeof(first)) == 0);
}

/* ---- history ---- */

/* The history carried: mono, filter 1 (f0 = 60, f1 = 0). Unit 0 of group 0 ends with raw 7 at range 0 (28672, the 28th sample), so unit 1's
 * first sample (raw 0) is (28672*60 + 32)>>6 = 1720352>>6 = 26880 (26880.5 floors), then (26880*60+32)>>6 = 25200, 23625. */
static void test_history_across_units_groups_and_sectors(void) {
    static Sector a, b;
    PcXaStream st;
    PcXaInfo info;
    int k;

    clear(a);
    for (k = 0; k < 8; k++) {
        a[0][k].hdr = 0x10;    /* filter 1, range 0 */
    }
    a[0][0].t[27] = 7;
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, a, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[27] == 28672);
    CHECK(out_buf[28] == 26880 && out_buf[29] == 25200 && out_buf[30] == 23625);

    /* the next sound group continues it too: put the 7 in the last unit of group 0 and read the first sample of group 1 (index 224) */
    clear(a);
    for (k = 0; k < 8; k++) {
        a[0][k].hdr = 0x10;
        a[1][k].hdr = 0x10;
    }
    a[0][7].t[27] = 7;
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, a, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[223] == 28672 && out_buf[224] == 26880);

    /* across sectors: the last sample of the last group of sector A is 28672 (raw 7, range 0, filter 1); the first of sector B (same
     * file, channel and coding, raw 0, filter 1) is 26880. A negative case: raw -7 gives -28672 and then (-28672*60 + 32)>>6 =
     * -1720288>>6 = -26879.5, which floors to -26880 (a truncation would give -26879): the [A] floor. */
    clear(a);
    clear(b);
    for (k = 0; k < 8; k++) {
        a[17][k].hdr = 0x10;
        b[0][k].hdr = 0x10;
    }
    a[17][7].t[27] = 7;
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, a, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[PC_XA_MAX_SAMPLES - 1] == 28672);
    CHECK(decode_units(&st, b, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[0] == 26880 && out_buf[1] == 25200);
    a[17][7].t[27] = -7;
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, a, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[PC_XA_MAX_SAMPLES - 1] == -28672);
    CHECK(decode_units(&st, b, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[0] == -26880);

    /* the history is zeroed when the stream's identity changes: another channel, another file, another coding byte */
    a[17][7].t[27] = 7;
    pc_xa_stream_reset(&st);
    CHECK(decode_units(&st, a, CODING_MONO_37800_4, &info) == 0);
    build_sector(raw_buf, 1, 2, SUB_AUDIO_RT, CODING_MONO_37800_4, b, 0);    /* channel 2 */
    CHECK(pc_xa_decode_sector(&st, raw_buf, out_buf, &info) == 0 && out_buf[0] == 0);
    CHECK(decode_units(&st, a, CODING_MONO_37800_4, &info) == 0);            /* back to channel 1: zero again, then 7 ... */
    build_sector(raw_buf, 2, 1, SUB_AUDIO_RT, CODING_MONO_37800_4, b, 0);    /* file 2 */
    CHECK(pc_xa_decode_sector(&st, raw_buf, out_buf, &info) == 0 && out_buf[0] == 0);
    CHECK(decode_units(&st, a, CODING_MONO_37800_4, &info) == 0);
    CHECK(out_buf[PC_XA_MAX_SAMPLES - 1] == 28672);
    build_sector(raw_buf, 1, 1, SUB_AUDIO_RT, CODING_MONO_18900_4, b, 0);    /* another coding byte (the rate) */
    CHECK(pc_xa_decode_sector(&st, raw_buf, out_buf, &info) == 0 && out_buf[0] == 0);
    /* and the same identity again continues: the sector after a sector with the same identity */
    CHECK(decode_units(&st, a, CODING_MONO_37800_4, &info) == 0);
    CHECK(decode_units(&st, b, CODING_MONO_37800_4, &info) == 0 && out_buf[0] == 26880);
    /* the end-of-file flag is nothing special: an EOF sector decodes like any other and the history goes on (psx-spx has no rule [A]) */
    build_sector(raw_buf, 1, 1, SUB_AUDIO_RT_EOF, CODING_MONO_37800_4, a, 0);
    CHECK(pc_xa_decode_sector(&st, raw_buf, out_buf, &info) == 0 && out_buf[PC_XA_MAX_SAMPLES - 1] == 28672);
    build_sector(raw_buf, 1, 1, SUB_AUDIO_RT, CODING_MONO_37800_4, b, 0);
    CHECK(pc_xa_decode_sector(&st, raw_buf, out_buf, &info) == 0 && out_buf[0] == 26880);

    /* a reserved coding byte is refused and leaves the history alone: sector a ends at 28672, three refused sectors, then b continues */
    CHECK(decode_units(&st, a, CODING_MONO_37800_4, &info) == 0 && out_buf[PC_XA_MAX_SAMPLES - 1] == 28672);
    build_sector(raw_buf, 1, 1, SUB_AUDIO_RT, 0x02, b, 0);    /* mono/stereo field 2 */
    CHECK(pc_xa_decode_sector(&st, raw_buf, out_buf, &info) == -1);
    build_sector(raw_buf, 1, 1, SUB_AUDIO_RT, 0x08, b, 0);    /* rate field 2 */
    CHECK(pc_xa_decode_sector(&st, raw_buf, out_buf, &info) == -1);
    build_sector(raw_buf, 1, 1, SUB_AUDIO_RT, 0x20, b, 0);    /* bits field 2 */
    CHECK(pc_xa_decode_sector(&st, raw_buf, out_buf, &info) == -1);
    CHECK(decode_units(&st, b, CODING_MONO_37800_4, &info) == 0 && out_buf[0] == 26880);
}

/* Stereo: left and right have separate histories. Left unit ends with 28672 (filter 1); the right unit is all zero with filter 1: the right
 * stays 0 while the left decays by hand. Next group's left starts at 26880, its right at 0. 8-bit stereo the same way. */
static void test_history_per_channel(void) {
    static Sector u;
    PcXaStream st;
    PcXaInfo info;
    int k, bits8;

    for (bits8 = 0; bits8 < 2; bits8++) {
        int units = bits8 ? 4 : 8;

        clear(u);
        for (k = 0; k < units; k++) {
            u[0][k].hdr = 0x10;    /* filter 1, range 0 */
            u[1][k].hdr = 0x10;
        }
        /* left = unit 0 (and 2, 4, 6), right = unit 1. Sample 27 of the first left unit: 4-bit raw 7 << 12 = 28672; 8-bit raw
         * 112 << 8 = 28672 as well */
        u[0][0].t[27] = bits8 ? 112 : 7;
        pc_xa_stream_reset(&st);
        CHECK(decode_units(&st, u, bits8 ? CODING_STEREO_37800_8 : CODING_STEREO_37800_4, &info) == 0);
        CHECK(out_buf[27 * 2] == 28672 && out_buf[27 * 2 + 1] == 0);
        /* unit 2 (second left block) starts from the left history: frame 28 */
        CHECK(out_buf[28 * 2] == 26880 && out_buf[28 * 2 + 1] == 0);
        CHECK(out_buf[29 * 2] == 25200 && out_buf[29 * 2 + 1] == 0);
    }
}

/* ---- the CdMix matrix ---- */

/* psx-spx, ATV0..ATV3: L->L, L->R, R->R, R->L; 80h = normal, 00h = off, FFh = double. The fields of CdlATV follow that order (the game's stereo
 * is val0 = val2 = volume). Left out = L*val0 + R*val3, right out = R*val2 + L*val1, each sum divided by 0x80 (floor), clamped. */
static void test_mix(void) {
    CdlATV normal = {0x80, 0, 0x80, 0}, swap = {0, 0x80, 0, 0x80}, mute = {0, 0, 0, 0}, half = {0x40, 0, 0x40, 0};
    CdlATV mono_mix = {0x40, 0x40, 0x40, 0x40}, dbl = {0xFF, 0, 0xFF, 0};
    static const s16 in[6] = {1000, -2000, 1001, -1001, 20000, -20000};
    s16 out[6];

    pc_xa_mix(&normal, in, 2, 3, out);
    CHECK(out[0] == 1000 && out[1] == -2000 && out[2] == 1001 && out[3] == -1001 && out[4] == 20000 && out[5] == -20000);
    /* swap: left out = R, right out = L */
    pc_xa_mix(&swap, in, 2, 3, out);
    CHECK(out[0] == -2000 && out[1] == 1000 && out[2] == -1001 && out[3] == 1001 && out[4] == -20000 && out[5] == 20000);
    pc_xa_mix(&mute, in, 2, 3, out);
    CHECK(out[0] == 0 && out[1] == 0 && out[2] == 0 && out[3] == 0 && out[4] == 0 && out[5] == 0);
    /* half volume: (1001*64)>>7 = 500 (500.5 floors), (-1001*64)>>7 = -501 (-500.5 floors), 1000 -> 500, -2000 -> -1000 */
    pc_xa_mix(&half, in, 2, 3, out);
    CHECK(out[0] == 500 && out[1] == -1000 && out[2] == 500 && out[3] == -501);
    /* psx-spx: 40h,40h,40h,40h makes mono of equivalent volume: left = right = (L + R) / 2: (1000 - 2000)*64 >> 7 = -500 */
    pc_xa_mix(&mono_mix, in, 2, 3, out);
    CHECK(out[0] == -500 && out[1] == -500 && out[2] == 0 && out[3] == 0 && out[4] == 0);
    /* double volume (FFh = 255/128): 1000 -> (1000*255)>>7 = 1992 (1992.2), 20000 -> 39843 clamps to 32767, -20000 -> -39844 clamps to -32768 */
    pc_xa_mix(&dbl, in, 2, 3, out);
    CHECK(out[0] == 1992 && out[1] == -3985 && out[4] == 32767 && out[5] == -32768);
    /* four different volumes pin each field to its path (val0 L->L, val1 L->R, val2 R->R, val3 R->L): {80h, 40h, 40h, 20h} on (1000, -2000):
     * left = (1000*80h + (-2000)*20h)>>7 = (128000 - 64000)>>7 = 500, right = (-2000*40h + 1000*40h)>>7 = -64000>>7 = -500; on (1001, -1001):
     * left = 1001*(80h - 20h)>>7 = 96096>>7 = 750 (750.75 floors), right = (-1001 + 1001)*40h = 0 */
    {
        CdlATV asym = {0x80, 0x40, 0x40, 0x20};

        pc_xa_mix(&asym, in, 2, 2, out);
        CHECK(out[0] == 500 && out[1] == -500 && out[2] == 750 && out[3] == 0);
    }
    /* a mono stream feeds both CD inputs: 1000, 1001 and -1001 */
    {
        static const s16 mono[3] = {1000, 1001, -1001};

        pc_xa_mix(&normal, mono, 1, 3, out);
        CHECK(out[0] == 1000 && out[1] == 1000 && out[2] == 1001 && out[3] == 1001 && out[4] == -1001 && out[5] == -1001);
        pc_xa_mix(&swap, mono, 1, 3, out);
        CHECK(out[0] == 1000 && out[1] == 1000 && out[4] == -1001 && out[5] == -1001);
        pc_xa_mix(&mono_mix, mono, 1, 3, out);
        CHECK(out[0] == 1000 && out[1] == 1000 && out[2] == 1001 && out[3] == 1001);
        pc_xa_mix(&mute, mono, 1, 3, out);
        CHECK(out[0] == 0 && out[5] == 0);
    }
}

/* ---- the synthetic disc image and the path through the CD layer ---- */

/* The image: 44 raw sectors. LBA l, for l < 40: l mod 4 = 0: file 1 channel 1 (mono, 18900 Hz, 4-bit); 1: file 1 channel 2 (stereo,
 * 37800 Hz, 4-bit); 2: file 2 channel 1 (stereo, 18900 Hz, 8-bit); 3: a Form 1 data sector (submode 08h). The last sector of each of
 * the three streams (36, 37, 38) has the end-of-file flag too (submode E4h). LBA 40: file 1 channel 3 with a reserved coding byte (02h);
 * 41..43: data. A sector's samples: 4-bit raw ((l*3 + g*7 + k*5 + j*11) mod 16) - 8, 8-bit ((l*29 + g*31 + k*17 + j*13) mod 256) - 128,
 * with header 0Ch / 08h (filter 0, range 12 / 8): the decoded sample is the raw value. */
#define IMG_SECTORS 44
#define IMG_RESERVED_LBA 40

static s32 img_val4(int l, int g, int k, int j) {
    return ((l * 3 + g * 7 + k * 5 + j * 11) % 16) - 8;
}

static s32 img_val8(int l, int g, int k, int j) {
    return ((l * 29 + g * 31 + k * 17 + j * 13) % 256) - 128;
}

/* what the sector `l` is: 0 data, else the coding byte; file and channel through the pointers */
static int img_kind(int l, u8 *file, u8 *channel, u8 *submode) {
    *file = *channel = 0;
    *submode = 0x08;
    if (l == IMG_RESERVED_LBA) {
        *file = 1;
        *channel = 3;
        *submode = SUB_AUDIO_RT;
        return 0x100 | 0x02;
    }
    if (l >= 40) {
        return 0;
    }
    *submode = (l >= 36 && l <= 38) ? SUB_AUDIO_RT_EOF : SUB_AUDIO_RT;
    switch (l % 4) {
    case 0:
        *file = 1;
        *channel = 1;
        return 0x100 | CODING_MONO_18900_4;
    case 1:
        *file = 1;
        *channel = 2;
        return 0x100 | CODING_STEREO_37800_4;
    case 2:
        *file = 2;
        *channel = 1;
        return 0x100 | CODING_STEREO_18900_8;
    default:
        *submode = 0x08;
        return 0;
    }
}

static void build_image_sector(int l, u8 *raw) {
    static Sector u;
    u8 file, channel, submode;
    int kind = img_kind(l, &file, &channel, &submode);
    int g, k, j;

    if (kind == 0) {
        for (g = 0; g < PC_CD_SECTOR_SIZE; g++) {
            raw[g] = (u8)(l * 17 + g * 3);
        }
        raw[0] = 0;
        memset(raw + 1, 0xFF, 10);
        raw[11] = 0;
        raw[15] = 2;
        raw[16] = raw[20] = 0;
        raw[17] = raw[21] = 0;
        raw[18] = raw[22] = 0x08;
        raw[19] = raw[23] = 0;
        return;
    }
    {
        u8 coding = (u8)(kind & 0xFF);
        int bits8 = (coding & 0x30) == 0x10;

        clear(u);
        for (g = 0; g < 18; g++) {
            for (k = 0; k < (bits8 ? 4 : 8); k++) {
                u[g][k].hdr = bits8 ? 0x08 : 0x0C;
                for (j = 0; j < 28; j++) {
                    u[g][k].t[j] = bits8 ? img_val8(l, g, k, j) : img_val4(l, g, k, j);
                }
            }
        }
        build_sector(raw, file, channel, submode, coding, u, bits8);
    }
}

/* the expected decoder output of image sector `l` in native layout; returns the sample count, the frames and the channels */
static int expect_image_sector(int l, s16 *out, int *channels, u32 *rate) {
    u8 file, channel, submode;
    int kind = img_kind(l, &file, &channel, &submode), coding = kind & 0xFF;
    int bits8 = (coding & 0x30) == 0x10, stereo = (coding & 3) == 1, i, n = bits8 ? 2016 : 4032;
    int per_group = bits8 ? 112 : 224;

    *channels = stereo ? 2 : 1;
    *rate = (coding & 4) ? 18900u : 37800u;
    for (i = 0; i < n; i++) {
        int g, rem, k, j;

        if (!stereo) {
            g = i / per_group;
            rem = i % per_group;
            k = rem / 28;
            j = rem % 28;
        } else {
            int frame = i / 2, ch = i % 2;

            g = frame / (per_group / 2);
            rem = frame % (per_group / 2);
            k = (rem / 28) * 2 + ch;
            j = rem % 28;
        }
        out[i] = (s16)(bits8 ? img_val8(l, g, k, j) : img_val4(l, g, k, j));
    }
    return n;
}

static char work[200];

static char *path_of(const char *name) {
    static char buf[4][300];
    static int next;
    char *p = buf[next++ & 3];

    snprintf(p, 300, "%s/%s", work, name);
    return p;
}

static int make_image(void) {
    FILE *f = fopen(path_of("xa.bin"), "wb");
    u8 raw[PC_CD_SECTOR_SIZE];
    int l;

    if (f == NULL) {
        return -1;
    }
    for (l = 0; l < IMG_SECTORS; l++) {
        build_image_sector(l, raw);
        if (fwrite(raw, 1, sizeof(raw), f) != sizeof(raw)) {
            fclose(f);
            return -1;
        }
    }
    if (fclose(f) != 0) {
        return -1;
    }
    f = fopen(path_of("xa.cue"), "wb");
    if (f == NULL) {
        return -1;
    }
    fputs("FILE \"xa.bin\" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n", f);
    return fclose(f) == 0 ? 0 : -1;
}

/* what the sink adapter delivered */
typedef struct {
    s16 raw[IMG_SECTORS * PC_XA_MAX_SAMPLES];
    u32 raw_samples;
    u32 raw_calls;
    s16 mixed[IMG_SECTORS * PC_XA_MAX_SAMPLES * 2];
    u32 mixed_frames;
    u32 mixed_calls;
    int last_channels;
    u32 last_rate;
    u32 rates_seen_changes;
} Capture;

static Capture cap;

static void on_raw(const s16 *samples, int channels, u32 frames, u32 rate, void *user) {
    Capture *c = (Capture *)user;

    memcpy(c->raw + c->raw_samples, samples, (size_t)frames * (size_t)channels * sizeof(s16));
    c->raw_samples += frames * (u32)channels;
    c->raw_calls++;
    if (rate != c->last_rate || channels != c->last_channels) {
        c->rates_seen_changes++;
    }
    c->last_channels = channels;
    c->last_rate = rate;
}

static void on_out(const s16 *stereo, u32 frames, u32 rate, void *user) {
    Capture *c = (Capture *)user;

    (void)rate;
    memcpy(c->mixed + (size_t)c->mixed_frames * 2, stereo, (size_t)frames * 2 * sizeof(s16));
    c->mixed_frames += frames;
    c->mixed_calls++;
}

static void ready_cb(u8 intr, u8 *r) {
    (void)intr;
    (void)r;
}

/* run the drive over `count` sectors from `lba` with the given Setmode and Setfilter, the sink installed */
static void play(PcXaSink *sink, u8 mode, u8 file, u8 channel, s32 lba, u32 count) {
    u8 res[8], pos[4], fc[2];
    PcCdStats s;
    u32 before, guard = 0;

    memset(&cap, 0, sizeof(cap));
    pc_xa_sink_init(sink, on_raw, on_out, &cap);
    pc_xa_sink_install(sink);
    CHECK(CdControlB(PC_CD_CMD_SETMODE, &mode, res) == 1);
    fc[0] = file;
    fc[1] = channel;
    CHECK(CdControlB(PC_CD_CMD_SETFILTER, fc, res) == 1);
    CdIntToPos(lba, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CdReadyCallback(ready_cb);
    pc_cd_get_stats(&s);
    before = s.sectors_read;
    CHECK(CdControlB(PC_CD_CMD_READS, NULL, res) == 1);
    do {
        pc_cd_advance(1);
        pc_cd_get_stats(&s);
        if (++guard > 400000) {
            CHECK(0);
            return;
        }
    } while (s.sectors_read < before + count);
    while (CdSync(1, res) == 0) {
    }
    while (CdControl(PC_CD_CMD_PAUSE, NULL, res) == 0) {
    }
    CHECK(CdSync(0, res) == 2);
    CdReadyCallback(NULL);
}

/* the decoder output the sink delivered equals the construction, for the audio sectors of `lbas` in order */
static int raw_matches(const s32 *lbas, int n, u32 *rate_of_last, int *channels_of_last) {
    static s16 want[PC_XA_MAX_SAMPLES];
    u32 at = 0;
    int i, ch = 0;
    u32 rate = 0;

    for (i = 0; i < n; i++) {
        int samples = expect_image_sector(lbas[i], want, &ch, &rate);

        if (at + (u32)samples > cap.raw_samples || memcmp(cap.raw + at, want, (size_t)samples * sizeof(s16)) != 0) {
            return 0;
        }
        at += (u32)samples;
    }
    *rate_of_last = rate;
    *channels_of_last = ch;
    return at == cap.raw_samples;
}

static void test_through_the_cd_layer(void) {
    static PcXaSink sink;
    PcCdStats st;
    CdlATV vol;
    u32 rate;
    int ch, i;
    s32 l[10];

    /* before any CdInit the stored volumes are zero (the model's power-on state); [R] CdInit stores 80h, 0, 80h, 0 (normal stereo,
     * measured in PCSX-Redux through the game's libcd, docs/pc-port.md "Measured record" Q10), so the mixed output is the raw one */
    pc_cd_get_mix(&vol);
    CHECK(vol.val0 == 0 && vol.val1 == 0 && vol.val2 == 0 && vol.val3 == 0);
    CHECK(CdInit() == 1);
    pc_cd_get_mix(&vol);
    CHECK(vol.val0 == 0x80 && vol.val1 == 0 && vol.val2 == 0x80 && vol.val3 == 0);

    /* Setmode 0xC8 (double speed, ADPCM, filter), Setfilter file 1 channel 2: the ten stereo 37800 Hz 4-bit sectors 1, 5, .., 37 */
    for (i = 0; i < 10; i++) {
        l[i] = 1 + 4 * i;
    }
    play(&sink, 0xC8, 1, 2, 0, IMG_SECTORS);
    pc_cd_get_stats(&st);
    CHECK(sink.sectors == 10 && sink.reserved == 0 && sink.resets == 0 && sink.frames == 10u * 2016u);
    CHECK(cap.raw_calls == 10 && raw_matches(l, 10, &rate, &ch) && ch == 2 && rate == 37800);
    CHECK(cap.last_channels == 2 && cap.last_rate == 37800 && cap.rates_seen_changes == 1);
    CHECK(cap.mixed_calls == 10 && cap.mixed_frames == 10u * 2016u);
    CHECK(memcmp(cap.mixed, cap.raw, (size_t)cap.mixed_frames * 2 * sizeof(s16)) == 0);

    /* the volumes are applied after decoding: CdMix(80h, 0, 80h, 0), the same values, makes the mixed output equal the raw one, left and right as they are */
    vol.val0 = 0x80;
    vol.val1 = 0;
    vol.val2 = 0x80;
    vol.val3 = 0;
    CdMix(&vol);
    play(&sink, 0xC8, 1, 2, 0, IMG_SECTORS);
    CHECK(raw_matches(l, 10, &rate, &ch));
    CHECK(cap.mixed_frames == 10u * 2016u);
    CHECK(memcmp(cap.mixed, cap.raw, (size_t)cap.mixed_frames * 2 * sizeof(s16)) == 0);
    /* swap: left out = the decoder's right, right out = its left */
    vol.val0 = 0;
    vol.val1 = 0x80;
    vol.val2 = 0;
    vol.val3 = 0x80;
    CdMix(&vol);
    play(&sink, 0xC8, 1, 2, 0, IMG_SECTORS);
    CHECK(raw_matches(l, 10, &rate, &ch));
    {
        u32 n;
        int bad = 0;

        for (n = 0; n < cap.mixed_frames; n++) {
            bad += cap.mixed[n * 2] != cap.raw[n * 2 + 1] || cap.mixed[n * 2 + 1] != cap.raw[n * 2];
        }
        CHECK(bad == 0);
    }
    /* mute */
    vol.val1 = 0;
    vol.val3 = 0;
    CdMix(&vol);
    play(&sink, 0xC8, 1, 2, 0, IMG_SECTORS);
    {
        u32 n;
        int bad = 0;

        for (n = 0; n < cap.mixed_frames * 2; n++) {
            bad += cap.mixed[n] != 0;
        }
        CHECK(bad == 0 && raw_matches(l, 10, &rate, &ch));
    }
    vol.val0 = 0x80;
    vol.val2 = 0x80;
    CdMix(&vol);

    /* file 2 channel 1: the ten stereo 18900 Hz 8-bit sectors 2, 6, .., 38 (frames 1008 each) */
    for (i = 0; i < 10; i++) {
        l[i] = 2 + 4 * i;
    }
    play(&sink, 0xC8, 2, 1, 0, IMG_SECTORS);
    CHECK(sink.sectors == 10 && sink.frames == 10u * 1008u && cap.last_rate == 18900 && cap.last_channels == 2);
    CHECK(raw_matches(l, 10, &rate, &ch) && cap.mixed_frames == 10u * 1008u);

    /* file 1 channel 1: the ten mono 18900 Hz 4-bit sectors 0, 4, .., 36; mono feeds both inputs: the mixed output is each sample twice */
    for (i = 0; i < 10; i++) {
        l[i] = 4 * i;
    }
    play(&sink, 0xC8, 1, 1, 0, IMG_SECTORS);
    CHECK(sink.sectors == 10 && sink.frames == 10u * 4032u && cap.last_rate == 18900 && cap.last_channels == 1);
    CHECK(raw_matches(l, 10, &rate, &ch) && cap.mixed_frames == 10u * 4032u);
    {
        u32 n;
        int bad = 0;

        for (n = 0; n < cap.mixed_frames; n++) {
            bad += cap.mixed[n * 2] != cap.raw[n] || cap.mixed[n * 2 + 1] != cap.raw[n];
        }
        CHECK(bad == 0);
    }

    /* a filter that matches nothing: nothing reaches the decoder; the ADPCM bit off with the filter on: nothing either */
    play(&sink, 0xC8, 5, 5, 0, IMG_SECTORS);
    CHECK(sink.sectors == 0 && cap.raw_calls == 0);
    play(&sink, 0x88, 1, 2, 0, IMG_SECTORS);
    CHECK(sink.sectors == 0 && cap.raw_calls == 0);

    /* the filter off (Setmode 0xC0): every audio sector of 0..36 in order, and the history is zeroed whenever the stream's identity
     * changes: the sectors rotate through three streams, so every sector but the first starts a new identity (29 resets of 30) */
    play(&sink, 0xC0, 1, 2, 0, 40);
    CHECK(sink.sectors == 30 && sink.reserved == 0 && sink.resets == 29);
    {
        s32 all[30];
        int n = 0;

        for (i = 0; i < 40; i++) {
            if (i % 4 != 3) {
                all[n++] = i;
            }
        }
        CHECK(n == 30);
        CHECK(cap.raw_calls == 30);
        CHECK(cap.rates_seen_changes == 30);    /* mono/18900, stereo/37800, stereo/18900, ... each a change from the one before */
        {
            static s16 want[PC_XA_MAX_SAMPLES];
            u32 at = 0;
            int ok = 1;

            for (i = 0; i < 30; i++) {
                int samples = expect_image_sector(all[i], want, &ch, &rate);

                ok &= at + (u32)samples <= cap.raw_samples && memcmp(cap.raw + at, want, (size_t)samples * sizeof(s16)) == 0;
                at += (u32)samples;
            }
            CHECK(ok && at == cap.raw_samples);
        }
    }
    /* the reserved-coding sector (LBA 40) is counted and skipped; the rest is as before */
    play(&sink, 0xC0, 1, 2, 36, 8);
    CHECK(sink.reserved == 1 && sink.sectors == 3);    /* 36, 37, 38 audio; 39 data; 40 reserved; 41..43 data */
    CHECK(cap.raw_calls == 3);

    /* the drive's own counters: ADPCM sectors that went to the sink raise no INT1 and do not touch the data path */
    pc_cd_get_stats(&st);
    CHECK(st.xa_to_sink > 0);
    (void)pc_cd_set_xa_sink(NULL, NULL);
}

/* the stream the player is asked to play in the headless run: file 1 channel 2 (stereo, 37800 Hz): ten sectors of 2016 frames, 4 bytes each */
static int write_play_args(void) {
    FILE *f = fopen(path_of("play.args"), "wb");

    if (f == NULL) {
        return -1;
    }
    fprintf(f, "--cue %s --lba 0 --count %d --file 1 --channel 2 --expect-bytes %u\n", path_of("xa.cue"), IMG_SECTORS, 10u * 2016u * 4u);
    return fclose(f) == 0 ? 0 : -1;
}

/* ---- the player's pacing loops with a controlled clock (src/pc/cd/xa_pace.c; the player itself needs SDL3 and a device) ---------- */

/* a simulated world: a clock in ms that only the loops' own waits and drive steps move; a device that takes `rate` bytes per second out of
 * the queue while it is alive; a drive that delivers one sector of `sector_bytes` per advance while it is alive. */
typedef struct {
    uint64_t now;
    int queued;
    u32 sectors;
    int sector_bytes;
    int rate;                 /* bytes per second the device takes */
    int device_alive, drive_alive;
    int fail_queries_after;   /* queued() fails from this call on (negative: never) */
    int queries;
    int failed_flag;
} Sim;

static uint64_t sim_now(void *u) {
    return ((Sim *)u)->now;
}

static void sim_pass(Sim *w, u32 ms) {
    w->now += ms;
    if (w->device_alive) {
        w->queued -= (int)((uint64_t)w->rate * ms / 1000u);
        if (w->queued < 0) {
            w->queued = 0;
        }
    }
}

static void sim_delay(void *u, u32 ms) {
    sim_pass((Sim *)u, ms);
}

static int sim_queued(void *u) {
    Sim *w = (Sim *)u;

    if (w->fail_queries_after >= 0 && w->queries++ >= w->fail_queries_after) {
        return -1;
    }
    return w->queued;
}

static u32 sim_sectors(void *u) {
    return ((Sim *)u)->sectors;
}

static void sim_advance(void *u, u32 ticks) {
    Sim *w = (Sim *)u;

    (void)ticks;
    if (w->drive_alive) {
        w->sectors++;
        w->queued += w->sector_bytes;
    }
    sim_pass(w, 1);
}

static int sim_failed(void *u) {
    return ((Sim *)u)->failed_flag;
}

static PcXaPaceOps sim_ops(Sim *w) {
    PcXaPaceOps o;

    o.now_ms = sim_now;
    o.delay_ms = sim_delay;
    o.queued = sim_queued;
    o.sectors_read = sim_sectors;
    o.advance = sim_advance;
    o.failed = sim_failed;
    o.user = w;
    return o;
}

/* 18,900 Hz stereo S16 (75,600 bytes/s), one sector = 2016 frames = 8064 bytes = ~106.7 ms of audio */
static Sim sim_new(void) {
    Sim w;

    memset(&w, 0, sizeof(w));
    w.sector_bytes = 8064;
    w.rate = 75600;
    w.device_alive = w.drive_alive = 1;
    w.fail_queries_after = -1;
    return w;
}

static void test_pacing_watchdog(void) {
    enum { LOW = 18900, STALL = 10000 };
    Sim w;
    PcXaPaceOps o;

    /* playback goes on past 120 s: 1500 sectors are 160 s of audio, paced by the device. The old fixed 120 s deadline failed this. */
    w = sim_new();
    o = sim_ops(&w);
    CHECK(pc_xa_pace_read(&o, 1500, LOW, STALL) == PC_XA_PACE_DONE);
    CHECK(w.sectors == 1500 && w.now > 120000u && w.now < 170000u);
    /* ... and the final drain of what is queued ends with the audio, still after 120 s, with its own deadline */
    CHECK(pc_xa_pace_drain(&o, STALL) == PC_XA_PACE_DONE && w.queued == 0 && w.now > 120000u);

    /* a very long stream (an hour) does not trip it either */
    w = sim_new();
    o = sim_ops(&w);
    CHECK(pc_xa_pace_read(&o, 33750, LOW, STALL) == PC_XA_PACE_DONE && w.now > 3500000u);

    /* the device stops taking audio while the queue is full: stalled STALL ms after the last progress, not before and not much later */
    w = sim_new();
    o = sim_ops(&w);
    w.queued = 40000;
    w.device_alive = 0;
    CHECK(pc_xa_pace_read(&o, 100, LOW, STALL) == PC_XA_PACE_STALLED);
    CHECK(w.now >= STALL && w.now < STALL + 100 && w.sectors == 0);

    /* the device dies in the middle of a long run: the clock of the stall starts at the last progress */
    w = sim_new();
    o = sim_ops(&w);
    CHECK(pc_xa_pace_read(&o, 1000, LOW, STALL) == PC_XA_PACE_DONE);
    w.device_alive = 0;
    {
        uint64_t t0 = w.now;

        w.queued = 40000;
        CHECK(pc_xa_pace_read(&o, 5000, LOW, STALL) == PC_XA_PACE_STALLED);
        CHECK(w.now - t0 >= STALL && w.now - t0 < STALL + 100);
    }

    /* the drive stops delivering while the queue is low: stalled too */
    w = sim_new();
    o = sim_ops(&w);
    w.drive_alive = 0;
    CHECK(pc_xa_pace_read(&o, 10, LOW, STALL) == PC_XA_PACE_STALLED && w.now >= STALL && w.now < STALL + 100);

    /* a failed queue query: at the start, in the middle; the reported-error flag */
    w = sim_new();
    o = sim_ops(&w);
    w.fail_queries_after = 0;
    CHECK(pc_xa_pace_read(&o, 10, LOW, STALL) == PC_XA_PACE_FAILED && w.sectors == 0);
    w = sim_new();
    o = sim_ops(&w);
    w.fail_queries_after = 50;
    CHECK(pc_xa_pace_read(&o, 1500, LOW, STALL) == PC_XA_PACE_FAILED && w.sectors < 1500);
    w = sim_new();
    o = sim_ops(&w);
    w.failed_flag = 1;
    CHECK(pc_xa_pace_read(&o, 10, LOW, STALL) == PC_XA_PACE_FAILED && w.sectors == 0);

    /* already done: returns at once */
    w = sim_new();
    o = sim_ops(&w);
    w.sectors = 7;
    CHECK(pc_xa_pace_read(&o, 7, LOW, STALL) == PC_XA_PACE_DONE && w.now == 0);
}

static void test_drain_watchdog(void) {
    enum { STALL = 10000 };
    Sim w;
    PcXaPaceOps o;

    /* an empty queue is drained at once */
    w = sim_new();
    o = sim_ops(&w);
    CHECK(pc_xa_pace_drain(&o, STALL) == PC_XA_PACE_DONE && w.now == 0);

    /* a drain that takes much longer than the stall limit but keeps shrinking succeeds (30 s of audio queued) */
    w = sim_new();
    o = sim_ops(&w);
    w.queued = 75600 * 30;
    CHECK(pc_xa_pace_drain(&o, STALL) == PC_XA_PACE_DONE && w.queued == 0 && w.now >= 30000u && w.now < 30100u);

    /* an unsuccessful drain: the device takes nothing, so STALL ms after the last shrink it gives up, with the audio still queued */
    w = sim_new();
    o = sim_ops(&w);
    w.queued = 8064;
    w.device_alive = 0;
    CHECK(pc_xa_pace_drain(&o, STALL) == PC_XA_PACE_STALLED && w.queued == 8064 && w.now >= STALL && w.now < STALL + 100);

    /* the device stops after a while: stalled STALL ms after the last time the queue shrank */
    w = sim_new();
    o = sim_ops(&w);
    w.queued = 75600 * 20;
    {
        uint64_t t_stop;

        while (w.queued > 75600 * 15) {
            sim_pass(&w, 10);
        }
        w.device_alive = 0;
        t_stop = w.now;
        CHECK(pc_xa_pace_drain(&o, STALL) == PC_XA_PACE_STALLED);
        CHECK(w.now - t_stop >= STALL && w.now - t_stop < STALL + 100);
    }

    /* a failed queue query, at the start and while waiting */
    w = sim_new();
    o = sim_ops(&w);
    w.queued = 8064;
    w.fail_queries_after = 0;
    CHECK(pc_xa_pace_drain(&o, STALL) == PC_XA_PACE_FAILED);
    w = sim_new();
    o = sim_ops(&w);
    w.queued = 75600 * 5;
    w.fail_queries_after = 20;
    CHECK(pc_xa_pace_drain(&o, STALL) == PC_XA_PACE_FAILED && w.queued > 0);
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "build/pc/xatest-work";
    struct stat st;
    char err[PC_CD_ERR_SIZE];

    snprintf(work, sizeof(work), "%s", dir);
    if (mkdir(work, 0755) != 0 && errno != EEXIST) {
        fprintf(stderr, "pc-xatest: cannot create %s: %s\n", work, strerror(errno));
        printf("pc-xatest: FAIL (cannot create the work directory %s)\n", work);
        return 1;
    }
    if (stat(work, &st) != 0 || !S_ISDIR(st.st_mode) || make_image() != 0 || write_play_args() != 0) {
        fprintf(stderr, "pc-xatest: cannot write the synthetic image under %s\n", work);
        printf("pc-xatest: FAIL (cannot write the synthetic image under %s)\n", work);
        return 1;
    }
    ps1_set_fatal_hook(on_fatal);

    test_shifts_4bit();
    test_shifts_8bit();
    test_filters();
    test_clamp();
    test_layout();
    test_header_copies();
    test_history_across_units_groups_and_sectors();
    test_history_per_channel();
    test_mix();
    if (pc_cd_open_image(path_of("xa.cue"), err, sizeof(err)) != 0) {
        printf("pc-xatest: FAIL (cannot open the synthetic image: %s)\n", err);
        return 1;
    }
    test_through_the_cd_layer();
    test_pacing_watchdog();
    test_drain_watchdog();

    if (n_failed != 0) {
        printf("pc-xatest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-xatest: PASS (%d checks; synthetic image of %d sectors)\n", n_checks, IMG_SECTORS);
    return 0;
}
