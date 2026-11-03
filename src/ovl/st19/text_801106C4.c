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
extern s16 D_800B55F2;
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
void func_8001A008(u16, s32, s32);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *);
extern s8 D_800A395C;
void func_80111D50(void);

s32 Cd_is_busy(void);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_6(s32 arg0);
void func_8003786C(u16);

void func_8002EE90(s32 a, s32 b);

extern s8 D_800C356C;
extern s16 D_800C3564;
extern s16 D_800C3562;
extern s16 D_800C3560;
extern s16 D_800C356A;
extern s8 D_800C356D[];
extern u8 D_800C3571;
extern u8 D_800C3570;

/* Switch on f05. Case 0: when D_80098A72 is 0 calls Cd_enqueue_2(0, 1, 0) and func_8002EE90(0x7E,
 * 0x80), f05++. Case 1: func_80042314(pl), pl->f76 = 0, pl->f00 |= 3, f05++. Case 2: when f0B is 0
 * calls Cd_enqueue_6(0xB5); f05++ in either case. Case 3: waits while f0B is 0 and Cd_is_busy() is
 * nonzero, else f05++. Case 4: func_8003697C, D_800A395C = 1, func_80039820, sets a block of
 * D_800C356x globals, f05++. Case 5: func_8003786C for 0x1B, 0x1C, 0x1D, 0x25, 0x26, 0x27, then
 * func_80111D50, func_8001A008(0x26, 0, 0), func_80017C30(2), f00 = 0. After the switch, when
 * state is nonzero: func_8001EC0C and func_8001F070. */
void func_801106C4(StgRec *h) {
    StgRec *arg0 = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f05) {
    case 0:
        if (D_80098A72 == 0) {
            Cd_enqueue_2(0, 1, 0);
            func_8002EE90(0x7E, 0x80);
            arg0->f05++;
        }
        break;
    case 1:
        func_80042314((u8 *)pl);
        pl->f76 = 0;
        pl->f00 |= 3;
        arg0->f05++;
        break;
    case 2:
        if (arg0->f0B == 0) {
            Cd_enqueue_6(0xB5);
        }
        arg0->f05++;
        break;
    case 3:
        if (arg0->f0B == 0 && Cd_is_busy() != 0) {
            break;
        }
        arg0->f05++;
        break;
    case 4:
        func_8003697C();
        D_800A395C = 1;
        func_80039820();
        D_800C356C = -1;
        D_800C356E = 0x19;
        D_800C3560 = -0xCE4;
        D_800C3562 = -1;
        D_800C3564 = -0x99C;
        D_800C356A = 0xC00;
        D_800C356F = 0;
        D_800C356D[0] = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 0xFF;
        arg0->f05++;
        break;
    case 5:
        func_8003786C(0x1B);
        func_8003786C(0x1C);
        func_8003786C(0x1D);
        func_8003786C(0x25);
        func_8003786C(0x26);
        func_8003786C(0x27);
        func_80111D50();
        func_8001A008(0x26, 0, 0);
        func_80017C30(2U);
        arg0->f00 = 0;
        break;
    }
    if (arg0->state != 0) {
        func_8001EC0C();
        func_8001F070();
    }
}

void func_80111C6C(u8 *);

/* When f10 is 0xEB: sets the saved position and fixed position of the PL_WORK, f448 = 0x80, f00 |=
 * 2. Then savedPos.x += 3 and savedFix.x = (s16 x) << 16. When f10 >= 0xEC and (f10 & 0xF) is 0
 * calls func_8001A050(0x90, &savedPos). Finally func_80111C6C(pl). */
void func_801108C8(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *rec = (StgRec *)h;
    s16 camX; /* narrow: the asm stores the halfword before shifting it, an s32 local changes 1 line */
    s32 frame;
    /* reading f10 through a pointer keeps the original's second load; two plain rec->f10 reads share one load and the function is 8 bytes shorter */
    s32 *frameP = &rec->f10;

    if (*frameP == 0xEB) {
        pl->f448 = 0x80;
        pl->savedPos.x = -0x1C2;
        pl->savedPos.z = 0x64;
        pl->savedFix.x = -0x01C20000;
        pl->savedPos.y = 0;
        pl->savedFix.y = 0;
        pl->savedFix.z = 0x640000;
        pl->savedRot.x = 0;
        pl->savedRot.y = 0xC00;
        pl->savedRot.z = 0;
        pl->f00 |= 2;
    }
    camX = pl->savedPos.x + 3;
    pl->savedPos.x = camX;
    pl->savedFix.x = (u32)camX << 16;
    frame = *frameP;
    if (frame >= 0xEC && (frame & 0xF) == 0) {
        func_8001A050(0x90, &((PL_WORK *)D_800B51B0)->savedPos);
    }
    func_80111C6C((u8 *)pl);
}
void func_80111C08(s32);

void func_80111C08(s32);

extern s32 D_800B55D8;
extern s16 D_800B55E8;

extern s16 D_800B55E8;
extern s32 D_800B55D8;

/* Switch on f10: 0, 0x14, 0x46, 0x3C and 0x5A call func_80111C08 with 1, 2, 2, 3 and 4; case 0
 * also sets D_800B55E8 = -0x352 and D_800B55D8 = -0x03520000. Then savedPos.x += 4 and savedFix.x
 * = (s16 x) << 16; when (f10 & 0xF) is 0 calls func_8001A050(0x90, &D_800B55E8). Finally
 * func_80111C6C(pl). */
void func_801109C0(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 state = rec->f10;
    s16 camX; /* narrow: the asm stores the halfword before shifting it; an s32 local changes 1 line */

    switch (state) {
    case 0:
        D_800B55E8 = -0x352;
        D_800B55D8 = -0x03520000;
        func_80111C08(1);
        break;
    case 0x14:
        func_80111C08(2);
        break;
    case 0x46:
        func_80111C08(2);
        break;
    case 0x3C:
        func_80111C08(3);
        break;
    case 0x5A:
        func_80111C08(4);
        break;
    }
    camX = pl->savedPos.x + 4;
    pl->savedPos.x = camX;
    pl->savedFix.x = (u32)camX << 16;
    if ((rec->f10 & 0xF) == 0) {
        func_8001A050(0x90, PS1_P(StgPos, PS1_A(&D_800B55E8))); /* PS1-layout: D_800B55E8 starts the StgPos at Player_work + 0x438, wider than the declared s16 */
    }
    func_80111C6C((u8 *)pl);
}

void func_80110AB8(StgHdlRec *arg0) {}
extern u8 D_800B55F8;

extern u8 D_800B55F8;
extern u8 D_800B55F8;

/* Switch on f10. Case 0: D_800B55E8 = -0xC8, D_800B55D8 = -0xC80000, D_800B55F8 = 0x81,
 * func_80111C08(5). Cases 2 and 8: func_8001A050(0x90, savedPos). Case 0xA: func_80111C08(6).
 * Case 0x28: func_80111C08(7). Case 0x3A: func_80111C08(5). Case 0x6E: D_800B55F8 = 0x82,
 * func_80111C08(8). Then func_80111C6C(D_800B51B0). */
