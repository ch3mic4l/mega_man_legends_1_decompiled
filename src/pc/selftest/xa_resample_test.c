/* XA into the sound clock (src/pc/cd/xa.h, "XA into the sound clock"; docs/pc-port.md, "Sound clock (D9 S6)"): the frame
 * counts of the 37,800 / 18,900 -> 44,100 Hz resampler, its output against an independent double-precision reading of the same
 * rule, burst invariance, and the path into pc_sound_cd_input. Synthetic tones only. */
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

static void cap_emit(const s16 *lr, u32 frames, void *user) {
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

/* The independent reading: output frame m is the input at time (m + 1) * rate / 44,100 - 1 input frames (from the rates, not
 * the reduced 7/D), linear between its neighbours, frame -1 = 0. Returns the largest |difference| over `n` output frames. */
static int ref_maxdiff(const s16 *got, u32 n, u32 rate, u32 in_frames) {
    int worst = 0;
    u32 m;

    for (m = 0; m < n; m++) {
        double t = (double)(m + 1u) * (double)rate / 44100.0 - 1.0;
        double i = floor(t);
        double fr = t - i;
        int c;

        for (c = 0; c < 2; c++) {
            long ii = (long)i;
            double a = ii < 0 ? 0.0 : (double)in_[(u32)ii * 2u + (u32)c];
            double b = (fr > 0.0 && (u32)(ii + 1) < in_frames) ? (double)in_[(u32)(ii + 1) * 2u + (u32)c] : a;
            long want = lround(a + (b - a) * fr);
            long d = (long)got[m * 2u + (u32)c] - want;

            if (d < 0) {
                d = -d;
            }
            if (d > worst) {
                worst = (int)d;
            }
        }
    }
    return worst;
}

/* 1 s at each rate in one burst = 44,100 frames, pieces of at most PC_XA_RESAMPLE_CHUNK */
static void test_one_second(void) {
    static const u32 rates[2] = {37800u, 18900u};
    int r;

    for (r = 0; r < 2; r++) {
        PcXaResampler rs;
        Capture c;
        u32 made;

        make_tones(rates[r], rates[r]);
        pc_xa_resampler_reset(&rs);
        cap_init(&c, out_, OUT_MAX);
        made = pc_xa_resample(&rs, in_, rates[r], rates[r], cap_emit, &c);
        CHECK(made == 44100u);
        CHECK(c.n == 44100u && !c.overflow);
        CHECK(c.max_piece == PC_XA_RESAMPLE_CHUNK);
        CHECK(c.pieces == (44100u + PC_XA_RESAMPLE_CHUNK - 1u) / PC_XA_RESAMPLE_CHUNK);
        /* the two-tone signal against the independent reading: at most 1 LSB apart (double rounding at a boundary) */
        CHECK(ref_maxdiff(out_, c.n, rates[r], rates[r]) <= 1);
    }
}

/* odd-length bursts: the running count is floor(in * 7 / D) after each, and the samples equal the one-burst run's */
static void test_bursts(void) {
    static const u32 rates[2] = {37800u, 18900u};
    static const u32 downs[2] = {6u, 3u};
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
        cap_init(&one, out_, OUT_MAX);
        CHECK(pc_xa_resample(&rs, in_, 1001u, rates[r], cap_emit, &one) == (r == 0 ? 1167u : 2335u));

        pc_xa_resampler_reset(&rs);
        cap_init(&many, out2_, OUT_MAX);
        for (k = 0; k < sizeof(sizes) / sizeof(sizes[0]); k++) {
            u32 before = many.n;
            u32 made = pc_xa_resample(&rs, in_ + in * 2u, sizes[k], rates[r], cap_emit, &many);

            in += sizes[k];
            if (made != many.n - before || many.n != (u32)(in * 7u / downs[r])) {
                counts_ok = 0;
            }
        }
        CHECK(counts_ok);
        CHECK(in == 8077u);
        CHECK(many.n == (r == 0 ? 9423u : 18846u));

        pc_xa_resampler_reset(&rs);
        cap_init(&one, out_, OUT_MAX);
        pc_xa_resample(&rs, in_, (u32)in, rates[r], cap_emit, &one);
        CHECK(one.n == many.n && memcmp(out_, out2_, one.n * 2u * sizeof(s16)) == 0);
        CHECK(ref_maxdiff(out2_, many.n, rates[r], (u32)in) <= 1);
    }
}

/* the step itself, by hand: 37,800 Hz, input left = 0, 700, 1400, ... (a ramp): output m is at input time 6(m+1)/7 - 1, so
 * 100 * (6(m+1) - 7) = -100, 500, 1100, ... with frame -1 = 0 (so the first is 0 * 1/7 + 0 * 6/7 = 0); right = -left */
