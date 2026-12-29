/* The sound output (src/pc/runtime/wav_out.h, src/pc/sdl/audio.h; docs/pc-port/clock-and-pad.md, "Sound output (D9 S7)"): the WAV header
 * against bytes written out by hand, the WAV's length after the sound clock's vblanks, the sizes patched on close, a write
 * error and the size limit (the caller runs on), the null output of --no-audio, the --audio-wav path rule, and the device queue's cap on SDL's dummy driver
 * (a put never waits). Synthetic: silence and counted ramps; the test WAVs live in build/selftest-audio/ and are removed. */
#ifdef _WIN32
#include "../win/child_test_win.h"
#endif
#include "selftest_cases.h"

#include "audio.h"
#include "card_host.h"
#include "clock.h"
#include "runtime.h"
#include "sound_clock.h"
#include "wav_out.h"

#include <SDL3/SDL.h>

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#ifndef _WIN32
#include <sys/resource.h>
#endif
#include <sys/stat.h>
#ifndef _WIN32
#include <sys/wait.h>
#endif
#include <unistd.h>

#ifndef PC_REPO_ROOT
#error "PC_REPO_ROOT must be defined (tools/pc/configure_pc.py passes it)"
#endif

static SelftestCheckFn chk;
#define CHECK(cond) chk((cond) != 0, #cond, __FILE__, __LINE__)

#define TEST_DIR "build/selftest-audio"
#define TEST_WAV TEST_DIR "/x.wav"
#define ERR_SIZE 512

/* the little-endian u32 at byte off of a header buffer */
static u32 le32(const u8 *h, u32 off) {
    return (u32)h[off] | ((u32)h[off + 1u] << 8) | ((u32)h[off + 2u] << 16) | ((u32)h[off + 3u] << 24);
}

/* the file's size, and its first 44 bytes into h; -1 if it cannot be read */
static long file_head(const char *path, u8 h[PC_WAV_HEADER_BYTES]) {
    struct stat st;
    FILE *f;
    size_t n;

    if (stat(path, &st) != 0 || (f = fopen(path, "rb")) == NULL) {
        return -1;
    }
    n = fread(h, 1, PC_WAV_HEADER_BYTES, f);
    fclose(f);
    return n == PC_WAV_HEADER_BYTES ? (long)st.st_size : -1;
}

/* the file holds a complete WAV of `data` bytes: its size, and both sizes in its header */
static int file_is_wav_of(const char *path, u32 data) {
    u8 h[PC_WAV_HEADER_BYTES];
    long size = file_head(path, h);

    return size == (long)PC_WAV_HEADER_BYTES + (long)data && le32(h, 4) == 36u + data && le32(h, 40) == data &&
           memcmp(h, "RIFF", 4) == 0 && memcmp(h + 36, "data", 4) == 0;
}

static PcWavOut *open_test_wav(const char *file) {
    char err[ERR_SIZE];
    PcWavOut *w = pc_wav_open(PC_REPO_ROOT, file, err, sizeof(err));

    if (w == NULL) {
        fprintf(stderr, "audio_out_test: cannot open %s: %s\n", file, err);
    }
    return w;
}

/* a fresh clock on a vblank boundary (the next one 150 ticks away), the sound side restarted */
static void fresh_clock(void) {
    pc_clock_reset();
    pc_clock_advance(pc_clock_ticks_to_vblank());
    pc_clock_reset();
    pc_sound_reset();
}

/* The header against bytes worked out by hand from the RIFF/WAVE layout (not from the writer's constants). */
static void test_header(void) {
    static const u8 want[PC_WAV_HEADER_BYTES] = {
        'R', 'I', 'F', 'F', 0x10, 0xCE, 0xAB, 0x00, /* RIFF size 36 + 0xABCDEC */
        'W', 'A', 'V', 'E', 'f', 'm', 't', ' ',
        0x10, 0x00, 0x00, 0x00,                     /* fmt size 16 */
        0x01, 0x00, 0x02, 0x00,                     /* PCM, 2 channels */
        0x44, 0xAC, 0x00, 0x00,                     /* 44,100 Hz */
        0x10, 0xB1, 0x02, 0x00,                     /* 176,400 bytes/s */
        0x04, 0x00, 0x10, 0x00,                     /* block align 4, 16 bits */
        'd', 'a', 't', 'a', 0xEC, 0xCD, 0xAB, 0x00, /* data size 0xABCDEC */
    };
    u8 h[PC_WAV_HEADER_BYTES];

    memset(h, 0x5A, sizeof(h));
    pc_wav_header(h, 0xABCDECu);
    CHECK(memcmp(h, want, sizeof(want)) == 0);
    /* the largest sizes: data 0xFFFFFFD8, RIFF 0xFFFFFFFC; a larger data size is clamped to them */
    pc_wav_header(h, 0xFFFFFFFFu);
    CHECK(le32(h, 40) == 0xFFFFFFD8u && le32(h, 4) == 0xFFFFFFFCu);
}

