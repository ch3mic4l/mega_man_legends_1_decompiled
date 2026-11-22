/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Weapon_dispatch_attack_request` (src/main/game_8003BE40.c): the request dispatcher over Weapon_apply_attack_selection. The asm (Weapon_dispatch_attack_request.s of the matching build's
 * split; a2 and a1 are halfwords, a3 is tested by its low halfword) is: a2 == 0: Weapon_apply_attack_selection(rec, (s16)(a1 + 1)), answer 1; a2 == 1: when the low halfword of a3 is nonzero
 * Weapon_apply_attack_selection(rec, (s16)a1) and answer 1, else the byte +9 and the halfword +0xA = 0 and answer 0; a2 == 2: when the low halfword of a3 is nonzero Weapon_apply_attack_selection(rec, (s16)a1)
 * and answer 1, else answer 0 (no store); any other a2 (as a signed halfword): answer 1 and no call.
 *
 * Two independent expectations: (1) the literal rows `fixtures`: the complete 0x180-byte image of the record (the initial pattern plus only the changes below, every other byte
 * unchanged), the changes of Weapon_apply_attack_selection taken from `ch_want_e9c` (the literal table pinned by Weapon_apply_attack_selection.c); (2) `model()`, the asm's code over the same bytes with the real
 * Weapon_apply_attack_selection behind it, run before the C. For every row model == literal == C, plus the collateral-store control and the model-only controls (each of 5 deliberately wrong
 * models must be rejected by the actual row runner). Random: seeded, a1 in -3..12 and the halfword edges (0x7FFF, 0xFFFF, 0x10000, 0x10001, 0xFFFF8000), a2 in -2..5 and the
 * halfword edges, a3 with the low halfword zero or not and the high halfword nonzero; every request path and both a3 states are asserted to be hit. */
#include "chain.h"

s32 Weapon_dispatch_attack_request(u8 *rec, s32 a1, s16 a2, s32 a3);
void Weapon_apply_attack_selection(u8 *rec, s16 sel);

static int model_wrong;
typedef struct {
    int req[4], z, nz, called;
} Stat;

static s32 model(u8 *r, s32 a1, s16 a2, s32 a3, Stat *st) {
    s32 q = a2;

    if (model_wrong == 5 && q == 3)
        q = 0;
    if (q == 1) {
        st->req[1]++;
        if ((model_wrong == 1 ? a3 : (a3 & 0xFFFF)) != 0) {
            st->nz++;
            st->called++;
            Weapon_apply_attack_selection(r, (s16)a1);
            return 1;
        }
        st->z++;
        /* PS1-layout: action +9 and phase +0xA. */
        r[9] = 0;
        wr16(r, 0xA, 0);
        return 0;
    }
    if (q == 0) {
        st->req[0]++;
        st->called++;
        Weapon_apply_attack_selection(r, (s16)(model_wrong == 2 ? a1 : a1 + 1));
        return 1;
    }
    if (q == 2) {
        st->req[2]++;
        if ((a3 & 0xFFFF) != 0) {
            st->nz++;
            st->called++;
            Weapon_apply_attack_selection(r, (s16)a1);
            return 1;
        }
        st->z++;
        if (model_wrong == 3)
            r[9] = 0; /* PS1-layout: action byte. */
        return model_wrong == 4 ? 1 : 0;
    }
    st->req[3]++;
    return 1;
}

typedef struct {
    const char *name;
    s32 a1;
    s16 a2;
    s32 a3;
    u8 mode, r112, ac, ad, r104;
    s32 sel;     /* the selector Weapon_apply_attack_selection must get, or -1000 = no call */
    int clr_mode; /* the request 1 refusal: +9 and the halfword +0xA cleared */
    s32 want;
} Fx;

static const Fx fixtures[] = {
    {.name = "req 0, a1 0: selector 1 (0x82 only)", .a1 = 0, .a2 = 0, .a3 = 0, .mode = 2, .sel = 1, .want = 1},
    {.name = "req 0, a1 -1: selector 0 (0x86 only)", .a1 = -1, .a2 = 0, .a3 = 0, .mode = 2, .sel = 0, .want = 1},
    {.name = "req 0, a1 2: selector 3", .a1 = 2, .a2 = 0, .a3 = 7, .mode = 2, .sel = 3, .want = 1},
    {.name = "req 0, a1 3: selector 4 with mode 2, +0x112 0", .a1 = 3, .a2 = 0, .a3 = 0, .mode = 2, .r112 = 0, .ac = 5, .ad = 5, .sel = 4, .want = 1},
    {.name = "req 0, a1 4: selector 5, restart (AC == AD, 0x82 has no bit 2)", .a1 = 4, .a2 = 0, .a3 = 0, .mode = 8, .r112 = 1, .ac = 5, .ad = 5, .sel = 5, .want = 1},
    {.name = "req 0, a1 4: selector 5, AC != AD", .a1 = 4, .a2 = 0, .a3 = 0, .mode = 8, .r112 = 1, .ac = 5, .ad = 6, .sel = 5, .want = 1},
    {.name = "req 0, a1 5: selector 6 (0x45, 0x40 in mode 3)", .a1 = 5, .a2 = 0, .a3 = 0, .mode = 3, .r112 = 3, .ac = 5, .ad = 5, .sel = 6, .want = 1},
    {.name = "req 0, a1 6: selector 7 (restart, mode 8 +0x112 3: 0x42)", .a1 = 6, .a2 = 0, .a3 = 0, .mode = 8, .r112 = 3, .ac = 5, .ad = 5, .sel = 7, .want = 1},
    {.name = "req 0, a1 7: selector 8 (the tail only)", .a1 = 7, .a2 = 0, .a3 = 0, .mode = 2, .ac = 9, .ad = 9, .r104 = 1, .sel = 8, .want = 1},
    {.name = "req 0, a1 0x7FFF: selector -32768", .a1 = 0x7FFF, .a2 = 0, .a3 = 0, .mode = 2, .ac = 9, .ad = 9, .r104 = 1, .sel = -32768, .want = 1},
    {.name = "req 0, a1 0xFFFF (-1 as s32 is not it: 65535 + 1 = 0x10000 -> selector 0)", .a1 = 0xFFFF, .a2 = 0, .a3 = 0, .mode = 2, .sel = 0, .want = 1},
    {.name = "req 0, a1 -1 as a 32-bit value 0xFFFFFFFF: + 1 = 0 -> selector 0", .a1 = (s32)0xFFFFFFFF, .a2 = 0, .a3 = 0, .mode = 2, .sel = 0, .want = 1},
    {.name = "req 0, a1 0x10000: + 1 -> selector 1", .a1 = 0x10000, .a2 = 0, .a3 = 0, .mode = 2, .sel = 1, .want = 1},
    {.name = "req 1, a3 5, a1 3: selector 3", .a1 = 3, .a2 = 1, .a3 = 5, .mode = 2, .sel = 3, .want = 1},
    {.name = "req 1, a3 5, a1 4: selector 4", .a1 = 4, .a2 = 1, .a3 = 5, .mode = 2, .r112 = 0, .ac = 1, .ad = 1, .sel = 4, .want = 1},
    {.name = "req 1, a3 0x10000 (the low halfword is 0): refused: +9 and +0xA cleared", .a1 = 4, .a2 = 1, .a3 = 0x10000, .mode = 2, .sel = -1000, .clr_mode = 1, .want = 0},
    {.name = "req 1, a3 0: refused", .a1 = 4, .a2 = 1, .a3 = 0, .mode = 7, .sel = -1000, .clr_mode = 1, .want = 0},
    {.name = "req 1, a3 0xFFFF: runs (low halfword nonzero)", .a1 = 6, .a2 = 1, .a3 = 0xFFFF, .mode = 2, .ac = 3, .ad = 3, .sel = 6, .want = 1},
    {.name = "req 1, a3 0x80000001: runs", .a1 = 7, .a2 = 1, .a3 = -0x7FFFFFFF /* 0x80000001 */, .mode = 2, .ac = 3, .ad = 3, .sel = 7, .want = 1},
    {.name = "req 2, a3 5, a1 2: selector 2", .a1 = 2, .a2 = 2, .a3 = 5, .mode = 2, .sel = 2, .want = 1},
    {.name = "req 2, a3 5, a1 5: selector 5", .a1 = 5, .a2 = 2, .a3 = 5, .mode = 8, .r112 = 3, .ac = 3, .ad = 3, .sel = 5, .want = 1},
    {.name = "req 2, a3 0: refused, no store (+9 stays)", .a1 = 2, .a2 = 2, .a3 = 0, .mode = 7, .sel = -1000, .want = 0},
    {.name = "req 2, a3 0x20000: refused", .a1 = 2, .a2 = 2, .a3 = 0x20000, .mode = 7, .sel = -1000, .want = 0},
    {.name = "req 3: answers 1, no call", .a1 = 2, .a2 = 3, .a3 = 5, .mode = 7, .sel = -1000, .want = 1},
    {.name = "req 4: 1", .a1 = 2, .a2 = 4, .a3 = 0, .mode = 7, .sel = -1000, .want = 1},
    {.name = "req 6: 1", .a1 = 2, .a2 = 6, .a3 = 0, .mode = 7, .sel = -1000, .want = 1},
    {.name = "req -1: 1", .a1 = 2, .a2 = -1, .a3 = 0, .mode = 7, .sel = -1000, .want = 1},
    {.name = "req 0x7FFF: 1", .a1 = 2, .a2 = 0x7FFF, .a3 = 0, .mode = 7, .sel = -1000, .want = 1},
    {.name = "req -32768: 1", .a1 = 2, .a2 = -32768, .a3 = 0, .mode = 7, .sel = -1000, .want = 1},
};

static unsigned fx_fail;

typedef struct {
    unsigned n, req[4], z, nz, called;
} Counts;
static Counts ct;

static void run_one(const Fx *x, s32 a1, s16 a2, s32 a3, const char *what) {
    static u8 init[CH_LEN], img_m[CH_LEN], img_c[CH_LEN], want[CH_LEN];
    static Stat st;
    s32 rm, rc;

    memcpy(init, rec_at(0), CH_LEN);
    memset(&st, 0, sizeof(st));
    rm = model(rec_at(0), a1, a2, a3, &st);
    memcpy(img_m, rec_at(0), CH_LEN);
    memcpy(rec_at(0), init, CH_LEN);
    rc = Weapon_dispatch_attack_request(rec_at(0), a1, a2, a3);
    memcpy(img_c, rec_at(0), CH_LEN);
    RK(rm == rc);
    RK(memcmp(img_m, img_c, CH_LEN) == 0);
    if (x != NULL) {
        int ok;

        memcpy(want, init, CH_LEN);
        if (x->clr_mode) {
            want[9] = 0;
            want[0xA] = want[0xB] = 0;
        }
        if (x->sel != -1000)
            ch_want_e9c(want, x->sel);
        ok = rc == x->want && rm == x->want;
        if (!ok) {
            if (!chain_quiet)
                fprintf(stderr, "%s: result C %d model %d want %d\n", what, (int)rc, (int)rm, (int)x->want);
            fx_fail++;
        }
        RK(ok);
        ok = chain_quiet ? (!fi_differs(want, img_m, CH_LEN) && !fi_differs(want, img_c, CH_LEN))
                         : (!fi_cmp(what, "the model", want, img_m, 0, CH_LEN) && !fi_cmp(what, "the C", want, img_c, 0, CH_LEN));
        if (!ok)
            fx_fail++;
        RK(ok);
        RK(fi_control(want, img_c, img_m, CH_LEN));
    } else {
        int k;

        ct.n++;
        for (k = 0; k < 4; k++)
            ct.req[k] += st.req[k] > 0;
        ct.z += st.z > 0;
        ct.nz += st.nz > 0;
        ct.called += st.called > 0;
    }
}

static void fill_for(const Fx *x) {
    u8 *r;

    ch_fill();
    r = rec_at(0);
    /* PS1-layout: fixture bytes at +9, +0x112, +0xAC, +0xAD and +0x104. */
    r[9] = x->mode;
    r[0x112] = x->r112;
    r[0xAC] = x->ac ? x->ac : r[0xAC];
    r[0xAD] = x->ac ? x->ad : r[0xAD];
    if (x->r104)
        r[0x104] = x->r104;
}

static void fx_run(const Fx *x) {
    fill_for(x);
    run_one(x, x->a1, x->a2, x->a3, x->name);
}

static void run_case(void) {
    static const s32 a1s[] = {0, 1, 2, 3, 4, 5, 6, 7, -1, -2, -3, 8, 12, 0x7FFF, 0xFFFF, 0x10000, 0x10001, (s32)0xFFFF8000, (s32)0xFFFFFFFF};
    static const s16 a2s[] = {0, 1, 2, 3, 4, 5, 6, -1, -2, 0x7FFF, -32768, 1, 2, 0, 1, 2};
    u8 *r;
    s32 a3;
    char what[32];

    ch_fill();
    r = rec_at(0);
    /* PS1-layout: vary actor bytes at +9, +0x112, +0xAC, +0xAD, +0x174 and +0x104. */
    r[9] = (u8)rnd(0, 12);
    r[0x112] = (u8)rnd(-3, 4);
    r[0xAC] = (u8)rng();
    r[0xAD] = rng() % 2 ? r[0xAC] : (u8)rng();
    r[0x174] = (u8)rng();
    r[0x104] = (u8)rnd(0, 0x20);
    switch (rng() % 4) {
    case 0: a3 = 0; break;
    case 1: a3 = (s32)(rng() << 16); break;
    case 2: a3 = (s32)(rng() & 0xFFFF) | 1; break;
    default: a3 = (s32)rng(); break;
    }
    snprintf(what, sizeof(what), "random case %u", ct.n);
    run_one(NULL, a1s[rng() % (sizeof(a1s) / sizeof(a1s[0]))], a2s[rng() % (sizeof(a2s) / sizeof(a2s[0]))], a3, what);
}

/* the model-only control: each wrong model must be rejected by at least one row of the actual row runner: 1 a3 tested whole (not the low halfword), 2 request 0 forgets the + 1,
 * 3 request 2's refusal also clears +9, 4 request 2's refusal answers 1, 5 request 3 behaves as 0 */
static void model_controls(void) {
    int w, i;

    for (w = 1; w <= 5; w++) {
        unsigned rejected = 0;

        for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++) {
            unsigned before = chain_fails, fx_before = fx_fail;

            model_wrong = w;
            chain_quiet = 1;
            fx_run(&fixtures[i]);
            chain_quiet = 0;
            model_wrong = 0;
            rejected += chain_fails > before;
            chain_fails = before;
            fx_fail = fx_before;
        }
        if (rejected < 1)
            fprintf(stderr, "model control %d rejected %u\n", w, rejected);
        FT_CHECK(rejected >= 1);
    }
}

void functest_Weapon_dispatch_attack_request(void) {
    int i;
    static u8 saved[CH_LEN];

    memcpy(saved, rec_at(0), CH_LEN);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    memset(&ct, 0, sizeof(ct));
    for (i = 0; i < 20000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80040E00 counts: cases %u req %u %u %u %u refused %u run %u called %u\n", ct.n, ct.req[0], ct.req[1], ct.req[2], ct.req[3], ct.z, ct.nz, ct.called);
    for (i = 0; i < 4; i++)
        FT_CHECK(ct.req[i] > 1000);
    FT_CHECK(ct.z > 1000 && ct.nz > 1000 && ct.called > 5000);
    memcpy(rec_at(0), saved, CH_LEN);
}
