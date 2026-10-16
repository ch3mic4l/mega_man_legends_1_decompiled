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
#include "mojislot.h"
#include "psyq/libgpu.h"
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
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_80117290);

void func_80117784(u8 *arg0) {
    func_8003187C(arg0);
}

void func_801177A4(u8 *arg0) {
    u8 cnt = arg0[0xA];

    if (cnt == 0) {
        arg0[0xA] = cnt + 1;
        arg0[0xAC] = 0;
        *(u16 *)(arg0 + 0x440) |= 0x20;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_801177D0);

void func_80117BF0(StgRec *arg0) {
    u8 *p = (u8 *)arg0 + 0x440; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 turn;
    StgRec *d;
    u16 n; /* the counter is read before the stores: the plain `+= 1` after them loads it late */

    switch (arg0->state) {
    case 0:
        n = *(u16 *)((u8 *)arg0 + 0x4C8) + 1; /* PS1-layout */
        arg0->state++;
        arg0->fAC = 4;
        arg0->f440 |= 0x20;
        *(u16 *)((u8 *)arg0 + 0x4C8) = n; /* PS1-layout */
        func_8001A050(0x141, &arg0->pos);
        return;
    case 1:
        if (arg0->fA6 != 0) {
            func_8001A050(0x154, &arg0->pos);
        }
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x40);
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        if (turn >= 0 ? turn < 0x40 : -turn < 0x40) {
            if (arg0->fA7 < 0) {
                d = (StgRec *)func_80031418();
                if (d != NULL) {
                    *(u32 *)(p + 0x84) = PS1_A(d); /* PS1-layout */
                    d->f00 = 1;
                    d->f02 = 0x2E;
                    d->f04 = 0;
                    d->pos = *(StgPos *)((u8 *)arg0 + 0x188); /* PS1-layout */
                    ((StgMove *)d)->rot = ((StgMove *)arg0)->rot;
                    d->f0C = 0;
                }
                arg0->fAC = 5;
                arg0->state++;
                return;
            }
        }
        break;
    case 2:
        if (PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x4C4))->f0C != 0) { /* PS1-layout */
            arg0->fAC = 6;
            arg0->state++;
            return;
        }
        break;
    case 3:
        if (arg0->fA7 < 0) {
            *(u16 *)((u8 *)arg0 + 0x44C) = 0x3C; /* PS1-layout */
            arg0->f440 |= 1;
        }
        break;
    }
}

void func_801189B4(StgRec *);

void func_80117DF4(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 turn;

    switch (arg0->state) {
    case 0:
        arg0->state++;
        *(s8 *)((u8 *)arg0 + 0xAC) = 1; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x4C8) = 0; /* PS1-layout */
        arg0->f440 |= 0x20;
        return;
    case 1:
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x40);
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        if (turn >= 0 ? turn < 0x40 : -turn < 0x40) {
            if (arg0->fA7 < 0) {
                arg0->fAC = 2;
                arg0->state++;
                return;
            }
        } else if (turn < 0) {
            return;
        }
        break;
    case 2:
        if (arg0->fA7 < 0) {
            func_801189B4(arg0);
            arg0->fAC = 3;
            arg0->state++;
            return;
        }
        break;
    case 3:
        if (arg0->fA7 < 0) {
            *(u16 *)((u8 *)arg0 + 0x44C) = 0x5A; /* PS1-layout */
            arg0->f440 |= 1;
        }
        break;
    }
}

u8 *func_80031618(void);

void func_80117F4C(StgRec *arg0) {
    u8 *p = (u8 *)arg0 + 0x440; /* PS1-layout */
    StgFx *fx;
    s16 t;

    switch (arg0->state) {
    case 0:
        arg0->state++;
        arg0->fAC = 0xB;
        arg0->f4E = 0x10;
        *(s16 *)((u8 *)arg0 + 0x444) = 0x10; /* PS1-layout */
        arg0->f78 = 0;
        arg0->f440 |= 0x20;
        return;
    case 1:
        arg0->f44 = arg0->f44 >> 1;
        arg0->f46 += arg0->f4E;
        arg0->f48 = arg0->f48 >> 1;
        arg0->f4E += 0x10; /* before the counter: the store order keeps the f4E store ahead of the counter's */
        t = *(u16 *)((u8 *)arg0 + 0x444) - 1; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x444) = t; /* PS1-layout */
        if (t < 0) {
            arg0->state++;
        }
        /* fall through */
    case 2:
        if (*(u8 *)&arg0->fAC != 0xC && arg0->fA7 < 0) {
            arg0->fAC = 0xC;
        }
        if (*(s32 *)(p + 0x78) & 0x1000) { /* PS1-layout */
            *(u16 *)p |= 1; /* PS1-layout */
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x42;
                fx->f0C = 1;
                fx->f0D = 2;
                fx->f38 = ((StgMove *)arg0)->pos;
                return;
            }
        } else {
            func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, arg0->f48);
            return;
        }
        break;
    }
}

void func_80037738(s32, s32);
s32 func_80118708(StgRec *, ...); /* func_801180F8 passes the player record as a second argument, func_8011837C none */
s32 func_801187D4(StgRec *arg0);
extern s16 D_800BBD38[];
extern u32 D_8009884C;

/* The tail of the record from 0x440 (PS1-layout: offsets from 0x440 in the comments): the flag word, a counter, a halfword and a word. */
typedef struct {
    u16 f00;        /* 0x00 (0x440) */
    u16 f02;        /* 0x02 */
    s16 f04;        /* 0x04 (0x444) */
    u8 pad06[6];
    u16 f0C;        /* 0x0C */
    u16 f0E;        /* 0x0E (0x44E) */
    u8 pad10[0x40];
    StgPos f50;     /* 0x50 (0x490) */
    u8 pad58[0x20];
    u32 f78;        /* 0x78 */
    s32 f7C;        /* 0x7C (0x4BC) */
    u16 f80;        /* 0x80 */
    u8 pad82[6];
    u16 f88;        /* 0x88 */
    u8 pad8A[0x16];
} StgTail440;
PS1_LAYOUT(StgTail440, 0xA0);

void func_801180F8(StgRec *arg0) {
    StgTail440 *t = (StgTail440 *)((u8 *)arg0 + 0x440); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 y; /* narrow: the product and the store use the sign-extended halfword, as the original does */
    u32 flags;

    switch (arg0->state) {
    case 0:
        arg0->fAC = 8;
        arg0->state = arg0->state + 1;
        t->f00 = t->f00 | 0x20;
        return;
    case 1:
        if (arg0->fA7 < 0) {
            arg0->fAC = 9;
            arg0->state = arg0->state + 1;
            return;
        }
        if (arg0->fA6 != 0) {
            if ((t->f00 & 0x800) || func_80118708(arg0, (u8 *)pl) == 0) {
                arg0->fAC = 0xA;
                arg0->state = arg0->state + 2;
                return;
            }
            func_800398F8(0x10, 0x400, 0x2000, (u8 *)&arg0->pos);
            func_80037738(t->f7C, PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[0xB] /* PS1-layout: descriptor byte +0xB */);
            func_801187D4(arg0);
        }
        return;
    case 2:
        if (arg0->fA6 != 0) {
            if ((t->f00 & 0x800) || func_80118708(arg0, (u8 *)pl) == 0) {
                arg0->fAC = 0xA;
                arg0->state = arg0->state + 1;
                t->f04 = 0x10;
                t->f00 = t->f00 | 0xC0;
                return;
            }
            func_800398F8(0x10, 0x400, 0x2000, (u8 *)&arg0->pos);
            func_80037738(t->f7C, PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[0xB] /* PS1-layout: descriptor byte +0xB */);
            func_801187D4(arg0);
        }
        return;
    case 3:
        arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x20)) & 0xFFF;
        y = ((u16)arg0->pos.y + 0x400) - func_80048E6C((u8 *)arg0);
        arg0->f4E = y;
        func_8002FEA4((u8 *)arg0, 0, (D_800BBD38[t->f04] * y) >> 0xC, 0);
        t->f04 = t->f04 - 1;
        if (t->f04 < 0) {
            arg0->state = arg0->state + 1;
        }
        return;
    case 4:
        arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x20)) & 0xFFF;
        if (arg0->fA7 < 0) {
            flags = t->f00 | 1;
            t->f00 = flags & 0xF73F;
            if (t->f0E == 0) {
                t->f00 = flags & 0xF33F;
            }
        }
        return;
    }
}

extern s16 D_800BBCF8[];
extern StgPos D_801258B8;

