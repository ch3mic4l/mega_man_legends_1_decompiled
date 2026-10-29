#include "common.h"
#include "ps1ptr.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "memmap.h"
#include "stgmove.h"
#include "actoranim.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stagedata.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "scene.h"
#include "actorhelpers.h"
#include "ovl/stgrect.h"
#include "cdqueue.h"
#include "gamehelpers.h"

void func_80105250(StgRec *);
void func_80104F9C(StgRec *);

void func_80104F1C(StgRec *);

void func_801048C0(StgRec *);

void func_80104264(StgRec *);
void func_801042A0(StgRec *);

void func_80104184(StgRec *);

void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

void func_80031988(u8 *arg0);

void func_80031824(u8 *arg0);

extern u8 D_801067A4[];
extern u8 D_80106844[];
extern u8 D_80106864[];
extern u8 D_80106868[];
extern u8 D_8010688C[];
extern u8 D_801068A8[];
/* Stores the addresses of D_801067A4, D_80106844, D_80106864, D_80106868, D_8010688C and
 * D_801068A8 in the scratchpad words at 0x58, 0x5C, 0x60, 0x64, 0x68 and 0x6C. */
void func_80100048(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_801067A4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80106844);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80106864);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80106868);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8010688C);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_801068A8);
}

extern u32 D_801068E0[], D_80106940[], D_80106968[], D_80106C18[];
extern u8 D_80106978[], D_80106A18[];

extern s8 D_800C356D;

/* Draw set-up of the title entry D_800C1B61 selects. The entry's rectangle (the stage rectangle table, include/ovl/stgrect.h) goes to scratchpad 0x40..0x47
 * (x, y, x + w, y + h as bytes, w and h as halfwords) and its word to 0x48, the clear area STAGE_CLEAR_FIRST to 0x4C, a word of the entry's table to 0x50.
 * Then the spawn list (func_8002EA50) and the block and record the entry's tables name (func_800371A0) are started and func_8005DC10(0) runs. */
void Stg_entry_setup(void) {
    s32 off;
    s32 x, y, w, h;
    s32 entry;
    u32 *extra;
    func_80022FD4(PS1_P(u32, D_801068E0[D_800C1B61[0]]));
    off = D_800C1B61[0] * 8;
    w = STAGE_RECT_W(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = STAGE_RECT_H(off);
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = STAGE_RECT_X(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = STAGE_RECT_Y(off);
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    off = STAGE_RECT_WORD(off); /* from here the offset local holds the entry's word (the form that matches) */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    extra = &D_80106968[D_800C1B61[0]];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = off;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = *extra;
    func_8002EA50(PS1_P(u8, D_80106940[D_800C1B61[0]]), D_800C356D);
    entry = D_800C1B61[0];
    func_800371A0((u8 *)&D_80106A18[D_80106C18[entry] * 8], &D_80106978[entry * 40]);
    func_8005DC10(0);
}

void func_8001DA8C(u32 arg0);
extern u8 D_800989FC;

/* Calls func_8001DA8C(0x600), then adds 1 to the byte D_800989FC. */
void func_80100204(void) {
    u8 *p;

    func_8001DA8C(0x600);
    p = &D_800989FC;
    *p += 1;
}

s32 Sce_flag_test(u32 arg0);
void func_8001DDE4(s32 arg0);
void func_80100204(void);
extern u8 D_80106C28[];

/* When the byte D_800989FC is 0 calls func_80100204(); then walks the 4-byte entries of
 * D_80106C28 (halfword at +0, byte at +2) until the halfword is 0xFFFF and, at the first one for
 * which Sce_flag_test(halfword) is nonzero, calls func_8001DDE4(byte at +2) and returns. */
void func_80100238(void) {
    u8 *p;
    /* u16 kept: widening `v` to u32/s32 gives 3 differing lines (144 -> 140 B) (formlint) */
    u16 v;

    if (D_800989FC == 0) {
        func_80100204();
    }
    p = D_80106C28;
    v = *(u16 *)p;
    if (v != 0xFFFF) {
        do {
            if (Sce_flag_test(v) != 0) {
                func_8001DDE4(p[2]);
                return;
            }
            p += 4;
            v = *(u16 *)p;
        } while (v != 0xFFFF);
    }
}

extern s16 D_800C3560;
extern s16 D_800C3562;
extern s16 D_800C3564;
extern s16 D_800C356A;
extern s8 D_800C356C;
extern u8 D_800C3570;
extern u8 D_800C3571;

/* Sets D_800C356C = -1, D_800C356E = 2, D_800C356F = arg0, D_800C3570 and D_800C3571 = 0xFF; clears D_800C3560/62/64/6A/6D. */
void func_801002C8(s8 arg0) {
    D_800C356C = -1;
    D_800C356E = 2;
    D_800C356F = arg0;
    D_800C3560 = 0;
    D_800C3562 = 0;
    D_800C3564 = 0;
    D_800C356A = 0;
    D_800C356D = 0;
    D_800C3571 = 0xFF;
    D_800C3570 = 0xFF;
}

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];
/* Screen-wide fill: a 0x140 x 0xF0 TILE at (0, 0) with colour (r, g, b), code 0x60 | 2, built at
 * the primitive pointer in scratchpad 0x70, followed by a DR_MODE (SetDrawMode with (t << 5) |
 * 0xF); the pointer advances by 0x50; the tile and then the DR_MODE are added to the ordering
 * table (+0x74) of the buffer D_80098934[0] points at. */
void func_8010032C(u8 r, u8 g, u8 b, u16 t) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    TILE *tile = PS1_P(TILE, *prim_ptr);
    DR_MODE *dm; /* PS1-layout: the tile's slot is 0x28 bytes, the packet follows it */
    u32 *ot;
    setlen(tile, 3);
    setcode(tile, 0x60);
    tile->y0 = 0;
    tile->x0 = 0;
    tile->w = 0x140;
    tile->h = 0xF0;
    tile->r0 = r;
    tile->g0 = g;
    tile->b0 = b;
    setcode(tile, getcode(tile) | 2);
    dm = PS1_P(DR_MODE, *prim_ptr + 0x28);
    *prim_ptr = PS1_A(dm);
    SetDrawMode(dm, 0, 0, ((u32)t << 5) | 0xF, NULL);
    *prim_ptr += 0x28;
    ot = &PS1_P(StgDB, D_80098934[0])->ot;
    addPrim(ot, tile);
    addPrim(ot, dm);
}

extern u32 D_8010A5D4;
extern s8 D_800BBB00;
extern s8 D_800BBAC8;
extern s8 D_800BBA90;
extern u8 D_8010A5E4;
extern u8 D_8010A5E8;
extern u8 D_8010A5EC;
extern u8 D_8010A5F0;
extern u8 D_8010A5F4;

/* When f10 == 0: D_800BBB00 = 3, D_8010A5E8/EC/F0 = 0x60, D_800BBAC8 and D_800BBA90 cleared, D_8010A5E4 and D_8010A5F4 = 1.
 * When f10 == 0xBF: the record at f30 gets f24 = 0x06500000, f1C = f20 = 0, f09 = 2, state = 0 and mask 0x02 of f00 set.
 * When f10 == 0x15D: f0D of the record at D_8010A5D4 is cleared, D_8010A5E4 = 0 and f15E of the record at f30 = 0x1884. */
void func_80100450(StgHdlRec *h) {
    StgRec *temp_a1;

    if (((StgRec *)h)->f10 == 0) {
        D_800BBB00 = 3;
        D_8010A5F0 = 0x60;
        D_8010A5EC = 0x60;
        D_8010A5E8 = 0x60;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_8010A5E4 = 1;
        D_8010A5F4 = 1;
    }
    if (((StgRec *)h)->f10 == 0xBF) {
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f30);
        temp_a1->f24 = 0x06500000;
        temp_a1->f1C = 0;
        temp_a1->f20 = 0;
        temp_a1->f09 = 2;
        temp_a1->state = 0;
        temp_a1->f00 |= 2;
    }
    if (((StgRec *)h)->f10 == 0x15D) {
        PS1_P(StgRec, D_8010A5D4)->f0D = 0;
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f30);
        D_8010A5E4 = 0;
        temp_a1->f15E = 0x1884;
    }
}

extern s32 D_800BBA98;
extern s32 D_800BBAD0;
extern u32 D_8010A5D8;
extern u32 D_8010A5DC;

#ifdef NON_MATCHING
void func_80100524(StgHdlRec *h) {
    StgRec *rec;
    u32 temp;

    if (((StgRec *)h)->f10 == 0) {
        D_800BBA90 = 3;
        D_800BBAC8 = 3;
        D_800BBB00 = 0;
        D_800BBA98 = 0xF00000;
        D_800BBAD0 = 0xF00000;
        rec = PS1_P(StgRec, ((StgRec *)h)->f30);
        D_8010A5D8 = 0x500000;
        D_8010A5DC = 0xFF060000;
        rec->f09 = 6;
        rec->f1C = 0;
        rec->f20 = 0;
        rec->f24 = 0;
        rec->state = 0;
        rec->f15E = 0x4210;
        PS1_P(StgRec, D_8010A5D4)->f0D = 1;
        D_8010A5E4 = 1;
    }
    if (((StgRec *)h)->f10 < 0xB4) {
        D_800BBA98 += (s32)0xFFFEAAAB;
        D_800BBAD0 += (s32)0xFFFEAAAB;
        temp = D_8010A5DC + 0x15555;
        *(u16 *)((u8 *)PS1_P(StgRec, D_8010A5D4) + 0x1E) = temp >> 16; /* PS1-layout: the high half of f1C */
        D_8010A5DC = temp;
        D_8010A5E4 = 1;
        D_8010A5F4 = 1;
        D_8010A5F0 = ((StgRec *)h)->f10 * 96 / 180;
        D_8010A5EC = D_8010A5F0;
        D_8010A5E8 = D_8010A5F0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100524);
#endif

void func_8010068C(void) {}

StgFx *func_80105884(s32 arg0, s16 arg1, s16 arg2, s16 arg3);
extern s16 D_800BBC3A;
extern s8 D_800BBC18;
extern s8 D_800BBCC0;
extern s16 D_800BBCE2;
extern s8 D_800BBCF0;

/* When f10 is 0: clears D_8010A5E4, D_800BBAC8 and D_800BBA90, sets D_800BBC3A to 0x80, D_800BBCE2 to 0x100, D_800BBC18 and D_800BBCC0 to 3
 * and D_800BBCF0 to 1, clears f0D of the record at D_8010A5D4 and calls func_80105884 with the word at +0x30 and the constants 0x3E8, 0 and
 * -0x1F4. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a constant parked in a local (D4) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80100694(StgHdlRec *h) {
    StgRec *rec = (StgRec *)h;
    s32 mode = 3; /* matching form: one shared constant register, loaded before the branch */
    if (rec->f10 == 0) {
        D_8010A5E4 = 0;
        PS1_P(StgRec, D_8010A5D4)->f0D = 0;
        D_800BBC3A = 0x80;
        D_800BBCE2 = 0x100;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_800BBC18 = mode;
        D_800BBCC0 = mode;
        D_800BBCF0 = 1;
        /* matching form: the raw read of f30 (not the field) keeps the load after the stores */
        func_80105884(*(s32 *)((u8 *)rec + 0x30) /* PS1-layout */, 0x3E8, 0, -0x1F4);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100694);
#endif

extern s16 D_800BBAB0;
void func_8002EE90(s32 a, s32 b);

/* When f10 == 0: calls func_801002C8(1) and func_8002EE90(0x40, 0x80); mask 0x02 of the first byte of the records at f24, f28, f2C and f34 is set
 * and of the one at f30 cleared; D_800BBA90 = 3, D_800BBAD0 and D_800BBA98 cleared, D_800BBAB0 = -0x50, D_800BBAC8 = 3, D_800BBC18 and D_800BBCC0 cleared. */
void func_80100728(StgHdlRec *h) {
    u8 *temp_v1;
    u8 *temp_v1_2;
    u8 *temp_v1_3;
    u8 *temp_v1_4;
    u8 *temp_v1_5;

    if (((StgRec *)h)->f10 == 0) {
        func_801002C8(1);
        func_8002EE90(0x40, 0x80);
        temp_v1 = PS1_P(u8, ((StgRec *)h)->f24);
        *temp_v1 |= 2;
        temp_v1_2 = PS1_P(u8, ((StgRec *)h)->f28);
        *temp_v1_2 |= 2;
        temp_v1_3 = PS1_P(u8, ((StgRec *)h)->f2C);
        *temp_v1_3 |= 2;
        temp_v1_4 = PS1_P(u8, ((StgRec *)h)->f30);
        *temp_v1_4 &= 0xFD;
        temp_v1_5 = PS1_P(u8, ((StgRec *)h)->f34);
        *temp_v1_5 |= 2;
        D_800BBA90 = 3;
        D_800BBAD0 = 0;
        D_800BBA98 = 0;
        D_800BBAB0 = -0x50;
        D_800BBAC8 = 3;
        D_800BBC18 = 0;
        D_800BBCC0 = 0;
    }
}

/* Empty: the body does nothing. */
void func_80100828(StgHdlRec *arg0) {}

/* When f10 == 0: the record at f24 gets f24 = 0xF7000000, f20 = 0xFE8D0000, f24 = 0xFFA80000, f09 = 0 and state = 0. */
void func_80100830(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f24 = 0xF7000000;
        temp_v1->f20 = 0xFE8D0000;
        temp_v1->f24 = 0xFFA80000;
        temp_v1->f09 = 0;
        temp_v1->state = 0;
    }
}

