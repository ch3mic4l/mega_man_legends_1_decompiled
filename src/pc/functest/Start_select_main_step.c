/* Equivalence test of `Start_select_main_step` (FUNCTIONAL until the unit cut of m7-userpath34 r2, MATCHING since) (src/main/game_8005ECE0.c, 188 bytes, m7-userpath33): the START screen's second step. The expectation comes from the original asm
 * (Start_select_main_step.s of the matching build's split), in the order of its accesses:
 *
 *   - it calls Start_status_strip_draw (no argument; the asm Start_strip_digits_draw it calls is replaced by a recording stand-in here, three calls per draw) first, then reads the word D_80098A58 once, AFTER the draw;
 *     the pad halfword Pad_state_port1_edge is read after the draw too;
 *   - bit 30 set: the low byte selects through the six-entry table of the jump table: 0 to 4 store 2 to 6, 5 stores 8, a byte of 6 or more stores nothing (an unsigned compare);
 *   - bit 30 clear: the halfword Pad_state_port1_edge (read unsigned): bit 0 stores 7; else bit 3 stores 8; else nothing;
 *   - the store goes to the word the argument points at; the answer is 0 on every path; nothing else is written (the two words are only read).
 *
 * The stand-in for the number drawer has deterministic memory effects: it stores its four arguments in a marker block (so the draw's calls are observed), and on a chosen call (1 to 3) it
 * changes the flags D_80098A58 and the pad Pad_state_port1_edge to the values the decision must be made from. The values at entry differ from them, so a read before the draw decides differently.
 *
 * Expectations: (1) the model `model()` (the asm above, deciding from the values the draw leaves) against the C on every low byte with bit 30 set, 4 seeded fillings of the other flag bits
 * each, and on all 65,536 pad halfwords with bit 30 clear (flag words seeded) and with it set (to show the pad is not read then), each both unchanged by the draw and changed by it; (2) literal
 * rows (hand-derived), including rows where the draw changes the flags and the pad; (3) the complete RAM and scratchpad images (`fullmem.h`) equal the entry image plus exactly the stores of the
 * draw (the head packet, the ordering table word, the scratchpad pointer), of the stand-in (the markers, the new flags and pad) and the state word: independent literal words, for every row, every
 * low byte case and every 64th pad case; the far-store controls are rejected; the cheaper cases check the state word, the answer, the draw count (3), the scratchpad pointer, D_80098A58, the pad
 * and the words around the state word; (4) the flawed models F_*, each differing from the C on at least three runs (three read the flags or the pad before the draw). Synthetic data in `ps1ram`. */
#include "functest.h"
#include "fullmem.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgpu.h"
#include "wraps.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the step is the shared StateStepFn (include/gamehelpers.h), and so are the number drawer's declaration and the stand-in's type */
_Static_assert(FT_SAME_TYPE(Start_select_main_step, StateStepFn), "Start_select_main_step vs the step routine type StateStepFn");
_Static_assert(FT_SAME_TYPE(Start_select_main_step, s32(u32 *)), "Start_select_main_step vs s32(u32 *)");

#define OFF_FLAGS 0x00098A58u  /* D_80098A58 */
#define OFF_PAD 0x000C0C2Au    /* Pad_state_port1_edge (halfword) */
#define OFF_DBP 0x00098934u    /* D_80098934 */
#define OFF_MAX 0x000B5260u    /* Player_life_max (halfword, the gauge maximum: 0 draws no cell) */
#define OFF_LIFE 0x000B521Eu   /* Player_life */
#define OFF_ZENNY 0x000C1B2Cu  /* Game_zenny */
#define OFF_FRAMES 0x000C1B1Cu /* Game_play_frames */
#define OT_OFF 0x78u
#define SCR_PTR 0x70u
#define BUF 0x001B0000u
#define DB 0x001C0000u
#define STATE 0x001A0010u /* the state word; guards at -4 and +4 */
#define NO_STORE 0x5EED0001u
#define BIT31 (0x7FFFFFFFu + 1u)
#define HM 0x001D0000u       /* the stand-in's marker block: 4 words per call */
#define OT0 0x07654321u      /* the ordering table word at entry */
#define PS1(off) ((u32)PS1_KSEG0_BASE | (off))

