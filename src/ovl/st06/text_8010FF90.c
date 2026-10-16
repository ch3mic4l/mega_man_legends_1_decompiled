#include "common.h"
#include "nearobj.h"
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
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_8010FF90);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110398);

void func_80110400(StgRec *arg0) {
    s32 temp_v0;

    if (arg0->state == 0) {
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f366 = 0x200;
        *(s16 *)&arg0->f368 = -0x301; /* PS1-layout */
        arg0->f36A = 0x1400;
        return;
    }
    temp_v0 = func_80031BEC((SVECTOR *)&((StgMove *)arg0)->pos, (SVECTOR *)((u8 *)arg0 + 0x366), /* PS1-layout */ arg0->f56, 0x10);
    arg0->f56 = (s16)(((u16)arg0->f56 + temp_v0) & 0xFFF);
    if (((u32)temp_v0 << 16) == 0) {
        arg0->f32C |= 1;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110498);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110514);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_801106A4);

void func_80110734(StgPos *arg0) {
    StgFx *fx;

    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        fx->kind = 5;
        fx->f2 = 0x80;
        fx->f3 = 0x42;
        fx->f38.x = (u16)arg0->x;
        fx->f38.y = (u16)arg0->y;
        fx->f38.z = (u16)arg0->z;
    }
}

/* st06 view of the group at 0x328 of the stage record (PS1-layout): the flag halfword at +4 (StgRec f32C), the halfword at +6 (f32E, also read as a byte),
 * the timer at +8 (f330) and the direction byte at +0x3D (the high byte of f364). */
typedef struct {
    u8 pad00[4];
    u16 f04;
    u16 f06;
    s16 f08;
    u8 pad0A[0x33];
    s8 f3D;
} StgSub328;
PS1_LAYOUT(StgSub328, 0x3E);

