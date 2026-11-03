#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/stgsteer.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "bearing.h"
#include "stgreq_ids.h"
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
void func_80103AB0(s32);
s32 func_8003648C(void *, u8 *);
void func_8010FB38(StgRec *);
void func_8010FB74(StgRec *);
void func_8010FA58(StgRec *);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8010E820(StgRec *);
s16 func_8010A49C(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_800318D8(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_80114350[];
extern u8 D_801144E4[];
extern u8 D_801144E8[];
extern u8 D_80114568[];
extern u8 D_8011458C[];
extern u8 D_801145E0[];
void func_801004BC(void);
s32 Sce_flag_test(u32);
extern TitleCtl D_800989F8;
extern s8 D_800C1B61[];
extern s8 D_800C1B62[];
extern u32 D_801150E4[];
extern u32 D_80115124[];
typedef s32 TitleFnR(TitleCtl *);
void func_8010089C(void);
void func_8010093C(TitleCtl *h);
void func_80100ECC(TitleCtl *h);
void func_80100F10(TitleCtl *h);
u8 *func_80031418(void);
void func_80101064(TitleCtl *h);
void func_80101114(TitleCtl *h);
void func_80101158(TitleCtl *arg0);
void func_801011AC(TitleCtl *h);
void func_801011F0(TitleCtl *h);
void func_80101234(TitleCtl *h);
void func_80101278(TitleCtl *h);
void func_801012BC(TitleCtl *arg0);
void func_801012C4(TitleCtl *h);
void func_80101308(TitleCtl *h);
void func_8010134C(TitleCtl *h);
void func_80101390(TitleCtl *h);
void func_801013D4(TitleCtl *h);
void func_80101418(TitleCtl *h);
void func_8010145C(TitleCtl *h);
void func_801014A0(TitleCtl *h);
void func_801014E4(TitleCtl *h);
void func_80101528(TitleCtl *h);
void func_8010156C(TitleCtl *h);
void func_801015B0(TitleCtl *h);
void func_801015F4(TitleCtl *h);
void func_80101638(TitleCtl *h);
void func_8010167C(TitleCtl *h);
void func_801016C0(TitleCtl *h);
s32 func_801018F8(TitleCtl *h);
extern u32 D_8011CA70[];
void func_80101B2C(void);
extern u32 D_80115370[];
void func_80101D18(StgRec *arg0);
void func_80103A88(StgHdlRec *arg0);
extern u32 D_801166A8[];
void func_80104328(StgRec *arg0);
extern u32 D_801166B4[];
void func_8010489C(StgRec *arg0);
void func_801048D8(StgHdlRec *arg0);
extern u32 D_80116790[];
void func_80104A74(StgRec *arg0);
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern s8 D_800B51B8;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 D_801166C0[];
extern u8 D_80116768[];
void func_80104AD4(StgHdlRec *arg0);
void func_80104B40(StgHdlRec *arg0);
void func_80104CFC(StgHdlRec *arg0);
extern u32 D_80116860[];
void func_80104EBC(StgRec *arg0);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80116794[];
extern u8 D_801167E8[];
extern u8 D_80116810[];
void func_80104F1C(StgHdlRec *arg0);
void func_80104FB4(StgHdlRec *arg0);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002C8CC(u8 *, s32, s32, s32);
void func_8010D400(StgRec *);
extern u32 D_80116864[];
extern u16 Game_stage;
void func_80105178(StgRec *arg0);
void func_801071E0(StgRec *arg0);
extern u32 D_80116E28[];
void func_80107B84(ObjHdr *h);
void func_80107F3C(StgRec *arg0);
extern u32 D_80116E58[];
void func_80107F5C(StgRec *arg0);
extern u8 D_80116E68[][16];
s32 func_8010A44C(s32);
void func_80107F98(StgRec *arg0);
s32 func_8010A3AC(s32);
void func_80108008(StgRec *arg0);
void func_8010807C(StgRec *arg0);
void func_801080E4(StgRec *arg0);
extern u32 D_80116EA8[];
void func_80108100(StgRec *arg0);
void func_8010813C(StgRec *arg0);
extern u8 D_80116F14[][16];
extern u8 D_80116ED4[];
s32 func_8010A45C(u8);
extern u8 D_80116F34[];
void func_80108194(StgRec *arg0);
u8 func_8010A4EC(StgRec *, s32, s32);
void func_801082F8(StgRec *arg0);
void func_801083DC(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80108404(StgRec *arg0);
void func_80108480(StgRec *arg0);
void func_801084FC(StgRec *arg0);
void func_80108560(StgRec *arg0);
void func_80108648(StgRec *arg0);
void func_80108704(StgRec *arg0);
void func_801087A8(StgRec *arg0);
extern u32 D_80116F44[];
void func_801087EC(StgRec *arg0);
void func_80108828(StgRec *arg0);
extern u8 D_80116F70[][16];
extern u8 D_80116F60[];
void func_8010885C(StgRec *arg0);
void func_80108CCC(StgRec *arg0);
void func_80108CF4(StgRec *arg0);
void func_80108D9C(StgRec *arg0);
extern u32 D_80116FA0[];
void func_80108E28(StgRec *arg0);
void func_80108E64(StgRec *arg0);
void func_80109288(StgRec *arg0);
void func_801092B0(StgRec *arg0);
void func_80109358(StgRec *arg0);
void func_801093BC(StgRec *arg0);
extern u32 D_8011700C[];
void func_8010940C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80109448(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80109534(StgRec *arg0);
void func_80109608(StgRec *arg0);
u8 func_801096AC(StgRec *);
void func_80109730(StgRec *arg0);
extern u32 D_8011701C[];
void func_801097F4(StgRec *arg0);
void func_80109830(StgRec *arg0);
void func_8010991C(StgRec *arg0);
void func_801099F0(StgRec *arg0);
extern u32 D_80117028[];
void func_80109AB4(StgRec *arg0);
void func_80109AF0(StgRec *arg0);
void func_80109C44(StgRec *arg0);
void func_80109C94(StgRec *arg0);
extern u32 D_80117040[];
void func_80109CF8(StgRec *arg0);
u32 func_8003A13C(void);
void func_80109E94(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_80109F1C(StgRec *arg0);
void func_80109FD4(StgRec *arg0);
extern u8 D_800B51BA;
void func_8010A02C(StgRec *arg0);
extern u32 D_80117054[];
void func_8010A100(StgRec *arg0);
void func_8010A13C(StgRec *arg0);
void func_8010A224(StgRec *arg0);
void func_8010A2A4(StgRec *arg0);
extern u32 D_800B5334;
void func_8010A344(StgRec *arg0);
s32 func_8010A3AC(s32 arg0);
s32 func_8010A44C(s32 arg0);
s32 func_8010A45C(u8 arg0);
extern u8 D_80116DAC[];
s16 func_8010A49C(StgRec *arg0, s32 arg1);
extern u32 D_80117060[];
void func_8010A594(ObjHdr *h);
extern u32 D_8011706C[];
void func_80051B68(u8 *, s32, s32, u32);
void func_8010A788(StgRec *arg0);
void func_8010A8D4(StgRec *arg0);
void func_8010A8F4(StgRec *arg0);
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
void func_8001DCD0(u32 arg0);
s32 func_8004B414(u8 *rec);
extern SVECTOR D_801170A4;
extern s16 D_801170A8;
void func_8010AB8C(StgRec *arg0);
extern s32 D_801170AC;
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *rec);
void func_8010B2CC(StgRec *arg0);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80032488(void *rec);
void func_8010B7DC(StgRec *arg0);
s32 func_8001A050(s32, StgPos *);
void func_8010B858(StgRec *arg0);
extern u32 D_801170B8[];
void func_8010B930(ObjHdr *h);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
typedef void StgFnV1(StgRec *, s32);
extern u32 D_801170C4[];
void func_8010B96C(ObjHdr *h);
void func_8010C204(u8 *arg0, u8 arg1);
void func_8010C224(u8 *arg0, u8 arg1);
extern u32 D_801170CC[];
void func_8010C4C4(StgRec *arg0);
extern u32 D_801170E0[];
void func_8010C66C(ObjHdr *h);
extern u32 D_801170EC[];
void func_8010C7E8(StgRec *arg0);
void func_8010C934(StgRec *arg0);
void func_8010C954(StgRec *arg0);
s32 func_8001A050(s32 id, StgPos *pos);
void func_8010CB4C(ObjHdr *arg0);
void func_8010D020(StgRec *arg0);
void func_8010D0B4(StgRec *arg0);
extern u32 D_80117104[];
void func_8010D0F4(ObjHdr *h);
void func_8010D3C4(StgRec *arg0);
extern u32 D_80117140[];
void func_8010D968(ObjHdr *h);
extern u32 D_8011714C[];
void func_8010DAE8(StgRec *arg0);
void func_8010DC34(StgRec *arg0);
void func_8010DC54(StgRec *arg0);
void func_8010DC74(StgRec *arg0);
void func_8010E6C8(StgRec *arg0);
void func_8010E800(StgRec *arg0);
void func_8010E8FC(StgRec *arg0);
void func_8010EC34(StgRec *arg0);
s32 func_8010F734(StgRec *arg0);
void func_8010F6B8(StgRec *arg0, u32 arg1);
void func_8010F7EC(StgRec *arg0, u32 arg1);
void func_8010F878(StgRec *arg0, s32 arg1);
s32 func_8010F8E8(StgRec *r);
void func_8001E3F0(s32);
s32 func_80030254(u8 *, StgRec *);
s32 func_800302E4(u8 *, u8 *);


/* The per-frame step of a walking stage object (the same handler in six overlays; the object is unknown). It sends the object to state 6 when bit 0x20000000
 * of its flag word (sub->fC) is set and to state 4 when the hit check says so; otherwise it stores the distance to the player (sub->dist) and runs the sub-state f09:
 * 0 draws a random countdown (sub->countdown) and falls into 1, which walks (speed f44 = 0x80 and animation 2 within 300 units of the player, else 0x40 and animation 1),
 * moves the record and reads the hit mask; when the target point sub->target is farther than the byte f0D times 128 it takes sub-state 0xA with a countdown of
 * f0D * 4, else it steers by the heading step f66 and counts the countdown down, at 0 it draws a short new one (1..32) and goes to 2; 2 waits for the animation to
 * end (fA7 < 0), stops it and goes to 3, which counts the countdown down to 0 and returns to 0; 10 turns toward sub->target and goes to 11 when the turn is done; 11 and 15
 * keep walking while the countdown runs; 20 turns toward the heading sub->heading and goes to 1. */
void func_8010EC54(StgRec *obj) {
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
    if (func_8010F734(obj) != 0) {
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
        if (!(func_8010F8E8(obj) & 0xFF)) {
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
        func_8010F7EC(obj, hit);
        limit = obj->f0D;
        if (limit != 0 && limit < (func_800302E4((u8 *)&obj->pos, (u8 *)&sub->target) >> 7)) {
            obj->f44 = 0x80;
            if ((u8)obj->fAC != 2) {
                func_800322A8((u8 *)obj, 2, 0);
            }
            sub->countdown = (s32)((u32)(u8)obj->f0D << 0x18) >> 0x16; /* the signed byte times 4 as shifts; the plain (s8)obj->f0D * 4 changes the code (36 listing lines, the function size) */
            obj->f09 = 0xA;
        } else {
            func_8010F6B8(obj, hit);
            obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
            func_8010F878(obj, hit);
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
        if (!(func_8010F8E8(obj) & 0xFF)) {
            break;
        }
    case 15:
        func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
        func_8010F7EC(obj, func_8004B414((u8 *)obj));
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

/* Stores d = func_80030254(player, rec) at +0x350. f09 0: when d < 0x12C: func_800322A8(rec, 4, 0), f0B = 0, f09++. f09 1: when fA7 is negative:
 * func_800322A8(rec, 0, 0), f08 = 1, f09 = 0, f0B = 0. */
void func_8010EFB0(StgRec *arg0) {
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

/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st12_func_80105DA0.c, which runs this function and st12 func_80105DA0, the same asm). The best plain form is 32 bytes short and
 * 50 differing lines (440 B against 472 B): the asm keeps a register that is always 0 in s2, adds it to f56 and tests it (a constant parked in a local, which the lane rules do not accept as MATCHING);
 * farm permuter 15 min x 8 cores: 121,985 iterations, best score 520, nothing at 0 (docs/hard-m7-walkstops1.md).
 *
 * A stage-intro step on the record's state byte f09: state 0 (unless fAC is 3) calls func_800322A8 on the record, clears f0B and steps the state; states 0 and 1 then mask f56 to 12 bits and, once func_8003A13C is 0, call func_80053A08(0, f0C) and step; 2 waits for the
 * flag 0x08000000 and, in stage 0x12 with f0C and the low byte of D_80098A58 clear, jumps to state 20, else steps; 4 and 22 wait for func_8003A13C and give the player back (fBD bit 0x40 cleared, f00 bit 2 set; 22
 * also plays sound 0x238 and frees the record); 20 clears f00 bit 2; 3 and 21 run Camera_move_end_scene_restore; the other states do nothing. */
#ifdef NON_MATCHING
void func_8010F060(StgRec *rec) {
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
            func_80053A08(0, rec->f0C); /* f0C is read again here and in state 2, each time from the record: a local copy changes the code (56 lines) */
            rec->f09++;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            /* Game_stage is read as a signed byte (lb), the low byte of the u16 */
            if (*(s8 *)&Game_stage == 0x12 && rec->f0C == 0 && !(D_80098A58 & 0xFF)) {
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
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010EC54", func_8010F060);
#endif

/* Sets f08 = 1 and f09 = 0. */
void func_8010F238(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

extern s16 D_800B5206[];
/* Actor state machine (state 0: init, then 1): while the sub-record flag 0x2000000 is set it snaps the position back and stops;
 * else it moves by f44, slows f44 by the decay at sub+0x1C, snaps the position back when it is over 0x1000 from the target,
 * and resets to state 0 when fA7 < 0. Calls func_8002FEA4, func_8004B414, func_8004AC8C, func_800302E4, func_8010F7EC.
 * The same function as st10's func_8010925C (identical asm: tools/families.py). */
void func_8010F248(StgRec *rec) {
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
        func_8010F7EC(rec, contact);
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
void func_80042314(u8 *);
extern s16 D_80098A72;

/* Switch on f09 with pl = the player record. 0: when func_80042238(pl) is non-zero: pl->kind = 3, pl->f09 = 0, the word at pl+0xC (f0C, f0D, two pad bytes) cleared, f09++.
 * 1: pl->f448 = 0x30, f09++, falls into 2. 2: when D_80098A72 == 0: func_80063BC8 on pos with (2, 0, 5), f44 = 0x200, f56 = 0xA8C, f00 |= 2, the StgSub halfword f4 (at +0x34C) = 0xB4,
 * pos/pos2/the vector at +0x36C and fix/fix2 are set from the player's pos and fix, pos.y -= 0x32, f09++. 3: f4--, f09++ when it reaches 0, falls into 4.
 * 4: func_8002FEA4(rec, f44, 0, 0), func_8010F7EC(rec, func_8004B414(rec)); when D_800987B0[0] == 0: func_80042314(pl), pl->f00 |= 2, func_8001DA8C(0x239), f08 = 1, f09 = 0. */
void func_8010F474(StgRec *arg0) {
    StgTail348 *sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: f0C, f0D and two pad bytes cleared as one word */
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
            sub->f4 = 0xB4;
            ((StgMove *)arg0)->pos = pl->pos;
            ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
            *(StgPos *)((u8 *)sub + 0x24) = ((StgMove *)arg0)->pos2; /* PS1-layout */
            ((StgMove *)arg0)->fix = pl->fix;
            ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
            arg0->pos.y -= 0x32;
            arg0->f09++;
        }
        break;
    case 3:
        sub->f4--;
        if (sub->f4 == 0) {
            arg0->f09++;
        }
        /* fallthrough */
    case 4:
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        func_8010F7EC(arg0, func_8004B414((u8 *)arg0));
        if (D_800987B0[0] == 0) {
            func_80042314((u8 *)pl);
            pl->f00 |= 2;
            func_8001DA8C(0x239);
            arg0->f08 = 1;
            arg0->f09 = 0;
        }
        break;
    }
}

/* Sets f66 = v. v starts as f66. With arg1 == 0 it becomes (((rand() * scratchpad halfword at +0x2) & 0xF) - 8) * 4; otherwise mask 0x500 of arg1 set v = 0x10,
 * then mask 0xA00 negate v. */
void func_8010F6B8(StgRec *arg0, u32 arg1) {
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

extern s32 D_8011CAF8[4];
/* When D_800B5334 equals this record's PS1 address (sel): clears mask 0x02 of the player's f00, sets mask 0x40 of its fBD, D_800B5334 = 0, fills D_8011CAF8 with the
 * halfwords at +0x180, +0x182 (minus 0x20) and +0x184 of the record, calls Camera_move_start_scene_hold(D_8011CAF8, 0x100, func_80031198(player pos, sel pos) + 0x800, D_800A396C)
 * and returns 1; otherwise returns 0. */
s32 func_8010F734(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *sel;

    sel = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == PS1_A(arg0)) {
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_800B5334 = 0;
        /* codegen: the target point is read through plain halfword views (not the struct member), so the loads stay after the store to D_800B5334 as in the original */
        D_8011CAF8[0] = *(s16 *)((u8 *)sel + 0x180); /* PS1-layout */
        D_8011CAF8[1] = *(s16 *)((u8 *)sel + 0x182) - 0x20; /* PS1-layout */
        D_8011CAF8[2] = *(s16 *)((u8 *)sel + 0x184); /* PS1-layout */
        Camera_move_start_scene_hold(D_8011CAF8, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&sel->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* h = func_80048E6C(rec). When mask 0x1000 of arg1 is clear: f46 += 4 and pos.y += f46; if pos.y is then greater than h it snaps to h and f46 = 0. When that mask is set: pos.y = h and f46 = 0.
 * Always f20 = pos.y << 16. */
void func_8010F7EC(StgRec *arg0, u32 arg1) {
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

/* When arg1 != 0: the StgSub flags halfword at +0x348 counts up; at 0x3D or more it is reset to 0, f09 = 0x14 and the halfword at +0x34A = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
void func_8010F878(StgRec *arg0, s32 arg1) {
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
/* Returns 1 without effect when the word at +0x350 is 0x64 or more. Otherwise copies the vector at +0x180 to +0xC4 and D_800B51C4's vector to D_800B5274, and calls
 * func_80030418(rec, player, {2, 9, 4}, sp10); when mask 0x10 of its result is set, returns 1. Else: pos = pos2, a 16-byte block from +0x34 to +0x1C, and if fAC != 0:
 * func_800322A8(rec, 0, 0), f0B = 0; otherwise f0B++ and, when f0B is 0x3D or more, func_800322A8(rec, 1, 0), f09 = 0x14, the halfword at +0x34A = (f56 + 0x800) & 0xFFF. Returns 0. */
s32 func_8010F8E8(StgRec *r) {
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

/* The child effect object's step: counts f0D down (or ends when its parent, f2C, is at state 2), fades the colour word at 0x18 and moves the halfwords at 0x1E and 0x24. */
void func_8010FA58(StgRec *arg0) {
    StgRec *parent = PS1_P(StgRec, arg0->f2C);
    s32 c;

    arg0->f0D--;
    if (arg0->f0D == 0 || parent->f08 == 2) {
        arg0->f0D = 0;
        arg0->f08++;
    }
    c = arg0->f0D;
    *(s32 *)((u8 *)arg0 + 0x18) = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += (s8)arg0->f0F;
    *(u16 *)((u8 *)arg0 + 0x1E) += arg0->f28;
}

/* Sets mask 0x02 of f00, f08++, then calls func_8010FA58(rec). */
void func_8010FAE4(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_8010FA58(arg0);
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010FB18(StgRec *rec) {
    func_80031988((u8 *)rec);
}

extern u32 D_801171D8[];

/* Runs the state handler of a stage record: calls the function that the table D_801171D8 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010FB38(StgRec *obj) {
    PS1_FN(StgFn, D_801171D8[obj->f08])(obj);
}

/* Counts to 8, then spawns a child effect object (func_80031618's pool) at the parent's position plus a small random offset, runs func_8010FB38 on it
 * as often as the parent's halfword at 0x26 says and starts the count again at a random 0..3. The halfwords at 0x1C..0x26 lie inside StgRec's words
 * (PS1-layout views). */
void func_8010FB74(StgRec *arg0) {
    u8 *p;
    s32 i;
    s32 r;

    if (++arg0->f0B == 8) {
        p = func_80031618();
        if (p != NULL) {
            p[0] = 1;
            p[3] = 1;
            p[6] = arg0->f06;
            p[0xC] = 0;
            p[0xD] = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = *(u16 *)((u8 *)arg0 + 0x1C) + (rand() & 0xF);
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)arg0 + 0x1E);
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = *(u16 *)((u8 *)arg0 + 0x20) + r;
            *(u32 *)(p + 0x14) = 0x3D48004E;
            p[0x22] = (rand() & 3) * 0x20 + 0x20;
            p[0x23] = 0;
            *(u16 *)(p + 0x24) = (s8)arg0->f0E;
            p[0xF] = arg0->f0F;
            *(u32 *)(p + 0x28) = arg0->f28;
            *(u32 *)(p + 0x2C) = PS1_A(arg0);
            for (i = 0; i < *(u16 *)((u8 *)arg0 + 0x26); i++) {
                func_8010FB38((StgRec *)p);
            }
            *(u16 *)((u8 *)arg0 + 0x26) = 0;
            arg0->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (D_80114568[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_8010FCBC(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_8010FB38((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_8010FB74((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

u8 *func_80031618(void);

/* Creates the effect object (func_80031618's pool): the position halfwords from pos, a and b (bytes 0xE, 0xF), the word w, bit 0x20 of byte 6 from flag, and n rounds of func_8010FB74. */
u8 *func_8010FD1C(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    u8 *p = func_80031618();
    s32 i;

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0;
        p[3] = 0;
        p[0xC] = 0;
        p[0xE] = a;
        p[0xF] = b;
        *(u16 *)(p + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(p + 0x1E) = pos[1];
        *(u16 *)(p + 0x20) = pos[2];
        *(u16 *)(p + 0x26) = n;
        if (flag != 0) {
            p[6] |= 0x20;
        } else {
            p[6] &= 0xDF;
        }
        *(u32 *)(p + 0x28) = w;
        for (i = 0; i < n; i++) {
            func_8010FB74((StgRec *)p);
        }
    }
    return p;
}

typedef struct {
    s32 a, b, c, d;
} Quad4;
extern u32 D_801171E4[];

/* Sets up a stage object as it is spawned (the twin of func_80111F98): copies its position (+0x14) to +0x2C, the 16 bytes at +0x1C to +0x34 and the angles at +0x54 to +0x5C,
 * sets the colour 0x808080 and a random halfword at +0xBE, runs the object's first handler (D_801171E4 indexed by the step byte f08), builds the matrix at +0x8C from the
 * angles with a scale of 0x200, calls func_8002C8CC(obj, 0x80, 0x200, 0) when bit 1 of the flag byte is set, and queues the hit test func_80051B68(obj, 1, -1, 0x1000008). */
void func_8010FE24(ObjHdr *obj) {
    s32 scale[3];

    *(Bytes8 *)((u8 *)obj + 0x2C) = *(Bytes8 *)((u8 *)obj + 0x14); /* PS1-layout */
    *(Quad4 *)((u8 *)obj + 0x34) = *(Quad4 *)((u8 *)obj + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)obj + 0x5C) = *(Bytes8 *)((u8 *)obj + 0x54); /* PS1-layout */
    ((StgRec *)obj)->fB4 = 0x808080;
    *(s16 *)((u8 *)obj + 0xBE) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_801171E4[((StgRec *)obj)->f08])((StgRec *)obj);
    RotMatrix((SVECTOR *)((u8 *)obj + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)obj + 0x8C)); /* PS1-layout */
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)scale); /* PS1-layout */
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x80, 0x200, 0);
    }
    func_80051B68((u8 *)obj, 1, -1, 0x1000008U);
}

void func_8011006C(StgRec *arg0);

/* Sets up a stage object as it is spawned (the twin of func_80110D70): the flag byte gets bits 1 and 2, the position (+0x14) is copied to +0xAC, the angles, speeds and the
 * words at +0x44, +0x48 and +0x78 are cleared, func_8002F9C4 is given a zero byte, the step and phase bytes (f08, f09) are set from the kind byte f03 (0: 1 and 0; 1 and 2:
 * 1 and 1), the colour is 0x808080, the matrix at +0x8C is built from the angles with a scale of 0x200, and the object runs func_8011006C once. */
void func_8010FF4C(StgRec *obj) {
    u8 zero = 0;
    s32 scale[3];

    obj->f00 |= 6;
    *(Bytes8 *)((u8 *)obj + 0xAC) = *(Bytes8 *)((u8 *)obj + 0x14); /* PS1-layout */
    obj->f54 = 0;
    obj->f58 = 0;
    *(u32 *)((u8 *)obj + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout */
    func_8002F9C4((u8 *)obj, &zero);
    obj->f6E = 0x400;
    *(u16 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x78) = 0; /* PS1-layout */
    switch (obj->f03) { /* three arms of their own: a shared 1/2 arm compiles to a range test (252 B against 288 B) */
    case 0:
        obj->f08 = 1;
        obj->f09 = 0;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        break;
    case 1:
        obj->f08 = 1;
        obj->f09 = 1;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        break;
    case 2:
        obj->f08 = 1;
        obj->f09 = 1;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        break;
    }
    obj->fB4 = 0x808080;
    *(u32 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout */
    RotMatrix((SVECTOR *)((u8 *)obj + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)obj + 0x8C)); /* PS1-layout */
    scale[0] = 0x200;
    scale[1] = 0x200;
    scale[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)obj + 0x8C), (VECTOR *)scale); /* PS1-layout */
    func_8011006C(obj);
}

extern u32 D_801171F0[];

/* Runs the state handler D_801171F0[f09], keeps the position in +0xAC, and on flag bit 2 of +0xBC starts the near-object effect func_800341BC (0x30, 0x500000A, last argument 0x80) on the position; then clears the two halfwords at +0xBC. */
void func_8011006C(StgRec *obj) {
    u8 *flags = (u8 *)obj + 0xBC; /* PS1-layout: the flag halfword and the counter after it */

    PS1_FN(StgFn, D_801171F0[obj->f09])(obj);
    *(StgPos *)((u8 *)obj + 0xAC) = ((StgMove *)obj)->pos; /* PS1-layout */
    if (*(u16 *)&obj->fBC & 2) {
        func_800341BC((u8 *)obj + 0x14, 0x30, 0, 0x8000, obj->f01, flags, 0x500000A, 0, 0x80); /* PS1-layout */
    }
    *(u32 *)((u8 *)obj + 0xBC) = 0; /* PS1-layout: fBC and fC0 together */
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80110128(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern u8 D_80117200[];

/* D_801171F0 entry (state 0): state 0 starts the hop (counter 0x40, vertical speed -0x40, acceleration 1, bounce index 0); state 1
 * flies until the speed is 0, then starts the bounce; state 2 counts the bounce down and, every 0x20 frames, takes the next
 * acceleration of D_80117200 (1, 1, -1, -1). Every state adds the speed to the 16.16 height and moves the object. */
void func_80110148(StgRec *arg0) {
    u16 *p = (u16 *)((u8 *)arg0 + 0xBC); /* PS1-layout: p[2] is the counter halfword at +0xC0, p[3] the bounce index at +0xC2 */
    s16 speed; /* codegen: the halfword sum kept narrow for the << 12 (an s32 local changes 26 lines, 308 -> 292 bytes) */

    switch (arg0->state) {
    case 0:
        arg0->state++;
        *(s16 *)&arg0->fC0 = 0x40;
        arg0->f46 = -0x40;
        arg0->f4E = 1;
        *(s16 *)((u8 *)arg0 + 0xC2) = 0; /* PS1-layout */
    case 1:
        if (arg0->f46 != 0) { /* the move repeats the tail below: written in each arm, the original jumps to the shared tail */
            speed = arg0->f46 + arg0->f4E;
            arg0->f46 = speed;
            ((StgMove *)arg0)->fix.y += (s32)((u32)speed << 12);
            func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values);
            break;
        }
        arg0->state++;
        p[2] = 0;
    case 2:
        p[2]--;
        if ((s16)p[2] < 0) {
            p[3] = (p[3] + 1) & 3;
            arg0->f4E = (s8)D_80117200[p[3]]; /* the table holds signed bytes (1, 1, -1, -1): the sign extension is the original's (without the cast 5 lines change, 308 -> 300 bytes) */
            p[2] = 0x1F;
        }
        speed = arg0->f46 + arg0->f4E;
        arg0->f46 = speed;
        ((StgMove *)arg0)->fix.y += (s32)((u32)speed << 12);
        func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values);
        break;
    }
}

void func_8011027C(StgRec *arg0) {}

/* The walk table: 0x10-byte rows from D_80117204, split by field (the original names each column): the target point x, y, z (D_80117204, D_80117206,
 * D_80117208), the walking speed (D_8011720A), the squared arrival distance (D_8011720C) and the turn limit (D_80117210). Rows are indexed by f0C. */
extern u16 D_80117204[];
extern u16 D_80117206[];
extern u16 D_80117208[];
extern u16 D_8011720A[];
extern u32 D_8011720C[];
extern u32 D_80117210[];

/* State 0: state++, f44 = D_8011720A[f0D * 8] and the halfwords at +0xCA, +0xCC, +0xCE = D_80117204/06/08[f0C * 8] (a target point), then falls into state 1.
 * State 1: f56 = (f56 + func_80031BEC(pos, target, f56, D_80117210[f0C * 4])) & 0xFFF, func_8002FEA4(rec, f44, 0, 0); when the squared x/z distance from pos
 * to the target is below D_8011720C[f0C * 4], state++. States 2 and up do nothing. */
void func_80110284(StgRec *arg0) {
    s32 dx;
    s32 dz;
    s32 st = arg0->state;

    if (st != 1) {
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        arg0->state = arg0->state + 1;
        arg0->f44 = D_8011720A[arg0->f0D * 8];
        *(u16 *)((u8 *)arg0 + 0xCA) = D_80117204[arg0->f0C * 8]; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0xCC) = D_80117206[arg0->f0C * 8]; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0xCE) = D_80117208[arg0->f0C * 8]; /* PS1-layout */
    }
    arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0xCA), arg0->f56, D_80117210[arg0->f0C * 4])) & 0xFFF; /* PS1-layout */
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    dx = ((StgMove *)arg0)->pos.x - *(s16 *)((u8 *)arg0 + 0xCA); /* PS1-layout */
    dz = ((StgMove *)arg0)->pos.z - *(s16 *)((u8 *)arg0 + 0xCE); /* PS1-layout */
    if ((u32)(dx * dx + dz * dz) < D_8011720C[arg0->f0C * 4]) {
        arg0->state = arg0->state + 1;
    }
}

void func_80030150(s32 *, s16 *);

/* D_801171F0 entry (state 3): state 0 starts the fall (counter 0x82 at +0xC0, vertical speed -0x10, acceleration -4, sound 0x156) and
 * falls through to state 1, which steps the speed, adds it (<< 12) to the fixed-point y, refreshes the position, and counts down: at -1 the state advances. */
void func_801103F0(StgRec *arg0) {
    s32 st = arg0->state;
    s16 speed; /* codegen: the halfword sum kept narrow for the << 12 (an s32 local changes 12 lines, 208 -> 204 bytes) */
    s32 count;

    if (st != 1) { /* codegen: the two-case switch is written as the compare chain the original dispatch produces (state 1 first, then the range, then state 0) */
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        arg0->state++;
        *(u16 *)((u8 *)arg0 + 0xC0) = 0x82; /* PS1-layout: the counter halfword in fC0 */
        arg0->f46 = -0x10;
        arg0->f4E = -4;
        func_8001A008(0x156, 0, 0);
    }
    speed = arg0->f46 + arg0->f4E;
    arg0->f46 = speed;
    ((StgMove *)arg0)->fix.y += (s32)((u32)speed << 12);
    func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values);
    count = *(u16 *)((u8 *)arg0 + 0xC0) - 1; /* PS1-layout: the counter halfword in fC0 */
    *(u16 *)((u8 *)arg0 + 0xC0) = count; /* PS1-layout */
    if ((s16)count < 0) {
        arg0->state++;
    }
}

extern u32 D_80117254[];

/* An object-loop handler (D_801144E8): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801104C0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    VECTOR scale;
    MATRIX *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    arg0->fBE = rand();
    PS1_FN(StgFn, D_80117254[arg0->f08])(arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s1); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s1, &scale);
    func_80051B68((u8 *)arg0, 1, -1, 0x01000008);
}

extern u32 D_80117268[];

/* Set-up: pos (8 bytes at +0x14) is copied to +0xAC, the words at +0x44, +0x48, +0x54, +0x58, +0x64, +0x74 and f70 are cleared, f54 = f58 = 0, f00 |= 4,
 * f56 = (f0C << 9) & 0xE00, func_8002F9C4(rec, 0), fBC = fC0 = 0, RotMatrixYXZ of the rotation at +0x54 into the matrix at +0x8C scaled by 0x200 on each axis, f6E = 0x400,
 * f78 = PS1_A(D_80117268), f10 = 0, f08 = 1, f09 = 0, the halfword holding the state and f0B = 0, fB4 = 0x808080. */
void func_801105B8(StgRec *arg0) {
    MATRIX *temp_s1;
    VECTOR scale;
    u8 temp_v0;
    u8 temp_v1;

    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    temp_v0 = arg0->f00;
    temp_v1 = (u8)arg0->f0C;
    *(u32 *)((u8 *)arg0 + 0x54) = 0; /* PS1-layout: the words at 0x54, 0x58, 0x44, 0x48 */
    *(u32 *)((u8 *)arg0 + 0x58) = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0;
    *(u32 *)((u8 *)arg0 + 0x48) = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    arg0->f70 = 0;
    *(u32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f00 = temp_v0 | 4;
    arg0->f56 = (s16)(((u32)temp_v1 << 9) & 0xE00);
    func_8002F9C4((u8 *)arg0, 0);
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    arg0->fBC = 0;
    arg0->fC0 = 0;
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s1); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s1, &scale);
    arg0->f6E = 0x400;
    arg0->f78 = PS1_A(D_80117268);
    arg0->f10 = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B */
    arg0->fB4 = 0x808080;
}

extern u32 D_80117260[];

/* When Sce_flag_test(4) is non-zero, sets mask 0x02 of f00. Calls the handler D_80117260[f09], copies pos to +0xAC, and when mask 0x01 of the halfword at fBC is set clears f09,
 * the state/f0B halfword and that bit. */
void func_801106B8(StgRec *arg0) {
    if (Sce_flag_test(4) != 0) {
        arg0->f00 |= 2;
    }
    PS1_FN(StgFn, D_80117260[arg0->f09])(arg0);
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    if (*(u16 *)&arg0->fBC & 1) {
        arg0->f09 = 0;
        ((StgStateHw *)arg0)->state_f0B = 0;
        *(u16 *)&arg0->fBC &= 0xFFFE;
    }
}

void func_80110768(StgRec *arg0) { /* D_80117254 entry: called through StgFn */
    func_800318D8((u8 *)arg0);
}

/* State 0: state = 1, the halfword at +0xC0 = 0x1E, f44 = f46 = f48 = 0, falls into state 1. State 1: the halfword at +0xC0 is decremented; once it is negative,
 * mask 0x01 of the halfword at +0xBC is set. */
void func_80110788(StgRec *arg0) {
    u16 *p = (u16 *)((u8 *)arg0 + 0xBC); /* PS1-layout: the halfword at +0xBC (flags) and the one at +0xC0 (the counter), p[2] */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        *(s16 *)&arg0->fC0 = 0x1E;
        arg0->f44 = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
    case 1:
        p[2]--;
        if ((s16)p[2] < 0) {
            p[0] |= 1;
        }
        break;
    }
}

/* A waypoint rectangle: centre x and z, then the extent along each axis. */
typedef struct {
    s16 x;
    s16 z;
    u16 w;
    u16 h;
} St03Rect;
PS1_LAYOUT(St03Rect, 8);
extern St03Rect D_80117274[];
extern St03Rect D_801172A4[];
extern StgPos D_801172CC[16]; /* four rows of four vectors */
extern StgPos32 D_8011CB08[1];
extern SVECTOR D_8011CB18[1];
extern StgPos D_8011CB20[1];
extern u8 D_8011CB28;

/* The 0xBC..0xC6 halfwords of the record, used as a small counter block (f2 is the animation phase, f8 the index of the current waypoint in the table). */
typedef struct {
    u16 f0;
    u16 f2;
    s16 f4;
    s16 f6;
    s16 f8;
} St03Cnt;
PS1_LAYOUT(St03Cnt, 0xA);

/* State 0: state = 1, the halfword at +0xC0 = 0x1E, f00 |= 2; when f0F has mask 0x40: f44 = 0, D_8011CB28 = 4, else f44 = 0x240, D_8011CB28 = 5; f4C = 0x16, f48 = 0,
 * the counter at +0xC4 = 1; falls into state 1.
 * State 1: t = entry [counter] of D_801172A4 (f0F mask 0x40) or D_80117274; D_8011CB18 = (t->x, 0, t->z); turn = func_80031BEC(pos, D_8011CB18, f56, 0x20), f48 = turn * 4,
 * f58 = (turn << 19) >> 20, f56 = (f56 + turn) & 0xFFF, func_8002FEA4(rec, f44, 0, f48). When pos lies inside the rectangle of t (offset from t->x - w/2, t->z - h/2 below w and h):
 * if the counter equals D_8011CB28 the flag mask 0x01 at +0xBC is set and f44, f46, f48, f54, f58 = 0; the counter then increments. The x/z difference to the old target is
 * stored back into D_8011CB18; when its squared length is 0x4001 or more f44 grows by f4C while f44 < 0x320, otherwise it shrinks by f4C while f44 >= 0x161.
 * After the switch, when the scratchpad halfword at +0x2 has its low two bits clear, up to 4 objects from func_80031618() are filled (byte 0 = 1, byte 2 = 0x83, byte 3 = 1,
 * halfwords 0x1C..0x20 = a point from func_8002FFC4(pos, fix, f56, three halfwords of D_801172CC at i * 8 + (halfword at +0xBE & 3) * 32)); the loop ends early when
 * func_80031618 returns NULL. */
void func_801107FC(StgRec *arg0) {
    St03Cnt *cnt = (St03Cnt *)((u8 *)arg0 + 0xBC); /* PS1-layout */
    St03Rect *t;
    s32 off;
    u32 ex;
    u32 ez;
    s32 turn;
    s16 i; /* halfword loop index: the original sign-extends it (sll/sra 16) at each use */
    s16 dx; /* matching: dx and dy stay halfword temporaries (widening just one changes 19 or 21 listing lines and shrinks the function by 8 bytes) */
    s16 dy; /* matching: dx and dy stay halfword temporaries (widening just one changes 19 or 21 listing lines and shrinks the function by 8 bytes) */
    u8 *p;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        *(s16 *)((u8 *)arg0 + 0xC0) = 0x1E; /* PS1-layout */
        arg0->f00 |= 2;
        if (arg0->f0F & 0x40) {
            arg0->f44 = 0;
            D_8011CB28 = 4;
        } else {
            arg0->f44 = 0x240;
            D_8011CB28 = 5;
        }
        arg0->f4C = 0x16;
        arg0->f48 = 0;
        cnt->f8 = 1;
    case 1:
        if (arg0->f0F & 0x40) {
            t = D_801172A4 + cnt->f8;
        } else {
            t = D_80117274 + cnt->f8;
        }
        D_8011CB18[0].vx = t->x;
        D_8011CB18[0].vy = 0;
        D_8011CB18[0].vz = t->z;
        turn = func_80031BEC((SVECTOR *)&arg0->pos, D_8011CB18, arg0->f56, 0x20);
        arg0->f48 = turn * 4;
        arg0->f58 = ((u32)turn << 0x13) >> 0x14;
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, arg0->f48);
        /* Both offsets are computed before the first test (one basic block): as part of the && operands cc1 places the second one after the branch. */
        ex = arg0->pos.x - (t->x - ((s16)t->w >> 1));
        ez = arg0->pos.z - (t->z - ((s16)t->h >> 1));
        if (ex < (u32)(s16)t->w && ez < (u32)(s16)t->h) {
            if (cnt->f8 == D_8011CB28) {
                cnt->f0 |= 1;
                arg0->f44 = 0;
                arg0->f46 = 0;
                arg0->f48 = 0;
                arg0->f54 = 0;
                arg0->f58 = 0;
            }
            cnt->f8 = cnt->f8 + 1;
        }
        dx = D_8011CB18[0].vx - arg0->pos.x;
        D_8011CB18[0].vx = dx;
        dy = D_8011CB18[0].vz - arg0->pos.z;
        D_8011CB18[0].vz = dy;
        if (dx * dx + dy * dy >= 0x4001) {
            if (arg0->f44 < 0x320) {
                arg0->f44 = arg0->f44 + arg0->f4C;
            }
        } else {
            if (arg0->f44 >= 0x161) {
                arg0->f44 = arg0->f44 - arg0->f4C;
            }
        }
        break;
    }
    i = 0;
    if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
        do {
            p = func_80031618();
            if (p == NULL) {
                break;
            }
            /* PS1-layout: the effect object's bytes 0, 2, 3 and halfwords 0x1C..0x20 */
            p[0] = 1;
            p[2] = 0x83;
            p[3] = 1;
            D_8011CB20[0] = arg0->pos;
            D_8011CB08[0] = ((StgMove *)arg0)->fix;
            off = i * 8 + (cnt->f2 & 3) * 32;
            func_8002FFC4((s16 *)D_8011CB20, (s32 *)D_8011CB08, arg0->f56, *(s16 *)((u8 *)D_801172CC + off),
                          *(s16 *)((u8 *)D_801172CC + 2 + off), *(s16 *)((u8 *)D_801172CC + 4 + off));
            *(u16 *)(p + 0x1C) = D_8011CB20[0].x;
            *(u16 *)(p + 0x1E) = D_8011CB20[0].y;
            i = i + 1;
            *(u16 *)(p + 0x20) = D_8011CB20[0].z;
        } while (i < 4);
    }
}

extern u32 D_8011734C[];

/* Calls the handler D_8011734C[f3] with the record. */
void func_80110BEC(ObjHdr *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_8011734C[arg0->f3])(arg0);
}

extern u32 D_80117354[];
typedef void StgFnU8(u8 *);

/* An effect handler (D_8011734C entry 2): the slot is viewed as a StgRec. */
void func_80110C28(StgFx *arg0) {
    VECTOR scale;
    MATRIX *temp_s0;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFnU8, D_80117354[((StgRec *)arg0)->f08])((u8 *)arg0);
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s0); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s0, &scale);
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000008U);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

extern u8 D_801173FC[];
extern u8 D_80117408[];
void func_80110E88(u8 *);
/* Set-up: pos is copied to +0xAC, f54 = f56 = f58 = 0, the words at +0x44, +0x48, +0x64, +0x74 and f70 are cleared, f4C = 2, func_8002F9C4(rec, NULL), the byte at +0xEC = 1,
 * the halfword at +0xEA = 0x140, RotMatrixYXZ of the rotation at +0x54 into the matrix at +0x8C scaled by 0x200 on each axis, f6E = 0x400, f78 = PS1_A(D_801173FC),
 * f10 = PS1_A(D_80117408), f08 = 1, f09 = 0, fB4 = 0x808080, the byte at +0xEE = 0xF, the bytes +0xEF..+0xF2 = 0; then calls func_80110E88(rec). */
void func_80110D70(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 sp10[3];

    *(StgPos *)((u8 *)arg0 + 0xAC) = arg0->pos; /* PS1-layout */
    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    arg0->f70 = 0;
    *(u32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
    arg0->f4C = 2;
    func_8002F9C4((u8 *)arg0, NULL);
    *(u8 *)((u8 *)arg0 + 0xEC) = 1; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0xEA) = 0x140; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)((u8 *)arg0 + 0x8C)); /* PS1-layout */
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    arg0->f6E = 0x400;
    arg0->f78 = (s32)PS1_A(D_801173FC);
    arg0->f10 = (s32)PS1_A(D_80117408);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->fB4 = 0x808080;
    *(u8 *)((u8 *)arg0 + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF2) = 0; /* PS1-layout */
    func_80110E88((u8 *)arg0);
}

