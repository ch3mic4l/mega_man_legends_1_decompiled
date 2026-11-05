#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "scene.h"
#include "plwork.h"
#include "stgmove.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "psyq/libc.h"
s32 func_8002D404(u32, s32, s32, u32);
void func_8002D320(u32, u32, s32);
void func_80102C50(StgRec *);
void func_8010299C(StgRec *);
void func_8010291C(StgFx *);
void func_801022C0(StgRec *);
void func_80031824(u8 *arg0);
extern s32 D_800989FC;
void func_80100270(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_801036BC[];
extern u8 D_800989F8[];
void func_80100280(void);
void func_8001DDE4(s32 arg0);
void Stg_begin_transition_31(StgRec *arg0);
void func_80100320(StgRec *arg0);
void Stg_begin_transition_32(StgRec *arg0);
extern s16 D_800C3560, D_800C3562, D_800C3564, D_800C356A;
extern s8 D_800C356C, D_800C356D;
extern u8 D_800C3570, D_800C3571;
void Stg_request_10(s8 arg0);
void func_80100668(StgStepHdl *arg0);
void func_80100970(s8 arg0);
void func_80100A74(StgStepHdl *arg0);
void func_80100C44(StgStepHdl *arg0);
void func_80100F60(StgRec *arg0);
void func_80017C30(u32 arg0);

#define HALF_0E(o) (*(u16 *)((u8 *)(o) + 0xE)) /* PS1-layout: the halfword over f0E and f0F */
#define HALF_0E_S(o) (*(s16 *)((u8 *)(o) + 0xE)) /* PS1-layout: the same, signed (the negative constants are s16 stores) */
/* Step machine of a stage object (state in f0A): it drives the halfword over f0E / f0F (PS1-layout, read and written as a halfword) through a sequence of ramps.
 * 0 sinks it to -0x31F, 1 raises it back to -0x30C, 2 sets it to -0x44C, 3 sinks it to -0x12BF and calls func_80017C30(0xB), 4 sinks it to -0x176F and
 * ends in state 7, 5 resets it to -0x4E2 and the position to x 0x3E8, z 0xAF0, 6 moves z down to -0x12B. State 7 is an explicit empty case in the original
 * (its jump table entry is the end of the function, not the default). The negative constants stored in it are s16 stores (a u16 store folds to the positive constant). */
void func_80100F68(StgRec *obj) {
    switch (obj->state) {
    case 0:
        HALF_0E(obj) -= 1;
        if ((s16)HALF_0E(obj) < -0x31F) {
            obj->state += 1;
        }
        break;
    case 1:
        HALF_0E(obj) += 1;
        if ((s16)HALF_0E(obj) >= -0x30C) {
            obj->state -= 1;
        }
        break;
    case 2:
        HALF_0E_S(obj) = -0x44C;
        obj->state += 1;
        break;
    case 3:
        HALF_0E(obj) -= 6;
        if ((s16)HALF_0E(obj) < -0x12BF) {
            func_80017C30(0xB);
            obj->state += 1;
        }
        break;
    case 4:
        HALF_0E(obj) -= 6;
        if ((s16)HALF_0E(obj) < -0x176F) {
            obj->state = 7;
        }
        break;
    case 5:
        HALF_0E_S(obj) = -0x4E2;
        obj->pos.x = 0x3E8;
        obj->pos.z = 0xAF0;
        obj->state += 1;
        break;
    case 6:
        obj->pos.z -= 8;
        if (obj->pos.z < -0x12B) {
            obj->state += 1;
        }
        break;
    case 7:
        break;
    }
}
#undef HALF_0E
#undef HALF_0E_S

/* Empty: the body does nothing. */
void func_801010CC(StgRec *r) {}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);

extern u32 D_80103B04[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): state 0 sets f00 bit 2, calls func_8002F9C4,
 * sets f158 to 0x02000200, the f15C word to 0x200, f78 and f10 to 0 and f15E to 0x4210 and goes to state 1; state 1 waits;
 * state 2 copies the halfword at +0xE to the y position and runs D_80103B04[f09]. Every frame ends with func_800322A8 (0, 0). */
#ifdef NON_MATCHING
void func_801010D4(ObjHdr *obj) {
    switch (((StgRec *)obj)->f08) {
    case 0:
        ((StgRec *)obj)->f00 |= 2;
        func_8002F9C4((u8 *)obj, NULL);
        ((StgRec *)obj)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: word store over f15C/f15E (f15E is set below); the original writes a word */
        ((StgRec *)obj)->f78 = 0;
        ((StgRec *)obj)->f10 = 0;
        ((StgRec *)obj)->f15E = 0x4210;
        ((StgRec *)obj)->f08 = ((StgRec *)obj)->f08 + 1;
        break;
    case 1:
        break;
    case 2:
        ((StgRec *)obj)->pos.y = *(u16 *)((u8 *)obj + 0xE); /* PS1-layout: the halfword over f0E and f0F */
        PS1_FN(StgFn, D_80103B04[((StgRec *)obj)->f09])((StgRec *)obj);
        break;
    default:
        break;
    }
    func_800322A8((u8 *)obj, 0, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text_80100F68", func_801010D4);
#endif

void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);

/* When state is 0: func_800322A8(rec, 1, 0) and state += 1. Then always func_80033A28(rec) and
 * func_8003346C(rec). */
void func_801011B4(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 1, 0);
        r->state = (u8) (r->state + 1);
    }
    func_80033A28((u8 *)r);
    func_8003346C((u8 *)r);
}

/* When state is 0: func_800322A8(rec, 1, 0) and state += 1. Then always func_80032488(rec). */
/* Proposed Stg_step_animation_1: selects animation 1 on state entry and ticks it through func_80032488
 * each frame. Other overlay copies defer the family rename.
 */
void func_80101210(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 1, 0);
        r->state = (u8) (r->state + 1);
    }
    func_80032488(r);
}

extern u32 D_80103BAC[];

/* Calls the function at D_80103BAC[f09] with rec. */
/* Proposed Stg_dispatch_vertex_A_phase: calls the handler at the record f09 index of the local phase
 * table. Other overlay copies defer the family rename.
 */
void func_80101264(StgRec *r) {
    PS1_FN(StgFn, D_80103BAC[r->f09])(r);
}
extern u8 D_800C4C52;

void func_801014A4(void *arg0, StgInitA *arg1, s32 arg2);
void func_801014CC(void *arg0, StgInitB *arg1, s32 arg2);
void func_801014F4(u8 *rec, void *cur);
extern u8 D_800C4C50;
extern u8 D_800C4C51;
/* Per frame: copies pos, fix, rot into pos2, fix2, rot2 and fAC into fAD. First call (f08 == 0):
 * func_8002F9C4(h, NULL), sets f158, the word at +0x15C, f15E, f78 = 0, fAC = 0, fAD = 0xFF,
 * clears the halfwords f00/f02 of the sub-record at +0x4E0, loads its two script pointers with
 * func_801014A4 and func_801014CC (entry 0), f08++. Then func_80101264(h). When D_800C4C50 == 1:
 * with D_800C4C51 == 0 and sub f00 == 0xA, func_801014CC(entry 1 if D_800C4C52 == 0, else 3) then
 * func_801014A4(entry 1); with D_800C4C51 == 1, sub f00 == 0x32 gives func_801014CC(entry 0) and
 * f00 == 0x3C gives func_801014A4(entry 1); other D_800C4C51 values skip those. Then
 * func_801014F4(h, sub) and sub f00 += 1 (halfword), in every case. */
