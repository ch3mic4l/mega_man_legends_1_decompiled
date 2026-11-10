/* The sound output of pc_game (D9 S7): see audio.h. */
#include "audio.h"

#include "cd_drive.h"
#include "clock.h"
#include "snd.h"
#include "sound_clock.h"
#include "spu.h"
#include "xa.h"

#include <SDL3/SDL.h>

#include <inttypes.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AUDIO_CHUNK_FRAMES 1024u
#define AUDIO_FRAME_BYTES 4u
#define RING_FRAMES 8192u       /* a power of two above PC_AUDIO_QUEUE_CAP_FRAMES: the indices wrap with a mask */
#define RING_MASK (RING_FRAMES - 1u)

_Static_assert(PC_AUDIO_QUEUE_CAP_FRAMES <= RING_FRAMES, "the cap must fit the ring");
_Static_assert((RING_FRAMES & RING_MASK) == 0, "the ring is a power of two");

/* The ring between the game thread (the one producer: pc_audio_put) and the device (the one consumer: the stream callback on
 * SDL's audio thread, or pc_audio_test_drain). head and tail count frames from the open and never wrap in practice (2^64);
 * frame i lives at frames[i & RING_MASK], packed left | right << 16. The producer writes frames past head, then publishes head
 * (release); the consumer reads head (acquire), copies, then publishes tail (release); the producer reads tail (acquire) for
 * the room. No lock: the game thread never waits on the device and never calls SDL audio. */
typedef struct AudioRing {
    _Atomic uint64_t head;      /* written by the producer only */
    _Atomic uint64_t tail;      /* written by the consumer only: the frames drained */
    u32 frames[RING_FRAMES];
} AudioRing;

struct PcAudioOut {
    SDL_AudioStream *stream;    /* NULL: no device; destroyed only in pc_audio_close */
    PcWavOut *wav;              /* NULL: no WAV */
    int ring_on;                /* 1: puts go to the ring (a device, or the test ring of pc_audio_test_open_ring) */
    AudioRing ring;
    _Atomic int device_failed;  /* set by the callback when the stream refused frames (after fail_msg); read by the producer */
    char fail_msg[160];
    uint64_t frames_in;         /* producer-owned: */
    uint64_t dropped;
    uint64_t cd_in;             /* CD input frames offered to the SPU's CD FIFO (cd_dropped of them refused) */
    uint64_t cd_dropped;
    int failure_reported;
    int xa_on;                  /* 1 while xa is the drive's XA sink (pc_audio_install_xa) */
    PcXaSink xa;                /* the XA decoder, its raw = pc_xa_to_sound with xa_resampler */
    PcXaResampler xa_resampler;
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

static u32 pack_frame(s16 left, s16 right) {
    return (u32)(u16)left | (u32)(u16)right << 16;
}

/* The consumer side: takes up to max frames off the ring into lr (2 x max s16), returns how many. Only one consumer at a time. */
static u32 ring_pull(AudioRing *ring, s16 *lr, u32 max) {
    uint64_t tail = atomic_load_explicit(&ring->tail, memory_order_relaxed);
    uint64_t head = atomic_load_explicit(&ring->head, memory_order_acquire);
    uint64_t avail = head - tail;
    u32 n = avail < max ? (u32)avail : max, i;

    for (i = 0; i < n; i++) {
        u32 v = ring->frames[(tail + i) & RING_MASK];

        lr[2u * i] = (s16)(u16)(v & 0xFFFFu);
        lr[2u * i + 1u] = (s16)(u16)(v >> 16);
    }
    atomic_store_explicit(&ring->tail, tail + n, memory_order_release);
    return n;
}

/* The stream callback, on SDL's audio thread with the stream locked: hands the device what it asks for, from the ring. A dry ring
 * puts less (SDL plays silence for the rest). A refused put only raises device_failed: the stream is destroyed in pc_audio_close,
 * never here. */
static void SDLCALL device_pull(void *userdata, SDL_AudioStream *stream, int additional_amount, int total_amount) {
    PcAudioOut *out = userdata;
    s16 buf[AUDIO_CHUNK_FRAMES * 2u];
    u32 want;

    (void)total_amount;
    if (additional_amount <= 0 || atomic_load_explicit(&out->device_failed, memory_order_relaxed)) {
        return;
    }
    want = (u32)additional_amount / AUDIO_FRAME_BYTES;
    while (want > 0) {
        u32 n = ring_pull(&out->ring, buf, want > AUDIO_CHUNK_FRAMES ? AUDIO_CHUNK_FRAMES : want);

        if (n == 0) {
            return;
        }
        if (!SDL_PutAudioStreamData(stream, buf, (int)(n * AUDIO_FRAME_BYTES))) {
            snprintf(out->fail_msg, sizeof(out->fail_msg), "%s", SDL_GetError());
            atomic_store_explicit(&out->device_failed, 1, memory_order_release);
            return;
        }
        want -= n;
    }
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
    out->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, device_pull, out);
    if (out->stream == NULL) {
        set_err(warn, warn_size, "cannot open the audio device: %s", SDL_GetError());
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return -1;
    }
    out->ring_on = 1;
    if (!SDL_ResumeAudioStreamDevice(out->stream)) {
        set_err(warn, warn_size, "cannot start the audio device: %s", SDL_GetError());
        SDL_DestroyAudioStream(out->stream);
        out->stream = NULL;
        out->ring_on = 0;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return -1;
    }
    return 0;
}

