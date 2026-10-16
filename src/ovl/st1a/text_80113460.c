#include "common.h"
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
#include "stgqueue.h"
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
void func_8010C8A0(StgRec *arg0);
void func_8010D448(StgRec *);
extern u32 D_80131E44[];
void func_8010D7AC(StgRec *arg0);
extern u32 D_80131E80[];
void func_8010E100(StgRec *arg0);
void func_8010E470(StgRec *);
void func_8010E4F0(StgRec *);
void func_8010E430(StgRec *arg0);
void func_8010E5D8(StgRec *);
void func_8010E688(u8 *arg0);
s32 func_8010FB10();
extern u32 D_80131EB8[];
void func_8010EC5C(StgRec *arg0);
s8 func_8010FC90();
extern u32 D_80131ED0[];
void func_8010EFFC(StgRec *arg0);
extern u32 D_80131EDC[];
void func_8010F248(StgRec *arg0);
extern u32 D_80131F14[];
typedef void StgFnU8(u8 *);
void func_8010FFD8(ObjHdr *arg0);
void func_8011057C(u8 *arg0);
extern u32 D_801320F0[];
void func_80111BF0(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_80132100[];
void func_80111C18(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_80132164[];
void func_80111F40(StgRec *arg0, s32 arg1);
extern u32 D_801321B8[];
void func_80111F60(StgRec *arg0, s32 arg1);
void func_801120E4(StgRec *arg0);
extern s32 D_800C4C58;
void func_801121AC(StgRec *arg0, StgRec *arg1);
void func_801123AC(StgRec *arg0, StgRec *arg1);
void func_80112420(StgRec *arg0, StgRec *arg1);
void func_80112494(StgRec *, StgRec *);
void func_80111F80(void *, void *);
extern u32 D_801321F8[];
typedef void StgFnRecArg(StgRec *, void *);
void func_8011259C(ObjHdr *h);
void func_801130A8(void *, StgRec *, s32);
void func_8011277C(StgRec *arg0, StgRec *arg1, StgRec *arg2);
extern u32 D_80132208[];
void func_80112818(StgRec *, StgRec *, StgRec *);
void func_801130A0(StgRec *, StgRec *, StgRec *);
extern u32 D_8013231C[];
void func_801130A8(void *arg0, StgRec *arg1, s32 arg2);
extern u32 D_80132370[];
extern u8 D_800C4C48[];
typedef void StgFnArgs(StgRec *, void *, void *);
void func_8011318C(ObjHdr *h);
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80113460);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80113E04);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80113EE8);

extern u32 D_8013258C[];
void func_80114478(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8013258C[arg2];
}

