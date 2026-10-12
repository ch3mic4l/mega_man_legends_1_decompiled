#include "common.h"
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
void func_80051B68(void *arg0, s32 arg1, s32 arg2, s32 arg3);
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
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_801142A8);

void func_80114430(StgRec *arg0, s32 arg1) {
    func_80031824((u8 *)arg0);
}

extern u32 D_8012547C[];

void func_80114450(StgFx *arg0) {
    PS1_FN(StgFxFn, D_8012547C[arg0->f3])(arg0);
}

void func_80114880(StgRec *);
extern u32 D_80125480[];

void func_8011448C(StgFx *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80125480[arg0->f08])(arg0);
    func_80114880(arg0);
}

extern u8 D_800C4C51;
extern u8 D_801254A4[];

void func_801144DC(StgRec *r) {
    u16 temp_v1;
    u8 *temp_v0;

    if (r->f09 == 0) {
        r->f00 |= 2;
        func_8002F9C4((u8 *)r, 0);
        r->f158 = 0x02000200;
        *(u32 *)&r->f15C = 0x200; /* PS1-layout */
        r->f15E = 0x4210;
        r->f78 = 0;
        temp_v1 = *(u16 *)((u8 *)r + 0x16) + func_80048E6C((u8 *)r);
        *(u16 *)((u8 *)r + 0x16) = temp_v1; /* PS1-layout */
        r->f20 = (s32)((u32)temp_v1 << 0x10);
        temp_v0 = &D_801254A4[r->f08 * 4];
        func_800322A8((u8 *)r, temp_v0[0], temp_v0[1]);
        *(u8 *)((u8 *)r + 0x0D) = 0; /* PS1-layout */
        *(u8 *)((u8 *)r + 0x0E) = 1; /* PS1-layout */
        r->f0F = 0;
        r->f09 = (u8)(r->f09 + 1);
    } else {
        *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
        *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)&r->f1C; /* PS1-layout */
        *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
        func_80032488((u8 *)r);
        if (D_800C4C51 == 1) {
            r->f09 = 0;
            r->f08 = (u8)(r->f08 + 1);
        }
    }
    func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
}

extern u8 D_801254A4[];

void func_80114648(StgRec *r) {
    u8 *temp_s0;
    u8 temp_v0;

    if (r->f09 == 0) {
        temp_s0 = &D_801254A4[r->f08 * 4];
        func_800322A8((u8 *)r, temp_s0[0], temp_s0[1]);
        r->f0C = temp_s0[2];
        r->f09 = (u8)(r->f09 + 1);
    } else {
        *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
        *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)&r->f1C; /* PS1-layout */
        *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
        if (r->f08 == 2 && *(u8 *)((u8 *)r + 0xA4) == 0x17) {
            r->f10C = 0xC;
        }
        if (*(s8 *)((u8 *)r + 0xA7) == -1) {
            temp_v0 = r->f0C;
            if (temp_v0 == 0) {
                r->f09 = 0;
                r->f08 = (u8)(r->f08 + 1);
            } else {
                r->f0C = (u8)(temp_v0 - 1);
            }
        }
        func_80032488((u8 *)r);
    }
    func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
}

