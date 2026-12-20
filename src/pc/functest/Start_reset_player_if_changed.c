/* Equivalence test of `Start_reset_player_if_changed` (FAKEMATCH(ps1-split) since m7-mainpromo5) (src/main/game_8005ECE0.c), modelled on its asm (Start_reset_player_if_changed.s, 0xAC B), in the
 * asm's order of accesses:
 *
 *   1. snap = a0, player = &Player_work;
 *   2. the snapshot test, in order, each a branch to the reset: lbu snap+0xB != lb D_800B5320 (the mode byte, which is the player's
 *      +0x170: 0x800B51B0 + 0x170; sign-extended, the snapshot byte not); lhu snap+8 != lhu Moji_scenario_short_list (one halfword over the first two list bytes); lbu snap+0xA != lbu D_800B5602. All three
 *      equal: return 1, nothing written;
 *   3. the reset: Actor_action_flags_reset(player), Actor_action_set_flag0(player); then snap+0xB and player+0x170 are loaded again (lbu / lb, after the
 *      calls) and when they differ Pool_apply_flags(8, 0x80); then the byte player+0x110 = 0; return 1.
 *
 * The two player callees run for real (wraps.c's observer around them: ft_obs_pre / ft_obs_post, FUNCTEST_DOUBLES); Pool_apply_flags is
 * the generic recording hook (FTG_EE90, not run). The model applies the callees' own writes (+0x174 = 0, +0x177 = 0, +0x175 bit 0
 * cleared then set, +0x104 = +0xAC, +0x100 = +0xA4) to copies of the player record (with the mode byte), the snapshot and the three
 * list bytes; after each case the copies must equal the real ones, the call log must be the model's (callee, argument, order), Pool_apply_flags
 * must see +0x110 not yet cleared, and the return must be 1. Cases: random bytes with the test's fields forced equal or different one
 * by one (each branch), bytes >= 0x80 in the signed loads (snap+0xB equal as bytes to a negative D_800B5320 or +0x170 still takes the
 * reset / the call), and a twist after Actor_action_set_flag0 (the observer changes snap+0xB and +0x170) that only the reload after the calls
 * sees. Negative controls: a model that compares +0xB and +0x170 as read before the calls, and a model with an unsigned D_800B5320,
 * each must differ on its case. Hand mutants killed: `(s8)` dropped from the D_800B5320 compare; the +0x110 clear moved above the calls. */
#include "functest.h"

#include "common.h"
#include "plwork.h"
#include "startscr.h"
#include "wraps.h"

#include <stdint.h>
#include <string.h>

s32 Start_reset_player_if_changed(u8 *snap);

#define PL_LEN 0x200
#define PL ((PL_WORK *)Player_work)
#define HOST_ARG(x) ((long long)(intptr_t)(x)) /* the observers' form of a pointer argument (wraps.c FTG_ARG) */
#define EV_MAX 8

typedef struct {
    int fn; /* FTO_423A0, FTO_423C8, or -FTG_EE90 */
    long long a, b;
    u8 f110; /* player +0x110 when the call is made */
} Ev;

static u8 snap_buf[16];
static Ev evlog[EV_MAX], want[EV_MAX];
static int evn, wantn, evover;
static int twist_on;
static u8 twist_snapB, twist_f170;

static u32 rng_state = 0x60DB8u;

static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static void log_ev(int fn, long long a, long long b) {
    if (evn >= EV_MAX) {
        evover = 1;
        return;
    }
    evlog[evn].fn = fn;
    evlog[evn].a = a;
    evlog[evn].b = b;
    evlog[evn].f110 = PL->f110;
    evn++;
}

static void obs_pre(int fn, long long a[4]) {
    log_ev(fn, a[0], 0);
}

static void obs_post(int fn) {
    if (fn == FTO_423C8 && twist_on) {
        snap_buf[0xB] = twist_snapB;
        PL->f170 = (s8)twist_f170;
    }
}

static long long gen_hook(int kind, long long a, long long b, long long c) {
    (void)c;
    log_ev(-kind, a, b);
    return 0;
}

typedef struct {
    u8 pl[PL_LEN];
    u8 snap[16];
    u8 list[3];
} Img;

static void img_take(Img *m) {
    memcpy(m->pl, Player_work, PL_LEN);
    memcpy(m->snap, snap_buf, 16);
    memcpy(m->list, Moji_scenario_short_list, 3);
}

static void want_ev(int fn, long long a, long long b, u8 f110) {
    want[wantn].fn = fn;
    want[wantn].a = a;
    want[wantn].b = b;
    want[wantn].f110 = f110;
    wantn++;
}

/* the asm's behaviour on the copy `m`; variant 1: +0xB / +0x170 not reloaded after the calls; variant 2: D_800B5320 loaded unsigned */
static void model(Img *m, int variant) {
    long long player = HOST_ARG(Player_work);
    s32 mode = variant == 2 ? (s32)m->pl[0x170] : (s32)(s8)m->pl[0x170]; /* D_800B5320 is the player's +0x170 */
    u32 b_before = m->snap[0xB];
    s32 f170_before = (s8)m->pl[0x170];

    wantn = 0;
    if ((s32)m->snap[0xB] == mode && (m->snap[8] | (u32)m->snap[9] << 8) == (m->list[0] | (u32)m->list[1] << 8) && m->snap[0xA] == m->list[2])
        return;
    want_ev(FTO_423A0, player, 0, m->pl[0x110]);
    m->pl[0x174] = 0;
    m->pl[0x177] = 0;
    m->pl[0x175] &= 0xFE;
    m->pl[0x104] = m->pl[0xAC];
    m->pl[0x100] = m->pl[0xA4];
    want_ev(FTO_423C8, player, 0, m->pl[0x110]);
    m->pl[0x175] |= 1;
    if (twist_on) {
        m->snap[0xB] = twist_snapB;
        m->pl[0x170] = twist_f170;
    }
    if (variant == 1 ? (s32)b_before != f170_before : (s32)m->snap[0xB] != (s32)(s8)m->pl[0x170])
        want_ev(-FTG_EE90, 8, 0x80, m->pl[0x110]);
    m->pl[0x110] = 0;
}

