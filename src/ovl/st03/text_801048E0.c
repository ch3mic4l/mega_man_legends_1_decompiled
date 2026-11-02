/* DATA-OK: decompiled code, not game data. The hex literals are record offsets, flag masks and addresses read from the asm; the 1,024-literal limit is passed only because the file is long and commented. */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
#include "mojislot.h"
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
extern u8 D_800C4C48[];
extern SVECTOR D_80100108;

/* Per frame on the player work record: a switch on f0D read as a signed byte. Case 0 sets the
 * saved position and rotation to fixed values (with 16.16 copies of the position), adds 1 to f0D
 * and falls into case 1, which sets f448 = 0x30 and f184 = 0 and adds 1 to f0D. Case 2 adds 1 to
 * f0D when scene byte +9 is 3. Case 3 turns the saved yaw toward D_80100108 with func_80031BEC
 * (limit 0x40) and, when the turn is 0 as an s16, sets f448 = 0xC, the byte at +0x0E to 0xA and
 * adds 1 to f0D. Case 4 counts the byte at +0x0E down and adds 1 to f0D when it reaches 0. Case
 * 5 calls func_8002FF34(pl, 0x50, 0, 0). */
void func_801048E0(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)arg0; /* the handler table D_80116790 passes the record; this one is the player's work */
    u8 *scene = D_800C4C48;
    SVECTOR target;
    s32 turn;

    switch (*(s8 *)&pl->f0D) { /* lb: the original reads the state byte signed */
    case 0:
        pl->savedPos.x = 0x174B;
        pl->savedPos.y = -1;
        pl->savedPos.z = 0x4DA0;
        pl->savedRot.y = 0x524;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->savedFix.x = (u32)(s32)pl->savedPos.x << 16;
        pl->savedFix.y = (u32)(s32)pl->savedPos.y << 16;
        pl->savedFix.z = (u32)(s32)pl->savedPos.z << 16;
        pl->f0D++;
        /* fallthrough */
    case 1:
        pl->f448 = 0x30;
        pl->f184 = 0;
        pl->f0D++;
        break;
    case 2:
        if (scene[9] == 3) { /* PS1-layout: scene byte +9 */
            pl->f0D++;
        }
        break;
    case 3:
        target = D_80100108;
        turn = func_80031BEC((SVECTOR *)&pl->pos, &target, pl->rot.y, 0x40);
        pl->savedRot.y = (pl->savedRot.y + turn) & 0xFFF;
        if ((s16)turn == 0) {
            pl->f448 = 0xC;
            pl->pad0E[0] = 0xA; /* PS1-layout: the byte at +0x0E, a countdown */
            pl->f0D++;
        }
        break;
    case 4:
        if (--*(s8 *)&pl->pad0E[0] == 0) { /* PS1-layout: the byte at +0x0E, read signed (sll 24) */
            pl->f0D++;
        }
        break;
    case 5:
        func_8002FF34(pl, 0x50, 0, 0);
        break;
    }
}

extern u32 D_80116790[];

/* Calls the handler D_80116790[f0C](rec), then func_80030150 on the words at +0x428 and +0x438,
 * and again on the word at +0x1C and pos. */
void func_80104A74(StgRec *arg0) {
    PS1_FN(StgFn, D_80116790[arg0->f0C])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x428), (s16 *)((u8 *)arg0 + 0x438)); /* PS1-layout */
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout */
}

void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern s8 D_800B51B8;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 D_801166C0[];
extern u8 D_80116768[];

/* Calls func_8001E6C0(0, 0, 0), points D_800BC7F0 at D_801166C0 and fA4 at D_80116768, then sets
 * D_800B51B8 = 3, D_800B51B9 = 0 and D_800B51BC = 0. */
void func_80104AD4(StgHdlRec *arg0) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_801166C0);
    arg0->fA4 = PS1_A(D_80116768);
    D_800B51B8 = 3;
    D_800B51B9 = 0;
    D_800B51BC = 0;
}

/* When f08 is not 0xFF: calls the handler in word +4 of the record that fA4 points to, passing
 * the record. */
void func_80104B40(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

void Cd_enqueue_2(s32, s32, s32);
s32 func_8001DE84(void);
void func_8003697C(void);
void func_80039820(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_80053AA4(s32 slot);
extern u8 D_800A395C;
extern s8 D_800C1B91;

/* Per frame: a switch on f04. Case 0 calls func_80104AD4 and adds 1 to f04 once
 * func_80042238(D_800B51B0) is nonzero. Case 1 adds 1 to f04 when the byte at fA4's target is
 * 0xFF, then sets f04 = 0xA when func_8001DE84() is nonzero, and falls into case 2. Case 2 calls
 * func_80104B40(rec), func_80104A74(D_800B51B0), func_8001EC0C() and func_8001F070(), then sets
 * f04 = 0xB if f04 is still 2. Case 10 calls func_80053AA4(0), Cd_enqueue_2(0, 1, 0),
 * func_8003697C(), sets D_800A395C = 1, calls func_80039820(), clears mask 0x01 of f06 in the
 * record at f24 and adds 1 to f04. Case 11 calls func_80042314(D_800B51B0), sets D_800C1B91 = 1
 * and f00 = 0, and calls func_8001DA8C(0x45). */
void func_80104B80(StgHdlRec *arg0) {
    /* the state byte f04, the flag byte f00 and the link f24 are StgRec fields of the same record: cast at each use (no second pointer local) */
    switch (((StgRec *)arg0)->f04) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_80104AD4(arg0);
            ((StgRec *)arg0)->f04++;
        }
        break;
    case 1:
        if (PS1_P(u8, arg0->fA4)[0] == 0xFF) {
            ((StgRec *)arg0)->f04++;
        }
        if (func_8001DE84() != 0) {
            ((StgRec *)arg0)->f04 = 0xA;
        }
        /* fallthrough */
    case 2:
        func_80104B40(arg0);
        func_80104A74((StgRec *)D_800B51B0);
        func_8001EC0C();
        func_8001F070();
        if (((StgRec *)arg0)->f04 == 2) {
            ((StgRec *)arg0)->f04 = 0xB;
        }
        break;
    case 10:
        func_80053AA4(0);
        Cd_enqueue_2(0, 1, 0);
        func_8003697C();
        D_800A395C = 1;
        func_80039820();
        PS1_P(StgRec, ((StgRec *)arg0)->f24)->f06 &= 0xFE;
        ((StgRec *)arg0)->f04++;
        break;
    case 11:
        func_80042314(D_800B51B0);
        D_800C1B91 = 1;
        ((StgRec *)arg0)->f00 = 0;
        func_8001DA8C(0x45);
        break;
    }
}

void func_80104CFC(StgHdlRec *arg0) {}

void func_8001F158(void);
extern u32 D_800C4C6C[];
extern u32 D_800C4C70;
extern u32 D_80098A58;

/* Per frame on the player work record: a switch on f0D read as an s8. Case 0 sets fixed saved
 * position and rotation values (with 16.16 copies), f448 = 0x30 and f184 = 0, and adds 1 to f0D.
 * Case 1 turns the saved yaw toward the pos of the record at D_800C4C70 with func_80031BEC
 * (limit 0x800), adds 1 to f0D and falls into case 2. Cases 2, 4 and 5 wait for scene byte +9 to
 * equal 1, 5 and 6 respectively and then add 1 to f0D (case 2 and 5 first call func_80053A08(0,
 * 0xB3 / 0xB8), case 4 turns toward the record at D_800C4C6C[0]). Cases 3 and 6 add 1 to f0D and
 * call func_8001F158() once D_80098A58 mask 0x08000000 is clear. */
void func_80104D04(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)arg0;
    u8 *scene = D_800C4C48;

    switch ((s8)pl->f0D) {
    case 0:
        pl->savedPos.x = 0x16F7;
        pl->savedPos.y = -1;
        pl->savedPos.z = 0x4E9A;
        pl->savedRot.y = 0xC1C;
        pl->f448 = 0x30;
        pl->savedRot.x = 0;
        pl->savedRot.z = 0;
        pl->f184 = 0;
        pl->savedFix.x = (u32)pl->savedPos.x << 16;
        pl->savedFix.y = (u32)pl->savedPos.y << 16;
        pl->savedFix.z = (u32)pl->savedPos.z << 16;
        pl->f0D++;
        break;
    case 1:
        pl->savedRot.y = (pl->savedRot.y + func_80031BEC((SVECTOR *)&pl->pos, (SVECTOR *)&PS1_P(StgMove, D_800C4C70)->pos, pl->rot.y, 0x800)) & 0xFFF;
        pl->f0D++;
        /* fallthrough */
    case 2:
        if (scene[9] == 1) {
            func_80053A08(0, 0xB3);
            pl->f0D++;
        }
        break;
    case 4:
        if (scene[9] == 5) {
            pl->savedRot.y = (pl->savedRot.y + func_80031BEC((SVECTOR *)&pl->pos, (SVECTOR *)&PS1_P(StgMove, D_800C4C6C[0])->pos, pl->rot.y, 0x800)) & 0xFFF;
            pl->f0D++;
        }
        break;
    case 5:
        if (scene[9] == 6) {
            func_80053A08(0, 0xB8);
            pl->f0D++;
        }
        break;
    case 3:
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f0D++;
            func_8001F158();
        }
        break;
    }
}

extern u32 D_80116860[];

/* Calls the handler D_80116860[f0C](rec), then func_80030150 on the words at +0x428 and +0x438,
 * and again on the word at +0x1C and pos. */
void func_80104EBC(StgRec *arg0) {
    PS1_FN(StgFn, D_80116860[arg0->f0C])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x428), (s16 *)((u8 *)arg0 + 0x438)); /* PS1-layout */
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout */
}

u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80116794[];
extern u8 D_801167E8[];
extern u8 D_80116810[];

/* Calls func_8001E6C0(0, 0, 0), points D_800BC7F0 at D_80116794 and fA4 at D_80116810, clears
 * mask 0x20 of byte 6 of the record returned by func_8001EAE8(D_801167E8), calls
 * func_8001EAE8(D_801167E8 + 0x14), then sets D_800B51B8 = 3, D_800B51B9 = 0 and D_800B51BC = 0. */
void func_80104F1C(StgHdlRec *arg0) {
    u8 *rec;

    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80116794);
    arg0->fA4 = PS1_A(D_80116810);
    rec = func_8001EAE8(D_801167E8);
    rec[6] = rec[6] & 0xDF;
    func_8001EAE8(D_801167E8 + 0x14);
    D_800B51B8 = 3;
    D_800B51B9 = 0;
    D_800B51BC = 0;
}

/* When f08 is not 0xFF: calls the handler in word +4 of the record that fA4 points to, passing
 * the record. */
void func_80104FB4(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

void func_8003A264(void);

/* Step of the title controller of the st03 screen (a switch on the state byte f04): state 0 waits for func_80042238, runs
 * func_80104F1C and func_8001EC0C and goes on; state 1 goes on when the callback's first byte is 0xFF and jumps to state 10
 * when func_8001DE84 reports an input, and falls into state 2, which runs func_80104FB4, func_80104EBC for the player,
 * func_8001EC0C and func_8001F070 and moves to state 11 if the state is still 2; state 10 starts the leave (func_80053AA4,
 * Cd_enqueue_2, func_80039820, func_80031824 for the object at f28, f08 = 8 on the one at f24, func_8001DA8C with 0x52A);
 * state 11 hands the player back (func_80042314), runs func_8003A264 and clears f00. */
void func_80104FF4(StgHdlRec *ctl) {
    u32 link; /* one local holds each linked object's address in turn (f28, then f24); two reads straight into the calls give 3 differing lines */
    /* the state byte f04, the flag byte f00 and the links f24/f28 are StgRec fields of the same record: cast at each use */
    switch (((StgRec *)ctl)->f04) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_80104F1C(ctl);
            func_8001EC0C();
            ((StgRec *)ctl)->f04++;
        }
        break;
    case 1:
        if (PS1_P(u8, ctl->fA4)[0] == 0xFF) {
            ((StgRec *)ctl)->f04++;
        }
        if (func_8001DE84() != 0) {
            ((StgRec *)ctl)->f04 = 0xA;
        }
        /* fallthrough */
    case 2:
        func_80104FB4(ctl);
        func_80104EBC((StgRec *)D_800B51B0);
        func_8001EC0C();
        func_8001F070();
        if (((StgRec *)ctl)->f04 == 2) {
            ((StgRec *)ctl)->f04 = 0xB;
        }
        break;
    case 10:
        func_80053AA4(0);
        Cd_enqueue_2(0, 1, 0);
        D_800A395C = 1;
        func_80039820();
        link = ((StgRec *)ctl)->f28;
        func_80031824(PS1_P(u8, link));
        link = ((StgRec *)ctl)->f24;
        PS1_P(StgRec, link)->f08 = 8;
        func_8001DA8C(0x52A);
        ((StgRec *)ctl)->f04++;
        break;
    case 11:
        func_80042314(D_800B51B0);
        D_800A395C = 1;
        func_8003A264();
        ((StgRec *)ctl)->f00 = 0;
        break;
    }
}

void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002C8CC(u8 *, s32, s32, s32);
void func_8010D400(StgRec *);
extern u32 D_80116864[];
extern u16 Game_stage;

/* Per frame: when Game_stage is 5, calls func_8010D400(rec) and returns. Otherwise copies fAC to
 * fAD, saves pos, fix and rot into pos2, fix2 and rot2, sets f15E = 0x4210, stores rand() in the
 * halfword sub.f2 and calls D_80116864[f08](rec). Then calls func_800322A8(rec, fAC, 0) if fAD
 * differs from fAC, else func_80032488(rec). Calls func_8002C8CC(rec, 0x30, 0x200, 0) when f00
 * mask 0x02 is set and tail flags mask 0x20 is clear. When f00 mask 0x01 and tail flags mask
 * 0x02 are set, copies pos to the tail position at +0x354, lowers its y by 0x28 and calls
 * func_800341BC. Finally clears the word at +0x35C. */
void func_80105178(StgRec *arg0) {
    StgTail348 *sub;
    StgPos *tp;
    u8 temp_a1; /* codegen: a u32 or an s32 local each gives 2 differing lines (formlint) */

    if (Game_stage == 5) {
        func_8010D400(arg0);
        return;
    }
    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(u16 *)&arg0->sub.f2 = rand();
    PS1_FN(StgFn, D_80116864[arg0->f08])(arg0);
    temp_a1 = arg0->fAC;
    sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout: the StgSub and the tail (+0xC position, +0x14 flags/link) from the record base */
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if ((arg0->f00 & 2) && !(sub->flags & 0x20)) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (sub->flags & 2)) {
        tp = (StgPos *)((u8 *)sub + 0xC);
        *tp = arg0->pos;
        tp->y -= 0x28;
        func_800341BC((u8 *)tp, 0x28, 0, 0x8000, arg0->f01, (u8 *)sub + 0x14,
                      (u16)((StgSubTail *)sub)->f8 | 0x04000000, 0x800000, 0x80);
    }
    *(u32 *)((u8 *)sub + 0x14) = 0; /* PS1-layout: the word f14/f16 of the tail */
}

void func_8002F9C4(u8 *, u8 *);
void func_80036478(u8 *, u8, u32);
extern u32 D_80098844;
/* Entry 0 of the mode table D_80130A44 (called through the per-frame wrapper func_80107E08): the set-up of a stage object with the sub-record at +0x348, selected by the kind in the high
 * nibble of the byte +3. Sets flag bit 1, clears the sub-record (its flags are 0xE, the counters and words at +0x34C..+0x37C cleared, +0x37C = 0x7FFFFFFF), the bank wrapper
 * func_8002F9C4 and func_80036478 on +0x36C, the draw words (+0x158 = 0x02000200, +0x15C = 0x200), the three halfwords +0x6E, +0xB0 and +0xB2 from the byte +8 of the table entry
 * of the object's type (D_80098844 by the byte +2). For the kinds other than 0x50 it also sets the heading +0x56 from the low three bits of the byte +0xC (eight headings of 512 steps)
 * and puts the object on the ground (func_80048E6C into y). The kind then picks the mode byte (+9) and the animation (func_800322A8): 0x00 mode 0 / animation 0, 0x10 mode 0xE / 1, 0x20 mode 0xD / 0xC, 0x30 mode 0x10 / 0xA, 0x40
 * mode 0xF / 0 (the last two clear flag bit 1 and set sub-record flag 0x20), 0x50 mode 0xB / 0x25. The kind is then dropped from byte +3 and, when the high nibble of the byte +0xC (the variant, kept
 * there) is non-zero, a child object (func_80031518: type 6, byte +3 = 0x80, mode 4) is made at the object's position with y reduced by 0x64, its words +0x9C / +0xA0 set to 0x20 / 0x10, and linked at +0x380. The colour halfword +0x15E is
 * 0x4210. Matching forms: the switch has one call per case, and the first half uses the word views over the halfword pairs the original stores as words.
 * The same function as st05's func_80107FF0 (identical asm: tools/families.py). */
