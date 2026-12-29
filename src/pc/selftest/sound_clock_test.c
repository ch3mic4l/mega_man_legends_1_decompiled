/* The sound clock (src/pc/runtime/sound_clock.h; docs/pc-port/clock-and-pad.md, "Sound clock (D9 S6)"): the 49/10 frame accumulator, the hook
 * order around the game's vblank callback and pc_sound_sync before an event. Synthetic: a recording sink, no audio. */
#include "selftest_cases.h"

#include "cd_drive.h"
#include "clock.h"
#include "sound_clock.h"

#include <stdint.h>
#include <string.h>

static SelftestCheckFn chk;
#define CHECK(cond) chk((cond) != 0, #cond, __FILE__, __LINE__)

/* the recording sink: every call, with the sink's own frame total at the time ('R' render, 'C' cd_input, 'S' seq_tick; the
 * game callback adds 'G' as it starts and 'g' as it returns) */
typedef struct {
    char kind;
    u32 n;          /* render / cd_input: nframes */
    uint64_t total; /* frames rendered to the sink before this entry */
} Entry;

#define LOG_MAX 64
static Entry log_[LOG_MAX];
static int n_log;
static uint64_t sink_total;
static int log_overflow;

static void put(char kind, u32 n) {
    if (n_log >= LOG_MAX) {
        log_overflow = 1;
        return;
    }
    log_[n_log].kind = kind;
    log_[n_log].n = n;
    log_[n_log].total = sink_total;
    n_log++;
}

static void rec_render(void *ctx, u32 n) {
    (void)ctx;
    put('R', n);
    sink_total += n;
}

static void rec_cd_input(void *ctx, const s16 *lr, u32 n) {
    (void)ctx;
    (void)lr;
    put('C', n);
}

static void rec_seq_tick(void *ctx) {
    (void)ctx;
    put('S', 0);
}

static const PcSoundSink recorder = {NULL, rec_render, rec_cd_input, rec_seq_tick};

/* the kinds logged since the last clear, as a string */
static const char *kinds(void) {
    static char buf[LOG_MAX + 1];
    int i;

    for (i = 0; i < n_log; i++) {
        buf[i] = log_[i].kind;
    }
    buf[n_log] = '\0';
    return buf;
}

static void clear_log(void) {
    n_log = 0;
    log_overflow = 0;
}

/* a quiet sink that only counts (the long runs) */
static uint64_t count_total;

static void count_render(void *ctx, u32 n) {
    (void)ctx;
    count_total += n;
}

static const PcSoundSink counter = {NULL, count_render, NULL, NULL};

/* the game's vblank callback: logs itself; `nest` > 0 makes one call move time by that many ticks inside it */
static u32 nest;

static s32 game_cb(void) {
    put('G', 0);
    if (nest != 0) {
        u32 t = nest;

        nest = 0;
        pc_clock_advance(t);
    }
    put('g', 0);
    return 0;
}

/* a fresh clock and sound side, the clock on a boundary (the next vblank 150 ticks away) */
static void fresh(const PcSoundSink *sink) {
    pc_clock_reset();
    pc_clock_advance(pc_clock_ticks_to_vblank());
    pc_clock_reset();
    pc_sound_set_sink(sink);
    pc_sound_reset();
    pc_sound_set_seq_suppressed(PC_SOUND_SEQ_SUPPRESSED_DEFAULT);
    sink_total = 0;
    count_total = 0;
    clear_log();
}

/* the independent reference: the frames due `t` ticks after the anchor (44,100 * t / 9,000, floored) */
static uint64_t due(uint64_t t) {
    return t * 44100u / 9000u;
}

#define HOUR_TICKS 32400000u   /* 3,600 s at 9,000 ticks/s */
#define HOUR_FRAMES 158760000u /* 3,600 s at 44,100 frames/s */

