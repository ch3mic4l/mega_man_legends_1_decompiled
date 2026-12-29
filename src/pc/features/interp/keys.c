#include "keys.h"
#include "pc_hooks.h"
#include <string.h>

extern signed char Game_stage[], D_800C1B61[], Effect_sprite_queue_count[], Shadow_queue_count[];
int pc_interp_keys_enabled, pc_interp_owners_enabled;
static bool owners_kept; /* since the start, whoever switches the keys */

/* Two players and 180 pool records. Index the model pointer separately
 * because placed handlers receive an interior address, sometimes from UI
 * code that does not own a world slot at all. */
typedef struct {
    const unsigned char *owner, *model;
    uint64_t generation;
    bool twice; /* N9: queued two shadows of this record in one pass */
} Slot;

enum { CAPACITY = 2048 };
typedef struct {
    PcInterpKey key;
    PcInterpTransform transform;
    PcInterpPoint origin;
} Entry;

typedef struct {
    Entry entries[CAPACITY];
    unsigned index[CAPACITY]; /* entry number plus one, zero for empty */
    unsigned count;
} Pass;

static const PcInterpKeyListener *listener;
void pc_interp_key_listen(const PcInterpKeyListener *l) { listener = l; }

static Slot slots[256];
static uint64_t serial;
static unsigned area;
static Pass passes[2];
static unsigned now;
static Entry *current;
static PcInterpKeyCounts counts;

/* N9. What a queue entry's owner was when the game queued it, kept beside
 * the game's two queues and outside its memory. An entry is believed at the
 * drawer only if it was written in this pass and still names what the game
 * drew: the packet's address, or the shadow record's bytes. */
enum { QUEUE = 256, SHADOWS = 64 };
typedef struct {
    const void *prim;
    unsigned char stamp[12];
    const unsigned char *owner;
    uint64_t generation;
    unsigned kind, where, part, epoch, why;
    /* Its record has queued two shadows in one pass: what the slot said when
     * this one was queued, kept here because the owner may be freed before
     * the drawer runs, and its shadow is still the one the game queued. */
    bool twice;
} Pending;
static Pending queue[QUEUE], shadows[SHADOWS];
static const unsigned char *stepping;
static unsigned epoch = 1;
static PcInterpElementCounts elements[PC_KEY_SITES];
/* Every place of the game that has declared a part (PC_HOOK(key_part)), by
 * file name and line; a place's number is its index plus one. The place and
 * part number given for the next queue element; place 0: none given. A full
 * table gives no number, so the element has no identity. */
enum { PLACES = 256 };
static struct {
    const char *file;
    unsigned line;
} places[PLACES];
static unsigned place_count;
static unsigned declared_place;
static int declared;
/* Places of the game that queued one identity twice in a pass. Such a place
 * queues several elements a pass and its part number does not say which is
 * which: its elements go without a key from then on, also in a pass where
 * one alone is left. A full list withholds every element with a place. */
static bool many[PLACES + 1];
static unsigned many_count;

/* One switch per kind (N9 site). A kind carries keys only once a run of the
 * real game has shown its pairs right (tests/interp_elements_game.py, PROVEN);
 * tests/test_interp_elements.py holds the two lists against each other. */
static const struct {
    bool keys;
    const char *why;
} kinds[PC_KEY_SITES] = {
    [PC_KEY_BILLBOARD] = {true, NULL},
    [PC_KEY_STAGE] = {true, NULL},
    [PC_KEY_SPRITE] = {true, NULL},
    [PC_KEY_LINE] = {false, "the real game's lines come from places that declare no part: no pair of a line has been seen"},
    [PC_KEY_SQUARE] = {false, "nothing in the game calls Effect_draw_queued_squares"},
    [PC_KEY_SHADOW] = {true, NULL},
};

bool pc_interp_element_kind(unsigned site, const char **why) {
    bool known = site >= PC_KEY_BILLBOARD && site < PC_KEY_SITES;
    if (why) *why = known ? kinds[site].why : "not an element kind";
    return known && kinds[site].keys;
}

static void clear(Pass *pass) {
    memset(pass->index, 0, sizeof pass->index);
    pass->count = 0;
}

void pc_keys_cut(void) {
    current = NULL;
    clear(&passes[0]);
    clear(&passes[1]);
}

