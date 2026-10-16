#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "mojislot.h"
#include "stgqueue.h"
#include "gte.h"
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
extern u8 D_80130610[];
s32 func_8003648C(void *, u8 *);
s16 func_8010BE58(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80117758(void *arg0);
s32 func_80107110(s32 arg0);
void func_801022DC(s32 arg0, s32 arg1);
void func_80017C30(u32);
void func_8002F9C4(u8 *, u8 *);
void func_800322A8(u8 *, s32, s32);
void func_80032488(void *);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);
extern s8 D_800B5320;
extern u32 D_8012D648[], D_8012D7C0[], D_8012D81C[], D_8012D8FC[], D_8012D984[], D_8012DA0C[];
void func_801006F8(void);
extern u32 D_800989FC;
void func_8010097C(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8012E8DC[];
extern u8 D_800989F8[];
void func_8010098C(void);
void func_8001DF10();
extern s32 D_8012E944;
void func_80100B70(StgRec *arg0);
void func_80100C24(StgRec *arg0);
void func_80100C54(StgRec *arg0);
void func_80100C5C(StgRec *arg0);
void func_80100C8C(StgRec *arg0);
void func_80100C94(StgRec *arg0);
void func_80100C9C(StgRec *arg0);
void func_80100CA4(StgRec *arg0);
void func_80100CAC(StgRec *arg0);
void func_80100CB4(StgRec *arg0);
void func_80100CBC(StgRec *arg0);
void func_80100CC4(StgRec *arg0);
void func_80100CCC(StgRec *arg0);
void func_80100DB8(StgRec *arg0);
extern u32 D_8012E94C[];
void func_80100DC0(StgRec *arg0);
void Cd_enqueue_4_id(u32);
s32 Cd_is_busy(void);
s32 func_8001D878(void);
void func_8001F158();
void func_8001F158(void);
void func_80101304(StgRec *arg0);
void func_801013D4(void);
s32 func_8003AC9C(s32 slot, s32 key);
extern u8 D_8012E958[];
extern s16 D_801396F4;
void func_801013DC(StgRec *arg0);
void func_80101494(void);
void func_8010149C(void);
void func_8010158C(StgRec *arg0);
void func_801015E4(void);
void func_801015EC(void);
void func_801015F4(void);
void func_801015FC(void);
void func_80101604(void);
void func_801017F4(void);
void func_801017FC(void);
void func_80101804(void);
void func_8010180C(void);
void func_80101814(void);
void func_8010181C(void);
void func_80101824(void);
void func_8010182C(StgRec *arg0);
void func_80101884(void);
void func_8010188C(void);
void func_80101894(void);
void func_8010189C(StgRec *arg0);
void func_8010194C(void);
void func_80101A8C(StgRec *arg0);
void func_80101AC0(StgRec *arg0);
void func_80101B38(s32 arg0);
void func_80101B58(s32 arg0);
void func_80101BF0(StgRec *arg0);
void func_80101DB8(void);
void func_80101DC0(StgRec *arg0);
void func_80101FFC(StgRec *arg0);
void func_80102030(StgRec *arg0);
void func_80102198(void);
void func_801021A0(void);
void func_801021A8(StgRec *arg0);
void func_801021FC(StgRec *arg0);
void func_80102288(void);
void func_80102290(StgRec *arg0);
extern u8 D_80139702;
extern u8 D_80139701;
extern u8 D_80139700;
extern u32 D_8012F74C[];
extern u32 D_80139708;
void func_80102438(s32 arg0);
extern u8 D_80139705;
extern u8 D_80139704;
extern u8 D_80139703;
extern u32 D_8012F794[];
extern u32 D_8013970C;
void func_80102470(s32 arg0);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern s8 D_800C356E;
extern s8 D_800C356F;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_80102590(s32 arg0);
u8 *func_80031618(void);
void func_8010282C(StgRec *arg0, s32 arg1);
void func_801029E8(StgRec *arg0);
void func_80102A50(StgRec *arg0);
void func_801024A8();
void func_80102C14(StgRec *arg0);
void func_80102CA4(StgRec *arg0);
void func_8010282C(StgRec *, s32);
extern u8 D_8012F7CC[0x14]; /* a 0x14-byte spawn record */
void func_80102E8C(StgRec *arg0);
extern s32 D_800BBACC;
extern s32 D_800BBAD0;
extern s16 D_800BBAD4;
extern s16 D_800BBAD6;
extern u8 D_8012F7E0[0x14]; /* a 0x14-byte spawn record */
extern s8 D_800BBAC8;
void func_80102F20(StgRec *arg0);
extern s32 D_800BBB04;
extern s32 D_800BBB08;
extern s16 D_800BBB0C;
extern s16 D_800BBB0E;
extern u8 D_8012F7F4[0x14]; /* a 0x14-byte spawn record */
extern s8 D_800BBB00;
void func_80102FEC(StgRec *arg0);
void func_801030A8(StgRec *arg0);
extern s8 D_800BBB38;
extern u8 D_8012F808[];
void func_801030EC(StgRec *arg0);
void func_8010317C(StgRec *arg0);
void func_801033FC(StgRec *arg0);
extern u32 D_8012FED8[];
void func_801039A0(StgRec *arg0);
extern u8 D_80139716;
extern u8 D_80139715;
extern u8 D_80139714;
extern u32 D_8012FF0C[];
extern u32 D_8013971C;
void func_801039DC(s32 arg0);
extern u8 D_80139719;
extern u8 D_80139718;
extern u8 D_80139717;
extern u32 D_8012FF50[];
extern u32 D_80139720;
void func_80103A14(s32 arg0);
void func_80103B34(s8 arg0, s16 arg1, s16 arg2, s16 arg3, u16 arg4);
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
/* A tile (TILE, 0x10 bytes) and the draw-mode word (DR_MODE, 0xC bytes) after it, both linked into the display buffer's
 * ordering-table head (0x74) with addPrim. */
void func_80103B9C(s8 arg0);
void func_80103A4C(void);
void func_80104238(StgRec *arg0);
extern u8 D_8012FF78[0x14]; /* a 0x14-byte spawn record */
void func_801042B0(StgRec *arg0);
void func_80104370(void);
extern u8 D_8012FF8C[];
void func_80104378(StgRec *arg0);
void func_80104740(StgRec *arg0);
void func_801048F8(StgRec *arg0);
void func_80104A80(StgRec *arg0);
extern u32 D_80130508[];
void func_80105200(StgRec *arg0);
extern u32 D_80130514[];
void func_8010523C(StgRec *arg0);
void func_8010578C(void);
void func_80105794(void);
extern u8 D_80130534[0x14]; /* a 0x14-byte spawn record */
void func_80106F38(s8);
void func_8010579C(StgRec *arg0);
extern u8 D_80130520[];
extern s8 D_80139734;
void func_80105818(StgRec *arg0);
s32 func_801058F8(void);
extern u8 D_801305FC[0x14]; /* a 0x14-byte spawn record */
void func_80105918(StgRec *arg0);
void func_8010599C(StgRec *arg0);
void func_80105BA8(void);
void func_80105BE0(StgRec *arg0);
extern u8 D_800B55F8;
void func_80106FBC(s32 arg0);
void func_80106FF4(s32 arg0);
void func_80105D30(StgRec *arg0);
void func_80105DA0(StgRec *arg0);
void func_80105DD8(StgRec *arg0);
void func_80105E70(StgRec *arg0);
void func_80105F18(StgRec *arg0);
void func_80106010(void);
void func_80106400(StgRec *arg0);
void func_801064D8(StgRec *arg0);
void func_8010658C(StgRec *arg0);
void func_80106620(void);
extern u8 D_8013064C[];
void func_80106628(StgRec *arg0);
void func_80106B50(StgRec *arg0);
extern u16 D_800B55E8;
extern u16 D_800B55EA;
extern u16 D_800B55EC;
extern u16 D_800B55F2;
void func_80106F38(s8 arg0);
extern u8 D_8013972E;
extern u8 D_8013972D;
extern u8 D_8013972C;
extern u32 D_801314EC[];
extern u32 D_80139724;
extern u8 D_80139731;
extern u8 D_80139730;
extern u8 D_8013972F;
extern u32 D_8013154C[];
extern u32 D_80139728;
void func_80107930(u8 *arg0);
extern u32 D_80131B90[];
void func_80109540(StgRec *arg0);
void func_801098F8(u8 *arg0);
extern u32 D_80131BC0[];
void func_80109918(StgRec *arg0);
extern u8 D_80131BD0[][16];
s32 func_8010BE08(s32);
void func_80109954(StgRec *arg0);
s32 func_8010BD68(s32);
void func_801099C4(StgRec *arg0);
void func_80109A38(StgRec *arg0);
void func_80109AA0(StgRec *arg0);
extern u32 D_80131C10[];
void func_80109ABC(StgRec *arg0);
void func_80109AF8(StgRec *arg0);
extern u8 D_80131C7C[][16];
extern u8 D_80131C3C[];
s32 func_8010BE18(u8);
extern u8 D_80131C9C[];
void func_80109B50(StgRec *arg0);
u8 func_8010BEA8(StgRec *, s32, s32);
void func_80109CB4(StgRec *arg0);
void func_80109D98(u8 *arg0);
s16 func_80031D5C(s32, s32, s32);
void func_80109DC0(StgRec *arg0);
void func_80109E3C(StgRec *arg0);
void func_80109EB8(StgRec *arg0);
void func_80109F1C(StgRec *arg0);
void func_8010A004(StgRec *arg0);
void func_8010A0C0(StgRec *arg0);
void func_8010A164(StgRec *arg0);
extern u32 D_80131CAC[];
void func_8010A1A8(StgRec *arg0);
void func_8010A1E4(StgRec *arg0);
extern u8 D_80131CD8[][16];
extern u8 D_80131CC8[];
void func_8010A218(StgRec *arg0);
void func_8010A688(u8 *arg0);
void func_8010A6B0(StgRec *arg0);
void func_8010A758(StgRec *arg0);
extern u32 D_80131D08[];
void func_8010A7E4(StgRec *arg0);
void func_8010A820(StgRec *arg0);
void func_8010AC44(u8 *arg0);
void func_8010AC6C(StgRec *arg0);
void func_8010AD14(StgRec *arg0);
void func_8010AD78(StgRec *arg0);
extern u32 D_80131D74[];
void func_8010ADC8(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_8010AE04(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0;
void func_8010AEF0(StgRec *arg0);
void func_8010AFC4(StgRec *arg0);
u8 func_8010B068(StgRec *);
void func_8010B0EC(StgRec *arg0);
extern u32 D_80131D84[];
void func_8010B1B0(StgRec *arg0);
void func_8010B1EC(StgRec *arg0);
void func_8010B2D8(StgRec *arg0);
void func_8010B3AC(StgRec *arg0);
extern u32 D_80131D90[];
void func_8010B470(StgRec *arg0);
void func_8010B4AC(StgRec *arg0);
void func_8010B600(StgRec *arg0);
void func_8010B650(StgRec *arg0);
extern u32 D_80131DA8[];
void func_8010B6B4(StgRec *arg0);
u32 func_8003A13C(void);
void func_8010B850(StgRec *arg0);
s32 func_80039E18(void);
void func_8010B8D8(StgRec *arg0);
void func_8010B990(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010B9E8(StgRec *arg0);
extern u32 D_80131DBC[];
void func_8010BABC(StgRec *arg0);
void func_8010BAF8(StgRec *arg0);
void func_8010BBE0(StgRec *arg0);
void func_8010BC60(StgRec *arg0);
extern u32 D_800B5334;
void func_8010BD00(StgRec *arg0);
s32 func_8010BD68(s32 arg0);
s32 func_8010BE08(s32 arg0);
s32 func_8010BE18(u8 arg0);
extern u8 D_80131B14[];
s16 func_8010BE58(StgRec *arg0, s32 arg1);
void func_8010C254(StgRec *arg0, s16 *arg1);
void func_8010C3CC(StgRec *, s16 *);
void func_8010C8A0(StgRec *arg0);

void func_8010C530(StgRec *arg0, StgRec *arg1, s16 *arg2) {
    switch (arg0->f08) {
    case 0:
        func_8010C3CC(arg0, arg2);
        arg0->fFC = 0xC;
        arg0->f0D = 0;
        arg0->f0E = 0x1E;
        arg0->f0F = 0;
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (arg1->f09 == 5 && arg1->f10 == 1) {
            arg0->f08 += 1;
        }
        break;
    case 2:
        arg0->fAD = 0xFF;
        if (arg1->f09 == 5 && arg1->f10 == 0xA) {
            arg0->f08 += 1;
        }
        break;
    case 3:
        if (arg1->f09 == 6 && arg1->f10 == 1) {
            arg0->f08 += 1;
        }
        break;
    case 4:
        if (arg1->f09 == 0x10 && arg1->f10 == 1) {
            arg0->fAC = 0x19;
            *arg2 = 0;
            arg0->f08 += 1;
        }
        break;
    case 5:
        arg0->fAD = 0xFF;
        func_8010C8A0(arg0);
        if (arg1->f09 == 0x10 && arg1->f10 == 0x1E) {
            arg0->f08 += 1;
        }
        break;
    case 6:
        func_8010C8A0(arg0);
        if (arg1->f09 == 0x11 && arg1->f10 == 1) {
            arg0->f08 += 1;
        }
        break;
    }
}

void func_8010C688(StgRec *arg0, StgRec *arg1, s16 *arg2) {
    switch (arg0->f08) {
    case 0:
        func_8010C3CC(arg0, arg2);
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (arg1->f09 == 6 && arg1->f10 == 5) {
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 2:
        if (arg1->f09 == 7 && arg1->f10 == 1) {
            arg0->fAC = 0x14;
            arg0->fAD = 0xFF;
            *arg2 = 0;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 3:
        arg0->fAD = 0xFF;
        if (arg1->f09 == 0x13 && arg1->f10 == 5) {
            arg0->fFC = 0xF;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 4:
        break;
    }
}

void func_8010C784(StgRec *arg0, StgRec *arg1, s16 *arg2) {
    switch (arg0->f08) {
    case 0:
        func_8010C3CC(arg0, arg2);
        break;
    case 1:
        if (arg1->f09 == 0x1B && arg1->f10 == 0x96) {
            arg0->fAC = 8;
            arg0->f08 += 1;
        }
        break;
    case 2:
        if (arg1->f09 == 0x1B) {
            if (arg1->f10 == 0xE6) {
                arg0->fAC = 0x13;
            }
        }
        if (arg1->f09 == 0x1D && arg1->f10 == 1) {
            arg0->fAC = 0;
            arg0->f08 += 1;
        }
        break;
    case 3:
        if (arg1->f09 == 0x1D && arg1->f10 == 0xCD) {
            arg0->fAC = 8;
            arg0->f08 += 1;
        }
        break;
    case 4:
        if (arg0->fA7 == -1) {
            arg0->fAD = 0xFF;
            arg0->f08 += 1;
        }
        break;
    case 5:
        break;
    }
}

void func_8010C8A0(StgRec *arg0) {
    s8 temp_v0;
    s8 temp_v0_2;
    u8 var_a0;

    temp_v0 = arg0->f0D;
    if (temp_v0 > 0) {
        temp_v0_2 = temp_v0 - 1;
        arg0->f0D = temp_v0_2;
        if (temp_v0_2 == 0) {
            arg0->f0E = (u8)((rand() & 0x1F) + 0x1E);
        }
    } else {
        if ((s8)arg0->f0E > 0) {
            if (!(arg0->f0F & 3)) {
                var_a0 = 0xB;
                if (arg0->fFC == 0xB) {
                    var_a0 = 1;
                }
                arg0->fFC = var_a0;
            }
            arg0->f0E = (u8)(arg0->f0E - 1);
            arg0->f0F = (u8)(arg0->f0F + 1);
            return;
        }
        arg0->f0D = (s8)((rand() & 0xF) + 0xF);
    }
}

void func_8002C8CC(u8 *, s32, s32, s32);
extern u32 D_80131E10[];

void func_8010C96C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80131E10[arg0->f03])(arg0);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

extern u8 D_80131E38[];
extern u8 D_80131E2C[];
void func_80036478(u8 *, u8, u32);
void *func_8010D5B4(void *, s32, s16, s16, s32);
extern u32 D_80098844;
void func_8010CA38(StgRec *arg0) {
    StgPos sp18;
    s32 h;
    s32 t;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x40;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = (u32)h << 0x10;
    arg0->f78 = (s32)PS1_A(D_80131E38);
    arg0->f10 = (s32)PS1_A(D_80131E2C);
    arg0->f44 = 0xA;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f74 = 0;
    arg0->f308 = 0;
    *(StgPos *)((u8 *)arg0 + 0x310) = arg0->pos; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x318) = -0x30; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x31A) = -0x48; /* PS1-layout */
    arg0->f31E = 0x48;
    arg0->f31C = 0;
    *(u32 *)&arg0->f30C = 0x08880000; /* PS1-layout */
    arg0->f30A = 0;
    func_80036478((u8 *)arg0 + 0x328, 0, -0x60);
    func_8010D5B4(&sp18, arg0->f56, *(s16 *)((u8 *)arg0 + 0x318), *(s16 *)((u8 *)arg0 + 0x31A), (s16)arg0->f31C);
    *(StgPos *)((u8 *)arg0 + 0x310) = sp18; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x310) += (u16)arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x312) += (u16)arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x314) += (u16)arg0->pos.z; /* PS1-layout */
    t = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8];
    arg0->f09 = 0;
    arg0->f6E = t;
    arg0->fB0 = t;
    arg0->fB2 = t;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010CBD4);