/* One virtual hour at four granularities: every step lands on due(t), and the hour on 158,760,000 frames. */
static void test_hour(void) {
    uint64_t t0, t;
    int ok;
    u32 seed = 12345u;

    /* 1 tick at a time, the CD model moved directly (the clock not involved: the accumulator alone) */
    fresh(&counter);
    t0 = pc_cd_now();
    ok = 1;
    for (t = 1; t <= HOUR_TICKS; t++) {
        pc_cd_advance(1);
        pc_sound_sync();
        if (pc_sound_frames() != due(t)) {
            ok = 0;
        }
    }
    CHECK(ok);
    CHECK(pc_cd_now() - t0 == HOUR_TICKS);
    CHECK(pc_sound_frames() == HOUR_FRAMES && count_total == HOUR_FRAMES);

    /* 7 ticks at a time through the clock (32,400,000 = 7 * 4,628,571 + 3: the last step is 3) */
    fresh(&counter);
    t0 = pc_cd_now();
    ok = 1;
    for (t = 0; t < HOUR_TICKS;) {
        u32 step = HOUR_TICKS - t < 7u ? (u32)(HOUR_TICKS - t) : 7u;

        pc_clock_advance(step);
        t += step;
        if (pc_sound_frames() != due(t)) {
            ok = 0;
        }
    }
    CHECK(ok);
    CHECK(pc_sound_frames() == HOUR_FRAMES && count_total == HOUR_FRAMES && pc_cd_now() - t0 == HOUR_TICKS);

    /* a vblank at a time: 216,000 vblanks of 735 */
    fresh(&counter);
    ok = 1;
    for (t = 0; t < HOUR_TICKS; t += PC_CLOCK_VBLANK_TICKS) {
        uint64_t before = pc_sound_frames();

        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        if (pc_sound_frames() - before != PC_SOUND_VBLANK_FRAMES) {
            ok = 0;
        }
    }
    CHECK(ok);
    CHECK(pc_sound_frames() == HOUR_FRAMES && count_total == HOUR_FRAMES && pc_clock_vblanks() == 216000u);

    /* irregular steps (1 to 1,000 ticks from a fixed LCG; the last one cut to the hour) */
    fresh(&counter);
    t0 = pc_cd_now();
    ok = 1;
    for (t = 0; t < HOUR_TICKS;) {
        u32 step;

        seed = seed * 1103515245u + 12345u;
        step = 1u + (seed >> 16) % 1000u;
        if (step > HOUR_TICKS - t) {
            step = (u32)(HOUR_TICKS - t);
        }
        pc_clock_advance(step);
        t += step;
        if (pc_sound_frames() != due(pc_cd_now() - t0)) {
            ok = 0;
        }
    }
    CHECK(ok);
    CHECK(pc_sound_frames() == HOUR_FRAMES && count_total == HOUR_FRAMES);
}

/* 735 frames per vblank, rendered at the boundary; a span inside one vblank gets its own share and the rest follows. */
static void test_vblank_frames(void) {
    int i, ok = 1;

    fresh(&recorder);
    for (i = 0; i < 10; i++) {
        clear_log();
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        /* one render of 735, at the boundary (the end-of-advance sync has nothing left), then the vblank's tick (no game
         * callback installed: the sequencer ticks anyway) */
        if (strcmp(kinds(), "RS") != 0 || log_[0].n != PC_SOUND_VBLANK_FRAMES) {
            ok = 0;
        }
    }
    CHECK(ok);
    CHECK(sink_total == 10u * PC_SOUND_VBLANK_FRAMES);

    /* 1 + 149 ticks: 4 frames (4.9 floored), then 731 at the boundary (735 - 4) */
    clear_log();
    pc_clock_advance(1);
    CHECK(n_log == 1 && log_[0].n == 4u);
    pc_clock_advance(149);
    CHECK(strcmp(kinds(), "RRS") == 0 && log_[1].n == 731u);
    CHECK(sink_total == 11u * PC_SOUND_VBLANK_FRAMES);
}

/* [A] pc_clock_reset keeps the frame accumulator: the tenths carry across it. pc_sound_reset restarts it. */
static void test_reset_carry(void) {
    fresh(&counter);
    pc_clock_advance(1); /* 4.9: 4 frames, 9 tenths carried */
    CHECK(pc_sound_frames() == 4u);
    pc_clock_reset();
    pc_clock_advance(1); /* 9.8 in all: 9 (no carry would give 8) */
    CHECK(pc_sound_frames() == 9u);
    pc_sound_reset();
    pc_clock_advance(1); /* restarted: 4 again */
    CHECK(pc_sound_frames() == 4u && pc_sound_seq_ticks() == 0u);

    /* pc_clock_reset drops a tick owed to an uncovered vblank and a latched one */
    pc_sound_vblank(1);
    pc_clock_reset();
    pc_sound_vblank_seq();
    CHECK(pc_sound_seq_ticks() == 0u);
    pc_sound_set_seq_suppressed(PC_SOUND_SEQ_LATCH);
    pc_sound_vblank(0);
    pc_clock_reset();
    pc_sound_vblank_seq();
    CHECK(pc_sound_seq_ticks() == 0u);
    pc_sound_set_seq_suppressed(PC_SOUND_SEQ_SUPPRESSED_DEFAULT);
}

