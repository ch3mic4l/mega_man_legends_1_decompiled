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
s32 func_80113548(StgRec *);

/* State handler (f08) of a scripted actor, the twin of func_8010EE38 and sibling of func_8010CAD8: 0 sets the record up (func_801134B8), 1 waits for func_80113548, 2 turns the actor
 * toward the player and, when the turn is done and the window is idle, asks for window 0x13 and sets fAC to 8, 3 waits for the window to close and restores the
 * camera, 4 gives the player back (bit 0x80 of fBD cleared, flag 2 set) and returns to state 1. Every state ends with func_80051B68(actor, 1, -1, 0). */
void func_8011335C(StgRec *actor) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (actor->f08) {
    case 0:
        func_801134B8(actor);
        actor->f08 = actor->f08 + 1;
        break;
    case 1:
        if (func_80113548(actor) != 0) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)&pl->pos, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (func_8003A13C() == 0) {
                func_80053A08(0, 0x13);
                actor->fAC = 8;
                actor->f08 = actor->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD = pl->fBD & 0x7F;
            pl->f00 |= 2;
            actor->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)actor, 1, -1, 0U);
}

extern s32 D_8012BA40[4];

/* Initialises the record: ORs 2 into f00, func_8002F9C4(record, NULL), f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210,
 * f78 = 0, pos.y = func_80048E6C(record) and f20 = pos.y << 16, f10 = &D_8012540C, f6E, fB0, fB2 and fAC = 0, fAD = 0xFF. */
#ifdef NON_MATCHING
void func_801134B8(StgRec *r) {
    s16 temp_v0;

    r->f00 |= 2;
    func_8002F9C4((u8 *)r, NULL);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout: a word store into the halfword pair at 0x15C */
    r->f15E = 0x4210;
    r->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)r);
    r->pos.y = temp_v0;
    r->f20 = (s32)((u32)temp_v0 << 0x10);
    r->f10 = (s32)PS1_A(D_8012540C);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->fAC = 0;
    r->fAD = 0xFF;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011335C", func_801134B8);
#endif

extern s32 D_8012BA78[4];

/* Returns 1 when D_800B5334 equals this record's address, else 0. On a hit: f64 = |func_80031BEC(pos, Player_work pos, f56, 0x800)| >> 3,
 * Player_work f184 = 0, Player_work f00 &= 0xFD, Player_work fBD |= 0x80, D_8012BA78 = (f180[0].vx, f180[0].vy - 0x20, f180[0].vz),
 * Camera_move_start_scene_hold(D_8012BA78, 0x100, func_80031198(Player_work pos, pos) + 0x800, D_800A396C). */
