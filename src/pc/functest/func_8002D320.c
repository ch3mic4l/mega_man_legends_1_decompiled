/* Equivalence test of the FUNCTIONAL `func_8002D320` (src/main/game_8002D004.c): the blend of two keyframes of a model's vertex animation (a leaf:
 * no call). Stage rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (func_8002D320.s of the matching build's split):
 *
 *   - arg0 is the model's PS1 address; the table's address is the word at +0x70 of it. The table is an array of 0x14-byte records, but the fields
 *     read are those at +0x14, +0x18, +0x1C of a record's address, i.e. the first three words of the NEXT 0x14-byte slot. arg1 is split without
 *     overlap: the low 16 bits (and 0xFFFF) name the destination record, the high 16 bits (a logical shift) the source record; each index times
 *     0x14 (shift and add) plus the table's address;
 *   - the destination's word at +0x14 holds the counts: the low byte na and the next byte nb (the upper 16 bits are ignored); each is multiplied by 3
 *     (shift and add). The destination's +0x18 and +0x1C are the output lists A and B, the source's +0x18 and +0x1C the input lists. The source's
 *     +0x14 word is not read. All four list addresses and the counts are loaded BEFORE any store;
 *   - loop A, skipped when na is 0: i = 0, then repeatedly: word 0 and word 1 of the entry (12 bytes) are each loaded from the input, added to arg2
 *     (a 32-bit wrapping sum) and stored at the same place of the output (load, add, store, in this order for word 0 and then for word 1); i += 3,
 *     both pointers advance 12 bytes, and the loop goes on while i is below 3 * na (unsigned): na entries. Word 2 of an entry is not touched. Loop B
 *     is the same on the +0x1C lists with nb;
 *   - nothing else is written; the third word of an entry, the counts and the table keep their bytes.
 *
 * Two independent expectations per case: (1) by construction: the test wires the counts, the lists and the offset itself, so an output entry's words
 * are the input's plus arg2 (for non-overlapping lists, or lists that are one and the same; the construction is skipped for overlapping ones); every
 * other byte of the windows keeps its random sentinel; (2) `asm_model()`, the asm's register sequence over a shadow image (so it also judges
 * overlapping lists, the loop order and A's stores before B's loads). Neither calls the C. Synthetic data: the model block, the table window and the
 * four list areas in `ps1ram` filled with random words; record indices up to 0xFFFF are placed at their real offsets (the table's three words are
 * restored afterwards). A zero count with a list address that is not a RAM address: the asm only loads it, so the C must not translate it.
 *
 * The asm loads list B's two addresses before loop A; they matter when loop A's stores hit the destination's +0x1C or the source's +0x1C word (output
 * list A lying on the table's own words). The C loads all four addresses before loop A too (fixed by task aliasorder; before, it loaded list B's after
 * loop A and this case was a probe run only with PC_FUNCTEST_PROBE_ALIAS=1, now removed): the case at the end runs in every default run. The callers (a script over the asm tree: 132 `jal` sites, all in stage overlays) pass in a1 a constant of the form
 * (source << 16) | destination with nine distinct values (0x4..0x13) at 122 of them; the other 10 sites were not audited, and nothing was audited about
 * the model data, so no bound on the inputs is claimed. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#define SIGN_BIT (1u << 31)

#include <stdio.h>
#include <string.h>

void func_8002D320(u32 arg0, u32 arg1, s32 arg2);

#define MODEL 0x001A0000u /* the model block: the table's address at +0x70 */
#define MODEL_LEN 0x80u
#define TAB 0x00020000u /* the table; records of 0x14 bytes at TAB + 0x14 * index */
#define TAB_WIN 0x400u  /* the part compared in every case (the small indices) */
#define LISTS 0x001B0000u
#define AREA 0x1000u /* one list area: 255 entries of 12 bytes and the margin */
#define LISTS_LEN (4u * AREA)
#define OA (LISTS + 0u * AREA)
#define IA (LISTS + 1u * AREA)
#define OB (LISTS + 2u * AREA)
#define IB (LISTS + 3u * AREA)
#define SMALL_IDX 40u /* indices below this are inside the compared table window */
#define BAD_PTR 0x12345678u /* not a RAM address: the C must not translate it */

