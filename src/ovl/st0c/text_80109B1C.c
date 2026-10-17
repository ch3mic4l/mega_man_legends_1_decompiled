#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62;
extern u8 D_8010CB98[8];
extern StgEnt8 D_8010CBA0[];
void func_80108B10(StgRec *);
s16 func_801055D0(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80031988(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_8010C0BC[];
extern u8 D_8010C1FC[];
extern u8 D_8010C200[];
extern u8 D_8010C2BC[];
extern u8 D_8010C2FC[];
extern u8 D_8010C300[];
void func_80100BB0(void);
void func_80100DE8(void);
extern u8 D_800989F8[];
extern u32 D_8010C848[];
extern u32 D_8010C888[];
s32 func_8001DA58(u32 arg0);
typedef s32 StgFnR(StgRec *);
void func_80100E34(void);
u8 *func_8001EAE8(u8 *rec);
extern u8 D_8010CB70[];
void func_80100ED4(StgRec *arg0);
void func_8001DF10(void *);
extern u8 D_8010CB40[];
void func_80100F58(StgRec *arg0);
void func_80100FA4(StgRec *arg0);
void func_80100FAC(StgRec *arg0);
void func_80100FF8(StgRec *arg0);
extern u8 D_8010CBC0[];
void func_8003786C(s32);
void func_80101000(StgRec *arg0);
void func_801010AC(StgRec *arg0);
extern u8 D_8010CB48[];
void func_801010DC(StgRec *arg0);
void func_80101130(StgRec *arg0);
extern u8 D_8010CB50[];
void func_80101184(StgRec *arg0);
extern u8 D_8010CB58[];
void func_801011D8(StgRec *arg0);
extern u8 D_8010CB60[];
void func_8010122C(StgRec *arg0);
extern u8 D_8010CB68[];
void func_80101280(StgRec *arg0);
s32 func_80101330(StgRec *h);
extern s8 Game_stage[];
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C356E;
extern s8 D_800C356F;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_80101350(s32 arg0);
void func_80101398(StgRec *arg0);
void func_801013C0(StgRec *arg0);
void func_8010143C(StgRec *arg0);
void func_8010148C(StgRec *arg0);
void func_801015E0(StgHdlRec *h);
void func_801016DC(StgHdlRec *h);
void func_80101968(StgHdlRec *arg0);
typedef void StgU8Fn(u8 *);
extern u32 D_8010CE74[];
void func_80101CB8(ObjHdr *arg0);
void func_80102114(u8 *arg0);
void func_801028DC(StgRec *arg0);
s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
void func_8001A050(s16 id, StgPos *pos);
extern u32 D_80098844;
extern u8 D_8010CEB4[4];
s32 func_80102A60(StgRec *arg0);
extern u32 D_8010D414[];
void func_80102CB8(StgRec *arg0);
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
extern u8 D_8010D408[];
void func_800322A8(u8 *, s32, s32);
void func_80102EB4(StgRec *);
void func_80102CF4(StgRec *arg0);
extern s32 D_8010CEB8[][3];
extern u32 D_8010D420[];
u8 func_80105620(StgRec *, s32, s32);
void func_80105478(StgRec *);
s32 func_80048E6C(u8 *);
void func_80032488(void *);
void func_8002C8CC(u8 *, s32, s32, s32);
void func_80051B68(u8 *, s32, s32, u32);
void func_80102EB4(StgRec *arg0);
void func_80103070(u8 *arg0);
extern u32 D_8010D444[];
void func_80103090(StgRec *arg0);
extern u8 D_8010D454[][16];
s32 func_80105580(s32);
void func_801030CC(StgRec *arg0);
s32 func_801054E0(s32);
void func_8010313C(StgRec *arg0);
void func_801031B0(StgRec *arg0);
void func_80103218(StgRec *arg0);
extern u32 D_8010D494[];
void func_80103234(StgRec *arg0);
void func_80103270(StgRec *arg0);
extern u8 D_8010D500[][16];
extern u8 D_8010D4C0[];
s32 func_80105590(u8);
extern u8 D_8010D520[];
void func_801032C8(StgRec *arg0);
void func_8010342C(StgRec *arg0);
void func_80103510(u8 *arg0);
s16 func_80031D5C(s32, s32, s32);
void func_80103538(StgRec *arg0);
void func_801035B4(StgRec *arg0);
void func_80103630(StgRec *arg0);
void func_80103694(StgRec *arg0);
void func_8010377C(StgRec *arg0);
void func_80103838(StgRec *arg0);
void func_801038DC(StgRec *arg0);
extern u32 D_8010D530[];
void func_80103920(StgRec *arg0);
void func_8010395C(StgRec *arg0);
extern u8 D_8010D55C[][16];
extern u8 D_8010D54C[];
void func_80103990(StgRec *arg0);
void func_80103AFC(StgRec *arg0);
/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_80105620(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_80105580(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj);
void func_80103E00(u8 *arg0);
void func_80103E28(StgRec *arg0);
void func_80103ED0(StgRec *arg0);
extern u32 D_8010D58C[];
void func_80103F5C(StgRec *arg0);
void func_80103F98(StgRec *arg0);
void func_8010421C(StgRec *arg0);
void func_801043BC(u8 *arg0);
void func_801043E4(StgRec *arg0);
void func_8010448C(StgRec *arg0);
void func_801044F0(StgRec *arg0);
extern u32 D_8010D5F8[];
void func_80104540(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_8010457C(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0;
void func_80104668(StgRec *arg0);
void func_8010473C(StgRec *arg0);
u8 func_801047E0(StgRec *arg0);
void func_80104864(StgRec *arg0);
extern u32 D_8010D608[];
void func_80104928(StgRec *arg0);
void func_80104964(StgRec *arg0);
void func_80104A50(StgRec *arg0);
void func_80104B24(StgRec *arg0);
extern u32 D_8010D614[];
void func_80104BE8(StgRec *arg0);
void func_80104C24(StgRec *arg0);
void func_80104D78(StgRec *arg0);
void func_80104DC8(StgRec *arg0);
extern u32 D_8010D62C[];
void func_80104E2C(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80039FAC(s32 *, s32, s32, s32);
s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
void func_80104E68(StgRec *arg0);
u32 func_8003A13C(void);
void func_80104FC8(StgRec *arg0);
s32 func_80039E18(void);
void func_80105050(StgRec *arg0);
void func_80105108(StgRec *arg0);
void func_80105160(StgRec *arg0);
extern u32 D_8010D640[];
void func_80105234(StgRec *arg0);
void func_80105270(StgRec *arg0);
void func_80105358(StgRec *arg0);
void func_801053D8(StgRec *arg0);
extern u32 D_800B5334;
void func_80105478(StgRec *arg0);
s32 func_801054E0(s32 arg0);
s32 func_80105580(s32 arg0);
s32 func_80105590(u8 arg0);
extern u8 D_8010D398[];
s16 func_801055D0(StgRec *arg0, s32 arg1);
extern u32 D_8010D64C[];
void func_801056C8(ObjHdr *h);
void func_80105E10(StgRec *arg0, s32 arg1);
void func_80105F60(u8 *arg0, u8 arg1);
void func_80105F80(u8 *arg0, u8 arg1);
s32 func_80048DAC(StgPos *);
s32 func_8004B414(u8 *);
s32 func_8010614C(StgRec *arg0, u32 *arg1);
extern u32 D_8010D654[];
void func_80106220(StgRec *arg0);
void func_80105794(StgRec *);
void func_801062BC(StgRec *arg0);
void func_80106350(StgRec *r);
extern u32 D_8010D674[];
void func_801063C8(ObjHdr *h);
/* The block at 0x2E8 of the record as func_801065E4 keeps its address in a register (PS1-layout: offsets from 0x2E8 in the comments; StgRec's f2F0, f328, f32A,
 * f32C, f332, f333 and f334). The word at +8 collects the damage taken (low 24 bits). */
typedef struct {
    u16 f00;        /* 0x00 (the effect position x, copied from f180[0]) */
    u16 f02;        /* 0x02 (y) */
    u16 f04;        /* 0x04 (z) */
    u8 pad06[2];
    u32 f08;        /* 0x08 (StgRec f2F0) */
    u8 pad0C[0x34];
    u16 f40;        /* 0x40 (StgRec f328): hit counter */
    u16 f42;        /* 0x42 */
    u16 f44;        /* 0x44 (StgRec f32C), copied to the scratchpad halfword 0x132 */
    u8 pad46[4];
    u8 f4A;         /* 0x4A (StgRec f332): flag bits */
    u8 f4B;         /* 0x4B */
    u8 f4C;         /* 0x4C */
    u8 pad4D[3];
} StgBlk2E8;
STATIC_ASSERT(sizeof(StgBlk2E8) == 0x50, stgblk2e8_size);
void func_801068D8(u8 *arg0);
void func_801068F8(StgRec *arg0);
void func_80017684(s32 *src, s32 *dst, s32 count);
void func_8003346C(u8 *);
extern u32 D_8010D69C[];
void func_80107A58(ObjHdr *h);
extern u32 D_8010D6A8[];
void func_80107D58(StgRec *arg0);
void func_80107E64(StgRec *arg0);
void func_80108740(StgRec *arg0, s16 arg1, s16 arg2);
extern u32 D_8010D6B8[];
void func_801087C8(ObjHdr *arg0);
void func_801088B8(StgRec *arg0);
void func_801089B8(StgRec *arg0);
s32 func_800302E4(u8 *, u8 *);
void func_80108BEC(StgRec *arg0);
void func_80108A10(StgRec *arg0);
void func_80108AF0(StgRec *arg0);
extern u32 D_8010D6F0[];
void func_80108C40(StgRec *arg0);
void func_8002CA10(void *, s32, s32, s32);
void func_80037738(s32 a, s32 b);
extern u8 D_8010D6D8[12];
extern u8 D_8010D6E4[12];
extern u8 D_8010D6D9[11]; /* PS1-layout: elements 1, 3, .. 11 of the 12-byte pair table D_8010D6D8 */
extern u8 D_8010D6E5[11]; /* PS1-layout: the same for the table D_8010D6E4 */
void func_80108EA0(StgRec *arg0);
void func_80109174(StgRec *arg0, StgFx *arg1);
void func_801091B4(StgRec *arg0, StgFx *arg1);
extern u32 D_8010D6FC[];
void func_801091E4(StgFx *arg0);
extern u32 D_8010D704[];
void func_80109220(StgFx *arg0);
extern u8 D_8010D7AC[];
extern u8 D_8010D7B8[];
void func_80109480(StgRec *);
void func_8010A0B4(StgRec *);
void func_80109368(StgRec *arg0);
s32 func_80042238(u8 *);
extern u8 D_8010D7A8[];
extern u32 D_8010D714[];
void func_80109480(StgRec *arg0);
void func_80109648(StgRec *arg0);
extern u8 D_8010D738[];
void func_8010979C(StgRec *arg0);
void func_8010A048(StgMove *arg0);
void func_80109814(StgRec *arg0);
void func_8001D648(u32);
extern u8 D_8010D730[];
/* The behaviour step of a stage object that goes through scripted modes (no twin of it was found in another overlay; which object it is was not seen). The byte at +0xEC is the mode.
 * Mode 2 is a four-step sequence on the state byte f0A: state 0 waits for bit 27 of D_80098A58 to clear, plays sound 0x17 and stops the speed f44; state 1 waits for bit 0 of the
 * flag byte sub[0x22] (+0xEE) and the D_80098A58 bit to clear and calls func_8001D648 (0x140006); state 2 plays sound 0x16; state 3 waits for the D_80098A58 bit, plays effect 0x17C and
 * calls the handler func_8010979C, back to state 0. Modes 5, 7 and 10 each wait for one bit (2, 4, 8) of sub[0x22] to clear (while it is set the speed is held at 0 and effect 0x17D
 * plays once, sub[0x23] marks it), then reset f09, play effect 0x17C if stopped and call func_8010979C (mode 10 also calls func_8001D648 (0x140009)). Mode 12 is a three-state
 * sequence: state 0 plays effect 0x17D, then (D_80098A58 bit clear) sound 0x18 and stores the distance func_800302E4 gives between two entries of the table D_8010D730 (index sub[0x20])
 * in the words at +0xDC and +0xE0; state 1 plays effect 0x17B with f09 = 4; state 2 counts the byte sub[0x21] down, then f09 = 1, f4C = 0xF, effect 0x17E. Mode 13 slows the speed f44 by f4C
 * while it is positive (moving the record, func_8002FEA4), then stops: f03 = 1, f08, f09 and f0A cleared and D_800C1B89/D_800C1B8A set to 0xC and 0. Any other mode resets f09 and calls
 * func_8010979C. */
void func_80109B1C(StgRec *obj) {
    u8 *sub = (u8 *)obj + 0xCC; /* PS1-layout */
    u8 st;

    switch (*((u8 *)obj + 0xEC) /* PS1-layout */) {
    case 2:
        st = obj->state;
        if (st == 0) {
            if (!(D_80098A58 & 0x08000000)) {
                func_80053A08(0, 0x17);
                obj->f44 = 0;
                obj->state = obj->state + 1;
            }
        } else if (st == 1) {
            if (!(sub[0x22] & 1) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                obj->state = st + 1;
                func_8001D648(0x140006);
            }
        } else if (st == 2) {
            func_80053A08(0, 0x16);
            obj->state = obj->state + 1;
        } else if (st == 3) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 0;
                func_8001A050(0x17C, &obj->pos);
                obj->f44 = 0;
                func_8010979C(obj);
                obj->state = 0;
            }
        }
        break;
    case 5:
        if (!(sub[0x22] & 2)) { /* PS1-layout */
            obj->state = obj->state + 1;
        } else {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            obj->f44 = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->f44 == 0) {
                func_8001A050(0x17C, &obj->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            func_8010979C(obj);
            obj->state = 0;
        }
        break;
    case 7:
        if (!(sub[0x22] & 4)) { /* PS1-layout */
            obj->state = obj->state + 1;
        } else {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            obj->f44 = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->f44 == 0) {
                func_8001A050(0x17C, &obj->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            func_8010979C(obj);
            obj->state = 0;
        }
        break;
    case 10:
        if (!(sub[0x22] & 8)) { /* PS1-layout */
            obj->state = obj->state + 1;
        } else {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            obj->f44 = 0;
        }
        if (obj->state != 0) {
            obj->f09 = 0;
            if (obj->f44 == 0) {
                func_8001A050(0x17C, &obj->pos);
            }
            sub[0x23] = 0; /* PS1-layout */
            func_8010979C(obj);
            obj->state = 0;
            func_8001D648(0x140009);
        }
        break;
    case 12:
        if (obj->state == 0) {
            if (sub[0x23] == 0) { /* PS1-layout */
                func_8001A050(0x17D, &obj->pos);
                sub[0x23] = 1; /* PS1-layout */
            }
            if (!(D_80098A58 & 0x08000000)) {
                s32 dist;
                obj->state = obj->state + 1;
                func_80053A08(0, 0x18);
                dist = func_800302E4(D_8010D730 + sub[0x20] /* PS1-layout */ * 8, D_8010D730 + 0x10 + sub[0x20] * 8); /* PS1-layout */
                *(s32 *)(sub + 0x10) = dist; /* PS1-layout */
                *(s32 *)(sub + 0x14) = dist; /* PS1-layout */
                obj->f44 = 0;
            }
        } else if (obj->state == 1) {
            if (!(D_80098A58 & 0x08000000)) {
                obj->f09 = 4;
                func_8001A050(0x17B, &obj->pos);
                obj->state = obj->state + 1;
            }
        } else {
            if (*(s8 *)(sub + 0x21) != 0) { /* PS1-layout */
                *(s8 *)(sub + 0x21) = *(s8 *)(sub + 0x21) - 1; /* PS1-layout */
            } else {
                obj->f09 = 1;
                obj->f4C = 0xF;
                func_8001A050(0x17E, &obj->pos);
                obj->state = 0;
            }
        }
        break;
    case 13:
        if (obj->f44 > 0) {
            func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
            obj->f44 = (u16)obj->f44 - (u16)obj->f4C;
        } else {
            obj->f03 = 1;
            obj->f44 = 0;
            obj->f08 = 0;
            obj->f09 = 0;
            obj->state = 0;
            D_800C1B89[0] = 0xC;
            D_800C1B8A[0] = 0;
        }
        break;
    default:
        obj->f09 = 0;
        func_8010979C(obj);
        break;
    }
}

extern u8 D_8010D740[];
void func_80109F28(StgRec *r) {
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
    func_8010A048((StgMove *)r);
    v = func_800302E4((u8 *)&r->pos, D_8010D740 + sub[0x20] * 8);
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = func_800302E4((u8 *)&r->pos, D_8010D740 + sub[0x20] * 8 - 8);
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C;
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->f44 = 0;
    }
}

void func_8001DA8C(u32 n);
void func_8010A048(StgMove *arg0) {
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

void func_8010A0B4(StgRec *arg0) {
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

extern u32 D_8010D728[];

void func_8010A15C(StgFx *arg0) {
    s32 sp10[3];

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D728[((StgRec *)arg0)->f08])((StgRec *)arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgRec *)arg0)->pos; /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x20000008);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80109B1C", func_8010A2A4);

extern u16 D_800B5206;
extern s8 D_800C1B91;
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

void func_8010A4B4(StgRec *arg0) {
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

void func_8010A570(u8 *arg0) {
    func_800318D8(arg0);
}

void func_80051BAC(u8 *rec);
extern u32 D_8010D7D0[];

/* ObjCallR handler (objhdr.h): no result. */
void func_8010A590(ObjHdr *h) {
    PS1_FN(StgFn, D_8010D7D0[((StgRec *)h)->f08])((StgRec *)h);
    func_80051BAC((u8 *)(StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80109B1C", func_8010A5E0);

void func_8010ACA4(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);

void func_8010A9E8(StgRec *r) {
    u16 x;
    u16 y;
    u16 z;

    if ((func_80037694((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
        } else {
            func_80031930((u8 *)r);
        }
        func_8010ACA4(r, 1);
        return;
    }
    r->f34 = r->f1C;
    *(u32 *)((u8 *)r + 0x38) = r->f20; /* PS1-layout: the words at +0x38 and +0x3C */
    *(u32 *)((u8 *)r + 0x3C) = r->f24; /* PS1-layout */
    r->f40 = r->f28;
    *(StgPos *)((u8 *)r + 0x2C) = r->pos; /* PS1-layout: the copy of the position at +0x2C */
    if (r->f0B-- != 0) {
        r->f1C += (u32)(s32)r->f44 << 8;
        r->f20 += (u32)(s32)r->f46 << 8;
        r->f24 += (u32)(s32)r->f48 << 8;
        x = *(u16 *)((u8 *)r + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
        y = *(u16 *)((u8 *)r + 0x22); /* PS1-layout */
        z = *(u16 *)((u8 *)r + 0x26); /* PS1-layout */
        r->pos.x = x;
        *(u16 *)((u8 *)r + 0xAC) = x; /* PS1-layout: fAC/fAD as one halfword */
        r->pos.y = y;
        r->fAE = y;
        r->pos.z = z;
        r->fB0 = z;
    } else {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
            return;
        }
        func_80031930((u8 *)r);
        return;
    }
    Stg_near_obj_register(r);
}

extern s8 D_800B5321;

/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with func_8003430C. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (func_800375D4(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
void Stg_near_obj_register(StgRec *obj) {
    s16 rel_pos[4]; /* func_8003430C copies 8 bytes from its first argument: the fourth halfword is never written (stack residue on the PS1) */
    s32 player_val;

    PS1_RESIDUE(rel_pos[3]);
    player_val = func_800375D4(D_800B51B0, 2);
    rel_pos[0] = obj->pos.x * 2 - *(u16 *)((u8 *)obj + 0x2C); /* PS1-layout: the copy of the position at +0x2C */
    rel_pos[1] = obj->pos.y * 2 - *(u16 *)((u8 *)obj + 0x2E); /* PS1-layout */
    rel_pos[2] = obj->pos.z * 2 - *(u16 *)((u8 *)obj + 0x30); /* PS1-layout */
    if (D_800B5321 == 0) {
        player_val = 0x1000;
    }
    if (obj->f03 & 0x40) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0xA000, obj->f01, (u8 *)obj + 0xC4, 0x08000005, 0, 0x80);
    } else if (obj->f0C != 0) {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x6000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    } else {
        func_8003430C((u8 *)rel_pos, 0x20, (u8 *)obj + 0x14, 0x20, 0x200, 0x4000, obj->f01, (u8 *)obj + 0xC4, player_val | 0x08000000, 0, 0x80);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80109B1C", func_8010ACA4);

extern u32 D_8010D7D8[];
extern u32 D_8010D7E0[];

void func_8010ADA4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u32 handler;

    if (arg0->f0D == 0) {
        handler = D_8010D7E0[arg0->f03];
    } else {
        handler = D_8010D7D8[arg0->f08];
    }
    PS1_FN(StgFn, handler)(arg0);
}

void func_8010AE10(StgRec *arg0) {
    StgFx *a = (StgFx *)arg0;
    StgFx *n;

    if (!(a->f0B & 0xF)) {
        n = (StgFx *)func_80031618();
        n->kind = 3;
        n->f2 = a->f0C;
        n->f3 = a->f3;
        n->f0C = a->f0C;
        n->f0D = 1;
        n->f0E = a->f0E;
        n->f1C = a->f1C;
        n->f1E = a->f1E;
        n->f20 = a->f20;
        if ((s8)n->f0E == 7) {
            n->f14 = 0x3D48000E;
        } else {
            n->f14 = 0x3D48002E;
        }
        n->f18 = 0x2E000000;
        n->f22 = 0xA0;
        n->f23 = 0x60;
        n->f24 = 0x10;
        if (n->f3 == 0) {
            n->f0B = 0x4E;
        } else {
            n->f0B = 0xF0;
        }
    }
    if (a->f0B >= 0x10) {
        func_80031988((u8 *)a);
    }
    a->f0B++;
}

extern s32 D_8010D7E8[];

void func_8010AF34(StgRec *arg0) {
    StgFx *fx = (StgFx *)arg0;

    switch (fx->f3) {
    case 0:
        if (fx->f0B < 0x3F) {
            if (fx->f0B < 0x21) {
                fx->f18 -= D_8010D7E8[(s8)fx->f0E] * 4;
            }
        } else {
            fx->f18 += D_8010D7E8[(s8)fx->f0E] * 8;
        }
        break;
    case 1:
        if (fx->f0B >= 0xE1) {
            fx->f18 += D_8010D7E8[(s8)fx->f0E] * 8;
        }
        break;
    }
    fx->f0B--;
    if (fx->f0B == 0) {
        fx->f08++;
    }
}

void func_8010B008(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031988(arg0);
}

extern u32 D_8010D808[];

void func_8010B028(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D808[arg0->f08])(arg0);
}

INCLUDE_RODATA("asm/us/ovl/st0c/nonmatchings/text_80109B1C", D_801000E4);

INCLUDE_RODATA("asm/us/ovl/st0c/nonmatchings/text_80109B1C", D_801000E8);

typedef struct {
    s8 b[3];
} Tri3;
PS1_LAYOUT(Tri3, 3);
extern Tri3 D_801000E4;
extern Tri3 D_801000E8;

/* The set-up step of a short effect (the same function as st10 func_8010EB64; the effect is not identified): the record is an
 * StgFx slot, its sub-type byte f3 picks the set-up. It always sets bit 1 of the kind byte, then fills the shape word f14, the colour word f18 (a 0x2E command with its
 * rgb), the two size bytes f22/f23, the lifetime/height f24, the colour step f26 and the state f08 (and f09 and the byte pair f0A/f0B): sub-type 0 and 1 make the plain
 * shapes (1 picks one of three colours by f0C: red, green, yellow), 2 the third shape, 3 the larger one: it reads a lifetime and a new f0C from the two byte triples
 * D_801000E4/D_801000E8 indexed by f0C and sets bit 5 of the kind byte, 4 the last, also with bit 5. Any other sub-type only sets the kind bit. */
void func_8010B064(StgRec *rec) {
    StgFx *fx = (StgFx *)rec; /* the table calls this handler with the record; this view is the effect layout it fills */
    struct {
        Tri3 a;
        s8 pad[5]; /* unused: gives the 16-byte frame and puts b at +8 */
        Tri3 b;
    } tables;

    fx->kind |= 2;
    switch (fx->f3) {
    case 0:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f24 = 0x30;
        fx->f08 = 1;
        fx->f18 = 0x2E808080;
        fx->f0B = 3;
        return;
    case 1:
        fx->f24 = 1;
        fx->f08 = 2;
        fx->f09 = 1;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store clears f0A and f0B */
        fx->f14 = 0x3D48000E; /* stored after the others: cc1 schedules the f0C load right after it, as the original */
        switch ((s8)fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            return;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            return;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            return;
        }
        break;
    case 2:
        /* the stores sit in this order (f14 first, f18 in the middle) so cc1 schedules them as the original does */
        fx->f14 = 0x3D48000E;
        fx->f09 = fx->f3;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f18 = 0x2E000080;
        fx->f08 = 3;
        fx->f26 = 0x10;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store clears f0A and f0B */
        fx->f24 = 0x28;
        return;
    case 3:
        fx->f14 = 0x3D48002E;
        fx->f22 = 0xE0;
        fx->f23 = 0x60;
        fx->f08 = 4;
        fx->f09 = 0xC;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store clears f0A and f0B */
        fx->f18 = 0x2E808080;
        fx->f26 = 0;
        tables.a = D_801000E4;
        tables.b = D_801000E8;
        fx->f24 = ((u8 *)&tables)[(s8)fx->f0C];
        fx->f0C = (((u8 *)&tables) + (s8)fx->f0C)[8]; /* index added to the base first, then the +8 offset, as the original */
        fx->kind |= 0x20;
        return;
    case 4:
        fx->f14 = 0x3D08000E;
        fx->f22 = 0xE0;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f09 = 0;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store clears f0A and f0B */
        fx->f26 = 0;
        fx->f24 = 0x28;
        fx->kind |= 0x20;
        return;
    }
}

void func_8010B2F4(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80109B1C", func_8010B358);

void func_8010B43C(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

void func_80031988(u8 *arg0);

void func_8010B490(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

void func_8010B500(void) {}

void func_8010B508(StgRec *arg0) {
    u16 x = arg0->f38.x + 2;
    s16 y = arg0->f38.y - 1;

    arg0->f38.y = y;
    arg0->f38.x = x;
    if (y == -100) {
        arg0->f09++;
    }
}

void func_8010B54C(void) {}

void func_8010B554(StgRec *arg0) {
    u16 x = arg0->f38.x;
    s16 y;

    arg0->f38.x = x - 2;
    y = arg0->f38.y + 1;
    arg0->f38.y = y;
    if ((u16) y == 0) {
        arg0->f09 = 0;
    }
}

extern u32 D_8010D81C[];

void func_8010B580(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D81C[arg0->f09])(arg0);
}

void func_8010B5BC(void) {}

void func_8010B5C4(StgRec *r) {
    u16 temp_v0;
    s16 temp_v1;

    temp_v0 = (u16) (r->f38.x - 2);
    temp_v1 = (s16) (r->f38.y + 1);
    r->f38.y = temp_v1;
    r->f38.x = (s16) temp_v0;
    if (temp_v1 == 0x64) {
        r->f09 = (u8) (r->f09 + 1);
    }
}

void func_8010B608(void) {}

void func_8010B610(StgRec *arg0) {
    arg0->f38.x = (s16)((u16)arg0->f38.x + 2);
    arg0->f38.y = (s16)((u16)arg0->f38.y - 1);
    if (arg0->f38.x == 0) {
        arg0->f09 = 0;
    }
}

extern u32 D_8010D82C[];

void func_8010B640(StgRec *arg0) {
    PS1_FN(StgFn, D_8010D82C[arg0->f09])(arg0);
}

void func_8010B67C(void) {}

void func_8010B684(StgRec *arg0) {
    *(s16 *)((u8 *)arg0 + 0x0C) += 0x11; /* PS1-layout */
}

void func_8010B698(StgRec *r) {
    if (r->f09 == 0) {
        func_8010B67C();
    } else {
        func_8010B684(r);
    }
}

extern u32 D_8010D83C[];

void func_8010B6D8(ObjHdr *arg0) {
    u8 *mat;
    VECTOR sv;
    s32 gap[2]; /* unused frame space (the frame has room the locals do not use) */
    s32 rm[8]; /* the rotation matrix as 8 words */
    s32 pad[16]; /* unused frame space */

    if (((StgRec *)arg0)->f08 == 0) {
        ((StgRec *)arg0)->f00 |= 4;
        func_8002F9C4((u8 *)arg0, &((StgRec *)arg0)->f03);
        *(u16 *)&((StgRec *)arg0)->f10 = 0;
        ((StgRec *)arg0)->f40 = 0x808080;
        ((StgRec *)arg0)->f08++;
    }
    PS1_FN(StgFn, D_8010D83C[((StgRec *)arg0)->f03])((StgRec *)arg0);
    mat = (u8 *)arg0 + 0x18; /* PS1-layout: matrix view at +0x18 (8 words), libgte calls */
    *(u32 *)(mat + 0x00) = 0x1000; /* PS1-layout */
    *(u32 *)(mat + 0x04) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x08) = 0x1000; /* PS1-layout */
    *(u32 *)(mat + 0x0C) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x10) = 0x1000; /* PS1-layout */
    *(u32 *)(mat + 0x14) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x18) = 0; /* PS1-layout */
    *(u32 *)(mat + 0x1C) = 0; /* PS1-layout */
    /* Matching form: the scale vector is stored z, y, x (x, y, z order swaps two stack-store offsets). */
    sv.vz = 0x1000;
    sv.vy = 0x1000;
    sv.vx = 0x1000;
    ScaleMatrix((MATRIX *)mat, &sv);
    /* Matching form: initialize the matrix with word stores; typed MATRIX halfword initialization changes 44 listing lines. */
    rm[0] = 0x1000;
    rm[2] = 0x1000;
    rm[4] = 0x1000;
    rm[1] = 0;
    rm[3] = 0;
    rm[5] = 0;
    rm[6] = 0;
    rm[7] = 0;
    RotMatrixZ(*(s16 *)((u8 *)arg0 + 0xC) /* PS1-layout */, (MATRIX *)rm);
    MulMatrix((MATRIX *)mat, (MATRIX *)rm);
}

extern u32 D_8010D848[];

void func_8010B7EC(ObjHdr *arg0) {
    PS1_FN(StgFn, D_8010D848[((StgRec *)arg0)->f08])((StgRec *)arg0);
    *(u32 *)&((StgRec *)arg0)->f48 = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80109B1C", func_8010B838);

void func_8010BE64(StgFx *fx);
void func_8010BAE8(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    StgPos sp;

    if (D_800B5334 == PS1_A(arg0)) {
        arg0->f08++;
    }
    if (arg0->f3 == 0) {
        sp = arg0->f38;
    } else {
        sp.x = arg0->f1C;
        sp.y = arg0->f1E;
        sp.z = arg0->f20;
        sp.w = 0;
        if (arg0->f3 != 3) {
            func_8010BE64(arg0);
        }
    }
    func_800341BC((u8 *)&sp, 0x28, 0, 0x8000, arg0->pad1, (u8 *)(StgRec *)arg0 + 0x48 /* PS1-layout */, 0x04000000, 0, 0x80);
}