void func_80114798(StgRec *r) {
    u8 *temp_v0;

    if (r->f09 == 0) {
        temp_v0 = &D_801254A4[r->f08 * 4];
        func_800322A8((u8 *)r, temp_v0[0], temp_v0[1]);
        r->f09 = (u8)(r->f09 + 1);
    } else {
        *(Bytes8 *)((u8 *)r + 0x2C) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
        *(Quad4 *)((u8 *)r + 0x34) = *(Quad4 *)((u8 *)r + 0x1C); /* PS1-layout */
        *(Bytes8 *)((u8 *)r + 0x5C) = *(Bytes8 *)((u8 *)r + 0x54); /* PS1-layout */
        func_80032488((u8 *)r);
    }
    func_8002C8CC((u8 *)r, 0x30, 0x200, 0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80114880);

extern u32 D_8012551C[];

void func_8011494C(StgRec *arg0) {
    PS1_FN(StgFn, D_8012551C[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80114988);

void func_80114AE8(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_80114AFC(StgRec *arg0) {
    arg0->f08++;
    func_8001A050(0xFF, &arg0->pos);
}

void func_8001B2F0(s16 arg0);
void func_80032304(u8 *, s32, s32);
void func_800334C4(u8 *);
void func_80114F48(StgRec *);
void func_80114FA8(StgRec *arg0, s32 arg1);
s32 func_80114F10(StgRec *arg0);
void func_80114B30(StgRec *arg0) {
    s32 temp_v0;
    u8 temp_a1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    func_80114FA8(arg0, (s32) arg0->f0B);
    temp_a1 = arg0->f0B + 1;
    temp_v0 = (temp_a1 & 0xFF) * 0x64;
    arg0->f0B = temp_a1;
    arg0->pos.x = (u16) arg0->f2C8.pos.x + ((s32) (arg0->f44 * temp_v0) >> 0xC);
    arg0->pos.y = (u16) arg0->f2C8.pos.y + ((s32) (arg0->f46 * temp_v0) >> 0xC);
    arg0->pos.z = (u16) arg0->f2C8.pos.z + ((s32) (arg0->f48 * temp_v0) >> 0xC);
    func_80032538(arg0);
    func_800334C4((u8 *)arg0);
    if (func_80114F10(arg0) != 0) {
        func_8001B2F0(0x12);
        func_8001A050(0x140, &arg0->pos);
        ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
        arg0->f08 += 2;
        func_80032304((u8 *)arg0, 2, 0);
        func_800334C4((u8 *)arg0);
        arg0->f0B *= 2;
        return;
    }
    if ((u8) arg0->f0B >= 0x14U) {
        func_8001B2F0(0x12);
        arg0->f08 += 1;
        func_80032304((u8 *)arg0, 1, 0);
        func_800334C4((u8 *)arg0);
        arg0->state = 0xF;
    }
    func_80114F48(arg0);
    arg0->f2C8.f14 = arg0->f0B * 2;
}

void func_80032538(void *);

void func_80114CFC(StgRec *r) {
    StgMove *m;

    m = (StgMove *)r;
    if (r->fA7 < 0) {
        r->state = (u8)(r->state - 1);
        if (r->state == 0) {
            func_8001A050(0x140, &r->pos);
            *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos; /* PS1-layout */
            r->f08 = (u8)(r->f08 + 1);
            func_80032304((u8 *)r, 2, 0);
            func_800334C4((u8 *)r);
            r->f0B = (u8)(r->f0B * 2);
            return;
        }
    }
    func_80032538(r);
    func_800334C4((u8 *)r);
    func_80114F48(r);
}

void func_8011505C(StgRec *, s32);

void func_80114DC4(StgRec *arg0) {
    StgSaved06 *base = &arg0->f2C8;
    s32 temp_v0;
    u8 temp_a0;

    if (arg0->fA7 < 0) {
        *(Bytes8 *)&((StgMove *)arg0)->pos2 = *(Bytes8 *)&((StgMove *)arg0)->pos; /* PS1-layout */
        func_8011505C(arg0, arg0->f0B >> 1);
        temp_a0 = arg0->f0B - 1;
        temp_v0 = temp_a0 * 0x32;
        arg0->f0B = temp_a0;
        arg0->pos.x = (u16)arg0->f2C8.pos.x + ((arg0->f44 * temp_v0) >> 0xC);
        arg0->pos.y = (u16)arg0->f2C8.pos.y + ((arg0->f46 * temp_v0) >> 0xC);
        arg0->pos.z = (u16)arg0->f2C8.pos.z + ((arg0->f48 * temp_v0) >> 0xC);
        if (arg0->f0B == 0) {
            arg0->f08 += 1;
        }
    }
    base->f14 = arg0->f0B;
    func_80032538(arg0);
    func_800334C4((u8 *)arg0);
}


void func_80114EE4(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    arg0[0xC] = 1;
    func_80031824(arg0);
    func_8001B2F0(0x12);
}

s32 func_80049C24(void);

s32 func_80114F10(StgRec *arg0) {
    if ((arg0->f2C8.f08 & (0xFFu << 24)) == 0) {
        return func_80049C24() != 0;
    }
    return 1;
}

s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);

void func_80114F48(StgRec *arg0) {
    func_800341BC((u8 *)&arg0->f180[4], 0x20, 0, 0xA000, arg0->f01, (u8 *)&arg0->f2C8 + 8 /* PS1-layout */, 0x64000010, 0, 0);
    arg0->f2C8.f08 = 0;
}

void func_80114FA8(StgRec *arg0, s32 arg1) {
    StgRec *c = (StgRec *)func_80031518();

    if (c != 0) {
        c->f00 = 1;
        c->f02 = 0x16;
        c->f03 = (u8)arg1;
        c->fB8 = PS1_A(arg0);
        *(Bytes8 *)((u8 *)c + 0xAC) = *(Bytes8 *)&arg0->pos; /* PS1-layout */
        *(Bytes8 *)&((StgMove *)c)->rot = *(Bytes8 *)&((StgMove *)arg0)->rot; /* PS1-layout */
        c->fB4 = 0x808080;
        arg0->f2C8.f10 |= 1 << arg1;
    }
}

void func_8011505C(StgRec *arg0, s32 arg1) {
    arg0->f2C8.f10 &= ~(1 << arg1);
}


INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80115078);

void func_80115128(StgRec *r) {
    u8 v;

    r->f00 |= 6;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x02000200;
    *(u32 *)&r->f15C = 0x200; /* PS1-layout */
    r->f15E = 0x4210;
    r->f78 = 0;
    r->f10 = 0;
    r->f44 = 0;
    r->f46 = 0;
    r->f48 = 0;
    r->f4C = 0;
    r->f4E = 0;
    r->f50 = 0;
    func_800322A8((u8 *)r, 0x10, 0);
    if (*(u8 *)&r->f0C != 0xFF) {
        v = r->f08 + 1;
    } else {
        v = 6;
        *(u32 *)&r->f08 = 0; /* PS1-layout */
    }
    r->f08 = v;
    *(u32 *)&r->f0C = 0; /* PS1-layout */
}

void func_80032488(void *rec);

void func_801151D8(StgRec *arg0) {
    u8 temp_v0;

    func_80032488(arg0);
    func_8002FEA4((u8 *)arg0, 0x61, 0, 0);
    temp_v0 = arg0->f0F;
    arg0->f0F = (u8) (temp_v0 + 1);
    if ((s8) temp_v0 == 0x2D) {
        arg0->f08 = (u8) (arg0->f08 + 1);
    }
}

void func_80115248(void *arg0) {
    func_80032488(arg0);
}

void func_80030150(s32 *fix, s16 *pos);

void func_80115268(StgRec *arg0) {
    arg0->f20 += 0xFFC00000;
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
    func_80032488(arg0);
}

extern u32 D_800C4C6C[];

void func_801152B0(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;
    StgMove *src = PS1_P(StgMove, D_800C4C6C[0]);

    m->pos = src->pos;
    m->fix.x = src->fix.x;
    m->fix.y = src->fix.y + 0x02600000;
    m->fix.z = src->fix.z;
    func_80030150((s32 *)&m->fix, (s16 *)&m->pos);
    func_80032488((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80115330);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_801153B0);

extern u32 D_80125554[];

void func_801154E4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    arg0->f15E = 0x4210;
    PS1_FN(StgFn, D_80125554[arg0->f08])(arg0);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);

void func_80115524(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f56 = 0xC00;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f44 = 0x1640;
    arg0->f46 = -0x10B0;
    *(s16 *)((u8 *)arg0 + 0x4C) = -0x40; /* PS1-layout */
    arg0->f78 = 0;
    arg0->f10 = 0;
    arg0->f158 = 0x02000200;
    arg0->f48 = 0;
    arg0->f4E = 0x30;
    *(s16 *)((u8 *)arg0 + 0x50) = 0; /* PS1-layout */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 += 1;
}

void func_801155C8(StgRec *h) {
    void *arg0 = (void *)h;
    func_80032488(arg0);
}

void func_80032488(void *rec);

void func_80032488(void *rec);

void func_80032488(void *rec);

void func_801155E8(StgRec *arg0) {
    s32 t;

    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    t = (s32)arg0->f20 - (arg0->f46 << 12);
    arg0->f20 = t;
    arg0->pos.y = t >> 16;
    arg0->f44 = arg0->f44 + arg0->f4C;
    arg0->f46 = arg0->f46 + arg0->f4E;
    arg0->f48 = arg0->f48 + arg0->f50;
    func_80032488(arg0);
}

void func_80115670(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    *(s16 *)(arg0 + 0x4C) = -0x40;
    arg0[0x8] = 4;
    func_80032488(arg0);
}

extern u32 D_800C4C70;

void func_8011569C(StgRec *r) {
    StgMove *o;
    s32 t;

    *(u16 *)&r->f44 = (u16)(*(u16 *)&r->f44 + *(u16 *)&r->f4C);
    *(u16 *)&r->f46 = (u16)(*(u16 *)&r->f46 + *(u16 *)&r->f4E);
    *(u16 *)&r->f48 = (u16)(*(u16 *)&r->f48 + *(u16 *)&r->f50);
    func_8002FEA4((u8 *)r, (s32)(s16)((s32)*(u16 *)&r->f44 * -1), 0, 0);
    t = r->f20 - (s32)((u32)r->f46 << 12);
    r->f20 = t;
    r->pos.y = (s16)(t >> 16);
    func_80032488((u8 *)r);
    o = PS1_P(StgMove, D_800C4C70);
    o->fix.x = r->f1C;
    o->fix.y = (s32)(r->f20 + 0x02600000);
    o->fix.z = r->f24;
    func_80030150((s32 *)&o->fix, (s16 *)&o->pos);
}

extern u32 D_80125568[];

void func_80115764(StgFx *arg0) {
    PS1_FN(StgFxFn, D_80125568[arg0->f3])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_801157A0);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_801158B8);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011594C);

