/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the C and the asm. */
/* Test of the two st0a callers of main's Bearing_in_opposed_windows_vec (src/ovl/st0a/text_80108794.c; the C symbols of the PC build are st0a__St0a_woods_boss_step_pick_side_anim and st0a__St0a_woods_boss_update_turn_from_player): they
 * passed emulated addresses (PS1_A) where the native body of Bearing_in_opposed_windows_vec takes VECTOR * positions, which crashed Bearing_between_vec on the PC (m7-card-t9zi review r1); they now
 * pass host pointers. This test runs both on the PC build into the real Bearing_in_opposed_windows_vec and the real Bearing_between_vec, over synthetic records in ps1ram:
 *
 *   - St0a_woods_boss_step_pick_side_anim, sub-state byte +0xA = 0: the state becomes 1; the bearing from the record's position (+0x1C) to the player's (Player_work + 0x1C) is tested against the
 *     windows (base1 = (the signed halfword +0x56 + 0x400) & 0xFFF, width 0x400; base2 = the signed halfword D_800B5206 (Player_work + 0x56), width 0x800, which contains every
 *     distance): inside -> +0xAC = 6, flags (+0x440) |= 0x40, &= ~0x20; outside -> +0xAC = 7, |= 0x20, &= ~0x40; then Sound_queue_command_at (real) queues the id 0xFC with the
 *     two words at +0x14 (the queue record at Sound_queue_tail: byte 0 = 1, the halfword at +2, the words at +4 and +8, the write end advances by 0x14);
 *   - St0a_woods_boss_update_turn_from_player (returns 1): when Player_work_carry != 0 and Player_work_carry_addr equals the record's emulated address (an emulated address is what that word holds: a stored value, not a
 *     pointer), Bearing_in_opposed_windows_vec is not called and flags (+0x440) &= ~0x80; else Bearing_in_opposed_windows_vec(record + 0x1C, the halfword +0x484 (base1), 0x400, player + 0x1C, D_800B5206, 0x800)
 *     inside -> flags &= ~0x80, outside -> flags |= 0x80 and the halfword +0x482 = (+0x482 + 0x800) & 0xFFF.
 *
 * The expectation is the C of the two functions over the case's bytes with the window arithmetic written independently (the modular distances in 64-bit arithmetic), the bearing t
 * taken from the production Bearing_between_vec on the same records before the call. A recording double of Bearing_between_vec (wraps.c, FUNCTEST_DOUBLES, the hook of Bearing_in_opposed_windows_vec's own
 * test) checks, for every call under test, that it was called exactly once (zero times on the skip path) with the pointers ps1ram + record + 0x1C and ps1ram + Player_work + 0x1C
 * (a wrong one is counted and not dereferenced, so the old PS1_A form is reported as a failure here and not as a crash), and forwards to the production body. The bytes of the record
 * region, the queue region and the write end are compared with the expected image after the call; the rest of RAM (every 16th case) and the scratchpad must be unchanged.
 * Literal rows pin the window edges by hand with the arctangent table at zero (a at the origin, b at (0, 0x100000): t = 0x800).
 *
 * Controls: the old call form (a 32-bit emulated address cast to a pointer) is a mutant of the production C, not of this file; the procedure and its result are in
 * docs/pc-card-t9.md ("T9zi, review r2"). In this file the pointer check is shown to see a wrong pointer (check_controls: the double is called by hand with a shifted pointer). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "psyq/libgte.h"
#include "bearing.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

void st0a__St0a_woods_boss_step_pick_side_anim(u8 *rec);
s32 st0a__St0a_woods_boss_update_turn_from_player(u8 *rec);
s32 __real_Bearing_between_vec(VECTOR *a, VECTOR *b);
extern s32 D_80092B64[12];

#define O_REC 0x001F0000u
#define RECLEN 0x500u
#define O_PL 0x000B51B0u
#define O_PLFIX (O_PL + 0x1Cu)
#define O_5206 0x000B5206u
#define O_5226 0x000B5226u
#define O_5270 0x000B5270u
#define QPTR 0x00098938u
#define QBASE 0x000BE4F8u
#define QLEN 0x200u /* the command records from QBASE (the end marker Effect_sprite_queue is at QBASE + 0x1E0) */
#define QEND 0x000BE6D8u

static u32 rng_state = 0x8E164u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 ld32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void st32(u32 off, u32 v) { memcpy(ps1ram + off, &v, 4); }
static void st16(u32 off, u32 v) {
    u16 h = (u16)v;
    memcpy(ps1ram + off, &h, 2);
}

/* the recording double of Bearing_between_vec */
static struct {
    int calls, bad_ptr;
    VECTOR *want_a, *want_b;
} rec;

