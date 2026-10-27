#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "gte.h"
#include "objhdr.h"
#include "stgreq_ids.h"
void func_8010D718(StgRec *arg0);
void func_80031988(u8 *arg0);
s16 func_8010B82C(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80101B84(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
extern u8 D_8011607C[];
extern u8 D_8011621C[];
extern u8 D_80116264[];
extern u8 D_801162B4[];
extern u8 D_80116304[];
extern u8 D_8011638C[];
void func_801002E8(void);
void func_801007D0(TitleCtl *);
void func_80100800(TitleCtl *);
void func_8001DF10(void *);
extern u8 D_80117294[];
void func_80100808(TitleCtl *);
void func_80100988(void);
extern s32 D_8011729C;
void func_80100854(TitleCtl *);
s32 func_80100968(TitleCtl *);
void func_8001DCD0(u32 arg0);
extern u32 D_80117500[];
void func_80100B70(ObjHdr *arg0);
void func_80101174(StgRec *);
void func_801011FC(StgRec *);
void func_80101134(StgRec *arg0);
void func_8010127C(StgRec *);
void func_801012E8(StgRec *);
void func_8010123C(StgRec *arg0);
void func_8010160C(StgRec *);
void func_8010185C(StgRec *);
void func_801018E4(StgRec *);
void func_8010181C(StgRec *arg0);
extern u32 D_80117534[];
void func_80101938(StgRec *arg0);
void func_80101BD8(u8 *arg0);
void func_80101D1C(StgRec *arg0);
extern u32 D_80117540[];
void func_80101D3C(ObjHdr *arg0);
void func_80102D70(StgRec *arg0, StgFx *arg1);
void func_80102DC8(StgRec *arg0, StgFx *arg1);
extern u32 D_80117590[];
void func_80102E04(ObjHdr *arg0);
void func_80103798(StgRec *arg0);
extern u32 D_801175AC[];
void func_801037B8(ObjHdr *arg0);
void func_80103DF4(StgRec *);
void func_80103E30(StgRec *);
void func_80103DB4(StgRec *arg0);
void func_801041CC(StgRec *);
void func_80104240(StgRec *);
void func_8010418C(StgRec *arg0);
void func_801043A8(StgRec *);
void func_80104470(StgRec *);
void func_80104368(StgRec *arg0);
void func_801045F8(StgRec *arg0);
extern u32 D_80117630[];
void func_80104618(ObjHdr *arg0);
void func_80104A2C(StgRec *arg0);
extern u32 D_80117660[];
void func_80104AF0(ObjHdr *arg0);
extern u32 D_80117664[];
void func_80104B2C(StgFx *arg0);
extern u32 D_80117670[];
void func_80104F54(ObjHdr *arg0);
extern u32 D_80117720[];
void func_801059E4(ObjHdr *arg0);
extern u32 D_80117740[];
void func_80105A20(StgFx *arg0);
void func_80105EF4(StgRec *arg0);
extern u32 D_80117764[];
void func_801068E4(StgFx *arg0);
extern u32 D_80117770[];
void func_801069B8(StgRec *arg0);
void func_801069F4(StgRec *arg0);
void func_80106DD4(StgFx *arg0);
void func_80106E10(StgFx *arg0);
extern u32 D_80117784[];
void func_80106F6C(StgRec *arg0);
void func_8010710C(StgRec *arg0);
void func_80107114(StgRec *arg0);
void func_80107134(StgFx *arg0);
void func_80107318(StgRec *);
void func_80107338(StgRec *);
void func_801078B4(u8 *arg0);
extern u32 D_80117838[];
void func_80107DA0(ObjHdr *arg0);
void func_80108824(StgRec *arg0);
extern u32 D_80118208[];
void func_80108F14(ObjHdr *arg0);
void func_801092CC(StgRec *arg0);
extern u32 D_80118238[];
void func_801092EC(StgRec *arg0);
extern u8 D_80118248[][16];
s32 func_8010B7DC(s32);
void func_80109328(StgRec *arg0);
s32 func_8010B73C(s32);
void func_80109398(StgRec *arg0);
void func_8010940C(StgRec *arg0);
void func_80109474(StgRec *arg0);
extern u32 D_80118288[];
void func_80109490(StgRec *arg0);
void func_801094CC(StgRec *arg0);
extern u8 D_801182F4[][16];
extern u8 D_801182B4[];
s32 func_8010B7EC(u8);
extern u8 D_80118314[];
void func_80109524(StgRec *arg0);
u8 func_8010B87C(StgRec *, s32, s32);
void func_80109688(StgRec *arg0);
void func_8010976C(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80109794(StgRec *arg0);
void func_80109810(StgRec *arg0);
void func_8010988C(StgRec *arg0);
void func_801098F0(StgRec *arg0);
void func_801099D8(StgRec *arg0);
void func_80109A94(StgRec *arg0);
void func_80109B38(StgRec *arg0);
extern u32 D_80118324[];
void func_80109B7C(StgRec *arg0);
void func_80109BB8(StgRec *arg0);
extern u8 D_80118350[][16];
extern u8 D_80118340[];
void func_80109BEC(StgRec *arg0);
void func_8010A05C(StgRec *arg0);
void func_8010A084(StgRec *arg0);
void func_8010A12C(StgRec *arg0);
extern u32 D_80118380[];
void func_8010A1B8(StgRec *arg0);
void func_8010A1F4(StgRec *arg0);
void func_8010A618(StgRec *arg0);
void func_8010A640(StgRec *arg0);
void func_8010A6E8(StgRec *arg0);
void func_8010A74C(StgRec *arg0);
extern u32 D_801183EC[];
void func_8010A79C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_8010A7D8(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_8010A8C4(StgRec *arg0);
void func_8010A998(StgRec *arg0);
u8 func_8010AA3C(StgRec *);
void func_8010AAC0(StgRec *arg0);
extern u32 D_801183FC[];
void func_8010AB84(StgRec *arg0);
void func_8010ABC0(StgRec *arg0);
void func_8010ACAC(StgRec *arg0);
void func_8010AD80(StgRec *arg0);
extern u32 D_80118408[];
void func_8010AE44(StgRec *arg0);
void func_8010AE80(StgRec *arg0);
void func_8010AFD4(StgRec *arg0);
void func_8010B024(StgRec *arg0);
extern u32 D_80118420[];
void func_8010B088(StgRec *arg0);
u32 func_8003A13C(void);
void func_8010B224(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_8010B2AC(StgRec *arg0);
void func_8010B364(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010B3BC(StgRec *arg0);
extern u32 D_80118434[];
void func_8010B490(StgRec *arg0);
void func_8010B4CC(StgRec *arg0);
void func_8010B5B4(StgRec *arg0);
void func_8010B634(StgRec *arg0);
extern u32 D_800B5334;
void func_8010B6D4(StgRec *arg0);
s32 func_8010B73C(s32 arg0);
s32 func_8010B7DC(s32 arg0);
s32 func_8010B7EC(u8 arg0);
extern u8 D_8011818C[];
s16 func_8010B82C(StgRec *arg0, s32 arg1);
void func_8010C400(StgRec *arg0);
void func_8010D3E8(StgRec *arg0);
void func_8010D85C(StgRec *arg0);
void func_8010DEC0(StgRec *arg0);
extern u32 D_801184E4[];
void func_8010E048(StgRec *arg0);
void func_8010E12C(StgRec *arg0);
void func_8010E148(StgRec *arg0);
void func_8010E170(StgRec *arg0);
void func_8010E6E8(StgRec *arg0);
void func_8010ED4C(StgRec *arg0);
extern u32 D_80118570[];
void func_8010FB74(StgRec *arg0);
void func_801109F0(StgRec *arg0);
void func_80110FF4(StgRec *arg0);
void func_80111E70(StgRec *arg0);
extern u8 D_80118D42;
extern u8 D_80118D40;
extern s8 D_80118D41;
extern u32 D_801186E0[];
extern u32 D_80118D38;
void func_80113758(s32 arg0);
extern u8 D_80118D45;
extern u8 D_80118D43;
extern s8 D_80118D44;
extern u32 D_801186F0[];
extern u32 D_80118D3C;
void func_80113794(s32 arg0);
void func_801138B8(void);
void func_801139A8(StgHdlRec *arg0);
extern u32 D_801189D4[];
void func_80113C58(ObjHdr *arg0);
s32 func_80113F8C(StgAnim *a);
void func_80113D98(StgAnim *);
void func_80113D30(StgRec *arg0);
s32 func_80042238(u8 *);
void func_801144F4(void);
extern u32 D_80118A98[];
void func_801142D4(StgRec *arg0);
void func_80042314(u8 *);
/* The same function as st1b's func_8010B9DC (identical asm: tools/families.py). */
void func_8011417C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: a word store over f0C..f0F */
            arg0->f09 += 1;
        }
        return;
    case 2:
        func_801144F4();
        arg0->f09 += 1;
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            arg0->f0C = 2;
            arg0->f0D = 0;
            arg0->f0E = *PS1_P(u8, D_80118A98[arg0->f0C]);
            arg0->f09 += 1;
        }
        return;
    case 1:
    case 4:
        func_801142D4(arg0);
        if (arg0->f0D == 4) {
            arg0->f09 += 1;
        }
        return;
    case 5:
        func_80042314((u8 *)pl);
        pl->f00 |= 2;
        func_8001DCD0(0x60DU);
        arg0->f0C = 1;
        arg0->f0D = 0;
        arg0->f0E = *PS1_P(u8, D_80118A98[arg0->f0C]);
        arg0->f08 = 1;
        return;
    default:
        return;
    }
}

s32 *func_8002DC84(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
u8 *func_8002DD1C(u8 *arg0, u32 arg1, s32 arg2);
void func_8002DE04(s32 (*arg0)[2], s32 arg1, s32 *arg2);
extern u8 D_80118AE8[];
extern u8 D_801189E8[][8];

void func_801142D4(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    u8 *var_s1;

    /* PS1-layout: var_s1 walks a script of byte pairs (frame time, tile index): its start, its step by 2 and the pair's index byte var_s1[1] */
    var_s1 = PS1_P(u8, D_80118A98[arg0->f0C]) + arg0->f0D * 2;
    if (*var_s1 != 0) {
        func_8002DC84(sp18, arg0->f20, 0, D_80118AE8[arg0->f03]);
        arg0->f0E = arg0->f0E - 1;
        if ((s8)arg0->f0E == 0) { /* narrow test: the plain u8 compare masks with andi, the original shifts left 24 */
            var_s1 += 2;
            arg0->f0D = (u8)arg0->f0D + 1;
            if (*var_s1 == 0xFF) {
                arg0->f0D = 0;
                var_s1 = PS1_P(u8, D_80118A98[arg0->f0C]);
            } else if (*var_s1 == 0) {
                return;
            }
            arg0->f0E = *PS1_P(u8, D_80118A98[arg0->f0C]);
        }
        func_8002DD1C(sp10, sp18[2], 0);
        sp10[0] = D_801189E8[(s8)var_s1[1]][0];
        sp10[1] = D_801189E8[(s8)var_s1[1]][1];
        sp10[2] = D_801189E8[(s8)var_s1[1]][2];
        sp10[3] = D_801189E8[(s8)var_s1[1]][3];
        sp10[4] = D_801189E8[(s8)var_s1[1]][4];
        sp10[5] = D_801189E8[(s8)var_s1[1]][5];
        sp10[6] = D_801189E8[(s8)var_s1[1]][6];
        sp10[7] = D_801189E8[(s8)var_s1[1]][7];
        func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), 0, (s32 *)sp10);
    }
}

s32 func_8011459C(void);
s32 func_8001DA58(u32 arg0);
void func_8001DA8C(u32 n);
extern s8 D_800C1B88;
void func_801144F4(void) {
    if (func_8011459C() & 0xFF) {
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

extern s8 Game_stage[];
s32 func_8003B2D4(s32 arg0, s32 arg1);
s32 func_8011459C(void) {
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

extern u32 D_80118C34[];

void func_80114620(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80118C34[arg0->f08])(arg0);
}

s32 func_8003AC24(s32 arg0);
extern u8 D_80118AED;
extern u8 D_80118B27[];
extern u8 D_80118B61[];
extern u8 D_80118B9B[];
extern u8 D_80118BD5[];

void func_8011465C(StgRec *arg0) {
    u8 *b;
    s32 temp_v0;
    s32 temp_v0_2;
    u8 temp_v1;

    b = (u8 *)arg0; /* PS1-layout */
    temp_v0 = func_8003AC24(0x130000);
    arg0->f1C = temp_v0;
    if ((temp_v0 == 0) || (temp_v0_2 = func_8003AC24(0x130200), arg0->f20 = temp_v0_2, (temp_v0_2 == 0))) {
        func_800319F4((u8 *)arg0);
        return;
    }
    b[0xD] = 0;
    b[0x10] = 0;
    b[0xF] = 0;
    b[0xE] = 0;
    b[0xC] = 0;
    b[0x11] = D_80118AED;
    b[0x12] = D_80118B27[b[0xD] * 2];
    b[0x13] = D_80118B61[b[0xE] * 2];
    b[0x14] = D_80118B9B[b[0xF] * 2];
    temp_v1 = D_80118BD5[b[0x10] * 2];
    b[0x8] = b[0x8] + 1;
    b[0x15] = temp_v1;
}

typedef struct {
    u8 frame;
    u8 time;
} AnimStep;
PS1_LAYOUT(AnimStep, 2);
extern AnimStep D_80118AEC[][29];
extern u8 D_80118C10[][4];
extern u8 D_80118C24[];
extern u8 D_80118C2C[];

void func_80114748(StgRec *arg0) {
    u8 sp10[8];
    s32 sp18[4];
    s16 n; /* asm: `sll v0,s3,16; sra s1,v0,16` narrows the counter (s3/s1) that an addiu steps */
    s32 i;
    u8 *b;

    n = 0; /* narrow s16 counter n with a separate widened copy i, as the original keeps both registers */
    do {
        i = n;
        b = (u8 *)arg0 + i; /* PS1-layout */
        /* PS1-layout: b is the byte-strided animation state of sprite i: b[0xC] step index, b[0x11] frame countdown */
        b[0x11] = b[0x11] - 1;
        if (b[0x11] == 0) {
            b[0xC] = b[0xC] + 1; /* PS1-layout */
            if (D_80118AEC[i][b[0xC]].frame == 0xFF) { /* PS1-layout */
                b[0xC] = 0; /* PS1-layout */
            }
            b[0x11] = D_80118AEC[i][b[0xC]].time; /* PS1-layout */
            func_8002DC84(sp18, *(s32 *)((u8 *)arg0 + D_80118C2C[i] * 4 + 0x1C) /* PS1-layout */, 0, 2);
            func_8002DD1C(sp10, sp18[2], D_80118C24[i]);
            sp10[0] = D_80118C10[i][0] + ((u32)D_80118AEC[i][b[0xC]].frame << 6); /* PS1-layout */
            sp10[2] = D_80118C10[i][1] + ((u32)D_80118AEC[i][b[0xC]].frame << 6); /* PS1-layout */
            sp10[4] = D_80118C10[i][2] + ((u32)D_80118AEC[i][b[0xC]].frame << 6); /* PS1-layout */
            sp10[6] = D_80118C10[i][3] + ((u32)D_80118AEC[i][b[0xC]].frame << 6); /* PS1-layout */
            func_8002DE04((s32 (*)[2])PS1_P(s32, (u32)sp18[2]), D_80118C24[i], (s32 *)sp10);
        }
        n++;
    } while (n < 5);
}

extern u32 D_80118C3C[];

void func_80114960(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80118C3C[arg0->f08])(arg0);
}

void func_8011499C(StgRec *arg0) {
    arg0->f08 = 1;
}

void func_801149A8(StgRec *arg0) {
    if (func_8001DA58(0x60CU) != 0) {
        arg0->f08 = 2;
        arg0->f09 = 0;
    }
}

void func_80043340(s16 arg0, s32 arg1);
void func_8001A008(u16 arg0, s32 arg1, s32 arg2);
s32 func_8005382C(s32 slot, u32 text, s32 entry);
extern s32 D_8008CE04;
extern s32 D_8008CE3C;

void func_801149E4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            *(u32 *)((u8 *)(pl) + 0xC) = 0; /* PS1-layout */
            arg0->f09++;
        }
        break;
    case 1:
        pl->f448 = 0x30;
        arg0->f09++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f448 = 0x36;
            func_8005382C(0, D_8008CE04, -1);
            func_8001A008(0x13F, 0, 0);
            arg0->f09++;
        }
        break;
    case 3:
        if (pl->fA7 < 0) {
            func_80043340(pl->fB0, 0);
            arg0->f09++;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            func_8005382C(0, D_8008CE3C, -1);
            pl->f448 = 0x35;
            arg0->f09++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            arg0->f09++;
        }
        break;
    case 6:
        if (func_8003A13C() == 0) {
            func_80042314((u8 *)D_800B51B0);
            pl->f184 = 0;
            pl->f00 |= 2;
            arg0->f08 = 1;
            arg0->f09 = 0;
            func_8001DCD0(0x60C);
        }
        break;
    }
}