void func_80110AC0(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;

    switch (rec->f10) {
    case 0:
        D_800B55E8 = -0xC8;
        D_800B55D8 = -0xC80000;
        D_800B55F8 = 0x81;
        func_80111C08(5);
        break;
    case 2:
    case 8:
        func_8001A050(0x90, PS1_P(StgPos, PS1_A(&D_800B55E8))); /* PS1-layout: D_800B55E8 starts the StgPos at Player_work + 0x438, wider than the declared s16 */
        break;
    case 0xA:
        func_80111C08(6);
        break;
    case 0x28:
        func_80111C08(7);
        break;
    case 0x3A:
        func_80111C08(5);
        break;
    case 0x6E:
        D_800B55F8 = 0x82;
        func_80111C08(8);
        break;
    }
    func_80111C6C(D_800B51B0);
}

u8 *func_8001EAE8(u8 *arg0);
extern s32 D_8011851C;

/* When f10 is 0: the records at f2C and f30 get f09 = 1 and state = 0, then func_80111C08(9). When
 * f10 is 0x3A: func_8001EAE8(&D_8011851C), and the record at f24 gets f09 = 0 and state = 0. Then
 * func_80111C6C. */
void func_80110BD0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    switch (arg0->f10) {
    case 0x0:
        PS1_P(StgRec, arg0->f2C)->f09 = 1;
        PS1_P(StgRec, arg0->f2C)->state = 0;
        PS1_P(StgRec, arg0->f30)->f09 = 1;
        PS1_P(StgRec, arg0->f30)->state = 0;
        func_80111C08(9);
        break;
    case 0x3A:
        func_8001EAE8((u8 *)&D_8011851C);
        PS1_P(StgRec, arg0->f24)->f09 = 0;
        PS1_P(StgRec, arg0->f24)->state = 0;
        break;
    }
    func_80111C6C(D_800B51B0);
}

/* When f10 is 0: sets savedPos.y = -5 and savedFix.y = 0xFFFB0000, and the record at f24 gets f09
 * = 2 and state = 0. Does not call func_80111C6C. */
void func_80110C88(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->savedPos.y = -5;
        ((PL_WORK *)D_800B51B0)->savedFix.y = 0xFFFB0000;
        /* f24 is read as a raw word of the record, twice: the plain arg0->f24 makes cc1 hoist its load above the
           two global stores (4 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x24) /* PS1-layout */)->f09 = 2;
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x24) /* PS1-layout */)->state = 0;
    }
}

/* When f10 is 0: D_800B55F8 = 0x83 and func_80111C08(0xA). Then func_80111C6C. */
void func_80110CCC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B55F8 = 0x83;
        func_80111C08(0xA);
    }
    func_80111C6C(D_800B51B0);
}

/* Switch on f10. Case 0: the record at f24 gets f09 = 3 and state = 0, func_80111C08(0xA).
 * Case 10: D_800B55F8 = 0x84, func_80111C08(0xB). Case 0x14: func_80111C08(0xC). Then func_80111C6C. */
void func_80110D14(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 v;

    v = arg0->f10;
    switch (v) {
    case 0:
        PS1_P(StgRec, arg0->f24)->f09 = 3;
        PS1_P(StgRec, arg0->f24)->state = 0;
        func_80111C08(0xA);
        break;
    case 10:
        D_800B55F8 = 0x84;
        func_80111C08(0xB);
        break;
    case 0x14:
        func_80111C08(0xC);
        break;
    }
    func_80111C6C(D_800B51B0);
}

/* When f10 is 0: sets savedPos.x = -0x12C and savedFix.x = 0xFED40000, and the record at f24 gets
 * f09 = 4 and state = 0. */
void func_80110DAC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->savedPos.x = -0x12C;
        ((PL_WORK *)D_800B51B0)->savedFix.x = 0xFED40000;
        /* f24 is read as a raw word of the record, twice: the plain arg0->f24 makes cc1 hoist its load above the
           two global stores (4 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x24) /* PS1-layout */)->f09 = 4;
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x24) /* PS1-layout */)->state = 0;
    }
}

/* When f10 is 0: D_800B55E8 = -0xB4, D_800B55D8 = 0xFF4C0000, func_80111C08(0xE). Then
 * func_80111C6C. */
void func_80110DF0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B55E8 = -0xB4;
        D_800B55D8 = 0xFF4C0000;
        func_80111C08(0xE);
    }
    func_80111C6C(D_800B51B0);
}

extern s32 D_800B55DC;
extern s16 D_800B55EA;

/* Switch on f10. Case 5: D_800B55EA = -7, D_800B55DC = 0xFFF90000, D_800B55F8 = 0x85,
 * func_80111C08(0xF), and the record at f24 gets f09 = 5 and state = 0. Case 0xA:
 * func_80111C08(0x10). Case 0x5C: func_80111C08(0x11). Then func_80111C6C. */
void func_80110E44(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    switch (arg0->f10) {
    case 5:
        D_800B55EA = -7;
        D_800B55DC = 0xFFF90000;
        D_800B55F8 = 0x85;
        func_80111C08(0xF);
        PS1_P(StgRec, arg0->f24)->f09 = 5;
        PS1_P(StgRec, arg0->f24)->state = 0;
        break;
    case 0x0A:
        func_80111C08(0x10);
        break;
    case 0x5C:
        func_80111C08(0x11);
        break;
    }
    func_80111C6C(D_800B51B0);
}

/* When f10 is 0: sets savedPos.x = -0x12C and savedFix.x = 0xFED40000, and the record at f24 gets
 * f09 = 6 and state = 0. */
void func_80110F00(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->savedPos.x = -0x12C;
        ((PL_WORK *)D_800B51B0)->savedFix.x = 0xFED40000;
        /* f24 is read as a raw word of the record, twice: the plain arg0->f24 makes cc1 hoist its load above the
           two global stores (4 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x24) /* PS1-layout */)->f09 = 6;
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x24) /* PS1-layout */)->state = 0;
    }
}

/* When f10 is 0: D_800B55E8 = -0xB4, D_800B55D8 = 0xFF4C0000, D_800B55F8 = 0x86,
 * func_80111C08(0x11), and the record at f24 gets f09 = 7 and state = 0. When f10 is 0x14:
 * func_80111C08(0x12). Then func_80111C6C. */
void func_80110F44(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        D_800B55E8 = -0xB4;
        D_800B55D8 = 0xFF4C0000;
        D_800B55F8 = 0x86;
        func_80111C08(0x11);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 7;
        PS1_P(StgRec, ((StgRec *)h)->f24)->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x14) {
        func_80111C08(0x12);
    }
    func_80111C6C(D_800B51B0);
}

/* When f10 is 0: sets savedPos.x = -0x12C and savedFix.x = 0xFED40000, and the record at f24 gets
 * f09 = 8 and state = 0. */
