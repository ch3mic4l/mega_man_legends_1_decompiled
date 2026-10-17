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
/* func_80105868 needs the result as an int (no sll/sra after the call: the original's file declared it so, the other st0c files and the definition say s16). The
 * turn is within -0x1000..0x1000, so the unextended eax of the PC build equals the extended value (xdeclcheck reports this one declaration on purpose). */
s32 func_80031D5C(s32, s32, s32);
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
void func_80105794(StgRec *);
s32 func_80105FA8(StgRec *);
void func_80105E10(StgRec *, s32);
void func_80105E98(StgRec *);
void func_80105F60(u8 *, u8);
void func_80105F80(u8 *, u8);
void func_801060D8(StgRec *, u32);
s32 func_8010614C(StgRec *, u32 *);

/* The block at 0x348 of the record as func_80105868 keeps its address in a register (PS1-layout: a word of flags at the start and three heading steps at 0x18, 0x1A, 0x1C). */
typedef struct {
    u32 f00;
    u8 pad04[0x14];
    s16 f18;
    s16 f1A;
    s16 f1C;
} St0cTail1;

/* The mode handler of a ground-hugging stage object (which object it is was not seen). State f08: 0 initialises the record (func_80105794, animation 1) and
 * sets state 1; 1 advances the headings f54/f56/f58 by the steps in the tail block at +0x360..0x364, follows the ground height (func_80048E6C) and counts f09 down
 * to state 2; 2 waits until f09 reaches 0xA, then draws a random count (rand & 0x3F) and returns to 1; 3 turns toward the player (func_80031BEC) and moves like 1;
 * 4 and 5 play animations 4 and 3 (4 also plays sound 0x109) and move; 6 holds a height 0x258 above the ground (f46 is the vertical speed: -0x100, 0x40 or 0);
 * 8 turns in place (func_80031D5C) and goes back to 6. hit is the value func_8010614C stores (func_8004B414 of the record); a nonzero one goes to func_80105E10.
 * When func_8010614C returns nonzero (func_80031824 was called on the record) nothing else is done; every other path clears the first word of the tail block at
 * +0x348. What the tail words and the animations stand for is not known. */
