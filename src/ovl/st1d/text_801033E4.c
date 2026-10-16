#include "nearobj.h"
#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "scene.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "plwork.h"
#include "gamehelpers.h"
#include "stgturn.h"
#include "playerpos.h"
#include "psyq/libgpu.h"
#include "gte.h"
#include "actorhelpers.h"
void func_800322A8(u8 *, s32, s32);
void func_8010E068(u8 *);
void func_8010944C(u8 *);
void func_80031988(u8 *arg0);
void func_800319F4(u8 *arg0);
void func_80031A4C(u8 *arg0);
void func_800318D8(u8 *arg0);
void func_80031824(u8 *arg0);
void func_8003187C(u8 *arg0);
extern s8 D_800B5320;
extern s32 D_801140A4;
extern s32 D_80114244;
extern s32 D_801142A4;
extern s32 D_801142CC;
extern s32 D_8011430C;
extern s32 D_80114394;
void func_80100288(void);
extern s32 D_800989FC;
void func_80100460(void);
extern s8 D_800C1B62[];
extern s8 D_800C1B61[];
extern u32 D_80114A28[];
extern u8 D_800989F8[];
void func_80100470(void);
void func_8001E460(s32 arg0, s32 arg1, s32 arg2);
void func_801004C4(StgRec *h);
void func_80100554(StgRec *h);
void func_801005E4(StgRec *h);
void func_80100674(StgRec *arg0);
void func_8010067C(StgRec *arg0);
void func_80100684(StgRec *arg0);
extern u32 D_80114A68[];
void func_8010068C(ObjHdr *h);
void func_80100E38(StgRec *h);
extern u32 D_80114A80[];
void func_80100FE0(StgRec *arg0);
void func_8010253C(u8 *arg0);
void func_801027AC(StgRec *h);
extern u32 D_80114AA8[];
/* PS1-layout: the halfword at +0x430 counts frames up to 0x5A, then the byte at +0xAC is set to 4; before that the handler at
 * D_80114AA8[byte +9] runs on the record. */
void func_801029F4(StgRec *h);
void func_80102A84(StgRec *h);
void func_80102B08(StgRec *arg0);
extern u8 D_80114AB0[];
extern u8 D_80114AB2[];
extern u8 D_80114AB4[];
extern u8 D_80114AB6[];
/* PS1-layout: a table of 10-byte rows indexed by the byte at +0x438; the halfwords at +0x14, +0x18, +0x420 and +0x424 are set from
 * the rows, and the words at +0x1C and +0x20 from the halfwords at +0x14 and +0x16 (shifted up by 16). */
void func_80102D5C(u8 *arg0);
s32 rsin(s32);
s32 rcos(s32);
/* PS1-layout: the halfword at +0x56 advances by +0x426 (masked to 12 bits); the halfwords at +0x14 and +0x18 are +0x420 and +0x424
 * moved by the sine and cosine of the angle at +0x428 scaled by +0x42A, and the words at +0x1C, +0x20 and +0x24 are the halfwords
 * at +0x14, +0x16 and +0x18 shifted up by 16. */
void func_80102E10(u8 *arg0);
void func_80102EC0(u8 *arg0);
/* The group at 0x328 of the record as func_801033E4 and func_80105914 see it (PS1-layout, offsets from 0x328): the flags at the start, the halfword at +6
 * (a table index, func_80047228's argument), the countdown halfwords at +0xA, +0x34, +0x36 and +0x38, the heading at +0x3C, the addresses of three objects at
 * +0x40, +0x44 and +0x48 and of the made effect record at +0x50 (the latter two functions' StgFx pool slot). */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x4];
    s16 f06;        /* 0x06 */
    u8 pad08[0x2];
    s16 f0A;        /* 0x0A */
    u8 pad0C[0x28];
    s16 f34;        /* 0x34 */
    s16 f36;        /* 0x36 */
    u16 f38;        /* 0x38 */
    u8 pad3A[0x2];
    u16 f3C;        /* 0x3C */
    u8 pad3E[0x2];
    u32 f40;        /* 0x40, address of an object (PS1_P) */
    u32 f44;        /* 0x44, address of an object (PS1_P) */
    u32 f48;        /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x4];
    u32 f50;        /* 0x50, address of the made effect record (PS1_P) */
} Stg1dGrp328D;
PS1_LAYOUT(Stg1dGrp328D, 0x54);

