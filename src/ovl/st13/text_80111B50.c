#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"
#include "objhdr.h"
#include "stgqueue.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/stganim.h"
#include "actorhelpers.h"
#include "stgreq_ids.h"
void func_8010D718(StgRec *arg0);
void func_80031988(u8 *arg0);
s16 func_8010B82C(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_80101B84(void *arg0);
void func_800319F4(u8 *arg0);
void func_80031824(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_8003187C(u8 *arg0);
extern u8 D_8011607C[];
extern u8 D_8011621C[];
extern u8 D_80116264[];
extern u8 D_801162B4[];
extern u8 D_80116304[];
extern u8 D_8011638C[];
void func_801002E8(void);
void func_801007D0(TitleCtl *);
void func_80100800(TitleCtl *);
void func_8001DF10(void *);
extern u8 D_80117294[];
void func_80100808(TitleCtl *);
void func_80100988(void);
extern s32 D_8011729C;
void func_80100854(TitleCtl *);
s32 func_80100968(TitleCtl *);
void func_8001DCD0(u32 arg0);
extern u32 D_80117500[];
void func_80100B70(ObjHdr *arg0);
void func_80101174(StgRec *);
void func_801011FC(StgRec *);
void func_80101134(StgRec *arg0);
void func_8010127C(StgRec *);
void func_801012E8(StgRec *);
void func_8010123C(StgRec *arg0);
void func_8010160C(StgRec *);
void func_8010185C(StgRec *);
void func_801018E4(StgRec *);
void func_8010181C(StgRec *arg0);
extern u32 D_80117534[];
void func_80101938(StgRec *arg0);
void func_80101BD8(u8 *arg0);
void func_80101D1C(StgRec *arg0);
extern u32 D_80117540[];
void func_80101D3C(ObjHdr *arg0);
void func_80102D70(StgRec *arg0, StgFx *arg1);
void func_80102DC8(StgRec *arg0, StgFx *arg1);
extern u32 D_80117590[];
void func_80102E04(ObjHdr *arg0);
void func_80103798(StgRec *arg0);
extern u32 D_801175AC[];
void func_801037B8(ObjHdr *arg0);
void func_80103DF4(StgRec *);
void func_80103E30(StgRec *);
void func_80103DB4(StgRec *arg0);
void func_801041CC(StgRec *);
void func_80104240(StgRec *);
void func_8010418C(StgRec *arg0);
void func_801043A8(StgRec *);
void func_80104470(StgRec *);
void func_80104368(StgRec *arg0);
void func_801045F8(StgRec *arg0);
extern u32 D_80117630[];
void func_80104618(ObjHdr *arg0);
void func_80104A2C(StgRec *arg0);
extern u32 D_80117660[];
void func_80104AF0(ObjHdr *arg0);
extern u32 D_80117664[];
void func_80104B2C(StgFx *arg0);
extern u32 D_80117670[];
void func_80104F54(ObjHdr *arg0);
extern u32 D_80117720[];
void func_801059E4(ObjHdr *arg0);
extern u32 D_80117740[];
void func_80105A20(StgFx *arg0);
void func_80105EF4(StgRec *arg0);
extern u32 D_80117764[];
void func_801068E4(StgFx *arg0);
extern u32 D_80117770[];
void func_801069B8(StgRec *arg0);
void func_801069F4(StgRec *arg0);
void func_80106DD4(StgFx *arg0);
void func_80106E10(StgFx *arg0);
extern u32 D_80117784[];
void func_80106F6C(StgRec *arg0);
void func_8010710C(StgRec *arg0);
void func_80107114(StgRec *arg0);
void func_80107134(StgFx *arg0);
void func_80107318(StgRec *);
void func_80107338(StgRec *);
void func_801078B4(u8 *arg0);
extern u32 D_80117838[];
void func_80107DA0(ObjHdr *arg0);
void func_80108824(StgRec *arg0);
extern u32 D_80118208[];
void func_80108F14(ObjHdr *arg0);
void func_801092CC(StgRec *arg0);
extern u32 D_80118238[];
void func_801092EC(StgRec *arg0);
extern u8 D_80118248[][16];
s32 func_8010B7DC(s32);
void func_80109328(StgRec *arg0);
s32 func_8010B73C(s32);
void func_80109398(StgRec *arg0);
void func_8010940C(StgRec *arg0);
void func_80109474(StgRec *arg0);
extern u32 D_80118288[];
void func_80109490(StgRec *arg0);
void func_801094CC(StgRec *arg0);
extern u8 D_801182F4[][16];
extern u8 D_801182B4[];
s32 func_8010B7EC(u8);
extern u8 D_80118314[];
void func_80109524(StgRec *arg0);
u8 func_8010B87C(StgRec *, s32, s32);
void func_80109688(StgRec *arg0);
void func_8010976C(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_80109794(StgRec *arg0);
void func_80109810(StgRec *arg0);
void func_8010988C(StgRec *arg0);
void func_801098F0(StgRec *arg0);
void func_801099D8(StgRec *arg0);
void func_80109A94(StgRec *arg0);
void func_80109B38(StgRec *arg0);
extern u32 D_80118324[];
void func_80109B7C(StgRec *arg0);
void func_80109BB8(StgRec *arg0);
extern u8 D_80118350[][16];
extern u8 D_80118340[];
void func_80109BEC(StgRec *arg0);
void func_8010A05C(StgRec *arg0);
void func_8010A084(StgRec *arg0);
void func_8010A12C(StgRec *arg0);
extern u32 D_80118380[];
void func_8010A1B8(StgRec *arg0);
void func_8010A1F4(StgRec *arg0);
void func_8010A618(StgRec *arg0);
void func_8010A640(StgRec *arg0);
void func_8010A6E8(StgRec *arg0);
void func_8010A74C(StgRec *arg0);
extern u32 D_801183EC[];
void func_8010A79C(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_8010A7D8(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_8010A8C4(StgRec *arg0);
void func_8010A998(StgRec *arg0);
u8 func_8010AA3C(StgRec *);
void func_8010AAC0(StgRec *arg0);
extern u32 D_801183FC[];
void func_8010AB84(StgRec *arg0);
void func_8010ABC0(StgRec *arg0);
void func_8010ACAC(StgRec *arg0);
void func_8010AD80(StgRec *arg0);
extern u32 D_80118408[];
void func_8010AE44(StgRec *arg0);
void func_8010AE80(StgRec *arg0);
void func_8010AFD4(StgRec *arg0);
void func_8010B024(StgRec *arg0);
extern u32 D_80118420[];
void func_8010B088(StgRec *arg0);
u32 func_8003A13C(void);
void func_8010B224(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_8010B2AC(StgRec *arg0);
void func_8010B364(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_8010B3BC(StgRec *arg0);
extern u32 D_80118434[];
void func_8010B490(StgRec *arg0);
void func_8010B4CC(StgRec *arg0);
void func_8010B5B4(StgRec *arg0);
void func_8010B634(StgRec *arg0);
extern u32 D_800B5334;
void func_8010B6D4(StgRec *arg0);
s32 func_8010B73C(s32 arg0);
s32 func_8010B7DC(s32 arg0);
s32 func_8010B7EC(u8 arg0);
extern u8 D_8011818C[];
s16 func_8010B82C(StgRec *arg0, s32 arg1);
void func_8010C400(StgRec *arg0);
void func_8010D3E8(StgRec *arg0);
void func_8010D85C(StgRec *arg0);
void func_8010DEC0(StgRec *arg0);
extern u32 D_801184E4[];
void func_8010E048(StgRec *arg0);
void func_8010E12C(StgRec *arg0);
void func_8010E148(StgRec *arg0);
void func_8010E170(StgRec *arg0);
void func_8010E6E8(StgRec *arg0);
void func_8010ED4C(StgRec *arg0);
extern u32 D_80118570[];
void func_8010FB74(StgRec *arg0);
void func_801109F0(StgRec *arg0);
void func_80110FF4(StgRec *arg0);
s32 func_8003648C(void *, u8 *);
u8 *func_80031618(void);
s32 func_8011341C(StgRec *);
s32 func_801134E4(StgRec *);
s32 Sce_flag_test(u32 arg0);
extern u32 D_801185DC[];
extern s16 D_80118618;
extern s16 D_8011861A;
extern s16 D_8011861C;
extern s16 D_8011861E;
extern s8 Game_stage[];

/* The sub-record at 0x4E0 as this handler uses it (PS1-layout: flags at 0, countdowns at 0x0A, 0x34 and 0x36, a flag id at 0x3C). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[8];
    s16 f0A;        /* 0x0A */
    u8 pad0C[0x28];
    s16 f34;        /* 0x34 */
    s16 f36;        /* 0x36 */
    u8 pad38[4];
    u16 f3C;        /* 0x3C */
} StgSub4E0;
PS1_LAYOUT(StgSub4E0, 0x3E);

/* Per frame, on the flags halfword of the sub-record at +0x4E0. Mask 0x10 is set when mask 0x20
 * is set and func_8003648C(rec + 0x504, rec) is nonzero, else cleared. With mask 0x02 set and
 * (f03 & 0x80, or Sce_flag_test(f3C) nonzero), calls func_801134E4(rec). With Game_stage[0] ==
 * 0, mask 0x40 clear, f6E > 0 and pos x/z at least D_8011861C/D_8011861E away (unsigned
 * differences from D_80118618/D_8011861A) on either axis, sets f09 = 0xB, clears the state/f0B
 * halfword and sets mask 0x40. Then calls D_801185DC[f09](rec). With mask 0x01 set, switches on
 * the new f09 and sets it to 0xA (from 4 with mask 0x10 clear), 1 (from 0xB), 0 (from 0 or 0xA
 * with mask 0x10 clear) or 5 (from 4, 0 or 0xA with mask 0x10 set), and clears the state/f0B
 * halfword; f09 5 sets 3, and the default sets 3 with mask 0x10 set or else calls
 * func_8011341C(rec), both clearing state/f0B; f09 6 to 8 set 5 with f6E > 0, otherwise take an
 * effect record from func_80031618 (kind 5, f2 0x80, f3 0x40, f38 = pos when non-null), call
 * func_8003187C, func_80047228(rec, &pos, f0D), func_8001A050(0xA1, &pos) and clear state/f0B;
 * then clears mask 0x01. Finally decrements f0A, f34 and f36 of the sub-record while nonzero. */
void func_80111B50(StgRec *rec) {
    StgSub4E0 *sub = (StgSub4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    StgFx *fx;

    if ((sub->flags & 0x20) && (func_8003648C((u8 *)rec + 0x504, (u8 *)rec) != 0)) { /* PS1-layout */
        sub->flags |= 0x10;
    } else {
        sub->flags &= 0xFFEF;
    }
    if ((sub->flags & 2) && ((rec->f03 & 0x80) || (Sce_flag_test(sub->f3C) != 0))) {
        func_801134E4(rec);
    }
    if (Game_stage[0] == 0) {
        /* both distances are computed before the flag test: the plain form in the condition loads them later (kept for the match) */
        u32 dx = rec->pos.x - D_80118618;
        u32 dy = rec->pos.z - D_8011861A;

        /* `rec->f6E` is read 2 times: cached in a local it gives 29 differing lines (800 -> 792 B) (formlint) */
        if (!(sub->flags & 0x40) && (rec->f6E > 0) && ((dx >= (u32)D_8011861C) || (dy >= (u32)D_8011861E))) {
            rec->f09 = 0xB;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B; separate byte stores change 27 lines and the size */
            sub->flags |= 0x40;
        }
    }
    /* `rec->f09` is read 2 times: cached in a local it gives 46 differing lines (800 -> 796 B) (formlint) */
    PS1_FN(StgFn, D_801185DC[rec->f09])(rec);
    if (sub->flags & 1) {
        switch (rec->f09) {
        case 4:
            if (!(sub->flags & 0x10)) {
                rec->f09 = 0xA;
            } else {
                goto set_state5;
            }
            goto clear_state;
        case 11:
            rec->f09 = 1;
            goto clear_state;
        case 0:
        case 10:
            if (!(sub->flags & 0x10)) {
                rec->f09 = 0;
            } else {
                goto set_state5;
            }
            goto clear_state;
        case 6:
        case 7:
        case 8:
            if (rec->f6E > 0) {
            set_state5:
                rec->f09 = 5;
                goto clear_state;
            }
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f38 = rec->pos;
            }
            func_8003187C((u8 *)rec);
            func_80047228(rec, &rec->pos, rec->f0D);
            func_8001A050(0xA1, &rec->pos);
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B; separate byte stores change 27 lines and the size */
            break;
        default:
            if (sub->flags & 0x10) {
        case 5:
                rec->f09 = 3;
            } else {
                func_8011341C(rec);
            }
        clear_state:
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B; separate byte stores change 27 lines and the size */
            break;
        }
        sub->flags &= 0xFFFE;
    }
    if (sub->f0A != 0) {
        sub->f0A--;
    }
    if (sub->f34 != 0) {
        sub->f34--;
    }
    if (sub->f36 != 0) {
        sub->f36--;
    }
}

/* Hands the record `rec` back to the 0x5A4-byte actor pool at D_800C3580: one call of func_8003187C, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80111E70(StgRec *rec) {
    func_8003187C((u8 *)rec);
}

/* A waiting state handler of the +0x4E0 actor slot (PS1-layout; byte +0xA is the phase, 0 falls into 1): phase 0 sets the animation 0, +0x4E8 = 0 and the counter +0x4E4 = 0xF.
 * Phase 1 does nothing until the scene flag (record bit 7 of +3, or the flag in +0x51C) is set; then a damage word (low 24 bits of +0x4F4), or a counter below 0 with the mark
 * distance +0x80 at most 0x3BD07, sends the record to state 0xA, phase 0; otherwise a counter at or above 0 counts down, and group flag 0x10 raises group flag 1.
 * The same function as st00's func_8010AD08 (identical asm: tools/families.py).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80111E90(StgRec *obj) {
    /* device: early address held across calls (D7), refused */
    u8 *g = (u8 *)obj + 0x4E0; /* PS1-layout */
    s16 count; /* needed narrow: s32 changes 13 lines of the asm and shrinks the function from 248 to 244 B (formlint) */

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 0;
        *(u16 *)(g + 8) = 0; /* PS1-layout */
        *(u16 *)(g + 4) = 0xF; /* PS1-layout */
    case 1:
        if ((obj->f03 & 0x80) || Sce_flag_test(*(u16 *)(g + 0x3C)) != 0) { /* PS1-layout */
            if (*(u32 *)(g + 0x14) & 0xFFFFFF) { /* PS1-layout */
                goto leave;
            }
            count = *(s16 *)(g + 4); /* PS1-layout */
            if (count < 0) {
                if ((u32)obj->f80 <= 0x3BD07) {
                leave:
                    obj->f09 = 0xA;
                    *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
                    break;
                }
            } else {
                *(u16 *)(g + 4) = count - 1; /* PS1-layout */
            }
            if (*(u16 *)g & 0x10) {
                *(u16 *)g |= 1;
            }
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text_80111B50", func_80111E90);
#endif

/* The sub-record at 0x4E0 as these handlers use it (PS1-layout: flags at 0, a frame countdown at 4, a word at 8, the ground height at 0x3E). */
typedef struct {
    u16 flags;      /* 0x00 */
    u16 f02;        /* 0x02 */
    s16 timer;      /* 0x04 */
    u16 f06;        /* 0x06 */
    s16 f08;        /* 0x08 */
    u8 pad0A[0xA];
    u32 f14;        /* 0x14 */
    u8 pad18[0x20];
    u16 f38;        /* 0x38 */
    u16 f3A;        /* 0x3A */
    u16 f3C;        /* 0x3C */
    s16 ground;     /* 0x3E */
} StgLiftSub;
PS1_LAYOUT(StgLiftSub, 0x40);

/* State machine on the sub-record at +0x4E0. State 0 sets state 1, fAC = 1, shift = halfword
 * +0x4E2 & 1, countdown and reload (+0x4E4, +0x4E6) = (8 >> shift) + (2 >> shift), the halfword
 * at +0x51A = (+0x200, or -0x200 when mask 0x02 of +0x4E2 is clear) << shift, f08 = 0, and
 * continues into state 1. State 1 decrements the timer; at <= 0 it sets state 2, f0B++ and timer
 * = 8; either way f38 = (f38 + f3A) & 0xFFF. State 2 decrements the countdown at +0x4E4; when negative:
 * with f0B >= 4 and (f03 & 0x80, or Sce_flag_test(f3C) nonzero) sets mask 0x01 of the flags,
 * then state 1 and timer = f06. After the switch, when (f03 & 0x80 or Sce_flag_test(f3C)
 * nonzero) and (f80 <= 0x1FFFF or the low 24 bits of the word at f14 are nonzero) it sets f09 =
 * 4, clears the state/f0B halfword, fAC = fAD and clears mask 0x01 of the flags. */
void func_80111F88(StgRec *rec) {
    StgLiftSub *sub;
    s32 shift;
    s32 reload;
    s32 state;

    state = rec->state;
    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (state) {
    case 0:
        rec->state = 1;
        rec->fAC = 1;
        shift = *(u16 *)((u8 *)rec + 0x4E2) & 1; /* PS1-layout */
        reload = (8 >> shift) + (2 >> shift);
        *(u16 *)((u8 *)rec + 0x4E6) = reload; /* PS1-layout */
        *(u16 *)((u8 *)rec + 0x4E4) = reload; /* PS1-layout */
        *(s16 *)((u8 *)rec + 0x51A) = ((*(u16 *)((u8 *)rec + 0x4E2) & 2) ? 0x200U : (u32)-0x200) << shift; /* PS1-layout */
        sub->f08 = 0;
        /* fall through */
    case 1:
        sub->timer--;
        if (sub->timer <= 0) {
            rec->state = 2;
            rec->f0B++;
            sub->timer = 8;
        }
        sub->f38 = (sub->f38 + sub->f3A) & 0xFFF;
        break;
    case 2:
        (*(s16 *)((u8 *)rec + 0x4E4))--; /* PS1-layout */
        if (*(s16 *)((u8 *)rec + 0x4E4) < 0) { /* PS1-layout */
            if (rec->f0B >= 4 && ((rec->f03 & 0x80) || Sce_flag_test(*(u16 *)((u8 *)rec + 0x51C)) != 0)) { /* PS1-layout */
                sub->flags |= 1;
            }
            rec->state = 1;
            sub->timer = sub->f06;
        }
        break;
    }
    if (((rec->f03 & 0x80) || Sce_flag_test(sub->f3C) != 0) && ((u32)rec->f80 <= 0x1FFFF || (sub->f14 & PSX_TAG_ADDR_MASK) /* the low 24 bits of the word at 0x4F4 */)) {
        rec->f09 = 4;
        *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: the asm clears the halfword +0xA, state and f0B together; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
        rec->fAC = rec->fAD;
        sub->flags &= 0xFFFE;
    }
}

/* State 0 sets state 1, fAC = 3, timer = 0x5A, f08 = 0 and continues into state 1. State 1 first
 * checks f80 <= 0x1FFFF or the low 24 bits of the word at f14 nonzero; if so sets f09 = 4,
 * clears the state/f0B halfword, fAC = fAD and returns. Otherwise timer--, sets mask 0x01 of the
 * flags at timer <= 0, f56 = (f56 + f66) & 0xFFF, func_8002FEA4(rec, 0x70, 0, 0), and adds 0x800
 * to f56 (& 0xFFF) when func_8004B414(rec) & 0xF00. When pos.y differs from pos2.y by at least
 * 0x21, copies pos2 to pos and fix2 to fix and adds 0x800 to f56 again. With fA6 nonzero,
 * func_8001A050(0xD5, &pos). */
void func_80112180(StgRec *rec) {
    StgLiftSub *sub;
    u32 state;
    s32 y;

    state = rec->state;
    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (state) {
    case 0:
        rec->state = 1;
        rec->fAC = 3;
        sub->timer = 0x5A;
        sub->f08 = 0;
        /* fall through */
    case 1:
        if ((u32)rec->f80 <= 0x1FFFF || (sub->f14 & PSX_TAG_ADDR_MASK)) { /* the low 24 bits of the word at 0x4F4 */
            rec->f09 = 4;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: the asm clears the halfword +0xA, state and f0B together; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            rec->fAC = rec->fAD;
            return;
        }
        sub->timer--;
        if (sub->timer <= 0) {
            sub->flags |= 1;
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x70, 0, 0);
        if (func_8004B414((u8 *)rec) & 0xF00) {
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        }
        y = rec->pos.y;
        if (y - ((StgMove *)rec)->pos2.y >= 0 ? y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f56 = (rec->f56 + 0x800) & 0xFFF;
        }
        if (rec->fA6 != 0) {
            func_8001A050(0xD5, &rec->pos);
        }
        return;
    }
}

extern u32 D_8009884C; /* the descriptor table: a stored address per type byte */
/* A walking state handler of the +0x4E0 actor slot that spits an effect (PS1-layout; byte +0xA is the phase, 0 falls into 1): phase 0 sets the animation 4, +0xB = 0 and
 * +0x4E8 = 0. Phase 1 returns the animation taken back from +0xAD and raises group flag 1 when group flag 0x10 is clear. Otherwise, with the counter +0x514 at 0 and the mark distance
 * +0x80 within 0x1FFFFF, an actor of func_80031518 is started at the record's vector +0x180 (byte +0 = 1, +2 = 6, the height 0x60 above, the fixed-point copies, +0x9C = +0xA0 = 0,
 * the yaw +0x64 from the group's +0x2) with the sound 0xB2, and the step +0xB runs up to the descriptor's byte +0xB (table D_8009884C by the type byte +2, row (s8)+0xD times 16;
 * +0x514 = 0x1E, else +0xB = 0 and +0x514 = 0x78); with +0x516 at 0 and +0x80 within 0x1FFFF it goes to state 4, phase 0, animation taken back from +0xAD. Then it turns +0x56 toward
 * the player by func_80031BEC (limit 0x20, kept in +0x66), moves the record (func_8002FEA4 with 0x100), asks func_8004B414, plays the sound 0xD5 while +0xA6 is set, and
 * with the bits 0xF00 goes to state 9, phase 0, animation back from +0xAD. A height more than 0x20 from its second copy restores the motion block from that copy.
 * The same function as st00's func_8010B1C0 (identical asm: tools/families.py).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80112348(StgRec *obj) {
    /* device: early address held across calls (D7), refused */
    u8 *g = (u8 *)obj + 0x4E0; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u8 *o;
    s32 turn;
    s32 hit;
    s32 dy;
    s32 height;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->f0B = 0;
        obj->fAC = 4;
        *(u16 *)((u8 *)obj + 0x4E8) = 0; /* PS1-layout */
    case 1:
        if (!(*(u16 *)g & 0x10)) {
            obj->fAC = obj->fAD;
            *(u16 *)g |= 1;
            break;
        }
        if (*(s16 *)(g + 0x34) == 0 && (u32)obj->f80 <= 0x1FFFFF) { /* PS1-layout */
            o = func_80031518();
            if (o != 0) {
                o[0] = 1; /* PS1-layout */
                o[2] = 6; /* PS1-layout */
                *(StgPos *)(o + 0x14) = *(StgPos *)&obj->f180[0]; /* PS1-layout */
                *(u16 *)(o + 0x16) += 0x60; /* PS1-layout */
                *(s32 *)(o + 0x1C) = (u32)*(s16 *)(o + 0x14) << 16; /* PS1-layout */
                *(s32 *)(o + 0x24) = (u32)*(s16 *)(o + 0x18) << 16; /* PS1-layout */
                *(s32 *)(o + 0x20) = (u32)*(s16 *)(o + 0x16) << 16; /* PS1-layout */
                *(u16 *)(o + 0x64) = *(u16 *)(g + 2) & 0xFFF; /* PS1-layout */
                *(s32 *)(o + 0x9C) = 0; /* PS1-layout */
                *(s32 *)(o + 0xA0) = 0; /* PS1-layout */
                func_8001A050(0xB2, &obj->pos);
            }
            if (obj->f0B < PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[(s8)obj->f0D * 16 + 0xB]) { /* PS1-layout */
                obj->f0B = obj->f0B + 1;
                *(s16 *)(g + 0x34) = 0x1E; /* PS1-layout */
            } else {
                obj->f0B = 0;
                *(s16 *)(g + 0x34) = 0x78; /* PS1-layout */
            }
        } else if (*(s16 *)(g + 0x36) == 0 && (u32)obj->f80 <= 0x1FFFF) { /* PS1-layout */
            obj->f09 = 4;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
            obj->fAC = obj->fAD;
            break;
        }
        turn = func_80031BEC((SVECTOR *)&obj->pos, (SVECTOR *)&pl->pos, obj->f56, 0x20);
        obj->f66 = turn;
        obj->f56 = (obj->f56 + turn) & 0xFFF;
        func_8002FEA4((u8 *)obj, 0x100, 0, 0);
        hit = func_8004B414((u8 *)obj);
        if (obj->fA6 != 0) {
            func_8001A050(0xD5, &obj->pos);
        }
        if (hit & 0xF00) {
            obj->f09 = 9;
            *(u16 *)((u8 *)obj + 0xA) = 0; /* PS1-layout */
            obj->fAC = obj->fAD;
            break;
        }
        height = obj->pos.y;
        dy = height - ((StgMove *)obj)->pos2.y;
        if (dy >= 0 ? dy >= 0x21 : ((StgMove *)obj)->pos2.y - height >= 0x21) {
            ((StgMove *)obj)->pos = ((StgMove *)obj)->pos2;
            ((StgMove *)obj)->fix = ((StgMove *)obj)->fix2;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text_80111B50", func_80112348);
#endif

/* A state handler of the +0x4E0 actor slot that drops the record onto the ground (PS1-layout; byte +0xA is the phase; 0 falls into 1, 2 into 3 and 3 into 4): phase 0 sets
 * the animation 6, both +0x46 and +0x4E to 0x100, counter +0x4E4 = 0x14, +0x4E8 to the descriptor's byte +0xA (table D_8009884C by the type byte +2, row (s8)+0xD times 16) and
 * +0x51E to func_80048E6C's result. Phase 1 counts the counter down; below 0 it lifts the height +0x16 and its copy +0x182 by 0xC8 and goes to phase 2 (animation 7). Phase 2
 * moves the record down by +0x46 (func_8002FEA4), takes the height from the copy plus +0x46 / 16, speeds +0x46 up by +0x4E, and lands when func_8004B414 reports bit 0x1000 or
 * the old height was at or past +0x51E: height = +0x51E, animation 8, counter 3, sound 0xD3, phase 3. Phase 3 counts to below 0, then phase 4 sets the counter 0x19 and counts down:
 * below 0 it sets +0x516 = 0x78 and group flag 1.
 * The same function as st00's func_8010B4B0 (identical asm: tools/families.py).
 * FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7, refused);
 * kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit eea19c3a6 is the equivalence proof. */
#ifdef NON_MATCHING
void func_80112638(StgRec *obj) {
    /* device: early address held across calls (D7), refused */
    u8 *g = (u8 *)obj + 0x4E0; /* PS1-layout */
    s32 y;
    s32 hit;
    s32 count;
    s32 top;

    switch (obj->state) {
    case 0:
        obj->state = 1;
        obj->fAC = 6;
        obj->f46 = 0x100;
        obj->f4E = 0x100;
        *(u16 *)(g + 4) = 0x14; /* PS1-layout */
        *(u16 *)(g + 8) = PS1_P(u8, PS1_P(u32, D_8009884C)[obj->f02])[(s8)obj->f0D * 16 + 0xA]; /* PS1-layout */
        *(u16 *)(g + 0x3E) = func_80048E6C((u8 *)obj); /* PS1-layout */
    case 1:
        count = *(u16 *)(g + 4) - 1; /* PS1-layout */
        *(u16 *)(g + 4) = count; /* PS1-layout */
        if ((s16)count < 0) {
            obj->state = 2;
            obj->fAC = 7;
            obj->pos.y += 0xC8;
            obj->f180[0].vy += 0xC8;
            obj->f20 = (u32)(s32)obj->pos.y << 16;
        }
        break;
    case 2:
        func_8002FEA4((u8 *)obj, 0, obj->f46, 0);
        y = obj->pos.y;
        /* f46 is read again, not cached: func_8002FEA4 got the record and may change it (a cached local makes 83 differing lines, 536 -> 544 B) */
        obj->pos.y = (u16)obj->f180[0].vy + (obj->f46 >> 4);
        obj->f20 = (u32)(u16)obj->pos.y << 16;
        hit = func_8004B414((u8 *)obj) & 0x1000;
        obj->f46 += obj->f4E;
        if (hit || y >= *(s16 *)(g + 0x3E)) { /* PS1-layout */
            top = *(u16 *)(g + 0x3E); /* PS1-layout */
            obj->state = 3;
            obj->fAC = 8;
            obj->pos.y = top;
            obj->f20 = (u32)top << 16;
            *(u16 *)(g + 4) = 3; /* PS1-layout */
            func_8001A050(0xD3, &obj->pos);
        } else {
            obj->pos.y = y;
            obj->f20 = (u32)(u16)y << 16;
            break;
        }
    case 3:
        count = *(u16 *)(g + 4) - 1; /* PS1-layout */
        *(u16 *)(g + 4) = count; /* PS1-layout */
        if ((s16)count < 0) {
            obj->state = 4;
            *(u16 *)(g + 4) = 0x19; /* PS1-layout */
    case 4:
            count = *(u16 *)(g + 4) - 1; /* PS1-layout */
            *(u16 *)(g + 4) = count; /* PS1-layout */
            if ((s16)count < 0) {
                *(u16 *)(g + 0x36) = 0x78; /* PS1-layout */
                *(u16 *)g |= 1;
            }
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st13/nonmatchings/text_80111B50", func_80112638);
#endif

s32 func_80049448(u8 *);

/* State 0 sets state 1, fAC = 0xA, f46 = f4E = -0x100, countdown (+0x4E4) = 0xA, +0x4E8 = 0, the
 * halfword at +0x51E = func_80049448(rec) and continues into state 1. State 1 decrements the
 * countdown; at <= 0 it sets state 2, fAC = 0xB, subtracts 0x15E from pos.y and f180[0].vy, f20
 * = pos.y << 16, func_8001A050(0xD1, &pos); state 1 returns either way. State 2 calls func_8002FEA4(rec, 0, f46,
 * 0), sets pos.y = f180[0].vy - (f46 >> 4), f20 = pos.y << 16, f46 += f4E; when
 * func_8004B414(rec) & 0x2000 or the halfword at +0x51E >= the old pos.y it sets state 3, fAC =
 * 0xC, countdown = 0x2D, pos.y = that halfword, f20 = pos.y << 16, func_8001A050(0xD2, &pos) and
 * continues; otherwise restores the old pos.y and f20 and returns. State 3 calls
 * func_8001A050(0xD4, &pos) when fA6 is nonzero, decrements the countdown and sets mask 0x01 of
 * the halfword at +0x4E0 when it is negative. */
void func_80112850(StgRec *rec) {
    StgTabRec *tab = (StgTabRec *)((u8 *)rec + 0x4E0) /* PS1-layout */;
    s32 oldY;
    s32 hit;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0xA;
        rec->f46 = -0x100;
        rec->f4E = -0x100;
        tab->f04 = 0xA;
        tab->f08 = 0;
        *(s16 *)((u8 *)rec + 0x51E) /* PS1-layout */ = func_80049448((u8 *)rec);
        /* fallthrough */
    case 1:
        tab->f04--;
        if (tab->f04 <= 0) {
            rec->state = 2;
            rec->fAC = 0xB;
            rec->pos.y -= 0x15E;
            rec->f180[0].vy -= 0x15E;
            rec->f20 = (u32)(s32)rec->pos.y << 16;
            func_8001A050(0xD1, &rec->pos);
        }
        return;
    case 2:
        /* matching form: `rec->f46` read twice (cached in a local: 73 differing lines, 516 -> 524 B) */
        func_8002FEA4((u8 *)rec, 0, rec->f46, 0);
        oldY = rec->pos.y;
        rec->pos.y = rec->f180[0].vy - (rec->f46 >> 4);
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        hit = func_8004B414((u8 *)rec);
        rec->f46 += rec->f4E;
        if ((hit & 0x2000) || *(s16 *)((u8 *)rec + 0x51E) /* PS1-layout */ >= oldY) {
            rec->state = 3;
            rec->fAC = 0xC;
            tab->f04 = 0x2D;
            rec->pos.y = *(u16 *)((u8 *)rec + 0x51E) /* PS1-layout */;
            rec->f20 = (u32)(s32)rec->pos.y << 16;
            func_8001A050(0xD2, &rec->pos);
        } else {
            rec->pos.y = oldY;
            rec->f20 = (u32)oldY << 16;
            return;
        }
        /* fallthrough */
    case 3:
        if (rec->fA6 != 0) {
            func_8001A050(0xD4, &rec->pos);
        }
        tab->f04--;
        if (tab->f04 < 0) {
            tab->f00 |= 1;
        }
        break;
    }
}

/* State 0 sets state 1, fAC = 0xE, timer = 3, f08 = 0, clears mask 0x04 of the flags and
 * continues into state 1. Each state decrements the timer and acts when it goes negative. State
 * 1 then sets state 2, fAC = 0x10, timer = 0x11 and runs state 2's code in the same call. State
 * 2 sets state 3, fAC = 0x13, timer = 0x13 when f6E > 0, then (either way) runs state 3's code
 * in the same call. State 3 decrements the timer and sets mask 0x05 of the flags when it is
 * negative. */
void func_80112A54(StgRec *rec) {
    StgLiftSub *sub;

    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0xE;
        sub->timer = 3;
        sub->f08 = 0;
        sub->flags &= 0xFFFB;
        /* fall through */
    case 1:
        sub->timer--;
        if (sub->timer < 0) {
            rec->state = 2;
            rec->fAC = 0x10;
            sub->timer = 0x11;
    case 2:
            sub->timer--;
            if (sub->timer < 0) {
                if (rec->f6E > 0) {
                    rec->state = 3;
                    rec->fAC = 0x13;
                    sub->timer = 0x13;
                }
    case 3:
                sub->timer--;
                if (sub->timer < 0) {
                    sub->flags |= 5;
                }
            }
        }
        return;
    }
}

s32 func_80048E6C(u8 *);
s32 func_8004B414(u8 *);


/* State 0 sets state 1, fAC = 0xF, f46 = f4E = 0x100, timer = 3, f08 = 0, clears mask 0x04 of
 * the flags, ground = func_80048E6C(rec) and continues into state 1. State 1 decrements the
 * timer and returns while it is >= 0; then state 2, fAC = 0x11, adds 0xC8 to pos.y and
 * f180[0].vy, f20 = pos.y << 16. State 2 calls func_8002FEA4(rec, 0, f46, 0), sets pos.y =
 * f180[0].vy + (f46 >> 4), f20 = pos.y << 16, f46 += f4E; when func_8004B414(rec) & 0x1000 or
 * the old pos.y >= ground it sets pos.y = ground and f20 to match, and with f6E <= 0 sets mask
 * 0x05 of the flags, func_8001A050(0xD3, &pos) and returns; otherwise state 3, fAC = 0x10, timer
 * = 0x11. When neither the hit nor the ground test holds it restores the old pos.y and f20 and returns. State 3 counts
 * the
 * timer down (return while >= 0) into state 4, fAC = 0x13, timer = 0x13; state 4 counts down and
 * sets mask 0x05 of the flags. */
void func_80112B64(StgRec *rec) {
    StgLiftSub *sub;
    s32 y; /* a word local: with s16 the compare reloads the halfword zero-extended and sign-extends it again */
    s32 hit;
    u16 ground;

    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0xF;
        rec->f46 = 0x100;
        rec->f4E = 0x100;
        sub->timer = 3;
        sub->f08 = 0;
        sub->flags = sub->flags & 0xFFFB;
        sub->ground = func_80048E6C((u8 *)rec);
        /* fallthrough */
    case 1:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 2;
        rec->fAC = 0x11;
        rec->pos.y += 0xC8;
        rec->f180[0].vy += 0xC8;
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)rec, 0, rec->f46, 0);
        y = rec->pos.y;
        rec->pos.y = rec->f180[0].vy + (rec->f46 >> 4);
        rec->f20 = (u32)(s32)rec->pos.y << 0x10;
        hit = func_8004B414((u8 *)rec);
        rec->f46 += rec->f4E;
        /* NEEDED: caching `sub->ground` in a local gives 9 differing lines (formlint). */
        if ((hit & 0x1000) || y >= sub->ground) {
            ground = sub->ground; /* kept as a reread: a cached local changes 9 lines */
            rec->pos.y = ground;
            rec->f20 = (u32)ground << 0x10;
            if (rec->f6E <= 0) {
                sub->flags |= 5;
                func_8001A050(0xD3, (StgPos *)&rec->pos);
                return;
            }
            rec->state = 3;
            rec->fAC = 0x10;
            sub->timer = 0x11;
        } else {
            rec->pos.y = y;
            rec->f20 = (u32)y << 0x10;
            return;
        }
        /* fallthrough */
    case 3:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 4;
        rec->fAC = 0x13;
        sub->timer = 0x13;
        /* fallthrough */
    case 4:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        sub->flags |= 5;
        break;
    }
}

/* State 0 sets state 1, fAC = 0x12, timer = 9, f08 = 0, clears mask 0x04 of the flags, ground =
 * func_80048E6C(rec) and continues into state 1. State 1 decrements the timer; while it is >= 0
 * it sets f46 = 4 - timer, calls func_8002FEA4(rec, 0, f46 << 7, 0) and returns unless
 * func_8004B414(rec) & 0x2000. Then state 2, fAC = 0x11, f46 = f4E = 0x100. State 2 calls
 * func_8002FEA4(rec, 0, f46, 0), f46 += f4E, and returns unless func_8004B414(rec) & 0x1000 or
 * pos.y >= ground; it then sets pos.y = ground and f20 = ground << 16. With f6E <= 0 it sets
 * f180[0].vy = pos.y, flags |= 5, func_8001A050(0xD3, &pos) and returns; otherwise state 3, fAC
 * = 0x10, timer = 0x11. State 3 and state 4 (fAC = 0x13, timer = 0x13) each count the timer down
 * and return while it is >= 0; state 4 then sets flags |= 5. */
void func_80112D7C(StgRec *rec) {
    StgLiftSub *sub;
    s32 hit;
    u16 ground; /* a halfword copy: widening it to u32 or s32 changes 1 line (the load reads the halfword the other way) */

    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0x12;
        sub->timer = 9;
        sub->f08 = 0;
        sub->flags = sub->flags & 0xFFFB;
        sub->ground = func_80048E6C((u8 *)rec);
        /* fallthrough */
    case 1:
        sub->timer--;
        if (sub->timer >= 0) {
            rec->f46 = 4 - sub->timer;
            func_8002FEA4((u8 *)rec, 0, (u32)(s32)rec->f46 << 7, 0);
            if (!(func_8004B414((u8 *)rec) & 0x2000)) {
                return;
            }
        }
        rec->state = 2;
        rec->fAC = 0x11;
        rec->f46 = 0x100;
        rec->f4E = 0x100;
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)rec, 0, rec->f46, 0);
        hit = func_8004B414((u8 *)rec);
        rec->f46 += rec->f4E;
        if (!(hit & 0x1000) && rec->pos.y < sub->ground) {
            return;
        }
        /* sub->ground is read twice: caching it in a local first changes 12 lines */
        ground = sub->ground;
        rec->pos.y = ground;
        rec->f20 = (u32)ground << 0x10;
        if (rec->f6E <= 0) {
            rec->f180[0].vy = rec->pos.y;
            sub->flags |= 5;
            func_8001A050(0xD3, &rec->pos);
            return;
        }
        rec->state = 3;
        rec->fAC = 0x10;
        sub->timer = 0x11;
        /* fallthrough */
    case 3:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        rec->state = 4;
        rec->fAC = 0x13;
        sub->timer = 0x13;
        /* fallthrough */
    case 4:
        sub->timer--;
        if (sub->timer >= 0) {
            return;
        }
        sub->flags |= 5;
        break;
    }
}

/* State 0 sets state 1, fAC = 4, f66 = func_80031BEC(&pos, &player pos, f56, 0x800) >> 4, timer
 * = 0x10, f08 = 0 and continues into state 1; other states do nothing. State 1 decrements the
 * timer, sets mask 0x01 of the flags when it is <= 0, f56 = (f56 + f66) & 0xFFF, and calls
 * func_8001A050(0xD5, &pos) when fA6 is nonzero. */
void func_80112F78(StgRec *rec) {
    StgLiftSub *sub;
    PL_WORK *pl;
    u32 state;

    state = rec->state;
    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    switch (state) {
    case 0:
        rec->state = 1;
        rec->fAC = 4;
        rec->f66 = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 4;
        sub->timer = 0x10;
        sub->f08 = 0;
        /* fall through */
    case 1:
        sub->timer--;
        if (sub->timer <= 0) {
            sub->flags |= 1;
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        if (rec->fA6 != 0) {
            func_8001A050(0xD5, &rec->pos);
        }
        return;
    }
}

/* State 0 sets state 1, fAC = 7, f66 = func_80031BEC(&pos, &player pos, f56, 0x800) >> 4, f46 =
 * -0x200, f4E = 0x40, timer = 0x10, f08 = 0, calls func_8001A050(0xD1, &pos), stores
 * func_80048E6C(rec) in the ground halfword at +0x51E and continues into state 1. State 1 does
 * f56 = (f56 + f66) & 0xFFF, func_8002FEA4(rec, 0, f46, 0), f46 += f4E; when func_8004B414(rec)
 * & 0x1000 or pos.y >= ground it sets state 2, fAC = 8, pos.y = ground, f20 = ground << 16,
 * timer = 0xD, func_8001A050(0xD3, &pos) and continues, otherwise it returns. State 2 decrements
 * the timer and sets mask 0x01 of the flags when it is negative. */
void func_8011305C(StgRec *rec) {
    StgLiftSub *sub;
    PL_WORK *pl;
    /* matching form: u16 `ground` (as u32 or s32: 1 differing line, same size) */
    u16 ground;
    s32 state;

    state = rec->state;
    sub = (StgLiftSub *)((u8 *)rec + 0x4E0); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    switch (state) {
    case 0:
        rec->state = 1;
        rec->fAC = 7;
        rec->f66 = func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&pl->pos, rec->f56, 0x800) >> 4;
        rec->f46 = -0x200;
        rec->f4E = 0x40;
        sub->timer = 0x10;
        sub->f08 = 0;
        func_8001A050(0xD1, &rec->pos);
        *(s16 *)((u8 *)rec + 0x51E) = func_80048E6C((u8 *)rec); /* PS1-layout */
        /* fall through */
    case 1:
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0, rec->f46, 0);
        rec->f46 += rec->f4E;
        if ((func_8004B414((u8 *)rec) & 0x1000) || rec->pos.y >= sub->ground) {
            ground = sub->ground; /* read before the state stores: the original loads it ahead of them */
            rec->state = 2;
            rec->fAC = 8;
            rec->pos.y = ground;
            rec->f20 = (u32)ground << 0x10;
            sub->timer = 0xD;
            func_8001A050(0xD3, &rec->pos);
        } else {
            return;
        }
        /* fall through */
    case 2:
        sub->timer--;
        if (sub->timer < 0) {
            sub->flags |= 1;
        }
        break;
    }
}

extern s16 D_80118620[];
extern s16 D_80118624[];
extern SVECTOR D_80118D2C[];

/* State 0 sets state 1, fAC = 4, D_80118D2C[0] = (vx = D_80118620[0] + D_80118624[0] / 2, vy =
 * 0, vz = D_80118620[1] + D_80118624[1] / 2), timer (+0x04) = 0x10, f08 = 0 and clears mask 0x04
 * of f00. State 1 decrements the timer; while it is >= 0, f56 = (f56 + func_80031BEC(&pos,
 * D_80118D2C, f56, 0x80)) & 0xFFF and returns; else state 2, fAC = 3, f08 = 0, timer = 0x12C.
 * State 2 does the same f56 update with limit 0x20, calls func_8002FEA4(rec, 0x70, 0, 0) and
 * func_8004B414(rec), calls func_8001A050(0xD5, &pos) when fA6 is nonzero, decrements the timer,
 * and when it is negative or (pos.x - D_80118620[0]) < D_80118624[0] and (pos.z - D_80118620[1])
 * < D_80118624[1] (unsigned compares) sets mask 0x05 and clears mask 0x40 of f00. */
void func_801131F8(StgRec *rec) {
    StgTabRec *tab = (StgTabRec *)((u8 *)rec + 0x4E0) /* PS1-layout */;
    s32 dx;
    s32 dy;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 4;
        D_80118D2C[0].vy = 0;
        D_80118D2C[0].vx = D_80118620[0] + (D_80118624[0] >> 1);
        D_80118D2C[0].vz = D_80118620[1] + (D_80118624[1] >> 1);
        tab->f04 = 0x10;
        tab->f08 = 0;
        tab->f00 &= ~4;
        /* fallthrough */
    case 1:
        tab->f04--;
        if (tab->f04 >= 0) {
            rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, D_80118D2C, rec->f56, 0x80)) & 0xFFF;
            return;
        }
        rec->state = 2;
        rec->fAC = 3;
        tab->f08 = 0;
        tab->f04 = 0x12C;
        /* fallthrough */
    case 2:
        rec->f56 = (rec->f56 + func_80031BEC((SVECTOR *)&rec->pos, D_80118D2C, rec->f56, 0x20)) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x70, 0, 0);
        func_8004B414((u8 *)rec);
        if (rec->fA6 != 0) {
            func_8001A050(0xD5, &rec->pos);
        }
        dx = rec->pos.x - D_80118620[0];
        dy = rec->pos.z - D_80118620[1];
        tab->f04--;
        if (tab->f04 < 0 || ((u32)dx < (u32)D_80118624[0] && (u32)dy < (u32)D_80118624[1])) {
            tab->f00 = (tab->f00 | 5) & 0xFFBF;
        }
        break;
    }
}

