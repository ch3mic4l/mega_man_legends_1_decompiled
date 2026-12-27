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
    PcInterpPoint origin;
    unsigned next;
} Part;

typedef struct {
    PcVertex vertex;
    PcInterpMotion motion;
    GpuVkCorner previous;
    bool exact;
    unsigned char why;  /* PcMotionClass: the corner has a place in the pass before, or why it has none */
} Answer;

typedef struct {
    Part parts[PC_HISTORY_POINTS];
    unsigned heads[4096];
    Answer answers[PC_HISTORY_POINTS];
    unsigned count;
    bool eligible;
    unsigned prior_list;
} Frame;

static Frame *frames, *building, *display, *armed;
static double fraction;
static bool replaying;  /* the private picture is wanted (pc_between_enable); else only the answers (pc_between_answers) */
static unsigned long long completed, moved_corners, pending_corners;

void pc_between_report(void) {
    fprintf(stderr, "between: completed=%llu moved-corners=%llu\n", completed, moved_corners);
    pc_backdrop_report();
}
int pc_between_recording;
static struct {
    unsigned path;
    bool reset, sampled, direct, tracking;
    PcInterpPoint player;
} shot, last_shot;

bool pc_between_camera_reset(void) { return last_shot.reset; }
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

/* One projection of the pass just finished against the pass before it: the answer both the private picture (blend) and the
 * velocity picture (pc_between_motion) read. The class says which rule refused it; nothing is refused here that the
 * private picture would move. */
static PcMotionClass resolve(const PcHistory *now, const PcHistory *old, unsigned index) {
    const PcSample *s = &now->sample[index];
    const PcVertex *v = &s->point;
    const Part *part = &building->parts[index];
    Answer *a = &building->answers[index];
    a->motion.rule = PC_INTERP_NONE;
    if (!s->stored) return PC_MOTION_NO_RECORD;
    if (s->wrapped) return PC_MOTION_UNRESOLVED;
    const PcProjection *p = &now->matrix[v->number - 1];
    if (!p->normal) return PC_MOTION_UNRESOLVED;
    unsigned old_h;
    if (part->key.object) {
        const PcInterpTransform *prior = pc_interp_key_previous(&part->key, NULL);
        const Part *q = prior ? previous_part(part) : NULL;
        if (!q) return PC_MOTION_NEW_OBJECT;
        if (!pc_interp_key_kept(&part->key)) return PC_MOTION_UNRESOLVED;
        if (part->key.site >= PC_KEY_BILLBOARD) {
            if (pc_interp_object(&q->origin, &part->origin, true) != PC_INTERP_OK) return PC_MOTION_OBJECT_JUMP;
        } else if (!continuous(q, part)) return PC_MOTION_OBJECT_JUMP;
        const PcSample *last = &old->sample[q - display->parts];
        const PcProjection *lens = &old->matrix[last->point.number - 1];
        if (!lens->normal || last->wrapped) return PC_MOTION_UNRESOLVED;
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
            if (!last->stored || before.mode != after.mode || floor(prev->view[2]) <= before.h/2 ||
                floor(v->view[2]) <= after.h/2) return PC_MOTION_UNRESOLVED;
            a->motion = (PcInterpMotion){
                .rule = PC_INTERP_KEY, .from = {prev->x, prev->y, prev->screen}, .to = in.newest,
                .depth_from = ldexp(prev->view[2], -(before.shift & 31)),
                .depth_to = ldexp(v->view[2], -(after.shift & 31))
            };
            memcpy(a->motion.previous, prev->view, sizeof prev->view);
        } else {
            a->motion = pc_interp_resolve(&in, true, &before, &after, PC_INTERP_OK);
        }
    } else {
        if (p->form != PC_SCALED_WORLD) return PC_MOTION_UNRESOLVED;
        a->motion = pc_history_resolve(index, SIZE_MAX, PC_UNKNOWN_FORM).motion;
        old_h = old->matrices ? old->matrix[0].h : 0;
    }
    if (a->motion.rule == PC_INTERP_NONE)
        return a->motion.verdict == PC_INTERP_NEW_OBJECT ? PC_MOTION_NEW_OBJECT :
               a->motion.verdict == PC_INTERP_REUSED_SLOT || a->motion.verdict == PC_INTERP_TELEPORT ? PC_MOTION_OBJECT_JUMP :
               PC_MOTION_UNRESOLVED;
    a->vertex = *v;
    PcVertex from = {.x = a->motion.from.x, .y = a->motion.from.y,
                     .h = old_h};
    memcpy(from.view, a->motion.previous, sizeof from.view);
    a->exact = pc_steady_corner(&from, a->motion.from.screen, &a->previous) != PC_STEADY_SATURATED;
    return PC_MOTION_KNOWN;
}

