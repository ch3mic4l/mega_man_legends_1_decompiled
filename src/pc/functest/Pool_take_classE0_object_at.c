/* Equivalence test of the FUNCTIONAL `Pool_take_classE0_object_at` (src/main/game_80031618.c): the slot `arg0` of the 32-record pool Pool_classE0_records (records of 0x50 bytes),
 * in-use word Pool_classE0_in_use: when arg0 < 0x20 and bit 31 - arg0 of the word is clear, the bit is set, the record's header fields are cleared and its address is
 * returned; otherwise 0 and nothing is written (arg0 >= 0x20, or the record is in use).
 * The expectation comes from the original asm, read instruction by instruction (Pool_take_classE0_object_at.s of the matching build's split):
 *
 *   - `slti arg0, 0x20` (signed) fails: return 0 with no access; else the in-use word is loaded, shifted left by arg0 (variable shift, the low 5 bits): negative
 *     (bit 31 - arg0 set): return 0;
 *   - else the record is Pool_classE0_records + arg0 * 0x50, the in-use word gets 0x80000000 >> arg0 or'ed in (a second load) and is stored, then the halfword at +2, the
 *     words at +4, +0xC, +8 are zeroed, the byte at +6 gets 3 and the word at +0x10 is zeroed (in the delay slot of the jump); nothing else of the record is
 *     written; the record's address is returned.
 *
 * Two independent expectations per call: (1) by construction: the in-use bit is tested with a mask (no shifted-sign trick), the expected image is the
 * snapshot with the fields of the slot written and the bit set; (2) `asm_model()` runs the asm's steps on shadow copies. Neither calls the C. The return is a
 * native pointer into `ps1ram`. Every byte of the two areas is a sentinel that is neither 0 nor 3, so a stray, missing or misplaced store shows in the full-image
 * compare. Not covered: a negative arg0 (the asm would address the memory before the pool; no caller passes one). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

u8 *Pool_take_classE0_object_at(s32 slot_index);

#define NSLOT 32
#define STRIDE 0x50u
#define POOL_OFF 0x000BF118u       /* Pool_classE0_records: 32 records of 0x50 bytes */
#define POOL_LEN (NSLOT * STRIDE)
#define INUSE_OFF 0x000989CCu     /* Pool_classE0_in_use */
#define AREA_LO (INUSE_OFF & ~0xFFu) /* the words around the in-use word */
#define AREA_LO_LEN 0x200u
#define AREA_HI ((POOL_OFF - 0x100u) & ~0xFu) /* the pool with margins on both sides */
#define AREA_HI_LEN (POOL_LEN + 0x220u)

static u8 shadow_lo[AREA_LO_LEN];
static u8 shadow_hi[AREA_HI_LEN];
static u8 want_lo[AREA_LO_LEN];
static u8 want_hi[AREA_HI_LEN];

static u32 rng_state = 0x317ACu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

static u32 get32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}

/* the model-only controls: 1 the +0x10 word is not cleared, 2 the range test is `<= 0x20`, 3 the stride is 0x48, 4 a stray byte store in the in-use window, 5 one in the
 * pool window's margin (each on every path, the refusals too) */
static int flaw;
static unsigned flaw_hits;

/* the asm on shadow images; returns the slot's RAM offset or 0 */
static u32 asm_model(u8 *lo, u8 *hi, s32 arg0) {
    u32 a1, slot;

    if (flaw == 4)
        lo[0x20] ^= 1; /* PS1-layout: a byte of the shadow image (mutant) */
    if (flaw == 5)
        hi[0x10] ^= 1; /* PS1-layout: a byte of the shadow image (mutant) */
    if (!(flaw == 2 ? arg0 <= 0x20 : arg0 < 0x20))
        return 0;
    a1 = get32(lo, INUSE_OFF - AREA_LO);
    if ((s32)(a1 << ((u32)arg0 & 31)) < 0)
        return 0;
    slot = POOL_OFF + (u32)arg0 * (flaw == 3 ? 0x48u : STRIDE);
    {
        u8 *s = hi + (slot - AREA_HI);
        u32 v = a1 | ((1u << 31) >> ((u32)arg0 & 31)); /* srlv takes the amount mod 32 (flawed model 2 reaches 0x20) */

        put32(lo, INUSE_OFF - AREA_LO, v);
        memset(s + 2, 0, 2); /* PS1-layout */
        put32(s, 4, 0);
        put32(s, 0xC, 0);
        put32(s, 8, 0);
        s[6] = 3; /* PS1-layout */
        if (flaw != 1)
            put32(s, 0x10, 0);
    }
    return slot;
}

