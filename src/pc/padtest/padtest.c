/* Test of the PC virtual clock, the libetc and pad HLE and the pad core (`make pc-test`): mask -> buffer bytes, the buffers' lengths and
 * states, the vblank count over spans, the order inside a vblank, VSync's modes, the CD layer's waits counting toward vblanks, and the
 * re-entrancy rules of src/pc/runtime/clock.h, and the game's idle and frame hooks (src/pc/runtime/hooks.c). No SDL3, no game code, no game data: the disc is a synthetic image built here. Every
 * expected value is hand-derived from psx-spx's pad bit table, the measured buffer bytes (.team/m6-design-r2-report.md E) or the model's
 * definition (vblank k falls at tick 150 * k), not computed by the code under test. Prints one summary line; exit 0 if every check
 * passed, 1 otherwise.
 *
 *     pc_padtest [WORKDIR]      (default build/pc/padtest-work, created if missing) */
#ifdef _WIN32
#include "../win/child_test_win.h"
#endif
#include "psyq/libapi.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgte.h"
#include "pc_hooks.h"

#include "cd_drive.h"
#include "cd_image.h"
#include "cd_model.h"
#include "clock.h"
#include "hooks.h"
#include "pad.h"
#include "pad_phase.h"
#include "pad_script.h"
#include "runtime.h"
#include "state_at.h"
#include "support_at.h"

#include <errno.h>
#include <setjmp.h>
#include <signal.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int n_checks, n_failed;

#define CHECK(cond) check((cond) != 0, #cond, __LINE__)

static void check(int ok, const char *what, int line) {
    n_checks++;
    if (!ok) {
        n_failed++;
        fprintf(stderr, "padtest.c:%d: FAILED: %s\n", line, what);
    }
}

/* ---- loud failures: the hook longjmps back; a fatal nobody expected ends the program ---- */

static jmp_buf fatal_jmp;
static char last_message[240];
static int expecting;

static void on_fatal(const char *message) {
    if (!expecting) {
        fprintf(stderr, "padtest.c: unexpected ps1_fatal: %s\n", message);
        printf("pc-padtest: FAIL (unexpected fatal: %s)\n", message);
        exit(1);
    }
    snprintf(last_message, sizeof(last_message), "%s", message);
    longjmp(fatal_jmp, 1);
}

static int message_has(const char *s) {
    return strstr(last_message, s) != NULL;
}