static u8 sh[PS1_RAM_SIZE];

static u32 rng_state = 0x2D320u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}
static u32 strip(u32 a) {
    return a & PS1_RAM_MASK;
}

/* the asm over a RAM image: every register in the order the asm uses them */
static void asm_model(u8 *img, u32 arg0, u32 arg1, u32 arg2) {
    u32 t1 = arg2;
    u32 v0 = arg1 & 0xFFFFu;
    u32 v1 = (v0 << 2) + v0; /* index * 5 ... */
    u32 a3 = rd32(img, strip(arg0 + 0x70));
    u32 t0, a1, a2, a0, t2, t3, ptr_in, ptr_out;

    v1 = (v1 << 2) + a3; /* ... * 4: the destination record */
    t0 = rd32(img, strip(v1 + 0x14));
    a1 = arg1 >> 16;
    a2 = t0 & 0xFFu;
    a0 = t0 >> 8;
    a2 = (a2 << 1) + a2;
    a0 &= 0xFFu;
    t2 = (a0 << 1) + a0;
    v0 = (a1 << 2) + a1;
    v0 = (v0 << 2) + a3; /* the source record */
    a0 = rd32(img, strip(v1 + 0x18));
    a1 = rd32(img, strip(v0 + 0x18));
    a3 = rd32(img, strip(v1 + 0x1C));
    t3 = rd32(img, strip(v0 + 0x1C));
    if (a2 != 0) {
        t0 = 0;
        ptr_in = a1;
        ptr_out = a0;
        do {
            u32 x = rd32(img, strip(ptr_in)) + t1;
            wr32(img, strip(ptr_out), x);
            t0 += 3;
            x = rd32(img, strip(ptr_in + 4)) + t1;
            wr32(img, strip(ptr_out + 4), x);
            ptr_in += 12;
            ptr_out += 12;
        } while (t0 < a2);
    }
    if (t2 != 0) {
        t0 = 0;
        ptr_out = a3;
        ptr_in = t3;
        do {
            u32 x = rd32(img, strip(ptr_in)) + t1;
            wr32(img, strip(ptr_out), x);
            t0 += 3;
            x = rd32(img, strip(ptr_in + 4)) + t1;
            wr32(img, strip(ptr_out + 4), x);
            ptr_in += 12;
            ptr_out += 12;
        } while (t0 < t2);
    }
}

typedef struct {
    u32 d, s;                 /* the destination and source record indices */
    u32 counts;               /* the destination's word +0x14 */
    u32 oa, ia, ob, ib;       /* the list addresses as stored (PS1 addresses) */
    u32 off;                  /* arg2 */
    u32 model_hi, tab_hi;     /* KSEG0 or KSEG1 base of arg0 and of the table address in the model */
} Case;

static int ranges_overlap(u32 a, u32 na, u32 b, u32 nb) {
    if (na == 0 || nb == 0)
        return 0;
    return strip(a) < strip(b) + nb * 12u && strip(b) < strip(a) + na * 12u;
}

static int inside(u32 a, u32 n) {
    return n == 0 || (strip(a) >= LISTS && strip(a) + n * 12u <= LISTS + LISTS_LEN);
}

/* by construction on a copy of the list window: output word k of entry e is the input's plus the offset; returns 0 if the lists overlap in a way the
 * simple statement does not cover */