void func_80105360(StgRec *obj) {
    StgTail348 *sub;
    StgRec *child;

    obj->f00 |= 2;
    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    if ((obj->f03 & 0xF0) != 0x50) {
        obj->f54 = 0;
        obj->f58 = 0;
        obj->f56 = ((u32)(s32)obj->f0C << 9) & 0xE00;
    }
    *(u32 *)((u8 *)obj + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
    obj->f0C = obj->f0C & 0xF0;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    sub->flags = 0xE;
    *(u32 *)((u8 *)sub + 4) = 0;       /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x350) = 0;  /* PS1-layout: a word over f350 and f352 */
    *(u32 *)((u8 *)obj + 0x35C) = 0;  /* PS1-layout: a word over f35C and f35E */
    *(u32 *)((u8 *)obj + 0x360) = 0;  /* PS1-layout: a word over f360 and f362 */
    func_80036478((u8 *)obj + 0x36C /* PS1-layout */, 0, -0x60);
    *(u32 *)((u8 *)obj + 0x37C) = 0x7FFFFFFF; /* PS1-layout: a word over f37C and f37E */
    {
        s32 entry8 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[8];
        obj->f78 = 0;
        obj->f6E = entry8;
        obj->fB0 = entry8;
        obj->fB2 = entry8;
    }
    if ((obj->f03 & 0xF0) != 0x50) {
        s32 ground = func_80048E6C((u8 *)obj);
        obj->pos.y = ground;
        obj->f20 = (u32)ground << 16;
    }
    obj->f08 = 1;
    switch (obj->f03 & 0xF0) {
    case 0x00:
        obj->f09 = 0;
        func_800322A8((u8 *)obj, 0, 0);
        break;
    case 0x10:
        obj->f09 = 0xE;
        func_800322A8((u8 *)obj, 1, 0);
        break;
    case 0x20:
        obj->f09 = 0xD;
        func_800322A8((u8 *)obj, 0xC, 0);
        break;
    case 0x30:
        obj->f09 = 0x10;
        obj->f00 &= 0xFD;
        sub->flags = (sub->flags & 0xFFF9) | 0x20;
        func_800322A8((u8 *)obj, 0xA, 0);
        break;
    case 0x40:
        obj->f09 = 0xF;
        obj->f0D = 0;
        obj->f00 &= 0xFD;
        sub->flags = (sub->flags & 0xFFF9) | 0x20;
        func_800322A8((u8 *)obj, 0, 0);
        break;
    case 0x50:
        obj->f09 = 0xB;
        func_800322A8((u8 *)obj, 0x25, 0);
        break;
    }
    *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
    obj->f03 = obj->f03 & 0xF;
    if (obj->f0C != 0) {
        /* NEEDED: the link is reread from sub->u38.link at each store; a local copy of it gives 752 B against 820 B, 47 differing lines. */
        sub->u38.link = PS1_A(func_80031518());
        if (sub->u38.link != 0) {
            PS1_P(StgRec, sub->u38.link)->f00 = 1;
            PS1_P(StgRec, sub->u38.link)->f02 = 6;
            PS1_P(StgRec, sub->u38.link)->f03 = 0x80;
            PS1_P(StgRec, sub->u38.link)->pos.x = obj->pos.x;
            PS1_P(StgRec, sub->u38.link)->pos.y = (u16)obj->pos.y - 0x64;
            PS1_P(StgRec, sub->u38.link)->pos.z = obj->pos.z;
            child = PS1_P(StgRec, sub->u38.link);
            child->f1C = (u32)(s32)child->pos.x << 16;
            child = PS1_P(StgRec, sub->u38.link);
            child->f20 = (u32)(s32)child->pos.y << 16;
            child = PS1_P(StgRec, sub->u38.link);
            child->f24 = (u32)(s32)child->pos.z << 16;
            PS1_P(StgRec, sub->u38.link)->f08 = 4;
            PS1_P(StgRec, sub->u38.link)->f9C = 0x20;
            PS1_P(StgRec, sub->u38.link)->fA0 = 0x10;
        }
    }
    obj->f15E = 0x4210;
}

s32 func_80107878(StgRec *);
s32 func_80107978(StgRec *);

/* Per frame: calls func_80107978(rec) when sub flags mask 0x04 is set, then the handler
 * D_80116864[3 + f09](rec). When sub flags mask 0x01 is set, it picks a new f09 from the current
 * one (0, 1, 2, 3, 5 or 8; func_80107878 on 1, func_80031824 on 8), clears the halfword at +0x0A
 * and clears mask 0x01 of the flags. When f0C is nonzero, moves the record linked by
 * sub.u38.link to pos (y minus 0x64) and refreshes its 16.16 copies. Last, decrements sub.fA
 * when it is nonzero. */
void func_80105694(StgRec *arg0) {
    StgTail348 *sub;

    sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail from the record base */
    if (arg0->sub.flags & 4) {
        func_80107978(arg0);
    }
    PS1_FN(StgFn, D_80116864[3 + arg0->f09])(arg0); /* the handler table starts at D_80116870, entry 3 of D_80116864 */
    if (arg0->sub.flags & 1) {
        switch (arg0->f09) {
        case 8:
            func_80031824((u8 *)arg0);
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B together */
            break;
        case 5:
        case 6:
        case 7:
            if (arg0->f03 < 2) {
                if (arg0->f0C == 0) {
                    goto set_mode_3;
                }
            }
            goto set_mode_2;
        case 9:
        case 10:
        case 11:
            if (arg0->f6E > 0) {
                arg0->f66 = 0x80;
                arg0->f09 = 5;
            } else {
                sub->flags &= 0xFFFB;
                arg0->f09 = 8;
            }
            goto clear_state;
        case 13:
        case 14:
            if (arg0->f0D != 0) {
                arg0->f0D = arg0->f0D - 1;
                goto clear_state;
            }
            /* fall through */
        default:
            if (sub->flags & 0x10) {
                if (arg0->f03 < 2 && arg0->f0C == 0) {
set_mode_3:
                    arg0->f09 = 3;
                    goto clear_state;
                }
set_mode_2:
                arg0->f09 = 2;
                goto clear_state;
            } else if (arg0->f03 & 1) {
                arg0->f09 = 0;
            } else {
                arg0->f09 = 1;
                func_80107878(arg0);
            }
clear_state:
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B together */
            break;
        }
        sub->flags &= 0xFFFE;
    }
    if (arg0->f0C != 0) {
        /* the link word is reloaded at every access, as the original does (the callee-visible stores may alias it) */
        PS1_P(StgRec, sub->u38.link)->pos.x = arg0->pos.x;
        PS1_P(StgRec, sub->u38.link)->pos.y = arg0->pos.y - 0x64;
        PS1_P(StgRec, sub->u38.link)->pos.z = arg0->pos.z;
        PS1_P(StgRec, sub->u38.link)->f1C = (u32)PS1_P(StgRec, sub->u38.link)->pos.x << 16;
        PS1_P(StgRec, sub->u38.link)->f20 = (u32)PS1_P(StgRec, sub->u38.link)->pos.y << 16;
        PS1_P(StgRec, sub->u38.link)->f24 = (u32)PS1_P(StgRec, sub->u38.link)->pos.z << 16;
    }
    if (sub->fA != 0) {
        sub->fA--;
    }
}

/* When the byte at +0xC (as s8) is nonzero, sets byte 8 of the record addressed by the word at
 * +0x380 to 0. Then calls func_80031824(rec) in either case. */
void func_80105900(StgRec *arg0) {
    if (*(s8 *)((u8 *)arg0 + 0xC) != 0) { /* PS1-layout */
        PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x380))[8] = 0; /* PS1-layout */
    }
    func_80031824((u8 *)arg0);
}

void func_80047148(void *, void *);

/* Per frame: a switch on state. Case 0 sets state = 1 and initial sub and f4C/f4E values, spawns
 * up to 6 effect records with func_80031618() (kind 3, positions from f180[i]), sets bytes
 * +0xFB, +0x103, +0x107, +0x10B and +0x10F to -1, calls func_80047148(rec, f180) and falls into
 * case 1. Case 1 counts the halfword sub.f4 down: state = 2 when it reaches 0 or less, else sets
 * f46 from f4C. Case 2 steps sub.f6 (mod 4), calls func_8002FEA4, and tests func_8004B414(rec)
 * mask 0x1000 with pos.y lowered by 0x34 (restored afterwards): on a hit adds 1 to f0B, then
 * either sets state = 3 (f0B == 3) or state = 1 with f4C and f4E halved. Case 3 toggles f00 mask
 * 0x02, counts sub.f4 down and sets sub.flags mask 0x01 when it goes negative. */
void func_8010593C(StgRec *arg0) {
    StgSub *sub = (StgSub *)((u8 *)arg0 + 0x348); /* PS1-layout: the StgSub tail of the record */
    StgFx *fx;
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    u32 t1; /* codegen: one temporary per state, as the original has (a shared one takes another register) */
    u32 t2;
    u32 t3;
    u16 y; /* NEEDED: `y` stays u16: as u32 it changes 2 differing lines */

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->sub.f4 = 0x40;
        arg0->f4E = 0x40;
        arg0->sub.f6 = 0;
        arg0->f0C = 0;
        arg0->fAC = 0;
        arg0->f4C = 0x30;
        arg0->sub.flags &= 0xFFFD;
        i = 0;
        do {
            fx = (StgFx *)func_80031618();
            if (fx == NULL) {
                break;
            }
            fx->kind = 3;
            fx->f2 = 0x83;
            fx->f1C = arg0->f180[i].vx;
            fx->f1E = arg0->f180[i].vy;
            fx->f20 = arg0->f180[i].vz;
            i++;
        } while (i < 6);
        *(s8 *)((u8 *)arg0 + 0xFB) = -1; /* PS1-layout */
        *(s8 *)((u8 *)arg0 + 0x103) = -1; /* PS1-layout */
        *(s8 *)((u8 *)arg0 + 0x107) = -1; /* PS1-layout */
        *(s8 *)((u8 *)arg0 + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)arg0 + 0x10F) = -1; /* PS1-layout */
        func_80047148(arg0, arg0->f180);
        /* fall through */
    case 1:
        t1 = *(u16 *)&sub->f4 - 1;
        *(u16 *)&sub->f4 = t1;
        if ((s32)(t1 << 16) <= 0) {
            arg0->state = 2;
        } else {
            arg0->f46 = ((u16)arg0->f4C - (s32)t1) * 2;
        }
        /* fall through */
    case 2:
        arg0->f00 |= 2;
        t2 = (*(u16 *)&sub->f6 + 1) & 3;
        *(u16 *)&sub->f6 = t2;
        if (arg0->f6E <= 0) {
            if (t2 == 0) {
                arg0->f00 &= 0xFD;
            }
        }
        func_8002FEA4((u8 *)arg0, 0, arg0->f46 * 0x10, 0);
        y = arg0->pos.y - 0x34;
        *(u16 *)&arg0->pos.y = y;
        arg0->f20 = (u32)y << 16;
        if (func_8004B414((u8 *)arg0) & 0x1000) {
            arg0->f0B++;
            if (arg0->f0B == 3) {
                sub->f4 = 0x16;
                arg0->state = 3;
            } else {
                arg0->state = 1;
                arg0->f00 |= 2;
                arg0->f4C = (s32)((u32)(u16)arg0->f4C << 16) >> 17;
                arg0->f4E = (s32)((u32)(u16)arg0->f4E << 16) >> 17; /* NEEDED: `arg0->f4E` is read again at each of its 2 uses, as the original does: a local for it changes 7 differing lines */
                sub->f4 = arg0->f4E;
            }
        }
        y = arg0->pos.y + 0x34;
        *(u16 *)&arg0->pos.y = y;
        arg0->f20 = (u32)y << 16;
        return;
    case 3:
        arg0->f00 ^= 2;
        t3 = *(u16 *)((u8 *)arg0 + 0x34C) /* PS1-layout: sub.f4 */ - 1;
        *(u16 *)((u8 *)arg0 + 0x34C) /* PS1-layout: sub.f4 */ = t3;
        if ((s32)(t3 << 16) < 0) {
            arg0->sub.flags |= 1;
        }
        return;
    }
}

/* Per frame: state 0 sets sub.f4 = 0x78, state = 1 and fAC = 0, then falls into state 1, which
 * counts sub.f4 down and sets mask 0x01 of sub.flags once it is negative. */
void func_80105BF8(StgRec *arg0) {
    StgSub *sub;
    s16 temp_v0;
    u8 temp_v1;

    sub = (StgSub *)((u8 *)arg0 + 0x348); /* PS1-layout: the StgSub tail of the record */
    temp_v1 = arg0->state;
    switch (temp_v1) {
    case 0:
        sub->f4 = 0x78;
        arg0->state = 1;
        arg0->fAC = 0;
        /* fallthrough */
    case 1:
        temp_v0 = sub->f4 - 1;
        sub->f4 = temp_v0;
        if (temp_v0 < 0) {
            sub->flags |= 1;
        }
        return;
    }
}

/* Per frame: state 0 sets state = 1, fAC = 1 and sub.f4 = 0x5A, then falls into state 1. State 1
 * counts sub.f4 down and sets mask 0x01 of sub.flags and returns once it is negative. Otherwise
 * it adds f66 to f56 (mod 0x1000), calls func_8002FEA4(rec, 0x30, 0, 0) and func_8004B414(rec),
 * and sets pos.y from func_80048E6C(rec). When pos.y is 0x11 or more above pos2.y, sets f09 =
 * 0xC, clears the halfword at +0x0A and restores pos and fix from pos2 and fix2; else, when the
 * func_8004B414 result has mask 0x0F00, adds 0x800 to f56 (mod 0x1000). */
void func_80105C64(StgRec *arg0) {
    StgSub *sub;
    s32 hit;
    s16 y;
    s16 t;

    sub = (StgSub *)((u8 *)arg0 + 0x348); /* PS1-layout: the StgSub tail of the record */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        sub->f4 = 0x5A;
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if (t < 0) {
            sub->flags |= 1;
            return;
        }
        arg0->f56 = (arg0->f56 + arg0->f66) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x30, 0, 0);
        hit = func_8004B414((u8 *)arg0);
        y = func_80048E6C((u8 *)arg0);
        arg0->pos.y = y;
        arg0->f20 = (u32)y << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x11) {
            arg0->f09 = 0xC;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            return;
        }
        if (hit & 0xF00) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

/* Per frame: state 0 sets state = 1, fAC = 0xA and sub.f4 = 0xF, then falls into state 1. State
 * 1 counts sub.f4 down and sets mask 0x01 of sub.flags and returns once it is negative.
 * Otherwise it calls func_8002FEA4(rec, 0x80, 0, 0) and func_8004B414(rec), and sets pos.y from
 * func_80048E6C(rec). When pos.y is 0x11 or more above pos2.y, sets f09 = 0xC, clears the
 * halfword at +0x0A and restores pos and fix from pos2 and fix2; else, when the func_8004B414
 * result has mask 0x0F00, adds 0x800 to f56 (mod 0x1000). */
