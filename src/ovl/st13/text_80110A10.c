#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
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
void func_8010D718(u8 *);
void func_80031988(u8 *arg0);
s16 func_8010B82C(StgRec *, s32);
void func_80053A30(void);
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
void func_80100B70(StgRec *arg0);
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
void func_80101D1C(u8 *arg0);
extern u32 D_80117540[];
void func_80101D3C(StgRec *arg0);
void func_80102D70(StgRec *arg0, StgFx *arg1);
void func_80102DC8(StgRec *arg0, StgFx *arg1);
extern u32 D_80117590[];
void func_80102E04(StgRec *arg0);
void func_80103798(u8 *arg0);
extern u32 D_801175AC[];
void func_801037B8(StgRec *arg0);
void func_80103DF4(StgRec *);
void func_80103E30(StgRec *);
void func_80103DB4(StgRec *arg0);
void func_801041CC(StgRec *);
void func_80104240(StgRec *);
void func_8010418C(StgRec *arg0);
void func_801043A8(StgRec *);
void func_80104470(StgRec *);
void func_80104368(StgRec *arg0);
void func_801045F8(u8 *arg0);
extern u32 D_80117630[];
void func_80104618(StgRec *arg0);
void func_80104A2C(StgFx *arg0);
extern u32 D_80117660[];
void func_80104AF0(StgFx *arg0);
extern u32 D_80117664[];
void func_80104B2C(StgRec *arg0);
extern u32 D_80117670[];
void func_80104F54(StgRec *arg0);
extern u32 D_80117720[];
void func_801059E4(StgFx *arg0);
extern u32 D_80117740[];
void func_80105A20(StgRec *arg0);
void func_80105EF4(u8 *arg0);
extern u32 D_80117764[];
void func_801068E4(StgRec *arg0);
extern u32 D_80117770[];
void func_801069B8(StgRec *arg0);
void func_801069F4(u8 *arg0);
void func_80106DD4(StgRec *arg0);
void func_80106E10(void);
extern u32 D_80117784[];
void func_80106F6C(StgRec *arg0);
void func_8010710C(void);
void func_80107114(StgRec *arg0);
void func_80107134(void);
void func_80107318(StgRec *);
void func_80107338(StgRec *);
void func_801078B4(u8 *arg0);
extern u32 D_80117838[];
void func_80107DA0(StgRec *arg0);
void func_80108824(StgRec *arg0);
extern u32 D_80118208[];
void func_80108F14(StgRec *arg0);
void func_801092CC(u8 *arg0);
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
void func_8010976C(u8 *arg0);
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
void func_8010A05C(u8 *arg0);
void func_8010A084(StgRec *arg0);
void func_8010A12C(StgRec *arg0);
extern u32 D_80118380[];
void func_8010A1B8(StgRec *arg0);
void func_8010A1F4(StgRec *arg0);
void func_8010A618(u8 *arg0);
void func_8010A640(StgRec *arg0);
void func_8010A6E8(StgRec *arg0);
void func_8010A74C(StgRec *arg0);
extern u32 D_801183EC[];
void func_8010A79C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_8010A7D8(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0;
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
void func_8010ED4C(u8 *arg0);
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

void func_80110D6C(StgRec *arg0) {
    u32 temp_v0;
    u32 temp_v1;

    temp_v0 = func_80030254(D_800B51B0, arg0);
    temp_v1 = arg0->f09;
    *(u32 *)((u8 *)arg0 + 0x350) = temp_v0; /* PS1-layout */
    switch (temp_v1) {
    case 0:
        if (temp_v0 < 0x12C) {
            func_800322A8((u8 *)arg0, 4, 0);
            arg0->f0B = 0;
            arg0->f09 = arg0->f09 + 1;
        }
        return;
    case 1:
        if (arg0->fA7 < 0) {
            func_800322A8((u8 *)arg0, 0, 0);
            arg0->f08 = 1;
            arg0->f09 = 0;
            arg0->f0B = 0;
        }
        break;
    }
}

extern s8 Game_stage[];

void func_80110E1C(StgRec *arg0) {
    PL_WORK *pl;
    s16 turn = 0; /* a halfword angle step that is always 0 here; as s32 the code changes by 35 lines and shrinks 472 -> 460 B */
    u32 mode = arg0->f09;

    pl = (PL_WORK *)D_800B51B0;
    switch (mode) {
    case 0:
        if ((u8)arg0->fAC != 3) {
            func_800322A8((u8 *)arg0, 0, 0);
            arg0->f0B = 0;
            arg0->f09++;
        }
        /* fallthrough */
    case 1:
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        if (turn == 0 && func_8003A13C() == 0) {
            func_80053A08(0, arg0->f0C);
            arg0->f09++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* f0C is read twice (cached in a local the code differs by 56 lines) */
        if (Game_stage[0] == 0x12 && arg0->f0C == 0 && (D_80098A58 & 0xFF) == 0) {
                arg0->f09 = 0x14;
            } else {
                arg0->f09++;
            }
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            if ((u8)arg0->fAC != 3) {
                arg0->f08 = 1;
                arg0->f09 = 0;
            }
        }
        break;
    case 20:
        arg0->f00 &= 0xFD;
        arg0->f09++;
        break;
    case 3:
    case 21:
        Camera_move_end_scene_restore();
        arg0->f09++;
        break;
    case 22:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            func_8001DA8C(0x238);
            pl->f00 |= 2;
            func_80031824((u8 *)arg0);
        }
        break;
    }
}

