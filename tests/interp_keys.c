#ifndef N8_AUDIT
#include "keys.h"
#endif

enum { NONE, CUT, AREA, LOAD, NEW, ABSENT, MODEL, KIND, DRAW, REASONS };
typedef struct {
    unsigned spawn, site, part, mesh, model, kind, draw;
    short xyz[3], pos[3];
    unsigned char matrix[32];
    PcInterpKey actual;
    unsigned invalid, scale;
} Seen;
/* Compare the identity prefix independently of the full lookup. Prefer
 * an exact mesh and kind with a different occurrence over unrelated meshes. */
static unsigned difference(const Seen *a, const Seen *b) {
    if (a->spawn != b->spawn || a->site != b->site || a->part != b->part) return ABSENT;
    if (a->model != b->model || a->mesh != b->mesh) return MODEL;
    if (a->kind != b->kind) return KIND;
    if (a->draw != b->draw) return DRAW;
    return NONE;
}

static unsigned missing_part(const Seen *a, const Seen *previous, unsigned count) {
    unsigned why = ABSENT;
    for (unsigned i = 0; i < count; i++) {
        unsigned diff = difference(a, &previous[i]);
        if (diff == NONE) return NONE;
        if (diff > why) why = diff;
    }
    return why;
}

#ifndef N8_AUDIT
#include "pc_hooks.h"
#include <assert.h>
#include <string.h>

_Alignas(4) unsigned char D_8009F108[16 * 0x3C0];
unsigned Pool_class20_in_use;
unsigned char *Pool_take_class20_actor(void);
_Alignas(4) unsigned char Pool_class40_records[4 * 0x5A4];
unsigned Pool_class40_in_use, Pool_class40_pending, Pool_class20_pending;
unsigned Pool_class60_in_use, Pool_class60_pending, Pool_child_effect_in_use, Pool_child_effect_pending;
int Pool_class80_in_use[2], Pool_class80_pending[2];
unsigned Pool_class80_in_use_high, Pool_class80_pending_high;
unsigned Pool_classC0_in_use, Pool_classC0_pending, Pool_classE0_in_use, Pool_classE0_pending;
unsigned char *Pool_take_class40_actor(void);
void Pool_defer_class40_free(unsigned char *);
void Pool_flush_pending_frees(void);
signed char Game_stage[1], D_800C1B61[1], Effect_sprite_queue_count[4], Shadow_queue_count[4];
static unsigned char player[2 * 0x5F4], actor[0x600], mat[32];

static PcInterpKey draw(unsigned mesh) {
    pc_hook_key_draw(PC_KEY_JOINT, actor, 0, mesh, 0, mat);
    assert(pc_interp_key_current());
    PcInterpKey k = *pc_interp_key_current();
    pc_hook_key_end();
    assert(!pc_interp_key_current());
    return k;
}

/* Script a crowded pool. Identical kind, mesh, address and part on every
 * pass. Only the generation can keep the retaken actors apart. */
static void churn(void) {
    PcInterpKey last[4];
    unsigned retakes = 0;
    for (unsigned pass = 0; pass < 33; pass++) {
        pc_hook_key_frame(0);
        if (pass) {
            for (unsigned i = 0; i < 4; i++)
                Pool_defer_class40_free(Pool_class40_records + i * 0x5A4);
            assert(Pool_class40_pending == 0xf0000000u);
            Pool_flush_pending_frees();
            assert(!Pool_class40_in_use && !Pool_class40_pending);
        }
        for (unsigned i = 0; i < 4; i++) {
            unsigned char *p = Pool_take_class40_actor();
            assert(p == Pool_class40_records + i * 0x5A4);
            p[2] = 5;
            pc_hook_key_draw(PC_KEY_JOINT, p, 0, 1, 0, mat);
            PcInterpKey k = *pc_interp_key_current();
            if (pass) {
                assert(pc_interp_key_previous(&last[i], NULL));
                assert(k.generation != last[i].generation && !pc_interp_key_previous(&k, NULL));
                retakes++;
            }
            last[i] = k;
            pc_hook_key_end();
        }
        assert(Pool_class40_in_use == 0xf0000000u);
    }
    assert(retakes == 128);
}

