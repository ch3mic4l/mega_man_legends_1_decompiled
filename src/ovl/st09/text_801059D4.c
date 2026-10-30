/* DATA-OK: decompiled overlay code, not a data dump. The hex literals are record offsets, flag masks and instruction immediates read from the asm; the 1,024-literal limit is passed only because the file is long (1,200+ lines of code). */
#include "common.h"
#include "gamehelpers.h"
#include "nearobj.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "psyq/libgte.h"
#include "plwork.h"
#include "psyq/libgpu.h"
#include "stgmove.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "stgturn.h"
#include "bearing.h"
typedef struct {
    u8 b[8];
} Bytes8; /* unaligned-capable 8-byte copy unit */
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);
void func_80032488(void *rec);
void func_8002C8CC(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_8010BCC8(StgRec *arg0);
void func_8001EC0C(void);
void func_8001F070(void);
void func_80031988(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_8002F9C4(u8 *, u8 *);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
extern u8 D_8011CCBC[];
extern u8 D_8011CDCC[];
extern u8 D_8011CDD8[];
extern u8 D_8011CE28[];
extern u8 D_8011CE68[];
extern u8 D_8011CEF0[];
void func_80100330(void);
extern s32 D_800989FC;
void func_801005F4(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_8011DD20[];
extern u8 D_800989F8[];
void func_8010061C(void);
void func_8010071C(StgRec *arg0);
extern u32 D_8011DD64[];
void func_8010074C(StgRec *arg0);
void func_80100AF8(void);
s32 func_8002FE74(u32 arg0);
extern s32 D_8011DD60;
extern u32 D_8011EA60[];
void func_80100D14(s8 arg0);
void func_80103A48(u8 *arg0);
extern u8 D_8011DEA4[];
s32 func_80105190(StgRec *arg0);
extern u32 D_8011DEBC[];
extern u8 D_8011E948[];
extern u8 D_8011E949[];
s32 func_8003648C(void *, u8 *);
void func_80047148(void *, void *);
s32 func_80106C44(StgRec *arg0);
s32 func_80106D1C(StgRec *arg0);

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
typedef struct { u32 w0, w4; } Stg09Obj; /* the 8 bytes func_800341BC reads and ORs at the object address it is handed (its f + 4 word) */
PS1_LAYOUT(Stg09Obj, 8);

/* The tail of the record from +0x348 as the actor slots of this file see it (PS1-layout, offsets from 0x348): the StgSub flags and countdown at the
 * start, a countdown halfword at +0xA, the 8 bytes at +0xC and the object at +0x14 that the effect func_800341BC is started on, a countdown at +0x36
 * and a halfword at +0x44. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 f2;          /* 0x02 */
    u8 cnt;         /* 0x03 */
    s16 f4;         /* 0x04 */
    s16 f6;         /* 0x06 */
    u16 f8;         /* 0x08 */
    s16 fA;         /* 0x0A */
    P8 fC;          /* 0x0C */
    Stg09Obj f14;   /* 0x14 */
    u8 pad1C[0x1A];
    s16 f36;        /* 0x36 */
    u8 pad38[0xC];
    s16 f44;        /* 0x44 */
} Stg09Tail;
PS1_LAYOUT(Stg09Tail, 0x48); /* 0x46 bytes seen, padded to the word */

void func_801059D4(StgRec *arg0) {
    Stg09Tail *s = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */

    if ((s->flags & 0x100) && func_8003648C((u8 *)arg0 + 0x36C /* PS1-layout */, (u8 *)arg0) != 0) {
        s->flags |= 0x10;
    } else {
        s->flags &= 0xFFEF;
    }
    if (s->flags & 2) {
        func_80106D1C(arg0);
    }
    if (s->flags & 0x40) {
        if (arg0->f09 >= 2 && arg0->f09 != 6 && (u32)arg0->f80 <= 0xAFC8) {
            arg0->f09 = 5;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
            s->flags &= 0xFF3F;
            D_8011E949[arg0->f0D * 2] = 0x96;
        }
    }
    if ((s->flags & 0x80) && D_8011E949[arg0->f0D * 2] != 0) {
        if (arg0->f09 >= 2) {
            arg0->f09 = 7;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
        }
        s->flags &= 0xFF7F;
    }
    PS1_FN(StgFn, D_8011DEBC[arg0->f09])(arg0);
    if (s->flags & 1) {
        switch (arg0->f09) {
        case 0:
            arg0->f09 = 1;
            break;
        case 1:
            if (s->flags & 0x10) {
                arg0->f09 = 7;
            } else {
                arg0->f09 = 0;
            }
            break;
        case 4:
        case 5:
        case 8:
            func_80047148(arg0, arg0->f180);
            func_80031824((u8 *)arg0);
            break;
        case 6:
        case 9:
            arg0->f09 = 7;
            break;
        default:
            if (D_8011E949[arg0->f0D * 2] != 0 || (s->flags & 0x10)) {
                arg0->f09 = 7;
            } else {
                func_80106C44(arg0);
            }
            break;
        }
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
        s->flags &= 0xFFFE;
    }
    if (s->fA != 0) {
        s->fA -= 1;
    }
    {
        u8 cur = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x0));
        s32 i = arg0->f0D * 2;

        if (D_8011E948[i] != cur && D_8011E949[i] != 0) {
            D_8011E948[i] = cur;
            i = arg0->f0D * 2; /* re-read after the byte store, and the load and the store each form the address: the compound -= 1 changes the code */
            D_8011E949[i] = D_8011E949[i] - 1;
        }
    }
    if (s->flags & 0x200) {
        if (s->f6++ & 3) {
            arg0->f108 = 5;
            arg0->f15E = 0x1F;
        } else {
            arg0->f108 = 6;
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80105D20(StgRec *rec) {
    func_80031824((u8 *)rec);
}

extern s16 D_8011DEF0[];
extern s8 D_8011DEF8[];

/* State machine on the sub-record at +0x348 (countdown in its f4). State 0: fAC = 0xB, countdown 0xB, sub flags mask 8 cleared, sound 0xBC at pos. State 1: counts down, then state 2 with countdown 4, the word at sub +0x38 = 0x1000, sub flags |= 0x20. State 2: pos.y += D_8011DEF8[count], the sub word +0x38 = D_8011DEF0[count]; at the end state 3, countdown 3, sound 0xBB. State 3: pos.y += 0x11 per frame, the sub word +0x38 -= 0x555; at the end state 4, f108 = 4, the sub word +0x38 = 1, countdown 0. State 4: when the countdown is negative, pos.y = func_80048E6C + 0x32, sub f44 = -0x32, sub flags |= 1. f20 is rebuilt from pos.y after each change. */
void func_80105D40(StgRec *arg0) {
    Stg09Tail *s0;

    s0 = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0xB;
        ((StgSubTail *)s0)->f8 = 0; /* PS1-layout; stored before f4 to keep the original store order */
        s0->f4 = 0xB;
        s0->flags &= 0xFFF7;
        func_8001A050(0xBC, &arg0->pos);
    case 1:
        s0->f4--;
        if (s0->f4 < 0) {
            arg0->state = 2;
            s0->f4 = 4;
            *(s32 *)((u8 *)s0 + 0x38) /* PS1-layout */ = 0x1000;
            s0->flags |= 0x20;
    case 2:
            s0->f4--;
            if (s0->f4 >= 0) {
                arg0->pos.y += D_8011DEF8[s0->f4];
                arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
                s0->f44 -= D_8011DEF8[s0->f4]; /* PS1-layout */
                *(s32 *)((u8 *)s0 + 0x38) /* PS1-layout */ = D_8011DEF0[s0->f4];
                return;
            }
            arg0->state = 3;
            s0->f4 = 3;
            func_8001A050(0xBB, &arg0->pos);
    case 3:
            s0->f4--;
            if (s0->f4 >= 0) {
                arg0->pos.y += 0x11;
                arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
                s0->f44 -= 0x11; /* PS1-layout */
                *(s32 *)((u8 *)s0 + 0x38) /* PS1-layout */ -= 0x555;
                return;
            }
            arg0->state = 4;
            arg0->f108 = 4;
            *(s32 *)((u8 *)s0 + 0x38) /* PS1-layout */ = 1;
            s0->f4 = 0;
    case 4:
            s0->f4--;
            if (s0->f4 < 0) {
                arg0->pos.y = func_80048E6C((u8 *)arg0) + 0x32; /* PS1-layout */
                arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
                s0->f44 = -0x32; /* PS1-layout */
                s0->flags |= 1;
            }
        }
    }
}

extern s16 D_8011DEFC[];
extern s8 D_8011DF04[];

/* State machine on the sub-record at +0x348. State 0: the sub flags = (flags & 0xFFF7) | 0x400; waits while D_8011E949[f0D * 2] is 0 and f80 > 0x20000; then state 1, f108 = 5, countdown 3, flags |= 0x100, func_80036470 on the area at sub +0x24, sound 0xBB. State 1: pos.y -= 0x11 per frame, the sub word +0x38 += 0x555; then state 2, f108 = 6, countdown 4, the word +0x38 = 0x1000. State 2: pos.y += D_8011DF04[count], the word +0x38 = D_8011DEFC[count]; then state 3 (countdown 5, waits). State 3 ends in state 4: countdown 0xB, fAC = 0, sound 0xBC, flags = (flags | 8) & 0xFBDF. State 4: f56 turned toward the player with func_80031BEC (step 0x80); then state 5, pos.y = func_80048E6C, countdown 0x3C. State 5: when the countdown is negative or flags mask 0x10 is set, flags = (flags | 1) & 0xFEFF. */
void func_80105F58(StgRec *arg0) {
    Stg09Tail *s0;

    s0 = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        ((StgSubTail *)s0)->f8 = 0; /* PS1-layout */
        s0->flags = (s0->flags & 0xFFF7) | 0x400;
        if (D_8011E949[arg0->f0D * 2] == 0 && (u32)arg0->f80 > 0x20000) {
            return;
        }
        arg0->state = 1;
        arg0->f108 = 5;
        s0->f4 = 3;
        s0->flags |= 0x100;
        func_80036470((u8 *)s0 + 0x24); /* PS1-layout */
        func_8001A050(0xBB, &arg0->pos);
    case 1:
        s0->f4--;
        if (s0->f4 >= 0) {
            arg0->pos.y -= 0x11;
            arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
            s0->f44 += 0x11; /* PS1-layout */
            *(s32 *)((u8 *)s0 + 0x38) /* PS1-layout */ += 0x555;
            return;
        }
        arg0->state = 2;
        arg0->f108 = 6;
        s0->f4 = 4;
        *(s32 *)((u8 *)s0 + 0x38) /* PS1-layout */ = 0x1000;
    case 2:
        s0->f4--;
        if (s0->f4 >= 0) {
            arg0->pos.y += D_8011DF04[s0->f4];
            arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
            s0->f44 -= D_8011DF04[s0->f4]; /* PS1-layout */
            *(s32 *)((u8 *)s0 + 0x38) /* PS1-layout */ = D_8011DEFC[s0->f4];
            return;
        }
        arg0->state = 3;
        s0->f4 = 5;
    case 3:
        s0->f4--;
        if (s0->f4 >= 0) {
            return;
        }
        arg0->state = 4;
        s0->f4 = 0xB;
        arg0->fAC = 0;
        func_8001A050(0xBC, &arg0->pos);
        s0->flags = (s0->flags | 8) & 0xFBDF;
    case 4:
        s0->f4--;
        if (s0->f4 >= 0) {
            arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, 0x80)) & 0xFFF;
            return;
        }
        arg0->state = 5;
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        s0->f44 = 0; /* PS1-layout */
        s0->f4 = 0x3C;
    case 5:
        s0->f4--;
        if (s0->f4 < 0 || (s0->flags & 0x10)) {
            s0->flags = (s0->flags | 1) & 0xFEFF;
        }
        break;
    default:
        break;
    }
}



