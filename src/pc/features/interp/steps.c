/* steps.h: what still moves at 30 while 60 pictures a second are shown.
 *
 * WHO DREW IT. The game takes its packets one behind the other from the pointer at scratchpad +0x70. Each time something begins or
 * ends to draw (keys.c tells it) the pointer is noted, so a packet's address names what wrote it, also where no element was keyed
 * and no corner projected. A queued effect's packet was taken while its owner stepped and filled later: it is found by its own
 * address first.
 *
 * Passes: at a frame top the pass just built becomes the one that is walked next (between.c), and its notes with it. */
#include "steps.h"

#include "backdrop.h"
#include "between.h"
#include "eligible.h"
#include "frame_rate.h"
#include "gpu_select.h"
#include "gpu_soft.h"
#include "keys.h"
#include "objhdr.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "../precise/record.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#if defined(__linux__) && defined(__GLIBC__)
#include <execinfo.h>
extern const char __executable_start[];
#endif

extern u8 D_8009F108[], Pool_class40_records[], Pool_child_effect_records[], Pool_class60_records[], Pool_class80_records[],
          Pool_classC0_records[], Pool_classE0_records[];
extern u32 Actor_kind_handlers[], Effect_kind_handlers[];

enum { KINDS = 1024, STEP = 1024, STAGES = 64, NOTES = 4096, MARKS = 8192, OWNERS = 256, CALLERS = 2048, DEPTH = 8, ROWS = 1u << 15, SET = 1u << 17, REASONS = 32,
       QUEUE = 256, SHADOWS = 64, HANDLERS = 4096, PLACES = 1024 };

/* One thing that drew. `site`: PcInterpSite, or 0 for what no drawer announced; `kind` is then the class of the pool stepped last. */
typedef struct {
    unsigned site, group, kind, why, caller;
    u32 handler;            /* the PS1 address the game's own table holds; 0: none (the player, what is outside every step) */
    const void *owner;
    uint64_t generation;
} Note;

typedef struct {
    const u8 *at;
    unsigned note;
} Mark;

typedef struct {
    Note note[NOTES];
    Mark mark[MARKS], packet[QUEUE];
    unsigned notes, marks, packets;
    unsigned short place[PLACES];       /* packet number plus one by its address */
    bool sorted;                        /* the marks' addresses only grow */
} Built;

typedef struct {
    uint64_t key[SET];
    unsigned stamp[SET], now, count;
} Set;

typedef struct {
    Note note;              /* owner and generation: 0 */
    unsigned stage, result, group;      /* group: the GP0 command's, 1 polygon, 2 line, 3 rectangle */
    uint64_t primitives, outside, area, corners;
    double most;            /* pixels of own movement, the largest; below 0: not known */
    unsigned passes, first, last;
} Row;

typedef struct {
    float own;
    unsigned char shown, moved, unlimited;
} Point;

/* How far the parts of one kind of model moved from pass to pass, in world units: what a limit is made from. */
typedef struct {
    unsigned stage, group, kind;
    bool unlimited;
    uint64_t parts;
    unsigned step[2][STEP + 1];     /* the object's own, the part's against its object; the last: STEP or more */
} Kind;

typedef struct {
    const void *owner;
    uint64_t generation;
    u32 handler;
    unsigned seen;
} Owner;

typedef struct {
    uint64_t passes, pairs, verdict[REASONS], areas;
    uint64_t moved, usable;                      /* corners that moved in the picture, and of them those with a place in the pass before */
    uint64_t reused;                             /* an owner's slot taken by another object between two passes */
} Stage;

typedef struct {
    unsigned stage, group, kind;
    u32 handler;
    uint64_t passes;
} Handler;

