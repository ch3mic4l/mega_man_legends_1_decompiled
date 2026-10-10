/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "stgturn.h"
#include "stgmove.h"
#include "scene.h"
#include "gte.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgspawn.h"
#include "stagedata.h"
#include "ovl/stganim.h"
#include "ovl/titlectl.h"
#include "playerpos.h"
#include "stgscroll.h"
#include "actoranim.h"
#include "stgqueue.h"
#include "sndseq.h"
#include "actorhelpers.h"

extern u32 D_8011D21C[], D_8011CA48[], D_8011CA10[], D_8011CA20[], D_8011CA28[], D_8011CA58[], D_8011CA70[], D_8011CA8C[], D_8011CAA0[], D_8011CAB8[], D_8011CAC0[], D_8011CF48[], D_8011C48C[];
extern u32 D_800C4C88[]; /* the main EXE's table of stage-object record addresses */

void func_80113EA4(StgRec *);
void func_80113E10(StgRec *);
void func_80112BDC(StgRec *);

extern u16 D_8011CDA8[];
extern u32 D_8011CDC0[], D_8011CDC4[];
extern u8 D_8011CDCC[], D_8011CDCD[], D_8011CDCE[], D_8011CDCF[];
extern u32 D_8011CA08[], D_8011CD60[], D_8011CD68[], D_8011CD94[], D_8011CD9C[], D_8011C2E0[], D_8011C2A8[], D_8011C4DC[], D_8011C47C[];
extern volatile u32 D_80122468; /* a stored address (u32 slot) */
extern u16 D_8012246C;
extern volatile u32 D_80122460; /* stored address (u32 slot) */
extern u16 D_80122464;
typedef struct { u8 id; u8 pad1; s16 ticks; } StgSeq; /* PS1-layout, 4 bytes */
PS1_LAYOUT(StgSeq, 4);
extern u32 D_8011A4D0[], D_8011A5B0[], D_8011A5D4[], D_8011A604[], D_8011A644[], D_8011A6CC[];
typedef struct {
    u16 flag;
    u8 val;
    u8 pad3;
} Ent4;
extern Ent4 D_8011ADF8[]; /* the flag 0xFFFF ends the list */
void func_8002D320(u32, u32, s32);
s32 func_8002D404(u32, s32, s32, u32);
void func_8002C8CC(u8 *, s32, s32, s32);
void func_8002F9C4(u8 *, u8 *);

extern u32 D_8011CF28[], D_8011CF2C; /* the animation script addresses */
extern u8 D_8011CA94[], D_8011CA95[]; /* byte pairs: the u/v base of the six rounds of func_8011381C */
u8 *func_8002D22C(u32, u32);
extern u32 D_8011D10C[]; /* the second animation script table (func_8011983C) */
void func_800319F4(u8 *arg0);
s32 func_80119B34(StgAnim *);
void func_80119940(StgAnim *);
extern u16 D_8011D178[], D_8011D17A[], D_8011D17C[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */
extern u8 D_800AD168[]; /* main's image-word table */
void func_80119580(StgAnim *);
void func_800176DC(void *, void *, s32);
extern u16 D_8011CF38[], D_8011CF3A[]; /* a table of {u16 palette slot, u16 fade flag}, 4 bytes per script */
s32 func_8011974C(StgAnim *);
typedef struct { u16 f0, f2, f4; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern u16 D_800C4C50;
extern s32 D_800C4C64;
void func_8010C5D0(StgRec *, s32);
void func_8010C6B8(StgRec *);
extern s32 D_8011CD74[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *func_800316BC(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pad1; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern s8 D_80122428, D_8012242C, D_80122430, D_80122434, D_80122438;
extern u32 D_8011C338[], D_8011C3A4[];
extern u32 D_80122470, D_80122474; /* stored addresses (u32 slots) */
void func_8010C820(StgRec *);

void func_80118960(StgRec *);
void func_80118814(StgRec *);

void func_80118518(StgRec *);
void func_80118264(StgRec *);

void func_801181E4(StgRec *);

void func_80117B88(StgRec *);

void func_80116B7C(StgRec *);
void func_80116BB8(StgRec *);

void func_80116A9C(StgRec *);

void func_800322A8(u8 *, s32, s32);

void func_80031988(u8 *arg0);

void func_80031A4C(u8 *arg0);

void func_800318D8(u8 *arg0);

void func_8003187C(u8 *arg0);

void func_80031824(u8 *arg0);

/* The title controller's draw set-up (func_8010038C): main's data and the stage chunk's tables. */
extern s8 D_800C1B61[], D_800C356D[], Game_stage[];
extern u8 D_800B51B0[];
extern u32 D_8009888C;
extern u32 D_8011A6F0[], D_8011AB3C[], D_8011AC40[], D_8011AC54[], D_8011ADE4[], D_8011AD1C[], D_8011A0FC[];
/* The table at D_80164004 (outside this overlay's own data, loaded with the stage chunk): 8-byte entries of x, y, w, h and a
 * word; the original addresses each field as a symbol of its own. */
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
void func_8001DA8C(u32);
void func_80022FD4(u32 *);
void func_8002EA50(u8 *, s32);
void func_800371A0(u8 *, u8 *);
void func_8005DC10(s32);

/* The display buffer D_80098934 points at (PS1-layout, partial): its ordering table head at 0x74. */
typedef struct {
    u8 pad0[0x74];
    u32 ot;
} StgDB;
PS1_LAYOUT(StgDB, 0x78);
extern u32 D_80098934[];

extern u32 D_800BC7F0;
extern u32 D_8011AF4C[], D_8011AE0C[], D_8011B2E8[];
extern u8 D_8011B377[];
void func_8001E6C0(s32, s32, s32);

extern s16 D_80098A72;
extern s8 D_800C356F[], D_800C356C[], D_800C356E[], D_800C3570[];
extern s16 D_800C3560[], D_800C3562[], D_800C3564[], D_800C356A[];
extern u8 D_800C3571[];
s32 func_80042238(u8 *);
void func_80042314(u8 *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
s32 func_8001D878(void);
void func_80017C30(u32);
void func_8001EC0C(void);
void func_8001F070(void);
s32 func_8001DE84(void);
void func_8001DCD0(u32);

void func_80100324(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_8011A4D0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_8011A5B0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_8011A5D4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_8011A604);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_8011A644);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_8011A6CC);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * title-rung RAM compare (M7) is pending. */
/* Set up the draw parameters for the entry D_800C1B61 selects (the same as the title overlay's func_80100098: a rectangle in
 * scratchpad 0x40..0x47, its table word at 0x48, 0x8015C000 at 0x4C, the table word at 0x50), then draw, and set the player
 * record's mode bits and its 0x44E byte by the entry (0, 4: stop with sound 0x604 / 0x605, 1: bits 0..1 set, 2, 3: only the
 * flag byte); the follow-up draw calls end it. */
void func_8010038C(void) {
    s32 i;
    s32 o;
    s32 x, y, w, h;
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    func_80022FD4(PS1_P(void, D_8011A6F0[D_800C1B61[0]]));
    i = D_800C1B61[0];
    o = i * 8;
    w = D_80164006[o];
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x44)) = w;
    h = D_80164007[o];
    *(u16 *)MEMMAP_PTR(SCRATCHPAD(0x46)) = h;
    x = D_80164004[o];
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x40)) = x;
    y = D_80164005[o];
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x42)) = w + x;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x41)) = y;
    *(u8 *)MEMMAP_PTR(SCRATCHPAD(0x43)) = h + y;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = *(u32 *)&D_80164008[o];
    switch (i) {
    case 0:
        D_8009888C = 1u << 31; /* bit 31 (not an address) */
        *(u32 *)(pl + 8) = 0;
        pl[0] &= 0xFC;
        func_8001DA8C(0x604);
        break;
    case 1:
        pl[0x44E] = 1;
        pl[0] |= 3;
        break;
    case 2:
    case 3:
        pl[0x44E] = 1;
        break;
    case 4:
        *(u32 *)(pl + 8) = 0;
        pl[0] &= 0xFC;
        func_8001DA8C(0x605);
        break;
    default:
        break;
    }
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_8011AC40[D_800C1B61[0]];
    func_8002EA50(PS1_P(void, D_8011AB3C[D_800C1B61[0]]), D_800C356D[0]);
    i = D_800C1B61[0];
    func_800371A0((u8 *)&D_8011AD1C[D_8011ADE4[i] * 2], (u8 *)&D_8011AC54[i * 10]);
    func_8005DC10(D_8011A0FC[D_800C1B61[0]]);
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010038C);
#endif

void func_80100598(void) {
    Ent4 *p = D_8011ADF8;
    while (p->flag != 0xFFFF) {
        if (func_8001DA58(p->flag) != 0) {
            func_8001DDE4(p->val);
            return;
        }
        p++;
    }
}

/* A semi-transparent full-screen tile (320 x 240 at 0,0, colour r, g, b) and a draw-mode packet (texture page t), both taken from
 * the primitive buffer (the pointer in scratchpad 0x70, 0x28 bytes for each) and put at the head of the display buffer's ordering table. */
void func_80100614(u8 r, u8 g, u8 b, u16 t) {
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
    SetDrawMode(dm, 0, 0, (t << 5) | 0xF, NULL);
    *prim_ptr += 0x28;
    ot = &PS1_P(StgDB, D_80098934[0])->ot;
    addPrim(ot, tile);
    addPrim(ot, dm);
}

void func_80100738(TitleCtl *c) {
    if (c->f10 == 0) {
        D_80122428 = 1;
        D_80122434 = 0x40;
        D_80122430 = 0x40;
        D_8012242C = 0x40;
        PS1_P(StgRec, c->obj)->f15E = 0x4210;
        D_80122438 = 2;
        PS1_P(StgRec, c->obj2)->f40 = 0x808080;
    }
    if (c->f10 == 0x1A9) {
        PS1_P(StgRec, c->obj)->f09 = 6;
        PS1_P(StgRec, c->obj)->state = 0;
    }
    if (c->f10 == 0x1D1) {
        PS1_P(StgRec, c->obj2)->f09 = 2;
        PS1_P(StgRec, c->obj2)->state = 0;
    }
}

void func_801007F0(TitleCtl *c) {
    if (c->f10 == 0) {
        D_80122428 = 0;
        ((StgMove *)PS1_P(StgRec, c->obj))->fix.x = 0;
        PS1_P(StgRec, c->obj)->f56 = 0x800;
        PS1_P(StgRec, c->obj)->f09 = 1;
        PS1_P(StgRec, c->obj)->state = 0;
        PS1_P(StgRec, c->obj2)->f09 = 0;
        PS1_P(StgRec, c->obj2)->state = 0;
        PS1_P(StgRec, c->obj2)->f38.x = 0;
        PS1_P(StgRec, c->obj2)->f40 = 0x808080;
    }
}

void func_8010086C(TitleCtl *c) {
    if (c->f10 == 0x1E) {
        PS1_P(StgRec, c->obj)->f09 = 2;
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

void func_8010089C(TitleCtl *c) {
}

void func_801008A4(TitleCtl *c) {
    if (c->f10 == 0) {
        PS1_P(StgRec, c->obj)->f09 = 0;
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

void func_801008D4(TitleCtl *c) {
    StgRec *o = PS1_P(StgRec, c->obj);

    if (c->f10 == 0) {
        o->f09 = 2;
        ((StgMove *)o)->fix.y = 0xFEF00000;
        o->state = 0;
        ((StgMove *)o)->fix.x = 0;
        ((StgMove *)o)->fix.z = 0xD590000;
    }
    if (c->f10 == 0x14) {
        o->state = 0;
        o->f09 = 0;
    }
}

void func_80100920(TitleCtl *c) {
    StgFx *fx;

    if (c->f10 == 0x1E) {
        PS1_P(StgRec, c->obj)->f09 = 3;
        PS1_P(StgRec, c->obj)->state = 0;
    }
    if (c->f10 == 0x60) {
        fx = (StgFx *)func_80031618();
        fx->kind = 1;
        fx->f2 = 2;
        fx->f0C = 2;
        fx->f1C = 0x10;
        fx->f1E = -0x194;
        fx->f3 = 1;
        fx->f0D = 0;
        fx->f0E = 0;
        fx->f20 = 0xDF0;
    }
}

extern s8 D_800A2D0B;

void func_801009B0(TitleCtl *c) {
    StgRec *o = PS1_P(StgRec, c->obj);

    if (c->f10 == 0) {
        o->f09 = 4;
        o->state = 0;
    }
    if (c->f10 == 0x78) {
        D_800A2D0B = 1;
    }
    if (c->f10 == 0xD2) {
        o->f09 = 5;
        o->state = 0;
    }
    if (c->f10 == 0x136) {
        o->f09 = 7;
        o->state = 0;
    }
    if (c->f10 == 0x172) {
        PS1_P(StgRec, c->f2C)->f09 = 1;
    }
}

void func_80100A3C(TitleCtl *c) {
    StgRec *o = PS1_P(StgRec, c->obj);

    if (c->f10 == 0x32) {
        o->f09 = 8;
        o->state = 0;
        ((StgMove *)o)->fix.y += 0x500000;
    }
}

void func_80100A70(TitleCtl *c) {
    StgRec *o = PS1_P(StgRec, c->f2C);

    if (c->f10 == 0x3C) {
        o->f09 = 2;
        o->state = 0;
    }
}

void func_80100A94(TitleCtl *c) {
    StgPoolSlot *p;

    if (c->f10 == 0) {
        p = (StgPoolSlot *)func_800316BC();
        p->kind = 1;
        p->f2 = 3;
        p->f4 = 0;
        p->f3 = 2;
        p->f5 = 0;
        p = (StgPoolSlot *)func_800316BC();
        p->kind = 1;
        p->f2 = 3;
        p->f4 = 0;
        p->f3 = 3;
        p->f5 = 0;
        p = (StgPoolSlot *)func_800316BC();
        p->kind = 1;
        p->f2 = 4;
        p->f4 = 0;
        p->f3 = 0;
        p->f5 = 0;
    }
    if (c->f10 == 0x1A) {
        PS1_P(StgRec, c->f44)->f09 = 1;
        PS1_P(StgRec, c->f44)->state = 0;
    }
    if (c->f10 == 0x21) {
        PS1_P(StgRec, c->f48)->f09 = 1;
        PS1_P(StgRec, c->f48)->state = 0;
    }
    if (c->f10 == 0x28) {
        PS1_P(StgRec, c->f40)->f09 = 1;
        PS1_P(StgRec, c->f40)->state = 0;
    }
    if (c->f10 == 0x31) {
        PS1_P(StgRec, c->obj)->f09 = 9;
        PS1_P(StgRec, c->obj)->state = 0;
        D_80122424 = 1;
    }
}

void func_80100BE8(TitleCtl *c) {
    if (c->f10 == 0) {
        PS1_P(StgRec, c->f2C)->f00 &= 0xFD;
        PS1_P(StgRec, c->obj)->f09 = 0xA;
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

void func_80100C30(TitleCtl *c) {
    if (c->f10 == 0) {
        StgRec *o = PS1_P(StgRec, c->obj);
        o->f09 = 0xB;
        o->state = 0;
        ((StgMove *)o)->fix.x = 0;
        ((StgMove *)o)->fix.y = 0;
        o->f56 = 0;
    }
    if (c->f10 == 1) {
        PS1_P(StgRec, c->f34)->f09 = 1;
        PS1_P(StgRec, c->f34)->state = 0;
    }
    if (c->f10 == 0xD) {
        PS1_P(StgRec, c->f38)->f09 = 1;
        PS1_P(StgRec, c->f38)->state = 0;
    }
    if (c->f10 == 0x19) {
        PS1_P(StgRec, c->f3C)->f09 = 1;
        PS1_P(StgRec, c->f3C)->state = 0;
    }
    if (c->f10 == 0x44) {
        PS1_P(StgRec, c->obj2)->f09 = 3;
        PS1_P(StgRec, c->obj2)->state = 0;
    }
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80100D04);

/* Title controller: at its counter 0 the sprite object takes f09 = 0xC, state 0 and its z moves by 0xC80000. */
void func_80100D34(TitleCtl *c) {
    StgRec *o;
    if (c->f10 == 0) {
        o = PS1_P(StgRec, c->obj);
        o->f09 = 0xC;
        o->state = 0;
        ((StgMove *)o)->fix.z += 0xC80000;
    }
}

/* Title controller: at its counter 6 D_80122424 is cleared; below 0x1F it spawns two kind-1 effects (sub-kind 0x83) scattered around the sprite object's position. */
void func_80100D6C(TitleCtl *c) {
    StgRec *o;
    StgFx *e;
    if (c->f10 == 6) {
        D_80122424 = 0;
    }
    if (c->f10 < 0x1F) {
        o = PS1_P(StgRec, c->obj);
        e = (StgFx *)func_80031618();
        if (e != NULL) {
            e->kind = 1;
            e->f2 = 0x83;
            e->f3 = 0;
            e->f1C = (u16)o->pos.x + (rand() & 0x3F) - 0x1F;
            e->f1E = (u16)o->pos.y + (rand() & 0x1F) - 0xF;
            e->f20 = (u16)o->pos.z + (rand() & 0x3F) - 0x1F;
        }
        e = (StgFx *)func_80031618();
        if (e != NULL) {
            e->kind = 1;
            e->f2 = 0x83;
            e->f3 = 0;
            e->f1C = (u16)o->pos.x + (rand() & 0x3F) - 0x1F;
            e->f1E = (u16)o->pos.y + (rand() & 0x1F) - 0xF;
            e->f20 = (u16)o->pos.z + (rand() & 0x3F) - 0x1F;
        }
    }
}

void func_80100E9C(TitleCtl *c) {
    if (c->f10 == 0) {
        PS1_P(StgRec, c->obj)->f09 = 0;
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

void func_80100ECC(TitleCtl *c) {
    if (c->f10 == 0) {
        PS1_P(StgRec, c->obj)->f09 = 0xB;
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

/* Title controller state 5: sets up the 16 records of D_8011AE0C (each 0x14 bytes, a stored address per record from the table
 * at D_8011B377 for all but the first, colour 0x808080), colours the controller's three objects, makes the effect record the
 * controller keeps at 0x64 and points the callback record at D_8011B2E8. */
void func_80100EFC(TitleCtl *c) {
    s32 i;
    StgRec *r;
    StgFx *fx;
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_8011AF4C);
    for (i = 0; i < 0x10; i++) {
        r = (StgRec *)func_8001EAE8((u8 *)&D_8011AE0C[i * 5]);
        if (i != 0) {
            func_8002F9C4((u8 *)r, &D_8011B377[i]);
            r->f40 = 0x808080;
        }
    }
    PS1_P(StgRec, c->f28)->f40 = 0x808080;
    PS1_P(StgRec, c->f60)->f40 = 0x2808080;
    PS1_P(StgRec, c->obj2)->f40 = 0;
    fx = (StgFx *)func_80031618();
    fx->kind = 1;
    fx->f2 = 2;
    fx->f0C = 2;
    fx->f1E = -0x194;
    fx->f3 = 0;
    fx->f0D = 0;
    fx->f0E = 0;
    fx->f1C = 0;
    fx->f20 = 0xE00;
    c->f64 = PS1_A(fx);
    D_80122428 = 0;
    c->cb = PS1_A(D_8011B2E8);
}

void func_8010102C(TitleCtl *c) {
    if (D_80122424 == 1) {
        if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 2) {
            D_800BC744[0] += 0x20000;
        } else {
            D_800BC744[0] += 0xFFFE0000;
        }
    }
    if (c->f08 != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, c->cb)[1])(c);
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * stage-rung RAM compare (M7) is pending. */
/* The title controller's state machine, states 0..7 (the stage-0 title: the same shape as the title overlay's func_8010049C).
 * State 7 hands the game over: it sets the work bytes of main's D_800C3560 block, starts sound 0x604 and queues a CD request. In
 * states 6 and 7 the full-screen tile func_80100614 is drawn while D_80122428 is set. */
void func_801010C4(TitleCtl *c) {
    u8 *pl = D_800B51B0; /* Player_work (PS1-layout) */
    switch (c->state) {
    case 0:
        if (D_80098A72 == 0) {
            c->state++;
        }
        return;
    case 1:
        if (func_80042238(pl) != 0) {
            pl[0] &= 0xFC;
            c->state++;
        }
        return;
    case 2:
        func_8001B33C();
        Cd_enqueue_4_id(0x20000003);
        c->state++;
        return;
    case 3:
        if (func_8001D878() != 0) {
            c->f0C = 0x37;
            c->state++;
        }
        return;
    case 4:
        if (--c->f0C == 0) {
            c->state++;
            func_80017C30(2);
        }
        return;
    case 5:
        func_80100EFC(c);
        c->state++;
        return;
    case 6:
        func_8010102C(c);
        func_8001EC0C();
        func_8001F070();
        if (D_80098A72 == 0) {
            if ((c->f09 == 0x13 && c->f10 == 0x2C) || func_8001DE84() != 0) {
                func_80017C30(10);
                c->state++;
            }
        }
        break;
    case 7:
        func_8010102C(c);
        func_8001EC0C();
        func_8001F070();
        if (D_80098A72 == 0) {
            D_800C356F[0] = 1;
            D_800C3560[0] = 0xB06;
            D_800C3562[0] = -1;
            D_800C3564[0] = -0x12E1;
            D_800C356C[0] = 2;
            D_800C356E[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            D_800C3571[0] = 0xFF;
            D_800C3570[0] = 2;
            func_8001DCD0(0x604);
            pl[0] |= 1;
            func_80042314(pl);
            c->f00 = 0;
            Cd_enqueue_2(0, 1, 0);
        }
        break;
    default:
        return;
    }
    if (D_80122428 != 0) {
        func_80100614(D_8012242C, D_80122430, D_80122434, D_80122438);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801010C4);
#endif

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101364);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010141C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010148C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801014BC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801014EC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101528);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101598);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801015C8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101618);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101620);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101660);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101668);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101670);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101678);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101680);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801016B0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801016EC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101764);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010178C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101794);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801017E8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010180C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010183C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101844);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101880);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101888);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010190C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010194C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101B6C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101B9C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101D80);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101D88);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101DAC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101DDC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101DE4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101EF0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101F44);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101F74);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80101F7C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80102018);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80102058);

