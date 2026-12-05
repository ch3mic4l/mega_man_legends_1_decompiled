/* Equivalence test of `Sce_flag_clear` (MATCHING since m7-swfix21; src/main/game_80017618.c): clears scenario flag `arg0` in the bit area Sce_flag and, for
 * the flags 0x500..0x51F, removes its entry (arg0 - 0x4FF) from the two lists Moji_scenario_list (32 bytes) and Moji_scenario_short_list (3 bytes).
 * The expectation comes from the original asm, read instruction by instruction (Sce_flag_clear.s of the matching build's split):
 *
 *   - the flag byte is Sce_flag + (arg0 >> 3) (logical shift of the whole 32-bit argument); the bit is 0x80 shifted right by arg0 & 7
 *     (arithmetic variable shift of the positive 0x80: bit 7 - (arg0 & 7), the flag 8k is the byte's top bit); the byte is loaded, and'ed with
 *     the complement of the bit and stored back as a byte; no other byte is written by this step;
 *   - the range test is an unsigned compare of arg0 - 0x500 against 0x20: exactly 0x500..0x51F (0x4FF and below wrap to huge values, 0x520 is
 *     equal to the limit and fails); outside it the function returns after the flag store, the lists untouched;
 *   - inside it, e = arg0 - 0x4FF (1..0x20): the 32-byte list is scanned from its first byte with the byte compared to e as an unsigned value;
 *     the first equal byte is cleared and the scan ends (the second equal one stays); the loop covers 32 bytes, not the byte after them;
 *   - the scan of the 3-byte list at Moji_scenario_short_list runs next in every in-range case, also after a hit in the first list: the first equal byte of the
 *     three is cleared and the scan ends; the loop covers 3 bytes (the byte after them, +3, is not part of the list and is left alone);
 *   - no value is returned.
 *
 * Two independent expectations per call: (1) by construction: the flag byte is the snapshot's with the bit cleared by arithmetic on the bit number,
 * and for 0x500 <= arg0 <= 0x51F the first byte equal to arg0 - 0x4FF of each list (searched in the snapshot) is zeroed, nothing else changes;
 * (2) `asm_model()`, the asm's steps (shift, nor, sltiu, the two scans with their end pointers) on shadow images. Neither calls the C. Synthetic
 * data in `ps1ram` at the symbols' offsets: the flag bytes are filled with ones (a clear shows) or a pattern, the lists with bytes above 0x40
 * (never an entry), then the value that must be found is planted at positions that depend on the argument and a case number: in the first and the
 * last place of each list, twice in a list (the first only goes), in one list only, in both, in neither, and just outside each list's ends. The
 * full images of both areas are compared, so a stray store shows. Arguments: every value 0..0xFFF (the game's flag area Sce_flag is 0x100
 * bytes: the flags are 0..0x7FF; 0x800..0xFFF are tested as the plain arithmetic on the next bytes) and random ones. Not called: arguments
 * whose byte address (arg0 >> 3) leaves the 2 MiB of RAM (arg0 >= 0xA0E440): the function indexes Sce_flag directly (syms.ld binds it to
 * ps1ram + 0xBE378), no translation or bound check runs there, so such an argument is an unchecked (undefined) access in C, not a controlled stop.
 * Reachability, from the callers' asm: every immediate argument is <= 0x7E0; the register callers (Sce_flag_select_in_group loop 0x2E0..0x2EB, Scene_update_paired_slot_flags
 * from an unsigned byte + 0x7C0/0x7E0, Stage_apply_record_level flag constants 0x23E..0x240, byte + 0x500/0x243/0x54B/0x318 in the others, loops 0x621..0x63A)
 * stay below 0x900, so they cannot leave RAM; Moji_cmd_9B_sce_flag_clear (script word, masked to 16 bits) and Start_choice_list_step (an unsigned halfword of a record)
 * are not bounded to 0..0x7FF, but a 16-bit argument is still < 0xA0E440 (an in-RAM store past the flag area, not covered by the test above 0xFFF). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Sce_flag_clear(u32 arg0);

#define FLAG_OFF 0x000BE378u   /* Sce_flag: the flag bits */
#define LIST3_OFF 0x000B5600u  /* Moji_scenario_short_list: 3 bytes */
#define LIST32_OFF 0x000B5604u /* Moji_scenario_list: 32 bytes (the short list's bytes are +0..+2, +3 is not part of it) */
#define AREA_F 0x000BE300u     /* the flag area with margins; covers the byte of every argument up to 0xFFF */
#define AREA_F_LEN 0x400u
#define AREA_L 0x000B5580u     /* the two lists with margins */
#define AREA_L_LEN 0x100u