void func_80105868(StgRec *obj) {
    St0cTail1 *tail = (St0cTail1 *)((u8 *)obj + 0x348); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 hit;
    u32 hit_now;
    s16 y;
    u32 target_y;
    u8 count;
    u8 anim;

    switch (obj->f08) {
    case 0:
        func_80105794(obj);
        func_800322A8((u8 *)obj, 1, 0);
        func_80105F80((u8 *)obj, 0);
        func_80105F60((u8 *)obj, 1);
        obj->f08 = 1;
    default:
        goto block_42;
    case 1:
        obj->f54 = ((u16)obj->f54 + tail->f18) & 0xFFF;
        obj->f56 = ((u16)obj->f56 + tail->f1A) & 0xFFF;
        obj->f58 = ((u16)obj->f58 + tail->f1C) & 0xFFF;
        if (!(func_8010614C(obj, &hit) & 0xFF)) {
            y = func_80048E6C((u8 *)obj);
            obj->pos.y = y;
            obj->f20 = (u32)(s32)y << 0x10;
            if (hit != 0) {
                func_80105E10(obj, hit);
            }
            func_80105E98(obj);
            func_80032488(obj);
            count = obj->f09;
            if (count == 0) {
                obj->f08 = 2;
            } else {
                obj->f09 = count - 1;
            }
            goto block_42;
        }
        return;
    case 2:
        if (obj->f09 == 0xA) {
            func_80105E10(obj, 0);
            obj->f08 = 1;
            obj->f09 = rand() & 0x3F;
        }
        func_80105E98(obj);
        obj->f09 += 1;
        goto block_42;
    case 3:
        hit = (s16)func_80031BEC((SVECTOR *)((u8 *)pl + 0x14) /* PS1-layout */, (SVECTOR *)&obj->pos, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + hit) & 0xFFF;
        if (!(func_8010614C(obj, &hit) & 0xFF)) {
            y = func_80048E6C((u8 *)obj);
            obj->pos.y = y;
            obj->f20 = (u32)(s32)y << 0x10;
            if (hit != 0) {
                func_80105E10(obj, hit);
            }
            func_80105E98(obj);
block_41:
            func_80032488(obj);
            goto block_42;
        }
        return;
    case 4:
        anim = obj->fA4;
        if ((anim == 0) || (anim == 8)) {
            func_8001A050(0x109, &obj->pos);
            func_800322A8((u8 *)obj, 4, 0);
            func_80105F80((u8 *)obj, 1);
            func_80105F60((u8 *)obj, 1);
            obj->f46 = -0x100;
            obj->f74 = 1;
            obj->f08 += 1;
        } else {
            func_80032488(obj);
        }
        if (!(func_8010614C(obj, &hit) & 0xFF)) {
            y = func_80048E6C((u8 *)obj);
            obj->pos.y = y;
            do { hit_now = hit; } while (0); /* codegen: puts the load after the pos.y store (permuter) */
            obj->f20 = (u32)(s32)y << 0x10;
            goto block_27;
        }
        return;
    case 5:
        if (obj->fA7 < 0) {
            func_800322A8((u8 *)obj, 3, 0);
            func_80105F80((u8 *)obj, 1);
            func_80105F60((u8 *)obj, 0);
            obj->f08 += 1;
        } else {
            func_80032488(obj);
        }
        if (!(func_8010614C(obj, &hit) & 0xFF)) {
            hit_now = hit;
block_27:
            if (hit_now != 0) {
                func_80105E10(obj, hit_now);
                tail->f00 = 0;
                return;
            }
            goto block_42;
        }
        return;
    case 6:
        obj->f56 = ((u16)obj->f56 + tail->f1A) & 0xFFF;
        y = func_80048E6C((u8 *)obj);
        target_y = y - 0x258;
        hit = target_y;
        if (target_y < (u32)obj->pos.y) {
            obj->f46 = -0x100;
        } else if ((u32)obj->pos.y < target_y) {
            obj->f46 = 0x40;
        } else {
            obj->f46 = 0;
        }
        if (!(func_8010614C(obj, &hit) & 0xFF)) {
            if ((hit != 0) || !(obj->f09 & 0x3F)) {
                func_80105E10(obj, hit);
            }
            func_801060D8(obj, hit);
            obj->f09 += 1;
            goto block_41;
        }
        return;
    case 8:
        hit = func_80031D5C(obj->f66, obj->f56, obj->f64);
        obj->f56 = ((u16)obj->f56 + hit) & 0xFFF;
        if (hit == 0) {
            obj->f08 = 6;
        }
        func_80032488(obj);
    }
block_42:
    tail->f00 = 0;
}

/* The step handler of a stage object that talks to the player (the same handler as st03 func_8010BF4C; which object it is was not seen): state f08
 * 0 initialises the record (func_80105794), 1 waits until func_80105FA8 reports ready, 2 turns the heading f56 (limit f64) toward the player and, once the
 * turn is done and func_8003A13C reports no pending request, plays sound 0x2A, starts animation 8 and goes to 3 with the sub-state f09 cleared, 3 waits
 * for bit 27 of D_80098A58 to clear, calls func_80039E18 and goes to 4, which waits for func_8003A13C to go idle, clears bit 6 of the player's byte +0xBD,
 * sets bit 1 of the first byte of Player_work and returns to state 1. Every call ends with func_80051B68 (obj, 1, -1, 0). The handler table calls it with the record alone. */
