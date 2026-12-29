/* The software GPU (docs/pc-port/software-gpu.md, "Software GPU"). Written from psx-spx only: the GPU pages (rendering attributes,
 * polygon/line/rectangle commands, memory transfer commands, other commands, display control, status register,
 * versions, miscellaneous). psx-spx does not give the rasterizer's arithmetic; those choices are marked CHOICE below
 * and listed in the docs. The GPU modelled is the late retail one (a "v2": GP1(10h) index 7 reads 2) with the 1 MB
 * VRAM every retail console has.
 *
 * Round 1: the decoder for every GP0 command, the GP1 state, untextured drawing, fills, transfers.
 * Round 2 (the textured path, below): textured polygons and rectangles with 4-bit, 8-bit and 15-bit texels, the
 * texture page of a polygon's own attribute word, the texture window, modulation and raw texels. The game-facing
 * libgpu calls (LoadImage, PutDrawEnv, ...) are src/pc/psyq/libgpu.c, which feeds this file's GP0 and GP1 ports.
 *
 * No undefined behaviour: bit work is unsigned, a signed field is extended with an xor and a subtract, a negative
 * value is never shifted. */
#include "gpu_soft.h"
#include "gpu_classic.h"

#include <stdint.h>
#include <string.h>

#define VRAM_W GPU_SOFT_VRAM_W
#define VRAM_H GPU_SOFT_VRAM_H
#define VRAM_WORDS (VRAM_W * VRAM_H)

/* the attributes the triangle rasterizer interpolates: r, g, b, then u, v */
#define NATTR 5
#define NATTR_RGB 3

typedef struct {
    s32 x, y;
    s32 a[NATTR];
} Vtx;

/* how a primitive's pixels are produced */
typedef struct {
    int gouraud;    /* interpolate the vertex colours (else vertex 0's colour everywhere) */
    int semi;       /* semi-transparent (ABE) */
    int dither;     /* 24 -> 15 bit with the dither matrix */
    int nattr;      /* attributes to interpolate: NATTR_RGB, NATTR for a textured primitive (u and v always interpolate) */
    int textured;   /* the pixel is a texel (below) */
    int raw;        /* textured: the texel as it is, no modulation by the colour (TGE) */
    u32 depth;      /* textured: 0 = 4-bit (CLUT), 1 = 8-bit (CLUT), 2 = 15-bit direct */
    u32 page_x, page_y;     /* textured: the texture page's top-left in VRAM (halfwords, lines) */
    u32 clut_x, clut_y;     /* textured: the CLUT's first entry in VRAM */
    u32 win_mask_x, win_mask_y, win_off_x, win_off_y;   /* textured: GP0(E2h) in texels (the fields times 8) */
} Shade;

/* the bits of a polygon's texture-page attribute that act on GP0(E1h): 0-8 and 11 (psx-spx, "TPage Attribute") */
#define TPAGE_ATTR_MASK 0x9FFu

typedef struct {
    u32 draw_mode;          /* GP0(E1h) bits 0..13: texture page, ABR, TPF, DTD, DFE, TBY2, X/Y flip */
    u32 tex_window;         /* GP0(E2h), 20 bits */
    u32 area_tl, area_br;   /* raw 20-bit GP0(E3h/E4h) values, as GP1(10h) returns them */
    u32 offset_raw;         /* raw 22-bit GP0(E5h) value */
    s32 area_x1, area_y1, area_x2, area_y2;
    s32 off_x, off_y;
    u32 mask_set;           /* GP0(E6h) bit 0 */
    u32 mask_check;         /* GP0(E6h) bit 1 */
    GpuSoftDisplay disp;
    u32 gpuread;            /* the latch GP1(10h) fills */
    int wr_active;          /* GP0(A0h) waiting for data */
    u32 wr_x, wr_y, wr_w, wr_h, wr_idx;
    int rd_active;          /* GP0(C0h) data pending on GPUREAD */
    u32 rd_x, rd_y, rd_w, rd_h, rd_idx;
    GpuSoftStats stats;
    u8 old[2];              /* gpu_soft_frames_old: the frame buffer above y 256, the one below */
} Gpu;

static u16 vram[VRAM_WORDS];
static GpuWriteWatch watch_write;

void gpu_soft_watch(GpuWriteWatch watch) {
    watch_write = watch;
    if (watch) watch(vram, GPU_WATCH_START, 0, 0, 1024, 512);
}
static Gpu g;
/* gpu_soft_set_drawing(0): every command is decoded and changes `g` exactly as ever, and no pixel of `vram` is written. Not part of
 * `g`: a reset and a state copy leave it alone. */
static int draw_off;

/* the recorder (gpu_soft.h, "the tap") */
static GpuSoftTap tap_fn;
static void *tap_user;
/* the observer (gpu_soft.h): a second listener that the tap's owners never replace */
static GpuSoftTap obs_fn;
static void *obs_user;

/* the paint history (gpu_soft.h) */
static uint64_t *history;
static u16 history_id;

/* ---- helpers ------------------------------------------------------------------------------------------------ */

/* an 11-bit two's-complement field as a signed value (no shift of a negative: xor and subtract) */
static s32 sext11(u32 v) {
    return (s32)((v & 0x7FFu) ^ 0x400u) - 0x400;
}

static s32 iabs(s32 v) {
    return v < 0 ? -v : v;
}

static s32 imin(s32 a, s32 b) {
    return a < b ? a : b;
}

static s32 imax(s32 a, s32 b) {
    return a > b ? a : b;
}

/* floor(n / d) for d > 0 */
static int64_t floor_div(int64_t n, int64_t d) {
    int64_t q = n / d;

    if (n % d != 0 && n < 0) {
        q--;
    }
    return q;
}

/* ---- the pixel pipeline ------------------------------------------------------------------------------------- */

/* psx-spx, "24bit RGB to 15bit RGB Dithering": the offset added to the 8-bit value, by position in the 4x4 block of
 * VRAM (absolute VRAM coordinates), then saturated to 0..255 and divided by 8 */
static const s8 dither_matrix[4][4] = {{-4, 0, -3, 1}, {2, -2, 3, -1}, {-3, 1, -4, 0}, {3, -1, 2, -2}};

/* an 8-bit channel to 5 bits at VRAM (x, y), x and y >= 0 */
static u32 to5(s32 c8, int dither, s32 x, s32 y) {
    if (dither) {
        c8 += dither_matrix[(u32)y & 3u][(u32)x & 3u];
    }
    c8 = imax(0, imin(255, c8));
    return (u32)c8 >> 3;
}

/* psx-spx, "Semi-transparency": B = the pixel in VRAM (back), F = the new pixel (front), per 5-bit channel; B+F and
 * B+F/4 clamp at 31, B-F at 0.
 * CHOICE: B/2+F/2 is (B+F)>>1 (one rounding, not two); F/4 is F>>2. */
static u16 blend(u16 back, u16 front, u32 abr) {
    u32 out = 0;
    u32 s;

    for (s = 0; s < 15; s += 5) {
        u32 b = ((u32)back >> s) & 31u;
        u32 f = ((u32)front >> s) & 31u;
        u32 r;

        switch (abr & 3u) {
        case 0:
            r = (b + f) >> 1;
            break;
        case 1:
            r = b + f;
            break;
        case 2:
            r = b > f ? b - f : 0;
            break;
        default:
            r = b + (f >> 2);
            break;
        }
        out |= (r > 31u ? 31u : r) << s;
    }
    return (u16)out;
}

/* The last stage of every drawn pixel, textured or not: `px` is the 15-bit colour with the
 * source's bit 15 (a texel's semi-transparency flag; 0 for an untextured pixel); `semi` says whether this pixel is
 * blended (an untextured primitive: its ABE bit; a textured one: ABE and the texel's bit 15). Clips to the draw area
 * (psx-spx: the rendering commands clip, CHOICE: the area's right and bottom coordinates are inclusive) and to VRAM,
 * honours "check mask before draw", blends against the old pixel, and stores bit 15 = "set mask" or the source's.
 * CHOICE: E1h bit 10 (draw to display area, DFE) is stored and reported in GPUSTAT bit 10 but not consulted here:
 * no display-area write protection, a pixel inside the displayed region is written whatever DFE says. psx-spx's DFE
 * definition describes a prohibition but its draw-to-display page questions the hardware behaviour; pending the
 * round-3 comparison with PCSX-Redux (implementing a protection is not wanted). */