s32 func_800341BC(u8 *, s32, s32, s32, s32, u8 *, s32, s32, s32);
typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
extern u32 D_8011BE9C[];

/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80104864 with the state handler row D_8011BE9C): remembers
 * the animation (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x32A, runs the handler, restarts the animation (func_800322A8) if it changed it or else steps it (func_80032488), runs func_8002C8CC with 0x30 and
 * 0x200 with record flag bit 2 and, with record flag bit 1 and group flag 4, copies the 8 bytes at +0x180 to +0x334 and starts the effect func_800341BC
 * on them. Clears the word +0x33C. */
void func_8010226C(StgRec *arg0) {
    u8 *s;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(u16 *)((u8 *)arg0 + 0x32A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011BE9C[arg0->f08])(arg0);
    s = (u8 *)arg0 + 0x328; /* PS1-layout */
    if (arg0->fAD != *(u8 *)&arg0->fAC) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (*(u16 *)s & 4)) {
        *(P8 *)(s + 0xC) = *(P8 *)((u8 *)arg0 + 0x180); /* PS1-layout */
        func_800341BC(s + 0xC, 0x50, 0, 0x8000, ((u8 *)arg0)[1], s + 0x14, *(u16 *)(s + 8) | 0x4880000, 0x800000, 0);
    }
    *(u32 *)(s + 0x14) = 0;
}

extern u32 D_80098844;
extern u8 D_8011BED4[];
s32 func_80048E6C(u8 *);
void func_80036478(u8 *, u8, u32);

/* Sets an actor slot up (PS1-layout; the twin of func_8010648C with the group at +0x328 and its record at +0x32C..+0x378): flag bit 1, size words 0x200, the
 * group's flags 0 (flag bit 5 of +3) or 0xE, the record index +0x32E = 1 with bit 4 of +0xC, func_80036478 on +0x34C with the descriptor byte +0xF of the table
 * D_80098844 (by the byte +2, then the record index), the halfwords +0x35C.. cleared and +0x362 = 4, +0x3A = +0x1A, the halfwords +0x6E, +0xB0, +0xB2 =
 * descriptor byte +8 * 16 * ((+0xF & 0x7F) + 1), the state handler row D_8011BED4. With flag bit 6 of +3: state row 1, 8, y += 0x20 and animation 0xC; else on the
 * ground (func_80048E6C into y), animation 0. */
void func_80102410(StgRec *arg0) {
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
    arg0->f78 = PS1_A(D_8011BED4);
    *(u16 *)((u8 *)arg0 + 0x6E) = v;
    *(u16 *)((u8 *)arg0 + 0xB0) = v;
    *(u16 *)((u8 *)arg0 + 0xB2) = v;
    if (arg0->f03 & 0x40) {
        arg0->f08 = 1;
        arg0->f09 = 8;
        *(u16 *)&arg0->state = 0; /* PS1-layout: the halfword over state and f0B */
        ((StgMove *)arg0)->pos.y += 0x20;
        ((StgMove *)arg0)->fix.y = ((StgMove *)arg0)->pos.y << 16;
        func_800322A8((u8 *)arg0, 0xC, 0);
    } else {
        y = func_80048E6C((u8 *)arg0);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = y << 16;
        arg0->f08 = 1;
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0, 0);
    }
    arg0->f15E = 0x4210;
}

extern u32 D_8011BEA8[];
s32 func_8003648C(void *, u8 *);
void func_80047228(void *, void *, s32);
void func_80103FAC(StgRec *);
s32 func_801041B0(StgRec *);

/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80104BE4 with the state handler row D_8011BEA8): group flag 4
 * of +0x10 follows func_8003648C on the group's +0x24 unless record flag bit 5 of +3; group flag bit 1 runs func_801041B0; the handler runs; group flag bit 0 (state
 * done) picks the next state (1: from +0xE; 6: 5 below +0x6E < 0x33, else 9 with group flag 0x10, else func_80103FAC; any other: 9 or func_80103FAC), clears +0xA, flag
 * bit 6 of +3 and the group flag. Counts the group halfwords +0x34, +0x36, +0xA down; with group flag 0x40 counts +0x38 down and on underflow starts an effect record
 * (kind 5, 0x80, 0x41, the position) and the sound 0xA1 at +0x180. */
void func_80102600(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328; /* PS1-layout */
    StgFx *fx;

    if (!(arg0->f03 & 0x20) && func_8003648C((u8 *)arg0 + 0x34C, (u8 *)arg0) != 0) {
        *(u16 *)((u8 *)arg0 + 0x328) |= 0x10;
    } else {
        *(u16 *)s &= 0xFFEF;
    }
    if (*(u16 *)s & 2) {
        func_801041B0(arg0);
    }
    PS1_FN(StgFn, D_8011BEA8[arg0->f09])(arg0);
    if (*(u16 *)s & 1) {
        switch (arg0->f09) {
        case 1:
            arg0->f09 = arg0->f0E;
            break;
        case 6:
            if (*(s16 *)((u8 *)arg0 + 0x6E) < 0x33) {
                arg0->f09 = 5;
            } else if (*(u16 *)s & 0x10) {
                arg0->f09 = 9;
            } else {
                func_80103FAC(arg0);
            }
            break;
        default:
            if (*(u16 *)s & 0x10) {
                arg0->f09 = 9;
            } else {
                func_80103FAC(arg0);
            }
            break;
        }
        *(u16 *)&arg0->state = 0;
        arg0->f03 &= 0xBF;
        *(u16 *)s &= 0xFFFE;
    }
    if (*(s16 *)(s + 0x34) != 0) {
        *(s16 *)(s + 0x34) -= 1;
    }
    if (*(s16 *)(s + 0x36) != 0) {
        *(s16 *)(s + 0x36) -= 1;
    }
    if (*(s16 *)(s + 0xA) != 0) {
        *(s16 *)(s + 0xA) -= 1;
    }
    if (*(u16 *)s & 0x40) {
        *(u16 *)(s + 0x38) -= 1;
        if (*(s16 *)(s + 0x38) < 0) {
            fx = (StgFx *)func_80031618();
            *(u32 *)(s + 0x40) = PS1_A(fx);
            if (fx != 0) {
                fx->kind = 5;
                PS1_P(StgFx, *(u32 *)(s + 0x40))->f2 = 0x80;
                PS1_P(StgFx, *(u32 *)(s + 0x40))->f3 = 0x41;
                PS1_P(StgFx, *(u32 *)(s + 0x40))->f38 = arg0->pos;
            }
            func_80031824((u8 *)arg0);
            func_80047228(arg0, (u8 *)arg0 + 0x180, *(s16 *)(s + 6));
            func_8001A050(0xA1, (StgPos *)((u8 *)arg0 + 0x180));
        }
    }
}

void func_80102864(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80102884);


/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout): phase 0 sets +0xAC = 1, takes +0x66 = |func_80031BEC's turn toward the player (limit 0x800)| / 8,
 * the group's +0x4 = 8 and +0x8 = 0 and falls into phase 1, which counts +0x4 down (below 0: flag 1) and turns +0x56 by the turn (limit +0x66), kept in the group's +0x44. */
void func_801029B4(StgRec *arg0) {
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

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80102AE0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80102C9C);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/st00_func_80102FC0.c (pc_functest). The asm switches over the state byte by the
 * table jtbl_8010008C of the overlay's head data, which a C switch cannot reuse (cc1 emits its own .rodata table), so it cannot byte-match, docs/hard.md. */
void func_80104078(StgRec *);
s32 func_8004B414(u8 *);

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the group's +0x4 is a counter): phase 0 plays sound 0xB1, sets +0xAC = 0x15, the counter to 0xD
 * and +0x8 to 0, falls into phase 1: the counter counts down; while it stays >= 0 the record is moved by func_8002FEA4 (-0x70) and the height is taken; below 0 the state is 2
 * and the counter 0 (group +0x6 nonzero) or 0x10, and phase 2 counts it down, at or below 0 state 3, +0xAC + 1, counter 0xB and func_80104078. Phase 3 counts down: while
 * >= 0 the move is by -counter * 32 and the height is taken; below 0 state 4 and counter 6. Phase 4 counts down: while >= 0 the move is by 0xE0 and the height is taken; below 0
 * the group flag 1 is set and +0x34 = the byte +0xC of the descriptor (D_80098844 by the byte +2, then the halfword +6 of the group). The height block (func_8004B414, func_80048E6C
 * into +0x16 and +0x20 = height << 16; a height more than 0x20 from +0x2E restores the motion block from its second copy) follows each move. */
void func_80102FC0(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s32 turn;
    s32 h;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0x15;
        *(s16 *)(s + 4) = 0xD;
        *(s16 *)(s + 8) = 0;
        func_8001A050(0xB1, &arg0->pos);
    case 1:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) >= 0) {
            turn = -0x70;
            goto move;
        }
        arg0->state = 2;
        *(s16 *)(s + 4) = *(s16 *)(s + 6) != 0 ? 0 : 0x10;
    case 2:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) > 0) {
            break;
        }
        arg0->state = 3;
        arg0->fAC = arg0->fAC + 1;
        *(s16 *)(s + 4) = 0xB;
        func_80104078(arg0);
        break;
    case 3:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) >= 0) {
            turn = -(s32)(s16)*(u16 *)(s + 4) * 32;
            goto move;
        }
        arg0->state = 4;
        *(s16 *)(s + 4) = 6;
    case 4:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) >= 0) {
            turn = 0xE0;
            goto move;
        }
        h = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xC];
        *(u16 *)s |= 1;
        *(s16 *)(s + 0x34) = h;
        break;
    }
    return;
move:
    func_8002FEA4((u8 *)arg0, turn, 0, 0);
    func_8004B414((u8 *)arg0);
    h = func_80048E6C((u8 *)arg0);
    arg0->pos.y = h;
    ((StgMove *)arg0)->fix.y = h << 16;
    if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
        ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
        ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80102FC0);
#endif

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010324C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80103554);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80103654);

extern u8 D_8011BEEC[];
extern u8 D_8011BEF8[];
extern s16 D_800B51C4[];
s32 func_8004B414(u8 *);

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the byte +0xA is the phase, 0 and 1 fall into 2). Phase 0 sets the animation 0xC and, with
 * record flag bit 6 of +3, the step table D_8011BEF8 (group +0x3C holds its PS1 address, +0x2 = 7, +0x4 its first byte, +0x8 the descriptor byte +0xB; +0x44 = 8)
 * or else D_8011BEEC (+0x44 = 0x10); group flag 4 clears when +0x6E is not positive. Phase 1 goes to 2 when the counter +0x4 is negative. Phase 2 counts +0x4 down,
 * sets +0x46 and moves the record (func_8002FEA4) by the table byte +0xB+1 less the counter; func_8004B414's result goes to +0x48: 0x1000 plays sound 0xDE and
 * steps +0xB by 2: below 0xA back to phase 1 with the next table byte as the counter, else flag 1 (when +0x6E is not positive) or phase 3 (animation 0x11, counter 0x12).
 * Phase 3 counts +0x4 down (flags 9 when it goes negative), else turns +0x56 by func_80031BEC's angle toward the player. */
void func_8010388C(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s32 v;
    s32 r;
    s32 t;
    u8 *tab;
    u8 b;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0xC;
        *(s16 *)(s + 8) = 0;
        *(u16 *)s &= 0xFFF7;
        if (arg0->f03 & 0x40) {
            arg0->f44 = 8;
            tab = D_8011BEF8;
            *(u32 *)(s + 0x3C) = PS1_A(tab);
            b = *tab;
            *(s16 *)(s + 2) = 7;
            *(u16 *)(s + 4) = b;
            *(s16 *)(s + 8) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xB];
        } else {
            arg0->f44 = 0x10;
            *(u32 *)(s + 0x3C) = PS1_A(D_8011BEEC);
            *(u16 *)(s + 4) = D_8011BEEC[0];
        }
        if (*(s16 *)((u8 *)arg0 + 0x6E) <= 0) {
            *(u16 *)s &= 0xFFFB;
        }
    case 1:
        if (*(s16 *)(s + 4) < 0) {
            arg0->state = 2;
        }
    case 2:
        t = *(u16 *)(s + 4) - 1;
        *(s16 *)(s + 4) = t;
        v = PS1_P(u8, *(u32 *)(s + 0x3C))[arg0->f0B + 1] - t;
        arg0->f46 = v * 8;
        func_8002FEA4((u8 *)arg0, arg0->f44 * 16, arg0->f46 * 16, 0);
        r = func_8004B414((u8 *)arg0);
        *(s32 *)(s + 0x48) = r;
        if (r == 0) {
            return;
        }
        if (r & 0xF00) {
            arg0->f44 = 0;
        }
        if (*(s32 *)(s + 0x48) & 0x1000) {
            func_8001A050(0xDE, &arg0->pos);
            arg0->f0B += 2;
            if (arg0->f0B < 0xA) {
                arg0->state = 1;
                arg0->fAC += 1;
                if (arg0->f03 & 0x40) {
                    arg0->f44 = 8;
                } else {
                    arg0->f44 = 0x10;
                }
                *(s16 *)(s + 4) = PS1_P(u8, *(u32 *)(s + 0x3C))[arg0->f0B];
                *(u16 *)s |= 8;
            } else if (*(s16 *)((u8 *)arg0 + 0x6E) <= 0) {
                *(u16 *)s |= 1;
            } else {
                arg0->state = 3;
                arg0->fAC = 0x11;
                *(s16 *)(s + 4) = 0x12;
            }
        }
        break;
    case 3:
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) < 0) {
            *(u16 *)s |= 9;
            return;
        }
        *(s16 *)(s + 0x44) = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x80);
        arg0->f56 = (arg0->f56 + *(s16 *)(s + 0x44)) & 0xFFF;
        break;
    }
}

extern s16 D_800B5206[];
s32 func_80031198(SVECTOR *, SVECTOR *);

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as func_8010388C's): +0x36E = the heading from the player (D_800B51C4) to the record less the player's yaw. Phase 0 sets
 * +0xAC = 1, the group's +0x4 = 0x5A and +0x8 = 0 and falls into phase 1. Phase 1 leaves with +0x9 = 3 (and +0xA, +0xB = 0) when +0x80 is above 0x480000 and group flag 0x10
 * is set; else it turns +0x56 by func_80031BEC's angle (limit 0x20, kept in the group's +0x44), moves the record (func_8002FEA4), takes func_8004B414's result into +0x48
 * (sound 0xB0 when +0xA6 is 1) and the height +0x16 from func_80048E6C. A height more than 0x20 from +0x2E restores the motion block from its second copy, and it or a +0x48
 * with bits 0xF00 sends the record to +0x9 = 1, +0xA = 0, +0xE = 4. Otherwise group flag 1 is cleared (with +0x36 = 0 and +0x80 <= 0x11FFF, +0x9 = 0xA) or, unless
 * flag 0x10 is set, set; with +0x34 = 0, +0x80 <= 0x11FFFF, a turn |+0x44| < 0x10 and (+0x46 + 0x400) & 0xFFF < 0x800 the record goes to +0x9 = 4. */
void func_80103B58(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;
    s32 h;
    u16 f;

    *(s16 *)((u8 *)arg0 + 0x36E) = func_80031198((SVECTOR *)D_800B51C4, (SVECTOR *)&arg0->pos) - *(u16 *)D_800B5206;
    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 1;
        *(s16 *)((u8 *)arg0 + 0x32C) = 0x5A;
        *(s16 *)((u8 *)arg0 + 0x330) = 0;
    case 1:
        if (*(u32 *)((u8 *)arg0 + 0x80) > 0x480000 && (*(u16 *)s & 0x10)) {
            arg0->f09 = 3;
            *(u16 *)&arg0->state = 0;
            return;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x34, 0, 0);
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)arg0);
        if (arg0->fA6 == 1) {
            func_8001A050(0xB0, &arg0->pos);
        }
        h = func_80048E6C((u8 *)arg0);
        arg0->pos.y = h;
        ((StgMove *)arg0)->fix.y = h << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
            goto restart;
        }
        if (*(s32 *)(s + 0x48) & 0xF00) {
restart:
            arg0->f09 = 1;
            *(u16 *)&arg0->state = 0;
            arg0->f0E = 4;
            return;
        }
        if (*(s16 *)(s + 0x36) == 0 && *(u32 *)((u8 *)arg0 + 0x80) <= 0x11FFF) {
            arg0->f09 = 0xA;
            *(u16 *)&arg0->state = 0;
            *(u16 *)s = *(u16 *)s & 0xFFFE;
            return;
        }
        if (*(s16 *)(s + 0x34) == 0 && *(u32 *)((u8 *)arg0 + 0x80) <= 0x11FFFF) {
            s16 t = *(s16 *)(s + 0x44);

            if (t >= 0 ? t < 0x10 : -t < 0x10) {
                if (((*(s16 *)(s + 0x46) + 0x400) & 0xFFF) < 0x800) {
                    arg0->f09 = 4;
                    *(u16 *)&arg0->state = 0;
                    return;
                }
            }
        }
        f = *(u16 *)s;
        if (!(f & 0x10)) {
            *(u16 *)s = f | 1;
        }
        break;
    }
}

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80103B58's tail): phase 0 sets +0xAC = 4, the group's +0x4 = 0x2D and +0x8 =
 * the descriptor byte +0xA of D_80098844 (by the byte +2, then the group's halfword +6) and falls into phase 1, which plays sound 0xB5 when +0xA6 is 1, counts the group's
 * +0x4 down (at or below 0: +0x36 = 0x2D and flag 1), turns +0x56 by func_80031BEC's angle (limit 0x20, kept in +0x44), moves the record, takes func_8004B414's result into
 * +0x48 and the height +0x16 from func_80048E6C; a height more than 0x20 from +0x2E restores the motion block from its second copy. */
void func_80103DFC(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    s16 step;
    s32 h;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 4;
        *(s16 *)((u8 *)arg0 + 0x32C) = 0x2D;
        *(s16 *)((u8 *)arg0 + 0x330) = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)((u8 *)arg0 + 0x32E) * 16 + 0xA];
    case 1:
        if (arg0->fA6 == 1) {
            func_8001A050(0xB5, &arg0->pos);
        }
        *(u16 *)(s + 4) -= 1;
        if ((s16)*(u16 *)(s + 4) <= 0) {
            *(s16 *)(s + 0x36) = 0x2D;
            *(u16 *)s |= 1;
        }
        step = func_80031BEC((SVECTOR *)&arg0->pos, (SVECTOR *)D_800B51C4, arg0->f56, 0x20);
        *(s16 *)(s + 0x44) = step;
        arg0->f56 = (arg0->f56 + step) & 0xFFF;
        func_8002FEA4((u8 *)arg0, 0x34, 0, 0);
        *(s32 *)(s + 0x48) = func_8004B414((u8 *)arg0);
        h = func_80048E6C((u8 *)arg0);
        arg0->pos.y = h;
        ((StgMove *)arg0)->fix.y = h << 16;
        if (arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0 ? arg0->pos.y - ((StgMove *)arg0)->pos2.y >= 0x21 : ((StgMove *)arg0)->pos2.y - arg0->pos.y >= 0x21) {
            ((StgMove *)arg0)->pos = ((StgMove *)arg0)->pos2;
            ((StgMove *)arg0)->fix = ((StgMove *)arg0)->fix2;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80103FAC);

u8 *func_80031518(void);

/* Starts the effect of an actor slot (PS1-layout): an actor of func_80031518 (its PS1 address goes to +0x374; none: nothing more) is marked live (byte +0 = 1) and, by the group
 * halfword +6 (+0x32E): 0: byte +2 = 6, +3 = 0, the height word +0x20 = the record's less 0x3C0000, +0x9C = 0x20, +0xA0 = 0x10 and sound 0xB2; else byte +2 = 9, +3 = 3 and the height
 * less 0x500000. The effect gets the record's words +0x1C and +0x24 and the yaw +0x56 (at +0x64), func_80030150 on its +0x1C / +0x14 and func_8002FFC4 (yaw, 0x6E0). */
void func_80104078(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    u8 *o = func_80031518();

    *(u32 *)((u8 *)arg0 + 0x374) = PS1_A(o);
    if (o != 0) {
        PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[0] = 1;
        if (*(s16 *)((u8 *)arg0 + 0x32E) == 0) {
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[2] = 6;
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 0;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = *(s32 *)((u8 *)arg0 + 0x20) + 0xFFC40000;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x9C) = 0x20;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0xA0) = 0x10;
            func_8001A050(0xB2, &arg0->pos);
        } else {
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[2] = 9;
            PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374))[3] = 3;
            *(s32 *)(PS1_P(u8, *(u32 *)((u8 *)arg0 + 0x374)) + 0x20) = *(s32 *)((u8 *)arg0 + 0x20) + 0xFFB00000;
        }
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C) = *(s32 *)((u8 *)arg0 + 0x1C);
        *(s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x24) = *(s32 *)((u8 *)arg0 + 0x24);
        *(u16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64) = arg0->f56;
        func_80030150((s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C), (s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x14)); /* PS1-layout */
        func_8002FFC4((s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x14), (s32 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x1C), /* PS1-layout */
                      *(s16 *)(PS1_P(u8, *(u32 *)(s + 0x4C)) + 0x64), 0x6E0, 0, 0);
    }
}

extern StgPos D_8011BF08;
s32 func_80031198(SVECTOR *, SVECTOR *);

