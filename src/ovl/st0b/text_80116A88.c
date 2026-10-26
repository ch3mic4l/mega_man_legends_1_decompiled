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
#include "psyq/libgpu.h"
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
void func_80053A30(void);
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
s32 func_8001DA58(u32 arg0);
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
void func_801072A0(StgRec *arg0);
void func_80107658(u8 *arg0);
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
void func_80107AF8(u8 *arg0);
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
void func_801083E8(u8 *arg0);
void func_80108410(StgRec *arg0);
void func_801084B8(StgRec *arg0);
extern u32 D_8011B2E8[];
void func_80108544(StgRec *arg0);
void func_80108580(StgRec *arg0);
void func_801089A4(u8 *arg0);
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
void func_80109FAC(StgRec *arg0);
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
void func_8010CC58(StgRec *arg0);
void func_8010CD90(StgRec *);
extern s32 D_80120350[4];
void func_8010CC94(StgRec *arg0);
extern u32 D_8011B438[];
void func_8010CD90(StgRec *arg0);
void func_8010CEA0(u8 *arg0);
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
void func_8010E8A0(StgRec *arg0);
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
void func_8010F498(StgRec *arg0);
void func_8010F9CC(StgRec *arg0, StgFx *arg1);
void func_8010FA0C(StgRec *arg0, StgFx *arg1);
extern u32 D_8011B658[];
void func_8010FA3C(StgRec *arg0);
void func_8011164C(StgRec *arg0, StgFx *arg1);
void func_801116A4(StgRec *arg0, StgFx *arg1);
extern u32 D_8011B76C[];
void func_801116E0(StgRec *arg0);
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
void func_801134D0(u8 *arg0);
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
void func_80114324(StgRec *arg0);
void func_80114738(StgFx *arg0);
extern u32 D_8011BD50[];
void func_801147FC(StgRec *arg0);
void func_80114B24(u8 *arg0);
void func_80114E3C(u8 *arg0);
void func_80115048(u8 *arg0);
extern u32 D_8011BE54[];
void func_801154F4(StgRec *arg0);
void func_80115760(u8 *arg0);
extern u32 D_8011BE60[];
void func_801159EC(StgRec *arg0);
extern u32 D_8011BE6C[];
void func_80115E60(StgRec *arg0);
extern u32 D_8011BE94[];
void func_80116134(StgRec *arg0);
extern u32 D_8011C164[];
void func_80116304(StgRec *arg0);
s32 func_80116638(StgAnim *a);
void Stg_anim_palette_step(StgRec *);
void func_801163DC(StgRec *arg0);
extern u32 D_8011C16C[];
void func_801166EC(StgRec *arg0);
extern u32 D_8011C178[];
void func_80116A2C(StgRec *arg0);
void func_80116A68(u8 *arg0);
void func_80117C50(StgRec *, s32, s32, u8 *);
s32 func_80117B14(StgRec *, s32);
void func_80117DD8(StgRec *);
s32 func_8004324C(s8 *);
void func_80053AA4(s32);
void func_8001A008(u16, s32, s32);
extern s16 D_800C1B6C;
extern u16 D_800C1B6E;
extern u8 D_8011C204[0xD0];
extern u8 D_8011C2D4[0x40];
extern u32 D_801203D4[8];