static u16 *pixel_target(s32 x, s32 y) {
    u16 *dst;

    if (x < g.area_x1 || x > g.area_x2 || y < g.area_y1 || y > g.area_y2 || x < 0 || x >= VRAM_W || y < 0
        || y >= VRAM_H) {
        return NULL;
    }
    if (watch_write && x >= 960 && y >= 256) {
        watch_write(vram, GPU_WRITE, x, y, 1, 1);
    }
    dst = &vram[(u32)y * VRAM_W + (u32)x];
    if (g.mask_check && (*dst & 0x8000u) != 0) {
        return NULL;
    }
    if (history != NULL) {
        uint64_t *h = &history[dst - vram];

        *h = (*h << 16) | history_id;
    }
    return dst;     /* both callers write it */
}

static void write_pixel(s32 x, s32 y, u16 px, int semi) {
    u16 *dst = pixel_target(x, y);
    u16 v;

    if (dst == NULL) {
        return;
    }
    v = (u16)(px & 0x7FFFu);
    if (semi) {
        v = blend(*dst, v, (g.draw_mode >> 5) & 3u);
    }
    if (g.mask_set || (px & 0x8000u) != 0) {
        v |= 0x8000u;
    }
    *dst = v;
}

/* ---- textures ----------------------------------------------------------------------------------------------- */

static u16 vram_at(u32 x, u32 y) {
    return vram[(y & (VRAM_H - 1u)) * VRAM_W + (x & (VRAM_W - 1u))];
}

/* The texture state of a textured primitive, from GP0(E1h) (already updated by a polygon's own page attribute), the
 * primitive's CLUT attribute and GP0(E2h). psx-spx, "GP0(E1h)": TBX = bits 0-3 (x 64 halfwords), TBY = bit 4 (x 256
 * lines), TPF = bits 7-8 (0 = 4-bit, 1 = 8-bit, 2 = 15-bit, 3 = reserved, the same as 2); "Clut Attribute": CLX = bits
 * 0-5 (x 16), CLY = bits 6-14 (the 1 MB VRAM's 9 bits); "GP0(E2h)": mask X/Y in bits 0-4/5-9, offset X/Y in 10-14/15-19,
 * all in steps of 8 texels.
 * CHOICE: E1h bit 11 (TBY2, the page's 512-line half) is ignored: the VRAM is 1 MB and GP1(09h) is not modelled
 * (psx-spx: bit 11 reaches nothing on a 1 MB console; the page Y wraps in 512 lines regardless).
 * Texture cache: not modelled. psx-spx describes a 2 KB cache and a CLUT cache; a texture or CLUT changed in VRAM
 * between two primitives (without GP0(01h)) is read afresh here, where the hardware may still hold stale entries. */
static void tex_setup(Shade *sh, u32 clut, int raw) {
    u32 m = g.draw_mode;
    u32 tw = g.tex_window;

    sh->textured = 1;
    sh->raw = raw;
    sh->nattr = NATTR;
    sh->depth = (m >> 7) & 3u;
    if (sh->depth == 3) {
        sh->depth = 2;
    }
    sh->page_x = (m & 0xFu) * 64u;
    sh->page_y = ((m >> 4) & 1u) * 256u;
    sh->clut_x = (clut & 0x3Fu) * 16u;
    sh->clut_y = (clut >> 6) & 0x1FFu;
    sh->win_mask_x = (tw & 0x1Fu) * 8u;
    sh->win_mask_y = ((tw >> 5) & 0x1Fu) * 8u;
    sh->win_off_x = ((tw >> 10) & 0x1Fu) * 8u;
    sh->win_off_y = ((tw >> 15) & 0x1Fu) * 8u;
}

/* The 16-bit texel at texture coordinates (u, v), 0..255: the window first (psx-spx: Texcoord = (Texcoord AND (NOT
 * (Mask * 8))) OR ((Offset AND Mask) * 8), per axis), then the page (a 4-bit texture packs four texels to a halfword,
 * the first in the low nibble; an 8-bit one two, the first in the low byte; psx-spx, "Texture Bitmaps") and, in the CLUT
 * modes, the CLUT entry (a 16 or 256 halfword row of VRAM). Reads wrap at the VRAM edges. */
static u16 fetch_texel(const Shade *sh, u32 u, u32 v) {
    u16 hw;
    u32 idx;

    u = ((u & ~sh->win_mask_x) | (sh->win_off_x & sh->win_mask_x)) & 0xFFu;
    v = ((v & ~sh->win_mask_y) | (sh->win_off_y & sh->win_mask_y)) & 0xFFu;
    switch (sh->depth) {
    case 0:
        hw = vram_at(sh->page_x + u / 4u, sh->page_y + v);
        idx = ((u32)hw >> ((u & 3u) * 4u)) & 0xFu;
        return vram_at(sh->clut_x + idx, sh->clut_y);
    case 1:
        hw = vram_at(sh->page_x + u / 2u, sh->page_y + v);
        idx = ((u32)hw >> ((u & 1u) * 8u)) & 0xFFu;
        return vram_at(sh->clut_x + idx, sh->clut_y);
    default:
        return vram_at(sh->page_x + u, sh->page_y + v);
    }
}

/* psx-spx, "Modulation": channel = texel * colour / 128 on 8-bit values; a colour of 80h leaves the texel as it is,
 * more brightens it and the result saturates (the 5-bit value is at most 1Fh).
 * CHOICE: a 5-bit texel channel c is the 8-bit value c << 3, the product is shifted right by 7 (floor), saturated at
 * 255, then goes through the usual dither and the shift right by 3 (so an undithered 80h colour returns c exactly). */
static u32 modulate(u32 texel, const s32 *rgb, int dither, s32 x, s32 y) {
    u32 out = 0;
    u32 c;

    for (c = 0; c < 3; c++) {
        s32 t8 = (s32)(((texel >> (5 * c)) & 31u) << 3);
        s32 m = (t8 * rgb[c]) >> 7;

        out |= to5(imin(m, 255), dither, x, y) << (5 * c);
    }
    return out;
}

/* R15 (copied from PCSX-Redux, measured: probe scenes tex-semi-bright and tex-semi-bright-dither; psx-spx saturates
 * "the 5bit values written to the framebuffer" and gives the blend formulas, and does not say whether a modulated texel
 * brighter than 1Fh is saturated before it is blended): a semi-transparent modulated texel enters the blend
 * unsaturated, and only the blend's result is saturated. Without dither, F = texel * colour / 128 on 5 bits (floor) and
 * B+F/4 quarters the texel before the modulation; with dither, the blend works on 8-bit values (B * 8 and the texel * 8
 * modulated), then the dither offset, the saturation to 0..255 and the shift right by 3 (to5). A `lone` pixel (the last
 * pixel of a polygon span of odd length, drawn without dither) keeps fraction bits: channel c is blended at 5 * c bits
 * (R at 0, G at 5, B at 10), then shifted down and saturated; it differs from the 5-bit result only for B-F and B+F/4. */
static u16 blend_modulated(u16 back, u32 texel, const s32 *rgb, int dither, int lone, s32 x, s32 y) {
    u32 abr = (g.draw_mode >> 5) & 3u;
    u32 out = 0;
    u32 c;

    for (c = 0; c < 3; c++) {
        u32 b = ((u32)back >> (5 * c)) & 31u, t = (texel >> (5 * c)) & 31u;
        u32 sh = dither ? 3u : (lone ? 5u * c : 0u);   /* fraction bits: 8-bit values when dithered */
        s32 bb = (s32)(b << sh), tt = (s32)(t << sh);   /* at most 31 << 10: the signed blend below cannot overflow */
        s32 f = (tt * rgb[c]) >> 7;
        s32 r = abr == 0 ? (bb + f) >> 1 : abr == 1 ? bb + f : abr == 2 ? bb - f
                : bb + (dither ? f >> 2 : ((tt >> 2) * rgb[c]) >> 7);

        out |= (dither ? to5(r, 1, x, y) : (u32)imin(31, imax(0, r) >> sh)) << (5 * c);
    }
    return (u16)out;
}

/* an interpolated (or flat) colour to a pixel. A textured primitive fetches its texel from the interpolated u and v
 * (a[3], a[4]; round-half-up like the colours, at the pixel's integer position: CHOICE, psx-spx gives no sub-texel
 * rule). psx-spx, "Texture Bitmaps": texel 0000h is fully transparent (nothing is written), bit 15 of any other texel
 * marks it semi-transparent for a semi-transparent command (it is written as it is when the command is opaque, or
 * the texel's bit is clear), and, with "set mask while drawing" off, becomes the stored pixel's bit 15 (psx-spx,
 * "GP0(E6h)"). Raw texels are not modulated and not dithered; modulated ones are dithered when the draw mode says so. */
