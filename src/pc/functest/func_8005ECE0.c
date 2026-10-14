/* Equivalence test of the FUNCTIONAL `func_8005ECE0` (src/main/game_800485E4.c, 188 bytes, m7-userpath33): the START screen's second step. The expectation comes from the original asm
 * (func_8005ECE0.s of the matching build's split), in the order of its accesses:
 *
 *   - it calls func_80061E0C (no argument; the asm func_80062028 it calls is replaced by a recording stand-in here, three calls per draw) first, then reads the word D_80098A58 once;
 *   - bit 30 set: the low byte selects through the six-entry table of the jump table: 0 to 4 store 2 to 6, 5 stores 8, a byte of 6 or more stores nothing (an unsigned compare);
 *   - bit 30 clear: the halfword D_800C0C2A (read unsigned): bit 0 stores 7; else bit 3 stores 8; else nothing;
 *   - the store goes to the word the argument points at; the answer is 0 on every path; nothing else is written (the two words are only read).
 *
 * Expectations: (1) the model `model()` (the asm above) against the C on every low byte with bit 30 set, 4 seeded fillings of the other flag bits each, and on all 65,536 pad halfwords with bit
 * 30 clear (flag words seeded) and with it set (to show the pad is not read then); (2) literal rows (hand-derived); (3) the draw ran exactly once per call (3 stand-in calls, the scratchpad
 * pointer ends where the draw leaves it) and the words around the state word, D_80098A58 and D_800C0C2A are unchanged; (4) the flawed models F_*, each differing from the C on at least three
 * runs. Synthetic data in `ps1ram`. */
#include "functest.h"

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

s32 func_8005ECE0(u32 *state_word);

#define OFF_FLAGS 0x00098A58u  /* D_80098A58 */
#define OFF_PAD 0x000C0C2Au    /* D_800C0C2A (halfword) */
#define OFF_DBP 0x00098934u    /* D_80098934 */
#define OFF_MAX 0x000B5260u    /* D_800B5260 (halfword, the gauge maximum: 0 draws no cell) */
#define OFF_LIFE 0x000B521Eu   /* D_800B521E */
#define OFF_ZENNY 0x000C1B2Cu  /* D_800C1B2C */
#define OFF_FRAMES 0x000C1B1Cu /* D_800C1B1C */
#define OT_OFF 0x78u
#define SCR_PTR 0x70u
#define BUF 0x001B0000u
#define DB 0x001C0000u
#define STATE 0x001A0010u /* the state word; guards at -4 and +4 */
#define NO_STORE 0x5EED0001u
#define BIT31 (0x7FFFFFFFu + 1u)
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
    F_NFLAW
};

static unsigned rej[F_NFLAW], runs[F_NFLAW], n_calls, n_bad;
static unsigned hook_n;

static u32 rng_state = 0x5ECE0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 hook_num(u32 prim, u32 xy, s32 value, s32 flags) {
    (void)xy;
    (void)value;
    (void)flags;
    hook_n++;
    return prim;
}