enum {
    F_NONE,
    F_BIT31,       /* bit 31 instead of bit 30 */
    F_IDX_PLUS1,   /* the table shifted by one (index b takes entry b + 1) */
    F_IDX5_SEVEN,  /* index 5 stores 7 */
    F_IDX6_STORE,  /* a byte of 6 stores 8 too */
    F_IDX_SIGNED,  /* the low byte compared as a signed byte (bytes 0x80..0xFF store the table's entry 0) */
    F_BYTE_MASK,   /* the low nibble only */
    F_PAD_BIT1,    /* pad bit 1 instead of bit 0 */
    F_PAD_BIT4,    /* pad bit 4 instead of bit 3 */
    F_PAD_SWAP,    /* bit 3 tested before bit 0 */
    F_PAD_ALWAYS8, /* bit 0 gives 8 as well */
    F_PAD_SIGNED,  /* pad read as a signed halfword compared to zero for bit 15... (bit 15 gives 7) */
    F_RET1,        /* answers 1 when it stores */
    F_STORE_DEFAULT, /* no bit: stores 0 */
    F_NO_STORE_B30,  /* bit 30 with a byte of 6 or more: stores 7 from the pad */
    F_PAD_WHEN_B30,  /* the pad is read when bit 30 is set too (bit 0 wins over the table) */
    F_PRE_BOTH,      /* the flags and the pad read before the draw */
    F_PRE_FLAGS,     /* the flags read before the draw */
    F_PRE_PAD,       /* the pad read before the draw */
    F_NFLAW
};

static unsigned rej[F_NFLAW], runs[F_NFLAW], n_calls, n_bad, n_full, n_far, n_far_ok, n_chg, n_chg_diff;
static unsigned hook_n;
static unsigned hook_chg_at;           /* the call (1 to 3) that changes the flags and the pad; 0: none */
static u32 hook_flags, hook_pad;       /* the values it changes them to */
static FmImg im_base, im_entry, im_got, im_got2, im_want;

static u32 rng_state = 0x5ECE0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

/* the number drawer's stand-in: returns the primitive pointer unchanged, stores its four arguments in the marker block (call k at HM + 0x10 (k - 1)), and on the chosen call changes the flags
 * and the pad as the draw "would" */
static u32 hook_num(u32 prim, u32 xy, s32 value, s32 flags) {
    u16 h;

    hook_n++;
    wr32(HM + 0x10 * (hook_n - 1) + 0, xy);
    wr32(HM + 0x10 * (hook_n - 1) + 4, (u32)flags);
    wr32(HM + 0x10 * (hook_n - 1) + 8, prim);
    wr32(HM + 0x10 * (hook_n - 1) + 0xC, (u32)value);
    if (hook_n == hook_chg_at) {
        wr32(OFF_FLAGS, hook_flags);
        h = (u16)hook_pad;
        memcpy(ps1ram + OFF_PAD, &h, 2);
    }
    return prim;
}

_Static_assert(FT_SAME_TYPE(hook_num, Start_strip_digits_draw), "the test's stand-in vs Start_strip_digits_draw");

/* the asm: the value stored (NO_STORE when none) and the answer; it reads the flags and the pad after the draw: (fpost, ppost); the flawed F_PRE_* read (fpre, ppre) */
static u32 model(int flaw, u32 fpre, u32 ppre, u32 fpost, u32 ppost, s32 *ans) {
    u32 flags = (flaw == F_PRE_BOTH || flaw == F_PRE_FLAGS) ? fpre : fpost;
    u32 pad = (flaw == F_PRE_BOTH || flaw == F_PRE_PAD) ? ppre : ppost;
    u32 st = NO_STORE;
    u32 b;
    static const u32 tab[6] = {2, 3, 4, 5, 6, 8};

    *ans = 0;
    if (flaw == F_BIT31 ? (flags & BIT31) != 0 : (flags & 0x40000000u) != 0) {
        b = flaw == F_BYTE_MASK ? (flags & 0xF) : (flags & 0xFF);
        if (flaw == F_IDX_SIGNED && (flags & 0x80) != 0)
            b = 0;
        if (flaw == F_IDX_PLUS1)
            st = b < 5 ? tab[b + 1] : NO_STORE;
        else if (b < 6)
            st = (flaw == F_IDX5_SEVEN && b == 5) ? 7 : tab[b];
        else if (flaw == F_IDX6_STORE && b == 6)
            st = 8;
        else if (flaw == F_NO_STORE_B30)
            st = 7;
        if (flaw == F_PAD_WHEN_B30 && (pad & 1))
            st = 7;
    } else {
        u32 b0 = flaw == F_PAD_BIT1 ? 2u : 1u;
        u32 b3 = flaw == F_PAD_BIT4 ? 0x10u : 8u;

        if (flaw == F_PAD_SWAP) {
            if (pad & b3)
                st = 8;
            else if (pad & b0)
                st = 7;
        } else if (pad & b0) {
            st = flaw == F_PAD_ALWAYS8 ? 8 : 7;
        } else if (pad & b3) {
            st = 8;
        } else if (flaw == F_STORE_DEFAULT) {
            st = 0;
        }
        if (flaw == F_PAD_SIGNED && (pad & 0x8000u) && st == NO_STORE)
            st = 7;
    }
    if (flaw == F_RET1 && st != NO_STORE)
        *ans = 1;
    return st;
}