static void shade_pixel(s32 x, s32 y, const s32 *attr, const Shade *sh, int lone) {
    u32 px;

    if (sh->textured) {
        u16 t = fetch_texel(sh, (u32)attr[3], (u32)attr[4]);

        if (t == 0) {
            return;
        }
        if (!sh->raw && sh->semi && (t & 0x8000u) != 0) {
            u16 *dst = pixel_target(x, y);

            if (dst != NULL) {
                *dst = (u16)(blend_modulated(*dst, t, attr, sh->dither, lone, x, y) | 0x8000u);
            }
            return;
        }
        px = sh->raw ? (u32)(t & 0x7FFFu) : modulate(t, attr, sh->dither, x, y);
        write_pixel(x, y, (u16)(px | (t & 0x8000u)), sh->semi && (t & 0x8000u) != 0);
        return;
    }
    px = to5(attr[0], sh->dither, x, y) | (to5(attr[1], sh->dither, x, y) << 5)
         | (to5(attr[2], sh->dither, x, y) << 10);
    write_pixel(x, y, (u16)px, sh->semi);
}

static int unseen;

void gpu_soft_set_unseen(int on) {
    unseen = on;
}

int gpu_soft_unseen_at(s32 area_x2) {
    return unseen && area_x2 < 320;
}

void gpu_soft_frames_old(void) {
    g.old[0] = g.old[1] = 1;
}

int gpu_soft_picture_old(void) {
    return g.disp.start_x < 320 && g.old[(g.disp.start_y >> 8) & 1u];
}

/* The fill at `w`: a frame buffer it covers whole is not old any more. The game clears so before it draws each picture; while it loads it does not,
 * and draws over the picture before. */
static void frame_cleared(const u32 *w) {
    u32 x = w[1] & 0x3F0u, y0 = (w[1] >> 16) & 0x1FFu, y1 = y0 + ((w[2] >> 16) & 0x1FFu), i;
    u32 width = ((w[2] & 0x3FFu) + 0xFu) & ~0xFu;

    for (i = 0; i < 2; i++) {
        if (x == 0 && width >= 320 && y0 <= i * 256u && y1 >= i * 256u + 240u) {
            g.old[i] = 0;
        }
    }
}

static int draws_unseen(void) {
    return gpu_soft_unseen_at(g.area_x2);
}

/* the box [*x0, *x1] x [*y0, *y1] cut to the draw area and VRAM; 0 when empty, or when nothing is to be drawn there now */
static int clip_box(s32 *x0, s32 *y0, s32 *x1, s32 *y1) {
    *x0 = imax(*x0, imax(g.area_x1, 0));
    *y0 = imax(*y0, imax(g.area_y1, 0));
    *x1 = imin(*x1, imin(g.area_x2, VRAM_W - 1));
    *y1 = imin(*y1, imin(g.area_y2, VRAM_H - 1));
    return *x0 <= *x1 && *y0 <= *y1 && !draws_unseen();
}

/* ---- vertices ----------------------------------------------------------------------------------------------- */

/* psx-spx, "Vertex": 11-bit signed X (bits 0-10) and Y (bits 16-26); the other bits are ignored */
static void parse_xy(u32 w, Vtx *v) {
    v->x = sext11(w);
    v->y = sext11(w >> 16);
}

static void parse_rgb(u32 w, Vtx *v) {
    v->a[0] = (s32)(w & 0xFFu);
    v->a[1] = (s32)((w >> 8) & 0xFFu);
    v->a[2] = (s32)((w >> 16) & 0xFFu);
}

/* psx-spx, "Size Restriction": two vertices of an edge further apart than 1023 horizontally or 511 vertically make
 * the primitive undrawn. Taken on the raw 11-bit values, before the drawing offset (and so before R14's wrap). */
static int edge_too_big(const Vtx *a, const Vtx *b) {
    return iabs(a->x - b->x) > 1023 || iabs(a->y - b->y) > 511;
}

static int tri_too_big(const Vtx *a, const Vtx *b, const Vtx *c) {
    return edge_too_big(a, b) || edge_too_big(b, c) || edge_too_big(c, a);
}

/* The drawing offset is added to a polygon or line vertex.
 * R14 (copied from PCSX-Redux, measured: psx-spx gives the offset 11 signed bits and says nothing about a sum beyond
 * them): the sum is wrapped to a signed 11-bit value, so vertex -1000 + offset -100 lands at x = 948.
 * Without the wrap (gpu_soft_set_offset_wrap, "Fix flicker") the sum stays as it is, -2048..2046. */
static int offset_wrap = 1;

void gpu_soft_set_offset_wrap(int on) {
    offset_wrap = on;
}

int gpu_soft_offset_wrap(void) {
    return offset_wrap;
}

static void add_offset(Vtx *v) {
    v->x += g.off_x;
    v->y += g.off_y;
    if (offset_wrap) {
        v->x = sext11((u32)v->x);
        v->y = sext11((u32)v->y);
    }
}

/* ---- triangles ---------------------------------------------------------------------------------------------- */

/* For the comparison tools only (gpu_select.c's judge, gpuvk/vkcmp.c's far_pixels): while (du, dv) is not (0, 0), every pixel of
 * a textured polygon takes the texel du columns and dv rows from the one R9 gives it, each coordinate kept inside 0..255 (a texel
 * past the end of the range is no neighbour: no wrap to the other side). Nothing else changes: coverage, colours, R10's pairs.
 * The game never sets it. A quad's second triangle (1,2,3) may be given a move of its own (gpu_soft_set_texel_move_second): where
 * the two triangles of a quad lie over each other (a folded quad: R16) a pixel holds a texel of each, and each renderer may have
 * taken either one a texel apart. */
static s32 texel_moves[2][2];               /* [0]: a triangle, a quad's first triangle; [1]: a quad's second triangle */
static const s32 *texel_move = texel_moves[0];

void gpu_soft_set_texel_move(s32 du, s32 dv) {
    texel_moves[0][0] = texel_moves[1][0] = du;
    texel_moves[0][1] = texel_moves[1][1] = dv;
}

void gpu_soft_set_texel_move_second(s32 du, s32 dv) {
    texel_moves[1][0] = du;
    texel_moves[1][1] = dv;
}

/* One triangle. CHOICE (psx-spx says only "up to excluding the lower-right coordinates", the vertex order does not
 * matter): a pixel (x, y) is sampled at its integer position, the vertices are integer positions; it is drawn when
 * it is inside, or on an edge that is a top edge (horizontal, interior below) or a left edge (interior to its
 * right), never on a bottom or right edge. The two triangles of a quad therefore never draw a pixel of the shared
 * diagonal twice and never leave one out. Edge functions in 64 bits.
 * Interpolation (R9, measured on PCSX-Redux as a black box: psx-spx gives no rasterizer arithmetic, only "linear
 * interpolations"): an attribute is linear in screen space (no perspective correction: psx-spx, "Perspective (in-)correct
 * Rendering"), in 16.16 fixed point. With the vertices sorted by y (t, m, b; h = b.y - t.y):
 *   temp = trunc((m.y - t.y) * 65536 / h), longest = temp * (b.x - t.x) + (t.x - m.x) * 65536 (the row through m),
 *   a longest of magnitude below 1000h is taken as +-1000h (its sign kept),
 *   dx = trunc((temp * (b.a - t.a) + (t.a - m.a) * 65536) * 65536 / longest) (0 when longest is 0: CHOICE, unmeasured).
 * Each row y starts on the left edge: the segment (p, q) of the left chain (t, m, b when m lies left of t-b, else t, b)
 * with p.y <= y < q.y, n = y - p.y, hs = q.y - p.y:
 *   xl = p.x * 65536 + trunc(n * (q.x - p.x) * 65536 / hs),
 *   al = p.a * 65536 + n * trunc((q.a - p.a) * 65536 / hs) for u and v (a stepped edge),
 *   al = p.a * 65536 + trunc(n * (q.a - p.a) * 65536 / hs) for the colours,
 *   value(x) = floor((al + floor(dx * (x * 65536 - xl) / 65536) + 32768) / 65536).
 * Fitted to Redux's output only (task r9rule1, docs/pc-redux.md R9): UV-ID textures give every pixel's (u, v), Gouraud
 * scenes with dither off every pixel's 5-bit colours; each form above explains all probe rows and the other one does not.
 * The gradient from the plane equation (trunc(delta * 65536 / area)) that this replaces missed ties.
 * A flat colour is exact. u and v ride in a[3], a[4] whatever the shading mode: only the colours are flat in a flat
 * polygon.
 * R10 (copied from PCSX-Redux): with dither off, a textured Gouraud polygon takes its colour once per pair of pixels,
 * `x_colour = x_first + ((x - x_first) & ~1)`, x_first the first pixel of the span on that row; with dither on, per pixel.
 * A span clipped by the draw area (or VRAM) starts at its first pixel inside the clip (measured with the scene
 * tex-gouraud-clip: counting the pairs from the unclipped span's first pixel is a different image). */
