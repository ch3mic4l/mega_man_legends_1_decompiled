/* DATA-OK: test fixtures, not game data. The hex literals are hand-derived RAM offsets of the pools and their in-use words, record offsets, pointer-word values and strides of the asm. */
/* Equivalence test of `Pool_free_below_entry_area` (MATCHING since m7-lane6big1, written for its FUNCTIONAL C; src/main/game_8002E3D0.c; m7-card-t9zl): the clean-up of the actor pools. The expectation comes from the original asm
 * (Pool_free_below_entry_area.s of the matching build's split), read instruction by instruction: six blocks in this order, each loads the pool's in-use word once before its loop, then for
 * n = 0 .. count-1 a record is live when the signed value (word << n) is negative (bit 31 - n, a variable shift) and acts when its pointer word is **at most 0x8018FFFF**
 * (unsigned: `sltu v0, 0x8018FFFF, word`, skip when set); the next record is the previous one plus the stride at the bottom of the loop:
 *
 *       block  pool (first record)   count  stride  in-use word    pointer word  calls on an acting record
 *       1      D_8009F108            16     0x3C0   Pool_class20_in_use     +0x88         Contact_clear_carry_links(rec as a PS1 address), Pool_defer_class20_free(rec)
 *       2      Pool_class40_records            4      0x5A4   Pool_class40_in_use     +0x88         Contact_clear_carry_links, Pool_defer_class40_free
 *       3      Pool_child_effect_records            16     0x10C   Pool_child_effect_in_use     +0x88         Contact_clear_carry_links, Pool_defer_child_effect_free
 *       4      Pool_class60_records            32     0x10C   Pool_class60_in_use     +0x88         Contact_clear_carry_links, Pool_defer_class60_free
 *       5      Pool_class80_records            64     0x48    Pool_class80_in_use[0] for the records 0..31, Pool_class80_in_use[1] for 32..63 (the word loaded at the start of each group)   +0x14   Pool_release_small_effect(rec) only
 *       6      Pool_classE0_records            32     0x50    Pool_classE0_in_use     +0x14         Contact_clear_carry_links, Pool_defer_classE0_free
 *
 * The callees are **recording doubles** (wraps.h: ft_hook_pool for Contact_clear_carry_links and the five pool releases, ft_hook_Pool_defer_class20_free for the first; the production functions do not
 * run), so the pools' own words and records are not touched by the callees and the whole RAM must be exactly as it was. The expectation is the ordered call list. Two independent
 * expectations: (1) the truth table `rows` (scenes built by hand and the calls written by hand from the table above: record k of a pool is at base + k * stride, the address Contact_clear_carry_links
 * gets is the PS1 address of the record); (2) `model()`, the asm's loops over the same image, for the rows (the model must equal the literal calls too) and for a seeded sweep (random
 * RAM, so random in-use words and pointer words, with boundary values 0x8018FFFF / 0x80190000 / 0 / 0xFFFFFFFF planted in random slots of both pointer offsets). Flawed models (the limit
 * off by one either way, a signed compare, the other pointer offset, the live bit ignored, the call order swapped, a host address for Contact_clear_carry_links, one bank word for both banks, the
 * reference clear for the 64 records, a skipped last slot, the wrong stride) run on the same cases and **must each be rejected** at least once. */
#include "functest.h"
#include "wraps.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void Pool_free_below_entry_area(u8 *unused);

#define KSEG(x) ((u32)PS1_KSEG0_BASE + (x)) /* a PS1 address from its offset */
#define K1824 1000 /* Pool_defer_class20_free's own hook: not an FTG kind */
#define MAXEV 1024

typedef struct {
    u32 base, count, stride, mask, ptroff;
    int ref;  /* Contact_clear_carry_links is called */
    int kind; /* the release's kind */
} Pool;

static const Pool pools[] = {
    {0x0009F108u, 16, 0x3C0, 0x000987E8u, 0x88, 1, K1824},
    {0x000C3580u, 4, 0x5A4, 0x00098B20u, 0x88, 1, FTP_187C},
    {0x000BFB20u, 16, 0x10C, 0x000989F0u, 0x88, 1, FTP_1930},
    {0x0009CF88u, 32, 0x10C, 0x000987CCu, 0x88, 1, FTP_18D8},
    {0x000A3B40u, 64, 0x48, 0x00098838u, 0x14, 0, FTP_1988}, /* two banks of 32: the in-use words are mask and mask + 4 */
    {0x000BF118u, 32, 0x50, 0x000989CCu, 0x14, 1, FTP_1A4C},
};
#define NPOOL (sizeof pools / sizeof pools[0])

