#ifndef SEEKREC_H
#define SEEKREC_H

#include "common.h"
#include "psyq/libgte.h"
#include "ps1ptr.h"

/* The part of an actor record (PS1-layout) the target search reads and writes. */
typedef struct {
    u8 pad0[0x14];
    s16 pos[3];
    u8 pad1A[0x56 - 0x1A];
    s16 yaw;
    u8 pad58[0x74 - 0x58];
    s8 mode;
    u8 pad75[0x11C - 0x75];
    u16 held;
    u8 pad11E[0x136 - 0x11E];
    u16 mask;
    u8 pad138[0x174 - 0x138];
    s8 b174;
    u8 pad175[2];
    s8 b177;
    u8 pad178[0x182 - 0x178];
    u16 dist;
    u32 target;
} SeekRec;
PS1_LAYOUT(SeekRec, 0x188);

/* The reach test of src/main/game_8003BE40.c; shared with its native tests (src/pc/functest) so that every declaration is the one type. */
u32 Actor_probe_reach_box(SeekRec *actor, u16 *object_pos, SVECTOR *rotation, u32 box_addr);

#endif