static void raster_tri(const Vtx *in0, const Vtx *in1, const Vtx *in2, const Shade *sh) {
    Vtx v[3];
    int64_t area;
    int64_t dwdx[3], dwdy[3], w_start[3];
    int64_t gx[NATTR], al[NATTR];
    int64_t temp, longest, xl;
    const Vtx *s[3], *chain[3];
    int nchain;
    s32 height;
    int tl[3];
    s32 x0, y0, x1, y1, x, y;
    int k, i;
    int pairs;

    v[0] = *in0;
    v[1] = *in1;
    v[2] = *in2;
    area = (int64_t)(v[1].x - v[0].x) * (v[2].y - v[0].y) - (int64_t)(v[1].y - v[0].y) * (v[2].x - v[0].x);
    if (area == 0) {
        return;
    }
    if (area < 0) {
        Vtx t = v[1];

        v[1] = v[2];
        v[2] = t;
        area = -area;
    }
    x0 = imin(v[0].x, imin(v[1].x, v[2].x));
    x1 = imax(v[0].x, imax(v[1].x, v[2].x));
    y0 = imin(v[0].y, imin(v[1].y, v[2].y));
    y1 = imax(v[0].y, imax(v[1].y, v[2].y));
    if (!clip_box(&x0, &y0, &x1, &y1)) {
        return;
    }
    /* edge k runs from vertex k+1 to vertex k+2 (opposite vertex k); with the area positive its edge function is
     * positive inside */
    for (k = 0; k < 3; k++) {
        const Vtx *a = &v[(k + 1) % 3];
        const Vtx *b = &v[(k + 2) % 3];
        int64_t ex = b->x - a->x;
        int64_t ey = b->y - a->y;

        dwdx[k] = -ey;
        dwdy[k] = ex;
        w_start[k] = ex * (y0 - a->y) - ey * (x0 - a->x);
        tl[k] = ey < 0 || (ey == 0 && ex > 0);
    }
    /* R9: the vertices sorted by y (stable), the x gradient of every attribute from the row through the middle vertex, and
     * the left chain the rows start on */
    s[0] = &v[0];
    s[1] = &v[1];
    s[2] = &v[2];
    for (k = 1; k < 3; k++) {
        for (i = k; i > 0 && s[i - 1]->y > s[i]->y; i--) {
            const Vtx *t = s[i];

            s[i] = s[i - 1];
            s[i - 1] = t;
        }
    }
    height = s[2]->y - s[0]->y;
    temp = (int64_t)(s[1]->y - s[0]->y) * 65536 / height;
    longest = temp * (s[2]->x - s[0]->x) + (int64_t)(s[0]->x - s[1]->x) * 65536;
    if (longest != 0 && longest > -0x1000 && longest < 0x1000) {
        longest = longest > 0 ? 0x1000 : -0x1000;       /* a row narrower than 1/16 pixel counts as 1/16 */
    }
    for (i = 0; i < sh->nattr; i++) {
        int64_t num = temp * (s[2]->a[i] - s[0]->a[i]) + (int64_t)(s[0]->a[i] - s[1]->a[i]) * 65536;

        gx[i] = longest != 0 ? num * 65536 / longest : 0;      /* C division: towards zero */
    }
    chain[0] = s[0];
    if ((int64_t)s[1]->x * height < (int64_t)s[0]->x * height + (int64_t)(s[2]->x - s[0]->x) * (s[1]->y - s[0]->y)) {
        chain[1] = s[1];
        chain[2] = s[2];
        nchain = 3;
    } else {
        chain[1] = s[2];
        nchain = 2;
    }
    pairs = sh->textured && sh->gouraud && !sh->dither;
    for (y = y0; y <= y1; y++) {
        int first = 1, next_inside;
        s32 x_first = 0;
        const Vtx *p = NULL, *q = NULL;

        /* R9: the row's start on its segment of the left chain (no segment: the row draws no pixel) */
        for (k = 0; k + 1 < nchain; k++) {
            if (chain[k]->y <= y && y < chain[k + 1]->y) {
                p = chain[k];
                q = chain[k + 1];
            }
        }
        if (p == NULL) {
            continue;
        }
        xl = (int64_t)p->x * 65536 + (int64_t)(y - p->y) * (q->x - p->x) * 65536 / (q->y - p->y);
        for (i = 0; i < sh->nattr; i++) {
            int64_t delta = (int64_t)(q->a[i] - p->a[i]) * 65536;

            if (i < NATTR_RGB) {
                al[i] = (int64_t)p->a[i] * 65536 + (y - p->y) * delta / (q->y - p->y);
            } else {
                al[i] = (int64_t)p->a[i] * 65536 + (y - p->y) * (delta / (q->y - p->y));
            }
        }

        for (x = x0; x <= x1; x++) {
            s32 attr[NATTR];
            int inside = 1;

            for (k = 0; k < 3; k++) {
                int64_t w = w_start[k] + dwdy[k] * (y - y0) + dwdx[k] * (x - x0);

                if (w < 0 || (w == 0 && !tl[k])) {
                    inside = 0;
                }
            }
            if (!inside) {
                continue;
            }
            if (first) {
                x_first = x;
                first = 0;
            }
            for (i = 0; i < sh->nattr; i++) {
                if (sh->gouraud || i >= NATTR_RGB) {
                    s32 xs = (pairs && i < NATTR_RGB) ? x_first + ((x - x_first) & ~1) : x;
                    int64_t val = al[i] + floor_div(gx[i] * ((int64_t)xs * 65536 - xl), 65536) + 32768;

                    attr[i] = (s32)floor_div(val, 65536);
                } else {
                    attr[i] = v[0].a[i];
                }
            }
            if (sh->nattr == NATTR && (texel_move[0] | texel_move[1]) != 0) {
                for (i = NATTR_RGB; i < NATTR; i++) {
                    attr[i] = imax(0, imin(255, attr[i] + texel_move[i - NATTR_RGB]));
                }
            }
            /* R15: the last pixel of a span of odd length is a lone pixel (the span counted from its first pixel) */
            next_inside = x < x1;
            for (k = 0; k < 3; k++) {
                int64_t w = w_start[k] + dwdy[k] * (y - y0) + dwdx[k] * (x + 1 - x0);

                if (w < 0 || (w == 0 && !tl[k])) {
                    next_inside = 0;
                }
            }
            shade_pixel(x, y, attr, sh, !next_inside && (x - x_first) % 2 == 0);
        }
    }
}

/* ---- lines -------------------------------------------------------------------------------------------------- */

/* One line segment, both end pixels included (psx-spx: "displayed up to including their lower-right coordinates"); a
 * segment whose two ends coincide is one pixel in the first vertex's colour. psx-spx gives no algorithm.
 * R6 (copied from PCSX-Redux, measured): the line is always drawn from its left vertex (smaller x, then smaller y), with
 * n = max(|dx|, |dy|) and da the minor delta; pixel i = 0..n of an x-major line (|dx| >= |dy|) is at x = sx + i,
 * y = sy +/- floor((da * (2i + 1) + n - 1) / (2n)); of a y-major one at y = sy +/- i,
 * x = sx +/- floor((2 * da * i + n - 1) / (2n)) (the sign is that of the delta). A Gouraud line has its first colour at
 * that left end and its second at the other (the colours do not swap with the vertices), each channel
 * c0 + floor((c1 - c0) * i / n) on 8 bits.
 * Dithered whenever the draw mode says so, flat or shaded (psx-spx: "LINEs are dithered"; PCSX-Redux does not, R7:
 * acknowledged difference). The pixels at the draw area's right and bottom edge are drawn (psx-spx: the area clips
 * only what is outside it; PCSX-Redux skips them on a slanted line, R8: acknowledged difference). */