void func_8011837C(StgRec *arg0) {
    StgTail440 *t = (StgTail440 *)((u8 *)arg0 + 0x440); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 turn; /* the bearing result stays a halfword: an s32 local changes 14 lines and the size */
    s16 y;
    s32 base;
    u16 cnt;
    u8 st; /* narrow copy of the state byte: the switch and the first increment use it, as the original does */

    if (t->f00 & 0x400) {
        t->f50 = D_801258B8;
    } else {
        t->f50 = pl->pos;
    }
    st = arg0->state;
    switch (st) {
    case 0:
        arg0->state = st + 1;
        arg0->fAC = 0;
        arg0->f4C = 0;
        t->f00 = t->f00 | 0x20;
        /* fallthrough */
    case 1:
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&t->f50, arg0->f56, 0x60);
        arg0->f56 = ((u16)arg0->f56 + turn) & 0xFFF;
        if (turn < 0x60) {
            if (!(t->f02 & 1) || t->f0C != 0) {
                arg0->state = arg0->state + 1;
                t->f04 = 0;
                return;
            }
            /* the f0D store and the flag set repeat in each arm below, as the original has them (cc1 merges the tails) */
            arg0->f0D = 3;
            t->f00 = t->f00 | 1;
            return;
        }
        return;
    case 2:
        arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&t->f50, arg0->f56, 0x20)) & 0xFFF;
        if (t->f0C == 0 && !(t->f00 & 0x400) && (u32)arg0->f80 <= 0x7FFFF) {
            arg0->f0D = 1;
            t->f00 = t->f00 | 1;
            return;
        }
        if (t->f0C == 0 && (*(u32 *)t /* the flag word f00 with f02 */ & 0x500) == 0x100) {
            if ((u32)arg0->f80 <= 0x7FFFF) {
                arg0->f0D = 1;
            } else if (t->f88 != 2) {
                if ((u32)arg0->f80 <= 0x1FFFFF) {
                    arg0->f0D = 2;
                } else {
                    arg0->f0D = 3;
                }
            } else {
                arg0->f0D = 3;
            }
            t->f00 = t->f00 | 1;
            return;
        }
        if (func_80118708(arg0) != 0) {
            arg0->f0D = 5;
            t->f00 = t->f00 | 1;
            return;
        }
        if (t->f78 & 0xF00) {
            cnt = t->f80 + 1; /* the count is read before the flag word and stored after it, as the original does */
            t->f00 = t->f00 & 0xFBFF;
            t->f80 = cnt;
        } else {
            t->f80 = 0;
        }
        base = func_80048E6C((u8 *)arg0) - 0x200; /* separate statement: keeps the -0x200 before the f80 product */
        y = (base - (t->f80 * 8)) - (u16)arg0->pos.y;
        arg0->f4E = y;
        if (y >= 0) {
            if (y >= 0x41) {
                goto clamp;
            }
        } else if (-y >= 0x41) {
clamp:
            y = arg0->f4E; /* read back from the record, as the original does */
            if (y < 0) {
                if (y < -8) {
                    arg0->f4E = -0x80;
                } else {
                    goto scale;
                }
            } else {
                if (y < 9) {
scale:
                    arg0->f4E = (u32)y << 4;
                } else {
                    arg0->f4E = 0x80;
                }
            }
        }
        func_8002FEA4((u8 *)arg0, arg0->f4C + 0x100, ((D_800BBCF8[t->f04] * 5) >> 7) + arg0->f4E, 0);
        t->f04 = (t->f04 + 1) & 0x3F;
        if (arg0->f4C < 0x80) {
            arg0->f4C = arg0->f4C + 0x10;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_80118708);

s32 func_801187D4(StgRec *arg0) {
    u8 *temp_v0;

    temp_v0 = func_80031618();
    if (temp_v0 != NULL) {
        temp_v0[0] = 5;
        temp_v0[2] = 0x80;
        temp_v0[3] = 0x42;
        temp_v0[0xC] = 1;
        temp_v0[0xD] = 1;
        if (arg0->fA6 == 1) {
            *(StgPos *)(temp_v0 + 0x38) = *(StgPos *)((u8 *)arg0 + 0x1A8); /* PS1-layout */
            return 0;
        }
        *(StgPos *)(temp_v0 + 0x38) = *(StgPos *)((u8 *)arg0 + 0x1D0); /* PS1-layout */
    }
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_80118884);

u8 *func_80031498(void);
void func_8005D620(u8 *, s32, s32, s32, s32);

s32 func_801188E4(StgRec *arg0) {
    u8 *rec;
    u8 *temp_v0;
    u8 temp_a0;

    rec = (u8 *)arg0; /* PS1-layout: byte offsets into the record and the new object */
    temp_v0 = func_80031498();
    if (temp_v0 != NULL) {
        temp_v0[0x00] = 1;
        temp_v0[0x02] = 0xD;
        temp_v0[0x04] = 1;
        temp_v0[0x03] = 0;
        temp_a0 = rec[0xA4];
        temp_v0[0x0F] = 1;
        temp_v0[0x0C] = temp_a0;
        *(s32 *)(temp_v0 + 0x1C) = (s32)((u32)*(s16 *)(rec + 0x14) << 16);
        *(s32 *)(temp_v0 + 0x20) = (s32)((u32)*(s16 *)(rec + 0x16) << 16);
        *(s32 *)(temp_v0 + 0x24) = (s32)((u32)*(s16 *)(rec + 0x18) << 16);
        *(u16 *)(temp_v0 + 0x56) = *(u16 *)(rec + 0x56);
        func_80030150((s32 *)(temp_v0 + 0x1C), (s16 *)(temp_v0 + 0x14));
        *(u16 *)(temp_v0 + 0xB0) = 0;
        *(u16 *)(temp_v0 + 0x6E) = 0;
        func_8005D620(temp_v0, 0, 0, 0x50, 0x305880);
    } else {
        return 1;
    }
    return 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_801189B4);

s32 func_80042208(void);

s32 func_80118B2C(StgRec *arg0) {
    u8 *s2;
    u32 hit;
    u32 step;
    u16 t;

    s2 = (u8 *)arg0 + 0x440; /* PS1-layout */
    hit = *(u32 *)(s2 + 0x18); /* PS1-layout */
    step = hit & ((1u << 24) - 1);
    arg0->f440 = arg0->f440 & 0xF6FF;
    if (step != 0) {
        if (hit & 0x38000000) {
            *(u16 *)(s2 + 0xC) = 0; /* PS1-layout */
            if (*(u16 *)(s2 + 0xE) == 0) { /* PS1-layout */
                arg0->f440 = arg0->f440 & 0xFBFF;
            }
            arg0->f440 = arg0->f440 | 0x900;
            arg0->fB2 = arg0->f6E;
            arg0->f6E = arg0->f6E - step;
            if (arg0->f6E <= 0) {
                if (arg0->f09 != 2 && func_80042208() != 0) {
                    arg0->f440 = arg0->f440 & 0xFFF3;
                    arg0->fB2 = 0;
                    arg0->f6E = 0;
                    step = PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[9]; /* PS1-layout: entry of the table, byte +9 */
                    arg0->f09 = 4;
                    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: halfword store over 0xA, the original stores a halfword */
                } else {
                    arg0->f6E = 1;
                }
            }
            if (*(u16 *)s2 & 8) { /* PS1-layout: read through the sub-record pointer as the original does */
                t = *(u16 *)(s2 + 0xA) + step; /* PS1-layout */
                *(u16 *)(s2 + 0xA) = t; /* PS1-layout */
                if ((*(u32 *)(s2 + 0x18) & 0x20000000) || (s16)t >= PS1_P(u8, *PS1_P(u32, D_8009884C + arg0->f02 * 4))[9]) { /* PS1-layout */
                    func_8001A050(0xA2, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
                    *(u16 *)(s2 + 0xA) = 0; /* PS1-layout */
                }
            } else {
                func_8001A050(0xA0, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
            }
            arg0->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, (StgPos *)((u8 *)arg0 + 0x14)); /* PS1-layout */
        }
    }
    return 1;
}

extern u32 D_801258DC[];

void func_80118CE4(StgRec *arg0) {
    PS1_FN(StgFn, D_801258DC[arg0->f08])(arg0);
}

void func_80118D20(StgRec *r) {
    *(u32 *)&r->pos.z = 0x1000; /* PS1-layout */
    r->f1C = 0;
    r->f20 = 0x1000;
    r->f24 = 0;
    r->f28 = 0x1000;
    r->f2C = 0;
    r->f30 = 0;
    r->f34 = 0;
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f40 = 0x02808080;
    r->f0C = 0;
    r->f0D = 0;
    r->f08 = (u8)(r->f08 + 1);
}

u8 *func_8002D22C(u32, u32);

void func_80118D9C(StgRec *arg0) {
    s32 i;
    s32 moved;
    u8 *p;

    moved = 0;
    i = 0;
    /* f0C/f0D are s8 fields but the original reads them as unsigned bytes (lbu) */
    *((u8 *)arg0 + 0xC) = (u8)(*((u8 *)arg0 + 0xC) + 1); /* PS1-layout */
    *((u8 *)arg0 + 0xD) = (u8)(*((u8 *)arg0 + 0xD) + 4); /* PS1-layout */
    /* p points at a model entry; the bytes at offsets 0, 2, 4 and 6 are read and written in the condition and both arms (tagged per line). */
    do {
        p = func_8002D22C(*(u32 *)((u8 *)arg0 + 0x14), i + 0x10000); /* PS1-layout */
        if (moved != 0 || (i == 0 && p[0] >= 0xA0)) { /* PS1-layout */
            moved = 1;
            p[0] -= 0x1C; /* PS1-layout */
            p[2] -= 0x1C; /* PS1-layout */
            p[4] -= 0x1C; /* PS1-layout */
            p[6] -= 0x1C; /* PS1-layout */
        } else {
            p[0] += 4; /* PS1-layout */
            p[2] += 4; /* PS1-layout */
            p[4] += 4; /* PS1-layout */
            p[6] += 4; /* PS1-layout */
        }
        i++;
    } while (i < 0x20);
}

void func_80118E90(u8 *arg0) {
    func_80031A4C(arg0);
}

extern u32 D_801258E8[];

void func_80118EB0(StgRec *arg0) {
    PS1_FN(StgFn, D_801258E8[arg0->f08])(arg0);
}

/* The record func_801272EC sets up (PS1-layout, offsets in the comments): +0x18 is a MATRIX whose rotation part is five words, +0x44 the PS1 address of a
 * 12-byte table entry (func_8002D22C on the model at +0x14) that receives eight colour words picked by the byte at +3. */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 pad09[3];
    s8 f0C;
    u8 pad0D[7];
    u32 f14;
    u32 m[5];
    u8 pad2C[0x40 - 0x2C];
    u32 f40;
    u32 f44;
} St05Cube;
PS1_LAYOUT(St05Cube, 0x48);
#define CUBE_W(o, n, v) (*PS1_P(u32, (o)->f44 + (n)) = (v))
void func_80118EEC(StgRec *arg0) {
    St05Cube *o = (St05Cube *)arg0;

    o->f00 |= 6;
    func_8002F9C4((u8 *)o, (u8 *)o + 3);
    o->m[0] = 0x1000;
    o->m[1] = 0;
    o->m[2] = 0x1000;
    o->m[3] = 0;
    o->m[4] = 0x1000;
    RotMatrixY((s32)((u32)(s32)o->f0C << 10), (MATRIX *)o->m);
    o->f40 = 0x808080;
    o->f08 = o->f08 + 1;
    o->f44 = PS1_A(func_8002D22C(o->f14, 0x10000));
    switch (o->f03) {
    case 0:
        CUBE_W(o, 0x0, 0xB7D0B7E7);
        CUBE_W(o, 0x4, 0xA0D0A0E7);
        CUBE_W(o, 0xC, 0xA0FFA0E8);
        CUBE_W(o, 0x10, 0xB7FFB7E8);
        CUBE_W(o, 0x18, 0xCFD0CFE7);
        CUBE_W(o, 0x1C, 0xB8D0B8E7);
        CUBE_W(o, 0x24, 0xB8FFB8E8);
        CUBE_W(o, 0x28, 0xCFFFCFE8);
        break;
    case 1:
        CUBE_W(o, 0x0, 0xE7D0E7E7);
        CUBE_W(o, 0x4, 0xD0D0D0E7);
        CUBE_W(o, 0xC, 0xD0FFD0E8);
        CUBE_W(o, 0x10, 0xE7FFE7E8);
        CUBE_W(o, 0x18, 0xFFD0FFE7);
        CUBE_W(o, 0x1C, 0xE8D0E8E7);
        CUBE_W(o, 0x24, 0xE8FFE8E8);
        CUBE_W(o, 0x28, -0x18);
        break;
    case 2:
        CUBE_W(o, 0x0, 0xA7A0A7B7);
        CUBE_W(o, 0x4, 0x90A090B7);
        CUBE_W(o, 0xC, 0x90CF90B8);
        CUBE_W(o, 0x10, 0xA7CFA7B8);
        CUBE_W(o, 0x18, 0xBFA0BFB7);
        CUBE_W(o, 0x1C, 0xA8A0A8B7);
        CUBE_W(o, 0x24, 0xA8CFA8B8);
        CUBE_W(o, 0x28, 0xBFCFBFB8);
        break;
    case 3:
        CUBE_W(o, 0x0, 0x87D087E7);
        CUBE_W(o, 0x4, 0x70D070E7);
        CUBE_W(o, 0xC, 0x70FF70E8);
        CUBE_W(o, 0x10, 0x87FF87E8);
        CUBE_W(o, 0x18, 0x9FD09FE7);
        CUBE_W(o, 0x1C, 0x88D088E7);
        CUBE_W(o, 0x24, 0x88FF88E8);
        CUBE_W(o, 0x28, 0x9FFF9FE8);
        break;
    }
}