/* State 0: state = 1, fAC = 1, sub countdown 0x40, f350 = 0. State 1: counts down (sub flags |= 1 when it is 0 or less), f56 += f66 (masked 0xFFF), func_8002FEA4 with 0x48, func_8004B414 gives the hit mask, pos.y = func_80048E6C. When |pos.y - pos2.y| >= 0x21 or the hit mask has 0xF00, f56 += 0x800 and pos/fix are restored from pos2/fix2. */
void func_80106238(StgRec *arg0) {
    Stg09Tail *sub;
    s32 hit;
    s16 cnt;
    s16 y;
    s16 y2;
    s32 d;

    sub = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        sub->f4 = 0x40;
        arg0->f350 = 0;
        /* fallthrough */
    case 1:
        cnt = sub->f4 - 1;
        sub->f4 = cnt;
        if (cnt <= 0) {
            sub->flags |= 1;
        }
        arg0->f56 = (arg0->f56 + arg0->f66) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x48, 0, 0);
        hit = func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        sub->f44 = 0;
        y = arg0->pos.y;
        y2 = ((StgMove *)arg0)->pos2.y;
        d = y - y2;
        if (d < 0) {
            d = y2 - y;
        }
        if (d >= 0x21 || (hit & 0xF00)) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        return;
    }
}

/* State 0: state = 1, fAC = 2, sub countdown 4, f350 = 0, sub flags mask 8 cleared. State 1: counts down; when negative sub flags |= 9. */
void func_801063A4(StgRec *arg0) {
    StgSub *temp_a1;
    u16 temp_v0;

    temp_a1 = &arg0->sub;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        temp_a1->f4 = 4;
        arg0->f350 = 0;
        temp_a1->flags &= 0xFFF7;
        /* fallthrough */
    case 1:
        temp_v0 = temp_a1->f4 - 1;
        temp_a1->f4 = temp_v0;
        if ((s16) temp_v0 < 0) {
            temp_a1->flags |= 9;
        }
        return;
    }
}

u8 *func_80031618(void);
s32 func_8004B414(u8 *rec);
void func_8002FEA4(u8 *rec, s32 a, s32 b, s32 c);

/* State 0: state = 1, fAC = 3, f44 = 0x100, the halfwords at +0x34C = 0xC and +0x350 = 0, sub flags = (flags & 0xFF3D) | 0x200, f56 &= 0xFFF. State 1: count = (u16)f4 - 1 (the counter is read unsigned) is stored back to f4, f46 = (s16)((5 - count) << 6), func_8002FEA4 with f44 and that value; on a non-zero func_8004B414 result func_80031618 is asked for an effect record (when it gets one: kind 5, f2 = 0x80, f3 = 2, f38 copied from +0x180) and sub flags |= 9 whether or not it got one. */
void func_80106424(StgRec *arg0) {
    StgSub *temp_s1;
    s32 temp_a2;
    s32 temp_v0;
    u8 *temp_v0_2;

    temp_s1 = (StgSub *)((u8 *)arg0 + 0x348);
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 3;
        *(s16 *)((u8 *)arg0 + 0x44) = 0x100; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x34C) = 0xC; /* PS1-layout */
        *(s16 *)((u8 *)arg0 + 0x350) = 0; /* PS1-layout */
        temp_s1->flags = (temp_s1->flags & 0xFF3D) | 0x200;
        arg0->f56 = (s16)((u16)arg0->f56 & 0xFFF);
        /* fallthrough */
    case 1:
        temp_v0 = (u16)temp_s1->f4 - 1;
        temp_a2 = 5 - temp_v0;
        temp_s1->f4 = temp_v0;
        *(s16 *)((u8 *)arg0 + 0x46) = (s16)((u32)temp_a2 << 6); /* PS1-layout */
        func_8002FEA4((u8 *)arg0, *(s16 *)((u8 *)arg0 + 0x44), (s16)((u32)temp_a2 << 6), 0);
        if (func_8004B414((u8 *)arg0) != 0) {
            temp_v0_2 = func_80031618();
            if (temp_v0_2 != NULL) {
                temp_v0_2[0] = 5;
                temp_v0_2[2] = 0x80;
                temp_v0_2[3] = 2;
                *(Bytes8 *)(temp_v0_2 + 0x38) = *(Bytes8 *)((u8 *)arg0 + 0x180);
            }
            temp_s1->flags |= 9;
        }
        return;
    }
}

/* State 0: state = 1, fAC = 1, countdown 0x3C, f350 = 0, sub flags |= 0x200. State 1: func_8005D4C0, sound 0xBD when fA6 is 1, f56 turned toward the player with func_80031BEC (step 0x20), func_8002FEA4 with 0x80, func_8004B414 gives the hit mask, pos.y = func_80048E6C; when |pos.y - pos2.y| >= 0x21 or the mask has 0xF00, f56 += 0x800 and pos/fix are restored from pos2/fix2. The countdown running out (or sub f14 mask 0x2000000) leads to state 2: fAC = 4, countdown 0xA; state 2 counts down; when the countdown is negative func_80031618 is asked for an effect record (when it gets one: kind 5, f2 = 0x80, f3 = 2, f38 copied from +0x180), sub flags |= 9 whether or not it got one, and the frame ends; otherwise sound 0xBE (fA6 is 1), func_8002FEA4 with 0/0x200 and func_8004B414 run each frame. */
void func_80106550(StgRec *arg0) {
    Stg09Tail *sub = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout: the sub-record with its tail (f44 is the halfword at 0x38C) */
    s32 mask;
    s32 diff;
    u8 *obj;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        sub->f4 = 0x3C;
        arg0->f350 = 0;
        sub->flags |= 0x200;
        /* fallthrough */
    case 1:
        func_8005D4C0();
        if (arg0->fA6 == 1) {
            func_8001A050(0xBD, &arg0->pos);
        }
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, 0x20)) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
        mask = func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        sub->f44 = 0; /* based on the sub-record pointer as the original does */
        diff = arg0->pos.y - ((StgMove *)arg0)->pos2.y;
        if (!((diff >= 0 ? diff < 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y < 0x21) && (mask & 0xF00) == 0)) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        sub->f4 = sub->f4 - 1;
        if (sub->f4 < 0 || (sub->f14.w0 & 0x2000000)) {
            arg0->state = 2;
            arg0->fAC = 4;
            sub->f4 = 0xA;
    case 2:
            sub->f4 = sub->f4 - 1;
            if (sub->f4 < 0) {
                obj = func_80031618();
                if (obj != NULL) {
                    obj[0] = 5; /* PS1-layout */
                    obj[2] = 0x80; /* PS1-layout */
                    obj[3] = 2; /* PS1-layout */
                    *(Bytes8 *)(obj + 0x38) = *(Bytes8 *)((u8 *)arg0 + 0x180); /* PS1-layout */
                }
                sub->flags |= 9;
                return;
            }
            if (arg0->fA6 == 1) {
                func_8001A050(0xBE, &arg0->pos);
            }
            func_8002FEA4((u8 *)arg0, 0, 0x200, 0);
            func_8004B414((u8 *)arg0);
        }
        break;
    }
}

/* State 0: state = 1, fAC = 6, f44 = 0x100, countdown 0xC, f350 = 0, sub flags mask 8 cleared. State 1: count = (u16)f4 - 1 (the counter is read unsigned) is stored back to f4, f46 = (s16)((7 - count) << 6), func_8002FEA4 with f44 and f46; when func_8004B414 gives a mask with 0x1000, state 2, fAC = 7, countdown 5. State 2: counts down; when negative sub flags |= 9. */
void func_801067E4(StgRec *arg0) {
    StgSub *sub = &arg0->sub;
    s32 left;
    s32 cnt;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 6;
        arg0->f44 = 0x100;
        sub->f4 = 0xC;
        arg0->f350 = 0;
        sub->flags &= 0xFFF7;
        /* fallthrough */
    case 1:
        cnt = (u16)sub->f4 - 1; /* unsigned load of the counter: kept for the match */
        left = 7 - cnt;
        sub->f4 = cnt;
        arg0->f46 = (u32)left << 6;
        func_8002FEA4((u8 *)arg0, arg0->f44, (s16)((u32)left << 6), 0);
        if ((func_8004B414((u8 *)arg0) & 0x1000) == 0) {
            break;
        }
        arg0->state = 2;
        arg0->fAC = 7;
        sub->f4 = 5;
        /* fallthrough */
    case 2:
        sub->f4 = sub->f4 - 1;
        if (sub->f4 < 0) {
            sub->flags |= 9;
        }
        break;
    }
}


/* State 0: state = 1, fAC = 1, countdown 0x78, f350 = 0. State 1: func_8005D4C0, f56 turned toward the player with func_80031BEC (step 0x20), func_8002FEA4 with 0x80, func_8004B414 gives the hit mask, pos.y = func_80048E6C. When pos.y - pos2.y >= 0x21: f09 = 6, state and f0B = 0, pos/fix restored from pos2/fix2, return. Otherwise, when |pos.y - pos2.y| >= 0x21 or the mask has 0xF00, f56 += 0x800 and pos/fix are restored. On the path that does not return, the countdown is decremented and, when negative, sets sub flags |= 0x81. */
void func_80106904(StgRec *arg0) {
    Stg09Tail *sub = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout: the sub-record with its tail (f44 is the halfword at 0x38C) */
    s32 mask;
    s32 diff;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        sub->f4 = 0x78;
        arg0->f350 = 0;
        /* fallthrough */
    case 1:
        func_8005D4C0();
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, arg0->f56, 0x20)) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x80, 0, 0);
        mask = func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        sub->f44 = 0; /* based on the sub-record pointer as the original does */
        diff = arg0->pos.y - ((StgMove *)arg0)->pos2.y;
        if (diff >= 0x21) {
            arg0->f09 = 6;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B together, one halfword store */
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            return;
        }
        if (!((diff >= 0 ? diff < 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y < 0x21) && (mask & 0xF00) == 0)) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        sub->f4 = sub->f4 - 1;
        if (sub->f4 < 0) {
            sub->flags |= 0x81;
        }
        break;
    }
}

/* f350 = 0; asks func_80031618 for an effect record (when it gets one: kind 5, f2 = 0x80, f3 = 2, f38 copied from +0x180) and in any case sets sub flags |= 1. */
void func_80106AFC(StgRec *arg0) {
    u8 *fx;

    arg0->f350 = 0;
    fx = func_80031618();
    if (fx != NULL) {
        /* PS1-layout: fx offsets 0, 2, 3, 0x38 (the effect record) */
        fx[0] = 5;
        fx[2] = 0x80;
        fx[3] = 2;
        *(Bytes8 *)(fx + 0x38) = *(Bytes8 *)((u8 *)arg0 + 0x180); /* PS1-layout */
    }
    arg0->sub.flags |= 1;
}

