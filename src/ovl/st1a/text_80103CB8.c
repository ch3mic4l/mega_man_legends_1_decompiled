#include "common.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "psyq/libgpu.h"
#include "stgturn.h"
#include "stgmove.h"
#include "ovl/stgrec.h"
#include "stgspawn.h"
#include "actoranim.h"
#include "scene.h"
#include "psyq/libc.h"
#include "memmap.h"
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st1a_decls.h"
void func_80103CB8(StgRec *arg0) {
    u16 frame; /* narrow: widening it to u32 changes 3 lines, to s32 21 lines (532 -> 540 B) */
    u8 idx; /* narrow: the original masks the index with 0xFF; widening it to u32 or s32 changes 6 lines */
    StgFx *fx;
    u8 *src;

    switch (arg0->f06) {
    case 1:
        func_80017C30(0xF);
        D_80139710 |= 0x80;
        arg0->f06++;
        return;
    case 2:
        if (D_80098A72 == 0) {
            func_8003187C((u8 *)PS1_P(StgRec, arg0->f24));
            func_8002EE90(0x60, 0x80);
            arg0->state = 0x3C;
            arg0->f06++;
            return;
        }
    case 0:
        if (arg0->f10 >= 0xC9) {
            frame = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
            if ((frame & 3) == 0) {
                src = (u8 *)PS1_P(StgRec, arg0->f24);
                idx = (frame >> 2) % 14;
                fx = (StgFx *)func_80031618();
                if (fx != NULL) {
                    fx->kind = 5;
                    fx->f2 = 0x80;
                    fx->f3 = 2;
                    fx->f0D = 3;
                    fx->f0C = 0;
                    fx->f0E = 0;
                    fx->f38 = *(StgPos *)(src + 0x180 + idx * 8); /* PS1-layout */
                }
            }
        }
        return;
    case 3:
        arg0->state--;
        if (arg0->state == 0) {
            arg0->f06++;
        }
        return;
    case 4:
        Cd_enqueue_6(0xBF);
        arg0->f05++;
        arg0->f06++;
        return;
    case 5:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010022);
            arg0->f06++;
        }
        return;
    case 6:
        if (func_8001D878() != 0) {
            func_80017C30(7);
            func_8001F158();
            arg0->f06 = 0;
        }
        return;
    }
}

/* Stage 1a start-up object, state f06 0..2: sets the player and the D_800B55xx globals, spawns three effects (func_8012B320),
 * waits for D_80098A72; the frame counter f10 then spawns the func_8012B440 rings at fixed frames and animates the first effect. */
void func_80103ECC(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    s16 pos[3];
    s16 y;
    s16 z;

    switch (obj->f06) {
    case 0:
        y = -0xC1;
        z = 0x5DC;
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        do { /* codegen: the block makes the compiler load y/z (li s1/s0) before the stores, as the original does */
            D_800B55DC = 0xFF3F0000;
            D_800B55E0 = 0x05DC0000;
            D_800B55E8 = 0;
            D_800B55EA = y;
            D_800B55EC = z;
            D_800B55F4 = (D_800B55F0 = (D_800B55D8 = 0));
            D_800B55F2 = 0x800;
            D_800B55F8 = 0x80;
            D_800B5226 = 0;
        } while (0);
        D_800B5224 = 0;
        pl->f00 |= 3;
        ((PL_WORK *)D_800B51B0)->fBD |= 0x10;
        func_80103A14(0);
        func_801039DC(0);
        pos[0] = 0x96;
        pos[1] = y;
        pos[2] = z;
        obj->fA0 = PS1_A(func_8012B320((u16 *)pos, 0xA, 1, 0x14, -3, 1, 1));
        pos[0] = 0;
        pos[1] = y;
        pos[2] = 0x898;
        obj->f9C = PS1_A(func_8012B320((u16 *)pos, 4, 2, 0x14, -3, 1, 0));
        pos[0] = -0x96;
        pos[1] = y;
        pos[2] = 0x960;
        obj->f98 = PS1_A(func_8012B320((u16 *)pos, 0xA, 1, 0x14, -3, 1, 0));
        obj->f06 = obj->f06 + 1;
        break;
    case 1:
        pl->f00 &= 0xFE;
        obj->f06 = obj->f06 + 1;
        break;
    case 2:
        if (D_80098A72 == 0) {
            func_801039DC(4);
            obj->f05 = obj->f05 + 1;
            D_80139710 &= ~0x80;
            obj->f06 = obj->f06 + 1;
        }
        break;
    }
    func_80103A4C();
    switch (obj->f10) {
    case 0x1E:
        func_8012B440(0, 0x50, 0, 0xF, 0x80, 3);
        break;
    case 0x28:
        func_8012B440(0, 0x28, 3, 0x14, 0x60, 4);
        break;
    case 0x2D:
        func_8012B440(0, 0x50, 2, 0x14, 0x80, 4);
        /* fallthrough */
    case 0x41:
        func_8012B440(0, 0x32, 1, 0x14, 0x80, 6);
        break;
    }
    if ((u32)(obj->f10 - 0x1F) < 0x3BU) {
        PS1_P(StgFx, obj->fA0)->f0D = PS1_P(StgFx, obj->fA0)->f0D + 1;
        return;
    }
    if (obj->f10 == 0x5A) {
        func_80031988(PS1_P(u8, obj->fA0));
    }
}