extern u32 D_801325DC[];
void func_801144A0(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_801325DC[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_801144C8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80114610);

void func_80114A7C(StgRec *, void *);
void func_80114B70(StgRec *, void *);
void func_80114B20(void *arg0, StgInitA *arg1, s32 arg2);
void func_80114B48(void *arg0, StgInitB *arg1, s32 arg2);

void func_801146D8(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 temp_a1;
    u8 *temp_s1;
    u8 *scene = D_800C4C48; /* kept in a local: the original holds the scene record base in a saved register across the calls */

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    temp_s1 = (u8 *)arg0 + 0x4E0; /* PS1-layout: the sub-record at 0x4E0 */
    switch (arg0->f08) {
    case 0:
        func_80114A7C(arg0, temp_s1);
        break;
    case 1:
        arg0->fAD = 0xFF;
        if (scene[9] == 0x1B && *(s32 *)(scene + 0x10) == 5) { /* PS1-layout */
            func_80114B48(arg0, (StgInitB *)temp_s1, 2);
            arg0->f08++;
        }
        break;
    case 2:
        if (scene[9] == 0x1B) { /* PS1-layout: scene byte +9 */
            switch (*(s32 *)(scene + 0x10)) { /* PS1-layout */
            case 0x64:
                func_80114B20(arg0, (StgInitA *)temp_s1, 1);
                /* fallthrough */
            case 0x1E:
                func_80114B48(arg0, (StgInitB *)temp_s1, 2);
                break;
            case 0xD7:
                func_80114B20(arg0, (StgInitA *)temp_s1, 0);
                /* fallthrough */
            case 0x32:
            case 0x14:
                func_80114B48(arg0, (StgInitB *)temp_s1, 0);
                break;
            case 0x3C:
            case 0xFA:
                func_80114B20(arg0, (StgInitA *)temp_s1, 3);
                break;
            }
        }
        if (scene[9] == 0x1D && *(s32 *)(scene + 0x10) == 1) { /* PS1-layout */
            func_80114B20(arg0, (StgInitA *)temp_s1, 2);
            func_80114B48(arg0, (StgInitB *)temp_s1, 1);
            arg0->f08++;
        }
        break;
    case 3:
        if (*(s32 *)(scene + 0x10) == 0x19) { /* PS1-layout */
            arg0->fAC = 2;
            ((StgTabRec *)temp_s1)->f02 = 0;
            func_80114B48(arg0, (StgInitB *)temp_s1, 3);
            arg0->f08++;
        }
        break;
    case 4:
        if (arg0->fA4 == 0xF) {
            ((StgTabRec *)temp_s1)->f02 = 0xF;
            arg0->f08++;
        }
        break;
    case 5:
        arg0->fAD = 0xFF;
        switch (*(s32 *)(scene + 0x10)) { /* PS1-layout */
        case 0x82:
            func_80114B48(arg0, (StgInitB *)temp_s1, 3);
            arg0->f08++;
            break;
        case 0x5F:
            func_80114B48(arg0, (StgInitB *)temp_s1, 1);
            break;
        case 0x6E:
            func_80114B20(arg0, (StgInitA *)temp_s1, 4);
            break;
        }
        break;
    case 6:
        switch (*(s32 *)(scene + 0x10)) { /* PS1-layout */
        case 0x91:
            func_80114B48(arg0, (StgInitB *)temp_s1, 1);
            break;
        case 0xA0:
            func_80114B48(arg0, (StgInitB *)temp_s1, 3);
            break;
        case 0xC6:
            func_80114B48(arg0, (StgInitB *)temp_s1, 1);
            arg0->f08++;
            break;
        case 0xF0:
            func_80114B20(arg0, (StgInitA *)temp_s1, 4);
            break;
        }
        break;
    case 7:
        break;
    }
    func_80114B70(arg0, temp_s1);
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, (s32)((StgTabRec *)temp_s1)->f02);
    } else {
        func_80032488(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80114A7C);

extern u32 D_801326B4[];
void func_80114B20(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_801326B4[arg2];
}

extern u32 D_801326C8[];
void func_80114B48(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_801326C8[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80114B70);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80114CB8);

void func_801157D8(void *arg0, StgInitA *arg1, s32 arg2);
void func_80115800(void *arg0, StgInitB *arg1, s32 arg2);

void func_80114DD8(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set right after */
    arg0->f15E = 0x4210;
    arg0->fAC = 1;
    arg0->f78 = 0;
    arg0->fAD = 0xFF;
    *(s16 *)((u8 *)arg2 + 0x0) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
    *((u8 *)arg2 + 0x12) = 0; /* PS1-layout */
    func_801157D8(arg0, arg2, 0);
    func_80115800(arg0, (StgInitB *)arg2, 0);
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80114E90);

extern u32 D_801327F8[];
void func_801157D8(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_801327F8[arg2];
}

extern u32 D_8013282C[];
void func_80115800(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8013282C[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80115828);

void func_801165FC(StgRec *, void *);
extern u32 D_80132870[];
void func_8002C8CC(u8 *, s32, s32, s32);

void func_80115970(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    u8 temp_a1;
    u8 *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    temp_s1 = (u8 *)arg0 + 0x4E0;
    PS1_FN(StgFnArgs, D_80132870[arg0->f08])(arg0, D_800C4C48, temp_s1);
    func_801165FC(arg0, temp_s1);
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, (s32)((StgTabRec *)arg0->f4E0)->f02);
    } else {
        func_80032488(arg0);
    }
    if (temp_s1[0x12] != 0) {
        func_8002C8CC((u8 *)arg0, 0x40, 0x200, 0);
    }
}