static s32 bearing_double(VECTOR *a, VECTOR *b) {
    rec.calls++;
    if (a != rec.want_a || b != rec.want_b) {
        rec.bad_ptr++;
        return 0; /* not dereferenced: a wrong pointer is a failure of the case, not a crash */
    }
    return __real_Bearing_between_vec(a, b);
}

static int by_construction(s32 t, s32 base1, s32 w1, s32 base2, s32 w2) {
    int64_t d1 = ((int64_t)w1 + t - base1) % 4096;
    int64_t d2 = ((int64_t)w2 + t - base2 + 0x800) % 4096;

    if (d1 < 0)
        d1 += 4096;
    if (d2 < 0)
        d2 += 4096;
    return d1 <= (int64_t)(s16)w1 * 2 && d2 <= (int64_t)(s16)w2 * 2;
}

static u8 reg_before[RECLEN], reg_exp[RECLEN], q_before[QLEN], q_exp[QLEN];
static u8 ram_snap[PS1_RAM_SIZE], scr_snap[PS1_SCRATCH_SIZE];

static int calls, fails;
static int seen[2][2], skipped; /* [function][outside, inside] of the window, and the St0a_woods_boss_update_turn_from_player calls that skipped Bearing_in_opposed_windows_vec */

/* RAM outside the record region, the queue region and the write end (and the scratchpad) is the same as in the snapshot */
static int rest_unchanged(void) {
    u32 i;
    for (i = 0; i < PS1_RAM_SIZE; i++) {
        if (i >= O_REC && i < O_REC + RECLEN)
            continue;
        if (i >= QBASE && i < QBASE + QLEN)
            continue;
        if (i >= QPTR && i < QPTR + 4)
            continue;
        if (ram_snap[i] != ps1ram[i])
            return 0;
    }
    return memcmp(scr_snap, g_scratch, PS1_SCRATCH_SIZE) == 0;
}

/* One case. which: 0 = St0a_woods_boss_step_pick_side_anim, 1 = St0a_woods_boss_update_turn_from_player. The record gets random bytes, then the fields under test. cond (St0a_woods_boss_update_turn_from_player): 0 neither of the two skip conditions,
 * 1 both (Player_work_carry != 0 and Player_work_carry_addr == the record's emulated address: no call), 2 only Player_work_carry, 3 only Player_work_carry_addr. want: the literal verdict of the window or -1. */
