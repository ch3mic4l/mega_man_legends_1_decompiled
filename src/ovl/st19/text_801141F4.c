#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"
extern u16 Game_stage;
void func_8003346C(u8 *arg0);
void func_80033A28(u8 *arg0);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_80111EFC();
extern s32 D_800C4C58;
void func_8001DEE4(void);
extern s32 D_800989FC;
extern s8 D_800C1B62[];
extern s32 D_801171D0;
extern StgEnt8 D_801171D8[];
void func_8010E7B8(StgRec *);
void func_8010E7F4(StgRec *);
void func_8010E6D8(StgRec *);
s16 func_8010378C(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_801099CC(void *arg0);
void func_80031988(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern s8 D_800B5320[];
extern u8 D_80116514[];
extern u8 D_801166A4[];
extern u8 D_801166D4[];
extern u8 D_8011671C[];
extern u8 D_8011679C[];
extern u8 D_801167A0[];
void func_8010055C(void);
void func_80100780(void);
extern s8 D_800C1B61[];
extern u32 D_80116C20[];
extern u8 D_800989F8[];
void func_801007CC(void);
void func_80017C30(u32 a);
void func_8001D854(u8 a);
s32 Sce_flag_test(u32 a);
extern s16 D_80098A72;
extern u8 D_800B526D;
void func_80100820(StgRec *arg0);
void func_801008F0(StgRec *arg0);
void func_8010094C(StgRec *arg0);
void func_8001DF10(void *);
extern u8 D_801171A8[];
void func_80100954(StgRec *arg0);
extern u8 D_80117188[];
void func_801009A0(StgRec *arg0);
extern u8 D_801171B0[];
void func_801009EC(StgRec *arg0);
extern u8 D_80117190[];
void func_80100A38(StgRec *arg0);
extern u8 D_801171B8[];
void func_80100A84(StgRec *arg0);
void func_8001E20C(s32 arg0);
extern u8 D_80117198[];
void func_80100AD0(StgRec *arg0);
void func_8001DA8C(u32 arg0);
void func_80100C6C(StgRec *arg0);
extern u8 D_801171C0;
void func_80100CD0(StgRec *arg0);
void func_8001E20C(s32);
void func_80100D34(StgRec *arg0);
extern u8 D_801171C8[];
void func_80100DDC(StgRec *arg0);
extern u8 D_801171A0[];
void func_80100E28(StgRec *arg0);
extern u32 D_80117794[];
void func_80100E74(ObjHdr *arg0);
void func_8010122C(StgRec *arg0);
extern u32 D_801177C4[];
void func_8010124C(StgRec *arg0);
extern u8 D_801177D4[][16];
s32 func_8010373C(s32);
void func_80101288(StgRec *arg0);
s32 func_8010369C(s32);
void func_801012F8(StgRec *arg0);
void func_8010136C(StgRec *arg0);
void func_801013D4(StgRec *arg0);
extern u32 D_80117814[];
void func_801013F0(StgRec *arg0);
void func_8010142C(StgRec *arg0);
extern u8 D_80117880[][16];
extern u8 D_80117840[];
s32 func_8010374C(u8);
extern u8 D_801178A0[];
void func_80101484(StgRec *arg0);
u8 func_801037DC(StgRec *, s32, s32);
void func_801015E8(StgRec *arg0);
void func_801016CC(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_801016F4(StgRec *arg0);
void func_80101770(StgRec *arg0);
void func_801017EC(StgRec *arg0);
void func_80101850(StgRec *arg0);
void func_80101938(StgRec *arg0);
void func_801019F4(StgRec *arg0);
void func_80101A98(StgRec *arg0);
extern u32 D_801178B0[];
void func_80101ADC(StgRec *arg0);
void func_80101B18(StgRec *arg0);
extern u8 D_801178DC[][16];
extern u8 D_801178CC[];
void func_80101B4C(StgRec *arg0);
void func_80101FBC(StgRec *arg0);
void func_80101FE4(StgRec *arg0);
void func_8010208C(StgRec *arg0);
extern u32 D_8011790C[];
void func_80102118(StgRec *arg0);
void func_80102154(StgRec *arg0);
void func_80102578(StgRec *arg0);
void func_801025A0(StgRec *arg0);
void func_80102648(StgRec *arg0);
void func_801026AC(StgRec *arg0);
extern u32 D_80117978[];
void func_801026FC(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80102738(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80102824(StgRec *arg0);
void func_801028F8(StgRec *arg0);
u8 func_8010299C(StgRec *);
void func_80102A20(StgRec *arg0);
extern u32 D_80117988[];
void func_80102AE4(StgRec *arg0);
void func_80102B20(StgRec *arg0);
void func_80102C0C(StgRec *arg0);
void func_80102CE0(StgRec *arg0);
extern u32 D_80117994[];
void func_80102DA4(StgRec *arg0);
void func_80102DE0(StgRec *arg0);
void func_80102F34(StgRec *arg0);
void func_80102F84(StgRec *arg0);
extern u32 D_801179AC[];
void func_80102FE8(StgRec *arg0);
u32 func_8003A13C(void);
void func_80103184(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_8010320C(StgRec *arg0);
void func_801032C4(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010331C(StgRec *arg0);
extern u32 D_801179C0[];
void func_801033F0(StgRec *arg0);
void func_8010342C(StgRec *arg0);
void func_80103514(StgRec *arg0);
void func_80103594(StgRec *arg0);
extern u32 D_800B5334;
void func_80103634(StgRec *arg0);
s32 func_8010369C(s32 arg0);
s32 func_8010373C(s32 arg0);
s32 func_8010374C(u8 arg0);
extern u8 D_80117718[];
s16 func_8010378C(StgRec *arg0, s32 arg1);
void func_80104104(u8 *arg0);
void func_801044B4(u8 *arg0);
typedef struct {
    u8 pad0[0x16];
    s16 f16;
    u8 pad18[0x32C];
    u16 f344;
    u8 pad346[0x5];
    u8 f34B;
    u8 pad34C[0x1];
    u8 f34D;
    u8 pad34E[0x1];
    u8 f34F;
} St19Rec344;
PS1_LAYOUT(St19Rec344, 0x350);
void func_8010464C(St19Rec344 *arg0);
void func_80104E94(StgRec *arg0);
void func_80104F04(StgRec *arg0);
void func_800398F8();
s32 func_8004B414(u8 *);
void func_80104F34(StgRec *arg0);
void func_8010514C(StgRec *);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 D_80117AB4[];
void func_80105154(ObjHdr *h);
void func_800334C4(u8 *);
void func_801052E8(StgRec *arg0);
void func_801053B8(StgRec *arg0);
void func_80105E10(u8 *arg0);
s32 func_800302E4(u8 *, u8 *);
extern u8 D_80117AD8[];
extern u8 D_80117ADA[];
void func_801066C0(StgRec *arg0);
void func_80032304(u8 *, s32, s32);
void func_801067D0(StgRec *arg0);
void func_80106A8C(StgRec *arg0);
void func_80106AC0(StgRec *arg0);
s32 func_8001A050(s32, StgPos *);
void func_801070FC(StgRec *arg0);
void func_8010714C(StgRec *arg0);
void func_8005D6E8(u8 *);
void func_80107178(StgRec *arg0);
void func_801073C4(StgRec *arg0);
extern u32 D_80117BD4[];
void func_801073CC(ObjHdr *h);
void func_80107560(StgRec *arg0);
void func_801075B4(StgRec *arg0);
void func_80107630(StgRec *arg0);
extern u32 D_80117EBC[];
void func_801076E8(ObjHdr *arg0);
void func_80108018(StgRec *arg0);
void func_80108038(StgRec *arg0);
void func_80108044(StgRec *arg0);
void func_80108D18();
void func_8010806C(StgRec *arg0);
void func_801086F0(StgRec *arg0);
extern u32 D_8011804C[];
void func_80108F20(ObjHdr *arg0);
void func_8010977C(StgRec *arg0);
void func_80109784(StgRec *arg0);
void func_801097A8(StgRec *arg0);
void func_801097D8(StgRec *arg0);
void func_801097E0(StgRec *arg0);
void func_80109834(StgRec *arg0);
void func_80109854(StgRec *arg0);
extern u8 D_80117F17[];
extern u8 D_80117F19[];
void func_80109874(StgRec *arg0);
extern u32 D_80118070[];
void func_80109B18(ObjHdr *arg0);
void func_8010A04C(StgRec *arg0, StgFx *arg1);
void func_8010A08C(StgRec *arg0, StgFx *arg1);
extern u32 D_80118094[];
void func_8010A0BC(ObjHdr *arg0);
extern u32 D_80118164[];
void func_8010AEBC(ObjHdr *arg0);
void func_8010B320(u8 *arg0);
void func_8010C248(StgRec *arg0);
extern u32 D_8011822C[];
void func_8010C268(ObjHdr *arg0);
void func_8010C880(StgRec *arg0);
void func_8010C888(StgRec *arg0);
extern u32 D_80118258[];
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_8010C890(ObjHdr *h);
extern u32 D_80118264[];
void func_8010CB64(StgRec *arg0);
void func_8010D6D8(u8 arg0, u8 arg1);
extern u32 D_80118290[];
void func_8010D718(ObjHdr *arg0);
extern u32 D_801182D0[];
extern u32 D_8011829C[];
void func_8010D804(StgRec *arg0);
void func_80031A4C(u8 *);
void func_8010D8D4(StgRec *arg0);
extern u32 D_801182A8[];
void func_8010D950(StgRec *arg0);
void func_8010E260(ObjHdr *h);
void func_8010E5F0(StgRec *arg0);
void func_8010E764(StgRec *arg0);
void func_8010E798(StgRec *arg0);
extern u32 D_801182EC[];
void func_8010E7B8(StgRec *arg0);
void func_8010E93C(ObjHdr *h);
extern u32 D_801182F8[];
extern u32 D_80118300[];
void func_8010EAA4(ObjHdr *h);
extern s32 D_80118308[];
void func_8010EC34(StgRec *arg0);
void func_8010ED08(StgRec *h);
extern u32 D_80118328[];
extern u32 D_80118338[];
void func_8010ED28(ObjHdr *h);
extern u32 D_80118348[];
void func_8010F5EC(ObjHdr *arg0);
void func_8010FA00(StgRec *arg0);
extern u32 D_80118480[];
void func_8010FAC4(ObjHdr *arg0);
extern u32 D_80118488[];
void func_8010FB00(StgFx *arg0);
extern u8 D_8011835C[];
void func_8010FBF4(StgRec *arg0);
extern u32 D_80118494[];
void func_8010FE88(StgFx *arg0);
extern u16 D_80118370[];
void func_8010FFB0(StgRec *arg0);
extern u8 D_80118371[];
void func_8010FFF8(StgRec *arg0);
extern u32 D_801184A0[];
extern u32 D_801184A8[];
void func_80110040(ObjHdr *h);
void func_80110200(StgRec *h);
void func_80110380(StgRec *h);
extern u32 D_80118510[];
void func_801103A0(StgRec *arg0);
void Cd_enqueue_4_id(u32);
void func_8001B314(void);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001E6C0(s32, s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8001F1DC(void);
void func_8002EE90(s32, s32);
void func_80111C08(s32);
s32 func_80042238(u8 *);
u8 *func_8001EAE8(u8 *);
extern s8 D_800B51B8;
extern u8 D_800B55F8;
extern s8 D_800B5224;
extern s8 D_800B5226;
extern s16 D_800B55F0;
extern s16 D_800B55F2;
extern s16 D_800B55F4;
extern s32 D_800B55D8;
extern s16 D_800B55E8;
extern s16 D_800B55EA;
extern s16 D_800B55EC;
extern s32 D_800B55DC;
extern s32 D_800B55E0;
extern u32 D_800BC7F0;
extern u8 D_80118544[];
extern s32 D_8011856C[0x14]; /* a camera script */
extern s32 D_801185BC[0x1F7]; /* a camera script */
extern u32 D_80118D98[];
extern u32 D_80118DA8[];
void func_801103DC(StgRec *arg0);
void func_80110AB8(StgHdlRec *arg0);
u8 *func_8001EAE8(u8 *arg0);
extern s32 D_8011851C;
void func_80111C08();
void func_80111C6C();
void func_80110BD0(StgHdlRec *h);
void func_80111C6C(u8 *);
void func_80110CCC(StgHdlRec *h);
void func_80110D14(StgHdlRec *h);
void func_80110DF0(StgHdlRec *h);
void func_80110E44(StgHdlRec *h);
void func_80110F44(StgHdlRec *h);
void func_801110B4(StgHdlRec *h);
void func_80111144(StgHdlRec *h);
void func_8011119C(StgHdlRec *h);
void func_8011122C(StgHdlRec *arg0);
extern s32 D_800BC7D4;
extern s16 D_80118E88[];
void func_80111564(StgHdlRec *h);
void func_80111DE4(s32 arg0);
void func_801119DC(StgHdlRec *h);
void func_8002EE90(s32 a, s32 b);
void func_80111A78(StgHdlRec *h);
u8 *func_80031418(void);
void func_80111D50(void);
extern u32 D_8011F4A8[];
extern u8 D_8011F4D6;
extern u8 D_8011F4D4;
extern s8 D_8011F4D5;
extern u32 D_801196B0[];
extern u32 D_8011F4CC;
void func_80111E84(s32 arg0);
extern u8 D_8011F4D9;
extern u8 D_8011F4D7;
extern s8 D_8011F4D8;
extern u32 D_801197A8[];
extern u32 D_8011F4D0;
void func_80111EC0(s32 arg0);
void func_801123F8(StgHdlRec *h);
void func_8011251C(StgHdlRec *arg0);
void func_80112544(StgHdlRec *h);
void func_801126CC(StgHdlRec *h);
void func_80112738(StgHdlRec *arg0);
void func_8011277C(StgHdlRec *h);
void func_80111E84(s32 a);
void func_80111EC0(s32 a);
void func_801128E8(StgHdlRec *h);
void func_801129C8(StgHdlRec *arg0);
void func_80112A10(StgHdlRec *arg0);
void func_80112A38(StgHdlRec *arg0);
void func_80112A60(StgHdlRec *h);
void func_80112A88(StgHdlRec *arg0);
void func_80112ADC(StgHdlRec *arg0);
void func_80112B04(StgHdlRec *h);
extern u8 D_801190D8[];
extern u8 D_801197C0[];
extern u8 D_8011909C[];
void func_80112BD8(StgHdlRec *arg0);
void func_80112CC0(StgHdlRec *arg0);
void func_8002F9C4(u8 *a, u8 *b);
typedef struct {
    s16 f00;
    s16 f02;
    s16 f04;
    s16 f06;
    s16 f08;
    s16 f0A;
    s32 f0C;
    s32 f10;
} St19Rec14;
PS1_LAYOUT(St19Rec14, 0x14);
void func_801139E4(void *, St19Rec14 *, s32);
void func_80113134(StgRec *arg0);
void func_801131F0(StgRec *arg0);
void func_8011327C(StgRec *arg0);
void func_80113350(StgRec *arg0);
void func_801133E0(StgRec *arg0);
void func_80113460(StgRec *arg0);
void func_801134E4(StgRec *arg0);
void func_80113548(StgRec *arg0);
void func_801136DC(StgRec *arg0);
void func_80113708(StgRec *arg0);
void func_80113874(StgRec *arg0);
void func_80113930(StgRec *arg0);
extern s32 D_80119AE0[];
extern s32 D_80119B60[];
void func_801139E4(void *arg0, St19Rec14 *arg1, s32 arg2);
void func_80113C30(StgRec *arg0);
void func_80113CEC(StgRec *h);
void func_80113D78(StgRec *h);
void func_80113E04(StgRec *h);
void func_80113E90(StgRec *arg0);
void func_80113F24(StgRec *arg0);
void func_80113FA0(StgRec *arg0);
void func_8011400C(StgRec *arg0);
void func_80114078(StgRec *arg0);
void func_801140E4(StgRec *arg0);
extern u32 D_80119D20[];
void func_801141B8(StgRec *arg0);
void func_801146B8(u8 *, void *);
extern u8 D_800C4C48[];
extern u8 D_800C4C50;
void func_80114668(void *arg0, StgInitA *arg1, s32 arg2);
void func_80114690(void *arg0, StgInitB *arg1, s32 arg2);

/* Copies pos to pos2, fix to fix2, rot to rot2 and fAC to fAD. When f08 is 0: func_8002F9C4, sets
 * f158, f15C, f15E, f78, fAC = 0, fAD = 0xFF, clears the two halfwords at +0x4E0 and +0x4E2, calls
 * func_80114668 and func_80114690 on the sub-record at +0x4E0 with index 0, f08++. Then
 * func_801141B8 and a switch on D_800C4C50 (cases 0, 7, 9, 11, 12, 14, 16, 17): each case compares
 * the word at +0x10 of D_800C4C48 with fixed values and calls func_80114668 / func_80114690 on the
 * sub-record with fixed indices. Finally func_801146B8 and an increment of the first halfword of
 * the sub-record. */
void func_801141F4(ObjHdr *arg0) {
    u8 *scene;
    StgTabRec *sub;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    ((StgRec *)arg0)->fAD = ((StgRec *)arg0)->fAC;
    sub = (StgTabRec *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    scene = D_800C4C48; /* set here, after the byte copy and before the f08 test: as an initialiser the address is formed earlier */
    /* PS1-layout: every (scene + 0x10) read below is the scene word D_800C4C58 (+0x10 of the scene record) */
    if (((StgRec *)arg0)->f08 == 0) {
        func_8002F9C4((u8 *)arg0, NULL);
        ((StgRec *)arg0)->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, f15E is stored on top; matching form: a plain f15C = 0x200 changes the word store into a halfword store */
        ((StgRec *)arg0)->f15E = 0x4210;
        ((StgRec *)arg0)->f78 = 0;
        ((StgRec *)arg0)->fAC = 0;
        ((StgRec *)arg0)->fAD = 0xFF;
        *(u16 *)((u8 *)arg0 + 0x4E2) = 0; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x4E0) = 0; /* PS1-layout */
        func_80114668(arg0, (StgInitA *)sub, 0);
        func_80114690(arg0, (StgInitB *)sub, 0);
        ((StgRec *)arg0)->f08 += 1;
    }
    func_801141B8((StgRec *)arg0);
    switch (D_800C4C50) {
    case 0:
        if (*(s32 *)(scene + 0x10) == 1) { /* PS1-layout */
            func_80114690(arg0, (StgInitB *)sub, 0);
            func_80114668(arg0, (StgInitA *)sub, 0);
        }
        break;
    case 7:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80114668(arg0, (StgInitA *)sub, 1);
        }
        if (*(s32 *)(scene + 0x10) == 0x14) {
            func_80114690(arg0, (StgInitB *)sub, 1);
            func_80114668(arg0, (StgInitA *)sub, 2);
        }
        break;
    case 9:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80114668(arg0, (StgInitA *)sub, 3);
        }
        if (*(s32 *)(scene + 0x10) == 0x18) {
            func_80114668(arg0, (StgInitA *)sub, 4);
        }
        if (*(s32 *)(scene + 0x10) == 0x20) {
            func_80114668(arg0, (StgInitA *)sub, 0xC);
        }
        break;
    case 11:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80114690(arg0, (StgInitB *)sub, 3);
            func_80114668(arg0, (StgInitA *)sub, 5);
        }
        if (*(s32 *)(scene + 0x10) == 0x14) {
            func_80114668(arg0, (StgInitA *)sub, 5);
        }
        if (*(s32 *)(scene + 0x10) == 0x32) {
            func_80114668(arg0, (StgInitA *)sub, 5);
        }
        break;
    case 12:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80114668(arg0, (StgInitA *)sub, 5);
            func_80114690(arg0, (StgInitB *)sub, 3);
        }
        if (*(s32 *)(scene + 0x10) == 0x32) {
            func_80114668(arg0, (StgInitA *)sub, 5);
        }
        if (*(s32 *)(scene + 0x10) == 0x8C) {
            func_80114668(arg0, (StgInitA *)sub, 7);
        }
        break;
    case 14:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80114668(arg0, (StgInitA *)sub, 8);
            func_80114690(arg0, (StgInitB *)sub, 4);
        }
        if (*(s32 *)(scene + 0x10) == 0xA) {
            func_80114668(arg0, (StgInitA *)sub, 9);
            func_80114690(arg0, (StgInitB *)sub, 5);
        }
        break;
    case 16:
        if (*(s32 *)(scene + 0x10) == 0xA) {
            func_80114668(arg0, (StgInitA *)sub, 0xA);
            func_80114690(arg0, (StgInitB *)sub, 2);
        }
        if (*(s32 *)(scene + 0x10) == 0x29) {
            func_80114668(arg0, (StgInitA *)sub, 0xA);
            func_80114690(arg0, (StgInitB *)sub, 2);
        }
        if (*(s32 *)(scene + 0x10) == 0x32) {
            func_80114668(arg0, (StgInitA *)sub, 0xA);
        }
        if (*(s32 *)(scene + 0x10) == 0x46) {
            func_80114668(arg0, (StgInitA *)sub, 0xA);
            func_80114690(arg0, (StgInitB *)sub, 7);
        }
        break;
    case 17:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80114668(arg0, (StgInitA *)sub, 0xB);
            func_80114690(arg0, (StgInitB *)sub, 6);
        }
        break;
    }
    func_801146B8((u8 *)arg0, sub);
    *(u16 *)sub += 1; /* PS1-layout: the first halfword of the record at 0x4E0 */
}

extern u32 D_80119CCC[];
/* Sets fE = 0, fC = 0, fD = -1 and loads the word f04 from D_80119CCC[arg2]. */
void func_80114668(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_80119CCC[arg2];
}

extern u32 D_80119D00[];
/* Sets f11 = 0, fF = 0, f10 = -1 and loads the word f08 from D_80119D00[arg2]. */
void func_80114690(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_80119D00[arg2];
}

/* Two message-script cursors of one record (PS1-layout): a script pointer, its byte index, the byte shown last. */
typedef struct {
    u8 pad0[0x4];
    u32 f04;        /* 0x04 */
    u32 f08;        /* 0x08 */
    u8 fC;          /* 0x0C */
    s8 fD;          /* 0x0D */
    s8 fE;          /* 0x0E */
    u8 fF;          /* 0x0F */
    s8 f10;         /* 0x10 */
    s8 f11;         /* 0x11 */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x14);
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);

/* Advances two byte-string cursors. For the string at f04 with position fE: when the s8 at [fE +
 * 1] is not 0x7E, fE becomes 0 if that byte is 0x7F and fE + 1 otherwise; fC = the byte at [fE];
 * when (s8)fC differs from fD calls func_8002D320(rec->f88, 0x10000F, func_8002D404((s8)fC, 0x33,
 * 0x37, 5)); fD = fC. The same for the string at f08 with f11, fF, f10, calling func_8002D320 with
 * 0x120011. */
void func_801146B8(u8 *rec, void *cur) {
    StgRec *arg0 = (StgRec *)rec;
    StgScriptCur *arg1 = (StgScriptCur *)cur;
    s8 idx;
    s8 idx2;

    idx = arg1->fE;
    if (PS1_P(s8, arg1->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f04)[idx + 1] == 0x7F) {
            arg1->fE = 0;
        } else {
            arg1->fE = idx + 1;
        }
    }
    arg1->fC = PS1_P(u8, arg1->f04)[arg1->fE];
    if ((s8)arg1->fC != arg1->fD) {
        func_8002D320(arg0->f88, 0x10000F, func_8002D404((s8)arg1->fC, 0x33, 0x37, 5));
    }
    arg1->fD = arg1->fC;
    idx2 = arg1->f11;
    if (PS1_P(s8, arg1->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f08)[idx2 + 1] == 0x7F) {
            arg1->f11 = 0;
        } else {
            arg1->f11 = idx2 + 1;
        }
    }
    arg1->fF = PS1_P(u8, arg1->f08)[arg1->f11];
    if ((s8)arg1->fF != arg1->f10) {
        func_8002D320(arg0->f88, 0x120011, func_8002D404((s8)arg1->fF, 0x33, 0x37, 5));
    }
    arg1->f10 = arg1->fF;
}