extern u8 D_80118628[4];

/* Sums the bytes of D_80118628 (up to 4) until the running sum exceeds the low nibble of the
 * halfword at +0x4E2; i is the index where it stopped. Sets f09 = 2, then with i == 0 f66 = 0, i
 * == 1 f66 = 6, i == 2 f66 = -6, and for i == 3 or 4 (no break) f09 = 1 instead. Returns 1. */
s32 func_8011341C(StgRec *rec) {
    u8 *p;
    s16 sum; /* matching: s16 sum and s16 i (widening either changes 19 listing lines and shrinks the function) */
    s16 i; /* asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s32 lim;

    p = D_80118628;
    sum = 0;
    lim = *(u16 *)((u8 *)rec + 0x4E2) & 0xF; /* PS1-layout */
    for (i = 0; i < 4; i++, p++) {
        sum = sum + *p;
        if (lim < sum) {
            break;
        }
    }
    rec->f09 = 2;
    switch (i) {
    case 0:
        rec->f66 = 0;
        break;
    case 1:
        rec->f66 = 6;
        break;
    case 2:
        rec->f66 = -6;
        break;
    default:
        rec->f09 = 1;
        break;
    }
    return 1;
}

/* Damage check. dmg = the low 24 bits of the word at +0x4F4; nothing happens when it is 0. When
 * any of mask 0x38000000 of that word is set: fB2 = f6E, f6E -= dmg (as s16); when f6E <= 0 it
 * clears mask 0x02 and sets mask 0x04 of the flags and sets dmg = 16 * (the byte at index f0D *
 * 16 + 9 of the D_8009884C[f02] entry). With mask 0x04 set: f0A += dmg, and when f0A reaches
 * that byte * 16 it calls func_8001A050(0xA2, &pos), switches on f09 (0 gives 6; 1, 2, 3, 9, 11
 * give 7; 4, 5, 10 give 6 when pos.y == func_80048E6C(rec), 7 when it equals func_80049448(rec),
 * else it starts an effect record via func_80031618 (kind 5, f2 0x80, f3 0x40, f38 = pos) and
 * calls func_8003187C, func_80047228(rec, &pos, f0D), func_8001A050(0xA1, &pos)), then clears
 * state/f0B and f0A; below the threshold it calls func_8001A050(0xA0, &pos). With mask 0x04
 * clear it plays 0xA2 when f0A is at the threshold, else 0xA0. Either way f15E = 0x7FFF. Without
 * those mask bits it calls func_8001A050(0xA3, &pos). Returns 1. */
