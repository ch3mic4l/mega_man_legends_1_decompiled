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
#include "nearobj.h"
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
extern u32 D_8013258C[];
void func_80114478(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_801325DC[];
void func_801144A0(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_801326B4[];
void func_80114B20(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_801326C8[];
void func_80114B48(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_801327F8[];
void func_801157D8(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_8013282C[];
void func_80115800(void *arg0, StgInitB *arg1, s32 arg2);
void func_801165FC(StgRec *, void *);
extern u32 D_80132870[];
void func_8002C8CC(u8 *, s32, s32, s32);
void func_80115970(ObjHdr *h);
extern u32 D_80132A58[];
void func_801165AC(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_80132A98[];
void func_801165D4(void *arg0, StgInitB *arg1, s32 arg2);
extern u32 D_80132AD4[];
void func_80116744(StgRec *arg0);
void func_80116D48(StgRec *);
void func_80116DD0(StgRec *);
void func_80116D08(StgRec *arg0);
void func_80116E50(StgRec *);
void func_80116EBC(StgRec *);
void func_80116E10(StgRec *arg0);
void func_801171E0(void);
void func_80117430(StgRec *);
void func_801174B8(StgRec *);
void func_801173F0(StgRec *arg0);
extern u32 D_80132B08[];
void func_8011750C(StgRec *arg0);
void func_801177AC(u8 *arg0);
void func_801178F0(u8 *arg0);
extern u32 D_80132B2C[];
void func_80117910(StgRec *arg0, s32 arg1);
void func_80117AB4(StgRec *arg0);
void func_80117930();
void func_80117B58(StgRec *arg0, StgRec *arg1);
void func_80117BCC(u8 *arg0, StgRec *arg1) {
    switch (arg0[9]) {
    case 0:
        func_800322A8(arg0, 0x11, 0);
        goto next;
    case 1:
        func_80032488(arg0);
    next:
        arg0[9]++;
        break;
    case 3:
        func_80117930(arg1, 9);
        func_80117910(arg1, 5);
        arg0[9]++;
        /* fallthrough */
    case 4:
        func_80032488(arg0);
        break;
    case 2:
    case 5:
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80117C8C);

void func_80117D98(StgRec *arg0, StgRec *arg1) {
    switch (arg0->f09) {
    case 0:
        func_800322A8((u8 *) arg0, 0x14, 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
        break;
    case 1:
    case 3:
        func_80032488((u8 *) arg0);
        break;
    case 2:
        func_800322A8((u8 *) arg0, 0, 0);
        arg0->f09 = (u8) (arg0->f09 + 1);
        break;
    }
    switch (D_800C4C58) {
    case 0x0:
        func_80117910(arg1, 2);
        func_80117930(arg1, 5);
        break;
    case 0x96:
        func_80117930(arg1, 2);
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80117E8C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80117F2C);

void func_8011801C(void *arg0) {
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011803C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80118138);

typedef void StgFnSub(void *, void *);
extern u32 D_80132C18[];
extern u32 D_80132C20[];

void func_80118234(void *arg0, void *arg1) {
    StgRec *r = (StgRec *)arg0;

    PS1_FN(StgFnSub, D_80132C18[r->f08])(arg0, &r->f4E0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80118270);

extern u8 D_800C4C4E;
extern s32 D_800C4C58;
void func_80117930();
void func_80032488(void *rec);

void func_801182DC(void *arg0, void *arg1) {
    if (SCENE_STATE_BYTE == 1) {
        switch (D_800C4C58) {
        case 0x73:
        case 0x46:
            func_80117930(arg1, 8);
            break;
        case 0xAF:
        case 0x64:
            func_80117930(arg1, 7);
            break;
        case 0xE6:
            D_800C4C4E += 1;
            break;
        }
    }
    func_80032488(arg0);
}

void func_80117950(StgRec *, s32);

void func_801183A4(StgRec *arg0, s32 arg1) {
    PS1_FN(StgFnSub, D_80132C20[arg0->f08])(arg0, &arg0->f4E0);
    func_80117950(arg0, arg1);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80118404);

void func_80119114(StgRec *, void *);
extern u32 D_80132C30[];
void func_8002C8CC(u8 *, s32, s32, s32);

void func_80118440(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;

    u8 temp_a1;
    u8 *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    temp_s1 = (u8 *)arg0 + 0x4E0;
    PS1_FN(StgFnArgs, D_80132C30[arg0->f08])(arg0, D_800C4C48, temp_s1);
    func_80119114(arg0, temp_s1);
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, (s32)((StgTabRec *)arg0->f4E0)->f02);
    } else {
        func_80032488(arg0);
    }
    if (temp_s1[0x12] != 0) {
        func_8002C8CC((u8 *)arg0, 0x80, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80118560);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80118638);

void func_801190BC(StgRec *arg0, void *arg1, void *arg2) {}

extern u32 D_80132D38[];
void func_801190C4(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_80132D38[arg2];
}

extern u32 D_80132D64[];
void func_801190EC(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80132D64[arg2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80119114);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011925C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80119320);

void func_8003346C(u8 *);
void func_80033A28(u8 *);
void func_8011C080(StgRec *);
s32 func_8011C260(StgRec *);
extern u32 D_80132DAC[];
extern s32 D_80132DE4[];
extern u32 D_80132DF0[];

/* The sub-record at 0x440 of the record, the part the per-frame update uses (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 f00;         /* 0x00, flag bits */
    u16 f02;         /* 0x02, a random halfword */
    u8 pad04[0x4];
    u16 f08;         /* 0x08 */
    s16 fA;          /* 0x0A */
    u32 fC;          /* 0x0C */
    s16 f10;         /* 0x10 */
    s16 f12;         /* 0x12 */
    s16 f14;         /* 0x14 */
    u8 pad16[0x22];
    SVECTOR f38;     /* 0x38 */
    VECTOR f40;      /* 0x40 */
    u8 pad50[0x2];
    s8 f52;          /* 0x52 */
    s8 f53;          /* 0x53 */
    u8 pad54[0x1C];
    u16 f70;         /* 0x70 */
    u8 pad72[0x6];
    u16 f78;         /* 0x78 */
    s16 f7A;         /* 0x7A */
} StgFoeSub;
PS1_LAYOUT(StgFoeSub, 0x7C);

void func_80119714(StgRec *arg0) {
    StgFoeSub *s = (StgFoeSub *)((u8 *)arg0 + 0x440); /* PS1-layout */
    u16 br;
    s32 i;
    s32 v;
    u8 a1;

    br = 0x4210; /* matching form: a local for the stored brightness makes cc1 load it before the loop counter */
    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    for (i = 15; i >= 0; i--) {
        *(s16 *)((u8 *)arg0 + 0x186 + i * 8) = br; /* PS1-layout: the pad halfword of the 16 vectors from 0x180 */
    }
    s->f02 = rand();
    func_8005D4C0();
    arg0->f0E &= 0xF8;
    arg0->f0F &= 0x11;
    if (s->f00 & 4) {
        func_8011C260(arg0);
    }
    PS1_FN(StgFn, D_80132DAC[arg0->f09])(arg0);
    v = D_80132DE4[s->f53];
    arg0->f78 = v;
    if (v != 0) {
        s->fC = func_8004B414((u8 *)arg0);
    } else {
        s->fC = 0;
    }
    if (s->f00 & 1) {
        switch (arg0->f09) {
        case 5:
            if (arg0->f6E > 0 && --s->f70 != 0) {
                break;
            }
            /* fallthrough */
        case 0:
        case 2:
        case 3:
        case 4:
        case 6:
            if (arg0->f6E > 0) {
                func_8011C080(arg0);
            } else {
                arg0->f09 = 7;
            }
            break;
        case 1:
            arg0->f09 = 2;
            break;
        default:
            arg0->f09 = 0;
            break;
        }
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B */
        s->f00 &= 0xFFFE;
    }
    if (s->fA != 0) {
        s->fA = s->fA - 1;
    }
    if (s->f78 != 0) {
        s->f78 = s->f78 - 1;
    } else {
        s->f7A = -1;
    }
    if (s->f00 & 0x20) {
        a1 = arg0->fAC;
        if (arg0->fAD != a1) {
            func_800322A8((u8 *)arg0, a1, 0);
        } else {
            func_80032488(arg0);
        }
    } else {
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
    }
    arg0->f44 = ((u16)((StgMove *)arg0)->pos.x - (u16)((StgMove *)arg0)->pos2.x) * 0x10;
    arg0->f46 = ((u16)((StgMove *)arg0)->pos.y - (u16)((StgMove *)arg0)->pos2.y) * 0x10;
    arg0->f48 = ((u16)((StgMove *)arg0)->pos.z - (u16)((StgMove *)arg0)->pos2.z) * 0x10;
    if ((arg0->f00 & 2) && arg0->f180[0].pad == 0x4210) {
        func_8002C8CC((u8 *)arg0, 0x80, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (s->f00 & 2)) {
        s->f38.vx = 0;
        if (s->f00 & 0x400) {
            s->f38.vy = -0x200;
        } else {
            s->f38.vy = 0x200;
        }
        s->f38.vz = 0;
        ApplyMatrix((MATRIX *)((u8 *)arg0 + 0x240), &s->f38, &s->f40); /* PS1-layout */
        s->f10 = arg0->f180[0].vx + s->f40.vx;
        s->f12 = arg0->f180[0].vy + s->f40.vy;
        s->f14 = arg0->f180[0].vz + s->f40.vz;
        func_800341BC((u8 *)s + 0x10 /* PS1-layout: the 8-byte source */, 0x68, 0, 0x8000, arg0->f01,
                      (u8 *)s + 0x18 /* PS1-layout: the object's record */, D_80132DF0[s->f52] | s->f08, 0, 0);
    }
}

void func_80119AF8(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80119B18);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_80119CA0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011A080);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011A488);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011A8A8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011B000);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011B4B4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011BA74);

u8 *func_80031498(void);

s32 func_8011BC80(void) {
    StgRec *temp_v0;
    s32 temp_v1;

    temp_v0 = (StgRec *)func_80031498();
    temp_v1 = 1;
    if (temp_v0 != NULL) {
        temp_v0->f02 = 0x13;
        temp_v0->f04 = 2;
        temp_v0->f20 = 0xFF3F0000;
        temp_v0->f00 = temp_v1;
        temp_v0->f03 = 0;
        temp_v0->f0F = temp_v1;
        temp_v0->f1C = 0;
        temp_v0->f24 = 0x08FC0000;
        temp_v0->f56 = 0;
        func_80030150((s32 *)&((StgMove *)temp_v0)->fix, (s16 *)&((StgMove *)temp_v0)->pos);
        temp_v0->f06 |= 0x20;
        return 0;
    }
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011BD08);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011BDD8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011C080);

s32 func_80042208(void);
void func_8001A050(s16 id, StgPos *pos);
extern u32 D_8009884C;

/* The sub-record at 0x440 of the record, the part the hit handler uses (PS1-layout: offsets from 0x440 in the comments). */
typedef struct {
    u16 f00;         /* 0x00, flag bits */
    u8 pad02[0x8];
    u16 fA;          /* 0x0A */
    u8 pad0C[0xC];
    u32 f18;         /* 0x18 */
    u8 pad1C[0x58];
    u32 f74;         /* 0x74, address of the next s32 threshold */
    s16 f78;         /* 0x78 */
    s16 f7A;         /* 0x7A */
} StgHitSub;
PS1_LAYOUT(StgHitSub, 0x7C);

s32 func_8011C260(StgRec *arg0) {
    StgHitSub *s;
    u32 w;
    u32 dmg;
    s32 v;
    s32 k;
    s32 fill;
    u32 p; /* the loop's cursor is a PS1 address: it ends 8 bytes before the record */

    w = *(u32 *)((u8 *)arg0 + 0x458); /* PS1-layout */
    dmg = w & 0x00FFFFFF; /* the low 24 bits are the damage; written 0x00FFFFFF so the PC lint does not take it for an OT-link mask */
    s = (StgHitSub *)((u8 *)arg0 + 0x440); /* PS1-layout */
    if (dmg != 0) {
        if (w & 0x38000000) {
            /* f6E is read twice (once for fB2, once for the subtraction), as the original does; a shared load does not match */
            arg0->fB2 = arg0->f6E;
            arg0->f6E = arg0->f6E - dmg;
            if (arg0->f6E <= 0) {
                if (func_80042208() != 0) {
                    s->f00 &= 0xFFF3;
                    arg0->fB2 = 0;
                    arg0->f6E = 0;
                    dmg = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[9]; /* PS1-layout: entry of the table, byte +9 */
                } else {
                    arg0->f6E = 1;
                }
            }
            v = s->f7A;
            if (s->f7A < 0) {
                if (arg0->f6E < *PS1_P(s32, s->f74)) {
                    s->f7A = 0;
                    s->f78 = 0x3C;
                    s->f74 += 4;
                    func_8001A050(0x1E1, &arg0->pos);
                }
                v = s->f7A < 3;
            } else {
                v = v < 3;
            }
            if (v != 0) {
                if (arg0->f6E < (s16)(arg0->fB0 / 10) * 7 && !(s->f00 & 0x800)) {
                    s->f7A = 3;
                    s->f78 = 0x3C;
                    s->f00 |= 0x800;
                    func_8001A050(0x1E5, &arg0->pos);
                } else if (arg0->f6E < (s16)(arg0->fB0 / 10) * 5 && !(s->f00 & 0x1000)) {
                    s->f7A = 3;
                    s->f78 = 0x3C;
                    s->f00 |= 0x1000;
                    func_8001A050(0x1E6, &arg0->pos);
                } else if (arg0->f6E < (s16)(arg0->fB0 / 10) * 2 && !(s->f00 & 0x2000)) {
                    s->f7A = 3;
                    s->f78 = 0x3C;
                    s->f00 |= 0x2000;
                    func_8001A050(0x1E7, &arg0->pos);
                }
            }
            if (s->f00 & 8) {
                s->fA = s->fA + dmg;
                if ((s->f18 & 0x20000000) || (s16)s->fA >= (s32)PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[9]) { /* PS1-layout */
                    func_8001A050(0xA2, &arg0->pos);
                    s->fA = 0;
                }
            } else {
                func_8001A050(0xA0, &arg0->pos);
            }
            fill = 0x7FFF; /* kept in a local, set before the loop counter, for the original register order */
            k = 0xF;
            p = PS1_A(arg0) + 0x78;
            do {
                *PS1_P(s16, p + 0x186) = fill; /* PS1-layout */
                k -= 1;
                p -= 8;
            } while (k >= 0);
            arg0->f0F |= 2;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

void func_8002C8CC(u8 *, s32, s32, s32);
extern u32 D_80132EE4[];

void func_8011C5C4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80132EE4[arg0->f08])(arg0);
    func_8002C8CC((u8 *)arg0, 0x100, 0x200, 0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011C620);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80117BCC", func_8011C790);