void func_80110FE0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->savedPos.x = -0x12C;
        ((PL_WORK *)D_800B51B0)->savedFix.x = 0xFED40000;
        /* f24 is read as a raw word of the record, twice: the plain arg0->f24 makes cc1 hoist its load above the
           two global stores (4 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x24) /* PS1-layout */)->f09 = 8;
        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x24) /* PS1-layout */)->state = 0;
    }
}

void func_8003187C(u8 *arg0);
extern u8 D_80118530[0x14];

/* When f10 is 0: savedPos.z = 0x12C, savedFix.z = 0x012C0000, f448 = 0x84, the record at f24 gets
 * f09 = 9 and state = 0, func_8001EAE8(D_80118530). When f10 is 0x262: func_8003187C on the record
 * at f28. */
void func_80111024(StgHdlRec *h) {
    /* h is cast at each use: a StgRec * local makes cc1 keep the argument in a0 (7 lines differ). */
    if (((StgRec *)h)->f10 == 0) {
        ((PL_WORK *)D_800B51B0)->savedPos.z = 0x12C;
        ((PL_WORK *)D_800B51B0)->savedFix.z = 0x012C0000;
        ((PL_WORK *)D_800B51B0)->f448 = 0x84;
        /* f24 is read as a raw word of the record, twice: the plain ((StgRec *)h)->f24 makes cc1 hoist its load above the
           global stores (11 lines differ). */
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24) /* PS1-layout */)->f09 = 9;
        PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24) /* PS1-layout */)->state = 0;
        func_8001EAE8(D_80118530);
    }
    if (((StgRec *)h)->f10 == 0x262) {
        func_8003187C(PS1_P(u8, ((StgRec *)h)->f28));
    }
}
extern s16 D_800B55EC;
extern s32 D_800B55E0;

/* When f10 is 0: D_800B55E8 = -0xF0, D_800B55EC = 0x64, D_800B55D8 = -0xF00000, D_800B55E0 =
 * 0x640000, func_80111C08(0), and the record at f24 gets f09 = 0xA and state = 0. Then
 * func_80111C6C. */
void func_801110B4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800B55E8 = -0xF0;
        D_800B55EC = 0x64;
        D_800B55D8 = -0xF00000;
        D_800B55E0 = 0x640000;
        func_80111C08(0);
        PS1_P(StgRec, arg0->f24)->f09 = 0xA;
        PS1_P(StgRec, arg0->f24)->state = 0;
    }
    func_80111C6C(D_800B51B0);
}

/* When f10 is 0: the record at f24 gets f09 = 0xB and state = 0. When f10 is 0x82: the record at
 * f24 gets f09 = 0xC and state = 0. */
void func_80111144(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 0xB;
        PS1_P(StgRec, ((StgRec *)h)->f24)->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x82) {
        PS1_P(StgRec, ((StgRec *)h)->f24)->f09 = 0xC;
        PS1_P(StgRec, ((StgRec *)h)->f24)->state = 0;
    }
}

/* Switch on f10. Case 0: D_800B55F8 = 0x87, func_80111C08(0x14). Case 0x18: func_80111C08(0x19).
 * Cases 0x4A and 0x64: func_80111C08(0x15). Then func_80111C6C. */
void func_8011119C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s32 temp_v1;

    temp_v1 = arg0->f10;
    switch (temp_v1) {                              /* irregular */
    case 0x0:
        D_800B55F8 = 0x87;
        func_80111C08(0x14);
        break;
    case 0x18:
        func_80111C08(0x19);
        break;
    case 0x4A:
    case 0x64:
        func_80111C08(0x15);
        break;
    }
    func_80111C6C(D_800B51B0);
}

/* When f10 is 0: the record at f24 gets f09 = 0xD and state = 0. */
void func_8011122C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        /* NEEDED: arg0->f24 is read twice; caching it in a local instead changes 6 lines and the size, 48 -> 40 B. */
        PS1_P(StgRec, arg0->f24)->f09 = 0xD;
        PS1_P(StgRec, arg0->f24)->state = 0;
    }
}
u8 *func_80031618(void);
extern s32 D_800BC7D4;
extern s16 D_80118E88[];

/* Switch on f10. Case 0: the records at f2C and f30 get f09 = 2 and state = 0. Case 0xA: fills two
 * func_80031618 effect records (kind 1, f2 = 5, f0C = 5, f0E = 2, f1C = 0x1C2, f1E = -0x26E, f0D =
 * 0, f20 = 0x1D for the first and -0x20 for the second), each only when non-NULL. Case 0x3C:
 * f06++. After the switch, when f06 is nonzero: D_800BC7D4 = D_80118E88[(halfword at scratchpad
 * 0x2) & 3] << 16. */
void func_8011125C(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;
    StgFx *fx;

    switch (r->f10) {
    case 0:
        /* r->f2C is read twice, as the original does: caching it in a local changes 8 lines and shrinks the function from 360 to 352 bytes */
        PS1_P(StgRec, r->f2C)->f09 = 2;
        PS1_P(StgRec, r->f2C)->state = 0;
        /* likewise r->f30: a local changes 7 lines and shrinks the function from 360 to 356 bytes */
        PS1_P(StgRec, r->f30)->f09 = 2;
        PS1_P(StgRec, r->f30)->state = 0;
        break;
    case 0xA:
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = 0x1C2;
            fx->f1E = -0x26E;
            fx->f0D = 0;
            fx->f20 = 0x1D;
        }
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = 0x1C2;
            fx->f1E = -0x26E;
            fx->f0D = 0;
            fx->f20 = -0x20;
        }
        break;
    case 0x3C:
        r->f06++;
        break;
    }
    if (r->f06 != 0) {
        D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 16);
    }
}

void func_80111B1C(s32, s32);

/* When f10 is 0: clears mask 0x02 of the first byte of the records at f2C and f30 and calls
 * func_80111B1C(0, 0). In every case: D_800BC7D4 = D_80118E88[(u16 at scratchpad 0x2) & 3] << 17. */
void func_801113C4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        s32 m = ~2; /* a register mask: the plain `&= ~2` is an andi 0xFD and the asm keeps -3 in a0 */
        *(u8 *)PS1_P(StgRec, arg0->f2C) &= m;
        *(u8 *)PS1_P(StgRec, arg0->f30) &= m;
        func_80111B1C(0, 0);
    }
    D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
}

/* On f10 == 0: D_800B55F8 = 0x89, func_80111C08(0x16), func_80111B1C(1, 1); on 0xA: func_80111C08(0x17); on 0x32:
 * D_800B55F8 = 0x88. Always sets D_800BC7D4 = D_80118E88[(u16 at scratchpad 0x2) & 3] << 16. From f10 0x33 on, the
 * player's saved position z gains 3 and the saved fix z is saved position x << 16. */