/* Empty: the body does nothing. */
void func_8010086C(StgHdlRec *arg0) {}

/* When f10 == 0: the record at f24 gets f1C = 0xF6C10000, f20 = 0xFF9F0000, f24 = 0xFEA00000, f09 = 1, state = 0, f56 = 0;
 * the record at f28 gets f09 = 3 and state = 0. When f10 == 0x6C: the record at f24 gets f09 = 2 and state = 0. */
void func_80100874(StgHdlRec *h) {
    StgRec *var_a1;

    var_a1 = PS1_P(StgRec, ((StgRec *)h)->f24);
    if (((StgRec *)h)->f10 == 0) {
        var_a1->f1C = 0xF6C10000;
        var_a1->f20 = 0xFF9F0000;
        var_a1->f24 = 0xFEA00000;
        var_a1->f09 = 1;
        var_a1->state = 0;
        var_a1->f56 = 0;
        var_a1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        var_a1->f09 = 3;
        var_a1->state = 0;
    }
    if (((StgRec *)h)->f10 == 0x6C) {
        var_a1->f09 = 2;
        var_a1->state = 0;
    }
}

/* When f10 == 0x32: the record at f24 gets f09 = 3, state = 0. When f10 == 0: the record at f28 gets f09 = 0, state = 0. */
void func_801008D8(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a1;

    temp_a1 = PS1_P(StgRec, arg0->f24);
    if (arg0->f10 == 0x32) {
        temp_a1->f09 = 3;
        temp_a1->state = 0;
    }
    temp_a1 = PS1_P(StgRec, arg0->f28);
    if (arg0->f10 == 0) {
        temp_a1->f09 = 0;
        temp_a1->state = 0;
    }
}

/* The record at f28 gets f09 = 3, state = 0 when f10 == 0x1E, and f09 = 4, state = 0 when f10 == 0xB4. */
void func_80100914(StgHdlRec *h) {
    StgRec *temp_a1;

    temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f28);
    if (((StgRec *)h)->f10 == 0x1E) {
        temp_a1->f09 = 3;
        temp_a1->state = 0;
    }
    if (((StgRec *)h)->f10 == 0xB4) {
        temp_a1->f09 = 4;
        temp_a1->state = 0;
    }
}

/* When f10 == 0: the record at f24 gets f09 = 4 and state = 0. */
void func_80100950(StgRec *arg0) {
    StgRec *temp;

    temp = PS1_P(StgRec, arg0->f24);
    if (arg0->f10 == 0) {
        temp->f09 = 4;
        temp->state = 0;
    }
}


/* When f10 == 0: the record at f24 gets f09 = 5, state = 0, f0D = 1; the record at f28 gets f09 = 3, state = 0; D_800BBAB0 = 0.
 * When f10 == 0x4F: the record at f24 gets f0D = 0. */
void func_80100970(StgHdlRec *h) {
    StgRec *temp_v1;
    StgRec *temp_v1_2;

    if (((StgRec *)h)->f10 == 0) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f09 = 5;
        temp_v1->state = 0;
        temp_v1->f0D = 1;
        temp_v1_2 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_v1_2->f09 = 3;
        temp_v1_2->state = 0;
        D_800BBAB0 = 0;
    }
    if (((StgRec *)h)->f10 == 0x4F) {
        temp_v1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_v1->f0D = 0;
    }
}

extern s16 D_800BBAB0;

/* When f10 == 0: D_800BBAB0 = -0x50. */
void func_801009D4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800BBAB0 = -0x50;
    }
}

/* When f10 == 0: the record at f28 gets f09 = 5 and state = 0; D_800BBAB0 = 0x50. */
void func_801009F4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp;

    if (arg0->f10 == 0) {
        temp = PS1_P(StgRec, arg0->f28);
        temp->f09 = 5;
        temp->state = 0;
        D_800BBAB0 = 0x50;
    }
}

StgFx *func_80105724(u32, s32, s32, s32, u8);
extern s32 D_800BBCC4;
extern s32 D_800BBCC8;
extern s16 D_800BBCE0;

/* When f10 == 0: calls func_801002C8(0); D_800BBC18 and D_800BBCC0 = 3, D_800BBAC8, D_800BBA90, D_800BBCC4, D_800BBCC8 and D_800BBCE0 cleared,
 * D_800BBCE2 = 0x100; mask 0x02 of the first byte of the records at f24, f28, f2C and f34 is cleared and of the one at f30 set; then calls
 * func_8002EE90(0x40, 0x80) and func_80105884(f30, 0x3E8, 0, -0x1F4). Every frame: when the scratchpad halfword at +0x2 has its low three bits
 * set, calls func_80105724(f30, 0x190, -0x64, 0x12C, 1). */
void func_80100A28(StgHdlRec *h) {
    u8 *temp_v1;
    u8 *temp_v1_2;
    u8 *temp_v1_3;
    u8 *temp_v1_4;
    u8 *temp_v1_5;
    s32 mask = ~2; /* matching form: a signed int mask is loaded into a register (-3); a u8 &= ~2 folds to andi 0xFD */

    if (((StgRec *)h)->f10 == 0) {
        func_801002C8(0);
        D_800BBC18 = 3;
        D_800BBCC0 = 3;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_800BBCC4 = 0;
        D_800BBCC8 = 0;
        D_800BBCE0 = 0;
        D_800BBCE2 = 0x100;
        /* matching form: the raw read of f24 (not the field) keeps the load after the global stores */
        temp_v1 = PS1_P(u8, *(u32 *)((u8 *)h + 0x24)); /* PS1-layout */
        *temp_v1 &= mask;
        temp_v1_2 = PS1_P(u8, ((StgRec *)h)->f28);
        *temp_v1_2 &= mask;
        temp_v1_3 = PS1_P(u8, ((StgRec *)h)->f2C);
        *temp_v1_3 &= mask;
        temp_v1_4 = PS1_P(u8, ((StgRec *)h)->f30);
        *temp_v1_4 |= 2;
        temp_v1_5 = PS1_P(u8, ((StgRec *)h)->f34);
        *temp_v1_5 &= mask;
        func_8002EE90(0x40, 0x80);
        func_80105884(((StgRec *)h)->f30, 0x3E8, 0, -0x1F4);
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        func_80105724(((StgRec *)h)->f30, 0x190, -0x64, 0x12C, 1U);
    }
}

u8 * func_80104448(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);

/* Scene step of the st02 handler: on its first frame (f10 == 0) it enters mode 1, clears D_800BBCC0, sets flag bit 1 of the f2C record and clears
 * it on the f30 record, resets the five D_8010A5xx counters, starts the 0x40/0x80 effect and places two 0x18-byte records at fixed positions. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80100B6C(StgHdlRec *h) {
    s16 spawn_pos[3];
    u8 *obj_a;
    u8 *obj_b;
    s32 mask;
    s32 flags;

    if (((StgRec *)h)->f10 == 0) {
        func_801002C8(1);
        D_800BBCC0 = 0;
        /* matching form: the raw read of f2C (not the field) keeps the load after the global store */
        obj_a = PS1_P(u8, *(u32 *)((u8 *)h + 0x2C)); /* PS1-layout */
        *obj_a |= 2;
        obj_b = PS1_P(u8, ((StgRec *)h)->f30);
        mask = ~2; /* matching form: the original keeps -3 in a register (s0), shared by the clear below and the 5th argument of func_80104448 */
        flags = *obj_b & mask; /* matching form: the clear through a word-wide local keeps the register and (a plain `*p &= mask` folds to andi 0xFD) */
        *obj_b = flags;
        D_8010A5E4 = 1;
        D_8010A5F0 = 0x20;
        D_8010A5EC = 0x20;
        D_8010A5E8 = 0x20;
        D_8010A5F4 = 2;
        func_8002EE90(0x40, 0x80);
        spawn_pos[0] = -0x7DA;
        spawn_pos[1] = -0x17;
        spawn_pos[2] = 0x82A;
        func_80104448(spawn_pos, 0x18, 0, 0x1E, mask, 1);
        spawn_pos[0] = -0x7BC;
        spawn_pos[1] = -0x64;
        spawn_pos[2] = 0x88E;
        func_80104448(spawn_pos, 0x18, 0, 0x1E, mask, 1);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100B6C);
#endif

/* When f10 == 0: calls func_801002C8(0); D_8010A5E4 = 0; mask 0x02 of the first byte of the record at f2C is cleared and of the one at f30 set;
 * func_8002EE90(0x40, 0x80); D_800BBCC0 = 3, D_800BBCC4, D_800BBCC8 and D_800BBCE0 cleared, D_800BBCE2 = 0x100; func_80105884(f30, 0x3E8, 0, -0x1F4).
 * Whenever the low three bits of the halfword at scratchpad 0x2 are all set: func_80105724(f30, 0x190, -0x64, 0x12C, 1). */