int main(void) {
    Seen sample = {.spawn=2, .site=3, .part=1}, before[2] = {sample, sample};
    before[0].site++;
    before[1].draw++;
    assert(missing_part(&sample, before, 2) == DRAW);
    before[1].draw--;
    assert(missing_part(&sample, before, 2) == NONE);
    before[1].model++;
    assert(missing_part(&sample, before, 2) == MODEL);
    before[1].spawn++;
    assert(missing_part(&sample, before, 2) == ABSENT);
    int calls = 0;
    pc_hook_key_take(actor, ++calls);
    pc_hook_key_draw(1, actor, 0, 0, ++calls, mat);
    assert(!calls && !pc_interp_key_counts().draws);
    pc_interp_keys_enable(true);
    churn();
    pc_interp_keys_enable(true);
    pc_hook_key_reset(1, player);
    for (unsigned i = 0; i < 16; ++i) assert(Pool_take_class20_actor() == D_8009F108 + i * 0x3C0);
    pc_hook_key_draw(3, D_8009F108, 0, 0, 0, mat);
    uint64_t first = pc_interp_key_current()->generation;
    assert(!Pool_take_class20_actor());
    pc_hook_key_draw(3, D_8009F108, 0, 0, 0, mat);
    assert(pc_interp_key_current()->generation == first);
    pc_hook_key_take(actor, 0);
    actor[0x180] = 9;
    mat[20] = 23;
    PcInterpKey a = draw(1);
    mat[20] = 7;
    PcInterpKey b = draw(1);
    assert(!a.draw && b.draw == 1);
    pc_hook_key_frame(0);
    PcInterpPoint origin;
    assert(pc_interp_key_previous(&a, &origin)->tr[0] == 23 && origin.x == 9);
    assert(pc_interp_key_previous(&b, NULL)->tr[0] == 7);
    PcInterpKey paused = draw(1);
    assert(pc_interp_key_previous(&paused, NULL));
    PcInterpKey swapped = draw(2);
    assert(!pc_interp_key_previous(&swapped, NULL));
    actor[0x88]++;
    swapped = draw(1);
    assert(!pc_interp_key_previous(&swapped, NULL));
    actor[0x88]--;
    pc_hook_key_free(actor);
    pc_hook_key_draw(3, actor, 0, 1, 0, mat);
    assert(!pc_interp_key_current());
    pc_hook_key_take(actor, 0);
    b = draw(1);
    assert(a.generation != b.generation && !pc_interp_key_previous(&b, NULL));
    pc_hook_key_draw(1, player, 0, 0, 42, mat);
    pc_hook_key_frame(0);
    pc_hook_key_draw(1, player, 0, 0, 43, mat);
    assert(pc_interp_key_current() && !pc_interp_key_previous(pc_interp_key_current(), NULL));
    assert(pc_interp_key_previous(&b, NULL));
    pc_hook_key_frame(0);
    a = draw(1);
    assert(!pc_interp_key_previous(&a, NULL));
    for (int i = 0; i < 5; i++) {
        pc_hook_key_frame(0);
        assert(pc_interp_key_previous(&a, NULL));
        if (i == 0) pc_hook_key_cut();
        if (i == 1) D_800C1B61[0]++;
        if (i == 2) Game_stage[0]++;
        if (i == 3) pc_hook_key_frame(1);
        if (i == 4) {
            pc_hook_key_reset(1, player);
            pc_hook_key_take(actor, 0);
        }
        b = draw(1);
        assert(!pc_interp_key_previous(&a, NULL));
        a = b;
    }
    pc_hook_key_draw(5, actor, 0, 0, 0, mat);
    assert(!pc_interp_key_current());
    pc_hook_key_take(actor, 0x88);
    pc_hook_key_draw(4, actor + 0x88, 0, 2, 0, mat);
    assert(pc_interp_key_current()->object == actor);
    pc_hook_key_frame(0);
    pc_hook_key_take(actor, 0);
    for (unsigned i = 0; i < 2048; ++i) (void)draw(i);
    assert(!pc_interp_key_counts().full);
    pc_hook_key_draw(PC_KEY_JOINT, actor, 0, 2048, 0, mat);
    assert(!pc_interp_key_current());
    PcInterpKeyCounts c = pc_interp_key_counts();
    assert(c.full == 1 && c.unknown_owner == 1 && c.unsupported == 1 && c.draws == c.keyed + 3);
}
#else
/* Compiled only into the instrumented replay binary. The expected identity
 * comes from allocator returns, slot ranges and mesh calls in game C. */
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

