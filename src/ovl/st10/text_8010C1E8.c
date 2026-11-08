#include "common.h"
#include "mojislot.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "bearing.h"
#include "actorhelpers.h"
#include "gamehelpers.h"
extern u16 Game_stage;
void func_8001EC0C(void);
void func_8001F070(void);
void func_80108834(StgRec *);
extern u8 D_80110054[];
extern u8 D_80110084[];
void func_8001DF10(void *);
extern u8 D_8011005C[];
void func_80031988(u8 *arg0);
s16 func_80104C50(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_8010A518(void *arg0);
void func_80031824(u8 *arg0);
extern u8 D_8010F048[];
extern u8 D_8010F1D4[];
extern u8 D_8010F1F0[];
extern u8 D_8010F2AC[];
extern u8 D_8010F2EC[];
extern u8 D_8010F2F0[];
void func_801002EC(void);
void func_80100838(TitleCtl *h);
void func_80100840(TitleCtl *h);
void func_80100894(TitleCtl *h);
void func_801008E8(TitleCtl *h);
void func_8010093C(TitleCtl *h);
extern u8 D_80110064[];
void func_80100944(TitleCtl *h);
extern u8 D_8011008C[];
void func_80100990(TitleCtl *h);
extern u8 D_8011006C[];
void func_801009DC(TitleCtl *h);
void func_80100A28(TitleCtl *h);
extern u8 D_80110074[];
void func_80100A44(TitleCtl *h);
extern u8 D_8011007C[];
void func_80100A90(TitleCtl *h);
s32 func_80100B94(TitleCtl *h);
s32 func_80100BB4(TitleCtl *h);
extern u32 D_80110138[];
void func_80100BD4(StgRec *arg0);
void func_80100E38(StgHdlRec *arg0);
void func_80100E60(StgHdlRec *arg0);
void func_80101178(StgHdlRec *arg0);
void func_80101794(u8 *arg0);
extern u32 D_80114424[];
void func_80102338(ObjHdr *arg0);
void func_801026F0(StgRec *arg0);
extern u32 D_80114454[];
void func_80102710(StgRec *arg0);
extern u8 D_80114464[][16];
s32 func_80104C00(s32);
void func_8010274C(StgRec *arg0);
s32 func_80104B60(s32);
void func_801027BC(StgRec *arg0);
void func_80102830(StgRec *arg0);
void func_80102898(StgRec *arg0);
extern u32 D_801144A4[];
void func_801028B4(StgRec *arg0);
void func_801028F0(StgRec *arg0);
extern u8 D_80114510[][16];
extern u8 D_801144D0[];
s32 func_80104C10(u8);
extern u8 D_80114530[];
void func_80102948(StgRec *arg0);
u8 func_80104CA0(StgRec *, s32, s32);
void func_80102AAC(StgRec *arg0);
void func_80102B90(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80102BB8(StgRec *arg0);
void func_80102C34(StgRec *arg0);
void func_80102CB0(StgRec *arg0);
void func_80102D14(StgRec *arg0);
void func_80102DFC(StgRec *arg0);
void func_80102EB8(StgRec *arg0);
void func_80102F5C(StgRec *arg0);
extern u32 D_80114540[];
void func_80102FA0(StgRec *arg0);
void func_80102FDC(StgRec *arg0);
extern u8 D_8011456C[][16];
extern u8 D_8011455C[];
void func_80103010(StgRec *arg0);
void func_80103480(StgRec *arg0);
void func_801034A8(StgRec *arg0);
void func_80103550(StgRec *arg0);
extern u32 D_8011459C[];
void func_801035DC(StgRec *arg0);
void func_80103618(StgRec *arg0);
void func_80103A3C(StgRec *arg0);
void func_80103A64(StgRec *arg0);
void func_80103B0C(StgRec *arg0);
void func_80103B70(StgRec *arg0);
extern u32 D_80114608[];
void func_80103BC0(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80103BFC(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80103CE8(StgRec *arg0);
void func_80103DBC(StgRec *arg0);
u8 func_80103E60(StgRec *);
void func_80103EE4(StgRec *arg0);
extern u32 D_80114618[];
void func_80103FA8(StgRec *arg0);
void func_80103FE4(StgRec *arg0);
void func_801040D0(StgRec *arg0);
void func_801041A4(StgRec *arg0);
extern u32 D_80114624[];
void func_80104268(StgRec *arg0);
void func_801042A4(StgRec *arg0);
void func_801043F8(StgRec *arg0);
void func_80104448(StgRec *arg0);
extern u32 D_8011463C[];
void func_801044AC(StgRec *arg0);
u32 func_8003A13C(void);
void func_80104648(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_801046D0(StgRec *arg0);
void func_80104788(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_801047E0(StgRec *arg0);
extern u32 D_80114650[];
void func_801048B4(StgRec *arg0);
void func_801048F0(StgRec *arg0);
void func_801049D8(StgRec *arg0);
void func_80104A58(StgRec *arg0);
extern u32 D_800B5334;
void func_80104AF8(StgRec *arg0);
s32 func_80104B60(s32 arg0);
s32 func_80104C00(s32 arg0);
s32 func_80104C10(u8 arg0);
extern u8 D_801143A8[];
s16 func_80104C50(StgRec *arg0, s32 arg1);
extern u32 D_8011465C[];
void func_80104D48(ObjHdr *arg0);
void func_80105068(StgRec *arg0);
void func_80105C84(u8 *arg0, u8 arg1);
void func_80105CA4(u8 *arg0, u8 arg1);
extern u32 D_80114684[];
void func_80105F44(ObjHdr *arg0);
void func_801065FC(u8 *arg0);
void func_80107B88(u8 *arg0);
void func_801086DC(StgRec *arg0);
void func_80108814(StgRec *arg0);
void func_80108910(StgRec *arg0);
void func_80108C48(StgRec *arg0);
void func_8010924C(StgRec *arg0);
extern u32 D_8011489C[];
void func_80109A6C(ObjHdr *arg0);
void func_8010A2C8(StgRec *arg0);
void func_8010A2D0(StgRec *arg0);
void func_8010A2F4(StgRec *arg0);
void func_8010A324(StgRec *arg0);
void func_8010A32C(StgRec *arg0);
void func_8010A380(StgRec *arg0);
void func_8010A3A0(StgRec *arg0);
extern u32 D_801148C0[];
void func_8010A664(ObjHdr *arg0);
void func_8010AB98(StgRec *arg0, StgFx *arg1);
void func_8010ABD8(StgRec *arg0, StgFx *arg1);
extern u32 D_801148E8[];
void func_8010B760(ObjHdr *arg0);
void func_8010BD78(StgRec *arg0);
void func_8010BD80(StgRec *arg0);
extern u32 D_80114920[];
void func_8010C05C(StgRec *arg0);
void func_8010CBD0(u8 arg0, u8 arg1);
extern s32 D_8008CACC[];
extern s32 D_8008CE00;
extern s32 D_8008CE04;
extern s32 D_8008CE08;
extern s32 D_8008CE3C;

/* Switch on state (pl = Player_work); state++ unless stated.
 * 0: pl->f09 = 0x10, pl byte 0xA = 0. 1: func_8005382C(0, D_8008CACC[f0B], -1). 2: when D_80098A58 has no mask 0x08000000: state++ if its low byte is 0, else state = 0x14.
 * 3: when func_8004327C(-0xA) < 0: func_8005382C(0, D_8008CE08, -1), state = 0x14; otherwise Game_zenny_add(-0xA, 0, 0), f0E = 0x10, state++.
 * 4: pl->f09 = 0x11, pl byte 0xA = 0. 5: when pl->fA7 < 0: f0E = 0x10, state++. 6: when f0E is 0: func_8001A050(0x13E, &f38), f0E = 0x10, state++; else f0E--.
 * 7: when f0E is 0: func_8005382C(0, D_8008CE00, -1), state++; else f0E--.
 * 8: when D_80098A58 has no mask 0x08000000: pl->f09 = 0x14, pl byte 0xA = 0, func_8005382C(0, D_8008CE04, -1), func_8001A050(0x13F, &f38), func_80043340(pl->fB0, 0), f0C |= 1, func_8010CBD0(f0D, 2), state++.
 * 9: when pl->fA7 < 0: state++. 10: when D_80098A58 has no mask 0x08000000: func_8005382C(0, D_8008CE3C, -1), pl->f09 = 0x13, pl byte 0xA = 0, state++.
 * 11: when D_80098A58 has no mask 0x08000000 and pl->fA7 < 0: state = 0x14. 12 to 19: nothing. 20: when D_80098A58 has no mask 0x08000000: state++.
 * 21: when func_8003A13C() is 0: pl->f09 = 0, pl byte 0xA = 0, pl->f184 = 0, f08 = 1, f09 = 0, state = 0.
 * After the switch, when pl->f09 is 0xB or 0xC: Moji_work_stop_all(), pl->f184 = 0, f08 = 1, f09 = 0, state = 0. */
void func_8010C1E8(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->state) {
    case 0:
        pl->f09 = 0x10;
        *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
        obj->state++;
        break;
    case 1:
        func_8005382C(0, D_8008CACC[obj->f0B], -1);
        obj->state++;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            if (!(D_80098A58 & 0xFF)) {
                obj->state++;
            } else {
                obj->state = 0x14;
            }
        }
        break;
    case 3:
        if (func_8004327C(-0xA) < 0) {
            func_8005382C(0, D_8008CE08, -1);
            obj->state = 0x14;
        } else {
            Game_zenny_add(-0xA, 0, 0);
            obj->f0E = 0x10;
            obj->state++;
        }
        break;
    case 4:
        pl->f09 = 0x11;
        *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
        obj->state++;
        break;
    case 5:
        if (pl->fA7 < 0) {
            obj->f0E = 0x10;
            obj->state++;
        }
        break;
    case 6:
        if ((s8)obj->f0E == 0) {
            func_8001A050(0x13E, &obj->f38);
            obj->f0E = 0x10;
            obj->state++;
        } else {
            obj->f0E--;
        }
        break;
    case 7:
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else {
            func_8005382C(0, D_8008CE00, -1);
            obj->state++;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            func_8005382C(0, D_8008CE04, -1);
            func_8001A050(0x13F, &obj->f38);
            func_80043340(pl->fB0, 0);
            obj->f0C |= 1;
            func_8010CBD0((u8)obj->f0D, 2);
            obj->state++;
        }
        break;
    case 9:
        if (pl->fA7 < 0) {
            obj->state++;
        }
        break;
    case 10:
        if (!(D_80098A58 & 0x08000000)) {
            func_8005382C(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            obj->state++;
        }
        break;
    case 11:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            obj->state = 0x14;
        }
        break;
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        break;
    case 20:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state++;
        }
        break;
    case 21:
        if (func_8003A13C() == 0) {
            pl->f09 = 0;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            pl->f184 = 0;
            obj->f08 = 1;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
    }
}

void func_8001E3F0(s32);
s32 func_8004324C(s8 *);
void func_8002F9C4(u8 *, u8 *);
void func_80031A4C(u8 *);
void func_8010CB24(void);
extern u32 D_8008CE0C;
extern s16 D_8011493C[4][2];

/* Switch on state (pl = Player_work); state++ unless stated.
 * 0: pl->fBD |= 0x40; when func_8004324C(pl) is 0: pl->f09 = 0x10, pl byte 0xA = 0, state++.
 * 1: when f0C has mask 2: state = 0x1E; else when rand() & 1: func_8010CBD0(f0D, 1), state = 0x14, f0C |= 2; else f0E = 0x10, state = 0xA.
 * 10: when f0E is 0: func_8001A050(0x13E, &f38), f0E = 0x10, state++; else f0E--. 11: when f0E is 0: func_8005382C(0, D_8008CE00, -1), state++; else f0E--.
 * 12: when D_80098A58 has no mask 0x08000000: pl->f09 = 0x14, pl byte 0xA = 0, func_8005382C(0, D_8008CE04, -1), func_8001A050(0x13F, &f38), func_80043340(pl->fB0, 0), state++.
 * 13: when pl->fA7 < 0: state++. 14: when D_80098A58 has no mask 0x08000000: func_8001E3F0(0), state++. 15: when D_80098A58 has no mask 0x08000000: func_8005382C(0, D_8008CE3C, -1), pl->f09 = 0x13, pl byte 0xA = 0, state++.
 * 16: when D_80098A58 has no mask 0x08000000 and pl->fA7 < 0: pl->f09 = 0x10, pl byte 0xA = 0, state++. 17: same test: state = 0x28.
 * 20: f03 += 4; func_8002F9C4(o, &f03); the matrix words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixY((f03 & 3) << 10, the matrix at 0x18); f0B = 0; state++; func_8001A050(0xA4, &f38).
 * 21: fx = func_80031618(); when non-null: fx->f00 = 1, f02 = 0xB, f03 = 3, f0E = 0x14, f0C = 0, f0D = 0, f0F = 8, the position at 0x1C = (f38.x + D_8011493C[f03 & 3][0], f38.y - 0xC8, f38.z), fx->f09 = 4; obj's f0E = 2 and state++ are inside the same non-null test, so they too need the allocation to succeed (on failure obj stays in state 21 with f0E unchanged).
 * 22: when f0E is nonzero: f0E--; else when f0B < 8: state--, f0B++; else f0B = 0, state++. 23: func_8005382C(0, D_8008CE0C, -1), state++. 24: when D_80098A58 has no mask 0x08000000: state = 0x28.
 * 30: fx = func_80031618(); when non-null: fx->f00 = 5, f02 = 0x80, f03 = 0x41, f38 = f38 with y - 0x64; the word at 0x44 = the address of fx; f00 &= 0xFD; when f0C has no mask 8: func_8010CB24(); then, whether or not that ran: func_8001E3F0(1); f0C |= 4; func_8010CBD0(f0D, 0); state++.
 * 31: when the f00 of the record at the word 0x44 is 0: state = 0x28.
 * 40: when func_8003A13C() is 0: when f0C has no mask 8: pl->f09 = 0x10, pl byte 0xA = 2, pl->f184 = 0, pl->fBD &= 0xBF; then, whether or not f0C had mask 8: state++.
 * 41: f08 = 1, f09 = 0, state = 0; when f0C has mask 4: func_80031A4C(o).
 * After the switch, when pl->f09 is 0xB or 0xC: Moji_work_stop_all(), pl->f184 = 0, pl->fBD &= 0xBF, f08 = 1, f09 = 0, state = 0; when f0C has mask 4: func_80031A4C(o). */
void func_8010C4F0(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgRec *p;
    u32 *m;
    StgPos *q;

    switch (obj->state) {
    case 0:
        pl->fBD |= 0x40;
        if (func_8004324C((s8 *)pl) == 0) {
            pl->f09 = 0x10;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            obj->state++;
        }
        break;
    case 1:
        if (obj->f0C & 2) {
            obj->state = 0x1E;
        } else if (rand() & 1) {
            func_8010CBD0(obj->f0D, 1);
            obj->state = 0x14;
            obj->f0C |= 2;
        } else {
            obj->f0E = 0x10;
            obj->state = 0xA;
        }
        break;
    case 10:
        if ((s8)obj->f0E == 0) {
            func_8001A050(0x13E, &obj->f38);
            obj->f0E = 0x10;
            obj->state++;
        } else {
            obj->f0E--;
        }
        break;
    case 11:
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else {
            func_8005382C(0, D_8008CE00, -1);
            obj->state++;
        }
        break;
    case 12:
        if (!(D_80098A58 & 0x08000000)) {
            pl->f09 = 0x14;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            func_8005382C(0, D_8008CE04, -1);
            func_8001A050(0x13F, &obj->f38);
            func_80043340(pl->fB0, 0);
            obj->state++;
        }
        break;
    case 13:
        if (pl->fA7 < 0) {
            obj->state++;
        }
        break;
    case 14:
        if (!(D_80098A58 & 0x08000000)) {
            func_8001E3F0(0);
            obj->state++;
        }
        break;
    case 15:
        if (!(D_80098A58 & 0x08000000)) {
            func_8005382C(0, D_8008CE3C, -1);
            pl->f09 = 0x13;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            obj->state++;
        }
        break;
    case 16:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            pl->f09 = 0x10;
            *(u8 *)((u8 *)pl + 0xA) = 0; /* PS1-layout */
            obj->state++;
        }
        break;
    case 17:
        if (!(D_80098A58 & 0x08000000) && (pl->fA7 < 0)) {
            obj->state = 0x28;
        }
        break;
    case 20:
        obj->f03 += 4;
        func_8002F9C4((u8 *)obj, &obj->f03);
        m = (u32 *)((u8 *)obj + 0x18); /* PS1-layout: the MATRIX at 0x18 is cleared with word stores, as the original does; matching form: named component stores (with the alignment halfword and the translation words) change 67 listing lines and grow the function from 1408 to 1428 bytes */
        m[0] = 0x1000;
        m[1] = 0;
        m[2] = 0x1000;
        m[3] = 0;
        m[4] = 0x1000;
        m[5] = 0;
        m[6] = 0;
        m[7] = 0;
        RotMatrixY((u32)(obj->f03 & 3) << 10, (MATRIX *)m);
        obj->f0B = 0;
        obj->state++;
        func_8001A050(0xA4, &obj->f38);
        break;
    case 21:
        p = (StgRec *)func_80031618();
        if (p != NULL) {
            p->f00 = 1;
            p->f02 = 0xB;
            p->f03 = 3;
            p->f0E = 0x14;
            p->f0C = 0;
            p->f0D = 0;
            p->f0F = 8;
            q = (StgPos *)((u8 *)p + 0x1C); /* PS1-layout */
            q->x = obj->f38.x + D_8011493C[obj->f03 & 3][0];
            q->y = obj->f38.y - 0xC8;
            q->z = obj->f38.z;
            p->f09 = 4;
            obj->f0E = 2;
            obj->state++;
        }
        break;
    case 22:
        if ((s8)obj->f0E != 0) {
            obj->f0E--;
        } else if (obj->f0B < 8) {
            obj->state--;
            obj->f0B++;
        } else {
            obj->f0B = 0;
            obj->state++;
        }
        break;
    case 23:
        func_8005382C(0, D_8008CE0C, -1);
        obj->state++;
        break;
    case 24:
        if (!(D_80098A58 & 0x08000000)) {
            obj->state = 0x28;
        }
        break;
    case 30:
        p = (StgRec *)func_80031618();
        if (p != NULL) {
            p->f00 = 5;
            p->f02 = 0x80;
            p->f03 = 0x41;
            p->f38 = obj->f38;
            p->f38.y = obj->f38.y - 0x64;
            *(u32 *)((u8 *)obj + 0x44) = PS1_A(p); /* PS1-layout */
            obj->f00 &= 0xFD;
            if (!(obj->f0C & 8)) {
                func_8010CB24();
            }
            func_8001E3F0(1);
            obj->f0C |= 4;
            func_8010CBD0(obj->f0D, 0);
            obj->state++;
        }
        break;
    case 31:
        p = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x44)) /* PS1-layout */;
        if ((s8)p->f00 == 0) {
            obj->state = 0x28;
        }
        break;
    case 40:
        if (func_8003A13C() == 0) {
            if (!(obj->f0C & 8)) {
                pl->f09 = 0x10;
                *(u8 *)((u8 *)pl + 0xA) = 2; /* PS1-layout */
                pl->f184 = 0;
                pl->fBD &= 0xBF;
            }
            obj->state++;
        }
        break;
    case 41:
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
        if (obj->f0C & 4) {
            func_80031A4C((u8 *)obj);
        }
        break;
    }
    if ((u32)(pl->f09 - 0xB) < 2U) {
        Moji_work_stop_all();
        pl->f184 = 0;
        pl->fBD &= 0xBF;
        obj->f08 = 1;
        obj->f09 = 0;
        obj->state = 0;
        if (obj->f0C & 4) {
            func_80031A4C((u8 *)obj);
        }
    }
}


/* Returns func_80031EF0(&obj->f38, ((f03 << 10) - 0x400) & 0xC00, 0x1FF, &pl->pos, pl->f56, 0x1FF). */
u8 func_8010CA70(StgRec *obj, StgRec *pl) {
    return func_80031EF0((SVECTOR *)&obj->f38, ((obj->f03 << 10) - 0x400) & 0xC00, 0x1FF, (SVECTOR *)&pl->pos, pl->f56, 0x1FF);
}

/* Stg_selected_react: if obj (a stage record) is the player's current selection (D_800B5334 holds its address) it picks a reaction from the flag byte f0C and returns 1,
 * else it returns 0. Bit 1 of f0C gives f09 = 0 and f0B = 0xCB; otherwise bit 0 gives f09 = 1 and f0B = 0xCA; otherwise f09 = 2 and f0B = 0xCC. What f09 and the
 * 0xCA..0xCC values in f0B stand for is not known. */
s32 Stg_selected_react(StgRec *obj) {
    u8 cflags;
    s32 selected;

    /* codegen: the selection test goes through a local; written inline the compiler reuses the loaded address for the later field accesses */
    selected = D_800B5334 == PS1_A(obj);
    if (selected) {
        cflags = obj->f0C;
        if (cflags & 2) {
            obj->f09 = 0;
            obj->f0B = 0xCB;
        } else if (cflags & 1) {
            obj->f09 = 1;
            obj->f0B = 0xCA;
        } else {
            obj->f09 = 2;
            obj->f0B = 0xCC;
        }
        return 1;
    }
    return 0;
}

void func_8001DCD0(u32 n);
void func_8001E390(u32 arg0);
/* When Sce_flag_test(0x220) and Sce_flag_test(0x221) are both set: func_8001DCD0(0x220), func_8001DCD0(0x221), func_8001E390(0x2E0). When only 0x220 is set: func_8001DCD0(0x220), func_8001DA8C(0x221). Otherwise func_8001DA8C(0x220). */
void func_8010CB24(void) {
    if (Sce_flag_test(0x220U) != 0 && Sce_flag_test(0x221U) != 0) {
        func_8001DCD0(0x220U);
        func_8001DCD0(0x221U);
        func_8001E390(0x2E0);
        return;
    }
    if (Sce_flag_test(0x220U) != 0 || Sce_flag_test(0x221U) == 0) {
        if (Sce_flag_test(0x220U) != 0 && Sce_flag_test(0x221U) == 0) {
            func_8001DCD0(0x220U);
            func_8001DA8C(0x221U);
            return;
        }
    }
    func_8001DA8C(0x220U);
}

/* When Game_stage is 0x105: func_8001DA8C(index * 4 + 0x681 + offset). */
void func_8010CBD0(u8 index, u8 offset) {
    s32 t;
    if (Game_stage == 0x105) {
        t = index * 4 + 0x681;
        func_8001DA8C(t + offset);
    }
}

extern u32 D_8011494C[];

/* Runs the state handler of a stage record: calls the function that the table D_8011494C holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_8010CC10(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_8011494C[obj->f08])(obj);
}

/* The record func_80127D08 and func_80128B0C set up (PS1-layout, offsets in the comments): +0x18 is a MATRIX (rotation part 0x18..0x2C, translation 0x2C..0x34 zeroed here). */
typedef struct {
    u8 f00;
    u8 pad01[2];
    u8 f03;
    u8 pad04[4];
    u8 f08;
    u8 f09;
    u8 f0A;
    u8 pad0B;
    u8 f0C;
    s8 f0D;
    u8 pad0E;
    s8 f0F;
    u32 f10;      /* 0x10, the PS1 address of D_80137674 / D_801376B4 */
    u8 pad14[4];
    u32 m[8];     /* 0x18 */
    u8 pad38[6];
    s16 f3E;      /* 0x3E */
    u32 f40;      /* 0x40 */
    s32 f44;      /* 0x44 */
    u32 f48;      /* 0x48 */
    u32 f4C;      /* 0x4C */
} St05Orb;
PS1_LAYOUT(St05Orb, 0x50);
#define ORB ((St05Orb *)rec)
extern u8 D_80114970[];
/* Init: f00 |= 6; when f03 is 0: f44 = f3E, f3E = 0. func_8002F9C4(o, o + 3); the matrix words m[0..7] = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixY(f0F << 6, m); f40 = 0x808080; f10 = the address of D_80114970; f48, f4C = 0; f08++. */
void func_8010CC4C(StgRec *rec) {
    /* unused frame slot shared with the sibling functions func_8010D818 (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: 16 bytes of locals in the original (frame 0x28) */
    s32 h;

    ORB->f00 |= 6;
    if (ORB->f03 == 0) {
        h = ORB->f3E;
        ORB->f3E = 0;
        ORB->f44 = h;
    }
    func_8002F9C4((u8 *)ORB, (u8 *)ORB + 3);
    ORB->m[0] = 0x1000;
    ORB->m[1] = 0;
    ORB->m[2] = 0x1000;
    ORB->m[3] = 0;
    ORB->m[4] = 0x1000;
    ORB->m[5] = 0;
    ORB->m[6] = 0;
    ORB->m[7] = 0;
    RotMatrixY((s32)((u32)(s32)ORB->f0F << 6), (MATRIX *)ORB->m);
    ORB->f40 = 0x808080;
    ORB->f10 = PS1_A(D_80114970);
    ORB->f48 = 0;
    ORB->f4C = 0;
    ORB->f08 = ORB->f08 + 1;
}

void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_80114958[];

/* Calls D_80114958[f03](obj). When f03 is not 2: func_80051B68(obj, 7, 0, 0); p = f38 with y - 0x2D; func_800341BC(&p, 0x28, 0, 0x8000, f01, obj + 0x48, 0x04000000, 0, 0x80); the word at 0x48 = 0. */
void func_8010CCFC(StgRec *obj) {
    StgPos p;

    PS1_FN(StgFn, D_80114958[obj->f03])(obj);
    if (obj->f03 != 2) {
        func_80051B68((u8 *)obj, 7, 0, 0);
        p = obj->f38;
        p.y -= 0x2D;
        func_800341BC((u8 *)&p, 0x28, 0, 0x8000, obj->f01, (u8 *)obj + 0x48, 0x04000000, 0, 0x80); /* PS1-layout */
        *(u32 *)&obj->f48 = 0;
    }
}

/* fx = func_80031618(); when it is non-null: fx->f00 = 5, f02 = 0x80, f03 = 0x41, f38 = obj->f38 with y - 0x28; then func_80031A4C(obj). */
void func_8010CDCC(StgRec *obj) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = obj->f38;
        p->f38.y = obj->f38.y - 0x28;
        func_80031A4C((u8 *)obj);
    }
}