void func_80100C90(StgHdlRec *h) {
    u8 *temp_v1;
    u8 *temp_v1_2;

    if (((StgRec *)h)->f10 == 0) {
        func_801002C8(0);
        temp_v1 = PS1_P(u8, ((StgRec *)h)->f2C);
        D_8010A5E4 = 0;
        *temp_v1 &= 0xFD;
        temp_v1_2 = PS1_P(u8, ((StgRec *)h)->f30);
        *temp_v1_2 |= 2;
        func_8002EE90(0x40, 0x80);
        D_800BBCC0 = 3;
        D_800BBCC4 = 0;
        D_800BBCC8 = 0;
        D_800BBCE0 = 0;
        D_800BBCE2 = 0x100;
        /* the f30 read is a plain word access, not a field access: it keeps its place after the global stores (matching form) */
        func_80105884(*(u32 *)((u8 *)h + 0x30), 0x3E8, 0, -0x1F4); /* PS1-layout */
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        func_80105724(((StgRec *)h)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* When f10 == 0: calls func_801002C8(1); D_800BBAC8 and D_800BBA90 = 3, D_800BBCC0 and D_800BBC18 cleared; the record at f24 gets
 * f1C = 0xF6500000, f20 = 0xFF9F0000, f24 = 0xFF700000 and mask 0x02 of f00 set; the record at f28 gets f09 = 6, state = 0, f0C = 1 and mask 0x02 of f00 set;
 * mask 0x02 of the first byte of the record at f30 is cleared and of the one at f34 set; then calls func_8002EE90(0x40, 0x80).
 * When f10 == 0xC8: f0C of the record at f28 = 0. */
void func_80100D78(StgHdlRec *h) {
    u8 *temp_v1;
    u8 *temp_v1_2;
    StgRec *temp_a0;
    StgRec *temp_a0_2;

    if (((StgRec *)h)->f10 == 0) {
        func_801002C8(1);
        D_800BBAC8 = 3;
        D_800BBA90 = 3;
        D_800BBCC0 = 0;
        D_800BBC18 = 0;
        /* matching form: the raw read of f24 (not the field) keeps the load after the global stores */
        temp_a0 = PS1_P(StgRec, *(u32 *)((u8 *)h + 0x24)); /* PS1-layout */
        temp_a0->f1C = 0xF6500000;
        temp_a0->f20 = 0xFF9F0000;
        temp_a0->f24 = 0xFF700000;
        temp_a0->f00 = temp_a0->f00 | 2;
        temp_a0_2 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_a0_2->f09 = 6;
        temp_a0_2->state = 0;
        temp_a0_2->f0C = 1;
        temp_a0_2->f00 = temp_a0_2->f00 | 2;
        temp_v1 = PS1_P(u8, ((StgRec *)h)->f30);
        *temp_v1 &= 0xFD;
        temp_v1_2 = PS1_P(u8, ((StgRec *)h)->f34);
        *temp_v1_2 |= 2;
        func_8002EE90(0x40, 0x80);
    }
    if (((StgRec *)h)->f10 == 0xC8) {
        temp_a0 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_a0->f0C = 0;
    }
}

/* When f10 == 0: the record at f24 gets f56 = 0x400, f09 = 6 and state = 0. */
void func_80100E74(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp;

    if (arg0->f10 == 0) {
        temp = PS1_P(StgRec, arg0->f24);
        temp->f56 = 0x400;
        temp->f09 = 6;
        temp->state = 0;
    }
}

extern s8 D_800BBA90;
extern s8 D_800BBAC8;
extern s8 D_800BBB00;
extern s8 D_800BBB38;

/* When f10 == 0: D_800BBC18, D_800BBB00, D_800BBAC8 and D_800BBA90 = 0; D_800BBB38 = 3. */
void func_80100EA4(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f10 == 0) {
        D_800BBC18 = 0;
        D_800BBB00 = 0;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_800BBB38 = 3;
    }
}

/* When f10 == 0: clears bit 1 of the byte at f24, the record at f28 gets f09 = 2 and state = 0; D_800BBB38 = 0, D_800BBAC8 = 3, D_800BBA90 = 3.
 * Whenever the low three bits of the halfword at scratchpad 0x2 are all set: func_80105724(f30, 0x190, -0x64, 0x12C, 1). */
void func_80100EE4(StgHdlRec *h) {
    StgRec *rec;

    if (((StgRec *)h)->f10 == 0) {
        *PS1_P(u8, ((StgRec *)h)->f24) &= 0xFD;
        rec = PS1_P(StgRec, ((StgRec *)h)->f28);
        rec->f09 = 2;
        rec->state = 0;
        D_800BBB38 = 0;
        D_800BBAC8 = 3;
        D_800BBA90 = 3;
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        func_80105724(((StgRec *)h)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* Empty: the body does nothing. */
void func_80100F80(StgHdlRec *arg0) {}

extern s8 D_800BBBE0;
extern s32 D_800BBBE4;
extern s32 D_800BBBE8;
extern s16 D_800BBC02;

#ifdef NON_MATCHING
/* FUNCTIONAL (m7-stageasm19): equivalence checked against the asm by the native test src/pc/functest/st02_func_80100F88.c. Best device-free form: 328 B vs 332 B, 35 lines off (score 1690/1700):
 * the target keeps the mask -3 in one register for the four `and`s and reuses one pointer register, which needs a mask local (the sibling func_80100A28 carries `s32 mask = ~2`) or raw word stores
 * (docs/hard-m7-sweep88.md, docs/hard-m7-sw29.md, docs/hard-m7-stageasm19.md). Init when f10 == 0 (the record at f30 reset, the globals cleared, bit 1 cleared on four records and set on f30); every call: D_800BBC02 -= 6,
 * and func_80105724(f30, 0x190, -0x64, 0x12C, 1) when the low three bits of the scratchpad halfword at 2 are all set. */
void func_80100F88(StgHdlRec *h) {
    StgRec *rec;

    if (((StgRec *)h)->f10 == 0) {
        func_801002C8(0);
        rec = PS1_P(StgRec, ((StgRec *)h)->f30);
        rec->f09 = 1;
        rec->f1C = 0;
        rec->f20 = 0;
        rec->f24 = 0;
        rec->state = 0;
        D_800BBBE0 = 3;
        D_800BBAC8 = 0;
        D_800BBA90 = 0;
        D_800BBBE8 = 0;
        D_800BBBE4 = 0;
        D_800BBC02 = -0x200;
        *PS1_P(u8, ((StgRec *)h)->f24) &= 0xFD;
        *PS1_P(u8, ((StgRec *)h)->f28) &= 0xFD;
        *PS1_P(u8, ((StgRec *)h)->f2C) &= 0xFD;
        *PS1_P(u8, ((StgRec *)h)->f34) &= 0xFD;
        *PS1_P(u8, ((StgRec *)h)->f30) |= 2;
    }
    D_800BBC02 -= 6;
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        func_80105724(((StgRec *)h)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80100F88);
#endif

/* When f10 == 0: the record at f30 gets f1C = f20 = f24 = 0, f09 = 3 and state = 0; D_800BBC02 = -0x80.
 * Whenever the low three bits of the halfword at scratchpad 0x2 are all set: func_80105724(f30, 0x190, -0x64, 0x12C, 1). */
void func_801010D4(StgHdlRec *h) {
    StgRec *rec;

    if (((StgRec *)h)->f10 == 0) {
        rec = PS1_P(StgRec, ((StgRec *)h)->f30);
        rec->f1C = 0;
        rec->f20 = 0;
        rec->f24 = 0;
        rec->f09 = 3;
        rec->state = 0;
        D_800BBC02 = -0x80;
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        func_80105724(((StgRec *)h)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

extern u16 D_800BBC00;

/* When f10 == 0: D_800BBBE8, D_800BBBE4 and D_800BBC02 cleared, D_800BBC00 = -0x400; the record at f30 gets f1C = f20 = f24 = 0, f09 = 0,
 * state = 0 and f56 = 0; func_8002EE90(0x40, 0x80). From f10 >= 0x73 on, every frame: D_800BBC00 += 0xB and D_800BBC02 += 0x21.
 * Whenever the low three bits of the halfword at scratchpad 0x2 are all set: func_80105724(f30, 0x190, -0x64, 0x12C, 1). */
void func_80101154(StgHdlRec *h) {
    StgRec *rec;
    u16 *p;

    if (((StgRec *)h)->f10 == 0) {
        D_800BBBE8 = 0;
        D_800BBBE4 = 0;
        D_800BBC02 = 0;
        *(s16 *)&D_800BBC00 = -0x400; /* signed view of the u16: the -0x400 constant is built with addiu (matching form) */
        /* the f30 read is a plain word access, not a field access: it keeps its place after the global stores (matching form) */
        rec = PS1_P(StgRec, *(u32 *)((u8 *)h + 0x30)); /* PS1-layout */
        rec->f1C = 0;
        rec->f20 = 0;
        rec->f24 = 0;
        rec->f09 = 0;
        rec->state = 0;
        rec->f56 = 0;
        func_8002EE90(0x40, 0x80);
    }
    if (((StgRec *)h)->f10 >= 0x73) {
        p = &D_800BBC00; /* address kept in a register for the load and the store (matching form) */
        *p = (u16)(*p + 0xB);
        D_800BBC02 = (u16) D_800BBC02 + 0x21;
    }
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 7) == 7) {
        func_80105724(((StgRec *)h)->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* D_800BBC00 += 0x16. Whenever the low three bits of the halfword at scratchpad 0x2 are all set: func_80105724(f30, 0x190, -0x64, 0x12C, 1). */
void func_80101240(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a3;
    u16 *temp_a0;

    temp_a3 = arg0;
    temp_a0 = &D_800BBC00;
    *temp_a0 = (u16)(*temp_a0 + 0x16);
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x02)) & 7) == 7) {
        func_80105724(temp_a3->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* Whenever the low three bits of the halfword at scratchpad 0x2 are all set: func_80105724(f30, 0x190, -0x64, 0x12C, 1). */
void func_801012A0(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x02)) & 7) == 7) {
        func_80105724(arg0->f30, 0x190, -0x64, 0x12C, 1);
    }
}

/* When f10 == 0: calls func_801002C8(1); mask 0x02 of the first byte of the record at f2C is set; func_8002EE90(0x40, 0x80); then three calls
 * func_80104448(pos, 0x18, 0, 0x1E, -3, 1) with pos = (-0x7DA, -0x17, 0x82A), (-0x7BC, -0x64, 0x88E) and (-0x794, -0x14, 0x834).
 * Every frame: D_8010A5E4 = 1, D_8010A5E8/EC/F0 = 0x20, D_8010A5F4 = 2. */
void func_801012E8(StgHdlRec *h) {
    s16 sp18[3];
    u8 *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        func_801002C8(1);
        temp_v1 = PS1_P(u8, ((StgRec *)h)->f2C);
        *temp_v1 |= 2;
        func_8002EE90(0x40, 0x80);
        sp18[0] = -0x7DA;
        sp18[1] = -0x17;
        sp18[2] = 0x82A;
        func_80104448(sp18, 0x18, 0, 0x1E, -3, 1);
        sp18[0] = -0x7BC;
        sp18[1] = -0x64;
        sp18[2] = 0x88E;
        func_80104448(sp18, 0x18, 0, 0x1E, -3, 1);
        sp18[0] = -0x794;
        sp18[1] = -0x14;
        sp18[2] = 0x834;
        func_80104448(sp18, 0x18, 0, 0x1E, -3, 1);
    }
    D_8010A5E4 = 1;
    D_8010A5F0 = 0x20;
    D_8010A5EC = 0x20;
    D_8010A5E8 = 0x20;
    D_8010A5F4 = 2;
}

/* When f10 == 0: f00 |= 2 on the records at f24 and f28, bit 1 set in the byte at f34; the record at f28 gets f09 = 0, state = 0;
 * D_800BBC00 = -0x50, D_800BBC02 = 0; func_8002EE90(0x40, 0x80). Always D_8010A5E4 = 0. */
void func_80101420(StgHdlRec *h) {
    StgRec *temp_a1;
    u8 *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f24);
        temp_a1->f00 |= 2;
        temp_a1 = PS1_P(StgRec, ((StgRec *)h)->f28);
        temp_a1->f00 |= 2;
        temp_v1 = PS1_P(u8, ((StgRec *)h)->f34);
        *temp_v1 |= 2;
        temp_a1->f09 = 0;
        temp_a1->state = 0;
        *(s16 *)&D_800BBC00 = -0x50; /* matching form: a signed halfword store (li -0x50) of the u16 global */
        D_800BBC02 = 0;
        func_8002EE90(0x40, 0x80);
    }
    D_8010A5E4 = 0;
}

/* When f10 == 0: the record at f24 gets f09 = 7, f1C = 0xF6C00000, f20 = 0xFF9F0000, state = 0, f24 = 0xFE620000 and f56 = 0. */
void func_801014BC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_v1;

    if (arg0->f10 == 0) {
        temp_v1 = PS1_P(StgRec, arg0->f24);
        temp_v1->f09 = 7;
        temp_v1->f1C = 0xF6C00000;
        temp_v1->f20 = 0xFF9F0000;
        temp_v1->state = 0;
        temp_v1->f24 = 0xFE620000;
        temp_v1->f56 = 0;
    }
}

extern s32 D_800BBC54;
extern s32 D_800BBC58;
extern s16 D_800BBC72;
extern s32 D_800BBC8C;
extern s32 D_800BBC90;
extern s16 D_800BBCAA;
extern s8 D_800BBC50;
extern s8 D_800BBC88;
extern u8 D_8010A5E0;

/* Camera/light setup step: on the first frame (f10 == 0) it writes three of the 0x38-byte records at D_800BBB70
 * (D_800BBBE0 is entry 2, D_800BBC50 entry 4, D_800BBC88 entry 5: byte +0 the kind, words +4 and +8 the position,
 * halfword +0x22 a timer); on frame 0x28 it sets D_8010A5E0. Matching forms: the stores go record by record, field
 * by field (storing the +0x22 halfword of entry 4 first, as the asm reads, is 17 differing lines and 4 bytes
 * shorter), and the record is read through the cast at each use (a local `StgRec *r` copy: 4 bytes shorter). */
void func_80101500(StgHdlRec *h) {
    if (((StgRec *)h)->f10 == 0) {
        D_800BBBE0 = 0;
        D_800BBC50 = 3;
        D_800BBC54 = 0;
        D_800BBC58 = 0xAE0000;
        D_800BBC72 = 0x18;
        D_800BBC88 = 3;
        D_800BBC8C = 0;
        D_800BBC90 = 0xAE0000;
        D_800BBCAA = 0x10;
    }
    if (((StgRec *)h)->f10 == 0x28) {
        D_8010A5E0 = 2;
    }
}

/* When the word at +0x0C (f0C..f0F) is 0: D_800BBC88 and D_800BBC50 are cleared. */
void func_80101588(StgHdlRec *h) {
    if (*(u32 *)&((StgRec *)h)->f0C == 0) { /* PS1-layout */
        D_800BBC88 = 0;
        D_800BBC50 = 0;
    }
}

extern s32 D_800BBB74;
extern s32 D_800BBB78;
extern s16 D_800BBB90;
extern u16 D_800BBB92[];
extern s32 D_800BBBAC;
extern s32 D_800BBBB0;
extern s16 D_800BBBC8;
extern u16 D_800BBBCA;
extern s8 D_800BBB70;
extern s8 D_800BBBA8;

/* When f10 == 0: calls func_801002C8(0); D_800BBB70 and D_800BBBA8 = 3, D_800BBB74 and D_800BBBAC = 0x01400000, D_800BBB78 and D_800BBBB0
 * cleared, D_800BBBC8 and D_800BBB90 = -0xE8B, D_800BBBCA and D_800BBB92[0] cleared; the record at f30 gets f1C = f20 = f24 = 0, f09 = 4, state = 0
 * and mask 0x02 of f00 set; mask 0x02 of f00 of the records at f24, f28, f2C and f34 is cleared; D_8010A5E0 = 0.
 * While f10 < 0x16: D_800BBB92[0] and D_800BBBCA += 0xFE each frame. When f10 == 0x16: D_800BBBC8 and D_800BBB90 = 0xE8B.
 * When f10 == 0x2C: D_800BBBC8, D_800BBB90, D_800BBBCA and D_800BBB92[0] are cleared. */
void func_801015B0(StgHdlRec *h) {
    StgRec *obj;

    if (((StgRec *)h)->f10 == 0) {
        s32 mask = ~2; /* matching form: the mask in a local; the literal ~2 in each &= changes 5 lines */

        func_801002C8(0);
        /* matching form: fixed store order (the 3 for D_800BBB70 and D_800BBBA8 stays in v1; other orders differ in 7 to 12 lines) */
        D_800BBB70 = 3;
        D_800BBB74 = 0x01400000;
        D_800BBBAC = 0x01400000;
        D_800BBB78 = 0;
        D_800BBBA8 = 3;
        D_800BBBB0 = 0;
        D_800BBBC8 = -0xE8B;
        D_800BBB90 = -0xE8B;
        D_800BBBCA = 0;
        D_800BBB92[0] = 0;
        /* matching form: the raw read of f30 (not the field): the plain field read is 4 bytes shorter and differs in 12 lines */
        obj = PS1_P(StgRec, *(u32 *)((u8 *)h + 0x30)); /* PS1-layout */
        obj->f1C = 0;
        obj->f20 = 0;
        obj->f24 = 0;
        obj->f09 = 4;
        obj->state = 0;
        obj->f00 |= 2;
        obj = PS1_P(StgRec, ((u32 *)h)[9]); /* PS1-layout */
        obj->f00 &= mask;
        obj = PS1_P(StgRec, ((StgRec *)h)->f28);
        obj->f00 &= mask;
        obj = PS1_P(StgRec, ((StgRec *)h)->f2C);
        obj->f00 &= mask;
        obj = PS1_P(StgRec, ((StgRec *)h)->f34);
        obj->f00 &= mask;
        D_8010A5E0 = 0;
    }
    if (((StgRec *)h)->f10 < 0x16) {
        D_800BBB92[0] += 0xFE;
        D_800BBBCA += 0xFE;
    }
    if (((StgRec *)h)->f10 == 0x16) {
        D_800BBBC8 = 0xE8B;
        D_800BBB90 = 0xE8B;
    }
    if (((StgRec *)h)->f10 == 0x2C) {
        D_800BBBC8 = 0;
        D_800BBB90 = 0;
        D_800BBBCA = 0;
        D_800BBB92[0] = 0;
    }
}

/* When f10 == 0: calls func_801002C8(2); D_800BBBE0 = 3, D_800BBB70, D_800BBBA8 and D_800BBC02 cleared; the record at f30 gets f1C = 0x07D00000,
 * f20 = 0xFA880000, f24 = 0xE8900000, f09 = 5 and state = 0; func_8002EE90(0x40, 0x80). */
void func_8010176C(StgHdlRec *h) {
    StgRec *temp_v1;

    if (((StgRec *)h)->f10 == 0) {
        func_801002C8(2);
        D_800BBBE0 = 3;
        D_800BBB70 = 0;
        D_800BBBA8 = 0;
        D_800BBC02 = 0;
        /* matching form: the raw read of f30 (not the field) keeps the load after the stores */
        temp_v1 = PS1_P(StgRec, *(u32 *)((u8 *)h + 0x30) /* PS1-layout */);
        temp_v1->f1C = 0x07D00000;
        temp_v1->f20 = 0xFA880000;
        temp_v1->f24 = 0xE8900000;
        temp_v1->f09 = 5;
        temp_v1->state = 0;
        func_8002EE90(0x40, 0x80);
    }
}

/* When f10 == 0: calls func_801002C8(1); the records at f24 and f28 each get mask 0x02 of f00 set, f09 = 8 and state = 0; mask 0x02 of the first byte
 * of the record at f34 is set; D_8010A5E0 = 1. */
void func_80101800(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp_a0;

    if (arg0->f10 == 0) {
        func_801002C8(1);
        temp_a0 = PS1_P(StgRec, arg0->f24);
        temp_a0->f00 |= 2;
        temp_a0->f09 = 8;
        temp_a0->state = 0;
        temp_a0 = PS1_P(StgRec, arg0->f28);
        temp_a0->f00 |= 2;
        temp_a0->f09 = 8;
        temp_a0->state = 0;
        *PS1_P(u8, arg0->f34) |= 2;
        D_8010A5E0 = 1;
    }
}

extern u8 D_8010A5E0;

/* When f10 == 0: the records at f24 and f28 each get f09 = 9 and state = 0; D_8010A5E0 = 0. */
void func_8010189C(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    StgRec *temp;

    if (arg0->f10 == 0) {
        temp = PS1_P(StgRec, arg0->f24);
        temp->f09 = 9;
        temp->state = 0;
        temp = PS1_P(StgRec, arg0->f28);
        temp->f09 = 9;
        temp->state = 0;
        D_8010A5E0 = 0;
    }
}

/* Setup step of a scene: on its first frame (f10 == 0) it clears bit 1 of the first byte of the object at f28 (three
 * times, as the original does), places two markers with func_80104448 and starts mode 3; on frame 0x3B it fades in.
 * Matching forms: the mask -3 is a local set before the `if` and passed on as the first call's fifth argument (the
 * original keeps one register, t0, for both; a literal ~2 folds the three masks to andi 0xFD and loads -3 again for
 * the call: 14 lines, 4 bytes longer), and the and is done on the word through the local `bits` (`*obj &= w` narrows
 * the and to a byte and loads a byte copy of the mask: 16 lines, 4 bytes longer). */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the constant -3 parked in a local (D4) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801018DC(StgHdlRec *h) {
    s16 spawn_pos[3];
    u8 *obj;
    s32 bits;
    s32 w = -3;

    if (((StgRec *)h)->f10 == 0) {
        obj = PS1_P(u8, ((StgRec *)h)->f28);
        bits = *obj & w;
        *obj = bits;
        obj = PS1_P(u8, ((StgRec *)h)->f28);
        bits = *obj & w;
        *obj = bits;
        obj = PS1_P(u8, ((StgRec *)h)->f28);
        bits = *obj & w;
        *obj = bits;
        spawn_pos[0] = 0x12C;
        spawn_pos[1] = -0x1F4;
        spawn_pos[2] = 0x1900;
        func_80104448(spawn_pos, 0x30, 1, 0x1E, w, 1);
        spawn_pos[0] = -0x12C;
        spawn_pos[1] = -0x190;
        spawn_pos[2] = 0x1900;
        func_80104448(spawn_pos, 0x30, 1, 0x1E, -2, 1);
        func_801002C8(3);
    }
    if (((StgRec *)h)->f10 == 0x3B) {
        func_8002EE90(0x40, 0x80);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_801018DC);
#endif

u8 * func_80104448(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);

/* When f10 == 0: calls func_801002C8(1); the record at f2C gets f09 = 2, f1C = 0xF8680000, f24 = 0x08000000, state = 0, f20 = 0, f56 = 0x130 and
 * mask 0x02 of f00 set; func_80104448(pos, 0x10, 0, 0x1E, -2, 1) is called three times, with pos (-0x7EE, -0x17, 0x802), (-0x76C, -0xA, 0x7EE) and
 * (-0x7C6, 0, 0x866). Always (also when f10 != 0): D_8010A5E4 = 1, D_8010A5F0, D_8010A5EC and D_8010A5E8 = 0x20, D_8010A5F4 = 2. */
void func_801019DC(StgHdlRec *h) {
    StgRec *arg0 = (StgRec *)h;
    s16 sp18[3];
    StgRec *temp_v0;

    if (arg0->f10 == 0) {
        func_801002C8(1);
        temp_v0 = PS1_P(StgRec, arg0->f2C);
        temp_v0->f09 = 2;
        temp_v0->f1C = 0xF8680000;
        temp_v0->f24 = 0x08000000;
        temp_v0->state = 0;
        temp_v0->f20 = 0;
        temp_v0->f56 = 0x130;
        temp_v0->f00 |= 2;
        sp18[0] = -0x7EE;
        sp18[1] = -0x17;
        sp18[2] = 0x802;
        func_80104448(sp18, 0x10, 0, 0x1E, -2, 1);
        sp18[0] = -0x76C;
        sp18[1] = -0xA;
        sp18[2] = 0x7EE;
        func_80104448(sp18, 0x10, 0, 0x1E, -2, 1);
        sp18[0] = -0x7C6;
        sp18[1] = 0;
        sp18[2] = 0x866;
        func_80104448(sp18, 0x10, 0, 0x1E, -2, 1);
    }
    D_8010A5E4 = 1;
    D_8010A5F0 = 0x20;
    D_8010A5EC = 0x20;
    D_8010A5E8 = 0x20;
    D_8010A5F4 = 2;
}

void func_8001E6C0(s32, s32, s32);
u8 *func_8001EAE8(u8 *arg0);
u8 *func_800316BC(void);
extern u32 D_800BC7F0;
extern u32 D_80106C30[];
extern u8 D_80107328[5 * 0x14];
extern u32 D_8010738C[];

/* Calls func_8001E6C0(0, 0, 0); D_800BC7F0 = the PS1 address of D_80106C30; func_8001EAE8 on the five 0x14-byte entries of D_80107328. The record
 * from func_80031618 (when not NULL) is kept as D_8010A5D4 and gets kind = 1, f2 = 1, f0C = f0D = 1, f1C = 0x50, f1E = 0x40. The record from
 * func_800316BC (when not NULL) gets kind = 1, f2 = 6, f0F = 0 and mask 0x20 of f06 set; four more from func_800316BC get kind = 1, f2 = 4, f3 = 0xA..0xD
 * and mask 0x20 of f06 set. Then D_8010A5E0 = 0 and fA4 = the PS1 address of D_8010738C. */
void func_80101B2C(StgHdlRec *arg0) {
    s32 i;
    StgFx *fx;
    StgFxNode *node;
    /* unused frame slot shared with the sibling functions st03:func_8010EC54, st08:func_8010890C, st09:func_8010D838 (in other stage overlays): the same 48 B frame, registers saved at sp+24/28/32/36/40, unused local area sp+16..23, sp+44..47 */
    s32 pad[2]; /* unused: the original frame is 8 bytes larger than the locals need */

    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80106C30);
    func_8001EAE8(D_80107328);
    func_8001EAE8(D_80107328 + 0x14);
    func_8001EAE8(D_80107328 + 0x28);
    func_8001EAE8(D_80107328 + 0x3C);
    func_8001EAE8(D_80107328 + 0x50);
    fx = (StgFx *)func_80031618();
    if (fx != NULL) {
        D_8010A5D4 = PS1_A(fx);
        fx->kind = 1;
        fx->f2 = 1;
        fx->f0C = 1;
        fx->f0D = 1;
        fx->f1C = 0x50;
        fx->f1E = 0x40;
    }
    node = (StgFxNode *)func_800316BC();
    if (node != NULL) {
        node->kind = 1;
        node->f2 = 6;
        node->f0F = 0;
        node->f06 |= 0x20;
    }
    for (i = 0; i < 4; i++) {
        node = (StgFxNode *)func_800316BC();
        if (node != NULL) {
            node->kind = 1;
            node->f2 = 4;
            node->f3 = i + 0xA;
            node->f06 |= 0x20;
        }
    }
    D_8010A5E0 = 0;
    arg0->fA4 = PS1_A(D_8010738C);
}

/* When f08 is not 0xFF, calls the handler at word 1 of the table whose address is in fA4, with
 * the record. */
void func_80101C80(StgHdlRec *arg0) {
    if (arg0->f08 != 0xFF) {
        PS1_FN(StgHdlFn, PS1_P(u32, arg0->fA4)[1])(arg0);
    }
}

s32 func_80042238(u8 *);
void func_80042314(u8 *);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void Cd_enqueue_2(s32, s32);
extern s16 D_80098A72;
extern s32 D_800BC7D0;
extern s32 D_800BC7D4;
extern s16 D_801074B4[4];
extern s16 D_801074BC[2];

/* The step handler of the stage-2 start scene (the family of st0c func_801019A8 and st0b func_80118D40), on the step byte f04 of its record: 0 waits until func_80042238 lets the
 * player be set and clears the player's two low flag bits, 1 queues the CD chunk 0x20000004, 2 waits for func_8001D878 and loads the word at +0xC with 0x14, 3 counts it down to 0
 * and calls func_80017C30 (2), 4 runs the scene's set-up func_80101B2C, 4 and 5 wait until D_80098A72 is 0 and the byte at the address in fA4 is 0xFF or func_8001DE84 reports
 * done, then call func_80017C30 (10). Steps 4 to 6 each frame run the table handler (func_80101C80), func_8001EC0C and, while D_8010A5E4 is set, the fade func_8010032C, set the
 * word D_800BC7D4 or D_800BC7D0 by the mode D_8010A5E0 (0: clear D_800BC7D4, 1 and 2: a halfword of a 4- or 2-entry table, indexed by the scratchpad halfword at +2, shifted up 16) and call func_8001F070; in step
 * 6 with D_80098A72 clear they set the camera mode 2 with request 3 / 1 and no position, clear the record's f00 (so it stops), queue Cd_enqueue_2 (0, 1), set bit 0 of the
 * player's first byte and call func_80042314. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with the constant 2 parked in a local (D4) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_80101CC0(StgHdlRec *scn) {
    switch (((StgRec *)scn)->f04) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            ((PL_WORK *)D_800B51B0)->f00 &= 0xFC;
            ((StgRec *)scn)->f04 += 1;
        }
        return;
    case 1:
        Cd_enqueue_4_id(0x20000004);
        ((StgRec *)scn)->f04 += 1;
        return;
    case 2:
        if (func_8001D878() != 0) {
            *(s32 *)((u8 *)scn + 0xC) = 0x14; /* PS1-layout */
            ((StgRec *)scn)->f04 += 1;
        }
        return;
    case 3:
        *(s32 *)((u8 *)scn + 0xC) -= 1; /* PS1-layout */
        if (*(s32 *)((u8 *)scn + 0xC) == 0) { /* PS1-layout */
            func_80017C30(2);
            ((StgRec *)scn)->f04 += 1;
        }
        return;
    case 4:
        func_80101B2C(scn);
        ((StgRec *)scn)->f04 += 1;
        /* fallthrough */
    case 5:
        if (D_80098A72 == 0 && (*PS1_P(u8, scn->fA4) == 0xFF || func_8001DE84() != 0)) {
            func_80017C30(0xA);
            ((StgRec *)scn)->f04 += 1;
        }
        /* fallthrough */
    case 6:
        func_80101C80(scn);
        func_8001EC0C();
        if (D_8010A5E4 != 0) {
            func_8010032C(D_8010A5E8, D_8010A5EC, D_8010A5F0, D_8010A5F4);
        }
        switch (D_8010A5E0) {
        case 0:
            D_800BC7D4 = 0;
            break;
        case 1:
            D_800BC7D4 = D_801074B4[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 3] << 16;
            break;
        case 2:
            D_800BC7D0 = D_801074BC[*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1] << 16;
            break;
        }
        func_8001F070();
        if (((StgRec *)scn)->f04 == 6 && D_80098A72 == 0) {
            s32 two = 2; /* matching: the constant in a local, and the identical arms below (the permuter's find) split the block so that the delay slot of the test above takes `li v1, 2` */
            if (scn) {
                D_800C356E = 3;
            } else {
                D_800C356E = 3;
            }
            D_800C356F = 1;
            D_800C356C = two;
            D_800C3560 = 0;
            D_800C3562 = 0;
            D_800C3564 = 0;
            D_800C356A = 0;
            D_800C356D = 0;
            D_800C3571 = 0xFF;
            D_800C3570 = two;
            func_8001DCD0(0x600);
            func_8001DCD0(0);
            ((StgRec *)scn)->f00 = 0;
            Cd_enqueue_2(0, 1);
            ((PL_WORK *)D_800B51B0)->f00 |= 1;
            func_80042314(D_800B51B0);
        }
        return;
    default:
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80101CC0);
#endif

