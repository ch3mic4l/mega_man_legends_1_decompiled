/* Equivalence test of the FUNCTIONAL `func_8001DA8C` (src/main/game_80017618.c): sets scene flag n and applies the flags that follow from it. Boot rung of
 * `build/pc/fncov/default.json`. Its callees are C and run for real: Sce_flag_test (reads a flag bit) and Sce_flag_clear (clears a flag bit, tested by
 * Sce_flag_clear.c) and the function itself, recursively.
 * The expectation comes from the original asm, read instruction by instruction (func_8001DA8C.s of the matching build's split), n the argument:
 *
 *   - the flag byte is Sce_flag + (n >> 3) (logical shift of the whole 32-bit argument), the bit 0x80 shifted right (arithmetic, a positive value) by
 *     n & 7: it is or'ed in and the byte stored back; no other flag byte is touched here;
 *   - n - 0x500 as an unsigned compare against 0x20: exactly 0x500..0x51F: the 32-byte list Moji_scenario_list is scanned from its first byte; the first zero
 *     byte gets the low byte of n + 1 and the scan ends; a full list is left as it is (the loop ends at 32, no store);
 *   - the signed byte D_800B531C: when it is nonzero and n - 0x53A is below 3 (unsigned: 0x53A..0x53C), it becomes the sum of the three flag tests of
 *     0x53A, 0x53B, 0x53C (each 0 or 1, so 0..3); a zero byte stays zero, and so does a nonzero one for any other n;
 *   - then n - 0x500 against 0x80 (unsigned): at or above it (n below 0x500, or 0x580 and up) the function goes to the 0x2A/0x51 tests; below it, in
 *     order: below 0x20 (0x500..0x51F): the function calls itself with n + 0x80 and then goes to the 0x2A/0x51 tests (which cannot match: n is
 *     0x500-based); 0x520..0x53F: none of the dependants below happens for the other values, and the function ends WITHOUT the 0x2A/0x51 tests: n == 0x528
 *     calls itself with 0x582..0x587, 0x5C1, 0x5C2 (in this order), then, independent tests in turn, n == 0x53A calls Sce_flag_clear(0x5BA) and itself with
 *     0x5BB, n == 0x53B calls Sce_flag_clear(0x5BB) and itself with 0x5BC, n == 0x53C calls Sce_flag_clear(0x5BC); 0x540..0x543: itself with n + 0x80
 *     and on to the 0x2A/0x51 tests; 0x544..0x557: return; 0x558..0x57F: itself with n + 0x80 and on to the tests;
 *   - the 0x2A/0x51 tests: n == 0x2A calls itself with 0x580, 0x581, 0x5C3; n == 0x51 with 0x5BA, 0x588, 0x589.
 *
 * Two independent expectations per case: (1) by construction (`ref_set`): the dependants are listed as sets by their meaning; (2) `asm_model()`, the asm's
 * branch order with the labels as gotos. Neither calls the C. Synthetic data in `ps1ram`: the flag area (0x400 bytes around Sce_flag, which covers the byte
 * of every argument up to 0xFFF), the two lists Moji_scenario_short_list (3) and Moji_scenario_list (32) with margins, the byte D_800B531C with margins; filled with zeros, ones,
 * a pattern or random bytes, the list with a number of used places that puts the free place first, in the middle, last or nowhere (full), the sum byte
 * 0, 1, 2, 3, 0x7F, 0x80, 0xFF. The full windows are compared. Arguments: every value 0..0xFFF in four state mixes, every special value in all states,
 * and random ones. Not called: an argument whose byte address leaves the 2 MiB of RAM (n >= 0xA0E440; as for Sce_flag_clear: an unchecked access, not a
 * stop). Reachability: not audited for this function (see the report). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>
#include "scene.h"

#define FLAG_OFF 0x000BE378u  /* Sce_flag */
#define LIST3_OFF 0x000B5600u /* Moji_scenario_short_list: 3 bytes */
#define LIST32_OFF 0x000B5604u /* Moji_scenario_list: 32 bytes */
#define SUM_OFF 0x000B531Cu   /* D_800B531C */
#define AREA_F 0x000BE300u
#define AREA_F_LEN 0x400u
#define AREA_L 0x000B5580u
#define AREA_L_LEN 0x100u
#define AREA_S 0x000B5300u
#define AREA_S_LEN 0x40u

typedef struct {
    u8 f[AREA_F_LEN];
    u8 l[AREA_L_LEN];
    u8 s[AREA_S_LEN];
} Img;

