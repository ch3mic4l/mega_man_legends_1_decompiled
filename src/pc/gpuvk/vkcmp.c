/* pc_gpuvkcmp: the comparison harness of the 2.0 Vulkan renderer (docs/design-2.0/renderer-plan.md, "Comparison harness").
 *
 *     pc_gpuvkcmp [--scale N] [--device NAME] [--strict] [--wrong-pixel CODE] [--wrong-steep KIND] [--show-far N] FILE
 *
 * FILE is a `GPUSCN02` scene file: a capture of the game's GPU input (`pc_game --dump-gpu-at`, src/pc/gpu/gpucap.h) or the
 * synthetic scenes of `pc_gpusoft --export-scenes`. Every word of it goes to both renderers, the software GPU (gpu_soft, the
 * reference) and the Vulkan GPU (gpu_vk). After each command that draws (a fill, a polygon, a line, a rectangle, a VRAM copy,
 * the last word of an upload) the two VRAMs are compared at PS1 resolution, the differences are added to the row of that
 * command's code, and the pixels that differ are then written into the Vulkan VRAM from the software one, so every primitive
 * is measured from the same starting picture and one wrong primitive cannot spoil the rows of the next ones.
 *
 * All draws get verdicts, including dithered and windowed commands, lines and copies.
 * The rows are of two kinds, and so is the tolerance (the reasons and the measured numbers: renderer-plan.md, "Tolerance"):
 *   exact         fills, uploads, lines, copies, flat untextured polygons and every rectangle, semi-transparent or not, with or without the
 *                 mask test: no pixel may differ;
 *   interpolated  Gouraud and textured polygons: the device interpolates colours and texture coordinates with its own
 *                 arithmetic, the software GPU with the fixed-point rules measured on PCSX-Redux. Each such row (one command
 *                 code) is judged by itself, in two ways. Every differing pixel must be NEAR: for an
 *                 untextured polygon, the mask bit equal and each 5-bit channel at most TOL_STEP away; for a textured one, equal (a Gouraud
 *                 modulated one: within TOL_STEP) to the pixel, including its mask bit, the software GPU draws when the texel of
 *                 every pixel is moved by a whole number of texels, u by at most S_u and v by at most S_v (the
 *                 texel-distance test: the command is drawn again once per such move, gpu_soft_set_texel_move; a pixel's
 *                 coordinate that would leave 0..255 stops there; a quad whose steps are at most TOL_PAIR_STEP is also
 *                 drawn with a move within the steps for each of its two triangles, every pair of them: where the
 *                 triangles of a folded quad lie over each other a pixel holds a texel of each, the second blended over the first or seen through its transparent texels, and each
 *                 may be a texel apart by itself). S_u and S_v are the polygon's own: 1 while that coordinate runs at most
 *                 TOL_STEEP texels per pixel (in x and in y, from its vertices), then one more texel per further
 *                 TOL_STEEP texels per pixel, and never more than TOL_STEEP_MAX. That is one rule for every
 *                 polygon: the two renderers may take their sample 1/TOL_STEEP of a pixel apart, and never less
 *                 than one texel is allowed. A polygon with S_u or S_v above 1 is STEEP: the same difference of
 *                 position is more than one texel there (the synthetic scenes hold thin triangles whose texture
 *                 runs thousands of texels per pixel), so the step grows with the rate; its differing pixels are
 *                 counted in their own column too, as information. A pixel that is not
 *                 near is FAR, and no row may hold one, steep polygon or not. A differing pixel outside the
 *                 primitive is far whatever its colour (the coverage test: the software GPU draws the polygon's
 *                 outline twice more, flat and opaque, in black and in white, without the mask test; the pixels the
 *                 two pictures differ in are the ones it covers); so are a wrong mask bit and a colour that no
 *                 texel within the step has. And the share of differing pixels is limited per kind of row
 *                 (TOL_*_PERMILLE of the pixels the row touched, plus TOL_SMALL pixels for a row of few pixels).
 * Every differing pixel of a command gets a verdict (an exact class: it fails; an interpolated one: near or
 * far). The pixels that got none are counted and printed as "not tested"; the tolerance for them is 0.
 * `--strict` makes the tolerance the exit status: 0 inside, 1 outside. Without it the table is a report and the status is 0.
 * 2: usage or a bad file; 3: Vulkan could not start (no loader, no device: the message says which).
 *
 * `--wrong-pixel CODE` is the negative control: after the first command of the exact class CODE (hexadecimal, `20`)
 * that changes a pixel, one bit of one such pixel is flipped in the Vulkan VRAM, before the comparison reads it. A
 * comparison that works then counts exactly one differing pixel more, and `--strict` ends with 1. No such command: 2.
 *
 * `--wrong-steep KIND` is the negative control of the steep polygons: after the first steep polygon that changes a
 * pixel, one pixel of the Vulkan VRAM is made wrong before the comparison reads it. KIND `far`: a pixel the polygon drew
 * gets a colour 16 steps away in every channel; `beside`: the pixel just left of the first pixel the polygon covers (the
 * coverage test above; a polygon that starts in column 0 is passed over), which it does not cover, gets its lowest red
 * bit flipped; `mask`: a pixel the polygon drew gets its mask bit flipped. Each must count as one far pixel, and `--strict` must end with 1. No steep
 * polygon in the file: 2.
 *
 * `--show-far N` names the first N far pixels (scene number, command code, x, y, the command's texture rates and steps,
 * and the smallest move within TOL_PROBE texels that would have made the pixel near, if there is one): for the synthetic
 * scenes, to find what a far pixel belongs to. With it the moves are tried up to TOL_PROBE; the verdict is the same.
 *
 * It prints counts and, on request, positions, never pixels; a capture's VRAM (game data) is read and never written anywhere. */
#include "gpu_soft.h"
#include "gpu_vk.h"
#include "../gpusoft/words.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VRAM_W GPU_SOFT_VRAM_W
#define VRAM_H GPU_SOFT_VRAM_H
#define VRAM_WORDS ((size_t)VRAM_W * VRAM_H)

#define KIND_GP0_CMD 0u
#define KIND_GP1 1u
#define KIND_GP0_DATA 2u
#define KIND_READ 3u
#define KIND_META 4u

