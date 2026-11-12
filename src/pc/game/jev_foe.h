#ifndef PC_GAME_JEV_FOE_H
#define PC_GAME_JEV_FOE_H

#include "common.h"
#include "ps1ptr.h"

/* --jev-foe-sel (jev_link.h; m7-pcplay11, P18): the enemy the route walker hunts when no HUD row names one. The robots of st05 area 1's
 * attack (selector 0x1C) are records of the pool D_8009F108 (16 records of 0x3C0 bytes, the spawn list's kind-0x20 entries; in-use bits
 * D_800987E8, bit 31 - n for record n; src/main/pool_alloc.c) with no HUD life bar. This picks, among the records of that pool that are
 * in use, run (flag & mask & 1, as func_80016FD4 runs them), have a selector (ObjHdr kind, byte +2) of the set and a life (+0x6E, as
 * PL_WORK) above 0, the one nearest to the player in x/z. Header-only, so that pc_selftest checks it on a synthetic pool. */

#define JEV_FOE_POOL_RECORDS 16
#define JEV_FOE_POOL_STRIDE 0x3C0

/* The head of a pool record as the picker and --jev-foe read it (PS1-layout). */
typedef struct {
    s8 flag;                       /* 0x00: ObjHdr flag */
    u8 pad1;
    u8 kind;                       /* 0x02: ObjHdr kind, the selector of its spawn entry */
    u8 pad3[3];
    u8 mask;                       /* 0x06: ObjHdr mask */
    u8 pad7;
    u8 mode, sub;                  /* 0x08, 0x09: the handler row and its mode (StgRec f08, f09) */
    u8 padA[0xA];
    s16 x, y, z;                   /* 0x14: the point (as PL_WORK pos) */
    u8 pad1A[0x54];
    s16 life;                      /* 0x6E: as PL_WORK life */
} JevFoe;
PS1_LAYOUT(JevFoe, 0x70);

/* 1 when selector k is in the set `sel` (256 bits) */
static inline int jev_foe_sel_has(const u32 *sel, u32 k) {
    return (sel[(k & 0xFF) >> 5] >> (k & 31)) & 1;
}

/* The pool's record index of the nearest live record of the set (or -1); *count gets the number of live records of the set. */
static inline int jev_foe_pick(const u8 *pool, u32 inuse, const u32 *sel, s32 px, s32 pz, int *count) {
    int i, best = -1, n = 0;
    long long bestd = 0;

    for (i = 0; i < JEV_FOE_POOL_RECORDS; i++) {
        const JevFoe *r = (const JevFoe *)(pool + i * JEV_FOE_POOL_STRIDE);
        long long dx, dz, d;

        if (((inuse << i) & (1u << 31)) == 0 || (r->flag & r->mask & 1) == 0 || !jev_foe_sel_has(sel, r->kind) || r->life <= 0) {
            continue;
        }
        n++;
        dx = (long long)r->x - px;
        dz = (long long)r->z - pz;
        d = dx * dx + dz * dz;
        if (best < 0 || d < bestd) {
            best = i;
            bestd = d;
        }
    }
    *count = n;
    return best;
}

#endif