typedef struct {
    const unsigned char *base;
    unsigned spawn;
    unsigned first_draw, last_draw;
    uint64_t seen, last_generation;
} Birth;
static Birth births[256];
static unsigned tick, issued, samples, failures, matches, last_place;
static unsigned reason, misses[REASONS], retakes, consecutive;
static Seen frames[2][2048];
static unsigned length[2];
typedef struct { unsigned n, ok, pairs, changes; } Stat;
static Stat stats[256][256];
static unsigned sites[6], stages[256], boss;

static void audit_check(int ok, int line) {
    if (!ok && ++failures <= 10)
        fprintf(stderr, "N8 mismatch pass=%u sample=%u line=%d\n", tick, samples, line);
}
#define VERIFY(x) audit_check(!!(x), __LINE__)

void audit_birth(const void *base) {
    for (unsigned i = 0; i < 256; i++)
        if (!births[i].base || births[i].base == base) {
            births[i] = (Birth){.base=base, .spawn=++issued,
                                .last_draw=births[i].last_draw,
                                .last_generation=births[i].last_generation};
            return;
        }
    abort();
}

#ifdef N9_AUDIT
void audit9_invalidate(unsigned why);
void audit9_frame(void);
#endif
static void invalidate(unsigned why) {
    if (why > reason) reason = why;
    for (unsigned i = 0; i < length[tick % 2]; i++) frames[tick % 2][i].invalid = reason;
#ifdef N9_AUDIT
    audit9_invalidate(reason);
#endif
}
void audit_cut(void) { invalidate(CUT); }
/* A store the audit script asked to see (tests/interp_keys_game.py, NOTES). */
void audit_note(const char *label) { printf("note pass=%u %s\n", tick, label); }
static void location(void) {
    unsigned p = (unsigned char)Game_stage[0] * 256u + (unsigned char)D_800C1B61[0];
    if (last_place != p) invalidate(AREA);
    last_place = p;
}
void audit_frame(int load) {
    VERIFY(!pc_interp_key_current());
    length[++tick % 2] = 0;
    reason = NONE;
#ifdef N9_AUDIT
    audit9_frame();
#endif
    location();
    if (load) invalidate(LOAD);
}

