/* Psy-Q LIBGPU, natively (docs/pc-port.md, "Ordering tables" and "libgpu HLE"). Only the functions the game's C calls
 * (plus the cheap neighbours); the link math and the primitive macros are include/psyq/libgpu.h's. The drawing and
 * transfer calls feed the software GPU's GP0 and GP1 ports (src/pc/gpu/gpu_soft.c) directly and synchronously: a call
 * has taken effect when it returns, so DrawSync has nothing to wait for and there is no pending state to order. Sources:
 * psx-spx's command formats (the GP0/GP1 words), and how the game's own code uses the calls (src/logo/main.c); the
 * library's code is not consulted. No public documentation of the library's calls or of the DRAWENV/DISPENV layouts was
 * read: the layouts, the defaults and every behaviour marked CHOICE are our choices, unverified until round 3 compares
 * them with PCSX-Redux (docs/pc-port.md, "libgpu HLE"). */
#include "psyq/libgpu.h"
#include "gpu_classic.h"
#include "gpu_soft.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <string.h>

#if !defined(__BYTE_ORDER__) || __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "the image transfers hand little-endian halfwords to the GPU as they lie in memory"
#endif

/* GP0 command bytes by name, so that no literal of the PS1 address kind appears (the lint reads 0x80... as one) */
#define GP0_FILL 0x02u
#define GP0_CLEAR_CACHE 0x01u
#define GP0_COPY_VRAM (0x80u << 24)
#define GP0_LOAD_IMAGE (0xA0u << 24)
#define GP0_STORE_IMAGE (0xC0u << 24)
#define GP0_E1 0xE1000000u
#define GP0_E2 0xE2000000u
#define GP0_E3 0xE3000000u
#define GP0_E4 0xE4000000u
#define GP0_E5 0xE5000000u

/* an ordering table of n >= 1 words, 4-aligned, inside the arena (every host pointer a game builds is one: ps1ram or a
 * PRIM_BUF buffer) */
static u32 ot_offset(const char *fn, const u32 *ot, s32 n) {
    u32 arena_size = (u32)(g_arena_end - g_arena) & ~3u;   /* whole words only, as the walker */
    uintptr_t off = (uintptr_t)ot - (uintptr_t)g_arena;

    if (n < 1) {
        ps1_fatal("%s: ordering table %p has %d entries", fn, (const void *)ot, (int)n);
    }
    if ((uintptr_t)ot < (uintptr_t)g_arena || off % 4 != 0 || off >= arena_size || (u32)n > (arena_size - off) / 4) {
        ps1_fatal("%s: ordering table %p with %d entries is not a 4-aligned range inside the arena [%p, %p)", fn,
                  (const void *)ot, (int)n, (const void *)g_arena, (const void *)g_arena_end);
    }
    return (u32)off;
}

/* forward: ot[i] links to ot[i + 1], ot[n - 1] ends the chain; drawn from ot (the PS1 library does the same in
 * software) */
void ClearOTag(u32 *ot, s32 n) {
    u32 off = ot_offset("ClearOTag", ot, n);
    s32 i;

    for (i = 0; i < n - 1; i++) {
        setaddr(&ot[i], off + 4 * (u32)(i + 1));
        setlen(&ot[i], 0);
    }
    termPrim(&ot[n - 1]);
    setlen(&ot[n - 1], 0);
}

/* reverse (the GPU-OTC DMA: DMA6): ot[i] links to ot[i - 1], ot[0] ends the chain; drawn from ot + n - 1 */
void ClearOTagR(u32 *ot, s32 n) {
    u32 off = ot_offset("ClearOTagR", ot, n);
    s32 i;

    termPrim(&ot[0]);
    setlen(&ot[0], 0);
    for (i = 1; i < n; i++) {
        setaddr(&ot[i], off + 4 * (u32)(i - 1));
        setlen(&ot[i], 0);
    }
}

void DrawOTag(u32 *ot) {
    gpu_walk_ot(ot);
}

/* ---- primitives ---------------------------------------------------------------------------------------------- */

u16 GetTPage(s32 tp, s32 abr, s32 x, s32 y) {
    return (u16)getTPage(tp, abr, x, y);
}

u16 GetClut(s32 x, s32 y) {
    return (u16)getClut(x, y);
}

void SetSemiTrans(void *p, s32 abe) {
    setSemiTrans(p, abe);
}

void SetTile(TILE *p) {
    setTile(p);
}

void AddPrim(void *ot, void *p) {
    addPrim(ot, p);
}

/* the XY word of a point or a size: y in the upper halfword, x in the lower */
static u32 xy_word(s32 x, s32 y) {
    return ((u32)y << 16) | ((u32)x & 0xFFFFu);
}

