/* FSR 1 over the finished picture (fsr1.h). EASU and RCAS are a C port of AMD's shader source:
 * https://github.com/GPUOpen-Effects/FidelityFX-FSR, ffx-fsr/ffx_fsr1.h (and three approximations of ffx-fsr/ffx_a.h) at commit
 * a21ffb8f6c13233ba336352bdff293894c706575, under this licence:
 *
 * Copyright (c) 2021 Advanced Micro Devices, Inc. All rights reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 *
 * End of the licence. What differs from the shader: four pixels at a time; the edge direction and length of each source pixel are worked
 * out once per picture instead of at each output pixel; and RCAS follows EASU row by row, without a picture in between. */
#include "fsr1.h"

#include "../options/option_table.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifdef __SSE__
#include <xmmintrin.h>
#endif

#define UPSCALER_FSR1 1 /* the value of graphics.upscaler */

#define PAD 3     /* source pixels repeated outside each side of the picture: the taps reach 2 beyond the edge pixels */
#define LANES 4
#define SHARPNESS 0.8408964f     /* 2^-0.25: RCAS's sharpness of AMD's own sample (0.25 stops under the full one) */
#define LOBE_LIMIT (0.25f - 1.0f / 16.0f)

typedef float Vec __attribute__((vector_size(16)));
typedef float VecAt __attribute__((vector_size(16), aligned(4), may_alias)); /* anywhere in a row */
typedef u32 Bits __attribute__((vector_size(16)));
typedef s32 Ints __attribute__((vector_size(16)));

enum {RED, GREEN, BLUE, DIR_X, DIR_Y, LENGTH, PLANES};

/* Output pixels from `x` on (to the next run's) that lie between the same two source columns, `column` and the one after it. */
typedef struct {
    int x, column;
} Run;

struct PcFsr1 {
    int in_w, in_h, out_w, out_h;
    int stride;
    float *plane[PLANES]; /* each at the picture's first pixel, inside its padding */
    float *planes;
    float *across; /* per output column: how far it lies towards the right source column */
    Run *run;
    int runs;
    float *lines;      /* per worker: three rows of EASU's result, red, green and blue each */
    size_t line, work; /* floats per row and per worker */
};

static const char *refusal;

static const char *check(int value) {
    return value == UPSCALER_FSR1 ? refusal : NULL;
}

int pc_fsr1_on(void) {
    return pc_option(PC_OPT_UPSCALER) == UPSCALER_FSR1;
}

void pc_fsr1_install(void) {
    pc_option_set_check(PC_OPT_UPSCALER, check);
}

void pc_fsr1_refuse(const char *reason) {
    refusal = reason;
}

static inline Vec all(float f) {
    return (Vec){f, f, f, f};
}

static inline Vec load(const float *p) {
    return *(const VecAt *)p;
}

static inline void store(float *p, Vec v) {
    *(VecAt *)p = v;
}

static inline Vec pick(Bits mask, Vec yes, Vec no) {
    return (Vec)(((Bits)yes & mask) | ((Bits)no & ~mask));
}

static inline Vec min(Vec a, Vec b) {
#ifdef __SSE__
    return _mm_min_ps(a, b);
#else
    return pick((Bits)(a < b), a, b);
#endif
}

static inline Vec max(Vec a, Vec b) {
#ifdef __SSE__
    return _mm_max_ps(a, b);
#else
    return pick((Bits)(a > b), a, b);
#endif
}

static inline Vec size_of(Vec a) {
    return (Vec)((Bits)a & 0x7FFFFFFFu);
}

/* ffx_a.h's APrxLoRcpF1, APrxMedRcpF1 and APrxLoRsqF1: 1/a (rough and better) and 1/sqrt(a) */
static inline Vec rcp_low(Vec a) {
    return (Vec)(0x7EF07EBBu - (Bits)a);
}

static inline Vec rcp_medium(Vec a) {
    Vec b = (Vec)(0x7EF19FFFu - (Bits)a);

    return b * (-b * a + 2.0f);
}

static inline Vec rsqrt_low(Vec a) {
    return (Vec)(0x5F347D74u - ((Bits)a >> 1));
}

