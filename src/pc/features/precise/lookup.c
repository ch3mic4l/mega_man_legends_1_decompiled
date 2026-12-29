/* The lookup of the exact corners and its side table (lookup.h; docs/design-2.0/precise-lookup.md). Native, the game's one thread. */
#include "lookup.h"

#include "gpu_select.h"
#include "gpu_soft.h"
#include "vk/framelist.h"
#include "runtime.h"

#include <stdlib.h>
#include <string.h>

#define FNV_BASIS 2166136261u
#define FNV_PRIME 16777619u

/* one record of the side table, with the two things its life hangs on (lookup.h, THE SIDE TABLE) */
typedef struct {
    PcVertex v;
    u32 list;               /* the kept frame list whose entry holds its id (FrameListInfo.number); 0: no list does */
    u32 epoch;              /* the recorder's epoch it was copied in */
} Kept;

static struct {
    int on;
    u32 users;              /* who asked for it: a bit each (PcPreciseUser) */
    u32 stage;              /* the index the counts go to: 0..PC_PRECISE_STAGES */
    /* the side table: a ring of `capacity` records; the record of id i is table[i & (capacity - 1)] */
    Kept *table;
    u32 capacity;
    u32 want;               /* the capacity the next enable asks for */
    u32 next;               /* the next id (never 0) */
    u32 oldest;             /* the oldest id still stored: the ids in [oldest, next) have their record in the table (alive or not) */
    u32 epoch;              /* the recorder's clock: one epoch per clear of P1's record, every clear counted */
    u32 in_epoch;           /* records copied in the epoch in hand */
    unsigned clears;        /* pc_precise_clears as this file last saw it */
    /* the trace */
    u32 trace_every;
    u32 passes;
    u32 hash;
    uint64_t events, words;
    PcPreciseStats st;
} g = {.want = PC_PRECISE_TABLE_VERTICES, .next = 1, .oldest = 1, .stage = PC_PRECISE_STAGES};

/* THE DISPLAY'S CLOCK: is the frame list `number` one of the two that are kept now (the current one or the previous one)? Asked
 * of the lists themselves each time, so a flip, a drop and a new beginning are all seen without being told. With the frame-list
 * option off nothing is kept and framelist.c is not asked at all (its promise: off, none of its functions is called). */
static int list_kept(u32 number) {
    u32 which;

    if (number == 0 || !gpu_select_framelist_on()) {
        return 0;
    }
    for (which = 0; which < 2; which++) {
        const FrameListInfo *info = framelist_info(which);

        if (info->state != FRAMELIST_NONE && info->number == number) {
            return 1;
        }
    }
    return 0;
}

/* a record answers while it is one of the last PC_PRECISE_EPOCHS epochs' or a kept list owns it */
static int alive(const Kept *k) {
    return g.epoch - k->epoch < PC_PRECISE_EPOCHS || list_kept(k->list);
}

/* the room of the oldest records that no longer answer is free again (a ring: only from the oldest end) */
static void table_release(void) {
    while (g.oldest != g.next && !alive(&g.table[g.oldest & (g.capacity - 1u)])) {
        if (++g.oldest == 0) {
            g.oldest = 1;
        }
    }
}

/* THE RECORDER'S CLOCK: every clear of P1's record since this file last looked is one epoch, whether or not a polygon was looked
 * up between two of them */
static void table_sync(void) {
    unsigned moved = pc_precise_clears - g.clears;

    if (moved != 0) {
        if (g.in_epoch > g.st.largest_frame) {
            g.st.largest_frame = g.in_epoch;
        }
        g.in_epoch = 0;
        g.clears = pc_precise_clears;
        g.epoch += moved;
        g.st.frames += moved;
        if (g.table != NULL) {
            table_release();
        }
    }
}