void func_8002F9C4(u8 *arg0, u8 *arg1);

/* func_8002F9C4(arg0, NULL); the words at 0x158 = 0x02000200, 0x15C = 0x21080200 and 0x78 = 0; func_800322A8(arg0, 0, 0); f08++. */
void func_80101FD8(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, NULL);
    *(u32 *)((u8 *)arg0 + 0x158) = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x21080200;
    *(s32 *)((u8 *)arg0 + 0x78) = 0;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f08 = (u8)(arg0->f08 + 1);
}

void func_80030150(s32 *, s16 *);
void func_800334C4(s32);

/* func_80030150(arg0 + 0x1C, arg0 + 0x14); func_80032538(arg0); func_800334C4 with the record's PS1 address. */
void func_80102040(StgRec *arg0) {
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14));
    func_80032538(arg0);
    func_800334C4((s32)PS1_A(arg0));
}

/* f44 = 0xFF9C0000, f48 = 0xF4000000, f4C = 0x01000000, f0C = -0x4C, state++. */
void func_80102080(StgRec *r) {
    *(u32 *)&r->f44 = 0xFF9C0000;
    *(u32 *)&r->f48 = 0xF4000000;
    *(u32 *)&r->f4C = 0x01000000;
    r->f0C = -0x4C;
    r->state = (u8)(r->state + 1);
}