void func_80104238(StgRec *arg0) {
    switch (arg0->f10) {
    case 0:
        arg0->f06 = 0;
        ((PL_WORK *)D_800B51B0)->f00 |= 1;
        func_80103A14(4);
        func_801039DC(1);
        break;
    case 15:
        func_80103A14(1);
        break;
    }
    func_80103A4C();
}

void func_801042B0(StgRec *arg0) {
    StgFx *temp_v1_2;

    if (arg0->f10 == 0) {
        func_80103B34(2, 0, 0, 0, 0U);
        func_8001EAE8(D_8012FF78);
        return;
    }
    if (arg0->f10 < 0x40) {
        temp_v1_2 = PS1_P(StgFx, arg0->f9C);
        temp_v1_2->f0D = temp_v1_2->f0D + 1;
        temp_v1_2 = PS1_P(StgFx, arg0->f98);
        temp_v1_2->f0D = temp_v1_2->f0D + 1;
    } else if (arg0->f10 == 0x40) {
        func_80031988(PS1_P(u8, arg0->f9C));
        func_80031988(PS1_P(u8, arg0->f98));
    }
}

void func_80104370(void) {}

void func_80104378(StgRec *arg0) {
    StgMove *temp_s0;

    temp_s0 = PS1_P(StgMove, arg0->f24);
    if (arg0->f10 == 0) {
        func_80103B34(0xB, 0, 0, 0, 0U);
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
        func_8001EAE8(D_8012FF8C);
        temp_s0->pos.y = -0x64;
        temp_s0->pos.x = 0;
        temp_s0->pos.z = -0xC8;
        ((StgRec *)temp_s0)->f46 = -0x18;
        temp_s0->fix.x = (s32)((u32)temp_s0->pos.x << 16);
        temp_s0->fix.y = (s32)((u32)temp_s0->pos.y << 16);
        temp_s0->fix.z = (s32)((u32)temp_s0->pos.z << 16);
    }
}