void func_801165AC(void *arg0, StgInitA *arg1, s32 arg2);
void func_801165D4(void *arg0, StgInitB *arg1, s32 arg2);
void func_80115A90(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set right after */
    arg0->f15E = 0x4210;
    arg0->fAC = 1;
    arg0->f78 = 0;
    arg0->fAD = 0xFF;
    *(s16 *)((u8 *)arg2 + 0x0) = 0; /* PS1-layout */
    *(s16 *)((u8 *)arg2 + 0x2) = 0; /* PS1-layout */
    *((u8 *)arg2 + 0x12) = 0; /* PS1-layout */
    func_801165AC(arg0, arg2, 0);
    func_801165D4(arg0, (StgInitB *)arg2, 0);
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80115B48);

extern u32 D_80132A58[];
void func_801165AC(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_80132A58[arg2];
}

extern u32 D_80132A98[];
void func_801165D4(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80132A98[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_801165FC);

extern u32 D_80132AD4[];

void func_80116744(StgRec *arg0) {
    PS1_FN(StgFn, D_80132AD4[arg0->f08])(arg0);
}

void func_80036478(u8 *, u8, u32);
extern u8 D_80132AE0[];
extern u32 D_8009884C;
void func_80116780(StgRec *arg0) {
    s16 temp_v0;

    *(u16 *)((u8 *)arg0 + 0x158) = 0x200; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x15A) = 0x200; /* PS1-layout */
    arg0->f15C = 0x200;
    arg0->f15E = 0x4210;
    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f48 = 0;
    arg0->f46 = 0;
    arg0->f44 = 0;
    arg0->f50 = 0;
    arg0->f4E = 0;
    arg0->f4C = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    func_80036478(arg0->f4E0, 7, -0x60);
    arg0->f78 = (s32)PS1_A(&D_80132AE0);
    temp_v0 = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[8] * 0x10; /* PS1-layout: entry of the table, byte +8 */
    arg0->fB2 = 0;
    arg0->f74 = 0;
    *(u32 *)((u8 *)arg0 + 0x4F0) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x4F4) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x500) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x504) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x510) = 0; /* PS1-layout */
    arg0->fB0 = temp_v0;
    arg0->f6E = temp_v0;
    func_800322A8((u8 *)arg0, 3, 0);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80116874);