/* the tolerance of the interpolated rows (renderer-plan.md, "Tolerance": set from the measured table) */
#define TOL_GOURAUD_PERMILLE 15u        /* Gouraud, no texture */
#define TOL_TEX_PERMILLE 30u            /* textured, one colour */
#define TOL_TEX_GOURAUD_PERMILLE 30u    /* textured and Gouraud */
#define TOL_SMALL 8u                    /* pixels allowed to a row beyond its share */
#define TOL_STEP 1u                     /* 5-bit steps of a channel an interpolated colour may be away */
#define TOL_STEEP 64                    /* texels per pixel a texture coordinate may run per texel of step */
#define TOL_STEEP_MAX 64                /* the largest step, in texels, a steep polygon is given: a quarter of a coordinate's range */
#define TOL_PAIR_STEP 2                 /* the largest step of a quad whose triangles get a move each: at most 25 moves, 600 pairs */
#define TOL_PROBE 64                    /* --show-far: how far a move is looked for, to say what a far pixel would need */

#define MAX_POLY_WORDS 12u              /* the longest polygon command (3Ch..3Fh) */

typedef struct {
    u32 prims;          /* commands of this code */
    u32 prims_differ;   /* of them, with at least one differing pixel */
    uint64_t touched;   /* pixels the software GPU changed */
    uint64_t differ;    /* pixels that differ afterwards */
    uint64_t mask;      /* of them, pixels whose mask bit differs */
    uint64_t far;       /* of them, pixels that are not near (the file comment) */
    uint64_t steep;     /* of them, pixels of a steep polygon (information: they are judged like the others) */
    uint64_t tested;    /* of them, pixels that got a verdict (all of them, or the run is outside) */
    u32 max_step;       /* the largest difference of one 5-bit channel */
} Row;

static Row rows[256];
static u16 prev[VRAM_WORDS], cur[VRAM_WORDS], patch[VRAM_WORDS], fin[VRAM_WORDS];
static u32 diff_at[VRAM_WORDS];             /* the differing pixels of the command being compared, as VRAM indices */
static u8 diff_near[VRAM_WORDS];             /* 1: near under the move diff_du, diff_dv (0, 0: as drawn) */
static s8 diff_du[VRAM_WORDS], diff_dv[VRAM_WORDS];
static u8 diff_tested[VRAM_WORDS];           /* 1: the pixel got its verdict */
static u8 covered[VRAM_WORDS];               /* by VRAM index: 1 where the polygon being compared covers the pixel */
static u16 cover0[VRAM_WORDS];
static u32 xfer[3 + VRAM_WORDS / 2 + 1];    /* one GP0(A0h) of up to the whole VRAM */

/* --wrong-pixel: the command code whose first picture gets one wrong pixel (NO_CODE: none), and whether it has it */
#define NO_CODE 0x100u
static u32 wrong_code = NO_CODE;
static int wrong_done;

/* --wrong-steep: which wrong pixel the first steep polygon gets (STEEP_NONE: none) */
enum { STEEP_NONE, STEEP_FAR, STEEP_BESIDE, STEEP_MASK };
static int wrong_steep = STEEP_NONE;

/* --show-far: how many far pixels are still to be named, and the scene being played (from 1) */
static u32 show_far;
static int no_pairs;        /* the direct test's planted fault `pairs` (tests/vk_prim.c): a quad's triangles get no moves of their own */
static s32 step_floor[2];   /* its faults `steep` and `steepv`: a polygon's step in u, in v is at least this (0: as its rate gives it) */
static s32 pair_step;       /* its fault `pair1`: the largest step of a quad that gets pairs (0: TOL_PAIR_STEP) */
static u32 scene_no;

/* the four bytes of a little-endian word of the scene file */
static u32 le32(const u8 p[4]) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

static int is_draw(u32 cmd) {
    return cmd == 0x02 || (cmd >= 0x20 && cmd <= 0x9F);
}

/* an interpolated class: a polygon with Gouraud colours or a texture */
static int is_interpolated(u32 cmd) {
    return cmd >= 0x20 && cmd <= 0x3F && (cmd & 0x14u) != 0;
}

static void class_name(u32 cmd, char *out, size_t n) {
    static const char *const sizes[4] = {"w x h", "1 x 1", "8 x 8", "16 x 16"};

    if (cmd == 0x02) {
        snprintf(out, n, "fill");
    } else if (cmd == 0xA0) {
        snprintf(out, n, "upload");
    } else if (cmd >= 0x20 && cmd <= 0x3F) {
        snprintf(out, n, "%s %s%s%s", (cmd & 0x08u) ? "quad" : "triangle", (cmd & 0x10u) ? "Gouraud" : "flat",
                 (cmd & 0x04u) ? ((cmd & 0x01u) ? ", raw texture" : ", texture") : "", (cmd & 0x02u) ? ", semi-transparent" : "");
    } else if (cmd >= 0x40 && cmd <= 0x5F) {
        snprintf(out, n, "%s%s%s", (cmd & 0x08u) ? "polyline" : "line", (cmd & 0x10u) ? " Gouraud" : "",
                 (cmd & 0x02u) ? ", semi-transparent" : "");
    } else if (cmd >= 0x60 && cmd <= 0x7F) {
        snprintf(out, n, "rectangle %s%s%s", sizes[(cmd >> 3) & 3u],
                 (cmd & 0x04u) ? ((cmd & 0x01u) ? ", raw texture" : ", texture") : "", (cmd & 0x02u) ? ", semi-transparent" : "");
    } else {
        snprintf(out, n, "VRAM copy");
    }
}

/* The negative control's wrong pixel: the lowest red bit of the first pixel the command just changed, on the Vulkan side only.
 * 0 (also when the command changed no pixel: the next one of its code is tried), or -1 when the Vulkan side failed. */
static int spoil_pixel(void) {
    const u16 *soft = gpu_soft_vram();
    size_t i;

    for (i = 0; i < VRAM_WORDS && soft[i] == prev[i]; i++) {
    }
    if (i < VRAM_WORDS) {
        u16 wrong = soft[i] ^ 1u;
        u32 x = (u32)(i % VRAM_W), y = (u32)(i / VRAM_W);

        if (!gpu_vk_write_vram(x, y, 1, 1, &wrong)) {
            return -1;
        }
        printf("pc_gpuvkcmp: negative control: one wrong pixel at %u,%u after a %02Xh command\n", (unsigned)x, (unsigned)y,
               (unsigned)wrong_code);
        wrong_done = 1;
    }
    return 0;
}

