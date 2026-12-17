/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table indices and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Actor_test_pool_room` (src/main/game_800358F0.c): "is there room for another actor of the mode": counts the live slots of the
 * 16-slot pool Pool_child_effect_records per class and compares the count of the current mode against the table. The asm is read from Actor_test_pool_room.s of the matching build's split:
 *
 *   - the 16 bytes Actor_effect_counts_by_class.. are zeroed (four word stores);
 *   - for each of the 16 slots (0x10C bytes apart): when the flag byte +0 has bit 0 set and id = (the byte +2) - 0x80 (a signed int) is below 0x10 (a signed
 *     compare: the bytes below 0x80 give a negative id, which counts into the memory in front of Actor_effect_counts_by_class), the byte Actor_effect_counts_by_class[id] is incremented (a byte
 *     store; the byte wraps);
 *   - a = the signed byte Player_mode6_effect_limit_row when the mode (the signed byte D_800B5320) is 6, else the signed byte Player_effect_limit_rows[mode * 8] (read after the zeroing and the
 *     counting, so a mode whose byte lies in the counted window sees the counts); a = 3 when a >= 4 (a negative a stays);
 *   - returns (the unsigned byte Actor_effect_counts_by_class[mode] < the unsigned byte Actor_effect_limits[a * 16 + mode]), 0 or 1.
 *
 * Two independent expectations: (1) the truth table `fixtures`: complete literal images (the compared window: the 0x98 bytes Actor_effect_counts_by_class - 0x80 .. + 0x18 (the bytes after the 16 counters included), the 16 slots
 * 0x10C0 bytes, the mode and the two selector bytes; the initial snapshot plus only the zeroing and the increments the fixture lists, every other byte unchanged) and the
 * result; (2) `model()`, the asm's code with its own registers over the same bytes, run on the same input before the C. For every fixture row model == literal == C. The
 * collateral-store control (`fi_control`) applies one stray store to both results of every row and the literal image must reject it; the model-only control: every row
 * through the actual row runner with each of several deliberately wrong models must be rejected. Random cases (seeded, 20,000) with counters asserted: live and dead
 * slots, ids below 0x10 and above (and negative: the bytes below 0x80), stale counters, mode 6 and others, a at the edges 3 / 4 / -1 / -128, the answer both ways. A byte wrap of one of the counters 0..15 needs 256 live slots of a class: unreachable with 16 slots, since they are zeroed first (the fixture "counter byte preset 0xFF" shows the zeroing). It IS reachable for the negative ids (class bytes below 0x80), whose counter bytes in front of Actor_effect_counts_by_class are not zeroed: one live class 0x7F with cnt[-1] = 0xFF gives 0 (a literal fixture row, and a random case in 1/8 presets such a byte, counted as `wrap`). The memory the test touches (the pool, the counter window, the selector window and the whole limit-table window `TAB_LO` .. + `TAB_LEN`) is initialized to a pattern before every case and saved and restored around the test. */
#include "functest.h"
#include "fullimg.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern u8 Pool_child_effect_records[], Actor_effect_counts_by_class[], Actor_effect_limits[], Player_effect_limit_rows[];
extern s8 D_800B5320[], Player_mode6_effect_limit_row[];

/* the symbols' addresses, hidden from the compiler's bounds analysis: the counters are reached with negative ids (the game's C does it) and the windows below them */
#define LAUNDER(sym) ({ u8 *p_ = (u8 *)(sym); __asm__("" : "+r"(p_)); p_; })
#define P_800BFB20 ((u8 *)LAUNDER(Pool_child_effect_records))
#define P_8009856C ((u8 *)LAUNDER(Actor_effect_counts_by_class))
#define P_800899E0 ((u8 *)LAUNDER(Actor_effect_limits))
#define P_800B56A7 ((u8 *)LAUNDER(Player_effect_limit_rows))
#define P_800B5320 ((s8 *)LAUNDER(D_800B5320))
#define P_800B56D8 ((s8 *)LAUNDER(Player_mode6_effect_limit_row))

s32 Actor_test_pool_room(void);

#define NSLOT 16
#define SLOT_LEN 0x10Cu
#define POOL_LEN ((NSLOT + 1) * SLOT_LEN) /* one slot more than the loop reads: the slot after the pool is live (flag 1, class 0x80) and must not be counted */
#define CNT_LO 0x80u /* the counted window: P_8009856C - 0x80 .. + 0x18 */
#define CNT_LEN 0x98u
#define IMG_LEN (POOL_LEN + CNT_LEN + 8u)
#define SEL_LO 0x400u /* P_800B56A7 - 0x400 .. + 0x400: every mode's selector byte (mode * 8, a signed byte) */
#define SEL_LEN 0x800u
#define TAB_LO 0x900u /* P_800899E0 - 0x900 .. + 0x200: every cell the selectors -128..3 (row a * 16) and the modes -8..17 can read, the fixture at -0x800 included */
#define TAB_LEN 0xB00u

static u32 rng_state = 0x37440u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

typedef struct {
    int live_ids, neg, wrap, mode6, big_a, neg_a, yes, no, ids_over;
} Stat;
static int model_wrong;

/* the asm, with its registers (a0..a2) over the same bytes */
static s32 model(Stat *st) {
    s32 a0, a1, a2, v0, v1;
    u8 *cnt = P_8009856C;

    for (a1 = 0; a1 < 16; a1++)
        cnt[a1] = 0; /* the four word stores */
    a2 = P_800B5320[0];
    for (a0 = 0, a1 = 0; a1 < 16; a1++, a0 += 0x10C) {
        v0 = P_800BFB20[a0];
        if (model_wrong == 1 ? v0 == 0 : (v0 & 1) == 0)
            continue;
        v0 = P_800BFB20[a0 + 2];
        v1 = v0 - 0x80;
        if (model_wrong == 2 ? v1 >= 0x11 : v1 >= 0x10) {
            st->ids_over++;
            continue;
        }
        v0 = cnt[v1];
        st->neg += v1 < 0;
        st->wrap += v0 == 0xFF;
        st->live_ids += v1 >= 0;
        cnt[v1] = (u8)(v0 + 1);
    }
    if (a2 == 6) {
        a0 = model_wrong == 4 ? P_800B56A7[6 * 8] : (s8)P_800B56D8[0];
        st->mode6++;
    } else {
        a0 = (s8)P_800B56A7[a2 * 8];
    }
    if (model_wrong == 3 ? a0 >= 5 : a0 >= 4)
        a0 = 3;
    st->big_a += a0 == 3;
    st->neg_a += a0 < 0;
    v0 = P_800899E0[a0 * 16 + a2];
    v1 = cnt[a2];
    v0 = model_wrong == 5 ? (v1 <= v0) : (v1 < v0);
    st->yes += v0 == 1;
    st->no += v0 == 0;
    return v0;
}

typedef struct {
    u8 flag, cls;
} FxSlot;
typedef struct {
    const char *name;
    FxSlot s[NSLOT]; /* slot i; (0, 0) = dead */
    s8 mode;
    s8 b6d8;
    s8 sel;     /* P_800B56A7[mode * 8] */
    s16 tab_off; /* the table cell the answer must read, as the offset from P_800899E0 (derived by hand: a * 16 + mode, a clamped to 3) */
    u8 tab_val;  /* its value */
    s16 pre_off; /* a counter byte P_8009856C[pre_off] preset to 0xFF (0 = none; the zeroing clears 0..15, not the negative ones in front) */
    int ninc;
    s16 inc_off[4];
    u8 inc_val[4]; /* the literal byte value after the run at cnt[inc_off] (0..15 and the negative ones) */
    s32 want;
} Fx;

#define LIVE(c) {1, (c)}
#define DEAD {0, 0}
/* cnt window pattern before the run: every byte 0x11; a negative id's byte becomes 0x12 */
static const Fx fixtures[] = {
    {.name = "no slots live, mode 0: count 0 < table 4: 1", .mode = 0, .b6d8 = 0, .sel = 0, .tab_off = 0, .tab_val = 4, .ninc = 1, .inc_off = {0}, .inc_val = {0}, .want = 1},
    {.name = "one live id 0, mode 0, limit 1: count 1 < 1: 0", .s = {LIVE(0x80)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 0},
    {.name = "one live id 0, mode 0, limit 2: 1", .s = {LIVE(0x80)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 2, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 1},
    {.name = "flag bit 0 clear (flag 2): not counted", .s = {{2, 0x80}}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .ninc = 1, .inc_off = {0}, .inc_val = {0}, .want = 1},
    {.name = "flag 0xFF: counted", .s = {{0xFF, 0x80}}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 0},
    {.name = "id 0xF (class 0x8F): counted in cnt[15]; mode 15 reads it", .s = {LIVE(0x8F), LIVE(0x8F)}, .mode = 15, .sel = 0, .tab_off = 15, .tab_val = 3, .ninc = 1,
     .inc_off = {15}, .inc_val = {2}, .want = 1},
    {.name = "id 0x10 (class 0x90): not counted", .s = {LIVE(0x90)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .ninc = 1, .inc_off = {0}, .inc_val = {0}, .want = 1},
    {.name = "id 0x7F (class 0xFF): not counted", .s = {LIVE(0xFF)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .ninc = 1, .inc_off = {0}, .inc_val = {0}, .want = 1},
    {.name = "class 0x7F: id -1: counts into the byte in front (0x11 -> 0x12), cnt[0] stays 0", .s = {LIVE(0x7F)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .ninc = 2,
     .inc_off = {-1, 0}, .inc_val = {0x12, 0}, .want = 1},
    {.name = "class 0: id -128: the byte 0x80 in front", .s = {LIVE(0)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .ninc = 2, .inc_off = {-128, 0}, .inc_val = {0x12, 0}, .want = 1},
    {.name = "two live ids -1: 0x13", .s = {LIVE(0x7F), LIVE(0x7F)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .ninc = 2, .inc_off = {-1, 0}, .inc_val = {0x13, 0}, .want = 1},
    {.name = "mode 3, sel 0, three live ids 3: 3 < 3 false", .s = {LIVE(0x83), LIVE(0x83), LIVE(0x83)}, .mode = 3, .sel = 0, .tab_off = 3, .tab_val = 3, .ninc = 1, .inc_off = {3},
     .inc_val = {3}, .want = 0},
    {.name = "mode 3, three live ids 3, limit 4: 1", .s = {LIVE(0x83), LIVE(0x83), LIVE(0x83)}, .mode = 3, .sel = 0, .tab_off = 3, .tab_val = 4, .ninc = 1, .inc_off = {3},
     .inc_val = {3}, .want = 1},
    {.name = "the other classes count in their own bytes: live ids 1 and 2, mode 3", .s = {LIVE(0x81), LIVE(0x82), LIVE(0x82)}, .mode = 3, .sel = 0, .tab_off = 3, .tab_val = 1,
     .ninc = 3, .inc_off = {1, 2, 3}, .inc_val = {1, 2, 0}, .want = 1},
    {.name = "sel 1: the second row: table at 16 + mode", .s = {LIVE(0x80)}, .mode = 0, .sel = 1, .tab_off = 16, .tab_val = 1, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 0},
    {.name = "sel 2: row 2 (32 + mode)", .s = {LIVE(0x80)}, .mode = 0, .sel = 2, .tab_off = 32, .tab_val = 2, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 1},
    {.name = "sel 3: row 3", .s = {LIVE(0x80)}, .mode = 0, .sel = 3, .tab_off = 48, .tab_val = 2, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 1},
    {.name = "sel 4: clamped to 3, row 3 (48)", .s = {LIVE(0x80)}, .mode = 0, .sel = 4, .tab_off = 48, .tab_val = 1, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 0},
    {.name = "sel 127: clamped to 3", .s = {LIVE(0x80)}, .mode = 0, .sel = 127, .tab_off = 48, .tab_val = 2, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 1},
    {.name = "sel -1: row -1 (16 bytes in front of the table)", .s = {LIVE(0x80)}, .mode = 0, .sel = -1, .tab_off = -16, .tab_val = 2, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 1},
    {.name = "sel -128: row -128 (0x800 bytes in front)", .s = {LIVE(0x80)}, .mode = 0, .sel = -128, .tab_off = -0x800, .tab_val = 1, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 0},
    {.name = "mode 6 reads P_800B56D8 (2), not the selector (0): row 2", .s = {LIVE(0x86)}, .mode = 6, .b6d8 = 2, .sel = 0, .tab_off = 38, .tab_val = 2, .ninc = 1, .inc_off = {6},
     .inc_val = {1}, .want = 1},
    {.name = "mode 6, P_800B56D8 = 9: clamped to 3", .s = {LIVE(0x86), LIVE(0x86)}, .mode = 6, .b6d8 = 9, .sel = 0, .tab_off = 54, .tab_val = 2, .ninc = 1, .inc_off = {6}, .inc_val = {2},
     .want = 0},
    {.name = "mode 6, P_800B56D8 = -3", .s = {LIVE(0x86)}, .mode = 6, .b6d8 = -3, .sel = 0, .tab_off = -42, .tab_val = 3, .ninc = 1, .inc_off = {6}, .inc_val = {1}, .want = 1},
    {.name = "mode 7 reads the selector at 56, not P_800B56D8", .s = {LIVE(0x87)}, .mode = 7, .b6d8 = 1, .sel = 2, .tab_off = 39, .tab_val = 1, .ninc = 1, .inc_off = {7}, .inc_val = {1},
     .want = 0},
    {.name = "negative id: cnt[-1] preset 0xFF is NOT zeroed (only 0..15 are): one live class 0x7F wraps it to 0", .s = {LIVE(0x7F)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .pre_off = -1,
     .ninc = 2, .inc_off = {-1, 0}, .inc_val = {0, 0}, .want = 1},
    {.name = "negative id: cnt[-128] preset 0xFF, two live class 0 slots: 0xFF -> 0x00 -> 0x01", .s = {LIVE(0), LIVE(0)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 1, .pre_off = -128,
     .ninc = 2, .inc_off = {-128, 0}, .inc_val = {1, 0}, .want = 1},
    {.name = "counter byte preset 0xFF at cnt[5] is zeroed first: one live id 5 gives 1", .s = {LIVE(0x85)}, .mode = 5, .sel = 0, .tab_off = 5, .tab_val = 2, .pre_off = 5, .ninc = 1,
     .inc_off = {5}, .inc_val = {1}, .want = 1},
    {.name = "256 would wrap: 16 live ids 4 give 16, below the limit 0xFF", .s = {LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84),
                                                                               LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84), LIVE(0x84)},
     .mode = 4, .sel = 0, .tab_off = 4, .tab_val = 0xFF, .ninc = 1, .inc_off = {4}, .inc_val = {16}, .want = 1},
    {.name = "table byte 0x80 is unsigned: limit 0x80 > count", .s = {LIVE(0x80)}, .mode = 0, .sel = 0, .tab_off = 0, .tab_val = 0x80, .ninc = 1, .inc_off = {0}, .inc_val = {1}, .want = 1},
    {.name = "mode -1: cnt[-1] (the byte in front) against table[-1] (row 0, one byte in front)", .s = {LIVE(0x7F)}, .mode = -1, .sel = 0, .tab_off = -1, .tab_val = 0x13, .ninc = 2,
     .inc_off = {-1, 0}, .inc_val = {0x12, 0}, .want = 1},
    {.name = "mode -1, table byte 0x12 = count 0x12: not below", .s = {LIVE(0x7F)}, .mode = -1, .sel = 0, .tab_off = -1, .tab_val = 0x12, .ninc = 2, .inc_off = {-1, 0},
     .inc_val = {0x12, 0}, .want = 0},
};

static void snap(u8 *buf) {
    memcpy(buf, P_800BFB20, POOL_LEN);
    memcpy(buf + POOL_LEN, P_8009856C - CNT_LO, CNT_LEN);
    buf[POOL_LEN + CNT_LEN] = (u8)P_800B5320[0];
    buf[POOL_LEN + CNT_LEN + 1] = (u8)P_800B56D8[0];
}

typedef struct {
    unsigned n_cases, n_live, n_neg, n_over, n_wrap, n_mode6, n_big, n_negsel, n_yes, n_no;
} Counts;
static Counts ct;
static unsigned fx_fail, fails_now;
static int quiet;

#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            fails_now++;                                                                                                                                      \
        if (!quiet)                                                                                                                                           \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)

static void fill_world(void) {
    u32 k;

    for (k = 0; k < POOL_LEN; k++)
        P_800BFB20[k] = 0x5A;
    P_800BFB20[NSLOT * SLOT_LEN + 0] = 1;
    P_800BFB20[NSLOT * SLOT_LEN + 2] = 0x80;
    for (k = 0; k < CNT_LEN; k++)
        (P_8009856C - CNT_LO)[k] = 0x11;
    for (k = 0; k < TAB_LEN; k++)
        (P_800899E0 - TAB_LO)[k] = (u8)(0x30 + k * 5);
    for (k = 0; k < SEL_LEN; k++)
        (P_800B56A7 - SEL_LO)[k] = (u8)(0x55 + k * 3);
}

static void run_one(const Fx *fx, const char *what) {
    static u8 init[IMG_LEN], img_m[IMG_LEN], img_c[IMG_LEN], want[IMG_LEN], sel_before[SEL_LEN], tab_before[TAB_LEN];
    static Stat st;
    s32 mret, ret;
    int ok;

    memcpy(sel_before, P_800B56A7 - SEL_LO, SEL_LEN);
    memcpy(tab_before, P_800899E0 - TAB_LO, TAB_LEN);
    snap(init);
    memset(&st, 0, sizeof(st));
    mret = model(&st);
    snap(img_m);
    /* restore the input: the pool and the selectors never change; the counter window does */
    memcpy(P_8009856C - CNT_LO, init + POOL_LEN, CNT_LEN);
    ret = Actor_test_pool_room();
    snap(img_c);
    ok = ret == mret && memcmp(img_c, img_m, IMG_LEN) == 0;
    if (!ok && !quiet)
        fprintf(stderr, "Actor_test_pool_room %s: result %d model %d, image %s\n", what, (int)ret, (int)mret, memcmp(img_c, img_m, IMG_LEN) == 0 ? "equal" : "differs");
    RK(ok);
    RK(memcmp(P_800B56A7 - SEL_LO, sel_before, SEL_LEN) == 0 && memcmp(P_800899E0 - TAB_LO, tab_before, TAB_LEN) == 0);
    if (fx != NULL) {
        u32 k;

        memcpy(want, init, IMG_LEN);
        for (k = 0; k < 16; k++)
            want[POOL_LEN + CNT_LO + k] = 0; /* the zeroing */
        for (k = 0; k < (u32)fx->ninc; k++)
            want[POOL_LEN + CNT_LO + fx->inc_off[k]] = fx->inc_val[k];
        ok = mret == fx->want && ret == fx->want;
        if (!ok) {
            if (!quiet)
                fprintf(stderr, "Actor_test_pool_room fixture \"%s\": model %d C %d want %d\n", what, (int)mret, (int)ret, fx->want);
            fx_fail++;
        }
        RK(ok);
        ok = quiet ? (!fi_differs(want, img_m, IMG_LEN) && !fi_differs(want, img_c, IMG_LEN))
                   : (!fi_cmp(what, "the model", want, img_m, 0, IMG_LEN) && !fi_cmp(what, "the C", want, img_c, 0, IMG_LEN));
        if (!ok)
            fx_fail++;
        RK(ok);
        RK(fi_control(want, img_c, img_m, IMG_LEN));
    } else {
        ct.n_cases++;
        ct.n_live += st.live_ids > 0;
        ct.n_neg += st.neg > 0;
        ct.n_over += st.ids_over > 0;
        ct.n_wrap += st.wrap > 0;
        ct.n_mode6 += st.mode6 > 0;
        ct.n_big += st.big_a > 0;
        ct.n_negsel += st.neg_a > 0;
        ct.n_yes += st.yes;
        ct.n_no += st.no;
    }
}

static void fx_run(const Fx *x) {
    int i;

    fill_world();
    for (i = 0; i < NSLOT; i++) {
        P_800BFB20[i * SLOT_LEN + 0] = x->s[i].flag;
        P_800BFB20[i * SLOT_LEN + 2] = x->s[i].cls;
    }
    P_800B5320[0] = x->mode;
    P_800B56D8[0] = x->b6d8;
    P_800B56A7[x->mode * 8] = (u8)x->sel;
    P_800899E0[x->tab_off] = x->tab_val;
    if (x->pre_off != 0)
        P_8009856C[x->pre_off] = 0xFF;
    run_one(x, x->name);
}

static void run_case(void) {
    int i;
    s32 mode;
    static const s8 modes[] = {0, 1, 2, 3, 4, 5, 6, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 15, -1, 16, 17, -8};
    char what[32];

    fill_world();
    for (i = 0; i < NSLOT; i++) {
        P_800BFB20[i * SLOT_LEN + 0] = rng() % 3 ? (u8)(1 | (rng() & 0xFE)) : (u8)(rng() & 0xFE);
        P_800BFB20[i * SLOT_LEN + 2] = rng() % 4 ? (u8)(0x80 + rnd(0, 15)) : (u8)rng();
    }
    if (rng() % 8 == 0) { /* a crowded class */
        u8 c = (u8)(0x80 + rnd(0, 15));

        for (i = 0; i < NSLOT; i++)
            if (rng() % 4 != 0) {
                P_800BFB20[i * SLOT_LEN + 0] |= 1;
                P_800BFB20[i * SLOT_LEN + 2] = c;
            }
    }
    mode = modes[rng() % (sizeof(modes) / sizeof(modes[0]))];
    P_800B5320[0] = (s8)mode;
    P_800B56D8[0] = (s8)(rng() % 2 ? rnd(-2, 6) : rnd(-128, 127));
    P_800B56A7[mode * 8] = (u8)(rng() % 2 ? rnd(-2, 6) : rnd(-128, 127));
    for (i = -3; i < 4; i++) { /* the table rows around the cells it may read */
        s32 idx = i * 16 + mode;

        P_800899E0[idx] = (u8)(rng() % 3 ? rnd(0, 6) : (s32)(rng() & 0xFF));
    }
    for (i = 0; i < 16; i++)
        if (rng() % 4 == 0)
            P_8009856C[i] = (u8)rng(); /* stale counters: zeroed first */
    if (rng() % 8 == 0) { /* a live negative id whose counter byte (not zeroed) sits at 0xFF: it wraps */
        i = (int)(rng() % NSLOT);
        P_800BFB20[i * SLOT_LEN + 0] |= 1;
        P_800BFB20[i * SLOT_LEN + 2] = (u8)rnd(0, 0x7F);
        P_8009856C[(s32)P_800BFB20[i * SLOT_LEN + 2] - 0x80] = 0xFF;
    }
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, what);
}

/* the model-only control: every fixture row through the actual row runner with each deliberately wrong model (the production C and the literal row unchanged) must be
 * rejected by at least one row: 1 any nonzero flag counts, 2 id 0x10 counts, 3 the clamp at 5, 4 mode 6 reads the selector, 5 the compare is <= */
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= 5; w++) {
        unsigned rejected = 0;

        for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++) {
            unsigned before = fails_now, fx_before = fx_fail;

            model_wrong = w;
            quiet = 1;
            fx_run(&fixtures[i]);
            quiet = 0;
            model_wrong = 0;
            rejected += fails_now > before;
            fails_now = before;
            fx_fail = fx_before;
        }
        if (rejected < 1) fprintf(stderr, "model control %d rejected %u\n", w, rejected);
        FT_CHECK(rejected >= 1);
    }
}

void functest_Actor_test_pool_room(void) {
    int i;
    static u8 save_pool[POOL_LEN], save_cnt[CNT_LEN], save_sel[SEL_LEN], save_tab[TAB_LEN];
    s8 save_mode = P_800B5320[0], save_b6d8 = P_800B56D8[0];

    memcpy(save_pool, P_800BFB20, POOL_LEN);
    memcpy(save_cnt, P_8009856C - CNT_LO, CNT_LEN);
    memcpy(save_sel, P_800B56A7 - SEL_LO, SEL_LEN);
    memcpy(save_tab, P_800899E0 - TAB_LO, TAB_LEN);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    ct.n_cases = 0;
    for (i = 0; i < 20000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80037440 counts: cases %u live %u neg %u over %u wrap %u mode6 %u big %u negsel %u yes %u no %u\n", ct.n_cases, ct.n_live, ct.n_neg, ct.n_over, ct.n_wrap,
                ct.n_mode6, ct.n_big, ct.n_negsel, ct.n_yes, ct.n_no);
    FT_CHECK(ct.n_wrap > 100);
    FT_CHECK(ct.n_live > 10000 && ct.n_neg > 500 && ct.n_over > 500 && ct.n_mode6 > 1000 && ct.n_big > 1000 && ct.n_negsel > 1000 && ct.n_yes > 3000 && ct.n_no > 3000);
    memcpy(P_800BFB20, save_pool, POOL_LEN);
    memcpy(P_8009856C - CNT_LO, save_cnt, CNT_LEN);
    memcpy(P_800B56A7 - SEL_LO, save_sel, SEL_LEN);
    memcpy(P_800899E0 - TAB_LO, save_tab, TAB_LEN);
    P_800B5320[0] = save_mode;
    P_800B56D8[0] = save_b6d8;
}