/* Adds to the StgMove fields as doubles: fix.x += -233016.888918016, ang.x += 36408.88918016, ang.y += 279620.26622976,
 * ang.z += -93206.755540992. Then f0C--; state++ when f0C reaches 0. */
void func_801020B0(StgRec *r) {
    StgMove *m = (StgMove *)r;

    m->fix.x = (s32)((double)m->fix.x + -233016.888918016);
    m->ang.x = (s32)((double)m->ang.x + 36408.88918016);
    m->ang.y = (s32)((double)m->ang.y + 279620.26622976);
    m->ang.z = (s32)((double)m->ang.z + -93206.755540992);
    r->f0C = r->f0C - 1;
    if (r->f0C == 0) {
        r->state = (u8)(r->state + 1);
    }
}

/* Empty: the body does nothing. */
void func_801021D0(StgRec *arg0) {}

extern u32 D_801074C0[];

/* Calls the handler D_801074C0[state] with the record, copies f46, f4A, f4E to f54, f56, f58, then func_80030150(&fix, &pos). */
void func_801021D8(StgRec *arg0) {
    s32 x;
    s32 y;
    s32 z;

    PS1_FN(StgFn, D_801074C0[arg0->state])(arg0);
    x = arg0->f46;
    y = arg0->f4A;
    z = arg0->f4E;
    arg0->f54 = x;
    arg0->f56 = y;
    arg0->f58 = z;
    func_80030150((s32 *)&((StgMove *)arg0)->fix, (s16 *)&((StgMove *)arg0)->pos);
}

