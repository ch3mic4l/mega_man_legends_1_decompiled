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
s16 Stg_near_move_speed(StgRec *, s32);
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
void Stg_area_handler_run(void);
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
s32 Stg_flag_1FF_set(TitleCtl *h);
extern u32 D_8011CA70[];
void func_80101B2C(void);
extern u32 D_80115370[];
void func_80101D18(StgRec *obj);
void func_80103A88(StgHdlRec *scene);
extern u32 D_801166A8[];
void func_80104328(StgRec *obj);
extern u32 D_801166B4[];
void func_8010489C(StgRec *obj);
void func_801048D8(StgHdlRec *arg0);
extern u32 D_80116790[];
void func_80104A74(StgRec *rec);
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern s8 D_800B51B8;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u32 D_800BC7F0;
extern u8 D_801166C0[];
extern u8 D_80116768[];
void func_80104AD4(StgHdlRec *scene);
void func_80104B40(StgHdlRec *scene);
void func_80104CFC(StgHdlRec *arg0);
extern u32 D_80116860[];
void func_80104EBC(StgRec *rec);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80116794[];
extern u8 D_801167E8[];
extern u8 D_80116810[];
void func_80104F1C(StgHdlRec *scene);
void func_80104FB4(StgHdlRec *scene);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_8010D400(StgRec *);
extern u32 D_80116864[];
extern u16 Game_stage;
void func_80105178(StgRec *rec);
void func_801071E0(StgRec *rec);
extern u32 D_80116E28[];
void Stg_near_actor_run(ObjHdr *h);
void Stg_near_actor_release(StgRec *rec);
extern u32 D_80116E58[];
void Stg_idle_run(StgRec *obj);
extern u8 D_80116E68[][16];
s32 func_8010A44C(s32);
void Stg_idle_wait_start(StgRec *rec);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *rec);
void Stg_idle_action_end(StgRec *rec);
void Stg_idle_anim_wait(StgRec *rec);
extern u32 D_80116EA8[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *rec);
extern u8 D_80116F14[][16];
extern u8 D_80116ED4[];
s32 Stg_near_walk_anim(u8);
extern u8 D_80116F34[];
void Stg_near_mode1_pick(StgRec *rec);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *rec);
void Stg_near_mode1_wait(StgRec *hdr);
s32 func_80031D5C(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *rec);
void Stg_near_mode1_leg_end_turn(StgRec *rec);
void Stg_near_mode1_action_start(StgRec *rec);
void Stg_near_mode1_action_wait(StgRec *rec);
void Stg_near_mode1_turn_home(StgRec *rec);
void Stg_near_mode1_blocked_wait(StgRec *rec);
void Stg_near_mode1_anim_wait(StgRec *rec);
extern u32 D_80116F44[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *rec);
extern u8 D_80116F70[][16];
extern u8 D_80116F60[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *rec);
void Stg_near_mode2_blocked_wait(StgRec *rec);
extern u32 D_80116FA0[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *rec);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *rec);
void Stg_wander_turn(StgRec *rec);
void Stg_wander_turn_away(StgRec *rec);
extern u32 D_8011700C[];
void Stg_near_mode4_run(StgRec *obj);
void func_80063BC8(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *rec);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 D_8011701C[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 D_80117028[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *rec);
void Stg_near_mode6_behind_end(StgRec *rec);
extern u32 D_80117040[];
void Stg_near_mode7_run(StgRec *obj);
u32 func_8003A13C(void);
void Stg_near_mode7_request_post(StgRec *rec);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *rec);
void Stg_near_mode7_play_wait(StgRec *rec);
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *rec);
extern u32 D_80117054[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *rec);
void Stg_near_mode8_face_track(StgRec *rec);
void Stg_near_mode8_face_end(StgRec *rec);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *rec);
s32 func_8010A44C(s32 kind);
extern u8 D_80116DAC[];
extern u32 D_80117060[];
void func_8010A594(ObjHdr *h);
typedef struct {
    u8 b[8];
} Bytes8;
typedef struct {
    s32 a, b, c, d;
} Quad4;
PS1_LAYOUT(Quad4, 0x10);
extern Quad4 D_8011CA98[];
extern u8 D_80117084[];
extern u8 D_80117090[];
void func_8002F9C4(u8 *, u8 *);
void func_8010A788(StgRec *rec);

