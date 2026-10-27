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

void func_80123C00(StgRec *arg0) {
    StgSubBC *s1 = (StgSubBC *)((u8 *)arg0 + 0xBC); /* PS1-layout */
    StgRec *par;
    StgMove *m;

    switch (arg0->state) {
    case 0:
        arg0->fB4 = 0x808080;
        arg0->f4C = 0x60;
        arg0->state++;
        /* the parent address is read from the sub-record at each use (no shared local): a local par changes the register of the load */
        s1->f4 = func_80030374((s16 *)&PS1_P(StgRec, s1->f34)->pos, (s16 *)&((PL_WORK *)D_800B51B0)->pos) / (arg0->f4C + 0x10);
        func_8001A050(0x1DA, &arg0->pos);
        /* fallthrough */
    case 1:
        m = (StgMove *)arg0;
        func_8002FFC4((s16 *)&arg0->pos, (s32 *)&m->fix, PS1_P(StgRec, s1->f34)->f56, arg0->f4C * 0x10, 0, 0);
        s1->f4--;
        if ((s16)s1->f4 < 0) {
            arg0->state++;
            s1->f4 = 4;
            arg0->fB4 = 0x2E505050;
        }
        return;
    default:
        return;
    case 2:
        m = (StgMove *)arg0;
        func_8002FFC4((s16 *)&arg0->pos, (s32 *)&m->fix, PS1_P(StgRec, s1->f34)->f56, arg0->f4C * 0x10, 0, 0);
        arg0->fB4 += 0xFFEFEFF0;
        s1->f4--;
        if ((s16)s1->f4 < 0) {
            arg0->state++;
            arg0->f00 &= 0xFD;
            par = PS1_P(StgRec, s1->f34);
            par->f0C++;
            func_8001A050(0x1DB, &arg0->pos);
        }
        return;
    case 3:
        if (PS1_P(StgRec, s1->f34)->f0E & 4) {
            arg0->f00 |= 2;
            arg0->state++;
            par = PS1_P(StgRec, s1->f34); /* reloaded: the test above uses the loaded address once and the copy loads it again */
            arg0->pos = *(StgPos *)((u8 *)par + 0x180 + arg0->f0D * 8); /* PS1-layout: f0D is 5, 10, 6 or 11 (func_80119320), and 11 is past f180[10] */
            arg0->f1C = (u32)arg0->f1C << 16;
            arg0->f20 = arg0->f20 << 16;
            arg0->f24 = arg0->f24 << 16;
            s1->f4 = 4;
            s1->f0 |= 0x40;
        }
        return;
    case 4:
        arg0->fB4 += 0x101010;
        par = PS1_P(StgRec, s1->f34);
        arg0->pos = *(StgPos *)((u8 *)par + 0x180 + arg0->f0D * 8); /* PS1-layout: as in state 3 (f0D can be 11) */
        arg0->f1C = (u32)arg0->f1C << 16;
        arg0->f20 = arg0->f20 << 16;
        arg0->f24 = arg0->f24 << 16;
        s1->f4--;
        if ((s16)s1->f4 < 0) {
            arg0->fB4 = 0x808080;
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