void func_80105CA8(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 temp_v0;

    switch (obj->f08) {
    case 0:
        func_80105794(obj);
        obj->f08 = obj->f08 + 1;
        break;
    case 1:
        if (func_80105FA8(obj) != 0) {
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 2:
        temp_v0 = func_80031BEC((SVECTOR *)((u8 *)obj + 0x14) /* PS1-layout */, (SVECTOR *)((u8 *)pl + 0x14) /* PS1-layout */, obj->f56, obj->f64);
        obj->f56 = (s16)(((u16)obj->f56 + temp_v0) & 0xFFF);
        if (((u32)temp_v0 << 0x10) == 0) {
            if (func_8003A13C() == 0) {
                func_80053A08(0, 0x2A);
                func_800322A8((u8 *)obj, 8, 0);
                obj->f09 = 0;
                obj->f08 = obj->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            func_80039E18();
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD = (u8)(pl->fBD & 0xBF);
            pl->f00 |= 2;
            obj->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)obj, 1, -1, 0U);
}

void func_80105E10(StgRec *arg0, s32 arg1) {
    s32 temp_a1;
    s32 temp_v0;
    u16 var_v1;
    u8 *temp_s0;

    var_v1 = (u16)arg0->f362;
    temp_s0 = (u8 *)arg0 + 0x348; /* PS1-layout */
    if (arg1 == 0) {
        var_v1 = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        temp_a1 = arg1 >> 0xC;
        if (temp_a1 & 1) {
            var_v1 = 0x10;
        }
        if (temp_a1 & 2) {
            temp_v0 = (s16)var_v1;
            var_v1 = -temp_v0;
        }
    }
    *(s16 *)(temp_s0 + 0x18) = 0; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1A) = var_v1; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1C) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80105E98);

void func_80105F60(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0;
    } else {
        *(s8 *)(arg0 + 0x107) = -1;
    }
}

void func_80105F80(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0;
        *(s8 *)(arg0 + 0x103) = 0;
    } else {
        *(s8 *)(arg0 + 0xFF) = -1;
        *(s8 *)(arg0 + 0x103) = -1;
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80105FA8);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_801060D8);

s32 func_80048DAC(StgPos *);
s32 func_8004B414(u8 *);
s32 func_8010614C(StgRec *arg0, u32 *arg1) {
    func_8002FEA4(&arg0->f00, (s32) arg0->f44, (s32) arg0->f46, 0);
    if (func_80048DAC(&arg0->pos) != 0) {
        func_80031824(&arg0->f00);
        return 1;
    }
    *arg1 = func_8004B414((u8 *) arg0);
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_801061BC);

extern u32 D_8010D654[];
void func_80106220(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D654[arg0->f08])(arg0);
}

void func_800322A8(u8 *, s32, s32);
void func_801062BC(StgRec *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    func_80105794(arg0);
    func_800322A8(&arg0->f00, 3, rand() & 3);
    func_80105F80(&arg0->f00, 1U);
    func_80105F60(&arg0->f00, 0U);
    temp_v1 = arg0->f08 + 1;
    arg0->f46 = -0x10;
    arg0->f74 = 1;
    temp_v0 = arg0->pos.y - 0x50;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
    arg0->f08 = temp_v1;
    func_8001A050(0x109, &arg0->pos);
}

void func_80106350(StgRec *r) {
    u32 sp10;
    u32 temp_v0;

    temp_v0 = (s16) func_80048E6C((u8 *)r) - 0x7D0;
    sp10 = temp_v0;
    if ((u32) r->pos.y < temp_v0) {
        func_80031824((u8 *)r);
    }
    r->f46 = (s16) (r->f46 - 0x10);
    if (!(func_8010614C(r, &sp10) & 0xFF)) {
        func_80032488(r);
    }
}

extern u32 D_8010D674[];

void func_801063C8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    arg0->f15E = 0x4210;
    PS1_FN(StgU8Fn, D_8010D674[arg0->f08])((u8 *)arg0);
    *(u32 *)((u8 *)arg0 + 0x2F0) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80106478);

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

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_801065E4);

void func_801068D8(u8 *arg0) {
    func_80031824(arg0);
}

