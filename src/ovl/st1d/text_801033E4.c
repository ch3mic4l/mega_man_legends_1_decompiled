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
#include "ovl/st1d_decls.h"

/* Per-frame step. Sets or clears mask 0x100 of the flags at 0x328 by func_800364B0(record + 0x34C,
 * record, (f56 + (u16)f364) & 0xFFF); func_80105318(record) when flags mask 0x02; f64 =
 * func_80031BEC(pos, player pos, (f56 + f3C) & 0xFFF, 0x40), added to the heading at 0x328+0x3C
 * when ((heading + (s16)f64 + 0x500) & 0xFFF) < 0xA00. Calls D_80114BB4[f09](record). When flags
 * mask 0x01: remaps f09 (6 to 8, 7 to 9, 4 to 1, 12 to 3, 8 and 9 to 4, 0/3/11/13 to 4 if flags
 * mask 0x100 else 0, other to 0), zeroes the halfword over state and f0B, clears mask 0x01. Counts
 * f34, f0A and f36 down while nonzero. When flags mask 0x800: f38 -= 1 and, once (s16)f38 < 0,
 * stores func_80031618() in f50, fills that effect record (kind 5, f2 0x80, f3 0x41, f38 = record
 * pos) if non-NULL, then func_80031824(record), func_80031988 on the objects at f44 and f48, f0F
 * |= 2 on the object at f40, func_80047228(record, f180, 0) and func_8001A050(0xA1, f180). */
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

/* Per-frame step of an object driven by the state-handler table D_80114BB4. Runs func_80105318 when flag 2 is set, advances the heading word
 * (f364), then calls the handler of the current state. When flag 1 is set the state moves on (6 -> 8, 7 -> 9, else 2) and the flag clears.
 * Counts down f0A; when the countdown at f36 (flag 0x800) goes negative it spawns an effect record (kind 5), releases the records at f44 and
 * f48 and the object itself, marks the record at f40 and starts sound 0xA1. */
void func_801036B0(StgRec *arg0) {
    Stg1dGrp328D *grp = (Stg1dGrp328D *)((u8 *)arg0 + 0x328); /* PS1-layout */

    if (grp->flags & 2) {
        func_80105318(arg0);
    }
    arg0->f364 = ((u16)arg0->f364 - 0x80 - (u8)arg0->f32A) & 0xFFF;
    PS1_FN(StgFn, D_80114BB4[arg0->f09])(arg0);
    if (grp->flags & 1) {
        switch (arg0->f09) { /* the state byte is read again here, not kept from the dispatch call: the call may change it */
        case 6:
            arg0->f09 = 8;
            break;
        case 7:
            arg0->f09 = 9;
            break;
        default:
            arg0->f09 = 2;
            break;
        }
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        grp->flags &= 0xFFFE;
    }
    if (grp->f0A != 0) {
        grp->f0A = grp->f0A - 1;
    }
    if (grp->flags & 0x800) {
        s32 left = *(u16 *)&grp->f36 - 1; /* the asm loads the countdown unsigned (lhu), the field is s16 */
        *(u16 *)&grp->f36 = left;
        if ((s16)left < 0) {
            StgFx *burst = (StgFx *)func_80031618();
            grp->f50 = PS1_A(burst); /* f50 is reloaded for each store below, as in the asm */
            if (burst != NULL) {
                PS1_P(StgFx, grp->f50)->kind = 5;
                PS1_P(StgFx, grp->f50)->f2 = 0x80;
                PS1_P(StgFx, grp->f50)->f3 = 0x41;
                PS1_P(StgFx, grp->f50)->f38 = ((StgMove *)arg0)->pos;
            }
            func_80031824((u8 *)arg0);
            func_80031988(PS1_P(u8, grp->f44));
            func_80031988(PS1_P(u8, grp->f48));
            PS1_P(StgRec, grp->f40)->f0F |= 2;
            func_80047228(arg0, arg0->f180, 1);
            func_8001A050(0xA1, (StgPos *)arg0->f180);
        }
    }
}

/* func_80031824(rec); then func_80031988 on the record at the word +0x36C and on the record at the word +0x370. */
void func_80103870(StgRec *arg0) {
    func_80031824((u8 *)arg0);
    func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x36C) /* PS1-layout */));
    func_80031988(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x370) /* PS1-layout */));
}

/* Switch on state. 0: state = 1; fAC = 0; f32C = 0x1E; f330 = 0; falls into 1. 1: the halfword at +0x32C is decremented; if it is then negative, the halfword at +0x328 gets the mask 1 ORed in. */
void func_801038B0(StgRec *arg0) {
    u16 *g = (u16 *)((u8 *)arg0 + 0x328); /* PS1-layout: the group at 0x328 as halfwords */

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0;
        arg0->f32C = 0x1E;
        arg0->f330 = 0;
        /* fallthrough */
    case 1:
        g[2]--;
        if ((s16)g[2] < 0) {
            g[0] |= 1;
        }
        return;
    }
}

/* The group at 0x328 of the record as func_80103920 sees it (PS1-layout, offsets from 0x328): the flags at the start, the countdown halfwords at +0x34 and
 * +0x36, the heading at +0x3C, the addresses of three objects at +0x40, +0x44 and +0x48, of the made record at +0x54 and of the player at +0x58, and the
 * hit mask word at +0x5C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x32];
    s16 f34;        /* 0x34 */
    s16 f36;        /* 0x36 */
    u8 pad38[0x4];
    u16 f3C;        /* 0x3C */
    u8 pad3E[0x2];
    u32 f40;        /* 0x40, address of an object (PS1_P) */
    u32 f44;        /* 0x44, address of an object (PS1_P) */
    u32 f48;        /* 0x48, address of an object (PS1_P) */
    u8 pad4C[0x8];
    u32 f54;        /* 0x54, address of the made record (PS1_P) */
    u32 f58;        /* 0x58, address of the player record (PS1_P) */
    s32 f5C;        /* 0x5C, the hit mask */
} Stg1dGrp328E;
PS1_LAYOUT(Stg1dGrp328E, 0x60);

