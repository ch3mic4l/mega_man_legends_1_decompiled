/* Equivalence test of the FAKEMATCH(frame-pad) `Start_weapon_charge_draw` (FUNCTIONAL until m7-mainpromo5) (src/main/game_8005ECE0.c): the status strip's two-number draw. Expectation read from the original asm
 * (Start_weapon_charge_draw.s of the matching build's split), instruction by instruction:
 *
 *   - start = the word at scratchpad +0x70 (a PS1 address); cell = the signed halfword at Player_weapon_charge + n * 8; val = Weapon_get_slot_max_charge(&Player_work, n);
 *   - nothing else happens when val (signed) is not under 0x7FFF;
 *   - otherwise, with M = 0xFFFFFF: word +4 of start = 0xE100000C, word +8 = 0, word +0 = 0x02000000 | ((start + 0x14) & M); at start + 0x14 a sprite:
 *     word +0 = 0x04000000 | ((start + 0x28) & M), +4 = 0x64808080, +8 = 0x8C00D1, +0xC = 0x3E82F040, +0x10 = 0x80006;
 *   - Start_pair_digits_draw(start + 0x28, 0x8C00B4, cell, 4) gives r1, Start_pair_digits_draw(r1, 0x8C00D8, val, 4) gives r2;
 *   - then with d = the word D_80098934: the word at r2 - 0x14 becomes (old & 0xFF000000) | (word at d + 0x78 & M); the word at d + 0x78 becomes (old & 0xFF000000) | (start & M);
 *     the scratchpad word at +0x70 becomes r2.
 *
 * The two callees are stand-ins (the --wrap hook): Weapon_get_slot_max_charge answers a given value, Start_pair_digits_draw answers its prim plus a given step and writes nothing; both log their arguments. The model
 * `model()` is the asm's own order and numbers; it does not call the C. Every case compares the complete RAM and scratchpad images of the C with the model's, and runs the far-store controls;
 * the flawed models (each one asm instruction wrong) must differ from the C on at least three runs each. One literal row has every word spelled out. */
#include "functest.h"

#include "fullmem.h"
#include "common.h"
#include "gamehelpers.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Start_weapon_charge_draw(s32 n);

#define M 0x00FFFFFFu
#define BUF 0x00140000u /* the primitive chain's start (RAM offset) */
#define DB 0x00150000u  /* the display buffer */
#define OT (DB + 0x78u)
#define TBL 0x000B56AAu /* Player_weapon_charge */
#define D_PTR 0x00098934u
#define SCR_PTR 0x70u
#define PS1A(off) ((u32)PS1_KSEG0_BASE | (off))
#define OFF(a) ((a) & 0x1FFFFFu)

typedef enum { F_NONE, F_UGUARD, F_LE, F_CELL_U16, F_NOHI_TAG, F_NOHI_OT, F_NOWB, F_LEN3, F_SWAP, F_NOMASK, F_NFLAW } Flaw;

typedef struct {
    unsigned n_hook;     /* calls of Start_pair_digits_draw */
    unsigned n_val;      /* calls of Weapon_get_slot_max_charge */
    long long a[2], b[2], c[2];
    long long val_arg0, val_arg1;
} Log;

static u32 rng_state = 0x62118u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
static u32 rd32(u32 off) {
    u32 v;
    memcpy(&v, ps1ram + off, 4);
    return v;
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}

static FmImg im_base, im_entry, im_want, im_got, im_got2;
static Log got_log;
static s32 hook_val;
static u32 hook_step[2];

static long long hook(int kind, long long a, long long b, long long c) {
    if (kind == FTG_37604) {
        got_log.n_val++;
        got_log.val_arg0 = a;
        got_log.val_arg1 = b;
        return hook_val;
    }
    if (kind == FTG_6227C) {
        unsigned i = got_log.n_hook++;

        if (i < 2) {
            got_log.a[i] = a;
            got_log.b[i] = b;
            got_log.c[i] = c;
            return (long long)((u32)a + hook_step[i]);
        }
        return 0;
    }
    return 0;
}

