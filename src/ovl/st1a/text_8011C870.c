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
void func_80117D98(StgRec *arg0, StgRec *arg1);
void func_8011801C(void *arg0);
typedef void StgFnSub(void *, void *);
extern u32 D_80132C18[];
extern u32 D_80132C20[];
void func_80118234(void *arg0, void *arg1);
extern u8 D_800C4C4E;
void func_80032488(void *rec);
void func_801182DC(void *arg0, void *arg1);
void func_80117950(StgRec *, s32);
void func_801183A4(StgRec *arg0, s32 arg1);
void func_80119114(StgRec *, void *);
extern u32 D_80132C30[];
void func_80118440(ObjHdr *h);
void func_801190BC(StgRec *arg0, void *arg1, void *arg2);
extern u32 D_80132D38[];
void func_801190C4(void *arg0, StgInitA *arg1, s32 arg2);
extern u32 D_80132D64[];
void func_801190EC(void *arg0, StgInitB *arg1, s32 arg2);
void func_80119AF8(u8 *arg0);
u8 *func_80031498(void);
s32 func_8011BC80(void);
extern u32 D_80132EE4[];
void func_8011C5C4(ObjHdr *h);
void func_8005D4E8(void);

void func_8011C870(StgRec *arg0) {
    s32 n;
    s32 i;
    StgFx *fx;
    u8 *o;
    u8 *s = (u8 *)arg0 + 0x440; /* PS1-layout: the s16 cursor at +0xCE (record offset 0x50E) */

    switch (arg0->f09) {
    case 0: /* stacked on default: with only three arms cc1 compiles a compare chain, not the original jump table */
    default:
        o = func_80031518();
        if (o != NULL) {
            o[0] = 1; /* PS1-layout */
            o[2] = 0x33; /* PS1-layout */
            o[3] = 0xFC; /* PS1-layout */
            *(s16 *)(o + 0x14) = 0xC8; /* PS1-layout */
            *(s16 *)(o + 0x16) = 0xC8; /* PS1-layout */
            *(s16 *)(o + 0x18) = 0xC8; /* PS1-layout */
            *(s16 *)(o + 0x1A) = 0x700; /* PS1-layout */
            o[0xB] = 0x20; /* PS1-layout; matching form: byte +0xB is stored before +0xA (forward order changes two lines) */
            o[0xA] = 0; /* PS1-layout */
        }
        func_8001A008(0x20C, 0, 0);
        func_8005D4E8();
        *(s16 *)(s + 0xCE) = 0; /* PS1-layout */
        arg0->f0B = 0x5A;
        arg0->f09 = arg0->f09 + 1;
        return;
    case 1:
        n = *(s16 *)(s + 0xCE) * 3; /* PS1-layout */
        for (i = n; i < n + 3; i++) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 2;
                fx->f38 = *(StgPos *)((u8 *)arg0 + 0x180 + i * 8); /* PS1-layout */
                fx->f38.x = (u16)(fx->f38.x - 0x80 + (rand() & 0xFF));
                fx->f38.y = (u16)(fx->f38.y - 0x80 + (rand() & 0xFF));
                fx->f38.z = (u16)(fx->f38.z - 0x80 + (rand() & 0xFF));
            }
        }
        *(s16 *)(s + 0xCE) = *(u16 *)(s + 0xCE) + 1; /* PS1-layout */
        if (*(s16 *)(s + 0xCE) >= 5) { /* PS1-layout */
            *(s16 *)(s + 0xCE) = 0; /* PS1-layout */
        }
        arg0->f0B = arg0->f0B - 1;
        if (arg0->f0B == 0) {
            arg0->f09 = arg0->f09 + 1;
        }
        if (arg0->f0B == 0xA) {
            func_8001DA8C(0x6C);
            return;
        }
        break;
    /* states 2..7 each advance alone; one stacked arm changes the register that holds arg0 (the duplicated arms are kept for the match) */
    case 2:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 3:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 4:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 5:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 6:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 7:
        arg0->f09 = arg0->f09 + 1;
        return;
    case 8:
        break;
    }
}

