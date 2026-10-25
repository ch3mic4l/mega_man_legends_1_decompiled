#ifndef STGREQ_IDS_H
#define STGREQ_IDS_H

#include "common.h"

/* The two request bytes of the record at D_800C3558 (Stg_req b16 / b17 in game_800485E4.c): the stage index (the music area) and the entry point,
 * unsigned bytes (every read of them is an `lbu`). Scalars: the -G0 units (every overlay, main's -G0 files) address them absolutely. The
 * -G32 main units that use them (game_8001F23C.c, game_80064060.c, game_envelope.c) do not include this header: a scalar goes gp-relative
 * there and the bytes lie out of the gp window, so they declare them unsized (`u8 []`). */
extern u8 D_800C356E; /* the stage index of the request */
extern u8 D_800C356F; /* its entry index */

#endif
