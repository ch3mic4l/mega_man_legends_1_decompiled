#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "stgqueue.h"
#include "ovl/st1a_decls.h"

/* State machine on state; s1 is the sub-record at +0xBC and its f34 is the parent record's
 * address. State 0 sets fB4 = 0x808080 and f4C = 0x60, advances state, sets s1->f4 =
 * func_80030374(parent pos, player pos) / (f4C + 0x10), calls func_8001A050(0x1DA, &pos) and falls
 * into state 1. State 1 calls func_8002FFC4 with the position, the fixed-point words, the parent's
 * f56 and f4C * 0x10, then decrements s1->f4; when (s16)s1->f4 < 0 it advances state, sets s1->f4
 * = 4 and fB4 = 0x2E505050. State 2 does the same func_8002FFC4 call, adds 0xFFEFEFF0 to fB4 and
 * decrements s1->f4; when negative it advances state, clears mask 0x02 of f00, increments the
 * parent's f0C and calls func_8001A050(0x1DB, &pos). State 3 waits for mask 0x04 of the parent's
 * f0E, then sets mask 0x02 of f00, advances state, copies an 8-byte position from the parent at
 * +0x180 + f0D * 8, shifts f1C / f20 / f24 left by 16, sets s1->f4 = 4 and sets mask 0x40 in
 * s1->f0. State 4 adds 0x101010 to fB4, repeats the position copy and shifts, decrements s1->f4
 * and when negative resets fB4 to 0x808080, sets mask 0x10 in the parent's f0F and mask 0x11 in
 * s1->f0. */
void func_80123C00(StgRec *record) {
    StgSubBC *s1 = (StgSubBC *)((u8 *)record + 0xBC); /* PS1-layout */
    StgRec *par;
    StgMove *m;

    switch (record->state) {
    case 0:
        record->fB4 = 0x808080;
        record->f4C = 0x60;
        record->state++;
        /* the parent address is read from the sub-record at each use (no shared local): a local par changes the register of the load */
        s1->f4 = func_80030374((s16 *)&PS1_P(StgRec, s1->f34)->pos, (s16 *)&((PL_WORK *)D_800B51B0)->pos) / (record->f4C + 0x10);
        func_8001A050(0x1DA, &record->pos);
        /* fallthrough */
    case 1:
        m = (StgMove *)record;
        func_8002FFC4((s16 *)&record->pos, (s32 *)&m->fix, PS1_P(StgRec, s1->f34)->f56, record->f4C * 0x10, 0, 0);
        s1->f4--;
        if ((s16)s1->f4 < 0) {
            record->state++;
            s1->f4 = 4;
            record->fB4 = 0x2E505050;
        }
        return;
    default:
        return;
    case 2:
        m = (StgMove *)record;
        func_8002FFC4((s16 *)&record->pos, (s32 *)&m->fix, PS1_P(StgRec, s1->f34)->f56, record->f4C * 0x10, 0, 0);
        record->fB4 += 0xFFEFEFF0;
        s1->f4--;
        if ((s16)s1->f4 < 0) {
            record->state++;
            record->f00 &= 0xFD;
            par = PS1_P(StgRec, s1->f34);
            par->f0C++;
            func_8001A050(0x1DB, &record->pos);
        }
        return;
    case 3:
        if (PS1_P(StgRec, s1->f34)->f0E & 4) {
            record->f00 |= 2;
            record->state++;
            par = PS1_P(StgRec, s1->f34); /* reloaded: the test above uses the loaded address once and the copy loads it again */
            record->pos = *(StgPos *)((u8 *)par + 0x180 + record->f0D * 8); /* PS1-layout: f0D is 5, 10, 6 or 11 (Stg_foe_init_combat_actor), and 11 is past f180[10] */
            record->f1C = (u32)record->f1C << 16;
            record->f20 = record->f20 << 16;
            record->f24 = record->f24 << 16;
            s1->f4 = 4;
            s1->f0 |= 0x40;
        }
        return;
    case 4:
        record->fB4 += 0x101010;
        par = PS1_P(StgRec, s1->f34);
        record->pos = *(StgPos *)((u8 *)par + 0x180 + record->f0D * 8); /* PS1-layout: as in state 3 (f0D can be 11) */
        record->f1C = (u32)record->f1C << 16;
        record->f20 = record->f20 << 16;
        record->f24 = record->f24 << 16;
        s1->f4--;
        if ((s16)s1->f4 < 0) {
            record->fB4 = 0x808080;
            par = PS1_P(StgRec, s1->f34);
            par->f0F |= 0x10;
            s1->f0 |= 0x11;
        }
        return;
    }
}

extern VECTOR D_80133198[];
void func_8002F9C4(u8 *, u8 *);
/* Object step: on the first call (f08 == 0) sets flag bits 1-2, copies the position block to +0xAC, starts the animation 0x31 then 0x35, sets the tint to
 * 0x808080 and advances f08. Every call turns the position into the fixed-point words f1C / f20 / f24 (<< 16), rebuilds the rotation matrix at +0x8C from the
 * angles at +0x54, scales it by D_80133198 and copies the position block to +0xAC again. */
void func_80123F24(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        ((StgRec *)h)->f00 |= 6;
        *(Bytes8 *)((u8 *)h + 0xAC) = *(Bytes8 *)((u8 *)h + 0x14); /* PS1-layout */
        ((StgRec *)h)->f02 = 0x31;
        func_8002F9C4((u8 *)h, (u8 *)&((StgRec *)h)->f03);
        ((StgRec *)h)->f02 = 0x35;
        ((StgRec *)h)->fB4 = 0x808080;
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->f08++;
    }
    ((StgRec *)h)->f1C = (u32)(s32)((StgRec *)h)->pos.x << 16;
    ((StgRec *)h)->f20 = (u32)(s32)((StgRec *)h)->pos.y << 16;
    ((StgRec *)h)->f24 = (u32)(s32)((StgRec *)h)->pos.z << 16;
    RotMatrixYXZ((SVECTOR *)((u8 *)h + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)h + 0x8C) /* PS1-layout */);
    ScaleMatrix((MATRIX *)((u8 *)h + 0x8C), D_80133198); /* PS1-layout */
    *(Bytes8 *)((u8 *)h + 0xAC) = *(Bytes8 *)((u8 *)h + 0x14); /* PS1-layout */
}

/* Runs the state handler of a stage record: calls the function that the table D_801331A8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80124024(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801331A8[obj->f08])(obj);
}