/* the asm, in its order; the flawed ones change one thing */
static void model(Flaw f, s32 n, s32 val, Log *lg) {
    u32 start;
    s32 cell;
    int take;
    u32 t0, s, r1, r2, d, x;

    memcpy(&start, g_scratch + SCR_PTR, 4);
    {
        s16 h;

        memcpy(&h, ps1ram + TBL + (u32)n * 8u, 2);
        cell = f == F_CELL_U16 ? (s32)(u16)h : (s32)h;
    }
    memset(lg, 0, sizeof(*lg));
    lg->n_val = 1;
    lg->val_arg0 = (long long)(intptr_t)(ps1ram + 0xB51B0u);
    lg->val_arg1 = n;
    take = f == F_UGUARD ? (u32)val < 0x7FFFu : f == F_LE ? val <= 0x7FFF : val < 0x7FFF;
    if (!take)
        return;
    s = OFF(start);
    t0 = start + 0x14;
    wr32(s + 4, 0xE100000Cu);
    wr32(s + 0, 0x02000000u);
    wr32(s + 0, (f == F_NOMASK ? t0 : (t0 & M)) | 0x02000000u);
    wr32(s + 8, 0);
    wr32(OFF(t0) + 0, ((t0 + 0x14) & M) | (f == F_LEN3 ? 0x03000000u : 0x04000000u));
    wr32(OFF(t0) + 4, 0x64808080u);
    wr32(OFF(t0) + 8, 0x008C00D1u);
    wr32(OFF(t0) + 0x10, 0x00080006u);
    wr32(OFF(t0) + 0xC, 0x3E82F040u);
    lg->n_hook = 2;
    lg->a[0] = t0 + 0x14;
    lg->b[0] = 0x8C00B4;
    lg->c[0] = (long long)(((unsigned long long)(u32)(f == F_SWAP ? val : cell) << 32) | 4u);
    r1 = (u32)lg->a[0] + hook_step[0];
    lg->a[1] = r1;
    lg->b[1] = 0x8C00D8;
    lg->c[1] = (long long)(((unsigned long long)(u32)(f == F_SWAP ? cell : val) << 32) | 4u);
    r2 = r1 + hook_step[1];
    memcpy(&d, ps1ram + D_PTR, 4);
    x = rd32(OFF(r2) - 0x14);
    wr32(OFF(r2) - 0x14, (f == F_NOHI_TAG ? 0 : (x & 0xFF000000u)) | (rd32(OFF(d) + 0x78) & M));
    x = rd32(OFF(d) + 0x78);
    wr32(OFF(d) + 0x78, (f == F_NOHI_OT ? 0 : (x & 0xFF000000u)) | (start & M));
    if (f != F_NOWB)
        memcpy(g_scratch + SCR_PTR, &r2, 4);
}

static unsigned n_calls, n_bad, n_far, n_far_ok, n_taken;
static unsigned rej[F_NFLAW], runs[F_NFLAW];

/* a small window around everything the function touches (for the flawed models) */
typedef struct {
    u8 buf[0x200];
    u8 ot[0x10];
    u8 scr[0x100];
} Win;
static void win_save(Win *w) {
    memcpy(w->buf, ps1ram + BUF, sizeof(w->buf));
    memcpy(w->ot, ps1ram + OT, sizeof(w->ot));
    memcpy(w->scr, g_scratch, sizeof(w->scr));
}

static void setup(u32 start_off, s32 n, s16 cell) {
    u32 v;

    wr32(D_PTR, PS1A(DB));
    v = PS1A(start_off);
    memcpy(g_scratch + SCR_PTR, &v, 4);
    memcpy(ps1ram + TBL + (u32)n * 8u, &cell, 2);
}

static int log_eq(const Log *a, const Log *b) {
    return a->n_hook == b->n_hook && a->n_val == b->n_val && a->val_arg0 == b->val_arg0 && a->val_arg1 == b->val_arg1 &&
           (a->n_hook < 1 || (a->a[0] == b->a[0] && a->b[0] == b->b[0] && a->c[0] == b->c[0])) &&
           (a->n_hook < 2 || (a->a[1] == b->a[1] && a->b[1] == b->b[1] && a->c[1] == b->c[1]));
}

static void run_case(u32 start_off, s32 n, s16 cell, s32 val, u32 st0, u32 st1, const char *row) {
    Log want_log;
    Win got_w, w2;
    int f, ok = 1;

    fm_load(&im_base);
    setup(start_off, n, cell);
    fm_save(&im_entry);

    hook_val = val;
    hook_step[0] = st0;
    hook_step[1] = st1;
    memset(&got_log, 0, sizeof(got_log));
    ft_gen_hook = hook;
    Start_weapon_charge_draw(n);
    ft_gen_hook = NULL;
    n_calls++;
    fm_save(&im_got);
    win_save(&got_w);

    /* the model on the entry image */
    fm_load(&im_entry);
    model(F_NONE, n, val, &want_log);
    fm_save(&im_want);
    n_taken += want_log.n_hook == 2;
    if (!log_eq(&want_log, &got_log)) {
        fprintf(stderr, "Start_weapon_charge_draw(%s n %d val %d): callee log differs (hooks %u want %u)\n", row, n, val, got_log.n_hook, want_log.n_hook);
        ok = 0;
    }
    if (fm_cmp(row, "the C", &im_want, &im_got) != 0)
        ok = 0;
    fm_copy(&im_got2, &im_got);
    n_far_ok += (unsigned)fm_far_controls(&im_want, &im_got, &im_got2, &n_far);
    if (!ok)
        n_bad++;
    FT_CHECK(ok);

    for (f = 1; f < F_NFLAW; f++) {
        Log l2;

        fm_load(&im_entry);
        model((Flaw)f, n, val, &l2);
        win_save(&w2);
        runs[f]++;
        if (memcmp(&w2, &got_w, sizeof(w2)) != 0 || !log_eq(&l2, &got_log))
            rej[f]++;
    }
}