/* Turns the record toward the player: state 0 sets state 1, fAC = 1 and clears f350, then falls through; state 1 adds to the facing f56 the
 * step from func_80031BEC(pos, player pos, f56, 0x20) and sets bit 0 of the sub-record's flags when the step's size is under 0x20. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with an address held in a pointer local across a call only to land in a saved register (D7) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80106B78(StgRec *rec) {
    StgSub *sub = &rec->sub;
    s16 step; /* the result stays narrowed to a halfword like the original: a plain s32 changes four lines and shrinks the function */

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 1;
        rec->f350 = 0;
    case 1:
        step = (s16)func_80031BEC((SVECTOR *)&rec->pos, (SVECTOR *)&((PL_WORK *)D_800B51B0)->pos, rec->f56, 0x20);
        rec->f56 = (rec->f56 + step) & 0xFFF;
        if (step >= 0 ? step < 0x20 : -step < 0x20) {
            sub->flags |= 1;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801059D4", func_80106B78);
#endif

extern u8 D_8011DF08[];

/* Picks a count n (0 to 4) by adding D_8011DF08[0..3] until the sum exceeds the low nibble of the halfword at sub f2. f09 = 2, except n = 0 (f09 = 0). f66 = 0x10 for n = 1 and 2, -0x10 for n = 3. Returns 1. */
s32 func_80106C44(StgRec *arg0) {
    s32 limit = *(u16 *)&arg0->sub.f2 & 0xF;
    s16 acc = 0;
    s16 n = 0; /* asm: `sll v0,v1,16; sra v0,v0,16` narrows the counter (v1/v0) that an addiu steps */

    do {
        acc += D_8011DF08[n];
        if (limit >= acc) {
            n++;
        } else {
            break;
        }
    } while (n < 4);

    arg0->f09 = 2;
    switch (n) {
    case 0:
        arg0->f09 = 0;
        break;
    case 1:
        arg0->f66 = 0;
        /* fallthrough */
    case 2:
        arg0->f66 = 0x10;
        break;
    case 3:
        arg0->f66 = -0x10;
        break;
    }
    return 1;
}

s32 func_80031198(SVECTOR *, SVECTOR *);
extern StgPos D_8010014C;
extern u32 D_80098844;
/* Damage handler; returns 1. Does nothing unless the word at +0x35C & PSX_TAG_ADDR_MASK (call it a) is nonzero. With sub flags mask 0x400 clear and that word's mask 0x38000000 set: fB2 = f6E, f6E -= a; when f6E <= 0, sub flags = (flags & 0xFFFD) | 8 and a = byte +9 of the per-kind record D_80098844[f02]. With flags mask 8 set: f352 += a; if flags mask 0x200 is clear, the word's mask 0x20000000 is clear and (s16)f352 < that byte, sound 0xA0, and f09 = 3 with state and f0B = 0 unless f09 is 3 already; otherwise sound 0xA2, f56 is turned with func_80031198 against the point at sub +0x1C (from pos when the halfword at sub +0x22 has mask 1, else from a local copy of D_8010014C), f09 = 4, state and f0B = 0, the halfword at sub +0xA = 0. With flags mask 8 clear only the sound is played (0xA0 under the same conditions on f352, else 0xA2). Then f15E = 0x7FFF, f108 = 6. When a is nonzero but the 0x400 / 0x38000000 test fails, only sound 0xA3 is played. */
s32 func_80106D1C(StgRec *arg0) {
    StgPos sp10 = D_8010014C;
    u32 w = *(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */;
    s32 a = w & PSX_TAG_ADDR_MASK;
    u8 *s = (u8 *)arg0 + 0x348; /* PS1-layout */
    u16 sum;
    s16 ang; /* matching form: the bearing is narrowed to a halfword (an s32 changes the sign extension of its uses) */
    s16 id;

    if (a != 0) {
        if (!(arg0->sub.flags & 0x400) && (w & 0x38000000)) {
            arg0->fB2 = arg0->f6E;
            arg0->f6E -= a;
            if (arg0->f6E <= 0) {
                arg0->sub.flags = (arg0->sub.flags & 0xFFFD) | 8;
                a = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9]; /* PS1-layout: byte +9 of the translated per-kind record */
            }
            if (arg0->sub.flags & 8) {
                sum = arg0->f352 + a;
                arg0->f352 = sum;
                if (!(arg0->sub.flags & 0x200) && !(*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 0x20000000)
                    && (s16)sum < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9]) { /* PS1-layout: byte +9 of the translated per-kind record */
                    func_8001A050(0xA0, &arg0->pos);
                    if (arg0->f09 != 3) {
                        arg0->f09 = 3;
                        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: halfword store over state and f0B */
                    }
                } else {
                    func_8001A050(0xA2, &arg0->pos);
                    if (*(u16 *)(s + 0x22) & 1) { /* PS1-layout */
                        ang = func_80031198((SVECTOR *)&arg0->pos, (SVECTOR *)(s + 0x1C)); /* PS1-layout */
                        if ((((arg0->f56 - ang) + 0x400) & 0xFFF) < 0x800) {
                            arg0->f56 = ang;
                        } else {
                            arg0->f56 = (ang + 0x800) & 0xFFF;
                        }
                    } else {
                        ang = func_80031198((SVECTOR *)&sp10, (SVECTOR *)(s + 0x1C)); /* PS1-layout */
                        if ((((ang - arg0->f56) + 0x400) & 0xFFF) < 0x800) {
                            arg0->f56 = (ang + 0x800) & 0xFFF;
                        } else {
                            arg0->f56 = ang;
                        }
                    }
                    arg0->f09 = 4;
                    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: halfword store over state and f0B */
                    *(u16 *)(s + 0xA) = 0; /* PS1-layout */
                }
            } else {
                id = 0xA2;
                if (!(arg0->sub.flags & 0x200) && !(*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout */ & 0x20000000)
                    && (s16)arg0->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9]) { /* PS1-layout: byte +9 of the translated per-kind record */
                    id = 0xA0;
                }
                func_8001A050(id, &arg0->pos);
            }
            arg0->f15E = 0x7FFF;
            arg0->f108 = 6;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

void func_80017684(s32 *src, s32 *dst, s32 count);
void func_8003346C(u8 *);
void func_80100DF4(ObjHdr *h);
extern u32 D_8011DF0C[];
extern s16 D_8011DF30[];
extern StgPos D_8011E950;
extern StgPos32 D_8011E958;

/* The per-frame wrapper of an actor slot whose group sits at +0x328 (a twin of func_8010870C with the state handler row D_8011DF0C): remembers the animation byte,
 * copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at +0x32A, runs the handler, copies six words
 * from +0x35C to the scratchpad (0x120) and runs func_8003346C and, with record flag bit 2, func_8002C8CC. With record flag bit 1: group flag 4 copies the 8 bytes at
 * +0x188 to +0x334 and starts the effect func_800341BC on them; unless record bit 0x40 of +0xF is set, bit 2 of +0xF runs func_80100DF4 on the record at +0x374 and bit 1
 * clears the byte +9 of the two records at +0x378 and +0x37C (unless bit 4); then twice moves the record by the table D_8011DF30 (turning +0x56 by the group's +0x46
 * halfword for the step) and stores the moved position into the two child records at +0x378 and +0x37C (halfwords at their +0x1C..0x20), restoring the position
 * and angle. Clears the word +0x33C. */
void func_80106FCC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u8 *s6;
    s16 i; /* matching form: a halfword loop index (an s32 index changes the extension and the register allocation); asm: `sll s0,s3,16; sra s0,s0,16` narrows the counter (s3/s0) that an addiu steps */
    u16 ang;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    arg0->f32A = rand();
    PS1_FN(StgFn, D_8011DF0C[arg0->f08])(arg0);
    func_80017684((s32 *)((u8 *)arg0 + 0x35C), (s32 *)MEMMAP_PTR(SCRATCHPAD(0x120)), 6); /* PS1-layout */
    func_8003346C((u8 *)arg0);
    s6 = (u8 *)arg0 + 0x328; /* PS1-layout */
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if (arg0->f00 & 1) {
        if (arg0->f328 & 4) {
            *(SVECTOR *)((u8 *)arg0 + 0x334) = arg0->f180[1]; /* PS1-layout */
            /* (u16) on f330 kept: the plain form loads the s16 with lh where the original has lhu (1 differing line) */
            func_800341BC((u8 *)arg0 + 0x334 /* PS1-layout */, 0x50, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x33C /* PS1-layout */, (u16)arg0->f330 | 0x4880000, 0x800000, 0);
        }
        if (arg0->f00 & 1) {
            if (!(arg0->f0F & 0x40)) {
                if (!(arg0->f0F & 2)) {
                    func_80100DF4(PS1_P(ObjHdr, *(u32 *)((u8 *)arg0 + 0x374) /* PS1-layout */));
                }
                if (arg0->f0F & 1) {
                    if (!(arg0->f0F & 4)) {
                        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x378) /* PS1-layout */)->f09 = 0;
                        PS1_P(StgRec, *(u32 *)((u8 *)arg0 + 0x37C) /* PS1-layout */)->f09 = 0;
                    }
                    arg0->f0F &= 0xFE;
                }
                i = 0;
                do {
                    D_8011E950 = ((StgMove *)arg0)->pos;
                    D_8011E958 = ((StgMove *)arg0)->fix;
                    ang = arg0->f56;
                    arg0->f56 = (*(u16 *)(s6 + 0x46) + ang) & 0xFFF; /* PS1-layout */
                    func_8002FEA4((u8 *)arg0, D_8011DF30[i], -0x8A0, 0);
                    *(u16 *)(PS1_P(u8, *(u32 *)(s6 + 0x50 + i * 4)) + 0x1C) = arg0->pos.x; /* PS1-layout */
                    *(u16 *)(PS1_P(u8, *(u32 *)(s6 + 0x50 + i * 4)) + 0x1E) = arg0->pos.y; /* PS1-layout */
                    *(u16 *)(PS1_P(u8, *(u32 *)(s6 + 0x50 + i * 4)) + 0x20) = arg0->pos.z; /* PS1-layout */
                    i++;
                    ((StgMove *)arg0)->pos = D_8011E950;
                    ((StgMove *)arg0)->fix = D_8011E958;
                    arg0->f56 = ang;
                } while (i < 2);
            }
        }
    }
    *(u32 *)(s6 + 0x14) = 0; /* PS1-layout */
}

u8 *func_80031418(void);
extern u8 D_8011C9A0[];
extern u8 D_8011DF24[];

/* Sets up an actor of this stage (`actor` is its record; the set-up half of the per-frame steps above, caller not traced; `group` = the group at +0x328). Unless flag
 * 0x40 of the byte +0xF is set it first takes four child records (func_80031618) into the slots group + 0x50 (+0x378..+0x384), each marked 9 with the bytes +2 / +3
 * set to 0xF / 1 and +0xC to the high nibble of the actor's byte +3; if one cannot be had it gives back the ones taken (func_80031988) and leaves. It reads
 * the bytes +0xD / +0xE from the records in the slots at group + 0x58 / group + 0x5C, takes one more record (func_80031418) into group + 0x4C (+0x374) and fills it from
 * the table row `kind_row` = D_8011C9A0[byte +0xC * 0x14] (byte and word copies, the position halfwords widened to words at +0x1C..+0x3C, the clears at +0x54..+0x60);
 * a failed take gives everything back here too. Then it clears the motion words and the group's words, sets the hit points f6E / fB0 / fB2 from byte +8 of
 * the per-kind record D_80098844[byte +2] shifted left 4, the height from the ground (func_80048E6C), f08 = 1, f09 = 2 with flag 0x40 else 0, and the colour
 * f15E = 0x4210. What the slots stand for is not decoded. */