void func_80105318(StgRec *arg0);
extern u32 D_80114BB4[];

void func_801033E4(StgRec *arg0) {
    PL_WORK *pl;
    Stg1dGrp328D *s = (Stg1dGrp328D *)((u8 *)arg0 + 0x328); /* PS1-layout */
    s32 step;
    s32 base;
    u16 v;
    u16 n;

    if (func_800364B0((u8 *)arg0 + 0x34C /* PS1-layout */, (u8 *)arg0, (arg0->f56 + (u16)arg0->f364) & 0xFFF) != 0) {
        v = arg0->f328 | 0x100;
    } else {
        v = arg0->f328 & 0xFEFF;
    }
    arg0->f328 = v;
    if (s->flags & 2) {
        func_80105318(arg0);
    }
    pl = (PL_WORK *)D_800B51B0;
    base = (arg0->f56 + s->f3C) & 0xFFF; /* kept in an s32 local: passed inline, the halfword f56 loads as lhu */
    step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, base, 0x40);
    arg0->f64 = step;
    n = s->f3C;
    if (((n + (s16)step + 0x500) & 0xFFF) < 0xA00) {
        s->f3C = n + step;
    }
    PS1_FN(StgFn, D_80114BB4[arg0->f09])(arg0);
    if (s->flags & 1) {
        switch (arg0->f09) {
        case 6:
            arg0->f09 = 8;
            break;
        case 7:
            arg0->f09 = 9;
            break;
        case 4:
            arg0->f09 = 1;
            break;
        case 12:
            arg0->f09 = 3;
            break;
        case 0:
        case 3:
        case 11:
        case 13:
            if (s->flags & 0x100) {
                arg0->f09 = 4;
            } else {
                arg0->f09 = 0;
            }
            break;
        case 8:
        case 9:
            arg0->f09 = 4;
            break;
        default:
            arg0->f09 = 0;
            break;
        }
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        s->flags &= 0xFFFE;
    }
    if (s->f34 != 0) {
        s->f34 = s->f34 - 1;
    }
    if (s->f0A != 0) {
        s->f0A = s->f0A - 1;
    }
    if (s->f36 != 0) {
        s->f36 = s->f36 - 1;
    }
    if (s->flags & 0x800) {
        u16 t = s->f38 - 1;
        s->f38 = t;
        if ((s16)t < 0) {
            StgFx *fx = (StgFx *)func_80031618();
            s->f50 = PS1_A(fx);
            if (fx != NULL) {
                PS1_P(StgFx, s->f50)->kind = 5;
                PS1_P(StgFx, s->f50)->f2 = 0x80;
                PS1_P(StgFx, s->f50)->f3 = 0x41;
                PS1_P(StgFx, s->f50)->f38 = ((StgMove *)arg0)->pos;
            }
            func_80031824((u8 *)arg0);
            func_80031988(PS1_P(u8, s->f44));
            func_80031988(PS1_P(u8, s->f48));
            PS1_P(StgRec, s->f40)->f0F |= 2;
            func_80047228(arg0, arg0->f180, 0);
            func_8001A050(0xA1, (StgPos *)arg0->f180);
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801036B0);

void func_80103870(StgRec *arg0) {
    func_80031824((u8 *)arg0);
    func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x36C) /* PS1-layout */));
    func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x370) /* PS1-layout */));
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801038B0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80103920);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80103D6C);

void func_80103FB4(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state = 1U;
        arg0->fAC = 0;
        arg0->f330 = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80103FD8);

void func_801040F8(StgRec *arg0) {
    u16 t;
    u8 *a1 = (u8 *)arg0 + 0x328; /* PS1-layout */

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 5;
        arg0->f32C = 0x10;
        arg0->f330 = 0;
        /* fallthrough */
    case 1:
        arg0->f56 = (u16)((u16)arg0->f56 + 0x80) & 0xFFF;
        t = *(u16 *)(a1 + 4) - 1;
        *(u16 *)(a1 + 4) = t;
        if ((s16)t <= 0) {
            *(u16 *)a1 = *(u16 *)a1 | 1;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80104180);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801043B8);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_801045F0);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_8010478C);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80104974);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80104B20);

#include "stgmove.h"
s32 func_80031DCC(u8 *a, s32 b, s32 c, u8 *d, s32 e, s32 f);

