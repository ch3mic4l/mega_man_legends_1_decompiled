/* The C walks over an archive's chunks in ps1ram: tools/pc/datawalk.py's IDX, EBD, HED, HD2, STG, MDT and PBD walks
 * (docs/pc-data-model.md, "Data model", "The C walk"). Each decoder below follows its Python counterpart rule by rule, with
 * the same findings text; what the Python keeps only for the census (confirmed/candidate field sets) is not here.
 * Words are read through the record types of include/stagedata.h and PS1_P: a pointer that was a u32 on the disc
 * stays a u32 until it is followed. */
#include "datawalk.h"

#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "stagedata.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PACKED_BITS 24                                /* the address bits of an STG packed pointer (tag in the top byte) */
#define PACKED_MASK ((1u << PACKED_BITS) - 1)
#define EBD_ONE_SLOT_KINDS_N 4
static const u32 ebd_one_slot_kinds[EBD_ONE_SLOT_KINDS_N] = {16, 96, 128, 224};   /* docs/formats/ebd.md */

static const char *const node_names[PC_NODE_TYPES] = {
    "ebd-leaf", "ebd-mixed", "ebd-ptrtab", "ebd-rec", "hd2-rec", "hed-rec", "idx-rec", "mdt-hdr",
    "mdt-run", "pbd-hdr", "pbd-leaf", "pbd-mixed", "pbd-ptrtab", "stg-node", "stg-recarr", "stg-sublist",
};

static const char *const walk_names[PC_WALKS] = {"idx", "ebd", "hed", "hd2", "stg", "mdt", "pbd"};

const char *pc_node_type_name(PcNodeType t) {
    return node_names[t];
}

const char *pc_walk_name(PcWalkKind w) {
    return walk_names[w];
}

int pc_walk_parse(const char *name, PcWalkKind *out) {
    int i;

    for (i = 0; i < PC_WALKS; i++) {
        if (strcmp(name, walk_names[i]) == 0) {
            *out = (PcWalkKind)i;
            return 0;
        }
    }
    return -1;
}

PcDataKind pc_walk_data_kind(PcWalkKind w) {
    switch (w) {
    case PC_WALK_IDX:
        return PC_KIND_IDX;
    case PC_WALK_EBD:
        return PC_KIND_EBD;
    case PC_WALK_HED:
        return PC_KIND_HED;
    case PC_WALK_HD2:
        return PC_KIND_HD2;
    case PC_WALK_STG:
        return PC_KIND_STG;
    case PC_WALK_MDT:
        return PC_KIND_MDT;
    default:
        return PC_KIND_PBD;
    }
}

/* ---------------------------------------------------------------------------------------------- small containers */
static void *xrealloc(void *p, size_t n) {
    void *q = realloc(p, n ? n : 1);

    if (q == NULL) {
        ps1_fatal("out of memory (%zu bytes)", n);
    }
    return q;
}

typedef struct {
    u32 *v;
    size_t n;
    size_t cap;
} U32Vec;

static void vec_push(U32Vec *v, u32 x) {
    if (v->n == v->cap) {
        v->cap = v->cap ? v->cap * 2 : 64;
        v->v = xrealloc(v->v, v->cap * sizeof(u32));
    }
    v->v[v->n++] = x;
}

static int cmp_u32(const void *a, const void *b) {
    u32 x = *(const u32 *)a, y = *(const u32 *)b;

    return x < y ? -1 : x > y;
}

/* sorted and distinct: the Python sets */
static void vec_finish(U32Vec *v) {
    size_t i, k = 0;

    if (v->n == 0) {
        return;
    }
    qsort(v->v, v->n, sizeof(u32), cmp_u32);
    for (i = 0; i < v->n; i++) {
        if (k == 0 || v->v[k - 1] != v->v[i]) {
            v->v[k++] = v->v[i];
        }
    }
    v->n = k;
}

static int vec_has(const U32Vec *v, u32 x) {
    return v->n != 0 && bsearch(&x, v->v, v->n, sizeof(u32), cmp_u32) != NULL;
}

int pc_findings_add(PcFindings *f, const char *text) {
    size_t i;

    for (i = 0; i < f->n; i++) {
        if (strcmp(f->text[i], text) == 0) {
            return 0;
        }
    }
    if (f->n == f->cap) {
        f->cap = f->cap ? f->cap * 2 : 8;
        f->text = xrealloc(f->text, f->cap * sizeof(char *));
    }
    f->text[f->n] = xrealloc(NULL, strlen(text) + 1);
    strcpy(f->text[f->n], text);
    f->n++;
    return 1;
}

