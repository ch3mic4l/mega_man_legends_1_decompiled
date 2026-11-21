#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 D_801058F8;
extern StgEnt8 D_80105900[];
s16 Stg_near_move_speed(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80031824(u8 *rec);
extern s8 D_800B5320;
extern s32 D_80104840;
extern s32 D_801049C0;
extern s32 D_801049DC;
extern s32 D_80104A24;
extern s32 D_80104A28;
extern s32 D_80104A2C;
void func_8010005C(void);
void func_80100210(void);
s32 Sce_flag_test(u32 flag);
typedef void StgArgFn(s32 *);
typedef s32 StgArgFnR(s32 *);
extern s32 D_800989F8;
extern u32 D_80104DE4[];
extern u32 D_80104E24[];
void Stg_area_handler_run(void);
void func_80100354(s32 *h);
void func_8001DF10(void *);
extern u8 D_80105848[];
void func_8010035C(s32 *h);
void func_80100458(s32 *h);
extern u8 D_80105850[];
void func_80100460(s32 *h);
void func_801004AC(s32 *h);
void func_8010052C(s32 *h);
extern u8 D_80105858[];
void func_80100534(s32 *h);
void func_80100630(s32 *h);
void func_80100638(s32 *h);
void func_80100734(s32 *h);
extern u8 D_80105890[];
void func_8010073C(s32 *h);
void func_80100838(s32 *h);
void func_80100840(s32 *h);
extern u8 D_80105898[];
void func_8010093C(s32 *h);
void func_80100A38(s32 *h);
extern u8 D_801058C8[];
void func_80100B34(s32 *h);
extern u8 D_801058D0[];
void func_80100C30(s32 *h);
extern u8 D_801058D8[];
void func_80100D2C(s32 *h);
s32 Stg_flag_1FF_set(s32 *h);
extern u32 D_80105EBC[];
void Stg_near_actor_run(ObjHdr *hdr);
void Stg_near_actor_release(StgRec *rec);
extern u32 D_80105EEC[];
void Stg_idle_run(StgRec *obj);
extern u8 D_80105EFC[][16];
s32 func_8010383C(s32);
void Stg_idle_wait_start(StgRec *r);
s32 Stg_near_action_anim(s32);
void Stg_idle_wait(StgRec *r);
void Stg_idle_action_end(StgRec *r);
void Stg_idle_anim_wait(StgRec *r);
extern u32 D_80105F3C[];
void Stg_near_mode1_run(StgRec *obj);
void Stg_near_mode1_begin(StgRec *r);
extern u8 D_80105FA8[][16];
extern u8 D_80105F68[];
s32 Stg_near_walk_anim(u8);
extern u8 D_80105FC8[];
void Stg_near_mode1_pick(StgRec *r);
u8 Stg_player_in_front_box(StgRec *, s32, s32);
void Stg_near_mode1_walk(StgRec *r);
void Stg_near_mode1_wait(StgRec *hdr);
s32 func_80031D5C(s32, s32, s32);
void Stg_near_mode1_turn_around(StgRec *r);
void Stg_near_mode1_leg_end_turn(StgRec *r);
void Stg_near_mode1_action_start(StgRec *r);
void Stg_near_mode1_action_wait(StgRec *r);
void Stg_near_mode1_turn_home(StgRec *r);
void Stg_near_mode1_blocked_wait(StgRec *r);
void Stg_near_mode1_anim_wait(StgRec *r);
extern u32 D_80105FD8[];
void Stg_near_mode2_run(StgRec *obj);
void Stg_near_mode2_begin(StgRec *r);
extern u8 D_80106004[][16];
extern u8 D_80105FF4[];
void Stg_near_mode2_pick(StgRec *rec);
void Stg_near_mode2_wait(StgRec *hdr);
void Stg_near_mode2_turn_around(StgRec *r);
void Stg_near_mode2_blocked_wait(StgRec *r);
extern u32 D_80106034[];
void Stg_wander_run(StgRec *obj);
void Stg_wander_init(StgRec *r);
void Stg_wander_wait(StgRec *hdr);
void Stg_wander_circle(StgRec *r);
void Stg_wander_turn(StgRec *r);
void Stg_wander_turn_away(StgRec *r);
extern u32 D_801060A0[];
void Stg_near_mode4_run(StgRec *obj);
void func_80063BC8(s32, s32, s32, s32);
void Stg_near_mode4_face_begin(StgRec *obj);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void Stg_near_mode4_face_track(StgRec *obj);
void Stg_near_mode4_face_anim_wait(StgRec *r);
u8 Stg_near_face_skip_turn_back(StgRec *);
void Stg_near_mode4_face_end(StgRec *obj);
extern u32 D_801060B0[];
void Stg_near_mode5_run(StgRec *obj);
void Stg_near_mode5_face_begin(StgRec *obj);
void Stg_near_mode5_face_track(StgRec *obj);
void Stg_near_mode5_face_end(StgRec *obj);
extern u32 D_801060BC[];
void Stg_near_mode6_run(StgRec *obj);
void Stg_near_mode6_begin(StgRec *rec);
void Stg_near_mode6_behind_wait(StgRec *r);
void Stg_near_mode6_behind_end(StgRec *r);
extern u32 D_801060D4[];
void Stg_near_mode7_run(StgRec *obj);
u32 func_8003A13C(void);
void Stg_near_mode7_request_post(StgRec *r);
s32 Camera_move_end_scene_restore(void);
void Stg_near_mode7_face_track(StgRec *r);
void Stg_near_mode7_play_wait(StgRec *r);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void Stg_near_mode7_face_end(StgRec *r);
extern u32 D_801060E8[];
void Stg_near_mode8_run(StgRec *obj);
void Stg_near_mode8_face_begin(StgRec *r);
void Stg_near_mode8_face_track(StgRec *r);
void Stg_near_mode8_face_end(StgRec *r);
extern u32 D_800B5334;
void Stg_near_selected_mode_set(StgRec *r);
s32 func_8010383C(s32 code);
extern u8 D_80105E40[];
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_80032488(void *rec);
extern u32 D_801060F4[];
void func_80103984(ObjHdr *h);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *rec, s32 anim_id, s32 entry_idx);
s32 func_80048E6C(u8 *rec);
extern s32 D_801060F8;
void func_80103C28(StgRec *r);
extern u32 D_8010612C[];
void func_80103E70(ObjHdr *h);
void func_801043CC(StgRec *r);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
s32 func_80104490(StgRec *);
s32 func_801045C0(void);