void func_80105DC4(StgRec *arg0) {
    StgSub *sub;
    s32 hit;
    s16 y;
    s16 t;

    sub = (StgSub *)((u8 *)arg0 + 0x348); /* PS1-layout: the StgSub tail of the record */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0xA;
        sub->f4 = 0xF;
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if (t < 0) {
            sub->flags |= 1;
            return;
        }
        func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
        hit = func_8004B414((u8 *)arg0);
        y = func_80048E6C((u8 *)arg0);
        arg0->pos.y = y;
        arg0->f20 = (u32)y << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x11) {
            arg0->f09 = 0xC;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            return;
        }
        if (hit & 0xF00) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

s32 func_80031E60(VECTOR *, s32, s32, VECTOR *, s32, s32);
/* Chase step of a ground enemy: wind up (state 0), then turn toward the player and walk at it (state 1). It switches to its
 * attack action (f09 = 6 or 7 by f0C) when it faces the player within 0x10 and is close enough, to action 5 when the
 * player is within the 0x800 / 0x400 reach test, and to action 0xC (back to its old position) when the ground rises more than 0x10.
 * The same function as st05's func_80108BA4 (identical asm: tools/families.py). */
void func_80105F14(StgRec *arg0) {
    PL_WORK *player;
    StgTail348 *tail;
    s32 wall_hit;
    s16 turn_step; /* NEEDED: the asm shows the halfword width (s32 gives 572 B, not 600 B) */
    s32 ground_y;

    tail = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail of the record */
    player = (PL_WORK *)D_800B51B0;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->f44 = 8;
        arg0->f66 = 0x10;
        if (arg0->f0C != 0) { /* a store in each arm */
            *(u32 *)((u8 *)arg0 + 0x37C) = 0x80000; /* PS1-layout: a word over f37C and f37E */
            arg0->fAC = 9;
        } else {
            *(u32 *)((u8 *)arg0 + 0x37C) = 0x8000; /* PS1-layout */
            arg0->fAC = 2;
        }
        /* fallthrough */
    case 1:
        if (!(tail->flags & 0x10)) {
            tail->flags |= 1;
            return;
        }
        if (func_80031E60((VECTOR *)&player->fix, player->rot.y, 0x800, (VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x400) != 0) {
            arg0->f66 = 0x80;
            arg0->f09 = 5;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B; matching: the combined halfword clear */
            arg0->fAC = arg0->fAD;
            return;
        }
        turn_step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&player->pos, arg0->f56, arg0->f66);
        if ((turn_step < 0 ? -turn_step : turn_step) < 0x10 && (u32)arg0->f80 < *(u32 *)((u8 *)tail + 0x34) /* PS1-layout */) {
            if (arg0->f0C == 0) {
                arg0->f09 = 7;
            } else {
                arg0->f09 = 6;
            }
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
            arg0->fAC = arg0->fAD;
            return;
        }
        arg0->f56 = (arg0->f56 + turn_step) & 0xFFF;
        func_8002FEA4((u8 *)arg0, arg0->f44 * 0x10, 0, 0);
        wall_hit = func_8004B414((u8 *)arg0);
        ground_y = func_80048E6C((u8 *)arg0);
        arg0->pos.y = ground_y;
        arg0->f20 = (u32)ground_y << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x11) {
            arg0->f09 = 0xC;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            return;
        }
        if (wall_hit & 0xF00) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

/* Per frame: state 0 sets state = 1, f44 = 0xC, f66 = 0x18, fAC = 9 and the word at +0x37C to
 * 0x80000 (f0C nonzero) or 0x8000, then falls into state 1. State 1 sets mask 0x01 of the tail
 * flags and returns when mask 0x10 of them is clear. Otherwise, when the absolute turn toward
 * the player is below 0x10 and f80 is below the word at +0x37C (unsigned), it sets f09 = 7 (f0C
 * == 0) or 6, fAC = fAD, clears the halfword at +0x0A and returns. Else it turns f56 toward the
 * player, calls func_8002FEA4 and func_8004B414, sets pos.y from func_80048E6C and, when pos.y
 * is 0x11 or more above pos2.y, sets f09 = 0xC, clears the halfword at +0x0A and restores pos
 * and fix. A hit with mask 0x0F00 adds 0x800 to f56; otherwise, when sub.f2 & 0x1FF is 0, sets
 * f09 = 0xA and clears the halfword at +0x0A. */
void func_8010616C(StgRec *arg0) {
    PL_WORK *pl;
    StgTail348 *sub;
    s32 hit;
    s32 turn; /* s32 holding the s16 result: an s16 local costs a move in the abs */
    s16 y;

    sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail of the record */
    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->f44 = 0xC;
        arg0->f66 = 0x18;
        arg0->fAC = 9;
        if (arg0->f0C != 0) { /* a store in each arm: a ?: or a shared temporary hoists the constant into another register */
            *(u32 *)((u8 *)arg0 + 0x37C) = 0x80000; /* PS1-layout: a word over f37C and f37E */
        } else {
            *(u32 *)((u8 *)arg0 + 0x37C) = 0x8000; /* PS1-layout */
        }
        /* fallthrough */
    case 1:
        if (!(sub->flags & 0x10)) {
            sub->flags |= 1;
            return;
        }
        turn = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f66);
        if (turn < 0) {
            turn = -turn;
        }
        if ((s16)turn < 0x10 && (u32)arg0->f80 < *(u32 *)((u8 *)sub + 0x34) /* PS1-layout */) {
            if (arg0->f0C == 0) { /* a store in each arm: a shared temporary takes v1 and moves the fAD load above the store */
                arg0->f09 = 7;
            } else {
                arg0->f09 = 6;
            }
            arg0->fAC = arg0->fAD;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            return;
        }
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&pl->pos, (SVECTOR *)&arg0->pos, arg0->f56, arg0->f66)) & 0xFFF;
        func_8002FEA4((u8 *)arg0, arg0->f44 * 0x10, 0, 0);
        hit = func_8004B414((u8 *)arg0);
        y = func_80048E6C((u8 *)arg0);
        arg0->pos.y = y;
        arg0->f20 = (u32)y << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x11) {
            arg0->f09 = 0xC;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            return;
        }
        if (hit & 0xF00) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            return;
        }
        if (!(*(u16 *)&sub->f2 & 0x1FF)) {
            arg0->f09 = 0xA;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
        }
        return;
    }
}

/* Per frame: state 0 sets state = 1, fAC = 1 and f350 = 0, then falls into state 1, which counts
 * the halfword sub.f4 down. When it goes negative as an s16 it sets mask 0x01 of sub.flags and
 * returns; otherwise it adds f66 to f56 (mod 0x1000). */
void func_80106398(StgRec *arg0) {
    StgSub *sub;
    u16 cnt;

    sub = &arg0->sub;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f350 = 0;
        /* fallthrough */
    case 1:
        cnt = sub->f4 - 1;
        sub->f4 = cnt;
        if ((s16)cnt < 0) {
            sub->flags |= 1;
            return;
        }
        arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
        return;
    }
}

/* Turn step: on state 0 sets fAC to 1, the state to 1 and clears f350. Then adds the step from func_80031BEC (limit f66) to f56 (& 0xFFF):
 * with arguments (own pos, player pos), or (player pos, own pos) when f03 < 2 and f0C is 0. When the step is 0 it sets bit 0 (mask 0x1) of
 * the sub-record's flags instead. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the PS1 build retains the assembly; the PC body is checked against assembly-derived cases. */
void func_8010641C(StgRec *rec) {
    s32 turn;
    SVECTOR own_pos, player_pos;

    switch (rec->state) {
    case 0:
        rec->fAC = 1;
        rec->state = 1;
        rec->f350 = 0;
        /* fallthrough */
    case 1:
        break;
    default:
        return;
    }
    /* The turn helper reads coordinates only. Copy the distinct record types into its vector type. */
    memcpy(&own_pos, &rec->pos, sizeof(own_pos));
    memcpy(&player_pos, &((PL_WORK *)D_800B51B0)->pos, sizeof(player_pos));
    if (rec->f03 < 2 && rec->f0C == 0) {
        turn = func_80031BEC(&player_pos, &own_pos, rec->f56, rec->f66);
    } else {
        turn = func_80031BEC(&own_pos, &player_pos, rec->f56, rec->f66);
    }
    if ((s16)turn == 0) {
        rec->sub.flags |= 1;
        return;
    }
    rec->f56 = ((u16)rec->f56 + (u16)turn) & 0xFFF;
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_801048E0", func_8010641C);
#endif

/* Per frame: state 0 sets sub.f4 = 0xF, fAC = 0x30, state = 1 and f350 = 0, then falls into
 * state 1, which counts sub.f4 down and leaves while it is not negative as an s16. Then, on the
 * record at sub.u38.link, it sets f08 = 0, f64 = f56 and the words at +0x9C and +0xA0 to 0x20
 * and 0x10; it sets f0C = 0, sub.f4 = 8 and state = 2 and falls into state 2, which counts
 * sub.f4 down and sets mask 0x01 of sub.flags once it is negative as an s16. */
void func_80106508(StgRec *arg0) {
    StgTail348 *sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    StgRec *obj;

    switch (arg0->state) {
    case 0:
        sub->f4 = 0xF;
        arg0->fAC = 0x30;
        arg0->state = 1;
        arg0->f350 = 0;
    case 1:
        sub->f4 = sub->f4 - 1;
        if ((s16) sub->f4 >= 0) {
            break;
        }
        PS1_P(StgRec, sub->u38.link)->f08 = 0; /* PS1-layout */
        PS1_P(StgRec, sub->u38.link)->f64 = arg0->f56; /* PS1-layout */
        obj = PS1_P(StgRec, sub->u38.link); /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x9C) = 0x20;              /* PS1-layout */
        obj = PS1_P(StgRec, sub->u38.link); /* PS1-layout */
        *(u32 *)((u8 *)obj + 0xA0) = 0x10;              /* PS1-layout */
        arg0->f0C = 0;
        sub->f4 = 8;
        arg0->state = 2;
    case 2:
        sub->f4 = sub->f4 - 1;
        if ((s16) sub->f4 < 0) {
            sub->flags |= 1;
        }
        break;
    }
}


/* Per frame: first sets f350 = 0 when mask 0x02000000 of the word at +0x35C is set. Then a
 * switch on state. State 0 sets sub.f4 = 0xF, fAC = 0x15 and state = 1. State 1 counts sub.f4
 * down; when negative it sets state = 2, fAC = 0x18, f44 = 0xF, sub.f4 = 0xF and sub.f8 from
 * byte +0xA of the descriptor D_80098844[f02] points to, and falls into state 2. State 2 counts
 * sub.f4 down, clears f44 when that mask of the word at +0x35C is set, sets f46 from 8 - sub.f4,
 * calls func_8002FEA4 and func_8004B414; on a hit, mask 0x0F00 clears f44 and mask 0x1000 sets
 * sub.f4 = 0xF, sub.f8 = 0, fAC = 0x17 and state = 3. State 3 counts sub.f4 down (state = 4,
 * sub.f4 = 0x12, fAC = 0x23 when negative, else counts f44 down toward 0), calls func_8002FEA4
 * and func_8004B414, sets pos.y from func_80048E6C and restores pos and fix from pos2 and fix2
 * when pos.y is 0x11 or more above pos2.y. State 4 counts sub.f4 down and sets mask 0x01 of
 * sub.flags when negative. */
void func_801065F8(StgRec *arg0) {
    StgTail348 *sub;
    s32 hit;
    s16 y;
    s32 d;
    u16 t;

    sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail from the record base */
    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout: a word over f35C and f35E */ & 0x02000000) {
        arg0->f350 = 0;
    }
    switch (arg0->state) {
    case 0:
        sub->f4 = 0xF;
        arg0->fAC = 0x15;
        arg0->state = 1;
        /* fall through */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if ((s32)((u32)t << 16) >= 0) {
            return;
        }
        arg0->state = 2;
        arg0->fAC = 0x18;
        arg0->f44 = 0xF;
        sub->f4 = 0xF;
        sub->f8 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA]; /* PS1-layout: byte +0xA of the per-kind descriptor that D_80098844[f02] addresses */
        /* fall through */
    case 2:
        sub->f4 = sub->f4 - 1;
        if (*(u32 *)((u8 *)sub + 0x14) /* PS1-layout: a word over f35C and f35E */ & 0x02000000) {
            arg0->f44 = 0;
        }
        d = 8 - *(u16 *)&sub->f4;
        arg0->f46 = d * 4;
        /* the offset is the halfword that f46 receives, narrowed again for the call (the plain d * 0x40 differs) */
        func_8002FEA4((u8 *)arg0, arg0->f44 * 0x10, (s16)(d * 4) * 0x10, 0);
        hit = func_8004B414((u8 *)arg0);
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            arg0->f44 = 0;
        }
        if (!(hit & 0x1000)) {
            return;
        }
        sub->f4 = 0xF;
        sub->f8 = 0;
        arg0->fAC = 0x17;
        arg0->state = 3;
        return;
    case 3:
        t = sub->f4 - 1;
        sub->f4 = t;
        if ((s32)((u32)t << 16) < 0) {
            arg0->state = 4;
            sub->f4 = 0x12;
            arg0->fAC = 0x23;
        } else if (arg0->f44 != 0) {
            arg0->f44 = arg0->f44 - 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44 * 0x10, 0, 0);
        func_8004B414((u8 *)arg0);
        y = func_80048E6C((u8 *)arg0);
        arg0->pos.y = y;
        arg0->f20 = (u32)y << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x11) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        return;
    case 4:
        t = sub->f4 - 1;
        sub->f4 = t;
        if ((s32)((u32)t << 16) < 0) {
            sub->flags |= 1;
        }
        return;
    }
}

/* Per frame: state 0 sets sub.f4 = 0xA, state = 1, fAC = 0x20, f350 = 0, clears mask 0x08 of
 * sub.flags and sets f110 = 7, then falls into state 1. State 1 counts sub.f4 down; when
 * negative sets sub.f4 = 0xA, fAC = 8 and f110 = 6 and falls into state 2. State 2 counts sub.f4
 * down again and, when negative, sets masks 0x09 of sub.flags. */
void func_80106880(StgRec *arg0) {
    StgSub *sub;
    s16 temp_v0; /* s16 needed: s32 is 6 differing lines, 208 -> 204 B */
    s16 temp_v0_2; /* s16 needed: s32 is 6 differing lines, 208 -> 200 B */

    sub = (StgSub *)((u8 *)arg0 + 0x348); /* PS1-layout: the StgSub tail of the record */
    switch (arg0->state) {
    case 0:
        sub->f4 = 0xA;
        arg0->state = 1;
        arg0->fAC = 0x20;
        arg0->f350 = 0;
        sub->flags &= 0xFFF7;
        arg0->f110 = 7;
        /* fallthrough */
    case 1:
        temp_v0 = sub->f4 - 1;
        sub->f4 = temp_v0;
        if (temp_v0 < 0) {
            sub->f4 = 0xA;
            arg0->fAC = 8;
            arg0->f110 = 6;
        }
        /* fallthrough */
    case 2:
        temp_v0_2 = sub->f4 - 1;
        sub->f4 = temp_v0_2;
        if (temp_v0_2 < 0) {
            sub->flags |= 9;
        }
        return;
    }
}

void func_8002FEA4(u8 *, s32, s32, s32);

/* A step handler of a stage object (PS1-layout: the counters at +0x34C and +0x34E, the flag halfword at +0x348), phase byte +0xA. Phase 0 starts it: counter +0x34C = 4, animation
 * +0xAC = 0x21, the offset pair +0x44 / +0x46 = 0xD / -0x18, +0x110 = 7, flag bit 3 and the word +0x350 cleared, the heading +0x56 kept to 12 bits, and with +0xC set the linked
 * object (+0x380) is reset (+8 = 0, +0x64 = the heading, +0x9C = 0x20, +0xA0 = 0x10, +0xC cleared); it falls into phase 1. Phase 1 counts +0x34C down: while it stays
 * non-negative and below 2 the object moves (func_8002FEA4 with +0x44 / +0x46) and func_8004B414 runs; below zero the counter becomes 7, phase 2, animation 0x22. Phase 2 counts
 * down, sets +0x46 = (4 - counter) * 8, moves by +0x44 * 0x10 and a turned height, and reads func_8004B414's mask: bits 0xF00 clear +0x44, bit 0x1000 with the counter at or below 0
 * goes on to phase 3 (counter 0x12, animation 0x23). Phase 3 counts down and, once negative, sets flag bits 1 and 8 and +0x110 = 6. Every call sets record flag 2 and steps the
 * counter +0x34E mod 4; flag 2 is cleared again when the hit points +0x6E are at or below 0 and that counter is 0. */
