/* Equivalence test of `Weapon_refill_normal_row_one` (MATCHING since m7-swfix20) (src/main/collide_moji_hud.c): the menu's repeat step for an actor record (its byte +0xF counts
 * frames). Title rung of `build/pc/fncov/default.json`.
 * The expectation comes from the original asm, read instruction by instruction (Weapon_refill_normal_row_one.s of the matching build's split):
 *
 *   - the first thing is a call of Weapon_get_slot_max_charge(Player_work, 1); its result (a signed halfword) is the step. That function reads the SIGNED byte at
 *     Player_work + 0x4FD (the one at +0x4F5 + (1 << 3)) as an index i and returns the signed halfword at index i * 4 + 1 of the array whose address is the
 *     word Weapon_slot_stat_tables[1] (the table's second word);
 *   - who is the SIGNED byte at Player_work + 0x171 (D_800B5321). The limit is read before the compare with 1: the signed byte at Player_work + who * 8 +
 *     0x4F5, exclusive-or 7, nonzero gives 0x11 and zero gives 0 (for who = 1 this is the same byte as the callee's index byte). Whatever who is, nothing but
 *     reads happens unless who is 1;
 *   - with who = 1: the signed halfword at Player_work + 0x502 (D_800B56B2), call it H. When H is nonzero the step must be above 0 (signed); when H is zero
 *     the step must be at least 2 (signed compare against 2): otherwise return, nothing written;
 *   - then the record's byte +0xF (unsigned) goes up by 1 and is stored back (the low 8 bits: 0xFF becomes 0); its value is compared SIGNED, as a 32-bit
 *     number 0..255, with the limit: below the limit returns with the incremented counter left in place;
 *   - otherwise (the counter is at or above the limit: always when the limit is 0) the counter is stored 0, who is read again (the same byte, still 1) and the
 *     step is stored as a halfword at Player_work + who * 8 + 0x4FA, which is Player_work + 0x502: the very halfword H that was tested.
 *
 * Two independent expectations per case: (1) by construction: "who must be 1; the step counts when it is at least 2 (H = 0) or at least 1 (H != 0); the
 * repeat interval is 17 frames, every frame when the index byte is 7; on reaching it the counter restarts and H takes the step", written without the
 * asm's register order; (2) `asm_model()`, the asm's sequence on a shadow image. Neither calls the C. Synthetic data in `ps1ram`: Player_work's window
 * (sentinel bytes, who and the index byte and H at their offsets, every byte at who * 8 + 0x4F5 distinct), the table word, the halfword array around the
 * pointed-to address (random entries at every index i * 4 + 1 and sentinels at the others, so a wrong index is seen), and the record's neighbourhood; every
 * byte outside the counter and H must be unchanged. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void Weapon_refill_normal_row_one(u8 *gauge_record);

#define PW_OFF 0x000B51B0u   /* Player_work */
#define PW_LO 0x80u          /* the window of Player_work the case may touch: +0x80 .. +0x980 */
#define PW_LEN 0x900u
#define O_WHO 0x171u
#define O_IDX 0x4FDu         /* Player_work + 0x4F5 + 8: the callee's index byte and, for who = 1, the limit byte */
#define O_H 0x502u           /* D_800B56B2, also the step's destination */
#define TAB_OFF 0x00089EACu  /* Weapon_slot_stat_tables: words */
#define ARR_OFF 0x00150000u  /* the array the table's second word names */
#define ARR_LO 0x800u        /* bytes before and after the address that are data */
#define REC_OFF 0x00123400u
#define REC_LO 0x20u
#define REC_LEN 0x80u
#define O_CNT 0xFu

static u8 pw0[PW_LEN];   /* the window before the call */
static u8 rec0[REC_LEN]; /* the record area before the call */
static u8 arr0[2 * ARR_LO];

static u32 rng_state = 0x5C8A4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void put16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}

