#ifndef PC_GAME_JEV_WREC_H
#define PC_GAME_JEV_WREC_H

#include "common.h"
#include "stagedata.h"

/* --jev-wrec's `wd<G>_<R>` (jev_link.c; m7-uptown2, m7-uptown2fix): the live halfword d (+6, low 12 bits) of record r of the stage index
 * `idx`, as func_8003B140's walk reads it, or -1 when that walk does not reach record r. The walk (src/main/game_80037534.c) visits
 * records from 0 and stops at the first one whose address word is 0, but slot 0 is its sentinel: the walk sets slot 0's word to 1 before
 * it starts, skips its payload, and sets it back to 0 after a complete walk. So a zero (or one) in slot 0 is not a terminator, the scan
 * of real records starts at slot 1, and record 0 has no d of its own: its result is -1. Header-only, so that pc_selftest checks it on a
 * synthetic index. */
static inline int jev_wrec_live_d(const IdxRecord *idx, u32 r) {
    u32 n;

    if (r == 0 || r >= 0x800) {
        return -1;
    }
    for (n = 1; n <= r; n++) {
        if (idx[n].node == 0) {
            return -1;
        }
    }
    return idx[r].d & 0xFFF;
}

#endif