static void soft_restore(const u16 *img, const GpuSoftEnv *env);

/* Fills `covered` for the polygon `words` (code `cmd`) drawn from the picture `prev` under `env`: the software GPU draws
 * its vertices as a flat opaque polygon in black and in white with the mask settings off, and a pixel is covered when the
 * two pictures differ there (so the draw area, the offset and the size limit count as they do for the polygon itself).
 * The software VRAM is left as it was found. 0 when the command is too short or too long to be a polygon: nothing covered. */
static int coverage(u32 cmd, const u32 *words, u32 count, const GpuSoftEnv *env) {
    const u16 *soft = gpu_soft_vram();
    u32 tex = (cmd >> 2) & 1u, gouraud = (cmd >> 4) & 1u, nv = (cmd & 0x08u) ? 4u : 3u, mask_off = 0xE6000000u, pass, v;
    size_t i;

    memset(covered, 0, sizeof(covered));
    if (count > MAX_POLY_WORDS || count < 1 + nv * (1 + tex) + (nv - 1) * gouraud) {
        return 0;
    }
    memcpy(fin, soft, sizeof(fin));
    for (pass = 0; pass < 2; pass++) {
        u32 w[5], idx = 1;

        w[0] = ((cmd & 0x08u) ? 0x28000000u : 0x20000000u) | (pass != 0 ? 0x00FFFFFFu : 0u);    /* white: a colour, 8 bits a channel */
        for (v = 0; v < nv; v++) {
            idx += v > 0 && gouraud;    /* past the vertex's colour word */
            w[1 + v] = words[idx];
            idx += 1 + tex;             /* past its position word and its texture word */
        }
        soft_restore(prev, env);
        (void)gpu_soft_gp0(&mask_off, 1);
        (void)gpu_soft_gp0(w, 1 + nv);
        (void)gpu_soft_gp0(&env->e[5], 1);
        if (pass == 0) {
            memcpy(cover0, soft, sizeof(cover0));
        }
    }
    for (i = 0; i < VRAM_WORDS; i++) {
        covered[i] = cover0[i] != soft[i];
    }
    soft_restore(fin, env);
    return 1;
}

/* The steep negative control's wrong pixel (the file comment, `--wrong-steep`), on the Vulkan side only, after the steep
 * command `words` of code `cmd` that the software GPU just drew under `env`. 0 (also when the command changed no pixel, or
 * has no pixel beside it: the next steep one is tried), or -1 when the Vulkan side failed. */
static int spoil_steep(u32 cmd, const u32 *words, u32 count, const GpuSoftEnv *env) {
    static const char *const kinds[] = {"", "a far colour on a pixel it drew", "the pixel beside it", "the mask bit of a pixel it drew"};
    const u16 *soft = gpu_soft_vram();
    size_t i;
    u32 x, y;
    u16 wrong;

    if (wrong_steep == STEEP_BESIDE) {
        (void)coverage(cmd, words, count, env);
        for (i = 0; i < VRAM_WORDS && !covered[i]; i++) {
        }
        if (i == VRAM_WORDS || i % VRAM_W == 0) {
            return 0;
        }
        i--;                    /* left of the first covered pixel in reading order: not covered */
        wrong = soft[i] ^ 1u;
    } else {
        for (i = 0; i < VRAM_WORDS && soft[i] == prev[i]; i++) {
        }
        if (i == VRAM_WORDS) {
            return 0;
        }
        wrong = soft[i] ^ (wrong_steep == STEEP_MASK ? 0x8000u : 0x4210u);
    }
    x = (u32)(i % VRAM_W);
    y = (u32)(i / VRAM_W);
    if (!gpu_vk_write_vram(x, y, 1, 1, &wrong)) {
        return -1;
    }
    printf("pc_gpuvkcmp: negative control: %s, at %u,%u after a steep %02Xh command\n", kinds[wrong_steep], (unsigned)x,
           (unsigned)y, (unsigned)cmd);
    wrong_done = 1;
    return 0;
}

/* 1 when the two pixels have the same mask bit and no 5-bit channel is more than `tol` steps away */
static int near_px(u32 a, u32 b, u32 tol) {
    u32 k;

    if (((a ^ b) & 0x8000u) != 0) {
        return 0;
    }
    for (k = 0; k < 15; k += 5) {
        u32 ca = (a >> k) & 31u, cb = (b >> k) & 31u;

        if ((ca > cb ? ca - cb : cb - ca) > tol) {
            return 0;
        }
    }
    return 1;
}

/* the signed 11-bit coordinate in the low bits of v */
static s32 coord11(u32 v) {
    return (s32)((v & 0x7FFu) ^ 0x400u) - 0x400;
}

/* The rates of the two texture coordinates of the textured polygon `words` (code `cmd`), in whole texels per pixel:
 * rate[0] the larger of |du/dx| and |du/dy|, rate[1] of |dv/dx| and |dv/dy|, over its triangles (a quad: 0-1-2 and
 * 1-2-3), from the plane through the vertices; a triangle without area draws nothing and counts as 0. */
