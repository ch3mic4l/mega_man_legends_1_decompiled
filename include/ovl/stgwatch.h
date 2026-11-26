#ifndef OVL_STGWATCH_H
#define OVL_STGWATCH_H

#include "common.h"
#include "ps1ptr.h"

/* The records of the stage record's per-frame watch (st00 Stg_watch_update, st13 Stg_watch_update: two 1,216-byte functions with the same asm). */

/* An 12-byte entry of the list the record's word +0x14 addresses (PS1-layout); the halfword -1 at +0 ends the list. */
typedef struct {
    s16 end;     /* 0x00 */
    s16 key;     /* 0x02: compared with the record's signed byte +0x1C */
    s8 x, z;     /* 0x04, 0x05: the corner of the player's cell box (the player's position >> 9) */
    u8 w, h;     /* 0x06, 0x07: its size */
    u32 targets; /* 0x08: the PS1 address of 24-byte records, the flag number at +0x14 of each */
} StgWatch;
PS1_LAYOUT(StgWatch, 12);

/* The pad class code selects (Pool_class_of_id: 0x20, 0x40, 0x60, 0xE0 pick D_800987E8, D_80098B20, D_800987CC, D_800989CC) against the copy of it the
 * last call kept: the bit 31 - (code & 0x1F) when it was set in the copy and has changed. */
#define STG_EDGE(cur, prev, code) ((((cur) ^ (prev)) & (prev)) & ((1u << 31) >> ((code) & 0x1F)))

#endif