static s16 get16(const u8 *img, u32 off) {
    s16 v;

    memcpy(&v, img + off, 2);
    return v;
}

static s16 arr_at(s32 i) { /* the array's halfword at index i (negative too) */
    return get16(arr0, ARR_LO + 2u * (u32)i);
}

typedef struct {
    s8 who;
    u8 idx;
    s16 h;
    u8 counter;
} In;

typedef struct {
    int h_written;
    s16 h;
    u8 counter;
    int counter_written;
} Res;

/* the asm's sequence */
static Res asm_model(const In *in) {
    Res r;
    s32 a1, a0, v1, v0;
    u32 lim_byte_addr;

    memset(&r, 0, sizeof(r));
    r.h = in->h;
    r.counter = in->counter;
    /* the call: index byte at +0x4FD (signed), the array's halfword at index * 4 + 1 */
    a1 = arr_at((s32)(s8)in->idx * 4 + 1);
    a0 = in->who;
    lim_byte_addr = (u32)(a0 * 8) + 0x4F5u;
    (void)lim_byte_addr;
    /* the limit byte is the window's byte at who * 8 + 0x4F5 (a distinct pattern per byte, see run_case) */
    v1 = (s8)pw0[lim_byte_addr - PW_LO];
    v1 = (v1 ^ 7) != 0 ? 0x11 : 0;
    if (a0 != 1)
        return r;
    v0 = in->h;
    if (v0 != 0) {
        if (a1 <= 0)
            return r;
    } else if (a1 < 2) {
        return r;
    }
    v0 = (s32)(u32)in->counter + 1;
    r.counter = (u8)v0;
    r.counter_written = 1;
    if ((v0 & 0xFF) < v1)
        return r;
    r.counter = 0;
    r.h = (s16)a1;
    r.h_written = 1;
    return r;
}

/* by construction */
static Res by_construction(const In *in) {
    Res r;
    s32 step = arr_at((s32)(s8)in->idx * 4 + 1);
    int interval = in->idx == 7 ? 0 : 17;
    unsigned next;

    memset(&r, 0, sizeof(r));
    r.h = in->h;
    r.counter = in->counter;
    if (in->who != 1)
        return r;
    if (!(in->h == 0 ? step >= 2 : step >= 1))
        return r;
    next = ((unsigned)in->counter + 1u) % 256u;
    r.counter = (u8)next;
    r.counter_written = 1;
    if ((int)next >= interval) {
        r.counter = 0;
        r.h = (s16)step;
        r.h_written = 1;
    }
    return r;
}

static int ncalls, nstep_ok, nwrote, nreturned_counter, nwho_other;

static void load_window(const In *in) {
    u32 i;

    for (i = 0; i < PW_LEN; i++)
        pw0[i] = (u8)(0x80 | ((i * 13 + 5) & 0x7F)); /* a distinct pattern with the sign bit set: lb-based reads of a wrong byte show */
    /* the limit byte of every who, readable by who * 8 + 0x4F5: make some of them 7 and some not */
    for (i = 0; i < PW_LEN; i++) {
        u32 off = PW_LO + i;

        if (off >= 0xF5u && off <= 0x8EDu && ((off - 0x4F5u) & 7u) == 0) {
            s32 who = ((s32)off - 0x4F5) / 8;

            pw0[i] = (u8)(((who * 5) & 3) == 0 ? 7 : 0x40 + ((who * 3) & 0x3F));
        }
    }
    pw0[O_WHO - PW_LO] = (u8)in->who;
    pw0[O_IDX - PW_LO] = in->idx;
    put16(pw0, O_H - PW_LO, (u16)in->h);
}