void pc_findings_free(PcFindings *f) {
    size_t i;

    for (i = 0; i < f->n; i++) {
        free(f->text[i]);
    }
    free(f->text);
    memset(f, 0, sizeof(*f));
}

/* ---------------------------------------------------------------------------------------------- checksum */
u32 pc_fnv1a32(const void *data, size_t len, u32 h) {
    const u8 *p = data;
    size_t i;

    for (i = 0; i < len; i++) {
        h = (h ^ p[i]) * 0x01000193u;
    }
    return h;
}

void pc_walk_totals_init(PcWalkTotals *t) {
    t->walks = 0;
    t->nodes = 0;
    t->all_fnv1a32 = PC_FNV_BASIS;
}

void pc_walk_totals_add(PcWalkTotals *t, const PcWalkResult *r) {
    u8 le[4];

    le[0] = (u8)r->checksum;
    le[1] = (u8)(r->checksum >> 8);
    le[2] = (u8)(r->checksum >> 16);
    le[3] = (u8)(r->checksum >> 24);
    t->walks++;
    t->nodes += r->nodes;
    t->all_fnv1a32 = pc_fnv1a32(le, 4, t->all_fnv1a32);
}

u32 pc_walk_checksum(const u32 *addresses, size_t n) {
    U32Vec offs = {0};
    u32 h = PC_FNV_BASIS;
    size_t i;

    for (i = 0; i < n; i++) {
        vec_push(&offs, addresses[i] & PS1_RAM_MASK);
    }
    vec_finish(&offs);
    for (i = 0; i < offs.n; i++) {
        u8 le[4];

        le[0] = (u8)offs.v[i];
        le[1] = (u8)(offs.v[i] >> 8);
        le[2] = (u8)(offs.v[i] >> 16);
        le[3] = (u8)(offs.v[i] >> 24);
        h = pc_fnv1a32(le, 4, h);
    }
    free(offs.v);
    return h;
}

/* ---------------------------------------------------------------------------------------------- decoded state */
typedef struct {
    U32Vec nodes[PC_NODE_TYPES];
    char **raw;                     /* the findings in the decoder's order, repeats kept (an IDX record extends the STG chunk's
                                       again); the caller's list drops the repeats */
    size_t n_raw;
    size_t cap_raw;
} Decoded;

static void dec_free(Decoded *d) {
    int i;
    size_t k;

    for (i = 0; i < PC_NODE_TYPES; i++) {
        free(d->nodes[i].v);
    }
    for (k = 0; k < d->n_raw; k++) {
        free(d->raw[k]);
    }
    free(d->raw);
    free(d);
}

static void dec_add_raw(Decoded *d, const char *text) {
    if (d->n_raw == d->cap_raw) {
        d->cap_raw = d->cap_raw ? d->cap_raw * 2 : 8;
        d->raw = xrealloc(d->raw, d->cap_raw * sizeof(char *));
    }
    d->raw[d->n_raw] = xrealloc(NULL, strlen(text) + 1);
    strcpy(d->raw[d->n_raw], text);
    d->n_raw++;
}

typedef struct {
    u32 base;
    Decoded *d;
} StgCacheEntry;

struct PcWalker {
    const PcDataArchive *a;
    StgCacheEntry *stg;
    size_t n_stg;
};

static void find(Decoded *d, const PcDataArchive *a, const PcDataChunk *c, const char *fmt, ...)
    __attribute__((format(printf, 4, 5)));

/* "<archive> <KIND>@<load address>: <text>", the finding line of datawalk.py's `Decoded.find` */
static void find(Decoded *d, const PcDataArchive *a, const PcDataChunk *c, const char *fmt, ...) {
    char text[300], line[400];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);
    snprintf(line, sizeof(line), "%s %s@%08X: %s", a->name, c->kind_name, (unsigned)c->base, text);
    dec_add_raw(d, line);
}

static void extend(Decoded *d, const Decoded *info) {
    size_t i;

    for (i = 0; i < info->n_raw; i++) {
        dec_add_raw(d, info->raw[i]);
    }
}