/* state++. */
void func_80102244(StgRec *arg0) {
    arg0->state = (u8) (arg0->state + 1);
}

/* f24 += 0xFFF36886. */
void func_80102258(StgRec *arg0) {
    arg0->f24 += 0xFFF36886;
}

/* Empty: the body does nothing. */
void func_80102270(StgRec *arg0) {}

extern u32 D_801074CC[];

/* Calls the handler D_801074CC[state] with the record, then func_80030150(arg0 + 0x1C, arg0 + 0x14). */
void func_80102278(StgRec *arg0) {
    PS1_FN(StgFn, D_801074CC[arg0->state])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14));
}

/* f0C = 0x4B, f54 = f56 = f58 = 0, state++. */
void func_801022CC(StgRec *arg0) {
    arg0->f0C = 0x4B;
    arg0->f58 = 0;
    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->state = arg0->state + 1;
}

/* f0C-- (a byte); state++ when it reaches 0; f56 += 5. */
void func_801022F0(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = arg0->f0C - 1;
    arg0->f0C = temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        arg0->state = (u8) (arg0->state + 1);
    }
    arg0->f56 = (s16) (arg0->f56 + 5);
}

/* Empty: the body does nothing. */
void func_80102330(StgRec *arg0) {}

extern u32 D_801074D8[];

/* Calls the handler D_801074D8[state] with the record, then func_8002FEA4(arg0, 0x100, 0, 0). */
void func_80102338(StgRec *arg0) {
    PS1_FN(StgFn, D_801074D8[arg0->state])(arg0);
    func_8002FEA4((u8 *)arg0, 0x100, 0, 0);
}

/* f48 = 0x04000000, f4C = 0xFF000000, f44 = 0, f0C = 1, state++. */
void func_80102394(StgRec *arg0) {
    *(u32 *)&arg0->f48 = 0x04000000; /* PS1-layout */
    *(u32 *)&arg0->f4C = (u32)-0x1000000; /* PS1-layout */
    *(u32 *)&arg0->f44 = 0; /* PS1-layout */
    arg0->f0C = 1;
    arg0->state = arg0->state + 1;
}

/* f0C-- (a byte); when it reaches 0: f0C = 0x2D and state++. */
void func_801023C0(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = arg0->f0C - 1;
    arg0->f0C = temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        arg0->f0C = 0x2D;
        arg0->state = (u8) (arg0->state + 1);
    }
}

/* f0C-- (a byte); when it reaches 0: f0C = 0x2D and state++. Always: the word at 0x48 += 0xFFE82223, the word at 0x4C += 0x111111. */
void func_801023F4(StgRec *arg0) {
    u8 temp_v0;

    temp_v0 = ((u8 *)arg0)[0xC] - 1;
    ((u8 *)arg0)[0xC] = temp_v0;
    if (((u32)temp_v0 << 0x18) == 0) {
        ((u8 *)arg0)[0xC] = 0x2D;
        arg0->state = (u8)(arg0->state + 1);
    }
    *(s32 *)((u8 *)arg0 + 0x48) = *(s32 *)((u8 *)arg0 + 0x48) + 0xFFE82223;
    *(s32 *)((u8 *)arg0 + 0x4C) = *(s32 *)((u8 *)arg0 + 0x4C) + 0x111111;
}

/* Empty: the body does nothing. */
void func_80102450(StgRec *arg0) {}

extern u32 D_801074E4[];

/* Calls the handler D_801074E4[state] with the record, copies f46, f4A, f4E to f54, f56, f58, then func_80030150(arg0 + 0x1C, arg0 + 0x14).
 * Whenever the low two bits of the halfword at scratchpad 0x2 are both set: func_80105724(arg0, 0x190, -0x64, 0, 1) and func_80105724(arg0, -0x190, -0x64, 0xC8, 1). */
void func_80102458(StgRec *arg0) {
    s32 a, b, c; /* s32 temporaries keep the signed halfword loads */
    PS1_FN(StgFn, D_801074E4[arg0->state])(arg0);
    a = arg0->f46;
    b = arg0->f4A;
    c = arg0->f4E;
    arg0->f54 = a;
    arg0->f56 = b;
    arg0->f58 = c;
    func_80030150((s32 *)((u8 *)arg0 + 0x1C) /* PS1-layout */, (s16 *)((u8 *)arg0 + 0x14) /* PS1-layout */);
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3) == 3) {
        func_80105724(PS1_A(arg0), 0x190, -0x64, 0, 1);
        func_80105724(PS1_A(arg0), -0x190, -0x64, 0xC8, 1);
    }
}

/* f44 = 0, f48 = 0x08000000, f4C = 0, f0C = 0, state++. */
void func_80102514(StgRec *arg0) {
    *(u32 *)&arg0->f44 = 0; /* PS1-layout */
    *(u32 *)&arg0->f48 = 0x08000000; /* PS1-layout */
    *(u32 *)&arg0->f4C = 0; /* PS1-layout */
    arg0->f0C = 0;
    arg0->state = arg0->state + 1;
}

void func_80105C28();

/* f0C++ (a byte). While the signed f0C >= 0x46 and f0C is odd: func_80105724(arg0, x, 0x1F4, 0x190, 0) for x = 0, -0x64, 0x64.
 * When f0C == 0x5A: func_80105C28(arg0, 0, 0x1F4, 0x258). When f0C == 0x64: f0C = 0x32, state++. Always f24 += 0xA00000 and f20 += 0xA0000. */
void func_80102538(StgRec *arg0) {
    u8 t;

    t = *(u8 *)&arg0->f0C + 1;
    *(u8 *)&arg0->f0C = t;
    if ((s8)t >= 0x46) {
        if (t & 1) {
            func_80105724(PS1_A(arg0), 0, 0x1F4, 0x190, 0);
            func_80105724(PS1_A(arg0), -0x64, 0x1F4, 0x190, 0);
            func_80105724(PS1_A(arg0), 0x64, 0x1F4, 0x190, 0);
        }
    }
    if ((s8)arg0->f0C == 0x5A) {
        func_80105C28((u8 *)arg0, 0, 0x1F4, 0x258);
    }
    if ((s8)arg0->f0C == 0x64) {
        arg0->f0C = 0x32;
        arg0->state = arg0->state + 1;
    }
    arg0->f24 = arg0->f24 + 0xA00000;
    arg0->f20 = arg0->f20 + 0xA0000;
}

/* f0C--; when it reaches 0, state++. Always f24 += 0xA00000. While f0C is odd: func_80105724(arg0, x, 0x1F4, 0x12C, 0) for x = 0, -0x64, 0x64. */
void func_8010262C(StgRec *arg0) {
    arg0->f0C--;
    if (arg0->f0C == 0) {
        arg0->state++;
    }
    arg0->f24 += 0xA00000;
    if (arg0->f0C & 1) {
        func_80105724(PS1_A(arg0), 0, 0x1F4, 0x12C, 0);
        func_80105724(PS1_A(arg0), -0x64, 0x1F4, 0x12C, 0);
        func_80105724(PS1_A(arg0), 0x64, 0x1F4, 0x12C, 0);
    }
}

/* Empty: the body does nothing. */
void func_801026E0(StgRec *arg0) {}

extern u32 D_801074F4[];

/* Calls the handler D_801074F4[state] with the record. Whenever the low two bits of the halfword at scratchpad 0x2 are both set:
 * func_80105724(arg0, 0x190, -0x64, 0, 1) and func_80105724(arg0, -0x190, -0x64, 0xC8, 1). Then copies f46, f4A, f4E to f54, f56, f58 and calls func_80030150(arg0 + 0x1C, arg0 + 0x14). */
void func_801026E8(StgRec *arg0) {
    s32 t0;
    s32 t1;
    s32 t2;

    PS1_FN(StgFn, D_801074F4[arg0->state])(arg0);
    if ((*(u16 *)MEMMAP_PTR(SCRATCHPAD(0x2)) & 3) == 3) {
        func_80105724(PS1_A(arg0), 0x190, -0x64, 0, 1);
        func_80105724(PS1_A(arg0), -0x190, -0x64, 0xC8, 1);
    }
    t0 = arg0->f46;
    t1 = arg0->f4A;
    t2 = arg0->f4E;
    arg0->f54 = t0;
    arg0->f56 = t1;
    arg0->f58 = t2;
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14));
}

s32 rsin(s32);

/* When state == 0: f0C = 0, state++. Otherwise f0C++ (a byte) and f20 = rsin(f0C << 6, the byte taken as signed) * 0x320. Always func_80030150(arg0 + 0x1C, &pos). */
void func_801027A8(StgRec *arg0) {
    u8 temp_v0;

    if (arg0->state == 0) {
        arg0->f0C = 0;
        arg0->state = (u8) (arg0->state + 1);
    } else {
        temp_v0 = arg0->f0C + 1;
        arg0->f0C = temp_v0;
        arg0->f20 = (s32) (rsin((s32) ((u32) temp_v0 << 0x18) >> 0x12) * 0x320);
    }
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *) &arg0->pos); /* PS1-layout: three words from 0x1C */
}

extern u32 D_80107504[];

/* Calls the handler D_80107504[f09] with the record, then func_80032538(arg0) and func_800334C4 with the record's PS1 address. */
void func_80102830(StgRec *arg0) {
    PS1_FN(StgFn, D_80107504[arg0->f09])(arg0);
    func_80032538(arg0);
    func_800334C4((s32)PS1_A(arg0));
}

/* func_80101FD8(h) when f08 == 0, else func_80102830(h). */
void func_80102888(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80101FD8((StgRec *)h);
        return;
    }
    func_80102830((StgRec *)h);
}

void func_80102914(StgRec *arg0);

/* f54 = f56 = f58 = 0, f158 = 0x02000200, the word at 0x15C = 0x42100200, f08++, then func_80102914(arg0). */
void func_801028C8(StgRec *arg0) {
    arg0->f58 = 0; /* matching: the rotation stores in the order z, x, y (coordinate order changes three listing lines) */
    arg0->f54 = 0;
    arg0->f56 = 0;
    arg0->f158 = 0x02000200;
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout: one word store over f15C/f15E; matching: one word store for the brightness (separate f15C = 0x200; f15E = 0x4210 stores change ten listing lines and add 4 bytes) */
    arg0->f08 += 1;
    func_80102914(arg0);
}

void func_8002F9C4(u8 *arg0, u8 *arg1);
void func_800322A8(u8 *arg0, s32 arg1, s32 arg2);