s32 func_801052A0(StgRec *arg0);
/* The word at +0x380 = the address of Player_work; if f33C has the mask 0x02000000, f330 = 0. Switch on state. 0: state = 1; fAC = 1; f330 = 0; f35E = (f32A & 0x1F) + 0x10; if f03 == 0, f35C = 0x12C; falls into 1. 1: if fA6 == 2, func_8001A050(0xB6, &pos). f64 = func_80031BEC(&pos, the player pos, f56, 0x10); f56 = (f56 + f64) & 0xFFF; func_8002FEA4(rec, 0x100, 0, 0); the word at +0x384 = func_8004B414(rec); pos.y = func_80048E6C(rec); fix.y = pos.y << 16. If pos.y and pos2.y differ by 0x21 or more: f09 = 0xA, the halfword at +0x0A = 0, pos.y = pos2.y, fix.y = fix2.y, return. If the word at +0x384 has a bit in the mask 0xF00: pos = pos2, fix = fix2, f09 = 0xB, the halfword at +0x0A = 0, return. If f03 == 0 and the halfword at +0x35C is 0: f09 = 4, the halfword at +0x0A = 0, return. If f80 <= 0x1FFFF: f09 = 0xC, the halfword at +0x0A = 0; the halfword at +0x328 gets the mask 8 ORed in if fA4 < 0xF, else the mask 8 cleared; return. If f03 == 0 and the halfword at +0x35E is 0, and func_80031DCC(rec + 0x1C, f56, 0x100, the player fix, the player rot.y, 0x100) != 0: switch on func_801052A0(rec); 0: the halfword at +0x328 |= 0x40, then falls into 1: f09 = 0xC, the halfword at +0x0A = 0, the halfword at +0x328 |= 0x200, and the mask 8 set or cleared as above. If f03 == 1 and the halfword at +0x35C is 0, and func_80031DCC(rec + 0x1C, (f56 + the halfword at +0x364) & 0xFFF, 0x18, the player fix, the player rot.y, 0x300) != 0: the word at +0x37C = func_80031518() (an address). If it is not 0, in that new record: byte 0 = 1; byte 2 = 9; byte 3 = 0; the pos at +0x14 = this pos; its fix = this fix; func_8002FFC4(its +0x14, its +0x1C, (f56 + the halfword at +0x364) & 0xFFF, 0x6E0, -0xD00, 0); its f64 = f56. Then the halfword at +0x35C = 0x3C; f0F |= 1 on the record at the word +0x368; f09 = 0 on the records at the words +0x36C and +0x370. */
void func_80103920(StgRec *arg0) {
    Stg1dGrp328E *g = (Stg1dGrp328E *)((u8 *)arg0 + 0x328); /* PS1-layout */

    *(u32 *)((u8 *)arg0 + 0x380) = PS1_A(D_800B51B0); /* PS1-layout */
    if (arg0->f33C & 0x02000000) {
        arg0->f330 = 0;
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f330 = 0;
        arg0->f35E = (arg0->f32A & 0x1F) + 0x10;
        if (arg0->f03 == 0) {
            arg0->f35C = 0x12C;
        }
    case 1:
        if (arg0->fA6 == 2) {
            func_8001A050(0xB6, &arg0->pos);
        }
        arg0->f64 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&PS1_P(PL_WORK, g->f58)->pos, arg0->f56, 0x10);
        arg0->f56 = ((u16)arg0->f56 + arg0->f64) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x100, 0, 0);
        g->f5C = func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        /* `arg0->pos.y` is read 4 times: cached in a local it gives 17 differing lines (formlint) */
        ((StgMove *)arg0)->fix.y = (u32)(s32)arg0->pos.y << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            arg0->f09 = 0xA;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear */
            arg0->pos.y = ((StgMove *)arg0)->pos2.y;
            ((StgMove *)arg0)->fix.y = ((StgMove *)arg0)->fix2.y;
            return;
        }
        if (g->f5C & 0xF00) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            arg0->f09 = 0xB;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear */
            return;
        }
        if ((arg0->f03 == 0) && (g->f34 == 0)) {
            arg0->f09 = 4;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear */
            return;
        }
        if ((u32)arg0->f80 <= 0x1FFFFU) {
            arg0->f09 = 0xC;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear */
            if (arg0->fA4 < 0xF) {
                g->flags |= 8;
            } else {
                g->flags &= 0xFFF7;
            }
            return;
        }
        if ((arg0->f03 == 0) && (g->f36 == 0)) {
            if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), arg0->f56, 0x100, (VECTOR *)&PS1_P(PL_WORK, g->f58)->fix /* PS1-layout: the saved address is the player's record */, PS1_P(PL_WORK, g->f58)->rot.y, 0x100) != 0) {
                switch (func_801052A0(arg0)) {
                case 0:
                    g->flags |= 0x40;
                case 1:
                    arg0->f09 = 0xC;
                    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear */
                    g->flags |= 0x200;
                    if (arg0->fA4 < 0xF) {
                        g->flags |= 8;
                    } else {
                        g->flags &= 0xFFF7;
                    }
                    break;
                }
            }
        }
        if ((arg0->f03 == 1) && (g->f34 == 0)) {
            if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), (arg0->f56 + g->f3C) & 0xFFF, 0x18, (VECTOR *)&PS1_P(PL_WORK, g->f58)->fix /* PS1-layout: the saved address is the player's record */, PS1_P(PL_WORK, g->f58)->rot.y, 0x300) != 0) {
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
                    g->f34 = 0x3C;
                    PS1_P(StgRec, g->f40)->f0F |= 1;
                    PS1_P(StgRec, g->f44)->f09 = 0;
                    PS1_P(StgRec, g->f48)->f09 = 0;
                }
            }
        }
        break;
    }
}

extern u32 D_80098844;
s32 func_80031E60(u8 *a, s16 angA, s16 limA, u8 *b, s16 angB, s16 limB);
/* The word at +0x380 = the address of Player_work; if f33C has the mask 0x02000000, f330 = 0. Switch on state. 0: state = 1; fAC = 2; f330 = byte +0x0A of the descriptor at D_80098844[f02]; falls into 1. 1: if fA6 == 2, func_8001A050(0xB6, &pos). If the halfword at +0x328 does not have the mask 0x100: it gets the mask 1 ORed in, and the function ends. Otherwise func_8002FEA4(rec, 0x200, 0, 0); the word at +0x384 = func_8004B414(rec); pos.y = func_80048E6C(rec); fix.y = pos.y << 16. Then: if pos.y and pos2.y differ by 0x21 or more: f09 = 0xA, the halfword at +0x0A = 0, pos.y = pos2.y, fix.y = fix2.y. Else if the word at +0x384 has a bit in the mask 0xF00 or the word at +0x33C has the mask 0x02000000: pos = pos2, fix = fix2, f09 = 0xB, the halfword at +0x0A = 0. Else if f80 > 0x480000, with target = the record at the word +0x380: if func_80031E60(target + 0x1C, target f56, 0x800, rec + 0x1C, f56, 0x400) != 0: f09 = 0xD; the halfword at +0x0A = 0; the halfword at +0x328 gets the mask 8 ORed in if fA6 == 1, else the mask 8 cleared. */
void func_80103D6C(StgRec *arg0) {
    u8 *group = (u8 *)arg0 + 0x328; /* PS1-layout */
    StgRec *target;

    *(u32 *)((u8 *)arg0 + 0x380) = PS1_A(D_800B51B0); /* PS1-layout */
    if (arg0->f33C & 0x02000000) {
        arg0->f330 = 0;
    }
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 2;
        arg0->f330 = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[0xA]; /* PS1-layout: per-kind descriptor byte +0xA */
    case 1:
        if (arg0->fA6 == 2) {
            func_8001A050(0xB6, &arg0->pos);
        }
        if (!(*(u16 *)group & 0x100)) {
            *(u16 *)group |= 1;
            break;
        }
        func_8002FEA4((u8 *)arg0, 0x200, 0, 0);
        *(s32 *)(group + 0x5C) = func_8004B414((u8 *)arg0); /* PS1-layout */
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->fix.y = (u32)(s32)arg0->pos.y << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            arg0->f09 = 0xA;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
            arg0->pos.y = ((StgMove *)arg0)->pos2.y;
            ((StgMove *)arg0)->fix.y = ((StgMove *)arg0)->fix2.y;
        } else if ((*(s32 *)(group + 0x5C) & 0xF00) || (*(u32 *)(group + 0x14) & 0x02000000)) { /* PS1-layout */
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            arg0->f09 = 0xB;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
        } else if ((u32)arg0->f80 > 0x480000U) {
            target = PS1_P(StgRec, *(u32 *)(group + 0x58)); /* PS1-layout */
            if (func_80031E60((u8 *)target + 0x1C /* PS1-layout */, target->f56, 0x800, (u8 *)arg0 + 0x1C /* PS1-layout */, arg0->f56, 0x400) != 0) {
                arg0->f09 = 0xD;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
                if (arg0->fA6 == 1) {
                    *(u16 *)group |= 8;
                } else {
                    *(u16 *)group &= 0xFFF7;
                }
            }
        }
        break;
    }
}