static Img before, want_c, want_m;

static u32 rng_state = 0x1DA8Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

#define FB(img, n) ((img)->f[FLAG_OFF - AREA_F + ((n) >> 3)])
#define L32(img, i) ((img)->l[LIST32_OFF - AREA_L + (i)])
#define L3(img, i) ((img)->l[LIST3_OFF - AREA_L + (i)])
#define SUMB(img) ((img)->s[SUM_OFF - AREA_S])

/* n of the dependants below as one place: the flag test, 0 or 1 */
static int flag_is_set(const Img *m, u32 n) {
    return (FB(m, n) & (0x80u >> (n & 7))) != 0;
}

/* Sce_flag_clear as the asm reads it (see Sce_flag_clear.c): the flag bit is cleared; 0x500..0x51F also clears the first entry n - 0x4FF of each list */
static void model_clear(Img *m, u32 n) {
    u32 i, e;

    FB(m, n) &= (u8)~(0x80u >> (n & 7));
    if (n - 0x500u < 0x20u) {
        e = n - 0x4FFu;
        for (i = 0; i < 32; i++)
            if (L32(m, i) == e) {
                L32(m, i) = 0;
                break;
            }
        for (i = 0; i < 3; i++)
            if (L3(m, i) == e) {
                L3(m, i) = 0;
                break;
            }
    }
}

/* ---- the asm's branch order ---- */
static void asm_model(Img *m, u32 n) {
    u32 v1;
    s32 i;

    FB(m, n) |= (u8)(0x80u >> (n & 7));
    if (!((n - 0x500u) < 0x20u))
        goto L_0C;
    for (i = 0; i < 0x20; i++) {
        if (L32(m, i) == 0) {
            L32(m, i) = (u8)(n + 1);
            break;
        }
    }
L_0C:
    if ((s8)SUMB(m) == 0)
        goto L_5C;
    if (!((n - 0x53Au) < 3u))
        goto L_60;
    SUMB(m) = (u8)(flag_is_set(m, 0x53A) + flag_is_set(m, 0x53B) + flag_is_set(m, 0x53C));
L_5C:
L_60:
    v1 = n - 0x500u;
    if (!(v1 < 0x80u))
        goto L_C68;
    if (!(v1 < 0x20u))
        goto L_B90;
    goto L_C60;
L_B90:
    if (!((n - 0x520u) < 0x20u))
        goto L_C38;
    if (n != 0x528u)
        goto L_BE8;
    asm_model(m, 0x582);
    asm_model(m, 0x583);
    asm_model(m, 0x584);
    asm_model(m, 0x585);
    asm_model(m, 0x586);
    asm_model(m, 0x587);
    asm_model(m, 0x5C1);
    asm_model(m, 0x5C2);
L_BE8:
    if (n != 0x53Au)
        goto L_C04;
    model_clear(m, 0x5BA);
    asm_model(m, 0x5BB);
L_C04:
    if (n != 0x53Bu)
        goto L_C20;
    model_clear(m, 0x5BB);
    asm_model(m, 0x5BC);
L_C20:
    if (n != 0x53Cu)
        return;
    model_clear(m, 0x5BC);
    return;
L_C38:
    if ((n - 0x540u) < 4u)
        goto L_C60;
    if ((n - 0x544u) < 0x14u)
        return;
    if (!((n - 0x558u) < 0x28u))
        goto L_C6C;
L_C60:
    asm_model(m, n + 0x80u);
L_C68:
L_C6C:
    if (n != 0x2Au)
        goto L_C90;
    asm_model(m, 0x580);
    asm_model(m, 0x581);
    asm_model(m, 0x5C3);
L_C90:
    if (n != 0x51u)
        return;
    asm_model(m, 0x5BA);
    asm_model(m, 0x588);
    asm_model(m, 0x589);
}

