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
    int root_step[3];           /* the object's own step into the pass this was drawn in (note_steps); 0 too when it is not known */
    unsigned group, shift, corner;
    unsigned scale;             /* the draw scale its corners were projected with */
    PcInterpPoint origin;
    unsigned char drawn;        /* clear_parts(): the object had see-through faces (1), solid faces (2) in this pass's picture */
    unsigned next;
} Part;

typedef struct {
    PcVertex vertex;
    PcInterpMotion motion;
    GpuVkCorner previous;       /* at motion.from */
    unsigned char inner;        /* PcSample.inner */
    unsigned char veil;         /* PcSample.veil */
    bool clear;                 /* its object was see-through in the pass before, every face of it */
    bool flat;                  /* flat_faces(): a corner of a triangle without area that the game sent */
    unsigned char why;  /* PcMotionClass: the corner has a place in the pass before, or why it has none */
} Answer;

/* A polygon of the pass before that the newest pass left out because it lies wholly beside its picture. Its corners' motions
 * run backwards: `from` under the newest camera, `to` where it was drawn. */
typedef struct {
    GpuBetweenPolygon drawn;
    Answer corner[4];
    double depth[2];            /* mean of its corners, at motion.from and motion.to */
    bool gap;                   /* gaps(): a triangle, with the face's centre as a fourth corner that is not drawn */
} Edge;
enum { EDGES = 1024 };

/* A triangle without area that the game did not send: two ends of a side and its middle, in this order: end, middle, end. */
typedef struct {
    Answer corner[3];
} Flat;
enum { FLATS = 2048, FLAT_SLOTS = 1024 };

typedef struct {
    Edge edge[EDGES];
    unsigned edges;
    Flat flat[FLATS];
    unsigned flats;
    Part parts[PC_HISTORY_POINTS];
    unsigned heads[4096];
    Answer answers[PC_HISTORY_POINTS];
    unsigned count;
    double veil_depth[2], veil_near[2];     /* veiled(): the player's depth and the game's 0x181 in the older and the newer pass */
    bool eligible;
    unsigned prior_list;
} Frame;

static Frame *frames, *building, *display, *armed;
static double fraction;
static bool ahead;      /* the window's in-between pictures: drawn right after the walk, not at the next flip */
static PcInterpReason verdict = PC_INTERP_FIRST;
static bool replaying;  /* the private picture is wanted (pc_between_enable); else only the answers (pc_between_answers) */
static unsigned long long completed, moved_corners, pending_corners;
static unsigned long long edges_drawn, edges_lost, gaps_drawn, flats_drawn, flats_lost;
static struct {
    unsigned next;      /* the armed frame's edges drawn so far in this replay */
    u32 last;           /* the list's last polygon of the world */
    bool any;
    GpuBetweenPolygon flat[FLATS];      /* those with a gap under them half way, in the order of the list */
    u32 before[FLATS];                  /* the entry each is drawn before */
    unsigned flats, next_flat;
    GpuBetweenPolygon out[EDGES + 4 + FLATS];
} filling;

static const PcBetweenListener *listener;
void pc_between_listen(const PcBetweenListener *l) { listener = l; }

void pc_between_report(void) {
    fprintf(stderr, "between: completed=%llu moved-corners=%llu\n", completed, moved_corners);
    fprintf(stderr, "between: edge-polygons=%llu left-out=%llu gap-triangles=%llu flat-triangles=%llu flat-left-out=%llu\n",
            edges_drawn, edges_lost, gaps_drawn, flats_drawn, flats_lost);
    pc_backdrop_report();
}
int pc_between_recording;
static struct {
    unsigned path;
    bool reset, sampled, direct, tracking;
    PcInterpPoint player;
} shot, last_shot;

static PcFollowHistory follow;

static bool follow_cut(PcFollowHistory *track) {
    const unsigned p = shot.path;
    return pc_interp_follow_cut(track, shot.player, p == 5 || p == 7 || p == 36 || p == 38 || p == 40);
}

/* Of the pass that ends here, so before pc_between_frame, which takes it over: the camera it has just set is the next picture's. */
bool pc_between_camera_reset(void) {
    PcFollowHistory track = follow;
    return shot.reset || (shot.sampled && follow_cut(&track));
}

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
    part->drawn = 0;
    memset(part->root_step, 0, sizeof part->root_step);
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

/* What `continuous` measured of a pair: for the recorder of steps (steps.c). */
typedef struct {
    bool limited;           /* the kind has a row */
    bool carried;           /* and the object's own step is within it */
    double root, offset;    /* the largest component of the object's own step, and of the part's step against its object */
    double turn;            /* how far the part turned or changed its size (turned) */
    int root_way[3];
    double offset_way[3];   /* the same with their directions */
} Taken;

/* The three axes of a model in the world, from its matrix as a camera saw it. */
static bool axes(const PcInterpTransform *model, const PcInterpTransform *view, double out[3][3]) {
    const int16_t (*v)[3] = view->r;
    double cof[3][3], det = 0;
    for (int i = 0; i < 3; ++i) {
        int u = (i+1)%3, w = (i+2)%3;
        for (int j = 0; j < 3; ++j) {
            int k = (j+1)%3, l = (j+2)%3;
            cof[i][j] = (double)v[u][k]*v[w][l] - (double)v[u][l]*v[w][k];
        }
        det += v[i][0] * cof[i][0];
    }
    if (det == 0) return false;
    for (int axis = 0; axis < 3; ++axis)
        for (int j = 0; j < 3; ++j) {
            out[axis][j] = 0;
            for (int i = 0; i < 3; ++i) out[axis][j] += cof[i][j] * model->r[i][axis] / det;
        }
    return true;
}

/* How far a part turned or changed its size in the pass, whatever the camera did: the way the end of one of its axes went, against
 * the length of its longest axis. 0.52 is a turn by 30 degrees, 1.41 by 90, 2 half round; 0.5 is also half its size gone. The corners
 * go straight from place to place, so a part half round falls together in the picture between. */