static void run_case(const char *tag, int which, s32 ax, s32 az, s32 bx, s32 bz, s32 f56, u32 f484, s32 pl56, int cond, int want, int full) {
    u32 i, q0 = QBASE + (rng() % 8) * 0x14;
    s32 t, base1, ret = 1, inside, exp_calls;
    int ok = 1, skip;
    VECTOR *pa = (VECTOR *)(ps1ram + O_REC + 0x1C), *pb = (VECTOR *)(ps1ram + O_PLFIX);

    for (i = 0; i < RECLEN; i++)
        ps1ram[O_REC + i] = (u8)rng();
    ps1ram[O_REC + 0xA] = 0; /* St0a_woods_boss_step_pick_side_anim: state 0 */
    st32(O_REC + 0x1C, (u32)ax);
    st32(O_REC + 0x24, (u32)az);
    st32(O_PLFIX, (u32)bx);
    st32(O_PLFIX + 8, (u32)bz);
    st16(O_REC + 0x56, (u32)f56);
    st16(O_REC + 0x484, f484);
    st16(O_5206, (u32)pl56);
    ps1ram[O_5226] = (u8)(cond == 1 || cond == 2 ? 1 + rng() % 5 : 0);
    st32(O_5270, cond == 1 || cond == 3 ? PS1_A(ps1ram + O_REC) : PS1_A(ps1ram + O_REC) + 4 * (1 + rng() % 4));
    for (i = 0; i < QLEN; i++)
        ps1ram[QBASE + i] = (u8)rng();
    st32(QPTR, PS1_A(ps1ram + q0));
    memcpy(reg_before, ps1ram + O_REC, RECLEN);
    memcpy(q_before, ps1ram + QBASE, QLEN);
    if (full) {
        memcpy(ram_snap, ps1ram, PS1_RAM_SIZE);
        memcpy(scr_snap, g_scratch, PS1_SCRATCH_SIZE);
    }

    t = __real_Bearing_between_vec(pa, pb);
    base1 = which == 0 ? (s32)(((s32)(s16)f56 + 0x400) & 0xFFF) : (s32)(u16)f484;
    inside = by_construction(t, base1, 0x400, (s32)(s16)pl56, 0x800);
    skip = which == 1 && cond == 1;
    exp_calls = skip ? 0 : 1;

    /* the expected image */
    memcpy(reg_exp, reg_before, RECLEN);
    memcpy(q_exp, q_before, QLEN);
    if (which == 0) {
        u16 fl = *(u16 *)(reg_exp + 0x440);
        reg_exp[0xA] = 1;
        reg_exp[0xAC] = inside ? 6 : 7;
        fl = inside ? (u16)((fl | 0x40) & 0xFFDF) : (u16)((fl | 0x20) & 0xFFBF);
        memcpy(reg_exp + 0x440, &fl, 2);
        q_exp[q0 - QBASE] = 1;
        {
            u16 id = 0xFC;
            memcpy(q_exp + (q0 - QBASE) + 2, &id, 2);
        }
        memcpy(q_exp + (q0 - QBASE) + 4, reg_before + 0x14, 8);
    } else {
        u16 fl = *(u16 *)(reg_exp + 0x440);
        if (skip || inside) {
            fl = (u16)(fl & 0xFF7F);
        } else {
            u16 c = (u16)((*(u16 *)(reg_exp + 0x482) + 0x800) & 0xFFF);
            fl = (u16)(fl | 0x80);
            memcpy(reg_exp + 0x482, &c, 2);
        }
        memcpy(reg_exp + 0x440, &fl, 2);
    }

    memset(&rec, 0, sizeof(rec));
    rec.want_a = pa;
    rec.want_b = pb;
    if (which == 0)
        st0a__St0a_woods_boss_step_pick_side_anim(ps1ram + O_REC);
    else
        ret = st0a__St0a_woods_boss_update_turn_from_player(ps1ram + O_REC);

    calls++;
    if (memcmp(ps1ram + O_REC, reg_exp, RECLEN) != 0 || memcmp(ps1ram + QBASE, q_exp, QLEN) != 0)
        ok = 0;
    if (rec.calls != exp_calls || rec.bad_ptr != 0 || ret != 1 || (want >= 0 && inside != want))
        ok = 0;
    if (ld32(QPTR) != (which == 0 ? PS1_A(ps1ram + q0) + 0x14 : PS1_A(ps1ram + q0)))
        ok = 0;
    if (full && !rest_unchanged())
        ok = 0;
    seen[which][inside != 0]++;
    skipped += skip;
    if (!ok) {
        fails++;
        if (fails < 20)
            fprintf(stderr,
                    "st0a_func_8010E%s (%s): a (0x%X, 0x%X) b (0x%X, 0x%X) f56 0x%X f484 0x%X D_800B5206 0x%X skip %d: inside %d (literal %d), t 0x%X, double calls %d (want %d), wrong pointers %d, return %d\n",
                    which == 0 ? "164" : "8A0", tag, (u32)ax, (u32)az, (u32)bx, (u32)bz, (u32)f56, f484, (u32)pl56, skip, inside, want, (u32)t, rec.calls, exp_calls, rec.bad_ptr,
                    ret);
    }
    FT_CHECK(ok);
}

typedef struct {
    s32 v; /* f56 (St0a_woods_boss_step_pick_side_anim) or f484 (St0a_woods_boss_update_turn_from_player) */
    int want;
} Row;

/* a is the origin, b = (0, 0x100000): t = 0x800, the first window's distance d1 = (t + 0x400 - base1) & 0xFFF must be <= 0x800 (the mask drops the upper bits).
 * St0a_woods_boss_step_pick_side_anim: base1 = (f56 + 0x400) & 0xFFF, d1 = (0x800 - f56) & 0xFFF: inside iff f56 & 0xFFF is in 0..0x800.
 * St0a_woods_boss_update_turn_from_player: base1 = f484 (an unsigned halfword), d1 = (0xC00 - f484) & 0xFFF: inside iff f484 & 0xFFF is in 0x400..0xC00. */
static const Row rows164[] = {{0, 1}, {1, 1}, {0x7FF, 1}, {0x800, 1}, {0x801, 0}, {-1, 0}, {0x7FFF, 0}, {-0x8000, 1}, {0x1800, 1}, {0x1801, 0}};
static const Row rows8A0[] = {{0x400, 1}, {0x3FF, 0}, {0x800, 1}, {0xC00, 1}, {0xC01, 0}, {0, 0}, {0xFFFF, 0}, {0x1400, 1}, {0x13FF, 0}, {0xF800, 1}};

static void check_controls(void) {
    VECTOR va, vb;

    memset(&va, 0, sizeof(va));
    memset(&vb, 0, sizeof(vb));
    /* the double must reject a pointer that is not the expected one without touching it */
    memset(&rec, 0, sizeof(rec));
    rec.want_a = &va;
    rec.want_b = &vb;
    FT_CHECK(bearing_double((VECTOR *)(uintptr_t)PS1_A(ps1ram + O_REC + 0x1C) /* the old form: an emulated address as a pointer */, &vb) == 0);
    FT_CHECK(rec.bad_ptr == 1 && rec.calls == 1);
    memset(&rec, 0, sizeof(rec));
    rec.want_a = &va;
    rec.want_b = &vb;
    (void)bearing_double(&va, &vb);
    FT_CHECK(rec.bad_ptr == 0 && rec.calls == 1);
}