/* The animation step of an actor slot whose group sits at +0x328 (PS1-layout; called by func_80102600 when group flag bit 1 is set; always returns 1): the group
 * word +0x14 gives the tick (low 24 bits) and the mode bits (0x38000000; none: sound 0xA3). The tick is taken off +0x6E (the old value goes to +0xB2); at or below
 * 0 the group flag 2 is cleared and 0x48 set and the tick becomes the step length of the descriptor (D_80098844 by the byte +2, the halfword group +6, byte +9).
 * With group flag 8 the step counter +0xA runs up by the tick: below the length (and bit 0x20000000 clear) the sound is 0xA0 (the first descriptor sets the
 * animation 6), else, unless the animation is 5, sound 0xA2 and the turn: func_80031198 gives the angle to the target (the position, or D_8011BF08 when group
 * flag +0x22 bit 0 is clear) into +0x44, the animation becomes 7 or 8 by which side the angle lies and +0x56 the angle (or its opposite), +0xA and +0x332 clear.
 * Without group flag 8 the counter is only tested for the sound (0xA0, or 0xA2 unless the animation is 5). Then +0x15E = 0x7FFF and record flag bit 6 of +3 clears. */
s32 func_801041B0(StgRec *arg0) {
    u8 *s = (u8 *)arg0 + 0x328;
    u32 w = *(u32 *)(s + 0x14);
    s32 a = w & 0xFFFFFF;
    u16 sum;
    s16 id;

    if (a != 0) {
        if (w & 0x38000000) {
            *(u16 *)((u8 *)arg0 + 0xB2) = *(u16 *)((u8 *)arg0 + 0x6E);
            *(u16 *)((u8 *)arg0 + 0x6E) -= a;
            if ((s16)*(u16 *)((u8 *)arg0 + 0x6E) <= 0) {
                *(u16 *)s = (*(u16 *)s & 0xFFFD) | 0x48;
                a = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 9];
            }
            if (*(u16 *)s & 8) {
                sum = *(u16 *)(s + 0xA) + a;
                *(u16 *)(s + 0xA) = sum;
                if (!(*(u32 *)(s + 0x14) & 0x20000000)
                    && (s16)sum < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 9]) {
                    if (*(s16 *)(s + 6) == 0) {
                        if (arg0->f09 != 6) {
                            *(u16 *)&arg0->state = 0;
                        }
                        arg0->f09 = 6;
                    }
                    goto call_a0;
                }
                if (arg0->f09 == 5) {
                    goto call_a0;
                }
                func_8001A050(0xA2, &arg0->pos);
                if (*(u16 *)(s + 0x22) & 1) {
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&arg0->pos, (SVECTOR *)(s + 0x1C));
                    if ((((arg0->f56 - *(s16 *)(s + 0x44)) + 0x400) & 0xFFF) < 0x800) {
                        arg0->f09 = 7;
                        arg0->f56 = *(u16 *)(s + 0x44);
                    } else {
                        arg0->f09 = 8;
                        arg0->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF;
                    }
                } else {
                    *(s16 *)(s + 0x44) = func_80031198((SVECTOR *)&D_8011BF08, (SVECTOR *)(s + 0x1C));
                    if ((((*(s16 *)(s + 0x44) - arg0->f56) + 0x400) & 0xFFF) < 0x800) {
                        arg0->f09 = 8;
                        arg0->f56 = *(u16 *)(s + 0x44);
                    } else {
                        arg0->f09 = 7;
                        arg0->f56 = (*(u16 *)(s + 0x44) + 0x800) & 0xFFF;
                    }
                }
                *(u16 *)&arg0->state = 0;
                *(u16 *)(s + 0xA) = 0;
            } else {
                if ((*(u32 *)(s + 0x14) & 0x20000000)
                    || (id = 0xA0, !(*(s16 *)(s + 0xA) < PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[*(s16 *)(s + 6) * 16 + 9]))) {
                    id = 0xA2;
                    if (arg0->f09 == 5) {
call_a0:
                        id = 0xA0;
                    }
                }
                func_8001A050(id, &arg0->pos);
            }
            arg0->f15E = 0x7FFF;
            arg0->f03 &= 0xBF;
        } else {
            func_8001A050(0xA3, &arg0->pos);
        }
    }
    return 1;
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80104474);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801044B4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80104524);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010452C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80104544);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801045EC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80104730);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80104764);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010478C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80104808);

extern u32 D_8011BF2C[];

/* The same wrapper as func_801062EC for the actor slots whose record has no matrix (state handler row D_8011BF2C): after the handler, func_8002C8CC
 * runs only with flag bit 2 of the record, and the effect func_800341BC (0x30, no last argument) only with record flag bit 1 and group flag 4. */
void func_80104864(StgRec *arg0) {
    StgSub *s;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(u16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011BF2C[arg0->f08])(arg0);
    s = &arg0->sub;
    if (arg0->fAD != *(u8 *)&arg0->fAC) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if (arg0->f00 & 2) {
        func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    }
    if ((arg0->f00 & 1) && (s->flags & 4)) {
        *(P8 *)((u8 *)s + 0xC) = *(P8 *)((u8 *)arg0 + 0x180); /* PS1-layout */
        func_800341BC((u8 *)s + 0xC, 0x30, 0, 0x8000, ((u8 *)arg0)[1], (u8 *)s + 0x14, *(u16 *)((u8 *)s + 8) | 0x4880000, 0x800000, 0);
    }
    *(u32 *)((u8 *)s + 0x14) = 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/st00_func_80104A08.c (pc_functest). A match attempt (a permuter run of
 * 20 minutes after the by-hand variants) stays 4 differing lines short, docs/hard.md. */
extern u8 D_8011BF50[];
s32 func_80048E6C(u8 *);
extern u32 D_80098844;
void func_80036478(u8 *, u8, u32);

/* Sets an actor slot up (PS1-layout: as func_8010648C, the descriptor table D_80098844 by the byte +2 gives the byte +8 for the halfwords
 * +0x6E, +0xB0, +0xB2 and the byte +0xF for func_80036478 on +0x36C; the halfword +0x1A moves to +0x37C and +0x37E = 4), then by the byte +3: 0, and 1 with
 * its scene flag (the halfword +0x37C) set or any other value, put the record on the ground (func_80048E6C into y, state 1, animation 0, and for the
 * flagged cases state byte 1); a flag-clear 1 hides the record (state 4, byte +0xA = 0xFF, flag bit 1 off, group flags +0x40 set and 2, 4 off). The
 * table word D_80098844 is read where the asm reads it (the first time after the stores of +0x348, +0x34C and +0x350, before those of +0x35C and
 * +0x360; again after the stores of +0x1A, +0x37C and +0x37E), the descriptor bytes after the stores before them. */
void func_80104A08(StgRec *arg0) {
    u8 *r = (u8 *)arg0;
    u32 tab;
    u16 w;
    s32 v;
    s32 y;

    *(u16 *)(r + 0x54) = 0;
    *(u16 *)(r + 0x58) = 0;
    *(u32 *)(r + 0x64) = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    arg0->sub.flags = 0xE;
    *(u32 *)(r + 0x34C) = 0;
    *(u32 *)(r + 0x350) = 0;
    PS1_ORDER();
    tab = D_80098844;
    *(u32 *)(r + 0x35C) = 0;
    *(u32 *)(r + 0x360) = 0;
    func_80036478(r + 0x36C, PS1_P(u8, PS1_P(u32, tab)[arg0->f02])[0xF], -0x60);
    w = *(u16 *)(r + 0x1A);
    *(u16 *)(r + 0x37E) = 4;
    *(u16 *)(r + 0x1A) = 0;
    *(u16 *)(r + 0x37C) = w;
    PS1_ORDER();
    tab = D_80098844;
    v = PS1_P(u8, PS1_P(u32, tab)[arg0->f02])[8];
    arg0->f78 = PS1_A(D_8011BF50);
    arg0->f10 = 0;
    *(u16 *)(r + 0x6E) = v;
    *(u16 *)(r + 0xB0) = v;
    *(u16 *)(r + 0xB2) = v;
    switch (arg0->f03) {
    case 0:
        y = func_80048E6C(r);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = y << 16;
        arg0->f08 = 1;
        arg0->f09 = 0;
        *(u16 *)&arg0->state = 0; /* PS1-layout: the halfword over state and f0B */
        func_800322A8((u8 *)arg0, 0, 0);
        break;
    case 1:
        if (func_8001DA58(*(u16 *)(r + 0x37C)) == 0) {
            arg0->f08 = 1;
            arg0->f09 = 4;
            arg0->state = 0xFF;
            arg0->f0B = 0;
            arg0->f00 &= 0xFD;
            func_800322A8((u8 *)arg0, 0, 0);
            arg0->sub.flags = (arg0->sub.flags | 0x40) & 0xFFF9;
            break;
        }
        /* fall through */
    default:
        y = func_80048E6C(r);
        ((StgMove *)arg0)->pos.y = y;
        ((StgMove *)arg0)->fix.y = y << 16;
        arg0->f08 = 1;
        arg0->f09 = 1;
        *(u16 *)&arg0->state = 0;
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->f66 = 0;
        break;
    }
    arg0->f15E = 0x4210;
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80104A08);
#endif

extern u32 D_8011BF38[];
s32 func_8003648C(void *, u8 *);
void func_80047148(void *, void *);
void func_80105D10(StgRec *);
void func_80105DEC(StgRec *);

void func_80104BE4(StgRec *arg0) {
    StgSub *s = &arg0->sub;
    StgFx *fx;

    if (s->flags & 0x20) {
        if (func_8003648C((u8 *)arg0 + 0x36C, (u8 *)arg0) != 0) {
            s->flags |= 0x10;
        } else {
            s->flags &= 0xFFEF;
        }
    }
    if (s->flags & 2) {
        func_80105DEC(arg0);
    }
    PS1_FN(StgFn, D_8011BF38[arg0->f09])(arg0);
    if (s->flags & 1) {
        switch (arg0->f09) {
        case 4:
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
            func_80105D10(arg0);
            break;
        }
        *(u16 *)&arg0->state = 0; /* PS1-layout */
        s->flags &= 0xFFFE;
    }
    if (*(s16 *)((u8 *)s + 0xA) != 0) {
        *(s16 *)((u8 *)s + 0xA) -= 1; /* PS1-layout */
    }
    if (s->flags & 0x80) {
        *(u16 *)((u8 *)s + 0x36) -= 1; /* PS1-layout */
        if (*(s16 *)((u8 *)s + 0x36) < 0) {
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 5;
                fx->f2 = 0x80;
                fx->f3 = 0x41;
                fx->f38 = arg0->pos;
            }
            func_80031824((u8 *)arg0);
            func_80047148(arg0, (u8 *)arg0 + 0x180);
            func_8001A050(0xA1, (StgPos *)((u8 *)arg0 + 0x180));
        }
    }
}

void func_80104DC8(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80104DE8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80104E64);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801050E8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801053B8);

s32 func_8004B414(u8 *);

void func_80105740(StgRec *arg0) {
    StgSub *s = &arg0->sub;
    s32 v;

    switch (arg0->state) {
    case 0xFF:
        if (func_8001DA58(*(u16 *)((u8 *)arg0 + 0x37C)) == 0) { /* PS1-layout */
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
            arg0->f46 = (-(*(u16 *)((u8 *)s + 2) & 0x30) + 1) << 4;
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

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80105974);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80105D10);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80105DEC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010602C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010606C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80106218);

extern u32 D_8011C000[];

/* An actor slot's per-frame wrapper (PS1-layout: the matrix at +0x208, the group at +0x348 and its record at +0x37C): remembers the animation
 * (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x34A, runs the state handler D_8011C000[byte +8], then restarts the animation (func_800322A8) if the handler changed it or else steps it
 * (func_80032488), scales the matrix when the group's flag 0x20 is set, runs func_8002C8CC with 0x30 and 0x200 and, with flag 8, copies the
 * 8 bytes at +0x180 to +0x354 and starts the effect func_800341BC on them. Clears the word +0x35C. */
void func_801062EC(StgRec *arg0) {
    StgSub *s;

    arg0->fAD = arg0->fAC;
    ((StgMove *)arg0)->pos2 = ((StgMove *)arg0)->pos;
    ((StgMove *)arg0)->fix2 = ((StgMove *)arg0)->fix;
    ((StgMove *)arg0)->rot2 = ((StgMove *)arg0)->rot;
    arg0->f15E = 0x4210;
    *(u16 *)((u8 *)arg0 + 0x34A) = rand(); /* PS1-layout */
    PS1_FN(StgFn, D_8011C000[arg0->f08])(arg0);
    s = &arg0->sub;
    if (arg0->fAD != *(u8 *)&arg0->fAC) {
        func_800322A8((u8 *)arg0, *(u8 *)&arg0->fAC, 0);
    } else {
        func_80032488(arg0);
    }
    if (s->flags & 0x20) {
        ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x208), (VECTOR *)((u8 *)s + 0x34)); /* PS1-layout */
    }
    func_8002C8CC((u8 *)arg0, 0x30, 0x200, 0);
    if (s->flags & 8) {
        *(P8 *)((u8 *)s + 0xC) = *(P8 *)((u8 *)arg0 + 0x180); /* PS1-layout */
        func_800341BC((u8 *)s + 0xC, 0x50, 0, 0x8000, ((u8 *)arg0)[1], (u8 *)s + 0x14, *(u16 *)((u8 *)s + 8) | 0x4880000, 0x800000, 0x80);
    }
    *(u32 *)((u8 *)s + 0x14) = 0;
}

extern u32 D_80098844;
extern u8 D_8011C014[];
void func_80036478(u8 *, u8, u32);

/* Sets an actor slot up (PS1-layout: the halfwords +0x54, +0x58, the word +0x64, the group at +0x348 and its record at +0x34C..+0x384, the table
 * D_80098844 of object descriptors by the byte +2 whose byte +8 goes into the halfwords +0x6E, +0xB0 and +0xB2): flag bit 1, size words 0x200, the group's
 * flags 0x2C, func_80036478 on +0x36C, the state handler row D_8011C014, state 1 and animation 0, colour 0x4210 and the byte +0xFF = -1. */
void func_8010648C(StgRec *arg0) {
    u8 *r = (u8 *)arg0;
    s32 v;

    *(u16 *)(r + 0x54) = 0;
    *(u16 *)(r + 0x58) = 0;
    *(u32 *)(r + 0x64) = 0;
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    arg0->f158 = 0x02000200;
    *(u32 *)&arg0->f15C = 0x200; /* PS1-layout: a word over f15C and f15E, f15E is set below */
    *(u32 *)(r + 0x37C) = 0x1000;
    *(u32 *)(r + 0x380) = 0x1000;
    *(u32 *)(r + 0x384) = 0;
    arg0->sub.flags = 0x2C;
    *(u32 *)(r + 0x34C) = 0;
    *(u32 *)(r + 0x350) = 0;
    *(u32 *)(r + 0x35C) = 0;
    *(u32 *)(r + 0x360) = 0;
    func_80036478(r + 0x36C, 0, -0x60);
    v = PS1_P(u8, PS1_P(u32, D_80098844)[arg0->f02])[8];
    arg0->f78 = PS1_A(D_8011C014);
    arg0->f10 = 0;
    arg0->f08 = 1;
    arg0->f09 = 0;
    *(u16 *)&arg0->state = 0; /* PS1-layout: the halfword over state and f0B */
    *(u16 *)(r + 0x6E) = v;
    *(u16 *)(r + 0xB0) = v;
    *(u16 *)(r + 0xB2) = v;
    func_800322A8((u8 *)arg0, 0, 0);
    arg0->f15E = 0x4210;
    *(s8 *)(r + 0xFF) = -1;
}

extern u32 D_8011C00C[];
s32 func_8003648C(void *, u8 *);
void func_80106800(StgRec *);

void func_80106584(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    if ((s->flags & 0x40) && func_8003648C((u8 *)arg0 + 0x36C, (u8 *)arg0) != 0) {
        s->flags |= 0x10;
    } else {
        s->flags &= 0xFFEF;
    }
    if (s->flags & 2) {
        func_80106800(arg0);
    }
    PS1_FN(StgFn, D_8011C00C[arg0->f09])(arg0);
    if (*(s16 *)((u8 *)s + 0xA) != 0) {
        *(s16 *)((u8 *)s + 0xA) -= 1; /* PS1-layout */
    }
    if (s->flags & 1) {
        switch (arg0->f09) {
        case 0:
            arg0->f09 = 1;
            *(u16 *)&arg0->state = 0; /* PS1-layout */
            break;
        case 1:
            arg0->f02 = 3;
            arg0->f03 = 0x40;
            *(u32 *)&arg0->f08 = 0; /* PS1-layout */
            *(u16 *)&arg0->state = 0;
            break;
        default:
            *(u16 *)&arg0->state = 0;
            break;
        }
        s->flags &= 0xFFFE;
    }
}

void func_801066B8(u8 *arg0) {
    func_80031824(arg0);
}

void func_801066D8(StgRec *arg0) {
    StgSub *s = &arg0->sub;

    switch (arg0->state) {
    case 0:
        arg0->state = 1;
        arg0->fAC = 0;
        arg0->f350 = 0;
        /* fall through */
    case 1:
        if (*(u32 *)((u8 *)arg0 + 0x80) <= 0x4E200) { /* PS1-layout */
            s->flags |= 1;
        }
        break;
    }
}

/* A two-phase action of a stage record (PS1-layout), phase byte +0xA: phase 0 starts it (phase 1, +0xAC and +0xFF cleared, a counter of 8 at +0x34C, +0x350 cleared) and
 * falls into phase 1, which counts +0x34C down: while it stays non-negative func_8002FEA4(rec, 0x40, 0, 0) and +0x384 += 0x100; once it goes negative
 * func_8002FEA4(rec, 0x200, 0, 0), +0x384 += 0x800 and bit 0 of the halfword +0x348 is set. */
void func_8010673C(u8 *rec) {
    u8 *sub = rec + 0x348;

    switch (rec[0xA]) {
    case 0:
        rec[0xA] = 1;
        rec[0xAC] = 0;
        rec[0xFF] = 0;
        *(s16 *)(rec + 0x34C) = 8;
        *(s16 *)(rec + 0x350) = 0;
        /* fall through */
    case 1:
        *(s16 *)(sub + 4) -= 1;
        if (*(s16 *)(sub + 4) < 0) {
            func_8002FEA4(rec, 0x200, 0, 0);
            *(u32 *)(sub + 0x3C) += 0x800;
            *(u16 *)sub |= 1;
        } else {
            func_8002FEA4(rec, 0x40, 0, 0);
            *(u32 *)(sub + 0x3C) += 0x100;
        }
        break;
    }
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80106800);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801068A8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80106974);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80106B10);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80106F48);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80107060);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801071C0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80107230);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010730C);

void func_80107384(u8 *arg0) {
    func_80031824(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801073A4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801073F0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80107488);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801074F0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801075D0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801076E8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801078B8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80107B48);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80107D04);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80107F00);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80107F40);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80107FAC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80108220);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801084D4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801087D0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80108C18);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80108D48);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80108F80);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80109038);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80109180);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80109638);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801098F0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80109BD8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80109F6C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010A2D4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010A448);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010A68C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010A844);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010A9C8);

void func_8010ACE8(u8 *arg0) {
    func_8003187C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010AD08);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010AE00);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010AFF8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010B1C0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010B4B0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010B6C8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010B8CC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010B9DC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010BBF4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010BDF0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010BED4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010C070);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010C294);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010C35C);

void func_8010C5D0(StgRec *arg0, s32 arg1) {
    D_80122460 = D_8011C2A8[arg1];
    D_80122464 = 0;
    func_8002D320(arg0->f88, 0x110010, func_8002D404(*PS1_P(u8, D_80122460), 0x2A, 0x33, 6));
}

void func_8010C644(StgRec *arg0, s32 arg1) {
    D_80122468 = D_8011C2E0[arg1];
    D_8012246C = 0;
    func_8002D320(arg0->f88, 0x130012, func_8002D404(*PS1_P(u8, D_80122468), 0x2A, 0x33, 6));
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * stage-rung RAM compare (M7) is pending. Matching stopped at 39 differing lines (the counter's address is kept in a register in the
 * original, the cursor reads are scheduled later; permuter best 1940). */
/* Steps the two sprite-id sequences (entries {u8 id; u8 pad; s16 ticks}, 4 bytes): the cursor D_80122460 / D_80122468 stays
 * on an entry for `ticks` calls (counter D_80122464 / D_8012246C), then moves to the next one and sets that entry's sprite id;
 * an entry with ticks <= 0 jumps back by -ticks entries and restarts its count. */
/* A cursor is 0 until the first trigger of its list sets it (func_8010C5D0, func_8010C644), and the original reads through it all the same,
 * every pass: address 0 is the bottom of RAM (the BIOS area; Redux's holds 0 at +2, so `ticks` is 0 and the step does nothing but
 * count). The PC maps 0 to NULL (ps1_to_host), so a cursor of 0 reads the start of RAM instead. */
static StgSeq *seq_at(u32 cursor) {
    return PS1_P(StgSeq, cursor != 0 ? cursor : PS1_KSEG0_BASE);
}

void func_8010C6B8(StgRec *a) {
    StgSeq *p;
    s16 d;
    u16 n;
    d = seq_at(D_80122460)->ticks;
    if (d <= 0) {
        D_80122464 = 0;
        D_80122460 += d * 4;
    }
    n = D_80122464 + 1;
    D_80122464 = n;
    p = seq_at(D_80122460);
    if ((s16)n == p->ticks) {
        D_80122460 = PS1_A(p) + 4;
        D_80122464 = 0;
        func_8002D320(a->f88, 0x110010, func_8002D404(p[1].id, 0x2A, 0x33, 6));
    }
    d = seq_at(D_80122468)->ticks;
    if (d <= 0) {
        D_8012246C = 0;
        D_80122468 += d * 4;
    }
    n = D_8012246C + 1;
    D_8012246C = n;
    p = seq_at(D_80122468);
    if ((s16)n == p->ticks) {
        D_80122468 = PS1_A(p) + 4;
        D_8012246C = 0;
        func_8002D320(a->f88, 0x130012, func_8002D404(p[1].id, 0x2A, 0x33, 6));
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010C6B8);
#endif

/* The two cursors D_80122470 / D_80122474 walk a list of 6-byte triggers {u16 a, b, c}, terminated by a first byte of 0xFF: a
 * trigger fires when its a and b equal the scene record's pair (D_800C4C50/D_800C4C64 for the first list, the record
 * D_800C4C48's +8 and +0x1C for the second), runs its handler with c and the cursor moves on. */
void func_8010C820(StgRec *a) {
    u8 *w = D_800C4C48;
    StgTrig *t = PS1_P(StgTrig, D_80122470);
    if (*(u8 *)t != 0xFF && t->f0 == D_800C4C50 && t->f2 == D_800C4C64) { /* PS1-layout: byte 0 of f0 */
        func_8010C5D0(a, t->f4);
        D_80122470 += 6;
    }
    t = PS1_P(StgTrig, D_80122474);
    if (*(u8 *)t != 0xFF && t->f0 == *(u16 *)(w + 8) && t->f2 == *(s32 *)(w + 0x1C)) { /* PS1-layout: D_800C4C48's fields */
        func_8010C644(a, t->f4);
        D_80122474 += 6;
    }
    func_8010C6B8(a);
}

void func_8010C930(StgRec *arg0) {
    arg0->f00 |= 2;
    func_8002F9C4((u8 *)arg0, 0);
    /* PS1-layout: three halfwords at 0x158..0x15C */
    ((u16 *)&arg0->f158)[2] = 0x200;
    ((u16 *)&arg0->f158)[1] = 0x200;
    ((u16 *)&arg0->f158)[0] = 0x200;
    arg0->fAC = 0;
    arg0->f78 = 0;
    arg0->f56 = 0x8A5;
    func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
    D_80122470 = PS1_A(D_8011C338);
    D_80122474 = PS1_A(D_8011C3A4);
    arg0->f08++;
}

void func_8010C9C8(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->fAC = 0;
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
    }
}

void func_8010CA18(StgRec *arg0) {
    arg0->fAC = 0x10;
    arg0->f0E = 0;
    func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
    arg0->state++;
}

extern u32 D_800C4C78; /* the address of a stage-object record (PS1_P), 0x10 below D_800C4C88 */

void func_8010CA64(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x32) {
        PS1_P(StgRec, D_800C4C78)->f09 = 1;
        PS1_P(StgRec, D_800C4C78)->state = 0;
    }
    if (*PS1_P(u8, arg0->f98) == 0x3D) {
        arg0->state++;
    }
}