s32 func_801134E4(StgRec *rec) {
    StgSub4E0 *sub = (StgSub4E0 *)((u8 *)rec + 0x4E0); /* PS1-layout */
    u32 hitword = *(u32 *)((u8 *)rec + 0x4F4); /* PS1-layout */
    s32 dmg = hitword & 0x00FFFFFF; /* the low 24 bits of the word are the damage (not an OT link) */
    StgFx *fx;
    s32 id;

    if (dmg != 0) {
        if (hitword & 0x38000000) {
            s16 left; /* a halfword: widening it to s32 changes 23 lines and shrinks the function from 628 to 624 B */

            /* f6E is read twice, the copy to fB2 first: one cached read changes 30 lines and grows the function to 632 B */
            rec->fB2 = rec->f6E;
            left = rec->f6E - dmg;
            rec->f6E = left;
            if (left <= 0) {
                sub->flags = (sub->flags & 0xFFFD) | 4;
                dmg = PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[rec->f0D * 16 + 9] * 16; /* PS1-layout */
            }
            /* sub->flags is read again here: caching it from the update above changes 32 lines and shrinks the function to 616 B */
            if (sub->flags & 4) {
                sub->f0A += dmg;
                if (sub->f0A >= PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[rec->f0D * 16 + 9] * 16) { /* PS1-layout */
                    func_8001A050(0xA2, &rec->pos);
                    switch (rec->f09) {
                    case 0:
                        rec->f09 = 6;
                        break;
                    case 1:
                    case 2:
                    case 3:
                    case 9:
                    case 11:
                        rec->f09 = 7;
                        break;
                    case 4:
                    case 5:
                    case 10:
                        if (rec->pos.y == func_80048E6C((u8 *)rec)) {
                            rec->f09 = 6;
                        } else if (rec->pos.y == func_80049448((u8 *)rec)) {
                            rec->f09 = 7;
                        } else {
                            fx = (StgFx *)func_80031618();
                            if (fx != NULL) {
                                fx->kind = 5;
                                fx->f2 = 0x80;
                                fx->f3 = 0x40;
                                fx->f38 = rec->pos;
                            }
                            func_8003187C((u8 *)rec);
                            func_80047228(rec, &rec->pos, rec->f0D);
                            func_8001A050(0xA1, &rec->pos);
                        }
                        break;
                    }
                    ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: one halfword over state and f0B */
                    sub->f0A = 0;
                } else {
                    func_8001A050(0xA0, &rec->pos);
                }
            } else {
                id = 0xA0;
                if (sub->f0A >= PS1_P(u8, PS1_P(u32, D_8009884C)[rec->f02])[rec->f0D * 16 + 9] * 16) { /* PS1-layout */
                    id = 0xA2;
                }
                func_8001A050(id, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}

extern u8 D_80118D42;
extern u8 D_80118D40;
extern s8 D_80118D41;
extern u32 D_801186E0[];
extern u32 D_80118D38;
/* Sets D_80118D42 = 0, D_80118D40 = 0, D_80118D41 = -1 and D_80118D38 = D_801186E0[arg0]. */
void func_80113758(s32 arg0) {
    u32 *p = &D_801186E0[arg0];

    D_80118D42 = 0;
    D_80118D40 = 0;
    D_80118D41 = -1;
    D_80118D38 = *p;
}

extern u8 D_80118D45;
extern u8 D_80118D43;
extern s8 D_80118D44;
extern u32 D_801186F0[];
extern u32 D_80118D3C;
/* Sets D_80118D45 = 0, D_80118D43 = 0, D_80118D44 = -1 and D_80118D3C = D_801186F0[arg0]. */
void func_80113794(s32 arg0) {
    u32 *p = &D_801186F0[arg0];

    D_80118D45 = 0;
    D_80118D43 = 0;
    D_80118D44 = -1;
    D_80118D3C = *p;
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
extern StgByteCur D_80118D34[];
/* Advances two byte-string cursors. The first reads the s8 at D_80118D38[D_80118D42 + 1]: 0x7E
 * leaves D_80118D42 alone, 0x7F resets it to 0, anything else increments it. For the cursor
 * record D_80118D34: fC = fD = the byte at f4[fE]; then the s8 at f8[f11 + 1] moves f11 the same
 * way (0x7E stays, 0x7F resets to 0, else +1); fF = f10 = the byte at f8[f11]. Finally pl->f168
 * = fC and pl->f169 = fF. */
void func_801137D0(void) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    StgByteCur *cur = D_80118D34;
    s8 c; /* matching: c stays a signed byte (an s32 c changes 20 listing lines and shrinks the function from 232 to 224 bytes) */
    s32 b;

    c = PS1_P(s8, D_80118D38)[*(s8 *)&D_80118D42 + 1];
    if (c != 0x7E) {
        if (c == 0x7F) {
            D_80118D42 = 0;
        } else {
            D_80118D42 = *(s8 *)&D_80118D42 + 1;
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

void func_801138B8(void) {}

extern u8 D_80118D48;
extern u8 D_80118D4C;

/* When f10 == 1: saves pl->f170 in D_80118D48 and pl->f171 in D_80118D4C, sets pl->f448 = 0x81
 * and clears pl->f171 and pl->f170. */
void func_801138C0(StgHdlRec *rec) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    /* matching form: u8 `temp_v0` (as u32 or s32: 1 differing line, same size); u8 `temp_a0` (as u32 or s32: 1 differing line, same size) */
    u8 temp_v0;
    u8 temp_a0;

    if (((StgRec *)rec)->f10 == 1) {
        temp_v0 = pl->f170;
        temp_a0 = pl->f171;
        pl->f448 = 0x81;
        pl->f171 = 0;
        pl->f170 = 0;
        D_80118D48 = temp_v0;
        D_80118D4C = temp_a0;
    }
}

void func_801137D0(void);

/* When f10 == 1: pl->f448 = 0x82, func_80113758(0), func_80113794(0). Always then calls
 * func_801137D0(). */
void func_80113910(StgHdlRec *h) {
    StgRec *r = (StgRec *)h;

    if (r->f10 == 1) {
        ((PL_WORK *)D_800B51B0)->f448 = 0x82;
        func_80113758(0);
        func_80113794(0);
    }
    func_801137D0();
}

void func_8001E6C0(s32, s32, s32);
extern u32 D_800BC7F0;
extern u8 D_8011862C[];
extern u8 D_801186F4[];

/* Calls func_8001E6C0(0, 0, 0), sets D_800BC7F0 to the PS1 address D_8011862C and fA4 to the PS1
 * address D_801186F4. */
void func_80113958(StgHdlRec *rec) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_8011862C);
    rec->fA4 = PS1_A(D_801186F4);
}

/* When f08 != 0xFF, calls the function whose address is the second word (index 1) of the table
 * at fA4, with the record. */
void func_801139A8(StgHdlRec *rec) {
    if (rec->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, rec->fA4)[1])(rec);
    }
}

void Cd_enqueue_2(s32, s32, s32);
void Cd_enqueue_4_id(u32);
void func_80017C30(u32);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
s32 func_80042238(u8 *);
void func_80042314(u8 *);
extern s16 D_80098A72;
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern s8 D_800C356C;
extern s8 D_800C356D[], D_800C3570[], D_800C3571[];

/* The record func_801139E8 steps (PS1-layout: a phase byte at 0, the step at 4, a frame countdown at 0xC, the handler-table address at 0xA4). */
typedef struct {
    u8 f00;         /* 0x00 */
    u8 pad01[0x3];
    u8 step;        /* 0x04 */
    u8 pad05[0x7];
    s32 wait;       /* 0x0C */
    u8 pad10[0x94];
    u32 fA4;        /* 0xA4, address of a table (PS1_P) */
} StgGateRec;
PS1_LAYOUT(StgGateRec, 0xA8);

/* Step machine. Step 0: when func_80042238(player) is nonzero, sets pl->kind = 3, f09 = 1,
 * savedFix = (0x01040000, 0xFF9F0000, 0x00F00000), fBD |= 0x10, func_80030150(savedFix,
 * savedPos), savedRot = (0, -0x800, 0), step 1. Step 1: Cd_enqueue_4_id(0x20010020), step 2.
 * Step 2: when func_8001D878() is nonzero, wait = 5, step 3. Step 3: wait--, step 4 when it
 * reaches 0. Step 4: func_80017C30(3), func_80113958(rec), step 5 and falls through. Step 5:
 * when D_80098A72 == 0 and (the first byte at fA4 is 0xFF or func_8001DE84() is nonzero):
 * func_80017C30(0xA), func_8001DA8C(0x21), step 0xA; falls through. Steps 4, 5 and 10 (by falling through) then call
 * func_801139A8, func_8001EC0C, func_8001F070; with step 0xA and D_80098A72 == 0 it sets
 * D_800C356C = 2, D_800C356E = 0x12, clears D_800C356F, D_800C3560/62/64/6A[0] and
 * D_800C356D[0], f00 = 0, D_800C3571 and D_800C3570 bytes = 0xFF, restores pl->f170/f171 from
 * D_80118D48/D_80118D4C, Cd_enqueue_2(0, 1, 0), func_80042314(player) and step 0. */
void func_801139E8(StgGateRec *gate) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (gate->step) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            pl->kind = 3;
            pl->f09 = 1;
            pl->savedFix.x = 0x01040000;
            pl->savedFix.y = 0xFF9F0000;
            pl->savedFix.z = 0xF00000;
            pl->fBD |= 0x10;
            func_80030150(((PlSavedMotionArr *)pl)->savedFix.values, ((PlSavedMotionArr *)pl)->savedPos.values); /* PS1-layout: the whole vectors (three words, three halfwords) */
            /* the stores go x, z, y: the order y, z of the plain form changes two lines */
            pl->savedRot.x = 0;
            pl->savedRot.z = 0;
            pl->savedRot.y = -0x800;
            gate->step++;
        }
        break;
    case 1:
        gate->step++;
        Cd_enqueue_4_id(0x20010020);
        break;
    case 2:
        if (func_8001D878() != 0) {
            gate->wait = 5;
            gate->step++;
        }
        break;
    case 3:
        gate->wait--;
        if (gate->wait == 0) {
            gate->step++;
        }
        break;
    case 4:
        func_80017C30(3);
        func_80113958((StgHdlRec *)gate);
        gate->step++;
        /* fallthrough */
    case 5:
        if (D_80098A72 == 0 && (*PS1_P(u8, gate->fA4) == 0xFF || func_8001DE84() != 0)) {
            func_80017C30(0xA);
            func_8001DA8C(0x21);
            gate->step = 0xA;
        }
        /* fallthrough */
    case 10:
        func_801139A8((StgHdlRec *)gate);
        func_8001EC0C();
        func_8001F070();
        if (gate->step == 0xA && D_80098A72 == 0) {
            D_800C356C = 2;
            D_800C356E = 0x12;
            D_800C356F = 0;
            D_800C3560[0] = 0;
            D_800C3562[0] = 0;
            D_800C3564[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            gate->f00 = 0;
            *(u8 *)D_800C3571 = 0xFF; /* u8 store: an s8 store of 0xFF would load -1 */
            *(u8 *)D_800C3570 = 0xFF;
            pl->f170 = D_80118D48;
            pl->f171 = D_80118D4C;
            Cd_enqueue_2(0, 1, 0);
            func_80042314(D_800B51B0);
            gate->step = 0;
        }
        break;
    }
}