void func_80111ABC(StgRec *arg0);
extern u32 D_80117364[];
extern u8 D_801173F8[];

/* Only when f0C is 0: calls func_80111ABC(rec) and the handler D_80117364[f09]. With pl = the player record: when the byte at +0xF0 is 0, pl->life is below pl->fB0 / 2 and
 * D_80098A58 has no 0x08000000, calls func_80053A08(0, 0x15) and sets that byte to 1. The byte at +0xF1 is cleared once pl->f71 is non-negative; while pl->f71 is negative,
 * that byte is 0 and the flag is clear, func_80053A08(0, D_801173F8[byte +0xF2]) is called, the +0xF1 byte becomes 1 and the +0xF2 byte increments up to 2.
 * When pl->f184 equals this record's PS1 address it is cleared and, if the flag is clear, pl->fBD |= 0x40, func_80042238(pl), func_80053A08(0, 0x13), f08 = 3, f09 = 0. */
void func_80110E88(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *sub = (u8 *)arg0 + 0xCC; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 temp_a0; /* narrow copy of sub[0x26] kept for the match: widening it to u32/s32 changes 4 lines and shrinks the function from 456 to 452 bytes */

    if (arg0->f0C == 0) {
        func_80111ABC(arg0);
        PS1_FN(StgFn, D_80117364[arg0->f09])(arg0);
        if (*(u8 *)((u8 *)arg0 + 0xF0) == 0 /* PS1-layout */ && pl->life < pl->fB0 / 2 && !(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x15);
            *(u8 *)((u8 *)arg0 + 0xF0) = 1; /* PS1-layout */
        }
        /* pl->f71 is read twice, as the original does (a cached local changes 11 lines and shrinks the function from 456 to 444 bytes) */
        if (sub[0x25] != 0) { /* PS1-layout */
            if (pl->f71 >= 0) {
                sub[0x25] = 0; /* PS1-layout */
            }
        }
        if (pl->f71 < 0) {
            if (sub[0x25] == 0 && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                func_80053A08(0, D_801173F8[sub[0x26]]); /* PS1-layout */
                temp_a0 = sub[0x26]; /* PS1-layout */
                sub[0x25] = 1; /* PS1-layout */
                if (temp_a0 != 2) {
                    sub[0x26] = temp_a0 + 1; /* PS1-layout */
                }
            }
        }
        if (pl->f184 == PS1_A(arg0)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD = pl->fBD | 0x40;
                func_80042238((u8 *)pl);
                func_80053A08(0, 0x13);
                arg0->f08 = 3;
                arg0->f09 = 0;
            }
        }
    }
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80111050(u8 *rec) {
    func_800318D8(rec);
}