void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_80131E18[];

void func_8010D00C(StgRec *arg0) {
    u8 *temp_s1;

    arg0->fAD = arg0->fAC;
    temp_s1 = (u8 *)arg0 + 0x308; /* PS1-layout */
    arg0->f15E = 0x4210;
    if (arg0->f08 != 0) {
        if (func_8003648C((u8 *)arg0 + 0x328, (u8 *)arg0) != 0) { /* PS1-layout */
            *(u16 *)temp_s1 = *(u16 *)temp_s1 | 1;
        } else {
            *(u16 *)temp_s1 = *(u16 *)temp_s1 & 0xFFFE;
        }
    }
    PS1_FN(StgFn, D_80131E18[arg0->f08])(arg0);
    if (arg0->f08 == 0) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000000);
    } else {
        func_800341BC(temp_s1 + 8 /* PS1-layout */, *(s16 *)(temp_s1 + 0x16 /* PS1-layout */), 0, 0x8000, arg0->f01, temp_s1 + 0x18 /* PS1-layout */, *(s32 *)(temp_s1 + 4 /* PS1-layout */), 0, 0);
    }
    if (arg0->fAD == (u8)arg0->fAC) {
        func_80032488(arg0);
    }
    *(s32 *)(temp_s1 + 0x18) = 0; /* PS1-layout */
}

s32 func_8010D4B4(StgRec *);
extern u32 D_8008CE74;

void func_8010D124(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *sub = (u8 *)arg0 + 0x308; /* PS1-layout: the sub-record, its address is formed before the switch as in the original */

    switch (arg0->f09) {
    case 0:
        func_8010CA38(arg0);
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->f09++;
        break;
    case 1:
        if (pl->f184 == PS1_A(arg0)) {
            if (func_8010D4B4(arg0) & 0xFF) { /* matching form: the mask tests the byte result (without it the test is on the full word) */
                arg0->f09++;
            } else {
                pl->f184 = 0;
            }
        }
        break;
    case 2:
        arg0->f09++;
        break;
    case 3:
        func_8005382C(4, D_8008CE74, -1);
        func_800322A8((u8 *)arg0, 1, 0);
        func_8001A050(0x103, &arg0->pos);
        arg0->f09++;
        /* fallthrough */
    case 4:
        pl->f184 = 0;
        arg0->state = 1;
        arg0->f09++;
        break;
    case 5:
        arg0->state--;
        if (arg0->state == 0) {
            arg0->f08 = 1;
            arg0->f09 = 0;
            arg0->state = 0x2D;
            *(u32 *)(sub + 4) = 0x048C0002; /* PS1-layout */
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010D284);

void func_8010D54C(void *);
s32 func_8010D694(StgRec *arg0);

void func_8010D2F4(StgRec *arg0) {
    u16 *flags = &arg0->f308;

    switch (arg0->f09) {
    case 0:
        if (*flags & 1) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 1:
    case 3:
    case 5:
        if (func_8010D694(arg0) & 0xFF) {
            arg0->state = 4;
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 2:
    case 4:
    case 6:
        arg0->state = arg0->state - 1;
        if (!(arg0->state & 0xFF)) {
            arg0->f09 = arg0->f09 + 1;
        }
        break;
    case 7:
        arg0->f08 = 1;
        arg0->f09 = 0;
        arg0->state = 0x1E;
        break;
    }
    func_8010D54C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010D3D0);

void func_8010D448(StgRec *arg0) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010D468);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010D4B4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010D54C);

void *func_8010D5B4(void *arg0, s32 arg1, s16 arg2, s16 arg3, s32 arg4) {
    StgPos in;
    StgPos out;
    s32 mtx[8];
    s16 var_s2;
    s16 var_s1;
    s32 var_a0;

    var_a0 = arg1;
    var_s2 = arg2;
    var_s1 = arg4;
    if (arg2 < 0) {
        var_s2 = -arg2;
        var_s1 = -arg4;
        var_a0 += 0x800;
    }
    mtx[0] = 0x1000;
    mtx[1] = 0;
    mtx[2] = 0x1000;
    mtx[3] = 0;
    mtx[4] = 0x1000;
    mtx[5] = 0;
    mtx[6] = 0;
    mtx[7] = 0;
    RotMatrixY(var_a0, (MATRIX *)mtx);
    in.x = var_s1;
    in.y = arg3;
    in.z = -var_s2;
    ApplyMatrixSV((MATRIX *)mtx, (SVECTOR *)&in, (SVECTOR *)&out);
    *(StgPos *)arg0 = out;
    return arg0;
}

s32 func_8010D694(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *r;
    StgMove *m;
    u16 f56;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        m = (StgMove *)temp_v0;
        r = (StgMove *)arg0;
        temp_v0[0] = 3;
        temp_v0[2] = 6;
        temp_v0[3] = 0;
        func_8002FEA4((u8 *)arg0, 0x6E, 0, 0);
        r->pos.y -= 0x3C;
        m->pos = r->pos;
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        f56 = (u16)arg0->f56;
        *(u32 *)(temp_v0 + 0x9C) = 0x20; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xA0) = 0x10; /* PS1-layout */
        *(u16 *)(temp_v0 + 0x64) = f56; /* PS1-layout */
        r->pos = r->pos2;
        r->fix = r->fix2;
        func_8001A050(0xB2, &r->pos);
    }
    return temp_v0 != NULL;
}

