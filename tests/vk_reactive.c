/* The mask for what has no motion data (src/pc/gpu/vk/reactive.h) at the renderer's own door. Two oracles, both worked out
 * here without reading either mask for the expected values: values written out by hand, and a model on the processor of the
 * definition in reactive.h (every PS1 pixel's colour, class, vector and cover), compared with both masks on every pixel of
 * random pictures with random tables. Everything drawn is a quad of one colour with whole corners: x0 <= x < x1, y0 <= y < y1. */
#include "gpu_vk.h"
#include "gpu_vk_share.h"
#include "vk_backend.h"
#include "reactive.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
#define XY(x,y) ((u32)(x) | ((u32)(y) << 16))
#define SEND(...) do { const u32 packet[] = {__VA_ARGS__}; CHECK(gpu_vk_gp0(packet, sizeof(packet)/4) > 0); } while (0)
enum { W = 48, H = 40, MOST = 4 };     /* the picture in PS1 pixels, and the largest drawing scale tried */
static char error[256];
static unsigned long compared, loose;   /* loose: where the floats' rounding widens what is accepted by more than 2 of 255 */

typedef struct { int c[3], cls, dx, dy, over, fine, behind; double cover, sz; } Dot;
typedef struct { Dot at[H][W]; } Picture;
static Picture now;
static unsigned char before[H*MOST][W*MOST][3];
static double veil[H*MOST][W*MOST];     /* the last picture's cover */
static char vector[H*MOST][W*MOST];     /* and whether it had a vector */
static char bare[H*MOST][W*MOST];       /* and whether nothing was drawn there */
static char behind[H*MOST][W*MOST];     /* and whether it was the backdrop */
static int apart, solid;    /* the renderer keeps the text layer apart; a quad with a place in depth was drawn since the clear */
static char moves[H*MOST][W*MOST];      /* and whether its vector was longer than nothing */
static double away[H*MOST][W*MOST];     /* and its SZ, 0 unknown */
static double sz;       /* of the quads that follow; 0: none given */
static int deep;        /* the renderer has the depth picture */
static int across, down;    /* of the solid quads that follow: texels of a texture of one colour laid along x and along y; both 0: no texture */
static double haze[H*MOST][W*MOST];     /* and how far its cover may be off (haze_of) */
static int kept;
static double unsure;   /* the largest part of a cover's haze in the values moved_at gave since it was last set to 0 */
static double told[4];  /* the last pixel judged with `narrow` 2: from where to where its own value and the nine's largest least may lie */

/* psx-spx, "Semi-transparency", on 5-bit channels */
static int mix5(int b, int f, int how) {
    int v = how == 0 ? (b + f) / 2 : how == 1 ? b + f : how == 2 ? b - f : b + f / 4;
    return v < 0 ? 0 : v > 31 ? 31 : v;
}

static void clear(int top) {
    memset(&now, 0, sizeof(now));
    solid = 0;
    SEND(0xe3000000, 0xe407ffff, 0xe5000000, 0xe6000000);
    SEND(0x02000000, XY(0, top), XY(W, H));
}

/* A texture of one colour, so that only its size on the picture tells: an empty 4-bit page whose every texel is colour 0 of
 * a palette of its own. */
enum { PAGE_X = 640, PALETTE_X = 512, PALETTE_Y = 256 };
static u32 palette(const int c[3]) {
    static unsigned turn;
    u32 y = PALETTE_Y + turn++ % 200, word = (u32)(c[0] | c[1] << 5 | c[2] << 10);
    CHECK(word);            /* 0 is a hole */
    SEND(0xa0000000, XY(PALETTE_X, y), XY(16, 1), word, 0, 0, 0, 0, 0, 0, 0);
    return PALETTE_X / 16 | y << 6;
}

/* how: -1 solid, 0..3 the four mixes; cls 0: no motion given (the class is then "no record") */
static void quad(int top, int x0, int y0, int x1, int y1, const int c[3], int how, int cls, int dx, int dy) {
    GpuVkMotion by[4];
    u32 word = (u32)(c[0]*8) | (u32)(c[1]*8) << 8 | (u32)(c[2]*8) << 16;
    int textured = how < 0 && (across || down), n = (int)gpu_vk_scale();
    u32 clut = textured ? palette(c) : 0;
    for (int i = 0; i < 4; ++i) by[i] = (GpuVkMotion){(float)dx, (float)dy};
    if (how >= 0) SEND(0xe1000000u | (u32)how << 5);
    if (sz > 0) {
        GpuVkCorner at[4];
        for (int i = 0; i < 4; ++i) at[i] = (GpuVkCorner){(float)(i & 1 ? x1 : x0), (float)(top + (i & 2 ? y1 : y0)), (float)sz, 1};
        gpu_vk_exact(4, at);
    }
    if (sz > 0) solid = 1;
    if (cls) gpu_vk_motion(4, (u32)cls, by);
    if (apart) gpu_vk_projected(sz > 0);    /* as gpu_select.c says it of every polygon; at 1x without depth the corners do not tell it */
    if (textured) SEND(0x2d000000u, XY(x0, top + y0), clut << 16, XY(x1, top + y0), (u32)(PAGE_X/64) << 16 | (u32)across,
                       XY(x0, top + y1), (u32)down << 8, XY(x1, top + y1), (u32)across | (u32)down << 8);
    else SEND((how >= 0 ? 0x2a000000u : 0x28000000u) | word, XY(x0, top + y0), XY(x1, top + y0), XY(x0, top + y1), XY(x1, top + y1));
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            Dot *d = &now.at[y][x];
            int most = 0;
            for (int k = 0; k < 3; ++k) {
                int v = how < 0 ? c[k] : mix5(d->c[k], c[k], how);
                if (abs(v - d->c[k]) > most) most = abs(v - d->c[k]);
                d->c[k] = v;
            }
            if (how >= 0) {
                d->cover += most / 31.0;
                d->over++;
            } else {
                d->cover = d->over = 0;
                d->sz = sz;
                d->cls = cls ? cls : GPU_VK_MOTION_NO_RECORD;
                d->behind = apart && !solid && d->cls == GPU_VK_MOTION_NO_RECORD;
                d->fine = textured && cls == GPU_VK_MOTION_KNOWN && (across > 1.01*n*(x1-x0) || down > 1.01*n*(y1-y0));
                d->dx = cls == GPU_VK_MOTION_KNOWN ? dx : 0;
                d->dy = cls == GPU_VK_MOTION_KNOWN ? dy : 0;
            }
        }
    }
}