static Decoded *dec_new(void) {
    Decoded *d = xrealloc(NULL, sizeof(*d));

    memset(d, 0, sizeof(*d));
    return d;
}

static void dec_finish(Decoded *d) {
    int i;

    for (i = 0; i < PC_NODE_TYPES; i++) {
        vec_finish(&d->nodes[i]);
    }
}

static int contains(const PcDataChunk *c, u32 x) {
    return c->base <= x && x < c->base + c->size;
}

static int aligned_in(const PcDataChunk *c, u32 x) {
    return contains(c, x) && x % 4 == 0;
}

static u32 rd32(u32 addr) {
    return *PS1_P(const u32, addr);
}

/* ---------------------------------------------------------------------------------------------- the closure walk (EBD, PBD) */
static int find_t(const U32Vec *t, u32 x) {
    u32 *hit = t->n ? bsearch(&x, t->v, t->n, sizeof(u32), cmp_u32) : NULL;

    return hit ? (int)(hit - t->v) : -1;
}

/* docs/pc-data-model.md "Data model"; datawalk.py's interval_closure: T = the distinct 4-aligned words of the chunk in
 * [lo, end); a node is the interval from one element of T to the next (the last to the chunk's end); from the roots,
 * visit a node and push every word of it that is in T. Shape: leaf (no in-T word), ptrtab (only in-T words and zeros),
 * mixed. The node addresses go to `d` under the three node types. A reachability walk, not a decode. */
static s32 g_skew_reached = -1;    /* test hook (pc_walk_test_skew_reached): every reached node from the Nth on is read 4 bytes off */
static u32 g_reached_count;

void pc_walk_test_skew_reached(s32 n) {
    g_skew_reached = n;
}

static void interval_closure(const u32 *words, u32 base, u32 size, const U32Vec *roots, u32 lo, Decoded *d,
                             PcNodeType leaf, PcNodeType ptrtab, PcNodeType mixed) {
    u32 end = base + size, nwords = size / 4, i;
    U32Vec t = {0}, stack = {0};
    u8 *visited;

    g_reached_count = 0;
    for (i = 0; i < nwords; i++) {
        u32 x = words[i];

        if (x >= lo && x < end && x % 4 == 0) {
            vec_push(&t, x);
        }
    }
    vec_finish(&t);
    visited = xrealloc(NULL, t.n);
    memset(visited, 0, t.n);
    for (i = 0; i < roots->n; i++) {
        int k = find_t(&t, roots->v[i]);

        if (k >= 0) {
            vec_push(&stack, (u32)k);
        }
    }
    while (stack.n != 0) {
        u32 k = stack.v[--stack.n], a, first, last, j, found = 0, nz = 0;
        PcNodeType type;

        if (visited[k]) {
            continue;
        }
        visited[k] = 1;
        a = t.v[k];
        first = (a - base) / 4;
        last = ((k + 1 < t.n ? t.v[k + 1] : end) - base) / 4;
        {
            /* the reached node's words are read through PS1_P of their PS1 address (C1), address math in u32 */
            u32 node_addr = a, nbytes = (last - first) * 4, skew = g_skew_reached >= 0 && (s32)g_reached_count >= g_skew_reached ? 4u : 0u;
            const u32 *nw = PS1_P(const u32, node_addr + skew);

            g_reached_count++;
            for (j = 0; j < nbytes / 4; j++) {
                u32 x = nw[j];
                int m = find_t(&t, x);

                if (m >= 0) {
                    found++;
                    vec_push(&stack, (u32)m);
                } else if (x == 0) {
                    nz++;
                }
            }
        }
        type = found == 0 ? leaf : (found + nz == last - first ? ptrtab : mixed);
        vec_push(&d->nodes[type], a);
    }
    free(visited);
    free(t.v);
    free(stack.v);
}

/* ---------------------------------------------------------------------------------------------- STG */
/* node's six sublist pointers, non-null, sorted and distinct (datawalk.py's stg_node_sublists) */
static size_t stg_node_sublists(u32 node, u32 out[6]) {
    const StgNode *n = PS1_P(const StgNode, node);
    size_t i, k = 0, j;

    for (i = 0; i < 6; i++) {
        u32 x = n->sub[i];

        if (x == 0) {
            continue;
        }
        for (j = 0; j < k && out[j] != x; j++) {
        }
        if (j == k) {
            out[k++] = x;
        }
    }
    qsort(out, k, sizeof(u32), cmp_u32);
    return k;
}