/* DR_MOVE: GP0(01h) (clear the texture cache: harmless, and it keeps the packet's classic five words), then GP0(80h)
 * from `rect` to (x, y). CHOICE for the first word: psx-spx documents the command, the library's exact packet is
 * checked against PCSX-Redux in round 3. */
void SetDrawMove(DR_MOVE *p, RECT *rect, s32 x, s32 y) {
    setlen(p, 5);
    p->code[0] = GP0_CLEAR_CACHE << 24;
    p->code[1] = GP0_COPY_VRAM;
    p->code[2] = xy_word(rect->x, rect->y);
    p->code[3] = xy_word(x, y);
    p->code[4] = xy_word(rect->w, rect->h);
}

/* the GP0(E3h) / GP0(E4h) words of the area `r`: top left, and bottom right inclusive (x + w - 1, y + h - 1) */
static u32 area_tl(const RECT *r) {
    return GP0_E3 | (((u32)r->y & 0x3FFu) << 10) | ((u32)r->x & 0x3FFu);
}

static u32 area_br(const RECT *r) {
    return GP0_E4 | (((u32)(r->y + r->h - 1) & 0x3FFu) << 10) | ((u32)(r->x + r->w - 1) & 0x3FFu);
}

void SetDrawArea(DR_AREA *p, RECT *r) {
    setlen(p, 2);
    p->code[0] = area_tl(r);
    p->code[1] = area_br(r);
}

/* GP0(E2h) for the texture window `tw` (x, y, w, h in texels): psx-spx's formula for a power-of-two window, mask =
 * (~(size - 1) & FFh) / 8 and offset = (position & FFh) / 8, per axis */
static u32 tex_window_word(const RECT *tw) {
    u32 mask_x = ((u32)~(tw->w - 1) & 0xFFu) >> 3;
    u32 mask_y = ((u32)~(tw->h - 1) & 0xFFu) >> 3;
    u32 off_x = ((u32)tw->x & 0xFFu) >> 3;
    u32 off_y = ((u32)tw->y & 0xFFu) >> 3;

    return GP0_E2 | mask_x | (mask_y << 5) | (off_x << 10) | (off_y << 15);
}

/* DR_MODE: GP0(E1h) with the page bits of `tpage` (0-8 and 11), DTD and DFE, then GP0(E2h) for `tw`, or, with `tw` NULL,
 * a GP0(00h) NOP: the texture window is left as it is (CHOICE; round 3 checks the packet). */
void SetDrawMode(void *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw) {
    DR_MODE *m = (DR_MODE *)p;

    setlen(m, 2);
    m->code[0] = GP0_E1 | ((u32)tpage & 0x9FFu) | ((dtd ? 1u : 0u) << 9) | ((dfe ? 1u : 0u) << 10);
    m->code[1] = tw != NULL ? tex_window_word(tw) : 0;
}

/* ---- VRAM transfers ------------------------------------------------------------------------------------------ */

/* a rectangle the transfer commands take: 0 < w <= 1024, 0 < h <= 512; an empty one is nothing to do (CHOICE), a larger
 * one is a bug here (the hardware would wrap it) */
static int image_rect_ok(const char *fn, const RECT *r) {
    if (r == NULL) {
        ps1_fatal("%s: NULL rectangle", fn);
    }
    if (r->w <= 0 || r->h <= 0) {
        return 0;
    }
    if (r->w > GPU_SOFT_VRAM_W || r->h > GPU_SOFT_VRAM_H) {
        ps1_fatal("%s: rectangle %dx%d is larger than VRAM", fn, (int)r->w, (int)r->h);
    }
    return 1;
}

/* GP0(A0h) with the header and then the data, in chunks of 256 words from `p` (a host pointer, any alignment, anywhere:
 * ps1ram, a native buffer, the stack). Exactly w * h halfwords are read; the odd last word's upper half is zero. */
void LoadImage(RECT *rect, u8 *p) {
    u32 hdr[3];
    u32 left;
    u32 off = 0;

    if (!image_rect_ok("LoadImage", rect)) {
        return;
    }
    if (p == NULL) {
        ps1_fatal("LoadImage: NULL data pointer");
    }
    hdr[0] = GP0_LOAD_IMAGE;
    hdr[1] = xy_word(rect->x, rect->y);
    hdr[2] = xy_word(rect->w, rect->h);
    gpu_soft_gp0(hdr, 3);
    left = (u32)rect->w * (u32)rect->h * 2u;
    while (left > 0) {
        u32 buf[256];
        u32 n = left < sizeof(buf) ? left : (u32)sizeof(buf);

        memset(buf, 0, sizeof(buf));
        memcpy(buf, p + off, n);
        gpu_soft_gp0(buf, (n + 3u) / 4u);
        off += n;
        left -= n;
    }
}