s32 func_80031F84(StgPos *pos, u8 *sub, s16 angle, s32 flag);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);
void func_801169B0(StgRec *arg0) {
    s16 t;
    s32 r2;
    s32 a2;
    s32 s1;
    u8 *s2;

    s2 = (u8 *)arg0 + 0x4E0; /* PS1-layout */
    if (arg0->f0D != 0) {
        if (!(*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3)) {
            t = arg0->fB2;
            if (t != 0) {
                arg0->fB2 = (s16)(t - 1);
            }
        }
        a2 = *(u32 *)(s2 + 0x20) & ((1u << 24) - 1); /* PS1-layout */
        if (a2 != 0) {
            s1 = 0;
            if (arg0->f09 == 6) {
                func_8001A050(0xA3, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
                return;
            }
            arg0->f6E = (s16)(arg0->f6E - a2);
            arg0->fB2 = (s16)((u16)arg0->fB2 + a2);
            func_8001A050(0xA0, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
            arg0->f15E = 0x7FFF;
            if ((s16)arg0->f6E <= 0) {
                arg0->f6E = 0;
                s1 = 1;
            } else if (arg0->fB2 >= (PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[9] * 0x10)) {
                s1 = 1;
            }
            if (s1 != 0) {
                func_800322A8((u8 *)arg0, 0xB, 0);
                arg0->fB2 = 0;
                *(u32 *)(s2 + 0x30) = 0; /* PS1-layout */
                r2 = func_80031F84((StgPos *)((u8 *)arg0 + 0x14), s2 + 0x28, arg0->f56, 0); /* PS1-layout */
                if (r2 & 0xFFFF0000) {
                    arg0->f56 = r2;
                } else {
                    arg0->f56 = (s16)((r2 + 0x800) & 0xFFF);
                }
                arg0->f44 = -0x400;
                arg0->f46 = -0x100;
                arg0->f4E = 0x40;
                arg0->f74 = 1;
                func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
                arg0->f09 = 6;
                arg0->state = 0;
                arg0->f46 = (s16)((u16)arg0->f46 + arg0->f4E);
            }
        }
    }
}

s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
void func_80116B78(StgRec *arg0) {
    if (arg0->f0D != 0) {
        *(u32 *)((u8 *)arg0 + 0x500) = 0; /* PS1-layout */
        *(StgPos *)((u8 *)arg0 + 0x4F8) = arg0->pos; /* PS1-layout */
        ((StgPos *)((u8 *)arg0 + 0x4F8))->y = (s16)(((StgPos *)((u8 *)arg0 + 0x4F8))->y - 0x80); /* PS1-layout */
        func_800341BC((u8 *)arg0 + 0x4F8, 0x80, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x500, *(s32 *)((u8 *)arg0 + 0x510) | 0x04080000, 0x800000, 0); /* PS1-layout */
    }
}

s32 func_8004B414(u8 *);
void func_80116C10(StgRec *r) {
    StgMove *m;
    u8 *temp_s1;
    s32 temp_v0;

    temp_s1 = (u8 *)r + 0x4E0;
    *(u32 *)((u8 *)r + 0x4F4) /* PS1-layout */ = 0;
    if (func_8004B414((u8 *)r) & 0xF00) {
        *(u32 *)((u8 *)r + 0x4F4) /* PS1-layout */ |= 1;
    }
    if (*(s8 *)((u8 *)r + 0x74) /* PS1-layout */ == 0) {
        temp_v0 = func_80048E6C((u8 *)r);
        if (temp_v0 != *(s16 *)((u8 *)r + 0x2E) /* PS1-layout */) {
            if (*(s8 *)((u8 *)r + 0x75) /* PS1-layout */ == 0) {
                m = (StgMove *)r;
                m->pos = m->pos2;
                m->fix = m->fix2;
                *(u32 *)((u8 *)r + 0x4F4) /* PS1-layout */ |= 4;
            }
        } else {
            r->pos.y = (s16)temp_v0;
            *(u32 *)((u8 *)r + 0x38) /* PS1-layout */ = (u32)temp_v0 << 0x10;
        }
        *(u32 *)(temp_s1 + 0x14) /* PS1-layout */ |= 2;
    }
}

void func_80116D48(StgRec *r);
void func_80116DD0(StgRec *arg0);

void func_80116D08(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80116D48(arg0);
    } else {
        func_80116DD0(arg0);
    }
}

void func_80116D48(StgRec *r) {
    s32 flag;

    flag = 0;
    if (r->f0D != 0) {
        flag = *(u32 *)((u8 *)r + 0x4F0) != 0; /* PS1-layout */
    }
    if (r->f6E != r->fB0) {
        flag = 1;
    }
    if (flag != 0) {
        func_800322A8((u8 *)r, 4, 0);
        r->state += 1;
    } else {
        func_80032488(r);
    }
}

void func_801177AC(u8 *arg0);
void func_80116DD0(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        func_801177AC(&arg0->f00);
        return;
    }
    func_80032488(arg0);
}

void func_80116E50(StgRec *arg0);
void func_80116EBC(StgRec *arg0);

void func_80116E10(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80116E50(arg0);
    } else {
        func_80116EBC(arg0);
    }
}

void func_80116E50(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state += 1;
        return;
    }
    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, (s32) arg0->f48);
}

