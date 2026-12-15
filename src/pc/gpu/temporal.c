/* Shared temporal-upscaler inputs (temporal.h): camera reprojection from depth, object-keyed motion, jitter,
 * reactive-mask policy and history reset policy. Pure C; never writes game memory or GTE state. */
#include "temporal.h"

#include <math.h>
#include <string.h>

#define PC_TEMPORAL_OBJ_BUCKETS (PC_TEMPORAL_OBJECT_CAPACITY / 4u)
#define PC_TEMPORAL_OBJ_WAYS 4u

static uint32_t external_reset;

void pc_temporal_camera_init(PcTemporalCamera *c) {
    double d = 1.0;

    if (c == NULL) return;
    memset(c, 0, sizeof(*c));
    c->rot[0] = c->rot[4] = c->rot[8] = d;
    c->h = 384.0;
    c->ofx = 160.0;
    c->ofy = 120.0;
    /* Deliberately invalid until captured: a default snapshot must not be treated as a real camera. */
    c->valid = 0;
}

void pc_temporal_camera_from_ctrl(PcTemporalCamera *c, const uint32_t ctrl[32]) {
    int r, col;

    if (c == NULL) return;
    memset(c, 0, sizeof(*c));
    if (ctrl == NULL) return;
    for (r = 0; r < 3; r++) {
        for (col = 0; col < 3; col++) {
            int k = r * 3 + col;
            uint32_t w = ctrl[k / 2];
            int16_t v = (int16_t)((k & 1) ? (uint16_t)(w >> 16) : (uint16_t)(w & 0xFFFFu));
            c->rot[k] = (double)v / 4096.0;
        }
        c->tr[r] = (double)(int32_t)ctrl[5 + r];
    }
    c->h = (double)(int16_t)(uint16_t)(ctrl[26] & 0xFFFFu);
    c->ofx = (double)(int32_t)ctrl[24] / 65536.0;
    c->ofy = (double)(int32_t)ctrl[25] / 65536.0;
    c->valid = c->h > 0.0 && isfinite(c->h) && isfinite(c->ofx) && isfinite(c->ofy);
}

void pc_temporal_capture_camera_matrix(PcTemporalCamera *c, const uint32_t matrix_words[8], const uint32_t ctrl[32]) {
    uint32_t local[32];
    int i;

    if (ctrl != NULL) memcpy(local, ctrl, sizeof(local));
    else memset(local, 0, sizeof(local));
    if (matrix_words != NULL) {
        for (i = 0; i < 8; i++) local[i] = matrix_words[i];
    }
    pc_temporal_camera_from_ctrl(c, local);
}

int pc_temporal_camera_motion(const PcTemporalCamera *cur, const PcTemporalCamera *prev, double sx, double sy,
                              double depth, PcTemporalMotion *out) {
    double z, cx, cy, dx, dy, dz, wx, wy, wz, px, py, pz, psx, psy;
    PcTemporalMotion m;

    memset(&m, 0, sizeof(m));
    if (out != NULL) *out = m;
    if (cur == NULL || prev == NULL || !cur->valid || !prev->valid) return 0;
    if (!isfinite(sx) || !isfinite(sy) || !isfinite(depth)) return 0;
    /* depth 1.0 is R2's fallback/miss and far plane (z = 65535 is the clamp): reprojection is not trustworthy. */
    if (depth <= 0.0 || depth >= 0.9995) return 0;
    z = depth * 65535.0;
    if (!(z > 0.5)) return 0;
    if (cur->h <= 0.0 || prev->h <= 0.0) return 0;

    /* Current camera-space point from the projected screen pixel and linear GTE depth (SZ3). */
    cx = (sx - cur->ofx) / cur->h * z;
    cy = (sy - cur->ofy) / cur->h * z;
    dx = cx - cur->tr[0];
    dy = cy - cur->tr[1];
    dz = z - cur->tr[2];
    /* world = R_cur^T * (p_cur - T_cur) */
    wx = cur->rot[0] * dx + cur->rot[3] * dy + cur->rot[6] * dz;
    wy = cur->rot[1] * dx + cur->rot[4] * dy + cur->rot[7] * dz;
    wz = cur->rot[2] * dx + cur->rot[5] * dy + cur->rot[8] * dz;
    /* p_prev = R_prev * world + T_prev */
    px = prev->rot[0] * wx + prev->rot[1] * wy + prev->rot[2] * wz + prev->tr[0];
    py = prev->rot[3] * wx + prev->rot[4] * wy + prev->rot[5] * wz + prev->tr[1];
    pz = prev->rot[6] * wx + prev->rot[7] * wy + prev->rot[8] * wz + prev->tr[2];
    if (!(pz > 0.5) || !isfinite(px) || !isfinite(py) || !isfinite(pz)) return 0;
    psx = prev->ofx + prev->h * px / pz;
    psy = prev->ofy + prev->h * py / pz;
    if (!isfinite(psx) || !isfinite(psy)) return 0;
    m.prev_x = psx;
    m.prev_y = psy;
    m.x = psx - sx;
    m.y = psy - sy;
    m.valid = 1;
    if (out != NULL) *out = m;
    return 1;
}

