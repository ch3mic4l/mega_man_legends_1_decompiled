#ifndef PC_LIBSND_SEQ_H
#define PC_LIBSND_SEQ_H

#include "common.h"
#include "spu.h"

/* Native public-format bank data; no pointers retained in PS1 RAM. */
typedef struct {
    u8 volume, pan, center, fine, low, high, bend_down, bend_up;
    u8 program_volume, program_pan, bank_volume, bank_pan;
    u16 adsr1, adsr2, vag;
    u8 priority;                /* VAB tone byte +0: the S11 stealing order */
    u8 mode;                    /* VAB tone byte +1: psx-spx "0=Normal, 4=Reverberation" (D9 S14) */
} PcSndTone;
NATIVE_ONLY(PcSndTone);
int pc_snd_bank_tone(int bank, int program, int tone, PcSndTone *out);
void pc_snd_seq_reset(void);
void pc_snd_seq_limits(int accesses, int tracks);
/* SsUtKeyOnV / SsUtKeyOffV's side of the allocator: program and claim a voice (key on queued), release the claim. */
int pc_snd_seq_util_on(int voice, const PcSndTone *tone, u32 address, int note, int fine, int voll, int volr);
void pc_snd_seq_util_off(int voice);

/* Bounded native entry used by synthetic tests/tools. Game APIs lack a length: SEQ ends at EOT and SEP uses its
 * record lengths, with PS1 RAM as the outer bound. Nothing is copied or read past length. */
s16 pc_snd_seq_open_sized(u32 addr, u32 length, s16 bank, s16 count, int sep);

/* Inspection of programmed voices and dispatched events, independent of the renderer's release state. */
int pc_snd_seq_voice(int voice, PcSpuVoice *params);
u32 pc_snd_seq_event_count(int access, int sequence);
/* the CC99 loop rewinds of a sequence since its play (D9 S16, the census) */
u32 pc_snd_seq_rewind_count(int access, int sequence);
typedef void (*PcSndSeqObserver)(int access, int sequence, u32 sound_tick, u8 status, u8 a, u8 b);
void pc_snd_seq_observe(PcSndSeqObserver observer);

#endif
