#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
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
#include "actorhelpers.h"
#include "ovl/st06_decls.h"
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_8011FE3C);

void func_80120248(StgRec *r) {
    u8 *sub;
    s32 v;

    sub = (u8 *)r + 0xCC /* PS1-layout */;
    if (r->f44 != 0x140) {
        r->f44 = r->f44 + (u16)r->f4C;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    func_8002FFC4((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f56 + 0x800, r->f44, 0, 0);
    func_80120368((StgMove *)r);
    v = func_800302E4((u8 *)&r->pos, D_8012B88C + sub[0x20] * 8); /* PS1-layout: record +0xEC: the byte at the start of fEC */
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = func_800302E4((u8 *)&r->pos, D_8012B88C + sub[0x20] * 8 - 8); /* PS1-layout: record +0xEC: the byte at the start of fEC */
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C; /* PS1-layout: record +0xED: a byte inside fEC */
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->f44 = 0;
    }
}

void func_80120368(StgMove *arg0) {
    s32 temp_v0;

    void func_8001A050(s16 id, StgPos *pos);

    temp_v0 = func_80049C24((u8 *)arg0);
    if (temp_v0 != 0) {
        func_80037BB4(PS1_A(arg0)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        func_80037738(temp_v0, 0x8000);
        func_8001DA8C(0x30U);
        func_8001DA8C(0x31CU);
        func_8001A050(0x17F, &arg0->pos);
    }
}

void func_801203D4(StgRec *arg0) {
    if (PS1_P(ObjHdr, (u32)arg0->fCC)->kind != 0x33) {
        *((u8 *)arg0 + 0xEE) &= 0xFE; /* PS1-layout */
    }
    if (PS1_P(ObjHdr, (u32)arg0->fD0)->kind != 0x33) {
        *((u8 *)arg0 + 0xEE) &= 0xFD; /* PS1-layout */
    }
    if (PS1_P(ObjHdr, (u32)arg0->fD4)->kind != 0x33) {
        *((u8 *)arg0 + 0xEE) &= 0xFB; /* PS1-layout */
    }
    if (PS1_P(ObjHdr, *(u32 *)((u8 *)arg0 + 0xD8))->kind != 0x33) { /* PS1-layout: the word at 0xD8 (fD8) as u32 */
        *((u8 *)arg0 + 0xEE) &= 0xF7; /* PS1-layout */
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_8012047C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801205C4);

/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, func_80063BC8 is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (Game_stage[0] == 0x1B) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if (((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                    func_80063BC8((s32)PS1_A(D_800B51B0), 0, 0, 0xD2);
                    obj->state = 1;
                }
            }
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                flags_lo = D_80098A58 & 0xFF;
                if (flags_lo == 0) {
                    D_800C1B91 = 1;
                    obj->state = 0;
                    return;
                }
                if (flags_lo == 1) {
                    obj->state = 0;
                    return;
                }
            }
        }
    } else if (D_800B5334 == PS1_A(obj)) {
        D_800B5334 = 0;
        if ((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

void func_801207D4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 temp_a0 = arg0->state;
    s32 temp_v1 = temp_a0 & 0xFF;

    switch (temp_v1) {
    case 0:
        arg0->state = (u8)(temp_a0 + 1);
        *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
        *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(arg0)) {
            func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, arg0->f0C);
            arg0->state = arg0->state + 1;
        }
        return;
    case 2:
        if (D_800987B0 == 0) {
            arg0->state = 1;
        }
        break;
    }
}

void func_80120890(u8 *arg0) {
    func_800318D8(arg0);
}

void func_801208B0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012B910[arg0->f08])(arg0);
}

void func_801208EC(StgRec *arg0) {
    MATRIX sp10;

    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f8C = 0x200;
    arg0->f94 = 0x200;
    arg0->f9C = 0x200; /* matching: the full word is stored first, then its low half is overwritten with 0x400 below; one final-value store changes nine lines and the size */
    arg0->f90 = 0;
    arg0->f98 = 0;
    *(s16 *)&arg0->f9C = 0x400; /* PS1-layout: a halfword over the low half of f9C */
    arg0->f08 = arg0->f08 + 1;
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), &sp10); /* PS1-layout: an SVECTOR at +0x54 */
    MulMatrix2(&sp10, (MATRIX *)((u8 *)arg0 + 0x8C)); /* PS1-layout: a MATRIX at +0x8C */
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120968);

void func_80120A0C(u8 *arg0) {
    func_800318D8(arg0);
}

void func_80120A2C(StgFx *arg0, s16 arg1) {
    VECTOR scale;
    MATRIX *temp_s0;

    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s0); /* PS1-layout: an SVECTOR at +0x54 and a MATRIX at +0x8C passed to RotMatrixYXZ */
    scale.vx = arg1;
    scale.vy = arg1;
    scale.vz = arg1;
    ScaleMatrix(temp_s0, &scale);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120AAC);

void func_80120C9C(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgVoidFn, D_8012B92C[((StgRec *)h)->f03])();
    } else {
        PS1_FN(StgVoidFn, D_8012B93C[((StgRec *)h)->f03])();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120D08);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120E00);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120F3C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80121060);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801211A0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801212C8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80121378);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801214A4);

void func_80121560(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgVoidFn, D_8012B94C[((StgRec *)h)->f03])();
    } else {
        PS1_FN(StgVoidFn, D_8012B950[((StgRec *)h)->f03])();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801215CC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801216D8);
