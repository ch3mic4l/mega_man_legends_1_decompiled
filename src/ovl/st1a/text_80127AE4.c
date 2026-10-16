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
#include "ovl/stganim.h"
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
void func_8011E9D0(StgRec *arg0);
s32 func_8011EAC0(s16 *arg0);
u8 *func_80031518(void);
void func_8011F208(void);
void func_8011F3E0(ObjHdr *h);
extern u32 D_80133078[];
void func_8011F4DC(StgRec *arg0);
void func_8011FA10(StgRec *arg0, StgFx *arg1);
void func_8011FA50(StgRec *arg0, StgFx *arg1);
extern u32 D_80133084[];
void func_8011FA80(StgRec *arg0);
extern u32 D_80133090[];
void func_8011FCA4(StgRec *arg0);
void func_80120638(u8 *arg0);
s32 func_80120658(u8 *arg0);
s32 func_8012067C(u8 *arg0);
void func_80120E50(StgRec *);
extern u32 D_801330DC[];
void func_80120FEC(StgRec *arg0);
void func_80121164(StgRec *);
void func_80121418(StgRec *);
extern s32 D_801330D0;
void func_80121028(StgRec *arg0);
extern u32 D_8013310C[];
void func_8012192C(StgRec *arg0);
void func_80122000(StgRec *arg0);
s32 func_80048EA4(u8 *pos, s32 *vec, s32 arg2, u32 arg3);
void func_801220D0(StgRec *arg0);
extern u32 D_80133134[];
void func_8012222C(StgRec *arg0);
void func_801226A8(u8 *arg0);
void func_801226BC(u8 *arg0);
void func_801226D0(u8 *arg0);
void func_80122D44(StgRec *arg0);
void func_80122DA4(StgRec *arg0);
void func_8012367C(u8 *arg0);
void func_8012369C(void);
extern u32 D_801331A8[];
void func_80124024(StgRec *arg0);
void func_80125438(StgRec *, s16 *);
extern u32 D_80133234[];
void func_80124AB4(ObjHdr *h);
extern u16 D_80133264[];
void func_80124B18(StgRec *arg0, void *arg1, void *arg2);
extern u32 D_8013323C[];
void func_80124BA8(StgRec *h, void *arg1, void *arg2);
void func_80125438(StgRec *arg0, s16 *arg1);
void func_801255CC(StgRec *arg0);
void func_80125B34(StgRec *arg0);
void func_8012642C(void *, void *);
extern u32 D_801335C0[];
void func_80126224(ObjHdr *h);
void func_80126288(StgRec *arg0, void *arg1, void *arg2);
extern u32 D_801335C8[];
void func_801262EC(StgRec *h, void *arg1, void *arg2);
void func_801273A0(StgRec *);
void func_8012751C(StgRec *);
extern u32 D_801335D0[];
void func_801264AC(ObjHdr *h);
extern u32 D_801335DC[];
void func_80126514(StgRec *h);
s32 func_80048C60(s16 *arg0);
extern u8 D_8013361C[];
void func_8012742C(StgRec *);
void func_8012748C(StgRec *);
void func_80126550(StgFx *h);
extern u8 D_80133624[];
void func_801265F4(StgFx *h);
extern u8 D_8013362C[];
void func_80126698(StgFx *h);
void func_8012673C(StgRec *arg0);
extern u8 D_8013363C[];
void func_80126780(StgFx *arg0);
void func_80126830(StgFx *arg0);
void func_80126890(StgFx *arg0);
extern u32 D_801335FC[];
void func_801268D8(StgRec *h);
void func_8001A008(s16 arg0, s32 arg1, s32 arg2);
extern u8 D_800B526D[];
extern s32 D_800C1C84[];
void func_80126914(StgFx *arg0);
void func_80126AF0(StgFx *arg0);
void func_80126CCC(StgFx *arg0);
extern u16 D_800C1C8C[];
void func_801270D4(StgFx *arg0);
void func_801272A4(StgFx *h);
void func_80127380(StgRec *h);
void func_80127F3C(void *);
extern u32 D_8013366C[];
void func_801277C4(ObjHdr *h);
extern u32 D_80133678[];
void func_80127814(StgRec *h);
void func_8012800C(StgRec *);
void func_8012806C(StgRec *);
void func_80127850(StgRec *arg0);
void func_8012788C(StgRec *arg0);
void func_801279E8(StgRec *arg0);
void func_80127A68(StgRec *arg0);
extern u32 D_80133690[];
void func_80127AA8(StgRec *h);
void func_8001D854(u8);
s32 func_80042238(u8 *);
extern u8 D_80098788;
extern u16 D_800C0F96[];
extern u8 D_801336A8[];