void func_8010CACC(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x3D) {
        arg0->state++;
    }
}

void func_8010CAFC(StgRec *arg0) {
    arg0->fAC = 0x11;
    arg0->f0E = 1;
    func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
    arg0->state++;
}

void func_8010CB4C(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x17) {
        arg0->f0C = 0x1E;
        arg0->state++;
    }
}

void func_8010CB7C(StgRec *arg0) {
    if (--arg0->f0C == 0) {
        arg0->state++;
    }
}

void func_8010CBB0(StgRec *arg0) {
    ((StgMove *)arg0)->fix.z += 0x15D17;
    if (*PS1_P(u8, arg0->f98) == 0x2C) {
        arg0->state++;
    }
}

void func_8010CBF4(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x3D) {
        arg0->fAC = 0x12;
        arg0->f0E = 2;
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        arg0->state++;
    }
}

void func_8010CC58(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x20) {
        arg0->f0D = 0x1E;
        arg0->state++;
    }
}

void func_8010CC88(StgRec *arg0) {
    if (--arg0->f0D == 0) {
        PS1_P(StgRec, D_800C4C78)->f09 = 0;
        PS1_P(StgRec, D_800C4C78)->state = 0;
        arg0->fAC = 0x13;
        func_800322A8((u8 *)arg0, (u8)arg0->fAC, 0);
        arg0->state++;
    }
}

void func_8010CD04(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x2D) {
        arg0->fAC = 0x14;
        func_800322A8((u8 *)arg0, 0x14, 0);
        arg0->state++;
    }
}

void func_8010CD60(StgRec *arg0) {
    ((StgMove *)arg0)->fix.z += 0x30000;
    if (*PS1_P(u8, arg0->f98) == 0x3B) {
        arg0->state++;
    }
}

void func_8010CDA0(StgRec *arg0) {
}

extern u32 D_8011C440[];

void func_8010CDA8(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C440[arg0->state])(arg0);
}

void func_8010CDE4(StgRec *arg0) {
    arg0->fAC = 0x15;
    func_800322A8((u8 *)arg0, 0x15, 0);
    arg0->state++;
}

void func_8010CE2C(StgRec *arg0) {
    ((StgMove *)arg0)->fix.z += 0x50000;
}

extern u32 D_8011C474[];
void func_8001A008(s16, s32, s32);

void func_8010CE40(StgRec *arg0) {
    u8 phase;

    PS1_FN(StgFn, D_8011C474[arg0->state])(arg0);
    phase = *PS1_P(u8, arg0->f98);
    if (phase == 2 || phase == 0x16) {
        func_8001A008(0x90, 0, 0x64);
    }
}

void func_8010CEB8(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->fAC = 0x16;
        func_800322A8((u8 *)arg0, 0x16, 0);
        arg0->state++;
    }
}

void func_8010CF0C(StgRec *arg0) {
    arg0->fAC = 0x17;
    func_800322A8((u8 *)arg0, 0x17, 0);
    arg0->f108 = 0x14;
    arg0->f114 = 0x15;
    arg0->state++;
}

extern u32 D_800C4C70; /* addresses of three scene objects: two StgRec, one handed to func_80031988 */
extern u32 D_800C4CA8;
extern u32 D_800C4CAC;

void func_8010CF60(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x78) {
        PS1_P(StgRec, D_800C4C70)->f09 = 1;
        PS1_P(StgRec, D_800C4CA8)->f09 = 1;
        func_80031988(PS1_P(u8, D_800C4CAC));
    }
    if (*PS1_P(u8, arg0->f98) == 0x7F) {
        arg0->fAC = 0x18;
        func_800322A8((u8 *)arg0, 0x18, 0);
    }
}

void func_8010CF0C(StgRec *);
void func_8010CF60(StgRec *);

void func_8010CFF8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_8010CF0C(arg0);
    } else {
        func_8010CF60(arg0);
    }
}

void func_8010D038(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->fAC = 0x19;
        func_800322A8((u8 *)arg0, 0x19, 0);
        PS1_P(StgRec, D_800C4C70)->f09 = 2;
        arg0->state++;
    }
}

void func_8010D09C(StgRec *arg0) {
    arg0->fAC = 0x30;
    func_800322A8((u8 *)arg0, 0x30, 0);
    arg0->state++;
}

void func_8010D0E4(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x26) {
        arg0->fAC = 0x22;
        func_800322A8((u8 *)arg0, 0x22, 0);
        arg0->f0D = 0x2F;
        arg0->state++;
    }
}

void func_8010D144(StgRec *arg0) {
    if (--arg0->f0D == 0) {
        arg0->state++;
    }
    ((StgMove *)arg0)->fix.x += -0x1B3BE; /* 0xFFFE4C42 */
}

void func_8010D184(StgRec *arg0) {
}

void func_8010D18C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C47C[arg0->state])(arg0);
}

void func_8010D1C8(StgRec *arg0) {
    arg0->fAC = 0x1A;
    func_800322A8((u8 *)arg0, 0x1A, 0);
    arg0->state++;
}

void func_8010D210(StgRec *arg0) {
    ((StgMove *)arg0)->fix.z -= 0x72492; /* PS1-layout: the motion block's fix.z at 0x24 */
    if (*PS1_P(u8, arg0->f98) == 0x15) {
        arg0->state++;
    }
}

void func_8010D254(StgRec *arg0) {
}

void func_8010D25C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C48C[arg0->state])(arg0);
}

void func_8010D298(StgRec *arg0) {
    if (arg0->state == 0) {
        arg0->fAC = 0x1B;
        func_800322A8((u8 *)arg0, 0x1B, 0);
        arg0->state++;
    }
}

void func_8010D2EC(StgRec *arg0) {
    arg0->fAC = 0x1C;
    func_800322A8((u8 *)arg0, 0x1C, 0);
    arg0->state++;
}

void func_8010D334(StgRec *arg0) {
    if (PS1_P(StgRec, arg0->f98)->f00 == 9) {
        arg0->state++;
    }
}

/* fix.x goes down by 0x28000 each call; when the object at f98 has f00 == 0x20 the step is taken back and state++. */
void func_8010D364(StgRec *arg0) {
    s32 x = ((StgMove *)arg0)->fix.x;
    ((StgMove *)arg0)->fix.x = x - 0x28000;
    if (PS1_P(StgRec, arg0->f98)->f00 == 0x20) {
        ((StgMove *)arg0)->fix.x = x;
        arg0->state++;
    }
}

void func_8010D3A4(StgRec *arg0) {
}

extern u32 D_8011C498[];

void func_8010D3AC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C498[arg0->state])(arg0);
}

void func_8010D3E8(StgRec *arg0) {
    arg0->fAC = 0x1D;
    func_800322A8((u8 *)arg0, 0x1D, 0);
    arg0->state++;
}

void func_8010D430(StgRec *arg0) {
    if (PS1_P(StgRec, arg0->f98)->f00 == 8) {
        arg0->state++;
    }
}

void func_8010D460(StgRec *arg0) {
    ((StgMove *)arg0)->fix.z -= 0x90000;
    if (PS1_P(StgRec, arg0->f98)->f00 == 0xD) {
        arg0->state++;
    }
}

void func_8010D4A0(StgRec *arg0) {
    ((StgMove *)arg0)->fix.z -= 0x90000;
    ((StgMove *)arg0)->fix.y += 0x73333;
    if (PS1_P(StgRec, arg0->f98)->f00 == 0x26) {
        arg0->state++;
    }
}

void func_8010D4F4(StgRec *arg0) {
}

extern u32 D_8011C4A8[];

void func_8010D4FC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C4A8[arg0->state])(arg0);
}

/* The sibling of func_8010D3E8 with 0x1E: fAC = 0x1E, func_800322A8((u8 *)rec, 0x1E, 0), state++, and the scene object at D_800C4C70 gets f09 = 3. */
void func_8010D538(StgRec *arg0) {
    arg0->fAC = 0x1E;
    func_800322A8((u8 *)arg0, 0x1E, 0);
    arg0->state++;
    PS1_P(StgRec, D_800C4C70)->f09 = 3;
}

void func_8010D590(StgRec *arg0) {
    ((StgMove *)arg0)->fix.z -= 0x200000;
}

extern u32 D_8011C4BC[];

/* Calls the handler D_8011C4BC[state]; then, when the object at f98 has f00 == 3 or 0xB, func_8001A008(0x91, 0, 0x64). */
void func_8010D5A4(StgRec *arg0) {
    u8 k;
    PS1_FN(StgFn, D_8011C4BC[arg0->state])(arg0);
    k = PS1_P(StgRec, arg0->f98)->f00;
    if (k == 3 || k == 0xB) {
        func_8001A008(0x91, 0, 0x64);
    }
}

void func_8010D61C(StgRec *arg0) {
    arg0->fAC = 0x1F;
    func_800322A8((u8 *)arg0, 0x1F, 0);
    arg0->state++;
}

void func_8010D664(StgRec *arg0) {
    ((StgMove *)arg0)->fix.z -= 0x208000; /* PS1-layout: the motion block's fix.z at 0x24 */
    if (*PS1_P(u8, arg0->f98) == 0x28) {
        arg0->state++;
    }
}

void func_8010D6A8(StgRec *arg0) {
    ((StgMove *)arg0)->fix.z -= 0x140000; /* PS1-layout: the motion block's fix.z at 0x24 */
    if (*PS1_P(u8, arg0->f98) == 0x3C) {
        arg0->state++;
    }
}

void func_8010D6E8(StgRec *arg0) {
    if (*PS1_P(u8, arg0->f98) == 0x3F) {
        arg0->state++;
    }
}

void func_8010D718(StgRec *arg0) {
    arg0->fAC = 0x20;
    func_800322A8((u8 *)arg0, 0x20, 0);
    arg0->state++;
}

void func_8010D760(StgRec *arg0) {
}

extern u32 D_8011C4C4[];

void func_8010D768(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C4C4[arg0->state])(arg0);
}

void func_8010D7A4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C4DC[arg0->f09])(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)((u8 *)arg0 + 0x14)); /* PS1-layout: three words from 0x1C, three halfwords at 0x14 */
    if (arg0->f0C == 0) {
        func_80032488(arg0);
    }
    func_8002C8CC((u8 *)arg0, 0x32, 0x2AB, 0);
}

/* An object-loop handler (D_8011A5B0[5][1], slot 0x5C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_8010D824(ObjHdr *h) {
    D_800B51DC[0] = ((StgRec *)h)->pos.x;
    D_800B51DE[0] = ((StgRec *)h)->pos.y;
    D_800B51E0[0] = ((StgRec *)h)->pos.z;
    if (((StgRec *)h)->f08 != 0) {
        func_8010D7A4((StgRec *)h);
        func_8010C820((StgRec *)h);
    } else {
        func_8010C930((StgRec *)h);
    }
    D_800B51C4[0] = ((StgRec *)h)->pos.x;
    D_800B51C6[0] = ((StgRec *)h)->pos.y;
    D_800B51C8[0] = ((StgRec *)h)->pos.z;
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010D8C0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010D934);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010D9A8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DAE0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DBF0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DC84);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DCAC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DD04);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DD2C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DDA4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DDFC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DE60);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DE68);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DEA4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DEEC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DF54);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DF5C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010DFB0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E004);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E058);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E0AC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E144);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E198);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E1E4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E20C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E248);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E29C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E2E8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E31C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E34C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E394);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E3A8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E3FC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E474);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E500);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E5F8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E66C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E6E0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E818);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E928);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E9BC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010E9C4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EA04);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EA34);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EAA0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EAE0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EB44);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EBA8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EBE4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EC54);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010ECF0);

void func_8010ED88(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EDD4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EE14);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EE7C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EEA4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EEE0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EF20);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EF74);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010EF7C);

void func_8010EFB8(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0x13, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F004);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F074);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F0B4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F140);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F1A0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F200);

void func_8010F260(StgRec *arg0) {
    if (arg0->state == 0) {
        func_800322A8((u8 *)arg0, 0, 0);
        arg0->state++;
    }
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F2AC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F314);

extern u32 D_8011C84C[];
s32 func_800341BC(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 *f, s32 g, s32 h, s32 i);
void func_80051BAC(u8 *);

/* An object handler (row of D_8011A5D4): runs the state handler (the row D_8011C84C by byte +8), steps the animation frame +0xF (0..5) unless flag 1 of byte +3 is set and, with the flag
 * clear, starts the effect func_800341BC at the three halfwords +0x90 (0x4000 when the state +0xA is set, else 0x8000) and calls func_80051BAC, then func_8002C8CC. */
void func_8010F354(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
    u16 sp28[4]; /* the fourth halfword stands for the original's unwritten stack padding: func_800341BC reads eight bytes */

    PS1_FN(StgFn, D_8011C84C[arg0->f08])(arg0);
    if (!(arg0->f03 & 1)) {
        arg0->f0F++;
    }
    if ((s8)arg0->f0F == 6) {
        arg0->f0F = 0;
    }
    sp28[0] = *(u16 *)((u8 *)arg0 + 0x90); /* PS1-layout */
    sp28[1] = *(u16 *)((u8 *)arg0 + 0x92);
    sp28[2] = *(u16 *)((u8 *)arg0 + 0x94);
    if (!(arg0->f03 & 1)) {
        if (arg0->state != 0) {
            func_800341BC((u8 *)sp28, 0x20, 0, 0x4000, arg0->f01, (u8 *)arg0 + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        } else {
            func_800341BC((u8 *)sp28, 0x20, 0, 0x8000, arg0->f01, (u8 *)arg0 + 0x9C, 0x08000000, 0, 0x80); /* PS1-layout */
        }
        func_80051BAC((u8 *)arg0);
    }
    func_8002C8CC((u8 *)arg0, 0x3C, 0x200, 0);
}

extern u16 D_8011C81C[], D_8011C81E[], D_8011C834[], D_8011C836[];
s32 func_8010FDD4(StgRec *);

/* State 0 of the record's handler row: clears the state bytes and the animation frame, sets the velocity words +0x44/+0x48 from the yaw +0x64
 * (-sin and -cos times the speed +0x9C, shifted down by 4; +0x46 = -(+0xA0 << 8)), the fixed-point position +0x34/+0x3C behind the record, the
 * shape bytes +0x96/+0x97 from the frame table (D_8011C834 with flag 0x80 of byte +3, else D_8011C81C), and starts the motion: func_8010FDD4 may
 * jump to state 3; +0x90..+0x94 get the position, +0x92 less 0x10. Then the state is stepped. */
void func_8010F47C(StgRec *arg0) {
    s32 sp10[4]; /* unused: the original's frame has these 16 bytes */

    arg0->f0B = 0;
    arg0->state = 0;
    arg0->f0C = 0;
    arg0->f0E = 0;
    arg0->f0F = 0;
    arg0->f7C = 0;
    arg0->f44 = (u32)(-rsin(arg0->f64) * arg0->f9C) >> 4;
    arg0->f46 = -arg0->fA0 << 8;
    arg0->f48 = (u32)(-rcos(arg0->f64) * arg0->f9C) >> 4;
    arg0->f4C = 0;
    arg0->f50 = 0;
    arg0->f9C = 0;
    arg0->f88 = 0x3D48000E;
    arg0->f4E = 0x200;
    arg0->f8C = 0x2C808080;
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x34) = arg0->f1C - ((u32)arg0->f44 << 10); /* PS1-layout */
    *(s32 *)((u8 *)arg0 + 0x38) = arg0->f20;
    *(s32 *)((u8 *)arg0 + 0x3C) = arg0->f24 - ((u32)arg0->f48 << 10);
    func_80030150((s32 *)((u8 *)arg0 + 0x34), (s16 *)((u8 *)arg0 + 0x2C));
    arg0->f78 = 0;
    if (arg0->f03 & 0x80) {
        *((u8 *)arg0 + 0x96) = D_8011C834[*(s8 *)&arg0->f0F * 2]; /* PS1-layout */
        *((u8 *)arg0 + 0x97) = D_8011C836[*(s8 *)&arg0->f0F * 2];
    } else {
        *((u8 *)arg0 + 0x96) = D_8011C81C[*(s8 *)&arg0->f0F * 2];
        *((u8 *)arg0 + 0x97) = D_8011C81E[*(s8 *)&arg0->f0F * 2];
    }
    *(u16 *)((u8 *)arg0 + 0x98) = 0x20;
    arg0->f74 = 1;
    arg0->f00 |= 2;
    if ((s16)func_8010FDD4(arg0)) {
        arg0->f08 = 3;
        arg0->f0D = 0;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x;
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10;
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z;
    arg0->f0E &= 0xFB;
    arg0->f08++;
}

void func_80110070(StgRec *);
void func_80110164(StgRec *, StgFx *);

/* State 1 of the record's handler row (see func_8010F47C): the flags +0x9C decide. Bit 0x20000000 starts a throw along the player's yaw (speeds +0x44/+0x48
 * = -sin/-cos * 32 >> 4, +0x46 = -0x1000, state 1). Else any of the hit flags (0x1C000000 in state 1, 0x1A000000 in state 0) or, with flag 1 of byte +3
 * clear, a set +0x7C ends the record: effect func_80110164, byte +0 = 0 and func_800318D8. Otherwise +0x34 takes the fixed position +0x1C and +0x2C the
 * 16-bit one, the shape bytes +0x96/+0x97 come from the frame tables as in func_8010F47C, func_80110070 steps, func_8010FDD4 and the counter +0xC (0x96
 * steps, then state 3) may end the motion, and +0x90..+0x94 get the position (+0x92 less 0x10). */
void func_8010F674(StgRec *arg0) {
    s32 sp10[6]; /* unused: the original's frame has these 24 bytes */
    u32 f = arg0->f9C;
    StgFx *fx;

    if (f & 0x20000000) {
        arg0->f44 = (s32)((u32)-rsin(D_800B5206[0]) << 5) >> 4;
        arg0->f46 = -0x1000;
        arg0->f48 = (s32)((u32)-rcos(D_800B5206[0]) << 5) >> 4;
        arg0->state = 1;
        arg0->f9C = 0;
    } else if (arg0->state != 0) {
        if (!(f & 0x1C000000)) {
            goto cont;
        }
        goto hit;
    } else if (f & 0x1A000000) {
        goto hit;
    }
cont:
    arg0->f9C = 0;
    if (!(arg0->f03 & 1)) {
        if (arg0->f7C != 0) {
hit:
            arg0->f9C = 0;
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                func_80110164(arg0, fx);
            }
            arg0->f00 = 0;
            func_800318D8((u8 *)arg0);
            return;
        }
    } else {
        arg0->f7C = 0;
    }
    *(StgPos32 *)((u8 *)arg0 + 0x34) = *(StgPos32 *)((u8 *)arg0 + 0x1C); /* PS1-layout */
    *(StgPos *)((u8 *)arg0 + 0x2C) = arg0->pos;
    arg0->f8C = 0x2C808080;
    if (arg0->f03 & 0x80) {
        *((u8 *)arg0 + 0x96) = D_8011C834[*(s8 *)&arg0->f0F * 2];
        *((u8 *)arg0 + 0x97) = D_8011C836[*(s8 *)&arg0->f0F * 2];
    } else {
        *((u8 *)arg0 + 0x96) = D_8011C81C[*(s8 *)&arg0->f0F * 2];
        *((u8 *)arg0 + 0x97) = D_8011C81E[*(s8 *)&arg0->f0F * 2];
    }
    func_80110070(arg0);
    func_80030150((s32 *)((u8 *)arg0 + 0x34), (s16 *)((u8 *)arg0 + 0x2C));
    func_80030150((s32 *)((u8 *)arg0 + 0x1C), (s16 *)&arg0->pos);
    if ((s16)func_8010FDD4(arg0)) {
        arg0->f08 = 3;
        arg0->f0D = 0;
    }
    if (*(u8 *)&arg0->f0C >= 0x96) {
        arg0->f08 = 3;
        arg0->f0D = 0;
    } else {
        arg0->f0C++;
    }
    *(u16 *)((u8 *)arg0 + 0x90) = arg0->pos.x;
    *(u16 *)((u8 *)arg0 + 0x92) = arg0->pos.y - 0x10;
    *(u16 *)((u8 *)arg0 + 0x94) = arg0->pos.z;
    *((u8 *)arg0 + 0x76) = 0;
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F8E8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010F9F4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8010FC88);