extern u32 D_80118C48[];

void func_80114B8C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80118C48[arg0->f08])(arg0);
}
u8 *func_80031498(void);
/* one table of three (x, z) halfword pairs at D_80118C54, which the original reaches by two symbols: x through D_80118C54, z through D_80118C56 (= D_80118C54 + 2) */
extern u16 D_80118C54[6];
extern u16 D_80118C56[5];
extern u32 D_80118D50[3];
extern u32 D_80118D54;
extern u32 D_80118D58;
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);

void func_80114BC8(StgRec *arg0) {
    u32 i;
    s32 off;
    s32 tx;
    StgRec *o;

    if (func_8001DA58(0x53U) != 0) {
        arg0->f08 = 2;
        return;
    }
    i = 0;
    off = 0;
    D_80118D50[0] = 0;
    D_80118D54 = 0;
    D_80118D58 = 0;
    do {
        o = (StgRec *)func_80031498();
        if (o != NULL) {
            ((ObjHdr *)o)->flag = 1;
            ((ObjHdr *)o)->kind = 0x11;
            o->f03 = i;
            o->f0C = 0;
            o->f0D = 0;
            /* the table halfword is read into a local before the -1 store: the original loads it first (read in place, the load follows the store) */
            tx = *(u16 *)((u8 *)D_80118C54 + off); /* PS1-layout */
            o->pos.y = -1;
            o->pos.x = tx;
            o->pos.z = *(u16 *)((u8 *)D_80118C56 + off); /* PS1-layout */
            o->f20 = (u32)o->pos.y << 16;
            o->f54 = 0;
            o->f56 = 0;
            o->f58 = 0;
            o->f1C = (u32)o->pos.x << 16;
            o->f24 = (u32)o->pos.z << 16;
            *(u32 *)((u8 *)D_80118D50 + off) = PS1_A(o); /* PS1-layout */
        }
        i++;
        off += 4;
    } while (i < 3);
    func_8001E460(0xC, 1, 3);
    arg0->f08 = 1;
    arg0->f09 = 0;
}

