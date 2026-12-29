#include "resolve.h"

#include <math.h>

static int shift(const PcInterpCamera *camera) {
    return camera->shift & 31;
}

static bool same_transform(const PcInterpTransform *a, const PcInterpTransform *b) {
    for (int i = 0; i < 3; i++) {
        if (a->tr[i] != b->tr[i]) return false;
        for (int j = 0; j < 3; j++)
            if (a->r[i][j] != b->r[i][j]) return false;
    }
    return true;
}

static void object_position(const PcInterpVertex *v, double out[3]) {
    for (int i = 0; i < 3; i++) {
        int64_t sum = (int64_t)v->previous->tr[i] * 4096;
        for (int j = 0; j < 3; j++)
            sum += (int64_t)v->previous->r[i][j] * v->model[j];
        out[i] = sum / 4096.0;
    }
}

/* Form the cofactor rows by cyclic cross products. Keeping R in raw
 * units cancels both factors of 4096 in R_old R_now^-1. */
static bool world_position(const PcInterpVertex *v, const PcInterpCamera *old,
                           const PcInterpCamera *now, double out[3]) {
    const int16_t (*r)[3] = now->view.r;
    const int32_t *a = old->view.tr;
    const int32_t *b = now->view.tr;
    int delta = shift(old) - shift(now);
    double cof[3][3], det = 0;
    bool same = delta == 0;
    for (int i = 0; i < 3; i++) {
        int u = (i+1)%3, w = (i+2)%3;
        if (a[i] != b[i]) same = false;
        for (int j = 0; j < 3; j++) {
            int k = (j+1)%3, l = (j+2)%3;
            cof[i][j] = (double)r[u][k]*r[w][l] - (double)r[u][l]*r[w][k];
            if (r[i][j] != old->view.r[i][j]) same = false;
        }
        det += r[i][0] * cof[i][0];
    }
    if (det == 0) return false;
    if (same) return true; /* caller initialized out from the record */
    for (int i = 0; i < 3; i++) {
        double sum = 0;
        for (int j = 0; j < 3; j++) {
            double factor = 0;
            for (int k = 0; k < 3; k++)
                factor += old->view.r[i][k] * cof[j][k];
            sum += factor * (v->view[j] - b[j]);
        }
        out[i] = round(ldexp(sum / det, delta + 12)) / 4096.0 + a[i];
    }
    return true;
}

/* RTPS reciprocal (gte.c), computing just the needed UNR table entry
 * so there is no shared mutable table or GTE state. */
static uint32_t reciprocal(uint32_t h, uint32_t z) {
    while (z < 32768) {
        h *= 2;
        z *= 2;
    }
    unsigned index = (z + 64) / 128;
    unsigned u = (262144 / index + 1) / 2;
    if (u < 257) u = 257;
    unsigned d = (33554560 - z*u) / 256;
    d = (128 + d*u) / 256;
    uint64_t n = ((uint64_t)h*d + 32768) / 65536;
    return n > 131071 ? 131071 : (uint32_t)n;
}

static double clamp(double x, double lo, double hi) {
    return x < lo ? lo : x > hi ? hi : x;
}

static uint32_t pack(double x, double y) {
    uint16_t sx = (int)clamp(floor(x), -1024, 1023);
    uint16_t sy = (int)clamp(floor(y), -1024, 1023);
    return sx | ((uint32_t)sy << 16);
}

static PcInterpScreen project(const PcInterpCamera *c, const double p[3]) {
    double n = reciprocal(c->h, (uint32_t)clamp(p[2], 1, 65535));
    double x = (n * clamp(floor(p[0]), -32768, 32767) + c->offset[0]) / 65536;
    double y = (n * clamp(floor(p[1]), -32768, 32767) + c->offset[1]) / 65536;
    return (PcInterpScreen){x, y, pack(x, y)};
}

double pc_interp_depth(double z, uint16_t h, unsigned shift) {
    double limit = h > 2 ? h / 2.0 : 1;
    return ldexp(z > limit ? z : limit, -(int)(shift & 31));
}

PcInterpMotion pc_interp_resolve(const PcInterpVertex *v, bool recorded,
                                 const PcInterpCamera *old, const PcInterpCamera *now,
                                 PcInterpReason pass) {
    PcInterpMotion m = {.rule = PC_INTERP_NONE, .why = PC_REJECTED, .verdict = pass,
                        .from = v->newest, .to = v->newest};
    double p[3];
    for (int i = 0; i < 3; i++) p[i] = m.previous[i] = v->view[i];
    if (!recorded) {
        m.why = PC_NO_RECORD;
        return m;
    }
    if (pass != PC_INTERP_OK) return m;
    if (!old || !now) {
        m.verdict = PC_INTERP_NO_CAMERA;
        return m;
    }
    if (old->mode != now->mode) {
        m.why = PC_MODE_CHANGE;
        return m;
    }
    if (v->keyed) {
        m.verdict = v->object;
        if (m.verdict != PC_INTERP_OK) return m;
        if (!v->previous) {
            m.verdict = PC_INTERP_NEW_OBJECT;
            return m;
        }
        if (!same_transform(v->previous, &v->current)) object_position(v, p);
    } else if (!world_position(v, old, now, p)) {
        m.why = PC_SINGULAR;
        return m;
    } else if (v->carried[0] || v->carried[1] || v->carried[2]) {
        for (int i = 0; i < 3; i++) {
            double sum = 0;
            for (int j = 0; j < 3; j++) sum += (double)old->view.r[i][j] * v->carried[j];
            p[i] -= ldexp(sum, shift(old) - 12);
        }
    }
    bool stationary = old->h == now->h && old->offset[0] == now->offset[0]
                      && old->offset[1] == now->offset[1];
    for (int i = 0; i < 3; i++) {
        if (!(p[i] >= -2147483648.0 && p[i] < 2147483648.0 &&
              v->view[i] >= -2147483648.0 && v->view[i] < 2147483648.0)) {
            m.why = PC_OUT_OF_RANGE;
            return m;
        }
        if (p[i] != v->view[i]) stationary = false;
    }
    m.rule = v->keyed ? PC_INTERP_KEY : PC_INTERP_WORLD;
    m.why = PC_RESOLVED;
    for (int i = 0; i < 3; i++) m.previous[i] = p[i];
    if (!stationary) m.from = project(old, p);
    m.depth_from = pc_interp_depth(p[2], old->h, old->shift);
    m.depth_to = pc_interp_depth(v->view[2], now->h, now->shift);
    return m;
}

PcInterpScreen pc_interp_blend(const PcInterpMotion *m, double t) {
    if (m->rule == PC_INTERP_NONE || !(t < 1)) return m->to;
    if (t <= 0) return m->from;
    /* Interpolate homogeneous screen coordinates, then divide by depth. */
    double a = (1-t) * m->depth_from, b = t * m->depth_to;
    double w = b / (a+b);
    double x = m->from.x + w * (m->to.x - m->from.x);
    double y = m->from.y + w * (m->to.y - m->from.y);
    return (PcInterpScreen){x, y, pack(x, y)};
}