/* decode_stg: N nodes of 0x30 bytes at the load address, then the sublists (which must tile the span after the nodes),
 * the pair-target region and the record arrays. Node types stg-node, stg-sublist (the tiled ones), stg-recarr. */
static Decoded *decode_stg(const PcWalker *w, const PcDataChunk *chunk) {
    const PcDataArchive *a = w->a;
    Decoded *d = dec_new();
    u32 base = chunk->base, s0, n_nodes, i, j, k, end, first_ab, nfirsts = 0;
    U32Vec p_addr = {0}, p_tgt = {0};       /* sub[] words proposed: word address, target */
    U32Vec ab_addr = {0}, ab_tgt = {0};     /* pA/pB words that pass their range test */
    U32Vec order = {0}, tiled = {0};
    U32Vec pk_addr = {0}, pk_word = {0}, pk_tgt = {0};   /* parsed packed pointer words */
    u32 ab_bad = 0, firsts_min = 0;
    int tiling_ok, ab_ok, chain = 1;
    const StgNode *root;

    if (chunk->size < STG_NODE_SIZE) {
        find(d, a, chunk, "smaller than one node");
        goto done;
    }
    root = PS1_P(const StgNode, base);
    for (i = 0; i < 6; i++) {
        if (root->sub[i]) {
            if (nfirsts++ == 0 || root->sub[i] < firsts_min) {
                firsts_min = root->sub[i];
            }
        }
    }
    if (nfirsts == 0) {
        find(d, a, chunk, "node 0 has no sublist pointer");
        goto done;
    }
    s0 = firsts_min;
    if (!aligned_in(chunk, s0) || (s0 - base) % STG_NODE_SIZE) {
        find(d, a, chunk, "first sublist 0x%08X is not on the node grid", (unsigned)s0);
        goto done;
    }
    n_nodes = (s0 - base) / STG_NODE_SIZE;
    for (i = 0; i < n_nodes; i++) {
        u32 node = base + i * STG_NODE_SIZE;
        const StgNode *n = PS1_P(const StgNode, node);
        u32 pab[2];

        vec_push(&d->nodes[PC_NODE_STG_NODE], node);
        pab[0] = n->pA;
        pab[1] = n->pB;
        for (j = 0; j < 2; j++) {
            if (pab[j]) {
                if (aligned_in(chunk, pab[j])) {
                    vec_push(&ab_addr, node + 4 + 4 * j);
                    vec_push(&ab_tgt, pab[j]);
                } else {
                    find(d, a, chunk, "node %u: pointer 0x%08X is unaligned or leaves the chunk", (unsigned)i, (unsigned)pab[j]);
                    ab_bad++;
                }
            }
        }
        for (j = 0; j < 6; j++) {
            u32 x = n->sub[j];

            if (x) {
                if (aligned_in(chunk, x) && x >= s0) {
                    vec_push(&p_addr, node + 0x18 + 4 * j);
                    vec_push(&p_tgt, x);
                } else {
                    find(d, a, chunk, "node %u: sublist pointer 0x%08X is outside the sublist span", (unsigned)i, (unsigned)x);
                }
            }
        }
    }
    for (i = 0; i < p_tgt.n; i++) {
        vec_push(&order, p_tgt.v[i]);
    }
    vec_finish(&order);
    /* the tiling: a sublist is tiled when it parses inside the chunk, its start is validated (the first is the node grid's
     * end, each later one the previous sublist's end) and it ends where the next one starts; the first failure ends the
     * chain, so every sublist after it has an unvalidated start */
    end = s0;
    for (k = 0; k < order.n; k++) {
        u32 sa = order.v[k], h0 = PS1_P(const StgSubHead, sa)->h0;
        u32 nhdr = 1 + (h0 & 0xFF), pairs = (h0 >> 8) & 0x1F;
        u32 stop = sa + 4 * nhdr + 8 * pairs;
        int mismatch;

        if (!contains(chunk, stop - 1)) {
            find(d, a, chunk, "sublist 0x%08X runs past the chunk", (unsigned)sa);
            chain = 0;
            continue;
        }
        mismatch = k + 1 < order.n && stop != order.v[k + 1];
        if (mismatch) {
            find(d, a, chunk, "sublist 0x%08X ends at 0x%08X, the next one starts at 0x%08X", (unsigned)sa, (unsigned)stop,
                 (unsigned)order.v[k + 1]);
        }
        for (j = 0; j < pairs * 2; j++) {
            u32 addr = sa + 4 * nhdr + 4 * j, x = rd32(addr);

            if (x) {
                vec_push(&pk_addr, addr);
                vec_push(&pk_word, x);
                vec_push(&pk_tgt, PS1_KSEG0_BASE | (x & PACKED_MASK));
            }
        }
        if (chain && !mismatch) {
            vec_push(&tiled, sa);
            if (stop > end) {
                end = stop;
            }
        } else {
            chain = 0;
        }
    }
    tiling_ok = tiled.n == order.n;
    for (k = 0; k < tiled.n; k++) {
        vec_push(&d->nodes[PC_NODE_STG_SUBLIST], tiled.v[k]);
    }
    /* everything below depends on `end` (the whole span tiled); the region bounds also on the pA/pB targets */
    {
        U32Vec sorted = {0};

        for (k = 0; k < ab_tgt.n; k++) {
            vec_push(&sorted, ab_tgt.v[k]);
        }
        vec_finish(&sorted);
        first_ab = sorted.n ? sorted.v[0] : chunk->base + chunk->size;
        ab_ok = tiling_ok && ab_bad == 0;
        for (k = 1; k < sorted.n; k++) {
            if ((sorted.v[k] - first_ab) % 16 != (sorted.v[0] - first_ab) % 16) {
                find(d, a, chunk, "the pA/pB targets do not share one 16-byte phase");
                ab_ok = 0;
                break;
            }
        }
        free(sorted.v);
    }
    if (tiling_ok) {
        for (k = 0; k < ab_tgt.n; k++) {
            if (ab_tgt.v[k] < end) {
                find(d, a, chunk, "pointer 0x%08X at 0x%08X lies before the end of the sublists", (unsigned)ab_tgt.v[k],
                     (unsigned)ab_addr.v[k]);
                ab_ok = 0;
            }
        }
    }
    if (ab_ok) {
        for (k = 0; k < ab_tgt.n; k++) {
            vec_push(&d->nodes[PC_NODE_STG_RECARR], ab_tgt.v[k]);
        }
    }
    for (k = 0; k < pk_tgt.n; k++) {
        u32 tgt = pk_tgt.v[k];

        if (!aligned_in(chunk, tgt)) {
            find(d, a, chunk, "packed pointer 0x%08X at 0x%08X leaves the chunk", (unsigned)pk_word.v[k], (unsigned)pk_addr.v[k]);
        } else if (!ab_ok) {
            /* the region [end, first pA/pB) is not established */
        } else if (tgt < end || tgt >= first_ab || (tgt - end) % 8) {
            find(d, a, chunk, "packed pointer 0x%08X at 0x%08X is outside the pair-target region or off its 8-byte step",
                 (unsigned)pk_word.v[k], (unsigned)pk_addr.v[k]);
        }
    }
done:
    free(p_addr.v);
    free(p_tgt.v);
    free(ab_addr.v);
    free(ab_tgt.v);
    free(order.v);
    free(tiled.v);
    free(pk_addr.v);
    free(pk_word.v);
    free(pk_tgt.v);
    dec_finish(d);
    return d;
}

