/* XA into the sound clock (src/pc/cd/xa.h, "XA into the sound clock"; docs/pc-port/clock-and-pad.md, "Sound clock (D9 S6)"): psx-spx's
 * 25-point zigzag conversion of 37,800 / 18,900 Hz to 44,100 Hz. Impulse responses worked by hand from psx-spx's table
 * (CDROM format chapter, "25-point Zigzag Interpolation", Table1..Table7 by Index; cross-checked by the separate reading
 * tools/pc/xa_zigzag_ref.py impulse), a saturation, the counts, burst invariance, the [A] state carry, and the path into
 * pc_sound_cd_input with CdMix after the conversion. Synthetic signals only. */
#include "selftest_cases.h"

#include "cd_drive.h"
#include "sound_clock.h"
#include "xa.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

static SelftestCheckFn chk;
#define CHECK(cond) chk((cond) != 0, #cond, __FILE__, __LINE__)

#define IN_MAX 37800u
#define OUT_MAX 44100u

static s16 in_[IN_MAX * 2];
static s16 out_[OUT_MAX * 2];
static s16 out2_[OUT_MAX * 2];

/* the emit callback: appends to `cap`, notes the largest piece */
typedef struct {
    s16 *dst;
    u32 n;
    u32 cap;
    u32 pieces;
    u32 max_piece;
    int overflow;
} Capture;

static void cap_emit(s16 *lr, u32 frames, void *user) {
    Capture *c = (Capture *)user;

    c->pieces++;
    if (frames > c->max_piece) {
        c->max_piece = frames;
    }
    if (c->n + frames > c->cap) {
        c->overflow = 1;
        return;
    }
    memcpy(c->dst + c->n * 2u, lr, frames * 2u * sizeof(s16));
    c->n += frames;
}

static void cap_init(Capture *c, s16 *dst, u32 cap) {
    memset(c, 0, sizeof(*c));
    c->dst = dst;
    c->cap = cap;
}

/* two tones per channel, different on the left and right (a channel swap shows) */
static void make_tones(u32 rate, u32 frames) {
    const double pi = 3.14159265358979323846;
    u32 k;

    for (k = 0; k < frames; k++) {
        double t = (double)k / (double)rate;
        double a = 9000.0 * sin(2.0 * pi * 440.0 * t);
        double b = 6000.0 * sin(2.0 * pi * 3100.0 * t + 0.5);

        in_[k * 2u] = (s16)lround(a + b);
        in_[k * 2u + 1u] = (s16)lround(b - a);
    }
}

/* The impulse responses. 37,800 Hz stereo, left 16384 at frame 0, right -8192 at frame 1, then zeros (30 frames, 35 out).
 * Output frame 7b + (X - 1) is made with p = 6(b + 1), so ringbuf[(p - i) AND 1Fh] holds frame 0 at i = 6b + 6 and frame 1 at
 * i = 6b + 5: left = floor(16384 x TableX[6b + 6] / 8000h) = floor(TableX[..] / 2), right = floor(-TableX[6b + 5] / 4), and 0
 * once the index passes 29. The left rows are psx-spx's Index 6, 12, 18, 24 (e.g. Index 12: +0009h, +0132h, -039Eh, +09B8h,
 * -1780h, +53E0h, +53E0h -> 4, 153, -463, 1244, -3008, 10736, 10736); the right rows Index 5, 11, 17, 23, 29 (e.g. Index 5:
 * 0, 0, -0002h, +0006h, -0010h, +002Bh, -0017h -> 0, 0, 0, -2, 4, -11, 5). */
static const s16 imp_left[35] = {
    -1, 1, -3, 2, 5, 13, -34,
    4, 153, -463, 1244, -3008, 10736, 10736,
    -3008, 1244, -463, 153, 4, -34, 13,
    5, 2, -3, 1, -1, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
};
static const s16 imp_right[35] = {
    0, 0, 0, -2, 4, -11, 5,
    -13, 56, -173, 367, -756, 1470, -3842,
    -6629, 1133, -318, 16, 66, -87, 58,
    -27, 6, -8, 4, -3, 1, -1,
    0, 0, 0, 0, 0, 0, 0,
};
/* 18,900 Hz mono, 16384 at frame 0 (15 frames, 35 out): [A] each sample goes in twice, so frame 0 fills ring slots 0 and 1
 * and output 7b + (X - 1) = floor(TableX[6b + 6] / 2) + floor(TableX[6b + 5] / 2), on both sides (mono into both rings).
 * E.g. b = 0, Table6: Index 6 +001Ah, Index 5 +002Bh -> 13 + 21 = 34; Table7: -0044h, -0017h -> -34 + -12 = -46. */
