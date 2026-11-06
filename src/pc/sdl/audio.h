#ifndef PC_SDL_AUDIO_H
#define PC_SDL_AUDIO_H

/* The sound output of pc_game (D9 S7; docs/pc-port.md, "Sound output (D9 S7)"): one 44,100 Hz s16 stereo sink with two optional
 * destinations, an SDL3 audio device stream (--window without --no-audio) and a WAV file (--audio-wav, src/pc/runtime/wav_out.c,
 * SDL-free). It is installed as the sound clock's sink (sound_clock.h): the game thread renders the frames due under the virtual
 * clock and puts them here; the device only drains its queue and plays silence when it runs dry. Virtual time never waits on
 * the device: a put never blocks.
 *
 * [A] A full device queue drops the newest frames: the queue is capped at PC_AUDIO_QUEUE_CAP_FRAMES and a put adds only what
 * fits under the cap; the rest is counted (pc_audio_stats().dropped) and not played. The WAV is written before the device and
 * always gets every frame. Dropping the newest keeps the queued audio continuous and the latency bounded by the cap.
 *
 * No SDL type in this header (video.h's rule). The output is native state (C3). */

#include "common.h"
#include "ps1ptr.h"
#include "wav_out.h"

#include <stddef.h>
#include <stdint.h>

#define PC_AUDIO_QUEUE_CAP_FRAMES 4410u     /* 100 ms at 44,100 Hz */

typedef struct PcAudioOut PcAudioOut;

typedef struct PcAudioStats {
    uint64_t frames_in;     /* frames put (rendered by the sink) */
    uint64_t frames_device; /* frames handed to the device */
    uint64_t dropped;       /* frames the full device queue had no room for */
    uint64_t cd_dropped;    /* CD input frames dropped (no S5 mixer yet) */
    u32 queued_bytes;       /* the device queue after the last put */
    int device;             /* 1 while a device is open */
} PcAudioStats;
NATIVE_ONLY(PcAudioStats);

/* Opens the device when want_device is set (SDL's audio subsystem; SDL_HINT_AUDIO_DRIVER picks the driver) and takes ownership of
 * wav (NULL = no WAV). A device that cannot open is reported in warn (when warn_size > 0) and the output runs on without it.
 * Returns NULL, owning nothing, when it has neither a device nor a WAV (no sink to install). */
PcAudioOut *pc_audio_open(int want_device, PcWavOut *wav, char *warn, size_t warn_size);

/* Puts nframes frames (2 x nframes s16): all to the WAV, as many as fit under the cap to the device. Never blocks. */
void pc_audio_put(PcAudioOut *out, const s16 *lr, u32 nframes);

/* Installs out as the sound clock's sink: render = the frames due (silence until the S5 mixer exists) into pc_audio_put;
 * cd_input = dropped and counted until S5; seq_tick = no-op (the libsnd HLE, S10). The summary's ticks and vblanks count from
 * here: after pc_sound_reset() just before, the frames put are exactly floor(ticks x 49 / 10). */
void pc_audio_install(PcAudioOut *out);

/* Removes the sink (the frames due are rendered first), closes the device and the WAV (its final sizes), frees out. When summary
 * is set, prints one line to stderr: frames, virtual ticks and vblanks since the install, WAV data bytes, dropped frames. 0, or -1 if the WAV
 * close failed. NULL is allowed. */
int pc_audio_close(PcAudioOut *out, int summary);

PcAudioStats pc_audio_stats(const PcAudioOut *out);
PcWavOut *pc_audio_wav(const PcAudioOut *out);

/* Test hook (pc_selftest): pause / resume the device so its queue does not drain (the never-block check). */
void pc_audio_test_pause(PcAudioOut *out, int paused);

#endif