/* A 16-state sequence: from state 1 on each step waits for func_80117B14, then hands a run of 8-byte table entries (D_8011C204: kind 0x2C; D_8011C2D4: kind 0x32) to func_80117C50 and moves on. Every step ends with the same tail (clear f1C, count f0C, next state), written out in each case because the compiler merges them. */
void func_80116A88(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 ready;
    s32 i;
    s32 n;
    u8 *rec;

    ready = func_80117B14(arg0, 0);
    switch (arg0->state) {
    case 0:
        n = arg0->f1C;
        if ((u32)n < 0x14) {
            arg0->f1C = n + 1;
        } else {
            func_80053A08(4, 1);
            arg0->f1C = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 1:
        if (ready != 0) {
            func_80117C50(arg0, 0x2C, 0, D_8011C204);
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->f1C = 0;
            if (D_80098A58 & 0x800000) {
                func_80053AA4(4);
                Cd_enqueue_2(0, 1, 0);
            }
            func_80053A08(4, 0);
            arg0->state = arg0->state + 1;
        }
        break;
    case 2:
        if ((ready != 0) && !(D_80098A58 & 0x800000)) {
            arg0->f1C = 0;
            pl->fBD = pl->fBD | 0x40;
            arg0->state = arg0->state + 1;
        }
        break;
    case 3:
        if (func_8004324C((s8 *)pl) == 0) {
            func_8001A008(0x101, 0, 0);
            func_80053A08(0, 0x18);
            arg0->f1C = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            pl->fBD = pl->fBD & 0xBF;
            func_8001A008(0x100, 0, 0);
            func_8001A008(0xE, 0, 0);
            arg0->state = arg0->state + 1;
        }
        break;
    case 5:
        if (ready != 0) {
            for (i = 1; i < 4; i++) {
                func_80117C50(arg0, 0x2C, i, D_8011C204 + i * 8);
            }
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 6:
        if (ready != 0) {
            for (i = 4; i < 7; i++) {
                func_80117C50(arg0, 0x2C, i, D_8011C204 + i * 8);
            }
            for (i = 0; i < 4; i++) {
                func_80117C50(arg0, 0x32, i, D_8011C2D4 + i * 8);
            }
            func_80053A08(4, 0x19);
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 7:
        if (ready != 0) {
            for (i = 0; i < 4; i++) {
                rec = PS1_P(u8, D_801203D4[i]);
                if ((*(s8 *)rec != 0) && (rec[2] == 0x32)) { /* PS1-layout: the stage object record, kind byte 2 */
                    func_80031824(rec);
                }
            }
            for (i = 7; i < 0xA; i++) {
                func_80117C50(arg0, 0x2C, i, D_8011C204 + i * 8);
            }
            func_80053A08(4, 0x1A);
            arg0->f1C = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 8:
        n = arg0->f1C;
        if ((u32)n >= 0x258) {
            if ((n == 0x258) && (D_800B51C8[0] > 0) /* the alias, not pl->pos.z: through pl the access uses the hoisted base register and the bytes differ */) {
                func_80053A08(4, 0xB);
                arg0->f1C = arg0->f1C + 1;
            }
        } else {
            arg0->f1C = n + 1;
        }
        if (ready != 0) {
            for (i = 4; i < 8; i++) {
                func_80117C50(arg0, 0x32, i, D_8011C2D4 + i * 8);
            }
            func_80053A08(4, 0x1B);
            arg0->f1C = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 9:
        if (ready != 0) {
            for (i = 0xA; i < 0xD; i++) {
                func_80117C50(arg0, 0x2C, i, D_8011C204 + i * 8);
            }
            func_80053A08(4, 0x1A);
            arg0->f1C = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 10:
        if (ready != 0) {
            for (i = 0xD; i < 0x11; i++) {
                func_80117C50(arg0, 0x2C, i, D_8011C204 + i * 8);
            }
            func_80053A08(4, 0x19);
            arg0->f1C = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 11:
        n = arg0->f1C;
        if ((u32)n >= 0x352) {
            if (n == 0x352) {
                if (((s16)D_800C1B6E / 2) < D_800C1B6C) {
                    func_80053A08(4, 0xC);
                }
                arg0->f1C = arg0->f1C + 1;
            }
        } else {
            arg0->f1C = n + 1;
        }
        if (ready != 0) {
            for (i = 0x11; i < 0x14; i++) {
                func_80117C50(arg0, 0x2C, i, D_8011C204 + i * 8);
            }
            func_80053A08(4, 0x1A);
            arg0->f1C = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 12:
        if (ready != 0) {
            for (i = 0x14; i < 0x18; i++) {
                func_80117C50(arg0, 0x2C, i, D_8011C204 + i * 8);
            }
            arg0->f1C = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 13:
        if (ready != 0) {
            func_80117C50(arg0, 0x2C, 0x18, D_8011C204 + 0x18 * 8);
            arg0->f1C = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 14:
        if (ready != 0) {
            func_80117C50(arg0, 0x2C, 0x19, D_8011C204 + 0x19 * 8);
            for (i = 4; i < 8; i++) {
                u8 *obj = PS1_P(u8, D_801203D4[i]); /* its own local, not the shared rec: with rec the two registers of the loop swap */
                if ((*(s8 *)obj != 0) && (obj[2] == 0x32)) { /* PS1-layout: the stage object record */
                    obj[0xF] = 1; /* PS1-layout */
                }
            }
            arg0->f1C = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 15:
        if (ready != 0) {
            arg0->f1C = 0;
            arg0->f09 = 1;
            arg0->state = 0;
            arg0->f0C = (u8)arg0->f0C + 1;
        }
        break;
    }
    func_80117DD8(arg0);
}

s32 func_80042238(u8 *);
void func_8005D87C(void);
s32 func_80117DFC(void);
void func_8001D854(u8);
void func_8001DA8C(u32);
extern u8 D_80098788;

void func_801170A8(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    switch (arg0->state) {
    case 0:
        if (func_80117DFC() != 0) {
            pl->fBD = (u8)(pl->fBD | 0x40);
            func_80053A08(0, 2);
            arg0->f1C = 0;
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        arg0->f09 = 5;
        arg0->state = 0;
        return;
    case 1:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001A008(0x101, 0, 0);
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        break;
    case 2:
        func_8001D854(0x10U);
        func_80017C30(0xAU);
        arg0->state = (u8)(arg0->state + 1);
        return;
    case 3:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            func_8005D87C();
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        break;
    case 4:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        break;
    case 5:
        pl->f76 = 0;
        pl->f449 = 0;
        *(u16 *)((u8 *)pl + 0x44) = 0; /* PS1-layout */
        *(u16 *)((u8 *)pl + 0x46) = 0; /* PS1-layout */
        *(u16 *)((u8 *)pl + 0x48) = 0; /* PS1-layout */
        pl->f00 &= 0xFC;
        func_8001DA8C(0x1BU);
        arg0->f08 = 2;
        arg0->f09 = 0;
        arg0->state = 0;
        return;
    default:
        break;
    }
}

extern u8 D_800B526D[];

void func_80117220(StgRec *arg0) {
    s32 temp_v1_2;
    u8 temp_v1;

    temp_v1 = arg0->state;
    switch (temp_v1) {                              /* irregular */
    case 0:
        temp_v1_2 = arg0->f1C;
        if ((u32) temp_v1_2 < 0x168U) {
            arg0->f1C = temp_v1_2 + 1;
        } else {
            func_80053A08(4, 3);
            arg0->f1C = 0;
            arg0->state += 1;
        }
        break;
    case 1:
        if (func_80117B14(arg0, 1) != 0) {
            D_800B526D[0] |= 0x40;
            arg0->f1C = 0;
            arg0->f09 = 3;
            arg0->state = 0;
            arg0->f0C = (u8) arg0->f0C + 1;
        }
        break;
    }
    if ((u8) arg0->state < 2U) {
        func_80117DD8(arg0);
    }
}

void Cd_enqueue_2(s32, s32, s32);
extern u32 D_800C1C84[];

void func_80117300(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    switch (arg0->state) {
    case 0:
        if (func_80117DFC() != 0) {
            pl->fBD = (u8)(pl->fBD | 0x40);
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        arg0->f09 = 5;
        arg0->state = 0;
        return;
    case 1:
        if (func_8004324C((s8 *)pl) == 0) {
            func_8002EE90(0x7F, 1);
            if (D_80098A58 & 0x08000000) {
                func_80053AA4(0);
                Cd_enqueue_2(0, 1, 0);
            }
            func_80053A08(0, 4);
            func_8001A008(0x101, 0, 0);
            arg0->f1C = 0;
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_8002EE90(0x7F, 2);
            if (func_8001DA58(0x604U) != 0) {
                func_80053A08(4, 5);
                arg0->state = 4;
                return;
            }
            func_80053A08(4, 6);
            func_8001A008(0x100, 0, 0);
            arg0->state = 3;
            return;
        }
        break;
    case 3:
        *(s16 *)D_800C1C84 = 0; /* PS1-layout */
        pl->fBD = (u8)(pl->fBD & 0xBF);
        arg0->f09 = 4;
        arg0->state = 0;
        return;
    case 4:
        if (!(D_80098A58 & 0x800000)) {
            func_8001D854(0x10U);
            func_80017C30(0xAU);
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        break;
    case 5:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            func_8005D87C();
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        break;
    case 6:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            arg0->state = (u8)(arg0->state + 1);
            return;
        }
        break;
    case 7:
        pl->f76 = 0;
        pl->f449 = 0;
        *(u16 *)((u8 *)pl + 0x44) = 0; /* PS1-layout */
        *(u16 *)((u8 *)pl + 0x46) = 0; /* PS1-layout */
        *(u16 *)((u8 *)pl + 0x48) = 0; /* PS1-layout */
        pl->f00 &= 0xFC;
        func_8001DA8C(0x1FU);
        arg0->f08 = 2;
        arg0->f09 = 0;
        arg0->state = 0;
        return;
    default:
        break;
    }
}

void Hud_row_take(u8 *, s32, s32, s32, s32);
void func_8005D6E8(u8 *);
void func_80117E2C(StgRec *);
extern u32 D_80120368;

void func_8011754C(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    switch (arg0->state) {
    case 0:
        if (D_800C1B61[0] == 3) {
            arg0->f0C = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 1:
        if (func_80117B14(arg0, 2) != 0) {
            func_80053A08(4, 7);
            arg0->f0C = arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 2:
        if (func_80117B14(arg0, 2) != 0) {
            if (D_80098A58 & 0x800000) {
                func_80053AA4(4);
                Cd_enqueue_2(0, 1, 0);
            }
            func_80053A08(4, 9);
            Hud_row_take(PS1_P(u8, D_80120368), 0, 0, 0x50, 0x2C400040);
            PS1_P(StgRec, D_80120368)->f0E = 1;
            arg0->f1C = 0;
            arg0->f0B = 0;
            arg0->f0C = arg0->f0C + 1;
            arg0->state = arg0->state + 1;
        }
        break;
    case 3:
        func_80117E2C(arg0);
        if (PS1_P(StgRec, D_80120368)->f6E <= 0) {
            if (func_80117DFC() != 0) {
                if (D_80098A58 & 0x800000) {
                    func_80053AA4(4);
                    Cd_enqueue_2(0, 1, 0);
                }
                arg0->f0B = 0;
                arg0->state = arg0->state + 1;
            } else {
                arg0->f09 = 5;
                arg0->state = 0;
            }
        }
        break;
    case 4:
        if (func_80042238((u8 *)pl) != 0) {
            func_80053A08(0, 0x1F);
            arg0->state = arg0->state + 1;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001D854(0x10U);
            func_8001A008(0x101, 0, 0);
            func_80017C30(0xAU);
            arg0->state = arg0->state + 1;
        }
        break;
    case 6:
        if ((D_80098A72 == 0) && (D_80098788 == 0)) {
            PS1_P(StgRec, D_80120368)->f08 = 2;
            func_8005D87C();
            func_8005D6E8(PS1_P(u8, D_80120368));
            arg0->state = arg0->state + 1;
        }
        break;
    case 7:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            arg0->state = arg0->state + 1;
        }
        break;
    case 8:
        func_8001DA8C(0x1DU);
        arg0->f08 = 2;
        arg0->f09 = 0;
        arg0->state = 0;
        break;
    }
    if (arg0->state < 4) {
        func_80117DD8(arg0);
    }
}

void func_800423A0(u8 *);
extern s8 D_800B5325;
extern s8 D_800B55F9;
extern s8 D_800C1B11;

void func_80117830(StgRec *h) {
    switch (h->state) {
    case 0:
        func_800423A0(D_800B51B0);
        D_800B55F9 = 1;
        D_800B5325 = 0;
        func_8001D854(0x10);
        if (D_80098A58 & 0x8000000) {
            func_80053AA4(0);
            Cd_enqueue_2(0, 1, 0);
        }
        func_80053A08(0, 0x12);
        h->state = h->state + 1;
        break;
    case 1:
        if ((D_80098A58 & 0x8000000) == 0) {
            func_8001A008(0x101, 0, 0);
            D_800C1B10 = 10;
            D_800C1B11 = 0;
            h->f08 = 2;
            h->f09 = 0;
            h->state = 0;
        }
        break;
    }
}

u8 *func_80031518(void);
extern u32 D_80120364;

void func_80117938(StgRec *arg0) {
    u8 *temp_v0;

    temp_v0 = func_80031518();
    if (temp_v0 != NULL) {
        temp_v0[0] = 1;
        temp_v0[2] = 0x12;
        if (arg0->f03 == 0) {
            ((StgMove *)temp_v0)->pos.x = 0x3200;
            temp_v0[3] = 1;
            ((StgMove *)temp_v0)->pos.z = 0x400;
            ((StgMove *)temp_v0)->rot.y = 0x400;
        } else {
            temp_v0[3] = 2;
            ((StgMove *)temp_v0)->pos.x = 0xA00;
            ((StgMove *)temp_v0)->pos.z = -0x2000;
            ((StgMove *)temp_v0)->rot.y = 0x600;
            temp_v0[6] |= 0x20;
        }
        ((StgMove *)temp_v0)->pos.y = -1;
        ((StgMove *)temp_v0)->rot.z = 0;
        ((StgMove *)temp_v0)->rot.x = 0;
        *(u16 *)(temp_v0 + 0x44) = 0; /* PS1-layout: ang.x low half */
        *(u16 *)(temp_v0 + 0x46) = 0; /* PS1-layout: ang.x high half */
        *(u16 *)(temp_v0 + 0x48) = 0; /* PS1-layout: ang.y low half */
        ((StgMove *)temp_v0)->fix.x = (s32)((u32)((StgMove *)temp_v0)->pos.x << 0x10);
        ((StgMove *)temp_v0)->fix.y = (s32)((u32)((StgMove *)temp_v0)->pos.y << 0x10);
        ((StgMove *)temp_v0)->fix.z = (s32)((u32)((StgMove *)temp_v0)->pos.z << 0x10);
        ((StgMove *)temp_v0)->pos2 = ((StgMove *)temp_v0)->pos;
        ((StgMove *)temp_v0)->fix2 = ((StgMove *)temp_v0)->fix;
        ((StgMove *)temp_v0)->rot2 = ((StgMove *)temp_v0)->rot;
        D_80120364 = PS1_A(temp_v0);
    }
}

u8 *func_80031498(void);

void func_80117A74(void) {
    StgRec *r;

    r = (StgRec *)func_80031498();
    if (r != NULL) {
        r->f02 = 0xC;
        r->pos.x = -0x200;
        r->pos.y = -1;
        r->pos.z = -0x1600;
        r->f56 = 0xC00;
        r->f00 = 1;
        r->f04 = 1;
        r->f03 = 0;
        r->f1C = (s32)((u32)r->pos.x << 0x10);
        r->f20 = (u32)r->pos.y << 0x10;
        r->f24 = (u32)r->pos.z << 0x10;
        r->f0C = PS1_P(u8, D_80120364)[1];
        r->f0F = 1; /* store order kept for the match: with f0F before f0C cc1 hoists the store and the pointer lands in a0 */
        D_80120368 = PS1_A(r);
    }
}

INCLUDE_ASM("asm/us/ovl/st0b/nonmatchings/text_80116A88", func_80117B14);

u8 *func_80031418(void);
extern u8 D_8011C314[];
extern u8 D_8011C315[]; /* the original addresses each byte of the 4-byte rows as its own symbol (a lui each); one base would share the address */
extern u8 D_8011C316[];
typedef struct StgSpawnEnt {
    s32 f0;
    u8 f4;
    u8 f5;
    u8 f6;
    u8 f7;
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 8);
extern StgSpawnEnt D_8011C334[];
extern u32 D_8012036C[];

void func_80117C50(StgRec *arg0, s32 arg1, s32 arg2, u8 *arg3) {
    u8 *rec;
    StgSpawnEnt *e;

    rec = func_80031418();
    if (rec != NULL) {
        rec[0] = 1; /* PS1-layout: the new record's bytes 0, 2, 3, 4, 0xC.. and the word at 0x308 */
        /* PS1-layout: arg3 is an 8-byte table entry, the halfwords at +0, +2, +4 and +6 go to pos.x, pos.y, pos.z and rot.y */
        ((StgMove *)rec)->pos.x = *(u16 *)(arg3 + 0);
        ((StgMove *)rec)->pos.y = *(u16 *)(arg3 + 2);
        ((StgMove *)rec)->pos.z = *(u16 *)(arg3 + 4);
        ((StgMove *)rec)->fix.x = (u32)((StgMove *)rec)->pos.x << 16;
        ((StgMove *)rec)->fix.y = (u32)((StgMove *)rec)->pos.y << 16;
        ((StgMove *)rec)->fix.z = (u32)((StgMove *)rec)->pos.z << 16;
        ((StgMove *)rec)->rot.z = 0; /* store order kept for the match: rot.z before rot.x (the swap changes 2 lines) */
        ((StgMove *)rec)->rot.x = 0;
        ((StgMove *)rec)->rot.y = *(u16 *)(arg3 + 6);
        if (arg1 == 0x2C) {
            D_8012036C[arg2] = PS1_A(rec);
            rec[2] = 0x2C; /* PS1-layout */
            e = &D_8011C334[arg2];
            rec[4] = 0; /* PS1-layout */
            rec[3] = e->f0; /* PS1-layout */
            rec[0xC] = e->f4; /* PS1-layout */
            rec[0xD] = e->f5; /* PS1-layout */
            rec[0xE] = e->f6; /* PS1-layout */
            rec[0xF] = e->f7; /* PS1-layout */
        } else {
            D_801203D4[arg2] = PS1_A(rec);
            rec[2] = 0x32; /* PS1-layout */
            rec[3] = 0; /* PS1-layout */
            rec[4] = 2; /* PS1-layout */
            rec[0xC] = D_8011C314[arg2 * 4]; /* PS1-layout */
            rec[0xD] = D_8011C315[arg2 * 4]; /* PS1-layout */
            rec[0xE] = D_8011C316[arg2 * 4]; /* PS1-layout */
        }
        *(u32 *)(rec + 0x308) = PS1_A(arg0); /* PS1-layout */
    }
}


void func_80117DD8(StgRec *arg0) {
    if (D_800C1B6C == 0) {
        arg0->f09 = 5;
        arg0->state = 0;
    }
}

s32 func_80117DFC(void) {
    if (D_800C1B6C > 0) {
        *(u16 *)D_800C1C84 = 0xFFFF; /* PS1-layout */
        return 1;
    }
    return 0;
}

void func_80117E2C(StgRec *arg0) {
    s32 kind; /* signed: the original compares with slti, a u8 gives sltiu */

    kind = arg0->f0B;
    if (kind != 1) {
        if (kind >= 2) {
            return;
        }
        if (kind != 0) {
            return;
        }
        if ((u32)arg0->f1C < 0x3CU) {
            arg0->f1C = arg0->f1C + 1;
            return;
        }
        func_8001D854(0x10U);
        arg0->f1C = 0;
        arg0->f0B += 1;
        return;
    }
    if (D_80098788 == 0) {
        func_8001A008(0x2A, 0, 0);
        arg0->f0B += 1;
    }
}

extern u32 D_8011C404[];

void func_80117ED0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C404[arg0->f08])(arg0);
}

void func_80117F0C(StgRec *arg0) {
    arg0->f09 = 0;
    arg0->state = 0;
    arg0->f0B = 0;
    arg0->f0C = 0;
    arg0->f0D = 0;
    arg0->f08 = (u8) (arg0->f08 + 1);
}

/* The display buffer D_80098934 points at (PS1-layout, partial; main's GameDB): ordering-table entry 6 at 0x88. */
typedef struct {
    u8 pad0[0x88];
    u32 ot;
} StgDB88;
PS1_LAYOUT(StgDB88, 0x8C);
extern u32 D_80098934[];

/* Link a packet into ordering-table entry 6 of the current display buffer.
 * codegen: inlined, with the extern read through a pointer local, each link loads the buffer word with its own lui/lw as the asm does;
 * addPrim on D_80098934[0] in the caller, or here without the local, keeps the extern's address in a saved register (55 differing lines). */
static inline void Stg_link_move(DR_MOVE *mv) {
    u32 *disp = D_80098934;

    addPrim(&PS1_P(StgDB88, *disp)->ot, mv);
}

/* Scroll four VRAM strips (the stage's animated textures) one step each frame. For each strip, with the counter at state, +0x0B, +0x0C
 * and +0x0D as the row offset, a DR_MOVE copies the rows from the offset on to the top of the destination and, when the offset is not 0,
 * a second one the rows above it to the rest: the source block rotated by the offset. The counters step down by 2 (64-row strips) or
 * 1 (32-row strips) and wrap to 0x3E / 0x1F.
 * codegen: the packet word is read into a local of its own before rc.w and copied into mv after it (mv read straight from the cursor:
 * 92 differing lines; the second draw reusing pkt instead of pkt2: 52); the counter step is a test of its own after the draws, zero
 * first (in the draw's if/else, or with ofs != 0 first: 37 lines); mv is one local for all four strips (one per strip: 100 lines). */
void func_80117F30(StgRec *arg0) {
    RECT rc;
    DR_MOVE *mv;

    {
        s32 ofs = arg0->state;
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        u32 pkt;

        rc.x = 0x2D0;
        pkt = *prim_ptr;
        rc.w = 0x10;
        mv = PS1_P(DR_MOVE, pkt);
        *prim_ptr = PS1_A(mv + 1);
        rc.y = ofs + 0x140;
        rc.h = 0x40 - ofs;
        SetDrawMove(mv, &rc, 0x2D0, 0x100);
        Stg_link_move(mv);
        if (ofs != 0) {
            u32 pkt2 = *prim_ptr;

            rc.y = 0x140;
            rc.h = ofs;
            mv = PS1_P(DR_MOVE, pkt2);
            *prim_ptr = PS1_A(mv + 1);
            SetDrawMove(mv, &rc, 0x2D0, 0x140 - ofs);
            Stg_link_move(mv);
        }
        if (ofs == 0) {
            arg0->state = 0x3E;
        } else {
            arg0->state -= 2;
        }
    }
    {
        s32 ofs = arg0->f0B;
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        u32 pkt;

        rc.x = 0x2C8;
        pkt = *prim_ptr;
        rc.w = 8;
        mv = PS1_P(DR_MOVE, pkt);
        *prim_ptr = PS1_A(mv + 1);
        rc.y = ofs + 0x120;
        rc.h = 0x20 - ofs;
        SetDrawMove(mv, &rc, 0x2C8, 0x100);
        Stg_link_move(mv);
        if (ofs != 0) {
            u32 pkt2 = *prim_ptr;

            rc.y = 0x120;
            rc.h = ofs;
            mv = PS1_P(DR_MOVE, pkt2);
            *prim_ptr = PS1_A(mv + 1);
            SetDrawMove(mv, &rc, 0x2C8, 0x120 - ofs);
            Stg_link_move(mv);
        }
        if (ofs == 0) {
            arg0->f0B = 0x1F;
        } else {
            arg0->f0B -= 1;
        }
    }
    {
        s32 ofs = arg0->f0C;
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        u32 pkt;

        rc.x = 0x370;
        pkt = *prim_ptr;
        rc.w = 0x10;
        mv = PS1_P(DR_MOVE, pkt);
        *prim_ptr = PS1_A(mv + 1);
        rc.y = ofs + 0x140;
        rc.h = 0x40 - ofs;
        SetDrawMove(mv, &rc, 0x370, 0x100);
        Stg_link_move(mv);
        if (ofs != 0) {
            u32 pkt2 = *prim_ptr;

            rc.y = 0x140;
            rc.h = ofs;
            mv = PS1_P(DR_MOVE, pkt2);
            *prim_ptr = PS1_A(mv + 1);
            SetDrawMove(mv, &rc, 0x370, 0x140 - ofs);
            Stg_link_move(mv);
        }
        if (ofs == 0) {
            arg0->f0C = 0x3E;
        } else {
            arg0->f0C -= 2;
        }
    }
    {
        s32 ofs = arg0->f0D;
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        u32 pkt;

        rc.x = 0x368;
        pkt = *prim_ptr;
        rc.w = 8;
        mv = PS1_P(DR_MOVE, pkt);
        *prim_ptr = PS1_A(mv + 1);
        rc.y = ofs + 0x160;
        rc.h = 0x20 - ofs;
        SetDrawMove(mv, &rc, 0x368, 0x140);
        Stg_link_move(mv);
        if (ofs != 0) {
            u32 pkt2 = *prim_ptr;

            rc.y = 0x160;
            rc.h = ofs;
            mv = PS1_P(DR_MOVE, pkt2);
            *prim_ptr = PS1_A(mv + 1);
            SetDrawMove(mv, &rc, 0x368, 0x160 - ofs);
            Stg_link_move(mv);
        }
        if (ofs == 0) {
            arg0->f0D = 0x1F;
        } else {
            arg0->f0D -= 1;
        }
    }
}

void func_801183FC(void) {}

void func_80118404(StgRec *arg0) {
    u16 x = arg0->f38.x + 2;
    s16 y = arg0->f38.y - 1;

    arg0->f38.y = y;
    arg0->f38.x = x;
    if (y == -100) {
        arg0->f09++;
    }
}

void func_80118448(void) {}

void func_80118450(StgRec *arg0) {
    u16 x = arg0->f38.x;
    s16 y;

    arg0->f38.x = x - 2;
    y = arg0->f38.y + 1;
    arg0->f38.y = y;
    if ((u16) y == 0) {
        arg0->f09 = 0;
    }
}

extern u32 D_8011C40C[];

void func_8011847C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C40C[arg0->f09])(arg0);
}

void func_801184B8(void) {}

void func_801184C0(StgRec *r) {
    u16 temp_v0;
    s16 temp_v1;

    temp_v0 = (u16) (r->f38.x - 2);
    temp_v1 = (s16) (r->f38.y + 1);
    r->f38.y = temp_v1;
    r->f38.x = (s16) temp_v0;
    if (temp_v1 == 0x64) {
        r->f09 = (u8) (r->f09 + 1);
    }
}

void func_80118504(void) {}

void func_8011850C(StgRec *arg0) {
    arg0->f38.x = (s16)((u16)arg0->f38.x + 2);
    arg0->f38.y = (s16)((u16)arg0->f38.y - 1);
    if (arg0->f38.x == 0) {
        arg0->f09 = 0;
    }
}

extern u32 D_8011C41C[];

void func_8011853C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C41C[arg0->f09])(arg0);
}

void func_80118578(void) {}

void func_80118580(StgRec *arg0) {
    *(s16 *)((u8 *)arg0 + 0x0C) += 0x11; /* PS1-layout */
}

void func_80118580(StgRec *arg0);
void func_80118594(StgRec *r) {
    if (r->f09 == 0) {
        func_80118578();
    } else {
        func_80118580(r);
    }
}

extern u32 D_8011C42C[];

void func_801185D4(ObjHdr *arg0) {
    VECTOR scale;
    /* unused frame slot shared with the sibling functions st0c:func_8010B6D8 (in other stage overlays): the same 152 B frame, registers saved at sp+16/20/24/40/48/56/136/140/144/148, unused local area sp+28..39, sp+72..135 */
    s32 pad1[2]; /* unused frame locals: the original frame is 0x48 bytes larger than the locals it uses (8 bytes between scale and m, 0x40 above m) */
    MATRIX m;
    /* unused frame slot shared with the sibling functions st0c:func_8010B6D8 (in other stage overlays): the same 152 B frame, registers saved at sp+16/20/24/40/48/56/136/140/144/148, unused local area sp+28..39, sp+72..135 */
    s32 pad2[16];
    MATRIX *mat;

    if (((StgRec *)arg0)->f08 == 0) {
        ((StgRec *)arg0)->f00 |= 4;
        func_8002F9C4((u8 *)arg0, &((StgRec *)arg0)->f03);
        *(s16 *)((u8 *)arg0 + 0x10) = 0; /* PS1-layout */
        ((StgRec *)arg0)->f40 = 0x808080;
        ((StgRec *)arg0)->f08 = ((StgRec *)arg0)->f08 + 1;
    }
    PS1_FN(StgFn, D_8011C42C[((StgRec *)arg0)->f03])((StgRec *)arg0);
    mat = (MATRIX *)((u8 *)arg0 + 0x18); /* PS1-layout: matrix view at +0x18 (8 words) */
    *(u32 *)((u8 *)arg0 + 0x18) = 0x1000; /* PS1-layout */
    ((StgRec *)arg0)->f1C = 0;
    ((StgRec *)arg0)->f20 = 0x1000;
    ((StgRec *)arg0)->f24 = 0;
    ((StgRec *)arg0)->f28 = 0x1000;
    ((StgRec *)arg0)->f2C = 0;
    ((StgRec *)arg0)->f30 = 0;
    ((StgRec *)arg0)->f34 = 0;
    /* matching form: the scale is stored z, y, x (the original's store order) */
    scale.vz = 0x1000;
    scale.vy = 0x1000;
    scale.vx = 0x1000;
    ScaleMatrix(mat, &scale);
    /* matching form: the matrix is initialised with word stores in this order (halfword stores, padding included, change the code) */
    *(s32 *)&m = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x8) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x10) = 0x1000; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0x4) = 0; /* PS1-layout */
    *(s32 *)((u8 *)&m + 0xC) = 0; /* PS1-layout */
    m.t[0] = 0;
    m.t[1] = 0;
    m.t[2] = 0;
    RotMatrixZ(*(s16 *)((u8 *)arg0 + 0xC), &m); /* PS1-layout */
    MulMatrix(mat, &m);
}

extern s8 Game_stage[];
void func_801186E8(s32 arg0) {
    u8 stage = *Game_stage; /* u8: a full-width local (u32 or s32) differs by 1 line, same size (score 200) */

    D_800C356C = -1;
    D_800C356F = arg0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
    D_800C356E = stage;
}

void func_80118730(StgRec *arg0) {
    if (arg0->f0D == 0) {
        *(u8 *)((u8 *)arg0 + 0x448) = 0; /* PS1-layout: byte at +0x448 of the stage record */
        arg0->f0D = (s8)((u8)arg0->f0D + 1);
    }
}

void func_80118758(StgRec *arg0) {
    s8 temp_v1;

    temp_v1 = arg0->f0D;
    switch (temp_v1) {
    case 0:
        *(u8 *)((u8 *)arg0 + 0x448) = 0xD; /* PS1-layout */
        arg0->f0E = 0;
        arg0->f0D = (s8) ((u8) arg0->f0D + 1);
        return;
    case 1:
        arg0->f0E = (u8) (arg0->f0E + 1);
        *(s32 *)((u8 *)arg0 + 0x430) = (s32) (*(s32 *)((u8 *)arg0 + 0x430) + 0xFFFB0000); /* PS1-layout */
        if ((s8) arg0->f0E == 0x1E) {
            arg0->f0C = 0;
            arg0->f0D = 0;
        }
        return;
    }
}

void func_801187D4(StgRec *arg0) {
    s8 temp_v1;

    temp_v1 = arg0->f0D;
    switch (temp_v1) {
    case 0:
        *(u8 *)((u8 *)arg0 + 0x448) /* PS1-layout */ = 0xC;
        arg0->f0D = (s8)((u8)arg0->f0D + 1);
        return;
    case 1:
        *(s32 *)((u8 *)arg0 + 0x430) /* PS1-layout */ += 0x50000;
        return;
    }
}

void func_80118824(StgRec *arg0) {
    if (arg0->f0D == 0) {
        *(u8 *)((u8 *)arg0 + 0x448) /* PS1-layout */ = 0x80;
        *(u8 *)((u8 *)arg0 + 0x168) /* PS1-layout */ = 0;
        *(u8 *)((u8 *)arg0 + 0x169) /* PS1-layout */ = 0;
        arg0->f0D = (s8)((u8)arg0->f0D + 1);
    }
}

extern u32 D_80120314[];

void func_80118854(u8 *arg0) {
    PS1_FN(StgFn, D_80120314[((StgRec *)arg0)->f0C])((StgRec *)arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x428) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x438) /* PS1-layout */);
    func_80030150((s32 *)&((StgMove *)arg0)->fix, (s16 *)&((StgMove *)arg0)->pos);
}

void func_801188B4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (arg0->f10 == 0) {
        if (*Game_stage == 0xB) {
            func_801186E8(2);
            pl->savedFix.x = 0xFE000000;
            pl->savedFix.z = 0xFE000000;
            pl->savedFix.y = 0xFEFF0000; /* stored in each arm: a shared temporary takes another register */
        } else {
            func_801186E8(0);
            pl->savedFix.x = 0x0C000000;
            pl->savedFix.z = 0x14000000;
            pl->savedFix.y = 0xFFFF0000;
        }
        pl->savedRot.y = 0x800;
    }
    if (arg0->f10 == 0xA) {
        pl->f0C = 1;
        pl->f0D = 0;
    }
}

void func_801186E8(s32 arg0);
void func_80118978(StgHdlRec *h) {
    s32 stage_arg;
    StgFx *fx;
    StgRec *obj;

    if (((StgRec *)h)->f10 == 0) {
        stage_arg = 1;
        if (Game_stage[0] == 0xB) {
            stage_arg = 6;
        }
        func_801186E8(stage_arg);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 5) {
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 1;
            fx->f2 = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = 0x85;
            fx->f1E = -0x16E;
            fx->f0D = 0;
            fx->f20 = -0xC8;
        }
    }
    if (((StgRec *)h)->f10 == 0x72) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f09 = 1;
    }
    if (((StgRec *)h)->f10 == 0xAC) {
        obj = PS1_P(StgRec, ((StgRec *)h)->f24);
        obj->f09 = 0;
    }
}