/* If state == 0: state = 1; fAC = 0; f330 = 0. */
void func_80103FB4(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->state = 1U;
        arg0->fAC = 0;
        arg0->f330 = 0;
    }
}

/* The same body as st09 func_80101EA8 (a state handler that keeps turning toward a target; see there). */
void func_80103FD8(StgRec *actor) {
    u8 *group = (u8 *)actor + 0x328; /* PS1-layout */

    *(u32 *)((u8 *)actor + 0x380) = PS1_A(D_800B51B0); /* PS1-layout */
    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->fAC = 5;
        actor->f66 = func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)(PS1_P(u8, *(u32 *)((u8 *)actor + 0x380)) + 0x14), actor->f56, 0x800) >> 2; /* PS1-layout */
        actor->f32C = 4;
        actor->f330 = 0;
        PS1_P(u8, *(u32 *)((u8 *)actor + 0x368 /* PS1-layout */))[0xF] |= 1;
        PS1_P(u8, *(u32 *)((u8 *)actor + 0x36C /* PS1-layout */))[9] = 0;
        PS1_P(u8, *(u32 *)((u8 *)actor + 0x370 /* PS1-layout */))[9] = 0;
    case 1:
        *(s16 *)(group + 4) -= 1; /* PS1-layout */
        if (*(s16 *)(group + 4) < 0) { /* PS1-layout */
            *(u16 *)group |= 1;
        }
        actor->f56 = (actor->f56 + func_80031BEC((SVECTOR *)&actor->pos, (SVECTOR *)(PS1_P(u8, *(u32 *)(group + 0x58)) + 0x14), actor->f56, actor->f66 < 0 ? -actor->f66 : actor->f66)) & 0xFFF; /* PS1-layout */
        break;
    }
}

/* Switch on state. 0: state = 1; fAC = 5; f32C = 0x10; f330 = 0; falls into 1. 1: f56 = (f56 + 0x80) & 0xFFF; the halfword at +0x32C is decremented; if it is then 0 or negative, the halfword at +0x328 gets the mask 1 ORed in. */
void func_801040F8(StgRec *arg0) {
    u16 t;
    StgGrp328 *a1 = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 5;
        arg0->f32C = 0x10;
        arg0->f330 = 0;
        /* fallthrough */
    case 1:
        arg0->f56 = (u16)((u16)arg0->f56 + 0x80) & 0xFFF;
        t = (u16)a1->f04 - 1;
        a1->f04 = t;
        if ((s16)t <= 0) {
            a1->f00 = a1->f00 | 1;
        }
        break;
    }
}

/* A six-state handler of a pushed record: state 0 sets up (fAC 0x20, clears two flag bits of group f00, keeps the heading f56 in 0..0xFFF)
 * and nudges it back; 1 starts the push (f44 = -0x190) with a 3-tick countdown; 2 counts group f04 down and 3 keeps moving by (f44, f46); in 3 and 4
 * the hit mask of func_8004B414 (stored at group +0x5C) clears f44 on bits 0xF00 and leaves for state 4 / 5 on bit 0x1000 (state 4 ramps f46 up by
 * 16 per tick as f04 counts down); 5 counts f04 down and sets bit 0 of group f00 when it runs out. */
void func_80104180(StgRec *actor) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)actor + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 hit; /* the hit mask func_8004B414 returns: 0xF00 bits stop the push f44, 0x1000 ends the state */
    s32 elapsed;
    u32 count;
    s16 left; /* sign-extended halfword load of f04 (sll/sra 16) in the asm */

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->fAC = 0x20;
        group->f08 = 0;
        group->f00 &= 0xFFDF;
        actor->f56 &= 0xFFF;
        if (actor->f6E <= 0) {
            group->f00 &= 0xFFFB;
        }
        func_8002FEA4((u8 *)actor, -0x460, 0, 0);
        func_8004B414((u8 *)actor);
        break;
    case 1:
        actor->state = 2;
        actor->f44 = -0x190;
        actor->f46 = 0;
        group->f04 = 3;
        func_8002FEA4((u8 *)actor, actor->f44, -0x960, 0);
        func_8004B414((u8 *)actor);
        break;
    case 2:
        count = (u16)group->f04 - 1;
        group->f04 = count;
        if ((s16)count < 0) {
            actor->state = 3;
            actor->f46 = 0x158;
        }
        /* fallthrough */
    case 3:
        func_8002FEA4((u8 *)actor, actor->f44, actor->f46, 0);
        hit = func_8004B414((u8 *)actor);
        group->f5C = hit;
        if (hit != 0) {
            if (hit & 0xF00) {
                actor->f44 = 0;
            }
            if (group->f5C & 0x1000) { /* the reread of the stored mask is in the asm */
                actor->fAC = 0x21;
                actor->state = 4;
                actor->f44 = -0xA0;
                actor->f46 = 0;
                group->f04 = 6;
            }
        }
        break;
    case 4:
        left = group->f04;
        if (left != 0) {
            group->f04 = left - 1;
        }
        elapsed = 3 - (u16)group->f04;
        actor->f46 = (u32)elapsed << 4;
        func_8002FEA4((u8 *)actor, actor->f44, (s32)((u32)elapsed << 20) >> 12, 0);
        hit = func_8004B414((u8 *)actor);
        group->f5C = hit;
        if (hit != 0) {
            if (hit & 0xF00) {
                actor->f44 = 0;
            }
            if (group->f5C & 0x1000) { /* the reread of the stored mask is in the asm */
                actor->state = 5;
                group->f04 = 0xA;
            }
        }
        break;
    case 5:
        count = (u16)group->f04 - 1;
        group->f04 = count;
        if ((s16)count < 0) {
            group->f00 |= 1;
        }
        break;
    }
}

/* The mirror of func_80104180 (same six states, f44 push and f46 ramp with the opposite sign: f44 = +0x190 then +0xA0, nudge +0x460, fAC 0x1E / 0x1F,
 * -0x960 on the first move). State 4 ramps f46 up by 16 per tick as the group's f04 counts down; 5 sets bit 0 of group f00 when f04 runs out. */