void pc_interp_keys_enable(bool enable) {
    pc_interp_keys_enabled = enable;
    if (!owners_kept) {
        pc_interp_owners_enabled = enable;
        memset(slots, 0, sizeof slots);
    }
    for (unsigned i = 0; i < 256; ++i) slots[i].twice = false;
    counts = (PcInterpKeyCounts){0};
    memset(elements, 0, sizeof elements);
    memset(queue, 0, sizeof queue);
    memset(shadows, 0, sizeof shadows);
    memset(many, 0, sizeof many);
    many_count = 0;
    place_count = 0;
    declared_place = 0;
    stepping = NULL;
    epoch = 1;
    pc_keys_cut();
}

void pc_interp_owners_keep(void) {
    owners_kept = true;
    pc_interp_owners_enabled = 1;
}

static void check_area(void) {
    unsigned place = (unsigned char)Game_stage[0] * 256u + (unsigned char)D_800C1B61[0];
    if (area != place) {
        pc_keys_cut();
        area = place;
    }
}

void pc_keys_frame(int loading) {
    current = NULL;
    stepping = NULL;
    declared_place = 0;
    epoch++; /* no allocation record outlives its pass */
    now ^= 1;
    clear(&passes[now]);
    check_area();
    if (loading) pc_keys_cut();
}

void pc_keys_slot(const void *record, unsigned offset, int live) {
    Slot *free_slot = NULL;
    for (unsigned i = 0; i < 256; ++i) {
        Slot *s = &slots[i];
        if (s->owner == record) {
            free_slot = s;
            break;
        }
        if (!free_slot && !s->owner) free_slot = s;
    }
    if (free_slot) {
        *free_slot = live ? (Slot){record, (const unsigned char *)record + offset, ++serial, false} : (Slot){0};
    }
}

void pc_keys_reset(int players, const void *player) {
    const unsigned char *second = (const unsigned char *)player + 0x5F4;
    pc_keys_cut();
    for (unsigned i = 0; i < 256; ++i)
        if (players || (slots[i].owner != player && slots[i].owner != second))
            slots[i] = (Slot){0};
    /* The full reset immediately precedes Player_stage_reset. The second
     * player is assigned separately by Stage_spawn_entry_list. */
    if (players) pc_keys_slot(player, 0, 1);
}

static void say(unsigned site, unsigned index, const Slot *slot, unsigned why, const void *rec) {
    if (listener) listener->draw(site, index, slot ? slot->owner : NULL, slot ? slot->generation : 0, why, rec);
}

static bool same_part(const PcInterpKey *a, const PcInterpKey *b) {
    return a->object == b->object && a->generation == b->generation &&
           a->site == b->site && a->kind == b->kind && a->part == b->part &&
           a->model == b->model && a->mesh == b->mesh && a->where == b->where;
}

static unsigned bucket(const PcInterpKey *key) {
    return (key->generation * 131 + key->part * 17 + key->site) % CAPACITY;
}

static const PcInterpTransform *find_key(const Pass *old, const PcInterpKey *key, PcInterpPoint *origin) {
    if (!key) return NULL;
    unsigned i = bucket(key);
    for (unsigned n = 0; n < old->count && old->index[i]; ++n) {
        const Entry *e = &old->entries[old->index[i] - 1];
        if (same_part(&e->key, key) && e->key.draw == key->draw) {
            if (origin) *origin = e->origin;
            return &e->transform;
        }
        i = (i + 1) % CAPACITY;
    }
    return NULL;
}

const PcInterpTransform *pc_interp_key_previous(const PcInterpKey *key, PcInterpPoint *origin) {
    return find_key(&passes[now ^ 1], key, origin);
}

bool pc_interp_key_kept(const PcInterpKey *key) {
    return find_key(&passes[now], key, NULL) != NULL;
}

/* Add the key to this pass with the origin's three halfwords and a zero
 * transform. NULL when full (*twice stays false). An N8 part drawn again in
 * the pass is numbered (key.draw, N8's rule). An N9 element is never told
 * apart by a count: when its identity is in the pass already it gets no key
 * (NULL, *twice set), and the earlier entry can no longer be joined by the
 * next pass. */