PcMotionClass pc_between_motion(const PcVertex *v, u32 word, const GpuVkCorner *exact, float by[2]) {
    by[0] = by[1] = 0;
    /* After the frame top `display` is the pass whose ordering table is walked next. */
    if (!frames || !v) return PC_MOTION_NO_RECORD;
    if (!display->eligible) return PC_MOTION_CUT;
    if (!v->projection || v->projection > display->count) return PC_MOTION_NO_RECORD;
    const Answer *a = &display->answers[v->projection-1];
    if (a->why != PC_MOTION_KNOWN) return a->why;
    /* blend's own tests: the record is this pass's, the packet still holds the projected word */
    if (word != v->screen || memcmp(v, &a->vertex, sizeof *v)) return PC_MOTION_NO_RECORD;
    if (exact && !exact->whole) {
        if (!a->exact) return PC_MOTION_UNRESOLVED;
        by[0] = a->previous.x - exact->x;
        by[1] = a->previous.y - exact->y;
    } else {
        u32 from = a->motion.from.screen;
        by[0] = (float)((s16)(from & 0xffff) - (s16)(word & 0xffff));
        by[1] = (float)((s16)(from >> 16) - (s16)(word >> 16));
    }
    return PC_MOTION_KNOWN;
}


static void blend(u32 *words, const u32 record[4], GpuVkCorner *exact) {
    if (fraction == 1) return;
    unsigned code = words[0] >> 24;
    unsigned stride = 1 + ((code >> 2) & 1) + ((code >> 4) & 1);
    unsigned count = code & 8 ? 4 : 3;
    for (unsigned i = 0; i < count; ++i) {
        const PcVertex *v = record[i] ? pc_precise_vertex(record[i]) : NULL;
        if (!v || !v->projection || v->projection > armed->count) continue;
        Answer *a = &armed->answers[v->projection-1];
        const PcInterpMotion *m = &a->motion;
        u32 *word = &words[1 + stride*i];
        if (m->rule == PC_INTERP_NONE || *word != v->screen ||
            memcmp(v, &a->vertex, sizeof *v) || (exact && !exact[i].whole && !a->exact)) continue;
        u32 original = *word;
        *word = pc_interp_blend(m, fraction).screen;
        pending_corners += *word != original;
        if (exact) {
            double depth = (1 - fraction)*m->depth_from + fraction*m->depth_to;
            double w = fraction*m->depth_to / depth;
            /* Whole corners carry depth only. They move without an exact earlier place. */
            if (a->exact) {
                exact[i].x = (float)((1-w)*a->previous.x + w*exact[i].x);
                exact[i].y = (float)((1-w)*a->previous.y + w*exact[i].y);
            }
            exact[i].depth = (float)((1-fraction)*m->previous[2] + fraction*exact[i].depth);
        }
    }
}

static bool start(double t, bool replay) {
    if (!(t >= 0 && t <= 1)) return false;
    if (frames) {
        /* The answers are on already; the private picture can only be asked for before them. */
        return !replay || replaying;
    }
    frames = calloc(2, sizeof *frames);
    if (!frames || !pc_history_enable(true) || pc_precise_lookup_enable(1)) {
        pc_precise_lookup_enable(0);
        pc_history_enable(false);
        free(frames);
        frames = NULL;
        return false;
    }
    building = frames;
    display = frames + 1;
    fraction = t;
    pc_between_recording = 1;
    replaying = replay;
    pc_interp_keys_enable(true);
    if (replay) gpu_select_motion_lists();
    else gpu_select_answer_lists();
    pc_backdrop_enable(t);
    pc_history_observe(observe);
    pc_history_begin();
    return true;
}

bool pc_between_enable(double t) {
    return !frames && start(t, true);
}

bool pc_between_answers(void) {
    return start(1, false);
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
    building->eligible = list->state == FRAMELIST_WHOLE && list->replayable &&
                         list->number == display->prior_list + 1 && now && old && !now->lost && !old->lost &&
                         pc_interp_eligible(&old->pass, &pass) == PC_INTERP_OK;
    building->count = now ? now->count : 0;
    if (building->eligible)
        for (unsigned i = 0; i < now->count; ++i) building->answers[i].why = resolve(now, old, i);
    /* At this frame top the previous OT has been drawn, but its ending
     * flip is still ahead. Preserve display until the flip consumes it. */
    armed = display;
    const FrameListInfo *previous = framelist_info(1);
    bool consecutive = previous->state == FRAMELIST_WHOLE && previous->replayable &&
                       previous->number == armed->prior_list && list->number == armed->prior_list + 1;
    gpu_select_between(replaying && armed->eligible && consecutive ? blend : NULL);
    Frame *spare = display;
    display = building;
    building = spare;
    memset(building->heads, 0, sizeof building->heads);
    pc_history_begin();
}
