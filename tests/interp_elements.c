/* N9: the element keys (effects, squares, lines, shadows, the pool drawers'
 * models). Two halves, as tests/interp_keys.c: the synthetic test, and with
 * N9_AUDIT the observer of the instrumented replay binary. */
#ifndef N9_AUDIT
#include "keys.h"
#include "pc_hooks.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

signed char Game_stage[1], D_800C1B61[1];
static unsigned char a[0x10C] = {1, 0x60, 7}, b[0x10C] = {1, 0x60, 9}, loose[0x10C];
static unsigned char prims[8][0x28];
static unsigned char shade[4][12];

static void pass(void) { pc_hook_key_frame(0); }

/* A sprite packet as the effect code leaves it: centre and radius. */
static void sprite(unsigned char *p, short x, short y, short z, int radius, unsigned type) {
    memset(p, 0, 0x28);
    p[7] = type << 5;
    memcpy(p + 8, &x, 2);
    memcpy(p + 10, &y, 2);
    memcpy(p + 16, &z, 2);
    memcpy(p + 24, &radius, 4);
}

static unsigned taken;
static void take(const void *owner, unsigned char *p, short x) {
    pc_hook_key_step(owner);
    sprite(p, x, 2, 3, 5, 1);
    pc_hook_key_prim(taken++, p);
    pc_hook_key_step(0);
}

/* Draw queue entry `index`; return its key (object 0 without one) and the
 * x of the element it joins (0x7fff when it is new). */
static PcInterpKey drawn(unsigned site, unsigned index, const void *rec, int *from) {
    pc_hook_key_element(site, index, rec);
    const PcInterpKey *k = pc_interp_key_current();
    PcInterpKey key = k ? *k : (PcInterpKey){0};
    PcInterpPoint origin = {0x7fff, 0, 0};
    const PcInterpTransform *old = pc_interp_key_previous(k, &origin);
    assert(!old == (origin.x == 0x7fff));
    *from = origin.x;
    pc_hook_key_end();
    assert(!pc_interp_key_current());
    return key;
}

static void queue_shadow(unsigned index, const void *actor, short x) {
    short rec[6] = {x, 0, 40, 0x123, 0x4010, 7};
    memcpy(shade[index], rec, 12);
    pc_hook_key_shadow(index, shade[index], actor);
}

