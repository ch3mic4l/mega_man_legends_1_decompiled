/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols, record offsets and masks derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `st0d:Stg_row_table_alloc` (src/ovl/st0d/near_actors_and_awards.c; the C symbol of the PC build is st0d__Stg_row_table_alloc): a stage record with a row table.
 * The pool allocator Pool_take_class20_actor and the release Pool_defer_class20_free are REAL (no doubles). The asm (428 bytes), in order:
 *   - slot = Pool_take_class20_actor(); NULL: return NULL (nothing else is touched);
 *   - slot byte +0 = 1, +2 = 0x12, +4 = 0, +3 = kind (the low byte of the argument), word +0xC = 0;
 *   - kind 0: byte +0x88 = 0, +0x8B = 3, +0x93 = 1, word +0x98 = 0x2E808080; kind 1: +0x88 = 1, +0x8B = 6, +0x93 = 1, +0x98 = 0x2E404040;
 *     kind 3: +0x88 = 4, +0x8B = 6, +0x93 = 2, +0x98 = 0x2E404040; any other kind (signed byte): Pool_defer_class20_free(slot), return NULL;
 *   - T = slot + 0x88: T[1] = 0x3F, T[2] = actor byte +1, word T+0xC = 0;
 *   - for each row r below T[3]: T[4 + r] = 7, then 8 entries of 16 bytes at T + 0x14 + 0x80 r + 16 e: word = entry_val + 8 r, bytes +4 and +5 = 0, halfword +6 = 0.
 * Expectation: `expect()` applies the list above to an image of the touched RAM (the whole 16-slot pool, the in-use word, the pending word Pool_class20_pending and the actor) by construction,
 * allocator and release included. The C's whole image and its return value afterwards must equal it. Model-only controls (each must differ from the asm model on at least three
 * cases): the row step 4 or 16, 7 entries a row, the marker 6, the actor byte +0 in place of +1, T[1] = 0x3E, a missing zero of entry byte +5, kind 3 with +0x93 = 1 or +0x88 = 1,
 * kind 1 with the word of kind 0, the row count of kind 1 at 5, +2 = 0x11, the release forgotten. */
#include "functest.h"

#define SIGN_BIT (1u << 31) /* a 32-bit value, not an address */

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "ovl/stgrec.h"

#include <string.h>

u8 *st0d__Stg_row_table_alloc(StgRec *actor, s8 kind, s32 entry_val);

#define ACT 0x001F0000u
#define SZ_A 0x10u
#define INUSE 0x000987E8u
#define PEND 0x0009880Cu
#define POOL 0x0009F108u
#define SLOT 0x3C0u
#define NSLOT 16u
#define NMUT 14

typedef struct {
    u8 act[SZ_A];
    u8 inuse[4];
    u8 pend[4];
    u8 pool[NSLOT * SLOT];
} Img;

static u32 rng_state = 0x5A4C8531u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void get_img(Img *g) {
    memcpy(g->act, ps1ram + ACT, SZ_A);
    memcpy(g->inuse, ps1ram + INUSE, 4);
    memcpy(g->pend, ps1ram + PEND, 4);
    memcpy(g->pool, ps1ram + POOL, sizeof(g->pool));
}

static void put_img(const Img *g) {
    memcpy(ps1ram + ACT, g->act, SZ_A);
    memcpy(ps1ram + INUSE, g->inuse, 4);
    memcpy(ps1ram + PEND, g->pend, 4);
    memcpy(ps1ram + POOL, g->pool, sizeof(g->pool));
}

static void st32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static u32 ld32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}

