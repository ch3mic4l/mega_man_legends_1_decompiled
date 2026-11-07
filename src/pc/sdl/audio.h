#ifndef PC_SDL_AUDIO_H
#define PC_SDL_AUDIO_H

/* The sound output of pc_game (D9 S7; docs/pc-port.md, "Sound output (D9 S7)"): one 44,100 Hz s16 stereo sink with two optional
 * destinations, an SDL3 audio device stream (--window without --no-audio) and a WAV file (--audio-wav, src/pc/runtime/wav_out.c,
 * SDL-free). It is installed as the sound clock's sink (sound_clock.h): the game thread renders the frames due under the virtual
 * clock and puts them here. Virtual time never waits on the device: a put never blocks and never calls SDL audio.
 *
 * [A] The game thread and the device share one lock-free single-producer/single-consumer ring (C11 atomics, no mutex). The game
 * thread writes frames into it; the device side is the SDL stream callback, on SDL's audio thread, which pulls what the device
 * asks for (a dry ring: SDL plays silence for the rest). Chosen over a device-side pump thread: SDL already runs a thread that
 * knows how much it needs, and the callback adds no thread of ours. A stream that refuses frames in the callback only raises a flag:
 * the game thread reports it once and drops from then on; the stream is destroyed in pc_audio_close, never in the callback.
 *
 * [A] A full ring drops the newest frames: the ring holds at most PC_AUDIO_QUEUE_CAP_FRAMES, a put adds only what fits under the
 * cap and the rest is counted (pc_audio_stats().dropped) and not played. The WAV is written before the ring and always gets every
 * frame. Dropping the newest keeps the queued audio continuous and the latency bounded by the cap.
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
    uint64_t frames_device; /* frames the device side took off the ring */
    uint64_t dropped;       /* frames the full ring (or a failed device) had no room for */
    uint64_t cd_dropped;    /* CD input frames the SPU CD FIFO refused (it was full) */
    u32 queued_bytes;       /* the ring now: frames put and not yet taken, x 4 (frames_in = frames_device + queued + dropped
                             * while a device is open and has not failed) */
    int device;             /* 1 while a device is open and has not failed */
} PcAudioStats;
NATIVE_ONLY(PcAudioStats);

/* Opens the device when want_device is set (SDL's audio subsystem; SDL_HINT_AUDIO_DRIVER picks the driver) and takes ownership of
 * wav (NULL = no WAV). A device that cannot open is reported in warn (when warn_size > 0) and the output runs on without it.
 * Returns NULL, owning nothing, when it has neither a device nor a WAV (no sink to install). */
PcAudioOut *pc_audio_open(int want_device, PcWavOut *wav, char *warn, size_t warn_size);

/* Puts nframes frames (2 x nframes s16): all to the WAV, as many as fit under the cap into the ring. Never blocks; game thread
 * only (the one producer). */
void pc_audio_put(PcAudioOut *out, const s16 *lr, u32 nframes);

/* Installs out as the sound clock's sink: render = the frames due, mixed by pc_spu_render, into pc_audio_put; cd_input =
 * pc_spu_cd_input at out's CD volume, the refused frames counted in cd_dropped; seq_tick = pc_snd_seq_tick (after the render
 * of its vblank interval: sound_clock.h). The summary's ticks and vblanks count from here: after pc_sound_reset() just
 * before, the frames put are exactly floor(ticks x 49 / 10). */
void pc_audio_install(PcAudioOut *out);

/* [A] The CD volume (AVOLL/AVOLR) the sink passes with every CD input. psx-spx ("SPU Control and Status Register") gives the
 * register no reset value and mixes CD audio only once software sets the SPUCNT CD enable bit, so before the game's own CD
 * volume reaches the SPU the CD stays muted: 0, as pc_spu_reset leaves it. The game's SsSetSerialAttr/SsSetSerialVol are only
 * recorded by the stubs (their mapping to the register is library-internal), so nothing sets it in the game build yet. This
 * define and pc_audio_set_cd_volume are the one place of it: S8 (the volumes) replaces the default or calls the setter. */
#define PC_AUDIO_CD_VOL_DEFAULT 0
void pc_audio_set_cd_volume(PcAudioOut *out, s16 vol_l, s16 vol_r);

/* Removes the sink (the frames due are rendered first), closes the device (its callback has stopped when this returns) and the
 * WAV (its final sizes), frees out. When summary is set, prints one line to stderr: frames, virtual ticks since the install, the
 * install tick (its remainder mod 150 is the vblank phase), vblanks since the install, WAV data bytes, device frames, dropped
 * frames. 0, or -1 if the WAV close failed. NULL is allowed. */
int pc_audio_close(PcAudioOut *out, int summary);

PcAudioStats pc_audio_stats(const PcAudioOut *out);
PcWavOut *pc_audio_wav(const PcAudioOut *out);

/* Test hooks (pc_selftest). pause / resume the device so the ring does not drain (the never-block check). open_ring: an output
 * with the ring and no device (free it with pc_audio_close); drain is then its one consumer, run on a thread of the test, and
 * takes up to max frames into lr (2 x max s16); 0 for an output with a device (its callback is the consumer). */
void pc_audio_test_pause(PcAudioOut *out, int paused);
PcAudioOut *pc_audio_test_open_ring(void);
u32 pc_audio_test_drain(PcAudioOut *out, s16 *lr, u32 max);

#endif