double pc_temporal_motion_to_pixels(double delta_ps1, uint32_t input_size, uint32_t display_size) {
    if (display_size == 0u || input_size == 0u) return 0.0;
    return delta_ps1 * (double)input_size / (double)display_size;
}

int pc_temporal_camera_discontinuity(const PcTemporalCamera *cur, const PcTemporalCamera *prev) {
    double trace = 0.0, cos_angle, dx, dy, dz, hscale;
    int i, j;

    if (cur == NULL || prev == NULL || !cur->valid || !prev->valid) return 1;
    /* trace(R_cur^T R_prev) = sum over columns of dot(column_cur, column_prev). */
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            trace += cur->rot[j * 3 + i] * prev->rot[j * 3 + i];
    cos_angle = (trace - 1.0) * 0.5;
    if (!isfinite(cos_angle) || cos_angle < 0.25) return 1;   /* more than ~75 degrees in one pass */
    dx = cur->tr[0] - prev->tr[0];
    dy = cur->tr[1] - prev->tr[1];
    dz = cur->tr[2] - prev->tr[2];
    if (dx * dx + dy * dy + dz * dz > 16384.0 * 16384.0) return 1;
    hscale = fabs(cur->h) > fabs(prev->h) ? fabs(cur->h) : fabs(prev->h);
    if (hscale <= 0.0 || fabs(cur->h - prev->h) > hscale * 0.25) return 1;
    if (fabs(cur->ofx - prev->ofx) > 160.0 || fabs(cur->ofy - prev->ofy) > 160.0) return 1;
    return 0;
}

static double halton(uint32_t index, uint32_t base) {
    double f = 1.0, r = 0.0;

    while (index != 0u) {
        f /= (double)base;
        r += f * (double)(index % base);
        index /= base;
    }
    return r;
}

void pc_temporal_jitter_offset(uint32_t frame, double *jx, double *jy) {
    double x = halton(frame + 1u, 2u) - 0.5;
    double y = halton(frame + 1u, 3u) - 0.5;

    if (jx != NULL) *jx = x;
    if (jy != NULL) *jy = y;
}

void pc_temporal_state_init(PcTemporalState *s) {
    if (s == NULL) return;
    memset(s, 0, sizeof(*s));
    pc_temporal_camera_init(&s->current);
    pc_temporal_camera_init(&s->previous);
    s->reset_requested = 1;
    s->reset_reasons = PC_TEMPORAL_RESET_FIRST;
}

void pc_temporal_state_request_reset(PcTemporalState *s, uint32_t reason) {
    if (s == NULL) return;
    s->reset_requested = 1;
    s->reset_reasons |= reason;
}

void pc_temporal_note_reset(uint32_t reason) {
    external_reset |= reason != 0u ? reason : PC_TEMPORAL_RESET_FORCE;
}

uint32_t pc_temporal_take_pending_reset(void) {
    uint32_t r = external_reset;
    external_reset = 0;
    return r;
}

int pc_temporal_state_begin_frame(PcTemporalState *s, const PcTemporalCamera *cam, uint32_t area_x, uint32_t area_y,
                                  uint32_t area_w, uint32_t area_h, int32_t scene) {
    uint32_t reasons = 0;
    uint32_t ext;
    int reset;

    if (s == NULL) return 0;
    if (cam == NULL) {
        PcTemporalCamera fallback;
        pc_temporal_camera_init(&fallback);
        cam = &fallback;
    }
    ext = pc_temporal_take_pending_reset();
    reasons |= ext;
    if (s->reset_requested) reasons |= s->reset_reasons != 0u ? s->reset_reasons : PC_TEMPORAL_RESET_FORCE;
    if (!s->have_previous) reasons |= PC_TEMPORAL_RESET_FIRST;
    if (s->have_previous && (s->area_x != area_x || s->area_y != area_y || s->area_w != area_w || s->area_h != area_h))
        reasons |= PC_TEMPORAL_RESET_AREA;
    if (s->have_previous && s->scene != scene) reasons |= PC_TEMPORAL_RESET_SCENE;
    if (s->have_previous && pc_temporal_camera_discontinuity(cam, &s->current)) reasons |= PC_TEMPORAL_RESET_CUT;
    reset = reasons != 0u;
    if (reset) {
        s->previous = *cam;
        s->current = *cam;
        s->frame_index = 0u;
        s->jitter_x = s->jitter_y = 0.0;
        s->frame_reset = 1;
        s->reset_reasons = reasons;
        s->reset_count++;
    } else {
        s->previous = s->current;
        s->current = *cam;
        s->frame_index++;
        pc_temporal_jitter_offset(s->frame_index, &s->jitter_x, &s->jitter_y);
        s->frame_reset = 0;
        s->reset_reasons = 0u;
    }
    s->have_previous = 1;
    s->area_x = area_x;
    s->area_y = area_y;
    s->area_w = area_w;
    s->area_h = area_h;
    s->scene = scene;
    s->reset_requested = 0;
    s->frames++;
    s->serial++;
    return reset;
}