/* ---- by construction ---- */
static void ref_set(Img *m, u32 n) {
    u32 i;

    FB(m, n) |= (u8)(1u << (7 - (n & 7)));
    if (n >= 0x500u && n <= 0x51Fu) {
        for (i = 0; i < 32; i++)
            if (L32(m, i) == 0) {
                L32(m, i) = (u8)(n + 1);
                break;
            }
    }
    if (SUMB(m) != 0 && n >= 0x53Au && n <= 0x53Cu)
        SUMB(m) = (u8)(flag_is_set(m, 0x53A) + flag_is_set(m, 0x53B) + flag_is_set(m, 0x53C));
    if ((n >= 0x500u && n <= 0x51Fu) || (n >= 0x540u && n <= 0x543u) || (n >= 0x558u && n <= 0x57Fu))
        ref_set(m, n + 0x80u);
    if (n == 0x528u) {
        static const u16 DEP[8] = {0x582, 0x583, 0x584, 0x585, 0x586, 0x587, 0x5C1, 0x5C2};

        for (i = 0; i < 8; i++)
            ref_set(m, DEP[i]);
    }
    if (n == 0x53Au) {
        model_clear(m, 0x5BA);
        ref_set(m, 0x5BB);
    }
    if (n == 0x53Bu) {
        model_clear(m, 0x5BB);
        ref_set(m, 0x5BC);
    }
    if (n == 0x53Cu)
        model_clear(m, 0x5BC);
    if (n == 0x2Au) {
        ref_set(m, 0x580);
        ref_set(m, 0x581);
        ref_set(m, 0x5C3);
    }
    if (n == 0x51u) {
        ref_set(m, 0x5BA);
        ref_set(m, 0x588);
        ref_set(m, 0x589);
    }
}

static int ncalls, nlist, nlistfull, nsum, nsumzero, ndep, n528, n53x, nspecial;

/* fmode: flag bytes 0 zeros, 1 ones, 2 pattern, 3 random; lmode: list32 used places (0..32 as the count of nonzero bytes first, then zero), 33 random;
 * smode: the sum byte */
static void run_case(u32 n, u32 fmode, u32 lmode, u8 sum) {
    u32 i;
    int ok;

    for (i = 0; i < AREA_F_LEN; i++)
        before.f[i] = fmode == 0 ? 0 : fmode == 1 ? 0xFF : fmode == 2 ? (u8)((i * 0x35u + n) & 0xFF) : (u8)rng();
    for (i = 0; i < AREA_L_LEN; i++)
        before.l[i] = (u8)rng();
    for (i = 0; i < AREA_S_LEN; i++)
        before.s[i] = (u8)rng();
    if (lmode <= 32) {
        for (i = 0; i < 32; i++)
            L32(&before, i) = i < lmode ? (u8)(0x41 + (rng() & 0x3F)) : 0;
    } else {
        for (i = 0; i < 32; i++)
            L32(&before, i) = (rng() & 3) ? (u8)rng() : 0;
    }
    for (i = 0; i < 3; i++)
        L3(&before, i) = (u8)(rng() & 3 ? 0x41 + (rng() & 0x3F) : (n - 0x4FFu) & 0xFF);
    SUMB(&before) = sum;
    want_c = before;
    want_m = before;
    ref_set(&want_c, n);
    asm_model(&want_m, n);
    FT_CHECK(memcmp(&want_c, &want_m, sizeof(Img)) == 0);

    memcpy(ps1ram + AREA_F, before.f, AREA_F_LEN);
    memcpy(ps1ram + AREA_L, before.l, AREA_L_LEN);
    memcpy(ps1ram + AREA_S, before.s, AREA_S_LEN);
    func_8001DA8C(n);
    ok = memcmp(ps1ram + AREA_F, want_c.f, AREA_F_LEN) == 0 && memcmp(ps1ram + AREA_L, want_c.l, AREA_L_LEN) == 0 &&
         memcmp(ps1ram + AREA_S, want_c.s, AREA_S_LEN) == 0;
    ncalls++;
    if (n - 0x500u < 0x20u) {
        nlist++;
        if (lmode == 32)
            nlistfull++;
    }
    if (n - 0x53Au < 3u) {
        n53x++;
        if (sum != 0)
            nsum++;
        else
            nsumzero++;
    }
    if (n == 0x528u)
        n528++;
    if (n == 0x2Au || n == 0x51u)
        nspecial++;
    if (n - 0x500u < 0x80u && n - 0x520u >= 0x20u)
        ndep++;
    if (!ok) {
        fprintf(stderr, "func_8001DA8C(0x%X, fmode %u, list %u, sum 0x%02X): memory differs from the expected image\n", n, fmode, lmode, sum);
        for (i = 0; i < AREA_F_LEN; i++)
            if (ps1ram[AREA_F + i] != want_c.f[i]) {
                fprintf(stderr, "  flag area +0x%X (flag byte %u): got 0x%02X want 0x%02X\n", i, i - (FLAG_OFF - AREA_F), ps1ram[AREA_F + i], want_c.f[i]);
                break;
            }
        for (i = 0; i < AREA_L_LEN; i++)
            if (ps1ram[AREA_L + i] != want_c.l[i]) {
                fprintf(stderr, "  list area +0x%X: got 0x%02X want 0x%02X\n", i, ps1ram[AREA_L + i], want_c.l[i]);
                break;
            }
        for (i = 0; i < AREA_S_LEN; i++)
            if (ps1ram[AREA_S + i] != want_c.s[i]) {
                fprintf(stderr, "  sum area +0x%X: got 0x%02X want 0x%02X\n", i, ps1ram[AREA_S + i], want_c.s[i]);
                break;
            }
    }
    FT_CHECK(ok);
}