void func_80106950(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 hit;
    s32 n;
    s32 t;

    switch (obj->state) {
    case 0:
        sub->f4 = 4;
        obj->state = 1;
        obj->fAC = 0x21;
        obj->f44 = 0xD;
        obj->f46 = -0x18;
        sub->flags &= 0xFFF7;
        obj->f350 = 0;
        obj->f110 = 7;
        obj->f56 &= 0xFFF;
        if (obj->f0C != 0) {
            /* NEEDED: the linked object is reached through sub->u38.link at each store; a local holding the pointer is 13 lines off and 16 B shorter (620 -> 604 B). */
            PS1_P(StgRec, sub->u38.link)->f08 = 0;
            PS1_P(StgRec, sub->u38.link)->f64 = obj->f56;
            PS1_P(StgRec, sub->u38.link)->f9C = 0x20;
            PS1_P(StgRec, sub->u38.link)->fA0 = 0x10;
            obj->f0C = 0;
        }
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 >= 0) {
            if (sub->f4 < 2) {
                func_8002FEA4((u8 *)obj, obj->f44, obj->f46, 0);
                func_8004B414((u8 *)obj);
            }
        } else {
            sub->f4 = 7;
            obj->state = 2;
            obj->fAC = 0x22;
    case 2:
            t = (u16)sub->f4 - 1;
            n = 4 - t;
            sub->f4 = t;
            obj->f46 = n * 8;
            func_8002FEA4((u8 *)obj, obj->f44 * 0x10, (s32)((u32)n << 0x13) >> 0xC, 0);
            hit = func_8004B414((u8 *)obj);
            if (hit != 0) {
                if (hit & 0xF00) {
                    obj->f44 = 0;
                }
                if ((hit & 0x1000) && sub->f4 <= 0) {
                    sub->f4 = 0x12;
                    obj->state = 3;
                    obj->fAC = 0x23;
                }
            }
        }
        break;
    case 3:
        /* NEEDED: the counter is reread through obj->sub.f4 for the test below; a local holding it is 4 lines off. */
        obj->sub.f4 = (u16)obj->sub.f4 - 1;
        if (obj->sub.f4 < 0) {
            sub->flags |= 1;
            obj->f110 = 6;
            sub->flags |= 8;
        }
        break;
    }
    obj->f00 |= 2;
    /* NEEDED: the step counter is reread through sub->f6 for the test below; a local holding it is 4 lines off. */
    sub->f6 = (sub->f6 + 1) & 3;
    if (obj->f6E <= 0 && sub->f6 == 0) {
        obj->f00 &= 0xFD;
    }
}

/* Per frame: a switch on state, with sub.f4 as the timer. State 0 sets the starting values
 * (sub.f4 = 4, sub.f6 = sub.f8 = 0, state = 1, fAC = 0x25, f44 = -0xB, f46 = -0x18, f110 = 7,
 * clears sub.flags mask 0x08) and, when f0C is nonzero, sets f08, f64, f9C and fA0 on the record
 * at sub.u38.link and clears f0C. State 1 counts down, calling func_8002FEA4 and func_8004B414
 * when the count is 0 or 1, then moves to state 2 (fAC = 0x26, sub.f4 = 0xB). State 2 steps f46,
 * calls func_8002FEA4 and func_8004B414, clears f44 on a hit with mask 0x0F00 and, on a hit with
 * mask 0x1000 when sub.f4 <= 0, sets sub.f4 = 0x26, state = 3 and fAC = 0x27. States 3 and 4
 * count down (state 4: fAC = 0x28, sub.f4 = 0x11) and finally set sub.flags masks 0x01 and 0x08
 * and f110 = 6. After the switch, in every case: sets mask 0x02 of f00, steps sub.f6 modulo 4
 * and clears mask 0x02 of f00 when f6E <= 0 and sub.f6 is 0. */
void func_80106BBC(StgRec *arg0) {
    StgTail348 *sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail from the record base */
    s32 n;
    s32 hit;
    s32 t;

    switch (arg0->state) {
    case 0:
        sub->f4 = 4;
        sub->f6 = 0;
        sub->f8 = 0;
        sub->flags &= 0xFFF7;
        arg0->state = 1;
        arg0->fAC = 0x25;
        arg0->f44 = -0xB;
        arg0->f46 = -0x18;
        arg0->f110 = 7;
        arg0->f56 &= 0xFFF;
        if (arg0->f0C != 0) {
            /* the link is re-read for each store, as the original does */
            PS1_P(StgRec, sub->u38.link)->f08 = 0;
            PS1_P(StgRec, sub->u38.link)->f64 = (arg0->f56 + 0x800) & 0xFFF;
            PS1_P(StgRec, sub->u38.link)->f9C = 0x20;
            PS1_P(StgRec, sub->u38.link)->fA0 = 0x10;
            arg0->f0C = 0;
        }
        /* fallthrough */
    case 1:
        sub->f4 = sub->f4 - 1;
        if (sub->f4 >= 0) {
            if (sub->f4 < 2) {
                func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
                func_8004B414((u8 *)arg0);
            }
        } else {
            sub->f4 = 0xB;
            arg0->state = 2;
            arg0->fAC = 0x26;
        case 2:
            t = (u16)sub->f4 - 1; /* codegen: the unsigned halfword load, no mask before the subtract (a u16 local masks it) */
            n = 8 - t;
            sub->f4 = t;
            arg0->f46 = n * 8;
            func_8002FEA4((u8 *)arg0, arg0->f44 * 0x10, (s32)((u32)n << 19) >> 12, 0);
            hit = func_8004B414((u8 *)arg0);
            if (hit != 0) {
                if (hit & 0xF00) {
                    arg0->f44 = 0;
                }
                if ((hit & 0x1000) && sub->f4 <= 0) {
                    sub->f4 = 0x26;
                    arg0->state = 3;
                    arg0->fAC = 0x27;
                }
            }
        }
        break;
    case 3:
        sub->f4 = sub->f4 - 1;
        if (sub->f4 < 0) {
            sub->f4 = 0x11;
            arg0->state = 4;
            arg0->fAC = 0x28;
        case 4:
            sub->f4 = sub->f4 - 1;
            if (sub->f4 < 0) {
                sub->flags |= 1;
                arg0->f110 = 6;
                sub->flags |= 8;
            }
        }
        break;
    }
    arg0->f00 |= 2;
    sub->f6 = (sub->f6 + 1) & 3;
    if (arg0->f6E <= 0 && sub->f6 == 0) {
        arg0->f00 &= 0xFD;
    }
}

/* Per-frame step of a stage object that slides out and then drifts under its own movement (six states in obj->state; the timer is tail->f4):
 * 0 sets up (timer 5, offset (8, -14)); 1 waits the timer out; 2 re-arms it (14) and slides the offset in (f46 = (7 - timer) * 2) until it
 * runs out; 3 moves the record by the offset (func_8002FEA4) and tests the hit mask (func_8004B414): 0xF00 zeroes the x offset, 0x1000 ends the
 * move, either to state 4 (timer 14, releases the linked object obj->f0C holds) or, when the low nibble of the tail's halfword at +2 is set,
 * straight to state 5; 4 and 5 count down and the last sets bit 0 of tail->flags. fAC is the animation index (0x10.. per step). */
void func_80106E54(StgRec *obj) {
    StgTail348 *tail;
    u16 timer;
    s32 left;
    s32 hit_mask;

    tail = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record */
    switch (obj->state) {
    case 0:
        tail->f4 = 5;
        tail->f8 = 0;
        obj->state = 1;
        obj->fAC = 0x10;
        obj->f44 = 8;
        obj->f46 = -0xE;
        /* fallthrough */
    case 1:
        timer = tail->f4 - 1;
        tail->f4 = timer;
        if ((s16)timer >= 0) {
            return;
        }
        tail->f4 = 0xE;
        obj->state = 2;
        obj->fAC = 0x11;
        /* fallthrough */
    case 2:
        left = (u16)tail->f4 - 1;
        tail->f4 = left;
        if ((s16)left < 0) {
            obj->state = 3;
            obj->f44 = 0;
        } else {
            obj->f46 = (7 - left) * 2;
        }
        /* fallthrough */
    case 3:
        if (obj->state == 3) {
            left = (u16)tail->f4;
            left--; /* matching form: load, then decrement, then both stores */
            tail->f4 = left;
            obj->f46 = (7 - left) * 2;
        }
        func_8002FEA4((u8 *)obj, (u32)(s32)obj->f44 << 4, (u32)(s32)obj->f46 << 4, 0);
        hit_mask = func_8004B414((u8 *)obj);
        if (hit_mask != 0) {
            if (hit_mask & 0xF00) {
                obj->f44 = 0;
            }
            if (hit_mask & 0x1000) {
                if ((*(u16 *)((u8 *)tail + 2) & 0xF) == 0) { /* PS1-layout: the halfword at tail offset 2 (f2 and the byte after it) */
                    tail->f4 = 0xE;
                    obj->state = 4;
                    obj->fAC = obj->fAC + 3;
                    if (obj->f0C != 0) {
                        PS1_P(StgRec, tail->u38.link)->f08 = 0;
                        PS1_P(StgRec, tail->u38.link)->f64 = (obj->f56 + 0x800) & 0xFFF;
                        PS1_P(StgRec, tail->u38.link)->f9C = 0x20;
                        PS1_P(StgRec, tail->u38.link)->fA0 = 0x10;
                        obj->f0C = 0;
                    }
                    obj->f110 = 7;
                } else {
                    tail->f4 = 7;
                    obj->state = 5;
                    obj->fAC = obj->fAC + 2;
                }
            }
        }
        break;
    case 4:
        timer = tail->f4 - 1;
        tail->f4 = timer;
        if ((s16)timer >= 0) {
            break;
        }
        obj->f110 = 6;
        tail->f4 = 0x26;
        obj->state = 5;
        obj->fAC = 0x28;
        /* fallthrough */
    case 5:
        timer = tail->f4 - 1;
        tail->f4 = timer;
        if ((s16)timer < 0) {
            tail->flags |= 1;
        }
        break;
    }
}

/* Per frame: state 0 sets sub.f4 = 0xE, state = 1, f350 = 0 and fAC = 0xC. Then three timer
 * stages follow in a chain: when sub.f4 goes negative, state 1 sets sub.f4 = (sub.f2 & 0x1F) +
 * 8, state = 2, fAC = 0xD; state 2 sets sub.f4 = 7, state = 3, fAC = 0xE; state 3 sets mask 0x01
 * of sub.flags. After the switch, when mask 0x10 of sub.flags is set, sets f0D = 0 and mask 0x01
 * of sub.flags. */
void func_801070B4(StgRec *arg0) {
    StgTail348 *sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */

    switch (arg0->state) {
    case 0:
        sub->f4 = 0xE;
        arg0->state = 1;
        arg0->f350 = 0;
        arg0->fAC = 0xC;
        /* fallthrough */
    case 1:
        if (--sub->f4 < 0) {
            sub->f4 = (*(u16 *)((u8 *)sub + 2) & 0x1F) + 8; /* PS1-layout: halfword over sub.f2 and sub.cnt */
            arg0->state = 2;
            arg0->fAC = 0xD;
        case 2:
            if (--sub->f4 < 0) {
                sub->f4 = 7;
                arg0->state = 3;
                arg0->fAC = 0xE;
            case 3:
                if (--sub->f4 < 0) {
                    sub->flags |= 1;
                }
            }
        }
        break;
    }
    if (sub->flags & 0x10) {
        arg0->f0D = 0;
        sub->flags |= 1;
    }
}

/* Clears mask 0x02 of f00. */
void func_801071E0(StgRec *arg0) {
    arg0->f00 &= 0xFD;
}

/* Per frame: a switch on state. State 1 sets state = 2, fAC = 0x11, f00 mask 0x02, sub.f4 = 8,
 * sub.f8 = 0 and bytes +0x10B and +0x10F to -1, then falls into state 2, which counts sub.f4
 * down, subtracting 4 from pos.y each frame and setting state = 3, fAC = 0xA when it goes
 * negative. State 4 sets state = 5, fAC = 0x11 and sub.f4 = 8 and falls into state 5, which
 * counts sub.f4 down, adding 8 to pos.y each frame and, when it goes negative, sets state = 6
 * and clears mask 0x02 of f00. States 0 and 3 do nothing. */
void func_801071F4(StgRec *arg0) {
    StgTail348 *sub = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */

    switch (arg0->state) {
    case 0:
        break;
    case 1:
        arg0->state = 2;
        arg0->fAC = 0x11;
        arg0->f00 |= 2;
        sub->f4 = 8;
        sub->f8 = 0;
        *(s8 *)((u8 *)arg0 + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)arg0 + 0x10F) = -1; /* PS1-layout */
        /* fallthrough */
    case 2:
        if (--sub->f4 < 0) {
            arg0->state = 3;
            arg0->fAC = 0xA;
        } else {
            arg0->pos.y -= 4;
        }
        break;
    case 3:
        break;
    case 4:
        arg0->state = 5;
        arg0->fAC = 0x11;
        sub->f4 = 8;
        /* fallthrough */
    case 5:
        if (--sub->f4 < 0) {
            arg0->state = 6;
            arg0->f00 &= 0xFD;
        } else {
            arg0->pos.y += 8;
        }
        break;
    }
}

/* A step handler of a stage object that carries a child object (PS1-layout: the group at +0x348, the link to the child at +0x380), phase byte +0xA. Phase 0 clears +0xD and takes a
 * child from func_80031518 (none: mode +9 = 0xF, phase cleared, +0xD = 1, return); the child gets byte +0 = 1, +8 = 4, +2 = 6 and +3 = 0x80; the object gets animation +0xAC = 0x30,
 * the counter +0x34C = 0xF, +0x350 = 0, the bytes +0x10B and +0x10F = -1 and record flag 2, and falls into phase 1. Phase 1 counts down: while non-negative the heading +0x56 turns
 * toward the player (func_80031BEC, limit 0x40), the height +0x16 drops by 4 (+0x20 follows in fixed point) and the child is set to the object's position with y less 0x64; once
 * negative the child is reset (+8 = 0, +0x64 = the heading, +0x9C = 0x18, +0xA0 = 8), +0xC cleared, the counter 8 and phase 2. Phase 2 counts down, then (animation 0x11, counter 8)
 * phase 3 counts down while the height +0x16 grows by 8 a frame; when it ends the mode +9 is 0xF, the phase cleared, +0xD = 1 and record flag 2 cleared. */
