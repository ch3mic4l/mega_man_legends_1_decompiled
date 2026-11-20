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

extern s16 D_800B55EA;
#include "objhdr.h"
#include "stagedata.h"
#include "actorhelpers.h"
#include "playerpos.h"
#include "plwork.h"
#include "ovl/st1a_decls.h"

/* Steps the staged transition through music, owner release and disc readiness.
 * Spawns one of fourteen owner points every fourth frame after age 200.
 * The point copy is one whole StgPos assignment: the effect is a 0x48-byte record
 * of the pool at D_800A3B40 (func_80031618) and the owner f24 a 0x5A4-byte record
 * of the pool at D_800C3580 (func_8003187C releases it in case 2), two distinct
 * arrays, so the source and destination never overlap (m7-ubmisc1) when the owner
 * is populated. FUNCTIONAL (m7-ubmisc1fix): f24 is the scene's actor slot 0
 * (D_800C4C6C[0], set nonzero only by func_8001E968 for a spawned slot-0 actor, and
 * zeroed by func_8001DDE4's 16-word scene clear, +0x60 down through +0x24); a zero
 * f24 when this runs is not ruled out, and PS1_P rejects the low-RAM point it would read. */
#ifdef NON_MATCHING
void func_80103CB8(StgRec *record) {
    u16 frame;
    /* NEEDED (formlint): local `slot`: u8 -> u32 or s32: 6 differing lines. */
    u8 slot; /* the owner point picked, 0..13 */
    StgFx *effect;
    u32 source_address;

    switch (record->f06) {
    case 1:
        func_80017C30(0xF);
        D_80139710 |= 0x80;
        record->f06++;
        return;
    case 2:
        if (D_80098A72 == 0) {
            func_8003187C((u8 *)PS1_P(StgRec, record->f24));
            func_8002EE90(0x60, 0x80);
            record->state = 0x3C;
            record->f06++;
            return;
        }
    case 0:
        if (record->f10 >= 0xC9) {
            frame = *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2));
            if ((frame & 3) == 0) {
                source_address = record->f24;
                slot = (frame >> 2) % 14;
                effect = (StgFx *)func_80031618();
                if (effect != NULL) {
                    effect->kind = 5;
                    effect->f2 = 0x80;
                    effect->f3 = 2;
                    effect->f0D = 3;
                    effect->f0C = 0;
                    effect->f0E = 0;
                    /* PS1-layout: the owner's fourteen 8-byte points at +0x180 */
                    effect->f38 = *PS1_P(StgPos, source_address + 0x180 + slot * 8);
                }
            }
        }
        return;
    case 3:
        record->state--;
        if (record->state == 0) {
            record->f06++;
        }
        return;
    case 4:
        Cd_enqueue_6(0xBF);
        record->f05++;
        record->f06++;
        return;
    case 5:
        if (Cd_is_busy() == 0) {
            Cd_enqueue_4_id(0x20010022);
            record->f06++;
        }
        return;
    case 6:
        if (func_8001D878() != 0) {
            func_80017C30(7);
            func_8001F158();
            record->f06 = 0;
        }
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_80103CB8);
#endif

/* Proposed Stage_intro_effect_step: initializes the saved player pose and
 * three linked effects, then advances the stage intro state. Frame events
 * emit bursts, advance a linked effect and release it at frame 90. Calls the
 * intro helpers; the scene and effect identities remain unconfirmed. */