/* Switch on f08, then func_80051B68(r, 1, -1, 0). Case 0: func_801043CC(r), f08 += 1. Case 1: when func_80104490(r) is non-zero, f08 += 1.
 * Case 2: turn = func_80031BEC(&pos, &Player_work.pos, f56, f64), f56 = (f56 + turn) & 0xFFF; when (s16)turn is 0 and func_8003A13C() is 0: func_80063BC8(&pos, 3, 0, func_801045C0()), func_800322A8(r, 8, 0), f09 = 0, f08 += 1.
 * Case 3: when D_800987B0[0] is 0: Camera_move_end_scene_restore(), f08 += 1. Case 4: when func_8003A13C() is 0: Player_work.fBD &= 0xBF, Player_work.f00 |= 2, f08 = 1. */
void func_80103F60(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (r->f08) {
    case 0:
        func_801043CC(r);
        r->f08 += 1;
        break;
    case 1:
        if (func_80104490(r) != 0) {
            r->f08 += 1;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            if (func_8003A13C() == 0) {
                func_80063BC8((s32)PS1_A(&r->pos), 3, 0, func_801045C0());
                func_800322A8((u8 *)r, 8, 0);
                r->f09 = 0;
                r->f08 += 1;
            }
        }
        break;
    case 3:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            r->f08 += 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)r, 1, -1, 0);
}

/* Same switch as func_80103F60 with differences: case 2 passes 1 as the last argument of func_80063BC8; case 3 waits for D_80098A58 to have no 0x08000000 mask instead of D_800987B0[0] == 0;
 * case 4 also sets f03 = 0 and calls func_8001DA8C(0x204). */
