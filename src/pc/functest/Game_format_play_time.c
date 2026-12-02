/* Equivalence test of the FUNCTIONAL `Game_format_play_time` (src/main/game_80064060.c): splits the game's frame counter Game_play_frames (30 frames to the second)
 * into hours, minutes and seconds and stores the six decimal digits (Play_time_digit_hours_tens..Play_time_digit_seconds_ones) and their glyph bytes (Moji_digit_glyphs indexed by the digit,
 * at Play_time_glyphs, Play_time_glyph_hours_ones, Play_time_glyph_minutes_tens, Play_time_glyph_minutes_ones, Play_time_glyph_seconds_tens, Play_time_glyph_seconds_ones). Title rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (Game_format_play_time.s of the matching build's split):
 *
 *   - the counter is a whole unsigned word; the divisions are multiply-high by reciprocals (unsigned `multu`, `mfhi`): v / 30 = hi(v * 0x88888889) >> 4
 *     (seconds s), s / 60 = hi(s * 0x88888889) >> 5 (minutes m), m / 60 likewise (hours h), x / 10 = hi(x * 0xCCCCCCCD) >> 3, h / 100 =
 *     hi(h * 0x51EB851F) >> 5; the remainders are x - 10 * (x / 10) (or 60 * m, 100 * (h / 100)): all unsigned, exact for every 32-bit counter;
 *   - the digits: [5] = s mod 10, [4] = (s mod 60) / 10, [3] = m mod 10, [2] = (m mod 60) / 10, [1] = h mod 10, [0] = (h mod 100) / 10; the hours
 *     therefore wrap at 100 (the tens digit) while the units digit is h mod 10;
 *   - each digit is stored as a byte and the byte Moji_digit_glyphs[digit] (unsigned load) at the glyph address; the glyph bytes at D_80097FD6 and
 *     D_80097FD9 (the two slots between the pairs) and every other byte are not written.
 *
 * Two independent expectations: (1) by construction: the digits come from formatting the time as "%02u:%02u:%02u" with 64-bit division (seconds =
 * counter / 30, the hours reduced modulo 100 for display), the glyph from the table; (2) `asm_model()`, the multiply-high sequence above on
 * 32-bit/64-bit arithmetic. Neither calls the C. Synthetic data at the symbols' offsets: a glyph table of 16 distinct bytes, none equal to a digit or
 * to the sentinel, every byte of the two output areas a sentinel (0xEE) before the call and compared afterwards. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SIGN_BIT (1u << 31) /* a 32-bit value, not an address */

void Game_format_play_time(void);

#define CNT_OFF 0x000C1B1Cu /* Game_play_frames: the frame counter */
#define TBL_OFF 0x0008D028u /* Moji_digit_glyphs: the glyph byte of each digit */
#define TBL_LEN 16u
#define DIG_LO 0x000987F0u /* the six digits at 0x98800..0x98805 */
#define DIG_LEN 0x20u
#define GLY_LO 0x00097FC0u /* the glyphs at 0x97FD4 5 7 8 A B, 0x97FD6 and 0x97FD9 left alone */
#define GLY_LEN 0x40u

static const u32 GLY_OFF[6] = {0x97FD4u, 0x97FD5u, 0x97FD7u, 0x97FD8u, 0x97FDAu, 0x97FDBu};
#define DIG_OFF 0x98800u

static u8 want_dig[DIG_LEN], want_gly[GLY_LEN];
static u8 mdl_dig[DIG_LEN], mdl_gly[GLY_LEN];

static u32 rng_state = 0x679B8u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 mulhi(u32 a, u32 b) {
    return (u32)(((uint64_t)a * b) >> 32);
}

static u8 glyph(u32 digit) {
    return ps1ram[TBL_OFF + digit];
}