static void close_device(PcAudioOut *out) {
    if (out->stream != NULL) {
        SDL_DestroyAudioStream(out->stream); /* stops the callback before it returns */
        out->stream = NULL;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    out->ring_on = 0;
}

PcAudioOut *pc_audio_open(int want_device, PcWavOut *wav, char *warn, size_t warn_size) {
    PcAudioOut *out;

    if (warn != NULL && warn_size > 0) {
        *warn = 0;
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

/* The producer side: what fits under the cap goes into the ring, the newest rest is dropped and counted. No lock, no SDL call. */
static void put_ring(PcAudioOut *out, const s16 *lr, u32 nframes) {
    AudioRing *ring = &out->ring;
    uint64_t head, used;
    u32 room, i;

    if (atomic_load_explicit(&out->device_failed, memory_order_acquire)) {
        if (!out->failure_reported) {
            out->failure_reported = 1;
            fprintf(stderr, "pc_game: audio: the device refused frames (%s): the device stops, the game runs on\n", out->fail_msg);
        }
        out->dropped += nframes;
        return;
    }
    head = atomic_load_explicit(&ring->head, memory_order_relaxed);
    used = head - atomic_load_explicit(&ring->tail, memory_order_acquire);
    room = used >= PC_AUDIO_QUEUE_CAP_FRAMES ? 0u : PC_AUDIO_QUEUE_CAP_FRAMES - (u32)used;
    if (room > nframes) {
        room = nframes;
    }
    for (i = 0; i < room; i++) {
        ring->frames[(head + i) & RING_MASK] = pack_frame(lr[2u * i], lr[2u * i + 1u]);
    }
    atomic_store_explicit(&ring->head, head + room, memory_order_release);
    out->dropped += nframes - room;
}

void pc_audio_put(PcAudioOut *out, const s16 *lr, u32 nframes) {
    if (out == NULL || nframes == 0) {
        return;
    }
    out->frames_in += nframes;
    if (out->wav != NULL) {
        (void)pc_wav_write(out->wav, lr, nframes);
    }
    if (out->ring_on) {
        put_ring(out, lr, nframes);
    }
}

/* The sink (sound_clock.h). render: the frames due, mixed by the software SPU (pc_spu_render) in chunks of
 * AUDIO_CHUNK_FRAMES, each put as it is mixed: the frame count and the bytes are the clock's, unchanged. */
static void sink_render(void *ctx, u32 nframes) {
    s16 buf[AUDIO_CHUNK_FRAMES * 2u];
    PcAudioOut *out = ctx;

    while (nframes > 0) {
        u32 n = nframes > AUDIO_CHUNK_FRAMES ? AUDIO_CHUNK_FRAMES : nframes;

        pc_spu_render(buf, n);
        pc_audio_put(out, buf, n);
        nframes -= n;
    }
}

/* cd_input: the decoded CD frames into the SPU's CD FIFO at the SPU's own CD volume (D9 S8: SsSetSerialVol sets it), passed back
 * unchanged; the frames the full FIFO refuses are counted. */
static void sink_cd_input(void *ctx, const s16 *lr, u32 nframes) {
    PcAudioOut *out = ctx;
    int16_t vol[2];
    u32 accepted;

    pc_spu_cd_volume(vol);
    accepted = pc_spu_cd_input(lr, nframes, vol[0], vol[1]);

    out->cd_in += nframes;
    out->cd_dropped += nframes - accepted;
}

/* seq_tick: one pass of the libsnd HLE's sequencer. The clock calls it after the render of the vblank interval it ends
 * (sound_clock.h), so a tick's events change the frames from the next one on. */
static void sink_seq_tick(void *ctx) {
    (void)ctx;
    pc_snd_seq_tick();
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

void pc_audio_install_xa(PcAudioOut *out) {
    if (out == NULL) {
        return;
    }
    pc_xa_resampler_reset(&out->xa_resampler);
    pc_xa_sink_init(&out->xa, pc_xa_to_sound, NULL, &out->xa_resampler);
    pc_xa_sink_install(&out->xa);
    out->xa_on = 1;
}

PcAudioStats pc_audio_stats(const PcAudioOut *out) {
    PcAudioStats s;
    uint64_t tail;

    memset(&s, 0, sizeof(s));
    if (out == NULL) {
        return s;
    }
    /* tail before head: head only grows, so head - tail is never negative */
    tail = atomic_load_explicit(&out->ring.tail, memory_order_acquire);
    s.frames_in = out->frames_in;
    s.frames_device = tail;
    s.dropped = out->dropped;
    s.cd_in = out->cd_in;
    s.cd_dropped = out->cd_dropped;
    s.xa_sectors = out->xa.sectors;
    s.xa_reserved = out->xa.reserved;
    s.xa_frames = out->xa.frames;
    s.queued_bytes = (u32)((atomic_load_explicit(&out->ring.head, memory_order_acquire) - tail) * AUDIO_FRAME_BYTES);
    s.device = out->stream != NULL && !atomic_load_explicit(&out->device_failed, memory_order_acquire);
    return s;
}

int pc_audio_close(PcAudioOut *out, int summary) {
    PcAudioStats s;
    int rc;

    if (out == NULL) {
        return 0;
    }
    if (out->xa_on) {
        /* the drive's default sink again (it counts and drops): no sector reaches the freed sink */
        pc_xa_sink_remove();
        out->xa_on = 0;
    }
    pc_sound_set_sink(NULL);
    close_device(out);
    if (summary) {
        PcCdStats cd;

        s = pc_audio_stats(out);
        pc_cd_get_stats(&cd);
        fprintf(stderr,
                "pc_game: audio: %" PRIu64 " frames over %" PRIu64 " ticks from tick %" PRIu64 " (%u vblanks); WAV data %u bytes; device %"
                PRIu64 " frames, %" PRIu64 " dropped; xa_to_sink %u (%u without a sink, %u filtered out), %u decoded (%" PRIu64
                " frames), %u reserved; CD in %" PRIu64 " frames, cd_dropped %" PRIu64 "\n",
                s.frames_in, (uint64_t)(pc_clock_now() - out->anchor_ticks), out->anchor_ticks,
                (unsigned)(pc_clock_vblanks() - out->anchor_vblanks),
                (unsigned)pc_wav_data_bytes(out->wav), s.frames_device, s.dropped,
                (unsigned)cd.xa_to_sink, (unsigned)cd.xa_default_drops, (unsigned)cd.xa_filtered_out, (unsigned)s.xa_sectors,
                s.xa_frames, (unsigned)s.xa_reserved, s.cd_in, s.cd_dropped);
    }
    rc = pc_wav_close(out->wav);
    free(out);
    return rc;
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

PcAudioOut *pc_audio_test_open_ring(void) {
    PcAudioOut *out = calloc(1, sizeof(*out));

    if (out != NULL) {
        out->ring_on = 1;
    }
    return out;
}

u32 pc_audio_test_drain(PcAudioOut *out, s16 *lr, u32 max) {
    if (out == NULL || out->stream != NULL || !out->ring_on) {
        return 0; /* a device has its own consumer: a second one would break the single-consumer rule */
    }
    return ring_pull(&out->ring, lr, max);
}
