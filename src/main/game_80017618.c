#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "ps1ops.h"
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


#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/func_80017618.c. The original saves the
 * stack pointer in D_80098B68 and moves the stack to 0x80280800, copying the live stack around it there with func_800176DC (the whole
 * scratchpad when the stack is on it, else 0x1000 bytes around the old $sp); its partner func_80017668 reloads $sp. C cannot move $sp, so the
 * native build stays on its own stack: both are empty here (no other code reads D_80098B68, and neither has a caller). */
void func_80017618(void) {
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017618);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked by hand and by src/pc/functest/func_80017618.c. The original reloads $sp from D_80098B68 (no copy back);
 * see func_80017618: the stack switch is not done natively. */
void func_80017668(void) {
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80017668);
#endif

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

extern u32 D_80098868;
extern u8 D_800AD168[];

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_80017734.c
 * (pc_functest: every page set, the inner loop's 16 blocks, the set cleared). Not
 * attempted for a match. Copies the image pages the loader marked in the bit set D_80098868 (bit n: page n of 0x200 bytes at D_800AD168)
 * 0x4000 bytes on, then clears the set. */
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
 * the words from `first` up to and including `last`; 2 lines / 24 vs 20 B, docs/hard-m7-mainretry3.md. */
void func_800177CC(void *first, void *last) {
    u32 *p = first;
    u32 *end = last;

    do {
        *p = 0;
        PC_HOOK(cpu_clear_word);
    } while (end != p++);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800177CC);
#endif

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/func_800177E0.c
 * (pc_functest). Fills the words from `first` up to and including `last` with -1 (the twin of func_800177CC); 4 lines / 28 vs 24 B, docs/hard-m7-mainretry3.md. */
void func_800177E0(void *first, void *last) {
    s32 *p = first;
    s32 *end = last;

    do {
        *p = -1;
    } while (end != p++);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800177E0);
#endif

/* Memory_range_is_clear (proposed). Checks an inclusive word range for the cleared value -1.
 * Returns zero when every word is clear, otherwise -1; writes no memory. */
#ifdef NON_MATCHING
/* FUNCTIONAL: inclusive scan of the word range, returning -1 on the first
 * value other than -1, or zero when the entire range is clear.
 * Equivalence test: src/pc/functest/func_800177F8.c; 3 lines, 40 / 40 B (docs/hard-m7-mainretry3.md). */
s32 func_800177F8(s32 *first, s32 *last) {
    for (;;) {
        if (*first != -1) {
            return -1;
        }
        if (last == first) {
            return 0;
        }
        first++;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_800177F8);
#endif

u32 func_80017820(u32 limit) {
    return PS1_SP_BELOW(limit);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001782C.c
 * (pc_functest: edge-value pairs, src == dst, every overlap).
 * Register allocation only (7 differing lines, 52 / 52 B; docs/hard-m7-mainretry3.md). */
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
    } while (end != src);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001782C);
#endif

void func_80017860(void) {
    PS1_BREAK(1, 6);
}

void func_800176A4(void *src, void *dst, s32 count);

/* The matching twin of func_80017734: for each of the 32 bits of the page set D_80098868 (low bit first) that is set, copies page n of 0x200 bytes of D_800AD168 to the same offset 0x4000 bytes on
 * (func_800176A4, 0x20 units); the set is shifted out, so it ends 0. */
void func_8001786C(void) {
    s32 i;

    for (i = 0; i < 0x20; i++) {
        if (D_80098868 & 1) {
            func_800176A4(&D_800AD168[i * 0x200], &D_800AD168[0x4000 + i * 0x200], 0x20);
        }
        D_80098868 >>= 1;
    }
}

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

extern u16 D_800C1B70[];     /* the fade level, a signed halfword (read as s16); extent unknown, an incomplete array keeps absolute addressing */
extern u16 D_8008F168[];     /* 16-bit (5-5-5, bit 15 the mask) colours, 256 per row; the darkened copy is 0x2000 colours further */
typedef struct {
    u16 x; /* of a 128-colour run in D_8008F168 */
    u16 y;
} PalRun;
PS1_LAYOUT(PalRun, 4);
extern PalRun D_80097A38[]; /* two runs */

/* MATCHING (m7-swfix23; was FUNCTIONAL). The run table read per field (as bytes at D_80097A38 / D_80097A3A cc1 kept both addresses in
 * registers: 53 differing lines) and the destination pointer declared inside the inner loop (a farm permuter find): declared with `base`,
 * cc1 computes the `lvl < 0x41` test once before the loops, the original on every colour (14 lines). Native test src/pc/functest/func_800179FC.c (kept). */
/* Writes the darkened copy of two 128-colour runs of the palette image D_8008F168 (at 0x2000 colours further): at fade levels 0x21..0x40
 * every 5-bit channel loses 8, at 0..0x20 it loses 0x12 (never below 0), above 0x40 the colours are copied unchanged. */
void func_800179FC(void) {
    s32 lvl = (s16)D_800C1B70[0];
    u32 j;
    u32 i;
    u16 *base = D_8008F168;

    for (j = 0; j < 2; j++) {
        for (i = 0; i < 0x80; i++) {
            u32 p = base[(D_80097A38[j].y << 8) + (i + D_80097A38[j].x)];
            s32 r = p & 0x1F;
            s32 g = (p >> 5) & 0x1F;
            s32 b = (p >> 10) & 0x1F;
            s32 m = p & 0x8000;
            u16 *dst = base + 0x2000;

            if ((u32)lvl < 0x41) {
                if ((u32)lvl >= 0x21) {
                    r -= 8;
                    g -= 8;
                    b -= 8;
                } else {
                    r -= 0x12;
                    g -= 0x12;
                    b -= 0x12;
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
                p = m | ((u32)b << 10) | ((u32)g << 5) | r;
            }
            dst[(D_80097A38[j].y << 8) + (i + D_80097A38[j].x)] = p;
        }
    }
}

extern s16 D_80098A70[]; /* nonzero: the fade overlay is drawn */
extern u16 D_80098A76; /* its colour (one value for r, g and b) */
extern u32 D_80098934[]; /* the address of the buffer being filled */

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; by the native test src/pc/functest/func_80017B24.c (pc_functest: the enable test on all 16 bits, the colour bytes, the buffer index 0..255, the OT link of the tile and the mode packet). */
/* Matching stopped at 21 differing lines in place, 18 by diff.py --nonmatching (m7-swfix24, docs/hard-m7-swfix24.md; 61 before): the asm
 * has a 0x18-byte frame this leaf does not need and swaps the registers of the buffer index and the 0xFF000000 mask. The buffer byte is
 * re-read for each colour store, as the asm does (the byte stores may alias it), then read once for the two links. */
extern TILE D_80098A28[]; /* the two full-screen TILEs, one per display buffer */
extern DR_MODE D_80098A10[]; /* the two draw-mode packets before them */

typedef struct {
    u8 pad0[0x74];
    u32 ot1; /* 0x74: the second ordering-table entry of the buffer's eight-entry table */
} FadeDB;
PS1_LAYOUT(FadeDB, 0x78); /* the view's extent (up to the entry used), not the size of the display buffer */

/* Draw the fade overlay: set its colour and link the buffer's TILE and draw-mode packet into the buffer's table. */
void func_80017B24(void) {
    if (D_80098A70[0] != 0) {
        FadeDB *db;
        u8 buf;

        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].r0 = D_80098A76;
        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].g0 = D_80098A76;
        D_80098A28[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))].b0 = D_80098A76;
        buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
        db = PS1_P(FadeDB, D_80098934[0]);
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
extern s16 D_80098A72[];

extern u8 D_80098A69;
extern u16 D_80098A74;
extern s16 D_80097A44[]; /* the fade time for each group of eight requests */
extern u16 D_80097A48[]; /* the rate for each of the four requests of a group */
extern TILE D_80098A28[];
extern DR_MODE D_80098A10[];
void func_80012E10(s32 idx, void (*fn)(void));
void func_80017E94(void);

/* Starts a fade when none is running (D_80098A72 == 0): `req` 0..15 pick the mode and, via D_80097A44/D_80097A48, the time and rate;
 * 16..23 are mode 2 holds with sub-mode D_80098A69. Builds the two full-screen TILEs and their draw modes, then starts the step
 * func_80017E94 as task 2. */
void func_80017C30(u32 req) {
    u32 buf;
    TILE *tile;

    if (D_80098A72[0] != 0) {
        return;
    }
    switch (req) {
    case 0: case 1: case 2: case 3: case 8: case 9: case 10: case 11:
        D_80098A68.kind = 0;
        D_80098A72[0] = D_80097A44[(s32)req >> 3];
        D_80098A74 = D_80097A48[req & 3];
        break;
    case 5: case 6: case 7: case 13: case 14: case 15:
        D_80098A68.kind = 1;
        D_80098A72[0] = D_80097A44[(s32)req >> 3];
        D_80098A74 = D_80097A48[req & 3];
        break;
    case 16: case 17: case 18:
        D_80098A68.kind = 2;
        D_80098A6B = req - 0x10;
        D_80098A69 = 0;
        D_80098A6A = 0;
        *(s32 *)&D_80098A68.b4 = 0; /* PS1-layout: the whole word at +4, through the record that holds it */
        D_80098A72[0] = -1;
        break;
    case 19:
        D_80098A68.kind = 2;
        D_80098A69 = 1;
        D_80098A6A = 0;
        D_80098A6B = 0;
        *(s32 *)&D_80098A68.b4 = 0;
        D_80098A72[0] = -1;
        break;
    case 20:
        D_80098A68.kind = 2;
        D_80098A69 = 2;
        D_80098A6A = 0;
        D_80098A6B = 0;
        *(s32 *)&D_80098A68.b4 = 0;
        D_80098A72[0] = -1;
        break;
    case 21:
        D_80098A68.kind = 2;
        D_80098A69 = 3;
        D_80098A6A = 0;
        D_80098A6B = 0;
        *(s32 *)&D_80098A68.b4 = 0;
        D_80098A72[0] = -1;
        break;
    case 22:
        D_80098A68.kind = 2;
        D_80098A69 = 4;
        D_80098A6A = 0;
        D_80098A6B = 0;
        *(s32 *)&D_80098A68.b4 = 0;
        D_80098A72[0] = -1;
        break;
    case 23:
        D_80098A68.kind = 2;
        D_80098A69 = 5;
        D_80098A6A = 0;
        D_80098A6B = 0;
        *(s32 *)&D_80098A68.b4 = 0;
        D_80098A72[0] = -1;
        break;
    default:
        D_80098A68.kind = 2;
        D_80098A69 = 0;
        D_80098A6A = 0;
        D_80098A6B = 0;
        *(s32 *)&D_80098A68.b4 = 0;
        D_80098A72[0] = -1;
        break;
    }
    for (buf = 0; buf < 2; buf++) {
        setlen(&D_80098A28[buf], 3);
        tile = &D_80098A28[buf];
        setcode(tile, 0x62);
        tile->w = 0x140;
        tile->x0 = 0;
        tile->y0 = 0;
        tile->h = 0xF0;
        SetDrawMode(&D_80098A10[buf], 0, 0, GetTPage(2, 2 - (D_80098A68.kind & 1), 0, 0), NULL);
    }
    func_80012E10(2, func_80017E94);
}