/* When state is 0: f56 = -0x600, func_800322A8(rec, 1, 0), state++. In every case func_80033A28
 * and func_8003346C. */
void func_80114800(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->f56 = -0x600;
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
    func_80033A28((u8 *)arg0);
    func_8003346C((u8 *)arg0);
}

/* Switch on state. Case 0: sets pos to (-0x50, -1, 0x258), f56 = -0x300, func_800322A8(rec, 2, 0),
 * state++ and falls through. Case 1: func_80033A28 and func_8003346C, then returns. Case 2:
 * func_80032488. */
void func_80114864(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x50;
        arg0->pos.y = -1;
        arg0->pos.z = 0x258;
        arg0->f56 = -0x300;
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

/* Switch on state. Case 0: sets pos to (-0x50, -1, 0x258), f56 = 0x480, func_800322A8(rec, 3, 0),
 * state++ and falls through. Case 1: func_80032488, pos.x -= 2. */
void func_80114920(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x50;
        arg0->pos.y = -1;
        arg0->pos.z = 0x258;
        arg0->f56 = 0x480;
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x -= 2;
        return;
    }
}

/* Switch on state. Case 0: pos.x = -0x514, func_80032488, state++ and falls through. Case 1:
 * func_80032488, pos.x -= 1. */
void func_801149BC(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x514;
        func_80032488(arg0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x--;
        return;
    }
}

