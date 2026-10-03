#ifndef PSYQ_LIBETC_H
#define PSYQ_LIBETC_H

#include "common.h"

/* Psy-Q LIBETC: interrupt callbacks and the vertical-blank counter.
 * Written for this project from observed usage (docs/legal.md); only what the C code calls is declared. */

void ResetCallback(void);
s32 VSync(s32 mode);
void VSyncCallback(s32 (*func)(void));
void StopCallback(void);
void SetVideoMode(s32 mode);

#endif /* PSYQ_LIBETC_H */
