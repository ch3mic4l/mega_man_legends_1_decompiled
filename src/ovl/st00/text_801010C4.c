/* DATA-OK: code, not data. The hex literals are record field offsets, masks and flag values; the unit passed the hygiene check's 1024-literal limit as more of its
 * functions became C. */
#include "common.h"
#include "nearobj.h"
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
#include "plwork.h"
#include "stgreq_ids.h"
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
u8 *Model_table_entry(u32, u32);
extern u32 D_8011D10C[]; /* the second animation script table (Stg_anim_start) */
void func_800319F4(u8 *arg0);
s32 func_80119B34(StgAnim *);
void Stg_anim_palette_step(StgAnim *);
extern u16 D_8011D178[], D_8011D17A[], D_8011D17C[]; /* a table of {u16 palette slot, u16 colour count, u16 fade flag}, 6 bytes per script */
extern u8 D_800AD168[]; /* main's image-word table */
void func_80119580(StgAnim *);
void func_800176DC(void *, void *, s32);
extern u16 D_8011CF38[], D_8011CF3A[]; /* a table of {u16 palette slot, u16 fade flag}, 4 bytes per script */
s32 func_8011974C(StgAnim *);
typedef struct { u16 f0, f2, f4; } StgTrig; /* PS1-layout, 6 bytes */
PS1_LAYOUT(StgTrig, 6);
extern u8 D_800C4C48[]; /* main's scene record */
extern s32 D_800C4C64;
void func_8010C5D0(StgRec *, s32);
void func_8010C6B8(StgRec *);
extern s32 D_8011CD74[]; /* a table of s32 steps */
extern u8 D_80122424;
u8 *func_800316BC(void); /* main: the next free slot of the 16-slot pool of 0x24 bytes */
typedef struct { u8 kind; u8 pad1; u8 f2; u8 f3; u8 f4; u8 f5; } StgPoolSlot; /* PS1-layout, partial: the pool slot's first bytes */
PS1_LAYOUT(StgPoolSlot, 6); /* the view's extent, not the allocator's 0x24-byte stride */
extern u8 D_80122428, D_8012242C, D_80122430, D_80122434, D_80122438;
extern u32 D_8011C338[], D_8011C3A4[];
extern u32 D_80122470, D_80122474; /* stored addresses (u32 slots) */
void func_8010C820(StgRec *);
void func_80118960(StgRec *);
void func_80118814(StgRec *);
void func_80118518(StgRec *);
void func_80118264(StgRec *);
void func_801181E4(StgFx *);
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
extern s8 D_800C1B61[], D_800C356D[], Game_stage[];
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
extern s8 D_800C356C[], D_800C3570[];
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
void func_80100324(void);
void func_8010038C(void);
void func_80100598(void);
/* A semi-transparent full-screen tile (320 x 240 at 0,0, colour r, g, b) and a draw-mode packet (texture page t), both taken from
 * the primitive buffer (the pointer in scratchpad 0x70, 0x28 bytes for each) and put at the head of the display buffer's ordering table. */
void func_80100614(u8 r, u8 g, u8 b, u16 t);
void func_80100738(TitleCtl *c);
void func_801007F0(TitleCtl *c);
void func_8010086C(TitleCtl *c);
void func_8010089C(TitleCtl *c);
void func_801008A4(TitleCtl *c);
void func_801008D4(TitleCtl *c);
void func_80100920(TitleCtl *c);
extern s8 D_800A2D0B;
void func_801009B0(TitleCtl *c);
void func_80100A3C(TitleCtl *c);
void func_80100A70(TitleCtl *c);
void func_80100A94(TitleCtl *c);
void func_80100BE8(TitleCtl *c);
void func_80100C30(TitleCtl *c);
void func_80100D34(TitleCtl *c);
void func_80100D6C(TitleCtl *c);
void func_80100E9C(TitleCtl *c);
void func_80100ECC(TitleCtl *c);
/* Title controller state 5: sets up the 16 records of D_8011AE0C (each 0x14 bytes, a stored address per record from the table
 * at D_8011B377 for all but the first, colour 0x808080), colours the controller's three objects, makes the effect record the
 * controller keeps at 0x64 and points the callback record at D_8011B2E8. */
