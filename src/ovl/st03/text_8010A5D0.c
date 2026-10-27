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
typedef struct {
    u8 b[8];
} Bytes8;
typedef struct {
    s32 a, b, c, d;
} Quad4;
extern s32 D_8011CA98[];
extern u8 D_80117084[];
extern u8 D_80117090[];
void func_8002F9C4(u8 *, u8 *);
void func_8010A788(StgRec *arg0);

/* The initialiser of this stage's object record: sets the colour words, saves the position and the 16 bytes at +0x1C (to D_8011CA98) and moves the saved
 * position by the angle (func_8002FFC4), then by the kind in +3 (0..4) sets the state byte +9 (0, 2, 3, 4, 5 for the kinds 0, 1, 2, 3, 4; the animation 0x10
 * with sound 0x1D for kind 2, animation 0 for the rest) and starts it, and runs the update func_8010A788. */
void func_8010A5D0(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x1D701D7;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x1D7; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->sub.flags = 0;
    *(u32 *)((u8 *)arg0 + 0x34C) = 0; /* PS1-layout */
    *(Quad4 *)D_8011CA98 = *(Quad4 *)((u8 *)arg0 + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)arg0 + 0x354) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    func_8002FFC4((s16 *)((u8 *)arg0 + 0x354), D_8011CA98, arg0->f56, 0x100, 0, 0); /* PS1-layout */
    arg0->f6E = 0x80;
    arg0->fB0 = 0x80;
    arg0->fB2 = 0x80;
    arg0->f78 = PS1_A(D_80117084);
    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    arg0->f10 = PS1_A(D_80117090);
    switch (arg0->f03) {
    case 0:
        arg0->f08 = 1;
        arg0->f09 = 0;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
        func_800322A8((u8 *)arg0, 0, 0);
        break;
    case 1:
        arg0->f08 = 1;
        arg0->f09 = 2;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
        func_800322A8((u8 *)arg0, 0, 0);
        break;
    case 2:
        arg0->f08 = 1;
        arg0->f09 = 3;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
        func_800322A8((u8 *)arg0, 0x10, 0x1D);
        break;
    case 3:
        arg0->f08 = 1;
        arg0->f09 = 4;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
        func_800322A8((u8 *)arg0, 0, 0);
        break;
    case 4:
        arg0->f08 = 1;
        arg0->f09 = 5;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
        func_800322A8((u8 *)arg0, 0, 0);
        break;
    }
    func_8010A788(arg0);
}

extern u32 D_8011706C[];
void func_80051B68(u8 *, s32, s32, u32);

/* Per-frame update of a stage record: fAD = fAC; pos2/fix2/rot2 = pos/fix/rot (previous-frame copies); f15E = 0x4210; the halfword at +0x34A = rand();
 * then calls the handler that the table D_8011706C holds at f09. When mask 0x01 of the StgSub flags at +0x348 is set, f09 and the halfword at state (state and f0B) are cleared and
 * mask 0x01 is dropped. Then, if fAC changed since the copy: func_800322A8(rec, fAC, 0), else func_80032488(rec). With f00 mask 0x02 set: func_8002C8CC(rec, 0x30, 0x200, 0).
 * Ends with func_80051B68(rec, 1, -1, 0). */