void func_801043B8(StgRec *actor) {
    StgGrp328 *group = (StgGrp328 *)((u8 *)actor + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s32 hit; /* the hit mask func_8004B414 returns: 0xF00 bits stop the push f44, 0x1000 ends the state */
    s32 elapsed;
    u32 count;
    s16 left; /* sign-extended halfword load of f04 (sll/sra 16) in the asm */

    switch (actor->state) {
    case 0:
        actor->state = 1;
        actor->fAC = 0x1E;
        group->f08 = 0;
        group->f00 &= 0xFFDF;
        actor->f56 &= 0xFFF;
        if (actor->f6E <= 0) {
            group->f00 &= 0xFFFB;
        }
        func_8002FEA4((u8 *)actor, 0x460, 0, 0);
        func_8004B414((u8 *)actor);
        break;
    case 1:
        actor->state = 2;
        actor->f44 = 0x190;
        actor->f46 = 0;
        group->f04 = 3;
        func_8002FEA4((u8 *)actor, actor->f44, -0x960, 0);
        func_8004B414((u8 *)actor);
        break;
    case 2:
        count = (u16)group->f04 - 1;
        group->f04 = count;
        if ((s16)count < 0) {
            actor->state = 3;
            actor->f46 = 0x158;
        }
        /* fallthrough */
    case 3:
        func_8002FEA4((u8 *)actor, actor->f44, actor->f46, 0);
        hit = func_8004B414((u8 *)actor);
        group->f5C = hit;
        if (hit != 0) {
            if (hit & 0xF00) {
                actor->f44 = 0;
            }
            if (group->f5C & 0x1000) { /* the reread of the stored mask is in the asm */
                actor->fAC = 0x1F;
                actor->state = 4;
                actor->f44 = 0xA0;
                actor->f46 = 0;
                group->f04 = 6;
            }
        }
        break;
    case 4:
        left = group->f04;
        if (left != 0) {
            group->f04 = left - 1;
        }
        elapsed = 3 - (u16)group->f04;
        actor->f46 = (u32)elapsed << 4;
        func_8002FEA4((u8 *)actor, actor->f44, (s32)((u32)elapsed << 20) >> 12, 0);
        hit = func_8004B414((u8 *)actor);
        group->f5C = hit;
        if (hit != 0) {
            if (hit & 0xF00) {
                actor->f44 = 0;
            }
            if (group->f5C & 0x1000) { /* the reread of the stored mask is in the asm */
                actor->state = 5;
                group->f04 = 0xA;
            }
        }
        break;
    case 5:
        count = (u16)group->f04 - 1;
        group->f04 = count;
        if ((s16)count < 0) {
            group->f00 |= 1;
        }
        break;
    }
}

/* Step handler of a stage object: countdowns of 7, 6, 10 and 7 frames over states 1-4. During the third (state 3) it
 * follows the ground height (func_80048E6C) every frame and snaps back to the position saved at +0x2E if it drifts
 * more than 0x20 from it. When the fourth ends it sets bits 0x21 in the group flags. */
void func_801045F0(StgRec *rec) {
    Stg1dGrp328C *grp = (Stg1dGrp328C *)((u8 *)rec + 0x328); /* PS1-layout */
    s32 dy;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 0x1C;
        grp->f04 = 7;
        grp->f08 = 0;
        /* fallthrough */
    case 1:
        grp->f04 = grp->f04 - 1;
        if (grp->f04 >= 0) {
            return;
        }
        rec->state = 2;
        grp->f04 = 6;
        /* fallthrough */
    case 2:
        grp->f04 = grp->f04 - 1;
        if (grp->f04 >= 0) {
            return;
        }
        rec->state = 3;
        grp->f04 = 0xA;
        /* fallthrough */
    case 3:
        grp->f04 = grp->f04 - 1;
        if (grp->f04 < 0) {
            rec->state = 4;
            grp->f04 = 7;
            goto state4;
        }
        func_8002FEA4((u8 *)rec, 0xF0, 0, 0);
        func_8004B414((u8 *)rec);
        /* pos.y is reread from the record: a local holding it differs by 15 lines */
        rec->pos.y = func_80048E6C((u8 *)rec);
        rec->f20 = (u32)(s32)rec->pos.y << 16;
        dy = rec->pos.y - *(s16 *)((u8 *)rec + 0x2E); /* PS1-layout */
        if (dy >= 0) {
            if (dy < 0x21) {
                return;
            }
            goto snap_back;
        }
        if (*(s16 *)((u8 *)rec + 0x2E) - rec->pos.y >= 0x21) { /* PS1-layout */
snap_back:
            rec->f09 = 0xA;
            ((StgStateHw *)rec)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
            rec->pos.y = *(u16 *)((u8 *)rec + 0x2E); /* PS1-layout */
            rec->f20 = *(u32 *)&rec->f38;
        }
        return;
    case 4:
state4:
        grp->f04 = grp->f04 - 1;
        if (grp->f04 < 0) {
            grp->flags |= 0x21;
        }
        break;
    default:
        return;
    }
}

/* The group at 0x328 of the record as the actor slots of this file see it (PS1-layout, offsets from 0x328): flags, a countdown at +4, a halfword at +8,
 * the 8 bytes at +0xC and the word at +0x14 (the object func_800341BC is started on). */
typedef struct {
    u16 flags;    /* 0x00 */
    u8 pad02[2];
    u16 timer;    /* 0x04 */
    u8 pad06[2];
    u16 f08;      /* 0x08 */
    u8 pad0A[2];
    P8 fC;        /* 0x0C */
    u32 f14;      /* 0x14 */
    u32 f18;      /* 0x18: the near-object flags word that func_800341BC reads and writes at its sixth argument + 4 */
} Stg02Timer;
PS1_LAYOUT(Stg02Timer, 0x1C);
/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_801024C0 with a longer run; the byte +0xA is the phase, 0 falls into 1,
 * 1 into 2 and 2 into 3). Phase 0 sets the animation 0x1D and the group timer 0xD; phases 1 and 4 turn (func_8002FEA4 with -0x50 and -0x80), follow the ground
 * (func_80048E6C into y) and, when y is more than 0x20 from the saved y (+0x2E), restore the saved position and set +0x9 = 0xA and clear +0xA. Phases 1, 2, 3 count
 * the timer down into the next phase (timers 3, 8, 4); phase 4 sets the group flags 0x21 on underflow.
 * The same function as st09's func_8010265C (identical asm: tools/families.py). */