/* a copy of `v` in the epoch in hand, owned by the frame list `list` (0: none); 0 when there is no room or no table (counted) */
static u32 table_add(const PcVertex *v, u32 list) {
    u32 kept = g.next - g.oldest;
    Kept *slot;
    u32 id;

    if (g.table == NULL) {
        g.st.no_table++;
        return 0;
    }
    if (kept >= g.capacity) {       /* full: is the oldest end's time over meanwhile (a flip since the last clear)? */
        table_release();
        kept = g.next - g.oldest;
    }
    if (kept >= g.capacity) {
        g.st.overflow++;
        return 0;
    }
    id = g.next++;
    if (g.next == 0) {      /* 0 means "none": the id after the last one is 1, and the slot of 0 stays empty */
        g.next = 1;
    }
    slot = &g.table[id & (g.capacity - 1u)];
    slot->v = *v;
    slot->list = list;
    slot->epoch = g.epoch;
    g.in_epoch++;
    g.st.ids++;
    kept = g.next - g.oldest;
    if (kept > g.st.largest_kept) {
        g.st.largest_kept = kept;
    }
    return id;
}

const PcVertex *pc_precise_vertex(u32 id) {
    const Kept *k;

    if (id == 0 || !g.on || g.table == NULL) {
        return NULL;
    }
    table_sync();
    if (id - g.oldest >= g.next - g.oldest) {       /* never given, or its room is free again (the difference wraps with the ids) */
        g.st.expired++;
        return NULL;
    }
    k = &g.table[id & (g.capacity - 1u)];
    if (!alive(k)) {        /* still stored behind an older record that answers, but its own time is over */
        g.st.expired++;
        return NULL;
    }
    return &k->v;
}

void pc_precise_polygon(const u32 *source, const u32 *words, u32 count, PcPrecisePrim *out) {
    PcVertex found[4];
    u32 code = words[0] >> 24;
    u32 stride = 1u + ((code >> 2) & 1u) + ((code >> 4) & 1u);
    u32 corners = (code & 0x08u) ? 4u : 3u;
    u32 i, have = 0, list = 0;

    memset(out, 0, sizeof(*out));
    out->corners = (u8)corners;
    out->cls = PC_PRECISE_NO_ADDRESS;
    if (!g.on || (code >> 5) != 1 || 1u + (corners - 1u) * stride >= count) {
        return;
    }
    g.st.calls++;
    if (source != NULL) {
        for (i = 0; i < corners; i++) {
            u32 at = 1u + i * stride;

            if (pc_precise_lookup(source + at, words[at], &found[i])) {
                have |= 1u << i;
            }
        }
        /* P1 clears its record lazily, at the latest inside the first lookup above: the table's epoch begins with it, before any
         * record of the new pass is copied */
        table_sync();
        if (have != 0 && gpu_select_framelist_on()) {
            /* the owner: the kept frame list whose newest entry is this polygon (the sink switch adds the entry, then tells its
             * watcher, and puts the ids into that entry). No entry (no list is kept, or the list had no room): no owner. */
            const FrameListEntry *e = framelist_last();

            if (e != NULL && e->kind == FRAMELIST_DRAW && e->source == source) {
                list = framelist_info(0)->number;
            }
        }
        for (i = 0; i < corners; i++) {
            if ((have & (1u << i)) != 0 && (out->id[i] = table_add(&found[i], list)) != 0) {
                out->exact |= (u8)(1u << i);
            }
        }
        out->cls = out->exact == (1u << corners) - 1u ? PC_PRECISE_ALL : out->exact != 0 ? PC_PRECISE_SOME : PC_PRECISE_NONE;
    }
    g.st.polygons[g.stage][code - 0x20u][out->cls]++;
    g.st.corners[g.stage] += corners;
    for (i = 0; i < corners; i++) {
        if ((out->exact & (1u << i)) != 0) {
            g.st.exact[g.stage]++;
        } else {
            g.st.whole[g.stage][(code >> 2) & 7u]++;
        }
    }
    if (out->cls == PC_PRECISE_SOME) {
        g.st.pattern[code - 0x20u][out->exact]++;
    }
}