u8 *func_80031518(void);

void func_8011CAB4(StgRec *arg0) {
    u8 *temp_v0;
    u8 temp_v1;

    temp_v1 = arg0->state;
    if ((temp_v1 == 0) || (temp_v1 != 1)) { /* redundant == 0 test kept: it makes cc1 emit the original beqz/beq pair */
        temp_v0 = func_80031518();
        if (temp_v0 != NULL) {
            /* PS1-layout: initialize the allocated record at offsets 0, 2, 3, 0xA, 0xB, 0x14, 0x16, 0x18 and 0x1A. */
            temp_v0[0] = 1;
            temp_v0[2] = 0x33;
            temp_v0[3] = 0xFC;
            *(u16 *)&temp_v0[0x16] = 0x10;
            *(u16 *)&temp_v0[0x18] = 0x10;
            *(u16 *)&temp_v0[0x1A] = 0x500;
            *(u16 *)&temp_v0[0x14] = 0;
            temp_v0[0xB] = 0x1E;
            temp_v0[0xA] = 0;
        }
        arg0->f0B = 0x1E;
        arg0->state = arg0->state + 1;
        return;
    }
    arg0->f0B = arg0->f0B - 1;
    if (arg0->f0B == 0) {
        *(u16 *)((u8 *)arg0 + 0x4DE) = 0; /* PS1-layout */
        arg0->f09 = 1;
        arg0->state = 0;
        arg0->f0B = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011CB80);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011CE4C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011D240);

/* The sub-record at 0x440 of the record (PS1-layout: offsets from 0x440 in the comments). */
/* The effect object func_80031518 hands out (PS1-layout: offsets in the comments). */
typedef struct {
    u8 f00;          /* 0x00 */
    u8 pad01;
    u8 f02;          /* 0x02 */
    u8 f03;          /* 0x03 */
    u8 pad04[0x08];
    u8 fC;           /* 0x0C */
    u8 pad0D[0x7];
    StgPos pos;      /* 0x14 */
    u8 pad1C[0x28];
    SVECTOR dir;     /* 0x44 */
    u8 pad4C[0x6C];
    u32 fB8;         /* 0xB8 */
    u8 padBC[0x18];
    u32 fD4;         /* 0xD4 */
} StgEffObj;
PS1_LAYOUT(StgEffObj, 0xD8);

typedef struct {
    StgPos pos;      /* 0x00 */
    u8 pad8[0x90];
    s16 f98;         /* 0x98 */
    u8 f9A;          /* 0x9A */
    u8 f9B;          /* 0x9B */
    u8 pad9C[0x3C];
    u32 fD8;         /* 0xD8, address of the effect object */
} StgSub440;
PS1_LAYOUT(StgSub440, 0xDC);

s32 func_8011F150(StgRec *, s32);
extern s8 D_80132F3C[28];