extern u32 D_80131E44[];

void func_8010D7AC(StgRec *arg0) {
    PS1_FN(StgFn, D_80131E44[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010D7E8);

extern u32 D_80131E5C[];
void func_8010DA60(StgRec *);
void func_8010DD24(StgRec *);
void func_8010DDAC(StgRec *);

void func_8010D914(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    u8 *s1;

    s1 = (u8 *)arg0 + 0x348; /* PS1-layout; set first so it lives in a saved register */
    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    arg0->f15E = 0x4210;
    arg0->fAD = arg0->fAC;
    *((u8 *)arg0 + 0x75) = arg0->f74; /* PS1-layout */
    func_8010DA60(arg0);
    if (arg0->f08 != 2) {
        *(s32 *)((u8 *)arg0 + 0x358) = func_8003648C(s1, (u8 *)arg0); /* PS1-layout */
        PS1_FN(StgFn, D_80131E5C[arg0->f09])(arg0);
        if ((u8)arg0->fAC != arg0->fAD) {
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        } else {
            func_80032488(arg0);
        }
        func_8010DDAC(arg0);
        func_8010DD24(arg0);
        if (arg0->f00 & 2) {
            func_8002C8CC((u8 *)arg0, 0x78, 0x200, 0);
        }
    }
}

/* The record seen up to its halfword counter at 0x386 (PS1-layout: StgRec has only a pad byte there). A struct member access keeps the store order
 * of the original; a plain u16 cast at +0x386 hoists the store. */
typedef struct {
    u8 pad0[0x386];
    u16 f386;       /* 0x386 */
} StgRec386;
PS1_LAYOUT(StgRec386, 0x388);
void func_80047148(void *, void *);
void func_8010DC90(void *);
void func_8010DA60(StgRec *r) {
    s32 dmg;
    u8 st;
    s32 hit;
    u8 lim;
    s16 t;
    StgFx *fx;

    if (r->fB2 != 0) {
        r->fB2 = r->fB2 - 1;
    }
    dmg = *(u32 *)((u8 *)r + 0x368) & 16777215; /* PS1-layout: the word over f368 and f36A */
    if (dmg == 0) {
        return;
    }
    st = r->f09;
    hit = st == 6; /* the flag form, not st == 6 || st == 8: that one compiles to two branches */
    if (st == 8) {
        hit = 1;
    }
    if (hit) {
        func_8001A050(0xA3, &r->pos);
        return;
    }
    lim = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[9];
    if (st == 7) {
        r->f6E = (u16)r->f6E - dmg;
        func_8001A050(0xA0, &r->pos);
        r->f15E = 0x7FFF;
        if (r->f6E <= 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0;
                fx->f38 = r->pos;
            }
            func_80047148(r, &r->pos);
            r->f08 = 2;
            r->f09 = 0;
            r->state = 0;
            return;
        }
        t = ((StgRec386 *)r)->f386 + dmg; /* PS1-layout */
        ((StgRec386 *)r)->f386 = t; /* PS1-layout */
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->fAC = 5;
            func_8010DC90(r);
            r->f09 = 8;
            r->state = 0;
            return;
        }
    } else {
        t = (u16)r->fB2 + dmg;
        r->fB2 = t;
        if ((*(u32 *)((u8 *)r + 0x368) & 0x20000000) /* PS1-layout */ || (t >= lim * 16)) {
            r->fAC = 3;
            r->fB2 = 0;
            ((StgRec386 *)r)->f386 = 0; /* PS1-layout */
            *(u32 *)((u8 *)r + 0x378) = PS1_P(u8, PS1_P(u32, D_80098844)[r->f02])[0xB] | 0x01000000; /* PS1-layout: the word over f378 and f37A */
            func_8010DC90(r);
            r->f09 = 6;
            r->state = 0;
            return;
        }
        func_8001A050(0xA3, &r->pos);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010DC90);

void func_8010DD24(StgRec *r) {
    *(u32 *)&r->f368 = 0;
    *(StgPos *)((u8 *)r + 0x360) /* PS1-layout */ = ((StgMove *)r)->pos;
    r->f362 = r->f362 - 0x50;
    func_800341BC((u8 *)r + 0x360 /* PS1-layout */, 0x50, 0, 0x8000, r->f01, (u8 *)r + 0x368 /* PS1-layout */, *(u32 *)&r->f378 | 0x04080000, 0x800000, 0);
}

s32 func_8004B414(u8 *rec);
s32 func_80048E6C(u8 *rec);
void func_8010DDAC(StgRec *r) {
    u8 *s1;
    s32 v;

    *(u32 *)((u8 *)r + 0x35C) = 0; /* PS1-layout */
    s1 = (u8 *)r + 0x348; /* PS1-layout */
    if (func_8004B414((u8 *)r) & 0xF00) {
        *(u32 *)((u8 *)r + 0x35C) |= 1; /* PS1-layout */
    }
    if ((s8)r->f74 == 0) {
        v = func_80048E6C((u8 *)r);
        if (v != *(s16 *)((u8 *)r + 0x2E)) { /* PS1-layout */
            if ((s8)r->pad75[0] == 0) {
                ((StgMove *)r)->pos = ((StgMove *)r)->pos2; /* PS1-layout */
                ((StgMove *)r)->fix = ((StgMove *)r)->fix2; /* PS1-layout */
                *(u32 *)((u8 *)r + 0x35C) |= 4; /* PS1-layout */
            }
        } else {
            ((StgMove *)r)->pos.y = v; /* PS1-layout */
            ((StgMove *)r)->fix.y = (s32)((u32)v << 0x10); /* PS1-layout */
        }
        *(u32 *)(s1 + 0x14) |= 2; /* PS1-layout */
    }
}

void func_8010DEA4(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0x358) /* PS1-layout */ != 0) {
        arg0->fAC = 1;
        arg0->f44 = 0x20;
        arg0->f46 = 0;
        arg0->f4E = 0;
        arg0->f09 = 3;
        arg0->state = 0;
    }
}

void func_8010E5F8(StgRec *arg0);
void func_8010DEDC(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = arg0->f37C - 1;
    arg0->f37C = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        func_8010E5F8(arg0);
        return;
    }
    func_8010DEA4(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010DF28);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010DFB8);

void func_8010E624(StgRec *arg0);
s32 func_80031DCC(u8 *a, s32 b, s32 c, u8 *d, s32 e, s32 f);
extern s16 D_800B5206[];
void func_8010E01C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 5) {
        func_8010E624(arg0);
        return;
    }
    arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x40)) & 0xFFF;
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    if ((func_80031DCC((u8 *)arg0 + 0x1C /* PS1-layout */, arg0->f56, 0x400, (u8 *)&pl->fix, D_800B5206[0], 0x800) != 0) && ((u32)arg0->f80 <= 0xF4240U)) {
        arg0->f380 = 0x10;
        arg0->fAC = 2;
        arg0->f09 = 4;
        arg0->state = 0;
    }
}

extern u32 D_80131E80[];

void func_8010E100(StgRec *arg0) {
    PS1_FN(StgFn, D_80131E80[arg0->state])(arg0);
}

void func_8010E13C(StgRec *arg0) {
    s32 var_a1;
    u16 temp_v0;
    u8 temp_v1;
    u8 temp_v2;
    u8 temp_v3;

    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x40)) & 0xFFF);
    temp_v1 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
    var_a1 = temp_v1 == 0;
    if (temp_v1 == 4) {
        var_a1 = 1;
    }
    if (var_a1 != 0) {
        func_8001A050(0x196, (StgPos *)&arg0->pos);
    }
    temp_v0 = arg0->f380 - 1;
    arg0->f380 = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        arg0->f380 = 0x3C;
        arg0->f44 = 0x200;
        arg0->f46 = 0;
        arg0->f4E = 0;
        temp_v2 = *((u8 *)arg0 + 0xA); /* PS1-layout */
        temp_v3 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
        *((u8 *)arg0 + 0xA) = (u8)(temp_v2 + 1); /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0x378) = temp_v3 | 0x01000000; /* PS1-layout */
    }
}

void func_800398F8(s32, s32, s32, u8 *);
void func_8010E21C(StgRec *arg0) {
    s32 var_a0;
    s32 var_s1;
    u16 temp_v0;
    u8 temp_v1;
    u8 temp_v2;
    u8 temp_v3;
    u8 *temp_s2;

    var_s1 = 0;
    temp_s2 = (u8 *)arg0 + 0x348; /* PS1-layout */
    if (*(u32 *)((u8 *)arg0 + 0x35C) & 1) { /* PS1-layout: a word over 0x35C and 0x35E */
        var_s1 = 1;
        if (arg0->f06 & 0x80) {
            func_800398F8(0x1E, 0x3E8, 0x1388, (u8 *)arg0 + 0x14); /* PS1-layout: position at +0x14 */
        }
    }
    temp_v1 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
    var_a0 = temp_v1 == 0;
    if (temp_v1 == 4) {
        var_a0 = 1;
    }
    if (var_a0 != 0) {
        func_8001A050(0x196, (StgPos *)&arg0->pos);
    }
    if (*(u32 *)(temp_s2 + 0x14) & 4) { /* PS1-layout */
        var_s1 = 1;
    }
    temp_v0 = *(s16 *)(temp_s2 + 0x38) - 1;
    *(s16 *)(temp_s2 + 0x38) = temp_v0;
    if (!(temp_v0 & 0xFFFF)) {
        var_s1 = 1;
    }
    if (var_s1 != 0) {
        arg0->fAC = 0;
        temp_v3 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xB];
        *(s16 *)(temp_s2 + 0x38) = 0x30;
        *(u32 *)(temp_s2 + 0x30) = temp_v3 | 0x01000000;
        temp_v2 = *((u8 *)arg0 + 0xA); /* PS1-layout */
        *((u8 *)arg0 + 0xA) = (u8)(temp_v2 + 1); /* PS1-layout */
        return;
    }
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
}