/* The initialiser of this stage's object record: sets the colour words, saves the position and the 16 bytes at +0x1C (to D_8011CA98) and moves the saved
 * position by the angle (func_8002FFC4), then by the kind in +3 (0..4) sets the state byte +9 (0, 2, 3, 4, 5 for the kinds 0, 1, 2, 3, 4; the animation 0x10
 * with sound 0x1D for kind 2, animation 0 for the rest) and starts it, and runs the update func_8010A788. */
void func_8010A5D0(StgRec *rec) {
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, 0);
    rec->f158 = 0x1D701D7;
    STG_SET_SCALEZ_COLOUR(rec, 0x1D7, 0);
    rec->f15E = 0x4210;
    rec->sub.flags = 0;
    STG_SET_HALF_PAIR(rec->sub.f4, rec->sub.f6, 0, 0);
    D_8011CA98[0] = *(Quad4 *)((u8 *)rec + 0x1C); /* PS1-layout */
    *(Bytes8 *)((u8 *)rec + 0x354) = *(Bytes8 *)((u8 *)rec + 0x14); /* PS1-layout */
    func_8002FFC4((s16 *)((u8 *)rec + 0x354), &D_8011CA98[0].a, rec->f56, 0x100, 0, 0); /* PS1-layout */
    rec->f6E = 0x80;
    rec->fB0 = 0x80;
    rec->fB2 = 0x80;
    rec->f78 = PS1_A(D_80117084);
    rec->f54 = 0;
    rec->f58 = 0;
    STG_SET_HALF_PAIR(rec->f44, rec->f46, 0, 0);
    STG_SET_HALF_PAIR(rec->f48, rec->f4A, 0, 0);
    rec->f10 = PS1_A(D_80117090);
    switch (rec->f03) {
    case 0:
        rec->f08 = 1;
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        func_800322A8((u8 *)rec, 0, 0);
        break;
    case 1:
        rec->f08 = 1;
        rec->f09 = 2;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        func_800322A8((u8 *)rec, 0, 0);
        break;
    case 2:
        rec->f08 = 1;
        rec->f09 = 3;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        func_800322A8((u8 *)rec, 0x10, 0x1D);
        break;
    case 3:
        rec->f08 = 1;
        rec->f09 = 4;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        func_800322A8((u8 *)rec, 0, 0);
        break;
    case 4:
        rec->f08 = 1;
        rec->f09 = 5;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        func_800322A8((u8 *)rec, 0, 0);
        break;
    }
    func_8010A788(rec);
}

extern u32 D_8011706C[];
void func_80051B68(u8 *, s32, s32, u32);

/* Per-frame update of an st03 record: saves pos/fix/rot as pos2/fix2/rot2, seeds sub.f2/sub.cnt with rand() and runs the
 * f09 handler of D_8011706C; sub.flags mask 0x01 resets f09, state and f0B and is dropped. Then restarts the animation when fAC
 * changed (else func_80032488), calls func_8002C8CC when f00 mask 0x02 is set, and ends with func_80051B68(rec, 1, -1, 0). */