/* GP0(C0h), then the pixels read back a word at a time into `p` (exactly w * h halfwords written) */
void StoreImage(RECT *rect, u8 *p) {
    u32 hdr[3];
    u32 left;
    u32 off = 0;

    if (!image_rect_ok("StoreImage", rect)) {
        return;
    }
    if (p == NULL) {
        ps1_fatal("StoreImage: NULL data pointer");
    }
    hdr[0] = GP0_STORE_IMAGE;
    hdr[1] = xy_word(rect->x, rect->y);
    hdr[2] = xy_word(rect->w, rect->h);
    gpu_soft_gp0(hdr, 3);
    left = (u32)rect->w * (u32)rect->h * 2u;
    while (left > 0) {
        u32 word = gpu_soft_gpuread();
        u32 n = left < 4u ? left : 4u;

        memcpy(p + off, &word, n);
        off += n;
        left -= n;
    }
}

/* GP0(80h) from `rect` to (x, y) */
void MoveImage(RECT *rect, s32 x, s32 y) {
    u32 w[4];

    if (!image_rect_ok("MoveImage", rect)) {
        return;
    }
    w[0] = GP0_COPY_VRAM;
    w[1] = xy_word(rect->x, rect->y);
    w[2] = xy_word(x, y);
    w[3] = xy_word(rect->w, rect->h);
    gpu_soft_gp0(w, 4);
}

/* GP0(02h): the fill ignores the drawing area, the offset and the mask */
void ClearImage(RECT *rect, u8 r, u8 g, u8 b) {
    u32 w[3];

    if (!image_rect_ok("ClearImage", rect)) {
        return;
    }
    w[0] = (GP0_FILL << 24) | ((u32)b << 16) | ((u32)g << 8) | (u32)r;
    w[1] = xy_word(rect->x, rect->y);
    w[2] = xy_word(rect->w, rect->h);
    gpu_soft_gp0(w, 3);
}

s32 DrawSync(s32 mode) {
    (void)mode;
    return 0;   /* synchronous model: nothing is ever queued */
}

/* ---- environments --------------------------------------------------------------------------------------------- */

/* GP1 command `cmd` with the 24-bit argument `arg` */
static void gp1(u32 cmd, u32 arg) {
    gpu_soft_gp1((cmd << 24) | (arg & ~(0xFFu << 24)));
}

/* mode 1: GP1(01h) (cancel the drawing in progress and flush the command buffer, VRAM and the settings stay); any other
 * mode: GP1(00h), the full reset (display off, GP0(E1h..E6h) cleared, VRAM stays). CHOICE: the library's modes 0 and 3
 * both reset the drawing engine; the packets it sends are compared against PCSX-Redux in round 3. */
void ResetGraph(s32 mode) {
    gp1(mode == 1 ? 0x01u : 0x00u, 0);
}

/* GP1(03h): the display is on for a nonzero mask */
void SetDispMask(s32 mask) {
    gp1(0x03u, mask != 0 ? 0u : 1u);
}

/* The classic defaults. CHOICE (round 3 checks the values against the library): tpage 0x0A, dither on, drawing to the
 * display area allowed, no background clear, no texture window, drawing offset = the clip origin. */
void SetDefDrawEnv(void *env, s32 x, s32 y, s32 w, s32 h) {
    DRAWENV *e = (DRAWENV *)env;

    memset(e, 0, sizeof(*e));
    setRECT(&e->clip, x, y, w, h);
    e->ofs[0] = (s16)x;
    e->ofs[1] = (s16)y;
    e->tpage = 0x0A;
    e->dtd = 1;
    e->dfe = 1;
}

/* disp = the VRAM area shown, screen = the whole screen (256 x 240 is the classic default) */
void SetDefDispEnv(void *env, s32 x, s32 y, s32 w, s32 h) {
    DISPENV *e = (DISPENV *)env;

    memset(e, 0, sizeof(*e));
    setRECT(&e->disp, x, y, w, h);
    setRECT(&e->screen, 0, 0, 256, 240);
}

/* PutDrawEnv: builds the packet in the environment's own `dr_env` and runs it through the GPU at once, in this order:
 *   GP0(E1h) tpage bits 0-8 and 11, DTD (bit 9), DFE (bit 10)
 *   GP0(E2h) the texture window (no window, mask 0, when tw.w or tw.h is 0: CHOICE, so a stale window never survives)
 *   GP0(E3h) / GP0(E4h) the clip rectangle, bottom right inclusive
 *   GP0(E5h) the drawing offset ofs[0], ofs[1]
 *   GP0(02h) a fill of the clip rectangle in (r0, g0, b0), only when isbg (CHOICE: the library may draw a tile instead)
 * It does not change GP0(E6h). Since nothing is queued, a DrawOTag before or after sees the new state at once. */