static int construct(u8 *con, const Case *c) {
    u32 na = c->counts & 0xFFu, nb = (c->counts >> 8) & 0xFFu, e, w;
    u8 *orig = con; /* the same image: sources are read before any destination of a different list is written (no overlap) */

    if (!inside(c->oa, na) || !inside(c->ia, na) || !inside(c->ob, nb) || !inside(c->ib, nb))
        return 0; /* a list outside the compared window: the model alone */
    if ((ranges_overlap(c->oa, na, c->ia, na) && c->oa != c->ia) || (ranges_overlap(c->ob, nb, c->ib, nb) && c->ob != c->ib) ||
        ranges_overlap(c->oa, na, c->ob, nb) || ranges_overlap(c->oa, na, c->ib, nb) || ranges_overlap(c->ob, nb, c->ia, na))
        return 0;
    for (e = 0; e < na; e++)
        for (w = 0; w < 2; w++)
            wr32(con, strip(c->oa) - LISTS + e * 12u + w * 4u, rd32(orig, strip(c->ia) - LISTS + e * 12u + w * 4u) + c->off);
    for (e = 0; e < nb; e++)
        for (w = 0; w < 2; w++)
            wr32(con, strip(c->ob) - LISTS + e * 12u + w * 4u, rd32(orig, strip(c->ib) - LISTS + e * 12u + w * 4u) + c->off);
    return 1;
}

/* helpers that draw in a fixed order (C leaves the order of operands and arguments open, and the draws must not depend on the build) */
static u32 rhi(void) {
    return (rng() & 1u) ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
}
static u32 rcount(u32 lim) {
    return rng() % lim;
}
static u32 rcount2(void) {
    u32 big = rng() % 4;

    return rcount(big == 0 ? 256 : 10);
}
static u32 rcounts_small(void) {
    u32 na = rng() % 12, nb = rng() % 12, hi = rng() & 0xFFFF0000u;

    return na | (nb << 8) | hi;
}
static u32 rcounts_wide(void) {
    u32 na = rcount2(), nb = rcount2(), hi = rng() & 0xFFFF0000u;

    return na | (nb << 8) | hi;
}
static u32 ridx(void) {
    u32 far = rng() % 8, big = rng() & 0xFFFFu, small = rng() % SMALL_IDX;

    return far == 0 ? big : small;
}
static u32 roff(void) {
    u32 edge = rng() % 5, pick = rng() % 8, val = rng();

    return edge == 0 ? pick : val;
}

static void fill_random(u32 off, u32 len) {
    u32 i;

    for (i = 0; i < len; i += 4)
        wr32(ps1ram, off + i, rng());
}

static int ncases, nbig, nbyconstruct;

static void full_compare(const char *where) {
    u32 i;
    int ok = memcmp(ps1ram, sh, PS1_RAM_SIZE) == 0;

    if (!ok) {
        for (i = 0; i < PS1_RAM_SIZE; i++)
            if (ps1ram[i] != sh[i])
                break;
        fprintf(stderr, "func_8002D320: %s: the RAM differs from the model at 0x%X (got 0x%02X want 0x%02X)\n", where, i, ps1ram[i], sh[i]);
    }
    FT_CHECK(ok);
}