void functest_Start_weapon_charge_draw(void) {
    static const s32 vals[] = {0, 1, 0x77, 0x7FFE, 0x7FFF, 0x8000, 0x10000, 0x7FFFFFFF, -1, -0x7FFF, (s32)0x80000000, (s32)0xFFFF8000, 5, 99};
    static const s16 cells[] = {0, 1, 0x1234, 0x7FFF, -1, -0x8000, 0x4000, -0x1234, 8, 100};
    unsigned i;
    u32 *w;

    fm_pattern();
    fm_save(&im_base);

    /* the literal row: every word spelled out from the asm's numbers */
    fm_load(&im_base);
    setup(BUF, 3, 0x1234);
    wr32(0x140078u, 0x09111111u);
    wr32(OT, 0x05222222u);
    fm_save(&im_entry);
    hook_val = 0x77;
    hook_step[0] = 0x28;
    hook_step[1] = 0x3C;
    memset(&got_log, 0, sizeof(got_log));
    ft_gen_hook = hook;
    Start_weapon_charge_draw(3);
    ft_gen_hook = NULL;
    w = (u32 *)(ps1ram + BUF);
    FT_CHECK(w[0] == 0x02140014u && w[1] == 0xE100000Cu && w[2] == 0);
    w = (u32 *)(ps1ram + BUF + 0x14);
    FT_CHECK(w[0] == 0x04140028u && w[1] == 0x64808080u && w[2] == 0x008C00D1u && w[3] == 0x3E82F040u && w[4] == 0x00080006u);
    FT_CHECK(rd32(0x140078u) == 0x09222222u && rd32(OT) == 0x05140000u);
    {
        u32 v;

        memcpy(&v, g_scratch + SCR_PTR, 4);
        FT_CHECK(v == 0x8014008Cu);
    }
    FT_CHECK(got_log.n_val == 1 && got_log.n_hook == 2 && got_log.val_arg0 == (long long)(intptr_t)(ps1ram + 0xB51B0u) && got_log.val_arg1 == 3);
    FT_CHECK(got_log.a[0] == 0x80140028 && got_log.b[0] == 0x8C00B4 && got_log.c[0] == (long long)(0x1234ULL << 32 | 4));
    FT_CHECK(got_log.a[1] == 0x80140050 && got_log.b[1] == 0x8C00D8 && got_log.c[1] == (long long)(0x77ULL << 32 | 4));
    {
        Log l;

        fm_load(&im_entry);
        model(F_NONE, 3, 0x77, &l);
        FT_CHECK(rd32(BUF) == 0x02140014u && rd32(0x140078u) == 0x09222222u && rd32(OT) == 0x05140000u); /* the model against the spelled-out row */
    }

    /* the guard's boundary, every cell sign, a few start addresses */
    for (i = 0; i < sizeof(vals) / sizeof(vals[0]); i++) {
        unsigned j;

        for (j = 0; j < sizeof(cells) / sizeof(cells[0]); j++)
            run_case(BUF + 4 * (rng() % 0x40u), (s32)(rng() % 0x40u), cells[j], vals[i], 0x14 + 4 * (rng() % 8u), 0x14 + 4 * (rng() % 8u), "row");
    }
    /* random */
    for (i = 0; i < 400; i++) {
        s32 val = (i & 1) ? (s32)rng() : (s32)(rng() % 0x8010u) - 8;

        run_case(BUF + 4 * (rng() % 0x80u), (s32)(rng() % 0x100u), (s16)rng(), val, 0x14 + 4 * (rng() % 0x20u), 0x14 + 4 * (rng() % 0x20u), "rand");
    }
    FT_CHECK(n_bad == 0);
    FT_CHECK(n_far == 2 * n_calls && n_far_ok == n_far);
    FT_CHECK(n_taken > 200 && n_taken < n_calls); /* both branches of the guard are run */

    for (i = 1; i < F_NFLAW; i++) {
        if (rej[i] < 3) {
            fprintf(stderr, "Start_weapon_charge_draw: flawed model %u rejected only %u of %u times\n", i, rej[i], runs[i]);
            FT_CHECK(0);
        } else {
            FT_CHECK(1);
        }
        if (getenv("FT_COUNTS"))
            fprintf(stderr, "  flaw %2u rejected %u/%u\n", i, rej[i], runs[i]);
    }
    if (getenv("FT_COUNTS"))
        fprintf(stderr, "Start_weapon_charge_draw: %u calls (%u draw), %u far-store controls\n", n_calls, n_taken, n_far);
}