/* Vulkan Fundamentals, Conversion From Floating-Point to Normalized Fixed-Point:
 * c/31 in RGBA8 can land on either adjacent integer. Learn which from a separate
 * grey ramp before any mask is made. Require all three channels to agree and
 * check both candidates against the packet, including exact black and white.
 * Use the same mapping for current and previous colours in every motion class.
 * This keeps the class-specific mix in wanted() and its byte limits unchanged. */
static int channel[32];

static void colour_ramp(unsigned n) {
    u32 *pixels = malloc(1024 * 512 * n * n * sizeof(*pixels));
    CHECK(pixels);
    clear(0);
    for (int c = 0; c < 32; ++c) {
        int grey[3] = {c, c, c};
        quad(0, c, 0, c+1, 1, grey, -1, 0, 0, 0);
    }
    CHECK(gpu_vk_picture_pixels(pixels, 0));
    for (int c = 0; c < 32; ++c) {
        u32 rgb = pixels[c*n] & 0xffffff;
        u32 low = c * 255 / 31, high = (c * 255 + 30) / 31;
        CHECK(rgb == low * 0x010101 || rgb == high * 0x010101);
        channel[c] = rgb & 255;
    }
    free(pixels);
    printf("%ux RGBA8: 18 -> %d, 20 -> %d\n", n, channel[18], channel[20]);
}

static int stored(int c) {
    return channel[c];
}

/* A 16-bit float keeps 11 bits: each fragment added may lose 1/1024 of the sum. */
static double haze_of(const Dot *d) {
    return d->over * fmax(d->cover, 1) / 1024;
}

/* The definition again, on the processor. side -1 or 1: with the two sums of the cover as far off as their floats may be. */
static double moved_at(const VkReactiveTable *t, int n, int x, int y, int side) {
    const Dot *d = &now.at[y/n][x/n];
    int qx = x + d->dx*n, qy = y + d->dy*n;
    double moved = 1, share = d->cover * t->gain;
    int certain = 1;  /* no history or outside the picture */
    if (kept && qx >= 0 && qy >= 0 && qx < W*n && qy < H*n) {
        double far = 0;
        for (int k = 0; k < 3; ++k) {
            int low = 255, high = 0;
            for (int j = qy-1; j <= qy+1; ++j) {
                for (int i = qx-1; i <= qx+1; ++i) {
                    if (i < 0 || j < 0 || i >= W*n || j >= H*n) continue;
                    if (before[j][i][k] < low) low = before[j][i][k];
                    if (before[j][i][k] > high) high = before[j][i][k];
                }
            }
            far = fmax(far, fmax(low - stored(d->c[k]), stored(d->c[k]) - high) / 255.0);
        }
        moved = fmin(fmax((far - t->low) / (t->high - t->low), 0), 1);
        /* A colour gap above high by more than the float margin clamps to exactly one.
         * Vector counts are integral. Do not infer an exact tie from approximate cover sums. */
        certain = far > t->high + 1e-4;
        double thin = 1, thick = 0;
        for (int j = qy-1; j <= qy+1; ++j) {
            for (int i = qx-1; i <= qx+1; ++i) {
                if (i < 0 || j < 0 || i >= W*n || j >= H*n) continue;
                thin = fmin(thin, fmin(veil[j][i] * t->gain, 1));
                thick = fmax(thick, fmin(veil[j][i] * t->gain, 1));
            }
        }
        moved = fmax(moved, fmax(thin - fmin(share, 1), fmin(share, 1) - thick));
        int same = 0;       /* a neighbour that also had a vector, or also had none */
        for (int j = qy-1; j <= qy+1; ++j) for (int i = qx-1; i <= qx+1; ++i)
            if (i >= 0 && j >= 0 && i < W*n && j < H*n && vector[j][i] == (d->cls == GPU_VK_MOTION_KNOWN)) same = 1;
        if (!same) moved = 1;
        /* the nine around the pixel now against the nine then; past the picture's edge the edge's own pixel counts again */
        double sum = 0, loose = 0, most_loose = 0, least = 1, most = 0;
        double closest = 1e9, farthest = 0;     /* SZ */
        int unknown = 0, way = 0;
        int held[2] = {0};  /* vectors now, then */
        int with = 0, sides[4] = {0};       /* sides: a vector, nothing drawn, anything else, the backdrop */
        int low[2][3] = {{255, 255, 255}, {255, 255, 255}}, high[2][3] = {{0}};     /* the colours of the nine now and then */
        double gap = 0;
        for (int j = -1; j <= 1; ++j) {
            for (int i = -1; i <= 1; ++i) {
                int ax = x+i < 0 ? 0 : x+i >= W*n ? W*n-1 : x+i, ay = y+j < 0 ? 0 : y+j >= H*n ? H*n-1 : y+j;
                int bx = qx+i < 0 ? 0 : qx+i >= W*n ? W*n-1 : qx+i, by = qy+j < 0 ? 0 : qy+j >= H*n ? H*n-1 : qy+j;
                const Dot *a = &now.at[ay/n][ax/n];
                double is = fmin(a->cover * t->gain, 1), was = fmin(veil[by][bx] * t->gain, 1);
                sum += is - was;
                loose += (haze_of(a) + haze[by][bx]) * t->gain;
                most_loose = fmax(most_loose, fmax(haze_of(a), haze[by][bx]) * t->gain);
                least = fmin(least, fmin(is, was));
                most = fmax(most, fmax(is, was));
                with += (a->cls == GPU_VK_MOTION_KNOWN) - vector[by][bx];
                held[0] += a->cls == GPU_VK_MOTION_KNOWN;
                held[1] += vector[by][bx] != 0;
                ++sides[a->cls == GPU_VK_MOTION_KNOWN ? 0 : a->cls == GPU_VK_MOTION_NONE ? 1 : a->behind ? 3 : 2];
                ++sides[vector[by][bx] ? 0 : bare[by][bx] ? 1 : behind[by][bx] ? 3 : 2];
                way |= a->dx || a->dy || moves[by][bx];
                unknown |= a->sz == 0 || away[by][bx] == 0;
                for (int k = 0; k < 3; ++k) {
                    int c[2] = {stored(a->c[k]), before[by][bx][k]};
                    for (int w = 0; w < 2; ++w) {
                        if (c[w] < low[w][k]) low[w][k] = c[w];
                        if (c[w] > high[w][k]) high[w][k] = c[w];
                    }
                }
                closest = fmin(closest, fmin(a->sz, away[by][bx]));
                farthest = fmax(farthest, fmax(a->sz, away[by][bx]));
            }
        }
        moved = fmax(moved, fmin(fmax(fabs(sum) - 5*(most - least) + side*(loose + 10*most_loose), 0), most - least));
        unsure = fmax(unsure, fmax(most_loose, haze_of(d) * t->gain));
        if (abs(with) >= 6) moved = 1;
        certain |= !same || abs(with) >= 6;
        /* what holds whatever the lines above say; no certain mark is left then */
        for (int k = 0; k < 3; ++k) gap = fmax(gap, fmax(low[0][k] - high[1][k], low[1][k] - high[0][k]) / 255.0);
        if ((sides[0] && sides[1] && !sides[2] && !sides[3] && most == 0)            /* an edge against nothing */
            || (held[0] && held[1] && sides[3] && !sides[2] && most == 0 && !way)     /* an edge against the backdrop */
            || (deep && sides[0] == 18 && most == 0 && !way && !unknown && farthest > 1.25 * closest)   /* an edge in depth */
            || (d->fine && sides[0] == 18 && most == 0 && !way && gap <= t->low))       /* a texture finer than the picture */
            moved = certain = 0;
    }
    return side == -2 ? certain : moved;
}

