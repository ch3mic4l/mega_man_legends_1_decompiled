/* The renderer-neutral flicker module (flicker.h): option selection, CPU classification and near-plane clipping for
 * F1, and the PC-side capture list filled by the game PC_HOOKs. No game memory is written here. */
#include "flicker.h"

#include <math.h>
#include <string.h>

#define PC_FLICKER_NEAR_EPS 1e-9

int pc_flicker_parse(const char *text, u32 *out) {
    u32 mode;

    if (text == NULL) return -1;
    if (strcmp(text, "off") == 0 || strcmp(text, "0") == 0 || strcmp(text, "false") == 0) mode = PC_FLICKER_OFF;
    else if (strcmp(text, "on") == 0 || strcmp(text, "1") == 0 || strcmp(text, "true") == 0 ||
             strcmp(text, "all") == 0 || strcmp(text, "both") == 0) mode = PC_FLICKER_ON;
    else if (strcmp(text, "f1") == 0) mode = PC_FLICKER_F1;
    else if (strcmp(text, "f2") == 0) mode = PC_FLICKER_F2;
    else return -1;
    if (out != NULL) *out = mode;
    return 0;
}

const char *pc_flicker_name(u32 mode) {
    switch (mode & PC_FLICKER_ON) {
        case PC_FLICKER_OFF: return "off";
        case PC_FLICKER_F1: return "f1";
        case PC_FLICKER_F2: return "f2";
        case PC_FLICKER_ON: return "on";
    }
    return "off";
}

u32 pc_flicker_select(const char *config_value, const char *cli_value) {
    u32 mode = PC_FLICKER_OFF;

    if (cli_value != NULL && *cli_value != 0) {
        return pc_flicker_parse(cli_value, &mode) == 0 ? mode : PC_FLICKER_OFF;
    }
    if (config_value != NULL && *config_value != 0) {
        if (pc_flicker_parse(config_value, &mode) == 0) return mode;
    }
    return PC_FLICKER_OFF;
}

static u32 active_mode;

void pc_flicker_set_active(u32 mode) {
    active_mode = mode & PC_FLICKER_ON;
    if (!(active_mode & PC_FLICKER_F1)) pc_flicker_clear_captures();
}

u32 pc_flicker_active(void) {
    return active_mode;
}

int pc_flicker_outside_window(double x, double y) {
    double fx = floor(x), fy = floor(y);
    s32 ix, iy;

    if (!(fx >= -2147483648.0 && fx <= 2147483647.0) || !(fy >= -2147483648.0 && fy <= 2147483647.0)) return 1;
    ix = (s32)fx;
    iy = (s32)fy;
    return ((u32)ix + 0x160u) > 0x400u || ((u32)iy + 0x88u) > 0x400u;
}

static int edge_too_big(const PcFlickerRaw *a, const PcFlickerRaw *b) {
    double dx = a->x - b->x;
    double dy = a->y - b->y;

    if (dx < 0.0) dx = -dx;
    if (dy < 0.0) dy = -dy;
    return dx > 1023.0 || dy > 511.0;
}

static int tri_too_big(const PcFlickerRaw *a, const PcFlickerRaw *b, const PcFlickerRaw *c) {
    return edge_too_big(a, b) || edge_too_big(b, c) || edge_too_big(c, a);
}

int pc_flicker_too_big(const PcFlickerRaw *v, u32 n) {
    if (v == NULL || n < 3) return 0;
    if (tri_too_big(&v[0], &v[1], &v[2])) return 1;
    if (n >= 4 && tri_too_big(&v[1], &v[2], &v[3])) return 1;
    return 0;
}

void pc_flicker_classify(const PcFlickerRaw *v, u32 n, double near_threshold, int winding_nonpositive, u32 *out) {
    u32 reasons = PC_FLICKER_REASON_NONE;
    u32 i;

    if (out == NULL) return;
    if (v != NULL && n != 0) {
        for (i = 0; i < n; i++) {
            if (near_threshold > 0.0 && v[i].depth < near_threshold) reasons |= PC_FLICKER_REASON_NEAR;
            if (v[i].x < -1024.0 || v[i].x > 1023.0 || v[i].y < -1024.0 || v[i].y > 1023.0)
                reasons |= PC_FLICKER_REASON_SATURATED;
            if (pc_flicker_outside_window(v[i].x, v[i].y)) reasons |= PC_FLICKER_REASON_WINDOW;
        }
        if (pc_flicker_too_big(v, n)) reasons |= PC_FLICKER_REASON_TOO_BIG;
    }
    if (winding_nonpositive) reasons |= PC_FLICKER_REASON_WINDING;
    *out = reasons;
}

static PcFlickerVertex homog_vertex(const PcFlickerVertex *v) {
    PcFlickerVertex o = *v;

    if (!o.hw_valid) {
        o.hz = o.depth;
        o.hx = o.x * o.depth;
        o.hy = o.y * o.depth;
        o.hw_valid = 1;
    }
    return o;
}

