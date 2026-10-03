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
s16 SsIsEos(s16 access_num, s16 seq_num);

#endif /* PSYQ_LIBSND_H */
