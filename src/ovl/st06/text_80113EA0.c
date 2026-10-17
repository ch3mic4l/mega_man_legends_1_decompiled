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
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80113EA0", func_80113EA0);

void func_801140DC(u8 *arg0) {
    func_80031824(arg0);
}

void func_801140FC(ObjHdr *obj) {
    s32 fx, fy, fz;
    s32 temp_a1;
    u8 temp_v0;

    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos; /* PS1-layout */
    fx = ((StgMove *)((StgRec *)obj))->fix.x;
    fy = ((StgMove *)((StgRec *)obj))->fix.y;
    fz = ((StgMove *)((StgRec *)obj))->fix.z;
    temp_a1 = ((StgMove *)((StgRec *)obj))->fix.w;
    ((StgMove *)((StgRec *)obj))->fix2.x = fx;
    ((StgMove *)((StgRec *)obj))->fix2.y = fy;
    ((StgMove *)((StgRec *)obj))->fix2.z = fz;
    ((StgMove *)((StgRec *)obj))->fix2.w = temp_a1;
    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot; /* PS1-layout */
    PS1_FN(StgFn3, D_80125464[((StgRec *)obj)->f08])(((StgRec *)obj), temp_a1);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)obj), 0x30, 0x200, 0);
    }
    temp_v0 = ((StgRec *)obj)->state;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)obj));
        return;
    }
    ((StgRec *)obj)->state = (u8)(temp_v0 + 1);
}

void func_801141EC(StgRec *arg0, s32 arg1) {
    s16 h;
    s32 pad[4]; /* unused: 16 bytes of locals in the original (frame 0x28) */

    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = h * 0x10000;
    arg0->f78 = PS1_A(D_80125470);
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f10 = 0;
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(s32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    arg0->f08 = 1;
    arg0->f09 = 0;
    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
    func_800322A8((u8 *)arg0, 2, 0);
}