extern u32 D_80118C60[];

void func_80114CF0(StgRec *arg0) {
    PS1_FN(StgFn, D_80118C60[arg0->f09])(arg0);
}
void func_8005D4D4(void);

extern u8 D_80098788;

void func_80114D2C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u16 px, pz; /* u16: widening either local to u32/s32 leaves 1 line differing */

    if (((u16)pl->pos.y > 0xFFD7U) && !(pl->f06 & 0x40) && (D_80098788 == 0) && (func_80042238((u8 *)pl) != 0)) {
        func_8001A008(0x32, 0, 0);
        func_8001DA8C(0x64BU);
        func_8005D4D4();
        pl->kind = 3;
        pl->f09 = 1;
        pl->fBD |= 0x10;
        /* The stores are grouped savedPos then savedFix and pos.x/pos.z are cached in locals at their first read: this order
         * is the one that schedules like the original (rereading pos.x, pos.z in each statement gives a different schedule). */
        px = pl->pos.x;
        pl->savedPos.x = px;
        pl->savedPos.y = pl->pos.y;
        pz = pl->pos.z;
        pl->savedPos.z = pz;
        pl->savedFix.x = (u32)px << 0x10;
        pl->savedFix.y = (u32)(u16)pl->pos.y << 0x10;
        pl->savedFix.z = (u32)pz << 0x10;
        pl->f448 = 0;
        pl->savedRot.x = pl->rot.x;
        pl->savedRot.y = pl->rot.y;
        pl->savedRot.z = pl->rot.z;
        func_80053A08(0, 0x14);
        arg0->f09++;
    }
}