/* the frame totals in the log: every render brings the sink to due(k * 150) at the k-th boundary */
static int renders_on_boundaries(uint64_t base) {
    int i, k = 0;

    for (i = 0; i < n_log; i++) {
        if (log_[i].kind == 'R') {
            k++;
            if (log_[i].total + log_[i].n != base + (uint64_t)k * PC_SOUND_VBLANK_FRAMES) {
                return 0;
            }
        }
    }
    return 1;
}

/* The game callback, then seq_tick, then the next render; a suppressed stretch (SKIP and LATCH); a nested advance. */
static void test_hook_order(void) {
    uint64_t ticks0;
    u32 vb0;

    /* three plain vblanks */
    fresh(&recorder);
    pc_clock_set_vblank_fn(game_cb);
    pc_clock_advance(3 * PC_CLOCK_VBLANK_TICKS);
    CHECK(!log_overflow && strcmp(kinds(), "RGgSRGgSRGgS") == 0);
    CHECK(renders_on_boundaries(0));
    CHECK(pc_sound_seq_ticks() == 3u && pc_clock_vblanks() == 3u);

    /* SKIP: three suppressed vblanks render and do not tick; the first one after gets one tick */
    clear_log();
    (void)pc_clock_set_vblank_enabled(0);
    pc_clock_advance(3 * PC_CLOCK_VBLANK_TICKS);
    CHECK(strcmp(kinds(), "RRR") == 0);
    (void)pc_clock_set_vblank_enabled(1);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(strcmp(kinds(), "RRRRGgS") == 0);
    CHECK(renders_on_boundaries(3u * PC_SOUND_VBLANK_FRAMES));
    CHECK(pc_sound_seq_ticks() == 4u && pc_clock_vblanks() == 4u);

    /* LATCH: one tick held through the stretch, delivered after the next callback, before that vblank's own */
    clear_log();
    pc_sound_set_seq_suppressed(PC_SOUND_SEQ_LATCH);
    (void)pc_clock_set_vblank_enabled(0);
    pc_clock_advance(3 * PC_CLOCK_VBLANK_TICKS);
    CHECK(strcmp(kinds(), "RRR") == 0);
    (void)pc_clock_set_vblank_enabled(1);
    pc_clock_advance(2 * PC_CLOCK_VBLANK_TICKS);
    CHECK(strcmp(kinds(), "RRRRGgSSRGgS") == 0);
    CHECK(pc_sound_seq_ticks() == 4u + 1u + 2u);
    pc_sound_set_seq_suppressed(PC_SOUND_SEQ_SKIP);

    /* a nested advance: the callback moves 300 ticks (two more boundaries) inside itself. Those vblanks render inside it, get
     * no tick inside it and no callback of their own; the callback re-runs once after it returns, and each of the three vblanks
     * gets exactly one tick: its own after the run, the two nested ones after the re-run. */
    fresh(&recorder);
    pc_clock_set_vblank_fn(game_cb);
    nest = 2 * PC_CLOCK_VBLANK_TICKS;
    ticks0 = pc_sound_seq_ticks();
    vb0 = pc_clock_vblanks();
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(!log_overflow && strcmp(kinds(), "RGRRgSGgSS") == 0);
    CHECK(renders_on_boundaries(0));
    CHECK(pc_clock_vblanks() - vb0 == 3u && pc_sound_seq_ticks() - ticks0 == 3u);
    /* the clock is where the nested call left it (3 boundaries in); the next vblank is plain again */
    clear_log();
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(strcmp(kinds(), "RGgS") == 0 && pc_sound_seq_ticks() - ticks0 == 4u);
    pc_clock_set_vblank_fn(NULL);
}

/* A scripted game callback: on its call number `call` (0 = the first since script_start) it runs that call's steps in order,
 * between its 'G' and its 'g'. ST_SOUND_RESET is the sound side of pc_clock_reset (pc_clock_reset itself must not run inside a
 * callback: it restarts the clock's nesting depth under the advance that called the callback). */
typedef enum { ST_END, ST_DISABLE, ST_ENABLE, ST_ADVANCE, ST_SKIP, ST_LATCH, ST_SOUND_RESET } StepOp;

typedef struct {
    int call;
    StepOp op;
    u32 arg;
} Step;

static const Step *script;
static int script_calls;

