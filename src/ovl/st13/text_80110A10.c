#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "ovl/stgsteer.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "bearing.h"
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
void func_8010D718(StgRec *arg0);
void func_80031988(u8 *arg0);
s16 func_8010B82C(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80101B84(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
extern u8 D_8011607C[];
extern u8 D_8011621C[];
extern u8 D_80116264[];
extern u8 D_801162B4[];
extern u8 D_80116304[];
extern u8 D_8011638C[];
void func_801002E8(void);
void func_801007D0(TitleCtl *);
void func_80100800(TitleCtl *);
void func_8001DF10(void *);
extern u8 D_80117294[];
void func_80100808(TitleCtl *);
void func_80100988(void);
extern s32 D_8011729C;
void func_80100854(TitleCtl *);
s32 func_80100968(TitleCtl *);
void func_8001DCD0(u32 arg0);
extern u32 D_80117500[];
void func_80100B70(ObjHdr *arg0);
void func_80101174(StgRec *);
void func_801011FC(StgRec *);
void func_80101134(StgRec *arg0);
void func_8010127C(StgRec *);
void func_801012E8(StgRec *);
void func_8010123C(StgRec *arg0);
void func_8010160C(StgRec *);
void func_8010185C(StgRec *);
void func_801018E4(StgRec *);
void func_8010181C(StgRec *arg0);
extern u32 D_80117534[];
void func_80101938(StgRec *arg0);
void func_80101BD8(u8 *arg0);
void func_80101D1C(StgRec *arg0);
extern u32 D_80117540[];
void func_80101D3C(ObjHdr *arg0);
void func_80102D70(StgRec *arg0, StgFx *arg1);
void func_80102DC8(StgRec *arg0, StgFx *arg1);
extern u32 D_80117590[];
void func_80102E04(ObjHdr *arg0);
void func_80103798(StgRec *arg0);
extern u32 D_801175AC[];
void func_801037B8(ObjHdr *arg0);
void func_80103DF4(StgRec *);
void func_80103E30(StgRec *);
void func_80103DB4(StgRec *arg0);
void func_801041CC(StgRec *);
void func_80104240(StgRec *);
void func_8010418C(StgRec *arg0);
void func_801043A8(StgRec *);
void func_80104470(StgRec *);
void func_80104368(StgRec *arg0);
void func_801045F8(StgRec *arg0);
extern u32 D_80117630[];
void func_80104618(ObjHdr *arg0);
void func_80104A2C(StgRec *arg0);
extern u32 D_80117660[];
void func_80104AF0(ObjHdr *arg0);
extern u32 D_80117664[];
void func_80104B2C(StgFx *arg0);
extern u32 D_80117670[];
void func_80104F54(ObjHdr *arg0);
extern u32 D_80117720[];
void func_801059E4(ObjHdr *arg0);
extern u32 D_80117740[];
void func_80105A20(StgFx *arg0);
void func_80105EF4(StgRec *arg0);
extern u32 D_80117764[];
void func_801068E4(StgFx *arg0);
extern u32 D_80117770[];
void func_801069B8(StgRec *arg0);
void func_801069F4(StgRec *arg0);
void func_80106DD4(StgFx *arg0);
void func_80106E10(StgFx *arg0);
extern u32 D_80117784[];
void func_80106F6C(StgRec *arg0);
void func_8010710C(StgRec *arg0);
void func_80107114(StgRec *arg0);
void func_80107134(StgFx *arg0);
void func_80107318(StgRec *);
void func_80107338(StgRec *);
void func_801078B4(u8 *arg0);
extern u32 D_80117838[];
void func_80107DA0(ObjHdr *arg0);
void func_80108824(StgRec *arg0);
extern u32 D_80118208[];
void func_80108F14(ObjHdr *arg0);
void func_801092CC(StgRec *arg0);
extern u32 D_80118238[];
void func_801092EC(StgRec *arg0);
extern u8 D_80118248[][16];
s32 func_8010B7DC(s32);
void func_80109328(StgRec *arg0);
s32 func_8010B73C(s32);
void func_80109398(StgRec *arg0);
void func_8010940C(StgRec *arg0);
void func_80109474(StgRec *arg0);
extern u32 D_80118288[];
void func_80109490(StgRec *arg0);
void func_801094CC(StgRec *arg0);
extern u8 D_801182F4[][16];
extern u8 D_801182B4[];
s32 func_8010B7EC(u8);
extern u8 D_80118314[];
void func_80109524(StgRec *arg0);
u8 func_8010B87C(StgRec *, s32, s32);
void func_80109688(StgRec *arg0);
void func_8010976C(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80109794(StgRec *arg0);
void func_80109810(StgRec *arg0);
void func_8010988C(StgRec *arg0);
void func_801098F0(StgRec *arg0);
void func_801099D8(StgRec *arg0);
void func_80109A94(StgRec *arg0);
void func_80109B38(StgRec *arg0);
extern u32 D_80118324[];
void func_80109B7C(StgRec *arg0);
void func_80109BB8(StgRec *arg0);
extern u8 D_80118350[][16];
extern u8 D_80118340[];
void func_80109BEC(StgRec *arg0);
void func_8010A05C(StgRec *arg0);
void func_8010A084(StgRec *arg0);
void func_8010A12C(StgRec *arg0);
extern u32 D_80118380[];
void func_8010A1B8(StgRec *arg0);
void func_8010A1F4(StgRec *arg0);
void func_8010A618(StgRec *arg0);
void func_8010A640(StgRec *arg0);
void func_8010A6E8(StgRec *arg0);
void func_8010A74C(StgRec *arg0);
extern u32 D_801183EC[];
void func_8010A79C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_8010A7D8(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_8010A8C4(StgRec *arg0);
void func_8010A998(StgRec *arg0);
u8 func_8010AA3C(StgRec *);
void func_8010AAC0(StgRec *arg0);
extern u32 D_801183FC[];
void func_8010AB84(StgRec *arg0);
void func_8010ABC0(StgRec *arg0);
void func_8010ACAC(StgRec *arg0);
void func_8010AD80(StgRec *arg0);
extern u32 D_80118408[];
void func_8010AE44(StgRec *arg0);
void func_8010AE80(StgRec *arg0);
void func_8010AFD4(StgRec *arg0);
void func_8010B024(StgRec *arg0);
extern u32 D_80118420[];
void func_8010B088(StgRec *arg0);
u32 func_8003A13C(void);
void func_8010B224(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_8010B2AC(StgRec *arg0);
void func_8010B364(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010B3BC(StgRec *arg0);
extern u32 D_80118434[];
void func_8010B490(StgRec *arg0);
void func_8010B4CC(StgRec *arg0);
void func_8010B5B4(StgRec *arg0);
void func_8010B634(StgRec *arg0);
void func_8010B6D4(StgRec *arg0);
s32 func_8010B73C(s32 arg0);
s32 func_8010B7DC(s32 arg0);
s32 func_8010B7EC(u8 arg0);
extern u8 D_8011818C[];
s16 func_8010B82C(StgRec *arg0, s32 arg1);
void func_8010C400(StgRec *arg0);
void func_8010D3E8(StgRec *arg0);
void func_8010D85C(StgRec *arg0);
void func_8010DEC0(StgRec *arg0);
extern u32 D_801184E4[];
void func_8010E048(StgRec *arg0);
void func_8010E12C(StgRec *arg0);
void func_8010E148(StgRec *arg0);
void func_8010E170(StgRec *arg0);
void func_8010E6E8(StgRec *arg0);
void func_8010ED4C(StgRec *arg0);
extern u32 D_80118570[];
void func_8010FB74(StgRec *arg0);
void func_801109F0(StgRec *arg0);
void func_8001E3F0(s32);
s32 func_800302E4(u8 *, u8 *);
s32 func_8004B414(u8 *);
void func_80111474(StgRec *arg0, u32 arg1);
s32 func_801114F0(StgRec *arg0);
s32 func_80030254(u8 *, StgRec *);
void func_800322A8(u8 *, s32, s32);
void func_801115A8(StgRec *arg0, u32 arg1);
void func_80111634(StgRec *arg0, s32 arg1);
s32 func_801116A4(StgRec *r);

/* The per-frame step of a walking stage object (the same handler in six overlays; the object is unknown). It sends the object to state 6 when bit 0x20000000
 * of its flag word (sub->fC) is set and to state 4 when the hit check says so; otherwise it stores the distance to the player (sub->dist) and runs the sub-state f09:
 * 0 draws a random countdown (sub->countdown) and falls into 1, which walks (speed f44 = 0x80 and animation 2 within 300 units of the player, else 0x40 and animation 1),
 * moves the record and reads the hit mask; when the target point sub->target is farther than the byte f0D times 128 it takes sub-state 0xA with a countdown of
 * f0D * 4, else it steers by the heading step f66 and counts the countdown down, at 0 it draws a short new one (1..32) and goes to 2; 2 waits for the animation to
 * end (fA7 < 0), stops it and goes to 3, which counts the countdown down to 0 and returns to 0; 10 turns toward sub->target and goes to 11 when the turn is done; 11 and 15
 * keep walking while the countdown runs; 20 turns toward the heading sub->heading and goes to 1. */
void func_80110A10(StgRec *obj) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 turn;
    u32 hit;
    s8 limit;
    s16 n;

    if (sub->fC & 0x20000000) {
        func_8001E3F0(2);
        obj->f08 = 6;
        obj->f09 = 0;
        return;
    }
    if (func_801114F0(obj) != 0) {
        obj->f08 = 4;
        obj->f09 = 0;
        return;
    }
    sub->dist = func_80030254(D_800B51B0, obj);
    switch (obj->f09) {
    case 0:
        sub->countdown = rand() & 0xFF;
        obj->f09 += 1;
        /* fallthrough */
    case 1:
        if (!(func_801116A4(obj) & 0xFF)) {
            return;
        }
        if (sub->dist < 0x12C) {
            obj->f44 = 0x80;
            if ((u8)obj->fAC != 2) {
                func_800322A8((u8 *)obj, 2, 0);
            }
        } else {
            obj->f44 = 0x40;
            if ((u8)obj->fAC != 1) {
                func_800322A8((u8 *)obj, 1, 0);
            }
        }
        func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
        hit = func_8004B414((u8 *)obj);
        func_801115A8(obj, hit);
        limit = obj->f0D;
        if (limit != 0 && limit < (func_800302E4((u8 *)&obj->pos, (u8 *)&sub->target) >> 7)) {
            obj->f44 = 0x80;
            if ((u8)obj->fAC != 2) {
                func_800322A8((u8 *)obj, 2, 0);
            }
            sub->countdown = (s32)((u32)(u8)obj->f0D << 0x18) >> 0x16; /* the signed byte times 4 as shifts; the plain (s8)obj->f0D * 4 changes the code (36 listing lines, the function size) */
            obj->f09 = 0xA;
        } else {
            func_80111474(obj, hit);
            obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
            func_80111634(obj, hit);
            if (obj->f46 == 0) {
                if (sub->countdown == 0) {
                    obj->f09 += 1;
                    sub->countdown = (rand() & 0x1F) + 1;
                    return;
                }
                sub->countdown = sub->countdown - 1;
            }
        }
        break;
    case 2:
        if (obj->fA7 < 0) {
            func_800322A8((u8 *)obj, 0, 0);
            obj->f44 = 0;
            obj->f46 = 0;
            obj->f09 += 1;
        }
    case 3:
        sub->countdown = sub->countdown - 1;
        if (sub->countdown == 0) {
            obj->f09 = 0;
        }
        break;
    case 10:
        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&sub->target, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 11:
        if (!(func_801116A4(obj) & 0xFF)) {
            break;
        }
    case 15:
        func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
        func_801115A8(obj, func_8004B414((u8 *)obj));
        sub->countdown = sub->countdown - 1;
        if (sub->countdown == 0) {
            obj->f09 = 0;
        }
        break;
    case 20:
        n = func_80031D5C(sub->heading, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + n) & 0xFFF;
        if (n == 0) {
            obj->f09 = 1;
        }
        break;
    }
}

/* Stores d = func_80030254(Player_work, record) in the word at +0x350. With f09 0: when d < 0x12C,
 * func_800322A8(record, 4, 0), f0B = 0, f09 += 1. With f09 1: when (s8)fA7 < 0,
 * func_800322A8(record, 0, 0), f08 = 1, f09 = 0, f0B = 0. */
void func_80110D6C(StgRec *rec) {
    u32 temp_v0;
    u32 temp_v1;

    temp_v0 = func_80030254(D_800B51B0, rec);
    temp_v1 = rec->f09;
    *(u32 *)((u8 *)rec + 0x350) = temp_v0; /* PS1-layout */
    switch (temp_v1) {
    case 0:
        if (temp_v0 < 0x12C) {
            func_800322A8((u8 *)rec, 4, 0);
            rec->f0B = 0;
            rec->f09 = rec->f09 + 1;
        }
        return;
    case 1:
        if (rec->fA7 < 0) {
            func_800322A8((u8 *)rec, 0, 0);
            rec->f08 = 1;
            rec->f09 = 0;
            rec->f0B = 0;
        }
        break;
    }
}

extern s8 Game_stage[];

/* Advance the stage-intro state, coordinate the scene camera and update player control.
 * The PC form is checked against the family asm model in st12_func_80105DA0. */
#ifdef NON_MATCHING
void func_80110E1C(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f09) {
    case 0:
        if ((u8)rec->fAC != 3) { /* unsigned byte load (lbu) */
            func_800322A8((u8 *)rec, 0, 0);
            rec->f0B = 0;
            rec->f09++;
        }
        /* fallthrough */
    case 1:
        rec->f56 &= 0xFFF;
        if (func_8003A13C() == 0) {
            func_80053A08(0, rec->f0C);
            rec->f09++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (Game_stage[0] == 0x12 && rec->f0C == 0 && !(D_80098A58 & 0xFF)) {
                rec->f09 = 0x14;
            } else {
                rec->f09++;
            }
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            if ((u8)rec->fAC != 3) {
                rec->f08 = 1;
                rec->f09 = 0;
            }
        }
        break;
    case 20:
        rec->f00 &= 0xFD;
        rec->f09++;
        break;
    case 3:
    case 21:
        Camera_move_end_scene_restore();
        rec->f09++;
        break;
    case 22:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            func_8001DA8C(0x238);
            pl->f00 |= 2;
            func_80031824((u8 *)rec);
        }
        break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text_80110A10", func_80110E1C);
#endif

/* f08 = 1, f09 = 0. */
void func_80110FF4(StgRec *rec) {
    rec->f08 = 1;
    rec->f09 = 0;
}

extern s16 D_800B5206[];
/* Actor state machine (state 0: init, then 1): while the sub-record flag 0x2000000 is set it snaps the position back and stops;
 * else it moves by f44, slows f44 by the decay at sub+0x1C, snaps the position back when it is over 0x1000 from the target,
 * and resets to state 0 when fA7 < 0. Calls func_8002FEA4, func_8004B414, func_8004AC8C, func_800302E4, func_801115A8.
 * The same function as st10's func_8010925C (identical asm: tools/families.py). */
void func_80111004(StgRec *rec) {
    StgSteerSub *sub = (StgSteerSub *)((u8 *)rec + 0x348); /* PS1-layout */
    u32 contact;
    /* NEEDED s16: the fields are s16 (lh); as s32 speed/decel cost 16 and 19 differing lines (556 -> 552 B) */
    s16 speed;
    s16 decel;

    switch (rec->f09) {
    case 0:
        rec->f56 = D_800B5206[0];
        rec->f44 = rec->f46 = 0x200;
        sub->f1C = 0x18;
        rec->f368 = 0;
        rec->f366 = 0;
        func_800322A8((u8 *)rec, 4, 0);
        rec->f0B = 0;
        rec->f09 += 1;
        /* fallthrough */
    case 1:
        if (sub->fC & 0x2000000) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            if ((u8)rec->fAC != 0) {
                func_800322A8((u8 *)rec, 0, 0);
                rec->f0B = 0;
            }
            break;
        }
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        contact = func_8004B414((u8 *)rec);
        if (contact != 0) {
            func_8004AC8C((SVECTOR *)((u8 *)rec + 0x44) /* PS1-layout */, contact);
        }
        speed = rec->f44;
        decel = sub->f1C;
        if ((speed >= 0 ? speed : -speed) <= (decel >= 0 ? decel : -decel)) {
            sub->f1C = 0;
            rec->f44 = 0;
        } else {
            rec->f44 = speed >= 0 ? speed - decel : speed + decel;
        }
        if (func_800302E4((u8 *)&rec->pos, (u8 *)&sub->target) > 0x1000) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
        }
        func_801115A8(rec, contact);
        if (rec->fA7 < 0) {
            func_800322A8((u8 *)rec, 0, 0);
            rec->f44 = rec->f46 = rec->f48 = 0;
            rec->f08 = 1;
            rec->f09 = 0;
            rec->f0B = 0;
        }
        break;
    }
}

s32 func_80042238(u8 *);
extern s16 D_80098A72;
void func_80042314(u8 *);
/* The same function as st08's func_8010912C (identical asm: tools/families.py). */
void func_80111230(StgRec *rec) {
    PL_WORK *pl;
    StgTail348 *sub;
    s32 mode = rec->f09; /* read before pl and sub are set: the original loads the mode first (identical code needs this order) */
    s32 timer;
    u8 next; /* narrow local kept: widening it changes 4 lines (the state and the position are loaded in the other order) */

    sub = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    switch (mode) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout */
            rec->f09 = rec->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        rec->f09 = rec->f09 + 1;
        /* fallthrough */
    case 2:
        if (D_80098A72 == 0) {
            func_80063BC8((s32)PS1_A((u8 *)rec + 0x14) /* PS1-layout */, 2, 0, 5);
            rec->f44 = 0x200;
            rec->f56 = 0xA8C;
            rec->f00 |= 2;
            sub->f4 = 0xB4;
            ((StgMove *)rec)->pos = pl->pos;
            ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
            *(StgPos *)((u8 *)sub + 0x24) = ((StgMove *)rec)->pos2; /* PS1-layout */
            ((StgMove *)rec)->fix = pl->fix;
            ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
            next = rec->f09 + 1;
            rec->pos.y = rec->pos.y - 0x32;
            rec->f09 = next;
        }
        break;
    case 3:
        timer = (u16)sub->f4 - 1;
        sub->f4 = timer;
        if (((u32)timer << 16) == 0) { /* the halfword test the original does (sll 16), not a plain compare */
            rec->f09 = rec->f09 + 1;
        }
        /* fallthrough */
    case 4:
        func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
        func_801115A8(rec, func_8004B414((u8 *)rec));
        if (D_800987B0[0] == 0) {
            func_80042314((u8 *)pl);
            pl->f00 |= 2;
            func_8001DA8C(0x239U);
            rec->f08 = 1;
            rec->f09 = 0;
        }
        break;
    }
}

/* Sets f66. With arg1 == 0: ((rand() * the halfword at scratchpad 0x2) & 0xF) - 8, times 4.
 * Otherwise starts from the old f66, becomes 0x10 when mask 0x500 of arg1 is set, then is negated
 * (as an s16) when mask 0xA00 is set. */
void func_80111474(StgRec *rec, u32 arg1) {
    s32 temp_v0;
    s32 var_v1;

    /* matching form: the `(u16)` cast (without it: 1 differing line, same size) */
    var_v1 = (u16)rec->f66;
    if (arg1 == 0) {
        var_v1 = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        if (arg1 & 0x500) {
            var_v1 = 0x10;
        }
        if (arg1 & 0xA00) {
            /* matching form: the `(s16)` cast (without it: 4 differing lines, 124 -> 120 B) */
            temp_v0 = (s16)var_v1;
            var_v1 = -temp_v0;
        }
    }
    rec->f66 = var_v1;
}

extern s32 D_80118D1C[4];
/* When the player's f184 equals this record's address: clears mask 0x02 of pl->f00, sets mask 0x40
 * of pl->fBD, clears pl->f184, loads D_80118D1C with (f180 vx, f180 vy - 0x20, f180 vz) of that
 * record, calls Camera_move_start_scene_hold(D_80118D1C, 0x100, func_80031198(player pos, record
 * pos) + 0x800, D_800A396C) and returns 1. Otherwise returns 0. */
s32 func_801114F0(StgRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *sel;

    sel = PS1_P(StgRec, ((PL_WORK *)D_800B51B0)->f184);
    if (((PL_WORK *)D_800B51B0)->f184 == PS1_A(rec)) {
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        ((PL_WORK *)D_800B51B0)->f184 = 0;
        /* codegen: the target point is read through plain halfword views (not the struct member), so the loads stay after the store to the player's f184 as in the original */
        D_80118D1C[0] = *(s16 *)((u8 *)sel + 0x180); /* PS1-layout */
        D_80118D1C[1] = *(s16 *)((u8 *)sel + 0x182) - 0x20; /* PS1-layout */
        D_80118D1C[2] = *(s16 *)((u8 *)sel + 0x184); /* PS1-layout */
        Camera_move_start_scene_hold(D_80118D1C, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&sel->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

s32 func_80048E6C(u8 *rec);
/* h = func_80048E6C(record). When mask 0x1000 of arg1 is clear: f46 += 4 and pos.y += f46, and if
 * the new pos.y is above (s16)h it is reset as below. When the mask is set (or on that reset):
 * pos.y = h, f46 = 0. Then f20 = pos.y * 0x10000. */
void func_801115A8(StgRec *rec, u32 arg1) {
    s32 h = func_80048E6C((u8 *)rec);
    /* matching form: u16 `d` (as u32 or s32: 1 differing line, same size); s16 `y` (as s32: 16 differing lines, 140 -> 132 B) */
    u16 d;
    s16 y;

    if (!(arg1 & 0x1000)) {
        d = rec->f46 + 4;
        y = rec->pos.y + d;
        rec->pos.y = y;
        rec->f46 = d;
        if (y > (s16) h) {
            goto reset;
        }
    } else {
reset:
        rec->pos.y = h;
        rec->f46 = 0;
    }
    rec->f20 = rec->pos.y * 0x10000;
}

/* When arg1 is nonzero: sub.flags += 1; once it is >= 0x3D, sub.flags = 0, f09 = 0x14 and the
 * halfword at +0x34A = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
void func_80111634(StgRec *rec, s32 arg1) {
    u16 n;
    s32 r;

    if (arg1 != 0) {
        n = rec->sub.flags + 1;
        rec->sub.flags = n;
        if ((u32)n >= 0x3D) {
            rec->sub.flags = 0;
            r = (rand() & 0x3F) + 0x7D0;
            rec->f09 = 0x14;
            *(s16 *)((u8 *)rec + 0x34A) = (rec->f56 + r) & 0xFFF; /* PS1-layout */
        }
    }
}

typedef struct {
    u32 w[4];
} StgWords4;
PS1_LAYOUT(StgWords4, 0x10);
extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
s32 func_80030418(u8 *, u8 *, s16 *, s32 *);
/* Returns 1 when the word at +0x350 is >= 0x64. Otherwise copies the StgPos at +0x180 to +0xC4,
 * D_800B5274 = the player position at D_800B51C4, calls func_80030418(record, Player_work, {2, 9,
 * 4}, sp10); when mask 0x10 of its result is set returns 1. Else: pos = pos2, copies the 16 bytes
 * at +0x34 to +0x1C; with the byte at +0xAC nonzero func_800322A8(record, 0, 0) and f0B = 0; else
 * f0B += 1 and, at f0B >= 0x3D, func_800322A8(record, 1, 0), f09 = 0x14, the halfword at +0x34A =
 * (f56 + 0x800) & 0xFFF. Returns 0. */
s32 func_801116A4(StgRec *r) {
    s32 sp10[4];
    s16 sp20[3];
    u8 n;

    if (*(u32 *)((u8 *)r + 0x350) /* PS1-layout */ < 0x64) {
        *(StgPos *)((u8 *)r + 0xC4) = *(StgPos *)((u8 *)r + 0x180); /* PS1-layout */
        D_800B5274 = *(StgPos *)D_800B51C4;
        sp20[0] = 2;
        sp20[1] = 9;
        sp20[2] = 4;
        if (!(func_80030418((u8 *)r, D_800B51B0, sp20, sp10) & 0x10)) {
            ((StgMove *)r)->pos = ((StgMove *)r)->pos2;
            *(StgWords4 *)((u8 *)r + 0x1C) = *(StgWords4 *)((u8 *)r + 0x34); /* PS1-layout: a 16-byte block move, four words */
            if (*(u8 *)((u8 *)r + 0xAC) != 0) { /* PS1-layout */
                func_800322A8((u8 *)r, 0, 0);
                r->f0B = 0;
            } else {
                n = r->f0B + 1;
                r->f0B = n;
                if (n >= 0x3D) {
                    func_800322A8((u8 *)r, 1, 0);
                    r->f09 = 0x14;
                    *(s16 *)((u8 *)r + 0x34A) = (r->f56 + 0x800) & 0xFFF; /* PS1-layout */
                }
            }
            return 0;
        }
        return 1;
    }
    return 1;
}

void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_80032304(u8 *, s32, s32);
void func_80032538(void *);
void func_8003346C(u8 *);
s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
extern u32 D_801185D0[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): copies fAC to fAD, saves the previous position,
 * fixed-point position and rotation, sets f15E to 0x4210 and a random halfword at +0x4E2, runs the state handler
 * D_801185D0[f08], restarts the animation when fAC changed (func_80032304) or steps it (func_80032538), copies the extension's
 * halfword +0x38 to scratchpad+0x13C, calls func_8003346C, calls func_8002C8CC with 0x80 when f00 bit 1 is set, and with f00
 * bit 0 and extension flag 8 fires func_800341BC (0x50) from the extension. The extension word +0x14 is cleared every frame.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80111814(ObjHdr *h) {
    /* device: early address held across calls (D7), refused */
    StgRec *obj = (StgRec *)h;
    u8 *ext;
    StgMove *m = (StgMove *)obj;

    obj->fAD = obj->fAC;
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    obj->f15E = 0x4210;
    *(u16 *)((u8 *)obj + 0x4E2) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_801185D0[obj->f08])(obj);
    ext = (u8 *)obj + 0x4E0; /* PS1-layout */
    if (obj->fAD != (u8)obj->fAC) {
        func_80032304((u8 *)obj, (u8)obj->fAC, 0);
    } else {
        func_80032538(obj);
    }
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x13C)) = *(u16 *)(ext + 0x38); /* PS1-layout */
    func_8003346C((u8 *)obj);
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x80, 0x200, 0);
    }
    if ((obj->f00 & 1) && (*(u16 *)ext & 8)) { /* PS1-layout */
        *(StgPos *)(ext + 0xC) = *(StgPos *)&obj->f180[0]; /* PS1-layout */
        func_800341BC(ext + 0xC /* PS1-layout */, 0x50, 0, 0x8000, obj->f01, ext + 0x14 /* PS1-layout */, *(u16 *)(ext + 8) /* PS1-layout */ | 0x05880000, 0x800000, 0);
    }
    *(s32 *)(ext + 0x14) = 0; /* PS1-layout */
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text_80110A10", func_80111814);
#endif