#ifdef NON_MATCHING
void func_801012A0(ObjHdr *h) {
    StgMove *m = (StgMove *)h;
    StgInitA *sub = (StgInitA *)((u8 *)h + 0x4E0); /* PS1-layout */

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    ((StgRec *)h)->fAD = ((StgRec *)h)->fAC;
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, NULL);
        ((StgRec *)h)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)h + 0x15C) = 0x200; /* PS1-layout: word over f15C/f15E */
        ((StgRec *)h)->f15E = 0x4210;
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->fAC = 0;
        ((StgRec *)h)->fAD = 0xFF;
        sub->f02 = 0;
        sub->f00 = 0;
        func_801014A4(h, sub, 0);
        func_801014CC(h, (StgInitB *)sub, 0);
        ((StgRec *)h)->f08++;
    }
    func_80101264((StgRec *)h);
    if (D_800C4C50 == 1) {
        if (D_800C4C51 != 0) {
            if (D_800C4C51 == D_800C4C50) {
                goto step_switch; /* the original lays the step switch out after the 0xA arm and jumps to it (nested ifs / a switch in the arm put it first) */
            }
        } else if (sub->f00 == 0xA) {
            if (D_800C4C52 == 0) {
                func_801014CC(h, (StgInitB *)sub, 1);
            } else {
                func_801014CC(h, (StgInitB *)sub, 3);
            }
            goto init_second; /* the 0xA arm joins the 0x3C step */
        }
        goto run_script; /* neither arm: skip the steps (see above) */
step_switch:
        switch (sub->f00) {
        case 0x32:
            func_801014CC(h, (StgInitB *)sub, 0);
            break;
        case 0x3C:
init_second: /* shared with the 0xA arm, which jumps here */
            func_801014A4(h, sub, 1);
            break;
        }
run_script:
        func_801014F4((u8 *)h, sub);
        sub->f00 = (u16)sub->f00 + 1; /* the increment reads the counter as unsigned (lhu) where the compares read it signed (lh) */
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text_80100F68", func_801012A0);
#endif

extern u32 D_80103B8C[];
/* Sets the bytes fE and fC to 0, fD to -1 and the word f04 to D_80103B8C[idx]. */
/* Proposed Stg_select_vertex_A_first_script: selects the first vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
void func_801014A4(void *unused, StgInitA *init, s32 idx) {
    init->fE = 0;
    init->fC = 0;
    init->fD = -1;
    init->f04 = D_80103B8C[idx];
}

extern u32 D_80103B9C[];
/* Sets the bytes f11 and fF to 0, f10 to -1 and the word f08 to D_80103B9C[idx]. */
/* Proposed Stg_select_vertex_A_second_script: selects the second vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
void func_801014CC(void *unused, StgInitB *init, s32 idx) {
    init->f11 = 0;
    init->fF = 0;
    init->f10 = -1;
    init->f08 = D_80103B9C[idx];
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
/* Two vertex-animation byte-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04 */
    u32 f08;        /* 0x08 */
    u8 fC;          /* 0x0C */
    s8 fD;          /* 0x0D */
    s8 fE;          /* 0x0E */
    u8 fF;          /* 0x0F */
    s8 f10;         /* 0x10 */
    s8 f11;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);
/* Steps two byte-script cursors of the record (script word f04 with index fE, shown byte fC, last
 * byte fD; script word f08 with index f11, shown byte fF, last byte f10). For each: the byte after
 * the index is 0x7E (index stays), 0x7F (index reset to 0) or other (index += 1); the byte at the
 * index is stored as the shown byte and, when it differs (as s8) from the last byte,
 * func_8002D320(rec f88, 0x110010 for the first cursor or 0x130012 for the second,
 * func_8002D404(byte, 0x33, 0x37, 5)) is called; the last byte is then set to the shown byte. */
/* Proposed Stg_step_vertex_A_scripts: steps two byte scripts with hold 0x7E and loop 0x7F controls,
 * updating vertex pairs 0x110010/0x130012 on a value change. Other overlay copies defer the family
 * rename.
 */
void func_801014F4(u8 *rec, void *cur) {
    StgRec *r = (StgRec *)rec;
    StgScriptCur *sc = (StgScriptCur *)cur;
    s8 idx; /* NEEDED: widening to s32 changes 16 listing lines. */
    s8 idx2; /* NEEDED: s32 changes 18 lines, 328 -> 320 B. */

    idx = sc->fE;
    /* NEEDED: caching sc->f04 changes 8 lines, 328 -> 324 B. */
    if (PS1_P(s8, sc->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, sc->f04)[idx + 1] == 0x7F) {
            sc->fE = 0;
        } else {
            sc->fE = idx + 1;
        }
    }
    sc->fC = PS1_P(u8, sc->f04)[sc->fE];
    if ((s8)sc->fC != sc->fD) {
        func_8002D320(r->f88, 0x110010, func_8002D404((s8)sc->fC, 0x33, 0x37, 5));
    }
    sc->fD = sc->fC;
    idx2 = sc->f11;
    /* NEEDED: caching sc->f08 changes 7 lines, 328 -> 324 B. */
    if (PS1_P(s8, sc->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, sc->f08)[idx2 + 1] == 0x7F) {
            sc->f11 = 0;
        } else {
            sc->f11 = idx2 + 1;
        }
    }
    sc->fF = PS1_P(u8, sc->f08)[sc->f11];
    if ((s8)sc->fF != sc->f10) {
        func_8002D320(r->f88, 0x130012, func_8002D404((s8)sc->fF, 0x33, 0x37, 5));
    }
    sc->f10 = sc->fF;
}

void func_801016B0(u8 *h);

/* Reads f08 + 1 first, sets f158, the word at +0x15C and f15E, clears f58, f54, f56 and f78, ORs 3
 * into f00, stores f08 = f08 + 1, calls func_801016B0(h), then sets f58 = 0xB4. */