void func_8010E658(StgRec *arg0);
void func_8010E354(StgRec *arg0) {
    u16 temp;

    temp = arg0->f380 - 1;
    arg0->f380 = temp;
    if (!(temp & 0xFFFF)) {
        func_8010E658((StgRec *)arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010E390);

void func_8010E470(StgRec *);
void func_8010E4F0(StgRec *arg0);

void func_8010E430(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010E470(arg0);
    } else {
        func_8010E4F0(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010E470);

void func_8010E564(StgRec *arg0);
void func_8010E588(StgRec *arg0);
void func_8010E4F0(StgRec *arg0) {
    func_8010E564(arg0);
    if ((s8) arg0->f74 == 0) {
        if (arg0->f09 == 6) {
            arg0->fAC = 4;
            arg0->f09 = 7;
            arg0->state = 0;
            return;
        }
        func_8010E624(arg0);
        return;
    }
    func_8010E588(arg0);
}

void func_8010E564(StgRec *arg0) {
    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 1) {
        arg0->f44 = 0;
        arg0->f48 = 0;
    }
}

void func_8010E588(StgRec *arg0) {
    arg0->f74 = 1;
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
    arg0->f46 = (u16) arg0->f46 + (u16) arg0->f4E;
}

void func_8010E5D8(StgRec *arg0) {}

void func_8010E5E0(StgRec *arg0) {
    arg0->f37C = 0x100;
    arg0->fAC = 0;
    arg0->f09 = 0;
    arg0->state = 0;
}

void func_8010E5F8(StgRec *arg0) {
    arg0->fAC = 1;
    arg0->f44 = 0x18;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f37E = 0x40;
    arg0->f09 = 1;
    arg0->state = 0;
}

void func_8010E624(StgRec *arg0) {
    if ((u8) arg0->fAC != 1) {
        arg0->fAC = 1;
    }
    arg0->f09 = 2;
    arg0->state = 0;
    *(s16 *)((u8 *)arg0 + 0x384) = (s16) (((u16) arg0->f56 + 0x800) & 0xFFF); /* PS1-layout */
}

void func_8010E658(StgRec *arg0) {
    arg0->fAC = 2;
    arg0->f44 = -0x80;
    arg0->f382 = 0xC;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f09 = 5;
    arg0->state = 0;
}

void func_8010E688(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010E6A8);

extern u8 D_80131E8C[];
void func_8010E9E4(StgRec *arg0) {
    s32 m;
    s32 h;
    s32 t;
    u8 *tab;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0;
    arg0->f66 = 0;
    arg0->f74 = 0;
    *(u8 *)((u8 *)arg0 + 0x75) = 0; /* PS1-layout */
    arg0->f00 |= 2;
    arg0->f56 = ((u32)(s32)arg0->f0C << 9) & 0xE00;
    func_8002F9C4((u8 *)arg0, 0);
    *(u16 *)&arg0->f158 = 0x200;
    *(u16 *)((u8 *)arg0 + 0x15A) = 0x200; /* PS1-layout */
    arg0->f15C = 0x200;
    func_80036478((u8 *)arg0 + 0x388 /* PS1-layout */, 3, -0xC8);
    tab = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02]);
    m = tab[8] << 4;
    arg0->f78 = (s32)PS1_A(D_80131E8C);
    arg0->f6E = m;
    arg0->fB0 = m;
    arg0->fB2 = m;
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = (u32)h << 0x10;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f15E = 0x4210;
    func_800322A8((u8 *)arg0, 5, 0);
    arg0->sub.f4 = 0xB4;
    arg0->sub.f6 = 0;
    arg0->sub.flags |= 1;
    arg0->f354.z = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xB];
    t = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xC]; /* read before the zero stores, as the original schedules it */
    arg0->f354.w = 0;
    arg0->f35E = 0;
    *(u32 *)((u8 *)arg0 + 0x368) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x36C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x378) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x37C) = 0; /* PS1-layout */
    arg0->f350 = 0;
    arg0->f35C = t;
    *(StgPos *)((u8 *)arg0 + 0x398) = arg0->pos; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010EB74);

s32 func_8010FB10();
extern u32 D_80131EB8[];

void func_8010EC5C(StgRec *arg0) {
    if ((s8)func_8010FB10() < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_80131EB8[arg0->f09])(arg0);
    if (arg0->sub.f4 != 0) {
        arg0->sub.f4 -= 1;
    }
    if (arg0->f350 != 0) {
        arg0->f350 -= 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010ECF0);

void func_8010ED2C(StgRec *arg0) {
    s16 temp_v0;

    if (arg0->fA7 < 0) {
        temp_v0 = (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x400);
        if (temp_v0 >= 0) {
            if (temp_v0 >= 0x69) {
                goto block_5;
            }
        } else if (-temp_v0 >= 0x69) {
block_5:
            arg0->fAC = 0x10;
        }
        arg0->f09 = (u8)(arg0->f09 + 1);
    }
}

void func_8010EDBC(StgRec *arg0) {
    s32 temp_v0;
    s32 temp_v0_2;
    u8 temp_v1;

    temp_v0 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x34);
    arg0->f56 = (s16) (((u16) arg0->f56 + temp_v0) & 0xFFF);
    temp_v1 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
    if ((temp_v1 == 5) || (temp_v1 == 0x14)) {
        func_8001A050(0x1B6, &arg0->pos);
    }
    temp_v0_2 = (s16) temp_v0;
    if (temp_v0_2 >= 0) {
        if (temp_v0_2 < 0x34) {
            goto block_7;
        }
    } else if (-temp_v0_2 < 0x34) {
block_7:
        arg0->fAC = 3;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}

void func_8010EE8C(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *m;

    if ((arg0->fA7 < 0) && (arg0->f350 == 0)) {
        temp_v0 = func_80031518();
        if (temp_v0 != NULL) {
            m = (StgMove *)temp_v0;
            temp_v0[0] = 1;
            temp_v0[2] = 9;
            temp_v0[3] = 3;
            m->pos = *(StgPos *)((u8 *)arg0 + 0x188); /* PS1-layout */
            m->fix.x = (s32)((u32)m->pos.x << 0x10);
            m->fix.y = (s32)((u32)m->pos.y << 0x10);
            m->fix.z = (s32)((u32)m->pos.z << 0x10);
            func_8002FFC4((s16 *)&m->pos, (s32 *)&m->fix, arg0->f56 & 0xFFF, 0x800, 0x140, 0);
            *(u16 *)(temp_v0 + 0x64) = (u16)arg0->f56; /* PS1-layout */
        }
        arg0->f350 = 0xF;
        arg0->fAC = 4;
        arg0->f09 = (u8)(arg0->f09 + 1);
    }
}

void func_8010EF90(StgRec *arg0) {
    if (arg0->fA7 < 0) {
        arg0->fAC = 2;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010EFB8);

s8 func_8010FC90();
extern u32 D_80131ED0[];

void func_8010EFFC(StgRec *arg0) {
    s8 temp_v0;

    temp_v0 = func_8010FC90();
    if (temp_v0 != 0) {
        if (temp_v0 < 0) {
            arg0->f08 = 4;
            arg0->f09 = 0;
            arg0->fAC = 9;
            arg0->sub.f4 = 0;
            arg0->sub.flags = arg0->sub.flags & 0xFFFD;
            return;
        }
    } else if ((s8)func_8010FB10(arg0) < 0) {
        arg0->f08 = 5;
        arg0->f09 = 0;
        return;
    }
    PS1_FN(StgFn, D_80131ED0[arg0->f09])(arg0);
}

void func_8010F0A4(StgRec *arg0) {
    u8 n = arg0->f09;
    u16 flags;
    u16 h;

    arg0->fAC = 5;
    flags = arg0->sub.flags;
    h = *(u16 *)((u8 *)arg0 + 0x34A); /* PS1-layout */
    n = (u8) (n + 1);
    arg0->sub.flags = (u16) (flags | 2);
    arg0->sub.f4 = (s16) ((h & 0x1F) + 0x1E);
    arg0->f09 = n;
}

void func_8010F0D8(StgRec *arg0) {
    s16 temp_v0;

    if (arg0->fA7 < 0) {
        temp_v0 = arg0->sub.f4 - 1;
        arg0->sub.f4 = temp_v0;
        if (((u32)temp_v0 << 0x10) == 0) {
            arg0->fAC = 0;
            arg0->f09 = (u8) (arg0->f09 + 1);
        }
    }
}

void func_8010F11C(StgRec *r) {
    if (r->fA7 < 0) {
        r->f08 = 1;
        r->f09 = 0;
        r->sub.flags &= 0xFFFD;
    }
}

/* Stepped forward drift: the scale follows the sub step count; the mode is chosen from the facing flag when the animation ends. */
void func_8010F148(StgRec *r) {
    s32 sp;
    s16 n;
    s16 m;

    if (!((s32)((u32)func_8010FB10(r) << 0x18) < 0)) {
        n = (u16)r->sub.f4 + 1;
        sp = -(n < 0x1B) & 3;
        r->sub.f4 = n;
        if (n < 0x15) {
            sp = 6;
        }
        if (n < 0xF) {
            sp = 9;
        }
        if (n < 9) {
            sp = 7;
        }
        if (n < 4) {
            sp = 0;
        }
        m = sp; /* halfword copy of the scale: using it directly changes the register allocation */
        r->pos.x = (u16)r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * m) >> 0xC);
        r->pos.z = (u16)r->pos.z + ((rcos(*(s32 *)&r->f354 + 0x800) * m) >> 0xC);
        if (r->fA7 < 0) {
            if (r->f03 == 0) {
                r->f08 = 2;
            } else {
                r->f08 = 6;
            }
            r->f09 = 0;
        }
    } else {
        r->f08 = 5;
        r->f09 = 0;
    }
}

extern u32 D_80131EDC[];

void func_8010F248(StgRec *arg0) {
    PS1_FN(StgFn, D_80131EDC[arg0->f09])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010F284);

/* Stepped drift and rise: forward scale and height step follow the two sub counters; the mode comes from the flags. */
void func_8010F2CC(StgRec *r) {
    s32 sc;
    s32 dy;
    s16 a;
    s16 b;
    s32 v;
    s32 lo;
    u16 n; /* counter kept in a u16 temporary: folding it into the store changes the scheduling */

    a = r->sub.f4;
    dy = 0;
    sc = -(a < 9) & 0x18;
    if (a < 5) {
        sc = 0x38;
    }
    b = r->sub.f6;
    if (b < 9) {
        dy = 0x15;
    }
    if (b < 5) {
        dy = -0x15;
    }
    r->sub.f4 = a + 1;
    b = sc; /* halfword copy of the scale: using it directly changes the register allocation */
    n = (u16)r->sub.f6 + 1;
    r->sub.f6 = n;
    r->pos.x = (u16)r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * b) >> 0xC);
    lo = rcos(*(s32 *)&r->f354 + 0x800) * b;
    r->pos.y = (u16)r->pos.y + dy;
    r->pos.z = (u16)r->pos.z + (lo >> 0xC);
    if (r->fA7 < 0) {
        if (!(r->sub.flags & 8)) {
            r->fAC = 0xB;
        } else {
            r->fAC = 0xE;
        }
        r->f74 = 0;
        r->f09++;
    }
}

