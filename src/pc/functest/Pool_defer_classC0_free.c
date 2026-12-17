/* DATA-OK: test fixtures, not game data. The hex literals are slot numbers, mask bits and expected masks derived by hand. */
/* Equivalence test of the FUNCTIONAL `Pool_defer_classC0_free` (src/main/game_80031618.c): frees a slot of the 16-slot pool at Pool_classC0_records (0x24 bytes per slot): slot n =
 * (arg - Pool_classC0_records) / 0x24; the word Pool_classC0_pending gets the bit 0x80000000 >> n, then is ANDed with the word Pool_classC0_in_use, and the slot's first byte is cleared (the asm,
 * Pool_defer_classC0_free.s of the matching build's split: the or-mask is loaded, then the and-mask, then the two stores). Two independent expectations: (1) the literal rows
 * `fixtures` (slot, the two words, the slot's first byte, the expected Pool_classC0_pending: written from the description above, not from the C); (2) `model()`, the asm's
 * code with its registers over the same bytes (the multiply-by-reciprocal division of the asm replaced by its exact quotient, which is what the C and the asm
 * both compute for an offset that is a multiple of the slot size); for each row the model, the literal and the C must agree on the whole snapshot (the pool's
 * bytes, the four words of the two pools' masks, the byte), the literal being the complete expected image: the start snapshot with only the two changes the asm makes (a collateral
 * store control applies the same stray store to the model's and the C's result and requires the literal image to reject both), then seeded random cases with coverage asserts. Only slots 0..15 are covered: a pointer outside the
 * pool shifts by a count of 32 or more (undefined in C, the low five bits on the PS1). Hand mutations of the C that this test fails are listed in the commit. */
#include "functest.h"

#include "psyq/libgpu.h"

#include <stdio.h>
#include <string.h>

void Pool_defer_classC0_free(u8 *arg0);
extern u8 Pool_classC0_records[];
extern u32 Pool_classC0_pending[], Pool_classC0_in_use[], Pool_classE0_pending[], Pool_classE0_in_use[];

#define TOP (1u << 31)
#define POOL_LEN (16u * 0x24u)

typedef struct {
    u8 pool[POOL_LEN];
    u32 words[4]; /* Pool_classC0_pending, Pool_classC0_in_use, Pool_classE0_pending, Pool_classE0_in_use */
} Snap;

static u32 *const wp[4] = {Pool_classC0_pending, Pool_classC0_in_use, Pool_classE0_pending, Pool_classE0_in_use};

static void take(Snap *s) {
    int i;

    memcpy(s->pool, Pool_classC0_records, POOL_LEN);
    for (i = 0; i < 4; i++)
        s->words[i] = wp[i][0];
}
static void put(const Snap *s) {
    int i;

    memcpy(Pool_classC0_records, s->pool, POOL_LEN);
    for (i = 0; i < 4; i++)
        wp[i][0] = s->words[i];
}

/* the asm, with its registers; the division is exact for a slot address */
static int model_broken; /* control: the model sets the next slot's bit; the fixture runner must report it */
static void model(int n, u8 *arg0) {
    u32 v1, v0, a1;

    v1 = TOP >> ((n + model_broken) & 31);
    v0 = Pool_classC0_pending[0];
    a1 = Pool_classC0_in_use[0];
    v0 |= v1;
    Pool_classC0_pending[0] = v0;
    v0 &= a1;
    Pool_classC0_pending[0] = v0;
    *arg0 = 0;
}

static u32 rng_state = 0x319f4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static const char *same(const Snap *a, const Snap *b) {
    static char buf[80];
    u32 k;

    for (k = 0; k < POOL_LEN; k++)
        if (a->pool[k] != b->pool[k]) {
            snprintf(buf, sizeof(buf), "pool byte +0x%X (0x%02X vs 0x%02X)", k, a->pool[k], b->pool[k]);
            return buf;
        }
    for (k = 0; k < 4; k++)
        if (a->words[k] != b->words[k]) {
            snprintf(buf, sizeof(buf), "mask word %u (0x%08X vs 0x%08X)", k, a->words[k], b->words[k]);
            return buf;
        }
    return NULL;
}

typedef struct {
    int n;
    u32 free_in, and_in;
    u8 first;
    u32 free_out;
} Fx;

static const Fx fixtures[] = {
    {0, 0x00000000u, 0xFFFFFFFFu, 0x55, TOP},
    {1, 0x00000000u, 0xFFFFFFFFu, 0x01, 0x40000000u},
    {15, 0x00000000u, 0xFFFFFFFFu, 0xFF, 0x00010000u},
    {3, 0x00000001u, 0xFFFFFFFFu, 0x07, 0x10000001u},
    {3, 0x10000000u, 0xFFFFFFFFu, 0x07, 0x10000000u},
    {2, TOP, 0x00000000u, 0x09, 0x00000000u},
    {2, 0xFFFFFFFFu, 0xF0F0F0F0u, 0x09, 0xF0F0F0F0u},
    {4, 0x00000000u, 0xF7FFFFFFu, 0x01, 0x00000000u},
    {7, 0xF0F0F0F0u, 0xFFFFFFFFu, 0x01, 0xF1F0F0F0u},
    {5, 0x00000000u, 0x04000000u, 0x00, 0x04000000u},
};