static double turned(const PcInterpTransform *from, const PcInterpTransform *to, const PcInterpCamera *old, const PcInterpCamera *now) {
    double was[3][3], is[3][3], longest = 0, way = 0;
    if (!from || !axes(from, &old->view, was) || !axes(to, &now->view, is)) return INFINITY;
    for (int axis = 0; axis < 3; ++axis) {
        double step[3];
        for (int j = 0; j < 3; ++j) step[j] = is[axis][j] - was[axis][j];
        way = fmax(way, sqrt(step[0]*step[0] + step[1]*step[1] + step[2]*step[2]));
        longest = fmax(longest, sqrt(was[axis][0]*was[axis][0] + was[axis][1]*was[axis][1] + was[axis][2]*was[axis][2]));
        longest = fmax(longest, sqrt(is[axis][0]*is[axis][0] + is[axis][1]*is[axis][1] + is[axis][2]*is[axis][2]));
    }
    return longest > 0 ? way / longest : 0;
}

/* Is the object's step B like the step A it made in the pass before: do they differ by at most half of the larger one? */
static bool goes_on(const int a[3], const int b[3]) {
    int most = 0, apart = 0;
    for (int j = 0; j < 3; ++j) {
        if (abs(a[j]) > most) most = abs(a[j]);
        if (abs(b[j]) > most) most = abs(b[j]);
        if (abs(b[j] - a[j]) > apart) apart = abs(b[j] - a[j]);
    }
    return 2*apart <= most;
}

/* N8 measured kinds. All bounds are inclusive: the object's step and the part's in world units, the part's turn in hundredths. A fifth
 * figure is for a kind that also jumps by less than it moves: an object's step beyond it must go on from the one before. */
static bool continuous(const Part *a, const Part *b, const PcInterpTransform *from, const PcInterpTransform *to,
                       const PcInterpCamera *old, const PcInterpCamera *now, Taken *taken) {
    static const unsigned limits[][5] = {
        {0,180,89,141,54}, {0x1088,101,1,2}, {0x108b,44,1,2}, {0x2000,72,32,141}, {0x2002,32,68,106}, {0x2003,72,45,141,9},
        {0x2005,28,10,81}, {0x2006,24,17,117}, {0x2007,18,1,18}, {0x2009,50,5,48}, {0x200a,160,5,6}, {0x200b,198,1,2},
        {0x200c,12,8,81}, {0x200d,24,19,77}, {0x200e,30,1,11}, {0x200f,20,18,59}, {0x2010,16,2,96}, {0x2011,1,4,91},
        {0x2013,60,20,62}, {0x2014,1,2,26}, {0x2015,3,5,22}, {0x2016,24,16,96}, {0x2017,1,1,8}, {0x2019,55,30,141},
        {0x201a,38,79,81}, {0x201c,38,83,60,13}, {0x201d,33,12,71}, {0x201f,4,1,7}, {0x2020,64,98,96,22}, {0x2022,4,12,26},
        {0x2023,39,126,72}, {0x2024,5,6,29}, {0x2025,4,8,35}, {0x2026,4,8,29}, {0x2027,1,1,44}, {0x2028,32,16,80},
        {0x202a,32,10,116}, {0x202b,7,3,26}, {0x202c,46,11,44}, {0x202d,5,8,27}, {0x202f,340,3,8}, {0x2030,4,9,66},
        {0x2031,2,1,2}, {0x2032,336,8,32}, {0x2033,10,24,8}, {0x2034,1,7,15}, {0x2035,51,1,54}, {0x2037,46,79,141},
        {0x2038,4,3,11}, {0x2039,1,1,2}, {0x203a,4,5,25}, {0x203b,1,10,33}, {0x203d,40,49,105}, {0x203e,88,26,141},
        {0x203f,1,1,2}, {0x2040,56,33,11}, {0x2041,8,96,13}, {0x2042,3,13,53}, {0x2043,56,62,101,20}, {0x2044,1,4,22},
        {0x2045,1,2,28}, {0x2046,1,8,43}, {0x2047,1,2,54}, {0x2048,24,20,56}, {0x2049,3,5,28}, {0x204a,50,16,81},
        {0x204b,60,56,141}, {0x204c,1,4,22}, {0x204e,8,1,35,7}, {0x204f,1,1,4}, {0x2050,1,1,2}, {0x2053,1,6,59},
        {0x2057,20,45,73}, {0x2058,1,1,7}, {0x2059,24,11,2}, {0x205a,1,1,2}, {0x205b,2,1,2}, {0x205c,1,1,6},
        {0x205d,16,16,54}, {0x205f,1,1,5}, {0x2060,1,1,2}, {0x2062,8,6,119}, {0x2063,30,23,110}, {0x2064,3,4,18},
        {0x2066,20,1,2}, {0x2067,108,104,141}, {0x4000,400,189,97,267}, {0x4001,31,263,141}, {0x4002,32,66,79},
        {0x4004,96,70,141}, {0x4005,147,49,128}, {0x4006,44,62,107}, {0x4007,1,8,15}, {0x4008,2,10,24}, {0x4009,51,64,141},
        {0x400a,1,1,10}, {0x400b,10,33,115}, {0x400c,48,123,141}, {0x400d,63,182,78}, {0x400e,3,5,18}, {0x400f,96,127,19},
        {0x4011,112,134,141}, {0x4012,110,6,2}, {0x4013,99,62,78}, {0x4014,24,98,74}, {0x4015,16,86,128},
        {0x4016,133,298,141}, {0x4017,120,244,102}, {0x6000,61,1,81}, {0x6003,50,1,2}, {0x6004,56,1,9}, {0x600a,110,1,88},
        {0x600c,96,1,9}, {0x600d,60,1,2}, {0x600e,52,1,10}, {0x600f,12,1,2}, {0x6010,336,1,2}, {0x6011,49,1,4},
        {0x6012,60,1,7}, {0x6013,36,3,77}, {0x6014,5,1,3}, {0x6015,1,1,2}, {0x601a,20,1,10}, {0x601b,1,1,5},
        {0x601c,1,1,11}, {0x601e,1,1,2}, {0x6023,1,1,2}, {0x6029,80,1,20}, {0x602c,1,1,2}, {0x602d,1,1,2}, {0x602e,100,1,2},
        {0x602f,1,1,2}, {0x6030,96,1,43}, {0x6032,100,1,100}, {0x6033,56,1,100}, {0x6034,128,1,141,37}, {0x6035,1,1,2},
        {0x8010,1,1,100}, {0x8016,7,1,100}, {0x8017,1,1,48}, {0x801b,1,1,2}, {0x801d,40,1,100}, {0x8080,1,1,100},
        {0xa010,1,1,100}, {0xa01d,40,1,100}, {0xa080,1,1,100}, {0xe001,1,1,7}, {0xe002,1,1,2}, {0xe003,73,1,58,18},
        {0xe005,1,1,2}, {0xe007,1,1,2}, {0xe008,1,1,12}, {0xe00a,1,1,2}, {0xe00b,1,1,2}, {0xe00d,52,1,12}, {0xe00e,1,1,2},
        {0xe00f,1,1,20}, {0xe012,8,1,2}, {0xe014,5,1,11}, {0xe015,2,1,3}, {0xe016,1,1,6}, {0xe017,8,1,13}, {0xe018,1,1,2},
        {0xe019,1,1,2}, {0xe01b,1,1,17}, {0xe01c,1,1,2}, {0xe020,2,1,2}, {0xe021,1,1,7}, {0xe026,4,1,4}, {0xe027,12,1,2},
        {0xe029,5,1,2}, {0xe02a,1,1,2}, {0xe02d,8,1,2}, {0xe02f,1,1,7}, {0xe031,32,1,2}, {0xe034,1,1,2}, {0xe035,1,1,7},
        {0xe036,1,1,4}, {0xe037,1,1,4}, {0xe038,1,1,2}, {0xe03a,1,1,2}, {0xe03b,4,1,2}
    };
    int x[] = {a->origin.x, a->origin.y, a->origin.z};
    int y[] = {b->origin.x, b->origin.y, b->origin.z};
    *taken = (Taken){0};
    for (int j = 0; j < 3; ++j) {
        int root = b->root[j] - a->root[j];
        double step = ldexp(y[j], -(int)b->shift) - ldexp(x[j], -(int)a->shift);
        taken->root = fmax(taken->root, fabs((double)root));
        taken->offset = fmax(taken->offset, fabs(step - root));
        taken->root_way[j] = root;
        taken->offset_way[j] = step - root;
    }
    taken->turn = turned(from, to, old, now);
    for (unsigned i = 0; i < sizeof limits / sizeof *limits; ++i) {
        if (limits[i][0] != a->group * 256 + a->key.kind) continue;
        taken->limited = true;
        taken->carried = taken->root <= limits[i][1] && (!limits[i][4] || taken->root <= limits[i][4] || goes_on(a->root_step, taken->root_way));
        return taken->carried && taken->offset <= limits[i][2] && taken->turn * 100 <= limits[i][3];
    }
    return false;
}