void func_80118A74(StgHdlRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (((StgRec *)h)->f10 == 0) {
        if (Game_stage[0] == 0xB) {
            func_801186E8(2);
        } else {
            func_801186E8(0);
        }
        PS1_P(StgRec, ((StgRec *)h)->f24)->f00 &= 0xFD;
        pl->f0C = 3;
        pl->f0D = 0;
    }
    if (((StgRec *)h)->f10 == 1) {
        pl->f00 &= 0xFE;
    }
    if (((StgRec *)h)->f10 == 0x14) {
        pl->f00 |= 1;
    }
}

/* The same function as st0c's func_801017A0 (identical asm: tools/families.py). */
void func_80118B38(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    if (arg0->f10 == 0) {
        PS1_P(StgRec, arg0->f28)->f00 |= 2;
        PS1_P(StgRec, arg0->f2C)->f00 |= 2;
        if (*Game_stage == 0xB) {
            func_801186E8(7);
        } else {
            func_801186E8(2);
        }
        pl->savedFix.x = 0; /* matching: the saved fixed-position clear in the order x, z, y (x, y, z order changes two listing lines) */
        pl->savedFix.z = 0;
        pl->savedFix.y = 0;
        pl->f0D = 0;
        pl->f0C = 0;
    }
    if (arg0->f10 == 0xF) {
        PS1_P(StgRec, arg0->f28)->f09 = PS1_P(StgRec, arg0->f28)->f09 + 1;
        PS1_P(StgRec, arg0->f2C)->f09 = PS1_P(StgRec, arg0->f2C)->f09 + 1;
    }
    if (arg0->f10 == 0x46) {
        pl->f0C = 2;
        pl->f0D = 0;
    }
}

void func_8001E6C0(s32, s32, s32);
extern u32 D_800BC7F0;
extern u8 D_80120214[];
extern u8 D_80120114[];
extern u8 D_80120324[];
extern u8 D_801200D8[10 * 0x14];
void func_80118C34(StgHdlRec *arg0) {
    PL_WORK *pl;
    s32 i;
    u8 *p;

    func_8001E6C0(0, 0, 0);
    func_8002EE90(0x56, 0x80);
    if (*Game_stage == 0xB) {
        D_800BC7F0 = PS1_A(D_80120214);
    } else {
        D_800BC7F0 = PS1_A(D_80120114);
    }
    arg0->fA4 = PS1_A(D_80120324);
    i = 0;
    p = D_801200D8;
    do {
        func_8001EAE8(p);
        i += 1;
        p += 0x14; /* PS1-layout: 0x14-byte spawn records */
    } while (i < 10);
    pl = (PL_WORK *)D_800B51B0;
    pl->kind = 3;
    pl->f09 = 1;
    *(u32 *)((u8 *)pl + 0x0C) = 0; /* PS1-layout */
}

void func_80118D00(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}
