/* DATA-OK: code, not data. The hex literals are record field offsets, masks, limits and flag values; the unit passed the hygiene check's 1024-literal limit
 * as more of its functions became C (the swarm run and lane 3 together). */
#include "common.h"
#include "actoranim.h"
#include "memmap.h"
#include "mojislot.h"
#include "objhdr.h"
#include "ovl/st05obj.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "plwork.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "playerpos.h"
#include "bearing.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "scene.h"
#include "actorhelpers.h"
#include "nearobj.h"
extern u16 Game_stage;
void func_80052528(s32 arg0);
void func_80105C18(s32);
s32 func_8003648C(void *, u8 *);
void func_8001EC0C(void);
void func_8001F070(void);
void func_801168C0(StgRec *);
void func_801267B0(StgRec *, s32);
s16 func_8010FD18(StgRec *, s32);
void Moji_work_stop_all(void);
extern s8 D_800C1B10[];
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
void func_80031824(u8 *arg0);
extern u32 D_8012D9C4[], D_8012DB04[], D_8012DB2C[], D_8012DBEC[], D_8012DC1C[], D_8012DC30[];
void func_8010088C(void);
extern u32 D_8012DCFC[], D_8012DFB8[], D_8012E1F4[], D_8012E438[];
extern u32 D_8012E208[], D_8012E2D0[]; /* 40-byte and 8-byte records, passed on by address */
extern s16 D_8012E44C[];
extern s8 D_800C1B61[], D_800C356D[];
extern s8 D_800B5320[], D_800B5321[], D_800B55FE[];
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void func_8005DC10(s32);
void func_80106B28(void);
s32 Map_cell_tile(s16 *);
void Stg_entry_setup(void);
void func_80100B5C(TitleCtl *arg0);
s32 func_8001A050(s32 arg0, StgPos *arg1);
extern u32 D_80137DA0;
void func_80100D90(TitleCtl *h);
void func_8003187C(u8 *rec);
void func_801011A0(TitleCtl *h);
void func_80101220(TitleCtl *arg0);
void func_80101228(TitleCtl *h);
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
extern s8 D_8012E45C;
extern s8 D_8012E45D;
void func_8010127C(TitleCtl *h);
void func_801013E0(StgHdlRec *arg0);
void func_801016E8(TitleCtl *arg0);
u8 *func_80031418(void);
u8 *func_80031498(void);
void func_80030150(s32 *, s16 *);
void func_801016F0(void);
extern u8 D_800A395A;
extern u8 D_800A395B;
extern s32 D_8012E874[0x1D];
extern s32 D_8012EE28[4];
extern s8 D_80137DF8;
extern s8 D_80137DBC;
extern u32 D_800BC7F0;
void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *arg0);
void func_801019DC(StgRec *arg0);
void func_80101BE4(StgHdlRec *arg0);
void Cd_enqueue_6(s32 arg0);
void Pool_free_below_entry_area(u8 *);
extern s16 D_800B51B8;
void func_80101ED0(TitleCtl *h);
typedef struct {
    u8 pad0[0xA];
    s16 fA;         /* 0x0A */
} StgHalfA;
STATIC_ASSERT(sizeof(StgHalfA) == 0xC, stghalfa_size);
void func_801028D0(s32);
void func_80101FC0(TitleCtl *h);
extern s8 D_80137DC4;
extern s8 D_80137DC5;
extern s8 D_80137DC6;
extern s8 D_80137DD4;
extern s8 D_80137DD5;
extern s8 D_80137DD6;
void func_80102008(TitleCtl *h);
void func_801028D0(s32 arg0);
void func_801020B4(TitleCtl *h);
void func_80102130(TitleCtl *h);
void func_80102150(TitleCtl *h);
void func_8010216C(TitleCtl *h);
void func_80102188(TitleCtl *h);
extern s16 D_800B55F0;
extern s16 D_800B55F4;
extern u8 D_800B55F8;
extern s8 D_800B5318;
extern s8 D_800B5319;
void func_801021F4(TitleCtl *arg0);
void func_80102374(TitleCtl *h);
extern s8 D_800B5224[];
extern s16 D_80137DA8;
void func_801023AC(TitleCtl *h);
void func_8010249C(TitleCtl *h);
void func_80102854(TitleCtl *h);
void func_801028B8(TitleCtl *arg0);
extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;
void func_800176DC(void *src, void *dst, s32 blocks);
extern u32 D_80098934[];
extern u8 D_80137DC0[];
extern u8 D_80137DE0[];
void func_80102944(void);
extern u32 D_8012EF08[];
void func_80102A6C(StgRec *arg0);
void func_80103558(TitleCtl *arg0);
void func_80103768(s32);
void func_801037CC(u8 *);
void func_80103560(TitleCtl *h);
void func_80103744(StgRec *rec);
void func_80103610(TitleCtl *h);
void func_80031988(u8 *arg0);
extern u8 D_800A3B40[];
extern u8 D_8012EF28[0x14];
void func_80103660(TitleCtl *arg0);
extern u8 D_8012EF3C[];
void func_801036C8(TitleCtl *h);
void func_80103734(TitleCtl *arg0);
void func_8010373C(TitleCtl *arg0);
typedef struct {
    u16 cur;        /* 0x00 */
    u16 prev;       /* 0x02, also the global D_80137E02 */
    s16 idx;        /* 0x04, also the global D_80137E04 */
    u16 f06;        /* 0x06 */
    u16 f08;        /* 0x08 */
    s16 idx2;       /* 0x0A */
    u32 tab;        /* 0x0C PS1 address of a s16 table, also the global D_80137E0C */
    u32 tab2;       /* 0x10 PS1 address of a u16 table */
} StgCursor;
PS1_LAYOUT(StgCursor, 0x14);
extern StgCursor D_80137E00;
extern u16 D_80137E02;
extern s16 D_80137E04;
extern u32 D_80137E0C;
void func_801037CC(u8 *arg0);
typedef struct {
    u8 flags;
    u8 pad1[3];
    u32 fn;
    u8 pad8[4];
} ObjSlot;
PS1_LAYOUT(ObjSlot, 12);
typedef void SlotFn(ObjSlot *);
extern ObjSlot D_80137E18[8];
extern u32 D_8012F458[];
void func_8001DCD0(u32 n);
/* The title screen's per-frame step: the handler of the controller's state D_8012F458[c->state], then the code of every live slot of D_80137E18 (called with the
 * slot), then func_8001DCD0 on the four flags 0x619..0x61C. */
void func_80103A58(TitleCtl *c);
extern u8 D_800A395C;
extern s8 D_800C1B11;
extern u32 D_80130224[], D_801302AC[];
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void func_8001F1DC(void);
void func_8001A008(u16, s32, s32);
void func_8001F158(void);
s32 func_8001DE84(void);
void func_80063BA8(void);
void Cd_enqueue_2(s32, s32, s32);
void func_8001B314(void);
void func_80105D08(void);
void func_8010602C(s32, s32);
void func_80106074(s32);
void func_80106098(void);
void func_80103B10(TitleCtl *c);
void func_80105220(TitleCtl *c);
void func_80105BF0(TitleCtl *arg0);
s32 func_8002FE74(u32 arg0);
extern u32 D_8012F454;
extern u32 D_80138038[];
extern u32 D_80130638[];
void func_8010602C(s32 arg0, s32 arg1);
void func_80106074(s32 arg0);
extern u8 D_800C356E;
extern u8 D_800C356F;
extern s16 D_80098A72;
extern u32 D_80098A58;
extern u8 D_800BC730[]; /* the camera object (PS1-layout) */
extern s8 D_80137E78;
void func_80039820(void);

/* A cut-scene controller (state byte h->f04): state 0 sets scene flag 0x7E0; state 1 waits for func_80042238 on the player, then gives it
 * kind 3, saves the position (0x400, -1, 0x1D1F) with a zero rotation, sets bit 0x10 of fBD and puts the camera object 0x3840 behind the
 * player's heading; state 2 waits for the fade (D_80098A72); states 3 and 4 start messages 0x2F and 0x31 (4 once the pad word's bit
 * 0x08000000 is clear); state 5 releases the player (func_80042314) and picks D_80137E78 at random below 24; state 6 keeps the camera
 * behind the player (it stays there); state 7 starts message 0x35; state 8 fills the camera request (D_800C3560..D_800C3571, mode 1);
 * state 9 waits for request mode 2, moves it to 3, clears flags 0x7E0 and 0x208, releases the player and ends the controller. */
void func_801060D4(StgRec *h) {
    u8 *cam = D_800BC730; /* PS1-layout */
    u16 ang; /* stays u16: widening it to s32 or u32 changes 61 lines and grows the function from 1088 to 1096 bytes (formlint) */
    s32 c;
    s8 *mode;

    switch (h->f04) {
    case 0:
        func_8001DA8C(0x7E0);
        h->f04++;
        break;
    case 1:
        if (func_80042238(D_800B51B0) != 0) {
            ((PL_WORK *)D_800B51B0)->kind = 3;
            ((PL_WORK *)D_800B51B0)->f09 = 1;
            ((PL_WORK *)D_800B51B0)->savedPos.x = 0x400;
            ((PL_WORK *)D_800B51B0)->savedPos.y = -1;
            ((PL_WORK *)D_800B51B0)->savedPos.z = 0x1D1F;
            ((PL_WORK *)D_800B51B0)->savedFix.x = 0x04000000;
            ((PL_WORK *)D_800B51B0)->savedFix.y = -0x10000;
            ((PL_WORK *)D_800B51B0)->savedFix.z = 0x1D1F0000;
            ((PL_WORK *)D_800B51B0)->savedRot.x = 0;
            ((PL_WORK *)D_800B51B0)->savedRot.y = 0;
            ((PL_WORK *)D_800B51B0)->savedRot.z = 0;
            ((PL_WORK *)D_800B51B0)->f448 = 0;
            ((PL_WORK *)D_800B51B0)->fBD |= 0x10;
            func_8001E6C0(0, 0, 0);
            /* the camera yaw is stored before the angle is taken: the other way round one load serves both (7 differing lines) */
            *(s32 *)(cam + 0x40) = (u32)(((PL_WORK *)D_800B51B0)->rot.y + 0x800) << 16; /* PS1-layout */
            ang = (((PL_WORK *)D_800B51B0)->rot.y + 0x800) & 0xFFF;
            *(s32 *)(cam + 0x10) = ((PL_WORK *)D_800B51B0)->savedFix.x - rsin(ang) * 0x3840; /* PS1-layout */
            c = rcos(ang);
            *(s32 *)(cam + 0x44) = 0x800000; /* PS1-layout */
            *(s32 *)(cam + 0x48) = 0x2000000; /* PS1-layout */
            *(s32 *)(cam + 0x18) = ((PL_WORK *)D_800B51B0)->savedFix.z - c * 0x3840; /* PS1-layout */
            *(s32 *)(cam + 0x14) = ((PL_WORK *)D_800B51B0)->savedFix.y - 0x2BC0000; /* PS1-layout */
            h->f04++;
        }
        break;
    case 2:
        if (D_80098A72 == 0) {
            h->f04++;
        }
        break;
    case 3:
        func_80053A08(0, 0x2F);
        h->f04++;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            func_80053A08(0, 0x31);
            h->f04++;
        }
        break;
    case 5:
        if (!(D_80098A58 & 0x08000000)) {
            func_80042314(D_800B51B0);
            D_80137E78 = rand() % 24;
            h->f04++;
        }
        break;
    case 6:
        /* The heading is read as halfword 0x2B of the record (rot.y, PS1-layout), twice: through ->rot.y cse merges the two reads into one lh (3 differing lines);
         * the yaw is stored before the angle is taken, as in state 1 (the other way round: 6 differing lines) */
        *(s32 *)(cam + 0x40) = (u32)(((s16 *)(PL_WORK *)D_800B51B0)[0x2B] + 0x800) << 16; /* PS1-layout */
        ang = (((s16 *)(PL_WORK *)D_800B51B0)[0x2B] + 0x800) & 0xFFF; /* PS1-layout */
        *(s32 *)(cam + 0x10) = ((PL_WORK *)D_800B51B0)->fix.x - rsin(ang) * 0x3840; /* PS1-layout */
        *(s32 *)(cam + 0x18) = ((PL_WORK *)D_800B51B0)->fix.z - rcos(ang) * 0x3840; /* PS1-layout */
        *(s32 *)(cam + 0x14) = ((PL_WORK *)D_800B51B0)->fix.y - 0x2BC0000; /* PS1-layout */
        break;
    case 7:
        if (func_80042238(D_800B51B0) != 0) {
            func_80053A08(0, 0x35);
            h->f04++;
        }
        break;
    case 8:
        if (!(D_80098A58 & 0x08000000)) {
            D_800C356C = 1;
            D_800C356E = 8;
            D_800C356F = 2; /* stored after 356E, as the request filler of st1b does; written after 356A (the asm's store order) the constant 2 is loaded later (3 differing lines) */
            D_800C3560 = -0x21;
            D_800C3562 = -0x41;
            D_800C3564 = 0x20F;
            D_800C356A = 0x800;
            D_800C356D[0] = 0;
            D_800C3571 = 0xA;
            D_800C3570 = 2;
            h->f04++;
        }
        break;
    case 9:
        mode = &D_800C356C; /* the request mode through a pointer: read and written as D_800C356C it is addressed absolutely twice (6 differing lines) */
        if (*mode == 2) {
            (*mode)++;
            func_8001DCD0(0x7E0);
            func_8001DCD0(0x208);
            func_80042314(D_800B51B0);
            D_800A395C = 1;
            func_80039820();
            h->f00 = 0;
        }
        break;
    }
}

/* Empty stage handler; returns without reading or changing state. */
void func_80106514(void) {}

/* Empty stage handler; returns without reading or changing state. */
void func_8010651C(void) {}

/* When f08 != 0xFF: calls the code address in word 1 of the table at fA4, with the record. */
void func_80106524(StgHdlRec *handler) {
    if (handler->f08 != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, handler->fA4)[1])((TitleCtl *)handler);
    }
}

void func_80017C30(u32);

/* Title state handler: starts stage program 10 (func_80017C30), waits for the fade (D_80098A72), then fills the
 * intro camera request (position (-64, -1, 208), yaw 1024, mode 2) and clears h->f00 to stop the controller.
 * The fill is independent stores only, so their order is not a device (user ruling Q3, 2026-11-01). */
