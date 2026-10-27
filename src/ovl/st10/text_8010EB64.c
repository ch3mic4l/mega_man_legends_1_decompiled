#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "scene.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "gamehelpers.h"
#include "objhdr.h"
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
extern u32 D_8011494C[];
void func_8010CC10(ObjHdr *arg0);
void func_80031A4C(u8 *);
void func_8010CDCC(StgRec *arg0);
extern u32 D_80114964[];
void func_8010CE48(StgRec *arg0);
void func_8010DAE8(StgRec *arg0);
extern u32 D_80114A80[];
void func_8010EB28(ObjHdr *arg0);
typedef struct {
    s8 b[3];
} Tri3;
PS1_LAYOUT(Tri3, 3);
extern Tri3 D_801002D0;
extern Tri3 D_801002D4;

/* Switch on f3 (cases 0-4), after kind |= 2: each case stores f14, f22, f23, f08 and f18 (and, depending on the case, f09, f0A/f0B, f24, f26);
 * cases 3 and 4 also set bit 5 of kind. Case 1 picks f18 and f26 from f0C (0, 1 or 2; other values store nothing more); case 3 copies the tables
 * D_801002D0 and D_801002D4 to the stack and sets f24 and f0C from them, indexed by the old f0C. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_8010EB64(StgRec *r) {
    StgFx *fx = (StgFx *)r; /* the table calls this handler with the record; this view is the effect layout it fills */
    struct {
        Tri3 a;
        s8 pad[5]; /* unused: gives the 16-byte frame and puts b at +8 */
        Tri3 b;
    } sp;

    fx->kind |= 2;
    switch (fx->f3) {
    case 0:
        fx->f14 = 0x3D48000E;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f24 = 0x30;
        fx->f08 = 1;
        fx->f18 = 0x2E808080;
        fx->f0B = 3;
        return;
    case 1:
        fx->f24 = 1;
        fx->f08 = 2;
        fx->f09 = 1;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store clears f0A and f0B */
        fx->f14 = 0x3D48000E; /* stored after the others: cc1 schedules the f0C load right after it, as the original */
        switch ((s8)fx->f0C) {
        case 0:
            fx->f18 = 0x2E000080;
            fx->f26 = 8;
            return;
        case 1:
            fx->f18 = 0x2E008000;
            fx->f26 = 0x800;
            return;
        case 2:
            fx->f18 = 0x2E008080;
            fx->f26 = 0x808;
            return;
        }
        break;
    case 2:
        /* the stores sit in this order (f14 first, f18 in the middle) so cc1 schedules them as the original does */
        fx->f14 = 0x3D48000E;
        fx->f09 = fx->f3;
        fx->f22 = 0x40;
        fx->f23 = 0x20;
        fx->f18 = 0x2E000080;
        fx->f08 = 3;
        fx->f26 = 0x10;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store clears f0A and f0B */
        fx->f24 = 0x28;
        return;
    case 3:
        fx->f14 = 0x3D48002E;
        fx->f22 = 0xE0;
        fx->f23 = 0x60;
        fx->f08 = 4;
        fx->f09 = 0xC;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store clears f0A and f0B */
        fx->f18 = 0x2E808080;
        fx->f26 = 0;
        sp.a = D_801002D0;
        sp.b = D_801002D4;
        fx->f24 = ((u8 *)&sp)[(s8)fx->f0C];
        fx->f0C = (((u8 *)&sp) + (s8)fx->f0C)[8]; /* index added to the base first, then the +8 offset, as the original */
        fx->kind |= 0x20;
        return;
    case 4:
        fx->f14 = 0x3D08000E;
        fx->f22 = 0xE0;
        fx->f23 = 0x20;
        fx->f08 = 3;
        fx->f18 = 0x2E000080;
        fx->f09 = 0;
        *(u16 *)((u8 *)fx + 0xA) = 0; /* PS1-layout: one halfword store clears f0A and f0B */
        fx->f26 = 0;
        fx->f24 = 0x28;
        fx->kind |= 0x20;
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st10/nonmatchings/text_8010EB64", func_8010EB64);
#endif

/* f0B--; when it reaches 0: func_80031988(arg0) and return. Otherwise the word at +0x18 +=
 * 0xFFDFDFE0 (that is, minus 0x202020) and the halfword at +0x24 += 8. */
void func_8010EDF4(StgRec *arg0) {
    arg0->f0B--;
    if (arg0->f0B == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFDFDFE0; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += 8; /* PS1-layout */
}

/* Returns at once when f09 is not 0 or 1 (f09 is a byte, never negative). When f09 is 0: f09 = 1, then on the byte at f0C: 0 gives f18 = 0x2E000080 and f26 = 8; 1 gives f18 = 0x2E008000 and f26 = 0x800; 2 gives f18 = 0x2E008080 and f26 = 0x808.
 * Then (f09 is 0 on the way in or 1): when f24 is 0x20 or more, f09 = 2 and f24 = 0; otherwise f24 += 6 and f18 += f26. */
void func_8010EE58(StgRec *h) {
    StgFx *arg0 = (StgFx *)h;
    s16 temp; /* matching: temp stays an s16 (an s32 local removes the eight-byte frame, changes twelve listing lines and shrinks the function by twelve bytes) */
    s32 mode;

    mode = arg0->f09; /* s32 local: the original compares signed (slti), a u8 field gives sltiu */
    if (mode != 1) {
        if (mode >= 2) {
            return;
        }
        if (mode != 0) {
            return;
        }
        arg0->f09 = 1;
        switch (*(s8 *)&arg0->f0C) {
        case 0:
            arg0->f18 = 0x2E000080;
            arg0->f26 = 8;
            break;
        case 1:
            arg0->f18 = 0x2E008000;
            arg0->f26 = 0x800;
            break;
        case 2:
            arg0->f18 = 0x2E008080;
            arg0->f26 = 0x808;
            break;
        }
    }
    temp = arg0->f24;
    if (temp >= 0x20) {
        arg0->f09 = 2;
        arg0->f24 = 0;
        return;
    }
    arg0->f24 = temp + 6;
    arg0->f18 += arg0->f26;
}

/* When f24 is 0 or less: func_80031988(arg0). Otherwise f24 -= 8 and f18 -= f26. */
void func_8010EF3C(StgRec *h) {
    if (((StgFx *)h)->f24 <= 0) {
        func_80031988((u8 *)h);
        return;
    }
    ((StgFx *)h)->f24 -= 8;
    ((StgFx *)h)->f18 -= ((StgFx *)h)->f26;
}

/* When f09 is 0: func_80031988(arg0). Otherwise the word at 0x18 += 0xFFF5F5F6, the halfword at 0x24 += f0C and f09 -= 1. */
void func_8010EF90(StgRec *arg0) {
    if (arg0->f09 == 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    *(s32 *)((u8 *)arg0 + 0x18) += 0xFFF5F5F6; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x24) += arg0->f0C; /* PS1-layout */
    arg0->f09--;
}