extern u32 D_801189D4[];

/* Runs the state handler of a stage record: calls the function that the table D_801189D4 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80113C58(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_801189D4[obj->f08])(obj);
}

extern u32 D_801188C4[];
extern u8 D_800AD168[]; /* main's image-word table */
s32 func_80113F8C(StgAnim *a);

/* Starts the animation script of an st13 object: script and entry are loaded from D_801188C4[script_id], the tick counters are reset, the current image address
 * comes from the first command and the image table D_800AD168; if func_80113F8C says the script is already over, the object is freed (func_800319F4). Sets f08 to 1.
 * Argument: the object record. No return value. */
void func_80113C94(StgRec *obj) {
    StgAnimCmd *cur, *first;
    ((StgAnim *)obj)->script = ((StgAnim *)obj)->entry = D_801188C4[((StgAnim *)obj)->script_id];
    cur = PS1_P(StgAnimCmd, ((StgAnim *)obj)->entry);
    ((StgAnim *)obj)->entry_ticks = cur->dur;
    first = PS1_P(StgAnimCmd, ((StgAnim *)obj)->script);
    ((StgAnim *)obj)->ticks_shown = 0;
    ((StgAnim *)obj)->cur_image = PS1_A(D_800AD168) + (first->lo + ((u32)first->hi << 8)) * 2;
    if (func_80113F8C((StgAnim *)obj)) {
        func_800319F4((u8 *)obj);
    }
    ((StgAnim *)obj)->f08 = 1;
}

