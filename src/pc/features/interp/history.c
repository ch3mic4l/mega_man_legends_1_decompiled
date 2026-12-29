/* The native game thread owns both passes. A view is captured at draw time,
 * before temporary cull translations and per-object compositions. */
#include "history.h"
#include "runtime.h"
#include "pc_hooks.h"
#include <stdlib.h>
#include <string.h>

static PcHistory *pair, *now, *old;
static bool recording;
static bool records;    /* the vertex records were switched on here, not by the lookup */
static PcProjectionObserver observe;

static void derived(PcVertex *v, unsigned parent) {
    if (!recording || !parent || parent > now->count) return;
    if (now->count == PC_HISTORY_POINTS) {
        now->lost++;
        return;
    }
    const PcSample *src = &now->sample[parent-1];
    v->number = src->point.number;
    v->projection = ++now->count;
    now->sample[now->count-1] = (PcSample){.point=*v, .wrapped=src->wrapped, .stored=true};
    observe(now->count-1);
}

void pc_history_observe(PcProjectionObserver observer) {
    pc_precise_derived = observer ? derived : NULL;
    observe = observer;
}
static struct {
    uintptr_t model, face;
    int32_t world[4][3];
    unsigned next, end, line;
    unsigned inner;     /* projections still to come of the last face's inner points */
    bool wrapped;       /* a corner of the last face did not fit its halfword */
} tile;

bool pc_history_enable(bool on) {
    if (on && !pair) {
        pair = calloc(2, sizeof *pair);
        if (!pair) return false;
    }
    if (!on) {
        free(pair);
        pair = NULL;
    }
    recording = false;
    now = old = NULL;
    if (on && !pc_precise_enabled) {
        pc_precise_enable(1);
        records = true;
    } else if (!on && records) {
        pc_precise_enable(0);
        records = false;
    }
    return true;
}

void pc_history_begin(void) {
    if (!pair) return;
    old = recording ? NULL : now;
    now = now == pair ? pair + 1 : pair;
    memset(now, 0, offsetof(PcHistory, matrix));
    tile.end = tile.inner = 0;
    recording = true;
    pc_precise_begin_history();
}

const PcHistory *pc_history_finish(PcInterpPass pass) {
    if (!recording) return NULL;
    pass.has_camera = now->views == 1;
    now->pass = pass;
    recording = false;
    return now;
}

const PcHistory *pc_history_old(void) { return old; }

static PcInterpTransform unpack(const uint32_t *words) {
    PcInterpTransform t = {0};
    for (unsigned i = 0; i < 9; i++)
        t.r[i/3][i%3] = (int16_t)(words[i/2] >> (16*(i%2)));
    for (unsigned i = 0; i < 3; i++) t.tr[i] = (int32_t)words[5+i];
    return t;
}

void pc_hook_interp_camera(void) {
    if (!recording || ++now->views != 1) return;
    uint32_t words[8];
    memcpy(words, g_scratch + 8, sizeof words);
    now->camera.view = unpack(words);
    now->camera.shift = g_scratch[0x74];
    now->camera.mode = g_scratch[0x75];
}

/* Independent, untruncated world coordinates for the twin comparison.
 * A rotated corner uses (z,-x), then flags bit 1 reverses both axes. */
void pc_hook_interp_tile(const void *model, const void *face, const void *pos,
                         unsigned flags, unsigned shift, unsigned first, unsigned line) {
    if (!recording) return;
    int16_t origin[3];
    int8_t bytes[12];
    /* Map models use the scratchpad cell and a downward unsigned height. */
    memcpy(origin, pos ? pos : g_scratch + 0x140, sizeof origin);
    memcpy(bytes, face, sizeof bytes);
    tile.model = (uintptr_t)model;
    tile.face = (uintptr_t)face;
    tile.next = first;
    tile.end = first ? 4 : 3;
    tile.line = line;
    tile.inner = 0;
    if (!first) tile.wrapped = false;
    int k = (flags & 2 ? -1 : 1) * (1 << ((shift - g_scratch[0x74]) & 15));
    for (unsigned i = first; i < tile.end; i++) {
        int x = bytes[3*i], z = bytes[3*i+2];
        tile.world[i][0] = origin[0] + k * (flags & 1 ? z : x);
        tile.world[i][1] = origin[1] - (pos ? 0 : k * (uint8_t)bytes[3*i+1]);
        tile.world[i][2] = origin[2] + k * (flags & 1 ? -x : z);
    }
}

