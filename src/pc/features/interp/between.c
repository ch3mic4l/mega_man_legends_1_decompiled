/* The pass being constructed, the OT being walked, and the display flip
 * run one pass apart. Freeze the answer before either history rotates. */
#include "between.h"
#include "backdrop.h"
#include "keys.h"
#include "../precise/lookup.h"
#include "../steady_models.h"
#include "gpu_select.h"
#include "../../gpu/vk/framelist.h"
#include "runtime.h"
#include "pc_hooks.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    PcInterpKey key;
    int16_t root[3];
    unsigned group, shift, corner;
    unsigned scale;             /* the draw scale its corners were projected with */
    PcInterpPoint origin;
    unsigned next;
} Part;

typedef struct {
    PcVertex vertex;
    PcInterpMotion motion;
    GpuVkCorner previous;       /* at motion.from */
} Answer;

/* A polygon of the pass before that the newest pass left out because it lies wholly beside its picture. Its corners' motions
 * run backwards: `from` under the newest camera, `to` where it was drawn. */
typedef struct {
    GpuBetweenPolygon drawn;
    Answer corner[4];
    double depth[2];            /* mean of its corners, at motion.from and motion.to */
} Edge;
enum { EDGES = 1024 };

typedef struct {
    Edge edge[EDGES];
    unsigned edges;
    Part parts[PC_HISTORY_POINTS];
    unsigned heads[4096];
    Answer answers[PC_HISTORY_POINTS];
    unsigned count;
    bool eligible;
    unsigned prior_list;
} Frame;

static Frame *frames, *building, *display, *armed;
static double fraction;
static bool ahead;      /* the window's in-between pictures: drawn right after the walk, not at the next flip */
static PcInterpReason verdict = PC_INTERP_FIRST;
static unsigned long long completed, moved_corners, pending_corners;
static unsigned long long edges_drawn, edges_lost;
static struct {
    unsigned next;      /* the armed frame's edges drawn so far in this replay */
    u32 last;           /* the list's last polygon of the world */
    bool any;
    GpuBetweenPolygon out[EDGES];
} filling;

void pc_between_report(void) {
    fprintf(stderr, "between: completed=%llu moved-corners=%llu\n", completed, moved_corners);
    fprintf(stderr, "between: edge-polygons=%llu left-out=%llu\n", edges_drawn, edges_lost);
    pc_backdrop_report();
}
int pc_between_recording;
static struct {
    unsigned path;
    bool reset, sampled, direct, tracking;
    PcInterpPoint player;
} shot, last_shot;
static PcFollowHistory follow;

/* Event numbers match N7. 105..107 denote continuous paths 5..7. */
void pc_between_event(unsigned event) {
    switch (event) {
    case 43:
        shot.reset |= !last_shot.tracking;
        shot.tracking = true;
        break;
    case 46:
        shot.reset |= !last_shot.direct;
        shot.direct = true;
        break;
    case 105: case 107:
        shot.reset |= last_shot.path != 5 && last_shot.path != 36 &&
                      last_shot.path != 7 && last_shot.path != 40;
        shot.path = event - 100;
        break;
    case 106:
        shot.reset |= last_shot.path != 39 && last_shot.path != 6;
        shot.path = 6;
        break;
    case 36: case 37: case 38: case 39: case 40:
        shot.reset |= event == 36 || last_shot.path != event;
        shot.path = event;
        break;
    default:
        shot.reset = true;
    }
}

void pc_between_sample(int x, int y, int z) {
    shot.sampled = true;
    shot.player = (PcInterpPoint){x,y,z};
}

void pc_between_target(int active, int x, int y, int z, int dx, int dy, int dz) {
    if (!active) return;
    int64_t next[] = {(int64_t)x+dx, (int64_t)y+dy, (int64_t)z+dz};
    for (int i = 0; i < 3; ++i)
        shot.reset |= next[i] < INT32_MIN || next[i] > INT32_MAX;
}