void func_80127AE4(StgFx *arg0) {
    StgRec *h = (StgRec *)arg0;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s8 cnt;  /* narrow: the zero test then compiles to sll 24, not andi 0xFF as the plain h->f0E form does */
    s32 ang; /* signed int: a (u16 & 0xFFF) compare would be unsigned (sltiu), the original is signed (slti) */

    switch (h->f09) {
    case 0:
        if (func_8001DA58(0x57U) == 0) {
            h->f09 = h->f09 + 1;
            return;
        }
        h->f09 = 0xFF;
        return;
    case 1:
        if (D_800C1C84[0] & 0x20) {
            D_800C1C84[0] &= ~0x20;
            h->f09 = h->f09 + 1;
            return;
        }
        return;
    case 2:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            h->f09 = h->f09 + 1;
            return;
        }
        return;
    case 3:
        pl->f09 = pl->f09 + 1;
        h->f09 = h->f09 + 1;
        return;
    case 4:
        D_800C0F96[0] = 0;
        pl->fBD |= 0x20;
        h->f09 = h->f09 + 1;
        return;
    case 5:
        if (*(s8 *)&h->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        cnt = h->f0E - 1;
        h->f0E = cnt;
        if (cnt == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_801336A8), 0x10060400);
            func_8003AC9C(func_80048C60((s16 *)(D_801336A8 + 8)), 0x10060500);
            h->f0F = 0;
            if (pl->rot.y < 0x800) {
                h->f09 = 6;
            } else if (pl->rot.y < 0x801) {
                h->f09 = 8;
            } else {
                h->f09 = 7;
            }
            return;
        }
        return;
    case 6:
        ang = (u16)pl->rot.y;
        if ((ang & 0xFFF) >= 0x801) {
            D_800C0F96[0] = 0;
            pl->fBD |= 0x10;
            pl->savedPos = pl->pos;
            pl->savedFix = pl->fix;
            pl->savedRot.y = 0x800;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            h->f09 = 8;
            return;
        }
        D_800C0F96[0] = pl->f12A;
        return;
    case 7:
        ang = (u16)pl->rot.y;
        if ((ang & 0xFFF) < 0x800) {
            D_800C0F96[0] = 0;
            pl->fBD |= 0x10;
            pl->savedPos = pl->pos;
            pl->savedFix = pl->fix;
            pl->savedRot.y = 0x800;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            h->f09 = 8;
            return;
        }
        D_800C0F96[0] = pl->f128;
        return;
    case 8:
        func_8001D854(0x10);
        h->f09 = h->f09 + 1;
        /* fallthrough */
    case 9:
        D_800C0F96[0] = pl->f124;
        if (pl->pos.z >= 0x301) {
            D_800C0F96[0] = 0;
            h->f09 = h->f09 + 1;
        }
        return;
    case 10:
        D_800C0F96[0] = 0;
        h->f0F = h->f0F + 1;
        if ((s8)h->f0F == 0xF) {
            h->f0E = 0x20;
            func_8003AC9C(func_80048C60((s16 *)D_801336A8), 0x60400);
            func_8003AC9C(func_80048C60((s16 *)(D_801336A8 + 8)), 0x60500);
            h->f09 = h->f09 + 1;
            return;
        }
        return;
    case 11:
        if (D_80098788 == 0) {
            func_8001DA8C(0x57U);
            h->f09 = 0xFF;
            return;
        }
        return;
    default:
        return;
    }
}

void func_80127EA4(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 temp_v0;
    u8 var_v0;

    arg0->f08 = PS1_P(StgRec, *(u32 *)&arg0->f44)->f08;
    temp_v0 = PS1_P(StgRec, *(u32 *)&arg0->f44)->f0E;
    arg0->f0E = temp_v0;
    if (temp_v0 == 0) {
        var_v0 = arg0->f00 & 0xFD;
    } else {
        var_v0 = arg0->f00 | 2;
    }
    arg0->f00 = var_v0;
}

void func_80127EE8(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    *(u32 *)&arg0->f48 = (*(u32 *)&arg0->f48 + 8) & 0xFFF; /* PS1-layout: a word over f48 and pad4A */
}

void func_80127F00(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *p = PS1_P(StgRec, *(u32 *)&arg0->f44);
    *(u32 *)&arg0->f48 = *(u32 *)&p->f48; /* PS1-layout: a word over f48 and the 2 bytes of pad4A after it */
}

void func_80127F14(void) {}

