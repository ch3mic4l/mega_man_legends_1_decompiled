#include "keys.h"
#include "pc_hooks.h"
#include <string.h>

extern signed char Game_stage[], D_800C1B61[];
int pc_interp_keys_enabled;

/* Two players and 180 pool records. Index the model pointer separately
 * because placed handlers receive an interior address, sometimes from UI
 * code that does not own a world slot at all. */
typedef struct {
    const unsigned char *owner, *model;
    uint64_t generation;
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

static Slot slots[256];
static uint64_t serial;
static unsigned area;
static Pass passes[2];
static unsigned now;
static Entry *current;
static PcInterpKeyCounts counts;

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
    memset(slots, 0, sizeof slots);
    counts = (PcInterpKeyCounts){0};
    pc_keys_cut();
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
        *free_slot = live ? (Slot){record, (const unsigned char *)record + offset, ++serial} : (Slot){0};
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

static bool same_part(const PcInterpKey *a, const PcInterpKey *b) {
    return a->object == b->object && a->generation == b->generation &&
           a->site == b->site && a->kind == b->kind && a->part == b->part &&
           a->model == b->model && a->mesh == b->mesh;
}

static unsigned bucket(const PcInterpKey *key) {
    return (key->generation * 131 + key->part * 17 + key->site) % CAPACITY;
}

const PcInterpTransform *pc_interp_key_previous(const PcInterpKey *key, PcInterpPoint *origin) {
    if (!key) return NULL;
    const Pass *old = &passes[now ^ 1];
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

void pc_keys_draw(unsigned site, const void *record, unsigned part, unsigned mesh, unsigned geometry, const void *matrix) {
    check_area();
    current = NULL;
    counts.draws++;
    if (site == PC_KEY_UNFLAGGED) {
        /* The uncalled 0x560 sweep has no identified allocator. */
        counts.unsupported++;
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
        return;
    }
    Pass *pass = &passes[now];
    if (pass->count == CAPACITY) {
        counts.full++;
        return;
    }
    const unsigned char *p = record;
    PcInterpKey key = {slot->owner, slot->generation, site, slot->owner[2], part, 0, mesh, 0};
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

    unsigned i = bucket(&key);
    while (pass->index[i]) {
        if (same_part(&pass->entries[pass->index[i] - 1].key, &key)) key.draw++;
        i = (i + 1) % CAPACITY;
    }
    current = &pass->entries[pass->count++];
    pass->index[i] = pass->count;
    current->key = key;
    int16_t xyz[3];
    memcpy(xyz, origin, sizeof xyz);
    current->origin = (PcInterpPoint){xyz[0], xyz[1], xyz[2]};
    memcpy(current->transform.r, matrix, sizeof current->transform.r);
    memcpy(current->transform.tr, (const unsigned char *)matrix + 20, sizeof current->transform.tr);
    counts.keyed++;
    if (!pc_interp_key_previous(&key, NULL)) counts.no_previous++;
}

void pc_keys_end(void) { current = NULL; }
const PcInterpKey *pc_interp_key_current(void) { return current ? &current->key : NULL; }
const PcInterpPoint *pc_interp_key_origin(void) { return current ? &current->origin : NULL; }
PcInterpKeyCounts pc_interp_key_counts(void) { return counts; }
