/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, flag bits and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Moji_frame_step` (src/main/game_800485E4.c, 304 bytes, the message window's frame command step, m7-userpath32): one MojiSlot (include/mojislot.h) in, the state byte
 * b7D selects. The asm is Moji_frame_step.s of the matching build's split, in the order of its accesses (b = the slot; "gp" = the word D_80098A58):
 *
 *   - b7D == 0: b7D += 2; flags |= 0x06000000; t = the byte at (w6C + 2) read from the RAM after those two stores; w6C += 3; gp read (cached, G); hB6 = t; hB4 = t; hw0 = hB4 (read);
 *     gp = G | 0x200000 (stored, so it overwrites any slot byte it overlaps and a slot byte that the half-size stores wrote there); hh0 = hB6 and wc0 = wcells (read after the gp store); then the
 *     corners, each from the halfwords and the cell counts read at their own point between the corner stores:
 *         q0 = -hw0; q1 = -hh0; [hw1 = hB4, hh1 = hB6] q2 = hw1 + 12 * wc0; [hw2 = hB4] q3 = -hh1; [hc0 = hcells] q4 = -hw2; [hh2 = hB6, wc1 = wcells] q5 = hh2 + 12 * hc0;
 *         [hw3 = hB4, hc1 = hcells] q6 = hw3 + 12 * wc1; [hh3 = hB6] q7 = hh3 + 12 * hc1
 *     (halfword stores, the cell counts at +0x7E and +0x7F unsigned). On a slot that does not overlap gp all the reads equal t (hw, hh) and the corners are the plain frame; a slot over gp (any of
 *     its fields) sees the cached G, the gp store and the corner stores clobber each other and the later reads follow, as the rows and the overlap cases below pin;
 *   - b7D == 2: flags = (flags | 0x10000000) & 0xF9FFFFFF;
 *   - any other b7D: nothing is written.
 *
 * Expectations: (1) the literal rows `rows`: the whole RAM and scratchpad after the call = the entry image plus exactly the row's stores (and the model, run on the same entry, produces the same), and the
 * far-store controls (RAM +0x1F0010, scratchpad +0x1F00) are rejected; one row has the text byte inside the slot at b7D, which the asm reads after its own store; three rows put the slot over D_80098A58 (hB4/hB6 in
 * it: the reviewer's row, corners [-5, -32, 36, -32, 0, 56, 36, 56]; quad[0..1] in it; b7D/wcells/hcells in it) and are also run against the control models of the overlap reads (F_GP_LATE, F_Q1..Q7_HW, F_HW0_LATE,
 * F_HH0_EARLY): the first must reject all of them; (2) `model()` against the C on seeded random cases (all states of b7D, random flags, cell counts 0..255, half-sizes 0..255, slots anywhere, over D_80098A58 in
 * a quarter of the cases and with the text byte inside the slot): the images equal (the whole image every case); (3) the flawed models F_* (each stores or reads the way a careless reading of the asm would),
 * each differing from the C on at least three runs. */
#include "chain.h"
#include "fullmem.h"

#include "mojislot.h"
#include "memmap.h"
#include "wraps.h"

/* the function is a handler of the draw table D_8008AAC8/D_8008AAD0 (src/main/game_800485E4.c): the one handler type MojiDrawFn */
_Static_assert(FT_SAME_TYPE(Moji_frame_step, MojiDrawFn), "Moji_frame_step vs MojiDrawFn");

#define OFF_GPFLAGS 0x00098A58u /* D_80098A58 */
#define ROW_SLOT 0x00130000u
#define ROW_TEXT 0x00140000u

#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))

enum {
    F_NONE,
    F_FLAGS_04,     /* flags |= 0x04000000 */
    F_B7D_PLUS1,    /* b7D += 1 */
    F_TEXT_PLUS1,   /* the byte at w6C + 1 */
    F_TEXT_FIRST,   /* the byte read before the stores of b7D and the flags */
    F_W6C_PLUS2,    /* w6C += 2 */
    F_W6C_UNTOUCHED,/* w6C not advanced */
    F_NO_GP,        /* D_80098A58 untouched */
    F_GP_100000,    /* D_80098A58 |= 0x100000 */
    F_Q0_POS,       /* quad[0] = hB4 */
    F_Q1_POS,       /* quad[1] = hB6 */
    F_Q2_HEIGHT,    /* quad[2] from hcells */
    F_Q5_WIDTH,     /* quad[5] from wcells */
    F_Q3_NOTNEG,    /* quad[3] = hB6 */
    F_MUL10,        /* 10 instead of 12 in the sums */
    F_Q6_SHORT,     /* quad[6] = hB4 */
    F_Q7_SHORT,     /* quad[7] = hB6 */
    F_HB6_SKIP,     /* hB6 not set */
    F_HB4_SKIP,     /* hB4 not set */
    F_HB_SWAP,      /* hB4 from the text, hB6 = hB4 + 1 */
    F_CELLS_SWAP,   /* wcells and hcells swapped */
    F_S2_SET,       /* state 2: flags |= 0x10000000 only */
    F_S2_MASK,      /* state 2: & 0xFBFFFFFF */
    F_S2_BIT,       /* state 2: | 0x20000000 */
    F_S2_NOMASK,    /* state 2: & 0xF9FFFFFE */
    F_S1,           /* state 1 acts as 0 */
    F_S3,           /* state 3 acts as 2 */
    F_S0_AS_2,      /* state 0 does state 2's work too */
    F_GP_LATE,      /* D_80098A58 read after the half-size stores instead of before */
    F_Q1_HW,        /* quad[1] from the half-width read (hw0) instead of the half-height read after the gp store */
    F_Q3_HW,        /* quad[3] from hw1 */
    F_Q5_HW,        /* quad[5] from hw2 */
    F_Q7_HW,        /* quad[7] from hw3 */
    F_HW0_LATE,     /* hw0 read after the gp store */
    F_HH0_EARLY,    /* hh0 read before the gp store (the text byte when nothing overlaps) */
    F_WC0_EARLY,    /* wc0 read before the gp store */
    F_NFLAW
};
static int flaw;
#define FL(n) (flaw == (n))

static FmImg im_base, im_entry, im_c, im_m, im_want, saved;
static unsigned fx_fail, rej[F_NFLAW], flawruns[F_NFLAW], row_rej[F_NFLAW], n_far, n_far_ok, n_cases, n_bad;
static unsigned st[8], st_text_in, st_gp_over;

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

/* the model: the asm in its order of access, on the RAM image; s = the slot's RAM offset */
static void model(u32 s) {
    u32 state = ps1ram[s + 0x7D], t;

    if (FL(F_S1) && state == 1)
        state = 0;
    if (FL(F_S3) && state == 3)
        state = 2;
    if (state == 0) {
        u32 w6c = rd32(s + 0x6C), t_early = FL(F_TEXT_FIRST) ? ps1ram[(w6c + (FL(F_TEXT_PLUS1) ? 1 : 2)) & 0x1FFFFFu] : 0;
        u32 m = FL(F_MUL10) ? 10 : 12, gp = 0, hw0, hh0, wc0, hw1, hh1, hw2, hc0, hh2, wc1, hw3, hc1, hh3;

        ps1ram[s + 0x7D] = (u8)(ps1ram[s + 0x7D] + (FL(F_B7D_PLUS1) ? 1 : 2));
        w32(s, rd32(s) | (FL(F_FLAGS_04) ? 0x04000000u : 0x06000000u));
        t = FL(F_TEXT_FIRST) ? t_early : ps1ram[(rd32(s + 0x6C) + (FL(F_TEXT_PLUS1) ? 1 : 2)) & 0x1FFFFFu];
        w32(s + 0x6C, rd32(s + 0x6C) + (FL(F_W6C_PLUS2) ? 2 : FL(F_W6C_UNTOUCHED) ? 0 : 3));
        if (!FL(F_GP_LATE))
            gp = rd32(OFF_GPFLAGS);
        if (!FL(F_HB6_SKIP))
            w16(s + 0xB6, FL(F_HB_SWAP) ? t + 1 : t);
        if (!FL(F_HB4_SKIP))
            w16(s + 0xB4, t);
        hw0 = rd16(s + 0xB4);
        if (FL(F_HH0_EARLY))
            hh0 = rd16(s + 0xB6);
        else
            hh0 = 0;
        if (FL(F_WC0_EARLY))
            wc0 = FL(F_CELLS_SWAP) ? ps1ram[s + 0x7F] : ps1ram[s + 0x7E];
        else
            wc0 = 0;
        if (FL(F_GP_LATE))
            gp = rd32(OFF_GPFLAGS);
        if (!FL(F_NO_GP))
            w32(OFF_GPFLAGS, gp | (FL(F_GP_100000) ? 0x100000u : 0x200000u));
        if (FL(F_HW0_LATE))
            hw0 = rd16(s + 0xB4);
        if (!FL(F_HH0_EARLY))
            hh0 = rd16(s + 0xB6);
        if (!FL(F_WC0_EARLY))
            wc0 = FL(F_CELLS_SWAP) ? ps1ram[s + 0x7F] : ps1ram[s + 0x7E];
        w16(s + 0x88, FL(F_Q0_POS) ? hw0 : 0u - hw0);
        w16(s + 0x8A, FL(F_Q1_POS) ? hh0 : FL(F_Q1_HW) ? 0u - hw0 : 0u - hh0);
        hw1 = rd16(s + 0xB4);
        hh1 = rd16(s + 0xB6);
        w16(s + 0x8C, hw1 + (FL(F_Q2_HEIGHT) ? (FL(F_CELLS_SWAP) ? ps1ram[s + 0x7E] : ps1ram[s + 0x7F]) : wc0) * m);
        hw2 = rd16(s + 0xB4);
        w16(s + 0x8E, FL(F_Q3_NOTNEG) ? hh1 : FL(F_Q3_HW) ? 0u - hw1 : 0u - hh1);
        hc0 = FL(F_CELLS_SWAP) ? ps1ram[s + 0x7E] : ps1ram[s + 0x7F];
        w16(s + 0x90, 0u - hw2);
        hh2 = rd16(s + 0xB6);
        wc1 = FL(F_CELLS_SWAP) ? ps1ram[s + 0x7F] : ps1ram[s + 0x7E];
        w16(s + 0x92, (FL(F_Q5_HW) ? hw2 : hh2) + (FL(F_Q5_WIDTH) ? wc1 : hc0) * m);
        hw3 = rd16(s + 0xB4);
        hc1 = FL(F_CELLS_SWAP) ? ps1ram[s + 0x7E] : ps1ram[s + 0x7F];
        w16(s + 0x94, hw3 + (FL(F_Q6_SHORT) ? 0 : wc1 * m));
        hh3 = rd16(s + 0xB6);
        w16(s + 0x96, (FL(F_Q7_HW) ? hw3 : hh3) + (FL(F_Q7_SHORT) ? 0 : hc1 * m));
        if (FL(F_S0_AS_2))
            w32(s, (rd32(s) | 0x10000000u) & 0xF9FFFFFFu);
    } else if (state == 2) {
        u32 f = rd32(s);

        if (FL(F_S2_SET))
            w32(s, f | 0x10000000u);
        else if (FL(F_S2_MASK))
            w32(s, (f | 0x10000000u) & 0xFBFFFFFFu);
        else if (FL(F_S2_BIT))
            w32(s, (f | 0x20000000u) & 0xF9FFFFFFu);
        else if (FL(F_S2_NOMASK))
            w32(s, (f | 0x10000000u) & 0xF9FFFFFEu);
        else
            w32(s, (f | 0x10000000u) & 0xF9FFFFFFu);
    }
}

typedef struct {
    u32 slot, text, w6c; /* RAM offsets (w6c a PS1 address in the slot) */
    u32 b7d, flags, wc, hc, gp, hb4old, hb6old;
    u8 tbyte;            /* the byte at w6c + 2 as the entry image has it */
    int tbyte_set;
} Case;

static void setup(const Case *c) {
    fm_load(&im_base);
    w32(OFF_GPFLAGS, c->gp); /* first: a slot over it keeps its own fields (the word supplies the bytes of the record that the fields below do not set) */
    w32(c->slot, c->flags);
    ps1ram[c->slot + 0x7D] = (u8)c->b7d;
    ps1ram[c->slot + 0x7E] = (u8)c->wc;
    ps1ram[c->slot + 0x7F] = (u8)c->hc;
    w32(c->slot + 0x6C, c->w6c);
    w16(c->slot + 0xB4, c->hb4old);
    w16(c->slot + 0xB6, c->hb6old);
    if (c->tbyte_set)
        ps1ram[(c->w6c + 2) & 0x1FFFFFu] = c->tbyte;
}

typedef struct {
    u32 off, size, v;
} Ex; /* a store of the row: RAM offset, bytes (1, 2 or 4), value */
typedef struct {
    const char *name;
    Case c;
    Ex ex[16];
} Row;

#define S ROW_SLOT
#define Q(i, v) {S + 0x88 + 2 * (i), 2, (v)}
#define QB(base, i, v) {(base) + 0x88 + 2 * (i), 2, (v)}
#define SLOT_HB (OFF_GPFLAGS - 0xB4u) /* hB4 and hB6 are D_80098A58's halfwords */
#define SLOT_Q (OFF_GPFLAGS - 0x88u)  /* quad[0], quad[1] are D_80098A58 */
#define SLOT_B7D (OFF_GPFLAGS - 0x7Cu) /* +0x7C..+0x7F (end index, b7D, wcells, hcells) are D_80098A58 */
static const Row rows[] = {
    {"the frame: half-size 5, 3 by 2 cells", {S, ROW_TEXT, PS1(ROW_TEXT + 0x20), 0, 0xC0000001u, 3, 2, 0x1, 0x1111, 0x2222, 5, 1},
     {{S + 0x7D, 1, 2}, {S, 4, 0xC6000001u}, {S + 0x6C, 4, PS1(ROW_TEXT + 0x23)}, {S + 0xB6, 2, 5}, {S + 0xB4, 2, 5}, {OFF_GPFLAGS, 4, 0x200001u},
      Q(0, 0xFFFB), Q(1, 0xFFFB), Q(2, 41), Q(3, 0xFFFB), Q(4, 0xFFFB), Q(5, 29), Q(6, 41), Q(7, 29)}},
    {"the largest half-size and cells", {S, ROW_TEXT, PS1(ROW_TEXT + 0x20), 0, 0, 0xFF, 0xFF, 0xFFFFFFFFu, 0, 0, 0xFF, 1},
     {{S + 0x7D, 1, 2}, {S, 4, 0x06000000}, {S + 0x6C, 4, PS1(ROW_TEXT + 0x23)}, {S + 0xB6, 2, 0xFF}, {S + 0xB4, 2, 0xFF}, {OFF_GPFLAGS, 4, 0xFFFFFFFFu},
      Q(0, 0xFF01), Q(1, 0xFF01), Q(2, 0x0CF3), Q(3, 0xFF01), Q(4, 0xFF01), Q(5, 0x0CF3), Q(6, 0x0CF3), Q(7, 0x0CF3)}},
    {"half-size 0, no cells", {S, ROW_TEXT, PS1(ROW_TEXT + 0x20), 0, 0x06000000, 0, 0, 0x200000, 7, 8, 0, 1},
     {{S + 0x7D, 1, 2}, {S + 0x6C, 4, PS1(ROW_TEXT + 0x23)}, {S + 0xB6, 2, 0}, {S + 0xB4, 2, 0},
      Q(0, 0), Q(1, 0), Q(2, 0), Q(3, 0), Q(4, 0), Q(5, 0), Q(6, 0), Q(7, 0)}},
    {"the text byte is the slot's own b7D (read after the store)", {S, ROW_TEXT, PS1(S + 0x7B), 0, 0xC0000000u, 4, 1, 0, 0, 0, 0, 0},
     {{S + 0x7D, 1, 2}, {S, 4, 0xC6000000u}, {S + 0x6C, 4, PS1(S + 0x7E)}, {S + 0xB6, 2, 2}, {S + 0xB4, 2, 2}, {OFF_GPFLAGS, 4, 0x200000u},
      Q(0, 0xFFFE), Q(1, 0xFFFE), Q(2, 50), Q(3, 0xFFFE), Q(4, 0xFFFE), Q(5, 14), Q(6, 50), Q(7, 14)}},
    /* the slot over D_80098A58. (a) hB4 and hB6 are its halfwords: G = 0 is read before the half-size stores (5), the store of 0x200000 puts hB4 = 0 and hB6 = 32 back, hw0 = 5 was read before it; the
     * asm leaves the half-width 0 and the half-height 32 */
    {"the slot over D_80098A58: hB4, hB6 in it (half-size 5, 3 by 2 cells)", {SLOT_HB, ROW_TEXT, PS1(ROW_TEXT + 0x20), 0, 0xC0000001u, 3, 2, 0, 0, 0, 5, 1},
     {{SLOT_HB + 0x7D, 1, 2}, {SLOT_HB, 4, 0xC6000001u}, {SLOT_HB + 0x6C, 4, PS1(ROW_TEXT + 0x23)}, {SLOT_HB + 0xB6, 2, 5}, {SLOT_HB + 0xB4, 2, 5}, {OFF_GPFLAGS, 4, 0x200000u},
      QB(SLOT_HB, 0, 0xFFFB), QB(SLOT_HB, 1, 0xFFE0), QB(SLOT_HB, 2, 36), QB(SLOT_HB, 3, 0xFFE0), QB(SLOT_HB, 4, 0), QB(SLOT_HB, 5, 56), QB(SLOT_HB, 6, 36), QB(SLOT_HB, 7, 56)}},
    /* (b) quad[0], quad[1] are the word: the gp store is followed by the stores of -5 and -5 over its halves */
    {"the slot over D_80098A58: quad[0], quad[1] in it", {SLOT_Q, ROW_TEXT, PS1(ROW_TEXT + 0x20), 0, 0, 3, 2, 0x11111111, 0x7777, 0x8888, 5, 1},
     {{SLOT_Q + 0x7D, 1, 2}, {SLOT_Q, 4, 0x06000000}, {SLOT_Q + 0x6C, 4, PS1(ROW_TEXT + 0x23)}, {SLOT_Q + 0xB6, 2, 5}, {SLOT_Q + 0xB4, 2, 5}, {OFF_GPFLAGS, 4, 0x11311111u},
      QB(SLOT_Q, 0, 0xFFFB), QB(SLOT_Q, 1, 0xFFFB), QB(SLOT_Q, 2, 41), QB(SLOT_Q, 3, 0xFFFB), QB(SLOT_Q, 4, 0xFFFB), QB(SLOT_Q, 5, 29), QB(SLOT_Q, 6, 41), QB(SLOT_Q, 7, 29)}},
    /* (c) the end index, b7D, wcells and hcells are the word (G = 0x02030011 is read after b7D's store of 2: [0x11, 2, 3, 2]; the store of G | 0x200000 makes wcells 0x23 before it is read) */
    {"the slot over D_80098A58: b7D, wcells, hcells in it", {SLOT_B7D, ROW_TEXT, PS1(ROW_TEXT + 0x20), 0, 0xC0000001u, 3, 2, 0x02030011, 0x7777, 0x8888, 5, 1},
     {{SLOT_B7D + 0x7D, 1, 2}, {SLOT_B7D, 4, 0xC6000001u}, {SLOT_B7D + 0x6C, 4, PS1(ROW_TEXT + 0x23)}, {SLOT_B7D + 0xB6, 2, 5}, {SLOT_B7D + 0xB4, 2, 5}, {OFF_GPFLAGS, 4, 0x02230211u},
      QB(SLOT_B7D, 0, 0xFFFB), QB(SLOT_B7D, 1, 0xFFFB), QB(SLOT_B7D, 2, 425), QB(SLOT_B7D, 3, 0xFFFB), QB(SLOT_B7D, 4, 0xFFFB), QB(SLOT_B7D, 5, 29), QB(SLOT_B7D, 6, 425), QB(SLOT_B7D, 7, 29)}},
    {"state 2: sets 0x10000000, clears 0x06000000", {S, ROW_TEXT, PS1(ROW_TEXT + 0x20), 2, 0x07000000, 4, 4, 0, 0, 0, 9, 1},
     {{S, 4, 0x11000000}}},
    {"state 2: bits that are already right", {S, ROW_TEXT, PS1(ROW_TEXT + 0x20), 2, 0xF1234567u, 4, 4, 0, 0, 0, 9, 1},
     {{S, 4, 0xF1234567u}}},
    {"state 1: nothing", {S, ROW_TEXT, PS1(ROW_TEXT + 0x20), 1, 0x07000000, 4, 4, 0, 0, 0, 9, 1}, {{S, 4, 0x07000000}}},
    {"state 3: nothing", {S, ROW_TEXT, PS1(ROW_TEXT + 0x20), 3, 0x07000000, 4, 4, 0, 0, 0, 9, 1}, {{S, 4, 0x07000000}}},
    {"state 0xFE: nothing", {S, ROW_TEXT, PS1(ROW_TEXT + 0x20), 0xFE, 0x07000000, 4, 4, 0, 0, 0, 9, 1}, {{S, 4, 0x07000000}}},
};

static void put(FmImg *im, const Ex *e) {
    if (e->size == 1)
        im->ram[e->off] = (u8)e->v;
    else if (e->size == 2) {
        u16 h = (u16)e->v;

        memcpy(im->ram + e->off, &h, 2);
    } else
        memcpy(im->ram + e->off, &e->v, 4);
}

static void count_far(void) {
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &n_far);
}

static int row_run(const Row *r, unsigned idx) {
    unsigned k;
    int ok;

    setup(&r->c);
    fm_save(&im_entry);
    Moji_frame_step(PS1_P(MojiSlot, PS1(r->c.slot)));
    fm_save(&im_c);
    fm_load(&im_entry);
    model(r->c.slot);
    fm_save(&im_m);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < sizeof(r->ex) / sizeof(r->ex[0]); k++)
        if (r->ex[k].size != 0)
            put(&im_want, &r->ex[k]);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && !fm_cmp(r->name, "the model", &im_want, &im_m);
    if (!ok) {
        fx_fail++;
        fprintf(stderr, "Moji_frame_step: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    count_far();
    if (r->c.slot + 0xC4 > OFF_GPFLAGS && r->c.slot < OFF_GPFLAGS + 4) { /* a row over D_80098A58 */
        int f;

        /* the overlap-read control models: each must produce an image other than the row's (see the header) */
        for (f = F_GP_LATE; f <= F_WC0_EARLY; f++) {
            fm_load(&im_entry);
            flaw = f;
            model(r->c.slot);
            flaw = F_NONE;
            fm_save(&im_m);
            if (!fm_equal(&im_want, &im_m))
                row_rej[f]++;
        }
    }
    return ok;
}

/* ---- the random cases ---- */
static u32 pick_state(void) {
    static const u32 v[] = {0, 0, 0, 2, 2, 2, 1, 3, 0xFF, 4, 0x80};
    return rng() % 8 == 0 ? rng() & 0xFF : v[rng() % (sizeof(v) / sizeof(v[0]))];
}

static void gen_case(Case *c) {
    memset(c, 0, sizeof(*c));
    c->b7d = pick_state();
    c->flags = rng() % 4 == 0 ? (rng() & 1 ? 0xFFFFFFFFu : 0u) : rng();
    c->wc = rng() % 3 == 0 ? rng() & 0xFF : rng() % 12;
    c->hc = rng() % 3 == 0 ? rng() & 0xFF : rng() % 12;
    c->gp = rng();
    c->hb4old = rng() & 0xFFFF;
    c->hb6old = rng() & 0xFFFF;
    c->slot = 0x2000u + (rng() % (0x1E0000u / 4)) * 4;
    if (rng() % 3 == 0) {
        /* the slot over D_80098A58: some byte of the record (0..0xC3) is a byte of the word (the slot stays word aligned); half of them put a field the function reads or stores
         * (flags, w6C, +0x7C..+0x7F, the four corner words, hB4/hB6) on the word */
        static const u32 key[] = {0x00, 0x6C, 0x7C, 0x88, 0x8C, 0x90, 0x94, 0xB4, 0xB4, 0x7C};

        c->slot = (OFF_GPFLAGS - rng() % 0xC4u) & ~3u;
        if (rng() % 2 == 0)
            c->slot = OFF_GPFLAGS - key[rng() % (sizeof(key) / sizeof(key[0]))];
        st_gp_over++;
    }
    c->text = 0x2000u + (rng() % (0x1E0000u / 4)) * 4;
    if (c->text + 4 > c->slot && c->text < c->slot + 0xC4)
        c->text += 0x400;
    c->tbyte_set = 1;
    c->tbyte = rng() % 4 == 0 ? (u8)(rng() % 3 == 0 ? 0 : 0xFF) : (u8)rng();
    c->w6c = PS1(c->text);
    if (rng() % 3 == 0) {
        /* the text byte is inside the slot (its w6C word, the state byte, the flags, ...): the entry image has the slot's own bytes there */
        c->w6c = PS1(c->slot + rng() % 0xC4u - 2u);
        if (rng() % 4 == 0)
            c->w6c = PS1(c->slot + (rng() % 2 ? rng() % 4u : 0x7Du) - 2u); /* the flags or the state byte, which the asm reads after its own stores */
        c->tbyte_set = 0;
        st_text_in++;
    }
}

static void run_case(void) {
    Case c;
    int ok, f;

    gen_case(&c);
    setup(&c);
    fm_save(&im_entry);
    Moji_frame_step(PS1_P(MojiSlot, PS1(c.slot)));
    fm_save(&im_c);
    fm_load(&im_entry);
    model(c.slot);
    fm_save(&im_m);
    ok = fm_equal(&im_c, &im_m);
    if (!ok) {
        fprintf(stderr, "Moji_frame_step: random case %u (state 0x%X slot 0x%X w6C 0x%X): the C and the model differ\n", n_cases, c.b7d, c.slot, c.w6c);
        (void)fm_cmp("random case", "the C", &im_m, &im_c);
        n_bad++;
    }
    FT_CHECK(ok);
    st[c.b7d == 0 ? 0 : c.b7d == 2 ? 2 : 1]++;
    if (n_cases % 16 == 0) {
        fm_copy(&im_want, &im_m);
        count_far();
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        int diff;

        fm_load(&im_entry);
        flaw = f;
        model(c.slot);
        flaw = F_NONE;
        diff = memcmp(ps1ram + c.slot, im_c.ram + c.slot, 0xC4) != 0 || rd32(OFF_GPFLAGS) != (u32)(im_c.ram[OFF_GPFLAGS] | im_c.ram[OFF_GPFLAGS + 1] << 8 | im_c.ram[OFF_GPFLAGS + 2] << 16 | (u32)im_c.ram[OFF_GPFLAGS + 3] << 24);
        flawruns[f]++;
        rej[f] += diff;
    }
    n_cases++;
}

void functest_Moji_frame_step(void) {
    unsigned i, nrows = (unsigned)(sizeof(rows) / sizeof(rows[0]));
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < nrows; i++)
        row_run(&rows[i], i);
    FT_CHECK(fx_fail == 0);
    FT_CHECK(n_far == 2 * nrows && n_far_ok == n_far);
    ch_seed(0x5B85Cu);
    for (i = 0; i < 3000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "8005B85C counts: cases %u state0 %u state2 %u other %u text_in %u gp_over %u\n", n_cases, st[0], st[2], st[1], st_text_in, st_gp_over);
    FT_CHECK(n_bad == 0);
    FT_CHECK(st[0] > 600 && st[2] > 600 && st[1] > 400 && st_text_in > 800 && st_gp_over > 800);
    FT_CHECK(n_far > 40 && n_far_ok == n_far);
    for (f = F_GP_LATE; f <= F_WC0_EARLY; f++) {
        if (row_rej[f] < 1)
            fprintf(stderr, "Moji_frame_step: the overlap control %d does not differ from any overlap row\n", f);
        FT_CHECK(row_rej[f] >= 1);
    }
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Moji_frame_step: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Moji_frame_step: %u rows + %u cases; %u far-store controls; flawed models rejected:", nrows, n_cases, n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