static void raster_line(const Vtx *a, const Vtx *b, const Shade *sh) {
    const Vtx *l = a;
    const Vtx *r = b;
    s32 dx, dy, n, i;
    int major_x;

    if (draws_unseen()) {
        return;
    }
    if (a->x > b->x || (a->x == b->x && a->y > b->y)) {
        l = b;
        r = a;
    }
    dx = r->x - l->x;
    dy = r->y - l->y;
    n = imax(iabs(dx), iabs(dy));
    major_x = iabs(dx) >= iabs(dy);
    for (i = 0; i <= n; i++) {
        s32 x, y;
        s32 attr[NATTR_RGB];
        int c;

        if (major_x) {
            s32 m = n > 0 ? (s32)(((int64_t)iabs(dy) * (2 * i + 1) + n - 1) / (2 * (int64_t)n)) : 0;

            x = l->x + i;
            y = l->y + (dy >= 0 ? m : -m);
        } else {
            s32 m = (s32)((2 * (int64_t)iabs(dx) * i + n - 1) / (2 * (int64_t)n));

            x = l->x + (dx >= 0 ? m : -m);
            y = l->y + (dy >= 0 ? i : -i);
        }
        for (c = 0; c < NATTR_RGB; c++) {
            attr[c] = a->a[c];
            if (sh->gouraud && n > 0) {
                attr[c] += (s32)floor_div((int64_t)(b->a[c] - a->a[c]) * i, n);
            }
        }
        shade_pixel(x, y, attr, sh, 0);
    }
}

/* ---- commands ----------------------------------------------------------------------------------------------- */

/* the polygon commands 20h..3Fh: bit 4 Gouraud, bit 3 quad, bit 2 textured, bit 1 semi-transparent, bit 0 raw */
static void exec_polygon(const u32 *w) {
    u32 c = w[0] >> 24;
    int gouraud = (int)((c >> 4) & 1u);
    int quad = (int)((c >> 3) & 1u);
    int tex = (int)((c >> 2) & 1u);
    u32 nv = quad ? 4u : 3u;
    u32 idx = 1;
    u32 i;
    u32 clut = 0;
    u32 tpage = 0;
    int big0;
    int big1;
    Vtx v[4];
    Shade sh;

    memset(v, 0, sizeof(v));
    memset(&sh, 0, sizeof(sh));
    parse_rgb(w[0], &v[0]);
    for (i = 0; i < nv; i++) {
        if (i > 0) {
            if (gouraud) {
                parse_rgb(w[idx++], &v[i]);
            } else {
                memcpy(v[i].a, v[0].a, sizeof(v[i].a));
            }
        }
        parse_xy(w[idx++], &v[i]);
        if (tex) {
            /* the U/V word: u in bits 0-7, v in 8-15; above it the CLUT attribute (vertex 0) or the texture-page
             * attribute (vertex 1), further such bits are zero (psx-spx, "GPU Render Polygon Commands") */
            u32 uv = w[idx++];

            v[i].a[3] = (s32)(uv & 0xFFu);
            v[i].a[4] = (s32)((uv >> 8) & 0xFFu);
            if (i == 0) {
                clut = uv >> 16;
            } else if (i == 1) {
                tpage = uv >> 16;
            }
        }
    }
    /* the size check reads the arriving 11-bit fields; R14's wrap changes edge lengths, so it comes after */
    big0 = tri_too_big(&v[0], &v[1], &v[2]);
    big1 = quad && tri_too_big(&v[1], &v[2], &v[3]);
    for (i = 0; i < nv; i++) {
        add_offset(&v[i]);
    }
    sh.gouraud = gouraud;
    sh.semi = (int)((c >> 1) & 1u);
    sh.nattr = NATTR_RGB;
    if (tex) {
        /* psx-spx, "TPage Attribute": bits 0-8 and 11 of the attribute are GP0(E1h)'s bits 0-8 and 11; bits 9-10 (DTD,
         * DFE) and 12-13 (rectangle flips) are not touched. So a textured polygon rewrites the page, the
         * semi-transparency mode and the texture colour depth that GPUSTAT shows and every later primitive (a rectangle
         * included) uses, whether or not it is then drawn (CHOICE: also when its size makes it undrawn).
         * Dither (psx-spx, "Dither enable ... affects ONLY polygons that do use gouraud shading or modulation"):
         * a modulated texture is dithered, a raw one never (CHOICE: also with the Gouraud bit set, whose colours a raw
         * polygon does not use). */
        g.draw_mode = (g.draw_mode & ~TPAGE_ATTR_MASK) | (tpage & TPAGE_ATTR_MASK);
        g.stats.textured++;
        tex_setup(&sh, clut, (int)(c & 1u));
        sh.dither = !sh.raw && ((g.draw_mode >> 9) & 1u) != 0;
    } else {
        /* psx-spx: polygons are dithered only when Gouraud shaded or modulated */
        sh.dither = gouraud && ((g.draw_mode >> 9) & 1u) != 0;
    }
    /* psx-spx, "Size Restriction": "Polygons and lines that are exceeding that dimensions are NOT rendered". A quad is one
     * polygon, so an oversize edge in either of its triangles 0,1,2 and 1,2,3 leaves the whole quad undrawn (counted once;
     * Redux agrees, scene quad-oversize, task gpuquad1). CHOICE: vertices 0 and 3 share no triangle and are not compared
     * (psx-spx does not say which pairs of a quad count; Redux does not compare them). The order 0,1,2 then 1,2,3 is
     * psx-spx's ("the first consisting of vertices 1,2,3, and the second of vertices 2,3,4"); Redux draws 1,2,3 first,
     * which shows where the two triangles overlap (R16, kept as psx-spx) */
    if (big0 || big1) {
        g.stats.dropped_size++;
    } else if (!draw_off) {
        raster_tri(&v[0], &v[1], &v[2], &sh);
        if (quad) {
            texel_move = texel_moves[1];
            raster_tri(&v[1], &v[2], &v[3], &sh);
            texel_move = texel_moves[0];
        }
    }
}

/* the line commands 40h..5Fh: bit 4 Gouraud, bit 3 polyline, bit 1 semi-transparent. `nwords` includes a polyline's
 * terminator word. Each segment is size-checked on its own; a polyline is a chain of segments. */
static void exec_line(const u32 *w, u32 nwords) {
    u32 c = w[0] >> 24;
    int gouraud = (int)((c >> 4) & 1u);
    int poly = (int)((c >> 3) & 1u);
    u32 idx = 1;
    u32 seg = 0;
    Vtx v[2];
    Shade sh;

    memset(&sh, 0, sizeof(sh));
    memset(v, 0, sizeof(v));
    sh.gouraud = gouraud;
    sh.semi = (int)((c >> 1) & 1u);
    sh.dither = ((g.draw_mode >> 9) & 1u) != 0;
    sh.nattr = NATTR_RGB;
    parse_rgb(w[0], &v[0]);
    parse_xy(w[idx++], &v[0]);
    for (;;) {
        Vtx *prev = &v[seg & 1u];
        Vtx *cur = &v[(seg + 1) & 1u];

        /* the terminator: first word of a vertex, only looked for once two vertices are in */
        if (poly && seg >= 1 && idx < nwords && (w[idx] & 0xF000F000u) == 0x50005000u) {
            break;
        }
        if (idx >= nwords) {
            break;
        }
        if (gouraud) {
            parse_rgb(w[idx++], cur);
        } else {
            memcpy(cur->a, prev->a, sizeof(cur->a));
        }
        parse_xy(w[idx++], cur);
        if (edge_too_big(prev, cur)) {
            g.stats.dropped_size++;
        } else if (!draw_off) {
            Vtx a = *prev;
            Vtx b = *cur;

            add_offset(&a);
            add_offset(&b);
            raster_line(&a, &b, &sh);
        }
        seg++;
        if (!poly) {
            break;
        }
    }
}

/* the rectangle commands 60h..7Fh: bits 4-3 size (0 variable, 1 1x1, 2 8x8, 3 16x16), bit 2 textured, bit 1 semi.
 * Not dithered, never Gouraud. */
