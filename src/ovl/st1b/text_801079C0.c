#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "ovl/stgsteer.h"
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
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
extern u32 D_80113E9C;
extern s16 D_80113EA0;
extern u32 D_80113E94;
extern s16 D_80113E98;
extern u32 D_80113EB4;
extern s16 D_80113EB8;
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern u32 D_80113EAC;
extern s16 D_80113EB0;
void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern s32 D_8010DAA0;
extern StgEnt8 D_8010DAA8[];
void func_8010758C(StgRec *);
void func_80107668(StgRec *);
s32 func_800302E4(u8 *, u8 *);
void func_8010603C(StgRec *arg0);
void func_8010617C(StgRec *);
void func_80105108(StgRec *);
void func_80105290(StgRec *);
void func_8001DF10(void *);
extern u8 D_8010D938[];
void func_800322A8(u8 *, s32, s32);
s16 func_80104DFC(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);
extern s8 D_800B5320;
extern s32 D_8010C608;
extern s32 D_8010C79C;
extern s32 D_8010C7B8;
extern s32 D_8010C80C;
extern s32 D_8010C810;
extern s32 D_8010C884;
void func_801007A8(void);
void func_80100A20(void);
extern u8 D_800989F8[];
extern u32 D_8010D204[];
extern u32 D_8010D950[];
typedef s32 StgFnR(StgRec *);
s32 func_8001DA58(u32 arg0);
void func_8001DA8C(u32 n);
void func_80100A6C(void);
void func_80100B30(StgRec *arg0);
void func_80017C30(u32);
extern s32 D_8010D940;
extern u32 D_80098A58;
void func_80100B84(StgRec *arg0);
void func_8001E20C(s32);
extern s32 D_8010D948;
void func_80100C68(StgRec *arg0);
void func_80100CE4(StgRec *arg0);
void func_80100CEC(StgRec *arg0);
void func_80100CF4(StgRec *arg0);
void func_80100CFC(StgRec *arg0);
void func_80100D68(StgRec *arg0);
void func_80100D70(StgRec *arg0);
extern u8 D_8010D8C0[];
void func_80100D78(StgRec *arg0);
extern u8 D_8010D8E0[];
void func_80100DC4(StgRec *arg0);
extern u8 D_8010D900[];
void func_80100E10(StgRec *arg0);
void func_80100E5C(StgRec *arg0);
extern s32 D_8010D920;
void func_80100E64(StgRec *arg0);
extern u8 D_8010D928[];
void func_80100EE8(StgRec *arg0);
void func_80100F34(StgRec *arg0);
extern u8 D_8010D8C8[];
void func_80100F3C(StgRec *arg0);
extern u8 D_8010D8E8[];
void func_80100F88(StgRec *arg0);
extern u8 D_8010D908[];
void func_80100FD4(StgRec *arg0);
extern u8 D_8010D8D0[];
void func_80101020(StgRec *arg0);
extern u8 D_8010D8F0[];
void func_8010106C(StgRec *arg0);
extern u8 D_8010D910[];
void func_801010B8(StgRec *arg0);
void func_80101104(StgRec *arg0);
void func_80101120(StgRec *arg0);
extern u8 D_8010D8D8[];
void func_8010116C(StgRec *arg0);
extern u8 D_8010D8F8[];
void func_801011B8(StgRec *arg0);
extern u8 D_8010D918[];
void func_80101204(StgRec *arg0);
void func_8001EB98(u8 *);
extern u8 D_8010D974[];
s32 func_80101250(StgRec *arg0);
s32 func_80101340(StgRec *arg0);
s32 func_801013A0(StgRec *arg0);
void func_8001DCD0(u32 arg0);
void func_8010157C(void);
s32 func_801014E4(StgRec *arg0);
s32 func_8010155C(StgRec *arg0);
extern u16 D_800C1B72[];
extern u8 D_8010DB08[];
extern u8 D_8010DB0C[];
void func_80101724(StgRec *arg0);
void func_801017B0(StgRec *arg0);
void func_801017E8(StgRec *arg0);
void func_801018AC(StgRec *arg0);
void func_801018E8(StgRec *arg0);
void func_80101920(StgRec *arg0);
void func_80101984(StgRec *arg0);
void func_80101A1C(StgRec *arg0);
void func_80101A9C(StgRec *arg0);
void func_80101AF8(StgRec *arg0);
void func_80101B30(StgRec *arg0);
void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *rec);
void func_8001F20C(u8 *, u8 *);
extern u8 D_8010DB10[];
extern u8 D_8010DCF0[];
extern u8 D_8010DD68[];
void func_80101C00(void);
void func_80101C70(StgHdlRec *arg0);
void func_80101EFC(StgRec *arg0);
void func_80101FBC(StgRec *arg0);
void func_8010208C(StgRec *arg0);
void func_80102148(StgRec *arg0);
void func_8010218C(StgRec *arg0);
void func_8001E068();
extern u32 D_800C1B1C;
extern u32 D_800C1B24;
extern u16 D_800C1B28;
extern s16 D_800C1B2A;
extern s8 D_800C1B6B;
extern u8 D_8010DDC8;
extern u8 D_8010DEB0;
extern u8 D_8010DF28;
void func_801021BC(void);
void func_80102294(StgHdlRec *arg0);
extern u32 D_8010E4B4[];
void func_801024E4(StgRec *arg0);
/* The block at 0x348 of the record as this initialiser keeps its address in a register (PS1-layout: offsets from 0x348 in the comments; StgRec's sub, f350, f352,
 * f354 and f368). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad2[0x6];
    s16 f8;         /* 0x08 (StgRec f350) */
    u16 fA;         /* 0x0A (StgRec f352) */
    StgPos pos;     /* 0x0C (StgRec f354) */
    u8 pad14[0xC];
    u16 f20;        /* 0x20 (StgRec f368) */
} StgSub348;
STATIC_ASSERT(sizeof(StgSub348) == 0x22, stgsub348_size);
void func_8002F9C4(u8 *, u8 *);
extern u8 D_8010E4A8[];
void func_801026E0(StgRec *);
void func_80102520(StgRec *arg0);
s32 func_80048E6C(u8 *arg0);
typedef struct {
    u8 b[8];
} Bytes8;
void func_80104CA4(StgRec *);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
extern u32 D_8010DF58[];
extern u32 D_8010E4C0[];
void func_80032488(void *);
u8 func_80104E4C(StgRec *, s32, s32);
void func_801026E0(StgRec *arg0);
void func_8010289C(u8 *arg0);
extern u32 D_8010E4E4[];
void func_801028BC(StgRec *arg0);
extern u8 D_8010E4F4[][16];
s32 func_80104DAC(s32);
void func_801028F8(StgRec *arg0);
s32 func_80104D0C(s32);
void func_80102968(StgRec *arg0);
void func_801029DC(StgRec *arg0);
void func_80102A44(StgRec *arg0);
extern u32 D_8010E534[];
void func_80102A60(StgRec *arg0);
void func_80102A9C(StgRec *arg0);
extern u8 D_8010E5A0[][16];
extern u8 D_8010E560[];
s32 func_80104DBC(u8);
extern u8 D_8010E5C0[];
void func_80102AF4(StgRec *arg0);
void func_80102C58(StgRec *arg0);
void func_80102D3C(u8 *arg0);
s16 func_80031D5C(s32, s32, s32);
void func_80102D64(StgRec *arg0);
void func_80102DE0(StgRec *arg0);
void func_80102E5C(StgRec *arg0);
void func_80102EC0(StgRec *arg0);
void func_80102FA8(StgRec *arg0);
void func_80103064(StgRec *arg0);
void func_80103108(StgRec *arg0);
extern u32 D_8010E5D0[];
void func_8010314C(StgRec *arg0);
void func_80103188(StgRec *arg0);
extern u8 D_8010E5FC[][16];
extern u8 D_8010E5EC[];
void func_801031BC(StgRec *arg0);
void func_80103328(StgRec *arg0);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_80104E4C(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_80104DAC(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj);
void func_8010362C(u8 *arg0);
void func_80103654(StgRec *arg0);
void func_801036FC(StgRec *arg0);
extern u32 D_8010E62C[];
void func_80103788(StgRec *arg0);
void func_801037C4(StgRec *arg0);
void func_80103A48(StgRec *arg0);
void func_80103BE8(u8 *arg0);
void func_80103C10(StgRec *arg0);
void func_80103CB8(StgRec *arg0);
void func_80103D1C(StgRec *arg0);
extern u32 D_8010E698[];
void func_80103D6C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80103DA8(StgRec *arg0);
extern s8 D_800987B0;
void func_80103E94(StgRec *arg0);
void func_80103F68(StgRec *arg0);
u8 func_8010400C(StgRec *arg0);
void func_80104090(StgRec *arg0);
extern u32 D_8010E6A8[];
void func_80104154(StgRec *arg0);
void func_80104190(StgRec *arg0);
void func_8010427C(StgRec *arg0);
void func_80104350(StgRec *arg0);
extern u32 D_8010E6B4[];
void func_80104414(StgRec *arg0);
void func_80104450(StgRec *arg0);
void func_801045A4(StgRec *arg0);
void func_801045F4(StgRec *arg0);
extern u32 D_8010E6CC[];
void func_80104658(StgRec *arg0);
s32 func_80031198(SVECTOR *a, SVECTOR *b);
void func_80039FAC(s32 *, s32, s32, s32);
extern s32 D_800A396C;
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80104694(StgRec *arg0);
u32 func_8003A13C(void);
void func_801047F4(StgRec *arg0);
s32 func_80039E18(void);
void func_8010487C(StgRec *arg0);
void func_80104934(StgRec *arg0);
void func_8010498C(StgRec *arg0);
extern u32 D_8010E6E0[];
void func_80104A60(StgRec *arg0);
void func_80104A9C(StgRec *arg0);
void func_80104B84(StgRec *arg0);
void func_80104C04(StgRec *arg0);
extern u32 D_800B5334;
void func_80104CA4(StgRec *arg0);
s32 func_80104D0C(s32 arg0);
s32 func_80104DAC(s32 arg0);
s32 func_80104DBC(u8 arg0);
extern u8 D_8010E438[];
s16 func_80104DFC(StgRec *arg0, s32 arg1);
extern u32 D_8010E6EC[];
void func_80104EF4(ObjHdr *h);
void func_80104FE4(StgRec *arg0, s32 *arg1);
s32 rsin(s32);
void func_80030150(s32 *fix, s16 *pos);
void func_80105078(StgRec *arg0, s32 *arg1);
void func_801050E8(StgRec *arg0, s32 *arg1);
void func_80105108(StgRec *arg0);
void func_80105178(StgRec *arg0);
void func_801051F4(StgRec *arg0);
void func_80030150(s32 *, s16 *);
extern u32 D_8010E6F8[];
void func_80105290(StgRec *arg0);
void func_801052F8(ObjHdr *h);
void func_8002C8CC(u8 *, s32, s32, s32);
extern u32 D_8010E700[];
void func_8010533C(ObjHdr *h);
void func_80105A84(StgRec *arg0, s32 arg1);
void func_80105BD4(u8 *arg0, u8 arg1);
void func_80105BF4(u8 *arg0, u8 arg1);
s32 func_80048DAC(StgPos *);
s32 func_8004B414(u8 *);
s32 func_80105DC0(StgRec *arg0, u32 *arg1);
extern u32 D_8010E708[];
void func_80105E94(StgRec *arg0);
void func_8001A050(s16 id, StgPos *pos);
void func_80105408(void);
void func_80105F30(StgRec *arg0);
s32 func_80105DC0(StgRec *, u32 *);
void func_80105FC4(StgRec *r);
void func_801060AC(StgRec *arg0);
void func_801060F8(StgRec *arg0);
extern u32 D_8010E71C[];
void func_8010617C(StgRec *arg0);
void func_801061E4(ObjHdr *h);
void func_80106284(StgRec *arg0);
void func_801062D0(StgRec *arg0);
void func_8010631C(StgRec *arg0);
void func_80106368(StgRec *arg0);
void func_801063B4(StgRec *arg0);
void func_80106400(StgRec *arg0);
void func_8010644C(StgRec *arg0);
void func_80106498(StgRec *arg0);
extern u32 D_8010E768[];
extern u8 D_8010E724[];
extern u8 D_8010E764[];
void func_801064E4(StgRec *arg0);
void func_80106228(StgRec *);
void func_801064E4(StgRec *);
void func_801065AC(ObjHdr *h);
typedef void StgFnU8(u8 *);
extern u32 D_8010E788[];
void func_80106604(ObjHdr *h);
void func_801066F4(u8 *h);
void func_80106A34(u8 *arg0);
void func_80106AB0(StgRec *arg0);
void func_80106AFC(StgRec *arg0);
void func_80106B48(StgRec *arg0);
void func_80106B94(StgRec *arg0);
void func_80106BE0(StgRec *arg0);
void func_80106C2C(StgRec *arg0);
void func_80106D08(StgRec *arg0);
extern u32 D_8010E794[];
void func_80106D54(StgRec *arg0);
void func_80106A54(StgRec *);
void func_80106DBC(ObjHdr *h);
extern u32 D_8010E7B0[];
void func_80106E14(ObjHdr *h);
extern u8 D_8010E7B4[];
void func_8010706C(StgRec *arg0);
extern u32 D_8010E7C0[];
void func_80107244(ObjHdr *h);
void func_80107334(StgRec *arg0);
void func_80107434(StgRec *arg0);
void func_8010748C(StgRec *arg0);
void func_8010756C(StgRec *arg0);
void func_80107668(StgRec *arg0);
extern u32 D_8010E7E0[];
void func_801076BC(ObjHdr *h);
extern u8 D_8010E800[];
extern u8 D_8010E80C[];
extern u16 D_8010E818[];
void func_80107820(StgRec *arg0);
void func_801079A0(StgRec *arg0);
void func_8001E3F0(s32);
s32 func_801084A0(StgRec *arg0);
void func_80108424(StgRec *arg0, u32 arg1);
void func_80108558(StgRec *arg0, u32 arg1);
void func_801085E4(StgRec *arg0, s32 arg1);
s32 func_80108654(StgRec *r);

s32 func_80030254(u8 *, StgRec *);

/* The per-frame step of a walking stage object (the same handler in six overlays; the object is unknown). It sends the object to state 6 when bit 0x20000000
 * of its flag word (sub->fC) is set and to state 4 when the hit check says so; otherwise it stores the distance to the player (sub->dist) and runs the sub-state f09:
 * 0 draws a random countdown (sub->countdown) and falls into 1, which walks (speed f44 = 0x80 and animation 2 within 300 units of the player, else 0x40 and animation 1),
 * moves the record and reads the hit mask; when the target point sub->target is farther than the byte f0D times 128 it takes sub-state 0xA with a countdown of
 * f0D * 4, else it steers by the heading step f66 and counts the countdown down, at 0 it draws a short new one (1..32) and goes to 2; 2 waits for the animation to
 * end (fA7 < 0), stops it and goes to 3, which counts the countdown down to 0 and returns to 0; 10 turns toward sub->target and goes to 11 when the turn is done; 11 and 15
 * keep walking while the countdown runs; 20 turns toward the heading sub->heading and goes to 1. */
void func_801079C0(StgRec *obj) {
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
    if (func_801084A0(obj) != 0) {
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
        if (!(func_80108654(obj) & 0xFF)) {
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
        func_80108558(obj, hit);
        limit = obj->f0D;
        if (limit != 0 && limit < (func_800302E4((u8 *)&obj->pos, (u8 *)&sub->target) >> 7)) {
            obj->f44 = 0x80;
            if ((u8)obj->fAC != 2) {
                func_800322A8((u8 *)obj, 2, 0);
            }
            sub->countdown = (s32)((u32)(u8)obj->f0D << 0x18) >> 0x16; /* the signed byte times 4 as shifts; the plain (s8)obj->f0D * 4 changes the code (36 listing lines, the function size) */
            obj->f09 = 0xA;
        } else {
            func_80108424(obj, hit);
            obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
            func_801085E4(obj, hit);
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
        if (!(func_80108654(obj) & 0xFF)) {
            break;
        }
    case 15:
        func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
        func_80108558(obj, func_8004B414((u8 *)obj));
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

s32 func_80030254(u8 *, StgRec *);
void func_800322A8(u8 *, s32, s32);

void func_80107D1C(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_80107DCC);

void func_80107FA4(StgRec *arg0) {
    arg0->f08 = 1;
    arg0->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_80107FB4);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_801081E0);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_80108424);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_801084A0);

void func_80108558(StgRec *arg0, u32 arg1) {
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

void func_801085E4(StgRec *arg0, s32 arg1) {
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

s32 func_80030418(u8 *, u8 *, s16 *, s32 *);
extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */

s32 func_80108654(StgRec *r) {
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

void func_801087C4(StgRec *arg0) {
    D_80113E98 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80113E94), 0x2A, 0x33, 6));
}

void func_80108820(StgRec *arg0) {
    D_80113EA0 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80113E9C), 0x2A, 0x33, 6));
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_8010887C);