void func_8010A788(StgRec *arg0) {
    u8 temp_a1;

    arg0->fAD = (u8) arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(s16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011706C[arg0->f09])(arg0);
    if (((StgSub *)((u8 *)arg0 + 0x348))->flags & 1) { /* PS1-layout: StgSub view at +0x348 */
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        ((StgSub *)((u8 *)arg0 + 0x348))->flags = ((StgSub *)((u8 *)arg0 + 0x348))->flags & 0xFFFE; /* PS1-layout: StgSub view at +0x348 */
    }
    temp_a1 = arg0->fAC;
    if (arg0->fAD != temp_a1) {
        func_800322A8((u8 *)arg0, (s32) temp_a1, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010A8D4(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0. */
void func_8010A8F4(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

/* State machine on state. 0: state++, fAC = 0, falls into 1. 1: when D_80098A58 has mask 0x200000 set, fAC = 8 and state++ (it returns either way).
 * 2: when fA7 is negative, state goes back to 1 and fAC = 0. */
void func_8010A914(StgRec *r) {
    u8 st;

    st = r->state;
    switch (st) {
    case 0:
        r->state = st + 1;
        r->fAC = 0;
        /* fallthrough */
    case 1:
        if (D_80098A58 & 0x200000) {
            r->fAC = 8;
            r->state = r->state + 1;
        }
        return;
    case 2:
        if (r->fA7 < 0) {
            r->state = st - 1;
            r->fAC = 0;
        }
        break;
    }
}

void func_8001DCD0(u32 arg0);

/* Two-step wait: step 0 arms the step byte and clears fAC, step 1 waits for scene flag 0x609, then clears it, sets fAC = 0x10 and
 * advances. */
void func_8010A9A8(StgRec *r) {
    u8 st; /* u8: widening it to s32 changes 4 lines and shrinks the function from 128 to 120 bytes */

    st = r->state;
    switch (st) {
    case 0:
        r->state = st + 1;
        r->fAC = 0;
        /* fallthrough */
    case 1:
        if (Sce_flag_test(0x609U) != 0) {
            func_8001DCD0(0x609U);
            r->fAC = 0x10;
            r->state = r->state + 1;
        }
        return;
    }
}

extern SVECTOR D_8011709C[];

/* Six-step script: 0 arms the step byte; 1 waits for scene flag 0x609, clears it, sets fAC = 0x14 and the sub timer 0x46; 2 waits for fA7 to go
 * negative (fAC = 0x15); 3 waits for 0x609 again (fAC = 0x11, heading 0x800); 4 waits for 0x609 once more (fAC = 1); 5 turns the object
 * toward D_8011709C (0x40 per step) and, once it faces it, sets scene flag 0x607 and fAC = 0x11. Each step advances the step byte. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010AA28(StgRec *r) {
    StgSub *sub = &r->sub;
    s32 turn;

    switch (r->state) {
    case 0:
        r->state = r->state + 1;
        /* fallthrough */
    case 1:
        if (Sce_flag_test(0x609U) != 0) {
            func_8001DCD0(0x609U);
            r->fAC = 0x14;
            r->state = r->state + 1;
            sub->f4 = 0x46;
        }
        break;
    case 2:
        if (r->fA7 < 0) {
            r->fAC = 0x15;
            r->state = r->state + 1;
        }
        break;
    case 3:
        if (Sce_flag_test(0x609U) != 0) {
            func_8001DCD0(0x609U);
            r->fAC = 0x11;
            r->f56 = 0x800;
            r->state = r->state + 1;
        }
        break;
    case 4:
        if (Sce_flag_test(0x609U) != 0) {
            func_8001DCD0(0x609U);
            r->fAC = 1;
            r->state = r->state + 1;
        }
        break;
    case 5:
        turn = func_80031BEC((SVECTOR *)&r->pos, D_8011709C, r->f56, 0x40);
        r->f56 = ((u16) r->f56 + turn) & 0xFFF;
        if ((s16) turn == 0) {
            func_8001DA8C(0x607U);
            r->fAC = 0x11;
            r->state = r->state + 1;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010A5D0", func_8010AA28);
#endif

void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
s32 func_8004B414(u8 *rec);
extern SVECTOR D_801170A4;
extern s16 D_801170A8;

/* Scripted walk on scene flag 0x609. State 0 advances to 1; state 1 waits for the flag (func_8001DA58), clears it (func_8001DCD0), sets fAC
 * = 2, advances the state and sets sub.f4 = 0x5A. State 2 adds the step from func_80031BEC(own pos, D_801170A4, f56, 0x50) to f56, moves by
 * 0x140 (func_8002FEA4), calls func_8004B414 and, once the squared x/z distance to D_801170A4 is under 0x800, sets scene flag 0x607
 * (func_8001DA8C) and advances the state; it also plays sound 0x10B when fA6 is 1. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010AB8C(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s32 dx;
    s32 dz;
    s32 state_sel;
    u8 cur_state;

    cur_state = rec->state;
    state_sel = cur_state & 0xFF;
    switch (state_sel) {
    case 0:
        rec->state = (u8) (cur_state + 1);
        /* fallthrough */
    case 1:
        if (Sce_flag_test(0x609U) != 0) {
            func_8001DCD0(0x609);
            rec->fAC = 2;
            rec->state = (u8) (rec->state + 1);
            sub->f4 = 0x5A;
            return;
        }
        return;
    case 2:
        rec->f56 = (s16) (((u16) rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, &D_801170A4, rec->f56, 0x50)) & 0xFFF);
        func_8002FEA4((u8 *)rec, 0x140, 0, 0);
        func_8004B414((u8 *)rec);
        dx = rec->pos.x - D_801170A4.vx;
        dz = rec->pos.z - D_801170A8;
        if (((dx * dx) + (dz * dz)) < 0x800) {
            func_8001DA8C(0x607U);
            rec->state = (u8) (rec->state + 1);
        }
        if (rec->fA6 == 1) {
            func_8001A008(0x10B, 0, 0);
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010A5D0", func_8010AB8C);
#endif

/* Player-bound object script: 0 waits for message flag 0x200000 of D_80098A58 (fAC = 8, step 1), 1 drops back to 0 when fA7 goes negative; from either,
 * once the player is bound to this record (PL_WORK f184) it releases him and jumps to 2, which sets scene flag 0x604, f0B = 0x10, fAC = 0, clears the
 * 16.16 angles and takes an eighth of the turn toward the player as the turn speed f64 (the three calls are the abs() of the turn, as in
 * st03:text_8010CD68); 3 and 4 then turn toward the player at that speed: 3 waits for the message flag (fAC = 8, step 4), 4 drops back to 3 when fA7 goes
 * negative. */
void func_8010ACFC(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (r->state) {
    case 0:
        if (D_80098A58 & 0x200000) {
            r->fAC = 8;
            r->state++;
        }
        if (pl->f184 != PS1_A(r)) {
            break;
        }
        pl->f184 = 0;
        r->state = 2;
        /* fallthrough */
    case 1:
        if (r->fA7 < 0) {
            r->fAC = 0;
            r->state--;
        }
        if (pl->f184 != PS1_A(r)) {
            break;
        }
        pl->f184 = 0;
        r->state = 2;
        /* fallthrough */
    case 2:
        func_8001DA8C(0x604);
        r->f0B = 0x10;
        r->fAC = 0;
        r->state++;
        /* Required for matching: the angle call is repeated in the test and in the arms; caching one call before the sign test changes 44 listing lines and shrinks the function from 496 to 444 bytes. */
        if (func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800) < 0) {
            turn = -func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800);
        } else {
            turn = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, 0x800);
        }
        r->f64 = (u32)turn >> 3;
        r->f44 = 0;
        r->f46 = 0;
        r->f48 = 0;
        break;
    case 3:
        turn = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + turn) & 0xFFF;
        if (D_80098A58 & 0x200000) {
            r->fAC = 8;
            r->state++;
        }
        break;
    case 4:
        turn = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + turn) & 0xFFF;
        if (r->fA7 < 0) {
            r->fAC = 0;
            r->state--;
        }
        break;
    case 5:
        break;
    }
}

void func_8010AFC0(StgRec *);
/* Per-frame update: copies 8 bytes from +0x14 to +0x2C, 16 bytes from +0x1C to +0x34 and 8 bytes from +0x54 to +0x5C, calls func_8010AFC0(rec), and with f00
 * mask 0x02 set func_8002C8CC(rec, 0x30, 0x200, 0). On the first pass (f09 == 0) it only does f09++, afterwards it calls func_80032488(rec). */
void func_8010AEEC(ObjHdr *arg0) {
    u8 *r = (u8 *)arg0;

    *(Bytes8 *)(r + 0x2C) = *(Bytes8 *)(r + 0x14); /* PS1-layout */
    *(Quad4 *)(r + 0x34) = *(Quad4 *)(r + 0x1C); /* PS1-layout */
    *(Bytes8 *)(r + 0x5C) = *(Bytes8 *)(r + 0x54); /* PS1-layout */
    func_8010AFC0((StgRec *)r);
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC(r, 0x30, 0x200, 0);
    }
    if (((StgRec *)arg0)->f09 != 0) {
        func_80032488(r);
    } else {
        ((StgRec *)arg0)->f09++;
    }
}