static int equal_part(const Seen *a, const Seen *b) {
    return a->spawn == b->spawn && a->site == b->site && a->part == b->part &&
           a->mesh == b->mesh && a->model == b->model && a->kind == b->kind;
}
static int equal_key(PcInterpKey a, PcInterpKey b) {
    return a.object == b.object && a.generation == b.generation && a.kind == b.kind &&
           a.part == b.part && a.site == b.site && a.model == b.model &&
           a.mesh == b.mesh && a.draw == b.draw;
}
void audit_mesh(unsigned site, const unsigned char *rec, unsigned part, unsigned mesh,
                unsigned model, const void *matrix, unsigned scale) {
    location();
    samples++;
    sites[site]++;
    stages[last_place >> 8]++;
    const PcInterpKey *k = pc_interp_key_current();
    Birth *birth = NULL;
    for (unsigned i = 0; i < 256 && births[i].base; i++) {
        const unsigned char *p = births[i].base;
        unsigned id = p[1];
        unsigned offset = site != 4 ? 0 : (id < 32 || (id >= 96 && id < 128)) ? 136 : 20;
        if ((uintptr_t)p + offset == (uintptr_t)rec) {
            birth = &births[i];
            break;
        }
    }
    VERIFY(birth && k);
    if (!birth) return;
    const unsigned char *p = birth->base;
    unsigned group = p[1] < 32 ? p[1] & 0xf0 : p[1] & 0xe0;
    Stat *s = &stats[group][p[2]];
    s->n++;
    if (group == 64 && p[2] == 2 && last_place == 3) boss++;
    if (!k) return;
    s->ok++;
    if (!birth->seen) {
        if (birth->last_draw) {
            VERIFY(k->generation != birth->last_generation && !pc_interp_key_previous(k, NULL));
            retakes++;
            if (birth->last_draw + 1 == tick) consecutive++;
            printf("retake pass=%u last=%u slot=%02x kind=%02x site=%u spawn=%u gen=%llu\n",
                   tick,birth->last_draw,p[1],p[2],site,birth->spawn,(unsigned long long)k->generation);
        }
        birth->first_draw = tick;
        birth->seen = k->generation;
    }
    birth->last_draw = tick;
    birth->last_generation = k->generation;
    VERIFY(k->generation && birth->seen == k->generation);
    unsigned f = tick % 2;
    assert(length[f] < 2048);
    Seen *a = &frames[f][length[f]];
    *a = (Seen){.spawn=birth->spawn, .site=site, .part=part, .mesh=mesh,
                .model=model, .kind=p[2], .actual=*k, .scale=scale};
    memcpy(a->pos, site == 4 && rec == p+20 ? rec+36 : p+20, 6);
    memcpy(a->matrix, matrix, 32);
    memcpy(a->xyz, rec + (site == 1 ? 936 + mesh*8 : site == 4 ? 36 : 384 + part*8), 6);
    for (unsigned i = 0; i < length[f]; i++)
        if (equal_part(a, &frames[f][i])) a->draw++;
    length[f]++;
    VERIFY(k->object == p && k->site == site && k->kind == p[2] && k->part == part &&
           k->model == model && k->mesh == mesh && k->draw == a->draw);
    PcInterpPoint origin;
    const PcInterpTransform *old = pc_interp_key_previous(k, &origin);
    int hit = 0;
    unsigned why = reason;
    for (unsigned i = 0; i < length[1-f]; i++) {
        Seen *b = &frames[1-f][i];
        int expected = equal_part(a, b) && a->draw == b->draw;
        int actual = equal_key(*k, b->actual);
        VERIFY(expected == actual);
        if (p == b->actual.object) {
            if (b->invalid > why) why = b->invalid;
            VERIFY((birth->spawn == b->spawn) == (k->generation == b->actual.generation));
        }
        if (!expected) continue;
        if (!reason && !b->invalid) {
            /* A refill can bypass both allocator hooks. Check the world
             * step even when the two identity tests agree on a hit. */
            int distance = 0;
            for (int axis = 0; axis < 3; ++axis) {
                int d = abs(a->pos[axis] - b->pos[axis]);
                if (d > distance) distance = d;
            }
            VERIFY(reviewed_root(group, p[2], tick, distance, a->scale != b->scale));
            printf("pair %02x/%02x %u %u %02x %u %u %u %u %u %u %d %d %d %d %d %d %d %d %d %d %d %d\n",
                   group,p[2],matches+1,tick,p[1],part,a->draw,b->spawn,a->spawn,b->scale,a->scale,
                   b->xyz[0],b->xyz[1],b->xyz[2],a->xyz[0],a->xyz[1],a->xyz[2],
                   b->pos[0],b->pos[1],b->pos[2],a->pos[0],a->pos[1],a->pos[2]);
            s->pairs++;
            hit++;
            matches++;
            VERIFY(old && !memcmp(old->r, b->matrix, 18) && !memcmp(old->tr, b->matrix+20, 12)
                   && origin.x == b->xyz[0] && origin.y == b->xyz[1] && origin.z == b->xyz[2]);
        }
    }
    VERIFY(hit == !!old);
    if (!old) {
        if (!why) {
            why = birth->first_draw == tick ? NEW : missing_part(a, frames[1-f], length[1-f]);
            VERIFY(why != NONE);
        }
        misses[why]++;
        if (why == MODEL) s->changes++;
    }
}