void func_801068F8(StgRec *arg0) {
    if (!(arg0->f03 & 0xF0)) {
        if (*((u8 *)arg0 + 0x332) & 0x10) { /* PS1-layout */
            arg0->f09 = 1;
        }
    } else if (*((u8 *)arg0 + 0x332) & 0x10) { /* PS1-layout */
        arg0->f09 = 2;
        arg0->f32E = (u16) (s16) (arg0->f0D * 0x3C);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_8010695C);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80106E8C);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80106FAC);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_801072D0);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_801073A4);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80107530);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80107640);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80107838);

void func_80017684(s32 *src, s32 *dst, s32 count);
void func_8003346C(u8 *);
extern u32 D_8010D69C[];

void func_80107A58(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *s = (u8 *)arg0 + 0x308; /* PS1-layout */

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = *(StgPos *)((u8 *)arg0 + 0x320); /* PS1-layout */
    arg0->f15E = 0x4210;
    PS1_FN(StgFn, D_8010D69C[arg0->f08])(arg0);
    func_80017684((s32 *)((u8 *)arg0 + 0x310), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 8); /* PS1-layout */
    func_8003346C((u8 *)arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x50, 0x200, 0);
    }
    if (*(u8 *)&arg0->f36A & 8) {
        if (*(s32 *)((u8 *)arg0 + 0x5C) != *(s32 *)&arg0->f320) { /* PS1-layout */
            if (*(s8 *)&arg0->f370 == 0) {
                func_8001A050(0x147, &arg0->pos);
                *(s8 *)&arg0->f370 = 0xA;
            } else {
                *(s8 *)&arg0->f370 = *(s8 *)&arg0->f370 - 1;
            }
        } else {
            *(s8 *)&arg0->f370 = 0;
        }
        *(StgPos *)s = *(StgPos *)((u8 *)arg0 + 0x190); /* PS1-layout */
        func_800341BC(s, 0xA0, 0, 0x8000, arg0->f01, s + 0x28 /* PS1-layout */,
                     *(u16 *)(s + 0x5C) /* PS1-layout */ | 0x4080000, 0, 0);
    }
    *(u32 *)(s + 0x28) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80107C1C);

extern u32 D_8010D6A8[];

void func_80107D58(StgRec *arg0) {
    u8 *g = (u8 *)arg0 + 0x308; /* PS1-layout */
    u32 dmg;

    if (func_800364B0((u8 *)arg0 + 0x338 /* PS1-layout */, (u8 *)arg0, arg0->f56 + arg0->f320.vy) == 0) {
        *(u8 *)&arg0->f36A = *(u8 *)&arg0->f36A & 0xEF;
    } else {
        *(u8 *)&arg0->f36A = (*(u8 *)&arg0->f36A | 0x10) & 0xFB;
    }
    if ((dmg = *(u32 *)(g + 0x28) & 0x00FFFFFF) != 0) { /* PS1-layout */
        arg0->f15E = 0x7FFF;
        arg0->fB2 = arg0->f6E;
        arg0->f6E = arg0->f6E - dmg;
        g[0x62] |= 4; /* PS1-layout */
        if (arg0->f6E <= 0) {
            arg0->f09 = 3;
            arg0->state = 0;
            g[0x62] &= 0xF7; /* PS1-layout */
        } else {
            func_8001A050(0xA0, &arg0->pos);
        }
    }
    PS1_FN(StgFn, D_8010D6A8[arg0->f09])(arg0);
}

void func_80107E64(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80107E84);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80108028);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_801082F4);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_801083C4);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_801084C8);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80108690);

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_801086E8);