void Hud_row_take(u8 *, s32, s32, s32, s32);
extern s32 D_80118C74;
extern s32 D_80118C78;
extern s32 D_80118C7C;

void func_80114E98(StgRec *arg0) {
    if (!(D_80098A58 & 0x08000000)) {
        func_80042314(D_800B51B0);
        ((PL_WORK *)D_800B51B0)->fBD &= 0xBF;
        PS1_P(StgRec, D_80118D50[0])->f0D = 1;
        PS1_P(StgRec, D_80118D54)->f0D = 1;
        PS1_P(StgRec, D_80118D58)->f0D = 1;
        Hud_row_take(PS1_P(u8, D_80118D50[0]), 0, 0, 0x51, D_80118C74);
        Hud_row_take(PS1_P(u8, D_80118D54), 0, 0x14, 0x51, D_80118C78);
        Hud_row_take(PS1_P(u8, D_80118D58), 0, 0x28, 0x51, D_80118C7C);
        arg0->f09++;
    }
}
void func_8001D854(u8 arg0);
void func_8005D4E8(void);
void func_8005D7C0(void);

void func_80114F98(StgRec *arg0) {
    s32 temp_v1;
    u32 var_a2;
    u32 var_a1;
    u32 *var_a0;
    u32 temp_v0;

    var_a2 = 0;
    var_a1 = 0;
    var_a0 = D_80118D50;
    do {
        temp_v0 = *var_a0;
        var_a0++;
        var_a1++;
        temp_v1 = var_a2 | *(u16 *)((u8 *)PS1_P(StgRec, temp_v0) + 0x6E) /* PS1-layout */;
        var_a2 = temp_v1;
    } while (var_a1 < 3U);
    if ((((u32)temp_v1 << 0x10) == 0) && (D_80098788 == 0)) {
        func_8001D854(0x10);
        func_8001DCD0(0x64B);
        func_8001DA8C(0x53);
        func_8005D4E8();
        func_80053A08(0, 0x15);
        func_8001E460(0xC, 0, 3);
        func_8005D7C0();
        arg0->f09 = (u8)(arg0->f09 + 1);
    }
}