/* The length after N vblanks through the installed sink: 735 frames a vblank, then an irregular advance pattern whose frames
 * are floor(ticks * 49 / 10); the samples themselves as little-endian s16 pairs. */
static void test_length(void) {
    static const u32 steps[] = {1, 2, 3, 7, 149, 150, 151, 299, 1, 1, 4499, 9000, 13, 89, 450};
    PcWavOut *w = open_test_wav(TEST_WAV);
    PcAudioOut *out;
    char path[PATH_MAX + 8];
    uint64_t ticks = 0;
    u32 i, bad = 0;

    CHECK(w != NULL);
    if (w == NULL) {
        return;
    }
    snprintf(path, sizeof(path), "%s", pc_wav_path(w));
    CHECK(file_is_wav_of(path, 0));
    out = pc_audio_open(0, 0, w, NULL, 0);
    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    fresh_clock();
    pc_audio_install(out);
    for (i = 0; i < 60; i++) {
        pc_clock_advance(PC_CLOCK_VBLANK_TICKS);
        if (pc_wav_data_bytes(w) != (i + 1u) * 735u * 4u) {
            bad++;
        }
    }
    CHECK(bad == 0);
    CHECK(file_is_wav_of(path, 60u * 735u * 4u));
    for (i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        pc_clock_advance(steps[i]);
        ticks += steps[i];
        pc_sound_sync();
        if (pc_wav_data_bytes(w) != (u32)((60u * 150u + ticks) * 49u / 10u) * 4u) {
            bad++;
        }
    }
    CHECK(bad == 0);
    CHECK(file_is_wav_of(path, (u32)((60u * 150u + ticks) * 49u / 10u) * 4u));
    CHECK(pc_audio_stats(out).frames_in == (60u * 150u + ticks) * 49u / 10u && pc_audio_stats(out).frames_device == 0u);
    CHECK(pc_audio_close(out, 0) == 0);
    CHECK(file_is_wav_of(path, (u32)((60u * 150u + ticks) * 49u / 10u) * 4u));
    pc_sound_set_sink(NULL);

    /* the samples: a ramp written directly, read back as little-endian s16 left/right pairs */
    w = open_test_wav(TEST_WAV);
    CHECK(w != NULL);
    if (w != NULL) {
        s16 lr[2 * 3000];
        u8 got[4 * 3000];
        FILE *f;

        for (i = 0; i < 2 * 3000; i++) {
            lr[i] = (s16)(i * 37u - 30000u);
        }
        CHECK(pc_wav_write(w, lr, 3000) == 3000u);
        CHECK(pc_wav_close(w) == 0);
        CHECK(file_is_wav_of(path, 3000u * 4u));
        f = fopen(path, "rb");
        CHECK(f != NULL && fseek(f, PC_WAV_HEADER_BYTES, SEEK_SET) == 0 && fread(got, 1, sizeof(got), f) == sizeof(got));
        if (f != NULL) {
            fclose(f);
        }
        for (i = 0; i < 2 * 3000; i++) {
            u16 v = (u16)(i * 37u - 30000u);

            if (got[2 * i] != (u8)(v & 0xFFu) || got[2 * i + 1] != (u8)(v >> 8)) {
                bad++;
            }
        }
        CHECK(bad == 0);
    }
    unlink(path);
}

/* The null output (pc_game --no-audio): neither a device nor a WAV, yet installed it takes the same frames and the same sequencer
 * ticks over 60 vblanks as a WAV output does (test_length's 735 frames a vblank), and its close prints nothing and returns 0. */