extern u32 D_80114964[];

/* Runs the state handler of a stage record: calls the function that the table D_80114964 holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_8010CE48(StgRec *obj) {
    PS1_FN(StgFn, D_80114964[obj->f09])(obj);
}

#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
s32 func_8010D608(StgRec *arg0);
void func_8010D2AC(StgRec *arg0);
s32 func_8001A050(s32 arg0, StgPos *arg1);
s32 func_8001A050(s32, StgPos *);
/* When D_800B5334 is obj: f09 = 1, state = 0, return. Otherwise with w = the word at 0x48: when w has mask 0x20000000: if the low byte of func_8010D608(obj) is nonzero then f09 = 2, else func_8010D2AC(obj) and func_8001A050(0x13D, &f38); otherwise, when w is negative: f09 = 0, f08++. */
void func_8010CE84(StgRec *obj) {
    s32 w;

    if (D_800B5334 == PS1_A(obj)) {
        obj->f09 = 1;
        obj->state = 0;
        return;
    }
    w = W48(obj);
    if ((w & 0x20000000) != 0) {
        /* NEEDED (formlint plain variants): cast (u8) removed: 6 differing lines, size 164 -> 160
         * B.
         */
        if ((u8)func_8010D608(obj) != 0) {
            obj->f09 = 2;
            return;
        }
        func_8010D2AC(obj);
        func_8001A050(0x13D, &obj->f38);
        return;
    }
    if (w < 0) {
        obj->f09 = 0;
        obj->f08 = obj->f08 + 1;
    }
}

