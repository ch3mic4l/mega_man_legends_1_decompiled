/* DATA-OK: synthetic records and expected values derived by hand from the asm. m7-stgfamsw2 r1: st14 Stg_actor_hop_airborne, state 1 of
 * the hop mode (the airborne step), tested for its formlint repair (the `(s16)` cast on the f56 store dropped, a NEEDED comment
 * on the f46 reread). The asm (interactive_and_patrol_actors.s, 0x9C bytes), s0 = the record:
 *   - Actor_move_by_heading(rec, lh +0x44, lh +0x46, 0);
 *   - v = lhu +0x46 + lhu +0x4E (both read after the call), sh v at +0x46; when (s16)v < 0 it returns;
 *   - when lbu +0x1DC == 2: r = Bearing_step_yaw(rec + 0x14, Player_work_pos, lh +0x56, 0x10), then sh (lhu +0x56 (read after the call) + r) & 0xFFF at +0x56;
 *   - then lbu +0xCA &= 0xBF (whether or not +0x1DC is 2).
 * The two callees are recording doubles (wraps.h: ft_hook_Actor_move_by_heading, ft_hook_Bearing_step_yaw). The move double rewrites +0x46 and
 * +0x4E, so the rereads after the move are seen. The turn double leaves the record alone: the real Bearing_step_yaw
 * (src/main/game_80031618.c) only reads its two vectors and returns a step, so the asm's reread of +0x56 after it is not
 * observable (and the C's operand order around the call is unspecified on the PC). The whole record window and the calls'
 * arguments must equal the model. Model-only controls (each must differ from the asm model on some case): f46 and f4E read before
 * the move, the sign test on the 32-bit sum, the test `> 0`, mask 0x7FF, mask 0xFFF missing, fCA cleared only when +0x1DC is 2, a
 * half-word +0x1DC test. */
#include "functest.h"
#include "wraps.h"
#include "runtime.h"
#include "ovl/stgrec.h"
#include <string.h>

void st14__Stg_actor_hop_airborne(StgRec *rec);
_Static_assert(FT_SAME_TYPE(st14__Stg_actor_hop_airborne, StgFn), "stage handler signature");

#define T_REC 0x150000u
#define T_WIN 0x200u
#define NFLAW 8

static u8 *record;
static int moves, turns;
static s32 move_args[3], turn_lim;
static s16 turn_base;
static u16 scr46, scr4E;
static s32 turn_ret;

static u16 get16(const u8 *p) { u16 n; memcpy(&n, p, 2); return n; }
static void put16(u8 *p, u16 n) { memcpy(p, &n, 2); }

static void move_hook(u8 *rec, s32 a, s32 b, s32 c) {
    moves++;
    FT_CHECK(rec == record);
    move_args[0] = a; move_args[1] = b; move_args[2] = c;
    put16(record + 0x46, scr46); put16(record + 0x4E, scr4E);
}

static s32 turn_hook(SVECTOR *a, SVECTOR *b, s16 base, s32 lim) {
    turns++;
    FT_CHECK((u8 *)a == record + 0x14);
    FT_CHECK((u8 *)b == ps1ram + 0xB51C4);
    turn_base = base; turn_lim = lim;
    return turn_ret;
}

/* the asm on the image im (flaw 0), or a model-only control (flaw 1..NFLAW-1); returns the calls it makes (1 move, +2 for a turn) */
static int model(u8 *im, unsigned flaw, s32 *margs, s16 *tbase) {
    u16 f46 = get16(im + 0x46); /* PS1-layout */
    u16 f4E = get16(im + 0x4E); /* PS1-layout */
    u16 f56;
    u32 sum;
    int calls = 1, sign_ok, two;

    margs[0] = (s16)get16(im + 0x44); margs[1] = (s16)f46; margs[2] = 0; /* PS1-layout */
    /* the move double */
    put16(im + 0x46, scr46); /* PS1-layout */
    put16(im + 0x4E, scr4E); /* PS1-layout */
    if (flaw != 1) {
        f46 = get16(im + 0x46); /* PS1-layout */
        f4E = get16(im + 0x4E); /* PS1-layout */
    }
    sum = (u32)f46 + f4E;
    put16(im + 0x46, (u16)sum); /* PS1-layout */
    sign_ok = flaw == 2 ? (s32)sum >= 0 : flaw == 3 ? (s16)sum > 0 : (s16)sum >= 0;
    if (!sign_ok) return calls;
    if (flaw == 7) two = get16(im + 0x1DC) == 2; /* PS1-layout */
    else two = im[0x1DC] == 2; /* PS1-layout */
    if (two) {
        f56 = get16(im + 0x56); /* PS1-layout */
        *tbase = (s16)f56;
        calls += 2;
        put16(im + 0x56, (u16)((f56 + (u32)turn_ret) & (flaw == 4 ? 0x7FF : flaw == 5 ? 0xFFFF : 0xFFF))); /* PS1-layout */
    }
    if (flaw != 6 || two) im[0xCA] &= 0xBF; /* PS1-layout */
    return calls;
}