typedef struct {
    Built built[2], *build, *walk;
    Set drawn[2], seen[2];      /* the primitives, and the elements, of the pass being walked and of the one before it */
    unsigned swap;
    Point point[PC_HISTORY_POINTS];
    unsigned points;
    bool pair;                  /* the pass being walked can be blended with the one before */
    unsigned stage, pass, built_pass, last_class;
    Owner owner[OWNERS];
    Note queue[QUEUE], shadow[SHADOWS];
    void *caller[CALLERS][DEPTH];
    unsigned callers;
    Row row[ROWS];
    unsigned rows;
    Handler handler[HANDLERS];
    unsigned handlers;
    Kind kind[KINDS];
    unsigned kinds;
    Stage of[STAGES];
    uint64_t heard, lost, disorder;
    GpuSoftStats from;
    FILE *out, *parts;
    uint32_t part_records;
    unsigned verdict, area;
} Steps;

static Steps *g;

static const char *const results[PC_STEPS_RESULTS] = {"smooth", "camera", "still", "fresh", "jump", "no-limit", "part", "refused", "no-key", "no-record"};

static uint64_t mix(uint64_t h, uint64_t v) {
    h = (h ^ v) * 0x9E3779B97F4A7C15ull;
    return h ^ h >> 29;
}

/* ---- sets of one pass ----------------------------------------------------------------------------------------------------------- */

static void set_clear(Set *s) {
    s->now++;
    s->count = 0;
}

static bool set_has(const Set *s, uint64_t key) {
    for (unsigned i = (unsigned)(key % SET), n = 0; n < SET && s->stamp[i] == s->now; i = (i + 1) % SET, ++n)
        if (s->key[i] == key) return true;
    return false;
}

static void set_add(Set *s, uint64_t key) {
    unsigned i = (unsigned)(key % SET);

    while (s->stamp[i] == s->now) {
        if (s->key[i] == key) return;
        i = (i + 1) % SET;
    }
    if (s->count == SET - 1) {
        g->lost++;
        return;
    }
    s->count++;
    s->stamp[i] = s->now;
    s->key[i] = key;
}

/* ---- the pass being built ------------------------------------------------------------------------------------------------------- */

static const u8 *packet_pointer(void) {
    u32 at;

    memcpy(&at, g_scratch + 0x70, sizeof(at));
    return at ? PS1_P(u8, at) : NULL;
}

static unsigned note_add(const Note *n) {
    if (g->build->notes == NOTES) {
        g->lost++;
        return 0;
    }
    g->build->note[g->build->notes] = *n;
    return g->build->notes++;
}

static void mark(const Note *n) {
    Built *b = g->build;
    const u8 *at = packet_pointer();

    if (!at) return;
    if (b->marks && at < b->mark[b->marks - 1].at) {        /* the game changed to another bank of packets */
        g->disorder++;
        b->sorted = false;
    }
    if (b->marks && at == b->mark[b->marks - 1].at) b->marks--;         /* the one before drew nothing */
    if (b->marks == MARKS) {
        g->lost++;
        return;
    }
    b->mark[b->marks++] = (Mark){at, note_add(n)};
}

static unsigned class_of(const ObjHdr *head) {
    return head->pool_id & (head->pool_id < 32 ? 0xF0u : 0xE0u);
}

static bool within(const u8 *p, const u8 *pool, size_t size) {
    return p >= pool && p < pool + size;
}

static u32 table(unsigned scratch, unsigned index) {
    u32 at;

    memcpy(&at, g_scratch + scratch, sizeof(at));
    return at ? PS1_P(u32, at)[index] : 0;
}