typedef struct {
    int kind;
    long long arg;
} Ev;
typedef struct {
    int n;
    Ev e[MAXEV];
    int over;
} Evs;

static Evs got, want;

static void ev_add(Evs *l, int kind, long long arg) {
    if (l->n < MAXEV) {
        l->e[l->n].kind = kind;
        l->e[l->n].arg = arg;
        l->n++;
    } else {
        l->over++;
    }
}

static void hook_pool(int kind, long long a) {
    ev_add(&got, kind, a);
}
static void hook_1824(u8 *rec) {
    ev_add(&got, K1824, (long long)(intptr_t)rec);
}

static u32 get32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}

typedef enum {
    F_NONE,
    F_LT,       /* pointer < 0x8018FFFF */
    F_LE_HI,    /* pointer <= 0x80190000 */
    F_SIGNED,   /* a signed compare */
    F_OTHER_OFF,/* the other pointer offset */
    F_NO_LIVE,  /* the live bit ignored */
    F_ORDER,    /* the release before the reference clear */
    F_HOST,     /* a host address for Contact_clear_carry_links */
    F_ONE_BANK, /* bank word 0 for both banks */
    F_REF_64,   /* the reference clear for the 64 records */
    F_SKIP_LAST,/* the last slot of each pool skipped */
    F_STRIDE,   /* stride + 4 */
    F_NFLAW
} Flaw;

static int acts(u32 ptr, Flaw f) {
    switch (f) {
    case F_LT:
        return ptr < KSEG(0x18FFFFu);
    case F_LE_HI:
        return ptr <= KSEG(0x190000u);
    case F_SIGNED:
        return (s32)ptr <= (s32)KSEG(0x18FFFFu);
    default:
        return ptr <= KSEG(0x18FFFFu);
    }
}

/* the asm over the RAM image `img` (read only); the calls are appended to `out` */
static void model(const u8 *img, Flaw f, Evs *out) {
    u32 p, i;

    out->n = 0;
    out->over = 0;
    for (p = 0; p < NPOOL; p++) {
        const Pool *pl = &pools[p];
        u32 bits = get32(img + pl->mask);

        for (i = 0; i < pl->count; i++) {
            u32 off = pl->base + i * (pl->stride + (f == F_STRIDE ? 4 : 0));
            u32 po = pl->ptroff;
            u32 ptr;
            int live;

            if (pl->count == 64 && (i & 31) == 0) {
                bits = get32(img + pl->mask + (f == F_ONE_BANK ? 0 : 4 * (i >> 5)));
            }
            if (f == F_SKIP_LAST && (i == pl->count - 1)) {
                continue;
            }
            if (f == F_OTHER_OFF) {
                po = po == 0x88 ? 0x14 : 0x88;
            }
            ptr = get32(img + off + po);
            live = f == F_NO_LIVE ? 1 : (s32)(bits << (i & 31)) < 0;
            if (live && acts(ptr, f)) {
                int ref = pl->ref || (f == F_REF_64 && pl->count == 64);
                long long a5 = f == F_HOST ? (long long)(intptr_t)(ps1ram + off) : (long long)(s32)(PS1_KSEG0_BASE + off);

                if (f == F_ORDER) {
                    ev_add(out, pl->kind, (long long)(intptr_t)(ps1ram + off));
                    if (ref) {
                        ev_add(out, FTP_REF, a5);
                    }
                } else {
                    if (ref) {
                        ev_add(out, FTP_REF, a5);
                    }
                    ev_add(out, pl->kind, (long long)(intptr_t)(ps1ram + off));
                }
            }
        }
    }
}

static u8 saved[PS1_RAM_SIZE], base[PS1_RAM_SIZE];

static int ev_equal(const Evs *a, const Evs *b) {
    int k;

    if (a->n != b->n || a->over != 0 || b->over != 0) {
        return 0;
    }
    for (k = 0; k < a->n; k++) {
        if (a->e[k].kind != b->e[k].kind || a->e[k].arg != b->e[k].arg) {
            return 0;
        }
    }
    return 1;
}

static void ev_report(const char *what, const Evs *g, const Evs *w) {
    int k;

    fprintf(stderr, "Pool_free_below_entry_area(%s): %d calls, want %d (overflow %d/%d)\n", what, g->n, w->n, g->over, w->over);
    for (k = 0; k < g->n && k < w->n; k++) {
        if (g->e[k].kind != w->e[k].kind || g->e[k].arg != w->e[k].arg) {
            fprintf(stderr, "  call %d: kind %d arg 0x%llX, want kind %d arg 0x%llX\n", k, g->e[k].kind, (unsigned long long)g->e[k].arg, w->e[k].kind, (unsigned long long)w->e[k].arg);
            break;
        }
    }
}