void func_80113D98(StgAnim *);
/* Increments f0D; when f0C < (s8)f0D, calls func_80113F8C(rec) and, if it is nonzero,
 * func_800319F4(rec). Always then calls func_80113D98(rec). */
void func_80113D30(StgRec *rec) {
    rec->f0D++;
    if (rec->f0C < (s8)rec->f0D) {
        if (func_80113F8C((StgAnim *)rec)) {
            func_800319F4((u8 *)rec);
        }
    }
    func_80113D98((StgAnim *)rec);
}

extern u16 D_80118930[];
extern u16 D_80118934[];
extern u16 D_80118932[];
/* The sibling of func_80119580 on the D_8011D10C scripts: the table entry is {u16 palette slot, u16 colour count, u16 fade flag}; with the flag
 * it fades that many colours from the previous frame's palette to the current one by ticks_shown of entry_ticks, else it copies the previous
 * colours once (count / 16 words).
 * The same function as st00's Stg_anim_palette_step (identical asm: tools/families.py). */
void func_80113D98(StgAnim *a) {
    /* unused frame slot shared with the sibling Stg_anim_palette_step functions in st08, st0b (text_8010A110.c), st0d, st14, st15, st16, st17, st1a and st1d:
     * the same 48 B frame in the built objects, ra saved at sp+40 and nothing else live in it (no register saves, no spills), so the original frame
     * is 0x10 bytes larger than the live locals need (kept for the match) */
    s32 pad[4];
    s32 base = D_80118930[a->script_id * 3];
    s32 fade = D_80118934[a->script_id * 3];
    s32 n = D_80118932[a->script_id * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->ticks_shown; /* read in the loop: one local for this read and the one after the loop gives 39 differing lines (500 -> 496 B) */
            s32 p = PS1_P(u16, a->prev_image)[i];
            s32 q = PS1_P(u16, a->cur_image)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->entry_ticks;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            /* shifted as u32 (the interpolated channel can go negative, and a signed << of that is UB); the (s32) on the green term keeps the ~0x7FFF OR signed: all-u32 changes the constant's hoist (26 differing lines, 496 B), the cast on both terms 20 */
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((s32)((u32)g << 5) | ~0x7FFF) | ((u32)bl << 10);
        }
        return;
    }
    if (a->ticks_shown == 0) {
        func_800176DC(PS1_P(u8, a->prev_image), D_800AD168 + base * 2, n / 16);
    }
}