/* Switch on state. Case 0: sets pos to (-0x672, -0xA, 0x28A), func_800322A8(rec, 4, 0), state++
 * and falls through. Case 1: func_80033A28 and func_8003346C, then returns. Case 2: func_80032488. */
void func_80114A38(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x672;
        arg0->pos.y = -0xA;
        arg0->pos.z = 0x28A;
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

/* Switch on state. Case 0: pos.x = -0x9F6, pos.z = 0x186, f56 = 0x200, func_800322A8(rec, 5, 0),
 * state++ and falls through. Case 1: func_80033A28 and func_8003346C, then returns. Case 2:
 * func_80032488. */
void func_80114AEC(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x9F6;
        arg0->pos.z = 0x186;
        arg0->f56 = 0x200;
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

extern u32 D_80119D50[];

/* Runs the state handler of a stage record: calls the function that the table D_80119D50 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_80114BA0(StgRec *obj) {
    PS1_FN(StgFn, D_80119D50[obj->f09])(obj);
}

void func_8002F9C4(u8 *a, u8 *b);

/* Copies pos to pos2 (8 bytes), the words at +0x1C..0x28 to +0x34..0x40 and rot to rot2, and fAC
 * to fAD. When f08 is 0: func_8002F9C4, sets the words at 0x158 and 0x15C, the halfword at 0x15E,
 * the word at 0x78 = 0, fAC = 0, fAD = 0xFF, f08++. Then func_80114BA0. */
void func_80114BDC(ObjHdr *h) {
    u8 *b = (u8 *)(StgRec *)h; /* PS1-layout */

    *(P8 *)(b + 0x2C) = *(P8 *)(b + 0x14);
    *(s32 *)(b + 0x34) = *(s32 *)(b + 0x1C);
    *(s32 *)(b + 0x38) = *(s32 *)(b + 0x20);
    *(s32 *)(b + 0x3C) = *(s32 *)(b + 0x24);
    *(s32 *)(b + 0x40) = *(s32 *)(b + 0x28);
    *(P8 *)(b + 0x5C) = *(P8 *)(b + 0x54);
    b[0xAD] = b[0xAC];
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)(StgRec *)h, (u8 *)0);
        *(u32 *)(b + 0x158) = 0x2000200;
        *(s32 *)(b + 0x15C) = 0x200;
        *(s16 *)(b + 0x15E) = 0x4210;
        *(s32 *)(b + 0x78) = 0;
        b[0xAC] = 0;
        b[0xAD] = 0xFF;
        ((StgRec *)h)->f08++;
    }
    func_80114BA0((StgRec *)h);
}

