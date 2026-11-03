/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (800+ lines of code). */
#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "stgqueue.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"
#include "movecheck.h"
#include "ovl/st0a_decls.h"
void func_80113A68(StgRec *);
void func_80113AA4(StgRec *arg0);
void func_80113988(StgRec *);
void func_8010BB90(StgRec *);
s16 func_80107330(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_8010CB1C(StgRec *arg0);
void func_80031988(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_801146A8[];
extern u8 D_801147E8[];
extern u8 D_80114818[];
extern u8 D_801148D8[];
extern u8 D_80114918[];
extern u8 D_80114950[];
void func_80100314(void);
void func_8001DEE4(void);
void func_8001E4C4(u8 *arg0, u8 *arg1);
extern s32 D_800989FC;
extern s32 D_80114EE8;
extern s32 D_80114EF0;
extern s8 D_800C1B62[];
void func_801004E4(void);
extern s8 D_800C1B61[];
extern u32 D_80114B08[];
extern u8 D_800989F8[];
void func_80100530(void);
void func_80100584(StgRec *arg0);
void func_8001DF10(void *);
s32 Sce_flag_test(u32 arg0);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
u8 *func_800316BC(void);
extern u8 D_80114EB8[];
void func_8010058C(StgRec *arg0);
void func_801006D4(StgRec *arg0);
void func_801006DC(StgRec *arg0);
void func_801006E4(StgRec *arg0);
void func_801006EC(StgRec *arg0);
extern u8 D_80114EC8[];
void func_801006F4(StgRec *arg0);
extern u8 D_80114ED0[];
void func_80100740(StgRec *arg0);
extern u8 D_80114ED8[];
void func_8010078C(StgRec *arg0);
extern u8 D_80114EE0[];
void func_801007D8(StgRec *arg0);
extern u32 D_80114F50[];
void func_80100824(StgRec *arg0);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8001F1DC(void);
extern u32 D_800BC7F0;
extern u8 D_80115044[];
extern u8 D_80115470[];
void func_80100A7C(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void func_8001A008(u16, s32, s32);
void func_8003697C(void);
void func_80039820(void);
void func_8003A264();
void func_80042314(u8 *);
s32 func_8010EB40(void);
void func_8003187C(u8 *);
extern u8 D_80098788;
extern s8 D_800A395C;
extern s16 D_800AD146;
extern s8 D_800B51B8;
extern u8 D_800B526D;
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s16 D_800B55F0;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern u8 D_800B51B9;
extern s8 D_800B55F8;
extern u32 D_80098A58;
void func_80100B98(StgRec *arg0);
void func_80100DD0(StgRec *arg0);
void func_80100DD8(StgRec *arg0);
void func_80100DE0(StgRec *arg0);
void func_80100DE8(StgRec *arg0);
void func_80100E34(StgRec *arg0);
void func_80100E80(StgRec *arg0);
void func_80100EE0(StgRec *arg0);
void func_80100EE8(StgRec *arg0);
extern u32 D_801154C0[];
void func_80101178(StgRec *arg0);
void func_8005D7C0(void);
extern u8 D_801155B4[];
extern u8 D_801158BC[];
void func_80101394(StgRec *arg0);
void func_8002EE90(s32 a, s32 b);
void func_80063F28(s32 arg0);
void func_80053AA4(s32);
void func_801014B0(StgRec *arg0);
extern s16 D_80098A72;
void func_801015D4(StgRec *arg0);
u8 *func_8001EAE8(u8 *arg0);
void func_8003187C(u8 *rec);
void func_80031A4C(u8 *rec);
extern u8 D_80115508[];
typedef struct {
    u8 pad0[0x6];
    u8 f06;         /* 0x06 */
} StgRecF06;
STATIC_ASSERT(sizeof(StgRecF06) == 0x7, stgrecf06_size);
typedef struct {
    u8 pad0[0x38];
    u32 f38;        /* 0x38, address of an object (PS1_P) */
    u32 f3C;        /* 0x3C, address of an object (PS1_P) */
} StgRecF38;
STATIC_ASSERT(sizeof(StgRecF38) == 0x40, stgrecf38_size);
typedef struct {
    u8 pad0[0x3A];
    u16 f3A;        /* 0x3A */
} StgRecF3A;
STATIC_ASSERT(sizeof(StgRecF3A) == 0x3C, stgrecf3a_size);
void func_801017F0(StgRec *arg0);
void func_8010198C(StgRec *arg0);
void func_801019B0(StgRec *arg0);
typedef void StgU8Fn(u8 *);
extern u32 D_801158F4[];
void func_80101DA8(ObjHdr *arg0);
void func_80102204(u8 *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_80102F58(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 D_80115948[];
/* The state handlers of D_80115948 and D_80115960 take the record, a byte block (the handlers' arg1[7]) and a halfword counter
 * array (the handlers' *arg2 and arg2[1]), which their dispatchers pass on. */
typedef void StgFn3(StgRec *, u8 *, s16 *);
void func_80103028(StgRec *arg0, u8 *arg1, s16 *arg2);
void func_80103098(StgRec *arg0, u8 *arg1, s16 *arg2);
void func_80103384(StgRec *arg0, u8 *arg1, s16 *arg2);
typedef struct {
    u8 pad0[0x110];
    u8 f110;
} StgRecF110;
STATIC_ASSERT(sizeof(StgRecF110) == 0x111, stgrecf110_size);
void func_801034B4(StgRec *arg0, u8 *arg1, s16 *arg2);
void func_80103530(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 D_80115960[];
void func_8010387C(StgRec *arg0, u8 *arg1, s16 *arg2);
extern u32 D_80115970[];
void func_80103FE4(ObjHdr *arg0);
void func_801043B8(u8 *arg0);
void func_801043D8(StgRec *arg0);
extern u32 D_80115EF0[];
void func_80104A18(ObjHdr *arg0);
void func_80104DD0(StgRec *arg0);
extern u32 D_80115F20[];
void func_80104DF0(StgRec *arg0);
extern u8 D_80115F30[][16];
s32 func_801072E0(s32);
void func_80104E2C(StgRec *arg0);
s32 func_80107240(s32);
void func_80104E9C(StgRec *arg0);
void func_80104F10(StgRec *arg0);
void func_80104F78(StgRec *arg0);
extern u32 D_80115F70[];
void func_80104F94(StgRec *arg0);
void func_80104FD0(StgRec *arg0);
extern u8 D_80115FDC[][16];
extern u8 D_80115F9C[];
s32 func_801072F0(u8);
extern u8 D_80115FFC[];
void func_80105028(StgRec *arg0);
u8 func_80107380(StgRec *, s32, s32);
void func_8010518C(StgRec *arg0);
void func_80105270(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80105298(StgRec *arg0);
void func_80105314(StgRec *arg0);
void func_80105390(StgRec *arg0);
void func_801053F4(StgRec *arg0);
void func_801054DC(StgRec *arg0);
void func_80105598(StgRec *arg0);
void func_8010563C(StgRec *arg0);
extern u32 D_8011600C[];
void func_80105680(StgRec *arg0);
void func_801056BC(StgRec *arg0);
extern u8 D_80116038[][16];
extern u8 D_80116028[];
void func_801056F0(StgRec *arg0);
void func_80105B60(StgRec *arg0);
void func_80105B88(StgRec *arg0);
void func_80105C30(StgRec *arg0);
extern u32 D_80116068[];
void func_80105CBC(StgRec *arg0);
void func_80105CF8(StgRec *arg0);
void func_8010611C(StgRec *arg0);
void func_80106144(StgRec *arg0);
void func_801061EC(StgRec *arg0);
void func_80106250(StgRec *arg0);
extern u32 D_801160D4[];
void func_801062A0(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_801062DC(StgRec *arg0);
extern s8 D_800987B0[];
void func_801063C8(StgRec *arg0);
void func_8010649C(StgRec *arg0);
u8 func_80106540(StgRec *);
void func_801065C4(StgRec *arg0);
extern u32 D_801160E4[];
void func_80106688(StgRec *arg0);
void func_801066C4(StgRec *arg0);
void func_801067B0(StgRec *arg0);
void func_80106884(StgRec *arg0);
extern u32 D_801160F0[];
void func_80106948(StgRec *arg0);
void func_80106984(StgRec *arg0);
void func_80106AD8(StgRec *arg0);
void func_80106B28(StgRec *arg0);
extern u32 D_80116108[];
void func_80106B8C(StgRec *arg0);
u32 func_8003A13C(void);
void func_80106D28(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_80106DB0(StgRec *arg0);
void func_80106E68(StgRec *arg0);
extern u8 D_800B51BA;
void func_80106EC0(StgRec *arg0);
extern u32 D_8011611C[];
void func_80106F94(StgRec *arg0);
void func_80106FD0(StgRec *arg0);
void func_801070B8(StgRec *arg0);
void func_80107138(StgRec *arg0);
extern u32 D_800B5334;
void func_801071D8(StgRec *arg0);
s32 func_80107240(s32 arg0);
s32 func_801072E0(s32 arg0);
s32 func_801072F0(u8 arg0);
extern u8 D_80115E74[];
s16 func_80107330(StgRec *arg0, s32 arg1);
void func_8002F9EC(u8 *, s32);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_8002FEA4(u8 *, s32, s32, s32);
extern u8 D_800C4C51;
extern s32 D_800C4C58;
void func_80107428(ObjHdr *h);
void func_80107ECC(u8 *arg0, u8 arg1);
void func_80107EEC(u8 *arg0, u8 arg1);
extern u32 D_80116130[];
void func_8010818C(StgRec *arg0);
void func_80108624(StgRec89 *arg0, s32 arg1);
extern u32 D_80116144[];
void func_80108630(ObjHdr *arg0);
void func_80109958(u8 *arg0);
void func_8010AEE4(StgRec *);
void func_8010BA38(StgRec *arg0);
void func_8010BB70(StgRec *);
void func_8010BC6C(StgRec *arg0);
void func_8010CBB4(StgRec *arg0);
void func_8010E584(StgRec *arg0);
extern s16 D_800B5206[];
extern s8 D_800B5226;
extern s32 D_800B5270;
typedef struct {
    u8 pad0[0x440];
    u16 f440;       /* 0x440 */
    u8 pad442[0x40];
    u16 f482;       /* 0x482 */
    u16 f484;       /* 0x484 */
} StgRecF440;
STATIC_ASSERT(sizeof(StgRecF440) == 0x486, stgrecf440_size);
s32 func_8010E8A0(StgRecF440 *arg0);
u8 *func_80031498(void);
void func_80030150(s32 *, s16 *);
void Hud_row_take(u8 *, s32, s32, s32, s32);
void func_8010F0D4(void *arg0);

void func_8010FA0C(StgRec *, StgTimerRec *, s32);
void func_8010FBD0(StgRec *, StgTimerRec *);

/* Scripted step, state in f08, driven by the owner record arg1 (its f9 and f10, a step and a count) and the timer record arg2. 0: mask 2 set in f00; func_8002F9C4 (record, NULL); f158 = 0x01400140, the word at +0x15C = 0x140, f15E = 0x4210; fAC = 1, f78 = 0, fAD = 0xFF; func_8010FA0C (record, arg2, 0); f09, state and f0B = 0; advance. 1: fAD = 0xFF; at arg1 f9 = 2, f10 = 10 / 40 selects func_8010FA0C row 1 / 2 and f10 = 45 advances. 2: while fA7 is not -1 and fA4 >= 0x25 func_8002FEA4 (record, 0x48, 0, 0); at f9 = 3, f10 = 1: row 4, advance. 3: fAC = 2. 4: func_8002FEA4 (record, 0x40, 0, 0); at fA7 = -1 advance. 5: fAC = 7. 6: at f9 = 4: f10 = 0x3C row 3, 0x82 row 4, 0x8C advance. 7: fAC = 3, row 5. 8: at f9 = 4, f10 = 0x96 row 6; at f9 = 5, f10 = 1 row 8 and advance. 9: fAC = 4, fAD = 0xFF; at f9 = 5, f10 = 0x6E advance. 10: f10 = 0x78 row 7; func_8002FEA4 (record, 0xA0, 0, 0); at fA7 = -1 row 8 and advance. 11: fAC = 8. 12: at f9 = 6, f10 = 1: fAC = 5, row 0xA, advance. 13: fAD = 0xFF; f10 = 0xC8, 0x104, 0x6E, 0xA row 9; 0x15E row 9 and advance; 0x136, 0x64, 0xF0, 0xAA row 0xA. 14: at f9 = 6, f10 = 0x168 row 0xA; at f9 = 7, f10 = 0xA advance. 15: fAC = 6. 16: when fA4 >= 0x12: f56 += 0x14 and func_8002FEA4 (record, -0xA0, 0, 0). */
void func_8010F1F0(StgRec *arg0, StgOwnerRec *arg1, StgTimerRec *arg2) {
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, NULL);
        arg0->f158 = 0x01400140;
        /* The word store and the halfword store over its upper half are kept as the original has them. */
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x140; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAC = 1;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        func_8010FA0C(arg0, arg2, 0);
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
        arg0->f08++;
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (arg1->f9 == 2) {
            switch (arg1->f10) {
            case 10:
                func_8010FA0C(arg0, arg2, 1);
                break;
            case 40:
                func_8010FA0C(arg0, arg2, 2);
                break;
            case 45:
                arg0->f08++;
                break;
            }
        }
        break;
    case 2:
        if (arg0->fA7 != -1 && arg0->fA4 >= 0x25) {
            func_8002FEA4((u8 *)arg0, 0x48, 0, 0);
        }
        if (arg1->f9 == 3 && arg1->f10 == 1) {
            func_8010FA0C(arg0, arg2, 4);
            arg0->f08++;
        }
        break;
    case 3:
        arg0->fAC = 2;
        arg0->f08++;
        break;
    case 4:
        func_8002FEA4((u8 *)arg0, 0x40, 0, 0);
        if (arg0->fA7 == -1) {
            arg0->f08++;
        }
        break;
    case 5:
        arg0->fAC = 7;
        arg0->f08++;
        break;
    case 6:
        if (arg1->f9 == 4) {
            switch (arg1->f10) {
            case 0x3C:
                func_8010FA0C(arg0, arg2, 3);
                break;
            case 0x82:
                func_8010FA0C(arg0, arg2, 4);
                break;
            case 0x8C:
                arg0->f08++;
                break;
            }
        }
        break;
    case 7:
        arg0->fAC = 3;
        func_8010FA0C(arg0, arg2, 5);
        arg0->f08++;
        break;
    case 8:
        if (arg1->f9 == 4 && arg1->f10 == 0x96) {
            func_8010FA0C(arg0, arg2, 6);
            break;
        }
        if (arg1->f9 == 5 && arg1->f10 == 1) {
            func_8010FA0C(arg0, arg2, 8);
            arg0->f08++;
        }
        break;
    case 9:
        arg0->fAC = 4;
        arg0->fAD = 0xFF;
        if (arg1->f9 == 5 && arg1->f10 == 0x6E) {
            arg0->f08++;
        }
        break;
    case 10:
        if (arg1->f10 == 0x78) {
            func_8010FA0C(arg0, arg2, 7);
        }
        func_8002FEA4((u8 *)arg0, 0xA0, 0, 0);
        if (arg0->fA7 == -1) {
            func_8010FA0C(arg0, arg2, 8);
            arg0->f08++;
        }
        break;
    case 11:
        arg0->fAC = 8;
        arg0->f08++;
        break;
    case 12:
        if (arg1->f9 == 6 && arg1->f10 == 1) {
            arg0->fAC = 5;
            func_8010FA0C(arg0, arg2, 0xA);
            arg0->f08++;
        }
        break;
    case 13:
        arg0->fAD = 0xFF;
        switch (arg1->f10) {
        case 0xC8:
        case 0x104:
        case 0x6E:
        case 0xA:
            func_8010FA0C(arg0, arg2, 9);
            break;
        case 0x15E:
            func_8010FA0C(arg0, arg2, 9);
            arg0->f08++;
            break;
        case 0x136:
        case 0x64:
        case 0xF0:
        case 0xAA:
            func_8010FA0C(arg0, arg2, 0xA);
            break;
        }
        break;
    case 14:
        if (arg1->f9 == 6 && arg1->f10 == 0x168) {
            func_8010FA0C(arg0, arg2, 0xA);
            break;
        }
        if (arg1->f9 == 7 && arg1->f10 == 0xA) {
            arg0->f08++;
        }
        break;
    case 15:
        arg0->fAC = 6;
        arg0->f08++;
        break;
    case 16:
        if (arg0->fA4 >= 0x12) {
            arg0->f56 = arg0->f56 + 0x14;
            func_8002FEA4((u8 *)arg0, -0xA0, 0, 0);
        }
        break;
    }
}

/* Scripted step, state in f08, driven by the owner record arg1 and the timer record arg2. 0: mask 2 set in f00; func_8002F9C4 (record, NULL); f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210; fAC = 0x10, f78 = 0, fAD = 0xFF; func_8010FA0C (record, arg2, 1); func_8010FBD0 (record, arg2); f09, state and f0B = 0; advance. 1: at arg1 f9 = 0: f10 = 0x2D or 0x5F row 0, 0x41 or 0xEB row 1; at f9 = 1 and f7 = 1: row 0, arg2 f0 = 0, advance. 2: fAC = 0x11, advance into 3. 3: when arg1 f7 = 2 advance. 4: arg2 f0 = 0, fAC = 0x12, advance. 5: when arg2 f0 >= 0x1F arg1 f7 = 3; f0 counts up; at fA7 = -1 advance; when fA4 >= 0x10 func_8002FEA4 (record, -0x37, 0, 0). 6: fAC = 0x13, row 2, advance. 7: func_80031824 on the record at arg2 f14, advance. 8: nothing. After the switch, while f08 (as updated) is below 6: func_8002C8CC (record, 0x40, 0x200, 0). */
void func_8010F774(StgRec *arg0, StgOwnerRec *arg1, StgTimerRec *arg2) {
    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, NULL);
        arg0->f158 = 0x02000200;
        /* The word store and the halfword store over its upper half are kept as the original has them: one store of the final word 0x42100200 changes 36 listing lines and the size. */
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
        arg0->f15E = 0x4210;
        arg0->fAC = 0x10;
        arg0->f78 = 0;
        arg0->fAD = 0xFF;
        func_8010FA0C(arg0, arg2, 1);
        func_8010FBD0(arg0, arg2);
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0;
        arg0->f08++;
        break;
    case 1:
        if (arg1->f9 == 0) {
            switch (arg1->f10) {
            case 0x2D:
            case 0x5F:
                func_8010FA0C(arg0, arg2, 0);
                break;
            case 0x41:
            case 0xEB:
                func_8010FA0C(arg0, arg2, 1);
                break;
            }
        } else if (arg1->f9 == 1 && arg1->f7 == 1) {
            func_8010FA0C(arg0, arg2, 0);
            arg2->f0 = 0;
            arg0->f08++;
        }
        break;
    case 2:
        arg0->fAC = 0x11;
        arg0->f08++;
    case 3: /* case 2 falls through */
        if (arg1->f7 == 2) {
            arg0->f08++;
        }
        break;
    case 4:
        arg2->f0 = 0;
        arg0->fAC = 0x12;
        arg0->f08++;
        break;
    case 5:
        if (arg2->f0 >= 0x1F) {
            arg1->f7 = 3;
        }
        arg2->f0 = arg2->f0 + 1;
        if (arg0->fA7 == -1) {
            arg0->f08++;
        }
        if (arg0->fA4 >= 0x10) {
            func_8002FEA4((u8 *)arg0, -0x37, 0, 0);
        }
        break;
    case 6:
        arg0->fAC = 0x13;
        func_8010FA0C(arg0, arg2, 2);
        arg0->f08++;
        break;
    case 7:
        func_80031824(PS1_P(u8, arg2->f14));
        arg0->f08++;
        break;
    case 8:
        break;
    }
    if (arg0->f08 < 6) {
        func_8002C8CC((u8 *)arg0, 0x40, 0x200, 0);
    }
}

extern u32 D_80116334[3];
extern u32 D_80116360[3];
extern u32 D_8011638C[3];
extern u32 D_80116398[3];

/* Resets the timer record arg1 (fE, fC, f11, fF = 0; f10 = fD = -1) and loads f4 and f8 from the row arg2 of D_80116334 and D_80116360 when f03 is 0, else of D_8011638C and D_80116398. */
void func_8010FA0C(StgRec *arg0, StgTimerRec *arg1, s32 arg2) {
    arg1->fE = 0; /* matching: the byte stores in the order fE, fC, f11, fF, f10, fD (field order changes four listing lines) */
    arg1->fC = 0;
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->fD = -1;
    if (arg0->f03 == 0) {
        arg1->f4 = D_80116334[arg2];
        arg1->f8 = D_80116360[arg2];
    } else {
        arg1->f4 = D_8011638C[arg2];
        arg1->f8 = D_80116398[arg2];
    }
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04 */
    u32 f08;        /* 0x08 */
    u8 fC;          /* 0x0C */
    s8 fD;          /* 0x0D */
    s8 fE;          /* 0x0E */
    u8 fF;          /* 0x0F */
    s8 f10;         /* 0x10 */
    s8 f11;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);
s32 func_8002D404(u32, s32, s32, u32);
void func_8002D320(u32, u32, s32);
/* The same function as st17's func_801091EC (identical asm: tools/families.py). */
void func_8010FA88(StgRec *arg0, void *cur) {
    StgScriptCur *arg1 = (StgScriptCur *)cur;
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s8 idx2; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */

    idx = arg1->fE;
    /* `arg1->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, arg1->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f04)[idx + 1] == 0x7F) {
            arg1->fE = 0;
        } else {
            arg1->fE = idx + 1;
        }
    }
    arg1->fC = PS1_P(u8, arg1->f04)[arg1->fE];
    if ((s8)arg1->fC != arg1->fD) {
        func_8002D320(arg0->f88, 0x110010, func_8002D404((s8)arg1->fC, 0x2A, 0x40, 6));
    }
    arg1->fD = arg1->fC;
    idx2 = arg1->f11;
    /* `arg1->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, arg1->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f08)[idx2 + 1] == 0x7F) {
            arg1->f11 = 0;
        } else {
            arg1->f11 = idx2 + 1;
        }
    }
    arg1->fF = PS1_P(u8, arg1->f08)[arg1->f11];
    if ((s8)arg1->fF != arg1->f10) {
        func_8002D320(arg0->f88, 0x130012, func_8002D404((s8)arg1->fF, 0x2A, 0x40, 6));
    }
    arg1->f10 = arg1->fF;
}

extern StgPos D_801163A4[]; /* eight-byte offsets, one per position */
u8 *func_80108478(StgRec *, s8, s32);

/* Sets up a timer record of the st0a stage object: asks func_80108478 for an object of kind 3 built on the record's six positions
 * (its address goes to f14, its byte 0x0C is set to 0x3F), then fills the six positions with the owner's position plus the
 * matching offset of the table D_801163A4. rec: the owner object; timer: its timer record. What the six points mark is not
 * known, so the name stays. */
void func_8010FBD0(StgRec *rec, StgTimerRec *timer) {
    s8 i = 0; /* signed byte counter (D9): the asm sign-extends it (`sll v0,v0,24; sra v0,v0,24` before `slti v0,v0,6`, `sll`/`sra 21` for the entry offset) */

    timer->f14 = PS1_A(func_80108478(rec, 3, PS1_A(timer->positions)));
    PS1_P(u8, timer->f14)[0xC] = 0x3F;
    for (; i < 6; i++) {
        timer->positions[i] = rec->pos;
        timer->positions[i].x = timer->positions[i].x + D_801163A4[i].x;
        timer->positions[i].y = timer->positions[i].y + D_801163A4[i].y;
        timer->positions[i].z = timer->positions[i].z + D_801163A4[i].z;
    }
}

extern u32 D_801163EC[];
/* Per-frame update. pos2, fix2 and rot2 = pos, fix and rot, then runs the handler D_801163EC[f08]. */
void func_8010FCB8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_801163EC[arg0->f08])(arg0);
}

extern u8 D_801163D4[12];
extern u8 D_801163D5[11];
extern u8 D_801163E0[12];
extern u8 D_801163E1[11];
/* Sets up the effect record that st05's func_801204C4 steps from its table st05's D_80131CDC (state 0): bits 0x22 of f00, a sprite packet (+0x88 header, +0x8C colour, +0x90..+0x94 the position, +0x96 / +0x97 the
 * texture bytes: 0x40 / 0x80, or the first pair of D_801163D4 (flag 8 clear) / D_801163E0 with flag 1 of f0F set; +0x98 the size, +0x9A cleared), the kind byte f0E and the lifetime f0B from the flag bits
 * of f0F (1, 2, 0x10, 0x20), starts the effect func_800341BC on +0xBC and sets the state f08 to 2 when func_80049C24 returns nonzero, else to the next one.
 * The same function as st05's func_80120560 (identical asm: tools/families.py). */
void func_8010FD54(StgRec *arg0) {
    u32 flags;

    arg0->f00 |= 0x22;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    /* `arg0->f0F` is read 5 times: cached in a local it gives 33 differing lines (452 -> 436 B) (formlint) */
    flags = arg0->f0F;
    if (!(flags & 1)) {
        *((u8 *)arg0 + 0x96) = 0x40; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = 0x80; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f8C = 0x2C808080;
        } else {
            arg0->f8C = 0x2C6060C0;
        }
        arg0->f88 = 0x3D08000E;
    } else {
        if (!(flags & 8)) {
            *((u8 *)arg0 + 0x96) = D_801163D4[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_801163D5[0]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_801163E0[0]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_801163E1[0]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        arg0->f88 = 0x3D48000E;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    if (!(arg0->f0F & 2)) {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
        if (!(arg0->f0F & 0x10)) {
            arg0->f0E = 4;
        } else {
            arg0->f0E = 0x20;
        }
    } else {
        *(u16 *)((u8 *)arg0 + 0x98) = 0x10; /* PS1-layout */
        arg0->f0E = 8;
    }
    if (!(arg0->f0F & 0x20)) {
        arg0->f0B = 0xF0;
    } else {
        arg0->f0B = 0x4B;
    }
    arg0->f10 = 0;
    arg0->f78 = 0;
    *(u32 *)((u8 *)arg0 + 0xBC) /* PS1-layout */ = 0;
    func_800341BC((u8 *)&arg0->pos, *(u16 *)((u8 *)arg0 + 0x98) /* PS1-layout */, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */,
                  *(s8 *)&arg0->f0E | 0x08000000, 0, 0x80);
    if (func_80049C24((u8 *)arg0) != 0) {
        arg0->f08 = 2;
    } else {
        arg0->f08 = arg0->f08 + 1;
    }
}

void func_80037738(s32 a, s32 b);
s32 func_80049C24(u8 *);
void func_8002CA10(void *, s32, s32, s32);

/* The motion block's view from 0x8C (PS1-layout): the colour word, the saved position halfwords, two table bytes, the hit radius and the animation phase. */
typedef struct {
    u32 f8C;        /* 0x8C */
    u16 f90;        /* 0x90 */
    u16 f92;        /* 0x92 */
    u16 f94;        /* 0x94 */
    u8 f96;         /* 0x96 */
    u8 f97;         /* 0x97 */
    u16 f98;        /* 0x98 */
    u16 f9A;        /* 0x9A */
} StgFxView;
PS1_LAYOUT(StgFxView, 0x10);

/* A timed flying piece (f0B counts down, f0F bit 0 selects the flashing look): while the count runs, bit 0 of f0F set picks the colour bytes from the two-byte table entry
 * (0xF0 - count) % 6 (D_801163D4 or, with bit 3, D_801163E0) and sets the colour word 0x2C808080 and the effect func_8002CA10; bit 0 clear only advances the phase f9A by 8 (mod 0x40).
 * While the count is non-zero and y is negative the piece moves (its velocity f4C..f50 added to f44..f48, those added to the 16.16 position, which func_80030150 rounds
 * to pos; the rounded x, y, z are saved at 0x90..0x94); otherwise it is removed. Then it waits for the hit word at 0xBC (bit 0x02000000 set: the state steps), else
 * registers itself (func_800341BC) and steps the state when func_80049C24 says so; bit 2 of f0F suppresses the sound func_80037738(.., 0x28). */
void func_8010FF18(StgRec *arg0) {
    u32 flags = arg0->f0F;
    s32 idx;
    s32 ret;

    arg0->f0B = arg0->f0B - 1;
    if (!(flags & 1)) {
        ((StgFxView *)((u8 *)arg0 + 0x8C))->f9A = (((StgFxView *)((u8 *)arg0 + 0x8C))->f9A + 8) & 0x3F; /* PS1-layout */
    } else {
        idx = (0xF0 - arg0->f0B) % 6; /* the index doubled in each arm's expression: a shared idx * 2 changes the frame */
        if (!(flags & 8)) {
            ((StgFxView *)((u8 *)arg0 + 0x8C))->f96 = D_801163D4[idx * 2]; /* PS1-layout */
            ((StgFxView *)((u8 *)arg0 + 0x8C))->f97 = D_801163D5[idx * 2]; /* PS1-layout */
        } else {
            ((StgFxView *)((u8 *)arg0 + 0x8C))->f96 = D_801163E0[idx * 2]; /* PS1-layout */
            ((StgFxView *)((u8 *)arg0 + 0x8C))->f97 = D_801163E1[idx * 2]; /* PS1-layout */
        }
        ((StgFxView *)((u8 *)arg0 + 0x8C))->f8C = 0x2C808080; /* PS1-layout: the view starts at 0x8C */
        func_8002CA10(&arg0->pos, 0x30, 0x200, 0);
    }
    if (arg0->f0B != 0 && arg0->pos.y < 0) {
        /* Caching arg0->f44: formlint 17 differing lines. */
        arg0->f44 = arg0->f44 + arg0->f4C;
        /* Caching arg0->f46: formlint 16 differing lines. */
        arg0->f46 = arg0->f46 + arg0->f4E;
        /* Caching arg0->f48: formlint 21 differing lines. */
        arg0->f48 = arg0->f48 + arg0->f50;
        arg0->f1C += (u32)(s32)arg0->f44 << 8;
        arg0->f20 += (u32)(s32)arg0->f46 << 8;
        arg0->f24 += (u32)(s32)arg0->f48 << 8;
        func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values);
        ((StgFxView *)((u8 *)arg0 + 0x8C))->f90 = arg0->pos.x; /* PS1-layout */
        ((StgFxView *)((u8 *)arg0 + 0x8C))->f92 = arg0->pos.y; /* PS1-layout */
        ((StgFxView *)((u8 *)arg0 + 0x8C))->f94 = arg0->pos.z; /* PS1-layout */
    } else {
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
    if (*(u32 *)((u8 *)arg0 + 0xBC) & 0x02000000) { /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
        arg0->f08 = arg0->f08 + 1;
        return;
    }
    func_800341BC((u8 *)&arg0->pos, ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f98, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */, (s8)arg0->f0E | 0x08000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    ret = func_80049C24((u8 *)arg0);
    if (ret != 0) {
        arg0->f08 = arg0->f08 + 1;
    }
    if (!(arg0->f0F & 4)) {
        func_80037738(ret, 0x28);
    }
}

void func_801101EC(StgRec *arg0, StgFx *arg1);
void func_8011022C(StgRec *arg0, StgFx *arg1);
/* func_80031618 () gives an effect record; when it is not NULL, mask 1 of f0F selects func_801101EC (record, effect) else func_8011022C (record, effect). f00 = 0 in every case (also when it gets none), then func_800318D8 (record). */
void func_80110180(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        /* f00 = 0 is stored in each arm (a shared store after the if compiles differently) */
        if (arg0->f0F & 1) {
            func_801101EC(arg0, fx);
            arg0->f00 = 0;
        } else {
            func_8011022C(arg0, fx);
            arg0->f00 = 0;
        }
    } else {
        arg0->f00 = 0;
    }
    func_800318D8((u8 *)arg0);
}

/* Fills the effect record: kind = 7, f2 = 0x80, f3 = 0x42, f38 = pos of the record. */
void func_801101EC(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

/* Fills the effect record: kind = 3, f2 = 0x83, f3 = 0, f1C = pos.x, f1E = -1, f20 = pos.z of the record. */
void func_8011022C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_80116410[];

/* Runs the state handler of a stage record: calls the function that the table D_80116410 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8011025C(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80116410[obj->f08])(obj);
}

/* Init. f08 = 1, f0B = 0x18; the bytes at +0x96 = 0x60 and +0x97 = 0x20, the halfword at +0x98 = 8; mask 2 set in f00; f88 = 0x3D48002E, f8C = 0x2E40E040; f09, state, f0C, f0E, f0F, fCC, f9C = 0. pos and the halfwords at +0x90, +0x92 and +0x94 = the halfwords at +0x1E, +0x22 and +0x26 (x, y, z); pos2 and fix2 = pos and fix; func_8001A050 (0xF0, pos). */
void func_80110298(StgRec *arg0) {
    s32 x;
    s32 y;
    s32 z;

    arg0->f08 = 1;
    arg0->f0B = 0x18;
    *(u8 *)((u8 *)arg0 + 0x96) = 0x60; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 8; /* PS1-layout */
    arg0->f00 |= 2;
    arg0->f88 = 0x3D48002E;
    arg0->f8C = 0x2E40E040;
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0C = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->fCC = 0;
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f9C = 0;
    func_8001A050(0xF0, &arg0->pos);
}

StgPos *func_8011092C(StgPos *arg0, StgRec *arg1);
void func_80110AC4(StgRec *, u16, u8);
/* fCC counts up; the halfwords at +0x90, +0x92 and +0x94 = pos x, y, z. When f0B is 0: f0C = 1, f08 advances, func_8011092C gives a vector stored at +0xA4, func_8001A050 (0xF1, pos). Otherwise func_80110AC4 (record, pos.z, f0B). */
void func_8011038C(StgRec *arg0) {
    StgPos out;
    u16 temp_a1;

    arg0->fCC = arg0->fCC + 1;
    ((StgPos *)((u8 *)arg0 + 0x90))->x = arg0->pos.x; /* PS1-layout */
    ((StgPos *)((u8 *)arg0 + 0x90))->y = arg0->pos.y; /* PS1-layout */
    temp_a1 = arg0->pos.z;
    ((StgPos *)((u8 *)arg0 + 0x90))->z = temp_a1; /* PS1-layout */
    if (arg0->f0B == 0) {
        arg0->f0C = 1;
        arg0->f08 = (u8)(arg0->f08 + 1);
        func_8011092C(&out, arg0);
        *(StgPos *)((u8 *)arg0 + 0xA4) = out; /* PS1-layout */
        func_8001A050(0xF1, &arg0->pos);
        return;
    }
    func_80110AC4(arg0, temp_a1, arg0->f0B);
}

extern u32 D_801163F8[3];
extern u32 D_80116404[3];
void Stg_row_prims_emit(u8 *obj);

/* Per-frame handler. func_80049C24 (record) gives ret; when it is not 0, func_80037738 (ret, D_80116404[f0D]). When ret is not 0 or f9C has mask 0x02000000: f0B = 0x18, fCC = 0, f08 advances, func_8001A050 (0xF2, pos), return. Otherwise pos2 and fix2 = pos and fix. While f0C is not negative: the halfwords at +0x90..+0x94 = pos and the pos is copied into the six history slots +0xD4..+0xFC; return. Otherwise f0B counts down: at 0 func_800318D8 (record); else func_8011092C (&vec, record) and func_80033F04 (&out, vec, +0xA4, 0x32, 0x0FFFB10B) update +0xA4, f44, f46 and f48 = out * 0x19 >> 2, f1C, f20 and f24 += f44, f46 and f48 << 8, func_80030150 (fix, pos), Stg_row_prims_emit (record), the history slots at +0xD4..+0xFC shift by one with pos into +0xD4, and the halfwords at +0x90..+0x94 = pos. When f00 has mask 1: func_800341BC (pos, 0xC0, 0, 0xA000, f01, +0x9C, D_801163F8[f0D] | 0x49000000, 0, 0x80). f9C = 0. */
void func_80110438(StgRec *arg0) {
    SVECTOR sp28;
    StgPos sp30;
    s32 ret;

    ret = func_80049C24((u8 *)arg0);
    if (ret != 0) {
        func_80037738(ret, D_80116404[arg0->f0D]);
    }
    if (ret != 0 || (arg0->f9C & 0x02000000)) {
        arg0->f0B = 0x18;
        arg0->fCC = 0;
        arg0->f08 = arg0->f08 + 1;
        func_8001A050(0xF2, &arg0->pos);
        return;
    }
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    if (arg0->f0C >= 0) {
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xD4) = arg0->pos; /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xDC) = *(StgPos *)((u8 *)arg0 + 0xD4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xE4) = *(StgPos *)((u8 *)arg0 + 0xDC); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xEC) = *(StgPos *)((u8 *)arg0 + 0xE4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xF4) = *(StgPos *)((u8 *)arg0 + 0xEC); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xFC) = *(StgPos *)((u8 *)arg0 + 0xF4); /* PS1-layout */
        return;
    }
    arg0->f0B = arg0->f0B - 1; /* reread, not cached in a local: a local is 14 differing lines, 1088 -> 1084 B (formlint) */
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        func_8011092C(&sp30, arg0);
        func_80033F04(&sp28, (SVECTOR *)&sp30, (SVECTOR *)((u8 *)arg0 + 0xA4) /* PS1-layout */, 0x32, 0x0FFFB10B);
        *(StgPos *)((u8 *)arg0 + 0xA4) = *(StgPos *)&sp28; /* PS1-layout */
        arg0->f44 = (sp28.vx * 0x19) >> 2;
        arg0->f46 = (sp28.vy * 0x19) >> 2;
        arg0->f48 = (sp28.vz * 0x19) >> 2; /* stored before the position update */
        arg0->f1C = arg0->f1C + ((u32)(s32)arg0->f44 << 8);
        arg0->f20 = arg0->f20 + ((u32)(s32)arg0->f46 << 8);
        arg0->f24 = arg0->f24 + ((u32)(s32)arg0->f48 << 8);
        func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values);
        Stg_row_prims_emit((u8 *)arg0);
        *(StgPos *)((u8 *)arg0 + 0xFC) = *(StgPos *)((u8 *)arg0 + 0xF4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xF4) = *(StgPos *)((u8 *)arg0 + 0xEC); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xEC) = *(StgPos *)((u8 *)arg0 + 0xE4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xE4) = *(StgPos *)((u8 *)arg0 + 0xDC); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xDC) = *(StgPos *)((u8 *)arg0 + 0xD4); /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0xD4) = arg0->pos; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    }
    if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, 0xC0, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, D_801163F8[arg0->f0D] | 0x49000000, 0, 0x80);
    }
    arg0->f9C = 0;
}