static u8 shadow_f[AREA_F_LEN], shadow_l[AREA_L_LEN];
static u8 want_f[AREA_F_LEN], want_l[AREA_L_LEN];

static u32 rng_state = 0x1DCD0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* the asm on shadow images */
static void asm_model(u32 a1, u8 *f, u8 *l) {
    u32 a0 = FLAG_OFF - AREA_F + (a1 >> 3); /* the flag byte */
    u32 v1 = 0x80;
    s32 bit = (s32)v1 >> (a1 & 7); /* srav of a positive value */
    u32 e;
    u32 p;

    f[a0] = (u8)(f[a0] & ~bit);
    if (!((a1 - 0x500u) < 0x20u))
        return;
    e = a1 - 0x4FFu;
    for (p = LIST32_OFF - AREA_L; p < LIST32_OFF - AREA_L + 0x20; p++) { /* the end pointer is the base + 0x20 */
        if (l[p] == e) {
            l[p] = 0;
            break;
        }
    }
    for (p = LIST3_OFF - AREA_L; p < LIST3_OFF - AREA_L + 3; p++) { /* the end pointer is the base + 3 */
        if (l[p] == e) {
            l[p] = 0;
            break;
        }
    }
}

static void fill(u32 tag) {
    u32 i;
    for (i = 0; i < AREA_F_LEN; i++)
        ps1ram[AREA_F + i] = (tag & 1) ? 0xFF : (u8)(((i * 0x35 + tag * 0x11) & 0xFF) | 0x81);
    /* bytes above 0x40: never an entry (entries are 1..0x20) and never 0 */
    for (i = 0; i < AREA_L_LEN; i++)
        ps1ram[AREA_L + i] = (u8)(0x41 + ((i * 7 + tag * 3) & 0x3F));
}