/* decode_stg once per chunk (keyed by load address, as datawalk.py's cache): the IDX and HED walks ask per record */
static const Decoded *stg_info(PcWalker *w, const PcDataChunk *chunk) {
    size_t i;

    for (i = 0; i < w->n_stg; i++) {
        if (w->stg[i].base == chunk->base) {
            return w->stg[i].d;
        }
    }
    w->stg = xrealloc(w->stg, (w->n_stg + 1) * sizeof(*w->stg));
    w->stg[w->n_stg].base = chunk->base;
    w->stg[w->n_stg].d = decode_stg(w, chunk);
    return w->stg[w->n_stg++].d;
}

/* ---------------------------------------------------------------------------------------------- IDX, HED/HD2 */
/* decode_idx: 12-byte records {a, b, c, d, u32 node}; record 0 is null. Nodes idx-rec (a record with a non-null node),
 * stg-node (its target), stg-sublist (the node's sublists, which must be tiled ones). */
static Decoded *decode_idx(PcWalker *w, const PcDataChunk *chunk) {
    const PcDataArchive *a = w->a;
    Decoded *d = dec_new();
    u32 r;

    if (chunk->size % sizeof(IdxRecord)) {
        find(d, a, chunk, "size 0x%X is not a multiple of %u", (unsigned)chunk->size, (unsigned)sizeof(IdxRecord));
    }
    for (r = 0; r < chunk->size / sizeof(IdxRecord); r++) {
        u32 rec = chunk->base + r * (u32)sizeof(IdxRecord);
        u32 p = PS1_P(const IdxRecord, rec)->node;
        const PcDataChunk *stg;
        const Decoded *info;
        u32 subs[6], ns, s;

        if (p == 0) {
            continue;
        }
        stg = pc_data_chunk_at(a, p);
        if (stg == NULL || stg->kind != PC_KIND_STG) {
            find(d, a, chunk, "record %u: pointer 0x%08X is not in an STG chunk", (unsigned)r, (unsigned)p);
            continue;
        }
        info = stg_info(w, stg);
        extend(d, info);
        vec_push(&d->nodes[PC_NODE_IDX_REC], rec);
        if ((p - stg->base) % STG_NODE_SIZE || (p - stg->base) / STG_NODE_SIZE >= info->nodes[PC_NODE_STG_NODE].n) {
            find(d, a, chunk, "record %u: pointer 0x%08X is not on the STG node grid", (unsigned)r, (unsigned)p);
            continue;
        }
        vec_push(&d->nodes[PC_NODE_STG_NODE], p);
        ns = (u32)stg_node_sublists(p, subs);
        for (s = 0; s < ns; s++) {
            if (vec_has(&info->nodes[PC_NODE_STG_SUBLIST], subs[s])) {
                vec_push(&d->nodes[PC_NODE_STG_SUBLIST], subs[s]);
            } else {
                find(d, a, chunk, "record %u: sublist 0x%08X of node 0x%08X is not a tiled sublist of the STG chunk",
                     (unsigned)r, (unsigned)subs[s], (unsigned)p);
            }
        }
    }
    dec_finish(d);
    return d;
}