static const s16 imp_mono[35] = {
    -1, 1, -4, 5, -3, 34, -46,
    30, 39, -119, 508, -1498, 7795, 18419,
    10250, -1022, 173, 119, -129, 139, -105,
    58, -12, 12, -9, 4, -3, 1,
    -1, 0, 0, 0, 0, 0, 0,
};

static void test_impulse(void) {
    PcXaResampler rs;
    Capture c;
    u32 k;
    int ok = 1;

    memset(in_, 0, 30u * 2u * sizeof(s16));
    in_[0] = 16384;
    in_[3] = -8192;
    pc_xa_resampler_reset(&rs);
    cap_init(&c, out_, OUT_MAX);
    CHECK(pc_xa_resample(&rs, in_, 2, 30u, 37800u, cap_emit, &c) == 35u);
    for (k = 0; k < 35u; k++) {
        if (out_[k * 2u] != imp_left[k] || out_[k * 2u + 1u] != imp_right[k]) {
            ok = 0;
        }
    }
    CHECK(ok);

    /* mono: the native layout is one sample per frame */
    memset(in_, 0, 15u * sizeof(s16));
    in_[0] = 16384;
    pc_xa_resampler_reset(&rs);
    cap_init(&c, out_, OUT_MAX);
    CHECK(pc_xa_resample(&rs, in_, 1, 15u, 18900u, cap_emit, &c) == 35u);
    ok = 1;
    for (k = 0; k < 35u; k++) {
        if (out_[k * 2u] != imp_mono[k] || out_[k * 2u + 1u] != imp_mono[k]) {
            ok = 0;
        }
    }
    CHECK(ok);
}

/* MinMax: frames 1..29 at full scale with the signs of Table4's Index 29..1 (frame 30 - i carries the sign of Table4[i], frame
 * 0 = 0), right the negation. Output 4 x 7 + 3 = 31 (b = 4, p = 30) sums those 29 products: |Table4| totals AE75h = 44661, so
 * the sum is above 7FFFh on the left and below -8000h on the right (each floored term loses less than 1): 32767 / -32768. */
static void test_clamp(void) {
    static const s16 t4[29] = {
        0, -0x0001, 0x0003, -0x0008, 0x0006, 0x0005, -0x001B, 0x00A6, -0x01A8, 0x0372, -0x05BF, 0x09B8, -0x11B4, 0x74BB, 0x0C9D,
        -0x0267, -0x0043, 0x0132, -0x00E3, 0x00A2, -0x004B, 0x003C, -0x0013, 0x0003, 0, -0x0002, 0, 0, 0,
    };   /* psx-spx Table4, Index 1..29 */
    PcXaResampler rs;
    Capture c;
    u32 i;

    memset(in_, 0, 30u * 2u * sizeof(s16));
    for (i = 1; i <= 29u; i++) {
        s16 v = t4[i - 1u] > 0 ? 32767 : t4[i - 1u] < 0 ? -32768 : 0;

        in_[(30u - i) * 2u] = v;
        in_[(30u - i) * 2u + 1u] = (s16)(v == -32768 ? 32767 : -v);
    }
    pc_xa_resampler_reset(&rs);
    cap_init(&c, out_, OUT_MAX);
    CHECK(pc_xa_resample(&rs, in_, 2, 30u, 37800u, cap_emit, &c) == 35u);
    CHECK(out_[31u * 2u] == 32767 && out_[31u * 2u + 1u] == -32768);
}

/* 1 s at each rate in one burst = 44,100 frames, pieces of at most PC_XA_RESAMPLE_CHUNK */
static void test_one_second(void) {
    static const u32 rates[2] = {37800u, 18900u};
    int r;

    for (r = 0; r < 2; r++) {
        PcXaResampler rs;
        Capture c;

        make_tones(rates[r], rates[r]);
        pc_xa_resampler_reset(&rs);
        cap_init(&c, out_, OUT_MAX);
        CHECK(pc_xa_resample(&rs, in_, 2, rates[r], rates[r], cap_emit, &c) == 44100u);
        CHECK(c.n == 44100u && !c.overflow);
        CHECK(c.max_piece == PC_XA_RESAMPLE_CHUNK);
        CHECK(c.pieces == (44100u + PC_XA_RESAMPLE_CHUNK - 1u) / PC_XA_RESAMPLE_CHUNK);
        CHECK(rs.in == rates[r] && rs.out == 44100u);
    }
}