static void test_step(void) {
    PcXaResampler rs;
    Capture c;
    u32 k;
    int ok = 1;

    for (k = 0; k < 14; k++) {
        in_[k * 2u] = (s16)(700 * (s32)k);
        in_[k * 2u + 1u] = (s16)(-700 * (s32)k);
    }
    pc_xa_resampler_reset(&rs);
    cap_init(&c, out_, OUT_MAX);
    CHECK(pc_xa_resample(&rs, in_, 14u, 37800u, cap_emit, &c) == 16u);
    CHECK(out_[0] == 0 && out_[1] == 0);
    for (k = 1; k < 16; k++) {
        s32 want = 100 * (6 * ((s32)k + 1) - 7);

        if (out_[k * 2u] != want || out_[k * 2u + 1u] != -want) {
            ok = 0;
        }
    }
    CHECK(ok);
    /* the last input frame carries: one more frame of 14 * 700 -> output 16 at 6 * 17 / 7 - 1 = 13 4/7 */
    in_[0] = 9800;
    in_[1] = -9800;
    cap_init(&c, out_, OUT_MAX);
    CHECK(pc_xa_resample(&rs, in_, 1u, 37800u, cap_emit, &c) == 1u);
    CHECK(out_[0] == 9500 && out_[1] == -9500);
}

/* the rounding: a unit ramp (left k, right -k) puts output m at (6(m + 1) - 7) / 7, every seventh but no half: each must be
 * the nearest integer (lround of the exact fraction), on both signs */
static void test_round(void) {
    PcXaResampler rs;
    Capture c;
    u32 k;
    int ok = 1;

    for (k = 0; k < 70; k++) {
        in_[k * 2u] = (s16)k;
        in_[k * 2u + 1u] = (s16)-(s32)k;
    }
    pc_xa_resampler_reset(&rs);
    cap_init(&c, out_, OUT_MAX);
    CHECK(pc_xa_resample(&rs, in_, 70u, 37800u, cap_emit, &c) == 81u);
    for (k = 1; k < 81; k++) {
        long want = lround((double)(6 * ((s32)k + 1) - 7) / 7.0);

        if (out_[k * 2u] != want || out_[k * 2u + 1u] != -want) {
            ok = 0;
        }
    }
    CHECK(ok);
}

/* a rate change restarts the counts (history carries); a rate that is neither is dropped */
static void test_rates(void) {
    PcXaResampler rs;
    Capture c;

    memset(in_, 0, 200u * 2u * sizeof(s16));
    pc_xa_resampler_reset(&rs);
    cap_init(&c, out_, OUT_MAX);
    CHECK(pc_xa_resample(&rs, in_, 100u, 37800u, cap_emit, &c) == 116u);
    CHECK(pc_xa_resample(&rs, in_, 100u, 18900u, cap_emit, &c) == 233u);
    CHECK(pc_xa_resample(&rs, in_, 100u, 44100u, cap_emit, &c) == 0u);
    CHECK(pc_xa_resample(&rs, in_, 0u, 18900u, cap_emit, &c) == 0u);
    CHECK(rs.in == 100u && rs.out == 233u && rs.rate == 18900u);
    CHECK(c.n == 349u);
}

/* the PcXaOutFn: frames reach the sound sink's cd_input, the clock synced first */
static uint64_t cd_frames;
static u32 cd_calls;
static uint64_t rendered;
static uint64_t rendered_at_cd;

static void sink_render(void *ctx, u32 n) {
    (void)ctx;
    rendered += n;
}

static void sink_cd(void *ctx, const s16 *lr, u32 n) {
    (void)ctx;
    (void)lr;
    cd_frames += n;
    cd_calls++;
    rendered_at_cd = rendered;
}

static void test_to_sound(void) {
    PcSoundSink sink = {NULL, sink_render, sink_cd, NULL};
    PcXaResampler rs;

    make_tones(18900u, 1001u);
    pc_sound_set_sink(&sink);
    pc_sound_reset();
    rendered = 0;
    cd_frames = 0;
    cd_calls = 0;
    pc_xa_resampler_reset(&rs);
    pc_xa_to_sound(in_, 1001u, 18900u, &rs);
    pc_cd_advance(9u);
    pc_xa_to_sound(in_, 1001u, 18900u, &rs);
    CHECK(cd_frames == 2002u * 7u / 3u);
    CHECK(cd_calls == 6u);          /* 2335 = 1024 + 1024 + 287, then 4671 - 2335 = 2336 = 1024 + 1024 + 288 */
    CHECK(rendered_at_cd == 44u);   /* the 9 ticks (44.1 frames) were rendered before the CD frames went in */
    CHECK(rendered == 44u);
    pc_sound_set_sink(NULL);
}

void selftest_xa_resample(SelftestCheckFn check) {
    chk = check;
    test_one_second();
    test_bursts();
    test_step();
    test_round();
    test_rates();
    test_to_sound();
}
