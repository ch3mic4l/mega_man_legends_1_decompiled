#include "common.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "playerpos.h"
#include "plwork.h"
void func_80101E68(s32);
s32 func_8001A050(s32 id, StgPos *pos);
void func_8001EC0C(void);
void func_8001F070(void);
s16 func_80104A74(StgRec *, s32);
void Moji_work_stop_all(void);
s32 func_80053A08(s32, s32);
extern s8 D_800C1B10;
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_8010A570[];
extern u8 D_8010A6F0[];
extern u8 D_8010A6F4[];
extern u8 D_8010A7A8[];
extern u8 D_8010A7AC[];
extern u8 D_8010A808[];
void func_80100200(void);
s32 Sce_flag_test(u32 arg0);
void func_8001E4C4(u8 *arg0, u8 *arg1);
extern u32 D_8010AF44;
extern StgEnt8 D_8010AF4C[];
extern s8 D_800C1B62[];
extern s32 D_800989FC;
void func_8010044C(void);
extern s8 D_800C1B61[];
extern u32 D_8010AEEC[];
extern u32 D_8010AF2C[];
extern u8 D_800989F8[];
typedef s32 StgFnR(StgRec *);
void func_801004F4(void);
void func_8010207C(s8);
void func_80100890(StgRec *arg0);
void func_80100948(StgRec *arg0);
void func_8010098C(StgRec *arg0);
void func_801009D0(StgRec *arg0);
void func_80100A14(StgRec *arg0);
void func_80100A58(StgRec *arg0);
void func_80100A9C(StgRec *arg0);
void func_80100AE0(StgRec *arg0);
void func_80100AFC(StgRec *arg0);
void func_80100B40(StgRec *arg0);
void func_80100B84(StgRec *arg0);
void func_80100BC8(StgRec *arg0);
void func_80100C0C(StgRec *arg0);
void func_80100C50(StgRec *arg0);
void func_80100C94(StgRec *arg0);
void func_80100CD8(StgRec *arg0);
void func_80100D1C(StgRec *arg0);
void func_80100D68(StgRec *arg0);
void func_80100DAC(StgRec *arg0);
void func_80100DF0(StgRec *arg0);
void func_80100E34(StgRec *arg0);
void func_80100E78(StgRec *arg0);
void func_80100EBC(StgRec *arg0);
void func_80100F4C(StgRec *arg0);
void func_80100F90(StgRec *arg0);
void func_80100FD4(StgRec *arg0);
void func_80101018(StgRec *arg0);
void func_8010105C(StgRec *arg0);
void func_801010EC(StgRec *arg0);
void func_80101130(StgRec *arg0);
void func_80101174(StgRec *arg0);
void func_801011B8(StgRec *arg0);
void func_801011FC(StgRec *arg0);
void func_80101240(StgRec *arg0);
void func_80101284(StgRec *arg0);
void func_801012C8(StgRec *arg0);
void func_8010130C(StgRec *arg0);
void func_80101350(StgRec *arg0);
void func_80101394(StgRec *arg0);
void func_801013D8(StgRec *arg0);
void func_8010141C(StgRec *arg0);
void func_80101460(StgRec *arg0);
void func_801014A4(StgRec *arg0);
void func_801014E8(StgRec *arg0);
void func_8001DA8C(u32 n);
void func_8010207C(s8 arg0);
void func_8010152C(StgRec *arg0);
void func_80101588(StgRec *arg0);
void func_801015CC(StgRec *arg0);
void func_80101610(StgRec *arg0);
void func_80101654(StgRec *arg0);
void func_80101698(StgRec *arg0);
void func_801016DC(StgRec *arg0);
void func_80101738(StgRec *arg0);
void func_8010177C(StgRec *arg0);
void func_801017C0(StgRec *arg0);
void func_80101804(StgRec *arg0);
void func_80101848(StgRec *arg0);
void func_8010188C(StgRec *arg0);
void func_801018E8(StgRec *arg0);
void func_8010192C(StgRec *arg0);
void func_80101970(StgRec *arg0);
void func_801019B4(StgRec *arg0);
void func_801019F8(StgRec *arg0);
void func_80101A3C(StgRec *arg0);
void func_80101A80(StgRec *arg0);
s32 func_80101AC4(StgRec *h);
s32 func_80101B24(StgRec *h);
extern u32 D_8010AFC0[];
void func_80101B44(StgRec *arg0);
void func_80101E40(void);
s32 func_8002FE74(u32 arg0);
extern s32 D_8010AFBC;
extern u32 D_80111D98[];
extern u32 D_8010C73C[];
void func_8010215C(ObjHdr *h);
void func_80102514(StgRec *arg0);
extern u32 D_8010C76C[];
void func_80102534(StgRec *arg0);
extern u8 D_8010C77C[][16];
s32 func_80104A24(s32);
void func_80102570(StgRec *arg0);
s32 func_80104984(s32);
void func_801025E0(StgRec *arg0);
void func_80102654(StgRec *arg0);
void func_801026BC(StgRec *arg0);
extern u32 D_8010C7BC[];
void func_801026D8(StgRec *arg0);
void func_80102714(StgRec *arg0);
extern u8 D_8010C828[][16];
extern u8 D_8010C7E8[];
s32 func_80104A34(u8);
extern u8 D_8010C848[];
void func_8010276C(StgRec *arg0);
u8 func_80104AC4(StgRec *, s32, s32);
void func_801028D0(StgRec *arg0);
void func_801029B4(StgRec *arg0);
s32 func_80031D5C(s32, s32, s32);
void func_801029DC(StgRec *arg0);
void func_80102A58(StgRec *arg0);
void func_80102AD4(StgRec *arg0);
void func_80102B38(StgRec *arg0);
void func_80102C20(StgRec *arg0);
void func_80102CDC(StgRec *arg0);
void func_80102D80(StgRec *arg0);
extern u32 D_8010C858[];
void func_80102DC4(StgRec *arg0);
void func_80102E00(StgRec *arg0);
extern u8 D_8010C884[][16];
extern u8 D_8010C874[];
void func_80102E34(StgRec *arg0);
void func_801032A4(StgRec *arg0);
void func_801032CC(StgRec *arg0);
void func_80103374(StgRec *arg0);
extern u32 D_8010C8B4[];
void func_80103400(StgRec *arg0);
void func_8010343C(StgRec *arg0);
void func_80103860(StgRec *arg0);
void func_80103888(StgRec *arg0);
void func_80103930(StgRec *arg0);
void func_80103994(StgRec *arg0);
extern u32 D_8010C920[];
void func_801039E4(StgRec *arg0);
void func_80063BC8(s32, s32, s32, s32);
void func_80103A20(StgRec *arg0);
extern u32 D_80098A58;
extern s8 D_800987B0[];
void func_80103B0C(StgRec *arg0);
void func_80103BE0(StgRec *arg0);
u8 func_80103C84(StgRec *);
void func_80103D08(StgRec *arg0);
extern u32 D_8010C930[];
void func_80103DCC(StgRec *arg0);
void func_80103E08(StgRec *arg0);
void func_80103EF4(StgRec *arg0);
void func_80103FC8(StgRec *arg0);
extern u32 D_8010C93C[];
void func_8010408C(StgRec *arg0);
void func_801040C8(StgRec *arg0);
void func_8010421C(StgRec *arg0);
void func_8010426C(StgRec *arg0);
extern u32 D_8010C954[];
void func_801042D0(StgRec *arg0);
u32 func_8003A13C(void);
void func_8010446C(StgRec *arg0);
s32 Camera_move_end_scene_restore(void);
void func_801044F4(StgRec *arg0);
void func_801045AC(StgRec *arg0);
extern u8 D_800B51B9;
extern u8 D_800B51BA;
void func_80104604(StgRec *arg0);
extern u32 D_8010C968[];
void func_801046D8(StgRec *arg0);
void func_80104714(StgRec *arg0);
void func_801047FC(StgRec *arg0);
void func_8010487C(StgRec *arg0);
extern u32 D_800B5334;
void func_8010491C(StgRec *arg0);
s32 func_80104984(s32 arg0);
s32 func_80104A24(s32 arg0);
s32 func_80104A34(u8 arg0);
extern u8 D_8010C6C0[];
s16 func_80104A74(StgRec *arg0, s32 arg1);
extern u32 D_8010C974[];
void func_80104B6C(ObjHdr *h);
void func_8002C8CC(u8 *actor, s32 flags8, s32 div64, s32 top2);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_80051B68(u8 *, s32, s32, u32);
extern u32 D_8010C980[];
void func_80104CB8(StgRec *arg0);
void func_80104E08(StgRec *arg0);
extern u32 D_8010C9AC[];
void func_80105474(ObjHdr *h);
void func_80105794(StgRec *arg0);
extern u32 D_8010CA4C[];
s32 func_80107850(StgRec *arg0);
void func_80106B28(StgRec *arg0);
void func_80106BCC(StgRec *arg0);
void func_80106BEC(StgRec *arg0);
void func_80106E84(StgRec *arg0);
extern u32 D_8010CAAC[];
void func_80107CB8(ObjHdr *obj);
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
extern u32 D_8010CAB8[];
void func_80107EB0(StgRec *arg0);
void func_80107F60(StgRec *arg0);
extern u32 D_8010CBB8[];
void func_801089B8(ObjHdr *arg0);
void func_80108FD0(StgRec *arg0);
void func_80108FD8(StgRec *arg0);
extern u32 D_80111C84[];
void func_80108FE0(ObjHdr *arg0);
extern u32 D_80111C90[];
void func_801090CC(StgRec *arg0);
void func_80031A4C(u8 *);
void func_8010919C(StgRec *arg0);
extern u32 D_80111C9C[];
void func_80109218(StgRec *arg0);
extern s16 D_80111CB4[8];