typedef struct { s32 w[13]; } StgBlk52; /* 0x34 bytes copied word by word */
void func_80031930(u8 *);
void func_8004AC8C(u8 *, s32);
void func_801101BC(StgRec *, StgFx *);

/* The hit handler of the record: func_8004B414's hit mask (0: nothing happens). With mask bit 0x1000 (a bounce) a vertical speed +0x46 within
 * +-0xA00 stops the record (the six speed halfwords cleared, returns 1), else +0x46 becomes |v * 0xA0| >> 8 and +0x44/+0x48 are halved. The hit
 * effect: in stage 0xB with the height +0x16 = -1 (bounce only) func_80031930, sound 0x102 and the effect func_801101BC (given func_80031618's
 * record even when it is 0); else sound 0xB3 (not for the other mask in that stage case) and an effect record (kind 1, 0x83) that takes the 0x34
 * bytes at +0x88. func_8004AC8C gets the speeds and the mask. */
s32 func_8010FDD4(StgRec *arg0) {
    s32 ret = 0;
    s32 hit = func_8004B414((u8 *)arg0);
    StgFx *fx;

    if (hit != 0) {
        if (hit & 0x1000) {
            if (arg0->f46 >= 0 ? arg0->f46 <= 0xA00 : -arg0->f46 <= 0xA00) {
                ret = 1;
                arg0->f44 = 0;
                arg0->f46 = 0;
                arg0->f48 = 0;
                arg0->f4C = 0;
                arg0->f4E = 0;
                arg0->f50 = 0;
            } else {
                s32 t = arg0->f46 * 0xA0;
                u32 r;

                r = (u32)t >> 8;
                if (t < 0) {
                    r = (u32)-t >> 8;
                }
                arg0->f46 = r;
                arg0->f44 = arg0->f44 >> 1;
                arg0->f48 = arg0->f48 >> 1;
            }
            if (Game_stage[0] == 0xB && arg0->pos.y == -1) {
                func_80031930((u8 *)arg0);
                func_8001A050(0x102, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
                func_801101BC(arg0, fx);
            } else {
                func_8001A050(0xB3, &arg0->pos);
                fx = (StgFx *)func_80031618();
                if (fx != 0) {
                    fx->kind = 1;
                    fx->f2 = 0x83;
                    fx->f3 = 0;
                    *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
                }
            }
        } else {
            if (!(Game_stage[0] == 0xB && arg0->pos.y == -1)) {
                func_8001A050(0xB3, &arg0->pos);
            }
            fx = (StgFx *)func_80031618();
            if (fx != 0) {
                fx->kind = 1;
                fx->f2 = 0x83;
                fx->f3 = 0;
                *(StgBlk52 *)((u8 *)fx + 0x14) = *(StgBlk52 *)((u8 *)arg0 + 0x88); /* PS1-layout */
            }
        }
        func_8004AC8C((u8 *)arg0 + 0x44, hit); /* PS1-layout */
    }
    return ret;
}

/* Steps the record's speeds and position: the speed halfwords +0x44/+0x46/+0x48 grow by the accelerations +0x4C/+0x4E/+0x50, are clamped to +-0x6000, and the
 * fixed-point position +0x1C/+0x20/+0x24 moves by them << 8. The three halfword self-stores of the position (+0x14..+0x18) are in the original's code. */
void func_80110070(StgRec *arg0) {
    arg0->f44 += arg0->f4C;
    arg0->f46 += arg0->f4E;
    arg0->f48 += arg0->f50;
    if (arg0->f44 < -0x6000) {
        arg0->f44 = -0x6000;
    } else if (arg0->f44 > 0x6000) {
        arg0->f44 = 0x6000;
    }
    if (arg0->f46 < -0x6000) {
        arg0->f46 = -0x6000;
    } else if (arg0->f46 > 0x6000) {
        arg0->f46 = 0x6000;
    }
    if (arg0->f48 < -0x6000) {
        arg0->f48 = -0x6000;
    } else if (arg0->f48 > 0x6000) {
        arg0->f48 = 0x6000;
    }
    arg0->f1C += (u32)arg0->f44 << 8;
    arg0->f20 += (u32)arg0->f46 << 8;
    arg0->f24 += (u32)arg0->f48 << 8;
    arg0->pos.x = arg0->pos.x;
    arg0->pos.y = arg0->pos.y;
    arg0->pos.z = arg0->pos.z;
}

void func_80110164(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 5;
    arg1->f2 = 0x80;
    if (arg0->state == 0) {
        arg1->f3 = 0x42;
    } else {
        arg1->f3 = 2;
    }
    arg1->f38 = arg0->pos;
}

void func_801101BC(StgRec *arg0, StgFx *arg1) {
    arg1->kind = 1;
    arg1->f2 = 0x19;
    arg1->f3 = 0;
    arg1->f38 = arg0->pos;
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801101F8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80110244);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8011032C);

void func_80110834(u8 *arg0) {
    func_800318D8(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80110854);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8011085C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80110BA0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80110D24);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80110E58);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80111634);

extern u32 D_8011C88C[];

void func_801116DC(StgRec *arg0) {
    PS1_FN(StgFn, D_8011C88C[arg0->f08])(arg0);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_80111718.c). The original is a jump table over the stage
 * number (30 entries, 7 of them used) kept in the overlay's `head` data, which a C switch cannot reuse, so it cannot match. */
extern u32 D_8011C898[]; /* per stage: the PS1 address of a word table indexed by D_800C1B61 */
extern u8 D_801224EC[], D_801224ED[];
void func_80111810(StgRec *);

/* The reset of a stage-object record at the start of a stage: byte 0 = 1, bytes 0x1C and 0x1D = -1, the word +0x14 = the entry D_800C1B61 (a signed
 * byte) of the table the current stage's slot of D_8011C898 addresses, +0x18 = 0, the two flag bytes D_801224EC = -1 and D_801224ED = 0xFF, the scenario
 * flag of the stage's opening cleared (stages 0: 0x630, 9 and 14: 0x610, 19: 0x620, 20: 0x609, 26: 0x605, 29: 0x604; the others none), byte +8 = 1, and then the
 * state handler func_80111810. */
void func_80111718(StgRec *arg0) {
    /* PS1-layout: bytes 0x1C and 0x1D, the words at 0x14 and 0x18 of the record */
    u8 *b = (u8 *)arg0;
    u32 *w = (u32 *)arg0;
    s32 ev = 0;

    arg0->f00 = 1;
    b[0x1D] = 0xFF;
    b[0x1C] = 0xFF;
    w[5] = PS1_P(u32, D_8011C898[Game_stage[0]])[D_800C1B61[0]];
    w[6] = 0;
    D_801224EC[0] = 0xFF;
    D_801224ED[0] = 0xFF;
    switch (Game_stage[0]) {
    case 0:
        ev = 0x630;
        break;
    case 9:
    case 14:
        ev = 0x610;
        break;
    case 19:
        ev = 0x620;
        break;
    case 20:
        ev = 0x609;
        break;
    case 26:
        ev = 0x605;
        break;
    case 29:
        ev = 0x604;
        break;
    }
    if (ev != 0) {
        func_8001DCD0(ev);
    }
    arg0->f08 = 1;
    func_80111810(arg0);
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80111718);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_80111810.c). A match attempt (a short one, by the user's ruling
 * of 2026-10-07 for this function) is in docs/hard.md. */
extern u8 D_801224EC[], D_801224ED[];
extern u32 D_800987E8, D_80098B20, D_800987CC, D_800989CC;
extern u32 D_801224E0, D_801224DC, D_801224E4, D_801224E8;
u8 *func_80036294(u8 id);
s32 func_8002FE74(u32 arg0);
void func_8001DA8C(u32);

/* An 12-byte entry of the list the record's word +0x14 addresses (PS1-layout); the halfword -1 at +0 ends the list. */
typedef struct {
    s16 end;     /* 0x00 */
    s16 key;     /* 0x02: compared with the record's signed byte +0x1C */
    s8 x, z;     /* 0x04, 0x05: the corner of the player's cell box (the player's position >> 9) */
    u8 w, h;     /* 0x06, 0x07: its size */
    u32 targets; /* 0x08: the PS1 address of 24-byte records, the flag number at +0x14 of each */
} StgWatch;
PS1_LAYOUT(StgWatch, 12);

/* The pad class code selects (func_8002FE74: 0x20, 0x40, 0x60, 0xE0 pick D_800987E8, D_80098B20, D_800987CC, D_800989CC) against the copy of it the
 * last call kept (D_801224E0, D_801224DC, D_801224E4, D_801224E8): the bit 31 - (code & 0x1F) when it was set in the copy and has changed. */
#define STG_EDGE(cur, prev, code) ((((cur) ^ (prev)) & (prev)) & ((1u << 31) >> ((code) & 0x1F)))

/* Walks the record's watch list (the word +0x14, entries StgWatch up to the one whose first halfword is -1) with the pairs of bytes D_801224EC
 * (a slot number of the entry's targets, a code; the list ends at a code of 0xFF, the first code is D_801224ED, which is 0xFF for an empty list):
 *   - an entry whose key is the record's signed byte +0x1C: for each pair whose code names one of the four pad classes and whose bit changed
 *     (Stg_edge), the flag number at +0x14 of the entry's target record `slot` is set (func_8001DA8C);
 *   - another entry, when the player's cell is inside its box ((x >> 9) - x0 below w, same for z): the record's word +0x18 = the entry's address and
 *     its byte +8 = 2 and, unless byte +0x1C is -1 or D_801224ED is 0xFF, for each pair of a class: the object func_80036294(code) is
 *     set to state 2 and its handler called, or, when the bit changed, the flag set as above. The handler is picked from the scratchpad tables
 *     0x58 / 0x5C (by the object's bytes +2 and +4), 0x60 and 0x6C (by +2) for the classes 0x20, 0x40, 0x60 and 0xE0.
 * At the end the four pad words are copied to their copies. */
void func_80111810(StgRec *arg0) {
    /* PS1-layout: the words at 0x14 and 0x18 and the byte 0x1C of the record */
    u32 *w = (u32 *)((u8 *)arg0 + 0x14);
    u32 e = w[0]; /* the entry's address as stored (KSEG0 or KSEG1): w[1] gets the same form */
    StgWatch *ent = PS1_P(StgWatch, e);
    u8 *s0, *s1;

    if (ent->end != -1) {
        do {
            if (ent->key != (s8)((u8 *)w)[8]) {
                u32 dx = (D_800B51C4[0] >> 9) - ent->x;
                u32 dz = (D_800B51C8[0] >> 9) - ent->z;

                if (dx < ent->w && dz < ent->h) {
                    if ((s8)((u8 *)w)[8] != -1 && D_801224ED[0] != 0xFF) {
                        s1 = D_801224EC;
                        s0 = s1 + 1;
                        do {
                            ObjHdr *o;

                            switch (func_8002FE74(s0[0])) {
                            case 0x20:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987E8, D_801224E0, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2; /* PS1-layout: the state byte of the object */
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)))[o->kind])[o->sub])(o);
                                break;
                            case 0x40:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_80098B20, D_801224DC, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2;
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)))[o->kind])[o->sub])(o);
                                break;
                            case 0x60:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800987CC, D_801224E4, s0[0]) != 0) {
                                    goto notify;
                                }
                                ((u8 *)o)[8] = 2;
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)))[o->kind])(o);
                                break;
                            case 0xE0:
                                o = (ObjHdr *)func_80036294(s0[0]);
                                if (STG_EDGE(D_800989CC, D_801224E8, s0[0]) != 0) {
                                notify:
                                    s0 += 2;
                                    func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)s1[0] * 24 + 0x14));
                                    break;
                                }
                                ((u8 *)o)[8] = 2;
                                s0 += 2;
                                PS1_FN(ObjCall, PS1_P(u32, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)))[o->kind])(o);
                                break;
                            default:
                                s0 += 2;
                                break;
                            }
                            s1 += 2;
                        } while (s0[0] != 0xFF);
                    }
                    w[1] = e;
                    arg0->f08 = 2;
                }
            } else if (D_801224ED[0] != 0xFF) {
                s1 = D_801224EC;
                s0 = s1 + 1;
                do {
                    u32 cur, prev;

                    switch (func_8002FE74(s0[0])) {
                    case 0x20:
                        cur = D_800987E8;
                        prev = D_801224E0;
                        break;
                    case 0x40:
                        cur = D_80098B20;
                        prev = D_801224DC;
                        break;
                    case 0x60:
                        cur = D_800987CC;
                        prev = D_801224E4;
                        break;
                    case 0xE0:
                        cur = D_800989CC;
                        prev = D_801224E8;
                        break;
                    default:
                        s0 += 2;
                        goto next;
                    }
                    if (STG_EDGE(cur, prev, s0[0]) != 0) {
                        func_8001DA8C(*(u32 *)(PS1_P(u8, ent->targets) + (s8)s1[0] * 24 + 0x14));
                    }
                    s0 += 2;
                next:
                    s1 += 2;
                } while (s0[0] != 0xFF);
            }
            e += 0xC;
            ent = PS1_P(StgWatch, e);
        } while (ent->end != -1);
    }
    {
        u32 v0 = D_800987E8, v1 = D_80098B20, v2 = D_800987CC, v3 = D_800989CC;

        D_801224E0 = v0;
        D_801224DC = v1;
        D_801224E4 = v2;
        D_801224E8 = v3;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80111810);
#endif

/* MATCHING; its PC behaviour is checked by the native test src/pc/functest/st00_func_80111CD0.c (pc_functest). */
extern u8 D_801224EC[];
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *func_80031734(void);

/* A 0x18-byte entry of the stage's spawn list (PS1-layout); the list ends at a first byte of -1. */
typedef struct {
    s8 id;       /* 0x00: becomes the object's byte 0 */
    u8 cls;      /* 0x01: the object class: 0x20, 0x40, 0x60 or 0xE0 (any other: the entry is skipped) */
    u8 b2, b3;   /* 0x02, 0x03: the object's bytes 2 and 3 */
    u8 b4, b5;   /* 0x04, 0x05: its bytes 4 and 5 (classes 0x20 and 0x40 only) */
    u8 pad6;
    u8 b7;       /* 0x07: the object's halfwords +0x56 and +0x5E get it << 4 (classes 0x20, 0x40, 0x60) */
    u32 w8;      /* 0x08: the object's word +0xC */
    s16 x, y, z; /* 0x0C, 0x0E, 0x10: the position */
    u16 pad12;
    u32 flag;    /* 0x14: a scene flag number: when set, the entry is skipped */
} StgSpawnEnt;
PS1_LAYOUT(StgSpawnEnt, 0x18);

/* The header of a stage's spawn list (PS1-layout): the list at +8. */
typedef struct {
    u16 h0, h2;
    u32 pad4;
    u32 list; /* 0x08: the PS1 address of the StgSpawnEnt list */
} StgSpawnHdr;
PS1_LAYOUT(StgSpawnHdr, 12);

/* Every store of an object that the asm follows with a load of the entry (or the object) can alias it: the barrier keeps the C's loads after those stores. */
#define OW(o, off) (*(u32 *)((o) + (off)))
#define OH(o, off) (*(u16 *)((o) + (off)))


/* The part the classes 0x20, 0x40 and 0x60 share, after the bytes 0..5 (PS1-layout: the entry's two words at +0xC, the object's at +0x14.. and +0x2C..). */
#define SPAWN_COMMON(o)                                  \
    OW(o, 0xC) = e->w8;                                  \
    PS1_ORDER();                                         \
    t = e->x << 16;                                      \
    OW(o, 0x34) = t;                                     \
    OW(o, 0x1C) = t;                                     \
    PS1_ORDER();                                         \
    t = e->y << 16;                                      \
    OW(o, 0x38) = t;                                     \
    OW(o, 0x20) = t;                                     \
    PS1_ORDER();                                         \
    t = e->z << 16;                                      \
    OW(o, 0x3C) = t;                                     \
    OW(o, 0x24) = t;                                     \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x2C) = *(P8 *)((u8 *)e + 0xC);        \
    PS1_ORDER();                                         \
    *(P8 *)((o) + 0x14) = *(P8 *)((o) + 0x2C);           \
    OH(o, 0x5C) = 0;                                     \
    OH(o, 0x54) = 0;                                     \
    PS1_ORDER();                                         \
    t = e->b7;                                           \
    code = (o)[1];                                       \
    PS1_ORDER();                                         \
    OH(o, 0x60) = 0;                                     \
    OH(o, 0x58) = 0;                                     \
    OH(o, 0x5E) = t << 4;                                \
    OH(o, 0x56) = t << 4;                                \
    PS1_ORDER()
#define SPAWN_B0(o)         \
    (o)[0] = e->id;         \
    PS1_ORDER();            \
    (o)[2] = e->b2;         \
    PS1_ORDER();            \
    (o)[3] = e->b3;         \
    PS1_ORDER()
#define SPAWN_B45(o)        \
    (o)[4] = e->b4;         \
    PS1_ORDER();            \
    (o)[5] = e->b5;         \
    PS1_ORDER()
#define SPAWN_RECORD()      \
    pair[1] = code;         \
    pair[0] = i;            \
    pair += 2

/* Spawns the objects of the stage's list at the start of a stage: for each entry (up to the one whose first byte is -1) whose flag (+0x14) is clear and
 * whose class has a free record in its pool (func_80031418, 98, 18 or 34 for the classes 0x20, 0x40, 0x60, 0xE0), the record gets the entry's bytes
 * 0, 2 and 3 (classes 0x20 and 0x40: also 4 and 5), the word +8 into +0xC, the position (16.16 in +0x1C/+0x20/+0x24 and +0x34/+0x38/+0x3C, and the two words
 * at +0xC and +0x10 as they are in +0x14/+0x18 and +0x2C/+0x30; the class 0xE0: the two words in +0x38/+0x3C and the halfwords in +0x1C/+0x1E/+0x20)
 * and, for the classes 0x20, 0x40, 0x60, the halfwords +0x54, +0x58, +0x5C and +0x60 cleared and +0x56 and +0x5E = (entry byte 7) << 4. The pair
 * (the entry's index in the list, the record's byte 1) is appended to D_801224EC, which ends with 0xFF, 0xFF. Then the record's bytes 0x1C and 0x1D get
 * the low bytes of the header's halfwords +2 and +0 and its byte +8 = 1. */
