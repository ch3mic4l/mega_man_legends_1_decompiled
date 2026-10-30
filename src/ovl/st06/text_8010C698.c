#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgqueue.h"
#include "psyq/libc.h"
#include "actoranim.h"
#include "scene.h"
#include "memmap.h"
#include "objhdr.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st06_decls.h"
void func_8010CCC8(StgRec *arg0);
void func_8010CF08(StgRec *arg0, s32 arg1);
void func_8010CC40(StgRec *arg0, s32 arg1);

/* The same body as st1b func_801054DC (an actor state handler: 0 setup, 1 turn and settle on the ground, 2 wait, 3 add func_80031BEC(player pos, own pos, f56, f64) to f56, 4 and 5 play
 * animations 4 and 3, 6 hold 0x258 above the ground, 8 turn by func_80031D5C). `probe` is the value the probe helper fills in and its consumer reads; its meaning
 * is not read. The actor is unidentified, so it keeps its address name. */
void func_8010C698(StgRec *actor, s32 arg1) {
    u32 probe;
    s32 turn;
    s32 ground_y;
    s32 ground_y2;
    s32 ground_y3;
    s32 turn_8;
    u8 *sub = (u8 *)actor + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (actor->f08) {
    case 0:
        func_8010C5C4(actor);
        func_800322A8((u8 *)actor, 1, 0);
        func_8010CDB0(actor, 0U);
        func_8010CD90(actor, 1U);
        actor->f08 = 1;
        break;
    case 1:
        actor->f54 = (actor->f54 + *(u16 *)(sub + 0x18)) & 0xFFF; /* PS1-layout */
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        actor->f58 = (actor->f58 + *(u16 *)(sub + 0x1C)) & 0xFFF; /* PS1-layout */
        if (func_8010CF7C(actor, &probe) & 0xFF) {
            return;
        }
        ground_y = func_80048E6C((u8 *)actor);
        actor->pos.y = ground_y;
        actor->f20 = (u32)ground_y << 0x10;
        if (probe != 0) {
            func_8010CC40(actor, probe);
        }
        func_8010CCC8(actor);
        func_80032488(actor);
        if (actor->f09 == 0) {
            actor->f08 = 2;
        } else {
            actor->f09 = actor->f09 - 1;
        }
        break;
    case 2:
        if (actor->f09 == 0xA) {
            func_8010CC40(actor, 0);
            actor->f08 = 1;
            actor->f09 = rand() & 0x3F;
        }
        func_8010CCC8(actor);
        actor->f09 = actor->f09 + 1;
        break;
    case 3:
        turn = (s16)func_80031BEC((SVECTOR *)&pl->pos, (SVECTOR *)&actor->pos, actor->f56, actor->f64);
        probe = turn;
        actor->f56 = (actor->f56 + turn) & 0xFFF;
        if (func_8010CF7C(actor, &probe) & 0xFF) {
            return;
        }
        ground_y2 = func_80048E6C((u8 *)actor);
        actor->pos.y = ground_y2;
        actor->f20 = (u32)ground_y2 << 0x10;
        if (probe != 0) {
            func_8010CC40(actor, probe);
        }
        func_8010CCC8(actor);
        goto animate;
    case 4:
        if (actor->fA4 == 0 || actor->fA4 == 8) {
            func_8001A050(0x109, &actor->pos);
            func_800322A8((u8 *)actor, 4, 0);
            func_8010CDB0(actor, 1U);
            func_8010CD90(actor, 1U);
            actor->f46 = -0x100;
            actor->f74 = 1;
            actor->f08 = actor->f08 + 1;
        } else {
            func_80032488(actor);
        }
        if (func_8010CF7C(actor, &probe) & 0xFF) {
            return;
        }
        ground_y3 = func_80048E6C((u8 *)actor);
        actor->pos.y = ground_y3;
        actor->f20 = (u32)ground_y3 << 0x10;
        if (probe != 0) {
            func_8010CC40(actor, probe);
        }
        break;
    case 5:
        if (actor->fA7 < 0) {
            func_800322A8((u8 *)actor, 3, 0);
            func_8010CDB0(actor, 1U);
            func_8010CD90(actor, 0U);
            actor->f08 = actor->f08 + 1;
        } else {
            func_80032488(actor);
        }
        if (func_8010CF7C(actor, &probe) & 0xFF) {
            return;
        }
        if (probe != 0) {
            func_8010CC40(actor, probe);
        }
        break;
    case 6:
        actor->f56 = (actor->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF; /* PS1-layout */
        probe = (s16)func_80048E6C((u8 *)actor) - 0x258;
        if (probe < (u32)actor->pos.y) {
            actor->f46 = -0x100;
        } else if ((u32)actor->pos.y < probe) {
            actor->f46 = 0x40;
        } else {
            actor->f46 = 0;
        }
        if (func_8010CF7C(actor, &probe) & 0xFF) {
            return;
        }
        if (probe != 0 || (actor->f09 & 0x3F) == 0) {
            func_8010CC40(actor, probe);
        }
        func_8010CF08(actor, probe);
        actor->f09 = actor->f09 + 1;
        goto animate;
    case 8:
        turn_8 = func_80031D5C(actor->f66, actor->f56, actor->f64);
        probe = turn_8;
        actor->f56 = (actor->f56 + turn_8) & 0xFFF;
        if (turn_8 == 0) {
            actor->f08 = 6;
        }
    animate:
        func_80032488(actor);
        break;
    }
    *(u32 *)sub = 0;
}

s32 func_8010CDD8(StgRec *);

/* Switch on the mode f08 (+0x08), then func_80051B68(record, 1, -1, 0). 0: func_8010C5C4 and next mode. 1: next mode once
 * func_8010CDD8 is non-zero. 2: turns f56 (+0x56) towards Player_work's pos by func_80031BEC(..., f56, f64) and, when
 * the turn is 0 and func_8003A13C() is 0, plays func_80053A08(0, 0x2A), func_800322A8(record, 8, 0), clears f09 and goes to
 * the next mode. 3: once mask 0x08000000 of D_80098A58 is clear, Camera_move_end_scene_restore() and next mode. 4: when
 * func_8003A13C() is 0 clears mask 0x40 of the player's byte +0xBD, ORs 2 into its f00 and returns to mode 1. */
void func_8010CAD8(StgRec *arg0, s32 arg1) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (arg0->f08) {
    case 0:
        func_8010C5C4(arg0);
        arg0->f08 = arg0->f08 + 1;
        break;
    case 1:
        if (func_8010CDD8(arg0) != 0) {
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f64);
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        if (((u32)turn << 0x10) == 0) {
            if (func_8003A13C() == 0) {
                func_80053A08(0, 0x2A);
                func_800322A8((u8 *)arg0, 8, 0);
                arg0->f09 = 0;
                arg0->f08 = arg0->f08 + 1;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            Camera_move_end_scene_restore();
            arg0->f08 = arg0->f08 + 1;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD = pl->fBD & 0xBF;
            pl->f00 |= 2;
            arg0->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)arg0, 1, -1, 0U);
}

/* Sets the sub-record at +0x348 (StgSubTail): f18 = 0, the halfword at +0x1A = a turn value and the halfword at +0x1C = 0.
 * The turn value is ((rand() * halfword at scratchpad 0x2) & 0xF) - 8, times 4, when arg1 is 0; otherwise 0x10 if mask 0x1000 of
 * arg1 is set, and negated if mask 0x2000 is set; with neither mask it keeps the halfword at +0x362. */
void func_8010CC40(StgRec *arg0, s32 arg1) {
    s32 temp_a1;
    s32 temp_v0;
    u16 var_v1;
    StgSubTail *temp_s0;

    var_v1 = (u16)arg0->f362;
    temp_s0 = (StgSubTail *)((u8 *)arg0 + 0x348); /* PS1-layout: the sub-record at +0x348, viewed as StgSubTail */
    if (arg1 == 0) {
        var_v1 = (((rand() * *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2))) & 0xF) - 8) * 4;
    } else {
        temp_a1 = arg1 >> 0xC;
        if (temp_a1 & 1) {
            var_v1 = 0x10;
        }
        if (temp_a1 & 2) {
            temp_v0 = (s16)var_v1;
            var_v1 = -temp_v0;
        }
    }
    temp_s0->f18 = 0;
    *(s16 *)((u8 *)temp_s0 + 0x1A) = var_v1; /* PS1-layout: the unnamed bytes at +0x1A of StgSubTail (pad1A) */
    *(s16 *)((u8 *)temp_s0 + 0x1C) = 0; /* PS1-layout: the unnamed bytes at +0x1C of StgSubTail (pad1A) */
}