s32 func_80048C60(s16 *);
s32 func_8001DA58(u32 arg0);
void func_801191A4(StgRec *arg0) {
    s32 a = func_80048C60((s16 *)&arg0->f38);
    s32 b = func_80048C60(D_800B51C4);

    if (a == b && func_8001DA58(0x7B1) != 0) {
        arg0->f0B = 0x18;
        arg0->f08 = arg0->f08 + 1;
    }
}

extern u8 D_80125904[];
extern u8 D_80125905[];
extern u8 D_80125906[];
extern u8 D_80125907[];

void func_80119210(StgRec *arg0) {
    s32 i;
    s32 k;
    s32 o;
    u8 *e;
    s32 pad[4]; /* unused: the original frame is 16 bytes larger */

    if (arg0->f0B != 0) {
        arg0->f0B--;
        arg0->f1C = 0;
        arg0->f24 = 0;
        *(u32 *)&arg0->pos.z = 0x1000;
        arg0->f20 = 0x1000;
        arg0->f28 = 0x1000;
        *(s16 *)((u8 *)arg0 + 0x20) = (s32)((u32)arg0->f0B << 0xC) / 24; /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)arg0->f0C << 10), (MATRIX *)((u8 *)arg0 + 0x18)); /* PS1-layout */
        i = 0;
        k = 0;
        o = 0;
        do {
            e = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x44)) + o; /* PS1-layout */
            e[1] = e[1] + D_80125904[k]; /* PS1-layout */
            i++;
            e[3] = e[3] + D_80125905[k]; /* PS1-layout */
            o += 0xC;
            e[5] = e[5] + D_80125906[k]; /* PS1-layout */
            e[7] = e[7] + D_80125907[k]; /* PS1-layout */
            k += 4;
        } while (i < 4);
        return;
    }
    arg0->f08++;
}

void func_80119338(StgRec *arg0) {
    s32 temp_s0;

    temp_s0 = func_80048C60((s16 *)&arg0->f38); /* PS1-layout */
    if ((temp_s0 == func_80048C60(D_800B51C4)) && (func_8001DA58(0x7B1U) == 0)) {
        arg0->f0B = 0;
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

void func_801193A4(StgRec *arg0) {
    s32 i;
    s32 k;
    s32 o;
    u8 *e;
    s32 pad[4]; /* unused: the original frame is 16 bytes larger */

    if (arg0->f0B < 0x18U) {
        arg0->f0B++;
        arg0->f1C = 0;
        arg0->f24 = 0;
        *(u32 *)&arg0->pos.z = 0x1000;
        arg0->f20 = 0x1000;
        arg0->f28 = 0x1000;
        *(s16 *)((u8 *)arg0 + 0x20) = (s32)((u32)arg0->f0B << 0xC) / 24; /* PS1-layout */
        RotMatrixY((s32)((u32)(s32)arg0->f0C << 10), (MATRIX *)((u8 *)arg0 + 0x18)); /* PS1-layout */
        i = 0;
        k = 0;
        o = 0;
        do {
            e = PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x44)) + o; /* PS1-layout */
            e[1] = e[1] - D_80125904[k]; /* PS1-layout */
            i++;
            e[3] = e[3] - D_80125905[k]; /* PS1-layout */
            o += 0xC;
            e[5] = e[5] - D_80125906[k]; /* PS1-layout */
            e[7] = e[7] - D_80125907[k]; /* PS1-layout */
            k += 4;
        } while (i < 4);
        return;
    }
    arg0->f08 = 1;
}

void func_801194C8(void) {}

void func_801194D0(void) {}

extern u32 D_80125914[];

void func_801194D8(StgRec *arg0) {
    PS1_FN(StgFn, D_80125914[arg0->f08])(arg0);
}

/* One entry of the table D_80125924 (0x10 bytes, 7 of them): the bytes copied into a new object, its flag word, its position and a halfword. */
typedef struct {
    u8 f0, f1, f2, f3;
    u32 f4;
    u16 f8, fA, fC, fE;
} StgSpawn7;
PS1_LAYOUT(StgSpawn7, 0x10);

extern StgSpawn7 D_80125924[7];
extern u32 D_8012BAAC[7];