PcFsr1 *pc_fsr1_new(int in_w, int in_h, int out_w, int out_h, int workers) {
    PcFsr1 *f = calloc(1, sizeof(*f));
    size_t plane;
    float step, start;
    int i, x, last = -2;

    if (f == NULL) return NULL;
    f->in_w = in_w;
    f->in_h = in_h;
    f->out_w = out_w;
    f->out_h = out_h;
    f->stride = in_w + 2 * PAD;
    plane = (size_t)f->stride * (size_t)(in_h + 2 * PAD);
    f->line = (size_t)out_w + 1 + LANES; /* a black pixel before the row; one and what the last four overrun after it */
    f->work = f->line * 3 * 3;
    f->planes = calloc(plane * PLANES + LANES, sizeof(float));
    f->across = calloc((size_t)out_w + LANES, sizeof(float));
    f->run = calloc((size_t)in_w + 2, sizeof(*f->run));
    f->lines = malloc(f->work * (size_t)workers * sizeof(float));
    if (f->planes == NULL || f->across == NULL || f->run == NULL || f->lines == NULL) {
        pc_fsr1_free(f);
        return NULL;
    }
    for (i = 0; i < PLANES; i++) {
        f->plane[i] = f->planes + plane * (size_t)i + PAD * f->stride + PAD;
    }
    step = (float)in_w * (1.0f / (float)out_w);
    start = 0.5f * (float)in_w * (1.0f / (float)out_w) - 0.5f;
    for (x = 0; x < out_w; x++) {
        float at = (float)x * step + start, column = floorf(at);

        f->across[x] = at - column;
        if ((int)column != last) {
            last = (int)column;
            f->run[f->runs++] = (Run){x, last};
        }
    }
    f->run[f->runs].x = out_w;
    return f;
}

void pc_fsr1_free(PcFsr1 *f) {
    if (f == NULL) return;
    free(f->planes);
    free(f->across);
    free(f->run);
    free(f->lines);
    free(f);
}

/* FsrEasuSetF for one axis: how much an edge runs across it (0: a thin line or nothing, 1: a clean step), squared. */
static float edge_length(float before, float here, float after) {
    float most = fmaxf(fabsf(after - here), fabsf(here - before));
    u32 bits;
    float r;

    memcpy(&bits, &most, sizeof(bits));
    bits = 0x7EF07EBBu - bits;
    memcpy(&r, &bits, sizeof(r));
    r = fminf(fabsf(after - before) * r, 1.0f);
    return r * r;
}

void pc_fsr1_picture(PcFsr1 *f, const u8 *rgb) {
    int stride = f->stride, x, y, c;
    float *luma = f->plane[LENGTH]; /* the brightness first, then the lengths, a row behind the last use */
    float held[2][f->in_w + 2];

    for (y = -PAD; y < f->in_h + PAD; y++) {
        const u8 *row = rgb + (size_t)(y < 0 ? 0 : y >= f->in_h ? f->in_h - 1 : y) * (size_t)f->in_w * 3;

        for (x = -PAD; x < f->in_w + PAD; x++) {
            const u8 *p = row + (x < 0 ? 0 : x >= f->in_w ? f->in_w - 1 : x) * 3;
            int at = y * stride + x;

            for (c = RED; c <= BLUE; c++) f->plane[c][at] = (float)p[c] * (1.0f / 255.0f);
            luma[at] = f->plane[BLUE][at] * 0.5f + (f->plane[RED][at] * 0.5f + f->plane[GREEN][at]);
        }
    }
    for (y = -1; y <= f->in_h; y++) {
        for (x = -1; x <= f->in_w; x++) {
            const float *p = luma + y * stride + x;
            int at = y * stride + x;

            f->plane[DIR_X][at] = p[1] - p[-1];
            f->plane[DIR_Y][at] = p[stride] - p[-stride];
            held[y & 1][x + 1] = edge_length(p[-1], p[0], p[1]) + edge_length(p[-stride], p[0], p[stride]);
        }
        /* the row above is not read again */
        if (y >= 0) memcpy(luma + (y - 1) * stride - 1, held[(y - 1) & 1], sizeof(held[0]));
    }
    memcpy(luma + f->in_h * stride - 1, held[f->in_h & 1], sizeof(held[0]));
}

/* The filter's shape for four output pixels (FsrEasuF): turned along the edge, stretched, and cut off at `clip`. */
typedef struct {
    Vec dir_x, dir_y, len_x, len_y, lobe, clip;
} Shape;

typedef struct {
    Vec r, g, b, weight;
} Sum;

