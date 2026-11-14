#ifndef PC_GAME_JEV_FOE_H
#define PC_GAME_JEV_FOE_H

#include "common.h"
#include "ps1ptr.h"

#include <stdio.h>
#include <string.h>

/* --jev-foe-sel (jev_link.h; m7-pcplay11, P18): the enemy the route walker hunts when no HUD row names one. The robots of st05 area 1's
 * attack (selector 0x1C) are records of the pool D_8009F108 (16 records of 0x3C0 bytes, the spawn list's kind-0x20 entries; in-use bits
 * D_800987E8, bit 31 - n for record n; src/main/pool_alloc.c) with no HUD life bar. This picks, among the records of that pool that are
 * in use, run (flag & mask & 1, as func_80016FD4 runs them), have a selector (ObjHdr kind, byte +2) of the set and a life (+0x6E, as
 * PL_WORK) above 0, the one nearest to the player in x/z. Header-only, so that pc_selftest checks it on a synthetic pool. */

#define JEV_FOE_POOL_RECORDS 16
#define JEV_FOE_POOL_STRIDE 0x3C0
/* m7-pcplay37: the big-actor pool D_800C3580 (4 records of 0x5A4, in-use bits D_80098B20; func_80031498), where st13's boss puts its
 * three bodies (selector 0x11, func_80114BC8); the picker scans it too, with the same rules */
#define JEV_FOE_POOL3_RECORDS 4
#define JEV_FOE_POOL3_STRIDE 0x5A4
/* m7-segroute62: the two pools of 0x10C records --jev-recs lists as shots= (D_8009CF88, 32 records, in-use bits D_800987CC, func_80031518;
 * D_800BFB20, 16 records, D_800989F0, func_80031598): the arena boss's shots (selector 0x30) are records of the first. Their head is
 * the JevFoe head below (both allocators clear it as func_80031418 does). */
#define JEV_SHOT_POOL_RECORDS 32
#define JEV_SHOT_POOL2_RECORDS 16
#define JEV_SHOT_POOL_STRIDE 0x10C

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

/* The record index, in a pool of `records` records of `stride` bytes, of the nearest live record of the set (or -1); *count gets the
 * number of live records of the set, *dist (when not 0) the squared x/z distance of the one picked. */
static inline int jev_foe_pick_in(const u8 *pool, int records, int stride, u32 inuse, const u32 *sel, s32 px, s32 pz, int *count,
                                  long long *dist) {
    int i, best = -1, n = 0;
    long long bestd = 0;

    for (i = 0; i < records; i++) {
        const JevFoe *r = (const JevFoe *)(pool + i * stride);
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
    if (dist) {
        *dist = bestd;
    }
    return best;
}

/* jev_foe_pick_in on the pool D_8009F108's geometry (16 records of 0x3C0) */
static inline int jev_foe_pick(const u8 *pool, u32 inuse, const u32 *sel, s32 px, s32 pz, int *count) {
    return jev_foe_pick_in(pool, JEV_FOE_POOL_RECORDS, JEV_FOE_POOL_STRIDE, inuse, sel, px, pz, count, 0);
}

/* --jev-recs (m7-segroute60): every record of a pool whose in-use bit is set, whatever its flag, selector or life, appended to buf as
 * `<tag><index>:<selector>:<life>:<x>:<y>:<z>:<mode>:<sub>:<run>` items separated by ',' (run = flag & mask & 1, the bit func_80016FD4
 * runs a record by). The route walker's live legs (tools/pc/livewalk.py) read them: st1d street 1's roof records 0x0E and their 0x02
 * parts, which the picker above leaves out while they sleep. Returns the number of items written; stops at the first one that does not
 * fit (buf stays a terminated string). */
static inline int jev_recs_text(char *buf, size_t size, char tag, const u8 *pool, int records, int stride, u32 inuse) {
    int i, n = 0;
    size_t used = strlen(buf);

    for (i = 0; i < records; i++) {
        const JevFoe *r = (const JevFoe *)(pool + i * stride);
        int w;

        if (((inuse << i) & (1u << 31)) == 0) {
            continue;
        }
        w = snprintf(buf + used, size - used, "%s%c%d:%d:%d:%d:%d:%d:%d:%d:%d", used > 0 && buf[used - 1] != '=' ? "," : "", tag, i,
                     (int)r->kind, (int)r->life, (int)r->x, (int)r->y, (int)r->z, (int)r->mode, (int)r->sub, (r->flag & r->mask & 1) != 0);
        if (w < 0 || (size_t)w >= size - used) {
            buf[used] = 0;
            break;
        }
        used += (size_t)w;
        n++;
    }
    return n;
}

#endif
