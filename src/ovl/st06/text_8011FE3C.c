#include "common.h"
#include "nearobj.h"
#include "movecheck.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "actorhelpers.h"
void func_800322A8(u8 *, s32, s32);
s32 func_8001DE84(void);
void func_8001F070(void);
void func_80115E04(StgRec *);
s16 func_8010BC60(StgRec *, s32);
void func_80053A30(void);
s32 func_80053A08(s32, s32);
void func_8002F9C4(u8 *arg0, u8 *arg1);
extern s8 D_800C1B10;
void func_8011C060(void *arg0);
void func_8001F158(void);
void func_8001EC0C(void);
void func_800318D8(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_80121BD8[];
extern u8 D_80121D14[];
extern u8 D_80121D4C[];
extern u8 D_80121E0C[];
extern u8 D_80121E40[];
extern u8 D_80121E64[];
void func_801004B4(void);
extern TitleCtl D_800989F8;
typedef s32 TitleFnR(TitleCtl *);
extern s8 D_800C1B61[];
extern s8 D_800C1B62;
extern u32 D_80122610[];
extern u32 D_80122650[];
void func_80100764(void);
void func_801010E4(u8 *);
void func_8001DA8C(u32);
extern u8 D_8012271C[];
void func_80100928(TitleCtl *h);
void func_80100ADC(TitleCtl *h);
s32 func_80048E18();
void func_8010214C();
void func_80102288();
extern s32 D_80122668;
void func_80100B38(TitleCtl *h);
extern s32 D_80122678;
void func_80100CE8(TitleCtl *h);
void func_80100D78(TitleCtl *h);
extern s32 D_80122680;
void func_80100D94(TitleCtl *h);
void func_80100E24(TitleCtl *h);
void func_80100EB4(TitleCtl *h);
void func_80100F44(TitleCtl *h);
s32 func_80100FD4(TitleCtl *h);
void func_801011D8(s32 *arg0);
extern s32 D_80122688;
s32 func_80101084(TitleCtl *arg0);
s32 func_801010C4(TitleCtl *arg0);
u8 *func_80031418(void);
extern u32 D_8012BEC8;
extern u32 D_8012BECC;
void func_80101294(void);
void func_8010130C(void);
void func_80101470(void);
void func_801012CC(StgRec *arg0);
void func_80101A38(StgHdlRec *arg0);
void func_8001DCD0(u32);
extern u32 D_8012BE98;
void func_8010205C(StgRec *arg0);
void func_80102124(StgHdlRec *arg0);
extern s32 D_801228A4;
void func_80102238(void);
extern u8 D_8012B990[];
extern u32 D_80123188[];
void func_80102388(s32 arg0, s32 arg1);
void func_801023D0(s32 arg0);
extern u32 D_801231D4[];
void func_80102430(StgRec *arg0);
void func_8010263C(StgRec *arg0);
void func_80102878(StgHdlRec *arg0);
void func_80102898(StgHdlRec *arg0);
extern u16 D_800B52D4;
extern u16 D_800C0F96[];
void func_801028B8(StgHdlRec *h);
extern u32 D_80123490[];
void func_80102A34(StgRec *arg0);
s32 func_80042238(u8 *);
void func_80102A70(StgRec *r);
void func_80102C5C(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
extern s8 D_800A395C;
void func_80102CE8(StgRec *arg0);
void func_80102EB8(StgRec *arg0);
void func_8003A264(void);
s32 func_801188E4(StgRec *);
void func_80102F5C(StgRec *arg0);
void func_8010313C(StgRec *arg0);
void func_80103164(StgRec *arg0);
void func_801031C4(StgRec *arg0);
void func_80103238(StgHdlRec *arg0);
void func_80103240(StgHdlRec *h);
void func_80103280(StgHdlRec *h);
void func_80017C30(u32);
void func_80103304(StgHdlRec *h);
void func_80103384(void);
void func_8002EE90(s32 a, s32 b);
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);
extern u32 D_800BC7F0;
extern u8 D_80123944[], D_801239C0[];
void func_8010338C(StgRec *arg0);
void func_801033F8(StgHdlRec *arg0);
extern u32 D_801239E8[];
void func_80103710(StgRec *arg0);
void func_80017C30(u32 arg0);
void func_80103904(StgRec *r);
extern s16 D_80098A72;
extern s8 D_800C356C;
extern u8 D_800BBA90[];
void func_80103ED0(s8 arg0);
void func_80103998(StgRec *arg0);
void func_80103A84(StgHdlRec *arg0);
u8 *func_8001EAE8(u8 *rec);
extern u8 D_80123A08[];
void func_80103A8C(StgHdlRec *h);
void func_80103B0C(StgHdlRec *h);
void func_80103BDC(StgHdlRec *arg0);
void func_80103BE4(StgHdlRec *h);
extern u8 D_800BBAB0[0x38 * 5]; /* the title records at D_800BBA90 + 0x20 (0x38-byte stride, PS1-layout): the walk writes halfwords at +0 and +2 of records 1..4 */
extern u8 D_800BBAB2[0x38 * 5]; /* the same records at +0x22 */
extern u8 D_80123A1C;
extern u8 D_80123EF6[6]; /* byte, halfword at +2, halfword at +4 */
void func_80103C34(StgHdlRec *h);
void func_80103CD8(StgHdlRec *h);
void func_80103DC0(StgHdlRec *arg0);
void func_80103DC8(StgHdlRec *h);
void func_80103DF4(StgHdlRec *h);
void func_80103E20(StgHdlRec *h);
void func_80103EA4(StgHdlRec *h);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356D;
extern s8 D_800C356E;
extern s8 D_800C356F;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_80103F34(StgHdlRec *arg0);
extern u8 D_800B55F8;
extern u32 D_80098A58;
void func_80103F3C(StgHdlRec *h);
void func_80103F98(StgHdlRec *h);
void func_801043F4(StgHdlRec *arg0);
void func_801045AC(StgHdlRec *arg0);
void func_8010478C(StgHdlRec *h);
void func_8010483C(StgHdlRec *h);
void func_801048C4(StgHdlRec *h);
void func_80104D20(StgHdlRec *arg0);
void func_80104D28(StgHdlRec *h);
void func_80104D84(StgHdlRec *h);
void func_80104FE8(StgHdlRec *h);
void func_80105070(StgHdlRec *h);
void func_801052E8(StgHdlRec *arg0);
void func_801054A0(void);
void func_80105680(StgRec *arg0);
void func_80105730(StgRec *arg0);
void func_801057B8(StgRec *arg0);
void func_80105C14(void);
void func_80105C34(void);
void func_8001E390(s32 arg0);
extern s32 D_80123F74;
extern s32 D_8012411C;
extern s32 D_801242C4;
extern s32 D_80124374;
void func_80105C3C(StgRec *arg0);
void func_80105CE0(StgHdlRec *arg0);
extern s32 D_800B55D8;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern s16 D_800B55F2;
void func_80106780(StgHdlRec *h);
void func_801067BC(StgHdlRec *arg0);
void func_801067C4(StgHdlRec *arg0);
void func_8010687C(StgHdlRec *arg0);
void func_80106A44(s16 arg0, s16 arg1, s16 arg2, s16 arg3);
void func_80039E50();
extern u8 D_8012BA00;
void func_80039E50(void);
void func_80107418(StgRec *h);
extern u32 D_801245F0[];
void func_801074F0(StgRec *arg0);
void func_8010752C(StgHdlRec *h);
void func_8010775C(StgHdlRec *h);
void func_801077EC(StgHdlRec *h);
s32 func_80107DB0(void);
void func_80107834(StgHdlRec *h);
void func_8001F1DC(void);
extern s16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern u8 D_801245FC[];
extern u8 D_80124600[];
extern u8 D_80124604[];
extern u8 D_80124608[];
extern u8 D_80124634[];
extern u32 D_801247D8[];
extern u8 D_801247F4[];
void func_80107908(StgHdlRec *arg0);
void func_80107AE8(void);
void func_80107E08(StgRec *arg0);
extern u32 D_801247E4[];
void func_80107AF0(StgRec *arg0);
void func_80107B54(StgHdlRec *arg0);
void func_8001E3F0(s16);
extern s16 D_8012462C;
extern s16 D_8012462E;
extern s16 D_80124630;
void func_80107E8C(StgRec *arg0);
void func_80107F1C(StgHdlRec *arg0);
extern u8 D_800B51B8;
extern u8 D_800B51B9;
extern s32 D_800B51BC;
extern u8 D_80124824[];
extern u8 D_801248E4[];
extern u8 D_80124934[];
void func_801080D4(StgHdlRec *arg0);
void func_80108170(StgHdlRec *arg0);
extern u32 D_80124958[];
void func_80108348(ObjHdr *h);
void func_801087A4(StgRec *h);
extern u32 D_80124EF8[];
void func_80109348(StgRec *arg0);
void func_80109700(u8 *arg0);
extern u32 D_80124F28[];
void func_80109720(StgRec *arg0);
extern u8 D_80124F38[][16];
s32 func_8010BC10(s32);
void func_8010975C(StgRec *arg0);
s32 func_8010BB70(s32);
void func_801097CC(StgRec *arg0);
void func_80109840(StgRec *arg0);
void func_801098A8(StgRec *arg0);
extern u32 D_80124F78[];
void func_801098C4(StgRec *arg0);
void func_80109900(StgRec *arg0);
extern u8 D_80124FE4[][16];
extern u8 D_80124FA4[];
s32 func_8010BC20(u8);
extern u8 D_80125004[];
void func_80109958(StgRec *arg0);
u8 func_8010BCB0(StgRec *, s32, s32);
void func_80109ABC(StgRec *arg0);
void func_80109BA0(u8 *arg0);
s16 func_80031D5C(s32, s32, s32);
void func_80109BC8(StgRec *arg0);
void func_80109C44(StgRec *arg0);
void func_80109CC0(StgRec *arg0);
void func_80109D24(StgRec *arg0);
void func_80109E0C(StgRec *arg0);
void func_80109EC8(StgRec *arg0);
void func_80109F6C(StgRec *arg0);
extern u32 D_80125014[];
void func_80109FB0(StgRec *arg0);
void func_80109FEC(StgRec *arg0);
extern u8 D_80125040[][16];
extern u8 D_80125030[];
void func_8010A020(StgRec *arg0);
void func_8010A490(u8 *arg0);
void func_8010A4B8(StgRec *arg0);
void func_8010A560(StgRec *arg0);
extern u32 D_80125070[];
void func_8010A5EC(StgRec *arg0);
void func_8010A628(StgRec *arg0);
void func_8010AA4C(u8 *arg0);
void func_8010AA74(StgRec *arg0);
void func_8010AB1C(StgRec *arg0);
void func_8010AB80(StgRec *arg0);
extern u32 D_801250DC[];
void func_8010ABD0(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_8010AC0C(StgRec *arg0);
extern s8 D_800987B0;
void func_8010ACF8(StgRec *arg0);
void func_8010ADCC(StgRec *arg0);
u8 func_8010AE70(StgRec *);
void func_8010AEF4(StgRec *arg0);
extern u32 D_801250EC[];
void func_8010AFB8(StgRec *arg0);
void func_8010AFF4(StgRec *arg0);
void func_8010B0E0(StgRec *arg0);
void func_8010B1B4(StgRec *arg0);
extern u32 D_801250F8[];
void func_8010B278(StgRec *arg0);
void func_8010B2B4(StgRec *arg0);
void func_8010B408(StgRec *arg0);
void func_8010B458(StgRec *arg0);
extern u32 D_80125110[];
void func_8010B4BC(StgRec *arg0);
u32 func_8003A13C(void);
void func_8010B658(StgRec *arg0);
s32 func_80039E18(void);
void func_8010B6E0(StgRec *arg0);
void func_8010B798(StgRec *arg0);
extern u8 D_800B51BA;
void func_8010B7F0(StgRec *arg0);
extern u32 D_80125124[];
void func_8010B8C4(StgRec *arg0);
void func_8010B900(StgRec *arg0);
void func_8010B9E8(StgRec *arg0);
void func_8010BA68(StgRec *arg0);
extern u32 D_800B5334;
void func_8010BB08(StgRec *arg0);
s32 func_8010BB70(s32 arg0);
s32 func_8010BC10(s32 arg0);
s32 func_8010BC20(u8 arg0);
extern u8 D_80124E7C[];
s16 func_8010BC60(StgRec *arg0, s32 arg1);
extern u32 D_80125130[];
void func_8010BDEC(StgRec *arg0);
extern u32 D_8012513C[];
void func_8010BE28(StgRec *arg0);
extern u32 D_80125164[];
void func_8010C3CC(StgFx *arg0);
void func_8002C8CC(u8 *, s32, s32, s32);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
typedef void StgFn3(StgRec *, s32);
extern u32 D_80125168[];
void func_8010C4F8(ObjHdr *h);
void func_8010CD90(u8 *arg0, u8 arg1);
void func_8010CDB0(u8 *arg0, u8 arg1);
extern u32 D_80125170[];
void func_8010D050(StgRec *arg0);
extern u32 D_80125184[];
typedef void StgFnArg(StgRec *, s32);
void func_8010D1F8(ObjHdr *h);
s32 func_80048E6C(u8 *arg0);
extern s32 D_8012518C;
void func_8010D7E8(StgRec *r);
extern u32 D_80125198[];
void func_8010DA68(StgRec *arg0);
extern u32 D_801251A4[];
void func_8010DAA4(StgRec *arg0);
void func_8010DAE0(StgRec *arg0);
extern u32 D_801251CC[];
void func_8010E0E0(StgRec *arg0);
extern u8 D_800B526D; /* scalar, as st00/st08/st19: an array access here shares the address and breaks the match */
void func_8010EA84(StgRec *r);
void func_80051B68(u8 *, s32, s32, u32);
void func_801107A0(void *arg0);
void func_80110AF0(void);
extern u32 D_80125218[];
void func_8010F490(StgRec *arg0);
extern u32 D_80125234[];
void func_8010F7E8(StgRec *arg0);
void func_80110400(StgRec *arg0);
void func_80111A30(StgRec *);
void func_80111AFC(StgRec *);
void func_80111CF8(StgRec *);
s32 func_80111DF0(StgRec *);
extern u32 D_8012525C[];
void func_80110E20(StgRec *arg0);
void func_80111250(StgRec *arg0);
void func_800398F8(s32, s32, s32, u8 *);
void func_8011193C(StgRec *arg0);
u8 *func_80031518(void);
void func_80111C4C(StgRec *arg0);
void func_80111CF8(StgRec *arg0);
s32 func_80111DF0(StgRec *arg0);
extern u32 D_80125368[];
void func_80111EA8(StgRec *arg0);
void func_8011201C(u8 *);
extern s32 D_8012BA50[];
extern s32 D_80125384;
extern s32 D_80125390;
typedef struct {
    s32 a, b, c, d;
} Quad4;
void func_80111EE4(StgRec *r);
void func_801121A8(u8 *arg0);
void func_801121C8(StgRec *arg0);
extern SVECTOR D_801253AC;
void func_8011227C(StgRec *arg0);
s32 func_80112488(s32 arg0);
extern u32 D_801253BC[];
void func_801124BC(ObjHdr *h);
extern s32 D_801253C4;
void func_801129A4(StgRec *r);
extern u32 D_801253D0[];
void func_80112C24(StgRec *arg0);
extern u32 D_801253DC[];
void func_80112C60(StgRec *arg0);
extern u32 D_80125418[];
void func_8011370C(StgRec *arg0);
extern u32 D_80125424[];
void func_80113748(StgRec *arg0);
extern u8 D_80125440[];
void func_80113784(StgRec *arg0);
extern s16 D_8012BA88;
void func_80113B34(StgRec *arg0);
void func_801140DC(u8 *arg0);
extern u32 D_80125464[];
void func_801140FC(ObjHdr *obj);
void func_80114430(StgRec *arg0, s32 arg1);
extern u32 D_8012547C[];
void func_80114450(StgFx *arg0);
void func_80114880(StgRec *);
extern u32 D_80125480[];
void func_8011448C(StgFx *h);
extern u8 D_800C4C51;
extern u8 D_801254A4[];
void func_801144DC(StgRec *r);
void func_80114648(StgRec *r);
void func_80114798(StgRec *r);
extern u32 D_8012551C[];
void func_8011494C(StgRec *arg0);
void func_80114AE8(u8 *arg0);
void func_80114AFC(StgRec *arg0);
void func_80032304(u8 *, s32, s32);
void func_80032538(void *);
void func_800334C4(u8 *);
void func_80114F48(StgRec *);
void func_80114CFC(StgRec *r);
void func_8011505C(StgRec *, s32);
void func_80114DC4(StgRec *arg0);
void func_8001B2F0(s16 arg0);
void func_80114EE4(StgRec *h);
s32 func_80114F10(StgRec *arg0);
void func_80114F48(StgRec *arg0);
void func_80114FA8(StgRec *arg0, s32 arg1);
void func_8011505C(StgRec *arg0, s32 arg1);
void func_80115128(StgRec *r);
void func_80032488(void *rec);
void func_801151D8(StgRec *arg0);
void func_80115248(void *arg0);
void func_80030150(s32 *fix, s16 *pos);
void func_80115268(StgRec *arg0);
extern u32 D_800C4C6C[];
void func_801152B0(StgRec *arg0);
extern u32 D_80125554[];
void func_801154E4(ObjHdr *h);
void func_80115524(StgRec *arg0);
void func_801155C8(StgRec *h);
void func_801155E8(StgRec *arg0);
void func_80115670(StgRec *h);
extern u32 D_800C4C70;
void func_8011569C(StgRec *r);
extern u32 D_80125568[];
void func_80115764(StgFx *arg0);
extern u32 D_80125580[];
void func_80115ABC(ObjHdr *obj);
void func_80115CAC(StgRec *arg0, s32 arg1);
void func_80115DE4(StgRec *arg0, s32 arg1);
void func_80115EE0(StgRec *arg0);
void func_80116AD4(void *, void *);
extern u32 D_801255A0[];
void func_80115F34(ObjHdr *h);
void func_80116A8C(void *arg0, StgTabRec *arg1, s32 arg2);
void func_80116048(StgRec *arg0);
extern s32 D_800C4C58;
void func_8011620C(StgRec *arg0);
void func_80116424(StgRec *arg0);
void func_80116488(StgRec *arg0);
void func_80116520(StgRec *arg0);
void func_80032488(void *);
void func_8011680C(StgRec *h);
void func_801168E0(StgRec *arg0);
void func_80116A40(StgRec *arg0);
extern s32 D_801257A4[];
extern s32 D_80125810[];
extern u8 D_800C4C48[];
extern u32 D_8012587C[];
typedef void StgFnScene(StgRec *, u8 *, u8 *);
void func_80116C20(ObjHdr *h);
void func_80117784(u8 *arg0);
void func_801177A4(u8 *arg0);
s32 func_801187D4(StgRec *arg0);
u8 *func_80031498(void);
void func_8005D620(u8 *, s32, s32, s32, s32);
s32 func_801188E4(StgRec *arg0);
extern u32 D_801258DC[];
void func_80118CE4(StgRec *arg0);
void func_80118D20(StgRec *r);
void func_80118E90(u8 *arg0);
extern u32 D_801258E8[];
void func_80118EB0(StgRec *arg0);
void func_801194C8(void);
void func_801194D0(void);
extern u32 D_80125914[];
void func_801194D8(StgRec *arg0);
void func_8001D854(u8);
extern s16 D_800AD146;
void func_80119AF8(StgRec *arg0);
extern u32 D_80125A5C[];
void func_80119EC0(StgRec *arg0);
void func_8011A1FC(void);
extern u32 D_80125A6C[];
void func_8011AD50(StgRec *arg0);
extern u32 D_80125A74[];
void func_8011AFD0(StgRec *arg0);
void func_80031988(u8 *);
void func_800319F4(u8 *);
extern u32 D_8012BB20[];
void func_8011B3E0(StgRec *h);
extern u32 D_8012BB24;
extern u32 D_8012BB28;
extern u32 D_8012BB2C;
extern u32 D_8012BB30;
extern u32 D_8012BB34;
void func_8011B4E0(s32 arg0);
extern u32 D_8012B22C[];
void func_8011B5B4(StgRec *arg0);
void func_8011BE10(void);
void func_8011BE18(StgRec *arg0);
void func_8011BE3C(StgRec *arg0);
void func_8011BE6C(void);
void func_8011BE74(StgRec *arg0);
void func_8011BEC8(void *arg0);
void func_8011BEE8(void *arg0);
extern u8 D_8012B0F7[];
extern u8 D_8012B0F9[];
void func_8011BF08(u8 *arg0);
extern u32 D_8012B674[];
void func_8011C1AC(StgRec *arg0);
void func_8011C5B8(u8 *arg0);
void func_8011C5D8(void);
void func_8011DF9C(StgRec *arg0, StgFx *arg1);
void func_8011DFF4(StgRec *arg0, StgFx *arg1);
extern u32 D_8012B6E0[];
void func_8011E228(StgRec *r);
void func_8011E2D8(StgRec *);
extern u32 D_8012B82C[];
void func_8011F2B0(StgRec *arg0);
extern u32 D_8012B848[];
void func_8011F504(StgFx *arg0);
void func_8011F968(StgRec *);
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_8011FE3C);

void func_80120368(StgMove *arg0);
s32 func_800302E4(u8 *, u8 *);
extern u8 D_8012B88C[];
void func_80120248(StgRec *r) {
    u8 *sub;
    s32 v;

    sub = (u8 *)r + 0xCC /* PS1-layout */;
    if (r->f44 != 0x140) {
        r->f44 = r->f44 + (u16)r->f4C;
    }
    if (r->f56 != 0x800) {
        r->f56 = r->f56 - 10;
        if (r->f56 < 0x800) {
            r->f56 = 0x800;
        }
    }
    func_8002FFC4((s16 *)&r->pos, (s32 *)((u8 *)r + 0x1C) /* PS1-layout: three fixed-point words */, r->f56 + 0x800, r->f44, 0, 0);
    func_80120368((StgMove *)r);
    v = func_800302E4((u8 *)&r->pos, D_8012B88C + sub[0x20] * 8);
    *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
    if (v < 0x25D) {
        v = func_800302E4((u8 *)&r->pos, D_8012B88C + sub[0x20] * 8 - 8);
        *(s32 *)(sub + 0x10) /* PS1-layout */ = v;
        *(s32 *)(sub + 0x14) /* PS1-layout */ = v;
        r->f09 = 3;
        sub[0x21] = 0x3C;
        *(s16 *)(sub + 0x1E) /* PS1-layout */ = 0x400;
        r->f44 = 0;
    }
}

void func_8001A050(s16 id, StgPos *pos);
void func_80037738(s32 a, s32 b);
void func_80120368(StgMove *arg0) {
    s32 temp_v0;

    void func_8001A050(s16 id, StgPos *pos);

    temp_v0 = func_80049C24((u8 *)arg0);
    if (temp_v0 != 0) {
        func_80037BB4(PS1_A(arg0)); /* the original passes the record where the definition takes a hit word (its result is dropped) */
        func_80037738(temp_v0, 0x8000);
        func_8001DA8C(0x30U);
        func_8001DA8C(0x31CU);
        func_8001A050(0x17F, &arg0->pos);
    }
}

void func_801203D4(StgRec *arg0) {
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xCC))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFE; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD0))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFD; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD4))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xFB; /* PS1-layout */
    }
    if (PS1_P(u8, *(u32 *)((u8 *)arg0 + 0xD8))[2] != 0x33) { /* PS1-layout */
        *((u8 *)arg0 + 0xEE) &= 0xF7; /* PS1-layout */
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_8012047C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801205C4);