/* Bit for bit where the pass before had it, seen from the same camera: it did not jump, whatever its kind, and has a vector, zero.
 * Without this every standing object of a kind nobody measured had none, and FSR's mask took its past away (upscalers-plan.md). */
static bool stands_still(const Part *a, const Part *b, const Taken *taken, const PcInterpTransform *was, const PcInterpTransform *is) {
    return a->shift == b->shift && taken->root == 0 && taken->offset == 0 &&
           !memcmp(was->r, is->r, sizeof was->r) && !memcmp(was->tr, is->tr, sizeof was->tr);
}

/* Before the answers: how far each model of this pass went, for the pass after it. */
static void note_steps(const PcHistory *now) {
    for (unsigned i = 0; i < now->count; ++i) {
        Part *part = &building->parts[i];
        const Part *q = part->key.object && part->key.site < PC_KEY_BILLBOARD ? previous_part(part) : NULL;
        for (int j = 0; q && j < 3; ++j) part->root_step[j] = part->root[j] - q->root[j];
    }
}

/* The same for the recorder of steps, also where the pair is not blended. */
static void measure(const PcHistory *now, const PcHistory *old, unsigned index, const Part *q, Taken *taken) {
    const Part *part = &building->parts[index];
    const PcProjection *p = &now->matrix[now->sample[index].point.number - 1];
    (void)continuous(q, part, pc_interp_key_previous(&part->key, NULL), &p->rt, &old->camera, &now->camera, taken);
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
 * stands in the world: only the camera moves. Left where it is in the picture, a door tore off its wall when the camera turned.
 * A PART that changed its pose too far on an object that did not jump (CARRIED: the object's own step) takes its newest pose along with
 * the object: standing where it will be, an arm hung beside the body of whoever ran. */
static void stand(const PcHistory *now, const PcHistory *old, unsigned index, const int *carried) {
    const Part *part = &building->parts[index];
    Answer *a = &building->answers[index];
    if ((part->key.site >= PC_KEY_BILLBOARD && part->key.site != PC_KEY_STAGE) || part->scale != (now->camera.shift & 31u)) return;
    a->motion = (carried ? pc_history_carried(index, carried) : pc_history_resolve(index, SIZE_MAX, PC_SCALED_WORLD)).motion;
    if (a->motion.rule == PC_INTERP_NONE) return;
    a->motion.rule = PC_INTERP_KEY;     /* no part of the ground: fill() sorts by that */
    settle(a, &now->sample[index].point, old->matrix[0].h);
}

/* One projection of the pass just finished against the pass before it: the answer both the private picture (blend) and the
 * velocity picture (pc_between_motion) read. The class says which rule refused it: an object
 * without a place in the pass before has no vector, though the private picture moves it with the camera (stand). */
static PcMotionClass resolve(const PcHistory *now, const PcHistory *old, unsigned index) {
    const PcSample *s = &now->sample[index];
    const PcVertex *v = &s->point;
    const Part *part = &building->parts[index];
    Answer *a = &building->answers[index];
    a->motion.rule = PC_INTERP_NONE;
    a->inner = s->inner;
    a->veil = s->veil;
    a->flat = a->clear = false;
    if (!s->stored) return PC_MOTION_NO_RECORD;
    if (s->wrapped) return PC_MOTION_UNRESOLVED;
    const PcProjection *p = &now->matrix[v->number - 1];
    if (!p->normal) return PC_MOTION_UNRESOLVED;
    unsigned old_h;
    if (part->key.object) {
        const PcInterpTransform *prior = pc_interp_key_previous(&part->key, NULL);
        const Part *q = prior ? previous_part(part) : NULL;
        if (!q) return PC_MOTION_NEW_OBJECT;
        a->clear = q->drawn == 1;
        if (!pc_interp_key_kept(&part->key)) {
            stand(now, old, index, NULL);
            return PC_MOTION_UNRESOLVED;
        }
        if (part->key.site >= PC_KEY_BILLBOARD) {
            if (pc_interp_object(&q->origin, &part->origin, true) != PC_INTERP_OK) return PC_MOTION_OBJECT_JUMP;
        } else {
            Taken taken;
            if (!continuous(q, part, prior, &p->rt, &old->camera, &now->camera, &taken) && !stands_still(q, part, &taken, prior, &p->rt)) {
                if (taken.carried) stand(now, old, index, taken.root_way);
                return PC_MOTION_OBJECT_JUMP;
            }
        }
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
            if (!last->stored || before.mode != after.mode) return PC_MOTION_UNRESOLVED;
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
        if (p->form != PC_SCALED_WORLD) return PC_MOTION_UNRESOLVED;
        a->motion = pc_history_resolve(index, SIZE_MAX, PC_UNKNOWN_FORM).motion;
        old_h = old->matrices ? old->matrix[0].h : 0;
    }
    if (a->motion.rule == PC_INTERP_NONE)
        return a->motion.verdict == PC_INTERP_NEW_OBJECT ? PC_MOTION_NEW_OBJECT :
               a->motion.verdict == PC_INTERP_REUSED_SLOT || a->motion.verdict == PC_INTERP_TELEPORT ? PC_MOTION_OBJECT_JUMP :
               PC_MOTION_UNRESOLVED;
    settle(a, v, old_h);
    return PC_MOTION_KNOWN;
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

/* THE GAPS OF A CUT-UP FACE. Tile_split_quad and its two map model twins send a near face as four quads, whose middle points round
 * for themselves and can fall inside the straight side of the uncut neighbour. The game closes each gap that its own picture has with a
 * thin triangle (NCLIP above 0), and sends none for the sides that have none. Half way other sides gape, and the sky showed
 * through the ground as a bright line: gaps() makes those triangles from the quads' own words. One the game sent whose gap is closed
 * half way is not drawn: over see-through water it would lie on its own quads. */

static void spot(u32 word, const GpuVkCorner *exact, double out[2]) {
    bool whole = !exact || exact->whole;
    out[0] = whole ? (int16_t)word : exact->x;
    out[1] = whole ? (int16_t)(word >> 16) : exact->y;
}

/* Twice the area of p q r, as NCLIP has it. */
static double area(const double p[2], const double q[2], const double r[2]) {
    return (q[0]-p[0])*(r[1]-p[1]) - (q[1]-p[1])*(r[0]-p[0]);
}

/* A moved textured triangle of the world on two corners and one middle of a cut-up face, or one of the map's own (flat_faces): is
 * there no gap under it any more? */
static bool closed(const Answer *const a[3], const u32 *words, const GpuVkCorner *exact) {
    if (words[0] >> 26 != 9 || !a[0] || !a[1] || !a[2]) return false;
    if (!(a[0]->flat && a[1]->flat && a[2]->flat) && !!a[0]->inner + !!a[1]->inner + !!a[2]->inner != 1) return false;
    double at[3][2];
    for (unsigned i = 0; i < 3; ++i) spot(words[1 + 2*i], exact ? &exact[i] : NULL, at[i]);
    return area(at[0], at[1], at[2]) <= 0;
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
        by[0] = a->previous.x - exact->x;
        by[1] = a->previous.y - exact->y;
    } else {
        u32 from = a->motion.from.screen;
        by[0] = (float)((s16)(from & 0xffff) - (s16)(word & 0xffff));
        by[1] = (float)((s16)(from >> 16) - (s16)(word >> 16));
    }
    return PC_MOTION_KNOWN;
}

/* THE WALL IN FRONT OF THE PLAYER. Model_draw_entry_mode1 and _mode2 make a map model face see-through when all of it is nearer than the
 * player (some kinds only when it is near the camera besides) and its four corners reach over the middle of the picture (x 151..169,
 * y 121..159), where the player stands. A wall that passes in one step is so in no finished picture, but half way it is, and hid the
 * player for that picture. So the same questions, the depths too, are asked at the places of the picture in between, for a cut-up face
 * at the corners of the whole face. What is see-through stays so. */
static bool veiled(const Answer *a) {
    /* 1-based: a cut-up face's inner points follow its fourth corner; else `a` is the first corner */
    const unsigned last = a->inner ? a->vertex.projection - a->inner : a->vertex.projection + 3;
    int low[2] = {INT32_MAX, INT32_MAX}, high[2] = {INT32_MIN, INT32_MIN};
    double nearest = INFINITY, farthest = 0;
    if (last < 4 || last > armed->count) return false;
    for (unsigned i = last - 4; i < last; ++i) {
        const Answer *c = &armed->answers[i];
        if (!c->veil || c->motion.rule == PC_INTERP_NONE) return false;
        const u32 word = pc_interp_blend(&c->motion, fraction).screen;
        const int at[2] = {(int16_t)word, (int16_t)(word >> 16)};
        for (unsigned k = 0; k < 2; ++k) {
            if (at[k] < low[k]) low[k] = at[k];
            if (at[k] > high[k]) high[k] = at[k];
        }
        const double depth = depth_at(&c->motion, fraction);
        nearest = fmin(nearest, depth);
        farthest = fmax(farthest, depth);
    }
    const double *player = armed->veil_depth, *close = armed->veil_near;
    if (farthest >= (1 - fraction)*player[0] + fraction*player[1]) return false;
    if (armed->answers[last-1].veil == PC_VEIL_NEAR && nearest >= (1 - fraction)*close[0] + fraction*close[1]) return false;
    return high[0] >= 0x97 && low[0] < 0xAA && high[1] >= 0x79 && low[1] < 0xA0;
}

/* AN OBJECT THAT TURNS SOLID. The game itself makes a door or a booth see-through while it stands before the player, and solid again in the
 * pass that has it beside him. Half way it is still before him: so an object is see-through there if either finished picture has it so.
 * All its faces must have been: one with a pane of glass in a solid body keeps the body solid. What was drawn is noted at the one part
 * that previous_part() finds for the object. The list walked last belongs to the pass before, whose parts `display` holds. */
static void clear_parts(const PcHistory *old, const FrameListInfo *list) {
    for (u32 i = 0; i < list->entries; ++i) {
        const FrameListEntry *e = framelist_entry(0, i);
        if (e->kind != FRAMELIST_DRAW || e->code >> 5 != 1) continue;
        const u32 *words = framelist_words(0, e);
        for (unsigned c = 0; c < corners_of(words[0]); ++c) {
            const PcVertex *v = e->record[c] ? pc_precise_vertex(e->record[c]) : NULL;
            if (!v || !v->projection || v->projection > old->count) continue;
            const Part *part = &display->parts[v->projection - 1];
            if (!part->key.object || memcmp(v, &old->sample[v->projection - 1].point, sizeof *v)) continue;
            const Part *found = previous_part(part);
            if (found) display->parts[found - display->parts].drawn |= e->code & 2 ? 1 : 2;
        }
    }
}

static void veil(u32 *words, const Answer *const *a, unsigned count) {
    bool clear = true;
    for (unsigned i = 0; i < count; ++i) clear &= a[i] && a[i]->clear;
    if (clear) words[0] |= 0x02000000u;
    if (words[0] >> 26 != 9 && words[0] >> 26 != 11) return;        /* map models are textured and flat */
    const Answer *from = a[0];
    for (unsigned i = 0; i < count; ++i) {
        if (!a[i]) return;
        if (a[i]->inner) from = a[i];
    }
    if (veiled(from)) words[0] |= 0x02000000u;
}

static void blend(u32 *words, const u32 record[4], GpuVkCorner *exact) {
    if (fraction == 1) return;
    const Answer *a[4] = {0};
    unsigned stride = stride_of(words[0]), count = corners_of(words[0]);
    for (unsigned i = 0; i < count; ++i) {
        u32 *word = &words[1 + stride*i], original = *word;
        a[i] = answer(record[i], original);
        if (!a[i]) continue;
        move(a[i], fraction, word, exact ? &exact[i] : NULL);
        pending_corners += *word != original;
    }
    veil(words, a, count);
    if (count == 3 && closed(a, words, exact))
        for (unsigned i = 1; i < 3; ++i) {      /* a point: no pixel */
            words[1 + 2*i] = words[1];
            if (exact) exact[i] = exact[0];
        }
}

/* The polygon at t of its way; false: a side of a cut-up face without a gap there, nothing to draw. */
static bool placed(const Edge *e, double t, GpuBetweenPolygon *p) {
    *p = e->drawn;
    unsigned stride = stride_of(p->words[0]), n = e->gap ? 4 : corners_of(p->words[0]);
    double at[4][2];
    for (unsigned i = 0; i < n; ++i) {
        u32 *word = &p->words[1 + stride*i];
        move(&e->corner[i], t, word, p->entry.exact ? &p->at[i] : NULL);
        spot(*word, p->entry.exact ? &p->at[i] : NULL, at[i]);
    }
    if (e->gap) return area(at[0], at[2], at[1]) * area(at[0], at[2], at[3]) > 0;   /* the middle on the centre's side */
    const Answer *const a[] = {&e->corner[0], &e->corner[1], &e->corner[2]};
    return n == 4 || !closed(a, p->words, p->entry.exact ? p->at : NULL);
}

/* The game's own triangle on these three corners, among the up to four behind the quads. */
static bool sent(u32 which, u32 index, const u32 *words) {
    for (u32 i = index; i < index + 4 && i < framelist_info(which)->entries; ++i) {
        const FrameListEntry *e = framelist_entry(which, i);
        if (e->kind != FRAMELIST_DRAW || e->code >> 2 != 9 || e->count != 7) return false;
        const u32 *w = framelist_words(which, e);
        unsigned same = 0;
        for (unsigned c = 1; c < 6; c += 2) same += w[c] == words[1] || w[c] == words[3] || w[c] == words[5];
        if (same == 3) return true;
    }
    return false;
}

/* If entries index-4 to index-1 are the four quads of one face, the triangles the game did not send for it. `answers`: the quads'
 * corners, or NULL to look them up in the armed frame. */
static unsigned gaps(u32 which, u32 index, const Edge *answers, Edge out[4]) {
    const FrameListEntry *e[4];
    const u32 *w[4];
    const Answer *a[4][4];
    unsigned face = 0, outer[4] = {0}, centre = 0;
    for (unsigned q = 4; q-- > 0; ) {
        if (index < 4) return 0;
        e[q] = framelist_entry(which, index - 4 + q);
        if (e[q]->kind != FRAMELIST_DRAW || e[q]->code >> 2 != 11 || e[q]->count != 9 || e[q]->unseen) return 0;
        w[q] = framelist_words(which, e[q]);
        unsigned outers = 0, centres = 0;
        for (unsigned c = 0; c < 4; ++c) {
            a[q][c] = answers ? &answers[q].corner[c] : answer(e[q]->record[c], w[q][1 + 2*c]);
            if (!a[q][c]) return 0;
            unsigned inner = a[q][c]->inner;
            if (!inner) {
                outer[q] = c;
                outers++;
                continue;
            }
            unsigned base = a[q][c]->vertex.projection - inner;
            if (face && face != base) return 0;
            face = base;
            if (inner == PC_INNER_CENTRE) {
                centre = c;         /* the last one found is quad 0's */
                centres++;
            }
        }
        if (outers != 1 || centres != 1) return 0;
    }
    GpuVkCorner at[4][4];
    for (unsigned q = 0; q < 4; ++q)
        if (e[q]->exact != e[0]->exact || (e[q]->exact && !gpu_select_exact_corners(e[q], w[q], at[q]))) return 0;
    static const unsigned char middles[] = {PC_INNER_AB, PC_INNER_AC, PC_INNER_DB, PC_INNER_DC};
    unsigned n = 0;
    for (unsigned m = 0; m < 4; ++m) {
        unsigned with[4], middle = 0, found = 0;
        for (unsigned q = 0; q < 4; ++q)
            for (unsigned c = 0; c < 4; ++c)
                if (a[q][c]->inner == middles[m]) {
                    with[found++ % 4] = q;
                    middle = c;
                }
        if (found != 2) return 0;
        const unsigned from[4][2] = {{with[0], outer[with[0]]}, {with[1], middle}, {with[1], outer[with[1]]}, {0, centre}};
        Edge *g = &out[n];
        g->gap = true;
        g->drawn.entry = *e[0];
        g->drawn.entry.code &= (u8)~8;
        g->drawn.entry.vertices = 3;
        g->drawn.entry.count = 7;
        u32 *words = g->drawn.words;
        words[0] = w[0][0] & ~0x08000000u;
        for (unsigned i = 0; i < 4; ++i) {
            unsigned q = from[i][0], c = from[i][1];
            g->corner[i] = *a[q][c];
            words[1 + 2*i] = w[q][1 + 2*c];
            words[2 + 2*i] = (w[q][2 + 2*c] & 0xffff) | (i < 2 ? w[0][2 + 2*i] & 0xffff0000u : 0);    /* the clut, then the page */
            if (e[0]->exact) g->drawn.at[i] = at[q][c];
        }
        n += !sent(which, index, words);
    }
    return n;
}

/* THE MAP'S OWN GAP TRIANGLES. Where a tile of four quads meets a tile of one, the map holds a triangle on the two ends of the
 * shared side and its middle. It has no area in the world; the game culls it (NCLIP) unless its own picture has a gap there. Half way
 * the gap can be open although neither picture has it: so the unsent ones are kept with their places, and flat_find() draws those
 * that are open. The game never made their packet: the quad on the middle lends its colour, its state and the texture of that side. */
static bool in_line(const int16_t a[3], const int16_t b[3], const int16_t p[3]) {
    int64_t u[3], v[3];
    for (int i = 0; i < 3; ++i) {
        u[i] = b[i] - a[i];
        v[i] = p[i] - a[i];
    }
    return u[1]*v[2] == u[2]*v[1] && u[2]*v[0] == u[0]*v[2] && u[0]*v[1] == u[1]*v[0];
}

static void flat_faces(const PcHistory *now, const PcHistory *old) {
    building->flats = 0;
    for (unsigned k = 0; k + 2 < now->count; ++k) {
        const PcSample *s = &now->sample[k];
        if (!s->face || s[0].corner || s[1].face != s->face || s[1].corner != 1 || s[2].face != s->face || s[2].corner != 2) continue;
        if (s[0].wrapped || s[1].wrapped || s[2].wrapped || building->parts[k].key.object) continue;
        for (unsigned m = 0; m < 3; ++m) {
            const unsigned order[3] = {(m + 1) % 3, m, (m + 2) % 3};
            const int16_t *at[3];
            bool middle = true;
            for (unsigned i = 0; i < 3; ++i) at[i] = s[order[i]].point.input;
            for (unsigned i = 0; i < 3; ++i) middle &= 2*at[1][i] == at[0][i] + at[2][i];
            if (!middle || !memcmp(at[0], at[1], 3 * sizeof *at[0])) continue;
            if (s[0].stored) {      /* the packet was made: NCLIP is asked before it */
                for (unsigned i = 0; i < 3; ++i) building->answers[k + i].flat = true;
            } else if (building->flats == FLATS) {
                flats_lost++;
            } else {
                Flat *f = &building->flat[building->flats];
                bool known = true;
                for (unsigned i = 0; i < 3 && known; ++i) {
                    f->corner[i].motion = pc_history_resolve(k + order[i], SIZE_MAX, PC_UNKNOWN_FORM).motion;
                    known = f->corner[i].motion.rule != PC_INTERP_NONE;
                    if (known) settle(&f->corner[i], &s[order[i]].point, old->matrix[0].h);
                }
                building->flats += known;
            }
            break;
        }
    }
}

static unsigned flat_slot(const int16_t at[3]) {
    return ((unsigned)(at[0]*31 + at[1])*31 + (unsigned)at[2]) % FLAT_SLOTS;
}

/* The open ones of the armed frame, each behind the first polygon that has its middle for a corner and a side on its line. */
static void flat_find(u32 which) {
    static unsigned heads[FLAT_SLOTS], chain[FLATS];
    static bool done[FLATS];
    filling.flats = filling.next_flat = 0;
    if (fraction == 1 || !armed->flats) return;
    memset(heads, 0, sizeof heads);
    for (unsigned i = 0; i < armed->flats; ++i) {
        unsigned slot = flat_slot(armed->flat[i].corner[1].vertex.input);
        chain[i] = heads[slot];
        heads[slot] = i + 1;
        done[i] = false;
    }
    for (u32 index = 0; index < framelist_info(which)->entries; ++index) {
        const FrameListEntry *e = framelist_entry(which, index);
        if (e->kind != FRAMELIST_DRAW || (e->code >> 2 != 9 && e->code >> 2 != 11) || e->unseen) continue;
        const u32 *w = framelist_words(which, e);
        const unsigned n = corners_of(w[0]);
        const Answer *a[4];
        bool world = true;
        for (unsigned c = 0; c < n && world; ++c) {
            a[c] = answer(e->record[c], w[1 + 2*c]);
            world = a[c] && a[c]->motion.rule == PC_INTERP_WORLD;
        }
        if (!world) continue;
        for (unsigned c = 0; c < n; ++c)
            for (unsigned next = heads[flat_slot(a[c]->vertex.input)]; next; next = chain[next - 1]) {
                const Flat *f = &armed->flat[next - 1];
                const int16_t *from = f->corner[0].vertex.input, *to = f->corner[2].vertex.input;
                unsigned side = 4, off = 4;
                if (done[next - 1] || memcmp(f->corner[1].vertex.input, a[c]->vertex.input, sizeof f->corner[1].vertex.input)) continue;
                for (unsigned i = 0; i < n; ++i)
                    if (!in_line(from, to, a[i]->vertex.input)) off = i;
                    else if (memcmp(a[i]->vertex.input, a[c]->vertex.input, sizeof a[i]->vertex.input)) side = i;
                if (side == 4 || off == 4) continue;
                done[next - 1] = true;
                Edge g = {.gap = true, .corner = {f->corner[0], f->corner[1], f->corner[2], *a[off]}};
                GpuVkCorner at[4];
                if (e->exact) {
                    if (!gpu_select_exact_corners(e, w, at)) continue;
                    g.drawn.at[3] = at[off];
                    for (unsigned i = 0; i < 3; ++i) (void)pc_steady_place(&f->corner[i].vertex, &g.drawn.at[i]);
                }
                g.drawn.entry = *e;
                g.drawn.entry.code &= (u8)~8;
                g.drawn.entry.vertices = 3;
                g.drawn.entry.count = 7;
                u32 *words = g.drawn.words;
                words[0] = w[0] & ~0x08000000u;
                for (unsigned i = 0; i < 4; ++i) words[1 + 2*i] = g.corner[i].vertex.screen;
                words[2] = (w[2 + 2*side] & 0xffff) | (w[2] & 0xffff0000u);
                words[4] = (w[2 + 2*c] & 0xffff) | (w[4] & 0xffff0000u);
                words[6] = w[2 + 2*side] & 0xffff;
                if (!placed(&g, fraction, &filling.flat[filling.flats])) continue;
                filling.before[filling.flats++] = index + 1;
            }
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
    out->gap = false;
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
        a->inner = old->sample[index].inner;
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
static u32 fill(u32 which, u32 index, GpuBetweenPolygon *out) {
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
        GpuBetweenPolygon *p = &out[n];
        if (!placed(e, 1 - fraction, p)) continue;
        n++;
        /* the other buffer's place in VRAM: the drawing area and the offset are this list's */
        memcpy(&p->entry.env[2], &framelist_entry(which, filling.last)->env[2], 3 * sizeof p->entry.env[0]);
    }
    edges_drawn += n;
    return n;
}

static u32 beside_list(u32 which, u32 index, const GpuBetweenPolygon **out) {
    Edge gap[4];
    u32 n = 0;
    if (index == 0) flat_find(which);
    while (filling.next_flat < filling.flats && filling.before[filling.next_flat] == index) filling.out[n++] = filling.flat[filling.next_flat++];
    flats_drawn += n;
    const u32 flat = n;
    if (fraction != 1)
        for (unsigned i = 0, found = gaps(which, index, NULL, gap); i < found; ++i) {
            const Answer *const middle[] = {&gap[i].corner[1]};
            if (!placed(&gap[i], fraction, &filling.out[n])) continue;
            veil(filling.out[n++].words, middle, 1);
        }
    gaps_drawn += n - flat;
    *out = filling.out;
    return n + fill(which, index, filling.out + n);
}

static bool stopped;    /* it was on before: what was noted of the camera then is no neighbour of what comes next */

static void release(void) {
    stopped = true;
    gpu_select_between_fill(NULL);
    pc_history_observe(NULL);
    pc_history_enable(false);
    pc_precise_lookup_use(PC_PRECISE_BETWEEN, 0);
    free(frames);
    frames = building = display = armed = NULL;
}

/* `replay`: the private picture is wanted too, not the answers alone. */
static bool start(double t, bool replay) {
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
    replaying = replay;
    pc_interp_keys_enable(true);
    if (replay) {
        gpu_select_motion_lists();
        gpu_select_between_fill(beside_list);
    } else {
        gpu_select_answer_lists();
    }
    pc_backdrop_enable(t);
    pc_history_observe(observe);
    pc_history_begin();
    return true;
}

bool pc_between_enable(double t) {
    return t >= 0 && t <= 1 && start(t, true);
}

/* On already with the private picture: that gives the same answers. */
bool pc_between_answers(void) {
    if (frames) return true;
    if (!start(1, false)) return false;
    shot.reset |= stopped;
    follow = (PcFollowHistory){0};
    return true;
}

void pc_between_answers_off(void) {
    if (!frames || replaying) return;
    pc_between_recording = 0;
    pc_interp_keys_enable(false);
    gpu_select_answer_lists_off();
    release();
}

bool pc_between_play(bool on) {
    if (on) {
        /* a developer's --frame-list has the lists for itself */
        if (gpu_select_framelist_on() || !start(0, true)) return false;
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

/* How many pixels a corner's own movement is, the camera's apart: from where it would have been in the pass before had its object
 * stood still (`stand`) to where it was. A model's corner has no number of its own in its part, so the sample previous_part finds is
 * any of the part's; where this one was comes from its place in the model and the part's transform of the pass before. */
static double own_way(const PcHistory *now, const PcHistory *old, unsigned index, const PcSample *last) {
    const Part *part = &building->parts[index];
    const PcVertex *v = &now->sample[index].point;
    PcInterpScreen was = {last->point.x, last->point.y, last->point.screen};

    if (!fixed_quad(part->key.site)) {
        const PcProjection *p = &now->matrix[v->number - 1], *lens = &old->matrix[last->point.number - 1];
        PcInterpCamera before = old->camera, after = now->camera;
        PcInterpVertex in = {.newest = {v->x, v->y, v->screen}, .keyed = true, .object = PC_INTERP_OK, .current = p->rt,
                             .previous = pc_interp_key_previous(&part->key, NULL)};
        before.h = lens->h;
        after.h = p->h;
        memcpy(before.offset, lens->offset, sizeof before.offset);
        memcpy(after.offset, p->offset, sizeof after.offset);
        memcpy(in.model, v->input, sizeof in.model);
        memcpy(in.view, v->view, sizeof in.view);
        PcInterpMotion m = pc_interp_resolve(&in, true, &before, &after, PC_INTERP_OK);
        if (m.rule == PC_INTERP_NONE) return -1;
        was = m.from;
    }
    const PcInterpScreen *from = &building->answers[index].motion.from;
    return hypot(from->x - was.x, from->y - was.y);
}

static void tell(const PcHistory *now, const PcHistory *old, unsigned index, PcMotionClass why) {
    const Part *part = &building->parts[index];
    const PcInterpMotion *m = &building->answers[index].motion;
    const Part *q = part->key.object ? previous_part(part) : NULL;
    const PcSample *last = q ? &old->sample[q - display->parts] : NULL;
    bool model = part->key.object && part->key.site < PC_KEY_BILLBOARD;
    PcBetweenPoint p = {.why = why, .shown = m->rule != PC_INTERP_NONE, .own = -1};

    p.moved = p.shown && m->from.screen != m->to.screen;
    if (p.shown && last) p.own = own_way(now, old, index, last);
    if (model && q) {
        Taken taken;
        measure(now, old, index, q, &taken);
        p.unlimited = !taken.limited;
        p.first = !index || memcmp(&part->key, &building->parts[index - 1].key, sizeof part->key) != 0;
        p.group = part->group;
        p.kind = part->key.kind;
        p.root = taken.root;
        p.offset = taken.offset;
    }
    listener->point(index, &p);
}

/* How far a corner went in the pass by its model's own movement: its place in the pass before, seen as the camera saw it then, against
 * the place it has now, seen by the same camera (`stand`). Below 0: not known. */
static double reach_of(const PcHistory *now, const PcHistory *old, unsigned index, const Part *q) {
    const Part *part = &building->parts[index];
    const PcVertex *v = &now->sample[index].point;
    const PcSample *last = &old->sample[q - display->parts];
    const PcProjection *p = &now->matrix[v->number - 1], *lens = &old->matrix[last->point.number - 1];
    PcInterpVertex in = {.newest = {v->x, v->y, v->screen}, .keyed = true, .object = PC_INTERP_OK, .current = p->rt};
    PcInterpCamera before = old->camera, after = now->camera;

    in.previous = pc_interp_key_previous(&part->key, NULL);
    if (!in.previous || !p->normal || !lens->normal || (now->camera.shift & 31u) != part->scale || now->sample[index].wrapped || last->wrapped) return -1;
    before.h = lens->h;
    after.h = p->h;
    memcpy(before.offset, lens->offset, sizeof before.offset);
    memcpy(after.offset, p->offset, sizeof after.offset);
    memcpy(in.model, v->input, sizeof in.model);
    memcpy(in.view, v->view, sizeof in.view);
    PcInterpMotion moved = pc_interp_resolve(&in, true, &before, &after, PC_INTERP_OK);
    PcInterpMotion stood = pc_history_resolve(index, SIZE_MAX, PC_SCALED_WORLD).motion;
    if (moved.rule == PC_INTERP_NONE || stood.rule == PC_INTERP_NONE) return -1;
    double sum = 0;
    for (int i = 0; i < 3; ++i) sum += (moved.previous[i] - stood.previous[i]) * (moved.previous[i] - stood.previous[i]);
    return ldexp(sqrt(sum), -(int)(old->camera.shift & 31));
}

/* The steps of the models' parts, each once: its corners stand one behind the other. */
static void tell_steps(const PcHistory *now, const PcHistory *old, bool blended) {
    for (unsigned i = 0; i < now->count; ) {
        const Part *part = &building->parts[i], *q = NULL;
        unsigned first = i;

        while (i < now->count && !memcmp(&building->parts[i].key, &part->key, sizeof part->key)) i++;
        if (part->key.object && part->key.site < PC_KEY_BILLBOARD) q = previous_part(part);
        if (!q) continue;
        PcBetweenStep s = {.key = &part->key, .group = part->group, .blended = blended, .reach = -1};
        Taken taken;
        measure(now, old, first, q, &taken);
        s.turn = isfinite(taken.turn) ? taken.turn : -1;
        memcpy(s.root, taken.root_way, sizeof s.root);
        memcpy(s.offset, taken.offset_way, sizeof s.offset);
        for (unsigned k = first; blended && k < i; ++k) s.reach = fmax(s.reach, reach_of(now, old, k, q));
        for (unsigned k = first; k < i; ++k) {
            const u32 at = now->sample[k].point.screen;
            const int xy[2] = {(s16)at, (s16)(at >> 16)};
            for (unsigned j = 0; j < 2; ++j) {
                s.box[j] = k == first || xy[j] < s.box[j] ? xy[j] : s.box[j];
                s.box[j + 2] = k == first || xy[j] > s.box[j + 2] ? xy[j] : s.box[j + 2];
            }
        }
        listener->step(&s);
    }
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
        shot.reset |= follow_cut(&follow);
    } else {
        follow = (PcFollowHistory){0};
    }
    pass.camera_reset |= shot.reset;
    pass.has_camera = now && now->views == 1;
    last_shot = shot;
    memset(&shot, 0, sizeof shot);
    const FrameListInfo *list = framelist_info(0);
    building->prior_list = list->number;
    bool listless = listener && gpu_select_mode() == GPU_SELECT_SOFT;
    bool lists = (listless || (list->state == FRAMELIST_WHOLE && list->replayable &&
                 list->number == display->prior_list + 1)) && now && !now->lost;
    verdict = now ? pc_interp_eligible(old ? &old->pass : NULL, &pass) : PC_INTERP_FIRST;
    if (verdict == PC_INTERP_OK && (!lists || old->lost)) verdict = PC_INTERP_RESET;
    building->eligible = verdict == PC_INTERP_OK;
    building->count = now ? now->count : 0;
    if (listener) listener->pass(verdict, &pass);
    if (now && old && display->count == old->count) note_steps(now);
    if (building->eligible) clear_parts(old, list);
    if (building->eligible)
        for (unsigned i = 0; i < now->count; ++i) {
            PcMotionClass why = resolve(now, old, i);
            building->answers[i].why = why;
            if (building->parts[i].key.object && (why == PC_MOTION_NEW_OBJECT || why == PC_MOTION_OBJECT_JUMP) &&
                building->answers[i].motion.rule == PC_INTERP_NONE) stand(now, old, i, NULL);
            if (listener) tell(now, old, i, why);
        }
    if (building->eligible) {
        const PcHistory *const pass_of[2] = {old, now};
        for (unsigned i = 0; i < 2; ++i) {
            const int shift = -(int)(pass_of[i]->camera.shift & 31);
            building->veil_near[i] = ldexp(0x181, shift);
            building->veil_depth[i] = pass_of[i]->veil_depth ? ldexp(pass_of[i]->veil_depth, shift) : ldexp(now->veil_depth, -(int)(now->camera.shift & 31));
        }
    }
    if (listener && listener->step && now && old && display->count == old->count) tell_steps(now, old, building->eligible);
    building->flats = 0;
    if (building->eligible) flat_faces(now, old);
    building->edges = 0;
    if (building->eligible)
        for (u32 i = 0, run = 0; i < list->entries; ++i) {
            const FrameListEntry *e = framelist_entry(0, i);
            unsigned before = building->edges;
            edge(old, e, framelist_words(0, e));
            run = building->edges > before ? run + 1 : 0;
            if (run < 4 || building->edges + 4 > EDGES) continue;
            Edge *last = &building->edge[building->edges];
            unsigned found = gaps(0, i + 1, last - 4, last);
            for (unsigned k = 0; k < found; ++k) memcpy(last[k].depth, last[-1].depth, sizeof last->depth);
            building->edges += found;
            if (found) run = 0;
        }
    /* At this frame top the previous OT has been drawn, but its ending
     * flip is still ahead. Preserve display until the flip consumes it. */
    armed = display;
    const FrameListInfo *previous = framelist_info(1);
    bool consecutive = previous->state == FRAMELIST_WHOLE && previous->replayable &&
                       previous->number == armed->prior_list && list->number == armed->prior_list + 1;
    gpu_select_between(replaying && !ahead && armed->eligible && consecutive ? blend : NULL);
    Frame *spare = display;
    display = building;
    building = spare;
    memset(building->heads, 0, sizeof building->heads);
    pc_history_begin();
}