INCLUDE_RODATA("asm/us/ovl/st03/nonmatchings/text_8010A5D0", D_80100294);

extern SVECTOR D_80100294;
void func_8010B2CC(StgRec *);
void func_8001F158(void);
s32 func_8001A050(s32 id, StgPos *pos);

/* The 15-step sequence (f08) of a stage object that takes over the player: 0 runs func_8010B2CC; 1 waits for the player to be bound to this object (Player_work
 * +0x184 == the object), frees the binding, sets the title record's state byte to 4 (D_800989F8 + 4, the word D_800989FC) and a countdown of 5 in the byte at +0xA;
 * 2 counts it down, then turns the object toward the player (func_80031BEC returns the remaining turn); 3, 7 and 11 each print a message (func_80053A08 0xD, 0xF, 0x11)
 * and start animation 8; 4, 6, 8, 10 and 12 wait until the message window flag 0x08000000 of D_80098A58 clears (4, 10 and 12 also call func_8001F158); 5 and 9 print
 * messages 0xE and 0x10; 13 turns the object toward the point rodata vector D_80100294 and starts animation 1; 14 walks forward by 0x50 while the scene flag
 * 0x1A is clear, with an effect when the move hit (fA6). With the flag 0x1A set the object is freed; the call func_80051B68 runs in every step. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with unused locals that shape the frame (D5) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010AFC0(StgRec *obj) {
    s32 pad[4]; /* matching form: the frame holds a 16-byte hole under the vector */
    SVECTOR target;
    PL_WORK *pl;
    s32 turn;

    pl = (PL_WORK *)D_800B51B0;
    switch (obj->f08) {
    case 0:
        func_8010B2CC(obj);
        obj->f08 = obj->f08 + 1;
        break;
    case 1:
        if (pl->f184 == PS1_A(obj)) {
            pl->f184 = 0;
            D_800989F8.state = 4;
            obj->state = 5; /* here the byte at +0xA is a countdown */
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 2:
        if (obj->state == 0) {
            turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f64);
            obj->f56 = (obj->f56 + turn) & 0xFFF;
            if ((s32)((u32)turn << 16) == 0) { /* matching form: the remaining turn is tested through the shift, as the original does */
                obj->f08 = obj->f08 + 1;
            }
        } else {
            obj->state = obj->state - 1;
        }
        break;
    case 3:
        func_80053A08(0, 0xD);
        func_800322A8((u8 *)obj, 8, 0);
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 5:
        func_80053A08(0, 0xE);
        obj->f08 = obj->f08 + 1;
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 7:
        func_80053A08(0, 0xF);
        func_800322A8((u8 *)obj, 8, 0);
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 9:
        func_80053A08(0, 0x10);
        obj->f08 = obj->f08 + 1;
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 11:
        func_80053A08(0, 0x11);
        func_800322A8((u8 *)obj, 8, 0);
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 13:
        target = D_80100294;
        turn = func_80031BEC((SVECTOR *)&obj->pos, &target, obj->f56, obj->f64);
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        if ((s32)((u32)turn << 16) == 0) {
            func_800322A8((u8 *)obj, 1, 0);
            obj->f09 = 0;
            obj->f08 = obj->f08 + 1;
        }
        break;
    case 14:
        if (Sce_flag_test(0x1AU) == 0) {
            func_8002FEA4((u8 *)obj, 0x50, 0, 0);
            if (obj->fA6 != 0) {
                func_8001A050(0x111, &obj->pos);
            }
        }
        break;
    }
    if (Sce_flag_test(0x1AU) != 0) {
        func_80031824((u8 *)obj);
    }
    func_80051B68((u8 *)obj, 1, -1, 0);
}
#else
INCLUDE_ASM("asm/us/ovl/st03/nonmatchings/text_8010A5D0", func_8010AFC0);
#endif

