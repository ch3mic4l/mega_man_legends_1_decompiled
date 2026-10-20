#include "common.h"
#include "movecheck.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "psyq/libc.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "playerpos.h"
#include "plwork.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "actorhelpers.h"
#include "ovl/st1b_decls.h"

void func_80105B0C(StgRec *arg0);
void func_80105D4C(StgRec *arg0, s32 arg1);

void func_801054DC(StgRec *arg0) {
    u32 sp10;
    s32 turn;
    s32 t1;
    s32 t2;
    s32 t3;
    s32 t;
    u8 *sub = (u8 *)arg0 + 0x348; /* PS1-layout */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->f08) {
    case 0:
        func_80105408(arg0);
        func_800322A8((u8 *)arg0, 1, 0);
        func_80105BF4((u8 *)arg0, 0U);
        func_80105BD4((u8 *)arg0, 1U);
        arg0->f08 = 1;
        break;
    case 1:
        arg0->f54 = (arg0->f54 + *(u16 *)(sub + 0x18)) & 0xFFF;
        arg0->f56 = (arg0->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF;
        arg0->f58 = (arg0->f58 + *(u16 *)(sub + 0x1C)) & 0xFFF;
        if (func_80105DC0(arg0, &sp10) & 0xFF) {
            return;
        }
        t1 = func_80048E6C((u8 *)arg0);
        arg0->pos.y = t1;
        arg0->f20 = t1 << 0x10;
        if (sp10 != 0) {
            func_80105A84(arg0, sp10);
        }
        func_80105B0C(arg0);
        func_80032488(arg0);
        if (arg0->f09 == 0) {
            arg0->f08 = 2;
        } else {
            arg0->f09 = arg0->f09 - 1;
        }
        break;
    case 2:
        if (arg0->f09 == 0xA) {
            func_80105A84(arg0, 0);
            arg0->f08 = 1;
            arg0->f09 = rand() & 0x3F;
        }
        func_80105B0C(arg0);
        arg0->f09 = arg0->f09 + 1;
        break;
    case 3:
        turn = (s16)func_80031BEC((SVECTOR *)&pl->pos, (SVECTOR *)&arg0->pos, arg0->f56, arg0->f64);
        sp10 = turn;
        arg0->f56 = (arg0->f56 + turn) & 0xFFF;
        if (func_80105DC0(arg0, &sp10) & 0xFF) {
            return;
        }
        t2 = func_80048E6C((u8 *)arg0);
        arg0->pos.y = t2;
        arg0->f20 = t2 << 0x10;
        if (sp10 != 0) {
            func_80105A84(arg0, sp10);
        }
        func_80105B0C(arg0);
        goto animate;
    case 4:
        if (arg0->fA4 == 0 || arg0->fA4 == 8) {
            func_8001A050(0x109, &arg0->pos);
            func_800322A8((u8 *)arg0, 4, 0);
            func_80105BF4((u8 *)arg0, 1U);
            func_80105BD4((u8 *)arg0, 1U);
            arg0->f46 = -0x100;
            arg0->f74 = 1;
            arg0->f08 = arg0->f08 + 1;
        } else {
            func_80032488(arg0);
        }
        if (func_80105DC0(arg0, &sp10) & 0xFF) {
            return;
        }
        t3 = func_80048E6C((u8 *)arg0);
        arg0->pos.y = t3;
        arg0->f20 = t3 << 0x10;
        if (sp10 != 0) {
            func_80105A84(arg0, sp10);
        }
        break;
    case 5:
        if (arg0->fA7 < 0) {
            func_800322A8((u8 *)arg0, 3, 0);
            func_80105BF4((u8 *)arg0, 1U);
            func_80105BD4((u8 *)arg0, 0U);
            arg0->f08 = arg0->f08 + 1;
        } else {
            func_80032488(arg0);
        }
        if (func_80105DC0(arg0, &sp10) & 0xFF) {
            return;
        }
        if (sp10 != 0) {
            func_80105A84(arg0, sp10);
        }
        break;
    case 6:
        arg0->f56 = (arg0->f56 + *(u16 *)(sub + 0x1A)) & 0xFFF;
        sp10 = (s16)func_80048E6C((u8 *)arg0) - 0x258;
        if (sp10 < (u32)arg0->pos.y) {
            arg0->f46 = -0x100;
        } else if ((u32)arg0->pos.y < sp10) {
            arg0->f46 = 0x40;
        } else {
            arg0->f46 = 0;
        }
        if (func_80105DC0(arg0, &sp10) & 0xFF) {
            return;
        }
        if (sp10 != 0 || (arg0->f09 & 0x3F) == 0) {
            func_80105A84(arg0, sp10);
        }
        func_80105D4C(arg0, sp10);
        arg0->f09 = arg0->f09 + 1;
        goto animate;
    case 8:
        t = func_80031D5C(arg0->f66, arg0->f56, arg0->f64);
        sp10 = t;
        arg0->f56 = (arg0->f56 + t) & 0xFFF;
        if (t == 0) {
            arg0->f08 = 6;
        }
    animate:
        func_80032488(arg0);
        break;
    }
    *(u32 *)sub = 0;
}

