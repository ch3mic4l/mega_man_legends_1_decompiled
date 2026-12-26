/* N9: the element keys (effects, squares, lines, shadows, the pool drawers'
 * models). Two halves, as tests/interp_keys.c: the synthetic test, and with
 * N9_AUDIT the observer of the instrumented replay binary. */
#ifndef N9_AUDIT
#include "keys.h"
#include "pc_hooks.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

signed char Game_stage[1], D_800C1B61[1], Effect_sprite_queue_count[4], Shadow_queue_count[4];
static unsigned char a[0x10C] = {1, 0x60, 7}, b[0x10C] = {1, 0x60, 9}, loose[0x10C];
static unsigned char prims[16][0x28];
static unsigned char shade[16][12];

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

/* The scene. Every element has a number of its own, given here and nowhere
 * else: what it is, never where it stands in a pass. Its owner, the place of
 * the code that queues it and the part number that place gives (as
 * PC_HOOK(key_part, n) would) follow from the number; `sure` says whether
 * that tells it from every other element of its owner. What a drawn element
 * must join is looked up by its number alone (was[]). */
enum { THINGS = 12 };
typedef struct {
    const unsigned char *owner;
    const char *file; /* NULL: the place declares nothing */
    unsigned line;
    int part, sure;
} Thing;
static const Thing things[THINGS] = {
    [1] = {a, "body.c", 926, 0, 1},  /* the body's own element */
    [2] = {a, "body.c", 931, 3, 1},  /* three parts, queued by one line in a loop */
    [3] = {a, "body.c", 931, 6, 1},
    [4] = {a, "body.c", 931, 9, 1},
    [5] = {a, "body.c", 900, 0, 1},  /* one that can come in front */
    [6] = {b, "body.c", 931, 3, 1},  /* another owner, the same place and part */
    [7] = {a, "loop.c", 40, 0, 0},   /* two that one place queues under one number */
    [8] = {a, "loop.c", 40, 0, 0},
    [9] = {a, NULL, 0, 0, 0},        /* a place without a declaration */
    [10] = {b, "other.c", 931, 3, 1}, /* the line number of another file */
};
static int was[2][THINGS];  /* by list and number: the x it was keyed at in the pass before, 0 for none */
static unsigned shown[2];   /* drawn elements per list */

/* One pass of the scene: the numbered things in this order, as sprites
 * (list 0) or as shadows at a position (list 1). Each must join its own
 * earlier self and nothing else. */
static void scene(int list, const int *order, unsigned n) {
    int now[THINGS] = {0}, from;
    static int tick;
    pass();
    tick++;
    for (unsigned i = 0; i < n; i++) {
        const Thing *t = &things[order[i]];
        short x = (short)(order[i] * 100 + tick);
        pc_hook_key_step(t->owner);
        if (t->file) pc_keys_part(t->file, t->line, t->part);
        if (list) {
            short rec[6] = {x, 0, 40, 0x123, 0x4010, 7};
            memcpy(shade[i], rec, 12);
            pc_hook_key_shadow(i, shade[i], 0);
        } else {
            sprite(prims[i], x, 2, 3, 5, 1);
            pc_hook_key_prim(i, prims[i]);
        }
        pc_hook_key_step(0);
    }
    for (unsigned i = 0; i < n; i++) {
        const Thing *t = &things[order[i]];
        PcInterpKey k = list ? drawn(PC_KEY_SHADOW, i, shade[i], &from) : drawn(PC_KEY_SPRITE, i, prims[i], &from);
        shown[list]++;
        if (!t->sure) {
            assert(!k.object && from == 0x7fff);
            continue;
        }
        assert(k.object == t->owner && k.part == (unsigned)t->part && k.where && k.generation);
        unsigned line = 0;
        assert(!strcmp(pc_interp_element_place(k.where, &line), t->file) && line == t->line);
        assert(from == (was[list][order[i]] ? was[list][order[i]] : 0x7fff));
        now[order[i]] = order[i] * 100 + tick;
    }
    memcpy(was[list], now, sizeof now);
}
#define SCENE(list, ...) scene(list, (const int[]){__VA_ARGS__}, sizeof((const int[]){__VA_ARGS__}) / sizeof(int))

/* The same rule against passes nobody wrote down: every pass a random choice
 * of the elements that can be told apart, in a random order, with up to two
 * of the undeclared place among them. Any element may appear, go or change
 * place between two passes; scene() holds each to its own number. */
