/* pc_gpuvkcmp: the comparison harness of the 2.0 Vulkan renderer (docs/design-2.0/renderer-plan.md, "Comparison harness").
 *
 *     pc_gpuvkcmp [--scale N] [--device NAME] [--strict] [--wrong-pixel CODE] [--show-far N] FILE
 *
 * FILE is a `GPUSCN02` scene file: a capture of the game's GPU input (`pc_game --dump-gpu-at`, src/pc/gpu/gpucap.h) or the
 * synthetic scenes of `pc_gpusoft --export-scenes`. Every word of it goes to both renderers, the software GPU (gpu_soft, the
 * reference) and the Vulkan GPU (gpu_vk). After each command that draws (a fill, a polygon, a line, a rectangle, a VRAM copy,
 * the last word of an upload) the two VRAMs are compared at PS1 resolution, the differences are added to the row of that
 * command's code, and the pixels that differ are then written into the Vulkan VRAM from the software one, so every primitive
 * is measured from the same starting picture and one wrong primitive cannot spoil the rows of the next ones.
 *
 * A primitive is "in scope" when gpu_vk claims to draw it as the PS1 does (gpu_vk.h): not dithered, no texture window, no
 * line, no VRAM copy; the others are listed apart (what the later tasks of the plan must bring to zero) and never fail a run.
 * The rows are of two kinds, and so is the tolerance (the reasons and the measured numbers: renderer-plan.md, "Tolerance"):
 *   exact         fills, uploads, flat untextured polygons and every rectangle, semi-transparent or not, with or without the
 *                 mask test: no pixel may differ;
 *   interpolated  Gouraud and textured polygons: the device interpolates colours and texture coordinates with its own
 *                 arithmetic, the software GPU with the fixed-point rules measured on PCSX-Redux. Each such row (one command
 *                 code) is judged by itself, in two ways. Every differing pixel must be NEAR: the mask bit equal and, for an
 *                 untextured polygon, each 5-bit channel at most TOL_STEP away; for a textured one, equal (a Gouraud
 *                 modulated one: within TOL_STEP) to the pixel the software GPU draws when every texture coordinate of
 *                 the command is moved by -1, 0 or +1 (the texel-distance test: the command is drawn again eight times;
 *                 a coordinate at 0 or 255 stays there). A pixel that is not near is FAR, and no row may hold one, with
 *                 one exception: a textured polygon whose texture runs faster than TOL_STEEP texels per pixel (in x or
 *                 in y, u or v, from its vertices) is STEEP: there the smallest difference of position is more than a
 *                 texel, so its differing pixels are counted in their own column and are not asked to be near. And
 *                 the share of differing pixels, steep ones included, is limited per kind of row (TOL_*_PERMILLE of the
 *                 pixels the row touched, plus TOL_SMALL pixels for a row of few pixels).
 * `--strict` makes the tolerance the exit status: 0 inside, 1 outside. Without it the table is a report and the status is 0.
 * 2: usage or a bad file; 3: Vulkan could not start (no loader, no device: the message says which).
 *
 * `--wrong-pixel CODE` is the negative control: after the first in-scope command of the exact class CODE (hexadecimal, `20`)
 * that changes a pixel, one bit of one such pixel is flipped in the Vulkan VRAM, before the comparison reads it. A
 * comparison that works then counts exactly one differing pixel more, and `--strict` ends with 1. No such command: 2.
 *
 * `--show-far N` names the first N far pixels (scene number, command code, x, y, the command's fastest texture rate): for
 * the synthetic scenes, to find what a far pixel belongs to.
 *
 * It prints counts and, on request, positions, never pixels; a capture's VRAM (game data) is read and never written anywhere. */
#include "gpu_soft.h"
#include "gpu_vk.h"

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
#define TOL_STEEP 64                    /* texels per pixel above which a textured polygon is steep */

#define MAX_POLY_WORDS 12u              /* the longest polygon command (3Ch..3Fh) */

typedef struct {
    u32 prims;          /* commands of this code */
    u32 prims_differ;   /* of them, with at least one differing pixel */
    uint64_t touched;   /* pixels the software GPU changed */
    uint64_t differ;    /* pixels that differ afterwards */
    uint64_t mask;      /* of them, pixels whose mask bit differs */
    uint64_t far;       /* of them, pixels that are not near (the file comment); counted in scope only */
    uint64_t steep;     /* of them, pixels of a steep polygon (not tested for near); counted in scope only */
    u32 max_step;       /* the largest difference of one 5-bit channel */
} Row;