void func_80115A58(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (arg0->f0D == 0) {
        func_80032488(arg0);
        return;
    }
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
}

extern u32 D_80125580[];

void func_80115ABC(ObjHdr *obj) {
    s32 fx, fy, fz;
    s32 temp_a1;
    u8 temp_v0;

    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->pos; /* PS1-layout */
    fx = ((StgMove *)((StgRec *)obj))->fix.x;
    fy = ((StgMove *)((StgRec *)obj))->fix.y;
    fz = ((StgMove *)((StgRec *)obj))->fix.z;
    temp_a1 = ((StgMove *)((StgRec *)obj))->fix.w;
    ((StgMove *)((StgRec *)obj))->fix2.x = fx;
    ((StgMove *)((StgRec *)obj))->fix2.y = fy;
    ((StgMove *)((StgRec *)obj))->fix2.z = fz;
    ((StgMove *)((StgRec *)obj))->fix2.w = temp_a1;
    *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot2 = *(Bytes8 *)&((StgMove *)((StgRec *)obj))->rot; /* PS1-layout */
    PS1_FN(StgFn3, D_80125580[((StgRec *)obj)->f08])(((StgRec *)obj), temp_a1);
    if (((StgRec *)obj)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)obj), 0xC, 0x200, 0);
    }
    temp_v0 = ((StgRec *)obj)->f0B;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)obj));
        return;
    }
    ((StgRec *)obj)->f0B = (u8)(temp_v0 + 1);
}