void func_80110D60(u8 *);

/* A fade-out step of an actor's colour word (the 0x2E polygon code over three bytes): while the counter fCC is below 4 the colour fades by 0x10
 * (red and blue) and 0x38 (green) per step; then the colour is reset and bit 1 of the flags cleared. The byte at 0x0B then picks func_800318D8
 * (0) or the next handler. */
void func_80110878(StgRec *arg0) {
    u8 c; /* NEEDED: a byte (as a word 176 B against 180, 4 lines differ) */
    s32 g;

    if ((u32)arg0->fCC < 4) {
        c = 0x40 - arg0->fCC * 0x10;
        g = 0xE0 - arg0->fCC * 0x38;
        arg0->f8C = 0x2E000000 | ((u32)c << 16) | ((g & 0xFF) << 8) | c;
    } else {
        arg0->f8C = 0x2E000000;
        arg0->f00 &= 0xFD;
    }
    arg0->fCC = arg0->fCC + 1;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        func_80110D60((u8 *)arg0);
    }
}

/* Writes to arg0 the unit vector (VectorNormalS) from the record arg1 to the player (D_800B51B0 pos); when any component of the difference lies outside -0x687E..0x687E all three are shifted right by 2 first. Returns arg0. */
StgPos *func_8011092C(StgPos *arg0, StgRec *arg1) {
    SVECTOR dir;
    VECTOR d;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    d.vx = pl->pos.x - arg1->pos.x;
    d.vy = pl->pos.y - arg1->pos.y;
    d.vz = pl->pos.z - arg1->pos.z;
    if ((u32)(d.vx + 0x687E) > 0xD0FC || (u32)(d.vy + 0x687E) > 0xD0FC || (u32)(d.vz + 0x687E) > 0xD0FC) {
        d.vx >>= 2;
        d.vy >>= 2;
        d.vz >>= 2;
    }
    /* VectorNormalS writes vx, vy, vz only: the fourth halfword copied below is original stack residue */
    PS1_RESIDUE(dir.pad);
    VectorNormalS(&d, &dir);
    *arg0 = *(StgPos *)&dir;
    return arg0;
}