void func_801072F4(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 t;

    switch (obj->state) {
    case 0:
        obj->f0D = 0;
        sub->u38.link = PS1_A(func_80031518());
        if (sub->u38.link == 0) {
            obj->f09 = 0xF;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            obj->f0D = 1;
            return;
        }
        PS1_P(StgRec, sub->u38.link)->f00 = 1;
        PS1_P(StgRec, sub->u38.link)->f08 = 4;
        PS1_P(StgRec, sub->u38.link)->f02 = 6;
        PS1_P(StgRec, sub->u38.link)->f03 = 0x80;
        obj->fAC = 0x30;
        sub->f4 = 0xF;
        obj->state = 1;
        obj->f350 = 0;
        *(s8 *)((u8 *)obj + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)obj + 0x10F) = -1; /* PS1-layout */
        obj->f00 |= 2;
        /* fall through */
    case 1:
        t = (u16)sub->f4 - 1;
        sub->f4 = t;
        if ((s16)t >= 0) {
            obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x40)) & 0xFFF;
            obj->pos.y -= 4;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
            PS1_P(StgRec, sub->u38.link)->pos.x = obj->pos.x;
            PS1_P(StgRec, sub->u38.link)->pos.y = obj->pos.y - 0x64;
            PS1_P(StgRec, sub->u38.link)->pos.z = obj->pos.z;
            PS1_P(StgRec, sub->u38.link)->f1C = (u32)(s32)PS1_P(StgRec, sub->u38.link)->pos.x << 16;
            PS1_P(StgRec, sub->u38.link)->f20 = (u32)(s32)PS1_P(StgRec, sub->u38.link)->pos.y << 16;
            PS1_P(StgRec, sub->u38.link)->f24 = (u32)(s32)PS1_P(StgRec, sub->u38.link)->pos.z << 16;
            return;
        }
        PS1_P(StgRec, sub->u38.link)->f08 = 0;
        PS1_P(StgRec, sub->u38.link)->f64 = obj->f56;
        PS1_P(StgRec, sub->u38.link)->f9C = 0x18;
        PS1_P(StgRec, sub->u38.link)->fA0 = 8;
        obj->f0C = 0;
        sub->f4 = 8;
        obj->state = 2;
        /* fall through */
    case 2:
        t = (u16)sub->f4 - 1;
        sub->f4 = t;
        if ((s16)t < 0) {
            obj->state = 3;
            obj->fAC = 0x11;
            sub->f4 = 8;
            /* fall through */
    case 3:
            t = (u16)sub->f4 - 1;
            sub->f4 = t;
            if ((s16)t < 0) {
                obj->f09 = 0xF;
                *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
                obj->f0D = 1;
                obj->f00 &= 0xFD;
                return;
            }
            obj->pos.y += 8;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
        } else {
            return;
        }
        break;
    }
}

extern u32 D_80138094;
extern u32 D_801380A0[];
void func_80030934(u8 *, u8 *, s32, s32);
/* Per frame, with obj = the record at D_80138094. State 0 sets state = 1, fAC = 0x30, bytes
 * +0x10B and +0x10F to -1, sub.f4 = 0xF, f0D = 0, f350 = 0, mask 0x02 of f00, obj f09 = 5 and
 * clears obj's halfword at +0x0A, then falls into state 1. State 1 counts sub.f4 down; while it
 * is not negative it turns f56 toward the D_801380A0[f0E] record with func_80031BEC(..., 0x40),
 * subtracts 4 from pos.y, puts obj 0x50 above pos and copies f56 to obj, then returns. When
 * negative it sets state = 2, f0C = 0, sub.f4 = 8, obj f09 = 2, adjusts the target record's +0xC4/+0xC6
 * vector, calls func_80030934(obj, target, 0x18, 0) and clears mask 0x40 of f0F on the record at
 * D_801380A0[target f0D]; state 2 waits for sub.f4 < 0 (state = 3, fAC = 0x11, sub.f4 = 8);
 * state 3 adds 8 to pos.y each frame and, once sub.f4 is negative, sets f09 = 0xF, clears the
 * halfword at +0x0A, sets f0D = 1 and clears mask 0x02 of f00. */
void func_8010758C(StgRec *arg0) {
    StgRec *obj;
    StgSub *sub;
    StgRec *tgt;

    obj = PS1_P(StgRec, D_80138094);
    sub = &arg0->sub;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x30;
        *(s8 *)((u8 *)arg0 + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)arg0 + 0x10F) = -1; /* PS1-layout */
        sub->f4 = 0xF;
        arg0->f0D = 0;
        arg0->f350 = 0;
        arg0->f00 |= 2;
        obj->f09 = 5;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout; matching: the combined state/f0B halfword clear (splitting all three clears into named byte clears changes seventeen listing lines and adds 12 bytes) */
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 >= 0) {
            arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&PS1_P(StgRec, D_801380A0[(s8)arg0->f0E])->pos, arg0->f56, 0x40)) & 0xFFF;
            arg0->pos.y -= 4;
            arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
            obj->pos.x = arg0->pos.x;
            obj->pos.y = arg0->pos.y - 0x50;
            obj->pos.z = arg0->pos.z;
            obj->f1C = (u32)(s32)obj->pos.x << 0x10;
            obj->f20 = (u32)(s32)obj->pos.y << 0x10;
            obj->f24 = (u32)(s32)obj->pos.z << 0x10;
            obj->f56 = arg0->f56;
            return;
        }
        arg0->state = 2;
        arg0->f0C = 0;
        sub->f4 = 8;
        obj->f09 = 2;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout; matching: the combined state/f0B halfword clear (splitting all three clears into named byte clears changes seventeen listing lines and adds 12 bytes) */
        /* the table entry is looked up again for each use (a kept pointer takes another register) */
        tgt = PS1_P(StgRec, D_801380A0[(s8)arg0->f0E]);
        *(SVECTOR *)((u8 *)tgt + 0xC4) = tgt->f180[0]; /* PS1-layout */
        *(u16 *)((u8 *)PS1_P(StgRec, D_801380A0[(s8)arg0->f0E]) + 0xC6) -= 0x140; /* PS1-layout */
        func_80030934((u8 *)obj, (u8 *)PS1_P(StgRec, D_801380A0[(s8)arg0->f0E]), 0x18, 0);
        PS1_P(StgRec, D_801380A0[(s8)PS1_P(StgRec, D_801380A0[(s8)arg0->f0E])->f0D])->f0F &= 0xBF;
        /* fallthrough */
    case 2:
        sub->f4--;
        if (sub->f4 >= 0) {
            return;
        }
        arg0->state = 3;
        arg0->fAC = 0x11;
        sub->f4 = 8;
        /* fallthrough */
    case 3:
        sub->f4--;
        if (sub->f4 < 0) {
            arg0->f09 = 0xF;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined state/f0B halfword clear (splitting all three clears into named byte clears changes seventeen listing lines and adds 12 bytes) */
            arg0->f0D = 1;
            arg0->f00 &= 0xFD;
            return;
        }
        arg0->pos.y += 8;
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        break;
    }
}

extern u8 D_801168BC[8];
extern u8 D_801168C4[6];

/* Sums bytes of D_801168BC (mask 0x01 of f03 set) or D_801168C4 until the sum exceeds the low
 * nibble of the halfword at +0x34A or six entries are used; the index i then selects: 0, 1, 2
 * set f66 = 0, 6, -6; 3 and 4 set f09 = 4, f66 = 0x10 or -0x10, clear the halfword at +0x0A and
 * set sub.f4 = 0x40; anything else sets f09 = 0 and clears the halfword at +0x0A. Returns 1. */
s32 func_80107878(StgRec *arg0) {
    s16 sum; /* s16: the original sign-extends the running sum (sll/sra 16); s32 changes 20 lines and shrinks it from 256 to 244 B */
    s16 i; /* s16: the original sign-extends the index (sll/sra 16); s32 changes 26 lines and shrinks it from 256 to 240 B */
    u8 *tab;
    StgSub *sub;

    sub = (StgSub *)((u8 *)arg0 + 0x348); /* PS1-layout: the StgSub tail of the record */
    tab = D_801168C4;
    if (arg0->f03 & 1) {
        tab = D_801168BC;
    }
    sum = 0;
    i = 0;
    while (1) { /* exit test in the middle of the body: the sum is tested before the index is stepped */
        sum = sum + *tab;
        if ((*(u16 *)((u8 *)arg0 + 0x34A) /* PS1-layout */ & 0xF) < sum) {
            break;
        }
        i++;
        if (i >= 6) {
            break;
        }
        tab++;
    }
    switch (i) {
    case 0:
        arg0->f66 = 0;
        break;
    case 1:
        arg0->f66 = 6;
        break;
    case 2:
        arg0->f66 = -6;
        break;
    case 3: /* the two arms repeat the tail stores; the original shares them via a jump, cc1 re-merges them */
        arg0->f09 = 4;
        arg0->f66 = 0x10;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B together */
        sub->f4 = 0x40;
        break;
    case 4:
        arg0->f09 = 4;
        arg0->f66 = -0x10;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B together */
        sub->f4 = 0x40;
        break;
    default:
        arg0->f09 = 0;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B together */
        break;
    }
    return 1;
}

extern SVECTOR D_80100244;
s32 func_80031198(SVECTOR *a, SVECTOR *b);

/* Returns 1. Only when the low 24 bits of the word at +0x35C are nonzero and its mask 0x38000000
 * is set: when f6E <= 0 it clears mask 0x04 and sets mask 0x08 of sub.flags and takes step from
 * byte +9 of the D_80098844[f02] descriptor; when mask 0x08 of sub.flags is then set it adds
 * step to f352 and, if mask 0x20000000 of the +0x35C word is set, the new f352 (as s16) reaches
 * that byte, or pos.y differs from func_80048E6C(rec), it sets f09 = 0xA or 0xB and f56 from
 * func_80031198 toward the point at tail +0x1C (picked by mask 0x01 of the halfword at tail
 * +0x22) and clears tail fA; otherwise f09 = 9. Either way it then clears the halfword at +0x0A;
 * and f15E = 0x7FFF whenever the outer test passed. */
s32 func_80107978(StgRec *arg0) {
    SVECTOR sp10 = D_80100244;
    u32 flags = *(u32 *)((u8 *)arg0 + 0x35C); /* PS1-layout: a word over f35C and f35E */
    u32 step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    u8 *s2 = (u8 *)arg0 + 0x348; /* PS1-layout: the tail group, which the compiler reaches through a register */
    u16 n;
    s32 a;
    s16 m; /* narrow copy of the bearing, kept for the match (a separate register) */

    if (step != 0) {
        if (flags & 0x38000000) {
            if (arg0->f6E <= 0) {
                arg0->sub.flags = (arg0->sub.flags & 0xFFFB) | 8;
                step = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9];
            }
            if (arg0->sub.flags & 8) {
                n = arg0->f352 + step;
                arg0->f352 = n;
                if ((*(u32 *)((u8 *)arg0 + 0x35C) & 0x20000000) /* PS1-layout */
                    || (s16)n >= (s32)PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9]
                    || arg0->pos.y != func_80048E6C((u8 *)arg0)) {
                    if (*(u16 *)(s2 + 0x22) & 1) { /* PS1-layout */
                        a = func_80031198((SVECTOR *)&arg0->pos, (SVECTOR *)(s2 + 0x1C)); /* PS1-layout */
                        m = a;
                        if ((((arg0->f56 - (s16)a) + 0x400) & 0xFFF) < 0x800) {
                            arg0->f09 = 0xB;
                            arg0->f56 = m;
                        } else {
                            arg0->f09 = 0xA;
                            arg0->f56 = (a + 0x800) & 0xFFF;
                        }
                    } else {
                        a = func_80031198(&sp10, (SVECTOR *)(s2 + 0x1C)); /* PS1-layout */
                        m = a;
                        if (((((s16)a - arg0->f56) + 0x400) & 0xFFF) < 0x800) {
                            arg0->f09 = 0xA;
                            arg0->f56 = m;
                        } else {
                            arg0->f09 = 0xB;
                            arg0->f56 = (a + 0x800) & 0xFFF;
                        }
                    }
                    ((StgSubTail *)s2)->fA = 0; /* PS1-layout */
                } else {
                    arg0->f09 = 9;
                }
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
            }
            arg0->f15E = 0x7FFF;
        }
    }
    return 1;
}

extern u32 D_80116E28[];

/* Runs the state handler of a stage record: calls the function that the table D_80116E28 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80107B84(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80116E28[obj->f08])(obj);
}

extern u8 D_80116E1C[];
void Stg_near_actor_step(StgRec *);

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

/* Set-up of a "near actor", a stage object that is stepped, drawn and tested for collision only while the player is near (every stage overlay with such
 * objects carries a copy of this function and of Stg_near_actor_step; identical asm: tools/families.py). Sets bit 1 of the flag byte f00 and registers the record
 * with func_8002F9C4 (passing the address of f03 when f03 is non-zero, else 0; what that does is not read). The kind f02 picks two 16-bit size words: f158 holds
 * the pair and f15C the second one (kind 0x26: 0x1D7; 0x24, 0x30, 0x42, 0x53, 0x5C, 0x44: 0x21A; 0x5E: 0x1C0 and 0x180; any other kind: 0x200). Sets the tint
 * f15E to 0x4210. Fills the block at 0x348 (StgSub348): flags = 2, f8 = 0, the half-width f368 of the near box (0x2710 when bit 4 of f0D is set, else 0x1388), a
 * copy of the position and the heading f56. Then points f10 at a stage-local table, clears f54, f58, f44, f48, f6E, fB0, fB2 and f78, sets f08 = 1 (the state
 * of the table whose handler is Stg_near_actor_step), state = 0, f0B = 0 and f09 = f0D & 7 (the mode), starts animation 0 (func_800322A8) and runs
 * Stg_near_actor_step once. Argument: the actor record. Returns nothing. */
void Stg_near_actor_init(StgRec *actor) {
    StgSub348 *sub = (StgSub348 *)((u8 *)actor + 0x348); /* PS1-layout */
    u32 size_b;
    u32 kind;

    actor->f00 |= 2;
    if (actor->f03 != 0) {
        func_8002F9C4((u8 *)actor, &actor->f03);
    } else {
        func_8002F9C4((u8 *)actor, 0);
    }
    kind = actor->f02;
    if (kind == 0x26) {
        actor->f158 = 0x1D701D7;
        size_b = 0x1D7;
    } else if (kind == 0x24 || kind == 0x30 || kind == 0x42 || kind == 0x53 || kind == 0x5C || kind == 0x44) {
        actor->f158 = 0x21A021A;
        size_b = 0x21A;
    } else if (kind == 0x5E) {
        actor->f158 = 0x20001C0;
        size_b = 0x180;
    } else {
        actor->f158 = 0x2000200;
        size_b = 0x200;
    }
    *(u32 *)((u8 *)actor + 0x15C) = size_b; /* PS1-layout */
    actor->f15E = 0x4210;
    sub->flags = 2;
    sub->f8 = 0;
    /* f0D read twice: caching it in a local gives 16 differing lines (448 -> 444 B) (formlint) */
    if (actor->f0D & 0x10) {
        sub->f20 = 0x2710;
    } else {
        sub->f20 = 0x1388;
    }
    sub->pos = actor->pos;
    sub->fA = actor->f56;
    actor->f10 = PS1_A(D_80116E1C);
    actor->f54 = 0;
    actor->f58 = 0;
    actor->f44 = 0;
    actor->f48 = 0;
    actor->f6E = 0;
    actor->fB0 = 0;
    actor->fB2 = 0;
    actor->f78 = 0;
    actor->f08 = 1;
    actor->state = 0;
    actor->f0B = 0;
    actor->f09 = actor->f0D & 7;
    func_800322A8((u8 *)actor, 0, 0);
    Stg_near_actor_step(actor);
}

extern u32 D_801168CC[];
extern u32 D_80116E34[];
u8 func_8010A4EC(StgRec *, s32, s32);
void func_8010A344(StgRec *);
s32 func_80048E6C(u8 *);
typedef struct {
    u8 b[8];
} Bytes8;
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);

/* An actor's per-frame step while the player is near (state 1 of the state table; Stg_near_actor_init runs it once at the end of its set-up): only when the player
 * is inside the box of half-width f368 around the actor (func_8010A4EC with no look-ahead) it keeps last frame's animation number (fAD = fAC), copies the position,
 * the fixed-point position and the rotation to their second copies, resets the tint f15E to 0x4210, calls func_8010A344 when the sub-record's flag 2 is set, runs the
 * mode handler D_80116E34[f09], puts the height f16/f20 on the ground (func_80048E6C) unless bit 0x20 of f0D is set, starts the new animation (func_800322A8) when fAC
 * changed or else steps the current one (func_80032488), draws with the three words of the row D_801168CC[f02] (func_8002C8CC) when flag 2 of byte f00 is set, and
 * queues the collision test (func_80051B68) with kind 1, or 3 when the sub-record's flag 2 is clear. Argument: the actor record. The same function in every stage
 * overlay that has near actors (identical asm: tools/families.py); the two calls with the two kinds stay two calls, a single call with a ternary or a variable
 * for the kind changes 5 lines and the size (440 B vs 444 B). */