#ifdef NON_MATCHING
/* FUNCTIONAL: the plain C reading rec->f10 twice is 12 B shorter than the target (256 B vs 268 B, 10 differing lines); the matching form read the second f10 through a raw offset (a scheduling device), so the PS1 build stays INCLUDE_ASM. Equivalence test: st19_func_80111458. */
void func_80111458(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f10) {
    case 0:
        D_800B55F8 = 0x89;
        func_80111C08(0x16);
        func_80111B1C(1, 1);
        break;
    case 0xA:
        func_80111C08(0x17);
        break;
    case 0x32:
        D_800B55F8 = 0x88;
        break;
    }
    D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 16);
    if (rec->f10 >= 0x33) {
        pl->savedPos.z += 3;
        pl->savedFix.z = (u32)pl->savedPos.x << 16;
    }
    func_80111C6C((u8 *)pl);
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_801106C4", func_80111458);
#endif

/* When f10 is 0: sets mask 0x02 in f00 of the records at f2C and f30, and gives both f09 = 1 and
 * state = 0. When f10 is 0x3C: the record at f2C gets f09 = 3 and state = 0. In every case:
 * D_800BC7D4 = D_80118E88[(u16 at scratchpad 0x2) & 3] << 17. */
void func_80111564(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f00 |= 2;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f00 |= 2;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f09 = 1;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->state = 0;
        PS1_P(StgRec, ((StgRec *)h)->f30)->f09 = 1;
        PS1_P(StgRec, ((StgRec *)h)->f30)->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x3C) {
        PS1_P(StgRec, ((StgRec *)h)->f2C)->f09 = 3;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->state = 0;
    }
    D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
}


/* Switch on f10. Case 0: func_80031824 on the records at f2C and f30, D_800B55EC = -0xD02,
 * D_800B55F8 = 1, D_800B55E0 = D_800B55E8 << 16, func_80111B1C(2, 0). Case 0x50: D_800B55F8 =
 * 0x30. Case 0x55: func_80017C30(0xE). Then D_800BC7D4 is set as in func_801113C4 (<< 17). When
 * f10 > 0x50 and (rand() & 7) is 0: func_8001A008(0xA1, 0, 0). When f10 < 0x64: savedPos.z += 0x18
 * and savedFix.z = savedPos.z << 16. */
void func_80111634(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (((StgRec *)h)->f10) {
    case 0:
        func_80031824(PS1_P(u8, ((StgRec *)h)->f2C));
        func_80031824(PS1_P(u8, ((StgRec *)h)->f30));
        D_800B55EC = -0xD02;
        D_800B55F8 = 1;
        D_800B55E0 = (s32)((u32)D_800B55E8 << 16);
        func_80111B1C(2, 0);
        break;
    case 0x50:
        D_800B55F8 = 0x30;
        break;
    case 0x55:
        func_80017C30(0xE);
        break;
    }
    D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
    /* PS1-layout: f10 read as a plain word, not a StgRec member: as a member cc1 hoists the load above the D_800BC7D4 store (3 instructions fewer) */
    if (*(s32 *)((u8 *)h + 0x10) > 0x50 && !(rand() & 7)) {
        func_8001A008(0xA1, 0, 0);
    }
    if (((StgRec *)h)->f10 < 0x64) {
        pl->savedPos.z += 0x18;
        pl->savedFix.z = (s32)((u32)pl->savedPos.z << 16);
    }
}
void func_8001F158(void);
void func_80111DE4(s32 arg0);

/* Switch on f05. Case 0: when D_80098A72 is 0: Cd_enqueue_2(0, 1, 0), func_8002EE90(0x5E, 0x80),
 * state = 0x80, Cd_enqueue_6(0xB5), f05++. Case 1: when Cd_is_busy() is 0:
 * Cd_enqueue_4_id(0x2000001C), f0B++, f05++. Case 2: when func_8001D878() is nonzero:
 * func_8001EAE8 on D_80118544 and D_80118544 + 0x14, sets D_800B55F2, D_800B55E8, D_800B55EC,
 * D_800B55D8, D_800B55E0, calls func_8003786C six times, func_80111DE4(0), func_80017C30(6),
 * f05++. Case 3: when D_80098A72 is 0: f10 = 0, state &= 1, f05++. Case 4: when f10 is 0x8C:
 * func_8001F158, func_8002EE90(0x60, 0x80), f05 = 0. Then D_800BC7D4 = (a table value) << 0x10;
 * when func_8001DE84() is nonzero: state |= 1. */
void func_801117A8(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;

    switch (arg0->f05) {
    case 0:
        if (D_80098A72 == 0) {
            Cd_enqueue_2(0, 1, 0);
            func_8002EE90(0x5E, 0x80);
            arg0->state = 0x80;
            Cd_enqueue_6(0xB5);
            arg0->f05++;
        }
        break;
    case 1:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x2000001CU);
            arg0->f0B++;
            arg0->f05++;
        }
        break;
    case 2:
        if (func_8001D878() != 0) {
            func_8001EAE8(D_80118544);
            func_8001EAE8(D_80118544 + 0x14);
            D_800B55F2 = 0xC00;
            D_800B55E8 = -0xBB8;
            D_800B55EC = -0xA00;
            D_800B55D8 = -0x0BB80000;
            D_800B55E0 = -0x0A000000;
            func_8003786C(0x1B);
            func_8003786C(0x1C);
            func_8003786C(0x1D);
            func_8003786C(0x25);
            func_8003786C(0x26);
            func_8003786C(0x27);
            func_80111DE4(0);
            func_80017C30(6U);
            arg0->f05++;
        }
        break;
    case 3:
        if (D_80098A72 == 0) {
            arg0->f10 = 0;
            arg0->state &= 1;
            arg0->f05++;
        }
        break;
    case 4:
        if (arg0->f10 == 0x8C) {
            func_8001F158();
            func_8002EE90(0x60, 0x80);
            arg0->f05 = 0;
        }
        break;
    }
    D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 0x10);
    if (func_8001DE84() != 0) {
        arg0->state |= 1;
    }
}

/* When f10 is 1: func_80111DE4(1), and the records at f2C and f30 get f09 = 5 and state = 0. In
 * every case: D_800BC7D4 is set from D_80118E88 as in func_801113C4 (<< 17). */
void func_801119DC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 1) {
        func_80111DE4(1);
        PS1_P(StgRec, arg0->f2C)->f09 = 5;
        PS1_P(StgRec, arg0->f2C)->state = 0;
        PS1_P(StgRec, arg0->f30)->f09 = 5;
        PS1_P(StgRec, arg0->f30)->state = 0;
    }
    D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 17);
}

/* When f10 is 0: func_8002EE90(0x60, 0x80) and func_80111DE4(2). When f10 is 0x46: f06 = 0 and
 * D_800BC7D4 = 0. When f06 is nonzero: D_800BC7D4 is set from D_80118E88 as in func_801113C4 but
 * << 15. */
void func_80111A78(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_8002EE90(0x60, 0x80);
        func_80111DE4(2);
    }
    if (((StgRec *)h)->f10 == 0x46) {
        ((StgRec *)h)->f06 = 0;
        D_800BC7D4 = 0;
    }
    if (((StgRec *)h)->f06 != 0) {
        D_800BC7D4 = (s32)((u32)D_80118E88[*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3] << 15);
    }
}