static void test_null_output(void) {
    PcAudioOut *out = pc_audio_open_null();
    PcAudioStats s;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    CHECK(pc_audio_wav(out) == NULL);
    fresh_clock();
    pc_audio_install(out);
    pc_clock_advance(60u * PC_CLOCK_VBLANK_TICKS);
    pc_sound_sync();
    s = pc_audio_stats(out);
    CHECK(s.frames_in == 60u * 735u && pc_sound_frames() == 60u * 735u);
    CHECK(pc_sound_seq_ticks() == 60u);
    CHECK(s.frames_device == 0u && s.dropped == 0u && s.device == 0 && s.queued_bytes == 0u);
    CHECK(pc_audio_close(out, 0) == 0);
    pc_sound_set_sink(NULL);
}

/* The sizes are written on close: a header zeroed behind the writer's back is whole again after pc_wav_close. */
static void test_patch_on_close(void) {
    static const s16 lr[2 * 700];
    static const u8 zeros[4];
    PcWavOut *w = open_test_wav(TEST_WAV);
    char path[PATH_MAX + 8];
    FILE *f;

    CHECK(w != NULL);
    if (w == NULL) {
        return;
    }
    snprintf(path, sizeof(path), "%s", pc_wav_path(w));
    CHECK(pc_wav_write(w, lr, 700) == 700u);
    f = fopen(path, "r+b");
    CHECK(f != NULL);
    if (f != NULL) {
        CHECK(fseek(f, 4, SEEK_SET) == 0 && fwrite(zeros, 1, 4, f) == 4u);
        CHECK(fseek(f, 40, SEEK_SET) == 0 && fwrite(zeros, 1, 4, f) == 4u);
        fclose(f);
    }
    CHECK(!file_is_wav_of(path, 700u * 4u));
    CHECK(pc_wav_close(w) == 0);
    CHECK(file_is_wav_of(path, 700u * 4u));
    unlink(path);
}

/* The program ended inside a write, in a forked child with the card host's handlers installed (as pc_game has them): 3,000
 * frames written, then the next write's first chunk (1,024 frames) is interrupted at a hook point. SIGTERM after its append and
 * publish: the signal finalizer rewrites the header, which counts it. SIGTERM before its append: the header counts only the
 * frames already in the file. ps1_fatal after the append (abort, SIGABRT): counted, as for SIGTERM. In every case the header is
 * the canonical one of its size, the size is whole frames and no more than the file holds past the header. */
enum { END_TERM_AFTER, END_TERM_BEFORE, END_FATAL_AFTER };

static int end_case;

static void end_hook(int phase) {
    int want = end_case == END_TERM_BEFORE ? PC_WAV_TEST_BEFORE_APPEND : PC_WAV_TEST_AFTER_PUBLISH;

    if (phase != want) {
        return;
    }
    if (end_case == END_FATAL_AFTER) {
        ps1_fatal("audio_out_test: the deliberate fatal error of the WAV end test");
    }
    raise(SIGTERM);
    _exit(3);   /* not reached: the default action of SIGTERM ends the child */
}

static void end_child(const char *file) {
    static const s16 lr[2 * 3000];
#ifndef _WIN32
    struct rlimit no_core = {0, 0};
    int null_fd = open("/dev/null", O_WRONLY);
#endif
    PcWavOut *w;

#ifndef _WIN32
    setrlimit(RLIMIT_CORE, &no_core);   /* the abort is expected: no core dump */
    if (null_fd >= 0) {
        dup2(null_fd, 2);
    }
#endif
    w = open_test_wav(file);
    if (w == NULL || pc_wav_arm_signal(w) != 0) {
        _exit(4);
    }
    pc_cardhost_install();
    if (pc_wav_write(w, lr, 3000) != 3000u) {
        _exit(5);
    }
    pc_wav_test_set_hook(w, end_hook);
    pc_wav_write(w, lr, 2000);
    _exit(6);   /* not reached: the hook ends the child */
}