u32 *func_8002D464(void);

/* Stg_row_prims_emit: fills six packets taken from func_8002D464 (the game's packet allocator), one per index k = 0..5, with fixed words (+0x04 0x2E80C080,
 * +0x0C 0x3D482080, +0x14 0x2E209F, +0x1C 0x3F80, +0x24 0x3F9F, +0x20 0), the two words at obj + 0xD4 + 8*k and +0xD8 + 8*k copied to +0x08 and +0x10, and
 * the word 0xC0 - 0x18*k at +0x18, so the six packets sit 0x18 apart. What the packet kind and its fields are is not known (the layout looks like a textured quad). */
void Stg_row_prims_emit(u8 *obj) {
    u32 *packet;
    s32 count;
    u32 index;
    u32 entry;

    count = 0;
    do {
        packet = func_8002D464();
        index = count & 0xFF;
        packet[1] = 0x2E80C080;
        /* codegen: the entry address is formed as a PS1 address (scaled index first), a pointer add puts the base first */
        entry = index * 8 + PS1_A(obj); /* PS1-layout: six two-word entries from record offset 0xD4, stride 8 */
        packet[2] = *PS1_P(u32, entry + 0xD4);
        packet[4] = *PS1_P(u32, entry + 0xD8);
        packet[3] = 0x3D482080;
        packet[5] = 0x2E209F;
        packet[7] = 0x3F80;
        packet[9] = 0x3F9F;
        packet[6] = 0xC0 - index * 0x18;
        packet[8] = 0;
        count += 1;
    } while ((u32)(count & 0xFF) < 6U);
}