/* `reactive` narrowed (the least of the nine, as far as the picture goes; 2: only beside a wide change), with the sums of the
   cover all as far off as `side` says. own: the pixel's "changed"; core: the largest "least" of the nine. */
static double narrowed_at(const VkReactiveTable *t, int n, int x, int y, int side, double *own, double *core) {
    double least = *own = moved_at(t, n, x, y, side);
    *core = 0;
    for (int cy = y-1; cy <= y+1; ++cy) for (int cx = x-1; cx <= x+1; ++cx) {
        double low;
        if (cx < 0 || cy < 0 || cx >= W*n || cy >= H*n) continue;
        low = moved_at(t, n, cx, cy, side);
        for (int j = cy-1; j <= cy+1; ++j) for (int i = cx-1; i <= cx+1; ++i)
            if (i >= 0 && j >= 0 && i < W*n && j < H*n) low = fmin(low, moved_at(t, n, i, j, side));
        *core = fmax(*core, low);
        if (cx == x && cy == y) least = low;
    }
    return least;
}

/* The byte the definition gives (side 0), and between which two bytes the picture's may lie. Every pixel's sums are off on their
   own, each between its two far sides (moved_at grows with `side`), so "only beside a wide change", a comparison of two such
   values, is decided only where their ranges do not meet; where they meet, either branch may be the picture's. The ranges
   meet too where they are nearer than the floats tell apart: two pixels whose values are the same number here come from
   different bytes in the picture (a/255 - b/255 and c/255 - d/255 with a - b = c - d differ in their last bit, and the
   division by high - low makes that up to a hundred times more), and a cover is read from a 16-bit float (`unsure`). What
   the picture does with two values that are the same float is not judged here but by hand (thin_kept, and its planted
   fault `ties`). */
#define APART (1e-4 + 2*unsure)
static double wanted(const VkReactiveTable *t, int mask, int n, int x, int y, double *from, double *to) {
    const Dot *d = &now.at[y/n][x/n];
    int kind = d->cls == 0 ? REACTIVE_NONE : d->cls == 1 ? REACTIVE_KNOWN : d->cls == 2 ? REACTIVE_NO_RECORD : REACTIVE_LOST;
    double moved[3], share = d->cover * t->gain, v[2], out[3];
    for (int side = -1; side <= 1; ++side) moved[side+1] = moved_at(t, n, x, y, side);
    if (t->narrow != 0 && mask == 0) {
        double own[3], core[3], least[3];
        unsure = 0;
        for (int side = -1; side <= 1; ++side) least[side+1] = narrowed_at(t, n, x, y, side, &own[side+1], &core[side+1]);
        /* Side -2 asks whether any entire neighbourhood is certainly at one.
         * Then core cannot be below own, even when their float intervals touch. */
        double saturated = 0, dummy;
        if (t->narrow == 2 && core[0] == 1 && least[0] < 1)
            narrowed_at(t, n, x, y, -2, &dummy, &saturated);
        moved[1] = t->narrow == 2 && core[1] < own[1] ? own[1] : least[1];
        if (t->narrow != 2 || saturated || core[0] >= own[2] + APART) moved[0] = least[0], moved[2] = least[2];  /* narrowed for certain */
        else if (core[2] < own[0] - APART) moved[0] = own[0], moved[2] = own[2];                    /* thin for certain */
        else moved[0] = least[0], moved[2] = own[2];                                                /* either */
        told[0] = own[0], told[1] = own[2], told[2] = core[0], told[3] = core[2];
    }
    if (share > 1) share = 1;
    for (int k = 0; k < 2; ++k) {
        double a = t->value[kind][2*mask + k], b = t->value[REACTIVE_SEMI][2*mask + k];
        v[k] = a + (b - a) * share;
    }
    for (int k = 0; k < 3; ++k) out[k] = 255 * (v[0] + (v[1] - v[0]) * moved[k]);
    *from = fmin(out[1], fmin(out[0], out[2]));
    *to = fmax(out[1], fmax(out[0], out[2]));
    return out[1];
}

