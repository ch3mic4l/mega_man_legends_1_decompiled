#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgpu.h"

/* The rest of the original game unit after Title_draw_backdrop (0x80014394..0x80014AC0): -G0, D1 amendment 2026-10-28 (sixteenth, user), docs/compiler.md.
 * func_80014394 reads the display-buffer pointer D_80098934 by an absolute lui/lw before each of its two AddPrims, which only -G0 with a scalar extern
 * produces (at -G32 every device-free form is 27 lines off); func_8001456C is closer at -G0 as well (25 lines, score 1115, against 51 lines, score 2550, at -G32). */

/* One display buffer (PS1-layout, 0x90 bytes, two of them in a row from 0x800C0C48; the same type as src/main/game.c's): the display
 * environment, the drawing environment and an eight-entry ordering table. */
typedef struct {
    DISPENV disp;
    DRAWENV draw;
    u32 ot[8];
} GameDB;
PS1_LAYOUT(GameDB, 0x90);

extern u32 D_80098934; /* the address of the buffer being filled (a scalar: at -G0 each read is its own lui/lw) */
extern u16 D_800C1B28[];

/* Draws two grey, opaque textured quads (POLY_FT4) from the primitive buffer into small-OT entry 2: the first at x 0x38..0x108, y 0xB0..0xC0
 * (picture u 0..0xD0, v 0xA0..0xB0), the second at x 0x20..0x120, y 0xD0..0xE8 (u 0..0xFF, v 0xB0..0xC8); both use the texture page at
 * (0x140, 0x100) and the clut at (0, 0x1F1). Advances the primitive write pointer past both. */
void func_80014394(void) {
    u32 *prim_ptr = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    POLY_FT4 *p = PS1_P(POLY_FT4, *prim_ptr);
    GameDB *db;

    setPolyFT4(p);
    p->tpage = GetTPage(0, 0, 0x140, 0x100);
    p->clut = GetClut(0, 0x1F1);
    setXY4(p, 0x38, 0xB0, 0x108, 0xB0, 0x38, 0xC0, 0x108, 0xC0);
    setUV4(p, 0, 0xA0, 0xD0, 0xA0, 0, 0xB0, 0xD0, 0xB0);
    setRGB0(p, 0x80, 0x80, 0x80);
    setSemiTrans(p, 0);
    db = PS1_P(GameDB, D_80098934);
    AddPrim(&db->ot[2], p);
    p++;

    setPolyFT4(p);
    p->tpage = GetTPage(0, 0, 0x140, 0x100);
    p->clut = GetClut(0, 0x1F1);
    setXY4(p, 0x20, 0xD0, 0x120, 0xD0, 0x20, 0xE8, 0x120, 0xE8);
    setUV4(p, 0, 0xB0, 0xFF, 0xB0, 0, 0xC8, 0xFF, 0xC8);
    setRGB0(p, 0x80, 0x80, 0x80);
    setSemiTrans(p, 0);
    db = PS1_P(GameDB, D_80098934);
    AddPrim(&db->ot[2], p);
    p++;
    *prim_ptr = PS1_A(p);
}

#ifdef NON_MATCHING
/* FUNCTIONAL: equivalence test src/pc/functest/func_8001456C.c. Near-match: 25 differing lines, size 1360 vs 1364 bytes (score 1115 at -G0; it was 51 lines, score 2550 at -G32 and 304 lines,
 * 840 vs 1364 bytes, score 26490, with the quad as a called helper and the fourth tab filled per case). What is left is scheduling and branch layout:
 * the third tab's y and right-x stores, which the original makes after the colour bytes; the fourth tab's clut choice, whose arm for arg0 == 3 the
 * original reaches by a taken beq (here the other arm is, by a bne: eight forms of the choice tried, none moves it); the delay slots of the fourth
 * tab's default and of the plate's branch. */
extern s8 D_800C1B6B[];

/* The corners of a tab's quad: the rectangle (xl, yt)-(xr, yb) showing the texture rectangle (ul, vt)-(ur, vb). */
#define MENU_TAB_RECT(p, xl, yt, xr, yb, ul, vt, ur, vb) \
    {                                                   \
        (p)->x0 = xl;                                   \
        (p)->y0 = yt;                                   \
        (p)->x1 = xr;                                   \
        (p)->y1 = yt;                                   \
        (p)->x2 = xl;                                   \
        (p)->y2 = yb;                                   \
        (p)->x3 = xr;                                   \
        (p)->y3 = yb;                                   \
        setUV4(p, ul, vt, ur, vt, ul, vb, ur, vb);      \
    }