void Stg_near_actor_step(StgRec *actor) {
    StgMove *move;
    StgSub *sub;
    u32 *shape;

    shape = D_801168CC + actor->f02 * 3;
    sub = &actor->sub;
    if (func_8010A4EC(actor, 0, actor->f368)) {
        move = (StgMove *)actor;
        actor->fAD = ((u8 *)actor)[0xAC]; /* PS1-layout */
        *(Bytes8 *)&move->pos2 = *(Bytes8 *)&move->pos;
        move->fix2 = move->fix;
        *(Bytes8 *)&move->rot2 = *(Bytes8 *)&move->rot;
        actor->f15E = 0x4210;
        if (sub->flags & 2) {
            func_8010A344(actor);
        }
        PS1_FN(StgFn, D_80116E34[actor->f09])(actor);
        if (!(actor->f0D & 0x20)) {
            actor->pos.y = func_80048E6C((u8 *)actor);
            actor->f20 = (u32)actor->pos.y << 16;
        }
        if (actor->fAD != ((u8 *)actor)[0xAC]) { /* PS1-layout */
            func_800322A8((u8 *)actor, ((u8 *)actor)[0xAC], 0); /* PS1-layout */
        } else {
            func_80032488(actor);
        }
        if (actor->f00 & 2) {
            func_8002C8CC((u8 *)actor, shape[0], shape[1], shape[2]);
        }
        if (sub->flags & 2) {
            func_80051B68((u8 *)actor, 1, -1, 0);
        } else {
            func_80051B68((u8 *)actor, 3, -1, 0);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80107F3C(StgRec *rec) {
    func_80031824((u8 *)rec);
}

extern u32 D_80116E58[];

/* Runs the state handler of a stage record: calls the function that the table D_80116E58 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80107F5C(StgRec *obj) {
    PS1_FN(StgFn, D_80116E58[obj->state])(obj);
}

extern u8 D_80116E68[][16];
s32 func_8010A44C(s32);
/* Sets fAC = func_8010A44C(f02), f350 = D_80116E68[f0E & 3][rand() & 0xF] and increments state. */
void func_80107F98(StgRec *arg0) {
    u8 *row = D_80116E68[arg0->f0E & 3];

    arg0->fAC = func_8010A44C(arg0->f02);
    arg0->f350 = row[rand() & 0xF];
    arg0->state++;
}

s32 func_8010A3AC(s32);

/* Counts f350 down; when it reaches 0 sets f350 = 0x78 if f02 == 0x49, else 1, sets fAC =
 * func_8010A3AC(f02) and increments state. */
void func_80108008(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->f350 = 0x78;
        } else {
            arg0->f350 = 1;
        }
        arg0->fAC = func_8010A3AC(arg0->f02);
        arg0->state++;
    }
}

/* When f350 is 0 or counts down to 0, and fA7 is negative: if f02 == 0x49 sets fAC = 9 and
 * increments state, else sets state = 0. */
void func_8010807C(StgRec *arg0) {
    if (arg0->f350 == 0 || --arg0->f350 == 0) {
        if (arg0->fA7 < 0) {
            if (arg0->f02 == 0x49) {
                arg0->fAC = 9;
                arg0->state++;
            } else {
                arg0->state = 0;
            }
        }
    }
}

/* Sets state = 0 when fA7 is negative. */
void func_801080E4(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 0;
    }
}

extern u32 D_80116EA8[];

/* Runs the state handler of a stage record: calls the function that the table D_80116EA8 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80108100(StgRec *obj) {
    PS1_FN(StgFn, D_80116EA8[obj->state])(obj);
}

s16 func_8010A49C(StgRec *, s32);

/* Sets f35C = 0, f35E = f366 = f0E * 8, f44 = func_8010A49C(rec, 1), f46 = f48 = 0 and
 * increments state. */
void func_8010813C(StgRec *arg0) {
    arg0->f35C = 0;
    arg0->f35E = arg0->f366 = arg0->f0E * 8;
    arg0->f44 = func_8010A49C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->state++;
}

extern u8 D_80116F14[][16];
extern u8 D_80116ED4[];
s32 func_8010A45C(u8);
extern u8 D_80116F34[];
/* Picks s = D_80116ED4[(f0D & 0x30) + (rand() & 0xF)]. Case 0 sets fAC = func_8010A45C(f02) and
 * f44 = func_8010A49C(rec, 1) (row D_80116F14[0]); case 1 sets fAC = func_8010A44C(f02) (row
 * D_80116F14[1]); otherwise, when tail f16 equals (s16) tail f1E, s = 0xFF; else sets fAC =
 * func_8010A45C(f02), f64 from tail fA (plus 0x800, mod 0x1000, when tail f14 is 0) and row
 * D_80116F34. Then always sets tail f8 = row[rand() & 0xF] and, unless s is 0xFF, adds s + 1 to
 * state. */
void func_80108194(StgRec *arg0) {
    StgSubTail *t;
    u8 *row = D_80116F14[0];
    u8 *idx = D_80116ED4 + ((u8)arg0->f0D & 0x30);
    u8 s;

    s = idx[rand() & 0xF];
    t = (StgSubTail *)&arg0->sub;
    switch (s) {
    case 0:
        arg0->fAC = func_8010A45C(arg0->f02);
        arg0->f44 = func_8010A49C(arg0, 1);
        break;
    case 1:
        arg0->fAC = func_8010A44C(arg0->f02);
        row = D_80116F14[1];
        break;
    default:
        if (t->f16 == (s16)t->f1E) {
            s = 0xFF;
            break;
        }
        arg0->fAC = func_8010A45C(arg0->f02);
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        row = D_80116F34;
        break;
    }
    t->f8 = row[rand() & 0xF];
    if (s != 0xFF) {
        s32 st = arg0->state + 1;

        arg0->state = s + st;
    }
}

u8 func_8010A4EC(StgRec *, s32, s32);
/* Calls func_8002FEA4(rec, f44, 0, 0). Counts f35E down; at 0 sets f64 to the low nibble of f0F
 * (f35C nonzero) or the high nibble, shifted left 8, and state = 5. Else counts f350 down; at 0
 * sets state = 1. Else when func_8010A4EC(rec, 0x40, 0x64) is nonzero sets fAC =
 * func_8010A44C(f02), f350 = 0x3C and state = 9. */
void func_801082F8(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (--arg0->f35E == 0) {
        arg0->f64 = ((arg0->f35C != 0) ? ((u8)arg0->f0F & 0xF) : ((u8)arg0->f0F >> 4)) << 8;
        arg0->state = 5;
    } else if (--arg0->f350 == 0) {
        arg0->state = 1;
    } else if (func_8010A4EC(arg0, 0x40, 0x64) != 0) {
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->f350 = 0x3C;
        arg0->state = 9;
    }
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_801083DC(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

s32 func_80031D5C(s32, s32, s32);

/* Turns f56 by delta = func_80031D5C(f64, f56, 0x40) (mod 0x1000); when delta is 0 also sets
 * state = 1, f35C = 1 - f35C and f35E = f366 - f35E. */
void func_80108404(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = 1;
        arg0->f35C = 1 - arg0->f35C;
        arg0->f35E = arg0->f366 - arg0->f35E;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

/* Turns f56 by delta = func_80031D5C(f64, f56, 0x40) (mod 0x1000); when delta is 0 also sets
 * f350 = 0x14, fAC = func_8010A44C(f02) and increments state. */
void func_80108480(StgRec *arg0) {
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    if (delta == 0) {
        arg0->f350 = 0x14;
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->state++;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

s32 func_8010A3AC(s32);

/* Counts f350 down; at 0 sets fAC = func_8010A3AC(f02), f350 = 0x46 and increments state. */
void func_801084FC(StgRec *arg0) {
    arg0->f350--;
    if (arg0->f350 == 0) {
        arg0->fAC = func_8010A3AC(arg0->f02);
        arg0->f350 = 0x46;
        arg0->state++;
    }
}

s32 func_8010A45C(u8);
/* When fA7 is negative and f02 != 0x49 sets fAC = func_8010A44C(f02). Counts tail f8 down; at 0:
 * if f02 == 0x49 sets fAC = 9 and state = 10, else fAC = func_8010A45C(f02) and increments
 * state; then in both cases f64 = tail fA (plus 0x800, mod 0x1000, when tail f14 is 0) and tail
 * f16 = tail f1E. */
void func_80108560(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)&arg0->sub;

    if (arg0->fA7 < 0 && arg0->f02 != 0x49) {
        arg0->fAC = func_8010A44C(arg0->f02);
    }
    if (--t->f8 == 0) {
        if (arg0->f02 == 0x49) {
            arg0->fAC = 9;
            arg0->state = 10;
        } else {
            arg0->fAC = func_8010A45C(arg0->f02);
            arg0->state++;
        }
        arg0->f64 = (t->f14 != 0) ? t->fA : (t->fA + 0x800) & 0xFFF;
        t->f16 = t->f1E;
    }
}

/* Turns f56 by delta = func_80031D5C(f64, f56, 0x40) (mod 0x1000). When delta is 0: state = 1;
 * when f35C is nonzero, copies f354 to pos, sets fix from pos << 16 and f56 = f352; then f35C =
 * 1 - f35C. */
void func_80108648(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    s16 delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);

    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
    if (delta == 0) {
        arg0->state = 1;
        if (arg0->f35C != 0) {
            arg0->pos = arg0->f354;
            m->fix.x = (s32)((u32)m->pos.x << 16);
            m->fix.y = (s32)((u32)m->pos.y << 16);
            m->fix.z = (s32)((u32)m->pos.z << 16);
            arg0->f56 = arg0->f352;
        }
        arg0->f35C = 1 - arg0->f35C;
    }
}

u8 func_8010A4EC(StgRec *, s32, s32);
s32 func_8010A45C(u8);
/* Counts f350 down; at 0: when func_8010A4EC(rec, 0x40, 0x64) is nonzero, either sets f350 =
 * 0x3C (f35E >= f366 - 5) or sets fAC = func_8010A45C(f02), state = 4 and f64 = (f56 + 0x800) &
 * 0xFFF; when it is zero sets state = 1. */
void func_80108704(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010A4EC(arg0, 0x40, 0x64)) {
            if (arg0->f35E >= arg0->f366 - 5) {
                arg0->f350 = 0x3C;
            } else {
                arg0->fAC = func_8010A45C(arg0->f02);
                arg0->state = 4;
                arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
            }
        } else {
            arg0->state = 1;
        }
    }
}

s32 func_8010A45C(u8);

/* When fA7 is negative sets state = 8 and fAC = func_8010A45C(f02). */
void func_801087A8(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->state = 8;
        arg0->fAC = func_8010A45C(arg0->f02);
    }
}

extern u32 D_80116F44[];

/* Runs the state handler of a stage record: calls the function that the table D_80116F44 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_801087EC(StgRec *obj) {
    PS1_FN(StgFn, D_80116F44[obj->state])(obj);
}

/* Sets f35C, f35E, f362, f46 and f48 to 0, f366 = f360 = f0E << 3 and increments state. */
void func_80108828(StgRec *arg0) {
    u8 state = arg0->state;
    u8 e = arg0->f0E;
    s16 v;
    arg0->f35C = 0;
    arg0->f35E = 0;
    arg0->f362 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    state++;
    v = e << 3;
    arg0->f366 = v;
    arg0->f360 = v;
    arg0->state = state;
}

extern u8 D_80116F70[][16];
extern u8 D_80116F60[];
/* Random pick: sel = D_80116F60[rand() & 0xF]. Case 0 advances the state by 1 (2 when f35E is not 0), sets f44 from func_8010A49C and fAC
 * (2, or func_8010A45C(f02) when bit 3 of f0D is clear) and uses row 0 of D_80116F70; case 1 sets fAC from func_8010A44C(f02), uses row 1
 * and advances the state by 3; case 2 sets fAC from func_8010A45C(f02), f364 = (f56 + 0x800) & 0xFFF, uses row 2 and advances the state by
 * 4 (any other sel leaves row 0 and the state). Then it stores row[rand() & 0xF] in f8 of the tail at record +0x348. */
