#ifndef PSYQ_LIBSND_H
#define PSYQ_LIBSND_H

#include "common.h"

/* Psy-Q LIBSND: sound library (SPU serial input, the CD audio mix).
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

void SsInit(void);
void SsSetSerialAttr(s32 s_num, s32 attr, s32 mode);
void SsSetSerialVol(s32 s_num, s16 l_vol, s16 r_vol);
/* Nonzero while a sequence has not reached its end. Types from the one caller (Sound_seq_slot_is_playing): the first argument is a
 * halfword loaded with lh, the second a byte, and the caller keeps the result as a halfword (sll/sra 16 after the call). */
/* Sequence-player set-up as Sound_init calls it (names from docs/psyq.md; argument types from the call sites): the table
 * buffer and its two sizes, the tick mode, the start, and the SPU environment record the game builds on the stack (two
 * words: a mask and a value). */
void SsSetTableSize(void *addr, s16 s_max, s16 t_max);
void SsSetTickMode(s32 tick_mode);
void SsStart(void);
void SpuSetEnv(void *env);
s16 SsIsEos(s16 access_num, s16 seq_num);
/* Volume and reverb as Sound_mixer_step calls them (the Psy-Q names; argument types from the call sites: halfword volumes, the
 * reverb type and the reserved-voice count as the bytes the game keeps them in). */
void SsSetMVol(s16 l_vol, s16 r_vol);
void SsSetMono(void);
void SsSetStereo(void);
void SsSetRVol(s16 l_vol, s16 r_vol);
s16 SsUtSetReverbType(s16 type);
void SsUtReverbOn(void);
void SsUtSetReverbDepth(s16 l_depth, s16 r_depth);
s8 SsSetReservedVoice(u8 voices);
/* Sound banks (VAB) as the chunk loader Cd_state_read_chunks calls them: open the head at an address, send the body in 0x800-byte
 * parts until the bank id comes back, close. Argument types from the call sites (the bank id a halfword). */
void SsVabClose(s16 vab_id);
s16 SsVabOpenHeadSticky(u8 *addr, s16 vab_id, s32 sb_addr);
s16 SsVabTransBodyPartly(u8 *addr, s32 size, s16 vab_id);
/* Waits for (mode 1) or polls the transfer's end; the original left 1 in v0 on every call (the game ignores it, as it does the
 * rest: docs/pc-port/libsnd-libspu-stubs.md, "libsnd/libspu stubs"), so the type is the Psy-Q one, a short, rather than void: no codegen difference. */
s16 SsVabTransCompleted(s32 mode);
s16 SsUtKeyOffV(s16 vc);
/* Psy-Q's single-voice key on (voice, bank, program, tone, note, fine, left/right volume); no game caller, PC port only. */
s16 SsUtKeyOnV(s16 vc, s16 vab, s16 prog, s16 tone, s16 note, s16 fine, s16 voll, s16 volr);
/* The SPU address of a tone's sample, as Sound_voice_start calls it (types from the call site and its local declaration), and the
 * libsnd internal Sound_mixer_step calls before it changes the reserved voices (named by its address: the name is not known; the
 * library's own reset of the voice table, docs/pc-port/libsnd-libspu-stubs.md, "libsnd/libspu stubs"). */
s32 SsUtGetVagAddr(s16 vab, s16 vag);
void func_80070974(s32 arg0);

/* The sequence player as Sound_command_start_sep (a SEP sound command), Sound_stop_used_slots and Sound_mixer_step call it: open a SEP at an address on a
 * bank (the result is the access number the later calls take, -1 = none), play one of its sequences, stop, close. Types are the game's
 * own declarations (src/main/cd_loader.c): the SEP address is a u32 read from a table, the numbers halfwords, the mode a byte.
 * func_80070114 / _SsSndPlay_8007013c (stop a sequence player of the SEQ / SEP kind) and func_80070634 / func_80070694 (their volumes)
 * keep the names of their addresses (docs/pc-port/libsnd-libspu-stubs.md, "libsnd/libspu stubs"). */
s16 SsSepOpen(u32 addr, s16 vab_id, s16 seq_num);
void SsSepPlay(s16 access_num, s16 seq_num, s8 play_mode, s16 l_count);
void SsSepClose(s16 access_num);
/* SEQ twin, types from Sound_command_start_sequence: a table address, bank halfword,
 * access halfword, play mode 1, repeat count 0 or 1. */
s16 SsSeqOpen(u32 addr, s16 vab_id);
void SsSeqPlay(s16 access_num, s8 play_mode, s16 l_count);
void SsSeqClose(s16 access_num);
void func_80070114(s32 voice);
void _SsSndPlay_8007013c(s32 voice, s32 seq);
void func_80070634(s16 voice, s16 l, s16 r);
void func_80070694(s16 voice, s16 x, s16 l, s16 r);

#endif /* PSYQ_LIBSND_H */
