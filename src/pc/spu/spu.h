#ifndef PC_SPU_H
#define PC_SPU_H

/* The software SPU (docs/pc-port.md, "Software SPU (D9)"; docs/sound-d9-plan.md, steps S3, S4): the 512 KiB sound RAM, the
 * SPU-ADPCM decoder, the 24 voices with their pitch counters and Gaussian interpolation (step S3) and their ADSR envelopes
 * (adsr.c, step S4), written from psx-spx "SPU" alone.
 * The narrow interface the libspu and libsnd HLE (steps S8, S9) program it through. Every address here is an SPU byte address
 * (0 .. 512 KiB - 1), a u32 checked against PC_SPU_RAM_SIZE; no host pointer goes into ps1ram and the core never reads
 * ps1ram: a caller hands it bytes. The core's state is native (C3, NATIVE_ONLY) and has no PS1 layout.
 *
 * Not here yet (step S5, mix.c / reverb.c): the voice volumes applied to the output, the main volume and its sweep, reverb,
 * the CD input, the mix of 24 voices with clamping and the 44,100 Hz render loop (`pc_spu_main_volume`, `pc_spu_reverb_set`,
 * `pc_spu_cd_input`, `pc_spu_render`). */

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
 * does not give the SPU's DMA block size. An acknowledged deviation (docs/pc-port.md, "Software SPU (D9)"). */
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

/* A voice's programmed registers (psx-spx "SPU Voice Registers"): volume left/right (stored for S5, which applies them; bit 15
 * clear is the direct mode), pitch (1000h = 44,100 Hz), start and repeat as SPU byte addresses, ADSR1/ADSR2 (the envelope's
 * rates and sustain level, adsr.c). */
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

/* The state of voice v; a bad voice gives all zero. */
PcSpuVoiceState pc_spu_voice_state(int v);

/* Test hook (pc_sputest; S5's mixer calls the same step): advance voice v by one 44,100 Hz tick. out[0] is the interpolated
 * sample, out[1] that sample times the envelope (both before the voice volume, which S5 applies). A bad voice writes zeros. */
void pc_spu_voice_step(int v, int16_t *out);

/* The ADPCM decoder (adpcm.c): 16 bytes to 28 samples with the two history samples carried in *old / *older (each clamped
 * to 16 bits); returns the block's flag byte. */
u8 pc_spu_adpcm_decode(const u8 *block, s32 *old, s32 *older, s16 *out);

/* Internal to the core (spu_ram.c to voice.c): copy the 16-byte block at addr, the address wrapping inside sound RAM; zero
 * the whole RAM. */
void pc_spu_ram_block(u32 addr, u8 *dst);
void pc_spu_ram_clear(void);

#endif