void func_80119514(StgRec *arg0) {
    s32 i;
    StgRec *o;
    StgSpawn7 *e;

    switch (arg0->f09) {
    case 0:
        arg0->f09 = arg0->f09 + 1;
        for (i = 0; i < 7; i++) {
            o = (StgRec *)func_80031418();
            if (o != NULL) {
                e = &D_80125924[i];
                D_8012BAAC[i] = PS1_A(o);
                o->f00 = e->f0;
                o->f02 = e->f1;
                o->f04 = e->f2;
                o->f03 = e->f3;
                *(u32 *)((u8 *)o + 0x8) = 0; /* PS1-layout; stored after f03 and before f0C, the order the scheduler needs for the match */
                *(u32 *)((u8 *)o + 0xC) = e->f4; /* PS1-layout */
                *(u8 *)&o->f0C = *(u8 *)&o->f0C | 0x10;
                o->pos.x = e->f8;
                o->pos.y = e->fA;
                o->pos.z = e->fC;
                o->f1C = (u32)(s32)(s16)e->f8 << 16;
                o->f20 = (u32)(s32)(s16)e->fA << 16;
                o->f24 = (u32)(s32)(s16)e->fC << 16;
                o->f54 = 0;
                o->f56 = e->fE; /* f56 before f58: the store order that fills the load delay slots as the original does */
                o->f58 = 0;
                if (i != 5) {
                    *(u32 *)((u8 *)o + 0x328) = 0; /* PS1-layout */
                } else {
                    *(u32 *)((u8 *)o + 0x328) = D_8012BAAC[1]; /* PS1-layout */
                }
            }
        }
        return;
    case 1:
        if (*D_800C4C48 != 0) {
            arg0->f09 = arg0->f09 + 1;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
            return;
        }
        return;
    case 2:
        if (*D_800C4C48 == 0) {
            arg0->f09 = 0;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_801196E8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_801197D0);

void func_8001D854(u8);
void func_8001DA8C(u32);
void func_80031A4C(u8 *arg0);
extern s16 D_800AD146;

void func_80119AF8(StgRec *arg0) {
    s32 temp_v0;

    if (arg0->f09 == 0) {
        D_800AD146 = 0x7F;
        func_8001D854(0x10);
        *(s32 *)&arg0->pos = 0x12C;
        arg0->f09 = (u8) (arg0->f09 + 1);
        return;
    }
    temp_v0 = *(s32 *)&arg0->pos - 1;
    *(s32 *)&arg0->pos = temp_v0;
    if (temp_v0 == 0) {
        func_8001DA8C(0x628U);
        func_80031A4C((u8 *)arg0);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_80119B78);

void func_8005D4D4(void);
void func_8005D4E8(void);
extern u16 D_8012BAA0;
extern u8 D_8012BAA4;

s32 func_80119C8C(StgRec *r) {
    u32 sp10[3];
    s16 any; /* a halfword flag: the plain s32 makes cc1 copy it to v0 before the final test */
    s16 cnt;
    s16 total;
    s16 i; /* halfword loop indices and counters: the asm re-extends them (sll/sra 16) at each use */
    s16 k;
    StgRec *o;

    any = 0;
    cnt = 0;
    total = 0;
    i = 0;
    r->f0F = 0;
    do {
        k = i;
        if ((D_8012BAA0 >> k) & 1) {
            o = PS1_P(StgRec, D_8012BAAC[k]);
            if (o->f32C & 0x400) {
                total++;
                cnt++;
                r->f0F |= 1 << k;
                sp10[k] = 0;
            } else {
                any = 1;
                sp10[k] = o->f80;
            }
        } else {
            sp10[k] = 0;
        }
        i++;
    } while (i < 3);
    if (cnt < 2) {
        for (i = 3; i < 7; i++) {
            if ((D_8012BAA0 >> i) & 1) {
                o = PS1_P(StgRec, D_8012BAAC[i]);
                if (*(u16 *)((u8 *)o + 8) /* PS1-layout */ != 4) {
                    total++;
                }
            }
        }
        if (total < 4) {
            if (total == 3) {
                k = sp10[0] <= sp10[1];
                if (sp10[k] < sp10[2]) {
                    k = 2;
                }
                r->f0F |= 1 << k;
            } else {
                k = sp10[0] >= sp10[1];
                if (sp10[k] > sp10[2]) {
                    k = 2;
                }
                r->f0F = (1 << k) ^ 7;
            }
        }
    }
    if (any != 0) {
        func_8005D4D4();
    } else {
        func_8005D4E8();
    }
    return D_8012BAA4 >= 0x12;
}

extern u32 D_80125A5C[];

void func_80119EC0(StgRec *arg0) {
    PS1_FN(StgFn, D_80125A5C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_80119EFC);

void func_8011A204(StgRec *);
void func_8011A2B4(StgRec *);
void func_8011ABA8(StgRec *);
void func_8011A114(StgRec *arg0) {
    func_8011A204(arg0);
    func_8011A2B4(arg0);
    func_8011ABA8(arg0);
}

extern s16 D_80125A04[][4];
extern u32 D_8012BAC8[];

void func_8011A14C(StgRec *r) {
    s16 i;

    for (i = 0; i < D_80125A04[r->f03][0]; i++) {
        func_800318D8(PS1_P(u8, D_8012BAC8[i]));
    }
    func_80031A4C((u8 *)r);
}

void func_8011A1FC(void) {}

extern u8 D_8012BB08[];

void func_8011A204(StgRec *r) {
    s16 i;
    u32 w;

    w = 0;
    for (i = 0; i < D_80125A04[r->f03][0]; i++) {
        if ((i & 3) == 0) {
            w = *(u32 *)((u8 *)r + 0x14 + (i >> 2) * 4) /* PS1-layout */;
            D_8012BB08[i] = w;
        } else {
            D_8012BB08[i] = w >> ((i & 3) * 8);
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011A2B4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011A59C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011A7D8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011AA10);

extern u8 D_8009CF88[];
void func_8011AC6C(StgRec *);

void func_8011ABA8(StgRec *r) {
    s16 i;

    for (i = 0; i < D_80125A04[r->f03][0]; i++) {
        func_8011AC6C((StgRec *)(D_8009CF88 + D_8012BB08[i] * 0x10C)); /* PS1-layout: 0x10C-byte slots */
    }
}

void func_8011AC6C(StgRec *arg0) {
    u8 a = PS1_P(u8, arg0->fCC + arg0->fDA * 8)[2]; /* PS1-layout */
    u8 f = arg0->fDB;
    u32 m = a & 0xE0;

    if (f & 0x20) {
        return;
    }
    if (f & 0x10) {
        arg0->fDC = 0;
        if (arg0->f44 != 0) {
            return;
        }
        if (a & 0x80) {
            arg0->fDB |= 0x60;
            if ((u8) m == 0x80) {
                *(s16 *)&arg0->fE8 = 0xF;
            } else if ((u8) m == 0xA0) {
                *(s16 *)&arg0->fE8 = 0x1E;
            } else {
                *(s16 *)&arg0->fE8 = 0xF0;
            }
        } else {
            arg0->fDB |= 0x20;
        }
        arg0->f4C = 0;
    } else if (!(f & 2)) {
        s32 v;

        if (f & 1) {
            v = 0x140;
        } else {
            v = PS1_P(u8, arg0->fD0 + arg0->f0D * 8)[2] << 4; /* PS1-layout */
        }
        arg0->fDC = v;
    }
}

extern u32 D_80125A6C[];

void func_8011AD50(StgRec *arg0) {
    PS1_FN(StgFn, D_80125A6C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011AD8C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011ADD0);

extern u32 D_80125A74[];

void func_8011AFD0(StgRec *arg0) {
    PS1_FN(StgFn, D_80125A74[arg0->f08])(arg0);
}

u8 *func_80031734(void);
extern u32 D_8012BB20[];
extern s32 D_8012BB3C[];
extern s16 D_80125A80[];
s32 func_80037C14(s32);

void func_8011B00C(StgRec *arg0) {
    u8 *rec;
    StgFx *fx;
    s32 i;
    s32 *dist;
    s16 *pos;
    u8 next;

    if (func_8001DA58(0x640) == 0) {
        rec = func_80031734();
        if (rec != NULL) {
            /* PS1-layout: rec[0], rec[2..4] and the word at 0xC of the pool record */
            rec[0] = 1;
            rec[2] = 0x13;
            rec[4] = 0; /* matching form: byte 4 is cleared before byte 3 (forward order changes two lines) */
            rec[3] = 0;
            *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
            arg0->f1C = PS1_A(rec);
        }
        rec = func_80031518();
        if (rec != NULL) {
            /* PS1-layout: rec[0], rec[2], rec[3] and the word at 0xC of the pool record */
            rec[0] = 1;
            rec[2] = 0xF;
            rec[3] = 0;
            *(u32 *)(rec + 0xC) = 0; /* PS1-layout */
        }
        i = 0;
        do {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                D_8012BB20[i] = PS1_A(fx);
                fx->kind = 1; /* kind before f2: the store order keeps the constant 1 in a register */
                fx->f2 = 0xC;
                fx->f3 = 0;
                fx->f0C = 0;
                fx->f0D = 0;
                fx->f0E = i;
                fx->f0F = 0;
                fx->f09 = 6 - i * 2;
                fx->f0A = 0;
            }
            i++;
        } while (i < 6);
        i = 0;
        dist = D_8012BB3C;
        pos = D_80125A80;
        do {
            *dist = func_80037C14(func_80048C60(pos));
            dist++;
            i++;
            pos += 4;
        } while (i < 7);
        arg0->f09 = 0;
        next = arg0->f08 + 1;
    } else {
        next = 2;
    }
    arg0->f08 = next;
}

s32 func_8011B444(void);
void func_8011B4E0(s32 arg0);

void func_8011B164(StgRec *arg0) {
    s32 temp_v0;

    temp_v0 = func_8011B444();
    func_8011B4E0(temp_v0);
    if (arg0->f09 == 0) {
        if (*D_800C4C48 == 0) {
            if (func_8001DA58(0x627) != 0 && func_8001DA58(0x622) == 0 && func_80042208() != 0) {
                func_8001DA8C(0x621);
                func_8001DA8C(0x622);
                return;
            }
            if (temp_v0 < 0x7E && func_8001DA58(0x623) == 0 && func_8001DA58(0x624) == 0 && func_8001DA58(0x625) == 0 && func_80042208() != 0) {
                func_8001DA8C(0x621);
                func_8001DA8C(0x623);
                return;
            }
            if (temp_v0 < 0x3F && func_8001DA58(0x623) != 0 && func_8001DA58(0x624) == 0 && func_8001DA58(0x625) == 0 && func_80042208() != 0) {
                func_8001DA8C(0x621);
                func_8001DA8C(0x624);
                return;
            }
            if (temp_v0 == 0 && func_8001DA58(0x623) != 0 && func_8001DA58(0x624) != 0 && func_8001DA58(0x625) == 0 && func_80042208() != 0) {
                func_8001DA8C(0x621);
                func_8001DA8C(0x625);
                if (func_8001DA58(0x629) == 0) {
                    func_8001DA8C(0x629);
                }
            } else if (func_8001DA58(0x628) != 0 && func_8001DA58(0x626) == 0 && func_80042208() != 0) {
                func_8001DA8C(0x621);
                func_8001DA8C(0x626);
                arg0->f09 = arg0->f09 + 1;
            }
        }
    } else {
        if (func_8001DA58(0x629) == 0 && temp_v0 == 0) {
            func_8001DA8C(0x629);
        }
        if (func_8001DA58(0x640) != 0) {
            func_8001D854(0x10);
            arg0->f09 = 0;
            arg0->f08 = arg0->f08 + 1;
        }
    }
}

void func_80031988(u8 *);
void func_800319F4(u8 *);

void func_8011B3E0(StgRec *h) {
    u32 *var_s0;
    u32 temp_a0;
    s32 var_s1;

    var_s1 = 0;
    var_s0 = D_8012BB20;
    do {
        temp_a0 = *var_s0;
        var_s0 += 1;
        var_s1 += 1;
        func_80031988(PS1_P(u8, temp_a0));
    } while (var_s1 < 6);
    func_800319F4((u8 *)h);
}


s32 func_8011B444(void) {
    s32 i = 0;
    s32 best = 0xBB;
    s32 d;
    s32 *last = D_8012BB3C;
    s16 *pos = D_80125A80;

    do {
        d = func_80037C14(func_80048C60(pos));
        if ((d < *last) && (d < best)) {
            best = d;
        }
        *last = d;
        last++;
        i++;
        pos += 4;
    } while (i < 7);
    return best;
}

extern u32 D_8012BB24;
extern u32 D_8012BB28;
extern u32 D_8012BB2C;
extern u32 D_8012BB30;
extern u32 D_8012BB34;

void func_8011B4E0(s32 arg0) {
    s32 i;

    if (arg0 < 0x9C) {
        PS1_P(StgRec, D_8012BB20[0])->f0F = 1;
    }
    if (arg0 < 0x7D) {
        PS1_P(StgRec, D_8012BB24)->f0F = 1;
    }
    if (arg0 < 0x5E) {
        PS1_P(StgRec, D_8012BB28)->f0F = 1;
    }
    if (arg0 < 0x3E) {
        PS1_P(StgRec, D_8012BB2C)->f0F = 1;
    }
    if (arg0 < 0x1F) {
        PS1_P(StgRec, D_8012BB30)->f0F = 1;
    }
    if (arg0 == 0) {
        PS1_P(StgRec, D_8012BB34)->f0F = 1;
        for (i = 0; i < 6; i++) {
            *(u16 *)((u8 *)PS1_P(u8, D_8012BB20[i]) + 0x26) = 1;
        }
    }
}

extern u32 D_8012B22C[];

void func_8011B5B4(StgRec *arg0) {
    PS1_FN(StgFn, D_8012B22C[arg0->f08])(arg0);
}

extern u8 D_8012B0D8[];
extern u8 D_8012B0DA[];
extern u8 D_8012B0DC[];
extern u8 D_8012B0E8[];
extern u8 D_8012B0F4[];
extern u8 D_8012B0F8[];
extern u32 D_8012B20C[];
void func_8011BF08(u8 *arg0);

void func_8011B5F0(StgRec *arg0) {
    SVECTOR sv;
    VECTOR dir;
    VECTOR out;
    u16 tv;
    s32 m; /* the sign-extended copy of tv, a separate s32 local: an s16 local gets another register */
    s32 pad[8]; /* unused: the original frame is 0x20 bytes larger */

    *(u32 *)((u8 *)arg0 + 0xBC) = 0; /* PS1-layout */
    arg0->fC0 = 0;
    arg0->fC4 = 0;
    *(u32 *)((u8 *)arg0 + 0xC8) = 0; /* PS1-layout */
    arg0->f00 |= 6;
    arg0->f78 = PS1_A(D_8012B0E8) + arg0->f03 * 0x2C;
    sv.vx = 0;
    sv.vy = 0;
    sv.vz = -0x1000;
    ApplyMatrix((MATRIX *)((u8 *)arg0 + 0x8C) /* PS1-layout */, &sv, &out);
    VectorNormal(&out, &dir);
    sv.vx = dir.vx;
    sv.vy = dir.vy;
    sv.vz = dir.vz;
    PS1_RESIDUE(sv.pad); /* the copy below takes all eight bytes: the original leaves the fourth halfword as stack residue */
    *(SVECTOR *)((u8 *)arg0 + 0xCC) = sv; /* PS1-layout */
    tv = *(u16 *)(D_8012B0DA + arg0->f03 * 0x2C);
    arg0->f6E = tv;
    m = (s16)tv;
    arg0->f44 = (sv.vx * m) >> 4;
    arg0->f46 = (sv.vy * m) >> 4;
    arg0->f48 = (sv.vz * m) >> 4;
    m = *(s16 *)(D_8012B0DC + arg0->f03 * 0x2C);
    arg0->f4C = (sv.vx * m) >> 4;
    arg0->f4E = (sv.vy * m) >> 4;
    arg0->f50 = (sv.vz * m) >> 4;
    arg0->f02 = D_8012B0D8[arg0->f03 * 0x2C];
    func_8002F9C4((u8 *)arg0, PS1_P(u8, PS1_A(D_8012B0E8) - 0xF + arg0->f03 * 0x2C)); /* PS1-layout: D_8012B0E8 - 0xF is D_8012B0D8 + 1, byte +1 of the 0x2C-byte descriptor rows that start at D_8012B0D8 */
    *(u16 *)((u8 *)arg0 + 0xAC) = arg0->pos.x; /* PS1-layout */
    arg0->fAE = arg0->pos.y;
    arg0->fB0 = arg0->pos.z;
    arg0->f1C = (u32)(s32)arg0->pos.x << 0x10; /* store order kept for the match (the halfword copies first) */
    arg0->f02 = 0;
    arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
    arg0->f24 = (u32)(s32)arg0->pos.z << 0x10;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    /* each slot is copied from the one before it, not all from arg0->pos: that changes 12 lines */
    *(StgPos *)((u8 *)arg0 + 0xD4) = arg0->pos; /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xDC) = *(StgPos *)((u8 *)arg0 + 0xD4); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xE4) = *(StgPos *)((u8 *)arg0 + 0xDC); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0xEC) = *(StgPos *)((u8 *)arg0 + 0xE4); /* PS1-layout */
    arg0->fB4 = 0x808080;
    arg0->f08 = arg0->f08 + 1;
    arg0->f0B = D_8012B0F8[arg0->f03 * 0x2C];
    func_8011BF08((u8 *)arg0);
    PS1_FN(StgFn, D_8012B20C[D_8012B0F4[arg0->f03 * 0x2C]])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011B998);

void func_8011BE10(void) {}

void func_8011BE18(StgRec *arg0) {
    func_8001A050(0x144, &arg0->pos);
}

void func_8011BE3C(StgRec *arg0) {
    arg0->f0C = 0xA;
    func_8001A050(0x141, &arg0->pos);
}

void func_8011BE6C(void) {}

void func_8011BE74(StgRec *arg0) {
    if (arg0->f0C != 0) {
        if (arg0->f0C == 1) {
            func_8001A050(0x142, &arg0->pos);
        }
        arg0->f0C--;
    }
}

void func_8011BEC8(void *arg0) {
    func_8011C060(arg0);
}

void func_8011BEE8(void *arg0) {
    func_8011C060(arg0);
}

extern u8 D_8012B0F7[];
extern u8 D_8012B0F9[];

void func_8011BF08(u8 *arg0) {
    func_800341BC(arg0 + 0x14, D_8012B0F7[arg0[3] * 0x2C], 0, 0x8000, arg0[1], arg0 + 0xC4, D_8012B0F9[arg0[3] * 0x2C] | 0x040A0000, 0, 0x80);
    *(u32 *)(arg0 + 0xC4) = 0; /* PS1-layout */
}

void func_8011BFB0(StgRec *arg0) {
    SVECTOR sp10;
    VECTOR sp18;
    MATRIX *temp_s1;
    s16 temp_s0;
    s16 temp_s2;

    temp_s2 = arg0->f44;
    temp_s0 = arg0->f48;
    sp10.vx = ratan2(arg0->f46, SquareRoot0((temp_s2 * temp_s2) + (temp_s0 * temp_s0)));
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    sp10.vy = ratan2(temp_s2, temp_s0) + 0x800;
    sp10.vz = 0;
    sp18.vz = 0x200;
    sp18.vy = 0x200;
    sp18.vx = 0x200;
    RotMatrixYXZ(&sp10, temp_s1);
    ScaleMatrix(temp_s1, &sp18);
}

void func_8011C060(void *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f38.x = ((StgMove *)arg0)->pos.x;
        fx->f38.y = ((StgMove *)arg0)->pos.y;
        fx->f38.z = ((StgMove *)arg0)->pos.z;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011C0CC);

extern u32 D_8012B674[];

void func_8011C1AC(StgRec *arg0) {
    PS1_FN(StgFn, D_8012B674[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011C1E8);

s32 func_8004920C(s16 *);
void func_8011CEB4(StgRec *, s32);
typedef void StgFnPA(StgRec *, u32);
extern u32 D_8012B684[];

void func_8011C478(StgRec *arg0) {
    VECTOR scale;
    MATRIX *temp_s1;
    u32 temp_a1;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    fx = ((StgMove *)arg0)->fix.x;
    fy = ((StgMove *)arg0)->fix.y;
    fz = ((StgMove *)arg0)->fix.z;
    temp_a1 = arg0->f28;
    ((StgMove *)arg0)->fix2.x = fx;
    ((StgMove *)arg0)->fix2.y = fy;
    ((StgMove *)arg0)->fix2.z = fz;
    arg0->f40 = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54); /* PS1-layout */
    arg0->f58 = 0;
    arg0->f54 = 0;
    PS1_FN(StgFnPA, D_8012B684[arg0->f09])(arg0, temp_a1);
    ((StgMove *)arg0)->pos.y = func_8004920C((s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout */
    func_8011CEB4(arg0, 0x100);
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    ((StgMove *)arg0)->fix.y = (s32)((u32)((StgMove *)arg0)->pos.y << 16);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s1); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s1, &scale);
    func_80051B68((u8 *)arg0, 1, -1, 0x01000008U);
}

void func_8011C5B8(u8 *arg0) {
    func_800318D8(arg0);
}

void func_8011C5D8(void) {}

void func_8011CFE8(void);
void func_8011C5E0(StgRec *arg0, u32 arg1) {
    func_8011CFE8();
    arg0->f09 = (u8) (arg0->f09 + 1);
}

void func_8011CBE4(u8 *);
s32 func_8011C890(u8 *);
void func_8011CA58(u8 *);
void func_8011C618(StgRec *arg0, u32 arg1) {
    func_8011CBE4((u8 *)arg0);
    if (((u32)func_8011C890((u8 *)arg0) << 0x10) == 0) {
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        return;
    }
    *((u8 *)arg0 + 0x9) /* PS1-layout */ = 2;
    *(u16 *)((u8 *)arg0 + 0xDE) /* PS1-layout */ = (u16)(*(u16 *)((u8 *)arg0 + 0xDE) /* PS1-layout */ + ((s32)(arg0->f44 * 3) >> 5));
    func_8011CA58((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011C694);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011C890);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011CA58);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011CBE4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011CEB4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011CFE8);

void func_80051BAC(u8 *);
extern u32 D_8012B6C0[];

void func_8011D18C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u16 sp28[4];

    PS1_FN(StgFn, D_8012B6C0[arg0->f08])(arg0);
    if (!(arg0->f03 & 1)) {
        arg0->f0F++;
    }
    if (*(s8 *)&arg0->f0F == 6) {
        arg0->f0F = 0;
    }
    sp28[0] = *(u16 *)((u8 *)arg0 + 0x90); /* PS1-layout */
    sp28[1] = *(u16 *)((u8 *)arg0 + 0x92); /* PS1-layout */
    sp28[2] = *(u16 *)((u8 *)arg0 + 0x94); /* PS1-layout */
    PS1_RESIDUE(sp28[3]); /* Original PS1 stack residue; zero on the host. */
    if (!(arg0->f03 & 1)) {
        /* the call is in each arm: one hoisted call takes other registers */
        if (arg0->state != 0) {
            func_800341BC((u8 *)sp28, 0x20, 0, 0x4000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        } else {
            func_800341BC((u8 *)sp28, 0x20, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x9C /* PS1-layout */, 0x08000000, 0, 0x80);
        }
        func_80051BAC((u8 *)arg0);
    }
    func_8002C8CC((u8 *)arg0, 0x3C, 0x200, 0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011D2B4);

/* Two tables of 4-byte rows (halfword pairs, f0F rows each; PS1-layout: D_8012B692 and D_8012B6AA are the second column of D_8012B690 and
 * D_8012B6A8, named apart because the original code addresses them as separate symbols: the index f0F * 2 walks the rows of the real table). */
extern u16 D_8012B690[];
extern u16 D_8012B692[];
extern u16 D_8012B6A8[];
extern u16 D_8012B6AA[];
void func_8011DF9C(StgRec *arg0, StgFx *arg1);
extern s16 D_800B5206[];
s32 func_8011DC0C(StgRec *arg0);
void func_8011DEA8(StgRec *arg0);

/* Per-frame step of a moving stage object (its kind is not known). f9C is the word of contact flags the collision code sets; it is cleared here every frame. With bit 0x20000000
 * the object gets a velocity (f44, f46 = -0x1000, f48) from the player's heading D_800B5206 (-rsin and -rcos scaled by 2^5 / 2^4) and state 1. The flags 0x1A000000 (state 0) or
 * 0x1C000000 (other states), or a nonzero f7C while f03 bit 0 is clear, end the object: func_8011DF9C(rec, ...) is called with the object func_80031618 returns (when there is one), f00
 * is cleared and the record is released (func_800318D8). Otherwise it saves the fixed-point position and position (fix2, pos2), picks the two bytes at +0x96 and +0x97 from a table
 * (D_8012B690/92, or D_8012B6A8/AA with f03 bit 7), runs func_8011DEA8 and func_80030150 on both copies, and ends the object by f08 = 3 when func_8011DC0C reports a hit
 * or the counter f0C (a frame count) reaches 0x96; the last stores copy the position to +0x90..+0x94 with y lowered by 0x10. */
void func_8011D4AC(StgRec *rec) {
    u32 contact = rec->f9C;
    StgFx *effect;
    s32 pad[6]; /* unused: the original frame is 0x10 bytes larger than the locals need */

    if (contact & 0x20000000) {
        rec->f44 = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        rec->f46 = -0x1000;
        rec->f48 = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        rec->state = 1;
        rec->f9C = 0;
    } else if (rec->state == 0) {
        if (contact & 0x1A000000) {
            goto kill;
        }
    } else if (contact & 0x1C000000) {
        if (rec->state != 0) { /* both arms go to kill: the test is only there for the branch layout (permuter) */
            goto kill;
        } else {
            goto kill;
        }
    }
    rec->f9C = 0;
    if (!(rec->f03 & 1)) {
        if (rec->f7C != 0) {
kill:
            rec->f9C = 0;
            effect = (StgFx *)func_80031618();
            if (effect != NULL) {
                func_8011DF9C(rec, effect);
            }
            rec->f00 = 0;
            func_800318D8((u8 *)rec);
            return;
        }
    } else {
        rec->f7C = 0;
    }
    ((StgMove *)rec)->fix2 = ((StgMove *)rec)->fix;
    ((StgMove *)rec)->pos2 = ((StgMove *)rec)->pos;
    rec->f8C = 0x2C808080;
    if (rec->f03 & 0x80) {
        *(u8 *)((u8 *)rec + 0x96) = D_8012B6A8[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *(u8 *)((u8 *)rec + 0x97) = D_8012B6AA[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    } else {
        *(u8 *)((u8 *)rec + 0x96) = D_8012B690[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
        *(u8 *)((u8 *)rec + 0x97) = D_8012B692[*(s8 *)&rec->f0F * 2]; /* PS1-layout */
    }
    func_8011DEA8(rec);
    func_80030150((s32 *)&((StgMove *)rec)->fix2, (s16 *)&((StgMove *)rec)->pos2);
    func_80030150((s32 *)&((StgMove *)rec)->fix, (s16 *)&((StgMove *)rec)->pos);
    if ((s16)func_8011DC0C(rec) != 0) {
        rec->f08 = 3;
        rec->f0D = 0;
    }
    if ((u8)rec->f0C >= 0x96) {
        rec->f08 = 3;
        rec->f0D = 0;
    } else {
        rec->f0C++;
    }
    *(u16 *)((u8 *)rec + 0x90) = ((StgMove *)rec)->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x92) = ((StgMove *)rec)->pos.y - 0x10; /* PS1-layout */
    *(u8 *)((u8 *)rec + 0x76) = 0; /* PS1-layout */
    *(u16 *)((u8 *)rec + 0x94) = ((StgMove *)rec)->pos.z; /* PS1-layout */
}

void func_8011D720(StgRec *arg0) {
    u16 x;
    u16 y;
    u16 z;
    StgFx *fx;
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the locals need */

    x = *(u16 *)((u8 *)arg0 + 0x1E); /* PS1-layout */
    y = *(u16 *)((u8 *)arg0 + 0x22); /* PS1-layout */
    z = *(u16 *)((u8 *)arg0 + 0x26); /* PS1-layout */
    arg0->f88 = 0x3D48000E;
    arg0->f8C = 0x2C808080;
    arg0->pos.x = x;
    *(u16 *)((u8 *)arg0 + 0x90) = x; /* PS1-layout */
    arg0->pos.y = y;
    *(u16 *)((u8 *)arg0 + 0x92) = y; /* PS1-layout */
    arg0->pos.z = z;
    *(u16 *)((u8 *)arg0 + 0x94) = z; /* PS1-layout */
    if (arg0->f03 & 0x80) {
        *(u8 *)((u8 *)arg0 + 0x96) = D_8012B6A8[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *(u8 *)((u8 *)arg0 + 0x97) = D_8012B6AA[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    } else {
        *(u8 *)((u8 *)arg0 + 0x96) = D_8012B690[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *(u8 *)((u8 *)arg0 + 0x97) = D_8012B692[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        func_8011DF9C(arg0, fx);
    }
    arg0->f00 = 0;
    func_800318D8((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011D82C);

void func_8011DAC0(StgRec *arg0) {
    s32 pad[4]; /* unused: the original frame is 0x10 bytes larger than the locals need */

    arg0->f88 = 0x3D48000E;
    arg0->f8C = 0x2C808080;
    arg0->f7C = 0;
    *(u8 *)((u8 *)arg0 + 0x76) = 0; /* PS1-layout */
    func_80030150((s32 *)&((StgMove *)arg0)->fix, (s16 *)&((StgMove *)arg0)->pos);
    *(u16 *)((u8 *)arg0 + 0x90) = ((StgMove *)arg0)->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x92) = ((StgMove *)arg0)->pos.y - 0x10; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x94) = ((StgMove *)arg0)->pos.z; /* PS1-layout */
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    if (arg0->f03 & 0x80) {
        *(u8 *)((u8 *)arg0 + 0x96) = D_8012B6A8[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *(u8 *)((u8 *)arg0 + 0x97) = D_8012B6AA[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    } else {
        *(u8 *)((u8 *)arg0 + 0x96) = D_8012B690[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *(u8 *)((u8 *)arg0 + 0x97) = D_8012B692[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20; /* PS1-layout */
    arg0->f00 |= 2;
}

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
PS1_LAYOUT(StgBlk52, 0x34);
s32 func_8004B414(u8 *);
extern s8 Game_stage[];
void func_8011DFF4(StgRec *, StgFx *);
s32 func_8011DC0C(StgRec *arg0) {
    s32 ret = 0;
    s32 hit = func_8004B414((u8 *)arg0);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (arg0->f46 >= 0 ? arg0->f46 <= 0xA00 : -arg0->f46 <= 0xA00) {
                ret = 1;
                arg0->f44 = 0;
                arg0->f46 = 0;
                arg0->f48 = 0;
                arg0->f4C = 0;
                arg0->f4E = 0;
                arg0->f50 = 0;
            } else {
                s32 t = arg0->f46 * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                arg0->f46 = r;
                arg0->f44 = arg0->f44 >> 1;
                arg0->f48 = arg0->f48 >> 1;
            }
            if (Game_stage[0] == 0xB && arg0->pos.y == -1) {
                func_80031930((u8 *)arg0);
                func_8001A050(0x102, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
                func_8011DFF4(arg0, fx);
            } else {
                func_8001A050(0xB3, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == 0xB && arg0->pos.y == -1)) {
                func_8001A050(0xB3, &arg0->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((SVECTOR *)((u8 *)arg0 + 0x44), hit); /* PS1-layout */
    }
    return ret;
}

void func_8011DEA8(StgRec *arg0) {
    arg0->f44 += arg0->f4C;
    arg0->f46 += arg0->f4E;
    arg0->f48 += arg0->f50;
    if (arg0->f44 < -0x6000) {
        arg0->f44 = -0x6000;
    } else if (arg0->f44 > 0x6000) {
        arg0->f44 = 0x6000;
    }
    if (arg0->f46 < -0x6000) {
        arg0->f46 = -0x6000;
    } else if (arg0->f46 > 0x6000) {
        arg0->f46 = 0x6000;
    }
    if (arg0->f48 < -0x6000) {
        arg0->f48 = -0x6000;
    } else if (arg0->f48 > 0x6000) {
        arg0->f48 = 0x6000;
    }
    arg0->f1C += (u32)arg0->f44 << 8;
    arg0->f20 += (u32)arg0->f46 << 8;
    arg0->f24 += (u32)arg0->f48 << 8;
    arg0->pos.x = arg0->pos.x;
    arg0->pos.y = arg0->pos.y;
    arg0->pos.z = arg0->pos.z;
}

void func_8011DF9C(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_8011DFF4(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

extern u32 D_8012B6D4[];

void func_8011E030(ObjHdr *obj) {
    StgRec *arg0 = (StgRec *)obj;
    VECTOR scale;
    MATRIX *temp_s1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    arg0->fBE = rand();
    PS1_FN(StgFn, D_8012B6D4[arg0->f08])(arg0);
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s1); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s1, &scale);
    func_80051B68((u8 *)arg0, 1, -1, 0x01000008);
}

extern u8 D_8012B6E8[];

void func_8011E128(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    s32 sp10[3];
    u8 *temp_s1;

    *(Bytes8 *)(arg0 + 0xAC) = *(Bytes8 *)(arg0 + 0x14); /* PS1-layout */
    *(s32 *)(arg0 + 0x54) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0x58) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0x44) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0x48) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0x64) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0x70) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0x74) = 0; /* PS1-layout */
    *(s16 *)(arg0 + 0x54) = 0; /* PS1-layout */
    *(s16 *)(arg0 + 0x58) = 0; /* PS1-layout */
    arg0[0] |= 4;
    *(s16 *)(arg0 + 0x56) = (s16)((arg0[0xC] << 9) & 0xE00); /* PS1-layout */
    func_8002F9C4(arg0, NULL);
    temp_s1 = arg0 + 0x8C;
    *(s16 *)(arg0 + 0xBC) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0xC0) = 0; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)(arg0 + 0x54), (MATRIX *)temp_s1);
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)temp_s1, (VECTOR *)sp10);
    *(s16 *)(arg0 + 0x6E) = 0x400; /* PS1-layout */
    *(s32 *)(arg0 + 0x78) = (s32)PS1_A(D_8012B6E8); /* PS1-layout */
    *(s32 *)(arg0 + 0x10) = 0; /* PS1-layout */
    arg0[0x8] = 1;
    arg0[0x9] = 0;
    *(s16 *)(arg0 + 0xA) = 0; /* PS1-layout */
    *(s32 *)(arg0 + 0xB4) = 0x808080; /* PS1-layout */
}

extern u32 D_8012B6E0[];

void func_8011E228(StgRec *r) {
    if (func_8001DA58(4U) != 0) {
        r->f00 |= 2;
    }
    PS1_FN(StgFn, D_8012B6E0[r->f09])(r);
    *(Bytes8 *)((u8 *)r + 0xAC) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
    if (*(u16 *)&r->fBC & 1) {
        r->f09 = 0;
        *(u16 *)&r->state = 0;
        *(u16 *)&r->fBC &= 0xFFFE;
    }
}

void func_8011E2D8(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

void func_8011E2F8(StgRec *r) {
    u16 *p = (u16 *)((u8 *)r + 0xBC); /* PS1-layout */
    u16 n;

    switch (r->state) {
    case 0:
        r->state = 1;
        p[2] = 0x1E;
        r->f44 = 0;
        r->f46 = 0;
        r->f48 = 0;
        /* fallthrough */
    case 1:
        n = p[2] - 1;
        p[2] = n;
        if ((s32)((u32)n << 16) < 0) {
            p[0] |= 1;
        }
        return;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011E36C);

extern u32 D_8012B7CC[];

void func_8011E75C(ObjHdr *h) {
    StgRec *r = (StgRec *)h;

    r->fB4 = 0x808080;
    PS1_FN(StgFn2, D_8012B7CC[r->f08])(r, (s32 *)((u8 *)r + 0xCC) /* PS1-layout */);
    func_800341BC((u8 *)r + 0x14 /* PS1-layout */, 0x200, 0, 0x8000, r->f01, (u8 *)r + 0xDC /* PS1-layout */, 0x04880000, 0, 0x80);
    *(u32 *)((u8 *)r + 0xDC) = 0; /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011E7E8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011EA08);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011ED24);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011EEBC);

extern u16 D_8012B7E4[];
extern VECTOR D_80100474;

void func_8011F1B4(StgRec *arg0) {
    VECTOR scale;
    MATRIX *temp_s0;

    scale = D_80100474;
    if (arg0->state != 0) {
        arg0->f58 = D_8012B7E4[(u8)((u8)arg0->f0D % 36)];
        arg0->f0D = (u8)arg0->f0D + 1;
    }
    temp_s0 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    arg0->f8C = 0x1000;
    arg0->f90 = 0;
    arg0->f94 = 0x1000;
    arg0->f98 = 0;
    arg0->f9C = 0x1000;
    arg0->fA0 = 0;
    *(s32 *)((u8 *)arg0 + 0xA4) = 0; /* PS1-layout */
    arg0->fA8 = 0;
    ScaleMatrix(temp_s0, &scale);
    RotMatrixY(arg0->f56, temp_s0);
    RotMatrixZ(arg0->f58, temp_s0);
}

extern u32 D_8012B82C[];

void func_8011F2B0(StgRec *arg0) {
    PS1_FN(StgFn, D_8012B82C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011F2EC);

void func_8011F3DC(StgRec *arg0) {
    StgMove *src = PS1_P(StgMove, D_800C4C6C[0]);
    ((StgMove *)arg0)->pos = src->pos;
    ((StgMove *)arg0)->fix = src->fix;
    ((StgMove *)arg0)->rot.z = 0;
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
}

/* Four words (0x1C..0x2B of the record). */
typedef struct {
    u32 w0, w1, w2, w3;
} StgQuad;
PS1_LAYOUT(StgQuad, 0x10);
void func_8011F454(StgRec *arg0) {
    StgMove *src = PS1_P(StgMove, D_800C4C6C[0]);
    u8 *s = (u8 *)src;
    u16 v;

    ((StgMove *)arg0)->pos = src->pos;
    *(StgQuad *)((u8 *)arg0 + 0x1C) = *(StgQuad *)((u8 *)s + 0x1C); /* PS1-layout */
    arg0->f0C = (s8)((u8)arg0->f0C ^ 1);
    *(StgPos *)((u8 *)arg0 + 0xAC) = ((StgMove *)arg0)->pos; /* PS1-layout */
    if (arg0->f0C & 1) {
        v = *(u16 *)((u8 *)arg0 + 0xAC) /* PS1-layout */ + 8;
    } else {
        v = *(u16 *)((u8 *)arg0 + 0xAC) /* PS1-layout */ - 8;
    }
    *(u16 *)((u8 *)arg0 + 0xAC) /* PS1-layout */ = v;
}

extern u32 D_8012B848[];

void func_8011F504(StgFx *arg0) {
    PS1_FN(StgFn, D_8012B848[arg0->f3])((StgRec *)arg0); /* the same record seen as an effect (its kind byte) */
}

extern u32 D_8012B850[];

void func_8011F540(StgRec *arg0) {
    VECTOR scale;
    MATRIX *temp_s1;
    u32 temp_a1;
    s32 fx;
    s32 fy;
    s32 fz;

    *(Bytes8 *)((u8 *)arg0 + 0x2C) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    fx = ((StgMove *)arg0)->fix.x;
    fy = ((StgMove *)arg0)->fix.y;
    fz = ((StgMove *)arg0)->fix.z;
    temp_a1 = arg0->f28;
    ((StgMove *)arg0)->fix2.x = fx;
    ((StgMove *)arg0)->fix2.y = fy;
    ((StgMove *)arg0)->fix2.z = fz;
    arg0->f40 = temp_a1;
    *(Bytes8 *)((u8 *)arg0 + 0x5C) = *(Bytes8 *)((u8 *)arg0 + 0x54); /* PS1-layout */
    PS1_FN(StgFn, D_8012B850[arg0->f08])(arg0);
    temp_s1 = (MATRIX *)((u8 *)arg0 + 0x8C); /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), temp_s1); /* PS1-layout */
    scale.vx = 0x200;
    scale.vy = 0x200;
    scale.vz = 0x200;
    ScaleMatrix(temp_s1, &scale);
    *(Bytes8 *)((u8 *)arg0 + 0xAC) = *(Bytes8 *)((u8 *)arg0 + 0x14); /* PS1-layout */
    if (arg0->f00 & 1) {
        func_80051B68((u8 *)arg0, 1, -1, 0x01000008U);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x104, 0x200, 1);
    }
}

extern u8 D_8012B8F8[];
extern u8 D_8012B904[];
void func_8011F7A0(StgRec *);
void func_8011F688(StgRec *arg0) {
    s32 sp10[3];

    *(StgPos *)((u8 *)arg0 + 0xAC) = arg0->pos; /* PS1-layout */
    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout */
    arg0->f70 = 0;
    *(u32 *)((u8 *)arg0 + 0x74) = 0; /* PS1-layout */
    arg0->f4C = 2;
    func_8002F9C4((u8 *)arg0, NULL);
    *(u8 *)((u8 *)arg0 + 0xEC) = 1; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0xEA) = 0x140; /* PS1-layout */
    RotMatrixYXZ((SVECTOR *)((u8 *)arg0 + 0x54), (MATRIX *)((u8 *)arg0 + 0x8C)); /* PS1-layout */
    sp10[0] = 0x200;
    sp10[1] = 0x200;
    sp10[2] = 0x200;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x8C), (VECTOR *)sp10); /* PS1-layout */
    arg0->f6E = 0x400;
    arg0->f78 = (s32)PS1_A(D_8012B8F8);
    arg0->f10 = (s32)PS1_A(D_8012B904);
    arg0->f08 = 1;
    arg0->f09 = 0;
    arg0->fB4 = 0x808080;
    *(u8 *)((u8 *)arg0 + 0xEE) = 0xF; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xEF) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF0) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF1) = 0; /* PS1-layout */
    *(u8 *)((u8 *)arg0 + 0xF2) = 0; /* PS1-layout */
    func_8011F7A0(arg0);
}