#ifdef NON_MATCHING
void func_8010163C(u8 *h) {
    StgRec *r = (StgRec *)h;
    u8 next = r->f08 + 1; /* read first, as the original does; incrementing in place at the end schedules the load later */
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: word over f15C/f15E; matching: the word store then the overlapping f15E store; combining them into the final value changes the code */
    r->f15E = 0x4210;
    r->f58 = 0;
    r->f54 = 0;
    r->f56 = 0;
    r->f78 = 0;
    r->f00 |= 3;
    r->f08 = next;
    func_801016B0(h);
    r->f58 = 0xB4;
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text_80100F68", func_8010163C);
#endif

extern s32 D_800C4C58;

/* When f09 == 0: if D_800C4C50 == 1, only when D_800C4C51 == 1 and D_800C4C58 == 8 does it set f0C
 * = 1, call func_8002F9C4(h, h + 0xC) and func_800322A8(h, 1, 0), clear f58 and do f09++; if
 * D_800C4C50 != 1 it sets f0C = 0, calls func_8002F9C4(h, h + 0xC) and func_800322A8(h, 0, 0). */
void func_801016B0(u8 *h) {
    if (((StgRec *)h)->f09 == 0) {
        if (D_800C4C50 == 1) {
            if ((D_800C4C51 == D_800C4C50) && (D_800C4C58 == 8)) {
                ((StgRec *)h)->f0C = 1;
                func_8002F9C4((u8 *)h, (u8 *)h + 0xC); /* PS1-layout */
                func_800322A8((u8 *)h, 1, 0);
                ((StgRec *)h)->f58 = 0;
                ((StgRec *)h)->f09 = (u8) (((StgRec *)h)->f09 + 1);
            }
        } else {
            ((StgRec *)h)->f0C = 0;
            func_8002F9C4((u8 *)h, (u8 *)h + 0xC); /* PS1-layout */
            func_800322A8((u8 *)h, 0, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80101770(u8 *rec) {
    func_80031824(rec);
}

typedef void U8Fn(u8 *);
void func_80030150(s32 *fix, s16 *pos);
void func_80032538(void *rec);
void func_800334C4(u8 *arg0);
extern u32 D_80103BB8[];

/* Calls the function at D_80103BB8[f08] with rec, then func_80030150(rec + 0x1C, rec + 0x14),
 * func_80032538(rec) and func_800334C4(rec). */
void func_80101790(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(U8Fn, D_80103BB8[r->f08])((u8 *)r);
    func_80030150(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    func_80032538(r);
    func_800334C4((u8 *)r);
}

/* Empty: the body does nothing. */
void func_801017F4(StgRec *r) {}

/* Empty: the body does nothing. */
void func_801017FC(StgRec *r) {}

StgFx *func_80102CF4(s32 arg0, s16 arg1, s16 arg2, s16 arg3, u8 arg4);
extern u32 D_8010E054; /* address of a StgFx */
extern u32 D_8010E058; /* address of a StgFx */

/* State machine for r: turns it (f56, f54), then a countdown at +0x0C times the StgFx pair in D_8010E054/D_8010E058, created by
 * func_80102CF4 and replaced twice (old pair's f08 = 2); the last replacement calls func_80017C30(0xB) unless D_800C1B62[0] is 7 and
 * Sce_flag 0x21 is set. Then r moves each call (pos, f58, func_8002FEA4); only when the countdown reaches 0 is the pair dropped
 * (f08 = 2) and r put at a fixed position. */
void func_80101804(StgRec *r) {
    switch (r->state) {
    case 0:
        r->f56 += 4;
        if (r->f56 >= 0xC42) {
            r->state++;
        }
        break;
    case 1:
        r->f54 -= 1;
        r->f56 += 4;
        if (r->f54 < -0x1D) {
            r->state++;
        }
        break;
    case 2:
        *(s16 *)((u8 *)r + 0xC) /* PS1-layout: the halfword over f0C/f0D */ = 0x46;
        r->state++;
        break;
    case 3:
        *(s16 *)((u8 *)r + 0xC) /* PS1-layout */ -= 1;
        if (*(s16 *)((u8 *)r + 0xC) /* PS1-layout */ == 0) {
            *(s16 *)((u8 *)r + 0xC) /* PS1-layout */ = 0x40;
            D_8010E054 = PS1_A(func_80102CF4(PS1_A(r), 0x14A, 0xA, 0x244, 0));
            D_8010E058 = PS1_A(func_80102CF4(PS1_A(r), -0x14A, 0xA, 0x244, 0));
            r->state++;
        }
        break;
    case 4:
        *(s16 *)((u8 *)r + 0xC) /* PS1-layout */ -= 1;
        if (*(s16 *)((u8 *)r + 0xC) /* PS1-layout */ == 0) {
            PS1_P(StgFx, D_8010E054)->f08 = 2;
            PS1_P(StgFx, D_8010E058)->f08 = 2;
            D_8010E054 = PS1_A(func_80102CF4(PS1_A(r), 0x14A, 0xA, 0x244, 1));
            D_8010E058 = PS1_A(func_80102CF4(PS1_A(r), -0x14A, 0xA, 0x244, 1));
            *(s16 *)((u8 *)r + 0xC) /* PS1-layout */ = 0x20;
            r->state++;
        }
        break;
    case 5:
        *(s16 *)((u8 *)r + 0xC) /* PS1-layout */ -= 1;
        if (*(s16 *)((u8 *)r + 0xC) /* PS1-layout */ == 0) {
            *(s16 *)((u8 *)r + 0xC) /* PS1-layout */ = 0x28;
            PS1_P(StgFx, D_8010E054)->f08 = 2;
            PS1_P(StgFx, D_8010E058)->f08 = 2;
            D_8010E054 = PS1_A(func_80102CF4(PS1_A(r), 0x14A, 0xA, 0x244, 2));
            D_8010E058 = PS1_A(func_80102CF4(PS1_A(r), -0x14A, 0xA, 0x244, 2));
            r->state++;
            if (D_800C1B62[0] != 7 || Sce_flag_test(0x21) == 0) {
                func_80017C30(0xB);
            }
        }
        break;
    case 6:
        r->pos.y -= 2;
        r->pos.x += 0x18; /* store order kept for the match: f58 last */
        r->f58 -= 0x10;
        func_8002FEA4((u8 *)r, 0x900, -0xFA, 0);
        *(s16 *)((u8 *)r + 0xC) /* PS1-layout */ -= 1;
        if (*(s16 *)((u8 *)r + 0xC) /* PS1-layout */ == 0) {
            PS1_P(StgFx, D_8010E054)->f08 = 2;
            PS1_P(StgFx, D_8010E058)->f08 = 2;
            r->pos.x = -0x12AC;
            r->pos.y = -0x76C;
            r->pos.z = 0x118;
            r->state++;
        }
        break;
    case 7: /* empty arm kept: the jump table has 8 entries */
        break;
    }
}

/* Switch on state. Case 0 sets pos.x = -0x12AC, pos.y = -0x76C, pos.z = 0x118, clears f54 and f56
 * and does state += 1. Case 1 adds 3 to pos.y. Other states do nothing. */
void func_80101B20(StgRec *r) {
    switch (r->state) {
    case 0:
        r->pos.x = -0x12AC;
        r->pos.y = -0x76C;
        r->f54 = 0;
        r->f56 = 0;
        r->pos.z = 0x118;
        r->state = (u8) (r->state + 1);
        break;
    case 1:
        r->pos.y = (s16) (r->pos.y + 3);
        break;
    }
}

extern u32 D_80103BC4[];

/* Object-loop handler of an st16 stage object (installed through the object table, called by main via ObjCall): on the first call (f08 == 0) sets the scale words
 * at +0x158/+0x15C, clears f54/f56/f58/f78/f10, sets f15E, flag bit 2 of f00 and the angle f56 to 0x800, starts animation 0 and moves on (f08++). Every call then runs the phase
 * handler D_80103BC4[f09] and ticks the animation (func_80032488). Argument: the object header, a StgRec. No return value. */
#ifdef NON_MATCHING
void func_80101B88(ObjHdr *obj) {
    if (((StgRec *)obj)->f08 == 0) {
        ((StgRec *)obj)->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, then f15E is set */
        ((StgRec *)obj)->f58 = 0;
        ((StgRec *)obj)->f54 = 0;
        ((StgRec *)obj)->f56 = 0;
        ((StgRec *)obj)->f78 = 0;
        ((StgRec *)obj)->f10 = 0;
        ((StgRec *)obj)->f15E = 0x4210;
        ((StgRec *)obj)->f00 |= 2;
        func_8002F9C4((u8 *)obj, 0);
        func_800322A8((u8 *)obj, 0, 0);
        ((StgRec *)obj)->f56 = 0x800;
        ((StgRec *)obj)->f08++;
    }
    PS1_FN(StgFn, D_80103BC4[((StgRec *)obj)->f09])((StgRec *)obj);
    func_80032488(obj);
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text_80100F68", func_80101B88);
#endif

/* When state is 0: func_800322A8(rec, 1, 0) and state += 1. Then only when D_800C4C50 == 1: if
 * D_800C4C51 == 1, func_80032488(rec) and return; otherwise func_80033A28(rec) and
 * func_8003346C(rec). */
void func_80101C4C(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 1, 0);
        r->state = (u8) (r->state + 1);
    }
    if (D_800C4C50 == 1) {
        if (D_800C4C51 == D_800C4C50) {
            func_80032488(r);
            return;
        }
        func_80033A28((u8 *)r);
        func_8003346C((u8 *)r);
    }
}

/* Empty: the body does nothing. */
void func_80101CE0(void) {}

extern u32 D_80103C5C[];

/* Calls the function at D_80103C5C[f09] with rec. */
/* Proposed Stg_dispatch_vertex_B_phase: calls the handler at the record f09 index of the local phase
 * table. Other overlay copies defer the family rename.
 */
void func_80101CE8(StgRec *r) {
    PS1_FN(StgFn, D_80103C5C[r->f09])(r);
}

void func_80101F34(void *arg0, StgInitA *arg1, s32 arg2);
void func_80101F5C(void *arg0, StgInitB *arg1, s32 arg2);
void func_80101F84(void *arg0, StgInitA *arg1, s32 arg2);
void func_80101FAC(void *arg0, StgInitB *arg1, s32 arg2);
void func_80101FD4(u8 *rec, void *cur);

/* Per frame: copies pos, fix, rot into pos2, fix2, rot2 and fAC into fAD. First call (f08 == 0):
 * func_8002F9C4(h, NULL), sets f158, the word at +0x15C, f15E, f78 = 0, fAC = 0, fAD = 0xFF,
 * clears the halfwords f00/f02 of the sub-record at +0x4E0, loads its script pointers with
 * func_80101F34 and func_80101F5C (entry 0), f08++. Then func_80101CE8(h). When D_800C4C50 == 1:
 * with D_800C4C51 == 0, sub f00 == 0x28 gives func_80101F5C(entry 1) then func_80101F34(entry 1)
 * and f00 == 0x78 gives func_80101F5C(entry 0); with D_800C4C51 == 1, f00 == 0xAA gives
 * func_80101FAC(entry 1) then func_80101F84(entry 1) and f00 == 0xDC gives func_80101F5C(entry 0).
 * Then func_80101FD4(h, sub) and sub f00 += 1 (halfword), in every case. */
#ifdef NON_MATCHING
void func_80101D24(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    StgInitA *cur;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    r->fAD = r->fAC;
    cur = (StgInitA *)((u8 *)r + 0x4E0); /* PS1-layout */
    if (r->f08 == 0) {
        func_8002F9C4((u8 *)r, 0);
        r->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
        r->f15E = 0x4210;
        r->f78 = 0;
        r->fAC = 0;
        r->fAD = 0xFF;
        cur->f02 = 0;
        cur->f00 = 0;
        func_80101F34(r, cur, 0);
        func_80101F5C(r, (StgInitB *)cur, 0);
        r->f08 = r->f08 + 1;
    }
    func_80101CE8(r);
    if (D_800C4C50 == 1) {
        switch (D_800C4C51) { /* a switch, not an if chain: its case 1 compares with the register that held D_800C4C50 (== 1 here) */
        case 0:
            switch (cur->f00) {
            case 0x28:
                func_80101F5C(r, (StgInitB *)cur, 1);
                func_80101F34(r, cur, 1);
                break;
            case 0x78:
                func_80101F5C(r, (StgInitB *)cur, 0);
                break;
            }
            break;
        case 1:
            switch (cur->f00) {
            case 0xAA:
                func_80101FAC(r, (StgInitB *)cur, 1);
                func_80101F84(r, cur, 1);
                break;
            case 0xDC:
                func_80101F5C(r, (StgInitB *)cur, 0);
                break;
            }
            break;
        }
        func_80101FD4((u8 *)r, cur);
        cur->f00 = cur->f00 + 1;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text_80100F68", func_80101D24);
#endif

extern u32 D_80103C3C[];
/* Sets the bytes fE and fC to 0, fD to -1 and the word f04 to D_80103C3C[idx]. */
/* Proposed Stg_select_vertex_B_first_script: selects the first vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
void func_80101F34(void *unused, StgInitA *init, s32 idx) {
    init->fE = 0;
    init->fC = 0;
    init->fD = -1;
    init->f04 = D_80103C3C[idx];
}

extern u32 D_80103C4C[];
/* Sets the bytes f11 and fF to 0, f10 to -1 and the word f08 to D_80103C4C[idx]. */
/* Proposed Stg_select_vertex_B_second_script: selects the second vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
void func_80101F5C(void *unused, StgInitB *init, s32 idx) {
    init->f11 = 0;
    init->fF = 0;
    init->f10 = -1;
    init->f08 = D_80103C4C[idx];
}

extern u32 D_80103C44[];
/* Sets the bytes fE and fC to 0, fD to -1 and the word f04 to D_80103C44[idx]. */
/* Proposed Stg_select_vertex_C_first_script: selects the first vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
void func_80101F84(void *unused, StgInitA *init, s32 idx) {
    init->fE = 0;
    init->fC = 0;
    init->fD = -1;
    init->f04 = D_80103C44[idx];
}

extern u32 D_80103C54[];
/* Sets the bytes f11 and fF to 0, f10 to -1 and the word f08 to D_80103C54[idx]. */
/* Proposed Stg_select_vertex_C_second_script: selects the second vertex script, resets its byte
 * index/current value and sets the previous value to -1. Other overlay copies defer the family rename.
 */
void func_80101FAC(void *unused, StgInitB *init, s32 idx) {
    init->f11 = 0;
    init->fF = 0;
    init->f10 = -1;
    init->f08 = D_80103C54[idx];
}

/* Same body as func_801014F4: steps the two byte-script cursors (f04/fE/fC/fD and f08/f11/fF/f10),
 * calling func_8002D320(rec f88, 0x110010 or 0x130012, func_8002D404(byte, 0x33, 0x37, 5)) when a
 * shown byte differs from the last one. */
/* Proposed Stg_step_vertex_B_scripts: steps two byte scripts with hold 0x7E and loop 0x7F controls,
 * updating vertex pairs 0x110010/0x130012 on a value change. Other overlay copies defer the family
 * rename.
 */
void func_80101FD4(u8 *rec, void *cur) {
    StgRec *r = (StgRec *)rec;
    StgScriptCur *sc = (StgScriptCur *)cur;
    s8 idx; /* NEEDED: widening to s32 changes 16 listing lines. */
    s8 idx2; /* NEEDED: s32 changes 18 lines, 328 -> 320 B. */

    idx = sc->fE;
    /* NEEDED: caching sc->f04 changes 8 lines, 328 -> 324 B. */
    if (PS1_P(s8, sc->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, sc->f04)[idx + 1] == 0x7F) {
            sc->fE = 0;
        } else {
            sc->fE = idx + 1;
        }
    }
    sc->fC = PS1_P(u8, sc->f04)[sc->fE];
    if ((s8)sc->fC != sc->fD) {
        func_8002D320(r->f88, 0x110010, func_8002D404((s8)sc->fC, 0x33, 0x37, 5));
    }
    sc->fD = sc->fC;
    idx2 = sc->f11;
    /* NEEDED: caching sc->f08 changes 7 lines, 328 -> 324 B. */
    if (PS1_P(s8, sc->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, sc->f08)[idx2 + 1] == 0x7F) {
            sc->f11 = 0;
        } else {
            sc->f11 = idx2 + 1;
        }
    }
    sc->fF = PS1_P(u8, sc->f08)[sc->f11];
    if ((s8)sc->fF != sc->f10) {
        func_8002D320(r->f88, 0x130012, func_8002D404((s8)sc->fF, 0x33, 0x37, 5));
    }
    sc->f10 = sc->fF;
}

void func_80102190(u8 *h);
/* Reads f08 + 1 first, sets f158, the word at +0x15C and f15E, clears f58, f54, f56 and f78, ORs 3
 * into f00, stores f08 = f08 + 1, calls func_80102190(h), then sets f58 = 0xB4. */
#ifdef NON_MATCHING
void func_8010211C(u8 *h) {
    StgRec *r = (StgRec *)h;
    u8 next = r->f08 + 1; /* read first, as the original does; incrementing in place at the end schedules the load later; the byte width of next is needed too (a temporary made s32 changes seven listing lines and moves the f08 load later) */
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: word over f15C/f15E; matching: the word store then the overlapping f15E store; combining them into the final value changes the code */
    r->f15E = 0x4210;
    r->f58 = 0;
    r->f54 = 0;
    r->f56 = 0;
    r->f78 = 0;
    r->f00 |= 3;
    r->f08 = next;
    func_80102190(h);
    r->f58 = 0xB4;
}
#else
INCLUDE_ASM("asm/us/ovl/st16/nonmatchings/text_80100F68", func_8010211C);
#endif

/* When f09 == 0: if D_800C4C50 == 1, only when D_800C4C51 == 1 does it set f0C = 1, call
 * func_8002F9C4(h, h + 0xC) and func_800322A8(h, 1, 0), clear f58 and do f09++; if D_800C4C50 != 1
 * it sets f0C = 0, calls func_8002F9C4(h, h + 0xC) and func_800322A8(h, 0, 0). */
void func_80102190(u8 *h) {
    if (((StgRec *)h)->f09 == 0) {
        if (D_800C4C50 == 1) {
            if (D_800C4C51 == D_800C4C50) {
                ((StgRec *)h)->f0C = 1;
                func_8002F9C4((u8 *)h, (u8 *)h + 0xC); /* PS1-layout */
                func_800322A8((u8 *)h, 1, 0);
                ((StgRec *)h)->f58 = 0;
                ((StgRec *)h)->f09 = (u8) (((StgRec *)h)->f09 + 1);
            }
        } else {
            ((StgRec *)h)->f0C = 0;
            func_8002F9C4((u8 *)h, (u8 *)h + 0xC); /* PS1-layout */
            func_800322A8((u8 *)h, 0, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010223C(u8 *rec) {
    func_80031824(rec);
}

extern u32 D_80103C64[];

/* Calls the function at D_80103C64[f08] with rec, then func_80030150(rec + 0x1C, rec + 0x14),
 * func_80032538(rec) and func_800334C4(rec). */
void func_8010225C(ObjHdr *h) {
    StgRec *r = (StgRec *)h;
    PS1_FN(U8Fn, D_80103C64[r->f08])((u8 *)r);
    func_80030150(((StgMotionArr *)r)->fix.values, ((StgMotionArr *)r)->pos.values);
    func_80032538(r);
    func_800334C4((u8 *)r);
}

void func_80031988(u8 *arg0);
/* The same function as st02's func_801048C0 (identical asm: tools/families.py). */
/* Proposed StgFx_step_radial_fall: integrates radial speed with acceleration -0x147A, frees a
 * negative-radius effect, or rotates its radial position about the parent. Other overlay copies defer
 * the family rename.
 */
void func_801022C0(StgRec *r) {
    StgMove *m = (StgMove *)r;
    StgFx *fx = (StgFx *)r;
    s32 mtx[8]; /* the MATRIX, built by word stores like func_80104FF8's */
    SVECTOR in;
    SVECTOR out;
    s32 fall;
    s32 prod;
    s32 rot;
    s32 spd;

    fall = m->fix2.y - 0x147A;
    r->f34 += 0x8000;
    m->fix2.y = fall;
    m->pos2.y += fall >> 16;
    spd = m->fix2.x >> 16;
    m->pos2.x = (m->pos2.x + spd) & 0xFFF;
    if (m->pos2.y < 0) {
        func_80031988((u8 *)r);
        return;
    }
    in.vx = (rcos(m->pos2.x) * m->pos2.y) >> 12;
    prod = rsin(m->pos2.x) * m->pos2.y;
    in.vz = 0;
    mtx[1] = 0;
    mtx[3] = 0;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    mtx[2] = 0x1000;
    mtx[4] = 0x1000;
    in.vy = prod >> 12;
    rot = m->pos2.z;
    mtx[0] = 0x1000;
    RotMatrixY(rot, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    /* the parent address is read again for each halfword: caching it in a local changes 4 listing lines */
    fx->f1C = PS1_P(StgFx, r->f28)->f1C + out.vx;
    fx->f1E = PS1_P(StgFx, r->f28)->f1E + out.vy;
    fx->f20 = PS1_P(StgFx, r->f28)->f20 + out.vz;
}

/* When f08 == 0: ORs 2 into f00 and f08++. Then always func_801022C0(rec). */
void func_80102404(StgRec *r) {
    if (r->f08 == 0) {
        r->f00 |= 2;
        r->f08++;
    }
    func_801022C0(r);
}

extern s8 Game_stage;
/* Sets f0E = 0, ORs 2 into kind, f14 = 0x3CC80027 when Game_stage == 0x16 (else 0x3C880026), f18 =
 * 0x2E808080, the word at +0x38 = 0xA0000, f26 = 0, f34 = 0, the word at +0x3C = 0xFFFF0000, then
 * f08++. */
/* Proposed StgFx_init_particle_emitter: initializes a type-6 emitter with stage-specific sprite words,
 * radial state and frame zero. Other overlay copies defer the family rename.
 */
void func_8010244C(StgFx *fx) {
    fx->f0E = 0;
    fx->kind |= 2;
    if (Game_stage == 0x16) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    *(u32 *)&fx->f38 = 0xA0000; /* PS1-layout: the word at 0x38 of the StgPos */
    fx->f26 = 0;
    fx->f34 = 0;
    *(u32 *)((u8 *)fx + 0x3C) = 0xFFFF0000; /* PS1-layout: the word at 0x3C, the second half of f38 */
    fx->f08++;
}

extern u8 D_80103C70[];
extern u8 D_80103C71[];

void func_801024B8(StgFx *);

/* Reads the record at f28 (src). Rotates the vector held in the halfwords at +0x2C/+0x2E/+0x30
 * about Y by src f56 (RotMatrixY, ApplyMatrixSV) and stores src f1C, f20, f24 (each >> 16) plus
 * the result into f1C, f1E, f20. While f34 (signed) <= 0x8FFFFF: f34 += 0x170A3, the word at +0x38
 * += 0x8000, the word at +0x3C -= 0x147A. Then f26 = (f26 + 1) & 3, f24 = f34 >> 16, f22/f23 =
 * D_80103C70/D_80103C71[f26 * 4], f0E += 1. When f0E (as s8) == 4: asks func_80031618 for a record
 * and, if non-NULL, fills it (kind 1, f2 6, f3 0, f0C 6, f0D 1, f14 0x3C48002E, f24 0x12, f22
 * 0x80, f23 0xA0, f18 0x2E202020, f28 = this record, +0x2C = rand() & 0xFFF, +0x2E = (rand() &
 * 0x1F) + 0x64, +0x30 = src f56, words +0x34/+0x38 = this record's +0x38/+0x3C); f0E = 0
 * afterwards either way. */
/* Proposed StgFx_step_particle_emitter: follows the rotated parent offset, advances the sprite cycle
 * and spawns a radial particle every four ticks. Other overlay copies defer the family rename.
 */
void func_801024B8(StgFx *self) {
    s32 mtx[8];
    SVECTOR in;
    SVECTOR out;
    StgRec *src;
    u16 yaw; /* narrow: widening it to u32/s32 changes 7 lines and shrinks the function from 532 to 528 bytes (the yaw is read, passed as s16 and stored as a halfword) */
    s32 rx;
    s16 rz; /* narrow: an s32 local changes 4 lines (the second rand's mask and add are scheduled later) */

    src = PS1_P(StgRec, self->f28);
    yaw = src->f56;
    in.vx = *(u16 *)((u8 *)self + 0x2C); /* PS1-layout */
    in.vy = *(u16 *)((u8 *)self + 0x2E); /* PS1-layout */
    mtx[0] = 0x1000;
    in.vz = *(u16 *)((u8 *)self + 0x30); /* PS1-layout */
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)yaw, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    self->f1C = ((s32)src->f1C >> 16) + (u16)out.vx;
    self->f1E = ((s32)src->f20 >> 16) + (u16)out.vy;
    self->f20 = ((s32)src->f24 >> 16) + (u16)out.vz;
    if ((s32)self->f34 <= 0x8FFFFF) {
        self->f34 = self->f34 + 0x170A3;
        *(s32 *)((u8 *)self + 0x38) = *(s32 *)((u8 *)self + 0x38) + 0x8000; /* PS1-layout */
        *(s32 *)((u8 *)self + 0x3C) = *(s32 *)((u8 *)self + 0x3C) - 0x147A; /* PS1-layout */
    }
    self->f26 = (self->f26 + 1) & 3; /* f26 is reread below (not cached in a local): caching it changes 10 lines and shrinks the function from 532 to 524 bytes */
    self->f24 = (s32)self->f34 >> 16;
    self->f22 = D_80103C70[self->f26 * 4];
    self->f23 = D_80103C71[self->f26 * 4];
    self->f0E++;
    if ((s8)self->f0E == 4) {
        StgFx *fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 6;
            fx->f3 = 0;
            fx->f0C = 6;
            fx->f0D = 1;
            rx = rand() & 0xFFF;
            rz = (rand() & 0x1F) + 0x64;
            fx->f14 = 0x3C48002E;
            fx->f24 = 0x12;
            fx->f22 = 0x80;
            fx->f18 = 0x2E202020;
            fx->f23 = 0xA0;
            fx->f28 = (s32)PS1_A(self);
            *(u16 *)((u8 *)fx + 0x2C) = rx; /* PS1-layout */
            *(u16 *)((u8 *)fx + 0x2E) = rz; /* PS1-layout */
            *(u16 *)((u8 *)fx + 0x30) = yaw; /* PS1-layout */
            *(s32 *)((u8 *)fx + 0x34) = *(s32 *)((u8 *)self + 0x38); /* PS1-layout */
            *(s32 *)((u8 *)fx + 0x38) = *(s32 *)((u8 *)self + 0x3C); /* PS1-layout */
        }
        self->f0E = 0;
    }
}
/* When f0D == 0: func_8010244C(rec) if f08 == 0, then func_801024B8(rec) and return. Otherwise
 * func_80102404(rec). */
void func_801026CC(StgRec *r) {
    if (r->f0D == 0) {
        if (r->f08 == 0) {
            func_8010244C((StgFx *)r);
        }
        func_801024B8((StgFx *)r);
        return;
    }
    func_80102404(r);
}

/* ORs 2 into kind, sets f14 = 0x3CC80027 when Game_stage == 0x16 (else 0x3C880026), f18 =
 * 0x2E808080, f26 = 0 and f08++. */
/* Proposed StgFx_init_attached_sprite: sets the stage-specific sprite words, tint and frame zero, then
 * advances f08. Other overlay copies defer the family rename.
 */
void func_80102730(StgFx *fx) {
    fx->kind |= 2;
    if (Game_stage == 0x16) {
        fx->f14 = 0x3CC80027;
    } else {
        fx->f14 = 0x3C880026;
    }
    fx->f18 = 0x2E808080;
    fx->f26 = 0;
    fx->f08++;
}

/* One frame of the 4-entry sprite table (4 bytes each, PS1-layout): two bytes and a halfword. */
typedef struct {
    u8 f0;
    u8 f1;
    u16 f2;
} StgFxFrame;
extern StgFxFrame D_80103C80[4];
/* Places the effect at its parent's position offset by pos2 rotated about the parent's heading, then steps its 4-frame animation cycle.
 * The same function as st02's func_80104D88 (identical asm: tools/families.py). */
/* Proposed StgFx_step_attached_sprite: rotates the local offset about the parent heading and advances
 * the four-frame sprite cycle. Other overlay copies defer the family rename.
 */
void func_80102788(StgRec *r) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (see func_80104FF8) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    s32 ang;

    parent = PS1_P(StgMove, ((StgFx *)r)->f28);
    ang = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    in.vx = ((StgMove *)r)->pos2.x;
    in.vy = ((StgMove *)r)->pos2.y;
    mtx[0] = 0x1000;
    in.vz = ((StgMove *)r)->pos2.z;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)ang, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    ((StgFx *)r)->f1C = out.vx + (parent->fix.x >> 16);
    ((StgFx *)r)->f1E = out.vy + (parent->fix.y >> 16);
    ((StgFx *)r)->f20 = out.vz + (parent->fix.z >> 16);
    ((StgFx *)r)->f26++;
    if (((StgFx *)r)->f26 == 4) {
        ((StgFx *)r)->f26 = 0;
    }
    ((StgFx *)r)->f22 = D_80103C80[((StgFx *)r)->f26].f0;
    ((StgFx *)r)->f23 = D_80103C80[((StgFx *)r)->f26].f1;
    ((StgFx *)r)->f24 = D_80103C80[((StgFx *)r)->f26].f2;
}

void func_80102730(StgFx *arg0);
void func_80102788(StgRec *);
/* Only when f0D == 0: func_80102730(rec) if f08 == 0, then func_80102788(rec). */
void func_801028C8(StgRec *r) {
    if (r->f0D == 0) {
        if (r->f08 == 0) {
            func_80102730((StgFx *)r);
        }
        func_80102788(r);
    }
}

extern s32 D_80103C90[];
/* Step of an effect record that fades out (the same code as st00's func_801181E4; the table here is D_80103C90): counts f0F up; at 8 frees the record (func_80031988),
 * otherwise loads f18 from the table indexed by f0F and adds 0x10 to f24, clamped to 0x120. Called by func_8010299C. Argument: the effect record. No return value. */
/* Proposed StgFx_step_growing_fade: steps the eight-tick tint table, grows f24 to at most 0x120 and
 * frees the effect at tick eight. Other overlay copies defer the family rename.
 */
void func_8010291C(StgFx *fx) {
    fx->f0F++;
    if (fx->f0F == 8) {
        func_80031988((u8 *)fx);
        return;
    }
    fx->f18 = D_80103C90[fx->f0F];
    fx->f24 += 0x10;
    if ((u16)fx->f24 > 0x120) {
        fx->f24 = 0x120;
    }
}

/* When f08 == 0: ORs 2 into f00 and f08++. Then always func_8010291C(rec). */
void func_8010299C(StgRec *r) {
    if (r->f08 == 0) {
        r->f00 |= 2;
        r->f08++;
    }
    func_8010291C((StgFx *)r); /* the same effect record seen as StgFx (PS1-layout) */
}

/* Increments the byte at +8 of the record. */
/* Proposed Stg_advance_record_state: increments the record state byte at offset 0x08. Other overlay
 * copies defer the family rename.
 */
void func_801029E4(u8 *p) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    p[8]++;
}

/* Rotates the vector pos2 about Y by the halfword rot.y of the record at f28 (RotMatrixY,
 * ApplyMatrixSV), then asks func_80031618 for two records and, for each one that is non-NULL,
 * fills it: kind 1, f2 6, f3 2, f0C 6, f0D 1, f0E 0 (first) or 1 (second), f0F 0, f14 = 0x3CC80027
 * when Game_stage == 0x16 (else 0x3C880026), f24 0x90 or 0x24, f22 0xA0, f23 0x20, f1C/f1E/f20 =
 * rotated vector plus the parent's fix x/y/z >> 16, f18 0x2E808080. */
/* Proposed StgFx_spawn_sprite_pair: rotates the parent-relative offset and allocates two type-6
 * sprites with sizes 0x90 and 0x24. Other overlay copies defer the family rename.
 */
void func_801029F8(StgRec *r) {
    s32 mtx[8]; /* the MATRIX, built by word stores: matching (a typed MATRIX with equivalent component stores changes 16 listing lines and grows the function by 20 bytes) */
    SVECTOR in;
    SVECTOR out;
    StgMove *parent;
    StgFx *fx;
    s32 ang;

    parent = PS1_P(StgMove, r->f28);
    ang = *(u16 *)&parent->rot.y; /* read as a halfword (lhu) and narrowed again at the call */
    in.vx = ((StgMove *)r)->pos2.x;
    in.vy = ((StgMove *)r)->pos2.y;
    mtx[0] = 0x1000;
    in.vz = ((StgMove *)r)->pos2.z;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY((s16)ang, (MATRIX *)mtx);
    ApplyMatrixSV((MATRIX *)mtx, &in, &out);
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 0;
        fx->f0F = 0;
        if (Game_stage == 0x16) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x90;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = out.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = out.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = out.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = 2;
        fx->f0C = 6;
        fx->f0D = 1;
        fx->f0E = 1;
        fx->f0F = 0;
        if (Game_stage == 0x16) {
            fx->f14 = 0x3CC80027;
        } else {
            fx->f14 = 0x3C880026;
        }
        fx->f24 = 0x24;
        fx->f22 = 0xA0;
        fx->f23 = 0x20;
        fx->f1C = out.vx + (s16)(parent->fix.x >> 0x10);
        fx->f1E = out.vy + (s16)(parent->fix.y >> 0x10);
        fx->f20 = out.vz + (s16)(parent->fix.z >> 0x10);
        fx->f18 = 0x2E808080;
    }
}

/* When f0D == 0: func_801029E4(rec) if f08 == 0, then func_801029F8(rec) and return. Otherwise
 * func_8010299C(rec). */
void func_80102BEC(StgRec *r) {
    if (r->f0D == 0) {
        if (r->f08 == 0) {
            func_801029E4((u8 *)r);
        }
        func_801029F8(r);
        return;
    }
    func_8010299C(r);
}

/* Empty: the body does nothing. */
void func_80102C50(StgRec *r) {}

/* When f0D == 0: func_80102C50(rec) and return. Otherwise func_8010299C(rec). */
void func_80102C58(StgRec *r) {
    if (r->f0D == 0) {
        func_80102C50(r);
        return;
    }
    func_8010299C(r);
}

extern u32 D_80103CB0[];

/* When f08 == 2: func_80031988(rec) and return. Otherwise calls the function at D_80103CB0[f03]
 * with rec. */
void func_80102C98(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 2) {
        func_80031988((u8 *)h);
        return;
    }
    PS1_FN(StgFn, D_80103CB0[((StgRec *)h)->f03])((StgRec *)h);
}

/* Asks func_80031618 for a record; when non-NULL sets kind 1, f2 6, f3 = variant, f0D 0, f28 = parent_addr,
 * the halfwords at +0x2C/+0x2E/+0x30 = offset_x/offset_y/offset_z and returns it; returns NULL otherwise. */
/* Proposed StgFx_spawn_attached: allocates a type-6 effect and stores its parent address, local offset
 * and variant, returning NULL when full. Other overlay copies defer the family rename.
 */

StgFx *func_80102CF4(s32 parent_addr, s16 offset_x, s16 offset_y, s16 offset_z, u8 variant) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 6;
        fx->f3 = variant;
        fx->f0D = 0;
        fx->f28 = parent_addr;
        *(s16 *)((u8 *)fx + 0x2C) = offset_x; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x2E) = offset_y; /* PS1-layout */
        *(s16 *)((u8 *)fx + 0x30) = offset_z; /* PS1-layout */
        return fx;
    }
    return NULL;
}