/* run the C on the image `base`: the calls land in `got`, the RAM must come back unchanged */
static int run_c(const char *what) {
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    got.n = 0;
    got.over = 0;
    Pool_free_below_entry_area(NULL); /* the asm takes no argument; the definition's parameter is ignored */
    if (memcmp(ps1ram, base, PS1_RAM_SIZE) != 0) {
        fprintf(stderr, "Pool_free_below_entry_area(%s): RAM changed\n", what);
        return 0;
    }
    return 1;
}

static void fill_image(u32 seed) {
    u32 k, x = seed * 2654435761u + 1;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        put32(base + k, x);
    }
}

/* the quiet scene: every in-use word 0 and every pointer word (both offsets) outside the acting range */
static void quiet(void) {
    u32 p, i;

    memset(base, 0, PS1_RAM_SIZE);
    for (p = 0; p < NPOOL; p++) {
        const Pool *pl = &pools[p];

        for (i = 0; i < pl->count; i++) {
            put32(base + pl->base + i * pl->stride + 0x88, KSEG(0x190000u));
            put32(base + pl->base + i * pl->stride + 0x14, KSEG(0x190000u));
        }
    }
}

static u32 rec_off(u32 p, u32 i) {
    return pools[p].base + i * pools[p].stride;
}

static void want_ref(u32 off) {
    ev_add(&want, FTP_REF, (long long)(s32)(PS1_KSEG0_BASE + off));
}
static void want_rel(int kind, u32 off) {
    ev_add(&want, kind, (long long)(intptr_t)(ps1ram + off));
}

static int rejected[F_NFLAW];

static void case_check(const char *what, int expect_rows) {
    static Evs mod;
    int ok = run_c(what);
    int f;

    model(base, F_NONE, &mod);
    if (ok && !ev_equal(&got, &mod)) {
        ev_report(what, &got, &mod);
        ok = 0;
    }
    if (expect_rows && !ev_equal(&want, &mod)) {
        ev_report("the model against the literal row", &mod, &want);
        ok = 0;
    }
    if (expect_rows && ok && !ev_equal(&want, &got)) {
        ev_report("the literal row", &got, &want);
        ok = 0;
    }
    FT_CHECK(ok);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        static Evs fl;

        model(base, (Flaw)f, &fl);
        if (!ev_equal(&fl, &got)) {
            rejected[f]++;
        }
    }
}