void func_8010A788(StgRec *rec) {
    u8 anim; /* NEEDED: u8 (fAC is a byte); a u32 or s32 local is 2 differing lines (formlint) */

    rec->fAD = rec->fAC;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->rot2 = ((StgMove *)rec)->rot;
    rec->f15E = 0x4210;
    STG_SET_BYTE_PAIR_HALF(rec->sub.f2, rec->sub.cnt, rand());
    PS1_FN(StgFn, D_8011706C[rec->f09])(rec);
    if (rec->sub.flags & 1) {
        rec->f09 = 0;
        STG_SET_BYTE_PAIR(rec->state, rec->f0B, 0, 0);
        rec->sub.flags = rec->sub.flags & 0xFFFE;
    }
    anim = rec->fAC;
    if (rec->fAD != anim) {
        func_800322A8((u8 *)rec, (s32) anim, 0);
    } else {
        func_80032488(rec);
    }
    if (rec->f00 & 2) {
        func_8002C8CC((u8 *)rec, 0x30, 0x200, 0);
    }
    func_80051B68((u8 *)rec, 1, -1, 0);
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010A8D4(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* When state is 0: state = 1 and fAC = 0. */
void func_8010A8F4(StgRec *rec) {
    if (rec->state == 0) {
        rec->state++;
        rec->fAC = 0;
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
/* D7 R2 (user 2026-11-11): the asm forms &rec->sub in s1 at entry (addiu s1, s0, 0x348) and keeps it across Sce_flag_test /
 * func_8001DCD0 for its one store; sub is a real member's own type, set at its declaration. */
/* Equivalence test (kept): src/pc/functest/st03_func_8010AA28.c (every step, the re-reads after func_8001DCD0 and func_80031BEC, the call order). */
/* FAKEMATCH(D7): the &rec->sub pointer formed at entry is held across Sce_flag_test and func_8001DCD0 (two calls) to its one store (D7, refused 2026-11-02; R2 scope: exactly one call, 2026-11-11 11:25) */
void func_8010AA28(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s32 turn;

    switch (rec->state) {
    case 0:
        rec->state = rec->state + 1;
        /* fallthrough */
    case 1:
        if (Sce_flag_test(0x609U) != 0) {
            func_8001DCD0(0x609U);
            rec->fAC = 0x14;
            rec->state = rec->state + 1;
            sub->f4 = 0x46;
        }
        break;
    case 2:
        if (rec->fA7 < 0) {
            rec->fAC = 0x15;
            rec->state = rec->state + 1;
        }
        break;
    case 3:
        if (Sce_flag_test(0x609U) != 0) {
            func_8001DCD0(0x609U);
            rec->fAC = 0x11;
            rec->f56 = 0x800;
            rec->state = rec->state + 1;
        }
        break;
    case 4:
        if (Sce_flag_test(0x609U) != 0) {
            func_8001DCD0(0x609U);
            rec->fAC = 1;
            rec->state = rec->state + 1;
        }
        break;
    case 5:
        turn = func_80031BEC((SVECTOR *)&rec->pos, D_8011709C, rec->f56, 0x40);
        rec->f56 = ((u16) rec->f56 + (u16)turn) & 0xFFF;
        if ((s16) turn == 0) {
            func_8001DA8C(0x607U);
            rec->fAC = 0x11;
            rec->state = rec->state + 1;
        }
        break;
    }
}

void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
s32 func_8004B414(u8 *rec);
extern SVECTOR D_801170A4;
extern s16 D_801170A8;

/* Scripted walk on scene flag 0x609. State 0 advances to 1; state 1 waits for the flag (Sce_flag_test), clears it (func_8001DCD0), sets fAC
 * = 2, advances the state and sets sub.f4 = 0x5A. State 2 adds the step from func_80031BEC(own pos, D_801170A4, f56, 0x50) to f56, moves by
 * 0x140 (func_8002FEA4), calls func_8004B414 and, once the squared x/z distance to D_801170A4 is under 0x800, sets scene flag 0x607
 * (func_8001DA8C) and advances the state; it also plays sound 0x10B when fA6 is 1. */
/* D7 R2 (user 2026-11-11): the asm forms &rec->sub in s0 at entry and keeps it across Sce_flag_test / func_8001DCD0 for its one store;
 * sub is a real member's own type, set at its declaration. */
/* Equivalence test (kept): src/pc/functest/st03_func_8010AB8C.c (both steps, the signed distance compare, the re-reads after each call, the call order). */
/* FAKEMATCH(D7): the &rec->sub pointer formed at entry is held across Sce_flag_test and func_8001DCD0 (two calls) to its one store (D7, refused 2026-11-02; R2 scope: exactly one call, 2026-11-11 11:25) */
void func_8010AB8C(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s32 turn;
    s32 dx;
    s32 dz;

    switch (rec->state) {
    case 0:
        rec->state = rec->state + 1;
        /* fallthrough */
    case 1:
        if (Sce_flag_test(0x609U) != 0) {
            func_8001DCD0(0x609);
            rec->fAC = 2;
            rec->state = rec->state + 1;
            sub->f4 = 0x5A;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&rec->pos, &D_801170A4, rec->f56, 0x50);
        rec->f56 = ((u16)rec->f56 + (u32)turn) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x140, 0, 0);
        func_8004B414((u8 *)rec);
        dx = rec->pos.x - D_801170A4.vx;
        dz = rec->pos.z - D_801170A4.vz;
        if ((s32)((u32)dx * (u32)dx + (u32)dz * (u32)dz) < 0x800) {
            func_8001DA8C(0x607U);
            rec->state = rec->state + 1;
        }
        if (rec->fA6 == 1) {
            func_8001A008(0x10B, 0, 0);
        }
        break;
    }
}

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
void func_8010AEEC(ObjHdr *obj) {
    u8 *r = (u8 *)obj;

    *(Bytes8 *)(r + 0x2C) = *(Bytes8 *)(r + 0x14); /* PS1-layout */
    *(Quad4 *)(r + 0x34) = *(Quad4 *)(r + 0x1C); /* PS1-layout */
    *(Bytes8 *)(r + 0x5C) = *(Bytes8 *)(r + 0x54); /* PS1-layout */
    func_8010AFC0((StgRec *)r);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC(r, 0x30, 0x200, 0);
    }
    if (((StgRec *)obj)->f09 != 0) {
        func_80032488(r);
    } else {
        ((StgRec *)obj)->f09++;
    }
}

INCLUDE_RODATA("asm/us/ovl/st03/nonmatchings/text_8010A5D0", D_80100294);

extern SVECTOR D_80100294;
void func_8010B2CC(StgRec *);
void func_8001F158(void);
s32 func_8001A050(s32 id, StgPos *pos);

/* Runs an actor's player-bound dialogue sequence: messages, turns and animation changes.
 * Scene flag 0x1A releases the actor; every call ends with the common actor update.
 * The actor's identity and the fixed turn target's purpose are unknown. */
void func_8010AFC0(StgRec *actor) {
    /* Shared unused sibling slot at sp+0x10..0x1F: original st03 func_8010F248 has
     * a 0x30 frame, saves at 0x20..0x2C, and no access or address into this interval. */
    s32 unused[4];
    SVECTOR target;
    PL_WORK *player;
    /* NEEDED: s32 gives 35 differing lines (780 -> 772 B); s16 matches.
     * Both call results are tested after sll v0,16 at B074/B224: only the low halfword participates. */
    s16 turn_step;

    player = (PL_WORK *)D_800B51B0;
    switch (actor->f08) {
    case 0:
        func_8010B2CC(actor);
        actor->f08 = actor->f08 + 1;
        break;
    case 1:
        if (player->f184 == PS1_A(actor)) {
            player->f184 = 0;
            D_800989F8.state = 4;
            actor->state = 5; /* here the byte at +0xA is a countdown */
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 2:
        if (actor->state == 0) {
            turn_step = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)&player->pos, actor->f56, actor->f64);
            actor->f56 = (actor->f56 + turn_step) & 0xFFF;
            if (turn_step == 0) {
                actor->f08 = actor->f08 + 1;
            }
        } else {
            actor->state = actor->state - 1;
        }
        break;
    case 3:
        func_80053A08(0, 0xD);
        func_800322A8((u8 *)actor, 8, 0);
        actor->f09 = 0;
        actor->f08 = actor->f08 + 1;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 5:
        func_80053A08(0, 0xE);
        actor->f08 = actor->f08 + 1;
        break;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 7:
        func_80053A08(0, 0xF);
        func_800322A8((u8 *)actor, 8, 0);
        actor->f09 = 0;
        actor->f08 = actor->f08 + 1;
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 9:
        func_80053A08(0, 0x10);
        actor->f08 = actor->f08 + 1;
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 11:
        func_80053A08(0, 0x11);
        func_800322A8((u8 *)actor, 8, 0);
        actor->f09 = 0;
        actor->f08 = actor->f08 + 1;
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 13:
        target = D_80100294;
        turn_step = func_80031BEC((SVECTOR *)&actor->pos, &target, actor->f56, actor->f64);
        actor->f56 = (actor->f56 + turn_step) & 0xFFF;
        if (turn_step == 0) {
            func_800322A8((u8 *)actor, 1, 0);
            actor->f09 = 0;
            actor->f08 = actor->f08 + 1;
        }
        break;
    case 14:
        if (Sce_flag_test(0x1AU) == 0) {
            func_8002FEA4((u8 *)actor, 0x50, 0, 0);
            if (actor->fA6 != 0) {
                func_8001A050(0x111, &actor->pos);
            }
        }
        break;
    }
    if (Sce_flag_test(0x1AU) != 0) {
        func_80031824((u8 *)actor);
    }
    func_80051B68((u8 *)actor, 1, -1, 0);
}

extern s32 D_801170AC;

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *rec);

