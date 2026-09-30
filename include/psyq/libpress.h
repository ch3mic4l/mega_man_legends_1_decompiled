#ifndef PSYQ_LIBPRESS_H
#define PSYQ_LIBPRESS_H

#include "common.h"

/* Psy-Q LIBPRESS: MDEC and the run-length decoder used for .STR playback.
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

void DecDCTReset(s32 mode);
void DecDCTin(u32 *buf, s32 mode);
void DecDCTvlc(s32 *in, u32 *out);
void DecDCTout(u8 *buf, s32 len);
void DecDCToutCallback(void (*func)(void));

#endif /* PSYQ_LIBPRESS_H */