void functest_func_8001DA8C(void) {
    static const u8 SUM[] = {0, 1, 2, 3, 0x7F, 0x80, 0xFF};
    static const u16 SPECIAL[] = {0x2A, 0x51, 0x4FF, 0x500, 0x501, 0x51F, 0x520, 0x527, 0x528, 0x529, 0x539, 0x53A, 0x53B, 0x53C, 0x53D, 0x53F, 0x540, 0x541,
                                  0x542, 0x543, 0x544, 0x545, 0x557, 0x558, 0x559, 0x57F, 0x580, 0x581, 0x582, 0x587, 0x588, 0x589, 0x5BA, 0x5BB, 0x5BC,
                                  0x5C1, 0x5C2, 0x5C3, 0x5D8, 0x5FF, 0x600, 0x0, 0x7, 0x8, 0x29, 0x2B, 0x50, 0x52, 0x7FF};
    static const u8 LMODE[] = {0, 1, 5, 30, 31, 32, 33};
    u32 a, b, c, d, i;

    ncalls = nlist = nlistfull = nsum = nsumzero = ndep = n528 = n53x = nspecial = 0;
    /* hand-derived pins: 0x2A sets 0x580, 0x581 and 0x5C3 (flag bytes 0xB0 bit 7, 0xB0 bit 6, 0xB8 bit 4); 0x500 with an empty list stores 1 in the first
     * place and sets 0x580; with a full list stores nothing */
    run_case(0x2A, 0, 0, 0);
    run_case(0x500, 0, 0, 0);
    run_case(0x500, 0, 32, 0);
    run_case(0x51F, 0, 31, 0);
    run_case(0x528, 0, 0, 0);
    run_case(0x53A, 1, 0, 1);
    run_case(0x53B, 0, 0, 0xFF);
    run_case(0x53C, 3, 0, 2);
    run_case(0x51, 1, 0, 0);
    run_case(0x544, 0, 0, 0);
    /* every special value in every state */
    for (a = 0; a < sizeof(SPECIAL) / sizeof(SPECIAL[0]); a++)
        for (b = 0; b < 4; b++)
            for (c = 0; c < sizeof(LMODE); c++)
                for (d = 0; d < sizeof(SUM); d++)
                    run_case(SPECIAL[a], b, LMODE[c], SUM[d]);
    /* every argument 0..0xFFF in four state mixes */
    for (a = 0; a < 0x1000; a++) {
        run_case(a, a & 3, LMODE[a % 7], SUM[(a / 7) % 7]);
        run_case(a, (a + 1) & 3, LMODE[(a + 3) % 7], SUM[(a + 2) % 7]);
        run_case(a, (a + 2) & 3, rng() % 34u, SUM[rng() % 7u]);
        run_case(a, 0, rng() % 34u, 1);
    }
    /* the sum byte zero (stays zero) and 1 (recomputed) with every list state, on the three flags that feed it */
    for (a = 0x53A; a <= 0x53C; a++)
        for (b = 0; b < 4; b++)
            for (c = 0; c < 34; c++) {
                run_case(a, b, c, 0);
                run_case(a, b, c, 1);
            }
    /* random arguments, mostly in the flag range */
    for (i = 0; i < 20000; i++) {
        u32 r = rng();
        u32 n = (r & 3) ? 0x4F8u + (rng() % 0x1B0u) : rng() % 0x1000u;

        run_case(n, rng() & 3u, (rng() & 1) ? rng() % 34u : LMODE[rng() % 7u], (rng() & 1) ? SUM[rng() % 7u] : (u8)rng());
    }
    FT_CHECK(ncalls > 30000);
    FT_CHECK(nlist > 1000);
    FT_CHECK(nlistfull > 100);
    FT_CHECK(nsum > 100);
    FT_CHECK(nsumzero > 100);
    FT_CHECK(ndep > 1000);
    FT_CHECK(n528 > 50);
    FT_CHECK(nspecial > 100);
}
