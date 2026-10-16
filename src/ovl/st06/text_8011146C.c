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
void func_80110400(StgRec *arg0);
void func_80111A30(StgRec *);
void func_80111AFC(StgRec *);
void func_80111CF8(StgRec *);
s32 func_80111DF0(StgRec *);
extern u32 D_8012525C[];
void func_80110E20(StgRec *arg0);
void func_80111250(StgRec *arg0);
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_8011146C);

void func_800398F8(s32, s32, s32, u8 *);

void func_8011193C(StgRec *arg0) {
    StgFx *temp_v0;
    s16 temp_v0_2;

    if (arg0->f0B == 0) {
        arg0->f0B = 1;
        arg0->fAC = 9;
        temp_v0 = (StgFx *)func_80031618();
        if (temp_v0 != NULL) {
            temp_v0->kind = 5;
            temp_v0->f2 = 0x80;
            temp_v0->f3 = 0x42;
            temp_v0->f38.x = arg0->f180[0].vx;
            temp_v0->f38.y = arg0->f180[0].vy;
            temp_v0->f38.z = arg0->f180[0].vz;
        }
    } else {
        temp_v0_2 = arg0->f46 + 0x18;
        arg0->f46 = temp_v0_2;
        func_8002FEA4((u8 *)arg0, arg0->f44, temp_v0_2, 0);
        if (func_80048E6C((u8 *)arg0) < (arg0->pos.y - 0x140)) {
            arg0->f46 = 0;
            arg0->f44 = 0;
            arg0->f08 = 2;
            arg0->f09 = 0;
            *(u16 *)&arg0->state = 0;
            func_800398F8(0x10, 0x400, 0x2000, (u8 *)arg0 + 0x14); /* PS1-layout: position at +0x14 */
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80111A30);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80111AFC);

void func_80111BE0(StgPos *arg0) {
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

u8 *func_80031518(void);

void func_80111C4C(StgRec *arg0) {
    u8 *temp_v0;
    StgMove *m;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        m = (StgMove *)temp_v0;
        temp_v0[0] = 1;
        temp_v0[2] = 6;
        temp_v0[3] = 0x80;
        *(u32 *)(temp_v0 + 0x8) = 0; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xC) = 0; /* PS1-layout */
        m->pos = *(StgPos *)((u8 *)arg0 + 0x180); /* PS1-layout */
        *(u16 *)(temp_v0 + 0x64) = 0; /* PS1-layout */
        *(u32 *)(temp_v0 + 0x9C) = 0; /* PS1-layout */
        *(u32 *)(temp_v0 + 0xA0) = 0; /* PS1-layout */
        m->fix.x = (s32)((u32)m->pos.x << 0x10);
        m->fix.y = (s32)((u32)m->pos.y << 0x10);
        m->fix.z = (s32)((u32)m->pos.z << 0x10);
        func_8001A050(0xE8, &((StgMove *)arg0)->pos);
    }
}

void func_80111CF8(StgRec *arg0) {
    s32 t = arg0->f09;
    u8 v;

    if (t < 3) {
        if (t >= 0) {
            if (arg0->f32C & 0x80) {
                arg0->f32C &= 0xFDFF;
                v = 1;
            } else if (arg0->f32C & 0x100) {
                v = 2;
            } else {
                return;
            }
            arg0->f330 = 0;
            arg0->f09 = v;
            *(u16 *)&arg0->state = 0; /* PS1-layout: state and f0B as one halfword */
        }
    }
}

extern u32 D_80098844;
s32 func_80111D54(StgRec *arg0) {
    Bytes8 *d = (Bytes8 *)((u8 *)arg0 + 0x338); /* PS1-layout */

    arg0->f334 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA];
    *d = *(Bytes8 *)&arg0->f180[0];
    func_800341BC((u8 *)d, 0x80, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x340 /* PS1-layout */, (u16)arg0->f334 | 0x4880000, 0x800000, 0);
    return 1;
}

s32 func_80111DF0(StgRec *arg0) {
    s32 temp_a0;
    s32 temp_a1;
    u8 *temp_s1;

    temp_s1 = (u8 *)arg0 + 0x328; /* PS1-layout: the sub-record at 0x328, its halfword at +4 is f32C */
    temp_a0 = arg0->f340;
    temp_a1 = temp_a0 & ((1 << 24) - 1);
    arg0->fB2 = arg0->f6E;
    if ((temp_a1 != 0) && (temp_a0 & 0x18000000)) {
        arg0->f15E = 0x7FFF;
        arg0->f6E = (s16)(arg0->f6E - temp_a1);
        func_8001A050(0xA0, &((StgMove *)arg0)->pos);
    }
    if (arg0->f6E <= 0) {
        *(u16 *)(temp_s1 + 4) = (u16)((*(u16 *)(temp_s1 + 4) & 0xFFFD) | 4);
        arg0->f09 = 3;
        *(u16 *)&arg0->state = 0; /* PS1-layout: state and f0B as one halfword */
        arg0->f0C = (s8)(arg0->f0C | 4);
    }
    return 1;
}