static void tex_rates(u32 cmd, const u32 *words, u32 count, int64_t rate[2]) {
    u32 gouraud = (cmd >> 4) & 1u, nv = (cmd & 0x08u) ? 4u : 3u, idx = 1, v, t;
    s32 x[4], y[4], a[2][4];

    rate[0] = rate[1] = 0;
    if (count < 1 + nv * (2 + gouraud) - gouraud) {
        return;
    }
    for (v = 0; v < nv; v++) {
        idx += (v > 0 && gouraud) + 1u;     /* past the vertex's colour word and its position word */
        x[v] = coord11(words[idx - 1]);
        y[v] = coord11(words[idx - 1] >> 16);
        a[0][v] = (s32)(words[idx] & 0xFFu);
        a[1][v] = (s32)((words[idx] >> 8) & 0xFFu);
        idx++;
    }
    for (t = 0; t + 3 <= nv; t++) {
        int64_t x1 = x[t + 1] - x[t], y1 = y[t + 1] - y[t], x2 = x[t + 2] - x[t], y2 = y[t + 2] - y[t];
        int64_t area = x1 * y2 - y1 * x2;
        u32 k;

        if (area == 0) {
            continue;
        }
        area = area < 0 ? -area : area;
        for (k = 0; k < 2; k++) {
            int64_t a1 = a[k][t + 1] - a[k][t], a2 = a[k][t + 2] - a[k][t];
            int64_t gx = a1 * y2 - a2 * y1, gy = a2 * x1 - a1 * x2;

            gx = (gx < 0 ? -gx : gx) / area;
            gy = (gy < 0 ? -gy : gy) / area;
            rate[k] = gx > rate[k] ? gx : rate[k];
            rate[k] = gy > rate[k] ? gy : rate[k];
        }
    }
}

/* the step, in texels, a coordinate that runs `rate` texels per pixel is given (the file comment: S_u, S_v) */
static s32 tex_step(int64_t rate) {
    int64_t step = rate <= TOL_STEEP ? 1 : (rate + TOL_STEEP - 1) / TOL_STEEP;

    return (s32)(step > TOL_STEEP_MAX ? TOL_STEEP_MAX : step);
}

/* Makes the software GPU's VRAM equal `img`: one GP0(A0h) upload of the rectangle that differs, with the mask settings
 * off for its duration (`env`: the environment to return to; the upload changes nothing else of it). */
static void soft_restore(const u16 *img, const GpuSoftEnv *env) {
    const u16 *soft = gpu_soft_vram();
    u32 x, y, x0 = VRAM_W, y0 = VRAM_H, x1 = 0, y1 = 0, w, h, n = 0, mask_off = 0xE6000000u;

    for (y = 0; y < VRAM_H; y++) {
        const u16 *s = soft + (size_t)y * VRAM_W, *t = img + (size_t)y * VRAM_W;

        if (memcmp(s, t, VRAM_W * sizeof(u16)) == 0) {
            continue;
        }
        y0 = y < y0 ? y : y0;
        y1 = y;
        for (x = 0; x < VRAM_W; x++) {
            if (s[x] != t[x]) {
                x0 = x < x0 ? x : x0;
                x1 = x > x1 ? x : x1;
            }
        }
    }
    if (y0 == VRAM_H) {
        return;
    }
    w = x1 - x0 + 1;
    h = y1 - y0 + 1;
    xfer[0] = 0xA0000000u;
    xfer[1] = (y0 << 16) | x0;
    xfer[2] = (h << 16) | w;
    memset(xfer + 3, 0, ((size_t)w * h + 1) / 2 * sizeof(u32));
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++, n++) {
            xfer[3 + n / 2] |= (u32)img[(size_t)(y0 + y) * VRAM_W + x0 + x] << (16 * (n & 1u));
        }
    }
    (void)gpu_soft_gp0(&mask_off, 1);
    (void)gpu_soft_gp0(xfer, 3 + (n + 1) / 2);
    (void)gpu_soft_gp0(&env->e[5], 1);
}

/* the move that made the differing pixel i near lies beyond the step: far all the same */
#define FAR_MOVE(i, step) (diff_du[i] > (step)[0] || -diff_du[i] > (step)[0] || diff_dv[i] > (step)[1] || -diff_dv[i] > (step)[1])

/* Gives every differing pixel diff_at[0..n) of the interpolated polygon `words` (code `cmd`, drawn from the
 * picture `prev` under `env`) its verdict, and returns how many are far (the file comment). `cur` is the Vulkan picture,
 * step[0] and step[1] the polygon's S_u and S_v. For a textured polygon the software GPU draws the command again with every
 * pixel's texel moved, nearest moves first, and is left as it was found. `reach` (at least the steps) is how far
 * the moves go: a pixel that is near only under a move beyond its step is far, and diff_du, diff_dv keep that move.
 * `covered` is the polygon's (coverage()): a pixel it does not cover is far and no move is tried for it. */