s32 func_80031DCC(u8 *arg0, s32 arg1, s32 arg2, u8 *arg3, s32 arg4, s32 arg5);
extern s16 D_800B5206[];
void func_80117820(StgRec *arg0);
void func_80117868(StgRec *r);
void func_801177CC(StgRec *arg0);
void func_801176FC(StgRec *arg0, s32 arg1);
void func_80116EBC(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *e = (u8 *)arg0 + 0x4E0; /* PS1-layout: the sub-record at +0x4E0 */
    s16 temp_a1;
    s32 temp_a0;
    u16 temp_v0;
    u16 temp_v1;
    u16 temp_v0_2;
    u16 temp_v1_2;
    u16 temp_a2;
    s16 temp_a0_2;
    s16 var_a1;

    temp_a1 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x20)) & 0xFFF;
    arg0->f56 = temp_a1;
    temp_a0 = func_80031DCC((u8 *)arg0 + 0x1C /* PS1-layout */, (s32)temp_a1, 0x400, (u8 *)&pl->fix, (s32)D_800B5206[0], 0x800);
    if (arg0->f06 & 0x80) {
        temp_v1 = *(u16 *)(e + 0x38);
        if (temp_v1 < 0x1EU) {
            *(u16 *)(e + 0x38) = (u16)(temp_v1 + 1);
        }
    } else {
        *(u16 *)(e + 0x38) = 0U;
    }
    temp_v0 = *(u16 *)(e + 0x36);
    if (temp_v0 != 0) {
        *(u16 *)(e + 0x36) = (u16)(temp_v0 - 1);
    } else if ((*(u16 *)(e + 0x38) >= 0x1EU) && ((u32)arg0->f80 <= 0x9C400U) && (temp_a0 != 0)) {
        if ((rand() & 0xF) < 7) {
            func_80117820(arg0);
            return;
        }
        func_80117868(arg0);
        return;
    }
    temp_v0_2 = *(u16 *)(e + 0x34) - 1;
    *(u16 *)(e + 0x34) = temp_v0_2;
    if (!(temp_v0_2 & 0xFFFF)) {
        if (*(u32 *)(e + 0x10) == 0) {
            func_801177CC(arg0);
            func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
            return;
        }
        *(u16 *)(e + 0x34) = 0x3CU;
    }
    temp_v1_2 = (u16)arg0->f56;
    temp_a2 = (u16)arg0->f5E;
    temp_a0_2 = temp_v1_2 - temp_a2;
    var_a1 = temp_a0_2;
    if (temp_a0_2 < 0) {
        var_a1 = -temp_a0_2;
    }
    if (var_a1 < 0x11) {
        func_801176FC(arg0, 2);
    } else if ((s16)temp_v1_2 > (s16)temp_a2) {
        func_801176FC(arg0, 7);
    } else {
        func_801176FC(arg0, 8);
    }
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    if (arg0->fA4 == 2) {
        func_8001A050(0x1B8, &arg0->pos);
    }
}

void func_801170E0(StgRec *arg0) {
    s32 var_a0;
    u8 temp_v0;

    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)((u8 *)arg0 + 0x14), (SVECTOR *)D_800B51C4, arg0->f56, 0x40)) & 0xFFF); /* PS1-layout */
    if ((*(u32 *)((u8 *)arg0 + 0x4F0) != 0) && (arg0->f06 & 0x80)) { /* PS1-layout */
        if (rand() & 1) {
            func_80117820(arg0);
            return;
        }
        func_801177AC((u8 *)arg0);
        func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
        return;
    }
    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, (s32)arg0->f44, (s32)arg0->f46, (s32)arg0->f48);
    temp_v0 = arg0->fA4;
    var_a0 = temp_v0 == 5;
    if (temp_v0 == 0x13) {
        var_a0 = 1;
    }
    if (var_a0 != 0) {
        func_8001A050(0x1B7, &arg0->pos);
    }
}

void func_801171E0(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_801171E8);

void func_801172D8(StgRec *arg0) {
    arg0->f56 = (s16)(((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x80)) & 0xFFF);
    if (arg0->fA7 != 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state = (u8)(arg0->state + 1);
        return;
    }
    if (arg0->fA4 == 3) {
        arg0->f44 = -0x600;
    }
    if (arg0->fA4 == 9) {
        arg0->f44 = -0x400;
    }
    if (arg0->fA4 == 0xB) {
        arg0->f44 = 0;
    }
    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
}

void func_801173B0(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        func_801177AC(&arg0->f00);
        return;
    }
    func_80032488(arg0);
}

void func_80117430(StgRec *);
void func_801174B8(StgRec *r);

