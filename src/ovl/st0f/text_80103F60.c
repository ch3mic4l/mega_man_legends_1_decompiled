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
s16 func_8010388C(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80031824(u8 *arg0);
extern s8 D_800B5320;
extern s32 D_80104840;
extern s32 D_801049C0;
extern s32 D_801049DC;
extern s32 D_80104A24;
extern s32 D_80104A28;
extern s32 D_80104A2C;
void func_8010005C(void);
void func_80100210(void);
s32 Sce_flag_test(u32 arg0);
typedef void StgArgFn(s32 *);
typedef s32 StgArgFnR(s32 *);
extern s32 D_800989F8;
extern u32 D_80104DE4[];
extern u32 D_80104E24[];
void func_8010025C(void);
void func_80100354(s32 *arg0);
void func_8001DF10(void *);
extern u8 D_80105848[];
void func_8010035C(s32 *h);
void func_80100458(s32 *arg0);
extern u8 D_80105850[];
void func_80100460(s32 *h);
void func_801004AC(s32 *h);
void func_8010052C(s32 *arg0);
extern u8 D_80105858[];
void func_80100534(s32 *h);
void func_80100630(s32 *arg0);
void func_80100638(s32 *h);
void func_80100734(s32 *arg0);
extern u8 D_80105890[];
void func_8010073C(s32 *h);
void func_80100838(s32 *arg0);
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
s32 func_80100F54(s32 *h);
extern u32 D_80105EBC[];
void func_80100F74(ObjHdr *arg0);
void func_8010132C(StgRec *arg0);
extern u32 D_80105EEC[];
void func_8010134C(StgRec *arg0);
extern u8 D_80105EFC[][16];
s32 func_8010383C(s32);
void func_80101388(StgRec *arg0);
s32 func_8010379C(s32);
void func_801013F8(StgRec *arg0);
void func_8010146C(StgRec *arg0);
void func_801014D4(StgRec *arg0);
extern u32 D_80105F3C[];
void func_801014F0(StgRec *arg0);
void func_8010152C(StgRec *arg0);
extern u8 D_80105FA8[][16];
extern u8 D_80105F68[];
s32 func_8010384C(u8);
extern u8 D_80105FC8[];
void func_80101584(StgRec *arg0);
u8 func_801038DC(StgRec *, s32, s32);
void func_801016E8(StgRec *arg0);
void func_801017CC(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_801017F4(StgRec *arg0);
void func_80101870(StgRec *arg0);
void func_801018EC(StgRec *arg0);
void func_80101950(StgRec *arg0);
void func_80101A38(StgRec *arg0);
void func_80101AF4(StgRec *arg0);
void func_80101B98(StgRec *arg0);
extern u32 D_80105FD8[];
void func_80101BDC(StgRec *arg0);
void func_80101C18(StgRec *arg0);
extern u8 D_80106004[][16];
extern u8 D_80105FF4[];
void func_80101C4C(StgRec *arg0);
void func_801020BC(StgRec *arg0);
void func_801020E4(StgRec *arg0);
void func_8010218C(StgRec *arg0);
extern u32 D_80106034[];
void func_80102218(StgRec *arg0);
void func_80102254(StgRec *arg0);
void func_80102678(StgRec *arg0);
void func_801026A0(StgRec *arg0);
void func_80102748(StgRec *arg0);
void func_801027AC(StgRec *arg0);
extern u32 D_801060A0[];
void func_801027FC(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80102838(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80102924(StgRec *arg0);
void func_801029F8(StgRec *arg0);
u8 func_80102A9C(StgRec *);
void func_80102B20(StgRec *arg0);
extern u32 D_801060B0[];
void func_80102BE4(StgRec *arg0);
void func_80102C20(StgRec *arg0);
void func_80102D0C(StgRec *arg0);
void func_80102DE0(StgRec *arg0);
extern u32 D_801060BC[];
void func_80102EA4(StgRec *arg0);
void func_80102EE0(StgRec *arg0);
void func_80103034(StgRec *arg0);
void func_80103084(StgRec *arg0);
extern u32 D_801060D4[];
void func_801030E8(StgRec *arg0);
u32 func_8003A13C(void);
void func_80103284(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_8010330C(StgRec *arg0);
void func_801033C4(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010341C(StgRec *arg0);
extern u32 D_801060E8[];
void func_801034F0(StgRec *arg0);
void func_8010352C(StgRec *arg0);
void func_80103614(StgRec *arg0);
void func_80103694(StgRec *arg0);
extern u32 D_800B5334;
void func_80103734(StgRec *arg0);
s32 func_8010379C(s32 arg0);
s32 func_8010383C(s32 arg0);
s32 func_8010384C(u8 arg0);
extern u8 D_80105E40[];
s16 func_8010388C(StgRec *arg0, s32 arg1);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_80032488(void *rec);
extern u32 D_801060F4[];
void func_80103984(ObjHdr *h);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
s32 func_80048E6C(u8 *arg0);
extern s32 D_801060F8;
void func_80103C28(StgRec *arg0);
extern u32 D_8010612C[];
void func_80103E70(ObjHdr *h);
void func_801043CC(StgRec *arg0);
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
s32 func_80104490(StgRec *);
s32 func_801045C0(void);

/* Switch on f08, then func_80051B68(arg0, 1, -1, 0). Case 0: func_801043CC(arg0), f08 += 1. Case 1: when func_80104490(arg0) is non-zero, f08 += 1.
 * Case 2: turn = func_80031BEC(&pos, &Player_work.pos, f56, f64), f56 = (f56 + turn) & 0xFFF; when (s16)turn is 0 and func_8003A13C() is 0: func_80063BC8(&pos, 3, 0, func_801045C0()), func_800322A8(arg0, 8, 0), f09 = 0, f08 += 1.
 * Case 3: when D_800987B0[0] is 0: Camera_move_end_scene_restore(), f08 += 1. Case 4: when func_8003A13C() is 0: Player_work.fBD &= 0xBF, Player_work.f00 |= 2, f08 = 1. */
void func_80103F60(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (arg0->f08) {
    case 0:
        func_801043CC(arg0);
        arg0->f08 += 1;
        break;
    case 1:
        if (func_80104490(arg0) != 0) {
            arg0->f08 += 1;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f64);
        arg0->f56 = ((u16)arg0->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            if (func_8003A13C() == 0) {
                func_80063BC8((s32)PS1_A(&arg0->pos), 3, 0, func_801045C0());
                func_800322A8((u8 *)arg0, 8, 0);
                arg0->f09 = 0;
                arg0->f08 += 1;
            }
        }
        break;
    case 3:
        if (D_800987B0[0] == 0) {
            Camera_move_end_scene_restore();
            arg0->f08 += 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            arg0->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
}

/* Same switch as func_80103F60 with differences: case 2 passes 1 as the last argument of func_80063BC8; case 3 waits for D_80098A58 to have no 0x08000000 mask instead of D_800987B0[0] == 0;
 * case 4 also sets f03 = 0 and calls func_8001DA8C(0x204). */
void func_801040E0(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (arg0->f08) {
    case 0:
        func_801043CC(arg0);
        arg0->f08 += 1;
        break;
    case 1:
        if (func_80104490(arg0) != 0) {
            arg0->f08 += 1;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f64);
        arg0->f56 = ((u16)arg0->f56 + turn) & 0xFFF;
        if ((s16)turn == 0) {
            if (func_8003A13C() == 0) {
                func_80063BC8((s32)PS1_A(&arg0->pos), 3, 0, 1);
                func_800322A8((u8 *)arg0, 8, 0);
                arg0->f09 = 0;
                arg0->f08 += 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            arg0->f08 += 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            arg0->f08 = 1;
            arg0->f03 = 0;
            func_8001DA8C(0x204);
        }
        break;
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
}

void func_8001E390(u32 which);
void func_8001E3F0(s32 which);
void func_8005C224(s32 value);
extern s16 D_80098A72;
extern s8 D_800C1B88;
void func_8001DCD0(u32 arg0);
extern s32 D_80106138;

/* Switch on f08, then func_80051B68(arg0, 1, -1, 0). Case 0: func_801043CC(arg0), f08 += 1. Case 1: when D_80098A72 is 0, f08 += 1.
 * Case 2: func_8005C224(0x7D0), func_80063BC8(&pos, 2, 0, 0x21), func_800322A8(arg0, 8, 0), f09 = 0, f08 += 1. Case 3: when D_80098A58 has no 0x08000000 mask: Camera_move_end_scene_restore(), f08 += 1.
 * Case 4: when func_8003A13C() is 0: Player_work.fBD &= 0xBF, Player_work.f00 |= 2, func_8001DA8C(0x223), (0x214) and (0x24C), func_8001E390(0x2E3), D_800C1B88 = 1, func_8001E3F0(0xA), f08 = 1, f03 = 0. */
void func_80104264(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f08) {
    case 0:
        func_801043CC(arg0);
        arg0->f08 += 1;
        break;
    case 1:
        if (D_80098A72 == 0) {
            arg0->f08 += 1;
        }
        break;
    case 2:
        func_8005C224(0x7D0);
        func_80063BC8((s32)PS1_A(&arg0->pos), 2, 0, 0x21);
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->f09 = 0;
        arg0->f08 += 1;
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            arg0->f08 += 1;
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
            arg0->f08 = 1;
            arg0->f03 = 0;
        }
        break;
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
}

/* Init: f56 = 0xC00; f54 = 0; f58 = 0; f64 = 0x80; f48, f46 and f44 = 0; f00 |= 2; func_8002F9C4(arg0, 0); f158 = 0x1D701D7; the word at f15C = 0x1D7; f15E = 0x4210; f78 = 0;
 * v = func_80048E6C(arg0): pos.y = (s16)v and f20 = v << 16; f6E, fB0 and fB2 = 0; f10 = the address of D_80106138; func_8001DCD0(0x223); func_800322A8(arg0, 0, 0); f09 = 0. */
void func_801043CC(StgRec *arg0) {
    s32 temp_v0;

    arg0->f56 = 0xC00;
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x80;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x1D701D7;
    *(u32 *)&arg0->f15C = 0x1D7;
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = (s16)temp_v0;
    arg0->f20 = (u32)temp_v0 << 16;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f10 = (s32)PS1_A(&D_80106138);
    func_8001DCD0(0x223);
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f09 = 0;
}

extern s32 D_801061B0[4];
s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern s32 D_800A396C;
void Camera_move_start_scene_hold(s32 *, s32, s32, s32);
/* The same function as st04's func_8010528C (identical asm: tools/families.py). */
s32 func_80104490(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (D_800B5334 == PS1_A(arg0)) {
        pos = (SVECTOR *)&arg0->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        arg0->f64 = ((s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) >> 3)
                                                                     : ((s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_801061B0[0] = arg0->f180[0].vx;
        D_801061B0[1] = arg0->f180[0].vy - 0x20;
        D_801061B0[2] = arg0->f180[0].vz;
        Camera_move_start_scene_hold(D_801061B0, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&arg0->pos) + 0x800, D_800A396C);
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

s32 func_8003B2D4(s32 arg0, s32 arg1);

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