static uint64_t far_pixels(u32 cmd, const u32 *words, u32 count, const GpuSoftEnv *env, size_t n, const s32 step[2], s32 reach) {
    const u16 *soft = gpu_soft_vram();
    u32 tex = (cmd >> 2) & 1u, raw = cmd & 1u, gouraud = (cmd >> 4) & 1u, nv = (cmd & 0x08u) ? 4u : 3u;
    u32 tol = gouraud && !(tex && raw) ? TOL_STEP : 0u;
    s32 reach_u = reach > step[0] ? reach : step[0], reach_v = reach > step[1] ? reach : step[1];
    s32 rings = reach_u > reach_v ? reach_u : reach_v, ring, du, dv;
    uint64_t left = 0, nfar = 0;
    size_t i;

    for (i = 0; i < n; i++) {
        diff_near[i] = (u8)(covered[diff_at[i]] && near_px(soft[diff_at[i]], cur[diff_at[i]], tol));
        diff_du[i] = diff_dv[i] = 0;
        diff_tested[i] = 1;     /* outside: far; near as drawn; or far unless a move below says otherwise */
        left += covered[diff_at[i]] && !diff_near[i];
        nfar += !diff_near[i];
    }
    if (!tex || left == 0 || count > MAX_POLY_WORDS || count < 1 + nv * (2 + gouraud) - gouraud) {
        return nfar;
    }
    nfar = 0;
    memcpy(fin, soft, sizeof(fin));
    for (ring = 1; ring <= rings && left != 0; ring++) {
        for (dv = -ring; dv <= ring && left != 0; dv++) {
            for (du = -ring; du <= ring && left != 0; du++) {
                if ((du != -ring && du != ring && dv != -ring && dv != ring) || du < -reach_u || du > reach_u || dv < -reach_v ||
                    dv > reach_v) {
                    continue;
                }
                /* the texel (du, dv) away at every pixel (gpu_soft_set_texel_move), not the command with its vertices' coordinates
                 * moved: one at 0 or 255 cannot move outward, and the texture is then stretched, not moved */
                soft_restore(prev, env);
                gpu_soft_set_texel_move(du, dv);
                (void)gpu_soft_gp0(words, count);
                gpu_soft_set_texel_move(0, 0);
                for (i = 0; i < n; i++) {
                    if (!diff_near[i] && covered[diff_at[i]] && near_px(soft[diff_at[i]], cur[diff_at[i]], tol)) {
                        diff_near[i] = 1;
                        diff_du[i] = (s8)du;
                        diff_dv[i] = (s8)dv;
                        left--;
                    }
                }
            }
        }
    }
    /* A quad whose steps are at most TOL_PAIR_STEP: each triangle with a move of its own (the file comment), every pair of two
     * different moves within the steps, for the pixels no single move made near. A steeper quad gets none: its pairs would be
     * thousands of pictures. (Sub-city 1's 2Eh of frame 5916 has a u step of 2: one triangle runs 66 texels a pixel.) */
    if (nv == 4 && step[0] <= (pair_step != 0 ? pair_step : TOL_PAIR_STEP) && step[1] <= (pair_step != 0 ? pair_step : TOL_PAIR_STEP) &&
        !no_pairs) {
        size_t todo = 0;
        s32 nu = 2 * step[0] + 1, moves = nu * (2 * step[1] + 1), m1, m2;

        for (i = 0; i < n; i++) {
            todo += covered[diff_at[i]] && (!diff_near[i] || FAR_MOVE(i, step));
        }
        for (m1 = 0; m1 < moves && todo != 0; m1++) {
            for (m2 = 0; m2 < moves && todo != 0; m2++) {
                if (m1 == m2) {
                    continue;
                }
                soft_restore(prev, env);
                gpu_soft_set_texel_move(m1 % nu - step[0], m1 / nu - step[1]);
                gpu_soft_set_texel_move_second(m2 % nu - step[0], m2 / nu - step[1]);
                (void)gpu_soft_gp0(words, count);
                gpu_soft_set_texel_move(0, 0);
                for (i = 0; i < n; i++) {
                    if (covered[diff_at[i]] && (!diff_near[i] || FAR_MOVE(i, step)) && near_px(soft[diff_at[i]], cur[diff_at[i]], tol)) {
                        diff_near[i] = 1;
                        diff_du[i] = (s8)(m1 % nu - step[0]);       /* the first triangle's */
                        diff_dv[i] = (s8)(m1 / nu - step[1]);
                        todo--;
                    }
                }
            }
        }
    }
    soft_restore(fin, env);
    for (i = 0; i < n; i++) {
        s32 au = diff_du[i] < 0 ? -diff_du[i] : diff_du[i], av = diff_dv[i] < 0 ? -diff_dv[i] : diff_dv[i];

        nfar += !diff_near[i] || au > step[0] || av > step[1];
    }
    return nfar;
}

/* Compares the two VRAMs after a command of code `cmd`, adds the result to its row and puts the Vulkan VRAM back in step.
 * `words` (NULL for an upload) and `env` are the command and the environment it arrived in, for the texel-distance test.
 * 0, or -1 when the Vulkan side failed. */
static int compare(u32 cmd, const u32 *words, u32 count, const GpuSoftEnv *env) {
    Row *row = &rows[cmd & 0xFFu];
    const u16 *soft = gpu_soft_vram();
    u32 x, y, x0 = VRAM_W, y0 = VRAM_H, x1 = 0, y1 = 0;
    size_t differ = 0;
    int64_t rate[2] = {0, 0};
    s32 step[2] = {1, 1};
    int steep;

    if (is_interpolated(cmd) && (cmd & 0x04u) != 0 && words != NULL) {
        tex_rates(cmd, words, count, rate);
        step[0] = tex_step(rate[0]);
        step[1] = tex_step(rate[1]);
        step[0] = step[0] < step_floor[0] ? step_floor[0] : step[0];
        step[1] = step[1] < step_floor[1] ? step_floor[1] : step[1];
    }
    steep = step[0] > 1 || step[1] > 1;
    if (cmd == wrong_code && !wrong_done && spoil_pixel() != 0) {
        return -1;
    }
    if (steep && wrong_steep != STEEP_NONE && !wrong_done && spoil_steep(cmd, words, count, env) != 0) {
        return -1;
    }
    if (!gpu_vk_read_vram(0, 0, VRAM_W, VRAM_H, cur)) {
        return -1;
    }
    row->prims++;
    for (y = 0; y < VRAM_H; y++) {
        const u16 *s = soft + (size_t)y * VRAM_W, *p = prev + (size_t)y * VRAM_W, *c = cur + (size_t)y * VRAM_W;

        if (memcmp(s, p, VRAM_W * sizeof(u16)) != 0) {
            for (x = 0; x < VRAM_W; x++) {
                row->touched += s[x] != p[x];
            }
        }
        if (memcmp(s, c, VRAM_W * sizeof(u16)) == 0) {
            continue;
        }
        for (x = 0; x < VRAM_W; x++) {
            u32 a = s[x], b = c[x], k;

            if (a == b) {
                continue;
            }
            diff_at[differ++] = y * VRAM_W + x;
            row->mask += ((a ^ b) & 0x8000u) != 0;
            for (k = 0; k < 15; k += 5) {
                u32 ca = (a >> k) & 31u, cb = (b >> k) & 31u, d = ca > cb ? ca - cb : cb - ca;

                if (d > row->max_step) {
                    row->max_step = d;
                }
            }
            x0 = x < x0 ? x : x0;
            x1 = x > x1 ? x : x1;
            y0 = y < y0 ? y : y0;
            y1 = y > y1 ? y : y1;
        }
    }
    if (differ != 0 && is_interpolated(cmd) && words != NULL) {
        uint64_t nfar; /* the software VRAM is the same after far_pixels */
        size_t i;

        memset(diff_tested, 0, differ);
        (void)coverage(cmd, words, count, env);
        nfar = far_pixels(cmd, words, count, env, differ, step, show_far != 0 ? TOL_PROBE : 0);
        row->far += nfar;
        row->steep += steep ? differ : 0;
        for (i = 0; i < differ; i++) {
            s32 au = diff_du[i] < 0 ? -diff_du[i] : diff_du[i], av = diff_dv[i] < 0 ? -diff_dv[i] : diff_dv[i];

            row->tested += diff_tested[i];
            if (show_far != 0 && (!diff_near[i] || au > step[0] || av > step[1])) {
                printf("pc_gpuvkcmp: far pixel: scene %u, a %02Xh command, x %u, y %u, software %04Xh, Vulkan %04Xh, texture rates %lld and "
                       "%lld, steps %d and %d, ",
                       (unsigned)scene_no, (unsigned)cmd, (unsigned)(diff_at[i] % VRAM_W), (unsigned)(diff_at[i] / VRAM_W),
                       (unsigned)soft[diff_at[i]], (unsigned)cur[diff_at[i]], (long long)rate[0], (long long)rate[1], (int)step[0],
                       (int)step[1]);
                if (!covered[diff_at[i]]) {
                    printf("outside the polygon\n");
                } else if (diff_near[i]) {
                    printf("near only under the move %d, %d\n", (int)diff_du[i], (int)diff_dv[i]);
                } else {
                    printf("near under no move within %d\n", TOL_PROBE);
                }
                show_far--;
            }
        }
    } else if (!is_interpolated(cmd)) {
        row->tested += differ;      /* an exact class: every differing pixel fails */
    }
    memcpy(prev, soft, sizeof(prev));
    if (differ != 0) {
        u32 w = x1 - x0 + 1, h = y1 - y0 + 1;

        row->prims_differ++;
        row->differ += differ;
        for (y = 0; y < h; y++) {
            memcpy(patch + (size_t)y * w, soft + (size_t)(y0 + y) * VRAM_W + x0, w * sizeof(u16));
        }
        if (!gpu_vk_write_vram(x0, y0, w, h, patch)) {
            return -1;
        }
    }
    return 0;
}