extern s32 D_801170AC;

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *rec);

/* Set-up: f64 = 0x80, f00 |= 2, func_8002F9C4(rec, rec + 3), f158 = 0x02000200, the word at f15C = 0x200, f15E = 0x4210, f78 = 0. pos.y = func_80048E6C(rec)
 * and f20 = that value << 16; f6E, fB0, fB2 = 0; f10 = the address of D_801170AC; func_800322A8(rec, 0, 0); f09 = 0, state = 0. */
void func_8010B2CC(StgRec *arg0) {
    s32 temp;

    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp;
    arg0->f20 = (u32)temp << 16;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f10 = PS1_A(&D_801170AC);
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f09 = 0;
    arg0->state = 0;
}

void func_8010B444(u8 *);
/* Per-frame update like func_8010AEEC, but it calls func_8010B444(rec) between the copies and the f00 test: copies 8 bytes from +0x14 to +0x2C, 16 bytes from
 * +0x1C to +0x34 and 8 bytes from +0x54 to +0x5C, with f00 mask 0x02 set func_8002C8CC(rec, 0x30, 0x200, 0); on the first pass (f09 == 0) it only does f09++,
 * afterwards it calls func_80032488(rec). */
void func_8010B370(ObjHdr *arg0) {
    u8 *r = (u8 *)arg0;

    *(Bytes8 *)(r + 0x2C) = *(Bytes8 *)(r + 0x14); /* PS1-layout */
    *(Quad4 *)(r + 0x34) = *(Quad4 *)(r + 0x1C); /* PS1-layout */
    *(Bytes8 *)(r + 0x5C) = *(Bytes8 *)(r + 0x54); /* PS1-layout */
    func_8010B444(r);
    if (((StgRec *)arg0)->f00 & 2) {
        func_8002C8CC(r, 0x30, 0x200, 0);
    }
    if (((StgRec *)arg0)->f09 != 0) {
        func_80032488(r);
    } else {
        ((StgRec *)arg0)->f09++;
    }
}