typedef struct {
    u16 f0;
    u16 f2;
    u16 f4;
} SceneEnt;

void func_8010887C(void *);
extern u8 D_800C4C48[];
extern s32 D_800C4C64;
extern u32 D_8010E864[], D_8010E870[];
extern u32 D_80113EA4, D_80113EA8;

void func_801089A4(void *arg0) {
    SceneEnt *e;
    u8 *scene;

    scene = D_800C4C48;
    e = PS1_P(SceneEnt, D_80113EA4);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)e->f2 == D_800C4C64)) { /* PS1-layout */
        D_80113E94 = D_8010E864[e->f4];
        func_801087C4((StgRec *)arg0);
        D_80113EA4 += 6;
    }
    e = PS1_P(SceneEnt, D_80113EA8);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)&scene[8]) && ((s32)e->f2 == *(s32 *)&scene[0x1C])) { /* PS1-layout */
        D_80113E9C = D_8010E870[e->f4];
        func_80108820((StgRec *)arg0);
        D_80113EA8 += 6;
    }
    func_8010887C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_80108AEC);

void func_80108B9C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state++;
    }
}

void func_80108BE8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->state++;
    }
}

void func_80108C34(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        arg0->state++;
    }
}

void func_80108C80(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->state++;
    }
}

void func_801089A4(void *);
extern u32 D_8010E8E0[];