void func_80115BAC(StgRec *arg0, s32 arg1) {
    s16 temp_v0;

    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x80;
    arg0->f00 |= 2;
    arg0->f66 = (s16) ((rand() & 0xF) - 8);
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x01800180;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x180; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    temp_v0 = func_80048E6C((u8 *)arg0) - 0x64;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32)(s32)temp_v0 << 0x10;
    *(StgPos *)((u8 *)arg0 + 0x364) = arg0->pos; /* PS1-layout */
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    arg0->f44 = 0x10;
    arg0->f46 = 0;
    arg0->f48 = 0;
    *(s16 *)((u8 *)arg0 + 0x34C) = (s16) ((rand() & 0x7F) | 1); /* PS1-layout */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = 1;
    arg0->f0B = 0;
}

void func_80115CAC(StgRec *arg0, s32 arg1) {
    arg0->f56 = ((u16)arg0->f56 + (u16)arg0->f66) & 0xFFF;
    if (--arg0->sub.f4 == 0) {
        arg0->f08 = 3;
        arg0->f09 = 0;
    }
    func_80115E04(arg0);
}

s32 func_800302E4(u8 *, u8 *);
void func_80115EE0(StgRec *arg0);
void func_80115D04(StgRec *arg0, s32 arg1) {
    s32 temp_v0;
    s8 temp_v1_2;
    u8 temp_a0;

    temp_v0 = func_800302E4((u8 *)&arg0->pos, (u8 *)arg0 + 0x364 /* PS1-layout */) >> 7;
    *(s32 *)((u8 *)arg0 + 0x350) = temp_v0; /* PS1-layout */
    temp_a0 = arg0->f09;
    switch (temp_a0) {
    case 0:
        temp_v1_2 = arg0->f0D;
        if (((u32)temp_v0 >= (u32)temp_v1_2) && (temp_v1_2 != 0)) {
            arg0->f09 = temp_a0 + 1;
            break;
        }
        goto reset_state;
    case 1:
        arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x364), arg0->f56, arg0->f64)) & 0xFFF; /* PS1-layout */
        if ((u32)*(s32 *)((u8 *)arg0 + 0x350) >= 2U) { /* PS1-layout */
            break;
        }
