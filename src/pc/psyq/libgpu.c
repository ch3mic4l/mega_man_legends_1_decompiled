/* Psy-Q LIBGPU, natively (docs/pc-port/ordering-tables.md, "Ordering tables" and docs/pc-port/libgpu-hle.md, "libgpu HLE"). Only the functions the game's C calls
 * (plus the cheap neighbours); the link math and the primitive macros are include/psyq/libgpu.h's. The drawing and
 * transfer calls feed the software GPU's GP0 and GP1 ports (src/pc/gpu/gpu_soft.c) directly and synchronously: a call
 * has taken effect when it returns, so DrawSync has nothing to wait for and there is no pending state to order. (The original
 * is synchronous only while its DMA channel is idle: with a transfer running it queues DrawOTag and PutDrawEnv, returns at
 * once and runs them in order later; "Measured record: a busy DMA" in docs/pc-port.md. The GP0 stream is the same ordered
 * stream, which is why the model holds for what is drawn.) Sources:
 * psx-spx's command formats (the GP0/GP1 words), how the game's own code uses the calls (src/logo/main.c), and, for what
 * psx-spx cannot say (the structure layouts, the defaults, the exact words and their order, the clamps), what the
 * original library did in PCSX-Redux when called with chosen arguments (tools/pc/redux_libgpu.py, "libgpu HLE" and
 * "Layout facts" in docs/pc-port.md): its inputs and outputs only, the library's code is not consulted. Where a comment
 * says "measured" the rule was fitted to those observations; what was not measured says so. */
#include "psyq/libgpu.h"
#include "cpu_time.h"
#include "gpu_classic.h"
#include "gpu_select.h"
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
#define GP0_E6 0xE6000000u
#define GP0_TILE 0x60u

/* GP1 command `cmd` with the 24-bit argument `arg` */
static void gp1(u32 cmd, u32 arg) {
    gpu_select_gp1((cmd << 24) | (arg & ~(0xFFu << 24)));
}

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

/* forward: ot[i] links to ot[i + 1] (an empty packet), ot[n - 1] ends the chain; drawn from ot. Measured: the original
 * returns &ot[n - 1], and its last entry links to a 5-word terminator of its own in RAM (header with length 4 and the
 * end link, then four zero words: GP0 NOPs) where this one holds the end link itself; the GPU sees the four NOPs more. */
u32 *ClearOTag(u32 *ot, s32 n) {
    u32 off = ot_offset("ClearOTag", ot, n);
    s32 i;

    for (i = 0; i < n - 1; i++) {
        setaddr(&ot[i], off + 4 * (u32)(i + 1));
        setlen(&ot[i], 0);
    }
    termPrim(&ot[n - 1]);
    setlen(&ot[n - 1], 0);
    return &ot[n - 1];
}

/* reverse (the original starts the GPU-OTC DMA, channel 6, over the n words): ot[i] links to ot[i - 1], ot[0] ends the
 * chain; drawn from ot + n - 1. Measured: returns ot; the end link is the same 5-word terminator as ClearOTag's. */
u32 *ClearOTagR(u32 *ot, s32 n) {
    u32 off = ot_offset("ClearOTagR", ot, n);
    s32 i;

    pc_cpu_time_charge(PC_CPU_CLEAROTAGR_BASE_DECICYCLES + (u32)n * PC_CPU_CLEAROTAGR_ENTRY_DECICYCLES);   /* nothing while the model is off */
    termPrim(&ot[0]);
    setlen(&ot[0], 0);
    for (i = 1; i < n; i++) {
        setaddr(&ot[i], off + 4 * (u32)(i - 1));
        setlen(&ot[i], 0);
    }
    return ot;
}

/* measured: GP1(04h) selects the CPU-to-GPU DMA direction, then the chain is run (DMA channel 2, linked-list mode). The
 * original returns 0 when it ran at once and 1, 2, ... when it queued the list behind a running transfer (the game's C
 * ignores the value, and this one is never busy, so it stays void) */