int main(void) {
    int from;
    PcInterpKey k;
    PcInterpKeyCounts parts;
    PcInterpElementCounts c;

    /* Off: no hook does anything. */
    take(a, prims[0], 10);
    pc_hook_key_element(PC_KEY_SPRITE, 0, prims[0]);
    assert(!pc_interp_key_current() && !pc_interp_element_counts(PC_KEY_SPRITE).drawn);

    pc_interp_keys_enable(true);
    pc_hook_key_take(a, 0x88);
    pc_hook_key_take(b, 0x88);

    /* Pass 1: a queues two sprites, b one, in the order a a b. */
    pass();
    taken = 0;
    take(a, prims[0], 10);
    take(a, prims[1], 20);
    take(b, prims[2], 30);
    for (unsigned i = 0; i < 3; i++) {
        k = drawn(PC_KEY_SPRITE, i, prims[i], &from);
        assert(k.object == (i < 2 ? a : b) && k.part == (i == 1) && k.site == PC_KEY_SPRITE && from == 0x7fff);
        assert(k.kind == (i < 2 ? 7u : 9u) && k.generation);
    }
    /* Pass 2: the queue order is b a a. Each joins its own owner's element,
     * never the entry that had its queue number. */
    pass();
    taken = 0;
    take(b, prims[3], 31);
    take(a, prims[4], 11);
    take(a, prims[5], 21);
    k = drawn(PC_KEY_SPRITE, 0, prims[3], &from);
    assert(k.object == b && from == 30);
    k = drawn(PC_KEY_SPRITE, 1, prims[4], &from);
    assert(k.object == a && k.part == 0 && from == 10);
    k = drawn(PC_KEY_SPRITE, 2, prims[5], &from);
    assert(k.object == a && k.part == 1 && from == 20);
    c = pc_interp_element_counts(PC_KEY_SPRITE);
    assert(c.drawn == 6 && c.joined == 3 && c.fresh == 3);

    /* Pass 3: no owner is being stepped; an entry appended without the
     * allocator (its packet is not the one recorded, or nothing recorded);
     * an owner that no allocator hook saw. None gets a key. */
    pass();
    taken = 0;
    take(0, prims[0], 12);
    take(a, prims[1], 13);
    take(loose, prims[2], 14);
    k = drawn(PC_KEY_SPRITE, 0, prims[0], &from);
    assert(!k.object && from == 0x7fff);
    sprite(prims[6], 1, 2, 3, 5, 1);
    k = drawn(PC_KEY_SPRITE, 1, prims[6], &from); /* another packet in a's queue place */
    assert(!k.object);
    k = drawn(PC_KEY_SPRITE, 2, prims[2], &from);
    assert(!k.object);
    k = drawn(PC_KEY_SPRITE, 3, prims[3], &from); /* never recorded */
    assert(!k.object);
    k = drawn(PC_KEY_SPRITE, 300, prims[3], &from); /* beyond the queue */
    assert(!k.object);
    c = pc_interp_element_counts(PC_KEY_SPRITE);
    assert(c.drawn == 11 && c.without[PC_ELEMENT_NO_STEP_OWNER] == 1 && c.without[PC_ELEMENT_NO_RECORD] == 3 &&
           c.without[PC_ELEMENT_UNKNOWN_OWNER] == 1 && c.joined == 3 && c.fresh == 3);

    /* A record of the pass before is not believed, even for the same packet. */
    pass();
    k = drawn(PC_KEY_SPRITE, 1, prims[1], &from);
    assert(!k.object);

    /* A line and a square are kinds of their own: the same owner and number
     * do not join a sprite. A line keeps both ends. */
    pass();
    taken = 0;
    take(a, prims[0], 50);
    pass();
    taken = 0;
    take(a, prims[1], 51);
    prims[1][7] = 0;
    short end[2] = {70, 71}, endz = 72;
    memcpy(prims[1], end, 4);
    memcpy(prims[1] + 18, &endz, 2);
    k = drawn(PC_KEY_SPRITE, 0, prims[1], &from);
    assert(k.object == a && k.site == PC_KEY_LINE && from == 0x7fff);
    pass();
    taken = 0;
    take(a, prims[2], 52);
    prims[2][7] = 0;
    memcpy(prims[2], end, 4);
    memcpy(prims[2] + 18, &endz, 2);
    pc_hook_key_element(PC_KEY_SPRITE, 0, prims[2]);
    const PcInterpTransform *old = pc_interp_key_previous(pc_interp_key_current(), NULL);
    assert(old && old->tr[0] == 70 && old->tr[1] == 71 && old->tr[2] == 72);
    pc_hook_key_end();
    pass();
    taken = 0;
    take(a, prims[3], 53);
    k = drawn(PC_KEY_SQUARE, 0, prims[3], &from);
    assert(k.object == a && k.site == PC_KEY_SQUARE && from == 0x7fff);

    /* A slot taken anew is a new owner: its element does not join the one
     * the earlier owner of the slot drew a pass before. */
    pass();
    taken = 0;
    take(a, prims[0], 60);
    k = drawn(PC_KEY_SPRITE, 0, prims[0], &from);
    uint64_t before = k.generation;
    pc_hook_key_free(a);
    pc_hook_key_take(a, 0x88);
    pass();
    taken = 0;
    take(a, prims[1], 61);
    k = drawn(PC_KEY_SPRITE, 0, prims[1], &from);
    assert(k.object == a && k.generation != before && from == 0x7fff);

    /* Shadows: the actor that queued it, whatever its queue place. */
    pass();
    queue_shadow(0, a, 100);
    queue_shadow(1, b, 200);
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(k.object == a && k.site == PC_KEY_SHADOW && from == 0x7fff);
    k = drawn(PC_KEY_SHADOW, 1, shade[1], &from);
    assert(k.object == b);
    pass();
    queue_shadow(0, b, 201);
    queue_shadow(1, a, 101);
    pc_hook_key_step(b);
    queue_shadow(2, 0, 300); /* at a position, for the actor being stepped */
    pc_hook_key_step(0);
    queue_shadow(3, 0, 400); /* at a position, nobody stepped */
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(k.object == b && k.part == 0 && from == 200);
    pc_hook_key_element(PC_KEY_SHADOW, 1, shade[1]);
    old = pc_interp_key_previous(pc_interp_key_current(), NULL);
    assert(pc_interp_key_current()->object == a && old && old->tr[0] == 0x4010 && old->tr[1] == 0x123 && old->tr[2] == 7);
    k = drawn(PC_KEY_SHADOW, 2, shade[2], &from);
    assert(k.object == b && k.part == 1 && from == 0x7fff);
    k = drawn(PC_KEY_SHADOW, 3, shade[3], &from);
    assert(!k.object);
    /* The record was rewritten after it was queued: not the queued shadow. */
    pass();
    queue_shadow(0, a, 102);
    shade[0][0] ^= 1;
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(!k.object);
    c = pc_interp_element_counts(PC_KEY_SHADOW);
    assert(c.drawn == 7 && c.joined == 2 && c.fresh == 3 && c.without[PC_ELEMENT_NO_STEP_OWNER] == 1 &&
           c.without[PC_ELEMENT_NO_RECORD] == 1);

    /* The pool drawers: the slot whose model block the handler was given. */
    short point[3] = {5, 6, 7};
    int centre[3] = {9, 8, 7};
    for (int n = 0; n < 3; n++) {
        pass();
        point[0] = 5 + n;
        pc_hook_key_model(PC_KEY_BILLBOARD, a + 0x88, 0, 0, n == 2 ? 0x77 : 0x55, centre, point);
        k = *pc_interp_key_current();
        PcInterpPoint origin = {0, 0, 0};
        old = pc_interp_key_previous(&k, &origin);
        /* the same picture joins; another picture is a new element */
        assert(k.object == a && k.site == PC_KEY_BILLBOARD && !old == (n != 1) && (n != 1 || (origin.x == 5 && old->tr[0] == 9)));
        pc_hook_key_end();
        unsigned char matrix[32] = {0};
        matrix[20] = n + 1;
        pc_hook_key_model(PC_KEY_STAGE, b + 0x88, 5, n == 2, 0x1234, matrix, point);
        k = *pc_interp_key_current();
        old = pc_interp_key_previous(&k, NULL);
        assert(k.object == b && k.part == 5 && !old == (n != 1) && (n != 1 || old->tr[0] == 1));
        pc_hook_key_end();
        pc_hook_key_model(PC_KEY_STAGE, loose + 0x88, 5, 0, 0x1234, matrix, point);
        assert(!pc_interp_key_current());
    }
    c = pc_interp_element_counts(PC_KEY_STAGE);
    assert(c.drawn == 6 && c.joined == 1 && c.fresh == 2 && c.without[PC_ELEMENT_UNKNOWN_OWNER] == 3);
    c = pc_interp_element_counts(PC_KEY_BILLBOARD);
    assert(c.drawn == 3 && c.joined == 1 && c.fresh == 2);

    /* A cut forgets both passes; the N8 part counts stay N8's alone. */
    pass();
    taken = 0;
    take(a, prims[0], 80);
    drawn(PC_KEY_SPRITE, 0, prims[0], &from);
    pass();
    pc_hook_key_cut();
    taken = 0;
    take(a, prims[1], 81);
    k = drawn(PC_KEY_SPRITE, 0, prims[1], &from);
    assert(k.object == a && from == 0x7fff);
    parts = pc_interp_key_counts();
    assert(!parts.draws && !parts.keyed && !parts.unknown_owner && !parts.full && !parts.no_previous);
    assert(!strcmp(pc_interp_element_reason(PC_ELEMENT_NO_RECORD), "no_record"));
    puts("elements ok");
    return 0;
}