void func_8010478C(StgRec *arg0) {
    Stg02Timer *g = (Stg02Timer *)((u8 *)arg0 + 0x328); /* PS1-layout */
    s16 y; /* kept s16: s32 changes 8 lines */
    s16 y2; /* kept s16: s32 changes 5 lines */
    s32 d;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x1D;
        g->timer = 0xD;
        g->f08 = 0;
        /* fallthrough */
    case 1:
        g->timer--;
        if ((s16)g->timer < 0) {
            arg0->state = 2;
            g->timer = 3;
        } else {
            func_8002FEA4((u8 *)arg0, -0x50, 0, 0);
            func_8004B414((u8 *)arg0);
            arg0->pos.y = func_80048E6C((u8 *)arg0);
            arg0->f20 = (u32)(s32)arg0->pos.y << 16;
            y = arg0->pos.y;
            y2 = ((StgMove *)arg0)->pos2.y;
            d = y - y2;
            if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
                arg0->f09 = 0xA;
                *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: a halfword over state and f0B */
                arg0->pos.y = ((StgMove *)arg0)->pos2.y;
                arg0->f20 = ((StgMove *)arg0)->fix2.y;
            }
            return;
        }
        /* fallthrough */
    case 2:
        g->timer--;
        if ((s16)g->timer >= 0) {
            return;
        }
        arg0->state = 3;
        g->timer = 8;
        /* fallthrough */
    case 3:
        g->timer--;
        if ((s16)g->timer >= 0) {
            return;
        }
        arg0->state = 4;
        g->timer = 4;
        return;
    case 4:
        g->timer--;
        if ((s16)g->timer < 0) {
            g->flags |= 0x21;
        }
        func_8002FEA4((u8 *)arg0, -0x80, 0, 0);
        func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        y = arg0->pos.y;
        y2 = ((StgMove *)arg0)->pos2.y;
        d = y - y2;
        if (d >= 0 ? d >= 0x21 : y2 - y >= 0x21) {
            arg0->f09 = 0xA;
            *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout: a halfword over state and f0B */
            arg0->pos.y = ((StgMove *)arg0)->pos2.y;
            arg0->f20 = ((StgMove *)arg0)->fix2.y;
        }
        break;
    default:
        break;
    }
}

/* Per-frame step of an object that turns to face another record (the one at grp->f58) in four states. State 0 starts a 10-frame
 * ramp (f46 = 10 - countdown, used as the angle argument of func_8002FEA4); state 2 calls func_8002FEA4 and waits for bit 0x1000 of
 * func_8004B414; state 3 counts 3 frames, then picks the turn step (func_80031BEC angle to the target / 3); state 4 counts 3 more
 * frames (flag 1 is set when the count runs out) while turning the heading f56 by that step each frame, masked to 0xFFF. */
void func_80104974(StgRec *arg0) {
    Stg1dGrp328C *grp = (Stg1dGrp328C *)((u8 *)arg0 + 0x328); /* PS1-layout */
    s32 turn_step;

    *(u32 *)((u8 *)arg0 + 0x380) = PS1_A(D_800B51B0); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x11;
        grp->f04 = 0xA;
        grp->f08 = 0;
        /* fallthrough */
    case 1:
        grp->f04 = grp->f04 - 1;
        if (grp->f04 < 0) {
            arg0->state = 2;
        } else {
            arg0->f46 = 0xA - grp->f04;
        }
        /* fallthrough */
    case 2:
        func_8002FEA4((u8 *)arg0, 0, (s32)((u32)(s32)arg0->f46 << 7), 0);
        if (!(func_8004B414((u8 *)arg0) & 0x1000)) {
            break;
        }
        arg0->state = 3;
        arg0->fAC = 0x12;
        grp->f04 = 3;
        /* fallthrough */
    case 3:
        grp->f04 = grp->f04 - 1;
        if (grp->f04 >= 0) {
            break;
        }
        arg0->state = 4;
        arg0->f66 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)(PS1_P(u8, grp->f58) + 0x14), arg0->f56, 0x800) / 3; /* PS1-layout */
        grp->f04 = 3;
        /* fallthrough */
    case 4:
        grp->f04 = grp->f04 - 1;
        if (grp->f04 < 0) {
            grp->flags |= 1;
        }
        turn_step = arg0->f66;
        arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)(PS1_P(u8, grp->f58) + 0x14), arg0->f56, turn_step < 0 ? -turn_step : turn_step)) & 0xFFF; /* PS1-layout */
        break;
    }
}

/* Switch on state. 0: state = 1; fAC = 0x13; f32C = 0xD; f330 = 0; falls into 1. 1: the halfword at +0x32C is decremented. If it is then negative: state = 2, fAC = 0, the halfword at +0x32C = 6, and it falls into 2. Otherwise: func_8002FEA4(rec, -0xF0, 0, 0); func_8004B414(rec) (result unused); pos.y = func_80048E6C(rec); fix.y = pos.y << 16; if pos.y and pos2.y differ by 0x21 or more: f09 = 0xA, the state and f0B bytes = 0, pos.y = pos2.y, fix.y = fix2.y; then, whether or not that ran, returns. 2: the halfword at +0x32C is decremented; if it is then negative, the halfword at +0x328 gets the mask 1 ORed in. */
void func_80104B20(StgRec *arg0) {
    u16 *g = (u16 *)((u8 *)arg0 + 0x328); /* PS1-layout: the group at 0x328 as halfwords */
    s32 dy;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x13;
        arg0->f32C = 0xD;
        arg0->f330 = 0;
        /* fallthrough */
    case 1:
        g[2]--;
        if ((s16)g[2] < 0) {
            arg0->state = 2;
            arg0->fAC = 0;
            g[2] = 6;
        } else {
            func_8002FEA4((u8 *)arg0, -0xF0, 0, 0);
            func_8004B414((u8 *)arg0);
            ((StgMove *)arg0)->pos.y = func_80048E6C((u8 *)arg0);
            ((StgMove *)arg0)->fix.y = (u32)(s32)(((StgMove *)arg0)->pos.y) << 16;
            dy = ((StgMove *)arg0)->pos.y - ((StgMove *)arg0)->pos2.y;
            if (dy >= 0 ? dy >= 0x21 : ((StgMove *)arg0)->pos2.y - ((StgMove *)arg0)->pos.y >= 0x21) {
                arg0->f09 = 0xA;
                ((StgStateHw *)arg0)->state_f0B = 0; /* matching: the combined state/f0B halfword clear (two named byte clears change seven listing lines and add 4 bytes) */
                ((StgMove *)arg0)->pos.y = ((StgMove *)arg0)->pos2.y;
                ((StgMove *)arg0)->fix.y = ((StgMove *)arg0)->fix2.y;
            }
            return;
        }
        /* fallthrough */
    case 2:
        g[2]--;
        if ((s16)g[2] < 0) {
            g[0] |= 1;
        }
        break;
    }
}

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
        /* rereads pos.y from the record: a local holding it differs by 15 lines */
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
                PL_WORK *pl = PS1_P(PL_WORK, g->f58);

                if (func_80031DCC((VECTOR *)((u8 *)arg0 + 0x1C /* PS1-layout */), (arg0->f56 + g->f3C) & 0xFFF, 0x18, (VECTOR *)&pl->fix /* PS1-layout: the saved address is the player's record */, pl->rot.y, 0x300) != 0) {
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
                    arg0->f56 = arg0->f56 + 0x400;
                } else {
                    arg0->f56 = arg0->f56 - 0x400;
                }
                arg0->f56 = arg0->f56 & 0xFFF;
            }
            g->flags &= 0xFFBF;
        }
        break;
    }
}