void func_80110FF4(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text_80110A10", func_80111004);

s32 func_80042238(u8 *);
void func_80042314(u8 *);
extern s16 D_80098A72;

void func_80111230(StgRec *arg0) {
    PL_WORK *pl;
    StgTail348 *t = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    u16 n; /* a halfword countdown: as u32 or s32 the code differs by 1 line (the halfword is tested with sll 16 in the original) */
    u32 mode = arg0->f09;

    pl = (PL_WORK *)D_800B51B0;
    switch (mode) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout */
            arg0->f09++;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        arg0->f09++;
        /* fallthrough */
    case 2:
        if (D_80098A72 == 0) {
            func_80063BC8(PS1_A(&arg0->pos), 2, 0, 5);
            arg0->f44 = 0x200;
            arg0->f56 = 0xA8C;
            arg0->f00 |= 2;
            t->f4 = 0xB4;
            ((StgMove *)arg0)->pos = pl->pos;
            ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
            *(StgPos *)((u8 *)t + 0x24) = ((StgMove *)arg0)->pos2; /* PS1-layout */
            ((StgMove *)arg0)->fix = pl->fix;
            ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
            arg0->pos.y -= 0x32;
            arg0->f09++;
        }
        break;
    case 3:
        n = t->f4 - 1;
        t->f4 = n;
        if (((u32)n << 16) == 0) {
            arg0->f09++;
        }
        /* fallthrough */
    case 4:
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        func_801115A8(arg0, func_8004B414((u8 *)arg0));
        if (D_800987B0 == 0) {
            func_80042314((u8 *)pl);
            pl->f00 |= 2;
            func_8001DA8C(0x239);
            arg0->f08 = 1;
            arg0->f09 = 0;
        }
        break;
    }
}

void func_80111474(StgRec *arg0, u32 arg1) {
    s32 temp_v0;
    s32 var_v1;

    var_v1 = (u16)arg0->f66;
    if (arg1 == 0) {
        var_v1 = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        if (arg1 & 0x500) {
            var_v1 = 0x10;
        }
        if (arg1 & 0xA00) {
            temp_v0 = (s16)var_v1;
            var_v1 = -temp_v0;
        }
    }
    arg0->f66 = var_v1;
}

extern s32 D_80118D1C[4];
s32 func_801114F0(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *sel;

    sel = PS1_P(StgRec, ((PL_WORK *)D_800B51B0)->f184);
    if (((PL_WORK *)D_800B51B0)->f184 == PS1_A(arg0)) {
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
void func_801115A8(StgRec *arg0, u32 arg1) {
    s32 h = func_80048E6C((u8 *)arg0);
    u16 d;
    s16 y;

    if (!(arg1 & 0x1000)) {
        d = arg0->f46 + 4;
        y = arg0->pos.y + d;
        arg0->pos.y = y;
        arg0->f46 = d;
        if (y > (s16) h) {
            goto reset;
        }
    } else {
reset:
        arg0->pos.y = h;
        arg0->f46 = 0;
    }
    arg0->f20 = arg0->pos.y * 0x10000;
}

void func_80111634(StgRec *arg0, s32 arg1) {
    u16 n;
    s32 r;

    if (arg1 != 0) {
        n = arg0->sub.flags + 1;
        arg0->sub.flags = n;
        if ((u32)n >= 0x3D) {
            arg0->sub.flags = 0;
            r = (rand() & 0x3F) + 0x7D0;
            arg0->f09 = 0x14;
            *(s16 *)((u8 *)arg0 + 0x34A) = (s16)(((u16)arg0->f56 + r) & 0xFFF); /* PS1-layout */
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

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text_80110A10", func_80111814);

INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text_80110A10", func_801119CC);