void pc_temporal_state_snapshot(const PcTemporalState *s, PcTemporalFrame *out) {
    if (out == NULL) return;
    memset(out, 0, sizeof(*out));
    if (s == NULL) return;
    out->current = s->current;
    out->previous = s->previous;
    out->jitter_x = s->jitter_x;
    out->jitter_y = s->jitter_y;
    out->reset = s->frame_reset;
    out->valid = s->have_previous;
    out->area_x = s->area_x;
    out->area_y = s->area_y;
    out->area_w = s->area_w;
    out->area_h = s->area_h;
    out->serial = s->serial;
}

void pc_temporal_fill_uniforms(PcTemporalUniforms *u, const PcTemporalState *s, int reset, uint32_t area_x,
                               uint32_t area_y, uint32_t area_w, uint32_t area_h, uint32_t in_w, uint32_t in_h,
                               int reactive_mask) {
    int i;

    if (u == NULL) return;
    memset(u, 0, sizeof(*u));
    if (s != NULL) {
        for (i = 0; i < 9; i++) {
            u->cur_rot[i] = (float)s->current.rot[i];
            u->prev_rot[i] = (float)s->previous.rot[i];
        }
        for (i = 0; i < 3; i++) {
            u->cur_tr[i] = (float)s->current.tr[i];
            u->prev_tr[i] = (float)s->previous.tr[i];
        }
        u->cur_proj[0] = (float)s->current.h;
        u->cur_proj[1] = (float)s->current.ofx;
        u->cur_proj[2] = (float)s->current.ofy;
        u->prev_proj[0] = (float)s->previous.h;
        u->prev_proj[1] = (float)s->previous.ofx;
        u->prev_proj[2] = (float)s->previous.ofy;
        u->jitter_x = (float)s->jitter_x;
        u->jitter_y = (float)s->jitter_y;
    } else {
        for (i = 0; i < 9; i++) {
            u->cur_rot[i] = u->prev_rot[i] = (i % 4 == 0) ? 1.0f : 0.0f;
        }
        u->cur_proj[0] = u->prev_proj[0] = 384.0f;
        u->cur_proj[1] = u->prev_proj[1] = 160.0f;
        u->cur_proj[2] = u->prev_proj[2] = 120.0f;
    }
    u->area_x = (float)area_x;
    u->area_y = (float)area_y;
    u->area_w = (float)area_w;
    u->area_h = (float)area_h;
    u->vram_w = 1024.0f;
    u->vram_h = 512.0f;
    u->in_w = (float)in_w;
    u->in_h = (float)in_h;
    u->reset = reset ? 1u : 0u;
    u->flags = (reactive_mask ? 1u : 0u) | 2u;   /* object motion is supported by the shader */
}

float pc_temporal_reactive_for(int r2_hit, int is_2d, int semi, int motion_miss) {
    if (is_2d || !r2_hit || motion_miss) return 1.0f;
    if (semi) return 0.5f;
    return 0.0f;
}

/* ---- moving-object key table -------------------------------------------------------------------------------- */

typedef struct {
    const void *object_record;
    const void *vertex_source;
    double cur_x, cur_y, cur_depth;
    double prev_x, prev_y, prev_depth;
    uint32_t cur_gen;
    uint8_t valid, has_cur, has_prev;
} PcTemporalObjSlot;

static PcTemporalObjSlot obj_buckets[PC_TEMPORAL_OBJ_BUCKETS][PC_TEMPORAL_OBJ_WAYS];
static uint32_t obj_gen = 1u;
static PcTemporalObjectStats obj_stats;