void func_80111CD0(StgRec *arg0) {
    /* PS1-layout: the word +0x18 and the bytes 0x1C and 0x1D of the record */
    s32 i = 0;
    StgSpawnHdr *hdr = PS1_P(StgSpawnHdr, *(u32 *)((u8 *)arg0 + 0x18));
    StgSpawnEnt *e = PS1_P(StgSpawnEnt, hdr->list);
    u8 *pair = D_801224EC;
    u8 *w = (u8 *)arg0 + 0x14;

    if (e->id != -1) {
        do {
            if (func_8001DA58(e->flag) == 0) {
                switch (e->cls) {
                case 0x20: {
                    u8 *o = func_80031418();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x40: {
                    u8 *o = func_80031498();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_B45(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0x60: {
                    u8 *o = func_80031518();
                    if (o != 0) {
                        u8 code;
                        s32 t;

                        SPAWN_B0(o);
                        SPAWN_COMMON(o);
                        SPAWN_RECORD();
                    }
                    break;
                }
                case 0xE0: {
                    u8 *o = func_80031734();
                    if (o != 0) {
                        u8 code;
                        u16 h;

                        SPAWN_B0(o);
                        OW(o, 0xC) = e->w8;
                        PS1_ORDER();
                        *(P8 *)(o + 0x38) = *(P8 *)((u8 *)e + 0xC);
                        PS1_ORDER();
                        h = e->x;
                        code = o[1];
                        OH(o, 0x1C) = h;
                        PS1_ORDER();
                        OH(o, 0x1E) = e->y;
                        PS1_ORDER();
                        OH(o, 0x20) = e->z;
                        PS1_ORDER();
                        SPAWN_RECORD();
                    }
                    break;
                }
                }
            }
            PS1_ORDER();
            e++;
            i++;
        } while (e->id != -1);
    }
    *(s8 *)pair = -1;
    pair[1] = 0xFF;
    PS1_ORDER();
    w[8] = hdr->h2;
    PS1_ORDER();
    w[9] = hdr->h0;
    arg0->f08 = 1;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check, and by the native test src/pc/functest/st00_func_8011216C.c (pc_functest); the stage-rung RAM compare (M7) is pending.
 * Matching stopped at 59 differing lines (856 vs 836 bytes; the permuter was not run: what differs is not an ordering of C): the original's GTE code is handwritten (the eight control-register loads go through t4..t6 with
 * one lui/ori base, a nop pair before each command and the load delay's), which the gte.h macros do not reproduce, and the final colour is a shared
 * ori with the lui in the branch delay slots. The state-table handler runs first, then: kind 0xA clears bit 1 of flags and stores the word at 0x30
 * as the node of the IDX entry the word at 0x44 names; with the event 0x606 set and kind 0x17 bit 1 is cleared; unless the event 0x7B0 is set, the
 * rotated offset (0x100, 0, 0) of the angle (f0C << 10) + (f03 << 11) + 0x800 is added to the record's point at 0x38 (the second point), the
 * three points (the player's D_800B51C4, the second one, the record's) go through the camera (scratchpad 0x08..0x27) as MAC (the rotated
 * point, before the projection) and SXY2 (RTPS), and the colour at 0x40 is 0x2404040 when the projected x of the player lies strictly between
 * the other two and the line through the two points' MACs, interpolated at the player's MAC x, lies in front of the player's MAC z, else 0x808080. */
#define SP_U32(o) (*(u32 *)MEMMAP_PTR(SCRATCHPAD(o)))
extern u32 D_8011C928[];

void func_8011216C(StgRec *arg0) {
    SVECTOR sx1, sx2, sx3, sv;
    VECTOR out, m1, m2, m3;
    MATRIX m;
    u32 *w = (u32 *)arg0; /* PS1-layout: the words at 0x30 and 0x44 of the record */
    s32 v;
    u32 color;

    PS1_FN(StgFn, D_8011C928[arg0->f08])(arg0);
    if (arg0->f0D == 0xA) {
        arg0->f00 &= 0xFD;
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[w[17]].node = w[12];
    }
    if (func_8001DA58(0x606) != 0 && arg0->f0D == 0x17) {
        arg0->f00 &= 0xFD;
    }
    if (func_8001DA58(0x7B0) == 0) {
        sv.vx = 0x100;
        sv.vy = 0;
        sv.vz = 0;
        ((s32 *)&m)[0] = 0x1000;
        ((s32 *)&m)[1] = 0;
        ((s32 *)&m)[2] = 0x1000;
        ((s32 *)&m)[3] = 0;
        ((s32 *)&m)[4] = 0x1000;
        RotMatrixY(arg0->f0C * 0x400 + ((arg0->f03 << 11) + 0x800), &m);
        ApplyMatrix(&m, &sv, &out);
        out.vx += arg0->f38.x;
        sv.vx = out.vx;
        out.vy += arg0->f38.y;
        sv.vy = out.vy;
        out.vz += arg0->f38.z;
        sv.vz = out.vz;
        gte_ctc2(0, SP_U32(0x08));
        gte_ctc2(1, SP_U32(0x0C));
        gte_ctc2(2, SP_U32(0x10));
        gte_ctc2(3, SP_U32(0x14));
        gte_ctc2(4, SP_U32(0x18));
        gte_ctc2(5, SP_U32(0x1C));
        gte_ctc2(6, SP_U32(0x20));
        gte_ctc2(7, SP_U32(0x24));
        gte_lwc2(0, D_800B51C4, 0);
        gte_lwc2(1, D_800B51C4, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, &m1, 0);
        gte_swc2(26, &m1, 4);
        gte_swc2(27, &m1, 8);
        gte_rtps();
        gte_swc2(14, &sx1, 0);
        gte_lwc2(0, &sv, 0);
        gte_lwc2(1, &sv, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, &m2, 0);
        gte_swc2(26, &m2, 4);
        gte_swc2(27, &m2, 8);
        gte_rtps();
        gte_swc2(14, &sx2, 0);
        gte_lwc2(0, &arg0->f38, 0);
        gte_lwc2(1, &arg0->f38, 4);
        gte_ld_wait();
        gte_mvmva(1, 0, 0, 0, 0);
        gte_swc2(25, &m3, 0);
        gte_swc2(26, &m3, 4);
        gte_swc2(27, &m3, 8);
        gte_rtps();
        gte_swc2(14, &sx3, 0);
        /* the differences, the product and the sum wrap as the asm's do (u32); the division of 0x80000000 by -1 is the asm's `break 6` */
        if (m3.vx != m2.vx) {
            s32 num = (s32)(((u32)m3.vz - (u32)m2.vz) * ((u32)m1.vx - (u32)m2.vx));
            s32 den = (s32)((u32)m3.vx - (u32)m2.vx);

            if ((s32)((u32)(num / den) + (u32)m2.vz) < m1.vz) {
                if (sx1.vx < sx2.vx) {
                    if (sx3.vx < sx1.vx) {
                        goto dark;
                    }
                } else if (sx2.vx < sx1.vx) {
                    if (sx1.vx < sx3.vx) {
                        goto dark;
                    }
                }
            }
        }
    }
    color = 0x808080;
    goto done;
dark:
    color = 0x2404040;
done:
    arg0->f40 = color;
}
#undef SP_U32
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8011216C);
#endif

s32 func_8003AC24(s32);
s32 func_80048C60(s16 *);

/* The initial state handler of a stage-object record: byte 0 |= 6, the entry lookup of the record in the stage's entry table (func_8002F9C4 with the key
 * at +3), the rotation matrix of the record turned about Y by (signed byte +0xC) * 0x400 (words 0x18..0x28 start as the identity), the map tile of
 * the record's point (func_80048C60) into the word +0x44, byte +8 counted up, the IDX entry of that tile: its node word into +0x2C, and +0x30 = the
 * HED node func_8003AC24 gives for the first word of the node (read through its low 24 bits, KUSEG) with bit 0x1000 cleared. */
void func_801124B0(StgRec *arg0) {
    /* PS1-layout: the words at 0x18..0x30 and 0x44 of the record */
    s32 *w = (s32 *)arg0;
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, &arg0->f03);
    w[6] = 0x1000;
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    RotMatrixY(arg0->f0C << 10, (MATRIX *)&w[6]);
    w[17] = func_80048C60((s16 *)&arg0->f38);
    arg0->f08 += 1;
    w[11] = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[w[17]].node;
    w[12] = func_8003AC24(*PS1_KUSEG_P(s32, w[11] & PSX_TAG_ADDR_MASK) & ~0x1000);
}

extern s32 D_800988FC;
extern u32 D_800BE6D8[];
extern u8 D_8011C918[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_80112568.c). The C is 376 bytes against the asm's 372, 24 differing
 * lines (docs/hard.md): a variant that reads the count again after the list store and compares the tile inline is 12 lines off, but its order of loads is not the asm's.
 * The upper half of the word at +0x10 of the effect record (bytes +0x12 and +0x13) is stack residue in the original; here it is 0 (docs/hard.md). */
/* A state handler of a stage-object record. Event 0x7B1 set, the tile of the player's point (func_80048C60) equal to the word +0x44 and the flag
 * 0x7E0 + (signed byte +0xD) clear: state byte +8 = 2, +0xB = 0x10, event 0x7B2 and the sound/effect 0x105 at the record's point (+0x38). Then, with the
 * signed byte +0xD equal to 4, the byte +3 non-zero and the event 0x7E1 set: a 0x28-byte effect record is taken from the primitive buffer (scratchpad 0x70) and
 * queued in D_800BE6D8 (count D_800988FC, drawn by func_8002D50C): its word +4 is D_8011C918[byte +9] | 0x2E000000 (byte +9 counted up modulo 16), +8 and +0x10 the
 * vector (0x4F80, -0x216, 0x2BF0) as two words, +0xC colour 0x3EC0E0E0, +0x14 0x25E0FF, +0x18 0x20, +0x1C 0xFFE0, +0x20 0, +0x24 0xFFFF. The asm's order of
 * memory accesses is kept: the tile word +0x44 is read after func_80048C60 returns, the count before the list store, the table byte before the store of +9. */
typedef struct {
    u32 w0, w4, w8, wC, w10, w14, w18, w1C, w20, w24;
} Fx28; /* PS1-layout: the 0x28-byte effect record of D_800BE6D8 */
STATIC_ASSERT(sizeof(Fx28) == 0x28, fx28_size);

void func_80112568(StgRec *arg0) {
    /* PS1-layout: the word at 0x44 of the record */
    s16 v[0x1C];
    Fx28 *p;
    u8 t;
    u32 x;
    if (func_8001DA58(0x7B1U) != 0) {
        s32 tile = func_80048C60((s16 *)D_800B51C4);
        if (((s32 *)arg0)[17] == tile && func_8001DA58(arg0->f0D + 0x7E0) == 0) {
            arg0->f08 = 2;
            arg0->f0B = 0x10;
            func_8001DA8C(0x7B2U);
            func_8001A050(0x105, &arg0->f38);
        }
    }
    if (arg0->f0D == 4 && arg0->f03 != 0 && func_8001DA58(0x7E1U) != 0) {
        u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
        s32 n = D_800988FC;
        u32 a = *prim_ptr;
        p = PS1_P(Fx28, a);
        D_800BE6D8[n] = a;
        *prim_ptr = a + 0x28;
        D_800988FC = n + 1;
        PS1_ORDER(); /* the record may lie on the count word: byte +9 is loaded after the count store */
        t = arg0->f09;
        x = D_8011C918[t];
        arg0->f09 = (t + 1) & 0xF;
        p->w4 = x | 0x2E000000;
        v[0] = 0x4F80;
        v[1] = -0x216;
        v[2] = 0x2BF0;
        v[3] = 0;
        p->w8 = *(u32 *)&v[0];
        p->w1C = 0xFFE0;
        p->w24 = 0xFFFF;
        p->wC = 0x3EC0E0E0;
        p->w14 = 0x25E0FF;
        p->w18 = 0x20;
        p->w20 = 0;
        p->w10 = *(u32 *)&v[2];
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80112568);
#endif

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801126DC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801127A0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801128CC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80112968);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80112994);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801129D4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80112AB4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80112AC0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80112AF4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80112B28);

/* An object-loop handler (D_8011A6CC[3], slot 0x6C): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80112B9C(ObjHdr *h) {
    if (((StgRec *)h)->f08 != 0) {
        func_80113EA4((StgRec *)h);
    } else {
        func_80112BDC((StgRec *)h);
    }
}

void func_80112BDC(StgRec *arg0) {
    u32 f = arg0->f00;
    u32 t = arg0->f03;
    s32 *w;
    arg0->f00 = f | 6;
    if (t == 0 || t == 0xA) {
        arg0->f00 = f | 0xE;
    }
    if (arg0->f03 == 8) {
        func_8002F9C4((u8 *)arg0, 0);
    }
    w = (s32 *)arg0;
    w[6] = 0x1000;
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    w[11] = 0;
    w[12] = 0;
    w[13] = 0;
    arg0->f08++;
}

void func_80112C70(StgRec *arg0) {
    /* PS1-layout: f44/f46 cleared as one word */
    *(s32 *)&arg0->f44 = 0;
    arg0->state++;
}

void func_80112C84(StgRec *arg0) {
    /* PS1-layout: f44/f46 as one word */
    *(s32 *)&arg0->f44 += 0x91A2B;
}

void func_80112C9C(StgRec *arg0) {
    /* PS1-layout: the words at 0x18..0x34 of the record */
    s32 *w;
    PS1_FN(StgFn, D_8011CA08[arg0->state])(arg0);
    w = (s32 *)arg0;
    w[6] = 0x1000;
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    w[11] = 0;
    w[12] = 0;
    w[13] = 0;
    RotMatrixY(arg0->f46, (MATRIX *)&w[6]);
}

extern u32 D_800C4C6C[]; /* main's table of actor addresses */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1); /* v1 = m * v0, halfword vectors in and out (no HLE yet) */

void func_80112D14(StgRec *arg0) {
    /* PS1-layout: the words at 0x18..0x34 of the record hold a MATRIX, the halfwords at 0x38..0x3C a position */
    s32 *w = (s32 *)arg0;
    u8 *act;
    VECTOR sc;
    SVECTOR ang;
    SVECTOR res;
    MATRIX rot;
    MATRIX mul;

    if (arg0->f0C != 0) {
        func_80031988((u8 *)arg0);
    }
    act = PS1_P(u8, D_800C4C6C[0]); /* PS1-layout: the actor at slot 0 */
    ang.vx = 0x400;
    ang.vy = 0;
    ang.vz = 0;
    RotMatrix(&ang, &rot);
    MulMatrix0((MATRIX *)(act + 0x2A0), &rot, &mul);
    /* MulMatrix0 leaves mul's translation alone, so the three words copied to 0x2C..0x34 below are stack contents on the PS1. Nothing uses
     * them: the model draw functions (D_800898D0: func_8002A160 and the three behind func_8002AB70/B2C8/BD48) take the block at +0x14 and use
     * only its +0 head, the rotation at +4..0x15, +0x24 position, +0x2A, +0x2C colour and +0x30 (func_8002A160's asm loads 0x18..0x23 of the
     * block only to copy them into stack words it never reads again; measured in Redux, docs/pc-port.md "matrix_trans_zero: measured"), the
     * handlers beside this one that build the same matrix write 0 there (func_80112C9C) or leave the old words (func_80112E80), and no
     * rotation call on the record (RotMatrix, RotMatrixY, ScaleMatrix) touches them. So the PC gives them a defined value. */
    PC_HOOK(matrix_trans_zero, &mul);
    w[6] = ((s32 *)&mul)[0];
    w[7] = ((s32 *)&mul)[1];
    w[8] = ((s32 *)&mul)[2];
    w[9] = ((s32 *)&mul)[3];
    w[10] = ((s32 *)&mul)[4];
    w[11] = ((s32 *)&mul)[5];
    w[12] = ((s32 *)&mul)[6];
    w[13] = ((s32 *)&mul)[7];
    sc.vz = 0x8000;
    sc.vy = 0x8000;
    sc.vx = 0x8000;
    ScaleMatrix((MATRIX *)&w[6], &sc);
    ang.vx = 0x50;
    ang.vy = 0;
    ang.vz = -0x140;
    ApplyMatrixSV(&mul, &ang, &res);
    arg0->f38.x = res.vx + *(u16 *)(act + 0x198);
    arg0->f38.y = res.vy + *(u16 *)(act + 0x19A);
    arg0->f38.z = res.vz + *(u16 *)(act + 0x19C);
    arg0->f40 = 0x02808080;
}

void func_80112E80(StgRec *arg0) {
    /* PS1-layout: the MATRIX at 0x18 of the record; the actor's halfword positions at 0x1A0..0x1A4 and 0x1B8..0x1BC */
    u8 *act;
    VECTOR sc;
    SVECTOR ang;
    s32 z;
    SVECTOR res;
    MATRIX rot;
    MATRIX mul;

    act = PS1_P(u8, D_800C4C6C[0]);
    ang.vx = 0x400;
    ang.vy = 0;
    ang.vz = 0;
    RotMatrix(&ang, &rot);
    MulMatrix0((MATRIX *)(act + 0x2A0), &rot, (MATRIX *)((u8 *)arg0 + 0x18));
    sc.vz = 0x8000;
    sc.vy = 0x8000;
    sc.vx = 0x8000;
    ScaleMatrix((MATRIX *)((u8 *)arg0 + 0x18), &sc);
    arg0->f38.x = (*(s16 *)(act + 0x1A0) + *(s16 *)(act + 0x1B8)) / 2;
    arg0->f38.y = (*(s16 *)(act + 0x1A2) + *(s16 *)(act + 0x1BA)) / 2;
    z = (*(s16 *)(act + 0x1A4) + *(s16 *)(act + 0x1BC)) / 2;
    arg0->f40 = 0x02808080;
    arg0->f38.z = z;
}

/* The matrix at 0x18 becomes the rotation of 0x400 about x (func_80112E80's rotation without the actor's matrix); the position is the halfwords
 * at 0x180..0x184 of the actor at slot 0 (x less 0x14), the colour 0x02808080. */
void func_80112F70(StgRec *arg0) {
    /* PS1-layout: the words at 0x18..0x34 of the record hold a MATRIX; the actor's halfword position at 0x180..0x184 */
    s32 *w = (s32 *)arg0;
    u8 *act = PS1_P(u8, D_800C4C6C[0]);
    s32 pad0[4]; /* unused locals: 0x10 bytes below ang and 0x48 above it in the original frame */
    SVECTOR ang;
    s32 pad1[18];
    w[6] = 0x1000;
    w[8] = 0x1000;
    w[10] = 0x1000;
    w[7] = 0;
    w[9] = 0;
    w[11] = 0;
    w[12] = 0;
    w[13] = 0;
    ang.vx = 0x400;
    ang.vy = 0;
    ang.vz = 0;
    RotMatrix(&ang, (MATRIX *)&w[6]);
    arg0->f38.x = *(u16 *)(act + 0x180) - 0x14;
    arg0->f38.y = *(u16 *)(act + 0x182);
    arg0->f38.z = *(u16 *)(act + 0x184);
    arg0->f40 = 0x02808080;
}

void func_80113010(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA10[arg0->f09])(arg0);
}

void func_8011304C(StgRec *arg0) {
}

void func_80113054(StgRec *arg0) {
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) {
        arg0->f38.y += 2;
    } else {
        arg0->f38.y -= 2;
    }
}

void func_8011308C(StgRec *arg0) {
    *(s32 *)&arg0->f44 = arg0->f38.y << 16; /* PS1-layout: f44 = 0 and f46 = y as one word */
    arg0->state++;
}

void func_801130A8(StgRec *arg0) {
    *(s32 *)&arg0->f44 += 0x1999A; /* PS1-layout: the 16.16 word at 0x44 (f44, f46) */
}

void func_801130C0(StgRec *arg0) {
    s32 y;

    PS1_FN(StgFn, D_8011CA20[arg0->state])(arg0);
    y = arg0->f46;
    arg0->f38.y = y;
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) {
        arg0->f38.y = y + 2;
    } else {
        arg0->f38.y = y - 2;
    }
}

void func_80113130(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA28[arg0->f09])(arg0);
}

void func_8011316C(StgRec *arg0) {
    /* PS1-layout: the words at 0x18..0x34 of the record */
    s32 *w = (s32 *)arg0;
    w[6] = 0x1000;
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    w[11] = 0;
    w[12] = 0;
    w[13] = 0;
}

void func_80113194(StgRec *arg0) {
    /* PS1-layout: the words at 0x18..0x34 of the record */
    s32 *w = (s32 *)arg0;
    w[6] = 0x1000;
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    w[11] = 0;
    w[12] = 0;
    w[13] = 0;
    arg0->f38.y = *(u16 *)(PS1_P(u8, D_800C4C6C[0]) + 0x1BA); /* PS1-layout: a halfword of the actor at slot 0 */
    arg0->state++;
}

extern u32 D_8011C9FC[]; /* by the actor's signed byte at 0xE: the address of a byte table indexed by the first byte of the linked object */

void func_801131D8(StgRec *arg0) {
    StgRec *a = PS1_P(StgRec, D_800C4C6C[0]);
    s8 k = a->f0E;
    u32 l = a->f98;
    s16 h = *(s16 *)((u8 *)a + 0x1BA); /* PS1-layout: a halfword of the actor */
    u8 d = *PS1_P(u8, D_8011C9FC[k] + *PS1_P(u8, l));
    if (!(arg0->f38.y < h - d)) {
        arg0->f38.y = h - d;
        if (rand() % 6 == 0) {
            func_80113E10(arg0);
        }
    }
}

extern u32 D_8011CA34[];

void func_80113280(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA34[arg0->state])(arg0);
}

extern u32 D_800C4C94; /* entry 3 of D_800C4C88: the address of a stage-object record */

void func_801132BC(StgRec *arg0) {
    *(u32 *)&arg0->f0C = 0; /* PS1-layout: f0C..f0F cleared as one word */
    arg0->state++;
    PS1_P(StgRec, D_800C4C94)->f09 = 1;
    PS1_P(StgRec, D_800C4C94)->state = 0;
}

void func_801132EC(StgRec *arg0) {
    s32 v = *(s32 *)&arg0->f0C; /* PS1-layout: f0C..f0F as one 16.16 word */
    v += -0x14000;
    if (v <= -0x320000) {
        arg0->state++;
        PS1_P(StgRec, D_800C4C94)->f09 = 0;
        PS1_P(StgRec, D_800C4C94)->state = 0;
    }
    *(s32 *)&arg0->f0C = v;
    arg0->f38.y = v >> 16;
}

void func_8011334C(StgRec *arg0) {
}

extern u32 D_8011CA3C[];

void func_80113354(StgRec *arg0) {
    u8 pad[16]; /* unused: the original reserves 16 bytes of frame */
    PS1_FN(StgFn, D_8011CA3C[arg0->state])(arg0);
}

void func_80113390(StgRec *arg0) {
    arg0->f0C = 0x12;
    *(s32 *)&arg0->f44 = arg0->f38.y << 16; /* PS1-layout: the word at 0x44 */
    arg0->state++;
}

void func_801133B4(StgRec *arg0) {
    s32 v = *(s32 *)&arg0->f44 + 0x14000; /* PS1-layout: the word at 0x44 */
    s32 r;
    *(s32 *)&arg0->f44 = v;
    arg0->f38.y = v >> 16;
    r = rand();
    if (r % 6 == 0) {
        func_80113E10(arg0);
    }
    if (arg0->f38.y > 0) {
        arg0->state++;
    }
}

void func_8011344C(StgRec *arg0) {
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) {
        arg0->f38.y = -2;
    } else {
        arg0->f38.y = 2;
    }
    arg0->f0C--;
    if (arg0->f0C == 0) {
        arg0->f38.y = 0;
        arg0->state++;
    }
}

void func_801134A0(StgRec *arg0) {
}

void func_801134A8(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA48[arg0->state])(arg0);
}

void func_801134E4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA58[arg0->f09])(arg0);
}

void func_80113520(StgRec *arg0) {
}

void func_80113528(StgRec *arg0) {
    *(s32 *)&arg0->f44 = arg0->f38.z << 16; /* PS1-layout: the word at 0x44 */
    arg0->state++;
}

void func_80113544(StgRec *arg0) {
    s32 v = *(s32 *)&arg0->f44; /* PS1-layout: the word at 0x44 */
    v += -0x28000;
    *(s32 *)&arg0->f44 = v;
    arg0->f38.z = v >> 16;
}

extern u32 D_8011CA68[];

void func_80113564(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA68[arg0->state])(arg0);
}

void func_801135A0(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA70[arg0->f09])(arg0);
}

void func_801135DC(StgRec *arg0) {
}

void func_801135E4(StgRec *arg0) {
    arg0->f0C = 0x12;
    *(s32 *)&arg0->f44 = 0; /* PS1-layout: the word at 0x44 */
    arg0->state++;
}

void func_80113C30(StgRec *arg0);
void func_80113C98(StgRec *arg0);

/* The word at 0x44 (16.16) grows by 0x14E80 per call and adds its high half to f38.y; once that is positive: func_80113C30, the scroll word
 * D_800BC744[0] moves by 0x100000 and state++; until then one call in four (rand() & 3) runs func_80113C98. */