void Title_intro_camera_request(TitleCtl *h) {
    switch (h->state) {
    case 0:
        func_80017C30(0xA);
        h->state = h->state + 1;
        break;
    case 1:
        if (D_80098A72 == 0) {
            h->state = h->state + 1;
        }
        break;
    case 2:
        D_800C356C = 2; /* the mode first, as the other request fillers write it */
        D_800C356E = 0xF;
        D_800C356F = 1;
        D_800C3560 = -0x40;
        D_800C3562 = -1;
        D_800C3564 = 0xD0;
        D_800C356A = 0x400;
        D_800C356D[0] = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 2;
        h->f00 = 0;
        break;
    }
}

void func_8001F158(void);

/* When f10 == 0: func_80053A08(0, 0x78). When mask 0x08000000 of D_80098A58 is clear: func_80017C30(9), state = 0, func_8001F158(). */
void func_80106670(TitleCtl *h) {
    if (((StgRec *)h)->f10 == 0) {
        func_80053A08(0, 0x78);
    }
    if (!(D_80098A58 & 0x08000000)) {
        func_80017C30(9);
        ((StgRec *)h)->state = 0;
        func_8001F158();
    }
}

extern u8 D_80130774[0x14];
extern s32 D_80130788[0x1D];

/* Title screen: once the fade (D_80098A72) is over, load the sprite set, aim the camera at (-0x100, -1, 0xB00) with a
 * 0x200 yaw, flag byte 7 of the controller, start stage program 1 of D_80130788 and advance the stage. */
void func_801066D4(TitleCtl *h) {
    if (D_80098A72 == 0) {
        func_8001EAE8(D_80130774);
        ((PL_WORK *)D_800B51B0)->savedPos.x = -0x100;
        ((PL_WORK *)D_800B51B0)->savedPos.y = -1;
        ((PL_WORK *)D_800B51B0)->savedPos.z = 0xB00;
        ((PL_WORK *)D_800B51B0)->savedFix.x = -0x1000000;
        ((PL_WORK *)D_800B51B0)->savedFix.y = -0x10000;
        ((PL_WORK *)D_800B51B0)->savedFix.z = 0x0B000000;
        ((PL_WORK *)D_800B51B0)->savedRot.y = 0x200;
        ((StgRec *)h)->f07 = 1;
        func_8001E6C0(0, 0, 0);
        D_800BC7F0 = PS1_A(D_80130788);
        func_80017C30(1);
        func_8001F158();
    }
}


/* When D_80098A72 == 0: state = 1, func_8001F158(). */
void func_801067A0(TitleCtl *h) {
    if (D_80098A72 == 0) {
        ((StgRec *)h)->state = 1;
        func_8001F158();
    }
}

/* When f10 == 1: func_80053A08(0, 0x79) and the record at f24 gets f0E = 8, f0D = 1. When f10 == 0x3D: func_8001F158(). */
void func_801067D0(TitleCtl *h) {
    if (((StgRec *)h)->f10 == 1) {
        func_80053A08(0, 0x79);
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0E = 8;
        PS1_P(StgRec, ((StgRec *)h)->f24)->f0D = 1;
    }
    if (((StgRec *)h)->f10 == 0x3D) {
        func_8001F158();
    }
}


void func_80017C30(u32);
void func_8001F158(void);
extern u32 D_80098A58;

/* When mask 0x08000000 of D_80098A58 is clear and f10 >= 0xB6: func_80017C30(9), state = 0, func_8001F158(). */
void func_80106840(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (!(D_80098A58 & 0x08000000) && (obj->f10 >= 0xB6)) {
        func_80017C30(9);
        obj->state = 0;
        func_8001F158();
    }
}

/* Empty stage handler; returns without reading or changing state. */
void func_8010689C(void) {}

void func_8002EE90(s32 a, s32 b);
extern s32 D_801307FC;

/* Sets the table pointer at fA4 to D_801307FC, clears bytes 0x7, 0xA and 0xB and the word at +0xC, then func_8002EE90(0x56, 5) and func_8001DCD0(0x246). */
void func_801068A4(StgRec *obj) {
    /* PS1-layout: record views use the explicit byte offsets below. */
    *(u32 *)((u8 *)obj + 0xA4) = PS1_A(&D_801307FC);
    /* PS1-layout: record views use the explicit byte offsets below. */
    ((u8 *)obj)[0xB] = 0;
    /* PS1-layout: record views use the explicit byte offsets below. */
    ((u8 *)obj)[0xA] = 0;
    /* PS1-layout: record views use the explicit byte offsets below. */
    *(u32 *)((u8 *)obj + 0xC) = 0;
    /* PS1-layout: record views use the explicit byte offsets below. */
    ((u8 *)obj)[0x7] = 0;
    /* PS1-layout: record views use the explicit byte offsets below. */
    ((u8 *)obj)[0xA] = 0;
    func_8002EE90(0x56, 5);
    func_8001DCD0(0x246U);
}

/* As func_80106524: when f08 != 0xFF, calls the code address in word 1 of the table at fA4. */
void func_801068F4(StgHdlRec *handler) {
    if (handler->f08 != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, handler->fA4)[1])((TitleCtl *)handler);
    }
}

void func_80053AA4(s32);
extern u8 D_800B51B9;
void func_8001E3F0(s32);

/* Switch on f04; cases 0 to 4 advance it (3 only in its first two branches), case 5 ends the record with f00 = 0. 0: func_801068A4(rec). 1: when func_80042238(player) != 0: the player's kind (0x08) = 3, f09 = 0, f448 = 0x30, func_80017C30(1). 2: waits for D_80098A72 == 0.
 * 3: f08 == 0xFF advances; when func_8001DE84() != 0, state == 1 and D_80098A72 == 0: func_80053AA4(0), func_80017C30(9), advance; else func_801068F4(rec), func_8001EC0C() when f07 != 0, func_8001F070(). 4: when
 * D_80098A72 == 0: func_80017C30(1), D_800A395C = 1, func_80039820(), func_80031824 on the record at f24, func_8002EE90(0x56, 0xA), func_8001E3F0(0xF), func_80039820(). 5: when D_80098A72 == 0:
 * func_80042314(player) and f00 = 0. */
void func_80106934(StgRec *h) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0; /* a local only so the address is formed once at entry (s1), as the original; case 5 reads D_800B51B0 again */
    switch (h->f04) {
    case 0:
        func_801068A4(h);
        h->f04++;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            /* kind (0x08) and f09 are stored through their absolute alias symbols, as the original does; pl->kind / pl->f09 would use s1 (8 differing lines) */
            *(u8 *)&D_800B51B8 = 3;
            D_800B51B9 = 0;
            pl->f448 = 0x30;
            h->f04++;
            func_80017C30(1);
        }
        break;
    case 2:
        if (D_80098A72 == 0) {
            h->f04++;
        }
        break;
    case 3:
        if (h->f08 == 0xFF) {
            h->f04++;
            break;
        }
        if (func_8001DE84() != 0 && h->state == 1 && D_80098A72 == 0) {
            func_80053AA4(0);
            func_80017C30(9);
            h->f04++;
            break;
        }
        func_801068F4((StgHdlRec *)h);
        if (h->f07 != 0) {
            func_8001EC0C();
        }
        func_8001F070();
        break;
    case 4:
        if (D_80098A72 == 0) {
            func_80017C30(1);
            D_800A395C = 1;
            func_80039820();
            h->f04++;
            func_80031824((u8 *)PS1_P(u8, h->f24));
            func_8002EE90(0x56, 0xA);
            func_8001E3F0(0xF);
            func_80039820();
        }
        break;
    case 5:
        if (D_80098A72 == 0) {
            func_80042314(D_800B51B0);
            h->f00 = 0;
        }
        break;
    }
}

extern s32 D_801309B4;
extern StgEnt8 D_801309BC[];
extern s32 D_800989FC;
extern s8 D_800C1B62[];
void func_80107DB4(void);

/* func_8001E4C4(D_801309B4, D_801309BC[D_800C1B62[0]]); when D_800C1B62[0] == 0, it is called again with entry 13 when Sce_flag_test(1) is set, else with entry 12 when Sce_flag_test(2) is set. When D_800C1B62[0] is 9 or 10 and
 * D_800C1B61[0] == 0: func_80107DB4(). Then D_800989FC = 0. */
void func_80106B28(void) {
    func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_801309BC[D_800C1B62[0]]);
    if (D_800C1B62[0] == 0) {
        if (Sce_flag_test(1) != 0) {
            func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_801309BC[13]);
        } else if (Sce_flag_test(2) != 0) {
            func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_801309BC[12]);
        }
    }
    if ((u32)((u8)D_800C1B62[0] - 9) < 2 && D_800C1B61[0] == 0) {
        func_80107DB4();
    }
    D_800989FC = 0;
}

extern u32 D_80130970[], D_80130930[];
extern TitleCtl D_800989F8;

/* The handlers of D_80130970 return a flag (1 = moved on, 0 = reset) that the dispatcher drops, so the table is called through a value-returning type. */
typedef s32 TitleFnR(TitleCtl *);

/* Run the handler the current entry D_800C1B61 selects on the title controller: from the stage's own table while the scene
 * flag 0x1FF is clear (a stage byte of 0xB sets the flag instead), then from the table the stage byte D_800C1B62 selects
 * once the flag is set. */
void func_80106C08(void) {
    if (Sce_flag_test(0x1FF) == 0) {
        if (D_800C1B62[0] != 0xB) {
            PS1_FN(TitleFnR, D_80130970[D_800C1B61[0]])(&D_800989F8);
        } else {
            func_8001DA8C(0x1FF);
        }
    }
    if (Sce_flag_test(0x1FF) != 0) {
        PS1_FN(TitleFn, PS1_P(u32, D_80130930[D_800C1B62[0]])[D_800C1B61[0]])(&D_800989F8);
    }
}

extern u8 D_80130A24[];
s32 func_80107D68(void);

/* Only states 1 and 0 act (any other state returns): in state 1, when Sce_flag_test(0x641) or Sce_flag_test(0x642): func_8001DDE4(5), func_8001DA8C(1), func_8001E4C4(D_801309B4, D_80130A24), state = 0xFF, func_80105E2C(1) and (2). In state 0,
 * unless func_80107D68() & 0xFF: Sce_flag_test(0x208) -> func_8001DDE4(0x50); else Sce_flag_test(2) -> func_80105C18(2), then with Sce_flag_test(1) func_80105E2C(1) and (2), without it func_801016F0() and
 * state = 1 (return); else with Sce_flag_test(5) clear: func_8001DDE4(0xC), SCENE_STATE_BYTE = 0, state = 0xFF; else func_80105C18(1). Then state = 0xFF. */
void func_80106CCC(TitleCtl *h) {
    s32 st = h->state;
    if (st != 1) {
        /* the original's compare chain (== 1, < 2, == 0) of a two-case dispatch without a jump table; an s32 copy keeps the signed slti */
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        if (!(func_80107D68() & 0xFF)) { /* the mask is kept: removing it changes 7 lines and shrinks the function from 364 to 360 bytes */
            if (Sce_flag_test(0x208) != 0) {
                func_8001DDE4(0x50);
            } else if (Sce_flag_test(2) != 0) {
                func_80105C18(2);
                if (Sce_flag_test(1) != 0) {
                    func_80105E2C(1);
                    func_80105E2C(2);
                } else {
                    func_801016F0();
                    h->state = 1;
                    return;
                }
            } else if (Sce_flag_test(5) == 0) {
                goto no_button; /* the original lays the no-button arm out after the shared state = 0xFF tail; the if/else form puts it first */
            } else {
                func_80105C18(1);
            }
        }
        h->state = 0xFF;
        return;
    no_button:
        func_8001DDE4(0xC);
        SCENE_STATE_BYTE = 0;
        h->state = 0xFF;
        return;
    }
    if ((Sce_flag_test(0x641) != 0) || (Sce_flag_test(0x642) != 0)) {
        func_8001DDE4(5);
        func_8001DA8C(1);
        func_8001E4C4((u8 *)&D_801309B4, D_80130A24);
        h->state = 0xFF;
        func_80105E2C(1);
        func_80105E2C(2);
    }
}

extern s32 D_80130A2C, D_80130A34;
extern s16 D_80130A3C[];
void func_80107CEC(void);
u8 *func_80031418(void);

/* A title controller handler, a state machine on c->state: 0 starts the scene (flag 0x59 set: straight to 5, flag 9 set: to 3), 1 and 2 wait for the
 * flags 0x611 and 0x620, 3 applies a flag row, 4 waits for 0x660, 5 ends it (state 0xFF). The original has no jump table (cc1 makes
 * one for a six-way switch), only the balanced compare tree 3, 1, <2, 0, 5, <5, so the dispatch is written out with gotos. */
void func_80106E38(TitleCtl *c) {
    s32 st = c->state;
    if (st == 3) {
        goto s3;
    }
    if (st < 4) {
        if (st == 1) {
            goto s1;
        }
        if (st < 2) {
            if (st == 0) {
                goto s0;
            }
            return;
        }
        goto s2;
    }
    if (st == 5) {
        goto s5;
    }
    if (st < 5) {
        goto s4;
    }
    return;
s0:
    func_8003AC9C(Map_cell_tile(D_80130A3C), 0xB0E00);
    if (Sce_flag_test(0x59) != 0) {
        c->state = 5;
    } else if (Sce_flag_test(9) != 0) {
        c->state = 3;
    } else {
        func_8001DDE4(0xE);
        func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_80130A2C);
        SCENE_STATE_BYTE = 1;
        func_80107CEC();
        c->state++;
    }
    return;
s1:
    if (Sce_flag_test(0x611) != 0) {
        func_8001DDE4(0xE);
        SCENE_STATE_BYTE = 2;
        c->state++;
    }
    return;
s2:
    if (Sce_flag_test(0x620) != 0) {
        func_8001DA8C(0x621);
        func_8001DDE4(6);
        c->state++;
    }
    return;
s3:
    func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_80130A2C);
    c->state++;
    return;
s4:
    if (Sce_flag_test(0x660) != 0) {
        func_8001DA8C(0x59);
        func_8001DDE4(7);
        c->state++;
    }
    return;
s5:
    func_80105C18(6);
    func_8001E4C4((u8 *)&D_801309B4, (u8 *)&D_80130A34);
    c->state = 0xFF;
}

