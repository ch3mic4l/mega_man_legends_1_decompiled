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
void func_8001D648(u32);
void func_8011FABC(StgRec *);
extern u8 D_8012B87C[];

void func_8011FE3C(StgRec *r) {
    u8 *sub;
    u8 st; /* matching form: u8 like the original's byte state; an s32 local changes 35 listing lines and shrinks the function from 1036 to 1032 bytes */

    sub = (u8 *)r + 0xCC /* PS1-layout */;
    switch (*((u8 *)r + 0xEC) /* PS1-layout: the byte at the start of fEC */) {
    case 2:
        st = r->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                func_80053A08(0, 0x17);
                r->f44 = 0;
                r->state = r->state + 1;
            }
        } else if (st == 1) {
            if (!(sub[0x22] & 1) && !(D_80098A58 & 0x08000000)) /* PS1-layout */ {
                r->state = st + 1;
                func_8001D648(0x140006);
            }
        } else if (st == 2) {
            func_80053A08(0, 0x16);
            r->state = r->state + 1;
        } else if (st == 3) {
            if (!(D_80098A58 & 0x08000000)) {
                r->f09 = 0;
                func_8001A050(0x17C, &r->pos);
                r->f44 = 0;
                func_8011FABC(r);
                r->state = 0;
            }
        }
        break;
    case 5:
        /* cases 5 and 7 share their body (the original jumps from case 5 into it); the gotos keep that layout, an inline copy per case does not match */
        if (!(sub[0x22] & 2)) /* PS1-layout */ {
            goto advance_state;
        }
        goto latch_wait;
    case 7:
        if (sub[0x22] & 4) /* PS1-layout */ {
            goto latch_wait;
        }
advance_state:
        r->state = r->state + 1;
        goto settle;
latch_wait:
        if (sub[0x23] == 0) /* PS1-layout */ {
            func_8001A050(0x17D, &r->pos);
            sub[0x23] = 1; /* PS1-layout */
        }
        r->f44 = 0;
