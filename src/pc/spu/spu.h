#ifndef PC_SPU_H
#define PC_SPU_H

/* The software SPU (docs/pc-port/software-spu-d9.md, "Software SPU (D9)"; docs/sound-d9-plan.md, steps S3, S4): the 512 KiB sound RAM, the
 * SPU-ADPCM decoder, the 24 voices with their pitch counters and Gaussian interpolation (step S3) and their ADSR envelopes
 * (adsr.c, step S4), written from psx-spx "SPU" alone.
 * The narrow interface the libspu and libsnd HLE (steps S8, S9) program it through. Every address here is an SPU byte address
 * (0 .. 512 KiB - 1), a u32 checked against PC_SPU_RAM_SIZE; no host pointer goes into ps1ram and the core never reads
 * ps1ram: a caller hands it bytes. The core's state is native (C3, NATIVE_ONLY) and has no PS1 layout.
 *
 * Step S5 (mix.c, reverb.c): the voice and main volumes with their sweeps, the CD input, the mix of the 24 voices with
 * clamping and the 44,100 Hz render loop `pc_spu_render`. Step S14 (reverb.c): the reverb unit. The volume sweeps step with the envelope operation of psx-spx (`pc_spu_sweep_tick`), kept apart from adsr.c's
 * envelope step. */

#include "common.h"
#include "ps1ptr.h"

#include <stdint.h>

#define PC_SPU_RAM_SIZE 0x80000u            /* psx-spx "SPU Overview": 512 KiB of sound RAM */
#define PC_SPU_VOICES 24                    /* psx-spx "SPU Overview": 24 voices */
#define PC_SPU_ADDR_ALIGN 8u                /* psx-spx: the address registers count 8-byte units */
#define PC_SPU_BLOCK_BYTES 16u              /* psx-spx "Sample Data": a 16-byte ADPCM block ... */
#define PC_SPU_BLOCK_SAMPLES 28             /* ... holds 28 samples */
#define PC_SPU_PITCH_MAX 0x4000u            /* psx-spx "Pitch Counter": "IF Step>3FFFh then Step=4000h" */
#define PC_SPU_ENV_MAX 0x7FFF               /* psx-spx "ENVX": the envelope level is 0..7FFFh */

/* The size a DMA transfer to sound RAM moves: whole 64-byte DMA blocks (16 words), the last one padded from the caller's
 * buffer. Observed in PCSX-Redux (docs/sound-d9-study.md, the DMA4 block size: 1,120 logical bytes moved 1,152); psx-spx
 * does not give the SPU's DMA block size. An acknowledged deviation (docs/pc-port/software-spu-d9.md, "Software SPU (D9)"). */
#define PC_SPU_DMA_BLOCK_BYTES 64u

/* ADPCM header flag bits, byte 1 of a block (psx-spx "Flag Bits") */
#define PC_SPU_FLAG_END 0x01u               /* Loop End: set ENDX, jump to the repeat address after this block */
#define PC_SPU_FLAG_REPEAT 0x02u            /* Loop Repeat: with END clear, "Force Release and set ADSR Level to Zero" */
#define PC_SPU_FLAG_START 0x04u             /* Loop Start: copy this block's address to the repeat address */

/* Which fields of a PcSpuVoice pc_spu_voice_set writes (the others keep their values) */
#define PC_SPU_SET_VOL 0x01u
#define PC_SPU_SET_PITCH 0x02u
#define PC_SPU_SET_START 0x04u
#define PC_SPU_SET_REPEAT 0x08u
#define PC_SPU_SET_ADSR 0x10u
#define PC_SPU_SET_ALL 0x1Fu

/* A voice's programmed registers (psx-spx "SPU Voice Registers"): volume left/right (the mixer's register format below,
 * PC_SPU_VOL_*), pitch (1000h = 44,100 Hz), start and repeat as SPU byte addresses, ADSR1/ADSR2 (the envelope's rates and
 * sustain level, adsr.c). */
typedef struct PcSpuVoice {
    u32 set;            /* PC_SPU_SET_* bits */
    u16 vol_l;
    u16 vol_r;
    u16 pitch;
    u16 adsr1;
    u16 adsr2;
    u32 start;
    u32 repeat;
} PcSpuVoice;
NATIVE_ONLY(PcSpuVoice);

/* The envelope phase (psx-spx "SPU Volume and ADSR Generator"; adsr.c, docs/pc-port.md) */
enum {
    PC_SPU_PHASE_OFF = 0,
    PC_SPU_PHASE_ATTACK,
    PC_SPU_PHASE_DECAY,
    PC_SPU_PHASE_SUSTAIN,
    PC_SPU_PHASE_RELEASE
};