/* When f04 == 0: func_80105C18(7), f04 = 0xFF. */
void func_80107010(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(7);
        obj->f04 = 0xFF;
    }
}

s32 func_80048E18();
extern s32 D_80130984;

/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(8) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(3). Then f04 = 0xFF. */
void func_80107054(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(8);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(3);
            }
        }
        obj->f04 = 0xFFU;
    }
}

/* When f04 == 0: func_80105C18(7), func_80105C18(0x18), f04 = 0xFF. */
void func_801070D0(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(7);
        func_80105C18(0x18);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(9) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(7). Then f04 = 0xFF. */
void func_8010711C(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;

    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(9);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(7);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0xB), f04 = 0xFF. */
void func_80107198(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0xb);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(9) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(7). Then f04 = 0xFF. */
void func_801071DC(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;

    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(9);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(7);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0xB), f04 = 0xFF. */
void func_80107258(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0xb);
        obj->f04 = 0xFF;
    }
}

/* Empty title-controller handler; returns without reading or changing state. */
void func_8010729C(TitleCtl *ctl) {}

/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(0xA) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(8). Then f04 = 0xFF. */
void func_801072A4(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;

    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0xA);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(8);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0xC), f04 = 0xFF. */
void func_80107320(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0xc);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(0xA) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(8). Then f04 = 0xFF. */
void func_80107364(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;

    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0xA);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(8);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When state == 0: func_80105C18(0xC), func_80105C18(0x19), state = 0xFF. */
void func_801073E0(TitleCtl *ctl) {
    if (ctl->state == 0) {
        func_80105C18(0xC);
        func_80105C18(0x19);
        ctl->state = 0xFF;
    }
}
/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(0xD) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(0). Then f04 = 0xFF. */
void func_8010742C(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0xD);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(0);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When state == 0: func_80105C18(0xE), func_80105C18(0x19), state = 0xFF. */
void func_801074A8(TitleCtl *ctl) {
    if (ctl->state == 0) {
        func_80105C18(0xE);
        func_80105C18(0x19);
        ctl->state = 0xFF;
    }
}

/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(0xD) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(0). Then f04 = 0xFF. */
void func_801074F4(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 124 -> 120 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0xD);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(0);
            }
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0xE), f04 = 0xFF. */
void func_80107570(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0xe);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(0xF) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(0); then, whether or not that ran, when Sce_flag_test(0x209) is set and Sce_flag_test(0x211) is not, func_80105E2C(5) and func_80105E2C(6). Then f04 = 0xFF. */
void func_801075B4(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* `& 0xFF` kept: without it 2 differing lines (172 -> 168 B) (formlint) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 172 -> 168 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0xF);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(0);
            }
        }
        if ((Sce_flag_test(0x209U) != 0) && (Sce_flag_test(0x211U) == 0)) {
            func_80105E2C(5);
            func_80105E2C(6);
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0x10), f04 = 0xFF. */
void func_80107660(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0x10);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0x1A), f04 = 0xFF. */
void func_801076A4(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0x1A);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(0x11) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(0); then, whether or not that ran, when Sce_flag_test(0x209) is set and Sce_flag_test(0x211) is not, func_80105E2C(5) and func_80105E2C(6). Then f04 = 0xFF. */
void func_801076E8(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* `& 0xFF` kept: without it 2 differing lines (172 -> 168 B) (formlint) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 172 -> 168 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0x11);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(0);
            }
        }
        if ((Sce_flag_test(0x209U) != 0) && (Sce_flag_test(0x211U) == 0)) {
            func_80105E2C(5);
            func_80105E2C(6);
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0x12), f04 = 0xFF. */
void func_80107794(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0x12);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0x1A), f04 = 0xFF. */
void func_801077D8(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0x1A);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: unless func_80107D68() & 0xFF, func_80105C18(0x13) and, when func_80048E18(D_80130984) == 0x100, func_80105E2C(0); then, whether or not that ran, when Sce_flag_test(0x209) is set and Sce_flag_test(0x211) is not, func_80105E2C(5) and func_80105E2C(6). Then f04 = 0xFF. */
void func_8010781C(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        /* `& 0xFF` kept: without it 2 differing lines (172 -> 168 B) (formlint) */
        /* NEEDED (formlint): mask `& 0xFF` removed: 2 differing lines, size 172 -> 168 B. */
        if (!(func_80107D68() & 0xFF)) {
            func_80105C18(0x13);
            if (func_80048E18(&D_80130984) == 0x100) {
                func_80105E2C(0);
            }
        }
        if ((Sce_flag_test(0x209U) != 0) && (Sce_flag_test(0x211U) == 0)) {
            func_80105E2C(5);
            func_80105E2C(6);
        }
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0x14), f04 = 0xFF. */
void func_801078C8(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0x14);
        obj->f04 = 0xFF;
    }
}

/* When f04 == 0: func_80105C18(0x1B), f04 = 0xFF. */
void func_8010790C(TitleCtl *h) {
    StgRec *obj = (StgRec *)h;
    if (obj->f04 == 0) {
        func_80105C18(0x1b);
        obj->f04 = 0xFF;
    }
}

/* When byte 4 == 0: func_80105C18(0x15); with Sce_flag_test(0x234) set func_80105E2C(5) and (7), else func_80105E2C(4) and (6); func_8001DA8C(0x6F); byte 4 = 0xFF. */
void func_80107950(TitleCtl *h) {
    u8 *record_bytes = (u8 *)h;
    s32 entry_index;

    /* PS1-layout: record views use the explicit byte offsets below. */
    if (record_bytes[4] == 0) {
        func_80105C18(0x15);
        if (Sce_flag_test(0x234) != 0) {
            func_80105E2C(5);
            entry_index = 7;
        } else {
            func_80105E2C(4);
            entry_index = 6;
        }
        func_80105E2C(entry_index);
        func_8001DA8C(0x6FU);
        /* PS1-layout: record views use the explicit byte offsets below. */
        record_bytes[4] = 0xFFU;
    }
}

u8 *func_8001EB98(u8 *);
void func_8001DDE4(s32);
void func_8001E390(u32);
extern u8 D_8013776C[], D_80137780[], D_801377D0[], D_8013232C[], D_8013098C[];
extern s8 D_800C1B88;

/* A title controller handler (stage table D_80130970; the state byte c->state is at +4). State 0 reads the pad flags: 0x204 (without 0x206) loads the
 * three tables D_8013776C, D_80137780 and D_801377D0 (the last two chosen by bits of the scratchpad halfword at +2), starts scene 0x16 and goes to state 0xFE;
 * 0x212 (without 0x213) loads D_8013232C and its second record, starts scene 0x17 and goes to state 0xA; 0x209 (without 0x211) loads D_8013098C (and its
 * second record with 0x20D) and goes to 0xFF; 0x246 (without 0x200, stage byte below 0xB) calls func_8001DDE4(0x58). State 0xA waits for flag 0x679 and the pad
 * word D_80098A58 (bit 0x08000000 holds it; a clear low byte ends the sequence: flags cleared and set, D_800C1B88 = 1, state 0xFE), else for flag 0x213.
 * State 0xFE does nothing; 0xFF and every other state (and an unfinished state 0) fall to the tail that clears the state and sets flag 0x1FF. Returns 1 while
 * the sequence is under way and 0 after the reset. */
s32 func_801079D0(TitleCtl *c) {
    u8 *r;

    switch (c->state) {
    case 0:
        if (Sce_flag_test(0x200) != 0) {
            break;
        }
        if (Sce_flag_test(0x204) != 0 && Sce_flag_test(0x206) == 0) {
            func_8001EB98(D_8013776C);
            func_8001EB98(D_80137780 + (*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3) * 0x14);
            func_8001EB98(D_801377D0 + ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 0x30) >> 4) * 0x14);
            func_80105C18(0x16);
            func_8001DA8C(0x7E0);
            c->state = 0xFE;
            return 1;
        }
        if (Sce_flag_test(0x212) != 0 && Sce_flag_test(0x213) == 0) {
            r = func_8001EB98(D_8013232C);
            *(u32 *)(r + 0xB8) = PS1_A(func_8001EB98(D_8013232C + 0x14)); /* PS1-layout: a 4-byte PS1 address */
            func_80105C18(0x17);
            func_8001DA8C(0x235);
            func_8001DA8C(0x7E0);
            c->state = 0xA;
            return 1;
        }
        if (Sce_flag_test(0x209) != 0 && Sce_flag_test(0x211) == 0) {
            func_8001EB98(D_8013098C);
            if (Sce_flag_test(0x20D) != 0) {
                func_8001EB98(D_8013098C + 0x14);
            }
            c->state = 0xFF;
            break;
        }
        if (Sce_flag_test(0x246) != 0 && Sce_flag_test(0x200) == 0 && D_800C1B62[0] < 0xB) {
            func_8001DDE4(0x58);
            return 1;
        }
        break;
    case 0xFE:
    done:
        return 1;
    case 0xA:
        if (Sce_flag_test(0x679) != 0) {
            if (D_80098A58 & 0x08000000) {
                return 1;
            }
            if ((D_80098A58 & 0xFF) == 0) {
                func_8001DCD0(0x7E0);
                func_8001DCD0(0x235);
                func_8001DA8C(0x24A);
                func_8001DA8C(0x213);
                func_8001DA8C(0x214);
                func_8001E390(0x2E4);
                func_8001E3F0(6);
                D_800C1B88 = 1;
                c->state = 0xFE;
                goto done; /* Matching form: the shared return of case 0xFE (a second `return 1` hoists the constant 1 into another register) */
            }
            func_8001DCD0(0x679);
            return 1;
        }
        if (Sce_flag_test(0x213) != 0) {
            func_8001DDE4(0x52);
            c->state = 0xFE;
        }
        return 1;
    case 0xFF:
        func_8001DA8C(0x1FF);
        break;
    default:
        break;
    }
    c->state = 0;
    func_8001DA8C(0x1FF);
    return 0;
}

/* A title controller handler: back to state 0 and the scene flag 0x1FF set. */
s32 func_80107CC8(TitleCtl *c) {
    c->state = 0;
    func_8001DA8C(0x1FF);
    return 0;
}

/* Creates two objects of the pool func_80031418 hands out: byte +0 = 1, +2 = 0x32, +3 and +4 = 0, +0xC = the index 0 or 1.
 * A full pool skips the object. */
void func_80107CEC(void) {
    s8 i = 0; /* asm: `sll v0,v0,24; sra v0,v0,24` narrows the counter (v0/v0) that an addiu steps */
    u8 *o;

    do {
        o = func_80031418();
        if (o != 0) {
            o[0] = 1;
            o[2] = 0x32;
            o[4] = 0;
            o[3] = 0;
            o[0xC] = i;
        }
        i++;
    } while (i < 2);
}

u8 *func_80031734(void);

/* Returns 1 when Sce_flag_test(0x200) is set, else 0; when set, it first sets byte 0 of the record func_80031734() returns to 1 and byte 2 to 0x32 (when it is not NULL). */
s32 func_80107D68(void) {
    u8 *spawned_record;

    if (Sce_flag_test(0x200) != 0) {
        spawned_record = func_80031734();
        if (spawned_record != NULL) {
            /* PS1-layout: record views use the explicit byte offsets below. */
            spawned_record[0] = 1;
            /* PS1-layout: record views use the explicit byte offsets below. */
            spawned_record[2] = 0x32;
        }
        return 1;
    }
    return 0;
}

extern StgPos D_801002E0;
s32 func_8003AC9C(s32 slot, s32 key);
/* Copies the StgPos D_801002E0 to a local, then func_8003AC9C(Map_cell_tile(&pos), PS1_STAGE_WINDOW). */
void func_80107DB4(void) {
    StgPos tmp = D_801002E0;

    func_8003AC9C(Map_cell_tile((s16 *)&tmp), (s32)PS1_STAGE_WINDOW);
}

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 D_80130A44[];
void func_8010D400(ObjHdr *arg0);
void func_800322A8(u8 *, s32, s32);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);

/* Per-frame wrapper of a stage object with the sub-record at +0x348 (the twin of st00's func_8010226C): in stage 5 only func_8010D400 runs. Otherwise the previous position, fixed position and
 * heading are saved to the +0x2C/+0x34/+0x5C copies, the colour halfword is set to 0x4210 and a random halfword is stored at +0x34A; the mode handler D_80130A44[f08] runs, then the animation is
 * advanced (func_80032488), or restarted with func_800322A8 if the animation number was changed by the handler. If bit 1 of f00 is set and bit 0x20 of the sub-record flags is clear a sound/effect
 * is started (func_8002C8CC), and if bit 0 of f00 and bit 2 of the flags are set a shadow primitive is queued with func_800341BC; the word at +0x14 of the sub-record is cleared in the end. */
void func_80107E08(ObjHdr *h) {
    StgRec *obj = (StgRec *)h; /* the slot viewed as its own record */
    u8 *sub;

    if (Game_stage == 5) {
        func_8010D400((ObjHdr *)obj);
        return;
    }
    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    *(u16 *)((u8 *)obj + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_80130A44[obj->f08])(obj);
    sub = (u8 *)obj + 0x348; /* PS1-layout */
    if (obj->fAD != *(u8 *)&obj->fAC) {
        func_800322A8((u8 *)obj, *(u8 *)&obj->fAC, 0);
    } else {
        func_80032488(obj);
    }
    if ((obj->f00 & 2) && !(*(u16 *)sub & 0x20)) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
    if ((obj->f00 & 1) && (*(u16 *)sub & 2)) {
        *(P8 *)(sub + 0xC) = *(P8 *)((u8 *)obj + 0x14); /* PS1-layout */
        *(u16 *)(sub + 0xE) -= 0x28;
        func_800341BC(sub + 0xC, 0x28, 0, 0x8000, ((u8 *)obj)[1], sub + 0x14, *(u16 *)(sub + 8) | 0x4000000, 0x800000, 0x80);
    }
    *(u32 *)(sub + 0x14) = 0;
}

extern u32 D_80098844;
void func_8002F9C4(u8 *, u8 *);
void func_80036478(u8 *, u8, u32);

