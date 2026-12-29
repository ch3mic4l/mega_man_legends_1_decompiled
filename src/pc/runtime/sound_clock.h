#ifndef PC_RUNTIME_SOUND_CLOCK_H
#define PC_RUNTIME_SOUND_CLOCK_H

/* The sound side of the virtual clock (D9 S6; docs/pc-port/clock-and-pad.md, "Sound clock (D9 S6)").
 *
 * One timeline: the clock's 9,000 ticks/s (pc_cd_now()). Output runs at 44,100 frames/s, 49/10 frames per tick, kept
 * exactly: the frames due at tick t since the anchor are floor(t * 49 / 10) (u64, no float), each render gets the
 * whole-frame difference and the tenths carry. One vblank (150 ticks) = 735 frames; one virtual hour = 158,760,000.
 *
 * Who calls what:
 * - the clock (clock.c) syncs before every boundary it applies (CD events, the vblank) and at the end of each advance, and
 *   calls pc_sound_vblank_seq() once per vblank after the game's vblank callback has returned;
 * - an API event that changes the voices (a key-on, a register write) calls pc_sound_sync() first, so the frames before
 *   its tick are rendered with the old state;
 * - the XA path feeds 44,100 Hz stereo through pc_sound_cd_input() (it syncs first, then hands the frames over).
 *
 * The sink is native state (C3): it holds host pointers and never lives in ps1ram. NULL (the default) = no sound work.
 *
 * The S5 adapter is pc_game's sink (src/pc/sdl/audio.c): render = pc_spu_render in chunks into the S7 output (pc_audio_put);
 *   cd_input = pc_spu_cd_input at the SPU's own CD volume (pc_spu_cd_volume: 0 after reset, SsSetSerialVol sets it, S8),
 *   the frames the FIFO refuses counted; seq_tick = pc_snd_seq_tick, the only caller in the game build. A vblank's seq_tick comes after the render
 *   of the interval that vblank ends (the vblank boundary syncs first), so the frames up to it use the state before the tick.
 *   The main and CD volumes the game sets reach the SPU (S8, libsnd.c); the reverb unit is S14 (reverb.c, docs/sound-d9-reverb.md).
 */

#include "common.h"
#include "ps1ptr.h"

#include <stdint.h>

#define PC_SOUND_RATE         44100u
#define PC_SOUND_FRAMES_NUM   49u /* frames per tick = 49 / 10 = 44,100 / 9,000 */
#define PC_SOUND_FRAMES_DEN   10u
#define PC_SOUND_VBLANK_FRAMES 735u

typedef struct PcSoundSink {
    void *ctx;
    /* Advance the voices by nframes output frames at 44,100 Hz (and, in the real sink, hand them to the output). */
    void (*render)(void *ctx, u32 nframes);
    /* 44,100 Hz interleaved stereo CD audio (already CdMix-processed) entering the mixer at the current frame. */
    void (*cd_input)(void *ctx, const s16 *lr, u32 nframes);
    /* One sequencer tick (SsSetTickMode(1): once per vblank). */
    void (*seq_tick)(void *ctx);
} PcSoundSink;
NATIVE_ONLY(PcSoundSink);

/* [A] What happens to the sequencer tick of a vblank whose game callbacks are suppressed (StopCallback)? Unmeasured (S2).
 * SKIP: the tick is lost, like the counter, the pad poll and the game callback (clock A7). LATCH: one tick is held, like
 * the single I_STAT vblank bit, and delivered after the callback of the first vblank after the stretch; any more are lost.
 * Precisely: a latched tick is delivered only by the post-hook (pc_sound_vblank_seq) of a callback run whose cover came after
 * the latch was set; a latch set during the run being completed (a suppressed vblank nested in its callback) stays pending
 * for the next run. The voices render through the stretch either way. */
typedef enum PcSoundSeqSuppressed {
    PC_SOUND_SEQ_SKIP = 0,
    PC_SOUND_SEQ_LATCH = 1
} PcSoundSeqSuppressed;

#define PC_SOUND_SEQ_SUPPRESSED_DEFAULT PC_SOUND_SEQ_SKIP

/* Install a sink (a copy is kept) or NULL. Frames due under the old sink are rendered to it first. */
void pc_sound_set_sink(const PcSoundSink *sink);
/* Restart the accumulator at the current tick: no frames due, no remainder, no ticks owed, mode back to the default.
 * pc_clock_reset does not call it (the remainder carries across a clock reset). */
void pc_sound_reset(void);
/* Render up to the current tick. */
void pc_sound_sync(void);
/* An observer that runs at every sequencer tick (with a sink installed), before the sink's seq_tick: the frames up to that
 * vblank are rendered, the tick's key writes not yet made. NULL (the default) turns it off. pc_game --spu-snaps (D9 S20) reads
 * the reverb work area there; it only reads, so neither the sound nor the clock changes. */
void pc_sound_set_tick_observer(void (*observer)(void));
/* 44,100 Hz stereo CD audio in: sync, then the sink's cd_input. */
void pc_sound_cd_input(const s16 *lr, u32 nframes);

/* Called by the clock (clock.c, vblank()), in this order:
 * pc_sound_vblank(enabled) at each boundary (enabled = its game callbacks run, i.e. not suppressed);
 * pc_sound_vblank_cover() as a game callback run starts: the run covers every enabled vblank seen so far;
 * pc_sound_vblank_seq() after it returns: one seq_tick per covered vblank not yet ticked, after a latched one set before
 * this run's cover (LATCH; one set during the run waits for the next run). A vblank that falls due inside a callback (a
 * nested advance) is seen but not covered: its tick follows the re-run. */
void pc_sound_vblank(int enabled);
void pc_sound_vblank_cover(void);
void pc_sound_vblank_seq(void);
/* Called by pc_clock_reset: drop every tick not yet given (vblanks seen or covered, not ticked; a reset inside a callback
 * also drops the tick of the run in progress) and every pending latch. The frame accumulator (anchor and remainder) is kept. */
void pc_sound_clock_reset(void);

/* A change of mode drops every pending latch; setting the mode it already has changes nothing. */
void pc_sound_set_seq_suppressed(PcSoundSeqSuppressed mode);
PcSoundSeqSuppressed pc_sound_seq_suppressed(void);

/* Totals since the last pc_sound_reset (tests and figures). */
uint64_t pc_sound_frames(void);
uint64_t pc_sound_seq_ticks(void);

#endif