static int log_same(void) {
    int i;

    if (evover || evn != wantn)
        return 0;
    for (i = 0; i < evn; i++)
        if (evlog[i].fn != want[i].fn || evlog[i].a != want[i].a || evlog[i].b != want[i].b || evlog[i].f110 != want[i].f110)
            return 0;
    return 1;
}

/* one case on the current state: the model on a copy (variant 0) and the C on the real one; 1 when everything matches */
static int run_case(int variant) {
    Img m, c;
    s32 ret;

    img_take(&m);
    model(&m, variant);
    evn = 0;
    evover = 0;
    ret = Start_reset_player_if_changed(snap_buf);
    img_take(&c);
    return ret == 1 && memcmp(&m, &c, sizeof(m)) == 0 && log_same();
}

static void fill(void) {
    u32 i;

    for (i = 0; i < PL_LEN; i++)
        ((u8 *)PL)[i] = (u8)rng(); /* PS1-layout: the whole record, every byte */
    for (i = 0; i < 16; i++)
        snap_buf[i] = (u8)rng();
    for (i = 0; i < 3; i++)
        Moji_scenario_short_list[i] = (u8)rng();
}

/* the snapshot made equal to the world on the fields the test reads, then field `k` (0 none, 1 +0xB, 2 +8, 3 +9, 4 +0xA) made different */
static void shape(int k) {
    snap_buf[0xB] = D_800B5320[0];
    snap_buf[8] = Moji_scenario_short_list[0];
    snap_buf[9] = Moji_scenario_short_list[1];
    snap_buf[0xA] = Moji_scenario_short_list[2];
    if (k == 1)
        snap_buf[0xB] ^= 1 + (rng() & 0x7E);
    else if (k == 2)
        snap_buf[8] ^= 1 + (rng() & 0xFE);
    else if (k == 3)
        snap_buf[9] ^= 1 + (rng() & 0xFE);
    else if (k == 4)
        snap_buf[0xA] ^= 1 + (rng() & 0xFE);
}

void functest_Start_reset_player_if_changed(void) {
    u8 saved_pl[PL_LEN], saved_list[3];
    int c, bad = 0, resets = 0, calls = 0;

    memcpy(saved_pl, Player_work, PL_LEN);
    memcpy(saved_list, Moji_scenario_short_list, 3);
    ft_obs_pre = obs_pre;
    ft_obs_post = obs_post;
    ft_gen_hook = gen_hook;

    for (c = 0; c < 400; c++) {
        fill();
        D_800B5320[0] &= 0x7F; /* the signed-load quirk has its own cases below */
        shape(c % 5);
        if (c % 3 == 0)
            snap_buf[0xB] = (u8)PL->f170; /* +0xB equal to +0x170: no Pool_apply_flags */
        twist_on = (c % 7 == 0);
        twist_snapB = (u8)rng();
        twist_f170 = (c % 2) ? twist_snapB : (u8)rng();
        bad += !run_case(0);
        resets += wantn != 0;
        calls += wantn == 3;
    }
    FT_CHECK(bad == 0);
    FT_CHECK(resets > 200 && calls > 50 && calls < resets);

    /* the signed load of D_800B5320: snap+0xB equal as a byte to a negative mode byte still takes the reset */
    fill();
    D_800B5320[0] = 0x90;
    shape(0);
    twist_on = 0;
    FT_CHECK(run_case(0) && wantn != 0);
    /* the same with a positive mode byte: nothing happens */
    fill();
    D_800B5320[0] = 0x10;
    shape(0);
    FT_CHECK(run_case(0) && wantn == 0 && evn == 0);
    /* the signed load of +0x170: equal bytes >= 0x80 still call Pool_apply_flags */
    fill();
    D_800B5320[0] = 0x10;
    shape(1);
    PL->f170 = (s8)0xA5;
    snap_buf[0xB] = 0xA5;
    FT_CHECK(run_case(0) && wantn == 3);

    /* negative control 1: no reload after the calls; the twist makes the two reads disagree */
    fill();
    D_800B5320[0] &= 0x7F;
    shape(2);
    snap_buf[0xB] = 0x22;
    PL->f170 = 0x22; /* before the calls: equal, no call */
    twist_on = 1;
    twist_snapB = 0x23; /* after: different, a call */
    twist_f170 = 0x24;
    FT_CHECK(run_case(0) && wantn == 3);
    fill();
    D_800B5320[0] &= 0x7F;
    shape(2);
    snap_buf[0xB] = 0x22;
    PL->f170 = 0x22;
    FT_CHECK(!run_case(1));
    /* negative control 2: an unsigned D_800B5320 */
    fill();
    D_800B5320[0] = 0x90;
    shape(0);
    twist_on = 0;
    FT_CHECK(!run_case(2));

    twist_on = 0;
    ft_obs_pre = NULL;
    ft_obs_post = NULL;
    ft_gen_hook = NULL;
    memcpy(Player_work, saved_pl, PL_LEN);
    memcpy(Moji_scenario_short_list, saved_list, 3);
}