#else
/* The observer. Compiled only into the instrumented replay binary, after the
 * N8 observer (whose births, pass number and cut state it shares). It never
 * reads the key store: the owner comes from the allocators' returns
 * (audit_birth) and the pool walks' calls (audit_step), an effect packet is
 * carried by its address, a shadow by the queue place the game's writer had
 * with the actor's own x and z as a check, and what a pass drew is kept here.
 * An owner's end is read from the game's record: every free clears the
 * record's first byte, so an actor that queues after its own free in the same
 * step has no life left to key (unknown_owner). */

enum { N9_SITES = 12, N9_MAX = 4096 };
typedef struct {
    unsigned site, spawn, ordinal, kind, model, mesh, draw, invalid;
    short at[3];
    int data[3];
    PcInterpKey actual;
} Elem;
typedef struct {
    const unsigned char *prim, *base;
    unsigned spawn, ordinal, kind, none, x, z, pass;
} Queued;
typedef struct { unsigned spawn; uint64_t generation; } Life;

static Elem drawn9[2][N9_MAX];
static unsigned count9[2];
static Queued taken9[1024], shade9[64];
static unsigned ntaken9, taken_tick9;
static Life lives9[256];
static const unsigned char *walker9;
static PcInterpElementCounts seen9[N9_SITES];
static unsigned still9[N9_SITES][256][256];
static unsigned failures9, ended9, retakes9, shadow_pairs9, queue_pairs9, queue_most9, queue_keyed9, pairs9, cut9[N9_SITES];
/* Why an element had no record (never a verdict's input): a shadow record queued in an earlier pass than it is drawn
 * in, one rewritten since its writer, a packet no allocator returned in this pass. */