/* the asm on an image; `mut` != 0 is a hand mutant of it. Returns the slot index, or -1 for a NULL return. */
static int expect(Img *g, int mut, s8 kind, s32 entry_val) {
    u32 w = ld32(g->inuse);
    int i, s = -1, rows, r, e;
    u8 *slot, *t;
    static const u8 zw[] = {0x04, 0x08, 0x0C, 0x10, 0x74, 0x78};

    for (i = 0; i < 16; i++) {
        if (!((w << i) & SIGN_BIT)) {
            s = i;
            break;
        }
    }
    if (s < 0)
        return -1;
    slot = g->pool + (u32)s * SLOT;
    st32(g->inuse, w | (SIGN_BIT >> s));
    for (i = 0; i < (int)sizeof(zw); i++)
        memset(slot + zw[i], 0, 4);
    memset(slot + 2, 0, 2); /* PS1-layout */
    slot[6] = 3; /* PS1-layout */

    slot[0] = 1; /* PS1-layout */
    slot[2] = mut == 12 ? 0x11 : 0x12; /* PS1-layout */
    slot[4] = 0; /* PS1-layout */
    slot[3] = (u8)kind; /* PS1-layout */
    st32(slot + 0xC, 0); /* PS1-layout */
    t = slot + 0x88; /* PS1-layout */
    switch (kind) {
    case 0:
        t[0] = 0; /* PS1-layout */
        t[3] = 3; /* PS1-layout */
        slot[0x93] = 1; /* PS1-layout */
        st32(slot + 0x98, 0x2E808080u); /* PS1-layout */
        break;
    case 1:
        t[0] = 1; /* PS1-layout */
        t[3] = mut == 11 ? 5 : 6; /* PS1-layout */
        slot[0x93] = 1; /* PS1-layout */
        st32(slot + 0x98, mut == 10 ? 0x2E808080u : 0x2E404040u); /* PS1-layout */
        break;
    case 3:
        t[0] = mut == 9 ? 1 : 4; /* PS1-layout */
        t[3] = 6; /* PS1-layout */
        slot[0x93] = mut == 8 ? 1 : 2; /* PS1-layout */
        st32(slot + 0x98, 0x2E404040u); /* PS1-layout */
        break;
    default: {
        /* Pool_defer_class20_free: the pending word gets the slot's bit, masked by the in-use bits; the slot's byte +0 is cleared */
        u32 p = ld32(g->pend);

        if (mut != 13) {
            p |= SIGN_BIT >> s;
            p &= ld32(g->inuse);
            st32(g->pend, p);
            slot[0] = 0; /* PS1-layout */
        }
        return -1;
    }
    }
    t[1] = mut == 6 ? 0x3E : 0x3F; /* PS1-layout */
    t[2] = g->act[mut == 5 ? 0 : 1]; /* PS1-layout */
    st32(t + 0xC, 0); /* PS1-layout */
    rows = t[3]; /* PS1-layout */
    for (r = 0; r < rows; r++) {
        t[4 + r] = mut == 4 ? 6 : 7;
        for (e = 0; e < (mut == 3 ? 7 : 8); e++) {
            u8 *p = t + 0x14 + 0x80 * (u32)r + 16u * (u32)e; /* PS1-layout */
            u32 step = mut == 1 ? 4u : mut == 2 ? 16u : 8u;

            st32(p, (u32)entry_val + step * (u32)r);
            p[4] = 0; /* PS1-layout */
            p[5] = mut == 7 ? p[5] : 0; /* PS1-layout */
            p[6] = 0; /* PS1-layout */
            p[7] = 0; /* PS1-layout */
        }
    }
    return s;
}

void functest_st0d_Stg_row_table_alloc(void) {
    static const s8 kinds[] = {0, 1, 3, 2, 4, -1, 5, 127, -128, 0x10};
    static const s32 vals[] = {0, 1, 7, 8, -1, -8, 0x1234, 0x7FFFF000, (s32)SIGN_BIT, (s32)0xFFFFFFF0};
    Img keep, in, want, got, mutimg;
    int killed[NMUT] = {0}, i, j, m, n = 0, q;

    get_img(&keep);
    for (i = 0; i < (int)(sizeof(kinds) / sizeof(kinds[0])); i++) {
        for (j = 0; j < (int)(sizeof(vals) / sizeof(vals[0])); j++) {
            for (m = 0; m < 6; m++, n++) {
                u32 iu;
                s32 val = m < 2 ? vals[j] : (s32)(rng() & 0x7FFFFF00u) - 0x20000000;
                int s, ret;
                u8 *r;

                /* in-use word: all free, one slot used, a random mix (the low half is not tested), a full pool, the slot 15 free only */
                iu = m == 0 ? 0u : m == 1 ? SIGN_BIT : m == 2 ? (rng() & 0xFFFF0000u) : m == 3 ? 0xFFFF0000u : 0u;
                iu |= rng() & 0xFFFFu;
                if (m == 5)
                    iu = 0xFFFE0000u | (rng() & 0xFFFFu);
                memset(ps1ram + ACT, 0x33, SZ_A);
                ps1ram[ACT] = (u8)(0x80 | rng());
                ps1ram[ACT + 1] = (u8)(0x40 | (rng() & 0x3F));
                memcpy(ps1ram + INUSE, &iu, 4);
                {
                    u32 pw = rng() & iu;

                    memcpy(ps1ram + PEND, &pw, 4);
                }
                memset(ps1ram + POOL, 0x77, NSLOT * SLOT);
                get_img(&in);

                want = in;
                s = expect(&want, 0, kinds[i], val);
                r = st0d__Stg_row_table_alloc((StgRec *)(ps1ram + ACT), kinds[i], val);
                get_img(&got);
                ret = r == NULL ? -1 : (int)((r - (ps1ram + POOL)) / SLOT);
                FT_CHECK(memcmp(&got, &want, sizeof(Img)) == 0);
                FT_CHECK(ret == s);
                if (ret >= 0)
                    FT_CHECK(r == ps1ram + POOL + (u32)ret * SLOT);

                for (q = 1; q < NMUT; q++) {
                    mutimg = in;
                    expect(&mutimg, q, kinds[i], val);
                    if (memcmp(&mutimg, &want, sizeof(Img)) != 0)
                        killed[q]++;
                }
            }
        }
    }
    for (q = 1; q < NMUT; q++)
        FT_CHECK(killed[q] >= 3);
    put_img(&keep);
}
