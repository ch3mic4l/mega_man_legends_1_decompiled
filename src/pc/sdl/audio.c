/* The sound output of pc_game (D9 S7): see audio.h. */
#include "audio.h"

#include "clock.h"
#include "sound_clock.h"

#include <SDL3/SDL.h>

#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AUDIO_CHUNK_FRAMES 1024u
#define AUDIO_FRAME_BYTES 4u

struct PcAudioOut {
    SDL_AudioStream *stream;    /* NULL: no device */
    PcWavOut *wav;              /* NULL: no WAV */
    PcAudioStats stats;
    int put_error_reported;
    uint64_t anchor_ticks;      /* pc_clock_now() at install: the summary's ticks count from here */
    u32 anchor_vblanks;
};

static void set_err(char *err, size_t n, const char *fmt, ...) __attribute__((format(printf, 3, 4)));

static void set_err(char *err, size_t n, const char *fmt, ...) {
    va_list ap;

    if (err == NULL || n == 0) {
        return;
    }
    va_start(ap, fmt);
    vsnprintf(err, n, fmt, ap);
    va_end(ap);
}

static int open_device(PcAudioOut *out, char *warn, size_t warn_size) {
    SDL_AudioSpec spec;

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        set_err(warn, warn_size, "SDL audio: %s", SDL_GetError());
        return -1;
    }
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = (int)PC_SOUND_RATE;
    out->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (out->stream == NULL) {
        set_err(warn, warn_size, "cannot open the audio device: %s", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return -1;
    }
    if (!SDL_ResumeAudioStreamDevice(out->stream)) {
        set_err(warn, warn_size, "cannot start the audio device: %s", SDL_GetError());
        SDL_DestroyAudioStream(out->stream);
        out->stream = NULL;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return -1;
    }
    out->stats.device = 1;
    return 0;
}

static void close_device(PcAudioOut *out) {
    if (out->stream != NULL) {
        SDL_DestroyAudioStream(out->stream);
        out->stream = NULL;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    out->stats.device = 0;
}

PcAudioOut *pc_audio_open(int want_device, PcWavOut *wav, char *warn, size_t warn_size) {
    PcAudioOut *out;

    if (warn != NULL && warn_size > 0) {
        warn[0] = 0;
    }
    if (!want_device && wav == NULL) {
        return NULL;
    }
    out = calloc(1, sizeof(*out));
    if (out == NULL) {
        set_err(warn, warn_size, "out of memory");
        (void)pc_wav_close(wav);
        return NULL;
    }
    out->wav = wav;
    if (want_device) {
        (void)open_device(out, warn, warn_size);
    }
    if (out->stream == NULL && out->wav == NULL) {
        free(out);
        return NULL;
    }
    return out;
}

/* The device part of a put: what fits under the cap, never more; never waits. */
static void put_device(PcAudioOut *out, const s16 *lr, u32 nframes) {
    const int cap = (int)(PC_AUDIO_QUEUE_CAP_FRAMES * AUDIO_FRAME_BYTES);
    int queued = SDL_GetAudioStreamQueued(out->stream);
    u32 room;

    if (queued < 0) {
        queued = cap; /* unknown: put nothing this time */
    }
    room = queued >= cap ? 0u : (u32)(cap - queued) / AUDIO_FRAME_BYTES;
    if (room > nframes) {
        room = nframes;
    }
    if (room > 0) {
        if (!SDL_PutAudioStreamData(out->stream, lr, (int)(room * AUDIO_FRAME_BYTES))) {
            if (!out->put_error_reported) {
                out->put_error_reported = 1;
                fprintf(stderr, "pc_game: audio: the device refused frames (%s): the device stops, the game runs on\n", SDL_GetError());
            }
            out->stats.dropped += nframes;
            close_device(out);
            return;
        }
        out->stats.frames_device += room;
    }
    out->stats.dropped += nframes - room;
    queued = SDL_GetAudioStreamQueued(out->stream);
    out->stats.queued_bytes = queued < 0 ? 0u : (u32)queued;
}

void pc_audio_put(PcAudioOut *out, const s16 *lr, u32 nframes) {
    if (out == NULL || nframes == 0) {
        return;
    }
    out->stats.frames_in += nframes;
    if (out->wav != NULL) {
        (void)pc_wav_write(out->wav, lr, nframes);
    }
    if (out->stream != NULL) {
        put_device(out, lr, nframes);
    }
}

/* The sink. render: silence until the S5 mixer (pc_spu_render) exists: the TODO of sound_clock.h. */
static void sink_render(void *ctx, u32 nframes) {
    static const s16 silence[AUDIO_CHUNK_FRAMES * 2u];
    PcAudioOut *out = ctx;

    while (nframes > 0) {
        u32 n = nframes > AUDIO_CHUNK_FRAMES ? AUDIO_CHUNK_FRAMES : nframes;

        pc_audio_put(out, silence, n);
        nframes -= n;
    }
}

static void sink_cd_input(void *ctx, const s16 *lr, u32 nframes) {
    PcAudioOut *out = ctx;

    (void)lr;
    out->stats.cd_dropped += nframes;
}

static void sink_seq_tick(void *ctx) {
    (void)ctx;
}

void pc_audio_install(PcAudioOut *out) {
    PcSoundSink sink;

    if (out == NULL) {
        return;
    }
    sink.ctx = out;
    sink.render = sink_render;
    sink.cd_input = sink_cd_input;
    sink.seq_tick = sink_seq_tick;
    pc_sound_set_sink(&sink);
    out->anchor_ticks = pc_clock_now();
    out->anchor_vblanks = pc_clock_vblanks();
}

int pc_audio_close(PcAudioOut *out, int summary) {
    int rc;

    if (out == NULL) {
        return 0;
    }
    pc_sound_set_sink(NULL);
    close_device(out);
    if (summary) {
        fprintf(stderr,
                "pc_game: audio: %" PRIu64 " frames over %" PRIu64 " ticks (%u vblanks); WAV data %u bytes; device %" PRIu64
                " frames, %" PRIu64 " dropped\n",
                out->stats.frames_in, (uint64_t)(pc_clock_now() - out->anchor_ticks),
                (unsigned)(pc_clock_vblanks() - out->anchor_vblanks), (unsigned)pc_wav_data_bytes(out->wav),
                out->stats.frames_device, out->stats.dropped);
    }
    rc = pc_wav_close(out->wav);
    free(out);
    return rc;
}

PcAudioStats pc_audio_stats(const PcAudioOut *out) {
    PcAudioStats s;

    if (out == NULL) {
        memset(&s, 0, sizeof(s));
        return s;
    }
    return out->stats;
}

PcWavOut *pc_audio_wav(const PcAudioOut *out) {
    return out != NULL ? out->wav : NULL;
}

void pc_audio_test_pause(PcAudioOut *out, int paused) {
    if (out == NULL || out->stream == NULL) {
        return;
    }
    if (paused) {
        (void)SDL_PauseAudioStreamDevice(out->stream);
    } else {
        (void)SDL_ResumeAudioStreamDevice(out->stream);
    }
}