void func_801203D4(StgRec *);
extern u8 D_8012B8F4[];
extern u32 D_8012B860[];

void func_8011F7A0(StgRec *arg0) {
    StgSubCC *sub = (StgSubCC *)((u8 *)arg0 + 0xCC); /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 cnt;

    if (arg0->f0C == 0) {
        func_801203D4(arg0);
        PS1_FN(StgFn, D_8012B860[arg0->f09])(arg0);
        if ((u8)arg0->fF0 == 0 && *(s16 *)((u8 *)pl + 0x6E) /* PS1-layout */ < pl->fB0 / 2 && !(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x15);
            *(u8 *)&arg0->fF0 = 1;
        }
        if (sub->f25 != 0) {
            if (pl->f71 >= 0) {
                sub->f25 = 0;
            }
        }
        if (pl->f71 < 0) {
            if (sub->f25 == 0 && !(D_80098A58 & 0x08000000)) {
                func_80053A08(0, D_8012B8F4[sub->f26]);
                cnt = sub->f26;
                sub->f25 = 1;
                if (cnt != 2) {
                    sub->f26 = cnt + 1;
                }
            }
        }
        if (pl->f184 == PS1_A(arg0)) {
            pl->f184 = 0;
            if (!(D_80098A58 & 0x08000000)) {
                pl->fBD |= 0x40;
                func_80042238((u8 *)pl);
                func_80053A08(0, 0x13);
                arg0->f08 = 3;
                arg0->f09 = 0;
            }
        }
    }
}