/* the walks of src/main/game_states.c (Actor_step_pool_20 ... Effect_step_main_pool): the same tables, the same indices */
static u32 handler_of(const void *record) {
    const ObjHdr *head = record;
    const u8 *p = record;
    unsigned kind = head->kind, sub = head->sub;
    u32 kinds;

    if (within(p, D_8009F108, 0x3C00)) return (kinds = table(0x58, kind)) ? PS1_P(u32, kinds)[sub] : 0;
    if (within(p, Pool_class40_records, 0x1690)) return (kinds = table(0x5C, kind)) ? PS1_P(u32, kinds)[sub] : 0;
    if (within(p, Pool_child_effect_records, 0x10C0)) return Actor_kind_handlers[kind];
    if (within(p, Pool_class60_records, 0x2180)) return kind < 0x80 ? table(0x60, kind) : Actor_kind_handlers[kind];
    if (within(p, Pool_class80_records, 0x1200)) return kind < 0x80 ? table(0x64, kind) : Effect_kind_handlers[kind];
    if (within(p, Pool_classC0_records, 0x240)) return table(0x68, kind);
    if (within(p, Pool_classE0_records, 0xA00)) return table(0x6C, kind);
    return 0;
}

static Owner *owner_of(const void *p, bool add) {
    Owner *spare = NULL;

    for (unsigned i = 0; i < OWNERS; ++i) {
        if (g->owner[i].owner == p) return &g->owner[i];
        if (!spare && !g->owner[i].owner) spare = &g->owner[i];
    }
    if (add && !spare) g->lost++;
    if (add && spare) spare->owner = p;
    return add ? spare : NULL;
}

static Note note_of(unsigned site, const void *owner, uint64_t generation, unsigned why) {
    Note n = {.site = site, .why = why, .owner = owner, .generation = generation};

    if (owner) {
        const Owner *o = owner_of(owner, false);
        n.group = class_of(owner);
        n.kind = ((const ObjHdr *)owner)->kind;
        if (o && o->generation == generation) n.handler = o->handler;
    }
    return n;
}

static void between_steps(void) {
    const Note n = {.kind = g->last_class, .why = PC_ELEMENT_REASONS};
    mark(&n);
}

static void on_step(const void *actor, uint64_t generation) {
    if (!actor) {
        between_steps();
        return;
    }
    Owner *o = owner_of(actor, true);
    u32 handler = handler_of(actor);

    if (o) {
        if (o->generation && o->generation != generation && o->seen + 1 == g->built_pass) g->of[g->stage].reused++;
        o->generation = generation;
        o->handler = handler;
        o->seen = g->built_pass;
    }
    g->last_class = class_of(actor);
    Note n = note_of(0, actor, generation, PC_ELEMENT_REASONS);
    n.handler = handler;
    mark(&n);
    for (unsigned i = 0; i < g->handlers; ++i) {
        Handler *h = &g->handler[i];
        if (h->stage == g->stage && h->handler == handler && h->group == n.group && h->kind == n.kind) {
            h->passes++;
            return;
        }
    }
    if (g->handlers == HANDLERS) g->lost++;
    else g->handler[g->handlers++] = (Handler){g->stage, n.group, n.kind, handler, 1};
}

/* The calls that led here, once each; 0: not known on this system. */
static unsigned caller(void) {
    void *at[DEPTH + 1] = {NULL};

#if defined(__linux__) && defined(__GLIBC__)
    int n = backtrace(at, DEPTH + 1);
    for (int i = n; i <= DEPTH; ++i) at[i] = NULL;
#endif
    for (unsigned i = 0; i < g->callers; ++i)
        if (!memcmp(g->caller[i], at + 1, sizeof(g->caller[i]))) return i;
    if (g->callers == CALLERS) {
        g->lost++;
        return 0;
    }
    memcpy(g->caller[g->callers], at + 1, sizeof(g->caller[0]));
    return g->callers++;
}

static void on_queued(bool shadow, unsigned index, const void *owner, uint64_t generation) {
    if (index >= (shadow ? (unsigned)SHADOWS : (unsigned)QUEUE)) return;
    Note *n = &(shadow ? g->shadow : g->queue)[index];
    *n = note_of(0, owner, generation, 0);
    n->caller = caller();
}

static unsigned place_of(const void *packet) {
    return (unsigned)(((uintptr_t)packet >> 2) % PLACES);
}