void func_8002F9C4(u8 *, u8 *);
extern u32 D_8009884C;
void func_80036478(u8 *, u8, u32);
extern u8 D_8011860C[];
s32 func_80049448(u8 *);
/* Sets an actor slot up (PS1-layout; the twin of st00's func_80102410 with the group at +0x4E0 and its record at +0x4E4..+0x51E): flag bit 1, size words 0x200, the group's
 * flags 0x2E, func_80036478 on +0x504 with the descriptor byte +0xF of the table D_8009884C (by the byte +2, then the record index +0xD times 16), the group's
 * halfword +0x3C = +0x1A, the halfwords +0x6E, +0xB0, +0xB2 = descriptor byte +8 * 16 (`life`), the state handler row D_8011860C. With the low bits of +3 clear: state 1, mode 1
 * and the height from func_80049448 (also in the group's +0x3E); else on the ground (func_80048E6C), mode 0.
 * The same function as st00's func_8010A844 (identical asm: tools/families.py). */
#ifdef NON_MATCHING
void func_801119CC(StgRec *obj) {
    u8 *grp;
    s32 life;
    s16 height; /* codegen: s16 (s32: 21 differing lines) */
    u32 tbl;
    u32 kind;

    *(u16 *)((u8 *)obj + 0x54) = 0; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0x58) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x64) = 0; /* PS1-layout */
    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    kind = obj->f02;
    *(u32 *)((u8 *)obj + 0x158) = 0x02000200; /* PS1-layout */
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    grp = (u8 *)obj + 0x4E0; /* PS1-layout */
    *(u16 *)grp = 0x2E;
    *(u32 *)(grp + 4) = 0; /* PS1-layout */
    *(u32 *)(grp + 8) = 0; /* PS1-layout */
    tbl = D_8009884C;
    *(u32 *)(grp + 0x14) = 0; /* PS1-layout */
    *(u32 *)(grp + 0x18) = 0; /* PS1-layout */
    /* codegen: obj->f0D is read at each use (cached in a local: 69 differing lines, 388 -> 392 B) */
    func_80036478(grp + 0x24, PS1_P(u8, PS1_P(u32, tbl)[kind])[(s8)obj->f0D * 16 + 0xF], -0x60); /* PS1-layout */
    *(u32 *)(grp + 0x34) = 0; /* PS1-layout */
    *(u32 *)(grp + 0x38) = 0; /* PS1-layout */
    *(u16 *)(grp + 0x3C) = *(u16 *)((u8 *)obj + 0x1A); /* PS1-layout */
    life = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[(s8)obj->f0D * 16 + 8] << 4;
    obj->f78 = PS1_A(D_8011860C);
    obj->f10 = 0;
    *(u16 *)((u8 *)obj + 0x6E) = life; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0xB0) = life; /* PS1-layout */
    *(u16 *)((u8 *)obj + 0xB2) = life; /* PS1-layout */
    if ((obj->f03 & 0x7F) == 0) {
        height = func_80049448((u8 *)obj);
        *(s16 *)(grp + 0x3E) = height; /* PS1-layout */
        ((StgMove *)obj)->pos.y = height;
        ((StgMove *)obj)->fix.y = (u32)(s32)height << 16;
        obj->f08 = 1;
        obj->f09 = 1;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        func_800322A8((u8 *)obj, 1, 0);
    } else {
        height = *(s16 *)(grp + 0x3E) = func_80048E6C((u8 *)obj); /* PS1-layout */
        ((StgMove *)obj)->fix.y = (u32)(s32)height << 16;
        ((StgMove *)obj)->pos.y = height;
        obj->f08 = 1;
        obj->f09 = 0;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        func_800322A8((u8 *)obj, 0, 0);
    }
    obj->f15E = 0x4210;
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text_80110A10", func_801119CC);
#endif
