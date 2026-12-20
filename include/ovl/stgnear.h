#ifndef OVL_STGNEAR_H
#define OVL_STGNEAR_H

#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"

/* The near-object view of a stage object's +0x4E0 area (st00 Stg_actor4e0_frame_update, st13 Stg_actor4e0_frame_update; it runs past StgRec's f4E0 into the pad
 * after it, PS1-layout): flags bit 3 asks for a near-object record each frame, appended by Nearobj_append_single from pos with
 * attr in its attribute word and f14 as the word it fills (cleared every frame); f38 is copied to scratchpad+0x13C. */
typedef struct {
    u16 flags;      /* 0x00, bit 3: append a near-object record */
    u16 rand_value; /* 0x02, a random halfword set every frame (rand()) */
    u8 pad04[4];
    u16 attr;       /* 0x08, ORed into the record's attribute word */
    u8 pad0A[2];
    SVECTOR pos;    /* 0x0C, a copy of f180[0] */
    s32 hit_word;        /* 0x14, the word Nearobj_append_single fills (it touches the 8 bytes at 0x14) */
    u8 pad18[0x20];
    u16 look_angle;        /* 0x38 */
} StgNear4E0;
PS1_LAYOUT(StgNear4E0, 0x3C);

#endif