/* The group at 0x328 as func_80102F30 sees it (PS1-layout, offsets from 0x328): flags at the start, the countdown at +4, a halfword at +8, the player record's address at +0x58 and
 * the bounce mask returned by func_8004B414 at +0x5C. */
typedef struct {
    u16 flags;      /* 0x00 */
    u8 pad02[0x2];
    s16 f04;        /* 0x04 */
    u8 pad06[0x2];
    s16 f08;        /* 0x08 */
    u8 pad0A[0x4E];
    u32 f58;        /* 0x58, address of the player record (PS1_P) */
    u32 f5C;        /* 0x5C, func_8004B414's result */
} Stg09Grp328D;
PS1_LAYOUT(Stg09Grp328D, 0x60);
/* A four-state handler of an actor slot (func_80102B4C's sibling; the group at +0x328 again, the player's address stored at +0x380): states 0 and 1 count the group's +4 down from 6 and move the
 * record by +0x180 (func_8002FEA4) until the heading (func_80048E6C) is more than 0x20 from the saved one at +0x2E (the position is restored, +9 = 0xA and state 0) or a bounce
 * mask (0xF00 of func_8004B414) sets +9 = 0xB; when the count runs out state 2 counts 4 more, then state 3 turns the record's heading (+0x56) toward the player by a third of the
 * bearing (+0x66) per step and sets group flag 1 when its count (3) runs out.
 * The same function as st09's func_80102F30 (identical asm: tools/families.py). */
void func_80105060(StgRec *arg0) {
    Stg09Grp328D *g = (Stg09Grp328D *)((u8 *)arg0 + 0x328); /* PS1-layout */
    s32 d;
    s32 lim;

    *(u32 *)((u8 *)arg0 + 0x380) = PS1_A(D_800B51B0); /* PS1-layout */
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        if (g->flags & 8) {
            arg0->fAC = 0x1B;
        } else {
            arg0->fAC = 0x17;
        }
        g->f04 = 6;
        g->f08 = 0;
        /* fallthrough */
    case 1:
        g->f04 = g->f04 - 1;
        if (g->f04 < 0) {
            arg0->state = 2;
            g->f04 = 4;
            goto slide;
        }
        func_8002FEA4((u8 *)arg0, 0x180, 0, 0);
        g->f5C = func_8004B414((u8 *)arg0);
        arg0->pos.y = func_80048E6C((u8 *)arg0);
        arg0->f20 = (u32)(s32)arg0->pos.y << 16;
        d = arg0->pos.y - *(s16 *)((u8 *)arg0 + 0x2E); /* PS1-layout */
        if (d >= 0) {
            if (d < 0x21) {
                goto bounce;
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
bounce:
        if (g->f5C & 0xF00) {
            arg0->f09 = 0xB;
            ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout */
        }
        return;
    case 2:
slide:
        g->f04 = g->f04 - 1;
        if (g->f04 < 0) {
            arg0->state = 3;
            arg0->f66 = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)(PS1_P(u8, g->f58) + 0x14) /* PS1-layout */, arg0->f56, 0x800) / 3;
            g->f04 = 3;
            /* fallthrough */
    case 3:
            g->f04 = g->f04 - 1;
            if (g->f04 < 0) {
                g->flags |= 1;
            }
            lim = arg0->f66;
            arg0->f56 = (arg0->f56 + func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)(PS1_P(u8, g->f58) + 0x14) /* PS1-layout */, arg0->f56, lim < 0 ? -lim : lim)) & 0xFFF;
        }
        break;
    }
}

/* f64 = 0. For the field at +0x374 counting from 0 while it is below 2: f64 += D_80114BFC[that field]; stops early if (s16)f64 > (the halfword at +0x32A & 0xF). Returns the field at +0x374. */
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

