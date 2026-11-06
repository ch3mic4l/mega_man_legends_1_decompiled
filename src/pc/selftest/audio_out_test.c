/* The sound output (src/pc/runtime/wav_out.h, src/pc/sdl/audio.h; docs/pc-port.md, "Sound output (D9 S7)"): the WAV header
 * against bytes written out by hand, the WAV's length after the sound clock's vblanks, the sizes patched on close, a write
 * error and the size limit (the caller runs on), the --audio-wav path rule, and the device queue's cap on SDL's dummy driver
 * (a put never waits). Synthetic: silence and counted ramps; the test WAVs live in build/selftest-audio/ and are removed. */
#include "selftest_cases.h"

#include "audio.h"
#include "clock.h"
#include "sound_clock.h"
#include "wav_out.h"

#include <SDL3/SDL.h>

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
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
    out = pc_audio_open(0, w, NULL, 0);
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
    out = pc_audio_open(0, w, NULL, 0);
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
    CHECK(symlink("/tmp", abs_link) == 0);
    CHECK(!resolves(TEST_DIR "/out/x.wav"));
    w = pc_wav_open(PC_REPO_ROOT, TEST_DIR "/out/x.wav", NULL, 0);
    CHECK(w == NULL);
    pc_wav_close(w);
    unlink(abs_link);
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
    CHECK(pc_audio_open(0, NULL, warn, sizeof(warn)) == NULL); /* neither a device nor a WAV: no output */
    out = pc_audio_open(1, NULL, warn, sizeof(warn));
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
    CHECK(s.frames_in == put && s.frames_device + s.dropped == put);
    CHECK(s.frames_device <= PC_AUDIO_QUEUE_CAP_FRAMES && s.frames_device > 0u && s.dropped > 0u);
    CHECK(s.queued_bytes == s.frames_device * 4u);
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
    test_patch_on_close();
    test_error_and_limit();
    test_path_rule();
    test_device_cap();
    pc_clock_release();
    rmdir(dir);
}