/* odd-length bursts: the running count is floor(n / 6) x 7 (37,800 Hz) or floor(2n / 6) x 7 (18,900 Hz) after each, and the
 * samples equal the one-burst run's; a mono stream equals the stereo stream with left = right */
static void test_bursts(void) {
    static const u32 rates[2] = {37800u, 18900u};
    static const u32 sizes[] = {1001u, 1u, 2u, 3u, 17u, 2016u, 4031u, 7u, 999u};
    int r;

    for (r = 0; r < 2; r++) {
        PcXaResampler rs;
        Capture one;
        Capture many;
        uint64_t in = 0;
        int counts_ok = 1;
        u32 k;

        make_tones(rates[r], IN_MAX);
        pc_xa_resampler_reset(&rs);
        cap_init(&many, out2_, OUT_MAX);
        for (k = 0; k < sizeof(sizes) / sizeof(sizes[0]); k++) {
            u32 before = many.n;
            u32 made = pc_xa_resample(&rs, in_ + in * 2u, 2, sizes[k], rates[r], cap_emit, &many);
            uint64_t steps = r == 0 ? in + sizes[k] : 2u * (in + sizes[k]);

            in += sizes[k];
            if (made != many.n - before || many.n != (u32)(steps / 6u * 7u)) {
                counts_ok = 0;
            }
        }
        CHECK(counts_ok);
        CHECK(in == 8077u);
        CHECK(many.n == (r == 0 ? 9422u : 18844u));   /* floor(8077 / 6) = 1346, floor(16154 / 6) = 2692; x 7 */

        pc_xa_resampler_reset(&rs);
        cap_init(&one, out_, OUT_MAX);
        pc_xa_resample(&rs, in_, 2, (u32)in, rates[r], cap_emit, &one);
        CHECK(one.n == many.n && memcmp(out_, out2_, one.n * 2u * sizeof(s16)) == 0);
    }

    /* mono vs stereo with left = right: the left channel of the tones, laid out both ways */
    {
        static s16 mono[2016];
        PcXaResampler rs;
        Capture a;
        Capture b;
        u32 k;

        make_tones(37800u, 2016u);
        for (k = 0; k < 2016u; k++) {
            mono[k] = in_[k * 2u];
            in_[k * 2u + 1u] = in_[k * 2u];
        }
        pc_xa_resampler_reset(&rs);
        cap_init(&a, out_, OUT_MAX);
        pc_xa_resample(&rs, mono, 1, 2016u, 37800u, cap_emit, &a);
        pc_xa_resampler_reset(&rs);
        cap_init(&b, out2_, OUT_MAX);
        pc_xa_resample(&rs, in_, 2, 2016u, 37800u, cap_emit, &b);
        CHECK(a.n == 2352u && b.n == 2352u && memcmp(out_, out2_, 2352u * 2u * sizeof(s16)) == 0);
    }
}

/* [A] a rate change clears nothing: 100 frames at 37,800 Hz make 16 x 7 = 112 and leave sixstep at 6 - 4 = 2; 100 at 18,900 Hz
 * are 200 steps: 2 finish that batch, 198 make 33 more, 34 x 7 = 238. The output after the change equals a run that took the
 * same 300 steps at 37,800 Hz (each 18,900 Hz frame given twice). Other rates and channel counts are dropped. */