extern u32 D_80082140[]; /* code addresses of the routines the mode D_80098A68 selects */

/* Runs the routine D_80082140[kind] that the mode record D_80098A68 selects. */
void func_80017E94(void) {
    PS1_FN(ModeFn, D_80082140[D_80098A68.kind])();
}

extern u8 D_80098A69;
void func_80012E98(s16 arg0);

/* MATCHING (m7-swfix19; was FUNCTIONAL): the C was already byte for byte the asm (`tools/diff.py Fade_task` with the #ifdef dropped:
 * MATCH). */

/* The fade task (never returns): sets the fade colour D_80098A76 from the sign of the fade-in count, then yields every frame while it steps
 * the level hE by the rate hC: mode 0 down to 0, mode 1 up to 0xFF (each then loads the next rate from the scratchpad byte 1 and goes to mode 2),
 * mode 2 counts the rate down and, at 0, clears the busy flag h8 if hA is 1, clears hA and calls func_80012ECC.
 * Name source: behaviour (the task that steps the fade level of its control record FadeCtl D_80098A68; m7-swfix19). */
void Fade_task(void) {
    FadeCtl *fade = &D_80098A68;

    if (fade->hA > 0) { /* codegen: fade->hA is read again for the mode-2 test; one local for both reads: 29 differing lines, 384 -> 396 B */
        fade->mode = 0;
        fade->hE = 0xFF;
    } else {
        fade->mode = 1;
        fade->hE = 0;
    }
    fade->b4 = 0;
    fade->h8 = 1;
    for (;;) {
        switch (fade->mode) {
        case 0:
            fade->hE -= fade->hC;
            if ((s16)fade->hE <= 0) {
                fade->hE = 0;
                fade->mode = 2;
                fade->hC = *(u8 *)MEMMAP_PTR(SCRATCHPAD(1));
            }
            break;
        case 1:
            fade->hE += fade->hC;
            if ((s16)fade->hE >= 0x100) {
                fade->hE = 0xFF;
                fade->mode = 2;
                fade->hC = *(u8 *)MEMMAP_PTR(SCRATCHPAD(1));
            }
            break;
        case 2:
            if ((s16)fade->hC == 0) {
                if (fade->hA == 1) {
                    fade->h8 = 0;
                }
                fade->hA = 0;
                func_80012ECC();
            } else {
                fade->hC = fade->hC - 1;
            }
            break;
        }
        func_80012E98(1);
    }
}

extern u32 D_800821BC[]; /* code addresses of the stage-load steps */
extern u8 D_800821E0[];  /* step numbers, four per phase D_80098A69, indexed by D_80098A6A */

/* MATCHING (m7-swfix19; was FUNCTIONAL, 2 lines off): the step table is held in a local and its phase row formed first, (steps + phase * 4)[step];
 * indexing D_800821E0[phase * 4 + step] directly adds the step to the row offset before the table (the two addu swapped). Never returns (a task
 * entry). */

/* The stage-load task (never returns): runs the step routine the tables name for the phase (D_80098A69) and step (D_80098A6A), then yields a frame.
 * Name source: behaviour (the loading task that runs the Load_screen_* steps of D_800821BC; m7-swfix19). */
void Load_screen_task(void) {
    u8 *steps = D_800821E0;

    for (;;) {
        PS1_FN(ModeFn, D_800821BC[(steps + (s8)D_80098A69 * 4)[D_80098A6A]])();
        func_80012E98(1);
    }
}

/* the stage-load steps Load_screen_begin_step0 and Load_screen_begin_step (declared outside the NON_MATCHING block: Load_screen_begin_step is plain C) */
extern s32 D_80098810, D_80098824, D_80098864; /* D_80098824 a scalar here, [] elsewhere in main: the [] form builds its address once (lui/addiu, then lw/sw) where this file reloads it per access */
extern s16 D_800C0C4A, D_800C0C5E, D_800C0C66, D_800C0CDA, D_800C0CEE, D_800C0CF6;
extern s8 D_800C0C72, D_800C0C73, D_800C0C74, D_800C0D02, D_800C0D03, D_800C0D04;
void Load_screen_quads_init(void);

/* MATCHING (m7-swfix18; was FUNCTIONAL): the C was already byte for byte the asm (`tools/diff.py Load_screen_begin_step0` with the #ifdef dropped: MATCH)
 * and its jump table now sits in the file's .rodata where the original has it (`make check` byte-identical), so the recorded blocker
 * (docs/rodata.md) no longer holds. */

/* Entry 0 of the loading task's step table D_800821BC, the same code as entry 7, Load_screen_begin_step (hence the name).
 * Stage-load step 0 of the phase: once the frame's buffer byte (scratchpad 0) is nonzero it zeroes the two display buffers' drawing offsets
 * and flags, calls Moji_work_stop_all, sets the three flags D_80098810 / D_80098824 / D_80098864, builds the loading-screen primitives with
 * Load_screen_quads_init and goes to sub-step 1; sub-step 1 returns to 0 and advances the step D_80098A6A. */
void Load_screen_begin_step0(void) {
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
            Moji_work_stop_all();
            D_80098810 = 1;
            D_80098824 = 1;
            D_80098864 = 1;
            D_80098A6B = D_80098A6B + 1;
            Load_screen_quads_init();
        }
        break;
    case 1:
        D_80098A6B = 0;
        D_80098A6A += 1;
        break;
    }
}

/* Loading-screen step (entry 7 of the step table D_800821BC, which the loading task Load_screen_task runs once per frame): waits until the frame's buffer byte (scratchpad 0) is
 * non-zero, then clears the drawing offsets and clip flags of the two display records, calls Moji_work_stop_all (closes the message windows), sets the three busy flags D_80098810,
 * D_80098824 and D_80098864, builds the loading screen's primitives (Load_screen_quads_init) and goes to sub-state 1; sub-state 1 returns to 0 and advances the step byte D_80098A6A.
 * No arguments, no result. The same code as entry 0, Load_screen_begin_step0 (named for it when it matched, m7-swfix18; the compiler makes a jump table for that copy only). The names of the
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
            Moji_work_stop_all();
            D_80098810 = 1;
            D_80098824 = 1;
            D_80098864 = 1;
            D_80098A6B = D_80098A6B + 1;
            Load_screen_quads_init();
        }
        break;
    case 1:
        D_80098A6B = 0;
        D_80098A6A += 1;
        break;
    }
}

/* MATCHING (m7-swfix19; was FUNCTIONAL): the sub-step advance written `D_80098A6B++` (found by a 15-min farm permuter run, reduced by hand);
 * the switch compiles to branches, so the recorded jump-table blocker (docs/rodata.md) never applied (`make check` byte-identical). */
/* Stage-load step: waits for the buffer byte (scratchpad 0) to be 0 and the flags D_80098824 / D_80098864 to clear, then, with the byte
 * nonzero and D_80098824 clear, sets the two display buffers' drawing offsets (0x100) and flags, clears D_80098810 and goes to sub-step 1;
 * sub-step 1 clears D_80098810 and D_80098A72 and calls func_80012ECC (ends the fade task).
 * Name source: behaviour, and its slot: entry 1 of the step table D_800821BC, a near twin of entry 8 (Load_screen_end_step, proposed
 * Load_screen_end_step) that also clears D_80098864 (m7-swfix19; the suffix as Load_screen_begin_step0's). */
void Load_screen_end_step1(void) {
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
            D_80098A6B++; /* codegen: with `+= 1` the add is scheduled after the 0x100 stores, which then come first: 22 differing lines, score 820 */
        }
        break;
    case 1:
        D_80098810 = 0;
        D_80098A72[0] = 0;
        func_80012ECC();
        break;
    }
}

/* Loading-screen step (entry 8 of the step table D_800821BC), the last one: it waits until the frame's buffer byte (scratchpad 0) is non-zero, resets the drawing offsets and
 * clip flags of the two display records (D_800C0C4A... and D_800C0CDA..., 0x100 wide, flags 1) and the busy flags, then (sub-state 1) clears the busy flag D_80098810 and the
 * fade's busy flag D_80098A72 and ends the loading task through func_80012ECC (the thread's end; it does not return to this step). No arguments, no result. Runs once per
 * frame while the loading task is in this step. The meaning of the flag D_80098824 is not traced (a flag the earlier steps set and this one waits to see clear).
 * Named `Load_screen_end_step` in m7-swfix21 (behaviour: resets the display records and ends the loading task). */
/* Sub-state 0 waits for the frame's buffer byte (scratchpad 0) to turn nonzero, with D_80098824 cleared on the way (a
 * flag the earlier steps set), then resets the two display buffers' drawing offsets and clip rectangles (0x100 wide, flags 1), clears D_80098810 and D_80098824 and goes on;
 * sub-state 1 clears D_80098810 and the fade busy flag D_80098A72 and ends the task (func_80012ECC). */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 16 differing lines): the sub-state step is the block's last statement and written `++` (cc1 still adds early, from the
 * switch's load, and stores last; `+= 1` there is 22 lines). Native test src/pc/functest/Load_screen_end_step.c (kept). */
void Load_screen_end_step(void) {
    switch (D_80098A6B) {
    case 0:
        if (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) == 0) {
            if (D_80098824 != 0) {
                D_80098824 = 0;
            }
            break;
        }
        if (D_80098824 == 0) {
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
            D_80098A6B++;
        }
        break;
    case 1:
        D_80098810 = 0;
        D_80098A72[0] = 0;
        func_80012ECC();
        break;
    }
}

typedef struct {
    u8 pad0[0x78];
    u32 ot2; /* 0x78: the third ordering-table entry of the buffer's eight-entry table */
} ShadeDB;
PS1_LAYOUT(ShadeDB, 0x7C); /* the view's extent (up to the entry used) */

#ifdef NON_MATCHING
/* FUNCTIONAL; equivalence test: src/pc/functest/func_80018534.c. Matching stopped at 8 differing lines (docs/hard-m7-lane4h.md: the masks
 * 0xFFFFFF / 0xFF000000 are hoisted before the four index pointers); this C is the honest form of docs/hard-m7-maineleventh1.md's defined
 * candidate and docs/hard-m7-solsw55.md's record reading: the points through their real base, the quads as [set][i]; the corner table has no symbol of its own (the asm addresses it as
 * D_80082197 - 3), so it is read as the bytes after D_8008214C's 18 points. */