static void run_case(const In *in) {
    Res w, m;
    u8 want_pw[PW_LEN], want_rec[REC_LEN];
    u32 k;
    int ok;

    load_window(in);
    memset(rec0, 0, sizeof(rec0));
    for (k = 0; k < REC_LEN; k++)
        rec0[k] = (u8)(0xA0 | ((k * 3) & 0xF));
    rec0[REC_LO + O_CNT] = in->counter;
    w = by_construction(in);
    m = asm_model(in);
    FT_CHECK(w.h_written == m.h_written && w.h == m.h && w.counter == m.counter && w.counter_written == m.counter_written);
    ncalls++;
    if (m.h_written)
        nwrote++;
    else if (m.counter_written)
        nreturned_counter++;
    if (in->who != 1)
        nwho_other++;

    memcpy(ps1ram + PW_OFF + PW_LO, pw0, PW_LEN);
    memcpy(ps1ram + REC_OFF - REC_LO, rec0, REC_LEN);
    memcpy(want_pw, pw0, PW_LEN);
    memcpy(want_rec, rec0, REC_LEN);
    put16(want_pw, O_H - PW_LO, (u16)w.h);
    want_rec[REC_LO + O_CNT] = w.counter;

    Weapon_refill_normal_row_one(ps1ram + REC_OFF);

    ok = memcmp(ps1ram + PW_OFF + PW_LO, want_pw, PW_LEN) == 0 && memcmp(ps1ram + REC_OFF - REC_LO, want_rec, REC_LEN) == 0 &&
         memcmp(ps1ram + ARR_OFF - ARR_LO, arr0, sizeof(arr0)) == 0;
    if (!ok)
        fprintf(stderr, "Weapon_refill_normal_row_one: who %d idx 0x%02X H %d counter 0x%02X step %d: want counter 0x%02X H %d (%s)\n", in->who, in->idx, in->h,
                in->counter, arr_at((s32)(s8)in->idx * 4 + 1), w.counter, w.h,
                memcmp(ps1ram + PW_OFF + PW_LO, want_pw, PW_LEN) == 0 ? "window same" : "window differs");
    FT_CHECK(ok);
}

static void setup_array(u32 seed) {
    static const s16 STEPS[] = {-32768, -1, 0, 1, 2, 3, 0x7FFF, 5, 16, -2};
    u32 i;
    s32 j;

    rng_state ^= seed;
    for (i = 0; i < 2 * ARR_LO; i++)
        arr0[i] = (u8)(0xC0 | ((i * 7) & 0xF));
    for (j = -128; j < 128; j++)
        put16(arr0, ARR_LO + 2u * (u32)(j * 4 + 1), (u16)STEPS[(rng() >> 7) % 10]);
    memcpy(ps1ram + ARR_OFF - ARR_LO, arr0, sizeof(arr0));
    {
        u32 w[2] = {PS1_KSEG0_BASE + 0x00001230u, PS1_KSEG0_BASE + ARR_OFF};

        memcpy(ps1ram + TAB_OFF, w, 8);
    }
}

