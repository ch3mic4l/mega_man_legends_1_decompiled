#ifndef PSYQ_LIBGTE_H
#define PSYQ_LIBGTE_H

#include "common.h"

/* Psy-Q LIBGTE: the GTE set-up and the sine/cosine table calls. Written for this project from observed usage
 * (docs/legal.md; the names and addresses are in docs/psyq.md, the argument and result registers are read off the call
 * sites in func_80011F04); only what the C code calls is declared. The GTE itself is only ever reached through
 * include/gte.h. rsin/rcos take an angle where 0x1000 is a full turn and return a 4.12 fixed-point value. */

void InitGeom(void);
void SetGeomOffset(s32 ofx, s32 ofy);
void SetGeomScreen(s32 h);
s32 rsin(s32 a);
s32 rcos(s32 a);

#endif /* PSYQ_LIBGTE_H */