static void judge(const char *what, int top, const VkReactiveTable *t, int fresh) {
    static u8 got[2][H*MOST*W*MOST];
    static float velocity[H*MOST*W*MOST*4];
    int n = (int)gpu_vk_scale();
    VkImage image[2];
    if (fresh) kept = 0;
    CHECK(gpu_vk_reactive(0, (u32)(top*n), (u32)(W*n), (u32)(H*n), t, fresh, image));
    CHECK(image[0] && image[1] && image[0] != image[1]);
    CHECK(gpu_vk_read_reactive(0, got[0]) && gpu_vk_read_reactive(1, got[1]));
    CHECK(gpu_vk_read_velocity(0, (u32)(top*n), (u32)(W*n), (u32)(H*n), velocity));
    for (int y = 0; y < H*n; ++y) {
        for (int x = 0; x < W*n; ++x) {
            const Dot *d = &now.at[y/n][x/n];
            if (fabs(velocity[4*(y*W*n + x) + 2] - d->cover) > (d->over + 1) * fmax(d->cover, 1) / 1024) {
                fprintf(stderr, "FAIL cover %s %dx (%d,%d) got %g expected %g\n", what, n, x, y, velocity[4*(y*W*n + x) + 2], d->cover);
                exit(1);
            }
            if (velocity[4*(y*W*n + x) + 3] != d->cls) {
                fprintf(stderr, "FAIL class %s %dx (%d,%d) got %g expected %d\n", what, n, x, y, velocity[4*(y*W*n + x) + 3], d->cls);
                exit(1);
            }
            for (int m = 0; m < 2; ++m) {
                double a, b, want = wanted(t, m, n, x, y, &a, &b);
                /* half a step for the byte, one and a half for this and the last cover, added up in 16-bit floats */
                if (got[m][y*W*n + x] < a - 2 || got[m][y*W*n + x] > b + 2) {
                    fprintf(stderr, "FAIL %s %dx mask %d (%d,%d) class %d got %d expected %.2f\n", what, n, m, x, y, d->cls, got[m][y*W*n + x], want);
                    fprintf(stderr, "  allowed %.4f to %.4f; narrow %g: own %.9f to %.9f, the nine's largest least %.9f to %.9f, apart %.9f\n", a, b,
                            (double)t->narrow, told[0], told[1], told[2], told[3], APART);
                    exit(1);
                }
                ++compared;
                loose += fabs(a - b) > 2;
            }
        }
    }
    for (int y = 0; y < H*n; ++y) for (int x = 0; x < W*n; ++x) for (int k = 0; k < 3; ++k) before[y][x][k] = (unsigned char)stored(now.at[y/n][x/n].c[k]);
    for (int y = 0; y < H*n; ++y) for (int x = 0; x < W*n; ++x) veil[y][x] = now.at[y/n][x/n].cover, vector[y][x] = now.at[y/n][x/n].cls == GPU_VK_MOTION_KNOWN,
        bare[y][x] = now.at[y/n][x/n].cls == GPU_VK_MOTION_NONE, behind[y][x] = now.at[y/n][x/n].behind, away[y][x] = now.at[y/n][x/n].sz,
        moves[y][x] = now.at[y/n][x/n].dx || now.at[y/n][x/n].dy, haze[y][x] = haze_of(&now.at[y/n][x/n]);
    kept = 1;
}

/* one byte of a mask, against a number written out by hand */
static void byte(const char *what, int mask, int x, int y, double want) {
    static u8 got[H*MOST*W*MOST];
    int n = (int)gpu_vk_scale();
    CHECK(gpu_vk_read_reactive((u32)mask, got));
    if (fabs(got[y*n*W*n + x*n] - 255*want) > 1.01) {
        fprintf(stderr, "FAIL %s %dx mask %d (%d,%d) got %d expected %g\n", what, n, mask, x, y, got[y*n*W*n + x*n], 255*want);
        exit(1);
    }
}

static void by_hand(void) {
    static const int grey[3] = {10, 10, 10}, red[3] = {20, 0, 0}, white[3] = {31, 31, 31};
    /* every number of its own, so that a mix-up shows */
    static const VkReactiveTable t = {{{.10f, .60f, .15f, .65f}, {.00f, .50f, .05f, .55f}, {.20f, .70f, .25f, .75f},
                                       {.30f, .80f, .35f, .85f}, {.40f, .90f, .45f, .95f}}, .05f, .15f, 8};
    for (int turn = 0; turn < 3; ++turn) {      /* the first picture, the same again, then one with everything changed */
        int top = turn & 1 ? 256 : 0;           /* the game's two buffers in turn */
        const int *paint = turn == 2 ? white : grey;
        clear(top);
        quad(top, 0, 0, W, H, grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);     /* no edge against nothing */
        quad(top, 8, 0, 16, 40, paint, -1, GPU_VK_MOTION_KNOWN, 0, 0);
        quad(top, 16, 0, 24, 40, paint, -1, 0, 0, 0);
        quad(top, 24, 0, 32, 40, paint, -1, GPU_VK_MOTION_OBJECT_JUMP, 0, 0);
        quad(top, 32, 0, 40, 40, paint, -1, GPU_VK_MOTION_KNOWN, 0, 0);
        quad(top, 32, 0, 40, 20, red, turn == 2 ? 2 : 1, GPU_VK_MOTION_KNOWN, 0, 0);
        judge("by hand", top, &t, turn == 0);
        for (int m = 0; m < 2; ++m) {
            double add = .05*m, moved = turn == 1 ? 0 : .5;
            byte("known", m, 12, 20, .00 + add + moved);
            byte("no record", m, 20, 20, .20 + add + moved);
            byte("lost", m, 28, 20, .30 + add + moved);
            byte("semi", m, 36, 10, .40 + add + moved);     /* turn 2: (31-20, 31, 31) against (30, 10, 10) */
        }
    }
}

/* An edge that moves by one pixel may be the sample point; from two pixels on the first pixel past the old edge counts too.
 * Everything has one colour, or one the wall beside it had, so that only the vector or the cover tells. */