static void on_draw(unsigned site, unsigned index, const void *owner, uint64_t generation, unsigned why, const void *rec) {
    Note n;

    if (site < PC_KEY_SPRITE) {
        n = note_of(site, owner, generation, why);
    } else {        /* what the queue's writer was: the owner may be gone by now */
        n = (site == PC_KEY_SHADOW ? g->shadow : g->queue)[index % (site == PC_KEY_SHADOW ? SHADOWS : QUEUE)];
        n.site = site;
        n.why = why;
    }
    mark(&n);
    if (site == PC_KEY_SPRITE || site == PC_KEY_LINE || site == PC_KEY_SQUARE) {
        Built *b = g->build;
        if (b->packets == QUEUE) {
            g->lost++;
            return;
        }
        b->packet[b->packets++] = (Mark){rec, note_add(&n)};
        unsigned i = place_of(rec);
        while (b->place[i]) i = (i + 1) % PLACES;
        b->place[i] = (unsigned short)b->packets;
    }
}

/* ---- the pass being walked ------------------------------------------------------------------------------------------------------ */

static void on_pass(PcInterpReason verdict, const PcInterpPass *pass) {
    Built *next = g->walk;

    g->walk = g->build;
    g->build = next;
    next->notes = next->marks = next->packets = 0;
    next->sorted = true;
    memset(next->place, 0, sizeof(next->place));
    g->swap ^= 1;
    set_clear(&g->drawn[g->swap]);
    set_clear(&g->seen[g->swap]);
    g->pair = verdict == PC_INTERP_OK;
    g->stage = pass->stage % STAGES;
    g->verdict = verdict;
    g->area = pass->area;
    g->points = 0;
    Stage *s = &g->of[g->stage];
    s->passes++;
    s->pairs += g->pair;
    s->verdict[verdict % REASONS]++;
    s->areas |= 1ull << (pass->area & 63u);
    g->built_pass++;
    g->last_class = 0;
    between_steps();
}

static void on_kind(const PcBetweenPoint *p) {
    unsigned i = 0;

    while (i < g->kinds && (g->kind[i].stage != g->stage || g->kind[i].group != p->group || g->kind[i].kind != p->kind)) i++;
    if (i == KINDS) {
        g->lost++;
        return;
    }
    Kind *k = &g->kind[i];
    if (i == g->kinds) {
        g->kinds++;
        *k = (Kind){.stage = g->stage, .group = p->group, .kind = p->kind, .unlimited = p->unlimited};
    }
    k->parts++;
    k->step[0][p->root < STEP ? (unsigned)ceil(p->root) : STEP]++;
    k->step[1][p->offset < STEP ? (unsigned)ceil(p->offset) : STEP]++;
}

static void on_point(unsigned index, const PcBetweenPoint *p) {
    if (index >= PC_HISTORY_POINTS) return;
    g->point[index] = (Point){(float)p->own, p->shown, p->moved, p->unlimited};
    g->points = index + 1;
    if (p->first) on_kind(p);
}

_Static_assert(sizeof(PcStepsPart) == 64, "tools/pc/stage_steps.py reads the records by this size");

static void on_part(const PcBetweenStep *p) {
    const PcInterpKey *k = p->key;
    const Owner *o = owner_of(k->object, false);
    uint64_t part = mix(mix(mix(mix(k->site, k->part), k->model), k->mesh), k->draw);
    PcStepsPart r = {.pass = g->pass, .generation = (uint32_t)k->generation, .handler = o && o->generation == k->generation ? o->handler : 0,
                     .part = (uint32_t)(part ^ part >> 32), .stage = (uint8_t)g->stage, .area = (uint8_t)g->area, .verdict = (uint8_t)g->verdict,
                     .group = (uint8_t)p->group, .kind = (uint8_t)k->kind, .site = (uint8_t)k->site,
                     .root = {p->root[0], p->root[1], p->root[2]},
                     .offset = {(float)p->offset[0], (float)p->offset[1], (float)p->offset[2]}, .reach = (float)p->reach, .turn = (float)p->turn,
                     .box = {(int16_t)p->box[0], (int16_t)p->box[1], (int16_t)p->box[2], (int16_t)p->box[3]}};

    (void)fwrite(&r, sizeof(r), 1, g->parts);       /* a failed write is found at the close */
    g->part_records++;
}

