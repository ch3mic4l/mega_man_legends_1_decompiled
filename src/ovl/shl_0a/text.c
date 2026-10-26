#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "actorhelpers.h"
#include "psyq/libgte.h"
#include "plwork.h"
#include "nearobj.h"

void func_80051BAC(u8 *rec);
extern u32 D_800D8F50[];

void func_800D8804(StgHdlRec *arg0) {
    PS1_FN(StgHdlFn, D_800D8F50[arg0->f08])(arg0);
    func_80051BAC((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/shl_0a/nonmatchings/text", func_800D8854);

s32 func_8001A050(s32 id, StgPos *pos);
void func_800D8BE8(StgRec *obj);
void func_800D8E48(StgRec *obj);
extern u8 D_800D8F40[16]; /* 8 byte pairs, indexed by (f0B & 7) * 2 */

/* Per-frame step of the shell: a hit (func_80037694 with flag 0x40) or a run-out timer (f7C) ends it (the burst of func_800D8BE8, the sound 0x130 at its
 * position, release by func_80031930); else the previous fixed-point position and the position are saved at +0x34 and +0x2C, the vertical speed f46 gains
 * f4E, the 16.16 position advances by the speed (f44, f46, f48) << 8, its high halfwords become the position (and its copy at +0x90), and the frame
 * counter f0B picks the byte pair at +0x96/+0x97 from D_800D8F40 before the near-object registration of func_800D8E48. */
void func_800D8A88(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    s32 x;
    s32 y;
    s32 z;
    s32 idx;
    s32 hit;
    /* unused frame slot shared with the sibling functions shl_06:func_800D8A6C (in other stage overlays): the same 56 B frame, registers saved at sp+48/52, unused local area sp+16..47 */
    VECTOR v;    /* matching: the original's frame holds the 32 bytes of the three vectors of the shell template's homing step (shl_08 func_800D8AE0), which this shell does not use (without them the frame is 0x18 instead of 0x38) */
    /* unused frame slot shared with the sibling functions shl_06:func_800D8A6C (in other stage overlays): the same 56 B frame, registers saved at sp+48/52, unused local area sp+16..47 */
    SVECTOR dir;
    /* unused frame slot shared with the sibling functions shl_06:func_800D8A6C (in other stage overlays): the same 56 B frame, registers saved at sp+48/52, unused local area sp+16..47 */
    SVECTOR out;

    hit = func_80037694((u8 *)r, 0x40);
    if ((hit != 0) || (r->f7C != 0)) {
        if (hit == 0x7FFF) { /* matching: the shell template tells a 0x7FFF hit (the record's byte +0xC7 set) from a mask hit, as main's func_80043A8C does; here both arms do the same, and the identical arms are kept apart because merging them into their single common body changes 9 lines and shrinks the function from 352 to 348 bytes */
            func_800D8BE8(r);
            func_8001A050(0x130, &r->pos);
            func_80031930((u8 *)r);
        } else {
            func_800D8BE8(r);
            func_8001A050(0x130, &r->pos);
            func_80031930((u8 *)r);
        }
        return;
    }
    r->f34 = r->f1C;
    *(u32 *)((u8 *)r + 0x38) = r->f20; /* PS1-layout: the words at +0x38 and +0x3C */
    *(u32 *)((u8 *)r + 0x3C) = r->f24; /* PS1-layout */
    r->f40 = r->f28;
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    r->f46 += r->f4E; /* f46 is read back below after this store (the original reloads it): caching it in a local changes 34 lines and grows the function from 352 to 356 bytes */
    r->f1C += (u32)(s32)r->f44 << 8;
    r->f24 += (u32)(s32)r->f48 << 8;
    r->f20 += (u32)(s32)r->f46 << 8;
    x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
    r->pos.x = x;
    *(u16 *)((u8 *)r + 0x90) = x; /* PS1-layout: f90/f94 as halfwords */
    r->pos.z = z;
    *(u16 *)((u8 *)r + 0x94) = z; /* PS1-layout */
    r->pos.y = y;
    *(u16 *)((u8 *)r + 0x92) = y; /* PS1-layout */
    r->f0B++;
    idx = (r->f0B & 7) * 2;
    *(u8 *)((u8 *)r + 0x96) = D_800D8F40[idx]; /* PS1-layout */
    *(u8 *)((u8 *)r + 0x97) = D_800D8F40[idx + 1]; /* PS1-layout */
    func_800D8E48(r);
}

extern s8 D_800B56F4;

void func_800D8BE8(StgRec *obj) {
    StgFx *fx;
    s32 i;

    if (D_800B56F4 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 2;
            fx->f0D = 1;
            fx->f0E = 1;
            fx->f38 = obj->pos;
        }
        for (i = 0; i < 4; i++) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 2;
                fx->f0D = 0;
                fx->f0E = 1;
                fx->f38.x = obj->pos.x + ((rcos((u32)i << 10) * 0x96) >> 12);
                fx->f38.z = obj->pos.z + ((rsin((u32)i << 10) * 0x96) >> 12);
                fx->f38.y = obj->pos.y;
            }
        }
    } else {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 2;
            fx->f0D = 2;
            fx->f0E = 1;
            fx->f38 = obj->pos;
        }
        for (i = 0; i < 8; i++) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 2;
                fx->f0D = 1;
                fx->f0E = 1;
                fx->f38.x = obj->pos.x + ((rcos((u32)i << 9) * 0xFA) >> 12);
                fx->f38.z = obj->pos.z + ((rsin((u32)i << 9) * 0xFA) >> 12);
                fx->f38.y = obj->pos.y;
            }
        }
    }
}

void func_800D8E48(StgRec *obj) {
    s32 a = *(u16 *)&obj->f98;
    s32 t = func_800375D4(D_800B51B0, 1);

    if (obj->f0C != 0) { /* matching: the large func_8003430C call is written in both arms (one call with a conditional flag argument changes 20 listing lines and shrinks the function from 188 to 164 bytes) */
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, a, (u8 *)obj + 0x2C /* PS1-layout */, a, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)obj + 0x14 /* PS1-layout */, a, (u8 *)obj + 0x2C /* PS1-layout */, a, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4 /* PS1-layout */, t | 0x88000000, 0, 0x80);
    }
}