/* Entry 0 of the mode table D_80130A44 (called through the per-frame wrapper func_80107E08): the set-up of a stage object with the sub-record at +0x348, selected by the kind in the high
 * nibble of the byte +3. Sets flag bit 1, clears the sub-record (its flags are 0xE, the counters and words at +0x34C..+0x37C cleared, +0x37C = 0x7FFFFFFF), the bank wrapper
 * func_8002F9C4 and func_80036478 on +0x36C, the draw words (+0x158 = 0x02000200, +0x15C = 0x200), the three halfwords +0x6E, +0xB0 and +0xB2 from the byte +8 of the table entry
 * of the object's type (D_80098844 by the byte +2). For the kinds other than 0x50 it also sets the heading +0x56 from the low three bits of the byte +0xC (eight headings of 512 steps)
 * and puts the object on the ground (func_80048E6C into y). The kind then picks the mode byte (+9) and the animation (func_800322A8): 0x00 mode 0 / animation 0, 0x10 mode 0xE / 1, 0x20 mode 0xD / 0xC, 0x30 mode 0x10 / 0xA, 0x40
 * mode 0xF / 0 (the last two clear flag bit 1 and set sub-record flag 0x20), 0x50 mode 0xB / 0x25. The kind is then dropped from byte +3 and, when the high nibble of the byte +0xC (the variant, kept
 * there) is non-zero, a child object (func_80031518: type 6, byte +3 = 0x80, mode 4) is made at the object's position with y reduced by 0x64, its words +0x9C / +0xA0 set to 0x20 / 0x10, and linked at +0x380. The colour halfword +0x15E is
 * 0x4210. Matching forms: the switch has one call per case, and the first half uses the word views over the halfword pairs the original stores as words. */
#ifdef NON_MATCHING
void func_80107FF0(StgRec *obj) {
    StgTail348 *sub;
    StgRec *child;

    obj->f00 |= 2;
    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    if ((obj->f03 & 0xF0) != 0x50) {
        obj->f54 = 0;
        obj->f58 = 0;
        obj->f56 = ((u32)(s32)obj->f0C << 9) & 0xE00;
    }
    *(u32 *)((u8 *)obj + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
    obj->f0C = obj->f0C & 0xF0;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    sub->flags = 0xE;
    *(u32 *)((u8 *)sub + 4) = 0;       /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x350) = 0;  /* PS1-layout: a word over f350 and f352 */
    *(u32 *)((u8 *)obj + 0x35C) = 0;  /* PS1-layout: a word over f35C and f35E */
    *(u32 *)((u8 *)obj + 0x360) = 0;  /* PS1-layout: a word over f360 and f362 */
    func_80036478((u8 *)obj + 0x36C /* PS1-layout */, 0, -0x60);
    *(u32 *)((u8 *)obj + 0x37C) = 0x7FFFFFFF; /* PS1-layout: a word over f37C and f37E */
    {
        s32 entry8 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[8];
        obj->f78 = 0;
        obj->f6E = entry8;
        obj->fB0 = entry8;
        obj->fB2 = entry8;
    }
    if ((obj->f03 & 0xF0) != 0x50) {
        s32 ground = func_80048E6C((u8 *)obj);
        obj->pos.y = ground;
        obj->f20 = (u32)ground << 16;
    }
    obj->f08 = 1;
    switch (obj->f03 & 0xF0) {
    case 0x00:
        obj->f09 = 0;
        func_800322A8((u8 *)obj, 0, 0);
        break;
    case 0x10:
        obj->f09 = 0xE;
        func_800322A8((u8 *)obj, 1, 0);
        break;
    case 0x20:
        obj->f09 = 0xD;
        func_800322A8((u8 *)obj, 0xC, 0);
        break;
    case 0x30:
        obj->f09 = 0x10;
        obj->f00 &= 0xFD;
        sub->flags = (sub->flags & 0xFFF9) | 0x20;
        func_800322A8((u8 *)obj, 0xA, 0);
        break;
    case 0x40:
        obj->f09 = 0xF;
        obj->f0D = 0;
        obj->f00 &= 0xFD;
        sub->flags = (sub->flags & 0xFFF9) | 0x20;
        func_800322A8((u8 *)obj, 0, 0);
        break;
    case 0x50:
        obj->f09 = 0xB;
        func_800322A8((u8 *)obj, 0x25, 0);
        break;
    }
    *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
    obj->f03 = obj->f03 & 0xF;
    if (obj->f0C != 0) {
        /* NEEDED: the link is reread from sub->u38.link at each store; a local copy of it gives 752 B against 820 B, 47 differing lines. */
        sub->u38.link = PS1_A(func_80031518());
        if (sub->u38.link != 0) {
            PS1_P(StgRec, sub->u38.link)->f00 = 1;
            PS1_P(StgRec, sub->u38.link)->f02 = 6;
            PS1_P(StgRec, sub->u38.link)->f03 = 0x80;
            PS1_P(StgRec, sub->u38.link)->pos.x = obj->pos.x;
            PS1_P(StgRec, sub->u38.link)->pos.y = (u16)obj->pos.y - 0x64;
            PS1_P(StgRec, sub->u38.link)->pos.z = obj->pos.z;
            child = PS1_P(StgRec, sub->u38.link);
            child->f1C = (u32)(s32)child->pos.x << 16;
            child = PS1_P(StgRec, sub->u38.link);
            child->f20 = (u32)(s32)child->pos.y << 16;
            child = PS1_P(StgRec, sub->u38.link);
            child->f24 = (u32)(s32)child->pos.z << 16;
            PS1_P(StgRec, sub->u38.link)->f08 = 4;
            PS1_P(StgRec, sub->u38.link)->f9C = 0x20;
            PS1_P(StgRec, sub->u38.link)->fA0 = 0x10;
        }
    }
    obj->f15E = 0x4210;
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_801060D4", func_80107FF0);
#endif

INCLUDE_RODATA("asm/us/ovl/st05/nonmatchings/text_801060D4", D_801002E0);

extern u32 D_80130A50[];
s32 func_8010A608(StgRec *arg0);
s32 func_8010A508(StgRec *arg0);

/* Entry 1 of the mode table D_80130A44 (selected by the record's byte f08 in func_80107E08); it dispatches the handler table D_80130A50 by f09: the per-frame step of a stage object with the
 * sub-record at +0x348 (the tail StgTail348). Argument: the object. If sub flag 4 is set it first calls func_8010A608; then it
 * runs the handler D_80130A50[f09]. When the handler has set sub flag 1 (the state is finished), the next state is chosen from
 * the one just done: state 8 returns the object to its pool (func_80031824); 5, 6, 7 go to 3 (f03 < 2 and f0C = 0) or 2; 9, 10, 11 go
 * to 5 with +0x66 = 0x80 while the halfword +0x6E is positive, else flag 4 is cleared and state 8 follows; 13, 14 wait out the
 * countdown f0D; anything else goes to 3 or 2 on sub flag 0x10, else to 0 (odd f03) or to 1 (calling func_8010A508). Flag 1 and the
 * state byte f0B are cleared after. If f0C is not zero the object linked at the sub-record's +0x38 is moved under this one
 * (y 100 above), its fixed-point position set from that; the countdown sub fA runs down to 0. What the states are on screen was not
 * seen. */
void func_80108324(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    StgRec *child;

    if (obj->sub.flags & 4) {
        func_8010A608(obj);
    }
    PS1_FN(StgFn, D_80130A50[obj->f09])(obj);
    if (obj->sub.flags & 1) {
        switch (obj->f09) {
        case 8:
            func_80031824((u8 *)obj);
            break;
        case 5:
        case 6:
        case 7:
            if (obj->f03 < 2 && obj->f0C == 0) {
                obj->f09 = 3;
            } else {
                obj->f09 = 2;
            }
            break;
        case 9:
        case 10:
        case 11:
            if (obj->f6E > 0) {
                obj->f66 = 0x80;
                obj->f09 = 5;
            } else {
                sub->flags &= 0xFFFB;
                obj->f09 = 8;
            }
            break;
        case 13:
        case 14:
            if (obj->f0D != 0) {
                obj->f0D--;
                break;
            }
        default:
            if (sub->flags & 0x10) {
                if (obj->f03 < 2 && obj->f0C == 0) {
                    obj->f09 = 3;
                } else {
                    obj->f09 = 2;
                }
            } else if (obj->f03 & 1) {
                obj->f09 = 0;
            } else {
                obj->f09 = 1;
                func_8010A508(obj);
            }
            break;
        }
        ((StgStateHw *)obj)->state_f0B = 0;
        sub->flags &= 0xFFFE;
    }
    if (obj->f0C != 0) {
        PS1_P(StgRec, sub->u38.link)->pos.x = (u16)obj->pos.x;
        PS1_P(StgRec, sub->u38.link)->pos.y = (u16)obj->pos.y - 0x64;
        PS1_P(StgRec, sub->u38.link)->pos.z = (u16)obj->pos.z;
        child = PS1_P(StgRec, sub->u38.link);
        child->f1C = child->pos.x << 16;
        child = PS1_P(StgRec, sub->u38.link);
        child->f20 = child->pos.y << 16;
        child = PS1_P(StgRec, sub->u38.link);
        child->f24 = child->pos.z << 16;
    }
    if (sub->fA != 0) {
        sub->fA--;
    }
}

/* When byte 0xC of the record is nonzero, clears byte 8 of the record whose address is the word at +0x380; then func_80031824(obj). */
void func_80108590(StgRec *obj) {
    if (*(s8 *)((u8 *)obj + 0xC) != 0) { /* PS1-layout */
        PS1_P(u8, *(u32 *)((u8 *)obj + 0x380))[8] = 0; /* PS1-layout */
    }
    func_80031824((u8 *)obj);
}

void func_80047148(void *, void *);
/* State machine (states 0-3). State 0: sets the sub group (+0x348) f4 and f4E to 0x40, sub f6 = 0, f0C = 0, fAC = 0, f4C = 0x30, clears mask 0x02 of the sub flags; creates up to 6 effect records with func_80031618(), each kind 3,
 * f2 = 0x83 and f1C..f20 copied from the vector f180[i]; sets bytes 0xFB, 0x103, 0x107, 0x10B, 0x10F to 0xFF; func_80047148(obj, f180); falls into state 1. State 1: decrements sub f4; at <= 0 state = 2, else f46 = (f4C - f4) * 2;
 * falls into state 2. State 2: sets mask 0x02 of f00; steps sub f6 through 0..3 (mask 0x02 of f00 is cleared when f6E <= 0 and f6 wraps to 0); func_8002FEA4 with f46 * 0x10; subtracts 0x34 from pos.y around func_8004B414 (added back afterwards in every case); when its result has mask 0x1000: f0B++,
 * at 3 sub f4 = 0x16 and state 3, else state = 1 with f4C and f4E halved and sub f4 = f4E. State 3: toggles mask 0x02 of f00; decrements sub f4; below 0 sets mask 0x01 of the sub flags. */
void func_801085CC(StgRec *obj) {
    StgSub *sub = (StgSub *)((u8 *)obj + 0x348); /* PS1-layout: the StgSub tail of the record */
    StgFx *fx;
    /* NEEDED (formlint): local `i`: s16 -> s32: 46 differing lines, size 700 -> 696 B. */
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    u32 t1; /* codegen: one temporary per state, as the original has (a shared one takes another register) */
    u32 t2;
    u32 t3;
    /* NEEDED (formlint): local `y`: u16 -> u32: 2 differing lines. */
    /* NEEDED (formlint): local `y`: u16 -> s32: 2 differing lines. */
    u16 y; /* NEEDED: `y` stays u16: as u32 it changes 2 differing lines */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->sub.f4 = 0x40;
        obj->f4E = 0x40;
        obj->sub.f6 = 0;
        obj->f0C = 0;
        obj->fAC = 0;
        obj->f4C = 0x30;
        obj->sub.flags &= 0xFFFD;
        i = 0;
        do {
            fx = (StgFx *)func_80031618();
            if (fx == NULL) {
                break;
            }
            fx->kind = 3;
            fx->f2 = 0x83;
            fx->f1C = obj->f180[i].vx;
            fx->f1E = obj->f180[i].vy;
            fx->f20 = obj->f180[i].vz;
            i++;
        } while (i < 6);
        *(s8 *)((u8 *)obj + 0xFB) = -1; /* PS1-layout */
        *(s8 *)((u8 *)obj + 0x103) = -1; /* PS1-layout */
        *(s8 *)((u8 *)obj + 0x107) = -1; /* PS1-layout */
        *(s8 *)((u8 *)obj + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)obj + 0x10F) = -1; /* PS1-layout */
        func_80047148(obj, obj->f180);
        /* fall through */
    case 1:
        t1 = *(u16 *)&sub->f4 - 1;
        *(u16 *)&sub->f4 = t1;
        if ((s32)(t1 << 16) <= 0) {
            obj->state = 2;
        } else {
            /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
            obj->f46 = ((u16)obj->f4C - (s32)t1) * 2;
        }
        /* fall through */
    case 2:
        obj->f00 |= 2;
        t2 = (*(u16 *)&sub->f6 + 1) & 3;
        *(u16 *)&sub->f6 = t2;
        if (obj->f6E <= 0) {
            if (t2 == 0) {
                obj->f00 &= 0xFD;
            }
        }
        func_8002FEA4((u8 *)obj, 0, obj->f46 * 0x10, 0);
        y = obj->pos.y - 0x34;
        *(u16 *)&obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (func_8004B414((u8 *)obj) & 0x1000) {
            obj->f0B++;
            if (obj->f0B == 3) {
                sub->f4 = 0x16;
                obj->state = 3;
            } else {
                obj->state = 1;
                obj->f00 |= 2;
                obj->f4C = (s32)((u32)(u16)obj->f4C << 16) >> 17;
                /* NEEDED (formlint): reread `obj->f4E` x2 cached in a new local of the field's own type: 7
                 * differing lines. */
                obj->f4E = (s32)((u32)(u16)obj->f4E << 16) >> 17; /* NEEDED: `obj->f4E` is read again at each of its 2 uses, as the original does: a local for it changes 7 differing lines */
                sub->f4 = obj->f4E;
            }
        }
        y = obj->pos.y + 0x34;
        *(u16 *)&obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        return;
    case 3:
        obj->f00 ^= 2;
        t3 = *(u16 *)((u8 *)obj + 0x34C) /* PS1-layout: sub.f4 */ - 1;
        *(u16 *)((u8 *)obj + 0x34C) /* PS1-layout: sub.f4 */ = t3;
        if ((s32)(t3 << 16) < 0) {
            obj->sub.flags |= 1;
        }
        return;
    }
}