void func_80113600(StgRec *arg0) {
    s32 v = *(s32 *)&arg0->f44; /* PS1-layout: the word at 0x44 */
    v += 0x14E80;
    *(s32 *)&arg0->f44 = v;
    arg0->f38.y += v >> 16;
    if (arg0->f38.y > 0) {
        func_80113C30(arg0);
        D_800BC744[0] += 0x100000;
        arg0->state++;
    } else {
        if ((rand() & 3) == 0) {
            func_80113C98(arg0);
        }
    }
}

void func_801136A4(StgRec *arg0) {
    D_800BC744[0] += 0xFFF00000;
    arg0->state++;
}

void func_801136D0(StgRec *arg0) {
    if (*(u16 *)MEMMAP_PTR(SCRATCHPAD(2)) & 1) {
        arg0->f38.y = -2;
    } else {
        arg0->f38.y = 2;
    }
    arg0->f0C--;
    if (arg0->f0C == 0) {
        arg0->f38.y = 0;
        arg0->state++;
    }
}

void func_80113724(StgRec *arg0) {
}

extern u32 D_8011CA78[];

void func_8011372C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA78[arg0->state])(arg0);
}

void func_80113768(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CA8C[arg0->f09])(arg0);
}

void func_801137A4(StgRec *arg0) {
    if (arg0->f0C != 0) {
        /* PS1-layout: the identity matrix words at 0x18..0x34 and the colour word at 0x40 of the record */
        s32 *w = (s32 *)arg0;
        w[6] = 0x1000;
        w[7] = 0;
        w[8] = 0x1000;
        w[9] = 0;
        w[10] = 0x1000;
        w[11] = 0;
        w[12] = 0;
        w[13] = 0;
        arg0->f40 = 0x808080;
        arg0->f0C = 0;
        arg0->f00 |= 6;
    }
}

void func_801137FC(StgRec *arg0) {
}

void func_80113804(StgRec *arg0) {
    arg0->f0E = 0;
    arg0->f0D = 0;
    arg0->state++;
}

/* Every third call (fD counts to 3) it takes two 8-byte entries (func_8002D22C with the word at 0x14, x and y) and fills their four (u, v) pairs
 * from the pair D_8011CA94[2 * f0E] of the base offsets; at the sixth round (f0E) it clears fD and goes on (state++). The round counter is
 * read as signed (the record's f0E is u8: lb here, and the `<< 1` index keeps gcc from spilling the repeated address). */
void func_8011381C(StgRec *arg0) {
    u8 *p;
    arg0->f0D++;
    if (arg0->f0D == 3) {
        arg0->f0D = 0;
        p = func_8002D22C(*(u32 *)&arg0->pos, 0x10001); /* PS1-layout: the word at 0x14 */
        p[0] = p[2] = D_8011CA94[(*(s8 *)&arg0->f0E) << 1] + 1;
        p[4] = p[6] = D_8011CA94[(*(s8 *)&arg0->f0E) << 1] + 0x1F;
        p[1] = D_8011CA95[(*(s8 *)&arg0->f0E) << 1] + 0x2F;
        p[3] = D_8011CA95[(*(s8 *)&arg0->f0E) << 1] + 0x10;
        p[5] = D_8011CA95[(*(s8 *)&arg0->f0E) << 1] + 0x3E;
        p[7] = D_8011CA95[(*(s8 *)&arg0->f0E) << 1] + 1;
        p = func_8002D22C(*(u32 *)&arg0->pos, 0x10000); /* PS1-layout: the word at 0x14 */
        p[0] = p[2] = D_8011CA94[(*(s8 *)&arg0->f0E) << 1] + 0x1F;
        p[4] = p[6] = D_8011CA94[(*(s8 *)&arg0->f0E) << 1] + 0x3E;
        p[1] = D_8011CA95[(*(s8 *)&arg0->f0E) << 1] + 0x3E;
        p[3] = D_8011CA95[(*(s8 *)&arg0->f0E) << 1] + 1;
        p[5] = D_8011CA95[(*(s8 *)&arg0->f0E) << 1] + 0x2F;
        p[7] = D_8011CA95[(*(s8 *)&arg0->f0E) << 1] + 0x10;
        (*(s8 *)&arg0->f0E)++;
        if ((*(s8 *)&arg0->f0E) == 6) {
            arg0->f0D = 0;
            arg0->state++;
        }
    }
}

void func_80113D64(StgRec *arg0);

/* A tick of the state family after func_8011381C: every seventh call (fD) it clears fD, state++ and moves the scroll word D_800BC744[0] by 0x100000;
 * f38.z goes down by 0x49 each call, and one call in four (rand() & 3) runs func_80113D64. */
void func_80113A6C(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0D == 7) {
        arg0->f0D = 0;
        arg0->state++;
        D_800BC744[0] += 0x100000;
    }
    arg0->f38.z -= 0x49;
    if ((rand() & 3) == 0) {
        func_80113D64(arg0);
    }
}

void func_80113B00(StgRec *arg0) {
    D_800BC744[0] += 0xFFF00000;
    arg0->state++;
}

void func_80113B2C(StgRec *arg0) {
    arg0->f0D++;
    if (arg0->f0D == 2) {
        arg0->state++;
    }
    arg0->f38.z += 0x20;
}

void func_80113B70(StgRec *arg0) {
}

void func_80113B78(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CAA0[arg0->state])(arg0);
}

void func_80113BB4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CAB8[arg0->f09])(arg0);
}

void func_80113BF0(StgRec *arg0) {
    StgRec *src = PS1_P(StgRec, D_800C4C88[arg0->f0C]);
    arg0->f38.x = src->f38.x;
    arg0->f38.y = src->f38.y;
    arg0->f38.z = src->f38.z;
}

/* Spawns a kind-1 effect (sub-kind 4) at the record's f38 x and z, y 0. */
void func_80113C30(StgRec *arg0) {
    StgFx *e;
    u16 x;
    e = (StgFx *)func_80031618();
    if (e != NULL) {
        e->kind = 1;
        e->f2 = 4;
        e->f3 = 0;
        e->f0C = 4;
        e->f0D = 0;
        x = arg0->f38.x;
        e->f1E = 0;
        e->f1C = x;
        e->f20 = arg0->f38.z;
        e->f08 = 0;
        e->f09 = 0;
    }
}

/* Spawns a kind-1 effect (sub-kind 3) beside the record: x is f38.x - 0x182 or + 0x182 by a random bit, y is f38.y + (rand() & 0x1FF) - 0xCF,
 * z is f38.z - 0x40 or + 0x40 by a random bit. The first rand() result is not used. */
void func_80113C98(StgRec *arg0) {
    StgFx *e;
    s32 x;
    s32 z;
    e = (StgFx *)func_80031618();
    if (e != NULL) {
        rand();
        e->kind = 1;
        e->f2 = 3;
        e->f3 = 0;
        e->f0C = 3;
        e->f0D = 0;
        e->f0F = 0;
        x = arg0->f38.x;
        if (rand() & 1) {
            e->f1C = x - 0x182;
        } else {
            e->f1C = x + 0x182;
        }
        e->f1E = (u16)arg0->f38.y + (rand() & 0x1FF) - 0xCF;
        z = arg0->f38.z;
        if (rand() & 1) {
            e->f20 = z - 0x40;
        } else {
            e->f20 = z + 0x40;
        }
        e->f08 = 0;
        e->f09 = 0;
    }
}

/* Spawns a kind-1 effect (sub-kind 3) beside the record: x is f38.x - 0x80 when a random bit is set, else f38.x + 0x80, y is f38.y - 0x20, z is f38.z.
 * The first rand() result is not used. */
void func_80113D64(StgRec *arg0) {
    StgFx *e;
    s32 x;
    e = (StgFx *)func_80031618();
    if (e != NULL) {
        rand();
        e->kind = 1;
        e->f2 = 3;
        e->f3 = 0;
        e->f0C = 3;
        e->f0D = 0;
        e->f0F = 0;
        x = arg0->f38.x;
        if (rand() & 1) {
            e->f1C = x - 0x80;
        } else {
            e->f1C = x + 0x80;
        }
        e->f1E = arg0->f38.y - 0x20;
        e->f20 = arg0->f38.z;
        e->f08 = 0;
        e->f09 = 0;
    }
}

/* Spawns a kind-1 effect (sub-kind 3) at the record's f38 position, x spread by a random byte (-0x7F..0x80). */
void func_80113E10(StgRec *arg0) {
    StgFx *e;
    e = (StgFx *)func_80031618();
    if (e != NULL) {
        e->kind = 1;
        e->f2 = 3;
        e->f3 = 0;
        e->f0C = 3;
        e->f0D = 0;
        e->f0F = 1;
        e->f1C = arg0->f38.x + (rand() & 0xFF) - 0x7F;
        e->f1E = arg0->f38.y;
        e->f20 = arg0->f38.z;
        e->f08 = 0;
        e->f09 = 0;
    }
}

void func_80113E9C(StgRec *arg0) {
}

void func_80113EA4(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CAC0[arg0->f03])(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80113EE0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80113F2C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80113FEC);

void func_80114148(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80114168);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80114170);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80114370);

extern u32 D_8011CB18[];

void func_80114424(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CB18[arg0->f08])(arg0);
}

/* A 16-byte row of the lists the table D_8011CC9C addresses: a tag byte (-1 ends the list) and a word at +8 (PS1-layout). */
typedef struct { s8 tag; u8 pad1[7]; u32 f8; u8 padC[4]; } StgRow;
PS1_LAYOUT(StgRow, 0x10);

extern u32 D_8011CC9C[];

void func_80114460(StgRec *arg0) {
    s16 i;
    StgRow *p;

    arg0->f08 = 1;
    arg0->f09 = 0;
    *(s16 *)&arg0->state = 0; /* PS1-layout: state and f0B as one halfword */
    for (i = 0; D_8011CC9C[i] != -1; i++) {
        if (D_8011CC9C[i] != 0) {
            p = PS1_P(StgRow, D_8011CC9C[i]);
            while (p->tag != -1) {
                p->f8 = 0;
                p++;
            }
        }
    }
}

/* A 0x10-byte entry of a stage object's table (PS1-layout; the dispatch of func_80114504 steps by 0x10 and passes it): the opcode and a byte, the offsets from
 * the record's position, then the extents, the state byte the handlers keep at +8 (func_801145F4 and func_8011466C read and set it through the byte pointer)
 * and seven bytes nothing here reads. */
typedef struct {
    u8 f0, f1;
    s8 ox, oy;
    u16 w, h;
    s8 state;
    u8 pad9[7];
} StgBoxEnt;
PS1_LAYOUT(StgBoxEnt, 0x10);

extern u32 D_8011CC9C[], D_8011CB24[];
typedef void StgOpFn(StgRec *, u8 *);

void func_80114504(StgRec *arg0) {
    u8 *p = PS1_P(u8, D_8011CC9C[D_800C1B61[0]]);
    u8 op;
    u8 *cur;

    arg0->f38.x = (s32)((u16)D_800B51C4[0] << 16) >> 25;
    arg0->f38.y = (s32)((u16)D_800B51C8[0] << 16) >> 25;
    op = *p;
    if (*(s8 *)p != -1) {
        do {
            cur = p;
            p += 0x10;
            PS1_FN(StgOpFn, D_8011CB24[(s8)op])(arg0, cur);
            op = *p;
            cur = p;
        } while (*(s8 *)p != -1);
    }
}

void func_801145D4(u8 *arg0) {
    func_80031A4C(arg0);
}

s32 func_801159F8(StgRec *, u8 *);
void func_8001D648(u32);

void func_801145F4(StgRec *arg0, u8 *arg1) {
    s8 st;

    if (func_8001DA58(0x610) == 0) {
        st = arg1[8];
        if (st < 2) {
            if (st >= 0) {
                if (func_801159F8(arg0, arg1) != 0) {
                    arg1[8] = 1;
                    func_8001D648(0);
                }
            }
        }
    }
}

s32 func_80053A08(s32, s32);
void func_8002EE90(s32, s32);
extern u32 D_80098A58;
extern u8 D_800B526D;

void func_8011466C(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x610) == 0) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                arg1[8] = 1;
                func_80053A08(0, (s8)arg1[1]);
                D_800B526D |= 0x40;
                func_8002EE90(0x27E, 1);
                arg0->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001D648(5);
                func_8001DA8C(0x610);
                D_800B526D &= 0xBF;
                func_8002EE90(0x27E, 2);
                arg0->f00 |= 1;
            }
            break;
        }
    }
}

void func_80114774(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x612) == 0) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                arg1[8] = 1;
                func_80053A08(0, (s8)arg1[1]);
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001D648(6);
                func_8001DA8C(0x612);
            }
            break;
        }
    }
}

void func_80114838(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x613) == 0) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                arg1[8] = 1;
                func_80053A08(0, (s8)arg1[1]);
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001DA8C(0x613);
            }
            break;
        }
    }
}

extern s16 D_800B5206[];
extern u8 D_800B51B0[];

void func_801148F4(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x614) == 0) {
        u8 *pl = D_800B51B0;
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                arg1[8] = 1;
                if (((D_800B5206[0] - 0x200) & 0xFFF) < 0x400) {
                    func_80053A08(0, (s8)arg1[1]);
                } else {
                    func_80053A08(0, (s8)arg1[1] + 1);
                }
                pl[0xBD] |= 0x40;
                func_8002EE90(0x27E, 1);
                arg0->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001DA8C(0x614);
                D_800B526D &= 0xBF;
                func_8002EE90(0x27E, 2);
                arg0->f00 |= 1;
            }
            break;
        }
    }
}

void func_80114A34(StgRec *arg0, u8 *arg1) {
    s8 st;

    if (func_8001DA58(0x615) == 0) {
        st = arg1[8];
        if (st < 2) {
            if (st >= 0) {
                if (func_801159F8(arg0, arg1) != 0) {
                    arg1[8] = 1;
                    func_8001D648(0xA);
                }
            }
        }
    }
}

extern u8 D_8009F108[];

void func_80114AAC(StgRec *arg0, u8 *arg1) {
    s32 i;
    u8 *t;

    if (func_8001DA58(0x60A) == 0) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                if (func_8001DA58(0x607) != 0) {
                    arg1[8] = 1;
                    *(u16 *)(arg1 + 0xC) = 0;
                    func_8001DA8C(0x615);
                    if (func_8001DA58(0x622) == 0) {
                        func_80053A08(0, (s8)arg1[1]);
                    }
                }
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000) || func_8001DA58(0x622) != 0) {
                /* PS1-layout: D_8009F108 is 16 slots of 0x3C0 bytes, the flags in byte 0 and the position at +0x14 */
                i = 0;
                t = D_8009F108;
                for (; i < 16; i++) {
                    if (t[0] & 1) {
                        u32 dx = ((s32)((u16)((StgRec *)t)->pos.x << 16) >> 25) - ((StgBoxEnt *)arg1)->ox;
                        u32 dy = ((s32)((u16)((StgRec *)t)->pos.z << 16) >> 25) - ((StgBoxEnt *)arg1)->oy;
                        if (dx < ((StgBoxEnt *)arg1)->w && dy < ((StgBoxEnt *)arg1)->h) {
                            break;
                        }
                    }
                    t += 0x3C0;
                }
                if (i == 16) {
                    arg1[8] = 2;
                    if (func_8001DA58(0x622) == 0) {
                        func_80053A08(0, (s8)arg1[1] + 1);
                    }
                    func_8001DA8C(0x61F);
                }
            }
            break;
        case 2:
            if (!(D_80098A58 & 0x08000000) || func_8001DA58(0x622) != 0) {
                arg1[8] = 3;
            }
            break;
        }
    }
}

void func_80114C88(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x616) == 0) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                arg1[8] = 1;
                func_80053A08(0, (s8)arg1[1]);
                D_800B526D |= 0x40;
                func_8002EE90(0x27E, 1);
                arg0->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001D648(0xE);
                func_8001DA8C(0x616);
                D_800B526D &= 0xBF;
                func_8002EE90(0x27E, 2);
                arg0->f00 |= 1;
            }
            break;
        }
    }
}

void func_80114D90(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x617) == 0) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                arg1[8] = 1;
                func_80053A08(0, (s8)arg1[1]);
                D_800B526D |= 0x40;
                func_8002EE90(0x27E, 1);
                arg0->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001D648(7);
                func_8001DA8C(0x617);
                D_800B526D &= 0xBF;
                func_8002EE90(0x27E, 2);
                arg0->f00 |= 1;
            }
            break;
        }
    }
}

void func_80114E98(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x618) == 0) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0 && D_800B51C6[0] == -0xC1) {
                s16 t = *(s16 *)(arg1 + 0xC);
                if (t >= 0x5A) {
                    arg1[8] = 1;
                    func_80053A08(0, (s8)arg1[1]);
                    D_800B526D |= 0x40;
                    func_8002EE90(0x27E, 1);
                    arg0->f00 |= 1;
                } else {
                    *(s16 *)(arg1 + 0xC) = t + 1;
                    return;
                }
            } else {
                *(s16 *)(arg1 + 0xC) = 0;
                return;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001D648(0x15);
                func_8001DA8C(0x618);
                D_800B526D &= 0xBF;
                func_8002EE90(0x27E, 2);
                arg0->f00 |= 1;
            }
            break;
        }
    }
}

void func_80114FE0(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x619) == 0) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                arg1[8] = 1;
                func_80053A08(0, (s8)arg1[1]);
                func_8001DA8C(0x618);
                func_8001DA8C(0x60B);
                D_800B526D |= 0x40;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001DA8C(0x619);
                D_800B526D &= 0xBF;
            }
            break;
        }
    }
}

s32 func_80048E6C(u8 *);

void func_801150CC(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x61A) == 0) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                arg1[8] = 1;
                D_800B526D |= 0x40;
                func_8002EE90(0x256, 1);
                arg0->f00 |= 1;
            }
            break;
        case 1:
            if (D_800B51C6[0] == func_80048E6C(D_800B51B0)) {
                arg1[8] = 2;
                func_80053A08(0, (s8)arg1[1]);
                return;
            }
            break;
        case 2:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001DA8C(0x61A);
                D_800B526D &= 0xBF;
                func_8002EE90(0x256, 2);
                arg0->f00 |= 1;
            }
            break;
        }
    }
}

void func_80115210(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x61B) == 0 && (func_8001DA58(0x608) == 0 || func_8001DA58(0x609) == 0)) {
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0) {
                arg1[8] = 1;
                func_80053A08(0, (s8)arg1[1]);
                D_800B526D |= 0x40;
                func_8002EE90(0x27E, 1);
                arg0->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001DA8C(0x61B);
                D_800B526D &= 0xBF;
                func_8002EE90(0x27E, 2);
                arg0->f00 |= 1;
            }
            break;
        }
    }
}

void func_80115330(StgRec *arg0, u8 *arg1) {
    if (func_8001DA58(0x622) == 0 && func_8001DA58(0x61C) == 0) {
        u8 *pl = D_800B51B0;
        switch ((s8)arg1[8]) {
        case 0:
            if (func_801159F8(arg0, arg1) != 0 && (func_8001DA58(0x608) == 0 || func_8001DA58(0x609) == 0)) {
                arg1[8] = 1;
                if (func_8001DA58(0x61B) != 0) {
                    func_80053A08(0, (s8)arg1[1]);
                } else {
                    func_80053A08(0, (s8)arg1[1] + 1);
                }
                pl[0xBD] |= 0x40;
                func_8002EE90(0x27E, 1);
                arg0->f00 |= 1;
            }
            break;
        case 1:
            if (!(D_80098A58 & 0x08000000)) {
                func_8001DA8C(0x61C);
                D_800B526D &= 0xBF;
                func_8002EE90(0x27E, 2);
                arg0->f00 |= 1;
            }
            break;
        }
    }
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115480);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801155A4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801156C8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115848);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_801159F8.c). The target copies arg0 to a2 and builds the result in v0;
 * this C (the early return, or the result variable, or a record pointer local) keeps arg0 in a0 and gives 7 or 20 differing lines, 4 bytes short (docs/hard.md). */
s32 func_801159F8(StgRec *arg0, u8 *arg1) {
    StgBoxEnt *e = (StgBoxEnt *)arg1;

    if ((u16)(arg0->f38.x - ((StgBoxEnt *)arg1)->ox) < ((StgBoxEnt *)arg1)->w) {
        return (u16)(arg0->f38.y - ((StgBoxEnt *)arg1)->oy) < ((StgBoxEnt *)arg1)->h;
    }
    return 0;
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801159F8);
#endif

extern u32 D_8011CCE4[];

void func_80115A4C(StgRec *arg0) {
    PS1_FN(StgFn, D_8011CCE4[arg0->f08])(arg0);
}

void func_80115A88(StgRec *arg0) {
    /* PS1-layout: the words at 0x18..0x30 and 0x44 of the record */
    s32 *w;
    s32 v;
    if (func_8001DA58(0x607U) != 0) {
        func_80031A4C((u8 *)arg0);
        return;
    }
    arg0->f00 |= 6;
    func_8002F9C4((u8 *)arg0, &arg0->f03);
    w = (s32 *)arg0;
    w[6] = 0x1000;
    w[7] = 0;
    w[8] = 0x1000;
    w[9] = 0;
    w[10] = 0x1000;
    arg0->f40 = 0x808080;
    if (arg0->f03 != 0) {
        arg0->f08 = 5;
    } else {
        arg0->f08 = 1;
        *(s16 *)&w[8] = 0;
        v = func_80048C60((s16 *)&arg0->f38);
        w[17] = v;
        w[11] = ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[v].node;
        w[12] = func_8003AC24(0x40500);
    }
    func_8001DCD0(0x607);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_80115B64.c). The target's last store is `lui at,%hi(D_8015C008)` /
 * `addu at,v0,at` / `sw`, the IDX node word of the record's entry with the symbol relocation; this C (the address as a constant, or the symbol with
 * `sym($reg)`) gives `addu at,at,v0` for the symbol (gas's expansion order) or no relocation for the constant: 1 or 2 differing lines (docs/hard.md). */
void func_80115B64(StgRec *arg0) {
    /* PS1-layout: the words at 0x30 and 0x44 of the record */
    s32 *w;
    if (func_8001DA58(0x607U) != 0) {
        arg0->f0B = 8;
        arg0->f08++;
        func_8001A050(0x119, &arg0->f38);
        w = (s32 *)arg0;
        ((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[w[17]].node = w[12];
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115B64);
#endif

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115BD8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115C4C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115CA4);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the functest (src/pc/functest/st00_func_80115D38.c). The target compares each difference with a limit held in a
 * register (`sltu`, the 0xAA one loaded just before its test); the C with the limit in a local keeps the first two and gives `sltiu 0xAB` for the third: 2 differing
 * lines, 4 bytes short (docs/hard.md). */
void func_80115D38(StgRec *arg0) {
    u32 lim = 0x78;
    if ((u32)(D_800B51C4[0] - arg0->f38.x + 0x3C) > lim || (u32)(D_800B51C8[0] - arg0->f38.z + 0x3C) > lim ||
        (u32)(D_800B51C6[0] - arg0->f38.y + 0xA) > 0xAA) {
        return;
    }
    func_8001DA8C(0x607);
    func_8001A050(0x11E, &arg0->f38);
    arg0->f0B = 0x10;
    arg0->f08++;
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115D38);
#endif

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115DF4);

void func_80115E34(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115E48);

void func_80115E50(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115E70);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80115EAC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801161D4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801164A8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80116658);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8011668C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80116750);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80116A08);

