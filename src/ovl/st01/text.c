#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgpu.h"
#include "ovl/stgrec.h"

/* st01, the title screen's overlay. Every body below that is under NON_MATCHING is FUNCTIONAL: equivalence by the title-rung
 * RAM compare (M7); the overlay is not part of `make nonmatching-check` (main only), so its check is `make pc-check`. */

/* The title controller record at D_800989F8 (PS1-layout, partial): the state byte, the counters, a pointer to the sprite
 * object (a StgRec) and the pointer to the two-entry callback record. */
typedef struct {
    u8 f00;          /* 0x00 */
    u8 pad1[3];
    u8 state;        /* 0x04 */
    u8 pad5;
    u8 f06;          /* 0x06 */
    u8 pad7;
    u8 f08;          /* 0x08, 0xFF = no callback */
    u8 pad9[3];
    s32 f0C;         /* 0x0C */
    s32 f10;         /* 0x10 */
    u8 pad14[0x10];
    u32 obj;         /* 0x24, address of the sprite object (StgRec) */
    u8 pad28[0x7C];
    u32 cb;          /* 0xA4, address of D_80100F7C: {u8 first; pad; u32 per-frame code; ...} */
} TitleCtl;
PS1_LAYOUT(TitleCtl, 0xA8);

typedef void TitleFn(TitleCtl *);
typedef void TitleObjFn(StgRec *);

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
extern u8 D_800B51B0[];
extern u8 D_800BBA90;
extern s16 D_800BBA9C; /* separate symbols inside the 0x264-byte record at D_800BBA90 (+0xC, +0x58, +0x90): the original addresses each on its own */
extern u16 D_800BBB20, D_800BBAE8;
extern u32 D_800BC7F0;
extern u32 D_80098934[];

void func_80013420(void);
void func_80012F78(void (*)(void));
void func_80017C30(s32);
void func_8001DDE4(s32);
void func_8001E6C0(s32, s32, s32);
void func_8001EAE8(void *);
s32 func_80042238(void *);
void func_80042314(void *);
void func_8001B33C(void);
void Cd_enqueue_4_id(u32);
void Cd_enqueue_2(s32, s32, s32);
s32 func_8001D878(void);
s32 func_8001DE84(void);
void func_8001EC0C(void);
void func_8001F070(void);
void func_8002EE90(s32, s32);
void func_8002EA50(void *, s32);
void func_80022FD4(void *);
void func_800371A0(void *, void *);
void func_8005DC10(s32);
void func_80039820(void);
void func_80031824(u8 *);
void func_8002F9C4(StgRec *, s32);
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

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100098);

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

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002BC);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002C4);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002CC);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002D4);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002DC);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801002E4);

void func_80100400(TitleCtl *c) {
    func_8001E6C0(0, 0, 0);
    D_800BC7F0 = PS1_A(D_80100F30);
    c->cb = PS1_A(D_80100F7C);
    func_8001EAE8(D_80100F1C);
}

/* Call the callback record's per-frame code (entry 1) unless the controller's f08 says there is none. */
void func_8010045C(TitleCtl *c) {
    if (c->f08 != 0xFF) {
        PS1_FN(TitleFn, PS1_P(u32, c->cb)[1])(c);
    }
}

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_8010049C);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_801006A0);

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
void func_8010080C(StgRec *o) {
    if (o->f08 == 0) {
        func_8002F9C4(o, 0);
        o->f158 = 0x200020;
        *(u32 *)&o->f15C = 0x20; /* PS1-layout: f15C and f15E as one word, f15E is then set */
        o->f15E = 0x4210;
        o->f56 = 0x400;
        o->f78 = 0;
        o->f10 = 0;
        o->f00 |= 2;
        o->f08++;
    }
    PS1_FN(TitleObjFn, D_80100F8C[o->f09])(o);
    func_800322A8(o, 0, 0);
}

void func_801008C0(StgRec *o) {
    PS1_FN(TitleObjFn, D_80101094[o->f08])(o);
}

/* Start of the second part of the animation: clear f09/f0A/f0B, set pos.w to -0xBE (the first strip row) and advance f08. */
void func_801008FC(StgRec *o) {
    o->f09 = 0;
    o->state = 0;
    o->f0B = 0;
    o->pos.w = -0xBE;
    o->f08++;
}

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100920);

INCLUDE_ASM("asm/us/ovl/st01/nonmatchings/text", func_80100A70);