static void test_rates(void) {
    static s16 twice[300u * 2u];
    PcXaResampler rs;
    Capture c;
    Capture d;
    u32 k;

    make_tones(37800u, 200u);
    for (k = 0; k < 100u; k++) {
        twice[k * 2u] = in_[k * 2u];
        twice[k * 2u + 1u] = in_[k * 2u + 1u];
    }
    for (k = 0; k < 100u; k++) {
        u32 at = 100u + k * 2u;

        twice[at * 2u] = twice[at * 2u + 2u] = in_[(100u + k) * 2u];
        twice[at * 2u + 1u] = twice[at * 2u + 3u] = in_[(100u + k) * 2u + 1u];
    }
    pc_xa_resampler_reset(&rs);
    cap_init(&c, out_, OUT_MAX);
    CHECK(pc_xa_resample(&rs, in_, 2, 100u, 37800u, cap_emit, &c) == 112u);
    CHECK(rs.sixstep == 2u && rs.p == 100u);
    CHECK(pc_xa_resample(&rs, in_ + 200u, 2, 100u, 18900u, cap_emit, &c) == 238u);
    CHECK(pc_xa_resample(&rs, in_, 2, 100u, 44100u, cap_emit, &c) == 0u);
    CHECK(pc_xa_resample(&rs, in_, 3, 100u, 37800u, cap_emit, &c) == 0u);
    CHECK(pc_xa_resample(&rs, in_, 2, 0u, 18900u, cap_emit, &c) == 0u);
    CHECK(rs.in == 200u && rs.out == 350u && rs.p == 300u && rs.sixstep == 6u);
    CHECK(c.n == 350u);

    pc_xa_resampler_reset(&rs);
    cap_init(&d, out2_, OUT_MAX);
    CHECK(pc_xa_resample(&rs, twice, 2, 300u, 37800u, cap_emit, &d) == 350u);
    CHECK(memcmp(out_, out2_, 350u * 2u * sizeof(s16)) == 0);
}

/* the PcXaRawFn: frames reach the sound sink's cd_input after CdMix, the clock synced first */
static uint64_t cd_frames;
static u32 cd_calls;
static uint64_t rendered;
static uint64_t rendered_at_cd;
static s16 cd_got[64 * 2];

static void sink_render(void *ctx, u32 n) {
    (void)ctx;
    rendered += n;
}

static void sink_cd(void *ctx, const s16 *lr, u32 n) {
    (void)ctx;
    if (cd_frames == 0 && n >= 35u) {
        memcpy(cd_got, lr, 35u * 2u * sizeof(s16));
    }
    cd_frames += n;
    cd_calls++;
    rendered_at_cd = rendered;
}

static void test_to_sound(void) {
    static const CdlATV swap = {0, 0x80, 0, 0x80};    /* L->R and R->L only: psx-spx ATV1, ATV3 */
    static const CdlATV off = {0, 0, 0, 0};
    PcSoundSink sink = {NULL, sink_render, sink_cd, NULL};
    PcXaResampler rs;
    u32 k;
    int ok = 1;

    /* the stereo impulse of test_impulse with the sides swapped by CdMix at 44,100 Hz */
    memset(in_, 0, 30u * 2u * sizeof(s16));
    in_[0] = 16384;
    in_[3] = -8192;
    pc_cd_drive_set_mix(&swap);
    pc_sound_set_sink(&sink);
    pc_sound_reset();
    cd_frames = 0;
    cd_calls = 0;
    pc_xa_resampler_reset(&rs);
    pc_xa_to_sound(in_, 2, 30u, 37800u, &rs);
    CHECK(cd_frames == 35u && cd_calls == 1u);
    for (k = 0; k < 35u; k++) {
        if (cd_got[k * 2u] != imp_right[k] || cd_got[k * 2u + 1u] != imp_left[k]) {
            ok = 0;
        }
    }
    CHECK(ok);
    pc_cd_drive_set_mix(&off);

    /* 18,900 Hz mono, 1001 frames twice: floor(2002 / 6) x 7 = 2331 (1024 + 1024 + 283), then floor(4004 / 6) x 7 = 4669,
     * 2338 more (1024 + 1024 + 290) */
    make_tones(18900u, 1001u);
    for (k = 0; k < 1001u; k++) {
        in_[k] = in_[k * 2u];
    }
    pc_sound_reset();
    rendered = 0;
    cd_frames = 0;
    cd_calls = 0;
    pc_xa_resampler_reset(&rs);
    pc_xa_to_sound(in_, 1, 1001u, 18900u, &rs);
    pc_cd_advance(9u);
    pc_xa_to_sound(in_, 1, 1001u, 18900u, &rs);
    CHECK(cd_frames == 4669u);
    CHECK(cd_calls == 6u);
    CHECK(rendered_at_cd == 44u);   /* the 9 ticks (44.1 frames) were rendered before the CD frames went in */
    CHECK(rendered == 44u);
    pc_sound_set_sink(NULL);
}

void selftest_xa_resample(SelftestCheckFn check) {
    chk = check;
    test_impulse();
    test_clamp();
    test_one_second();
    test_bursts();
    test_rates();
    test_to_sound();
}