static void end_case_run(int which, const char *file, int want_sig, u32 want_data) {
    char path[PATH_MAX + 8];
    u8 h[PC_WAV_HEADER_BYTES], want_h[PC_WAV_HEADER_BYTES];
    int status = 0;
    long size;
#ifndef _WIN32
    pid_t pid;
#else
    uint32_t code;
    int timed_out;
    char args[64];
#endif

    snprintf(path, sizeof(path), "%s/%s", PC_REPO_ROOT, file);
    end_case = which;
    fflush(NULL);
#ifdef _WIN32
    (void)want_sig;
    (void)status;
    snprintf(args, sizeof(args), "--test-child wav-%d", which);
    CHECK(pc_test_child_run(args, 20000, &code, NULL, 0, &timed_out));
    CHECK(!timed_out && code == PC_TEST_ABORT);
#else
    pid = fork();
    if (pid == 0) {
        end_child(file);
    }
    CHECK(pid > 0);
    if (pid <= 0) {
        return;
    }
    waitpid(pid, &status, 0);
    CHECK(WIFSIGNALED(status) && WTERMSIG(status) == want_sig);
#endif
    size = file_head(path, h);
    pc_wav_header(want_h, want_data);
    CHECK(size >= (long)PC_WAV_HEADER_BYTES);
    CHECK(memcmp(h, want_h, PC_WAV_HEADER_BYTES) == 0);    /* the canonical header of the committed size */
    CHECK(le32(h, 40) % PC_WAV_BLOCK_ALIGN == 0u);         /* whole frames */
    CHECK((long)le32(h, 40) <= size - (long)PC_WAV_HEADER_BYTES);
    unlink(path);
}

static void test_signal_end(void) {
#ifdef _WIN32
    puts("pc-selftest: SKIP WAV SIGTERM before/after append: dependency 17, Windows card host has no termination handler");
#else
    end_case_run(END_TERM_AFTER, TEST_DIR "/term_after.wav", SIGTERM, (3000u + 1024u) * 4u);
    end_case_run(END_TERM_BEFORE, TEST_DIR "/term_before.wav", SIGTERM, 3000u * 4u);
#endif
    end_case_run(END_FATAL_AFTER, TEST_DIR "/fatal_after.wav", SIGABRT, (3000u + 1024u) * 4u);
}
#ifdef _WIN32
int selftest_audio_child(const char *name) {
    static const char *names[] = {"wav-0", "wav-1", "wav-2"};
    static const char *files[] = {TEST_DIR "/term_after.wav", TEST_DIR "/term_before.wav", TEST_DIR "/fatal_after.wav"};
    int i;
    for (i = 0; i < 3; i++) {
        if (strcmp(name, names[i]) == 0) {
            end_case = i;
            end_child(files[i]);
        }
    }
    return 10;
}
#endif

/* A write error (a full disk, injected) stops the WAV with one message and keeps what the header counts; the sink, so the game,
 * runs on. The size limit: the frames that fit, one message, then nothing. */
static void test_error_and_limit(void) {
    static const s16 lr[2 * 1500];
    PcWavOut *w = open_test_wav(TEST_WAV);
    PcAudioOut *out;
    char path[PATH_MAX + 8];
    u32 data;

    CHECK(w != NULL);
    if (w == NULL) {
        return;
    }
    snprintf(path, sizeof(path), "%s", pc_wav_path(w));
    pc_wav_set_report(w, NULL);
    pc_wav_test_fail_after(w, 3u * 735u * 4u);
    out = pc_audio_open(0, 0, w, NULL, 0);
    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    fresh_clock();
    pc_audio_install(out);
    pc_clock_advance(10u * PC_CLOCK_VBLANK_TICKS);
    data = pc_wav_data_bytes(w);
    CHECK(pc_wav_stopped(w) == 2 && pc_wav_messages(w) == 1u);
    CHECK(data == 3u * 735u * 4u);
    CHECK(pc_audio_stats(out).frames_in == 10u * 735u);
    pc_clock_advance(10u * PC_CLOCK_VBLANK_TICKS); /* the game runs on: the sink still takes every frame due */
    CHECK(pc_audio_stats(out).frames_in == 20u * 735u && pc_wav_messages(w) == 1u && pc_wav_data_bytes(w) == data);
    CHECK(pc_wav_write(w, lr, 10) == 0u);
    CHECK(file_is_wav_of(path, data));
    CHECK(pc_audio_close(out, 0) == -1);
    CHECK(file_is_wav_of(path, data));
    pc_sound_set_sink(NULL);

    w = open_test_wav(TEST_WAV);
    CHECK(w != NULL);
    if (w == NULL) {
        return;
    }
    pc_wav_set_report(w, NULL);
    pc_wav_test_set_limit(w, 4002u); /* rounded down to 4,000: 1,000 frames */
    CHECK(pc_wav_write(w, lr, 600) == 600u && pc_wav_stopped(w) == 0);
    CHECK(pc_wav_write(w, lr, 600) == 400u && pc_wav_stopped(w) == 1 && pc_wav_messages(w) == 1u);
    CHECK(pc_wav_write(w, lr, 600) == 0u && pc_wav_messages(w) == 1u && pc_wav_data_bytes(w) == 4000u);
    CHECK(file_is_wav_of(path, 4000u));
    CHECK(pc_wav_close(w) == 0);
    CHECK(file_is_wav_of(path, 4000u));
    unlink(path);
}