#define EXPECT_FATAL(stmt, needle)                                                                        \
    do {                                                                                                  \
        volatile int fatal_ = 0;                                                                          \
                                                                                                          \
        last_message[0] = 0;                                                                              \
        expecting = 1;                                                                                    \
        if (setjmp(fatal_jmp) == 0) {                                                                     \
            stmt;                                                                                         \
        } else {                                                                                          \
            fatal_ = 1;                                                                                   \
        }                                                                                                 \
        expecting = 0;                                                                                    \
        check(fatal_, "fatal expected: " #stmt, __LINE__);                                                \
        check(fatal_ && message_has(needle), "message has \"" needle "\": " #stmt, __LINE__);             \
        if (fatal_ && !message_has(needle)) {                                                             \
            fprintf(stderr, "  message was: %s\n", last_message);                                         \
        }                                                                                                 \
    } while (0)

/* ---- the synthetic image: 60 sectors, all plain data (Form 1), user data = the LBA ---- */

#define SECTORS 60

static char work[200];

static char *path_of(const char *name) {
    static char buf[2][300];
    static int next;
    char *p = buf[next++ & 1];

    snprintf(p, 300, "%s/%s", work, name);
    return p;
}

static int make_image(void) {
    FILE *f = fopen(path_of("disc.bin"), "wb");
    u8 raw[PC_CD_SECTOR_SIZE];
    s32 lba;
    const char *cue = "FILE \"disc.bin\" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n";

    if (f == NULL) {
        return -1;
    }
    for (lba = 0; lba < SECTORS; lba++) {
        u8 mm, ss, ff;

        memset(raw, (u8)lba, sizeof(raw));
        raw[0] = 0;
        memset(raw + 1, 0xFF, 10);
        raw[11] = 0;
        (void)pc_cd_lba_to_msf(lba, &mm, &ss, &ff);
        raw[12] = pc_cd_to_bcd(mm);
        raw[13] = pc_cd_to_bcd(ss);
        raw[14] = pc_cd_to_bcd(ff);
        raw[15] = 2;
        memset(raw + 16, 0, 8);
        raw[18] = raw[22] = 0x08;    /* data, not audio */
        if (fwrite(raw, 1, sizeof(raw), f) != sizeof(raw)) {
            fclose(f);
            return -1;
        }
    }
    if (fclose(f) != 0) {
        return -1;
    }
    f = fopen(path_of("disc.cue"), "wb");
    if (f == NULL) {
        return -1;
    }
    if (fwrite(cue, 1, strlen(cue), f) != strlen(cue)) {
        fclose(f);
        return -1;
    }
    return fclose(f) == 0 ? 0 : -1;
}

/* ---- the pad ---- */

typedef struct {
    u16 mask;
    u8 b0, b1;
    const char *what;
} PadCase;

/* psx-spx, "Digital Pad": byte 0 bit 0 SELECT, 1 L3, 2 R3, 3 START, 4 UP, 5 RIGHT, 6 DOWN, 7 LEFT; byte 1 bit 0 L2, 1 R2, 2 L1, 3 R1,
 * 4 TRIANGLE, 5 CIRCLE, 6 CROSS, 7 SQUARE; 0 = pressed. The values are written out by hand, one byte per button (the complement of its bit). */
static const PadCase pad_cases[] = {
    {0x0000, 0xFF, 0xFF, "none"},
    {PC_PAD_SELECT, 0xFE, 0xFF, "SELECT"},
    {PC_PAD_L3, 0xFD, 0xFF, "L3"},
    {PC_PAD_R3, 0xFB, 0xFF, "R3"},
    {PC_PAD_START, 0xF7, 0xFF, "START"},
    {PC_PAD_UP, 0xEF, 0xFF, "UP"},
    {PC_PAD_RIGHT, 0xDF, 0xFF, "RIGHT"},
    {PC_PAD_DOWN, 0xBF, 0xFF, "DOWN"},
    {PC_PAD_LEFT, 0x7F, 0xFF, "LEFT"},
    {PC_PAD_L2, 0xFF, 0xFE, "L2"},
    {PC_PAD_R2, 0xFF, 0xFD, "R2"},
    {PC_PAD_L1, 0xFF, 0xFB, "L1"},
    {PC_PAD_R1, 0xFF, 0xF7, "R1"},
    {PC_PAD_TRIANGLE, 0xFF, 0xEF, "TRIANGLE"},
    {PC_PAD_CIRCLE, 0xFF, 0xDF, "CIRCLE"},
    {PC_PAD_CROSS, 0xFF, 0xBF, "CROSS"},
    {PC_PAD_SQUARE, 0xFF, 0x7F, "SQUARE"},
    /* the measured cases (Redux, .team/m6-design-r2-report.md E): CROSS b1 BF, UP b0 EF, L1+START F7 FB, SQUARE b1 7F, none FF FF */
    {PC_PAD_L1 | PC_PAD_START, 0xF7, 0xFB, "L1+START"},
    {0xFFFF, 0x00, 0x00, "every button"},
    {PC_PAD_UP | PC_PAD_CROSS | PC_PAD_SELECT, 0xEE, 0xBF, "UP+CROSS+SELECT"},
};

#define N_PAD_CASES (sizeof(pad_cases) / sizeof(pad_cases[0]))

static void test_encode(void) {
    size_t i;
    u16 bit;

    for (i = 0; i < N_PAD_CASES; i++) {
        u8 out[4] = {0x11, 0x11, 0x11, 0x11};

        pc_pad_encode(pad_cases[i].mask, out);
        check(out[0] == 0x00 && out[1] == 0x41 && out[2] == pad_cases[i].b0 && out[3] == pad_cases[i].b1, pad_cases[i].what, __LINE__);
    }
    /* sixteen distinct bits, each in the buffer exactly once, as a 0 */
    for (bit = 1; bit != 0; bit = (u16)(bit << 1)) {
        u8 out[4];

        pc_pad_encode(bit, out);
        CHECK((u16)(out[2] | out[3] << 8) == (u16)~bit);
    }
}

typedef struct {
    u8 b[16];
} Buf;

static void fill_buf(Buf *b) {
    memset(b->b, 0xAA, sizeof(b->b));
}

static int buf_is(const Buf *b, const u8 *want, int n) {
    int i;

    for (i = 0; i < n; i++) {
        if (b->b[i] != want[i]) {
            return 0;
        }
    }
    return 1;
}

static int guard_ok(const Buf *b, int from) {
    int i;

    for (i = from; i < 16; i++) {
        if (b->b[i] != 0xAA) {
            return 0;
        }
    }
    return 1;
}

static void fresh(void) {
    pc_pad_reset();
    pc_clock_reset();
    ResetCallback();
}

static u16 source_mask;

static u16 test_source(void) {
    return source_mask;
}

static void test_buffers(void) {
    Buf p1, p2;
    size_t i;
    static const u8 none1[8] = {0x00, 0x41, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00};
    static const u8 port2[8] = {0xFF, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    fresh();
    fill_buf(&p1);
    fill_buf(&p2);
    InitPAD(p1.b, 8, p2.b, 8);
    /* InitPAD records and writes nothing; no refresh before StartPAD */
    CHECK(guard_ok(&p1, 0) && guard_ok(&p2, 0));
    pc_clock_advance(3 * PC_CLOCK_VBLANK_TICKS);
    CHECK(guard_ok(&p1, 0) && guard_ok(&p2, 0));
    /* StartPAD refreshes right away: port 1 {00 41 FF FF}, bytes 4..7 zero; port 2 {FF 00 ...}; nothing beyond the length */
    StartPAD();
    CHECK(buf_is(&p1, none1, 8) && guard_ok(&p1, 8));
    CHECK(buf_is(&p2, port2, 8) && guard_ok(&p2, 8));

    /* every case through the vblank: the mask set now shows at the next boundary, not before */
    for (i = 0; i < N_PAD_CASES; i++) {
        u8 want[8] = {0x00, 0x41, 0, 0, 0, 0, 0, 0};

        want[2] = pad_cases[i].b0;
        want[3] = pad_cases[i].b1;
        pc_pad_set_mask(pad_cases[i].mask);
        pc_clock_advance(pc_clock_ticks_to_vblank() - 1);
        /* not yet: the bytes of the previous case are still there one tick before the boundary */
        if (i > 0) {
            CHECK(p1.b[2] == pad_cases[i - 1].b0 && p1.b[3] == pad_cases[i - 1].b1);
        }
        pc_clock_advance(1);
        check(buf_is(&p1, want, 8) && guard_ok(&p1, 8), pad_cases[i].what, __LINE__);
        check(buf_is(&p2, port2, 8) && guard_ok(&p2, 8), pad_cases[i].what, __LINE__);
    }

    /* StopPAD: the buffers keep what they hold, a change of the mask does not show; StartPAD brings it in at once */
    pc_pad_set_mask(PC_PAD_SELECT);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(p1.b[2] == 0xFE);
    StopPAD();
    pc_pad_set_mask(PC_PAD_START);
    pc_clock_advance(4 * PC_CLOCK_VBLANK_TICKS);
    CHECK(p1.b[2] == 0xFE && p1.b[3] == 0xFF);
    StartPAD();
    CHECK(p1.b[2] == 0xF7 && p1.b[3] == 0xFF);

    /* InitPAD again stops the refresh and records new buffers; the old ones are not touched any more */
    {
        Buf q1, q2;

        fill_buf(&q1);
        fill_buf(&q2);
        pc_pad_set_mask(PC_PAD_UP);
        InitPAD(q1.b, 8, q2.b, 8);
        pc_clock_advance(2 * PC_CLOCK_VBLANK_TICKS);
        CHECK(guard_ok(&q1, 0) && guard_ok(&q2, 0) && p1.b[2] == 0xF7);
        StartPAD();
        CHECK(q1.b[2] == 0xEF && q1.b[3] == 0xFF && q2.b[0] == 0xFF);
    }

    /* lengths: never a byte past the length recorded, the pattern's first bytes when it is short */
    {
        static const struct {
            int len0, len1;
        } lens[] = {{1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}, {16, 16}, {0, 8}, {8, 0}, {0, 0}};
        size_t k;

        for (k = 0; k < sizeof(lens) / sizeof(lens[0]); k++) {
            Buf a, b;
            u8 want1[16] = {0x00, 0x41, 0xFE, 0xBF};    /* mask SELECT | ... below; bytes 4.. zero */
            u8 want2[16] = {0xFF};

            fill_buf(&a);
            fill_buf(&b);
            pc_pad_set_mask(PC_PAD_SELECT | PC_PAD_CROSS | PC_PAD_L2);
            want1[2] = 0xFE;
            want1[3] = 0xFF & ~(0x40 | 0x01);    /* CROSS b1 bit 6, L2 b1 bit 0 */
            InitPAD(a.b, a.b[0] == 0xAA && lens[k].len0 > 0 ? lens[k].len0 : 0, lens[k].len1 > 0 ? b.b : NULL, lens[k].len1);
            StartPAD();
            check(buf_is(&a, want1, lens[k].len0) && guard_ok(&a, lens[k].len0), "port 1 length", __LINE__);
            check(buf_is(&b, want2, lens[k].len1) && guard_ok(&b, lens[k].len1), "port 2 length", __LINE__);
            pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
            check(buf_is(&a, want1, lens[k].len0) && guard_ok(&a, lens[k].len0), "port 1 length after a vblank", __LINE__);
            check(buf_is(&b, want2, lens[k].len1) && guard_ok(&b, lens[k].len1), "port 2 length after a vblank", __LINE__);
        }
    }

    /* the mask can come from a source, asked at StartPAD and at every vblank; a source overrides set_mask */
    {
        Buf a, b;

        fill_buf(&a);
        fill_buf(&b);
        InitPAD(a.b, 4, b.b, 4);
        source_mask = PC_PAD_CROSS;
        CHECK(pc_pad_set_source(test_source) == NULL);
        StartPAD();
        CHECK(a.b[2] == 0xFF && a.b[3] == 0xBF && pc_pad_mask() == PC_PAD_CROSS);
        source_mask = PC_PAD_SQUARE;
        CHECK(a.b[3] == 0xBF);    /* not before the vblank */
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        CHECK(a.b[3] == 0x7F);
        pc_pad_set_mask(PC_PAD_UP);    /* the source wins */
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        CHECK(a.b[2] == 0xFF && a.b[3] == 0x7F);
        CHECK(pc_pad_set_source(NULL) == test_source);
        pc_pad_set_mask(PC_PAD_UP);
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        CHECK(a.b[2] == 0xEF && a.b[3] == 0xFF);
    }

    /* ChangeClearPAD: 0 and 1 are recorded and change nothing the game can see; anything else is a loud failure */
    {
        Buf a, b;

        fresh();
        fill_buf(&a);
        fill_buf(&b);
        InitPAD(a.b, 8, b.b, 8);
        StartPAD();
        ChangeClearPAD(0);
        CHECK(pc_pad_clear_mode() == 0);
        ChangeClearPAD(1);
        CHECK(pc_pad_clear_mode() == 1);
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        CHECK(buf_is(&a, none1, 8) && buf_is(&b, port2, 8));
        EXPECT_FATAL(ChangeClearPAD(2), "ChangeClearPAD");
        EXPECT_FATAL(ChangeClearPAD(-1), "ChangeClearPAD");
        SendPAD();    /* a no-op */
        CHECK(buf_is(&a, none1, 8));
    }

    /* the loud failures */
    {
        Buf a;

        fresh();
        fill_buf(&a);
        EXPECT_FATAL(StartPAD(), "before InitPAD");
        EXPECT_FATAL(InitPAD(NULL, 8, a.b, 8), "no buffer");
        EXPECT_FATAL(InitPAD(a.b, 8, NULL, 4), "no buffer");
        EXPECT_FATAL(InitPAD(a.b, -1, a.b, 8), "negative");
        EXPECT_FATAL(InitPAD(a.b, 8, a.b, -8), "negative");
        InitPAD(NULL, 0, NULL, 0);    /* two empty ports are fine */
        StartPAD();
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        CHECK(guard_ok(&a, 0));
    }
}

/* ---- the clock ---- */

/* the vblank count of the span (from, to] by the model's definition: vblank k falls at tick 150 * k, so a boundary at the end is in the
 * span and one at the start is not */
static u32 boundaries(uint64_t from, uint64_t to) {
    return (u32)(to / PC_CLOCK_VBLANK_TICKS - from / PC_CLOCK_VBLANK_TICKS);
}

/* advances `ticks` and checks the counter moved as many times as the span holds */
static void advance_checked(u32 ticks, int line) {
    uint64_t t0 = pc_clock_now();
    u32 v0 = pc_clock_vblanks();

    pc_clock_advance(ticks);
    check(pc_clock_now() == t0 + ticks, "time moved exactly", line);
    check(pc_clock_vblanks() - v0 == boundaries(t0, t0 + ticks), "vblanks of the span", line);
}

static void align_to_boundary(void) {
    uint64_t t = pc_clock_now();

    if (t % PC_CLOCK_VBLANK_TICKS != 0) {
        pc_clock_advance(pc_clock_ticks_to_vblank());
    }
    CHECK(pc_clock_now() % PC_CLOCK_VBLANK_TICKS == 0);
}

typedef struct {
    int kind;       /* 'V' a vblank callback, 'S' a CD sector */
    uint64_t at;
    u32 vblanks;    /* the counter as the callback saw it */
    u8 pad[4];      /* port 1's buffer as the callback saw it (V) */
} Ev;

static Ev evlog[256];
static int nev;
static Buf *watch_buf;     /* the buffer a V event copies */
static int fn_depth, fn_max_depth, fn_calls;

static void log_ev(int kind) {
    if (nev < 256) {
        evlog[nev].kind = kind;
        evlog[nev].at = pc_clock_now();
        evlog[nev].vblanks = pc_clock_vblanks();
        if (watch_buf != NULL) {
            memcpy(evlog[nev].pad, watch_buf->b, 4);
        }
    }
    nev++;
}

static s32 vblank_fn(void) {
    fn_calls++;
    fn_depth++;
    if (fn_depth > fn_max_depth) {
        fn_max_depth = fn_depth;
    }
    log_ev('V');
    fn_depth--;
    return 0;
}

static void reset_events(void) {
    nev = 0;
    fn_depth = fn_max_depth = fn_calls = 0;
    memset(evlog, 0, sizeof(evlog));
}

static int events_in_time_order(void) {
    int i;

    for (i = 1; i < nev && i < 256; i++) {
        if (evlog[i].at < evlog[i - 1].at) {
            return 0;
        }
    }
    return 1;
}

static void test_clock_spans(void) {
    uint64_t t;

    fresh();
    CHECK(pc_clock_vblanks() == 0 && pc_clock_vblank_enabled() == 1);
    CHECK(pc_clock_ticks_to_vblank() >= 1 && pc_clock_ticks_to_vblank() <= PC_CLOCK_VBLANK_TICKS);
    /* a span that stops one tick short does not hold the vblank, one more tick does */
    pc_clock_advance(pc_clock_ticks_to_vblank() - 1);
    CHECK(pc_clock_vblanks() == 0 && pc_clock_ticks_to_vblank() == 1);
    pc_clock_advance(1);
    CHECK(pc_clock_vblanks() == 1 && pc_clock_now() % PC_CLOCK_VBLANK_TICKS == 0);
    /* on the grid: the boundary at the start of a span is not in it, the one at its end is */
    advance_checked(0, __LINE__);
    advance_checked(1, __LINE__);
    advance_checked(149, __LINE__);
    advance_checked(150, __LINE__);
    advance_checked(300, __LINE__);
    advance_checked(299, __LINE__);
    advance_checked(1, __LINE__);
    advance_checked(151, __LINE__);
    advance_checked(149, __LINE__);
    advance_checked(150 * 10 + 7, __LINE__);
    advance_checked(150 * 72, __LINE__);
    advance_checked(0, __LINE__);
    {
        u32 v = pc_clock_vblanks();

        advance_checked(PC_CD_TICKS_PER_SECOND, __LINE__);    /* one second of model time: 60 vblanks */
        CHECK(pc_clock_vblanks() - v == 60);
    }
    /* the line counter: 263 per frame, exact on the grid, floor between */
    align_to_boundary();
    t = pc_clock_now();
    CHECK(pc_clock_lines() == (u32)(t / PC_CLOCK_VBLANK_TICKS * 263u));
    pc_clock_advance(75);    /* half a frame: 131.5 lines */
    CHECK(pc_clock_lines() == (u32)(t / PC_CLOCK_VBLANK_TICKS * 263u + 131u));
    pc_clock_advance(75);
    CHECK(pc_clock_lines() == (u32)(t / PC_CLOCK_VBLANK_TICKS * 263u + 263u));
}

static void test_vblank_order(void) {
    Buf p1, p2;
    u32 v0;

    fresh();
    fill_buf(&p1);
    fill_buf(&p2);
    InitPAD(p1.b, 8, p2.b, 8);
    StartPAD();
    watch_buf = &p1;
    reset_events();
    CHECK(pc_clock_set_vblank_fn(vblank_fn) == NULL);
    align_to_boundary();
    v0 = pc_clock_vblanks();
    /* the callback runs at the boundary's tick, after the counter and the pad refresh: it sees counter v0 + k and the new bytes */
    pc_pad_set_mask(PC_PAD_CROSS);
    advance_checked(PC_CLOCK_VBLANK_TICKS - 1, __LINE__);
    CHECK(nev == 0 && p1.b[3] == 0xFF);
    pc_clock_advance(1);
    CHECK(nev == 1 && evlog[0].kind == 'V' && evlog[0].at == pc_clock_now() && evlog[0].vblanks == v0 + 1);
    CHECK(evlog[0].pad[0] == 0x00 && evlog[0].pad[1] == 0x41 && evlog[0].pad[2] == 0xFF && evlog[0].pad[3] == 0xBF);
    pc_pad_set_mask(PC_PAD_UP);
    pc_clock_advance(2 * PC_CLOCK_VBLANK_TICKS);
    CHECK(nev == 3 && evlog[1].vblanks == v0 + 2 && evlog[2].vblanks == v0 + 3);
    CHECK(evlog[1].at == evlog[0].at + PC_CLOCK_VBLANK_TICKS && evlog[2].at == evlog[1].at + PC_CLOCK_VBLANK_TICKS);
    CHECK(evlog[1].pad[2] == 0xEF && evlog[2].pad[2] == 0xEF);
    CHECK(fn_calls == 3 && fn_max_depth == 1);

    /* VSyncCallback and ResetCallback are the same function, through the HLE */
    VSyncCallback(NULL);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(nev == 3);
    VSyncCallback(vblank_fn);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(nev == 4);
    ResetCallback();    /* removes the callback; the counter keeps counting */
    v0 = pc_clock_vblanks();
    pc_clock_advance(2 * PC_CLOCK_VBLANK_TICKS);
    CHECK(nev == 4 && pc_clock_vblanks() == v0 + 2);

    /* StopCallback: no counter, no pad, no callback, the grid goes on; ResetCallback turns it back on */
    VSyncCallback(vblank_fn);
    pc_pad_set_mask(PC_PAD_SELECT);
    v0 = pc_clock_vblanks();
    StopCallback();
    CHECK(pc_clock_vblank_enabled() == 0);
    pc_clock_advance(3 * PC_CLOCK_VBLANK_TICKS + 40);
    CHECK(pc_clock_vblanks() == v0 && nev == 4 && p1.b[2] == 0xEF);
    CHECK((pc_clock_now() + pc_clock_ticks_to_vblank()) % PC_CLOCK_VBLANK_TICKS == 0);
    ResetCallback();
    CHECK(pc_clock_vblank_enabled() == 1);
    VSyncCallback(vblank_fn);
    pc_clock_advance(pc_clock_ticks_to_vblank());
    CHECK(pc_clock_vblanks() == v0 + 1 && nev == 5 && p1.b[2] == 0xFE && evlog[4].at % PC_CLOCK_VBLANK_TICKS == 0);

    VSyncCallback(NULL);
    watch_buf = NULL;
}

/* the program's vblank observer (clock.h, step 4): which counter values it was called with and how many vblank callbacks had run by then */
static u32 obs_v[64];
static int obs_fn_calls[64], obs_n;

static void observer(u32 v) {
    if (obs_n < 64) {
        obs_v[obs_n] = v;
        obs_fn_calls[obs_n] = fn_calls;
    }
    obs_n++;
}

static void test_vblank_observer(void) {
    u32 v0;
    int i;

    fresh();
    VSyncCallback(vblank_fn);
    CHECK(pc_clock_set_vblank_observer(observer) == NULL);
    align_to_boundary();
    reset_events();
    obs_n = 0;
    v0 = pc_clock_vblanks();
    /* once per counted vblank, with the new counter, before the VSyncCallback function of that vblank */
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS - 1);
    CHECK(obs_n == 0);
    pc_clock_advance(1 + 2 * PC_CLOCK_VBLANK_TICKS);
    CHECK(obs_n == 3);
    for (i = 0; i < 3 && i < obs_n; i++) {
        CHECK(obs_v[i] == v0 + 1 + (u32)i && obs_fn_calls[i] == i);
    }
    /* no callback installed: still called */
    VSyncCallback(NULL);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(obs_n == 4 && obs_v[3] == v0 + 4);
    /* vblank handling off: nothing is counted, nothing is observed */
    StopCallback();
    pc_clock_advance(2 * PC_CLOCK_VBLANK_TICKS);
    CHECK(obs_n == 4);
    ResetCallback();
    /* it survives a power-on of the clock, and the previous one comes back when it is replaced */
    pc_clock_reset();
    pc_clock_advance(pc_clock_ticks_to_vblank());
    CHECK(obs_n == 5 && obs_v[4] == 1);
    CHECK(pc_clock_set_vblank_observer(NULL) == observer);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
    CHECK(obs_n == 5);
}

static void test_vsync_modes(void) {
    uint64_t t;
    u32 v0;
    s32 r1, r2;

    fresh();
    /* VSync(0) waits for the next vblank: it returns on the boundary, and a call right on one waits a whole frame */
    pc_clock_advance(37);
    v0 = pc_clock_vblanks();
    t = pc_clock_now();
    (void)VSync(0);
    CHECK(pc_clock_vblanks() == v0 + 1 && pc_clock_now() % PC_CLOCK_VBLANK_TICKS == 0 && pc_clock_now() > t);
    CHECK(pc_clock_now() - t == PC_CLOCK_VBLANK_TICKS - t % PC_CLOCK_VBLANK_TICKS);
    t = pc_clock_now();
    r1 = VSync(0);
    CHECK(pc_clock_now() == t + PC_CLOCK_VBLANK_TICKS && pc_clock_vblanks() == v0 + 2);
    CHECK(r1 == 263);    /* [A] the lines since the previous wait: one frame is 263 */
    r2 = VSync(0);
    CHECK(r2 == 263);

    /* VSync(1): returns at once, takes one tick, the value is the free-running line count and grows */
    t = pc_clock_now();
    r1 = VSync(1);
    CHECK(pc_clock_now() == t + 1 && (u32)r1 == (u32)((t + 1) * 263u / PC_CLOCK_VBLANK_TICKS));
    r2 = VSync(1);
    CHECK(pc_clock_now() == t + 2 && (u32)r2 == (u32)((t + 2) * 263u / PC_CLOCK_VBLANK_TICKS) && r2 - r1 >= 1 && r2 - r1 <= 2);
    /* the game's timing idiom: (VSync(1) - t) & 0xFFFF over a span of work; here a frame of 150 ticks is 263 lines, give or take the
     * floor */
    r1 = VSync(1);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS - 1);
    r2 = VSync(1);    /* (150 - 1) + 1 = 150 ticks after the first call returned */
    CHECK(((r2 - r1) & 0xFFFF) == 263);
    /* a spin on VSync(1) with the return unused ends: time passes by itself */
    v0 = pc_clock_vblanks();
    {
        int guard = 0;

        while (pc_clock_vblanks() == v0 && guard++ < 1000) {
            (void)VSync(1);
        }
        CHECK(guard < 1000 && guard >= 1);
    }

    /* VSync(n), n >= 2: waits until n vblanks have passed since the last wait [A]; returns at once if they have */
    (void)VSync(0);
    v0 = pc_clock_vblanks();
    t = pc_clock_now();
    (void)VSync(3);
    CHECK(pc_clock_now() == t + 3 * PC_CLOCK_VBLANK_TICKS && pc_clock_vblanks() == v0 + 3);
    pc_clock_advance(5 * PC_CLOCK_VBLANK_TICKS);    /* more than 3 frames pass on their own */
    t = pc_clock_now();
    v0 = pc_clock_vblanks();
    (void)VSync(3);
    CHECK(pc_clock_now() == t && pc_clock_vblanks() == v0);
    /* ... and the count restarts at that call */
    (void)VSync(2);
    CHECK(pc_clock_now() == t + 2 * PC_CLOCK_VBLANK_TICKS);
    /* the long wait of the card code: 0x48 = 72 vblanks */
    (void)VSync(0);
    t = pc_clock_now();
    v0 = pc_clock_vblanks();
    (void)VSync(0x48);
    CHECK(pc_clock_now() == t + 72 * PC_CLOCK_VBLANK_TICKS && pc_clock_vblanks() == v0 + 72);
    CHECK(VSync(0x48) >= 0);

    /* VSync before ResetCallback works (LOGO does that); ResetCallback restarts the count of VSync(n) from there */
    (void)VSync(0);
    pc_clock_advance(4 * PC_CLOCK_VBLANK_TICKS);
    ResetCallback();
    t = pc_clock_now();
    (void)VSync(2);
    CHECK(pc_clock_now() == t + 2 * PC_CLOCK_VBLANK_TICKS);

    /* what is not implemented is loud */
    EXPECT_FATAL((void)VSync(-1), "VSync(-1)");
    EXPECT_FATAL(SetVideoMode(1), "SetVideoMode");
    SetVideoMode(0);
    fresh();
    StopCallback();
    EXPECT_FATAL((void)VSync(0), "StopCallback");
    EXPECT_FATAL((void)VSync(5), "StopCallback");
    t = pc_clock_now();
    (void)VSync(1);    /* a poll needs no vblank */
    CHECK(pc_clock_now() == t + 1);
    ResetCallback();
    (void)VSync(0);
}

static void ready_cb(u8 intr, u8 *r) {
    (void)intr;
    (void)r;
    log_ev('S');
}

static void test_cd_and_clock(void) {
    char err[PC_CD_ERR_SIZE];
    u8 res[8], pos[4];
    uint64_t t0, t1, T;
    u32 v0, calls0;
    int polls;
    s32 ttv;

    CHECK(pc_cd_open_image(path_of("disc.cue"), err, sizeof(err)) == 0);
    fresh();
    reset_events();
    watch_buf = NULL;
    VSyncCallback(vblank_fn);

    /* the CD layer's blocking calls spend model time; with the clock installed that time holds vblanks, callbacks included */
    t0 = pc_clock_now();
    v0 = pc_clock_vblanks();
    calls0 = (u32)fn_calls;
    CHECK(CdInit() == 1);
    t1 = pc_clock_now();
    CHECK(t1 - t0 >= PC_CD_INIT_SECOND_TICKS);
    CHECK(pc_clock_vblanks() - v0 == boundaries(t0, t1) && boundaries(t0, t1) >= 7);
    CHECK((u32)fn_calls - calls0 == boundaries(t0, t1) && events_in_time_order());
    CHECK(fn_max_depth == 1);

    /* CdControlB (a wait for the last response), CdControl + CdSync(0) and a CdSync(1) poll loop: the same */
    CdIntToPos(20, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    t0 = pc_clock_now();
    v0 = pc_clock_vblanks();
    CHECK(CdControlB(PC_CD_CMD_SEEKP, pos, res) == 1);
    t1 = pc_clock_now();
    CHECK(pc_clock_vblanks() - v0 == boundaries(t0, t1));
    CdIntToPos(50, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    t0 = pc_clock_now();
    v0 = pc_clock_vblanks();
    CHECK(CdControl(PC_CD_CMD_SEEKP, pos, res) == 1);
    CHECK(CdSync(0, res) == 2);
    t1 = pc_clock_now();
    CHECK(t1 - t0 >= PC_CD_SEEK_SECOND_TICKS);    /* 30 sectors away: the full seek */
    CHECK(pc_clock_vblanks() - v0 == boundaries(t0, t1) && boundaries(t0, t1) >= 3);
    CdIntToPos(5, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    t0 = pc_clock_now();
    v0 = pc_clock_vblanks();
    CHECK(CdControl(PC_CD_CMD_SEEKP, pos, res) == 1);
    polls = 0;
    while (CdSync(1, res) == 0) {
        polls++;
    }
    t1 = pc_clock_now();
    CHECK(polls > 100 && t1 - t0 >= PC_CD_SEEK_SECOND_TICKS);
    CHECK(pc_clock_vblanks() - v0 == boundaries(t0, t1) && boundaries(t0, t1) >= 3);
    CHECK(events_in_time_order());

    /* without the hook the drive's time is the model's alone: vblanks wait for the clock's next call, then come late, one per missed boundary,
     * all at the time of that call */
    pc_clock_release();
    reset_events();
    t0 = pc_clock_now();
    v0 = pc_clock_vblanks();
    CdIntToPos(30, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControlB(PC_CD_CMD_SEEKP, pos, res) == 1);
    t1 = pc_clock_now();
    CHECK(t1 - t0 >= PC_CD_SEEK_SECOND_TICKS && pc_clock_vblanks() == v0 && nev == 0);
    CHECK(pc_cd_set_time_hook(pc_clock_advance) == NULL);    /* the hook was released; put back */
    pc_clock_advance(0);
    CHECK(pc_clock_vblanks() - v0 == boundaries(t0, t1) && (u32)nev == boundaries(t0, t1));
    CHECK(evlog[0].at == t1 && evlog[nev - 1].at == t1 && pc_clock_now() == t1);

    /* waiting across a read: sectors and vblanks both arrive in time order, and at the same tick the CD event comes first. Sector 20 is
     * asked for with a Setloc; ReadS's first response is PC_CD_ACK_TICKS after the call and the first sector
     * PC_CD_READ_FIRST_PERIODS periods later (1x speed: Init's mode, no Setmode). Start so that this tick is a boundary. */
    fresh();
    VSyncCallback(vblank_fn);
    reset_events();
    CdReadyCallback(ready_cb);
    CdIntToPos(20, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    {
        u32 delta = PC_CD_ACK_TICKS + PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_1X;    /* from the call to the first sector */
        u32 want = delta % PC_CLOCK_VBLANK_TICKS == 0 ? PC_CLOCK_VBLANK_TICKS : delta % PC_CLOCK_VBLANK_TICKS;

        while ((ttv = (s32)pc_clock_ticks_to_vblank()) != (s32)want) {
            pc_clock_advance(1);
        }
        t0 = pc_clock_now();
        reset_events();
        v0 = pc_clock_vblanks();
        T = t0 + delta;
        CHECK(T % PC_CLOCK_VBLANK_TICKS == 0);
        CHECK(CdControl(PC_CD_CMD_READS, NULL, res) == 1);
        CHECK(pc_clock_now() == t0 + PC_CD_ACK_TICKS);
        /* three frames of waiting, VSync(0) each: the vblanks at T - 150 + ..., T, T + 150 */
        {
            uint64_t before = pc_clock_now();
            int i;

            for (i = 0; i < 3; i++) {
                (void)VSync(0);
            }
            CHECK(pc_clock_vblanks() - v0 == boundaries(t0, pc_clock_now()) && pc_clock_now() >= before + 2 * PC_CLOCK_VBLANK_TICKS);
        }
        /* the log: every boundary after t0 up to now, the sector at T, in time order, the sector before the vblank of the same tick */
        {
            int i, sector_at = -1, vblank_at = -1, nv = 0, ns = 0;

            CHECK(events_in_time_order());
            for (i = 0; i < nev && i < 256; i++) {
                if (evlog[i].kind == 'S') {
                    ns++;
                    if (evlog[i].at == T) {
                        sector_at = i;
                    }
                } else {
                    nv++;
                    if (evlog[i].at == T) {
                        vblank_at = i;
                    }
                }
            }
            CHECK(ns == 1 && sector_at >= 0 && vblank_at == sector_at + 1);
            CHECK((u32)nv == boundaries(t0, pc_clock_now()));
            CHECK(nv >= 3);
        }
    }
    CdReadyCallback(NULL);
    VSyncCallback(NULL);
    {
        u8 r2[8];

        CHECK(CdControlB(PC_CD_CMD_PAUSE, NULL, r2) == 1);
    }
}

/* ---- a zero-tick advance still delivers what the CD model has due (review of r1: P1) ----
 *
 * During a read a Getstat's response and a sector fall due on the same tick T, and T is also a vblank boundary. The response comes first
 * (the command wins a tie); its sync callback issues another CdControl, whose wait finds the sector still due *now* and asks the time hook
 * for 0 ticks. That span must deliver the sector (and then the vblank of the tick), else nothing moves and the model-time timeout cannot
 * expire: a hang. The same through pc_cd_advance alone (no hook) completes with the same CD order. */
static int sync_calls;
static int sync_nested;

static void sync_cb_nested(u8 intr, u8 *r) {
    u8 res2[8];

    (void)intr;
    (void)r;
    log_ev('C');
    sync_calls++;
    if (sync_calls == 1) {
        sync_nested = 1;
        CHECK(CdControl(PC_CD_CMD_GETSTAT, NULL, res2) == 1);    /* waits inside the callback; its ack is at T + PC_CD_ACK_TICKS */
        sync_nested = 0;
    }
}

static void zero_tick_case(int with_hook) {
    char err[PC_CD_ERR_SIZE];
    u8 res[8], pos[4];
    uint64_t t0, T, t1;
    int n0;
    u32 v0, v1, delta = PC_CD_ACK_TICKS + PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_1X;
    u32 want = delta % PC_CLOCK_VBLANK_TICKS == 0 ? PC_CLOCK_VBLANK_TICKS : delta % PC_CLOCK_VBLANK_TICKS;

    CHECK(pc_cd_open_image(path_of("disc.cue"), err, sizeof(err)) == 0);
    fresh();
    CHECK(CdInit() == 1);
    VSyncCallback(vblank_fn);
    CdReadyCallback(ready_cb);
    CdSyncCallback(NULL);
    CdIntToPos(20, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    while ((s32)pc_clock_ticks_to_vblank() != (s32)want) {
        pc_clock_advance(1);
    }
    if (!with_hook) {
        pc_clock_release();
    }
    reset_events();
    sync_calls = sync_nested = 0;
    t0 = pc_clock_now();
    v0 = pc_clock_vblanks();
    T = t0 + delta;    /* the first sector, and a boundary */
    CHECK(T % PC_CLOCK_VBLANK_TICKS == 0);
    CHECK(CdControl(PC_CD_CMD_READS, NULL, res) == 1);    /* its first response is its last: no sync callback is installed yet */
    CdSyncCallback(sync_cb_nested);
    /* up to one tick before T: the Getstat's response (+PC_CD_ACK_TICKS) is then due at T, with the sector */
    if (with_hook) {
        pc_clock_advance((u32)(T - PC_CD_ACK_TICKS - pc_clock_now()));
    } else {
        pc_cd_advance((u32)(T - PC_CD_ACK_TICKS - pc_cd_now()));
    }
    CHECK(pc_clock_now() == T - PC_CD_ACK_TICKS);
    n0 = nev;    /* the vblank before T, with a hook, is already in the log */
    v1 = pc_clock_vblanks();
    CHECK(with_hook ? n0 == 1 && v1 == v0 + 1 : n0 == 0 && v1 == v0);
    CHECK(CdControl(PC_CD_CMD_GETSTAT, NULL, res) == 1);    /* returns once the first response, at T, is out: its callback ran in here */
    t1 = pc_clock_now();
    CHECK(sync_calls == 2 && sync_nested == 0);
    CHECK(t1 == T + PC_CD_ACK_TICKS);    /* the nested command's response at T + 1 */
    CHECK(nev >= n0 + 3);
    CHECK(evlog[n0].kind == 'C' && evlog[n0].at == T);    /* the response first, ... */
    CHECK(evlog[n0 + 1].kind == 'S' && evlog[n0 + 1].at == T);    /* ... then the sector it was tied with, inside the callback's wait ... */
    if (with_hook) {
        CHECK(nev == n0 + 4);
        CHECK(evlog[n0 + 2].kind == 'V' && evlog[n0 + 2].at == T && evlog[n0 + 2].vblanks == v1 + 1);    /* ... then the vblank of that tick */
        CHECK(evlog[n0 + 3].kind == 'C' && evlog[n0 + 3].at == T + PC_CD_ACK_TICKS);
        CHECK(pc_clock_vblanks() == v1 + 1);
    } else {
        CHECK(nev == n0 + 3);
        CHECK(evlog[n0 + 2].kind == 'C' && evlog[n0 + 2].at == T + PC_CD_ACK_TICKS);
        CHECK(pc_clock_vblanks() == v1);    /* nobody moved the clock */
        CHECK(pc_cd_set_time_hook(pc_clock_advance) == NULL);
        pc_clock_advance(0);    /* the boundary at T comes late, once, at the time of this call */
        CHECK(boundaries(t0, t1) == 2 && pc_clock_vblanks() == v0 + 2 && nev == n0 + 5);    /* the one before T and the one at T, both late */
        CHECK(evlog[n0 + 3].kind == 'V' && evlog[n0 + 3].at == t1 && evlog[n0 + 4].kind == 'V' && evlog[n0 + 4].at == t1);
    }
    CHECK(pc_clock_now() == T + PC_CD_ACK_TICKS);
    CHECK(events_in_time_order());
    CdSyncCallback(NULL);
    CdReadyCallback(NULL);
    VSyncCallback(NULL);
    CHECK(CdControlB(PC_CD_CMD_PAUSE, NULL, res) == 1);
}

static void test_zero_tick_cd(void) {
    zero_tick_case(1);
    zero_tick_case(0);
}

/* a vblank callback that makes a blocking CD call, and a CD callback that does the same, cross boundaries inside the callback */
static int first_call;

static s32 fn_with_cd(void) {
    fn_calls++;
    fn_depth++;
    if (fn_depth > fn_max_depth) {
        fn_max_depth = fn_depth;
    }
    log_ev('V');
    if (first_call) {
        first_call = 0;
        CHECK(CdInit() == 1);    /* about 1093 ticks: 7 vblanks fall inside the callback */
    }
    fn_depth--;
    return 0;
}

static void ready_cb_init(u8 intr, u8 *r) {
    (void)intr;
    (void)r;
    log_ev('S');
    if (first_call) {
        first_call = 0;
        CHECK(CdInit() == 1);
    }
}

static int recursions;

static void ready_cb_recurse(u8 intr, u8 *r) {
    (void)intr;
    (void)r;
    log_ev('S');
    recursions++;
    pc_clock_advance(PC_CD_SECTOR_TICKS_1X);    /* the next sector falls due inside: its callback comes in here */
}

static void test_reentrancy(void) {
    char err[PC_CD_ERR_SIZE];
    u8 res[8], pos[4];
    uint64_t t0, t1, target;
    u32 v0;
    int i;

    CHECK(pc_cd_open_image(path_of("disc.cue"), err, sizeof(err)) == 0);
    fresh();
    CHECK(CdInit() == 1);

    /* (a) a vblank callback whose CdInit waits across seven boundaries. The nested boundaries count and refresh the pad, but their callback
     * does not nest: it runs once more, after the first returns, however many came. The outer span ends at its own target. */
    VSyncCallback(fn_with_cd);
    align_to_boundary();
    reset_events();
    first_call = 1;
    t0 = pc_clock_now();
    v0 = pc_clock_vblanks();
    obs_n = 0;
    pc_clock_set_vblank_observer(observer);
    pc_clock_advance(PC_CLOCK_VBLANK_TICKS);    /* the vblank at the end of the span calls fn, which waits */
    pc_clock_set_vblank_observer(NULL);
    t1 = pc_clock_now();
    /* the observer saw every counted vblank once, in order, the nested ones included (the first one's callback is still running, and has not been observed late) */
    CHECK(obs_n >= 8 && (u32)obs_n == pc_clock_vblanks() - v0 && obs_v[0] == v0 + 1 && obs_v[obs_n - 1] == pc_clock_vblanks());
    for (i = 1; i < obs_n && i < 64; i++) {
        CHECK(obs_v[i] == obs_v[i - 1] + 1);
    }
    CHECK(t1 - t0 >= PC_CLOCK_VBLANK_TICKS + PC_CD_INIT_SECOND_TICKS);    /* the callback's wait moved time past the outer target */
    CHECK(pc_clock_vblanks() - v0 == boundaries(t0, t1) && boundaries(t0, t1) >= 8);
    CHECK(fn_max_depth == 1 && fn_calls == 2);    /* the first call and one deferred call, not eight */
    CHECK(evlog[0].at == t0 + PC_CLOCK_VBLANK_TICKS && evlog[0].vblanks == v0 + 1);    /* the first sees the counter at its own boundary */
    CHECK(evlog[1].at >= t0 + PC_CLOCK_VBLANK_TICKS + PC_CD_INIT_SECOND_TICKS && evlog[1].vblanks == pc_clock_vblanks());
    CHECK(events_in_time_order());
    /* time goes on from there, on the grid */
    advance_checked(PC_CLOCK_VBLANK_TICKS, __LINE__);

    /* (b) a CD callback, delivered inside the clock's own move of the model, whose CdInit waits across seven boundaries: the vblank
     * callbacks run inside the CD callback, in time order, and the outer span (longer than the wait) ends at its target with the
     * vblank count exact */
    VSyncCallback(vblank_fn);
    CdReadyCallback(ready_cb_init);
    CdIntToPos(20, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CHECK(CdControl(PC_CD_CMD_READS, NULL, res) == 1);
    reset_events();
    first_call = 1;
    t0 = pc_clock_now();
    v0 = pc_clock_vblanks();
    target = t0 + 3000;
    pc_clock_advance(3000);
    t1 = pc_clock_now();
    CHECK(t1 >= target);
    CHECK(pc_clock_vblanks() - v0 == boundaries(t0, t1));
    CHECK(events_in_time_order() && fn_max_depth == 1);
    /* the first sector's callback ran (S), and the CdInit inside it was cut short by nothing: seven or more V events came after it */
    {
        int s_at = -1, nv_after = 0;

        for (i = 0; i < nev && i < 256; i++) {
            if (evlog[i].kind == 'S' && s_at < 0) {
                s_at = i;
            } else if (evlog[i].kind == 'V' && s_at >= 0) {
                nv_after++;
            }
        }
        CHECK(s_at >= 0 && nv_after >= 7);
    }
    CdReadyCallback(NULL);
    VSyncCallback(NULL);

    /* (c) a CD callback that moves the clock itself, each time delivering the next sector inside: the nesting is limited, loudly */
    CHECK(CdInit() == 1);
    CdIntToPos(20, pos);
    CHECK(CdControlB(PC_CD_CMD_SETLOC, pos, res) == 1);
    CdReadyCallback(ready_cb_recurse);
    CHECK(CdControl(PC_CD_CMD_READS, NULL, res) == 1);
    recursions = 0;
    reset_events();
    EXPECT_FATAL(pc_clock_advance(60 * PC_CD_SECTOR_TICKS_1X), "nested");
    CHECK(recursions >= 10);
    /* the fatal left the nesting where it was (the test's longjmp skipped the unwinding): a reset is what a program does */
    fresh();
    CdReadyCallback(NULL);
    CHECK(CdInit() == 1);
    advance_checked(PC_CLOCK_VBLANK_TICKS, __LINE__);
}

/* a model that stops moving time cannot hit its own time-out (the zero-tick hang this test guards against): a wall-clock guard turns the hang
 * into a FAIL. The whole program takes well under a second. */
static void on_alarm(int sig) {
    static const char msg[] = "pc-padtest: FAIL (no progress in 20 s: a wait that never moves time)\n";

    (void)sig;
    if (write(1, msg, sizeof(msg) - 1) < 0) {
        _exit(1);
    }
    _exit(1);
}

static PcPassEvent *pass_events;
static unsigned *pass_event_count;
static unsigned pass_at_limit;

static void record_pass_event(const PcPassEvent *ev) {
    if (*pass_event_count < 16) {
        pass_events[*pass_event_count] = *ev;
    }
    (*pass_event_count)++;
}

/* PC_HOOK(idle) and PC_HOOK(frame) (src/pc/runtime/hooks.c; M7 task 12). They live in this program because the clock is what the idle hook
 * spends and what this program already measures span by span; the callbacks the hook must deliver are counted with vblank_fn. */
static int limit_calls;
static u32 limit_seen_completed;

static void on_limit(void) {
    limit_calls++;
    limit_seen_completed = pc_hooks_frames_completed();
}

static void on_limit_sees_events(void) {
    limit_calls++;
    pass_at_limit = *pass_event_count;
}

/* the game's wait (src/main/game.c): a counter only the vblank callback raises, spun on until it reaches `lim` */
static volatile s32 game_count;

static s32 game_vblank_fn(void) {
    game_count += 1;
    return game_count;
}

static void test_idle_and_frame_hooks(void) {
    static const u32 offsets[] = {0, 1, 37, 149, 150, 151};
    u32 i, k, v0, calls;
    uint64_t t;

    watch_buf = NULL;
    /* one idle call is one vblank, from any point inside a span, with the callback run once and the time on the boundary after */
    for (i = 0; i < sizeof(offsets) / sizeof(offsets[0]); i++) {
        fresh();
        pc_clock_set_vblank_fn(vblank_fn);
        align_to_boundary();
        pc_clock_advance(offsets[i]);     /* 150 and 151 hold a vblank of their own: the log starts after them */
        reset_events();
        for (k = 1; k <= 5; k++) {
            t = pc_clock_now();
            v0 = pc_clock_vblanks();
            calls = (u32)fn_calls;
            pc_hook_idle(1);
            CHECK(pc_clock_vblanks() - v0 == 1);
            CHECK((u32)fn_calls - calls == 1);
            CHECK(pc_clock_now() % PC_CLOCK_VBLANK_TICKS == 0);
            CHECK(pc_clock_now() > t && pc_clock_now() - t <= PC_CLOCK_VBLANK_TICKS);
        }
        CHECK(nev == 5 && events_in_time_order());
        CHECK(evlog[4].vblanks == pc_clock_vblanks());      /* the callback saw the counter already raised */
    }
    /* a boundary due and not yet handled (a pc_cd_advance made behind the clock's back) is the one the hook handles: still one vblank,
     * no time moved */
    fresh();
    reset_events();
    pc_clock_set_vblank_fn(vblank_fn);
    pc_clock_advance(pc_clock_ticks_to_vblank() - 1);
    pc_cd_advance(1);                                       /* the boundary passes unseen */
    CHECK(pc_clock_vblanks() == 0 && pc_clock_ticks_to_vblank() == 0);
    t = pc_clock_now();
    pc_hook_idle(1);
    CHECK(pc_clock_vblanks() == 1 && fn_calls == 1 && pc_clock_now() == t);
    pc_hook_idle(1);
    CHECK(pc_clock_vblanks() == 2 && fn_calls == 2 && pc_clock_now() == t + PC_CLOCK_VBLANK_TICKS);
    /* vblank handling off (StopCallback): time still reaches the boundary, but there is no counter and no callback */
    CHECK(pc_clock_set_vblank_enabled(0) == 1);
    t = pc_clock_now();
    pc_hook_idle(1);
    CHECK(pc_clock_vblanks() == 2 && fn_calls == 2 && pc_clock_now() == t + PC_CLOCK_VBLANK_TICKS);
    pc_clock_set_vblank_enabled(1);

    /* the game's own wait, as written in Game_run_frame_loop: `lim` vsyncs of the callback end it after exactly `lim` idle calls */
    for (i = 1; i <= 3; i++) {
        fresh();
        game_count = 0;
        pc_clock_set_vblank_fn(game_vblank_fn);
        k = 0;
        do {
            pc_hook_idle(game_count < (s32)i);
            k++;
        } while (game_count < (s32)i && k < 10);
        CHECK(k == i && game_count == (s32)i);
    }
    /* a wait already satisfied (count equal to or above the limit, or a limit of 0): no time, no vblank, no callback, from any point in a
     * span, and the loop is left after its one pass */
    {
        static const s32 starts[][2] = {{2, 2}, {3, 2}, {0, 0}, {5, 0}};   /* count, limit */
        u32 off;

        for (i = 0; i < sizeof(starts) / sizeof(starts[0]); i++) {
            for (off = 0; off < 3; off++) {
                fresh();
                pc_clock_set_vblank_fn(game_vblank_fn);
                align_to_boundary();
                pc_clock_advance(off * 70);
                game_count = starts[i][0];                  /* after the set-up: its vblanks raised the count */
                t = pc_clock_now();
                v0 = pc_clock_vblanks();
                k = 0;
                do {
                    pc_hook_idle(game_count < starts[i][1]);
                    k++;
                } while (game_count < starts[i][1] && k < 10);
                CHECK(k == 1 && game_count == starts[i][0]);
                CHECK(pc_clock_now() == t && pc_clock_vblanks() == v0);
            }
        }
        pc_hook_idle(0);                                    /* the call itself, plain */
    }
    pc_clock_set_vblank_fn(NULL);

    /* the frame bound: the n-th call of PC_HOOK(frame) finds n - 1 passes completed; the limit's call comes once */
    pc_hooks_set_frame_limit(0, NULL);
    CHECK(pc_hooks_frames_completed() == 0);
    pc_hook_frame();
    CHECK(pc_hooks_frames_completed() == 0);            /* the start of pass 0: nothing completed */
    pc_hook_frame();
    CHECK(pc_hooks_frames_completed() == 1);
    for (i = 0; i < 100; i++) {
        pc_hook_frame();                                 /* no bound: no callback (it is NULL here) */
    }
    CHECK(pc_hooks_frames_completed() == 101);
    limit_calls = 0;
    pc_hooks_set_frame_limit(3, on_limit);              /* resets the count */
    CHECK(pc_hooks_frames_completed() == 0);
    pc_hook_frame();
    pc_hook_frame();
    pc_hook_frame();
    CHECK(pc_hooks_frames_completed() == 2 && limit_calls == 0);   /* three passes started, two complete */
    pc_hook_frame();
    CHECK(pc_hooks_frames_completed() == 3 && limit_calls == 1 && limit_seen_completed == 3);
    pc_hook_frame();                                     /* a handler that returns: counting goes on, the bound is not met twice */
    CHECK(pc_hooks_frames_completed() == 4 && limit_calls == 1);
    pc_hooks_set_frame_limit(1, on_limit);
    pc_hook_frame();
    CHECK(limit_calls == 1);
    pc_hook_frame();
    CHECK(limit_calls == 2 && limit_seen_completed == 1);
    pc_hooks_set_frame_limit(0, NULL);
    CHECK(pc_hooks_frames_completed() == 0);

    /* --frames: a count from 1 to 2^31 - 1, digits only */
    {
        static const struct { const char *text; int ok; u32 value; } cases[] = {
            {"1", 1, 1}, {"10", 1, 10}, {"600", 1, 600}, {"007", 1, 7}, {"2147483647", 1, 2147483647u},
            {"0", 0, 0}, {"", 0, 0}, {"-1", 0, 0}, {"+5", 0, 0}, {" 5", 0, 0}, {"5 ", 0, 0}, {"5x", 0, 0}, {"abc", 0, 0}, {"0x10", 0, 0},
            {"2147483648", 0, 0}, {"4294967296", 0, 0}, {"99999999999999999999999", 0, 0},
        };
        u32 out;

        for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
            out = 0xDEADBEEFu;
            if (cases[i].ok) {
                CHECK(pc_hooks_parse_frames(cases[i].text, &out) == 0 && out == cases[i].value);
            } else {
                CHECK(pc_hooks_parse_frames(cases[i].text, &out) == -1 && out == 0xDEADBEEFu);
            }
        }
        CHECK(pc_hooks_parse_frames(NULL, &out) == -1);
    }

    /* the moments (docs/pc-port/same-moment-frames.md, "Same-moment frames"): the grammar, and what the two hooks count */
    {
        static const struct { const char *text; int ok; int after_cd; u32 pass, cd, since; } cases[] = {
            {"pass:1", 1, 0, 1, 0, 0}, {"pass:300", 1, 0, 300, 0, 0}, {"pass:2147483647", 1, 0, 2147483647u, 0, 0},
            {"cd:1+1", 1, 1, 0, 1, 1}, {"cd:7+300", 1, 1, 0, 7, 300}, {"cd:12+2147483647", 1, 1, 0, 12, 2147483647u},
            {"pass:0", 0, 0, 0, 0, 0}, {"pass:", 0, 0, 0, 0, 0}, {"pass:-1", 0, 0, 0, 0, 0}, {"pass:+1", 0, 0, 0, 0, 0}, {"pass:5 ", 0, 0, 0, 0, 0},
            {" pass:5", 0, 0, 0, 0, 0}, {"pass:5x", 0, 0, 0, 0, 0}, {"pass:2147483648", 0, 0, 0, 0, 0}, {"PASS:5", 0, 0, 0, 0, 0},
            {"cd:0+5", 0, 0, 0, 0, 0}, {"cd:5+0", 0, 0, 0, 0, 0}, {"cd:5", 0, 0, 0, 0, 0}, {"cd:5+", 0, 0, 0, 0, 0}, {"cd:+5", 0, 0, 0, 0, 0},
            {"cd:1+2+3", 0, 0, 0, 0, 0}, {"cd:1+2 ", 0, 0, 0, 0, 0}, {"cd:99999999999+1", 0, 0, 0, 0, 0}, {"vblank:5", 0, 0, 0, 0, 0}, {"", 0, 0, 0, 0, 0},
        };
        PcMoment m;
        PcPassEvent ev;
        char err[160];

        for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
            memset(&m, 0xAB, sizeof(m));
            err[0] = 0;
            if (cases[i].ok) {
                CHECK(pc_moment_parse(cases[i].text, &m, err, sizeof(err)) == 0);
                CHECK(m.after_cd == cases[i].after_cd && m.pass == cases[i].pass && m.cd == cases[i].cd && m.since == cases[i].since);
            } else {
                CHECK(pc_moment_parse(cases[i].text, &m, err, sizeof(err)) == -1);
                CHECK(strstr(err, "not pass:P or cd:N+K") != NULL && strstr(err, cases[i].text) != NULL);
            }
        }
        CHECK(pc_moment_parse("pass:0", &m, NULL, 0) == -1);

        /* a moment is met at one event only */
        pc_moment_parse("pass:3", &m, err, sizeof(err));
        ev.pass = 3; ev.cd = 9; ev.since = 4;
        CHECK(pc_moment_met(&m, &ev) == 1);
        ev.pass = 4;
        CHECK(pc_moment_met(&m, &ev) == 0);
        pc_moment_parse("cd:2+3", &m, err, sizeof(err));
        ev.pass = 1; ev.cd = 2; ev.since = 3;
        CHECK(pc_moment_met(&m, &ev) == 1);
        ev.since = 4;
        CHECK(pc_moment_met(&m, &ev) == 0);
        ev.cd = 3; ev.since = 3;
        CHECK(pc_moment_met(&m, &ev) == 0);
    }
    {
        /* the observer sees the counters as the hooks leave them: top 1 is the first arrival, `since` counts the tops after the latest
         * Cd_request_finish (0 before any), the observer is called before the frame bound, NULL removes it */
        static PcPassEvent seen[16];
        static unsigned nseen;
        u32 expect_pass[] = {1, 2, 3, 4, 5, 6, 7};
        u32 expect_cd[] = {0, 0, 1, 1, 1, 2, 2};
        u32 expect_since[] = {0, 0, 1, 2, 3, 1, 2};

        nseen = 0;
        pc_hooks_set_frame_limit(0, NULL);                  /* restarts the counters, the checkpoint count too */
        pc_hooks_set_pass_observer(record_pass_event);
        pass_events = seen;
        pass_event_count = &nseen;
        pc_hook_frame();                                    /* pass 1 */
        pc_hook_frame();                                    /* pass 2 */
        pc_hook_checkpoint();                               /* CD request 1 completes */
        pc_hook_frame();                                    /* pass 3 = cd:1+1 */
        pc_hook_frame();
        pc_hook_frame();
        pc_hook_checkpoint();                               /* CD request 2 */
        pc_hook_frame();
        pc_hook_frame();
        CHECK(nseen == 7);
        for (i = 0; i < nseen && i < 7; i++) {
            CHECK(seen[i].pass == expect_pass[i] && seen[i].cd == expect_cd[i] && seen[i].since == expect_since[i]);
        }
        pc_hook_checkpoint();                               /* two checkpoints in a row: the second starts the count over */
        pc_hook_checkpoint();
        pc_hook_frame();
        CHECK(nseen == 8 && seen[7].pass == 8 && seen[7].cd == 4 && seen[7].since == 1);
        pc_hooks_set_pass_observer(NULL);
        pc_hook_frame();
        CHECK(nseen == 8);
        pc_hooks_set_frame_limit(0, NULL);                  /* restarts: pass 1, no CD request yet */
        pc_hooks_set_pass_observer(record_pass_event);
        pc_hook_frame();
        CHECK(nseen == 9 && seen[8].pass == 1 && seen[8].cd == 0 && seen[8].since == 0);
        /* the observer comes before the frame bound's callback */
        limit_calls = 0;
        pass_at_limit = 0;
        pc_hooks_set_frame_limit(1, on_limit_sees_events);
        pc_hook_frame();
        pc_hook_frame();                                    /* the limit's call: the observer already ran for this top */
        CHECK(limit_calls == 1 && pass_at_limit == nseen);
        pc_hooks_set_pass_observer(NULL);
        pc_hooks_set_frame_limit(0, NULL);
    }
}


/* scripted pad input (src/pc/runtime/pad_script.c, `pc_game --press`; docs/pc-port/clock-and-pad.md, "Scripted input"): the grammar, the press and
 * release tops by hand-counted events, the overlap rule, and the mask through the hooks and the pad core into port 1's buffer */
static unsigned input_order[4], input_n;

static void input_obs(const PcPassEvent *ev) {
    input_order[input_n++ & 3] = ev->pass * 10 + 1;
}

static void pass_obs(const PcPassEvent *ev) {
    input_order[input_n++ & 3] = ev->pass * 10 + 2;
}

static void top(u32 pass, u32 cd, u32 since, u16 want, int want_changed, int line) {
    PcPassEvent ev;
    int changed = -1;
    u16 mask;

    ev.pass = pass;
    ev.cd = cd;
    ev.since = since;
    mask = pc_pad_script_step(&ev, &changed);
    check(mask == want && changed == want_changed, "pc_pad_script_step", line);
}

#define TOP(pass, cd, since, want, changed) top(pass, cd, since, want, changed, __LINE__)

/* PC_HOOK(matrix_trans_zero) (src/pc/runtime/hooks.c; M7 stage 6): the three translation words of a MATRIX (offset 0x14, 12 bytes) are
 * set to 0 and nothing else changes: a 32-byte block of a non-zero pattern, with a guard on both sides, before and after. */
static void test_matrix_trans_zero(void) {
    union {
        u8 b[48];
        MATRIX m;
    } blk;
    u8 want[48];
    int i;

    for (i = 0; i < 48; i++) {
        blk.b[i] = (u8)(0xA5 ^ i);
        want[i] = blk.b[i];
    }
    for (i = 0x14; i < 0x20; i++) {
        want[i] = 0;
    }
    pc_hook_matrix_trans_zero(&blk.m);
    CHECK(memcmp(blk.b, want, 48) == 0);
    CHECK(blk.m.t[0] == 0 && blk.m.t[1] == 0 && blk.m.t[2] == 0);
    CHECK(offsetof(MATRIX, t) == 0x14 && sizeof(MATRIX) == 0x20);
    pc_hook_matrix_trans_zero(&blk.m); /* idempotent */
    CHECK(memcmp(blk.b, want, 48) == 0);
}

static void test_pad_script(void) {
    char err[200];
    static const struct { const char *moment, *what; int ok; } adds[] = {
        {"pass:5", "START", 1}, {"cd:9+400", "CROSS,8", 1}, {"cd:9+400", "START+CROSS", 1}, {"cd:9+400", "L1+R1+SQUARE,1", 1},
        {"cd:9+400", "SELECT,1000000", 1},
        {"pass:0", "START", 0}, {"vblank:5", "START", 0}, {"pass:5", "start", 0}, {"pass:5", "", 0}, {"pass:5", ",6", 0},
        {"pass:5", "START,", 0}, {"pass:5", "START,0", 0}, {"pass:5", "START,-1", 0}, {"pass:5", "START,1000001", 0},
        {"pass:5", "START,6x", 0}, {"pass:5", "START+", 0},
        {"pass:5", "+START", 0}, {"pass:5", "START++CROSS", 0}, {"pass:5", "START CROSS", 0}, {"pass:5", "L3", 0}, {"pass:5", "STARTS", 0},
        {"pass:5", "START,6,7", 0}, {"pass:5", "START,99999999999999999999", 0},
        {"pass:5", "L1+L1+L1+L1+L1+L1+L1+L1+L1+L1+L1+L1+L1+L1+L1+L1+L1+L1", 1},      /* a repeated name is one button: no length limit */
        /* all 14 buttons, 72 characters */
        {"pass:5", "SELECT+START+UP+RIGHT+DOWN+LEFT+L1+L2+R1+R2+TRIANGLE+CIRCLE+CROSS+SQUARE,3", 1},
    };
    size_t i;
    int j;

    pc_pad_script_reset();
    CHECK(pc_pad_script_count() == 0);
    for (i = 0; i < sizeof(adds) / sizeof(adds[0]); i++) {
        int before = pc_pad_script_count();

        err[0] = 0;
        if (adds[i].ok) {
            CHECK(pc_pad_script_add(adds[i].moment, adds[i].what, err, sizeof(err)) == 0 && pc_pad_script_count() == before + 1);
        } else {
            CHECK(pc_pad_script_add(adds[i].moment, adds[i].what, err, sizeof(err)) == -1 && pc_pad_script_count() == before &&
                  err[0] != 0);
        }
    }
    CHECK(pc_pad_button_from_name("START", 5) == PC_PAD_START && pc_pad_button_from_name("STARTX", 6) == 0 &&
          pc_pad_button_from_name("STAR", 4) == 0 && pc_pad_button_from_name("", 0) == 0);
    CHECK(pc_pad_button_from_name("TRIANGLE", 8) == PC_PAD_TRIANGLE && pc_pad_button_from_name("SQUARE", 6) == PC_PAD_SQUARE);
    pc_pad_script_reset();
    for (j = 0; j < PC_PAD_SCRIPT_MAX; j++) {
        CHECK(pc_pad_script_add("pass:1", "UP", err, sizeof(err)) == 0);
    }
    CHECK(pc_pad_script_add("pass:1", "UP", err, sizeof(err)) == -1 && pc_pad_script_count() == PC_PAD_SCRIPT_MAX);

    /* one press, the default hold (6): down at the moment's top, still down at the next 5, up at the 6th after */
    pc_pad_script_reset();
    CHECK(pc_pad_script_add("cd:2+3", "START", err, sizeof(err)) == 0);
    TOP(100, 1, 9, 0, 0);
    TOP(101, 2, 2, 0, 0);
    TOP(102, 2, 3, PC_PAD_START, 1);                    /* the moment: cd 2, 3rd top after it */
    TOP(103, 2, 4, PC_PAD_START, 0);
    TOP(107, 2, 8, PC_PAD_START, 0);                    /* pass 102 + 5: the 6th top that holds it */
    TOP(108, 2, 9, 0, 1);                               /* pass 102 + 6 = 108: released */
    TOP(109, 2, 10, 0, 0);
    CHECK(pc_pad_script_fired() == 1 && pc_pad_script_released() == 1);
    TOP(110, 2, 3, 0, 0);                               /* the moment again (a restarted count): a press fires once */
    CHECK(pc_pad_script_fired() == 1);

    /* the events of a step: the press that fires and the press that is released, in press order, with the text they were given */
    {
        PcPadScriptEvent e[4];

        pc_pad_script_reset();
        CHECK(pc_pad_script_add("cd:2+3", "START+CROSS,2", err, sizeof(err)) == 0);
        CHECK(pc_pad_script_add("pass:104", "UP", err, sizeof(err)) == 0);
        TOP(101, 2, 2, 0, 0);
        CHECK(pc_pad_script_events(e, 4) == 0);
        TOP(102, 2, 3, PC_PAD_START | PC_PAD_CROSS, 1);
        CHECK(pc_pad_script_events(e, 4) == 1 && e[0].index == 1 && e[0].released == 0 && strcmp(e[0].moment, "cd:2+3") == 0 &&
              strcmp(e[0].buttons, "START+CROSS") == 0 && e[0].hold == 2);
        TOP(103, 2, 4, PC_PAD_START | PC_PAD_CROSS, 0);
        CHECK(pc_pad_script_events(e, 4) == 0);                 /* nothing happened at this top: the list is the last step's only */
        TOP(104, 2, 5, PC_PAD_UP, 1);                           /* press 1 comes up (102 + 2) and press 2 goes down, one top */
        CHECK(pc_pad_script_events(e, 4) == 2 && e[0].index == 1 && e[0].released == 1 && e[1].index == 2 && e[1].released == 0 &&
              strcmp(e[1].moment, "pass:104") == 0 && strcmp(e[1].buttons, "UP") == 0 && e[1].hold == PC_PAD_SCRIPT_HOLD);
        CHECK(pc_pad_script_events(e, 1) == 1 && e[0].index == 1);          /* a short buffer truncates */
        TOP(110, 2, 11, 0, 1);
        CHECK(pc_pad_script_events(e, 4) == 1 && e[0].index == 2 && e[0].released == 1);
    }

    /* the event text is rendered from the parsed press: the buttons in the list's order, each once, the moment in canonical form; all 14
     * buttons given in reverse order with a repeat make the full 72-character chord */
    {
        PcPadScriptEvent e[2];
        static const u16 all = PC_PAD_SELECT | PC_PAD_START | PC_PAD_UP | PC_PAD_RIGHT | PC_PAD_DOWN | PC_PAD_LEFT | PC_PAD_L1 | PC_PAD_L2 |
                               PC_PAD_R1 | PC_PAD_R2 | PC_PAD_TRIANGLE | PC_PAD_CIRCLE | PC_PAD_CROSS | PC_PAD_SQUARE;
        static const char *chord = "SELECT+START+UP+RIGHT+DOWN+LEFT+L1+L2+R1+R2+TRIANGLE+CIRCLE+CROSS+SQUARE";

        pc_pad_script_reset();
        CHECK(pc_pad_script_add("pass:7", "SQUARE+CROSS+CIRCLE+TRIANGLE+R2+R1+L2+L1+LEFT+DOWN+RIGHT+UP+START+SELECT+SELECT,4", err,
                                sizeof(err)) == 0);
        CHECK(pc_pad_script_add("cd:2147483647+2147483647", "CROSS+START", err, sizeof(err)) == 0);
        TOP(7, 0, 0, all, 1);
        CHECK(pc_pad_script_events(e, 2) == 1 && e[0].index == 1 && e[0].released == 0 && e[0].mask == all && e[0].hold == 4 &&
              strcmp(e[0].moment, "pass:7") == 0 && strlen(chord) == 72 && strcmp(e[0].buttons, chord) == 0);
        TOP(11, 0, 0, 0, 1);
        CHECK(pc_pad_script_events(e, 2) == 1 && e[0].released == 1 && strcmp(e[0].buttons, chord) == 0);
        pc_pad_script_reset();
        CHECK(pc_pad_script_add("cd:2147483647+2147483647", "CROSS+START", err, sizeof(err)) == 0);
        TOP(3, 2147483647, 2147483647, PC_PAD_START | PC_PAD_CROSS, 1);
        CHECK(pc_pad_script_events(e, 2) == 1 && strcmp(e[0].moment, "cd:2147483647+2147483647") == 0 &&
              strcmp(e[0].buttons, "START+CROSS") == 0);
    }

    /* a hold of 1, a pass: moment; two presses overlapping (masks ORed, each released at its own top); a moment passed over never fires */
    pc_pad_script_reset();
    CHECK(pc_pad_script_add("pass:4", "CROSS,1", err, sizeof(err)) == 0);
    CHECK(pc_pad_script_add("pass:4", "START+UP,3", err, sizeof(err)) == 0);
    CHECK(pc_pad_script_add("pass:5", "CROSS,2", err, sizeof(err)) == 0);
    CHECK(pc_pad_script_add("pass:2", "DOWN", err, sizeof(err)) == 0);
    TOP(1, 0, 0, 0, 0);
    TOP(3, 0, 0, 0, 0);                                 /* pass 2 is passed over: DOWN never fires */
    TOP(4, 0, 0, PC_PAD_CROSS | PC_PAD_START | PC_PAD_UP, 1);
    TOP(5, 0, 0, PC_PAD_START | PC_PAD_UP | PC_PAD_CROSS, 0);        /* CROSS (hold 1) is up, the second CROSS is down: same mask */
    TOP(6, 0, 0, PC_PAD_START | PC_PAD_UP | PC_PAD_CROSS, 0);
    TOP(7, 0, 0, 0, 1);                                 /* 4 + 3 and 5 + 2 are both 7: START+UP and the second CROSS come up together */
    TOP(8, 0, 0, 0, 0);
    CHECK(pc_pad_script_fired() == 3 && pc_pad_script_released() == 3);

    /* the hooks: the input observer runs first at a top, the mask goes through the pad core into port 1's buffer at the next vblank */
    {
        Buf p1, p2;
        static const u8 pressed[4] = {0x00, 0x41, 0xF7, 0xFF};      /* START down: bit 3 of the low byte clear */
        static const u8 idle[4] = {0x00, 0x41, 0xFF, 0xFF};
        int k;

        pc_pad_script_reset();
        CHECK(pc_pad_script_add("pass:3", "START,2", err, sizeof(err)) == 0);
        fresh();
        pc_hooks_set_frame_limit(0, NULL);
        fill_buf(&p1);
        fill_buf(&p2);
        pc_pad_init(p1.b, 16, p2.b, 16);
        pc_pad_start();
        input_n = 0;
        memset(input_order, 0, sizeof(input_order));
        pc_hooks_set_input_observer(input_obs);
        pc_hooks_set_pass_observer(pass_obs);
        pc_hook_frame();
        pc_hook_frame();
        CHECK(input_n == 4 && input_order[0] == 11 && input_order[1] == 12 && input_order[2] == 21 && input_order[3] == 22);
        pc_hooks_set_input_observer(NULL);
        pc_hooks_set_pass_observer(NULL);
        pc_hooks_set_frame_limit(0, NULL);              /* the counts restart: pass 1 is the next call */
        for (k = 1; k <= 6; k++) {
            PcPassEvent ev;
            int changed;
            u16 mask;

            ev.pass = (u32)k;
            ev.cd = 0;
            ev.since = 0;
            mask = pc_pad_script_step(&ev, &changed);
            if (changed) {
                pc_pad_set_mask(mask);
            }
            pc_clock_advance(150);                      /* a vblank: the pad core refreshes the buffer from the mask */
            CHECK(buf_is(&p1, k == 3 || k == 4 ? pressed : idle, 4));
        }
        pc_pad_script_reset();
        pc_pad_set_mask(0);
    }
}

/* `pc_game --press-file FILE` and the live press (src/pc/runtime/pad_script.c): the file grammar, the order of the numbers, the failures that keep
 * nothing, a route longer than the old bound of 32, and the event list one at a time */
static int write_file(const char *name, const char *text) {
    FILE *f = fopen(path_of(name), "w");
    int ok = f != NULL && fputs(text, f) >= 0;

    if (f != NULL) {
        ok = fclose(f) == 0 && ok;
    }
    return ok;
}

static void test_pad_script_file(void) {
    char err[300];
    char *big;
    size_t i;
    int j, k;
    static const struct { const char *text; const char *why; } bad[] = {
        {"pass:5 START\npass:6\n", "line 2 is not `MOMENT"},
        {"pass:5 START extra\n", "line 1 is not `MOMENT"},
        {"pass:5 START\n\n# c\npass:0 UP\n", "line 4: the moment is not pass:P or cd:N+K"},
        {"pass:5 start\n", "line 1: not a button name"},
        {"pass:5 UP,0\n", "line 1: the hold is not a count"},
        {"pass:5 UP,6,7\n", "line 1: the hold is not a count"},
        {"pass:5,UP\n", "line 1 is not `MOMENT"},
    };

    pc_pad_script_reset();
    /* the grammar: comments, blank lines, tabs and a missing final newline; the numbers follow the order of adding */
    CHECK(pc_pad_script_add("pass:50", "SELECT", err, sizeof(err)) == 0);
    CHECK(write_file("route.txt", "# a comment\n\n  pass:10 START,6   # trailing\ncd:9+400\tCROSS+UP,4\r\npass:12 L1") == 1);
    CHECK(pc_pad_script_add_file(path_of("route.txt"), err, sizeof(err)) == 3 && pc_pad_script_count() == 4);
    CHECK(pc_pad_script_add("pass:60", "SQUARE", err, sizeof(err)) == 0 && pc_pad_script_count() == 5);
    top(10, 0, 0, PC_PAD_START, 1, __LINE__);
    CHECK(pc_pad_script_event_count() == 1 && pc_pad_script_event(0)->index == 2 && strcmp(pc_pad_script_event(0)->moment, "pass:10") == 0 &&
          strcmp(pc_pad_script_event(0)->buttons, "START") == 0 && pc_pad_script_event(1) == NULL && pc_pad_script_event(-1) == NULL);
    top(12, 9, 400, PC_PAD_START | PC_PAD_L1 | PC_PAD_UP | PC_PAD_CROSS, 1, __LINE__);
    CHECK(pc_pad_script_event_count() == 2 && pc_pad_script_event(0)->index == 3 && strcmp(pc_pad_script_event(0)->moment, "cd:9+400") == 0 &&
          strcmp(pc_pad_script_event(0)->buttons, "UP+CROSS") == 0 && pc_pad_script_event(1)->index == 4);
    pc_pad_script_reset();

    /* a bad line is refused with its number and keeps none of the file's presses, and not the earlier ones' either */
    CHECK(pc_pad_script_add("pass:1", "UP", err, sizeof(err)) == 0);
    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        err[0] = 0;
        CHECK(write_file("bad.txt", bad[i].text));
        CHECK(pc_pad_script_add_file(path_of("bad.txt"), err, sizeof(err)) == -1 && pc_pad_script_count() == 1);
        CHECK(strstr(err, "--press-file ") == err && strstr(err, bad[i].why) != NULL);
        if (strstr(err, bad[i].why) == NULL) {
            fprintf(stderr, "pc-padtest: bad case %d: %s\n", (int)i, err);
        }
    }
    CHECK(pc_pad_script_add_file(path_of("missing-file.txt"), err, sizeof(err)) == -1 && strstr(err, "cannot read") != NULL &&
          pc_pad_script_count() == 1);

    /* a long line is refused (not split into two), an empty file adds nothing */
    big = malloc(2100);
    CHECK(big != NULL);
    memset(big, ' ', 2000);
    memcpy(big + 2000, "pass:3 UP\n", 11);
    CHECK(write_file("long.txt", big));
    CHECK(pc_pad_script_add_file(path_of("long.txt"), err, sizeof(err)) == -1 && strstr(err, "line 1 is longer than") != NULL &&
          pc_pad_script_count() == 1);
    free(big);
    CHECK(write_file("empty.txt", "") && pc_pad_script_add_file(path_of("empty.txt"), err, sizeof(err)) == 0 && pc_pad_script_count() == 1);

    /* a route of 3,000 presses (the old bound was 32), one every 10 passes with a hold of 4: each goes down and up, in order */
    pc_pad_script_reset();
    big = malloc(3000 * 32);
    CHECK(big != NULL);
    big[0] = 0;
    for (j = 0; j < 3000; j++) {
        char line[40];

        snprintf(line, sizeof(line), "pass:%d %s,4\n", 10 + 10 * j, j % 2 ? "UP" : "CROSS+LEFT");
        strcat(big, line);
    }
    CHECK(write_file("long-route.txt", big));
    free(big);
    CHECK(pc_pad_script_add_file(path_of("long-route.txt"), err, sizeof(err)) == 3000 && pc_pad_script_count() == 3000);
    for (k = 1; k <= 30010; k++) {
        PcPassEvent ev;
        int changed = 0;
        u16 mask, want = 0;

        ev.pass = (u32)k;
        ev.cd = ev.since = 0;
        mask = pc_pad_script_step(&ev, &changed);
        if (k >= 10 && k % 10 < 4 && k / 10 - 1 < 3000) {
            want = (k / 10 - 1) % 2 ? PC_PAD_UP : PC_PAD_CROSS | PC_PAD_LEFT;
        }
        if (mask != want) {
            check(0, "the long route's mask", __LINE__);
            break;
        }
    }
    CHECK(pc_pad_script_fired() == 3000 && pc_pad_script_released() == 3000);

    /* a live press (the Jev player): added at the top of its own pass, it fires at that top; a bad one adds nothing */
    pc_pad_script_reset();
    CHECK(pc_pad_script_add_pass(7, PC_PAD_R2 | PC_PAD_SQUARE, 5, err, sizeof(err)) == 0 && pc_pad_script_count() == 1);
    CHECK(pc_pad_script_add_pass(0, PC_PAD_UP, 5, err, sizeof(err)) == -1 && pc_pad_script_add_pass(7, 0, 5, err, sizeof(err)) == -1 &&
          pc_pad_script_add_pass(7, PC_PAD_UP, 0, err, sizeof(err)) == -1 && pc_pad_script_count() == 1);
    top(6, 0, 0, 0, 0, __LINE__);
    top(7, 0, 0, PC_PAD_R2 | PC_PAD_SQUARE, 1, __LINE__);
    CHECK(strcmp(pc_pad_script_event(0)->moment, "pass:7") == 0 && strcmp(pc_pad_script_event(0)->buttons, "R2+SQUARE") == 0 &&
          pc_pad_script_event(0)->hold == 5);
    top(11, 0, 0, PC_PAD_R2 | PC_PAD_SQUARE, 0, __LINE__);
    top(12, 0, 0, 0, 1, __LINE__);
    CHECK(pc_pad_script_add_pass(12, PC_PAD_UP, 4, err, sizeof(err)) == 0);        /* added after the top: passed over, never fires */
    top(13, 0, 0, 0, 0, __LINE__);
    CHECK(pc_pad_script_fired() == 1);

    /* the bound (a heap run): the 200,001st press of the old test is still refused with a message naming the bound */
    pc_pad_script_reset();
    for (j = 0; j < PC_PAD_SCRIPT_MAX; j++) {
        if (pc_pad_script_add_pass((u32)j + 1, PC_PAD_UP, 4, err, sizeof(err)) != 0) {
            break;
        }
    }
    CHECK(j == PC_PAD_SCRIPT_MAX);
    CHECK(pc_pad_script_add_pass(1, PC_PAD_UP, 4, err, sizeof(err)) == -1 && strstr(err, "more than 200000 presses") != NULL);
    pc_pad_script_reset();
}

/* `pc_game --state-at MOMENT STATE SUB` (src/pc/runtime/state_at.c): the three words' grammar and the two records it writes, on scratch buffers */
static void test_state_at(void) {
    char err[200];
    PcStateAt at, keep;
    static const struct { const char *moment, *state, *sub; int ok; } cases[] = {
        {"pass:9000", "6", "0", 1}, {"pass:1", "0", "0", 1}, {"cd:9+400", "255", "255", 1}, {"pass:7000", "006", "01", 1}, {"pass:7000", "3", "2", 1},
        {"pass:0", "6", "0", 0}, {"vblank:5", "6", "0", 0}, {"9000", "6", "0", 0}, {"", "6", "0", 0}, {"pass:9000", "256", "0", 0},
        {"pass:9000", "6", "256", 0}, {"pass:9000", "-1", "0", 0}, {"pass:9000", "6", "-1", 0}, {"pass:9000", "+6", "0", 0}, {"pass:9000", "", "0", 0},
        {"pass:9000", "6", "", 0}, {"pass:9000", " 6", "0", 0}, {"pass:9000", "6 ", "0", 0}, {"pass:9000", "6x", "0", 0}, {"pass:9000", "0x6", "0", 0},
        {"pass:9000", "6", "1.0", 0}, {"pass:9000", "99999999999999999999", "0", 0}, {"pass:9000", "6", "4294967296", 0},
    };
    u8 game[0x210], screen[0x40], game0[0x210], screen0[0x40];
    size_t i, j;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        at.state = at.sub = 0xEE;
        keep = at;
        err[0] = 0;
        if (cases[i].ok) {
            CHECK(pc_state_at_parse(cases[i].moment, cases[i].state, cases[i].sub, &at, err, sizeof(err)) == 0);
            CHECK(at.state == (u8)strtoul(cases[i].state, NULL, 10) && at.sub == (u8)strtoul(cases[i].sub, NULL, 10));
        } else {
            CHECK(pc_state_at_parse(cases[i].moment, cases[i].state, cases[i].sub, &at, err, sizeof(err)) == -1);
            CHECK(strncmp(err, "--state-at: ", 12) == 0 && at.state == keep.state && at.sub == keep.sub);          /* a message; *out untouched */
        }
    }
    CHECK(pc_state_at_parse("pass:5", "6", "0", &at, err, sizeof(err)) == 0 && !at.moment.after_cd && at.moment.pass == 5);
    CHECK(pc_state_at_parse("cd:9+400", "6", "0", &at, err, sizeof(err)) == 0 && at.moment.after_cd && at.moment.cd == 9 && at.moment.since == 400);
    CHECK(pc_state_at_parse("pass:5", "6", "0", &at, NULL, 0) == 0 && pc_state_at_parse("pass:5", "300", "0", &at, NULL, 0) == -1);

    /* the writes: state 6 writes two bytes and zeroes 0x14 bytes of the screen record, nothing else changes (poisoned neighbours either side) */
    for (j = 0; j < sizeof(game); j++) {
        game[j] = game0[j] = (u8)(0xA0 + j);
    }
    for (j = 0; j < sizeof(screen); j++) {
        screen[j] = screen0[j] = (u8)(0x50 + j);
    }
    CHECK(pc_state_at_parse("pass:5", "6", "0", &at, err, sizeof(err)) == 0);
    CHECK(pc_state_at_apply(&at, game, screen) == 1);
    CHECK(game[0] == 6 && game[1] == 0 && memcmp(game + 2, game0 + 2, sizeof(game) - 2) == 0);
    for (j = 0; j < sizeof(screen); j++) {
        CHECK(screen[j] == (j < PC_STATE_AT_SCREEN_BYTES ? 0 : screen0[j]));
    }
    /* any other state: the two bytes only, the screen record untouched */
    for (j = 0; j < sizeof(game); j++) {
        game[j] = game0[j];
    }
    for (j = 0; j < sizeof(screen); j++) {
        screen[j] = screen0[j];
    }
    for (i = 0; i < 256; i++) {
        char st[8];

        snprintf(st, sizeof(st), "%u", (unsigned)i);
        CHECK(pc_state_at_parse("pass:5", st, "7", &at, err, sizeof(err)) == 0);
        CHECK(pc_state_at_apply(&at, game, screen) == (i == 6));
        CHECK(game[0] == i && game[1] == 7 && memcmp(game + 2, game0 + 2, sizeof(game) - 2) == 0);
        CHECK(memcmp(screen + PC_STATE_AT_SCREEN_BYTES, screen0 + PC_STATE_AT_SCREEN_BYTES, sizeof(screen) - PC_STATE_AT_SCREEN_BYTES) == 0);
        CHECK(i == 6 || memcmp(screen, screen0, PC_STATE_AT_SCREEN_BYTES) == 0);
        for (j = 0; j < sizeof(screen); j++) {
            screen[j] = screen0[j];
        }
    }
}

/* `pc_game --support-at MOMENT` (src/pc/runtime/support_at.c): the moment's grammar, and the one byte it writes in state 3 only, on a scratch record */
static void test_support_at(void) {
    char err[200];
    PcSupportAt at, keep;
    static const char *const bad[] = {"pass:0", "vblank:5", "9000", "", "pass:", "cd:9", "pass:-1", " pass:5"};
    u8 game[0x210], game0[0x210];
    size_t i, j;
    unsigned st, sub;

    CHECK(pc_support_at_parse("pass:5", &at, err, sizeof(err)) == 0 && !at.moment.after_cd && at.moment.pass == 5);
    CHECK(pc_support_at_parse("cd:9+400", &at, err, sizeof(err)) == 0 && at.moment.after_cd && at.moment.cd == 9 && at.moment.since == 400);
    CHECK(pc_support_at_parse("pass:5", &at, NULL, 0) == 0);
    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        at.moment.pass = 77;
        keep = at;
        err[0] = 0;
        CHECK(pc_support_at_parse(bad[i], &at, err, sizeof(err)) == -1);
        CHECK(strncmp(err, "--support-at: ", 14) == 0 && at.moment.pass == keep.moment.pass);                       /* a message; *out untouched */
        CHECK(pc_support_at_parse(bad[i], &at, NULL, 0) == -1);
    }

    /* the write: in state 3 (any sub) the request byte is 1 and every other byte, the neighbours either side included, is as it was */
    for (st = 0; st < 256; st++) {
        for (sub = 0; sub < 256; sub += 51) {
            for (j = 0; j < sizeof(game); j++) {
                game[j] = game0[j] = (u8)(0xA0 + j);
            }
            game[0] = game0[0] = (u8)st;
            game[1] = game0[1] = (u8)sub;
            err[0] = 0;
            if (st == PC_SUPPORT_AT_STATE) {
                CHECK(pc_support_at_apply(game, err, sizeof(err)) == 0 && err[0] == 0);
                CHECK(game[PC_SUPPORT_AT_REQUEST] == 1);
                for (j = 0; j < sizeof(game); j++) {
                    CHECK(j == PC_SUPPORT_AT_REQUEST || game[j] == game0[j]);
                }
            } else {
                CHECK(pc_support_at_apply(game, err, sizeof(err)) == -1);                                            /* refused: nothing written */
                CHECK(memcmp(game, game0, sizeof(game)) == 0);
                CHECK(strncmp(err, "--support-at: the game is in state ", 35) == 0 && strstr(err, "not in state 3") != NULL);
                CHECK(pc_support_at_apply(game, NULL, 0) == -1 && memcmp(game, game0, sizeof(game)) == 0);
            }
        }
    }
    /* a request byte already set stays 1, one holding another value becomes 1 */
    for (j = 0; j < sizeof(game); j++) {
        game[j] = 0;
    }
    game[0] = PC_SUPPORT_AT_STATE;
    game[PC_SUPPORT_AT_REQUEST] = 2;
    CHECK(pc_support_at_apply(game, err, sizeof(err)) == 0 && game[PC_SUPPORT_AT_REQUEST] == 1);
}

static u16 pad_buf_raw(const u8 buf[8]) {
    return (u16)((u32)buf[2] | ((u32)buf[3] << 8));
}

/* Opt-in --pad-phase-trace (src/pc/runtime/pad_phase.c): no-trace/off control, synthetic trace with both offset directions
 * (old-mask kept through Pads_update, new-mask visible early before Pads_update with 0 vblanks), 1-pass delayed pulse,
 * no injection of unscripted trace bits, and malformed-trace error cases. */
static void test_pad_phase(void) {
    u8 buf0[8], buf1[8];
    char err[320];
    char longline[5000];
    size_t i;
    PcPassEvent ev;
    int changed;
    u16 mask;
    u32 vbl_before;
    static const struct { const char *text; const char *why; } bad[] = {
        {"T 1 cd=0 since=0 stage=0 win=0\nE lines=1\n", "no pad sample"},
        {"P pass=1 vbl=2\n", "missing pass= or raw="},
        {"P raw=0xffff vbl=2\n", "missing pass= or raw="},
        {"P pass=0 raw=0xffff\n", "invalid pass value"},
        {"P pass=abc raw=0xffff\n", "invalid pass value"},
        {"P pass=1 raw=ffff\n", "invalid raw value"},
        {"P pass=1 raw=0x12345\n", "invalid raw value"},
        {"P pass=1 raw=0xzzzz\n", "invalid raw value"},
        {"P pass=1 raw=0xffff pass=2\n", "duplicate pass="},
        {"P pass=1 raw=0xffff raw=0xffff\n", "duplicate raw="},
        {"P pass=2 raw=0xffff\nP pass=2 raw=0xffff\n", "not greater than previous"},
        {"P pass=3 raw=0xffff\nP pass=2 raw=0xffff\n", "not greater than previous"},
        {"P pass=1 raw=0xffff bogus\n", "malformed token"},
        {"Z pass=1 raw=0xffff\n", "unexpected trace record"},
    };
    static const char *synthetic_trace =
        "# synthetic Redux replay trace for both offset directions\n"
        "T 9 cd=0 since=0 stage=0 win=0\n"
        "P pass=9 raw=0xffff vbl=2\n"
        "T 10 cd=0 since=0 stage=0 win=0\n"
        "P pass=10 raw=0xffff vbl=0\n"
        "P pass=11 raw=0xffef vbl=2\n"
        "P pass=12 raw=0xffef vbl=2\n"
        "P pass=13 raw=0xffef vbl=0\n"
        "P pass=14 raw=0xffff vbl=2\n"
        "C frame=100\n"
        "P pass=19 raw=0xffff vbl=2\n"
        "P pass=20 raw=0xbfff vbl=1\n"
        "P pass=21 raw=0xbfff vbl=2\n"
        "P pass=22 raw=0xbfff vbl=2\n"
        "P pass=23 raw=0xffff vbl=1\n"
        "P pass=30 raw=0xffff vbl=0\n"
        "P pass=31 raw=0xfff7 vbl=1\n"
        "P pass=32 raw=0xffff vbl=1\n"
        "P pass=40 raw=0xfeff vbl=2\n"
        "E lines=18 tops=40 cds=1 pass=40\n";

    /* 1. Off / no-trace control: PC_HOOK(pads_update) does nothing and default vblank timing applies. */
    pc_pad_phase_reset();
    pc_pad_script_reset();
    pc_pad_reset();
    pc_clock_reset();
    pc_hooks_set_pads_update(NULL);
    memset(buf0, 0, sizeof(buf0));
    memset(buf1, 0, sizeof(buf1));
    pc_pad_init(buf0, sizeof(buf0), buf1, sizeof(buf1));
    pc_pad_start();
    CHECK(!pc_pad_phase_active() && pc_pad_phase_count() == 0);
    CHECK(pad_buf_raw(buf0) == 0xFFFFu);
    CHECK(pc_pad_script_add("pass:10", "UP,3", err, sizeof(err)) == 0);
    CHECK(pc_pad_script_add("pass:20", "CROSS,3", err, sizeof(err)) == 0);
    /* Pass 10 with 1 vblank: UP becomes visible immediately on pass 10. */
    ev.pass = 10; ev.cd = 0; ev.since = 0;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == PC_PAD_UP && changed == 1);
    pc_pad_set_mask(mask);
    pc_pad_vblank();
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == (u16)~PC_PAD_UP);
    /* Pass 13 release with 1 vblank: returns to 0xFFFF. */
    ev.pass = 13;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == 0 && changed == 1);
    pc_pad_set_mask(mask);
    pc_pad_vblank();
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == 0xFFFFu);
    /* Pass 20 with 0 vblanks: CROSS is NOT yet in buffer when off. */
    ev.pass = 20;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == PC_PAD_CROSS && changed == 1);
    pc_pad_set_mask(mask);
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == 0xFFFFu);

    /* 2. Synthetic trace ON: both offset directions, 1-pass delayed pulse, no unscripted injection. */
    CHECK(write_file("pad-phase.trace", synthetic_trace) == 1);
    CHECK(pc_pad_phase_load(path_of("pad-phase.trace"), err, sizeof(err)) == 0);
    CHECK(pc_pad_phase_active() == 1 && pc_pad_phase_count() == 15);
    pc_pad_script_reset();
    pc_pad_reset();
    pc_clock_reset();
    pc_pad_init(buf0, sizeof(buf0), buf1, sizeof(buf1));
    pc_pad_start();
    pc_hooks_set_pads_update(pc_pad_phase_before_sample);
    CHECK(pc_pad_script_add("pass:10", "UP,3", err, sizeof(err)) == 0);
    CHECK(pc_pad_script_add("pass:20", "CROSS,3", err, sizeof(err)) == 0);
    CHECK(pc_pad_script_add("pass:30", "START,1", err, sizeof(err)) == 0);

    /* Direction A (old-mask kept): pass 10 stages UP, Redux still sees 0xffff -> keep 0xffff even after vblank! */
    ev.pass = 10; ev.cd = 0; ev.since = 0;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == PC_PAD_UP && changed == 1);
    pc_pad_phase_step(ev.pass, mask);
    pc_pad_vblank();
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == 0xFFFFu);
    /* Pass 11: Redux now sees UP (0xffef) -> UP is visible before Pads_update. */
    ev.pass = 11;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == PC_PAD_UP && changed == 0);
    pc_pad_phase_step(ev.pass, mask);
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == (u16)~PC_PAD_UP);
    /* Pass 13 release: Redux still sees UP (0xffef) -> keep UP through Pads_update even after vblank! */
    ev.pass = 13;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == 0 && changed == 1);
    pc_pad_phase_step(ev.pass, mask);
    pc_pad_vblank();
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == (u16)~PC_PAD_UP);
    /* Pass 14: Redux now sees 0xffff -> release committed before Pads_update. */
    ev.pass = 14;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == 0 && changed == 0);
    pc_pad_phase_step(ev.pass, mask);
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == 0xFFFFu);

    /* Direction B (new-mask early): pass 20 stages CROSS with 0 vblanks, Redux already sees CROSS -> visible before Pads_update without advancing vblanks! */
    ev.pass = 20;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == PC_PAD_CROSS && changed == 1);
    vbl_before = pc_clock_vblanks();
    pc_pad_phase_step(ev.pass, mask);
    CHECK(pad_buf_raw(buf0) == 0xFFFFu); /* not refreshed until PC_HOOK(pads_update) */
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == (u16)~PC_PAD_CROSS);
    CHECK(pc_clock_vblanks() == vbl_before);
    /* Pass 23 release with 0 vblanks, Redux already sees 0xffff -> release visible before Pads_update. */
    ev.pass = 23;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == 0 && changed == 1);
    pc_pad_phase_step(ev.pass, mask);
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == 0xFFFFu);

    /* 1-pass pulse (START at pass 30, hold 1) delayed by 1 pass: seen on pass 31, released on pass 32. */
    ev.pass = 30;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == PC_PAD_START);
    pc_pad_phase_step(ev.pass, mask);
    pc_pad_vblank();
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == 0xFFFFu);
    ev.pass = 31;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == 0);
    pc_pad_phase_step(ev.pass, mask);
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == (u16)~PC_PAD_START);
    ev.pass = 32;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == 0);
    pc_pad_phase_step(ev.pass, mask);
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == 0xFFFFu);

    /* Unscripted trace bits (pass 40 has raw=0xfeff = L2 in trace, script has 0) are never injected. */
    ev.pass = 40;
    mask = pc_pad_script_step(&ev, &changed);
    CHECK(mask == 0);
    pc_pad_phase_step(ev.pass, mask);
    pc_pad_vblank();
    pc_hook_pads_update();
    CHECK(pad_buf_raw(buf0) == 0xFFFFu);

    CHECK(pc_pad_phase_kept_old() == 3 && pc_pad_phase_early_new() == 6);

    /* 3. Malformed-trace error cases: rejected with a message, leaving the loaded valid trace untouched. */
    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        err[0] = 0;
        CHECK(write_file("bad-phase.trace", bad[i].text) == 1);
        CHECK(pc_pad_phase_load(path_of("bad-phase.trace"), err, sizeof(err)) == -1);
        CHECK(strstr(err, "--pad-phase-trace") == err && strstr(err, bad[i].why) != NULL);
        CHECK(pc_pad_phase_active() == 1 && pc_pad_phase_count() == 15);
    }
    CHECK(pc_pad_phase_load(path_of("missing-phase.trace"), err, sizeof(err)) == -1 && strstr(err, "cannot read") != NULL);
    memset(longline, ' ', 4900);
    memcpy(longline + 4900, "P pass=1 raw=0xffff\n", 21);
    CHECK(write_file("long-phase.trace", longline) == 1);
    CHECK(pc_pad_phase_load(path_of("long-phase.trace"), err, sizeof(err)) == -1 && strstr(err, "longer than") != NULL);

    pc_hooks_set_pads_update(NULL);
    pc_pad_phase_reset();
    pc_pad_script_reset();
    CHECK(!pc_pad_phase_active() && pc_pad_phase_count() == 0);
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : "build/pc/padtest-work";
    struct stat st;

    snprintf(work, sizeof(work), "%s", dir);
    if (mkdir(work, 0755) != 0 && errno != EEXIST) {
        fprintf(stderr, "pc-padtest: cannot create %s: %s\n", work, strerror(errno));
        printf("pc-padtest: FAIL (cannot create the work directory %s)\n", work);
        return 1;
    }
    if (stat(work, &st) != 0 || !S_ISDIR(st.st_mode) || make_image() != 0) {
        fprintf(stderr, "pc-padtest: cannot write the synthetic image under %s\n", work);
        printf("pc-padtest: FAIL (cannot write the synthetic image under %s)\n", work);
        return 1;
    }
    ps1_set_fatal_hook(on_fatal);
#ifdef _WIN32
    CHECK(pc_test_watchdog(on_alarm, 20000));
#else
    signal(SIGALRM, on_alarm);
    alarm(20);
#endif

    test_encode();
    test_buffers();
    test_clock_spans();
    test_vblank_order();
    test_vblank_observer();
    test_vsync_modes();
    test_cd_and_clock();
    test_zero_tick_cd();
    test_reentrancy();
    test_idle_and_frame_hooks();
    test_matrix_trans_zero();
    test_pad_script();
    test_pad_script_file();
    test_state_at();
    test_support_at();
    test_pad_phase();

    if (n_failed != 0) {
        printf("pc-padtest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-padtest: PASS (%d checks; synthetic image of %d sectors)\n", n_checks, SECTORS);
    return 0;
}