s32 func_80030254(u8 *, StgRec *);
/* Picks the mode f08 (+0x08) from the distance func_80030254(Player_work, record). Under 0x190: mode 4. From 0x190 to
 * under 0x258: mode 3, entered once with func_800322A8(record, 2, 0), func_8010CDB0(record, 0) and func_8010CD90(record, 1).
 * 0x258 or more: mode 1 unless already 1 or 2, entered once with func_800322A8(record, 1, 0) and the same two calls. */
void func_8010CCC8(StgRec *arg0) {
    u32 dist;

    dist = func_80030254(D_800B51B0, arg0);
    if (dist < 0x258) {
        if (dist < 0x190) {
            if (arg0->f08 != 4) {
                arg0->f08 = 4;
            }
        } else if (arg0->f08 != 3) {
            arg0->f08 = 3;
            /* the three calls are repeated in both arms: a shared tail changes the branch layout */
            func_800322A8((u8 *)arg0, 2, 0);
            func_8010CDB0(arg0, 0);
            func_8010CD90(arg0, 1);
        }
    } else if ((u32)(arg0->f08 - 1) >= 2) {
        arg0->f08 = 1;
        func_800322A8((u8 *)arg0, 1, 0);
        func_8010CDB0(arg0, 0);
        func_8010CD90(arg0, 1);
    }
}