/* State 0: sub (+0x348) f4 = 0x78, state = 1, fAC = 0; falls into state 1. State 1: decrements sub f4; below 0 sets mask 0x01 of the sub flags. */
void func_80108888(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint): local `countdown`: s16 -> s32: 11 differing lines, size 108 -> 100 B. */
    s16 countdown;
    u8 state;

    sub = (StgSub *)((u8 *)obj + 0x348); /* PS1-layout: the StgSub tail of the record */
    state = obj->state;
    switch (state) {
    case 0:
        sub->f4 = 0x78;
        obj->state = 1;
        obj->fAC = 0;
        /* fallthrough */
    case 1:
        countdown = sub->f4 - 1;
        sub->f4 = countdown;
        if (countdown < 0) {
            sub->flags |= 1;
        }
        return;
    }
}

/* Mode step of a stage-5 object with the StgSub tail at +0x348 (the twin of func_80108A54 with a 0x5A-frame timer, fAC = 1 and a turn by f66 each frame): state 0 arms the timer, state 1 counts it down and, when it runs out, sets sub flag 1. While it runs the object turns by f66, moves (func_8002FEA4 with mode 0x30), is put on the ground (func_80048E6C) and, if it rose more than 16 units above its previous ground, is sent back to its saved position/fix in mode 0xC; a wall hit (func_8004B414 bits 0xF00) reverses its heading. */
void func_801088F4(StgRec *obj) {
    StgSub *sub;
    s32 hit;
    s32 y;
    /* NEEDED (formlint): local `t`: s16 -> s32: 14 differing lines, size 352 -> 348 B. */
    s16 t; /* matching: t stays an s16 (a full-width local changes 14 listing lines and shrinks the function from 352 to 348 bytes) */

    sub = (StgSub *)((u8 *)obj + 0x348); /* PS1-layout: the StgSub tail of the record */
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 1;
        sub->f4 = 0x5A;
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if (t < 0) {
            sub->flags |= 1;
            return;
        }
        obj->f56 = (obj->f56 + obj->f66) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0x30, 0, 0);
        hit = func_8004B414((u8 *)obj);
        y = func_80048E6C((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x11) {
            obj->f09 = 0xC;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

/* State 0: state = 1, fAC = 0xA, sub (+0x348) f4 = 0xF. State 1: decrements sub f4; below 0 sets mask 0x01 of the sub flags and returns; otherwise func_8002FEA4(rec, 0x80, 0, 0), func_8004B414, pos.y = func_80048E6C(rec);
 * when pos.y - pos2.y >= 0x11: f09 = 0xC, state and f0B = 0, pos and fix restored from pos2 and fix2; else, when the func_8004B414 result has mask 0xF00, f56 += 0x800 (mod 0x1000). */
void func_80108A54(StgRec *obj) {
    StgSub *sub;
    s32 hit;
    s32 y;
    /* NEEDED (formlint): local `t`: s16 -> s32: 8 differing lines, size 336 -> 332 B. */
    s16 t; /* matching: t stays an s16 (a full-width local changes eight listing lines and shrinks the function by 4 bytes) */

    sub = (StgSub *)((u8 *)obj + 0x348); /* PS1-layout: the StgSub tail of the record */
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 0xA;
        sub->f4 = 0xF;
        /* fallthrough */
    case 1:
        t = sub->f4 - 1;
        sub->f4 = t;
        if (t < 0) {
            sub->flags |= 1;
            return;
        }
        func_8002FEA4((u8 *)obj, 0x80, 0, 0);
        hit = func_8004B414((u8 *)obj);
        y = func_80048E6C((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x11) {
            obj->f09 = 0xC;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

s32 func_80031E60(VECTOR *, s32, s32, VECTOR *, s32, s32);

/* Chase step of a ground enemy: wind up (state 0), then turn toward the player and walk at it (state 1). It switches to its
 * attack action (f09 = 6 or 7 by f0C) when it faces the player within 0x10 and is close enough, to action 5 when the
 * player is within the 0x800 / 0x400 reach test, and to action 0xC (back to its old position) when the ground rises more than 0x10. */
void func_80108BA4(StgRec *obj) {
    PL_WORK *player;
    StgTail348 *tail;
    s32 wall_hit;
    /* NEEDED (formlint): local `turn_step`: s16 -> s32: 16 differing lines, size 600 -> 572 B. */
    s16 turn_step; /* NEEDED: the asm shows the halfword width (s32 gives 572 B, not 600 B) */
    s32 ground_y;

    tail = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record */
    player = (PL_WORK *)D_800B51B0;
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->f44 = 8;
        obj->f66 = 0x10;
        if (obj->f0C != 0) { /* a store in each arm */
            *(u32 *)((u8 *)obj + 0x37C) = 0x80000; /* PS1-layout: a word over f37C and f37E */
            obj->fAC = 9;
        } else {
            *(u32 *)((u8 *)obj + 0x37C) = 0x8000; /* PS1-layout */
            obj->fAC = 2;
        }
        /* fallthrough */
    case 1:
        if (!(tail->flags & 0x10)) {
            tail->flags |= 1;
            return;
        }
        if (func_80031E60((VECTOR *)&player->fix, player->rot.y, 0x800, (VECTOR *)((u8 *)obj + 0x1C /* PS1-layout */), obj->f56, 0x400) != 0) {
            obj->f66 = 0x80;
            obj->f09 = 5;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B; matching: the combined halfword clear */
            obj->fAC = obj->fAD;
            return;
        }
        turn_step = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&player->pos, obj->f56, obj->f66);
        if ((turn_step < 0 ? -turn_step : turn_step) < 0x10 && (u32)obj->f80 < *(u32 *)((u8 *)tail + 0x34) /* PS1-layout */) {
            if (obj->f0C == 0) {
                obj->f09 = 7;
            } else {
                obj->f09 = 6;
            }
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
            obj->fAC = obj->fAD;
            return;
        }
        obj->f56 = (obj->f56 + turn_step) & 0xFFF;
        func_8002FEA4((u8 *)obj, obj->f44 * 0x10, 0, 0);
        wall_hit = func_8004B414((u8 *)obj);
        ground_y = func_80048E6C((u8 *)obj);
        obj->pos.y = ground_y;
        obj->f20 = (u32)ground_y << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x11) {
            obj->f09 = 0xC;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (wall_hit & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
        }
        return;
    }
}

/* State 0: state = 1, f44 = 0xC, f66 = 0x18, fAC = 9, word at +0x37C = 0x80000 when f0C != 0 else 0x8000; falls into state 1. State 1: when mask 0x10 of the sub flags is clear, sets mask 0x01 and returns;
 * turn = |func_80031BEC(pos, Player_work pos, f56, f66)|; when turn < 0x10 and f80 < the word at sub +0x34: f09 = 7 (f0C == 0) or 6, fAC = fAD, state and f0B = 0, return. Otherwise f56 += func_80031BEC(player pos, pos, f56, f66) (mod 0x1000),
 * func_8002FEA4(rec, f44 * 0x10, 0, 0), hit = func_8004B414, pos.y = func_80048E6C; pos.y - pos2.y >= 0x11: f09 = 0xC, state and f0B = 0, pos and fix restored from pos2/fix2, return; hit has mask 0xF00: f56 += 0x800, return;
 * when the sub halfword f2 & 0x1FF is 0: f09 = 0xA, state and f0B = 0. */
void func_80108DFC(StgRec *obj) {
    PL_WORK *pl;
    StgTail348 *sub;
    s32 hit;
    s32 turn; /* s32 holding the s16 result: an s16 local costs a move in the abs */
    s32 y;

    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout: the tail of the record */
    pl = (PL_WORK *)D_800B51B0;
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->f44 = 0xC;
        obj->f66 = 0x18;
        obj->fAC = 9;
        if (obj->f0C != 0) { /* a store in each arm: a ?: or a shared temporary hoists the constant into another register */
            *(u32 *)((u8 *)obj + 0x37C) = 0x80000; /* PS1-layout: a word over f37C and f37E */
        } else {
            *(u32 *)((u8 *)obj + 0x37C) = 0x8000; /* PS1-layout */
        }
        /* fallthrough */
    case 1:
        if (!(sub->flags & 0x10)) {
            sub->flags |= 1;
            return;
        }
        /* NEEDED (formlint): cast `(s16)` removed: 7 differing lines, size 556 -> 548 B. */
        turn = (s16)func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, obj->f66);
        if (turn < 0) {
            turn = -turn;
        }
        /* NEEDED (formlint): cast `(s16)` removed (expression): 8 differing lines, size 556 -> 548 B. */
        if ((s16)turn < 0x10 && (u32)obj->f80 < *(u32 *)((u8 *)sub + 0x34) /* PS1-layout */) {
            if (obj->f0C == 0) { /* a store in each arm: a shared temporary takes v1 and moves the fAD load above the store */
                obj->f09 = 7;
            } else {
                obj->f09 = 6;
            }
            obj->fAC = obj->fAD;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            return;
        }
        obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&pl->pos, (SVECTOR *)&obj->pos, obj->f56, obj->f66)) & 0xFFF;
        func_8002FEA4((u8 *)obj, obj->f44 * 0x10, 0, 0);
        hit = func_8004B414((u8 *)obj);
        y = func_80048E6C((u8 *)obj);
        obj->pos.y = y;
        obj->f20 = (u32)y << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y >= 0x11) {
            obj->f09 = 0xC;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
            return;
        }
        if (hit & 0xF00) {
            obj->f56 = (obj->f56 + 0x800) & 0xFFF;
            return;
        }
        if (!(*(u16 *)&sub->f2 & 0x1FF)) {
            obj->f09 = 0xA;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
        }
        return;
    }
}

/* State 0: state = 1, fAC = 1, f350 = 0. State 1: decrements sub f4; below 0 sets mask 0x01 of the sub flags and returns; otherwise f56 = (f56 + f66) & 0xFFF. */
void func_80109028(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint): local `cnt`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `cnt`: u16 -> s32: 1 differing line. */
    u16 cnt;

    sub = &obj->sub;
    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 1;
        obj->f350 = 0;
        /* fallthrough */
    case 1:
        cnt = sub->f4 - 1;
        sub->f4 = cnt;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 15 differing lines, size 132 -> 100 B. */
        if ((s16)cnt < 0) {
            sub->flags |= 1;
            return;
        }
        obj->f56 = ((u16)obj->f56 + (u16)obj->f66) & 0xFFF;
        return;
    }
}