extern u32 D_80119D68[];
void func_80115008(void *arg0, void *arg1);
/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): runs the state handler D_80119D68[f09], saves
 * the previous position, fixed-point position and rotation, then steps the animation with func_80032488 when f0D is 0 and with
 * func_80033A28 and func_8003346C otherwise, and calls func_80115008 for the object and the block at +0x4E0.
 * The same function as st19's func_80113048 (identical asm: tools/families.py). */
void func_80114CC0(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *blk;

    blk = (u8 *)obj + 0x4E0; /* PS1-layout */
    PS1_FN(StgFn, D_80119D68[obj->f09])(obj);
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    if (obj->f0D == 0) {
        func_80032488((u8 *)obj);
    } else {
        func_80033A28((u8 *)obj);
        func_8003346C((u8 *)obj);
    }
    func_80115008(obj, blk);
}

typedef struct {
    s16 f00;
    s16 f02;
    s16 f04;
    s16 f06;
    s16 f08;
    s16 f0A;
    s32 f0C;
    s32 f10;
} St19Ent;
PS1_LAYOUT(St19Ent, 0x14);

void func_80114FC4(u8 *arg0, St19Ent *arg1, s32 arg2);

/* When state is 0: f54 = 0, f56 = 0x400, f58 = 0, f158 = 0x02000200, the word at 0x15C =
 * 0x42100200, f00 |= 2, func_8002F9C4, func_800322A8(rec, 1, 0), func_80114FC4 on the sub-record
 * at f4E0 with index 1, f0D = 0, f09++, state++. */
