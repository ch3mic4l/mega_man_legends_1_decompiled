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
extern u8 D_800C4C48[];
void func_8010D7E8(StgRec *r);

void func_8010D2E8(StgRec *r, s32 arg1) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 n;
    u8 nx; /* the advanced step, stored once at the shared tail (a plain r->f08++ in each arm is not cross-jumped like the original) */
    u8 *scene = D_800C4C48;

    if (scene[0] == 0) {
        r->f08 = 0x1B;
    }
    switch (r->f08) {
    case 0:
        func_8010D7E8(r);
        nx = r->f08 + 1;
        goto store;
    case 1:
        if (scene[9] /* PS1-layout: byte 9 of the scene record */ == 2) {
            pl->f00 &= 0xFD;
            nx = r->f08 + 1;
            goto store;
        }
        break;
    case 2:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x2A);
            goto settle;
        }
        break;
    case 3:
    case 5:
    case 9:
    case 16:
    case 18:
    case 20:
    case 22:
    case 24:
        if (!(D_80098A58 & 0x08000000)) {
            nx = r->f08 + 1;
            goto store;
        }
        break;
    case 4:
        func_80053A08(0, 0x2B);
        goto settle;
    case 6:
        func_80053A08(0, 0x2C);
        goto settle;
    case 7:
    case 13:
    case 26:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001F158();
            pl->f00 |= 2;
            nx = r->f08 + 1;
            goto store;
        }
        break;
    case 8:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x2D);
            goto settle;
        }
        break;
    case 10:
        func_80053A08(0, 0x2E);
        goto settle;
    case 11:
        if (!(D_80098A58 & 0x08000000)) {
            s32 t = *(s32 *)(scene + 0x1C); /* PS1-layout: word at +0x1C of the scene record */
            if (t >= 0x103) {
                r->f08++;
                func_8001F158();
                pl->f00 |= 2;
            } else if (t < 0x100) {
                *(s32 *)(scene + 0x1C) = 0x100; /* PS1-layout */
            }
        }
        break;
    case 12:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            pl->f00 &= 0xFD;
            func_80053A08(0, 0x2F);
            goto settle;
        }
        break;
    case 14:
        if (scene[9] /* PS1-layout: byte 9 of the scene record */ == 6) {
            nx = r->f08 + 1;
            goto store;
        }
        break;
    case 15:
        n = func_80031BEC((SVECTOR *)&r->pos, (SVECTOR *)&pl->pos, r->f56, r->f64);
        r->f56 = (r->f56 + n) & 0xFFF;
        if ((s16)n == 0 && func_8003A13C() == 0) {
            func_80053A08(0, 0x32);
            pl->f00 &= 0xFD;
            func_800322A8((u8 *)r, 8, 0); /* a second copy of the call: the shared one below sits behind its own argument setup */
            goto tail;
        }
        break;
    case 17:
        func_80053A08(0, 0x59);
        nx = r->f08 + 1;
        goto store;
    case 19:
        func_80053A08(0, 0x33);
        goto settle;
    case 21:
        func_80053A08(0, 0x34);
        goto settle;
    case 23:
        func_80053A08(0, 0x35);
        goto settle;
    case 25:
        func_80053A08(0, 0x36);
settle:
        func_800322A8((u8 *)r, 8, 0);
tail:
        r->f09 = 0;
        nx = r->f08 + 1;
store:
        r->f08 = nx;
        break;
    case 27:
        r->f02 = 0x14;
        r->f04 = 2;
        r->f03 = 0x80;
        *(u32 *)((u8 *)r + 0xC) = 0; /* PS1-layout: word store; named byte stores for these four bytes change 8 listing lines and grow the function by 12 bytes */
        *(u32 *)((u8 *)r + 0x8) = 0; /* PS1-layout: word store; the same holds for these four bytes (each group was tried separately) */
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010D680);

s32 func_80048E6C(u8 *arg0);
extern s32 D_8012518C;

void func_8010D7E8(StgRec *r) {
    s32 t;

    r->f56 = -0xC8;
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
    r->f10 = PS1_A(&D_8012518C);
    func_800322A8((u8 *)r, 0, 0);
    r->f09 = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010D8A4);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010D9D4);

extern u32 D_80125198[];

void func_8010DA68(StgRec *arg0) {
    PS1_FN(StgFn, D_80125198[arg0->f08])(arg0);
}

extern u32 D_801251A4[];

void func_8010DAA4(StgRec *arg0) {
    PS1_FN(StgFn, D_801251A4[arg0->f08])(arg0);
}

void func_8010DAE0(StgRec *arg0) {
    StgMove *m = (StgMove *)arg0;

    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, NULL);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    m->rot.x = 0;
    m->rot.z = 0;
    m->fix.x = (s32)((u32)m->pos.x << 16);
    m->fix.y = (s32)((u32)m->pos.y << 16);
    arg0->f78 = 0;
    arg0->f10 = 0;
    arg0->f44 = 0;
    arg0->f46 = 0;
    arg0->f15E = 0x4210;
    m->fix.z = (s32)((u32)m->pos.z << 16);
    m->pos2.y = (u16)m->pos.y;
    m->pos2.z = (u16)m->pos.z;
    m->rot2.x = (u16)m->rot.x;
    m->rot2.y = (u16)m->rot.y;
    m->rot2.z = (u16)m->rot.z;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    m->pos2.x = (u16)m->pos.x;
    arg0->f48 = 0;
    arg0->f4C = 0;
    arg0->f4E = 0;
    arg0->f50 = 0;
    arg0->f09 = 0;
    arg0->f64 = 0x80;
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
    arg0->f08 = (u8)(arg0->f08 + 1);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010DBF4);

void func_8010DD0C(StgRec *arg0) {
    func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
    if (arg0->f0D == 0) {
        func_80032488(arg0);
        return;
    }
    func_800322A8((u8 *)arg0, (s8)arg0->f0E, 0);
    arg0->f0D = 0;
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010DD70);

extern s16 D_8012BA30;
void func_8010DE88(StgRec *r) {
    s16 temp_v0;

    temp_v0 = func_80031D5C((s32)D_8012BA30, (s32)r->f56, (s32)r->f64);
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

void func_8010DF30(StgRec *arg0) {
    if (D_800987B0 == 0) {
        func_80039E18();
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->f08 = (u8)(arg0->f08 + 1);
        return;
    }
    func_80032488(arg0);
}

extern u8 D_800B526D;
void func_8010DF94(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010E048);

extern u32 D_801251CC[];

void func_8010E0E0(StgRec *arg0) {
    PS1_FN(StgFn, D_801251CC[arg0->f08])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010E11C);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010E234);

INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010D2E8", func_8010E34C);