s32 func_80105C1C(StgRec *);

void func_8010591C(StgRec *arg0, s32 *arg1) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s32 turn;

    switch (arg0->f08) {
    case 0:
        func_80105408(arg0);
        arg0->f08++;
        break;
    case 1:
        if (func_80105C1C(arg0) != 0) {
            arg0->f08++;
        }
        break;
    case 2:
        turn = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)&pl->pos, arg0->f56, arg0->f64);
        arg0->f56 = ((u16)arg0->f56 + turn) & 0xFFF;
        if (((u32)turn << 16) == 0) {
            if (func_8003A13C() == 0) {
                func_80053A08(0, 0x2A);
                func_800322A8((u8 *)arg0, 8, 0);
                arg0->f09 = 0;
                arg0->f08++;
            }
        }
        break;
    case 3:
        if (!(D_80098A58 & 0x08000000)) {
            func_80039E18();
            arg0->f08++;
        }
        break;
    case 4:
        if (func_8003A13C() == 0) {
            pl->fBD &= 0xBF;
            pl->f00 |= 2;
            arg0->f08 = 1;
        }
        break;
    }
    func_80051B68((u8 *)arg0, 1, -1, 0);
}

void func_80105A84(StgRec *arg0, s32 arg1) {
    s32 temp_a1;
    s32 temp_v0;
    u16 var_v1;
    u8 *temp_s0;

    var_v1 = (u16)arg0->f362;
    temp_s0 = (u8 *)arg0 + 0x348; /* PS1-layout */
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
    *(s16 *)(temp_s0 + 0x18) = 0; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1A) = var_v1; /* PS1-layout */
    *(s16 *)(temp_s0 + 0x1C) = 0; /* PS1-layout */
}

void func_80105B0C(StgRec *arg0) {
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
            func_80105BF4((u8 *)arg0, 0);
            func_80105BD4((u8 *)arg0, 1);
        }
    } else if ((u32)(arg0->f08 - 1) >= 2) {
        arg0->f08 = 1;
        func_800322A8((u8 *)arg0, 1, 0);
        func_80105BF4((u8 *)arg0, 0);
        func_80105BD4((u8 *)arg0, 1);
    }
}

void func_80105BD4(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag byte at +0x107 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0x107) = 0; /* PS1-layout */
    } else {
        *(s8 *)(arg0 + 0x107) = -1; /* PS1-layout */
    }
}

