#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "ovl/stgrec.h"
#include "objhdr.h"
#include "stgspawn.h"
#include "ovl/titlectl.h"
#include "scene.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "gamehelpers.h"

/* st01, the title screen's overlay. Every body below that is under NON_MATCHING is FUNCTIONAL: equivalence checked against the asm by
 * hand; compiled by `make pc-check` (the overlay is not part of `make nonmatching-check`, main only); the title-rung RAM compare (M7)
 * is pending. */

/* The display buffer's ordering-table entry the title's strips are linked into (0x78 of the buffer D_80098934 points at). */
typedef struct {
    u8 pad0[0x78];
    u32 ot;
} TitleDB;
PS1_LAYOUT(TitleDB, 0x7C);

extern u32 D_80100C88[], D_80100CC8[], D_80100CCC[], D_80100CD0[], D_80100CD4[], D_80100D58[];
extern u32 D_80100D5C[], D_80100D88[], D_80100DA4[], D_80100EF8[], D_80100F08[], D_80100F8C[], D_80101094[];
extern u32 D_80100DA8[], D_80100E20[]; /* 40-byte and 8-byte records, passed on by address */
extern u32 D_80100F1C[], D_80100F30[], D_80100F7C[];
extern s8 D_800C1B61[], D_800C356D[], D_800C1B92[];
/* The table at D_80164004 (outside this overlay's own data, loaded with the stage chunk): 8-byte entries of x, y, w, h and a
 * word; the original addresses each field as a symbol of its own. */
extern u8 D_80164004[], D_80164005[], D_80164006[], D_80164007[];
extern u8 D_80164008[]; /* a word per entry (PS1-layout) */
extern TitleCtl D_800989F8;
extern s16 D_80098A72;
extern u8 D_80098A8C, D_80098AA8, D_80098AA9, D_800A395C;
extern u8 D_800BBA90[]; /* the 0x264-byte record; its byte 0 and the halfword at +0xC are addressed through a register (array form) */
extern s16 D_800BBA9C[]; /* separate symbols inside the 0x264-byte record at D_800BBA90 (+0xC, +0x58, +0x90): the original addresses each on its own */
extern u16 D_800BBB20, D_800BBAE8;
extern u32 D_800BC7F0;
extern u32 D_80098934[];

void func_80013420(void);
void func_80012F78(void (*)(void));
void func_8001E6C0(s32, s32, s32);
s32 func_80042238(void *);
void func_80042314(void *);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8002EE90(s32, s32);
void func_8005DC10(s32);
void func_80039820(void);
void func_80031824(u8 *);
void func_8002F9C4(u8 *, u8 *);
void func_800322A8(StgRec *, s32, s32);
void func_800319F4(u8 *);

void func_80100400(TitleCtl *);
void func_8010045C(TitleCtl *);
void func_80100A70(StgRec *, s32, s32, u32);

void func_80100030(void) {
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x58)) = PS1_A(D_80100C88);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x5C)) = PS1_A(D_80100CC8);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x60)) = PS1_A(D_80100CCC);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x64)) = PS1_A(D_80100CD0);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x68)) = PS1_A(D_80100CD4);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x6C)) = PS1_A(D_80100D58);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * title-rung RAM compare (M7) is pending. */
/* Set up the title's draw parameters for the entry D_800C1B61 selects: a rectangle in scratchpad 0x40..0x47, the word of
 * its table entry at 0x48, 0x8015C000 at 0x4C and the table word at 0x50, then draw and run the follow-ups. */
void func_80100098(void) {
    s32 i = D_800C1B61[0];
    s32 o;
    s32 x, y, w, h;
    func_80022FD4(PS1_P(void, D_80100D5C[i]));
    o = D_800C1B61[0] * 8;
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
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x4C)) = STAGE_CLEAR_FIRST; /* the start of the work area memmap.h names for the stage clear */
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x48)) = *(u32 *)&D_80164008[o];
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x50)) = D_80100DA4[D_800C1B61[0]];
    func_8002EA50(PS1_P(void, D_80100D88[D_800C1B61[0]]), D_800C356D[0]);
    i = D_800C1B61[0];
    func_800371A0((u8 *)&D_80100E20[D_80100EF8[i] * 2], (u8 *)&D_80100DA8[i * 10]);
    func_8005DC10(0);
}
#else
INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100098);
#endif

/* Run the handler the current entry D_800C1B61 selects on the title controller. */
void func_801001EC(void) {
    PS1_FN(TitleFn, D_80100F08[D_800C1B61[0]])(&D_800989F8);
}

/* Controller state 0 starts a sound and moves to 1; state 1 waits for the vsync counter to be zero, plays sound 0x47 and
 * moves on. */
