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
#include "gte.h"
#include "stgqueue.h"
#include "ovl/stgspawnpass.h"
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
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80124060);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80124158);

/* A 0x18-byte entry of the stage's spawn list (PS1-layout); the list ends at a first byte of -1. */
typedef struct {
    s8 id;       /* 0x00: becomes the object's byte 0 */
    u8 cls;      /* 0x01: the object class: 0x20, 0x40, 0x60 or 0xE0 (any other: the entry is skipped) */
    u8 b2, b3;   /* 0x02, 0x03: the object's bytes 2 and 3 */
    u8 b4, b5;   /* 0x04, 0x05: its bytes 4 and 5 (classes 0x20 and 0x40 only) */
    u8 pad6;
    u8 b7;       /* 0x07: the object's halfwords +0x56 and +0x5E get it << 4 (classes 0x20, 0x40, 0x60) */
    u32 w8;      /* 0x08: the object's word +0xC */
    s16 x, y, z; /* 0x0C, 0x0E, 0x10: the position */
    u16 pad12;
    u32 flag;    /* 0x14: a scene flag number: when set, the entry is skipped */
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 0x18);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
/* The header of a stage's spawn list (PS1-layout): the list at +8. */
typedef struct {
    u16 h0, h2;
    u32 pad4;
    u32 list; /* 0x08: the PS1 address of the StgSpawnEnt list */
} StgSpawnHdr;
PS1_LAYOUT(StgSpawnHdr, 12);
#define SPAWN_B0(o)         \
    (o)[0] = e->id;         \
    PS1_ORDER();            \
    (o)[2] = e->b2;         \
    PS1_ORDER();            \
    (o)[3] = e->b3;         \
    PS1_ORDER()
#define SPAWN_B45(o)        \
    (o)[4] = e->b4;         \
    PS1_ORDER();            \
    (o)[5] = e->b5;         \
    PS1_ORDER()
#define SPAWN_COMMON(o)                                  \
    OW(o, 0xC) = e->w8;                                  \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->x << 16);                     \
    OW(o, 0x34) = t;                                     \
    OW(o, 0x1C) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->y << 16);                     \
    OW(o, 0x38) = t;                                     \
    OW(o, 0x20) = t;                                     \
    PS1_ORDER();                                         \
    t = (s32)((u32)(s32)e->z << 16);                     \
    OW(o, 0x3C) = t;                                     \
    OW(o, 0x24) = t;                                     \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x2C) = *(P8 *)((u8 *)e + 0xC);        \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x14) = *(P8 *)((o) + 0x2C);           \
    OH(o, 0x5C) = 0;                                     \
    OH(o, 0x54) = 0;                                     \
    PS1_ORDER();                                         \
    t = e->b7;                                           \
    code = (o)[1];                                       \
    PS1_ORDER();                                         \
    OH(o, 0x60) = 0;                                     \
    OH(o, 0x58) = 0;                                     \
    OH(o, 0x5E) = t << 4;                                \
    OH(o, 0x56) = t << 4;                                \
    PS1_ORDER()
#define SPAWN_RECORD()      \
    pair[1] = code;         \
    pair[0] = i;            \
    pair += 2
