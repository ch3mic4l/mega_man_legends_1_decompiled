#include "common.h"
#include "ps1ptr.h"
#include "memmap.h"
#include "psyq/libgpu.h"

/* Title_draw_backdrop alone (0x80013FB8..0x80014394), cut out of game.c: -G0, D1 amendment 2026-10-27 (fourteenth, user), docs/compiler.md. It reads the
 * display-buffer pointer D_80098934 by an absolute lui/lw before each of its five AddPrims, which only -G0 with a scalar extern produces (a [] extern's
 * address stays in a saved register at -G0 and -G32 alike, and at -G32 a scalar extern goes through $gp). */

/* One display buffer (PS1-layout, 0x90 bytes, two of them in a row from 0x800C0C48; the same type as src/main/game.c's): the display
 * environment, the drawing environment and an eight-entry ordering table. */
typedef struct {
    DISPENV disp;
    DRAWENV draw;
    u32 ot[8];
} GameDB;
PS1_LAYOUT(GameDB, 0x90);

extern u32 D_80098934; /* the address of the buffer being filled (a scalar: at -G0 each read is its own lui/lw) */
extern u32 Main_ordering_tables[]; /* the big ordering tables, 0x1000 words each (two buffers) */
void Title_update_scene_frame(void);

/* Fills in the backdrop of the title scene from the primitive buffer (scratchpad 0x70): three textured quads and a semi-transparent gradient
 * strip, a draw-mode packet and a second gradient strip. The first quad (a 0x100-wide texture shown 0x20..0x11F by 8..0xA8) goes into the
 * big ordering table of the current buffer, the others into slots 7 and 6 of the display buffer's small table; the texture pages are
 * (1, 0, 0x140, 0x100) for the first and (1, 2, 0x240, 0x100) for the next two, the cluts at (0, 0x1F0) and (0, 0x1F2). Ends by calling
 * Title_update_scene_frame. */
void Title_draw_backdrop(void) {
    POLY_FT4 *p = PS1_P(POLY_FT4, *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)));
    POLY_G4 *g;
    GameDB *db;
    u8 *bigOt;

    setlen(p, 9);
    setcode(p, 0x2C);
    p->tpage = GetTPage(1, 0, 0x140, 0x100);
    p->clut = GetClut(0, 0x1F0);
    p->x0 = 0x20;
    p->y0 = 8;
    p->x1 = 0x11F;
    p->y1 = 8;
    p->x2 = 0x20;
    p->y2 = 0xA8;
    p->x3 = 0x11F;
    p->y3 = 0xA8;
    setUV4(p, 0, 0, 0xFF, 0, 0, 0xA0, 0xFF, 0xA0);
    setRGB0(p, 0x80, 0x80, 0x80);
    setSemiTrans(p, 0);
    bigOt = (u8 *)Main_ordering_tables + 0x210 + (*(u8 *)MEMMAP_PTR(SCRATCHPAD(0)) << 14); /* PS1-layout: slot 0x84 of each 0x4000-byte table */
    AddPrim(bigOt, p);
    p++;

    setlen(p, 9);
    setcode(p, 0x2C);
    p->tpage = GetTPage(1, 2, 0x240, 0x100);
    p->clut = GetClut(0, 0x1F2);
    p->x0 = 0;
    p->y0 = 0;
    p->x1 = 0xA0;
    p->y1 = 0;
    p->x2 = 0;
    p->y2 = 0xA0;
    p->x3 = 0xA0;
    p->y3 = 0xA0;
    setUV4(p, 0, 0, 0xA0, 0, 0, 0xA0, 0xA0, 0xA0);
    setRGB0(p, 0x80, 0x80, 0x80);
    setSemiTrans(p, 0);
    db = PS1_P(GameDB, D_80098934);
    AddPrim(&db->ot[7], p);
    p++;

    setlen(p, 9);
    setcode(p, 0x2C);
    p->tpage = GetTPage(1, 2, 0x240, 0x100);
    p->clut = GetClut(0, 0x1F2);
    p->x0 = 0xA0;
    p->y0 = 0;
    p->x1 = 0x140;
    p->y1 = 0;
    p->x2 = 0xA0;
    p->y2 = 0xA0;
    p->x3 = 0x140;
    p->y3 = 0xA0;
    setUV4(p, 0xA0, 0, 0, 0, 0xA0, 0xA0, 0, 0xA0);
    setRGB0(p, 0x80, 0x80, 0x80);
    setSemiTrans(p, 0);
    db = PS1_P(GameDB, D_80098934);
    AddPrim(&db->ot[7], p);
    p++;

    g = (POLY_G4 *)p;
    setlen(g, 8);
    setcode(g, 0x38);
    g->x0 = 0;
    g->y0 = 0x90;
    g->x1 = 0x140;
    g->y1 = 0x90;
    g->x2 = 0;
    g->y2 = 0xA0;
    g->x3 = 0x140;
    g->y3 = 0xA0;
    setRGB0(g, 0, 0, 0);
    setRGB1(g, 0, 0, 0);
    setRGB2(g, 0xFF, 0xFF, 0xFF);
    setRGB3(g, 0xFF, 0xFF, 0xFF);
    setSemiTrans(g, 1);
    db = PS1_P(GameDB, D_80098934);
    AddPrim(&db->ot[6], g);
    p++; /* the packets are 0x28 bytes apart whatever their size */

    SetDrawMode(p, 0, 0, GetTPage(1, 2, 0, 0), 0);
    db = PS1_P(GameDB, D_80098934);
    AddPrim(&db->ot[6], p);
    p++;
    g = (POLY_G4 *)p;

    g->y0 = 0xA2;
    g->y1 = 0xA2;
    setcode(g, 0x38);
    g->y2 = 0xF0;
    g->y3 = 0xF0;
    setlen(g, 8);
    g->x0 = 0;
    g->x1 = 0x140;
    g->x2 = 0;
    g->x3 = 0x140;
    setRGB0(g, 0, 0, 0);
    setRGB1(g, 0, 0, 0);
    setRGB2(g, 0xC0, 0xFF, 0xE0);
    setRGB3(g, 0xC0, 0xFF, 0xE0);
    setSemiTrans(g, 0);
    db = PS1_P(GameDB, D_80098934);
    AddPrim(&db->ot[7], g);
    p++;

    *(u32 *)MEMMAP_PTR(SCRATCHPAD(0x70)) = PS1_A(p);
    Title_update_scene_frame();
}
