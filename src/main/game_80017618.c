#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libcd.h"
#include "psyq/libgpu.h"
#include "psyq/libsnd.h"
#include "psyq/libgte.h"
#include "stgqueue.h"
#include "stgspawn.h"
#include "stgscroll.h"
#include "scene.h"
#include "cdqueue.h"
#include "gamehelpers.h"
#include "sndseq.h"
#include "actorhelpers.h"
#include "plwork.h"
#include "stgreq_ids.h"
#include "ovl/titlectl.h"


INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017618);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017668);

/* Copies `count` words from `src` to `dst` (a do-while: at least one). */
void func_80017684(s32 *src, s32 *dst, s32 count) {
    do {
        *dst++ = *src++;
    } while (--count != 0);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_800176A4.c
 * (pc_functest: block counts and overlaps against the asm's loads and stores). Copies
 * `count` blocks of 16 bytes (a do-while: at least one block); no match found, docs/hard.md. */
void func_800176A4(void *src, void *dst, s32 count) {
    u32 *s = src;
    u32 *d = dst;
    u32 w0, w1, w2, w3;

    do {
        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
        w0 = s[0];
        w1 = s[1];
        w2 = s[2];
        w3 = s[3];
        d[0] = w0;
        d[1] = w1;
        d[2] = w2;
        d[3] = w3;
        s += 4;
        d += 4;
    } while (--count != 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800176A4);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_800176DC.c
 * (pc_functest: block counts and overlaps against the asm's loads and stores). Copies
 * `blocks` blocks of 32 bytes (a do-while: at least one block); no match found, docs/hard.md. */
void func_800176DC(void *src, void *dst, s32 blocks) {
    u32 *s = src;
    u32 *d = dst;
    u32 w0, w1, w2, w3, w4, w5, w6, w7;

    do {
        /* a block is read whole before it is stored: the original does, and the ranges may overlap */
        w0 = s[0];
        w1 = s[1];
        w2 = s[2];
        w3 = s[3];
        w4 = s[4];
        w5 = s[5];
        w6 = s[6];
        w7 = s[7];
        d[0] = w0;
        d[1] = w1;
        d[2] = w2;
        d[3] = w3;
        d[4] = w4;
        d[5] = w5;
        d[6] = w6;
        d[7] = w7;
        s += 8;
        d += 8;
    } while (--blocks != 0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800176DC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_80017734.c
 * (pc_functest: every page set, the inner loop's 16 blocks, the set cleared). Not
 * attempted for a match. Copies the image pages the loader marked in the bit set D_80098868 (bit n: page n of 0x200 bytes at D_800AD168)
 * 0x4000 bytes on, then clears the set. */
extern u32 D_80098868;
extern u8 D_800AD168[];

void func_80017734(void) {
    u32 mask = D_80098868;
    u8 *page = D_800AD168;
    s32 i;

    for (i = 0; i < 32; i++) {
        if (mask & 1) {
            func_800176DC(page, page + 0x4000, 0x10);
        }
        page += 0x200;
        mask >>= 1;
    }
    D_80098868 = 0;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017734);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_800177CC.c
 * (pc_functest: one word to 0x400 words, the region's ends, random ranges). Zeroes
 * the words from `first` up to and including `last`; no match found, docs/hard.md. */
void func_800177CC(void *first, void *last) {
    u32 *p = first;
    u32 *end = last;

    for (;;) {
        *p = 0;
        if (p == end) {
            break;
        }
        p++;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800177CC);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800177E0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800177F8);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017820);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001782C.c
 * (pc_functest: edge-value pairs, src == dst, every overlap).
 * Register allocation only (8 differing lines, permuter best 65). */
/* Clears in dst (64 words) every bit set in src. */
void func_8001782C(s32 *src, s32 *dst) {
    s32 *end = src + 0x40;
    s32 ones = -1;
    s32 a, b;

    do {
        a = *src;
        b = *dst;
        a = a & b;
        *dst = b & (a ^ ones);
        src++;
        dst++;
    } while (src != end);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001782C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017860);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001786C);

extern RECT D_80097A28, D_80097A30; /* the two destination rectangles */
extern u8 D_800B1168[]; /* the image data; the second rectangle's is 0x2000 bytes on */

/* Loads the image data at D_800B1168 into VRAM: the first block into the rectangle D_80097A28, the block 0x2000 bytes on into D_80097A30. */
void func_800178FC(void) {
    LoadImage(&D_80097A28, D_800B1168);
    LoadImage(&D_80097A30, D_800B1168 + 0x2000);
}

/* For each of the first 0x2000 halfwords of the image at D_800B1168 (0x4000 bytes): a nonzero one that is exactly 0x8000 becomes 0, the
 * others get bit 15 set. */
void func_80017944(void) {
    s32 i = 0x2000;
    s32 bit = 0x8000;
    u16 *p = (u16 *)D_800B1168;
    u16 v;

    do {
        v = *p;
        if (v != 0) {
            if (v == bit) {
                *p = 0;
            } else {
                *p = v | 0x8000;
            }
        }
        i++;
        p++;
    } while (i < 0x4000);
}

extern u8 D_800AD168[], D_80098B70[]; /* extents unknown; incomplete arrays preserve absolute addressing */

/* Copies three blocks with func_800176DC (count 8 each): D_800AD168 to D_80098B70, the block 0x100 on of each, and D_800AD168 + 0x1300 to D_80098B70 + 0x200. */
void func_80017994(void) {
    func_800176DC(D_800AD168, D_80098B70, 8);
    func_800176DC(D_800AD168 + 0x100, D_80098B70 + 0x100, 8);
    func_800176DC(D_800AD168 + 0x1300, D_80098B70 + 0x200, 8);
}

extern s16 D_800C1B70;       /* the fade level */
extern u16 D_8008F168[];     /* 16-bit (5-5-5, bit 15 the mask) colours, 256 per row; the darkened copy is 0x2000 colours further */
extern u8 D_80097A38[];      /* with D_80097A3A, two 4-byte entries (halfwords): x and y of a 128-colour run in D_8008F168 */
extern u8 D_80097A3A[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_800179FC.c
 * (pc_functest: every colour at both thresholds, the table stride, run 1 reading run 0's output).
 * Matching stopped at 53 differing lines (the original reloads the run offsets from D_80097A38/3A for each store and keeps two base
 * pointers; 284 vs 296 bytes). */
/* Writes the darkened copy of two 128-colour runs of the palette image D_8008F168 (at 0x2000 colours further): at fade levels 0x21..0x40
 * every 5-bit channel loses 8, at 0..0x20 it loses 0x12 (never below 0), above 0x40 the colours are copied unchanged. */
void func_800179FC(void) {
    s32 lvl = D_800C1B70;
    u32 j;
    u32 i;
    u16 *base = D_8008F168;
    u16 *dst = base + 0x2000;

    for (j = 0; j < 2; j++) {
        for (i = 0; i < 0x80; i++) {
            u16 p = base[(*(u16 *)(D_80097A3A + j * 4) << 8) + (i + *(u16 *)(D_80097A38 + j * 4))]; /* PS1-layout */
            s32 r = p & 0x1F;
            s32 g = (p >> 5) & 0x1F;
            s32 b = (p >> 10) & 0x1F;
            s32 m = p & 0x8000;

            if ((u32)lvl < 0x41) {
                if ((u32)lvl < 0x21) {
                    r -= 0x12;
                    g -= 0x12;
                    b -= 0x12;
                } else {
                    r -= 8;
                    g -= 8;
                    b -= 8;
                }
                if (r < 0) {
                    r = 0;
                }
                if (g < 0) {
                    g = 0;
                }
                if (b < 0) {
                    b = 0;
                }
                p = m | (b << 10) | (g << 5) | r;
            }
            dst[(*(u16 *)(D_80097A3A + j * 4) << 8) + (i + *(u16 *)(D_80097A38 + j * 4))] = p;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800179FC);
#endif

extern s16 D_80098A70; /* nonzero: the fade overlay is drawn */
extern u16 D_80098A76; /* its colour (one value for r, g and b) */
extern u32 D_80098934[]; /* the address of the buffer being filled */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_80017B24.c (pc_functest: the enable test on all 16 bits, the colour bytes, the buffer index 0..255, the OT link of the tile and the mode packet). */
/* Matching stopped at 12 differing lines (a swap of two registers, permuter best score 140; docs/hard.md). */
extern TILE D_80098A28[]; /* the two full-screen TILEs, one per display buffer */
extern DR_MODE D_80098A10[]; /* the two draw-mode packets before them */

typedef struct {
    u8 pad0[0x74];
    u32 ot1; /* 0x74: the second ordering-table entry of the buffer's eight-entry table */
} FadeDB;
PS1_LAYOUT(FadeDB, 0x78); /* the view's extent (up to the entry used), not the size of the display buffer */

/* Draw the fade overlay: set its colour and link the buffer's TILE and draw-mode packet into the buffer's table. */
void func_80017B24(void) {
    u8 buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));

    if (D_80098A70 != 0) {
        FadeDB *db = PS1_P(FadeDB, D_80098934[0]);

        D_80098A28[buf].r0 = D_80098A76;
        D_80098A28[buf].g0 = D_80098A76;
        D_80098A28[buf].b0 = D_80098A76;
        addPrim(&db->ot1, &D_80098A28[buf]);
        addPrim(&db->ot1, &D_80098A10[buf]);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017B24);
#endif

/* The head of the block at D_80098A68 (PS1-layout): the fade task's control record. The mode and the other fields are also reached by the
 * single-symbol names D_80098A69 .. D_80098A76 below; the record is the declared object so that an access through it has its extent. */
typedef struct {
    s8 kind; /* +0, the routine the task runs (D_80082140) / the request's mode */
    s8 mode; /* +1, the phase */
    u8 pad2[2];
    u8 b4;   /* +4, the stage-load steps' counter (D_80098A6C); func_80017C30 clears it with the three bytes after it as one word */
    u8 pad5[3];
    s16 h8;
    s16 hA;
    u16 hC;
    u16 hE;
} FadeCtl;
PS1_LAYOUT(FadeCtl, 0x10);
extern FadeCtl D_80098A68;

extern s8 D_80098A6A, D_80098A6B;
extern s8 D_80098A6C; /* the stage-load steps' counter: FadeCtl.b4, the low byte of the word func_80017C30 clears whole */
extern s16 D_80098A72;

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * jump table at the file's .rodata, so it cannot match yet (docs/rodata.md). */
extern u8 D_80098A69;
extern u16 D_80098A74;
extern s16 D_80097A44[]; /* the fade time for each group of eight requests */
extern u16 D_80097A48[]; /* the rate for each of the four requests of a group */
extern TILE D_80098A28[];
extern DR_MODE D_80098A10[];
void func_80012E10(s32 idx, void (*fn)(void));
void func_80017E94(void);

/* Starts a fade (when none is running: D_80098A72 is 0): request 0..15 are fades, mode 0 (0..3, 8..11) or mode 1 (5..7, 13..15), whose time
 * and rate come from the tables by request/8 and request&3 (4 and 12 are the default); 16..23 are mode 2 holds with a sub-mode D_80098A69
 * (16..18 give D_80098A6B the request minus 16); 19..23 select 1..5, anything else 0. Then builds the two full-screen TILEs and their draw
 * modes (semi-transparency rate 2 minus the mode's low bit) and starts the fade step func_80017E94 as task 2. */
void func_80017C30(u32 arg0) {
    s32 i;

    if (D_80098A72 != 0) {
        return;
    }
    switch (arg0) {
    case 0: case 1: case 2: case 3: case 8: case 9: case 10: case 11:
        D_80098A68.kind = 0;
        D_80098A72 = D_80097A44[arg0 >> 3];
        D_80098A74 = D_80097A48[arg0 & 3];
        break;
    case 5: case 6: case 7: case 13: case 14: case 15:
        D_80098A68.kind = 1;
        D_80098A72 = D_80097A44[arg0 >> 3];
        D_80098A74 = D_80097A48[arg0 & 3];
        break;
    case 16: case 17: case 18:
        D_80098A68.kind = 2;
        D_80098A6B = arg0 - 0x10;
        D_80098A69 = 0;
        D_80098A6A = 0;
        *(s32 *)&D_80098A68.b4 = 0; /* PS1-layout: the whole word at +4, through the record that holds it */
        D_80098A72 = -1;
        break;
    case 19: case 20: case 21: case 22: case 23:
        D_80098A68.kind = 2;
        D_80098A69 = arg0 - 18;
        D_80098A6A = 0;
        D_80098A6B = 0;
        *(s32 *)&D_80098A68.b4 = 0; /* PS1-layout: the whole word at +4, through the record that holds it */
        D_80098A72 = -1;
        break;
    default:
        D_80098A68.kind = 2;
        D_80098A69 = 0;
        D_80098A6A = 0;
        D_80098A6B = 0;
        *(s32 *)&D_80098A68.b4 = 0; /* PS1-layout: the whole word at +4, through the record that holds it */
        D_80098A72 = -1;
        break;
    }
    for (i = 0; i < 2; i++) {
        D_80098A28[i].tag.len = 3;
        D_80098A28[i].code = 0x62;
        D_80098A28[i].w = 0x140;
        D_80098A28[i].x0 = 0;
        D_80098A28[i].y0 = 0;
        D_80098A28[i].h = 0xF0;
        SetDrawMode(&D_80098A10[i], 0, 0, GetTPage(2, 2 - (D_80098A68.kind & 1), 0, 0) & 0xFFFF, NULL);
    }
    func_80012E10(2, func_80017E94);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017C30);
#endif

extern u32 D_80082140[]; /* code addresses of the routines the mode D_80098A68 selects */

/* Runs the routine D_80082140[kind] that the mode record D_80098A68 selects. */
void func_80017E94(void) {
    PS1_FN(ModeFn, D_80082140[D_80098A68.kind])();
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_80098A69;
void func_80012E98(s32 arg0);


/* The fade task (never returns): sets the fade colour D_80098A76 from the sign of the fade-in count, then yields every frame while it steps
 * the level hE by the rate hC: mode 0 down to 0, mode 1 up to 0xFF (each then loads the next rate from the scratchpad byte 1 and goes to mode 2),
 * mode 2 counts the rate down and, at 0, clears the busy flag h8 if hA is 1, clears hA and calls func_80012ECC. */
void func_80017ED0(void) {
    FadeCtl *c = &D_80098A68;

    if (c->hA > 0) {
        c->mode = 0;
        c->hE = 0xFF;
    } else {
        c->mode = 1;
        c->hE = 0;
    }
    c->b4 = 0;
    c->h8 = 1;
    for (;;) {
        switch (c->mode) {
        case 0:
            c->hE -= c->hC;
            if ((s16)c->hE <= 0) {
                c->hE = 0;
                c->mode = 2;
                c->hC = *(u8 *)MEMMAP_PTR(SCRATCHPAD(1));
            }
            break;
        case 1:
            c->hE += c->hC;
            if ((s16)c->hE >= 0x100) {
                c->hE = 0xFF;
                c->mode = 2;
                c->hC = *(u8 *)MEMMAP_PTR(SCRATCHPAD(1));
            }
            break;
        case 2:
            if ((s16)c->hC == 0) {
                if (c->hA == 1) {
                    c->h8 = 0;
                }
                c->hA = 0;
                func_80012ECC();
            } else {
                c->hC = (s16)c->hC - 1;
            }
            break;
        }
        func_80012E98(1);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017ED0);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Never
 * returns (a task entry). */
extern u32 D_800821BC[]; /* code addresses of the stage-load steps */
extern u8 D_800821E0[];  /* step numbers, four per phase D_80098A69, indexed by D_80098A6A */

/* The stage-load task (never returns): runs the step routine the tables name for the phase (D_80098A69) and step (D_80098A6A), then yields a frame. */
void func_80018050(void) {
    for (;;) {
        PS1_FN(ModeFn, D_800821BC[D_800821E0[(s8)D_80098A69 * 4 + D_80098A6A]])();
        func_80012E98(1);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80018050);
#endif

/* the stage-load steps func_800180D4 and Load_screen_begin_step (declared outside the NON_MATCHING block: Load_screen_begin_step is plain C) */
extern s32 D_80098810, D_80098824, D_80098864;
extern s16 D_800C0C4A, D_800C0C5E, D_800C0C66, D_800C0CDA, D_800C0CEE, D_800C0CF6;
extern s8 D_800C0C72, D_800C0C73, D_800C0C74, D_800C0D02, D_800C0D03, D_800C0D04;
void func_800196A0(void);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * jump table at the file's .rodata, so it cannot match yet (docs/rodata.md). */

/* Stage-load step 0 of the phase: once the frame's buffer byte (scratchpad 0) is nonzero it zeroes the two display buffers' drawing offsets
 * and flags, calls func_80053A30, sets the three flags D_80098810 / D_80098824 / D_80098864, builds the loading-screen primitives with
 * func_800196A0 and goes to sub-step 1; sub-step 1 returns to 0 and advances the step D_80098A6A. */
void func_800180D4(void) {
    switch (D_80098A6B) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) != 0) {
            D_800C0C66 = 0;
            D_800C0C5E = 0;
            D_800C0C4A = 0;
            D_800C0C74 = 0;
            D_800C0C73 = 0;
            D_800C0CF6 = 0;
            D_800C0CEE = 0;
            D_800C0CDA = 0;
            D_800C0D04 = 0;
            D_800C0D03 = 0;
            func_80053A30();
            D_80098810 = 1;
            D_80098824 = 1;
            D_80098864 = 1;
            D_80098A6B = (u8)D_80098A6B + 1;
            func_800196A0();
        }
        break;
    case 1:
        D_80098A6B = 0;
        D_80098A6A += 1;
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800180D4);
#endif

/* Loading-screen step (entry 7 of the step table D_800821BC, which the loading task func_80018050 runs once per frame): waits until the frame's buffer byte (scratchpad 0) is
 * non-zero, then clears the drawing offsets and clip flags of the two display records, calls func_80053A30 (closes the message windows), sets the three busy flags D_80098810,
 * D_80098824 and D_80098864, builds the loading screen's primitives (func_800196A0) and goes to sub-state 1; sub-state 1 returns to 0 and advances the step byte D_80098A6A.
 * No arguments, no result. The same code as entry 0, func_800180D4 (which keeps its name until it matches: the compiler makes a jump table for that copy only). The names of the
 * step, sub-step and phase bytes (D_80098A6A, D_80098A6B, D_80098A69) are not given: the same bytes are the state of the fade effect (func_80017C30) and the writers of D_80098A68
 * are not all traced.
 * Name source: behaviour (it starts a loading screen: the busy flags, the cleared display records and the screen's primitives). */
void Load_screen_begin_step(void) {
    switch (D_80098A6B) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) != 0) {
            D_800C0C66 = 0;
            D_800C0C5E = 0;
            D_800C0C4A = 0;
            D_800C0C74 = 0;
            D_800C0C73 = 0;
            D_800C0CF6 = 0;
            D_800C0CEE = 0;
            D_800C0CDA = 0;
            D_800C0D04 = 0;
            D_800C0D03 = 0;
            func_80053A30();
            D_80098810 = 1;
            D_80098824 = 1;
            D_80098864 = 1;
            D_80098A6B = (u8)D_80098A6B + 1;
            func_800196A0();
        }
        break;
    case 1:
        D_80098A6B = 0;
        D_80098A6A += 1;
        break;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * jump table at the file's .rodata, so it cannot match yet (docs/rodata.md). */
/* Stage-load step: waits for the buffer byte (scratchpad 0) to be 0 and the flags D_80098824 / D_80098864 to clear, then, with the byte
 * nonzero and D_80098824 clear, sets the two display buffers' drawing offsets (0x100) and flags, clears D_80098810 and goes to sub-step 1;
 * sub-step 1 clears D_80098810 and D_80098A72 and calls func_80012ECC (ends the fade task). */
void func_800182D4(void) {
    switch (D_80098A6B) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) == 0) {
            if (D_80098824 != 0) {
                D_80098824 = 0;
                D_80098864 = 0;
            }
        } else if (D_80098824 == 0) {
            D_800C0C66 = 0;
            D_800C0C5E = 0;
            D_800C0C4A = 0x100;
            D_800C0C74 = 1;
            D_800C0C72 = 0;
            D_800C0C73 = 1;
            D_800C0CF6 = 0x100;
            D_800C0CEE = 0x100;
            D_800C0CDA = 0;
            D_800C0D04 = 1;
            D_800C0D02 = 0;
            D_800C0D03 = 1;
            D_80098810 = 0;
            D_80098824 = 0;
            D_80098864 = 0;
            D_80098A6B += 1;
        }
        break;
    case 1:
        D_80098810 = 0;
        D_80098A72 = 0;
        func_80012ECC();
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800182D4);
#endif

/* Loading-screen step (entry 8 of the step table D_800821BC), the last one: it waits until the frame's buffer byte (scratchpad 0) is non-zero, resets the drawing offsets and
 * clip flags of the two display records (D_800C0C4A... and D_800C0CDA..., 0x100 wide, flags 1) and the busy flags, then (sub-state 1) clears the busy flag D_80098810 and the
 * fade's busy flag D_80098A72 and ends the loading task through func_80012ECC (the thread's end; it does not return to this step). No arguments, no result. Runs once per
 * frame while the loading task is in this step. The meaning of the flag D_80098824 is not traced (a flag the earlier steps set and this one waits to see clear).
 * Proposed name `Load_screen_end_step` (behaviour: resets the display records and ends the loading task); the rename waits for a match. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/func_8001840C.c (pc_functest: every sub-state byte, the buffer byte and the flag D_80098824 at their edges, the thread end observed through a recording double). Not matched: 15 differing lines at the best form (score 175; the permuter's best 145 after 12 minutes): the original's frame is 8 bytes larger and it computes the next sub-state early (docs/hard-ptrorder.md). */
/* Sub-state 0 waits for the frame's buffer byte (scratchpad 0) to turn nonzero, with D_80098824 cleared on the way (a
 * flag the earlier steps set), then resets the two display buffers' drawing offsets and clip rectangles (0x100 wide, flags 1), clears D_80098810 and D_80098824 and goes on;
 * sub-state 1 clears D_80098810 and the fade busy flag D_80098A72 and ends the task (func_80012ECC). */
void func_8001840C(void) {
    switch (D_80098A6B) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) == 0) {
            if (D_80098824 != 0) {
                D_80098824 = 0;
            }
            break;
        }
        if (D_80098824 == 0) {
            D_80098A6B += 1;
            D_800C0C66 = 0;
            D_800C0C5E = 0;
            D_800C0C4A = 0x100;
            D_800C0C74 = 1;
            D_800C0C72 = 0;
            D_800C0C73 = 1;
            D_800C0CF6 = 0x100;
            D_800C0CEE = 0x100;
            D_800C0CDA = 0;
            D_800C0D04 = 1;
            D_800C0D02 = 0;
            D_800C0D03 = 1;
            D_80098810 = 0;
            D_80098824 = 0;
        }
        break;
    case 1:
        D_80098810 = 0;
        D_80098A72 = 0;
        func_80012ECC();
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001840C);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80018534);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80018850);

extern POLY_G4 D_800991D8[][32]; /* per display buffer, the 32 quads of the ring */
extern DR_MODE D_80098160[];     /* the two buffers' draw-mode packets, then the two TILEs (full-screen, grey 8) */

typedef struct {
    u8 pad0[0x78];
    u32 ot2; /* 0x78: the third ordering-table entry of the buffer's eight-entry table */
} ShadeDB;
PS1_LAYOUT(ShadeDB, 0x7C); /* the view's extent (up to the entry used) */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Not
 * matched: about 120 differing lines at the best form of the match attempt (register allocation, the shared tail of sub-states 0 and 1),
 * docs/hard.md. */
typedef struct {
    s16 cos, sin;
} SinCos; /* the table D_80099AD8: 32 entries, angle k * 0x80 (a full turn is 0x1000), 4.12 fixed point */
PS1_LAYOUT(SinCos, 4); /* cos at +0, sin at +2 (the asm's `sh` pairs with a 4-byte stride) */
extern SinCos D_80099AD8[];

/* Stage-load step (a ModeFn; entry 4 of D_800821BC, step 1 of phase 2 in D_800821E0): a ring of 32 quads around the screen centre (0xA0,
 * 0x78), black at the inner edge and white at the outer, linked into the third ordering-table entry of the current buffer. Sub-state 0
 * (D_80098A6B) fills the cos/sin table, sets up both buffers' quads (POLY_G4, semi-transparent code 0x3A, inner colours 0, outer 0xFFFFFF)
 * and draw-mode packets, sets the counter (a byte of D_80098A6C) to 0x3C and goes on. Sub-state 1 puts the inner edge at four times the
 * counter pixels and the outer at 210, links the quads and counts the counter down; at 0 it sets it to 5 and advances the sub-state.
 * Sub-state 2 counts it down again, inner radius four times the counter, outer sixteen times it plus 16; at 0 it also sets the fade overlay
 * (D_80098A70 = 1, D_80098A76 = 0xFF), clears the mode D_80098A68 and the sub-state and advances the step D_80098A6A. */
void func_80018BB8(void) {
    s32 i;
    s32 j;
    s32 buf;
    s32 k; /* the buffer counter of sub-state 0, then the inner radius */
    s32 outer;
    s32 left;
    POLY_G4 *q;
    ShadeDB *db;

    switch (D_80098A6B) {
    case 0:
        for (i = 0; i < 32; i++) {
            D_80099AD8[i].cos = rcos(i << 7);
            D_80099AD8[i].sin = rsin(i << 7);
        }
        for (k = 0; k < 2; k++) {
            for (i = 0; i < 32; i++) {
                q = &D_800991D8[k][i];

                /* no link, 8 words, command 0x3A, inner colours 0, outer white (the original stores whole words) */
                q->tag.addr = 0;
                q->tag.len = 8;
                q->r0 = 0;
                q->g0 = 0;
                q->b0 = 0;
                q->code = 0x3A;
                q->r1 = 0;
                q->g1 = 0;
                q->b1 = 0;
                q->pad0 = 0;
                q->r2 = 0xFF;
                q->g2 = 0xFF;
                q->b2 = 0xFF;
                q->pad1 = 0;
                q->r3 = 0xFF;
                q->g3 = 0xFF;
                q->b3 = 0xFF;
                q->pad2 = 0;
            }
            SetDrawMode(&D_80098160[k], 1, 1, 0x140, NULL);
        }
        *(u8 *)&D_80098A6C = 0x3C;
        D_80098A6B = (u8)D_80098A6B + 1;
        break;
    case 1:
        db = PS1_P(ShadeDB, D_80098934[0]);
        k = *(s8 *)&D_80098A6C * 4;
        D_80098810 = 0;
        for (i = 0; i < 32; i++) {
            j = i + 1;
            buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
            q = &D_800991D8[buf][i];
            q->x0 = ((D_80099AD8[i].cos * k) >> 12) + 0xA0;
            q->y0 = ((D_80099AD8[i].sin * k) >> 12) + 0x78;
            q->x1 = ((D_80099AD8[j & 0x1F].cos * k) >> 12) + 0xA0;
            q->y1 = ((D_80099AD8[j & 0x1F].sin * k) >> 12) + 0x78;
            q->x2 = ((D_80099AD8[i].cos * 105) >> 11) + 0xA0;
            q->y2 = ((D_80099AD8[i].sin * 105) >> 11) + 0x78;
            q->x3 = ((D_80099AD8[j & 0x1F].cos * 105) >> 11) + 0xA0;
            q->y3 = ((D_80099AD8[j & 0x1F].sin * 105) >> 11) + 0x78;
            addPrim(&db->ot2, q);
        }
        db = PS1_P(ShadeDB, D_80098934[0]);
        addPrim(&db->ot2, &D_80098160[buf]);
        left = (u8)D_80098A6C - 1;
        *(u8 *)&D_80098A6C = left;
        if ((u8)left == 0) {
            *(u8 *)&D_80098A6C = 5;
            D_80098A6B = (u8)D_80098A6B + 1;
        }
        break;
    case 2:
        left = (u8)D_80098A6C - 1;
        *(u8 *)&D_80098A6C = left;
        left = (s8)left;
        k = left * 4;
        if (left == 0) {
            D_80098A70 = 1;
            D_80098A68.kind = 0;
            D_80098A6B = 0;
            D_80098A76 = 0xFF;
            D_80098A6A = (u8)D_80098A6A + 1;
        }
        outer = left * 16 + 0x10;
        db = PS1_P(ShadeDB, D_80098934[0]);
        for (i = 0; i < 32; i++) {
            j = i + 1;
            buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
            q = &D_800991D8[buf][i];
            q->x0 = ((D_80099AD8[i].cos * k) >> 12) + 0xA0;
            q->y0 = ((D_80099AD8[i].sin * k) >> 12) + 0x78;
            q->x1 = ((D_80099AD8[j & 0x1F].cos * k) >> 12) + 0xA0;
            q->y1 = ((D_80099AD8[j & 0x1F].sin * k) >> 12) + 0x78;
            q->x2 = ((D_80099AD8[i].cos * outer) >> 12) + 0xA0;
            q->y2 = ((D_80099AD8[i].sin * outer) >> 12) + 0x78;
            q->x3 = ((D_80099AD8[j & 0x1F].cos * outer) >> 12) + 0xA0;
            q->y3 = ((D_80099AD8[j & 0x1F].sin * outer) >> 12) + 0x78;
            addPrim(&db->ot2, q);
        }
        db = PS1_P(ShadeDB, D_80098934[0]);
        addPrim(&db->ot2, &D_80098160[buf]);
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80018BB8);
#endif

/* Loading-screen step (entry 5 of the step table D_800821BC that the loading task func_80018050 runs): two grey bands close over the picture, one from the top and one
 * from the bottom edge of the screen, and when they meet the fade overlay is switched on and the task goes to its next step. No arguments, no result.
 * Runs once per frame while the loading task is in this step; the sub-step byte D_80098A6B says which half (0: set up, 1: animate). It reads the frame's buffer byte at
 * scratchpad 0 and the drawing environment D_80098934[0], and writes the four POLY_G4 bands per buffer (D_800991D8), the draw-mode packets D_80098160 and the counter
 * D_80098A6C (0x3C frames). What the loading task's phase and step bytes (D_80098A69, D_80098A6A) mean outside this task is not traced, so those keep their D_ names.
 * Proposed name `Load_screen_bands_close` (behaviour: the two bands' edges move 3 rows per frame towards the middle for 60 frames); the rename waits for a match. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/func_80019210.c (pc_functest: every sub-state byte, the counter edges and its whole range, both buffers, the entry's link and length edges, KSEG0 and KSEG1 display buffer). Not matched: 27 differing lines at the best form (score 160; the permuter's best 90 after 37 minutes): a register swap between the display buffer pointer and the ring offset (docs/hard-ptrorder.md). */
/* Sub-state 0 sets up two POLY_G4 per buffer in the ring D_800991D8 (semi-transparent 0x3A, black above, grey 0x30 below) and both draw-mode packets and sets the counter
 * D_80098A6C to 0x3C. Sub-state 1 puts the upper band's lower edge (buf_or_edge: the buffer number in sub-state 0, the edge's y in sub-state 1) at 3 * (0x3C - counter) and
 * the lower band's upper edge at 240 minus that, links both and the mode packet into the third ordering-table entry, and counts the counter down; at 0 it turns the fade overlay
 * on (D_80098A70, colour 0xFF), clears the mode and advances the step. */
void func_80019210(void) {
    POLY_G4 *band_alias;
    s32 buf_or_edge;
    s32 band_no;
    POLY_G4 *band_lower;
    s32 disp_buf;
    POLY_G4 *band;
    ShadeDB *shade_db;

    switch (D_80098A6B) {
    case 0:
        for (buf_or_edge = 0; buf_or_edge < 2; buf_or_edge++) {
            for (band_no = 0; band_no < 2; band_no++) {
                band = &D_800991D8[buf_or_edge][band_no];
                ((u32 *)band)[0] = 0x08000000;
                ((u32 *)band)[1] = 0x3A000000;
                band_alias = band;
                ((u32 *)band_alias)[3] = 0;
                ((u32 *)band_alias)[5] = 0x303030;
                ((u32 *)band_alias)[7] = 0x303030;
            }
            SetDrawMode(&D_80098160[buf_or_edge], 1, 1, 0x140, NULL);
        }
        D_80098A6C = 0x3C;
        D_80098A6B = (u8)D_80098A6B + 1;
        break;
    case 1:
        shade_db = PS1_P(ShadeDB, D_80098934[0]);
        disp_buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
        D_80098810 = 0;
        buf_or_edge = (0x3C - D_80098A6C) * 3;
        band_lower = &D_800991D8[disp_buf][0];
        band = band_lower;
        band->x0 = 0;
        band->y0 = buf_or_edge;
        band->x1 = 0x140;
        band->y1 = buf_or_edge;
        band->x2 = 0;
        band->y2 = 0;
        band->x3 = 0x140;
        band->y3 = 0;
        addPrim(&shade_db->ot2, band);
        band_lower = &D_800991D8[disp_buf][1];
        band_lower->y1 = band_lower->y0 = 0xF0 - buf_or_edge;
        band_lower->x0 = 0;
        band_lower->x1 = 0x140;
        band_lower->x2 = 0;
        band_lower->y3 = band_lower->y2 = 0xF0;
        band_lower->x3 = 0x140;
        addPrim(&shade_db->ot2, band_lower);
        addPrim(&shade_db->ot2, &D_80098160[disp_buf]);
        D_80098A6C = *(u8 *)&D_80098A6C - (disp_buf = 1);
        if (D_80098A6C == 0) {
            D_80098A70 = 1;
            D_80098A68.kind = 0;
            D_80098A6B = 0;
            D_80098A76 = 0xFF;
            D_80098A6A = (u8)D_80098A6A + 1;
        }
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019210);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. A
 * jump table at the file's .rodata, so it cannot match yet (docs/rodata.md). */
extern TILE D_80098178[];

/* Stage-load step: sub-step 0 builds the two full-screen grey TILEs and their draw-mode packets and sets the frame counter (the low byte of
 * D_80098A6C) to 0x3F; sub-step 1 links the current buffer's pair into the table (layer 2), clears D_80098810 and counts the frames down,
 * and at 0 shows the fade overlay (D_80098A70 = 1, D_80098A76 = 0xFF), clears the mode D_80098A68 and sub-step and advances the step. */
void func_800194C4(void) {
    s32 i;

    switch (D_80098A6B) {
    case 0:
        for (i = 0; i < 2; i++) {
            D_80098178[i].tag.addr = 0;
            D_80098178[i].tag.len = 3;
            D_80098178[i].r0 = 8;
            D_80098178[i].g0 = 8;
            D_80098178[i].b0 = 8;
            D_80098178[i].code = 0x62;
            D_80098178[i].x0 = 0;
            D_80098178[i].y0 = 0;
            D_80098178[i].w = 0x140;
            D_80098178[i].h = 0xF0;
            SetDrawMode(&D_80098160[i], 1, 1, 0x140, NULL);
        }
        *(u8 *)&D_80098A6C = 0x3F; /* the counter is one byte of the word the other routines clear */
        D_80098A6B = (u8)D_80098A6B + 1;
        break;
    case 1: {
        u8 buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
        ShadeDB *db = PS1_P(ShadeDB, D_80098934[0]);
        u8 left;

        addPrim(&db->ot2, &D_80098178[buf]);
        addPrim(&db->ot2, &D_80098160[buf]);
        D_80098810 = 0;
        left = *(u8 *)&D_80098A6C - 1;
        *(u8 *)&D_80098A6C = left;
        if (left == 0) {
            D_80098A70 = 1;
            D_80098A68.kind = 0;
            D_80098A6B = 0;
            D_80098A76 = 0xFF;
            D_80098A6A += 1;
        }
        break;
    }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800194C4);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_800196A0.c (pc_functest: all 20 packets, the strips, the narrow last strip, the second row, the untouched bytes). Same
 * code size as the original; the match attempt stops at register allocation (39 differing lines, only register names). */
extern POLY_FT4 D_80098E70[]; /* two sets of ten textured quads, their texture pages 0..4 twice */

/* Fills in the texture coordinates and pages of the two sets of ten quads at D_80098E70: quad i of a set shows the 0x40 x 0x78 strip i % 5
 * of a 5-strip picture (the last strip is 0x3F wide), the second five at v 0x77 down; the rest of each packet is left alone. */
void func_800196A0(void) {
    s32 strip;
    s32 a2;
    s32 a3;
    s32 t0;
    s32 t1;
    s8 v;
    s8 w;
    POLY_FT4 *p;

    t1 = 0;
    t0 = 0;
    do {
        a2 = 0;
        a3 = 0;
        do {
            p = (POLY_FT4 *)((u8 *)D_80098E70 + (t0 + a3)); /* PS1-layout: ten 0x28-byte packets per set */
            v = 0;
            if (a2 < 5) {
                strip = a2;
            } else {
                v = 0x77;
                strip = a2 - 5;
            }
            p->tpage = strip;
            if (strip == 4) {
                w = v + 0x78;
                p->u0 = 0;
                p->v0 = v;
                p->u1 = 0x3F;
                p->v1 = v;
                p->u2 = 0;
                p->v2 = w;
                p->u3 = 0x3F;
            } else {
                w = v + 0x78;
                p->u0 = 0;
                p->v0 = v;
                p->u1 = 0x40;
                p->v1 = v;
                p->u2 = 0;
                p->v2 = w;
                p->u3 = 0x40;
            }
            p->v3 = w;
            a2 += 1;
            a3 += 0x28;
        } while (a2 < 10);
        t1 += 1;
        t0 += 0x190;
    } while (t1 < 2);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800196A0);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019760);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800198C0);

extern s16 D_8008222C;

/* Picks the value stored at D_8008222C from four story flags: 0x39 when flag 0x204 is set and 0x206 is not, else 0x39 when flag 0x212 is set and 0x213 is not, else 7. */
void func_80019918(void) {
    s16 v;

    if (func_8001DA58(0x204) != 0 && func_8001DA58(0x206) == 0) {
        v = 0x39;
    } else {
        if (func_8001DA58(0x212) == 0 || func_8001DA58(0x213) != 0) {
            v = 7;
        } else {
            v = 0x39;
        }
    }
    D_8008222C = v;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001997C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800199A4);

extern u8 D_800C1B63[];
extern s16 D_800822A6[]; /* the halfwords D_800822A6[0] down to [-5]: not $gp in the asm: [] */

/* Writes 0x108 (0x17 when the byte D_800C1B63 is 1) to six halfwords, from D_800822A6 down to [-5] (PS1-layout: the block lies before
 * D_800822A6, so the cursor is a PS1 address, translated at each store; the stores run backwards as the asm does). */
void func_800199F8(void) {
    s16 val = 0x108;
    u32 p;
    s32 n;

    if ((s8)D_800C1B63[0] == 1) {
        val = 0x17;
    }
    n = 5;
    p = PS1_A(D_800822A6);
    do {
        *PS1_P(s16, p) = val;
        n--;
        p -= 2;
    } while (n >= 0);
}

extern s16 D_800822B0[]; /* the halfwords D_800822B0[0] down to [-4]: not $gp in the asm: [] */

/* Writes 0x108 (0x17 when the byte D_800C1B63 is 1) to five halfwords, from D_800822B0 down to [-4] (PS1-layout: a PS1 address cursor, as
 * func_800199F8; the stores run backwards as the asm does). */
void func_80019A34(void) {
    s16 val = 0x108;
    u32 p;
    s32 n;

    if ((s8)D_800C1B63[0] == 1) {
        val = 0x17;
    }
    n = 4;
    p = PS1_A(D_800822B0);
    do {
        *PS1_P(s16, p) = val;
        n--;
        p -= 2;
    } while (n >= 0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019A70);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019AA4);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019AE0);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019B14);

typedef void StageHook(s32);
extern s8 Game_stage;
extern u32 D_800823A0[]; /* per stage: PS1 code address of a hook, 0 = none */
extern u32 D_80098958;
extern u32 D_80082320[]; /* per stage: PS1 address of a u16 table indexed by the entry point (0xFFFF = none), 0 = no table */

#ifdef NON_MATCHING
/* Per-frame hook for the music area D_800C356E (a stage index): runs that area's hook with 1, then, unless its table names an entry for D_800C356F
 * that the current stage's table also holds at the entry point D_800C1B61, asks for the music change (func_8001D854(0x10), the 0x800 request bit). */
void func_80019C20(void) {
    u32 hook = D_800823A0[(u8)D_800C356E[0]];
    u32 table;
    s32 need;
    u16 id;

    if (hook != 0) {
        PS1_FN(StageHook, hook)(1);
    }
    table = D_80082320[(u8)D_800C356E[0]];
    need = 0;
    if (table != 0) {
        id = PS1_P(u16, table)[(u8)D_800C356F[0]];
        if (id != 0xFFFF) {
            need = PS1_P(u16, D_80082320[Game_stage] | PS1_KSEG0_BASE)[D_800C1B61[0]] != id;
        } else {
            need = 1;
        }
    } else {
        need = 1;
    }
    if (need) {
        func_8001D854(0x10);
        D_80098958 |= 0x800;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019C20);
#endif


#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 8 differing lines (how the table id is tested and kept in a0; permuter 5 min found nothing). */
/* Per-frame stage music hook: runs the stage's hook (D_800823A0) with 0, then starts the sequence the stage's table names for the entry
 * point (func_8001A008) or, without one, steps the running sequences (func_8001B33C); finally clears the 0x800 request bit. */
void func_80019D18(void) {
    u32 hook = D_800823A0[Game_stage];
    u32 table;
    u16 id = 0;

    if (hook != 0) {
        PS1_FN(StageHook, hook)(0);
    }
    table = D_80082320[Game_stage];
    if (table != 0 && (id = PS1_P(u16, table)[D_800C1B61[0]]) != 0xFFFF) {
        func_8001A008(id, 0, 0);
    } else {
        func_8001B33C();
    }
    D_80098958 &= ~0x800;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019D18);
#endif

extern s32 D_800821F8[]; /* extent unknown; incomplete array preserves absolute addressing */
extern u32 D_800AD15C[]; /* extent unknown; incomplete array preserves absolute addressing; aliases SndCtl.reverb, a PS1 address */
extern u32 D_80098958;
extern u32 D_80098938; /* the address of the write end: a u32 (a PS1 address), not a `u8 *`, so it keeps its 4 bytes on the PC */
extern u8 D_800BE4F8[]; /* the 0x14-byte command records func_8001A008/func_8001A050 append; D_80098938 is the write end */

/* One 8-byte sound-channel slot at D_800C1CC8: a halfword (-1 = free) and a byte (0xFF = none). */
typedef struct {
    s16 v;
    u8 id;
    u8 pad3;
    u32 w4; /* the chunk loader stores a word here (record type 5) */
} SndSlot;
PS1_LAYOUT(SndSlot, 8);
extern SndSlot D_800C1CC8[5];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending. */
/* Not attempted for a match (decomp7 time box). */
extern u8 D_800C1010[]; /* the sequence-player table buffer */
extern u16 D_800AD146; /* as declared below */
extern s16 D_800AD144[], D_800AD148[], D_800AD14A[], D_800AD14C[], D_800AD14E[], D_800AD150[], D_800AD152[];
extern u8 D_800AD158[], D_800AD159[], D_800AD15A[];
extern u32 D_800AD160[];
extern u8 D_80098840, D_80098788; /* gp-relative scalars */
extern u32 D_80098A50;            /* the address of the player's actor record */
extern s8 D_80098AFA[]; /* as declared below */
extern u8 D_80098AD0[]; /* with D_80098AFA, two fields of four 8-byte sound slots, 8 bytes apart (indexed by i * 8) */

/* One 8-byte sequence slot (four, at D_80098AD0): two bytes and a data address. */
typedef struct {
    u8 id, b1;
    u8 pad2[2];
    u32 addr;
} SeqSlot;
PS1_LAYOUT(SeqSlot, 8);

/* The two-word record SpuSetEnv gets. */
typedef struct {
    u32 mask;
    u32 value;
} SpuEnvRec;
PS1_LAYOUT(SpuEnvRec, 8);

void func_80019DE0(void) {
    SpuEnvRec env;
    s32 i;

    SsInit();
    SsSetTableSize(D_800C1010, 4, 4);
    SsSetTickMode(1);
    D_80098938 = PS1_A(D_800BE4F8);
    D_800AD148[0] = 0x40;
    D_800AD14A[0] = 0x64;
    D_80098840 = 4;
    D_80098788 = 0;
    D_80098958 = 0;
    D_800AD144[0] = 0x7F;
    D_800AD146 = 0x7F;
    D_800AD152[0] = 0x7F;
    D_800AD150[0] = 0x7F;
    D_800AD14E[0] = 0x7F;
    D_800AD14C[0] = 0x7F;
    D_800AD158[0] = 0xF;
    D_800AD159[0] = 0;
    SsSetSerialAttr(0, 0, 1);
    SsSetSerialVol(0, 0x7F, 0x7F);
    D_800AD15A[0] = 0;
    D_800AD160[0] = 0;
    D_800AD15C[0] = PS1_A(D_800821F8);
    for (i = 0; i < 5; i++) {
        D_800C1CC8[i].v = -1;
        D_800C1CC8[i].id = 0xFF;
    }
    for (i = 0; i < 4; i++) {
        D_80098AFA[i * 8] = -1;
        D_80098AD0[i * 8] = 0xFF;
    }
    D_80098A50 = PS1_A(D_800B51B0);
    env.mask = 1;
    env.value = 0;
    SpuSetEnv(&env);
    SsStart();
    D_80098958 |= 1;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80019DE0);
#endif


/* Makes entry `index` of the table D_800821F8 the current one (D_800AD15C). */
void func_80019F94(s32 index) {
    D_800AD15C[0] = PS1_A(&D_800821F8[index]);
}

/* Sets bit 0x800 of D_80098958 and calls the stage's hook D_800823A0[Game_stage] with 0 when it has one. */
void func_80019FB4(void) {
    u32 hook = D_800823A0[Game_stage];

    D_80098958 |= 0x800;
    if (hook != 0) {
        PS1_FN(StageHook, hook)(0);
    }
}

extern u8 D_800BE6D8[];

/* Appends a kind-0 command to the sound command queue (0x14-byte records from D_800BE4F8, tail D_80098938): command number `id` (+2) and the two words `word_a` (+4) and `word_b` (+8); dropped when the queue is full. func_8001A110 runs the queue. */
void func_8001A008(s16 id, s32 word_a, s32 word_b) {
    u8 *queue_tail = PS1_P(u8, D_80098938);
    u8 *rec;

    if (queue_tail == D_800BE6D8) {
        return;
    }
    queue_tail[0] = 0;
    rec = PS1_P(u8, D_80098938);
    *(s16 *)(rec + 2) = id;
    *(s32 *)(rec + 4) = word_a;
    *(s32 *)(rec + 8) = word_b;
    rec += 0x14;
    D_80098938 = PS1_A(rec);
}

/* Appends a kind-1 command to the sound command queue: command number `id` (+2) and the position `at` (two words, +4 and +8); dropped when the queue is full.
 * Declared s32 because the stage overlays hand its v0 on (st14's func_8010D984 returns the call's result). The original leaves v0 as it happens to be (1 when
 * the queue was full, the address after the new record otherwise) and nothing is known to read it, so no value is returned on purpose: the function ends without a
 * `return`, the same code as a void function (a bare `return;` is an error on the host compiler, `make pc-check`). */
s32 func_8001A050(s16 id, StgPos *at) {
    u8 *queue_tail = PS1_P(u8, D_80098938);
    u8 *rec;
    s32 *pos = (s32 *)at;

    if (queue_tail != D_800BE6D8) {
        queue_tail[0] = 1;
        rec = PS1_P(u8, D_80098938);
        *(s16 *)(rec + 2) = id;
        *(s32 *)(rec + 4) = pos[0];
        *(s32 *)(rec + 8) = pos[1];
        rec += 0x14;
        D_80098938 = PS1_A(rec);
    }
}

/* 8-byte sequence slots (PS1-layout), reached through three symbols: access number (s16), a byte that is -1 when the
 * slot is unused, a sequence number */
extern s16 D_80098AF8[];
extern s8 D_80098AFA[];
extern u8 D_80098AFC[];

/* The SsIsEos result for the sequence of sound slot `idx` (8-byte slots at D_80098AF8); 0 when the slot is unused. */
s32 func_8001A0A8(s32 idx) {
    s32 eos = 0;

    if (D_80098AFA[idx * 8] != -1) {
        if (D_80098AF8[idx * 4] != -1) {
            eos = SsIsEos(D_80098AF8[idx * 4], D_80098AFC[idx * 8]);
        }
    }
    return (s16)eos;
}

extern u8 D_80098AFD[]; /* the sequence-state byte of each 8-byte slot: reached through its own symbol */
extern u8 D_8008241C[]; /* per command: 4-byte record, the kind in the top two bits of the first byte */
extern u32 D_80082C64[]; /* per kind: PS1 code address of its handler */
typedef void CmdFn(u8 *rec);
void func_8001AEF0(void);

/* Per-frame sound step: when D_80098958 is nonzero, runs func_8001AEF0, stores each of the four slots' func_8001A0A8 result in its state byte (D_80098AFD), runs the handler D_80082C64[kind] on every queued command record (kind = top two bits of its table byte D_8008241C[id * 4]) and empties the queue. */
void func_8001A110(void) {
    s32 i;
    s32 off;
    u8 *rec;

    if (D_80098958 != 0) {
        func_8001AEF0();
        for (i = 0, off = 0; i < 4; i++, off += 8) {
            D_80098AFD[off] = func_8001A0A8(i);
        }
        rec = D_800BE4F8;
        if (PS1_P(u8, D_80098938) != D_800BE4F8) {
            do {
                PS1_FN(CmdFn, D_80082C64[D_8008241C[*(s16 *)(rec + 2) * 4] >> 6])(rec);
                rec += 0x14;
            } while (rec != PS1_P(u8, D_80098938));
        }
        D_80098938 = PS1_A(D_800BE4F8);
    }
}

extern u8 D_800C1CCA[]; /* PS1-layout: 5 records of 8 bytes, id byte first */

/* Index (0..4) of the 8-byte record at D_800C1CCA whose first byte is `id`, or -1. */
s32 func_8001A1FC(s32 id) {
    s32 i;
    s32 off;

    for (i = 0, off = 0; i < 5; i++, off += 8) {
        if (D_800C1CCA[off] == id) {
            return i;
        }
    }
    return -1;
}

extern u8 D_80098AD0[]; /* PS1-layout: 5 records of 8 bytes, id byte first (the SEP table; func_8001A1FC's twin for the bank slots) */

/* Index (0..4) of the 8-byte record at D_80098AD0 whose first byte is `id`, or -1. */
s32 func_8001A238(s32 id) {
    s32 i;
    s32 off;

    for (i = 0, off = 0; i < 5; i++, off += 8) {
        if (D_80098AD0[off] == id) {
            return i;
        }
    }
    return -1;
}

extern s8 D_800C1B68[];
s32 func_8001E83C(s32 x0, s32 z0, s32 x1, s32 z1);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. Not
 * attempted for a match (the long run of scaled stores). */
/* Works out a sound source's left and right volumes from its level `vol` (the 7-bit level, scaled by 129 into 0x7F81..): `srcAddr` the address of the 12-byte
 * source record (byte 0: kind; words +4 and +8: the pan and the attenuation for kind 0, the position (halfwords +4, +8) for kind 1). Kind 0 pans by
 * the word at +4 (positive: left reduced, else right reduced) and attenuates both by the word at +8; kind 1 (only when `dist` is nonzero) pans by
 * the cosine of the source's bearing from the player (D_80098A50's actor) and attenuates both by (5000 - dist) / 5000; kind 1 with `dist` 0
 * leaves both at the full level and stops. In mono (D_800C1B68) both take the larger. Every other path ends by scaling both by the two master levels
 * D_800AD148 and D_800AD150 (7-bit, / 127). */
void func_8001A274(s32 srcAddr, s32 vol, s16 *left, s16 *right, s32 dist) {
    u8 *src = PS1_P(u8, srcAddr);
    s32 s1 = (u16)vol * 129;
    s32 w, ang, c, k;
    u32 l, r;
    u8 *act;

    if (src[0] == 0) {
        w = *(s32 *)(src + 4);
        if (w > 0) {
            *left = (u16)s1 * (0x80 - (u16)w) / 128;
            *right = s1;
        } else {
            *left = s1;
            *right = (u16)s1 * (u16)(w + 0x80) / 128;
        }
        if (D_800C1B68[0] != 0) {
            l = (u16)*left;
            r = (u16)*right;
            if (r < l) {
                *right = l;
            } else {
                *left = r;
            }
        }
        *left = (u16)*left * (0x80 - *(s32 *)(src + 8)) / 128;
        *right = (u16)*right * (0x80 - *(s32 *)(src + 8)) / 128;
    } else if (src[0] == 1) {
        if ((s16)dist == 0) {
            *right = s1;
            *left = s1;
            return;
        }
        act = PS1_P(u8, D_80098A50);
        ang = func_8001E83C(*(s16 *)(act + 0x14), *(s16 *)(act + 0x18), *(s16 *)(src + 4), *(s16 *)(src + 8)); /* PS1-layout */
        k = (*(s16 *)(act + 0x56) - ang) & 0xFFF;
        c = (ccos(k) << 7) >> 12;
        if (c < 0) {
            c = -c;
        }
        if (k < 0x800) {
            *left = s1;
            *right = (u16)s1 * c / 128;
        } else {
            *left = (u16)s1 * c / 128;
            *right = s1;
        }
        if (D_800C1B68[0] != 0) {
            l = (u16)*left;
            r = (u16)*right;
            if (r < l) {
                *right = l;
            } else {
                *left = r;
            }
        }
        *left = (u16)*left * (0x1388 - (s16)dist) / 5000;
        *right = (u16)*right * (0x1388 - (s16)dist) / 5000;
    }
    *left = (u16)*left * D_800AD148[0] / 127;
    *right = (u16)*right * D_800AD148[0] / 127;
    *left = (u16)*left * D_800AD150[0] / 127;
    *right = (u16)*right * D_800AD150[0] / 127;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A274);
#endif

extern s32 D_80082C70[], D_80082CA0[]; /* twelve scale factors each (16.16): up and down */

/* The 16.16 ratio for a pitch step count n: 2^(n/12) from the tables, octave by shifting. */
s32 func_8001A63C(s32 arg0) {
    s32 scale = 0x1000;
    s32 mul;

    if (arg0 >= 0) {
        mul = D_80082C70[arg0 % 12];
        scale <<= arg0 / 12;
    } else {
        arg0 = -arg0;
        mul = D_80082CA0[arg0 % 12];
        scale >>= arg0 / 12;
    }
    scale *= mul;
    return scale >> 16;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001A6DC.c
 * (pc_functest: the rounding of /128 toward zero, the sign crossing at n = -1, tables of offsets and random tables).
 * Matching stopped at 9 differing lines: the target keeps the first value in its own saved register. */
/* Linear interpolation between func_8001A63C(arg0) and func_8001A63C(arg0 + 1), arg1 out of 128. */
s32 func_8001A6DC(s32 arg0, s32 arg1) {
    s32 a, b, d;

    a = func_8001A63C(arg0);
    b = func_8001A63C(arg0 + 1);
    d = b - a;
    d *= arg1;
    return a + d / 128;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A6DC);
#endif

/* The libspu voice attribute block (SpuVoiceAttr's public layout, 0x40 bytes), only the fields this file sets. */
typedef struct {
    u32 voice;       /* 0x00 bit mask of the voice */
    u32 mask;        /* 0x04 which fields are valid */
    s16 left;        /* 0x08 volume */
    s16 right;       /* 0x0A */
    u8 pad0C[0x8];
    u16 pitch;       /* 0x14 */
    u8 pad16[0x6];
    u32 addr;        /* 0x1C */
    u8 pad20[0x1A];
    u16 adsr1;       /* 0x3A */
    u16 adsr2;       /* 0x3C */
    u8 pad3E[2];
} VoiceAttr;
void SpuSetKeyOnWithAttr(VoiceAttr *attr);
s32 SsUtGetVagAddr(s16 vab, s16 tone);
void func_8001A274(s32 a, s32 b, s16 *left, s16 *right, s32 c);
extern s16 D_800C1CF0[];
extern u8 Sound_voice_priority[];

/* Starts a sound voice: the voice number is the low 5 bits of arg1's byte 3; the volumes come from func_8001A274, the pitch from
 * func_8001A6DC, the sample address from the VAB arg0 and tone arg2[0x16], the envelope from arg2[0x10]/[0x12]; the voice's priority
 * (low nibble of arg1's byte 2) is noted in Sound_voice_priority. arg2 is the 0x18-byte tone record. */
void func_8001A744(u16 arg0, u8 *arg1, u8 *arg2, s32 arg3) {
    VoiceAttr attr;
    s32 voice = arg1[3] & 0x1F;

    func_8001A274(arg3, arg2[2], &attr.left, &attr.right, D_800C1CF0[voice]);
    attr.voice = 1 << voice;
    attr.mask = 0x60093;
    attr.addr = SsUtGetVagAddr((s16)arg0, *(s16 *)(arg2 + 0x16)); /* PS1-layout */
    attr.pitch = func_8001A6DC(arg2[6] - arg2[4], arg2[5]);
    attr.adsr1 = *(u16 *)(arg2 + 0x10);
    attr.adsr2 = *(u16 *)(arg2 + 0x12);
    Sound_voice_priority[voice] = arg1[2] & 0xF;
    SpuSetKeyOnWithAttr(&attr);
}

s32 SpuGetKeyStatus(s32 voice_bit);
s32 SquareRoot0(s32 x);
extern u32 D_80098A50; /* the address of Player_work */

/* Decides whether the voice of command record `cmd` (byte 3 low 5 bits) may start for the sound source arg0: a voice that is already keyed on
 * is only taken over by a command of at least its priority (low nibble of byte 2 against Sound_voice_priority). A positional source
 * (arg0[0] == 1) is heard only within 5000 units of the player (positions: halfwords at +4 and +8 against the player's +0x14 and
 * +0x18); the distance is kept in D_800C1CF0[voice] and a keyed-on voice of equal or higher priority needs it under 3001. */
s32 func_8001A834(u8 *cmd, u8 *arg0) {
    s32 voice = cmd[3] & 0x1F;
    s32 st = SpuGetKeyStatus(1 << voice);
    u8 *pl;
    s32 dx, dz, d, ax, az;

    if (st == 1 && (cmd[2] & 0xF) < Sound_voice_priority[voice]) {
        return 0;
    }
    if (arg0[0] != 1) {
        return 1;
    }
    pl = PS1_P(u8, D_80098A50);
    ax = *(s16 *)(arg0 + 4); /* PS1-layout */
    dx = *(s16 *)(pl + 0x14);
    dx = dx - ax;
    dx = dx * dx;
    az = *(s16 *)(arg0 + 8);
    dz = *(s16 *)(pl + 0x18) - az;
    dz = dz * dz;
    d = SquareRoot0(dx + dz);
    if (d >= 0x1388 || (st == 1 && !(Sound_voice_priority[voice] < (cmd[2] & 0xF)) && !(d < 0xBB9))) {
        return 0;
    }
    D_800C1CF0[voice] = d;
    return 1;
}

s32 func_8001A834(u8 *cmd, u8 *arg0);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 23-33 differing lines (s-register assignment of the loop variables; the loop shape is rotated differently). */
/* Starts the voices of command arg0's table record (D_8008241C[halfword at +2]): the record names the sound bank slot (func_8001A1FC of its
 * first byte's low 6 bits), the tone block (bytes 1..2) and in byte 3 the voice (low 5 bits) and the number of further voices (bits 5-6);
 * each voice whose func_8001A834 check passes is started with func_8001A744 on the next 0x20-byte tone record of the bank. */
void func_8001A968(u8 *arg0) {
    u8 *cmd = D_8008241C + *(s16 *)(arg0 + 2) * 4; /* PS1-layout */
    s32 slot = func_8001A1FC(cmd[0] & 0x3F);
    u8 *tone;
    s32 voice;
    s32 n;
    u16 vab;

    if (slot == -1) {
        return;
    }
    tone = PS1_P(u8, slot * 0x1820 + ((((cmd[1] & 0x7F) * 0x10 + (cmd[2] >> 4)) << 5) + (VAB_AREA + 0x820)));
    voice = cmd[3] & 0x1F;
    n = (cmd[3] & 0x60) >> 5;
    vab = *(u16 *)&D_800C1CC8[slot];
    for (; n >= 0; n--, voice++, tone += 0x20) {
        if ((u16)voice >= 0x18) {
            break;
        }
        if (func_8001A834(cmd, arg0) != 0) {
            func_8001A744(vab, cmd, tone, PS1_A(arg0));
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A968);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001AA8C);

/* One 8-byte slot of the sequence players at D_80098AF8 (four): the access number (-1 = free), the mode byte (-1 = none, 0 = a sequence,
 * else a sequence of a SEP), the priority it was started with, the sequence number, a played flag and the command id that started it. */
typedef struct {
    s16 acc;
    s8 mode;
    s8 prio;
    u8 seq;
    u8 played;
    s16 cmd;
} SepSlot;
PS1_LAYOUT(SepSlot, 8);
extern u8 D_80098AD1[], D_80098AD4[]; /* the SeqSlot table's byte b1 and its address, reached through their own symbols */
extern s16 D_800AD152[];
void func_80070114(s32 voice);
void _SsSndPlay_8007013c(s32 voice, s32 seq);
void SsSeqClose(s16 access_num);
void SsSepClose(s16 access_num);
s16 SsSepOpen(u32 addr, s16 vab_id, s16 seq_num);
void SsSepPlay(s16 access_num, s16 seq_num, s8 play_mode, s16 l_count);
extern u8 D_800AD140[];

/* Starts the SEP of the sound command arg0 (D_8008241C[halfword at +2]): the record names the bank slot (func_8001A1FC of byte 0), the
 * SEP (func_8001A238 of byte 1) and in bytes 2..3 the player slot and its priority, and the sequence number. A command with no argument
 * that is already playing in its slot only resets the fade. A slot in use is closed first. */
void func_8001AC58(u8 *arg0) {
    u8 *cmd = D_8008241C + *(s16 *)(arg0 + 2) * 4; /* PS1-layout */
    s32 bank;
    s32 sep;
    SepSlot *sl;
    s32 off;
    u8 *snd;

    snd = D_800AD140;
    bank = func_8001A1FC(cmd[0] & 0x3F);
    if (bank == -1) {
        return;
    }
    sep = func_8001A238(cmd[1] & 0x7F);
    if (sep == -1) {
        return;
    }
    sl = (SepSlot *)D_80098AF8 + (cmd[2] >> 4);
    if (*(s32 *)(arg0 + 4) == 0 && sl->played != 0 && sl->cmd == *(s16 *)(arg0 + 2)) {
        D_800AD152[0] = 0x7F;
        return;
    }
    if ((cmd[2] & 0xF) < sl->prio) {
        return;
    }
    if (sl->acc != -1 && sl->mode != -1) {
        if (sl->mode == 0) {
            func_80070114(sl->acc);
            SsSeqClose(sl->acc);
        } else {
            _SsSndPlay_8007013c(sl->acc, sl->seq);
            SsSepClose(sl->acc);
        }
    }
    off = sep * 8;
    sl->acc = SsSepOpen(*(u32 *)(D_80098AD4 + off), D_800C1CC8[bank].v, D_80098AD1[off]);
    sl->prio = cmd[2] & 0xF;
    sl->mode = 1;
    if (sl->acc != -1) {
        sl->seq = cmd[3] & 0x1F;
        if (cmd[1] & 0x80) {
            SsSepPlay(sl->acc, sl->seq, 1, 0);
        } else {
            SsSepPlay(sl->acc, sl->seq, 1, 1);
        }
        *(s16 *)(snd + 0x12) = 0x7F;
        sl->cmd = *(u16 *)(arg0 + 2);
    }
}

extern u8 D_80098840;

/* Steps a volume-like halfword down (bit 0 of arg0) or up (bit 1) by D_80098840, clamped to 0..0x7F.
 * Returns 1 while it is still moving, 0 when a bound was reached or no bit was set. */
s32 func_8001AE6C(s32 arg0, u16 *arg1) {
    s32 moving = 0;

    if (arg0 & 3) {
        moving = 1;
        if (arg0 & 1) {
            *arg1 -= D_80098840;
            if ((s16)*arg1 <= 0) {
                *arg1 = 0;
                moving = 0;
            }
        } else {
            *arg1 += D_80098840;
            if ((s16)*arg1 >= 0x7F) {
                *arg1 = 0x7F;
                moving = 0;
            }
        }
    }
    return moving;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending. Not
 * attempted for a match (decomp7 time box). The sound mixer, once a frame while D_80098958 is nonzero: step the four fades the bit pairs
 * of D_80098788 ask for, set the master, serial-input and CD volumes from the products of the levels and fades (each scaled by 127), the
 * mono/stereo mode, the volume of each active voice, the reserved voice count, and walk the reverb change (type first, depth 30 frames
 * later). */
typedef struct {
    u8 pad0[2];
    u16 flags;                          /* 0x02 */
    s16 level4, level6, level8, levelA; /* 0x04..0x0A */
    u16 fadeC, fadeE, fade10, fade12;   /* 0x0C..0x12 */
    CdlATV atv;                         /* 0x14 */
    u8 reserved, reservedPrev, reverbStep, reverbWait; /* 0x18..0x1B */
    u32 reverb;    /* 0x1C: address of the wanted reverb record: type, left, right depth (C1) */
    u32 reverbCur; /* 0x20: the one in effect */
} SndCtl;
PS1_LAYOUT(SndCtl, 0x24); /* the view's extent (the fields the mixer uses from D_800AD140), not the size of the whole object */
extern u8 D_800AD140[];
extern s8 D_800C1B68[];
extern s16 D_80098AF8[];
extern s8 D_80098AFA[];
extern u8 D_80098AFC[];
void func_80070634(s32 voice, s32 l, s32 r);
void func_80070694(s32 voice, s32 x, s32 l, s32 r);
void func_80070974(s32 arg0);
void Cd_enqueue_2(s32 arg0, s32 arg1, s32 arg2);

void func_8001AEF0(void) {
    SndCtl *s = (SndCtl *)D_800AD140; /* PS1-layout */
    s32 v;
    s32 i;
    u8 *rev;

    if (func_8001AE6C(D_80098788 & 3, &s->fadeC) == 0) {
        D_80098788 &= 0xFC;
    }
    if (func_8001AE6C((D_80098788 & 0xC) >> 2, &s->fade10) == 0) {
        D_80098788 &= 0xF3;
    }
    if (func_8001AE6C((D_80098788 & 0x30) >> 4, &s->fade12) == 0) {
        D_80098788 &= 0xCF;
    }
    v = D_80098788;
    D_80098958 |= 0x400;
    if (func_8001AE6C(v >> 6, &s->fadeE) == 0) {
        if (D_80098788 & 0x40) {
            Cd_enqueue_2(0, 1, 0);
        }
        D_80098788 &= 0x3F;
    }
    v = (s16)s->level4 * (s16)s->fadeC / 127;
    SsSetMVol(v, v);
    if (!(s->flags & 0x8000)) {
        v = (s16)s->level6 * (s16)s->fadeE / 127;
        SsSetSerialVol(0, v, v);
        if (D_800C1B68[0] != 0) {
            s->atv.val0 = 0x7F;
            s->atv.val1 = 0x7F;
            s->atv.val2 = 0x7F;
            s->atv.val3 = 0x7F;
        } else {
            s->atv.val0 = 0x7F;
            s->atv.val1 = 0;
            s->atv.val2 = 0x7F;
            s->atv.val3 = 0;
        }
        CdMix(&s->atv);
    }
    if (D_800C1B68[0] != 0) {
        SsSetMono();
    } else {
        SsSetStereo();
    }
    for (i = 0; i < 4; i++) {
        if (D_80098AF8[i * 4] != -1 && D_80098AFA[i * 8] != -1) {
            v = (s16)s->levelA * (s16)s->fade12 / 127;
            if (D_80098AFA[i * 8] == 0) {
                func_80070634(D_80098AF8[i * 4], v, v);
            } else {
                func_80070694(D_80098AF8[i * 4], D_80098AFC[i * 8], v, v);
            }
        }
    }
    D_80098958 &= ~0x400;
    if (s->reserved != s->reservedPrev) {
        func_80070974(0);
        SsSetReservedVoice(s->reserved);
    }
    s->reservedPrev = s->reserved;
    rev = PS1_P(u8, s->reverb);
    if (s->reverbStep == 0) {
        if (s->reverb != s->reverbCur) {
            SsUtSetReverbType(rev[0]);
            SsUtReverbOn();
            s->reverbWait = 0x1E;
            s->reverbStep++;
        }
    } else if (s->reverbStep == 1) {
        s->reverbWait--;
        if (s->reverbWait == 0) {
            if (rev[0] != 0) {
                SsUtSetReverbDepth(rev[2], rev[2]);
                SsSetRVol(rev[1], rev[1]);
            }
            s->reverbStep = 0;
            s->reverbCur = s->reverb;
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001AEF0);
#endif

/* Keys off the SPU voice `voice` (SsUtKeyOffV). */
void func_8001B2F0(s16 voice) {
    SsUtKeyOffV(voice);
}

void SpuSetKey(s32 on_off, u32 voice_bit); /* psyq/libspu.h */

/* Keys off the voices of the mask 0xFF8000 (voices 15 to 23). */
void func_8001B314(void) {
    SpuSetKey(0, 0xFF8000);
}


#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending.
 * Matching stopped at 13 differing lines (register assignment of the two walking pointers; permuter 6 min found nothing better). */
/* Starts the sound of each of the four 8-byte slots that is in use: plays by access number alone when the slot's mode byte (+2) is 0,
 * otherwise with its sequence number. */
void func_8001B33C(void) {
    s32 i;
    s32 mode;
    s16 *voice = D_80098AF8;
    u8 *seq = D_80098AFC;

    for (i = 0; i < 4; i++, voice += 4, seq += 8) { /* PS1-layout: 8 bytes per slot */
        if (*voice != -1 && (mode = (s8)seq[-2]) != -1) {
            if (mode == 0) {
                func_80070114(*voice);
            } else {
                _SsSndPlay_8007013c(*voice, *seq);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001B33C);
#endif

/* One 16-byte record of the CD request queue; a zero kind ends the list. */
typedef struct CdRequest {
    s32 kind; /* +0: index into the state-handler table D_80087680 */
    s32 file; /* +4: file table index (kinds 1, 4, 6) */
    s32 arg8; /* +8: kind 1 destination buffer, 2 index into D_80087670, 4 start offset (low 24 bits) and 5-bit filter (top byte, +0xB), 7 sector number */
    s32 argC; /* +C: kind 4 end offset (low 24 bits; bit 30, 0x40 in byte +0xF, is the flag Cd_enqueue_4_id ORs in), 2 extra word */
} CdRequest;

/* One entry of the file table (248 entries at Cd_file_table). */
typedef struct CdFileEntry {
    s32 lba;
    s32 size;
    s32 first4; /* first word of the file's data, checked against the first sector read */
} CdFileEntry;

/* One raw CD-ROM sector's worth of buffer (0x800 data bytes). */
typedef struct CdSector {
    u8 data[0x800];
} CdSector;

extern u16 D_800AD142[];
extern u8 D_800988DC;
extern s32 Cd_ring_write_idx;
extern volatile u8 D_800988C0;
extern u8 D_80098B42;
extern u8 Cd_mode;
extern u8 D_80098AA0;
extern u8 D_80098964;
extern CdRequest Cd_request_queue[];
extern u32 Cd_cur_request; /* the PS1 addresses of two records of Cd_request_queue: u32, not `CdRequest *`, so they keep their 4 bytes on the PC */
extern u32 Cd_request_tail;
#define CD_CUR() PS1_P(CdRequest, Cd_cur_request)
#define CD_TAIL() PS1_P(CdRequest, Cd_request_tail)
extern s32 D_80098828;
extern u32 D_800989B0; /* the sector the current ranged read ends at */
extern s32 D_80098968;
extern s32 D_800989C8;
extern s32 Cd_state;
extern u8 D_800988D0;
extern u8 Cd_error_flags;
extern u8 D_80098A98[8]; /* the 8-byte result buffer every CdControl / CdSync of the loader fills; byte 0 is the status */
extern u8 D_80098AB8[];
extern CdFileEntry Cd_file_table[];
extern CdSector Cd_sector_ring[10]; /* read ahead by Cd_ready_cb_ring; Cd_ready_cb_buffer uses slot 0 as scratch */
extern u8 Cd_ring_flags[10]; /* 1 = slot filled, indexed like Cd_sector_ring */

void Cd_request_finish(void);
void Cd_pause_drive(void);
void Cd_sync_cb(u8 intr, u8 *result);
void func_8001CC7C(s32 arg0, u8 *arg1);
void Cd_control_retry(u8 cmd, u8 *param, u8 *result);
void Cd_control_b_retry(u8 cmd, u8 *param, u8 *result);
void Cd_set_mode(u8 arg0);
void Cd_set_mix_volume(u8 arg0);

/* Starts the CD-ROM: CdInit until it succeeds, clears the ring write index and the callback and status flags, sets mode 0 (Setmode), empties the 16-record request queue and points the current and tail pointers at its start. */
void Cd_loader_init(void) {
    s32 i;

    while (CdInit() == 0) {
    }
    D_800988DC = 0;
    Cd_ring_write_idx = 0;
    D_800988C0 = 0;
    D_80098B42 = 7;
    Cd_mode = 0;
    D_80098AA0 = 0;
    D_800988DC = 0;
    Cd_control_b_retry(0xE, &Cd_mode, D_80098A98);
    D_80098964 = 1;
    for (i = 0xF; i >= 0; i--) {
        Cd_request_queue[i].kind = 0;
    }
    Cd_cur_request = PS1_A(Cd_request_queue);
    Cd_request_tail = PS1_A(Cd_request_queue);
    D_80098828 = 0;
    D_80098968 = 0;
    D_800989C8 = 0;
    Cd_state = 0;
    D_800988D0 = 0;
}

/* Does nothing. */
void func_8001B4C4(void) {
}



/* State handler of a read-into-buffer request (kind 1: file `file` to the buffer `arg8`): 0 pauses the drive unless it is idle, 1 sets mode 0xA0, 2 waits out D_80098828 ticks, then starts the read (func_8001CC7C), 3 counts polls and ends the request once the ready callback has finished (0x96 polls raise error flag 2). The states fall through into the next one. */
void Cd_state_read_buffer(void) {
    s32 state = Cd_state;

    if (state == 1) {
        goto c1;
    }
    if (state == 0) {
        goto c0;
    }
    if (state == 2) {
        goto c2;
    }
    if (state == 3) {
        goto c3;
    }
    return;
c0:
    if (D_80098964 == 0) {
        Cd_pause_drive();
    }
    Cd_state += 1;
c1:
    if (D_80098964 == 0) {
        return;
    }
    Cd_set_mode(0xA0);
    Cd_state += 1;
c2:
    if (D_80098828 != 0) {
        D_80098828 -= 1;
        return;
    }
    func_8001CC7C(CD_CUR()->file, PS1_P(u8, CD_CUR()->arg8));
    D_800988D0 = 0;
    D_80098828 = 0;
    Cd_state += 1;
c3:
    D_80098828 += 1;
    if (D_80098828 == 0x96) {
        Cd_error_flags |= 2;
    } else if (D_800988C0 == 0) {
        Cd_request_finish();
    }
}

/* Does nothing. */
void func_8001B63C(void) {
}

/* State handler: fades the CD audio out (mix volume 0x7F down to 1), sets bit 15 of D_800AD142[0], pauses the drive, and once it reports paused sets D_80098B42 to 1 and ends the request. Its twin func_8001B6FC stores 2. */
void func_8001B644(void) {
    s32 volume;

    switch (Cd_state) {
    case 0:
        volume = 0x7F;
        do {
            Cd_set_mix_volume(volume);
            volume--;
        } while (volume > 0);
        D_800AD142[0] |= 0x8000;
        Cd_pause_drive();
        D_800988D0 = 1;
        Cd_state += 1;
    case 1:
        if (D_80098964 != 0) {
            D_80098B42 = 1;
            Cd_request_finish();
        }
    }
}

/* State handler: the same as func_8001B644 but stores 2 in D_80098B42. */
void func_8001B6FC(void) {
    s32 volume;

    switch (Cd_state) {
    case 0:
        volume = 0x7F;
        do {
            Cd_set_mix_volume(volume);
            volume--;
        } while (volume > 0);
        D_800AD142[0] |= 0x8000;
        Cd_pause_drive();
        D_800988D0 = 1;
        Cd_state += 1;
    case 1:
        if (D_80098964 != 0) {
            D_80098B42 = 2;
            Cd_request_finish();
        }
    }
}

extern u16 D_800AD146;
extern u16 D_80098994;

/* State handler: fades the CD audio out, sets bit 15 of D_800AD142[0] and toggles a saved level: when D_800988DC is set it clears it and restores D_800AD146 from D_80098994, else it saves D_800AD146 there, zeroes it and sets D_800988DC; then ends the request. */
void func_8001B7B4(void) {
    s32 volume = 0x7F;

    do {
        Cd_set_mix_volume(volume);
        volume--;
    } while (volume > 0);
    D_800AD142[0] |= 0x8000;
    if (D_800988DC != 0) {
        D_800988DC = 0;
        D_800AD146 = D_80098994;
    } else {
        u16 saved_level = D_800AD146;

        D_800AD146 = 0;
        D_800988DC = 1;
        D_80098994 = saved_level;
    }
    Cd_request_finish();
}

typedef void CdStateFn(void);
extern u32 D_80087670[]; /* code addresses (C1) */

/* State handler of a kind-2 request: runs the routine D_80087670[arg8] its argument selects. */
void Cd_state_dispatch(void) {
    PS1_FN(CdStateFn, D_80087670[CD_CUR()->arg8])();
}


#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending.
 * Matching attempts: docs/hard.md. The state handler of a kind-4 request (a ranged read of a file by sector offset): 0 pauses the drive
 * unless it is idle, 1 sets the mode, 2 waits out D_80098828 ticks, then issues Setfilter (file 1, channel from the top byte of +8),
 * Setloc and ReadS, 3 waits for the drive's "reading" status bit and then ends the request; the states fall through into the next one. A
 * drive that does not report reading within 0x96 polls sets error flag 0x10. D_800988C0 is the flag the CD callbacks set (volatile). */
void func_8001B89C(void) {
    u8 filter[2];
    u8 pos[8];
    s32 i;

    switch (Cd_state) {
    case 0:
        if (D_80098964 == 0) {
            Cd_pause_drive();
        }
        D_800988D0 = 2;
        Cd_state += 1;
        /* fall through */
    case 1:
        if (D_80098964 == 0) {
            return;
        }
        D_800AD14E[0] = 0x7F;
        Cd_set_mode(0xC8);
        Cd_state += 1;
        /* fall through */
    case 2:
        if (D_80098828 != 0) {
            D_80098828 -= 1;
            return;
        }
        D_800988C0 = 0;
        D_80098964 = D_800988C0;
        Cd_error_flags = 0;
        if (D_80098B42 != 2) {
            CdRequest *req = CD_CUR();
            s32 lba = Cd_file_table[req->file].lba;

            filter[0] = 1;
            filter[1] = (req->arg8 >> 24) & 0x1F; /* the 5-bit filter: byte +0xB */
            /* the offsets are the low 24 bits of +8 and +C: masked, so never negative */
            D_800989B0 = lba + (req->argC & 0xFFFFFF);
            CdIntToPos(lba + (req->arg8 & 0xFFFFFF), pos);
            Cd_control_b_retry(0xD, filter, D_80098A98);
            Cd_control_b_retry(2, pos, D_80098A98);
            Cd_control_b_retry(0x1B, NULL, D_80098A98);
            D_80098828 = 0;
            D_80098AB8[0] = D_80098A98[0];
        }
        Cd_state += 1;
        /* fall through */
    case 3:
        if (!(D_80098AB8[0] & 0x20)) {
            D_80098828 += 1;
            if ((u32)D_80098828 >= 0x96) {
                Cd_error_flags |= 0x10;
            }
            return;
        }
        for (i = 0; i < 0x7F; i++) {
            Cd_set_mix_volume(i);
        }
        D_80098B42 = 0;
        D_800AD142[0] &= 0x7FFF;
        Cd_request_finish();
        break;
    default:
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001B89C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending.
 * Matching attempts: docs/hard.md (88 differing lines at best). The loader's chunk dispatcher: Cd_state 0..2 start the read (as
 * Cd_state_read_buffer does), state 3 consumes the sectors the ring holds, one by one: sub-state D_800989C8 0 reads a record header (type,
 * size, count and up to eight parameters, as words) into the work block D_800C5604 and acts on the type; sub-states 1..9 (type + 1) then
 * take the data sectors: copies to RAM, image uploads in chunks through LoadImage, sound-bank (VAB) and sequence data. State 4 ends the
 * request. Work block words: [0] bytes left, [1] sectors left, [2..9] the record's parameters, [12] and [13] chunk counters. */
extern RECT D_8009BE48; /* the rectangle LoadImage is given */
extern s32 D_800C5604[];
extern s32 D_800987A8; /* the ring slot being consumed */
extern u32 D_80098A54; /* the current record's type */
void func_8001CF98(s32 file);

/* row of the 16-row texture-page rotation the image records use: y shifted by the page it is in */
static u32 Ldr_page_row(u32 y) {
    u32 k = y + ((y & 0x100) >> 4);

    k -= 0xF0;
    k -= y & 0x100;
    return k;
}

void func_8001BB4C(void) {
    s32 *w;
    u8 *data;
    u32 *rec;
    u8 *dst;
    u8 *src;
    SeqSlot *seq = (SeqSlot *)D_80098AD0; /* PS1-layout */
    u32 type;
    u32 x;
    u32 k;

    switch (Cd_state) {
    case 0:
        if (D_80098964 == 0) {
            Cd_pause_drive();
        }
        Cd_state += 1;
    case 1:
        if (D_80098964 == 0) {
            return;
        }
        Cd_set_mode(0xA0);
        Cd_state += 1;
    case 2:
        if (D_80098828 != 0) {
            D_80098828 -= 1;
            return;
        }
        func_8001CF98(CD_CUR()->file);
        D_800988D0 = 0;
        D_800987A8 = 0;
        D_80098828 = 0;
        Cd_state += 1;
    case 3:
        D_80098828 += 1;
        if (D_80098828 == 0x96) {
            Cd_error_flags |= 2;
            return;
        }
        while (Cd_ring_flags[D_800987A8] == 1) {
            w = D_800C5604;
            data = Cd_sector_ring[D_800987A8].data;
            rec = (u32 *)data;
            switch (D_800989C8) {
            case 0:
                type = rec[0];
                D_80098A54 = type;
                if (type == (u32)-1) {
                    Cd_state = 4;
                    return;
                }
                w[0] = rec[1];
                w[1] = rec[2];
                switch (type) {
                case 0:
                    w[2] = rec[3];
                    w[1] -= 1;
                    break;
                case 1:
                    w[2] = rec[3];
                    w[3] = rec[4];
                    w[4] = rec[5];
                    w[5] = rec[6];
                    w[6] = rec[7];
                    w[7] = rec[8];
                    w[8] = rec[9];
                    w[9] = rec[10];
                    w[13] = 0;
                    w[12] = 0;
                    if (rec[3] != (u32)-1) {
                        x = rec[3];
                        if (x < 0x140) {
                            k = Ldr_page_row(rec[4]);
                            func_800176A4(data + 0x100, (u16 *)D_800AD168 + (x + (k << 8)), ((rec[6] * rec[5]) >> 4) * 2);
                            k = Ldr_page_row(rec[4]);
                            D_80098868 |= 1 << k;
                        } else {
                            D_8009BE48.x = x;
                            D_8009BE48.y = rec[4];
                            D_8009BE48.w = rec[5];
                            D_8009BE48.h = rec[6];
                            LoadImage(&D_8009BE48, data + 0x100);
                        }
                    }
                    D_8009BE48.w = 0x20;
                    D_8009BE48.h = 0x20;
                    w[1] -= 1;
                    break;
                case 3:
                    w[2] = rec[3];
                    w[3] = rec[4];
                    w[4] = rec[5];
                    w[5] = rec[6];
                    w[13] = 0;
                    w[12] = 0;
                    D_8009BE48.w = 0x20;
                    D_8009BE48.h = 0x20;
                    break;
                case 4:
                case 9:
                case 10:
                    x = rec[3];
                    if (x < 0x100) {
                        k = Ldr_page_row(rec[4]);
                        func_800176A4(data + 0x100, (u16 *)D_800AD168 + (x + (k << 8)), ((rec[6] * rec[5]) >> 4) * 2);
                        k = Ldr_page_row(rec[4]);
                        D_80098868 |= 1 << k;
                    } else {
                        D_8009BE48.x = x;
                        D_8009BE48.y = rec[4];
                        if (D_80098A54 != 10) {
                            D_8009BE48.w = rec[5];
                            D_8009BE48.h = rec[6];
                        } else {
                            D_8009BE48.h = (rec[5] * rec[6]) >> 6;
                            D_8009BE48.w = 0x40;
                        }
                        LoadImage(&D_8009BE48, data + 0x100);
                    }
                    D_800989C8 = 0;
                    goto next;
                case 5:
                    w[2] = rec[3];
                    w[3] = rec[4];
                    w[4] = rec[5];
                    w[5] = rec[6];
                    w[6] = rec[3] * 0x1820 + VAB_AREA;
                    *(u8 *)&w[7] = 1;
                    if (rec[3] == 4) {
                        if (D_800C1CC8[4].id == rec[4]) {
                            *(u8 *)&w[7] = 0;
                        }
                        if (D_80098958 & 0x800) {
                            func_8001B33C();
                            *(u8 *)&w[7] = 1;
                        }
                    }
                    if (*(u8 *)&w[7] == 1) {
                        D_800C1CC8[rec[3]].id = rec[4];
                        D_800C1CC8[rec[3]].w4 = rec[5];
                        if (D_800C1CC8[rec[3]].v != -1) {
                            SsVabClose(D_800C1CC8[rec[3]].v);
                        }
                    }
                    w[1] -= 1;
                    break;
                case 7:
                    w[4] = seq[rec[3]].addr = rec[5] + SEQ_AREA;
                    *(u8 *)&w[5] = 0;
                    if (seq[rec[3]].id != rec[4]) {
                        seq[rec[3]].id = rec[4];
                        *(u8 *)&w[5] = 1;
                    }
                    break;
                case 8:
                    w[5] = seq[rec[3]].addr = rec[6] + SEQ_AREA;
                    *(u8 *)&w[6] = 0;
                    if (seq[rec[3]].id != rec[4]) {
                        seq[rec[3]].id = rec[4];
                        seq[rec[3]].b1 = rec[5];
                        *(u8 *)&w[6] = 1;
                    }
                    break;
                }
                D_800989C8 = D_80098A54 + 1;
                break;
            case 1: /* plain data: w[0] bytes to the address in w[2] */
                if ((u32)w[0] >= 0x800) {
                    func_800176DC(data, PS1_P(u8, w[2]), 0x40);
                    w[0] -= 0x800;
                    w[2] += 0x800;
                } else {
                    dst = PS1_P(u8, w[2]);
                    src = data;
                    while (w[0] != 0) {
                        *dst++ = *src++;
                        w[0] -= 1;
                    }
                }
                w[1] -= 1;
                if (w[1] == 0) {
                    D_800989C8 = 0;
                }
                break;
            case 2: /* an image of 32x32 blocks, one block per sector: origin w[6], w[7], w[8] x w[9] pixels */
                D_8009BE48.x = w[6] + (w[12] << 5);
                D_8009BE48.y = w[7] + (w[13] << 5);
                LoadImage(&D_8009BE48, data);
                w[12] += 1;
                if (w[12] == (s32)((u32)w[8] >> 5)) {
                    w[12] = 0;
                    w[13] += 1;
                    if (w[13] == (s32)((u32)w[9] >> 5)) {
                        D_800989C8 = 0;
                    }
                }
                break;
            case 4: /* the same for a record of type 3: origin w[2], w[3], w[4] x w[5] blocks */
                D_8009BE48.x = w[2] + (w[12] << 5);
                D_8009BE48.y = w[3] + (w[13] << 5);
                LoadImage(&D_8009BE48, data);
                w[12] += 1;
                if (w[12] == w[4]) {
                    w[12] = 0;
                    w[13] += 1;
                    if (w[13] == w[5]) {
                        D_800989C8 = 0;
                    }
                }
                break;
            case 6: /* a sound bank: header copy, then the body through the SPU */
                if (*(u8 *)&w[7] == 0) {
                    w[1] -= 1;
                    if (w[1] == 0) {
                        D_800989C8 = 0;
                    }
                } else if (w[5] >= 0x800) {
                    func_800176DC(data, PS1_P(u8, w[6]), 0x40);
                    w[6] += 0x800;
                    w[5] -= 0x800;
                } else if (w[5] != 0) {
                    func_80017684((s32 *)data, PS1_P(s32, w[6]), w[5] / 4);
                    w[5] = 0;
                    D_800C1CC8[w[2]].v = SsVabOpenHeadSticky(PS1_P(u8, w[2] * 0x1820 + VAB_AREA), w[2], w[4]);
                } else {
                    if (SsVabTransBodyPartly(data, 0x800, D_800C1CC8[w[2]].v) == D_800C1CC8[w[2]].v) {
                        D_800989C8 = 0;
                    }
                    SsVabTransCompleted(1);
                }
                break;
            case 8: /* sequence data (type 7): w[0] bytes to the address in w[4], when w[5] says so */
                if ((u32)w[0] >= 0x800) {
                    if (*(u8 *)&w[5] != 0) {
                        func_800176DC(data, PS1_P(u8, w[4]), 0x40);
                    }
                    w[0] -= 0x800;
                    w[4] += 0x800;
                } else {
                    if (*(u8 *)&w[5] != 0) {
                        dst = PS1_P(u8, w[4]);
                        src = data;
                        while (w[0] != 0) {
                            *dst++ = *src++;
                            w[0] -= 1;
                        }
                    }
                    D_800989C8 = 0;
                }
                break;
            case 9: /* the same for type 8: address w[5], flag w[6] */
                if ((u32)w[0] >= 0x800) {
                    if (*(u8 *)&w[6] != 0) {
                        func_800176DC(data, PS1_P(u8, w[5]), 0x40);
                    }
                    w[0] -= 0x800;
                    w[5] += 0x800;
                } else {
                    if (*(u8 *)&w[6] != 0) {
                        dst = PS1_P(u8, w[5]);
                        src = data;
                        while (w[0] != 0) {
                            *dst++ = *src++;
                            w[0] -= 1;
                        }
                    }
                    D_800989C8 = 0;
                }
                break;
            default:
                break;
            }
        next:
            Cd_ring_flags[D_800987A8] = 0;
            D_800987A8 += 1;
            if (D_800987A8 == 10) {
                D_800987A8 = 0;
            }
        }
        break;
    case 4:
        Cd_request_finish();
        break;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001BB4C);
#endif


/* CdSync callback: moves Cd_state on by one and removes the callback. */
void Cd_sync_cb_advance(void) {
    Cd_state += 1;
    CdSyncCallback(NULL);
}


/* State handler of a seek request (sector arg8): 0 pauses the drive unless it is idle, 1 starts the seek (command 0x16 at the position CdIntToPos(arg8)) with Cd_sync_cb_advance as the sync callback, 2 waits (error flag 2 after 0x96 polls), 3 ends the request. */
void Cd_state_seek(void) {
    u8 pos[8];
    s32 state = Cd_state;

    if (state == 1) {
        goto c1;
    }
    if (state == 0) {
        goto c0;
    }
    if (state == 2) {
        goto c2;
    }
    if (state == 3) {
        goto c3;
    }
    return;
c0:
    if (D_80098964 == 0) {
        Cd_pause_drive();
    }
    Cd_state += 1;
c1:
    if (D_80098964 == 0) {
        return;
    }
    D_800988D0 = 0;
    CdSyncCallback((CdlCB)Cd_sync_cb_advance);
    CdIntToPos(CD_CUR()->arg8, pos);
    Cd_control_retry(0x16, pos, D_80098A98);
    D_80098828 = 0;
    Cd_state += 1;
c2:
    D_80098828 += 1;
    if (D_80098828 == 0x96) {
        Cd_error_flags |= 2;
    }
    return;
c3:
    Cd_request_finish();
}



#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending.
 * Matches only under -fno-expensive-optimizations (docs/hard.md). The per-frame CD supervisor: after an error reset the drive; while
 * reading, poll the status and, once the position reaches the end of the request's range, queue the next chunk or pause; then run the
 * state handler of the current request. */
extern u8 D_80098A9D[]; /* the position bytes of the last result */
extern u32 D_80087680[]; /* per request kind: code address of its state handler */
extern u32 D_800989D8, D_800989B8, D_800989C0;
void Cd_enqueue_4_id(u32 id);

void func_8001C95C(void) {
    if (Cd_error_flags != 0) {
        D_80098964 = 0;
        Cd_mode = 0;
        Cd_error_flags = 0;
        D_800989C8 = 0;
        Cd_state = 0;
        CdSyncCallback(NULL);
        CdReadyCallback(NULL);
        while (CdReset(0) == 0) {
        }
    }
    if (D_800988D0 == 2) {
        Cd_control_b_retry(1, NULL, D_80098A98);
        D_80098AB8[0] = D_80098A98[0];
        if (D_80098A98[0] & 0x20) {
            Cd_control_b_retry(0x11, NULL, D_80098A98);
            D_800989D8 = CdPosToInt(D_80098A9D);
            if (D_800989D8 >= D_800989B0) {
                if (D_800989C0 & 0x40000000) {
                    Cd_enqueue_4_id(D_800989B8);
                } else {
                    Cd_pause_drive();
                }
            }
        }
    }
    PS1_FN(CdStateFn, D_80087680[CD_CUR()->kind])(); /* the table holds code addresses (C1) */
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001C95C);
#endif


/* Ends the request at the head of the queue: every later record moves down one, the state is reset and the tail pointer goes back one record. */
void Cd_request_finish(void) {
    CdRequest *rec = Cd_request_queue;
    CdRequest *tail;

    PC_HOOK(checkpoint);
    while (rec->kind != 0) {
        rec->kind = rec[1].kind;
        rec->file = rec[1].file;
        rec->arg8 = rec[1].arg8;
        rec->argC = rec[1].argC;
        rec += 1;
    }
    tail = CD_TAIL();
    rec->kind = 0;
    D_800989C8 = 0;
    Cd_state = 0;
    Cd_request_tail = PS1_A(tail - 1);
}




/* Pauses the drive (command 9) with Cd_sync_cb as the sync callback; clears the error flags and the ready callback. */
void Cd_pause_plain(void) {
    Cd_error_flags = 0;
    CdReadyCallback(NULL);
    CdSyncCallback(Cd_sync_cb);
    Cd_control_retry(9, NULL, D_80098A98);
}


/* Like Cd_pause_plain, but first fades the CD audio out (mix volume 0x7F down to 1) and sets bit 15 of D_800AD142[0]; also clears D_800988D0 and the status byte D_80098AB8[0]. */
void Cd_pause_drive(void) {
    s32 volume = 0x7F;

    do {
        Cd_set_mix_volume(volume);
        volume--;
    } while (volume > 0);
    Cd_error_flags = 0;
    D_800AD142[0] |= 0x8000;
    CdReadyCallback(NULL);
    CdSyncCallback(Cd_sync_cb);
    Cd_control_retry(9, NULL, D_80098A98);
    D_800988D0 = 0;
    D_80098AB8[0] = 0;
}


/* CdSync callback of a pause: removes itself; on result 2 (complete) sets D_80098964 to 1 and clears D_800988C0, otherwise sets D_800988C0 to 0x80 and error flag 8. */
void Cd_sync_cb(u8 intr, u8 *result) {
    CdSyncCallback(NULL);
    if (intr == 2) {
        D_80098964 = 1;
        D_800988C0 = 0;
    } else {
        D_800988C0 = 0x80;
        Cd_error_flags |= 8;
    }
}

extern s32 D_80098A7C;
extern s32 D_8009881C;
extern u32 D_800987A4; /* the PS1 address the sector data goes to (u32: it keeps its 4 bytes on the PC) */


INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001CC7C);


/* CdReady callback of the read into a buffer: each data-ready sector (interrupt 1) is checked against the expected position (error 0x40); whole 0x800-byte sectors go to the destination D_800987A4 (the first word of the first one is checked against the file table's first4, error 0x20), the last partial sector is copied byte by byte, and the drive is paused when the file is done. Any other interrupt is error 4; an error sets D_800988C0 to 0x80 and removes the callback. */
void Cd_ready_cb_buffer(u8 intr, u8 *result) {
    s32 pos;
    s32 bytes_left;
    u8 *src;
    u8 flags;

    D_80098828 = 0;
    if (intr == 1) {
        CdGetSector(Cd_sector_ring[0].data, 3);
        pos = CdPosToInt(Cd_sector_ring[0].data);
        if (pos != D_80098A7C) {
            flags = Cd_error_flags | 0x40;
            goto fail;
        }
        D_80098A7C = pos + 1;
        if (D_8009881C >= 0x800) {
            CdGetSector(PS1_P(u8, D_800987A4), 0x200);
            if (D_800989C8 == 0) {
                if (Cd_file_table[CD_CUR()->file].first4 != *PS1_P(s32, D_800987A4)) {
                    flags = Cd_error_flags | 0x20;
                    goto fail;
                }
                D_800989C8 = intr;
            }
            D_8009881C -= 0x800;
            if (D_8009881C == 0) {
                CdReadyCallback(NULL);
                CdSyncCallback(Cd_sync_cb);
                Cd_control_retry(9, NULL, D_80098A98);
            } else {
                D_800987A4 += 0x800;
            }
        } else {
            CdGetSector(Cd_sector_ring[0].data, 0x200);
            src = Cd_sector_ring[0].data;
            for (bytes_left = D_8009881C; bytes_left != 0; bytes_left--) {
                *PS1_P(u8, D_800987A4) = *src++;
                D_800987A4 += 1;
            }
            CdSyncCallback(Cd_sync_cb);
            Cd_control_retry(9, NULL, D_80098A98);
            goto ready;
        }
    } else {
        flags = Cd_error_flags | 4;
    fail:
        Cd_error_flags = flags;
        D_800988C0 = 0x80;
    ready:
        CdReadyCallback(NULL);
    }
}



#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending. Not
 * matched (docs/hard.md). Like func_8001CC7C, for the ring-buffer reader: clear the ring flags and the write index, set up the position
 * and size of file `file` and install Cd_ready_cb_ring. */
extern u8 D_80098814[]; /* the read position (CdlLOC) */
extern s32 D_80098A7C;
extern s32 D_8009881C;
void Cd_ready_cb_ring(u8 intr, u8 *result);

void func_8001CF98(s32 file) {
    s32 i;
    s32 lba;

    for (i = 0; i < 10; i++) {
        Cd_ring_flags[i] = 0;
    }
    lba = Cd_file_table[file].lba;
    D_800988C0 = 1;
    D_80098B42 = 7;
    Cd_error_flags = 0;
    D_80098828 = 0;
    D_80098964 = 0;
    Cd_ring_write_idx = 0;
    D_80098A7C = lba;
    CdIntToPos(lba, D_80098814);
    D_8009881C = Cd_file_table[file].size;
    CdReadyCallback(Cd_ready_cb_ring);
    Cd_control_b_retry(6, D_80098814, D_80098A98);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001CF98);
#endif

/* CdReady callback of the ring reader: stores each data-ready sector (checked against the expected position, error 0x40) in the next slot of Cd_sector_ring and marks it in Cd_ring_flags (a slot still full is error 1, another interrupt error 4); when the remaining size D_8009881C is used up, or on an error, it removes the callbacks and pauses the drive. */
void Cd_ready_cb_ring(u8 intr, u8 *result) {
    s32 pos;
    u8 flags;

    D_80098828 = 0;
    if (intr == 1) {
        if (Cd_ring_flags[Cd_ring_write_idx] == 0) {
            CdGetSector(Cd_sector_ring[Cd_ring_write_idx].data, 3);
            pos = CdPosToInt(Cd_sector_ring[Cd_ring_write_idx].data);
            if (pos != D_80098A7C) {
                flags = Cd_error_flags | 0x40;
                goto fail;
            }
            D_80098A7C = pos + 1;
            CdGetSector(Cd_sector_ring[Cd_ring_write_idx].data, 0x200);
            Cd_ring_flags[Cd_ring_write_idx] = 1;
            Cd_ring_write_idx += 1;
            if (Cd_ring_write_idx == 10) {
                Cd_ring_write_idx = 0;
            }
            D_8009881C -= 0x800;
            if (D_8009881C <= 0) {
                CdReadyCallback(NULL);
                Cd_control_retry(9, NULL, D_80098A98);
                CdSyncCallback(Cd_sync_cb);
            }
        } else {
            D_800988C0 = 0x80;
            Cd_error_flags |= 1;
            goto done;
        }
    } else {
        flags = Cd_error_flags | 4;
    fail:
        Cd_error_flags = flags;
        D_800988C0 = 0x80;
    done:
        CdReadyCallback(NULL);
        CdSyncCallback(Cd_sync_cb);
        Cd_control_retry(9, NULL, D_80098A98);
    }
}

/* CdControl(cmd, param, result), after waiting for the previous command (CdSync) and repeated until accepted. */
void Cd_control_retry(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControl(cmd, param, result) == 0) {
    }
}

/* CdControlB(cmd, param, result), after waiting for the previous command (CdSync) and repeated until accepted. */
void Cd_control_b_retry(u8 cmd, u8 *param, u8 *result) {
    while (CdSync(1, result) == 0) {
    }
    while (CdControlB(cmd, param, result) == 0) {
    }
}

/* Sends Setmode (command 0xE) with `mode` when it differs from Cd_mode; D_80098828 becomes 2 (a 2-tick wait) when the double-speed bit 0x80 changes, else 0. */
void Cd_set_mode(u8 mode) {
    D_80098828 = 0;
    if (Cd_mode != mode) {
        if ((Cd_mode & 0x80) != (mode & 0x80)) {
            D_80098828 = 2;
        }
        Cd_mode = mode;
        Cd_control_b_retry(0xE, &Cd_mode, D_80098A98);
    }
}

extern u8 D_800AD140[];
extern u8 D_800AD154;
extern u8 D_800AD155;
extern u8 D_800AD156;
extern u8 D_800AD157;

/* Sets the CD audio mix to level `vol` (CdMix): all four volumes when bit 0 of D_800AD142[0] is set (mono), else left to left and right to right only (stereo). */
void Cd_set_mix_volume(u8 vol) {
    u8 *base = D_800AD140;

    if (D_800AD142[0] & 1) {
        D_800AD154 = vol;
        D_800AD155 = vol;
        D_800AD156 = vol;
        D_800AD157 = vol;
    } else {
        D_800AD154 = vol;
        D_800AD155 = 0;
        D_800AD156 = vol;
        D_800AD157 = 0;
    }
    CdMix((CdlATV *)(base + 0x14));
}

/* Appends a kind-4 request: a ranged read of file `file` starting at sector offset `offset` (arg8). */
void Cd_enqueue_4(s32 file, s32 offset) {
    CdRequest *rec = CD_TAIL();

    rec->kind = 4;
    rec->file = file;
    rec->arg8 = offset;
    Cd_request_tail = PS1_A(rec + 1);
}

/* Appends a kind-6 request for file `file`. */
void Cd_enqueue_6(s32 file) {
    CdRequest *rec = CD_TAIL();

    rec->kind = 6;
    rec->file = file;
    Cd_request_tail = PS1_A(rec + 1);
}

/* Appends a kind-1 request: read file `file` into the buffer at PS1 address `dest` (arg8). */
void Cd_enqueue_1(s32 file, s32 dest) {
    CdRequest *rec = CD_TAIL();

    rec->kind = 1;
    rec->file = file;
    rec->arg8 = dest;
    Cd_request_tail = PS1_A(rec + 1);
}

/* Appends a kind-2 request (file `file`, state routine index `routine` in arg8, extra word `extra`); when `routine` is 1 the kind-2 requests with routine 1 queued behind the head are removed first, each by shifting the later records down; the scan then steps on without testing the record that moved into the slot, so a match directly after another match stays queued. */
void Cd_enqueue_2(s32 file, s32 routine, s32 extra) {
    CdRequest *rec;
    CdRequest *dst;
    CdRequest *end;
    CdRequest *tail;

    if (routine == 1) {
        for (rec = &Cd_request_queue[1]; rec < CD_TAIL(); rec += 1) {
            if (rec->kind == 2 && rec->arg8 == 1) {
                end = CD_TAIL();
                for (dst = rec; dst + 1 < end; dst += 1) {
                    dst->kind = dst[1].kind;
                    dst->file = dst[1].file;
                    dst->arg8 = dst[1].arg8;
                    dst->argC = dst[1].argC;
                }
                Cd_request_tail = PS1_A(CD_TAIL() - 1);
            }
        }
    }
    tail = CD_TAIL();
    tail->kind = 2;
    tail->file = file;
    tail->arg8 = routine;
    tail->argC = extra;
    Cd_request_tail = PS1_A(tail + 1);
}

/* Two tables in the EXE's data, indexed by the top bits of a chunk id (extent unknown). Their entries are addresses
 * read verbatim (C1: u32, followed with PS1_P): D_80088F9C[sel] is the address of an array of file table indices,
 * D_80088EF8[sel] the address of an array of addresses of record arrays (two words per record); both arrays are
 * indexed by bits 16..27 of the id. */
extern u32 D_80088F9C[];
extern u32 D_80088EF8[];
extern u32 D_800989B8;
extern u32 D_800989BC;
extern u32 D_800989C0;

/* Appends a kind-4 request for chunk id `id` (bits 28..29 pick the tables D_80088F9C / D_80088EF8, bits 16..27 the entry, the low 16 bits the record; bit 30 is kept as a flag in the end offset), and remembers the id in D_800989B8 and the range of the current request in D_800989BC / D_800989C0. */
void Cd_enqueue_4_id(u32 id) {
    /* word accesses, not CdRequest fields: with fields cc1 schedules the D_800989B8/BC/C0 stores differently */
    u32 *node = (u32 *)CD_TAIL();
    u32 sel = (id >> 28) & 3;
    u32 idx = (id << 4) >> 20;
    u32 flag = id & 0x40000000;
    u32 *words;
    u32 current_range_start;
    u32 current_range_end;

    D_800989B8 = id;
    node[0] = 4;
    id &= 0xFFFF;
    words = PS1_P(u32, D_80088F9C[sel]);
    node[1] = words[idx];
    words = PS1_P(u32, PS1_P(u32, D_80088EF8[sel])[idx]);
    node[2] = words[id * 2];
    node[3] = words[id * 2 + 1] | flag;
    current_range_start = *(u32 *)((u8 *)CD_CUR() + 8);
    D_800989BC = current_range_start;
    current_range_end = *(u32 *)((u8 *)CD_CUR() + 12);
    Cd_request_tail = PS1_A(node + 4);
    D_800989C0 = current_range_end;
}


void Cd_enqueue_7(s32 arg0);

/* Looks chunk `id` up as Cd_enqueue_4_id does and appends a kind-7 request for its start sector (the file's first sector plus the low 24 bits of the record's first word). */
void func_8001D648(u32 id) {
    u32 sel = id >> 28;
    u32 *words = PS1_P(u32, D_80088F9C[sel]);
    u32 *recs = PS1_P(u32, D_80088EF8[sel]);
    u32 idx = (id << 4) >> 20;
    u32 file;

    id &= 0xFFFF;
    file = words[idx];
    words = PS1_P(u32, recs[idx]);
    Cd_enqueue_7(Cd_file_table[file].lba + (words[id * 2] & 0xFFFFFF));
}

/* Appends a kind-7 request for sector `sector`, after removing the kind-7 requests queued behind the head, each by shifting the later records down; the scan then steps on without testing the record that moved into the slot, so a kind-7 request directly after another one stays queued. */
void Cd_enqueue_7(s32 sector) {
    CdRequest *rec;
    CdRequest *dst;
    CdRequest *tail;
    s32 zero;

    for (rec = &Cd_request_queue[1]; rec < CD_TAIL(); rec += 1) {
        if (rec->kind == 7) {
            for (dst = rec; dst + 1 < CD_TAIL(); dst += 1) {
                zero = 0;
                (&dst->kind)[zero] = dst[1].kind;
                dst->file = dst[1].file;
                dst->arg8 = dst[1].arg8;
                dst->argC = dst[1].argC;
            }
            Cd_request_tail = PS1_A(CD_TAIL() - 1);
        }
    }
    tail = CD_TAIL();
    tail->kind = 7;
    tail->arg8 = sector;
    Cd_request_tail = PS1_A(tail + 1);
}

/* Appends a kind-7 request for the first sector of file `file`. */
void Cd_enqueue_7_file(s32 file) {
    Cd_enqueue_7(Cd_file_table[file].lba);
}

void func_80012E98(s32 arg0);

/* Waits, handing control to the main thread each frame, until the request queue is empty. */
void Cd_wait_idle(void) {
    while (CD_TAIL() != Cd_request_queue) {
        func_80012E98(1);
    }
}

/* Nonzero while the request queue is not empty. */
s32 Cd_is_busy(void) {
    return CD_TAIL() != Cd_request_queue;
}

extern u8 D_80098788;

/* Sets D_80098788 to `value` unless it is already nonzero. */
void func_8001D854(u8 value) {
    if (D_80098788 == 0) {
        D_80098788 = value;
    }
}

/* Bit 0x20 (reading) of the last drive status byte D_80098AB8[0]. */
s32 func_8001D878(void) {
    return D_80098AB8[0] & 0x20;
}

void func_8001D888(s32 arg0) { /* the one caller passes 1; unused */
    while (Cd_is_busy() != 0) {
        func_80012E98(1);
    }
}

extern u8 Sce_flag[]; /* the scenario flag bits, 0x100 bytes */
extern u8 D_800B6130[];
void func_80067E18(void);
void func_80067E4C(void);

/* mode 0: clears the 64 words of the scene flags Sce_flag and calls func_80067E18 and func_80067E4C; otherwise copies D_800B6130 into Sce_flag (func_800176DC, count 8). */
void func_8001D8C0(s32 mode) {
    if (mode == 0) {
        s32 *flag_word = (s32 *)Sce_flag; /* PS1-layout: the 64 words of the flag area */
        s32 words_left = 0x3F;

        do {
            *flag_word++ = 0;
        } while (--words_left >= 0);
        func_80067E18();
        func_80067E4C();
    } else {
        func_800176DC(D_800B6130, Sce_flag, 8);
    }
}

extern s32 D_800BE438[16];
extern s32 D_800989F8, D_800989FC, D_80098A00;
extern u8 D_800C4C48[]; /* the record func_8001DDE4 sets up, 0x60+ bytes (PS1-layout); its first word is cleared here */

/* mode 0 also clears the 16 words at D_800BE438; always clears the first word of the record D_800C4C48 and the words D_800989F8, D_800989FC and D_80098A00. */
void func_8001D928(s32 mode) {
    s32 i;
    s32 *word;

    if (mode == 0) {
        word = D_800BE438;
        i = 15;
        do {
            *word = 0;
            i--;
            word++;
        } while (i >= 0);
    }
    *(s32 *)D_800C4C48 = 0;
    D_800989F8 = 0;
    D_800989FC = 0;
    D_80098A00 = 0;
}

extern u8 D_800C1B63[]; /* inside Game_work (+0x53) */ /* extent unknown; incomplete array preserves absolute addressing */

/* Adds 1 to the byte Game_work + 0x53. */
void func_8001D974(void) {
    D_800C1B63[0] += 1;
}

typedef void RecFn(u8 *rec);
extern s8 D_800C356C[];   /* nonzero: skip the stage hook below */
extern u32 D_80088FA8[]; /* per stage: PS1 code address of a routine run while the record D_800C4C48 is idle */
extern u32 D_80089024[]; /* per record mode (byte +1 of D_800C4C48): PS1 code address of its handler */

/* Per-frame step of the record at D_800C4C48 (byte 0: nonzero while a transition is running, byte 1: its mode, 0xFF = none). While idle
 * it runs the stage's routine; then the mode's handler gets the record; when the transition has ended it clears the mode's flag 0x380 + mode. */
void func_8001D990(void) {
    u8 *rec = D_800C4C48;

    if (rec[0] == 0) {
        if (D_800C356C[0] == 0) {
            PS1_FN(ModeFn, D_80088FA8[Game_stage])();
        }
        if (rec[0] == 0) {
            return;
        }
    }
    if (rec[1] != 0xFF) {
        PS1_FN(RecFn, D_80089024[rec[1]])(rec);
    }
    if (rec[0] == 0) {
        func_8001DA8C(rec[1] + 0x380);
    }
}

/* Whether scene flag `flag` is set (bit flag & 7 from the top of byte flag >> 3 of Sce_flag). */
s32 func_8001DA58(u32 flag) {
    u8 pad[8]; /* unused: only reproduces the original's 8-byte stack frame */
    s32 bit = flag & 7;
    s32 idx = flag >> 3;
    s32 mask = 0x80 >> bit;

    return (Sce_flag[idx] & mask) != 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001DA8C.c (pc_functest); the boot-rung RAM compare (M7) is pending. */
/* Matching stopped at 12 differing lines: the target does not fill the first branch's delay slot (the store stays above the compare);
 * the permuter's only better result read an uninitialised variable (docs/hard.md). The form tried: `u32 n`, a `u8 *p` and a `s8 *sum`. */
extern u8 D_800B5604[]; /* thirty-two slots, each a flag number + 1 or 0 for free */
extern s8 D_800B531C[]; /* mode 12's byte (an array in every unit; this body is FUNCTIONAL, the address is a pointer anyway) */

/* Set scene flag n (bit n & 7 from the top of byte n >> 3 of the flag array), then apply the flags that follow from it:
 * a flag in 0x500..0x51F is recorded in the first free slot of D_800B5604, 0x53A..0x53C recompute D_800B531C, and the flags
 * of 0x500..0x57F set or clear their dependants (n + 0x80 and fixed ones). */
void func_8001DA8C(u32 n) {
    s32 i;
    u32 v;
    s8 *sum;

    Sce_flag[n >> 3] |= 0x80 >> (n & 7);
    if ((n - 0x500) < 0x20) {
        for (i = 0; i < 0x20; i++) {
            if (D_800B5604[i] == 0) {
                D_800B5604[i] = n + 1;
                break;
            }
        }
    }
    sum = D_800B531C;
    if (*sum != 0 && (n - 0x53A) < 3) {
        *sum = func_8001DA58(0x53A) + func_8001DA58(0x53B) + func_8001DA58(0x53C);
    }
    v = n - 0x500;
    if (v < 0x80) {
        if (v < 0x20) {
            func_8001DA8C(n + 0x80);
        } else if ((n - 0x520) < 0x20) {
            if (n == 0x528) {
                func_8001DA8C(0x582);
                func_8001DA8C(0x583);
                func_8001DA8C(0x584);
                func_8001DA8C(0x585);
                func_8001DA8C(0x586);
                func_8001DA8C(0x587);
                func_8001DA8C(0x5C1);
                func_8001DA8C(0x5C2);
            }
            if (n == 0x53A) {
                func_8001DCD0(0x5BA);
                func_8001DA8C(0x5BB);
            }
            if (n == 0x53B) {
                func_8001DCD0(0x5BB);
                func_8001DA8C(0x5BC);
            }
            if (n == 0x53C) {
                func_8001DCD0(0x5BC);
            }
            return;
        } else if ((n - 0x540) < 4) {
            func_8001DA8C(n + 0x80);
        } else if ((n - 0x544) < 0x14) {
            return;
        } else if ((n - 0x558) < 0x28) {
            func_8001DA8C(n + 0x80);
        }
    }
    if (n == 0x2A) {
        func_8001DA8C(0x580);
        func_8001DA8C(0x581);
        func_8001DA8C(0x5C3);
    }
    if (n == 0x51) {
        func_8001DA8C(0x5BA);
        func_8001DA8C(0x588);
        func_8001DA8C(0x589);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DA8C);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001DCD0.c (pc_functest: every flag 0..0xFFF, the range 0x500..0x51F, both lists with duplicates and neighbours); the title-rung RAM compare (M7) is pending.
 * Matching stopped at 22 differing lines (register allocation of the two search loops and where the flag store lands). */
extern u8 D_800B5600[]; /* a 3-byte list of the scenario flags (minus 0x4FF) set at the moment */
extern u8 D_800B5604[]; /* a 0x20-byte list of the same */

/* Clears scenario flag arg0; for the flags 0x500..0x51F it also removes its entry (arg0 - 0x4FF) from the two lists at D_800B5604
 * (0x20 bytes) and D_800B5600 (3 bytes). */
void func_8001DCD0(u32 arg0) {
    s32 i;
    u8 *flag = &Sce_flag[arg0 >> 3];

    *flag &= ~(0x80 >> (arg0 & 7));
    if (arg0 - 0x500 < 0x20) {
        for (i = 0; i < 0x20; i++) {
            if (D_800B5604[i] == arg0 - 0x4FF) {
                D_800B5604[i] = 0;
                break;
            }
        }
        for (i = 0; i < 3; i++) {
            if (D_800B5600[i] == arg0 - 0x4FF) {
                D_800B5600[i] = 0;
                break;
            }
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DCD0);
#endif

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DD88);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DDC0);

extern u8 D_800C4C49, D_800C4C51, D_800C4C52, D_800C4C53;
extern s32 D_800C4C54, D_800C4C58, D_800C4C5C, D_800C4C60, D_800C4C64, D_800C4CEC;

/* Unless the player's life (the halfword D_800B521E, Player_work + 0x6E; read through the record in place, this unit is -G0) is negative: starts a transition of mode `mode` on the record D_800C4C48 (byte 0 = 1, byte 1 = mode, the other fields cleared, a 16-word block cleared). */
void func_8001DDE4(s32 mode) {
    u8 *rec;
    s32 *clear_word;
    s32 i;

    if (((PL_WORK *)D_800B51B0)->life >= 0) {
        i = 15;
        rec = D_800C4C48;
        clear_word = (s32 *)(rec + 0x3C);
        *rec = 1;
        D_800C4C51 = 0;
        D_800C4C50 = 0;
        D_800C4C49 = mode;
        D_800C4C58 = 0;
        D_800C4C54 = 0;
        D_800C4C64 = 0;
        D_800C4C60 = 0;
        D_800C4C5C = 0;
        D_800C4C4C = 0;
        D_800C4C53 = 0;
        D_800C4C52 = 0;
        D_800C4CEC = 0;
        do {
            clear_word[9] = 0;
            i--;
            clear_word--;
        } while (i >= 0);
    }
}

extern s8 D_800C1B6A;
extern u16 D_800C0C2A;

/* Nonzero when the flag D_800C1B6A is set or the event D_800C4C49 + 0x380 is, and bit 3 of the pad word D_800C0C2A is held. */
s32 func_8001DE84(void) {
    if (D_800C1B6A != 0 || func_8001DA58(D_800C4C49 + 0x380) != 0) {
        if (D_800C0C2A & 8) {
            return 1;
        }
    }
    return 0;
}

/* Does nothing. It is the filler entry of many handler tables of the overlays, which call it as void(TitleCtl *) (the title
 * dispatch, 38 tables), void(StgRec *) (51) or void(s32 *) (6): the PS1 passes whatever a0 holds and nothing is read. One definition has
 * one type, so this one has the title one; on the PC the other two types call their own twins (func_8001DEDC_stg, func_8001DEDC_s32,
 * src/pc/runtime/fntwins.c), which PS1_FN picks by the call type, and tools/tablecheck.py knows them. */
void func_8001DEDC(TitleCtl *arg0) {
}

extern s32 D_800988E8;
extern s32 D_800ACDBC;

/* Clears the 32-word block that ends at D_800ACDBC (its last word), last word first. D_800ACDBC is one s32 as far as C
 * knows, so the cursor is a PS1 address, translated per store (a pointer before the scalar would be out of its bounds on the PC). */
void func_8001DEE4(void) {
    u32 p;
    s32 i;

    D_800988E8 = 0;
    i = 0x1F;
    p = PS1_A(&D_800ACDBC);
    do {
        *PS1_P(s32, p) = 0;
        i--;
        p -= 4;
    } while (i >= 0);
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DF10);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001DFEC);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E068);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E20C);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E390);

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E3F0);

/* Sets (`set` nonzero) or clears scene flag slot + 0x7E0, and sets (`set` and `set_both` both nonzero) or clears scene flag slot + 0x7C0. */
void func_8001E460(s32 slot, s32 set, s32 set_both) {
    if (set != 0) {
        func_8001DA8C(slot + 0x7E0);
        if (set_both != 0) {
            func_8001DA8C(slot + 0x7C0);
            return;
        }
    } else {
        func_8001DCD0(slot + 0x7E0);
    }
    func_8001DCD0(slot + 0x7C0);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by pc_functest (src/pc/functest/func_8001E4C4.c). The match attempt (and 5 min of the
 * permuter) stopped at 6 differing lines: the counter is in s2 and the second pointer in s1, where the original has them the other way round. Applies
 * the eight pairs of bytes (a, b) of two tables to func_8001E460 (a, b & 1, (b >> 1) & 1) for b != 0xFF, up to the first zero byte of the first table. */
void func_8001E4C4(u8 *arg0, u8 *arg1) {
    s32 i = 0;

    do {
        u8 a = *arg0;
        u8 b;

        if (a == 0) {
            return;
        }
        b = *arg1;
        if (b != 0xFF) {
            func_8001E460(a, b & 1, (b >> 1) & 1);
        }
        arg1++;
        i++;
        arg0++;
    } while (i < 8);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E4C4);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u8 D_800BC730[], D_800BC733, D_800BC739; /* D_800BC730: an object record (PS1-layout) */
extern u32 D_800C4C6C[];
extern s32 D_800BC740, D_800BC748, D_800BC7D0, D_800BC7D4, D_800BC7D8, D_800BC7E0, D_800BC7E4, D_800BC7E8;
void func_80038324(s32 *arg0, s32 arg1, s32 arg2, s32 arg3);
void func_800384A4(s32 *arg0, s32 *arg1, s32 arg2, void *arg3);

/* Works out the camera's position (arg a) and the object's (arg b), each as 16.16 sums shifted down: a is the current vector plus its
 * offset, or, while D_800BC733 is set, the target object's position (the table D_800C4C6C, indexed by D_800BC739) plus the offset, which
 * is stored back as the current vector. Then calls func_80038324 (object byte +8 zero) or func_800384A4. */
void func_8001E550(void) {
    s32 a[4]; /* a VECTOR: the callees copy/read four words (func_80038324, func_80037FB4's vec[3]) */
    s32 b[3];
    s32 z, c;
    u8 *obj = D_800BC730;

    /* The original leaves this fourth stack word uninitialised, so a[3] reaches D_800A39A0 / D_80098678[3] with whatever the stack held;
     * zero here is a deliberate value, and the boot RAM compare may see that word differ. */
    a[3] = 0;

    if (D_800BC733 == 0) {
        s32 x = D_800BC740 + D_800BC7D0;
        s32 y = D_800BC744[0] + D_800BC7D4;

        a[0] = x >> 16;
        a[1] = y >> 16;
        z = D_800BC748 + D_800BC7D8;
    } else {
        u8 *t = PS1_P(u8, D_800C4C6C[D_800BC739]);

        D_800BC740 = *(s32 *)(t + 0x1C) + D_800BC7E0; /* PS1-layout */
        D_800BC744[0] = *(s32 *)(t + 0x20) + D_800BC7E4;
        a[0] = D_800BC740 >> 16;
        a[1] = D_800BC744[0] >> 16;
        z = *(s32 *)(t + 0x24) + D_800BC7E8;
        D_800BC748 = z;
    }
    a[2] = z >> 16;
    if (obj[8] == 0) {
        func_80038324(a, *(s16 *)(obj + 0x4A), *(s16 *)(obj + 0x42), *(s16 *)(obj + 0x46)); /* PS1-layout */
        return;
    }
    b[0] = (*(s32 *)(obj + 0x70) + *(s32 *)(obj + 0xA0)) >> 16;
    b[1] = (*(s32 *)(obj + 0x74) + *(s32 *)(obj + 0xA4)) >> 16;
    c = *(s32 *)(obj + 0xA8);
    b[2] = (*(s32 *)(obj + 0x78) + c) >> 16;
    func_800384A4(a, b, c, obj);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E550);
#endif

extern u8 D_800A395C, D_800BC738;
extern s32 D_800A39A0, D_800A39A4, D_800A39A8, D_800A396C, D_800A3968, D_800A3964;
extern s32 D_800BC7D0, D_800BC7D4, D_800BC7D8, D_800BC748, D_800BC750, D_800BC754, D_800BC758, D_800BC770, D_800BC774, D_800BC778;
extern s32 D_800BC740, D_800BC780, D_800BC784, D_800BC788, D_800BC7B0, D_800BC7B4, D_800BC7B8;
void func_800398E0(s32 arg0);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check and by the native test src/pc/functest/func_8001E6C0.c (pc_functest: all 18 stores with every input edge, the byte store at D_800BC738, the swapped angles); the title-rung RAM compare (M7) is pending.
 * Matching stopped at 23 differing lines (load scheduling only; the permuter reached score 100 of 1015 with a no-op, 4 min). */
/* Starts the scene's camera move to the target (arg0, arg1, arg2) (each a 16.16 value from a halfword): mode 3, clears the two three-word
 * rate groups and the flag, copies the current vector D_800A39A0.. and the three angles (low 12 bits) to the move's start values and calls
 * func_800398E0(0). */
void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2) {
    s32 x, y, a;

    D_800A395C = 3;
    x = D_800A39A0;
    y = D_800A39A4;
    D_800BC7D0 = arg0 << 16;
    a = D_800A396C;
    D_800BC7D4 = arg1 << 16;
    D_800BC7D8 = arg2 << 16;
    D_800BC758 = 0;
    D_800BC754 = 0;
    D_800BC750 = 0;
    D_800BC788 = 0;
    D_800BC784 = 0;
    D_800BC780 = 0;
    D_800BC7B8 = 0;
    D_800BC7B4 = 0;
    D_800BC7B0 = 0;
    D_800BC738 = 0;
    D_800BC740 = x << 16;
    D_800BC774 = (a & 0xFFF) << 16;
    D_800BC744[0] = y << 16;
    D_800BC748 = D_800A39A8 << 16;
    D_800BC770 = (D_800A3968 & 0xFFF) << 16;
    D_800BC778 = (D_800A3964 & 0xFFF) << 16;
    func_800398E0(0);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E6C0);
#endif

extern s32 D_800BC740;
extern s32 D_800BC748;

/* Stores x, y and z as the 16.16 fixed-point triple at D_800BC740 / D_800BC744 / D_800BC748. */
void func_8001E7E4(s32 x, s32 y, s32 z) {
    D_800BC740 = x << 16;
    D_800BC744[0] = y << 16;
    D_800BC748 = z << 16;
}

extern s32 D_800BC770;
extern s32 D_800BC774;
extern s32 D_800BC778;

/* Stores x, y and z as the 16.16 fixed-point triple at D_800BC770 / D_800BC774 / D_800BC778. */
void func_8001E810(s32 x, s32 y, s32 z) {
    D_800BC770 = x << 16;
    D_800BC774 = y << 16;
    D_800BC778 = z << 16;
}

extern s32 D_800891F0[]; /* the four base angles, 0x800 = half a turn */

/* The heading of the vector (x1 - x0, z1 - z0) (halfword positions) as a 12-bit angle (0x1000 a full turn): the quadrant s (bit 1 dx < 0, bit 0 dz < 0) picks the base
 * angle from the table, catan of |dz| / |dx| (4.12) is added or taken off; dx == 0 gives 0x800 or -0x800 by the sign of dz. */
s32 func_8001E83C(s32 x0, s32 z0, s32 x1, s32 z1) {
    s32 dx = (s16)x1 - (s16)x0;
    s32 dz = (s16)z1 - (s16)z0;
    s32 num = dz << 12;
    s32 q = 0;

    if (dx < 0) {
        dx = -dx;
        q = 2;
    }
    if (num < 0) {
        num = -num;
        q++;
    }
    if (dx == 0) {
        return (1 - q) << 11;
    }
    if (q == 0 || q == 3) {
        return D_800891F0[q] - catan(num / dx);
    }
    return catan(num / dx) + D_800891F0[q];
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
u8 *func_80031418(void);
u8 *func_80031498(void);
u8 *func_80031518(void);
u8 *func_80031734(void);

/* Allocates an actor of class c (0x20, 0x40, 0x60 or 0xE0; anything else gives 0) from its pool, marks it live (byte +0 = 1, byte +2 = b, flag
 * 0x20 of +6) and fills it from the spawn extra block d: the classes 0x20/0x40/0x60 take the word +0 to +0x14, the halfwords +4 and +6 to +0x18
 * and +0x56, clear +0x54 and +0x58 and make the 16.16 position +0x1C/+0x20/+0x24 from the halfwords +0, +2 and +4; class 0xE0 copies the two
 * words to +0x38 and +0x3C. The actor's address goes to the slot a of the table D_800C4C6C. Returns the actor (0 if the pool is full). */
u8 *func_8001E968(s32 a, s32 b, s32 c, u8 *d) {
    u8 *act;
    u16 h4;

    switch (c) {
    case 0x20:
        act = func_80031418();
        break;
    case 0x40:
        act = func_80031498();
        break;
    case 0x60:
        act = func_80031518();
        break;
    case 0xE0:
        act = func_80031734();
        break;
    default:
        return 0;
    }
    if (act == 0) {
        return 0;
    }
    act[0] = 1;
    act[2] = b;
    act[6] |= 0x20;
    if (c == 0xE0) {
        *(s32 *)(act + 0x38) = *(s32 *)d; /* PS1-layout */
        *(s32 *)(act + 0x3C) = *(s32 *)(d + 4);
    } else {
        *(s32 *)(act + 0x14) = *(s32 *)d;
        h4 = *(u16 *)(d + 4); /* read before the zero stores, as the asm (d can be act + 0x50 / + 0x54) */
        *(s16 *)(act + 0x54) = 0;
        *(s16 *)(act + 0x58) = 0;
        *(u16 *)(act + 0x18) = h4;
        *(u16 *)(act + 0x56) = *(u16 *)(d + 6);
        *(s32 *)(act + 0x1C) = *(s16 *)d << 16;
        *(s32 *)(act + 0x20) = *(s16 *)(d + 2) << 16;
        *(s32 *)(act + 0x24) = *(s16 *)(d + 4) << 16;
    }
    D_800C4C6C[a] = PS1_A(act);
    return act;
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001E968);
#endif

u8 *func_8001E968(s32 a, s32 b, s32 c, u8 *d);

/* Spawns an actor from a spawn record (kind +0, +1, class +3, extra block +0xC). For classes 0x20, 0x40, 0x60 and 0xE0 the new
 * actor also gets bytes +3 and +4 from the record's +4 and +2 and the word at +0xC from its +8. Returns the actor (0 if none). */
u8 *func_8001EAE8(u8 *arg0) {
    u8 *act;
    s32 cls;

    act = func_8001E968(arg0[0], arg0[1], arg0[3], arg0 + 0xC); /* PS1-layout */
    if (act == 0) {
        return 0;
    }
    cls = arg0[3];
    switch (cls) {
    case 0x20:
    case 0x40:
    case 0x60:
    case 0xE0:
        act[3] = arg0[4];
        act[4] = arg0[2];
        *(s32 *)(act + 0xC) = *(s32 *)(arg0 + 8);
        break;
    }
    return act;
}

INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001EB98);

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the title-rung RAM compare (M7) is pending. */
extern u32 D_800BC7F0; /* the address of a word that is -1 while the script is stopped */
void func_8003697C(void);
void func_800369C0(void);
void func_80036A1C(void);

#define OW(o) (*(s32 *)(obj + (o)))
#define SCENE_W(o) (*(u32 *)(D_800C4C48 + (o)))
/* Loads a 3-word vector command (after its head word) into the object's words at a, b and c and steps the script past it. */
#define LOAD_VEC(a, b, c)             \
    OW(a) = sc[1];                    \
    OW(b) = sc[2];                    \
    sc3 = sc[3]; /* before the step: the script can lie on the word +0xC0, as in the asm */ \
    PS1_ORDER();                      \
    *(u32 *)(obj + 0xC0) += 0x10;     \
    OW(c) = sc3

/* The camera script player for the object D_800BC730 (PS1-layout; the script pointer is the PS1 address in its word at +0xC0), unless the
 * word D_800BC7F0 points to is -1: runs commands until one blocks. A command is a word whose top byte is the opcode: 0 waits until the scene
 * record's frame word (+0x14) reaches the low 24 bits (an unlisted opcode does nothing and is read again, as in the original); 1 and 2 wait for the scene's bytes +8 / +9 (operand byte) and
 * words +0x18 / +0x1C (operand halfword); 3 and 4 set the object byte +8, 5 and 6 its byte +3; 0x10..0x16 load a 16-byte vector command into
 * the object's position, rate or camera words (0x10 and 0x14 also set byte +3, 0x14 its byte +9); 0x20..0x22 call the fog set-ups; 0xFF stops. Then
 * the three position vectors (+0x10, +0x40, +0x70) are advanced by their rates (+0x20, +0x50, +0x80). */
void func_8001EC0C(void) {
    u8 *obj = D_800BC730;
    s32 done;

    if (PS1_P(s32, D_800BC7F0)[0] != -1) {
        done = 0;
        do {
            u32 *sc = PS1_P(u32, *(u32 *)(obj + 0xC0));
            u32 w = sc[0];
            u32 sc3;

            switch (w >> 24) {
            case 1:
                if (D_800C4C48[8] == ((w & 0xFF0000) >> 16) && SCENE_W(0x18) == (w & 0xFFFF)) {
                    *(u32 *)(obj + 0xC0) += 4;
                } else {
                    done = 1;
                }
                break;
            case 2:
                if (D_800C4C48[9] == ((w & 0xFF0000) >> 16) && SCENE_W(0x1C) == (w & 0xFFFF)) {
                    *(u32 *)(obj + 0xC0) += 4;
                } else {
                    done = 1;
                }
                break;
            case 3:
                obj[8] = 0;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 4:
                obj[8] = 1;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 5:
                obj[3] = 0;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 6:
                obj[3] = 1;
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0x10:
                obj[3] = 0;
                LOAD_VEC(0x10, 0x14, 0x18);
                break;
            case 0x11:
                LOAD_VEC(0x40, 0x44, 0x48);
                break;
            case 0x12:
                LOAD_VEC(0x20, 0x24, 0x28);
                break;
            case 0x13:
                LOAD_VEC(0x50, 0x54, 0x58);
                break;
            case 0x14:
                obj[3] = 1;
                obj[9] = (w & 0xFF0000) >> 16;
                LOAD_VEC(0xB0, 0xB4, 0xB8);
                break;
            case 0x15:
                LOAD_VEC(0x70, 0x74, 0x78);
                break;
            case 0x16:
                LOAD_VEC(0x80, 0x84, 0x88);
                break;
            case 0x20:
                func_8003697C();
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0x21:
                func_800369C0();
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0x22:
                func_80036A1C();
                *(u32 *)(obj + 0xC0) += 4;
                break;
            case 0xFF:
                done = 1;
                break;
            case 0:
                if (SCENE_W(0x14) >= (w & ((1u << 24) - 1))) { /* a 24-bit frame count, not a tag address */
                    *(u32 *)(obj + 0xC0) += 4;
                } else {
                    done = 1;
                }
                break;
            default:
                break; /* an unlisted opcode neither advances nor stops: the original spins on it */
            }
        } while (done == 0);
    }
    OW(0x10) += OW(0x20);
    OW(0x14) += OW(0x24);
    OW(0x18) += OW(0x28);
    OW(0x40) += OW(0x50);
    OW(0x44) += OW(0x54);
    OW(0x48) += OW(0x58);
    OW(0x70) += OW(0x80);
    OW(0x74) += OW(0x84);
    OW(0x78) += OW(0x88);
}
#undef OW
#undef SCENE_W
#undef LOAD_VEC
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001EC0C);
#endif

/* One step of the scene script player: bumps the four frame counters, and when the current record's frame (the halfword at +2, -1 ends the
 * script) is reached steps to the next 8-byte record, resetting the counters for a new first byte (+8) or second byte (+9) of it. D_800C4CEC
 * holds the address of the current record. */
void func_8001F070(void) {
    u8 *cur = PS1_P(u8, D_800C4CEC);
    s32 n;
    u8 b;

    D_800C4C5C++;
    D_800C4C60++;
    D_800C4C64++;
    n = ++D_800C4C58;
    if (*(s16 *)(cur + 2) != -1 && *(s16 *)(cur + 2) == n) { /* PS1-layout */
        D_800C4CEC = PS1_A(cur + 8);
        if (D_800C4C50 != cur[8]) {
            D_800C4C60 = 0;
            D_800C4C64 = 0;
        }
        D_800C4C50 = cur[8];
        if (D_800C4C51 != cur[9]) {
            D_800C4C64 = 0;
        }
        b = cur[9];
        D_800C4C58 = 0;
        D_800C4C51 = b;
    }
}

/* The advance of func_8001F070 without its counter test: steps D_800C4CEC to the record 8 bytes on, resets the counters D_800C4C60/D_800C4C64 when the byte at +0x08 (D_800C4C50)
 * changes and D_800C4C64 when the byte at +0x09 (D_800C4C51) changes, and clears D_800C4C58. */
void func_8001F158(void) {
    u8 *cur = PS1_P(u8, D_800C4CEC);
    u8 b;

    D_800C4CEC = PS1_A(cur + 8); /* PS1-layout: the 8-byte script records, the bytes at +0x08/+0x09 of the next one */
    if (D_800C4C50 != cur[8]) {
        D_800C4C60 = 0;
        D_800C4C64 = 0;
    }
    D_800C4C50 = cur[8];
    if (D_800C4C51 != cur[9]) {
        D_800C4C64 = 0;
    }
    b = cur[9];
    D_800C4C58 = 0;
    D_800C4C51 = b;
}

/* Clears the scene record's counters and the two bytes at +0x08/+0x09 (D_800C4C50/D_800C4C51). */
void func_8001F1DC(void) {
    D_800C4C58 = 0;
    D_800C4C60 = 0;
    D_800C4C64 = 0;
    D_800C4C50 = 0;
    D_800C4C51 = 0;
}

extern u32 D_800BC7F0; /* the address of a word that is -1 while the script is stopped */

/* Starts a scene script: D_800BC7F0 is the address `stop_word` (the word that is -1 while the script is stopped), D_800C4CEC the address of the current
 * 8-byte record `records` (the script's first record, which func_8001F070 / func_8001F158 then step through), and the bytes at +0x00/+0x01 of that first
 * record are taken over into D_800C4C50/D_800C4C51 (the byte pair the stage triggers compare with, scene.h). Called by the overlays that run a camera or
 * scene script (st15, st1b, st1e). */
void func_8001F20C(u8 *records, u8 *stop_word) {
    D_800BC7F0 = PS1_A(stop_word);
    D_800C4CEC = PS1_A(records);
    /* PS1-layout: the bytes +0x00 and +0x01 of the first record */
    D_800C4C50 = records[0];
    D_800C4C51 = records[1];
}