void func_80114DAC(StgRec *arg0) {
    u8 *sub = arg0->f4E0;

    if (arg0->state == 0) {
        arg0->f54 = 0;
        arg0->f56 = 0x400;
        arg0->f58 = 0;
        arg0->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout */
        arg0->f00 |= 2;
        func_8002F9C4((u8 *)arg0, NULL);
        func_800322A8((u8 *)arg0, 1, 0);
        func_80114FC4((u8 *)arg0, (St19Ent *)sub /* PS1-layout */, 1);
        arg0->f0D = 0;
        arg0->f09++;
        arg0->state++;
    }
}

void func_800322A8(u8 *, s32, s32);

void func_800322A8(u8 *, s32, s32);

/* Switch on the stage id D_800C4C58: calls func_800322A8(rec, n, 0) and/or func_80114FC4 on the sub-record at f4E0 with index 4..8. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the plain C (the f4E0 argument formed at each call) is 12 B shorter than the target (344 B vs 356 B, 29 differing lines); the form that matched held the sub-record address in a local across func_800322A8 (the D7 device), so the PS1 build stays INCLUDE_ASM. Equivalence test: st19_func_80114E60. */
void func_80114E60(StgRec *arg0) {
    switch (D_800C4C58) {
    case 0xBA:
        func_800322A8((u8 *)arg0, 2, 0);
        func_80114FC4((u8 *)arg0, (St19Ent *)arg0->f4E0 /* PS1-layout */, 4);
        break;
    case 0xEB:
        func_80114FC4((u8 *)arg0, (St19Ent *)arg0->f4E0 /* PS1-layout */, 5);
        break;
    case 0x104:
        func_800322A8((u8 *)arg0, 3, 0);
        func_80114FC4((u8 *)arg0, (St19Ent *)arg0->f4E0 /* PS1-layout */, 6);
        break;
    case 0x17C:
        func_80114FC4((u8 *)arg0, (St19Ent *)arg0->f4E0 /* PS1-layout */, 7);
        break;
    case 0x1F4:
        func_800322A8((u8 *)arg0, 4, 0);
        break;
    case 0x168:
    case 0x214:
        func_80114FC4((u8 *)arg0, (St19Ent *)arg0->f4E0 /* PS1-layout */, 8);
        break;
    case 0x258:
        func_800322A8((u8 *)arg0, 5, 0);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_801141F4", func_80114E60);
#endif

extern s32 D_80119E68[];

/* Sets f08 = -1, f02 = -1, and f04, f00, f0A, f06 to 0, and loads f0C and f10 from D_80119E68[arg2]. */
void func_80114FC4(u8 *arg0, St19Ent *arg1, s32 arg2) {
    arg1->f08 = -1;
    arg1->f02 = -1;
    arg1->f04 = 0;
    arg1->f00 = 0;
    arg1->f0A = 0;
    arg1->f06 = 0;
    arg1->f0C = D_80119E68[arg2];
    arg1->f10 = D_80119E68[arg2];
}

/* Advances two halfword-string cursors in a StgTabRec. For the string at f0C with index f04: when
 * the s16 at [f04 + 1] is not 0x3FFF, f04 becomes 0 if that value is 0x7FFF and f04 + 1 otherwise;
 * f00 = the u16 at [f04]; when (s16)f00 differs from f02 calls func_8002D320(rec->f88, 0x110010,
 * func_8002D404(value, 0x2A, 0x40, 6)); f02 = f00. The same for the string at f10 with f0A, f06,
 * f08, using 0x130012. */
void func_80115008(void *arg0, void *arg1) {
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

/* When state is 0: f56 = -0x380, func_800322A8(rec, 1, 0), state++. In every case func_80033A28
 * and func_8003346C. */
void func_80115154(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->f56 = -0x380;
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
    func_80033A28((u8 *)arg0);
    func_8003346C((u8 *)arg0);
}

/* When state is 0: func_800322A8(rec, 1, 0), state++. In every case func_80032488. */
void func_801151B8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
    func_80032488(arg0);
}
void func_80032488(void *);

/* When state is 0: func_800322A8(rec, 2, 0), state++. In every case func_80032488. */
void func_8011520C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state += 1;
    }
    func_80032488(arg0);
}
void func_80032488(void *);

