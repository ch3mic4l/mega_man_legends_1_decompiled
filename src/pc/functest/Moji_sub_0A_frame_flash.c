/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag bits and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Moji_sub_0A_frame_flash` (src/main/collide_moji_hud.c, 644 bytes, the window frame's flash: draw handler Moji_frame_draw_handlers[10], m7-card-t9zd): one MojiSlot
 * (include/mojislot.h) in. The asm is Moji_sub_0A_frame_flash.s of the matching build's split, in the order of its accesses (s = the slot, "sp" = the primitive write pointer, the word at
 * scratchpad 0x70, "db" = the word D_80098934, the display buffer's address):
 *   - the quad: v = sp; sp := v + 0x18; slot[0x98] := v; byte v+3 := 5; then through slot[0x98] (read again for each store): byte +7 := 0x28, byte +7 := byte +7 | 2, bytes
 *     +4, +5, +6 := the slot's bytes +0xB0, +0xB1, +0xB2;
 *   - a DR_MODE: m1 = sp; sp := m1 + 0xC; SetDrawMode(m1, 0, 0, GetTPage(0, 0, 0x3C0, 0x100), NULL) = tag length 2, word +4 = 0xE1000000 | 0x1F, word +8 = 0 (the PC build's HLE, run for
 *     real); the link of m1 into the layer's ordering table (layer = the signed byte +0x3D): tag := (tag & 0xFF000000) | (entry & 0xFFFFFF), then entry := (entry & 0xFF000000) |
 *     (m1 & 0xFFFFFF), the entry being the word at db + 0x70 + 4 * layer;
 *   - the eight vertex halfwords: the halfword at slot +0x88 + 2k to the halfword at (slot[0x98] + 8 + 2k), k = 0..7 (x0, y0, x1, y1, x2, y2, x3, y3);
 *   - the link of the quad (db kept from the first link);
 *   - a second DR_MODE m2 with the texture page GetTPage(0, 2, 0x3C0, 0x100) = 0x5F (word +4 = 0xE100005F), db read again, and its link.
 * Two independent expectations: (1) the literal rows (hand-derived complete images: the entry image plus exactly the row's stores; the layer -128..127, KSEG1 pointers, the colour bytes
 * and the corners at their edges); (2) `model()`, the asm's sequence on a shadow of the RAM and the scratchpad, on seeded random cases. Neither calls the C. The model is checked
 * against every literal row; the whole RAM and the whole scratchpad are compared after every call, with the far-store controls (RAM +0x1F0010, scratchpad +0x1F00) that the
 * comparison must reject, and the flawed models F_* (each does one thing the way a careless reading of the asm would) must each differ from the C on several runs.
 * Fixture bounds (what is NOT varied): the slot, the primitive buffer, the ordering-table window around the display buffer and the display-buffer word do not overlap (the asm reads
 * slot[0x98] and the display buffer word again before each store; with the regions disjoint the order of those reads does not show, and the C may keep a pointer in a register, as the
 * other message-window tests of this directory pin the same way); the display buffer is at one of three places, in its KSEG0 or KSEG1 form; the primitive buffer is one 0x100-byte window,
 * its write pointer 4-aligned (KSEG0 or KSEG1); everything else in RAM and the scratchpad is random data the function must not touch.
 * The final write pointer of a KSEG1 start comes back in its KSEG0 form (the C's PS1_A after the first DR_MODE; the same address): the rows and the model expect that form, as the other
 * message-window tests do. */
#include "chain.h"
#include "fullmem.h"

#include "mojislot.h"
#include "psyq/libgpu.h"
#include "memmap.h"
#include "wraps.h"

/* the function is a handler of the draw table Moji_draw_handlers (src/main/collide_moji_hud.c): the one handler type MojiDrawFn */
_Static_assert(FT_SAME_TYPE(Moji_sub_0A_frame_flash, MojiDrawFn), "Moji_sub_0A_frame_flash vs MojiDrawFn");

#define TOPB (~(u32)PSX_TAG_ADDR_MASK) /* the tag word's length byte */
#define LOW24 ((u32)PSX_TAG_ADDR_MASK)
#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))
#define PS1K1(off) (0xA0000000u | (off))
#define OFF_DB 0x00098934u /* D_80098934 */
#define SP70 0x70u
#define PRW 0x00160000u /* the primitive buffer window */
#define PRW_LEN 0x100u
#define DBLO 0x200u /* the ordering-table window starts this far below the buffer */
#define DBW 0x500u
#define SLOT_BASE 0x00130000u

enum {
    F_NONE,
    F_CODE_NO_ST,   /* byte +7 := 0x28 only (no | 2) */
    F_LEN_4,        /* byte +3 := 4 */
    F_RGB_SWAP,     /* +4 and +6 swapped */
    F_RGB_B1,       /* +6 := the byte +0xB1 */
    F_QUAD_ADV_14,  /* the quad takes 0x14 bytes */
    F_MODE_ADV_10,  /* a DR_MODE takes 0x10 bytes */
    F_TPAGE_FIRST2, /* the first DR_MODE has the transparency mode 2 */
    F_TPAGE_SECOND0,/* the second DR_MODE has the transparency mode 0 */
    F_LAYER_UNS,    /* the layer byte is unsigned */
    F_LAYER_X2,     /* the table entry is db + 0x70 + 2 * layer */
    F_V_XY_SWAP,    /* the vertex halfwords x and y of a pair swapped */
    F_V7_MISSING,   /* the last vertex halfword not stored */
    F_V_ORIGIN,     /* the vertices are at +0xC.. instead of +8 */
    F_LINK_NO_MASK, /* the entry := the whole address, not its low 24 bits */
    F_TAG_KEEP_ADDR,/* the tag keeps its own address bits (no entry link in it) */
    F_NO_LINK_M1,   /* the first DR_MODE is not linked */
    F_NO_LINK_Q,    /* the quad is not linked */
    F_NO_LINK_M2,   /* the second DR_MODE is not linked */
    F_ORDER_Q_M1,   /* the quad is linked before the first DR_MODE */
    F_M2_CODE1,     /* the second DR_MODE's word +8 is 0xE2000000 */
    F_SP_NOT_SAVED, /* the write pointer is not stored back */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

static FmImg im_base, im_entry, im_c, im_m, im_want, saved;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static unsigned st_k1, st_neg, st_min, st_max, st_db[3];

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void w32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static void w16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ps1ram + off, &h, 2);
}
static u32 rd16(u32 off) {
    u16 h;

    memcpy(&h, ps1ram + off, 2);
    return h;
}
static u32 rd_sp(void) {
    u32 v;

    memcpy(&v, g_scratch + SP70, 4);
    return v;
}
static void w_sp(u32 v) {
    memcpy(g_scratch + SP70, &v, 4);
}
/* the image offset of a KSEG0/KSEG1 address */
static u32 ro(u32 a) {
    return a & 0x1FFFFFFFu;
}

/* the link of the packet at the PS1 address `pa` into the layer's entry of the buffer `db` (asm: tag, entry, store the tag; entry again, store the entry) */
static void link_pkt(u32 s, u32 pa, u32 db) {
    s32 layer = FL(F_LAYER_UNS) ? (s32)ps1ram[s + 0x3D] : (s32)(s8)ps1ram[s + 0x3D];
    u32 e = ro(db + 0x70u + (u32)(layer * (FL(F_LAYER_X2) ? 2 : 4)));
    u32 tag = rd32(ro(pa)), ent = rd32(e);

    w32(ro(pa), FL(F_TAG_KEEP_ADDR) ? tag : (tag & TOPB) | (ent & LOW24));
    ent = rd32(e);
    w32(e, (ent & TOPB) | (FL(F_LINK_NO_MASK) ? pa : (pa & LOW24)));
}

static void set_mode(u32 pa, u32 tpage, int second) {
    ps1ram[ro(pa) + 3] = 2;
    w32(ro(pa) + 4, 0xE1000000u | tpage);
    w32(ro(pa) + 8, FL(F_M2_CODE1) && second ? 0xE2000000u : 0u);
}

/* the model: the asm in its order of access; s = the slot's RAM offset */
static void model(u32 s) {
    u32 sp = rd_sp(), v, m1, m2, db, q, k;
    u32 t1 = FL(F_TPAGE_FIRST2) ? 0x5Fu : 0x1Fu, t2 = FL(F_TPAGE_SECOND0) ? 0x1Fu : 0x5Fu;

    v = sp;
    sp = v + (FL(F_QUAD_ADV_14) ? 0x14u : 0x18u);
    w32(s + 0x98, v);
    ps1ram[ro(v) + 3] = FL(F_LEN_4) ? 4 : 5;
    q = rd32(s + 0x98);
    ps1ram[ro(q) + 7] = 0x28;
    q = rd32(s + 0x98);
    ps1ram[ro(q) + 7] = (u8)(ps1ram[ro(q) + 7] | (FL(F_CODE_NO_ST) ? 0 : 2));
    q = rd32(s + 0x98);
    ps1ram[ro(q) + 4] = FL(F_RGB_SWAP) ? ps1ram[s + 0xB2] : ps1ram[s + 0xB0];
    q = rd32(s + 0x98);
    ps1ram[ro(q) + 5] = ps1ram[s + 0xB1];
    q = rd32(s + 0x98);
    ps1ram[ro(q) + 6] = FL(F_RGB_SWAP) ? ps1ram[s + 0xB0] : FL(F_RGB_B1) ? ps1ram[s + 0xB1] : ps1ram[s + 0xB2];
    m1 = sp;
    sp = m1 + (FL(F_MODE_ADV_10) ? 0x10u : 0xCu);
    set_mode(m1, t1, 0);
    db = rd32(OFF_DB);
    if (FL(F_ORDER_Q_M1)) {
        /* the vertices and the quad link first (a flawed order of the links; the vertices below are stored later, the link only needs the tag) */
        link_pkt(s, rd32(s + 0x98), db);
    } else if (!FL(F_NO_LINK_M1)) {
        link_pkt(s, m1, db);
    }
    for (k = 0; k < 8; k++) {
        u32 qv = rd32(s + 0x98), val = rd16(s + 0x88 + 2 * (FL(F_V_XY_SWAP) ? (k ^ 1u) : k));

        if (FL(F_V7_MISSING) && k == 7)
            continue;
        w16(ro(qv) + (FL(F_V_ORIGIN) ? 0xCu : 8u) + 2 * k, val);
    }
    if (FL(F_ORDER_Q_M1)) {
        if (!FL(F_NO_LINK_M1))
            link_pkt(s, m1, db);
    } else if (!FL(F_NO_LINK_Q)) {
        link_pkt(s, rd32(s + 0x98), db);
    }
    m2 = sp;
    sp = m2 + (FL(F_MODE_ADV_10) ? 0x10u : 0xCu);
    set_mode(m2, t2, 1);
    db = rd32(OFF_DB);
    if (!FL(F_NO_LINK_M2))
        link_pkt(s, m2, db);
    if (!FL(F_SP_NOT_SAVED))
        w_sp(PS1(ro(sp))); /* the PC build's PS1_A rebuilds the pointer's KSEG0 form after the first DR_MODE; the asm keeps the pointer's own form (the same address) */
}

typedef struct {
    u32 slot;       /* RAM offset */
    u32 sp;         /* the write pointer (a PS1 address) */
    u32 dbi;        /* index of the display buffer place */
    int db_k1;      /* the buffer word in its KSEG1 form */
    u32 layer;      /* the byte +0x3D */
    u32 rgb;        /* bytes +0xB0, +0xB1, +0xB2 packed (low byte first) */
    u16 quad[8];
    u32 ent_fill;   /* random garbage over the table entries it touches and the packets' old words */
} Case;

static const u32 kDb[3] = {0x00140000u, 0x00141000u, 0x00150000u};

static void setup(const Case *c) {
    u32 i;
    u32 dba = c->db_k1 ? PS1K1(kDb[c->dbi]) : PS1(kDb[c->dbi]);

    fm_load(&im_base);
    for (i = 0; i < 0x100; i += 4) {
        w32(PRW + i, c->ent_fill * (i + 1) + 0x0F0F1357u);
    }
    for (i = 0; i < DBW; i += 4) {
        w32(kDb[c->dbi] - DBLO + i, (c->ent_fill ^ 0xA5C3E1B7u) * (i + 3) + 0x1111u);
    }
    w32(OFF_DB, dba);
    ps1ram[c->slot + 0x3D] = (u8)c->layer;
    ps1ram[c->slot + 0xB0] = (u8)c->rgb;
    ps1ram[c->slot + 0xB1] = (u8)(c->rgb >> 8);
    ps1ram[c->slot + 0xB2] = (u8)(c->rgb >> 16);
    for (i = 0; i < 8; i++)
        w16(c->slot + 0x88 + 2 * i, c->quad[i]);
    w_sp(c->sp);
}

typedef struct {
    const char *name;
    Case c;
} Row;

/* The fixed rows: the packets sit at the write pointer (the quad), + 0x18 (the first DR_MODE) and + 0x24 (the second). */
static const Row rows[] = {
    {"layer 2, colour 0x112233, the quad (3,4) (5,6) (7,8) (9,10)", {SLOT_BASE, 0, 0, 0, 2, 0x332211, {3, 4, 5, 6, 7, 8, 9, 10}, 0x1234567u}},
    {"layer -128, KSEG1 buffer and write pointer, colour 0xFEFEFE, corners at the edges",
     {SLOT_BASE + 0x100, 0, 1, 1, 0x80, 0xFEFEFEu, {0x8000, 0x7FFF, 0xFFFF, 0, 1, 0xFFFE, 0x1234, 0xEDCB}, 0x7777777u}},
    {"layer 127, colour 0, all corners 0", {SLOT_BASE + 0x200, 0, 2, 0, 0x7F, 0, {0, 0, 0, 0, 0, 0, 0, 0}, 0xFFFFFFFFu}},
    {"layer -1 (0xFF), the write pointer at the window's end", {SLOT_BASE + 0x300, 0, 0, 1, 0xFF, 0x010203, {1, 2, 3, 4, 5, 6, 7, 8}, 0u}},
};

/* The literal image of a case: the entry image with the stores of the asm applied, derived from the packets' addresses without sharing code with `model()`. */
static void put(FmImg *im, u32 off, u32 size, u32 v) {
    if (size == 1)
        im->ram[off] = (u8)v;
    else if (size == 2) {
        u16 h = (u16)v;

        memcpy(im->ram + off, &h, 2);
    } else
        memcpy(im->ram + off, &v, 4);
}
static u32 imrd32(const FmImg *im, u32 off) {
    u32 v;

    memcpy(&v, im->ram + off, 4);
    return v;
}

/* The list view: the entry word before the three links is E0; after m1's link: tag(m1) = (len 2 << 24) | (E0 & 0xFFFFFF), the entry
 * points to m1; after the quad: tag(quad) = (its old top byte 5) | (low 24 bits of the entry = m1's address), the entry points to the quad; after m2: tag(m2) = (2 << 24) | (the quad's address), the
 * entry points to m2. So the list is entry -> m2 -> quad -> m1 -> the old head. */
static void want_image(FmImg *want, const Case *c) {
    u32 dba = c->db_k1 ? PS1K1(kDb[c->dbi]) : PS1(kDb[c->dbi]);
    u32 pq = c->sp, pm1 = c->sp + 0x18, pm2 = c->sp + 0x24;
    s32 layer = (s8)(u8)c->layer;
    u32 e = ro(dba + 0x70u + (u32)(layer * 4));
    u32 e0 = imrd32(want, e), k;

    /* the quad's own bytes */
    put(want, ro(pq) + 3, 1, 5);
    put(want, ro(pq) + 7, 1, 0x2A);
    put(want, ro(pq) + 4, 1, c->rgb & 0xFF);
    put(want, ro(pq) + 5, 1, (c->rgb >> 8) & 0xFF);
    put(want, ro(pq) + 6, 1, (c->rgb >> 16) & 0xFF);
    for (k = 0; k < 8; k++)
        put(want, ro(pq) + 8 + 2 * k, 2, c->quad[k]);
    put(want, c->slot + 0x98, 4, pq);
    /* the DR_MODEs */
    put(want, ro(pm1) + 3, 1, 2);
    put(want, ro(pm1) + 4, 4, 0xE100001Fu);
    put(want, ro(pm1) + 8, 4, 0);
    put(want, ro(pm2) + 3, 1, 2);
    put(want, ro(pm2) + 4, 4, 0xE100005Fu);
    put(want, ro(pm2) + 8, 4, 0);
    /* the list: entry -> m2 -> quad -> m1 -> (the old head E0 & 0xFFFFFF) */
    {
        u32 t_m1 = (imrd32(want, ro(pm1)) & TOPB) | (e0 & LOW24);
        u32 t_q = (imrd32(want, ro(pq)) & TOPB) | (pm1 & LOW24);
        u32 t_m2 = (imrd32(want, ro(pm2)) & TOPB) | (pq & LOW24);

        put(want, ro(pm1), 4, t_m1);
        put(want, ro(pq), 4, t_q);
        put(want, ro(pm2), 4, t_m2);
        put(want, e, 4, (e0 & TOPB) | (pm2 & LOW24));
    }
}

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

static void case_counts(const Case *c) {
    st_k1 += (c->sp >> 29) == 5u;
    st_neg += (s8)(u8)c->layer < 0;
    st_min += (u8)c->layer == 0x80;
    st_max += (u8)c->layer == 0x7F;
    st_db[c->dbi]++;
}

/* run the C and the model on one case; with `check_lit` the literal image too */
static int run_one(const Case *c, const char *name, int literal) {
    int ok = 1;

    setup(c);
    fm_save(&im_entry);
    Moji_sub_0A_frame_flash(PS1_P(MojiSlot, PS1(c->slot)));
    fm_save(&im_c);
    fm_load(&im_entry);
    model(c->slot);
    fm_save(&im_m);
    fm_copy(&im_want, &im_entry);
    want_image(&im_want, c);
    {
        u32 spnew = PS1(ro(c->sp + 0x30u));

        memcpy(im_want.scr + SP70, &spnew, 4);
    }
    if (literal) {
        ok = !fm_cmp(name, "the C", &im_want, &im_c) && !fm_cmp(name, "the model", &im_want, &im_m);
        if (!ok)
            fx_fail++;
    } else {
        ok = fm_equal(&im_c, &im_m) && fm_equal(&im_want, &im_c);
        if (!ok) {
            n_bad++;
            fprintf(stderr, "Moji_sub_0A_frame_flash: %s: the C, the model and the literal image differ\n", name);
            (void)fm_cmp(name, "the C", &im_want, &im_c);
        }
    }
    FT_CHECK(ok);
    case_counts(c);
    return ok;
}

static void gen_case(Case *c) {
    u32 i;

    memset(c, 0, sizeof(*c));
    c->slot = SLOT_BASE + (rng() % 0x80u) * 4;
    c->dbi = rng() % 3;
    c->db_k1 = (int)(rng() % 2);
    c->sp = PRW + (rng() % 8u) * 4;
    c->sp = rng() % 2 ? PS1(c->sp) : PS1K1(c->sp);
    c->layer = rng() % 4 == 0 ? (rng() % 2 ? 0x80u : 0x7Fu) : rng() & 0xFFu;
    c->rgb = rng() & LOW24;
    for (i = 0; i < 8; i++)
        c->quad[i] = (u16)(rng() % 5 == 0 ? (rng() % 2 ? 0xFFFFu : 0x8000u) : rng());
    c->ent_fill = rng();
}

static void run_case(void) {
    Case c;
    int f;

    gen_case(&c);
    if (!run_one(&c, "random case", 0)) {
        return;
    }
    if (n_cases % 8 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        fm_load(&im_entry);
        flaw = f;
        model(c.slot);
        flaw = F_NONE;
        flawruns[f]++;
        {
            FmImg *t = &im_m;

            fm_save(t);
            rej[f] += !fm_equal(&im_c, t);
        }
    }
    n_cases++;
}

void functest_Moji_sub_0A_frame_flash(void) {
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++) {
        Case c = rows[i].c;

        c.sp = i == 3 ? PS1(PRW + PRW_LEN - 0x30u) : (c.db_k1 ? PS1K1(PRW + 0x10u) : PS1(PRW + 0x10u));
        run_one(&c, rows[i].name, 1);
        count_far();
    }
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    n_far = 0;
    n_far_ok = 0;
    ch_seed(0x5B5D8u);
    for (i = 0; i < 3000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "8005B5D8 counts: cases %u k1 %u neg %u min %u max %u db %u/%u/%u\n", n_cases, st_k1, st_neg, st_min, st_max, st_db[0], st_db[1], st_db[2]);
    FT_CHECK(n_bad == 0);
    FT_CHECK(st_k1 > 800 && st_neg > 1000 && st_min > 200 && st_max > 200 && st_db[0] > 700 && st_db[1] > 700 && st_db[2] > 700);
    FT_CHECK(n_far > 300 && n_far_ok == n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Moji_sub_0A_frame_flash: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Moji_sub_0A_frame_flash: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