typedef struct {
    s16 v[4];
} Stg3560Ent;

typedef struct {
    Stg3560Ent e[3];
} Stg3560Tab;

extern Stg3560Tab D_80100468;
extern u8 D_800C356E;
extern u8 D_800C356F;

/* Copies entry `idx` (four halfwords) of the table at D_80100468 to D_800C3560/3562/3564/356A and sets
 * D_800C356C = -1, D_800C356E = 0x19, D_800C356F = `flag`; clears D_800C356D, sets D_800C3570/3571 to 0xFF.
 * Called by the f10 state handlers (func_80111458 and siblings). What the block is for is not read. */
#ifdef NON_MATCHING
/* FUNCTIONAL: 20 lines off the asm (the scheduler hoists the four lhu and moves the sll/addu); the other forms tried gave 17 to 25 lines. */
void func_80111B1C(s32 idx, s32 flag) {
    Stg3560Tab tab = D_80100468;
    s16 *e = tab.e[idx].v;

    D_800C356C = -1;
    D_800C356E = 0x19;
    D_800C356F = flag;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C3560 = e[0];
    D_800C3562 = e[1];
    D_800C3564 = e[2];
    D_800C356A = e[3];
}
#else
INCLUDE_ASM("asm/us/ovl/st19/nonmatchings/text_801106C4", func_80111B1C);
#endif

extern u32 D_80118FCC[26];
extern u32 D_80119034[26];
extern s8 D_8011F4B8;
extern s8 D_8011F4B9;
extern s8 D_8011F4BA;
extern s8 D_8011F4BB;
extern s8 D_8011F4BC;
extern s8 D_8011F4BD;
extern u32 D_8011F4C0;
extern u32 D_8011F4C4;

/* Clears D_8011F4BA, D_8011F4B9, D_8011F4B8, D_8011F4BD, D_8011F4BC and D_8011F4BB, then loads
 * D_8011F4C0 from the word D_80118FCC[arg0] and D_8011F4C4 from the word D_80119034[arg0]. */
void func_80111C08(s32 arg0) {
    u32 t; /* the first table read is kept in a local, taken between the stores as the original does */
    D_8011F4BA = 0;
    D_8011F4B9 = 0;
    D_8011F4B8 = 0;
    /* byte-offset table reads: D_80118FCC[arg0] lets cc1 hoist both loads to the top (14 lines differ) */
    t = *(u32 *)((u8 *)D_80118FCC + arg0 * 4);
    D_8011F4BD = 0;
    D_8011F4BC = 0;
    D_8011F4BB = 0;
    D_8011F4C0 = t;
    D_8011F4C4 = *(u32 *)((u8 *)D_80119034 + arg0 * 4);
}

/* The two-channel script cursor at D_8011F4B8 (PS1-layout): f2/f8 and f5/fC are index and data address of each channel. */
typedef struct {
    u8 f0;          /* 0x00 */
    u8 f1;          /* 0x01 */
    s8 f2;          /* 0x02 */
    u8 f3;          /* 0x03 */
    u8 f4;          /* 0x04 */
    s8 f5;          /* 0x05 */
    u8 pad6[0x2];
    u32 f8;         /* 0x08 */
    u32 fC;         /* 0x0C */
} StgScriptCur;
PS1_LAYOUT(StgScriptCur, 0x10);

/* Advances the script cursor D_8011F4B8 (StgScriptCur). Reads the s8 code at table D_8011F4C0
 * [D_8011F4BA + 1]; when it is not 0x7E, D_8011F4BA is set to 0 if the code is 0x7F and
 * incremented otherwise. Sets cur->f1 and cur->f0 from the byte of the f8 table at f2; then does
 * the same advance for cur->f5 over the fC table and sets cur->f4 and cur->f3 from the fC table
 * byte. Finally pl->f168 = cur->f0 and pl->f169 = cur->f3. */
void func_80111C6C(u8 *arg0) {
    s8 code;
    /* the asm forms the cursor address once in a1; direct field accesses re-form it each time (276 vs 228 bytes) */
    StgScriptCur *cur = PS1_P(StgScriptCur, PS1_A(&D_8011F4B8)); /* PS1-layout: D_8011F4B8 is the first byte of the 0x10-byte cursor */

    code = PS1_P(s8, D_8011F4C0)[D_8011F4BA + 1];
    if (code != 0x7E) {
        if (code == 0x7F) {
            D_8011F4BA = 0;
        } else {
            D_8011F4BA = D_8011F4BA + 1;
        }
    }
    cur->f1 = cur->f0 = PS1_P(u8, cur->f8)[cur->f2];
    /* cur->fC is read twice (not cached in a local): caching it changes 7 lines; code is s8 because the asm does lb (a s32 local changes 23 lines) */
    code = PS1_P(s8, cur->fC)[cur->f5 + 1];
    if (code != 0x7E) {
        if (code == 0x7F) {
            cur->f5 = 0;
        } else {
            cur->f5 = cur->f5 + 1;
        }
    }
    cur->f4 = cur->f3 = PS1_P(u8, cur->fC)[cur->f5];
    ((PL_WORK *)arg0)->f168 = cur->f0;
    ((PL_WORK *)arg0)->f169 = cur->f3;
}

u8 *func_80031418(void);

/* Calls func_80031418; when it returns non-NULL, fills the record: byte 0 = 1, byte 2 = 0x41,
 * halfwords at +0x14 = -0x3E8, +0x16 = -1, +0x18 = -0x99C, +0x56 = 0x400; clears bytes 4, 3 and
 * 0xC to 0xF; sets the words at 0x1C, 0x20 and 0x24 from those three halfwords << 16. */
void func_80111D50(void) {
    u8 *temp_v0;

    temp_v0 = func_80031418();
    if (temp_v0 != 0) {
        temp_v0[0x0] = 1;
        temp_v0[0x2] = 0x41;
        *(s16 *)(temp_v0 + 0x14) = -0x3E8;
        *(s16 *)(temp_v0 + 0x16) = -1;
        *(s16 *)(temp_v0 + 0x18) = -0x99C;
        *(s16 *)(temp_v0 + 0x56) = 0x400;
        temp_v0[0x4] = 0;
        temp_v0[0x3] = 0;
        temp_v0[0xC] = 0;
        temp_v0[0xD] = 0;
        temp_v0[0xE] = 0;
        temp_v0[0xF] = 0;
        *(s32 *)(temp_v0 + 0x1C) = (s32) ((u32) *(s16 *)(temp_v0 + 0x14) << 16);
        *(s32 *)(temp_v0 + 0x20) = (s32) ((u32) *(s16 *)(temp_v0 + 0x16) << 16);
        *(s32 *)(temp_v0 + 0x24) = (s32) ((u32) *(s16 *)(temp_v0 + 0x18) << 16);
    }
}

extern u32 D_8011F4A8[];

/* For i = 0 and 1: calls func_80031618; when it returns non-NULL stores its address in
 * D_8011F4A8[i] and sets f00 = 1, f02 = 0x1F, f03 = arg0, f0C = i, f0D = 0, f0E = 0, f0F = 1, f09
 * = i, state = 0. */
