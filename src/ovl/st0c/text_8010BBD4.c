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
extern u8 D_8010D740[];
void func_80109F28(StgRec *r);
void func_8001DA8C(u32 n);
void func_8010A0B4(StgRec *arg0);
extern u32 D_8010D728[];
void func_8010A15C(StgFx *arg0);
extern u16 D_800B5206;
extern s8 D_800C1B91;
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, func_80063BC8 is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj);
void func_8010A4B4(StgRec *arg0);
void func_8010A570(u8 *arg0);
void func_80051BAC(u8 *rec);
extern u32 D_8010D7D0[];
void func_8010A590(ObjHdr *h);
void func_8010ACA4(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);
void func_8010A9E8(StgRec *r);
extern s8 D_800B5321;
/* Stg_near_obj_register: registers the stage record (obj) in the near-object table with func_8003430C. The first position is the record's own (+0x14) doubled
 * minus its copy at +0x2C (a vector on the stack, the second is the position +0x14), both with extent 0x20; the flag is 0xA000 with the constant tag
 * 0x08000005 when bit 6 of the byte +3 is set, otherwise 0x6000 when the signed byte +0xC is not 0 and 0x4000 when it is, and the tag is the player's table
 * value (func_800375D4(Player_work, 2), 0x1000 when D_800B5321 is 0) | 0x08000000. The other arguments are 0x200, the record's byte +1, its area +0xC4, 0 and
 * 0x80. Called directly by other functions of the overlay. */
extern u32 D_8010D7D8[];
extern u32 D_8010D7E0[];
void func_8010ADA4(ObjHdr *h);
void func_8010AE10(StgRec *arg0);
extern s32 D_8010D7E8[];
void func_8010AF34(StgRec *arg0);
void func_8010B008(StgRec *h);
extern u32 D_8010D808[];
void func_8010B028(StgRec *arg0);
void func_8010B2F4(StgRec *arg0);
void func_8010B43C(StgFx *arg0);
void func_8010B490(StgRec *arg0);
void func_8010B500(void);
void func_8010B508(StgRec *arg0);
void func_8010B54C(void);
void func_8010B554(StgRec *arg0);
extern u32 D_8010D81C[];
void func_8010B580(StgRec *arg0);
void func_8010B5BC(void);
void func_8010B5C4(StgRec *r);
void func_8010B608(void);
void func_8010B610(StgRec *arg0);
extern u32 D_8010D82C[];
void func_8010B640(StgRec *arg0);
void func_8010B67C(void);
void func_8010B684(StgRec *arg0);
void func_8010B698(StgRec *r);
extern u32 D_8010D83C[];
void func_8010B6D8(ObjHdr *arg0);
extern u32 D_8010D848[];
void func_8010B7EC(ObjHdr *arg0);
void func_8010BE64(StgFx *fx);
void func_8010BAE8(StgRec *h);
void func_80031A4C(u8 *);
void func_80042314(u8 *);
void func_8005C150(s32, s32, u32, s32);
extern u32 D_8010D8B0[];
extern u32 D_8010D8F0[];

/* The step of a scene object that takes the player over for a short sequence (the same function as st10 func_8010DFB8; which scene it belongs to was not seen), on the
 * step byte f09 and the counter f0A (state); f03 is the variant, 0 the full one. 0 waits until func_80042238 lets the player be set (player kind 3, step 0), 1 gives the
 * player animation 0x34 and clears the counter, 2 counts 17 frames and clears bit 1 of f00, 3 waits for the player's animation byte fA7 to go negative (animation end), starts the
 * variant's effect (func_8005C150 with the entry of D_8010D8F0) and, for the full variant, marks the record live (bit 1) and takes the player's position with y - 0xC8 as f38,
 * 4 turns the record's matrix about Y by 16 times the counter (reset to a 0x400-scaled identity first in the full variant) for as long as bit 27 of D_80098A58 is set and
 * adds 10 to the counter, else gives the player animation 0x35 and goes to 5 (full variant) or straight to 10, 5 waits for the animation end and goes to 10, which plays the
 * variant's entry of D_8010D8B0 (func_8001DA8C), releases the player (func_80042314, f184 cleared, kind bit 1 set) and removes the record (func_80031A4C). */
void func_8010BBD4(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    VECTOR sc;
    u32 *m;

    switch (obj->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)pl + 0xC) = 0 /* PS1-layout */;
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        pl->f448 = 0x34;
        obj->state = 0;
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (obj->state >= 0x11U) {
            /* f09 and f00 are read into locals first so the loads come in the original's order (f09, then f00) */
            u8 n = obj->f09 + 1;
            u8 fl = obj->f00;
            obj->state = 0;
            obj->f00 = fl & 0xFD;
            obj->f09 = n;
        } else {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            func_8005C150(2, 0, D_8010D8F0[obj->f03], 0);
            if (obj->f03 == 0) {
                obj->f00 |= 2;
                obj->f38.x = pl->pos.x;
                obj->f38.y = pl->pos.y - 0xC8;
                obj->f38.z = pl->pos.z;
            }
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 4:
        if (D_80098A58 & 0x08000000) {
            if (obj->f03 == 0) {
                m = (u32 *)((u8 *)obj + 0x18) /* PS1-layout */;
                /* the matrix is cleared as eight words in this order (0, 2, 4, 1, 3, 5, 6, 7): typed MATRIX halfword stores change 24 listing lines and shrink the function by 16 bytes */
                m[0] = 0x1000;
                m[2] = 0x1000;
                m[4] = 0x1000;
                m[1] = 0;
                m[3] = 0;
                m[5] = 0;
                m[6] = 0;
                m[7] = 0;
                sc.vz = 0x400;
                sc.vy = 0x400;
                sc.vx = 0x400;
                ScaleMatrix((MATRIX *)m, &sc);
                RotMatrixZ(0, (MATRIX *)m);
                RotMatrixY((u32)obj->state << 4, (MATRIX *)m);
                RotMatrixX(0, (MATRIX *)m);
            }
            obj->state = obj->state + 0xA;
        } else {
            if (obj->f03 == 0) {
                pl->f448 = 0x35;
                obj->f09 = obj->f09 + 1;
            } else {
                obj->f09 = 0xA;
            }
            obj->f00 &= 0xFD;
        }
        break;
    case 5:
        if (pl->fA7 < 0) {
            obj->f09 = 0xA;
        }
        break;
    case 10:
        func_8001DA8C(D_8010D8B0[obj->f03]);
        func_80042314((u8 *)pl);
        pl->f184 = 0;
        pl->f00 |= 2;
        func_80031A4C((u8 *)obj);
        break;
    }
}

void func_8010BE64(StgFx *fx) {
    u32 t = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
    t = t << 3;
    fx->f22 = t & 0x60;
}