#define OW(o, off) (*(u32 *)((o) + (off)))
#define OH(o, off) (*(u16 *)((o) + (off)))
extern u8 D_8013975C[];
u8 *func_80031418(void);
u8 *func_80031734(void);
void func_80124618(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18));
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_8013975C;
    u8 *w = (u8 *)arg0 + 0x14;

    if (e->id != -1) {
        do {
            if (func_8001DA58(e->flag) == 0) {
                switch (e->cls) {
                case 0x20: {
                    u8 *o = func_80031418();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x40: {
                    u8 *o = func_80031498();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x60: {
                    u8 *o = func_80031518();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0xE0: {
                    u8 *o = func_80031734();
                    if (o != 0) {
                        u8 code;
                        u16 h;

                        SPAWN_B0(o);
                        OW(o, 0xC) = e->w8;
                        PS1_ORDER();
                        *(P8 *)(o + 0x38) = *(P8 *)((u8 *)e + 0xC);
                        PS1_ORDER();
                        h = e->x;
                        code = o[1];
                        OH(o, 0x1C) = h;
                        PS1_ORDER();
                        OH(o, 0x1E) = e->y;
                        PS1_ORDER();
                        OH(o, 0x20) = e->z;
                        PS1_ORDER();
                        SPAWN_RECORD();
                    }
                    break;
                }
                }
            }
            PS1_ORDER();
            e++;
            i++;
        } while (e->id != -1);
    }
    *(s8 *)pair = -1;
    pair[1] = 0xFF;
    PS1_ORDER();
    w[8] = hdr->h2;
    PS1_ORDER();
    w[9] = hdr->h0;
    arg0->f08 = 1;
}

void func_80125438(StgRec *, s16 *);
extern u32 D_80133234[];

void func_80124AB4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    void *temp_s1;

    temp_s1 = &arg0->f48;
    PS1_FN(StgFnArgs, D_80133234[arg0->f08])(arg0, D_800C4C48, temp_s1);
    func_80125438(arg0, temp_s1);
}

extern u16 D_80133264[];

void func_80124B18(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 3);
    arg0->f40 = 0x808080;
    ((u16 *)arg2)[0] = 0;
    ((u16 *)arg2)[1] = 0x1000;
    ((u16 *)arg2)[2] = 0;
    ((u16 *)arg2)[3] = D_80133264[arg0->f03];
    arg0->f09 = 0;
    arg0->f08 = arg0->f08 + 1;
}

extern u32 D_8013323C[];

void func_80124BA8(StgRec *h, void *arg1, void *arg2) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_8013323C[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80124BE4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80124CBC);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80124D94);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80124E50);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80124F4C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125048);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125144);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125240);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_8012533C);

void func_80125438(StgRec *arg0, s16 *arg1) {
    VECTOR sp10;
    MATRIX *temp_s0;

    *(s32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    arg0->f1C = 0;
    arg0->f20 = 0x1000;
    arg0->f24 = 0;
    arg0->f28 = 0x1000;
    arg0->f2C = 0;
    arg0->f30 = 0;
    arg0->f34 = 0;
    if (arg0->f03 == 2) {
        sp10.vz = 0x11A0;
        sp10.vy = 0x11A0;
        sp10.vx = 0x11A0;
    } else {
        sp10.vz = 0x1000;
        sp10.vx = 0x1000;
        sp10.vy = arg1[1];
    }
    sp10.pad = 0;
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x18) /* PS1-layout */;
    ScaleMatrix(temp_s0, &sp10);
    RotMatrixY(arg1[2], temp_s0);
    RotMatrixZ(arg1[3], temp_s0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_801254E8);

void func_801255CC(StgRec *arg0) {
    u8 *temp_v0;

    temp_v0 = func_80031618();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x1C;
        temp_v0[3] = 0;
        temp_v0[0xC] = ((u8 *)arg0)[1];
        temp_v0[0xD] = arg0->f03;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125628);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125840);

void func_80125B34(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125B50);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125BC4);