void func_80111DE4(s32 arg0) {
    s32 i;
    StgRec *rec;

    i = 0;
    do {
        rec = (StgRec *)func_80031618();
        if (rec != NULL) {
            D_8011F4A8[i] = PS1_A(rec);
            rec->f00 = 1;
            rec->f02 = 0x1F;
            rec->f03 = arg0;
            rec->f0C = i;
            rec->f0D = 0;
            rec->f0E = 0;
            rec->f0F = 1;
            rec->f09 = i;
            rec->state = 0;
        }
        i++;
    } while (i < 2);
}

extern u8 D_8011F4D6;
extern u8 D_8011F4D4;
extern s8 D_8011F4D5;
extern u32 D_801196B0[];
extern u32 D_8011F4CC;
/* Sets D_8011F4D6 = 0, D_8011F4D4 = 0, D_8011F4D5 = -1 and D_8011F4CC = D_801196B0[arg0] (u32). */
void func_80111E84(s32 arg0) {
    u32 *p = &D_801196B0[arg0];

    D_8011F4D6 = 0;
    D_8011F4D4 = 0;
    D_8011F4D5 = -1;
    D_8011F4CC = *p;
}

extern u8 D_8011F4D9;
extern u8 D_8011F4D7;
extern s8 D_8011F4D8;
extern u32 D_801197A8[];
extern u32 D_8011F4D0;
/* Sets D_8011F4D9 = 0, D_8011F4D7 = 0, D_8011F4D8 = -1 and D_8011F4D0 = D_801197A8[arg0]. */
void func_80111EC0(s32 arg0) {
    u32 *p = &D_801197A8[arg0];

    D_8011F4D9 = 0;
    D_8011F4D7 = 0;
    D_8011F4D8 = -1;
    D_8011F4D0 = *p;
}

/* A script cursor pair of the stage (PS1-layout): the byte strings at f4 and f8 (PS1 addresses), a position byte in each (fE, f11), the byte last read from each (fC/fD, fF/f10). */
typedef struct StgByteCur {
    u32 f0;
    u32 f4;
    u32 f8;
    u8 fC;
    u8 fD;
    s8 fE;
    u8 fF;
    u8 f10;
    s8 f11;
} StgByteCur;
PS1_LAYOUT(StgByteCur, 0x14);

extern StgByteCur D_8011F4C8[];

/* Advances the byte cursor D_8011F4C8 (StgByteCur) the way func_80111C6C advances its cursor, but
 * over the strings at f4 and f8 with the position bytes fE and f11 (D_8011F4D6 and D_8011F4CC
 * reset by func_80111E84). Finally pl->f168 = cur->fC and pl->f169 = cur->fF. */
void func_80111EFC(void) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgByteCur *cur = D_8011F4C8;
    s8 c; /* NEEDED: `c` stays s8: as s32 it changes 20 differing lines, size 232 -> 224 B */
    u32 b;

    c = PS1_P(s8, D_8011F4CC)[*(s8 *)&D_8011F4D6 + 1];
    if (c != 0x7E) {
        if (c == 0x7F) {
            D_8011F4D6 = 0;
        } else {
            D_8011F4D6 = *(s8 *)&D_8011F4D6 + 1;
        }
    }
    cur->fD = cur->fC = PS1_P(u8, cur->f4)[cur->fE];
    c = PS1_P(s8, cur->f8)[cur->f11 + 1]; /* NEEDED: `cur->f8` is read again at each of its 2 uses, as the original does: a local for it changes 9 differing lines, size 232 -> 228 B */
    if (c != 0x7E) {
        if (c == 0x7F) {
            cur->f11 = 0;
        } else {
            cur->f11 = cur->f11 + 1;
        }
    }
    b = PS1_P(u8, cur->f8)[cur->f11];
    cur->fF = b;
    pl->f168 = cur->fC;
    cur->f10 = b;
    pl->f169 = cur->fF;
}

/* Sets D_800C356C = -1, D_800C356E = 7, D_800C356F = arg0, clears D_800C3564, D_800C3562,
 * D_800C3560, D_800C356A and D_800C356D[0], and sets D_800C3571 and D_800C3570 to 0xFF. */
void func_80111FE4(s32 arg0) {
    D_800C356C = -1;
    D_800C356E = 7;
    D_800C356F = arg0;
    D_800C3564 = 0;
    D_800C3562 = 0;
    D_800C3560 = 0;
    D_800C356A = 0;
    D_800C356D[0] = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* When f10 is 0: the records at f28, f2C and f30 get f09 = 0 and mask 0x02 set in f00. At f10 =
 * 0x28, 0x3C, 0x50, 0x64, 0x78, 0x8C, 0xA0, 0xB4, 0xC8, 0xDC, 0xF0 the record at f2C, and at 0x32,
 * 0x46, 0x5A, 0x6E, 0x82, 0x96, 0xD2, 0xE6, 0xFA the record at f28, gets f09 = 1 and state = 0. */
void func_80112048(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;

    if (arg0->f10 == 0) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 0;
        c->f00 |= 2;
        c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 0;
        c->f00 |= 2;
        c = PS1_P(StgRec, arg0->f30);
        c->f09 = 0;
        c->f00 |= 2;
    }
    if (arg0->f10 == 0x28) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x32) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x3C) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x46) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x50) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x5A) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x64) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x6E) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x78) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x82) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x8C) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0x96) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0xA0) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0xB4) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0xC8) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0xD2) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0xDC) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0xE6) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0xF0) {
        StgRec *c = PS1_P(StgRec, arg0->f2C);
        c->f09 = 1;
        c->state = 0;
    }
    if (arg0->f10 == 0xFA) {
        StgRec *c = PS1_P(StgRec, arg0->f28);
        c->f09 = 1;
        c->state = 0;
    }
}

/* When f10 is 0: the record at f28 gets f09 = 1 and state = 0, mask 0x02 of the first byte of the
 * records at f2C and f30 is cleared, savedFix.x = 0x01040000, func_80030150(&savedFix, &savedPos).
 * When f10 is 0xA: the record at f28 gets f09 = 1 and state = 0. When f10 is 0x1E: it gets f09 = 2
 * and state = 0. */
void func_80112328(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *e; /* one pointer local reused for all the record loads: separate PS1_P reads change the registers and load f28 twice */
    s32 m = ~2; /* the asm keeps -3 in a register for both ANDs: the plain `&= ~2` is an andi 0xFD */
    if (((StgRec *)h)->f10 == 0) {
        e = PS1_P(StgRec, ((StgRec *)h)->f28);
        e->f09 = 1;
        e->state = 0;
        e = PS1_P(StgRec, ((StgRec *)h)->f2C);
        *(u8 *)e &= m;
        e = PS1_P(StgRec, ((StgRec *)h)->f30);
        *(u8 *)e &= m;
        pl->savedFix.x = 0x01040000;
        func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
    }
    if (((StgRec *)h)->f10 == 0xA) {
        e = PS1_P(StgRec, ((StgRec *)h)->f28);
        e->f09 = 1;
        e->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        e = PS1_P(StgRec, ((StgRec *)h)->f28);
        e->f09 = 2;
        e->state = 0;
    }
}