void func_8011F968(StgRec *arg0) {
    func_800318D8((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011F988);

s32 func_80031198(SVECTOR *a, SVECTOR *b);
extern u8 D_8012B884[];
s32 func_800302E4(u8 *, u8 *);
void func_8011FABC(StgRec *arg0) {
    s32 temp_a1;
    s32 temp_v0;

    arg0->f56 = func_80031198((SVECTOR *)((u8 *)arg0 + 0x14) /* PS1-layout */, (SVECTOR *)(D_8012B884 + *((u8 *)arg0 + 0xEC) * 8) /* PS1-layout */) & 0xFFF;
    *((u8 *)arg0 + 0x9) /* PS1-layout */ = 1;
    temp_a1 = *((u8 *)arg0 + 0xEC) * 8;
    temp_v0 = func_800302E4(D_8012B884 + temp_a1 - 8, D_8012B884 + temp_a1);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = temp_v0;
}

void func_80120368(StgMove *arg0);
void func_8001A050(s16 id, StgPos *pos);
void func_8011FB34(StgRec *arg0) {
    s32 temp_v0_3;
    s16 temp_v1;
    s16 temp_v1_2;
    s32 temp_v0;
    s32 var_v1;
    u8 *temp_s1;
    u8 temp_v0_2;

    temp_v1 = arg0->f44;
    if (temp_v1 != *(s16 *)((u8 *)arg0 + 0xEA) /* PS1-layout */) {
        arg0->f44 = (s16) (temp_v1 + (u16) arg0->f4C);
    }
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, 0, 0);
    func_80120368((StgMove *) arg0);
    temp_s1 = (u8 *)arg0 + 0x14 /* PS1-layout */;
    *(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ = *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */;
    temp_v0 = func_800302E4(temp_s1, D_8012B884 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */);
    *(s32 *)((u8 *)arg0 + 0xDC) /* PS1-layout */ = temp_v0;
    if (*(s32 *)((u8 *)arg0 + 0xE0) /* PS1-layout */ < temp_v0) {
        temp_v0_2 = *((u8 *)arg0 + 0xEC) /* PS1-layout */ + 1;
        *((u8 *)arg0 + 0xEC) /* PS1-layout */ = temp_v0_2;
        if (temp_v0_2 == 0xD) {
            *((u8 *)arg0 + 0x9) /* PS1-layout */ = 3;
            arg0->f4C = 0x200;
            func_8001A050(0x180, (StgPos *) temp_s1);
            return;
        }
        *((u8 *)arg0 + 0x9) /* PS1-layout */ = 2;
        temp_v0_3 = func_80031198((SVECTOR *) temp_s1, (SVECTOR *) (D_8012B884 + *((u8 *)arg0 + 0xEC) * 8 /* PS1-layout */)) & 0xFFF;
        *(s16 *)((u8 *)arg0 + 0xE4) /* PS1-layout */ = temp_v0_3;
        var_v1 = arg0->f56 - temp_v0_3;
        temp_v1_2 = (s16) ((var_v1 < 0 ? -var_v1 : var_v1) & 0xFFF);
        *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ = temp_v1_2;
        if (temp_v1_2 >= 0x800) {
            *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ = (s16) (0x1000 - temp_v1_2);
        }
        *(s16 *)((u8 *)arg0 + 0xE8) /* PS1-layout */ = (s16) ((s16) (u16) *(s16 *)((u8 *)arg0 + 0xE6) /* PS1-layout */ / 2);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_80117290", func_8011FC94);

INCLUDE_RODATA("asm/us/ovl/st06/nonmatchings/text_80117290", D_80100474);