void func_8011DA38(StgRec *arg0) {
    StgSub440 *sub;
    s32 step;
    StgEffObj *obj;
    StgPos *target;
    VECTOR dir;
    s16 y;
    u8 st;
    u8 a4;

    st = arg0->state;
    sub = (StgSub440 *)((u8 *)arg0 + 0x440); /* PS1-layout */
    switch (st) {
    case 0:
    default:
        sub->pos = ((PL_WORK *)D_800B51B0)->pos;
        arg0->state = arg0->state + 1;
        return;
    case 1:
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sub, arg0->f56 & 0xFFF, 0x80);
        if (step != 0) {
            arg0->f56 = arg0->f56 + step;
            return;
        }
        func_8001A050(0x1F1, &arg0->pos);
        sub->f98 = 1;
        sub->f9A = 5;
        sub->f9B = 0;
        arg0->state = arg0->state + 1;
        return;
    case 2:
        arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56 & 0xFFF, 0x80);
        y = arg0->pos.y + D_80132F3C[arg0->fA4];
        arg0->pos.y = y;
        arg0->f20 = (u32)(s32)y << 0x10;
        if (arg0->fA7 < 0) {
            func_8001A050(0x1FF, &arg0->pos);
            func_8001A050(0x1F2, &arg0->pos);
            sub->f98 = 1;
            sub->f9A = 6;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        return;
    case 3:
        if (arg0->fA4 == 2) {
            func_8001A050(0x1F3, &arg0->pos);
        }
        a4 = arg0->fA4;
        if (((u32)(a4 - 2) < 9U) && !(a4 & 1)) {
            obj = (StgEffObj *)func_80031518();
            if (obj != NULL) {
                target = (StgPos *)((u8 *)arg0 + 0x1D8); /* PS1-layout */
                obj->f00 = 1;
                obj->f02 = 0x32;
                obj->f03 = 3;
                dir.vx = target->x - arg0->pos.x;
                dir.vy = 0;
                dir.vz = target->z - arg0->pos.z;
                VectorNormalS(&dir, &obj->dir);
                obj->pos = *target;
                obj->pos.y = -2;
            }
        }
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9A = 7;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 4:
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9A = 0;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 5:
        if (func_8011F150(arg0, -5) != 0) {
            arg0->f09 = 1;
            arg0->state = 0;
            arg0->f0B = 0;
        }
        break;
    case 6:
    case 7:
    case 8:
        break;
    }
}

extern u8 D_800B5558[];

void func_8011DCD8(StgRec *arg0) {
    StgSub440 *sub;
    s32 step;
    StgEffObj *obj;
    u8 st;
    s32 pad[4]; /* unused: the original frame is 16 bytes larger */

    st = arg0->state;
    sub = (StgSub440 *)((u8 *)arg0 + 0x440); /* PS1-layout */
    switch (st) {
    case 0:
    default:
        sub->pos = *(StgPos *)D_800B51C4;
        arg0->state = arg0->state + 1;
        return;
    case 1:
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)sub, arg0->f56 & 0xFFF, 0x80);
        if (step != 0) {
            arg0->f56 = arg0->f56 + step;
            return;
        }
        sub->f98 = 1;
        sub->f9A = 0xF;
        sub->f9B = 0;
        arg0->state = arg0->state + 1;
        obj = (StgEffObj *)func_80031518();
        if (obj != NULL) {
            sub->fD8 = PS1_A(obj);
            obj->f00 = 1;
            obj->f02 = 0x33; /* store order kept for the match (it fixes which registers hold 1 and 0x33) */
            obj->f03 = 1;
            obj->fB8 = PS1_A(D_800B5558);
            obj->fD4 = PS1_A(arg0);
            return;
        }
        return;
    case 2:
        arg0->f56 = arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56 & 0xFFF, 0x80);
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9A = 0x10;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 3:
        if (arg0->fA4 == 9) {
            func_8001A050(0x1FD, &arg0->pos);
            PS1_P(StgEffObj, sub->fD8)->fC = 1;
        }
        if (arg0->fA7 < 0) {
            sub->f98 = 1;
            sub->f9A = 0;
            sub->f9B = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 4:
        arg0->f09 = 1;
        arg0->state = 0;
        arg0->f0B = 0;
        break;
    case 5:
    case 6:
    case 7:
    case 8:
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011DE9C);

void func_8011E9D0(StgRec *arg0) {
    arg0->f08 = 2;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011E9E8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011EA54);

s32 func_8011EAC0(s16 *arg0) {
    s32 dx = arg0[0];
    s32 dy = arg0[2] - 0x400;

    return (dx * dx + dy * dy) <= 0xC5C0F;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011EAFC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011ED6C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011F150);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011F1AC);