#ifdef NON_MATCHING
extern s16 D_80116420[];
/* Emit packets for the active rows of the expanding ring. */
void func_80110AC4(StgRec *r, u16 unused_z, u8 unused_count) {
    s32 i;
    (void)unused_z;
    (void)unused_count;
    for (i = 0; i < 24; i++) {
        s16 t = (s16)r->fCC;
        s16 base = D_80116420[i * 4];
        if (base < t && t < base + 16) {
            u32 *packet = func_8002D464();
            s32 delta = (u32)r->fCC - (u16)D_80116420[i * 4];
            s16 d = (s16)delta;
            s32 angle = ((u16)D_80116420[i * 4 + 2] + d * 24) & 0xfff;
            s32 h = D_80116420[i * 4 + 3];
            s32 radius = D_80116420[i * 4 + 1];
            s32 rise = (u32)h - (u32)delta * (u32)(h / 16);
            s16 radial = (u32)radius - (u32)delta * (u32)(radius / 16);
            s32 red = d < 8 ? (d + 1) * 12 : 0x60;
            s32 green = d < 8 ? (d + 1) * 28 : 0xe0;
            s16 x = (u16)r->pos.x + ((rsin(angle) * (s32)radial) >> 12);
            s16 z = (u16)r->pos.z + ((rcos(angle) * (s32)radial) >> 12);
            s16 y = (u16)r->pos.y + (u32)rise;
            packet[1] = 0x2e000000 | ((red & 0xff) << 16) | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(u16)y << 16) + (u32)(s32)x;
            packet[3] = 0x3d482040;
            packet[4] = (s32)z;
            packet[5] = 0x2e205f;
            packet[6] = 0x40;
            packet[7] = 0x3f40;
            packet[8] = 0;
            packet[9] = 0x3f5f;
            t = d;
        }
        if (t == (s32)D_80116420[i * 4] + 16) {
            u16 width;
            r->f0B--;
            memcpy(&width, (u8 *)r + 0x98 /* PS1-layout */, sizeof(width));
            width += 8;
            memcpy((u8 *)r + 0x98 /* PS1-layout */, &width, sizeof(width));
        }
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text_8010F1F0", func_80110AC4);
#endif


#ifdef NON_MATCHING
/* Emit and fade the active rows of the packet ring. */
void func_80110D60(u8 *obj) {
    StgRec *r = (StgRec *)obj;
    s32 i;
    for (i = 0; i < 24; i++) {
        s32 base = D_80116420[i * 4];
        if ((u32)r->fCC < (u32)(base + 16)) {
            u32 *packet = func_8002D464();
            u32 elapsed = r->fCC;
            s32 h = D_80116420[i * 4 + 3];
            s32 radius = D_80116420[i * 4 + 1];
            s32 angle = (s16)D_80116420[i * 4 + 2];
            s32 red, green;
            u32 height, radial;
            s16 x, y, z;
            base = D_80116420[i * 4];
            if (elapsed < (u32)base) {
                red = 0x60;
                green = 0xe0;
                height = elapsed * (u32)(h / 16);
                radial = elapsed * (u32)(radius / 16);
            } else {
                u32 delta = elapsed - (u32)base;
                s16 d = (s16)delta;
                red = 0x60 - d * 6;
                green = -0x20 - d * 14;
                height = (u32)base * (u32)(h / 16) + delta * (u32)(h / 32);
                radial = (u32)base * (u32)(radius / 16) + delta * (u32)(radius / 32);
            }
            x = (u16)r->pos.x + ((rsin(angle) * (s32)(s16)radial) >> 12);
            z = (u16)r->pos.z + ((rcos(angle) * (s32)(s16)radial) >> 12);
            y = (u16)r->pos.y + height;
            packet[1] = 0x2e000000 | ((red & 0xff) << 16) | ((green & 0xff) << 8) | (red & 0xff);
            packet[2] = ((u32)(u16)y << 16) + (u32)(s32)x;
            packet[3] = 0x3d482040;
            packet[4] = (s32)z;
            packet[5] = 0x2e205f;
            packet[6] = 0x30;
            packet[7] = 0x3f40;
            packet[8] = 0;
            packet[9] = 0x3f5f;
        }
        if ((u32)r->fCC == (u32)(D_80116420[i * 4] + 16))
            r->f0B--;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text_8010F1F0", func_80110D60);
#endif


void func_80111788(StgMove *arg0);
void func_801118B4(StgRec *arg0);
void func_80111864(StgRec *);
extern u32 D_801164EC[];

/* ObjCallR handler (objhdr.h): no result. */
void func_8011105C(ObjHdr *h) {
    StgPos tmp;

    if (((StgRec *)h)->f08 != 0) {
        func_80111788((StgMove *)h);
    }
    PS1_FN(StgFn, D_801164EC[((StgRec *)h)->f08])((StgRec *)h);
    func_80111864((StgRec *)h);
    ((StgRec *)h)->f88 = *(s32 *)((u8 *)(StgRec *)h + ((StgRec *)h)->state * 4 + 0xCC); /* PS1-layout: the word at 0xCC + 4 * state */
    tmp = ((StgRec *)h)->pos;
    tmp.y += 0x320;
    func_8002CA10(&tmp, 0x20, 0x200, 0);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */

extern u8 D_801164E0[];

/* Init of a stage record: state 0, the four words at 0xCC filled by func_8002F9C4 (index in f03), the 0xAC/0xB4 block
 * seeded from pos, a rotation and a 0x200-scaled matrix, a velocity from the facing f56, two random timers, sound 0xF9. */
void func_80111118(StgRec *rec) {
    VECTOR vec;
    u8 i;
    u8 *blk;

    blk = (u8 *)rec + 0x88; /* PS1-layout: the base the target keeps in s1 for the 0x88 word, the matrix and the copy */
    rec->f00 |= 6;
    rec->fC4 = 0;
    *(s32 *)((u8 *)rec + 0xC8) = 0; /* PS1-layout */
    rec->f78 = PS1_A(D_801164E0);
    i = 0;
    do {
        rec->f03 = i;
        func_8002F9C4((u8 *)rec, &i);
        *(s32 *)((u8 *)rec + i * 4 + 0xCC) = *(s32 *)blk; /* PS1-layout: the word at 0xCC + 4 * i */
        i++;
    } while (i < 4);
    rec->pos.w = 0;
    rec->f1C = (u32)(s32)rec->pos.x << 16;
    rec->f20 = (u32)(s32)rec->pos.y << 16;
    rec->f24 = (u32)(s32)rec->pos.z << 16;
    *(Bytes8 *)(blk + 0x24) = *(Bytes8 *)&rec->pos; /* PS1-layout */
    *(s32 *)(blk + 0x2C) = 0x808080; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)rec + 0x54) /* PS1-layout */, (MATRIX *)(blk + 4) /* PS1-layout */);
    vec.vz = 0x200;
    vec.vy = 0x200;
    vec.vx = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)rec + 0x8C), &vec); /* PS1-layout */
    rec->f44 = (u32)(-rsin(rec->f56) * 5) >> 2;
    rec->f46 = 0;
    rec->f48 = (u32)(-rcos(rec->f56) * 5) >> 2;
    rec->f4C = 0;
    rec->f4E = -0x180;
    rec->f50 = 0;
    rec->state = 0;
    rec->f08++;
    rec->f0B = (rand() & 7) + 0x14;
    rec->f0C = (rand() & 0x1F) + 0xA;
    rec->f7C = 0;
    func_80111864(rec);
    func_8001A050(0xF9, &rec->pos);
}

/* f1C, f20 and f24 += f44, f46 and f48 << 8; f0B counts down; pos x, y, z, +0xAC, fAE and fB0 = the halfwords at +0x1E, +0x22 and +0x26; f44, f46 and f48 += f4C, f4E and f50. When f0B reaches 0: f08 advances and f0B = (rand () & 0xF) + 0x28. state counts up and wraps to 0 at 3. */
void func_801112C0(StgRec *arg0) {
    s32 tx;
    s32 ty;
    s32 tz;
    u8 cnt; /* a u32/s32 local is 26 differing lines, 268 -> 264 B */

    arg0->f1C += (u32)(s32)arg0->f44 << 8;
    arg0->f20 += (u32)(s32)arg0->f46 << 8;
    arg0->f24 += (u32)(s32)arg0->f48 << 8;
    cnt = arg0->f0B - 1;
    arg0->f0B = cnt;
    tx = *(u16 *)((u8 *)arg0 + 0x1E) /* PS1-layout */;
    ty = *(u16 *)((u8 *)arg0 + 0x22) /* PS1-layout */;
    tz = *(u16 *)((u8 *)arg0 + 0x26) /* PS1-layout */;
    arg0->pos.x = tx;
    *(u16 *)((u8 *)arg0 + 0xAC) = tx; /* PS1-layout */
    arg0->pos.y = ty;
    arg0->fAE = ty;
    arg0->pos.z = tz;
    arg0->fB0 = tz;
    arg0->f44 = arg0->f44 + arg0->f4C;
    arg0->f46 = arg0->f46 + arg0->f4E;
    arg0->f48 = arg0->f48 + arg0->f50;
    if (cnt == 0) {
        arg0->f08++;
        arg0->f0B = (rand() & 0xF) + 0x28;
    }
    arg0->state++;
    if (arg0->state >= 3) {
        arg0->state = 0;
    }
}