s32 func_80042238(u8 *);
void func_80042314(u8 *);
/* A state machine: state 0 waits for func_80042238(player) and sets the player's kind to 3, f448 to 0x30;
 * state 1 calls func_8010D608(obj) and, by f0D, func_80063BC8 or func_8005C150 (with func_8001DA8C(f0C +
 * 0x400) for a mask 0x80 or f0E != -1 value); state 2 waits for mask 0x08000000 of D_80098A58 to clear,
 * then calls func_80042314(player), sets the player's f00 mask 0x02 and f09 = state = 0.
 * The same function as st05's func_80128DE8 (identical asm: tools/families.py). */
void func_8010CF28(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    u32 n;
    u32 scaled;

    switch (obj->state) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: word store over f0C/f0D and the next two bytes */
            obj->state = obj->state + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        if (func_8010D608(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                func_80063BC8(PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    func_8005C150(0, 1, scaled / 10, 0);
                    func_8001DA8C((s8)obj->f0C + 0x400);
                } else if ((s8)obj->f0E != -1) {
                    func_8005C150(0, 0, obj->f0E, 0);
                    func_8001DA8C((s8)obj->f0C + 0x400);
                } else {
                    func_8005C150(0, 2, 0, 0);
                }
            }
        } else {
            func_8005C150(0, 2, 0, 0);
        }
        obj->state = obj->state + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80042314((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            obj->f09 = 0;
            obj->state = 0;
        }
        break;
    }
}