enum { DRAWN_TWICE = ~0u };
static Entry *insert(PcInterpKey *key, const void *origin, bool *twice) {
    Pass *pass = &passes[now];
    if (twice) *twice = false;
    if (pass->count == CAPACITY) return NULL;
    unsigned i = bucket(key);
    while (pass->index[i]) {
        Entry *e = &pass->entries[pass->index[i] - 1];
        if (same_part(&e->key, key)) {
            if (key->site >= PC_KEY_BILLBOARD) {
                e->key.draw = DRAWN_TWICE;
                if (twice) *twice = true;
                return NULL;
            }
            key->draw++;
        }
        i = (i + 1) % CAPACITY;
    }
    current = &pass->entries[pass->count++];
    pass->index[i] = pass->count;
    current->key = *key;
    int16_t xyz[3];
    memcpy(xyz, origin, sizeof xyz);
    current->origin = (PcInterpPoint){xyz[0], xyz[1], xyz[2]};
    current->transform = (PcInterpTransform){0};
    return current;
}

void pc_keys_draw(unsigned site, const void *record, unsigned part, unsigned mesh, unsigned geometry, const void *matrix) {
    check_area();
    current = NULL;
    counts.draws++;
    if (site == PC_KEY_UNFLAGGED) {
        /* The uncalled 0x560 sweep has no identified allocator. */
        counts.unsupported++;
        say(site, 0, NULL, PC_ELEMENT_REASONS, record);
        return;
    }
    const Slot *slot = NULL;
    for (unsigned i = 0; i < 256; ++i)
        if (slots[i].model == record) {
            slot = &slots[i];
            break;
        }
    if (!slot) {
        counts.unknown_owner++;
        say(site, 0, NULL, PC_ELEMENT_UNKNOWN_OWNER, record);
        return;
    }
    const unsigned char *p = record;
    PcInterpKey key = {slot->owner, slot->generation, site, slot->owner[2], part, 0, mesh, 0, 0};
    const unsigned char *origin;
    if (site == PC_KEY_PLAYER) {
        key.model = geometry;
        origin = p + 0x3A8 + mesh * 8;
    } else if (site == PC_KEY_PLACED) {
        memcpy(&key.model, p, 4);
        origin = p + 0x24;
    } else {
        memcpy(&key.model, p + 0x88, 4);
        origin = p + 0x180 + part * 8;
    }
    if (!insert(&key, origin, NULL)) {
        counts.full++;
        say(site, 0, slot, PC_ELEMENT_FULL, record);
        return;
    }
    memcpy(current->transform.r, matrix, sizeof current->transform.r);
    memcpy(current->transform.tr, (const unsigned char *)matrix + 20, sizeof current->transform.tr);
    counts.keyed++;
    say(site, 0, slot, PC_ELEMENT_KEYED, record);
    if (!pc_interp_key_previous(&key, NULL)) counts.no_previous++;
}

void pc_keys_end(void) {
    current = NULL;
    if (listener) listener->end();
}
const PcInterpKey *pc_interp_key_current(void) { return current ? &current->key : NULL; }
const PcInterpPoint *pc_interp_key_origin(void) { return current ? &current->origin : NULL; }
PcInterpKeyCounts pc_interp_key_counts(void) { return counts; }

/* N9: effects, squares, lines, shadows and the pool drawers' models. */

static Slot *owned(const unsigned char *owner) {
    for (unsigned i = 0; i < 256; ++i)
        if (slots[i].owner == owner) return &slots[i];
    return NULL;
}

void pc_keys_step(const void *actor) {
    stepping = actor;
    declared_place = 0;
    if (listener) {
        const Slot *slot = actor ? owned(actor) : NULL;
        listener->step(actor, slot ? slot->generation : 0);
    }
}

static void declare_part(const char *file, unsigned line, int part) {
    declared = part;
    for (unsigned i = 0; i < place_count; ++i)
        if (places[i].line == line && (places[i].file == file || !strcmp(places[i].file, file))) {
            declared_place = i + 1;
            return;
        }
    declared_place = 0;
    if (place_count == PLACES) return;
    places[place_count].file = file;
    places[place_count].line = line;
    declared_place = ++place_count;
}

/* A declaration is for the very next call of a queue writer. A writer whose
 * queue is full returns without a record, and the declaration would wait
 * for a later call of another place: so none is taken while a queue is full. */