/* Steps f56 from the player/object positions in states 0 and 1; state 0 also
 * sets animation 1 and clears record f350. A zero low-halfword step sets sub
 * flag mask 0x01. The stage object's identity is unknown, so its name stays. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801090AC(StgRec *record) {
    StgSub *sub = &record->sub;
    s32 turn_step;

    switch (record->state) {
    case 0:
        record->fAC = 1;
        record->state = 1;
        record->f350 = 0;
        /* fallthrough */
    case 1:
        break;
    default:
        return;
    }
    if (record->f03 < 2 && record->f0C == 0) {
        turn_step = func_80031BEC((SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, (SVECTOR *)&record->pos, record->f56, record->f66);
    } else {
        turn_step = func_80031BEC((SVECTOR *)&record->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, record->f56, record->f66);
    }
    if ((s16)turn_step == 0) { /* the asm tests the low halfword (sll 16; bnez). */
        sub->flags |= 1;
        return;
    }
    record->f56 = (record->f56 + turn_step) & 0xFFF;
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_801060D4", func_801090AC);
#endif

/* Switch on state, with fallthrough. 0: sub f4 = 0xF (sub = the block at +0x348), fAC = 0x30,
 * state = 1, f350 = 0, and falls into 1 in the same call. 1: f4 -= 1; while (s16)f4 >= 0 it
 * stops; once negative, on the linked object whose address is at +0x38 of the block: f08 = 0,
 * f64 = record->f56, word at +0x9C = 0x20, word at +0xA0 = 0x10; then record f0C = 0, f4 = 8,
 * state = 2, and falls into 2. 2: f4 -= 1; when (s16)f4 < 0, flags |= 1 (halfword at the start
 * of the block). */
void func_80109198(StgRec *record) {
    StgTail348 *sub = (StgTail348 *)((u8 *)record + 0x348); /* PS1-layout */
    StgRec *obj;

    switch (record->state) {
    case 0:
        sub->f4 = 0xF;
        record->fAC = 0x30;
        record->state = 1;
        record->f350 = 0;
    case 1:
        sub->f4 = sub->f4 - 1;
        if ((s16) sub->f4 >= 0) {
            break;
        }
        /* NEEDED (formlint): reread `sub->u38.link` x4 cached in a new local of the field's own type: 32 differing
         * lines, size 240 -> 224 B. */
        PS1_P(StgRec, sub->u38.link)->f08 = 0; /* PS1-layout */
        PS1_P(StgRec, sub->u38.link)->f64 = record->f56; /* PS1-layout */
        obj = PS1_P(StgRec, sub->u38.link); /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x9C) = 0x20;              /* PS1-layout */
        obj = PS1_P(StgRec, sub->u38.link); /* PS1-layout */
        *(u32 *)((u8 *)obj + 0xA0) = 0x10;              /* PS1-layout */
        record->f0C = 0;
        sub->f4 = 8;
        record->state = 2;
    case 2:
        sub->f4 = sub->f4 - 1;
        if ((s16) sub->f4 < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* When the word at +0x35C has mask 0x02000000, f350 = 0. State 0: sub (+0x348) f4 = 0xF, fAC = 0x15, state = 1. State 1: counts sub f4 down; below 0: state = 2, fAC = 0x18, f44 = 0xF, sub f4 = 0xF, sub f8 = byte 0xA of the record
 * D_80098844[f02] points to; falls into state 2. State 2: counts f4 down; f44 = 0 when the word at sub +0x14 has mask 0x02000000; f46 = (8 - f4) * 4; func_8002FEA4(rec, f44 * 0x10, ((8 - f4) << 18) >> 12, 0); func_8004B414: when 0 returns, else mask 0xF00 sets f44 = 0;
 * mask 0x1000: sub f4 = 0xF, sub f8 = 0, fAC = 0x17, state = 3. State 3: counts f4 down; below 0: state = 4, f4 = 0x12, fAC = 0x23, else f44 decrements while nonzero; func_8002FEA4(rec, f44 * 0x10, 0, 0), func_8004B414,
 * pos.y = func_80048E6C(rec); when pos.y - pos2.y >= 0x11: pos and fix restored from pos2/fix2. State 4: counts f4 down; below 0 sets mask 0x01 of the sub flags. */
void func_80109288(StgRec *obj) {
    StgTail348 *s = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 t;
    s32 hit;
    s32 ground;

    if (*(u32 *)((u8 *)obj + 0x35C) /* PS1-layout */ & 0x02000000) {
        obj->f350 = 0;
    }
    switch (obj->state) {
    case 0:
        s->f4 = 0xF;
        obj->fAC = 0x15;
        obj->state = 1;
        /* fallthrough */
    case 1:
        s->f4 = s->f4 - 1;
        if (s->f4 >= 0) {
            return;
        }
        obj->state = 2;
        obj->fAC = 0x18;
        obj->f44 = 0xF;
        s->f4 = 0xF;
        ((StgSubTail *)s)->f8 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0xA]; /* PS1-layout: byte +0xA of the selected record */
        /* fallthrough */
    case 2:
        s->f4 = s->f4 - 1;
        if (*(u32 *)((u8 *)s + 0x14) /* PS1-layout */ & 0x02000000) {
            obj->f44 = 0;
        }
        /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
        t = 8 - (u16)s->f4;
        obj->f46 = t * 4;
        func_8002FEA4((u8 *)obj, obj->f44 * 0x10, (s32)((u32)t << 18) >> 12, 0);
        hit = func_8004B414((u8 *)obj);
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            obj->f44 = 0;
        }
        if (hit & 0x1000) {
            s->f4 = 0xF;
            ((StgSubTail *)s)->f8 = 0;
            obj->fAC = 0x17;
            obj->state = 3;
        }
        return;
    case 3:
        s->f4 = s->f4 - 1;
        if (s->f4 < 0) {
            obj->state = 4;
            s->f4 = 0x12;
            obj->fAC = 0x23;
        } else if (obj->f44 != 0) {
            obj->f44 = obj->f44 - 1;
        }
        func_8002FEA4((u8 *)obj, obj->f44 * 0x10, 0, 0);
        func_8004B414((u8 *)obj);
        ground = func_80048E6C((u8 *)obj);
        obj->pos.y = ground;
        obj->f20 = (u32)ground << 16;
        if (obj->pos.y - ((StgMove *)obj)->pos2.y < 0x11) {
            return;
        }
        obj->pos = ((StgMove *)obj)->pos2;
        ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
        return;
    case 4:
        s->f4 = s->f4 - 1;
        if (s->f4 < 0) {
            s->flags |= 1;
        }
        return;
    }
}

/* State 0: sub (+0x348) f4 = 0xA, state = 1, fAC = 0x20, f350 = 0, f110 = 7, clears mask 0x08 of the sub flags; falls into state 1. State 1: decrements sub f4; below 0: f4 = 0xA, fAC = 8, f110 = 6; in either case falls into state 2.
 * State 2: decrements sub f4; below 0 sets masks 0x01 and 0x08 of the sub flags. */
void func_80109510(StgRec *obj) {
    StgSub *sub;
    /* NEEDED (formlint): local `initial_countdown`: s16 -> s32: 6 differing lines, size 208 -> 204 B. */
    s16 initial_countdown;
    /* NEEDED (formlint): local `final_countdown`: s16 -> s32: 6 differing lines, size 208 -> 200 B. */
    s16 final_countdown;

    sub = (StgSub *)((u8 *)obj + 0x348); /* PS1-layout: the StgSub tail of the record */
    switch (obj->state) {
    case 0:
        sub->f4 = 0xA;
        obj->state = 1;
        obj->fAC = 0x20;
        obj->f350 = 0;
        obj->f110 = 7;
        sub->flags &= 0xFFF7;
        /* fallthrough */
    case 1:
        initial_countdown = sub->f4 - 1;
        sub->f4 = initial_countdown;
        if (initial_countdown < 0) {
            sub->f4 = 0xA;
            obj->fAC = 8;
            obj->f110 = 6;
        }
        /* fallthrough */
    case 2:
        final_countdown = sub->f4 - 1;
        sub->f4 = final_countdown;
        if (final_countdown < 0) {
            sub->flags |= 9;
        }
        return;
    }
}

/* The same function as st03's func_80106950 (identical asm: tools/families.py). */
void func_801095E0(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 hit;
    s32 n;
    s32 t;

    switch (obj->state) {
    case 0:
        sub->f4 = 4;
        obj->state = 1;
        obj->fAC = 0x21;
        obj->f44 = 0xD;
        obj->f46 = -0x18;
        sub->flags &= 0xFFF7;
        obj->f350 = 0;
        obj->f110 = 7;
        obj->f56 &= 0xFFF;
        if (obj->f0C != 0) {
            /* NEEDED: the linked object is reached through sub->u38.link at each store; a local holding the pointer is 13 lines off and 16 B shorter (620 -> 604 B). */
            PS1_P(StgRec, sub->u38.link)->f08 = 0;
            PS1_P(StgRec, sub->u38.link)->f64 = obj->f56;
            PS1_P(StgRec, sub->u38.link)->f9C = 0x20;
            PS1_P(StgRec, sub->u38.link)->fA0 = 0x10;
            obj->f0C = 0;
        }
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 >= 0) {
            if (sub->f4 < 2) {
                func_8002FEA4((u8 *)obj, obj->f44, obj->f46, 0);
                func_8004B414((u8 *)obj);
            }
        } else {
            sub->f4 = 7;
            obj->state = 2;
            obj->fAC = 0x22;
    case 2:
            t = (u16)sub->f4 - 1;
            n = 4 - t;
            sub->f4 = t;
            obj->f46 = n * 8;
            func_8002FEA4((u8 *)obj, obj->f44 * 0x10, (s32)((u32)n << 0x13) >> 0xC, 0);
            hit = func_8004B414((u8 *)obj);
            if (hit != 0) {
                if (hit & 0xF00) {
                    obj->f44 = 0;
                }
                if ((hit & 0x1000) && sub->f4 <= 0) {
                    sub->f4 = 0x12;
                    obj->state = 3;
                    obj->fAC = 0x23;
                }
            }
        }
        break;
    case 3:
        /* NEEDED: the counter is reread through obj->sub.f4 for the test below; a local holding it is 4 lines off. */
        obj->sub.f4 = (u16)obj->sub.f4 - 1;
        if (obj->sub.f4 < 0) {
            sub->flags |= 1;
            obj->f110 = 6;
            sub->flags |= 8;
        }
        break;
    }
    obj->f00 |= 2;
    /* NEEDED: the step counter is reread through sub->f6 for the test below; a local holding it is 4 lines off. */
    sub->f6 = (sub->f6 + 1) & 3;
    if (obj->f6E <= 0 && sub->f6 == 0) {
        obj->f00 &= 0xFD;
    }
}

/* State 0: sub (+0x348) f4 = 4, f6 = 0, f8 = 0, clears mask 0x08 of the sub flags; state = 1, fAC = 0x25, f44 = -0xB, f46 = -0x18, f110 = 7, f56 &= 0xFFF; when f0C != 0 the linked record (sub link pointer) gets f08 = 0,
 * f64 = (f56 + 0x800) & 0xFFF, f9C = 0x20, fA0 = 0x10 and this record's f0C = 0; falls into state 1. State 1: decrements sub f4; while >= 0 and < 2 calls func_8002FEA4(rec, f44, f46, 0) and func_8004B414; below 0: f4 = 0xB, state = 2, fAC = 0x26 and falls into state 2.
 * State 2: f4 counts down, f46 = (8 - f4) * 8, func_8002FEA4(rec, f44 * 0x10, ((8 - f4) << 19) >> 12, 0), hit = func_8004B414; hit with mask 0xF00 sets f44 = 0; hit with mask 0x1000 and f4 <= 0: f4 = 0x26, state = 3, fAC = 0x27.
 * State 3: counts f4 down; below 0: f4 = 0x11, state = 4, fAC = 0x28 and falls into state 4. State 4: counts f4 down; below 0 sets masks 0x01 and 0x08 of the sub flags and f110 = 6. After the switch: sets mask 0x02 of f00, steps sub f6 through 0..3, and clears mask 0x02 of f00 when f6E <= 0 and f6 is 0. */
void func_8010984C(StgRec *obj) {
    StgTail348 *s = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    /* NEEDED (formlint): local `t`: u16 -> u32: 1 differing line. */
    /* NEEDED (formlint): local `t`: u16 -> s32: 1 differing line. */
    u16 t; /* narrow: case 1 stores the counter and tests the halfword of the register (sll/sra), where an s32 stores from another register */
    s32 t2;
    s32 d;
    s32 hit;

    switch (obj->state) {
    case 0:
        s->f4 = 4;
        s->f6 = 0;
        ((StgSubTail *)s)->f8 = 0;
        s->flags &= 0xFFF7;
        obj->state = 1;
        obj->fAC = 0x25;
        obj->f44 = -0xB;
        obj->f46 = -0x18;
        obj->f110 = 7;
        /* NEEDED (formlint): reread `obj->f56` x2 cached in a new local of the field's own type: 15 differing
         * lines, size 664 -> 660 B. */
        obj->f56 = (u16)obj->f56 & 0xFFF;
        if (obj->f0C != 0) {
            /* the linked object's address is read again at each store, as the original does (a local would be loaded once) */
            /* NEEDED (formlint): reread `s->u38.link` x4 cached in a new local of the field's own type: 19
             * differing lines, size 664 -> 652 B. */
            PS1_P(StgRec, s->u38.link)->f08 = 0;
            PS1_P(StgRec, s->u38.link)->f64 = ((u16)obj->f56 + 0x800) & 0xFFF;
            PS1_P(StgRec, s->u38.link)->f9C = 0x20;
            PS1_P(StgRec, s->u38.link)->fA0 = 0x10;
            obj->f0C = 0;
        }
        /* fallthrough */
    case 1:
        t = s->f4 - 1;
        s->f4 = t;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 12 differing lines, size 664 -> 636 B. */
        if ((s16)t >= 0) {
            /* NEEDED (formlint): cast `(s16)` removed (expression): 10 differing lines, size 664 -> 668 B. */
            if ((s16)t < 2) {
                func_8002FEA4((u8 *)obj, obj->f44, obj->f46, 0);
                func_8004B414((u8 *)obj);
            }
            break;
        }
        s->f4 = 0xB;
        obj->state = 2;
        obj->fAC = 0x26;
        /* fallthrough */
    case 2:
        /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
        t2 = (u16)s->f4 - 1;
        d = 8 - t2;
        s->f4 = t2;
        obj->f46 = d * 8;
        func_8002FEA4((u8 *)obj, obj->f44 * 0x10, (s32)((u32)d << 19) >> 12, 0);
        hit = func_8004B414((u8 *)obj);
        if (hit == 0) {
            break;
        }
        if (hit & 0xF00) {
            obj->f44 = 0;
        }
        if ((hit & 0x1000) && s->f4 <= 0) {
            s->f4 = 0x26;
            obj->state = 3;
            obj->fAC = 0x27;
        }
        break;
    case 3:
        s->f4 = s->f4 - 1;
        if (s->f4 >= 0) {
            break;
        }
        s->f4 = 0x11;
        obj->state = 4;
        obj->fAC = 0x28;
        /* fallthrough */
    case 4:
        s->f4 = s->f4 - 1;
        if (s->f4 >= 0) {
            break;
        }
        s->flags |= 1;
        obj->f110 = 6;
        s->flags |= 8;
        break;
    }
    obj->f00 |= 2;
    /* NEEDED (formlint): reread `s->f6` x2 cached in a new local of the field's own type: 4 differing lines. */
    s->f6 = (s->f6 + 1) & 3;
    if (obj->f6E <= 0) {
        if (s->f6 == 0) {
            obj->f00 &= 0xFD;
        }
    }
}

/* State 0: sub (+0x348) f4 = 5, f8 = 0, state = 1, fAC = 0x10, f44 = 8, f46 = -0xE. State 1: counts f4 down; below 0: f4 = 0xE, state = 2, fAC = 0x11. State 2: counts f4 down; below 0: state = 3, f44 = 0, else f46 = (7 - f4) * 2.
 * State 3 (state 2 runs on into this code too): only when the state is 3, f4 counts down again and f46 = (7 - f4) * 2; then, in states 2 and 3, func_8002FEA4(rec, f44 * 0x10, f46 * 0x10, 0); hit = func_8004B414 (zero: return; mask 0xF00: f44 = 0; needs mask 0x1000 to go on). When sub halfword f2 & 0xF is 0:
 * f4 = 0xE, state = 4, fAC += 3, when f0C != 0 the linked record (sub link pointer) gets f08 = 0, f64 = (f56 + 0x800) & 0xFFF, f9C = 0x20, fA0 = 0x10 and this record's f0C = 0; f110 = 7 in either case; else f4 = 7, state = 5, fAC += 2.
 * State 4: counts f4 down; below 0: f110 = 6, f4 = 0x26, state = 5, fAC = 0x28. State 5: counts f4 down; below 0 sets mask 0x01 of the sub flags. */
