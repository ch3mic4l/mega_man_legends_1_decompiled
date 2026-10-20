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

    ((StgRec *)arg0)->fAD = (u8)((StgRec *)arg0)->fAC;
    temp_s1 = arg0 + 0x308; /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (arg0 is a u8 * parameter) */
    ((StgRec *)arg0)->f15E = 0x4210;
    if (((StgRec *)arg0)->f08 != 0) {
        if (func_8003648C(&arg0[0x328], arg0) != 0) { /* PS1-layout: the address of f328 passed to func_8003648C as a byte pointer */
            ((StgRec *)arg0)->f308 = (u16)(((StgRec *)arg0)->f308 | 1);
        } else {
            ((StgRec *)arg0)->f308 = (u16)(((StgRec *)arg0)->f308 & 0xFFFE);
        }
    }
    PS1_FN(StgFn, D_801155CC[((StgRec *)arg0)->f08])((StgRec *)arg0);
    if (((StgRec *)arg0)->f08 == 0) {
        func_80051B68(arg0, 1, -1, 0x01000000);
    } else {
        func_800341BC(&temp_s1[8] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (arg0 is a u8 * parameter) */, *(s16 *)&temp_s1[0x16] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (arg0 is a u8 * parameter) */, 0, 0x8000, ((StgRec *)arg0)->f01, &temp_s1[0x18] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (arg0 is a u8 * parameter) */, *(s32 *)&temp_s1[0x4] /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (arg0 is a u8 * parameter) */, 0, 0);
    }
    if (((StgRec *)arg0)->fAD == (u8)((StgRec *)arg0)->fAC) {
        func_80032488(arg0);
    }
    *(u32 *)&temp_s1[0x18] = 0; /* PS1-layout: an untyped sub-record at +0x308 reached through a byte pointer (arg0 is a u8 * parameter) */
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113788);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_801138E8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113958);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113A34);

void func_80113AAC(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

s32 func_80113ACC(StgRec *obj) {
    if (func_8001DA58(obj->f0C + 0x400) == 0 && (s8)obj->f0E != -1) {
        return 1;
    }
    if (obj->f0C) { /* matching: the redundant test with identical zero-return arms stays (a single return 0 changes seven listing lines, including nor/sltu generation and register use) */
        return 0;
    } else {
        return 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80113238", func_80113B18);

void func_80113BB0(StgRec *arg0) {
    u32 temp_a2;
    u32 temp_v1;

    temp_v1 = *(u32 *)&arg0->f320; /* vx and vy as one word */
    temp_a2 = temp_v1 & (0x1000000 - 1); /* low 24 bits: the damage amount */
    if ((temp_a2 != 0) && (temp_v1 & 0x38000000)) {
        arg0->fB2 = arg0->f6E;
        arg0->f6E -= temp_a2;
        arg0->f30A = 0xA;
        if (arg0->f6E <= 0) {
            arg0->f08 = 4;
            arg0->f09 = 0;
        }
        arg0->f15E = 0x7FFF;
    }
}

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
        ((ObjHdr *)temp_v0)->flag = 3;
        ((ObjHdr *)temp_v0)->kind = 6;
        temp_v0[3] = 0; /* PS1-layout: pad3 of the pool header (ObjHdr) */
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