void func_80115060(StgRec *arg0) {
    if (D_80098788 == 0) {
        func_8001A008(0x31, 0, 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}


void func_801150B0(StgRec *arg0) {
    if (!(D_80098A58 & 0x08000000)) {
        arg0->f08 = 2;
    }
}

void func_801150D4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_800319F4(arg0);
}

void func_80017C30(u32 arg0);
extern s16 D_80098A72;
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern s8 D_800C356C;
extern s8 D_800C356D[], D_800C3570[], D_800C3571[];
extern u32 D_80118C80[];

void func_801150F4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *flags;

    switch (arg0->f08) {
    case 0:
        if (func_8001DA58(D_80118C80[arg0->f03]) != 0) {
            /* the flag byte through a pointer: cc1 shares its address between the load and the store; PL_WORK->fBD |= 0x40 forms it twice */
            flags = &((PL_WORK *)D_800B51B0)->fBD;
            *flags |= 0x40;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80017C30(0xA);
            func_8001D854(0x10);
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 2:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            D_800C356C = 2;
            D_800C356E = 0x16;
            D_800C356F = (arg0->f03 == 0) * 2; /* stored here, not last: this order makes cc1 load f03 before the halfword stores */
            D_800C3560[0] = 0;
            D_800C3562[0] = 0;
            D_800C3564[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            *(u8 *)D_800C3571 = 0xFF; /* u8 store: an s8 store of 0xFF would load -1 */
            *(u8 *)D_800C3570 = 0xFF;
            func_800319F4((u8 *)arg0);
        }
        break;
    }
}

u8 *func_800317AC(s32 arg0);
void func_80115268(ObjHdr *arg0) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4((u8 *)arg0);
}