/* Forward drift that spawns an effect or sets the mode when the animation ends. */
void func_8010F3E0(StgRec *r) {
    StgSub *sub;
    StgFx *fx;
    s32 v;

    r->pos.x = (u16)r->pos.x + ((rsin(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    r->pos.z = (u16)r->pos.z + ((rcos(*(s32 *)&r->f354 + 0x800) * 5) >> 0xC);
    sub = &r->sub;
    if (r->fA7 < 0) {
        if (r->f6E == 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x41;
                fx->f38 = r->pos;
            }
            /* The two arms are identical on purpose: they reproduce the original's two return paths; one shared return changes the code. */
            if (sub) {
                r->f08 = 7;
                r->f09 = 0;
                return;
            } else {
                r->f08 = 7;
                r->f09 = 0;
                return;
            }
        }
        if (!(r->sub.flags & 8)) {
            r->fAC = 0xC;
        } else {
            r->fAC = 0xF;
        }
        sub->f4 = 0;
        r->f09++;
    }
}

/* Stg_push_step: per-frame step of a stage record (obj) that is pushed along its heading f354, a mode handler reached through the overlay's handler table.
 * The frame counter sub.f4 (step) gives the push distance: 0 below 5, 0x15 below 0xB, 0xA below 0xE, 0 from then on. The counter is incremented, and obj's position x and z
 * move by the push times the sine and cosine (4096 = 1.0) of the heading. When the animation ends (fA7 negative) the mode f08 becomes 2 if f03 is 0, else 6,
 * and f09 is cleared. What the mode values stand for is not known. */
void Stg_push_step(StgRec *obj) {
    s16 step;
    s16 push;

    step = obj->sub.f4;
    push = -(step < 0xE) & 0xA;
    if (step < 0xB) {
        push = 0x15;
    }
    if (step < 5) {
        push = 0;
    }
    obj->sub.f4 = step + 1;
    obj->pos.x = (u16)obj->pos.x + ((rsin(*(s32 *)&obj->f354) * push) >> 0xC);
    obj->pos.z = (u16)obj->pos.z + ((rcos(*(s32 *)&obj->f354) * push) >> 0xC);
    if (obj->fA7 < 0) {
        /* codegen: the mode is stored in each arm (step shared temporary takes another register) */
        if (obj->f03 == 0) {
            obj->f08 = 2;
        } else {
            obj->f08 = 6;
        }
        obj->f09 = 0;
    }
}

extern u32 D_80131EEC[];

void func_8010F5C8(StgRec *arg0) {
    s8 temp_v0;

    if (arg0->f03 != 0) {
        if (*(u32 *)((u8 *)arg0 + 0x368) /* PS1-layout */ & 0x38000000) {
            func_8001A050(0xA3, &arg0->pos);
        }
        if (*(u32 *)((u8 *)arg0 + 0x378) /* PS1-layout */ & 0x38000000) {
            func_8001A050(0xA3, &arg0->pos);
        }
    } else {
        temp_v0 = func_8010FC90(arg0);
        if (temp_v0 != 0) {
            if (temp_v0 < 0) {
                arg0->f08 = 4;
                arg0->f09 = 0;
                arg0->fAC = 9;
                arg0->sub.f4 = 0;
                arg0->sub.flags = arg0->sub.flags & 0xFFFD;
                return;
            }
        } else if ((s8)func_8010FB10(arg0) < 0) {
            arg0->f08 = 5;
            arg0->f09 = 0;
            return;
        }
    }
    PS1_FN(StgFn, D_80131EEC[arg0->f09])(arg0);
}

void func_8010F6CC(StgRec *arg0) {
    if (arg0->f03 != 0) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x398) /* PS1-layout */, arg0->f56, 0x100)) & 0xFFF;
    }
    arg0->fAC = 6;
    arg0->sub.flags |= 2;
    arg0->f09++;
}

/* The record's tail from the counters at 0x348 to the target position at 0x398/0x39C (PS1-layout: StgRec has only pad bytes there). */
typedef struct {
    StgSub counters;
    u8 pad8[0x48];
    s16 x;          /* 0x50 */
    s16 pad52;
    s16 z;          /* 0x54 */
} SeekTail;
PS1_LAYOUT(SeekTail, 0x56);

void func_8010F744(StgRec *arg0) {
    SeekTail *sub;
    s16 vx;
    s16 vz;
    s32 dx;
    s32 dz;
    s16 d;
    s16 a;
    s16 b;

    sub = (SeekTail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    if (arg0->f03 != 0) {
        arg0->f56 = (arg0->f56 + (s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x398) /* PS1-layout */, arg0->f56, 0x100)) & 0xFFF;
    }
    if (arg0->fA7 < 0) {
        vz = 0;
        if (arg0->f03 != 0) {
            vx = 0;
            /* The rsin call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rsin(arg0->f56 + 0x800) * 6) < 0) {
                d = -((rsin(arg0->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rsin(arg0->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = arg0->pos.x;
                b = sub->x;
                dx = a - b;
                if (dx < 0) {
                    dx = b - a;
                }
                vx = dx / d;
            }
            /* The rcos call is repeated in the condition and in each arm: the repeats reproduce the original call sequence (one shared result changes the code). */
            if ((rcos(arg0->f56 + 0x800) * 6) < 0) {
                d = -((rcos(arg0->f56 + 0x800) * 6) >> 0xC);
            } else {
                d = (u32)(rcos(arg0->f56 + 0x800) * 3) >> 0xB;
            }
            if (d != 0) {
                a = arg0->pos.z;
                b = sub->z;
                dz = a - b;
                if (dz < 0) {
                    dz = b - a;
                }
                vz = dz / d;
            }
            if (vx < vz) {
                sub->counters.f4 = vz;
            } else {
                sub->counters.f4 = vx;
            }
        } else {
            arg0->sub.f4 = (*(u16 *)((u8 *)arg0 + 0x34A) & 0x1F) + 0x1E; /* PS1-layout */
        }
        arg0->fAC = 8;
        arg0->f09 = arg0->f09 + 1;
    }
}

void func_8010F9A8(StgRec *r) {
    StgSub *sub;
    s16 t;
    u8 k;

    /* The two arms are identical on purpose: the branch keeps the later sub->f4 reload from being folded into r->sub.f4. */
    if (r->pos.z) {
        sub = &r->sub;
    } else {
        sub = &r->sub;
    }
    if (r->f03 == 0 || (s16)r->sub.f4 != 0) {
        r->pos.x = (u16)r->pos.x + ((rsin(r->f56 + 0x800) * 6) >> 0xC);
        r->pos.z = (u16)r->pos.z + ((rcos(r->f56 + 0x800) * 6) >> 0xC);
        t = sub->f4;
        if (t != 0) {
            sub->f4 = t - 1;
        }
    }
    k = r->fA4;
    if (k == 5 || k == 0x14) {
        func_8001A050(0x1B6, &r->pos);
    }
    if (r->fA7 < 0 && sub->f4 == 0) {
        r->fAC = 7;
        r->f09++;
    }
}

void func_8010FAB0(StgRec *r) {
    if (r->fA7 < 0) {
        r->f08 = 2;
        r->f09 = 0;
        r->sub.flags &= 0xFFFD;
    }
}

void func_8010FADC(u8 *arg0) {
    func_80047148(arg0, arg0 + 0x180);
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010FB10);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8010FC90);

extern u8 D_80131EFC[]; /* 3-byte entries; D_80131EFD and D_80131EFE are the same table, each cc1 symbol named for its byte */
extern u8 D_80131EFD[];
extern u8 D_80131EFE[];
void func_8002FEA4(u8 *, s32, s32, s32);