static void quiet_setup(u32 flags, u32 pad) {
    u16 h = (u16)pad;
    u32 v;

    memset(ps1ram + BUF, 0, 0x400);
    memset(ps1ram + DB, 0, 0x100);
    memset(ps1ram + HM, 0, 0x40);
    wr32(OFF_FLAGS, flags);
    memcpy(ps1ram + OFF_PAD, &h, 2);
    wr32(OFF_DBP, PS1(DB));
    wr32(DB + OT_OFF, OT0);
    h = 0;
    memcpy(ps1ram + OFF_MAX, &h, 2);
    memcpy(ps1ram + OFF_LIFE, &h, 2);
    wr32(OFF_ZENNY, 0);
    wr32(OFF_FRAMES, 0);
    v = PS1(BUF);
    memcpy(g_scratch + SCR_PTR, &v, 4);
    wr32(STATE - 4, 0x6A6A6A01u);
    wr32(STATE, NO_STORE);
    wr32(STATE + 4, 0x6A6A6A02u);
}

static void wput(u32 off, u32 v) {
    memcpy(im_want.ram + off, &v, 4);
}

/* the literal image after the call: the entry image plus exactly the draw's stores (the head packet at BUF, linked to the table word's link 0x654321 and the table word now pointing at BUF; the
 * scratchpad pointer past the head), the stand-in's markers (xy, flags, prim = the pointer past the head, value) and the flags and pad it leaves, and the state word. All words are constants. */
static void build_want(u32 fpost, u32 ppost, u32 state_val) {
    u16 h = (u16)ppost;
    u32 v = PS1(0x001B0014u);
    static const u32 mark_xy[3] = {0x002400A4u, 0x00240106u, 0x0024011Au};
    static const u32 mark_fl[3] = {0x306u, 2u, 2u};
    unsigned k;

    fm_copy(&im_want, &im_entry);
    wput(BUF + 0, 0x02654321u);
    wput(BUF + 4, 0xE100000Du);
    wput(BUF + 8, 0);
    wput(DB + OT_OFF, 0x071B0000u);
    for (k = 0; k < 3; k++) {
        wput(HM + 0x10 * k + 0, mark_xy[k]);
        wput(HM + 0x10 * k + 4, mark_fl[k]);
        wput(HM + 0x10 * k + 8, v);
        wput(HM + 0x10 * k + 0xC, 0);
    }
    wput(OFF_FLAGS, fpost);
    memcpy(im_want.ram + OFF_PAD, &h, 2);
    if (state_val != NO_STORE)
        wput(STATE, state_val);
    memcpy(im_want.scr + SCR_PTR, &v, 4);
}

/* one call: the flags and pad at entry (fpre, ppre), the values the stand-in leaves on its call `chg_at` (fpost, ppost; chg_at 0: none, then they equal the entry values); `full`: the complete
 * images are compared with the literal ones and the far-store controls run */