void func_80107334(StgRec *actor) {
    s32 hit_points;
    u8 *group;
    u8 *kind_row;
    s16 slot; /* a halfword (width recovered from the asm's sign-extensions, so a MATCHING form, not a device): the original sign-extends the counter after every step (a shift-left / shift-right-arithmetic by 16 pair at the loop tails and before the index scaling), which only a 16-bit variable produces; with an s32 the loops are 56 B smaller and the pairs are gone (formlint) */
    u8 *child;
    u8 *extra_rec; /* the fifth record read once for the 8-byte copy pair: the original loads the slot word one time there and reuses it (without this local the function is 8 B longer, the slot word reloaded for each access) */
    u8 *extra;

    group = (u8 *)actor + 0x328; /* PS1-layout: the group, its pool slot addresses at +0x50..+0x5C and the effect object at +0x4C */
    if (!(actor->f0F & 0x40)) {
        slot = 0;
        do {
            child = func_80031618();
            *(u32 *)(group + 0x50 + slot * 4) = PS1_A(child); /* PS1-layout */
            if (child != NULL) {
                *child = 9;
                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[2] = 0xF; /* PS1-layout */
                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[3] = 1; /* PS1-layout */
                PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))[0xC] = ((u8 *)actor)[3] >> 4; /* PS1-layout */
            } else {
                func_80031824((u8 *)actor);
                while (slot == 0) {
                    slot = slot - 1;
                    func_80031988(PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))); /* PS1-layout */
                }
                return;
            }
            slot = slot + 1;
        } while (slot < 4);
        actor->f0D = PS1_P(u8, *(u32 *)(group + 0x58))[1]; /* PS1-layout */
        actor->f0E = PS1_P(u8, *(u32 *)(group + 0x5C))[1]; /* PS1-layout */
        extra = func_80031418();
        *(u32 *)(group + 0x4C) = PS1_A(extra); /* PS1-layout */
        if (extra != NULL) {
            kind_row = D_8011C9A0 + actor->f0C * 0x14;
            *extra = kind_row[0];
            PS1_P(u8, *(u32 *)(group + 0x4C))[2] = kind_row[2]; /* PS1-layout */
            PS1_P(u8, *(u32 *)(group + 0x4C))[3] = kind_row[3]; /* PS1-layout */
            PS1_P(u8, *(u32 *)(group + 0x4C))[4] = kind_row[4]; /* PS1-layout */
            PS1_P(u8, *(u32 *)(group + 0x4C))[5] = kind_row[5]; /* PS1-layout */
            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C)) + 0xC) = *(u32 *)(kind_row + 8); /* PS1-layout */
            extra_rec = PS1_P(u8, *(u32 *)(group + 0x4C)); /* PS1-layout */
            *(P8 *)(extra_rec + 0x2C) = *(P8 *)(kind_row + 0xC); /* PS1-layout */
            *(P8 *)(extra_rec + 0x14) = *(P8 *)(extra_rec + 0x2C); /* PS1-layout */
            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x1C) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x34) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x14) << 16;
            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x20) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x38) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x16) << 16;
            *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x24) = *(u32 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x3C) = (u32)(s32)*(s16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x18) << 16;
            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x54) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x5C) = 0;
            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x56) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x5E) = kind_row[7] << 4;
            *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x58) = *(u16 *)(PS1_P(u8, *(u32 *)(group + 0x4C) /* PS1-layout */) + 0x60) = 0;
            PS1_P(u8, *(u32 *)(group + 0x4C))[0xD] = ((u8 *)actor)[1]; /* PS1-layout */
        } else {
            func_80031824((u8 *)actor);
            slot = 0;
            do {
                func_80031988(PS1_P(u8, *(u32 *)(group + 0x50 + slot * 4))); /* PS1-layout */
                slot = slot + 1;
            } while (slot < 4);
            return;
        }
    }
    actor->f54 = 0;
    actor->f58 = 0;
    *(u32 *)((u8 *)actor + 0x44) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x48) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout */
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, NULL);
    actor->f158 = 0x02000200;
    *(u32 *)((u8 *)actor + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    *(u32 *)(group + 0x34) = 0; /* PS1-layout */
    *(u32 *)(group + 0x38) = 0; /* PS1-layout */
    *(u32 *)(group + 0x3C) = 0; /* PS1-layout */
    *(u32 *)(group + 0x40) = 0; /* PS1-layout */
    *(u32 *)(group + 0x44) = 0; /* PS1-layout */
    *(u32 *)(group + 0x48) = 0; /* PS1-layout */
    *(u16 *)group = 6;
    *(u32 *)(group + 4) = 0; /* PS1-layout */
    *(u32 *)(group + 8) = 0; /* PS1-layout */
    *(u32 *)(group + 0x14) = 0; /* PS1-layout */
    *(u32 *)(group + 0x18) = 0; /* PS1-layout */
    *(u32 *)(group + 0x28) = 0; /* PS1-layout */
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8] << 4;
    actor->f78 = PS1_A(D_8011DF24);
    actor->fB2 = actor->fB0 = actor->f6E = hit_points;
    actor->pos.y = func_80048E6C((u8 *)actor);
    actor->f20 = (u32)(s32)actor->pos.y << 16;
    actor->f08 = 1;
    if (actor->f0F & 0x40) {
        actor->f09 = 2;
    } else {
        actor->f09 = 0;
    }
    *(u16 *)((u8 *)actor + 0xA) = 0; /* PS1-layout: the state byte and the one after it */ /* PS1-layout: a halfword over state and f0B */
    actor->f15E = 0x4210;
}

void func_80051B68(u8 *, s32, s32, u32);
s32 func_80107C28(StgRec *);
extern u32 D_8011DF18[];

/* Per-frame update: func_80107C28 when the halfword at +0x328 has mask 2; calls the handler D_8011DF18[f09]; the halfword at +0x332 counts down to 0; with +0x328 mask 8 clear, func_80051B68 (3, -1, 0). */
void func_801076FC(StgRec *arg0) {
    u16 *temp_a1;
    s16 *temp_v0_ptr;
    s16 temp_v0;

    temp_a1 = (u16 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    temp_v0_ptr = (s16 *)((u8 *)arg0 + 0x332); /* PS1-layout */
    if (*temp_a1 & 2) {
        func_80107C28(arg0);
    }
    PS1_FN(StgFn, D_8011DF18[arg0->f09])(arg0);
    temp_v0 = *temp_v0_ptr;
    if (temp_v0 != 0) {
        *temp_v0_ptr = (s16) (temp_v0 - 1);
    }
    if (!(*temp_a1 & 8)) {
        func_80051B68((u8 *)arg0, 3, -1, 0);
    }
}

/* Frees the record (func_80031824), then, with f0F mask 0x40 clear, the records at f378 and f37C (func_80031988) and, with f0F mask 2 also clear, f374 (func_80031824), f380 and +0x384 (func_80031988). */
void func_8010779C(StgRec *arg0) {
    func_80031824((u8 *)arg0);
    if (!(arg0->f0F & 0x40)) {
        func_80031988(PS1_P(u8, *(u32 *)&arg0->f378));
        func_80031988(PS1_P(u8, *(u32 *)&arg0->f37C));
        if (!(arg0->f0F & 2)) {
            func_80031824(PS1_P(u8, *(u32 *)&arg0->f374));
            func_80031988(PS1_P(u8, *(u32 *)&arg0->f380));
            func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x384)));
        }
    }
}

s32 func_80048E6C(u8 *);
/* f330 = 0; the halfword at +0x36E = (+0x36E + 0x40) & 0xFFF; pos.y = func_80048E6C, f20 rebuilt from it. */
void func_80107828(StgRec *arg0) {
    s16 temp_v0;

    arg0->f330 = 0;
    *(u16 *)((u8 *)arg0 + 0x36E) = (u16) ((*(u16 *)((u8 *)arg0 + 0x36E) + 0x40) & 0xFFF); /* PS1-layout */
    temp_v0 = func_80048E6C((u8 *)arg0);
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
}

/* f330 = 0. State 0: the halfword at +0x36E += 0x40 (masked 0xFFF); when (f56 + that) & 0x3FF is 0, state 1 and f32C = 0xF. State 1: sub f04 - 1; when negative, two records are requested with func_80031518 (each one it returns gets f00 = 1, f02 = 9, f03 = 1, pos and fix copied from this record, f64 = (f56 + the halfword at +0x36E [+ 0x800 for the second]) & 0xFFF, func_8002FFC4 with f64, 0x600, -0x7C0, 0), and the state returns to 0 whether or not a record came back. Every call ends with pos.y = func_80048E6C, f20 rebuilt. */
void func_80107870(StgRec *arg0) {
    StgGrp328 *grp;
    s16 i; /* matching: an s16 loop index (an s32 i changes six listing lines and shrinks the function by 12 bytes); asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s32 y;
    s32 ang;
    StgRec *fx;

    grp = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    arg0->f330 = 0;
    switch (arg0->state) {
    case 0:
        *(u16 *)((u8 *)arg0 + 0x36E) =  ((*(u16 *)((u8 *)arg0 + 0x36E) + 0x40) & 0xFFF); /* PS1-layout */
        if (((arg0->f56 + *(u16 *)((u8 *)arg0 + 0x36E)) & 0x3FF) == 0) { /* PS1-layout */
            arg0->state = 1;
            arg0->f32C = 0xF;
        case 1:
            grp->f04 = grp->f04 - 1; /* NEEDED: `grp->f04` is read again at each of its 2 uses, as the original does: a local for it changes 5 differing lines, size 420 -> 416 B */
            if (grp->f04 < 0) {
                i = 0;
                do {
                    fx = (StgRec *)func_80031518();
                    if (fx != NULL) {
                        fx->f00 = 1;
                        fx->f02 = 9;
                        fx->f03 = 1;
                        ((StgMove *)fx)->pos = ((StgMove *)arg0)->pos;
                        ((StgMove *)fx)->fix = ((StgMove *)arg0)->fix;
                        if (i != 0) {
                            ang = (u16)arg0->f56 + (u16)grp->f46 + 0x800;
                            fx->f64 = ang & 0xFFF; /* stored in each arm: one store after the join compiles with the value forwarded to the call (no lh reload) */
                        } else {
                            ang = (u16)arg0->f56 + (u16)grp->f46;
                            fx->f64 = ang & 0xFFF;
                        }
                        func_8002FFC4((s16 *)&((StgMove *)fx)->pos, (s32 *)&((StgMove *)fx)->fix, fx->f64, 0x600, -0x7C0, 0);
                    }
                    i = i + 1;
                } while (i < 2);
                arg0->state = 0;
            }
        }
        break;
    }
    y = func_80048E6C((u8 *)arg0);
    arg0->pos.y = y;
    arg0->f20 = (u32) y << 0x10;
}

/* State 0: state = 1, f46 = -0x1E, f4E = 3, an effect record (kind 5, f2 = 0x80, f3 = 0x41, f38 copied from +0x180), the byte +0xFB = -1, f330 = 0, f32C = 0xA, f328 = (f328 & 0xFFFB) | 8. State 1: the halfword at +0x32C counts down (sub f04); while not negative, func_8002FEA4 with 0 and f46 * 16, f46 += f4E, func_8004B414, return. When negative: state 2, f00 mask 2 cleared, f0F |= 4, an effect record (kind 5, f2 = 0x80, f3 = 0x40, f38 copied from +0x188), func_80047148 with +0x180, and with f0F mask 0x42 clear byte +8 of the record at +0x374 = 4 (the pointer is the word at sub +0x4C). State 2: with f0F mask 0x40 clear and mask 2 set, frees this record (func_80031824) and the records at sub +0x50 and +0x54 (func_80031988); with f0F mask 0x40 set only func_80031824. */
void func_80107A14(StgRec *arg0) {
    u8 *g = (u8 *)arg0 + 0x328; /* PS1-layout: the sub-record at +0x328 as bytes (StgGrp328 f04 at +4, f4C at +0x4C, and the words at +0x50 and +0x54 past its end) */
    StgFx *fx;
    u16 t;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->f46 = -0x1E;
        arg0->f4E = 3;
        fx = (StgFx *)func_80031618();
        if (fx != NULL) {
            fx->kind = 5;
            fx->f2 = 0x80;
            fx->f3 = 0x41;
            fx->f38 = *(StgPos *)((u8 *)arg0 + 0x180); /* PS1-layout */
        }
        *(s8 *)((u8 *)arg0 + 0xFB) = -1; /* PS1-layout: the top byte of fF8 */
        arg0->f330 = 0;
        arg0->f32C = 0xA;
        arg0->f328 = (arg0->f328 & 0xFFFB) | 8;
    case 1:
        t = *(u16 *)(g + 4) - 1; /* PS1-layout: StgGrp328 f04 */
        *(u16 *)(g + 4) = t; /* PS1-layout */
        if ((s16)t < 0) {
            arg0->state = 2;
            arg0->f00 &= 0xFD;
            arg0->f0F |= 4;
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x40;
                fx->f38 = *(StgPos *)((u8 *)arg0 + 0x188); /* PS1-layout */
            }
            func_80047148(arg0, (u8 *)arg0 + 0x180); /* PS1-layout */
            if (!(arg0->f0F & 0x42)) {
                PS1_P(u8, *(u32 *)(g + 0x4C))[8] = 4; /* PS1-layout */
            }
        } else {
            func_8002FEA4((u8 *)arg0, 0, arg0->f46 * 16, 0);
            arg0->f46 = arg0->f46 + arg0->f4E;
            func_8004B414((u8 *)arg0);
            return;
        }
    case 2:
        if (!(arg0->f0F & 0x40)) {
            if (arg0->f0F & 2) {
                func_80031824((u8 *)arg0);
                func_80031988(PS1_P(u8, *(u32 *)(g + 0x50))); /* PS1-layout */
                func_80031988(PS1_P(u8, *(u32 *)(g + 0x54))); /* PS1-layout */
            }
        } else {
            func_80031824((u8 *)arg0);
        }
        break;
    }
}