static bool fixed_quad(unsigned site) {
    return site == PC_KEY_BILLBOARD || site == PC_KEY_SPRITE || site == PC_KEY_SHADOW;
}

static void observe(size_t index) {
    const PcInterpKey *key = pc_interp_key_current();
    Part *part = &building->parts[index];
    part->key.object = NULL;
    if (!key || !key->object || key->site == PC_KEY_UNFLAGGED) return;
    const u8 *owner = key->object;
    unsigned id = key->site < PC_KEY_BILLBOARD ? owner[1] : 0; /* PS1-layout */
    bool interior = key->site == PC_KEY_PLACED && id >= 32 && !(id >= 96 && id < 128);
    part->key = *key;
    part->group = id & (id < 32 ? 0xf0 : 0xe0);
    part->scale = g_scratch[0x74] & 31;
    part->shift = key->site == PC_KEY_AIR || key->site == PC_KEY_JOINT ? g_scratch[0x74] & 31 : 0;
    if (key->site < PC_KEY_BILLBOARD)
        memcpy(part->root, owner + (interior ? 56 : 20), sizeof part->root);
    /* Within one keyed quad, RTPS/RTPT and the two generated corners
     * have fixed roles. Never use this order to identify two elements. */
    part->corner = 0;
    if (index && fixed_quad(key->site)) {
        const Part *prev = part - 1;
        if (prev->key.object == key->object && prev->key.generation == key->generation &&
            prev->key.site == key->site && prev->key.part == key->part && prev->key.where == key->where &&
            prev->key.model == key->model && prev->key.mesh == key->mesh)
            part->corner = prev->corner + 1;
    }
    part->origin = *pc_interp_key_origin();
    unsigned slot = (key->generation * 131 + key->part * 17 + key->site) % 4096;
    part->next = building->heads[slot];
    building->heads[slot] = index + 1;
}

static const Part *previous_part(const Part *p) {
    const PcInterpKey *a = &p->key;
    unsigned slot = (a->generation * 131 + a->part * 17 + a->site) % 4096;
    for (unsigned n = display->heads[slot]; n; ) {
        const Part *q = &display->parts[n-1];
        const PcInterpKey *b = &q->key;
        if (a->object == b->object && a->generation == b->generation && a->kind == b->kind &&
            a->part == b->part && a->site == b->site && a->model == b->model && a->mesh == b->mesh &&
            a->draw == b->draw && a->where == b->where && p->group == q->group && p->corner == q->corner) return q;
        n = q->next;
    }
    return NULL;
}

/* N8 measured kinds. Both bounds are inclusive, in world units. */
static bool continuous(const Part *a, const Part *b) {
    static const unsigned limits[][3] = {
        {0,216,192}, {0x2000,30,32}, {0x2003,256,160}, {0x2005,24,32}, {0x200a,256,32},
        {0x2011,0,16}, {0x201d,186,96}, {0x201f,0,8}, {0x2025,18,32}, {0x2027,0,0},
        {0x2035,0,0}, {0x4002,96,128}, {0x4004,42,160}, {0x4005,192,160}, {0x4006,0,128},
        {0x4007,0,8}, {0x4008,6,144}, {0x600a,240,0}, {0x8080,0,0}, {0xe001,0,0},
        {0xe002,0,0}, {0xe003,0,0}, {0xe005,0,0}, {0xe007,0,0}, {0xe008,0,0}, {0xe00d,256,0}
    };
    for (unsigned i = 0; i < sizeof limits / sizeof *limits; ++i) {
        if (limits[i][0] != a->group * 256 + a->key.kind) continue;
        int x[] = {a->origin.x, a->origin.y, a->origin.z};
        int y[] = {b->origin.x, b->origin.y, b->origin.z};
        for (int j = 0; j < 3; ++j) {
            int root = b->root[j] - a->root[j];
            double step = ldexp(y[j], -(int)b->shift) - ldexp(x[j], -(int)a->shift);
            if (fabs((double)root) > limits[i][1] || fabs(step - root) > limits[i][2]) return false;
        }
        return true;
    }
    return false;
}