void func_80109AE4(StgRec *obj) {
    StgTail348 *s = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 hit;

    switch (obj->state) {
    case 0:
        s->f4 = 5;
        ((StgSubTail *)s)->f8 = 0;
        obj->state = 1;
        obj->fAC = 0x10;
        obj->f44 = 8;
        obj->f46 = -0xE;
        /* fallthrough */
    case 1:
        s->f4 = s->f4 - 1;
        if (s->f4 >= 0) {
            return;
        }
        s->f4 = 0xE;
        obj->state = 2;
        obj->fAC = 0x11;
        /* fallthrough */
    case 2: {
        /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
        s32 v = (u16)s->f4 - 1;
        s->f4 = v;
        /* NEEDED (formlint): cast `(s16)` removed (expression): 8 differing lines, size 608 -> 604 B. */
        if ((s16)v < 0) {
            obj->state = 3;
            obj->f44 = 0;
        } else {
            obj->f46 = (7 - v) * 2;
        }
    }
        /* fallthrough */
    case 3:
        if (obj->state == 3) {
            /* NEEDED (formlint): cast `(u16)` removed (expression): 1 differing line. */
            s32 v = (u16)s->f4 - 1;
            s->f4 = v;
            obj->f46 = (7 - v) * 2;
        }
        func_8002FEA4((u8 *)obj, obj->f44 * 0x10, obj->f46 * 0x10, 0);
        hit = func_8004B414((u8 *)obj);
        if (hit == 0) {
            return;
        }
        if (hit & 0xF00) {
            obj->f44 = 0;
        }
        if (!(hit & 0x1000)) {
            return;
        }
        if (!(*(u16 *)&s->f2 & 0xF)) {
            s->f4 = 0xE;
            obj->state = 4;
            obj->fAC += 3;
            if (obj->f0C != 0) {
                StgRec *o;
                /* s->u38.link is read again for each store, as the original does: one pointer for all four stores changes 17 listing lines and the size */
                /* NEEDED (formlint): reread `s->u38.link` x4 cached in a new local of the field's own type: 17
                 * differing lines, size 608 -> 596 B. */
                PS1_P(StgRec, s->u38.link)->f08 = 0;
                o = PS1_P(StgRec, s->u38.link);
                o->f64 = (obj->f56 + 0x800) & 0xFFF;
                o = PS1_P(StgRec, s->u38.link);
                o->f9C = 0x20;
                o = PS1_P(StgRec, s->u38.link);
                o->fA0 = 0x10;
                obj->f0C = 0;
            }
            obj->f110 = 7;
            return;
        }
        s->f4 = 7;
        obj->state = 5;
        obj->fAC += 2;
        return;
    case 4:
        s->f4 = s->f4 - 1;
        if (s->f4 >= 0) {
            return;
        }
        obj->f110 = 6;
        s->f4 = 0x26;
        obj->state = 5;
        obj->fAC = 0x28;
        /* fallthrough */
    case 5:
        s->f4 = s->f4 - 1;
        if (s->f4 < 0) {
            s->flags |= 1;
        }
        break;
    }
}

/* State 0: sub (+0x348) f4 = 0xE, state = 1, f350 = 0, fAC = 0xC. State 1: counts f4 down; below 0: f4 = (sub halfword at +2 & 0x1F) + 8, state = 2, fAC = 0xD. State 2: counts f4 down; below 0: f4 = 7, state = 3, fAC = 0xE.
 * State 3: counts f4 down; below 0 sets mask 0x01 of the sub flags. Each state runs on into the next one's test only when its own count has expired. Afterwards, when mask 0x10 of the sub flags is set: f0D = 0 and mask 0x01 is set. */
void func_80109D44(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */

    switch (obj->state) {
    case 0:
        sub->f4 = 0xE;
        obj->state = 1;
        obj->f350 = 0;
        obj->fAC = 0xC;
        /* fallthrough */
    case 1:
        if (--sub->f4 < 0) {
            sub->f4 = (*(u16 *)((u8 *)sub + 2) & 0x1F) + 8; /* PS1-layout: halfword over sub.f2 and sub.cnt */
            obj->state = 2;
            obj->fAC = 0xD;
        case 2:
            if (--sub->f4 < 0) {
                sub->f4 = 7;
                obj->state = 3;
                obj->fAC = 0xE;
            case 3:
                if (--sub->f4 < 0) {
                    sub->flags |= 1;
                }
            }
        }
        break;
    }
    if (sub->flags & 0x10) {
        obj->f0D = 0;
        sub->flags |= 1;
    }
}

/* Clears mask 0x02 of f00. */
void func_80109E70(StgRec *obj) {
    obj->f00 &= 0xFD;
}

/* Entry 16 of the handler table D_80130A50 (see func_80108324): a stage object that rises and then drops. Argument: the object.
 * State 1 sets flag 2, the animation byte fAC = 0x11, an eight-frame countdown in sub f4 and clears sub f8, sets the bytes +0x10B and
 * +0x10F to -1; states 1 and 2 raise y by 4 a frame until the countdown is below 0, then state 3 (fAC = 0xA) waits. State 4 starts the
 * drop: fAC = 0x11 and eight frames at +8 a frame; after it state 6 and flag 2 is cleared. States 0 and 3 do nothing. What object this
 * is was not seen. */
void func_80109E84(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */

    switch (obj->state) {
    case 0:
    case 3:
        break;
    case 1:
        obj->state = 2;
        obj->fAC = 0x11;
        obj->f00 |= 2;
        sub->f4 = 8;
        sub->f8 = 0;
        *(s8 *)((u8 *)obj + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)obj + 0x10F) = -1; /* PS1-layout */
    case 2:
        sub->f4--;
        if (sub->f4 < 0) {
            obj->state = 3;
            obj->fAC = 0xA;
        } else {
            obj->pos.y -= 4;
        }
        break;
    case 4:
        obj->state = 5;
        obj->fAC = 0x11;
        sub->f4 = 8;
    case 5:
        sub->f4--;
        if (sub->f4 < 0) {
            obj->state = 6;
            obj->f00 &= 0xFD;
        } else {
            obj->pos.y += 8;
        }
        break;
    }
}

/* The same function as st03's func_801072F4 (identical asm: tools/families.py). */
void func_80109F84(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    s32 t;

    switch (obj->state) {
    case 0:
        obj->f0D = 0;
        sub->u38.link = PS1_A(func_80031518());
        if (sub->u38.link == 0) {
            obj->f09 = 0xF;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
            obj->f0D = 1;
            return;
        }
        PS1_P(StgRec, sub->u38.link)->f00 = 1;
        PS1_P(StgRec, sub->u38.link)->f08 = 4;
        PS1_P(StgRec, sub->u38.link)->f02 = 6;
        PS1_P(StgRec, sub->u38.link)->f03 = 0x80;
        obj->fAC = 0x30;
        sub->f4 = 0xF;
        obj->state = 1;
        obj->f350 = 0;
        *(s8 *)((u8 *)obj + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)obj + 0x10F) = -1; /* PS1-layout */
        obj->f00 |= 2;
        /* fall through */
    case 1:
        t = (u16)sub->f4 - 1;
        sub->f4 = t;
        if ((s16)t >= 0) {
            obj->f56 = (obj->f56 + func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)D_800B51C4, obj->f56, 0x40)) & 0xFFF;
            obj->pos.y -= 4;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
            PS1_P(StgRec, sub->u38.link)->pos.x = obj->pos.x;
            PS1_P(StgRec, sub->u38.link)->pos.y = obj->pos.y - 0x64;
            PS1_P(StgRec, sub->u38.link)->pos.z = obj->pos.z;
            PS1_P(StgRec, sub->u38.link)->f1C = (u32)(s32)PS1_P(StgRec, sub->u38.link)->pos.x << 16;
            PS1_P(StgRec, sub->u38.link)->f20 = (u32)(s32)PS1_P(StgRec, sub->u38.link)->pos.y << 16;
            PS1_P(StgRec, sub->u38.link)->f24 = (u32)(s32)PS1_P(StgRec, sub->u38.link)->pos.z << 16;
            return;
        }
        PS1_P(StgRec, sub->u38.link)->f08 = 0;
        PS1_P(StgRec, sub->u38.link)->f64 = obj->f56;
        PS1_P(StgRec, sub->u38.link)->f9C = 0x18;
        PS1_P(StgRec, sub->u38.link)->fA0 = 8;
        obj->f0C = 0;
        sub->f4 = 8;
        obj->state = 2;
        /* fall through */
    case 2:
        t = (u16)sub->f4 - 1;
        sub->f4 = t;
        if ((s16)t < 0) {
            obj->state = 3;
            obj->fAC = 0x11;
            sub->f4 = 8;
            /* fall through */
    case 3:
            t = (u16)sub->f4 - 1;
            sub->f4 = t;
            if ((s16)t < 0) {
                obj->f09 = 0xF;
                *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: state and f0B together */
                obj->f0D = 1;
                obj->f00 &= 0xFD;
                return;
            }
            obj->pos.y += 8;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
        } else {
            return;
        }
        break;
    }
}

void func_80030934(u8 *, u8 *, s32, s32);
extern u32 D_80138094;
extern u32 D_801380A0[];

/* obj = the record at D_80138094; the target is the record D_801380A0[f0E]. State 0: state = 1, fAC = 0x30, bytes 0x10B and 0x10F = 0xFF, sub (+0x348) f4 = 0xF, f0D = 0, f350 = 0, sets mask 0x02 of f00, obj f09 = 5 and state/f0B = 0; falls into state 1.
 * State 1: counts f4 down; while >= 0: f56 += func_80031BEC(pos, target pos, f56, 0x40), pos.y -= 4, obj pos = (pos.x, pos.y - 0x50, pos.z) with its f1C/f20/f24 words and f56 = f56. Below 0: state = 2, f0C = 0, f4 = 8, obj f09 = 2 and state/f0B = 0;
 * the target's vector at +0xC4 = its f180[0] with the halfword at +0xC6 minus 0x140; func_80030934(obj, target, 0x18, 0); clears mask 0x40 of f0F of the record D_801380A0[target f0D] names; falls into state 2. State 2: counts f4 down; below 0: state = 3, fAC = 0x11, f4 = 8; falls into state 3.
 * State 3: counts f4 down; below 0: f09 = 0xF, state/f0B = 0, f0D = 1, clears mask 0x02 of f00; otherwise pos.y += 8. */
void func_8010A21C(StgRec *record) {
    StgRec *obj;
    StgSub *sub;
    StgRec *tgt;

    obj = PS1_P(StgRec, D_80138094);
    sub = &record->sub;
    switch (record->state) {
    case 0:
        record->state = 1;
        record->fAC = 0x30;
        *(s8 *)((u8 *)record + 0x10B) = -1; /* PS1-layout */
        *(s8 *)((u8 *)record + 0x10F) = -1; /* PS1-layout */
        sub->f4 = 0xF;
        record->f0D = 0;
        record->f350 = 0;
        record->f00 |= 2;
        obj->f09 = 5;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        /* fallthrough */
    case 1:
        sub->f4--;
        if (sub->f4 >= 0) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
            record->f56 = (record->f56 + func_80031BEC((SVECTOR *)&record->pos, (SVECTOR *)&PS1_P(StgRec, D_801380A0[(s8)record->f0E])->pos, record->f56, 0x40)) & 0xFFF;
            record->pos.y -= 4;
            record->f20 = (u32)(s32)record->pos.y << 0x10;
            obj->pos.x = record->pos.x;
            obj->pos.y = record->pos.y - 0x50;
            obj->pos.z = record->pos.z;
            obj->f1C = (u32)(s32)obj->pos.x << 0x10;
            obj->f20 = (u32)(s32)obj->pos.y << 0x10;
            obj->f24 = (u32)(s32)obj->pos.z << 0x10;
            obj->f56 = record->f56;
            return;
        }
        record->state = 2;
        record->f0C = 0;
        sub->f4 = 8;
        obj->f09 = 2;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        /* the table entry is looked up again for each use (a kept pointer takes another register) */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        tgt = PS1_P(StgRec, D_801380A0[(s8)record->f0E]);
        *(SVECTOR *)((u8 *)tgt + 0xC4) = tgt->f180[0]; /* PS1-layout */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        *(u16 *)((u8 *)PS1_P(StgRec, D_801380A0[(s8)record->f0E]) + 0xC6) -= 0x140; /* PS1-layout */
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        func_80030934((u8 *)obj, (u8 *)PS1_P(StgRec, D_801380A0[(s8)record->f0E]), 0x18, 0);
        /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
        PS1_P(StgRec, D_801380A0[(s8)PS1_P(StgRec, D_801380A0[(s8)record->f0E])->f0D])->f0F &= 0xBF;
        /* fallthrough */
    case 2:
        sub->f4--;
        if (sub->f4 >= 0) {
            return;
        }
        record->state = 3;
        record->fAC = 0x11;
        sub->f4 = 8;
        /* fallthrough */
    case 3:
        sub->f4--;
        if (sub->f4 < 0) {
            record->f09 = 0xF;
            *(u16 *)((u8 *)record + 0xA) = 0; /* PS1-layout */
            record->f0D = 1;
            record->f00 &= 0xFD;
            return;
        }
        record->pos.y += 8;
        record->f20 = (u32)(s32)record->pos.y << 0x10;
        break;
    }
}

extern u8 D_80130AA4[8];
extern u8 D_80130A9C[8];

/* Picks the next drift step of the object from the low nibble of its random halfword at +0x34A: the nibble is weighed against
 * the running sum of a 6-entry weight table (D_80130A9C for an odd f03, D_80130AA4 otherwise), and the band it falls in sets the
 * yaw step f66 (0, +6, -6; +0x10 / -0x10 with mode 4 and a 0x40 countdown); past the table the mode is cleared. Returns 1. */
s32 func_8010A508(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 *tab;
    /* NEEDED (formlint): local `acc`: s16 -> s32: 20 differing lines, size 256 -> 244 B. */
    s16 acc; /* a halfword sum: the original sign-extends it before each compare (widening it changes 20 lines and shrinks the function from 256 to 244 bytes) */
    /* NEEDED (formlint): local `i`: s16 -> s32: 26 differing lines, size 256 -> 240 B. */
    s16 i;   /* a halfword index: the original sign-extends it for the loop test and the switch (widening it changes 26 lines and shrinks the function from 256 to 240 bytes) */
    s32 r;

    tab = D_80130AA4;
    if (obj->f03 & 1) {
        tab = D_80130A9C;
    }
    r = *(u16 *)((u8 *)obj + 0x34A) & 0xF; /* PS1-layout */
    acc = 0;
    for (i = 0; i < 6; i++) {
        acc += *tab;
        if (r < acc) {
            break;
        }
        tab++;
    }
    switch (i) {
    case 0:
        obj->f66 = 0;
        break;
    case 1:
        obj->f66 = 6;
        break;
    case 2:
        obj->f66 = -6;
        break;
    case 3:
        obj->f09 = 4;
        obj->f66 = 0x10;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        sub->f4 = 0x40;
        break;
    case 4:
        obj->f09 = 4;
        obj->f66 = -0x10;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        sub->f4 = 0x40;
        break;
    default:
        obj->f09 = 0;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
        break;
    }
    return 1;
}

extern SVECTOR D_80100384;
/* Returns 1. Works only when the low 24 bits of the word at +0x35C are nonzero and any of mask 0x38000000 of that word is set. Then: with f6E <= 0, clears mask 0x04 and sets mask 0x08 of the sub flags and takes the step from byte 9 of the record D_80098844[f02]
 * points to; with mask 0x08 of the sub flags set, f352 += step; when mask 0x20000000 of the word at +0x35C is set, or f352 >= that byte, or pos.y != func_80048E6C(rec): turns toward the point at tail +0x1C, using func_80031198 from pos
 * (if mask 0x0001 of the halfword at tail +0x22 is set) or from the vector D_80100384, giving f09 = 0xA or 0xB with f56 set from the bearing (+0x800 on the opposite side), and tail fA = 0; otherwise f09 = 9. Then, when mask 0x08 of the sub flags is set, state/f0B = 0. Finally, whether or not mask 0x08 is set, f15E = 0x7FFF. */