/* the sink switch's watcher: the ids go where the switch keeps them (the frame list's entry) */
static void on_polygon(void *user, const u32 *source, const u32 *words, u32 count, u32 record[4]) {
    PcPrecisePrim prim;

    (void)user;
    uint64_t overflow = g.st.overflow;
    /* A line can be a projected effect. Look up every XY word, skipping
     * Gouraud colours and the polyline terminator. A rectangle has one XY. */
    u32 cmd = words[0] >> 24;
    if ((cmd >> 5) == 2 || (cmd >> 5) == 3) {
        PcVertex v;
        u32 end = (cmd >> 5) == 3 ? 2u : count - ((cmd >> 3) & 1u);
        for (u32 i = 1; i < end; i += 1u + ((cmd >> 4) & 1u)) {
            if (pc_precise_lookup(source + i, words[i], &v)) {
                record[0] = 1;
                break;
            }
        }
        if (pc_precise_incomplete) gpu_select_layers(0);
        return;
    }
    pc_precise_polygon(source, words, count, &prim);
    /* A full ring can hide every projected corner behind zero IDs. */
    if (pc_precise_incomplete || g.st.overflow != overflow) gpu_select_layers(0);
    memcpy(record, prim.id, sizeof(prim.id));
}

static int switch_lookup(int on) {
    int result = 0;

    if (g.on) {
        gpu_select_watch_polygons(NULL, NULL);
        pc_precise_enable(0);
        free(g.table);
        g.table = NULL;
        g.capacity = 0;
        g.on = 0;
    }
    g.st.capacity = 0;
    g.oldest = g.next;      /* no id given so far is kept */
    g.in_epoch = 0;
    if (!on) {
        return 0;
    }
    pc_precise_enable(1);
    g.clears = pc_precise_clears;
    if (g.want != 0 && (g.want & (g.want - 1u)) == 0) {
        g.table = malloc((size_t)g.want * sizeof(Kept));
    }
    if (g.table != NULL) {
        g.capacity = g.st.capacity = g.want;
    } else {
        result = -1;
    }
    g.on = 1;
    gpu_select_watch_polygons(on_polygon, NULL);
    return result;
}

int pc_precise_lookup_enable(int on) {
    g.users = on ? 1u << PC_PRECISE_DEVELOPER : 0u;
    return switch_lookup(on);
}

int pc_precise_lookup_use(PcPreciseUser user, int on) {
    g.users = on ? g.users | 1u << user : g.users & ~(1u << user);
    return (g.users != 0) == (g.on != 0) ? 0 : switch_lookup(g.users != 0);
}

int pc_precise_lookup_on(void) {
    return g.on;
}

void pc_precise_lookup_capacity(u32 capacity) {
    g.want = capacity;
}

const PcPreciseStats *pc_precise_lookup_stats(void) {
    return &g.st;
}

/* ---- the trace ------------------------------------------------------------------------------------------------------------- */

static u32 fnv_word(u32 h, u32 w) {
    h = (h ^ (w & 0xFFu)) * FNV_PRIME;
    h = (h ^ ((w >> 8) & 0xFFu)) * FNV_PRIME;
    h = (h ^ ((w >> 16) & 0xFFu)) * FNV_PRIME;
    return (h ^ (w >> 24)) * FNV_PRIME;
}

static void on_port(int kind, const u32 *words, u32 count, void *user) {
    u32 h = fnv_word(fnv_word(g.hash, (u32)kind), count);
    u32 i;

    (void)user;
    g.events++;
    if (words != NULL) {
        for (i = 0; i < count; i++) {
            h = fnv_word(h, words[i]);
        }
        g.words += count;
    }
    g.hash = h;
}

void pc_precise_trace(u32 ram_every) {
    if (ram_every == 0 && g.trace_every == 0) {
        return;         /* never on: the observer's slot is not this file's to clear */
    }
    g.trace_every = ram_every;
    g.passes = 0;
    g.hash = FNV_BASIS;
    g.events = g.words = 0;
    gpu_soft_set_observer(ram_every != 0 ? on_port : NULL, NULL);
}

static u32 ram_hash(void) {
    u32 h = FNV_BASIS;
    size_t i;

    for (i = 0; i < PS1_RAM_SIZE; i++) {
        h = (h ^ ps1ram[i]) * FNV_PRIME;
    }
    for (i = 0; i < PS1_SCRATCH_SIZE; i++) {
        h = (h ^ g_scratch[i]) * FNV_PRIME;
    }
    return h;
}

