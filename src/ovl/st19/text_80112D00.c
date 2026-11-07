#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/st19_rec14.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "playerpos.h"
#include "actoranim.h"
#include "plwork.h"
#include "ovl/titlectl.h"
#include "stgreq_ids.h"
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
u8 Stg_player_in_front_box(StgRec *, s32, s32);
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
void Cd_enqueue_2(s32, s32, s32);
s32 Cd_is_busy(void);
void func_8001E3F0(s32);
void func_8001F580(s32, s32, s32);
void func_80042314(u8 *);
extern u8 D_80098788[];
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D[];
extern u8 D_800C3570;
extern u8 D_800C3571;
extern u8 D_8011F4DC;
extern u8 D_8011F4E0;

void func_80030150(s32 *fix, s16 *pos);

/* Switch on state (the player record is D_800B51B0).
 * 0: when D_80098788[0] == 0 and func_80042238(player) != 0: player kind = 3, f09 = 1, savedFix = (0x02300000, 0xFFFF0000, 0x017C0000), fBD |= 0x10, func_80030150(&savedFix, &savedPos); f170 and f171 are kept in D_8011F4DC and D_8011F4E0, then cleared; savedRot = (0, 0x400, 0); f448 = 0x30; func_8001E3F0(0xF), func_8001E6C0(0, 0, 0), func_8002EE90(0x56, 0x80), Moji_work_stop_all(); state++.
 * 1: func_8001F580(0xB6, 1, 1), state++. 2: when Cd_is_busy() == 0: Cd_enqueue_4_id(0x20010014), state++. 3: when func_8001D878() != 0: f0C = 5, state++. 4: when --f0C == 0: state++.
 * 5: func_80017C30(5), player f00 |= 2, state++, falls into 6: func_80112BD8(rec), state++, falls into 7: when D_80098A72 == 0 and (the byte at cb == 0xFF or func_8001DE84() != 0): func_80017C30(0xB), state = 0xA. Falls into 10.
 * 10: func_80112CC0(rec), func_8001EC0C(), func_8001F070(). When state == 0xA and D_80098A72 == 0: sets D_800C356C = 2, D_800C356E = 0x19, D_800C356F = 3, D_800C3560, D_800C3562, D_800C3564, D_800C356A, D_800C356D[0] = 0, D_800C3571 = 0xFF, D_800C3570 = 2; f00 = 0; savedFix = (0x01040000, 0xFFFF0000, 0x017C0000); player f170 and f171 = D_8011F4DC and D_8011F4E0; func_80030150(&savedFix, &savedPos); savedRot = 0; func_8002EE90(0x56, 0x80); Cd_enqueue_2(0, 1, 0); func_80042314(player). */