/* The exact place at `from` is not held to the GTE's -1024..1023: it is no word of a packet, and a corner that stayed where it is
 * for that would tear the polygon off its neighbours. */
static void settle(Answer *a, const PcVertex *v, unsigned h) {
    a->vertex = *v;
    PcVertex from = {.x = a->motion.from.x, .y = a->motion.from.y, .h = h};
    memcpy(from.view, a->motion.previous, sizeof from.view);
    (void)pc_steady_place(&from, &a->previous);
}

/* AN OBJECT WITHOUT A SURE PLACE IN THE PASS BEFORE (new, jumped, or of a kind nobody measured) is shown in its newest pose where it
 * stands in the world: only the camera moves. Left where it is in the picture, a door tore off its wall when the camera turned. */
static void stand(const PcHistory *now, const PcHistory *old, unsigned index) {
    const Part *part = &building->parts[index];
    Answer *a = &building->answers[index];
    if ((part->key.site >= PC_KEY_BILLBOARD && part->key.site != PC_KEY_STAGE) || part->scale != (now->camera.shift & 31u)) return;
    a->motion = pc_history_resolve(index, SIZE_MAX, PC_SCALED_WORLD).motion;
    if (a->motion.rule == PC_INTERP_NONE) return;
    a->motion.rule = PC_INTERP_KEY;     /* no part of the ground: fill() sorts by that */
    settle(a, &now->sample[index].point, old->matrix[0].h);
}

static void resolve(const PcHistory *now, const PcHistory *old, unsigned index) {
    const PcSample *s = &now->sample[index];
    const PcVertex *v = &s->point;
    const Part *part = &building->parts[index];
    Answer *a = &building->answers[index];
    a->motion.rule = PC_INTERP_NONE;
    if (!s->stored || s->wrapped) return;
    const PcProjection *p = &now->matrix[v->number - 1];
    if (!p->normal) return;
    unsigned old_h;
    if (part->key.object) {
        const PcInterpTransform *prior = pc_interp_key_previous(&part->key, NULL);
        const Part *q = prior ? previous_part(part) : NULL;
        if (!q || !pc_interp_key_kept(&part->key)) {
            stand(now, old, index);
            return;
        }
        if (part->key.site >= PC_KEY_BILLBOARD) {
            if (pc_interp_object(&q->origin, &part->origin, true) != PC_INTERP_OK) {
                stand(now, old, index);
                return;
            }
        } else if (!continuous(q, part)) {
            stand(now, old, index);
            return;
        }
        const PcSample *last = &old->sample[q - display->parts];
        const PcProjection *lens = &old->matrix[last->point.number - 1];
        if (!lens->normal || last->wrapped) return;
        PcInterpCamera before = old->camera, after = now->camera;
        old_h = before.h = lens->h;
        after.h = p->h;
        memcpy(before.offset, lens->offset, sizeof before.offset);
        memcpy(after.offset, p->offset, sizeof after.offset);
        PcInterpVertex in = {.newest = {v->x, v->y, v->screen}, .keyed = true,
                             .previous = prior, .current = p->rt, .object = PC_INTERP_OK};
        memcpy(in.model, v->input, sizeof in.model);
        memcpy(in.view, v->view, sizeof in.view);
        if (fixed_quad(part->key.site)) {
            const PcVertex *prev = &last->point;
            if (!last->stored || before.mode != after.mode) return;
            a->motion = (PcInterpMotion){
                .rule = PC_INTERP_KEY, .from = {prev->x, prev->y, prev->screen}, .to = in.newest,
                .depth_from = pc_interp_depth(prev->view[2], before.h, before.shift),
                .depth_to = pc_interp_depth(v->view[2], after.h, after.shift)
            };
            memcpy(a->motion.previous, prev->view, sizeof prev->view);
        } else {
            a->motion = pc_interp_resolve(&in, true, &before, &after, PC_INTERP_OK);
        }
    } else {
        if (p->form != PC_SCALED_WORLD) return;
        a->motion = pc_history_resolve(index, SIZE_MAX, PC_UNKNOWN_FORM).motion;
        old_h = old->matrices ? old->matrix[0].h : 0;
    }
    if (a->motion.rule == PC_INTERP_NONE) return;
    settle(a, v, old_h);
}