static int resolves(const char *file) {
    PcOutName name;
    char err[ERR_SIZE];

    return pc_wav_resolve(PC_REPO_ROOT, file, &name, err, sizeof(err)) == 0;
}

/* --audio-wav's path rule: under <root>/build, no way out by "..", an absolute path or a symbolic link. */
static void test_path_rule(void) {
    char abs_good[PATH_MAX], abs_link[PATH_MAX];
    PcWavOut *w;

    CHECK(resolves(TEST_WAV));
    snprintf(abs_good, sizeof(abs_good), "%s/%s", PC_REPO_ROOT, TEST_WAV);
    CHECK(resolves(abs_good));
    CHECK(!resolves("../x.wav"));
    CHECK(!resolves("build/../x.wav"));
    CHECK(!resolves(TEST_DIR "/../../x.wav"));
    CHECK(!resolves("x.wav"));
    CHECK(!resolves("/tmp/x.wav"));
    CHECK(!resolves(TEST_DIR "/"));
    snprintf(abs_link, sizeof(abs_link), "%s/%s/out", PC_REPO_ROOT, TEST_DIR);
    unlink(abs_link);
#ifdef _WIN32
    CHECK(pc_win_junction(PC_REPO_ROOT, abs_link) == 0);
#else
    CHECK(symlink("/tmp", abs_link) == 0);
#endif
    CHECK(!resolves(TEST_DIR "/out/x.wav"));
    w = pc_wav_open(PC_REPO_ROOT, TEST_DIR "/out/x.wav", NULL, 0);
    CHECK(w == NULL);
    pc_wav_close(w);
#ifdef _WIN32
    CHECK(pc_win_remove_junction(abs_link) == 0);
#else
    unlink(abs_link);
#endif
}

/* The device queue on SDL's dummy driver, paused so nothing drains: puts return at once, the queue never passes the cap, and
 * every frame that did not fit is counted as dropped. */
static void test_device_cap(void) {
    static s16 lr[2 * 10000];
    char warn[ERR_SIZE];
    PcAudioOut *out;
    PcAudioStats s;
    Uint64 t0;
    u32 i, put = 0, over = 0;

    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    CHECK(pc_audio_open(0, 0, NULL, warn, sizeof(warn)) == NULL); /* neither a device nor a WAV: no output */
    out = pc_audio_open(1, 0, NULL, warn, sizeof(warn));
    CHECK(out != NULL && pc_audio_stats(out).device == 1);
    if (out == NULL) {
        fprintf(stderr, "audio_out_test: dummy device: %s\n", warn);
        return;
    }
    pc_audio_test_pause(out, 1);
    t0 = SDL_GetTicksNS();
    for (i = 0; i < 200; i++) {
        u32 n = 1u + (i * 7919u) % 10000u;

        pc_audio_put(out, lr, n);
        put += n;
        if (pc_audio_stats(out).queued_bytes > PC_AUDIO_QUEUE_CAP_FRAMES * 4u) {
            over++;
        }
    }
    s = pc_audio_stats(out);
    CHECK(SDL_GetTicksNS() - t0 < 2000000000u); /* a blocking put would wait for a paused device forever */
    CHECK(over == 0);
    /* paused before anything was put: the callback took nothing; the ring holds what fit, the rest was dropped */
    CHECK(s.frames_in == put && s.frames_device == 0u && s.queued_bytes / 4u + s.dropped == put);
    CHECK(s.queued_bytes == PC_AUDIO_QUEUE_CAP_FRAMES * 4u && s.dropped > 0u);
    CHECK(pc_audio_close(out, 0) == 0);
    SDL_ResetHint(SDL_HINT_AUDIO_DRIVER);
    SDL_Quit();
}