/* decode_hed (HED and HD2): records {key, node} up to a {0, 0} terminator; node types hed-rec/hd2-rec and stg-node (the
 * target on the node grid of an STG chunk, node 0 excluded, whose node carries the record's key). */
static Decoded *decode_hed(PcWalker *w, const PcDataChunk *chunk) {
    const PcDataArchive *a = w->a;
    Decoded *d = dec_new();
    PcNodeType rec_type = chunk->kind == PC_KIND_HD2 ? PC_NODE_HD2_REC : PC_NODE_HED_REC;
    u32 n_recs = chunk->size / 4 / 2, r;
    int terminated = 0;

    for (r = 0; r < n_recs; r++) {
        u32 rec = chunk->base + (u32)sizeof(HedRecord) * r;
        const HedRecord *h = PS1_P(const HedRecord, rec);
        u32 key = h->key, p = h->node, off, node_idx;
        const PcDataChunk *stg;
        const Decoded *info;

        if (key == 0 && p == 0) {
            terminated = 1;
            break;
        }
        vec_push(&d->nodes[rec_type], rec);
        stg = pc_data_chunk_at(a, p);
        if (stg == NULL || stg->kind != PC_KIND_STG) {
            find(d, a, chunk, "record %u: pointer 0x%08X is not in an STG chunk", (unsigned)r, (unsigned)p);
            continue;
        }
        off = p - stg->base;
        info = stg_info(w, stg);
        extend(d, info);
        node_idx = off / STG_NODE_SIZE;
        if (off % STG_NODE_SIZE || !(0 < node_idx && node_idx < info->nodes[PC_NODE_STG_NODE].n)) {
            find(d, a, chunk, "record %u: pointer 0x%08X is not on the STG node grid", (unsigned)r, (unsigned)p);
            continue;
        }
        if (PS1_P(const StgNode, p)->key != key) {
            find(d, a, chunk, "record %u: key 0x%08X differs from the key 0x%08X of node 0x%08X", (unsigned)r, (unsigned)key,
                 (unsigned)PS1_P(const StgNode, p)->key, (unsigned)p);
            continue;
        }
        vec_push(&d->nodes[PC_NODE_STG_NODE], p);
    }
    if (!terminated) {
        find(d, a, chunk, "no {0,0} terminator");
    }
    dec_finish(d);
    return d;
}