/* Step handler (a state machine on the byte `state`, cases 0 to 3 fall through to the next) of a turning object: state 0 starts
 * the sound 0x13C at its position unless f0D is 1, and sets the target heading f0F to f0B + 0x10 (one eighth of a turn, 6 bits);
 * state 1 does nothing but step on; state 2 turns f0B a step at a time (rebuilding the matrix at 0x18 as func_80109754 does)
 * until it reaches f0F, then steps on after one more pass; state 3 posts f0E through func_80063BC8 when f0D is 1 and f0E is
 * not -1; state 4 waits for bit 27 of D_80098A58 to clear, then resets f09, the state and the word at 0x48. */
void func_801094D8(StgRec *obj) {
    MATRIX *rot;
    s32 idx;

    switch (obj->state) {
    case 0:
        if (obj->f0D != 1) {
            func_8001A050(0x13C, &obj->f38);
        }
        obj->f0F = (obj->f0B + 0x10) & 0x3F;
        obj->state++;
    case 1:
        obj->state = obj->state + 1;
    case 2:
        if ((s8)obj->f0F != obj->f0B) {
            *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
            *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
            idx = obj->f0B & 7;
            rot = (MATRIX *)((u8 *)obj + 0x18); /* PS1-layout */
            RotMatrixZ(D_80111CB4[idx] >> 2, rot);
            RotMatrixY((u32)obj->f0B << 6, rot);
            obj->f0B = (obj->f0B + 1) & 0x3F;
        } else if (obj->state == 2) {
            obj->state = obj->state + 1;
        }
        break;
    case 3:
        if (obj->f0D == 1 && (s8)obj->f0E != -1) {
            func_80063BC8((s32)PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
        }
        obj->state = obj->state + 1;
        break;
    case 4:
        if (!(D_80098A58 & 0x08000000)) {
            obj->f09 = 0;
            obj->state = 0;
            *(u32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout */
        }
        break;
    }
}

u8 *func_80031734(void);
void func_8002F9C4(u8 *arg0, u8 *arg1);
/* func_80031734() gives a new record; only if it is non-null (on failure obj is left unchanged and nothing below runs): f03 = 2, f00 and f02 copied from obj, f38 = obj's f38 with y - 0x50, f09 = f0B = 0, word at +0x44 = PS1 address of obj,
 * func_8002F9C4 on it. Then, also only on success, obj: f03 = 1, func_8002F9C4, matrix at +0x18 = identity, RotMatrixY(f0F * 64), f09 = 0. */
#ifdef NON_MATCHING
void func_8010967C(StgRec *obj) {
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
        /* PS1-layout: record views use the explicit byte offsets below. */
        func_8002F9C4((u8 *)child, (u8 *)child + 3);
        obj->f03 = 1;
        /* PS1-layout: record views use the explicit byte offsets below. */
        func_8002F9C4((u8 *)obj, (u8 *)obj + 3);
        *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
        /* PS1-layout: record views use the explicit byte offsets below. */
        *(u32 *)((u8 *)obj + 0x1C) = 0;
        /* PS1-layout: record views use the explicit byte offsets below. */
        *(u32 *)((u8 *)obj + 0x20) = 0x1000;
        /* PS1-layout: record views use the explicit byte offsets below. */
        *(u32 *)((u8 *)obj + 0x24) = 0;
        /* PS1-layout: record views use the explicit byte offsets below. */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000;
        /* PS1-layout: record views use the explicit byte offsets below. */
        *(u32 *)((u8 *)obj + 0x2C) = 0;
        /* PS1-layout: record views use the explicit byte offsets below. */
        *(u32 *)((u8 *)obj + 0x30) = 0;
        /* PS1-layout: record views use the explicit byte offsets below. */
        *(u32 *)((u8 *)obj + 0x34) = 0;
        /* PS1-layout: record views use the explicit byte offsets below. */
        RotMatrixY(((s32)*(s8 *)((u8 *)obj + 0xF)) * 64, (MATRIX *)((u8 *)obj + 0x18));
        obj->f09 = 0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st04/nonmatchings/text_801094D8", func_8010967C);
#endif


/* Rebuilds the object's matrix at 0x18: identity, rolled by the table angle of f0B & 7 (quarter units), then turned by f0B * 64 around Y. */
void func_80109754(StgRec *obj) {
    /* raw word stores for the identity matrix, as in the original (sw of 0x1000 / 0): typed halfword stores would emit sh stores */
    *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
    *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
    RotMatrixZ(D_80111CB4[obj->f0B & 7] >> 2, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
    RotMatrixY((u32)obj->f0B << 6, (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
}

void func_80109A60(StgRec *arg0);

/* Step of a pickup rising out of its holder (st0d's func_8010A7D4): the holder record is at 0x44. Step 0 starts the 16.16
 * height at 0x48 from f38.y with an upward speed 0x200000 at 0x4C; step 1 lets the holder know (func_80109A60) when its
 * f0C word says 0x1001xx; step 2 moves the pickup up under gravity (0x40000 per frame) while spinning it (matrix at 0x18: Z
 * tilt from D_80111CB4 by the holder's heading, Y by f0F) until it falls below the holder's top (f38.y - 0x50), when the
 * holder is reset to state 1 with a fresh matrix of its own heading and this record is freed (func_80031A4C). */
void func_801097E0(StgRec *obj) {
    StgRec *holder = PS1_P(StgRec, *(u32 *)((u8 *)obj + 0x44)); /* PS1-layout: the holder record's address at 0x44 */
    s32 top;
    /* NEEDED (formlint): local `y`: u16 -> u32: 15 differing lines, size 504 -> 496 B. */
    /* NEEDED (formlint): local `y`: u16 -> s32: 15 differing lines, size 504 -> 496 B. */
    u16 y; /* the new height's halfword, kept narrow: a u32 or s32 local changes 15 lines (8 bytes shorter) */

    switch (obj->f09) {
    case 0:
        *(s32 *)((u8 *)obj + 0x4C) = 0x200000; /* PS1-layout: the 16.16 speed at 0x4C */
        obj->f09 = 1;
        *(s32 *)((u8 *)obj + 0x48) = (s32)((u32)obj->f38.y << 0x10); /* PS1-layout: the 16.16 height at 0x48 */
        /* fallthrough */
    case 1:
        if ((*(u32 *)((u8 *)holder + 0xC) & 0xFFFF00) == 0x100100) { /* PS1-layout: the word over f0C..f0F */
            func_80109A60(holder);
        }
        obj->f09 = obj->f09 + 1;
        /* fallthrough */
    case 2:
        /* NEEDED (formlint): cast `(s16)` removed: 17 differing lines, size 504 -> 496 B. */
        top = (s16)(holder->f38.y - 0x50); /* the halfword wrap of the subtraction is kept: without the cast 17 lines change */
        *(s32 *)((u8 *)obj + 0x48) = *(s32 *)((u8 *)obj + 0x48) - *(s32 *)((u8 *)obj + 0x4C); /* PS1-layout: height and speed words */
        y = obj->f4A;
        obj->f38.y = y;
        *(s32 *)((u8 *)obj + 0x4C) = *(s32 *)((u8 *)obj + 0x4C) + 0xFFFC0000; /* PS1-layout: the speed word */
        /* NEEDED (formlint): cast `(s16)` removed (expression): 15 differing lines, size 504 -> 496 B. */
        if (top < (s16)y) {
            holder->f03 = 0;
            holder->f08 = 1;
            holder->f09 = 0;
            *(s32 *)((u8 *)holder + 0x48) = 0; /* PS1-layout: the holder's words at 0x48 and 0x4C */
            *(s32 *)((u8 *)holder + 0x4C) = 0; /* PS1-layout */
            func_8002F9C4((u8 *)holder, (u8 *)holder + 3); /* PS1-layout: the record and its byte at 3 */
            /* identity matrix written word by word, as the original does */
            *(u32 *)((u8 *)holder + 0x18) = 0x1000; /* PS1-layout: matrix view at +0x18 (8 words) */
            *(u32 *)((u8 *)holder + 0x1C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x20) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x24) = 0; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x28) = 0x1000; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x2C) = 0; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x30) = 0; /* PS1-layout */
            *(u32 *)((u8 *)holder + 0x34) = 0; /* PS1-layout */
            RotMatrixX(0, (MATRIX *)((u8 *)holder + 0x18)); /* PS1-layout */
            RotMatrixY((u32)holder->f0B << 6, (MATRIX *)((u8 *)holder + 0x18)); /* PS1-layout */
            RotMatrixZ(0, (MATRIX *)((u8 *)holder + 0x18)); /* PS1-layout */
            func_80031A4C((u8 *)obj);
            return;
        }
        *(u32 *)((u8 *)obj + 0x18) = 0x1000; /* PS1-layout: matrix view at +0x18 (8 words) */
        *(u32 *)((u8 *)obj + 0x1C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x20) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x24) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x28) = 0x1000; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x2C) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x30) = 0; /* PS1-layout */
        *(u32 *)((u8 *)obj + 0x34) = 0; /* PS1-layout */
        RotMatrixZ(D_80111CB4[holder->f0B & 7], (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        RotMatrixY((s32)((u32)(s8)obj->f0F << 6), (MATRIX *)((u8 *)obj + 0x18)); /* PS1-layout */
        holder->f0B = holder->f0B + 1;
        return;
    }
}

