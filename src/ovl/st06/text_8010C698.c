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

/* The same body as st1b func_801054DC (an actor state handler: 0 setup, 1 turn and settle on the ground, 2 wait, 3 turn toward the player, 4 and 5 play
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

void func_8010CD90(StgRec *arg0, u8 arg1) {
    if (arg1) {
        *((s8 *)arg0 + 0x107) = 0; /* PS1-layout: a flag byte in pad101, 0 or -1 */
    } else {
        *((s8 *)arg0 + 0x107) = -1; /* PS1-layout */
    }
}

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
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
s32 func_8010CDD8(StgRec *arg0) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    SVECTOR *pos;
    SVECTOR *ppos;

    if (D_800B5334 == PS1_A(arg0)) {
        pos = (SVECTOR *)&arg0->pos;
        ppos = (SVECTOR *)&pl->pos;
        /* |angle| >> 3: the call is repeated in each arm (and the condition) because a shared temporary changes the register allocation */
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
#else
INCLUDE_ASM("asm/us/ovl/st06/nonmatchings/text_8010C698", func_8010CDD8);
#endif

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

s32 func_8010CF7C(StgRec *arg0, u32 *arg1) {
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, 0);
    if (func_80048DAC(&arg0->pos) != 0) {
        func_80031824((u8 *)arg0);
        return 1;
    }
    *arg1 = func_8004B414((u8 *) arg0);
    return 0;
}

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

void func_8010D050(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_80125170[arg0->f08])(arg0);
}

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