/* When state is 0: f56 = -0x400, func_800322A8(rec, 3, 0), state++. In every case func_80032488. */
void func_80115260(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->f56 = -0x400;
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
    func_80032488(arg0);
}

/* When state is 0: func_800322A8(rec, 4, 0), state++. In every case func_80032488. */
void func_801152BC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
    func_80032488(arg0);
}

void func_80115310(StgRec *arg0) {}

void func_80115318(StgRec *arg0) {}

void func_80115320(StgRec *arg0) {}

/* Stage-object handler (table caller not visible in C): state 0 and 2..6 each
 * select an animation (func_800322A8 index 5, 6, 7, 8, 9, 0xA respectively) and
 * set state to 1; then steps the animation with func_80032488. State 1 only steps. */
void func_80115328(StgRec *rec) {
    switch (rec->state) {
    case 0:
        func_800322A8((u8 *)rec, 5, 0);
        rec->state = 1;
        break;
    case 2:
        func_800322A8((u8 *)rec, 6, 0);
        rec->state = 1;
        break;
    case 3:
        func_800322A8((u8 *)rec, 7, 0);
        rec->state = 1;
        break;
    case 4:
        func_800322A8((u8 *)rec, 8, 0);
        rec->state = 1;
        break;
    case 5:
        func_800322A8((u8 *)rec, 9, 0);
        rec->state = 1;
        break;
    case 6:
        func_800322A8((u8 *)rec, 0xA, 0);
        rec->state = 1;
        break;
    }
    func_80032488(rec);
}

void func_801153D4(StgRec *arg0) {}

/* Switch on state. Case 0: f56 = -0x200, func_800322A8(rec, 0xB, 0), state++ and falls through.
 * Case 1: func_80033A28 and func_8003346C, then returns. Case 2: func_80032488. */
void func_801153DC(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->f56 = -0x200;
        func_800322A8((u8 *)arg0, 0xB, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

void func_80033A28(u8 *arg0);
void func_8003346C(u8 *arg0);

/* Switch on state. Case 0: func_800322A8(rec, 0xC, 0), state++ and falls through. Case 1:
 * func_80033A28 and func_8003346C, then returns. Case 2: func_80032488. */
void func_80115480(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0xC, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

/* Switch on state. Case 0: f56 = -0x300, func_800322A8(rec, 0xD, 0), state++ and falls through.
 * Case 1: func_80033A28 and func_8003346C, then returns. Case 2: func_80032488. */
void func_8011551C(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->f56 = -0x300;
        func_800322A8((u8 *)arg0, 0xD, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)arg0);
        func_8003346C((u8 *)arg0);
        return;
    case 2:
        func_80032488(arg0);
        return;
    }
}

/* Switch on state. Case 0: f56 = -0x300, func_800322A8(rec, 0xE, 0), state++ and falls through.
 * Case 1: func_80032488. */
void func_801155C0(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->f56 = -0x300;
        func_800322A8((u8 *)arg0, 0xE, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        return;
    }
}

/* Switch on state. Case 0: f56 = 0x480, func_800322A8(rec, 0xF, 0), state++ and falls through.
 * Case 1: func_80032488, pos.x -= 2. */
void func_80115634(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->f56 = 0x480;
        func_800322A8((u8 *)arg0, 0xF, 0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x -= 2;
        return;
    }
}

/* Switch on state. Case 0: pos.x = -0x4E2, func_80032488, state++ and falls through. Case 1:
 * func_80032488, pos.x -= 1. */
void func_801156B8(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        arg0->pos.x = -0x4E2;
        func_80032488(arg0);
        arg0->state++;
        /* fallthrough */
    case 1:
        func_80032488(arg0);
        arg0->pos.x--;
        return;
    }
}