/* One textured quad of the menu's tab strip from the primitive buffer: MENU_TAB_RECT's corners on the page (0, 0, 0x140, 0x100) with the clut at
 * (clutx, 0x1F1), flat grey, linked into layer 2 of the display buffer (the original has it written out at each tab, so it is a macro here). */
#define MENU_TAB_QUAD(p, clutx, xl, yt, xr, yb, ul, vt, ur, vb)       \
    {                                                                  \
        setlen(p, 9);                                                  \
        setcode(p, 0x2C);                                              \
        (p)->tpage = GetTPage(0, 0, 0x140, 0x100);                     \
        (p)->clut = GetClut(clutx, 0x1F1);                             \
        MENU_TAB_RECT(p, xl, yt, xr, yb, ul, vt, ur, vb);              \
        setRGB0(p, 0x80, 0x80, 0x80);                                  \
        setSemiTrans(p, 0);                                            \
        db = PS1_P(GameDB, D_80098934);                             \
        AddPrim(&db->ot[2], p);                                        \
    }

/* Draws the title menu's tab strip (arg0 = the highlighted tab, 0..3): three tabs (rows at y 0x94, 0xA4 and 0xB4, the clut x 0x20 for the
 * highlighted one and 0x10 for the others), a fourth tab only while D_800C1B28 is set (its picture and clut follow the signed byte
 * D_800C1B6B, 0..2; any other value leaves the packet unfilled but still links it) and a semi-transparent black plate behind them. The callers
 * pass a signed byte; the original compares the whole register, so the parameter is a word. */
void func_8001456C(s32 arg0) {
    POLY_FT4 *p = PS1_P(POLY_FT4, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    POLY_F4 *f;
    GameDB *db;

    MENU_TAB_QUAD(p, arg0 == 0 ? 0x20 : 0x10, 0x68, 0x94, 0xD8, 0xA4, 0, 0xC8, 0x70, 0xD8);
    p++;
    MENU_TAB_QUAD(p, arg0 == 1 ? 0x20 : 0x10, 0x68, 0xA4, 0xD8, 0xB4, 0x70, 0xC8, 0xE0, 0xD8);
    p++;
    MENU_TAB_QUAD(p, arg0 == 2 ? 0x20 : 0x10, 0x78, 0xB4, 0xC8, 0xC4, 0, 0xD8, 0x50, 0xE8);
    p++;
    if (D_800C1B28[0] != 0) {
        s32 t;

        setlen(p, 9);
        setcode(p, 0x2C);
        p->tpage = GetTPage(0, 0, 0x140, 0x100);
        t = ((s8)D_800C1B6B[0] + 1) * 2;
        p->clut = GetClut((arg0 == 3 ? t + 1 : t + 2) * 0x10, 0x1F1);
        setRGB0(p, 0x80, 0x80, 0x80);
        setSemiTrans(p, 0);
        switch ((s8)D_800C1B6B[0]) {
        case 0:
            MENU_TAB_RECT(p, 0x84, 0xC4, 0xBC, 0xD4, 0x50, 0xD8, 0x88, 0xE8);
            break;
        case 1:
            MENU_TAB_RECT(p, 0x78, 0xC4, 0xC8, 0xD4, 0x88, 0xD8, 0xD8, 0xE8);
            break;
        case 2:
            MENU_TAB_RECT(p, 0x84, 0xC4, 0xBC, 0xD4, 0, 0xE8, 0x38, 0xF8);
            break;
        }
        db = PS1_P(GameDB, D_80098934);
        AddPrim(&db->ot[2], p);
        p++;
    }
    f = (POLY_F4 *)p;
    setcode(f, 0x28);
    setlen(f, 5);
    setRGB0(f, 0, 0, 0);
    setSemiTrans(f, 1);
    if (D_800C1B28[0] != 0) {
        setXY4(f, 0x60, 0x90, 0xE0, 0x90, 0x60, 0xD8, 0xE0, 0xD8);
    } else {
        setXY4(f, 0x60, 0x90, 0xE0, 0x90, 0x60, 0xC8, 0xE0, 0xC8);
    }
    db = PS1_P(GameDB, D_80098934);
    AddPrim(&db->ot[2], f);
    p++;
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(p);
}
#else
INCLUDE_ASM("asm/us/main/nonmatchings/game_80014394", func_8001456C);
#endif