/* When f10 is 0 or 0x1E: func_80111E84(0) and func_80111EC0(0). In every case func_80111EFC. */
void func_801123F8(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_80111E84(0);
        func_80111EC0(0);
    }
    if (((StgRec *)h)->f10 == 0x1E) {
        func_80111E84(0);
        func_80111EC0(0);
    }
    func_80111EFC();
}

/* When f10 is 0: the record at f28 gets f09 = 3 and state = 0, pl->f448 = 0x81. When f10 < 0xC
 * (signed): savedFix.x += 0xFFFD0000 and func_80030150(&savedFix, &savedPos). When f10 is 0xC:
 * func_80111E84(1) and f448 = 0x82. In every case func_80111EFC. */
void func_80112464(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    if (((StgRec *)h)->f10 == 0) {
        StgRec *e = PS1_P(StgRec, ((StgRec *)h)->f28); /* one load of f28: two PS1_P reads load it twice and change 14 lines */
        e->f09 = 3;
        e->state = 0;
        pl->f448 = 0x81;
    }
    if (((StgRec *)h)->f10 < 0xC) {
        pl->savedFix.x += 0xFFFD0000;
        func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values);
    }
    if (((StgRec *)h)->f10 == 0xC) {
        func_80111E84(1);
        pl->f448 = 0x82;
    }
    func_80111EFC();
}

/* When f10 is 0: the record at f28 gets f09 = 4 and state = 0. */
void func_8011251C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 4;
        temp_v1->state = 0;
    }
}

void func_80111EFC();

/* When f10 is 0xA: func_80111E84(2). When f10 is 0x19: func_80111EC0(2) and D_800B55F8 = 0x83. In
 * every case func_80111EFC. */
void func_80112544(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0xA) {
        func_80111E84(2);
    }
    if (arg0->f10 == 0x19) {
        func_80111EC0(2);
        D_800B55F8 = 0x83;
    }
    func_80111EFC();
}

void func_80111E84(s32 a);
void func_80111EC0(s32 a);

/* When f10 is 0xA: func_80111E84(1) and func_80111EC0(0). On the record at f28: f10 = 0x19 gives
 * f09 = 8 and state = 0; 0xAA gives f09 = 8 and state = 2; 0xB6 sets f10C = 0x14 and the byte at
 * +0x118 = 0x15; 0xDC sets f10C = 5 and the byte at +0x118 = 8; 0x15E gives f09 = 8 and state = 3;
 * 0x1B8 gives f09 = 8 and state = 4. In every case func_80111EFC. */
void func_801125AC(StgHdlRec *h) {
    StgRec *e;

    if (((StgRec *)h)->f10 == 0xA) {
        func_80111E84(1);
        func_80111EC0(0);
    }
    if (((StgRec *)h)->f10 == 0x19) {
        e = PS1_P(StgRec, ((StgRec *)h)->f28);
        e->f09 = 8;
        e->state = 0;
    }
    if (((StgRec *)h)->f10 == 0xAA) {
        e = PS1_P(StgRec, ((StgRec *)h)->f28);
        e->f09 = 8;
        e->state = 2;
    }
    if (((StgRec *)h)->f10 == 0xB6) {
        e = PS1_P(StgRec, ((StgRec *)h)->f28);
        e->f10C = 0x14;
        *((u8 *)e + 0x118) = 0x15; /* PS1-layout */
    }
    if (((StgRec *)h)->f10 == 0xDC) {
        e = PS1_P(StgRec, ((StgRec *)h)->f28);
        e->f10C = 5;
        *((u8 *)e + 0x118) = 8; /* PS1-layout */
    }
    if (((StgRec *)h)->f10 == 0x15E) {
        e = PS1_P(StgRec, ((StgRec *)h)->f28);
        e->f09 = 8;
        e->state = 3;
    }
    if (((StgRec *)h)->f10 == 0x1B8) {
        e = PS1_P(StgRec, ((StgRec *)h)->f28);
        e->f09 = 8;
        e->state = 4;
    }
    func_80111EFC();
}

/* When f10 is 0: the record at f2C gets f09 = 2, state = 0 and mask 0x02 set in f00; the record at
 * f28 gets f09 = 0xA and state = 0. When f10 is 5: the records at f28 and f2C get state = 2. */
void func_801126CC(StgHdlRec *h) {
    StgRec *temp_a1;

    if (((StgRec *)h)->f10 == 0) {
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f2C);
        temp_a1->f09 = 2;
        temp_a1->state = 0;
        temp_a1->f00 = (u8) (temp_a1->f00 | 2);
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_a1->f09 = 0xA;
        temp_a1->state = 0;
    }
    if (((StgRec *)h)->f10 == 5) {
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_a1->state = 2;
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f2C);
        temp_a1->state = 2;
    }
}

/* When f10 is 0: the record at f28 gets f09 = 0xB and state = 0. When f10 is 0xA: it gets state = 2. */
void func_80112738(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1->f09 = 0xB;
        temp_v1->state = 0;
    }
    if (((StgRec *)h)->f10 == 0xA) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->state = 2;
    }
}

/* Switch on f10 acting on the records at f28, f2C, f30. Case 0: f28 f09 = 0xC, f2C f09 = 3, f30
 * f09 = 1 and mask 0x02 in its f00 (each with state = 0). Case 8: f28 f10C = 0x14 and pad115[3] =
 * 0x15. Case 0x50: f28 f09 = 0xD. Case 0x55: f2C f09 = 4, f30 state = 2. Case 0x58: f28 f10C = 5
 * and pad115[3] = 8. Case 0x62: f2C f09 = 5. Case 0x6D: f28 f09 = 0xE. Case 0x82: f2C f09 = 6.
 * Case 0x98: f30 f09 = 2. The f09 assignments also set state = 0. */
void func_8011277C(StgHdlRec *h) {
    StgRec *c;

    if (((StgRec *)h)->f10 == 0) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f09 = 0xC;
        c->state = 0;
        c = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c->f09 = 3;
        c->state = 0;
        c = PS1_P(StgRec, ((StgRec *)h)->f30);
        c->f09 = 1;
        c->state = 0;
        c->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 8) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f10C = 0x14;
        c->pad115[0x03] = 0x15;
    }
    if (((StgRec *)h)->f10 == 0x50) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f09 = 0xD;
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x55) {
        c = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c->f09 = 4;
        c->state = 0;
        c = PS1_P(StgRec, ((StgRec *)h)->f30);
        c->state = 2;
    }
    if (((StgRec *)h)->f10 == 0x58) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f10C = 5;
        c->pad115[0x03] = 8;
    }
    if (((StgRec *)h)->f10 == 0x62) {
        c = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c->f09 = 5;
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x6D) {
        c = PS1_P(StgRec, ((StgRec *)h)->f28);
        c->f09 = 0xE;
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x82) {
        c = PS1_P(StgRec, ((StgRec *)h)->f2C);
        c->f09 = 6;
        c->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x98) {
        c = PS1_P(StgRec, ((StgRec *)h)->f30);
        c->f09 = 2;
        c->state = 0;
    }
}

