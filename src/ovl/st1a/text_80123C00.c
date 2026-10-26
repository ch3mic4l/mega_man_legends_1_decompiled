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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80123C00", func_80123F24);

void func_80124024(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_801331A8[arg0->f08])(arg0);
}