void func_8011F208(void) {
    u8 *temp_v0;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x32;
        temp_v0[3] = 1;
        *(StgPos *)&temp_v0[0x14] = *(StgPos *)D_800B51C4;
        *(u16 *)&temp_v0[0x16] = (u16)(*(u16 *)&temp_v0[0x16] - 0x3E8);
    }
}

void func_8005D4D4(void);
void func_8005D620(u8 *, s32, s32, s32, s32);
void func_8005D7C0(void);
extern u32 D_8009884C;

StgRec *func_8011F27C(void) {
    StgRec *r = (StgRec *)func_80031498();
    s16 v;

    if (r != NULL) {
        r->f00 = 1;
        r->f02 = 0x16;
        r->pos.y = -0x33;
        r->pos.z = 0x400;
        r->pos.x = 0;
        r->f04 = 0;
        r->f58 = 0;
        r->f56 = 0;
        r->f54 = 0;
        r->f48 = 0;
        r->f46 = 0;
        r->f44 = 0;
        r->f06 |= 0x20;
        ((StgMove *)r)->fix.x = (u32)r->pos.x << 16;
        ((StgMove *)r)->fix.y = (u32)r->pos.y << 16;
        ((StgMove *)r)->fix.z = (u32)r->pos.z << 16;
        ((StgMove *)r)->pos2 = ((StgMove *)r)->pos;
        ((StgMove *)r)->fix2 = ((StgMove *)r)->fix;
        ((StgMove *)r)->rot2 = ((StgMove *)r)->rot;
        func_8005D7C0();
        v = (u32)PS1_P(u8, *PS1_P(u32, D_8009884C + r->f02 * 4))[8] << 8; /* PS1-layout: entry of the table, byte +8 */
        r->f6E = v;
        r->fB0 = v;
        r->fB2 = v;
        func_8005D620((u8 *)r, 0, 0, 0x81, 0x806468);
        func_8005D4D4();
    } else {
        return NULL; /* the return in each arm (null arm first) keeps the early-out layout */
    }
    return r;
}

void func_8011F3E0(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s16 temp_a1;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 2;
        func_8002F9C4((u8 *) arg0, NULL);
        *(s32 *) &arg0->f44 = 0; /* PS1-layout: a word store over f44 and f46 */
        *(s32 *) &arg0->f48 = 0; /* PS1-layout: a word store over f48 and f4A */
        arg0->f158 = 0x02000200;
        *(u32 *) &arg0->f15C = 0x42100200; /* PS1-layout: a word store over f15C and f15E */
        arg0->f78 = 0;
        func_800322A8((u8 *) arg0, 0x14, 0);
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->f0E = 0;
        arg0->f0F = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
        return;
    case 1:
        temp_a1 = arg0->f44;
        if (temp_a1 != 0) {
            func_8002FEA4((u8 *) arg0, temp_a1, 0, 0);
        }
        if (arg0->f0C == 0) {
            func_80032488((u8 *) arg0);
            return;
        }
        func_800322A8((u8 *) arg0, (s32) arg0->f0D, 0);
        arg0->f0C = 0;
        return;
    }
}