/* Writes the byte at +0x107 of the record: 0 when arg1 is non-zero, else -1. */
void func_8010CD90(StgRec *arg0, u8 arg1) {
    if (arg1) {
        *((s8 *)arg0 + 0x107) = 0; /* PS1-layout: a flag byte in pad101, 0 or -1 */
    } else {
        *((s8 *)arg0 + 0x107) = -1; /* PS1-layout */
    }
}

/* Writes the bytes at +0xFF and +0x103 of the record: both 0 when arg1 is non-zero, else both -1. */
void func_8010CDB0(StgRec *arg0, u8 arg1) {
    if (arg1) {
        *((s8 *)arg0 + 0xFF) = 0; /* PS1-layout: flag bytes in padFD and pad101, 0 or -1 */
        *((s8 *)arg0 + 0x103) = 0; /* PS1-layout */
    } else {
        *((s8 *)arg0 + 0xFF) = -1; /* PS1-layout */
        *((s8 *)arg0 + 0x103) = -1; /* PS1-layout */
    }
}

/* The same function as st04's func_8010528C (identical asm: tools/families.py). */
s32 func_8010CDD8(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (D_800B5334 == PS1_A(arg0)) {
        pos = (SVECTOR *)&arg0->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in the condition and in each arm (no shared temporary) */
        arg0->f64 = ((s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) >> 3)
                                                                     : ((s16)func_80031BEC(pos, ppos, arg0->f56, 0x800) >> 3);
        pl->f184 = 0;
        pl->f00 &= 0xFD;
        pl->fBD |= 0x40;
        D_8012BA10[0] = arg0->f180[0].vx;
        D_8012BA10[1] = arg0->f180[0].vy - 0x20;
        D_8012BA10[2] = arg0->f180[0].vz;
        Camera_move_start_scene_hold(D_8012BA10, 0x100, func_80031198((SVECTOR *)&pl->pos, (SVECTOR *)&arg0->pos) + 0x800, D_800A396C);
        return 1;
    }
    return 0;
}

/* When arg1 is non-zero, increments f0C (+0x0C); once it reaches 0x3D, clears it, sets the mode f08 (+0x08) = 8 and
 * f66 (+0x66) = (f56 + (rand() & 0x3F) + 0x7D0) & 0xFFF. */
void func_8010CF08(StgRec *arg0, s32 arg1) {
    s32 r;

    if (arg1 != 0) {
        arg0->f0C++;
        if ((s8)arg0->f0C >= 0x3D) {
            arg0->f0C = 0;
            r = (rand() & 0x3F) + 0x7D0;
            arg0->f08 = 8;
            arg0->f66 = (arg0->f56 + r) & 0xFFF;
        }
    }
}