/* P19 (m7-pcplay10): the sequencer ticks without a working device. A driver that cannot open (no WAV) gives the null output
 * with a warning, not NULL; a paused dummy device (nothing drains) still renders and ticks. Each: 60 vblanks, 60 ticks. */
static void test_device_fallback(void) {
    static const char *const drivers[2] = {"no-such-driver", "dummy"};
    char warn[ERR_SIZE];
    PcAudioOut *out;
    PcAudioStats s;
    int i;

    for (i = 0; i < 2; i++) {
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, drivers[i]);
        out = pc_audio_open(1, 0, NULL, warn, sizeof(warn));
        CHECK(out != NULL);
        if (out == NULL) {
            continue;
        }
        CHECK(pc_audio_stats(out).device == i && (i == 1 || warn[0] != 0) && pc_audio_wav(out) == NULL);
        if (i == 1) {
            pc_audio_test_pause(out, 1);
        }
        fresh_clock();
        pc_audio_install(out);
        pc_clock_advance(60u * PC_CLOCK_VBLANK_TICKS);
        pc_sound_sync();
        s = pc_audio_stats(out);
        CHECK(pc_sound_seq_ticks() == 60u && s.frames_in == 60u * 735u);
        CHECK(pc_audio_close(out, 0) == 0);
        pc_sound_set_sink(NULL);
        SDL_ResetHint(SDL_HINT_AUDIO_DRIVER);
        SDL_Quit();
    }
}

/* The contention test: the game thread puts a counted ramp (frame k = low and high halves of k) while a consumer thread drains
 * the same ring at the same time. What the consumer gets must be exactly what the ring accepted, in order, and the counters
 * must add up at every put: put = drained + queued + dropped. */
#define RAMP_FRAMES 3000000u

typedef struct Drainer {
    PcAudioOut *out;
    atomic_int stop;
    uint64_t drained, sum, bad_order;
    int64_t last;
} Drainer;

static u32 ramp_value(const s16 *lr) {
    return (u32)(u16)lr[0] | (u32)(u16)lr[1] << 16;
}

static void *drain_thread(void *arg) {
    static s16 buf[2 * 2048];
    Drainer *d = arg;
    u32 round = 0;

    for (;;) {
        int stopping = atomic_load(&d->stop);
        u32 n = pc_audio_test_drain(d->out, buf, 1u + (round * 2654435761u >> 21) % 2048u), i;

        for (i = 0; i < n; i++) {
            u32 v = ramp_value(&buf[2u * i]);

            if ((int64_t)v <= d->last) {
                d->bad_order++;
            }
            d->last = v;
            d->sum += v;
        }
        d->drained += n;
        if (n == 0 && stopping) {
            break; /* stop was seen before this empty drain: nothing more comes */
        }
        if (++round % 64u == 0) {
            usleep(50); /* lets the ring fill now and then: the drop path runs under contention too */
        }
    }
    return NULL;
}