void func_801173F0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_80117430(arg0);
    } else {
        func_801174B8(arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80117430);

void func_801174B8(StgRec *r) {
    if (r->fA7 != 0) {
        func_80117758(r);
        return;
    }
    r->f56 = (u16)((u16)r->f56 + *(u16 *)((u8 *)r + 0x51A) /* PS1-layout */) & 0xFFF;
    func_80032488(r);
}

extern u32 D_80132B08[];

void func_8011750C(StgRec *arg0) {
    PS1_FN(StgFn, D_80132B08[arg0->state])(arg0);
}

void func_80047148(void *, void *);
void func_80117548(StgRec *r) {
    StgFx *fx;

    if ((s8)r->f74 == 0) {
        func_8001A050(0x1BC, &r->pos);
        if (r->f6E == 0) {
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
        func_800322A8((u8 *)r, 0xC, 0);
        r->state++;
        return;
    }
    r->f74 = 1;
    func_8002FEA4((u8 *)r, r->f44, r->f46, r->f48);
    r->f46 = (u16)r->f46 + r->f4E;
    func_80032488((u8 *)r);
}

void func_80117658(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        u8 *cnt = (u8 *)arg0 + 0x0A; /* PS1-layout */

        func_800322A8((u8 *)arg0, 0xD, 0);
        *cnt = (u8) (*cnt + 1);
        return;
    }
    func_80032488(arg0);
}

void func_801176B0(StgRec *arg0) {
    if (arg0->fA7 != 0) {
        arg0->f56 = (s16) (arg0->f56 - 0x400);
        func_801177AC((u8 *) arg0);
        return;
    }
    func_80032488(arg0);
}

void func_801176FC(StgRec *arg0, s32 arg1) {
    if (*(u8 *)((u8 *)arg0 + 0xAD) != arg1) {
        func_800322A8((u8 *)arg0, arg1, *(u8 *)((u8 *)arg0 + 0xA4));
        *(u8 *)((u8 *)arg0 + 0xA) = (u8) (*(u8 *)((u8 *)arg0 + 0xA) + 1);
        return;
    }
    func_80032488(arg0);
}

void func_80117758(void *arg0) {
    StgRec *r = (StgRec *)arg0;

    func_800322A8((u8 *)r, 0xF, 0);
    *(s16 *)((u8 *)r + 0x514) /* PS1-layout */ = 0x3C;
    r->f44 = 0x200;
    r->f46 = 0;
    r->f4E = 0;
    r->f09 = 1;
    r->state = 0;
}

void func_801177AC(u8 *arg0) {
    /* PS1-layout: halfword at +0x516 of an unidentified record */
    *(s16 *)(arg0 + 0x516) = 0;
    func_80117758(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_801177CC);

void func_80117820(StgRec *arg0) {
    func_800322A8((u8 *)arg0, 6, 0);
    arg0->f44 = 0;
    arg0->f46 = 0;
    arg0->f4E = 0;
    arg0->f09 = 4;
    arg0->state = 0;
}

void func_80117868(StgRec *r) {
    s32 flags;

    func_800322A8((u8 *)r, 9, 0);
    flags = PS1_P(u8, *PS1_P(u32, D_8009884C + r->f02 * 4))[0xA];
    *(s16 *)((u8 *)r + 0x516) = 0x3C; /* PS1-layout */
    r->f44 = 0x400;
    r->f46 = 0;
    r->f4E = 0;
    *(s32 *)((u8 *)r + 0x510) = flags | 0x01000000; /* PS1-layout */
    func_8001A050(0x1B9, &r->pos);
    r->f09 = 5;
    r->state = 0;
}

void func_801178F0(u8 *arg0) {
    func_8003187C(arg0);
}

extern u32 D_80132B2C[];
void func_80117910(StgRec *arg0, s32 arg1) {
    u32 v;

    arg0->f08 = 0;
    v = D_80132B2C[arg1];
    arg0->f09 = 0;
    *(u32 *)&arg0->f00 = v; /* PS1-layout: a word over f00 and the bytes after it */
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80117930);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80117950);

void func_80117AB4(StgRec *arg0) {
    arg0->f00 = (u8) (arg0->f00 | 2);
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set right after */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80113460", func_80117B0C);

void func_80117930();

void func_80117B58(StgRec *arg0, StgRec *arg1) {
    if (arg0->f09 == 0) {
        func_80117910(arg1, 0);
        func_80117930(arg1, 0);
        func_800322A8((u8 *)arg0, 0x11, 0);
        arg0->f09++;
    }
}