extern u32 D_80125368[];

void func_80111EA8(StgRec *arg0) {
    PS1_FN(StgFn, D_80125368[arg0->f08])(arg0);
}

void func_8011201C(u8 *);
extern s32 D_8012BA50[];
extern s32 D_80125384;
extern s32 D_80125390;

typedef struct {
    s32 a, b, c, d;
} Quad4;

void func_80111EE4(StgRec *r) {
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x021A021A;
    *(u32 *)&r->f15C = 0x21A; /* PS1-layout */
    r->f15E = 0x4210;
    r->sub.flags = 2;
    *(u32 *)&r->sub.f4 = 0; /* PS1-layout */
    *(Quad4 *)D_8012BA50 = *(Quad4 *)&r->f1C; /* PS1-layout */
    *(Bytes8 *)((u8 *)r + 0x354) = *(Bytes8 *)((u8 *)r + 0x14); /* PS1-layout */
    func_8002FFC4((s16 *)((u8 *)r + 0x354), D_8012BA50, r->f56, 0x100, 0, 0); /* PS1-layout */
    r->f6E = 0x80;
    r->fB0 = 0x80;
    r->fB2 = 0x80;
    r->f78 = PS1_A(&D_80125384);
    r->f352 = 0;
    r->f54 = 0;
    r->f58 = 0;
    *(u32 *)&r->f44 = 0; /* PS1-layout */
    *(u32 *)&r->f48 = 0; /* PS1-layout */
    r->f10 = PS1_A(&D_80125390);
    if (r->f03 != 0) {
        r->f09 = 1;
    } else {
        r->f09 = 0;
    }
    r->f08 = 1;
    *(u16 *)&r->state = 0;
    func_800322A8((u8 *)r, 0, 0);
    func_8011201C((u8 *)r);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_8011201C);

void func_801121A8(u8 *arg0) {
    func_80031824(arg0);
}

void func_801121C8(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state++;
        arg0->fAC = 0;
    }
}

void func_801121E8(StgRec *r) {
    u8 st;

    st = r->state;
    switch (st) {
    case 0:
        r->state = st + 1;
        r->fAC = 0;
        /* fallthrough */
    case 1:
        if (D_80098A58 & 0x200000) {
            r->fAC = 8;
            r->state = r->state + 1;
        }
        return;
    case 2:
        if (r->fA7 < 0) {
            r->state = st - 1;
            r->fAC = 0;
        }
        break;
    }
}

extern SVECTOR D_801253AC;

void func_8011227C(StgRec *arg0) {
    s32 temp_v0;
    s32 temp_v1;
    s32 base;
    u8 temp_a0;

    temp_a0 = arg0->state;
    temp_v1 = temp_a0 & 0xFF;
    if (temp_v1 != 1) {
        if (temp_v1 >= 2) {
            return;
        }
        if (temp_v1 != 0) {
            return;
        }
        arg0->state = (u8)(temp_a0 + 1);
        arg0->fAC = 0;
        arg0->f64 = 0x20;
    }
    base = (s32)arg0->f56 + (s16)arg0->f352;
    temp_v0 = func_80031BEC((SVECTOR *)&arg0->pos, &D_801253AC, base & 0xFFF, arg0->f64);
    arg0->f352 = (arg0->f352 + temp_v0) & 0xFFF;
    if ((s32)((u32)temp_v0 << 16) == 0) {
        arg0->fAC = 0;
        arg0->state = (u8)(arg0->state + 1);
        func_8001DA8C(0x609);
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_8011232C);

extern u32 D_800B5334;
void func_8001DA8C(u32);

s32 func_80112488(s32 arg0) {
    if (D_800B5334 == arg0) {
        func_8001DA8C(0x605);
        D_800B5334 = 0;
    }
    return 1;
}

extern u32 D_801253BC[];

void func_801124BC(ObjHdr *h) {
    s32 temp_a1;
    u8 temp_v0;

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2.x = ((StgMove *)((StgRec *)h))->fix.x;
    ((StgMove *)((StgRec *)h))->fix2.y = ((StgMove *)((StgRec *)h))->fix.y;
    ((StgMove *)((StgRec *)h))->fix2.z = ((StgMove *)((StgRec *)h))->fix.z;
    temp_a1 = ((StgRec *)h)->f28;
    ((StgMove *)((StgRec *)h))->fix2.w = temp_a1;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnArg, D_801253BC[((StgRec *)h)->f03])(((StgRec *)h), temp_a1);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    temp_v0 = ((StgRec *)h)->f09;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = temp_v0 + 1;
}

extern s8 D_800C1B11;
extern u8 D_800C4C48[];
void func_801129A4(StgRec *);