/* The group at 0x328 of the record as func_80104C7C sees it (PS1-layout, offsets from 0x328): the flags at the start, a countdown halfword at +4 and a
 * second halfword at +8, the heading at +0x3C, the addresses of three objects at +0x40, +0x44 and +0x48, of the made record at +0x54 and of the player at +0x58. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 f04;        /* 0x04 */
    u8 pad06[0x2];
    s16 f08;        /* 0x08 */
    u8 pad0A[0x32];
    u16 f3C;        /* 0x3C */
    u8 pad3E[0x2];
    u32 f40;        /* 0x40, address of an object (PS1_P) */
    u32 f44;        /* 0x44, address of an object (PS1_P) */
    u32 f48;        /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x8];
    u32 f54;        /* 0x54, address of the made record (PS1_P) */
    u32 f58;        /* 0x58, address of the player record (PS1_P) */
} Stg1dGrp328C;
PS1_LAYOUT(Stg1dGrp328C, 0x5C);

/* A five-state handler of an actor slot whose group sits at +0x328 (it stores the player's address at +0x380): states 0 and 1 count the group's +4 down and move
 * the record by +0x200 (func_8002FEA4) until the heading (func_80048E6C) is more than 0x20 from the saved one at +0x2E (then the position is restored, +9 = 0xA and
 * state 0), or the count runs out (state 2); state 2 slides it and, on a bounce (mask 0x1000), plays effect 0xB8 and, when group flag 0x200 and the player is within
 * range, makes a record at +0x354/+0x37C; state 3 waits for flag 0x40; state 4 sets flag 1 and turns the heading by 0x400 (flag 8 picks the side). */
void func_80104C7C(StgRec *arg0) {
    Stg1dGrp328C *g = (Stg1dGrp328C *)((u8 *)arg0 + 0x328); /* PS1-layout */
    s32 d;
    s32 n;
    s32 v;

    *(u32 *)((u8 *)arg0 + 0x380) = PS1_A(D_800B51B0); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        if (g->flags & 8) {
            arg0->fAC = 0x18;
            arg0->f48 = -0x1C;
        } else {
            arg0->fAC = 0x14;
            arg0->f48 = 0x1C;
        }
        g->f04 = 5;
        g->f08 = 0;
        /* fallthrough */
    case 1:
        g->f04 = g->f04 - 1;
        if (g->f04 < 0) {
            arg0->state = 2;
            arg0->fAC = arg0->fAC + 1;
            g->f04 = 0xA;
            func_8001A050(0xB7, &arg0->pos);
            return;
        }
        func_8002FEA4((u8 *)arg0, 0x200, 0, 0);
        func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        d = arg0->pos.y - *(s16 *)((u8 *)arg0 + 0x2E); /* PS1-layout */
        if (d >= 0) {
            if (d < 0x21) {
                return;
            }
            goto snap_back; /* both distance tests reach the same snap-back code */
        }
        if (*(s16 *)((u8 *)arg0 + 0x2E) - arg0->pos.y >= 0x21) { /* PS1-layout */
snap_back:
            arg0->f09 = 0xA;
            ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
            arg0->pos.y = *(u16 *)((u8 *)arg0 + 0x2E); /* PS1-layout */
            arg0->f20 = *(u32 *)&arg0->f38;
            return;
        }
    default:
        return;
    case 2:
        v = (u16)g->f04 - 1;
        n = 5 - v;
        g->f04 = v;
        arg0->f46 = n * 4;
        func_8002FEA4((u8 *)arg0, 0, (s32)((u32)n << 18) >> 12, arg0->f48 * 0x10);
        if (func_8004B414((u8 *)arg0) & 0x1000) {
            func_8001A050(0xB8, &arg0->pos);
            if (g->flags & 0x200) {
                if (func_80031DCC((u8 *)arg0 + 0x1C /* PS1-layout */, (arg0->f56 + g->f3C) & 0xFFF, 0x18, (u8 *)&PS1_P(PL_WORK, g->f58)->fix /* PS1-layout: the saved address is the player's record */, PS1_P(PL_WORK, g->f58)->rot.y, 0x300) != 0) {
                    g->flags &= 0xFDFF;
                    g->f54 = PS1_A(func_80031518());
                    if (g->f54 != 0) {
                        /* PS1-layout: the made record's bytes 0, 2 and 3 are stored through its address (PS1_P) */
                        *PS1_P(u8, g->f54) = 1;
                        PS1_P(u8, g->f54)[2] = 9;
                        PS1_P(u8, g->f54)[3] = 0;
                        *(StgPos *)(PS1_P(u8, g->f54) + 0x14) = arg0->pos; /* PS1-layout */
                        ((StgMove *)PS1_P(u8, g->f54))->fix = ((StgMove *)arg0)->fix;
                        func_8002FFC4((s16 *)(PS1_P(u8, g->f54) + 0x14) /* PS1-layout */, (s32 *)(PS1_P(u8, g->f54) + 0x1C) /* PS1-layout */, (arg0->f56 + g->f3C) & 0xFFF, 0x6E0, -0xD00, 0);
                        PS1_P(StgRec, g->f54)->f64 = arg0->f56;
                        PS1_P(StgRec, g->f40)->f0F |= 1;
                        PS1_P(StgRec, g->f44)->f09 = 0;
                        PS1_P(StgRec, g->f48)->f09 = 0;
                    }
                }
            }
            arg0->state = 3;
            arg0->fAC = arg0->fAC + 1;
            g->f04 = 4;
            return;
        }
        break;
    case 3:
        g->f04 = g->f04 - 1;
        if ((g->f04 < 0) && (g->flags & 0x40)) {
            arg0->state = 4;
            g->f04 = 0xF;
        }
        /* fallthrough */
    case 4:
        g->f04 = g->f04 - 1;
        if (g->f04 < 0) {
            g->flags |= 1;
            if (g->flags & 0x40) {
                if (g->flags & 8) {
                    arg0->f56 = (u16)arg0->f56 + 0x400;
                } else {
                    arg0->f56 = (u16)arg0->f56 - 0x400;
                }
                arg0->f56 = (u16)arg0->f56 & 0xFFF;
            }
            g->flags &= 0xFFBF;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105060);

extern u8 D_80114BFC[];
s32 func_801052A0(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout */

    arg0->f64 = 0;
    for (s->f4C = 0; s->f4C < 2; s->f4C++) {
        arg0->f64 += D_80114BFC[s->f4C];
        if ((s16) arg0->f64 > (s->f02 & 0xF)) {
            break;
        }
    }
    return s->f4C;
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105318);

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105580);