static void test_ring_contention(void) {
    static s16 lr[2 * 3000];
    PcAudioOut *out = pc_audio_test_open_ring();
    pthread_t th;
    Drainer d;
    PcAudioStats s;
    uint64_t accepted_sum = 0, prev_dropped = 0, bad_sum = 0, over = 0;
    u32 k = 0, i, round = 0;

    CHECK(out != NULL);
    if (out == NULL) {
        return;
    }
    memset(&d, 0, sizeof(d));
    d.out = out;
    d.last = -1;
    atomic_init(&d.stop, 0);
    CHECK(pthread_create(&th, NULL, drain_thread, &d) == 0);
    while (k < RAMP_FRAMES) {
        u32 n = 1u + (round++ * 40503u) % 3000u, taken;

        if (n > RAMP_FRAMES - k) {
            n = RAMP_FRAMES - k;
        }
        for (i = 0; i < n; i++) {
            lr[2u * i] = (s16)(u16)((k + i) & 0xFFFFu);
            lr[2u * i + 1u] = (s16)(u16)((k + i) >> 16);
        }
        pc_audio_put(out, lr, n);
        s = pc_audio_stats(out);
        taken = n - (u32)(s.dropped - prev_dropped); /* drop-newest: the batch's first `taken` frames went in */
        prev_dropped = s.dropped;
        for (i = 0; i < taken; i++) {
            accepted_sum += k + i;
        }
        if (s.frames_in != s.frames_device + s.queued_bytes / 4u + s.dropped) {
            bad_sum++;
        }
        if (s.queued_bytes > PC_AUDIO_QUEUE_CAP_FRAMES * 4u) {
            over++;
        }
        k += n;
    }
    atomic_store(&d.stop, 1);
    CHECK(pthread_join(th, NULL) == 0);
    s = pc_audio_stats(out);
    CHECK(bad_sum == 0 && over == 0);
    CHECK(d.bad_order == 0);
    CHECK(s.frames_in == RAMP_FRAMES && s.queued_bytes == 0u);
    CHECK(s.frames_device == d.drained && d.drained + s.dropped == RAMP_FRAMES);
    CHECK(d.sum == accepted_sum);
    CHECK(d.drained > 0u && s.dropped > 0u); /* both paths ran */
    CHECK(pc_audio_test_drain(out, lr, 1) == 0u);
    CHECK(pc_audio_close(out, 0) == 0);
}

/* The real consumer: an unpaused dummy device (SDL drains it in real time through the stream callback) fed one vblank of frames
 * at a time. No put may wait, the callback must take frames, and the counters add up. */
static void test_device_callback(void) {
    static s16 lr[2 * PC_SOUND_VBLANK_FRAMES];
    char warn[ERR_SIZE];
    PcAudioOut *out;
    PcAudioStats s;
    Uint64 worst = 0;
    u32 i;

    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    out = pc_audio_open(1, 0, NULL, warn, sizeof(warn));
    CHECK(out != NULL);
    if (out == NULL) {
        fprintf(stderr, "audio_out_test: dummy device: %s\n", warn);
        return;
    }
    for (i = 0; i < 40; i++) {
        Uint64 t0 = SDL_GetTicksNS(), dt;

        pc_audio_put(out, lr, PC_SOUND_VBLANK_FRAMES);
        dt = SDL_GetTicksNS() - t0;
        worst = dt > worst ? dt : worst;
        SDL_Delay(15);
    }
    s = pc_audio_stats(out);
    CHECK(worst < 20000000u); /* 20 ms: a put copies at most 735 frames and takes no lock */
    CHECK(s.device == 1 && s.frames_in == 40u * PC_SOUND_VBLANK_FRAMES);
    CHECK(s.frames_device > 0u); /* the callback drained */
    CHECK(s.frames_in == s.frames_device + s.queued_bytes / 4u + s.dropped);
    pc_audio_set_muted(out, 1); /* Skip cutscene: counted, not played */
    pc_audio_put(out, lr, PC_SOUND_VBLANK_FRAMES);
    pc_audio_set_muted(out, 0);
    pc_audio_put(out, lr, PC_SOUND_VBLANK_FRAMES);
    s = pc_audio_stats(out);
    CHECK(s.muted == PC_SOUND_VBLANK_FRAMES && s.frames_in == 42u * PC_SOUND_VBLANK_FRAMES);
    CHECK(s.frames_in == s.frames_device + s.queued_bytes / 4u + s.dropped + s.muted);
    CHECK(pc_audio_test_drain(out, lr, 1) == 0u); /* a device output has its one consumer already */
    CHECK(pc_audio_close(out, 0) == 0);
    SDL_ResetHint(SDL_HINT_AUDIO_DRIVER);
    SDL_Quit();
}

void selftest_audio_out(SelftestCheckFn check) {
    char dir[PATH_MAX];

    chk = check;
    snprintf(dir, sizeof(dir), "%s/%s", PC_REPO_ROOT, TEST_DIR);
    CHECK(mkdir(dir, 0777) == 0 || errno == EEXIST);
    test_header();
    test_length();
    test_null_output();
    test_patch_on_close();
    test_error_and_limit();
    test_path_rule();
    test_device_cap();
    test_device_fallback();
    test_signal_end();
    test_ring_contention();
    test_device_callback();
    pc_clock_release();
    rmdir(dir);
}