void func_80127F1C(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

void func_80127F3C(void *arg0) {
    VECTOR sc;
    MATRIX *m1;
    MATRIX *m2;

    /* PS1-layout: the MATRIX at 0x18 of the record, set to a word-wise identity. The two arms each hold their own matrix pointer and their own
     * RotMatrixY call (one shared call or one pointer local compiles to other registers). */
    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x34) = 0; /* PS1-layout */
    if ((u32)(((StgRec *)arg0)->f03 - 2) < 2U) {
        m1 = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        /* Matching form: the scale vector is stored z, y, x (x, y, z order swaps two stack-store offsets). */
        sc.vz = 0x600;
        sc.vy = 0x600;
        sc.vx = 0x600;
        sc.pad = 0;
        ScaleMatrix(m1, &sc);
        RotMatrixY(*(s32 *)((u8 *)arg0 + 0x48) /* PS1-layout */, m1);
    } else {
        m2 = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout */
        sc.vx = (u32)(s32)(s8)((StgRec *)arg0)->f0E << 7;
        sc.vy = 0x1000;
        sc.vz = 0x1000;
        sc.pad = 0;
        ScaleMatrix(m2, &sc);
        RotMatrixY((u32)(((StgRec *)arg0)->f0D != 0) << 0xB, m2);
    }
}

void func_8012800C(StgRec *arg0) {
    arg0->f00 |= 6;
    func_8002F9C4(&arg0->f00, NULL);
    arg0->f40 = 0x808080;
    arg0->f0E = 0x20;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

u8 *func_80031734(void);

void func_8012806C(StgRec *arg0) {
    u8 *temp_v0;
    u16 temp_v1;

    temp_v0 = func_80031734();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x37;
        temp_v0[3] = 1;
        *(s16 *)&temp_v0[0x38] = (s16)((u16)arg0->f38.x + 0x400);
        *(u16 *)&temp_v0[0x3A] = (u16)arg0->f38.y;
        temp_v1 = (u16)arg0->f38.z;
        *(u32 *)&temp_v0[0x44] = PS1_A(arg0);
        *(u16 *)&temp_v0[0x3C] = temp_v1;
        *(u32 *)&arg0->f44 = PS1_A(temp_v0); /* PS1-layout */
    }
}

u8 *func_80031734(void);
void func_801280DC(StgRec *arg0) {
    u8 *temp_v0;
    u16 temp_v1;

    temp_v0 = func_80031734();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x37;
        temp_v0[3] = 3;
        *(u16 *)&temp_v0[0x38] = (u16)arg0->f38.x;
        *(u16 *)&temp_v0[0x3A] = (u16)arg0->f38.y;
        temp_v1 = (u16)arg0->f38.z;
        *(u32 *)&temp_v0[0x44] = PS1_A(arg0);
        *(u16 *)&temp_v0[0x3C] = temp_v1;
        *(u32 *)&arg0->f44 = PS1_A(temp_v0); /* PS1-layout */
    }
}