/* ---------------------------------------------------------------------------------------------- MDT, EBD, PBD */
/* decode_mdt: u32 n, n entries {info, run}, then the cell data; the runs need only lie in the chunk after the header. */
static Decoded *decode_mdt(PcWalker *w, const PcDataChunk *chunk) {
    const PcDataArchive *a = w->a;
    Decoded *d = dec_new();
    u32 n = rd32(chunk->base), i, hdr_end;

    vec_push(&d->nodes[PC_NODE_MDT_HDR], chunk->base);
    if (4 + 8 * (uint64_t)n > chunk->size) {
        find(d, a, chunk, "count %u overruns the chunk", (unsigned)n);
        goto done;
    }
    hdr_end = chunk->base + 4 + 8 * n;
    for (i = 0; i < n; i++) {
        /* one translation per entry: a count of 0 translates nothing (the chunk may end at the top of the image) */
        u32 p = PS1_P(const MdtEntry, chunk->base + 4 + 8 * i)->run;

        if (!contains(chunk, p) || p < hdr_end) {
            find(d, a, chunk, "entry %u: pointer 0x%08X is outside the cell data", (unsigned)i, (unsigned)p);
            continue;
        }
        if (i == 0 && p != hdr_end) {
            find(d, a, chunk, "entry 0: pointer 0x%08X is not the end of the header", (unsigned)p);
        }
        vec_push(&d->nodes[PC_NODE_MDT_RUN], p);
    }
done:
    dec_finish(d);
    return d;
}

/* decode_ebd: u32 n, n records of 16 bytes {head (kind = low byte), p0, p1, p2}, the pointers lead into the closure.
 * Node types ebd-rec and the reached ebd-leaf / ebd-ptrtab / ebd-mixed. Header tests: each failure is a finding. */
static Decoded *decode_ebd(PcWalker *w, const PcDataChunk *chunk) {
    const PcDataArchive *a = w->a;
    Decoded *d = dec_new();
    const u32 *words = PS1_P(const u32, chunk->base);
    U32Vec roots = {0};
    u32 n, hdr_end, r, lowest = 0;
    int have_slot = 0;

    if (chunk->size < 4) {
        find(d, a, chunk, "smaller than the count word");    /* datawalk.py raises IndexError here: no such chunk exists */
        goto done;
    }
    n = words[0];
    if (4 + (uint64_t)sizeof(EbdRecord) * n > chunk->size) {
        find(d, a, chunk, "count %u overruns the chunk", (unsigned)n);
        goto done;
    }
    hdr_end = chunk->base + 4 + (u32)sizeof(EbdRecord) * n;
    for (r = 0; r < n; r++) {
        u32 rec = chunk->base + 4 + (u32)sizeof(EbdRecord) * r;
        const EbdRecord *e = PS1_P(const EbdRecord, rec);
        u32 head = e->head, j, k;

        vec_push(&d->nodes[PC_NODE_EBD_REC], rec);
        if (head >> 24) {
            find(d, a, chunk, "record %u: head 0x%08X has a non-zero top byte", (unsigned)r, (unsigned)head);
        }
        for (j = 0; j < 3; j++) {
            u32 x = e->p[j];

            if (!x) {
                if (j == 0) {
                    find(d, a, chunk, "record %u: p0 is null", (unsigned)r);
                }
                continue;
            }
            if (j > 0) {
                for (k = 0; k < EBD_ONE_SLOT_KINDS_N; k++) {
                    if ((head & 0xFF) == ebd_one_slot_kinds[k]) {
                        find(d, a, chunk, "record %u: kind %u has a pointer in slot %u", (unsigned)r, (unsigned)(head & 0xFF),
                             (unsigned)j);
                        break;
                    }
                }
            }
            if (!aligned_in(chunk, x) || x < hdr_end) {
                find(d, a, chunk, "record %u slot %u: pointer 0x%08X is outside the body", (unsigned)r, (unsigned)j,
                     (unsigned)x);
                continue;
            }
            if (!have_slot || x < lowest) {
                lowest = x;
            }
            have_slot = 1;
            vec_push(&roots, x);
        }
    }
    if (have_slot && lowest != hdr_end) {
        find(d, a, chunk, "the lowest slot 0x%08X is not the end of the header", (unsigned)lowest);
    }
    interval_closure(words, chunk->base, chunk->size, &roots, hdr_end, d, PC_NODE_EBD_LEAF, PC_NODE_EBD_PTRTAB,
                     PC_NODE_EBD_MIXED);
done:
    free(roots.v);
    dec_finish(d);
    return d;
}