/* the asm: reciprocals and shifts, the registers' roles as in the listing */
static void asm_model(u32 counter, u8 *dig, u8 *gly) {
    u32 a1 = mulhi(counter, 0x88888889u) >> 4;      /* seconds */
    u32 a0 = mulhi(a1, 0x88888889u) >> 5;           /* minutes */
    u32 t0 = mulhi(a1, 0xCCCCCCCDu);                /* seconds / 10 (before the shift) */
    u32 v0 = a1 - a0 * 60;                          /* seconds mod 60 */
    u32 t1 = mulhi(v0, 0xCCCCCCCDu);
    u32 a2 = mulhi(a0, 0x88888889u) >> 5;           /* hours */
    u32 t2 = mulhi(a0, 0xCCCCCCCDu);
    u32 t3, h100, hr100, a0b, a1b;
    u32 d;

    v0 = a0 - a2 * 60; /* minutes mod 60 */
    t3 = mulhi(v0, 0xCCCCCCCDu);

    d = a1 - (t0 >> 3) * 10; /* seconds mod 10 */
    dig[DIG_OFF - DIG_LO + 5] = (u8)d;
    gly[GLY_OFF[5] - GLY_LO] = glyph(d);
    d = t1 >> 3; /* (seconds mod 60) / 10 */
    dig[DIG_OFF - DIG_LO + 4] = (u8)d;
    gly[GLY_OFF[4] - GLY_LO] = glyph(d);
    d = a0 - (t2 >> 3) * 10; /* minutes mod 10 */
    dig[DIG_OFF - DIG_LO + 3] = (u8)d;
    gly[GLY_OFF[3] - GLY_LO] = glyph(d);
    h100 = mulhi(a2, 0x51EB851Fu) >> 5; /* hours / 100 */
    d = t3 >> 3;                        /* (minutes mod 60) / 10 */
    dig[DIG_OFF - DIG_LO + 2] = (u8)d;
    gly[GLY_OFF[2] - GLY_LO] = glyph(d);
    hr100 = a2 - h100 * 100; /* hours mod 100 */
    a0b = mulhi(a2, 0xCCCCCCCDu);
    d = a2 - (a0b >> 3) * 10; /* hours mod 10 */
    dig[DIG_OFF - DIG_LO + 1] = (u8)d;
    gly[GLY_OFF[1] - GLY_LO] = glyph(d);
    a1b = mulhi(hr100, 0xCCCCCCCDu);
    d = a1b >> 3; /* (hours mod 100) / 10 */
    dig[DIG_OFF - DIG_LO + 0] = (u8)d;
    gly[GLY_OFF[0] - GLY_LO] = glyph(d);
}

/* by construction: format the time, take the characters */
static void by_construction(u32 counter, u8 *dig, u8 *gly) {
    char text[32];
    uint64_t total = counter / 30u;
    unsigned ss = (unsigned)(total % 60), mm = (unsigned)((total / 60) % 60), hh = (unsigned)((total / 3600) % 100);
    int k;

    snprintf(text, sizeof(text), "%02u%02u%02u", hh, mm, ss);
    for (k = 0; k < 6; k++) {
        dig[DIG_OFF - DIG_LO + (u32)k] = (u8)(text[k] - '0');
        gly[GLY_OFF[k] - GLY_LO] = glyph((u32)(text[k] - '0'));
    }
}

static void fill(void) {
    memset(ps1ram + DIG_LO, 0xEE, DIG_LEN);
    memset(ps1ram + GLY_LO, 0xEE, GLY_LEN);
}

static void expect_image(u32 counter) {
    memset(want_dig, 0xEE, sizeof(want_dig));
    memset(want_gly, 0xEE, sizeof(want_gly));
    memset(mdl_dig, 0xEE, sizeof(mdl_dig));
    memset(mdl_gly, 0xEE, sizeof(mdl_gly));
    by_construction(counter, want_dig, want_gly);
    asm_model(counter, mdl_dig, mdl_gly);
}

/* one counter value: returns 1 when the call matches both models */
static int run(u32 counter) {
    int ok;

    expect_image(counter);
    ok = memcmp(want_dig, mdl_dig, DIG_LEN) == 0 && memcmp(want_gly, mdl_gly, GLY_LEN) == 0;
    memcpy(ps1ram + CNT_OFF, &counter, 4);
    fill();
    Game_format_play_time();
    ok = ok && memcmp(ps1ram + DIG_LO, want_dig, DIG_LEN) == 0 && memcmp(ps1ram + GLY_LO, want_gly, GLY_LEN) == 0;
    if (!ok)
        fprintf(stderr, "Game_format_play_time: counter %u (0x%08X): digits %d%d:%d%d:%d%d expected, got %d%d:%d%d:%d%d\n", counter, counter, want_dig[DIG_OFF - DIG_LO],
                want_dig[DIG_OFF - DIG_LO + 1], want_dig[DIG_OFF - DIG_LO + 2], want_dig[DIG_OFF - DIG_LO + 3], want_dig[DIG_OFF - DIG_LO + 4],
                want_dig[DIG_OFF - DIG_LO + 5], ps1ram[DIG_OFF], ps1ram[DIG_OFF + 1], ps1ram[DIG_OFF + 2], ps1ram[DIG_OFF + 3], ps1ram[DIG_OFF + 4],
                ps1ram[DIG_OFF + 5]);
    return ok;
}

#define FRAMES(h, m, s, f) (((((u32)(h) * 60u + (m)) * 60u + (s)) * 30u) + (f))

static u32 frames(u32 h, u32 m, u32 s, u32 f) {
    return FRAMES(h, m, s, f);
}