extern s8 Game_stage[];
extern s16 D_800B5206[];
extern s8 D_800C1B91;
/* Stg_facing_check: handler of a stage record (obj) that is the player's current selection (D_800B5334 holds its address), reached through the overlay's handler
 * table. In stage 0x1B (Game_stage[0]): while the state byte is 0 and obj is the selection, the selection is cleared and, if the player's heading D_800B5206 is
 * within 0x180 of obj's heading f56 (the difference plus 0x180 below 0x300, modulo 0x1000) and D_80098A58 does not have bit 27 set, func_80063BC8 is called for
 * the player record (0, 0, 0xD2) and the state becomes 1. When the state is nonzero (whether or not obj is still the selection) and bit 27 of D_80098A58 is clear, the low byte of D_80098A58: 0 sets D_800C1B91 = 1 and state 0;
 * 1 just sets state 0 (no other value changes anything). In every other stage: if obj is the selection, the selection is cleared and the same heading test sets D_800C1B91 = 1. What
 * D_800B5334, D_80098A58 bit 27 and D_800C1B91 stand for is not known. */
void Stg_facing_check(StgRec *obj) {
    /* codegen: the heading is read through a plain halfword view (not the struct member), so it is loaded after the store to D_800B5334 as in the original */
    s32 flags_lo;

    if (Game_stage[0] == 0x1B) {
        if (obj->state == 0) {
            if (D_800B5334 == PS1_A(obj)) {
                D_800B5334 = 0;
                if (((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) && !(D_80098A58 & 0x08000000)) { /* PS1-layout */
                    func_80063BC8((s32)PS1_A(D_800B51B0), 0, 0, 0xD2);
                    obj->state = 1;
                }
            }
        } else {
            if (!(D_80098A58 & 0x08000000)) {
                flags_lo = D_80098A58 & 0xFF;
                if (flags_lo == 0) {
                    D_800C1B91 = 1;
                    obj->state = 0;
                    return;
                }
                if (flags_lo == 1) {
                    obj->state = 0;
                    return;
                }
            }
        }
    } else if (D_800B5334 == PS1_A(obj)) {
        D_800B5334 = 0;
        if ((((((u16)D_800B5206[0] & 0xFFF) - (*(u16 *)((u8 *)obj + 0x56) & 0xFFF)) + 0x180) & 0xFFF) < 0x300) { /* PS1-layout */
            D_800C1B91 = 1;
        }
    }
}

void func_801207D4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 temp_a0 = arg0->state;
    s32 temp_v1 = temp_a0 & 0xFF;

    switch (temp_v1) {
    case 0:
        arg0->state = (u8)(temp_a0 + 1);
        *(u32 *)&arg0->f44 = 0; /* PS1-layout */
        *(u32 *)&arg0->f48 = 0; /* PS1-layout */
        /* fallthrough */
    case 1:
        if (pl->f184 == PS1_A(arg0)) {
            func_80063BC8((s32)PS1_A(&arg0->pos), 0, 0, arg0->f0C);
            arg0->state = arg0->state + 1;
        }
        return;
    case 2:
        if (D_800987B0 == 0) {
            arg0->state = 1;
        }
        break;
    }
}