/* The life gauge and other screen pieces keep packets of their own outside the pass's bank: behind the last mark of the one bank and
 * before the first of the other. Both answers carry the same name, or such a piece is a new one in every pass. */
static const Note *writer(const u8 *tag) {
    static const Note nobody = {.why = PC_ELEMENT_REASONS};
    const Built *b = g->walk;
    const Mark *best = NULL;

    for (unsigned i = place_of(tag); b->place[i]; i = (i + 1) % PLACES)
        if (b->packet[b->place[i] - 1].at == tag) return &b->note[b->packet[b->place[i] - 1].note];
    if (b->sorted) {
        unsigned low = 0, high = b->marks;      /* the last mark at or before the packet */
        while (low < high) {
            unsigned middle = (low + high) / 2;
            if (b->mark[middle].at <= tag) low = middle + 1;
            else high = middle;
        }
        if (low) best = &b->mark[low - 1];
    } else {
        for (unsigned i = 0; i < b->marks; ++i)
            if (b->mark[i].at <= tag && (!best || b->mark[i].at >= best->at)) best = &b->mark[i];
    }
    return best ? &b->note[best->note] : &nobody;
}

static void count(const Note *n, unsigned group, PcStepsResult result, unsigned corners, bool outside, unsigned area, double own) {
    Row key = {.note = *n, .stage = g->stage, .result = result, .group = group};
    key.note.owner = NULL;
    key.note.generation = 0;
    uint64_t h = mix(mix(mix(mix(key.stage, result * 8u + group), key.note.handler), key.note.site * 65536u + key.note.group * 256u + key.note.kind),
                key.note.why * 65536u + key.note.caller);
    unsigned i = (unsigned)(h % ROWS);
    Row *r;

    for (;; i = (i + 1) % ROWS) {
        r = &g->row[i];
        if (!r->primitives) {
            if (g->rows == ROWS - 1) {
                g->lost++;
                return;
            }
            g->rows++;
            *r = key;
            r->most = -1;
            r->first = g->pass;
            r->passes = 1;
            break;
        }
        if (r->stage == key.stage && r->result == key.result && r->group == key.group && r->note.site == key.note.site &&
            r->note.group == key.note.group && r->note.kind == key.note.kind && r->note.why == key.note.why &&
            r->note.caller == key.note.caller && r->note.handler == key.note.handler) {
            r->passes += r->last != g->pass;
            break;
        }
    }
    r->last = g->pass;
    r->primitives++;
    r->outside += outside;
    r->corners += corners;
    r->area += area;
    if (own > r->most) r->most = own;
}

/* the box of a primitive's corners inside the drawing area, in pixels; 0: nothing of it can be seen */
static unsigned visible(const s16 at[][2], unsigned n, int w, int h) {
    GpuSoftEnv env;
    int low[2] = {32767, 32767}, high[2] = {-32768, -32768};

    gpu_soft_env(&env);
    int offset[2] = {(int)(env.e[4] << 21) >> 21, (int)(env.e[4] << 10) >> 21};
    int first[2] = {(int)(env.e[2] & 1023u), (int)(env.e[2] >> 10 & 511u)}, last[2] = {(int)(env.e[3] & 1023u), (int)(env.e[3] >> 10 & 511u)};
    int size[2] = {w, h};
    for (unsigned k = 0; k < 2; ++k) {
        for (unsigned i = 0; i < n; ++i) {
            if (at[i][k] < low[k]) low[k] = at[i][k];
            if (at[i][k] + size[k] > high[k]) high[k] = at[i][k] + size[k];
        }
        low[k] += offset[k];
        high[k] += offset[k];
        if (low[k] < first[k]) low[k] = first[k];
        if (high[k] > last[k] + 1) high[k] = last[k] + 1;
        if (high[k] <= low[k]) return 0;
    }
    return (unsigned)(high[0] - low[0]) * (unsigned)(high[1] - low[1]);
}