/* Extra exact checks for the synthetic fixtures. Game captures can have
 * fractional UV steps under E2, so their usual polygon tolerance applies. */
typedef struct {
    u32 reads, bad_reads, windows, bad_windows, skipped;
} SweepChecks;

static int play_command(const u32 *words, u32 count, SweepChecks *checks) {
    u32 cmd = words[0] >> 24;
    GpuSoftEnv env;
    uint64_t before = rows[cmd].differ;

    gpu_soft_env(&env);
    (void)gpu_soft_gp0(words, count);
    (void)gpu_vk_gp0(words, count);
    if (is_draw(cmd) && compare(cmd, words, count, &env) != 0) {
        return 3;
    }
    if (checks && (env.e[1] & 0xfffffu) && (cmd & 4u) &&
        ((cmd >= 0x20 && cmd < 0x40) || (cmd >= 0x60 && cmd < 0x80))) {
        checks->windows++;
        checks->bad_windows += rows[cmd].differ != before;
    }
    return 0;
}

static void play_read(u32 recorded, SweepChecks *checks) {
    u32 ref = gpu_soft_gpuread(), got = gpu_vk_gpuread();

    if (checks) {
        checks->reads++;
        checks->bad_reads += ref != got || ref != recorded;
    }
}

/* one scene's chunk stream (tools/pc/redux_vram.py: Scene.chunks) through both renderers */
static int play(const u32 *words, u32 n, SweepChecks *checks) {
    u32 at = 0;

    gpu_soft_reset();
    gpu_vk_reset();
    memset(prev, 0, sizeof(prev));
    while (at < n) {
        u32 hdr = words[at++];
        u32 kind = hdr >> 24, count = hdr & ((1u << 24) - 1u), i; /* the chunk count: not an ordering-table link */

        if (kind > KIND_META || count > n - at) {
            fprintf(stderr, "pc_gpuvkcmp: bad chunk header 0x%08x at word %u\n", (unsigned)hdr, (unsigned)(at - 1));
            return 2;
        }
        if (kind == KIND_GP0_CMD && count != 0) {
            if (play_command(words + at, count, checks)) {
                return 3;
            }
        } else if (kind == KIND_GP0_DATA && count != 0) {
            GpuSoftEnv env;

            gpu_soft_env(&env);
            (void)gpu_soft_gp0(words + at, count);
            (void)gpu_vk_gp0(words + at, count);
            if (!gpu_soft_xfer_pending() && compare(0xA0, NULL, 0, &env) != 0) {
                return 3;
            }
        } else if (kind == KIND_GP1) {
            for (i = 0; i < count; i++) {
                gpu_soft_gp1(words[at + i]);
                gpu_vk_gp1(words[at + i]);
            }
        } else if (kind == KIND_READ) {
            for (i = 0; i < count; i++) {
                play_read(words[at + i], checks);
            }
        }
        at += count;
    }
    return gpu_vk_error() ? 3 : 0;
}

static u8 *read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    u8 *data = NULL;
    long n;

    if (f == NULL) {
        return NULL;
    }
    if (fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) >= 0 && fseek(f, 0, SEEK_SET) == 0) {
        data = malloc((size_t)n + 1);
        if (data != NULL && fread(data, 1, (size_t)n, f) != (size_t)n) {
            free(data);
            data = NULL;
        }
        *size = (size_t)n;
    }
    fclose(f);
    return data;
}

/* every scene of a GPUSCN02 image, the file's bytes: "GPUSCN02", the scene count at 8, the scenes from 12 (the layout:
 * src/pc/gpusoft/playscenes.c). 0, 2 (bad file) or 3 (Vulkan failed). */