static void run_case(const Case *in) {
    Case cv = *in;
    const Case *c = &cv;
    u32 tab = TAB, dst = TAB + c->d * 0x14u, src = TAB + c->s * 0x14u;
    u32 save_d[3], save_s[3], k, bad = 0;
    u8 con[LISTS_LEN];
    int ok, can_construct;
    u32 arg0 = c->model_hi + MODEL, arg1 = (c->s << 16) | c->d;

    /* one record for both: its list words are one set, so the input addresses are the output's (the later wiring wins) */
    if (cv.s == cv.d) {
        cv.oa = cv.ia;
        cv.ob = cv.ib;
    }

    /* random sentinels in the three windows, then the wired fields */
    fill_random(MODEL, MODEL_LEN);
    fill_random(TAB, TAB_WIN);
    fill_random(LISTS, LISTS_LEN);
    for (k = 0; k < 3; k++) {
        save_d[k] = rd32(ps1ram, dst + 0x14u + 4u * k);
        save_s[k] = rd32(ps1ram, src + 0x14u + 4u * k);
    }
    wr32(ps1ram, MODEL + 0x70, c->tab_hi + tab);
    wr32(ps1ram, dst + 0x14u, c->counts);
    wr32(ps1ram, dst + 0x18u, c->oa);
    wr32(ps1ram, dst + 0x1Cu, c->ob);
    wr32(ps1ram, src + 0x18u, c->ia);
    wr32(ps1ram, src + 0x1Cu, c->ib);
    if (c->s != c->d)
        wr32(ps1ram, src + 0x14u, rng()); /* the source's count word: not read */
    else
        wr32(ps1ram, dst + 0x14u, c->counts);

    /* the model's image: the windows and the table words as they are now */
    memcpy(sh + MODEL, ps1ram + MODEL, MODEL_LEN);
    memcpy(sh + TAB, ps1ram + TAB, TAB_WIN);
    memcpy(sh + LISTS, ps1ram + LISTS, LISTS_LEN);
    memcpy(sh + dst + 0x14u, ps1ram + dst + 0x14u, 12);
    memcpy(sh + src + 0x14u, ps1ram + src + 0x14u, 12);
    memcpy(con, ps1ram + LISTS, LISTS_LEN);
    asm_model(sh, arg0, arg1, c->off);
    can_construct = construct(con, c);
    if (can_construct) {
        FT_CHECK(memcmp(con, sh + LISTS, LISTS_LEN) == 0);
        nbyconstruct++;
    }

    func_8002D320(arg0, arg1, (s32)c->off);
    ncases++;

    ok = memcmp(ps1ram + MODEL, sh + MODEL, MODEL_LEN) == 0 && memcmp(ps1ram + TAB, sh + TAB, TAB_WIN) == 0 &&
         memcmp(ps1ram + LISTS, sh + LISTS, LISTS_LEN) == 0 && memcmp(ps1ram + dst + 0x14u, sh + dst + 0x14u, 12) == 0 &&
         memcmp(ps1ram + src + 0x14u, sh + src + 0x14u, 12) == 0;
    if (!ok) {
        for (k = 0; k < LISTS_LEN; k++)
            if (ps1ram[LISTS + k] != sh[LISTS + k]) {
                bad = k;
                break;
            }
        fprintf(stderr, "func_8002D320: d 0x%X s 0x%X counts 0x%X off 0x%X oa 0x%X ia 0x%X ob 0x%X ib 0x%X: lists differ first at +0x%X (got 0x%02X want 0x%02X)\n", c->d,
                c->s, c->counts, c->off, c->oa, c->ia, c->ob, c->ib, bad, ps1ram[LISTS + bad], sh[LISTS + bad]);
    }
    FT_CHECK(ok);

    /* put the table words back (a large index lies in memory other tests may use) */
    if (c->d >= SMALL_IDX || c->s >= SMALL_IDX) {
        for (k = 0; k < 3; k++) {
            wr32(ps1ram, dst + 0x14u + 4u * k, save_d[k]);
            wr32(sh, dst + 0x14u + 4u * k, save_d[k]);
        }
        if (c->s != c->d)
            for (k = 0; k < 3; k++) {
                wr32(ps1ram, src + 0x14u + 4u * k, save_s[k]);
                wr32(sh, src + 0x14u + 4u * k, save_s[k]);
            }
        nbig++;
    }
    if (ncases % 128 == 0)
        full_compare("periodic");
}

/* a list address of a layout: one of four areas, 16 aligned positions */
static u32 list_ptr(u32 area, u32 slot, u32 hi) {
    return hi + area + 0x40u + 4u * slot;
}

static Case base_case(void) {
    Case c;

    memset(&c, 0, sizeof(c));
    c.model_hi = PS1_KSEG0_BASE;
    c.tab_hi = PS1_KSEG0_BASE;
    c.oa = list_ptr(OA, 0, PS1_KSEG0_BASE);
    c.ia = list_ptr(IA, 0, PS1_KSEG0_BASE);
    c.ob = list_ptr(OB, 0, PS1_KSEG0_BASE);
    c.ib = list_ptr(IB, 0, PS1_KSEG0_BASE);
    c.d = 2;
    c.s = 5;
    c.off = 1;
    return c;
}

/* the list layouts: 0 four separate areas, 1/2/3 in place (A, B, both), 4/5 a shift inside one area (A, B), 6 A writes where B reads, 7 both write the same
 * place, 8 B writes where A reads */
