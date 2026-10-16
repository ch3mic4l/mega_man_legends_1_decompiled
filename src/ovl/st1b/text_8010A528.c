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
void func_80109AC8(StgRec *arg0);
extern u32 D_8010EA40[];
void func_80109B14(StgRec *arg0);
extern u32 D_8010EA5C[];
void func_80109BF0(StgFx *arg0);
extern u32 D_8010EA64[];
typedef void St1bStepFn(StgRec *);
void func_80109C2C(StgFx *arg0);
extern u8 D_8010EB0C[];
extern u8 D_8010EB18[];
void func_80109E8C(StgRec *);
void func_80109D74(StgRec *arg0);
s32 func_80042238(u8 *);
void func_8010AAC0(StgRec *);
extern u32 D_8010EA74[];
extern u8 D_8010EB08[];
void func_80109E8C(StgRec *arg0);
void func_8010A054(StgRec *arg0);
extern u8 D_8010EA98[];
void func_8010A1A8(StgRec *arg0);
void func_8010AA54(StgMove *arg0);
void func_8010A220(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_8010A528", func_8010A528);

extern u8 D_8010EAA0[];

void func_8010A934(StgRec *r) {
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
    func_8010AA54((StgMove *)r);
    v = func_800302E4((u8 *)&r->pos, D_8010EAA0 + sub[0x20] * 8);
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = func_800302E4((u8 *)&r->pos, D_8010EAA0 + sub[0x20] * 8 - 8);
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C;
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->f44 = 0;
    }
}

void func_80037738(s32 a, s32 b);

void func_8010AA54(StgMove *arg0) {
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

void func_8010AAC0(StgRec *arg0) {
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xCC))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFE; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD0))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFD; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD4))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFB; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD8))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xF7; /* PS1-layout */
    }
}

extern u32 D_8010EA88[];