extern u32 D_80103F88[];

/* Runs the state handler of a stage record: calls the function that the table D_80103F88 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80102D80(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80103F88[obj->f08])(obj);
}

s32 func_801030B4(StgAnim *a);
void func_800319F4(u8 *);
extern u32 D_80103E78[];
extern u8 D_800AD168[]; /* main's image-word table */

/* Starts the animation script of the object (the script table D_80103E78, indexed by the script number script_id): the script address goes to both the first entry (script) and the current entry (entry),
 * the tick counter starts at 0 for the entry's duration, the current frame's image words are addressed from the entry's frame index (the first step of func_801030B4, which then runs once; a non-zero result
 * hands the object to func_800319F4), and the state f08 becomes 1. (It takes the StgRec * of the dispatch type StgFn and works on its StgAnim view.) */
void Stg_anim_start(StgRec *obj) {
    /* The statement order is needed for the match: store the duration entry_ticks, read the script's first entry, then clear ticks_shown; clearing ticks_shown before the duration store gives 4 differing lines and 160 B instead of 156. */
    StgAnimCmd *cur, *first; /* the entry (for its duration) and the script's first entry (for its frame index): the same record read twice */
    ((StgAnim *)obj)->script = ((StgAnim *)obj)->entry = D_80103E78[((StgAnim *)obj)->script_id];
    cur = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry);
    ((StgAnim *)obj)->entry_ticks = cur->dur;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (func_801030B4((StgAnim *)obj)) {
        func_800319F4((u8 *)obj);
    }
    ((StgAnim *)obj)->f08 = 1;
}