extern u16 D_8011497C[];

/* Switch on state. 0: when f0D is not 1: func_8001A050(0x13C, &f38); then, always, f0F = (f0B + 0x10) & 0x3F; state++ and fall through. 1: state++ and fall through.
 * 2: when f0F differs from f0B: the matrix words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixZ((D_8011497C[f0B & 7] as a halfword) >> 2, the matrix at 0x18); RotMatrixY(f0B << 6, the matrix at 0x18); f0B = (f0B + 1) & 0x3F; return. Otherwise when state is 2: state++.
 * 3: when f0D is 1 and f0E is not -1: func_80063BC8(&f38, 2, 0, f0E); then, always, state++. 4: when D_80098A58 has no mask 0x08000000: f09 = 0, state = 0, the word at 0x48 = 0. */
void func_8010D108(StgRec *rec) {
    switch (rec->state) {
    case 0:
        if (rec->f0D != 1) {
            func_8001A050(0x13C, &rec->f38);
        }
        rec->f0F = (rec->f0B + 0x10) & 0x3F;
        rec->state++;
        /* fallthrough */
    case 1:
        rec->state++;
        /* fallthrough */
    case 2:
        if ((s8)rec->f0F != rec->f0B) {
            *(u32 *)((u8 *)rec + 0x18) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x1C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x20) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x24) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x28) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x2C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x30) = 0; /* PS1-layout */
            *(u32 *)((u8 *)rec + 0x34) = 0; /* PS1-layout */
            RotMatrixZ((s32)((u32)D_8011497C[rec->f0B & 7] << 0x10) >> 0x12, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
            RotMatrixY(rec->f0B << 6, (MATRIX *)((u8 *)rec + 0x18)); /* PS1-layout */
            rec->f0B = (rec->f0B + 1) & 0x3F;
            return;
        }
        if (rec->state == 2) {
            rec->state++;
        }
        return;
    case 3:
        if (rec->f0D == 1) {
            s8 a3 = rec->f0E;

            if (a3 != -1) {
                func_80063BC8((s32)PS1_A(&rec->f38), 2, 0, a3);
            }
        }
        rec->state++;
        return;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            rec->f09 = 0;
            rec->state = 0;
            *(u32 *)&rec->f48 = 0;
        }
        break;
    default:
        return;
    }
}