static PcFlickerVertex clip_intersect(const PcFlickerVertex *a, const PcFlickerVertex *b, double near_depth) {
    PcFlickerVertex o;
    double denom = b->hz - a->hz;
    double t = denom != 0.0 ? (near_depth - a->hz) / denom : 0.0;
    double hz, hx, hy;

    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    /* homogeneous coordinates, depth and attributes are linear in camera-space Z */
    hz = a->hz + (b->hz - a->hz) * t;
    hx = a->hx + (b->hx - a->hx) * t;
    hy = a->hy + (b->hy - a->hy) * t;
    if (fabs(hz) < PC_FLICKER_NEAR_EPS) hz = hz < 0.0 ? -PC_FLICKER_NEAR_EPS : PC_FLICKER_NEAR_EPS;
    o.hz = hz;
    o.hx = hx;
    o.hy = hy;
    o.x = hx / hz;
    o.y = hy / hz;
    o.depth = hz < 0.0 ? 0.0 : hz > 1.0 ? 1.0 : hz;
    o.hw_valid = 1;
    o.u = a->u + (b->u - a->u) * t;
    o.v = a->v + (b->v - a->v) * t;
    o.r = (float)(a->r + (b->r - a->r) * t);
    o.g = (float)(a->g + (b->g - a->g) * t);
    o.b = (float)(a->b + (b->b - a->b) * t);
    return o;
}

int pc_flicker_clip_triangle(const PcFlickerVertex in[3], double near_depth, PcFlickerVertex out[2][3]) {
    PcFlickerVertex poly[4];
    PcFlickerVertex v[3];
    int n = 0, i, ntris = 0;
    int all_in = 1;

    if (in == NULL || out == NULL) return 0;
    if (near_depth <= 0.0) near_depth = PC_FLICKER_CLIP_NEAR;
    for (i = 0; i < 3; i++) {
        v[i] = homog_vertex(&in[i]);
        if (v[i].hz < near_depth) all_in = 0;
    }
    if (all_in) {
        for (i = 0; i < 3; i++) {
            out[0][i] = in[i];
            out[0][i].x = in[i].x;
            out[0][i].y = in[i].y;
            out[0][i].depth = in[i].depth;
            out[0][i].hx = v[i].hx;
            out[0][i].hy = v[i].hy;
            out[0][i].hz = v[i].hz;
            out[0][i].hw_valid = 1;
        }
        return 1;
    }
    for (i = 0; i < 3; i++) {
        const PcFlickerVertex *a = &v[i];
        const PcFlickerVertex *b = &v[(i + 1) % 3];
        int ain = a->hz >= near_depth;
        int bin = b->hz >= near_depth;

        if (ain) poly[n++] = *a;
        if (ain != bin) {
            if (n < 4) poly[n++] = clip_intersect(a, b, near_depth);
        }
    }
    if (n < 3) return 0;
    for (i = 1; i + 1 < n && ntris < 2; i++) {
        out[ntris][0] = poly[0];
        out[ntris][1] = poly[i];
        out[ntris][2] = poly[i + 1];
        ntris++;
    }
    return ntris;
}

/* ---- capture list ------------------------------------------------------------------------------------------- */

static PcFlickerCapture captures[PC_FLICKER_MAX_CAPTURES];
static u32 capture_count;
static u32 capture_dropped;

void pc_flicker_clear_captures(void) {
    capture_count = 0;
    capture_dropped = 0;
}

u32 pc_flicker_capture_dropped(void) {
    return capture_dropped;
}

u32 pc_flicker_capture_count(void) {
    return capture_count;
}

const PcFlickerCapture *pc_flicker_capture_at(u32 index) {
    return index < capture_count ? &captures[index] : NULL;
}

int pc_flicker_capture_polygon(const u32 *words, u32 nwords, const PcFlickerRaw *verts, u32 nverts, u32 reason) {
    PcFlickerCapture *c;
    u32 i;

    if (!(active_mode & PC_FLICKER_F1)) return 0;
    if (words == NULL || verts == NULL || nwords < 4u || nwords > PC_FLICKER_MAX_WORDS || nverts < 3u ||
        nverts > PC_FLICKER_MAX_VERTS) {
        capture_dropped++;
        return 0;
    }
    if (capture_count >= PC_FLICKER_MAX_CAPTURES) {
        capture_dropped++;
        return 0;
    }
    c = &captures[capture_count++];
    memset(c, 0, sizeof(*c));
    for (i = 0; i < nwords; i++) c->words[i] = words[i];
    c->nwords = nwords;
    for (i = 0; i < nverts; i++) c->verts[i] = verts[i];
    c->nverts = nverts;
    c->reason = reason;
    c->semi = (int)((words[0] >> 25) & 1u);
    for (i = 0; i < nverts; i++) c->sort_depth += verts[i].depth;
    c->sort_depth /= (double)nverts;
    return 1;
}