/* When f0C != f0D: func_8002F9C4(arg0, arg0 + 0xC) and func_800322A8(arg0, 0, 0). Always f0D = f0C. */
void func_80102914(StgRec *arg0) {
    if (arg0->f0C != arg0->f0D) {
        func_8002F9C4((u8 *)arg0, (u8 *)arg0 + 0xC);
        func_800322A8((u8 *)arg0, 0, 0);
    }
    arg0->f0D = (s8)(u8)arg0->f0C;
}

/* Hands the record `rec` back to the 0x3C0-byte actor pool at D_8009F108: one call of func_80031824, which marks its slot for deferred release (a pending bit, masked by the in-use word) and clears its first byte; func_80031AA4 frees the slot later. */
void func_80102970(StgRec *rec) {
    func_80031824((u8 *)rec);
}

extern u32 D_80107520[];

/* Calls the handler D_80107520[f08] with the record, then func_80030150(h + 0x1C, h + 0x14), func_80032538(h) and func_800334C4 with the PS1 address. */
void func_80102990(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    PS1_FN(StgFn, D_80107520[arg0->f08])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14));
    func_80032538(arg0);
    func_800334C4((s32)PS1_A(arg0));
}

void func_8002D320(u32 arg0, u32 arg1, s32 arg2);
s32 func_8002D404(u32 arg0, s32 arg1, s32 arg2, u32 arg3);
extern u32 D_801075F0[];
extern volatile u32 D_8010A5F8; /* a stored address (u32 slot); matching: volatile keeps the original reload and scheduling (without it three functions change 12-13 lines each and shrink from 116 to 108 bytes) */
extern u16 D_8010A5FC;

/* Sets D_8010A5F8 = D_801075F0[arg1] and D_8010A5FC = 0, then func_8002D320(f88, 0x110010,
 * func_8002D404(the byte at the address in D_8010A5F8, 0x2A, 0x33, 6)). */
void func_801029F4(StgRec *arg0, s32 arg1) {
    D_8010A5F8 = D_801075F0[arg1];
    D_8010A5FC = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_8010A5F8), 0x2A, 0x33, 6));
}

extern u32 D_80107614[];
extern volatile u32 D_8010A600; /* a stored address (u32 slot); matching: volatile keeps the original reload and scheduling (without it three functions change 12-13 lines each and shrink from 116 to 108 bytes) */
extern u16 D_8010A604;

/* Sets D_8010A600 = D_80107614[arg1] and D_8010A604 = 0, then func_8002D320(f88, 0x130012,
 * func_8002D404(the byte at the address in D_8010A600, 0x2A, 0x33, 6)). */
void func_80102A68(StgRec *arg0, s32 arg1) {
    D_8010A600 = D_80107614[arg1];
    D_8010A604 = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_8010A600), 0x2A, 0x33, 6));
}

#ifdef NON_MATCHING
/* Two sequence players: each steps its cursor entry by one tick and, on the entry's tick count, moves to the next entry and starts its effect. A cursor of 0 reads
 * low RAM (PS1_P_LOW). FUNCTIONAL: 65 lines / 396 B vs the 360 B original with the cursors volatile (47 lines / 336 B without, which shifts three
 * siblings); docs/hard-m7-stageasm19.md. */
typedef struct { u8 id; u8 pad; s16 ticks; } StgSeqEnt; /* PS1-layout, 4 bytes (byte 4 is the next entry's id) */
PS1_LAYOUT(StgSeqEnt, 4);
void func_80102ADC(StgRec *a) {
    s32 n = PS1_P_LOW(StgSeqEnt, D_8010A5F8)->ticks;
    if (n <= 0) {
        D_8010A5FC = 0;
        D_8010A5F8 += n * 4;
    }
    D_8010A5FC++;
    if ((s16)D_8010A5FC == PS1_P_LOW(StgSeqEnt, D_8010A5F8)->ticks) {
        D_8010A5F8 += 4;
        D_8010A5FC = 0;
        func_8002D320(a->f88, 0x110010, func_8002D404(PS1_P_LOW(StgSeqEnt, D_8010A5F8)->id, 0x2A, 0x33, 6));
    }
    n = PS1_P_LOW(StgSeqEnt, D_8010A600)->ticks;
    if (n <= 0) {
        D_8010A604 = 0;
        D_8010A600 += n * 4;
    }
    D_8010A604++;
    if ((s16)D_8010A604 == PS1_P_LOW(StgSeqEnt, D_8010A600)->ticks) {
        D_8010A600 += 4;
        D_8010A604 = 0;
        func_8002D320(a->f88, 0x130012, func_8002D404(PS1_P_LOW(StgSeqEnt, D_8010A600)->id, 0x2A, 0x33, 6));
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_80102ADC);
#endif

typedef struct { u16 f0, f2, f4; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern u32 D_8010A608;
extern s32 D_800C4C64;
void func_801029F4(StgRec *, s32);
extern u32 D_8010A60C;
void func_80102A68(StgRec *arg0, s32 arg1);
void func_80102ADC(StgRec *);
/* Two trigger tables of 6-byte entries (halfwords f0, f2, f4) with cursors D_8010A608 and
 * D_8010A60C: when the entry's first byte is not 0xFF and its f0 equals the halfword at
 * Scene_work +8 and its f2 equals the word at Scene_work +0x1C, calls func_801029F4(a, f4) for
 * the first table or func_80102A68(a, f4) for the second and advances that cursor by 6. Always
 * ends with func_80102ADC(a). */
void func_80102C44(StgRec *a) {
    u8 *w = D_800C4C48;
    StgTrig *t = PS1_P(StgTrig, D_8010A608);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(D_800C4C48 + 8) && t->f2 == D_800C4C64) { /* PS1-layout: byte 0 of f0 */
        func_801029F4(a, t->f4);
        D_8010A608 += 6;
    }
    t = PS1_P(StgTrig, D_8010A60C);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(w + 8) && t->f2 == *(s32 *)(w + 0x1C)) { /* PS1-layout: D_800C4C48's fields */
        func_80102A68(a, t->f4);
        D_8010A60C += 6;
    }
    func_80102ADC(a);
}

extern u8 D_80107644[];
extern u8 D_80107688[];

/* func_8002F9C4(arg0, NULL), func_800322A8(arg0, 0x10, 0), f158 = 0x02000200, the word at 0x15C = 0x42100200, D_8010A608 = D_80107644,
 * D_8010A60C = D_80107688 (both as PS1 addresses), f56 = 0x800, f08++. */
void func_80102D54(StgRec *arg0) {
    func_8002F9C4((u8 *)arg0, NULL);
    func_800322A8((u8 *)arg0, 0x10, 0);
    *(u32 *)((u8 *)arg0 + 0x158) = 0x02000200; /* PS1-layout */
    *(u32 *)((u8 *)arg0 + 0x15C) = 0x42100200; /* PS1-layout */
    D_8010A608 = PS1_A(D_80107644);
    D_8010A60C = PS1_A(D_80107688);
    arg0->f56 = 0x800;
    arg0->f08 = arg0->f08 + 1;
}

/* func_800322A8(arg0, 0x10, 0), f0B = 0, state++. */
void func_80102DDC(StgRec *arg0) {
    func_800322A8((u8 *)arg0, 0x10, 0);
    arg0->f0B = 0;
    arg0->state += 1;
}

/* f20 += 0x23333. When the byte at the address in f98 is 0x1B: f0B++. When f0B == 4: func_800322A8(arg0, 0x11, 0) and state++. */
void func_80102E1C(StgRec *arg0) {
    arg0->f20 = arg0->f20 + 0x23333;
    if (*PS1_P(u8, arg0->f98) == 0x1B) {
        arg0->f0B = (u8) (arg0->f0B + 1);
    }
    if (arg0->f0B == 4) {
        func_800322A8((u8 *) arg0, 0x11, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

/* When the byte at the address in f98 is 7: state++. */
void func_80102EA4(StgRec *arg0) {
    u8 *temp;

    temp = PS1_P(u8, arg0->f98);
    if (*temp == 7) {
        arg0->state++;
    }
}

/* f20 += 0x30000. When the byte at the address in f98 is 0x11: state++. */
void func_80102ED4(StgRec *r) {
    u8 *p;

    r->f20 += 0x30000;
    p = PS1_P(u8, r->f98);
    if (*p == 0x11) {
        r->state = (u8)(r->state + 1);
    }
}

void func_80102F14(StgRec *arg0) {}

extern u32 D_801076FC[];

/* Runs the state handler of a stage record: calls the function that the table D_801076FC holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80102F1C(StgRec *obj) {
    PS1_FN(StgFn, D_801076FC[obj->state])(obj);
}

/* When state is 0: func_800322A8(rec, 0x12, 0) and state += 1. */
void func_80102F58(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x12, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 0x13, 0) and state += 1. */
void func_80102FA4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 0x14, 0) and state += 1. */
void func_80102FF0(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x14, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 0x15, 0) and state += 1. */
void func_8010303C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x15, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 0x16, 0) and state += 1. */
void func_80103088(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 0x17, 0) and state += 1. */
void func_801030D4(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x17, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 0x18, 0) and state += 1. */
void func_80103120(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x18, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 0x19, 0) and state += 1. */
void func_8010316C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x19, 0);
        arg0->state++;
    }
}

/* func_800322A8(arg0, 0x1A, 0), f0C = 0, state++. */
void func_801031B8(StgRec *arg0) {
    func_800322A8((u8 *)arg0, 0x1A, 0);
    arg0->f0C = 0;
    arg0->state += 1;
}

/* f0C++ (a signed byte). When the byte at the address in f98 is 0x10: state++. */
void func_801031F8(StgRec *arg0) {
    arg0->f0C = (s8) (arg0->f0C + 1);
    if (*PS1_P(u8, arg0->f98) == 0x10) {
        arg0->state = (u8) (arg0->state + 1);
    }
}

/* f24 += 0x268000. When the byte at the address in f98 is 0x18: state++. */
void func_80103230(StgRec *arg0) {
    u8 *temp_v1;

    arg0->f24 += 0x268000;
    temp_v1 = PS1_P(u8, arg0->f98);
    if (*temp_v1 == 0x18) {
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103274(StgRec *arg0) {}

extern u32 D_80107710[];

/* Runs the state handler of a stage record: calls the function that the table D_80107710 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_8010327C(StgRec *obj) {
    PS1_FN(StgFn, D_80107710[obj->state])(obj);
}

extern u32 D_80107720[];

/* Calls the handler D_80107720[f09] with the record. When f0D == 0: func_80030150(arg0 + 0x1C, arg0 + 0x14) and func_80032488(arg0). */
void func_801032B8(StgRec *arg0) {
    PS1_FN(StgFn, D_80107720[arg0->f09])(arg0);
    if (arg0->f0D == 0) {
        func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: three words from +0x1C, three halfwords at +0x14 */
        func_80032488(arg0);
    }
}

/* Calls func_80102D54(rec) when f08 is 0, otherwise func_801032B8(rec). */
void func_80103320(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80102D54((StgRec *)h);
        return;
    }
    func_801032B8((StgRec *)h);
}

void func_80102C44(StgRec *a);
void func_80103320(ObjHdr *h);

/* When f03 == 0: func_80103320(h) and func_80102C44(h). */
void func_80103360(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    if (arg0->f03 == 0) {
        func_80103320(h);
        func_80102C44(arg0);
    }
}

extern u32 D_8010781C[];
extern volatile u32 D_8010A610; /* a stored address (u32 slot); matching: volatile keeps the original reload and scheduling (without it three functions change 12-13 lines each and shrink from 116 to 108 bytes) */
extern u16 D_8010A614;

/* Sets D_8010A610 = D_8010781C[arg1] and D_8010A614 = 0, then func_8002D320(f88, 0x110010,
 * func_8002D404(the byte at the address in D_8010A610, 0x33, 0x37, 5)). */
void func_801033A4(StgRec *arg0, s32 arg1) {
    D_8010A610 = D_8010781C[arg1];
    D_8010A614 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_8010A610), 0x33, 0x37, 5));
}