void Stg_anim_palette_step(StgRec *);
/* f0D += 1. When f0C < (s8)f0D: func_801030B4(rec) and, if that returns non-zero,
 * func_800319F4(rec). Then always Stg_anim_palette_step(rec). */
/* Proposed Stg_anim_step: counts the displayed ticks, advances or ends the animation entry and runs
 * palette interpolation. Other overlay copies defer the family rename.
 */
void func_80102E58(StgRec *r) {
    r->f0D++;
    if (r->f0C < (s8)r->f0D) {
        if (func_801030B4((StgAnim *)r)) {
            func_800319F4((u8 *)r);
        }
    }
    Stg_anim_palette_step(r);
}

extern u16 D_80103EE4[];
extern u16 D_80103EE6[];
extern u16 D_80103EE8[];

/* Index k = f03 * 3 into the halfword tables D_80103EE4 (base), D_80103EE6 (count) and D_80103EE8.
 * When D_80103EE8[k] != 0 and count != 0: for each of count halfword colours, blends the 5-bit
 * channels (masks 0x1F, 0x3E0, 0x7C00) from prev_image to cur_image by f0D / f0C and stores the
 * result with 0x8000 set into D_800AD168 halfword base + i. When D_80103EE8[k] == 0: when f0D ==
 * 0, func_800176DC(prev_image, D_800AD168 halfwords + base, count / 16). */
