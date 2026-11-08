#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "ovl/st1b_decls.h"

void func_80042314(u8 *);
extern s16 D_80098A72;

/* Switch on state. 0: if func_80042238(player) != 0: player kind = 3, player f09 = 0, the word at player+0x0C = 0, state++.
 1: if D_80098A72 == 0: player f448 = 0x30; builds a point from f180[0] (vx, vy - 0x20, vz); calls Camera_move_start_scene_hold(point, 0x100, func_80031198(player pos, rec pos) + 0x800, D_800A396C); player f00 &= 0xFD; state++.
 2: obj_add = func_80031BEC(rec pos, player pos, f56, f64); pl_add = func_80031BEC(player pos, rec pos, player rot.y, f64); f56 = (f56 + obj_add) & 0xFFF; the halfword at player+0x442 = (itself + pl_add) & 0xFFF; if (s16)obj_add + (s16)pl_add == 0 and func_8003A13C() == 0: func_80053A08(0, 0x35), func_800322A8(rec, 8, 0), f09 = 0, state++.
 3: if D_80098A58 mask 0x08000000 is clear: Camera_move_end_scene_restore(), state++.
 4: if func_8003A13C() == 0: func_80042314(player), player f00 |= 2; f0B, state, f09, f08, f0C, f0F, f0E, f0D = 0; f04 = 1. */
void func_80106810(u8 *h) {
    StgRec *obj = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 camera_pos[4];
    SVECTOR *a;
    SVECTOR *b;
    s32 pl_add;
    s32 obj_add;

    switch (obj->state) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: the original clears the word at 0x0C (f0C..f0F) */
            obj->state++;
        }
        break;
    case 1:
        if (D_80098A72 == 0) {
            pl->f448 = 0x30;
            camera_pos[0] = obj->f180[0].vx;
            camera_pos[1] = obj->f180[0].vy - 0x20;
            camera_pos[2] = obj->f180[0].vz;
            PS1_RESIDUE(camera_pos[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
            Camera_move_start_scene_hold(camera_pos, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos) + 0x800, D_800A396C);
            pl->f00 &= 0xFD;
            obj->state++;
        }
        break;
    case 2:
        a = (SVECTOR *)&obj->pos;
        b = (SVECTOR *)&pl->pos;
        obj_add = func_80031BEC(a, b, obj->f56, obj->f64);
        pl_add = func_80031BEC(b, a, pl->rot.y, obj->f64);
        obj->f56 = ((u16)obj->f56 + obj_add) & 0xFFF;
        *(u16 *)((u8 *)pl + 0x442) = (*(u16 *)((u8 *)pl + 0x442) + pl_add) & 0xFFF; /* PS1-layout */
        if (((s16)obj_add + (s16)pl_add) == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x35);
            func_800322A8((u8 *)obj, 8, 0);
            obj->f09 = 0;
            obj->state++;
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            obj->state++;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            func_80042314((u8 *)pl);
            pl->f00 |= 2;
            obj->f0B = 0;
            obj->state = 0;
            obj->f09 = 0;
            obj->f08 = 0;
            obj->f0C = 0;
            obj->f0F = 0;
            obj->f0E = 0;
            obj->f0D = 0;
            obj->f04 = 1;
        }
        break;
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80106A34(u8 *rec) {
    func_80031824(rec);
}

/* The same function as st1b's func_80106228 (identical asm: tools/families.py). */
#ifdef NON_MATCHING
void func_80106A54(StgRec *obj) {
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)obj + 0x15C) = 0x42100200; /* PS1-layout: a word over two halfwords */
    obj->f08 = obj->f08 + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_80106810", func_80106A54);
#endif

/* If state == 0: func_800322A8(rec, 0x14, 0), state++. */
void func_80106AB0(StgRec *obj) {
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 0x14, 0);
        obj->state++;
    }
}

/* If state == 0: func_800322A8(rec, 0x15, 0), state++. */
void func_80106AFC(StgRec *obj) {
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 0x15, 0);
        obj->state++;
    }
}

/* If state == 0: func_800322A8(rec, 0x16, 0), state++. */
void func_80106B48(StgRec *obj) {
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 0x16, 0);
        obj->state++;
    }
}

/* If state == 0: func_800322A8(rec, 0x17, 0), state++. */
void func_80106B94(StgRec *obj) {
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 0x17, 0);
        obj->state++;
    }
}

/* If state == 0: func_800322A8(rec, 0x1A, 0), state++. */
void func_80106BE0(StgRec *obj) {
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 0x1a, 0);
        obj->state++;
    }
}

/* Switch on state. 0: func_800322A8(rec, 0x18, 0), state++.
 1: reads the byte at the address in f98; if it is >= 0x31: func_8002FEA4(rec, -0x40, 0, 0); if it == 0x45: func_800322A8(rec, 0x19, 0), state++.
 2: func_8002FEA4(rec, -0x40, 0, 0). */
void func_80106C2C(StgRec *obj) {
    switch (obj->state) {
    case 0:
        func_800322A8((u8 *)obj, 0x18, 0);
        obj->state++;
        return;
    case 1:
        if (*PS1_P(u8, obj->f98) >= 0x31) {
            func_8002FEA4((u8 *)obj, -0x40, 0, 0);
        }
        if (*PS1_P(u8, obj->f98) == 0x45) {
            func_800322A8((u8 *)obj, 0x19, 0);
            obj->state++;
        }
        return;
    case 2:
        func_8002FEA4((u8 *)obj, -0x40, 0, 0);
        break;
    }
}

/* If state == 0: func_800322A8(rec, 0x19, 0), state++. */
void func_80106D08(StgRec *obj) {
    if (obj->state == 0) {
        func_800322A8((u8 *)obj, 0x19, 0);
        obj->state++;
    }
}

/* Calls D_8010E794[f09](rec). If f0D == 0: func_80030150(rec+0x1C, rec+0x14), func_80032488(rec). */
void func_80106D54(StgRec *obj) {
    PS1_FN(StgFn, D_8010E794[obj->f09])(obj);
    if (obj->f0D == 0) {
        func_80030150(((StgMotionArr *)obj)->fix.values, ((StgMotionArr *)obj)->pos.values);
        func_80032488(obj);
    }
}

/* If f08 == 0: func_80106A54(rec). Then func_80106D54(rec), func_8002C8CC(rec, 0x32, 0x2AB, 0). */
void func_80106DBC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80106A54((StgRec *)h);
    }
    func_80106D54((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

/* Copies pos, fix and rot to pos2, fix2 and rot2; calls D_8010E7B0[f08](rec). If f00 mask 0x02 is set: func_8002C8CC(rec, 0x30, 0x200, 0). If state != 0: func_80032488(rec); else state++. */
void func_80106E14(ObjHdr *h) {
    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2 = ((StgMove *)((StgRec *)h))->fix;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFn, D_8010E7B0[((StgRec *)h)->f08])(((StgRec *)h));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->state != 0) {
        func_80032488(((StgRec *)h));
        return;
    }
    ((StgRec *)h)->state = ((StgRec *)h)->state + 1;
}
