#ifndef PSYQ_LIBSND_H
#define PSYQ_LIBSND_H

#include "common.h"

/* Psy-Q LIBSND: sound library (SPU serial input, the CD audio mix).
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

void SsInit(void);
void SsSetSerialAttr(s32 s_num, s32 attr, s32 mode);
void SsSetSerialVol(s32 s_num, s32 l_vol, s32 r_vol);
/* Nonzero while a sequence has not reached its end. Types from the one caller (func_8001A0A8): the first argument is a
 * halfword loaded with lh, the second a byte, and the caller keeps the result as a halfword (sll/sra 16 after the call). */
/* Sequence-player set-up as func_80019DE0 calls it (names from docs/psyq.md; argument types from the call sites): the table
 * buffer and its two sizes, the tick mode, the start, and the SPU environment record the game builds on the stack (two
 * words: a mask and a value). */
void SsSetTableSize(void *addr, s16 s_max, s16 t_max);
void SsSetTickMode(s32 tick_mode);
void SsStart(void);
void SpuSetEnv(void *env);
s16 SsIsEos(s16 access_num, s16 seq_num);
/* Volume and reverb as func_8001AEF0 calls them (the Psy-Q names; argument types from the call sites: halfword volumes, the
 * reverb type and the reserved-voice count as the bytes the game keeps them in). */
void SsSetMVol(s16 l_vol, s16 r_vol);
void SsSetMono(void);
void SsSetStereo(void);
void SsSetRVol(s16 l_vol, s16 r_vol);
s16 SsUtSetReverbType(s16 type);
void SsUtReverbOn(void);
void SsUtSetReverbDepth(s16 l_depth, s16 r_depth);
s8 SsSetReservedVoice(s8 voices);
/* Sound banks (VAB) as the chunk loader func_8001BB4C calls them: open the head at an address, send the body in 0x800-byte
 * parts until the bank id comes back, close. Argument types from the call sites (the bank id a halfword). */
void SsVabClose(s16 vab_id);
s16 SsVabOpenHeadSticky(u8 *addr, s16 vab_id, s32 sb_addr);
s16 SsVabTransBodyPartly(u8 *addr, s32 size, s16 vab_id);
/* Waits for (mode 1) or polls the transfer's end; the original left 1 in v0 on every call (the game ignores it, as it does the
 * rest: docs/pc-port.md, "libsnd/libspu stubs"), so the type is the Psy-Q one, a short, rather than void: no codegen difference. */
s16 SsVabTransCompleted(s32 mode);
s16 SsUtKeyOffV(s16 vc);
/* The SPU address of a tone's sample, as func_8001A744 calls it (types from the call site and its local declaration), and the
 * libsnd internal func_8001AEF0 calls before it changes the reserved voices (named by its address: the name is not known; the
 * library's own reset of the voice table, docs/pc-port.md, "libsnd/libspu stubs"). */
s32 SsUtGetVagAddr(s16 vab, s16 tone);
void func_80070974(s32 arg0);

#endif /* PSYQ_LIBSND_H */