void func_80017C30(u32);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern u8 D_800C3571;
extern s8 D_800C356C;
extern s8 D_800C356D[];
extern u8 D_800C3570;
/* The same function as st05's func_8012356C (identical asm: tools/families.py). */
void func_80111070(u8 *arg0) { /* the table's type; the StgRec view is cast in place (a local StgRec * copy adds a move) */
    if (!(D_80098A58 & 0x08000000)) {
        if (((StgRec *)arg0)->f09 == 0) {
            func_80017C30(0xA);
            ((StgRec *)arg0)->f09 = ((StgRec *)arg0)->f09 + 1;
            return;
        }
        if (((StgRec *)arg0)->f09 == 1) {
            D_800C356C = 1;
            D_800C356E = 3;
            D_800C356F = 1;
            D_800C356D[0] = 0;
            D_800C3560 = -0xCA0;
            D_800C3562 = -1;
            D_800C3564 = 0x600;
            D_800C356A = 0xC00;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            D_800C1B89[0] = 3;
            D_800C1B8A[0] = 1;
            ((StgRec *)arg0)->f09 = ((StgRec *)arg0)->f09 + 1;
            return;
        }
        if ((D_800C356C == 2) && (D_80098A72 == 0)) {
            D_800C356C += 1;
            func_80042314(D_800B51B0);
        }
    }
}