void pc_keys_part(const char *file, unsigned line, int part) {
    uint32_t sprites, shades;
    memcpy(&sprites, Effect_sprite_queue_count, sizeof sprites);
    memcpy(&shades, Shadow_queue_count, sizeof shades);
    declared_place = 0;
    if (sprites >= QUEUE || shades >= SHADOWS) return;
    declare_part(file, line, part);
}

const char *pc_interp_element_place(unsigned where, unsigned *line) {
    if (!where || where > place_count) return NULL;
    if (line) *line = places[where - 1].line;
    return places[where - 1].file;
}

unsigned pc_interp_element_many(void) { return many_count; }

/* Record queue entry `index` for `owner`. The identity is owner, generation,
 * place and part: it holds no count and no queue place. The place is where
 * the game's code declared the part, or 0 for the shadow of a record,
 * which the record itself tells apart; `needs_place`: without a declared
 * place the entry has no identity. When the pass already holds the identity,
 * the place (the record, without one) is remembered as queuing several: the
 * drawers, which run after every step of the pass, then give none of them a
 * key. */
static Pending *pend(Pending *list, unsigned limit, unsigned index, const unsigned char *owner, bool needs_place) {
    unsigned place = needs_place ? declared_place : 0;
    int part = needs_place ? declared : 0;
    declared_place = 0;
    if (index >= limit) return NULL;
    Pending *p = &list[index];
    *p = (Pending){.epoch = epoch};
    Slot *slot = owner ? owned(owner) : NULL;
    if (listener) listener->queued(list == shadows, index, owner, slot ? slot->generation : 0);
    if (!slot) {
        p->why = owner ? PC_ELEMENT_UNKNOWN_OWNER : PC_ELEMENT_NO_STEP_OWNER;
        return p;
    }
    p->owner = owner;
    p->where = place;
    p->generation = slot->generation;
    p->kind = owner[2];
    if (needs_place && !place) {
        p->why = PC_ELEMENT_NO_IDENTITY;
        return p;
    }
    p->part = part;
    p->twice = slot->twice;
    for (unsigned i = 0; i < limit; ++i) {
        Pending *o = &list[i];
        if (o == p || o->epoch != epoch || o->why || o->owner != owner || o->generation != p->generation ||
            o->where != place || o->part != p->part)
            continue;
        if (!place) {
            slot->twice = p->twice = o->twice = true;
        } else if (!many[place]) {
            many[place] = true;
            many_count++;
        }
    }
    return p;
}

/* Effect_take_sprite_primitive and Effect_take_line_primitive: queue entry
 * `index` is the packet `prim`, taken for the actor being stepped. */
void pc_keys_prim(unsigned index, const void *prim) {
    Pending *p = pend(queue, QUEUE, index, stepping, true);
    if (p) p->prim = prim;
}

/* The inline append has already succeeded. Neither queue's current count
 * gates it. Use the trigger itself even inside another actor's step. */
void pc_keys_overlay(const char *file, unsigned line, const void *owner, unsigned index, const void *prim, int part) {
    declare_part(file, line, part);
    Pending *p = pend(queue, QUEUE, index, owner, true);
    if (p) p->prim = prim;
}

/* The three shadow queue writers: record `index` as just written, the shadow
 * of the record `actor`, or one at a position the caller gave, for the actor
 * being stepped. */
void pc_keys_shadow(unsigned index, const void *rec, const void *actor) {
    Pending *p = pend(shadows, SHADOWS, index, actor ? actor : stepping, !actor);
    if (p) memcpy(p->stamp, rec, sizeof p->stamp);
}

static int16_t half(const unsigned char *p, unsigned offset) {
    int16_t v;
    memcpy(&v, p + offset, sizeof v);
    return v;
}

static void tally(unsigned site, const PcInterpKey *key) {
    if (pc_interp_key_previous(key, NULL)) elements[site].joined++;
    else elements[site].fresh++;
}