static void run_case(u32 arg0, u32 sc, u32 tag) {
    u32 v = (arg0 - 0x4FFu) & 0xFFu; /* the value the function looks for when arg0 is in range; planted anyway outside it */
    u32 p1 = (arg0 * 5u + sc * 7u) % 32u, p2 = (p1 + 1u + (arg0 + sc) % 31u) % 32u;
    u32 q1 = (arg0 + sc) % 3u, q2 = (q1 + 1u + sc % 2u) % 3u;
    u32 i;
    int ok;

    fill(tag);
    if (v == 0)
        v = 1; /* nothing could show for a zero value: plant 1 (still a wrong value outside the list's entries: no effect either way) */
    switch (sc) {
    case 0: /* in neither list */
        break;
    case 1: /* first place of the long list only */
        ps1ram[LIST32_OFF] = (u8)v;
        break;
    case 2: /* last place of the long list only */
        ps1ram[LIST32_OFF + 31] = (u8)v;
        break;
    case 3: /* first place of the short list only */
        ps1ram[LIST3_OFF] = (u8)v;
        break;
    case 4: /* last place of the short list only */
        ps1ram[LIST3_OFF + 2] = (u8)v;
        break;
    case 5: /* both lists, positions from the argument */
        ps1ram[LIST32_OFF + p1] = (u8)v;
        ps1ram[LIST3_OFF + q1] = (u8)v;
        break;
    case 6: /* twice in each list: only the first goes */
        ps1ram[LIST32_OFF + p1] = (u8)v;
        ps1ram[LIST32_OFF + p2] = (u8)v;
        ps1ram[LIST3_OFF + q1] = (u8)v;
        ps1ram[LIST3_OFF + q2] = (u8)v;
        break;
    case 7: /* just outside the lists: the byte before the short one, the byte after it, the byte after the long one */
        ps1ram[LIST3_OFF - 1] = (u8)v;
        ps1ram[LIST3_OFF + 3] = (u8)v;
        ps1ram[LIST32_OFF + 32] = (u8)v;
        break;
    case 8: /* the short list full of it, none in the long one: only the first of the three goes */
        ps1ram[LIST3_OFF] = (u8)v;
        ps1ram[LIST3_OFF + 1] = (u8)v;
        ps1ram[LIST3_OFF + 2] = (u8)v;
        break;
    default:
        break;
    }
    memcpy(shadow_f, ps1ram + AREA_F, sizeof(shadow_f));
    memcpy(shadow_l, ps1ram + AREA_L, sizeof(shadow_l));
    memcpy(want_f, shadow_f, sizeof(want_f));
    memcpy(want_l, shadow_l, sizeof(want_l));

    /* by construction */
    want_f[FLAG_OFF - AREA_F + (arg0 >> 3)] &= (u8)~(1u << (7 - (arg0 & 7)));
    if (arg0 >= 0x500u && arg0 <= 0x51Fu) {
        u32 e = arg0 - 0x4FFu;
        for (i = 0; i < 32; i++)
            if (want_l[LIST32_OFF - AREA_L + i] == e) {
                want_l[LIST32_OFF - AREA_L + i] = 0;
                break;
            }
        for (i = 0; i < 3; i++)
            if (want_l[LIST3_OFF - AREA_L + i] == e) {
                want_l[LIST3_OFF - AREA_L + i] = 0;
                break;
            }
    }

    asm_model(arg0, shadow_f, shadow_l);
    FT_CHECK(memcmp(shadow_f, want_f, sizeof(want_f)) == 0 && memcmp(shadow_l, want_l, sizeof(want_l)) == 0);

    Sce_flag_clear(arg0);

    ok = memcmp(ps1ram + AREA_F, want_f, sizeof(want_f)) == 0 && memcmp(ps1ram + AREA_L, want_l, sizeof(want_l)) == 0;
    if (!ok) {
        u32 j;
        fprintf(stderr, "Sce_flag_clear(0x%X, case %u): memory differs from the expected image\n", arg0, sc);
        for (j = 0; j < AREA_F_LEN; j++)
            if (ps1ram[AREA_F + j] != want_f[j]) {
                fprintf(stderr, "  flag area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_F + j], want_f[j]);
                break;
            }
        for (j = 0; j < AREA_L_LEN; j++)
            if (ps1ram[AREA_L + j] != want_l[j]) {
                fprintf(stderr, "  list area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_L + j], want_l[j]);
                break;
            }
    }
    FT_CHECK(ok);
}

/* random lists of small values (1..0x22) around the range: frequent hits, duplicates and the neighbours */
static void run_random(u32 arg0, u32 tag) {
    u32 i;
    int ok;

    fill(tag);
    for (i = 0; i < 0x28; i++)
        ps1ram[LIST3_OFF - 4 + i] = (u8)(rng() % 0x23u);
    memcpy(shadow_f, ps1ram + AREA_F, sizeof(shadow_f));
    memcpy(shadow_l, ps1ram + AREA_L, sizeof(shadow_l));
    memcpy(want_f, shadow_f, sizeof(want_f));
    memcpy(want_l, shadow_l, sizeof(want_l));

    want_f[FLAG_OFF - AREA_F + (arg0 >> 3)] &= (u8)~(1u << (7 - (arg0 & 7)));
    if (arg0 >= 0x500u && arg0 <= 0x51Fu) {
        u32 e = arg0 - 0x4FFu;
        for (i = 0; i < 32; i++)
            if (want_l[LIST32_OFF - AREA_L + i] == e) {
                want_l[LIST32_OFF - AREA_L + i] = 0;
                break;
            }
        for (i = 0; i < 3; i++)
            if (want_l[LIST3_OFF - AREA_L + i] == e) {
                want_l[LIST3_OFF - AREA_L + i] = 0;
                break;
            }
    }
    asm_model(arg0, shadow_f, shadow_l);
    FT_CHECK(memcmp(shadow_f, want_f, sizeof(want_f)) == 0 && memcmp(shadow_l, want_l, sizeof(want_l)) == 0);

    Sce_flag_clear(arg0);
    ok = memcmp(ps1ram + AREA_F, want_f, sizeof(want_f)) == 0 && memcmp(ps1ram + AREA_L, want_l, sizeof(want_l)) == 0;
    if (!ok)
        fprintf(stderr, "Sce_flag_clear(0x%X, random lists): memory differs from the expected image\n", arg0);
    FT_CHECK(ok);
}

void functest_Sce_flag_clear(void) {
    u32 a, sc, k, tag = 1;

    memset(ps1ram + AREA_F, 0, AREA_F_LEN);
    memset(ps1ram + AREA_L, 0, AREA_L_LEN);

    /* the flag arithmetic and every list scenario around the range */
    for (a = 0x4F0; a <= 0x530; a++)
        for (sc = 0; sc <= 8; sc++)
            run_case(a, sc, tag++);

    /* every argument 0..0xFFF: the flag byte and bit; two scenarios each (the lists must stay untouched outside the range) */
    for (a = 0; a < 0x1000; a++) {
        run_case(a, 5, tag++);
        run_case(a, 6, tag++);
    }
    /* the range's own values against every scenario at many tags */
    for (a = 0x500; a <= 0x51F; a++)
        for (sc = 0; sc <= 8; sc++)
            for (k = 0; k < 8; k++)
                run_case(a, sc, tag++ + k);

    /* random lists and arguments */
    for (k = 0; k < 2000; k++)
        run_random(0x4F0u + rng() % 0x50u, tag++);
    for (k = 0; k < 2000; k++)
        run_random(rng() % 0x1000u, tag++);
}