s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern u8 D_80117388[];
/* With i = the byte at +0xEC: f56 = func_80031198(pos, D_80117388 + i * 8) & 0xFFF, f09 = 1, and the words at +0xDC and +0xE0 = func_800302E4(D_80117388 + i * 8 - 8,
 * D_80117388 + i * 8). */
void func_801111A4(StgRec *arg0) {
    s32 temp_a1;
    s32 temp_v0;

    arg0->f56 = func_80031198((SVECTOR *)((u8 *)arg0 + 0x14) /* PS1-layout */, (SVECTOR *)(D_80117388 + *((u8 *)arg0 + 0xEC) * 8) /* PS1-layout */) & 0xFFF;
    *((u8 *)arg0 + 0x9) /* PS1-layout */ = 1;
    temp_a1 = *((u8 *)arg0 + 0xEC) * 8;
    temp_v0 = func_800302E4(D_80117388 + temp_a1 - 8, D_80117388 + temp_a1);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = temp_v0;
}

void func_80111A50(StgMove *arg0);
/* When f44 differs from the halfword at +0xEA it grows by f4C (once per call). Calls func_8002FEA4(rec, f44, 0, 0) and func_80111A50(rec), moves the word at +0xDC to +0xE0 and stores
 * func_800302E4(pos, D_80117388 + i * 8) at +0xDC (i = the byte at +0xEC). When the old value is below the new one, i++: when i is then 0xD, f09 = 3, f4C = 0x200 and func_8001A050(0x180, pos);
 * otherwise (i not 0xD) f09 = 2, the halfword at +0xE4 = func_80031198(pos, D_80117388 + i * 8) & 0xFFF, the halfword at +0xE6 = |f56 - that| & 0xFFF (0x1000 minus it from 0x800 up)
 * and the halfword at +0xE8 = half of the one at +0xE6. */
