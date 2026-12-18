#ifndef STGQUEUE_H
#define STGQUEUE_H

#include "stgpos.h"

/* Main's queue writer (src/main/game_80017618.c): stores the id and the 8-byte position in the next 0x14-byte slot of the
 * buffer at Sound_queue_tail. `id` is an s32: the callee stores only its low halfword and callers pass it unextended. Shared by main's definition and the stage overlays that call it. */
s32 Sound_queue_command_at(s32 id, StgPos *pos);

#endif