void func_8010022C(TitleCtl *c) {
    s32 st = c->state;
    if (st != 1) {
        if (st >= 2) {
            return;
        }
        if (st != 0) {
            return;
        }
        func_80017C30(8);
        c->state++;
    }
    if (D_80098A72 == 0) {
        func_8001DDE4(0x47);
        D_80098A8C = 0;
        c->state++;
    }
}

void func_801002BC(void) {}

void func_801002C4(void) {}

void func_801002CC(void) {}

void func_801002D4(void) {}

void func_801002DC(void) {}

/* The controller's per-frame callback (entry 1 of the record D_80100F7C): on its first frame it moves the sprite object into
 * state 1 and shifts two screen values; it only reads the counter f10 (advanced elsewhere): at 0x898 it sets a flag, and from 0x899 on it
 * ticks every third frame until the screen value reaches -11. */
void func_801002E4(TitleCtl *c) {
    StgRec *o;
    /* c->f10 is read again at each of its three tests (the stores between may alias it as far as cc1 knows): caching it in a local
     * changes 10 lines and shrinks the function from 284 to 272 bytes. */
    if (c->f10 == 0) {
        D_800BBA9C[0] = 0x82;
        D_800BBA90[0] &= 0xFD;
        D_800BBB20 -= 0x38;
        D_800BBAE8 -= 0x10;
        /* The object's address read as a word of the record (not the field c->obj): the original's load is not a struct access, which
         * is what keeps it below the two halfword stores (cc1 orders a scalar load after fixed-address stores; a field read as
         * c->obj moves above the second one and swaps v0/v1, 9 lines). */
        o = PS1_P(StgRec, *(u32 *)((u8 *)c + 0x24)); /* PS1-layout */
        o->f09 = 1;
        o->state = 0;
        c->f0C = 3;
    }
    if (c->f10 == 0x898) {
        D_800BBA90[0] |= 2;
    }
    if (c->f06 == 0 && c->f10 >= 0x899) {
        if (--c->f0C == 0) {
            c->f0C = 3;
            D_800BBA9C[0]--;
            if (D_800BBA9C[0] == -11) {
                c->f06++;
            }
        }
    }
}

void func_80100400(TitleCtl *c) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80100F30);
    c->cb = PS1_A(D_80100F7C);
    func_8001EAE8((u8 *)D_80100F1C);
}

/* Call the callback record's per-frame code (entry 1) unless the controller's f08 says there is none. */
void func_8010045C(TitleCtl *c) {
    if (c->f08 != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, c->cb)[1])(c);
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * title-rung RAM compare (M7) is pending. */
/* The controller's state machine, states 0..10 (6..9 do nothing). States 0..3 wait for the player's record and the CD, 4 sets the
 * callbacks up, 5 waits for the callback to finish or the sound to end, and 10 (also reached from 5) runs the per-frame code and,
 * once the vsync counter is zero, hands the game over to the main task loop. */
void func_8010049C(TitleCtl *c) {
    switch (c->state) {
    case 0:
        if (func_80042238(D_800B51B0) != 0) {
            func_8001E6C0(0, 0, 0);
            c->state++;
        }
        return;
    case 1:
        func_8001B33C();
        Cd_enqueue_4_id(0x2000001E);
        c->state++;
        return;
    case 2:
        if (func_8001D878() != 0) {
            c->f0C = 5;
            c->state++;
        }
        return;
    case 3:
        if (--c->f0C == 0) {
            c->state++;
        }
        return;
    case 4:
        func_80017C30(2);
        func_80100400(c);
        c->state++;
        /* fall through */
    case 5:
        if (D_80098A72 == 0) {
            if (PS1_P(u8, c->cb)[0] == 0xFF || func_8001DE84() != 0) {
                func_80017C30(10);
                c->state = 10;
            }
        }
        /* fall through */
    case 10:
        func_8010045C(c);
        func_8001EC0C();
        func_8001F070();
        if (c->state == 10 && D_80098A72 == 0) {
            func_8002EE90(0x56, 0x80);
            Cd_enqueue_2(0, 1, 0);
            func_80042314(D_800B51B0);
            D_800A395C = 1;
            func_80039820();
            D_800C1B92[0] &= 0x7F;
            c->f00 = 0;
            D_80098AA9 = 0;
            D_80098AA8++;
            func_80012F78(func_80013420);
        }
        return;
    default:
        return;
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_8010049C);
#endif

void func_801006A0(void) {}

/* The sprite object's slide animation (state f0A = 0..3): 0 starts it, 1 and 2 count f0C/f0D down and move pos.x / pos.y one
 * step each time they reach zero, 3 waits out f0C and then calls func_80031824. */
void func_801006A8(StgRec *o) {
    switch (o->state) {
    case 0:
        o->f0C = 4;
        o->f0D = 5;
        o->state++;
        break;
    case 1:
        if (--o->f0C <= 0) {
            o->f0C = 4;
            o->pos.x--;
        }
        if (--o->f0D <= 0) {
            o->pos.y++;
            o->f0D = 5;
            if (o->pos.y >= 0xDC) {
                o->state++;
            }
        }
        break;
    case 2:
        if (--o->f0C <= 0) {
            o->pos.x--;
            o->f0C = 4;
            if (o->pos.x < -0x121) {
                o->f0C = 0x1E;
                o->state++;
            }
        }
        break;
    case 3:
        if (--o->f0C <= 0) {
            func_80031824((u8 *)o);
        }
        break;
    }
}

/* The sprite object's per-frame update: on its first frame (f08 == 0) it initialises the object, then it runs the handler
 * f09 selects from the table at D_80100F8C. */
/* An object-loop handler (D_80100C88[10][71], slot 0x58): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_8010080C(ObjHdr *h) {
    if (((StgRec *)h)->f08 == 0) {
        func_8002F9C4((u8 *)h, 0);
        ((StgRec *)h)->f158 = 0x200020;
        *(u32 *)&((StgRec *)h)->f15C = 0x20; /* PS1-layout: f15C and f15E as one word, f15E is then set */
        ((StgRec *)h)->f15E = 0x4210;
        ((StgRec *)h)->f56 = 0x400;
        ((StgRec *)h)->f78 = 0;
        ((StgRec *)h)->f10 = 0;
        ((StgRec *)h)->f00 |= 2;
        ((StgRec *)h)->f08++;
    }
    PS1_FN(StgFn, D_80100F8C[((StgRec *)h)->f09])((StgRec *)h);
    func_800322A8((StgRec *)h, 0, 0);
}