void func_801040E0(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (r->f08) {
    case 0:
        func_801043CC(r);
        r->f08 += 1;
        break;
    case 1:
        if (func_80104490(r) != 0) {
            r->f08 += 1;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = ((u16)r->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            if (func_8003A13C() == 0) {
                func_80063BC8((s32)PS1_A(&r->pos), 3, 0, 1);
                func_800322A8((u8 *)r, 8, 0);
                r->f09 = 0;
                r->f08 += 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            r->f08 += 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            r->f08 = 1;
            r->f03 = 0;
            func_8001DA8C(0x204);
        }
        break;
    }
    func_80051B68((u8 *)r, 1, -1, 0);
}

void func_8001E390(u32 which);
void func_8001E3F0(s32 which);
void func_8005C224(s32 value);
extern s16 D_80098A72;
extern s8 D_800C1B88;
void func_8001DCD0(u32 id);
extern s32 D_80106138;

/* Switch on f08, then func_80051B68(r, 1, -1, 0). Case 0: func_801043CC(r), f08 += 1. Case 1: when D_80098A72 is 0, f08 += 1.
 * Case 2: func_8005C224(0x7D0), func_80063BC8(&pos, 2, 0, 0x21), func_800322A8(r, 8, 0), f09 = 0, f08 += 1. Case 3: when D_80098A58 has no 0x08000000 mask: Camera_move_end_scene_restore(), f08 += 1.
 * Case 4: when func_8003A13C() is 0: Player_work.fBD &= 0xBF, Player_work.f00 |= 2, func_8001DA8C(0x223), (0x214) and (0x24C), func_8001E390(0x2E3), D_800C1B88 = 1, func_8001E3F0(0xA), f08 = 1, f03 = 0. */
void func_80104264(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (r->f08) {
    case 0:
        func_801043CC(r);
        r->f08 += 1;
        break;
    case 1:
        if (D_80098A72 == 0) {
            r->f08 += 1;
        }
        break;
    case 2:
        func_8005C224(0x7D0);
        func_80063BC8((s32)PS1_A(&r->pos), 2, 0, 0x21);
        func_800322A8((u8 *)r, 8, 0);
        r->f09 = 0;
        r->f08 += 1;
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            r->f08 += 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            func_8001DA8C(0x223);
            func_8001DA8C(0x214);
            func_8001DA8C(0x24C);
            func_8001E390(0x2E3);
            D_800C1B88 = 1;
            func_8001E3F0(0xA);
            r->f08 = 1;
            r->f03 = 0;
        }
        break;
    }
    func_80051B68((u8 *)r, 1, -1, 0);
}

/* Init: f56 = 0xC00; f54 = 0; f58 = 0; f64 = 0x80; f48, f46 and f44 = 0; f00 |= 2; func_8002F9C4(r, 0); f158 = 0x1D701D7; the word at f15C = 0x1D7; f15E = 0x4210; f78 = 0;
 * v = func_80048E6C(r): pos.y = (s16)v and f20 = v << 16; f6E, fB0 and fB2 = 0; f10 = the address of D_80106138; func_8001DCD0(0x223); func_800322A8(r, 0, 0); f09 = 0. */
void func_801043CC(StgRec *r) {
    s32 v;

    r->f56 = 0xC00;
    r->f54 = 0;
    r->f58 = 0;
    r->f64 = 0x80;
    r->f48 = 0;
    r->f46 = 0;
    r->f44 = 0;
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x1D701D7;
    STG_SET_SCALEZ_COLOUR(r, 0x1D7, 0);
    r->f15E = 0x4210;
    r->f78 = 0;
    v = func_80048E6C((u8 *)r);
    r->pos.y = v;
    r->f20 = (u32)v << 16;
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = (s32)PS1_A(&D_80106138);
    func_8001DCD0(0x223);
    func_800322A8((u8 *)r, 0, 0);
    r->f09 = 0;
}

extern s32 D_801061B0[4];
s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
/* The same function as st04's func_8010528C (identical asm: tools/families.py). */
s32 func_80104490(StgRec *r) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (D_800B5334 == PS1_A(r)) {
        pos = (SVECTOR *)&r->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        r->f64 = ((s16)func_80031BEC(pos, ppos, r->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC(pos, ppos, r->f56, 0x800) >> 3)
                                                                     : ((s16)func_80031BEC(pos, ppos, r->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_801061B0[0] = r->f180[0].vx;
        D_801061B0[1] = r->f180[0].vy - 0x20;
        D_801061B0[2] = r->f180[0].vz;
        Camera_move_start_scene_hold(D_801061B0, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&r->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

s32 func_80104798(void);
s32 func_801047D8(void);

/* Returns a code chosen by Sce_flag_test results, with flag writes on some paths.
 * Flag 0x222 clear: func_8001DA8C(0x222), returns 0x22. func_80104798() (low byte) 0: returns 0x23.
 * Flag 0x207 set: returns 0x24 when 0x223 is set too, otherwise continues below. Flag 0x207 clear: with 0x206 set, ret = 3 plus func_8001DA8C(0x24B) when 0x205 is clear, else 4, then func_8001DA8C(0x207) and (0x223) and returns ret;
 * with 0x206 clear, returns 2 when 0x204 is set, else func_8001DA8C(0x204) and (0x236), D_800C1B88 = 0, returns 1.
 * Continuing: func_801047D8() (low byte) 0 returns 0x23. Flag 0x211 clear: with 0x545 set, func_8001DCD0 on 0x20A..0x20E and 0x545, func_8001E390(0x2E7), func_8001E3F0(9), func_8001DA8C on 0x211, 0x223 and 0x568, returns 9; with 0x545 clear, func_8001DA8C(0x209), returns 6.
 * Flag 0x211 set: returns 0xB when 0x223 is set; otherwise returns 0xB when 0x214 and 0x223 are both set, else 0x23. */
s32 func_801045C0(void) {
    s32 ret;

    ret = 0x23;
    if (Sce_flag_test(0x222U) == 0) {
        func_8001DA8C(0x222U);
        return 0x22;
    }
    /* the callee returns a byte: the mask is kept (dropping it changes 10 lines, 472 -> 468 bytes) */
    if ((func_80104798() & 0xFF) == 0) {
        return 0x23;
    }
    if (Sce_flag_test(0x207U) != 0) {
        if (Sce_flag_test(0x223U) != 0) {
            return 0x24;
        }
    } else {
        if (Sce_flag_test(0x206U) != 0) {
            if (Sce_flag_test(0x205U) == 0) {
                ret = 3;
                func_8001DA8C(0x24BU);
            } else {
                ret = 4;
            }
            func_8001DA8C(0x207U);
            func_8001DA8C(0x223U);
            return ret;
        }
        if (Sce_flag_test(0x204U) != 0) {
            return 2;
        }
        func_8001DA8C(0x204U);
        func_8001DA8C(0x236U);
        D_800C1B88 = 0;
        return 1;
    }
    /* byte result masked as in the original (plain form: 10 differing lines, 472 -> 468 bytes) */
    if ((func_801047D8() & 0xFF) == 0) {
        return 0x23;
    }
    if (Sce_flag_test(0x211U) != 0) {
        if (Sce_flag_test(0x223U) != 0) {
            return 0xB;
        }
    } else {
        if (Sce_flag_test(0x545U) != 0) {
            func_8001DCD0(0x20AU);
            func_8001DCD0(0x20BU);
            func_8001DCD0(0x20CU);
            func_8001DCD0(0x20DU);
            func_8001DCD0(0x20EU);
            func_8001DCD0(0x545U);
            func_8001E390(0x2E7);
            func_8001E3F0(9);
            func_8001DA8C(0x211U);
            func_8001DA8C(0x223U);
            func_8001DA8C(0x568U);
            return 9;
        }
        func_8001DA8C(0x209U);
        return 6;
    }
    if (Sce_flag_test(0x214U) != 0) {
        if (Sce_flag_test(0x223U) != 0) {
            ret = 0xB;
        }
    }
    return ret;
}

s32 func_8003B2D4(s32 stage, s32 rec);

/* When Sce_flag_test(0x1E) is non-zero: returns func_8003B2D4(6, 0x120) == 3; otherwise 0. */
s32 func_80104798(void) {
    if (Sce_flag_test(0x1E) != 0) {
        return func_8003B2D4(6, 0x120) == 3;
    }
    return 0;
}

/* When Sce_flag_test(0x27) is non-zero: returns func_8003B2D4(5, 0x26) == 3; otherwise 0. */
s32 func_801047D8(void) {
    if (Sce_flag_test(0x27) != 0) {
        return func_8003B2D4(5, 0x26) == 3;
    }
    return 0;
}