/* the asm: the value stored (NO_STORE when none) and the answer */
static u32 model(int flaw, u32 flags, u32 pad, s32 *ans) {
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

static u32 rd32(u32 off) {
    u32 v;

    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

static void quiet_setup(u32 flags, u32 pad) {
    u16 h = (u16)pad;
    u32 v;

    memset(ps1ram + BUF, 0, 0x400);
    memset(ps1ram + DB, 0, 0x100);
    wr32(OFF_FLAGS, flags);
    memcpy(ps1ram + OFF_PAD, &h, 2);
    wr32(OFF_DBP, PS1(DB));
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

static void run_case(u32 flags, u32 pad, const char *row) {
    u32 want, got, scr;
    s32 ans, want_ans;
    int f, ok;

    quiet_setup(flags, pad);
    hook_n = 0;
    ft_hook_func_80062028 = hook_num;
    ans = func_8005ECE0((u32 *)(ps1ram + STATE));
    ft_hook_func_80062028 = NULL;
    n_calls++;
    got = rd32(STATE);
    want = model(F_NONE, flags, pad, &want_ans);
    ok = got == want && ans == want_ans && hook_n == 3 && rd32(STATE - 4) == 0x6A6A6A01u && rd32(STATE + 4) == 0x6A6A6A02u && rd32(OFF_FLAGS) == flags;
    memcpy(&scr, g_scratch + SCR_PTR, 4);
    ok = ok && scr == PS1(BUF) + 0x14u;
    {
        u16 h;

        memcpy(&h, ps1ram + OFF_PAD, 2);
        ok = ok && h == (u16)pad;
    }
    if (!ok) {
        n_bad++;
        fprintf(stderr, "func_8005ECE0(%s flags 0x%08X pad 0x%04X): state 0x%08X want 0x%08X, answer %d want %d, draws %u\n", row, flags, pad, got, want, ans, want_ans, hook_n);
    }
    FT_CHECK(ok);
    for (f = 1; f < F_NFLAW; f++) {
        s32 a2;
        u32 w2 = model(f, flags, pad, &a2);

        runs[f]++;
        if (w2 != got || a2 != ans)
            rej[f]++;
    }
}

void functest_func_8005ECE0(void) {
    /* literal rows: flags, pad, the state word afterwards (NO_STORE: untouched) */
    static const struct {
        u32 flags, pad, want;
    } rows[] = {
        {0x40000000u, 0x0000u, 2}, {0x40000001u, 0x0000u, 3}, {0x40000002u, 0x0000u, 4}, {0x40000003u, 0x0000u, 5}, {0x40000004u, 0x0000u, 6},
        {0x40000005u, 0x0000u, 8}, {0x40000006u, 0x0000u, NO_STORE}, {0x400000FFu, 0x0009u, NO_STORE}, {0x400000A0u, 0x0001u, NO_STORE},
        {0xC0000102u, 0xFFFFu, 4}, {0x00000000u, 0x0000u, NO_STORE}, {0x00000000u, 0x0001u, 7}, {0x00000000u, 0x0008u, 8},
        {0x00000000u, 0x0009u, 7}, {0x00000003u, 0x0002u, NO_STORE}, {BIT31, 0x0004u, NO_STORE}, {0x3FFFFFFFu, 0x8000u, NO_STORE},
        {0x3FFFFFFFu, 0xFFF8u, 8}, {0x00000005u, 0xFFF7u, 7}, {0x00400000u, 0x0010u, NO_STORE},
    };
    unsigned i, f;
    u32 b, p;

    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        s32 a;
        u32 m = model(F_NONE, rows[i].flags, rows[i].pad, &a);

        FT_CHECK(m == rows[i].want); /* the model against the hand-derived row */
        run_case(rows[i].flags, rows[i].pad, "row");
        FT_CHECK(rd32(STATE) == rows[i].want);
    }

    /* every low byte with bit 30 set, other bits seeded; the pad seeded too (it is not read) */
    for (b = 0; b < 256; b++)
        for (f = 0; f < 4; f++)
            run_case(0x40000000u | (rng() & 0xBFFFFF00u) | b, rng() & 0xFFFFu, "b30");

    /* every pad halfword with bit 30 clear (the low byte seeded), and with it set */
    for (p = 0; p < 0x10000; p++) {
        run_case((rng() & 0xBFFFFFFFu), p, "pad");
        if ((p & 0xFFF) == 0)
            run_case(0x40000000u | (rng() & 0xBFFFFFFFu), p, "pad30");
    }

    /* each flawed model must differ from the C on at least three runs */
    for (f = 1; f < F_NFLAW; f++) {
        if (rej[f] < 3) {
            fprintf(stderr, "func_8005ECE0: flawed model %u rejected only %u of %u times\n", f, rej[f], runs[f]);
            FT_CHECK(0);
        } else {
            FT_CHECK(1);
        }
        if (getenv("FT_COUNTS"))
            fprintf(stderr, "  flaw %2u rejected %u/%u\n", f, rej[f], runs[f]);
    }
    if (getenv("FT_COUNTS"))
        fprintf(stderr, "func_8005ECE0: %u calls, %u bad\n", n_calls, n_bad);
}
