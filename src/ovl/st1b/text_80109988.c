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
s32 func_80030254(u8 *, StgRec *);
void func_80107D1C(StgRec *arg0);
void func_80107FA4(StgRec *arg0);
void func_80108558(StgRec *arg0, u32 arg1);
void func_801085E4(StgRec *arg0, s32 arg1);
typedef struct {
    u32 w[4];
} StgWords4;
PS1_LAYOUT(StgWords4, 0x10);
s32 func_80030418(u8 *, u8 *, s16 *, s32 *);
extern StgPos D_800B5274; /* the player record's fC4 (PL_WORK +0xC4), its own symbol in the original */
s32 func_80108654(StgRec *r);
void func_801087C4(StgRec *arg0);
void func_80108820(StgRec *arg0);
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
void func_801089A4(void *arg0);
void func_80108B9C(StgRec *arg0);
void func_80108BE8(StgRec *arg0);
void func_80108C34(StgRec *arg0);
void func_80108C80(StgRec *arg0);
void func_801089A4(void *);
extern u32 D_8010E8E0[];
void func_80108CCC(StgRec *arg0);
void func_80108AEC(StgRec *);
void func_80108D3C(ObjHdr *h);
extern u32 D_8010E8FC[];
void func_80108D94(ObjHdr *h);
extern s32 D_8010E8F0;
void func_80108E2C(StgRec *arg0);
void func_801093EC(s32 arg0);
extern u32 D_8010E908[];
void func_80108EDC(StgRec *arg0);
void func_80109028(StgRec *h);
extern u32 D_8010E910[];
void func_80109048(StgRec *arg0);
extern u8 D_8010E91C[];
void func_80109084(StgRec *arg0);
void func_801090D0(StgRec *arg0);
void func_80109104(StgRec *arg0);
extern u32 D_8010E92C[];
void func_80109120(StgRec *arg0);
void func_8010915C(StgRec *arg0);
void func_80109228(StgRec *arg0);
void func_801092C8(StgRec *arg0);
void func_80109358(StgRec *arg0);
void func_80109420(StgRec *arg0);
void func_8010947C(StgRec *arg0);
void func_801094D8(StgRec *);
extern u32 D_8010E990[], D_8010E9A0[];
extern u32 D_80113EBC, D_80113EC0;
void func_80109600(StgRec *arg0);
void func_801097F8(StgRec *arg0);
void func_80109844(StgRec *arg0);
void func_801098A4(StgRec *arg0);
void func_801098F0(StgRec *arg0);
void func_8010993C(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_80109988", func_80109988);

void func_80109AC8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->state++;
    }
}

extern u32 D_8010EA40[];

void func_80109B14(StgRec *arg0) {
    PS1_FN(StgFn, D_8010EA40[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
        func_80032488(arg0);
    }
    func_80109600(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_80109988", func_80109B84);

extern u32 D_8010EA5C[];

void func_80109BF0(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8010EA5C[arg0->f3])(arg0);
}

extern u32 D_8010EA64[];
typedef void St1bStepFn(StgRec *);

void func_80109C2C(StgFx *arg0) {
    s32 sp10[3];

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(St1bStepFn, D_8010EA64[((StgRec *)arg0)->f08])((StgRec *)arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000008U);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

extern u8 D_8010EB0C[];
extern u8 D_8010EB18[];

void func_80109E8C(StgRec *);

void func_80109D74(StgRec *arg0) {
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
    arg0->f78 = (s32)PS1_A(D_8010EB0C);
    arg0->f10 = (s32)PS1_A(D_8010EB18);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->fB4 = 0x808080;
    *(u8 *)((u8 *)arg0 + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF2) = 0; /* PS1-layout */
    func_80109E8C(arg0);
}

s32 func_80042238(u8 *);
void func_8010AAC0(StgRec *);
extern u32 D_8010EA74[];
extern u8 D_8010EB08[];

void func_80109E8C(StgRec *arg0) {
    StgSubCC *sub = (StgSubCC *)((u8 *)arg0 + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (arg0->f0C == 0) {
        func_8010AAC0(arg0);
        PS1_FN(StgFn, D_8010EA74[arg0->f09])(arg0);
        /* fB0 is read as u16 then cast to s16 (lhu + sll 16 in the original); the plain s16 field loads with lh */
        if (*((u8 *)arg0 + 0xF0) == 0 /* PS1-layout */ && *(s16 *)((u8 *)pl + 0x6E) /* PS1-layout */ < (s16)*(u16 *)&pl->fB0 / 2 &&
            !(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x15);
            *((u8 *)arg0 + 0xF0) = 1; /* PS1-layout */
        }
        if (sub->f25 != 0) {
            if (pl->f71 >= 0) {
                sub->f25 = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->f25 == 0 && !(D_80098A58 & 0x08000000)) {
                func_80053A08(0, D_8010EB08[sub->f26]);
                sub->f25 = 1;
                if (sub->f26 != 2) {
                    sub->f26 = sub->f26 + 1;
                }
            }
        }
        if (pl->f184 == PS1_A(arg0)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD |= 0x40;
                func_80042238((u8 *)pl);
                func_80053A08(0, 0x13);
                arg0->f08 = 3;
                arg0->f09 = 0;
            }
        }
    }
}

void func_8010A054(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_80109988", func_8010A074);

extern u8 D_8010EA98[];

void func_8010A1A8(StgRec *arg0) {
    s32 temp_a1;
    s32 temp_v0;

    arg0->f56 = func_80031198((SVECTOR *)((u8 *)arg0 + 0x14) /* PS1-layout */, (SVECTOR *)(D_8010EA98 + *((u8 *)arg0 + 0xEC) * 8) /* PS1-layout */) & 0xFFF;
    *((u8 *)arg0 + 0x9) /* PS1-layout */ = 1;
    temp_a1 = *((u8 *)arg0 + 0xEC) * 8;
    temp_v0 = func_800302E4(D_8010EA98 + temp_a1 - 8, D_8010EA98 + temp_a1);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = temp_v0;
}

void func_8010AA54(StgMove *arg0);

void func_8010A220(StgRec *arg0) {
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
    func_8010AA54((StgMove *) arg0);
    temp_s1 = (u8 *)arg0 + 0x14 /* PS1-layout */;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */;
    temp_v0 = func_800302E4(temp_s1, D_8010EA98 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */);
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
        temp_v0_3 = func_80031198((SVECTOR *) temp_s1, (SVECTOR *) (D_8010EA98 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */)) & 0xFFF;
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

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_80109988", func_8010A380);