void PutDrawEnv(void *env) {
    DRAWENV *e = (DRAWENV *)env;
    u32 *c;
    u32 n = 0;

    if (e == NULL) {
        ps1_fatal("PutDrawEnv: NULL environment");
    }
    c = e->dr_env.code;
    c[n++] = GP0_E1 | ((u32)e->tpage & 0x9FFu) | ((e->dtd ? 1u : 0u) << 9) | ((e->dfe ? 1u : 0u) << 10);
    c[n++] = (e->tw.w != 0 && e->tw.h != 0) ? tex_window_word(&e->tw) : GP0_E2;
    c[n++] = area_tl(&e->clip);
    c[n++] = area_br(&e->clip);
    c[n++] = GP0_E5 | (((u32)e->ofs[1] & 0x7FFu) << 11) | ((u32)e->ofs[0] & 0x7FFu);
    if (e->isbg) {
        c[n++] = (GP0_FILL << 24) | ((u32)e->b0 << 16) | ((u32)e->g0 << 8) | (u32)e->r0;
        c[n++] = xy_word(e->clip.x, e->clip.y);
        c[n++] = xy_word(e->clip.w, e->clip.h);
    }
    setlen(&e->dr_env, n);
    gpu_soft_gp0(c, n);
}

/* PutDispEnv: GP1(05h) the display start (disp.x, disp.y), GP1(06h) / GP1(07h) the ranges, GP1(08h) the mode. Choices (the
 * library's exact values are compared in round 3), all NTSC:
 *   horizontal: the resolution picks HDS (256, 320, 512, 640) or HDS2 (368) and the cycles per pixel (10, 8, 5, 4, 7);
 *     X1 is psx-spx's fullscreen NTSC value for that width (590, 600, 615, 620, 539), plus screen.x * cycles; X2 = X1 +
 *     the full range (2560, 368: 2688) * screen.w / 256 (screen.w 0 counts as 256)
 *   vertical: Y1 = 10h + screen.y (psx-spx: 88h - 240 / 2), Y2 = Y1 + screen.h (screen.h 0 counts as 240)
 *   mode: HDS/HDS2 as above, VDS (480 lines) when interlaced and disp.h > 256, colour depth from isrgb24, interlace from
 *     isinter, NTSC. */
void PutDispEnv(void *env) {
    const DISPENV *e = (const DISPENV *)env;
    u32 hds, cycles, x1_full, range, x1, x2, y1, y2, mode;
    u32 sw, sh;

    if (e == NULL) {
        ps1_fatal("PutDispEnv: NULL environment");
    }
    switch (e->disp.w) {
    case 256:
        hds = 0;
        cycles = 10;
        x1_full = 590;
        range = 2560;
        break;
    case 320:
        hds = 1;
        cycles = 8;
        x1_full = 600;
        range = 2560;
        break;
    case 368:
        hds = 1u << 6;   /* HDS2: the low two bits are ignored then */
        cycles = 7;
        x1_full = 539;
        range = 2688;
        break;
    case 512:
        hds = 2;
        cycles = 5;
        x1_full = 615;
        range = 2560;
        break;
    case 640:
        hds = 3;
        cycles = 4;
        x1_full = 620;
        range = 2560;
        break;
    default:
        ps1_fatal("PutDispEnv: display width %d is not 256, 320, 368, 512 or 640", (int)e->disp.w);
    }
    sw = e->screen.w != 0 ? (u32)e->screen.w : 256u;
    sh = e->screen.h != 0 ? (u32)e->screen.h : 240u;
    x1 = x1_full + (u32)e->screen.x * cycles;
    x2 = x1 + range * sw / 256u;
    y1 = 0x10u + (u32)e->screen.y;
    y2 = y1 + sh;
    mode = hds | ((e->isinter && e->disp.h > 256 ? 1u : 0u) << 2) | ((e->isrgb24 ? 1u : 0u) << 4)
           | ((e->isinter ? 1u : 0u) << 5);
    gp1(0x05u, (((u32)e->disp.y & 0x1FFu) << 10) | ((u32)e->disp.x & 0x3FFu));
    gp1(0x06u, (x1 & 0xFFFu) | ((x2 & 0xFFFu) << 12));
    gp1(0x07u, (y1 & 0x3FFu) | ((y2 & 0x3FFu) << 10));
    gp1(0x08u, mode);
}