void func_8010FDE0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        arg0->f03 = D_80131EFD[arg0->f0C * 3];
        arg0->f02 = D_80131EFC[arg0->f0C * 3];
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3 /* PS1-layout */);
        arg0->f02 = 0x49;
        m->rot.x = 0;
        *(s32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
        m->ang.x = 0;
        m->ang.y = 0;
        *(s32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: stored a second time, as the original does */
        arg0->f70 = 0;
        *(s32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
        m->fix.x = m->fix2.x = (s32)((u32)m->pos.x << 16);
        m->fix.z = m->fix2.z = (s32)((u32)m->pos.z << 16);
        m->fix.y = m->fix2.y = (s32)((u32)m->pos.y << 16);
        func_800322A8((u8 *)arg0, 0, 0);
        if (arg0->f0C == 4) {
            arg0->f0D = 0x40;
            arg0->f08 = 2;
            return;
        }
        arg0->f08 = (u8)(arg0->f08 + 1);
        return;
    case 1:
        m->fix.x = m->fix2.x = (s32)((u32)m->pos.x << 16);
        /* z before y: the order the original loads and stores them in */
        m->fix.z = m->fix2.z = (s32)((u32)m->pos.z << 16);
        m->fix.y = m->fix2.y = (s32)((u32)m->pos.y << 16);
        func_80032488(arg0);
        func_8002C8CC((u8 *)arg0, D_80131EFE[arg0->f0C * 3], 0x200, 0);
        return;
    case 2:
        arg0->f0D = (s8)(arg0->f0D - 1);
        func_8002FEA4((u8 *)arg0, 0x20, 0, 0);
        if (arg0->f0D == 0) {
            arg0->f08 = 1;
        }
        /* the tail of case 1 written out again (the original jumps into it); cc1 merges the two */
        func_80032488(arg0);
        func_8002C8CC((u8 *)arg0, D_80131EFE[arg0->f0C * 3], 0x200, 0);
        return;
    }
}

extern u32 D_80131F14[];

typedef void StgFnU8(u8 *);

void func_8010FFD8(ObjHdr *arg0) {
    StgRec *r = (StgRec *)arg0;

    ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
    ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
    ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
    r->f15E = 0x4210;
    *(u16 *)((u8 *)r + 0x3B2) = rand(); /* PS1-layout */
    PS1_FN(StgFnU8, D_80131F14[r->f08])((u8 *)r);
    *(u32 *)&r->f350 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80110090);

extern u32 D_80131F20[];

void func_801101F4(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *s1;
    u8 *s2;
    s32 dmg;
    u16 tm;
    u8 fl;
    u8 st;
    s16 ht;

    s1 = (u8 *)arg0 + 0x348; /* PS1-layout */
    s2 = (u8 *)arg0 + 0x1D8; /* PS1-layout */
    if (func_8003648C((u8 *)arg0 + 0x360, (u8 *)arg0) == 0) { /* PS1-layout */
        *((u8 *)arg0 + 0x3B4) = *((u8 *)arg0 + 0x3B4) & 0xEF; /* PS1-layout */
    } else {
        *((u8 *)arg0 + 0x3B4) = *((u8 *)arg0 + 0x3B4) | 0x10; /* PS1-layout */
    }
    if (*(u16 *)(s1 + 0x66) != 0) { /* PS1-layout */
        *(u16 *)(s1 + 0x66) = *(u16 *)(s1 + 0x66) - 1; /* PS1-layout */
    }
    dmg = *(u32 *)(s1 + 8) & 16777215; /* PS1-layout: the damage word's low 24 bits */
    if (dmg != 0) {
        /* Matching form: f6E is read twice (the old value to fB2, then the subtraction); one temporary compiles to a single load. */
        arg0->fB2 = (u16)arg0->f6E;
        arg0->f6E = (u16)arg0->f6E - dmg;
        if (arg0->f6E <= 0) {
            *(s1 + 0x6C) = *(s1 + 0x6C) & 0xF7; /* PS1-layout */
            arg0->fAC = 9;
            arg0->f09 = 5;
            arg0->fAD = 9;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
            *(u16 *)s2 = 0; /* PS1-layout */
            *(s2 + 5) = 0; /* PS1-layout */
        } else {
            fl = *(s1 + 0x6C); /* PS1-layout */
            tm = *(u16 *)(s1 + 0x66) + dmg; /* PS1-layout */
            *(u16 *)(s1 + 0x66) = tm; /* PS1-layout */
            if (!(fl & 4) && tm >= PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9] * 0x10) { /* PS1-layout: byte +9 of the translated per-kind record */
                *(s1 + 0x6C) = fl | 4; /* PS1-layout */
                *(u16 *)(s1 + 0x66) = 0; /* PS1-layout */
                arg0->fAC = 9;
                arg0->f09 = 4;
                arg0->state = 0;
                arg0->fAD = 9;
                func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                func_8001A050(0xA2, &arg0->pos);
            } else {
                func_8001A050(0xA0, &arg0->pos);
                st = arg0->f09;
                if (st != 2 && st != 4) {
                    arg0->f09 = 3;
                    if ((u8)arg0->fAC == 0) {
                        arg0->fAC = 1;
                        arg0->fAD = 1;
                        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
                    }
                }
            }
            arg0->f15E = 0x7FFF;
        }
    }
    if (*(s1 + 0x6C) & 8) { /* PS1-layout */
        st = arg0->f09;
        if (st != 2 && ((*(u32 *)(s1 + 0x60) & 0xF00) || st == 1)) { /* PS1-layout */
            arg0->f09 = 1;
        }
    }
    PS1_FN(StgFn, D_80131F20[arg0->f09])(arg0);
    func_80032488(arg0);
    if (arg0->fA6 & 0x40) {
        func_8001A050(0x1BD, &arg0->pos);
    }
    *(s32 *)(s1 + 0x60) = func_8004B414((u8 *)arg0); /* PS1-layout */
    ht = func_80048E6C((u8 *)arg0);
    arg0->pos.y = ht;
    arg0->f20 = (s32)((u32)(s32)ht << 0x10);
    if ((*(s1 + 0x6C) & 8) && arg0->f09 != 1 && (*(u32 *)(s1 + 0x60) & 0xF00)) { /* PS1-layout */
        *(s16 *)(s1 + 0x64) = (arg0->f56 + 0x800) & 0xFFF; /* PS1-layout */
        if (arg0->f56 - arg0->f5E > 0) {
            arg0->f0C = 0;
        } else {
            arg0->f0C = 1;
        }
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xA0, 0x200, 0);
    }
    if (*(s1 + 0x6C) & 8) { /* PS1-layout */
        *(u16 *)s1 = *(u16 *)&arg0->f180[0].vx; /* PS1-layout */
        *(s16 *)(s1 + 2) = *(u16 *)&arg0->f180[0].vy - 0x2E; /* PS1-layout */
        *(u16 *)(s1 + 4) = *(u16 *)&arg0->f180[0].vz; /* PS1-layout */
        func_800341BC(s1, 0xE0, 0, 0x8000, arg0->f01, s1 + 8 /* PS1-layout */, *((s8 *)arg0 + 0x73) | 0x04080000, 0, 0); /* PS1-layout */
    }
}

void func_8011057C(u8 *arg0) {
    func_80031824(arg0);
}

void func_8011059C(StgRec *arg0) {
    u8 *s2 = (u8 *)arg0 + 0x348; /* PS1-layout */
    s16 t;
    u32 k;
    u8 st;
    u8 flags;
    s16 *tmr = &arg0->f1D8; /* the stores of 0x78 and 0 go through this pointer, the other accesses name the field: matching form */

    if (*((u8 *)arg0 + 0x3B4) /* PS1-layout */ & 0x20) {
        t = arg0->f1D8;
        if (t == 0) {
            k = arg0->f3B2 & 0xF;
            if (k < 4U) {
                arg0->state = 1;
            } else if (k < 7U) {
                arg0->state = 2;
            } else if (k < 0xAU) {
                arg0->state = 3;
            } else {
                arg0->state = 0;
                arg0->fAC = 0;
                func_800322A8((u8 *)arg0, 0, 0);
            }
            *tmr = 0x78;
        } else {
            arg0->f1D8 = t - 1;
        }
        if (arg0->state != 0) {
            if ((u8)arg0->fAC != 1) {
                arg0->fAC = 1;
                func_800322A8((u8 *)arg0, 1, 0);
                arg0->fAD = arg0->fAC;
            }
            st = arg0->state;
            if (st == 1) {
                arg0->f56 = (arg0->f56 + 0x20) & 0xFFF;
            } else if (st == 2) {
                arg0->f56 = (arg0->f56 - 0x20) & 0xFFF;
            }
            func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        }
    }
    flags = s2[0x6C];
    if (flags & 0x10) {
        s2[0x6C] = flags | 0x20;
        arg0->f09 = 2;
        arg0->f0B = 0;
        *tmr = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_8011072C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80110778);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80110C64);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80110CF4);

void func_80110D8C(StgRec *arg0) {
    u32 k;

    if (arg0->f0B == 0) {
        arg0->f1DC = 0;
        k = arg0->f3B2 & 7;
        arg0->f0E = 0;
        if (k < 4) {
            arg0->fAC = 2;
            arg0->f0B = 1;
            arg0->fAD = 2;
            func_800322A8((u8 *)arg0, (u8) arg0->fAC, 0);
        } else if (k < 6) {
            arg0->fAC = 3;
            arg0->f0B = 2;
            arg0->fAD = 3;
            func_800322A8((u8 *)arg0, (u8) arg0->fAC, 0);
        } else {
            arg0->fAC = 6;
            arg0->f0B = 3;
            arg0->fAD = 6;
            func_800322A8((u8 *)arg0, (u8) arg0->fAC, 0);
        }
    }
}

void func_80110E20(StgRec *r) {
    s32 temp_v0;
    u8 *flags;

    flags = (u8 *)r + 0x3B4; /* PS1-layout */
    temp_v0 = func_80031BEC((SVECTOR *)&((StgMove *)r)->pos, (SVECTOR *)D_800B51C4, r->f56 & 0xFFF, 0x20);
    r->f56 = (s16) ((r->f56 + temp_v0) & 0xFFF);
    if (*flags & 0x10) {
        r->f09 = 2;
        r->f0B = 0;
        r->f1D8 = 0;
        *flags = (u8) (*flags | 0x20);
        return;
    }
    if (((u32)temp_v0 << 0x10) == 0) {
        r->f09 = 0;
        r->state = 0;
        r->f1D8 = 0;
    }
}

void func_80110EB8(StgRec *r) {
    u8 *flags;

    flags = (u8 *)r + 0x3B4; /* PS1-layout */
    if ((r->fA7 == -1) || (r->state == 1)) {
        r->state = 1;
        *flags = (u8) (*flags & 0xFB);
        if (r->fAD != 1) {
            r->fAC = 1;
            r->fAD = 1;
            func_800322A8((u8 *)r, (s32) (u8) r->fAC, 0);
        }
        r->f09 = 2;
        r->f0B = 0;
        r->f1D8 = 0;
        *flags = (u8) (*flags | 0x20);
    }
}

extern u8 D_80131F44[16]; /* 8 pairs (u8, u8): D_80131F45 is the second byte of each pair */
extern u8 D_80131F45[15];

void func_80110F54(StgRec *arg0) {
    StgFx *fx;
    u8 idx;
    u8 *sub = (u8 *)arg0 + 0x1D8; /* PS1-layout: the sub-record at 0x1D8 (halfword timer, byte at +5 is f1DD) */

    if (arg0->f1D8 == 0) {
        if (arg0->f1DD == 8) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f0D = 3;
                fx->f38.x = arg0->f180[0].vx;
                fx->f38.y = arg0->f180[0].vy;
                fx->f38.z = arg0->f180[0].vz;
            }
            func_80047148(arg0, &arg0->f180[0]);
            arg0->f08 = 2;
        } else {
            idx = D_80131F44[arg0->f1DD * 2];
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f0D = D_80131F45[arg0->f1DD * 2];
                fx->f38.x = arg0->f180[idx].vx;
                fx->f38.y = arg0->f180[idx].vy;
                fx->f38.z = arg0->f180[idx].vz;
            }
        }
        *(s16 *)sub = 4;
        sub[5]++; /* PS1-layout */
        return;
    }
    arg0->f1D8--;
}

void func_80030968(u8 *, PL_WORK *, s32, s32, s32);
void func_80030EE8(u8 *, StgPos *, s32);
extern u16 D_80131F54[];

/* The tail of the record at 0x348 as this spawner reads it: the halfword at +0x6A (PS1-layout, 0x6C bytes from the record offset 0x348). */
typedef struct {
    u8 pad0[0x6A];
    u16 f6A;
} StgBurstSub;
PS1_LAYOUT(StgBurstSub, 0x6C);

/* The effect record func_80031518 returns, as this spawner fills it (PS1-layout: the kind bytes, the byte at +0xF, the position at +0x14 and the
 * 16.16 position at +0x1C). */
typedef struct {
    u8 kind;        /* 0x00 */
    u8 pad1;
    u8 f2;          /* 0x02 */
    u8 pad3;
    u8 f4;          /* 0x04 */
    u8 pad5[0xA];
    s8 fF;          /* 0x0F */
    u8 pad10[0x4];
    StgPos pos;     /* 0x14 */
    StgPos32 fix;   /* 0x1C */
    u8 pad2C[0x28]; /* 0x2C: the helpers func_80030EE8 and func_80030968 write halfwords at 0x44..0x50 of the spawned record */
} StgBurst;
PS1_LAYOUT(StgBurst, 0x54);