void func_8010441C(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    u32 y;
    u8 flags; /* narrow u8: widening it changes 16 lines (formlint) */
    s32 mask = ~2;

    switch (obj->f06) {
    case 0:
        *PS1_P(u8, obj->f28) &= mask; /* the shared int mask makes cc1 keep -3 in a register (and v0,v0,a0) as the original does, not andi 0xFD */
        *PS1_P(u8, obj->f24) &= mask;
        PS1_P(StgRec, obj->f24)->f46 = 0;
        func_80103B34(2, 0, -0xC1, 0x780, 0x800U);
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        *(s16 *)&D_800B55EA = -0xC1; /* the signed view makes cc1 load -0xC1 (li -0xC1), not 0xFF3F, as the original does; D_800B55EA is u16 */
        D_800B55EC = 0x780;
        D_800B55DC = 0xFF3F0000;
        D_800B55E0 = 0x07800000;
        D_800B55F2 = 0x800;
        D_800B55E8 = 0;
        D_800B55D8 = 0;
        D_800B55F0 = 0;
        D_800B55F4 = 0;
        D_800B55F8 = 0x81;
        D_800B5226 = 0;
        D_800B5224 = 0;
        pl->f00 |= 3;
        ((PL_WORK *)D_800B51B0)->fBD |= 0x10;
        func_80103A14(2);
        func_801039DC(2);
        obj->f06 = obj->f06 + 1;
        break;
    case 1:
        flags = ((PL_WORK *)D_800B51B0)->fBD | 0x10; /* read first and stored after the D_800B55EC store, in the original's order; a plain |= stores it before the sh */
        y = D_800B55EC + 0xA;
        D_800B55EC = y;
        ((PL_WORK *)D_800B51B0)->fBD = flags;
        D_800B55E0 = (u32)y << 0x10;
        /* obj->f10 is read again in each compare, as in the original: caching it in a local changes 16 lines and shrinks the function from 532 to 524 bytes */
        if (obj->f10 == 0x10) {
            D_800B55F8 = 0x82;
        } else if (obj->f10 == 0x1C) {
            obj->f06 = obj->f06 + 1;
        }
        break;
    case 2:
        if (obj->f10 == 0x28) {
            func_801039DC(5);
        }
        break;
    }
    func_80103A4C();
}

void func_80104630(StgRec *arg0) {
    StgMove *temp_s0;

    temp_s0 = PS1_P(StgMove, arg0->f24);
    switch (arg0->f10) {
    case 0:
        arg0->f06 = 0;
        func_80103B34(0xB, 0, 0, 0, 0U);
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
        *PS1_P(u8, arg0->f28) |= 2;
        temp_s0->pos.y = -0x12C;
        temp_s0->pos.z = -0x96;
        ((StgRec *)temp_s0)->f46 = -0x18;
        temp_s0->pos.x = 0;
        ((StgRec *)temp_s0)->f44 = 0;
        ((StgRec *)temp_s0)->f00 |= 2;
        temp_s0->fix.x = (s32)((u32)temp_s0->pos.x << 16);
        temp_s0->fix.y = (s32)((u32)temp_s0->pos.y << 16);
        temp_s0->fix.z = (s32)((u32)temp_s0->pos.z << 16);
        return;
    case 0x6E:
        ((StgRec *)temp_s0)->f44 = -0x18;
    case 0x50:
        ((StgRec *)temp_s0)->f46 = 0;
        return;
    }
}

void func_80104740(StgRec *arg0) {
    StgRec *c;
    StgMove *m;

    c = PS1_P(StgRec, arg0->f24);
    m = (StgMove *)c;
    switch (arg0->f10) {
    case 0:
        m->pos.y = -0x190;
        m->pos.z = -0x50;
        ((s8 *)c)[0xFB] = -1; /* PS1-layout */
        ((s8 *)c)[0x103] = -1; /* PS1-layout */
        ((s8 *)c)[0x107] = -1; /* PS1-layout */
        c->f46 = 4;
        m->pos.x = 0;
        c->f44 = 0;
        c->f00 |= 2;
        m->fix.x = (s32)((u32)m->pos.x << 16);
        m->fix.y = (s32)((u32)m->pos.y << 16);
        m->fix.z = (s32)((u32)m->pos.z << 16);
        break;
    case 30:
        c->f46 = 0;
        break;
    }
}

extern u8 D_8012FFA0[];

void func_801047D0(StgRec *arg0) {
    s16 pos[3];
    s32 idx;

    switch (arg0->f06) {
    case 0:
        func_80031A4C(PS1_P(u8, arg0->f28));
        func_80031824(PS1_P(u8, arg0->f24));
        func_8001EAE8(D_8012FFA0);
        arg0->f06 = arg0->f06 + 1;
        return;
    case 1:
        if (arg0->f10 < 0x96) {
            pos[0] = -0xF9;
            pos[1] = -1;
            pos[2] = -0x12;
            idx = func_80048C60(pos);
            ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[idx].a -= 2;
            pos[0] = 0xF9;
            pos[1] = -1;
            pos[2] = -0x12;
            idx = func_80048C60(pos);
            ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[idx].a += 2;
            return;
        }
        arg0->f06 = arg0->f06 + 1;
        return;
    }
}