/* Damage handler; returns 1. Takes the word at +0x33C (a = that & PSX_TAG_ADDR_MASK); nothing happens when a is 0. When the word has mask 0x38000000: fB2 = f6E, f6E -= a, f15E = 0x7FFF; when (s16)f6E <= 0, sound 0xA2 at pos, f09 = 1, the halfword at +0xA = 0 and f328 &= 0xFFFD, else sound 0xA0. Without that mask, sound 0xA3. */
s32 func_80107C28(StgRec *arg0) {
    u32 n = arg0->f33C;
    u32 m = n & PSX_TAG_ADDR_MASK;
    s16 id;
    StgPos *p;

    if (m != 0) {
        if (n & 0x38000000) {
            arg0->fB2 = arg0->f6E;
            arg0->f6E -= m;
            if ((s16) arg0->f6E <= 0) {
                id = 0xA2;
                p = &arg0->pos;
                arg0->f09 = 1;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
                arg0->f328 &= 0xFFFD;
            } else {
                id = 0xA0;
                p = &arg0->pos;
            }
            func_8001A050(id, p);
            arg0->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

extern u32 D_8011DF34[];

/* Calls the handler D_8011DF34[f08] with the record, then clears the word at +0x35C. */
void func_80107CDC(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_8011DF34[arg0->f08])(arg0);
    *(s32 *)&arg0->f35C = 0;
}

void func_80107E54(StgRec *);
extern u8 D_8011DF4C[];
extern u8 D_8011DF58[];

typedef struct {
    s32 w[4];
} Q16;
PS1_LAYOUT(Q16, 0x10);

/* Init: f00 |= 2; func_8002F9C4 with &f03 when f03 is nonzero, else 0; f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210; the words at +0x34C, +0x350, +0x35C, +0x360 = 0; sub flags |= 2; the halfwords at +0x37C = 0x5905, +0x380 = 0x26A2, +0x37E = 0; f6E, fB0, fB2 = 0x80; f78 = &D_8011DF4C, f10 = &D_8011DF58; f44, f46, f48 = 0; f08 = 1, f09 = 0, the halfword at +0xA = 0; func_800322A8 (0x14, 0); then func_80107E54. */
void func_80107D28(StgRec *arg0) {
    u8 *sub = (u8 *)arg0 + 0x348; /* PS1-layout: the flag group, reached as bytes past its 8 */
    Q16 sp10;

    arg0->f00 |= 2;
    if (arg0->f03 != 0) {
        func_8002F9C4((u8 *)arg0, &arg0->f03);
    } else {
        func_8002F9C4((u8 *)arg0, 0);
    }
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    *(s32 *)(sub + 4) = 0; /* PS1-layout */
    *(s32 *)(sub + 8) = 0; /* PS1-layout */
    *(s32 *)(sub + 0x14) = 0; /* PS1-layout */
    *(s32 *)(sub + 0x18) = 0; /* PS1-layout */
    *(u16 *)sub |= 2;
    sp10 = *(Q16 *)((u8 *)arg0 + 0x1C); /* PS1-layout; the original copies these 16 bytes to a stack local it never reads */
    *(s16 *)(sub + 0x34) = 0x5905; /* PS1-layout */
    *(s16 *)(sub + 0x38) = 0x26A2; /* PS1-layout */
    *(s16 *)(sub + 0x36) = 0; /* PS1-layout */
    arg0->f6E = 0x80;
    arg0->fB0 = 0x80;
    arg0->fB2 = 0x80;
    arg0->f78 = (s32)PS1_A(D_8011DF4C);
    arg0->f10 = (s32)PS1_A(D_8011DF58);
    arg0->f44 = 0;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
    func_800322A8((u8 *)arg0, 0x14, 0);
    func_80107E54(arg0);
}

extern u32 D_8011DF40[];
void func_8001DA8C(u32 n);

/* Per-frame update. fAD = fAC; pos2, fix2 and rot2 take pos, fix and rot; f15E = 0x4210; the halfword at +0x34A = rand(); calls D_8011DF40[f09]. With sub flags mask 1: f09 0 becomes 1, 1 becomes 2, and 2 frees the record (func_80031824) and calls func_8001DA8C(0xC) (sets scene flag 0xC); the halfword at +0xA = 0 and the flag mask 1 is cleared. If fAD differs from fAC, func_800322A8 with fAC and 0, else func_80032488. With f00 mask 2, func_8002C8CC (0x30, 0x200, 0). With f00 mask 1: func_80051B68 (3, -1, 0); if f00 mask 1 is still set and sub flags mask 2 is set, pos is copied to the sub field at +0x354, its b field is lowered by 0x50 and func_800341BC runs on it (0x50, 0, 0x8000, f01, sub +0x14, 0x4000000, 0x800000, 0x80). */
void func_80107E54(StgRec *arg0) {
    Stg09Tail *s;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(u16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011DF40[arg0->f09])(arg0);
    s = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    if (s->flags & 1) {
        switch (arg0->f09) {
        case 2:
            func_80031824((u8 *)arg0);
            func_8001DA8C(0xC);
            break;
        case 1:
            arg0->f09 = 2;
            break;
        case 0:
            arg0->f09 = 1;
            break;
        }
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: state and f0B cleared by one halfword store */
        s->flags &= 0xFFFE;
    }
    if (arg0->fAD != *(u8 *)&arg0->fAC) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if (arg0->f00 & 1) {
        func_80051B68((u8 *)arg0, 3, -1, 0);
        if ((arg0->f00 & 1) && (s->flags & 2)) {
            *(StgPos *)&s->fC = arg0->pos;
            s->fC.b -= 0x50;
            func_800341BC((u8 *)s + 0xC /* PS1-layout */, 0x50, 0, 0x8000, arg0->f01, (u8 *)s + 0x14 /* PS1-layout */, 0x4000000, 0x800000, 0x80);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80108098(StgRec *rec) {
    func_80031824((u8 *)rec);
}

s32 func_80053A08(s32, s32);
void func_8001DCD0(u32 n);
extern u32 D_800987E8; /* the pool's in-use bits, as main declares it */
extern s32 D_80098A58;
extern u8 D_8011DF64[4];

/* One 0x3C0-byte slot of the 16-slot pool at D_8009F108 (PS1-layout): the kind byte at 2 and the position at 0x14. */
typedef struct {
    u8 f0;
    u8 f1;
    u8 f2;
    u8 pad3[0x11];
    StgPos pos;
    u8 pad1C[0x3A4];
} Stg09PoolSlot;
PS1_LAYOUT(Stg09PoolSlot, 0x3C0);

extern u8 D_8009F108[]; /* the pool, as main declares it (a byte array) */

void func_801080B8(StgRec *arg0) {
    Stg09Tail *s;
    PL_WORK *pl;
    Stg09PoolSlot *p;
    s16 i; /* narrow loop index: widening it to s32 changes 35 lines and shrinks the function from 716 to 700 bytes; asm: `sll v0,v0,16; sra v0,v0,16` narrows the counter (v0/v0) that an addiu steps */
    s32 st;
    s32 dx;
    s32 dz;

    pl = (PL_WORK *)D_800B51B0;
    s = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    st = arg0->state;
    if (st != 1) {
        if (st >= 2) { /* kept apart from the test below: with one test the compare chain changes (26 lines differ) */
            return;
        }
        if (st != 0) {
            return;
        }
        arg0->state++;
        arg0->fAC = 0x14;
        s->f4 = 0x3C;
    }
    p = (Stg09PoolSlot *)D_8009F108; /* PS1-layout: the 16-slot pool, from its byte-array base */
    for (i = 0; i < 16; i++) {
        if ((D_800987E8 & ((1U << 31) >> i)) && (p->f2 != 0x13)
            && ((u8)((p->pos.x >> 9) - D_8011DF64[0]) < D_8011DF64[2])
            && ((u8)((p->pos.z >> 9) - D_8011DF64[1]) < D_8011DF64[3])) {
            break;
        }
        p++;
    }
    if (i == 16) {
        s->flags |= 8;
    } else {
        s->flags &= 0xFFF7;
    }
    if (s->f4 != 0) {
        s->f4--;
    }
    dx = (pl->pos.x >> 9) - (s8)D_8011DF64[0];
    dz = (pl->pos.z >> 9) - (s8)D_8011DF64[1];
    if (pl->f184 == PS1_A(arg0)) {
        pl->f184 = 0;
        if (s->flags & 8) {
            if (D_80098A58 >= 0) {
                func_8001DA8C(0x60C);
                arg0->f56 = 0x5D4;
            }
        } else if (D_80098A58 >= 0) {
            s->f4 = 0x1C2;
            func_80053A08(4, arg0->f0C + 4);
        }
    } else if (s->f14.w0 & 0x00FFFFFF) {
        if (D_80098A58 >= 0) {
            s->f4 = 0x1C2;
            func_80053A08(4, arg0->f0C + 5);
        }
    } else if ((u32)dx >= D_8011DF64[2] || (u32)dz >= D_8011DF64[3]) {
        if (s->f4 == 0) {
            s->f4 = 0x1C2;
            s->flags &= 0xFFFB;
            func_80053A08(4, arg0->f0C);
        }
    } else if (!(s->flags & 4)) {
        s->flags |= 4;
        func_8001DCD0(0x60A);
        func_8001DCD0(0x60B);
        func_80053A08(4, arg0->f0C);
    }
}

void func_80063BC8(s32 a, s32 b, s32 c, s32 d);

/* State 0: when the byte at +0xA4 is 0xF or 0x23: state 1, fAC = 0x15, func_80063BC8 (&pos, 2, 0, f0C + 6). State 1: when D_80098A58 >= 0, sub flags |= 1. */
void func_80108384(StgRec *arg0) {
    u8 temp_a1;
    u8 temp_a0;

    temp_a1 = arg0->state;
    switch (temp_a1) {
    case 0:
        temp_a0 = *((u8 *)arg0 + 0xA4); /* PS1-layout */
        if ((temp_a0 == 0xF) || (temp_a0 == 0x23)) {
            arg0->state = (u8) (temp_a1 + 1);
            arg0->fAC = 0x15;
            func_80063BC8(PS1_A(&arg0->pos), 2, 0, arg0->f0C + 6);
        }
        return;
    case 1:
        if (D_80098A58 >= 0) {
            arg0->sub.flags |= 1;
        }
        break;
    }
}

extern s16 D_8011DF68[4][4];
extern StgPos D_8011E968[1];
extern StgPos32 D_8011E970[1];

/* State 0: state 1, fAC = 2, f44 = f46 = 0x180, f4E = 0xC0, sub f4 = 8, func_8001DA8C(0x60D); falls through. State 1: f56 += func_80031BEC (pos, the point at sub +0x34, f56, 0x60), masked 0xFFF; func_8002FEA4 (f44, f46, 0); func_8004B414; f46 += f4E when pos.y differs from pos2.y; when the result has mask 0x1000, sound 0x117 unless f46 is already 0x180, and f46 = 0x180. When sub f4 is 0 or counts down to 0, an effect record from func_80031618 (when it gets one: kind 3, f2 = 0x83, f3 = 0) is placed with func_8002FFC4 from pos and fix, angle f56 + 0x800 and values from D_8011DF68[halfword at sub +2 & 3] and a random height. Sub flags |= 1 when the squared x and z distance to the point at sub +0x34 and +0x38 is under 0x800. After the switch (in every state) sound 0x116 when fA6 is 1. */
void func_80108430(StgRec *arg0) {
    Stg09Tail *s;
    StgFx *fx;
    s32 mask;
    s32 dx;
    s32 dz;

    s = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state++;
        arg0->fAC = 2;
        arg0->f44 = 0x180;
        arg0->f46 = 0x180;
        arg0->f4E = 0xC0;
        s->f4 = 8;
        func_8001DA8C(0x60D);
        /* fall through */
    case 1:
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)s + 0x34), arg0->f56, 0x60)) & 0xFFF; /* PS1-layout */
        func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
        mask = func_8004B414((u8 *)arg0);
        if (arg0->pos.y != ((StgMove *)arg0)->pos2.y) {
            arg0->f46 += arg0->f4E;
        }
        if (mask & 0x1000) {
            if (arg0->f46 != 0x180) {
                func_8001A008(0x117, 0, 0);
            }
            arg0->f46 = 0x180;
        }
        dx = arg0->pos.x - *(s16 *)((u8 *)s + 0x34); /* PS1-layout */
        dz = arg0->pos.z - *(s16 *)((u8 *)s + 0x38); /* PS1-layout */
        if (s->f4 == 0 || --s->f4 == 0) {
            fx = (StgFx *)func_80031618();
            if (fx != NULL) {
                fx->kind = 3;
                fx->f2 = 0x83;
                fx->f3 = 0;
                D_8011E968[0] = arg0->pos;
                D_8011E970[0] = ((StgMove *)arg0)->fix;
                func_8002FFC4((s16 *)D_8011E968, (s32 *)D_8011E970, (arg0->f56 + 0x800) & 0xFFF, D_8011DF68[*(u16 *)((u8 *)s + 2) & 3][0], /* PS1-layout: the halfword over f2 and cnt (the asm reads it with lhu) */
                              -((rand() & 0x1F) * 0x10), D_8011DF68[*(u16 *)((u8 *)s + 2) & 3][2]); /* PS1-layout */
                fx->f1C = D_8011E968[0].x;
                fx->f1E = D_8011E968[0].y;
                fx->f20 = D_8011E968[0].z;
            }
        }
        if (dx * dx + dz * dz < 0x800) {
            s->flags |= 1;
        }
        break;
    }
    if (arg0->fA6 == 1) {
        func_8001A008(0x116, 0, 0);
    }
}