void func_8012814C(ObjHdr *h) {
    SVECTOR sp10;
    VECTOR sp18;
    MATRIX *temp_s0;
    StgRec *arg0 = (StgRec *)h;

    switch (arg0->f08) {
    case 0:
        arg0->f00 |= 6;
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
        arg0->f40 = 0x808080;
        arg0->f08 = arg0->f08 + 1;
        /* fallthrough */
    case 1:
        temp_s0 = (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */;
        sp10.vx = 0;
        sp10.vy = 0;
        sp10.vz = 0;
        RotMatrixYXZ(&sp10, temp_s0);
        sp18.vx = 0x1000;
        sp18.vy = 0x1000;
        sp18.vz = 0x1000;
        ScaleMatrix(temp_s0, &sp18);
        return;
    }
}

extern VECTOR D_8010069C;
extern u32 D_801336B8[];

void func_801281F8(ObjHdr *obj) {
    StgRec *arg0 = (StgRec *)obj;
    VECTOR sp10;

    sp10 = D_8010069C;
    PS1_FN(StgFn, D_801336B8[arg0->f08])(arg0);
    if ((s8)arg0->f0C == -1) {
        if ((arg0->f0E & 3) == 0) {
            arg0->f0D = (u8)(arg0->f0D + (s8)arg0->f0C);
        }
        arg0->f0E = (u8)(arg0->f0E + 1);
    }
    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    arg0->f20 = 0x1000;
    arg0->f28 = 0x1000;
    arg0->f1C = 0;
    arg0->f24 = 0;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    arg0->f38.y = (s16)((u16)arg0->f38.y + (s8)arg0->f0D);
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */, &sp10);
    RotMatrixY(0x800, (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80128310);

extern u8 D_800C4C48[];
extern u32 D_801336C0[];

void func_8012838C(StgRec *arg0) {
    PS1_FN(StgFn2, D_801336C0[arg0->f09])(arg0, (s32 *)D_800C4C48);
}

void func_801283CC(StgRec *arg0, s32 *arg1) {
    s8 temp_v1;

    temp_v1 = arg0->f0F;
    if (temp_v1 == 0x66) {
        arg0->f0E = 0;
        arg0->f0C = -1;
    } else if (temp_v1 == 0x76) {
        arg0->f0C = 0;
        arg0->f0D = 0;
        arg0->state = 0;
        arg0->f09 = (u8) (arg0->f09 + 1);
    }
    arg0->f0F = (s8) ((u8) arg0->f0F + 1);
}

void func_80128420(StgRec *arg0, s32 *h) {
    s32 s = arg0->state;

    if (s != 1) {
        if (s >= 2) {
            return;
        }
        if (s != 0) {
            return;
        }
        if ((((StgRec *)h)->f09 == 0xF) && (((StgRec *)h)->f10 == 0x258)) {
            arg0->f0E = 0;
            arg0->f0C = -1;
            arg0->f0D = 0;
            arg0->state++;
        }
    } else {
        if (((StgRec *)h)->f10 == 0x268) {
            arg0->f0C = 0;
            arg0->state++;
        }
    }
}

extern u32 D_80138CC8[];

void func_801284A4(StgRec *arg0) {
    PS1_FN(StgFn, D_80138CC8[arg0->f08])(arg0);
}

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_80127AE4", D_8010069C);

void func_801284E0(StgRec *arg0) {
    StgFx *h = (StgFx *)arg0;
    s32 c;

    h->kind |= 2;
    switch (h->f3) {
    case 0:
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f23 = 0x20;
        h->f24 = 0x30;
        h->f08 = 1;
        h->f18 = 0x2E808080;
        h->f0B = 3;
        return;
    case 1:
        /* Matching form: the sign-extended f0C is read into an s32 local first, then f24 and f14 are stored (the store order is kept for the
         * match; reading it in the switch or after f14 schedules the load elsewhere). */
        c = *(s8 *)&h->f0C;
        h->f24 = 1;
        h->f14 = 0x3D48000E;
        h->f08 = 2;
        h->f09 = 1;
        h->f22 = 0x40;
        h->f23 = 0x20;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        switch (c) {
        case 0:
            h->f18 = 0x2E000080;
            h->f26 = 8;
            return;
        case 1:
            h->f18 = 0x2E008000;
            h->f26 = 0x800;
            return;
        case 2:
            h->f18 = 0x2E008080;
            h->f26 = 0x808;
            return;
        }
        break;
    case 2:
        /* Matching form: f22 is stored between f14 and f18 (the store order is kept for the match). */
        h->f14 = 0x3D48000E;
        h->f22 = 0x40;
        h->f18 = 0x2E000080;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f26 = 0x10;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        h->f24 = 0x28;
        h->f09 = h->f3;
        return;
    case 3:
        h->f14 = 0x3D48002E;
        h->f22 = 0xE0;
        h->f23 = 0x60;
        h->f08 = 4;
        h->f09 = 0xC;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        h->f18 = 0x2E808080;
        h->f26 = 0;
        {
            /* the two lookup tables are initialised from .rodata at this point of the case, after the stores above */
            u8 a[3] = {0x20, 0x20, 0x08};
            u8 b[3] = {0x08, 0x08, 0x02};

            h->f24 = a[*(s8 *)&h->f0C];
            h->f0C = b[*(s8 *)&h->f0C];
            h->kind |= 0x20;
        }
        return;
    case 4:
        h->f14 = 0x3D08000E;
        h->f22 = 0xE0;
        h->f23 = 0x20;
        h->f08 = 3;
        h->f18 = 0x2E000080;
        h->f09 = 0;
        *(u16 *)((u8 *)h + 0xA) = 0; /* PS1-layout: a halfword over f0A and f0B, kept as one paired store: separate byte stores change 19 lines and the size */
        h->f26 = 0;
        h->f24 = 0x28;
        h->kind |= 0x20;
        return;
    }
}

void func_80128770(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_801287D4);

void func_801288B8(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

void func_8012890C(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}

extern u32 D_80138CF8[];

void func_8012897C(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80138CF8[arg0->f3])(arg0);
}

extern u32 D_80138CFC[];

void func_801289B8(StgRec *arg0) {
    PS1_FN(StgFn, D_80138CFC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_801289F4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80128B28);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80128D9C);

extern u32 D_80138D18[];

void func_80128DE0(StgRec *arg0) {
    PS1_FN(StgFn, D_80138D18[arg0->f08])(arg0);
}

typedef struct {
    u8 b0, b1, b2, b3, b4, b5;
    u16 h6;
} Ent8; /* PS1-layout: an 8-byte entry of the table at record offset 0x28 */

extern u8 D_80138D08[];
extern u8 D_80138D0A[];
extern u8 D_80138D0C[];

void func_80128E1C(StgRec *arg0) {
    u8 i;
    Ent8 *tab;

    tab = (Ent8 *)((u8 *)arg0 + 0x28); /* PS1-layout */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0D = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    for (i = 0; i < 4; i++) {
        tab[i].b0 = (u8)(rand() & 0x1F);
        tab[i].b1 = (u8)(rand() & 0xF);
        tab[i].b2 = (u8)((rand() & 0x3F) + 1);
        tab[i].b3 = (u8)(D_80138D08[arg0->f03 << 3] + (rand() & 0x1F));
        tab[i].b4 = (u8)*(u16 *)(D_80138D0A + (arg0->f03 << 3));
        tab[i].h6 = (u16)(*(u16 *)(D_80138D0C + (arg0->f03 << 3)) + (rand() & 0x3F));
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80128F2C);

void func_8012928C(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_801292AC);

extern u32 D_80138D74[];

void func_801293A4(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80138D74[arg0->f3])(arg0);
}

extern u32 D_80138D88[];

void func_801293E0(StgRec *arg0) {
    PS1_FN(StgFn, D_80138D88[arg0->f08])(arg0);
}

extern u16 D_80138D24[];
extern u16 D_80138D26[];
extern u16 D_80138D28[];
extern u8 D_80138D5C[];
extern u8 D_80138D5D[];

void func_8012941C(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    StgRec *obj;

    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->f0A = 0;
    arg0->f0B = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->kind |= 2;
    arg0->f0D -= 3;
    obj = (StgRec *)func_80036294(*(s8 *)&arg0->f0C);
    arg0->f1C = obj->f38.x + D_80138D24[*(s8 *)&arg0->f0D * 3];
    arg0->f1E = obj->f38.y + D_80138D26[*(s8 *)&arg0->f0D * 3];
    arg0->f20 = obj->f38.z + D_80138D28[*(s8 *)&arg0->f0D * 3];
    arg0->f22 = D_80138D5C[arg0->f0F * 2];
    arg0->f23 = D_80138D5D[arg0->f0F * 2]; /* stored before the constants: store order kept for the match */
    arg0->f18 = 0x2E808080; /* matching form: f18 is stored before f14 (swapping them changes six lines) */
    arg0->f14 = 0x3D080029;
    arg0->f24 = 0x10;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129544);

void func_801295A0(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80138D94[];

void func_801295C0(StgRec *arg0) {
    PS1_FN(StgFn, D_80138D94[arg0->f08])(arg0);
}

void func_801295FC(StgRec *arg0) {
    arg0->f08 = 1;
    *(s16 *)&arg0->f20 = 0x188; /* PS1-layout */
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    ((s16 *)&arg0->f1C)[0] = 0; /* PS1-layout */
    ((s16 *)&arg0->f1C)[1] = -0xD4; /* PS1-layout */
    *(s16 *)&arg0->f28 = (s16)(arg0->f0D * 0xC + 0xF); /* PS1-layout */
}

void func_80129648(StgRec *arg0) {
    u16 temp_v0;

    temp_v0 = *(u16 *)&arg0->f28 - 1;
    *(u16 *)&arg0->f28 = temp_v0;
    if (((u32)temp_v0 << 0x10) == 0) {
        arg0->f08 = 2;
    }
}

void func_80129714(void *);

void func_80129670(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    s16 temp_v0;

    arg0->f1E = (s16) (-0xC8 - ((s32) (rcos(*(s16 *)&arg0->f28 * 0x10) * 0xC8) >> 0xC));
    func_80129714(arg0);
    temp_v0 = (u16) *(s16 *)&arg0->f28 + 1;
    *(s16 *)&arg0->f28 = temp_v0;
    if (temp_v0 >= 0x81) {
        arg0->f08 = 3;
    }
}

void func_801296F4(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129714);

extern u32 D_80138DA4[];

void func_80129810(StgRec *arg0) {
    PS1_FN(StgFn, D_80138DA4[arg0->f08])(arg0);
}

extern u16 D_80138D48[];
extern u16 D_80138D4A[];
extern u16 D_80138D4C[];
extern u16 D_80138D54[];
extern u8 D_80138D56[];

void func_8012984C(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    StgRec *obj;

    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->f0A = 0;
    arg0->f0B = 0;
    arg0->kind |= 2;
    arg0->f0E = D_80138D56[*(s8 *)&arg0->f0D * 4];
    arg0->f0F = 0; /* stored after f0E: store order kept for the match */
    obj = (StgRec *)func_80036294(*(s8 *)&arg0->f0C);
    arg0->f1C = obj->pos.x + D_80138D48[*(s8 *)&arg0->f0D * 3];
    arg0->f1E = obj->pos.y + D_80138D4A[*(s8 *)&arg0->f0D * 3];
    arg0->f20 = obj->pos.z + D_80138D4C[*(s8 *)&arg0->f0D * 3];
    arg0->f22 = D_80138D5C[arg0->f0F * 2];
    arg0->f23 = D_80138D5D[arg0->f0F * 2];
    arg0->f18 = 0x2E808080; /* matching form: f18 is stored before f14 (swapping them changes six lines) */
    arg0->f14 = 0x3DC00029;
    arg0->f24 = D_80138D54[*(s8 *)&arg0->f0D * 2];
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129990);

void func_80129A04(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80138DB0[];

void func_80129A24(StgRec *arg0) {
    PS1_FN(StgFn, D_80138DB0[arg0->f08])(arg0);
}

void func_80129BD8(void *);

void func_80129A60(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;

    func_80036294(*(s8 *)&arg0->f0C);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->f0A = 0;
    arg0->f0B = 0x10;
    arg0->f0E = 0;
    arg0->kind |= 2;
    arg0->f0F = rand() & 7;
    arg0->f14 = 0x3DC00029;
    arg0->f24 = 0x40;
    func_80129BD8(arg0);
}

void func_80129AE0(StgRec *h) {
    StgRec *obj;

    obj = (StgRec *)func_80036294(h->f0C);
    func_80129BD8(h);
    ((StgFx *)h)->f0F++;
    if (((StgFx *)h)->f0F >= 8) {
        ((StgFx *)h)->f0F = 0;
    }
    if (!(obj->f00 & 1)) {
        func_80031988((u8 *)h);
    }
    if (obj->f38.y != 0) {
        h->f08 = 2;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129B7C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129BD8);

extern u32 D_80138DBC[];

void func_80129D28(StgRec *arg0) {
    PS1_FN(StgFn, D_80138DBC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129D64);

void func_80129EC4(u8 *);

void func_80129DCC(StgRec *h) {
    StgRec *obj;

    obj = (StgRec *)func_80036294(h->f0C);
    func_80129EC4((u8 *)h);
    ((StgFx *)h)->f0F++;
    if (((StgFx *)h)->f0F >= 3) {
        ((StgFx *)h)->f0F = 0;
    }
    if (!(obj->f00 & 1)) {
        func_80031988((u8 *)h);
    }
    if (obj->f38.y != 0) {
        h->f08 = 2;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129E68);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_80129EC4);

extern u32 D_80138EE8[];

void func_8012A0DC(StgRec *arg0) {
    PS1_FN(StgFn, D_80138EE8[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_8012A118);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_8012A270);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_8012A374);

void func_8012A6C4(void) {}

void func_8012A6CC(void) {}

void func_8012A6D4(u8 *arg0) {
    func_80031988(arg0);
}

extern u32 D_80138F3C[];

void func_8012A6F4(StgRec *arg0) {
    PS1_FN(StgFn, D_80138F3C[arg0->f08])(arg0);
}

/* PS1-layout: one table of 6-byte entries (halfword, halfword, ...) whose columns have their own symbols D_80138F00 / D_80138F02 and D_80138F18 / D_80138F1A */
extern u16 D_80138F00[];
extern u16 D_80138F02[];
extern u8 D_80138F04[];
extern u16 D_80138F18[];
extern u16 D_80138F1A[];
extern u8 D_80138F1C[];

void func_8012A730(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;

    arg0->f24 = 0x20;
    *(s8 *)&arg0->f0C = -0x80; /* signed store: the constant is -0x80, not 0x80 (f0C is declared u8) */
    arg0->f14 = 0x3D48002C; /* f14 before f18 only to get the original register and store order */
    arg0->f18 = 0x2EC06060;
    arg0->f0D = 0;
    arg0->kind |= 0x22;
    if (arg0->f3 != 0) {
        arg0->f0E = D_80138F1C[0];
        arg0->f22 = D_80138F18[(s8)arg0->f0D * 3];
        arg0->f23 = D_80138F1A[(s8)arg0->f0D * 3];
    } else {
        arg0->f0E = D_80138F04[0];
        arg0->f22 = D_80138F00[(s8)arg0->f0D * 3];
        arg0->f23 = D_80138F02[(s8)arg0->f0D * 3];
    }
    arg0->f08 = 1;
    arg0->f0B = 0;
}

void func_8012A824(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    u32 n;
    u8 i; /* narrow copy of f0D kept for the match: the asm sign-extends the stepped index (a wider i changes 12 lines); the timer test below is shifted for the same reason */

    n = arg0->f0E - 1;
    arg0->f0E = n;
    if (((u32)n << 0x18) == 0) {
        if (arg0->f3 != 0) { /* the index step is written in each arm (as the asm has it) */
            arg0->f24 += 8;
            i = arg0->f0D + 1;
            arg0->f0D = i;
            arg0->f0E = D_80138F1C[(s8)i * 6];
            arg0->f22 = D_80138F18[(s8)arg0->f0D * 3];
            arg0->f23 = D_80138F1A[(s8)arg0->f0D * 3];
        } else {
            i = arg0->f0D + 1;
            arg0->f0D = i;
            arg0->f0E = D_80138F04[(s8)i * 6];
            arg0->f22 = D_80138F00[(s8)arg0->f0D * 3];
            arg0->f23 = D_80138F02[(s8)arg0->f0D * 3];
        }
    }
    if (arg0->f0E == 0x80) {
        arg0->f08 = 2;
    }
}

void func_8012A964(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_8012A984);

void func_8012ABE0(StgFx *arg0) {
    switch (arg0->f08) {
    case 0:
        arg0->kind |= 2;
        arg0->f08++;
        /* fallthrough */
    case 1:
        if (PS1_P(StgFx, arg0->f2C)->f18 != 0) {
            arg0->f1C -= 2;
        }
        arg0->f0D--;
        if (*(s8 *)&arg0->f0D == 0 || arg0->f08 == 2) {
            arg0->f0D = 0;
            arg0->f08++;
        }
        /* d * 0x10101 written as shifts and adds: the plain multiply schedules differently (kept for the match) */
        arg0->f18 = (s32)(*(s8 *)&arg0->f0D + ((u32)(s32)*(s8 *)&arg0->f0D << 8) + ((u32)(s32)*(s8 *)&arg0->f0D << 16) + 0x2E000000);
        arg0->f24 += arg0->f0F;
        arg0->f1E += arg0->f28;
        return;
    case 2:
        func_80031988((u8 *)arg0);
        return;
    }
}

void func_8012AD08(StgFx *arg0) {
    StgFx *fx;
    s32 i;
    s32 temp;
    s32 r0;
    s32 d;

    arg0->f0B++;
    if (arg0->f0B == 8) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 0x21;
            fx->f3 = 1;
            fx->f06 = arg0->f06;
            fx->f0C = 0;
            r0 = rand() & 7;
            /* d and r0 are separate locals: folding the -0x40 into the sum (r0 * 2 + 0x40 - f0D) schedules differently (kept for the match) */
            d = arg0->f0D - 0x40;
            fx->f0D = r0 * 2 - d;
            fx->f1C = arg0->f1C + (rand() & 0xF);
            fx->f1E = arg0->f1E;
            temp = rand() & 0xF;
            /* the rand result is held in a local and f14 is stored after f20: the original's order (kept for the match) */
            fx->f20 = arg0->f20 + temp;
            fx->f14 = 0x3D48004E;
            fx->f22 = ((rand() & 3) << 5) + 0x20;
            fx->f23 = 0;
            fx->f24 = (s8)arg0->f0E;
            fx->f0F = arg0->f0F;
            /* f28 is copied before f2C: with the other order the f2C store moves up beside the f0F copy (kept for the match) */
            fx->f28 = arg0->f28;
            fx->f2C = PS1_A(arg0);
            for (i = 0; i < (s32)arg0->f26; i++) {
                func_8012ABE0(fx);
            }
            arg0->f26 = 0;
            arg0->f0B = rand() & 3;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80127AE4", func_8012AE60);

void func_8012AE60();

void func_8012B284(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 temp_v1;

    temp_v1 = arg0->f03;
    switch (temp_v1) {                              /* irregular */
    case 0:
        if (arg0->f08 != 2) {
            func_8012AD08((StgFx *)h);
            return;
        }
        func_80031988((u8 *)arg0);
        return;
    case 1:
        func_8012ABE0((StgFx *)h);
        return;
    case 2:
        func_8012AE60();
        return;
    }
}

StgFx *func_8012B320(u16 *arg0, s8 arg1, s8 arg2, s16 arg3, s32 arg4, u8 arg5, u8 arg6) {
    StgFx *fx;
    s32 i;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x21;
        fx->f3 = 0;
        fx->f18 = arg6;
        fx->f0C = 0;
        fx->f0D = 0;
        fx->f0E = arg1;
        fx->f0F = arg2;
        fx->f1C = arg0[0];
        fx->f1E = arg0[1];
        fx->f20 = arg0[2];
        fx->f26 = arg3;
        if (arg5 != 0) {
            fx->f06 = fx->f06 | 0x20;
        } else {
            fx->f06 = fx->f06 & 0xDF;
        }
        fx->f28 = arg4;
        for (i = 0; i < arg3; i++) {
            func_8012AD08(fx);
        }
    }
    return fx;
}

StgFx *func_8012B440(s16 arg0, s16 arg1, s8 arg2, s16 arg3, s32 arg4, s32 arg5) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 1;
        fx->f2 = 0x21;
        fx->f3 = 2;
        fx->f0C = arg2;
        fx->f1C = arg0;
        fx->f1E = arg1;
        fx->f26 = 0;
        fx->f28 = arg3;
        fx->f2C = (s16)arg4;
        fx->f30 = (s16)arg5;
    }
    return fx;
}

extern u32 D_801396BC[];

void func_8012B4FC(StgRec *arg0) {
    PS1_FN(StgFn, D_801396BC[arg0->f08])(arg0);
}

s32 func_8012B830(StgAnim *a);
extern u32 D_801395AC[];
extern u8 D_800AD168[];

void func_8012B538(StgRec *arg0) {
    u32 temp_v0;
    u8 temp_v1;
    u8 temp_a0;
    u8 temp_v0_b;

    temp_v0 = D_801395AC[arg0->f03];
    arg0->f20 = temp_v0;
    arg0->f1C = temp_v0;
    temp_v1 = PS1_P(u8, arg0->f20)[2];
    arg0->f0D = 0;
    arg0->f0C = temp_v1;
    temp_a0 = PS1_P(u8, *(u32 *)&arg0->f1C)[1];
    temp_v0_b = PS1_P(u8, *(u32 *)&arg0->f1C)[0];
    *(u32 *)&arg0->pos.z = PS1_A(D_800AD168) + (((u32)temp_v0_b + ((u32)temp_a0 << 8)) * 2); /* PS1-layout */
    if (func_8012B830((StgAnim *)arg0) != 0) {
        func_800319F4((u8 *)arg0);
    }
    arg0->f08 = 1;
}

void func_8012B63C(StgRec *);
void func_8012B5D4(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0C < (s8)arg0->f0D) {
        if (func_8012B830((StgAnim *)arg0)) {
            func_800319F4((u8 *)arg0);
        }
    }
    func_8012B63C(arg0);
}

extern u16 D_80139618[];
extern u16 D_8013961A[];
extern u16 D_8013961C[];

void func_8012B63C(StgRec *arg0) {
    s32 sp10[6]; /* unused: the original frame is 0x18 larger (kept for the match) */
    s32 i;
    s32 idx;
    s32 start;
    s32 count;
    s32 t;
    s32 d;
    s32 a; /* s32 rather than u16: the (a & 0x3E0) >> 5 is an sra in the original, a u16 makes it an srl (kept for the match) */
    s32 b;
    s32 ra;
    s32 ga;
    s32 ba;
    s32 r;
    s32 g;
    s32 bl;
    s32 gs;
    s32 bs;

    start = D_80139618[arg0->f03 * 3];
    count = D_8013961A[arg0->f03 * 3];
    if (D_8013961C[arg0->f03 * 3] != 0) {
        if (count != 0) {
            i = 0; /* set inside the test: before it the move lands in the first branch's delay slot (kept for the match) */
            do {
                t = arg0->f0D;
                a = PS1_P(u16, *(u32 *)&arg0->pos.x)[i]; /* PS1-layout */
                b = PS1_P(u16, *(u32 *)&arg0->pos.z)[i]; /* PS1-layout */
                ra = a & 0x1F;
                d = arg0->f0C;
                ga = (a & 0x3E0) >> 5;
                ba = (a & 0x7C00) >> 10;
                r = ra + ((((b & 0x1F) - ra) * t) / d);
                g = ga + ((((b & 0x3E0) >> 5) - ga) * t) / d;
                bl = ba + ((((b & 0x7C00) >> 10) - ba) * t) / d;
                /* the shifted channels are held in locals: inline u32 shifts turn ~0x7FFF into an ori (kept for the match) */
                gs = (u32)g << 5;
                bs = (u32)bl << 10;
                idx = start + i;
                i++;
                *(u16 *)((idx * 2) + D_800AD168) = r | (gs | ~0x7FFF) | bs;
            } while (i < count);
        }
    } else {
        if (arg0->f0D == 0) {
            func_800176DC(PS1_P(u8, *(u32 *)&arg0->pos.x), D_800AD168 + start * 2, count / 16); /* PS1-layout */
        }
    }
}

s32 func_8012B830(StgAnim *a) {
    StgAnimCmd *c;
    c = PS1_P(StgAnimCmd, a->f20);
    a->f14 = a->f18;
    if (c->ctl < 0) {
        if (c->ctl == -1) {
            if (a->fC == a->fD) {
                return -1;
            }
        } else {
            a->f20 = a->f1C + (c->ctl & 0x7F) * 4;
        }
    } else {
        a->f20 = a->f20 + 4;
    }
    c = PS1_P(StgAnimCmd, a->f20);
    a->fC = c->dur;
    a->fD = 0;
    a->f18 = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

extern u32 D_801396C4[];

void func_8012B8E4(StgRec *arg0) {
    PS1_FN(StgFn, D_801396C4[arg0->f08])(arg0);
}

extern u32 D_801396CC[];

void func_8012B920(StgFx *arg0) {
    PS1_FN(StgFxFn, D_801396CC[arg0->f3])(arg0);
}

void func_8012B95C(u8 *arg0) {
    func_800319F4(arg0);
}
