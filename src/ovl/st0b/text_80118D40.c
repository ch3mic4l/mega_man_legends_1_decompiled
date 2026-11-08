#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "stgreq_ids.h"
void func_801134F0(StgRec *);
void func_8011352C(StgRec *);
void func_80113410(StgRec *);
void func_800322A8(u8 *, s32, s32);
void func_8002F9C4(u8 *, u8 *);
void func_801033C8(void *, u8 *, s32);
void func_80102D90(void *, u8 *, s32);
void func_80103BC8(void *, u8 *, s32);
void func_80104404();
s16 func_80109BB8(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_8010F34C(void *arg0);
void func_801053B0(StgRec *arg0);
void func_8001F158(void);
void func_800319F4(u8 *arg0);
void func_80031988(u8 *arg0);
void func_80031824(u8 *arg0);
u8 *func_8001EAE8(u8 *arg0);
extern u8 D_80119D28[];
extern u8 D_801190DC[];
extern u8 D_801191A8[];
extern u8 D_801191DC[];
extern u8 D_80119260[];
extern u8 D_801192C8[];
extern u8 D_801192FC[];
void func_8010037C(void);
void func_8001DEE4(void);
extern s32 D_800989FC;
void func_80100570(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80119814[];
extern u8 D_800989F8[];
void func_80100598(void);
s32 Sce_flag_test(u32 arg0);
void func_801005EC(StgRec *arg0);
void func_8010069C(StgRec *arg0);
void func_8001DF10(void *);
extern u8 D_80119890[];
void func_801007BC(StgRec *arg0);
extern u32 D_801198A0[];
void func_80100808(StgRec *arg0);
void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_6(s32 arg0);
s32 Cd_is_busy(void);
void func_8002EE90(s32 a, s32 b);
void func_8003697C(void);
void func_80039820(void);
void func_80042314(u8 *arg0);
extern u8 D_800A395C;
extern u8 D_800B5226;
extern s16 D_80098A72;
void func_80101070(s32, s32);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80100AF8(StgRec *arg0);
void func_80101110();
extern u8 D_80119D04;
void func_80100C34(StgHdlRec *h);
void func_80100CAC(StgHdlRec *h);
void func_8003187C(u8 *arg0);
void func_80100D10(StgHdlRec *h);
extern u8 D_801198FC[];
void func_80100E2C(StgHdlRec *h);
extern u8 D_801198AC[];
void func_80100E8C(StgHdlRec *h);
void func_80100F84(StgHdlRec *h);
void func_80100FA8(StgHdlRec *h);
void func_80101048(StgHdlRec *h);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern s8 D_800C356D;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_80101070(s32 arg0, s32 arg1);
extern u32 D_80119D08[];
void func_80101234(StgRec *arg0);
void func_80101864(StgHdlRec *h);
void func_80101890(StgHdlRec *h);
void func_801018BC(StgHdlRec *h);
void func_801018E8(StgHdlRec *h);
void func_80017C30(u32);
void func_80101FB4(StgRec *);
void func_80101E2C(s8 arg0);
extern u8 D_80119D50[];
void func_80101914(StgHdlRec *h);
void func_80101BD0(StgHdlRec *h);
void func_80101C24(StgHdlRec *h);
void func_800318D8(u8 *rec);
extern u8 D_80119D14[];
void func_80101CC8(StgHdlRec *h);
void func_80101D40(StgHdlRec *h);
extern u8 D_80119D3C[];
void func_80101D98(StgHdlRec *h);
extern u32 D_8011A2E8[];
void func_80102234(StgRec *arg0);
void func_801024DC(StgRec *h);
void func_801026E4(StgHdlRec *arg0);
void func_80032488(void *rec);
void func_80102DD8(void *, void *);
extern u32 D_8011A420[];
void func_801028E8(ObjHdr *h);
void func_8010295C(StgRec *arg0);
extern s32 D_800C4C58;
void func_80102AA8(StgRec *arg0);
void func_80102B30(StgRec *arg0);
void func_80102BDC(StgRec *arg0);
extern u8 D_800C4C51;
void func_80102CB4(StgRec *arg0);
extern u32 D_8011A520[];
extern u32 D_8011A548[];
void func_80102D90(void *arg0, u8 *arg1, s32 arg2);
void func_80103410(void *, void *);
extern u32 D_8011A570[];
void func_80102F24(ObjHdr *h);
void func_80103020(StgRec *arg0);
void func_801030BC(StgRec *arg0);
void func_80103238(StgRec *arg0);
void func_80103240(StgRec *arg0);
extern u32 D_8011A6E4[];
extern u32 D_8011A720[];
void func_801033C8(void *arg0, u8 *arg1, s32 arg2);
void func_80103C10(void *, void *);
extern u32 D_8011A75C[];
void func_8010355C(ObjHdr *h);
void func_80103724(StgRec *arg0);
void func_80103858(StgRec *arg0);
void func_801038C0(StgRec *arg0);
void func_80103A1C(StgRec *arg0);
void func_80103BC0(StgRec *arg0);
extern s32 D_8011A8D0[];
extern s32 D_8011A904[];
void func_80103BC8(void *arg0, u8 *arg1, s32 arg2);
void func_8010444C(void *, void *);
extern u8 D_800C4C4F;
extern u32 D_8011A938[];
void func_80103D5C(ObjHdr *h);
void func_80103E68(StgRec *arg0);
void func_80103F3C(StgRec *arg0);
void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_80103FC4(StgRec *arg0);
void func_8010403C(StgRec *arg0);
void func_801040E8(StgRec *arg0);
void func_801041A8(StgRec *arg0);
void func_80104254(StgRec *arg0);
void func_801042DC(StgRec *arg0);
void func_8002F9EC(u8 *, s32);
void func_80104364(StgRec *arg0);
extern s32 D_8011AA90[];
extern s32 D_8011AAC0[];
void func_80104404(void *arg0, u8 *arg1, s32 arg2);
void func_801053E4(StgRec *arg0);
void func_80106958(StgRec *arg0);
void func_801069E4(StgRec *arg0);
void func_801070B0(void *arg0);
void func_80107130(StgRec *arg0, s32 *arg1);
void func_801071A0(StgRec *arg0, s32 *arg1);
void func_80107298(StgRec *arg0, s32 *arg1);
extern u32 D_8011B170[];
void func_801072A0(ObjHdr *arg0);
void func_80107658(StgRec *arg0);
extern u32 D_8011B1A0[];
void func_80107678(StgRec *arg0);
extern u8 D_8011B1B0[][16];
s32 func_80109B68(s32);
void func_801076B4(StgRec *arg0);
s32 func_80109AC8(s32);
void func_80107724(StgRec *arg0);
void func_80107798(StgRec *arg0);
void func_80107800(StgRec *arg0);
extern u32 D_8011B1F0[];
void func_8010781C(StgRec *arg0);
void func_80107858(StgRec *arg0);
extern u8 D_8011B25C[][16];
extern u8 D_8011B21C[];
s32 func_80109B78(u8);
extern u8 D_8011B27C[];
void func_801078B0(StgRec *arg0);
u8 func_80109C08(StgRec *, s32, s32);
void func_80107A14(StgRec *arg0);
void func_80107AF8(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80107B20(StgRec *arg0);
void func_80107B9C(StgRec *arg0);
void func_80107C18(StgRec *arg0);
void func_80107C7C(StgRec *arg0);
void func_80107D64(StgRec *arg0);
void func_80107E20(StgRec *arg0);
void func_80107EC4(StgRec *arg0);
extern u32 D_8011B28C[];
void func_80107F08(StgRec *arg0);
void func_80107F44(StgRec *arg0);
extern u8 D_8011B2B8[][16];
extern u8 D_8011B2A8[];
void func_80107F78(StgRec *arg0);
void func_801083E8(StgRec *arg0);
void func_80108410(StgRec *arg0);
void func_801084B8(StgRec *arg0);
extern u32 D_8011B2E8[];
void func_80108544(StgRec *arg0);
void func_80108580(StgRec *arg0);
void func_801089A4(StgRec *arg0);
void func_801089CC(StgRec *arg0);
void func_80108A74(StgRec *arg0);
void func_80108AD8(StgRec *arg0);
extern u32 D_8011B354[];
void func_80108B28(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80108B64(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80108C50(StgRec *arg0);
void func_80108D24(StgRec *arg0);
u8 func_80108DC8(StgRec *);
void func_80108E4C(StgRec *arg0);
extern u32 D_8011B364[];
void func_80108F10(StgRec *arg0);
void func_80108F4C(StgRec *arg0);
void func_80109038(StgRec *arg0);
void func_8010910C(StgRec *arg0);
extern u32 D_8011B370[];
void func_801091D0(StgRec *arg0);
void func_8010920C(StgRec *arg0);
void func_80109360(StgRec *arg0);
void func_801093B0(StgRec *arg0);
extern u32 D_8011B388[];
void func_80109414(StgRec *arg0);
u32 func_8003A13C(void);
void func_801095B0(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_80109638(StgRec *arg0);
void func_801096F0(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80109748(StgRec *arg0);
extern u32 D_8011B39C[];
void func_8010981C(StgRec *arg0);
void func_80109858(StgRec *arg0);
void func_80109940(StgRec *arg0);
void func_801099C0(StgRec *arg0);
extern u32 D_800B5334;
void func_80109A60(StgRec *arg0);
s32 func_80109AC8(s32 arg0);
s32 func_80109B68(s32 arg0);
s32 func_80109B78(u8 arg0);
extern u8 D_8011B0F4[];
s16 func_80109BB8(StgRec *arg0, s32 arg1);
void func_80109FA0(StgRec89 *arg0, s32 arg1);
extern u32 D_8011B3A8[];
void func_80109FAC(ObjHdr *arg0);
typedef void StgSubFn(StgRec *, s32);
typedef void StgSubFn2(s32, s32);
extern u32 D_8011B3B8[];
extern u32 D_8011B3CC[];
void func_8010A558(StgRec *arg0, s32 arg1, s32 arg2);
void func_80032488(void *);
extern u32 D_8011B3EC[];
void func_8010B0B8(ObjHdr *h);
void func_8010B288(StgRec *arg0);
void func_8010B2D4(StgRec *arg0);
extern u32 D_800C4C6C[];
void func_8010B320(StgRec *arg0);
extern u32 D_8011B3FC[];
void func_8010B394(ObjHdr *h);
void func_8010B3F4(StgRec *arg0);
void func_8010B470(StgRec *arg0);
void func_8010B8D4(StgRec *arg0, s16 arg1);
void func_8010BE88();
s32 func_8003648C(void *arg0, u8 *arg1);
void func_8010C060(StgRec *arg0, s32 *arg1);
void func_8010C264(u8 *arg0, u8 *arg1);
void func_8010C3B0(u8 *arg0, u8 *arg1);
void func_8010C1EC(StgRec *arg0, s32 *arg1);
void func_8010CC38(StgRec *h, s32 *arg1);
extern u32 D_8011B42C[];
void func_8010CC58(ObjHdr *arg0);
void func_8010CD90(StgRec *);
extern s32 D_80120350[4];
void func_8010CC94(StgRec *arg0);
extern u32 D_8011B438[];
void func_8010CD90(StgRec *arg0);
void func_8010CEA0(StgRec *arg0);
void func_8010CEC0(StgRec *arg0);
extern u32 D_8011B43C[];
void func_80032304(u8 *arg0, s32 arg1, s32 arg2);
void func_80032538(void *rec);
void func_8003346C(u8 *arg0);
s32 func_80048E6C(u8 *arg0);
s32 func_8004B414(u8 *rec);
void func_8010CEE0(ObjHdr *h);
void func_8010DC28(StgRec *arg0, u8 *arg1);
void func_8010E34C(StgRec *arg0, s32 *arg1);
void func_8010E574(StgRec *arg0);
extern u8 D_800C4C48[];
void func_8010E5F0(StgRec *arg0);
void func_8010E698(StgRec *arg0);
void func_8010E72C(StgRec *arg0);
void func_8010E7C0(StgRec *arg0);
void func_8010E854(StgRec *arg0);
extern u32 D_8011B610[];
void func_8010E8A0(ObjHdr *arg0);
void func_8010F0FC(StgRec *arg0);
void func_8010F104(StgRec *arg0);
void func_8010F128(StgRec *arg0);
void func_8010F158(StgRec *arg0);
void func_8010F160(StgRec *arg0);
void func_8010F1B4(StgRec *arg0);
void func_8010F1D4(StgRec *arg0);
extern u8 D_8011B4DB[];
extern u8 D_8011B4DD[];
void func_8010F1F4(StgRec *arg0);
extern u32 D_8011B634[];
void func_8010F498(ObjHdr *arg0);
void func_8010F9CC(StgRec *arg0, StgFx *arg1);
void func_8010FA0C(StgRec *arg0, StgFx *arg1);
extern u32 D_8011B658[];
void func_8010FA3C(ObjHdr *arg0);
void func_8011164C(StgRec *arg0, StgFx *arg1);
void func_801116A4(StgRec *arg0, StgFx *arg1);
extern u32 D_8011B76C[];
void func_801116E0(ObjHdr *arg0);
extern u32 D_8011BB84[];
void func_80111934(ObjHdr *h);
extern u32 D_8011BB98[];
extern s32 D_80100284[4];
void func_80051B68(u8 *rec, s32 kind, s32 arg, u32 val);
void func_80111970(StgRec *arg0, s32 *arg1);
void func_8011250C(StgRec *, s32 *);
extern u32 D_8011BBA0[];
void func_80111D44(StgRec *arg0, s32 *arg1);
void func_80113120();
void func_801131F0(StgRec *);
extern u32 D_8011BC58[];
void func_80112CA8(ObjHdr *h);
extern u32 D_80098928;
void func_801131F0(StgRec *arg0);
void func_8011349C(StgRec *arg0);
void func_801134D0(StgRec *arg0);
extern u32 D_8011BC60[];
void func_801134F0(StgRec *arg0);
void func_80113674(ObjHdr *h);
extern u32 D_8011BC6C[];
extern u32 D_8011BC74[];
void func_801137DC(ObjHdr *h);
extern s32 D_8011BC7C[];
void func_8011396C(StgRec *arg0);
void func_80113A40(StgRec *h);
extern u32 D_8011BC9C[];
extern u32 D_8011BCAC[];
void func_80113A60(ObjHdr *h);
extern u32 D_8011BCBC[];
void func_80114324(ObjHdr *arg0);
void func_80114738(StgRec *arg0);
extern u32 D_8011BD50[];
void func_801147FC(ObjHdr *arg0);
void func_80114B24(StgRec *arg0);
void func_80114E3C(StgRec *arg0);
void func_80115048(u8 *arg0);
extern u32 D_8011BE54[];
void func_801154F4(StgRec *arg0);
void func_80115760(StgRec *arg0);
extern u32 D_8011BE60[];
void func_801159EC(StgRec *arg0);
extern u32 D_8011BE6C[];
void func_80115E60(StgRec *arg0);
extern u32 D_8011BE94[];
void func_80116134(ObjHdr *arg0);
extern u32 D_8011C164[];
void func_80116304(ObjHdr *arg0);
s32 func_80116638(StgAnim *a);
void Stg_anim_palette_step(StgAnim *);
void func_801163DC(StgRec *arg0);
extern u32 D_8011C16C[];
void func_801166EC(ObjHdr *arg0);
extern u32 D_8011C178[];
void func_80116A2C(StgRec *arg0);
void func_80116A68(StgRec *arg0);
s32 func_80117B14(StgRec *, s32);
void func_80117DD8(StgRec *);
extern u8 D_800B526D[];
void func_80117220(StgRec *arg0);
void func_8001A008(u16, s32, s32);
void func_8001D854(u8);
void func_800423A0(u8 *);
void func_80053AA4();
extern s8 D_800B5325;
extern s8 D_800B55F9;
extern s8 D_800C1B11;
void func_80117830(StgRec *h);
u8 *func_80031518(void);
extern u32 D_80120364;
void func_80117938(StgRec *arg0);
extern s16 D_800C1B6C;
void func_80117DD8(StgRec *arg0);
extern u32 D_8011C404[];
void func_80117ED0(ObjHdr *arg0);
void func_80117F0C(StgRec *arg0);
void func_801183FC(StgRec *arg0);
void func_80118448(StgRec *arg0);
extern u32 D_8011C40C[];
void func_8011847C(StgRec *arg0);
void func_801184B8(StgRec *arg0);
void func_80118504(StgRec *arg0);
extern u32 D_8011C41C[];
void func_8011853C(StgRec *arg0);
void func_80118578(void);
void func_80118D00(StgHdlRec *arg0);
void Cd_enqueue_4_id(u32);
void func_8001B314(void);
s32 func_8001D878(void);
s32 func_8001DE84(void);
s32 func_80042238(u8 *);
void func_80118854(u8 *);
void func_80118C34(StgHdlRec *);
extern u8 D_80098788;
extern s8 Game_stage[];

/* Stage handler, steps by f04. 0: when func_80042238(player) is not 0: func_8001D854(0x10), func_8001B314(), Cd_enqueue_4_id(0x20010013) when Game_stage is 0xB, else
 * 0x2000000E. 1: when func_8001D878() is not 0, the word at 0x0C = 0x17. 2: counts that word down to 0. 3: func_80118C34(rec), f04++, then 4 runs in the same pass. 4: when D_80098A72 is 0 and byte
 * *fA4 is 0xFF or func_8001DE84() is not 0: func_80017C30(0xA), f04++; then 5 runs in the same pass in any case. 5: func_80118D00(rec), func_80118854(player); when D_800C356C is -1, D_800C3560..64 take the upper halves
 * of the player's savedFix and D_800C356A its savedRot.y; func_8001EC0C(), func_8001F070(). When still in step 5 with D_80098A72 and D_80098788 both 0, D_800C356C = 2
 * and D_800C356E, D_800C3560/62/64, D_800C356A are set (Game_stage 0xB: 0x14, (0x100, -1, -0x7300), 0; else 0xE, (-0xC6B, -0x181, 0xB00), 0x400), D_800C356F = 0,
 * D_800C356D = 0, D_800C3571 = 0xFF, D_800C3570 = 2; then f00 = 0, Cd_enqueue_2(0, 1, 0), mask 1 of the player's f00 set and func_80042314(player). */
void func_80118D40(StgHdlRec *rec) {
    s8 *mode; /* the byte's address is kept in a register (s1) across the case-5 code; D_800C356C used directly is re-formed at each access */
    switch (((StgRec *)rec)->f04) {
    case 0:
        if (func_80042238((u8 *)D_800B51B0) != 0) {
            func_8001D854(0x10U);
            func_8001B314();
            if (Game_stage[0] == 0xB) {
                Cd_enqueue_4_id(0x20010013);
            } else {
                Cd_enqueue_4_id(0x2000000E);
            }
            ((StgRec *)rec)->f04 += 1;
        }
        return;
    case 1:
        if (func_8001D878() != 0) {
            *(s32 *)((u8 *)rec + 0xC) = 0x17; /* PS1-layout */
            ((StgRec *)rec)->f04 += 1;
        }
        return;
    case 2:
        *(s32 *)((u8 *)rec + 0xC) -= 1; /* PS1-layout */
        if (*(s32 *)((u8 *)rec + 0xC) == 0) { /* PS1-layout */
            ((StgRec *)rec)->f04 += 1;
        }
        return;
    case 3:
        func_80118C34(rec);
        ((StgRec *)rec)->f04 += 1;
        /* fallthrough */
    case 4:
        if (D_80098A72 == 0 && (*PS1_P(u8, rec->fA4) == 0xFF || func_8001DE84() != 0)) {
            func_80017C30(0xAU);
            ((StgRec *)rec)->f04 += 1;
        }
        /* fallthrough */
    case 5:
        func_80118D00(rec);
        func_80118854((u8 *)D_800B51B0);
        mode = &D_800C356C;
        if (*mode == -1) {
            /* s32 reads: a direct s16 -> s16 copy compiles to lhu, the original loads with lh */
            {
                s32 x = ((s16 *)&((PL_WORK *)D_800B51B0)->savedFix.x)[1]; /* PS1-layout: upper halfword of the 16.16 x */
                D_800C3560 = x;
            }
            {
                s32 y = ((s16 *)&((PL_WORK *)D_800B51B0)->savedFix.y)[1]; /* PS1-layout: upper halfword */
                D_800C3562 = y;
            }
            {
                s32 z = ((s16 *)&((PL_WORK *)D_800B51B0)->savedFix.z)[1]; /* PS1-layout: upper halfword */
                D_800C3564 = z;
            }
            D_800C356A = ((PL_WORK *)D_800B51B0)->savedRot.y;
        }
        func_8001EC0C();
        func_8001F070();
        if (((StgRec *)rec)->f04 == 5 && D_80098A72 == 0 && D_80098788 == 0) {
            if (Game_stage[0] == 0xB) {
                *mode = 2;
                D_800C356E = 0x14;
                D_800C3560 = 0x100;
                D_800C3562 = -1;
                D_800C3564 = -0x7300;
                D_800C356F = 0;
                D_800C356A = 0;
                /* the three stores below are written in both arms (cross-jumped back); a shared tail loads the constants after the join */
                D_800C356D = 0;
                D_800C3571 = 0xFF;
                D_800C3570 = 2;
            } else {
                *mode = 2;
                D_800C356E = 0xE;
                D_800C3560 = -0xC6B;
                D_800C3562 = -0x181;
                D_800C3564 = 0xB00;
                D_800C356A = 0x400;
                D_800C356F = 0;
                D_800C356D = 0;
                D_800C3571 = 0xFF;
                D_800C3570 = 2;
            }
            ((StgRec *)rec)->f00 = 0;
            Cd_enqueue_2(0, 1, 0);
            ((PL_WORK *)D_800B51B0)->f00 |= 1;
            func_80042314((u8 *)D_800B51B0);
        }
        return;
    default:
        return;
    }
}