static inline __attribute__((always_inline)) void tap(const PcFsr1 *f, Sum *sum, const Shape *s, Vec off_x, Vec off_y, int at) {
    Vec x = (off_x * s->dir_x + off_y * s->dir_y) * s->len_x;
    Vec y = (off_x * -s->dir_y + off_y * s->dir_x) * s->len_y;
    Vec d2 = min(x * x + y * y, s->clip);
    Vec base = (2.0f / 5.0f) * d2 - 1.0f;
    Vec window = s->lobe * d2 - 1.0f;
    Vec w;

    base = (25.0f / 16.0f) * (base * base) - (25.0f / 16.0f - 1.0f);
    w = base * (window * window);
    sum->r += w * f->plane[RED][at];
    sum->g += w * f->plane[GREEN][at];
    sum->b += w * f->plane[BLUE][at];
    sum->weight += w;
}

/* One colour of FsrEasuF's result: the average, kept between the four nearest pixels. */
static inline Vec resolve(const float *p, int at, int stride, Vec sum, Vec weight) {
    float a = fminf(p[at], p[at + 1]), b = fminf(p[at + stride], p[at + stride + 1]);
    float c = fmaxf(p[at], p[at + 1]), d = fmaxf(p[at + stride], p[at + stride + 1]);

    return min(all(fmaxf(c, d)), max(all(fminf(a, b)), sum / weight));
}

/* EASU: row y of the enlarged picture, with a black pixel on either side for RCAS. */
static void easu_row(const PcFsr1 *f, int y, float *row) {
    float *red = row + 1, *green = red + f->line, *blue = green + f->line;
    float down = (float)y * ((float)f->in_h * (1.0f / (float)f->out_h)) + (0.5f * (float)f->in_h * (1.0f / (float)f->out_h) - 0.5f);
    float top = floorf(down);
    int stride = f->stride, i, x;

    down -= top;
    for (i = 0; i < f->runs; i++) {
        /* the pixels around, as AMD names them:  b c
         *                                      e f g h
         *                                      i j k l
         *                                        n o    */
        int at = (int)top * stride + f->run[i].column; /* f */

        for (x = f->run[i].x; x < f->run[i + 1].x; x += LANES) {
            Vec px = load(f->across + x), py = all(down);
            Vec wf = (1.0f - px) * (1.0f - py), wg = px * (1.0f - py), wj = (1.0f - px) * py, wk = px * py;
            const float *p = f->plane[DIR_X] + at;
            Vec dir_x = wf * p[0] + wg * p[1] + wj * p[stride] + wk * p[stride + 1], dir_y, len, r, stretch;
            Bits flat;
            Shape s;
            Sum sum = {0};

            p = f->plane[DIR_Y] + at;
            dir_y = wf * p[0] + wg * p[1] + wj * p[stride] + wk * p[stride + 1];
            p = f->plane[LENGTH] + at;
            len = wf * p[0] + wg * p[1] + wj * p[stride] + wk * p[stride + 1];

            r = dir_x * dir_x + dir_y * dir_y;
            flat = (Bits)(r < 1.0f / 32768.0f);
            r = pick(flat, all(1.0f), rsqrt_low(r));
            s.dir_x = pick(flat, all(1.0f), dir_x) * r;
            s.dir_y = dir_y * r;
            len *= 0.5f;
            len *= len;
            stretch = (s.dir_x * s.dir_x + s.dir_y * s.dir_y) * rcp_low(max(size_of(s.dir_x), size_of(s.dir_y)));
            s.len_x = 1.0f + (stretch - 1.0f) * len;
            s.len_y = 1.0f - 0.5f * len;
            s.lobe = 0.5f + (1.0f / 4.0f - 0.04f - 0.5f) * len;
            s.clip = rcp_low(s.lobe);

            tap(f, &sum, &s, 0.0f - px, -1.0f - py, at - stride);         /* b */
            tap(f, &sum, &s, 1.0f - px, -1.0f - py, at - stride + 1);     /* c */
            tap(f, &sum, &s, -1.0f - px, 1.0f - py, at + stride - 1);     /* i */
            tap(f, &sum, &s, 0.0f - px, 1.0f - py, at + stride);          /* j */
            tap(f, &sum, &s, 0.0f - px, 0.0f - py, at);                   /* f */
            tap(f, &sum, &s, -1.0f - px, 0.0f - py, at - 1);              /* e */
            tap(f, &sum, &s, 1.0f - px, 1.0f - py, at + stride + 1);      /* k */
            tap(f, &sum, &s, 2.0f - px, 1.0f - py, at + stride + 2);      /* l */
            tap(f, &sum, &s, 2.0f - px, 0.0f - py, at + 2);               /* h */
            tap(f, &sum, &s, 1.0f - px, 0.0f - py, at + 1);               /* g */
            tap(f, &sum, &s, 1.0f - px, 2.0f - py, at + 2 * stride + 1);  /* o */
            tap(f, &sum, &s, 0.0f - px, 2.0f - py, at + 2 * stride);      /* n */

            /* past the run's end these are wrong, and the next run writes over them */
            store(red + x, resolve(f->plane[RED], at, stride, sum.r, sum.weight));
            store(green + x, resolve(f->plane[GREEN], at, stride, sum.g, sum.weight));
            store(blue + x, resolve(f->plane[BLUE], at, stride, sum.b, sum.weight));
        }
    }
    red[-1] = green[-1] = blue[-1] = 0.0f;
    red[f->out_w] = green[f->out_w] = blue[f->out_w] = 0.0f;
}