#ifdef N8_REFILL
signed char Game_stage[1], D_800C1B61[1], Effect_sprite_queue_count[4], Shadow_queue_count[4];

int main(int argc, char **argv) {
    unsigned char actor[0x5a4] = {1, 0x40, 2}, matrix[32] = {0};
    short step = argc == 2 ? 786 : 96;
    (void)argv;
    pc_interp_keys_enable(true);
    pc_keys_slot(actor, 0, 1);
    audit_birth(actor);
    for (int frame = 0; frame < 2; ++frame) {
        pc_keys_frame(0);
        audit_frame(0);
        if (frame) {
            /* Replace the entire slot without either birth notification.
             * The control moves the original actor to its permitted edge. */
            if (argc == 2) {
                memset(actor, 0, sizeof actor);
                actor[0] = 1;
                actor[1] = 0x40;
                actor[2] = 2;
            }
            memcpy(actor+20, &step, sizeof step);
            memcpy(actor+384, &step, sizeof step);
        }
        pc_keys_draw(3, actor, 0, 0, 0, matrix);
        audit_mesh(3, actor, 0, 0, 0, matrix, 0);
        pc_keys_end();
    }
    assert(issued == 1 && matches == 1);
    printf("refill matches=%u failures=%u\n", matches, failures);
    return failures ? 2 : 0;
}
#else
static void audit_done(void) {
    PcInterpKeyCounts c = pc_interp_key_counts();
    VERIFY(samples == c.draws && samples == c.keyed && matches + c.no_previous == samples);
#ifndef N9_OTHER_ROUTE
    VERIFY(tick == 26659 && stages[0] && stages[2] && stages[3] && boss && matches);
    VERIFY(sites[1] && sites[3] && sites[4]);
#endif
    for (int i = 0; i < 256; i++)
        for (int j = 0; j < 256; j++) {
            Stat s = stats[i][j];
            if (s.n)
                printf("kind %02x/%02x %u/%u pairs=%u changed=%u\n", i,j,s.ok,s.n,s.pairs,s.changes);
        }
#ifndef N9_OTHER_ROUTE
    VERIFY(retakes);
#endif
    Seen probe = {.spawn=1, .site=3}, prior[] = {probe, probe};
    prior[0].part++;
    prior[1].draw++;
    VERIFY(missing_part(&probe, prior, 2) == DRAW);
    prior[1].kind++;
    VERIFY(missing_part(&probe, prior, 2) == KIND);
    prior[1].part++;
    VERIFY(missing_part(&probe, prior, 2) == ABSENT);
    unsigned sum = 0;
    for (unsigned i = 1; i < REASONS; i++) sum += misses[i];
    VERIFY(sum == c.no_previous);
    printf("miss new=%u cut=%u area=%u load=%u absent=%u model=%u kind=%u draw=%u total=%u retakes=%u consecutive=%u\n",
           misses[NEW],misses[CUT],misses[AREA],misses[LOAD],misses[ABSENT],misses[MODEL],misses[KIND],misses[DRAW],sum,retakes,consecutive);
    printf("N8 frames=%u births=%u samples=%u sites=%u/%u/%u/%u stages=%u/%u/%u boss=%u "
           "matches=%u no_previous=%llu unknown=%llu unsupported=%llu full=%llu failures=%u\n",
           tick,issued,samples,sites[1],sites[2],sites[3],sites[4],stages[0],stages[2],stages[3],
           boss,matches,(unsigned long long)c.no_previous,(unsigned long long)c.unknown_owner,
           (unsigned long long)c.unsupported,(unsigned long long)c.full,failures);
    fflush(stdout);
#ifdef N9_OTHER_ROUTE
    /* The part limits and snaps above are Kattelox's: on another route the N8
     * line is printed and only the N9 observer judges. */
    return;
#endif
    if (failures) _Exit(2);
}
__attribute__((constructor)) static void observe(void) {
    pc_interp_keys_enable(true);
    if (atexit(audit_done)) abort();
}
#endif
#endif