void func_801048F8(StgRec *arg0) {
    s32 sel = arg0->f10;
    StgRec *obj = PS1_P(StgRec, arg0->f24);

    switch (sel) {
    case 0x0:
        arg0->f06 = 0;
        return;
    case 0x96:
        obj->f44 = 0x50;
        obj->f0C = 1;
        obj->f0D = 0x15;
        return;
    }
}

void func_8010493C(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f10) {
    case 0:
        PS1_P(StgRec, obj->f24)->f00 &= 0xFD;
        func_80103B34(2, 0, -0xC1, 0x898, 0x800U);
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        *(s16 *)&D_800B55EA = -0xC1; /* the signed view makes cc1 load -0xC1 (li -0xC1), not 0xFF3F, as the original does; D_800B55EA is u16 */
        D_800B55EC = 0x898;
        D_800B55DC = 0xFF3F0000;
        D_800B55E0 = 0x08980000;
        D_800B55F2 = 0x800;
        D_800B55E8 = 0;
        D_800B55D8 = 0;
        D_800B55F0 = 0;
        D_800B55F4 = 0;
        D_800B55F8 = 0x83;
        D_800B5226 = 0;
        D_800B5224 = 0;
        pl->f00 |= 3;
        ((PL_WORK *)D_800B51B0)->fBD |= 0x10;
        func_80103A14(3);
        func_801039DC(3);
        break;
    case 0x3C:
        func_801039DC(6);
        break;
    }
    func_80103A4C();
    func_80103B9C(0x50);
}

void func_80104A80(StgRec *arg0) {
    s16 sp18[3];
    StgMove *temp_s0;
    s32 temp_v1;
    s32 temp_v1_2;

    temp_s0 = PS1_P(StgMove, arg0->f24);
    if (arg0->f10 == 0) {
        func_80103B34(0xB, 0, 0, 0, 0U);
        temp_s0->pos.y = -1;
        temp_s0->pos.z = -0x15E;
        ((StgRec *)temp_s0)->f0C = 1;
        ((StgRec *)temp_s0)->f0D = 0x14;
        temp_s0->pos.x = 0;
        ((StgRec *)temp_s0)->f44 = 0;
        ((StgRec *)temp_s0)->f00 |= 2;
        temp_s0->fix.x = (s32)((u32)temp_s0->pos.x << 16);
        temp_s0->fix.y = (s32)((u32)temp_s0->pos.y << 16);
        temp_s0->fix.z = (s32)((u32)temp_s0->pos.z << 16);
    }
    sp18[0] = -0xF9;
    sp18[1] = -1;
    sp18[2] = -0x12;
    temp_v1 = func_80048C60(sp18);
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[temp_v1].a += 3;
    sp18[0] = 0xF9;
    sp18[1] = -1;
    sp18[2] = -0x12;
    temp_v1_2 = func_80048C60(sp18);
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[temp_v1_2].a -= 3;
}

extern u8 D_8012FF64[];
extern u8 D_8012FFB4[];
extern u8 D_80130000[];

void func_80104BAC(StgRec *h) {
    TitleCtl *arg0 = (TitleCtl *)h; /* PS1-layout: the title controller record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (arg0->sub) {
    case 0:
        D_800B5320 = 0;
        pl->f00 &= 0xFD;
        func_8002EE90(0x7E, 0x80);
        func_8001E6C0(0, 0, 0);
        func_80103B34(0xF, 0, 0, 0, 0U);
        D_800BC7F0 = PS1_A(D_8012FFB4);
        arg0->cb = PS1_A(D_80130000);
        arg0->f0C = 0;
        func_8001EAE8(D_8012FF64);
        arg0->sub++;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            arg0->sub++;
        }
        break;
    case 2:
        D_80139710 = 0;
        Cd_enqueue_4_id(0x20010021U);
        arg0->sub = 0;
        arg0->f06 = 0;
        h->f07 = 0;
        arg0->state++;
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_80104CE8);

INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_80104EC8);

void func_80105200(StgRec *arg0) {
    PS1_FN(StgFn, D_80130508[arg0->f04])(arg0);
}

void func_8010523C(StgRec *arg0) {
    PS1_FN(StgFn, D_80130514[arg0->f04])(arg0);
}