/* Returns 1 when the word at +0xC & 0xFFFF00 is not 0x100100, the word at +0x44 is 0 or its Sce_flag_test is non-zero, Sce_flag_test(f0C + 0x400) is zero and f0E is not -1; else 0. */
s32 func_801099D8(StgRec *obj) {
    u32 event_flag;

    event_flag = *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */;
    if ((*(u32 *)((u8 *)obj + 0xC) /* PS1-layout */ & 0xFFFF00) != 0x100100) {
        if (event_flag == 0 || Sce_flag_test(event_flag) != 0) {
            if (Sce_flag_test((s8)obj->f0C + 0x400) == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 3 differing lines, size 136 -> 128 B. */
                if ((s8)obj->f0E != -1) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

u8 *func_80031418(void);
/* Three times (i = 0..2): a record from func_80031418; if non-null: f00 = 1, f02 = 0x10, f04 = 1, pos = obj's f38, f56 = i * 0x600, f1C/f20/f24 = pos.x/y/z << 16. */
void func_80109A60(StgRec *obj) {
    s32 spawn_index;
    StgRec *child;

    spawn_index = 0;
    do {
        child = (StgRec *)func_80031418();
        if (child != NULL) {
            child->f00 = 1;
            child->f02 = 0x10;
            child->f04 = 1;
            child->pos = obj->f38;
            /* NEEDED (formlint): mask `& 0xFF` removed (expression): 36 differing lines, size 200 -> 196 B. */
            child->f56 = (s16) ((spawn_index & 0xFF) * 0x600);
            child->f1C = (s32)((u32)child->pos.x << 16);
            child->f20 = (s32)((u32)child->pos.y << 16);
            child->f24 = (s32)((u32)child->pos.z << 16);
        }
        spawn_index += 1;
    /* NEEDED (formlint): mask `& 0xFF` removed (expression): 2 differing lines, size 200 -> 196 B. */
    } while ((u32) (spawn_index & 0xFF) < 3U);
}

extern u32 D_80111CC4[];

/* func_80051B68(rec, 7, 0, 0); calls D_80111CC4[f08]; copies 8 bytes from +0x38 with y -= 0x2D; func_800341BC(tmp, 0x32, 0, 0x8000, f01, rec + 0x48, 0x04000000, 0, 0x80); clears the word at +0x48. */
void func_80109B28(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    union {
        StgPos p;
        Bytes8 b;
    } tmp;

    func_80051B68((u8 *)obj, 7, 0, 0);
    PS1_FN(StgFn, D_80111CC4[obj->f08])(obj);
    tmp.b = *(Bytes8 *)((u8 *)obj + 0x38); /* PS1-layout: the position at 0x38 and the 2 bytes after it */
    tmp.p.y -= 0x2D;
    /* PS1-layout: record views use the explicit byte offsets below. */
    func_800341BC((u8 *)&tmp, 0x32, 0, 0x8000, *(u8 *)((u8 *)obj + 1), (u8 *)obj + 0x48, 0x04000000, 0, 0x80);
    /* PS1-layout: record views use the explicit byte offsets below. */
    *(u32 *)((u8 *)obj + 0x48) = 0;
}

extern u8 D_80111CD4[];

/* Starts the object: moves the halfword at 0x3E into the word at 0x44, marks f00 with 6, registers it, sets its matrix at 0x18 to an identity turned by f0F * 0x400 around Y, grey colour, the data at D_80111CD4 and advances f08. */
void func_80109BE8(StgRec *obj) {
    s32 saved;
    /* unused frame slot shared with the sibling functions func_8010901C (in this unit): the same 40 B frame, registers saved at sp+32/36, unused local area sp+16..31 */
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
    obj->f10 = (s32)PS1_A(D_80111CD4);
    *(s32 *)((u8 *)obj + 0x48) = 0; /* PS1-layout */
    *(s32 *)((u8 *)obj + 0x4C) = 0; /* PS1-layout */
    obj->f08++;
}

/* PS1-layout: the word at +0x48 spans f48 and f4A */
#define W48(r) (*(s32 *)((u8 *)(r) + 0x48))
/* Adds 1 to f08 when the word D_800B5334 equals the record's own address. Then, in either case,
 * sets f08 = 3 when the signed word at +0x48 is negative. */
void func_80109C8C(StgRec *obj) {
    if (D_800B5334 == PS1_A(obj)) {
        obj->f08 = obj->f08 + 1;
    }
    if (W48(obj) < 0) {
        obj->f08 = 3;
    }
}

s32 func_80042238(u8 *rec);
void func_80042314(u8 *rec);
void func_8005C150(s32 kind, u32 mode, u32 arg, s32 slot);
s32 func_80109F34(StgRec *arg0);

/* Pickup collection step (st05's func_801297BC): step 0 waits for func_80042238 on the player, then puts the player in kind 3 (f448
 * 0x30, the word at 0xC cleared); step 1 opens the item message (func_8005C150: a money amount when f0D has bit 7, else the item
 * byte f0E, else mode 2) and sets flag 0x400 + f0C, or posts f0E through func_80063BC8 when f0D is 0; step 2 waits for bit 27 of
 * D_80098A58 to clear, releases the player (func_80042314, f184 cleared, flag 2) and restarts the record at state 1. */
void func_80109CCC(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    /* NEEDED (formlint): local `v`: s8 -> s32: 25 differing lines, size 492 -> 488 B. */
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
        /* NEEDED (formlint): mask `& 0xFF` removed: 11 differing lines, size 492 -> 488 B. */
        if (func_80109F34(obj) & 0xFF) {
            v = obj->f0D;
            if (v == 0) {
                /* NEEDED (formlint): cast `(s8)` removed (expression): 1 differing line. */
                func_80063BC8((s32)PS1_A(&obj->f38), 2, 0, (s8)obj->f0E);
            } else if (v != 1) {
                if (v & 0x80) {
                    n = ((u32)(v & 0x7F) << 8) | obj->f0E;
                    scaled = n * 10; /* a separate statement: (n * 10) / 10 in one expression folds to n */
                    func_8005C150(1, 1, scaled / 10, 0);
                    func_8001DA8C(obj->f0C + 0x400);
                /* NEEDED (formlint): cast `(s8)` removed (expression): 51 differing lines, size 492 -> 472 B. */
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

/* Allocates a record with func_80031618; if non-null: f00 = 5, f02 = 0x80, f03 = 0x41, f38 = this f38 with y - 0x28, and then releases this record with func_80031A4C. When the allocation fails (null), nothing happens and this record stays in place. */
void func_80109EB8(StgRec *obj) {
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

/* Can obj act: its flag word f44 (if set) tests true, its scene flag 0x400 + f0C is clear and f0E is not -1. */
s32 func_80109F34(StgRec *obj) {
    u32 flag;

    flag = *(u32 *)((u8 *)obj + 0x44) /* PS1-layout */;
    if (flag == 0 || Sce_flag_test(flag) != 0) {
        if (Sce_flag_test(obj->f0C + 0x400) == 0) {
            /* NEEDED (formlint): cast `(s8)` removed (expression): 5 differing lines, size 108 -> 92 B. */
            if ((s8)obj->f0E != -1) {
                return 1;
            }
        }
    }
    return 0;
}

extern u32 D_80111D14[];

/* Runs the state handler of a stage record: calls the function that the table D_80111D14 holds at the record's state byte f08 (offset 0x08), with the record as its argument. */
void func_80109FA0(ObjHdr *hdr) {
    StgRec *obj = (StgRec *)hdr;
    PS1_FN(StgFn, D_80111D14[obj->f08])(obj);
}

/* f08 = 1. */
void func_80109FDC(StgRec *obj) {
    obj->f08 = 1;
}

extern u8 D_800987B5;
extern u8 D_80111CE0[];

/* When D_800987B0[0] != 0 and D_800987B5 < 0x10: f0C = D_80111CE0[D_800987B5]; if that is non-zero: f08 = 2, f09 = 0, f0F = 0. */
void func_80109FE8(StgRec *obj) {
    u8 selection;

    if ((D_800987B0[0] != 0) && (D_800987B5 < 0x10U)) {
        selection = D_80111CE0[D_800987B5];
        obj->f0C = selection;
        if (selection != 0) {
            obj->f08 = 2;
            obj->f09 = 0;
            obj->f0F = 0;
        }
    }
}