void func_80120890(u8 *arg0) {
    func_800318D8(arg0);
}

extern u32 D_8012B910[];

void func_801208B0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012B910[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801208EC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120968);

void func_80120A0C(u8 *arg0) {
    func_800318D8(arg0);
}

void func_80120A2C(StgFx *arg0, s16 arg1) {
    VECTOR scale;
    MATRIX *temp_s0;

    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s0);
    scale.vx = arg1;
    scale.vy = arg1;
    scale.vz = arg1;
    ScaleMatrix(temp_s0, &scale);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120AAC);

typedef void StgVoidFn(void);

extern u32 D_8012B92C[];
extern u32 D_8012B93C[];

void func_80120C9C(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgVoidFn, D_8012B92C[((StgRec *)h)->f03])();
    } else {
        PS1_FN(StgVoidFn, D_8012B93C[((StgRec *)h)->f03])();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120D08);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120E00);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80120F3C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80121060);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801211A0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801212C8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_80121378);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801214A4);

extern u32 D_8012B94C[];
extern u32 D_8012B950[];

void func_80121560(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        PS1_FN(StgVoidFn, D_8012B94C[((StgRec *)h)->f03])();
    } else {
        PS1_FN(StgVoidFn, D_8012B950[((StgRec *)h)->f03])();
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801215CC);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011FE3C", func_801216D8);