void functest_Weapon_refill_normal_row_one(void) {
    static const s16 HS[] = {0, 1, -1, 0x7FFF, (s16)0x8000, 0x100, 2, -2};
    static const u8 CS[] = {0, 1, 0x0F, 0x10, 0x11, 0x12, 0x7F, 0x80, 0xFE, 0xFF, 5, 0x30};
    static const u8 IDX[] = {0, 1, 7, 0x80, 0xFF, 0x7F, 8, 6};
    u32 pass, a, b, c, d, i;
    In in;

    ncalls = nwrote = nreturned_counter = nwho_other = nstep_ok = 0;

    /* hand-derived pins: who 1, the index byte 7 (limit 0), the array's entry for index 7 (position 29) set to 5, H 0: the step 5 is at least 2 and the counter
     * restarts at once: counter 0, H = 5 */
    setup_array(0);
    put16(arr0, ARR_LO + 2u * 29u, 5);
    memcpy(ps1ram + ARR_OFF - ARR_LO, arr0, sizeof(arr0));
    in.who = 1;
    in.idx = 7;
    in.h = 0;
    in.counter = 0x33;
    {
        Res w = by_construction(&in), m = asm_model(&in);

        FT_CHECK(w.h_written && w.h == 5 && w.counter == 0);
        FT_CHECK(m.h_written && m.h == 5 && m.counter == 0);
    }
    run_case(&in);
    /* index byte 8 (limit 0x11), the entry (position 33) is 1: with H zero a step of 1 is below 2: nothing; with H nonzero 1 is above 0: the counter goes 0x0F
     * -> 0x10, below 0x11: left incremented; at 0x10 -> 0x11 it restarts and H = 1 */
    put16(arr0, ARR_LO + 2u * 33u, 1);
    memcpy(ps1ram + ARR_OFF - ARR_LO, arr0, sizeof(arr0));
    in.idx = 8;
    in.counter = 0x0F;
    in.h = 0;
    {
        Res w = by_construction(&in);

        FT_CHECK(!w.h_written && !w.counter_written && w.counter == 0x0F);
    }
    run_case(&in);
    in.h = 4;
    {
        Res w = by_construction(&in), m = asm_model(&in);

        FT_CHECK(!w.h_written && w.counter_written && w.counter == 0x10);
        FT_CHECK(!m.h_written && m.counter_written && m.counter == 0x10);
    }
    run_case(&in);
    in.counter = 0x10;
    {
        Res w = by_construction(&in), m = asm_model(&in);

        FT_CHECK(w.h_written && w.h == 1 && w.counter == 0);
        FT_CHECK(m.h_written && m.h == 1 && m.counter == 0);
    }
    run_case(&in);
    in.counter = 0xFF; /* 0xFF + 1 wraps to 0 in the byte: below 0x11, left as 0 */
    {
        Res w = by_construction(&in);

        FT_CHECK(!w.h_written && w.counter_written && w.counter == 0);
    }
    run_case(&in);
    in.who = 2;
    in.counter = 0x20; /* who 2: nothing at all */
    {
        Res w = by_construction(&in);

        FT_CHECK(!w.h_written && !w.counter_written && w.counter == 0x20);
    }
    run_case(&in);

    /* every index byte with every sign of H and the counter's edges, who 1, over three step arrays */
    for (pass = 0; pass < 3; pass++) {
        setup_array(pass * 0x1234567u);
        for (a = 0; a < 256; a++)
            for (b = 0; b < sizeof(HS) / sizeof(HS[0]); b++)
                for (c = 0; c < sizeof(CS) / sizeof(CS[0]); c++) {
                    in.who = 1;
                    in.idx = (u8)a;
                    in.h = HS[b];
                    in.counter = CS[c];
                    run_case(&in);
                }
    }
    /* every who (all 256 signed bytes) with the index bytes that matter, a step that would pass, both H cases */
    setup_array(77);
    for (a = 0; a < 256; a++)
        for (b = 0; b < sizeof(IDX); b++)
            for (c = 0; c < 2; c++)
                for (d = 0; d < 3; d++) {
                    in.who = (s8)a;
                    in.idx = IDX[b];
                    in.h = c ? 1 : 0;
                    in.counter = d == 0 ? 0x10 : d == 1 ? 0x00 : 0xFF;
                    run_case(&in);
                }
    /* seeded random cases */
    for (pass = 0; pass < 4; pass++) {
        setup_array(1000 + pass);
        for (i = 0; i < 6000; i++) {
            u32 r = rng();

            in.who = (r & 3) ? 1 : (s8)(rng() & 0xFF);
            in.idx = (u8)rng();
            in.h = HS[rng() % 8];
            in.counter = (rng() & 1) ? (u8)rng() : CS[rng() % 12];
            run_case(&in);
        }
    }
    FT_CHECK(ncalls > 10000);
    FT_CHECK(nwrote > 1000);
    FT_CHECK(nreturned_counter > 1000);
    FT_CHECK(nwho_other > 1000);
    (void)nstep_ok;
}
