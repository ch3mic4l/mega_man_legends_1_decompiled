#ifndef PC_RUNTIME_WAV_OUT_H
#define PC_RUNTIME_WAV_OUT_H

/* The WAV writer of the sound output (D9 S7; docs/pc-port/clock-and-pad.md, "Sound output (D9 S7)"): pc_game's --audio-wav FILE. SDL-free, so
 * the runtime and its tests use it without the SDL side (src/pc/sdl/audio.c hands it the frames).
 *
 * The file is the canonical 44-byte RIFF/WAVE header of PCM (format 1, 2 channels, 44,100 Hz, 16 bits, block align 4, byte rate
 * 176,400; little-endian on any host, the bytes are built one by one) and the frames as interleaved s16 left/right pairs.
 * Both sizes (RIFF at offset 4 = 36 + data, data at offset 40) are rewritten after every write and once more on close. Each
 * chunk of frames is appended first, then its count is published as the committed size, then the header is rewritten from it:
 * the header always describes a prefix of whole, fully written frames. Bytes past it (an append the program ended in) are
 * allowed: a reader stops at the data size.
 *
 * Covered ends: exit() (pc_wav_close via atexit), and, once the WAV is armed (pc_wav_arm_signal), SIGINT/SIGTERM/SIGHUP (the card
 * host's handler, card_host.c, runs the signal finalizers before the default action) and ps1_fatal's abort() (finalizer.h). Not
 * covered: SIGKILL, a power loss (no fsync), a plain abort()/assert elsewhere and the crash signals (SIGSEGV, SIGBUS, ...): the
 * header then holds the size of the last rewrite, still a prefix of whole frames.
 *
 * The path rule is ramhash's (outpath.h): the file lies under <root>/build (a relative name is relative to the root), its
 * directory has no symbolic link, the name is not a temporary file's, and an existing file must be a plain file with one link.
 *
 * Sizes are u32: the data stops at PC_WAV_DATA_MAX (the largest whole-frame size whose RIFF size 36 + data fits), the frames
 * that still fit written, with one message. A write error is reported once and stops the WAV; the caller (the game) runs on.
 * The writer is native state (C3). */

#include "common.h"
#include "ps1ptr.h"
#include "outpath.h"

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define PC_WAV_HEADER_BYTES 44u
#define PC_WAV_RATE 44100u
#define PC_WAV_CHANNELS 2u
#define PC_WAV_BITS 16u
#define PC_WAV_BLOCK_ALIGN 4u                                  /* bytes per frame: 2 channels x 2 bytes */
#define PC_WAV_BYTE_RATE (PC_WAV_RATE * PC_WAV_BLOCK_ALIGN)  /* 176,400 */
#define PC_WAV_DATA_MAX 0xFFFFFFD8u                            /* 0xFFFFFFFF - 36, rounded down to whole frames */

typedef struct PcWavOut PcWavOut;

/* The 44 header bytes for `data_bytes` bytes of frames. */
void pc_wav_header(u8 out[PC_WAV_HEADER_BYTES], u32 data_bytes);

/* The output's names (outpath.h), worked out without creating anything: for the run's comparison of its outputs. 0, or -1 with a
 * message (the path rule above). */
int pc_wav_resolve(const char *root, const char *file, PcOutName *name, char *err, size_t err_size);

/* Resolve, then create or truncate the file and write the header with zero sizes. NULL with a message. */
PcWavOut *pc_wav_open(const char *root, const char *file, char *err, size_t err_size);

/* Append `nframes` frames (lr: 2 x nframes s16). Returns the frames written: all of them, the part that fits under the limit, or
 * 0 once the WAV has stopped (limit or error). Never stops the caller. */
u32 pc_wav_write(PcWavOut *w, const s16 *lr, u32 nframes);

/* The final sizes, then close and free. 0, or -1 if the WAV had stopped on an error or the last rewrite failed (reported). NULL
 * is allowed. */
int pc_wav_close(PcWavOut *w);

/* Arms w for the signal finalizer: its descriptor and committed size are kept where pc_wav_signal_finalize reads them (atomics),
 * and the finalizer is registered (finalizer.h). One WAV at a time; close disarms it and waits for a finalizer in progress.
 * 0, or -1 (another WAV armed, or the finalizer table full). */
int pc_wav_arm_signal(PcWavOut *w);

/* Async-signal-safe: rewrites the armed WAV's header from the committed size (pwrite on the saved descriptor, errno kept). Does
 * nothing when no WAV is armed. A signal finalizer: may run more than once, on any thread. */
void pc_wav_signal_finalize(void);

u32 pc_wav_data_bytes(const PcWavOut *w);   /* bytes of frames written (the header's data size) */
int pc_wav_stopped(const PcWavOut *w);       /* 0 writing, 1 stopped at the limit, 2 stopped by a write error */
u32 pc_wav_messages(const PcWavOut *w);      /* messages reported so far (each kind once) */
const char *pc_wav_path(const PcWavOut *w);

/* Where the messages go (stderr by default; NULL = only counted). */
void pc_wav_set_report(PcWavOut *w, FILE *report);

/* Test hooks (pc_selftest): a smaller data limit (rounded down to whole frames, at most PC_WAV_DATA_MAX), and a write failure
 * injected once the data would pass `bytes` (UINT32_MAX = none), as a full disk would. */
void pc_wav_test_set_limit(PcWavOut *w, u32 data_max);
void pc_wav_test_fail_after(PcWavOut *w, u32 bytes);

/* A test hook called inside pc_wav_write at each chunk's two points (NULL = none): before the append, and after the append and
 * the publish (before the header rewrite). The forked-child test ends the program there. */
#define PC_WAV_TEST_BEFORE_APPEND 0
#define PC_WAV_TEST_AFTER_PUBLISH 1
void pc_wav_test_set_hook(PcWavOut *w, void (*hook)(int phase));

#endif