static unsigned random_passes, random_changed;
static void random_scenes(int list, unsigned seed, unsigned passes) {
    static const int sure[] = {1, 2, 3, 4, 5, 6, 10};
    int before[9] = {0}, order[9] = {0};
    unsigned was_n = 0, state = seed;
#define RANDOM(n) ((state = state * 1664525u + 1013904223u) >> 16) % (n)
    scene(list, order, 0); /* nothing of the pass before is left */
    for (unsigned done = 0; done < passes; done++) {
        unsigned n = 0;
        for (unsigned i = 0; i < sizeof sure / sizeof *sure; i++)
            if (RANDOM(4)) order[n++] = sure[i];
        for (unsigned extra = RANDOM(3); extra; extra--) order[n++] = 9;
        for (unsigned i = n; i > 1; i--) {
            unsigned j = RANDOM(i);
            int t = order[i - 1];
            order[i - 1] = order[j];
            order[j] = t;
        }
        scene(list, order, n);
        random_passes++;
        if (n != was_n || memcmp(order, before, n * sizeof *order)) random_changed++;
        memcpy(before, order, sizeof order);
        was_n = n;
    }
#undef RANDOM
}
static void random_order(void) {
    for (unsigned seed = 1; seed <= 8; seed++)
        for (int list = 0; list < 2; list++) random_scenes(list, seed, 400);
    assert(random_passes == 6400 && random_changed > 6000);
    printf("random order: %u passes, %u unlike the pass before\n", random_passes, random_changed);
}

static void queue_shadow(unsigned index, const void *actor, short x) {
    short rec[6] = {x, 0, 40, 0x123, 0x4010, 7};
    memcpy(shade[index], rec, 12);
    pc_hook_key_shadow(index, shade[index], actor);
}

static unsigned taken;
static void take(const void *owner, unsigned char *p, short x) {
    pc_hook_key_step(owner);
    pc_keys_part("take.c", 1, 0);
    sprite(p, x, 2, 3, 5, 1);
    pc_hook_key_prim(taken++, p);
    pc_hook_key_step(0);
}

/* N11. Both real triggers emit only part zero. Exercise the very same inline
 * writer with two parts so swapping them cannot hide behind queue order. */
static void overlay_order(unsigned seed) {
    int from, last[2] = {0, 0};
    pc_interp_keys_enable(true);
    pc_hook_key_take(a, 0);
    pc_hook_key_take(b, 0);
    for (int n = 0; n < 256; n++) {
        pass();
        seed = seed * 1664525u + 1013904223u;
        unsigned flip = seed >> 31;
        int change = n % 13 == 5, reuse = n % 17 == 9;
        if (change) Game_stage[0] ^= 9; /* even after the frame boundary */
        if (reuse) {
            pc_hook_key_free(a);
            pc_hook_key_take(a, 0);
        }
        pc_hook_key_step(b); /* never borrow the enclosing actor */
        for (unsigned i = 0; i < 2; i++) {
            unsigned part = flip ^ i;
            sprite(prims[i], (short)(n + 1000 * part), 2, 3, 32, 1);
            pc_hook_overlay_sprite(a, i, prims[i], part);
        }
        pc_hook_key_step(0);
        for (unsigned i = 0; i < 2; i++) {
            unsigned part = flip ^ i;
            PcInterpKey k = drawn(PC_KEY_SPRITE, i, prims[i], &from);
            assert(k.object == a && k.part == part && k.generation && k.where);
            if (n && !change && !reuse) assert(from == last[part]);
            else assert(from == 0x7fff);
            last[part] = n + 1000 * part;
        }
    }
    pass();
    pc_hook_key_step(b);
    pc_hook_overlay_sprite(loose, 0, prims[0], 0);
    assert(!drawn(PC_KEY_SPRITE, 0, prims[0], &from).object);
    assert(pc_interp_element_counts(PC_KEY_SPRITE).without[PC_ELEMENT_UNKNOWN_OWNER] == 1);
    pc_hook_key_step(0);
}

static void air_joints(void) {
    static unsigned char obj[0x3c0] = {1, 0x40, 7};
    int matrix[8] = {0};
    pc_interp_keys_enable(true);
    pc_hook_key_take(obj, 0);
    for (int n = 0; n < 3; ++n) {
        pass();
        Game_stage[0] = n == 2 ? 0 : 0x17;
        for (unsigned j = 0; j < 2; ++j) {
            unsigned i = j ^ (n & 1);
            matrix[5] = 100 * n + i;
            pc_hook_key_draw(2, obj, i, 3, 0, matrix);
            const PcInterpKey *k = pc_interp_key_current();
            assert(k && k->site == PC_KEY_AIR && k->part == i && k->object == obj);
            const PcInterpTransform *old = pc_interp_key_previous(k, NULL);
            assert(n == 1 ? old && old->tr[0] == (int)i : !old);
            pc_hook_key_end();
        }
    }
}