typedef struct PcSpuVoiceState {
    u16 envx;           /* the envelope level, 0..7FFFh */
    int phase;          /* PC_SPU_PHASE_* */
    int endx;           /* 1 once a block with Loop End was left since the last key on */
    u32 current;        /* the address of the block being played */
    u32 repeat;         /* the repeat address register */
    u32 counter;        /* the pitch counter: bits 12+ the sample in the block, bits 4..11 the Gaussian index */
} PcSpuVoiceState;
NATIVE_ONLY(PcSpuVoiceState);

/* All sound RAM zero, every voice off with its registers zero. */
void pc_spu_reset(void);

/* Copy n bytes into / out of sound RAM at addr. 0, or -1 (nothing copied) when the span [addr, addr + n) is not inside
 * 512 KiB. */
int pc_spu_write(u32 addr, const void *src, u32 n);
int pc_spu_read(u32 addr, void *dst, u32 n);

/* The DMA view of a write: n logical bytes move pc_spu_dma_span(n) bytes (rounded up to PC_SPU_DMA_BLOCK_BYTES); the copy
 * reads that many from src, which holds src_len bytes. Returns the span moved, or -1 (nothing copied) when src is shorter
 * than the span or the span leaves sound RAM. */
u32 pc_spu_dma_span(u32 n);
int pc_spu_dma_write(u32 addr, const void *src, u32 src_len, u32 n);

/* Program voice v (0..23) from p, the fields named by p->set. 0, or -1 (nothing changed) for a bad voice or an address at
 * 512 KiB or more. Addresses are rounded down to PC_SPU_ADDR_ALIGN, as the 8-byte-unit registers hold them. Writing the start
 * address does not move a playing voice ("The start address is copied to the current address upon Key On"). */
int pc_spu_voice_set(int v, const PcSpuVoice *p);

/* Key on / key off the voices whose bits are set in mask (bit n = voice n; bits 24..31 ignored). */
void pc_spu_key_on(u32 mask);
void pc_spu_key_off(u32 mask);
/* The voices whose reverb send is on (bit n = voice n): each voice's EON bit and SPUCNT bit 7 as they were at its last key on's
 * sample ([R] the key-on latch, voice.c); 0 after pc_spu_reset. pc_spu_voice_latch_sends first latches the voices keyed on
 * since the last call (the mixer calls it at the start of each frame), then returns the mask; pc_spu_voice_send_mask only reads
 * it. The mixer feeds these voices to the reverb unit. */
u32 pc_spu_voice_latch_sends(void);
u32 pc_spu_voice_send_mask(void);

/* A test hook: observer(on, mask) runs at the top of every pc_spu_key_on (on = 1) and pc_spu_key_off (on = 0) with the mask
 * as asked (bits 24..31 cleared), before any voice changes, as the KON/KOFF registers would see it. NULL (the default) turns it
 * off; pc_spu_reset leaves it set. pc_sndtest --replay uses it to print the key masks per sequencer tick. */
typedef void (*PcSpuKeyObserver)(int on, u32 mask);
void pc_spu_observe_keys(PcSpuKeyObserver observer);

/* The registers voice v holds as programmed (start rounded down as pc_spu_voice_set stores it), set = PC_SPU_SET_ALL. 0, or -1 for
 * a bad voice. pc_sndtest --replay reads what an SE key on programmed. */
int pc_spu_voice_regs(int v, PcSpuVoice *p);

/* The state of voice v; a bad voice gives all zero. */
PcSpuVoiceState pc_spu_voice_state(int v);

/* Advance voice v by one 44,100 Hz tick (pc_spu_render calls it for each voice; pc_sputest calls it alone). out[0] is the
 * interpolated sample, out[1] that sample times the envelope (both before the voice volume). Returns the envelope level
 * (ENVX, 0..7FFFh) the sample used, which the mixer combines with the voice volume first (psx-spx). A bad or idle voice
 * writes zeros and returns 0. */
s32 pc_spu_voice_step(int v, int16_t *out);

/* ---- The mixer (mix.c), from psx-spx "SPU Volume and ADSR Generator" and "SPU Control and Status Register" ---- */

/* A volume register (voice VOLL/VOLR, main MVOLL/MVOLR), psx-spx "Volume Left/Right": bit 15 clear is the direct mode, bits
 * 0..14 the volume / 2 (the level is the register shifted left by one, -8000h..+7FFEh); bit 15 set is the sweep mode: bit 14
 * exponential, bit 13 decrease, bit 12 phase negative, bits 2..6 the shift, bits 0..1 the step. */
#define PC_SPU_VOL_SWEEP 0x8000u
#define PC_SPU_VOL_EXP 0x4000u
#define PC_SPU_VOL_DEC 0x2000u
#define PC_SPU_VOL_NEG 0x1000u
#define PC_SPU_VOL_SHIFT(s) (((u32)(s) & 0x1Fu) << 2)
#define PC_SPU_VOL_STEP(s) ((u32)(s) & 3u)