static uint64_t element(const Note *n) {
    return mix(mix(mix(n->generation ? n->generation : n->handler, n->site * 256u + n->kind), n->caller), 0xE1E3E47ull);
}

static void primitive(const u32 *words, u32 count_words) {
    unsigned code = words[0] >> 24, group = code >> 5, n = 1, stride = 1;
    int w = 1, h = 1;
    s16 at[64][2];

    if (group == 1) {
        n = code & 8 ? 4 : 3;
        stride = 1 + (code >> 2 & 1) + (code >> 4 & 1);
    } else if (group == 2) {
        stride = 1 + (code >> 4 & 1);
        n = code & 8 ? (count_words - 1) / stride : 2;      /* a polyline's last word is its end mark */
        if (n > 64) n = 64;
    } else {
        static const int sizes[4] = {0, 1, 8, 16};
        w = h = sizes[code >> 3 & 3];
        if (!w) {
            w = (int)(words[count_words - 1] & 1023u);
            h = (int)(words[count_words - 1] >> 16 & 511u);
        }
    }
    const Note *who = writer((const u8 *)words - sizeof(u32));      /* a packet's first command stands behind its tag; a later one is found by the marks */
    uint64_t self = element(who), place = mix(self, code);
    for (unsigned i = 0; i < n; ++i) {
        u32 word = words[1 + i * stride];
        at[i][0] = (s16)word;
        at[i][1] = (s16)(word >> 16);
        place = mix(place, word);
    }
    if (group == 3) place = mix(mix(place, (u32)w), (u32)h);
    set_add(&g->drawn[g->swap], place);
    set_add(&g->seen[g->swap], self);
    if (!g->pair) return;

    const bool was = set_has(&g->drawn[g->swap ^ 1], place), known = set_has(&g->seen[g->swap ^ 1], self);
    unsigned area = visible((const s16 (*)[2])at, n, w, h);
    PcStepsResult worst = PC_STEPS_SMOOTH;
    double most = -1;
    unsigned layer = 0;
    int state = group == 3 ? pc_backdrop_holds(words) : -1;

    if (state >= 0) layer = 1;
    unsigned moved = 0, usable = 0;
    for (unsigned i = 0; i < n; ++i) {
        PcVertex v;
        PcStepsResult one;
        double own = -1;
        bool shifts = false, placed = false;

        if (layer) {
            one = state == PC_BACKDROP_PLACED ? PC_STEPS_SMOOTH : was ? PC_STEPS_STILL : state == PC_BACKDROP_FIRST ? PC_STEPS_FRESH : PC_STEPS_JUMP;
            shifts = !was;
            placed = one == PC_STEPS_SMOOTH;
        } else if (group == 1 && pc_precise_lookup(words + 1 + i * stride, words[1 + i * stride], &v) && v.projection && v.projection <= g->points) {
            const Point *p = &g->point[v.projection - 1];
            float by[2];
            PcMotionClass why = pc_between_motion(&v, words[1 + i * stride], NULL, by);

            own = p->own;
            shifts = p->moved || own >= 1;
            if (why == PC_MOTION_KNOWN) {
                one = PC_STEPS_SMOOTH;
                own = -1;
                shifts = by[0] != 0 || by[1] != 0;
                placed = true;
            } else if (p->shown && own >= 0 && own < 1) {
                one = PC_STEPS_CAMERA;
                placed = true;
            } else if (was) {
                one = PC_STEPS_STILL;
            } else if (!known) {
                one = PC_STEPS_FRESH;
            } else {
                one = why == PC_MOTION_OBJECT_JUMP || (p->shown && own >= 1) ? p->unlimited ? PC_STEPS_NO_LIMIT : PC_STEPS_JUMP :
                      why == PC_MOTION_NEW_OBJECT ? PC_STEPS_PART :
                      who->why == PC_ELEMENT_KEYED ? PC_STEPS_REFUSED : PC_STEPS_NO_KEY;
                shifts = true;
            }
        } else {
            one = was ? PC_STEPS_STILL : known ? PC_STEPS_NO_RECORD : PC_STEPS_FRESH;
            shifts = one == PC_STEPS_NO_RECORD;
        }
        if (one != PC_STEPS_FRESH && shifts) {
            moved++;
            usable += placed;
        }
        if (one > worst) worst = one;
        if (own > most) most = own;
    }
    if (area) {
        g->of[g->stage].moved += moved;
        g->of[g->stage].usable += usable;
    }
    count(who, layer ? 4 : group, worst, n, area == 0, area, most);
}