void functest_Game_format_play_time(void) {
    u32 k, h, m, s, n;
    static const u32 EDGE[] = {0u, 1u, 29u, 30u, 31u, 59u, 60u, 299u, 300u, 301u, 1799u, 1800u, 1801u, 107999u, 108000u, 108001u, 0x7FFFFFFFu,
                               SIGN_BIT, 0xFFFFFFFFu, 0xFFFFFFE2u, 0xFFFFFFE1u, 0x10000u, 0xFFFFu, 0x1000000u};

    /* the glyph table: 16 distinct bytes, neither a digit nor the sentinel */
    for (k = 0; k < TBL_LEN; k++)
        ps1ram[TBL_OFF + k] = (u8)(0xC0 + 3 * k);
    memset(ps1ram + TBL_OFF - 8, 0xD5, 8); /* the bytes around it are not part of the table */
    memset(ps1ram + TBL_OFF + TBL_LEN, 0xD6, 8);

    /* hand-derived pins: 0; one frame short of a second; exactly 1 s; 59 s 29 frames; 1 min; 59 min 59 s; 1 h; 99 h 59 m 59 s; 100 h (the tens
     * digit wraps to 0, the units digit is 0); 0xFFFFFFFF (143165576 s = 39768 h 12 m 56 s: digits 68:12:56) */
    {
        static const struct {
            u32 counter;
            const char *want; /* hhmmss */
        } P[] = {{0, "000000"},
                 {29, "000000"},
                 {30, "000001"},
                 {FRAMES(0, 0, 59, 29), "000059"},
                 {FRAMES(0, 1, 0, 0), "000100"},
                 {FRAMES(0, 59, 59, 29), "005959"},
                 {FRAMES(1, 0, 0, 0), "010000"},
                 {FRAMES(99, 59, 59, 29), "995959"},
                 {FRAMES(100, 0, 0, 0), "000000"},
                 {FRAMES(100, 0, 0, 1), "000000"},
                 {FRAMES(123, 4, 5, 6), "230405"},
                 {0xFFFFFFFFu, "681256"}};

        for (k = 0; k < sizeof(P) / sizeof(P[0]); k++) {
            char got[8];
            int i;

            memcpy(ps1ram + CNT_OFF, &P[k].counter, 4);
            fill();
            Game_format_play_time();
            for (i = 0; i < 6; i++)
                got[i] = (char)('0' + ps1ram[DIG_OFF + (u32)i]);
            got[6] = 0;
            FT_CHECK(strcmp(got, P[k].want) == 0);
            for (i = 0; i < 6; i++)
                FT_CHECK(ps1ram[GLY_OFF[i]] == glyph((u32)(P[k].want[i] - '0')));
            FT_CHECK(ps1ram[0x97FD6] == 0xEE && ps1ram[0x97FD9] == 0xEE); /* the two slots between the pairs are left alone */
        }
    }

    /* edge counters and their neighbours */
    for (k = 0; k < sizeof(EDGE) / sizeof(EDGE[0]); k++)
        for (n = 0; n < 5; n++)
            FT_CHECK(run(EDGE[k] + n - 2));

    /* every second of the first two hours (a check per second: the 30 frames of each, first, middle and last, together) */
    for (s = 0; s < 7500; s++) {
        int ok = run(s * 30) && run(s * 30 + 14) && run(s * 30 + 29);

        FT_CHECK(ok);
    }

    /* every hour boundary up to 140 h with the frame before and after, the minute and second at 0 and at their maxima */
    for (h = 0; h < 140; h++) {
        int ok = run(frames(h, 0, 0, 0)) && run(frames(h, 0, 0, 0) - 1) && run(frames(h, 59, 59, 29)) && run(frames(h, 59, 59, 29) + 1) &&
                 run(frames(h, 30, 30, 15));
        FT_CHECK(ok);
    }

    /* every (h, m, s) at a few hours: all 3600 per hour for hours 0, 9, 10, 99 and 100 */
    {
        static const u32 HOURS[] = {0, 9, 10, 99, 100, 101, 199, 200};
        for (k = 0; k < sizeof(HOURS) / sizeof(HOURS[0]); k++)
            for (m = 0; m < 60; m++) {
                int ok = 1;
                for (s = 0; s < 60; s++)
                    ok = ok && run(frames(HOURS[k], m, s, s % 30));
                FT_CHECK(ok);
            }
    }

    /* random counters: all 32 bits, and random times */
    for (k = 0; k < 20000; k++)
        FT_CHECK(run(rng()));
    for (k = 0; k < 20000; k++)
        FT_CHECK(run(frames(rng() % 39769u, rng() % 60, rng() % 60, rng() % 30)));
}