extern u32 D_80133078[];
void func_8011F4DC(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80133078[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011F578);

void func_8002CA10(void *, s32, s32, s32);
void func_80037738(s32 a, s32 b);
/* Two tables of 6 byte pairs (PS1-layout: D_80133061 and D_8013306D are the second column of D_80133060 and D_8013306C, named apart because
 * the original code addresses them as separate symbols; the index idx * 2 <= 10 stays inside the real 12-byte table). */
extern u8 D_80133060[12];
extern u8 D_80133061[11];
extern u8 D_8013306C[12];
extern u8 D_8013306D[11];

s32 func_80049C24(u8 *);

void func_8011F73C(StgRec *arg0) {
    s32 idx;
    s32 r;
    u8 flags;
    u8 cnt;

    flags = arg0->f0F;
    cnt = arg0->f0B - 1;
    arg0->f0B = cnt;
    if (!(flags & 1)) {
        *(u16 *)((u8 *)arg0 + 0x9A) = (*(u16 *)((u8 *)arg0 + 0x9A) + 8) & 0x3F; /* PS1-layout */
    } else {
        idx = (0xF0 - cnt) % 6;
        if (!(flags & 8)) {
            *((u8 *)arg0 + 0x96) = D_80133060[idx * 2]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_80133061[idx * 2]; /* PS1-layout */
        } else {
            *((u8 *)arg0 + 0x96) = D_8013306C[idx * 2]; /* PS1-layout */
            *((u8 *)arg0 + 0x97) = D_8013306D[idx * 2]; /* PS1-layout */
        }
        arg0->f8C = 0x2C808080;
        func_8002CA10(&arg0->pos, 0x30, 0x200, 0);
    }
    if ((arg0->f0B != 0) && (arg0->pos.y < 0)) {
        arg0->f44 = arg0->f44 + arg0->f4C;
        arg0->f46 = arg0->f46 + arg0->f4E;
        arg0->f48 = arg0->f48 + arg0->f50;
        arg0->f1C = arg0->f1C + (s32)((u32)(s32)arg0->f44 << 8);
        arg0->f20 = arg0->f20 + (s32)((u32)(s32)arg0->f46 << 8);
        arg0->f24 = arg0->f24 + (s32)((u32)(s32)arg0->f48 << 8);
        func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)&arg0->pos);
        *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z; /* PS1-layout */
    } else {
        arg0->f00 = 0;
        func_800318D8((u8 *)arg0);
    }
    if (*(u32 *)((u8 *)arg0 + 0xBC) & 0x02000000) { /* PS1-layout */
        *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
        arg0->f08 = arg0->f08 + 1;
        return;
    }
    func_800341BC((u8 *)&arg0->pos, *(u16 *)&arg0->f98, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xBC /* PS1-layout */, *(s8 *)&arg0->f0E | 0x08000000, 0, 0x80);
    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    r = func_80049C24((u8 *)arg0);
    if (r != 0) {
        arg0->f08 = arg0->f08 + 1;
    }
    if (!(arg0->f0F & 4)) {
        func_80037738(r, 0x28);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011F9A4);

void func_8011FA10(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 7;
    arg1->f2 = 0x80;
    arg1->f3 = 0x42;
    arg1->f38 = arg0->pos;
}

void func_8011FA50(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 3;
    arg1->f2 = 0x83;
    arg1->f3 = 0;
    arg1->f1C = arg0->pos.x;
    arg1->f1E = -1;
    arg1->f20 = arg0->pos.z;
}

extern u32 D_80133084[];

void func_8011FA80(StgRec *arg0) {
    PS1_FN(StgFn, D_80133084[arg0->f08])(arg0);
}

void func_8011FABC(StgRec *arg0) {
    StgMove *m;
    u16 temp_a0;
    u16 temp_a1;
    u16 temp_v1;

    m = (StgMove *)arg0;
    temp_v1 = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    temp_a0 = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    temp_a1 = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f0E = 0x18;
    arg0->pos.x = temp_v1;
    *(s16 *)((u8 *)arg0 + 0x90) = temp_v1; /* PS1-layout */
    arg0->pos.y = temp_a0;
    *(s16 *)((u8 *)arg0 + 0x92) = temp_a0; /* PS1-layout */
    arg0->pos.z = temp_a1;
    *(s16 *)((u8 *)arg0 + 0x94) = temp_a1; /* PS1-layout */
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    arg0->fCC = ratan2(*D_800B51C4 - arg0->pos.x, *D_800B51C8 - arg0->pos.z);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011FB90);