void func_801110B4(StgRec *arg0, s32 arg1) {
    PL_WORK *pl;
    StgBurst *o;
    StgBurst *tmp;
    s32 len;
    s32 ang;
    s32 sinv;
    s32 v;
    u8 *e;
    StgBurstSub *sub;
    s32 flags;

    sinv = 0; /* one variable for the angle offset and then the sine (separate ones take other registers) */
    len = SquareRoot0(arg0->f80);
    tmp = (StgBurst *)func_80031518(); /* o = tmp comes after the locals below: assigning o here schedules its register copy before them */
    flags = arg1;
    sub = (StgBurstSub *)((u8 *)arg0 + 0x348); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    o = tmp;
    e = (u8 *)arg0 + 0x1D8; /* PS1-layout */
    if (o != 0) {
        o->kind = 3;
        o->f2 = 1;
        o->f4 = 0;
        if (!(arg1 & 2)) {
            func_8001A050(0x1BE, &arg0->pos);
            v = 0x10;
        } else {
            v = 9;
        }
        o->fF = v;
        /* the cosine is stored back into arg1 (its register is free after flags = arg1): a separate local takes another register */
        if ((flags & 0xFF) == 0) {
            switch (arg0->f03 & 0xF) {
            case 0:
                sinv = (sub->f6A & 0x3F) - 0x20;
                break;
            case 1:
                sinv = (sub->f6A & 0x7F) - 0x40;
                break;
            case 2:
                sinv = (sub->f6A & 0x3FF) - 0x200;
                break;
            }
            ang = (s16)sinv + 0x800;
            arg1 = rcos(arg0->f56 + ang);
            sinv = rsin(arg0->f56 + ang);
        } else if ((flags & 0xFF) == 1) {
            arg1 = rcos(arg0->f56 + 0x800);
            sinv = rsin(arg0->f56 + 0x800);
        } else {
            arg1 = rcos(arg0->f56 + D_80131F54[e[6]] /* PS1-layout */);
            sinv = rsin(arg0->f56 + D_80131F54[e[6]] /* PS1-layout */);
        }
        if (o->fF == 0x10) {
            o->pos.x = arg0->f180[0].vx;
            o->pos.y = arg0->f180[0].vy;
            o->pos.z = arg0->f180[0].vz;
            o->fix.x = (u32)o->pos.x << 16;
            o->fix.y = (u32)o->pos.y << 16;
            o->fix.z = (u32)o->pos.z << 16;
            func_8002FFC4((s16 *)&o->pos, (s32 *)&o->fix, (u16)arg0->f56 & 0xFFF, 0x550, 0, 0);
            pl->fC4.x = (u16)o->pos.x + ((sinv * len) >> 12);
            if ((flags & 0xFF) == 0) {
                pl->fC4.y = pl->f3AA + ((sub->f6A & 0x3F) + 0xFFE0);
            } else {
                pl->fC4.y = (u16)pl->f3EA + 0x30;
            }
            pl->fC4.z = (u16)o->pos.z + ((arg1 * len) >> 12);
            func_80030EE8((u8 *)o, &pl->fC4, 0x30);
            return;
        }
        o->pos.x = arg0->f180[1].vx;
        o->pos.y = arg0->f180[1].vy;
        o->pos.z = arg0->f180[1].vz;
        o->fix.x = (u32)o->pos.x << 16;
        o->fix.y = (u32)o->pos.y << 16;
        o->fix.z = (u32)o->pos.z << 16;
        func_8002FFC4((s16 *)&o->pos, (s32 *)&o->fix, (u16)arg0->f56 & 0xFFF, 0x550, 0, 0);
        pl->fC4.x = (u16)o->pos.x + ((sinv * ((sub->f6A & 0x3FF) + 0x80)) >> 12);
        pl->fC4.y = o->pos.y;
        pl->fC4.z = (u16)o->pos.z + ((arg1 * ((sub->f6A & 0x3FF) + 0x80)) >> 12);
        func_80030968((u8 *)o, pl, 0x14, 0, 0xFF);
    }
}

void func_80111C40(StgRec *, u8 *);
extern u32 D_80131F80[];
extern u8 D_800C4C48[];

typedef void StgFnArgs(StgRec *, void *, void *);

void func_8011146C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *s1;
    StgMove *m = (StgMove *)arg0;

    m->pos2 = m->pos;
    m->fix2 = m->fix;
    m->rot2 = m->rot;
    arg0->fAD = arg0->fAC;
    s1 = (u8 *)arg0 + 0x348; /* PS1-layout */
    PS1_FN(StgFnArgs, D_80131F80[arg0->f08])(arg0, D_800C4C48, s1);
    func_80111C40(arg0, s1);
    if ((u8)arg0->fAC != arg0->fAD) {
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, *(s16 *)((u8 *)arg0 + 0x34A) /* PS1-layout */);
    } else {
        func_80032488(arg0);
    }
    if ((s1[0x12] /* PS1-layout */ != 0) && (arg0->f00 & 2)) {
        func_8002C8CC((u8 *)arg0, 0x26, 0x200, 0);
    }
}

void func_80111BF0(void *arg0, StgInitA *arg1, s32 arg2);
void func_80111C18(void *arg0, StgInitB *arg1, s32 arg2);

void func_801115A0(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
    arg0->f78 = 0;
    arg0->fAC = 0;
    arg0->fAD = 0xFF;
    /* Matching form: offset 2 is cleared before offset 0 (the reverse order changes two listing lines). */
    *(s16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg2 + 0x0) = 0; /* PS1-layout */
    *((u8 *)arg2 + 0x12) = 1; /* PS1-layout */
    func_80111BF0(arg0, arg2, 1);
    func_80111C18(arg0, (StgInitB *)arg2, 1);
    arg0->f0C = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80111658);

extern u32 D_801320F0[];
void func_80111BF0(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_801320F0[arg2];
}

extern u32 D_80132100[];
void func_80111C18(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80132100[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80111C40);

extern u16 D_80132130[];
extern u16 D_80132132[]; /* PS1-layout: the y and z columns of the 8-byte rows of D_80132130, symbols of their own */
extern u16 D_80132134[];

void func_80111D88(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x41;
        fx->f0D = 3;
        fx->f38.x = (u16)((StgMove *)arg0)->pos.x + D_80132130[arg0->f0C * 4];
        fx->f38.y = (u16)((StgMove *)arg0)->pos.y + D_80132132[arg0->f0C * 4];
        fx->f38.z = (u16)((StgMove *)arg0)->pos.z + D_80132134[arg0->f0C * 4];
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80111E44);

extern u32 D_80132164[];
void func_80111F40(StgRec *arg0, s32 arg1) {
    u32 v;

    arg0->f08 = 0;
    v = D_80132164[arg1];
    arg0->f09 = 0;
    *(u32 *)&arg0->f00 = v; /* PS1-layout: a word over f00 and the bytes after it */
}

extern u32 D_801321B8[];
void func_80111F60(StgRec *arg0, s32 arg1) {
    u32 v;

    arg0->state = 0;
    v = D_801321B8[arg1];
    arg0->f0B = 0;
    *(u32 *)&arg0->f04 = v; /* PS1-layout: a word over f04 and pad5 */
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80111F80);

void func_801120E4(StgRec *arg0) {
    s32 temp_v1;

    temp_v1 = 0xFED50000 - (s32)((u32)rsin((*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 0x7C) << 6) << 6);
    arg0->f20 = temp_v1;
    arg0->pos.y = (s16) (temp_v1 >> 0x10);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80112134);

extern s32 D_800C4C58;

void func_801121AC(StgRec *arg0, StgRec *arg1) {
    func_801120E4(arg0);
    if (D_800C4C58 == 1) {
        func_800322A8(&arg0->f00, 0, 0);
    } else {
        func_80032488(arg0);
    }
    switch (D_800C4C58) {
    case 0x1:
        func_80111F60(arg1, 0);
        func_80111F40(arg1, 0);
        return;
    case 0x3C:
        func_80111F60(arg1, 4);
        return;
    case 0xAA:
        func_80111F60(arg1, 0);
        return;
    }
}

/* The separate arms with the same call are kept for the match (the original has a stub per case). */
void func_80112284(StgRec *arg0, StgRec *arg1) {
    func_801120E4(arg0);
    func_80032488(arg0);
    switch (D_800C4C58) {
    case 1:
        func_80111F60(arg1, 4);
        func_80111F40(arg1, 0);
        break;
    case 0x32:
        func_80111F60(arg1, 0);
        break;
    case 0x8C:
        func_80111F60(arg1, 0);
        break;
    case 0xD2:
        func_80111F60(arg1, 0);
        break;
    case 0x122:
        func_80111F60(arg1, 0);
        break;
    case 0x3C:
    case 0x96:
    case 0xDC:
    case 0x140:
        func_80111F60(arg1, 4);
        break;
    }
}

extern s32 D_800C4C58;

void func_801123AC(StgRec *arg0, StgRec *arg1) {
    if (D_800C4C58 == 1) {
        func_80111F60(arg1, 5);
        func_80111F40(arg1, 1);
    }
    func_8002FEA4((u8 *) arg0, 0, arg0->f46, 0);
    func_80032488(arg0);
}

void func_80112420(StgRec *arg0, StgRec *arg1) {
    if (D_800C4C58 == 1) {
        func_80111F60(arg1, 1);
        func_80111F40(arg1, 1);
    }
    func_8002FEA4((u8 *) arg0, arg0->f44, arg0->f46, 0);
    func_80032488(arg0);
}

void func_80112494(StgRec *arg0, StgRec *arg1) {
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
    func_80032488(arg0);
}

extern u32 D_801321D0[];

void func_801124D0(StgRec *arg0, StgRec *arg1) {
    u8 *p51 = &D_800C4C48[9]; /* D_800C4C51, the scene record's byte +9 */
    u32 *tbl = D_801321D0;

    if (tbl[*p51] != 0) {
        ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
        ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
        ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
        PS1_FN(StgFnRec2, tbl[*p51])(arg0, arg1);
    }
}

void func_80111F80(void *, void *);
extern u32 D_801321F8[];

void func_8011259C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    void *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x348;
    PS1_FN(StgFnRec2, D_801321F8[arg0->f08])(arg0, (StgRec *)temp_s1);
    func_80111F80(arg0, temp_s1);
}

typedef struct {
    u8 pad0[4];
    u32 str;        /* 0x04 */
    u8 cur;         /* 0x08 */
    s8 prev;        /* 0x09 */
    s8 idx;         /* 0x0A */
} StgTextCur;
PS1_LAYOUT(StgTextCur, 0xC);

extern u32 D_80132200[];
void func_801130D0(StgRec *arg0, StgTextCur *arg1);
void func_8002CA10(void *, s32, s32, s32);

/* Per-frame step of a stage object of this overlay (an entry of the object table, handler table D_80132200 indexed by the mode byte +8): the position, fixed-point
 * position and rotation are copied to their "previous" slots, the animation number (fAC into fAD) is remembered, and the mode handler runs with the record, the scene
 * record D_800C4C48 and the group at +0x348 (StgFnRec3). The group at +0x348 is also a scrolling-text cursor (StgTextCur) that func_801130D0 advances. If the animation number
 * changed, the new animation is started with the entry halfword at +0x34A (func_800322A8), else it is ticked (func_80032488). With bit 1 of the flag byte f00 set: byte +0x353 = 1 queues a record
 * for the draw pass (func_8002C8CC, 0x24, 0x200) and = 2 queues one for the position 0x70 lower in z (func_8002CA10). The object is not known, so the function keeps its address name. */
