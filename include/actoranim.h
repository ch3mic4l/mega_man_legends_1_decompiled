#ifndef ACTORANIM_H
#define ACTORANIM_H

#include "common.h"

/* The animation tick of an actor record (src/main/game_800320B8.c; the records are PS1-layout, callers pass a StgRec, a SeekRec or
 * a bare byte pointer, so the parameter is `void *`). */
void func_80032488(void *rec);

#endif