void func_8002F9C4(u8 *, u8 *);
void func_80036478(u8 *, u8, u32);
extern u32 D_80098844;
extern u8 D_80114C40[];
s32 func_80048E6C(u8 *);
void func_80105724(StgRec *arg0) {
    u8 *s;
    s32 v;
    s32 y;

    *(u16 *)((u8 *)arg0 + 0x54) = 0;
    *(u16 *)((u8 *)arg0 + 0x58) = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0;
    *(u32 *)((u8 *)arg0 + 0x44) = 0;
    *(u32 *)((u8 *)arg0 + 0x48) = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    s = (u8 *)arg0 + 0x328;
    if (arg0->f03 & 0x20) {
        *(u16 *)s = 0;
    } else {
        *(u16 *)s = 0xE;
    }
    *(u32 *)(s + 4) = 0;
    if (arg0->f0C & 0x10) {
        *(s16 *)(s + 6) = 1;
    }
    *(u32 *)(s + 8) = 0;
    *(u32 *)(s + 0x14) = 0;
    *(u32 *)(s + 0x18) = 0;
    func_80036478(s + 0x24, PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xF], -0x60);
    *(u16 *)(s + 0x34) = 0;
    *(u16 *)(s + 0x36) = 0;
    *(u16 *)(s + 0x38) = 4;
    *(u16 *)(s + 0x3A) = *(u16 *)((u8 *)arg0 + 0x1A);
    *(u32 *)(s + 0x40) = 0;
    *(u16 *)(s + 0x44) = 0;
    *(u32 *)(s + 0x48) = 0;
    v = (PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 8] << 4) * ((arg0->f0F & 0x7F) + 1);
    arg0->f10 = 0;
    arg0->f78 = PS1_A(D_80114C40);
    *(u16 *)((u8 *)arg0 + 0x6E) = v;
    *(u16 *)((u8 *)arg0 + 0xB0) = v;
    *(u16 *)((u8 *)arg0 + 0xB2) = v;
    if (arg0->f03 & 0x40) {
        arg0->f08 = 1;
        arg0->f09 = 8;
        *(u16 *)&arg0->state = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)arg0)->pos.y += 0x20;
        ((StgMove *)arg0)->fix.y = ((u32)((StgMove *)arg0)->pos.y) << 16;
        func_800322A8((u8 *)arg0, 0xC, 0);
    } else {
        y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = (u32)y << 16;
        arg0->f08 = 1;
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0, 0);
    }
    arg0->f15E = 0x4210;
}