void func_80108740(StgRec *arg0, s16 arg1, s16 arg2) {
    s32 d = arg1 - arg2;

    if (d < 0) {
        d = -d;
    }
    if (d >= 0x21) {
        if (arg2 < arg1) {
            arg0->f328 = arg1 + 0x20;
        } else {
            arg0->f328 = arg1 - 0x20;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80108784);

extern u32 D_8010D6B8[];

void func_801087C8(ObjHdr *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D6B8[((StgRec *)arg0)->f08])((StgRec *)arg0);
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
    if (((StgRec *)arg0)->f0B != 0) {
        func_80032488(arg0);
    } else {
        ((StgRec *)arg0)->f0B++;
    }
}

void func_801088B8(StgRec *arg0) {
    s16 temp_v0;

    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    arg0->f66 = (s16) ((rand() & 0xF) - 8);
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x01800180;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x180; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0) - 0x64;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32)(s32)temp_v0 << 0x10;
    *(StgPos *)((u8 *)arg0 + 0x364) = arg0->pos; /* PS1-layout */
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f44 = 0x10;
    arg0->f46 = 0;
    arg0->f48 = 0;
    *(s16 *)((u8 *)arg0 + 0x34C) = (s16) ((rand() & 0x7F) | 1); /* PS1-layout */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = 1;
    arg0->f0B = 0;
}

void func_801089B8(StgRec *arg0) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_80108B10(arg0);
}

s32 func_800302E4(u8 *, u8 *);
void func_80108BEC(StgRec *arg0);
void func_80108A10(StgRec *arg0) {
    s32 temp_v0;
    s8 temp_v1_2;
    u8 temp_a0;

    temp_v0 = func_800302E4((u8 *)&arg0->pos, (u8 *)arg0 + 0x364 /* PS1-layout */) >> 7;
    *(s32 *)((u8 *)arg0 + 0x350) = temp_v0; /* PS1-layout */
    temp_a0 = arg0->f09;
    switch (temp_a0) {
    case 0:
        temp_v1_2 = arg0->f0D;
        if (((u32)temp_v0 >= (u32)temp_v1_2) && (temp_v1_2 != 0)) {
            arg0->f09 = temp_a0 + 1;
            break;
        }
        goto reset_state;
    case 1:
        arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x364), arg0->f56, arg0->f64)) & 0xFFF; /* PS1-layout */
        if ((u32)*(s32 *)((u8 *)arg0 + 0x350) >= 2U) { /* PS1-layout */
            break;
        }
reset_state:
        func_80108BEC(arg0);
        arg0->f08 = 1;
        arg0->f09 = 0;
        break;
    }
    func_80108B10(arg0);
}

void func_80108AF0(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80108B10);