void func_80112D00(StgHdlRec *arg0) {
    TitleCtl *c = (TitleCtl *)arg0;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 lo170; /* u8: a full-width local (u32 or s32) differs by 1 line, same size (score 200) */
    u8 lo171; /* u8 as lo170: a full-width local differs by 1 line, same size (score 200) */

    switch (c->state) {
    case 0:
        if (D_80098788[0] == 0 && func_80042238(D_800B51B0) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedFix.x = 0x02300000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0x017C0000;
            pl->fBD |= 0x10;
            func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
            lo170 = pl->f170;
            lo171 = pl->f171;
            pl->savedRot.y = 0x400;
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->f448 = 0x30;
            pl->f171 = 0;
            pl->f170 = 0;
            D_8011F4DC = lo170;
            D_8011F4E0 = lo171;
            func_8001E3F0(0xF);
            func_8001E6C0(0, 0, 0);
            func_8002EE90(0x56, 0x80);
            Moji_work_stop_all();
            c->state++;
        }
        return;
    case 1:
        func_8001F580(0xB6, 1, 1);
        c->state++;
        return;
    case 2:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010014);
            c->state++;
        }
        return;
    case 3:
        if (func_8001D878() != 0) {
            c->f0C = 5;
            c->state++;
        }
        return;
    case 4:
        if (--c->f0C == 0) {
            c->state++;
        }
        return;
    case 5:
        func_80017C30(5);
        pl->f00 |= 2;
        c->state++;
        /* fallthrough */
    case 6:
        func_80112BD8((StgHdlRec *)c); /* via c, not arg0 (no second copy of the pointer) */
        c->state++;
        /* fallthrough */
    case 7:
        if (D_80098A72 == 0 && (*PS1_P(u8, c->cb) == 0xFF || func_8001DE84() != 0)) {
            func_80017C30(0xB);
            c->state = 0xA;
        }
        /* fallthrough */
    case 10:
        func_80112CC0((StgHdlRec *)c);
        func_8001EC0C();
        func_8001F070();
        if (c->state == 0xA && D_80098A72 == 0) {
            D_800C356C = 2; /* stored first to match: the constant 2 is then loaded before 0x19 and 3 */
            D_800C356E = 0x19;
            D_800C356F = 3;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D[0] = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = 2;
            c->f00 = 0;
            pl->savedFix.x = 0x01040000;
            pl->savedFix.y = 0xFFFF0000;
            pl->savedFix.z = 0x017C0000;
            pl->f170 = D_8011F4DC;
            pl->f171 = D_8011F4E0;
            func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->savedRot.y = 0;
            func_8002EE90(0x56, 0x80);
            Cd_enqueue_2(0, 1, 0);
            func_80042314(D_800B51B0);
        }
        break;
    default:
        return;
    }
}

extern u32 D_80119858[];
void func_80113A2C(void *arg0, void *arg1);

#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 0a336001a is the equivalence proof (no functest). */
/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): runs the state handler D_80119858[f09], saves
 * the previous position, fixed-point position and rotation, then steps the animation with func_80032488 when f0D is 0 and with
 * func_80033A28 and func_8003346C otherwise, and calls func_80113A2C for the object and the block at +0x4E0. */
void func_80113048(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    u8 *blk;

    blk = (u8 *)obj + 0x4E0; /* PS1-layout */
    PS1_FN(StgFn, D_80119858[obj->f09])(obj);
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    if (obj->f0D == 0) {
        func_80032488((u8 *)obj);
    } else {
        func_80033A28((u8 *)obj);
        func_8003346C((u8 *)obj);
    }
    func_80113A2C(obj, blk);
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_80113048);
#endif

void func_8002F9C4(u8 *a, u8 *b);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_801139E4(void *, St19Rec14 *, s32);