/* An object-loop handler (D_80100CD4[32], slot 0x68): main calls it through ObjCall; the slot is viewed as a StgRec. */
void func_801008C0(ObjHdr *h) {
    PS1_FN(StgFn, D_80101094[((StgRec *)h)->f08])((StgRec *)h);
}

/* Start of the second part of the animation: clear f09/f0A/f0B, set pos.w to -0xBE (the first strip row) and advance f08. */
void func_801008FC(StgRec *o) {
    o->f09 = 0;
    o->state = 0;
    o->f0B = 0;
    o->pos.w = -0xBE;
    o->f08++;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * title-rung RAM compare (M7) is pending. */
/* Draw the strips of the title picture: 16 rows of a grey ramp up, 144 rows of a flat grey, 16 rows of the ramp down, each
 * a one-line quad through func_80100A70 at depth pos.w + row; every third frame pos.w moves one down, and at 0x400
 * func_800319F4 ends the object. */
void func_80100920(StgRec *o) {
    s32 i, c;
    s32 base = o->pos.w;
    for (i = 0; i < 0x10; i++) {
        c = i << 3;
        func_80100A70(o, 0x20 + i, base + i, (c << 16) | ((c << 8) | 0x02000000) | c);
    }
    for (i = 0; i < 0x90; i++) {
        func_80100A70(o, 0x30 + i, base + 0x10 + i, 0x02808080);
    }
    for (i = 0; i < 0x10; i++) {
        c = (0x10 - i) << 3;
        func_80100A70(o, 0xC0 + i, base + 0xA0 + i, (c << 16) | ((c << 8) | 0x02000000) | c);
    }
    o->f0B++;
    if (o->f0B >= 3) {
        o->f0B = 0;
        o->pos.w++;
    }
    if (o->pos.w >= 0x400) {
        func_800319F4((u8 *)o);
    }
}
#else
INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100920);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand; compiled by make pc-check (overlays are not in make nonmatching-check); the
 * title-rung RAM compare (M7) is pending. */
/* One textured, semi-transparent quad (POLY_FT4) two screen rows high, from x 0x20 to 0x11F, at screen row `row`, texture
 * page and v chosen by `depth` (0..0x3FF, anything else draws nothing), colour `color`; linked into entry 0x78 of the display buffer. */
void func_80100A70(StgRec *o, s32 row, s32 depth, u32 color) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    POLY_FT4 *p;
    if (depth < 0 || depth >= 0x400) {
        return;
    }
    p = PS1_P(POLY_FT4, *prim_ptr);
    *prim_ptr = PS1_A(p + 1);
    setlen(p, 9);
    *(u32 *)&p->r0 = color | 0x2C000000;
    p->clut = 0x7C00;
    p->tpage = (0x15 + (depth >> 8)) | 0x20;
    p->v3 = depth;
    p->v2 = depth;
    p->v1 = depth;
    p->v0 = depth;
    p->u3 = 0xFF;
    p->u1 = 0xFF;
    p->u2 = 0;
    p->u0 = 0;
    p->x2 = 0x20;
    p->x0 = 0x20;
    p->x3 = 0x11F;
    p->x1 = 0x11F;
    p->y1 = row;
    p->y0 = row;
    p->y3 = row + 1;
    p->y2 = row + 1;
    addPrim(&PS1_P(TitleDB, D_80098934[0])->ot, p);
}
#else
INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100A70);
#endif