static int play_image(const u8 data[], size_t size, u32 *scenes, SweepChecks *checks) {
    size_t pos = 12;
    u32 count, s;

    if (size < 12 || memcmp(data, "GPUSCN02", 8) != 0) {
        fprintf(stderr, "pc_gpuvkcmp: not a GPUSCN02 scenes file\n");
        return 2;
    }
    count = le32(data + 8);
    for (s = 0; s < count; s++) {
        size_t nlen;
        u32 nwords, i;
        u32 *words;
        int r;

        if (pos + 2 > size) {
            break;
        }
        nlen = (size_t)data[pos] | ((size_t)data[pos + 1] << 8);
        pos += 2;
        if (pos + nlen + 8 > size) {
            break;
        }
        pos += nlen + 4;
        nwords = le32(data + pos);
        pos += 4;
        if ((size - pos) / 4 < nwords) {
            break;
        }
        words = malloc((size_t)(nwords != 0 ? nwords : 1) * sizeof(u32));
        if (words == NULL) {
            fprintf(stderr, "pc_gpuvkcmp: out of memory\n");
            return 2;
        }
        for (i = 0; i < nwords; i++) {
            words[i] = le32(data + pos + 4 * (size_t)i);
        }
        pos += 4 * (size_t)nwords;
        scene_no = s + 1;
        r = play(words, nwords, checks);
        if (checks) {
            GpuVkStats stats;

            gpu_vk_stats(&stats);
            checks->skipped += stats.skipped;
        }
        free(words);
        if (r != 0) {
            return r;
        }
    }
    if (s != count || pos != size) {
        fprintf(stderr, "pc_gpuvkcmp: truncated scenes file, or trailing bytes (scene %u of %u)\n", (unsigned)s, (unsigned)count);
        return 2;
    }
    *scenes = count;
    return 0;
}

/* the share of differing pixels an interpolated row may have, in permille of its touched pixels */
static u32 row_permille(u32 cmd) {
    return (cmd & 0x04u) == 0 ? TOL_GOURAUD_PERMILLE : (cmd & 0x10u) != 0 ? TOL_TEX_GOURAUD_PERMILLE : TOL_TEX_PERMILLE;
}

/* prints all drawing commands; returns 1 when a row is outside the tolerance (each interpolated row judged by itself) */
static int print_rows(void) {
    uint64_t exact_differ = 0, inter_touched = 0, inter_differ = 0, inter_far = 0, inter_steep = 0, untested = 0;
    u32 exact_prims = 0, inter_prims = 0, cmd, gouraud_step = 0;
    u32 rows_out = 0;
    int outside = 0;

    puts("V1-V6 (all drawing commands)");
    printf("  code  class                                          prims   differ     px touched      px differ   permille  step  "
           "mask px   far px  steep px  untested  verdict\n");
    for (cmd = 0; cmd < 256; cmd++) {
        const Row *r = &rows[cmd];
        const char *verdict = "";
        char name[64];

        if (r->prims == 0) {
            continue;
        }
        class_name(cmd, name, sizeof(name));
        if (is_interpolated(cmd)) {
            int out = r->far != 0 || r->tested != r->differ || r->differ * 1000u > r->touched * row_permille(cmd) + TOL_SMALL * 1000u;

            inter_prims += r->prims;
            inter_touched += r->touched;
            inter_differ += r->differ;
            inter_far += r->far;
            inter_steep += r->steep;
            rows_out += (u32)out;
            if ((cmd & 0x04u) == 0 && r->max_step > gouraud_step) {
                gouraud_step = r->max_step;
            }
            verdict = out ? "OUTSIDE" : "inside";
        } else {
            exact_prims += r->prims;
            exact_differ += r->differ;
            verdict = r->differ != 0 ? "OUTSIDE" : "exact";
        }
        untested += r->differ - r->tested;
        printf("  %02Xh   %-44s %7u  %7u  %13llu  %13llu  %9.2f  %4u  %7llu  %7llu  %8llu  ", (unsigned)cmd, name, (unsigned)r->prims,
               (unsigned)r->prims_differ, (unsigned long long)r->touched, (unsigned long long)r->differ,
               r->touched != 0 ? 1000.0 * (double)r->differ / (double)r->touched : 0.0, (unsigned)r->max_step,
               (unsigned long long)r->mask, (unsigned long long)r->far, (unsigned long long)r->steep);
        printf("%8llu  %s\n", (unsigned long long)(r->differ - r->tested), verdict);
        if (r->mask) {
            printf("  mask difference: %02Xh %s, %llu pixels, %s\n", (unsigned)cmd, name, (unsigned long long)r->mask, verdict);
        }
    }
    printf("  exact classes: %u commands, %llu differing pixels (tolerance 0)\n", (unsigned)exact_prims,
           (unsigned long long)exact_differ);
    printf("  interpolated classes: %u commands, %llu of %llu touched pixels differ = %.2f permille; %llu far pixels "
           "(tolerance 0), %llu on steep polygons (above %d texels per pixel: judged with a step of up to %d texels); largest Gouraud step %u (tolerance %u); %u row(s) outside (per row: Gouraud %u, textured %u, textured "
           "Gouraud %u permille, + %u pixels)\n",
           (unsigned)inter_prims, (unsigned long long)inter_differ, (unsigned long long)inter_touched,
           inter_touched != 0 ? 1000.0 * (double)inter_differ / (double)inter_touched : 0.0, (unsigned long long)inter_far,
           (unsigned long long)inter_steep, TOL_STEEP, TOL_STEEP_MAX,
           (unsigned)gouraud_step, (unsigned)TOL_STEP, (unsigned)rows_out, (unsigned)TOL_GOURAUD_PERMILLE, (unsigned)TOL_TEX_PERMILLE, (unsigned)TOL_TEX_GOURAUD_PERMILLE,
           (unsigned)TOL_SMALL);
    printf("  not tested: %llu differing pixels without a verdict (tolerance 0)\n", (unsigned long long)untested);
    outside = exact_differ != 0 || rows_out != 0 || untested != 0;
    return outside;
}


/* F4. Disjoint x ranges make each primitive observable even if a later one is correct.
 * Compare the entire native target and sample the physical display independently. */