static void layout(Case *c, u32 kind, u32 hi) {
    u32 shifts[] = {4, 8, 12, 16, 0x7C};
    u32 sh_ = shifts[rng() % 5];

    c->oa = list_ptr(OA, 1, hi);
    c->ia = list_ptr(IA, 2, hi);
    c->ob = list_ptr(OB, 3, hi);
    c->ib = list_ptr(IB, 4, hi);
    switch (kind) {
    case 1:
        c->ia = c->oa;
        break;
    case 2:
        c->ib = c->ob;
        break;
    case 3:
        c->ia = c->oa;
        c->ib = c->ob;
        break;
    case 4:
        c->ia = c->oa;
        c->oa = c->ia + ((rng() & 1u) ? sh_ : (u32)-(s32)sh_);
        break;
    case 5:
        c->ib = c->ob;
        c->ob = c->ib + ((rng() & 1u) ? sh_ : (u32)-(s32)sh_);
        break;
    case 6:
        c->oa = c->ib;
        break;
    case 7:
        c->ob = c->oa;
        break;
    case 8:
        c->ob = c->ia;
        break;
    default:
        break;
    }
}

void functest_func_8002D320(void) {
    static const u32 EDGE_N[] = {0, 1, 2, 3, 7, 8, 16, 255};
    static const u32 OFFS[] = {0u, 1u, 0xFFFFFFFFu, SIGN_BIT, 0x7FFFFFFFu, 0x12345678u, 0xFFFF0000u, 0x0000FFFFu};
    static const u32 IDX[] = {0, 1, 2, 3, 0x13, 0x27, 0x28, 0xFF, 0x100, 0x7FFF, 0x8000, 0xFFFF};
    enum { NN = sizeof(EDGE_N) / sizeof(EDGE_N[0]), NO = sizeof(OFFS) / sizeof(OFFS[0]), NI = sizeof(IDX) / sizeof(IDX[0]) };
    Case c;
    u32 i, j, k, kind;

    memcpy(sh, ps1ram, PS1_RAM_SIZE);
    ncases = nbig = nbyconstruct = 0;

    /* every pair of the counts' edge values (na, nb), every offset edge, the four areas apart: the loops' trip counts and the wrapping sum; the counts'
     * upper 16 bits random (ignored) */
    for (i = 0; i < NN; i++)
        for (j = 0; j < NN; j++)
            for (k = 0; k < NO; k++) {
                c = base_case();
                c.counts = EDGE_N[i] | (EDGE_N[j] << 8) | (rng() & 0xFFFF0000u);
                c.off = OFFS[k];
                c.d = (i + j) % 7;
                c.s = (i * 3 + k) % 9;
                run_case(&c);
            }

    /* a list address that is no RAM address next to a zero count: only loaded by the asm, never translated by the C */
    for (i = 0; i < 4; i++) {
        c = base_case();
        c.counts = ((i & 1u) ? 0u : 3u) | (((i & 2u) ? 0u : 2u) << 8);
        if (!(c.counts & 0xFFu)) {
            c.oa = BAD_PTR;
            c.ia = (PS1_KSEG0_BASE + PS1_RAM_SIZE); /* the first address past RAM */
        }
        if (!(c.counts & 0xFF00u)) {
            c.ob = 0x7FFFFFFFu;
            c.ib = BAD_PTR;
        }
        c.off = 0x40u + i;
        run_case(&c);
    }

    /* the record indices at their edges (every pair, destination x source): the 16-bit fields at their real offsets, the 0x14 stride, the mask and the
     * shift; the equal pair is the same record for both */
    for (i = 0; i < NI; i++)
        for (j = 0; j < NI; j++) {
            c = base_case();
            c.d = IDX[i];
            c.s = IDX[j];
            c.counts = 3u | (2u << 8) | (rng() & 0xFFFF0000u);
            c.off = OFFS[(i + j) % NO];
            run_case(&c);
            if (i == j) {
                c.counts = 5u | (1u << 8);
                c.off = rng();
                run_case(&c);
            }
        }
    FT_CHECK(nbig >= 100);

    /* neighbouring indices (the fields of record d are the first words of the slot d + 1: no two triples touch) */
    for (i = 0; i < 12; i++) {
        c = base_case();
        c.d = i;
        c.s = i + 1;
        c.counts = (i + 1) | ((12 - i) << 8);
        c.off = rng();
        run_case(&c);
        c.d = i + 1;
        c.s = i;
        run_case(&c);
    }

    /* the layouts: in place, shifted lists, A writing where B reads, both writing one place, B writing where A reads; counts small and edge, both KSEG
     * windows for the addresses */
    for (kind = 0; kind <= 8; kind++)
        for (i = 0; i < 60; i++) {
            c = base_case();
            u32 hi;

            c.model_hi = rhi();
            c.tab_hi = rhi();
            hi = rhi();
            layout(&c, kind, hi);
            c.counts = rcounts_small();
            c.d = rng() % SMALL_IDX;
            c.s = rng() % SMALL_IDX;
            c.off = (i % 4 == 0) ? OFFS[i % NO] : rng();
            run_case(&c);
        }

    /* random cases: small indices mostly, random counts (0..255 now and then), random offsets, any KSEG window, any list layout */
    for (i = 0; i < 6000; i++) {
        c = base_case();
        u32 kind_r, hi;

        c.model_hi = rhi();
        c.tab_hi = rhi();
        kind_r = (rng() % 3 == 0) ? rng() % 9 : 0;
        hi = rhi();
        layout(&c, kind_r, hi);
        c.counts = rcounts_wide();
        c.d = ridx();
        c.s = ridx();
        c.off = roff();
        c.off = (c.off < 8 && (rng() & 1u) == 0) ? OFFS[c.off] : c.off;
        run_case(&c);
    }
    FT_CHECK(ncases > 7000 && nbyconstruct > ncases / 2);
    full_compare("final");

    /* output list A lying on the destination's list-B address word (v 0) or on the source's (v 1): the asm loaded both addresses before loop A */
    for (k = 0; k < 2; k++) {
        u32 dst, srcr, new_w = list_ptr(k ? IB : OB, 8, PS1_KSEG0_BASE), off = 0x100u, bad = 0;
        int ok;

        c = base_case();
        c.d = 2;
        c.s = 5;
        dst = TAB + c.d * 0x14u;
        srcr = TAB + c.s * 0x14u;
        c.counts = 1u | (2u << 8);
        c.oa = PS1_KSEG0_BASE + (k ? srcr : dst) + 0x1Cu; /* entry 0 of A: its word 0 is that record's B address, word 1 the next word */
        c.off = off;
        fill_random(LISTS, LISTS_LEN);
        fill_random(TAB, TAB_WIN);
        wr32(ps1ram, MODEL + 0x70, PS1_KSEG0_BASE + TAB);
        wr32(ps1ram, dst + 0x14u, c.counts);
        wr32(ps1ram, dst + 0x18u, c.oa);
        wr32(ps1ram, dst + 0x1Cu, c.ob); /* the original B addresses, which the asm loaded before loop A */
        wr32(ps1ram, srcr + 0x18u, c.ia);
        wr32(ps1ram, srcr + 0x1Cu, c.ib);
        wr32(ps1ram, strip(c.ia), new_w - off); /* A's input word 0: loop A will store new_w on the address word, where a late read would find it */
        memcpy(sh, ps1ram, PS1_RAM_SIZE);
        asm_model(sh, PS1_KSEG0_BASE + MODEL, (c.s << 16) | c.d, off);
        func_8002D320(PS1_KSEG0_BASE + MODEL, (c.s << 16) | c.d, (s32)off);
        ok = memcmp(ps1ram, sh, PS1_RAM_SIZE) == 0;
        if (!ok) {
            for (bad = 0; bad < PS1_RAM_SIZE; bad++)
                if (ps1ram[bad] != sh[bad])
                    break;
            fprintf(stderr, "func_8002D320: A's output on the %s's B address word: first difference at 0x%X (got 0x%02X want 0x%02X): the C read B's addresses after loop A\n",
                    k ? "source" : "destination", bad, ps1ram[bad], sh[bad]);
        }
        FT_CHECK(ok);
    }
}