static unsigned stride_of(u32 word) {
    unsigned code = word >> 24;
    return 1 + ((code >> 2) & 1) + ((code >> 4) & 1);
}

static unsigned corners_of(u32 word) {
    return word >> 24 & 8 ? 4 : 3;
}

/* The armed frame's answer for a corner of its list, or NULL when it has none. */
static const Answer *answer(u32 record, u32 word) {
    const PcVertex *v = record ? pc_precise_vertex(record) : NULL;
    if (!v || !v->projection || v->projection > armed->count) return NULL;
    const Answer *a = &armed->answers[v->projection-1];
    return a->motion.rule == PC_INTERP_NONE || word != v->screen || memcmp(v, &a->vertex, sizeof *v) ? NULL : a;
}

static double depth_at(const PcInterpMotion *m, double t) {
    return (1 - t)*m->depth_from + t*m->depth_to;
}

/* One corner to t of its way from motion.from to motion.to, where `word` and `exact` have it. */
static void move(const Answer *a, double t, u32 *word, GpuVkCorner *exact) {
    const PcInterpMotion *m = &a->motion;
    *word = pc_interp_blend(m, t).screen;
    if (!exact) return;
    double w = t*m->depth_to / depth_at(m, t);
    /* Whole corners carry depth only; the renderer does not read their place. */
    exact->x = (float)((1-w)*a->previous.x + w*exact->x);
    exact->y = (float)((1-w)*a->previous.y + w*exact->y);
    exact->depth = (float)((1-t)*m->previous[2] + t*exact->depth);
}

static void blend(u32 *words, const u32 record[4], GpuVkCorner *exact) {
    if (fraction == 1) return;
    unsigned stride = stride_of(words[0]), count = corners_of(words[0]);
    for (unsigned i = 0; i < count; ++i) {
        u32 *word = &words[1 + stride*i], original = *word;
        const Answer *a = answer(record[i], original);
        if (!a) continue;
        move(a, fraction, word, exact ? &exact[i] : NULL);
        pending_corners += *word != original;
    }
}

/* THE PICTURE'S EDGE. The newest list has no tile that left the picture with this pass, but half way back it is still partly in
 * view: without it a turning camera showed a bare strip at that side. So the polygons of the world that the pass before drew and
 * that lie wholly beyond one side of the newest picture are taken from its list, moved ahead, and drawn at their depth. */
static bool beside(const double at[4][2], unsigned n, const FrameListState *s) {
    const double low[2] = {s->area_x1 - s->offset_x, s->area_y1 - s->offset_y};
    const double high[2] = {s->area_x2 + 1 - s->offset_x, s->area_y2 + 1 - s->offset_y};
    for (unsigned axis = 0; axis < 2; ++axis) {
        unsigned below = 0, above = 0;
        for (unsigned i = 0; i < n; ++i) {
            below += at[i][axis] <= low[axis];
            above += at[i][axis] >= high[axis];
        }
        if (below == n || above == n) return true;
    }
    return false;
}