/* Calls func_80033A28 and func_8003346C on the record. */
void func_80115734(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80033A28(arg0);
    func_8003346C(arg0);
}

/* Switch on state. Case 0: func_800322A8(rec, 0x10, 0), state++ and falls through. Case 1:
 * func_80032488. */
void func_80115764(StgRec *arg0) {
    switch (arg0->state) {
    case 0:
        func_800322A8((u8 *)arg0, 0x10, 0);
        arg0->state = (u8) (arg0->state + 1);
        /* fallthrough */
    case 1:
        func_80032488((u8 *)arg0);
        return;
    }
}

/* Stage-object handler (table caller not visible in C): state 0 sets pos.x and
 * f56 and starts animation 0x11; states 1 and 2 start animation 0x12 / 0x13; each
 * moves to state 3, where only func_80032488 (animation step) runs. */
void func_801157D0(StgRec *rec) {
    switch (rec->state) {
    case 0:
        rec->pos.x = -0xAF0;
        rec->f56 = -0x400;
        func_800322A8((u8 *)rec, 0x11, 0);
        rec->state = 3;
        break;
    case 1:
        func_800322A8((u8 *)rec, 0x12, 0);
        rec->state = 3;
        break;
    case 2:
        func_800322A8((u8 *)rec, 0x13, 0);
        rec->state = 3;
        break;
    case 3:
        func_80032488(rec);
        break;
    }
}

extern u32 D_8011A3A8[];

/* Runs the state handler of a stage record: calls the function that the table D_8011A3A8 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_80115888(StgRec *obj) {
    PS1_FN(StgFn, D_8011A3A8[obj->f09])(obj);
}

void func_80116088(u8 *, StgTabRec *);
void func_80116038(void *arg0, StgInitB *arg1, s32 arg2);
void func_80116060(void *arg0, StgInitA *arg1, s32 arg2);

/* Same start as func_801141F4 (copies pos, fix, rot and fAC; when f08 is 0 the initialisation with
 * func_80116060 on the sub-record at +0x4E0 with index 0 and func_80116038 with index 0x1B,
 * f08++), then func_80115888 and a switch on D_800C4C50 (cases 0, 1, 3, 4, 6, 7, 8, 9, 15, 17):
 * each case compares the word at +0x10 of D_800C4C48 with fixed values and calls func_80116060 /
 * func_80116038 on the sub-record with fixed indices. Finally func_80116088 and an increment of
 * the first halfword of the sub-record. */
