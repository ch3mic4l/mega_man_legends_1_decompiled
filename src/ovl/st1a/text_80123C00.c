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
s32 func_80030374(s16 *, s16 *);

/* The sub-record at 0xBC of the record: flags, a counter, and the address of the parent record (PS1-layout, 0x38 bytes). */
typedef struct {
    u16 f0;         /* 0x00, flags */
    u8 pad2[0x2];
    u16 f4;         /* 0x04, counter */
    u8 pad6[0x2E];
    u32 f34;        /* 0x34, address of the parent StgRec (PS1_P) */
} StgSubBC;
PS1_LAYOUT(StgSubBC, 0x38);

void func_80123C00(StgRec *arg0) {
    StgSubBC *s1 = (StgSubBC *)((u8 *)arg0 + 0xBC); /* PS1-layout */
    StgRec *par;
    StgMove *m;

    switch (arg0->state) {
    case 0:
        arg0->fB4 = 0x808080;
        arg0->f4C = 0x60;
        arg0->state++;
        /* the parent address is read from the sub-record at each use (no shared local): a local par changes the register of the load */
        s1->f4 = func_80030374((s16 *)&PS1_P(StgRec, s1->f34)->pos, (s16 *)&((PL_WORK *)D_800B51B0)->pos) / (arg0->f4C + 0x10);
        func_8001A050(0x1DA, &arg0->pos);
        /* fallthrough */
    case 1:
        m = (StgMove *)arg0;
        func_8002FFC4((s16 *)&arg0->pos, (s32 *)&m->fix, PS1_P(StgRec, s1->f34)->f56, arg0->f4C * 0x10, 0, 0);
        s1->f4--;
        if ((s16)s1->f4 < 0) {
            arg0->state++;
            s1->f4 = 4;
            arg0->fB4 = 0x2E505050;
        }
        return;
    default:
        return;
    case 2:
        m = (StgMove *)arg0;
        func_8002FFC4((s16 *)&arg0->pos, (s32 *)&m->fix, PS1_P(StgRec, s1->f34)->f56, arg0->f4C * 0x10, 0, 0);
        arg0->fB4 += 0xFFEFEFF0;
        s1->f4--;
        if ((s16)s1->f4 < 0) {
            arg0->state++;
            arg0->f00 &= 0xFD;
            par = PS1_P(StgRec, s1->f34);
            par->f0C++;
            func_8001A050(0x1DB, &arg0->pos);
        }
        return;
    case 3:
        if (PS1_P(StgRec, s1->f34)->f0E & 4) {
            arg0->f00 |= 2;
            arg0->state++;
            par = PS1_P(StgRec, s1->f34); /* reloaded: the test above uses the loaded address once and the copy loads it again */
            arg0->pos = *(StgPos *)&par->f180[arg0->f0D];
            arg0->f1C = (u32)arg0->f1C << 16;
            arg0->f20 = arg0->f20 << 16;
            arg0->f24 = arg0->f24 << 16;
            s1->f4 = 4;
            s1->f0 |= 0x40;
        }
        return;
    case 4:
        arg0->fB4 += 0x101010;
        par = PS1_P(StgRec, s1->f34);
        arg0->pos = *(StgPos *)&par->f180[arg0->f0D];
        arg0->f1C = (u32)arg0->f1C << 16;
        arg0->f20 = arg0->f20 << 16;
        arg0->f24 = arg0->f24 << 16;
        s1->f4--;
        if ((s16)s1->f4 < 0) {
            arg0->fB4 = 0x808080;
            par = PS1_P(StgRec, s1->f34);
            par->f0F |= 0x10;
            s1->f0 |= 0x11;
        }
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80123C00", func_80123F24);

extern u32 D_801331A8[];

void func_80124024(StgRec *arg0) {
    PS1_FN(StgFn, D_801331A8[arg0->f08])(arg0);
}
