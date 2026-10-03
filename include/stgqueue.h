#ifndef STGQUEUE_H
#define STGQUEUE_H

#include "stgpos.h"

/* Main's queue writer (src/main/game_80017618.c): stores the id and the 8-byte position in the next 0x14-byte slot of the
 * buffer at D_80098938. Shared by main's definition and the stage overlays that call it. */
void func_8001A050(s16 id, StgPos *pos);

#endif
