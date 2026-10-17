#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "ovl/st1d_decls.h"
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113238);

/* PS1-layout: the sub-record at +0x308 supplies the halfword at +0x16 and the word at +0x4 to a call and takes a zero word at
 * +0x18; the handler D_801155CC[byte +0x8] runs on the record, and the halfword at +0x308 is set or cleared by bit 0. */
void func_80113670(u8 *arg0) {
    u8 *temp_s1;

    arg0[0xAD] = arg0[0xAC]; /* PS1-layout */
    temp_s1 = arg0 + 0x308; /* PS1-layout */
    *(u16 *)&arg0[0x15E] = 0x4210; /* PS1-layout */
    if (arg0[0x8] != 0) { /* PS1-layout */
        if (func_8003648C(&arg0[0x328], arg0) != 0) { /* PS1-layout */
            *(u16 *)&arg0[0x308] = (u16)(*(u16 *)&arg0[0x308] | 1); /* PS1-layout */
        } else {
            *(u16 *)&arg0[0x308] = (u16)(*(u16 *)&arg0[0x308] & 0xFFFE); /* PS1-layout */
        }
    }
    PS1_FN(StgFn, D_801155CC[arg0[0x8]])((StgRec *)arg0); /* PS1-layout */
    if (arg0[0x8] == 0) { /* PS1-layout */
        func_80051B68(arg0, 1, -1, 0x01000000);
    } else {
        func_800341BC(&temp_s1[8] /* PS1-layout */, *(s16 *)&temp_s1[0x16] /* PS1-layout */, 0, 0x8000, arg0[0x1] /* PS1-layout */, &temp_s1[0x18] /* PS1-layout */, *(s32 *)&temp_s1[0x4] /* PS1-layout */, 0, 0);
    }
    if (arg0[0xAD] == arg0[0xAC]) { /* PS1-layout */
        func_80032488(arg0);
    }
    *(u32 *)&temp_s1[0x18] = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113788);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_801138E8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113958);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113A34);

void func_80113AAC(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113ACC);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113B18);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113BB0);

void *func_80113C18(void *arg0, s32 arg1, s16 arg2, s16 arg3, s32 arg4) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 var_s2;
    s16 var_s1;
    s32 var_a0;

    var_a0 = arg1;
    var_s2 = arg2;
    var_s1 = arg4;
    if (arg2 < 0) {
        var_s2 = -arg2;
        var_s1 = -arg4;
        var_a0 += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(var_a0, (MATRIX *)mtx);
    in.x = var_s1;
    in.y = arg3;
    in.z = -var_s2;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)arg0 = out;
    return arg0;
}

s32 func_80113CF8(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *r;
    StgMove *m;
    u16 f56;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        m = (StgMove *)temp_v0;
        r = (StgMove *)arg0;
        temp_v0[0] = 3; /* PS1-layout */
        temp_v0[2] = 6; /* PS1-layout */
        temp_v0[3] = 0; /* PS1-layout */
        func_8002FEA4((u8 *)arg0, 0x6E, 0, 0);
        r->pos.y -= 0x3C;
        m->pos = r->pos;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        f56 = (u16)arg0->f56;
        *(u32 *)(temp_v0 + 0x9C) = 0x20; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xA0) = 0x10; /* PS1-layout */
        *(u16 *)(temp_v0 + 0x64) = f56; /* PS1-layout */
        r->pos = r->pos2;
        r->fix = r->fix2;
        func_8001A050(0xB2, &r->pos);
    }
    return temp_v0 != NULL;
}