void func_80108CCC(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E8E0[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
    func_801089A4(arg0);
}

void func_80108AEC(StgRec *);
void func_80108D3C(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80108AEC((StgRec *)h);
    }
    func_80108CCC((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

extern u32 D_8010E8FC[];

void func_80108D94(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8010E8FC[arg0->f08])(arg0);
    func_8002D320(arg0->f88, 0x110010, func_8002D404(0, 0x33, 0x37, 5));
    func_8002D320(arg0->f88, 0x130012, func_8002D404(0, 0x33, 0x37, 5));
}

extern s32 D_8010E8F0;

void func_80108E2C(StgRec *arg0) {
    *(u16 *)&arg0->f4E0[0] = 2; /* PS1-layout */
    arg0->f10 = PS1_A(&D_8010E8F0);
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f44 = 0;
    arg0->f48 = 0;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f78 = 0;
    arg0->f09 = 0;
    arg0->f00 |= 2;
    *(u16 *)&arg0->f4E0[10] = (u16)arg0->f56; /* PS1-layout */
    func_8002F9C4((u8 *)arg0, 0);
    *(u32 *)&arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x42100200; /* PS1-layout */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = arg0->f08 + 1;
}

void func_801093EC(s32 arg0);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
extern u32 D_8010E908[];

void func_80108EDC(StgRec *arg0) {
    StgMove *m;
    u8 temp_a1;
    u16 *t;

    arg0->fAD = ((u8 *)arg0)[0xAC]; /* PS1-layout */
    m = (StgMove *)arg0;
    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2 = m->fix;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    t = (u16 *)&arg0->f4E0;
    if (*t & 2) {
        func_801093EC((s32)PS1_A(arg0));
    }
    PS1_FN(StgFn, D_8010E908[arg0->f09])(arg0);
    temp_a1 = ((u8 *)arg0)[0xAC]; /* PS1-layout */
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x32, 0x2AB, 0);
    }
    if (!(*t & 4)) {
        func_80051B68((u8 *)arg0, 1, -1, 0);
    }
}