u8 *func_80031734(void);
void func_8002F9C4(u8 *arg0, u8 *arg1);
/* fx = func_80031734(); when it is non-null: fx->f03 = 2, f00 = obj->f00, f02 = obj->f02, f38 = obj->f38 with y - 0x50, f09 = 0, f0B = 0, the word at 0x44 = the address of obj; func_8002F9C4(fx, fx + 3); obj->f03 = 1; func_8002F9C4(obj, obj + 3); the matrix words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixY(f0F << 6, the matrix at 0x18); obj->f09 = 0. */
#ifdef NON_MATCHING
void func_8010D2AC(StgRec *obj) {
    StgRec *child;

    child = (StgRec *)func_80031734();
    if (child != NULL) {
        /* device: carry temp across a store, refused 2026-11-02 */
        u8 f00 = obj->f00;

        child->f03 = 2;
        child->f00 = f00;
        child->f02 = obj->f02;
        child->f38 = obj->f38;
        child->f38.y = (s16)(obj->f38.y - 0x50);
        child->f09 = 0;
        child->f0B = 0;
        *(u32 *)((u8 *)child + 0x44) = PS1_A(obj); /* PS1-layout */
        func_8002F9C4((u8 *)child, (u8 *)child + 3); /* PS1-layout: fields of the enclosing record */
        obj->f03 = 1;
        func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout: fields of the enclosing record */
        *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout: fields of the enclosing record */
        *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout: fields of the enclosing record */
        *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout: fields of the enclosing record */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout: fields of the enclosing record */
        *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout: fields of the enclosing record */
        *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout: fields of the enclosing record */
        *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout: fields of the enclosing record */
        /* PS1-layout: views of the enclosing records at 0x18 / 0xF */
        RotMatrixY(((s32)*(s8 *)((u8 *)obj + 0xF)) * 64, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout: fields of the enclosing record */
        obj->f09 = 0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text_8010C1E8", func_8010D2AC);
#endif

/* The matrix words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixZ((D_8011497C[f0B & 7] as a halfword) >> 2, the matrix at 0x18); RotMatrixY(f0B << 6, the matrix at 0x18). */
void func_8010D384(StgRec *obj) {
    /* the MATRIX at 0x18 is set to identity with word stores, as the original does */
    *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
    RotMatrixZ((s32)((u32)D_8011497C[obj->f0B & 7] << 0x10) >> 0x12, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
    RotMatrixY((u32)obj->f0B << 6, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
}

void func_8010D690(StgRec *arg0);

/* obj = the record at the word 0x44. Switch on f09. 0: the word at 0x4C = 0x200000, f09 = 1, the word at 0x48 = f38.y << 16 and fall through. 1: when the word at obj + 0xC masked with 0xFFFF00 is 0x100100: func_8010D690(obj); then, always, f09++ and fall through.
 * 2: lim = obj->f38.y - 0x50; the word at 0x48 -= the word at 0x4C; f38.y = f4A; the word at 0x4C += 0xFFFC0000. When lim < (s16)f4A: obj->f03 = 0, f08 = 1, f09 = 0, the words at 0x48, 0x4C = 0; func_8002F9C4(obj, obj + 3); the matrix words of obj at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixX(0), RotMatrixY(obj->f0B << 6), RotMatrixZ(0) on the matrix at obj + 0x18; func_80031A4C(record); return.
 * Otherwise the matrix words of record at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; RotMatrixZ(D_8011497C[obj->f0B & 7] as a halfword, the matrix at 0x18); RotMatrixY(f0F << 6, the matrix at 0x18); obj->f0B++. */
void func_8010D410(StgRec *record) {
    u16 y;
    /* NEEDED (formlint plain variants): local lim: s16 -> s32: 17 differing lines, size 504 -> 496
     * B.
     */
    s16 lim;
    StgRec *obj = (StgRec *)PS1_P(StgRec, *(u32 *)((u8 *)record + 0x44)); /* PS1-layout */

    switch (record->f09) {
    case 0:
        *(s32 *)((u8 *)record + 0x4C) /* PS1-layout */ = 0x200000;
        record->f09 = 1;
        *(s32 *)((u8 *)record + 0x48) /* PS1-layout */ = (s32)((u32)(s32)record->f38.y << 0x10);
        /* fallthrough */
    case 1:
        if ((*(u32 *)((u8 *)obj + 0xC) & 0xFFFF00) == 0x100100) { /* PS1-layout */
            func_8010D690(obj);
        }
        record->f09++;
        /* fallthrough */
    case 2:
        lim = (u16)obj->f38.y - 0x50; /* limit read first, as locals y/lim: the plain form schedules the loads differently */
        *(s32 *)((u8 *)record + 0x48) /* PS1-layout */ = *(s32 *)((u8 *)record + 0x48) /* PS1-layout */ - *(s32 *)((u8 *)record + 0x4C) /* PS1-layout */;
        y = record->f4A;
        record->f38.y = y;
        *(s32 *)((u8 *)record + 0x4C) /* PS1-layout */ = *(s32 *)((u8 *)record + 0x4C) /* PS1-layout */ + 0xFFFC0000;
        if (lim < (s16)y) {
            obj->f03 = 0;
            obj->f08 = 1;
            obj->f09 = 0;
            *(s32 *)((u8 *)obj + 0x48) /* PS1-layout */ = 0;
            *(s32 *)((u8 *)obj + 0x4C) /* PS1-layout */ = 0;
            func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            /* the matrix is initialised by word stores (the first word over the halfwords of the matrix row); splitting the first word into the named matrix halfword stores changes code and size */
            *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
            RotMatrixX(0, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
            RotMatrixY((u32)obj->f0B << 6, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
            RotMatrixZ(0, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
            func_80031A4C((u8 *)record);
            return;
        }
        /* the matrix is initialised by word stores (the first word over the halfwords of the matrix row); splitting the first word into the named matrix halfword stores changes code and size */
        *(u32 *)((u8 *)record + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x28) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x2C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x30) = 0; /* PS1-layout */
        *(u32 *)((u8 *)record + 0x34) = 0; /* PS1-layout */
        RotMatrixZ((s16)D_8011497C[obj->f0B & 7], (MATRIX *)((u8 *)record + 0x18)); /* PS1-layout */
        RotMatrixY(((s32)(s8)record->f0F) * 64, (MATRIX *)((u8 *)record + 0x18)); /* PS1-layout */
        obj->f0B++;
        return;
    }
}

s32 Sce_flag_test(u32 arg0);
/* Returns 1 when the word at 0xC masked with 0xFFFF00 is not 0x100100, the word at 0x44 (w) is 0 or Sce_flag_test(w) is nonzero, Sce_flag_test(f0C + 0x400) is 0 and f0E is not -1. Otherwise returns 0. */
s32 func_8010D608(StgRec *obj) {
    u32 scene_flag;

    scene_flag = *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */;
    if ((*(u32 *)((u8 *)obj + 0xC) /* PS1-layout */ & 0xFFFF00) != 0x100100) {
        if (scene_flag == 0 || Sce_flag_test(scene_flag) != 0) {
            if (Sce_flag_test((s8)obj->f0C + 0x400) == 0) {
                if ((s8)obj->f0E != -1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

u8 *func_80031418(void);
/* Three times (i = 0..2): fx = func_80031418(); when non-null: fx->f00 = 1, f02 = 0x10, f04 = 1, pos = obj->f38, f56 = i * 0x600, f1C, f20, f24 = pos.x << 16, pos.y << 16, pos.z << 16. */
void func_8010D690(StgRec *obj) {
    s32 i;
    StgRec *fx;

    i = 0;
    do {
        fx = (StgRec *)func_80031418();
        if (fx != NULL) {
            fx->f00 = 1;
            fx->f02 = 0x10;
            fx->f04 = 1;
            fx->pos = obj->f38;
            fx->f56 = (s16) ((i & 0xFF) * 0x600);
            fx->f1C = (s32)((u32)fx->pos.x << 16);
            fx->f20 = (s32)((u32)fx->pos.y << 16);
            fx->f24 = (s32)((u32)fx->pos.z << 16);
        }
        i += 1;
    } while ((u32) (i & 0xFF) < 3U);
}

extern u32 D_8011498C[];

/* func_80051B68(obj, 7, 0, 0); calls D_8011498C[f08](obj); p = f38 with y - 0x2D; func_800341BC(&p, 0x32, 0, 0x8000, f01, obj + 0x48, 0x04000000, 0, 0x80); the word at 0x48 = 0. */
void func_8010D758(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    StgPos p;

    func_80051B68((u8 *)obj, 7, 0, 0);
    PS1_FN(StgFn, D_8011498C[obj->f08])(obj);
    p = obj->f38;
    p.y -= 0x2D;
    func_800341BC((u8 *)&p, 0x32, 0, 0x8000, obj->f01, (u8 *)obj + 0x48, 0x04000000, 0, 0x80); /* PS1-layout */
    *(u32 *)&obj->f48 = 0;
}

extern u8 D_8011499C[];
/* Starts the object: moves the halfword at 0x3E into the word at 0x44, marks f00 with 6, registers it, sets its matrix at 0x18 to an identity turned by f0F * 0x400 around Y, grey colour, the data at D_8011499C and advances f08.
 * The same function as st04's func_80109BE8 (identical asm: tools/families.py). */
void func_8010D818(StgRec *obj) {
    s32 saved;
    /* unused frame slot shared with the sibling functions func_8010CC4C (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
    s32 pad[4]; /* unused: the original's frame is 16 bytes larger (0x28, not 0x18) */

    obj->f00 |= 6; /* written first: its byte is read before the 0x3E halfword in the original */
    saved = *(s16 *)((u8 *)obj + 0x3E); /* PS1-layout */
    *(s16 *)((u8 *)obj + 0x3E) = 0; /* PS1-layout */
    *(s32 *)((u8 *)obj + 0x44) = saved; /* PS1-layout */
    func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout */
    /* raw word stores for the identity matrix, as in the original (sw of 0x1000 / 0): typed halfword stores would emit sh stores */
    *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
    RotMatrixY((u32)(s32)(s8)obj->f0F << 0xA, (MATRIX *)((u8 *)obj + 0x18) /* PS1-layout */);
    obj->f40 = 0x808080;
    obj->f10 = (s32)PS1_A(D_8011499C);
    *(s32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout */
    *(s32 *)((u8 *)obj + 0x4C) = 0; /* PS1-layout */
    obj->f08++;
}

/* When D_800B5334 is obj: f08++. When the word at 0x48 is negative: f08 = 3. */
void func_8010D8BC(StgRec *obj) {
    if (D_800B5334 == PS1_A(obj)) {
        obj->f08 = obj->f08 + 1;
    }
    if (W48(obj) < 0) {
        obj->f08 = 3;
    }
}

s32 func_8010DB64(StgRec *arg0);
/* Pickup collection step (st05's func_801297BC): step 0 waits for func_80042238 on the player, then puts the player in kind 3 (f448
 * 0x30, the word at 0xC cleared); step 1 opens the item message (func_8005C150: a money amount when f0D has bit 7, else the item
 * byte f0E, else mode 2) and sets flag 0x400 + f0C, or posts f0E through func_80063BC8 when f0D is 0; step 2 waits for bit 27 of
 * D_80098A58 to clear, releases the player (func_80042314, f184 cleared, flag 2) and restarts the record at state 1.
 * The same function as st04's func_80109CCC (identical asm: tools/families.py). */
void func_8010D8FC(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s8 v; /* signed byte as the original loads it; an s32 changes 25 lines (4 bytes shorter) */
    s32 n;
    s32 scaled;

    switch (obj->f09) {
    case 0:
        if (func_80042238((u8 *)pl) != 0) {
            pl->kind = 3;
            pl->f09 = 0;
            pl->f448 = 0x30;
            *(u32 *)((u8 *)pl + 0xC) = 0; /* PS1-layout: word store over f0C/f0D and the next two bytes */
            obj->f09 = obj->f09 + 1;
        }
        break;
    case 1:
        /* the & 0xFF on the returned byte is kept: without it 11 lines change (4 bytes shorter) */
        if (func_8010DB64(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                func_80063BC8((s32)PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    func_8005C150(1, 1, scaled / 10, 0);
                    func_8001DA8C(obj->f0C + 0x400);
                } else if ((s8)obj->f0E != -1) {
                    func_8005C150(1, 0, obj->f0E, 0);
                    func_8001DA8C(obj->f0C + 0x400);
                } else {
                    func_8005C150(1, 2, 0, 0);
                }
            }
        } else {
            func_8005C150(1, 2, 0, 0);
        }
        obj->f09 = obj->f09 + 1;
        break;
    case 2:
        if (!(D_80098A58 & 0x08000000)) {
            func_80042314((u8 *)pl);
            pl->f184 = 0;
            pl->f00 |= 2;
            obj->f08 = 1;
            obj->f09 = 0;
        }
        break;
    }
}

/* fx = func_80031618(); when it is non-null: fx->f00 = 5, f02 = 0x80, f03 = 0x41, f38 = obj->f38 with y - 0x28; then func_80031A4C(obj). */
void func_8010DAE8(StgRec *obj) {
    StgRec *p = (StgRec *)func_80031618();

    if (p != 0) {
        p->f00 = 5;
        p->f02 = 0x80;
        p->f03 = 0x41;
        p->f38 = obj->f38;
        p->f38.y = obj->f38.y - 0x28;
        func_80031A4C((u8 *)obj);
    }
}

/* Can obj act: its flag word f44 (if set) tests true, its scene flag 0x400 + f0C is clear and f0E is not -1.
 * The same function as st04's func_80109F34 (identical asm: tools/families.py). */
s32 func_8010DB64(StgRec *obj) {
    u32 flag;

    flag = *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */;
    if (flag == 0 || Sce_flag_test(flag) != 0) {
        if (Sce_flag_test(obj->f0C + 0x400) == 0) {
            if ((s8)obj->f0E != -1) {
                return 1;
            }
        }
    }
    return 0;
}

extern u32 D_801149A8[];

/* Calls D_801149A8[f08](rec), then the word at 0x48 = 0. */
void func_8010DBD0(ObjHdr *h) {
    StgRec *rec = (StgRec *)h;

    PS1_FN(StgFn, D_801149A8[rec->f08])(rec);
    *(u32 *)&rec->f48 = 0;
}

extern u8 D_801149B4[];

/* A row of the table at D_80114A20 (8 bytes, ended by a negative stage byte; PS1-layout). */
typedef struct {
    s8 stage;   /* 0x00 */
    u8 f1;      /* 0x01 */
    u8 f2;      /* 0x02 */
    u8 f3;      /* 0x03 */
    s16 f4;     /* 0x04 */
    s16 f6;     /* 0x06 */
} StgFxRow;
PS1_LAYOUT(StgFxRow, 8);
extern StgFxRow D_80114A20[];
extern u8 D_80114A40[][4];

/* Init: f00 |= 2. When f03 is 0: f00 |= 6; func_8002F9C4(o, o + 3); the matrix words at 0x18..0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0; ScaleMatrix(the matrix at 0x18, (0x300, 0x300, 0x300)); RotMatrixX(0x400, the matrix at 0x18); f40 = 0x808080.
 * Otherwise: idx = the first entry of D_80114A20 whose stage byte equals the low byte of Game_stage; when an entry with a negative stage comes first, func_80031A4C(o) and return. Then f00 |= 0x28; bytes 0x22, 0x23 and halfwords 0x24, 0x26 = D_80114A40[f03][0..3]; the word at 0x18 = 0x808080; halfwords 0x1C, 0x1E, 0x20 = f38.x, y, z; the word at 0x14 = a combination of the fields f1, f2, f3 (and for f03 other than 3, also f4 / 16 and f6) of that D_80114A20 entry (for f03 = 3 it ORs 0x3EC00000 and subtracts the halfword at 0x24 from the halfword at 0x1E).
 * In both cases (unless the early return above was taken): f10 = the address of D_801149B4; the words at 0x48, 0x4C = 0; f08++. */
void func_8010DC1C(StgRec *obj) {
    VECTOR sc;
    u32 flags;
    u8 idx; /* narrow search index: a word-sized idx changes 46 lines and the size; asm: `andi v0,a3,0xff` narrows the counter (a3) that an addiu steps */

    flags = obj->f00;
    obj->f00 = flags | 2;
    if (obj->f03 == 0) {
        obj->f00 = flags | 6;
        func_8002F9C4((u8 *)obj, (u8 *)obj + 3); /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        /* the matrix is initialised by word stores (the first word over the halfwords of the matrix row); splitting the first word into the named matrix halfword stores changes code and size */
        *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout: fields of the enclosing record */ /* PS1-layout */
        /* the scale is stored z, y, x: the order x, y, z changes two lines */
        sc.vz = 0x300;
        sc.vy = 0x300;
        sc.vx = 0x300;
        ScaleMatrix((MATRIX *)((u8 *)obj + 0x18), &sc); /* PS1-layout */
        RotMatrixX(0x400, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        obj->f40 = 0x808080;
    } else {
        idx = 0;
        while (D_80114A20[idx].stage != *(s8 *)&Game_stage) { /* PS1-layout: the low byte of the halfword */
            if (D_80114A20[idx].stage < 0) {
                func_80031A4C((u8 *)obj);
                return;
            }
            idx++;
        }
        obj->f00 |= 0x28;
        *(u8 *)((u8 *)obj + 0x22) = D_80114A40[obj->f03][0]; /* PS1-layout */
        *(u8 *)((u8 *)obj + 0x23) = D_80114A40[obj->f03][1]; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x24) = D_80114A40[obj->f03][2]; /* PS1-layout */
        *(u16 *)((u8 *)obj + 0x26) = D_80114A40[obj->f03][3]; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x18) = 0x808080; /* PS1-layout; the store order of 0x18/0x1C/0x1E/0x20 is the one that matches */
        *(s16 *)((u8 *)obj + 0x1C) = obj->f38.x; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x1E) = obj->f38.y; /* PS1-layout */
        *(s16 *)((u8 *)obj + 0x20) = obj->f38.z; /* PS1-layout */
        if (obj->f03 != 3) {
            *(u32 *)((u8 *)obj + 0x14) = /* PS1-layout */
                ((((u32)(s32)D_80114A20[idx].f6 << 6) | (u32)(D_80114A20[idx].f4 / 16)) << 0x10) |
                (((u32)D_80114A20[idx].f1 << 7) | ((u32)D_80114A20[idx].f2 << 5) | D_80114A20[idx].f3);
        } else {
            *(u32 *)((u8 *)obj + 0x14) = /* PS1-layout */
                ((u32)D_80114A20[idx].f1 << 7) | ((u32)D_80114A20[idx].f2 << 5) | D_80114A20[idx].f3 | 0x3EC00000;
            *(u16 *)((u8 *)obj + 0x1E) = *(u16 *)((u8 *)obj + 0x1E) - *(u16 *)((u8 *)obj + 0x24); /* PS1-layout */
        }
    }
    obj->f10 = (s32)PS1_A(D_801149B4);
    *(s32 *)((u8 *)obj + 0x48) /* PS1-layout */ = 0;
    *(s32 *)((u8 *)obj + 0x4C) /* PS1-layout */ = 0;
    obj->f08++;
}

void func_8010E248(StgFx *fx);
/* When D_800B5334 is obj: f08++. When f3 is 0: sp = f38; otherwise sp = (f1C, f1E, f20, 0) (halfwords) and, when f3 is not 3, func_8010E248(obj). Then func_800341BC(&sp, 0x28, 0, 0x8000, byte 1, obj + 0x48, 0x04000000, 0, 0x80). */
void func_8010DECC(StgRec *h) {
    StgFx *obj = (StgFx *)h;
    StgPos sp;

    if (D_800B5334 == PS1_A(obj)) {
        obj->f08++;
    }
    /* NEEDED (formlint plain variants): reread obj->f3 x2 cached in a new local of the field's own
     * type: 4 differing lines, size 236 -> 232 B.
     */
    if (obj->f3 == 0) {
        sp = obj->f38;
    } else {
        sp.x = obj->f1C;
        sp.y = obj->f1E;
        sp.z = obj->f20;
        sp.w = 0;
        if (obj->f3 != 3) {
            func_8010E248(obj);
        }
    }
    func_800341BC((u8 *)&sp, 0x28, 0, 0x8000, obj->pad1, (u8 *)(StgRec *)obj + 0x48 /* PS1-layout */, 0x04000000, 0, 0x80);
}