/* Set-up: f64 = 0x80, f00 |= 2, func_8002F9C4(rec, rec + 3), f158 = 0x02000200, the word at f15C = 0x200, f15E = 0x4210, f78 = 0. pos.y = func_80048E6C(rec)
 * and f20 = that value << 16; f6E, fB0, fB2 = 0; f10 = the address of D_801170AC; func_800322A8(rec, 0, 0); f09 = 0, state = 0. */
void func_8010B2CC(StgRec *rec) {
    s32 new_y;

    rec->f64 = 0x80;
    rec->f00 |= 2;
    func_8002F9C4((u8 *)rec, &rec->f03);
    rec->f158 = 0x02000200;
    STG_SET_SCALEZ_COLOUR(rec, 0x200, 0);
    rec->f15E = 0x4210;
    rec->f78 = 0;
    new_y = func_80048E6C((u8 *)rec);
    rec->pos.y = new_y;
    rec->f20 = (u32)new_y << 16;
    rec->f6E = 0;
    rec->fB0 = 0;
    rec->fB2 = 0;
    rec->f10 = PS1_A(&D_801170AC);
    func_800322A8((u8 *)rec, 0, 0);
    rec->f09 = 0;
    rec->state = 0;
}

void func_8010B444(u8 *);
/* Per-frame update like func_8010AEEC, but it calls func_8010B444(rec) between the copies and the f00 test: copies 8 bytes from +0x14 to +0x2C, 16 bytes from
 * +0x1C to +0x34 and 8 bytes from +0x54 to +0x5C, with f00 mask 0x02 set func_8002C8CC(rec, 0x30, 0x200, 0); on the first pass (f09 == 0) it only does f09++,
 * afterwards it calls func_80032488(rec). */
void func_8010B370(ObjHdr *obj) {
    u8 *r = (u8 *)obj;

    *(Bytes8 *)(r + 0x2C) = *(Bytes8 *)(r + 0x14); /* PS1-layout */
    *(Quad4 *)(r + 0x34) = *(Quad4 *)(r + 0x1C); /* PS1-layout */
    *(Bytes8 *)(r + 0x5C) = *(Bytes8 *)(r + 0x54); /* PS1-layout */
    func_8010B444(r);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC(r, 0x30, 0x200, 0);
    }
    if (((StgRec *)obj)->f09 != 0) {
        func_80032488(r);
    } else {
        ((StgRec *)obj)->f09++;
    }
}
