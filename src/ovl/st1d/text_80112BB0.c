#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "gte.h"
#include "ovl/st1d_decls.h"

/* State machine on the byte f09 (f08 = 1 ends it). State 0: if Sce_flag_test(0x64) is 0, f09 = 1; else if Sce_flag_test(D_801155A0[D_800C1B61[0]])
 * is 0, f09 = 3; else f08 = 1. State 1: when D_800B51C8[0] < D_80115598[D_800C1B61[0]]: func_80053A08(4, 1), func_8001DA8C(0x64), f09 += 1.
 * State 2: f09 += 1 once mask 0x800000 of D_80098A58 is clear. State 3: f09 += 1 once the flag D_801155A0[D_800C1B61[0]] is set.
 * State 4: when mask 0x800000 of D_80098A58 is clear: func_80053A08(4, 3), f09 += 1. State 5: f08 = 1 once that mask is clear. */
void func_80112BB0(StgFx *h) {
    switch (((StgRec *)h)->f09) {
    case 0:
        if (Sce_flag_test(0x64U) == 0) {
            ((StgRec *)h)->f09 = 1U;
            return;
        }
        if (Sce_flag_test(D_801155A0[D_800C1B61[0]]) == 0) {
            ((StgRec *)h)->f09 = 3U;
            return;
        }
        ((StgRec *)h)->f08 = 1;
        return;
    case 1:
        if (D_800B51C8[0] < D_80115598[D_800C1B61[0]]) {
            func_80053A08(4, 1);
            func_8001DA8C(0x64U);
            ((StgRec *)h)->f09 = (((StgRec *)h)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (D_80098A58 & 0x800000) {
            return;
        }
        ((StgRec *)h)->f09 = (((StgRec *)h)->f09 + 1);
        return;
    case 3:
        if (Sce_flag_test(D_801155A0[D_800C1B61[0]]) != 0) {
            ((StgRec *)h)->f09 = (((StgRec *)h)->f09 + 1);
            return;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x800000)) {
            func_80053A08(4, 3);
            ((StgRec *)h)->f09 = (((StgRec *)h)->f09 + 1);
            return;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x800000)) {
            ((StgRec *)h)->f08 = 1;
            return;
        }
        break;
    }
}

/* Step handler (a state machine on the byte f09 of the record, f08 = 1 ends it) of a stage object that waits on scene flags
 * and the pad/button word D_80098A58, with the table D_801155A0 picking a flag by the byte D_800C1B61[0]. State 0: while that
 * flag (Sce_flag_test) is clear go to state 1, else finish. State 1: wait for the flag to be set. State 2: wait until bit
 * 0x08000000 of D_80098A58 clears. State 3: count how many of the three flags in D_801155AC are set, call func_80053A08 with
 * 4 and that count + 3, and when all three are set set scene flag 0x2B (func_8001DA8C) and call func_8001D974; then state 4:
 * wait until bit 0x800000 of D_80098A58 clears and finish. What the flags and the object stand for has not been read, so the
 * function keeps its func_ name. */
void func_80112D3C(StgFx *fx) {
    s8 i; /* the scene flag being tested in state 3; stays a signed byte: the asm truncates the incremented counter with sll 24 / sra 24 (0x80112E44-48), and widening it to s32 changes 33 differing lines and the size, 404 -> 384 B (formlint) */
    s32 found; /* how many of the three flags are set */

    switch (((StgRec *)fx)->f09) {
    case 0:
        if (Sce_flag_test(D_801155A0[D_800C1B61[0]]) == 0) {
            ((StgRec *)fx)->f09 = ((StgRec *)fx)->f09 + 1;
            return;
        }
        ((StgRec *)fx)->f08 = 1;
        return;
    case 1:
        if (Sce_flag_test(D_801155A0[D_800C1B61[0]]) != 0) {
            ((StgRec *)fx)->f09 = ((StgRec *)fx)->f09 + 1;
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            ((StgRec *)fx)->f09 = ((StgRec *)fx)->f09 + 1;
            return;
        }
        break;
    case 3:
        i = 0;
        found = 0;
        for (; i < 3; i++) {
            if (Sce_flag_test(D_801155AC[i]) != 0) {
                found++;
            }
        }
        func_80053A08(4, found + 3);
        if (found == 3) {
            func_8001DA8C(0x2B);
            func_8001D974();
        }
        ((StgRec *)fx)->f09 = ((StgRec *)fx)->f09 + 1;
        return;
    case 4:
        if (!(D_80098A58 & 0x800000)) {
            ((StgRec *)fx)->f08 = 1;
            return;
        }
        break;
    }
}