extern u32 D_80107844[];
extern volatile u32 D_8010A618; /* a stored address (u32 slot); matching: volatile keeps the original reload, as for D_8010A610 above */
extern u16 D_8010A61C;

/* Sets D_8010A618 = D_80107844[arg1] and D_8010A61C = 0, then func_8002D320(f88, 0x130012,
 * func_8002D404(the byte at the address in D_8010A618, 0x33, 0x37, 5)). */
void func_80103418(StgRec *arg0, s32 arg1) {
    D_8010A618 = D_80107844[arg1];
    D_8010A61C = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_8010A618), 0x33, 0x37, 5));
}

#ifdef NON_MATCHING
/* The twin of func_80102ADC over cursors D_8010A610 and D_8010A618 (id call 0x33, 0x37, 5). FUNCTIONAL: 69 lines / 396 B vs the 360 B original with the
 * cursors volatile (47 lines / 336 B without, which shifts three siblings); docs/hard-m7-stageasm19.md. */
void func_8010348C(StgRec *a) {
    s32 n = PS1_P_LOW(StgSeqEnt, D_8010A610)->ticks;
    if (n <= 0) {
        D_8010A614 = 0;
        D_8010A610 += n * 4;
    }
    D_8010A614++;
    if ((s16)D_8010A614 == PS1_P_LOW(StgSeqEnt, D_8010A610)->ticks) {
        D_8010A610 += 4;
        D_8010A614 = 0;
        func_8002D320(a->f88, 0x110010, func_8002D404(PS1_P_LOW(StgSeqEnt, D_8010A610)->id, 0x33, 0x37, 5));
    }
    n = PS1_P_LOW(StgSeqEnt, D_8010A618)->ticks;
    if (n <= 0) {
        D_8010A61C = 0;
        D_8010A618 += n * 4;
    }
    D_8010A61C++;
    if ((s16)D_8010A61C == PS1_P_LOW(StgSeqEnt, D_8010A618)->ticks) {
        D_8010A618 += 4;
        D_8010A61C = 0;
        func_8002D320(a->f88, 0x130012, func_8002D404(PS1_P_LOW(StgSeqEnt, D_8010A618)->id, 0x33, 0x37, 5));
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st02/nonmatchings/text", func_8010348C);
#endif

extern u32 D_8010A620;
void func_801033A4(StgRec *, s32);
extern u32 D_8010A624;
void func_80103418(StgRec *arg0, s32 arg1);
void func_8010348C(StgRec *);
/* Same two-table trigger as func_80102C44 with cursors D_8010A620 (calls func_801033A4(a, f4))
 * and D_8010A624 (calls func_80103418(a, f4)); each advances by 6 when its entry matches (first
 * byte not 0xFF, f0 equals the halfword at Scene_work +8, f2 equals the word at Scene_work
 * +0x1C). Always ends with func_8010348C(a). */
void func_801035F4(StgRec *a) {
    u8 *w = D_800C4C48;
    StgTrig *t = PS1_P(StgTrig, D_8010A620);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(D_800C4C48 + 8) && t->f2 == D_800C4C64) { /* PS1-layout: byte 0 of f0 */
        func_801033A4(a, t->f4);
        D_8010A620 += 6;
    }
    t = PS1_P(StgTrig, D_8010A624);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(w + 8) && t->f2 == *(s32 *)(w + 0x1C)) { /* PS1-layout: D_800C4C48's fields */
        func_80103418(a, t->f4);
        D_8010A624 += 6;
    }
    func_8010348C(a);
}

extern StgTrig D_80107868[]; /* the two scene-trigger tables func_801035F4 walks (6-byte entries, 0xFF-terminated) */
extern StgTrig D_801078D0[];
typedef void RegisterFn3(u8 *, u8 *, s32); /* func_8002F9C4 as func_80103704 calls it, with a third argument */

/* Init step of the record (func_80103D18 runs it while the state byte +8 is 0): takes its stage-bank entry (func_8002F9C4, no key), sets the
 * words +0x158 and +0x15C, the bytes +0x143 and +0x147 to -1, rewinds both trigger cursors of func_801035F4 and steps the state. */
void func_80103704(StgRec *h) {
    /* The original passes a third argument (a2 = 0) that func_8002F9C4 ignores. The PS1 build keeps that call for the match (through a
     * three-parameter type); the PC build makes the compatible two-argument call through the shared hook, as func_80103F08 does. */
#ifdef VERSION_PC
    PC_HOOK(stage_entry_register, h);
#else
    PS1_FN(RegisterFn3, PS1_FN_ADDR(func_8002F9C4))((u8 *)h, NULL, 0);
#endif
    *(u32 *)((u8 *)h + 0x158) = 0x02000200; /* PS1-layout: f158 through a byte offset: the field store (h->f158) moves after the cursor stores, 6 differing lines, 132 -> 128 B */
    *(u32 *)((u8 *)h + 0x15C) = 0x42100200; /* PS1-layout: one word store over f15C (0x200) and f15E (0x4210) */
    *(s8 *)((u8 *)h + 0x147) = -1; /* PS1-layout: a byte of pad115 */
    *(s8 *)((u8 *)h + 0x143) = -1; /* PS1-layout: a byte of pad115 */
    D_8010A620 = PS1_A(D_80107868);
    D_8010A624 = PS1_A(D_801078D0);
    h->f08 += 1;
}

/* When state is 0: func_800322A8(rec, 1, 0) and state += 1. */
void func_80103788(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state++;
    }
}

/* func_800322A8(arg0, 7, 0), f0C = 0x5A, state++. */
void func_801037D4(StgRec *arg0) {
    func_800322A8((u8 *)arg0, 7, 0);
    arg0->f0C = 0x5A;
    arg0->state = (u8) (arg0->state + 1);
}

/* f0C-- (a signed byte). When the byte at the address in f98 is 0x1C: state++. */
void func_80103818(StgRec *arg0) {
    arg0->f0C = (s8) (arg0->f0C - 1);
    if (*PS1_P(u8, arg0->f98) == 0x1C) {
        arg0->state = (u8) (arg0->state + 1);
    }
}

/* f0C-- (a byte). When it reaches 0: f08++ in the record whose address the word at f44 holds. */
void func_80103850(StgRec *arg0) {
    u8 temp_v0;
    StgRec *temp_v1;

    temp_v0 = *(u8 *)&arg0->f0C - 1; /* PS1-layout */
    *(u8 *)&arg0->f0C = temp_v0; /* PS1-layout */
    if (((u32)temp_v0 << 0x18) == 0) {
        temp_v1 = PS1_P(StgRec, *(u32 *)&arg0->f44); /* PS1-layout */
        temp_v1->f08 = temp_v1->f08 + 1;
    }
}

/* Empty: the body does nothing. */
void func_8010388C(StgRec *arg0) {}

/* When state is 0: func_800322A8(rec, 7, 0) and state += 1. */
void func_80103894(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->state++;
    }
}

/* When the byte at the address in f98 is 0: func_800322A8(arg0, 2, 0) and state++. */
void func_801038E0(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0) {
        func_800322A8((u8 *)arg0, 2, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

/* When the byte at the address in f98 is 0x22: func_800322A8(arg0, 4, 0) and state++. */
void func_80103934(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x22) {
        func_800322A8((u8 *)arg0, 4, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103988(StgRec *arg0) {}

extern u32 D_80107994[];

/* Runs the state handler of a stage record: calls the function that the table D_80107994 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80103990(StgRec *obj) {
    PS1_FN(StgFn, D_80107994[obj->state])(obj);
}

/* When the byte at the address in f98 is 0: func_800322A8(arg0, 3, 0) and state++. */
void func_801039CC(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0) {
        func_800322A8((u8 *)arg0, 3, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

/* When the byte at the address in f98 is 0: func_800322A8(arg0, 1, 0) and state++. */
void func_80103A20(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0) {
        func_800322A8((u8 *)arg0, 1, 0);
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103A74(StgRec *arg0) {}

extern u32 D_801079A0[];

/* Runs the state handler of a stage record: calls the function that the table D_801079A0 holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80103A7C(StgRec *obj) {
    PS1_FN(StgFn, D_801079A0[obj->state])(obj);
}

/* When state is 0: func_800322A8(rec, 5, 0) and state += 1. */
void func_80103AB8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 5, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 6, 0) and state += 1. */
void func_80103B04(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 6, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 7, 0) and state += 1. */
void func_80103B50(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 7, 0);
        arg0->state++;
    }
}

/* When state is 0: func_800322A8(rec, 8, 0) and state += 1. */
void func_80103B9C(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 8, 0);
        arg0->state++;
    }
}

/* func_800322A8(h, 9, 0), then the byte at offset 0xA (state) is incremented. */
void func_80103BE8(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_800322A8(arg0, 9, 0);
    arg0[0xA] = (u8) (arg0[0xA] + 1);
}

/* When the byte at the address in f98 is 0x12: state++. */
void func_80103C28(StgRec *arg0) {
    u8 *temp;

    temp = PS1_P(u8, arg0->f98);
    if (*temp == 0x12) {
        arg0->state++;
    }
}

/* f24 += 0x2C0000. When the byte at the address in f98 is 0x17: state++. */
void func_80103C58(StgRec *arg0) {
    u8 *temp_a0;

    arg0->f24 += 0x2C0000;
    temp_a0 = PS1_P(u8, arg0->f98);
    if (*temp_a0 == 0x17) {
        arg0->state = (u8) (arg0->state + 1);
    }
}

void func_80103C98(StgRec *arg0) {}

extern u32 D_801079AC[];

/* Runs the state handler of a stage record: calls the function that the table D_801079AC holds at the record's state byte state (offset 0x0A), with the record as its argument. */
void func_80103CA0(StgRec *obj) {
    PS1_FN(StgFn, D_801079AC[obj->state])(obj);
}

extern u32 D_801079BC[];

/* Runs the state handler of a stage record: calls the function that the table D_801079BC holds at the record's byte f09 (offset 0x09), with the record as its argument. */
void func_80103CDC(StgRec *obj) {
    PS1_FN(StgFn, D_801079BC[obj->f09])(obj);
}

void func_80032488(void *rec);
void func_801035F4(StgRec *a);
void func_80103704(StgRec *h);
void func_80103D8C(StgRec *);

/* When f08 == 0: func_80103704(h). Then func_80103CDC(h). When f0C == 0: func_80030150(h + 0x1C, h + 0x14) and func_80032488(h).
 * Finally func_801035F4(h) and func_80103D8C(h). */
void func_80103D18(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_80103704((StgRec *)h);
    }
    func_80103CDC((StgRec *)h);
    if (((StgRec *)h)->f0C == 0) {
        func_80030150((s32 *)((u8 *)h + 0x1C), (s16 *)((u8 *)h + 0x14)); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
        func_80032488((u8 *)(StgRec *)h);
    }
    func_801035F4((StgRec *)h);
    func_80103D8C((StgRec *)h);
}
