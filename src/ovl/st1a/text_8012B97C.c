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
#include "ovl/stganim.h"
#include "gte.h"
extern s16 D_800B51C4[4]; /* Player_work + 0x14: the position halfwords and the pad halfword; the callers copy all eight bytes (PS1-layout) */
extern u8 D_80130610[];
s32 func_8003648C(void *, void *);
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
void func_8010D448(u8 *arg0);
extern u32 D_80131E44[];
void func_8010D7AC(StgRec *arg0);
extern u32 D_80131E80[];
void func_8010E100(StgRec *arg0);
void func_8010E470(StgRec *);
void func_8010E4F0(StgRec *);
void func_8010E430(StgRec *arg0);
void func_8010E5D8(void);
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
void func_80112494(StgRec *arg0);
void func_80111F80(void *, void *);
extern u32 D_801321F8[];
typedef void StgFnRecArg(StgRec *, void *);
void func_8011259C(ObjHdr *h);
void func_801130A8(void *, StgRec *, s32);
void func_8011277C(StgRec *arg0, s32 arg1, StgRec *arg2);
extern u32 D_80132208[];
void func_80112818(StgRec *arg0);
void func_801130A0(void);
extern u32 D_8013231C[];
void func_801130A8(void *arg0, StgRec *arg1, s32 arg2);
extern u32 D_80132370[];
extern u8 D_800C4C48;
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
void func_80120E50(u8 *arg0);
extern u32 D_801330DC[];
void func_80120FEC(StgRec *arg0);
void func_80121164(StgRec *);
void func_80121418(StgRec *);
extern s32 D_801330D0;
void func_80121028(StgRec *arg0);
extern u32 D_8013310C[];
void func_8012192C(StgRec *arg0);
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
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
void func_80127EA4(StgFx *h);
void func_80127EE8(StgFx *h);
void func_80127F00(StgFx *h);
void func_80127F14(void);
void func_80127F1C(StgRec *h);
u8 *func_80031734(void);
void func_8012806C(StgRec *arg0);
void func_801280DC(StgRec *arg0);
void func_8012814C(ObjHdr *h);
extern VECTOR D_8010069C;
extern u32 D_801336B8[];
void func_801281F8(ObjHdr *obj);
extern u32 D_801336C0[];
void func_8012838C(StgRec *arg0);
void func_801283CC(StgRec *arg0, s32 *arg1);
extern u32 D_80138CC8[];
void func_801284A4(StgRec *arg0);
void func_801288B8(StgFx *arg0);
extern u32 D_80138CF8[];
void func_8012897C(StgFx *arg0);
extern u32 D_80138CFC[];
void func_801289B8(StgRec *arg0);
extern u32 D_80138D18[];
void func_80128DE0(StgRec *arg0);
typedef struct {
    u8 b0, b1, b2, b3, b4, b5;
    u16 h6;
} Ent8; /* PS1-layout: an 8-byte entry of the table at record offset 0x28 */
extern u8 D_80138D08[];
extern u8 D_80138D0A[];
extern u8 D_80138D0C[];
void func_80128E1C(StgRec *arg0);
void func_8012928C(u8 *arg0);
extern u32 D_80138D74[];
void func_801293A4(StgFx *arg0);
extern u32 D_80138D88[];
void func_801293E0(StgRec *arg0);
void func_801295A0(u8 *arg0);
extern u32 D_80138D94[];
void func_801295C0(StgRec *arg0);
void func_801295FC(StgRec *arg0);
void func_80129648(StgRec *arg0);
void func_80129714(void *);
void func_80129670(StgRec *h);
void func_801296F4(u8 *arg0);
extern u32 D_80138DA4[];
void func_80129810(StgRec *arg0);
void func_80129A04(u8 *arg0);
extern u32 D_80138DB0[];
void func_80129A24(StgRec *arg0);
extern u32 D_80138DBC[];
void func_80129D28(StgRec *arg0);
extern u32 D_80138EE8[];
void func_8012A0DC(StgRec *arg0);
void func_8012A6C4(void);
void func_8012A6CC(void);
void func_8012A6D4(u8 *arg0);
extern u32 D_80138F3C[];
void func_8012A6F4(StgRec *arg0);
void func_8012A964(u8 *arg0);
void func_8012ABE0();
void func_8012AD08();
void func_8012AE60();
void func_8012B284(ObjHdr *h);
extern u32 D_801396BC[];
void func_8012B4FC(StgRec *arg0);
s32 func_8012B830(StgAnim *a);
extern u32 D_801395AC[];
extern u8 D_800AD168[];
void func_8012B538(StgRec *arg0);
void func_8012B63C(StgRec *);
void func_8012B5D4(StgRec *arg0);
extern u32 D_801396C4[];
void func_8012B8E4(StgRec *arg0);
extern u32 D_801396CC[];
void func_8012B920(StgFx *arg0);
void func_8012B95C(u8 *arg0);
extern u16 D_800C1C8A[];
s32 func_8012C228(StgRec *arg0);

void func_8012B97C(StgFx *arg0) {
    switch (((StgRec *)arg0)->f09) {
    case 0:
        if (func_8001DA58(0x56) != 0) {
            ((StgRec *)arg0)->f08 = 1;
        } else {
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 1:
        if (D_800C1C8A[0] & 0x40) {
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 1);
            D_800C1C8A[0] &= 0xFFBF;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x56) != 0) {
                func_8001A008(0x208, 0, 0);
                ((StgRec *)arg0)->state = 0;
                ((StgRec *)arg0)->f1C = 0;
                ((StgRec *)arg0)->f09 += 1;
            } else {
                D_800B526D[0] &= 0xBF;
                ((StgRec *)arg0)->f09 = 1;
            }
        }
        return;
    case 4:
        if (func_8012C228((StgRec *)arg0) != 0) {
            func_8001A008(0x209, 0, 0);
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            D_800C1C8C[0] = 1;
            func_80053A08(0, 0x1D);
            ((StgRec *)arg0)->f09 += 1;
        }
        return;
    case 6:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 1;
        }
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012BB54);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012BBEC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012BD4C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012BEC4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012C03C);

void func_8012C1B4(StgFx *arg0) {
    arg0->f08 = 1;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_8012B97C", func_8012C1C0);

void func_800398F8();
extern u8 D_800A395F;

s32 func_8012C228(StgRec *arg0) {
    s32 var_s1;
    u8 temp_v1;

    temp_v1 = arg0->state;
    var_s1 = 0;
    switch (temp_v1) {
    case 0:
        func_800398F8(4, 0x200, 0x400, D_800B51C4);
        arg0->state = (u8)(arg0->state + 1);
        break;
    case 1:
        if (D_800A395F == 0) {
            if ((u32)arg0->f1C >= 0x5AU) {
                var_s1 = 1;
            } else {
                arg0->state = 0;
            }
        }
        break;
    }
    arg0->f1C = arg0->f1C + 1;
    return var_s1;
}

u8 *func_800317AC(s32 arg0);
void func_8012C2EC(ObjHdr *arg0) {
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

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006E4);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006E8);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006EC);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006F0);

INCLUDE_RODATA("asm/us/ovl/st1a/nonmatchings/text_8012B97C", D_801006F4);