static void edge(const PcHistory *old, const FrameListEntry *e, const u32 *words) {
    unsigned stride = stride_of(words[0]), n = corners_of(words[0]);
    double there[4][2], here[4][2];
    if (e->kind != FRAMELIST_DRAW || e->code >> 5 != 1 || e->unseen || e->count > 12) return;
    if (building->edges == EDGES) {
        edges_lost++;
        return;
    }
    Edge *out = &building->edge[building->edges];
    out->depth[0] = out->depth[1] = 0;
    for (unsigned i = 0; i < n; ++i) {
        const PcVertex *found = e->record[i] ? pc_precise_vertex(e->record[i]) : NULL;
        if (!found || !found->projection || found->projection > old->count) return;
        unsigned index = found->projection - 1;
        const PcVertex *v = &old->sample[index].point;
        if (memcmp(found, v, sizeof *v) || words[1 + stride*i] != v->screen || display->parts[index].key.object ||
            old->matrix[v->number - 1].form != PC_SCALED_WORLD) return;
        Answer *a = &out->corner[i];
        a->motion = pc_history_ahead(index).motion;
        if (a->motion.rule == PC_INTERP_NONE) return;
        settle(a, v, pc_history_newest_h());
        there[i][0] = a->motion.from.x;
        there[i][1] = a->motion.from.y;
        here[i][0] = v->x;
        here[i][1] = v->y;
        out->depth[0] += a->motion.depth_from / n;
        out->depth[1] += a->motion.depth_to / n;
    }
    FrameListState s;
    framelist_state(e, words, &s);
    if (!beside(there, n, &s) || beside(here, n, &s)) return;
    if (e->exact && !gpu_select_exact_corners(e, words, out->drawn.at)) return;
    out->drawn.entry = *e;
    memcpy(out->drawn.words, words, e->count * sizeof *words);
    building->edges++;
}

/* The mean depth of a polygon of the world in the armed list. */
static bool world_depth(u32 which, u32 index, double *depth) {
    const FrameListEntry *e = framelist_entry(which, index);
    if (e->kind != FRAMELIST_DRAW || e->code >> 5 != 1) return false;
    const u32 *words = framelist_words(which, e);
    unsigned stride = stride_of(words[0]), n = corners_of(words[0]);
    *depth = 0;
    for (unsigned i = 0; i < n; ++i) {
        const Answer *a = answer(e->record[i], words[1 + stride*i]);
        if (!a || a->motion.rule != PC_INTERP_WORLD) return false;
        *depth += depth_at(&a->motion, fraction) / n;
    }
    return true;
}

/* The lists run from far to near: each edge polygon goes before the first polygon of the world that is nearer than it, the
 * rest behind the last one, and so all of them under the text and the gauges. */
static u32 fill(u32 which, u32 index, const GpuBetweenPolygon **out) {
    double depth = 0;
    if (index == 0) {
        filling.next = 0;
        filling.any = false;
        if (fraction == 1 || !armed->edges) return 0;
        for (u32 i = framelist_info(which)->entries; i-- > 0 && !filling.any; ) {
            filling.any = world_depth(which, i, &depth);
            filling.last = i;
        }
    }
    if (!filling.any || filling.next == armed->edges || index > filling.last + 1) return 0;
    if (index <= filling.last && !world_depth(which, index, &depth)) return 0;
    u32 n = 0;
    for (; filling.next < armed->edges; ++filling.next) {
        const Edge *e = &armed->edge[filling.next];
        if (index <= filling.last && fraction*e->depth[0] + (1 - fraction)*e->depth[1] < depth) break;
        GpuBetweenPolygon *p = &filling.out[n++];
        *p = e->drawn;
        /* the other buffer's place in VRAM: the drawing area and the offset are this list's */
        memcpy(&p->entry.env[2], &framelist_entry(which, filling.last)->env[2], 3 * sizeof p->entry.env[0]);
        unsigned stride = stride_of(p->words[0]), corners = corners_of(p->words[0]);
        for (unsigned i = 0; i < corners; ++i)
            move(&e->corner[i], 1 - fraction, &p->words[1 + stride*i], p->entry.exact ? &p->at[i] : NULL);
    }
    edges_drawn += n;
    *out = filling.out;
    return n;
}

static void release(void) {
    gpu_select_between_fill(NULL);
    pc_history_observe(NULL);
    pc_history_enable(false);
    pc_precise_lookup_use(PC_PRECISE_BETWEEN, 0);
    free(frames);
    frames = building = display = armed = NULL;
}