void func_8011FC74(StgRec *arg0) {
    if (*(s8 *)((u8 *)arg0 + 0xC) == 0) { /* PS1-layout */
        func_800318D8((u8 *)arg0);
    }
}

extern u32 D_80133090[];

void func_8011FCA4(StgRec *arg0) {
    PS1_FN(StgFn, D_80133090[arg0->f08])(arg0);
}

s32 func_80030254(u8 *, StgRec *);
void func_8011FCE0(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_8011FFAC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80120208);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80120420);

void func_80120638(u8 *arg0) {
    func_800318D8(arg0);
}

s32 func_80120658(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) != 0;
}

s32 func_8012067C(u8 *arg0) {
    /* PS1-layout: a sub-record at +0xCC of an unidentified record */
    return func_8003648C(arg0 + 0xCC, arg0) == 0;
}

extern u8 D_801330AC[];
void func_80036478(u8 *, u8, u32);
void func_801206A0(StgRec *r) {
    s32 h;
    s32 y;
    s32 t;
    s32 d;
    s32 lim;
    u8 *sub;
    s32 pad[2];

    r->f00 |= 6;
    func_8002F9C4((u8 *)r, 0);
    r->f78 = PS1_A(D_801330AC);
    r->f74 = 1;
    r->f0C = 0;
    r->f44 = 0;
    r->f56 = rand() & 0xFFF;
    sub = (u8 *)r + 0xCC; /* PS1-layout: the sub-record starts at +0xCC */
    r->fB4 = 0x808080;
    r->fE4 = 0x02000000;
    func_80036478(sub, 1, -0x60);
    r->fEC = 0;
    r->fE8 = 0;
    r->fDC = rand() & 0xFFF;
    h = func_80048E6C((u8 *)r);
    lim = (s16)h - 0x82;
    y = r->pos.y;
    t = y;
    r->fDE = h;
    if (lim < y) {
        /* The two arms are identical on purpose: the split makes the compiler copy the y value into its own register. */
        if (t) {
            r->pos.y = h - 0x82;
            d = 0x82;
        } else {
            r->pos.y = h - 0x82;
            d = 0x82;
        }
    } else {
        d = t - h;
    }
    r->fE0 = d;
    /* PS1-layout: halfword 0x16 of the sub-record at +0xCC */
    ((s16 *)(sub + 0x16))[0] = -0x82;
    r->f08++;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_801207A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80120950);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80120C54);

s32 func_8001E83C(s32, s32, s32, s32);
extern u32 D_801330B8[];

void func_80120D40(StgRec *arg0) {
    u32 temp_v1;
    u8 *temp_s1;

    temp_v1 = arg0->fE8;
    temp_s1 = (u8 *)arg0 + 0xCC; /* PS1-layout */
    if (temp_v1 != 0) {
        if (temp_v1 & 0x20000000) {
            arg0->f0C = 1;
            arg0->f09 = 2;
            arg0->f66 = func_8001E83C(0, 0, *(s16 *)&arg0->fF0, *(s16 *)&arg0->fF4); /* PS1-layout */
        }
        if (arg0->fE8 & 0x02000000) {
            arg0->f09 = 2;
        }
        temp_v1 = arg0->fE8;
        if ((temp_v1 & 0x08000000) && (temp_v1 & (~0U >> 8))) {
            arg0->f09 = 2;
        }
    }
    PS1_FN(StgFn, D_801330B8[arg0->f09])(arg0);
    func_800341BC((u8 *)arg0 + 0x14 /* PS1-layout */, 0x20, 0, 0x8000, arg0->f01, temp_s1 + 0x1C /* PS1-layout */, 0x04080000, 0x800000, 0);
    *(u32 *)(temp_s1 + 0x1C) = 0; /* PS1-layout */
}