static void on_command(int kind, const u32 *words, u32 count_words, void *user) {
    (void)user;
    if (kind != GPU_SOFT_TAP_GP0_CMD) return;
    g->heard++;
    unsigned group = words[0] >> 29;
    if (group < 1 || group > 3 || (const u8 *)words < g_arena || (const u8 *)words >= g_arena_end) return;
    primitive(words, count_words);
}

/* ---- the switch ----------------------------------------------------------------------------------------------------------------- */

bool pc_steps_begin(FILE *out) {
    static const PcInterpKeyListener keys = {on_step, on_queued, on_draw, between_steps};
    static const PcBetweenListener answers = {on_pass, on_point, NULL};

    g = calloc(1, sizeof(*g));
    if (!g) return false;
    g->out = out;
    g->build = &g->built[0];
    g->walk = &g->built[1];
    g->built[0].sorted = g->built[1].sorted = true;
    g->drawn[0].now = g->drawn[1].now = g->seen[0].now = g->seen[1].now = 1;
    g->callers = 1;             /* 0: no place */
    gpu_soft_stats(&g->from);
    gpu_soft_set_tap(on_command, NULL);
    pc_interp_key_listen(&keys);
    pc_between_listen(&answers);
    return true;
}

void pc_steps_parts(FILE *out) {
    static const PcBetweenListener answers = {on_pass, on_point, on_part};

    if (!g) return;
    g->parts = out;
    (void)fwrite(PC_STEPS_PARTS_MAGIC, 8, 1, out);
    pc_between_listen(&answers);
}

void pc_steps_pass(unsigned pass, unsigned vblanks) {
    if (!g) return;
    g->pass = pass;
    if (!pc_frame_rate_60() && pc_between_answers()) pc_between_pass(vblanks, true);    /* else frame_rate.c calls it, and draws */
}

/* the smallest step that `share` thousandths of the parts did not pass */
static unsigned within_share(const Kind *k, unsigned which, unsigned share) {
    uint64_t sum = 0;

    for (unsigned i = 0; i < STEP; ++i)
        if ((sum += k->step[which][i]) * 1000 >= k->parts * share) return i;
    return STEP;
}

static void write_kinds(FILE *f) {
    for (unsigned i = 0; i < g->kinds; ++i) {
        const Kind *k = &g->kind[i];
        fprintf(f, "kind stage=%u group=%02x kind=%02x limit=%s parts=%llu", k->stage, k->group, k->kind, k->unlimited ? "none" : "measured",
                (unsigned long long)k->parts);
        for (unsigned w = 0; w < 2; ++w)
            fprintf(f, " %s50=%u %s95=%u %s99=%u %smost=%u", w ? "part" : "root", within_share(k, w, 500), w ? "part" : "root", within_share(k, w, 950),
                    w ? "part" : "root", within_share(k, w, 990), w ? "part" : "root", within_share(k, w, 1000));
        fputc('\n', f);
    }
}