extern u32 D_8011DF88[];
typedef void StgU8Fn(u8 *);
/* The per-frame wrapper of an actor slot whose group sits at +0x348 (the twin of st00 func_80104864 with the state handler row D_8011DF88): remembers the
 * animation (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at +0x34A,
 * runs the handler, restarts the animation (func_800322A8) if it changed it or else steps it (func_80032488), runs func_8002C8CC with 0x30 and 0x200 with
 * record flag bit 2 and, with record flag bit 1 and group flag 4, copies the 8 bytes at +0x180 to +0x354 and starts the effect func_800341BC on them.
 * Clears the word +0x35C. */
void func_8010870C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    Stg09Tail *s;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(u16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgU8Fn, D_8011DF88[arg0->f08])((u8 *)arg0);
    s = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    if (arg0->fAD != *(u8 *)&arg0->fAC) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (s->flags & 4)) {
        s->fC = *(P8 *)((u8 *)arg0 + 0x180); /* PS1-layout */
        func_800341BC((u8 *)s + 0xC /* PS1-layout */, 0x30, 0, 0x8000, arg0->f01, (u8 *)s + 0x14 /* PS1-layout */, s->f8 | 0x4880000, 0x800000, 0);
    }
    s->f14.w0 = 0;
}

/* Sets up an actor of this stage (`actor` is its record; the state table D_8011DF88 calls it with a byte pointer): clears its motion words, marks it live (f00 bit 1),
 * looks its entry up (func_8002F9C4) and fills the sub-record at +0x348 as func_80105870 does (flags 0xE, the clears, the +0x36C pair from the per-kind record
 * D_80098844[byte +2]); the halfword at +0x37C takes the actor's f1A-word (pos.w) and +0x37E = 4, and pos.w is cleared. The hit points f6E / fB0 / fB2 come from byte +8
 * of the per-kind record. Then it branches on byte +3: kind 1 with the scene flag (the number at +0x37C, Sce_flag_test) clear starts the actor in state 1 / 4 with the
 * state byte 0xFF and f00 bit 1 cleared; every other case puts the height on the ground (func_80048E6C) with f09 = 1 (0 for kind 0); both select animation 0
 * (func_800322A8). Ends with the colour f15E = 0x4210. What the sub-record's fields stand for is not decoded. Proposed name: Stg09_actor_init_b (docs/naming.md). */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st09_func_801088B0.c); not matched, 4 differing lines (docs/hard-m7-stops9.md). */
void func_80036478(u8 *, u8, u32);
s32 Sce_flag_test(u32);
extern u8 D_8011DFAC[];

void func_801088B0(u8 *obj) {
    StgRec *actor = (StgRec *)obj; /* the state table D_8011DF88 calls it with a byte pointer */
    s32 hit_points;

    actor->f54 = 0;
    actor->f58 = 0;
    *(u32 *)((u8 *)actor + 0x64) = 0; /* PS1-layout */
    actor->f00 |= 2;
    func_8002F9C4((u8 *)actor, NULL);
    actor->f158 = 0x02000200;
    *(u32 *)((u8 *)actor + 0x15C) = 0x200; /* PS1-layout */
    actor->sub.flags = 0xE;
    *(u32 *)((u8 *)actor + 0x34C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x350) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x35C) = 0; /* PS1-layout */
    *(u32 *)((u8 *)actor + 0x360) = 0; /* PS1-layout */
    func_80036478((u8 *)actor + 0x36C, PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[0xF], -0x60); /* PS1-layout */
    *(s16 *)((u8 *)actor + 0x37E) = 4; /* PS1-layout */
    *(s16 *)((u8 *)actor + 0x37C) = actor->pos.w; /* PS1-layout */
    actor->pos.w = 0;
    hit_points = PS1_P(u8, PS1_P(u32, D_80098844)[actor->f02])[8];
    actor->f78 = PS1_A(D_8011DFAC);
    actor->f10 = 0;
    actor->f6E = hit_points;
    actor->fB0 = hit_points;
    actor->fB2 = hit_points;
    switch (actor->f03) {
    case 0:
        actor->pos.y = func_80048E6C((u8 *)actor);
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        actor->f08 = 1;
        actor->f09 = 0;
        *(u16 *)((u8 *)actor + 0xA) = 0; /* PS1-layout: the state byte and the one after it */
        func_800322A8((u8 *)actor, 0, 0);
        break;
    case 1:
        if (Sce_flag_test(*(u16 *)((u8 *)actor + 0x37C)) == 0) { /* PS1-layout */
            actor->f08 = 1;
            actor->f09 = 4;
            actor->state = 0xFF;
            actor->f0B = 0;
            actor->f00 &= 0xFD;
            func_800322A8((u8 *)actor, 0, 0);
            actor->sub.flags = (actor->sub.flags | 0x40) & 0xFFF9;
            break;
        }
        /* fall through */
    default:
        actor->pos.y = func_80048E6C((u8 *)actor);
        actor->f20 = (u32)(s32)actor->pos.y << 16;
        actor->f08 = 1;
        actor->f09 = 1;
        *(u16 *)((u8 *)actor + 0xA) = 0; /* PS1-layout: the state byte and the one after it */
        func_800322A8((u8 *)actor, 0, 0);
        actor->f66 = 0;
        break;
    }
    actor->f15E = 0x4210;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801059D4", func_801088B0);
#endif

extern u32 D_8011DF94[];
s32 func_80109C94(StgRec *);
s32 func_80109BB8(StgRec *arg0);

/* The per-frame wrapper of an actor slot whose group sits at +0x348 (the twin of st00 func_80104BE4 with the state handler row D_8011DF94 and the helpers
 * func_80109C94 and func_80109BB8): group flag 0x20 sets or clears flag 0x10 from func_8003648C on +0x36C; flag 2 runs func_80109C94; the handler runs; flag 1
 * (state done) turns the states 4 and 5 into 3, state 3 into 2 with flag 0x10 and anything else into func_80109BB8, then clears +0xA and flag 1. Counts +0x352 down; with
 * flag 0x80 counts +0x37E down and on underflow starts an effect record (kind 5, 0x80, 0x41, the position) and the sound 0xA1 at +0x180. */
void func_80108A8C(u8 *h) {
    StgRec *arg0 = (StgRec *)h;
    Stg09Tail *s = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    StgFx *fx;

    if (s->flags & 0x20) {
        if (func_8003648C((u8 *)arg0 + 0x36C /* PS1-layout */, (u8 *)arg0) != 0) {
            s->flags |= 0x10;
        } else {
            s->flags &= 0xFFEF;
        }
    }
    if (s->flags & 2) {
        func_80109C94(arg0);
    }
    PS1_FN(StgFn, D_8011DF94[arg0->f09])(arg0);
    if (s->flags & 1) {
        switch (arg0->f09) {
        case 4: /* cases 4 and 5 keep separate identical bodies: sharing the labels changes 18 lines and the size */
            arg0->f09 = 3;
            break;
        case 5:
            arg0->f09 = 3;
            break;
        case 3:
            if (s->flags & 0x10) {
                arg0->f09 = 2;
                break;
            }
            /* fall through */
        default:
            func_80109BB8(arg0);
            break;
        }
        *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
        s->flags &= 0xFFFE;
    }
    if (s->fA != 0) {
        s->fA -= 1;
    }
    if (s->flags & 0x80) {
        *(u16 *)&s->f36 -= 1;
        if (s->f36 < 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x41;
                fx->f38 = arg0->pos;
            }
            func_80031824((u8 *)arg0);
            func_80047148(arg0, arg0->f180);
            func_8001A050(0xA1, (StgPos *)arg0->f180);
        }
    }
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80108C70(u8 *rec) {
    func_80031824(rec);
}

/* State 0: state 1, fAC = 0, sub f4 = 0x3C, f350 = 0, sub flags &= 0xFFDF; falls through. State 1: sub f4 counts down; when negative, sub flags |= 1. */
void func_80108C90(StgRec *arg0) {
    StgSub *sub;

    sub = &arg0->sub;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0;
        sub->f4 = 0x3C;
        arg0->f350 = 0;
        sub->flags = sub->flags & 0xFFDF;
        /* fall through */
    case 1:
        sub->f4 = sub->f4 - 1;
        if (sub->f4 < 0) {
            sub->flags = sub->flags | 1;
        }
        break;
    }
}

/* State 0: state 1, fAC = 1, f44 = 0x30, f4C = 4, sub f4 = 0x32, sub f6 = 0x19, f350 = 0, sub flags &= 0xFFDF; falls through. State 1: sub f6 counts down (when negative it is reset to 0x19 and f44 to 0x30); f56 += f66 (masked 0xFFF); func_8002FEA4 (f44, 0, 0); f44 += f4C; func_8004B414; pos.y = func_80048E6C, fix.y = that << 16. A hit with mask 0xF00 turns f56 by 0x800 and restores pos and fix from pos2 and fix2. When pos.y is greater than pos2.y by more than 0x20, pos and fix are restored, f09 = 4, the halfword at +0xA = 0 and the function returns; when pos.y is less than pos2.y by more than 0x20, f56 is turned by 0x800 and pos and fix are restored. Then sub f4 counts down; when negative, sub flags |= 1. */
void func_80108D0C(StgRec *arg0) {
    StgSub *sub;
    s32 hit;
    s32 y;
    s32 d;

    sub = &arg0->sub;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f44 = 0x30;
        arg0->f4C = 4;
        sub->f4 = 0x32;
        sub->f6 = 0x19;
        arg0->f350 = 0;
        sub->flags = sub->flags & 0xFFDF;
        /* fall through */
    case 1:
        sub->f6 = sub->f6 - 1;
        if (sub->f6 < 0) {
            sub->f6 = 0x19;
            arg0->f44 = 0x30;
        }
        arg0->f56 = (arg0->f56 + arg0->f66) & 0xFFF;
        func_8002FEA4((u8 *)arg0, arg0->f44, 0, 0);
        arg0->f44 = arg0->f44 + arg0->f4C;
        hit = func_8004B414((u8 *)arg0);
        y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = (u32)y << 16;
        if (hit & 0xF00) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        d = ((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y;
        if (d > 0x20) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            arg0->f09 = 4;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the halfword over state and f0B; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            return;
        }
        /* The turn-and-snap block is written in both arms (a single |d| test or a shared tail changes the branch layout and compare registers). */
        if (d >= 0) {
            if (d > 0x20) {
                arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
                ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            }
        } else if (((StgMove *)arg0)->pos2.y - ((StgMove *)arg0)->pos.y > 0x20) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        sub->f4 = sub->f4 - 1;
        if (sub->f4 < 0) {
            sub->flags = sub->flags | 1;
        }
        break;
    }
}