void func_80108BEC(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

extern u32 D_8010D6F0[];
void func_80108C40(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D6F0[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80108CDC);

void func_8002CA10(void *, s32, s32, s32);
void func_80037738(s32 a, s32 b);
extern u8 D_8010D6D8[12];
extern u8 D_8010D6E4[12];
extern u8 D_8010D6D9[11]; /* PS1-layout: elements 1, 3, .. 11 of the 12-byte pair table D_8010D6D8 */
extern u8 D_8010D6E5[11]; /* PS1-layout: the same for the table D_8010D6E4 */

void func_80108EA0(StgRec *arg0) {
    s32 r;
    s32 idx;
    s32 cnt;
    u8 flags;

    cnt = arg0->f0B - 1;
    arg0->f0B = cnt;
    flags = arg0->f0F;
    if (!(flags & 1)) {
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
    } else {
        idx = (0xF0 - (cnt & 0xFF)) % 6;
        if (!(flags & 8)) {
            *((u8 *)arg0 + 0x96) = D_8010D6D8[(u32)idx << 1]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_8010D6D9[(u32)idx << 1]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_8010D6E4[(u32)idx << 1]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_8010D6E5[(u32)idx << 1]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        func_8002CA10(&arg0->pos, 0x30, 0x200, 0);
    }
    if ((arg0->f0B != 0) && (arg0->pos.y < 0)) {
        arg0->f44 = arg0->f44 + arg0->f4C;
        arg0->f46 = arg0->f46 + arg0->f4E;
        arg0->f48 = arg0->f48 + arg0->f50;
        arg0->f1C = arg0->f1C + (s32)((u32)arg0->f44 << 8);
        arg0->f20 = arg0->f20 + (s32)((u32)arg0->f46 << 8);
        arg0->f24 = arg0->f24 + (s32)((u32)arg0->f48 << 8);
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)&arg0->pos);
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    } else {
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
    if (*(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ & 0x02000000) {
        *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
        arg0->f08 = arg0->f08 + 1;
        return;
    }
    func_800341BC((u8 *)&arg0->pos, (u16)arg0->f98, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */, (s8)arg0->f0E | 0x08000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
    r = func_80049C24((u8 *)arg0);
    if (r != 0) {
        arg0->f08 = arg0->f08 + 1;
    }
    if (!(arg0->f0F & 4)) {
        func_80037738(r, 0x28);
    }
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80109108);

void func_80109174(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_801091B4(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_8010D6FC[];

void func_801091E4(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8010D6FC[arg0->f3])(arg0);
}

extern u32 D_8010D704[];

void func_80109220(StgFx *arg0) {
    s32 sp10[3];

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010D704[((StgRec *)arg0)->f08])((StgRec *)arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54) /* PS1-layout */, (MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgRec *)arg0)->pos; /* PS1-layout */
    if (((StgRec *)arg0)->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000008);
    }
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

extern u8 D_8010D7AC[];
extern u8 D_8010D7B8[];
void func_80109480(StgRec *);
void func_8010A0B4(StgRec *);
void func_80109368(StgRec *arg0) {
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
    arg0->f78 = (s32)PS1_A(D_8010D7AC);
    arg0->f10 = (s32)PS1_A(D_8010D7B8);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->fB4 = 0x808080;
    *(u8 *)((u8 *)arg0 + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF2) = 0; /* PS1-layout */
    func_80109480(arg0);
}

s32 func_80042238(u8 *);
extern u8 D_8010D7A8[];
extern u32 D_8010D714[];

void func_80109480(StgRec *arg0) {
    StgSubCC *sub = (StgSubCC *)((u8 *)arg0 + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 cnt;

    if (arg0->f0C == 0) {
        func_8010A0B4(arg0);
        PS1_FN(StgFn, D_8010D714[arg0->f09])(arg0);
        if ((u8)arg0->fF0 == 0 && *(s16 *)((u8 *)pl + 0x6E) /* PS1-layout */ < pl->fB0 / 2 && !(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x15);
            *(u8 *)&arg0->fF0 = 1;
        }
        if (sub->f25 != 0) {
            if (pl->f71 >= 0) {
                sub->f25 = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->f25 == 0 && !(D_80098A58 & 0x08000000)) {
                func_80053A08(0, D_8010D7A8[sub->f26]);
                cnt = sub->f26;
                sub->f25 = 1;
                if (cnt != 2) {
                    sub->f26 = cnt + 1;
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

void func_80109648(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80109668);

extern u8 D_8010D738[];
void func_8010979C(StgRec *arg0) {
    s32 temp_a1;
    s32 temp_v0;

    arg0->f56 = func_80031198((SVECTOR *)((u8 *)arg0 + 0x14) /* PS1-layout */, (SVECTOR *)(D_8010D738 + *((u8 *)arg0 + 0xEC) * 8) /* PS1-layout */) & 0xFFF;
    *((u8 *)arg0 + 0x9) /* PS1-layout */ = 1;
    temp_a1 = *((u8 *)arg0 + 0xEC) * 8;
    temp_v0 = func_800302E4(D_8010D738 + temp_a1 - 8, D_8010D738 + temp_a1);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = temp_v0;
}

void func_8010A048(StgMove *arg0);
void func_80109814(StgRec *arg0) {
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
    func_8010A048((StgMove *) arg0);
    temp_s1 = (u8 *)arg0 + 0x14 /* PS1-layout */;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */;
    temp_v0 = func_800302E4(temp_s1, D_8010D738 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */);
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
        temp_v0_3 = func_80031198((SVECTOR *) temp_s1, (SVECTOR *) (D_8010D738 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */)) & 0xFFF;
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

INCLUDE_ASM("asm/us/ovl/st0c/nonmatchings/text_80105868", func_80109974);