settle:
        if (r->state != 0) {
            r->f09 = 0;
            if (r->f44 == 0) {
                func_8001A050(0x17C, &r->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            func_8011FABC(r);
            r->state = 0;
        }
        break;
    case 10:
        /* the body of case 7 again, but ending in a call: kept as its own copy (the tail differs) */
        if (!(sub[0x22] & 8)) /* PS1-layout */ {
            r->state = r->state + 1;
        } else {
            if (sub[0x23] == 0) /* PS1-layout */ {
                func_8001A050(0x17D, &r->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            r->f44 = 0;
        }
        if (r->state != 0) {
            r->f09 = 0;
            if (r->f44 == 0) {
                func_8001A050(0x17C, &r->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            func_8011FABC(r);
            r->state = 0; /* stored before the call: it fills the call's delay slot, the argument setup stays ahead of it */
            func_8001D648(0x140009);
        }
        break;
    case 12:
        if (r->state == 0) {
            if (sub[0x23] == 0) /* PS1-layout */ {
                func_8001A050(0x17D, &r->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            if (!(D_80098A58 & 0x08000000)) {
                r->state = r->state + 1;
                func_80053A08(0, 0x18);
                {
                    s32 v = func_800302E4(D_8012B87C + sub[0x20] /* PS1-layout */ * 8, D_8012B87C + sub[0x20] /* PS1-layout */ * 8 + 0x10);
                    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
                    *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
                }
                r->f44 = 0;
            }
        } else if (r->state == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                r->f09 = 4;
                func_8001A050(0x17B, &r->pos);
                r->state = r->state + 1;
            }
        } else {
            if (*(s8 *)(sub + 0x21) /* PS1-layout */ != 0) {
                *(s8 *)(sub + 0x21) /* PS1-layout */ = *(s8 *)(sub + 0x21) /* PS1-layout */ - 1;
            } else {
                r->f09 = 1;
                r->f4C = 0xF;
                func_8001A050(0x17E, &r->pos);
                r->state = 0;
            }
        }
        break;
    case 13:
        if (r->f44 > 0) {
            func_8002FEA4((u8 *)r, r->f44, 0, 0);
            r->f44 = (u16)r->f44 - (u16)r->f4C;
        } else {
            r->f03 = 1;
            r->f44 = 0;
            r->f08 = 0;
            r->f09 = 0;
            r->state = 0;
            *D_800C1B89 = 0xC;
            *D_800C1B8A = 0;
        }
        break;
    default:
        r->f09 = 0;
        func_8011FABC(r);
        break;
    }
}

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

    s32 func_8001A050(s32 id, StgPos *pos);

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

extern u32 D_8012B874[];

void func_8012047C(StgRec *arg0) {
    VECTOR scale;
    MATRIX *temp_s0;
    u32 temp_a1;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    /* matching form: the four words of fix (and f28) are loaded into locals before any of the four stores, as the original does; a direct copy interleaves the loads and stores */
    fx = ((StgMove *)arg0)->fix.x;
    fy = ((StgMove *)arg0)->fix.y;
    fz = ((StgMove *)arg0)->fix.z;
    temp_a1 = arg0->f28;
    ((StgMove *)arg0)->fix2.x = fx;
    ((StgMove *)arg0)->fix2.y = fy;
    ((StgMove *)arg0)->fix2.z = fz;
    arg0->f40 = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54); /* PS1-layout */
    PS1_FN(StgFn, D_8012B874[arg0->f08])(arg0);
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s0); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s0, &scale);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    if (arg0->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x20000008U);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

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

void func_80120968(StgRec *arg0) {
    MATRIX sp10;
    StgRec *parent;
    StgSaved06 *saved;
    u32 flags;

    parent = PS1_P(StgRec, arg0->fB8);
    flags = parent->f2C8.f14;
    saved = &parent->f2C8; /* matching form: the original keeps parent + 0x2C8 in a register; indexing parent->f2C8.f10 directly changes 5 lines (lw 0x2d8 off the parent) */
    if ((flags >> 1) == arg0->f03) {
        if (flags & 1) {
            arg0->f8C = 0x200;
            arg0->f90 = 0;
            arg0->f94 = 0x200;
            arg0->f98 = 0;
            arg0->f9C = 0x200;
            RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), &sp10); /* PS1-layout: an SVECTOR at +0x54 */
            MulMatrix2(&sp10, (MATRIX *)((u8 *)arg0 + 0x8C)); /* PS1-layout: a MATRIX at +0x8C */
        }
    }
    if (!(saved->f10 & (1 << arg0->f03))) {
        func_800318D8((u8 *)arg0);
    }
}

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

extern s16 D_8012B91C[];
extern s16 D_8012B91E[];

void func_80120AAC(ObjHdr *h) {
    StgRec *r = (StgRec *)h;

    switch (r->f08) {
    case 0:
        r->f0C = 0;
        r->f0D = 0;
        *(u32 *)((u8 *)r + 0x64) = 0; /* PS1-layout: a word over f64/f66 */
        r->f54 = 0;
        r->f58 = 0;
        *(u32 *)((u8 *)r + 0x64) = 0; /* PS1-layout: a word over f64/f66, stored twice as the original does */
        r->f70 = 0;
        *(u32 *)((u8 *)r + 0x74) = 0; /* PS1-layout */
        r->fB4 = 0x808080;
        r->f00 |= 6;
        func_80120A2C((StgFx *)r, 0x200);
        r->f02 = 4;
        r->f03 = 8;
        func_8002F9C4((u8 *)r, (u8 *)r + 3); /* PS1-layout: the byte pair at 0x03 */
        r->f02 = 0x29;
        r->f08 = r->f08 + 1;
        return;
    case 1:
        if (r->f0D == 0) {
            s32 dir = r->f56;
            if (dir == 0x800) {
                if (r->pos.z >= D_8012B91C[r->f0C * 2]) {
                    r->f0D = 8;
                }
            } else if (dir == 0x400) {
                if (D_8012B91C[r->f0C * 2] >= r->pos.x) {
                    r->f0D = 8;
                }
            }
            if (r->f0D == 8) {
                if (D_8012B91E[r->f0C * 2] == 0) {
                    func_800318D8((u8 *)r);
                    return;
                }
                r->f0C = r->f0C + 1;
            }
        } else {
            s32 prev = r->f0C - 1;
            r->f56 += D_8012B91E[prev * 2];
            r->f0D--;
        }
        func_8002FEA4((u8 *)r, r->f44, 0, 0);
        r->pos.y = func_80048E6C((u8 *)r);
        r->f20 = (u32)r->pos.y << 16;
        func_80120A2C((StgFx *)r, 0x200);
        return;
    }
}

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
