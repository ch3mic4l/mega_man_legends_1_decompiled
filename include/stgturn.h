#ifndef STGTURN_H
#define STGTURN_H

#include "psyq/libgte.h"

/* The turn (a signed angle, 4096 per revolution) from the position `a` toward `b`, from heading `base`, limited to `lim`. The definition narrows its result to s16;
 * a caller whose code sign-extends the halfword after the call writes (s16)Bearing_step_yaw(...), one whose code does not (st00) uses the value as it is. `lim` is an s32:
 * the definition narrows it itself ((s16)lim << 1) and a caller passes its limit as it has it, without the narrowing an s16 parameter would add. */
s32 Bearing_step_yaw(SVECTOR *a, SVECTOR *b, s16 base, s32 lim);
/* The same turn about the other axis (the pitch; src/main/game_80031618.c): from `a` toward `b`, from the angle `base`, limited to `lim`; the result is a halfword too. */
s32 Bearing_step_pitch(SVECTOR *a, SVECTOR *b, s16 base, s16 lim);

#endif