typedef struct {
    s16 x, y;
} Pt16;
extern Pt16 D_80099190[]; /* the 18 points func_80019760 rotates and scales */
extern POLY_FT4 D_80098E70[][10]; /* two sets of ten textured quads, one per display buffer */
extern u32 D_80097A60[][2]; /* per picture, two colour words (r, g, b, code): the first every fourth step, the second otherwise */
extern u32 D_80097A78[];    /* per picture, the texture-page bits */
extern Pt16 D_8008214C[];  /* the 18 source points; the ten quads' corner indices (4 bytes each, into D_80099190) follow them */
void func_80019760(s16 cx, s16 cy, s16 angle, s16 scale);

/* One step of the spinning picture: rotates and scales the 18 points about (0xA0, 0x78) by the step counter (no turn for picture 1),
 * fills the buffer's ten quads with the picture's colour, page and the points' corners and links them into the buffer's table; after
 * 0x40 steps turns the fade overlay on at 0xFF and goes to the next stage-load step. */
void func_80018534(void) {
    POLY_FT4 *p;
    s32 step;
    s32 pic;
    u32 col;
    u32 page;
    s32 i;
    u8 (*corner)[4];

    corner = (u8 (*)[4])&D_8008214C[18]; /* PS1-layout: the corner table right after the 18 points */
    step = D_80098A6C;
    D_80098810 = 0;
    p = D_80098E70[*(u8 *)MEMMAP_PTR(SCRATCHPAD(0))];
    pic = D_80098A6B;
    if ((step & 3) == 0) {
        col = D_80097A60[pic][0];
    } else {
        col = D_80097A60[pic][1];
    }
    page = D_80097A78[pic];
    if (pic == 1) {
        func_80019760(0xA0, 0x78, 0, step * 200 + 0x100);
    } else {
        func_80019760(0xA0, 0x78, step * 32, step * 200 + 0x100);
    }
    for (i = 0; i < 10; i++, p++) {
        setlen(p, 9);
        p->r0 = col;
        p->g0 = col >> 8;
        p->b0 = col >> 16;
        p->code = col >> 24;
        p->tpage = (p->tpage & 0x7F) | page;
        p->clut = GetClut(0, 0x1F0);
        p->x0 = D_80099190[corner[i][0]].x;
        p->y0 = D_80099190[corner[i][0]].y;
        p->x1 = D_80099190[corner[i][1]].x;
        p->y1 = D_80099190[corner[i][1]].y;
        p->x2 = D_80099190[corner[i][2]].x;
        p->y2 = D_80099190[corner[i][2]].y;
        p->x3 = D_80099190[corner[i][3]].x;
        p->y3 = D_80099190[corner[i][3]].y;
        addPrim(&PS1_P(ShadeDB, D_80098934[0])->ot2, p);
    }
    D_80098A6C++;
    if (D_80098A6C >= 0x40) {
        D_80098A70[0] = 1;
        D_80098A68.kind = 0;
        D_80098A6B = 0;
        D_80098A76 = 0xFF;
        D_80098A6A++;
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_80018534);
#endif

extern POLY_G4 D_800991D8[][32]; /* per display buffer, the 32 quads of the ring */
extern DR_MODE D_80098160[];     /* the two buffers' draw-mode packets, then the two TILEs (full-screen, grey 8) */

typedef struct {
    s16 cos, sin;
} SinCos; /* the table D_80099AD8: 32 entries, angle k * 0x80 (a full turn is 0x1000), 4.12 fixed point */
PS1_LAYOUT(SinCos, 4); /* cos at +0, sin at +2 (the asm's `sh` pairs with a 4-byte stride) */
extern SinCos D_80099AD8[]; /* cos at +0 */

#define RING_WHITE (0xFFu * 0x010101u) /* the colour word of a white corner: r = g = b = 0xFF, the code byte 0 */
/* Stage-load step (a ModeFn; the fade ring's twin of func_80018BB8). Sub-state 0 (D_80098A6B) fills the cos/sin table D_80099AD8 and
 * sets up both buffers' 32 white quads and draw-mode packets; sub-state 1 draws the ring with its outer edge at 4 * the counter D_80098A6C
 * pixels around (0xA0, 0x78) into the current buffer's ordering table and counts up; at 0x40 it sets the fade overlay D_80098A70, clears
 * the mode D_80098A68 and the sub-state and advances D_80098A6A. Name source: behaviour. */
void func_80018850(void) {
    s32 i;
    s32 next;
    s32 buf_idx;
    s32 scale;
    POLY_G4 *quad;
    POLY_G4 *init_quad;
    ShadeDB *ot_head;
    ShadeDB *ot_end;

    switch (D_80098A6B) {
    case 0:
        for (i = 0; i < 32; i++) {
            D_80099AD8[i].cos = rcos((u32)i << 7);
            D_80099AD8[i].sin = rsin((u32)i << 7);
        }
        for (scale = 0; scale < 2; scale++) {
            for (i = 0; i < 32; i++) {
                init_quad = &D_800991D8[scale][i];
                ((u32 *)init_quad)[0] = 0x08000000;
                ((u32 *)init_quad)[1] = 0x3AFFFFFF;
                ((u32 *)init_quad)[3] = RING_WHITE;
                ((u32 *)init_quad)[5] = 0;
                ((u32 *)init_quad)[7] = 0;
            }
            SetDrawMode(&D_80098160[scale], 1, 1, 0x140, NULL);
        }
        D_80098A6B = D_80098A6B + 1;
        break;
    case 1:
        ot_head = PS1_P(ShadeDB, D_80098934[0]);
        scale = D_80098A6C * 4;
        D_80098810 = 0;
        for (i = 0; i < 32; i++) {
            next = i + 1;
            buf_idx = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
            quad = &D_800991D8[buf_idx][i];
            quad->x0 = 0xA0;
            quad->y0 = 0x78;
            quad->x1 = 0xA0;
            quad->y1 = 0x78;
            quad->x2 = ((D_80099AD8[i].cos * scale) >> 12) + 0xA0;
            quad->y2 = ((D_80099AD8[i].sin * scale) >> 12) + 0x78;
            quad->x3 = ((D_80099AD8[next & 0x1F].cos * scale) >> 12) + 0xA0;
            quad->y3 = ((D_80099AD8[next & 0x1F].sin * scale) >> 12) + 0x78;
            addPrim(&ot_head->ot2, quad);
        }
        ot_end = PS1_P(ShadeDB, D_80098934[0]);
        addPrim(&ot_end->ot2, &D_80098160[buf_idx]);
        D_80098A6C = D_80098A68.b4 + 1;
        if (D_80098A6C >= 0x40) {
            D_80098A70[0] = 1;
            D_80098A68.kind = 0;
            D_80098A6B = 0;
            D_80098A76 = 0xFF;
            D_80098A6A = D_80098A6A + 1;
        }
        break;
    }
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by the native test src/pc/functest/func_80018BB8.c (pc_functest). Not matched: 162
 * differing lines (score 2,410), register choice and, in sub-state 1, the counter's load, which cc1 schedules above the last link's
 * ordering-table store (the asm keeps it after; docs/hard-m7-lane6.md). */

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
            D_80099AD8[i].cos = rcos((u32)i << 7);
            D_80099AD8[i].sin = rsin((u32)i << 7);
        }
        for (k = 0; k < 2; k++) {
            for (i = 0; i < 32; i++) {
                q = &D_800991D8[k][i];

                /* no link, 8 words; command 0x3A, inner colours 0, outer white */
                ((u32 *)q)[0] = 0x08000000;
                ((u32 *)q)[1] = 0x3A000000;
                ((u32 *)q)[3] = 0;
                ((u32 *)q)[5] = RING_WHITE;
                ((u32 *)q)[7] = RING_WHITE;
            }
            SetDrawMode(&D_80098160[k], 1, 1, 0x140, NULL);
        }
        D_80098A6C = 0x3C;
        D_80098A6B++;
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
        if (--D_80098A6C == 0) {
            D_80098A6C = 5;
            D_80098A6B++;
        }
        break;
    case 2:
        left = (u8)D_80098A6C - 1;
        *(u8 *)&D_80098A6C = left;
        left = (s8)left;
        k = left * 4;
        if (left == 0) {
            D_80098A70[0] = 1;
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

/* Loading-screen step (entry 5 of the step table D_800821BC that the loading task Load_screen_task runs): two grey bands close over the picture, one from the top and one
 * from the bottom edge of the screen, and when they meet the fade overlay is switched on and the task goes to its next step. No arguments, no result.
 * Runs once per frame while the loading task is in this step; the sub-step byte D_80098A6B says which half (0: set up, 1: animate). It reads the frame's buffer byte at
 * scratchpad 0 and the drawing environment D_80098934[0], and writes the four POLY_G4 bands per buffer (D_800991D8), the draw-mode packets D_80098160 and the counter
 * D_80098A6C (0x3C frames). What the loading task's phase and step bytes (D_80098A69, D_80098A6A) mean outside this task is not traced, so those keep their D_ names.
 * Proposed name `Load_screen_bands_close` (behaviour: the two bands' edges move 3 rows per frame towards the middle for 60 frames); the rename waits for a match. */
#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand and by the native test src/pc/functest/func_80019210.c (pc_functest: every sub-state byte, the counter edges and its whole range, both buffers, the entry's link and length edges, KSEG0 and KSEG1 display buffer). Not matched: 13 register-differing lines at the best form (the lower band's y2/x3/y3 stores now match; the permuter's best was 90 after 37 minutes): a register swap between the display buffer pointer and the ring offset (docs/hard-ptrorder.md, docs/hard-m7-mainninth2.md). */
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
        disp_buf = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
        buf_or_edge = (0x3C - D_80098A6C) * 3;
        shade_db = PS1_P(ShadeDB, D_80098934[0]);
        D_80098810 = 0;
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
        band_lower->y2 = 0xF0;
        band_lower->x3 = 0x140;
        band_lower->y3 = 0xF0;
        addPrim(&shade_db->ot2, band_lower);
        addPrim(&shade_db->ot2, &D_80098160[disp_buf]);
        D_80098A6C = *(u8 *)&D_80098A6C - (disp_buf = 1);
        if (D_80098A6C == 0) {
            D_80098A70[0] = 1;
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

extern TILE D_80098178[];

/* Stage-load step: sub-step 0 builds the two full-screen grey TILEs (with their draw modes) and sets the frame counter to 0x3F;
 * sub-step 1 links the current buffer's pair into the table (layer 2) and counts down, then shows the fade overlay and advances the step. */
void func_800194C4(void) {
    s32 i;

    switch (D_80098A6B) {
    case 0:
        for (i = 0; i < 2; i++) {
            u32 *words = (u32 *)&D_80098178[i]; /* PS1-layout: the TILE's tag, rgb+code, xy and wh words, written as the asm does */
            words[0] = 0x03000000;
            words[1] = 0x62080808;
            words[2] = 0;
            words[3] = 0x00F00140;
            SetDrawMode(&D_80098160[i], 1, 1, 0x140, NULL);
        }
        D_80098A6C = 0x3F;
        D_80098A6B = D_80098A6B + 1;
        break;
    case 1: {
        u32 buffer = *(u8 *)MEMMAP_PTR(SCRATCHPAD(0));
        ShadeDB *db = PS1_P(ShadeDB, D_80098934[0]);

        addPrim(&db->ot2, &D_80098178[buffer]);
        addPrim(&db->ot2, &D_80098160[buffer]);
        D_80098810 = 0;
        D_80098A6C = D_80098A68.b4 - 1;
        if (D_80098A6C == 0) {
            D_80098A70[0] = 1;
            D_80098A68.kind = 0;
            D_80098A6B = 0;
            D_80098A76 = 0xFF;
            D_80098A6A += 1;
        }
        break;
    }
    }
}

extern POLY_FT4 D_80098E70[][10]; /* two sets of ten textured quads, their texture pages 0..4 twice */

/* Fills in the texture coordinates and pages of the two sets of ten quads at D_80098E70: quad i of a set shows the 0x40 x 0x78 strip i % 5
 * of a 5-strip picture (the last strip is 0x3F wide), the second five at v 0x77 down; the rest of each packet is left alone. codegen: the
 * quads are indexed as [set][i]; the asm's address steps of 0x190 and 0x28 are cc1's strength reduction of that index. */
void Load_screen_quads_init(void) {
    s32 set;
    s32 i;
    s32 strip;
    s32 v;
    s32 w;
    POLY_FT4 *p;

    for (set = 0; set < 2; set++) {
        for (i = 0; i < 10; i++) {
            p = &D_80098E70[set][i];
            v = 0;
            if (i < 5) {
                strip = i;
            } else {
                v = 0x77;
                strip = i - 5;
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
        }
    }
}

#ifndef NON_MATCHING
typedef struct {
    s16 x, y;
} Pt16;
#endif

extern Pt16 D_8008214C[], D_80099190[]; /* the 18 source points and the rotated copies */

/* Rotates the 18 points of D_8008214C around the centre (cx, cy) by `angle` (4096 per turn) and scales them by `scale` (16.16 fixed point), writing the results to D_80099190. */
void func_80019760(s16 cx, s16 cy, s16 angle, s16 scale) {
    s32 i;
    s32 dx;
    s32 dy;
    s32 c;
    s32 s;

    for (i = 0; i < 18; i++) {
        dx = D_8008214C[i].x - cx;
        dy = D_8008214C[i].y - cy;
        c = rcos(angle);
        D_80099190[i].x = cx + ((scale * ((dx * c - dy * rsin(angle)) >> 8)) >> 16);
        s = rsin(angle);
        D_80099190[i].y = cy + ((scale * ((dx * s + dy * rcos(angle)) >> 8)) >> 16);
    }
}

extern s16 D_8008222A[]; /* the halfwords D_8008222A[0] down to [-5]: not $gp in the asm: [] */

/* Stage hook, entry 4 of the table D_800823A0 (func_80019C20, func_80019D18 and func_80019FB4 call the table through StageHook with 1 or 0; the argument is unused here). Fills six
 * halfwords, from D_8008222A down to [-5], with one value: 2 while scene flag 6 is set and flag 0x2C is clear, else 7. What the halfwords and the values 2 and 7 mean is not known (they may
 * belong to the per-stage u16 tables of D_80082320, indexed by the entry point), so the name stays func_.
 * PS1-layout: the cursor is a PS1 address stepped back by 2 per store, translated at each store (as func_800199F8). */
void func_800198C0(s32 unused) {
    s32 value;
    u32 cursor;
    s32 left;

    if (Sce_flag_test(6) != 0 && Sce_flag_test(0x2C) == 0) {
        value = 2;
    } else {
        value = 7;
    }
    left = 5;
    cursor = PS1_A(D_8008222A);
    do {
        *PS1_P(s16, cursor) = value;
        left--;
        cursor -= 2;
    } while (left >= 0);
}

extern s16 D_8008222C;

/* Picks the value stored at D_8008222C from four story flags: 0x39 when flag 0x204 is set and 0x206 is not, else 0x39 when flag 0x212 is set and 0x213 is not, else 7. */
void func_80019918(void) {
    s32 v;

    if (Sce_flag_test(0x204) != 0 && Sce_flag_test(0x206) == 0) {
        v = 0x39;
    } else {
        if (Sce_flag_test(0x212) == 0 || Sce_flag_test(0x213) != 0) {
            v = 7;
        } else {
            v = 0x39;
        }
    }
    D_8008222C = v;
}

extern u8 D_800C1B63[];
extern s16 D_80082274[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Stage hook (a sibling of func_800199A4, same table; the argument is unused, as the StageHook call type has it). Sets the halfword D_80082274 to 0x108, or to 0x29 when the signed byte D_800C1B63 is 1
 * (the `(s8)` is needed: the plain u8 read differs in 1 line). */
void func_8001997C(s32 unused) {
    s32 mode = (s8)D_800C1B63[0];
    s32 value;

    if (mode == 1) {
        mode = 0x29; /* same register trick as func_800199A4: the constant goes through mode to value */
        value = mode;
    } else {
        value = 0x108;
    }
    D_80082274[0] = value;
}

extern s16 D_80082278[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Stage hook, entry 12 of the table D_800823A0 (called through StageHook with 1 or 0; the argument is unused). Sets the halfword D_80082278 to 0x108, except 0x16 when the signed byte D_800C1B63 (Game_work +0x53,
 * meaning not known; func_800199F8 tests it for 1) is 1..3 and scene flag 0x30 is clear. The name stays func_: what the value 0x16 or 0x108 stands for is not known.
 * Codegen: the constant goes through `mode` to `value` in the flag-set branch (found by the permuter, score 0 after 18 iterations; it gives the result its register). */
void func_800199A4(s32 unused) {
    s32 mode = (s8)D_800C1B63[0];
    s32 value;

    if (mode < 4) {
        if (mode > 0) {
            if (Sce_flag_test(0x30) == 0) {
                value = 0x16;
            } else {
                mode = 0x108; /* permuter: the constant goes through mode to value (the register of the result) */
                value = mode;
            }
        } else {
            value = 0x108;
        }
    } else {
        value = 0x108;
    }
    D_80082278[0] = value;
}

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

extern s16 D_800822D6[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Stage hook (the argument is unused; the D_800823A0 table is called through StageHook). Sets the halfword D_800822D6 to 0x25, or to 0x30 while scene flag 0x1E1 is clear (the flag test is kept in the variable first, as in func_80019AA4). */
void func_80019A70(s32 unused) {
    s32 val = Sce_flag_test(0x1E1) == 0;

    if (val) {
        val = 0x30;
    } else {
        val = 0x25;
    }
    D_800822D6[0] = val;
}

extern s16 D_800822F2[], D_800822F4[]; /* extent unknown; incomplete arrays preserve absolute addressing */

/* Sets the halfwords D_800822F2 and D_800822F4 to 0x2D, or to 0xFFFF while scene flag 0x35 is clear. The flag test is kept in the variable first (`val` = "flag is clear", then the
 * value): a ternary or an if/else on the call gives the value another register. */
void func_80019AA4(s32 unused) {
    s32 val = Sce_flag_test(0x35) == 0;

    if (val) {
        val = 0xFFFF;
    } else {
        val = 0x2D;
    }
    D_800822F2[0] = val;
    D_800822F4[0] = val;
}

extern s16 D_80082218[]; /* extent unknown; incomplete array preserves absolute addressing */

/* The twin of func_80019A70 for the halfword D_80082218. */
void func_80019AE0(s32 unused) {
    s32 val = Sce_flag_test(0x1E1) == 0;

    if (val) {
        val = 0x30;
    } else {
        val = 0x25;
    }
    D_80082218[0] = val;
}

extern u16 D_80082314[]; /* extent unknown; incomplete array preserves absolute addressing */

/* Stage hook, entry 0x1D of the table D_800823A0 (called through StageHook; the callers pass 1 or 0).
 * `use_request` 0 reads the current entry point byte D_800C1B61, any other value the requested one D_800C356F (both signed). The entry point `entry` selects one of three cases by `entry % 3`: the
 * halfword D_80082314[entry] gets 0x3A, 0x3B or 0x3C (remainder 0, 1, 2), or 0xFFFF ("none") while scene flag 0x616, 0x617 or 0x68 (the same order) is set; other remainders (negative entries)
 * change nothing. What the halfword stands for is not known, so the name stays func_. Each case calls the flag test itself: the
 * ternary is the form whose result takes the register after the call. */
void func_80019B14(s32 use_request) {
    s32 entry_byte;
    s32 entry;
    s32 phase;

    if (use_request == 0) {
        entry_byte = ((u8 *)D_800C1B61)[0]; /* PS1-layout: unsigned view (lbu) of the signed byte */
    } else {
        entry_byte = D_800C356F; /* PS1-layout: unsigned view (lbu) */
    }
    entry = (s8)entry_byte; /* the sign extension (sll/sra 24) of the byte is kept: without it the index and the remainder change (17 lines differ) */
    phase = (s8)(entry % 3); /* the same: without the cast the remainder is not narrowed again (25 lines differ, 260 B against 268) */
    switch (phase) {
    case 0:
        D_80082314[entry] = Sce_flag_test(0x616) != 0 ? 0xFFFF : 0x3A;
        break;
    case 1:
        D_80082314[entry] = Sce_flag_test(0x617) != 0 ? 0xFFFF : 0x3B;
        break;
    case 2:
        D_80082314[entry] = Sce_flag_test(0x68) != 0 ? 0xFFFF : 0x3C;
        break;
    }
}

typedef void StageHook(s32);
extern s8 Game_stage;
extern u32 D_800823A0[]; /* per stage: PS1 code address of a hook, 0 = none */
extern u32 D_80098958;
extern u32 D_80082320[]; /* per stage: PS1 address of a u16 table indexed by the entry point (0xFFFF = none), 0 = no table */

/* Per-frame hook for the music area D_800C356E (a stage index): runs that area's hook with 1, then, unless its table names an entry for D_800C356F
 * that the current stage's table also holds at the entry point D_800C1B61, asks for the music change (func_8001D854(0x10), the 0x800 request bit).
 * The current stage's table has no null test in the original (PS1_P_LOW: 0 reads low RAM). */
void func_80019C20(void) {
    u32 hook = D_800823A0[D_800C356E];
    u32 table;
    s32 need;
    u32 id;

    if (hook != 0) {
        PS1_FN(StageHook, hook)(1);
    }
    table = D_80082320[D_800C356E];
    need = 0;
    if (table == 0 || (id = PS1_P(u16, table)[D_800C356F]) == 0xFFFF) {
        need = 1;
    } else {
        /* `table` now names the current stage's table (one variable for the table being looked at: the original loads both into a0) */
        table = D_80082320[Game_stage];
        if (PS1_P_LOW(u16, table)[D_800C1B61[0]] != id) {
            need = 1;
        }
    }
    if (need) {
        func_8001D854(0x10);
        D_80098958 |= 0x800;
    }
}


/* Per-frame stage music hook: runs the stage's hook (D_800823A0) with 0, then starts the sequence the stage's table names for the entry
 * point (func_8001A008) or, without one, steps the running sequences (func_8001B33C); finally clears the 0x800 request bit.
 * The stage table holds halfwords: the entry for the current sub-stage is the sequence id, 0xFFFF means none. A stage without a table
 * (D_80082320 entry 0) has none either; `found` is that test as a value, and the callee takes the id as a u16. */
void func_80019D18(void) {
    u32 hook = D_800823A0[Game_stage];
    u32 table;
    s32 id;
    s32 found;

    if (hook != 0) {
        PS1_FN(StageHook, hook)(0);
    }
    id = 0;
    table = D_80082320[Game_stage];
    found = table != 0 && (id = PS1_P(u16, table)[D_800C1B61[0]]) != 0xFFFF;
    if (found) {
        func_8001A008(id, 0, 0);
    } else {
        func_8001B33C();
    }
    D_80098958 &= ~0x800;
}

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
/* FUNCTIONAL: equivalence checked against the asm by hand and by make nonmatching-check; the boot-rung RAM compare (M7) is pending.
 * 25 differing lines, sizes equal (m7-swfix23; 39 with the slot loop counting slots, `[i * 8]`: cc1 then keeps a pointer per array, the
 * original one byte offset): left is the order of the 0x7F volume stores against the D_80098788 / D_80098958 clears and the 0xF load (the
 * original loads 0x7F early into v1); chained or reordered stores do not change it. */
/* m7-mainfix1: 39 differing lines, 436/436 B; independent assembly model
 * and mutant checks in src/pc/functest/func_80019DE0.c. */
extern u8 D_800C1010[]; /* the sequence-player table buffer */
extern u16 D_800AD146; /* as declared below */
extern s16 D_800AD144[], D_800AD148[], D_800AD14A[], D_800AD14C[], D_800AD14E[], D_800AD152[];
extern s16 D_800AD150;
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

/* Sound start-up: initialises the libsnd/SPU system (SsInit, table size, tick mode, serial input,
 * SpuSetEnv, SsStart), then resets its runtime state: default volumes and settings, its slot tables
 * marked empty, its two work pointers set, and its flag word cleared before mask 0x01 is set. */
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
    D_800AD150 = 0x7F;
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
    for (i = 0; i < 0x20; i += 8) { /* i: the slot's byte offset */
        D_80098AFA[i] = -1;
        D_80098AD0[i] = 0xFF;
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
void func_8001A008(u16 id, s32 word_a, s32 word_b) {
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

/* Appends a kind-1 command to the sound command queue: command number `id` (+2, stored as a halfword by `sh`: the function never extends it, and callers hand it over as a full word, e.g. st19's func_80108D18 passes an `lhu` result unextended, hence `s32` and not `s16`) and the position `at` (two words, +4 and +8); dropped when the queue is full.
 * Declared s32 because the stage overlays hand its v0 on (st14's func_8010D984 returns the call's result). The original leaves v0 as it happens to be (1 when
 * the queue was full, the address after the new record otherwise) and nothing is known to read it, so no value is returned on purpose: the function ends without a
 * `return`, the same code as a void function (a bare `return;` is an error on the host compiler, `make pc-check`). */
s32 func_8001A050(s32 id, StgPos *at) {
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

extern s16 D_800AD148[], D_800AD150;
extern u32 D_80098A50;

/* Works out a sound source's left and right volumes from its level `vol` (the 7-bit level, scaled by 129 into 0x7F81..): `src` the 12-byte
 * source record (byte 0: kind; words +4 and +8: the pan and the attenuation for kind 0, the position (halfwords +4, +8) for kind 1). Kind 0 pans by
 * the word at +4 (positive: left reduced, else right reduced) and attenuates both by the word at +8; kind 1 (only when `dist` is nonzero) pans by
 * the cosine of the source's bearing from the player (D_80098A50's actor) and attenuates both by (5000 - dist) / 5000; kind 1 with `dist` 0
 * leaves both at the full level and stops. In mono (D_800C1B68) both take the larger. Every other path ends by scaling both by the two master levels
 * D_800AD148 and D_800AD150 (7-bit, / 127). */
void Sound_calc_volume(u8 *src, u16 vol, s16 *left, s16 *right, s16 dist) {
    s16 level = vol * 129;
    s32 ang, c, k;
    u32 l, r;
    u8 *act;

    /* PS1-layout: src +0 the kind; +4 and +8 the pan and attenuation words (kind 0) or the x and z halfwords (kind 1) */
    switch (src[0]) {
    case 0:
        if (*(s32 *)(src + 4) > 0) { /* PS1-layout */
            *left = (u16)level * (0x80 - (u16)*(s32 *)(src + 4)) / 128; /* PS1-layout */
            *right = level;
        } else {
            *left = level;
            *right = (u16)level * (u16)(*(s32 *)(src + 4) + 0x80) / 128; /* PS1-layout */
        }
        if (D_800C1B68[0] != 0) {
            /* NEEDED: the (u16) reads (without either cast: 1 differing line) */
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
        break;
    case 1:
        if (dist == 0) {
            *right = level;
            *left = level;
            return;
        }
        act = PS1_P(u8, D_80098A50);
        ang = func_8001E83C(*(s16 *)(act + 0x14), *(s16 *)(act + 0x18), *(s16 *)(src + 4), *(s16 *)(src + 8)); /* PS1-layout */
        /* NEEDED: the mask as its own statement (one expression: 48 differing lines, score 299) */
        k = *(s16 *)(PS1_P(u8, D_80098A50) + 0x56) - ang;
        k &= 0xFFF;
        c = (ccos(k) << 7) >> 12;
        if (c < 0) {
            c = -c;
        }
        if (k < 0x800) {
            *left = level;
            *right = (u16)level * c / 128;
        } else {
            *left = (u16)level * c / 128;
            *right = level;
        }
        if (D_800C1B68[0] != 0) {
            /* NEEDED: the (u16) reads (without either cast: 1 differing line) */
            l = (u16)*left;
            r = (u16)*right;
            if (r < l) {
                *right = l;
            } else {
                *left = r;
            }
        }
        *left = (u16)*left * (0x1388 - dist) / 5000;
        *right = (u16)*right * (0x1388 - dist) / 5000;
        break;
    }
    *left = (u16)*left * D_800AD148[0] / 127;
    *right = (u16)*right * D_800AD148[0] / 127;
    *left = (u16)*left * D_800AD150 / 127;
    *right = (u16)*right * D_800AD150 / 127;
}

extern s32 D_80082C70[], D_80082CA0[]; /* twelve scale factors each (16.16): up and down */

/* The 16.16 ratio for a pitch step count n: 2^(n/12) from the tables, octave by shifting (sllv/srav: PS1_SLLV on an unsigned copy,
 * PS1_SRAV, so the PC side masks the count as the hardware does). */
s32 func_8001A63C(s32 n) {
    s32 scale = 0x1000;
    s32 mul;

    if (n >= 0) {
        mul = D_80082C70[n % 12];
        scale = PS1_SLLV((u32)scale, n / 12);
    } else {
        n = -n;
        mul = D_80082CA0[n % 12];
        scale = PS1_SRAV(scale, n / 12);
    }
    scale *= mul;
    return scale >> 16;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001A6DC.c
 * (pc_functest: the rounding of /128 toward zero, the sign crossing at n = -1, tables of offsets and random tables).
 * Matching stopped at 9 differing lines: the target keeps the first value in its own saved register. The farm permuter's hit (m7-farmperm3) put the second
 * lookup in a `do { } while (0)` block, a scheduling device that is not accepted as MATCHING C (review 2026-10-23). */
/* Linear interpolation between func_8001A63C(n) and func_8001A63C(n + 1), frac out of 128 (the division rounds toward zero). */
s32 func_8001A6DC(s32 n, s32 frac) {
    s32 a, b, d;

    a = func_8001A63C(n);
    b = func_8001A63C(n + 1);
    d = b - a;
    d *= frac;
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
void Sound_calc_volume(u8 *src, u16 vol, s16 *left, s16 *right, s16 dist);
extern s16 D_800C1CF0[];
extern u8 Sound_voice_priority[];

/* Starts a sound voice: the voice number is the low 5 bits of cmd's byte 3; the volumes come from Sound_calc_volume, the pitch from
 * func_8001A6DC, the sample address from VAB `vab` and the tone number at tone[0x16], the envelope from tone[0x10]/[0x12]; the voice's priority
 * (low nibble of cmd's byte 2) is noted in Sound_voice_priority. tone is the 0x18-byte tone record. */
void func_8001A744(u16 vab, u8 *cmd, u8 *tone, u8 *sreq) {
    VoiceAttr attr;
    s32 voice = cmd[3] & 0x1F; /* PS1-layout */

    Sound_calc_volume(sreq, tone[2], &attr.left, &attr.right, D_800C1CF0[voice]); /* PS1-layout */
    attr.voice = 1 << voice;
    attr.mask = 0x60093;
    attr.addr = SsUtGetVagAddr((s16)vab, *(s16 *)(tone + 0x16)); /* PS1-layout */
    /* PS1-layout */
    attr.pitch = func_8001A6DC(tone[6] - tone[4], tone[5]);
    attr.adsr1 = *(u16 *)(tone + 0x10); /* PS1-layout */
    attr.adsr2 = *(u16 *)(tone + 0x12); /* PS1-layout */
    Sound_voice_priority[voice] = cmd[2] & 0xF; /* PS1-layout */
    SpuSetKeyOnWithAttr(&attr);
}

s32 SpuGetKeyStatus(s32 voice_bit);
s32 SquareRoot0(s32 x);
extern u32 D_80098A50; /* the address of Player_work */

/* Decides whether the voice of command record `cmd` (byte 3 low 5 bits) may start for the sound source sreq: a voice that is already keyed on
 * is only taken over by a command of at least its priority (low nibble of byte 2 against Sound_voice_priority). A positional source
 * (sreq[0] == 1) is heard only within 5000 units of the player (positions: halfwords at +4 and +8 against the player's +0x14 and
 * +0x18); the distance is kept in D_800C1CF0[voice] and a keyed-on voice of equal or higher priority needs it under 3001. */
s32 func_8001A834(u8 *cmd, u8 *sreq) {
    s32 voice = cmd[3] & 0x1F;
    s32 st = SpuGetKeyStatus(1 << voice);
    u8 *pl;
    s32 dx, dz, d, ax, az;

    if (st == 1 && (cmd[2] & 0xF) < Sound_voice_priority[voice]) {
        return 0;
    }
    if (sreq[0] != 1) { /* PS1-layout */
        return 1;
    }
    pl = PS1_P(u8, D_80098A50);
    ax = *(s16 *)(sreq + 4); /* PS1-layout */
    dx = *(s16 *)(pl + 0x14);
    dx = dx - ax;
    dx = dx * dx;
    az = *(s16 *)(sreq + 8); /* PS1-layout */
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
 * Best 20 differing lines, score 660, 288 vs 292 B (m7-cgen1b: tone index and loop steps in the asm's order); left: the VAB base added
 * last and an extra andi 0xff on the voice (docs/hard-m7-cgen1b.md). */
/* Starts the voices of command sreq's table record (D_8008241C[halfword at +2]): the record names the sound bank slot (func_8001A1FC of its
 * first byte's low 6 bits), the tone block (bytes 1..2) and in byte 3 the voice (low 5 bits) and the number of further voices (bits 5-6);
 * each voice whose func_8001A834 check passes is started with func_8001A744 on the next 0x20-byte tone record of the bank. */
void func_8001A968(u8 *sreq) {
    u8 *cmd = D_8008241C + *(s16 *)(sreq + 2) * 4; /* PS1-layout */
    s32 slot = func_8001A1FC(cmd[0] & 0x3F);
    u8 *tone;
    s32 voice;
    s32 n;
    u16 vab;

    if (slot == -1) {
        return;
    }
    voice = cmd[3] & 0x1F;
    n = (cmd[3] & 0x60) >> 5;
    tone = PS1_P(u8, slot * 0x1820 + ((((cmd[2] >> 4) + (cmd[1] & 0x7F) * 0x10) << 5) + (VAB_AREA + 0x820)));
    vab = D_800C1CC8[slot].v;
    for (; n >= 0; tone += 0x20, n--, voice++) {
        if ((u16)voice >= 0x18) {
            break;
        }
        if (func_8001A834(cmd, sreq) != 0) {
            func_8001A744(vab, cmd, tone, sreq);
        }
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001A968);
#endif

void func_80070114(s32 voice);
void _SsSndPlay_8007013c(s32 voice, s32 seq);
void SsSeqClose(s16 access_num);
void SsSepClose(s16 access_num);
extern u8 D_80098AD4[]; /* sequence table addresses at stride eight */
/* Sound_command_start_sequence (proposed). Reads a queued sound command and the bank/sequence tables.
 * Replaces the selected player slot through libsnd when priority permits;
 * a successful open starts playback and resets the fade halfword. */
#ifdef NON_MATCHING
/* FUNCTIONAL: sequence-player twin of the SEP command below.
 * Equivalence test: src/pc/functest/func_8001AA8C.c. */
typedef struct { s16 access; s8 mode, priority; u8 sequence, played; s16 command; } MainSeqSlot;
PS1_LAYOUT(MainSeqSlot, 8);
s16 SsSeqOpen(u32 address, s16 bank);
void SsSeqPlay(s16 access, s8 mode, s16 repeats);
void func_8001AA8C(u8 *arg) {
    /* PS1-layout: 8-byte command argument: signed id +2, force word +4; 4-byte command: bank +0, sequence +1, slot/priority +2; player slots use MainSeqSlot (8 bytes). */
    u8 *command = D_8008241C + *(s16 *)(arg + 2) * 4;
    s32 bank = func_8001A1FC(command[0] & 0x3F);
    s32 sequence;
    MainSeqSlot *slot;
    if (bank == -1) return;
    sequence = func_8001A238(command[1] & 0x7F);
    if (sequence == -1) return;
    slot = (MainSeqSlot *)D_80098AF8 + (command[2] >> 4);
    if (*(s32 *)(arg + 4) == 0 && slot->played && slot->command == *(s16 *)(arg + 2)) return;
    if ((command[2] & 15) < slot->priority) return;
    if (slot->access != -1 && slot->mode != -1) {
        if (slot->mode == 0) {
            func_80070114(slot->access);
            SsSeqClose(slot->access);
        } else {
            _SsSndPlay_8007013c(slot->access, slot->sequence);
            SsSepClose(slot->access);
        }
    }
    slot->access = SsSeqOpen(*(u32 *)(D_80098AD4 + sequence * 8), D_800C1CC8[bank].v);
    slot->priority = command[2] & 15;
    slot->mode = 0;
    if (slot->access != -1) {
        if (command[1]) {
            SsSeqPlay(slot->access, 1, 0);
        } else {
            SsSeqPlay(slot->access, 1, 1);
        }
        D_800AD152[0] = 0x7F;
        /* PS1-layout: 8-byte command argument: signed id +2, force word +4; 4-byte command: bank +0, sequence +1, slot/priority +2; player slots use MainSeqSlot (8 bytes). */
        slot->command = *(u16 *)(arg + 2);
    }
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001AA8C);
#endif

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
extern u8 D_80098AD1[]; /* the SeqSlot table's byte b1 and its address, reached through their own symbols */
extern s16 D_800AD152[];
s16 SsSepOpen(u32 addr, s16 vab_id, s16 seq_num);
void SsSepPlay(s16 access_num, s16 seq_num, s8 play_mode, s16 l_count);
extern u8 D_800AD140[];

/* Starts the SEP of the sound command sreq (D_8008241C[halfword at +2]): the record names the bank slot (func_8001A1FC of byte 0), the
 * SEP (func_8001A238 of byte 1) and in bytes 2..3 the player slot and its priority, and the sequence number. A command with no argument
 * that is already playing in its slot only resets the fade. A slot in use is closed first. */
void func_8001AC58(u8 *sreq) {
    u8 *cmd = D_8008241C + *(s16 *)(sreq + 2) * 4; /* PS1-layout */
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
    if (*(s32 *)(sreq + 4) == 0 && sl->played != 0 && sl->cmd == *(s16 *)(sreq + 2)) { /* PS1-layout */
        D_800AD152[0] = 0x7F;
        return;
    }
    if ((cmd[2] & 0xF) < sl->prio) {
        return;
    }
    if (sl->acc != -1 && sl->mode != -1) { /* sl->mode is read twice: a cached local is 10 differing lines (formlint) */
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
        sl->cmd = *(u16 *)(sreq + 2); /* PS1-layout */
    }
}

extern u8 D_80098840;

/* Steps a volume-like halfword down (dir mask 0x01) or up (dir mask 0x02) by D_80098840, clamped to 0..0x7F.
 * Returns 1 while it is still moving, 0 when a bound was reached or no bit was set. */
s32 func_8001AE6C(s32 dir, u16 *vol) {
    s32 moving = 0;

    if (dir & 3) {
        moving = 1;
        if (dir & 1) {
            *vol -= D_80098840;
            if ((s16)*vol <= 0) {
                *vol = 0;
                moving = 0;
            }
        } else {
            *vol += D_80098840;
            if ((s16)*vol >= 0x7F) {
                *vol = 0x7F;
                moving = 0;
            }
        }
    }
    return moving;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence test src/pc/functest/func_8001AEF0.c (the asm modelled, the library calls logged in order). Not
 * matched (docs/hard-m7-lane6.md): 26 differing lines, 1,028 vs 1,024 bytes, score 270 (m7-lane6big2; 101, 1,036 B, 4,250 before): the
 * voice loop (the asm walks one pointer at +4 of each slot, mode at -2 and sequence at 0, where the C indexes the mode) and the reverb's last
 * store (the asm stores the pointer it read through; storing it back from `rev` is 23 lines but needs PS1_A's round trip). The sound mixer, once a frame while D_80098958 is nonzero: step the four fades the bit pairs
 * of D_80098788 ask for, set the master, serial-input and CD volumes from the products of the levels and fades (each scaled by 127), the
 * mono/stereo mode, the volume of each active voice, the reserved voice count, and walk the reverb change (type first, depth 30 frames
 * later). */
typedef struct {
    u8 pad0[2];
    u16 flags;                          /* 0x02 */
    s16 level4, level6, level8, levelA; /* 0x04..0x0A */
    u16 fadeC, fadeE, fade10, fade12;   /* 0x0C..0x12 */
    CdlATV atv;                         /* 0x14 */
    s8 reserved, reservedPrev;          /* 0x18, 0x19 */
    u8 reverbStep, reverbWait;          /* 0x1A, 0x1B */
    u32 reverb;    /* 0x1C: address of the wanted reverb record: type, left, right depth (C1) */
    u32 reverbCur; /* 0x20: the one in effect */
} SndCtl;
PS1_LAYOUT(SndCtl, 0x24); /* the view's extent (the fields the mixer uses from D_800AD140), not the size of the whole object */
extern u8 D_800AD140[];
extern s8 D_800C1B68[];
extern s16 D_80098AF8[];
extern s8 D_80098AFA[];
extern u8 D_80098AFC[];
void func_80070974(s32 arg0);
void Cd_enqueue_2(s32 arg0, s32 arg1, s32 arg2);

void func_8001AEF0(void) {
    SndCtl *s = (SndCtl *)D_800AD140; /* PS1-layout */
    s32 v;
    s32 i;
    u8 *rev;
    SepSlot *sl;
    u8 bits;
    s32 mvol;
    s32 svol;

    if (func_8001AE6C(D_80098788 & 3, &s->fadeC) == 0) {
        D_80098788 &= 0xFC;
    }
    if (func_8001AE6C((D_80098788 & 0xC) >> 2, &s->fade10) == 0) {
        D_80098788 &= 0xF3;
    }
    if (func_8001AE6C((D_80098788 & 0x30) >> 4, &s->fade12) == 0) {
        D_80098788 &= 0xCF;
    }
    bits = D_80098788;
    D_80098958 |= 0x400;
    if (func_8001AE6C(bits >> 6, &s->fadeE) == 0) {
        if (D_80098788 & 0x40) {
            Cd_enqueue_2(0, 1, 0);
        }
        D_80098788 &= 0x3F;
    }
    mvol = (s16)s->level4 * (s16)s->fadeC / 127;
    SsSetMVol(mvol, mvol);
    if (!(s->flags & 0x8000)) {
        svol = (s16)s->level6 * (s16)s->fadeE / 127;
        SsSetSerialVol(0, svol, svol);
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
    sl = (SepSlot *)D_80098AF8;
    for (i = 0; i < 4; i++, sl++) {
        if (sl->acc != -1 && D_80098AFA[i * 8] != -1) {
            v = (s16)s->levelA * (s16)s->fade12 / 127;
            if (D_80098AFA[i * 8] == 0) {
                func_80070634(sl->acc, v, v);
            } else {
                func_80070694(sl->acc, sl->seq, v, v);
            }
        }
    }
    D_80098958 &= ~0x400;
    if (s->reserved != s->reservedPrev) {
        func_80070974(0);
        SsSetReservedVoice(s->reserved);
    }
    s->reservedPrev = s->reserved;
    rev = PS1_KUSEG_P(u8, s->reverb); /* the word can hold a masked link (a primitive written through an OT slot past the table): the PS1 reads it through KUSEG */
    switch (s->reverbStep) {
    case 0:
        if (s->reverb != s->reverbCur) {
            SsUtSetReverbType(rev[0]);
            SsUtReverbOn();
            s->reverbWait = 0x1E;
            s->reverbStep++;
        }
        break;
    case 1:
        s->reverbWait--;
        if (s->reverbWait == 0) {
            if (rev[0] != 0) {
                SsUtSetReverbDepth(rev[2], rev[2]);
                SsSetRVol(rev[1], rev[1]);
            }
            s->reverbStep = 0;
            s->reverbCur = s->reverb;
        }
        break;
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
/* FUNCTIONAL (m7-names16-r1fix2): the matching form walks one sequence pointer 8 bytes a slot from +4 to +0x24 (0x80098B1C), past the
 * 32-byte slot table that ends at the flag word D_80098B18, and no honest C object covers that; the slot-record forms miss (this one
 * 20 lines, 152 of 168 B; the +4 field form 13 lines, 164 B). Checked by its functest. Starts the sound of each of the four 8-byte
 * slots at D_80098AF8 that is in use: by access number alone when the mode byte (+2) is 0, otherwise with its sequence number (+4). */
void func_8001B33C(void) {
    SepSlot *slots = (SepSlot *)D_80098AF8; /* PS1-layout */
    s32 i;

    for (i = 0; i < 4; i++) {
        if (slots[i].acc != -1 && slots[i].mode != -1) {
            if (slots[i].mode == 0) {
                func_80070114(slots[i].acc);
            } else {
                _SsSndPlay_8007013c(slots[i].acc, slots[i].seq);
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
/* FUNCTIONAL: equivalence checked against the asm by pc_functest (src/pc/functest/func_8001BB4C.c: an asm model, literal rows, random scenes from every state).
 * Matching attempts: docs/hard.md (88 differing lines at best, in a byte-offset form kept outside the repository). m7-lane6big14 put that form's
 * order on the typed names: 470 differing lines, score 21,803, 2,840 B to 252 lines, 3,640, 3,232 B against 3,236 (tools/diff.py --nonmatching):
 * the work block through pointers made at the top of the loop body (w, its parameters q = w + 2, the bank words r = w + 7) and, where the asm uses
 * the absolute address, through D_800C5604 itself; the sector address as `(D_800987A8 << 11) + ring`; the texture-page row written out twice; the
 * sequence table through its own symbols (D_80098AD4, D_80098AD1). Left: the record pointer and x in each other's registers, the shared 0x20
 * of type 1 and the sequence table's index reloads. The loader's chunk dispatcher: Cd_state 0..2 start the read (as
 * Cd_state_read_buffer does), state 3 consumes the sectors the ring holds, one by one: sub-state D_800989C8 0 reads a record header (type,
 * size, count and up to eight parameters, as words) into the work block D_800C5604 and acts on the type; sub-states 1..9 (type + 1) then
 * take the data sectors: copies to RAM, image uploads in chunks through LoadImage, sound-bank (VAB) and sequence data. State 4 ends the
 * request. Work block words: [0] bytes left, [1] sectors left, [2..9] the record's parameters, [12] and [13] chunk counters. */
extern RECT D_8009BE48; /* the rectangle LoadImage is given */
extern s32 D_800C5604[];
extern s32 D_800987A8; /* the ring slot being consumed */
extern u32 D_80098A54; /* the current record's type */
void func_8001CF98(s32 file);

void func_8001BB4C(void) {
    RECT *rect;
    s32 *cnt;
    s32 *w;
    s32 *q; /* the record's parameters, w[2..] */
    s32 *r; /* the sound bank's words around its flag byte, w[7] */
    u8 *ring;
    u8 *data;
    u32 *rec;
    u8 *dst;
    u8 *src;
    u32 type;
    u32 x;
    u32 y;
    u32 k;
    s32 v;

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
            ring = Cd_sector_ring[0].data;
            w = D_800C5604;
            q = w + 2;
            r = w + 7;
            switch (D_800989C8) {
            case 0:
                data = (D_800987A8 << 11) + ring;
                type = *(u32 *)data;
                D_80098A54 = type;
                if (type == (u32)-1) {
                    Cd_state = 4;
                    return;
                }
                w[0] = ((u32 *)data)[1];
                w[1] = ((u32 *)data)[2];
                rec = (u32 *)data;
                switch (type) {
                case 0:
                    q[0] = rec[3];
                    q[-1] -= 1;
                    break;
                case 1:
                    v = rec[3];
                    q[0] = v;
                    q[1] = rec[4];
                    q[2] = rec[5];
                    q[3] = rec[6];
                    q[4] = rec[7];
                    q[5] = rec[8];
                    q[6] = rec[9];
                    q[7] = rec[10];
                    q[11] = 0;
                    q[10] = 0;
                    rect = &D_8009BE48;
                    if (v != -1) {
                        x = rec[3];
                        if (x < 0x140) {
                            y = rec[4];
                            k = y + ((y & 0x100) >> 4);
                            k -= 0xF0;
                            k -= y & 0x100;
                            func_800176A4(data + 0x100, (u16 *)D_800AD168 + (x + (k << 8)), ((rec[6] * rec[5]) >> 4) * 2);
                            y = rec[4];
                            k = y + ((y & 0x100) >> 4);
                            k -= 0xF0;
                            k -= y & 0x100;
                            D_80098868 |= 1 << k;
                        } else {
                            rect->x = x;
                            D_8009BE48.y = rec[4];
                            D_8009BE48.w = rec[5];
                            D_8009BE48.h = rec[6];
                            LoadImage(rect, data + 0x100); /* PS1-layout: the image after the 0x100-byte header */
                        }
                    }
                    rect->w = 0x20;
                    rect->h = 0x20;
                    cnt = &D_800C5604[1];
                    *cnt -= 1;
                    break;
                case 3:
                    q[0] = rec[3];
                    q[1] = rec[4];
                    q[2] = rec[5];
                    q[3] = rec[6];
                    q[11] = 0;
                    q[10] = 0;
                    D_8009BE48.w = 0x20;
                    D_8009BE48.h = 0x20;
                    break;
                case 4:
                case 9:
                case 10:
                    x = rec[3];
                    if (x < 0x100) {
                        y = rec[4];
                        k = y + ((y & 0x100) >> 4);
                        k -= 0xF0;
                        k -= y & 0x100;
                        func_800176A4(data + 0x100, (u16 *)D_800AD168 + (x + (k << 8)), ((rec[6] * rec[5]) >> 4) * 2);
                        y = rec[4];
                        k = y + ((y & 0x100) >> 4);
                        k -= 0xF0;
                        k -= y & 0x100;
                        D_80098868 |= 1 << k;
                    } else {
                        rect = &D_8009BE48;
                        rect->x = x;
                        D_8009BE48.y = rec[4];
                        if (D_80098A54 != 10) {
                            D_8009BE48.w = rec[5];
                            v = rec[6];
                        } else {
                            v = (rec[5] * rec[6]) >> 6;
                            D_8009BE48.w = 0x40;
                        }
                        D_8009BE48.h = v;
                        LoadImage(rect, data + 0x100); /* PS1-layout: the image after the 0x100-byte header */
                    }
                    D_800989C8 = 0;
                    goto next;
                case 5:
                    q[0] = rec[3];
                    q[1] = rec[4];
                    q[2] = rec[5];
                    q[3] = rec[6];
                    q[4] = rec[3] * 0x1820 + VAB_AREA;
                    *(u8 *)&q[5] = 1;
                    if (rec[3] == 4) {
                        if (D_800C1CC8[4].id == rec[4]) {
                            *(u8 *)&q[5] = 0;
                        }
                        if (D_80098958 & 0x800) {
                            func_8001B33C();
                            *(u8 *)&q[5] = 1;
                        }
                    }
                    if (*(u8 *)&D_800C5604[7] == 1) {
                        D_800C1CC8[rec[3]].id = rec[4];
                        D_800C1CC8[rec[3]].w4 = rec[5];
                        if (D_800C1CC8[rec[3]].v != -1) {
                            SsVabClose(D_800C1CC8[rec[3]].v);
                        }
                    }
                    cnt = &D_800C5604[1];
                    *cnt -= 1;
                    break;
                case 7:
                    D_800C5604[4] = *(u32 *)(D_80098AD4 + rec[3] * 8) = rec[5] + SEQ_AREA;
                    *(u8 *)&D_800C5604[5] = 0;
                    k = rec[3];
                    if (D_80098AD0[k * 8] != rec[4]) {
                        D_80098AD0[k * 8] = rec[4];
                        *(u8 *)&D_800C5604[5] = 1;
                    }
                    break;
                case 8:
                    D_800C5604[5] = *(u32 *)(D_80098AD4 + rec[3] * 8) = rec[6] + SEQ_AREA;
                    *(u8 *)&D_800C5604[6] = 0;
                    k = rec[3];
                    if (D_80098AD0[k * 8] != rec[4]) {
                        D_80098AD0[k * 8] = rec[4];
                        D_80098AD1[rec[3] * 8] = rec[5];
                        *(u8 *)&D_800C5604[6] = 1;
                    }
                    break;
                }
                D_800989C8 = D_80098A54 + 1;
                break;
            case 1: /* plain data: w[0] bytes to the address in w[2] */
                if ((u32)w[0] >= 0x800) {
                    func_800176DC((D_800987A8 << 11) + ring, PS1_P(u8, w[2]), 0x40);
                    PC_HOOK(cpu_sector_copy);
                    w[0] -= 0x800;
                    w[2] += 0x800;
                } else {
                    dst = PS1_P(u8, w[2]);
                    src = (D_800987A8 << 11) + ring;
                    if (w[0] != 0) {
                        do {
                            *dst++ = *src++;
                            w[0] -= 1;
                            PC_HOOK(cpu_copy_byte);
                        } while (w[0] != 0);
                    }
                }
                cnt = &D_800C5604[1];
                *cnt -= 1;
                if (*cnt == 0) {
                    D_800989C8 = 0;
                }
                break;
            case 2: /* an image of 32x32 blocks, one block per sector: origin w[6], w[7], w[8] x w[9] pixels */
                rect = &D_8009BE48;
                rect->x = D_800C5604[6] + ((u32)D_800C5604[12] << 5);
                D_8009BE48.y = D_800C5604[7] + ((u32)D_800C5604[13] << 5);
                LoadImage(rect, (D_800987A8 << 11) + ring);
                D_800C5604[12] += 1;
                if (D_800C5604[12] == (s32)((u32)D_800C5604[8] >> 5)) {
                    D_800C5604[12] = 0;
                    D_800C5604[13] += 1;
                    if (D_800C5604[13] == (s32)((u32)D_800C5604[9] >> 5)) {
                        D_800989C8 = 0;
                    }
                }
                break;
            case 4: /* the same for a record of type 3: origin w[2], w[3], w[4] x w[5] blocks */
                rect = &D_8009BE48;
                rect->x = q[0] + ((u32)q[10] << 5);
                D_8009BE48.y = q[1] + ((u32)q[11] << 5);
                LoadImage(rect, (D_800987A8 << 11) + ring);
                q[10] += 1;
                if (q[10] == q[2]) {
                    q[10] = 0;
                    q[11] += 1;
                    if (q[11] == q[3]) {
                        D_800989C8 = 0;
                    }
                }
                break;
            case 6: /* a sound bank: header copy, then the body through the SPU */
                if (*(u8 *)r == 0) {
                    r[-6] -= 1;
                    if (r[-6] == 0) {
                        D_800989C8 = 0;
                    }
                } else if (r[-2] >= 0x800) {
                    func_800176DC((D_800987A8 << 11) + ring, PS1_P(u8, r[-1]), 0x40);
                    PC_HOOK(cpu_sector_copy);
                    r[-1] += 0x800;
                    r[-2] -= 0x800;
                } else if (r[-2] != 0) {
                    func_80017684((s32 *)((D_800987A8 << 11) + ring), PS1_P(s32, r[-1]), r[-2] / 4);
                    r[-2] = 0;
                    D_800C1CC8[r[-5]].v = SsVabOpenHeadSticky(PS1_P(u8, r[-5] * 0x1820 + VAB_AREA), r[-5], r[-3]);
                } else {
                    if (SsVabTransBodyPartly((D_800987A8 << 11) + ring, 0x800, D_800C1CC8[r[-5]].v) == D_800C1CC8[r[-5]].v) {
                        D_800989C8 = 0;
                    }
                    SsVabTransCompleted(1);
                    PC_HOOK(cpu_vab_body);
                }
                break;
            case 8: /* sequence data (type 7): w[0] bytes to the address in w[4], when w[5] says so */
                if ((u32)w[0] >= 0x800) {
                    if (*(u8 *)&w[5] != 0) {
                        func_800176DC((D_800987A8 << 11) + ring, PS1_P(u8, w[4]), 0x40);
                        PC_HOOK(cpu_sector_copy);
                    }
                    w[0] -= 0x800;
                    w[4] += 0x800;
                } else {
                    if (*(u8 *)&w[5] != 0) {
                        dst = PS1_P(u8, w[4]);
                        src = (D_800987A8 << 11) + ring;
                        if (w[0] != 0) {
                            do {
                                *dst++ = *src++;
                                w[0] -= 1;
                                PC_HOOK(cpu_copy_byte);
                            } while (w[0] != 0);
                        }
                    }
                    D_800989C8 = 0;
                }
                break;
            case 9: /* the same for type 8: address w[5], flag w[6] */
                if ((u32)w[0] >= 0x800) {
                    if (*(u8 *)&w[6] != 0) {
                        func_800176DC((D_800987A8 << 11) + ring, PS1_P(u8, w[5]), 0x40);
                        PC_HOOK(cpu_sector_copy);
                    }
                    w[0] -= 0x800;
                    w[5] += 0x800;
                } else {
                    if (*(u8 *)&w[6] != 0) {
                        dst = PS1_P(u8, w[5]);
                        src = (D_800987A8 << 11) + ring;
                        if (w[0] != 0) {
                            do {
                                *dst++ = *src++;
                                w[0] -= 1;
                                PC_HOOK(cpu_copy_byte);
                            } while (w[0] != 0);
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
 * Matches only under -fno-expensive-optimizations (docs/hard.md). The per-frame CD supervisor (once per frame from game.c): after an
 * error reset the drive; while reading, poll the status and, once the position reaches the end of the request's range, queue the next
 * chunk or pause; then run the state handler of the current request. */
/* m7-mainfix1: 31 differing lines, 340/336 B; independent assembly model
 * and mutant checks in src/pc/functest/Cd_supervise.c. */
extern u8 D_80098A9D[]; /* the position bytes of the last result */
extern u32 D_80087680[]; /* per request kind: code address of its state handler */
extern u32 D_800989D8, D_800989B8, D_800989C0;
void Cd_enqueue_4_id(u32 id);

void Cd_supervise(void) {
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
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", Cd_supervise);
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
extern u8 D_80098814[]; /* the read position (CdlLOC) */
#ifdef NON_MATCHING
/* Starts the sector-by-sector read of file `file` into `dest`: resets the state bytes, sets the read position from the file's LBA, the destination
 * and the remaining size, installs Cd_ready_cb_buffer and issues the seek (2) and read (6) commands.
 * FUNCTIONAL; equivalence test: src/pc/functest/func_8001CC7C.c. The original rebuilds the addresses of D_80098814 and D_80098A98 before each call
 * where cc1 keeps them in saved registers (docs/hard.md, "func_8001CC7C"), the only difference. */
void Cd_ready_cb_buffer(u8 intr, u8 *result);

void func_8001CC7C(s32 file, u8 *dest) {
    s32 lba;

    lba = Cd_file_table[file].lba;
    D_800988C0 = 1;
    D_80098B42 = 7;
    Cd_error_flags = 0;
    D_80098828 = 0;
    D_80098964 = 0;
    D_80098A7C = lba;
    CdIntToPos(lba, D_80098814);
    D_800987A4 = PS1_A(dest);
    D_8009881C = Cd_file_table[file].size;
    CdReadyCallback(Cd_ready_cb_buffer);
    Cd_control_b_retry(2, D_80098814, D_80098A98);
    Cd_control_b_retry(6, NULL, D_80098A98);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", func_8001CC7C);
#endif


/* CdReady callback of the read into a buffer: each data-ready sector (interrupt 1) is checked against the expected position (error 0x40); whole 0x800-byte sectors go to the destination D_800987A4 (the first word of the first one is checked against the file table's first4, error 0x20), the last partial sector is copied byte by byte, and the drive is paused when the file is done. Any other interrupt is error 4; an error sets D_800988C0 to 0x80 and removes the callback. */
void Cd_ready_cb_buffer(u8 intr, u8 *result) {
    s32 pos;
    s32 bytes_left;
    u8 *src;
    u32 flags;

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



/* Like func_8001CC7C, for the ring-buffer reader: clear the ring flags and the write index, set up the position and size of file `file` and install Cd_ready_cb_ring.
 * MATCHING (m7-farmperm3, a farm permuter best of score 10): the read position is held in a local `pos` taken before the flag-clearing loop. */
void Cd_ready_cb_ring(u8 intr, u8 *result);

void func_8001CF98(s32 file) {
    u8 *pos;
    s32 i;
    s32 lba;

    pos = D_80098814;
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
    CdIntToPos(lba, pos);
    D_8009881C = Cd_file_table[file].size;
    CdReadyCallback(Cd_ready_cb_ring);
    Cd_control_b_retry(6, D_80098814, D_80098A98);
}

/* CdReady callback of the ring reader: stores each data-ready sector (checked against the expected position, error 0x40) in the next slot of Cd_sector_ring and marks it in Cd_ring_flags (a slot still full is error 1, another interrupt error 4); when the remaining size D_8009881C is used up, or on an error, it removes the callbacks and pauses the drive. */
void Cd_ready_cb_ring(u8 intr, u8 *result) {
    s32 pos;
    u32 flags;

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
#ifdef NON_MATCHING
/* FUNCTIONAL: this C was MATCHING with a comment that justifies the code by the compiler's output (D10) (devicelint); kept as the PC body, the PS1 build is INCLUDE_ASM. Its byte identity at commit 359cd9866 is the equivalence proof (no functest). */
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
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80017618", Cd_enqueue_4_id);
#endif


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

/* Queues a kind-7 CD request for `sector` at Cd_request_tail. First drops the kind-7 requests behind the head, each by shifting
 * the later records down 0x10; the scan steps on without testing the record that moved into the slot, so two adjacent kind-7
 * requests leave one queued. Called by Cd_enqueue_7_file and the file loaders. */
void Cd_enqueue_7(s32 sector) {
    CdRequest *rec;
    CdRequest *dst;
    CdRequest *tail;

    for (rec = &Cd_request_queue[1]; rec < CD_TAIL(); rec += 1) {
        if (rec->kind == 7) {
            for (dst = rec; dst + 1 < CD_TAIL(); dst += 1) {
                dst->kind = dst[1].kind;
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

void func_80012E98(s16 arg0);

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
s32 Sce_flag_test(u32 flag) {
    /* unused frame slot shared with the sibling functions func_800323FC, func_80012988, Stage_copy_halfwords (in this unit): the same 8 B frame, registers saved at sp+none, unused local area sp+0..7 */
    u8 pad[8]; /* unused: only reproduces the original's 8-byte stack frame */
    s32 bit = flag & 7;
    s32 idx = flag >> 3;
    s32 mask = 0x80 >> bit;

    return (Sce_flag[idx] & mask) != 0;
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence checked against the asm by hand, by make nonmatching-check and by the native test src/pc/functest/func_8001DA8C.c (pc_functest); the boot-rung RAM compare (M7) is pending. */
/* Nested mode tests reduce the current configured build from 50 to 38 differing
 * lines (584 B against 580 B); flag-store and branch-delay scheduling remain.
 * The older permuter result reading an uninitialized local remains rejected. */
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
    if (*sum != 0) {
        if ((n - 0x53A) < 3) {
            *sum = Sce_flag_test(0x53A) + Sce_flag_test(0x53B) + Sce_flag_test(0x53C);
        }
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

extern u8 D_800B5600[]; /* a 3-byte list of the scenario flags (minus 0x4FF) set at the moment */
extern u8 D_800B5604[]; /* a 0x20-byte list of the same */

/* Clears scenario flag id; for the flags 0x500..0x51F it also removes its entry (id - 0x4FF) from the two lists at D_800B5604
 * (0x20 bytes) and D_800B5600 (3 bytes). */
/* MATCHING (m7-swfix21; was FUNCTIONAL, 7 differing lines): the flag byte's address formed as the base first, then the byte index added (`flag += id >> 3`;
 * `&Sce_flag[id >> 3]` adds them the other way round), and the mask 0x80 in `i` (m7-farmperm4). Native test src/pc/functest/func_8001DCD0.c (kept). */
void func_8001DCD0(u32 id) {
    u8 *flag = Sce_flag;
    s32 i = 0x80;

    flag += id >> 3;
    *flag &= ~(i >> (id & 7));
    if (id - 0x500 < 0x20) {
        for (i = 0; i < 0x20; i++) {
            if (D_800B5604[i] == id - 0x4FF) {
                D_800B5604[i] = 0;
                break;
            }
        }
        for (i = 0; i < 3; i++) {
            if (D_800B5600[i] == id - 0x4FF) {
                D_800B5600[i] = 0;
                break;
            }
        }
    }
}
