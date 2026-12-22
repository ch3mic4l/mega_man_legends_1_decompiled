/* The lookup of the exact corners and its side table (lookup.h; docs/design-2.0/precise-lookup.md). Native, the game's one thread. */
#include "lookup.h"

#include "gpu_select.h"
#include "gpu_soft.h"
#include "runtime.h"

#include <stdlib.h>
#include <string.h>

#define FNV_BASIS 2166136261u
#define FNV_PRIME 16777619u

static struct {
    int on;
    u32 stage;              /* the index the counts go to: 0..PC_PRECISE_STAGES */
    /* the side table: a ring of `capacity` records; the record of id i is table[i & (capacity - 1)] */
    PcVertex *table;
    u32 capacity;
    u32 want;               /* the capacity the next enable asks for */
    u32 next;               /* the next id (never 0) */
    u32 start[3];           /* the first id of the frame in hand and of the two frames before it: ids in [start[2], next) are kept */
    unsigned clears;        /* pc_precise_clears when the frame in hand began */
    /* the trace */
    u32 trace_every;
    u32 passes;
    u32 hash;
    uint64_t events, words;
    PcPreciseStats st;
} g = {.want = PC_PRECISE_TABLE_VERTICES, .next = 1, .start = {1, 1, 1}, .stage = PC_PRECISE_STAGES};

/* a new frame of the table: the oldest of the three goes */
static void table_frame(void) {
    u32 held = g.next - g.start[0];

    if (held > g.st.largest_frame) {
        g.st.largest_frame = held;
    }
    g.start[2] = g.start[1];
    g.start[1] = g.start[0];
    g.start[0] = g.next;
    g.clears = pc_precise_clears;
    g.st.frames++;
}

/* a copy of `v` in the frame in hand; 0 when there is no room or no table (counted) */
static u32 table_add(const PcVertex *v) {
    u32 kept = g.next - g.start[2];
    u32 id;

    if (g.table == NULL) {
        g.st.no_table++;
        return 0;
    }
    if (kept >= g.capacity) {
        g.st.overflow++;
        return 0;
    }
    id = g.next++;
    if (g.next == 0) {      /* 0 means "none": the id after the last one is 1, and the slot of 0 stays empty */
        g.next = 1;
    }
    g.table[id & (g.capacity - 1u)] = *v;
    g.st.ids++;
    kept = g.next - g.start[2];
    if (kept > g.st.largest_kept) {
        g.st.largest_kept = kept;
    }
    return id;
}

const PcVertex *pc_precise_vertex(u32 id) {
    if (id == 0 || !g.on || g.table == NULL) {
        return NULL;
    }
    if (id - g.start[2] >= g.next - g.start[2]) {       /* not one of the three frames' (the difference wraps with the ids) */
        g.st.expired++;
        return NULL;
    }
    return &g.table[id & (g.capacity - 1u)];
}

void pc_precise_polygon(const u32 *source, const u32 *words, u32 count, PcPrecisePrim *out) {
    PcVertex found[4];
    u32 code = words[0] >> 24;
    u32 stride = 1u + ((code >> 2) & 1u) + ((code >> 4) & 1u);
    u32 corners = (code & 0x08u) ? 4u : 3u;
    u32 i, have = 0;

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
        /* P1 clears its record lazily, at the latest inside the first lookup above: the table's frame begins with it, before any
         * record of the new pass is copied */
        if (g.clears != pc_precise_clears) {
            table_frame();
        }
        for (i = 0; i < corners; i++) {
            if ((have & (1u << i)) != 0 && (out->id[i] = table_add(&found[i])) != 0) {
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
    pc_precise_polygon(source, words, count, &prim);
    memcpy(record, prim.id, sizeof(prim.id));
}

int pc_precise_lookup_enable(int on) {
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
    g.start[0] = g.start[1] = g.start[2] = g.next;      /* no id given so far is kept */
    if (!on) {
        return 0;
    }
    pc_precise_enable(1);
    g.clears = pc_precise_clears;
    if (g.want != 0 && (g.want & (g.want - 1u)) == 0) {
        g.table = malloc((size_t)g.want * sizeof(PcVertex));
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