#ifdef NON_MATCHING
/* FUNCTIONAL: assembly-derived state and call checks cover the PC body. */
void func_8010885C(StgRec *rec) {
    u8 *row = D_80116F70[0];
    u8 sel = D_80116F60[rand() & 0xF];

    switch (sel) {
    case 0:
        if (rec->f35E == 0) {
            rec->state++;
        } else {
            rec->state += 2;
        }
        if ((u8)rec->f0D & 8) {
            rec->f44 = func_8010A49C(rec, 2);
            rec->fAC = 2;
        } else {
            rec->f44 = func_8010A49C(rec, 1);
            rec->fAC = func_8010A45C(rec->f02);
        }
        row = D_80116F70[0];
        break;
    case 1:
        rec->fAC = func_8010A44C(rec->f02);
        row = D_80116F70[1];
        rec->state += 3;
        break;
    case 2:
        rec->fAC = func_8010A45C(rec->f02);
        row = D_80116F70[2];
        rec->f364 = (rec->f56 + 0x800) & 0xFFF;
        rec->state += 4;
        break;
    }
    rec->f350 = row[rand() & 0xF];
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_801048E0", func_8010885C);
#endif

/* Per frame: when f362 is 0 and f35C is 0 and f360 == f366, loads f56 from f352 and pos from
 * f354; when f362 is nonzero, tail f14 is 0 and tail f18 is 1, loads f56 = (tail fA + 0x800) &
 * 0xFFF and pos from tail +0xC; either load then sets f1C/f20/f24 to the position << 16. Then
 * calls func_8002FEA4(rec, f44, 0, 0) and counts tail f18 down; at 0 sets f64 = (f56 + 0x800) &
 * 0xFFF, tail f16 = 1 - tail f16 and state = 1; else counts tail f8 down, at 0 state = 1,
 * otherwise when func_8010A4EC(rec, 0x40, 0x64) is nonzero sets fAC = func_8010A44C(f02), tail
 * f8 = 0x3C and state = 6. */
void func_801089C8(StgRec *arg0) {
    StgSubTail *tail;

    tail = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (arg0->f362 == 0) {
        if ((arg0->f35C == 0) && (arg0->f360 == arg0->f366)) {
            arg0->f56 = arg0->f352;
            arg0->pos = arg0->f354;
            goto snap;
        }
        /* codegen: the original reloads f362 through the tail pointer (+0x1A, same halfword as arg0->f362, so this is always true here); arg0->f362 compiles
         * differently, and StgSubTail has no f1A field */
        if (*(s16 *)((u8 *)tail + 0x1A) == 0) { /* PS1-layout */
            goto step;
        }
    }
    if (tail->f14 == 0) {
        if (tail->f18 == 1) {
            arg0->f56 = (tail->fA + 0x800) & 0xFFF;
            arg0->pos = *(StgPos *)((u8 *)tail + 0xC); /* PS1-layout */
snap:
            arg0->f1C = (s32)((u32)(s32)arg0->pos.x << 16);
            arg0->f20 = (u32)(s32)arg0->pos.y << 16; /* the position's y, between x and z */
            arg0->f24 = (u32)(s32)arg0->pos.z << 16;
        }
    }
step:
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    tail->f18--;
    if (tail->f18 == 0) {
        arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
        tail->f16 = 1 - tail->f16;
        arg0->state = 1;
    } else {
        tail->f8--;
        if (tail->f8 == 0) {
            arg0->state = 1;
        } else if (func_8010A4EC(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010A44C(arg0->f02);
            tail->f8 = 0x3C;
            arg0->state = 6;
        }
    }
}

/* Stg_turn_step: heading step of a stage record, a mode handler the overlay's handler table calls with the record (obj). turn is the shortest signed turn
 * func_80031D5C returns for the record's f64, its heading f56 and the byte f0F; it is made non-negative when f362 is 0 and non-positive otherwise. A zero
 * turn flips two flags of the tail block at +0x348 (f14 and f16 each become 1 - f), copies the tail's f1E to f18 and sets state 1; otherwise a countdown in
 * the tail (f8) ends in state 1, or, when func_8010A4EC(obj, 0x40, 0x64) reports a hit, the countdown is reloaded with 0x3C, fAC gets func_8010A44C(f02),
 * state 6 is set and the function returns. In the other cases the heading f56 advances by turn (mod 0x1000) and func_8002FEA4 is called with the record, f44,
 * 0 and 0. What the tail flags and the countdown stand for is not known. */
void Stg_turn_step(StgRec *obj) {
    StgSubTail *tail;
    s32 turn;

    turn = func_80031D5C(obj->f64, obj->f56, (s8)obj->f0F);
    tail = (StgSubTail *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record from +0x348 */
    if (obj->f362 == 0 ? (s16)turn < 0 : (s16)turn > 0) { /* codegen: one combined condition and one negation reproduce the original branch layout; two nested ifs do not */
        turn = -turn;
    }
    if ((s16)turn == 0) {
        tail->f14 = 1 - tail->f14;
        tail->f18 = tail->f1E;
        tail->f16 = 1 - tail->f16;
        obj->state = 1;
    } else if (--tail->f8 == 0) {
        obj->state = 1;
    } else if (func_8010A4EC(obj, 0x40, 0x64) & 0xFF) {
        obj->fAC = func_8010A44C(obj->f02);
        tail->f8 = 0x3C;
        obj->state = 6;
        return;
    }
    obj->f56 = (obj->f56 + (s16)turn) & 0xFFF;
    func_8002FEA4((u8 *)obj, obj->f44, 0, 0);
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_80108CCC(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* Turns f56 by delta = func_80031D5C(f364, f56, f350) (mod 0x1000). When delta is 0: toggles
 * f35C when f35E is nonzero, sets state = 1, f362 = 1 - f362 and f360 = f366 - f360 + 1. */
void func_80108CF4(StgRec *arg0) {
    s32 delta = func_80031D5C(arg0->f364, arg0->f56, arg0->f350);

    if ((s16)delta == 0) {
        if (arg0->f35E != 0) {
            arg0->f35C = 1 - arg0->f35C;
        }
        arg0->state = 1;
        arg0->f362 = 1 - arg0->f362;
        arg0->f360 = arg0->f366 - arg0->f360 + 1;
    }
    arg0->f56 = (arg0->f56 + (s16)delta) & 0xFFF;
}

u8 func_8010A4EC(StgRec *, s32, s32);
/* Counts f350 down; at 0: when func_8010A4EC(rec, 0x40, 0x64) is nonzero sets fAC =
 * func_8010A45C(f02), f350 = 0x64, state = 5 and f364 = (f56 + 0x800) & 0xFFF; otherwise sets
 * state = 1. */
void func_80108D9C(StgRec *arg0) {
    if (--arg0->f350 == 0) {
        if (func_8010A4EC(arg0, 0x40, 0x64)) {
            arg0->fAC = func_8010A45C(arg0->f02);
            arg0->f350 = 0x64;
            arg0->state = 5;
            arg0->f364 = (arg0->f56 + 0x800) & 0xFFF;
        } else {
            arg0->state = 1;
        }
    }
}

extern u32 D_80116FA0[];

/* Runs the state handler of a stage record: calls the function that the table D_80116FA0 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80108E28(StgRec *obj) {
    PS1_FN(StgFn, D_80116FA0[obj->state])(obj);
}

/* Sets f44 = func_8010A49C(rec, 1), f46 = f48 = 0, f35C = f0E * 0x10, f35E = f0F * 0x10 and
 * increments state. */
void func_80108E64(StgRec *arg0) {
    arg0->f44 = func_8010A49C(arg0, 1);
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f35C = arg0->f0E * 0x10;
    arg0->f35E = arg0->f0F * 0x10;
    arg0->state++;
}

extern u8 D_80116FBC[], D_80116FCC[], D_80116FDC[], D_80116FEC[], D_80116FFC[];

/* The tail at 0x348 of the record as func_80108EC0 sees it (PS1-layout: offsets from 0x348 in the comments): the home position at +0xC (StgRec f354) and the
 * box half-sizes at +0x14 / +0x16 (f35C / f35E) read unsigned around it, the countdown at +8 (f350) and the flag at +0x1E (f366). */
typedef struct {
    u8 pad0[0x8];
    s16 f8;         /* 0x08 (StgRec f350) */
    u8 padA[0x2];
    StgPos pos;     /* 0x0C (StgRec f354) */
    u16 f14;        /* 0x14 (StgRec f35C) */
    u16 f16;        /* 0x16 (StgRec f35E) */
    u8 pad18[0x6];
    u16 f1E;        /* 0x1E (StgRec f366) */
} StgSubBox;
PS1_LAYOUT(StgSubBox, 0x20);

/* An actor's idle-choice step: a random entry of a per-kind table (kind 0x2A has its own tables) picks the next action: 0 sets the walk-or-wait animation (+0xAC) and the turn
 * target +0x44 (kind-dependent: it waits when the flag +0x0D & 8 or a second table entry says so), 1 sets another animation, 2 is accepted only while the record is inside its box
 * (centre taken from the position group at +0x354, full dimensions +0x35C/+0x35E, half of each used as the offset: both wrapped distances must be under the dimension; +0xAC = 2;
 * outside, the action becomes 0xFF), anything else turns to a random heading (+0x64) and sets +0x366; the pause +0x350 is a table entry and the state byte
 * +0x0A advances by the action + 1 (not when the box test failed). The tables' contents are not read.
 * MATCHING since m7-stagerule1 (F18): the C of st12 func_80102E44 (identical asm). */
void func_80108EC0(StgRec *enemy) {
    StgSubBox *box = (StgSubBox *)((u8 *)enemy + 0x348); /* PS1-layout */
    u8 *row; /* the action table for this kind of enemy */
    u8 *away; /* the table that decides whether a walk goes away from the player */
    u8 *wait; /* the table the countdown f350 is drawn from */
    s32 hx;
    s32 hz;
    u16 dx; /* u16: the box test is unsigned on the halfword (andi at the compare); widening dx changes 32 lines (552 -> 548 B), dz 22 */
    u16 dz;
    u8 action;   /* u8: the row byte is kept narrow (andi 0xFF at the 0xFF test); widening it changes 33 lines (552 -> 548 B) */

    if (enemy->f02 == 0x2A) {
        row = D_80116FCC;
        away = D_80116FEC;
        wait = D_80116FFC; /* set in each arm: cc1 cross-jumps the two loads to the join, before rand() (one assignment after the if is scheduled after the call) */
    } else {
        row = D_80116FBC;
        away = D_80116FDC;
        wait = D_80116FFC;
    }
    action = row[rand() & 0xF];
    switch (action) {
    case 0:
        if ((enemy->f0D & 8) || away[rand() & 0xF] != 0) {
            enemy->fAC = 2;
            enemy->f44 = func_8010A49C(enemy, 2);
        } else {
            enemy->fAC = func_8010A45C(enemy->f02);
            enemy->f44 = func_8010A49C(enemy, 1);
        }
        break;
    case 1:
        enemy->fAC = func_8010A44C(enemy->f02);
        break;
    case 2:
        hx = box->f14;
        hz = box->f16;
        dx = enemy->pos.x - box->pos.x + ((s16)hx >> 1); /* (s16) kept on hx: without it 19 differing lines */
        dz = enemy->pos.z - box->pos.z + ((s16)hz >> 1); /* (s16) kept on hz: without it 18 differing lines */
        if (dx < (s16)hx && dz < (s16)hz) { /* (s16) kept on hx and hz: without either 29 or 25 differing lines, 552 -> 548 B */
            enemy->f44 = func_8010A49C(enemy, 1);
            enemy->fAC = 2;
        } else {
            action = 0xFF;
        }
        break;
    default:
        enemy->f64 = rand() & 0xFFF;
        enemy->fAC = func_8010A45C(enemy->f02);
        box->f1E = 1;
        break;
    }
    box->f8 = wait[rand() & 0xF];
    if (action != 0xFF) {
        s32 next = enemy->state + 1;

        enemy->state = action + next;
    }
}

/* When func_8010A4EC(rec, 0x40, 0x64) (low byte) is nonzero: if f02 == 0x2A saves state in f360
 * and fAC in f362 and sets state = 6, else sets state = 1; returns either way. Otherwise calls
 * func_8002FEA4(rec, f44, 0, 0), clamps pos.x to f354.x +/- the halfword f35C and pos.z to the
 * halfword at +0x358 +/- the halfword f35E; on any clamp sets state = 5, an f64 target (0x1000 -
 * f56 for x; (0x800 - f56) & 0xFFF for z), f366 = 2 (x) or f1E = 2 (z) and adds 0xA to f350.
 * Then syncs f1C/f20/f24 to pos << 16 and counts f350 down; at 0 sets state = 1. */
void func_801090E8(StgRec *arg0) {
    StgSubTail *t = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    /* matching form: separate narrow locals per axis, and the clamp arm written twice (cc1 would otherwise share it and change the registers) */
    s16 lo;
    s16 half;
    s16 cur;
    s16 lo2;
    s16 half2;
    s16 cur2;

    if (func_8010A4EC(arg0, 0x40, 0x64) & 0xFF) {
        if (arg0->f02 == 0x2A) {
            u8 old = arg0->state;

            arg0->state = 6;
            arg0->f360 = old;
            arg0->f362 = (u8)arg0->fAC;
            return;
        }
        arg0->state = 1;
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    lo = arg0->f354.x;
    half = arg0->f35C;
    cur = arg0->pos.x;
    if ((lo + half) < cur) {
        arg0->pos.x = lo + half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    } else if (cur < (lo - half)) {
        arg0->pos.x = lo - half;
        arg0->state = 5;
        arg0->f366 = 2;
        arg0->f64 = 0x1000 - arg0->f56;
        arg0->f350 = arg0->f350 + 0xA;
    }
    lo2 = *(s16 *)((u8 *)t + 0x10); /* PS1-layout: halfword at 0x358 */
    half2 = t->f16;
    cur2 = arg0->pos.z;
    if ((lo2 + half2) < cur2) {
        arg0->pos.z = lo2 + half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    } else if (cur2 < (lo2 - half2)) {
        arg0->pos.z = lo2 - half2;
        arg0->state = 5;
        arg0->f64 = (0x800 - arg0->f56) & 0xFFF;
        t->f1E = 2;
        t->f8 = t->f8 + 0xA;
    }
    arg0->f1C = (s32)((u32)(s32)arg0->pos.x << 16);
    arg0->f20 = (u32)(s32)arg0->pos.y << 16;
    arg0->f24 = (u32)(s32)arg0->pos.z << 16;
    if (--t->f8 == 0) {
        arg0->state = 1;
    }
}

/* Countdown step: decrements the halfword at offset 0x350 of a stage record and, when it reaches zero, sets the record's state byte (offset 0x0A) to 1. */
void func_80109288(StgRec *hdr) {
    u8 *obj = (u8 *)hdr;
    /* PS1-layout: halfword countdown at +0x350, flag byte at +0xA of an unidentified record */
    if (--*(s16 *)(obj + 0x350) == 0) {
        obj[0xA] = 1; /* PS1-layout */
    }
}

/* When func_8010A4EC(rec, 0x40, 0x64) is nonzero: f360 = state, f362 = fAC, state = 6, fAC =
 * func_8010A44C(f02). Otherwise counts f350 down (at 0 sets state = 1), calls func_8002FEA4(rec,
 * f44, 0, 0) and adds 0x80 to f56 (mod 0x1000). */
void func_801092B0(StgRec *arg0) {
    if (func_8010A4EC(arg0, 0x40, 0x64)) {
        arg0->f360 = arg0->state;
        arg0->f362 = (u8)arg0->fAC;
        arg0->state = 6;
        arg0->fAC = func_8010A44C(arg0->f02);
    } else {
        if (--arg0->f350 == 0) {
            arg0->state = 1;
        }
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f56 = (arg0->f56 + 0x80) & 0xFFF;
    }
}

s32 func_80031D5C(s32, s32, s32);

/* Turns f56 by delta = func_80031D5C(f64, f56, 0x40) (mod 0x1000); when delta is 0 also sets
 * state = f366. */
void func_80109358(StgRec *arg0) {
    s16 delta;

    delta = func_80031D5C(arg0->f64, arg0->f56, 0x40);
    if (delta == 0) {
        arg0->state = arg0->f366;
    }
    arg0->f56 = (arg0->f56 + delta) & 0xFFF;
}

/* Sets f64 = (f56 + 0x800) & 0xFFF, fAC = func_8010A45C(f02), f366 = 1 and state = 5. */
void func_801093BC(StgRec *arg0) {
    arg0->f64 = (arg0->f56 + 0x800) & 0xFFF;
    arg0->fAC = func_8010A45C(arg0->f02);
    arg0->f366 = 1;
    arg0->state = 5;
}

extern u32 D_8011700C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011700C holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_8010940C(StgRec *obj) {
    PS1_FN(StgFn, D_8011700C[obj->sub.cnt])(obj);
}

void func_80063BC8(s32, s32, s32, s32);
/*
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (an entry of an overlay's handler table; which object it drives is not read). Every stage overlay that has
 * the routine carries two identical copies, differing only in the stage-local animation helper they call.
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void func_80109448(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->fAC;
    obj->fAC = func_8010A44C(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

extern s8 D_800987B0[];
/*
 * Sub-state 1 of a stage object's "turn to face the player" routine (see the sub-state 0 handler before it; two identical
 * copies per stage overlay). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void func_80109534(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->fAC = func_8010A3AC(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->fAC = func_8010A44C(obj->f02);
    }
}

extern s8 D_800987B0[];
/* Turns f56 toward the vector at D_800B51C4 with func_80031BEC(pos, ..., f56, sub.f6) (mod
 * 0x1000). When fA7 is negative sets fAC = func_8010A44C(f02) and decrements sub.cnt. When
 * D_800987B0[0] is 0 sets sub.cnt = 3, clears mask 0x04 of sub.flags and sets fAC =
 * func_8010A44C(f02). */
void func_80109608(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->sub.cnt--;
    }
    if (D_800987B0[0] == 0) {
        arg0->sub.cnt = 3;
        arg0->sub.flags &= 0xFFFB;
        arg0->fAC = func_8010A44C(arg0->f02);
    }
}

/* Returns a u8 flag from sub.f2 and state: for sub.f2 == 1, 1 when state is 4, 5 or 8; for
 * sub.f2 == 3, 1 when state is 4 or 5; otherwise 0. */
u8 func_801096AC(StgRec *arg0) {
    s32 s;

    switch (arg0->sub.f2) {
    case 1:
        s = arg0->state;
        if (s >= 4) {
            if (s < 6) {
                return 1;
            }
            if (s == 8) {
                return 1;
            }
        }
        return 0;
    case 3:
        s = arg0->state;
        if (s < 6) {
            if (s < 4) {
                return 0;
            }
            return 1;
        }
        return 0;
    default:
        return 0;
    }
    s = 0; /* dead code: the original has 8 more bytes after the switch */
    do {
    } while (s);
}

u8 func_801096AC(StgRec *);
/*
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (two identical copies per stage
 * overlay): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void func_80109730(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || func_801096AC(obj)) {
        obj->fAC = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 D_8011701C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011701C holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_801097F4(StgRec *obj) {
    PS1_FN(StgFn, D_8011701C[obj->sub.cnt])(obj);
}

/*
 * Sub-state 0 of a stage object's "turn to face the player" routine: a handler picked by the object's sub-state counter
 * obj->sub.cnt (an entry of an overlay's handler table; which object it drives is not read). Every stage overlay that has
 * the routine carries two identical copies, differing only in the stage-local animation helper they call.
 *   - steps sub.cnt on, keeps the current heading f56 in sub.f4 and the animation byte fAC in sub.f2 (the last state puts
 *     the animation back);
 *   - sets fAC to the animation the stage helper picks for the object's kind (f02);
 *   - sets the turn limit sub.f6 to an eighth of the absolute angle from the heading to the player's position
 *     (func_80031BEC with the limit 0x800, so the angle comes back unlimited);
 *   - calls func_80063BC8 with the object's position, 0, 0 and its byte f0C (what that starts is not read).
 * Reads D_800B51C4 (the player's position). Returns nothing.
 */
void func_80109830(StgRec *obj) {
    StgSub *sub;

    obj->sub.cnt++;
    obj->sub.f4 = obj->f56;
    obj->sub.f2 = obj->fAC;
    obj->fAC = func_8010A44C(obj->f02);
    sub = &obj->sub;
    /* (s16) casts kept: removing one gives 4, 8 or 6 differing lines (236 -> 228 B) (formlint) */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&obj->pos), 0, 0, (u8)obj->f0C);
}

/*
 * Sub-state 1 of a stage object's "turn to face the player" routine (see the sub-state 0 handler before it; two identical
 * copies per stage overlay). Every frame, unless bit 6 of f0D is set, it turns the heading f56 toward the player's position
 * by at most the turn limit sub.f6 (func_80031BEC, result added modulo 0x1000). When bit 21 of the message window flags D_80098A58
 * is set it switches fAC to the stage helper's second animation pick for the object's kind (f02) and steps sub.cnt on.
 * Independently, when the byte D_800987B0[0] is 0 it aborts: sub.cnt = 3, clears bit 2 of sub.flags and sets fAC back to the
 * first animation pick. Reads D_800B51B0 (the player record). Returns nothing.
 */
void func_8010991C(StgRec *obj) {
    StgSub *sub = &obj->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (!((u8)obj->f0D & 0x40)) {
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, sub->f6)) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            obj->fAC = func_8010A3AC(obj->f02);
            sub->cnt++;
        }
    }
    if (D_800987B0[0] == 0) {
        sub->cnt = 3;
        sub->flags &= 0xFFFB;
        obj->fAC = func_8010A44C(obj->f02);
    }
}