static void steps(void) {
    static const int grey[3] = {10, 10, 10}, red[3] = {20, 0, 0};
    static const VkReactiveTable t = {{{0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}}, .05f, .15f, 8};
    int n = (int)gpu_vk_scale();
    for (int veil_too = 0; veil_too < 2; ++veil_too) {
        for (int step = 1; step <= 2; ++step) {
            for (int turn = 0; turn < 2; ++turn) {
                int x = 10 + turn*step;
                clear(0);
                quad(0, 0, 0, W, H, grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);
                if (veil_too) quad(0, x, 10, x + 10, 30, red, 1, 0, 0, 0);
                else quad(0, x, 10, x + 10, 30, grey, -1, GPU_VK_MOTION_OBJECT_JUMP, 0, 0);
                judge("a step", 0, &t, turn == 0);
            }
            byte("a step", 0, 20, 20, step*n >= 2);         /* the first pixel past the old right edge */
            byte("a step", 1, 10, 20, step*n >= 2);         /* the first pixel the left edge left */
            byte("a step", 0, 15, 20, 0);
            byte("a step", 1, 30, 20, 0);
        }
    }
}

/* A block that changes colour, with `narrow`: the first picture has it a pixel narrower all round, the second as it is. */
static void narrowed(void) {
    static const int grey[3] = {10, 10, 10}, red[3] = {20, 0, 0};
    static const VkReactiveTable t = {{{0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}}, .05f, .15f, 8, 1};
    for (int turn = 0; turn < 2; ++turn) {
        clear(0);
        quad(0, 0, 0, W, H, grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);
        if (turn) quad(0, 10, 10, 20, 30, red, -1, GPU_VK_MOTION_KNOWN, 0, 0);
        judge("narrowed", 0, &t, turn == 0);
    }
    byte("narrowed", 0, 10, 20, 0);     /* the block's first column */
    byte("narrowed", 1, 10, 20, 1);
    byte("narrowed", 0, 15, 20, 1);
    byte("narrowed", 1, 15, 20, 1);
    byte("narrowed", 0, 15, 10, 0);     /* its first row */
    byte("narrowed", 1, 15, 10, 1);
    byte("narrowed", 0, 9, 20, 0);
    byte("narrowed", 1, 9, 20, 0);
}

/* The same with `narrow` 2, and a line one pixel wide beside the block: the block loses its rim, the line keeps every mark
 * (nothing wide beside it brings them back), and so does the end of a line two wide. */
static void thin_kept(void) {
    static const int grey[3] = {10, 10, 10}, red[3] = {20, 0, 0};
    static const VkReactiveTable t = {{{0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}}, .05f, .15f, 8, 2};
    int n = (int)gpu_vk_scale();
    for (int turn = 0; turn < 2; ++turn) {
        clear(0);
        quad(0, 0, 0, W, H, grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);
        if (turn) {
            quad(0, 10, 10, 20, 30, red, -1, GPU_VK_MOTION_KNOWN, 0, 0);
            quad(0, 30, 10, 31, 30, red, -1, GPU_VK_MOTION_KNOWN, 0, 0);
            quad(0, 40, 10, 42, 30, red, -1, GPU_VK_MOTION_KNOWN, 0, 0);
        }
        judge("thin kept", 0, &t, turn == 0);
    }
    byte("thin kept", 0, 10, 20, 0);    /* the block's first column: the library brings it back */
    byte("thin kept", 1, 10, 20, 1);
    byte("thin kept", 0, 15, 20, 1);
    byte("thin kept", 0, 9, 20, 0);
    if (n == 1) {                       /* drawn larger, the lines are wide and lose their rim like the block */
        byte("thin kept", 0, 30, 20, 1);    /* the line one wide */
        byte("thin kept", 1, 30, 20, 1);
        byte("thin kept", 0, 29, 20, 0);
        byte("thin kept", 0, 31, 20, 0);
        byte("thin kept", 0, 40, 20, 1);    /* the line two wide: neither column has a whole nine */
        byte("thin kept", 0, 41, 20, 1);
        byte("thin kept", 0, 42, 20, 0);
    }
}

/* A strip over nothing that comes up four pixels further on, as a wall seen edge-on does under a moving sample point. With a
 * vector, no mark where it was and where it is. A mark as ever where the strip has no vector (kind 1), a veil lies on it (2) or
 * something without a vector stands beside it (3), and in the middle of a block that changes colour, but not at its rim. */
static void against_nothing(void) {
    static const int grey[3] = {10, 10, 10}, red[3] = {20, 0, 0}, white[3] = {31, 31, 31};
    static const VkReactiveTable t = {{{0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}}, .05f, .15f, 8};
    for (int kind = 0; kind < 4; ++kind) {
        for (int turn = 0; turn < 2; ++turn) {
            int x = 20 + 4*turn;
            clear(0);
            quad(0, x, 10, x + 2, 30, grey, -1, kind == 1 ? GPU_VK_MOTION_OBJECT_JUMP : GPU_VK_MOTION_KNOWN, 0, 0);
            if (kind == 2) quad(0, x, 10, x + 2, 30, red, 1, 0, 0, 0);
            if (kind == 3) quad(0, 19, 10, 20, 30, grey, -1, 0, 0, 0), quad(0, 23, 10, 24, 30, grey, -1, 0, 0, 0);
            quad(0, 34, 10, 44, 30, turn ? white : grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);
            judge("against nothing", 0, &t, turn == 0);
        }
        for (int m = 0; m < 2; ++m) {
            byte("against nothing", m, 20, 20, kind >= 2);      /* kind 1: neither has a vector, and black lay in the nine before */
            byte("against nothing", m, 24, 20, kind >= 1);
            byte("against nothing", m, 39, 20, 1);
            byte("against nothing", m, 34, 20, 0);
        }
    }
}

/* The same strip in front of a floor, everything with a vector: 2 of SZ 100 before 200, so an edge in depth. Marked as ever where it
 * is a stain on the floor (kind 1: 180 before 200, no edge), the floor's vector is a pixel long (2) or was in the last picture (3), a
 * veil lies on it (4), the strip has no depth (5), and in the middle of a block of one depth that changes colour, not at its rim. */