/* every byte of the area nonzero and not 3, distinct per case */
static void fill(u32 tag) {
    u32 i;
    for (i = 0; i < AREA_LO_LEN; i++)
        ps1ram[AREA_LO + i] = (u8)(((i * 0x2F + tag * 0x51) & 0x3F) | 0x40);
    for (i = 0; i < AREA_HI_LEN; i++)
        ps1ram[AREA_HI + i] = (u8)(((i * 0x2B + tag * 0x35) & 0x3F) | 0x40);
}

static unsigned c_free, c_used, c_out;
static void run_case(u32 in_use, s32 arg, u32 tag) {
    int ok;
    int want_slot = -1;
    u8 *ret;

    fill(tag);
    put32(ps1ram, INUSE_OFF, in_use);
    memcpy(shadow_lo, ps1ram + AREA_LO, sizeof(shadow_lo));
    memcpy(shadow_hi, ps1ram + AREA_HI, sizeof(shadow_hi));
    memcpy(want_lo, shadow_lo, sizeof(want_lo));
    memcpy(want_hi, shadow_hi, sizeof(want_hi));

    /* by construction: the slot is used when arg is in range and its bit is clear */
    if (arg >= 0 && arg < NSLOT && !(in_use & ((1u << 31) >> arg)))
        want_slot = arg;
    if (arg >= 0 && arg < NSLOT)
        *(want_slot >= 0 ? &c_free : &c_used) += 1;
    else
        c_out++;
    if (want_slot >= 0) {
        u8 *s = want_hi + (POOL_OFF + STRIDE * (u32)want_slot - AREA_HI);

        put32(want_lo, INUSE_OFF - AREA_LO, in_use | ((1u << 31) >> want_slot));
        /* PS1-layout: the slot header the function clears and sets (+0x10, +2, +4, +0xC, +8, +6) */
        memset(s + 0x10, 0, 4);
        memset(s + 2, 0, 2);
        memset(s + 4, 0, 4);
        memset(s + 0xC, 0, 4);
        memset(s + 8, 0, 4);
        s[6] = 3;
    }

    /* the asm model on its own copy gives the same image and slot */
    {
        u32 slot = asm_model(shadow_lo, shadow_hi, arg);
        int agree = ((want_slot < 0 && slot == 0) || (want_slot >= 0 && slot == POOL_OFF + STRIDE * (u32)want_slot)) &&
                    memcmp(shadow_lo, want_lo, sizeof(want_lo)) == 0 && memcmp(shadow_hi, want_hi, sizeof(want_hi)) == 0;

        if (flaw != 0) {
            flaw_hits += !agree;
            return;
        }
        FT_CHECK(agree);
    }

    ret = Pool_take_classE0_object_at(arg);

    if (want_slot < 0)
        FT_CHECK(ret == NULL);
    else
        FT_CHECK(ret == ps1ram + POOL_OFF + STRIDE * (u32)want_slot);

    ok = memcmp(ps1ram + AREA_LO, want_lo, sizeof(want_lo)) == 0 && memcmp(ps1ram + AREA_HI, want_hi, sizeof(want_hi)) == 0;
    if (!ok) {
        u32 j;
        fprintf(stderr, "Pool_take_classE0_object_at(arg %d, in use 0x%08X): memory differs from the expected image (slot %d)\n", arg, in_use, want_slot);
        for (j = 0; j < AREA_LO_LEN; j++)
            if (ps1ram[AREA_LO + j] != want_lo[j]) {
                fprintf(stderr, "  in-use area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_LO + j], want_lo[j]);
                break;
            }
        for (j = 0; j < AREA_HI_LEN; j++)
            if (ps1ram[AREA_HI + j] != want_hi[j]) {
                fprintf(stderr, "  pool area +0x%X: got 0x%02X want 0x%02X\n", j, ps1ram[AREA_HI + j], want_hi[j]);
                break;
            }
    }
    FT_CHECK(ok);

    /* the collateral-store control: copies of both results (the model's shadow images, the C's windows of ps1ram) with one byte flipped that this function never writes,
     * in the in-use window (+0x20, below the word) and in the pool window (+0x10, before the first record; and +AREA_HI_LEN - 8, after the last): the two copies still
     * agree with each other and each differs from the independent expected image, so a stray store of the C or the model could not pass the full-image compares above */
    {
        static u8 cm_lo[AREA_LO_LEN], cm_hi[AREA_HI_LEN], cc_lo[AREA_LO_LEN], cc_hi[AREA_HI_LEN];
        static const u32 lo_at = 0x20u, hi_at[2] = {0x10u, AREA_HI_LEN - 8u};
        unsigned w;

        for (w = 0; w < 3; w++) {
            memcpy(cm_lo, shadow_lo, sizeof(cm_lo));
            memcpy(cm_hi, shadow_hi, sizeof(cm_hi));
            memcpy(cc_lo, ps1ram + AREA_LO, sizeof(cc_lo));
            memcpy(cc_hi, ps1ram + AREA_HI, sizeof(cc_hi));
            if (w == 0) {
                cm_lo[lo_at] ^= 0x5A;
                cc_lo[lo_at] ^= 0x5A;
            } else {
                cm_hi[hi_at[w - 1]] ^= 0x5A;
                cc_hi[hi_at[w - 1]] ^= 0x5A;
            }
            FT_CHECK(memcmp(cm_lo, cc_lo, sizeof(cm_lo)) == 0 && memcmp(cm_hi, cc_hi, sizeof(cm_hi)) == 0);
            FT_CHECK(memcmp(cm_lo, want_lo, sizeof(cm_lo)) != 0 || memcmp(cm_hi, want_hi, sizeof(cm_hi)) != 0);
            FT_CHECK(memcmp(cc_lo, want_lo, sizeof(cc_lo)) != 0 || memcmp(cc_hi, want_hi, sizeof(cc_hi)) != 0);
            FT_CHECK(w == 0 ? memcmp(cc_lo, want_lo, sizeof(cc_lo)) != 0 : memcmp(cc_hi, want_hi, sizeof(cc_hi)) != 0);
            FT_CHECK(w == 0 ? memcmp(cm_lo, want_lo, sizeof(cm_lo)) != 0 : memcmp(cm_hi, want_hi, sizeof(cm_hi)) != 0);
        }
    }
}


void functest_Pool_take_classE0_object_at(void) {
    static const u32 EDGE[] = {0u, (1u << 31), 0xC0000000u, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x00000001u, 0x0000FFFFu, 0xFFFF0000u, 0xFFFFFFFEu,
                               0xAAAAAAAAu, 0x55555555u, 0xFFFE0000u, ((1u << 31) | 1u), 0xF0000000u, 0xFFFFFFF0u};
    static const s32 OUT[] = {0x20, 0x21, 0x3F, 0x40, 0x7FFFFFFF, 0x100};
    unsigned i, k;
    s32 arg;
    u32 tag = 1;

    memset(ps1ram + AREA_LO, 0, AREA_LO_LEN);
    memset(ps1ram + AREA_HI, 0, AREA_HI_LEN);

    /* every slot against every edge word */
    for (arg = 0; arg < NSLOT; arg++)
        for (i = 0; i < sizeof(EDGE) / sizeof(EDGE[0]); i++)
            run_case(EDGE[i], arg, tag++);
    /* only slot arg free, and only slot arg used, for every arg; and the neighbours of the bit */
    for (arg = 0; arg < NSLOT; arg++) {
        u32 own = (1u << 31) >> arg;
        s32 other;

        run_case(0xFFFFFFFFu & ~own, arg, tag++);
        run_case(own, arg, tag++);
        run_case(0xFFFFFFFFu, arg, tag++);
        run_case(0u, arg, tag++);
        for (other = 0; other < NSLOT; other++)
            if (other != arg)
                run_case(0xFFFFFFFFu & ~own, other, tag++); /* only slot arg free: asking for another is refused */
    }
    /* arg out of range: nothing at all happens, whatever the word */
    for (i = 0; i < sizeof(OUT) / sizeof(OUT[0]); i++)
        for (k = 0; k < sizeof(EDGE) / sizeof(EDGE[0]); k++)
            run_case(EDGE[k], OUT[i], tag++);
    /* random */
    for (k = 0; k < 2000; k++) {
        u32 w = rng();

        run_case(k % 3 == 0 ? w | rng() : w, (s32)(rng() % 40), tag++);
    }
    FT_CHECK(c_free > 400 && c_used > 400 && c_out >= 60);
    /* the flawed models must disagree with the construction */
    for (flaw = 1; flaw <= 5; flaw++) {
        flaw_hits = 0;
        for (arg = 0; arg < 0x24; arg++)
            for (i = 0; i < sizeof(EDGE) / sizeof(EDGE[0]); i++)
                run_case(EDGE[i], arg, tag++);
        FT_CHECK(flaw_hits > 0);
    }
    flaw = 0;
}