s32 func_80113548(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    if (D_800B5334 == PS1_A(r)) {
        SVECTOR *pos = (SVECTOR *)&r->pos;
        SVECTOR *plpos = (SVECTOR *)&pl->pos;

        /* Matching form: the bearing call is repeated in each arm, as in the original; the sign test is not cached. */
        if ((s16)func_80031BEC(pos, plpos, r->f56, 0x800) < 0) {
            turn = (u32)-(s16)func_80031BEC(pos, plpos, r->f56, 0x800) >> 3;
        } else {
            turn = (s16)func_80031BEC(pos, plpos, r->f56, 0x800) >> 3; /* matching: the (s16) casts of the turn (without them 6 differing lines, 304 -> 300 B) */
        }
        r->f64 = turn;
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        D_8012BA78[0] = r->f180[0].vx;
        D_8012BA78[1] = r->f180[0].vy - 0x20;
        D_8012BA78[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(D_8012BA78, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

extern u32 D_80125438[];

/* Per-frame handler: f15E = 0x4210; when mask 2 of f00 is set calls func_8002C8CC(record, 0x30, 0x200, 0); calls the handler
 * D_80125438[f03](record); then func_80051B68(record, 3, -1, 0) when f09 is non-zero, else func_80051B68(record, 1, -1, 0). */
void func_80113678(ObjHdr *h) {
    ((StgRec *)h)->f15E = 0x4210;
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    PS1_FN(StgFn, D_80125438[((StgRec *)h)->f03])(((StgRec *)h));
    /* Matching form: the call is repeated in each arm (a shared kind local puts the li/move in the other order). */
    if (((StgRec *)h)->f09 != 0) {
        func_80051B68((u8 *)((StgRec *)h), 3, -1, 0);
    } else {
        func_80051B68((u8 *)((StgRec *)h), 1, -1, 0);
    }
}

/* Runs the state handler of a stage record: calls the function that the table D_80125418 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8011370C(StgRec *obj) {
    PS1_FN(StgFn, D_80125418[obj->f08])(obj);
}

/* Runs the state handler of a stage record: calls the function that the table D_80125424 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113748(StgRec *obj) {
    PS1_FN(StgFn, D_80125424[obj->f08])(obj);
}

/* Initialises the record: ORs 2 into f00, func_8002F9C4(record, NULL), f10 = &D_80125440, f158 = 0x01D701D7, the word at +0x15C =
 * 0x1D7, f15E = 0x4210, rot.x and rot.z = 0, fix = pos << 16 per axis, pos2, rot2 and fix2 = copies of pos, rot and fix, f78, f44,
 * f46, f48, f4C, f4E, f50 = 0, f09 = 0, f64 = 0x80, func_800322A8(record, (s8)f0E, 0), f0D = 0, f08 += 1. */
#ifdef NON_MATCHING
void func_80113784(StgRec *r) {
    StgMove *m = (StgMove *)r;

    r->f00 |= 2;
    func_8002F9C4((u8 *)r, NULL);
    r->f10 = PS1_A(D_80125440);
    r->f158 = 0x01D701D7;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x1D7; /* PS1-layout: a word over f15C and f15E */
    m->rot.x = 0;
    m->rot.z = 0;
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    r->f78 = 0;
    r->f44 = 0;
    r->f46 = 0;
    r->f15E = 0x4210;
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.y = (u16)m->pos.y;
    m->pos2.z = (u16)m->pos.z;
    m->rot2.x = (u16)m->rot.x;
    m->rot2.y = (u16)m->rot.y;
    m->rot2.z = (u16)m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = (u16)m->pos.x;
    r->f48 = 0;
    r->f4C = 0;
    r->f4E = 0;
    r->f50 = 0;
    r->f09 = 0;
    r->f64 = 0x80;
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
    r->f08 = (u8)(r->f08 + 1);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011335C", func_80113784);
#endif

/* When D_800B5334 equals this record's address: D_800B5334 = 0, Player_work f00 &= 0xFD, Player_work fBD |= 0x80, builds the vector
 * (f180[0].vx, f180[0].vy - 0x20, f180[0].vz), Camera_move_start_scene_hold(vector, 0x100, func_80031198(Player_work pos, pos) + 0x800,
 * D_800A396C), func_800322A8(record, 1, 0), D_8012BA88 = func_80031198(pos, Player_work pos), f08 = 2. Else when f0D is 0:
 * func_80032488(record); else func_800322A8(record, (s8)f0E, 0), f0D = 0. */
void func_801138A0(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 v[4];
    SVECTOR *rec_pos;

    PS1_RESIDUE(v[3]); /* Camera_move_start_scene_hold's helper copies four words; the fourth is stack residue on the PS1 */
    if (D_800B5334 == PS1_A(r)) {
        rec_pos = (SVECTOR *)&r->pos;
        D_800B5334 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x80;
        /* codegen: the coordinates are read through s16 views of the members (plain member reads are scheduled above the flag stores) */
        v[0] = *(s16 *)&r->f180[0].vx;
        v[1] = *(s16 *)&r->f180[0].vy - 0x20;
        v[2] = *(s16 *)&r->f180[0].vz;
        Camera_move_start_scene_hold(v, 0x100, func_80031198((SVECTOR *)&pl->pos, rec_pos) + 0x800, D_800A396C);
        func_800322A8((u8 *)r, 1, 0);
        D_8012BA88 = func_80031198(rec_pos, (SVECTOR *)&pl->pos);
        r->f08 = 2;
        return;
    }
    if (r->f0D == 0) {
        func_80032488(r);
        return;
    }
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* func_8002FEA4(record, f44, 0, 0). When f0D is 0: func_80032488(record). Else func_800322A8(record, (s8)f0E, 0), f0D = 0. */
void func_801139B8(StgRec *r) {
    func_8002FEA4((u8 *)r, r->f44, 0, 0);
    if (r->f0D == 0) {
        func_80032488(r);
        return;
    }
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
}

/* Same initialisation as func_80113784 but without the f09 = 0 store: ORs 2 into f00, func_8002F9C4(record, NULL), f10 =
 * &D_80125440, f158 = 0x01D701D7, the word at +0x15C = 0x1D7, f15E = 0x4210, rot.x and rot.z = 0, fix = pos << 16 per axis, pos2, rot2
 * and fix2 = copies of pos, rot and fix, f78, f44, f46, f48, f4C, f4E, f50 = 0, f64 = 0x80, func_800322A8(record, (s8)f0E, 0),
 * f0D = 0, f08 += 1. */
#ifdef NON_MATCHING
void func_80113A1C(StgRec *r) {
    StgMove *m = (StgMove *)r;

    r->f00 |= 2;
    func_8002F9C4((u8 *)r, NULL);
    r->f10 = PS1_A(D_80125440);
    r->f158 = 0x01D701D7;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x1D7; /* PS1-layout: a word over f15C and f15E */
    m->rot.x = 0;
    m->rot.z = 0;
    r->f78 = 0;
    r->f44 = 0;
    r->f46 = 0;
    /* matching: m->pos.x/y/z are read twice (fix and pos2); caching them in locals changes 35-60 lines and shrinks 280 -> 276 B */
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    m->pos2.y = m->pos.y;
    r->f15E = 0x4210;
    /* matching: m->pos.z is read twice as well (cached in a local: 35 differing lines, 280 -> 276 B) */
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.z = m->pos.z;
    m->rot2.x = m->rot.x;
    m->rot2.y = m->rot.y;
    m->rot2.z = m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = m->pos.x;
    r->f48 = 0;
    r->f4C = 0;
    r->f4E = 0;
    r->f50 = 0;
    r->f64 = 0x80;
    func_800322A8((u8 *)r, (s8)r->f0E, 0);
    r->f0D = 0;
    r->f08 = r->f08 + 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011335C", func_80113A1C);
#endif

/* t = func_80031D5C(D_8012BA88, f56, f64); f56 = (f56 + t) & 0xFFF. Once t is 0 and func_8003A13C() is 0:
 * func_80063BC8(record + 0x14, 1, 0, f0C), func_800322A8(record, 8, 0), f09 = 1, f08 += 1. Else func_80032488(record). */
void func_80113B34(StgRec *r) {
    s16 temp_v0;

    temp_v0 = func_80031D5C((s32) D_8012BA88, (s32) r->f56, (s32) r->f64);
    r->f56 = ((u16) r->f56 + temp_v0) & 0xFFF;
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_80063BC8((s32)PS1_A((u8 *)r + 0x14), 1, 0, (s32) r->f0C); /* PS1-layout: the address of pos (+0x14) passed to func_80063BC8 as a byte pointer */
        func_800322A8((u8 *)r, 8, 0);
        r->f09 = 1;
        r->f08 += 1;
        return;
    }
    func_80032488(r);
}

/* When D_800987B0[0] is 0: Camera_move_end_scene_restore(), func_800322A8(record, 1, 0), f08 += 1. Else func_80032488(record). */
void func_80113BDC(StgRec *r) {
    if (D_800987B0[0] == 0) {
        Camera_move_end_scene_restore();
        func_800322A8((u8 *)r, 1, 0);
        r->f08 = r->f08 + 1;
        return;
    }
    func_80032488(r);
}

/* t = func_80031D5C(f5E, f56, f64); f56 = (f56 + t) & 0xFFF. When t is 0 and func_8003A13C() is 0: func_800322A8(record, 0, 0),
 * f09 = 0, D_800B526D &= 0x7F, Player_work f00 |= 2, f08 = 1. Else func_80032488(record). */
void func_80113C40(StgRec *r) {
    s16 temp_v0;
    PL_WORK *pl;

    temp_v0 = func_80031D5C(r->f5E, r->f56, r->f64);
    r->f56 = (s16)(((u16)r->f56 + temp_v0) & 0xFFF);
    pl = (PL_WORK *)D_800B51B0;
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_800322A8((u8 *)r, 0, 0);
        r->f09 = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        r->f08 = 1;
        return;
    }
    func_80032488(r);
}

extern u32 D_8012544C[];

/* An outer handler (ObjCall): the record is viewed in place; a StgRec * local copied from the parameter gives 12 differing lines, size 252 vs 240 B. */
/* Per-frame step of a stage object (an outer ObjCall handler; the kind of object is not shown by the code): saves the previous
 * position, fixed-point position and rotation (pos2, fix2, rot2), runs the state handler D_8012544C[f08], calls func_8002C8CC
 * with 0x30 and 0x200 when f00 bit 1 is set, and after the first frame (state 0, which only sets state to 1) calls
 * func_80032488 each frame. */
void func_80113CF4(ObjHdr *obj) {
    StgMove *m = (StgMove *)obj;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    PS1_FN(StgFn, D_8012544C[((StgRec *)obj)->f08])((StgRec *)obj);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
    if (((StgRec *)obj)->state != 0) {
        func_80032488((StgRec *)obj);
        return;
    }
    ((StgRec *)obj)->state = ((StgRec *)obj)->state + 1;
}

/* Initialises the record: f64 = 0x80, ORs 2 into f00, func_8002F9C4(record, NULL), f158 = 0x02000200, the word at +0x15C = 0x200,
 * f15E = 0x4210, pos.y = func_80048E6C(record) and f20 = pos.y << 16, f78 = &D_80125458, f6E, fB0, fB2, f10, f54, f58 and the words
 * at +0x44 and +0x48 = 0, f08 = 1, f09 = 0, state and f0B = 0, func_800322A8(record, 2, 0). */
#ifdef NON_MATCHING
void func_80113DE4(StgRec *r) {
    s32 h;
    /* unused frame slot shared with the sibling functions func_801141EC, func_8011D2B4, func_8011D720 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: 16 bytes of locals in the original (frame 0x28) */

    r->f64 = 0x80;
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, NULL);
    r->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)r + 0x15C) = 0x200; /* PS1-layout */
    r->f15E = 0x4210;
    h = func_80048E6C((u8 *)r);
    r->pos.y = h;
    r->f20 = h * 0x10000;
    r->f78 = PS1_A(D_80125458);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = 0;
    r->f54 = 0;
    r->f58 = 0;
    *(s32 *)((u8 *)r + 0x44) = 0; /* PS1-layout */
    *(s32 *)((u8 *)r + 0x48) = 0; /* PS1-layout */
    r->f08 = 1;
    r->f09 = 0;
    ((StgStateHw *)r)->state_f0B = 0;
    func_800322A8((u8 *)r, 2, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011335C", func_80113DE4);
#endif