/* While f09 is 0: when Sce_flag_test(D_801155B8[the byte at D_800C1B61]) is non-zero, calls func_8001D854(0x10) and sets f09 = 1. Once f09 is non-zero: sets f08 = 1 when D_80098788 is 0. */
void func_80112ED0(StgFx *h) {
    if (((StgRec *)h)->f09 == 0) {
        if (Sce_flag_test(D_801155B8[*(s8 *)&D_800C1B61]) != 0) {
            func_8001D854(0x10);
            ((StgRec *)h)->f09 = (((StgRec *)h)->f09 + 1);
        }
    } else if (D_80098788 == 0) {
        ((StgRec *)h)->f08 = 1;
    }
}

/* Walks i from 0x1F down to 0 calling func_800317AC(i) until it returns a record; sets that record's flag = 1 and kind = 0 and stops. Then calls func_800319F4(arg0). */
void func_80112F64(ObjHdr *arg0) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            ((ObjHdr *)p)->flag = 1;
            ((ObjHdr *)p)->kind = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4((u8 *)arg0);
}

extern u32 D_801155C4[];

/* Per-frame step of a stage object (an outer ObjCall handler; the kind of object is not shown by the code): saves the previous
 * position, fixed-point position and rotation (pos2, fix2, rot2), runs the state handler D_801155C4[f03] and calls
 * func_8002C8CC with 0xC and 0x200 when f00 bit 1 is set. */
void func_80112FD0(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;

    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    PS1_FN(StgFn, D_801155C4[obj->f03])(obj);
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0xC, 0x200, 0);
    }
}

/* Init: f54 = 0, f58 = 0, f64 = 0x40, f00 |= 6, func_8002F9C4(rec, 0), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210. pos.y = func_80048E6C(rec) and f20 = that value << 16. f78 = the address of D_801155EC and f10 = the address of D_801155E0. f44 = 0xA; f46, f48, f74, f308 and f30A = 0. Sets up the group at +0x310: the halfwords at +0x318 and +0x31A = -0x30 and -0x48, f31E = 0x48, f31C = 0, the word at +0x30C = 0x08880000; calls func_80036478(the address of f328, 0, -0x60); stores func_80113C18(&sp18, f56, the halfword at +0x318, the halfword at +0x31A, f31C) over the point at +0x310, then adds pos.x, pos.y and pos.z to its three halfwords. Last: f09 = 0 and f6E, fB0 and fB2 = byte 8 of the record at the address D_80098844[f02]. */
#ifdef NON_MATCHING
void func_8011309C(StgRec *arg0) {
    StgPos sp18;
    s32 h;
    s32 t;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x40;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    arg0->f15E = 0x4210;
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = (u32)h << 0x10;
    arg0->f78 = (s32)PS1_A(D_801155EC);
    arg0->f10 = (s32)PS1_A(D_801155E0);
    arg0->f44 = 0xA;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f74 = 0;
    arg0->f308 = 0;
    *(StgPos *)((u8 *)arg0 + 0x310) = arg0->pos; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x318) = -0x30; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x31A) = -0x48; /* PS1-layout */
    arg0->f31E = 0x48;
    arg0->f31C = 0;
    *(u32 *)((u8 *)arg0 + 0x30C) = 0x08880000; /* PS1-layout: a word over f30C and f30E */
    arg0->f30A = 0;
    func_80036478((u8 *)arg0 + 0x328, 0, -0x60); /* PS1-layout: the address of f328 passed to func_80036478 as a byte pointer */
    func_80113C18(&sp18, arg0->f56, *(s16 *)((u8 *)arg0 + 0x318) /* PS1-layout: the halfword at the start of f318 */, *(s16 *)((u8 *)arg0 + 0x31A) /* PS1-layout: the upper halfword of f318 */, (s16)arg0->f31C);
    *(StgPos *)((u8 *)arg0 + 0x310) = sp18; /* PS1-layout */
    arg0->f310 += (u16)arg0->pos.x;
    arg0->f312 += (u16)arg0->pos.y;
    *(u16 *)((u8 *)arg0 + 0x314) += (u16)arg0->pos.z; /* PS1-layout */
    t = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8];
    arg0->f09 = 0;
    arg0->f6E = t;
    arg0->fB0 = t;
    arg0->fB2 = t;
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_80112BB0", func_8011309C);
#endif
