#ifndef CDQUEUE_H
#define CDQUEUE_H

#include "common.h"

/* Main's CD request queue helpers (src/main/game_80017618.c): one declaration each, included by the definitions and by every caller. */
void Cd_enqueue_4_id(u32 id);     /* queues the read of chunk `id` (the id of a request word) */
void Cd_enqueue_6(s32 arg0);
void Cd_enqueue_7_file(s32 arg0); /* queues the read of file `arg0` of the file table */
void Cd_wait_idle(void);          /* runs frames until the request queue is empty */
s32 Cd_is_busy(void);             /* nonzero while a CD request is queued or running */

#endif