void func_80109028(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_8003187C(arg0);
}

extern u32 D_8010E910[];

void func_80109048(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E910[arg0->state])(arg0);
}

extern u8 D_8010E91C[];

void func_80109084(StgRec *arg0) {
    u8 idx;
    u8 st;
    u8 val;

    arg0->fAC = 0;
    idx = rand() & 0xF;
    st = arg0->state + 1;
    val = D_8010E91C[idx];
    *(s16 *)&arg0->f4E0[8] = (s16)val; /* PS1-layout */
    arg0->state = st;
}

void func_801090D0(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = *(u16 *)&arg0->f4E0[8] /* PS1-layout */ - 1;
    *(u16 *)&arg0->f4E0[8] = temp_v0; /* PS1-layout */
    if (((u32)temp_v0 << 0x10) == 0) {
        arg0->fAC = 9;
        arg0->state = arg0->state + 1;
    }
}

void func_80109104(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_8010E92C[];

void func_80109120(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E92C[arg0->f4E0[3]])(arg0);
}

void func_8010915C(StgRec *arg0) {
    StgTabRec *t = (StgTabRec *)arg0->f4E0;
    s32 var_v0;
    u8 temp_v0;

    temp_v0 = arg0->fAC;
    arg0->fAC = 0U;
    arg0->f4E0[3] = (u8)(arg0->f4E0[3] + 1);
    t->f04 = (s16)(u16)arg0->f56;
    arg0->f4E0[2] = temp_v0;
    if (func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) {
        var_v0 = -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800);
    } else {
        var_v0 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800);
    }
    var_v0 = (s32)((u32)var_v0 >> 3);
    t->f06 = (s16)var_v0;
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