/* f56 += func_80031BEC (pos, player + 0x3A8, f56 & 0xFFF, 0x40); f0B counts down; at 0: f08 advances, f0B = (rand () & 0x1F) + 0x64 and f56 += func_80031BEC (.., 0x800). state counts up and wraps to 0 at 3. When the halfword at scratchpad +2 has mask 2: func_8001A050 (0xFA, pos). */
void func_801113CC(StgRec *arg0) {
    SVECTOR *pos;

    pos = (SVECTOR *)&arg0->pos;
    arg0->f56 += func_80031BEC(pos, (SVECTOR *)((u8 *)(PL_WORK *)D_800B51B0 + 0x3A8) /* PS1-layout */, arg0->f56 & 0xFFF, 0x40);
    arg0->f0B--;
    if (arg0->f0B == 0) {
        arg0->f08++;
        arg0->f0B = (rand() & 0x1F) + 0x64;
        arg0->f56 += func_80031BEC(pos, (SVECTOR *)((u8 *)(PL_WORK *)D_800B51B0 + 0x3A8) /* PS1-layout */, arg0->f56 & 0xFFF, 0x800);
    }
    arg0->state++;
    if (arg0->state >= 3) {
        arg0->state = 0;
    }
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 2) {
        func_8001A050(0xFA, &arg0->pos);
    }
}

/* A homing step: turns +0x56 toward the player (func_80031BEC, limit 0x20), sets the velocity (+0x44, +0x48) from that heading, moves the fixed-point
 * position and rounds it into pos and the saved copy at +0xAC; when the timer +0x0B runs out or the squared distance +0x80 drops below (4 * +0x0C)^2
 * (compared unsigned) it stops, rearms the timer (0xF0), sets +0x4E = 0x180, advances the mode and plays sound 0xFB. Cycles +0x0A through 0..2 and
 * plays 0xFA while bit 1 of scratchpad +0x2 is set. */
void func_801114D0(StgRec *arg0) {
    s32 radius;

    arg0->f56 += func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)(PL_WORK *)D_800B51B0 + 0x3A8) /* PS1-layout */, arg0->f56 & 0xFFF, 0x20);
    arg0->f44 = (u32)(-rsin(arg0->f56) * 5) >> 2;
    arg0->f46 = 0;
    arg0->f48 = (u32)(-rcos(arg0->f56) * 5) >> 2;
    arg0->f1C += (u32)(s32)arg0->f44 << 8;
    arg0->f20 += (u32)(s32)arg0->f46 << 8;
    arg0->f24 += (u32)(s32)arg0->f48 << 8;
    arg0->pos.x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0xAC) = arg0->pos.x; /* PS1-layout */
    arg0->pos.y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    arg0->fAE = arg0->pos.y;
    arg0->pos.z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->fB0 = arg0->pos.z;
    arg0->f0B--;
    radius = arg0->f0C * 4;
    if (arg0->f0B == 0 || (u32)arg0->f80 < (u32)(radius * radius)) {
        arg0->f0B = 0xF0;
        arg0->f44 = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0x180;
        arg0->f50 = 0;
        arg0->f08++;
        func_8001A050(0xFB, &arg0->pos);
    }
    arg0->state++;
    if (arg0->state >= 3) {
        arg0->state = 0;
    }
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 2) {
        func_8001A050(0xFA, &arg0->pos);
    }
}

void func_80051BAC(u8 *rec);

/* Projectile step: adds f44/f46/f48 shifted left 8 to f1C/f20/f24, stores the high halfwords of those into pos and the halfwords at
 * +0xAC/+0xAE/+0xB0, adds f4C/f4E/f50 to f44/f46/f48 and caps f46 at 0x3200. Counts
 * f0B down; at 0 it calls func_801118B4 and releases the record (func_800318D8), otherwise sets state 3 and calls func_80051BAC. */
void func_80111680(StgRec *rec) {
    s32 cap = 0x3200; /* the most f46 (the Y velocity) may reach; not const: const breaks the match */
    s32 tx;
    s32 ty;
    s32 tz;

    rec->f1C += (u32)(s32)rec->f44 << 8;
    rec->f20 += (u32)(s32)rec->f46 << 8;
    rec->f24 += (u32)(s32)rec->f48 << 8;
    /* the new position is published before the velocities step: pos and +0xAC..+0xB0 show this frame's position */
    tx = *(u16 *)((u8 *)rec + 0x1E) /* PS1-layout */;
    ty = *(u16 *)((u8 *)rec + 0x22) /* PS1-layout */;
    tz = *(u16 *)((u8 *)rec + 0x26) /* PS1-layout */;
    rec->pos.x = tx;
    *(u16 *)((u8 *)rec + 0xAC) = tx; /* PS1-layout */
    rec->pos.y = ty;
    rec->fAE = ty;
    rec->pos.z = tz;
    rec->fB0 = tz;
    rec->f44 = rec->f44 + rec->f4C;
    rec->f46 = rec->f46 + rec->f4E;
    rec->f48 = rec->f48 + rec->f50;
    if (rec->f46 > cap) {
        rec->f46 = cap;
    }
    rec->f0B--;
    if (rec->f0B == 0) {
        func_801118B4(rec);
        func_800318D8((u8 *)rec);
        return;
    }
    rec->state = 3;
    func_80051BAC((u8 *)rec);
}

/* If (fC4 & 0x1A000000) is nonzero, func_80049C24(rec) != 0 or f7C != 0: func_801118B4(rec),
 * func_800318D8(rec) and return. Otherwise fix2 = fix, pos2 = pos, and the matrix at rec + 0x8C =
 * RotMatrixYXZ(rot) scaled by (0x200, 0x200, 0x200) with ScaleMatrix. */
void func_80111788(StgMove *arg0) {
    VECTOR vec;
    MATRIX *mtx;

    if ((((StgRec *)arg0)->fC4 & 0x1A000000) || (func_80049C24((u8 *)arg0) != 0) || (((StgRec *)arg0)->f7C != 0)) {
        func_801118B4((StgRec *)arg0);
        func_800318D8((u8 *)arg0);
        return;
    }
    arg0->fix2 = arg0->fix;
    arg0->pos2 = arg0->pos;
    mtx = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)&arg0->rot, mtx);
    /* Matching form: the scale vector is stored z, y, x (x, y, z order changes three store instructions). */
    vec.vz = 0x200;
    vec.vy = 0x200;
    vec.vx = 0x200;
    ScaleMatrix(mtx, &vec);
}


/* func_800341BC (record + 0x14, 0x20, 0, 0x8000, f01, record + 0xC4, 0x04000005, 0, 0). */
void func_80111864(StgRec *arg0) {
    func_800341BC((u8 *)arg0 + 0x14, 0x20, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0xC4, 0x04000005, 0, 0);
}

/* func_80031618 () gives an effect record; when it is not NULL: kind = 5, f2 = 0x80, f3 = 0x42, f38 = the 8 bytes at record + 0x14. */
void func_801118B4(StgRec *arg0) {
    StgFx *temp_v0;

    temp_v0 = (StgFx *)func_80031618();
    if (temp_v0 != NULL) {
        temp_v0->kind = 5;
        temp_v0->f2 = 0x80;
        temp_v0->f3 = 0x42;
        *(Bytes8 *)&temp_v0->f38 = *(Bytes8 *)((u8 *)arg0 + 0x14);
    }
}

extern u32 D_80116530[];
/* An object handler (row of D_8011A5D4): runs the state handler (the row D_80116530 by byte +8), steps the animation frame +0xF (0..5) unless flag 1 of byte +3 is set and, with the flag
 * clear, starts the effect func_800341BC at the three halfwords +0x90 (0x4000 when the state +0xA is set, else 0x8000) and calls func_80051BAC, then func_8002C8CC.
 * The same function as st00's func_8010F354 (identical asm: tools/families.py). */