void func_80120E50(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
extern u32 D_801330C4[];

void func_80120E70(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 sp10[8];
    MATRIX *temp_s1;
    s32 temp_v0;
    s32 temp_v1;
    s32 temp_a0;
    s32 temp_a1;
    s32 temp_e6;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    temp_v0 = *(s32 *)((u8 *)arg0 + 0x1C); /* PS1-layout */
    temp_v1 = *(s32 *)((u8 *)arg0 + 0x20); /* PS1-layout */
    temp_a0 = *(s32 *)((u8 *)arg0 + 0x24); /* PS1-layout */
    temp_a1 = *(s32 *)((u8 *)arg0 + 0x28); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x34) = temp_v0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x38) = temp_v1; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x3C) = temp_a0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x40) = temp_a1; /* PS1-layout */
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54); /* PS1-layout */
    PS1_FN(StgFn, D_801330C4[arg0->f08])(arg0);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    temp_e6 = *(s16 *)((u8 *)arg0 + 0xE6); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x8C) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x90) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x94) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x98) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x9C) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0xA0) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0xA4) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0xA8) = 0; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x100) = temp_e6; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0xFC) = temp_e6; /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0xF8) = temp_e6; /* PS1-layout */
    ScaleMatrix(temp_s1, (VECTOR *)((u8 *)arg0 + 0xF8)); /* PS1-layout */
    sp10[0] = 0x1000;
    sp10[1] = 0;
    sp10[2] = 0x1000;
    sp10[3] = 0;
    sp10[4] = 0x1000;
    sp10[5] = 0;
    sp10[6] = 0;
    sp10[7] = 0;
    RotMatrix((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)sp10); /* PS1-layout */
    MulMatrix(temp_s1, (MATRIX *)sp10);
    if (*(u8 *)arg0 & 2) {
        func_8002CA10((u8 *)arg0 + 0xAC, 0x30, 0x200, arg0->f56); /* PS1-layout */
    }
}

extern u32 D_801330DC[];

void func_80120FEC(StgRec *arg0) {
    PS1_FN(StgFn, D_801330DC[arg0->f08])(arg0);
}

void func_80121164(StgRec *);
void func_80121418(StgRec *);
extern s32 D_801330D0;

void func_80121028(StgRec *arg0) {
    s32 i;

    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0F = 0;
    arg0->f00 |= 0x46;
    func_80121164(arg0);
    arg0->fB4 = 0x02202020;
    func_8002F9C4((u8 *)arg0, NULL);
    for (i = 15; i >= 0; i--) {
        *(u32 *)((u8 *)arg0 + 0xCC + 4 * i) = 0; /* PS1-layout */
    }
    *(u32 *)&arg0->f78 = PS1_A(&D_801330D0);
    func_80121418(arg0);
}

s32 func_80121710(StgRec *);
s32 func_801218D0(StgRec *);

void func_801210B8(StgRec *arg0) {
    s8 temp_v0; /* narrow copy of the speed byte: keeps the original's register copy */
    s32 ret;

    temp_v0 = *(s8 *)&arg0->f0F;
    arg0->f0F = (temp_v0 >= 0x40) ? 0x40 : temp_v0 + 8;
    if (*(s8 *)&arg0->f0E != 0) {
        func_800318D8((u8 *)arg0);
        return;
    }
    ret = func_80121710(arg0);
    if (ret != 0) {
        arg0->f0F = ret;
    }
    if (func_801218D0(arg0) != 0) {
        arg0->fB4 = 0x02404040;
    } else {
        arg0->fB4 = 0x02202020;
    }
    func_80121164(arg0);
    func_80121418(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121164);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121418);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121710);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_801218D0);

extern u32 D_8013310C[];

void func_8012192C(StgRec *arg0) {
    PS1_FN(StgFn, D_8013310C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121968);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121C14);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80121ED4);


void func_80122000(StgRec *arg0) {
    func_800341BC((u8 *)&arg0->pos, 0x40, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, 0x04000040, 0, 0x80);
    arg0->fC4 = 0;
}

u8 *func_80031618(void);