void func_801107A0(void *h) {
    StgRec *arg0 = (StgRec *)h;
    StgSub328 *sub;

    sub = (StgSub328 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    arg0->f330 = 0;
    switch (arg0->f09) {
    case 3:
        if (sub->f04 & 0x400) {
            sub->f04 &= 0xFBFF;
            arg0->f09 = 4;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared together; kept as one halfword store for the match, two named byte stores change 16 listing lines and grow the function from 692 to 704 bytes */
            return;
        }
        goto flag_tests;
    case 0:
    case 1:
    case 4:
    case 5:
    case 6:
    flag_tests:
        if (sub->f04 & 0x200) {
            sub->f04 &= 0xFDFF;
            arg0->f09 = 3;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared together; kept as one halfword store for the match, two named byte stores change 16 listing lines and grow the function from 692 to 704 bytes */
            return;
        }
        if (sub->f04 & 0x1000) {
            sub->f04 = (sub->f04 & 0xEFFF) | 0x100;
            sub->f3D = -1;
            arg0->f09 = 5;
            arg0->f03 = 0;
            sub->f08 = (u32)sub->f06 % 0x70 + 0x10;
            return;
        }
        if (arg0->f03 == 0) {
            if (sub->f04 & 0x800) {
                sub->f04 &= 0xF6FF;
                arg0->f09 = 1;
                sub->f08 = 0x78;
                sub->f3D = 0;
                return;
            }
            arg0->state = *(u8 *)&sub->f06 & 7;
            if (arg0->state < 6U && (sub->f04 & 0x40)) {
                sub->f04 &= 0xFEFF;
                arg0->f09 = 1;
                sub->f08 = 0x78;
                if (arg0->state & 2) {
                    sub->f3D = 1;
                } else if (arg0->state & 4) {
                    sub->f3D = -1;
                } else {
                    sub->f3D = 0;
                }
                return;
            }
            sub->f04 |= 0x100;
            arg0->f09 = 2;
            sub->f08 = (u32)sub->f06 % 0x3F + 0x10;
            if (arg0->state & 1) {
                sub->f3D = 1;
            } else {
                sub->f3D = -1;
            }
            return;
        }
        if (arg0->f09 == 0) {
            arg0->f09 = 6;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared together; a halfword store for the match, see the first one above */
            sub->f3D = 1;
            sub->f04 |= 0x100;
            return;
        }
        arg0->f09 = 1;
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared together; a halfword store for the match, see the first one above */
        sub->f08 = 0x4000;
        sub->f3D = 0;
        sub->f04 &= 0xFEFF;
        return;
    case 2:
        arg0->state = *(u8 *)&sub->f06 % 6;
        sub->f04 &= 0xFEFF;
        arg0->f09 = 1;
        sub->f08 = 0x78;
        if (arg0->state & 2) {
            sub->f3D = 1;
        } else if (arg0->state & 4) {
            sub->f3D = -1;
        } else {
            sub->f3D = 0;
        }
        return;
    }
}

extern u32 D_80098844;

s32 func_80110A54(StgRec *arg0) {
    Bytes8 *d = (Bytes8 *)((u8 *)arg0 + 0x338); /* PS1-layout */

    arg0->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
    *d = *(Bytes8 *)&arg0->f180[0];
    func_800341BC((u8 *)d, 0x80, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x340 /* PS1-layout */, (u16)arg0->f334 | 0x4880000, 0x800000, 0);
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110AF0);

void func_8002CA10(void *, s32, s32, s32);
s32 func_80111D54(StgRec *);
extern u32 D_8012524C[];

void func_80110BA4(ObjHdr *h) {
    u8 *temp_s1;
    u8 temp_v1;
    u8 var_a1;

    ((StgRec *)h)->fAD = ((StgRec *)h)->fAC;
    ((StgMove *)h)->pos2 = ((StgMove *)h)->pos;
    ((StgMove *)h)->fix2 = ((StgMove *)h)->fix;
    ((StgMove *)h)->rot2 = ((StgMove *)h)->rot;
    ((StgRec *)h)->f15E = 0x4210;
    ((StgRec *)h)->f32E = rand();
    *(u32 *)&((StgRec *)h)->f360 = SquareRoot0(((StgRec *)h)->f80);
    PS1_FN(StgFn, D_8012524C[((StgRec *)h)->f08])((StgRec *)h);
    temp_v1 = ((StgRec *)h)->fAD;
    var_a1 = ((StgRec *)h)->fAC;
    temp_s1 = (u8 *)h + 0x328; /* PS1-layout */
    if (temp_v1 != var_a1) {
        func_800322A8((u8 *)h, var_a1, 0);
    } else if (((StgRec *)h)->f32C & 0x10) {
        func_80032488(h);
    } else {
        func_800322A8((u8 *)h, temp_v1, *((u8 *)h + 0xA4) /* PS1-layout */);
    }
    if (*(u16 *)(temp_s1 + 4) & 8) {
        func_80111D54((StgRec *)h);
    }
    func_8002CA10((u8 *)h + 0x14, 0x100, 0x200, 0); /* PS1-layout */
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110CFC);

void func_80111A30(StgRec *);
void func_80111AFC(StgRec *);
void func_80111CF8(StgRec *);
s32 func_80111DF0(StgRec *);
extern u32 D_8012525C[];

void func_80110E20(StgRec *arg0) {
    u16 temp_a0;
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x328; /* PS1-layout */
    if (arg0->f32C & 2) {
        func_80111DF0(arg0);
    }
    PS1_FN(StgFn, D_8012525C[arg0->f09])(arg0);
    temp_a0 = arg0->f32C;
    if (!(temp_a0 & 0x200) && (arg0->f09 != 3)) {
        if ((temp_a0 & 0x80) && (*(u32 *)&arg0->f360 < 0x800U)) {
            func_80111A30(arg0);
        } else {
            func_80111AFC(arg0);
        }
    }
    if (*(u16 *)(temp_s1 + 4) & 1) {
        func_80111CF8(arg0);
        arg0->f0B = 0;
        *(u16 *)(temp_s1 + 4) &= 0xFFFE;
    }
    *(u32 *)(temp_s1 + 0x18) = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80110F18);

void func_801110D8(StgRec *arg0) {
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x328; /* PS1-layout */
    switch (arg0->f0D) {
    case 0:
        if (arg0->state == 0) {
            arg0->state++;
            arg0->fAC = 0xA;
        } else {
            arg0->f44 = 0x100;
            func_8002FEA4((u8 *)arg0, 0x100, 0, 0);
            arg0->f56++;
        }
        if (*(s16 *)(temp_s1 + 0xA) == 0x258) {
            arg0->f00 &= 0xFD;
        }
        break;
    case 1:
        arg0->fAC = 0;
        arg0->f44 = 0xC0;
        func_8002FEA4((u8 *)arg0, 0xC0, 0, 0);
        if ((*(s16 *)(temp_s1 + 0xA) == 0) || (*(s16 *)(temp_s1 + 0xA) == 0x578)) {
            arg0->f00 &= 0xFD;
        }
        if (*(s16 *)(temp_s1 + 0xA) == 0x3E8) {
            arg0->f00 |= 2;
        }
        break;
    case 2:
        arg0->fAC = 0xA;
        arg0->f44 = 0xC0;
        func_8002FEA4((u8 *)arg0, 0xC0, 0, 0);
        if (*(s16 *)(temp_s1 + 0xA) == 0x44C) {
            arg0->f00 &= 0xFD;
        }
        break;
    }
    *(s16 *)(temp_s1 + 0xA) = (s16)((u16)*(s16 *)(temp_s1 + 0xA) + 1);
}

void func_80111250(StgRec *arg0) {
    arg0->f32C |= 1;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010FF90", func_80111264);