static void exec_rect(const u32 *w) {
    u32 c = w[0] >> 24;
    u32 size = (c >> 3) & 3u;
    int tex = (int)((c >> 2) & 1u);
    u32 wh = size == 0 ? w[2 + (u32)tex] : 0;
    u32 uv = tex ? w[2] : 0;
    s32 x, y, rw, rh, x0, y0, x1, y1, xx, yy;
    s32 attr[NATTR];
    int xflip = tex && ((g.draw_mode >> 12) & 1u) != 0;
    int yflip = tex && ((g.draw_mode >> 13) & 1u) != 0;
    Vtx col;
    Shade sh;

    x = sext11(w[1]) + g.off_x;
    y = sext11(w[1] >> 16) + g.off_y;
    switch (size) {
    case 1:
        rw = rh = 1;
        break;
    case 2:
        rw = rh = 8;
        break;
    case 3:
        rw = rh = 16;
        break;
    default:
        /* psx-spx: Xsiz AND 3FFh, Ysiz AND 1FFh; a masked zero draws nothing (400h and 200h included) */
        rw = (s32)(wh & 0x3FFu);
        rh = (s32)((wh >> 16) & 0x1FFu);
        break;
    }
    g.stats.textured += (u32)tex;
    if (rw == 0 || rh == 0 || draw_off) {
        return;
    }
    memset(&col, 0, sizeof(col));
    parse_rgb(w[0], &col);
    memset(attr, 0, sizeof(attr));
    attr[0] = col.a[0];
    attr[1] = col.a[1];
    attr[2] = col.a[2];
    memset(&sh, 0, sizeof(sh));
    sh.gouraud = 0;
    sh.semi = (int)((c >> 1) & 1u);
    sh.dither = 0;
    sh.nattr = NATTR_RGB;
    if (tex) {
        /* the page, semi-transparency mode and flips are GP0(E1h)'s, set separately (psx-spx: "Unlike for textured
         * polygons, the texture page must be set up separately for Rectangles"); the CLUT is the UV word's upper half */
        tex_setup(&sh, uv >> 16, (int)(c & 1u));
    }
    x0 = x;
    y0 = y;
    x1 = x + rw - 1;
    y1 = y + rh - 1;
    if (!clip_box(&x0, &y0, &x1, &y1)) {
        return;
    }
    for (yy = y0; yy <= y1; yy++) {
        for (xx = x0; xx <= x1; xx++) {
            if (tex) {
                /* psx-spx: texture coordinates increment from the UV word with the screen position, and with the
                 * X/Y-flip bits of GP0(E1h) (bits 12 and 13: a v2 GPU feature, which is the one modelled) decrement.
                 * CHOICE: the coordinate is (U +/- dx) AND FFh counted from the rectangle's own corner, so a clipped
                 * rectangle shows the same texels as an unclipped one, and the flip starts at U itself (no U - 1). */
                u32 dx = (u32)(xx - x);
                u32 dy = (u32)(yy - y);

                attr[3] = (s32)((xflip ? (uv & 0xFFu) - dx : (uv & 0xFFu) + dx) & 0xFFu);
                attr[4] = (s32)((yflip ? ((uv >> 8) & 0xFFu) - dy : ((uv >> 8) & 0xFFu) + dy) & 0xFFu);
            }
            shade_pixel(xx, yy, attr, &sh, 0);
        }
    }
}

/* GP0(02h): psx-spx "Masking and Rounding for FILL Command parameters". Ignores the draw area, the drawing offset
 * and the mask settings; the colour is 24 -> 15 bit by dropping the low 3 bits (no dither), bit 15 = 0. Wraps at the
 * VRAM edges without carry. */
static void exec_fill(const u32 *w) {
    u32 fx = w[1] & 0x3F0u;
    u32 fy = (w[1] >> 16) & 0x1FFu;
    u32 fw = ((w[2] & 0x3FFu) + 0xFu) & ~0xFu;
    u32 fh = (w[2] >> 16) & 0x1FFu;
    u16 px = (u16)(((w[0] & 0xFFu) >> 3) | (((w[0] >> 8) & 0xFFu) >> 3 << 5) | (((w[0] >> 16) & 0xFFu) >> 3 << 10));
    u32 xx, yy;

    if (draw_off) {
        return;
    }
    if (watch_write) watch_write(vram, GPU_WRITE, fx, fy, fw, fh);
    for (yy = 0; yy < fh; yy++) {
        for (xx = 0; xx < fw; xx++) {
            vram[((fy + yy) & (VRAM_H - 1u)) * VRAM_W + ((fx + xx) & (VRAM_W - 1u))] = px;
        }
    }
}

/* psx-spx, "Masking for COPY Commands parameters": X and Y wrap in the coordinate field, a size of 0 means the
 * maximum (the formula on the raw 16-bit size fields) */
static u32 copy_w(u32 size_word) {
    return (((size_word & 0xFFFFu) - 1u) & 0x3FFu) + 1u;
}

static u32 copy_h(u32 size_word) {
    return (((size_word >> 16) - 1u) & 0x1FFu) + 1u;
}

/* a halfword of a copy into VRAM: the mask settings act on it as on a 15-bit texel (psx-spx, GP0(E6h)) */
static void put_copy_pixel(u32 x, u32 y, u16 px) {
    u16 *dst = &vram[(y & (VRAM_H - 1u)) * VRAM_W + (x & (VRAM_W - 1u))];

    if (draw_off || (g.mask_check && (*dst & 0x8000u) != 0)) {
        return;
    }
    *dst = (u16)(px | (g.mask_set ? 0x8000u : 0u));
}

/* GP0(80h): VRAM to VRAM. R4 (copied from PCSX-Redux, measured: psx-spx does not say): forward, row by row and pixel by
 * pixel, reading the live VRAM, so an overlapping copy whose destination lies after its source smears. */
static void exec_vram_copy(const u32 *w) {
    u32 sx = w[1] & 0x3FFu;
    u32 sy = (w[1] >> 16) & 0x1FFu;
    u32 dx = w[2] & 0x3FFu;
    u32 dy = (w[2] >> 16) & 0x1FFu;
    u32 cw = copy_w(w[3]);
    u32 ch = copy_h(w[3]);
    u32 xx, yy;

    if (draw_off) {
        return;
    }
    if (watch_write) watch_write(vram, GPU_WRITE, dx, dy, cw, ch);
    for (yy = 0; yy < ch; yy++) {
        for (xx = 0; xx < cw; xx++) {
            put_copy_pixel(dx + xx, dy + yy, vram[((sy + yy) & (VRAM_H - 1u)) * VRAM_W + ((sx + xx) & (VRAM_W - 1u))]);
        }
    }
}

/* GP0(A0h) data: consumes up to `avail` words, two pixels each (low halfword first); an odd pixel count leaves the
 * last word's upper halfword unused. Returns the words used. */
static u32 wr_feed(const u32 *w, u32 avail) {
    u32 total = g.wr_w * g.wr_h;
    u32 used = 0;

    while (used < avail && g.wr_idx < total) {
        u32 word = w[used++];
        u32 half;

        for (half = 0; half < 2 && g.wr_idx < total; half++) {
            u32 i = g.wr_idx++;

            put_copy_pixel(g.wr_x + i % g.wr_w, g.wr_y + i / g.wr_w, (u16)(word >> (16 * half)));
        }
    }
    if (g.wr_idx >= total) {
        g.wr_active = 0;
        if (watch_write && !g.mask_set && !g.mask_check)
            watch_write(vram, GPU_UPLOAD_END, g.wr_x, g.wr_y, g.wr_w, g.wr_h);
    }
    return used;
}

/* ---- the command decoder ------------------------------------------------------------------------------------ */

/* the words of a polyline command, its terminator included, or 0 when `avail` ends before the terminator. Layout: flat
 * `cmd|c, v0, v1, v2, ... term`; shaded `cmd|c0, v0, c1, v1, c2, v2, ... term` (the terminator replaces the first
 * word of a vertex, psx-spx: (word & F000F000h) == 50005000h; at least two vertices come first). */
static u32 polyline_words(const u32 *w, u32 avail) {
    u32 step = ((w[0] >> 28) & 1u) ? 2u : 1u;
    u32 idx = step == 2 ? 4u : 3u;

    for (;;) {
        if (idx >= avail) {
            return 0;
        }
        if ((w[idx] & 0xF000F000u) == 0x50005000u) {
            return idx + 1;
        }
        idx += step;
        if (idx > avail) {
            return 0;
        }
    }
}

static void exec_env(u32 w) {
    switch (w >> 24) {
    case 0xE1:
        g.draw_mode = w & 0x3FFFu;
        break;
    case 0xE2:
        g.tex_window = w & 0xFFFFFu;
        break;
    case 0xE3:
        g.area_tl = w & 0xFFFFFu;
        g.area_x1 = (s32)(w & 0x3FFu);
        g.area_y1 = (s32)((w >> 10) & 0x3FFu);
        break;
    case 0xE4:
        g.area_br = w & 0xFFFFFu;
        g.area_x2 = (s32)(w & 0x3FFu);
        g.area_y2 = (s32)((w >> 10) & 0x3FFu);
        break;
    case 0xE5:
        g.offset_raw = w & 0x3FFFFFu;
        g.off_x = sext11(w);
        g.off_y = sext11(w >> 11);
        break;
    default: /* E6 */
        g.mask_set = w & 1u;
        g.mask_check = (w >> 1) & 1u;
        break;
    }
}