void func_80122064(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        fx->f38.x = arg0->pos.x;
        fx->f38.y = arg0->pos.y;
        fx->f38.z = arg0->pos.z;
    }
}

s32 func_80048EA4(u8 *pos, s32 *vec, s32 arg2, u32 arg3);

void func_801220D0(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    StgPos *ang;
    StgFx *fx;
    u16 temp_a0;
    u16 temp_v0;
    u16 temp_v1;

    if (func_80048EA4((u8 *)&m->pos, 0, 0, 0xFFFF) < -0x11) {
        func_800318D8((u8 *)arg0);
        return;
    }
    m->fix2 = m->fix;
    m->pos2 = m->pos;
    ang = (StgPos *)((u8 *)arg0 + 0x44); /* PS1-layout */
    m->fix.x = m->fix.x + (s32)((u32)ang->x << 0xC);
    m->fix.y = m->fix.y + (s32)((u32)ang->y << 0xC);
    m->fix.z = m->fix.z + (s32)((u32)ang->z << 0xC);
    temp_v0 = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    temp_v1 = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    temp_a0 = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    m->pos.x = temp_v0;
    *(s16 *)((u8 *)arg0 + 0xAC) = temp_v0; /* PS1-layout */
    m->pos.y = temp_v1;
    *(s16 *)((u8 *)arg0 + 0xAE) = temp_v1; /* PS1-layout */
    m->pos.z = temp_a0;
    *(s16 *)((u8 *)arg0 + 0xB0) = temp_a0; /* PS1-layout */
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x1D;
        fx->f0D = 0;
        if (arg0->f03 == 2) {
            fx->f0E = 0;
        } else {
            fx->f0E = 1;
        }
        fx->f3 = 2;
        fx->f38.x = (u16)m->pos.x;
        fx->f38.y = (u16)m->pos.y;
        fx->f38.z = (u16)m->pos.z;
    }
}

extern u32 D_80133134[];

void func_8012222C(StgRec *arg0) {
    PS1_FN(StgFn, D_80133134[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80122268);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80122448);

void func_801226A8(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_801226BC(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_801226D0(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_801226E4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80122A24);

extern s8 D_800C1B6B;

void func_80122BC8(StgRec *arg0) {
    /* One call per arm (cc1 merges the tails back): a shared flags local compiles to different argument scheduling. */
    if (D_800C1B6B >= 2) {
        func_800341BC((u8 *)&arg0->pos, arg0->fB2 / 2, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, 0x040A0060, 0, 0x80);
    } else {
        func_800341BC((u8 *)&arg0->pos, arg0->fB2 / 2, 0, 0xA000, arg0->f01, (u8 *)arg0 + 0xC4 /* PS1-layout */, 0x040A0040, 0, 0x80);
    }
    arg0->fC4 = 0;
}

void func_80122C5C(StgRec *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 2;
        fx->f38.x = arg0->pos.x;
        fx->f38.y = arg0->pos.y;
        fx->f38.z = arg0->pos.z;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80122CC8);

void func_80122D44(StgRec *arg0) {
    s32 t;
    u8 v;

    v = arg0->f0B - 0x20;
    t = v & 0xFF;
    arg0->f0B = v;
    if (t <= 0) {
        func_800318D8((u8 *)arg0);
        return;
    }
    arg0->fB4 = 0x02000000 | (t << 16) | (t << 8) | t;
}

void func_80122DA4(StgRec *arg0) {
    arg0->f0B = (u8)(arg0->f0B + 8);
    arg0->state = (u8)(arg0->state + 8);
    if (arg0->f0B >= 0xF0) {
        func_800318D8((u8 *)arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80122DEC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80122FA0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80123154);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_801231A0);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80123260);

void func_8012367C(u8 *arg0) {
    func_800318D8(arg0);
}

void func_8012369C(void) {}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_801236A4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8011C870", func_80123A64);