static s32 script_cb(void) {
    const Step *st;
    int call = script_calls++;

    put('G', 0);
    for (st = script; st->op != ST_END; st++) {
        if (st->call != call) {
            continue;
        }
        switch (st->op) {
        case ST_DISABLE:
            (void)pc_clock_set_vblank_enabled(0);
            break;
        case ST_ENABLE:
            (void)pc_clock_set_vblank_enabled(1);
            break;
        case ST_ADVANCE:
            pc_clock_advance(st->arg);
            break;
        case ST_SKIP:
            pc_sound_set_seq_suppressed(PC_SOUND_SEQ_SKIP);
            break;
        case ST_LATCH:
            pc_sound_set_seq_suppressed(PC_SOUND_SEQ_LATCH);
            break;
        case ST_SOUND_RESET:
            pc_sound_clock_reset();
            break;
        case ST_END:
            break;
        }
    }
    put('g', 0);
    return 0;
}

/* a fresh clock in LATCH mode with the scripted callback installed */
static void script_start(const Step *steps) {
    fresh(&recorder);
    pc_sound_set_seq_suppressed(PC_SOUND_SEQ_LATCH);
    script = steps;
    script_calls = 0;
    pc_clock_set_vblank_fn(script_cb);
}

/* one vblank at the top level (not inside a callback); the kinds it logged are `want` */
static int vb(const char *want) {
    int ok;

    clear_log();
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    ok = !log_overflow && strcmp(kinds(), want) == 0;
    return ok;
}

#define V PC_CLOCK_VBLANK_TICKS

/* LATCH, the latch rule (sound_clock.h): a latched tick is delivered only by the post-hook of a run whose cover came after
 * the latch; one set during the run being completed waits for the next run. Every expected sequence is worked out by hand:
 * R = the render at a boundary, G/g = the callback starts/returns, S = a seq_tick. */
static void test_latch_rule(void) {
    /* 1. The review's case: the callback suppresses callbacks and a vblank falls due inside it. The run's own vblank gets one
     * tick (the latch came after the cover); further suppressed boundaries none; the first resumed callback two (the held
     * one, then its own). Before the fix the first line gave RGRgSS. */
    static const Step s1[] = {{0, ST_DISABLE, 0}, {0, ST_ADVANCE, V}, {0, ST_END, 0}};
    /* 2. Two suppressed vblanks nested in one callback, then re-enabled inside it: one tick held for both. */
    static const Step s2[] = {{0, ST_DISABLE, 0}, {0, ST_ADVANCE, 2 * V}, {0, ST_ENABLE, 0}, {0, ST_END, 0}};
    /* 3. A latch, then a change to SKIP inside the callback: the latch is dropped. 3b: LATCH set again (no change) keeps it. */
    static const Step s3[] = {{0, ST_DISABLE, 0}, {0, ST_ADVANCE, V}, {0, ST_SKIP, 0}, {0, ST_ENABLE, 0}, {0, ST_END, 0}};
    static const Step s3b[] = {{0, ST_DISABLE, 0}, {0, ST_ADVANCE, V}, {0, ST_LATCH, 0}, {0, ST_ENABLE, 0}, {0, ST_END, 0}};
    /* 4. The reset inside a callback: in call 0 it drops a latch held from before the cover and the run's own tick; in call 1
     * a latch set inside the run. */
    static const Step s4[] = {{0, ST_SOUND_RESET, 0}, {1, ST_DISABLE, 0}, {1, ST_ADVANCE, V}, {1, ST_SOUND_RESET, 0},
                              {1, ST_ENABLE, 0},      {0, ST_END, 0}};
    /* 5. Re-enabled inside the same callback, then an enabled vblank nested after the latch: the re-run's cover comes after
     * the latch, so the re-run delivers it (before the nested vblank's own tick). */
    static const Step s5[] = {{0, ST_DISABLE, 0}, {0, ST_ADVANCE, V}, {0, ST_ENABLE, 0}, {0, ST_ADVANCE, V}, {0, ST_END, 0}};
    /* 6. Deeper: latch, enabled, latch in one run: one tick for both latches after the re-run, plus the nested vblank's own. */
    static const Step s6[] = {{0, ST_DISABLE, 0}, {0, ST_ADVANCE, V}, {0, ST_ENABLE, 0}, {0, ST_ADVANCE, V},
                              {0, ST_DISABLE, 0}, {0, ST_ADVANCE, V}, {0, ST_ENABLE, 0}, {0, ST_END, 0}};
    /* 7. A latch inside the re-run (call 1): the re-run's own cover came before it, so it waits for the next vblank's run. */
    static const Step s7[] = {{0, ST_ADVANCE, V}, {1, ST_DISABLE, 0}, {1, ST_ADVANCE, V}, {1, ST_ENABLE, 0}, {0, ST_END, 0}};
    /* 8. A latch held from before the cover and one set during the run: the old one is delivered by this run, the new one by
     * the next. */
    static const Step s8[] = {{0, ST_DISABLE, 0}, {0, ST_ADVANCE, V}, {0, ST_ENABLE, 0}, {0, ST_END, 0}};

    script_start(s1);
    CHECK(vb("RGRgS"));
    CHECK(vb("R") && vb("R"));
    (void)pc_clock_set_vblank_enabled(1);
    CHECK(vb("RGgSS"));
    CHECK(vb("RGgS") && pc_sound_seq_ticks() == 4u);

    script_start(s2);
    CHECK(vb("RGRRgS"));
    CHECK(vb("RGgSS"));
    CHECK(vb("RGgS") && pc_sound_seq_ticks() == 4u);

    script_start(s3);
    CHECK(vb("RGRgS") && pc_sound_seq_suppressed() == PC_SOUND_SEQ_SKIP);
    CHECK(vb("RGgS") && pc_sound_seq_ticks() == 2u);
    script_start(s3b);
    CHECK(vb("RGRgS"));
    CHECK(vb("RGgSS") && pc_sound_seq_ticks() == 3u);

    script_start(s4);
    (void)pc_clock_set_vblank_enabled(0);
    CHECK(vb("R"));
    (void)pc_clock_set_vblank_enabled(1);
    CHECK(vb("RGg"));
    CHECK(vb("RGRg"));
    CHECK(vb("RGgS") && pc_sound_seq_ticks() == 1u);

    script_start(s5);
    CHECK(vb("RGRRgSGgSS"));
    CHECK(vb("RGgS") && pc_sound_seq_ticks() == 4u);

    script_start(s6);
    CHECK(vb("RGRRRgSGgSS"));
    CHECK(vb("RGgS") && pc_sound_seq_ticks() == 4u);

    script_start(s7);
    CHECK(vb("RGRgSGRgS"));
    CHECK(vb("RGgSS"));
    CHECK(vb("RGgS") && pc_sound_seq_ticks() == 5u);

    script_start(s8);
    (void)pc_clock_set_vblank_enabled(0);
    CHECK(vb("R"));
    (void)pc_clock_set_vblank_enabled(1);
    CHECK(vb("RGRgSS"));
    CHECK(vb("RGgSS"));
    CHECK(vb("RGgS") && pc_sound_seq_ticks() == 5u);

    pc_clock_set_vblank_fn(NULL);
    pc_sound_set_seq_suppressed(PC_SOUND_SEQ_SUPPRESSED_DEFAULT);
}