void func_8010AB68(StgFx *arg0) {
    s32 sp10[3];

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(St1bStepFn, D_8010EA88[((StgRec *)arg0)->f08])((StgRec *)arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x20000008U);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_8010A528", func_8010ACB0);

extern u16 D_800B5206;
extern s8 D_800C1B91;
extern s8 Game_stage[];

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
                if ((((((D_800B5206 & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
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
        if (((((D_800B5206 & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

void func_8010AEC0(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 temp_a0 = arg0->state;
    s32 temp_v1 = temp_a0 & 0xFF;

    switch (temp_v1) {
    case 0:
        arg0->state = (u8)(temp_a0 + 1);
        *(u32 *)&arg0->f44 = 0; /* PS1-layout */
        *(u32 *)&arg0->f48 = 0; /* PS1-layout */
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

void func_8010AF7C(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_8010A528", func_8010AF9C);

extern u32 D_8010EB24[];

void func_8010B278(StgRec *arg0) {
    PS1_FN(StgFn, D_8010EB24[arg0->f08])(arg0);
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (func_8002D22C on the model at +0x14) that receives eight colour words picked by the byte at +3. */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 pad09[3];
    s8 f0C;
    u8 pad0D[7];
    u32 f14;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 f44;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->f44 + (n)) = (v))
u8 *func_8002D22C(u32, u32);
void func_8010B2B4(StgRec *arg0) {
    St05Cube *o = (St05Cube *)arg0;

    o->f00 |= 6;
    func_8002F9C4((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->f0C << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->f08 = o->f08 + 1;
    o->f44 = PS1_A(func_8002D22C(o->f14, 0x10000));
    switch (o->f03) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

s32 func_80048C60(s16 *);
void func_8010B56C(StgRec *arg0) {
    s32 a = func_80048C60((s16 *)&arg0->f38);
    s32 b = func_80048C60(D_800B51C4);

    if (a == b && func_8001DA58(0x7B1) != 0) {
        arg0->f0B = 0x18;
        arg0->f08 = arg0->f08 + 1;
    }
}

/* one table of 4 x 4 bytes; the original reaches its byte columns through four separate symbols, kept so the code matches */
extern u8 D_8010EB40[];
extern u8 D_8010EB41[];
extern u8 D_8010EB42[];
extern u8 D_8010EB43[];

typedef struct {
    u8 pad00[8];
    u8 f08;
    u8 pad09[2];
    u8 f0B;
    s8 f0C;
    u8 pad0D[0xB];
    u32 f18, f1C, f20, f24, f28;
    u8 pad2C[0x44 - 0x2C];
    u32 f44;
} St1bFade;
PS1_LAYOUT(St1bFade, 0x48);

/* Fades the colour bytes of four 0xC-byte vertex records back up by the table and spins the matrix; steps the counter down. */
void func_8010B5D8(StgRec *arg0) {
    s32 i;
    s32 k;
    s32 off;
    u8 *q;
    MATRIX *mat;
    s32 pad[4]; /* unused frame local: the original frame is 0x10 larger */

    if (((St1bFade *)arg0)->f0B != 0) {
        ((St1bFade *)arg0)->f0B--;
        /* matching form: the identity matrix is initialized word by word (ordinary MATRIX component stores change 14 lines) */
        ((St1bFade *)arg0)->f1C = 0;
        ((St1bFade *)arg0)->f24 = 0;
        ((St1bFade *)arg0)->f18 = 0x1000;
        ((St1bFade *)arg0)->f20 = 0x1000;
        ((St1bFade *)arg0)->f28 = 0x1000;
        *(s16 *)&((St1bFade *)arg0)->f20 = (s32)((u32)((St1bFade *)arg0)->f0B << 12) / 24;
        mat = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)((St1bFade *)arg0)->f0C << 10), mat);
        i = 0;
        k = 0;
        off = 0;
        do {
            /* PS1-layout: q is a 0xC-byte vertex record; its colour bytes sit at 1, 3, 5 and 7 */
            q = PS1_P(u8, ((St1bFade *)arg0)->f44) + off;
            q[1] = q[1] + D_8010EB40[k];
            i++;
            q[3] = q[3] + D_8010EB41[k];
            off += 0xC;
            q[5] = q[5] + D_8010EB42[k];
            q[7] = q[7] + D_8010EB43[k];
            k += 4;
        } while (i < 4);
        return;
    }
    ((St1bFade *)arg0)->f08++;
}

s32 func_80048C60(s16 *arg0);

void func_8010B700(StgRec *arg0) {
    s32 temp_s0;

    temp_s0 = func_80048C60((s16 *)&arg0->f38); /* PS1-layout */
    if ((temp_s0 == func_80048C60(D_800B51C4)) && (func_8001DA58(0x7B1U) == 0)) {
        arg0->f0B = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

/* Fades the colour bytes of four 0xC-byte vertex records by the table and spins the matrix; marks done after 0x18 steps. */
void func_8010B76C(StgRec *arg0) {
    s32 i;
    s32 k;
    s32 off;
    u8 *q;
    MATRIX *mat;
    s32 pad[4]; /* unused frame local: the original frame is 0x10 larger */

    if (((St1bFade *)arg0)->f0B < 0x18U) {
        ((St1bFade *)arg0)->f0B++;
        /* matching form: the identity matrix is initialized word by word (ordinary MATRIX component stores change 14 lines) */
        ((St1bFade *)arg0)->f1C = 0;
        ((St1bFade *)arg0)->f24 = 0;
        ((St1bFade *)arg0)->f18 = 0x1000;
        ((St1bFade *)arg0)->f20 = 0x1000;
        ((St1bFade *)arg0)->f28 = 0x1000;
        *(s16 *)&((St1bFade *)arg0)->f20 = (s32)((u32)((St1bFade *)arg0)->f0B << 12) / 24;
        mat = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)((St1bFade *)arg0)->f0C << 10), mat);
        i = 0;
        k = 0;
        off = 0;
        do {
            /* PS1-layout: q is a 0xC-byte vertex record; its colour bytes sit at 1, 3, 5 and 7 */
            q = PS1_P(u8, ((St1bFade *)arg0)->f44) + off;
            q[1] = q[1] - D_8010EB40[k];
            i++;
            q[3] = q[3] - D_8010EB41[k];
            off += 0xC;
            q[5] = q[5] - D_8010EB42[k];
            q[7] = q[7] - D_8010EB43[k];
            k += 4;
        } while (i < 4);
        return;
    }
    ((St1bFade *)arg0)->f08 = 1;
}

void func_8010B890(void) {}

void func_8010B898(void) {}

extern u32 D_80113CD0[];

void func_8010B8A0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 *temp_v1;

    temp_v1 = PS1_P(u32, D_80113CD0[arg0->f03]);
    PS1_FN(StgFn, temp_v1[arg0->f08])(arg0);
}

void func_800319F4(u8 *);
extern s32 D_80113BF0[];
extern u32 D_80113CAC[];

void func_8010B8E8(StgRec *arg0) {
    s32 temp_v0;
    u8 *p;

    temp_v0 = func_8003AC24(D_80113BF0[arg0->f03]);
    arg0->f20 = temp_v0;
    if (temp_v0 == 0) {
        func_800319F4((u8 *)arg0);
        return;
    }
    if (arg0->f03 == 0) {
        arg0->f0C = 0;
    } else if (arg0->f03 == 2) {
        arg0->f0C = 3;
    } else {
        arg0->f0C = 1;
    }
    arg0->f0D = 0;
    p = PS1_P(u8, D_80113CAC[arg0->f0C]);
    arg0->f0E = *p;
    arg0->f08 = arg0->f08 + 1;
}

void func_8010B998(StgRec *arg0) {
    if (func_8001DA58(0x60DU) != 0) {
        arg0->f09 = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

INCLUDE_RODATA("asm/us/ovl/st1b/nonmatchings/text_8010A528", D_801001D8);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_8010A528", func_8010B9DC);

void func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8002DD1C(u8 *arg0, s32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
extern u8 D_80113BFC[][8];
extern u8 D_80113CFC[];

void func_8010BB34(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 *var_s1;

    var_s1 = PS1_P(u8, D_80113CAC[arg0->f0C]) + arg0->f0D * 2;
    if (*var_s1 != 0) {
        func_8002DC84(sp18, arg0->f20, 0, D_80113CFC[arg0->f03]);
        arg0->f0E = arg0->f0E - 1;
        if ((s8)arg0->f0E == 0) { /* narrow test: the plain u8 compare masks with andi, the original shifts left 24 */
            var_s1 += 2;
            arg0->f0D = (u8)arg0->f0D + 1;
            if (*var_s1 == 0xFF) {
                arg0->f0D = 0;
                var_s1 = PS1_P(u8, D_80113CAC[arg0->f0C]);
            } else if (*var_s1 == 0) {
                return;
            }
            arg0->f0E = *PS1_P(u8, D_80113CAC[arg0->f0C]);
        }
        func_8002DD1C(sp10, sp18[2], 0);
        /* PS1-layout: var_s1 walks a script of byte pairs (frame time, tile index); var_s1[1] is the pair's index byte */
        sp10[0] = D_80113BFC[(s8)var_s1[1]][0];
        sp10[1] = D_80113BFC[(s8)var_s1[1]][1];
        sp10[2] = D_80113BFC[(s8)var_s1[1]][2];
        sp10[3] = D_80113BFC[(s8)var_s1[1]][3];
        sp10[4] = D_80113BFC[(s8)var_s1[1]][4];
        sp10[5] = D_80113BFC[(s8)var_s1[1]][5];
        sp10[6] = D_80113BFC[(s8)var_s1[1]][6];
        sp10[7] = D_80113BFC[(s8)var_s1[1]][7];
        func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
    }
}

s32 func_8010BDFC(void);
extern s8 D_800C1B88;

void func_8010BD54(void) {
    if (func_8010BDFC() & 0xFF) {
        if (func_8001DA58(0x235U) == 0) {
            func_80063BC8(0, 2, 0, 1);
            func_8001DA8C(0x7E5U);
            func_8001DA8C(0x7E6U);
            func_8001DA8C(0x7E7U);
            func_8001DA8C(0x235U);
            func_8001DA8C(0x212U);
            D_800C1B88 = 0;
            return;
        }
        func_80063BC8(0, 2, 0, 2);
    } else {
        func_80063BC8(0, 2, 0, 0x22);
    }
}

s32 func_8003B2D4(s32 arg0, s32 arg1);

s32 func_8010BDFC(void) {
    if (Game_stage[0] == 0x13) {
        goto ret_zero;
    }
    if (func_8001DA58(0x214U) != 0) {
        return 0;
    }
    if (func_8001DA58(0x52U) == 0) {
        return 0;
    }
    if (func_8001DA58(0x522U) == 0) {
        goto ret_zero;
    }
    if (func_8003B2D4(6, 0xFC) == 3) {
        goto ret_test;
    }
ret_zero:
    return 0;
ret_test:
    return func_8003B2D4(6, 0x120) == 3;
}

extern u32 D_80113E48[];

void func_8010BE80(StgRec *arg0) {
    PS1_FN(StgFn, D_80113E48[arg0->f08])(arg0);
}

extern u8 D_80113D01;
extern u8 D_80113D3B[];
extern u8 D_80113D75[];
extern u8 D_80113DAF[];
extern u8 D_80113DE9[];

void func_8010BEBC(StgRec *arg0) {
    u8 *r = (u8 *)arg0; /* PS1-layout: bytes 0x10..0x15 are not StgRec fields yet */

    arg0->f1C = func_8003AC24(0x130000);
    if ((arg0->f1C == 0) || ((arg0->f20 = func_8003AC24(0x130200)) == 0)) {
        func_800319F4((u8 *)arg0);
        return;
    }
    arg0->f0D = 0;
    r[0x10] = 0;
    arg0->f0F = 0;
    arg0->f0E = 0;
    arg0->f0C = 0;
    r[0x11] = D_80113D01;
    r[0x12] = D_80113D3B[*(u8 *)&arg0->f0D * 2];
    r[0x13] = D_80113D75[arg0->f0E * 2];
    r[0x14] = D_80113DAF[arg0->f0F * 2];
    r[0x15] = D_80113DE9[r[0x10] * 2];
    arg0->f08 = arg0->f08 + 1;
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_8010A528", func_8010BFA8);

extern u32 D_80113E50[];

void func_8010C1C0(StgRec *arg0) {
    PS1_FN(StgFn, D_80113E50[arg0->f08])(arg0);
}

void func_8010C1FC(StgRec *arg0) {
    arg0->f08 = 1;
}

void func_8010C208(StgRec *arg0) {
    if (func_8001DA58(0x60CU) != 0) {
        arg0->f08 = 2;
        arg0->f09 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_8010A528", func_8010C244);

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_8010A528", func_8010C3EC);