void func_80105BF4(u8 *arg0, u8 arg1) {
    /* PS1-layout: flag bytes at +0xFF and +0x103 of an unidentified record, 0 or -1 */
    if (arg1) {
        *(s8 *)(arg0 + 0xFF) = 0; /* PS1-layout */
        *(s8 *)(arg0 + 0x103) = 0; /* PS1-layout */
    } else {
        *(s8 *)(arg0 + 0xFF) = -1; /* PS1-layout */
        *(s8 *)(arg0 + 0x103) = -1; /* PS1-layout */
    }
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801054DC", func_80105C1C);

void func_80105D4C(StgRec *arg0, s32 arg1) {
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

s32 func_80105DC0(StgRec *arg0, u32 *arg1) {
    func_8002FEA4((u8 *)arg0, (s32) arg0->f44, (s32) arg0->f46, 0);
    if (func_80048DAC(&arg0->pos) != 0) {
        func_80031824((u8 *)arg0);
        return 1;
    }
    *arg1 = func_8004B414((u8 *) arg0);
    return 0;
}

void func_800334C4(u8 *);
void func_80105E30(StgRec *arg0) {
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

void func_80105E94(StgRec *arg0) {
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    PS1_FN(StgFn, D_8010E708[arg0->f08])(arg0);
}

void func_80105F30(StgRec *arg0) {
    u16 temp_v0;
    u8 temp_v1;

    func_80105408(arg0);
    func_800322A8((u8 *)arg0, 3, rand() & 3);
    func_80105BF4((u8 *)arg0, 1U);
    func_80105BD4((u8 *)arg0, 0U);
    temp_v1 = arg0->f08 + 1;
    arg0->f46 = -0x10;
    arg0->f74 = 1;
    temp_v0 = arg0->pos.y - 0x50;
    arg0->pos.y = temp_v0;
    arg0->f20 = (u32) temp_v0 << 0x10;
    arg0->f08 = temp_v1;
    func_8001A050(0x109, &arg0->pos);
}

void func_80105FC4(StgRec *r) {
    u32 sp10;
    u32 temp_v0;

    temp_v0 = (s16) func_80048E6C((u8 *)r) - 0x7D0;
    sp10 = temp_v0;
    if ((u32) r->pos.y < temp_v0) {
        func_80031824((u8 *)r);
    }
    r->f46 = (s16) (r->f46 - 0x10);
    if (!(func_80105DC0(r, &sp10) & 0xFF)) {
        func_80032488(r);
    }
}

void func_8010603C(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: a word over two halfwords */
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = (u8)(arg0->f08 + 1);
}

void func_801060AC(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

void func_801060F8(StgRec *arg0) {
    u8 temp_v1;

    temp_v1 = arg0->state;
    switch (temp_v1) {
    case 0:
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->state = (u8) (arg0->state + 1);
        return;
    case 1:
        if (PS1_P(StgRec, arg0->f98)->f00 == 0x12) {
            arg0->state = 0;
        }
        return;
    }
}

void func_8010617C(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E71C[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
}

/* An object-loop handler (D_8010C608[17][0], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801061E4(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8010603C((StgRec *)h);
    }
    func_8010617C((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st1b/nonmatchings/text_801054DC", func_80106228);

void func_80106284(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x15, 0);
        arg0->state++;
    }
}

void func_801062D0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

void func_8010631C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x17, 0);
        arg0->state++;
    }
}

void func_80106368(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x18, 0);
        arg0->state++;
    }
}

void func_801063B4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x19, 0);
        arg0->state++;
    }
}

void func_80106400(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1d, 0);
        arg0->state++;
    }
}

void func_8010644C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1a, 0);
        arg0->state++;
    }
}

void func_80106498(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x1b, 0);
        arg0->state++;
    }
}

void func_801064E4(StgRec *arg0) {
    PS1_FN(StgFn, D_8010E768[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout: three words from 0x1C */
        func_80032488(arg0);
    }
    if (arg0->f0C != 0) {
        u8 *tab = D_8010E724;

        arg0->f0F = (arg0->f0F + 1) & 0x1F;
        arg0->fFC = *(tab + ((u32)(s32)(s8)arg0->f0E << 5) + arg0->f0F);
        return;
    }
    arg0->fFC = D_8010E764[(s8)arg0->f0E];
}

/* An object-loop handler (slot 0x58 of an ObjCall table): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801065AC(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80106228((StgRec *)h);
    }
    func_801064E4((StgRec *)h);
    func_8002C8CC((u8 *)((StgRec *)h), 0x32, 0x2AB, 0);
}

void func_80106604(ObjHdr *h) {
    ((StgMove *)((StgRec *)h))->pos2 = ((StgMove *)((StgRec *)h))->pos;
    ((StgMove *)((StgRec *)h))->fix2 = ((StgMove *)((StgRec *)h))->fix;
    ((StgMove *)((StgRec *)h))->rot2 = ((StgMove *)((StgRec *)h))->rot;
    PS1_FN(StgFnU8, D_8010E788[((StgRec *)h)->f08])((u8 *)((StgRec *)h));
    if (((StgRec *)h)->f00 & 2) {
        func_8002C8CC((u8 *)((StgRec *)h), 0x30, 0x200, 0);
    }
    if (((StgRec *)h)->f09 != 0) {
        func_80032488(((StgRec *)h));
        return;
    }
    ((StgRec *)h)->f09 = ((StgRec *)h)->f09 + 1;
}

void func_801066F4(u8 *h) {
    StgRec *arg0 = (StgRec *)h;

    arg0->f54 = 0;
    arg0->f58 = 0;
    arg0->f00 |= 2;
    /* the call is repeated in each arm and in the condition, as the original does (a single local does not compile to this) */
    arg0->f64 = ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) < 0) ? ((u32)-(s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3)
                                                              : ((s16)func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x800) >> 3);
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x200; /* PS1-layout */
    arg0->f15E = 0x4210;
    arg0->f78 = 0;
    arg0->pos.y = func_80048E6C((u8 *)arg0);
    arg0->f20 = (u32)arg0->pos.y << 16;
    arg0->f6E = 0;
    arg0->fB0 = 0;
    arg0->fB2 = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = 1;
    arg0->f09 = 0;
}