int main(void) {
    int from;
    PcInterpKey k;
    PcInterpKeyCounts parts;
    PcInterpElementCounts c;
    const char *why;

    /* Off: no hook does anything. */
    pc_hook_overlay_sprite(a, 0, prims[0], 0);
    take(a, prims[0], 10);
    pc_hook_key_element(PC_KEY_SPRITE, 0, prims[0]);
    assert(!pc_interp_key_current() && !pc_interp_element_counts(PC_KEY_SPRITE).drawn);

#ifdef ORDER_RANDOM_ONLY
    /* The random passes alone (their planted fault must be seen by them). */
    pc_interp_keys_enable(true);
    pc_hook_key_take(a, 0x88);
    pc_hook_key_take(b, 0x88);
    random_order();
    if (random_passes) return 0;
#endif
    overlay_order(0x8123);
    overlay_order(0xdecafbad);
    air_joints();
    pc_interp_keys_enable(true);
    pc_hook_key_take(a, 0x88);
    pc_hook_key_take(b, 0x88);

    /* The order of a pass decides nothing. For sprites and for shadows at a
     * position: an owner's first element goes, one in the middle goes, two
     * change places, one comes in front, another owner's stand between. */
    for (int list = 0; list < 2; list++) {
        SCENE(list, 1, 2, 3, 4);
        SCENE(list, 2, 3, 4);          /* the first removed */
        SCENE(list, 1, 2, 3, 4);
        SCENE(list, 1, 2, 4);          /* one in the middle removed */
        SCENE(list, 1, 2, 3, 4);
        SCENE(list, 1, 3, 2, 4);       /* two swapped */
        SCENE(list, 5, 1, 3, 2, 4);    /* one added in front */
        SCENE(list, 6, 5, 1, 10, 3, 2, 4);
        SCENE(list, 4, 10, 6);
        /* Two elements one place queues under one number cannot be told
         * apart: neither has a key, and the one left alone a pass later has
         * none either. The other places keep theirs. */
        SCENE(list, 1, 7, 8, 2);
        SCENE(list, 1, 7, 2);
        SCENE(list, 8, 1);
        /* A place that declares nothing. */
        SCENE(list, 9, 1, 9);
        SCENE(list, 9, 1);
    }
    assert(pc_interp_element_many() == 1);
    for (int list = 0; list < 2; list++) {
        c = pc_interp_element_counts(list ? PC_KEY_SHADOW : PC_KEY_SPRITE);
        assert(c.drawn == shown[list] && c.without[PC_ELEMENT_AMBIGUOUS] == 4 && c.without[PC_ELEMENT_NO_IDENTITY] == 3);
        assert(c.joined + c.fresh + 7 == c.drawn && c.joined == 33 && c.fresh == 11);
    }

    /* A declaration is for the next call only: a place whose queue is full
     * queues nothing, and its number does not wait for the next place. */
    pass();
    pc_hook_key_step(a);
    Effect_sprite_queue_count[1] = 1; /* 0x100: full */
    pc_keys_part("body.c", 926, 0);
    Effect_sprite_queue_count[1] = 0;
    queue_shadow(0, 0, 100); /* at a position, undeclared */
    pc_keys_part("body.c", 926, 0);
    pc_hook_key_step(0); /* the step ended before any call */
    pc_hook_key_step(a);
    queue_shadow(1, 0, 101);
    pc_keys_part("body.c", 926, 0);
    queue_shadow(2, a, 102); /* the record's shadow uses none */
    queue_shadow(3, 0, 103); /* and leaves none behind */
    pc_hook_key_step(0);
    for (unsigned i = 0; i < 4; i++) {
        k = drawn(PC_KEY_SHADOW, i, shade[i], &from);
        assert(i == 2 ? k.object == a && !k.where : !k.object);
    }

    /* Pass: no owner is being stepped; an entry appended without the
     * allocator (its packet is not the one recorded, or nothing recorded);
     * an owner that no allocator hook saw. None gets a key. */
    c = pc_interp_element_counts(PC_KEY_SPRITE);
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
    PcInterpElementCounts d = pc_interp_element_counts(PC_KEY_SPRITE);
    assert(d.drawn == c.drawn + 5 && d.without[PC_ELEMENT_NO_STEP_OWNER] == 1 && d.without[PC_ELEMENT_NO_RECORD] == 3 &&
           d.without[PC_ELEMENT_UNKNOWN_OWNER] == 1 && d.joined == c.joined && d.fresh == c.fresh);

    /* A record of the pass before is not believed, even for the same packet. */
    pass();
    k = drawn(PC_KEY_SPRITE, 1, prims[1], &from);
    assert(!k.object);

    /* A line and a square are kinds of their own, and each kind has its
     * switch: with it off the element is counted and has no key; with every
     * switch on (ALL_KINDS: the test's second build) the same owner, place and
     * number do not join a sprite, and a line keeps both ends. */
    assert(pc_interp_element_kind(PC_KEY_SPRITE, &why) && !why && pc_interp_element_kind(PC_KEY_SHADOW, NULL) &&
           pc_interp_element_kind(PC_KEY_BILLBOARD, NULL) && pc_interp_element_kind(PC_KEY_STAGE, NULL));
    assert(!pc_interp_element_kind(PC_KEY_PLACED, &why) && why && !pc_interp_element_kind(PC_KEY_SITES, &why) && why);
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
#ifdef ALL_KINDS
    assert(pc_interp_element_kind(PC_KEY_LINE, &why) && !why && pc_interp_element_kind(PC_KEY_SQUARE, &why) && !why);
    assert(k.object == a && k.site == PC_KEY_LINE && from == 0x7fff);
#else
    assert(!pc_interp_element_kind(PC_KEY_LINE, &why) && why && !pc_interp_element_kind(PC_KEY_SQUARE, &why) && why);
    assert(!k.object && pc_interp_element_counts(PC_KEY_LINE).without[PC_ELEMENT_KIND_WITHHELD] == 1);
#endif
    pass();
    taken = 0;
    take(a, prims[2], 52);
    prims[2][7] = 0;
    memcpy(prims[2], end, 4);
    memcpy(prims[2] + 18, &endz, 2);
    pc_hook_key_element(PC_KEY_SPRITE, 0, prims[2]);
    const PcInterpTransform *old = pc_interp_key_previous(pc_interp_key_current(), NULL);
#ifdef ALL_KINDS
    assert(old && old->tr[0] == 70 && old->tr[1] == 71 && old->tr[2] == 72);
#else
    assert(!old && !pc_interp_key_current());
#endif
    pc_hook_key_end();
    pass();
    taken = 0;
    take(a, prims[3], 53);
    k = drawn(PC_KEY_SQUARE, 0, prims[3], &from);
#ifdef ALL_KINDS
    assert(k.object == a && k.site == PC_KEY_SQUARE && from == 0x7fff);
#else
    assert(!k.object && pc_interp_element_counts(PC_KEY_SQUARE).without[PC_ELEMENT_KIND_WITHHELD] == 1 &&
           pc_interp_element_counts(PC_KEY_LINE).without[PC_ELEMENT_KIND_WITHHELD] == 2);
#endif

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

    /* The shadow of a record: the record tells it apart, whatever its queue
     * place and whatever place of the code queued it. */
    c = pc_interp_element_counts(PC_KEY_SHADOW);
    pass();
    queue_shadow(0, a, 100);
    queue_shadow(1, b, 200);
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(k.object == a && k.site == PC_KEY_SHADOW && !k.where && from == 0x7fff);
    k = drawn(PC_KEY_SHADOW, 1, shade[1], &from);
    assert(k.object == b);
    pass();
    queue_shadow(0, b, 201);
    queue_shadow(1, a, 101);
    pc_hook_key_step(b);
    pc_keys_part("body.c", 926, 0);
    queue_shadow(2, 0, 300); /* at a position, for the actor being stepped: not the record's shadow */
    pc_hook_key_step(0);
    pc_keys_part("body.c", 926, 0);
    queue_shadow(3, 0, 400); /* at a position, nobody stepped */
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(k.object == b && k.part == 0 && from == 200);
    pc_hook_key_element(PC_KEY_SHADOW, 1, shade[1]);
    old = pc_interp_key_previous(pc_interp_key_current(), NULL);
    assert(pc_interp_key_current()->object == a && old && old->tr[0] == 0x4010 && old->tr[1] == 0x123 && old->tr[2] == 7);
    k = drawn(PC_KEY_SHADOW, 2, shade[2], &from);
    assert(k.object == b && k.where && from == 0x7fff);
    k = drawn(PC_KEY_SHADOW, 3, shade[3], &from);
    assert(!k.object);
    /* The record was rewritten after it was queued: not the queued shadow. */
    pass();
    queue_shadow(0, a, 102);
    shade[0][0] ^= 1;
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(!k.object);
    d = pc_interp_element_counts(PC_KEY_SHADOW);
    assert(d.drawn == c.drawn + 7 && d.joined == c.joined + 2 && d.fresh == c.fresh + 3 &&
           d.without[PC_ELEMENT_NO_STEP_OWNER] == c.without[PC_ELEMENT_NO_STEP_OWNER] + 1 &&
           d.without[PC_ELEMENT_NO_RECORD] == c.without[PC_ELEMENT_NO_RECORD] + 1);
    /* Two shadows of one record in a pass: neither has a key, nor has the
     * record's one shadow of the next pass; b's is untouched. A new owner of
     * the slot starts clean. */
    pass();
    queue_shadow(0, a, 110);
    queue_shadow(1, b, 210);
    pass();
    queue_shadow(0, a, 111);
    queue_shadow(1, b, 211);
    queue_shadow(2, a, 112);
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(!k.object);
    k = drawn(PC_KEY_SHADOW, 1, shade[1], &from);
    assert(k.object == b);
    k = drawn(PC_KEY_SHADOW, 2, shade[2], &from);
    assert(!k.object);
    pass();
    queue_shadow(0, a, 113);
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(!k.object && pc_interp_element_counts(PC_KEY_SHADOW).without[PC_ELEMENT_AMBIGUOUS] == d.without[PC_ELEMENT_AMBIGUOUS] + 3);
    pc_hook_key_free(a);
    pc_hook_key_take(a, 0x88);
    pass();
    queue_shadow(0, a, 114);
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(k.object == a && from == 0x7fff);
    /* An owner freed after it queued its shadow and before the drawer ran:
     * the shadow is still the one the game queued for it, and joins. */
    pass();
    queue_shadow(0, a, 115);
    pc_hook_key_free(a);
    k = drawn(PC_KEY_SHADOW, 0, shade[0], &from);
    assert(k.object == a && from == 114);
    pc_hook_key_take(a, 0x88);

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
    /* One model drawn twice in a pass is not numbered: the second draw has
     * no key, and the pass after cannot join the first (it might be either). */
    pass();
    pc_hook_key_model(PC_KEY_BILLBOARD, a + 0x88, 0, 0, 0x55, centre, point);
    assert(pc_interp_key_current());
    pc_hook_key_end();
    pass();
    pc_hook_key_model(PC_KEY_BILLBOARD, a + 0x88, 0, 0, 0x55, centre, point);
    assert(pc_interp_key_current() && pc_interp_key_previous(pc_interp_key_current(), NULL));
    pc_hook_key_end();
    pc_hook_key_model(PC_KEY_BILLBOARD, a + 0x88, 0, 0, 0x55, centre, point);
    assert(!pc_interp_key_current());
    pass();
    pc_hook_key_model(PC_KEY_BILLBOARD, a + 0x88, 0, 0, 0x55, centre, point);
    assert(pc_interp_key_current() && !pc_interp_key_previous(pc_interp_key_current(), NULL));
    pc_hook_key_end();
    c = pc_interp_element_counts(PC_KEY_BILLBOARD);
    assert(c.drawn == 7 && c.joined == 2 && c.fresh == 4 && c.without[PC_ELEMENT_AMBIGUOUS] == 1);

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
    assert(!strcmp(pc_interp_element_reason(PC_ELEMENT_NO_RECORD), "no_record") &&
           !strcmp(pc_interp_element_reason(PC_ELEMENT_KIND_WITHHELD), "kind_withheld"));
#ifndef ORDER_RANDOM_ONLY
    random_order();
#endif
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
 * What tells an element from its owner's others is never a count here either:
 * it is the name and part number the instrumented game gives before the call
 * that queues it (audit_part: tests/interp_elements_game.py PARTS, written
 * from the game's code by hand, not from the store's hook lines), or the
 * record whose shadow it is. An element without either must have no key.
 * An owner's end is read from the game's record: every free clears the
 * record's first byte, so an actor that queues after its own free in the same
 * step has no life left to key (unknown_owner). */

enum { N9_SITES = 12, N9_MAX = 4096, N9_NAMES = 64 };
/* The observer's own list of the kinds that may carry keys (the store has its switches). */
static const unsigned char keyed9[N9_SITES] = {[PC_KEY_BILLBOARD] = 1, [PC_KEY_STAGE] = 1, [PC_KEY_SPRITE] = 1,
                                               [PC_KEY_LINE] = 0, [PC_KEY_SQUARE] = 0, [PC_KEY_SHADOW] = 1};
typedef struct {
    unsigned site, spawn, name, part, kind, model, mesh, twice, invalid;
    short at[3];
    int data[3];
    PcInterpKey actual;
} Elem;
typedef struct {
    const unsigned char *prim, *base;
    unsigned spawn, name, part, kind, none, x, z, pass;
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
/* The names audit_part gave (a name's number is its index plus one), which of them queued one name and part twice in a
 * pass, the key place the store showed for each, and per birth the life whose record had two shadows in a pass. */
static const char *names_given9[N9_NAMES];
static unsigned char name_many9[N9_NAMES + 1];
static unsigned name_where9[N9_NAMES + 1], name_of_where9[257];
static unsigned given9, part9, many9, twice_spawn9[256];
/* Scenes the wrong-neighbour fault needs, from the observer's own lists: an owner's named element of the pass before is
 * gone while another of its named elements, queued after it then, is still drawn (first_gone); wrong pairs seen. */
static unsigned first_gone9, wrong_pairs9, named_keyed9;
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

/* A device of the game run's dropped scene (tests/interp_elements_game.py, DROP): in a binary built with
 * N9_DROP_FIRST the st05 landing actor's body shadow is left out on every odd pass, so that an owner's first element
 * goes while its later ones stay. In every other binary the game queues what it queues. */
int audit_drop(void) {
#ifdef N9_DROP_FIRST
    return tick & 1;
#else
    return 0;
#endif
}

void audit_step(const void *actor) {
    walker9 = actor;
    given9 = 0;
}

/* Before a call that queues a sprite, a line or a shadow at a position: the
 * name of the place and the game's number of the part. As in the game, a
 * writer whose queue is full queues nothing and the name must not wait. */
void audit_part(const char *name, int part) {
    uint32_t sprites, shades;
    memcpy(&sprites, Effect_sprite_queue_count, 4);
    memcpy(&shades, Shadow_queue_count, 4);
    given9 = 0;
    if (sprites >= 0x100 || shades >= 0x40) return;
    part9 = (unsigned)part;
    for (unsigned i = 0; i < N9_NAMES; i++) {
        if (!names_given9[i]) names_given9[i] = name;
        if (!strcmp(names_given9[i], name)) {
            given9 = i + 1;
            return;
        }
    }
    assert(!"more names than N9_NAMES");
}

static Birth *born9(const unsigned char *base) {
    for (unsigned i = 0; base && i < 256 && births[i].base; i++)
        if (births[i].base == base) return &births[i];
    return NULL;
}

/* `named`: the element needs the name of its place (a sprite, a line, a
 * shadow at a position); a record's shadow is told apart by the record. */
static void own9(Queued *q, Queued *list, unsigned n, const unsigned char *owner, int named) {
    Birth *birth = born9(owner);
    unsigned name = named ? given9 : 0, part = named ? part9 : 0;
    given9 = 0;
    *q = (Queued){.none = !owner ? PC_ELEMENT_NO_STEP_OWNER : !birth || !owner[0] ? PC_ELEMENT_UNKNOWN_OWNER : 0, .pass = tick};
    if (owner && birth && !owner[0]) ended9++;
    if (q->none) return;
    q->base = owner;
    q->spawn = birth->spawn;
    q->kind = owner[2];
    if (named && !name) {
        q->none = PC_ELEMENT_NO_IDENTITY;
        return;
    }
    q->name = name;
    q->part = part;
    for (unsigned i = 0; i < n; i++) {
        if (&list[i] == q || list[i].pass != tick || list[i].none || list[i].spawn != q->spawn || list[i].name != name ||
            list[i].part != part) continue;
        if (name) {
            many9 += !name_many9[name];
            name_many9[name] = 1;
        } else {
            twice_spawn9[birth - births] = q->spawn;
        }
    }
}

/* The two allocators, at their returns. */
void audit_prim(const void *prim) {
    if (taken_tick9 != tick) ntaken9 = 0;
    taken_tick9 = tick;
    assert(ntaken9 < 1024);
    Queued *q = &taken9[ntaken9];
    own9(q, taken9, ntaken9, walker9, 1);
    q->prim = prim;
    ntaken9++;
}

/* The three shadow writers, beside their count's increment, with the game's
 * own queue place. `xz` is the source of the record's x and z: the actor's
 * position or the caller's. */
void audit_shadow(unsigned index, const unsigned char *actor, const unsigned char *xz, unsigned z_offset) {
    assert(index < 64);
    Queued *q = &shade9[index];
    own9(q, shade9, 64, actor ? actor : walker9, !actor);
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

static void element9(unsigned site, const Queued *q0, unsigned model, unsigned mesh,
                     const short *at, const int *data) {
    Queued copy = *q0, *q = &copy;
    unsigned f = tick % 2;
    int queued = site == PC_KEY_SPRITE || site == PC_KEY_LINE || site == PC_KEY_SQUARE || site == PC_KEY_SHADOW;
    /* Why this element must have no key, in the store's order of reasons, from the observer's own lists. */
    if (!q->none && queued) {
        Birth *owner = born9(q->base);
        if (q->name ? name_many9[q->name] : owner && twice_spawn9[owner - births] == q->spawn) q->none = PC_ELEMENT_AMBIGUOUS;
    }
    if (!q->none && !keyed9[site]) q->none = PC_ELEMENT_KIND_WITHHELD;
    if (!q->none)
        for (unsigned i = 0; i < count9[f]; i++) {
            Elem *e = &drawn9[f][i];
            if (e->site == site && e->spawn == q->spawn && e->name == q->name && e->part == q->part && e->kind == q->kind &&
                e->model == model && e->mesh == mesh) {
                e->twice = 1; /* the same thing drawn again in the pass: neither is told from the other */
                q->none = PC_ELEMENT_AMBIGUOUS;
            }
        }
    /* The place is judged at every draw, as the N8 observer does and as the
     * store's own area check does: a change found here cuts this pass. */
    location();
    const PcInterpKey *k = pc_interp_key_current();
    PcInterpElementCounts *c = &seen9[site];
    c->drawn++;
    {
        /* Context of a mismatch line only: never an input of the verdict. */
        PcInterpElementCounts sc = pc_interp_element_counts(site);
        snprintf(where9, sizeof where9, "site=%s owner=%02x/%02x live=%u spawn=%u name=%s part=%u expect_none=%u key=%d reason=%u "
                 "store(drawn=%llu none=%llu/%llu/%llu/%llu) seen(drawn=%llu none=%llu/%llu/%llu/%llu)", names9[site],
                 q->base ? q->base[1] : 0u, q->kind, q->base ? q->base[0] : 0u, q->spawn,
                 q->name ? names_given9[q->name - 1] : "-", q->part, q->none, !!k, reason,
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
    assert(count9[f] < N9_MAX);
    Elem *a = &drawn9[f][count9[f]];
    *a = (Elem){.site=site, .spawn=q->spawn, .name=q->name, .part=q->part, .kind=q->kind, .model=model, .mesh=mesh, .actual=*k};
    /* The store's place of the key and the observer's name stand for each other, one to one. */
    VERIFY9(!k->where == !q->name && k->where <= 256);
    if (q->name && k->where && k->where <= 256) {
        if (!name_where9[q->name] && !name_of_where9[k->where]) {
            name_where9[q->name] = k->where;
            name_of_where9[k->where] = q->name;
        }
        VERIFY9(name_where9[q->name] == k->where && name_of_where9[k->where] == q->name);
        named_keyed9++;
    }
    memcpy(a->at, at, sizeof a->at);
    memcpy(a->data, data, sizeof a->data);
    /* The scenes the planted faults need, counted from this pass's own keyed
     * elements: a shadow beside another owner's shadow, a keyed queue element
     * (sprite, line, square), and one beside another queue element. */
    queued = site == PC_KEY_SPRITE || site == PC_KEY_LINE || site == PC_KEY_SQUARE;
    unsigned others = 0, beside = 0;
    for (unsigned i = 0; i < count9[f]; i++) {
        const Elem *e = &drawn9[f][i];
        beside += e->site == PC_KEY_SPRITE || e->site == PC_KEY_LINE || e->site == PC_KEY_SQUARE;
        if (e->site == site && e->spawn != a->spawn) others = 1;
    }
    if (site == PC_KEY_SHADOW) shadow_pairs9 += others;
    if (queued) {
        queue_keyed9++;
        queue_pairs9 += beside != 0;
        if (beside + 1 > queue_most9) queue_most9 = beside + 1;
    }
    count9[f]++;
    VERIFY9(k->object == q->base && k->site == site && k->kind == q->kind && k->part == q->part &&
            k->model == model && k->mesh == mesh && k->draw == 0);
    PcInterpPoint origin;
    const PcInterpTransform *old = pc_interp_key_previous(k, &origin);
    int hit = 0, blocked = reason != NONE;
    for (unsigned i = 0; i < count9[1-f]; i++) {
        const Elem *b = &drawn9[1-f][i];
        int expected = b->site == site && b->spawn == a->spawn && b->name == a->name && b->part == a->part &&
                       b->kind == a->kind && b->model == model && b->mesh == mesh;
        int same = b->actual.object == k->object && b->actual.generation == k->generation && b->actual.site == k->site &&
                   b->actual.kind == k->kind && b->actual.part == k->part && b->actual.model == k->model &&
                   b->actual.mesh == k->mesh && b->actual.draw == k->draw && b->actual.where == k->where;
        if (same && !expected && ++wrong_pairs9 <= 8)
            fprintf(stderr, "N9 wrong pair pass=%u %s: the key of %s part %u is the key %s part %u had a pass before\n", tick,
                    names9[site], a->name ? names_given9[a->name - 1] : "-", a->part,
                    b->name ? names_given9[b->name - 1] : "-", b->part);
        VERIFY9(expected == same);
        /* A slot's later owner never has its earlier owner's generation. */
        if (b->actual.object == k->object)
            VERIFY9((b->spawn == a->spawn) == (b->actual.generation == k->generation));
        if (!expected) continue;
        if (b->invalid || b->twice) blocked = 1;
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
               p[1] < 32 ? p[1] & 0xf0 : p[1] & 0xe0, q->kind, pairs9, tick, q->part,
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

/* The inline sprites require f0D == 4 && f03 != 0, absent from shipped spawn rows. */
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
            q = (Queued){.base=p, .spawn=births[i].spawn, .part=part, .kind=p[2]};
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
    /* Called with the new pass's number: drawn9[1 - tick % 2] is the pass that just ended, drawn9[tick % 2] the one before. */
    unsigned f = 1 - tick % 2;
    for (unsigned i = 0; i < count9[1 - f]; i++) {
        const Elem *gone = &drawn9[1 - f][i];
        int here = 0, later = 0;
        if (!gone->name) continue;
        for (unsigned j = 0; j < count9[f]; j++) {
            const Elem *e = &drawn9[f][j];
            here |= e->site == gone->site && e->spawn == gone->spawn && e->name == gone->name && e->part == gone->part;
        }
        for (unsigned j = i + 1; !here && j < count9[1 - f]; j++) {
            const Elem *after = &drawn9[1 - f][j];
            if (after->site != gone->site || after->spawn != gone->spawn || !after->name) continue;
            for (unsigned n = 0; n < count9[f]; n++) {
                const Elem *e = &drawn9[f][n];
                later |= e->site == after->site && e->spawn == after->spawn && e->name == after->name && e->part == after->part;
            }
        }
        first_gone9 += later;
    }
    count9[tick % 2] = 0;
    walker9 = NULL;
    given9 = 0;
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
    VERIFY9(pc_interp_element_many() == many9);
    for (unsigned site = PC_KEY_BILLBOARD; site < N9_SITES; site++)
        for (unsigned group = 0; group < 256; group++)
            for (unsigned kind = 0; kind < 256; kind++)
                if (still9[site][group][kind])
                    printf("still9 %s %02x/%02x %u\n", names9[site], group, kind, still9[site][group][kind]);
    for (unsigned i = 0; i < N9_NAMES && names_given9[i]; i++)
        printf("name9 %u many=%u where=%u %s\n", i + 1, name_many9[i + 1], name_where9[i + 1], names_given9[i]);
    printf("N9 frames=%u pairs=%u retakes=%u ended=%u shadow_pairs=%u queue_keyed=%u queue_pairs=%u queue_most=%u "
           "shadow_stale=%u shadow_changed=%u queue_unrecorded=%u named_keyed=%u first_gone=%u many=%u wrong_pairs=%u failures=%u\n",
           tick, pairs9, retakes9, ended9, shadow_pairs9, queue_keyed9, queue_pairs9, queue_most9, shadow_stale9, shadow_changed9,
           queue_unrecorded9, named_keyed9, first_gone9, many9, wrong_pairs9, failures9);
    fflush(stdout);
    if (failures9) _Exit(2);
}
__attribute__((constructor)) static void observe9(void) {
    if (atexit(audit9_done)) abort();
}
#endif
