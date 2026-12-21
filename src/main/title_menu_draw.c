#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgpu.h"

/* The rest of the original game unit after Title_draw_backdrop (0x80014394..0x80014AC0): -G0, D1 amendment 2026-10-28 (sixteenth, user), docs/compiler.md.
 * Title_draw_lower_quads reads the display-buffer pointer D_80098934 by an absolute lui/lw before each of its two AddPrims, which only -G0 with a scalar extern
 * produces (at -G32 every device-free form is 27 lines off); Title_menu_tabs_draw is closer at -G0 as well (25 lines, score 1115, against 51 lines, score 2550, at -G32). */

/* One display buffer (PS1-layout, 0x90 bytes, two of them in a row from 0x800C0C48; the same type as src/main/game.c's): the display
 * environment, the drawing environment and an eight-entry ordering table. */
typedef struct {
    DISPENV disp;
    DRAWENV draw;
    u32 ot[8];
} GameDB;
PS1_LAYOUT(GameDB, 0x90);

extern u32 D_80098934; /* the address of the buffer being filled (a scalar: at -G0 each read is its own lui/lw) */
extern u16 Game_clear_count[];

/* Title scene, state 3 (after Title_draw_backdrop): queues two grey, opaque textured quads of the (0x140, 0x100) page, clut (0, 0x1F1), in small-OT entry 2:
 * one at x 0x38..0x108, y 0xB0..0xC0, one at x 0x20..0x120, y 0xD0..0xE8. What the picture shows is not known. Advances the primitive pointer at scratchpad 0x70. */
void Title_draw_lower_quads(void) {
    u32 *prim_cursor = (u32 *)MEMMAP_PTR(SCRATCHPAD(0x70));
    POLY_FT4 *quad = PS1_P(POLY_FT4, *prim_cursor);
    GameDB *display_buffer;

    setPolyFT4(quad);
    quad->tpage = GetTPage(0, 0, 0x140, 0x100);
    quad->clut = GetClut(0, 0x1F1);
    setXY4(quad, 0x38, 0xB0, 0x108, 0xB0, 0x38, 0xC0, 0x108, 0xC0);
    setUV4(quad, 0, 0xA0, 0xD0, 0xA0, 0, 0xB0, 0xD0, 0xB0);
    setRGB0(quad, 0x80, 0x80, 0x80);
    setSemiTrans(quad, 0);
    display_buffer = PS1_P(GameDB, D_80098934);
    AddPrim(&display_buffer->ot[2], quad);
    quad++;

    setPolyFT4(quad);
    quad->tpage = GetTPage(0, 0, 0x140, 0x100);
    quad->clut = GetClut(0, 0x1F1);
    setXY4(quad, 0x20, 0xD0, 0x120, 0xD0, 0x20, 0xE8, 0x120, 0xE8);
    setUV4(quad, 0, 0xB0, 0xFF, 0xB0, 0, 0xC8, 0xFF, 0xC8);
    setRGB0(quad, 0x80, 0x80, 0x80);
    setSemiTrans(quad, 0);
    display_buffer = PS1_P(GameDB, D_80098934);
    AddPrim(&display_buffer->ot[2], quad);
    quad++;
    *prim_cursor = PS1_A(quad);
}

extern s8 Game_stage_mode[];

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

/* Draws the title menu's tab strip (tab = the highlighted tab, 0..3): three tabs (rows at y 0x94, 0xA4 and 0xB4, the clut x 0x20 for the
 * highlighted one and 0x10 for the others), a fourth tab only while Game_clear_count is set (its picture and clut follow the signed byte
 * Game_stage_mode, 0..2; any other value leaves the packet unfilled but still links it) and a semi-transparent black plate behind them. The callers
 * pass a signed byte; the original compares the whole register, so the parameter is a word. The title screen objects in game.c call it
 * every frame of their menu steps. */
void Title_menu_tabs_draw(s32 tab) {
    POLY_FT4 *p = PS1_P(POLY_FT4, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    POLY_F4 *f;
    GameDB *db;

    MENU_TAB_QUAD(p, tab == 0 ? 0x20 : 0x10, 0x68, 0x94, 0xD8, 0xA4, 0, 0xC8, 0x70, 0xD8);
    p++;
    MENU_TAB_QUAD(p, tab == 1 ? 0x20 : 0x10, 0x68, 0xA4, 0xD8, 0xB4, 0x70, 0xC8, 0xE0, 0xD8);
    p++;
    MENU_TAB_QUAD(p, tab == 2 ? 0x20 : 0x10, 0x78, 0xB4, 0xC8, 0xC4, 0, 0xD8, 0x50, 0xE8);
    p++;
    if (Game_clear_count[0] != 0) {
        s32 row, lit_row;

        setlen(p, 9);
        setcode(p, 0x2C);
        p->tpage = GetTPage(0, 0, 0x140, 0x100);
        row = (Game_stage_mode[0] + 1) * 2;
        lit_row = row + 1; /* the highlighted tab's palette row; NEEDED: inline `row + 1` keeps the old branch shape (25 lines, 1360 / 1364 B) */
        p->clut = GetClut((tab == 3 ? lit_row : row + 2) * 0x10, 0x1F1);
        setRGB0(p, 0x80, 0x80, 0x80);
        setSemiTrans(p, 0);
        switch (Game_stage_mode[0]) {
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
        AddPrim(&PS1_P(GameDB, D_80098934)->ot[2], p);
        p++;
    }
    f = (POLY_F4 *)p;
    setcode(f, 0x28);
    setlen(f, 5);
    setRGB0(f, 0, 0, 0);
    setSemiTrans(f, 1);
    if (Game_clear_count[0] != 0) {
        setXY4(f, 0x60, 0x90, 0xE0, 0x90, 0x60, 0xD8, 0xE0, 0xD8);
    } else {
        setXY4(f, 0x60, 0x90, 0xE0, 0x90, 0x60, 0xC8, 0xE0, 0xC8);
    }
    db = PS1_P(GameDB, D_80098934);
    AddPrim(&db->ot[2], p++);
    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(p);
}