reset_state:
        func_80115EE0(arg0);
        arg0->f08 = 1;
        arg0->f09 = 0;
        break;
    }
    func_80115E04(arg0);
}

void func_80115DE4(StgRec *arg0, s32 arg1) {
    func_80031824((u8 *)arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80115E04);

void func_80115EE0(StgRec *arg0) {
    arg0->sub.f4 = (rand() & 0x7F) | 1;
    arg0->f46 = (rand() & 0xF) + 8;
    arg0->f66 = (rand() & 0xF) - 8;
}

void func_80116AD4(void *arg0, void *arg1);
extern u32 D_801255A0[];

void func_80115F34(ObjHdr *h) {
    u8 *temp_s1;

    temp_s1 = (u8 *)(StgRec *)h + 0x4E0;
    PS1_FN(StgFn, D_801255A0[((StgRec *)h)->f09])((StgRec *)h);
    if (((StgRec *)h)->f0D == 0) {
        func_80032488((StgRec *)h);
    }
    func_80116AD4((StgRec *)h, temp_s1);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80115FA8);

void func_80116A8C(void *arg0, StgTabRec *arg1, s32 arg2);

void func_80116048(StgRec *arg0) {
    StgTabRec *temp_s1;

    temp_s1 = (StgTabRec *)arg0->f4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        func_80116A8C(arg0, temp_s1, 0);
        arg0->f10C = 0x14;
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_801160B4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011611C);

extern s32 D_800C4C58;

void func_8011620C(StgRec *arg0) {
    StgTabRec *temp_s1;

    temp_s1 = (StgTabRec *)arg0->f4E0;
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        func_80116A8C(arg0, temp_s1, 6);
        arg0->state++;
    }
    if (D_800C4C58 == 0x23A) {
        func_80116A8C(arg0, temp_s1, 7);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116294);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116304);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116394);

void func_80116A8C(void *arg0, StgTabRec *arg1, s32 arg2);

void func_80116424(StgRec *arg0) {
    StgTabRec *t = (StgTabRec *)arg0->f4E0;

    if (arg0->state == 0) {
        arg0->pos.x = -0x39;
        arg0->pos.y = 0x1D;
        arg0->pos.z = -0x352;
        func_80116A8C(arg0, t, 0xC);
        arg0->state++;
    }
}

void func_80116488(StgRec *arg0) {
    StgTabRec *temp_s1;

    temp_s1 = (StgTabRec *)arg0->f4E0;
    if (arg0->state == 0) {
        ((StgMove *)arg0)->pos.x = 0;
        ((StgMove *)arg0)->pos.y = 0;
        ((StgMove *)arg0)->pos.z = -0x32;
        func_800322A8((u8 *)arg0, 7, 0);
        func_80116A8C(arg0, temp_s1, 0xD);
        arg0->state++;
    }
    if (D_800C4C58 == 0x78) {
        func_80116A8C(arg0, temp_s1, 0xE);
    }
}