static bool start(double t) {
    if (frames) return false;
    frames = calloc(2, sizeof *frames);
    /* the lookup first: it may be on for another feature, and must then stay on as it is */
    if (!frames || pc_precise_lookup_use(PC_PRECISE_BETWEEN, 1) || !pc_history_enable(true)) {
        release();
        return false;
    }
    building = frames;
    display = frames + 1;
    fraction = t;
    pc_between_recording = 1;
    pc_interp_keys_enable(true);
    gpu_select_motion_lists();
    gpu_select_between_fill(fill);
    pc_backdrop_enable(t);
    pc_history_observe(observe);
    pc_history_begin();
    return true;
}

bool pc_between_enable(double t) {
    return t >= 0 && t <= 1 && start(t);
}

bool pc_between_play(bool on) {
    if (on) {
        /* a developer's --frame-list has the lists for itself */
        if (gpu_select_framelist_on() || !start(0)) return false;
        ahead = true;
        verdict = PC_INTERP_FIRST;
        shot.reset = true;
        follow = (PcFollowHistory){0};
        return true;
    }
    if (!ahead) return false;
    ahead = false;
    gpu_select_between(NULL);
    pc_between_recording = 0;
    pc_interp_keys_enable(false);
    gpu_select_framelist(0, 0);
    release();
    return true;
}

PcInterpReason pc_between_verdict(void) { return verdict; }

bool pc_between_replay(double t) {
    if (!ahead || !display->eligible || framelist_info(0)->number != display->prior_list + 1) return false;
    armed = display;
    fraction = t;
    pending_corners = 0;
    pc_backdrop_replay(t);
    if (!gpu_select_between_walk(blend)) return false;
    completed++;
    moved_corners += pending_corners;
    return true;
}

void pc_between_frame(PcInterpPass pass) {
    if (!frames) return;
    if (gpu_select_between_ready()) {
        completed++;
        moved_corners += pending_corners;
    }
    pending_corners = 0;
    pc_backdrop_frame(gpu_select_between_ready());
    const PcHistory *now = pc_history_finish(pass), *old = pc_history_old();
    if (!now || now->views != 1 || !old || old->pass.stage != pass.stage || old->pass.area != pass.area)
        follow = (PcFollowHistory){0};
    if (now && now->views == 1 && shot.sampled) {
        unsigned p = shot.path;
        shot.reset |= pc_interp_follow_cut(&follow, shot.player, p == 5 || p == 7 || p == 36 || p == 38 || p == 40);
    } else {
        follow = (PcFollowHistory){0};
    }
    pass.camera_reset |= shot.reset;
    pass.has_camera = now && now->views == 1;
    last_shot = shot;
    memset(&shot, 0, sizeof shot);
    const FrameListInfo *list = framelist_info(0);
    building->prior_list = list->number;
    bool lists = list->state == FRAMELIST_WHOLE && list->replayable &&
                 list->number == display->prior_list + 1 && now && !now->lost;
    verdict = now ? pc_interp_eligible(old ? &old->pass : NULL, &pass) : PC_INTERP_FIRST;
    if (verdict == PC_INTERP_OK && (!lists || old->lost)) verdict = PC_INTERP_RESET;
    building->eligible = verdict == PC_INTERP_OK;
    building->count = now ? now->count : 0;
    if (building->eligible)
        for (unsigned i = 0; i < now->count; ++i) resolve(now, old, i);
    building->edges = 0;
    if (building->eligible)
        for (u32 i = 0; i < list->entries; ++i) {
            const FrameListEntry *e = framelist_entry(0, i);
            edge(old, e, framelist_words(0, e));
        }
    /* At this frame top the previous OT has been drawn, but its ending
     * flip is still ahead. Preserve display until the flip consumes it. */
    armed = display;
    const FrameListInfo *previous = framelist_info(1);
    bool consecutive = previous->state == FRAMELIST_WHOLE && previous->replayable &&
                       previous->number == armed->prior_list && list->number == armed->prior_list + 1;
    gpu_select_between(!ahead && armed->eligible && consecutive ? blend : NULL);
    Frame *spare = display;
    display = building;
    building = spare;
    memset(building->heads, 0, sizeof building->heads);
    pc_history_begin();
}