/* rows[0]: in scope, rows[1]: out of scope; by command code */
static Row rows[2][256];
static u16 prev[VRAM_WORDS], cur[VRAM_WORDS], patch[VRAM_WORDS], fin[VRAM_WORDS];
static u32 diff_at[VRAM_WORDS];             /* the differing pixels of the command being compared, as VRAM indices */
static u8 diff_near[VRAM_WORDS];
static u32 xfer[3 + VRAM_WORDS / 2 + 1];    /* one GP0(A0h) of up to the whole VRAM */

/* --wrong-pixel: the command code whose first picture gets one wrong pixel (NO_CODE: none), and whether it has it */
#define NO_CODE 0x100u
static u32 wrong_code = NO_CODE;
static int wrong_done;

/* --show-far: how many far pixels are still to be named, and the scene being played (from 1) */
static u32 show_far;
static u32 scene_no;

/* the four bytes of a little-endian word of the scene file */
static u32 le32(const u8 p[4]) {
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

static int is_draw(u32 cmd) {
    return cmd == 0x02 || (cmd >= 0x20 && cmd <= 0x9F);
}

/* 1 when gpu_vk claims this command (gpu_vk.h, "What it draws today") under the environment `env` it arrives in */
static int in_scope(u32 cmd, const GpuSoftEnv *env) {
    u32 dither = (env->e[0] >> 9) & 1u, window = env->e[1] & 0xFFFFFu;
    u32 tex = (cmd >> 2) & 1u, raw = cmd & 1u, gouraud = (cmd >> 4) & 1u;

    if (cmd == 0x02) {
        return 1;
    }
    if (cmd == 0xA0) {
        return 1;
    }
    if (cmd >= 0x20 && cmd <= 0x3F) {
        return !(dither && (gouraud || (tex && !raw))) && !(tex && window != 0);
    }
    if (cmd >= 0x60 && cmd <= 0x7F) {
        return !(tex && window != 0);
    }
    return 0;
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

/* The fastest rate of a texture coordinate of the textured polygon `words` (code `cmd`), in whole texels per pixel: the
 * largest of |du/dx|, |du/dy|, |dv/dx|, |dv/dy| over its triangles (a quad: 0-1-2 and 1-2-3), from the plane through the
 * vertices; a triangle without area draws nothing and counts as 0. */
static int64_t tex_rate(u32 cmd, const u32 *words, u32 count) {
    u32 gouraud = (cmd >> 4) & 1u, nv = (cmd & 0x08u) ? 4u : 3u, idx = 1, v, t;
    s32 x[4], y[4], a[2][4];
    int64_t rate = 0;

    if (count < 1 + nv * (2 + gouraud) - gouraud) {
        return 0;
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
            rate = gx > rate ? gx : rate;
            rate = gy > rate ? gy : rate;
        }
    }
    return rate;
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

/* The differing pixels diff_at[0..n) of the in-scope interpolated polygon `words` (code `cmd`, drawn from the picture
 * `prev` under `env`) that are not near (the file comment). `cur` is the Vulkan picture. For a textured polygon the
 * software GPU draws the command again with its texture coordinates moved, and is left as it was found. */
static uint64_t far_pixels(u32 cmd, const u32 *words, u32 count, const GpuSoftEnv *env, size_t n) {
    const u16 *soft = gpu_soft_vram();
    u32 tex = (cmd >> 2) & 1u, raw = cmd & 1u, gouraud = (cmd >> 4) & 1u, nv = (cmd & 0x08u) ? 4u : 3u;
    u32 tol = gouraud && !(tex && raw) ? TOL_STEP : 0u;
    uint64_t left = 0;
    size_t i;
    int du, dv;

    for (i = 0; i < n; i++) {
        diff_near[i] = (u8)near_px(soft[diff_at[i]], cur[diff_at[i]], tol);
        left += !diff_near[i];
    }
    if (!tex || left == 0 || count > MAX_POLY_WORDS || count < 1 + nv * (2 + gouraud) - gouraud) {
        return left;
    }
    memcpy(fin, soft, sizeof(fin));
    for (dv = -1; dv <= 1 && left != 0; dv++) {
        for (du = -1; du <= 1 && left != 0; du++) {
            u32 w[MAX_POLY_WORDS], idx = 1, v;

            if (du == 0 && dv == 0) {
                continue;
            }
            memcpy(w, words, count * sizeof(u32));
            for (v = 0; v < nv; v++) {
                s32 tu, tv;

                idx += (v > 0 && gouraud) + 1u;     /* past the vertex's colour word and its position word */
                tu = (s32)(w[idx] & 0xFFu) + du;
                tv = (s32)((w[idx] >> 8) & 0xFFu) + dv;
                tu = tu < 0 ? 0 : tu > 255 ? 255 : tu;
                tv = tv < 0 ? 0 : tv > 255 ? 255 : tv;
                w[idx] = (w[idx] & ~0xFFFFu) | (u32)tu | ((u32)tv << 8);
                idx++;
            }
            soft_restore(prev, env);
            (void)gpu_soft_gp0(w, count);
            for (i = 0; i < n; i++) {
                if (!diff_near[i] && near_px(soft[diff_at[i]], cur[diff_at[i]], tol)) {
                    diff_near[i] = 1;
                    left--;
                }
            }
        }
    }
    soft_restore(fin, env);
    return left;
}

/* Compares the two VRAMs after a command of code `cmd`, adds the result to its row and puts the Vulkan VRAM back in step.
 * `words` (NULL for an upload) and `env` are the command and the environment it arrived in, for the texel-distance test.
 * 0, or -1 when the Vulkan side failed. */
static int compare(u32 cmd, int scope, const u32 *words, u32 count, const GpuSoftEnv *env) {
    Row *row = &rows[scope ? 0 : 1][cmd & 0xFFu];
    const u16 *soft = gpu_soft_vram();
    u32 x, y, x0 = VRAM_W, y0 = VRAM_H, x1 = 0, y1 = 0;
    size_t differ = 0;

    if (scope && cmd == wrong_code && !wrong_done && spoil_pixel() != 0) {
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
    if (differ != 0 && scope && is_interpolated(cmd) && words != NULL) {
        int64_t rate = (cmd & 0x04u) != 0 ? tex_rate(cmd, words, count) : 0;

        if (rate > TOL_STEEP) {
            row->steep += differ;
        } else {
            uint64_t nfar = far_pixels(cmd, words, count, env, differ); /* the software VRAM is the same afterwards */
            size_t i;

            row->far += nfar;
            for (i = 0; i < differ && nfar != 0 && show_far != 0; i++) {
                if (!diff_near[i]) {
                    printf("pc_gpuvkcmp: far pixel: scene %u, a %02Xh command, x %u, y %u, texture rate %lld\n", (unsigned)scene_no,
                           (unsigned)cmd, (unsigned)(diff_at[i] % VRAM_W), (unsigned)(diff_at[i] / VRAM_W), (long long)rate);
                    show_far--;
                }
            }
        }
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

/* one scene's chunk stream (tools/pc/redux_vram.py: Scene.chunks) through both renderers */
static int play(const u32 *words, u32 n) {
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
            u32 cmd = words[at] >> 24;
            GpuSoftEnv env;
            int scope;

            gpu_soft_env(&env);
            scope = in_scope(cmd, &env);
            (void)gpu_soft_gp0(words + at, count);
            (void)gpu_vk_gp0(words + at, count);
            if (is_draw(cmd) && compare(cmd, scope, words + at, count, &env) != 0) {
                return 3;
            }
        } else if (kind == KIND_GP0_DATA && count != 0) {
            GpuSoftEnv env;

            gpu_soft_env(&env);
            (void)gpu_soft_gp0(words + at, count);
            (void)gpu_vk_gp0(words + at, count);
            if (!gpu_soft_xfer_pending() && compare(0xA0, in_scope(0xA0, &env), NULL, 0, &env) != 0) {
                return 3;
            }
        } else if (kind == KIND_GP1) {
            for (i = 0; i < count; i++) {
                gpu_soft_gp1(words[at + i]);
                gpu_vk_gp1(words[at + i]);
            }
        } else if (kind == KIND_READ) {
            for (i = 0; i < count; i++) {
                (void)gpu_soft_gpuread();
            }
        }
        at += count;
    }
    return 0;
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
static int play_image(const u8 data[], size_t size, u32 *scenes) {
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
        r = play(words, nwords);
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

/* prints the rows of one scope; returns 1 when a row is outside the tolerance (each interpolated row judged by itself) */
static int print_rows(int scope) {
    const Row *set = rows[scope ? 0 : 1];
    uint64_t exact_differ = 0, inter_touched = 0, inter_differ = 0, inter_far = 0, inter_steep = 0;
    u32 exact_prims = 0, inter_prims = 0, cmd, gouraud_step = 0;
    u32 rows_out = 0;
    int outside = 0;

    printf("%s\n", scope ? "IN SCOPE (drawn as the PS1 does today)" : "OUT OF SCOPE (later tasks: dither, texture window, lines, "
                                                                       "VRAM copies)");
    printf("  code  class                                          prims   differ     px touched      px differ   permille  step  "
           "mask px   far px  steep px  verdict\n");
    for (cmd = 0; cmd < 256; cmd++) {
        const Row *r = &set[cmd];
        const char *verdict = "";
        char name[64];

        if (r->prims == 0) {
            continue;
        }
        class_name(cmd, name, sizeof(name));
        if (scope && is_interpolated(cmd)) {
            int out = r->far != 0 || r->differ * 1000u > r->touched * row_permille(cmd) + TOL_SMALL * 1000u;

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
        } else if (scope) {
            exact_prims += r->prims;
            exact_differ += r->differ;
            verdict = r->differ != 0 ? "OUTSIDE" : "exact";
        }
        printf("  %02Xh   %-44s %7u  %7u  %13llu  %13llu  %9.2f  %4u  %7llu  %7llu  %8llu  %s\n", (unsigned)cmd, name, (unsigned)r->prims,
               (unsigned)r->prims_differ, (unsigned long long)r->touched, (unsigned long long)r->differ,
               r->touched != 0 ? 1000.0 * (double)r->differ / (double)r->touched : 0.0, (unsigned)r->max_step,
               (unsigned long long)r->mask, (unsigned long long)r->far, (unsigned long long)r->steep, verdict);
    }
    if (scope) {
        printf("  exact classes: %u commands, %llu differing pixels (tolerance 0)\n", (unsigned)exact_prims,
               (unsigned long long)exact_differ);
        printf("  interpolated classes: %u commands, %llu of %llu touched pixels differ = %.2f permille; %llu far pixels "
               "(tolerance 0), %llu on steep polygons (above %d texels per pixel: not tested); largest Gouraud step %u (tolerance %u); %u row(s) outside (per row: Gouraud %u, textured %u, textured "
               "Gouraud %u permille, + %u pixels)\n",
               (unsigned)inter_prims, (unsigned long long)inter_differ, (unsigned long long)inter_touched,
               inter_touched != 0 ? 1000.0 * (double)inter_differ / (double)inter_touched : 0.0, (unsigned long long)inter_far,
               (unsigned long long)inter_steep, TOL_STEEP,
               (unsigned)gouraud_step, (unsigned)TOL_STEP, (unsigned)rows_out, (unsigned)TOL_GOURAUD_PERMILLE, (unsigned)TOL_TEX_PERMILLE, (unsigned)TOL_TEX_GOURAUD_PERMILLE,
               (unsigned)TOL_SMALL);
        outside = exact_differ != 0 || rows_out != 0;
    }
    return outside;
}

int main(int argc, char **argv) {
    const char *file = NULL, *device = NULL;
    u32 scale = 1, scenes = 0;
    int strict = 0, i, r, outside;
    char err[512];
    size_t size = 0;
    u8 *data;
    GpuVkStats st;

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
        } else if (argv[i][0] != '-' && file == NULL) {
            file = argv[i];
        } else {
            file = NULL;
            break;
        }
    }
    if (file == NULL) {
        fprintf(stderr, "usage: pc_gpuvkcmp [--scale N] [--device NAME] [--strict] [--wrong-pixel CODE] [--show-far N] FILE\n");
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
    r = play_image(data, size, &scenes);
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
        fprintf(stderr, "pc_gpuvkcmp: --wrong-pixel: no in-scope %02Xh command changed a pixel\n", (unsigned)wrong_code);
        return 2;
    }
    printf("pc_gpuvkcmp: %u scene(s) of %s\n", (unsigned)scenes, file);
    outside = print_rows(1);
    (void)print_rows(0);
    printf("pc_gpuvkcmp: %s the tolerance%s\n", outside ? "OUTSIDE" : "inside", scale != 1 ? " (meant for scale 1)" : "");
    return strict && outside ? 1 : 0;
}