/* Anim step. prev_image = cur_image. With the current command's ctl byte (s8) negative: -1
 * returns -1 when entry_ticks == ticks_shown (else the entry is kept); any other negative value
 * sets entry = script + (ctl & 0x7F) * 4. Non-negative ctl advances entry by 4. Then, unless it
 * returned, reloads from the entry: entry_ticks = dur, ticks_shown = 0, cur_image = D_800AD168 +
 * (lo + (hi << 8)) * 2, and returns 0. */
s32 func_80113F8C(StgAnim *a) {
    StgAnimCmd *c;
    s8 ctl; /* s8: an s32 gives 9 differing lines (180 -> 172 B) */
    c = PS1_P(StgAnimCmd, a->entry);
    a->prev_image = a->cur_image;
    ctl = c->ctl;
    if (ctl < 0) {
        if (ctl == -1) {
            if (a->entry_ticks == a->ticks_shown) {
                return -1;
            }
        } else {
            a->entry = a->script + (ctl & 0x7F) * 4;
        }
    } else {
        a->entry = a->entry + 4;
    }
    c = PS1_P(StgAnimCmd, a->entry);
    a->entry_ticks = c->dur;
    a->ticks_shown = 0;
    a->cur_image = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

extern u32 D_80118ABC[];

/* Calls the function whose address is word f08 of the table D_80118ABC[f03] (a PS1 address),
 * with the record. */
void func_80114040(ObjHdr *o) {
    StgRec *r = (StgRec *)o;

    PS1_FN(StgFn, PS1_P(u32, D_80118ABC[r->f03])[r->f08])(r);
}

extern s32 D_801189DC[];
extern u32 D_80118A98[];

/* Initial phase of an st13 object (reached through the table D_80118ABC[f03][f08]): looks up a node with func_8003AC24 for D_801189DC[f03] and stores it in f20; with none the object
 * is freed (func_800319F4). Otherwise sets f0C by kind f03 (0 -> 0, 2 -> 3, else 1), clears f0D, takes f0E from the first byte of D_80118A98[f0C] and moves to the next phase (f08++).
 * Argument: the object record. No return value. */
void func_80114088(StgRec *obj) {
    s32 node;

    node = func_8003AC24(D_801189DC[obj->f03]);
    obj->f20 = node;
    if (node == 0) {
        func_800319F4((u8 *)obj);
        return;
    }
    if (obj->f03 == 0) {
        obj->f0C = 0;
    } else if (obj->f03 == 2) {
        obj->f0C = 3;
    } else {
        obj->f0C = 1;
    }
    obj->f0D = 0;
    obj->f0E = *PS1_P(u8, D_80118A98[obj->f0C]);
    obj->f08++;
}

/* When Sce_flag_test(0x60D) is nonzero: sets f09 = 0 and increments f08. */
void func_80114138(StgRec *rec) {
    if (Sce_flag_test(0x60DU) != 0) {
        rec->f09 = 0;
        rec->f08 =  (rec->f08 + 1);
    }
}