void func_8001DCD0(u32 arg0);
void func_80125C88(StgRec *r) {
    if (func_8001DA58(0x7B0U) != 0) {
        if (func_8001DA58(0x7B1U) == 0) {
            u8 n;
            s32 rot;

            r->f0B = 0x10;
            *(s32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
            r->f20 = 0x1000;
            r->f28 = 0x1000;
            n = (u8)(r->f08 + 1);
            rot = r->f0C;
            r->f1C = 0;
            r->f24 = 0;
            *(s16 *)((u8 *)r + 0x18) /* PS1-layout */ = 0;
            r->f08 = n;
            RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
            r->f00 = (u8)(r->f00 | 2);
            func_8001DA8C(0x7B2U);
            func_8001A050(0x106, &r->f38);
        }
    } else if (*(s32 *)((u8 *)r + 0x44) /* PS1-layout */ != func_80048C60(D_800B51C4)) {
        u8 n;
        s32 rot;

        r->f0B = 0x10;
        *(s32 *)((u8 *)r + 0x18) /* PS1-layout */ = 0x1000;
        r->f20 = 0x1000;
        r->f28 = 0x1000;
        n = (u8)(r->f08 + 1);
        rot = r->f0C;
        r->f1C = 0;
        r->f24 = 0;
        *(s16 *)((u8 *)r + 0x18) /* PS1-layout */ = 0;
        r->f08 = n;
        RotMatrixY((s32)((u32)rot << 10), (MATRIX *)((u8 *)r + 0x18) /* PS1-layout */);
        r->f00 = (u8)(r->f00 | 2);
        func_8001DA8C(0x7B2U);
        func_8001A050(0x106, &r->f38);
        func_8001DCD0(0x7B1U);
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125DB4);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125E54);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80125E80);

void func_8012642C(void *, void *);
extern u32 D_801335C0[];

void func_80126224(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    void *temp_s1;

    temp_s1 = &arg0->f48;
    PS1_FN(StgFnArgs, D_801335C0[arg0->f08])(arg0, D_800C4C48, temp_s1);
    func_8012642C(arg0, temp_s1);
}

void func_80126288(StgRec *arg0, void *arg1, void *arg2) {
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f40 = 0x808080;
    if (arg0->f03 == 0) {
        arg0->f38.y = 0x100;
    }
    arg0->f09 = 0;
    arg0->f08 = (u8) (arg0->f08 + 1);
}

extern u32 D_801335C8[];

void func_801262EC(StgRec *h, void *arg1, void *arg2) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335C8[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80126328);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_801263A8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_8012642C);

void func_801273A0(StgRec *);
void func_8012751C(StgRec *);
extern u32 D_801335D0[];

void func_801264AC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_801335D0[arg0->f08])(arg0);
    func_801273A0(arg0);
    if ((s8)arg0->f0F != 0) {
        func_8012751C(arg0);
    }
}

extern u32 D_801335DC[];

void func_80126514(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335DC[arg0->f3])(arg0);
}

s32 func_80048C60(s16 *arg0);
extern u8 D_8013361C[];
void func_8012742C(StgRec *arg0);
void func_8012748C(StgRec *);