/* gpu_soft_gp0_at: where the decoder of the call under way stands. Not part of `g`: it says nothing between two calls. */
static u32 gp0_at;

u32 gpu_soft_gp0_at(void) {
    return gp0_at;
}

u32 gpu_soft_gp0(const u32 *words, u32 count) {
    u32 i = 0;
    u32 executed = 0;

    while (i < count) {
        u32 cmd, avail, need;

        gp0_at = i;
        if (g.wr_active) {
            u32 used = wr_feed(words + i, count - i);

            if (tap_fn != NULL) {
                tap_fn(GPU_SOFT_TAP_GP0_DATA, words + i, used, tap_user);
            }
            if (obs_fn != NULL) {
                obs_fn(GPU_SOFT_TAP_GP0_DATA, words + i, used, obs_user);
            }
            i += used;
            continue;
        }
        cmd = words[i] >> 24;
        avail = count - i;
        switch (cmd >> 5) {
        case 0: /* misc */
            need = cmd == 0x02 ? 3u : 1u;
            break;
        case 1: { /* polygon: the command word holds vertex 0's colour; each vertex adds its position word, a
                   * shaded one (but the first) a colour word, a textured one a U/V word */
            u32 nv = (cmd & 0x08u) ? 4u : 3u;
            u32 tex = (cmd >> 2) & 1u;
            u32 shaded = (cmd >> 4) & 1u;

            need = 1 + nv * (1 + tex) + (nv - 1) * shaded;
            break;
        }
        case 2: /* line */
            if (cmd & 0x08u) {
                need = polyline_words(words + i, avail);
                if (need == 0) {
                    need = avail + 1;   /* no terminator in the call: an overrun */
                }
            } else {
                need = (cmd & 0x10u) ? 4u : 3u;
            }
            break;
        case 3: /* rectangle: command, vertex, U/V if textured, size if variable */
            need = 2 + ((cmd >> 2) & 1u) + (((cmd >> 3) & 3u) == 0 ? 1u : 0u);
            break;
        case 4:
            need = 4;
            break;
        case 5:
        case 6:
            need = 3;
            break;
        default:
            need = 1;
            break;
        }
        if (need > avail) {
            g.stats.overrun++;
            break;
        }
        if (tap_fn != NULL) {
            tap_fn(GPU_SOFT_TAP_GP0_CMD, words + i, need, tap_user);
        }
        if (obs_fn != NULL) {
            obs_fn(GPU_SOFT_TAP_GP0_CMD, words + i, need, obs_user);
        }
        g.stats.commands++;
        executed++;
        switch (cmd >> 5) {
        case 0:
            if (cmd == 0x02) {
                g.stats.fills++;
                frame_cleared(words + i);
                exec_fill(words + i);
            } else if (cmd == 0x03) {
                g.stats.unknown++;
            } else if (cmd == 0x1F) {
                g.stats.irqs++;
                g.disp.irq = 1;
            } else {
                g.stats.nops++;   /* 00h, 01h (no texture cache to clear), 04h..1Eh */
            }
            break;
        case 1:
            g.stats.polygons++;
            exec_polygon(words + i);
            break;
        case 2:
            g.stats.lines++;
            exec_line(words + i, need);
            break;
        case 3:
            g.stats.rects++;
            exec_rect(words + i);
            break;
        case 4:
            g.stats.transfers++;
            exec_vram_copy(words + i);
            break;
        case 5:
            g.stats.transfers++;
            g.wr_x = words[i + 1] & 0x3FFu;
            g.wr_y = (words[i + 1] >> 16) & 0x1FFu;
            g.wr_w = copy_w(words[i + 2]);
            g.wr_h = copy_h(words[i + 2]);
            g.wr_idx = 0;
            g.wr_active = 1;
            if (watch_write)
                watch_write(vram, g.mask_set || g.mask_check ? GPU_WRITE : GPU_UPLOAD_BEGIN,
                            g.wr_x, g.wr_y, g.wr_w, g.wr_h);
            break;
        case 6:
            g.stats.transfers++;
            g.rd_x = words[i + 1] & 0x3FFu;
            g.rd_y = (words[i + 1] >> 16) & 0x1FFu;
            g.rd_w = copy_w(words[i + 2]);
            g.rd_h = copy_h(words[i + 2]);
            g.rd_idx = 0;
            g.rd_active = 1;
            break;
        default:
            if (cmd >= 0xE1 && cmd <= 0xE6) {
                g.stats.env++;
                exec_env(words[i]);
            } else if (cmd == 0xE0 || cmd <= 0xEF) {
                g.stats.nops++;   /* E0h, E7h..EFh */
            } else {
                g.stats.unknown++;   /* F0h..FFh */
            }
            break;
        }
        i += need;
    }
    return executed;
}

/* ---- GP1 and the status ------------------------------------------------------------------------------------- */

/* GP1(00h), psx-spx: command buffer cleared, IRQ acknowledged, display off, DMA off, display address 0, display range
 * x 200h..200h+256*10 and y 10h..10h+240, display mode 0, GP0(E1h..E6h) all 0. VRAM and the counters stay. */
static void gp1_reset(void) {
    g.draw_mode = 0;
    g.tex_window = 0;
    g.area_tl = g.area_br = 0;
    g.area_x1 = g.area_y1 = g.area_x2 = g.area_y2 = 0;
    g.offset_raw = 0;
    g.off_x = g.off_y = 0;
    g.mask_set = g.mask_check = 0;
    g.wr_active = 0;
    g.rd_active = 0;
    memset(&g.disp, 0, sizeof(g.disp));
    g.disp.display_off = 1;
    g.disp.hrange_x1 = 0x200;
    g.disp.hrange_x2 = 0x200 + 256 * 10;
    g.disp.vrange_y1 = 0x10;
    g.disp.vrange_y2 = 0x10 + 240;
}

/* GP1(10h) on a v2 GPU (psx-spx, "GP1(10h) - Read GPU internal register"): index 02h texture window, 03h/04h draw
 * area corners (20 bits), 05h drawing offset (22 bits), 07h the version (2), 08h zero; every other index leaves the
 * latch alone; indices above 0Fh mirror 00h..0Fh. */
static void gp1_info(u32 word) {
    switch (word & 0xFu) {
    case 2:
        g.gpuread = g.tex_window;
        break;
    case 3:
        g.gpuread = g.area_tl;
        break;
    case 4:
        g.gpuread = g.area_br;
        break;
    case 5:
        g.gpuread = g.offset_raw;
        break;
    case 7:
        g.gpuread = 2;
        break;
    case 8:
        g.gpuread = 0;
        break;
    default:
        break;
    }
}

void gpu_soft_gp1(u32 word) {
    u32 cmd = (word >> 24) & 0x3Fu;

    if (tap_fn != NULL) {
        tap_fn(GPU_SOFT_TAP_GP1, &word, 1, tap_user);
    }
    if (obs_fn != NULL) {
        obs_fn(GPU_SOFT_TAP_GP1, &word, 1, obs_user);
    }   /* psx-spx: GP1(40h..FFh) mirror 00h..3Fh, GP1(11h..1Fh) mirror 10h */

    switch (cmd) {
    case 0x00:
        gp1_reset();
        break;
    case 0x01:
        g.wr_active = 0;
        g.rd_active = 0;
        break;
    case 0x02:
        g.disp.irq = 0;
        break;
    case 0x03:
        g.disp.display_off = (u8)(word & 1u);
        break;
    case 0x04:
        g.disp.dma_dir = (u8)(word & 3u);
        break;
    case 0x05:
        g.disp.start_x = (u16)(word & 0x3FFu);
        g.disp.start_y = (u16)((word >> 10) & 0x1FFu);   /* 1 MB VRAM: 9 bits */
        break;
    case 0x06:
        g.disp.hrange_x1 = (u16)(word & 0xFFFu);
        g.disp.hrange_x2 = (u16)((word >> 12) & 0xFFFu);
        break;
    case 0x07:
        g.disp.vrange_y1 = (u16)(word & 0x3FFu);
        g.disp.vrange_y2 = (u16)((word >> 10) & 0x3FFu);
        break;
    case 0x08:
        g.disp.mode = (u8)(word & 0x7Fu);   /* bit 7 (v1 flip) does nothing on this GPU */
        break;
    default:
        if ((cmd & 0x30u) == 0x10u) {   /* 10h..1Fh */
            gp1_info(word);
        } else {
            g.stats.gp1_unknown++;   /* 09h (VRAM size: VRAM stays 1 MB), 0Ah..0Fh, 20h..3Fh */
        }
        break;
    }
}