static int flicker_wall(u32 scale) {
    static const u32 scene[] = {
        E3(0, 0), E4(1023, 511), E5(-100, 0),
        CMD(0x20, RGB(255, 255, 255)), XY(-1000, 100), XY(-960, 100), XY(-1000, 140),
        E5(0, 256),
        CMD(0x28, RGB(255, 255, 255)), XY(100, 760), XY(150, 760), XY(100, 780), XY(150, 780),
        CMD(0x40, RGB(255, 255, 255)), XY(400, 760), XY(400, 780),
        CMD(0x48, RGB(255, 255, 255)), XY(480, 760), XY(500, 760), XY(500, 780), TERM,
        CMD(0x20, RGB(255, 255, 255)), XY(600, 100), XY(640, 100), XY(600, 140)
    };
    const u32 count = sizeof(scene) / sizeof(scene[0]);
    static const u32 probes[][2] = {{950, 105}, {125, 300}, {400, 300}, {500, 300}, {605, 360}};

    for (int wrap = 1; wrap >= 0; wrap--) {
        gpu_soft_set_offset_wrap(wrap);
        gpu_soft_reset();
        gpu_vk_reset();
        if (gpu_soft_gp0(scene, count) != 9 || gpu_vk_gp0(scene, count) != 9 ||
            !gpu_vk_read_vram(0, 0, VRAM_W, VRAM_H, cur)) {
            fprintf(stderr, "flicker: incomplete scene or readback\n");
            return 1;
        }
        for (u32 i = 0; i < VRAM_WORDS; i++) {
            if (cur[i] != gpu_soft_vram()[i]) {
                fprintf(stderr, "flicker: scale %u wrap %d mismatch at %u,%u\n", scale, wrap, i % VRAM_W, i / VRAM_W);
                return 1;
            }
        }
        for (u32 i = 0; i < sizeof(probes) / sizeof(probes[0]); i++) {
            u32 x = probes[i][0], y = probes[i][1];
            u16 pixel;
            if (!gpu_vk_read_display(x * scale + scale / 2, y * scale + scale / 2, 1, 1, &pixel) ||
                pixel != cur[y * VRAM_W + x] || (pixel != 0) != (wrap || i == 4)) {
                fprintf(stderr, "flicker: scale %u wrap %d bad display probe %u,%u\n", scale, wrap, x, y);
                return 1;
            }
        }
        printf("flicker: scale %u wrap %d exact native VRAM, five display probes OK\n", scale, wrap);
    }
    gpu_soft_set_offset_wrap(1);
    return 0;
}

int main(int argc, char **argv) {
    const char *file = NULL, *device = NULL;
    u32 scale = 1, scenes = 0;
    int strict = 0, i, r, outside;
    char err[512];
    size_t size = 0;
    u8 *data;
    GpuVkStats st;

    if (argc == 2 && strcmp(argv[1], "--flicker") == 0) {
        for (scale = 1; scale <= 4; scale *= 4) {
            if (gpu_vk_init(scale, NULL, err, sizeof(err)) != 0) {
                fprintf(stderr, "flicker: %s\n", err);
                return 3;
            }
            r = flicker_wall(scale);
            gpu_vk_shutdown();
            if (r) return r;
        }
        return 0;
    }
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--strict") == 0) {
            strict = 1;
        } else if (strcmp(argv[i], "--scale") == 0 && i + 1 < argc) {
            scale = (u32)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--device") == 0 && i + 1 < argc) {
            device = argv[++i];
        } else if (strcmp(argv[i], "--show-far") == 0 && i + 1 < argc) {
            show_far = (u32)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--wrong-pixel") == 0 && i + 1 < argc) {
            wrong_code = (u32)strtoul(argv[++i], NULL, 16);
            if (wrong_code >= NO_CODE || !(is_draw(wrong_code) || wrong_code == 0xA0) || is_interpolated(wrong_code)) {
                fprintf(stderr, "pc_gpuvkcmp: --wrong-pixel: %s is not the code of an exact class\n", argv[i]);
                return 2;
            }
        } else if (strcmp(argv[i], "--wrong-steep") == 0 && i + 1 < argc) {
            i++;
            wrong_steep = strcmp(argv[i], "far") == 0 ? STEEP_FAR : strcmp(argv[i], "beside") == 0 ? STEEP_BESIDE :
                          strcmp(argv[i], "mask") == 0 ? STEEP_MASK : STEEP_NONE;
            if (wrong_steep == STEEP_NONE) {
                fprintf(stderr, "pc_gpuvkcmp: --wrong-steep: %s is not far, beside or mask\n", argv[i]);
                return 2;
            }
        } else if (argv[i][0] != '-' && file == NULL) {
            file = argv[i];
        } else {
            file = NULL;
            break;
        }
    }
    if (file == NULL || (wrong_code != NO_CODE && wrong_steep != STEEP_NONE)) {
        fprintf(stderr, "usage: pc_gpuvkcmp [--scale N] [--device NAME] [--strict] [--wrong-pixel CODE] [--wrong-steep KIND] [--show-far N] FILE\n");
        return 2;
    }
    data = read_file(file, &size);
    if (data == NULL) {
        fprintf(stderr, "pc_gpuvkcmp: cannot read %s\n", file);
        return 2;
    }
    if (gpu_vk_init(scale, device, err, sizeof(err)) != 0) {
        fprintf(stderr, "pc_gpuvkcmp: the Vulkan renderer did not start: %s\n", err);
        free(data);
        return 3;
    }
    printf("pc_gpuvkcmp: device \"%s\"%s, VRAM scale %u (%u x %u)\n", gpu_vk_device_name(),
           gpu_vk_device_is_cpu() ? " (a software driver)" : "", (unsigned)scale, (unsigned)(VRAM_W * scale), (unsigned)(VRAM_H * scale));
    r = play_image(data, size, &scenes, NULL);
    free(data);
    if (r == 3 || gpu_vk_error() != NULL) {
        fprintf(stderr, "pc_gpuvkcmp: Vulkan failed: %s\n", gpu_vk_error() != NULL ? gpu_vk_error() : "a readback was refused");
        gpu_vk_shutdown();
        return 3;
    }
    gpu_vk_stats(&st);
    gpu_vk_shutdown();
    if (r != 0) {
        return r;
    }
    if (wrong_code != NO_CODE && !wrong_done) {
        fprintf(stderr, "pc_gpuvkcmp: --wrong-pixel: no %02Xh command changed a pixel\n", (unsigned)wrong_code);
        return 2;
    }
    if (wrong_steep != STEEP_NONE && !wrong_done) {
        fprintf(stderr, "pc_gpuvkcmp: --wrong-steep: no steep polygon changed a pixel\n");
        return 2;
    }
    printf("pc_gpuvkcmp: %u scene(s) of %s\n", (unsigned)scenes, file);
    outside = print_rows();
    printf("pc_gpuvkcmp: %s the tolerance%s\n", outside ? "OUTSIDE" : "inside", scale != 1 ? " (meant for scale 1)" : "");
    return strict && outside ? 1 : 0;
}