void func_801125AC(StgRec *arg0, s32 arg1) {
    u8 *scene = D_800C4C48;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 n;

    if (scene[0] == 0) {
        arg0->f08 = 0xA;
    }
    switch (arg0->f08) {
    case 0:
        func_801129A4(arg0);
        arg0->f08 = arg0->f08 + 1;
        break;
    case 1:
        if (D_800C1B11 == 2) {
            func_80053A08(0, 0x29);
            func_800322A8((u8 *)arg0, 8, 0);
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 3:
        if (scene[9] == 1) { /* PS1-layout: scene byte +9 */
            arg0->f56 = ((u16)arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f64)) & 0xFFF;
        } else {
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 4:
        if (scene[9] == 3) { /* PS1-layout: scene byte +9 */
            arg0->pos.x = 0xA0;
            arg0->pos.z = -0x12C;
            arg0->f56 = 0x700;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 5:
        if (scene[9] == 5) { /* PS1-layout: scene byte +9 */
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 6:
        n = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f64);
        arg0->f56 = ((u16)arg0->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x30);
            arg0->f09 = 0;
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 7:
        if (!(D_80098A58 & 0x08000000)) {
            if (!(D_80098A58 & 0xFF)) {
                func_8001F158();
                arg0->f08 = 0xA;
                break;
            }
            n = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f64);
            arg0->f56 = ((u16)arg0->f56 + n) & 0xFFF;
            if ((s16)n == 0 && func_8003A13C() == 0) {
                func_80053A08(0, 0x31);
                func_800322A8((u8 *)arg0, 8, 0);
                arg0->f09 = 0;
                arg0->f08 = arg0->f08 + 1;
            }
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            arg0->f08 = 6;
        }
        break;
    case 9:
        break;
    case 10:
        arg0->f03 = 1;
        arg0->f08 = 1;
        arg0->f09 = 0;
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_8011283C);

extern s32 D_801253C4;

void func_801129A4(StgRec *r) {
    s32 t;

    r->f56 = 0x12C;
    r->f54 = 0;
    r->f58 = 0;
    r->f64 = 0x80;
    r->f48 = 0;
    r->f46 = 0;
    r->f44 = 0;
    r->f00 |= 2;
    func_8002F9C4((u8 *)r, 0);
    r->f158 = 0x02000200;
    *(u32 *)&r->f15C = 0x200; /* PS1-layout */
    r->f15E = 0x4210;
    r->f78 = 0;
    t = func_80048E6C((u8 *)r);
    r->pos.y = t;
    r->f20 = (s32)((u32)t << 16);
    r->f6E = 0;
    r->fB0 = 0;
    r->fB2 = 0;
    r->f10 = PS1_A(&D_801253C4);
    func_800322A8((u8 *)r, 0, 0);
    r->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80112A60);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80112B90);

extern u32 D_801253D0[];

void func_80112C24(StgRec *arg0) {
    PS1_FN(StgFn, D_801253D0[arg0->f08])(arg0);
}

extern u32 D_801253DC[];

void func_80112C60(StgRec *arg0) {
    PS1_FN(StgFn, D_801253DC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80112C9C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80112DB8);

void func_80112ED0(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (arg0->f0D == 0) {
        func_80032488(arg0);
        return;
    }
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_80112F34);

extern s16 D_8012BA70;
void func_8011304C(StgRec *r) {
    s16 temp_v0;

    temp_v0 = func_80031D5C((s32)D_8012BA70, (s32)r->f56, (s32)r->f64);
    r->f56 = (s16)(((u16)r->f56 + temp_v0) & 0xFFF);
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_80063BC8((s32)PS1_A(&r->pos), 3, 0, (s32)r->f0C);
        func_800322A8((u8 *)r, 8, 0);
        r->f09 = 1;
        r->f08 = (u8)(r->f08 + 1);
        return;
    }
    func_80032488(r);
}

void func_801130F4(StgRec *arg0) {
    if (D_800987B0 == 0) {
        func_80039E18();
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f08 = (u8)(arg0->f08 + 1);
        return;
    }
    func_80032488(arg0);
}

void func_80113158(StgRec *arg0) {
    s16 temp_v0;
    PL_WORK *pl;

    temp_v0 = func_80031D5C(arg0->f5E, arg0->f56, arg0->f64);
    arg0->f56 = (s16)(((u16)arg0->f56 + temp_v0) & 0xFFF);
    pl = (PL_WORK *)D_800B51B0;
    if ((((u32)temp_v0 << 0x10) == 0) && (func_8003A13C() == 0)) {
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->f09 = 0;
        D_800B526D &= 0x7F;
        pl->f00 |= 2;
        arg0->f08 = 1;
        return;
    }
    func_80032488(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8011146C", func_8011320C);

void func_801134B8(StgRec *);

void func_80113310(u8 *arg0) {
    if (arg0[8] == 0) {
        func_801134B8((StgRec *)arg0);
        arg0[8] = (u8)(arg0[8] + 1);
    }
}