/* Switch on f10. Case 0: D_800B55F8 = 0x80. Case 1: func_80111E84(3) and func_80111EC0(0).
 * Case 0xA: func_80111E84(4). Case 0x28: func_80111EC0(4) and D_800B55F8 = 0x84. Case 0x190: the
 * records at f28, f2C, f30 get f09 = 0xF, 7, 3, each with state = 0. In every case func_80111EFC. */
void func_801128E8(StgHdlRec *h) {
    StgRec *r;

    if (((StgRec *)h)->f10 == 0) {
        D_800B55F8 = 0x80;
    }
    if (((StgRec *)h)->f10 == 1) {
        func_80111E84(3);
        func_80111EC0(0);
    }
    if (((StgRec *)h)->f10 == 0xA) {
        func_80111E84(4);
    }
    if (((StgRec *)h)->f10 == 0x28) {
        func_80111EC0(4);
        D_800B55F8 = 0x84;
    }
    if (((StgRec *)h)->f10 == 0x190) {
        r = PS1_P(StgRec, ((StgRec *)h)->f28);
        r->f09 = 0xF;
        r->state = 0;
        r = PS1_P(StgRec, ((StgRec *)h)->f2C);
        r->f09 = 7;
        r->state = 0;
        r = PS1_P(StgRec, ((StgRec *)h)->f30);
        r->f09 = 3;
        r->state = 0;
    }
    func_80111EFC();
}

/* When f10 is 0: the records at f28, f2C, f30 get f09 = 0xF, 7, 3, each with state = 0. */
void func_801129C8(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;
    StgRec *temp_v1_2;
    StgRec *temp_v1_3;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 0xF;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, arg0->f2C);
        temp_v1_2->f09 = 7;
        temp_v1_2->state = 0;
        temp_v1_3 = PS1_P(StgRec, arg0->f30);
        temp_v1_3->f09 = 3;
        temp_v1_3->state = 0;
    }
}

/* When f10 is 0: the record at f2C gets f09 = 8 and state = 0. */
void func_80112A10(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 8;
        temp_v1->state = 0;
    }
}

/* When f10 is 0: the record at f28 gets f09 = 0x10 and state = 0. */
void func_80112A38(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f28);
        temp_v1->f09 = 0x10;
        temp_v1->state = 0;
    }
}

/* When f10 is 0: the record at f2C gets f09 = 9 and state = 0. */
void func_80112A60(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 9;
        temp_v1->state = 0;
    }
}

/* When f10 is 0: the record at f28 gets f09 = 0x11 and state = 0, the record at f30 gets f09 = 4
 * and state = 0. When f10 is 0x6E: the record at f30 gets state = 2. */
void func_80112A88(StgHdlRec *arg0) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (((StgRec *)arg0)->f10 == 0) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)arg0)->f28);
        temp_v1->f09 = 0x11;
        temp_v1->state = 0;
        temp_v1_2 = PS1_P(StgRec, ((StgRec *)arg0)->f30);
        temp_v1_2->f09 = 4;
        temp_v1_2->state = 0;
    }
    if (((StgRec *)arg0)->f10 == 0x6E) {
        PS1_P(StgRec, ((StgRec *)arg0)->f30)->state = 2;
    }
}

/* When f10 is 0: the record at f2C gets f09 = 0xA and state = 0. */
void func_80112ADC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f2C);
        temp_v1->f09 = 0xA;
        temp_v1->state = 0;
    }
}

/* Switch on f10. Case 0: the records at f28, f2C, f30 get f09 = 0x12, 0xB, 5, each with state = 0.
 * Case 0xA0: f28 state = 1, f2C state = 3. Case 0xB9: f28 state = 2, f2C state = 1. Case 0xC8: f30
 * state = 2. Case 0xE6: f30 f09 = 5 and state = 0. */
void func_80112B04(StgHdlRec *h) {
    StgRec *r;

    if (((StgRec *)h)->f10 == 0) {
        r = PS1_P(StgRec, ((StgRec *)h)->f28);
        r->f09 = 0x12;
        r->state = 0;
        r = PS1_P(StgRec, ((StgRec *)h)->f2C);
        r->f09 = 0xB;
        r->state = 0;
        r = PS1_P(StgRec, ((StgRec *)h)->f30);
        r->f09 = 5;
        r->state = 0;
    }
    if (((StgRec *)h)->f10 == 0xA0) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->state = 1;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->state = 3;
    }
    if (((StgRec *)h)->f10 == 0xB9) {
        PS1_P(StgRec, ((StgRec *)h)->f28)->state = 2;
        PS1_P(StgRec, ((StgRec *)h)->f2C)->state = 1;
    }
    if (((StgRec *)h)->f10 == 0xC8) {
        PS1_P(StgRec, ((StgRec *)h)->f30)->state = 2;
    }
    if (((StgRec *)h)->f10 == 0xE6) {
        r = PS1_P(StgRec, ((StgRec *)h)->f30);
        r->f09 = 5;
        r->state = 0;
    }
}

extern u32 D_800BC7F0;
extern u8 D_801190D8[];
extern u8 D_801197C0[];
extern u8 D_8011909C[];

/* Sets D_800BC7F0 = &D_801190D8 and arg0->fA4 = &D_801197C0. For i = 0..8 and then for i = 0..0xB:
 * calls func_80031618 and, when non-NULL, sets f00 = 1, f02 = 0x1B, f03 = 0 (first loop) or 1
 * (second loop), f0C = i. Then three func_8001EAE8 calls on D_8011909C with stride 0x14. */
void func_80112BD8(StgHdlRec *arg0) {
    s32 i;
    StgRec *p;
    u8 *s;

    D_800BC7F0 = PS1_A(&D_801190D8);
    arg0->fA4 = PS1_A(&D_801197C0);
    i = 0;
    do {
        p = (StgRec *)func_80031618();
        if (p != 0) {
            p->f00 = 1;
            p->f02 = 0x1B;
            p->f03 = 0;
            p->f0C = i;
        }
        i += 1;
    } while (i < 9);
    i = 0;
    do {
        p = (StgRec *)func_80031618();
        if (p != 0) {
            p->f00 = 1;
            p->f02 = 0x1B;
            p->f03 = 1;
            p->f0C = i;
        }
        i += 1;
    } while (i < 0xC);
    i = 0;
    s = D_8011909C;
    do {
        func_8001EAE8(s);
        i += 1;
        s += 0x14;
    } while (i < 3);
}

/* When f08 is not 0xFF: calls the handler PS1_FN(StgHdlFn, word 1 of the table at fA4)(arg0). */
void func_80112CC0(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

INCLUDE_RODATA("asm/us/ovl/st19/nonmatchings/text_801106C4", D_80100468);