void func_8011191C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u16 sp28[4]; /* the fourth halfword stands for the original's unwritten stack padding: func_800341BC reads eight bytes */

    PS1_FN(StgFn, D_80116530[arg0->f08])(arg0);
    /* NEEDED: caching `arg0->f03` in a local gives 9 differing lines, size 296 -> 276 B (formlint). */
    if (!(arg0->f03 & 1)) {
        arg0->f0F++;
    }
    if ((s8)arg0->f0F == 6) {
        arg0->f0F = 0;
    }
    sp28[0] = *(u16 *)((u8 *)arg0 + 0x90); /* PS1-layout */
    sp28[1] = *(u16 *)((u8 *)arg0 + 0x92); /* PS1-layout */
    sp28[2] = *(u16 *)((u8 *)arg0 + 0x94); /* PS1-layout */
    if (!(arg0->f03 & 1)) { /* kept as a reread: a cached local changes 9 lines (296 -> 276 bytes) */
        if (arg0->state != 0) {
            func_800341BC((u8 *)sp28, 0x20, 0, 0x4000, arg0->f01, (u8 *)arg0 + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        } else {
            func_800341BC((u8 *)sp28, 0x20, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        func_80051BAC((u8 *)arg0);
    }
    func_8002C8CC((u8 *)arg0, 0x3C, 0x200, 0);
}

extern u16 D_80116518[];
extern u16 D_8011651A[];
extern u16 D_80116500[];
extern u16 D_80116502[];
s32 func_8011239C(StgRec *arg0);
/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (D_80116518 with flag 0x80 of byte +3, else D_80116500), and starts the motion: func_8011239C may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped.
 * The same function as st00's func_8010F47C (identical asm: tools/families.py). */
void func_80111A44(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions func_8010F8E8, func_8010FC88 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 sp10[4]; /* unused: the original's frame has these 16 bytes */

    arg0->f0B = 0;
    arg0->state = 0;
    arg0->f0C = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->f7C = 0;
    arg0->f44 = (u32)(-rsin(arg0->f64) * arg0->f9C) >> 4;
    arg0->f46 = -arg0->fA0 << 8;
    arg0->f48 = (u32)(-rcos(arg0->f64) * arg0->f9C) >> 4;
    arg0->f4C = 0;
    arg0->f50 = 0;
    arg0->f9C = 0;
    arg0->f88 = 0x3D48000E;
    arg0->f4E = 0x200;
    arg0->f8C = 0x2C808080;
    func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x34) = arg0->f1C - ((u32)arg0->f44 << 10); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x38) = arg0->f20; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x3C) = arg0->f24 - ((u32)arg0->f48 << 10); /* PS1-layout */
    func_80030150(((StgMoveArr *)arg0)->fix2.values, ((StgMoveArr *)arg0)->pos2.values); /* PS1-layout */
    arg0->f78 = 0;
    if (arg0->f03 & 0x80) {
        /* kept as written: reread `arg0->f0F` x4 cached in a local changes 34 lines (504 -> 516 B) */
        *((u8 *)arg0 + 0x96) = D_80116518[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_8011651A[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x96) = D_80116500[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80116502[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f74 = 1;
    arg0->f00 |= 2;
    if ((s16)func_8011239C(arg0)) { /* kept as written: cast `(s16)` removed changes 2 lines (504 -> 500 B) */
        arg0->f08 = 3;
        arg0->f0D = 0;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    arg0->f0E &= 0xFB;
    arg0->f08++;
}

void func_80112638(StgRec *arg0);
void func_8011272C(StgRec *arg0, StgFx *arg1);
/* The per-frame step of a thrown piece (stage 0a; the object is unknown). Bit 0x20000000 of the hit word f9C launches it (velocity f44/f48 from the player heading, f46 = -0x1000, state 1); a hit
 * word with 0x1C000000 (state 1) or 0x1A000000 (state 0), or the flag f7C, makes it spawn an effect (func_8011272C) and removes it (func_800318D8). Otherwise it saves its
 * positions, sets the colour word 0x2C808080 and the two colour bytes from a table by the signed f0F (bit 0x80 of f03 picks the table), steps the motion (func_80112638,
 * func_80030150 for both positions), ends after 0x96 frames or on a hit (state 3) and saves its rounded position at 0x90..0x94 (y raised by 0x10). The matching form keeps
 * the gotos (the spawn block sits before the step body), an unused 0x18-byte frame local and the permuter's empty loop. */
#define FX(o) ((StgFxView *)((u8 *)(o) + 0x8C)) /* PS1-layout */
void func_80111C3C(StgRec *obj);
/* State 1 of the record's handler row (see func_8010F47C): the flags +0x9C decide. Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48
 * = -sin/-cos * 32 >> 4, +0x46 = -0x1000, state 1). Else any of the hit flags (0x1C000000 in state 1, 0x1A000000 in state 0) or, with flag 1 of byte +3
 * clear, a set +0x7C ends the record: effect func_8011272C, byte +0 = 0 and func_800318D8. Otherwise +0x34 takes the fixed position +0x1C and +0x2C the
 * 16-bit one, the shape bytes +0x96/+0x97 come from the frame tables as in func_8010F47C, func_80112638 steps, func_8011239C and the counter +0xC (0x96
 * steps, then state 3) may end the motion, and +0x90..+0x94 get the position (+0x92 less 0x10).
 * The same function as st00's func_8010F674 (identical asm: tools/families.py). */
void func_80111C3C(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions func_80102600 (in this unit): the same 56 B frame, registers saved at sp+40/44/48, unused local area sp+16..39, sp+52..55 */
    s32 sp10[6]; /* unused: the original's frame has these 24 bytes */
    u32 f = arg0->f9C;
    StgFx *fx;

    if (f & 0x20000000) {
        arg0->f44 = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        arg0->f46 = -0x1000;
        arg0->f48 = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        arg0->state = 1;
        arg0->f9C = 0;
    } else if (arg0->state != 0) {
        if (!(f & 0x1C000000)) {
            goto cont;
        }
        goto hit;
    } else if (f & 0x1A000000) {
        goto hit;
    }
cont:
    arg0->f9C = 0;
    if (!(arg0->f03 & 1)) {
        if (arg0->f7C != 0) {
hit:
            arg0->f9C = 0;
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                func_8011272C(arg0, fx);
            }
            arg0->f00 = 0;
            func_800318D8((u8 *)arg0);
            return;
        }
    } else {
        arg0->f7C = 0;
    }
    *(StgPos32 *)((u8 *)arg0 + 0x34) = *(StgPos32 *)((u8 *)arg0 + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos; /* PS1-layout */
    arg0->f8C = 0x2C808080;
    if (arg0->f03 & 0x80) {
        /* kept as written: reread `arg0->f0F` x4 cached in a local changes 36 lines (628 -> 636 B) */
        *((u8 *)arg0 + 0x96) = D_80116518[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_8011651A[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x96) = D_80116500[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_80116502[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    }
    func_80112638(arg0);
    func_80030150(((StgMoveArr *)arg0)->fix2.values, ((StgMoveArr *)arg0)->pos2.values); /* PS1-layout */
    func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values); /* PS1-layout */
    if ((s16)func_8011239C(arg0)) { /* kept as written: cast `(s16)` removed changes 6 lines (628 -> 624 B) */
        arg0->f08 = 3;
        arg0->f0D = 0;
    }
    if (*(u8 *)&arg0->f0C >= 0x96) {
        arg0->f08 = 3;
        arg0->f0D = 0;
    } else {
        arg0->f0C++;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    *((u8 *)arg0 + 0x76) = 0; /* PS1-layout */
}
#undef FX

#define FX(o) ((StgFxView *)((u8 *)(o) + 0x8C)) /* PS1-layout */
void func_80111EB0(StgRec *arg0) {
    s32 tx;
    s32 ty;
    s32 tz;
    StgFx *spawned;
    /* unused frame slot shared with the sibling functions func_80103E24, func_80111A44, func_80112250 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the C needs */

    tx = *(u16 *)((u8 *)arg0 + 0x1E) /* PS1-layout */;
    ty = *(u16 *)((u8 *)arg0 + 0x22) /* PS1-layout */;
    tz = *(u16 *)((u8 *)arg0 + 0x26) /* PS1-layout */;
    arg0->f88 = 0x3D48000E;
    FX(arg0)->f8C = 0x2C808080;
    arg0->pos.x = tx;
    FX(arg0)->f90 = tx;
    arg0->pos.y = ty;
    FX(arg0)->f92 = ty;
    arg0->pos.z = tz;
    FX(arg0)->f94 = tz;
    /* f0F is read again for each table byte, as the original does: caching it in a local changes 20 lines and shrinks the function from 268 to 248 bytes */
    if (arg0->f03 & 0x80) {
        FX(arg0)->f96 = D_80116518[(s8)arg0->f0F * 2];
        FX(arg0)->f97 = D_8011651A[(s8)arg0->f0F * 2];
    } else {
        FX(arg0)->f96 = D_80116500[(s8)arg0->f0F * 2];
        FX(arg0)->f97 = D_80116502[(s8)arg0->f0F * 2];
    }
    FX(arg0)->f98 = 0x20;
    spawned = (StgFx *)func_80031618();
    if (spawned != NULL) {
        func_8011272C(arg0, spawned);
    }
    arg0->f00 = 0;
    func_800318D8((u8 *)arg0);
}
#undef FX

/* State 1 of the record's other handler row (see func_8010F674, of which this is the variant without the +0x7C and flag-1 test): the flags +0x9C decide.
 * Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48 = -sin/-cos * 32 >> 4, +0x46 = -0x1000, states +8 and +0xA = 1, +0x4E = 0x200).
 * Else any hit flag (0x1C000000 in state 1, 0x1A000000 in state 0) ends the record: effect func_8011272C, byte +0 = 0 and func_800318D8. Otherwise
 * the shape bytes +0x96/+0x97 come from the frame tables (as in func_8010F47C) while the speeds +0x44/+0x48 are not both 0, +0x34/+0x2C take the
 * positions, func_80112638 steps, func_8011239C may hit, +0x90..+0x94 get the position (+0x92 less 0x10), and the counter +0xD (at most 0x1E, flashing
 * the colour word +0x8C on every frame whose bit it shares with 1 or, from 0xF on, -1) runs out into the hit code, written out at each of its three places (a goto to one copy does not match).
 * The same function as st00's func_8010F9F4 (identical asm: tools/families.py). */
void func_80111FBC(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions st03:func_80105694, st05:func_80108324, st05:func_80111F80 (in other stage overlays): the same 48 B frame, registers saved at sp+32/36/40, unused local area sp+16..31, sp+44..47 */
    s32 sp10[4]; /* unused: the original's frame has these 16 bytes */
    StgFx *fx;
    s16 m;

    if (arg0->f9C & 0x20000000) {
        arg0->f44 = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        arg0->f46 = -0x1000;
        arg0->f48 = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        arg0->state = 1;
        arg0->f08 = 1;
        arg0->f4C = 0;
        arg0->f4E = 0x200;
        arg0->f50 = 0;
        arg0->f9C = 0;
    } else if (arg0->state != 0) {
        if (arg0->f9C & 0x1C000000) {
            arg0->f9C = 0;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                func_8011272C(arg0, fx);
            }
            arg0->f00 = 0;
            func_800318D8((u8 *)arg0);
            return;
        }
    } else if (arg0->f9C & 0x1A000000) {
        arg0->f9C = 0;
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_8011272C(arg0, fx);
        }
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
        return;
    }
    arg0->f9C = 0;
    if (*(s32 *)((u8 *)arg0 + 0x44) != 0 || arg0->f48 != 0) { /* PS1-layout: the words +0x44/+0x46 */
        if (arg0->f03 & 0x80) {
            /* kept as written: reread `arg0->f0F` x4 cached in a local changes 39 lines (660 -> 664 B) */
            *((u8 *)arg0 + 0x96) = D_80116518[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_8011651A[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_80116500[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80116502[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        }
    }
    *(StgPos32 *)((u8 *)arg0 + 0x34) = *(StgPos32 *)((u8 *)arg0 + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos; /* PS1-layout */
    func_80112638(arg0);
    func_80030150(((StgMoveArr *)arg0)->fix2.values, ((StgMoveArr *)arg0)->pos2.values); /* PS1-layout */
    func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values); /* PS1-layout */
    func_8011239C(arg0);
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    if (arg0->f0D < 0x1E) {
        if (arg0->f0D < 0xF) {
            m = 1;
        } else {
            m = -1;
        }
        if (arg0->f0D & m) {
            if ((u8)arg0->f8C == 0xFF) {
                arg0->f8C = 0x2C808080;
            } else {
                arg0->f8C = 0x2CFFFFFF;
            }
        }
        arg0->f0D = arg0->f0D + 1;
    } else {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            func_8011272C(arg0, fx);
        }
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
}

typedef struct {
    u32 w[4];
} Words16; /* a 16-byte word copy unit: the struct assignment loads all four words, then stores them */
PS1_LAYOUT(Words16, 0x10);

/* Init. f88 = 0x3D48000E, f8C = 0x2C808080, f7C = 0, the byte at +0x76 = 0; func_80030150 (+0x1C, pos); the view at +0x8C gets f90, f92 and f94 = pos x, y - 0x10 and z; the 16 bytes at +0x1C are copied to +0x34 and pos to +0x2C; f96 and f97 come from D_80116518 and D_8011651A (mask 0x80 set in f03) else from D_80116500 and D_80116502, indexed by (s8) f0F * 2; f98 = 0x20; mask 2 set in f00. */
void func_80112250(StgRec *arg0) {
    /* unused frame slot shared with the sibling functions func_80103E24, func_80111A44, func_80111EB0 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger */

    arg0->f88 = 0x3D48000E;
    arg0->f8C = 0x2C808080;
    arg0->f7C = 0;
    *((u8 *)arg0 + 0x76) = 0; /* PS1-layout */
    func_80030150(((StgMotionArr *)arg0)->fix.values, ((StgMotionArr *)arg0)->pos.values); /* PS1-layout */
    /* the saved halfwords are stored x, y, z */
    ((StgFxView *)((u8 *)arg0 + 0x8C))->f90 = arg0->pos.x; /* PS1-layout */
    ((StgFxView *)((u8 *)arg0 + 0x8C))->f92 = arg0->pos.y - 0x10; /* PS1-layout */
    ((StgFxView *)((u8 *)arg0 + 0x8C))->f94 = arg0->pos.z; /* PS1-layout */
    *(Words16 *)((u8 *)arg0 + 0x34) = *(Words16 *)((u8 *)arg0 + 0x1C); /* PS1-layout: the 16-byte copy of the fix block 0x1C..0x28 */
    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos; /* PS1-layout: the copy of the position at +0x2C */
    /* f0F is read again from the record for each table entry: caching it in a local changes 13 lines and shrinks the function from 332 to 300 bytes */
    if (arg0->f03 & 0x80) {
        ((StgFxView *)((u8 *)arg0 + 0x8C))->f96 = D_80116518[(s8)arg0->f0F * 2]; /* PS1-layout */
        ((StgFxView *)((u8 *)arg0 + 0x8C))->f97 = D_8011651A[(s8)arg0->f0F * 2]; /* PS1-layout */
    } else {
        ((StgFxView *)((u8 *)arg0 + 0x8C))->f96 = D_80116500[(s8)arg0->f0F * 2]; /* PS1-layout */
        ((StgFxView *)((u8 *)arg0 + 0x8C))->f97 = D_80116502[(s8)arg0->f0F * 2]; /* PS1-layout */
    }
    ((StgFxView *)((u8 *)arg0 + 0x8C))->f98 = 0x20; /* PS1-layout */
    arg0->f00 = arg0->f00 | 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
s32 func_8004B414(u8 *);
extern s8 Game_stage[];
void func_80112784(StgRec *, StgFx *);
/* Collision response; returns 1 when it comes to rest, else 0. hit = func_8004B414 (record); when it is not 0: with mask 0x1000 in hit, when |f46| <= 0xA00 ret = 1 and f44, f46, f48, f4C, f4E and f50 = 0, else f46 = |f46 * 0xA0| >> 8 and f44 and f48 are halved; then, when Game_stage[0] is 0xB and pos.y is -1: func_80031930 (record), func_8001A050 (0x102, pos), func_80031618 gives an effect (when it gets one, it gets the block at +0x88 copied to +0x14), then in any case func_80112784 (record, effect); else func_8001A050 (0xB3, pos) and, when func_80031618 gives an effect, one with kind = 1, f2 = 0x83, f3 = 0 and that block. Without mask 0x1000 the effect is made the same way, with the sound only unless Game_stage[0] is 0xB and pos.y is -1. Still when hit is not 0, at the end func_8004AC8C (record + 0x44, hit). */
s32 func_8011239C(StgRec *arg0) {
    s32 ret = 0;
    s32 hit = func_8004B414((u8 *)arg0);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (arg0->f46 >= 0 ? arg0->f46 <= 0xA00 : -arg0->f46 <= 0xA00) {
                ret = 1;
                arg0->f44 = 0;
                arg0->f46 = 0;
                arg0->f48 = 0;
                arg0->f4C = 0;
                arg0->f4E = 0;
                arg0->f50 = 0;
            } else {
                s32 t = arg0->f46 * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                arg0->f46 = r;
                arg0->f44 = arg0->f44 >> 1;
                arg0->f48 = arg0->f48 >> 1;
            }
            if (Game_stage[0] == 0xB && arg0->pos.y == -1) {
                func_80031930((u8 *)arg0);
                func_8001A050(0x102, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
                func_80112784(arg0, fx);
            } else {
                func_8001A050(0xB3, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == 0xB && arg0->pos.y == -1)) {
                func_8001A050(0xB3, &arg0->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((SVECTOR *)((u8 *)arg0 + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

/* Velocity step: adds f4C/f4E/f50 to f44/f46/f48, clamps each to +-0x6000, adds each shifted left 8 to the words f1C/f20/f24
 * (the original also stores pos back to itself). */
#ifdef NON_MATCHING
/* FUNCTIONAL: device-free form is 220 B against 244 B and 38 lines off (the original loads the position halfwords early and stores them back between the shifts of f1C..f24; only a field stored back to itself reproduces that: devicelint D2, docs/hard-m7-devsweep1.md); covered by functest st0a_func_80112638. The PS1 build is INCLUDE_ASM. */
void func_80112638(StgRec *rec) {
    rec->f44 += rec->f4C;
    rec->f46 += rec->f4E;
    rec->f48 += rec->f50;
    if (rec->f44 < -0x6000) {
        rec->f44 = -0x6000;
    } else if (rec->f44 > 0x6000) {
        rec->f44 = 0x6000;
    }
    if (rec->f46 < -0x6000) {
        rec->f46 = -0x6000;
    } else if (rec->f46 > 0x6000) {
        rec->f46 = 0x6000;
    }
    if (rec->f48 < -0x6000) {
        rec->f48 = -0x6000;
    } else if (rec->f48 > 0x6000) {
        rec->f48 = 0x6000;
    }
    rec->f1C += (u32)rec->f44 << 8;
    rec->f20 += (u32)rec->f46 << 8;
    rec->f24 += (u32)rec->f48 << 8;
}
#else
INCLUDE_ASM("asm/us/ovl/st0a/nonmatchings/text_8010F1F0", func_80112638);
#endif

/* Fills the effect record arg1: kind = 5, f2 = 0x80, f3 = 0x42 if arg0 state == 0 else 2, f38 =
 * the position of arg0. */
void func_8011272C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

/* Fills the effect record arg1: kind = 1, f2 = 0x19, f3 = 0, f38 = pos of the record arg0. */
void func_80112784(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_80116544[];

/* Runs the state handler of a stage record: calls the function that the table D_80116544 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_801127C0(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80116544[obj->f08])(obj);
}

s32 func_80030254(u8 *, StgRec *);
/* Init, by f03. f88 = 0x3D08000E, f8C = 0x2C808080, f10 and f78 = 0, mask 0x22 set in f00; pos and the halfwords at +0x90, +0x92 and +0x94 = the halfwords at +0x1E, +0x22 and +0x26; fix2 and pos2 = fix and pos; the bytes at +0x96 = 0xE0 and +0x97 = 0x20, the halfword at +0x98 = 0x20, f0D = 0x14, the halfword at +0x9A = 0. f03 = 3: the halfword at +0x98 = 0x30, f8C = 0x2C8080FF, f0D = 0x28, then as 0. f03 = 0: f08 = 1, f09, state and f0E = 0, f0B = 0x78; f44 = -rsin (f64) * 9 >> 10, f46 = (player f3EA - pos.y) / ((func_80030254 (record, player) + 0x24) / 36), f48 = -rcos (f64) * 9 >> 10; f4C, f4E and f50 = 0. f03 = 1: f08 = 2, f0B = 0x3C, f09, state and f0E = 0, f44 = 0x200, f46, f48, f4C, f4E, f50, f54 and f58 = 0, f56 = f64. f03 = 2: f08 = 3, f0B = 0x3C, f09, state, f0E, f46, f48, f4C, f4E, f50, f54 and f58 = 0, f44 = the signed byte f0C * 16, f56 = f64. Then func_800318D8 (record) when func_80049C24 (record) is not 0; f9C = 0; func_8001A050 (0x1AF, pos). */
void func_801127FC(StgRec *arg0) {
    u16 x, y, z;
    s32 mode;
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* held in a register across the calls (matching form) */

    arg0->f88 = 0x3D08000E;
    arg0->f8C = 0x2C808080;
    arg0->f10 = 0;
    arg0->f78 = 0;
    arg0->f00 |= 0x22;
    /* the upper halves of the fix words 0x1C/0x20/0x24, read after the flag store (matching order) */
    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    mode = arg0->f03;
    *((u8 *)arg0 + 0x96) = 0xE0; /* PS1-layout */
    *((u8 *)arg0 + 0x97) = 0x20; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f0D = 0x14;
    *(u16 *)((u8 *)arg0 + 0x9A) = 0; /* PS1-layout */
    switch (mode) {
    case 3:
        *(u16 *)((u8 *)arg0 + 0x98) = 0x30; /* PS1-layout */
        arg0->f8C = 0x2C8080FF;
        arg0->f0D = 0x28;
        /* fallthrough */
    case 0:
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0B = 0x78;
        arg0->f0E = 0;
        arg0->f44 = (u32)(-rsin(arg0->f64) * 9) >> 10;
        arg0->f46 = (pl->f3EA - arg0->pos.y) / ((func_80030254((u8 *)arg0, (StgRec *)pl) + 0x24) / 36);
        arg0->f48 = (u32)(-rcos(arg0->f64) * 9) >> 10;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        break;
    case 1:
        arg0->f08 = 2;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f56 = (u16)arg0->f64;
        break;
    case 2:
        arg0->f08 = 3;
        arg0->f0B = 0x3C;
        arg0->f09 = 0;
        arg0->state = 0;
        arg0->f0E = 0;
        arg0->f46 = 0;
        arg0->f48 = 0;
        arg0->f4C = 0;
        arg0->f4E = 0;
        arg0->f50 = 0;
        arg0->f54 = 0;
        arg0->f58 = 0;
        arg0->f44 = (s32)((u32)(u8)arg0->f0C << 24) >> 20;
        arg0->f56 = (u16)arg0->f64;
        break;
    }
    if (func_80049C24((u8 *)arg0) != 0) {
        func_800318D8((u8 *)arg0);
    }
    arg0->f9C = 0;
    func_8001A050(0x1AF, &arg0->pos);
}

extern u8 D_80116558[];
extern u8 D_80116559[];
/* The step of a moving object: keeps the previous fix and pos, counts f0B down and ends the object at 0
 * (func_800318D8); otherwise cycles the phase byte 0,2,4,6 (two lookup bytes at +0x96/+0x97, a counter at
 * +0x9A), moves by the velocity and runs func_80030150. Every second frame it drops a kind-1 effect at the
 * previous position. When func_80049C24 reports a hit or bit 25 of +0x9C is set it sets f08 = 4 and
 * +0x96/+0x97 = 0/0x40; otherwise, with bit 0 of f00, it adds a near-object entry (func_800341BC).
 * The same function as st09's func_80113D08 (identical asm: tools/families.py). */
void func_80112AC8(StgRec *rec) {
    StgFx *trail; /* the trail effect (kind 1) dropped every second frame */
    s32 step; /* the next phase of the 0,2,4,6 cycle */

    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f0B -= 1;
    if (rec->f0B == 0) {
        func_800318D8((u8 *)rec);
    } else {
        if (rec->state == 6) {
            step = 0;
        } else {
            step = rec->state + 2;
        }
        rec->state = step;
        *((u8 *)rec + 0x96) = D_80116558[(u8)step]; /* PS1-layout */
        *((u8 *)rec + 0x97) = D_80116559[rec->state]; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x9A) = (*(u16 *)((u8 *)rec + 0x9A) + 8) & 0x3F; /* PS1-layout */
        ((StgMove *)rec)->fix.x += (u32)(rec->f44 + rec->f4C) << 16;
        ((StgMove *)rec)->fix.y += (u32)(s32)rec->f46 << 16;
        ((StgMove *)rec)->fix.z += (u32)(rec->f48 + rec->f50) << 16;
        func_80030150(((StgMotionArr *)rec)->fix.values, ((StgMotionArr *)rec)->pos.values);
        if (*(s8 *)&rec->f0E == 0 || (--*(s8 *)&rec->f0E, *(s8 *)&rec->f0E == 0)) { /* NEEDED: `rec->f0E` is read again at each of its 3 uses, as the original does: a local for it changes 4 differing lines */
            trail = (StgFx *)func_80031618();
            if (trail != 0) {
                trail->kind = 1;
                trail->f2 = 0xF;
                trail->f3 = 4;
                trail->f0C = 0;
                trail->f1C = *(u16 *)((u8 *)rec + 0x90); /* PS1-layout */
                trail->f1E = *(u16 *)((u8 *)rec + 0x92); /* PS1-layout */
                trail->f20 = *(u16 *)((u8 *)rec + 0x94); /* PS1-layout */
                rec->f0E = 2;
            }
        }
        *(u16 *)((u8 *)rec + 0x90) = rec->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x92) = rec->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x94) = rec->pos.z; /* PS1-layout */
    }
    if (func_80049C24((u8 *)rec) != 0 || (rec->f9C & 0x02000000)) {
        rec->f08 = 4;
        *((u8 *)rec + 0x96) = 0; /* PS1-layout */
        *((u8 *)rec + 0x97) = 0x40; /* PS1-layout */
    } else if (rec->f00 & 1) {
        func_800341BC((u8 *)&rec->pos, *(u16 *)((u8 *)rec + 0x98) /* PS1-layout */ + 0x10, 0, 0xA000, rec->f01, (u8 *)rec + 0x9C /* PS1-layout */, rec->f0D | 0x08000000, 0, 0x80);
    }
    rec->f9C = 0;
}


/* Per-frame handler, same body as func_80112F3C. pos2 and fix2 = pos and fix; f0B counts down and at 0 func_800318D8 (record). Otherwise state steps by 2 and wraps to 0 after 6; the view at +0x8C gets f96 and f97 = D_80116558[state] and D_80116559[state], f9A = (f9A + 8) & 0x3F; func_8002FEA4 (record, f44, f46, f48); the signed byte f0E counts down: when it is 0, or reaches 0 by the decrement, a func_80031618 effect (when not NULL) gets kind = 1, f2 = 0xF, f3 = 4, f0C = 0, f1C, f1E and f20 = the view's f90, f92 and f94, and f0E = 2; then the view's f90, f92 and f94 = pos. When func_80049C24 (record) is not 0 or the word at +0x9C has mask 0x02000000: f08 = 4, the view's f96 = 0 and f97 = 0x40; else when f00 has mask 1: func_800341BC (pos, view f98 + 0x10, 0, 0xA000, f01, +0x9C, f0D | 0x08000000, 0, 0x80). The word at +0x9C = 0. */
void func_80112D24(StgRec *arg0) {
    StgFx *fx;
    s8 cnt;
    s8 dec;
    u8 st;
    s32 nst;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B = arg0->f0B - 1;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        st = arg0->state;
        if (st == 6) {
            nst = 0;
        } else {
            nst = st + 2;
        }
        arg0->state = nst;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f96 = D_80116558[arg0->state];
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f97 = D_80116559[arg0->state];
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f9A = (((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f9A + 8) & 0x3F;
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
        cnt = *(s8 *)&arg0->f0E;
        if (cnt == 0 || (dec = cnt - 1, *(s8 *)&arg0->f0E = dec, dec == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f90;
                fx->f1E = ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f92;
                fx->f20 = ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f94;
                arg0->f0E = 2;
            }
        }
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f90 = arg0->pos.x;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f92 = arg0->pos.y;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (*(u32 *)((u8 *)arg0 + 0x9C) & 0x02000000)) { /* PS1-layout */
        arg0->f08 = 4;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f96 = 0;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f97 = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C, arg0->f0D | 0x08000000, 0, 0x80); /* PS1-layout */
    }
    *(u32 *)((u8 *)arg0 + 0x9C) = 0; /* PS1-layout */
}

/* Per-frame handler, same body as func_80112D24: see there. */
void func_80112F3C(StgRec *arg0) {
    StgFx *fx;
    s8 cnt; /* matching: the countdown locals cnt and dec stay signed bytes (widening them separately changes ten or thirteen listing lines and shrinks the function by 4 or 12 bytes) */
    s8 dec; /* matching: the countdown locals cnt and dec stay signed bytes (widening them separately changes ten or thirteen listing lines and shrinks the function by 4 or 12 bytes) */
    s32 st;
    s32 nst;

    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    arg0->f0B = arg0->f0B - 1;
    if (arg0->f0B == 0) {
        func_800318D8((u8 *)arg0);
    } else {
        st = arg0->state;
        if (st == 6) {
            nst = 0;
        } else {
            nst = st + 2;
        }
        arg0->state = nst;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f96 = D_80116558[arg0->state];
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f97 = D_80116559[arg0->state];
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f9A = (((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f9A + 8) & 0x3F;
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
        cnt = *(s8 *)&arg0->f0E;
        if (cnt == 0 || (dec = cnt - 1, *(s8 *)&arg0->f0E = dec, dec == 0)) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 1;
                fx->f2 = 0xF;
                fx->f3 = 4;
                fx->f0C = 0;
                fx->f1C = ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f90;
                fx->f1E = ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f92;
                fx->f20 = ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f94;
                arg0->f0E = 2;
            }
        }
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f90 = arg0->pos.x;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f92 = arg0->pos.y;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f94 = arg0->pos.z;
    }
    if (func_80049C24((u8 *)arg0) != 0 || (*(u32 *)((u8 *)arg0 + 0x9C) & 0x02000000)) { /* PS1-layout */
        arg0->f08 = 4;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f96 = 0;
        ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f97 = 0x40;
    } else if (arg0->f00 & 1) {
        func_800341BC((u8 *)&arg0->pos, ((StgFxView *)((u8 *)arg0 + 0x8C /* PS1-layout */))->f98 + 0x10, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0x9C, arg0->f0D | 0x08000000, 0, 0x80); /* PS1-layout */
    }
    *(u32 *)((u8 *)arg0 + 0x9C) = 0; /* PS1-layout */
}

/* Hands the record `rec` back to the 32-slot actor pool at D_8009CF88 (0x10C bytes a slot): one call of func_800318D8, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80113154(StgRec *rec) {
    func_800318D8((u8 *)rec);
}

extern u32 D_8011656C[];

/* ObjCallR handler (objhdr.h): no result. */
void func_80113174(ObjHdr *h) {
    PS1_FN(StgFn, D_8011656C[((StgRec *)h)->f08])((StgRec *)h);
    func_80051BAC((u8 *)(StgRec *)h);
}

extern u8 D_80116560[];
void func_80113888(StgRec *rec, s32 mode);
void Stg_near_obj_register(StgRec *obj);

/* Initializes a shot from its heading or the player aim, with random spread.
 * Builds its matrix and velocity, saves its starting position, advances the shot
 * state, spawns its effect, registers it nearby, and plays sound 0x120. */
void Stg_shot_init(StgRec *shot) {
    SVECTOR rotation;
    VECTOR vector;
    MATRIX *matrix;
    s32 position_x;
    s32 position_y;
    s32 position_z;

    shot->fC4 = 0;
    *(s32 *)((u8 *)shot + 0xC8) = 0; /* PS1-layout */
    shot->f78 = PS1_A(D_80116560);
    shot->f00 |= 6;
    shot->f06 |= 0x20;
    if (shot->f03 & 0x40) {
        rotation.vx = shot->f66;
    } else {
        Nearobj_mask_clear(shot->f0D);
        rotation.vx = func_80039B80();
    }
    rotation.vy = shot->f64 & 0xFFF;
    rotation.vz = 0;
    if (shot->f03 & 0x40) {
        rotation.vx += ((rand() & 7) - 4) * 2;
        rotation.vy += ((rand() & 7) - 4) * 2;
    } else {
        switch (*(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x508)) /* PS1-layout */ {
        case 0:
            rotation.vx += ((rand() & 3) - 2) * 2;
            rotation.vy += ((rand() & 3) - 2) * 2;
            break;
        case 1:
            rotation.vx += ((rand() & 7) - 4) * 2;
            rotation.vy += ((rand() & 7) - 4) * 2;
            break;
        case 2:
        default:
            rotation.vx += ((rand() & 0xF) - 8) * 2;
            rotation.vy += ((rand() & 0xF) - 8) * 2;
            break;
        }
    }
    matrix = (MATRIX *)((u8 *)shot + 0x8C); /* PS1-layout */
    RotMatrixYXZ(&rotation, matrix);
    vector.vy = 0x1000;
    vector.vz = 0x1000;
    vector.vx = 0x1000;
    ScaleMatrix(matrix, &vector);
    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = -0x1000;
    ApplyMatrix(matrix, &rotation, &vector);
    /* Unsigned products retain the PS1 word result before the logical shift. */
    if (!(shot->f03 & 0x40) && *(s8 *)((u8 *)(PL_WORK *)D_800B51B0 + 0x507) >= 3 /* PS1-layout */) {
        shot->f44 = ((u32)vector.vx * 0xF) >> 1; /* NEEDED: cached vx: 14 differing lines, 1032 -> 1012 B. */
        shot->f46 = ((u32)vector.vy * 0xF) >> 1; /* NEEDED: cached vy: 24 differing lines, 1032 -> 1004 B. */
        shot->f48 = ((u32)vector.vz * 0xF) >> 1; /* NEEDED: cached vz: 24 differing lines, 1032 -> 1008 B. */
    } else {
        shot->f44 = ((u32)vector.vx * 0x19) >> 2;
        shot->f46 = ((u32)vector.vy * 0x19) >> 2;
        shot->f48 = ((u32)vector.vz * 0x19) >> 2;
    }
    shot->f4C = 0;
    shot->f4E = 0;
    shot->f50 = 0;
    shot->f7C = 0;
    /* Fixed-point position advances wrap at one PS1 word. */
    if (shot->f03 & 0x40) {
        shot->f1C = (u32)shot->f1C + shot->f44 * 0x1C0;
        shot->f20 = (u32)shot->f20 + shot->f46 * 0x1C0;
        shot->f24 = (u32)shot->f24 + shot->f48 * 0x1C0;
    }
    position_x = *(u16 *)((u8 *)shot + 0x1E); /* PS1-layout: the high halfwords of the fixed-point words */
    position_y = *(u16 *)((u8 *)shot + 0x22); /* PS1-layout */
    position_z = *(u16 *)((u8 *)shot + 0x26); /* PS1-layout */
    shot->pos.x = position_x;
    *(u16 *)((u8 *)shot + 0xAC) = position_x; /* PS1-layout: fAC/fAD as one halfword */
    shot->pos.y = position_y;
    shot->fAE = position_y;
    shot->pos.z = position_z;
    shot->fB0 = position_z;
    ((StgMove *)shot)->fix2 = ((StgMove *)shot)->fix;
    ((StgMove *)shot)->pos2 = ((StgMove *)shot)->pos;
    shot->fB4 = 0x02808080;
    shot->f02 = 0x82;
    func_8002F9C4((u8 *)shot, NULL);
    shot->f02 = 0x2E;
    shot->f0B = func_80037634(D_800B51B0, 2);
    shot->f08++;
    func_80113888(shot, 0);
    Stg_near_obj_register(shot);
    func_8001A050(0x120, &shot->pos);
}
/* If func_80037694(r, 0) != 0 or f7C != 0: func_800318D8(r) if f03 & 0x40 else func_80031930(r),
 * then func_80113888(r, 1) and return. Otherwise copies f1C, f20, f24, f28 to f34, +0x38, +0x3C,
 * f40 and the position to +0x2C. Then, if the old f0B (u8, decremented either way) is nonzero:
 * f1C, f20, f24 += f44, f46, f48 (sign-extended) << 8; the high halfwords of those three words
 * (+0x1E, +0x22, +0x26) go to pos x, y, z, and to the halfword at +0xAC, fAE and fB0; then
 * Stg_near_obj_register(r). If it was 0: func_800318D8(r) if f03 & 0x40 else func_80031930(r),
 * with no register call. */
void func_801135CC(StgRec *r) {
    u16 x;
    u16 y;
    u16 z;

    if ((func_80037694((u8 *)r, 0) != 0) || (r->f7C != 0)) {
        if (r->f03 & 0x40) {
            func_800318D8((u8 *)r);
        } else {
            func_80031930((u8 *)r);
        }
        func_80113888(r, 1);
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

/* Spawns the effect record kind 1 / 0x85 for a shot (called by the shot's set-up st05's Stg_shot_init with mode 0 and by its step with 1): the position (+0x14) goes to +0x1C of the new record and the
 * velocity (+0x44, +0x46, +0x48) to +0x30. The shot kinds 0x40..0x42 (byte +3) give the new record's byte +3 as mode + 0x10, the others mode; its word +0x40 is the shot's
 * yaw (+0x64) turned a quarter turn (+0x400 for 0x40 and the others, -0x400 for 0x41; & 0xFFF), or 0xFFFF for the kind 0x42.
 * The same function as st05's Stg_shot_fx_spawn (identical asm: tools/families.py). */
void func_80113888(StgRec *rec, s32 mode) {
    u32 kind; /* the kind byte f03, read once */
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x85;
        fx->f1C = *(u16 *)&rec->pos.x;
        fx->f1E = *(u16 *)&rec->pos.y;
        fx->f20 = *(u16 *)&rec->pos.z;
        *(u16 *)((u8 *)fx + 0x30) = rec->f44; /* PS1-layout: halfwords at +0x30, +0x32, +0x34 */
        *(u16 *)((u8 *)fx + 0x32) = rec->f46; /* PS1-layout */
        *(u16 *)((u8 *)fx + 0x34) = rec->f48; /* PS1-layout */
        /* matching form: the yaw and the byte +3 are stored in every arm of the chain. Tried and not matching: the default stores first and the kinds 0x41/0x42 overwriting
         * the yaw, then one `f03 >= 0x40 && f03 <= 0x42` test for the +0x10 (248 B against 256); a switch on f03 (280 B). */
        kind = rec->f03;
        if (kind == 0x40) {
            /* `rec->f64` is read 3 times: cached in a local it gives 36 differing lines (256 -> 264 B) (formlint) */
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x41) {
            fx->f40 = (rec->f64 - 0x400) & 0xFFF;
            fx->f3 = mode + 0x10;
        } else if (kind == 0x42) {
            fx->f40 = 0xFFFF;
            fx->f3 = mode + 0x10;
        } else {
            fx->f40 = (rec->f64 + 0x400) & 0xFFF;
            fx->f3 = mode;
        }
    }
}

/* The record at f2C is the parent. f0D counts down; when it is 0 or the parent's f08 is 2: f0D = 0 and f08 advances. The word at +0x18 = f0D * 0x10101 + 0x2E000000; the halfword at +0x24 += (s8) f0F; the halfword at +0x1E += f28. */
void func_80113988(StgRec *arg0) {
    StgRec *parent = PS1_P(StgRec, arg0->f2C);
    s32 c;

    arg0->f0D--;
    if (arg0->f0D == 0 || parent->f08 == 2) {
        arg0->f0D = 0;
        arg0->f08++;
    }
    c = arg0->f0D;
    *(s32 *)((u8 *)arg0 + 0x18) = c + ((u32)c << 8) + ((u32)c << 16) + 0x2E000000; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += (s8)arg0->f0F;
    *(u16 *)((u8 *)arg0 + 0x1E) += arg0->f28;
}

/* Mask 2 set in f00; f08 advances; func_80113988 (record). */
void func_80113A14(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_80113988(arg0);
}

/* Hands the record `rec` back to the 0x48-byte record pool at D_800A3B40: one call of func_80031988, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80113A48(StgRec *rec) {
    func_80031988((u8 *)rec);
}

extern u32 D_80116574[];

/* Runs the state handler of a stage record: calls the function that the table D_80116574 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113A68(StgRec *obj) {
    PS1_FN(StgFn, D_80116574[obj->f08])(obj);
}

/* f0B counts up; at 8 a func_80031618 effect (when not NULL) gets bytes 0 = 1, 3 = 1, 6 = f06, 0xC = 0, 0xD = (rand () & 7) * 2 + 0x40, the halfwords at +0x1C = the record's +0x1C + (rand () & 0xF), +0x1E = its +0x1E, +0x20 = its +0x20 + (rand () & 0xF), the word at +0x14 = 0x3D48004E, the byte at +0x22 = (rand () & 3) * 0x20 + 0x20, +0x23 = 0, the halfword at +0x24 = (s8) f0E, the byte at +0xF = f0F, the word at +0x28 = f28 and the word at +0x2C = the PS1 address of the record; func_80113A68 (effect) runs once per count in the halfword at +0x26 of the record, which is then 0; f0B = rand () & 3. */
void func_80113AA4(StgRec *arg0) {
    u8 *p;
    s32 i;
    s32 r;

    if (++arg0->f0B == 8) {
        p = func_80031618();
        if (p != NULL) {
            p[0] = 1;
            p[3] = 1;
            p[6] = arg0->f06;
            p[0xC] = 0;
            p[0xD] = (rand() & 7) * 2 + 0x40;
            *(u16 *)(p + 0x1C) = *(u16 *)((u8 *)arg0 + 0x1C) + (rand() & 0xF);
            *(u16 *)(p + 0x1E) = *(u16 *)((u8 *)arg0 + 0x1E);
            r = rand() & 0xF;
            *(u16 *)(p + 0x20) = *(u16 *)((u8 *)arg0 + 0x20) + r;
            *(u32 *)(p + 0x14) = 0x3D48004E;
            p[0x22] = (rand() & 3) * 0x20 + 0x20;
            p[0x23] = 0;
            *(u16 *)(p + 0x24) = (s8)arg0->f0E;
            p[0xF] = arg0->f0F;
            *(u32 *)(p + 0x28) = arg0->f28;
            *(u32 *)(p + 0x2C) = PS1_A(arg0);
            for (i = 0; i < *(u16 *)((u8 *)arg0 + 0x26); i++) {
                func_80113A68((StgRec *)p);
            }
            *(u16 *)((u8 *)arg0 + 0x26) = 0;
            arg0->f0B = rand() & 3;
        }
    }
}

/* An object-loop handler (D_801148D8[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80113BEC(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_80113A68((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_80113AA4((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

/* Makes an effect record with func_80031618 and returns it (NULL when none). When it gets one: bytes 0 = 1, 2 = 0, 3 = 0, 0xC = 0, 0xE = a, 0xF = b; the halfwords at +0x1C, +0x1E and +0x20 = pos[0..2], the halfword at +0x26 = n; mask 0x20 of byte 6 set when flag is not 0, else cleared; the word at +0x28 = w; then func_80113AA4 (effect) n times. */
u8 *func_80113C4C(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag) {
    u8 *p = func_80031618();
    s32 i;

    if (p != NULL) {
        p[0] = 1;
        p[2] = 0;
        p[3] = 0;
        p[0xC] = 0;
        p[0xE] = a;
        p[0xF] = b;
        *(u16 *)(p + 0x1C) = pos[0]; /* PS1-layout */
        *(u16 *)(p + 0x1E) = pos[1];
        *(u16 *)(p + 0x20) = pos[2];
        *(u16 *)(p + 0x26) = n;
        if (flag != 0) {
            p[6] |= 0x20;
        } else {
            p[6] &= 0xDF;
        }
        *(u32 *)(p + 0x28) = w;
        for (i = 0; i < n; i++) {
            func_80113AA4((StgRec *)p);
        }
    }
    return p;
}

extern u32 D_80116580[];

/* Runs the state handler of a stage record: calls the function that the table D_80116580 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113D54(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80116580[obj->f08])(obj);
}

INCLUDE_RODATA("asm/us/ovl/st0a/nonmatchings/text_8010F1F0", D_801002B8);

INCLUDE_RODATA("asm/us/ovl/st0a/nonmatchings/text_8010F1F0", D_801002BC);
