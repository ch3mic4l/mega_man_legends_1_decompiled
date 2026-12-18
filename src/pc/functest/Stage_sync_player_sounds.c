/* Equivalence test of `Stage_sync_player_sounds` (src/main/game_8001F23C.c, MATCHING since m7-swfix18): keeps three sound ids in step with three Player_work settings. Title rung of
 * `build/pc/fncov/default.json`. Its callee Cd_enqueue_6 is C and runs for real; it is MATCHING, so its object code is its C (checked with objdump of the
 * built ELF: it writes 6 to the queue record at the tail word D_800989A4, the argument to the record's second word, and moves the tail on by 0x10).
 * The expectation comes from the original asm, read instruction by instruction (Stage_sync_player_sounds.s of the matching build's split):
 *
 *   - first id: the SIGNED byte Player_headgear_setting (lb) times two is the byte offset into the halfword table Stage_player_headwear_sound_ids, the halfword is loaded signed (lh); the last
 *     id Game_sound_last_headwear is loaded signed (lh) and compared with it for equality; unequal: the halfword is stored (it is the delay slot of the call) and
 *     Cd_enqueue_6 is called with the sign-extended id; equal: no store and no call;
 *   - second id: the UNSIGNED byte Player_start_setting_flags (lbu) is shifted left 24 and arithmetically right 25 (the signed byte halved, rounding down: -1 gives -1,
 *     -128 gives -64), times two is the byte offset into Stage_player_mode_sound_ids; compared with Game_sound_last_mode the same way (store first, then the call);
 *   - third id: the SIGNED byte D_800B5322 (lb) is compared with 2 as a signed value (slti, so negative bytes skip everything); at 2 or more, v * 2 is the offset
 *     into Stage_player_slot_sound_ids and the id is compared with Game_sound_last_slot, store then call as before;
 *   - the order of the three is fixed, so the queue gets the records in that order; nothing is returned.
 *
 * Two independent expectations per case: (1) by construction: "three (selector, table) pairs; an id that differs from the one remembered is remembered and
 * queued as a kind-6 record whose file field is the sign-extended id"; (2) `asm_model()`, the asm's branches and address arithmetic in order. Neither calls
 * the C. Synthetic data in `ps1ram`: the three tables are halfwords in one window (Stage_player_headwear_sound_ids, Stage_player_mode_sound_ids and Stage_player_slot_sound_ids lie inside each other's reach, since
 * the signed selectors run -128..127 and -64..63: a window of 0x220 bytes around them, random 16-bit values, so every selector value reads its own cell), the
 * three setting bytes with random neighbours, the three remembered ids (equal to the id the selector reads, or one bit different, or random), and the queue
 * record area with a tail that varies per case. Every byte of the four windows and the tail word is compared with the expectation. The cases: every value of
 * each of the three selector bytes (all 256) against the eight equal/different states of the three remembered ids and random values of the other
 * selectors, plus random cases. Not covered: a queue tail outside the test's queue window (an untested input; whether any caller or writer can put the tail there was not audited).
 * Reachability, from the callers' asm: not audited (see the report). */
#include "functest.h"

#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

_Static_assert(FT_SAME_TYPE(Stage_sync_player_sounds, void(void)), "Stage_sync_player_sounds vs its declaration");

#define T_OFF 0x00089100u /* the table window: Stage_player_headwear_sound_ids - 0x100 .. */
#define T_LEN 0x220u
#define T0 0x00089200u /* Stage_player_headwear_sound_ids */
#define T1 0x00089204u /* Stage_player_mode_sound_ids */
#define T2 0x00089208u /* Stage_player_slot_sound_ids */
#define P_OFF 0x000B5300u /* the Player_work window */
#define P_LEN 0x40u
#define P1A 0x000B531Au /* Player_headgear_setting, signed */
#define P1B 0x000B531Bu /* Player_start_setting_flags, unsigned */
#define P22 0x000B5322u /* D_800B5322, signed */
#define L_OFF 0x000C1B70u /* the remembered ids */
#define L_LEN 0x20u
#define L0 0x000C1B80u /* Game_sound_last_headwear */
#define L1 0x000C1B82u /* Game_sound_last_mode */
#define L2 0x000C1B84u /* Game_sound_last_slot */
#define Q_OFF 0x000A3A40u /* Cd_request_queue */
#define Q_LEN 0x100u
#define TAIL_OFF 0x00098990u /* the window of Cd_request_tail (D_800989A4) */
#define TAIL_LEN 0x20u
#define TAIL_W 0x000989A4u

typedef struct {
    u8 t[T_LEN];
    u8 p[P_LEN];
    u8 l[L_LEN];
    u8 q[Q_LEN];
    u8 tail[TAIL_LEN];
} Img;

static Img before, want_c, want_m;