/* State 0: state 1, fAC = 2, f44 = 0x100, f4C = 0x10, sub f4 = 0xC, f350 = 0; falls through. State 1: sub f4 counts down (when negative, f44 = 0x100 and f4 = 0xC); f56 += func_80031BEC (pos, the player's pos, f56, 0x30), masked 0xFFF; func_8002FEA4 with fA6 (as a byte), 0, 0; f44 += f4C; func_8004B414; pos.y = func_80048E6C, f20 rebuilt. A hit with mask 0xF00 turns f56 by 0x800 and restores pos and fix from pos2 and fix2. When pos.y is greater than pos2.y by more than 0x20: pos and fix restored, f09 = 4, the halfword at +0xA = 0, fAC = fAD, return; when pos.y is less than pos2.y by more than 0x20, f56 turned by 0x800 and pos and fix restored. When f80 (as unsigned) <= 0x1E847 and func_80031DCC (fix, f56, 0x40, the player's fix, the player's rot.y, 0x400) is nonzero: f09 = 5, +0xA = 0, fAC = fAD, return. With sub flags mask 0x10 clear: sub flags = (flags | 1) & 0xFFDF. */
void func_80108F90(StgRec *arg0) {
    Stg09Tail *s;
    PL_WORK *pl;
    s32 hit;
    s32 d;

    s = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        arg0->f44 = 0x100;
        arg0->f4C = 0x10;
        s->f4 = 0xC;
        arg0->f350 = 0;
        /* fall through */
    case 1:
        s->f4--;
        if (s->f4 < 0) {
            arg0->f44 = 0x100;
            s->f4 = 0xC;
        }
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, 0x30)) & 0xFFF;
        func_8002FEA4((u8 *)arg0, (u8)arg0->fA6, 0, 0);
        arg0->f44 = arg0->f44 + arg0->f4C;
        hit = func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        if ((hit & 0xF00) != 0) {
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        d = arg0->pos.y - ((StgMove *)arg0)->pos2.y;
        if (d > 0x20) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            arg0->f09 = 4;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the state byte and the byte after it; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            arg0->fAC = arg0->fAD;
            return;
        }
        if ((d < 0 ? ((StgMove *)arg0)->pos2.y - arg0->pos.y : d) > 0x20) { /* |pos.y - pos2.y| */
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        if ((u32)arg0->f80 <= 0x1E847) {
            if (func_80031DCC((VECTOR *)&((StgMove *)arg0)->fix, arg0->f56, 0x40, (VECTOR *)&pl->fix, pl->rot.y, 0x400) != 0) {
                arg0->f09 = 5;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: the state byte and the byte after it; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
                arg0->fAC = arg0->fAD;
                return;
            }
        }
        if ((s->flags & 0x10) == 0) {
            s->flags = (s->flags | 1) & 0xFFDF;
        }
        break;
    }
}

INCLUDE_RODATA("asm/us/ovl/st09/nonmatchings/text_801059D4", D_8010014C);


/* State 0: state 1, fAC = 7, sub f4 = 0xC, f8 = 0, func_80036470 on sub +0x24; falls through. State 1: sub f4 counts down; when negative: state 2, fAC = (halfword at sub +2 & 1) + 0xC, f4 = 6, sub flags |= 0x20 and falls through; otherwise, while f4 >= 3, func_8002FEA4 (-0x50, 0, 0), func_8004B414, pos.y = func_80048E6C, f20 rebuilt, pos and fix restored from pos2 and fix2 when pos.y moved more than 0x20, and return. State 2: sub f4 counts down; when negative: state 3, fAC += 2, f4 = (halfword at sub +2 & 7) + 8, f6 = (that & 3) + 1 when func_80031DCC (+0x1C, f56, 0x400, the player's fix, the player's rot.y, 0x800) is nonzero, else (that & 7) + 3. State 3: sub f4 counts down; when negative, f6 counts down; when that is negative too: state 4, fAC += 2, f4 = 0xD and falls through; otherwise fAC ^= 1, f4 = (halfword at sub +2 & 7) + 7, return. While f4 is not negative: f6 = 0 when sub flags mask 0x10 is set, then return. State 4: func_8002FEA4 (0x33, 0, 0), func_8004B414, the pos.y reset and restore as in state 1; sub f4 counts down; when negative, sub flags |= 1. */
void func_80109260(StgRec *arg0) {
    Stg09Tail *sub;
    PL_WORK *pl;

    sub = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    pl = (PL_WORK *)D_800B51B0;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 7;
        sub->f4 = 0xC;
        sub->f8 = 0;
        func_80036470((u8 *)sub + 0x24); /* PS1-layout */
    case 1:
        sub->f4--;
        if (sub->f4 < 0) {
            arg0->state = 2;
            arg0->fAC = (sub->f2 & 1) + 0xC;
            sub->f4 = 6;
            sub->flags |= 0x20;
        } else {
            if (sub->f4 >= 3) {
                func_8002FEA4((u8 *)arg0, -0x50, 0, 0);
                func_8004B414((u8 *)arg0);
                arg0->pos.y = func_80048E6C((u8 *)arg0);
                arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
                /* the height difference tested as both signs spelled out: an abs() local compiles to one compare */
                if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
                    ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                    ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
                }
            }
            return;
        }
    case 2:
        sub->f4--;
        if (sub->f4 >= 0) {
            return;
        }
        arg0->state = 3;
        arg0->fAC += 2;
        sub->f4 = (*(u16 *)((u8 *)sub + 2) /* PS1-layout: f2 and cnt read together as a halfword (lhu) */ & 7) + 8;
        if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C) /* PS1-layout */, arg0->f56, 0x400, (VECTOR *)&pl->fix, pl->rot.y, 0x800) != 0) {
            sub->f6 = (*(u16 *)((u8 *)sub + 2) /* PS1-layout */ & 3) + 1;
        } else {
            sub->f6 = (*(u16 *)((u8 *)sub + 2) /* PS1-layout */ & 7) + 3;
        }
    case 3:
        sub->f4--;
        if (sub->f4 < 0) {
            sub->f6--;
            if (sub->f6 < 0) {
                arg0->state = 4;
                arg0->fAC += 2;
                sub->f4 = 0xD;
            } else {
                arg0->fAC ^= 1;
                sub->f4 = (*(u16 *)((u8 *)sub + 2) /* PS1-layout */ & 7) + 7;
                return;
            }
        } else {
            if (sub->flags & 0x10) {
                sub->f6 = 0;
            }
            return;
        }
    case 4:
        func_8002FEA4((u8 *)arg0, 0x33, 0, 0);
        func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        /* the height difference tested as both signs spelled out: an abs() local compiles to one compare */
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        sub->f4--;
        if (sub->f4 < 0) {
            sub->flags |= 1;
        }
        break;
    default:
        break;
    }
}

/* State 0xFF: waits for Sce_flag_test of the halfword at +0x37C to be nonzero, then f00 |= 2, sub flags |= 6, and runs state 0. State 0: state 1, fAC = 4; with sub flags mask 0x40 set: f44 = (halfword at sub +2 & 3) << 7, f46 = (1 - (that & 0x30)) << 4, f4E = (((that >> 3) & 6) + 1) << 4, flag mask 0x40 cleared; else f44 = 0x200, f46 = -0x100, f4E = 0x40, f56 &= 0xFFF. Then sub f4 = 0x10, f6 = 0, the halfword at sub +8 = 0, sub flags &= 0xFFD7; falls through. State 2: sub f4 counts down; when negative: state 1, f44 = 0x88, f46 = -0xF0, f4E = 0x30. Every state that gets here (0 and 0xFF by falling through, 1 and 2) then does func_8002FEA4 (f44, f46, 0), f46 += f4E, func_8004B414; a hit with mask 0xF00 sets f44 = 0; with mask 0x1000, sub f6 is incremented: at 1, state 2, fAC = 5, f44 = 0xF0, f46 = 0, f4E = 0, f4 = 2; else sub flags |= 9. */
void func_801095E8(StgRec *arg0) {
    StgTail348 *s = (StgTail348 *)((u8 *)arg0 + 0x348); /* PS1-layout */
    s32 v;

    switch (arg0->state) {
    case 0xFF:
        if (Sce_flag_test(*(u16 *)((u8 *)arg0 + 0x37C)) == 0) { /* PS1-layout */
            return;
        }
        arg0->f00 |= 2;
        s->flags |= 6;
        /* fall through */
    case 0:
        arg0->state = 1;
        arg0->fAC = 4;
        if (s->flags & 0x40) {
            arg0->f44 = (*(u16 *)((u8 *)s + 2) & 3) << 7; /* PS1-layout */
            arg0->f46 = (s32)((u32)(-(*(u16 *)((u8 *)s + 2) & 0x30) + 1) << 4);
            arg0->f4E = (((*(u16 *)((u8 *)s + 2) >> 3) & 6) + 1) << 4;
            s->flags &= 0xFFBF;
        } else {
            arg0->f44 = 0x200;
            arg0->f46 = -0x100;
            arg0->f4E = 0x40;
            arg0->f56 &= 0xFFF;
        }
        s->f4 = 0x10;
        s->f6 = 0;
        *(s16 *)((u8 *)s + 8) = 0; /* PS1-layout */
        s->flags &= 0xFFD7;
        /* fall through */
    case 2:
        s->f4 -= 1;
        if (s->f4 < 0) {
            arg0->state = 1;
            arg0->f44 = 0x88;
            arg0->f46 = -0xF0;
            arg0->f4E = 0x30;
        }
        /* fall through */
    case 1:
        break;
    default:
        return;
    }
    func_8002FEA4((u8 *)arg0, arg0->f44, arg0->f46, 0);
    arg0->f46 += arg0->f4E;
    v = func_8004B414((u8 *)arg0);
    if (v & 0xF00) {
        arg0->f44 = 0;
    }
    if (v & 0x1000) {
        s->f6 += 1;
        if (s->f6 == 1) {
            arg0->state = 2;
            arg0->fAC = 5;
            arg0->f44 = 0xF0;
            arg0->f46 = 0;
            arg0->f4E = 0;
            s->f4 = 2;
        } else {
            s->flags |= 9;
        }
    }
}