static void edge_in_depth(void) {
    static const int grey[3] = {10, 10, 10}, red[3] = {20, 0, 0}, white[3] = {31, 31, 31};
    static const VkReactiveTable t = {{{0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}}, .05f, .15f, 8};
    for (int kind = 0; kind < 6; ++kind) {
        for (int turn = 0; turn < 2; ++turn) {
            int x = 20 + 4*turn;
            clear(0);
            sz = 200;
            quad(0, 0, 0, W, H, grey, -1, GPU_VK_MOTION_KNOWN, (kind == 2 && turn) || (kind == 3 && !turn), 0);
            sz = kind == 1 ? 180 : kind == 5 ? 0 : 100;
            quad(0, x, 10, x + 2, 30, white, -1, GPU_VK_MOTION_KNOWN, 0, 0);
            if (kind == 4) quad(0, x, 10, x + 2, 30, red, 2, 0, 0, 0);
            sz = 100;
            quad(0, 34, 10, 44, 30, turn ? white : grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);
            sz = 0;
            judge("edge in depth", 0, &t, turn == 0);
        }
        for (int m = 0; m < 2; ++m) {
            byte("edge in depth", m, 24, 20, !deep || kind >= 1);
            byte("edge in depth", m, 39, 20, 1);
            byte("edge in depth", m, 34, 20, !deep || kind == 2 || kind == 3);
        }
    }
}

/* A crack one PS1 pixel wide that opens in a standing grey wall and shows a white backdrop without a motion record, as a seam between
 * two polygons does at some sample points: no mark. Marked as ever where something 3D was drawn before the white (kind 1), the wall
 * moves by a pixel (2) or did in the last picture (3), a veil lies on the crack (4), something else without a vector stands beside it (5),
 * or the renderer keeps no layers and cannot tell a backdrop (6). A piece of the wall ten
 * wide that goes at once is marked (7). A block that changes colour is marked in all of them. */
static void against_backdrop(void) {
    static const int grey[3] = {10, 10, 10}, red[3] = {20, 0, 0}, white[3] = {31, 31, 31};
    static const VkReactiveTable t = {{{0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}}, .05f, .15f, 8};
    for (int kind = 0; kind < 8; ++kind) {
        apart = kind != 6;
        gpu_vk_layers(apart);
        for (int turn = 0; turn < 2; ++turn) {
            int step = (kind == 2 && turn) || (kind == 3 && !turn);
            clear(0);
            if (kind == 1) sz = 300, quad(0, 0, 0, 2, 2, grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);
            sz = 0;
            quad(0, 0, 0, W, H, white, -1, 0, 0, 0);
            sz = 200;
            quad(0, 0, 0, 20, H, grey, -1, GPU_VK_MOTION_KNOWN, step, 0);
            quad(0, kind == 7 && turn ? 30 : 20 + turn, 0, W, H, grey, -1, GPU_VK_MOTION_KNOWN, step, 0);
            if (kind == 5) quad(0, 19, 10, 20, 30, grey, -1, GPU_VK_MOTION_OBJECT_JUMP, 0, 0);
            quad(0, 34, 10, 44, 30, turn ? white : grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);
            if (kind == 4) quad(0, 20, 10, 21, 30, red, 2, 0, 0, 0);
            sz = 0;
            judge("against the backdrop", 0, &t, turn == 0);
        }
        for (int m = 0; m < 2; ++m) {
            byte("against the backdrop", m, kind == 7 ? 25 : 20, 20, kind >= 1);
            byte("against the backdrop", m, 39, 20, 1);
        }
    }
    apart = 0;
    gpu_vk_layers(0);
}

/* a backdrop of a few pieces, then things that mostly stand and mostly have a vector and a place in depth, now and then a flat one */
static void random_backdrops(unsigned seed) {
    srand(4000 + seed);
    apart = 1;
    gpu_vk_layers(1);
    for (int turn = 0; turn < 8; ++turn) {
        VkReactiveTable t = vk_reactive_tables[rand() % 2];
        int pieces = rand() % 4;
        clear(0);
        for (int i = 0; i < 14; ++i) {
            int x0 = rand() % (W-1), y0 = rand() % (H-1), c[3] = {rand() % 32, rand() % 32, rand() % 32};
            int x1 = x0 + 1 + rand() % (i < pieces ? W-x0 : 9), y1 = y0 + 1 + rand() % (H-y0), step = rand() % 8 ? 0 : rand() % 3 - 1;
            if (x1 > W) x1 = W;
            sz = i < pieces || rand() % 8 == 0 ? 0 : 100 << rand() % 3;
            quad(0, x0, y0, x1, y1, c, rand() % 12 ? -1 : rand() % 4, i < pieces ? 0 : rand() % 8 ? GPU_VK_MOTION_KNOWN : rand() % GPU_VK_MOTION_CLASSES, step, 0);
        }
        sz = 0;
        judge("random backdrops", 0, &t, turn == 0);
    }
    apart = 0;
    gpu_vk_layers(0);
}

/* A white line one PS1 pixel wide that comes up on a grey floor, with two texels to a drawn pixel, as thin lettering does when the
 * sample point meets it: no mark at its first column (drawn larger, the line's inside has no grey near it and is a change). Marked as
 * ever where it has one texel to a drawn pixel (kind 1) or no texture (2), where the floor moves by a pixel (3) or did in the last
 * picture (4), a veil lies on it (5), or something without a vector stands beside it (6). Kind 7 is 0 with the texels along y. A block of
 * the same texture that changes colour, as a screen or a lamp does, is marked in its middle whatever its texels are, not at its rim. */