static unsigned shadow_stale9, shadow_changed9, queue_unrecorded9;
static const char *const names9[N9_SITES] = {[6]="billboard", "stage", "sprite", "line", "square", "shadow"};

static char where9[320];
static void check9(int ok, int line) {
    if (!ok && ++failures9 <= 40)
        fprintf(stderr, "N9 mismatch pass=%u line=%d %s\n", tick, line, where9);
}
#define VERIFY9(x) check9(!!(x), __LINE__)

void audit_step(const void *actor) { walker9 = actor; }

static Birth *born9(const unsigned char *base) {
    for (unsigned i = 0; base && i < 256 && births[i].base; i++)
        if (births[i].base == base) return &births[i];
    return NULL;
}

static void own9(Queued *q, Queued *list, unsigned n, const unsigned char *owner) {
    Birth *birth = born9(owner);
    *q = (Queued){.none = !owner ? PC_ELEMENT_NO_STEP_OWNER : !birth || !owner[0] ? PC_ELEMENT_UNKNOWN_OWNER : 0, .pass = tick};
    if (owner && birth && !owner[0]) ended9++;
    if (q->none) return;
    q->base = owner;
    q->spawn = birth->spawn;
    q->kind = owner[2];
    for (unsigned i = 0; i < n; i++)
        if (list[i].pass == tick && !list[i].none && list[i].spawn == q->spawn) q->ordinal++;
}

/* The two allocators, at their returns. */
void audit_prim(const void *prim) {
    if (taken_tick9 != tick) ntaken9 = 0;
    taken_tick9 = tick;
    assert(ntaken9 < 1024);
    Queued *q = &taken9[ntaken9];
    own9(q, taken9, ntaken9, walker9);
    q->prim = prim;
    ntaken9++;
}

/* The three shadow writers, beside their count's increment, with the game's
 * own queue place. `xz` is the source of the record's x and z: the actor's
 * position or the caller's. */