void func_8011121C(StgRec *arg0) {
    s32 temp_v0_3;
    s16 temp_v1;
    s16 temp_v1_2;
    s32 temp_v0;
    s32 var_v1;
    u8 *temp_s1;
    u8 temp_v0_2;

    temp_v1 = arg0->f44;
    if (temp_v1 != *(s16 *)((u8 *)arg0 + 0xEA) /* PS1-layout */) {
        arg0->f44 = (s16) (temp_v1 + (u16) arg0->f4C);
    }
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, 0, 0);
    func_80111A50((StgMove *) arg0);
    temp_s1 = (u8 *)arg0 + 0x14 /* PS1-layout */;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */;
    temp_v0 = func_800302E4(temp_s1, D_80117388 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    if (*(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ < temp_v0) {
        temp_v0_2 = *((u8 *)arg0 + 0xEC) /* PS1-layout */ + 1;
        *((u8 *)arg0 + 0xEC) /* PS1-layout */ = temp_v0_2;
        if (temp_v0_2 == 0xD) {
            *((u8 *)arg0 + 0x9) /* PS1-layout */ = 3;
            arg0->f4C = 0x200;
            func_8001A050(0x180, (StgPos *) temp_s1);
            return;
        }
        *((u8 *)arg0 + 0x9) /* PS1-layout */ = 2;
        temp_v0_3 = func_80031198((SVECTOR *) temp_s1, (SVECTOR *) (D_80117388 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */)) & 0xFFF;
        *(s16 *)((u8 *)arg0 + 0xE4) /* PS1-layout */ = temp_v0_3;
        var_v1 = arg0->f56 - temp_v0_3;
        temp_v1_2 = (s16) ((var_v1 < 0 ? -var_v1 : var_v1) & 0xFFF);
        *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ = temp_v1_2;
        if (temp_v1_2 >= 0x800) {
            *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ = (s16) (0x1000 - temp_v1_2);
        }
        *(s16 *)((u8 *)arg0 + 0xE8) /* PS1-layout */ = (s16) ((s16) (u16) *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ / 2);
    }
}

#ifdef NON_MATCHING
/* The route block at 0xCC of the walker record (PS1-layout; offsets from 0xCC). */
typedef struct {
    u8 pad0[0x18];
    s16 heading; /* 0x18 (StgRec +0xE4) */
    s16 f1A;     /* 0x1A */
    s16 f1C;     /* 0x1C */
    u8 pad1E[0x2];
    u8 point;    /* 0x20, index into D_80117388 (8 B each) */
} St03Route;
PS1_LAYOUT(St03Route, 0x22);

void func_80111524(StgRec *obj);

/* Turns f56 by 0x14 per call toward the route heading (the shorter way round: a gap of 0x800 or more flips the direction); once it
 * passes or reaches the heading it snaps to it, sets f09 = 3 and calls func_80111524. Then f44 -= f4C or += f4C (by f1A vs f1C),
 * func_8002FEA4, func_80111A50 and the new heading from func_80031198 against route point D_80117388[point]. The asm reads the
 * route heading again (lh 0xE4) after each f56 store, hence the tgt re-reads (st03 28 lines off, from 44). */
void func_8011137C(StgRec *rec) {
    St03Route *route = (St03Route *)((u8 *)rec + 0xCC); /* PS1-layout */
    s16 cur = rec->f56;
    s16 tgt = route->heading;
    s32 diff = cur - tgt;
    if (diff < 0) diff = -diff;
    if (diff >= 0x800) {
        if (tgt < cur) {
            rec->f56 = (cur + 0x14) & 0xFFF;
            tgt = route->heading;
            diff = rec->f56 - tgt;
            if (diff < 0) diff = -diff;
            if (diff >= 0x800 || rec->f56 < tgt) goto move;
        } else {
            rec->f56 = (cur - 0x14) & 0xFFF;
            tgt = route->heading;
            diff = rec->f56 - tgt;
            if (diff < 0) diff = -diff;
            if (diff >= 0x800 || tgt < rec->f56) goto move;
        }
    } else if (tgt < cur) {
        rec->f56 = (cur - 0x14) & 0xFFF;
        tgt = route->heading;
        if (tgt < rec->f56) goto move;
    } else {
        rec->f56 = (cur + 0x14) & 0xFFF;
        tgt = route->heading;
        if (rec->f56 < tgt) goto move;
    }
    rec->f56 = tgt;
    rec->f09 = 3;
    func_80111524(rec);
move:
    if (route->f1A > route->f1C) {
        rec->f44 = rec->f44 - rec->f4C;
    } else {
        rec->f44 = rec->f44 + rec->f4C;
    }
    func_8002FEA4((u8 *)rec, rec->f44, 0, 0);
    func_80111A50((StgMove *)rec);
    route->heading = func_80031198((SVECTOR *)((u8 *)rec + 0x14) /* PS1-layout */, (SVECTOR *)(D_80117388 + route->point * 8)) & 0xFFF;
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010EC54", func_8011137C);
#endif