static void fine_texture(void) {
    static const int grey[3] = {10, 10, 10}, red[3] = {20, 0, 0}, white[3] = {31, 31, 31};
    static const VkReactiveTable t = {{{0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}, {0, 1, 0, 1}}, .05f, .15f, 8};
    int n = (int)gpu_vk_scale();
    for (int kind = 0; kind < 8; ++kind) {
        int per = kind == 1 ? 1 : kind == 2 ? 0 : 2;
        for (int turn = 0; turn < 2; ++turn) {
            clear(0);
            quad(0, 0, 0, W, H, grey, -1, GPU_VK_MOTION_KNOWN, (kind == 3 && turn) || (kind == 4 && !turn), 0);
            if (kind == 6) quad(0, 19, 10, 20, 30, grey, -1, 0, 0, 0);
            if (kind == 7) down = 20*n*per; else across = n*per;
            quad(0, 20, 10, 21, 30, turn ? white : grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);
            if (kind == 7) down = 20*n*per; else across = 10*n*per;
            quad(0, 34, 10, 44, 30, turn ? white : grey, -1, GPU_VK_MOTION_KNOWN, 0, 0);
            across = down = 0;
            if (kind == 5) quad(0, 20, 10, 21, 30, red, 2, 0, 0, 0);
            judge("fine texture", 0, &t, turn == 0);
        }
        for (int m = 0; m < 2; ++m) {
            byte("fine texture", m, 20, 20, kind >= 1 && kind <= 6);
            byte("fine texture", m, 39, 20, 1);
            byte("fine texture", m, 34, 20, kind >= 1 && kind <= 4);
        }
    }
}

/* textures of few and of many texels on things that mostly stand and mostly have a vector */
static void random_fine(unsigned seed) {
    int n = (int)gpu_vk_scale();
    srand(3000 + seed);
    for (int turn = 0; turn < 8; ++turn) {
        VkReactiveTable t = vk_reactive_tables[rand() % 2];
        clear(0);
        for (int i = 0; i < 12; ++i) {
            int x0 = i ? rand() % (W-1) : 0, y0 = i ? rand() % (H-1) : 0, c[3] = {rand() % 32, rand() % 32, 1 + rand() % 31};
            int x1 = i ? x0 + 1 + rand() % 8 : W, y1 = i ? y0 + 1 + rand() % (H-y0) : H, step = rand() % 8 ? 0 : rand() % 3 - 1;
            if (x1 > W) x1 = W;
            /* 0, a half, one, one and a half or two texels to a drawn pixel; a texture has 255 at most */
            across = (int)fmin(255, rand() % 5 * n*(x1-x0) / 2);
            down = (int)fmin(255, rand() % 5 * n*(y1-y0) / 2);
            quad(0, x0, y0, x1, y1, c, i && rand() % 12 == 0 ? rand() % 4 : -1, rand() % 16 ? GPU_VK_MOTION_KNOWN : rand() % GPU_VK_MOTION_CLASSES, step, 0);
        }
        across = down = 0;
        judge("random fine", 0, &t, turn == 0);
    }
}

/* things that stand, and few that move, before one another at four distances and without one: what the others hardly ever have */
static void random_depths(unsigned seed) {
    static const int far[6] = {100, 110, 200, 210, 400, 0};
    srand(2000 + seed);
    for (int turn = 0; turn < 8; ++turn) {
        VkReactiveTable t = vk_reactive_tables[rand() % 2];
        clear(0);
        for (int i = 0; i < 12; ++i) {
            int x0 = i ? rand() % (W-1) : 0, y0 = i ? rand() % (H-1) : 0, c[3] = {rand() % 32, rand() % 32, rand() % 32};
            int x1 = i ? x0 + 1 + rand() % 8 : W, y1 = i ? y0 + 1 + rand() % (H-y0) : H, step = rand() % 6 ? 0 : rand() % 3 - 1;
            if (x1 > W) x1 = W;
            sz = far[rand() % (i ? 6 : 5)];
            quad(0, x0, y0, x1, y1, c, i && rand() % 12 == 0 ? rand() % 4 : -1, rand() % 12 ? GPU_VK_MOTION_KNOWN : rand() % GPU_VK_MOTION_CLASSES, step, 0);
        }
        sz = 0;
        judge("random depths", 0, &t, turn == 0);
    }
}

/* few things over nothing, most of them solid and with a vector: what random_pictures hardly ever has */
static void random_edges(unsigned seed) {
    srand(1000 + seed);
    for (int turn = 0; turn < 8; ++turn) {
        VkReactiveTable t = vk_reactive_tables[rand() % 2];
        clear(0);
        for (int i = 0; i < 7; ++i) {
            int x0 = rand() % (W-1), y0 = rand() % (H-1), c[3] = {rand() % 32, rand() % 32, rand() % 32};
            int x1 = x0 + 1 + rand() % 6, y1 = y0 + 1 + rand() % (H-y0);
            if (x1 > W) x1 = W;
            quad(0, x0, y0, x1, y1, c, rand() % 8 ? -1 : rand() % 4, rand() % 6 ? GPU_VK_MOTION_KNOWN : rand() % GPU_VK_MOTION_CLASSES, rand() % 5 - 2, rand() % 5 - 2);
        }
        judge("random edges", 0, &t, turn == 0);
    }
}

static void random_pictures(unsigned seed) {
    srand(seed);
    for (int turn = 0; turn < 8; ++turn) {
        int top = turn & 1 ? 256 : 0;
        VkReactiveTable t;
        for (int i = 0; i < REACTIVE_KINDS; ++i) for (int k = 0; k < 4; ++k) t.value[i][k] = (float)(rand() % 101) / 100;
        t.low = (float)(rand() % 10) / 100;
        t.high = t.low + (float)(1 + rand() % 40) / 100;
        t.gain = (float)(1 + rand() % 3);
        t.narrow = (float)(rand() % 3);
        clear(top);
        for (int i = 0; i < 24; ++i) {
            int x0 = rand() % (W-1), y0 = rand() % (H-1), c[3] = {rand() % 32, rand() % 32, rand() % 32};
            int x1 = x0 + 1 + rand() % (W-x0), y1 = y0 + 1 + rand() % (H-y0);
            quad(top, x0, y0, x1, y1, c, rand() % 8 - 4 < 0 ? -1 : rand() % 4, rand() % GPU_VK_MOTION_CLASSES, rand() % 13 - 6, rand() % 13 - 6);
        }
        judge("random", top, &t, turn == 0 || rand() % 6 == 0);
    }
}

static u32 hash_picture(void) {
    static u16 px[W*H*4];
    u32 h = 2166136261u;
    CHECK(gpu_vk_read_display(0, 0, 2*W, 2*H, px));
    for (unsigned i = 0; i < 4*W*H; ++i) h = (h ^ px[i]) * 16777619u;
    return h;
}