s32 func_8003648C(void *, u8 *);
void func_801072C0(StgRec *);
s32 func_801074C4(StgRec *arg0);
extern u32 D_80114C14[];

void func_80105914(StgRec *arg0) {
    Stg1dGrp328D *s = (Stg1dGrp328D *)((u8 *)arg0 + 0x328); /* PS1-layout */
    StgFx *fx;
    s32 pad[1]; /* unused: pads the frame to the original size */

    if (!(arg0->f03 & 0x20) && (func_8003648C((u8 *)arg0 + 0x34C /* PS1-layout */, (u8 *)arg0) != 0)) {
        arg0->f328 |= 0x10;
    } else {
        s->flags &= 0xFFEF;
    }
    if (s->flags & 2) {
        func_801074C4(arg0);
    }
    PS1_FN(StgFn, D_80114C14[arg0->f09])(arg0);
    if (s->flags & 1) {
        switch (arg0->f09) {
        case 1:
            arg0->f09 = arg0->f0E;
            break;
        case 6:
            if (arg0->f6E < 0x33) {
                arg0->f09 = 5;
            } else if (s->flags & 0x10) {
                arg0->f09 = 9;
            } else {
                func_801072C0(arg0);
            }
            break;
        default:
            if (s->flags & 0x10) {
                arg0->f09 = 9;
            } else {
                func_801072C0(arg0);
            }
            break;
        }
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        arg0->f03 &= 0xBF;
        s->flags &= 0xFFFE;
    }
    if (s->f34 != 0) {
        s->f34 = s->f34 - 1;
    }
    if (s->f36 != 0) {
        s->f36 = s->f36 - 1;
    }
    if (s->f0A != 0) {
        s->f0A = s->f0A - 1;
    }
    if (s->flags & 0x40) {
        u16 t = s->f38 - 1;
        s->f38 = t;
        if ((s16)t < 0) {
            fx = (StgFx *)func_80031618();
            s->f40 = PS1_A(fx);
            if (fx != NULL) {
                PS1_P(StgFx, s->f40)->kind = 5;
                PS1_P(StgFx, s->f40)->f2 = 0x80;
                PS1_P(StgFx, s->f40)->f3 = 0x41;
                PS1_P(StgFx, s->f40)->f38 = ((StgMove *)arg0)->pos;
            }
            func_80031824((u8 *)arg0);
            func_80047228(arg0, arg0->f180, s->f06);
            func_8001A050(0xA1, (StgPos *)arg0->f180);
        }
    }
}

void func_80105B78(u8 *arg0) {
    func_80031824(arg0);
}

s32 func_8001DA58(u32 n);
void func_80105B98(StgRec *arg0) {
    s32 var_v0;
    u16 temp_v0;
    u16 *temp_a0;

    temp_a0 = (u16 *)((u8 *)arg0 + 0x328); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        if (arg0->f03 & 0x80) {
            arg0->state = 2;
        }
        arg0->fAC = 0;
        arg0->f32C = 0x1E;
        arg0->f330 = 0;
        arg0->f03 = (u8)(arg0->f03 & 0x7F);
        /* fallthrough */
    case 1:
        temp_v0 = temp_a0[2] - 1;
        temp_a0[2] = temp_v0;
        if ((s16)temp_v0 < 0) {
            temp_a0[0] |= 1;
            return;
        }
        return;
    case 2:
        arg0->f328 |= 0x20;
        if (arg0->f03 & 0x20) {
            var_v0 = func_8001DA58((u32)(u16)arg0->f362);
            goto block_15;
        }
        if ((u32)arg0->f80 > 0x31FFFFU) {
            var_v0 = arg0->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (var_v0 != 0) {
                goto block_16;
            }
        } else {
block_16:
            arg0->f09 = 3;
            *(u16 *)((u8 *)arg0 + 0x0A) = 0; /* PS1-layout */
        }
        break;
    }
}

void func_80105CC8(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f66 = (u32)(func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0 ? -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)
                                                                                      : func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)) >> 3;
        *(s16 *)(s + 4) = 8;
        *(s16 *)(s + 8) = 0;
    case 1:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f66);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105DF4);