/*
 * Last sub-state (sub.cnt 3) of a stage object's "turn to face the player" routine (two identical copies per stage
 * overlay): turns the heading f56 back toward the heading saved in sub.f4 by at most sub.f6 per call (func_80031D5C gives
 * the limited signed turn). When that turn is 0, or bit 7 of f0D is set, or the stage's own predicate on the object (it
 * looks at sub.f2 and the state byte) says so, the routine ends: fAC gets the animation byte saved in sub.f2, bit 1 of
 * sub.flags is set and f09 = f0D & 7. Otherwise f56 is turned by the delta (modulo 0x1000). Returns nothing.
 */
void func_801099F0(StgRec *obj) {
    StgSub *sub = &obj->sub;
    /* s16 kept: widening `delta` to s32 gives 3 differing lines (196 -> 192 B) (formlint) */
    s16 delta = func_80031D5C(sub->f4, obj->f56, sub->f6);

    if (delta == 0 || ((u8)obj->f0D & 0x80) || func_801096AC(obj)) {
        obj->fAC = sub->f2;
        sub->flags |= 2;
        obj->f09 = (u8)obj->f0D & 7;
    } else {
        obj->f56 = (obj->f56 + delta) & 0xFFF;
    }
}

extern u32 D_80117028[];

/* Runs the state handler of a stage record: calls the function that the table D_80117028 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80109AB4(StgRec *obj) {
    PS1_FN(StgFn, D_80117028[obj->sub.cnt])(obj);
}

/* Saves f56 in sub.f4 and fAC in sub.f2, then r = func_8010A4EC(rec, 0xFA, 0xC8). When r is
 * nonzero it sets fAC = func_8010A44C(f02), sub.f6 = the absolute value of the (s16) turn
 * func_80031BEC(pos, player pos at +0x14, f56, 0x800) >> 3, sub.cnt++, k = f0C. Otherwise sub.f6
 * = whether the turn from func_80031BEC(..., 0x20) is positive, fAC = 3 or 4 from that, sub.cnt
 * = 4, k = f0C + 1. Then calls func_80063BC8(&pos, 0, 0, k). */
void func_80109AF0(StgRec *arg0) {
    StgSub *sub;
    u8 r;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    s32 k;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    r = func_8010A4EC(arg0, 0xFA, 0xC8);
    sub = &arg0->sub;
    if (r) {
        arg0->fAC = func_8010A44C(arg0->f02);
        sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3)
                                                                      : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x800) >> 3);
        sub->cnt++;
        k = (u8)arg0->f0C;
    } else {
        s32 g = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, 0x20) > 0;

        sub->f6 = g;
        arg0->fAC = g ? 3 : 4;
        sub->cnt = 4;
        k = (u8)arg0->f0C + 1;
    }
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)k);
}

extern s8 D_800987B0[];

/* When D_800987B0[0] is 0: clears mask 0x04 of sub.flags, sets fAC = 5 if sub.f6 is nonzero,
 * else 6, and increments sub.cnt. */
void func_80109C44(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    if (D_800987B0[0] == 0) {
        s->flags &= 0xFFFB;
        if (s->f6 != 0) {
            arg0->fAC = 5;
        } else {
            arg0->fAC = 6;
        }
        s->cnt++;
    }
}

s32 func_8010A44C(s32);

/* When fA7 is negative: sets fAC = func_8010A44C(f02) and then overwrites it with sub.f2, sets
 * mask 0x02 of sub.flags and f09 = f0D & 7. */
void func_80109C94(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
}

extern u32 D_80117040[];

/* Runs the state handler of a stage record: calls the function that the table D_80117040 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_80109CF8(StgRec *obj) {
    PS1_FN(StgFn, D_80117040[obj->sub.cnt])(obj);
}

extern u8 D_800B51BA;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
extern s32 D_800A396C;
/* Saves f56 in sub.f4 and fAC in sub.f2, sets D_800B51B9 = 0x10, D_800B51BA = 0 and clears mask
 * 0x02 of PL_WORK f00. Builds a vector from pos (y minus 0x30) and calls
 * Camera_move_start_scene_hold(v, 0x100, func_80031198(pos, player pos), D_800A396C + 0x6C).
 * Then sets fAC = func_8010A44C(f02), sub.f6 = the absolute value of the (s16) turn
 * func_80031BEC(pos, player pos, f56, 0x800) >> 3, and increments sub.cnt. */
void func_80109D34(StgRec *arg0) {
    s32 v[4]; /* Camera_move_start_scene_hold passes it on to a copy of four words */
    SVECTOR from;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgSub *sub;

    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = arg0->fAC;
    D_800B51B9 = 0x10;
    D_800B51BA = 0;
    pl->f00 &= 0xFD;
    from = *(SVECTOR *)&arg0->pos;
    v[0] = arg0->pos.x;
    v[1] = arg0->pos.y - 0x30;
    v[2] = arg0->pos.z;
    PS1_RESIDUE(v[3]); /* the fourth word is stack residue on the PS1; the copy reads it, so it is zero on the host */
    Camera_move_start_scene_hold(v, 0x100, func_80031198(&from, (SVECTOR *)&pl->pos), D_800A396C + 0x6C);
    arg0->fAC = func_8010A44C(arg0->f02);
    sub = &arg0->sub;
    /* Matching form: repeat the bearing call in each arm, as in the original; do not cache the sign-test result. */
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) < 0)
                  ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3)
                  : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x800) >> 3); /* matching: the (s16) cast of the turn (without it 6 differing lines, 352 -> 344 B) */
    sub->cnt++;
}

u32 func_8003A13C(void);
void func_80063BC8(s32, s32, s32, s32);
/* When func_8003A13C() is 0: calls func_80063BC8(&pos, 0xD, 0, f0C) and increments sub.cnt. In
 * every case then turns f56 toward the player (+0x14 of D_800B51B0) with func_80031BEC(pos, ...,
 * f56, sub.f6) (mod 0x1000). */
void func_80109E94(StgRec *arg0) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */

    if (func_8003A13C() == 0) {
        func_80063BC8((s32)PS1_A(&arg0->pos), 0xD, 0, (u8)arg0->f0C);
        arg0->sub.cnt++;
    }
    arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl[0x14], arg0->f56, arg0->sub.f6)) & 0xFFF;
}

s32 Camera_move_end_scene_restore(void);
/* Turns f56 toward the vector at D_800B51C4 with func_80031BEC(pos, ..., f56, sub.f6) (mod
 * 0x1000). When D_800987B0[0] is 0: clears mask 0x04 of sub.flags, adds 2 to sub.cnt, sets fAC =
 * func_8010A44C(f02) and calls Camera_move_end_scene_restore(); else when D_800C1B10 == 6
 * increments sub.cnt. */
void func_80109F1C(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt += 2;
        arg0->fAC = func_8010A44C(arg0->f02);
        Camera_move_end_scene_restore();
    } else if (D_800C1B10 == 6) {
        arg0->sub.cnt++;
    }
}

/* When D_800C1B10 == 3: calls Moji_work_stop_all(), func_80053A08(0, 0xDC) and decrements
 * sub.cnt. */
void func_80109FD4(StgRec *arg0) {
    if (D_800C1B10 == 3) {
        Moji_work_stop_all();
        func_80053A08(0, 0xDC);
        arg0->sub.cnt--;
    }
}

extern u8 D_800B51B9;
/* delta = func_80031D5C(sub.f4, f56, sub.f6). When (s16)delta is 0 or mask 0x80 of f0D is set,
 * and func_8003A13C() is 0: sets D_800B51B9 = D_800B51BA = 0, mask 0x02 of PL_WORK f00, fAC =
 * sub.f2, mask 0x02 of sub.flags and f09 = f0D & 7. Always adds (s16)delta to f56 (mod 0x1000). */
void func_8010A02C(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 delta = func_80031D5C(sub->f4, arg0->f56, sub->f6);

    if ((s16)delta == 0 || ((u8)arg0->f0D & 0x80)) {
        if (func_8003A13C() == 0) {
            D_800B51B9 = 0;
            D_800B51BA = 0;
            pl->f00 |= 2;
            arg0->fAC = sub->f2;
            sub->flags |= 2;
            arg0->f09 = (u8)arg0->f0D & 7;
        }
    }
    arg0->f56 = (arg0->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_80117054[];

/* Runs the state handler of a stage record: calls the function that the table D_80117054 holds at the record's sub-state counter sub.cnt (offset 0x34B, in the sub-record at 0x348), with the record as its argument. */
void func_8010A100(StgRec *obj) {
    PS1_FN(StgFn, D_80117054[obj->sub.cnt])(obj);
}

/* Sets sub.f2 = the old fAC, fAC = 8, increments sub.cnt, sub.f4 = f56 and sub.f6 = the absolute
 * value of the (s16) turn func_80031BEC(pos, D_800B51C4, f56, 0x800) >> 3, then calls
 * func_80063BC8(&pos, 0, 0, f0C). */
void func_8010A13C(StgRec *arg0) {
    StgSub *sub;
    u8 old = arg0->fAC;

    arg0->fAC = 8;
    arg0->sub.cnt++;
    arg0->sub.f4 = arg0->f56;
    arg0->sub.f2 = old;
    sub = &arg0->sub;
    sub->f6 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, (u8)arg0->f0C);
}

/* Turns f56 toward the vector at D_800B51C4 with func_80031BEC(pos, ..., f56, sub.f6) (mod
 * 0x1000). When D_800987B0[0] is 0: sets fAC = 9, clears mask 0x04 of sub.flags and increments
 * sub.cnt. */
void func_8010A224(StgRec *arg0) {
    arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->sub.f6)) & 0xFFF;
    if (D_800987B0[0] == 0) {
        arg0->fAC = 9;
        arg0->sub.flags &= 0xFFFB;
        arg0->sub.cnt++;
    }
}

/* delta = func_80031D5C(sub.f4, f56, sub.f6). When fA7 is negative and (s16)delta is 0: sets fAC
 * = func_8010A44C(f02) and then overwrites it with sub.f2, sets mask 0x02 of sub.flags and f09 =
 * f0D & 7. Always adds (s16)delta to f56 (mod 0x1000). */
void func_8010A2A4(StgRec *arg0) {
    s32 delta = func_80031D5C(arg0->sub.f4, arg0->f56, arg0->sub.f6);

    if (arg0->fA7 < 0 && (s16)delta == 0) {
        arg0->fAC = func_8010A44C(arg0->f02);
        arg0->fAC = arg0->sub.f2;
        arg0->sub.flags |= 2;
        arg0->f09 = arg0->f0D & 7;
    }
    arg0->f56 = (arg0->f56 + (s16)delta) & 0xFFF;
}

extern u32 D_800B5334;

/* When the record at D_800B5334 is this record: sets its f09 = 6 (f02 == 0x34), 7 (f02 == 0x11),
 * 8 (f02 == 0x49) or else 4, sets sub.cnt = 0 and sets mask 0x04 and clears mask 0x02 of
 * sub.flags. */
void func_8010A344(StgRec *arg0) {
    StgRec *obj;
    StgSub *sub;

    obj = PS1_P(StgRec, D_800B5334);
    sub = &arg0->sub;
    if (obj == arg0) {
        if (obj->f02 == 0x34) {
            obj->f09 = 6;
        } else if (obj->f02 == 0x11) {
            obj->f09 = 7;
        } else if (obj->f02 == 0x49) {
            obj->f09 = 8;
        } else {
            obj->f09 = 4;
        }
        sub->cnt = 0;
        sub->flags = (sub->flags | 4) & 0xFFFD;
    }
}

/* Returns by (arg0 & 0xFF): 0 for 0, 0x39 and 0x50; 1 for 0x11; 9 for 0x2A; 8 or 9 (8 | (rand()
 * & 1)) for 0x53; 8 otherwise. */
s32 func_8010A3AC(s32 arg0) {
    switch (arg0 & 0xFF) {
    case 0:
    case 0x39:
    case 0x50:
        return 0;
    case 0x11:
        return 1;
    case 0x2A:
        return 9;
    case 0x53:
        return (rand() & 1) | 8;
    default:
        return 8;
    }
}

/* Returns 1 when (arg0 & 0xFF) == 0x11, else 0. */
s32 func_8010A44C(s32 arg0) {
    return (arg0 & 0xFF) == 0x11;
}

/* Returns 0 when arg0 is 0x39, 0x4C or 0x4D, else 1. */
s32 func_8010A45C(u8 arg0) {
    switch (arg0) {
    case 0x39:
    case 0x4C:
    case 0x4D:
        return 0;
    }
    return 1;
}

extern u8 D_80116DAC[];

/* When (u8)arg1 is not 1: returns 0x40 if f02 == 0x2A, 0x140 if f02 == 5, else 0x180. Otherwise
 * returns D_80116DAC[f02]. */
s16 func_8010A49C(StgRec *arg0, s32 arg1) {
    if ((u8)arg1 != 1) {
        if (arg0->f02 == 0x2A) {
            return 0x40;
        }
        if (arg0->f02 == 5) {
            return 0x140;
        }
        return 0x180;
    }
    return D_80116DAC[arg0->f02];
}


/* Whether the record lies within `range` of the player on both ground axes: the player's position (D_800B51C4, D_800B51C8) against the record's moved
 * by the vector Offset_rotate_y makes from (dist << 4, 0) and the record's angle, each distance plus `range` as an unsigned halfword below twice range's
 * low halfword. Returns 1 or 0. The callers in this file pass (0x40, 0x64) mostly, also (0, the record's f368) and (0xFA, 0xC8).
 * The two tests are nested ifs returning 1, then 0: the `&&` gives the result in a2 and a move into v0 (21 differing lines, docs/hard-m7-swfix13.md). */
u8 func_8010A4EC(StgRec *rec, s32 dist, s32 range) {
    s32 off[4]; /* a VECTOR: Offset_rotate_y writes all four words */
    s32 ox;
    s32 oz;
    s32 dx;
    s32 dz;
    s32 lim;

    Offset_rotate_y(off, rec->f56, (s16)(dist * 0x10), 0, 0);
    ox = ((s16 *)off)[1];
    oz = ((s16 *)off)[5];
    dx = range + ((u16)rec->pos.x + ox - (u16)D_800B51C4[0]);
    dz = range + ((u16)rec->pos.z + oz - (u16)D_800B51C8[0]);
    lim = (range & 0xFFFF) * 2;
    if ((dx & 0xFFFF) < lim) {
        if ((dz & 0xFFFF) < lim) {
            return 1;
        }
    }
    return 0;
}

extern u32 D_80117060[];

/* Runs the state handler of a stage record: calls the function that the table D_80117060 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010A594(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80117060[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st03/nonmatchings/text_801048E0", D_80100244);