/* The drawers of the two queues, before they read entry `index`. */
void pc_keys_element(unsigned site, unsigned index, const void *rec) {
    const unsigned char *p = rec;
    check_area();
    current = NULL;
    bool shadow = site == PC_KEY_SHADOW;
    if (site == PC_KEY_SPRITE && (p[7] >> 5) != 1) site = PC_KEY_LINE;
    PcInterpElementCounts *c = &elements[site];
    c->drawn++;
    const Pending *q = index < (shadow ? SHADOWS : QUEUE) ? &(shadow ? shadows : queue)[index] : NULL;
    unsigned why = PC_ELEMENT_NO_RECORD;
    if (q && q->epoch == epoch && (shadow ? !memcmp(q->stamp, p, sizeof q->stamp) : q->prim == rec))
        why = q->why;
    if (!why && (q->where ? many[q->where] : q->twice)) why = PC_ELEMENT_AMBIGUOUS;
    if (!why && !kinds[site].keys) why = PC_ELEMENT_KIND_WITHHELD;
    const Slot from = q ? (Slot){.owner = q->owner, .generation = q->generation} : (Slot){0};
    if (why) {
        c->without[why]++;
        say(site, index, &from, why, rec);
        return;
    }
    PcInterpKey key = {q->owner, q->generation, site, q->kind, q->part, 0, 0, 0, q->where};
    int16_t origin[3] = {half(p, shadow ? 0 : 8), half(p, shadow ? 2 : 10), half(p, shadow ? 4 : 16)};
    bool twice;
    if (!insert(&key, origin, &twice)) {
        c->without[twice ? PC_ELEMENT_AMBIGUOUS : PC_ELEMENT_FULL]++;
        say(site, index, &from, twice ? PC_ELEMENT_AMBIGUOUS : PC_ELEMENT_FULL, rec);
        return;
    }
    say(site, index, &from, PC_ELEMENT_KEYED, rec);
    int32_t *tr = current->transform.tr;
    if (shadow) {
        tr[0] = (uint16_t)half(p, 8);
        tr[1] = half(p, 6);
        tr[2] = half(p, 10);
    } else if (site == PC_KEY_LINE) {
        tr[0] = half(p, 0);
        tr[1] = half(p, 2);
        tr[2] = half(p, 18);
    } else {
        memcpy(tr, p + 24, 4);
    }
    tally(site, &key);
}

/* A handler of Model_slot_draw_handlers at its last load before the packets:
 * the billboard's view centre (three words) or the stage model's composed
 * matrix. The owner is the slot whose model block the handler was given. */
void pc_keys_model(unsigned site, const void *rec, unsigned part, unsigned mesh, unsigned model, const void *data, const void *origin) {
    check_area();
    current = NULL;
    PcInterpElementCounts *c = &elements[site];
    c->drawn++;
    const Slot *slot = NULL;
    for (unsigned i = 0; i < 256; ++i)
        if (slots[i].model == rec) {
            slot = &slots[i];
            break;
        }
    if (!slot) {
        c->without[PC_ELEMENT_UNKNOWN_OWNER]++;
        say(site, 0, NULL, PC_ELEMENT_UNKNOWN_OWNER, rec);
        return;
    }
    if (!kinds[site].keys) {
        c->without[PC_ELEMENT_KIND_WITHHELD]++;
        say(site, 0, slot, PC_ELEMENT_KIND_WITHHELD, rec);
        return;
    }
    PcInterpKey key = {slot->owner, slot->generation, site, slot->owner[2], part, model, mesh, 0, 0};
    bool twice;
    if (!insert(&key, origin, &twice)) {
        c->without[twice ? PC_ELEMENT_AMBIGUOUS : PC_ELEMENT_FULL]++;
        say(site, 0, slot, twice ? PC_ELEMENT_AMBIGUOUS : PC_ELEMENT_FULL, rec);
        return;
    }
    say(site, 0, slot, PC_ELEMENT_KEYED, rec);
    if (site == PC_KEY_BILLBOARD) {
        memcpy(current->transform.tr, data, sizeof current->transform.tr);
    } else {
        memcpy(current->transform.r, data, sizeof current->transform.r);
        memcpy(current->transform.tr, (const unsigned char *)data + 20, sizeof current->transform.tr);
    }
    tally(site, &key);
}

PcInterpElementCounts pc_interp_element_counts(unsigned site) {
    return site < PC_KEY_SITES ? elements[site] : (PcInterpElementCounts){0};
}

const char *pc_interp_element_reason(unsigned reason) {
    static const char *const names[PC_ELEMENT_REASONS] = {
        "keyed", "no_step_owner", "no_record", "unknown_owner", "full", "no_identity", "ambiguous", "kind_withheld"};
    return reason < PC_ELEMENT_REASONS ? names[reason] : "?";
}