void functest_Pool_free_below_entry_area(void) {
    u32 k, p, i, seed = 777;
    int f;

    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    ft_hook_pool = hook_pool;
    ft_hook_Pool_defer_class20_free = hook_1824;
    memset(rejected, 0, sizeof rejected);

    /* 1. the truth table */
    /* 1a. nothing live */
    quiet();
    want.n = 0;
    want.over = 0;
    case_check("quiet", 1);

    /* 1b. block 1, slot 3 live with the pointer word 0: the reference clear (the PS1 address of the record), then the release; slot 4 live with 0x8018FFFF acts, slot 5 with 0x80190000 does not;
     * slot 6 is live with the pointer word at the other offset low only: nothing */
    quiet();
    put32(base + pools[0].mask, 0x7Fu << 25); /* slots 0..6 */
    put32(base + rec_off(0, 3) + 0x88, 0);
    put32(base + rec_off(0, 4) + 0x88, KSEG(0x18FFFFu));
    put32(base + rec_off(0, 5) + 0x88, KSEG(0x190000u));
    put32(base + rec_off(0, 6) + 0x14, 0);
    want.n = 0;
    want.over = 0;
    want_ref(rec_off(0, 3));
    want_rel(K1824, rec_off(0, 3));
    want_ref(rec_off(0, 4));
    want_rel(K1824, rec_off(0, 4));
    case_check("block 1", 1);

    /* 1c. block 2: slots 0 and 3 of the 4 live and low, in this order; slot 1 live but high; slot 2 not live (bit clear) and low */
    quiet();
    put32(base + pools[1].mask, 0xDu << 28); /* bits 31, 30, 28: slots 0, 1, 3 */
    put32(base + rec_off(1, 0) + 0x88, 5);
    put32(base + rec_off(1, 1) + 0x88, 0xFFFFFFFFu);
    put32(base + rec_off(1, 2) + 0x88, 0);
    put32(base + rec_off(1, 3) + 0x88, 0x7FFFFFFFu);
    want.n = 0;
    want.over = 0;
    want_ref(rec_off(1, 0));
    want_rel(FTP_187C, rec_off(1, 0));
    want_ref(rec_off(1, 3));
    want_rel(FTP_187C, rec_off(1, 3));
    case_check("block 2", 1);

    /* 1d. blocks 3 and 4: the last slots 15 and 31 */
    quiet();
    put32(base + pools[2].mask, 1u << 16); /* slot 15 */
    put32(base + pools[3].mask, 1u);       /* slot 31 */
    put32(base + rec_off(2, 15) + 0x88, 0x10);
    put32(base + rec_off(3, 31) + 0x88, 0x20);
    want.n = 0;
    want.over = 0;
    want_ref(rec_off(2, 15));
    want_rel(FTP_1930, rec_off(2, 15));
    want_ref(rec_off(3, 31));
    want_rel(FTP_18D8, rec_off(3, 31));
    case_check("blocks 3 and 4", 1);

    /* 1e. block 5: bank 0's word has slot 0, bank 1's word slot 31 (record 63) and slot 0 (record 32); pointer word +0x14; the pointer word at +0x88 is low everywhere else (it must not be looked at);
     * the releases only, no reference clear */
    quiet();
    put32(base + pools[4].mask, 1u << 31);
    put32(base + pools[4].mask + 4, (1u << 31) | 1u);
    for (i = 0; i < 64; i++) {
        put32(base + rec_off(4, i) + 0x88, 0);
    }
    put32(base + rec_off(4, 0) + 0x14, 0);
    put32(base + rec_off(4, 32) + 0x14, KSEG(0x18FFFFu));
    put32(base + rec_off(4, 63) + 0x14, KSEG(0x190000u)); /* live, high: skipped */
    want.n = 0;
    want.over = 0;
    want_rel(FTP_1988, rec_off(4, 0));
    want_rel(FTP_1988, rec_off(4, 32));
    case_check("block 5", 1);

    /* 1f. block 6: slot 31 and slot 1 live; +0x14 low in 31 only */
    quiet();
    put32(base + pools[5].mask, (1u << 30) | 1u);
    put32(base + rec_off(5, 31) + 0x14, 7);
    put32(base + rec_off(5, 1) + 0x88, 0);
    want.n = 0;
    want.over = 0;
    want_ref(rec_off(5, 31));
    want_rel(FTP_1A4C, rec_off(5, 31));
    case_check("block 6", 1);

    /* 1g. everything live and low: 16 + 4 + 16 + 32 + 32 pairs and 64 single calls, in block order */
    quiet();
    want.n = 0;
    want.over = 0;
    for (p = 0; p < NPOOL; p++) {
        if (p == 4) {
            put32(base + pools[p].mask, 0xFFFFFFFFu);
            put32(base + pools[p].mask + 4, 0xFFFFFFFFu);
        } else {
            put32(base + pools[p].mask, pools[p].count == 32 ? 0xFFFFFFFFu : (0xFFFFFFFFu << (32 - pools[p].count)));
        }
        for (i = 0; i < pools[p].count; i++) {
            put32(base + rec_off(p, i) + pools[p].ptroff, i & 1 ? KSEG(0x18FFFFu) : 0);
            if (pools[p].ref) {
                want_ref(rec_off(p, i));
            }
            want_rel(pools[p].kind, rec_off(p, i));
        }
    }
    case_check("all live", 1);

    /* 2. a seeded sweep: random RAM, boundary pointer words planted */
    for (k = 0; k < 250; k++) {
        static const u32 bnd[] = {KSEG(0x18FFFFu), KSEG(0x190000u), 0, 0xFFFFFFFFu, KSEG(0x18FFFEu), KSEG(0x190001u), 0x7FFFFFFFu, KSEG(0x000000u)};

        fill_image(300 + k);
        for (p = 0; p < NPOOL; p++) {
            for (i = 0; i < pools[p].count; i++) {
                seed = seed * 1664525u + 1013904223u;
                if ((seed >> 24) < 96) {
                    put32(base + rec_off(p, i) + 0x88, bnd[(seed >> 8) & 7]);
                }
                seed = seed * 1664525u + 1013904223u;
                if ((seed >> 24) < 96) {
                    put32(base + rec_off(p, i) + 0x14, bnd[(seed >> 8) & 7]);
                }
            }
        }
        case_check("sweep", 0);
    }

    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rejected[f] == 0) {
            fprintf(stderr, "Pool_free_below_entry_area: flawed model %d was never rejected\n", f);
        }
        FT_CHECK(rejected[f] > 0);
    }

    ft_hook_pool = NULL;
    ft_hook_Pool_defer_class20_free = NULL;
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
}