static void write_rows(FILE *f) {
    for (unsigned i = 0; i < ROWS; ++i) {
        const Row *r = &g->row[i];
        if (!r->primitives) continue;
        fprintf(f, "row stage=%u result=%s command=%u site=%u group=%02x kind=%02x handler=%08x why=%u caller=%u primitives=%llu outside=%llu "
                "corners=%llu area=%llu own=%.2f passes=%u first=%u last=%u\n", r->stage, results[r->result], r->group, r->note.site, r->note.group,
                r->note.kind, r->note.handler, r->note.why, r->note.caller, (unsigned long long)r->primitives, (unsigned long long)r->outside,
                (unsigned long long)r->corners, (unsigned long long)r->area, r->most, r->passes, r->first, r->last);
    }
}

void pc_steps_close(void) {
    GpuSoftStats now;

    if (!g) return;
    FILE *f = g->out;
    gpu_soft_set_tap(NULL, NULL);
    gpu_soft_stats(&now);
    uint64_t commands = (uint64_t)now.commands - g->from.commands;

    fprintf(f, "steps 1 mode=%s\n", gpu_select_mode() == GPU_SELECT_SOFT ? "answers" : "pictures");
    for (unsigned i = 0; i < STAGES; ++i) {
        const Stage *s = &g->of[i];
        if (!s->passes) continue;
        fprintf(f, "stage %u passes=%llu pairs=%llu areas=%llx moved=%llu usable=%llu reused=%llu cut", i,
                (unsigned long long)s->passes, (unsigned long long)s->pairs, (unsigned long long)s->areas,
                (unsigned long long)s->moved, (unsigned long long)s->usable, (unsigned long long)s->reused);
        for (unsigned k = 1; k < REASONS; ++k)
            if (s->verdict[k]) fprintf(f, " %s=%llu", pc_interp_reason((PcInterpReason)k), (unsigned long long)s->verdict[k]);
        fputc('\n', f);
    }
    write_rows(f);
    write_kinds(f);
    for (unsigned i = 0; i < g->handlers; ++i)
        fprintf(f, "handler stage=%u group=%02x kind=%02x handler=%08x passes=%llu\n", g->handler[i].stage, g->handler[i].group, g->handler[i].kind,
                g->handler[i].handler, (unsigned long long)g->handler[i].passes);
#if defined(__linux__) && defined(__GLIBC__)
    for (unsigned i = 1; i < g->callers; ++i) {
        fprintf(f, "caller %u", i);
        for (unsigned k = 0; k < DEPTH && g->caller[i][k]; ++k) fprintf(f, " %tx", (const char *)g->caller[i][k] - __executable_start);
        fputc('\n', f);
    }
#endif
    fprintf(f, "heard=%llu commands=%llu lost=%llu banks=%llu\n", (unsigned long long)g->heard, (unsigned long long)commands,
            (unsigned long long)g->lost, (unsigned long long)g->disorder);
    bool bad = g->lost != 0 || g->heard != commands || fprintf(f, "end\n") < 0 || ferror(f) != 0;
    if (g->parts) {
        const PcStepsPart last = {.pass = UINT32_MAX, .handler = g->part_records};
        bool short_parts = fwrite(&last, sizeof(last), 1, g->parts) != 1 || ferror(g->parts) != 0;
        if (fclose(g->parts) != 0 || short_parts) {
            fprintf(stderr, "pc_game: --steps-parts: the records are not whole\n");
            bad = true;
        }
    }
    if (fclose(f) != 0 || bad) {
        fprintf(stderr, "pc_game: --steps-log: the table is not whole (lost %llu, heard %llu of %llu commands)\n", (unsigned long long)g->lost,
                (unsigned long long)g->heard, (unsigned long long)commands);
        fflush(NULL);
        _exit(1);
    }
    free(g);
    g = NULL;
}