#define PC_SPU_MAIN PC_SPU_VOICES           /* pc_spu_volume_level's channel for the main volume */
/* The CD input queue, in stereo frames: two sectors of the slowest XA stream. [A] psx-spx's drive decodes a sector into its own
 * buffer and plays it out over the sector's time; the native decoder (src/pc/cd/xa.c) hands all of a sector's 44,100 Hz frames
 * over when the drive delivers it, so the queue takes one whole sector on top of what is left of the one before. The largest is
 * 18,900 Hz mono: 4,032 samples, each twice through the 7/6 conversion, 9,408 frames (audio.c checks it against xa.h). Until
 * m7-sndxadrop1 it held 4,096 and refused 608 frames of every 4,704-frame sector and 5,312 of a 9,408-frame one. */
#define PC_SPU_CD_FIFO_FRAMES 18816u

/* One volume sweep rate (psx-spx "Envelope Operation"; the ADSR envelope steps with its own copy of the rule, adsr.c).
 * all_ones: the rate's bits are all ones (7Fh): the level never steps. */
typedef struct PcSpuSweepRate {
    u8 exponential;
    u8 decrease;
    u8 negative;        /* phase negative */
    u8 shift;           /* 0..31 */
    u8 step;            /* 0..3: +7..+4 increasing, -8..-5 decreasing */
    u8 all_ones;
} PcSpuSweepRate;
NATIVE_ONLY(PcSpuSweepRate);

/* One 44,100 Hz clock of the envelope rule: adds the counter increment to *counter and, when its bit 15 sets, steps the
 * level and clears *counter. Returns the new level, saturated as psx-spx says for the mode (a sweep's phase negative allows
 * levels below 0). */
s32 pc_spu_sweep_tick(const PcSpuSweepRate *r, s32 level, u32 *counter);

/* Program the main volume left/right (MVOLL/MVOLR, the PC_SPU_VOL_* format). A direct level applies from the next frame; a
 * sweep starts at the current level. The voice volumes come in through pc_spu_voice_set (PC_SPU_SET_VOL). */
void pc_spu_main_volume(u16 vol_l, u16 vol_r);

/* The current level of a channel (psx-spx VOLXL/VOLXR, MVOLXL/MVOLXR): ch 0..23 a voice, PC_SPU_MAIN the main volume.
 * lr[0] left, lr[1] right; a bad channel gives zeros. */
void pc_spu_volume_level(int ch, int16_t *lr);

/* The CD input (psx-spx "CD Audio Input"; no CD drive model): queue frames stereo frames (lr[0] left, lr[1] right, ...) and
 * set the CD volume (AVOLL/AVOLR, plain signed 16-bit levels) used from the next rendered frame. Each rendered frame takes one
 * queued frame; an empty queue gives silence. Returns the frames queued, fewer when the queue holds PC_SPU_CD_FIFO_FRAMES. */
unsigned pc_spu_cd_input(const int16_t *lr, unsigned frames, int16_t vol_l, int16_t vol_r);
unsigned pc_spu_cd_queued(void);
/* The CD volume now (AVOLL/AVOLR as the last pc_spu_cd_input set it): lr[0] left, lr[1] right. A sink that queues CD frames
 * passes it back unchanged, so the volume the libsnd HLE programs (SsSetSerialVol) stays in force. */
void pc_spu_cd_volume(int16_t *lr);

/* Render frames 44,100 Hz stereo frames into out (interleaved left, right; signed 16-bit): per frame each voice steps once,
 * its raw sample times its effective level ((envelope * volume) >> 15, psx-spx) is summed, the CD input and the reverb output added, the sum
 * clamped to 16 bits and scaled by the main volume. No host time, integer only: the same calls give the same samples on every
 * host. frames 0 or out NULL does nothing. */
void pc_spu_render(int16_t *out, unsigned frames);

/* A replay hook (tools/pc/r4_send.py, m7-r4latch1fix): while set, each rendered frame takes every voice's post-volume product
 * from parts ([v][0] left, [v][1] right) in place of the one the voice computes (the voices still step and their volumes still
 * clock), and stores the reverb unit's output in wet (0, 0 while the unit is off). Routing, the send latch and the reverb input
 * are the mixer's own. NULL (the default) turns it off; the game never sets it. */
typedef struct PcSpuMixInject {
    s32 parts[PC_SPU_VOICES][2];
    s32 wet[2];
} PcSpuMixInject;
NATIVE_ONLY(PcSpuMixInject);
void pc_spu_mix_inject(PcSpuMixInject *inject);