extern u8 D_80114C00[];
/* Takes the masked address bits of f33C as a tick and stores it in the word at +0x374; does nothing more when it is 0. Otherwise, if f33C has mask 0x38000000: copies f6E to fB2, subtracts the tick from f6E, and when f6E is then <= 0 sets the halfword at +0x328 to (it & 0xFFFD) | 0x820 and reloads the word at +0x374 from byte 9 of the per-kind descriptor D_80098844[f02]. When the halfword at +0x328 has mask 0x20: adds the tick to f332, and when f33C has mask 0x20000000 or f332 has reached descriptor byte 9, plays sound 0xA2 and, by the halfword at +0x34A (mask 1), turns f56 toward func_80031198 of the position and the point at +0x344 (or of D_80114C00 and that point) with f09 = 6 or 7, then clears the state/f0B halfword and the halfword at +0x332; else plays sound 0xA0. Without mask 0x20 it plays 0xA2 or 0xA0 by the same test. Sets f15E = 0x7FFF. Without mask 0x38000000 it plays sound 0xA3. Returns 1. */
s32 func_80105318(StgRec *arg0) {
    u8 *group = (u8 *)arg0 + 0x328; /* PS1-layout */
    s32 id;
    s32 tick;

    tick = arg0->f33C & PSX_TAG_ADDR_MASK;
    *(u32 *)((u8 *)arg0 + 0x374) = tick; /* PS1-layout */
    if (tick != 0) {
        if (arg0->f33C & 0x38000000) {
            arg0->fB2 = arg0->f6E;
            arg0->f6E -= *(u32 *)((u8 *)arg0 + 0x374); /* PS1-layout */
            if (arg0->f6E <= 0) {
                *(u16 *)group = (*(u16 *)group & 0xFFFD) | 0x820;
                *(u32 *)((u8 *)arg0 + 0x374) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9]; /* PS1-layout */
            }
            if (*(u16 *)group & 0x20) {
                arg0->f332 += *(u32 *)((u8 *)arg0 + 0x374); /* PS1-layout */
                if ((arg0->f33C & 0x20000000) || !(arg0->f332 < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9])) { /* PS1-layout: per-kind descriptor byte +9 */
                    func_8001A050(0xA2, &arg0->pos);
                    if (*(u16 *)(group + 0x22) & 1) { /* PS1-layout */
                        arg0->f64 = func_80031198((SVECTOR *)&arg0->pos, (SVECTOR *)((u8 *)arg0 + 0x344)); /* PS1-layout */
                        if ((((arg0->f56 - arg0->f64) + 0x400) & 0xFFF) < 0x800) {
                            arg0->f09 = 6;
                            arg0->f56 = (u16)arg0->f64;
                        } else {
                            arg0->f09 = 7;
                            arg0->f56 = ((u16)arg0->f64 + 0x800) & 0xFFF;
                        }
                    } else {
                        arg0->f64 = func_80031198((SVECTOR *)D_80114C00, (SVECTOR *)((u8 *)arg0 + 0x344)); /* PS1-layout */
                        if ((((arg0->f64 - arg0->f56) + 0x400) & 0xFFF) < 0x800) {
                            arg0->f09 = 7;
                            arg0->f56 = (u16)arg0->f64;
                        } else {
                            arg0->f09 = 6;
                            arg0->f56 = ((u16)arg0->f64 + 0x800) & 0xFFF;
                        }
                    }
                    *(u16 *)((u8 *)arg0 + 0xA) = 0; /* PS1-layout; matching: the combined halfword clear (two named byte clears change the code and grow the function) */
                    *(u16 *)(group + 0xA) = 0; /* PS1-layout */
                } else {
                    func_8001A050(0xA0, &arg0->pos);
                }
            } else {
                if ((arg0->f33C & 0x20000000) || !(arg0->f332 < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[9])) { /* PS1-layout: per-kind descriptor byte +9 */
                    id = 0xA2;
                } else {
                    id = 0xA0;
                }
                func_8001A050(id, &arg0->pos);
            }
            arg0->f15E = 0x7FFF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

extern u32 D_80114C08[];

/* Per-frame step of a stage object (an outer ObjCall handler; kind not shown): copies fAC to fAD, saves the previous position,
 * fixed-point position and rotation, sets f15E to 0x4210 and a random halfword at f32A, runs the state handler
 * D_80114C08[f08], restarts the animation when fAC changed or steps it, calls func_8002C8CC with 0x30 when f00 bit 1 is set,
 * and with f00 bit 0 and group flag 4 fires func_800341BC (0x50) from the group at +0x328. The group word +0x14 is cleared
 * every frame. */
void func_80105580(ObjHdr *h) {
    StgRec *obj = (StgRec *)h;
    St1dRec328 *grp = (St1dRec328 *)((u8 *)obj + 0x328); /* PS1-layout */

    obj->fAD = obj->fAC;
    ((StgMove *)obj)->pos2 = ((StgMove *)obj)->pos;
    ((StgMove *)obj)->fix2 = ((StgMove *)obj)->fix;
    ((StgMove *)obj)->rot2 = ((StgMove *)obj)->rot;
    obj->f15E = 0x4210;
    obj->f32A = rand();
    PS1_FN(StgFn, D_80114C08[obj->f08])(obj);
    if (obj->fAD != (u8)obj->fAC) {
        func_800322A8((u8 *)obj, (u8)obj->fAC, 0);
    } else {
        func_80032488(obj);
    }
    if (obj->f00 & 2) {
        func_8002C8CC((u8 *)obj, 0x30, 0x200, 0);
    }
    if ((obj->f00 & 1) && (grp->flags & 4)) {
        grp->pos = *(StgPos *)&obj->f180[0]; /* PS1-layout */
        func_800341BC((u8 *)grp + 0xC /* PS1-layout */, 0x50, 0, 0x8000, obj->f01, (u8 *)grp + 0x14 /* PS1-layout */, grp->f08 | 0x04880000, 0x800000, 0);
    }
    grp->f14 = 0;
}

/* Init: clears f54, f58, f64 (as a word), ang.x and ang.y, sets mask 2 in f00, calls func_8002F9C4(rec, 0), sets f158 = 0x02000200 and the word at +0x15C = 0x200. In the group at +0x328: f00 = 0 if f03 has mask 0x20, else 0xE; f04 and f06 cleared, then f06 = 1 if f0C has mask 0x10; f08/f0A, f14 and f18 cleared; func_80036478(+0x34C, descriptor byte [f06 * 16 + 0xF], -0x60); f34, f36 cleared; f38 = 4; f3A = pos.w; f40, f44, f48 cleared. Sets f6E, fB0 and fB2 to (descriptor byte [f06 * 16 + 8] << 4) * ((f0F & 0x7F) + 1), f10 = 0 and f78 = D_80114C40. If f03 has mask 0x40: f08 = 1, f09 = 8, clears the state/f0B halfword, raises pos.y by 0x20 (fix.y = pos.y << 16), func_800322A8(rec, 0xC, 0). Else pos.y = func_80048E6C(rec) (fix.y = pos.y << 16), f08 = 1, f09 = 0, clears the state/f0B halfword, func_800322A8(rec, 0, 0). Ends with f15E = 0x4210. */
#ifdef NON_MATCHING
void func_80105724(StgRec *arg0) {
    StgGrp328 *s;
    s32 v;
    s32 y;

    arg0->f54 = 0;
    arg0->f58 = 0;
    *(u32 *)((u8 *)arg0 + 0x64) = 0; /* PS1-layout: f64 as u32 */
    ((StgMove *)arg0)->ang.x = 0;
    ((StgMove *)arg0)->ang.y = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    /* device: cast word store at +0x15C, refused 2026-11-04 */
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    if (arg0->f03 & 0x20) {
        s->f00 = 0;
    } else {
        s->f00 = 0xE;
    }
    *(u32 *)((u8 *)s + 4) = 0; /* PS1-layout: a word over f04 and f06 */
    if (arg0->f0C & 0x10) {
        s->f06 = 1;
    }
    *(u32 *)((u8 *)s + 8) = 0; /* PS1-layout: a word over f08 and f0A */
    s->f14 = 0;
    s->f18 = 0;
    func_80036478((u8 *)s + 0x24 /* PS1-layout: the address of +0x24 of the sub-record at +0x328 passed to func_80036478 as a byte pointer */, PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[s->f06 * 16 + 0xF], -0x60);
    s->f34 = 0;
    s->f36 = 0;
    s->f38 = 4;
    s->f3A = (u16)arg0->pos.w;
    s->f40 = 0;
    s->f44 = 0;
    s->f48 = 0;
    v = (PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[s->f06 * 16 + 8] << 4) * ((arg0->f0F & 0x7F) + 1);
    arg0->f10 = 0;
    arg0->f78 = PS1_A(D_80114C40);
    arg0->f6E = v;
    arg0->fB0 = v;
    arg0->fB2 = v;
    if (arg0->f03 & 0x40) {
        arg0->f08 = 1;
        arg0->f09 = 8;
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)arg0)->pos.y += 0x20;
        ((StgMove *)arg0)->fix.y = ((u32)((StgMove *)arg0)->pos.y) << 16;
        func_800322A8((u8 *)arg0, 0xC, 0);
    } else {
        y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = (u32)y << 16;
        arg0->f08 = 1;
        arg0->f09 = 0;
        ((StgStateHw *)arg0)->state_f0B = 0; /* PS1-layout: a halfword over state and f0B */
        func_800322A8((u8 *)arg0, 0, 0);
    }
    arg0->f15E = 0x4210;
}
#else
INCLUDE_ASM("asm/us/ovl/st1d/nonmatchings/text_801033E4", func_80105724);
#endif