void pc_precise_pass(int stage) {
    if (!g.on && g.trace_every == 0) {
        return;
    }
    g.stage = stage >= 0 && stage < PC_PRECISE_STAGES ? (u32)stage : PC_PRECISE_STAGES;
    if (g.trace_every != 0) {
        g.passes++;
        fprintf(stderr, "precise: pass %u stage %d events %llu words %llu hash %08x", g.passes, stage, (unsigned long long)g.events,
                (unsigned long long)g.words, g.hash);
        if (g.passes % g.trace_every == 0) {
            fprintf(stderr, " ram %08x", ram_hash());
        }
        fputc('\n', stderr);
    }
}

/* ---- the report ------------------------------------------------------------------------------------------------------------ */

void pc_precise_lookup_report(FILE *out) {
    static const char *const names[PC_PRECISE_CLASSES] = {"all", "some", "none", "no address"};
    u32 stage, code, cls, k;

    for (stage = 0; stage <= PC_PRECISE_STAGES; stage++) {
        uint64_t by_class[PC_PRECISE_CLASSES] = {0, 0, 0, 0}, total = 0;
        char name[16];

        for (code = 0; code < 32; code++) {
            for (cls = 0; cls < PC_PRECISE_CLASSES; cls++) {
                by_class[cls] += g.st.polygons[stage][code][cls];
                total += g.st.polygons[stage][code][cls];
            }
        }
        if (total == 0) {
            continue;
        }
        if (stage < PC_PRECISE_STAGES) {
            snprintf(name, sizeof(name), "%u", stage);
        } else {
            snprintf(name, sizeof(name), "other");
        }
        fprintf(out, "precise: stage %s: polygons %llu", name, (unsigned long long)total);
        for (cls = 0; cls < PC_PRECISE_CLASSES; cls++) {
            fprintf(out, "%s%s=%llu", cls == 0 ? " (" : ", ", names[cls], (unsigned long long)by_class[cls]);
        }
        fprintf(out, "); corners exact=%llu of %llu (%llu permille); whole-pixel corners by group:", (unsigned long long)g.st.exact[stage],
                (unsigned long long)g.st.corners[stage], (unsigned long long)(g.st.exact[stage] * 1000u / g.st.corners[stage]));
        for (k = 0; k < 8; k++) {
            fprintf(out, " %02Xh=%llu", 0x20u + 4u * k, (unsigned long long)g.st.whole[stage][k]);
        }
        fputc('\n', out);
        for (code = 0; code < 32; code++) {
            const uint64_t *p = g.st.polygons[stage][code];

            if (p[0] + p[1] + p[2] + p[3] == 0) {
                continue;
            }
            fprintf(out, "precise: stage %s code %02Xh:", name, 0x20u + code);
            for (cls = 0; cls < PC_PRECISE_CLASSES; cls++) {
                fprintf(out, " %s=%llu", names[cls], (unsigned long long)p[cls]);
            }
            fputc('\n', out);
        }
    }
    for (code = 0; code < 32; code++) {
        for (k = 1; k < 15; k++) {
            if (g.st.pattern[code][k] != 0) {
                fprintf(out, "precise: some exact: code %02Xh, corners %u%u%u%u (corner 0 first): %llu\n", 0x20u + code, k & 1u, (k >> 1) & 1u,
                        (k >> 2) & 1u, (k >> 3) & 1u, (unsigned long long)g.st.pattern[code][k]);
            }
        }
    }
    if (g.st.calls == 0) {
        /* a run without a picture (no window, no dump) has no GPU at all: its ordering tables are counted and dropped */
        fprintf(out, "precise: no polygon reached a renderer%s\n", g.on ? "" : " (the lookup is off)");
    }
    fprintf(out, "precise: table: ids=%llu frames=%u largest frame=%u largest kept=%u of %u; overflow=%llu no table=%llu expired=%llu; lookups=%llu\n",
            (unsigned long long)g.st.ids, g.st.frames, g.st.largest_frame, g.st.largest_kept, g.st.capacity, (unsigned long long)g.st.overflow,
            (unsigned long long)g.st.no_table, (unsigned long long)g.st.expired, (unsigned long long)g.st.calls);
    if (g.trace_every != 0) {
        fprintf(out, "precise: trace: passes=%u events=%llu words=%llu hash=%08x ram=%08x\n", g.passes, (unsigned long long)g.events,
                (unsigned long long)g.words, g.hash, ram_hash());
    }
}