/* ---- Reverb (reverb.c, step S14; docs/sound-d9-reverb.md) ---- */

#define PC_SPU_REVERB_MODES 10u             /* the reverb types: 0 off, 1..9 psx-spx's "SPU Reverb Examples" */

/* The reverb settings: mode (the reverb type given to pc_spu_reverb_set; a change loads its preset registers, points mBASE at
 * its work area at the top of sound RAM and restarts the buffer address; register stores leave it alone), the reverb output volume (psx-spx vLOUT/vROUT, signed 16-bit), the reverb-on mask (EON, bit
 * n = voice n) and the master enable (SPUCNT bit 7: clear, the unit still reads and outputs but writes nothing). */
typedef struct PcSpuReverb {
    u32 mode;
    int16_t vol_l;
    int16_t vol_r;
    u32 on_mask;
    u32 enable;
} PcSpuReverb;
NATIVE_ONLY(PcSpuReverb);

void pc_spu_reverb_set(const PcSpuReverb *p);
PcSpuReverb pc_spu_reverb_get(void);
/* Set or clear voice v's EON bit; a bad voice is ignored. */
void pc_spu_reverb_voice(int v, int on);
/* 1 when the current type has a preset (the unit runs). */
int pc_spu_reverb_active(void);
/* One 44,100 Hz frame of the unit: in_l/in_r are the mix of the EON voices (clamped to 16 bits), wet[0..1] the reverb output
 * for the main mix. Does nothing (wet zero) while the type has no preset. pc_spu_render calls it; pc_sputest calls it alone. */
void pc_spu_reverb_frame(s32 in_l, s32 in_r, s32 *wet);

/* D9 S20: the unit's SPU registers, as port offsets from 1F801C00h (psx-spx "SPU Reverb Registers"). The library HLE programs
 * them one store at a time, in the original's order (libsnd.c, R1). The core runs on them as written: an mBASE store points the
 * work area there, sets the buffer address and starts the unit; SPUCNT's bit 7 is its write enable (the other bits are kept
 * for reads only). pc_spu_reverb_set stays the tests' shortcut: a changed mode loads that type's preset into the registers. */
#define PC_SPU_REG_VLOUT  0x184u
#define PC_SPU_REG_VROUT  0x186u
#define PC_SPU_REG_EON_LO 0x198u
#define PC_SPU_REG_EON_HI 0x19Au
#define PC_SPU_REG_MBASE  0x1A2u
#define PC_SPU_REG_SPUCNT 0x1AAu
#define PC_SPU_REG_REVERB 0x1C0u            /* the 32 registers 1C0h..1FEh (dAPF1 .. vRIN) */
void pc_spu_reverb_reg_write(u32 reg, u16 value);
u16 pc_spu_reverb_reg_read(u32 reg);
/* psx-spx's example registers and mBASE for reverb type 1..9 (docs/sound-d9-reverb.md, the type numbers); -1 for any other. */
int pc_spu_reverb_preset(u32 type, u16 *regs, u16 *mbase);
/* A test hook: observer(reg, value) runs at the top of every pc_spu_reverb_reg_write. NULL (the default) turns it off;
 * pc_spu_reset leaves it set. */
typedef void (*PcSpuRegObserver)(u32 reg, u16 value);
void pc_spu_observe_reverb_regs(PcSpuRegObserver observer);
/* The work area's start and the buffer address (byte addresses) and the 44,100 Hz frames run since reset (even: the next
 * frame computes the left side). For pc_game --spu-snaps. */
void pc_spu_reverb_position(u32 *base, u32 *cur, u32 *frame);

/* The ADPCM decoder (adpcm.c): 16 bytes to 28 samples with the two history samples carried in *old / *older (each clamped
 * to 16 bits); returns the block's flag byte. */
u8 pc_spu_adpcm_decode(const u8 *block, s32 *old, s32 *older, s16 *out);

/* Internal to the core (spu_ram.c to voice.c): copy the 16-byte block at addr, the address wrapping inside sound RAM; zero
 * the whole RAM. */
void pc_spu_ram_block(u32 addr, u8 *dst);
void pc_spu_ram_clear(void);
/* Internal (reverb.c): one signed 16-bit little-endian sample of the work area, at an even byte address inside sound RAM. */
s32 pc_spu_ram_get16(u32 addr);
void pc_spu_ram_set16(u32 addr, int16_t value);

/* Internal (voice.c to mix.c / reverb.c): reset the mixer and reverb state (pc_spu_reset); a voice's volume registers were
 * written (pc_spu_voice_set). */
void pc_spu_mix_reset(void);
void pc_spu_reverb_reset(void);
void pc_spu_mix_voice_volume(int v, u16 vol_l, u16 vol_r);

#endif