void func_801158C4(ObjHdr *arg0) {
    u8 *scene;
    StgTabRec *sub;

    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    ((StgRec *)arg0)->fAD = ((StgRec *)arg0)->fAC;
    sub = (StgTabRec *)((u8 *)arg0 + 0x4E0); /* PS1-layout */
    scene = D_800C4C48; /* set here, after the byte copy and before the f08 test: as an initialiser the address is formed earlier */
    /* PS1-layout: every (scene + 0x10) read below is the scene word D_800C4C58 (+0x10 of the scene record) */
    if (((StgRec *)arg0)->f08 == 0) {
        func_8002F9C4((u8 *)arg0, NULL);
        ((StgRec *)arg0)->f158 = 0x02000200;
        *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: the word over f15C and f15E, f15E is stored on top; matching form: a plain f15C = 0x200 changes the word store into a halfword store */
        ((StgRec *)arg0)->f15E = 0x4210;
        ((StgRec *)arg0)->f78 = 0;
        ((StgRec *)arg0)->fAC = 0;
        ((StgRec *)arg0)->fAD = 0xFF;
        *(u16 *)((u8 *)arg0 + 0x4E2) = 0; /* PS1-layout */
        *(u16 *)((u8 *)arg0 + 0x4E0) = 0; /* PS1-layout */
        func_80116060(arg0, (StgInitA *)sub, 0);
        func_80116038(arg0, (StgInitB *)sub, 0x1B);
        ((StgRec *)arg0)->f08 += 1;
    }
    func_80115888((StgRec *)arg0);
    switch (D_800C4C50) {
    case 0:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116060(arg0, (StgInitA *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0x32) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0x46) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0x5A) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0x6E) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0x82) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0x96) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0xD2) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0xE6) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0xFA) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        break;
    case 1:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0xA) {
            func_80116038(arg0, (StgInitB *)sub, 0);
        }
        if (*(s32 *)(scene + 0x10) == 0x1E) {
            func_80116038(arg0, (StgInitB *)sub, 1);
            func_80116060(arg0, (StgInitA *)sub, 2);
        }
        break;
    case 3:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116060(arg0, (StgInitA *)sub, 3);
            func_80116038(arg0, (StgInitB *)sub, 2);
        }
        break;
    case 4:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116038(arg0, (StgInitB *)sub, 2);
            func_80116060(arg0, (StgInitA *)sub, 3);
        }
        if (*(s32 *)(scene + 0x10) == 0xA) {
            func_80116038(arg0, (StgInitB *)sub, 3);
        }
        if (*(s32 *)(scene + 0x10) == 0x14) {
            func_80116038(arg0, (StgInitB *)sub, 4);
            func_80116060(arg0, (StgInitA *)sub, 4);
        }
        break;
    case 6:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116060(arg0, (StgInitA *)sub, 5);
        }
        if (*(s32 *)(scene + 0x10) == 0x14) {
            func_80116038(arg0, (StgInitB *)sub, 6);
        }
        if (*(s32 *)(scene + 0x10) == 0x3C) {
            func_80116038(arg0, (StgInitB *)sub, 0x11);
        }
        if (*(s32 *)(scene + 0x10) == 0x5A) {
            func_80116038(arg0, (StgInitB *)sub, 0x11);
        }
        if (*(s32 *)(scene + 0x10) == 0xC8) {
            func_80116038(arg0, (StgInitB *)sub, 0x12);
        }
        if (*(s32 *)(scene + 0x10) == 0x118) {
            func_80116038(arg0, (StgInitB *)sub, 0x12);
        }
        if (*(s32 *)(scene + 0x10) == 0x145) {
            func_80116038(arg0, (StgInitB *)sub, 0x13);
        }
        if (*(s32 *)(scene + 0x10) == 0x186) {
            func_80116038(arg0, (StgInitB *)sub, 0x14);
        }
        break;
    case 7:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116060(arg0, (StgInitA *)sub, 3);
        }
        if (*(s32 *)(scene + 0x10) == 5) {
            func_80116038(arg0, (StgInitB *)sub, 2);
        }
        break;
    case 8:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116060(arg0, (StgInitA *)sub, 6);
        }
        if (*(s32 *)(scene + 0x10) == 5) {
            func_80116038(arg0, (StgInitB *)sub, 7);
        }
        if (*(s32 *)(scene + 0x10) == 0x14) {
            func_80116038(arg0, (StgInitB *)sub, 8);
        }
        if (*(s32 *)(scene + 0x10) == 0x46) {
            func_80116038(arg0, (StgInitB *)sub, 0x15);
        }
        if (*(s32 *)(scene + 0x10) == 0xAA) {
            func_80116038(arg0, (StgInitB *)sub, 0x16);
        }
        if (*(s32 *)(scene + 0x10) == 0xFA) {
            func_80116038(arg0, (StgInitB *)sub, 0x17);
        }
        if (*(s32 *)(scene + 0x10) == 0x12C) {
            func_80116038(arg0, (StgInitB *)sub, 0x17);
        }
        if (*(s32 *)(scene + 0x10) == 0x17C) {
            func_80116038(arg0, (StgInitB *)sub, 0x18);
        }
        break;
    case 9:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116038(arg0, (StgInitB *)sub, 9);
            func_80116060(arg0, (StgInitA *)sub, 7);
        }
        if (*(s32 *)(scene + 0x10) == 0xA) {
            func_80116038(arg0, (StgInitB *)sub, 0xA);
        }
        if (*(s32 *)(scene + 0x10) == 0x20) {
            func_80116038(arg0, (StgInitB *)sub, 0xC);
            func_80116060(arg0, (StgInitA *)sub, 8);
        }
        if (*(s32 *)(scene + 0x10) == 0x32) {
            func_80116038(arg0, (StgInitB *)sub, 0xD);
            func_80116060(arg0, (StgInitA *)sub, 9);
        }
        break;
    case 15:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116038(arg0, (StgInitB *)sub, 0xC);
            func_80116060(arg0, (StgInitA *)sub, 7);
        }
        if (*(s32 *)(scene + 0x10) == 0x28) {
            func_80116038(arg0, (StgInitB *)sub, 0xE);
            func_80116060(arg0, (StgInitA *)sub, 0xA);
        }
        if (*(s32 *)(scene + 0x10) == 0x46) {
            func_80116038(arg0, (StgInitB *)sub, 0xE);
        }
        if (*(s32 *)(scene + 0x10) == 0x6E) {
            func_80116038(arg0, (StgInitB *)sub, 0x1A);
        }
        break;
    case 17:
        if (*(s32 *)(scene + 0x10) == 1) {
            func_80116038(arg0, (StgInitB *)sub, 0xF);
            func_80116060(arg0, (StgInitA *)sub, 0xB);
        }
        if (*(s32 *)(scene + 0x10) == 0xE6) {
            func_80116038(arg0, (StgInitB *)sub, 5);
        }
        break;
    }
    func_80116088((u8 *)arg0, sub);
    *(u16 *)sub += 1; /* PS1-layout: the first halfword of the record at 0x4E0 */
}

extern u32 D_8011A308[];
/* Sets f11 = 0, fF = 0, f10 = -1 and loads the word f08 from D_8011A308[arg2]. */
void func_80116038(void *arg0, StgInitB *arg1, s32 arg2) {
    arg1->f11 = 0;
    arg1->fF = 0;
    arg1->f10 = -1;
    arg1->f08 = D_8011A308[arg2];
}

extern u32 D_8011A378[];
/* Sets fE = 0, fC = 0, fD = -1 and loads the word f04 from D_8011A378[arg2]. */
void func_80116060(void *arg0, StgInitA *arg1, s32 arg2) {
    arg1->fE = 0;
    arg1->fC = 0;
    arg1->fD = -1;
    arg1->f04 = D_8011A378[arg2];
}

/* The same function as st17's func_801091EC (identical asm: tools/families.py).
 * The same function as st0a's func_8010FA88 (identical asm: tools/families.py). */
void func_80116088(u8 *h, StgTabRec *cur) {
    StgRec *arg0 = (StgRec *)h;
    StgScriptCur *arg1 = (StgScriptCur *)cur;
    s8 idx; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */
    s8 idx2; /* matching: the index locals stay signed bytes (an s32 idx changes twelve listing lines and frame offsets; an s32 idx2 changes eighteen lines and shrinks the function from 328 to 320 bytes) */

    idx = arg1->fE;
    /* `arg1->f04` is read 3 times: cached in a local it gives 8 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, arg1->f04)[idx + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f04)[idx + 1] == 0x7F) {
            arg1->fE = 0;
        } else {
            arg1->fE = idx + 1;
        }
    }
    arg1->fC = PS1_P(u8, arg1->f04)[arg1->fE];
    if ((s8)arg1->fC != arg1->fD) {
        func_8002D320(arg0->f88, 0x110010, func_8002D404((s8)arg1->fC, 0x2A, 0x40, 6));
    }
    arg1->fD = arg1->fC;
    idx2 = arg1->f11;
    /* `arg1->f08` is read 3 times: cached in a local it gives 7 differing lines (328 -> 324 B) (formlint) */
    if (PS1_P(s8, arg1->f08)[idx2 + 1] != 0x7E) {
        if (PS1_P(s8, arg1->f08)[idx2 + 1] == 0x7F) {
            arg1->f11 = 0;
        } else {
            arg1->f11 = idx2 + 1;
        }
    }
    arg1->fF = PS1_P(u8, arg1->f08)[arg1->f11];
    if ((s8)arg1->fF != arg1->f10) {
        func_8002D320(arg0->f88, 0x130012, func_8002D404((s8)arg1->fF, 0x2A, 0x40, 6));
    }
    arg1->f10 = arg1->fF;
}