static void run_case(u32 fpre, u32 ppre, u32 fpost, u32 ppost, unsigned chg_at, int full, const char *row) {
    u32 want, got, scr;
    s32 ans, want_ans;
    int f, ok;

    if (full) {
        fm_load(&im_base);
    }
    quiet_setup(fpre, ppre);
    if (full)
        fm_save(&im_entry);
    hook_n = 0;
    hook_chg_at = chg_at;
    hook_flags = fpost;
    hook_pad = ppost;
    ft_hook_Start_strip_digits_draw = hook_num;
    ans = Start_select_main_step((u32 *)(ps1ram + STATE));
    ft_hook_Start_strip_digits_draw = NULL;
    n_calls++;
    got = rd32(STATE);
    want = model(F_NONE, fpre, ppre, fpost, ppost, &want_ans);
    ok = got == want && ans == want_ans && hook_n == 3 && rd32(STATE - 4) == 0x6A6A6A01u && rd32(STATE + 4) == 0x6A6A6A02u && rd32(OFF_FLAGS) == fpost;
    memcpy(&scr, g_scratch + SCR_PTR, 4);
    ok = ok && scr == PS1(BUF) + 0x14u;
    {
        u16 h;

        memcpy(&h, ps1ram + OFF_PAD, 2);
        ok = ok && h == (u16)ppost;
    }
    if (full) {
        fm_save(&im_got);
        build_want(fpost, ppost, want);
        if (fm_cmp(row, "the C", &im_want, &im_got) != 0)
            ok = 0;
        fm_copy(&im_got2, &im_got);
        n_far_ok += (unsigned)fm_far_controls(&im_want, &im_got, &im_got2, &n_far);
        n_full++;
    }
    if (!ok) {
        n_bad++;
        fprintf(stderr, "Start_select_main_step(%s flags 0x%08X->0x%08X pad 0x%04X->0x%04X at draw %u): state 0x%08X want 0x%08X, answer %d want %d, draws %u\n", row, fpre, fpost, ppre, ppost, chg_at, got, want,
                ans, want_ans, hook_n);
    }
    FT_CHECK(ok);
    if (chg_at != 0 && (fpre != fpost || ppre != ppost)) {
        s32 a2;

        n_chg++;
        n_chg_diff += model(F_PRE_BOTH, fpre, ppre, fpost, ppost, &a2) != got;
    }
    for (f = 1; f < F_NFLAW; f++) {
        s32 a2;
        u32 w2 = model(f, fpre, ppre, fpost, ppost, &a2);

        runs[f]++;
        if (w2 != got || a2 != ans)
            rej[f]++;
    }
}

/* the same decision inputs unchanged by the draw, then changed by it (the entry values random, the change made on a random one of the three calls) */
static void run_pair(u32 fpost, u32 ppost, int full, const char *row) {
    run_case(fpost, ppost, fpost, ppost, 0, full, row);
    run_case(rng(), rng() & 0xFFFFu, fpost, ppost, 1 + rng() % 3, full, row);
}