/* Per-frame update. Flags are the halfword at +0x328. When f03 lacks mask 0x20 and func_8003648C(+0x34C, rec) is nonzero, sets flags mask 0x10, else clears it. Flags mask 2: calls func_801074C4(rec). Calls D_80114C14[f09](rec). Flags mask 1: switch on f09. 1: f09 = f0E. 6: f09 = 5 when f6E < 0x33, else 9 when flags mask 0x10 is set, else func_801072C0(rec). Others: f09 = 9 when mask 0x10 is set, else func_801072C0(rec). Then clears the state/f0B halfword, mask 0x40 of f03 and flags mask 1. Decrements f34, f36 and f0A (group at +0x328) when nonzero. Flags mask 0x40: decrements f38, and once it is negative gets a node from func_80031618 into f40; when non-null sets its kind 5, f2 0x80, f3 0x41 and f38 = the position of rec; then, whether or not it was non-null, func_80031824(rec), func_80047228(rec, f180, f06) and sound 0xA1 at f180. */
void func_80105914(StgRec *arg0) {
    Stg1dGrp328D *s = (Stg1dGrp328D *)((u8 *)arg0 + 0x328); /* PS1-layout */
    StgFx *fx;

    if (!(arg0->f03 & 0x20) && (func_8003648C((u8 *)arg0 + 0x34C /* PS1-layout */, (u8 *)arg0) != 0)) {
        arg0->f328 |= 0x10;
    } else {
        s->flags &= 0xFFEF;
    }
    if (s->flags & 2) {
        func_801074C4(arg0);
    }
    PS1_FN(StgFn, D_80114C14[arg0->f09])(arg0); /* NEEDED: `arg0->f09` is read again at each of its 2 uses, as the original does: a local for it changes 24 differing lines */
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
        u32 t = s->f38 - 1;
        s->f38 = t;
        if ((s16)t < 0) {
            fx = (StgFx *)func_80031618();
            s->f40 = PS1_A(fx);
            if (fx != NULL) {
                PS1_P(StgFx, s->f40)->kind = 5; /* NEEDED: `s->f40` is read again at each of its 4 uses, as the original does: a local for it changes 17 differing lines, size 612 -> 600 B */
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

/* Calls func_80031824(rec). */
void func_80105B78(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

/* Switch on state. 0: state = 1 (2 when f03 has mask 0x80), fAC = 0, f32C = 0x1E, f330 = 0, clears mask 0x80 of f03, then falls into 1. 1: decrements f04 of the group at +0x328 and sets mask 1 in its f00 when it goes negative. 2: sets mask 0x20 in f328. Then sets f09 = 3 and clears the state/f0B halfword when: f03 has mask 0x20 and Sce_flag_test(f362) is nonzero; or f03 lacks mask 0x20 and either f80 (unsigned) is <= 0x31FFFF or the masked address bits of f33C are nonzero. */
void func_80105B98(StgRec *rec) {
    s32 test_result;
    /* u16 kept: widening `remaining` to u32/s32 gives 1 differing line (formlint) */
    u16 remaining;
    StgGrp328 *group;

    group = (StgGrp328 *)((u8 *)rec + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    switch (rec->state) {
    case 0:
        rec->state = 1;
        if (rec->f03 & 0x80) {
            rec->state = 2;
        }
        rec->fAC = 0;
        rec->f32C = 0x1E;
        rec->f330 = 0;
        rec->f03 = (rec->f03 & 0x7F);
        /* fallthrough */
    case 1:
        remaining = group->f04 - 1;
        group->f04 = remaining;
        if ((s16)remaining < 0) {
            group->f00 |= 1;
            return;
        }
        return;
    case 2:
        rec->f328 |= 0x20;
        if (rec->f03 & 0x20) {
            test_result = Sce_flag_test((u32)(u16)rec->f362);
            goto block_15;
        }
        if ((u32)rec->f80 > 0x31FFFFU) {
            test_result = rec->f33C & PSX_TAG_ADDR_MASK;
block_15:
            if (test_result != 0) {
                goto block_16;
            }
        } else {
block_16:
            rec->f09 = 3;
            ((StgStateHw *)rec)->state_f0B = 0;
        }
        break;
    }
}

/* Switch on state. 0: state = 1, fAC = 1, f66 = the absolute value of func_80031BEC(pos, D_800B51C4, f56, 0x800) >> 3, group f04 (at +0x328) = 8, group f08 = 0, then falls into 1. 1: decrements group f04 and sets mask 1 in group f00 when it goes negative; step = func_80031BEC(pos, D_800B51C4, f56, f66) is stored in group f44 and f56 = (f56 + step) & 0xFFF. */
void func_80105CC8(StgRec *arg0) {
    StgGrp328 *s = (StgGrp328 *)((u8 *)arg0 + 0x328); /* PS1-layout: the sub-record at +0x328, viewed as StgGrp328 */
    s16 step;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        arg0->f66 = (u32)(func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0 ? -func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)
                                                                                      : func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800)) >> 3;
        s->f04 = 8;
        s->f08 = 0;
    case 1:
        s->f04 -= 1;
        if ((s16)(u16)s->f04 < 0) {
            s->f00 |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, arg0->f66);
        s->f44 = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        break;
    }
}

/* Switch on state. 0: state = 1, fAC = 1, clears the halfword at +0x330, falls into 1. 1: when fA6 is 1 plays sound 0xB0 at the position; f56 = (f56 + f66) & 0xFFF; func_8002FEA4(rec, 0x34, 0, 0); stores func_8004B414(rec) in the word at +0x370; sets pos.y = func_80048E6C(rec) (fix.y = pos.y << 16). When pos.y differs from pos2.y by 0x21 or more: copies pos2 to pos and fix2 to fix, f09 = 1, clears the state/f0B halfword and sets f0E = 4 if the halfword at +0x328 has mask 0x10, else 2. Else, when the word at +0x370 has mask 0xF00, does the same stores (f09, halfword clear, f0E) without the copies. Else, when the halfword at +0x328 has mask 0x10, sets mask 1 in it. */
void func_80105DF4(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    s32 height;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        rec->fAC = 1;
        *(s16 *)((u8 *)rec + 0x330) = 0; /* PS1-layout */
    case 1:
        if (rec->fA6 == 1) {
            func_8001A050(0xB0, &rec->pos);
        }
        rec->f56 = (rec->f56 + rec->f66) & 0xFFF;
        func_8002FEA4((u8 *)rec, 0x34, 0, 0);
        *(s32 *)(group + 0x48) = func_8004B414((u8 *)rec); /* PS1-layout */
        height = func_80048E6C((u8 *)rec);
        rec->pos.y = height;
        ((StgMove *)rec)->fix.y = (u32)height << 16;
        if (rec->pos.y - ((StgMove *)rec)->pos2.y >= 0 ? rec->pos.y - ((StgMove *)rec)->pos2.y >= 0x21 : ((StgMove *)rec)->pos2.y - rec->pos.y >= 0x21) {
            ((StgMove *)rec)->pos = ((StgMove *)rec)->pos2;
            ((StgMove *)rec)->fix = ((StgMove *)rec)->fix2;
            rec->f09 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout; matching: the combined state/f0B halfword clear (two named byte clears change nine listing lines and grow the function by 8 bytes) */
            if (*(u16 *)group & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(s32 *)(group + 0x48) & 0xF00) { /* PS1-layout; the arms of the height jump above and of these bits are two copies of the same stores, as the asm has them (not merged into one tail) */
            rec->f09 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout; matching: the combined state/f0B halfword clear (two named byte clears change nine listing lines and grow the function by 8 bytes) */
            if (*(u16 *)group & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(u16 *)group & 0x10) {
            *(u16 *)group |= 1;
        }
        break;
    }
}