void functest_st0a_St0a_woods_boss_step_pick_side_anim(void) {
    s32 old_table[12];
    u32 n, k;
    int which, cond;

    ft_hook_Bearing_between_vec = bearing_double;
    check_controls();
    memcpy(old_table, D_80092B64, sizeof(old_table));
    memset(D_80092B64, 0, sizeof(D_80092B64)); /* catan is 0 for every input: t is the hand value */
    for (n = 0; n < sizeof(rows164) / sizeof(rows164[0]); n++)
        run_case("row", 0, 0, 0, 0, 0x100000, rows164[n].v, 0, (s32)(s16)rng(), 0, rows164[n].want, 1);
    for (n = 0; n < sizeof(rows8A0) / sizeof(rows8A0[0]); n++)
        run_case("row", 1, 0, 0, 0, 0x100000, 0, (u32)rows8A0[n].v, (s32)(s16)rng(), 0, rows8A0[n].want, 1);
    for (cond = 1; cond < 4; cond++) /* the skip conditions: both skip the call, either alone does not (an in-window and an out-of-window record) */
        for (n = 0; n < 2; n++)
            run_case("cond", 1, 0, 0, 0, 0x100000, 0, n ? 0x3FF : 0x400, 5, cond, n ? 0 : 1, 1);

    for (k = 0; k < 12; k++)
        D_80092B64[k] = (s32)(4096.0 / 6.283185307179586 * __builtin_atan(__builtin_pow(2.0, -(double)k)) + 0.5);

    for (n = 0; n < 24000; n++) {
        s32 ax, az, bx, bz, f56, pl56, t;
        u32 f484;
        s32 target;
        int r = (int)((n >> 1) % 3);

        which = (int)(n & 1);
        ax = (s32)(rng() & 0x7FFFFFFF) - 0x3FFFFFFF;
        az = (s32)(rng() & 0x7FFFFFFF) - 0x3FFFFFFF;
        if (n & 2) { /* near each other: the quotient is not saturated */
            bx = ax + (s32)(rng() % 0x300000) - 0x180000;
            bz = az + (s32)(rng() % 0x300000) - 0x180000;
        } else {
            bx = (s32)(rng() & 0x7FFFFFFF) - 0x3FFFFFFF;
            bz = (s32)(rng() & 0x7FFFFFFF) - 0x3FFFFFFF;
        }
        memcpy(ps1ram + O_REC + 0x1C, &ax, 4);
        memcpy(ps1ram + O_REC + 0x24, &az, 4);
        memcpy(ps1ram + O_PLFIX, &bx, 4);
        memcpy(ps1ram + O_PLFIX + 8, &bz, 4);
        t = __real_Bearing_between_vec((VECTOR *)(ps1ram + O_REC + 0x1C), (VECTOR *)(ps1ram + O_PLFIX));
        /* aim the first window's distance at 0x7FF, 0x800, 0x801 or a random one: d1 = (t - f56) & 0xFFF for St0a_woods_boss_step_pick_side_anim, (0x400 + t - f484) & 0xFFF for St0a_woods_boss_update_turn_from_player */
        target = r == 0 ? 0x7FF : r == 1 ? 0x800 : (n & 4) ? 0x801 : (s32)(rng() & 0xFFF);
        f56 = (s32)(s16)(((rng() & 0xF) << 12) | (u32)((t - target) & 0xFFF));
        f484 = ((rng() & 0xF) << 12) | (u32)((0x400 + t - target) & 0xFFF);
        pl56 = (s32)(s16)rng();
        run_case("random", which, ax, az, bx, bz, f56, f484, pl56, which == 1 ? (int)(n % 7 == 0 ? 1 + (n / 7) % 3 : 0) : 0, -1, (n % 16) == 0);
    }
    for (which = 0; which < 2; which++) {
        FT_CHECK(seen[which][0] > 2000);
        FT_CHECK(seen[which][1] > 2000);
    }
    FT_CHECK(skipped > 100);
    ft_hook_Bearing_between_vec = NULL;
    memcpy(D_80092B64, old_table, sizeof(old_table));
    printf("st0a_St0a_woods_boss_step_pick_side_anim: %d calls, %d failures (St0a_woods_boss_step_pick_side_anim outside/inside %d/%d, St0a_woods_boss_update_turn_from_player %d/%d, skipped %d)\n", calls, fails, seen[0][0], seen[0][1], seen[1][0], seen[1][1], skipped);
}