static u32 rng_state = 0x1F5E4u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static s16 get16(const u8 *b) {
    s16 v;
    memcpy(&v, b, 2);
    return v;
}
static void put16(u8 *b, s16 v) {
    memcpy(b, &v, 2);
}
static u32 get32(const u8 *b) {
    u32 v;
    memcpy(&v, b, 4);
    return v;
}
static void put32(u8 *b, u32 v) {
    memcpy(b, &v, 4);
}

#define TBL(img, a) ((img)->t + ((a) - T_OFF))
#define PB(img, a) ((img)->p[(a) - P_OFF])
#define LST(img, a) ((img)->l + ((a) - L_OFF))
#define TAILP(img) ((img)->tail + (TAIL_W - TAIL_OFF))

/* the tail word holds a KSEG0 address in the queue window; the record number i of the window */
static void push6(Img *m, s32 id) {
    u32 t = get32(TAILP(m));
    u32 o = (t - PS1_KSEG0_BASE) - Q_OFF;

    put32(m->q + o, 6u);
    put32(m->q + o + 4, (u32)id);
    put32(TAILP(m), t + 0x10u);
}

/* ---- the asm's steps in order ---- */
static void asm_model(Img *m) {
    s32 v0, a0;
    s32 v1;

    v0 = (s8)PB(m, P1A); /* lb */
    v0 = (s32)((u32)v0 << 1); /* sll: double the signed halfword table offset */
    a0 = get16(TBL(m, T0 + (u32)v0));
    v0 = get16(LST(m, L0));
    if (v0 != a0) {
        put16(LST(m, L0), (s16)a0); /* sh, in the delay slot of the call */
        push6(m, a0);
    }
    v0 = PB(m, P1B);                 /* lbu */
    v0 = (s32)((u32)v0 << 24) >> 25; /* the byte as a signed value, halved (rounding down) */
    v0 = (s32)((u32)v0 << 1);
    a0 = get16(TBL(m, T1 + (u32)v0));
    v0 = get16(LST(m, L1));
    if (v0 != a0) {
        put16(LST(m, L1), (s16)a0);
        push6(m, a0);
    }
    v1 = (s8)PB(m, P22); /* lb */
    if (v1 < 2)
        return;
    v0 = (s32)((u32)v1 << 1);
    a0 = get16(TBL(m, T2 + (u32)v0));
    v0 = get16(LST(m, L2));
    if (v0 == a0)
        return;
    put16(LST(m, L2), (s16)a0);
    push6(m, a0);
}

/* ---- by construction ---- */
/* the signed byte halved, rounding toward minus infinity */
static s32 floor_half(s32 b) {
    return b >= 0 ? b / 2 : -((1 - b) / 2);
}

static void by_construction(Img *m) {
    s32 sel[3], i;
    u32 base[3] = {T0, T1, T2};
    u32 last[3] = {L0, L1, L2};
    int active[3];

    sel[0] = (s8)PB(m, P1A);                 /* halfword index from the signed byte */
    sel[1] = floor_half((s8)PB(m, P1B));
    sel[2] = (s8)PB(m, P22);                 /* signed; only 2 and above is used */
    active[0] = active[1] = 1;
    active[2] = sel[2] >= 2;
    for (i = 0; i < 3; i++) {
        s16 id;

        if (!active[i])
            continue;
        id = get16(TBL(m, base[i] + 2u * (u32)sel[i]));
        if (get16(LST(m, last[i])) != id) {
            put16(LST(m, last[i]), id);
            push6(m, (s32)id);
        }
    }
}

static int nenq[4], nneg1a, nneg1b, nneg22;