void DrawOTag(u32 *ot) {
    pc_cpu_time_charge(PC_CPU_DRAWOTAG_DECICYCLES);
    gp1(0x04u, 2);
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

static void gp0_word(u32 word) {
    gpu_select_gp0(&word, 1);
}

/* the XY word of a point or a size: y in the upper halfword, x in the lower */
static u32 xy_word(s32 x, s32 y) {
    return ((u32)y << 16) | ((u32)x & 0xFFFFu);
}

/* DR_MOVE, measured: GP0(01h) (clear the texture cache), then GP0(80h), the source, the destination and the size, all
 * verbatim (no clamping); the tag's length is 5, or 0 when the rectangle is empty (w or h is 0; a negative one is not
 * empty here), so an empty move sends nothing. */
void SetDrawMove(DR_MOVE *p, RECT *rect, s32 x, s32 y) {
    setlen(p, rect->w != 0 && rect->h != 0 ? 5 : 0);
    p->code[0] = GP0_CLEAR_CACHE << 24;
    p->code[1] = GP0_COPY_VRAM;
    p->code[2] = xy_word(rect->x, rect->y);
    p->code[3] = xy_word(x, y);
    p->code[4] = xy_word(rect->w, rect->h);
}

static s32 clamp_s32(s32 v, s32 lo, s32 hi) {
    return v < lo ? lo : v > hi ? hi : v;
}

/* the GP0(E3h) / GP0(E4h) words of the area `r`, measured: top left, and bottom right inclusive (x + w - 1, y + h - 1),
 * each coordinate clamped to VRAM (x 0..1023, y 0..511; the sum is formed first, in 16 bits, so a negative one becomes 0
 * and one past 32767 wraps to a negative one, which becomes 0 too) */
static u32 area_tl(const RECT *r) {
    return GP0_E3 | ((u32)clamp_s32(r->y, 0, 511) << 10) | (u32)clamp_s32(r->x, 0, 1023);
}

static u32 area_br(const RECT *r) {
    return GP0_E4 | ((u32)clamp_s32((s16)(r->y + r->h - 1), 0, 511) << 10) | (u32)clamp_s32((s16)(r->x + r->w - 1), 0, 1023);
}

void SetDrawArea(DR_AREA *p, RECT *r) {
    setlen(p, 2);
    p->code[0] = area_tl(r);
    p->code[1] = area_br(r);
}

/* GP0(E2h) for the texture window `tw` (x, y, w, h in texels), measured: psx-spx's formula, mask = (~(size - 1) & FFh) /
 * 8 and offset = (position & FFh) / 8, per axis, for any size (a non-power of two and 0 included: no special case) */
static u32 tex_window_word(const RECT *tw) {
    u32 mask_x = ((u32)~(tw->w - 1) & 0xFFu) >> 3;
    u32 mask_y = ((u32)~(tw->h - 1) & 0xFFu) >> 3;
    u32 off_x = ((u32)tw->x & 0xFFu) >> 3;
    u32 off_y = ((u32)tw->y & 0xFFu) >> 3;

    return GP0_E2 | mask_x | (mask_y << 5) | (off_x << 10) | (off_y << 15);
}

/* DR_MODE, measured: GP0(E1h) with the page bits of `tpage` (0-8 and 11), DTD and DFE (each 0 or 1: a nonzero argument
 * is 1), then GP0(E2h) for `tw`, or, with `tw` NULL, a GP0(00h) NOP: the texture window is left as it is. */
void SetDrawMode(void *p, s32 dfe, s32 dtd, s32 tpage, RECT *tw) {
    DR_MODE *m = (DR_MODE *)p;

    setlen(m, 2);
    m->code[0] = GP0_E1 | ((u32)tpage & 0x9FFu) | ((dtd ? 1u : 0u) << 9) | ((dfe ? 1u : 0u) << 10);
    m->code[1] = tw != NULL ? tex_window_word(tw) : 0;
}

/* ---- VRAM transfers ------------------------------------------------------------------------------------------ */

/* a rectangle the transfer commands take: 0 < w <= 1024, 0 < h <= 512; an empty one is nothing to do (measured for
 * LoadImage: not a single word reaches the GPU for w or h <= 0; the others are our choice), a larger one is a bug here
 * (the hardware would wrap it) */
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

/* LoadImage, measured: GP1(04h) 0 (no DMA), GP0(01h), GP0(A0h), the position, the size, then the data words in memory
 * order: with n = ceil(w * h / 2) words, the first n mod 16 of them one by one through GP0 and the rest as n / 16 DMA
 * blocks of 16 words (GP1(04h) 2 before the blocks start; the stream the GPU sees is the same in memory order). Here the
 * data is read from `p` (a host pointer, any alignment, anywhere: ps1ram, a native buffer, the stack): exactly w * h
 * halfwords, the odd last word's upper half is zero (the original sends the next halfword of memory; the GPU drops it). */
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
    gp1(0x04u, 0);
    gp0_word(GP0_CLEAR_CACHE << 24);
    hdr[0] = GP0_LOAD_IMAGE;
    hdr[1] = xy_word(rect->x, rect->y);
    hdr[2] = xy_word(rect->w, rect->h);
    gpu_select_gp0(hdr, 3);
    left = (u32)rect->w * (u32)rect->h * 2u;
    if ((left + 3u) / 4u >= 16u) {
        gp1(0x04u, 2);
    }
    while (left > 0) {
        u32 buf[256];
        u32 n = left < sizeof(buf) ? left : (u32)sizeof(buf);

        memset(buf, 0, sizeof(buf));
        memcpy(buf, p + off, n);
        gpu_select_gp0(buf, (n + 3u) / 4u);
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
    gpu_select_gp0(hdr, 3);
    left = (u32)rect->w * (u32)rect->h * 2u;
    while (left > 0) {
        u32 word = gpu_select_gpuread();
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
    gpu_select_gp0(w, 4);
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
    gpu_select_gp0(w, 3);
}

/* measured: idle, DrawSync returns 0 for mode 0 and for mode 1; with a transfer running (the DMA controller's busy bit read
 * by the CPU), mode 1 returns 1 (3 with three entries queued behind it) and mode 0 blocks until the transfer and the queue
 * are done and returns 0. A call here has finished when it returns, so the answer is always the idle one */
s32 DrawSync(s32 mode) {
    if (mode == 0 || mode == 1) {
        pc_cpu_time_charge(mode == 0 ? PC_CPU_DRAWSYNC0_DECICYCLES : PC_CPU_DRAWSYNC1_DECICYCLES);
    }
    return 0;
}

/* ---- environments --------------------------------------------------------------------------------------------- */

/* Measured, by the byte: ResetGraph(mode) with mode 0 or 8 (the other bits do not matter to the library's part, which is
 * all that is modelled; the BIOS's own writes some modes also make are not): GP1(00h) the full reset, then the GPU's
 * version is asked for (GP1(10h) 7) and, when it is 2 (this GPU says so), GP0(E1h) with the two rectangle-flip bits set;
 * mode 5: GP1(00h) alone; every other mode (1, 2, 3, 4, 6, 7, negative ones): GP1(02h) (acknowledge the interrupt) and
 * GP1(01h) (reset the command buffer); VRAM and the settings stay. The condition for versions other than 2 is
 * unmeasured. */
void ResetGraph(s32 mode) {
    if (mode == 1) {
        pc_cpu_time_charge(PC_CPU_RESETGRAPH1_DECICYCLES);
    }
    if ((mode & 7) == 0) {
        gp1(0x00u, 0);
        gp1(0x10u, 7);
        if (gpu_select_gpuread() == 2) {
            gp0_word(GP0_E1 | 0x3000u);
        }
    } else if ((mode & 7) == 5) {
        gp1(0x00u, 0);
    } else {
        gp1(0x02u, 0);
        gp1(0x01u, 0);
    }
}

/* GP1(03h): the display is on for a nonzero mask (measured: any nonzero value) */
void SetDispMask(s32 mask) {
    gp1(0x03u, mask != 0 ? 0u : 1u);
}

/* Measured, the memory image after the call: only the first 0x1C bytes are written (`dr_env` is not touched): clip =
 * (x, y, w, h), ofs = (x, y), tw all 0, tpage 0x0A, dtd 1, dfe 1 when h <= 256 (compared as a 32-bit int) else 0, isbg
 * and the colour 0. Returns env. */
void *SetDefDrawEnv(void *env, s32 x, s32 y, s32 w, s32 h) {
    DRAWENV *e = (DRAWENV *)env;

    setRECT(&e->clip, x, y, w, h);
    e->ofs[0] = (s16)x;
    e->ofs[1] = (s16)y;
    setRECT(&e->tw, 0, 0, 0, 0);
    e->tpage = 0x0A;
    e->dtd = 1;
    e->dfe = h <= 256 ? 1 : 0;
    e->isbg = 0;
    e->r0 = 0;
    e->g0 = 0;
    e->b0 = 0;
    return env;
}

/* Measured: the whole 0x14 bytes are written: disp = (x, y, w, h), everything else 0 (screen, isinter, isrgb24, the two
 * padding bytes). Returns env. */
void *SetDefDispEnv(void *env, s32 x, s32 y, s32 w, s32 h) {
    DISPENV *e = (DISPENV *)env;

    setRECT(&e->disp, x, y, w, h);
    setRECT(&e->screen, 0, 0, 0, 0);
    e->isinter = 0;
    e->isrgb24 = 0;
    e->pad0 = 0;
    e->pad1 = 0;
    return env;
}

/* PutDrawEnv, measured: builds the packet in the environment's own `dr_env` (the tag's length is its word count, its link
 * ends the chain), selects the DMA direction (GP1(04h) 2) and sends it at once, in this order:
 *   GP0(E3h) / GP0(E4h) the clip rectangle, bottom right inclusive, clamped to VRAM (area_tl, area_br)
 *   GP0(E5h) the drawing offset, 11 bits per axis
 *   GP0(E1h) tpage bits 0-8 and 11, DTD (bit 9), DFE (bit 10)
 *   GP0(E2h) the texture window, psx-spx's formula for any tw (all zero for an empty one)
 *   GP0(E6h) 0, always
 *   with isbg, three more words: a fill (02h: colour, the clip's x and y, the size) when clip.x and the size's width, w
 *     clamped to 0..1023, are multiples of 64 (the kind does not depend on the offset), else a tile (60h, which the
 *     drawing offset moves: its position is the clip's x and y minus ofs, in 16 bits, so it lands on the clip; the fill
 *     ignores the offset and takes the clip's x and y as they are); the size is (w clamped to 0..1023, h clamped to
 *     0..511).
 * Returns env. Since nothing is queued, a DrawOTag before or after sees the new state at once. (Measured: with the DMA
 * idle the original starts its transfer inside the call; with a transfer still running it neither waits nor restarts the
 * channel: it copies the packet into a queue of its own, returns env, and sends the copy after the running transfer has
 * ended. Here the packet is sent at the call, in the same order relative to the other GP0 words.) */
void *PutDrawEnv(void *env) {
    DRAWENV *e = (DRAWENV *)env;
    u32 *c;
    u32 n = 0;

    pc_cpu_time_charge(PC_CPU_PUTDRAWENV_DECICYCLES);
    if (e == NULL) {
        ps1_fatal("PutDrawEnv: NULL environment");
    }
    c = e->dr_env.code;
    c[n++] = area_tl(&e->clip);
    c[n++] = area_br(&e->clip);
    c[n++] = GP0_E5 | (((u32)e->ofs[1] & 0x7FFu) << 11) | ((u32)e->ofs[0] & 0x7FFu);
    c[n++] = GP0_E1 | ((u32)e->tpage & 0x9FFu) | ((e->dtd ? 1u : 0u) << 9) | ((e->dfe ? 1u : 0u) << 10);
    c[n++] = tex_window_word(&e->tw);
    c[n++] = GP0_E6;
    if (e->isbg) {
        s32 w = clamp_s32(e->clip.w, 0, 1023);
        s32 h = clamp_s32(e->clip.h, 0, 511);
        u32 cmd = ((e->clip.x & 0x3F) == 0 && (w & 0x3F) == 0) ? GP0_FILL : GP0_TILE;

        c[n++] = (cmd << 24) | ((u32)e->b0 << 16) | ((u32)e->g0 << 8) | (u32)e->r0;
        if (cmd == GP0_FILL) {
            c[n++] = xy_word(e->clip.x, e->clip.y);
        } else {
            c[n++] = xy_word(e->clip.x - e->ofs[0], e->clip.y - e->ofs[1]);
        }
        c[n++] = xy_word(w, h);
    }
    setlen(&e->dr_env, n);
    termPrim(&e->dr_env);
    gp1(0x04u, 2);
    gpu_select_gp0(c, n);
    return env;
}

/* PutDispEnv, measured (NTSC, whatever the width; a width is not an error): GP1(05h) the display start (disp.x, disp.y,
 * 10 bits each), GP1(06h) / GP1(07h) the ranges, GP1(08h) the mode. The original sends the last three only when what
 * they depend on changed since its previous call (GP1(06h) with (07h) when either value changed, (08h) when anything
 * in the disp rectangle or in bytes 0x10..0x13 did); this sends all four every time, which a GPU that nothing else
 * touches cannot tell.
 *   X1 = 608 + 10 * screen.x, clamped to 500..3290; X2 = 608 + 10 * screen.x + 10 * w, w = screen.w or 256 when 0, at
 *     least X1 + 80, at most 3290 (the sum before the X1 clamp)
 *   Y1 = 16 + screen.y, clamped to 16..256; Y2 = 16 + screen.y + h, h = screen.h or 240 when 0, at least Y1 + 2, at
 *     most 258
 *   mode: horizontal resolution by disp.w: below 281 256 (0), below 353 320 (1), below 401 368 (HDS2, bit 6), below 561
 *     512 (2), else 640 (3); bit 2 (480 lines) when disp.h > 256; bit 4 for a nonzero isrgb24; bit 5 for isinter or
 *     disp.h > 256; NTSC. Returns env. */
void *PutDispEnv(void *env) {
    const DISPENV *e = (const DISPENV *)env;
    s32 w, h, x1, x2, y1, y2;
    u32 mode;

    pc_cpu_time_charge(PC_CPU_PUTDISPENV_DECICYCLES);
    if (e == NULL) {
        ps1_fatal("PutDispEnv: NULL environment");
    }
    w = e->screen.w != 0 ? e->screen.w : 256;
    h = e->screen.h != 0 ? e->screen.h : 240;
    x1 = 608 + 10 * e->screen.x;
    x2 = x1 + 10 * w;
    x1 = clamp_s32(x1, 500, 3290);
    x2 = x2 < x1 + 80 ? x1 + 80 : x2;
    x2 = x2 > 3290 ? 3290 : x2;
    y1 = 16 + e->screen.y;
    y2 = y1 + h;
    y1 = clamp_s32(y1, 16, 256);
    y2 = y2 < y1 + 2 ? y1 + 2 : y2;
    y2 = y2 > 258 ? 258 : y2;
    mode = e->disp.w < 281 ? 0u : e->disp.w < 353 ? 1u : e->disp.w < 401 ? 0x40u : e->disp.w < 561 ? 2u : 3u;
    mode |= (e->disp.h > 256 ? 1u : 0u) << 2;
    mode |= (e->isrgb24 ? 1u : 0u) << 4;
    mode |= ((e->isinter || e->disp.h > 256) ? 1u : 0u) << 5;
    gp1(0x05u, (((u32)e->disp.y & 0x3FFu) << 10) | ((u32)e->disp.x & 0x3FFu));
    gp1(0x06u, ((u32)x1 & 0xFFFu) | (((u32)x2 & 0xFFFu) << 12));
    gp1(0x07u, ((u32)y1 & 0x3FFu) | (((u32)y2 & 0x3FFu) << 10));
    gp1(0x08u, mode);
    return env;
}