static unsigned fails;

static void run_one(const char *what, int n, const Snap *start, const u32 *want_free) {
    static Snap ms, cs, want, cm, cc;
    u8 *arg = Pool_classC0_records + (u32)n * 0x24u;
    const char *d;

    put(start);
    model(n, arg);
    take(&ms);
    put(start);
    Pool_defer_classC0_free(arg);
    take(&cs);
    d = same(&cs, &ms);
    if (d != NULL) {
        fprintf(stderr, "Pool_defer_classC0_free %s: C differs from the model in the %s\n", what, d);
        fails++;
    }
    if (want_free != NULL) {
        /* the complete literal image: the initial snapshot with the two changes the asm makes (the free word, the slot's first byte), every other pool byte and mask
         * word as it was */
        want = *start;
        want.words[0] = *want_free;
        want.pool[(u32)n * 0x24u] = 0;
        if ((d = same(&cs, &want)) != NULL) {
            fprintf(stderr, "Pool_defer_classC0_free %s: C differs from the literal image in the %s\n", what, d);
            fails++;
        }
        if ((d = same(&ms, &want)) != NULL) {
            fprintf(stderr, "Pool_defer_classC0_free %s: model differs from the literal image in the %s\n", what, d);
            fails++;
        }
        /* the collateral-store control: the same stray store (a byte of the next slot, a mask word) into both results: they agree with each other, the literal image must
         * reject them */
        if (same(&cs, &ms) == NULL) {
            cm = ms;
            cc = cs;
            cm.pool[((u32)(n + 1) % 16u) * 0x24u + 5] ^= 0x5A;
            cc.pool[((u32)(n + 1) % 16u) * 0x24u + 5] ^= 0x5A;
            if (same(&cm, &cc) != NULL || same(&cm, &want) == NULL || same(&cc, &want) == NULL) {
                fprintf(stderr, "Pool_defer_classC0_free %s: the collateral-store control (pool byte) was not rejected\n", what);
                fails++;
            }
            cm = ms;
            cc = cs;
            cm.words[1] ^= 0x5A;
            cc.words[1] ^= 0x5A;
            if (same(&cm, &cc) != NULL || same(&cm, &want) == NULL || same(&cc, &want) == NULL) {
                fprintf(stderr, "Pool_defer_classC0_free %s: the collateral-store control (mask word) was not rejected\n", what);
                fails++;
            }
        }
    }
}

void functest_Pool_defer_classC0_free(void) {
    static Snap st;
    int i, k;
    unsigned already = 0, cleared = 0, bit_in = 0;

    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++) {
        const Fx *x = &fixtures[i];

        memset(st.pool, 0xA5, POOL_LEN);
        st.pool[(u32)x->n * 0x24u] = x->first;
        st.words[0] = st.words[1] = st.words[2] = st.words[3] = 0x13572468u;
        st.words[0] = x->free_in;
        st.words[1] = x->and_in;
        run_one("fixture", x->n, &st, &x->free_out);
    }
    /* control: a broken model must make the fixture runner fail on the literal rows */
    {
        unsigned before = fails;

        model_broken = 1;
        memset(st.pool, 0xA5, POOL_LEN);
        st.words[0] = st.words[1] = st.words[2] = st.words[3] = 0;
        st.words[0] = 0;
        st.words[1] = 0xFFFFFFFFu;
        run_one("model-only control", 1, &st, &fixtures[1].free_out);
        model_broken = 0;
        FT_CHECK(fails > before); /* both reports of the row (model != C, and model != literal) are expected */
        fails = before;
    }
    for (k = 0; k < 20000; k++) {
        int n = (int)(rng() % 16u);
        u32 fm = rng(), am = rng();
        u32 bit = TOP >> n;

        for (i = 0; i < (int)POOL_LEN; i++)
            st.pool[i] = (u8)rng();
        for (i = 0; i < 4; i++)
            st.words[i] = rng();
        switch (rng() % 4) {
        case 0:
            fm |= bit;
            break;
        case 1:
            fm &= ~bit;
            break;
        case 2:
            am &= ~bit;
            break;
        default:
            am |= bit;
            break;
        }
        st.words[0] = fm;
        st.words[1] = am;
        already += (fm & bit) != 0;
        cleared += (am & bit) == 0;
        bit_in += (fm & ~am) != 0;
        /* the literal the random case is judged by besides the model: the free word becomes (in | bit) & and, the slot's first byte 0, nothing else changes */
        {
            u32 want = (fm | bit) & am;

            run_one("random case", n, &st, &want);
        }
    }
    FT_CHECK(already > 3000 && cleared > 3000 && bit_in > 3000);
    FT_CHECK(fails == 0);
}