void func_801125F8(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgMove *mover = (StgMove *)obj;
    u8 *text;
    StgPos draw_pos;

    mover->pos2 = mover->pos;
    mover->fix2 = mover->fix;
    mover->rot2 = mover->rot;
    obj->fAD = obj->fAC;
    text = (u8 *)obj + 0x348; /* PS1-layout */
    PS1_FN(StgFnRec3, D_80132200[obj->f08])(obj, (StgRec *)D_800C4C48, (StgRec *)text);
    func_801130D0(obj, (StgTextCur *)text);
    if ((u8)obj->fAC != obj->fAD) {
        func_800322A8((u8 *)obj, (u8)obj->fAC, *(s16 *)((u8 *)obj + 0x34A) /* PS1-layout */);
    } else {
        func_80032488(obj);
    }
    if (obj->f00 & 2) {
        if (text[0xB] /* PS1-layout */ == 1) {
            func_8002C8CC((u8 *)obj, 0x24, 0x200, 0);
        } else if (text[0xB] /* PS1-layout */ == 2) {
            draw_pos = ((StgMove *)obj)->pos;
            draw_pos.z -= 0x70;
            func_8002CA10(&draw_pos, 0x24, 0x200, 0);
        }
    }
}

void func_801130A8(void *, StgRec *, s32);

void func_8011277C(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    u32 temp_v1;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    temp_v1 = 0x2000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over f15C and f15E */
    arg0->f158 = temp_v1;
    arg0->f78 = 0;
    arg0->fAC = 1;
    arg0->fAD = 0xFF;
    *(u16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout: the halfword over f02 and f03 */
    *(u16 *)((u8 *)arg2 + 0x0) = 0; /* PS1-layout: the halfword over f00 and f01 */
    arg2->f0B = 1;
    func_801130A8(arg0, arg2, 1);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

extern u32 D_80132208[];

void func_80112818(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    PS1_FN(StgFnRec3, D_80132208[arg0->f09])(arg0, arg1, arg2);
}

void func_80112854(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    arg0->fAD = 0xFF;
    if (arg1->f09 == 0x15) {
        switch (arg1->f10) {
        case 0x6E:
            func_801130A8(arg0, arg2, 1);
            break;
        case 0xA0:
        case 0x3C:
            func_801130A8(arg0, arg2, 8);
            break;
        case 0xA:
        case 0xE6:
            func_801130A8(arg0, arg2, 9);
            break;
        }
    } else if (arg1->f09 == 0x17) {
        if (arg1->f10 == 1) {
            func_801130A8(arg0, arg2, 2);
            arg0->f09 = 1;
            arg0->state = 0;
        }
    }
}

void func_80112954(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    arg0->fAD = 0xFF;
    if (arg1->f09 == 0x17) {
        switch (arg1->f10) {
        case 0x32:
        case 0x46:
        case 0x8C:
        case 0xDC:
            func_801130A8(arg0, arg2, 0xA);
            break;
        case 0x3C:
        case 0x73:
        case 0xD2:
        case 0x102:
            func_801130A8(arg0, arg2, 2);
            break;
        case 0x14:
        case 0x113:
            func_801130A8(arg0, arg2, 0xB);
            break;
        }
    } else if (arg1->f09 == 0x18) {
        if (arg1->f10 == 1) {
            func_801130A8(arg0, arg2, 1);
            arg0->f09 = 2;
            arg0->state = 0;
        }
    }
}

void func_80112AA0(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    switch (arg0->state) {
    case 0:
        arg0->fAD = 0xFF;
        switch (arg1->f10) {
        case 0x19F:
        case 0x172:
        case 0x122:
        case 0xE6:
        case 0xA0:
        case 0x7D:
        case 0x32:
            func_801130A8(arg0, arg2, 8);
            return;
        case 0x110:
        case 0x186:
        case 0x1D1:
        case 0x154:
        case 0x82:
        case 0xCA:
        case 0x6E:
            func_801130A8(arg0, arg2, 1);
            return;
        case 0x262:
            arg0->fAC = 2;
            func_801130A8(arg0, arg2, 0xC);
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        break;
    case 1:
        if ((arg1->f09 == 0x1A) && (arg1->f10 == 1)) {
            arg0->fAC = 3;
            func_801130A8(arg0, arg2, 3);
            arg0->f09 = 3;
            arg0->state = 0;
        }
        return;
    }
}

void func_80112C98(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    switch (arg0->state) {
    case 0:
        if (arg0->fA7 == -1) {
            func_801130A8(arg0, arg2, 4);
            arg0->state++;
        }
        break;
    case 1:
        if (arg1->f09 == 0x1A && arg1->f10 == 0x1E) {
            func_801130A8(arg0, arg2, 0xD);
        } else if (arg1->f09 == 0x1F && arg1->f10 == 1) {
            func_801130A8(arg0, arg2, 2);
            arg0->f09 = 4;
            arg0->state = 0;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8010C530", func_80112D7C);

void func_80112DF0(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    switch (arg0->state) {
    case 0:
        arg0->fAD = 0xFF;
        switch (arg1->f10) {
        case 0xA:
            func_801130A8(arg0, arg2, 0x10);
            break;
        case 0x1E:
            func_801130A8(arg0, arg2, 2);
            break;
        case 0x3C:
            arg0->state++;
            break;
        }
        break;
    case 1:
        if (arg1->f09 == 0x20 && arg1->f10 == 0x47) {
            arg2->f0B = 0;
        } else if (arg1->f09 == 0x21 && arg1->f10 == 1) {
            arg0->f158 = 0x01990199;
            *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100199; /* PS1-layout: the word over f15C and f15E */
            arg0->fAC = 6;
            arg0->fAD = 0xFF;
            *(u16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
            func_801130A8(arg0, arg2, 5);
            arg0->f09 = 6;
            arg0->state = 0;
        }
        break;
    }
}

void func_80112F48(StgRec *arg0, StgRec *arg1, StgRec *arg2) {
    switch (arg0->state) {
    case 0:
        if (arg1->f10 == 0x3F) {
            arg0->fAC = 7;
            *(u16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
            arg0->state++;
        }
        break;
    case 1:
        if (arg0->fA4 == 0xD) {
            arg0->fAC = 7;
            *(u16 *)((u8 *)arg2 + 0x2) = 0xD; /* PS1-layout */
            arg0->state++;
        }
        break;
    case 2:
        arg0->fAD = 0xFF;
        switch (arg1->f10) {
        case 0x50:
            func_801130A8(arg0, arg2, 0xE);
            break;
        case 0x7D:
            func_801130A8(arg0, arg2, 5);
            break;
        case 0x8C:
            func_801130A8(arg0, arg2, 0xF);
            break;
        case 0xA4:
            arg0->state++;
            break;
        }
        break;
    case 3:
        if (arg1->f09 == 0x22 && arg1->f10 == 1) {
            arg0->f09 = 7;
            arg0->state = 0;
        }
        break;
    }
}

void func_801130A0(StgRec *arg0, StgRec *arg1, StgRec *arg2) {}

extern u32 D_8013231C[];

void func_801130A8(void *arg0, StgRec *arg1, s32 arg2) {
    arg1->state = 0;
    arg1->f08 = 0;
    *(s8 *)&arg1->f09 = -1;
    *(u32 *)&arg1->f04 = D_8013231C[arg2];
}

void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);


/* A scrolling-text cursor: the address of a byte string at +4, the byte last read at +8 and last used at +9, the index into the string at +0xA. */
void func_801130D0(StgRec *arg0, StgTextCur *arg1) {
    s8 idx = arg1->idx;
    s8 c = PS1_P(s8, arg1->str)[idx + 1];

    if (c != 0x7E) {
        if (c == 0x7F) {
            arg1->idx = 0;
        } else {
            arg1->idx = idx + 1;
        }
    }
    arg1->cur = PS1_P(u8, arg1->str)[arg1->idx];
    if ((s8)arg1->cur != arg1->prev) {
        func_8002D320(arg0->f88, 0x80007, func_8002D404((s8)arg1->cur, 0x2D, 0x3C, 5));
    }
    arg1->prev = arg1->cur;
}

extern u32 D_80132370[];
void func_8011318C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFnArgs, PS1_P(u32, D_80132370[arg0->f03])[arg0->f08])(arg0, D_800C4C48, (u8 *)arg0 + 0x4E0 /* PS1-layout */);
}

void func_80114478(void *arg0, StgInitA *arg1, s32 arg2);
void func_801144A0(void *arg0, StgInitB *arg1, s32 arg2);
void func_801144C8(u8 *, void *);
void func_80114610(u8 *, void *);

void func_801131DC(StgRec *arg0, void *r1, void *arg2) {
    StgRec *arg1 = (StgRec *)r1;
    s32 v;

    switch (arg0->f09) {
    case 0:
        *((u8 *)arg2 + 0x12) = 0; /* PS1-layout */
        func_80114478(arg0, arg2, 0);
        func_801144A0(arg0, arg2, 0);
        func_80114610((u8 *)arg0, arg2);
        arg0->f09 += 1;
        return;
    case 1:
        if (arg1->f09 == 1) {
            v = arg1->f10;
            if (v == 1) {
                func_801144A0(arg0, arg2, 0x11);
            } else if (v == 0x23) {
                func_801144A0(arg0, arg2, 0);
            }
        } else if (arg1->f09 == 2) {
            switch (arg1->f10) {
            case 0xE6:
            case 0x87:
            case 0x41:
                func_801144A0(arg0, arg2, 0);
                break;
            case 0xFF:
            case 0xD2:
            case 0x50:
            case 0x14:
                func_801144A0(arg0, arg2, 0x11);
                break;
            case 0x12C:
                func_801144A0(arg0, arg2, 0);
                arg0->f09 += 1;
                break;
            }
        }
        func_80114610((u8 *)arg0, arg2);
        return;
    case 2:
        if (arg1->f09 == 8) {
            arg0->f00 |= 2;
            func_8002F9C4((u8 *)arg0, NULL);
            arg0->f158 = 0x02000200;
            *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
            arg0->f15E = 0x4210;
            arg0->fAC = 0x10;
            arg0->f78 = 0;
            arg0->fAD = 0xFF;
            *(s16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
            func_80114478(arg0, arg2, 1);
            func_801144A0(arg0, arg2, 0);
            func_801144C8((u8 *)arg0, arg2);
            *((u8 *)arg2 + 0x12) = 1; /* PS1-layout */
            arg0->f09 = 0;
            arg0->state = 0;
            arg0->f0B = 0;
            arg0->f08 += 1;
            func_800322A8((u8 *)arg0, (u8)arg0->fAC, *(s16 *)((u8 *)arg2 + 0x2) /* PS1-layout */);
        }
        return;
    }
}