void func_80100EFC(TitleCtl *c);
void func_8010102C(TitleCtl *c);
/* The title controller's state machine, states 0..7 (the stage-0 title: the same shape as the title overlay's func_8010049C).
 * State 7 hands the game over: it sets the work bytes of main's D_800C3560 block, starts sound 0x604 and queues a CD request. In
 * states 6 and 7 the full-screen tile func_80100614 is drawn while D_80122428 is set. MATCHING (m7-swfix16; was FUNCTIONAL): the
 * player record is named in each state that uses it (a function-wide pointer lives in a saved register through every state), the
 * tile's colour bytes are unsigned, and state 7 stores D_800C356C first (the original loads its 2 before the other constants; the
 * scheduler puts the store after the halfwords). Measured in place with tools/diff.py func_801010C4 --unit st00/text_801010C4: the
 * FUNCTIONAL form, 43 differing lines, 668 vs 672 B; the player record per state, 17 lines, 680 B; the colour bytes unsigned, 7
 * lines (the 2 loaded late); a local for the 2, the same 7; D_800C3570 stored first, 12. */
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
void func_801010C4(TitleCtl *ctl) {
    switch (ctl->state) {
    case 0:
        if (D_80098A72 == 0) {
            ctl->state++;
        }
        return;
    case 1:
        if (func_80042238(D_800B51B0) != 0) {
            ((PL_WORK *)D_800B51B0)->f00 &= 0xFC;
            ctl->state++;
        }
        return;
    case 2:
        func_8001B33C();
        Cd_enqueue_4_id(0x20000003);
        ctl->state++;
        return;
    case 3:
        if (func_8001D878() != 0) {
            ctl->f0C = 0x37;
            ctl->state++;
        }
        return;
    case 4:
        if (--ctl->f0C == 0) {
            ctl->state++;
            func_80017C30(2);
        }
        return;
    case 5:
        func_80100EFC(ctl);
        ctl->state++;
        return;
    case 6:
        func_8010102C(ctl);
        func_8001EC0C();
        func_8001F070();
        if (D_80098A72 == 0) {
            if ((ctl->f09 == 0x13 && ctl->f10 == 0x2C) || func_8001DE84() != 0) {
                func_80017C30(10);
                ctl->state++;
            }
        }
        break;
    case 7:
        func_8010102C(ctl);
        func_8001EC0C();
        func_8001F070();
        if (D_80098A72 == 0) {
            D_800C356C[0] = 2;
            D_800C356F = 1;
            D_800C3560[0] = 0xB06;
            D_800C3562[0] = -1;
            D_800C3564[0] = -0x12E1;
            D_800C356E = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            D_800C3571[0] = 0xFF;
            D_800C3570[0] = 2;
            func_8001DCD0(0x604);
            ((PL_WORK *)D_800B51B0)->f00 |= 1;
            func_80042314(D_800B51B0);
            ctl->f00 = 0;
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
INCLUDE_ASM("asm/us/ovl/st00/nonmatchings/text_801010C4", func_801010C4);
#endif

/* Title controller: at its counter f10 == 0 the object gets f15E = 0x2108; at 0x14A the records f2C and obj2 get f0C = 1; at 0x1AE the
 * object takes f09 = 1 and state 0; at 0x1B8 its f0B = 1; at 0x1EF the records f2C and obj2 get f0C = 2; at 0x219 the object takes f09 = 2
 * and state 0. */
void func_80101364(TitleCtl *c) {
    StgRec *obj = PS1_P(StgRec, c->obj);
    /* unused frame slot shared with the sibling functions func_80112AC0, func_80112AF4, func_801174CC (in this unit): the same 8 B frame, registers saved at sp+none, unused local area sp+0..7 */
    s32 pad[2]; /* unused: the original frame is 8 bytes larger than the C needs */

    if (c->f10 == 0) {
        obj->f15E = 0x2108;
    }
    if (c->f10 == 0x14A) {
        StgRec *a = PS1_P(StgRec, c->f2C); /* both records are loaded (f2C first) before the stores, as in the original */
        StgRec *b = PS1_P(StgRec, c->obj2);

        b->f0C = 1;
        a->f0C = 1;
    }
    if (c->f10 == 0x1AE) {
        obj->f09 = 1;
        obj->state = 0;
    }
    if (c->f10 == 0x1B8) {
        obj->f0B = 1;
    }
    if (c->f10 == 0x1EF) {
        StgRec *a = PS1_P(StgRec, c->f2C); /* both records are loaded (f2C first) before the stores, as in the original */
        StgRec *b = PS1_P(StgRec, c->obj2);

        b->f0C = 2;
        a->f0C = 2;
    }
    if (c->f10 == 0x219) {
        obj->f09 = 2;
        obj->state = 0;
    }
}


/* Title controller: at its counter 0 the record f28 gets mask 0x02 set in f00 and the object takes f09 = 3 and state 0; at 0x82 the records
 * f2C and obj2 get f0C = 1. */
void func_8010141C(TitleCtl *c) {
    StgRec *a; /* both records are loaded (f2C first) before the stores, as in the original; direct stores change the load order */
    StgRec *b;

    if (c->f10 == 0) {
        /* c->obj is re-read for each store, as in the original; caching it shrinks the function (112 -> 100 bytes) */
        PS1_P(StgRec, c->f28)->f00 |= 2;
        PS1_P(StgRec, c->obj)->f09 = 3;
        PS1_P(StgRec, c->obj)->state = 0;
    }
    if (c->f10 == 0x82) {
        a = PS1_P(StgRec, c->f2C);
        b = PS1_P(StgRec, c->obj2);
        b->f0C = 1;
        a->f0C = 1;
    }
}


/* Title controller: at its counter 0 the object takes f09 = 4 and state 0. */
void func_8010148C(TitleCtl *c) {
    if (c->f10 == 0) {
        PS1_P(StgRec, c->obj)->f09 = 4; /* the field is re-read at each use, as in func_801014BC below */
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

/* Title controller: at its counter 0 the sprite object takes f09 = 5 and state 0. */
void func_801014BC(TitleCtl *c) {
    if (c->f10 == 0) {
        PS1_P(StgRec, c->obj)->f09 = 5; /* NEEDED: the field is re-read at each use (a local copy changes the codegen) */
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

/* Title controller: at its counter 0 the record f28 gets f1C = 0x01F40000, f20 = 0xE3FF0000, f24 = 0x01800000 and f15E = 0x4210. */
void func_801014EC(TitleCtl *c) {
    StgRec *child;

    if (c->f10 == 0) {
        child = PS1_P(StgRec, c->f28);
        child->f1C = 0x01F40000;
        child->f20 = 0xE3FF0000;
        child->f24 = 0x01800000;
        child->f15E = 0x4210;
    }
}

/* Title controller: at its counter 0 it calls func_80031618(); if the result is not 0 it stores kind = 1, f2 = 5, f0C = 5, f0E = 2,
 * f1C = 0x1F4, f1E = -0x1D50, f0D = 0 and f20 = 0xEC into it. */
void func_80101528(TitleCtl *c) {
    StgFx *fx;

    if (c->f10 == 0) {
        fx = (StgFx *)func_80031618();
        if (fx != 0) {
            fx->kind = 1;
            fx->f2 = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = 0x1F4;
            fx->f1E = -0x1D50;
            fx->f0D = 0;
            fx->f20 = 0xEC;
        }
    }
}


/* Title controller: at its counter 0 the object takes f09 = 6 and state 0. */
void func_80101598(TitleCtl *c) {
    if (c->f10 == 0) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->obj)->f09 = 6;
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

/* Title controller: at its counter 0 the object gets f56 = 0x800 and takes f09 = 7, state 0; at 0x2D the record f28 takes f09 = 1 and
 * state 0. */
void func_801015C8(TitleCtl *c) {
    StgRec *obj;

    if (c->f10 == 0) {
        obj = PS1_P(StgRec, c->obj);
        obj->f56 = 0x800;
        obj->f09 = 7;
        obj->state = 0;
    }
    if (c->f10 == 0x2D) {
        obj = PS1_P(StgRec, c->f28);
        obj->f09 = 1;
        obj->state = 0;
    }
}

void func_80101618(TitleCtl *arg0) {}

/* When the word f10 is 0: sets f09 to 8, the state byte to 0 and the word at +0x24 to 0xFC200000
 * on the object at obj, and f09 and the state byte to 0 on the object at f28. */
void func_80101620(TitleCtl *c) {
    StgRec *obj;

    if (c->f10 == 0) {
        obj = PS1_P(StgRec, c->obj);
        obj->f09 = 8;
        obj->state = 0;
        obj->f24 = 0xFC200000;
        obj = PS1_P(StgRec, c->f28);
        obj->f09 = 0;
        obj->state = 0;
    }
}

/* Empty body; does nothing. */
void func_80101660(TitleCtl *c) {

}

/* Empty body; does nothing. */
void func_80101668(TitleCtl *c) {

}

/* Empty body; does nothing. */
void func_80101670(TitleCtl *c) {

}

/* Empty body; does nothing. */
void func_80101678(void) {

}

/* Title controller: at its counter 0x1E the object takes f09 = 9 and state 0. */
void func_80101680(TitleCtl *c) {
    if (c->f10 == 0x1E) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->obj)->f09 = 9;
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

/* Title controller: at its counter 0 the third object takes f09 = 3, state 0 and a zero in the word at 0x24; at 0x3C it takes f09 = 0 and
 * state 0. */
void func_801016B0(TitleCtl *c) {
    StgRec *o = PS1_P(StgRec, c->f28);

    if (c->f10 == 0) { /* NEEDED: the field is re-read at each use (a local copy changes the codegen) */
        o->f09 = 3;
        o->state = 0;
        o->f24 = 0;
    }
    if (c->f10 == 0x3C) {
        o->f09 = 0;
        o->state = 0;
    }
}

void func_8011877C(StgPos *src, s16 ang_x, s16 ang_y);
/* Title controller: at its counter 0 calls func_8011877C twice with a position on the stack (0x260, -0x1D70, -0xF0 and 0x1D0, -0x1D70, -0xB0) and the
 * angles 0x250/0x50 and 0x250/0x8E0. */
void func_801016EC(TitleCtl *c) {
    StgPos pos;

    if (c->f10 == 0) {
        pos.x = 0x260;
        pos.y = -0x1D70;
        pos.z = -0xF0;
        func_8011877C(&pos, 0x250, 0x50);
        pos.x = 0x1D0;
        pos.y = -0x1D70;
        pos.z = -0xB0;
        func_8011877C(&pos, 0x250, 0x8E0);
    }
}

/* At its counter f10 == 0 the record whose address is in f24 gets f24 = 0xFC380000 and takes f09 = 0xA and state 0. */
void func_80101764(TitleCtl *c) {
    StgRec *arg0 = (StgRec *)c;
    StgRec *child = PS1_P(StgRec, arg0->f24);

    if (arg0->f10 == 0) {
        child->f24 = 0xFC380000;
        child->f09 = 0xA;
        child->state = 0;
    }
}

/* Empty body; does nothing. */
void func_8010178C(TitleCtl *c) {

}

/* Title controller: at its counter 0x3C the object takes f09 = 0xB and state 0; the record f34 gets mask 0x02 set in f00 and takes f09 = 1. */
void func_80101794(TitleCtl *c) {
    StgRec *t;

    if (c->f10 == 0x3C) {
        /* c->obj and c->f34 are re-read, as in the original; caching the pointer or reusing t for the last store shrinks the function (84 -> 76 bytes) */
        PS1_P(StgRec, c->obj)->f09 = 0xB;
        PS1_P(StgRec, c->obj)->state = 0;
        t = PS1_P(StgRec, c->f34);
        t->f00 |= 2;
        PS1_P(StgRec, c->f34)->f09 = 1;
    }
}

/* Title controller: at its counter 0 the word at 0x24 of the third object is set to 0xFE400000. */
void func_801017E8(TitleCtl *c) {
    if (c->f10 == 0) {
        PS1_P(StgRec, c->f28)->f24 = 0xFE400000;
    }
}

/* Title controller: at its counter 0 the record f28 takes f09 = 2 and state 0. */
void func_8010180C(TitleCtl *c) {
    if (c->f10 == 0) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->f28)->f09 = 2;
        PS1_P(StgRec, c->f28)->state = 0;
    }
}

/* Empty body; does nothing. */
void func_8010183C(TitleCtl *c) {

}

/* Title controller: at its counter 0 the third object takes f09 = 0 and state 0, and the object at 0x34 takes state 2. */
void func_80101844(TitleCtl *c) {
    if (c->f10 == 0) {
        PS1_P(StgRec, c->f28)->f09 = 0; /* NEEDED: the field is re-read at each use (a local copy changes the codegen) */
        PS1_P(StgRec, c->f28)->state = 0;
        PS1_P(StgRec, c->f34)->state = 2;
    }
}

/* Empty body; does nothing. */
void func_80101880(TitleCtl *c) {

}

extern u8 D_8011B388[0x12C];
extern u8 D_8011B4B4[];
extern u8 D_8011BA4C[];
u8 *func_8001EAE8(u8 *);

/* Calls func_8001E6C0(0, 0, 0), stores the address of D_8011B4B4 in D_800BC7F0, calls func_8001EAE8 for the 14 entries of 0x14 bytes
 * from D_8011B388, then stores the address of D_8011BA4C in the controller's callback field cb. */
void func_80101888(TitleCtl *c) {
    s32 i;
    u8 *p;

    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_8011B4B4);
    i = 0;
    p = D_8011B388;
    do {
        func_8001EAE8(p);
        i += 1;
        p += 0x14;
    } while (i < 0xE);
    c->cb = PS1_A(D_8011BA4C);
}


/* When the byte f08 is not 0xFF: calls the code address held in the word at +4 of the callback
 * record at cb, passing the controller. */
void func_8010190C(TitleCtl *c) {
    if (c->f08 != 0xFF) {
        /* the per-frame code address is word 1 of the callback record at c->cb */
        PS1_FN(TitleFn, *(u32 *)((u8 *)PS1_P(u8, c->cb) + 4) /* PS1-layout */)(c);
    }
}

/* State machine on the state byte, states 0..7 (an unknown state returns). 0 steps once D_80098A72
 * == 0; 1 steps once func_80042238 on the player record returns nonzero, clearing mask 0x03 of its
 * byte f00; 2 calls func_8001B33C and Cd_enqueue_4_id(0x20000002) and steps; 3 steps and sets f0C
 * to 0x1E once func_8001D878 returns nonzero; 4 counts f0C down and, at 0, calls func_80017C30(2)
 * and steps; 5 calls func_80101888 and steps. State 6 steps once D_80098A72 == 0 and
 * (func_8001DE84() != 0 or f08 == 0xFF), calling func_80017C30(10), and then falls into state 7,
 * which runs func_8010190C, func_8001EC0C and func_8001F070; if the state is 7 by then and
 * D_80098A72 == 0 it sets the D_800C3560 work block, calls func_8001DCD0(0x605), clears f00,
 * queues Cd_enqueue_2(0, 1, 0) and calls func_80042314 on the player record. */
void func_8010194C(TitleCtl *arg0) {
    switch (arg0->state) {
    case 0:
        if (D_80098A72 == 0) {
            arg0->state++;
        }
        return;
    case 1: {
        PL_WORK *pl = (PL_WORK *)D_800B51B0;

        if (func_80042238(D_800B51B0) != 0) {
            pl->f00 &= 0xFC;
            arg0->state++;
        }
        return;
    }
    case 2:
        func_8001B33C();
        Cd_enqueue_4_id(0x20000002);
        arg0->state++;
        return;
    case 3:
        if (func_8001D878() != 0) {
            arg0->f0C = 0x1E;
            arg0->state++;
        }
        return;
    case 4:
        if (--arg0->f0C == 0) {
            func_80017C30(2);
            arg0->state++;
        }
        return;
    case 5:
        func_80101888(arg0);
        arg0->state++;
        return;
    case 6:
        if (D_80098A72 == 0 && (func_8001DE84() != 0 || arg0->f08 == 0xFF)) {
            func_80017C30(10);
            arg0->state++;
        }
        /* fallthrough */
    case 7:
        func_8010190C(arg0);
        func_8001EC0C();
        func_8001F070();
        if (arg0->state == 7 && D_80098A72 == 0) {
            D_800C356C[0] = 2;
            D_800C356E = 2;
            D_800C356F = 0;
            D_800C3560[0] = 0;
            D_800C3562[0] = 0;
            D_800C3564[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            D_800C3571[0] = 0xFF;
            *(u8 *)D_800C3570 = 0xFF; /* u8 view: the plain s8 store loads -1 into a second register (12 differing lines) */
            func_8001DCD0(0x605);
            arg0->f00 = 0;
            Cd_enqueue_2(0, 1, 0);
            func_80042314(D_800B51B0);
        }
        break;
    default:
        return;
    }
}

/* Title controller: at its counter 0xF the record f28 takes f09 = 1 and state 0. */
void func_80101B6C(TitleCtl *c) {
    if (c->f10 == 0xF) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->f28)->f09 = 1;
        PS1_P(StgRec, c->f28)->state = 0;
    }
}

u8 *func_80116D60(u16 *pos, u8 a, u8 b, s16 n, u32 w, u8 flag);
extern u32 D_8012243C; /* address of an object (a StgRec) */
extern u32 D_80122440; /* address of an object (a StgRec) */
extern u32 D_80122444; /* address of an object (a StgRec) */
extern u32 D_80122448; /* address of an object (a StgRec) */
extern u32 D_8012244C; /* address of an object (a StgRec) */

/* A step of the title scene controller (frame counter f10). On frame 0 it resets the object whose address is in f28 (f09 = 3, state 0). On frames 0xE6, 0xF0, 0xF5 and
 * 0x104 it spawns an effect (func_80116D60, no owner, word -2) at a point offset from that object's position and keeps its address in D_8012243C..D_8012244C; frame 0xE6 spawns a
 * second one at a fixed point. */
void func_80101B9C(TitleCtl *ctl) {
    StgMove *target = PS1_P(StgMove, ctl->f28);
    /* kept as written: `base_x/y/z` as u32 or s32 changes 1 line each (the halfword zero-extension) */
    u16 base_x = target->pos.x;
    /* kept as written: as base_x */
    u16 base_y = target->pos.y;
    /* kept as written: as base_x */
    u16 base_z = target->pos.z;
    s16 at[3];

    if (ctl->f10 == 0) {
        PS1_P(StgRec, ctl->f28)->f09 = 3;
        PS1_P(StgRec, ctl->f28)->state = 0;
    }
    if (ctl->f10 == 0xE6) {
        at[0] = base_x - 0x40;
        at[1] = base_y - 0x174;
        at[2] = base_z + 0x58;
        D_8012243C = PS1_A(func_80116D60((u16 *)at, 1, 1, 0, -2, 0));
        at[0] = -0x15E;
        at[1] = -0x226;
        at[2] = -0x384;
        D_8012244C = PS1_A(func_80116D60((u16 *)at, 1, 1, 0, -2, 0));
    }
    if (ctl->f10 == 0xF0) {
        at[0] = base_x + 0x7E;
        at[1] = base_y - 0x180;
        at[2] = base_z + 0x28;
        D_80122440 = PS1_A(func_80116D60((u16 *)at, 1, 1, 0, -2, 0));
    }
    if (ctl->f10 == 0xF5) {
        at[0] = base_x + 0x38;
        at[1] = base_y - 0xE8;
        at[2] = base_z + 0x78;
        D_80122444 = PS1_A(func_80116D60((u16 *)at, 1, 1, 0, -2, 0));
    }
    if (ctl->f10 == 0x104) {
        at[0] = base_x - 0x28;
        at[1] = base_y - 0x128;
        at[2] = base_z + 0xC4;
        D_80122448 = PS1_A(func_80116D60((u16 *)at, 1, 1, 0, -2, 0));
    }
}

/* Empty body; does nothing. */
void func_80101D80(TitleCtl *c) {

}

/* Title controller: at its counter 0x23 the byte at offset 0x128 of the record f28 is set to 0xC. */
void func_80101D88(TitleCtl *c) {
    StgRec *arg0 = (StgRec *)c;

    if (arg0->f10 == 0x23) {
        *((u8 *)PS1_P(StgRec, arg0->f28) + 0x128) = 0xC; /* PS1-layout */
    }
}

/* Title controller: at its counter 0 the sprite object takes f09 = 1 and state 0. */
void func_80101DAC(TitleCtl *c) {
    if (c->f10 == 0) {
        PS1_P(StgRec, c->obj)->f09 = 1; /* NEEDED: the field is re-read at each use (a local copy changes the codegen) */
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

/* Empty body; does nothing. */
void func_80101DDC(TitleCtl *c) {

}

/* Title controller: at its counter 0 the records f28 and obj take f09 = 0 and state 0, and func_80031988 is called with each of the five
 * addresses D_8012243C..D_8012244C; at 0x3C it calls func_80031618() and, if the result is not 0, stores kind = 1, f2 = 5, f0C = 5, f0E = 2,
 * f1C = -0x100, f1E = -0x2D8, f0D = 0 and f20 = -0x370 into it. */
void func_80101DE4(TitleCtl *c) {
    StgFx *fx;

    if (c->f10 == 0) {
        /* c->f28 and c->obj are re-read for every store, as in the original; caching either pointer shrinks the function (268 -> 260 / 252 bytes) */
        PS1_P(StgRec, c->f28)->f09 = 0;
        PS1_P(StgRec, c->f28)->state = 0;
        PS1_P(StgRec, c->obj)->f09 = 0;
        PS1_P(StgRec, c->obj)->state = 0;
        func_80031988(PS1_P(u8, D_8012243C));
        func_80031988(PS1_P(u8, D_80122440));
        func_80031988(PS1_P(u8, D_80122444));
        func_80031988(PS1_P(u8, D_80122448));
        func_80031988(PS1_P(u8, D_8012244C));
    }
    if (c->f10 == 0x3C) {
        fx = (StgFx *)func_80031618();
        if (fx != 0) {
            fx->kind = 1;
            fx->f2 = 5;
            fx->f0C = 5;
            fx->f0E = 2;
            fx->f1C = -0x100;
            fx->f1E = -0x2D8;
            fx->f0D = 0;
            fx->f20 = -0x370;
        }
    }
}


void func_8002EE90(s32 a, s32 b);

/* Title controller: at its counter 0 the record f28 takes f09 = 2 and state 0, its byte at offset 0x128 is set to 0xD, and
 * func_8002EE90(0x40, 0x80) is called. */
void func_80101EF0(TitleCtl *c) {
    if (c->f10 == 0) {
        /* c->f28 is re-read for each store, as in the original; caching it in the condition shrinks the function (84 -> 72 bytes) */
        PS1_P(StgRec, c->f28)->f09 = 2;
        PS1_P(StgRec, c->f28)->state = 0;
        *((u8 *)PS1_P(StgRec, c->f28) + 0x128) = 0xD; /* PS1-layout */
        func_8002EE90(0x40, 0x80);
    }
}

/* Title controller: at its counter 0 the object takes f09 = 0 and state 0. */
void func_80101F44(TitleCtl *c) {
    if (c->f10 == 0) {
        /* the object pointer is read again for each store; a hoisted local loads it before the test */
        PS1_P(StgRec, c->obj)->f09 = 0;
        PS1_P(StgRec, c->obj)->state = 0;
    }
}

/* Empty body; does nothing. */
void func_80101F74(TitleCtl *c) {

}

extern s8 D_800C3588;
extern u8 D_8011BB14[0x28];
extern u8 D_8011BB3C[];
extern u8 D_8011BE44[];

/* Clears the low two bits of f00 in the record D_800B51B0, calls func_8001E6C0(0, 0, 0), stores the address of D_8011BB3C in D_800BC7F0,
 * sets D_800C3588 to 2, calls func_8001EAE8 for D_8011BB14 and D_8011BB14 + 0x14, stores the address of D_8011BE44 in the callback field
 * cb and clears f0B, f0A and f0C. */
void func_80101F7C(TitleCtl *c) {
    PL_WORK *pl = (PL_WORK *)D_800B51B0;
    /* unused frame slot shared with the sibling functions func_80104BE4, func_80106584, func_80107B48 (in this unit): the same 40 B frame, registers saved at sp+24/28/32, unused local area sp+16..23, sp+36..39 */
    s32 pad[2]; /* unused: the original frame is 8 bytes larger than the C needs */

    pl->f00 &= 0xFC;
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_8011BB3C);
    D_800C3588 = 2;
    func_8001EAE8(D_8011BB14);
    func_8001EAE8(D_8011BB14 + 0x14);
    c->cb = PS1_A(D_8011BE44);
    c->f0B = 0;
    c->f0A = 0;
    c->f0C = 0;
}


/* When the byte f08 is not 0xFF: calls the code address held in the word at +4 of the callback
 * record at cb, passing the controller. */
void func_80102018(TitleCtl *c) {
    if (c->f08 != 0xFF) {
        /* the per-frame code address is word 1 of the callback record at c->cb */
        PS1_FN(TitleFn, *(u32 *)((u8 *)PS1_P(u8, c->cb) + 4) /* PS1-layout */)(c);
    }
}

void func_8005D7C0(void);
void func_8005D9EC(void);

/* State machine on the state byte, states 0..6 (an unknown state returns). 0 calls func_8005D7C0
 * and steps once func_80042238 on the player record returns nonzero; 1 calls func_8001B33C and
 * Cd_enqueue_4_id(0x20000001) and steps; 2 steps and sets f0C to 0x1E once func_8001D878 returns
 * nonzero; 3 counts f0C down and steps at 0; 4 calls func_80101F7C, steps and falls into 5. State
 * 5 steps once D_80098A72 == 0 and (f08 == 0xFF or func_8001DE84() != 0), calling
 * func_80017C30(10), and falls into state 6, which runs func_80102018, func_8001EC0C and
 * func_8001F070; if the state is 6 by then and D_80098A72 == 0 it calls func_8005D9EC, sets the
 * D_800C3560 work block, calls func_8001DCD0(0x606), clears f00, queues Cd_enqueue_2(0, 1, 0),
 * sets mask 0x01 of the player's byte f00 and calls func_80042314 on the player record. */
void func_80102058(TitleCtl *arg0) {
    switch (arg0->state) {
    case 0:
        func_8005D7C0();
        if (func_80042238(D_800B51B0) != 0) {
            arg0->state++;
        }
        return;
    case 1:
        func_8001B33C();
        Cd_enqueue_4_id(0x20000001);
        arg0->state++;
        return;
    case 2:
        if (func_8001D878() != 0) {
            arg0->f0C = 0x1E;
            arg0->state++;
        }
        return;
    case 3:
        if (--arg0->f0C == 0) {
            arg0->state++;
        }
        return;
    case 4:
        func_80101F7C(arg0);
        arg0->state++;
        /* fallthrough */
    case 5:
        if (D_80098A72 == 0 && (arg0->f08 == 0xFF || func_8001DE84() != 0)) {
            func_80017C30(10);
            arg0->state++;
        }
        /* fallthrough */
    case 6:
        func_80102018(arg0);
        func_8001EC0C();
        func_8001F070();
        if (arg0->state == 6 && D_80098A72 == 0) {
            func_8005D9EC();
            D_800C356C[0] = 2;
            D_800C356F = 4;
            D_800C356E = 0;
            D_800C3560[0] = 0;
            D_800C3562[0] = 0;
            D_800C3564[0] = 0;
            D_800C356A[0] = 0;
            D_800C356D[0] = 0;
            D_800C3571[0] = 0xFF;
            *(u8 *)D_800C3570 = 0xFF; /* u8 view: the plain s8 store loads -1 into a second register (11 differing lines) */
            func_8001DCD0(0x606);
            arg0->f00 = 0;
            Cd_enqueue_2(0, 1, 0);
            ((PL_WORK *)D_800B51B0)->f00 |= 1;
            func_80042314(D_800B51B0);
        }
        break;
    default:
        return;
    }
}

typedef struct { s16 a, b, c, d; } P8; /* two words copied as one unit (lwl/lwr pairs in the asm), halfword aligned */
PS1_LAYOUT(P8, 8);
extern u32 D_8011BE9C[];

/* The per-frame wrapper of an actor slot whose group sits at +0x328 (PS1-layout; the twin of func_80104864 with the state handler row D_8011BE9C): remembers
 * the animation (byte +0xAC into +0xAD), copies the motion block (pos2 = pos, fix2 = fix, rot2 = rot), sets the colour word 0x4210 and a random halfword at
 * +0x32A, runs the handler, restarts the animation (func_800322A8) if it changed it or else steps it (func_80032488), runs func_8002C8CC with 0x30 and
 * 0x200 with record flag bit 2 and, with record flag bit 1 and group flag 4, copies the 8 bytes at +0x180 to +0x334 and starts the effect func_800341BC
 * on them. Clears the word +0x33C. */
void func_8010226C(ObjHdr *h) {
    StgRec *arg0 = (StgRec *)h;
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

extern u32 D_80098844[]; /* the stored address of a table; incomplete array (as in the main unit), absolute addressing */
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
    func_80036478(s + 0x24, PS1_P(u8, PS1_P(u32, D_80098844[0])[arg0->f02])[*(s16 *)(s + 6) * 16 + 0xF], -0x60); /* PS1-layout */
    *(u16 *)(s + 0x34) = 0;
    *(u16 *)(s + 0x36) = 0;
    *(u16 *)(s + 0x38) = 4;
    *(u16 *)(s + 0x3A) = *(u16 *)((u8 *)arg0 + 0x1A);
    *(u32 *)(s + 0x40) = 0;
    *(u16 *)(s + 0x44) = 0;
    *(u32 *)(s + 0x48) = 0;
    v = (PS1_P(u8, PS1_P(u32, D_80098844[0])[arg0->f02])[*(s16 *)(s + 6) * 16 + 8] << 4) * ((arg0->f0F & 0x7F) + 1); /* PS1-layout */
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
s32 func_80103FAC(StgRec *);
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

/* Calls func_80031824 with the record pointer. */
void func_80102864(StgRec *h) {
    u8 *arg0 = (u8 *)h;
    func_80031824(arg0);
}

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as func_80102AE0's): phase 0 takes +0xA = 1 (2 when bit 7 of +0x3 is set; the phase 1 code runs either way),
 * +0xAC = 0, the group's +0x4 = 0x1E and +0x8 = 0 and clears bit 7 of +0x3. Phase 1 counts the group's +0x4 down and sets group flag 1 when it goes below 0. Phase 2 sets group flag 0x20 and,
 * with bit 5 of +0x3 set, asks the scene flag numbered by +0x362 (Sce_flag_test), else tests the word +0x33C & 0xFFFFFF unless +0x80 is up to 0x31FFFF (then it counts as set); when set
 * the record goes to +0x9 = 3, +0xA = 0. */
void func_80102884(StgRec *rec) {
    u8 *group = (u8 *)rec + 0x328; /* PS1-layout */
    s32 trigger;
    u32 countdown;

    switch (rec->state) {
    case 0:
        rec->state = 1;
        if (rec->f03 & 0x80) {
            rec->state = 2;
        }
        rec->fAC = 0;
        *(s16 *)((u8 *)rec + 0x32C) = 0x1E; /* PS1-layout */
        *(s16 *)((u8 *)rec + 0x330) = 0; /* PS1-layout */
        rec->f03 &= 0x7F;
    case 1:
        countdown = *(u16 *)(group + 4) - 1; /* PS1-layout */
        *(u16 *)(group + 4) = countdown; /* PS1-layout */
        if ((s16)countdown < 0) {
            *(u16 *)group |= 1;
        }
        break;
    case 2:
        *(u16 *)group |= 0x20;
        if (rec->f03 & 0x20) {
            trigger = Sce_flag_test(*(u16 *)((u8 *)rec + 0x362)); /* PS1-layout */
        } else {
            if ((u32)rec->f80 <= 0x31FFFF) {
                goto set;
            }
            trigger = *(u32 *)((u8 *)rec + 0x33C) & 0xFFFFFF; /* PS1-layout */
        }
        if (trigger != 0) {
set:
            rec->f09 = 3;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout */
        }
        break;
    }
}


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

/* A state handler of an actor slot whose group sits at +0x328 (PS1-layout, as func_80103B58's; the byte +0xA is the phase, 0 sets +0xAC = 1 and the group's +0x8 = 0 and falls into 1).
 * Phase 1 plays sound 0xB0 when +0xA6 is 1, turns +0x56 by the constant +0x66, moves the record (func_8002FEA4), takes func_8004B414's result into the group's +0x48 and the height
 * +0x16 from func_80048E6C. A height more than 0x20 from +0x2E restores the motion block from its second copy and, like a +0x48 with bits 0xF00, sends the record to +0x9 = 1, +0xA = 0 and
 * +0xE = 4 (group flag 0x10 set) or 2; otherwise group flag 0x10 set also sets flag 1. */
void func_80102AE0(StgRec *rec) {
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
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout */
            if (*(u16 *)group & 0x10) {
                rec->f0E = 4;
            } else {
                rec->f0E = 2;
            }
        } else if (*(s32 *)(group + 0x48) & 0xF00) { /* PS1-layout; the arms of the height jump above and of these bits are two copies of the same stores, as the asm has them (not merged into one tail) */
            rec->f09 = 1;
            *(u16 *)((u8 *)rec + 0xA) = 0; /* PS1-layout */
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