/* If state == 0: f54, f56, f58 = 0; f158 = 0x02000200; the word at +0x15C = 0x42100200; f00 |= 2; func_8002F9C4(rec, &f03); func_800322A8(rec, 2, 0); func_801139E4(rec, f4E0, 0); f0D = 0; f0E++, f09++, state++. */
#ifdef NON_MATCHING
void func_80113134(StgRec *r) {
    u8 *sub = r->f4E0;

    if (r->state == 0) {
        r->f54 = 0;
        r->f56 = 0;
        r->f58 = 0;
        r->f158 = 0x02000200;
        /* device: cast word store at +0x15C, refused 2026-11-04 */
        *(u32 *)((u8 *)r + 0x15C) /* PS1-layout */ = 0x42100200; /* PS1-layout */
        r->f00 |= 2;
        func_8002F9C4((u8 *)r, &r->f03);
        func_800322A8((u8 *)r, 2, 0);
        func_801139E4((u8 *)r, (St19Rec14 *)sub, 0);
        r->f0D = 0;
        r->f0E++;
        r->f09++;
        r->state++;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_80113134);
#endif

extern s32 D_800C4C58;

/* Switch on D_800C4C58. 0x5A: func_801139E4(rec, rec + 0x4E0, 1), f0E = 0. 0x9B: func_800322A8(rec, 3, 0). Then if f0E != 0: the halfword at +0x18 -= 3. */
void func_801131F0(StgRec *h) {
    u8 *p = (u8 *)h;
    u8 *buf;

    buf = p + 0x4E0;
    switch (D_800C4C58) {
    case 0x5A:
        func_801139E4(p, (St19Rec14 *)buf, 1);
        *(s8 *)(p + 0x0E) = 0;
        break;
    case 0x9B:
        func_800322A8(p, 3, 0);
        break;
    }
    if (*(s8 *)(p + 0x0E) != 0) {
        *(u16 *)(p + 0x18) = (u16)(*(u16 *)(p + 0x18) - 3);
    }
}

/* If state == 0: func_800322A8(rec, 4, 0); func_801139E4(rec, rec + 0x4E0, 4); f108 = 0x13; pos.x = -100; the halfword at +0x18 = 100; f56 = 0x400; f0D = 0; state++. Then if D_800C4C58 == 0xA: func_801139E4(rec, rec + 0x4E0, 8); if it == 0x16: func_801139E4(rec, rec + 0x4E0, 7).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_8011327C(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    s32 *mode;
    u8 *s1 = (u8 *)r + 0x4E0; /* PS1-layout */

    if (r->state == 0) {
        func_800322A8((u8 *)r, 4, 0);
        func_801139E4(r, (St19Rec14 *)s1, 4);
        r->f108 = 0x13;
        r->pos.x = -100;
        *(s16 *)((u8 *)r + 0x18) = 100; /* PS1-layout */
        r->f56 = 0x400;
        r->f0D = 0;
        r->state++;
    }
    mode = &D_800C4C58;
    if (*mode == 0xA) {
        func_801139E4(r, (St19Rec14 *)s1, 8);
    }
    if (*mode == 0x16) {
        func_801139E4(r, (St19Rec14 *)s1, 7);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_8011327C);
#endif

/* If state == 0: func_800322A8(rec, 5, 0); f108 = 4; func_801139E4(rec, rec + 0x4E0, 7); f0D = 0; state++. Then if D_800C4C58 == 0xA: func_801139E4(rec, rec + 0x4E0, 8).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80113350(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    u8 *sub;

    sub = (u8 *)r + 0x4E0; /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 5, 0);
        r->f108 = 4;
        func_801139E4(r, (St19Rec14 *)sub, 7);
        r->f0D = 0;
        r->state = (u8) (r->state + 1);
    }
    if (D_800C4C58 == 0xA) {
        func_801139E4(r, (St19Rec14 *)sub, 8);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_80113350);
#endif


/* Switch on D_800C4C58, then func_801139E4(rec, rec + 0x4E0, v) with v = 0xB for 0x28 and 5, 0xC for 0x14, 0xD for 0x5A, 0xE for 0x69. Other values do nothing. */
void func_801133E0(StgRec *r) {
    s32 sel;
    u8 *sub = (u8 *)r + 0x4E0; /* PS1-layout */

    switch (D_800C4C58) {
    case 0x28:
    case 5:
        sel = 0xB;
        break;
    case 0x14:
        sel = 0xC;
        break;
    case 0x5A:
        sel = 0xD;
        break;
    case 0x69:
        sel = 0xE;
        break;
    default:
        return;
    }
    func_801139E4(r, (St19Rec14 *)sub, sel);
}

/* In state 0 calls func_800322A8(rec, 6, 0), clears f0D and advances the state. Then, while D_800C4C58 is 0xA or 0x1E, calls func_801139E4
 * (argument 0xF) on the block at +0x4E0. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the final-use sub-record address removes D7; 120 / 132 B, 12 differing lines. */
void func_80113460(StgRec *actor) {
    if (actor->state == 0) {
        func_800322A8((u8 *)actor, 6, 0);
        actor->f0D = 0;
        actor->state++;
    }
    if (D_800C4C58 == 0xA || D_800C4C58 == 0x1E) {
        func_801139E4(actor, (St19Rec14 *)actor->f4E0, 0xF);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_80113460);
#endif

/* When D_800C4C58 is 1, 0x1E, 0x32 or 0x50: calls func_801139E4(record, record + 0x4E0, 0x11). */
void func_801134E4(StgRec *r) {
    u8 *sub = r->f4E0;
    s32 stage = D_800C4C58;

    if (stage == 0x1E || (stage < 0x1F ? stage == 1 : (stage == 0x32 || stage == 0x50))) {
        func_801139E4((u8 *)r, (St19Rec14 *)sub, 0x11);
    }
}

/* If state == 0: func_800322A8(rec, 7, 0); func_801139E4(rec, rec + 0x4E0, 0x12); f0D = 0; state++. Then func_801139E4(rec, rec + 0x4E0, 0x13) when D_800C4C58 == 5, and (..., 0x12) when it == 0x3C.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80113548(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    u8 *sub;
    s32 *pv;

    sub = (u8 *)r + 0x4E0; /* PS1-layout */
    if (r->state == 0) {
        func_800322A8((u8 *)r, 7, 0);
        func_801139E4(r, (St19Rec14 *)sub, 0x12);
        r->f0D = 0;
        r->state = (u8) (r->state + 1);
    }
    pv = &D_800C4C58;
    if (*pv == 5) {
        func_801139E4(r, (St19Rec14 *)sub, 0x13);
    }
    if (*pv == 0x3C) {
        func_801139E4(r, (St19Rec14 *)sub, 0x12);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_80113548);
#endif

/* Stage-object handler (handler-table caller not visible in C): on the first
 * frame (state 0) sets the animation via func_800322A8 and sub-record 0x4E0 to
 * entry 0x14, clears f0D and advances state; then, by scene timer D_800C4C58
 * (0x1E, 0x87, 0x8C/0x96), switches the sub-record to entry 0x15/0x16/0x17.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801135FC(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    St19Rec14 *sub;

    sub = (St19Rec14 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    if (rec->state == 0) {
        func_800322A8((u8 *)rec, 8, 0);
        func_801139E4(rec, sub, 0x14);
        rec->f0D = 0;
        rec->state++;
    }
    switch (D_800C4C58) {
    case 0x1E:
        func_801139E4(rec, sub, 0x15);
        break;
    case 0x87:
        func_801139E4(rec, sub, 0x16);
        break;
    case 0x8C:
    case 0x96:
        func_801139E4(rec, sub, 0x17);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_801135FC);
#endif

/* If state == 0: pos.z = 0x12C, f0D = 0, state++. */
void func_801136DC(StgRec *r) {
    if (r->state == 0) {
        r->pos.z = 0x12C;
        r->f0D = 0;
        r->state += 1;
    }
}

/* If state == 0: func_800322A8(rec, 9, 0); func_801139E4(rec, f4E0, 0x18); pos.z = 0x64; f0D = 0; state++. Then switch on D_800C4C58: 0x69 and 0xA: func_801139E4(rec, f4E0, 0x19); 0x50: (..., 0x1A); 0xAA: (..., 0x18).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 8a8aadb21 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80113708(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    StgTabRec *t = (StgTabRec *)r->f4E0;

    if (r->state == 0) {
        func_800322A8((u8 *)r, 9, 0);
        func_801139E4(r, (St19Rec14 *)t, 0x18);
        r->pos.z = 0x64;
        r->f0D = 0;
        r->state++;
    }
    switch (D_800C4C58) {
    case 0x69:
    case 0xA:
        func_801139E4(r, (St19Rec14 *)t, 0x19);
        break;
    case 0x50:
        func_801139E4(r, (St19Rec14 *)t, 0x1A);
        break;
    case 0xAA:
        func_801139E4(r, (St19Rec14 *)t, 0x18);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_80113708);
#endif

/* Stage-object handler (handler-table caller not visible in C): switches on scene
 * timer D_800C4C58; at 0xA starts animation 0xA (func_800322A8) and sets the
 * sub-record at +0x4E0 to entry 0x19, at 0x69 sets it to entry 0x18. No return value.
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 8a8aadb21 is the equivalence proof. */
#ifdef NON_MATCHING
void func_801137F0(StgRec *rec) {
    /* device: early address held across calls (D7), refused */
    u8 *buf = rec->f4E0;

    switch (D_800C4C58) {
    case 0xA:
        func_800322A8((u8 *)rec, 0xA, 0);
        func_801139E4((u8 *)rec, (St19Rec14 *)buf, 0x19);
        break;
    case 0x69:
        func_801139E4((u8 *)rec, (St19Rec14 *)buf, 0x18);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_801137F0);
#endif

/* Switch on D_800C4C58. 0x9B: func_800322A8(rec, 0xB, 0), f114 = 0x14, func_801139E4(rec, rec + 0x4E0, 0x1B), f0D = 0. 0xAA: func_801139E4(rec, rec + 0x4E0, 0x1C). 0xC8: func_801139E4(rec, rec + 0x4E0, 0x1D).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80113874(StgRec *r) {
    /* device: early address held across calls (D7), refused */
    u8 *sub;

    sub = (u8 *)r + 0x4E0; /* PS1-layout */
    switch (D_800C4C58) {
    case 0x9B:
        func_800322A8((u8 *)r, 0xB, 0);
        r->f114 = 0x14;
        func_801139E4(r, (St19Rec14 *)sub, 0x1B);
        r->f0D = 0;
        break;
    case 0xAA:
        func_801139E4(r, (St19Rec14 *)sub, 0x1C);
        break;
    case 0xC8:
        func_801139E4(r, (St19Rec14 *)sub, 0x1D);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_80113874);
#endif

/* First call (state 0): sets pos to (0x3C, 0, 0x96) and f56 to 0, calls func_800322A8(rec, 1, 0), sets f114 to 7, calls func_801139E4
 * (argument 0x1F) on the block at +0x4E0, clears f0D and advances f0E and the state. Afterwards, while f0E is nonzero, subtracts 8 from
 * pos.z. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80113930(StgRec *rec) {
    u8 *sub_rec;

    sub_rec = (u8 *)rec + 0x4E0; /* PS1-layout */
    if (rec->state == 0) {
        rec->pos.x = 0x3C;
        rec->pos.y = 0;
        rec->pos.z = 0x96;
        rec->f56 = 0;
        func_800322A8((u8 *)rec, 1, 0);
        rec->f114 = 7;
        func_801139E4(rec, (St19Rec14 *)sub_rec, 0x1F);
        rec->f0D = 0;
        rec->f0E = (u8) (rec->f0E + 1);
        rec->state = (u8) (rec->state + 1);
    }
    if ((s8) rec->f0E != 0) {
        rec->pos.z = (s16) (rec->pos.z - 8);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_80112D00", func_80113930);
#endif

extern s32 D_80119AE0[];
extern s32 D_80119B60[];

/* Init of the record sub: f04, f00, f0A, f06 = 0; f08, f02 = -1; f0C = D_80119AE0[idx]; f10 = D_80119B60[idx]. */
void func_801139E4(void *owner, St19Rec14 *sub, s32 idx) {
    sub->f04 = 0;
    sub->f00 = 0;
    sub->f0A = 0;
    sub->f06 = 0;
    sub->f08 = -1;
    sub->f02 = -1;
    sub->f0C = D_80119AE0[idx];
    sub->f10 = D_80119B60[idx];
}

void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
/* Steps two halfword streams of the record tab. Stream A is at f0C with index f04, stream B at f10 with index f0A. For each: when the entry after the current one is not 0x3FFF, the index goes back to 0 if that entry is 0x7FFF, else index++. The current entry is stored in f00 (A) or f06 (B); when it differs from the last value (f02 or f08), func_8002D320(rec->f88, 0x10000F for A, 0x120011 for B, func_8002D404(value, 0x33, 0x37, 5)) is called. The last value (f02 or f08) is then updated. */
void func_80113A2C(void *rec, void *tab) {
    StgTabRec *t = (StgTabRec *)tab;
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
        func_8002D320(((StgRec *)rec)->f88, 0x10000F, func_8002D404((s16)val, 0x33, 0x37, 5));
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
        func_8002D320(((StgRec *)rec)->f88, 0x120011, func_8002D404((s16)val, 0x33, 0x37, 5));
    }
    t->f08 = (s16)t->f06;
}

/* If state == 0: f56 = -0x600, func_800322A8(rec, 1, 0), state++. Then func_80033A28(rec), func_8003346C(rec). */
void func_80113B78(StgRec *r) {
    if (r->state == 0) {
        r->f56 = -0x600;
        func_800322A8((u8 *)r, 1, 0);
        r->state = (u8) (r->state + 1);
    }
    func_80033A28((u8 *)r);
    func_8003346C((u8 *)r);
}

/* If state == 0: func_800322A8(rec, 1, 0), state++. Then func_80032488(rec). */
void func_80113BDC(StgRec *r) {
    if (r->state == 0) {
        func_800322A8((u8 *)r, 1, 0);
        r->state = (u8) (r->state + 1);
    }
    func_80032488(r);
}

/* Switch on state. 0: pos = (-0x5A, -0x23, 0x154), f56 = -0x1C0, func_800322A8(rec, 2, 0), state++, falls into 1: func_80033A28(rec), func_8003346C(rec). 2: func_80032488(rec). */
void func_80113C30(StgRec *r) {
    switch (r->state) {
    case 0:
        r->pos.x = -0x5A;
        r->pos.y = -0x23;
        r->pos.z = 0x154;
        r->f56 = -0x1C0;
        func_800322A8((u8 *)r, 2, 0);
        r->state = (u8) (r->state + 1);
        /* fallthrough */
    case 1:
        func_80033A28((u8 *)r);
        func_8003346C((u8 *)r);
        return;
    case 2:
        func_80032488(r);
        return;
    }
}

/* Switch on state (byte +0x0A). 0: halfwords +0x14 = -0x1E, +0x16 = -1, +0x18 = 0x122, +0x56 = -0x200; func_800322A8(rec, 3, 0); state++; falls into 1: func_80032488(rec). */
void func_80113CEC(StgRec *h) {
    u8 *p = (u8 *)h;
    u8 st;

    st = p[0x0A];
    switch (st) {                              /* irregular */
    case 0:
        *(s16 *)(p + 0x14) = -0x1E;
        *(s16 *)(p + 0x16) = -1;
        *(s16 *)(p + 0x18) = 0x122;
        *(s16 *)(p + 0x56) = -0x200;
        func_800322A8(p, 3, 0);
        p[0x0A] = (u8) (p[0x0A] + 1);
        /* fallthrough */
    case 1:
        func_80032488(p);
        return;
    }
}

/* Switch on state (byte +0x0A). 0: halfwords +0x14 = -0x1E, +0x16 = -1, +0x18 = 0x122, +0x56 = -0x3C0; func_800322A8(rec, 4, 0); state++; falls into 1: func_80032488(rec). */
void func_80113D78(StgRec *h) {
    u8 *p = (u8 *)h;
    u8 st;

    st = p[0x0A];
    switch (st) {                              /* irregular */
    case 0:
        *(s16 *)(p + 0x14) = -0x1E;
        *(s16 *)(p + 0x16) = -1;
        *(s16 *)(p + 0x18) = 0x122;
        *(s16 *)(p + 0x56) = -0x3C0;
        func_800322A8(p, 4, 0);
        p[0x0A] = (u8) (p[0x0A] + 1);
        /* fallthrough */
    case 1:
        func_80032488(p);
        return;
    }
}

/* Switch on state (byte +0x0A). 0: halfwords +0x14 = -0x1E, +0x16 = -1, +0x18 = 0x122, +0x56 = 0x400; func_800322A8(rec, 5, 0); state++; falls into 1: func_80032488(rec). */
void func_80113E04(StgRec *h) {
    u8 *p = (u8 *)h;
    u8 st;

    st = p[0x0A];
    switch (st) {                              /* irregular */
    case 0:
        *(s16 *)(p + 0x14) = -0x1E;
        *(s16 *)(p + 0x16) = -1;
        *(s16 *)(p + 0x18) = 0x122;
        *(s16 *)(p + 0x56) = 0x400;
        func_800322A8(p, 5, 0);
        p[0x0A] = (u8) (p[0x0A] + 1);
        /* fallthrough */
    case 1:
        func_80032488(p);
        return;
    }
}

/* Switch on state. 0: pos = (-0x1E, -1, 0x122), func_800322A8(rec, 6, 0), state++, falls into 1: func_80032488(rec), pos.x -= 2. */
void func_80113E90(StgRec *r) {
    switch (r->state) {
    case 0:
        r->pos.x = -0x1E;
        r->pos.y = -1;
        r->pos.z = 0x122;
        func_800322A8((u8 *)r, 6, 0);
        r->state++;
        /* fallthrough */
    case 1:
        func_80032488(r);
        r->pos.x -= 2;
        return;
    }
}

/* Switch on state. 0: pos.x = -0x4B0, func_80032488(rec), state++, falls into 1: func_80032488(rec), pos.x--. */
void func_80113F24(StgRec *r) {
    switch (r->state) {
    case 0:
        r->pos.x = -0x4B0;
        func_80032488(r);
        r->state++;
        /* fallthrough */
    case 1:
        func_80032488(r);
        r->pos.x--;
        return;
    }
}

/* Switch on state. 0: func_800322A8(rec, 7, 0), state++, falls into 1: func_80032488(rec). */
void func_80113FA0(StgRec *r) {
    switch (r->state) {
    case 0:
        func_800322A8((u8 *)r, 7, 0);
        r->state = (u8) (r->state + 1);
        /* fallthrough */
    case 1:
        func_80032488((u8 *)r);
        return;
    }
}

/* Switch on state. 0: func_800322A8(rec, 8, 0), state++, falls into 1: func_80032488(rec). */
void func_8011400C(StgRec *r) {
    switch (r->state) {
    case 0:
        func_800322A8((u8 *)r, 8, 0);
        r->state = (u8) (r->state + 1);
        /* fallthrough */
    case 1:
        func_80032488((u8 *)r);
        return;
    }
}

/* Switch on state. 0: func_800322A8(rec, 9, 0), state++, falls into 1: func_80032488(rec). */
void func_80114078(StgRec *r) {
    switch (r->state) {
    case 0:
        func_800322A8((u8 *)r, 9, 0);
        r->state = (u8) (r->state + 1);
        /* fallthrough */
    case 1:
        func_80032488((u8 *)r);
        return;
    }
}

/* Switch on state. 0: pos.x = -0xA5A, f56 = 0x4FC, the halfword at +0x18 = 0x15E, func_800322A8(rec, 0xA, 0), state = 2. 1: func_800322A8(rec, 0xB, 0), state = 3. 2: func_80033A28(rec), func_8003346C(rec). 3: func_80032488(rec). */
void func_801140E4(StgRec *r) {
    switch (r->state) {
    case 0:
        r->pos.x = -0xA5A;
        r->f56 = 0x4FC;
        *(s16 *)((u8 *)r + 0x18) = 0x15E; /* PS1-layout */
        func_800322A8((u8 *)r, 0xA, 0);
        r->state = 2;
        break;
    case 1:
        func_800322A8((u8 *)r, 0xB, 0);
        r->state = 3;
        break;
    case 2:
        func_80033A28((u8 *)r);
        func_8003346C((u8 *)r);
        break;
    case 3:
        func_80032488((u8 *)r);
        break;
    }
}

extern u32 D_80119D20[];

/* Runs the state handler of a stage record: calls the function that the table D_80119D20 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_801141B8(StgRec *obj) {
    PS1_FN(StgFn, D_80119D20[obj->f09])(obj);
}