/* func_8002FEA4(record, f44, f46, 0). When func_80048DAC(&pos) is non-zero calls func_80031824(record) and returns 1;
 * otherwise stores func_8004B414(record) in *arg1 and returns 0. */
s32 func_8010CF7C(StgRec *arg0, u32 *arg1) {
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, 0);
    if (func_80048DAC(&arg0->pos) != 0) {
        func_80031824((u8 *)arg0);
        return 1;
    }
    *arg1 = func_8004B414((u8 *) arg0);
    return 0;
}

/* Adds 0x20 to f54 (+0x54), capped at 0x400, and 4 to f46 (+0x46), then func_80032538(record) and func_800334C4(record). */
void func_8010CFEC(StgRec *arg0) {
    /* both sums are read into locals first: the plain `f54 += 0x20` form reloads f54 and moves the f46 load after it */
    s16 step = arg0->f46 + 4;
    s16 ang = arg0->f54 + 0x20;

    arg0->f54 = ang;
    arg0->f46 = step;
    if (ang > 0x400) {
        arg0->f54 = 0x400;
    }
    func_80032538(arg0);
    func_800334C4((u8 *)arg0);
}

/* Copies pos, fix and rot to pos2, fix2 and rot2, then calls the handler D_80125170[f08] (f08 at +0x08) with the record. */
void func_8010D050(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80125170[arg0->f08])(arg0);
}

/* func_8010C5C4(record); func_800322A8(record, 3, rand() & 3); func_8010CDB0(record, 1); func_8010CD90(record, 0);
 * f46 (+0x46) = -0x10, f74 (+0x74) = 1, pos.y -= 0x50 with f20 (+0x20) = pos.y << 16, next mode f08, then
 * func_8001A050(0x109, &pos). */
void func_8010D0EC(StgRec *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    func_8010C5C4(arg0);
    func_800322A8((u8 *)arg0, 3, rand() & 3);
    func_8010CDB0(arg0, 1U);
    func_8010CD90(arg0, 0U);
    temp_v1 = arg0->f08 + 1;
    arg0->f46 = -0x10;
    arg0->f74 = 1;
    temp_v0 = arg0->pos.y - 0x50;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
    arg0->f08 = temp_v1;
    func_8001A050(0x109, &arg0->pos);
}

/* When pos.y is below func_80048E6C(record) - 0x7D0 (compared as unsigned) calls func_80031824(record). Lowers f46 (+0x46) by 0x10 and, unless
 * func_8010CF7C(record, &sp10) returns non-zero, calls func_80032488(record). */
void func_8010D180(StgRec *r) {
    u32 sp10;
    u32 temp_v0;

    temp_v0 = (s16) func_80048E6C((u8 *)r) - 0x7D0;
    sp10 = temp_v0;
    if ((u32) r->pos.y < temp_v0) {
        func_80031824((u8 *)r);
    }
    r->f46 = (s16) (r->f46 - 0x10);
    if (!(func_8010CF7C(r, &sp10) & 0xFF)) {
        func_80032488(r);
    }
}

/* Copies pos, fix, rot and f28 (+0x28, into fix2.w) to the pos2/fix2/rot2 fields, calls the handler D_80125184[f03] (f03 at
 * +0x03) with the record and f28, and when mask 0x02 of f00 is set func_8002C8CC(record, 0x30, 0x200, 0). A non-zero f09
 * (+0x09) calls func_80032488(record); otherwise f09 becomes 1. */
void func_8010D1F8(ObjHdr *h) {
    s32 temp_a1;
    u8 temp_v0;

    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2.x = ((StgMove *)((StgRec *)h))->fix.x;
    ((StgMove *)((StgRec *)h))->fix2.y = ((StgMove *)((StgRec *)h))->fix.y;
    ((StgMove *)((StgRec *)h))->fix2.z = ((StgMove *)((StgRec *)h))->fix.z;
    temp_a1 = ((StgRec *)h)->f28;
    ((StgMove *)((StgRec *)h))->fix2.w = temp_a1;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnArg, D_80125184[((StgRec *)h)->f03])(((StgRec *)h), temp_a1);
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    temp_v0 = ((StgRec *)h)->f09;
    if (temp_v0 != 0) {
        func_80032488((u8 *)((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = temp_v0 + 1;
}