/* Tile_split_quad and Model_split_quad project the middles of the face's
 * sides and its centre: points of the same world, so they move with the
 * corners. Two RTPT, of which the last point is a repeat. */
void pc_hook_interp_split(void) {
    if (recording) tile.inner = 6;
}

/* Model_draw_entry_mode1 and _mode2 make such a face see-through when it is
 * nearer than the player and covers the player's place in the picture
 * (scratchpad 0x7C holds the bit; 0 in a scripted scene). Both can be so
 * only between two passes, so every face that may be asked is marked,
 * wherever it is now. Its own four corners. */
void pc_hook_interp_veil(int asked, int near_only) {
    if (!recording || !asked || !(g_scratch[0x7F] & 2) || now->count < 4 || tile.next != 4 || tile.end != 4) return;
    for (unsigned i = 1; i <= 4; i++)
        if (now->sample[now->count-i].face != tile.face) return;
    memcpy(&now->veil_depth, g_scratch + 0x1C0, sizeof now->veil_depth);
    for (unsigned i = 1; i <= 4; i++) now->sample[now->count-i].veil = near_only ? PC_VEIL_NEAR : PC_VEIL_ANY;
}

static bool same_lens(const PcProjection *a, const PcProjection *b) {
    return a->h == b->h && a->offset[0] == b->offset[0] && a->offset[1] == b->offset[1];
}

static unsigned intern(PcProjection p) {
    if (now->matrices) {
        const PcProjection *q = &now->matrix[now->matrices-1];
        if (p.form == q->form && p.normal == q->normal && same_lens(&p, q)
            && !memcmp(p.rt.r, q->rt.r, sizeof p.rt.r)
            && !memcmp(p.rt.tr, q->rt.tr, sizeof p.rt.tr)) return now->matrices;
    }
    if (now->matrices == PC_HISTORY_MATRICES) return 0;
    if (now->matrices && !same_lens(&now->matrix[0], &p)) now->mixed_lenses = true;
    now->matrix[now->matrices++] = p;
    return now->matrices;
}

void pc_history_project(PcVertex *v, const uint32_t ctrl[32], bool normal) {
    v->number = v->projection = 0;
    if (!recording) return;
    bool tagged = tile.next < tile.end;
    bool inner = !tagged && tile.inner;
    unsigned i = tagged ? tile.next++ : 0;
    unsigned place = inner ? PC_INNER_REPEAT + 1 - tile.inner-- : 0;
    PcProjection p = {unpack(ctrl), tagged || inner ? PC_SCALED_WORLD : PC_UNKNOWN_FORM,
                      (uint16_t)ctrl[26], {(int32_t)ctrl[24], (int32_t)ctrl[25]}, normal};
    if (now->count == PC_HISTORY_POINTS || !(v->number = intern(p))) {
        now->lost++;
        return;
    }
    PcSample *s = &now->sample[now->count++];
    v->projection = now->count;
    *s = (PcSample){.point = *v};
    if (observe) observe(now->count - 1);
    if (tagged) {
        s->model = tile.model;
        s->face = tile.face;
        s->line = tile.line;
        s->corner = i;
        memcpy(s->world, tile.world[i], sizeof s->world);
        for (int j = 0; j < 3; j++)
            if ((int64_t)s->world[j] * (1LL << (now->camera.shift & 31)) != v->input[j]) s->wrapped = true;
        tile.wrapped |= s->wrapped;
    }
    if (inner) {
        s->wrapped = tile.wrapped;
        s->inner = (unsigned char)place;
    }
    for (int r = 0; r < 3; r++) {
        int64_t sum = (int64_t)p.rt.tr[r] * 4096;
        for (int j = 0; j < 3; j++) {
            sum += (int64_t)p.rt.r[r][j] * v->input[j];
            if (sum < -(1LL<<43) || sum >= (1LL<<43)) s->wrapped = true;
        }
    }
}