/* FsrRcasF for one colour: the strongest sharpening (a negative weight) that keeps the result within black and white. The shader divides
 * by 0 at a black or white ring and lets max() drop the NaN; here that side is left out. */
static inline Vec lobe_of(Vec up, Vec left, Vec here, Vec right, Vec below) {
    Vec low = min(min(min(up, left), right), below), high = max(max(max(up, left), right), below);
    Vec black = min(low, here) / (4.0f * high), white = (1.0f - max(high, here)) / (4.0f * low - 4.0f);

    return max(pick((Bits)(high > 0.0f), -black, all(-1.0f)), pick((Bits)(low < 1.0f), white, all(-1.0f)));
}

static inline Bits byte_of(Vec v) {
    return (Bits)__builtin_convertvector(min(max(v, all(0.0f)), all(1.0f)) * 255.0f + 0.5f, Ints);
}

/* RCAS: a row of the result from three rows of EASU's. */
static void rcas_row(const PcFsr1 *f, const float *above, const float *row, const float *under, u8 *out) {
    int x, c;

    for (x = 0; x < f->out_w; x += LANES) {
        Vec up[3], left[3], here[3], right[3], below[3], lobe = all(-1.0f), scale;
        Bits word = {0};
        int count = f->out_w - x < LANES ? f->out_w - x : LANES;

        for (c = 0; c < 3; c++) {
            size_t at = f->line * (size_t)c + 1 + (size_t)x;

            up[c] = load(above + at);
            left[c] = load(row + at - 1);
            here[c] = load(row + at);
            right[c] = load(row + at + 1);
            below[c] = load(under + at);
            lobe = max(lobe, lobe_of(up[c], left[c], here[c], right[c], below[c]));
        }
        lobe = max(all(-LOBE_LIMIT), min(lobe, all(0.0f))) * SHARPNESS;
        scale = rcp_medium(4.0f * lobe + 1.0f);
        for (c = 0; c < 3; c++) {
            word = (word << 8) | byte_of((lobe * up[c] + lobe * left[c] + lobe * below[c] + lobe * right[c] + here[c]) * scale);
        }
        word |= 0xFFu << 24; /* opaque */
        memcpy(out + (size_t)x * 4, &word, (size_t)count * 4);
    }
}

void pc_fsr1_rows(PcFsr1 *f, int worker, int first, int end, void *out, size_t pitch) {
    size_t size = f->line * 3;
    float *base = f->lines + f->work * (size_t)worker, *line[3] = {base, base + size, base + 2 * size};
    int y, i;

    /* beyond the picture RCAS reads black, as the shader does */
    for (i = 0; i < 2; i++) {
        if (first - 1 + i < 0) {
            memset(line[i], 0, size * sizeof(float));
        } else {
            easu_row(f, first - 1 + i, line[i]);
        }
    }
    for (y = first; y < end; y++) {
        float *above = line[0];

        if (y + 1 < f->out_h) {
            easu_row(f, y + 1, line[2]);
        } else {
            memset(line[2], 0, size * sizeof(float));
        }
        rcas_row(f, line[0], line[1], line[2], (u8 *)out + pitch * (size_t)y);
        line[0] = line[1];
        line[1] = line[2];
        line[2] = above;
    }
}