void functest_Start_select_main_step(void) {
    /* literal rows: flags and pad at entry, flags and pad the draw leaves, the call that changes them (0: none), the state word afterwards (NO_STORE: untouched) */
    static const struct {
        u32 fpre, ppre, fpost, ppost;
        unsigned chg_at;
        u32 want;
    } rows[] = {
        {0x40000000u, 0x0000u, 0x40000000u, 0x0000u, 0, 2}, {0x40000001u, 0x0000u, 0x40000001u, 0x0000u, 0, 3}, {0x40000002u, 0x0000u, 0x40000002u, 0x0000u, 0, 4},
        {0x40000003u, 0x0000u, 0x40000003u, 0x0000u, 0, 5}, {0x40000004u, 0x0000u, 0x40000004u, 0x0000u, 0, 6}, {0x40000005u, 0x0000u, 0x40000005u, 0x0000u, 0, 8},
        {0x40000006u, 0x0000u, 0x40000006u, 0x0000u, 0, NO_STORE}, {0x400000FFu, 0x0009u, 0x400000FFu, 0x0009u, 0, NO_STORE}, {0x400000A0u, 0x0001u, 0x400000A0u, 0x0001u, 0, NO_STORE},
        {0xC0000102u, 0xFFFFu, 0xC0000102u, 0xFFFFu, 0, 4}, {0x00000000u, 0x0000u, 0x00000000u, 0x0000u, 0, NO_STORE}, {0x00000000u, 0x0001u, 0x00000000u, 0x0001u, 0, 7},
        {0x00000000u, 0x0008u, 0x00000000u, 0x0008u, 0, 8}, {0x00000000u, 0x0009u, 0x00000000u, 0x0009u, 0, 7}, {0x00000003u, 0x0002u, 0x00000003u, 0x0002u, 0, NO_STORE},
        {BIT31, 0x0004u, BIT31, 0x0004u, 0, NO_STORE}, {0x3FFFFFFFu, 0x8000u, 0x3FFFFFFFu, 0x8000u, 0, NO_STORE}, {0x3FFFFFFFu, 0xFFF8u, 0x3FFFFFFFu, 0xFFF8u, 0, 8},
        {0x00000005u, 0xFFF7u, 0x00000005u, 0xFFF7u, 0, 7}, {0x00400000u, 0x0010u, 0x00400000u, 0x0010u, 0, NO_STORE},
        /* the draw changes them (the decision is from the post-draw values): a pending answer (byte 0: 2) is gone, the pad's bit 0 decides: 7 */
        {0x40000000u, 0x0000u, 0x00000000u, 0x0001u, 1, 7},
        /* no answer and bit 0 at entry (7) become an answer with byte 5: 8 */
        {0x00000000u, 0x0001u, 0x40000005u, 0x0001u, 2, 8},
        /* the answer byte 1 (3) becomes byte 6: nothing */
        {0x40000001u, 0x0000u, 0x40000006u, 0x0000u, 3, NO_STORE},
        /* the flags unchanged, the pad bit 3 (8) becomes bit 0 (7) */
        {0x00000000u, 0x0008u, 0x00000000u, 0x0001u, 3, 7},
        /* the flags and the pad both change: the answer (4) and the pad (1) become nothing */
        {0x40000002u, 0x0001u, 0x00000000u, 0x0000u, 1, NO_STORE},
        /* the draw sets bit 30 with byte 4 while the pad stays at bit 0: the answer wins: 6 */
        {0x00000000u, 0x0001u, 0x40000004u, 0x0001u, 1, 6},
    };
    unsigned i, f;
    u32 b, p;

    fm_pattern();
    fm_save(&im_base);

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        s32 a;
        u32 m = model(F_NONE, rows[i].fpre, rows[i].ppre, rows[i].fpost, rows[i].ppost, &a);

        FT_CHECK(m == rows[i].want); /* the model against the hand-derived row */
        run_case(rows[i].fpre, rows[i].ppre, rows[i].fpost, rows[i].ppost, rows[i].chg_at, 1, "row");
        FT_CHECK(rd32(STATE) == rows[i].want || rows[i].want == NO_STORE);
    }
    FT_CHECK(n_full == sizeof(rows) / sizeof(rows[0]) && n_far == 2 * n_full && n_far_ok == n_far);

    /* every low byte with bit 30 set, other bits seeded; the pad seeded too (it is not read) */
    for (b = 0; b < 256; b++)
        for (f = 0; f < 4; f++)
            run_pair(0x40000000u | (rng() & 0xBFFFFF00u) | b, rng() & 0xFFFFu, 1, "b30");

    /* every pad halfword with bit 30 clear (the low byte seeded), and with it set */
    for (p = 0; p < 0x10000; p++) {
        run_pair((rng() & 0xBFFFFFFFu), p, (p & 0x3F) == 0, "pad");
        if ((p & 0xFFF) == 0)
            run_pair(0x40000000u | (rng() & 0xBFFFFFFFu), p, 1, "pad30");
    }
    FT_CHECK(n_far == 2 * n_full && n_far_ok == n_far);
    FT_CHECK(n_bad == 0);
    FT_CHECK(n_chg > 60000 && n_chg_diff > 40000); /* most changed runs decide differently from their entry values */

    /* each flawed model must differ from the C on at least three runs */
    for (f = 1; f < F_NFLAW; f++) {
        if (rej[f] < 3) {
            fprintf(stderr, "Start_select_main_step: flawed model %u rejected only %u of %u times\n", f, rej[f], runs[f]);
            FT_CHECK(0);
        } else {
            FT_CHECK(1);
        }
        if (getenv("FT_COUNTS"))
            fprintf(stderr, "  flaw %2u rejected %u/%u\n", f, rej[f], runs[f]);
    }
    if (getenv("FT_COUNTS"))
        fprintf(stderr, "Start_select_main_step: %u calls (%u with the complete images, %u far-store controls), %u changed by the draw (%u decide differently from the entry values), %u bad\n", n_calls, n_full, n_far, n_chg,
                n_chg_diff, n_bad);
}