void Stg_anim_palette_step(StgRec *rec) {
    s32 k = rec->f03 * 3;
    s32 base = D_80103EE4[k];
    s32 count = D_80103EE6[k];
    /* unused frame slot shared with the sibling functions st00:Stg_anim_palette_step, st08:Stg_anim_palette_step, st0b:Stg_anim_palette_step (in other stage overlays): the same 48 B frame, registers saved at sp+40, unused local area sp+16..39, sp+44..47 */
    s32 pad[6]; /* matching form: unused frame filler, the original frame is larger */
    s32 i;
    s32 c0, c1;
    s32 r, g, b;
    s32 dur;

    if (D_80103EE8[k] != 0) {
        if (count != 0) {
            i = 0;
            do {
                c0 = PS1_P(u16, ((StgAnim *)rec)->prev_image)[i];
                c1 = PS1_P(u16, ((StgAnim *)rec)->cur_image)[i];
                dur = rec->f0C;
                r = (c0 & 0x1F) + ((((c1 & 0x1F) - (c0 & 0x1F)) * rec->f0D) / dur);
                g = ((c0 & 0x3E0) >> 5) + (((((c1 & 0x3E0) >> 5) - ((c0 & 0x3E0) >> 5)) * rec->f0D) / dur);
                b = ((c0 & 0x7C00) >> 10) + (((((c1 & 0x7C00) >> 10) - ((c0 & 0x7C00) >> 10)) * rec->f0D) / dur);
                ((u16 *)D_800AD168)[base + i] = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)b << 10); /* the (s32) keeps the -0x8000 constant signed (an unsigned or folds into ori) */
                i++;
            } while (i < count);
        }
    } else {
        if (rec->f0D == 0) {
            func_800176DC(PS1_P(u16, ((StgAnim *)rec)->prev_image), (u16 *)D_800AD168 + base, count / 16);
        }
    }
}

