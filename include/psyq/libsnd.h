#ifndef PSYQ_LIBSND_H
#define PSYQ_LIBSND_H

#include "common.h"

/* Psy-Q LIBSND: sound library (SPU serial input, the CD audio mix).
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

void SsInit(void);
void SsSetSerialAttr(s32 s_num, s32 attr, s32 mode);
void SsSetSerialVol(s32 s_num, s32 l_vol, s32 r_vol);

#endif /* PSYQ_LIBSND_H */