static void run_case(u8 b1a, u8 b1b, u8 b22, u32 eqmask, u32 tailk) {
    u32 i;
    Img *m = &before;
    int ok;
    int n;

    for (i = 0; i < T_LEN; i++)
        m->t[i] = (u8)rng();
    for (i = 0; i < P_LEN; i++)
        m->p[i] = (u8)rng();
    for (i = 0; i < L_LEN; i++)
        m->l[i] = (u8)rng();
    for (i = 0; i < Q_LEN; i++)
        m->q[i] = (u8)rng();
    for (i = 0; i < TAIL_LEN; i++)
        m->tail[i] = (u8)rng();
    PB(m, P1A) = b1a;
    PB(m, P1B) = b1b;
    PB(m, P22) = b22;
    put32(TAILP(m), PS1_KSEG0_BASE + Q_OFF + 0x10u * tailk);
    {
        /* the remembered ids: bit k of eqmask set = equal to what selector k reads now; else one or more bits differ */
        s32 sel0 = (s8)b1a, sel1 = floor_half((s8)b1b), sel2 = (s8)b22;
        s16 id0 = get16(TBL(m, T0 + 2u * (u32)sel0)), id1 = get16(TBL(m, T1 + 2u * (u32)sel1));
        s16 id2 = sel2 >= 0 ? get16(TBL(m, T2 + 2u * (u32)sel2)) : (s16)0; /* a negative selector is never used: any state */

        put16(LST(m, L0), (eqmask & 1) ? id0 : (s16)(id0 ^ (s16)(1u << (rng() & 15))));
        put16(LST(m, L1), (eqmask & 2) ? id1 : (s16)(id1 ^ (s16)(1u << (rng() & 15))));
        put16(LST(m, L2), (eqmask & 4) ? id2 : (s16)(id2 ^ (s16)(1u << (rng() & 15))));
    }
    want_c = before;
    want_m = before;
    by_construction(&want_c);
    asm_model(&want_m);
    FT_CHECK(memcmp(&want_c, &want_m, sizeof(Img)) == 0);

    memcpy(ps1ram + T_OFF, before.t, T_LEN);
    memcpy(ps1ram + P_OFF, before.p, P_LEN);
    memcpy(ps1ram + L_OFF, before.l, L_LEN);
    memcpy(ps1ram + Q_OFF, before.q, Q_LEN);
    memcpy(ps1ram + TAIL_OFF, before.tail, TAIL_LEN);
    Stage_sync_player_sounds();
    ok = memcmp(ps1ram + T_OFF, want_c.t, T_LEN) == 0 && memcmp(ps1ram + P_OFF, want_c.p, P_LEN) == 0 && memcmp(ps1ram + L_OFF, want_c.l, L_LEN) == 0 &&
         memcmp(ps1ram + Q_OFF, want_c.q, Q_LEN) == 0 && memcmp(ps1ram + TAIL_OFF, want_c.tail, TAIL_LEN) == 0;
    n = (int)((get32(want_c.tail + (TAIL_W - TAIL_OFF)) - get32(before.tail + (TAIL_W - TAIL_OFF))) / 0x10u);
    nenq[n]++;
    if ((s8)b1a < 0)
        nneg1a++;
    if ((s8)b1b < 0)
        nneg1b++;
    if ((s8)b22 < 0)
        nneg22++;
    if (!ok)
        fprintf(stderr, "Stage_sync_player_sounds(+31A 0x%02X, +31B 0x%02X, +322 0x%02X, equal-mask %u, tail slot %u): memory differs from the expected image (want %d queued)\n",
                b1a, b1b, b22, eqmask, tailk, n);
    FT_CHECK(ok);
}

void functest_Stage_sync_player_sounds(void) {
    u32 v, mask, k;

    memset(nenq, 0, sizeof(nenq));
    nneg1a = nneg1b = nneg22 = 0;
    /* hand-derived pins: nothing changes (all remembered ids equal); only the first differs, only the second, only the third with a selector of exactly 2;
     * a third selector of 1 (below 2) with nothing remembered right queues the first two only */
    run_case(0, 0, 2, 7, 0);
    run_case(0, 0, 2, 6, 1);
    run_case(0, 0, 2, 5, 2);
    run_case(0, 0, 2, 3, 3);
    run_case(0, 0, 1, 0, 4);
    run_case(0, 0, 0xFF, 0, 5);
    run_case(0xFF, 0xFF, 0x7F, 0, 6);
    run_case(0x80, 0x80, 0x80, 0, 7);
    /* every value of each selector against every equal/different state of the three remembered ids */
    for (v = 0; v < 256; v++)
        for (mask = 0; mask < 8; mask++) {
            run_case((u8)v, (u8)rng(), (u8)rng(), mask, (v + mask) % 8);
            run_case((u8)rng(), (u8)v, (u8)rng(), mask, (v + mask + 1) % 8);
            run_case((u8)rng(), (u8)rng(), (u8)v, mask, (v + mask + 2) % 8);
            run_case((u8)v, (u8)v, (u8)v, mask, (v + mask + 3) % 8);
            run_case((u8)v, (u8)(255 - v), (u8)((v + 128) & 0xFF), mask, (v + mask + 4) % 8);
        }
    /* the third selector around 2 with the first two equal (only the third can queue) and the first two both different */
    for (v = 0; v < 8; v++)
        for (mask = 0; mask < 8; mask++)
            for (k = 0; k < 3; k++)
                run_case((u8)rng(), (u8)rng(), (u8)(0xFD + v), mask, k);
    for (k = 0; k < 30000; k++) {
        u32 r = rng();

        run_case((u8)r, (u8)(r >> 8), (u8)(r >> 16), rng() & 7u, (r >> 24) % 8);
    }
    FT_CHECK(nenq[0] > 500);
    FT_CHECK(nenq[1] > 3000);
    FT_CHECK(nenq[2] > 3000);
    FT_CHECK(nenq[3] > 1000);
    FT_CHECK(nneg1a > 3000);
    FT_CHECK(nneg1b > 3000);
    FT_CHECK(nneg22 > 3000);
}