void func_80109228(StgRec *arg0) {
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56,
                                                     *(s16 *)&arg0->f4E0[6] /* PS1-layout */)) & 0xFFF);
    if (D_80098A58 & 0x200000) {
        arg0->fAC = 9;
        arg0->f4E0[3] = (u8)(arg0->f4E0[3] + 1);
    }
    if (D_800987B0 == 0) {
        arg0->f4E0[3] = 3U;
        arg0->fAC = 0;
        *(u16 *)&arg0->f4E0[0] = (u16)(*(u16 *)&arg0->f4E0[0] & 0xFFFB); /* PS1-layout */
    }
}

void func_801092C8(StgRec *arg0) {
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, ((StgTabRec *)arg0->f4E0)->f06)) & 0xFFF);
    if (arg0->fA7 < 0) {
        arg0->fAC = 0;
        arg0->f4E0[3] = (u8)(arg0->f4E0[3] - 1);
    }
    if (D_800987B0 == 0) {
        arg0->f4E0[3] = 3;
        arg0->fAC = 0;
        *(u16 *)arg0->f4E0 = (u16)(*(u16 *)arg0->f4E0 & 0xFFFB);
    }
}

void func_80109358(StgRec *arg0) {
    s16 temp_v0;
    u8 temp_a0;
    u16 flags;
    u16 pos;

    temp_v0 = func_80031D5C(*(s16 *)&arg0->f4E0[4] /* PS1-layout */, arg0->f56, *(s16 *)&arg0->f4E0[6] /* PS1-layout */);
    if ((((u32)temp_v0 << 0x10) == 0) || (func_8001DA58(0x4EU) != 0)) {
        temp_a0 = arg0->f4E0[2];
        flags = *(u16 *)&arg0->f4E0[0]; /* PS1-layout */
        arg0->f09 = 1;
        arg0->fAC = temp_a0;
        *(u16 *)&arg0->f4E0[0] = flags | 2; /* PS1-layout */
        return;
    }
    pos = arg0->f56;
    arg0->f56 = (s16)((pos + temp_v0) & 0xFFF);
}