/* The word at +0x35C having mask 0x02000000 sets f350 = 0. State 0: state 1, fAC = 7, sub f4 = 9, sub f8 = byte +0xA of the record D_80098844[f02] translates to, sub flags &= 0xFFDF; falls through. State 1: sub f4 counts down; when negative, state 2, fAC = 8, f4 = 0xB and falls through; else func_8002FEA4 (-0x50, 0, 0), func_8004B414, pos.y = func_80048E6C, f20 rebuilt, pos and fix restored from pos2 and fix2 when pos.y moved more than 0x20, and return. State 2: sub f4 counts down; when negative: state 3, fAC = 9, f4 = -3, func_8002FEA4 (0x640, -0x5A0, 0), func_8004B414, sound 0xBA at pos. State 3: sub f4 counts up; pos.y -= f4 * f4 * 4 while f4 is negative, += after; f20 rebuilt; func_8002FEA4 (0x370, 0, 0); func_8004B414; mask 0xF00 sets f44 = 0; mask 0x1000: state 4, fAC = 0xA, f4 = 0xA, f8 = 0. After that, on every state-3 pass whatever the hits were, when the sub word at +0x35C has mask 0x02000000: f09 = 4, the halfword at +0xA = 0, f56 += 0x800 (masked 0xFFF), sub f8 = 0, return. State 4: func_8002FEA4 (0xA0, 0, 0), func_8004B414, the pos.y reset and restore as in state 1; sub f4 counts down; when <= 0, sub flags |= 1. */
void func_8010981C(StgRec *arg0) {
    Stg09Tail *sub;
    s32 hit;

    sub = (Stg09Tail *)((u8 *)arg0 + 0x348); /* PS1-layout */
    if (*(u32 *)((u8 *)arg0 + 0x35C) /* PS1-layout: the word over f35C and f35E */ & 0x02000000) {
        arg0->f350 = 0;
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 7;
        sub->f4 = 9;
        sub->f8 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA]; /* PS1-layout: byte +0xA of the translated per-kind record; stored before the flags clear */
        sub->flags &= 0xFFDF;
    case 1:
        sub->f4--;
        if (sub->f4 < 0) {
            arg0->state = 2;
            arg0->fAC = 8;
            sub->f4 = 0xB;
        } else {
            func_8002FEA4((u8 *)arg0, -0x50, 0, 0);
            func_8004B414((u8 *)arg0);
            arg0->pos.y = func_80048E6C((u8 *)arg0);
            arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
            /* the height difference tested as both signs spelled out: an abs() local compiles to one compare */
             if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
                 ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
                 ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
             }
            return;
        }
    case 2:
        sub->f4--;
        if (sub->f4 >= 0) {
            return;
        }
        arg0->state = 3;
        arg0->fAC = 9;
        sub->f4 = -3;
        func_8002FEA4((u8 *)arg0, 0x640, -0x5A0, 0);
        func_8004B414((u8 *)arg0);
        func_8001A050(0xBA, &arg0->pos);
        return;
    case 3:
        sub->f4++;
        if (sub->f4 < 0) {
            arg0->pos.y -= sub->f4 * sub->f4 * 4;
        } else {
            arg0->pos.y += sub->f4 * sub->f4 * 4;
        }
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        func_8002FEA4((u8 *)arg0, 0x370, 0, 0);
        hit = func_8004B414((u8 *)arg0);
        if (hit & 0xF00) {
            arg0->f44 = 0;
        }
        if (hit & 0x1000) {
            arg0->state = 4;
            arg0->fAC = 0xA;
            sub->f4 = 0xA;
            sub->f8 = 0;
        }
        if (sub->f14.w0 & 0x02000000) {
            arg0->f09 = 4;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout */
            arg0->f56 = (arg0->f56 + 0x800) & 0xFFF;
            sub->f8 = 0;
            return;
        }
        break;
    case 4:
        func_8002FEA4((u8 *)arg0, 0xA0, 0, 0);
        func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 0x10;
        /* the height difference tested as both signs spelled out: an abs() local compiles to one compare */
         if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
             ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
             ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
         }
        sub->f4--;
        if (sub->f4 <= 0) {
            sub->flags |= 1;
        }
        break;
    }
}

extern u8 D_8011DFB8[];

/* Picks a count n (0 to 4) by adding D_8011DFB8[0..3] until the sum exceeds the low nibble of the halfword at sub f2. f09 = 1, except n = 0 (f09 = 3). f66 = 0x10 for n = 1 and 2 (the n = 1 store of 0 is overwritten by the fallthrough), -0x10 for n = 3. Returns 1. */
s32 func_80109BB8(StgRec *arg0) {
    s32 limit = *(u16 *)&arg0->sub.f2 & 0xF;
    s16 acc = 0;
    s16 n = 0; /* asm: `sll v0,v1,16; sra v0,v0,16` narrows the counter (v1/v0) that an addiu steps */

    do {
        acc += D_8011DFB8[n];
        if (limit >= acc) {
            n++;
        } else {
            break;
        }
    } while (n < 4);

    arg0->f09 = 1;
    switch (n) {
    case 0:
        arg0->f09 = 3;
        break;
    case 1:
        arg0->f66 = 0;
        /* fallthrough */
    case 2:
        arg0->f66 = 0x10;
        break;
    case 3:
        arg0->f66 = -0x10;
        break;
    }
    return 1;
}

/* The hit reaction of an actor slot whose group sits at +0x348 (PS1-layout; called by st00's func_80104BE4 when group flag bit 1 is set; always returns 1): the word +0x35C gives the
 * damage (low 24 bits) and the hit modes (0x38000000; none: sound 0xA3). The damage is taken off +0x6E (the old value goes to +0xB2); at or below 0 the group flag 2 is cleared and
 * 0x88 set, and the damage becomes the step length of the descriptor (D_80098844 by the byte +2, byte +9). With group flag 8 the step counter +0x352 runs up by the damage:
 * below the length (and bit 0x20000000 clear) the sound is 0xA0, else sound 0xA2 and the turn: func_80031198 gives the bearing to the target (the record's position, or the
 * origin when group +0x22 bit 0 is clear) as the new yaw +0x56 (its opposite when the bearing is more than a quarter turn from the current yaw), +0x9 = 4 and +0xA, +0x352 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 at or above the length). Then +0x15E = 0x7FFF. The twin of st00's func_801041B0 for the group at +0x348.
 * The same function as st00's func_80105DEC (identical asm: tools/families.py). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a pointer to a local, taken at the start only to keep &origin in a saved register (D7, D10); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 423a9d9c3 is the equivalence proof (no functest). */
s32 func_80109C94(StgRec *rec) {
    SVECTOR origin = {0, 0, 0, 0};
    SVECTOR *to_origin = &origin; /* the pointer keeps &origin in a register (s2) from the start, as the original does; passing &origin directly rebuilds it at the call */
    StgTail348 *grp = (StgTail348 *)((u8 *)rec + 0x348); /* PS1-layout */
    u32 *hit_word = (u32 *)((u8 *)rec + 0x35C); /* PS1-layout: the word +0x35C, low 24 bits the damage, 0x38000000 the hit modes */
    s32 damage = *hit_word & 0xFFFFFF;
    /* bearing stays s16: with s32 the narrowing and scheduling around the call change (18 differing lines, 576 -> 560 B) */
    s16 bearing;

    if (damage != 0) {
        if (*hit_word & 0x38000000) {
            rec->fB2 = rec->f6E;
            if ((rec->f6E -= damage) <= 0) {
                grp->flags = (grp->flags & 0xFFFD) | 0x88;
                damage = PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9];
            }
            if (grp->flags & 8) {
                rec->f352 += damage;
                if ((*hit_word & 0x20000000) == 0 && (s16)rec->f352 < PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
                    func_8001A050(0xA0, &rec->pos);
                } else {
                    func_8001A050(0xA2, &rec->pos);
                    if (rec->f36A & 1) {
                        bearing = func_80031198((SVECTOR *)&rec->pos, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
                        if ((((rec->f56 - bearing) + 0x400) & 0xFFF) < 0x800) {
                            rec->f56 = bearing;
                        } else {
                            rec->f56 = (bearing + 0x800) & 0xFFF;
                        }
                    } else {
                        bearing = func_80031198(to_origin, (SVECTOR *)((u8 *)rec + 0x364)); /* PS1-layout: the target vector, f364 is its first halfword */
                        rec->f56 = bearing;
                    }
                    rec->f09 = 4;
                    *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout: state and f0B */
                    grp->fA = 0;
                }
            } else {
                s32 sound = 0xA2;

                if ((*hit_word & 0x20000000) == 0) {
                    sound = 0xA0;
                    if ((s16)rec->f352 >= PS1_P(u8, PS1_P(u32, D_80098844)[rec->f02])[9]) {
                        sound = 0xA2;
                    }
                }
                func_8001A050(sound, &rec->pos);
            }
            rec->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &rec->pos);
        }
    }
    return 1;
}
#else
INCLUDE_ASM("asm/us/ovl/st09/nonmatchings/text_801059D4", func_80109C94);
/* The 8 zero bytes of the original's rodata that its `SVECTOR origin = {0, 0, 0, 0}` copy reads; the asm names them (the C above compiled to the same bytes). */
const SVECTOR D_80100180 = {0, 0, 0, 0};
#endif

extern u32 D_8011DFBC[];
typedef void StgFnV1(StgRec *, s32);

/* Per-frame update: pos2, fix2 and rot2 take pos, fix and rot; calls the handler D_8011DFBC[f03] with the record and fix.w; with f00 mask 2, func_8002C8CC (0xC, 0x200, 0). */
void func_80109ED4(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    StgMove *m = (StgMove *)arg0;
    s32 temp_a1;

    *(Bytes8 *)&m->pos2 = *(Bytes8 *)&m->pos;
    m->fix2.x = m->fix.x;
    m->fix2.y = m->fix.y;
    m->fix2.z = m->fix.z;
    temp_a1 = m->fix.w;
    m->fix2.w = temp_a1;
    *(Bytes8 *)&m->rot2 = *(Bytes8 *)&m->rot;
    PS1_FN(StgFnV1, D_8011DFBC[arg0->f03])(arg0, temp_a1);
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0xC, 0x200, 0);
    }
}

extern u8 D_8011DFE4[];
extern u8 D_8011DFD8[];
void func_80036478(u8 *, u8, u32);
void *func_8010AB1C(void *, s32, s16, s16, s32);
/* Init: f54, f58 = 0, f64 = 0x40, f00 |= 6; func_8002F9C4 (0); f158 = 0x02000200, the word at +0x15C = 0x200, f15E = 0x4210; pos.y = func_80048E6C, f20 rebuilt; f78 = &D_8011DFE4, f10 = &D_8011DFD8; f44 = 0xA; f46, f48, f74 = 0; f308 = 0; the halfwords at +0x318 = -0x30 and +0x31A = -0x48, f31E = 0x48, f31C = 0, the word f30C = 0x08880000, f30A = 0; func_80036478 on +0x328 (0, -0x60). func_8010AB1C turns the offset (+0x318, +0x31A, f31C) by f56 into the point at +0x310, to which pos is then added. f09 = 0; f6E, fB0, fB2 = byte +8 of the record D_80098844[f02] translates to. */
void func_80109FA0(StgRec *arg0) {
    StgPos sp18;
    s32 h;
    s32 t;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f64 = 0x40;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    arg0->f20 = (u32)h << 0x10;
    arg0->f78 = (s32)PS1_A(D_8011DFE4);
    arg0->f10 = (s32)PS1_A(D_8011DFD8);
    arg0->f44 = 0xA;
    arg0->f46 = 0;
    arg0->f48 = 0;
    arg0->f74 = 0;
    arg0->f308 = 0;
    *(StgPos *)((u8 *)arg0 + 0x310) = arg0->pos; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x318) = -0x30; /* PS1-layout */
    *(s16 *)((u8 *)arg0 + 0x31A) = -0x48; /* PS1-layout */
    arg0->f31E = 0x48;
    arg0->f31C = 0;
    *(u32 *)&arg0->f30C = 0x08880000; /* PS1-layout */
    arg0->f30A = 0;
    func_80036478((u8 *)arg0 + 0x328, 0, -0x60);
    func_8010AB1C(&sp18, arg0->f56, *(s16 *)((u8 *)arg0 + 0x318), *(s16 *)((u8 *)arg0 + 0x31A), (s16)arg0->f31C);
    *(StgPos *)((u8 *)arg0 + 0x310) = sp18; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x310) += (u16)arg0->pos.x; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x312) += (u16)arg0->pos.y; /* PS1-layout */
    *(u16 *)((u8 *)arg0 + 0x314) += (u16)arg0->pos.z; /* PS1-layout */
    t = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8];
    arg0->f09 = 0;
    arg0->f6E = t;
    arg0->fB0 = t;
    arg0->fB2 = t;
}