void functest_st14_Stg_actor_hop_airborne(void) {
    static const u16 f46s[] = {0x0000, 0xFFF0, 0x7FF8, 0x8000, 0x0010, 0xFFFF};
    static const u16 f4Es[] = {0x0000, 0x0010, 0x0008, 0xFFFF, 0x0001};
    static const u8 kinds[] = {2, 0, 1, 3, 0x82};
    static const s32 rets[] = {0, 0x10, -0x10, 0x7FF, -0x1000};
    u8 saved[T_WIN], expected[T_WIN], img[T_WIN];
    unsigned a, b, k, t, flaw, cases = 0, killed[NFLAW] = {0};

    record = ps1ram + T_REC;
    memcpy(saved, record, T_WIN);
    ft_hook_Actor_move_by_heading = move_hook;
    ft_hook_Bearing_step_yaw = turn_hook;
    for (a = 0; a < 6; a++) for (b = 0; b < 5; b++) for (k = 0; k < 5; k++) for (t = 0; t < 5; t++) {
        s32 margs[3];
        s16 tbase = 0;
        int want;
        unsigned i;

        for (i = 0; i < T_WIN; i++) record[i] = (u8)(0x5B + i * 13 + a + t);
        put16(record + 0x44, (u16)(0x8123 + a * 0x111)); /* PS1-layout */
        put16(record + 0x46, f46s[a]); put16(record + 0x4E, f4Es[b]);
        put16(record + 0x56, (u16)(0xF7A1 + t * 0x333));
        record[0x1DC] = kinds[k]; record[0x1DD] = (u8)(k & 1 ? 0 : 1); /* +0x1DD set for the half-word control */
        record[0xCA] = (u8)(0xC5 + t);
        /* the move double's scribble turns f46/f4E into another case */
        scr46 = f46s[(a + 1) % 6]; scr4E = f4Es[(b + 2) % 5];
        turn_ret = rets[t];
        memcpy(expected, record, T_WIN);
        want = model(expected, 0, margs, &tbase);
        moves = turns = 0;
        st14__Stg_actor_hop_airborne((StgRec *)record);
        FT_CHECK(memcmp(record, expected, T_WIN) == 0);
        FT_CHECK(moves == 1 && turns == (want == 3));
        FT_CHECK(move_args[0] == margs[0] && move_args[1] == margs[1] && move_args[2] == 0);
        if (want == 3) FT_CHECK(turn_base == tbase && turn_lim == 0x10);
        /* model-only controls: rebuild the case's input and run each flawed model */
        for (flaw = 1; flaw < NFLAW; flaw++) {
            s32 fargs[3];
            s16 fbase = 0;
            int got;

            for (i = 0; i < T_WIN; i++) img[i] = (u8)(0x5B + i * 13 + a + t);
            put16(img + 0x44, (u16)(0x8123 + a * 0x111));
            put16(img + 0x46, f46s[a]); put16(img + 0x4E, f4Es[b]);
            put16(img + 0x56, (u16)(0xF7A1 + t * 0x333));
            img[0x1DC] = kinds[k]; img[0x1DD] = (u8)(k & 1 ? 0 : 1);
            img[0xCA] = (u8)(0xC5 + t);
            got = model(img, flaw, fargs, &fbase);
            if (got != want || memcmp(img, expected, T_WIN) != 0 || fargs[1] != margs[1] || (got == 3 && fbase != tbase)) {
                killed[flaw]++;
            }
        }
        cases++;
    }
    FT_CHECK(cases == 6 * 5 * 5 * 5);
    for (flaw = 1; flaw < NFLAW; flaw++) FT_CHECK(killed[flaw] > 0);
    ft_hook_Actor_move_by_heading = NULL;
    ft_hook_Bearing_step_yaw = NULL;
    memcpy(record, saved, T_WIN);
}