#ifdef NON_MATCHING
void func_80103ECC(StgRec *obj) {
    PL_WORK *player;
    u16 effectPos[3];
    u32 frame;

    player = (PL_WORK *)D_800B51B0;
    switch (obj->f06) {
    case 0:
        player->kind = 3;
        player->f09 = 1;
        player->savedFix.x = 0;
        player->savedFix.y = 0xFF3F0000;
        player->savedFix.z = 0x05DC0000;
        player->savedPos.x = 0;
        player->savedPos.y = -193;
        player->savedPos.z = 1500;
        player->savedRot.x = 0;
        player->savedRot.y = 0x800;
        player->savedRot.z = 0;
        player->f448 = 0x80;
        player->f76 = 0;
        player->f74 = 0;
        player->f00 |= 3;
        player->fBD |= 0x10;
        func_80103A14(0);
        func_801039DC(0);
        effectPos[0] = 150;
        effectPos[1] = (u16)-193;
        effectPos[2] = 1500;
        obj->fA0 = PS1_A(func_8012B320(effectPos, 10, 1, 20, -3, 1, 1));
        effectPos[0] = 0;
        effectPos[1] = (u16)-193;
        effectPos[2] = 2200;
        obj->f9C = PS1_A(func_8012B320(effectPos, 4, 2, 20, -3, 1, 0));
        effectPos[0] = (u16)-150;
        effectPos[1] = (u16)-193;
        effectPos[2] = 2400;
        obj->f98 = PS1_A(func_8012B320(effectPos, 10, 1, 20, -3, 1, 0));
        obj->f06++;
        break;
    case 1:
        player->f00 &= ~1;
        obj->f06++;
        break;
    case 2:
        if (D_80098A72 == 0) {
            func_801039DC(4);
            obj->f05++;
            D_80139710 &= ~0x80;
            obj->f06++;
        }
        break;
    }
    func_80103A4C();
    switch (obj->f10) {
    case 30:
        func_8012B440(0, 80, 0, 15, 128, 3);
        break;
    case 40:
        func_8012B440(0, 40, 3, 20, 96, 4);
        break;
    case 45:
        func_8012B440(0, 80, 2, 20, 128, 4);
        /* fall through: frame 45 emits both effects. */
    case 65:
        func_8012B440(0, 50, 1, 20, 128, 6);
        break;
    }
    frame = obj->f10;
    if (frame - 31 < 59) {
        PS1_P(StgFx, obj->fA0)->f0D++;
    } else if (frame == 90) {
        func_80031988(PS1_P(u8, obj->fA0));
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st1a/nonmatchings/text_80103CB8", func_80103ECC);
#endif

/* On f10 == 0: f06 = 0, sets mask 0x01 of pl->f00, func_80103A14(4), func_801039DC(1). On f10 ==
 * 15, func_80103A14(1). Every call ends with func_80103A4C(). */
void func_80104238(StgRec *record) {
    switch (record->f10) {
    case 0:
        record->f06 = 0;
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

/* On f10 == 0: func_80103B34(2, 0, 0, 0, 0), func_8001EAE8(D_8012FF78), return. Below 0x40: f0D +=
 * 1 on the records at f9C and f98. On f10 == 0x40: func_80031988 on both records. */
void func_801042B0(StgRec *record) {
    StgFx *effect;

    if (record->f10 == 0) {
        func_80103B34(2, 0, 0, 0, 0U);
        func_8001EAE8(D_8012FF78);
        return;
    }
    if (record->f10 < 0x40) {
        effect = PS1_P(StgFx, record->f9C);
        effect->f0D = effect->f0D + 1;
        effect = PS1_P(StgFx, record->f98);
        effect->f0D = effect->f0D + 1;
    } else if (record->f10 == 0x40) {
        func_80031988(PS1_P(u8, record->f9C));
        func_80031988(PS1_P(u8, record->f98));
    }
}

/* Empty handler; its arguments are unused and it makes no calls.
 * The owning object is unidentified. */
void func_80104370(StgRec *unused) {}

/* On f10 == 0: func_80103B34(0xB, 0, 0, 0, 0), clears mask 0x02 of pl->f00,
 * func_8001EAE8(D_8012FF8C); on the record at f24 sets pos = (0, -0x64, -0xC8), f46 = -0x18 and
 * fix = pos << 16. */
void func_80104378(StgRec *record) {
    StgMove *child_motion;

    child_motion = PS1_P(StgMove, record->f24);
    if (record->f10 == 0) {
        func_80103B34(0xB, 0, 0, 0, 0U);
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
        func_8001EAE8(D_8012FF8C);
        child_motion->pos.y = -0x64;
        child_motion->pos.x = 0;
        child_motion->pos.z = -0xC8;
        ((StgRec *)child_motion)->f46 = -0x18;
        child_motion->fix.x = (s32)((u32)child_motion->pos.x << 16);
        child_motion->fix.y = (s32)((u32)child_motion->pos.y << 16);
        child_motion->fix.z = (s32)((u32)child_motion->pos.z << 16);
    }
}

/* Stage the player camera and release it after the timed entry.
 * Case 1 sets mask 0x10 of player fBD, then steps the camera height D_800B55EC.
 * The height uses wrapping fixed-point arithmetic and a signed halfword load.
 * Child and player fields retain the original callback-visible store order. */
void func_8010441C(StgRec *record) {
    PL_WORK *player=(PL_WORK *)D_800B51B0;
    u32 y;
    /* The asm holds ~2 in its own register for both masked stores (user ruling 2026-11-03, lock_clear mask local). */
    s32 lock_clear = ~2;

    switch (record->f06) {
    case 0:
        *PS1_P(u8, record->f28) &= lock_clear;
        /* f24 is read twice: one cached local is 26 differing lines, 528 B (formlint). */
        *PS1_P(u8, record->f24) &= lock_clear;
        PS1_P(StgRec, record->f24)->f46 = 0;
        func_80103B34(2, 0, -0xC1, 0x780, 0x800U);
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        D_800B55EA = -0xC1;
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
        player->f00 |= 3;
        player->fBD |= 0x10;
        func_80103A14(2);
        func_801039DC(2);
        record->f06 = record->f06 + 1;
        break;
    case 1:
        player->fBD |= 0x10;
        y = D_800B55EC + 0xA;
        D_800B55EC = y;
        D_800B55E0 = (u32)y << 0x10;

        /* f10 is read at each test: one cached local is 16 differing lines, 524 B (formlint). */
        if (record->f10 == 0x10) {
            D_800B55F8 = 0x82;
        } else if (record->f10 == 0x1C) {
            record->f06 = record->f06 + 1;
        }
        break;
    case 2:
        if (record->f10 == 0x28) {
            func_801039DC(5);
        }
        break;
    }
    func_80103A4C();
}

/* On f10 == 0: f06 = 0, func_80103B34(0xB, 0, 0, 0, 0), clears mask 0x02 of pl->f00, sets mask
 * 0x02 of the byte of the record at f28; on the record at f24 sets pos = (0, -0x12C, -0x96), f46 =
 * -0x18, f44 = 0, f00 |= 2, fix = pos << 16. On f10 == 0x6E: f44 = -0x18 on the f24 record, then
 * (fallthrough, as for 0x50) its f46 = 0. */
void func_80104630(StgRec *record) {
    StgMove *child_motion;

    child_motion = PS1_P(StgMove, record->f24);
    switch (record->f10) {
    case 0:
        record->f06 = 0;
        func_80103B34(0xB, 0, 0, 0, 0U);
        ((PL_WORK *)D_800B51B0)->f00 &= 0xFD;
        *PS1_P(u8, record->f28) |= 2;
        child_motion->pos.y = -0x12C;
        child_motion->pos.z = -0x96;
        ((StgRec *)child_motion)->f46 = -0x18;
        child_motion->pos.x = 0;
        ((StgRec *)child_motion)->f44 = 0;
        ((StgRec *)child_motion)->f00 |= 2;
        child_motion->fix.x = (s32)((u32)child_motion->pos.x << 16);
        child_motion->fix.y = (s32)((u32)child_motion->pos.y << 16);
        child_motion->fix.z = (s32)((u32)child_motion->pos.z << 16);
        return;
    case 0x6E:
        ((StgRec *)child_motion)->f44 = -0x18;
    case 0x50:
        ((StgRec *)child_motion)->f46 = 0;
        return;
    }
}

/* On f10 == 0, on the record at f24: pos = (0, -0x190, -0x50), the bytes at +0xFB, +0x103 and
 * +0x107 = -1, f46 = 4, f44 = 0, f00 |= 2, fix = pos << 16. On f10 == 30: its f46 = 0. */
void func_80104740(StgRec *record) {
    StgRec *c;
    StgMove *m;

    c = PS1_P(StgRec, record->f24);
    m = (StgMove *)c;
    switch (record->f10) {
    case 0:
        m->pos.y = -0x190;
        m->pos.z = -0x50;
        ((s8 *)c)[0xFB] = -1; /* PS1-layout */
        c->f103 = -1;
        c->f107 = -1;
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

/* Switch on f06. 0: func_80031A4C(record at f28), func_80031824(record at f24),
 * func_8001EAE8(D_8012FFA0), f06 += 1. 1: while f10 < 0x96, the u16 a of the stage IDX record for
 * the tile at (-0xF9, -1, -0x12) is reduced by 2 and that of (0xF9, -1, -0x12) is raised by 2;
 * from f10 >= 0x96, f06 += 1. */
void func_801047D0(StgRec *record) {
    s16 pos[3];
    s32 idx;

    switch (record->f06) {
    case 0:
        func_80031A4C(PS1_P(u8, record->f28));
        func_80031824(PS1_P(u8, record->f24));
        func_8001EAE8(D_8012FFA0);
        record->f06 = record->f06 + 1;
        return;
    case 1:
        if (record->f10 < 0x96) {
            pos[0] = -0xF9;
            pos[1] = -1;
            pos[2] = -0x12;
            idx = Map_cell_tile(pos);
            ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[idx].a -= 2;
            pos[0] = 0xF9;
            pos[1] = -1;
            pos[2] = -0x12;
            idx = Map_cell_tile(pos);
            ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[idx].a += 2;
            return;
        }
        record->f06 = record->f06 + 1;
        return;
    }
}

/* On f10 == 0: f06 = 0. On f10 == 0x96: on the record at f24, f44 = 0x50, f0C = 1, f0D = 0x15. */
void func_801048F8(StgRec *record) {
    s32 sel = record->f10;
    StgRec *obj = PS1_P(StgRec, record->f24);

    switch (sel) {
    case 0x0:
        record->f06 = 0;
        return;
    case 0x96:
        obj->f44 = 0x50;
        obj->f0C = 1;
        obj->f0D = 0x15;
        return;
    }
}

/* On f10 == 0: clears mask 0x02 of f00 of the record at f24, func_80103B34(2, 0, -0xC1, 0x898,
 * 0x800), stores constants in D_800B51B8, D_800B51B9, D_800B55D8..D_800B55F8, D_800B5224 and
 * D_800B5226, sets mask 0x03 of pl->f00 and mask 0x10 of pl->fBD, func_80103A14(3),
 * func_801039DC(3). On f10 == 0x3C: func_801039DC(6). Every call ends with func_80103A4C() and
 * func_80103B9C(0x50). */
void func_8010493C(StgRec *obj) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (obj->f10) {
    case 0:
        PS1_P(StgRec, obj->f24)->f00 &= 0xFD;
        func_80103B34(2, 0, -0xC1, 0x898, 0x800U);
        D_800B51B8 = 3;
        D_800B51B9 = 1;
        D_800B55EA = -0xC1;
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

/* On f10 == 0: func_80103B34(0xB, 0, 0, 0, 0); on the record at f24 sets pos = (0, -1, -0x15E),
 * f0C = 1, f0D = 0x14, f44 = 0, f00 |= 2, fix = pos << 16. Every call: the u16 a of the stage IDX
 * record for the tile at (-0xF9, -1, -0x12) += 3 and that of (0xF9, -1, -0x12) -= 3. */
void func_80104A80(StgRec *record) {
    s16 tile_pos[3];
    StgMove *child_motion;
    s32 left_tile;
    s32 right_tile;

    child_motion = PS1_P(StgMove, record->f24);
    if (record->f10 == 0) {
        func_80103B34(0xB, 0, 0, 0, 0U);
        child_motion->pos.y = -1;
        child_motion->pos.z = -0x15E;
        ((StgRec *)child_motion)->f0C = 1;
        ((StgRec *)child_motion)->f0D = 0x14;
        child_motion->pos.x = 0;
        ((StgRec *)child_motion)->f44 = 0;
        ((StgRec *)child_motion)->f00 |= 2;
        child_motion->fix.x = (s32)((u32)child_motion->pos.x << 16);
        child_motion->fix.y = (s32)((u32)child_motion->pos.y << 16);
        child_motion->fix.z = (s32)((u32)child_motion->pos.z << 16);
    }
    tile_pos[0] = -0xF9;
    tile_pos[1] = -1;
    tile_pos[2] = -0x12;
    left_tile = Map_cell_tile(tile_pos);
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[left_tile].a += 3;
    tile_pos[0] = 0xF9;
    tile_pos[1] = -1;
    tile_pos[2] = -0x12;
    right_tile = Map_cell_tile(tile_pos);
    ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[right_tile].a -= 3;
}

extern u8 D_8012FF64[];
extern u8 D_8012FFB4[];
extern u8 D_80130000[];

/* Title controller step on sub. 0: D_800B5320 = 0, clears mask 0x02 of pl->f00,
 * func_8002EE90(0x7E, 0x80), func_8001E6C0(0, 0, 0), func_80103B34(0xF, 0, 0, 0, 0), D_800BC7F0 =
 * D_8012FFB4, cb = D_80130000, f0C = 0, func_8001EAE8(D_8012FF64), sub += 1. 1: sub += 1 when
 * func_80042238(pl) is nonzero. 2: D_80139710 = 0, Cd_enqueue_4_id(0x20010021), sub = 0, f06 = 0,
 * f07 = 0, state += 1. Every call ends with func_8001EC0C() and func_8001F070(). */
void func_80104BAC(StgRec *h) {
    TitleCtl *controller = (TitleCtl *)h; /* PS1-layout: the title controller record */
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (controller->sub) {
    case 0:
        D_800B5320 = 0;
        pl->f00 &= 0xFD;
        func_8002EE90(0x7E, 0x80);
        func_8001E6C0(0, 0, 0);
        func_80103B34(0xF, 0, 0, 0, 0U);
        D_800BC7F0 = PS1_A(D_8012FFB4);
        controller->cb = PS1_A(D_80130000);
        controller->f0C = 0;
        func_8001EAE8(D_8012FF64);
        controller->sub++;
        break;
    case 1:
        if (func_80042238((u8 *)pl) != 0) {
            controller->sub++;
        }
        break;
    case 2:
        D_80139710 = 0;
        Cd_enqueue_4_id(0x20010021U);
        controller->sub = 0;
        controller->f06 = 0;
        h->f07 = 0;
        controller->state++;
        break;
    }
    func_8001EC0C();
    func_8001F070();
}

extern u8 D_80130010[];
extern u8 D_80130498[];

/* A step of the title controller (the TitleCtl view): sub 0 waits for func_8001D878, then sets up the screen record and the
 * callback record D_80130498 and clears bit 0x80 of D_80139710; subs 1-3 run the callback (sub 3 only when f08 is not 0xFF).
 * Once D_80139710 has bit 0 set and bit 0x80 clear (sub 1 also sets bit 1), it plays 8 (func_80017C30), calls
 * func_8002EE90(0x17E, 0x80) and moves to the next state (sub 0); sub 3 with f08 0xFF moves on at once. Sets bit 0 of
 * D_80139710 when func_8001DE84 reports an input; ends with func_8001F070. */
void func_80104CE8(StgRec *h) {
    TitleCtl *ctl = (TitleCtl *)h; /* PS1-layout: the title controller record */

    switch (ctl->sub) {
    case 0:
        func_8001EC0C();
        if (func_8001D878() != 0) {
            func_8001F1DC();
            D_800BC7F0 = PS1_A(D_80130010);
            D_80139710 &= ~0x80;
            ctl->cb = PS1_A(D_80130498);
            ctl->sub++;
        }
        break;
    case 1:
        PS1_FN(StgFn, PS1_P(u32, ctl->cb)[1])((StgRec *)ctl);
        if (!(D_80139710 & 0x80) && (D_80139710 & 1)) {
            D_80139710 |= 2;
            func_80017C30(8);
            func_8002EE90(0x17E, 0x80);
            ctl->sub = 0;
            ctl->state++;
        }
        func_8001EC0C();
        break;
    case 2:
        PS1_FN(StgFn, PS1_P(u32, ctl->cb)[1])((StgRec *)ctl);
        func_8001EC0C();
        break;
    case 3:
        if (ctl->f08 != 0xFF) {
            PS1_FN(StgFn, PS1_P(u32, ctl->cb)[1])((StgRec *)ctl);
            if (!(D_80139710 & 0x80) && (D_80139710 & 1)) {
                func_80017C30(8);
                func_8002EE90(0x17E, 0x80);
                ctl->sub = 0;
                ctl->state++;
            }
        } else {
            ctl->sub = 0;
            ctl->state++;
        }
        func_8001EC0C();
        break;
    }
    if (func_8001DE84() != 0) {
        D_80139710 |= 1;
    }
    func_8001F070();
}

extern u8 D_800B526D;
extern s8 D_800B5318;
extern s8 D_800B5319;
s32 func_80048D08(s32, s16 *);
StgRec *func_8011F27C(void);

/* The start-up state machine of an st1a record (state byte f05; the caller is not known, so no name). State 0, once D_80098A72 is zero: sets the player
 * block (pl) and its position words D_800B55D8..F8 to their start values, sets two player flag bits, queues the CD commands (Cd_enqueue_2 / Cd_enqueue_6)
 * and goes on to state 1, which picks 2 or 3 by bit 1 of D_80139710 (what that word holds was not read). State 2 waits for the CD (Cd_is_busy). State 3 sets
 * up two effect pairs at (-0x100 / 0x100, 0, 0xB00) with the words 0x40A00 / 0x40B00, resets the block D_800C3560..71, stores the address of the record
 * func_8011F27C returns in fA0, plays sound 0x2F and clears f00. */
void func_80104EC8(StgRec *rec) {
    s16 at[3];
    PL_WORK *pl = (PL_WORK *)D_800B51B0;

    switch (rec->f05) {
    case 0:
        if (D_80098A72 == 0) {
            D_800B51B8 = 3;
            D_800B51B9 = 1;
            D_800B55EA = -1;
            D_800B55DC = -0x10000;
            D_800B55E8 = 0;
            D_800B55EC = 0;
            D_800B55D8 = 0;
            D_800B55E0 = 0;
            D_800B55F4 = 0;
            D_800B55F0 = 0;
            D_800B55F2 = 0x800;
            D_800B55F8 = 0;
            D_800B5318 = 0;
            D_800B5319 = 0;
            pl->f00 |= 3;
            D_800B526D |= 0x10;
            Cd_enqueue_2(0, 1, 0);
            if (D_80139710 & 2) {
                Cd_enqueue_6(0xBF);
            }
            rec->f05++;
        }
        return;
    case 1:
        if (D_80139710 & 2) {
            rec->f05 = 2;
            return;
        }
        rec->f05 = 3;
        return;
    case 2:
        if (Cd_is_busy() == 0) {
            rec->f05++;
        }
        break;
    case 3:
        if (!(D_80139710 & 2)) {
            func_8002EE90(0x17E, 0x80);
        }
        func_8003697C();
        D_800A395C = 1;
        func_80039820();
        if (D_80139710 != 0) {
            func_80017C30(0);
        }
        at[0] = -0x100;
        at[1] = 0;
        at[2] = 0xB00;
        func_8003AC9C(func_80048D08(2, at), 0x40A00);
        func_8003AC9C(func_80048D08(0xF, at), 0x40A00);
        at[0] = 0x100;
        at[1] = 0;
        at[2] = 0xB00;
        func_8003AC9C(func_80048D08(2, at), 0x40B00);
        func_8003AC9C(func_80048D08(0xF, at), 0x40B00);
        D_800C356C = -1;
        D_800C356E = 0x1A;
        D_800C356F = 0xF;
        D_800C3562 = -1;
        D_800C356A = 0x800;
        D_800C3560 = 0;
        D_800C3564 = 0;
        D_800C356D = 0;
        D_800C3571 = 0xFF;
        D_800C3570 = 0xFF;
        rec->fA0 = PS1_A(func_8011F27C());
        func_8001A008(0x2F, 1, 0);
        func_80042314((u8 *)pl);
        rec->f00 = 0;
        break;
    }
}

/* Runs the handler of a stage record: calls the function that the table D_80130508 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_80105200(StgRec *obj) {
    PS1_FN(StgFn, D_80130508[obj->f04])(obj);
}

/* Runs the handler of a stage record: calls the function that the table D_80130514 holds at the record's byte f04 (offset 0x04), with the record as its argument. */
void func_8010523C(StgRec *obj) {
    PS1_FN(StgFn, D_80130514[obj->f04])(obj);
}