/* Sets prev_image = cur_image and reads the control byte (s8) of the current entry. A negative
 * byte: -1 returns -1 when entry_ticks == ticks_shown (otherwise the entry stays); any other
 * negative sets entry = script + (control & 0x7F) * 4. A non-negative byte advances entry by 4. Then
 * loads entry_ticks from the entry, clears ticks_shown, sets cur_image from the entry's frame
 * index (lo + hi * 256, scaled by 2 into D_800AD168) and returns 0. */
/* Proposed Stg_anim_advance_entry: decodes entry control/duration and the image index, returning -1 at
 * a completed terminal entry. Other overlay copies defer the family rename.
 */

s32 func_801030B4(StgAnim *anim) {
    StgAnimCmd *entry;
    s8 control; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    entry = PS1_P(StgAnimCmd, anim->entry);
    anim->prev_image = anim->cur_image;
    control = entry->ctl;
    if (control < 0) {
        if (control == -1) {
            if (anim->entry_ticks == anim->ticks_shown) {
                return -1;
            }
        } else {
            anim->entry = anim->script + (control & 0x7F) * 4;
        }
    } else {
        anim->entry = anim->entry + 4;
    }
    entry = PS1_P(StgAnimCmd, anim->entry);
    anim->entry_ticks = entry->dur;
    anim->ticks_shown = 0;
    /* hi is u8: hi << 8 is at most 0xFF00, within int on both supported targets. */
    anim->cur_image = PS1_A(D_800AD168) + (entry->lo + (entry->hi << 8)) * 2;
    return 0;
}