void audit_shadow(unsigned index, const unsigned char *actor, const unsigned char *xz, unsigned z_offset) {
    assert(index < 64);
    Queued *q = &shade9[index];
    own9(q, shade9, index, actor ? actor : walker9);
    unsigned short x, z;
    memcpy(&x, xz, 2);
    memcpy(&z, xz + z_offset, 2);
    q->x = x;
    q->z = z;
}

static short half9(const unsigned char *p, unsigned offset) {
    short v;
    memcpy(&v, p + offset, 2);
    return v;
}

static void element9(unsigned site, const Queued *q, unsigned model, unsigned mesh,
                     const short *at, const int *data) {
    /* The place is judged at every draw, as the N8 observer does and as the
     * store's own area check does: a change found here cuts this pass. */
    location();
    const PcInterpKey *k = pc_interp_key_current();
    PcInterpElementCounts *c = &seen9[site];
    c->drawn++;
    {
        /* Context of a mismatch line only: never an input of the verdict. */
        PcInterpElementCounts sc = pc_interp_element_counts(site);
        snprintf(where9, sizeof where9, "site=%s owner=%02x/%02x live=%u spawn=%u ordinal=%u expect_none=%u key=%d reason=%u "
                 "store(drawn=%llu none=%llu/%llu/%llu/%llu) seen(drawn=%llu none=%llu/%llu/%llu/%llu)", names9[site],
                 q->base ? q->base[1] : 0u, q->kind, q->base ? q->base[0] : 0u, q->spawn, q->ordinal, q->none, !!k, reason,
                 (unsigned long long)sc.drawn, (unsigned long long)sc.without[1], (unsigned long long)sc.without[2],
                 (unsigned long long)sc.without[3], (unsigned long long)sc.without[4],
                 (unsigned long long)c->drawn, (unsigned long long)(c->without[1] + (q->none == 1)),
                 (unsigned long long)(c->without[2] + (q->none == 2)), (unsigned long long)(c->without[3] + (q->none == 3)),
                 (unsigned long long)c->without[4]);
    }
    if (q->none) {
        VERIFY9(!k);
        c->without[q->none]++;
        return;
    }
    VERIFY9(k);
    if (!k) return;
    Birth *birth = born9(q->base);
    assert(birth);
    Life *life = &lives9[birth - births];
    if (life->spawn != q->spawn) {
        if (life->spawn) {
            VERIFY9(k->generation != life->generation);
            retakes9++;
        }
        *life = (Life){q->spawn, k->generation};
    }
    VERIFY9(k->generation && k->generation == life->generation);
    unsigned f = tick % 2;
    assert(count9[f] < N9_MAX);
    Elem *a = &drawn9[f][count9[f]];
    *a = (Elem){.site=site, .spawn=q->spawn, .ordinal=q->ordinal, .kind=q->kind, .model=model, .mesh=mesh, .actual=*k};
    memcpy(a->at, at, sizeof a->at);
    memcpy(a->data, data, sizeof a->data);
    /* The scenes the planted faults need, counted from this pass's own keyed
     * elements: a shadow beside another owner's shadow, a keyed queue element
     * (sprite, line, square), and one beside another queue element. */
    int queued = site == PC_KEY_SPRITE || site == PC_KEY_LINE || site == PC_KEY_SQUARE;
    unsigned others = 0, beside = 0;
    for (unsigned i = 0; i < count9[f]; i++) {
        const Elem *e = &drawn9[f][i];
        beside += e->site == PC_KEY_SPRITE || e->site == PC_KEY_LINE || e->site == PC_KEY_SQUARE;
        if (e->site == site && e->spawn == a->spawn && e->ordinal == a->ordinal && e->kind == a->kind &&
            e->model == model && e->mesh == mesh) a->draw++;
        if (e->site == site && e->spawn != a->spawn) others = 1;
    }
    if (site == PC_KEY_SHADOW) shadow_pairs9 += others;
    if (queued) {
        queue_keyed9++;
        queue_pairs9 += beside != 0;
        if (beside + 1 > queue_most9) queue_most9 = beside + 1;
    }
    count9[f]++;
    VERIFY9(k->object == q->base && k->site == site && k->kind == q->kind && k->part == q->ordinal &&
            k->model == model && k->mesh == mesh && k->draw == a->draw);
    PcInterpPoint origin;
    const PcInterpTransform *old = pc_interp_key_previous(k, &origin);
    int hit = 0, blocked = reason != NONE;
    for (unsigned i = 0; i < count9[1-f]; i++) {
        const Elem *b = &drawn9[1-f][i];
        int expected = b->site == site && b->spawn == a->spawn && b->ordinal == a->ordinal && b->kind == a->kind &&
                       b->model == model && b->mesh == mesh && b->draw == a->draw;
        int same = b->actual.object == k->object && b->actual.generation == k->generation && b->actual.site == k->site &&
                   b->actual.kind == k->kind && b->actual.part == k->part && b->actual.model == k->model &&
                   b->actual.mesh == k->mesh && b->actual.draw == k->draw;
        VERIFY9(expected == same);
        /* A slot's later owner never has its earlier owner's generation. */
        if (b->actual.object == k->object)
            VERIFY9((b->spawn == a->spawn) == (b->actual.generation == k->generation));
        if (!expected) continue;
        if (b->invalid) blocked = 1;
        if (blocked) continue;
        hit++;
        pairs9++;
        VERIFY9(old && origin.x == b->at[0] && origin.y == b->at[1] && origin.z == b->at[2] &&
                (site == PC_KEY_STAGE || !memcmp(old->tr, b->data, sizeof b->data)));
        const unsigned char *p = q->base;
        if (!memcmp(a->at, b->at, sizeof a->at) &&
            (site <= PC_KEY_STAGE || !memcmp(a->data, b->data, sizeof a->data))) {
            /* Nothing moved: counted, not printed. */
            still9[site][p[1] < 32 ? p[1] & 0xf0 : p[1] & 0xe0][q->kind]++;
            continue;
        }
        printf("pair9 %s %02x/%02x %u %u %u %d %d %d %d %d %d %d %d %d %d %d %d\n", names9[site],
               p[1] < 32 ? p[1] & 0xf0 : p[1] & 0xe0, q->kind, pairs9, tick, q->ordinal,
               b->at[0], b->at[1], b->at[2], a->at[0], a->at[1], a->at[2],
               b->data[0], b->data[1], b->data[2], a->data[0], a->data[1], a->data[2]);
    }
    VERIFY9(hit == !!old && hit <= 1);
    if (hit) {
        c->joined++;
    } else {
        c->fresh++;
        cut9[site] += blocked;
    }
}