/* decode_pbd: a header of 1-3 pointers (every word before the first in-chunk target) and the closure behind them. */
static Decoded *decode_pbd(PcWalker *w, const PcDataChunk *chunk) {
    const PcDataArchive *a = w->a;
    Decoded *d = dec_new();
    const u32 *words = PS1_P(const u32, chunk->base);
    u32 nwords = chunk->size / 4, i, first = 0, hdr_words;
    int have = 0;
    U32Vec roots = {0};

    for (i = 0; i < nwords; i++) {
        if (aligned_in(chunk, words[i]) && (!have || words[i] < first)) {
            first = words[i];
            have = 1;
        }
    }
    if (!have) {
        find(d, a, chunk, "no in-chunk pointer");
        goto done;
    }
    hdr_words = (first - chunk->base) / 4;
    vec_push(&d->nodes[PC_NODE_PBD_HDR], chunk->base);
    for (i = 0; i < hdr_words; i++) {
        if (aligned_in(chunk, words[i])) {
            vec_push(&roots, words[i]);
        }
    }
    if (roots.n == 0) {
        find(d, a, chunk, "empty header");
    }
    interval_closure(words, chunk->base, chunk->size, &roots, first, d, PC_NODE_PBD_LEAF, PC_NODE_PBD_PTRTAB,
                     PC_NODE_PBD_MIXED);
done:
    free(roots.v);
    dec_finish(d);
    return d;
}

/* ---------------------------------------------------------------------------------------------- driver */
PcWalker *pc_walker_new(const PcDataArchive *archive) {
    PcWalker *w = xrealloc(NULL, sizeof(*w));

    memset(w, 0, sizeof(*w));
    w->a = archive;
    return w;
}

void pc_walker_free(PcWalker *w) {
    size_t i;

    for (i = 0; i < w->n_stg; i++) {
        dec_free(w->stg[i].d);
    }
    free(w->stg);
    free(w);
}

int pc_walk_chunk(PcWalker *w, const PcDataChunk *chunk, PcFindings *findings, PcWalkResult *result) {
    Decoded *d;
    U32Vec all = {0};
    size_t i;
    int t;

    switch (chunk->kind) {
    case PC_KIND_IDX:
        d = decode_idx(w, chunk);
        break;
    case PC_KIND_HED:
    case PC_KIND_HD2:
        d = decode_hed(w, chunk);
        break;
    case PC_KIND_STG:
        d = decode_stg(w, chunk);
        break;
    case PC_KIND_MDT:
        d = decode_mdt(w, chunk);
        break;
    case PC_KIND_EBD:
        d = decode_ebd(w, chunk);
        break;
    case PC_KIND_PBD:
        d = decode_pbd(w, chunk);
        break;
    default:
        return -1;
    }
    memset(result, 0, sizeof(*result));
    for (t = 0; t < PC_NODE_TYPES; t++) {
        result->counts[t] = (u32)d->nodes[t].n;
        for (i = 0; i < d->nodes[t].n; i++) {
            vec_push(&all, d->nodes[t].v[i]);
        }
    }
    vec_finish(&all);
    result->nodes = (u32)all.n;
    result->checksum = pc_walk_checksum(all.v, all.n);
    for (i = 0; i < d->n_raw; i++) {
        pc_findings_add(findings, d->raw[i]);
    }
    free(all.v);
    dec_free(d);
    return 0;
}

void pc_walk_format(const PcDataArchive *archive, const PcDataChunk *chunk, const PcWalkResult *r, char *buf, size_t size) {
    size_t used;
    int t, first = 1;

    used = (size_t)snprintf(buf, size, "%s %s@%08X ", archive->name, chunk->kind_name, (unsigned)chunk->base);
    for (t = 0; t < PC_NODE_TYPES && used < size; t++) {
        if (r->counts[t] != 0) {
            used += (size_t)snprintf(buf + used, size - used, "%s%s=%u", first ? "" : " ", node_names[t], (unsigned)r->counts[t]);
            first = 0;
        }
    }
    if (used < size) {
        snprintf(buf + used, size - used, " nodes=%u fnv1a32=0x%08X", (unsigned)r->nodes, (unsigned)r->checksum);
    }
}
