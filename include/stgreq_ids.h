#ifndef STGREQ_IDS_H
#define STGREQ_IDS_H

#include "common.h"

/* The two request bytes of the record at Stage_request (Stg_req b16 / b17 in collide_moji_hud.c): the stage index (the music area) and the entry point,
 * unsigned bytes (every read of them is an `lbu`). Scalars: the -G0 units (every overlay, main's -G0 files) address them absolutely. The
 * -G32 main units that use them (stage_sounds.c, memcard_save.c, game_envelope.c) do not include this header: a scalar goes gp-relative
 * there and the bytes lie out of the gp window, so they declare them unsized (`u8 []`). */
extern u8 Stage_request_stage; /* the stage index of the request */
extern u8 Stage_request_entry; /* its entry index */

#endif
