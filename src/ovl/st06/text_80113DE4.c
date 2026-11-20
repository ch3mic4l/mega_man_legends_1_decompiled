#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"

/* Initialises the record: f64 = 0x80, ORs 2 into f00, func_8002F9C4(record, NULL), f158 = 0x02000200, the word at +0x15C = 0x200,
 * f15E = 0x4210, pos.y = func_80048E6C(record) and f20 = pos.y << 16, f78 = &D_80125458, f6E, fB0, fB2, f10, f54, f58 and the words
 * at +0x44 and +0x48 = 0, f08 = 1, f09 = 0, state and f0B = 0, func_800322A8(record, 2, 0). */
void func_80113DE4(StgRec *rec) {
    s32 height;
    /* Unused frame slot shared with sibling func_801141EC: 0x28-byte frame, sp+16..31 unused, s0 and ra saved at sp+32/36. */
    s32 pad[4];

    rec->f64 = 0x80;
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    rec->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    height = func_80048E6C((u8 *)rec);
    rec->pos.y = height;
    rec->f20 = (u32)height << 16;
    rec->f78 = PS1_A(D_80125458);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = 0;
    rec->f54 = 0;
    rec->f58 = 0;
    STG_SET_HALF_PAIR(rec->f44, rec->f46, 0, 0);
    STG_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    func_800322A8((u8 *)rec, 2, 0);
}

/* Switch on f09. 0: when D_80098A72 == 0: func_80053A08(0, 0x12), f09++, func_8001A008(0x16F,
 * 0, 0). 1: when D_80098A58 mask 0x08000000 is clear: f44 = 0x200, f0C = -0x60, f09++. 2:
 * f0C--; when f0C == 0: func_8001F158(), f0C = 3, f44 = 0, f09++; then, whether or not that
 * fired, when fA6 != 0: func_8001A050(0x112, &pos) and, when (rand() & 3) == 0,
 * func_8001A050(0x171, &pos); falls through to 3. 3: when D_800C4C51 == 2: func_80053A08(0,
 * 0x14), pos = (0x1EA, -1, -0x1371), f44 = 0x140, f0C = -0x22, f56 = 0, f1C/f20/f24 = pos
 * x/y/z << 16, f09++. 4: f0C--; when f0C == 0: f08 = 2, f09 = 0; then when fA6 != 0:
 * func_8001A008(0x112, 0, 0) and, when (rand() & 3) == 0, func_8001A008(0x171, 0, 0). After
 * the switch, always func_8002FEA4(r, f44, 0, 0). */
void func_80113EA0(StgRec *r) {
    switch (r->f09) {
    case 0:
        if (D_80098A72 == 0) {
            func_80053A08(0, 0x12);
            r->f09 = r->f09 + 1;
            func_8001A008(0x16F, 0, 0);
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            r->f44 = 0x200;
            r->f0C = -0x60;
            r->f09 = r->f09 + 1;
        }
        break;
    case 2:
        r->f0C = r->f0C - 1;
        if (r->f0C == 0) {
            func_8001F158();
            r->f0C = 3;
            r->f44 = 0;
            r->f09 = r->f09 + 1;
        }
        if (r->fA6 != 0) {
            func_8001A050(0x112, &r->pos);
            if (!(rand() & 3)) {
                func_8001A050(0x171, &r->pos);
            }
        }
        /* fallthrough */
    case 3:
        if (D_800C4C51 == 2) {
            func_80053A08(0, 0x14);
            r->pos.x = 0x1EA;
            r->pos.y = -1;
            r->pos.z = -0x1371;
            r->f44 = 0x140;
            r->f0C = -0x22;
            r->f56 = 0;
            r->f1C = (u32)(s32)r->pos.x << 0x10;
            /* store order kept for the match: f20 before f24, f09 last (cc1 interleaves the loads and the stores) */
            r->f20 = (u32)(s32)r->pos.y << 0x10;
            r->f24 = (u32)(s32)r->pos.z << 0x10;
            r->f09++;
        }
        break;
    case 4:
        r->f0C = r->f0C - 1;
        if (r->f0C == 0) {
            r->f08 = 2;
            r->f09 = 0;
        }
        if (r->fA6 != 0) {
            func_8001A008(0x112, 0, 0);
            if (!(rand() & 3)) {
                func_8001A008(0x171, 0, 0);
            }
        }
        break;
    }
    func_8002FEA4((u8 *)r, r->f44, 0, 0);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_801140DC(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* Per-frame handler. Copies pos to pos2, fix.x/y/z/w to fix2 and rot to rot2; calls the handler D_80125464[f08](record, fix.w).
 * When mask 2 of f00 is set calls func_8002C8CC(record, 0x30, 0x200, 0). When state is non-zero calls func_80032488(record),
 * else state = 1. */
void func_801140FC(ObjHdr *obj) {
    s32 fx, fy, fz;
    s32 fix_w;
    u8 st; /* NEEDED: the original increments the byte state in the branch delay slot; either word type changes 1 line. */

    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos; /* PS1-layout */
    fx = ((StgMove *)((StgRec *)obj))->fix.x;
    fy = ((StgMove *)((StgRec *)obj))->fix.y;
    fz = ((StgMove *)((StgRec *)obj))->fix.z;
    fix_w = ((StgMove *)((StgRec *)obj))->fix.w;
    ((StgMove *)((StgRec *)obj))->fix2.x = fx;
    ((StgMove *)((StgRec *)obj))->fix2.y = fy;
    ((StgMove *)((StgRec *)obj))->fix2.z = fz;
    ((StgMove *)((StgRec *)obj))->fix2.w = fix_w;
    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot; /* PS1-layout */
    PS1_FN(StgFn3, D_80125464[((StgRec *)obj)->f08])(((StgRec *)obj), fix_w);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)obj), 0x30, 0x200, 0);
    }
    st = ((StgRec *)obj)->state;
    if (st != 0) {
        func_80032488((u8 *)((StgRec *)obj));
        return;
    }
    ((StgRec *)obj)->state = st + 1;
}

/* Initialises the record: f64 = 0x80, ORs 2 into f00, func_8002F9C4(record, NULL), f158 = 0x02000200, the word at +0x15C = 0x200,
 * f15E = 0x4210, pos.y = func_80048E6C(record) and f20 = pos.y << 16, f78 = &D_80125470, f6E, fB0, fB2, f10, f54, f58 and the words
 * at +0x44 and +0x48 = 0, f08 = 1, f09 = 0, state and f0B = 0, func_800322A8(record, 2, 0). */
void func_801141EC(StgRec *rec, s32 unused) {
    s32 height;
    /* Unused frame slot shared with sibling func_80113DE4: 0x28-byte frame, sp+16..31 unused, s0 and ra saved at sp+32/36. */
    s32 pad[4];

    rec->f64 = 0x80;
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, NULL);
    rec->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    height = func_80048E6C((u8 *)rec);
    rec->pos.y = height;
    rec->f20 = (u32)height << 16;
    rec->f78 = PS1_A(D_80125470);
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = 0;
    rec->f54 = 0;
    rec->f58 = 0;
    STG_SET_HALF_PAIR(rec->f44, rec->f46, 0, 0);
    STG_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
    rec->f08 = 1;
    rec->f09 = 0;
    STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
    func_800322A8((u8 *)rec, 2, 0);
}