static void require_card(unsigned scale) {
    static int announced;
    /* Exit 2: no graphics card, so nothing was tested. A failed check is exit 1. */
    if (gpu_vk_init(scale, NULL, error, sizeof(error))) {
        fprintf(stderr, "pc_vkreactive: NO CARD: Vulkan does not start here: %s\n", error);
        exit(2);
    }
    if (gpu_vk_device_is_cpu()) {
        fprintf(stderr, "pc_vkreactive: NO CARD: the Vulkan device here is a software driver, %s\n", gpu_vk_device_name());
        gpu_vk_shutdown();
        exit(2);
    }
    if (!announced) {
        announced = 1;
        fprintf(stderr, "pc_vkreactive: device %s\n", gpu_vk_device_name()); /* read by vk_reactive.sh */
    }
}

/* The same pictures without the switch: nothing of the mask exists, no draw and no byte more than without this file. */
static void off(GpuVkStats *s, u32 *colour) {
    static const int grey[3] = {10, 10, 10}, red[3] = {20, 0, 0};
    VkImage image[2];
    static u8 mask[4*W*H];
    require_card(2);
    clear(0);
    quad(0, 4, 4, 40, 36, grey, -1, GPU_VK_MOTION_KNOWN, 1, 1);
    quad(0, 8, 8, 30, 30, red, 1, GPU_VK_MOTION_KNOWN, 0, 0);
    *colour = hash_picture();
    CHECK(vk_reactive_requested() == gpu_vk_reactive(0, 0, 2*W, 2*H, &vk_reactive_tables[0], 1, image));
    CHECK(vk_reactive_requested() == gpu_vk_read_reactive(0, mask));
    gpu_vk_stats(s);
    gpu_vk_shutdown();
}

static void tables(void) {
    for (int v = 0; v < 2; ++v) {
        const VkReactiveTable *t = &vk_reactive_tables[v];
        for (int i = 0; i < REACTIVE_KINDS; ++i) {
            for (int k = 0; k < 4; ++k) CHECK(t->value[i][k] >= 0 && t->value[i][k] <= 1);
            CHECK(t->value[i][1] >= t->value[i][0] && t->value[i][3] >= t->value[i][2]);
            /* what has no vector reaches a mask even where nothing changed */
            if (i != REACTIVE_KNOWN) CHECK(t->value[i][0] > 0 || t->value[i][2] > 0);
        }
        /* a known surface that did not change is left to the upscaler */
        CHECK(t->value[REACTIVE_KNOWN][0] == 0 && t->value[REACTIVE_KNOWN][2] == 0);
        CHECK(t->low > 0 && t->high > t->low && t->gain > 0);
        CHECK(t->narrow == (v == 1 ? 2 : 0));       /* 3.1 widens `reactive` itself, 2.3 does not (reactive.h) */
    }
}

int main(void) {
    GpuVkStats s, velocity_only;
    VkImage image[2];
    u32 colour[3];
    tables();
    CHECK(!unsetenv("MML_VK_VELOCITY") && !setenv("MML_VK_REACTIVE", "1", 1));
    CHECK(!vk_reactive_requested());        /* it needs the velocity picture */
    off(&s, &colour[0]);
    CHECK(!s.reactive_draws && !s.velocity_draws);
    CHECK(!setenv("MML_VK_VELOCITY", "1", 1) && !setenv("MML_VK_REACTIVE", "0", 1));
    off(&velocity_only, &colour[1]);
    CHECK(!velocity_only.reactive_draws && velocity_only.velocity_draws);
    CHECK(!setenv("MML_VK_REACTIVE", "1", 1));
    off(&s, &colour[2]);
    CHECK(s.reactive_draws == 2 && s.velocity_draws == velocity_only.velocity_draws);
    CHECK(s.allocation_bytes >= velocity_only.allocation_bytes + 2*(2*W*2*H) + 4*(2*W*2*H) + 8*(2*W*2*H));
    CHECK(colour[0] == colour[1] && colour[0] == colour[2]);
    printf("switch: colour %08x three times; bytes %zu without, %zu with; draws %u and %u PASS\n", colour[0], velocity_only.allocation_bytes,
           s.allocation_bytes, velocity_only.reactive_draws, s.reactive_draws);
    /* every scale with the depth picture, and the first without: the mask then has every rule but the edge in depth */
    for (unsigned turn = 0, n = 1; turn < 4; n = turn++ ? 2*n : 1) {
        deep = turn > 0;
        CHECK(deep ? !setenv("MML_VK_DEPTH", "1", 1) : !unsetenv("MML_VK_DEPTH"));
        require_card(n);
        colour_ramp(n);
        CHECK(!gpu_vk_read_reactive(0, (u8 *)before));      /* none made yet */
        by_hand();
        steps();
        narrowed();
        thin_kept();
        against_nothing();
        edge_in_depth();
        fine_texture();
        against_backdrop();
        for (unsigned seed = 1; seed <= 12; ++seed) random_pictures(seed), random_edges(seed), random_depths(seed), random_fine(seed), random_backdrops(seed);
        /* refused: no size, outside, no table; the last masks stay */
        CHECK(!gpu_vk_reactive(0, 0, 0, H, &vk_reactive_tables[0], 0, image));
        CHECK(!gpu_vk_reactive(1024*n - 1, 0, 2, 2, &vk_reactive_tables[0], 0, image));
        CHECK(!gpu_vk_reactive(0, 512*n - 1, 2, 2, &vk_reactive_tables[0], 0, image));
        CHECK(!gpu_vk_reactive(0, 0, W, H, NULL, 0, image));
        CHECK(!gpu_vk_read_reactive(2, (u8 *)before));
        /* another size: other images, and no last picture */
        clear(0);
        CHECK(gpu_vk_reactive(0, 0, 8, 8, &vk_reactive_tables[0], 0, image));
        kept = 0;
        by_hand();
        gpu_vk_shutdown();
        printf("%ux %s depth PASS\n", n, deep ? "with" : "without");
    }
    printf("%lu mask pixels compared, %lu of them with more than 2 of 255 for the floats\n", compared, loose);
    CHECK(loose < compared/100);
    puts("reactive mask PASS");
    return 0;
}