/* The two queue drawers, before they read entry `index` (site 8, 10, 11). */
void audit_element(unsigned site, unsigned index, const unsigned char *rec) {
    Queued none = {.none = PC_ELEMENT_NO_RECORD};
    const Queued *q = &none;
    short at[3];
    int data[3] = {0};
    if (site == PC_KEY_SHADOW) {
        if (index < 64 && shade9[index].pass == tick && shade9[index].x == (unsigned short)half9(rec, 0) &&
            shade9[index].z == (unsigned short)half9(rec, 4)) q = &shade9[index];
        else if (index < 64 && shade9[index].pass != tick) shadow_stale9++;
        else shadow_changed9++;
        at[0] = half9(rec, 0); at[1] = half9(rec, 2); at[2] = half9(rec, 4);
        data[0] = (unsigned short)half9(rec, 8); data[1] = half9(rec, 6); data[2] = half9(rec, 10);
    } else {
        if (site == PC_KEY_SPRITE && (rec[7] >> 5) != 1) site = PC_KEY_LINE;
        unsigned found = 0;
        for (unsigned i = 0; taken_tick9 == tick && i < ntaken9; i++)
            if (taken9[i].prim == rec) {
                q = &taken9[i];
                found++;
            }
        VERIFY9(found <= 1);
        queue_unrecorded9 += !found;
        at[0] = half9(rec, 8); at[1] = half9(rec, 10); at[2] = half9(rec, 16);
        if (site == PC_KEY_LINE) {
            data[0] = half9(rec, 0); data[1] = half9(rec, 2); data[2] = half9(rec, 18);
        } else {
            memcpy(data, rec + 24, 4);
        }
    }
    element9(site, q, 0, 0, at, data);
}