void func_80116520(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->pad115[3] = 8;
        arg0->state += 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116570);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011661C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116760);

extern s32 D_800C4C58;
void func_80032488(void *);
void func_80116A8C(void *arg0, StgTabRec *arg1, s32 arg2);

void func_8011680C(StgRec *h) {
    void *temp_s1;
    s32 temp_v1;

    temp_s1 = (u8 *)h + 0x4E0;
    if (((u8 *)h)[0x0A] == 0) {
        func_800322A8((u8 *)h, 0xC, 0);
        *(s16 *)((u8 *)h + 0x14) = 0x14;
        *(s16 *)((u8 *)h + 0x54) = 0;
        *(s16 *)((u8 *)h + 0x56) = 0;
        *(s16 *)((u8 *)h + 0x58) = 0;
        *(s16 *)((u8 *)h + 0x16) = 0;
        *(s16 *)((u8 *)h + 0x18) = -0x46;
        func_80116A8C((u8 *)h, (StgTabRec *)temp_s1, 0x17);
        func_80032488((u8 *)h);
        ((u8 *)h)[0x0A] = (u8)(((u8 *)h)[0x0A] + 1);
    }
    temp_v1 = D_800C4C58;
    if (temp_v1 == 0x8E) {
        func_80116A8C((u8 *)h, temp_s1, 0x1A);
        temp_v1 = D_800C4C58;
    }
    if (temp_v1 == 0xA5) {
        func_80116A8C((u8 *)h, (StgTabRec *)temp_s1, 0x17);
    }
}

void func_801168E0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xd, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_8011692C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116994);

void func_80116A40(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0xf, 0);
        arg0->state++;
    }
}

extern s32 D_801257A4[];
extern s32 D_80125810[];

void func_80116A8C(void *arg0, StgTabRec *arg1, s32 arg2) {
    arg1->f04 = 0;
    arg1->f00 = 0;
    arg1->f0A = 0;
    arg1->f06 = 0;
    arg1->f08 = -1;
    arg1->f02 = -1;
    arg1->f0C = D_801257A4[arg2];
    arg1->f10 = D_80125810[arg2];
}

void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
void func_80116AD4(void *arg0, void *arg1) {
    StgTabRec *t = (StgTabRec *)arg1;
    u16 val;

    if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2 + 2) == 0x7FFF) {
            t->f04 = 0;
        } else {
            t->f04 = t->f04 + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f0C) + t->f04 * 2);
    t->f00 = val;
    if ((s16)val != t->f02) {
        func_8002D320(((StgRec *)arg0)->f88, 0x110010, func_8002D404((s16)val, 0x2A, 0x40, 6));
    }
    t->f02 = (s16)t->f00;

    if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) != 0x3FFF) {
        if (*(s16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2 + 2) == 0x7FFF) {
            t->f0A = 0;
        } else {
            t->f0A = t->f0A + 1;
        }
    }
    val = *(u16 *)(PS1_P(u8, (u32)t->f10) + t->f0A * 2);
    t->f06 = val;
    if ((s16)val != t->f08) {
        func_8002D320(((StgRec *)arg0)->f88, 0x130012, func_8002D404((s16)val, 0x2A, 0x40, 6));
    }
    t->f08 = (s16)t->f06;
}

extern u8 D_800C4C48[];
extern u32 D_8012587C[];
typedef void StgFnScene(StgRec *, u8 *, u8 *);

void func_80116C20(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 temp_a1;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->fAD = arg0->fAC;
    PS1_FN(StgFnScene, D_8012587C[arg0->f08])(arg0, D_800C4C48, (u8 *)arg0 + 0x440); /* PS1-layout: dispatcher arg at +0x440 */
    temp_a1 = arg0->fAC;
    if (temp_a1 != arg0->fAD) {
        func_800322A8((u8 *)arg0, (s32)temp_a1, 0);
    } else {
        func_80032488((u8 *)arg0);
    }
    if (arg0->pos.y >= -0x7FF) {
        func_8002C8CC((u8 *)arg0, 0x100, 0x200, 0);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_801142A8", func_80116D28);