static uint32_t obj_bucket(const void *object_record, const void *vertex_source) {
    uint64_t x = (uint64_t)(uintptr_t)object_record * 0x9E3779B97F4A7C15ULL;
    uint64_t y = (uint64_t)(uintptr_t)vertex_source * 0xBF58476D1CE4E5B9ULL;

    x ^= y + 0x94D049BB133111EBULL + (x << 6) + (x >> 2);
    x ^= x >> 30;
    x *= 0xBF58476D1CE4E5B9ULL;
    x ^= x >> 27;
    x *= 0x94D049BB133111EBULL;
    x ^= x >> 31;
    return (uint32_t)(x & (PC_TEMPORAL_OBJ_BUCKETS - 1u));
}

void pc_temporal_object_reset(void) {
    memset(obj_buckets, 0, sizeof(obj_buckets));
    obj_gen = 1u;
    memset(&obj_stats, 0, sizeof(obj_stats));
    obj_stats.capacity = PC_TEMPORAL_OBJECT_CAPACITY;
}

void pc_temporal_object_begin_frame(void) {
    obj_stats.frames++;
    obj_gen++;
    if (obj_gen == 0u) {
        memset(obj_buckets, 0, sizeof(obj_buckets));
        obj_gen = 1u;
    }
}

int pc_temporal_object_motion(const void *object_record, const void *vertex_source, double screen_x,
                              double screen_y, double depth, double *mx_ps1, double *my_ps1) {
    PcTemporalObjSlot *ways, *slot = NULL, *victim = NULL;
    unsigned i;
    int hit = 0;

    if (mx_ps1 != NULL) *mx_ps1 = 0.0;
    if (my_ps1 != NULL) *my_ps1 = 0.0;
    obj_stats.keys++;
    if (object_record == NULL || vertex_source == NULL) {
        obj_stats.misses++;
        return 0;
    }
    ways = obj_buckets[obj_bucket(object_record, vertex_source)];
    for (i = 0; i < PC_TEMPORAL_OBJ_WAYS; i++) {
        if (ways[i].valid && ways[i].object_record == object_record && ways[i].vertex_source == vertex_source) {
            slot = &ways[i];
            break;
        }
        if (!ways[i].valid && victim == NULL) victim = &ways[i];
    }
    if (slot == NULL) {
        if (victim == NULL) {
            victim = &ways[0];
            for (i = 1; i < PC_TEMPORAL_OBJ_WAYS; i++) {
                if (ways[i].cur_gen < victim->cur_gen) victim = &ways[i];
            }
            if (victim->valid) obj_stats.evictions++;
        }
        memset(victim, 0, sizeof(*victim));
        victim->object_record = object_record;
        victim->vertex_source = vertex_source;
        victim->valid = 1;
        slot = victim;
    }
    if (slot->has_cur && slot->cur_gen != obj_gen) {
        if (slot->cur_gen + 1u == obj_gen) {
            slot->prev_x = slot->cur_x;
            slot->prev_y = slot->cur_y;
            slot->prev_depth = slot->cur_depth;
            slot->has_prev = 1;
        } else {
            slot->has_prev = 0;
        }
    }
    if (slot->cur_gen != obj_gen || !slot->has_cur) {
        slot->cur_x = screen_x;
        slot->cur_y = screen_y;
        slot->cur_depth = depth;
        slot->cur_gen = obj_gen;
        slot->has_cur = 1;
    } else {
        /* Repeated lookup of the same vertex in this pass: keep the previous-pass sample and refresh current. */
        slot->cur_x = screen_x;
        slot->cur_y = screen_y;
        slot->cur_depth = depth;
    }
    if (slot->has_prev) {
        hit = 1;
        if (mx_ps1 != NULL) *mx_ps1 = slot->prev_x - screen_x;
        if (my_ps1 != NULL) *my_ps1 = slot->prev_y - screen_y;
        obj_stats.hits++;
    } else {
        obj_stats.misses++;
    }
    return hit;
}

void pc_temporal_object_stats(PcTemporalObjectStats *out) {
    uint32_t live = 0, b, w;

    if (out == NULL) return;
    for (b = 0; b < PC_TEMPORAL_OBJ_BUCKETS; b++)
        for (w = 0; w < PC_TEMPORAL_OBJ_WAYS; w++)
            if (obj_buckets[b][w].valid) live++;
    obj_stats.live = live;
    obj_stats.capacity = PC_TEMPORAL_OBJECT_CAPACITY;
    *out = obj_stats;
}

uint32_t pc_temporal_object_capacity(void) {
    return PC_TEMPORAL_OBJECT_CAPACITY;
}