void func_80126550(StgFx *h) {
    *(u32 *)&((StgRec *)h)->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    if (func_8001DA58(0x5AU) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_8013361C), 0x10060200);
        func_8003AC9C(func_80048C60((s16 *)(D_8013361C + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

extern u8 D_80133624[];

void func_801265F4(StgFx *h) {
    *(u32 *)&((StgRec *)h)->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    if (func_8001DA58(0x5BU) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_80133624), 0x10060200);
        func_8003AC9C(func_80048C60((s16 *)(D_80133624 + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

extern u8 D_8013362C[];

void func_80126698(StgFx *h) {
    *(u32 *)&((StgRec *)h)->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    if (func_8001DA58(0x5CU) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_8013362C), 0x10060200);
        func_8003AC9C(func_80048C60((s16 *)(D_8013362C + 0x28)), 0x10060300);
        ((StgRec *)h)->f08 = 2;
        return;
    }
    func_8012742C((StgRec *)h);
    ((StgRec *)h)->f0C = 0;
    ((StgRec *)h)->f0D = 0;
    ((StgRec *)h)->f0F = 1;
    func_8012748C((StgRec *)h);
}

void func_8012748C(StgRec *);

void func_8012673C(StgRec *arg0) {
    *(u32 *)&arg0->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    func_8012742C(arg0);
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f0F = 1;
    func_8012748C(arg0);
}

extern u8 D_8013363C[];

void func_80126780(StgFx *arg0) {
    *(u32 *)&((StgRec *)arg0)->f44 = 0; /* PS1-layout */
    if (func_8001DA58(0x56U) != 0) {
        func_8003AC9C(func_80048C60((s16 *)D_8013363C), 0x10060100);
        func_8003AC9C(func_80048C60((s16 *)(D_8013363C + 0x28)), 0x10060102);
        ((StgRec *)arg0)->f08 = 2;
        return;
    }
    ((StgRec *)arg0)->f02 = 0x2F;
    func_8012742C((StgRec *)arg0);
    ((StgRec *)arg0)->f02 = 0x36;
    ((StgRec *)arg0)->f0C = 0;
    ((StgRec *)arg0)->f0D = 0;
    ((StgRec *)arg0)->f0F = 1;
    func_8012748C((StgRec *)arg0);
}

void func_80126830(StgFx *arg0) {
    if (PS1_P(StgRec, *(u32 *)&((StgRec *)arg0)->f44)->f03 == 4) {
        ((StgRec *)arg0)->f02 = 0x2F;
    }
    func_8012742C((StgRec *)arg0);
    ((StgRec *)arg0)->f02 = 0x36;
    ((StgRec *)arg0)->f0C = 1;
    ((StgRec *)arg0)->f0D = 1;
    ((StgRec *)arg0)->f0F = 0;
}

void func_80126890(StgFx *arg0) {
    StgRec *r = (StgRec *)arg0;

    *(u32 *)&r->f44 = 0; /* PS1-layout */
    func_8012742C(r);
    r->f0C = 2;
    r->f0F = 0;
    r->f0D = r->f03 != 6;
}

extern u32 D_801335FC[];

void func_801268D8(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_801335FC[arg0->f3])(arg0);
}

void func_8001A008(s16 arg0, s32 arg1, s32 arg2);
extern u8 D_800B526D[];
extern s32 D_800C1C84[];

void func_80126914(StgFx *arg0) {
    s32 temp_v1;
    s8 temp_v0;
    u8 temp_a0;

    temp_a0 = ((StgRec *)arg0)->f09;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if (D_800C1C84[0] & 1) {
            ((StgRec *)arg0)->f09 = (u8)(temp_a0 + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0xB);
            D_800C1C84[0] &= ~1;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x5AU) != 0) {
                ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_8013361C), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_8013361C + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

void func_80126AF0(StgFx *arg0) {
    s32 temp_v1;
    s8 temp_v0;
    u8 temp_a0;

    temp_a0 = ((StgRec *)arg0)->f09;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if (D_800C1C84[0] & 2) {
            ((StgRec *)arg0)->f09 = (u8)(temp_a0 + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0xF);
            D_800C1C84[0] &= ~2;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x5BU) != 0) {
                ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_80133624), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_80133624 + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

void func_80126CCC(StgFx *arg0) {
    s32 temp_v1;
    s8 temp_v0;
    u8 temp_a0;

    temp_a0 = ((StgRec *)arg0)->f09;
    temp_v1 = temp_a0 & 0xFF;
    switch (temp_v1) {
    case 0:
        if (D_800C1C84[0] & 4) {
            ((StgRec *)arg0)->f09 = (u8)(temp_a0 + 1);
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x11);
            D_800C1C84[0] &= ~4;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (func_8001DA58(0x5CU) != 0) {
                ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
                return;
            }
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_8013362C), 0x10060200);
            func_8003AC9C(func_80048C60((s16 *)(D_8013362C + 0x28)), 0x10060300);
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_80126EA8);

void func_8001A008(s16 arg0, s32 arg1, s32 arg2);
extern u8 D_800B526D[];
extern s32 D_800C1C84[];
extern u16 D_800C1C8C[];

void func_801270D4(StgFx *arg0) {
    s8 temp_v0;
    u8 temp_v1;

    temp_v1 = ((StgRec *)arg0)->f09;
    switch (temp_v1) {
    case 0:
        if (D_800C1C8C[0] == 1) {
            D_800C1C8C[0] = 0;
            ((StgRec *)arg0)->f09 = 3U;
            return;
        }
        if (D_800C1C84[0] & 0x10) {
            ((StgRec *)arg0)->f09 = 1U;
            return;
        }
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x13);
            D_800C1C84[0] &= ~0x10;
            D_800B526D[0] |= 0x40;
            ((StgRec *)arg0)->f09 = (u8)(((StgRec *)arg0)->f09 + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            D_800B526D[0] &= 0xBF;
            ((StgRec *)arg0)->f09 = 0U;
            return;
        }
        break;
    case 3:
        if ((s8)((StgRec *)arg0)->f0E == 0x20) {
            func_8001A008(0x105, 0, 0);
        }
        temp_v0 = (u8)((StgRec *)arg0)->f0E - 1;
        ((StgRec *)arg0)->f0E = temp_v0;
        if (((u32)temp_v0 << 0x18) == 0) {
            func_8001A008(0x185, 0, 0);
            func_8003AC9C(func_80048C60((s16 *)D_8013363C), 0x10060100);
            func_8003AC9C(func_80048C60((s16 *)(D_8013363C + 0x28)), 0x10060102);
            ((StgRec *)arg0)->f08 = 2;
        }
        break;
    }
}

void func_801272A4(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;

    u8 var_v0;
    StgRec *temp_v1;

    temp_v1 = PS1_P(StgRec, *(u32 *)&arg0->f44); /* PS1-layout */
    arg0->f08 = temp_v1->f08;
    arg0->f0E = temp_v1->f0E;
    arg0->f40 = temp_v1->f40;
    if ((s8)arg0->f0E == 0) {
        var_v0 = arg0->f00 & 0xFD;
    } else {
        var_v0 = arg0->f00 | 2;
    }
    arg0->f00 = var_v0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_801272F8);

void func_80127380(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_801273A0);

void func_8012742C(StgRec *arg0) {
    arg0->f00 |= 6;
    func_8002F9C4(&arg0->f00, NULL);
    arg0->f40 = 0x808080;
    arg0->f0E = 0x20;
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_8012748C);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_8012751C);