s32 func_8010A608(StgRec *obj) {
    SVECTOR reference_pos = D_80100384;
    u32 flags = *(u32 *)((u8 *)obj + 0x35C); /* PS1-layout: a word over f35C and f35E */
    u32 step = flags & 0x00FFFFFF; /* the low 24 bits of the word: a step count, not an OT link */
    u8 *s2 = (u8 *)obj + 0x348; /* PS1-layout: the tail group, which the compiler reaches through a register */
    u16 n;
    s32 a;
    /* NEEDED (formlint): local `m`: s16 -> s32: 8 differing lines, size 524 -> 512 B. */
    s16 m; /* narrow copy of the bearing, kept for the match (a separate register) */

    if (step != 0) {
        if (flags & 0x38000000) {
            if (obj->f6E <= 0) {
                /* NEEDED (formlint): reread `obj->sub.flags` x2 cached in a new local of the field's own type: 17
                 * differing lines, size 524 -> 508 B. */
                obj->sub.flags = (obj->sub.flags & 0xFFFB) | 8;
                /* NEEDED (formlint): reread `obj->f02` x2 cached in a new local of the field's own type: 15
                 * differing lines, size 524 -> 512 B. */
                step = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[9];
            }
            if (obj->sub.flags & 8) {
                n = obj->f352 + step;
                obj->f352 = n;
                if ((*(u32 *)((u8 *)obj + 0x35C) & 0x20000000) /* PS1-layout */
                    /* NEEDED (formlint): cast `(s16)` removed (expression): 5 differing lines. */
                    || (s16)n >= (s32)PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[9]
                    || obj->pos.y != func_80048E6C((u8 *)obj)) {
                    if (*(u16 *)(s2 + 0x22) & 1) { /* PS1-layout */
                        a = func_80031198((SVECTOR *)&obj->pos, (SVECTOR *)(s2 + 0x1C)); /* PS1-layout */
                        m = a;
                        /* NEEDED (formlint): cast `(s16)` removed (expression): 7 differing lines, size 524 -> 520
                         * B. */
                        if ((((obj->f56 - (s16)a) + 0x400) & 0xFFF) < 0x800) {
                            obj->f09 = 0xB;
                            obj->f56 = m;
                        } else {
                            obj->f09 = 0xA;
                            obj->f56 = (a + 0x800) & 0xFFF;
                        }
                    } else {
                        a = func_80031198(&reference_pos, (SVECTOR *)(s2 + 0x1C)); /* PS1-layout */
                        m = a;
                        /* NEEDED (formlint): cast `(s16)` removed (expression): 8 differing lines, size 524 -> 520
                         * B. */
                        if (((((s16)a - obj->f56) + 0x400) & 0xFFF) < 0x800) {
                            obj->f09 = 0xA;
                            obj->f56 = m;
                        } else {
                            obj->f09 = 0xB;
                            obj->f56 = (a + 0x800) & 0xFFF;
                        }
                    }
                    ((StgSubTail *)s2)->fA = 0; /* PS1-layout */
                } else {
                    obj->f09 = 9;
                }
                *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
            }
            obj->f15E = 0x7FFF;
        }
    }
    return 1;
}

extern u32 D_80130AAC[];

/* Calls the code address D_80130AAC[f08] with the record, then clears the word at +0x35C. */
void func_8010A814(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    PS1_FN(StgFn, D_80130AAC[obj->f08])(obj);
    *(u32 *)((u8 *)obj + 0x35C) = 0; /* PS1-layout: a word over f35C and f35E */
}

extern u8 D_80130ACC[]; /* data whose address goes to +0x78 */

/* Entry 0 of the mode table D_80130AAC (func_8010A814 runs D_80130AAC[f08] and then clears the word at +0x35C): the set-up of a stage object with the sub-record at +0x348 that the throw (sub-state 2,
 * func_80112444) makes (func_80031618: byte +0 = 5, +2 = 0x80, +3 = 0x42). It sets flag bit 1, the bank wrapper func_8002F9C4, the draw words (+0x158 = 0x02000200, +0x15C = 0x200, +0x15E = 0x4210), clears
 * the words at +0x44, +0x48, +0x64 and, in the sub-record, the four words at +0x34C, +0x350, +0x35C and +0x360 (not +0x354 / +0x358) and the halfword +0x37C, sets its flags to 0x10E and +0x37E to 0x12C, func_80036478 on +0x36C, the three halfwords +0x6E, +0xB0 and +0xB2 from the byte +0x18
 * of the table entry of the object's type (D_80098844 by the byte +2), and the word +0x78 to D_80130ACC. The byte +3 then picks the mode (+8 = 1 and +9) and the animation (func_800322A8, 0): 0 mode 0, 1 mode 2
 * (and bit 8 of the flags cleared), 2 mode 3; any other value (the throw makes 0x42) keeps +8 and +9 and starts no animation. The next set-up step func_8010A9EC runs at the end. */
#ifdef NON_MATCHING
void func_8010A860(StgRec *obj) {
    StgTail348 *sub;

    obj->f00 |= 2;
    func_8002F9C4((u8 *)obj, 0);
    obj->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)obj + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E */
    obj->f15E = 0x4210;
    obj->f54 = 0;
    obj->f58 = 0;
    *(u32 *)((u8 *)obj + 0x64) = 0; /* PS1-layout: a word over f64 and f66 */
    *(u32 *)((u8 *)obj + 0x44) = 0; /* PS1-layout: a word over f44 and f46 */
    *(u32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout: a word over f48 and f4A */
    sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    sub->flags = 0x10E;
    *(u32 *)((u8 *)sub + 4) = 0;       /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x350) = 0;  /* PS1-layout: a word over f350 and f352 */
    *(u32 *)((u8 *)obj + 0x35C) = 0;  /* PS1-layout: a word over f35C and f35E */
    *(u32 *)((u8 *)obj + 0x360) = 0;  /* PS1-layout: a word over f360 and f362 */
    obj->f37C = 0;
    func_80036478((u8 *)obj + 0x36C /* PS1-layout */, 0, -0x60);
    obj->f37E = 0x12C;
    {
        s32 entry18 = PS1_P(u8, PS1_P(u32, D_80098844)[obj->f02])[0x18];
        obj->f78 = PS1_A(D_80130ACC);
        obj->f6E = entry18;
        obj->fB0 = entry18;
        obj->fB2 = entry18;
    }
    obj->f10 = 0;
    switch (obj->f03) {
    case 0:
        obj->f08 = 1;
        obj->f09 = 0;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        func_800322A8((u8 *)obj, 0, 0);
        break;
    case 1:
        obj->f08 = 1;
        obj->f09 = 2;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        func_800322A8((u8 *)obj, 0, 0);
        sub->flags = sub->flags & 0xFEFF;
        break;
    case 2:
        obj->f08 = 1;
        obj->f09 = 3;
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        func_800322A8((u8 *)obj, 0, 0);
        break;
    }
    func_8010A9EC(obj);
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_801060D4", func_8010A860);
#endif

extern u32 D_80130AB8[];
#ifdef NON_MATCHING
/* The per-frame step of the object func_8010A860 sets up (the twin of func_80107E08 for the mode table D_80130AAC; the mode handler here is chosen by f09 through D_80130AB8): the previous position, fixed
 * position and heading are saved to +0x2C/+0x34/+0x5C, the colour halfword is 0x4210 and a random halfword is stored at +0x34A. With bits 2 and 8 of the sub-record's flags func_8010B5BC runs, then
 * D_80130AB8[f09]. A handler that set bit 0 of the flags sends a mode below 3 or 4 to 4, clears the state and the bit. The object is given back (func_80031824) when its countdown +0x37E is 0, the word
 * +0x80 is above 0x800000 and bit 7 of the byte +6 is clear; the countdowns +0x352 and +0x37E step down; the animation is advanced (func_80032488) or restarted when the handler changed the number
 * (func_800322A8); bit 1 of f00 starts the sound/effect func_8002C8CC and bit 0 with flags bit 1 queues the shadow primitive (func_800341BC). */
void func_8010A9EC(StgRec *obj) {
    u8 *sub;

    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    *(u16 *)((u8 *)obj + 0x34A) = rand(); /* PS1-layout */
    sub = (u8 *)obj + 0x348; /* PS1-layout */
    if ((*(u16 *)sub & 0x104) == 0x104) {
        func_8010B5BC(obj);
    }
    PS1_FN(StgFn, D_80130AB8[obj->f09])(obj);
    if (*(u16 *)sub & 1) {
        s32 mode = obj->f09;
        if (mode >= 0 && (mode < 3 || mode == 4)) {
            obj->f09 = 4;
        }
        *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout: the halfword over state and f0B */
        *(u16 *)sub &= 0xFFFE;
    }
    if (*(u16 *)(sub + 0x36) == 0 && (u32)obj->f80 > 0x800000 && !(obj->f06 & 0x80)) { /* PS1-layout */
        func_80031824((u8 *)obj);
    }
    if (*(s16 *)(sub + 0xA) != 0) { /* PS1-layout */
        *(s16 *)(sub + 0xA) -= 1; /* PS1-layout */
    }
    if (*(u16 *)(sub + 0x36) != 0) { /* PS1-layout */
        *(u16 *)(sub + 0x36) -= 1; /* PS1-layout */
    }
    if (obj->fAD != *(u8 *)&obj->fAC) {
        func_800322A8((u8 *)obj, *(u8 *)&obj->fAC, 0);
    } else {
        func_80032488(obj);
    }
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
    if ((obj->f00 & 1) && (*(u16 *)sub & 2)) {
        *(P8 *)(sub + 0xC) = *(P8 *)((u8 *)obj + 0x14); /* PS1-layout */
        *(u16 *)(sub + 0xE) -= 0x28; /* PS1-layout */
        /* PS1-layout: the sub-record's +0xC position copy and +0x14 flag word, by address */
        func_800341BC(sub + 0xC, 0x28, 0, 0x8000, ((u8 *)obj)[1], sub + 0x14, 0x4000000, 0x800000, 0x80);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/text_801060D4", func_8010A9EC);
#endif

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_8010AC70(StgRec *rec) {
    func_80031824((u8 *)rec);
}

/* Mode 0 of D_80130AB8 (the mode handler table of func_8010A9EC, entry 0) of the object func_8010A860 sets up: it waits for a hit. State 0 becomes state 1 and clears the byte +0xAC; from then on, when bit 4 of the
 * sub-record's flags (+0x348) is set or the low 24 bits of the word at +0x35C (the damage taken this frame, func_8010B5BC reads the same word) are not zero, it sets bit 0 of the flags, which func_8010A9EC answers by
 * sending the mode (0) to 4 and clearing the state. Reached by a poke (f09 := 0 on the throw's object, T9zk), not by the game's own throw, whose mode is 1 or 2 from the start. */
void func_8010AC90(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u8 state = obj->state;

    switch (state) {
    case 0:
        obj->state = state + 1;
        obj->fAC = 0;
        /* fallthrough */
    case 1:
        if ((sub->flags & 0x10) || (*(u32 *)((u8 *)sub + 0x14) /* PS1-layout */ & 0xFFFFFF) != 0) {
            sub->flags |= 1;
        }
        break;
    }
}

/* Sub-state 1 of D_80130AB8 (the mode handler table of func_8010A9EC) of the object func_8010A860 sets up: the twin of func_8010AECC's hop with other constants (a shorter, flatter one). State 0 sets the animation 0x21,
 * the offset pair +0x44 / +0x46 (0xD, -0x18), +0x110 = 7, the countdown +4 = 4, clears the sub-record's +8 and flags bit 3. State 1 counts down (at 1 and 0 the record is moved by the pair), below 0 the countdown
 * is 7 and the animation 0x22. State 2 moves it by f44 * 0x10 and a rise of (4 - countdown) * 8, stopping the forward step on a wall hit; on the floor hit (bit 12) with the countdown spent the countdown is 0x12 and
 * the animation 0x23. State 3 counts the countdown down and below 0 sets +0x110 = 6 and the flags bits 0, 3 and 8. */
void func_8010ACFC(StgRec *obj) {
    StgTail348 *sub = (StgTail348 *)((u8 *)obj + 0x348); /* PS1-layout */
    u16 countdown;
    s32 next_countdown;
    s32 rise;
    s32 hit;

    switch (obj->state) {
    case 0:
        obj->state = obj->state + 1;
        obj->fAC = 0x21;
        obj->f44 = 0xD;
        obj->f46 = -0x18;
        obj->f110 = 7;
        sub->f4 = 4;
        sub->f8 = 0;
        sub->flags = sub->flags & 0xFFF7;
    case 1:
        countdown = sub->f4 - 1;
        sub->f4 = countdown;
        if ((s16)countdown >= 0) {
            if ((s16)countdown < 2) {
                func_8002FEA4((u8 *)obj, obj->f44, obj->f46, 0);
                func_8004B414((u8 *)obj);
            }
            return;
        }
        sub->f4 = 7;
        obj->fAC = 0x22;
        obj->state = obj->state + 1;
    case 2:
        next_countdown = *(u16 *)&sub->f4 - 1;
        rise = 4 - next_countdown;
        sub->f4 = next_countdown;
        obj->f46 = rise * 8;
        func_8002FEA4((u8 *)obj, obj->f44 * 0x10, (s32)((u32)rise << 19) >> 12, 0);
        hit = func_8004B414((u8 *)obj);
        if (hit != 0) {
            if (hit & 0xF00) {
                obj->f44 = 0;
            }
            if ((hit & 0x1000) && sub->f4 <= 0) {
                sub->f4 = 0x12;
                obj->fAC = 0x23;
                obj->state = obj->state + 1;
            }
        }
        break;
    case 3:
        countdown = sub->f4 - 1;
        sub->f4 = countdown;
        if ((s16)countdown < 0) {
            obj->f110 = 6;
            sub->flags = sub->flags | 0x109;
        }
        break;
    }
}

INCLUDE_RODATA("asm/us/ovl/st05/nonmatchings/text_801060D4", D_80100384);