void pc_history_store(const PcVertex *v, bool success) {
    if (!recording || !v->projection) return;
    if (success) now->sample[v->projection-1].stored = true;
    else now->store_misses++;
}

static PcInterpCamera lens(PcInterpCamera c, const PcProjection *p) {
    c.h = p->h;
    memcpy(c.offset, p->offset, sizeof c.offset);
    return c;
}

/* Where a point of `now` was, or will be, in the other pass `old`. */
static PcHistoryResult resolve(const PcHistory *now, const PcHistory *old, PcInterpReason pass,
                               size_t index, size_t old_index, PcScaleForm form, const int *carried) {
    PcInterpVertex v = {0};
    if (carried) memcpy(v.carried, carried, sizeof v.carried);
    const PcSample *s = now && index < now->count ? &now->sample[index] : NULL;
    if (s) {
        v.newest = (PcInterpScreen){s->point.x, s->point.y, s->point.screen};
        memcpy(v.view, s->point.view, sizeof v.view);
        memcpy(v.model, s->point.input, sizeof v.model);
    }
    PcHistoryResult out = {pc_interp_resolve(&v, false, NULL, NULL, PC_INTERP_FIRST), PC_HISTORY_MISSING};
    if (!s || recording) return out;
    const PcProjection *p = &now->matrix[s->point.number-1];
    v.current = p->rt;
    if (now->views > 1 || (old && old->views > 1)) {
        out.reason = PC_HISTORY_VIEWS;
        return out;
    }
    if (pass != PC_INTERP_OK) {
        out.motion = pc_interp_resolve(&v, true, NULL, NULL, pass);
        out.reason = PC_HISTORY_OK;
        return out;
    }
    if (old_index == SIZE_MAX && old->lost) {
        out.reason = PC_HISTORY_LOST;
        return out;
    }
    if (!old->matrices || (old_index != SIZE_MAX && old_index >= old->count)) return out;
    const PcSample *prior = old_index == SIZE_MAX ? NULL : &old->sample[old_index];
    const PcProjection *q = &old->matrix[prior ? prior->point.number-1 : 0];
    if (!prior && old->mixed_lenses) {
        out.reason = PC_HISTORY_INTRINSICS;
        return out;
    }
    if (form == PC_UNKNOWN_FORM) form = p->form;
    if (!p->normal || !q->normal) out.reason = PC_HISTORY_FORMAT;
    else if (s->wrapped || (prior && prior->wrapped)) out.reason = PC_HISTORY_WRAP;
    else if (form == PC_UNKNOWN_FORM || form == PC_SCREEN_RELATIVE) out.reason = PC_HISTORY_FORM;
    else if (form != PC_SCALED_WORLD && ((now->camera.shift ^ old->camera.shift) & 31))
        out.reason = PC_HISTORY_SCALE;
    else {
        PcInterpCamera a = lens(old->camera, q), b = lens(now->camera, p);
        out.motion = pc_interp_resolve(&v, true, &a, &b, pass);
        out.reason = PC_HISTORY_OK;
    }
    return out;
}

static PcInterpReason eligible(void) {
    return now ? pc_interp_eligible(old ? &old->pass : NULL, &now->pass) : PC_INTERP_FIRST;
}

PcHistoryResult pc_history_resolve(size_t index, size_t old_index, PcScaleForm form) {
    return resolve(now, old, eligible(), index, old_index, form, NULL);
}

PcHistoryResult pc_history_carried(size_t index, const int step[3]) {
    return resolve(now, old, eligible(), index, SIZE_MAX, PC_SCALED_WORLD, step);
}

uint16_t pc_history_newest_h(void) { return now && now->matrices ? now->matrix[0].h : 0; }

PcHistoryResult pc_history_ahead(size_t old_index) {
    return resolve(old, now, old ? eligible() : PC_INTERP_FIRST, old_index, SIZE_MAX, PC_UNKNOWN_FORM, NULL);
}