void func_801093EC(s32 arg0) {
    StgRec *obj;

    obj = PS1_P(StgRec, D_800B5334);
    if (D_800B5334 == arg0) {
        obj->f09 = 1;
        obj->f4E0[3] = 0;
        *(u16 *)&obj->f4E0[0] = (u16)((*(u16 *)&obj->f4E0[0] | 4) & 0xFFFD); /* PS1-layout */
    }
}

void func_80109420(StgRec *arg0) {
    D_80113EB0 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80113EAC), 0x33, 0x37, 5));
}

void func_8010947C(StgRec *arg0) {
    D_80113EB8 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80113EB4), 0x33, 0x37, 5));
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_801094D8);

void func_801094D8(StgRec *);
extern u32 D_8010E990[], D_8010E9A0[];
extern u32 D_80113EBC, D_80113EC0;

void func_80109600(StgRec *arg0) {
    SceneEnt *e;
    u8 *scene;

    scene = D_800C4C48;
    e = PS1_P(SceneEnt, D_80113EBC);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)(D_800C4C48 + 8)) && ((s32)e->f2 == D_800C4C64)) { /* PS1-layout */
        D_80113EAC = D_8010E990[e->f4];
        func_80109420(arg0);
        D_80113EBC += 6;
    }
    e = PS1_P(SceneEnt, D_80113EC0);
    if ((*(u8 *)&e->f0 != 0xFF) && (e->f0 == *(u16 *)&scene[8]) && ((s32)e->f2 == *(s32 *)&scene[0x1C])) { /* PS1-layout */
        D_80113EB4 = D_8010E9A0[e->f4];
        func_8010947C(arg0);
        D_80113EC0 += 6;
    }
    func_801094D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801079C0", func_80109748);

void func_801097F8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_80109844(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state++;
    }
    func_8002FEA4((u8 *)arg0, 0x3D, 0, 0);
}

void func_801098A4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
    }
}

void func_801098F0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state++;
    }
}

void func_8010993C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}