void func_80127F3C(void *);
extern u32 D_8013366C[];

void func_801277C4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8013366C[arg0->f08])(arg0);
    func_80127F3C(arg0);
}

extern u32 D_80133678[];

void func_80127814(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80133678[arg0->f3])(arg0);
}

void func_8012800C(StgRec *);
void func_8012806C(StgRec *);

void func_80127850(StgRec *arg0) {
    *(u32 *)&arg0->f44 = 0; /* PS1-layout: a word over f44 and f46, one store */
    func_8012800C(arg0);
    arg0->f0C = 0;
    arg0->f0D = 0;
    func_8012806C(arg0);
}

void func_8012788C(StgRec *arg0) {
    func_8012800C(arg0);
    arg0->f0C = 1;
    arg0->f0D = 1;
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80124060", func_801278C0);

void func_801279E8(StgRec *arg0) {
    arg0->f02 = 0x16;
    arg0->f03 = 1;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, &arg0->f03);
    arg0->f02 = 0x37;
    arg0->f03 = 3;
    arg0->f40 = 0x2C808080;
    *(u32 *)&arg0->f48 = 0; /* PS1-layout: a word over f48 and the 2 bytes of pad4A after it */
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
}

void func_80127A68(StgRec *arg0) {
    func_8012800C(arg0);
    arg0->f0C = 2;
    arg0->f0D = (s8) (arg0->f03 != 4);
}

extern u32 D_80133690[];

void func_80127AA8(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    PS1_FN(StgFxFn, D_80133690[arg0->f3])(arg0);
}
