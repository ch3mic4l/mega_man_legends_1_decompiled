/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the symbols and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Screen_curtain_draw` (src/main/game_800155A4.c, 324 bytes): the two black screen-curtain quads (called by Game_over_state's step 1). The asm is Screen_curtain_draw.s of the matching build's split; no argument,
 * no callee but the library's AddPrim:
 *
 *   - the primitive cursor is the word at scratchpad 0x70 (s0); the first packet is at s0, the second at s0 + 0x28 (the packets are 0x28 bytes apart, only the first 0x18 are written), the cursor is
 *     stored back advanced by 0x50 (the last store); D = the halfword Screen_curtain_gap (lhu, read afresh before each use);
 *   - packet 1: byte +3 the length 5, +7 the code 0x28 (read back, ANDed with 0xFD, stored: it stays 0x28), +4/+5/+6 the colour 0 0 0, halfwords x0 +8 = 0, y0 +0xA = 0, x1 +0xC = 0x140, y1 +0xE = 0,
 *     x2 +0x10 = 0, y2 +0x12 = 0x78 - D, x3 +0x14 = 0x140, y3 +0x16 = 0x78 - D (the low 16 bits of the subtraction);
 *   - packet 2: the same length, code and colour, x0 = 0, y0 +0xA = D + 0x77, x1 = 0x140, y1 +0xE = D + 0x77, x2 = 0, y2 = 0xF0, x3 = 0x140, y3 = 0xF0 (the low 16 bits of the sums);
 *   - each packet is linked with AddPrim into the entry at +0x74 of the display buffer whose address is the word D_80098934 (read again for the second): the packet's 24-bit link becomes the entry's
 *     link, the entry's link the packet's address (length bytes kept), so the entry ends pointing at packet 2, which points at packet 1, which points at the old link;
 *   - nothing else is written (the whole of RAM and of the scratchpad are compared).
 *
 * Expectations: (1) literal rows (hand-derived packets for several D, including the edges 0, 0x78, 0x79, 0xFFFF where the sums wrap); (2) `construct()`: the packets built field by field with the libgpu
 * macros on the entry's bytes, the links with the libgpu accessors (C6); (3) `model()`: the asm's stores in its own order. The C is compared with all three (the rows with each); (4) the far-store
 * controls of the whole-image comparison; (5) the flawed models (`F_*`), each rejected on at least three runs. Synthetic data in `ps1ram`: the packets and the display buffer at several places (4-aligned,
 * one packet pair ending at the last byte of RAM), random old contents in both windows, the entry's old link and length byte random including 0, PSX_OT_END and 0xFF. Not covered: a packet overlapping the
 * display buffer entry, the pointer word or D (the C and the asm would both read what they just wrote), a display-buffer word in the KSEG1 view. The cursor in the KSEG1 view is covered (every fifth random case): the asm advances it as it is and the C does the same
 * (it computes the cursor as an integer, unlike Title_draw_lower_quads, which stores a KSEG0 address back). */
#include "chain.h"
#include "fullmem.h"

#include "memmap.h"
#include "actorhelpers.h"
#include "psyq/libgpu.h"

#include <stdint.h>
#include <stdlib.h>

/* The shared declaration (actorhelpers.h) is the void(void) function the definition and its caller use. */
#define FT_SAME_TYPE(a, b) __builtin_types_compatible_p(__typeof__(a), __typeof__(b))
_Static_assert(FT_SAME_TYPE(Screen_curtain_draw, void(void)), "Screen_curtain_draw vs its declaration");

#define OFF_PTR 0x00098934u /* D_80098934: the display buffer's address */
#define OFF_D 0x000C1B18u   /* Screen_curtain_gap */
#define SP_CUR 0x70u        /* scratchpad word: the primitive cursor */
#define OT_ENT 0x74u        /* the entry in the display buffer */
#define PWIN 0x50u          /* the two packets, 0x28 apart */
#define DWIN 0x78u          /* the display buffer's compared head */

static u32 rr32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void rw32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void rw16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ps1ram + off, &h, 2);
}
static u32 rr16(u32 off) {
    u16 h;

    memcpy(&h, ps1ram + off, 2);
    return h;
}
static u32 get32(const u8 *p) {
    u32 v;

    memcpy(&v, p, 4);
    return v;
}
static void put32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void put16(u8 *p, u32 v) {
    u16 h = (u16)v;

    memcpy(p, &h, 2);
}

static u32 tag_link(u32 w) {
    return getaddr(&w);
}
static u32 tag_with_link(u32 w, u32 link) {
    setaddr(&w, link);
    return w;
}
static u32 make_tag(u32 len, u32 link) {
    u32 w = 0;

    setlen(&w, len);
    setaddr(&w, link);
    return w;
}

enum {
    F_NONE,
    F_TOP_Y2,   /* y2 of the top bar: 0x77 - D */
    F_TOP_Y3,   /* y3 of the top bar: 0x78 (D ignored) */
    F_BOT_Y0,   /* y0 of the bottom bar: D + 0x78 */
    F_BOT_Y1,   /* y1 of the bottom bar: D */
    F_BOT_Y2,   /* y2 of the bottom bar: 0xEF */
    F_X1,       /* x1 of the bottom bar: 0x13F */
    F_LEN,      /* length 4 in the bottom bar */
    F_CODE,     /* code 0x2C in the top bar (0x2A would be cleared by the AND with 0xFD) */
    F_RGB,      /* the red byte of the bottom bar 1 */
    F_SLOT,     /* the bottom bar linked into the entry at +0x70 */
    F_STRIDE,   /* the bottom bar at +0x24 */
    F_CURSOR,   /* the cursor advanced by 0x50 -> 0x48 */
    F_ORDER,    /* the bars written in the other order (the bottom one at the first position) */
    F_Y0BYTE,   /* y0 of the bottom bar stored as a byte */
    F_NOCUR,    /* the cursor not stored back */
    F_PAD,      /* a stray store into the top bar's pad halfword +0x18 */
    F_Y1SWAP,   /* y1 and y3 of the top bar swapped for D-dependent values: y1 = 0x78 - D */
    F_LINKKEEP, /* the top bar keeps its old link instead of taking the entry's */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

typedef struct {
    unsigned low, high;
} Stat;

static void model(Stat *st) {
    u8 *r = ps1ram;
    u32 s0 = get32(g_scratch + SP_CUR);
    u32 q, d, a0, v0, v1;
    int pass;

    d = rr16(OFF_D);
    if (d > 0x78u)
        st->high++;
    else
        st->low++;
    for (pass = 0; pass < 2; pass++) {
        int bottom = FL(F_ORDER) ? 1 - pass : pass;

        q = (s0 & PS1_RAM_MASK);
        if (bottom == 0) {
            r[q + 3] = 5;
            r[q + 7] = FL(F_CODE) ? 0x2C : 0x28;
            rw16(q + 8, 0);
            rw16(q + 0xA, 0);
            rw16(q + 0xC, 0x140);
            rw16(q + 0xE, 0);
            rw16(q + 0x10, 0);
            v0 = rr16(OFF_D);
            rw16(q + 0x14, 0x140);
            rw16(q + 0x12, FL(F_TOP_Y2) ? 0x77u - v0 : 0x78u - v0);
            a0 = rr16(OFF_D);
            v0 = r[q + 7];
            r[q + 4] = 0;
            r[q + 5] = 0;
            r[q + 6] = 0;
            v0 &= 0xFDu;
            v1 = FL(F_TOP_Y3) ? 0x78u : 0x78u - a0;
            r[q + 7] = (u8)v0;
            if (FL(F_PAD))
                rw16(q + 0x18, 0x1234);
            a0 = rr32(OFF_PTR);
            rw16(q + 0x16, v1);
            if (FL(F_Y1SWAP))
                rw16(q + 0xE, 0x78u - rr16(OFF_D));
        } else {
            r[q + 3] = FL(F_LEN) ? 4 : 5;
            r[q + 7] = 0x28;
            rw16(q + 8, 0);
            v0 = rr16(OFF_D);
            v1 = r[q + 7];
            rw16(q + 0xC, FL(F_X1) ? 0x13Fu : 0x140u);
            v0 += FL(F_BOT_Y0) ? 0x78u : 0x77u;
            rw16(q + 0xA, FL(F_Y0BYTE) ? (v0 & 0xFFu) : v0);
            v0 = 0xF0;
            a0 = rr16(OFF_D);
            v1 &= 0xFDu;
            rw16(q + 0x10, 0);
            rw16(q + 0x12, FL(F_BOT_Y2) ? 0xEFu : 0xF0u);
            rw16(q + 0x14, 0x140);
            rw16(q + 0x16, 0xF0);
            r[q + 4] = FL(F_RGB) ? 1 : 0;
            r[q + 5] = 0;
            r[q + 6] = 0;
            r[q + 7] = (u8)v1;
            a0 += 0x77u;
            rw16(q + 0xE, FL(F_BOT_Y1) ? rr16(OFF_D) : a0);
            a0 = rr32(OFF_PTR);
        }
        {
            u32 ent = (a0 & PS1_RAM_MASK) + (FL(F_SLOT) && bottom ? 0x70u : OT_ENT);
            u32 pk = s0;
            u32 ot = rr32(ent), pt = rr32(q);

            if (FL(F_LINKKEEP) && bottom == 0)
                rw32(q, tag_with_link(pt, tag_link(pt)));
            else
                rw32(q, tag_with_link(pt, tag_link(ot)));
            rw32(ent, tag_with_link(ot, pk));
        }
        if (FL(F_STRIDE) && pass == 0)
            s0 += 0x24u;
        else
            s0 += 0x28u;
    }
    if (FL(F_CURSOR))
        s0 -= 8;
    if (!FL(F_NOCUR))
        put32(g_scratch + SP_CUR, s0);
}

static u32 cur_base = PS1_KSEG0_BASE; /* the view of the cursor word: KSEG0, or KSEG1 in some cases */

/* ---- the independent construction, on an image ---- */
static void construct(FmImg *im, u32 pr, u32 db, u32 dval) {
    POLY_F4 a, b;
    u32 ot = get32(im->ram + db + OT_ENT), ta, tb;
    s16 yt = (s16)(0x78 - dval), yb = (s16)(dval + 0x77);

    memcpy(&a, im->ram + pr, sizeof(a));
    memcpy(&b, im->ram + pr + 0x28, sizeof(b));
    setPolyF4(&a);
    setRGB0(&a, 0, 0, 0);
    setXY4(&a, 0, 0, 0x140, 0, 0, yt, 0x140, yt);
    setPolyF4(&b);
    setRGB0(&b, 0, 0, 0);
    setXY4(&b, 0, yb, 0x140, yb, 0, 0xF0, 0x140, 0xF0);
    memcpy(&ta, &a, 4);
    memcpy(&tb, &b, 4);
    ta = tag_with_link(ta, tag_link(ot));
    ot = tag_with_link(ot, cur_base + pr);
    tb = tag_with_link(tb, tag_link(ot));
    ot = tag_with_link(ot, cur_base + pr + 0x28);
    memcpy(&a, &ta, 4);
    memcpy(&b, &tb, 4);
    memcpy(im->ram + pr, &a, sizeof(a));
    memcpy(im->ram + pr + 0x28, &b, sizeof(b));
    put32(im->ram + db + OT_ENT, ot);
    put32(im->scr + SP_CUR, cur_base + pr + PWIN);
}

/* ---- running ---- */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static Stat tot;
static u32 cur_pr, cur_db, cur_d;

static void run_both(Stat *st) {
    fm_save(&im_entry);
    flaw = F_NONE;
    memset(st, 0, sizeof(*st));
    model(st);
    fm_save(&im_m);
    fm_load(&im_entry);
    Screen_curtain_draw();
    fm_save(&im_c);
    fm_load(&im_entry);
}

static void run_flawed(int f) {
    Stat junk;

    flaw = f;
    memset(&junk, 0, sizeof(junk));
    model(&junk);
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (!fm_equal(&im_f, &im_c))
        rej[f]++;
}

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

/* place the fixtures: packets at `pr`, the display buffer at `db`, D, the entry's old tag, the random old windows */
static void setup(u32 pr, u32 db, u32 dval, u32 oldlink, u32 oldlen) {
    u32 i;

    fm_load(&im_base);
    for (i = 0; i < PWIN; i++)
        ps1ram[pr + i] = (u8)rng();
    for (i = 0; i < DWIN; i++)
        ps1ram[db + i] = (u8)rng();
    rw32(db + OT_ENT, make_tag(oldlen, oldlink));
    rw32(OFF_PTR, PS1_KSEG0_BASE + db);
    rw16(OFF_D, dval);
    put32(g_scratch + SP_CUR, cur_base + pr);
    cur_pr = pr;
    cur_db = db;
    cur_d = dval;
}

/* ---- the literal rows ---- */
typedef struct {
    u32 d, yt, yb, oldlink, oldlen, pr, db;
} Row;

static const Row rows[] = {
    {0x0010, 0x0068, 0x0087, 0x123456, 0x07, 0x00100000, 0x00180000},
    {0x0000, 0x0078, 0x0077, 0x000000, 0x00, 0x00020040, 0x000C0C48},
    {0x0078, 0x0000, 0x00EF, PSX_OT_END, 0xFF, 0x001FFFB0, 0x00100800},
    {0x0079, 0xFFFF, 0x00F0, 0x800000, 0x09, 0x00078004, 0x001A0000},
    {0xFFFF, 0x0079, 0x0076, 0x000001, 0x80, 0x00150000, 0x00040000},
    {0x8000, 0x8078, 0x8077, 0xABCDEF, 0x01, 0x001EFFA0, 0x00100028},
};

static void literal_want(FmImg *im, const Row *r) {
    static const u8 top[20] = {0, 0, 0, 0x28, 0, 0, 0, 0, 0x40, 0x01, 0, 0, 0, 0, 0, 0, 0x40, 0x01, 0, 0};
    static const u8 bot[20] = {0, 0, 0, 0x28, 0, 0, 0, 0, 0x40, 0x01, 0, 0, 0, 0, 0xF0, 0, 0x40, 0x01, 0xF0, 0};
    u8 *a = im->ram + r->pr, *b = im->ram + r->pr + 0x28;

    memcpy(a + 4, top, 4); /* PS1-layout */
    memcpy(a + 8, top + 4, 16); /* PS1-layout */
    put16(a + 0x12, r->yt); /* PS1-layout */
    put16(a + 0x16, r->yt); /* PS1-layout */
    memcpy(b + 4, bot, 4); /* PS1-layout */
    memcpy(b + 8, bot + 4, 16); /* PS1-layout */
    put16(b + 0xA, r->yb); /* PS1-layout */
    put16(b + 0xE, r->yb); /* PS1-layout */
    /* tags: packet 1 -> the old link; packet 2 -> packet 1; the entry -> packet 2 (its length byte kept) */
    put32(a, (5u << 24) | r->oldlink);
    put32(b, (5u << 24) | r->pr);
    put32(im->ram + r->db + OT_ENT, (r->oldlen << 24) | (r->pr + 0x28));
    put32(im->scr + SP_CUR, PS1_KSEG0_BASE + r->pr + 0x50u);
}

static int row_run(const Row *r, unsigned idx) {
    static Stat st;
    FmImg *w = &im_want;
    int ok, f;

    cur_base = PS1_KSEG0_BASE;
    setup(r->pr, r->db, r->d, r->oldlink, r->oldlen);
    run_both(&st);
    fm_copy(w, &im_entry);
    literal_want(w, r);
    ok = !fm_cmp("row", "the C", w, &im_c) && !fm_cmp("row", "the model", w, &im_m);
    {
        static FmImg cons;

        fm_copy(&cons, &im_entry);
        construct(&cons, r->pr, r->db, r->d);
        ok = ok && !fm_cmp("row", "the construction", w, &cons);
    }
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Screen_curtain_draw: row %u (D 0x%X) failed\n", idx + 1, r->d);
    }
    FT_CHECK(ok);
    count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    return ok;
}

/* ---- random cases ---- */
static int overlaps(u32 a0, u32 a1, u32 b0, u32 b1) {
    return a0 < b1 && b0 < a1;
}

static void run_case(void) {
    static Stat st;
    static const u32 dset[] = {0, 1, 0x10, 0x77, 0x78, 0x79, 0xFF, 0x100, 0x7FFF, 0x8000, 0xFFFF};
    static const u32 lset[] = {0u, PSX_OT_END, 1u, 0x800000u, 0x123456u, 0xFF0000u};
    u32 pr, db, dval, link, len;
    int ok, f;

    do {
        pr = 0x00020000u + ((rng() % 0x1DFFB0u) & ~3u);
        if (n_cases % 29 == 0)
            pr = 0x001FFFB0u;
        db = 0x00020000u + ((rng() % 0x1DFF00u) & ~3u);
    } while (overlaps(pr, pr + PWIN, db, db + DWIN) || overlaps(pr, pr + PWIN, OFF_PTR, OFF_PTR + 4) || overlaps(pr, pr + PWIN, OFF_D, OFF_D + 2) ||
             overlaps(db, db + DWIN, OFF_PTR, OFF_PTR + 4) || overlaps(db, db + DWIN, OFF_D, OFF_D + 2));
    dval = rng() % 4 == 0 ? (rng() & 0xFFFFu) : dset[rng() % (sizeof(dset) / sizeof(dset[0]))];
    link = rng() % 3 == 0 ? (rng() & PSX_TAG_ADDR_MASK) : lset[rng() % (sizeof(lset) / sizeof(lset[0]))];
    len = rng() % 3 == 0 ? (rng() & 0xFFu) : ((rng() & 1) ? 0u : 0xFFu);
    cur_base = n_cases % 5 == 4 ? PS1_KSEG1_BASE : PS1_KSEG0_BASE;
    setup(pr, db, dval, link, len);
    run_both(&st);
    ok = fm_equal(&im_c, &im_m);
    if (!ok) {
        fprintf(stderr, "Screen_curtain_draw: random case %u (packets 0x%X, buffer 0x%X, D 0x%X): the C and the model differ\n", n_cases, pr, db, dval);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    fm_copy(&im_want, &im_entry);
    construct(&im_want, pr, db, dval);
    ok = fm_equal(&im_c, &im_want);
    if (!ok) {
        fprintf(stderr, "Screen_curtain_draw: random case %u (packets 0x%X, buffer 0x%X, D 0x%X): the C differs from the construction\n", n_cases, pr, db, dval);
        (void)fm_cmp("random case", "the C", &im_want, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    tot.low += st.low;
    tot.high += st.high;
    if (n_cases % 8 == 0)
        count_far();
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        run_flawed(f);
    n_cases++;
}

void functest_Screen_curtain_draw(void) {
    static FmImg saved;
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    ch_seed(0x16E90u);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    for (i = 0; i < 4000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80016E90 counts: cases %u D<=0x78 %u D>0x78 %u\n", n_cases, tot.low, tot.high);
    FT_CHECK(n_bad == 0);
    FT_CHECK(tot.low > 500 && tot.high > 500);
    FT_CHECK(n_far > 500 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Screen_curtain_draw: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Screen_curtain_draw: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