void func_80116A54(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_80116A68(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

void func_80116A7C(u8 *arg0) {
    func_80031A4C(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80116A9C);

void func_80116B28(StgRec *arg0) {
    arg0->f00 |= 2;
    arg0->f08++;
    func_80116A9C(arg0);
}

void func_80116B5C(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80116B7C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80116BB8);

/* An object-loop handler (D_8011A604[0], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80116D00(ObjHdr *h) {
    if (((StgRec *)h)->f03 == 1) {
        func_80116B7C((StgRec *)h);
        return;
    }
    if (((StgRec *)h)->f08 != 2) {
        func_80116BB8((StgRec *)h);
        return;
    }
    func_80031988((u8 *)h);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80116D60);

/* An effect pool slot's handler (D_8011A604[2], slot 0x64: main calls it through ObjCall): run the handler the byte at +3 selects from
 * D_8011CD68 (byte +0xD is 0) or the one the byte at +8 selects from D_8011CD60 (StgFxFn, on the slot viewed as a StgFx). */
void func_80116E68(ObjHdr *h) {
    if ((s8)((StgFx *)h)->f0D == 0) {
        PS1_FN(StgFxFn, D_8011CD68[((StgFx *)h)->f3])((StgFx *)h);
    } else {
        PS1_FN(StgFxFn, D_8011CD60[((StgFx *)h)->f08])((StgFx *)h);
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * stage-rung RAM compare (M7) is pending. Matching stopped at 34 differing lines (444 vs 448 bytes: the original adds the position before
 * the remainder is formed; not run through the permuter). */
/* Every fourth call (f0B counts them) spawns a kind-3 effect at the object's position (f1C/f1E/f20) spread by a random offset
 * per axis (-10..9, -19..18, -10..9), colour word by f0E == 7, and ages itself. */
void func_80116ED4(StgFx *a) {
    StgFx *e;
    if ((a->f0B & 3) == 0) {
        e = (StgFx *)func_80031618();
        e->kind = 3;
        e->f2 = 2;
        e->f0C = 2;
        e->f3 = 0;
        e->f0D = 1;
        e->f0E = a->f0E;
        e->f1C = a->f1C;
        e->f1E = a->f1E;
        e->f20 = a->f20;
        e->f1C = e->f1C - 10 + rand() % 20;
        e->f1E = e->f1E - 0x13 + (rand() >> 8) % 38;
        e->f20 = e->f20 - 10 + (rand() >> 4) % 20;
        if (e->f0E == 7) {
            e->f14 = 0x3D48000E;
        } else {
            e->f14 = 0x3D48002E;
        }
        e->f18 = 0x2E000000;
        e->f22 = 0xA0;
        e->f23 = 0x60;
        e->f24 = 3;
        e->f0B = 0x18;
    }
    a->f0B++;
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80116ED4);
#endif

/* Every eighth call (f0B counts them) spawns a kind-3 effect at the object's position with the colour word picked by f0E == 7 and
 * the table step D_8011CD74[f0E] in f18; after 0x10 calls it hands the object to func_80031988. */
void func_80117094(StgFx *a) {
    StgFx *e;
    s32 t;
    if ((a->f0B & 7) == 0) {
        e = (StgFx *)func_80031618();
        e->kind = 3;
        e->f2 = 2;
        e->f3 = 1;
        e->f0C = 2;
        e->f0D = 1;
        e->f0E = a->f0E;
        e->f1C = a->f1C;
        e->f20 = a->f20;
        e->f1E = a->f1E;
        if ((s8)e->f0E == 7) {
            e->f14 = 0x3C880006;
        } else {
            e->f14 = 0x3C880026;
        }
        t = D_8011CD74[(s8)e->f0E];
        e->f22 = 0x80;
        e->f24 = 1;
        e->f0B = 0x20;
        e->f28 = 0x100;
        e->f23 = 0;
        e->f18 = (t << 7) | 0x2E000000;
        e->f2C = (u16)e->f24 << 8;
    }
    a->f0B++;
    if (a->f0B > 0x10) {
        func_80031988((u8 *)a);
    }
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801171C4);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * stage-rung RAM compare (M7) is pending. Matching stopped at 41 differing lines (the original keeps the record pointer in a2 and loads
 * f28 twice; permuter best 735). */
/* The effect record's per-frame motion: kind 0 moves f18 by 16x the table step down while f0B is below 9 and by 8x up from 9 on,
 * kind 1 accelerates f28 into f2C and moves f18 and f24 along; f0B counts the ticks down and advances f08 at zero. The table index
 * f0E is a signed byte (lb), hence the casts. */
void func_801171CC(StgFx *a) {
    switch (a->f3) {
    case 0:
        if (a->f0B >= 9) {
            a->f18 += D_8011CD74[(s8)a->f0E] * 8;
        } else {
            a->f18 -= D_8011CD74[(s8)a->f0E] * 0x10;
        }
        break;
    case 1: {
        s32 t = a->f28;
        a->f28 -= 8;
        a->f2C += t;
        a->f18 -= D_8011CD74[(s8)a->f0E] * 4;
        a->f24 = a->f2C >> 8;
        break;
    }
    }
    a->f0B--;
    if (a->f0B == 0) {
        a->f08++;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801171CC);
#endif

void func_801172DC(StgFx *a) { /* D_8011CD60[1], called through StgFxFn */
    func_80031988((u8 *)a);
}

/* The effect dispatcher of another table pair: the handler D_8011CD9C[kind byte +3] (byte +0xD is 0) or D_8011CD94[byte +8]. */
void func_801172FC(StgFx *a) {
    if ((s8)a->f0D == 0) {
        PS1_FN(StgFxFn, D_8011CD9C[a->f3])(a);
    } else {
        PS1_FN(StgFxFn, D_8011CD94[a->f08])(a);
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand (every store, load width and branch; the NULL result of func_80031618 skips the
 * ageing, as in the asm); compiled by make pc-check; the stage-rung RAM compare (M7) is pending. Matching stopped at 18 differing lines
 * (the scheduling of the f14/f18/f23 stores around the second rand(); the permuter's best score was 340 of 690 in 10 minutes). */
/* Every fourth call (f09 counts them) spawns a kind-3 effect near the position (f1C/f1E/f20, x and z spread by a random -3..4, y
 * lowered by 0x30 or 0x18 by f0F), then, from the fifth call on, advances f08/f0D; f09 counts up. */
void func_80117368(StgFx *a) {
    StgFx *e;
    s32 r;
    if ((a->f09 & 3) == 0) {
        e = (StgFx *)func_80031618();
        if (e == NULL) {
            return;
        }
        e->kind = 3;
        e->f2 = 3;
        e->f0C = 3;
        e->f3 = 0;
        e->f0D = 1;
        e->f0E = 0;
        e->f1C = a->f1C + (rand() & 7) - 3;
        if (a->f0F == 0) {
            e->f1E = a->f1E + 0x30;
        } else {
            e->f1E = a->f1E + 0x18;
        }
        r = rand() & 7;
        e->f14 = 0x3D080026;
        e->f18 = 0x2C804040;
        e->f20 = a->f20 + r - 3;
        e->f23 = 0;
        e->f22 = D_8011CDA8[0];
        e->f24 = a->f0F == 0 ? 0x30 : 0x18;
        e->f08 = 0;
        e->f0A = 1;
    }
    if (a->f09 >= 4) {
        a->f08++;
        a->f0D++;
    }
    a->f09++;
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117368);
#endif

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801174BC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801174C4);

/* Lowers the effect by 6 (f1E), takes the byte f22 from the table D_8011CDA8 (u16 entries) at the index f0A, steps f0A and, when the
 * next entry is -1, advances f08. */
void func_801174CC(StgFx *a) {
    u16 *p;
    u16 v;
    u8 n;
    p = &D_8011CDA8[a->f0A];
    a->f1E += 6;
    v = *p;
    n = a->f0A + 1;
    a->f0A = n;
    a->f22 = v;
    if ((s16)D_8011CDA8[n] == -1) {
        a->f08++;
    }
}

void func_80117538(u8 *arg0) {
    func_80031988(arg0);
}

/* The effect dispatcher of a third table pair: the handler D_8011CDC0[kind byte +3] (byte +0xD is 0) or D_8011CDC4[byte +8]. */
void func_80117558(StgFx *a) {
    if ((s8)a->f0D == 0) {
        PS1_FN(StgFxFn, D_8011CDC0[a->f3])(a);
    } else {
        PS1_FN(StgFxFn, D_8011CDC4[a->f08])(a);
    }
}

void func_80117740(StgFx *a);

/* Every fourth call (f09 counts them) runs func_80117740 on the effect; from the fifth call on f08 and f0D are stepped too; f09 counts up. */
void func_801175C4(StgFx *a) {
    if ((a->f09 & 3) == 0) {
        func_80117740(a);
    }
    if (a->f09 >= 4) {
        a->f08++;
        a->f0D++;
    }
    a->f09++;
}

/* Steps the effect along the 4-byte rows of D_8011CDCC (row f0A: {f22, f1E step, duration, f24 step}): f20 moves by the signed byte f0E, f1E and
 * f24 by the row's steps, f22 is the row's; when the duration f09 runs out, f0A takes the next row, its duration is loaded and a duration of 0 advances f08. */
void func_80117640(StgFx *a) {
    u8 step;
    u8 left;
    s8 step24;
    step = D_8011CDCD[a->f0A * 4];
    a->f20 += (s8)a->f0E;
    a->f1E += (s8)step;
    a->f22 = D_8011CDCC[a->f0A * 4];
    step24 = (s8)D_8011CDCF[a->f0A * 4];
    a->f09--;
    left = a->f09;
    a->f24 += step24;
    if (left == 0) {
        a->f0A++;
        a->f09 = D_8011CDCE[a->f0A * 4];
        if (a->f09 == 0) {
            a->f08++;
        }
    }
}

void func_80117720(u8 *arg0) {
    func_80031988(arg0);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (src/pc/functest/st00_func_80117740.c); compiled by make pc-check. Matching
 * stopped at 2 differing lines (the sign shift of i / 12 is scheduled after the andi of the third rand() result; 15 min of the permuter, best
 * score 60 of 3500, or 15 with a register difference). */
/* Spawns up to 0x18 kind-3 effects (sub-kind 4) around the effect a: f20 is a's about 0x40 lower for the first 12 and about 0x40 higher for the
 * rest, f1C is a's moved by the slot ((i % 12) * 0x40) and a random 0x3F, f1E is a's; f22 and f09 start from the byte table D_8011CDCC. A
 * missing record (the pool is full) skips its slot without drawing any random number. */
void func_80117740(StgFx *a) {
    s16 i;
    StgFx *e;
    s32 r;
    for (i = 0; i < 0x18; i++) {
        e = (StgFx *)func_80031618();
        if (e == NULL) {
            continue;
        }
        e->kind = 3;
        e->f2 = 4;
        e->f0C = 4;
        e->f0D = 1;
        e->f3 = 0;
        if (i < 0xC) {
            s32 t1 = (rand() & 0xF) - 0x40;
            e->f20 = (u16)a->f20 + t1 - 7;
            r = -(rand() & 0xF) + 7;
        } else {
            s32 t2 = (rand() & 0xF) + 0x40;
            e->f20 = (u16)a->f20 + t2 - 7;
            r = (rand() & 7) + 8;
        }
        e->f0E = r;
        {
            s32 t3 = (rand() & 0x3F) - 0x180;
            s32 t4 = (s16)(i % 12) * 64 + 0x40;
            e->f1C = (u16)a->f1C + t4 + t3 - 0x1F;
        }
        e->f1E = a->f1E;
        e->f14 = 0x3D48002E;
        e->f18 = 0x2E403028;
        e->f22 = D_8011CDCC[0];
        e->f23 = 0;
        e->f24 = (rand() & 7) + 0x1D;
        e->f08 = 0;
        e->f09 = D_8011CDCC[2] + (rand() & 3);
        e->f0A = 0;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117740);
#endif

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117904);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117970);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117A94);

void func_80117B68(u8 *arg0) {
    func_80031988(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117B88);

void func_80117CCC(StgRec *arg0) {
    if (arg0->f08 == 0) {
        arg0->f00 |= 2;
        arg0->f08++;
    }
    func_80117B88(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117D14);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117D80);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117F94);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80117FF8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118050);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118190);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801181E4);

void func_80118264(StgRec *arg0) {
    if (arg0->f08 == 0) {
        arg0->f00 |= 2;
        arg0->f08++;
    }
    func_801181E4(arg0);
}

void func_801182AC(u8 *arg0) {
    /* PS1-layout: byte counter at +8 of an unidentified record */
    arg0[8]++;
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801182C0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801184B4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118518);

void func_80118520(StgRec *arg0) {
    if (arg0->f0D == 0) {
        func_80118518(arg0);
        return;
    }
    func_80118264(arg0);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118560);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_801185BC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118648);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8011877C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118814);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118960);

/* An object-loop handler (D_8011A604[9], slot 0x64): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_80118AA0(ObjHdr *h) {
    if (((StgRec *)h)->f0D == 0) {
        func_80118960((StgRec *)h);
        return;
    }
    func_80118814((StgRec *)h);
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118AE0);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118B1C);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118DAC);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118E10);

void func_80118EF4(StgFx *arg0) {
    if (arg0->f24 <= 0) {
        func_80031988((u8 *)arg0);
        return;
    }
    arg0->f24 -= 8;
    arg0->f18 -= arg0->f26;
}

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118F48);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118FB8);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_80118FF4);

INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text", func_8011917C);

/* An animation pool slot's handler (D_8011A644[3], slot 0x68, 0x24-byte slots: main calls it through ObjCall): run the handler the byte
 * at +8 selects from D_8011CF48 (StgAnimFn, on the slot viewed as a StgAnim). */
void func_80119398(ObjHdr *h) {
    PS1_FN(StgAnimFn, D_8011CF48[((StgAnim *)h)->f08])((StgAnim *)h);
}

void func_801193D4(StgAnim *a) {
    a->f1C = a->f20 = D_8011CF28[a->f03];
    a->fC = PS1_P(StgAnimCmd, a->f20)->dur;
    a->fD = 0;
    a->f18 = PS1_A(D_800AD168) + (PS1_P(StgAnimCmd, a->f1C)->lo + (PS1_P(StgAnimCmd, a->f1C)->hi << 8)) * 2;
    if (func_8011974C(a) != 0) {
        func_80031988((u8 *)a);
    }
    a->f08 = 1;
}

void func_80119470(StgAnim *a) {
    StgAnimCmd *c = PS1_P(StgAnimCmd, a->f20);
    a->fD++;
    if (a->fC < a->fD && func_8011974C(a) != 0) {
        func_80031988((u8 *)a);
    }
    if (a->f03 == 1 && c->lo == 0x70) {
        u32 t = D_8011CF2C;
        a->f08 = 2;
        a->f20 = t;
        a->f1C = t;
    }
    func_80119580(a);
}

void func_80119518(StgAnim *a) {
    a->fD++;
    if (a->fC < a->fD && func_8011974C(a) != 0) {
        func_80031988((u8 *)a);
    }
    func_80119580(a);
}

/* Fades the 16-colour palette at the entry's slot of the image table from the previous frame's colours to the current
 * frame's, by fD of fC ticks (per 5-bit channel); an entry without the fade flag copies the previous colours once. */
void func_80119580(StgAnim *a) {
    s32 pad[2]; /* an unused local: the original frame is 8 bytes larger */
    s32 base = D_8011CF38[a->f03 * 2];
    s32 i;
    if (D_8011CF3A[a->f03 * 2] != 0) {
        for (i = 0; i < 16; i++) {
            s32 t = a->fD;
            s32 p = PS1_P(u16, a->f14)[i];
            s32 q = PS1_P(u16, a->f18)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 n = a->fC;
            r += (((q & 0x1F) - r) * t) / n;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / n;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / n;
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((g << 5) | ~0x7FFF) | (bl << 10);
        }
        return;
    }
    if (a->fD == 0) {
        func_800176DC(PS1_P(u8, a->f14), D_800AD168 + base * 2, 1);
    }
}

s32 func_8011974C(StgAnim *a) {
    StgAnimCmd *c;
    c = PS1_P(StgAnimCmd, a->f20);
    a->f14 = a->f18;
    if (c->ctl < 0) {
        if (c->ctl == -1) {
            if (a->fC == a->fD) {
                return -1;
            }
        } else {
            a->f20 = a->f1C + (c->ctl & 0x7F) * 4;
        }
    } else {
        a->f20 = a->f20 + 4;
    }
    c = PS1_P(StgAnimCmd, a->f20);
    a->fC = c->dur;
    a->fD = 0;
    a->f18 = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

void func_80119800(StgAnim *a) {
    PS1_FN(StgAnimFn, D_8011D21C[a->f08])(a);
}

/* The sibling of func_801193D4 on the D_8011D10C scripts: set up the first frame, then func_80119B34, and func_800319F4 on a nonzero result. */
void func_8011983C(StgAnim *a) {
    a->f1C = a->f20 = D_8011D10C[a->f03];
    a->fC = PS1_P(StgAnimCmd, a->f20)->dur;
    a->fD = 0;
    a->f18 = PS1_A(D_800AD168) + (PS1_P(StgAnimCmd, a->f1C)->lo + (PS1_P(StgAnimCmd, a->f1C)->hi << 8)) * 2;
    if (func_80119B34(a) != 0) {
        func_800319F4((u8 *)a);
    }
    a->f08 = 1;
}

/* The sibling of func_80119518 on the D_8011D10C scripts: advance the tick, step the script when it is used up, then func_80119940. */
void func_801198D8(StgAnim *a) {
    a->fD++;
    if (a->fC < a->fD && func_80119B34(a) != 0) {
        func_800319F4((u8 *)a);
    }
    func_80119940(a);
}

/* The sibling of func_80119580 on the D_8011D10C scripts: the table entry is {u16 palette slot, u16 colour count, u16 fade flag}; with the flag
 * it fades that many colours from the previous frame's palette to the current one by fD of fC ticks, else it copies the previous
 * colours once (count / 16 words). */
void func_80119940(StgAnim *a) {
    s32 pad[4]; /* unused locals: the original frame is 0x10 bytes larger */
    s32 base = D_8011D178[a->f03 * 3];
    s32 fade = D_8011D17C[a->f03 * 3];
    s32 n = D_8011D17A[a->f03 * 3];
    if (fade != 0) {
        s32 i;
        for (i = 0; i < n; i++) {
            s32 t = a->fD;
            s32 p = PS1_P(u16, a->f14)[i];
            s32 q = PS1_P(u16, a->f18)[i];
            s32 r = p & 0x1F;
            s32 g = (p & 0x3E0) >> 5;
            s32 bl = (p & 0x7C00) >> 10;
            s32 d = a->fC;
            r += (((q & 0x1F) - r) * t) / d;
            g += (((((q & 0x3E0) >> 5)) - g) * t) / d;
            bl += (((((q & 0x7C00) >> 10)) - bl) * t) / d;
            *(u16 *)(D_800AD168 + (base + i) * 2) = r | ((g << 5) | ~0x7FFF) | (bl << 10);
        }
        return;
    }
    if (a->fD == 0) {
        func_800176DC(PS1_P(u8, a->f14), D_800AD168 + base * 2, n / 16);
    }
}

/* The sibling of func_8011974C: step to the next script entry (a negative ctl byte: -1 ends at fC == fD, else back to f1C + 4 * (ctl & 0x7F)). */
s32 func_80119B34(StgAnim *a) {
    StgAnimCmd *c;
    s32 pad; /* an unused local: the original frame is 8 bytes */
    u32 prev = a->f18;
    c = PS1_P(StgAnimCmd, a->f20);
    a->f14 = prev;
    if (c->ctl < 0) {
        if (c->ctl == -1) {
            if (a->fC == a->fD) {
                return -1;
            }
        } else {
            a->f20 = a->f1C + (c->ctl & 0x7F) * 4;
        }
    } else {
        a->f20 = a->f20 + 4;
    }
    c = PS1_P(StgAnimCmd, a->f20);
    a->fC = c->dur;
    a->fD = 0;
    a->f18 = PS1_A(D_800AD168) + (c->lo + (c->hi << 8)) * 2;
    return 0;
}

u8 *func_800317AC(s32 arg0);

/* Looks for a free slot from 0x1F down to 0 with func_800317AC (the first non-null result wins), marks it (byte 0 = 1, byte 2 = 0), then func_800319F4 on the argument. */
void func_80119BE8(u8 *arg0) {
    s32 i = 0x1F;
    u8 *p;

    do {
        p = func_800317AC(i);
        if (p != NULL) {
            p[0] = 1;
            p[2] = 0;
            break;
        }
    } while (--i >= 0);
    func_800319F4(arg0);
}
