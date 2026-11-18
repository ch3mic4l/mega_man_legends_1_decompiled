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

/* The state line's `wrcut` (jev_link.c; m7-segroute113, m7-segroute113fix): how many records of the stage index `idx` the next
 * func_8003B140 would clear AND write to the save's group of 2-bit words. A record qualifies when its object's flag word has a bit in its
 * top nibble and its halfword d (+6) has none in 0xFFF. The walk keeps one 16-record word in a register and stores it only once all 16
 * records were visited: at the first record whose address word is 0 it returns, so the clears in that last, partial word are never
 * written (a qualifying record 17 with the terminator at 18 counts 0). `flag_top(rec, ctx)` tells whether rec's object's flag word has a
 * top-nibble bit (1 / 0), or -1 when it cannot be read; then the result is -2. Slot 0 is the walk's sentinel (see above) and never
 * qualifies; its word still holds records 1..15. Header-only, so that pc_selftest checks it on a synthetic index. */
typedef int (*JevWrcutFlagTop)(const IdxRecord *rec, void *ctx);

static inline int jev_wrcut_count(const IdxRecord *idx, JevWrcutFlagTop flag_top, void *ctx) {
    int total = 0, word = 0;
    u32 n;

    for (n = 1; n < 0x800; n++) {
        int top;

        if (idx[n].node == 0) {
            return total;            /* the save returns here: `word` is never stored */
        }
        top = flag_top(&idx[n], ctx);
        if (top < 0) {
            return -2;
        }
        if (top != 0 && (idx[n].d & 0xFFF) == 0) {
            word++;
        }
        if ((n & 15) == 15) {
            total += word;           /* the walk stores this word */
            word = 0;
        }
    }
    return total;
}

#endif