/* The pool drawers' handlers (site 6 billboard, 7 stage model), given the
 * slot's model block: +0x88 in the two 0x10C pools, +0x14 in the small ones. */
void audit_model(unsigned site, const unsigned char *rec, unsigned part, unsigned mesh, unsigned model,
                 const unsigned char *at, const int *view) {
    Queued q = {.none = PC_ELEMENT_UNKNOWN_OWNER};
    for (unsigned i = 0; i < 256 && births[i].base; i++) {
        const unsigned char *p = births[i].base;
        unsigned id = p[1], group = id < 32 ? id & 0xf0 : id & 0xe0;
        unsigned offset = group == 0x10 || group == 0x60 ? 0x88 : group == 0x80 || group == 0xa0 || group == 0xe0 ? 0x14 : ~0u;
        if (offset != ~0u && p + offset == rec) {
            q = (Queued){.base=p, .spawn=births[i].spawn, .ordinal=part, .kind=p[2]};
            break;
        }
    }
    short xyz[3];
    int data[3] = {0};
    memcpy(xyz, at, sizeof xyz);
    if (view) memcpy(data, view, sizeof data);
    element9(site, &q, model, mesh, xyz, data);
}

void audit9_invalidate(unsigned why) {
    for (unsigned i = 0; i < count9[tick % 2]; i++) drawn9[tick % 2][i].invalid = why;
}

void audit9_frame(void) {
    count9[tick % 2] = 0;
    walker9 = NULL;
}

static void audit9_done(void) {
    unsigned any = 0;
    snprintf(where9, sizeof where9, "at the end of the run");
    for (unsigned site = PC_KEY_BILLBOARD; site < N9_SITES; site++) {
        PcInterpElementCounts c = pc_interp_element_counts(site), s = seen9[site];
        VERIFY9(!memcmp(&c, &s, sizeof c));
        uint64_t without = 0;
        for (unsigned r = 1; r < PC_ELEMENT_REASONS; r++) without += s.without[r];
        VERIFY9(s.drawn == s.joined + s.fresh + without);
        any += s.joined != 0;
        printf("site9 %s drawn=%llu joined=%llu new=%llu cut=%u", names9[site], (unsigned long long)s.drawn,
               (unsigned long long)s.joined, (unsigned long long)s.fresh, cut9[site]);
        for (unsigned r = 1; r < PC_ELEMENT_REASONS; r++)
            printf(" %s=%llu/%llu", pc_interp_element_reason(r), (unsigned long long)c.without[r],
                   (unsigned long long)s.without[r]);
        putchar('\n');
    }
    VERIFY9(any);
    for (unsigned site = PC_KEY_BILLBOARD; site < N9_SITES; site++)
        for (unsigned group = 0; group < 256; group++)
            for (unsigned kind = 0; kind < 256; kind++)
                if (still9[site][group][kind])
                    printf("still9 %s %02x/%02x %u\n", names9[site], group, kind, still9[site][group][kind]);
    printf("N9 frames=%u pairs=%u retakes=%u ended=%u shadow_pairs=%u queue_keyed=%u queue_pairs=%u queue_most=%u "
           "shadow_stale=%u shadow_changed=%u queue_unrecorded=%u failures=%u\n",
           tick, pairs9, retakes9, ended9, shadow_pairs9, queue_keyed9, queue_pairs9, queue_most9, shadow_stale9, shadow_changed9,
           queue_unrecorded9, failures9);
    fflush(stdout);
    if (failures9) _Exit(2);
}
__attribute__((constructor)) static void observe9(void) {
    if (atexit(audit9_done)) abort();
}
#endif