/* GPUSTAT. Tracked: 0-10 from GP0(E1h), 11-12 from GP0(E6h), 13 (always 1 while interlace is off; with interlace on
 * the field is not tracked and reads 0), 15 (GP0(E1h) bit 11), 16-22 and 23 from GP1(08h)/(03h), 24 the IRQ flag,
 * 25 DREQ by the DMA direction, 26 and 28 always ready, 27 while a GP0(C0h) read is pending, 29-30 the DMA
 * direction. Not tracked, always 0: 14 (v1 flip), 31 (the interlace line parity). A fresh GP1(00h) reads 14802000h. */
u32 gpu_soft_status(void) {
    u32 s = g.draw_mode & 0x7FFu;
    u32 dreq;

    s |= g.mask_set << 11;
    s |= g.mask_check << 12;
    if ((g.disp.mode & 0x20u) == 0) {
        s |= 1u << 13;
    }
    s |= ((g.draw_mode >> 11) & 1u) << 15;
    s |= (u32)((g.disp.mode >> 6) & 1u) << 16;
    s |= (u32)(g.disp.mode & 3u) << 17;
    s |= (u32)((g.disp.mode >> 2) & 1u) << 19;
    s |= (u32)((g.disp.mode >> 3) & 1u) << 20;
    s |= (u32)((g.disp.mode >> 4) & 1u) << 21;
    s |= (u32)((g.disp.mode >> 5) & 1u) << 22;
    s |= (u32)g.disp.display_off << 23;
    s |= (u32)g.disp.irq << 24;
    dreq = g.disp.dma_dir == 0 ? 0u : g.disp.dma_dir == 3 ? (g.rd_active ? 1u : 0u) : 1u;
    s |= dreq << 25;
    s |= 1u << 26;
    s |= (g.rd_active ? 1u : 0u) << 27;
    s |= 1u << 28;
    s |= (u32)g.disp.dma_dir << 29;
    return s;
}

u32 gpu_soft_gpuread(void) {
    if (g.rd_active) {
        u32 total = g.rd_w * g.rd_h;
        u32 word = 0;
        u32 half;

        for (half = 0; half < 2 && g.rd_idx < total; half++) {
            u32 i = g.rd_idx++;
            u32 px = vram[((g.rd_y + i / g.rd_w) & (VRAM_H - 1u)) * VRAM_W + ((g.rd_x + i % g.rd_w) & (VRAM_W - 1u))];

            word |= px << (16 * half);
        }
        if (g.rd_idx >= total) {
            g.rd_active = 0;
        }
        g.gpuread = word;
        if (tap_fn != NULL) {
            tap_fn(GPU_SOFT_TAP_READ, &word, 1, tap_user);
        }
        if (obs_fn != NULL) {
            obs_fn(GPU_SOFT_TAP_READ, &word, 1, obs_user);
        }
    }
    return g.gpuread;
}

/* ---- the rest of the API ------------------------------------------------------------------------------------ */

void gpu_soft_set_tap(GpuSoftTap tap, void *user) {
    tap_fn = tap;
    tap_user = user;
}

void gpu_soft_set_observer(GpuSoftTap observer, void *user) {
    obs_fn = observer;
    obs_user = user;
}

void gpu_soft_reset(void) {
    if (tap_fn != NULL) {
        tap_fn(GPU_SOFT_TAP_RESET, NULL, 0, tap_user);
    }
    if (watch_write) watch_write(vram, GPU_WRITE, 0, 0, VRAM_W, VRAM_H);
    if (obs_fn != NULL) {
        obs_fn(GPU_SOFT_TAP_RESET, NULL, 0, obs_user);
    }
    memset(vram, 0, sizeof(vram));
    memset(&g, 0, sizeof(g));
    gp1_reset();
}

const u16 *gpu_soft_vram(void) {
    return vram;
}

u32 gpu_soft_vram_hash(void) {
    u32 h = 2166136261u;
    u32 i;

    for (i = 0; i < VRAM_WORDS; i++) {
        h = (h ^ (vram[i] & 0xFFu)) * 16777619u;
        h = (h ^ (u32)(vram[i] >> 8)) * 16777619u;
    }
    return h;
}

int gpu_soft_read_vram(u32 x, u32 y, u32 w, u32 h, u16 *out) {
    u32 xx, yy;

    if (w == 0 || w > VRAM_W || h == 0 || h > VRAM_H || x >= VRAM_W || y >= VRAM_H) {
        return 0;
    }
    for (yy = 0; yy < h; yy++) {
        for (xx = 0; xx < w; xx++) {
            out[yy * w + xx] = vram[((y + yy) & (VRAM_H - 1u)) * VRAM_W + ((x + xx) & (VRAM_W - 1u))];
        }
    }
    return 1;
}

void gpu_soft_set_history(uint64_t *h) {
    history = h;
}

void gpu_soft_set_history_id(u16 id) {
    history_id = id;
}

void gpu_soft_env(GpuSoftEnv *out) {
    out->e[0] = 0xE1000000u | (g.draw_mode & 0x3FFFu);
    out->e[1] = 0xE2000000u | (g.tex_window & 0xFFFFFu);
    out->e[2] = 0xE3000000u | (g.area_tl & 0xFFFFFu);
    out->e[3] = 0xE4000000u | (g.area_br & 0xFFFFFu);
    out->e[4] = 0xE5000000u | (g.offset_raw & 0x3FFFFFu);
    out->e[5] = 0xE6000000u | (g.mask_set & 1u) | ((g.mask_check & 1u) << 1);
}

void gpu_soft_display(GpuSoftDisplay *out) {
    *out = g.disp;
}

int gpu_soft_xfer_pending(void) {
    return g.wr_active;
}

void gpu_soft_stats(GpuSoftStats *out) {
    *out = g.stats;
}

void gpu_soft_stats_reset(void) {
    memset(&g.stats, 0, sizeof(g.stats));
}

/* ---- for the sink switch (gpu_select.c) --------------------------------------------------------------------- */

void gpu_soft_set_drawing(int on) {
    draw_off = !on;
}

_Static_assert(sizeof(Gpu) <= sizeof(GpuSoftState), "GpuSoftState holds the whole of Gpu");

void gpu_soft_state_get(GpuSoftState *out) {
    memset(out, 0, sizeof(*out));
    memcpy(out, &g, sizeof(g));
}

void gpu_soft_state_set(const GpuSoftState *in) {
    memcpy(&g, in, sizeof(g));
}

void gpu_soft_xfers(GpuSoftXfer *upload, GpuSoftXfer *read) {
    if (upload != NULL) {
        upload->active = g.wr_active;
        upload->x = g.wr_x;
        upload->y = g.wr_y;
        upload->w = g.wr_w;
        upload->h = g.wr_h;
        upload->idx = g.wr_idx;
    }
    if (read != NULL) {
        read->active = g.rd_active;
        read->x = g.rd_x;
        read->y = g.rd_y;
        read->w = g.rd_w;
        read->h = g.rd_h;
        read->idx = g.rd_idx;
    }
}

void gpu_soft_write_vram(u32 x, u32 y, u32 w, u32 h, const u16 *in) {
    u32 xx, yy;

    for (yy = 0; yy < h; yy++) {
        for (xx = 0; xx < w; xx++) {
            vram[((y + yy) & (VRAM_H - 1u)) * VRAM_W + ((x + xx) & (VRAM_W - 1u))] = in[yy * w + xx];
        }
    }
}

/* the two listeners set aside while the switch replays input they have heard already */
static GpuSoftTap quiet_tap, quiet_obs;
static int quiet;

void gpu_soft_set_quiet(int on) {
    if (on && !quiet) {
        quiet_tap = tap_fn;
        quiet_obs = obs_fn;
        tap_fn = NULL;
        obs_fn = NULL;
    } else if (!on && quiet) {
        tap_fn = quiet_tap;
        obs_fn = quiet_obs;
    }
    quiet = on != 0;
}

void gpu_soft_sink(const u32 *words, u32 count, void *user) {
    (void)user;
    if (tap_fn != NULL) {
        tap_fn(GPU_SOFT_TAP_OT_PACKET, NULL, count, tap_user);
    }
    if (obs_fn != NULL) {
        obs_fn(GPU_SOFT_TAP_OT_PACKET, words, count, obs_user);
    }
    gpu_soft_gp0(words, count);
    if (obs_fn != NULL) {
        obs_fn(GPU_SOFT_TAP_OT_PACKET, NULL, 0, obs_user);     /* the packet's end: words it did not use (an overrun) belong to no later command */
    }
}

void gpu_soft_install(void) {
    gpu_set_prim_sink(gpu_soft_sink, NULL);
}