#undef V

/* An event (a CD audio block, or any API event that syncs first) sees the frames up to its own tick rendered before it applies. */
static void test_sync_before_event(void) {
    static const s16 lr[2 * 10] = {0};

    fresh(&recorder);
    pc_clock_advance(37);
    clear_log();
    pc_cd_advance(13); /* the model alone: nothing rendered yet */
    CHECK(n_log == 0);
    pc_sound_cd_input(lr, 10);
    /* 50 ticks in: due(50) = 245; 181 were rendered at 37, so 64 more before the input */
    CHECK(strcmp(kinds(), "RC") == 0 && log_[0].n == 64u && log_[1].total == due(50) && log_[1].n == 10u);

    /* pc_sound_sync itself, as a voice event would call it */
    clear_log();
    pc_cd_advance(3);
    pc_sound_sync();
    CHECK(n_log == 1 && sink_total == due(53));
    pc_sound_sync(); /* nothing new: no call */
    CHECK(n_log == 1);

    /* a sink change renders what is due to the old sink first; NULL = no sound work */
    clear_log();
    pc_cd_advance(10);
    pc_sound_set_sink(&counter);
    CHECK(n_log == 1 && sink_total == due(63) && count_total == 0u);
    pc_cd_advance(10);
    pc_sound_set_sink(NULL);
    CHECK(count_total == due(73) - due(63));
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    pc_sound_cd_input(lr, 10);
    CHECK(n_log == 1 && count_total == due(73) - due(63));
    pc_clock_reset(); /* the CD model was moved behind the clock's back */
}

void selftest_sound_clock(SelftestCheckFn check) {
    chk = check;
    test_vblank_frames();
    test_reset_carry();
    test_hook_order();
    test_latch_rule();
    test_sync_before_event();
    test_hour();
    pc_sound_set_sink(NULL);
    pc_clock_release();
}
