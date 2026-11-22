/* DATA-OK: test fixtures, not game data. The hex literals are record offsets and expected byte values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Weapon_apply_attack_selection` (src/main/game_8003BE40.c): the state change of an actor record by a selector. The asm is read from Weapon_apply_attack_selection.s
 * of the matching build's split (its jump table has eight entries; the selector is a halfword, compared as an unsigned 32-bit value against 8):
 *
 *   - selector 0..3: the byte +0x174 = 0x86 / 0x82 / 0x45 / 0x41, then return (nothing else);
 *   - selector 4 / 5: +0x174 = 0x86 / 0x82 (stored before the call), +0x104 = Weapon_select_normal_attack_animation(rec), then the common tail;
 *   - selector 6 / 7: +0x174 = 0x45 / 0x41, +0x104 = Weapon_select_special_attack_animation(rec), then the tail;
 *   - any other selector (8.., negative): the tail only;
 *   - the tail: the halfword +0x178 = 0, the bytes +0x105 and +0x100 = 0; then, when bit 2 of the byte +0x174 (as it now is) is clear and the bytes +0xAC and +0xAD are equal,
 *     Actor_anim_request(rec, the byte +0x104, 0, 1) (force: +0xAD = 0xFF first and it stays so, the animation +0xAC = the byte, the phase +0xA4 = 0: by hand, 0xFF is neither 1 nor
 *     0xC so no conversion applies).
 *
 * Two independent expectations: (1) the truth table `fixtures`: the complete literal image of the record's 0x180 bytes (the initial snapshot plus only the stores above,
 * every other byte unchanged) with the animation numbers of Weapon_select_normal_attack_animation (modes 2 and 8: byte +0x112 0 -> 0x61, 1 -> 0x63, 3 -> 0x62, else 0x60; every other mode 0x60)
 * and Weapon_select_special_attack_animation (the same with 0x41 / 0x43 / 0x42 / 0x40) written out by hand; (2) `model()`, the asm's code over the same bytes, calling the same real callees, run on the
 * same input before the C. For every row model == literal == C. The collateral-store control (`fi_control`) and the model-only control (each of several deliberately wrong
 * models must be rejected by the actual row runner). Random cases (seeded): selector in -3..12 and the halfword extremes, mode 0..12, byte +0x112 -3..4, +0xAC / +0xAD equal
 * half of the time, +0x174 random (bit 2 both ways), +0x104 random (animation 1 and 0xC among them). Nothing is unreachable here. */
#include "chain.h"
#include "actorhelpers.h"

s32 Weapon_select_special_attack_animation(u8 *rec);
void Actor_anim_request(void *rec, u8 anim, s16 phase, u8 force);
void Weapon_apply_attack_selection(u8 *rec, s16 sel);

static int model_wrong;
typedef struct {
    int sel_hit[8], dflt, called, clear_only;
} Stat;

static void model(u8 *r, s16 a1, Stat *st) {
    s32 sel = a1; /* sll/sra: the signed halfword */
    u32 c;

    if ((u32)sel >= (model_wrong == 1 ? 9u : 8u)) {
        st->dflt++;
        goto tail;
    }
    if (sel < 8) { /* the wrong model 1 sends the selector 8 here too (the compare is 9): it has no counter */
        st->sel_hit[sel]++;
    }
    switch (sel) {
        /* PS1-layout: selectors set attack state +0x174 and can set animation choice +0x104. */
    case 0:
        r[0x174] = 0x86;
        return;
    case 1:
        r[0x174] = 0x82;
        return;
    case 2:
        r[0x174] = 0x45;
        return;
    case 3:
        r[0x174] = 0x41;
        return;
    case 4:
        r[0x174] = 0x86;
        r[0x104] = (u8)Weapon_select_normal_attack_animation(r);
        break;
    case 5:
        r[0x174] = model_wrong == 4 ? 0x86 : 0x82;
        r[0x104] = (u8)(model_wrong == 5 ? Weapon_select_special_attack_animation(r) : Weapon_select_normal_attack_animation(r));
        break;
    case 6:
        r[0x174] = 0x45;
        r[0x104] = (u8)Weapon_select_special_attack_animation(r);
        break;
    default:
        r[0x174] = 0x41;
        r[0x104] = (u8)Weapon_select_special_attack_animation(r);
        break;
    }
tail:
    /* PS1-layout: clear +0x178/+0x105/+0x100, then check attack state +0x174 and animation +0xAC/+0xAD. */
    wr16(r, 0x178, 0);
    r[0x105] = 0;
    r[0x100] = 0;
    c = r[0x174] & 4;
    if (model_wrong == 2 ? c == 0 : c != 0)
        return;
    if (model_wrong != 3 && r[0xAC] != r[0xAD]) {
        st->clear_only++;
        return;
    }
    st->called++;
    Actor_anim_request(r, r[0x104], 0, 1); /* PS1-layout */
}

typedef struct {
    const char *name;
    s16 sel;
    u8 mode, r112, ac, ad, r174, r104;
    int store174;           /* the selector 0..7 stores +0x174 */
    u8 w174;                /* ... this value */
    int store104;           /* the selector 4..7 stores +0x104 */
    u8 w104;                /* ... this value (hand-derived from the mode and +0x112) */
    int tail;               /* the tail runs (not selectors 0..3) */
    int call;               /* the animation start runs: the tail, bit 2 of the final +0x174 clear, +0xAC == +0xAD */
} Fx;

/* +0x104's animation number for the selectors 4/5 (Weapon_select_normal_attack_animation): 0x61/0x63/0x62 for modes 2 and 8 with +0x112 = 0/1/3, else 0x60 */
#define C0(m, v) (((m) == 2 || (m) == 8) ? ((v) == 0 ? 0x61 : (v) == 1 ? 0x63 : (v) == 3 ? 0x62 : 0x60) : 0x60)
/* and for 6/7 (Weapon_select_special_attack_animation): 0x41/0x43/0x42, else 0x40 */
#define C1(m, v) (((m) == 2 || (m) == 8) ? ((v) == 0 ? 0x41 : (v) == 1 ? 0x43 : (v) == 3 ? 0x42 : 0x40) : 0x40)

#define S03(n, sv, w) {.name = "selector " #n ": only +0x174", .sel = (sv), .mode = 2, .r112 = 0, .ac = 5, .ad = 5, .r174 = 0, .r104 = 0x77, .store174 = 1, .w174 = (w), .tail = 0}
static const Fx fixtures[] = {
    S03(0, 0, 0x86),
    S03(1, 1, 0x82),
    S03(2, 2, 0x45),
    S03(3, 3, 0x41),
    {.name = "sel 4, mode 2, +0x112 0: +0x104 0x61, equal animations but 0x86 has bit 2: no restart", .sel = 4, .mode = 2, .r112 = 0, .ac = 0x20, .ad = 0x20, .r174 = 0,
     .store174 = 1, .w174 = 0x86, .store104 = 1, .w104 = C0(2, 0), .tail = 1, .call = 0},
    {.name = "sel 4, mode 2, +0x112 0, AC != AD: tail, no restart", .sel = 4, .mode = 2, .r112 = 0, .ac = 0x20, .ad = 0x21, .r174 = 0, .store174 = 1, .w174 = 0x86, .store104 = 1,
     .w104 = C0(2, 0), .tail = 1, .call = 0},
    {.name = "sel 4, mode 8, +0x112 1: 0x63", .sel = 4, .mode = 8, .r112 = 1, .ac = 9, .ad = 9, .r174 = 0, .store174 = 1, .w174 = 0x86, .store104 = 1, .w104 = C0(8, 1), .tail = 1, .call = 0},
    {.name = "sel 4, mode 8, +0x112 3: 0x62", .sel = 4, .mode = 8, .r112 = 3, .ac = 9, .ad = 9, .r174 = 0, .store174 = 1, .w174 = 0x86, .store104 = 1, .w104 = C0(8, 3), .tail = 1, .call = 0},
    {.name = "sel 4, mode 2, +0x112 2: 0x60", .sel = 4, .mode = 2, .r112 = 2, .ac = 9, .ad = 9, .r174 = 0, .store174 = 1, .w174 = 0x86, .store104 = 1, .w104 = C0(2, 2), .tail = 1, .call = 0},
    {.name = "sel 4, mode 2, +0x112 -1: 0x60", .sel = 4, .mode = 2, .r112 = 0xFF, .ac = 9, .ad = 9, .r174 = 0, .store174 = 1, .w174 = 0x86, .store104 = 1, .w104 = C0(2, -1), .tail = 1,
     .call = 0},
    {.name = "sel 4, mode 5: 0x60", .sel = 4, .mode = 5, .r112 = 0, .ac = 1, .ad = 1, .r174 = 0, .store174 = 1, .w174 = 0x86, .store104 = 1, .w104 = C0(5, 0), .tail = 1, .call = 0},
    {.name = "sel 4, mode 11: 0x60", .sel = 4, .mode = 11, .r112 = 0, .ac = 1, .ad = 1, .r174 = 0, .store174 = 1, .w174 = 0x86, .store104 = 1, .w104 = C0(11, 0), .tail = 1, .call = 0},
    {.name = "sel 5, mode 2, +0x112 0: 0x82, 0x61", .sel = 5, .mode = 2, .r112 = 0, .ac = 0x33, .ad = 0x33, .r174 = 0, .store174 = 1, .w174 = 0x82, .store104 = 1, .w104 = C0(2, 0), .tail = 1,
     .call = 1},
    {.name = "sel 5, mode 8, +0x112 1, AC != AD", .sel = 5, .mode = 8, .r112 = 1, .ac = 0x33, .ad = 0x34, .r174 = 0, .store174 = 1, .w174 = 0x82, .store104 = 1, .w104 = C0(8, 1), .tail = 1,
     .call = 0},
    {.name = "sel 5, mode 3: 0x60", .sel = 5, .mode = 3, .r112 = 3, .ac = 4, .ad = 4, .r174 = 0, .store174 = 1, .w174 = 0x82, .store104 = 1, .w104 = C0(3, 3), .tail = 1, .call = 1},
    {.name = "sel 6: 0x45 has bit 2: no restart even with AC == AD; mode 2, +0x112 0: 0x41", .sel = 6, .mode = 2, .r112 = 0, .ac = 5, .ad = 5, .r174 = 0, .store174 = 1, .w174 = 0x45,
     .store104 = 1, .w104 = C1(2, 0), .tail = 1, .call = 0},
    {.name = "sel 7, mode 2, +0x112 0: 0x41 has no bit 2: restart with 0x41", .sel = 7, .mode = 2, .r112 = 0, .ac = 5, .ad = 5, .r174 = 0, .store174 = 1, .w174 = 0x41, .store104 = 1,
     .w104 = C1(2, 0), .tail = 1, .call = 1},
    {.name = "sel 7, mode 8, +0x112 1: 0x43", .sel = 7, .mode = 8, .r112 = 1, .ac = 5, .ad = 5, .r174 = 0, .store174 = 1, .w174 = 0x41, .store104 = 1, .w104 = C1(8, 1), .tail = 1, .call = 1},
    {.name = "sel 7, mode 8, +0x112 3: 0x42", .sel = 7, .mode = 8, .r112 = 3, .ac = 5, .ad = 5, .r174 = 0, .store174 = 1, .w174 = 0x41, .store104 = 1, .w104 = C1(8, 3), .tail = 1, .call = 1},
    {.name = "sel 7, mode 2, +0x112 2: 0x40", .sel = 7, .mode = 2, .r112 = 2, .ac = 5, .ad = 5, .r174 = 0, .store174 = 1, .w174 = 0x41, .store104 = 1, .w104 = C1(2, 2), .tail = 1, .call = 1},
    {.name = "sel 7, mode 6: 0x40, AC != AD", .sel = 7, .mode = 6, .r112 = 0, .ac = 5, .ad = 6, .r174 = 0, .store174 = 1, .w174 = 0x41, .store104 = 1, .w104 = C1(6, 0), .tail = 1, .call = 0},
    {.name = "sel 6, mode 8, +0x112 3: 0x42 stored, no restart", .sel = 6, .mode = 8, .r112 = 3, .ac = 5, .ad = 5, .r174 = 0, .store174 = 1, .w174 = 0x45, .store104 = 1, .w104 = C1(8, 3),
     .tail = 1, .call = 0},
    {.name = "sel 8: the tail only, +0x174 = 0 kept: restart with the old +0x104 (1)", .sel = 8, .mode = 2, .r112 = 0, .ac = 7, .ad = 7, .r174 = 0, .r104 = 1, .tail = 1, .call = 1},
    {.name = "sel 8, +0x174 = 4 (bit 2 set): no restart", .sel = 8, .r174 = 4, .ac = 7, .ad = 7, .r104 = 1, .tail = 1, .call = 0},
    {.name = "sel 8, +0x174 = 0xFB (bit 2 clear): restart, +0x104 = 0xC", .sel = 8, .r174 = 0xFB, .ac = 7, .ad = 7, .r104 = 0xC, .tail = 1, .call = 1},
    {.name = "sel 8, +0x174 = 0xFF: no restart", .sel = 8, .r174 = 0xFF, .ac = 7, .ad = 7, .r104 = 0xC, .tail = 1, .call = 0},
    {.name = "sel -1: default (the signed halfword is negative, so the unsigned compare fails)", .sel = -1, .r174 = 0, .ac = 2, .ad = 2, .r104 = 0x55, .tail = 1, .call = 1},
    {.name = "sel -32768: default", .sel = -32768, .r174 = 8, .ac = 2, .ad = 3, .r104 = 0x55, .tail = 1, .call = 0},
    {.name = "sel 32767: default", .sel = 32767, .r174 = 0, .ac = 0xFF, .ad = 0xFF, .r104 = 0x55, .tail = 1, .call = 1},
    {.name = "sel 9: default", .sel = 9, .r174 = 0, .ac = 0, .ad = 0, .r104 = 0, .tail = 1, .call = 1},
};

static void build_want(const Fx *x, const u8 *init, u8 *want) {
    memcpy(want, init, CH_LEN);
    /* PS1-layout: expected attack state +0x174 and animation choice +0x104. */
    if (x->store174)
        want[0x174] = x->w174;
    if (x->store104)
        want[0x104] = x->w104;
    if (x->tail) {
        /* PS1-layout: tail clears halfword +0x178 and bytes +0x105/+0x100. */
        want[0x178] = want[0x179] = 0;
        want[0x105] = 0;
        want[0x100] = 0;
    }
    if (x->call) {
        /* PS1-layout: copy +0x104 to +0xAC and set animation state bytes +0xA4/+0xAD. */
        want[0xAC] = want[0x104];
        want[0xA4] = 0;
        want[0xAD] = 0xFF;
    }
}

typedef struct {
    unsigned n_cases, sel[8], dflt, called, equal_not_called, bit2_blocked;
} Counts;
static Counts ct;
static unsigned fx_fail;

static void run_one(const Fx *x, s16 sel, const char *what) {
    static u8 init[CH_LEN], img_m[CH_LEN], img_c[CH_LEN], want[CH_LEN];
    static Stat st;

    memcpy(init, rec_at(0), CH_LEN);
    memset(&st, 0, sizeof(st));
    model(rec_at(0), sel, &st);
    memcpy(img_m, rec_at(0), CH_LEN);
    memcpy(rec_at(0), init, CH_LEN);
    Weapon_apply_attack_selection(rec_at(0), sel);
    memcpy(img_c, rec_at(0), CH_LEN);
    RK(memcmp(img_m, img_c, CH_LEN) == 0);
    if (x != NULL) {
        int ok;

        build_want(x, init, want);
        ok = chain_quiet ? (!fi_differs(want, img_m, CH_LEN) && !fi_differs(want, img_c, CH_LEN))
                         : (!fi_cmp(what, "the model", want, img_m, 0, CH_LEN) && !fi_cmp(what, "the C", want, img_c, 0, CH_LEN));
        if (!ok)
            fx_fail++;
        RK(ok);
        RK(fi_control(want, img_c, img_m, CH_LEN));
    } else {
        int k;

        ct.n_cases++;
        for (k = 0; k < 8; k++)
            ct.sel[k] += st.sel_hit[k] > 0;
        ct.dflt += st.dflt > 0;
        ct.called += st.called > 0;
        ct.equal_not_called += st.clear_only > 0;
    }
}

static void fx_run(const Fx *x) {
    u8 *r;

    ch_fill();
    r = rec_at(0);
    /* PS1-layout: seed action +9, aim +0x112, animation +0xAC/+0xAD, state +0x174 and choice +0x104. */
    r[9] = x->mode;
    r[0x112] = x->r112;
    r[0xAC] = x->ac;
    r[0xAD] = x->ad;
    r[0x174] = x->r174;
    if (x->r104 != 0 || x->store104 == 0)
        r[0x104] = x->r104;
    run_one(x, x->sel, x->name);
}

static void run_case(void) {
    static const s16 sels[] = {0, 1, 2, 3, 4, 5, 6, 7, 4, 5, 6, 7, 8, 9, 12, -1, -2, -3, 32767, -32768, 255, 256};
    u8 *r;
    char what[32];

    ch_fill();
    r = rec_at(0);
    /* PS1-layout: randomize action +9, aim +0x112, animation +0xAC/+0xAD/+0xA4, state +0x174 and choice +0x104. */
    r[9] = (u8)rnd(0, 12);
    r[0x112] = (u8)rnd(-3, 4);
    r[0xAC] = (u8)rng();
    r[0xAD] = rng() % 2 ? r[0xAC] : (u8)rng();
    r[0x174] = rng() % 2 ? (u8)rng() : (u8)(rng() % 2 ? 0 : 4);
    r[0x104] = rng() % 3 ? (u8)rnd(0, 0x20) : (u8)(rng() % 2 ? 1 : 0xC);
    r[0xA4] = (u8)rng();
    snprintf(what, sizeof(what), "random case %u", ct.n_cases);
    run_one(NULL, sels[rng() % (sizeof(sels) / sizeof(sels[0]))], what);
}

/* the model-only control: each wrong model must be rejected by the actual row runner on at least one row: 1 selector 8 takes the case 7 path (the compare is 9), 2 the bit 2
 * test inverted, 3 the AC == AD test dropped, 4 case 5 stores 0x86, 5 case 5 uses Weapon_select_special_attack_animation */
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
        FT_CHECK(rejected >= 1);
    }
}

void functest_Weapon_apply_attack_selection(void) {
    int i;
    static u8 saved[CH_LEN + 0x10];

    memcpy(saved, rec_at(0), CH_LEN);
    for (i = 0; i < (int)(sizeof(fixtures) / sizeof(fixtures[0])); i++)
        fx_run(&fixtures[i]);
    FT_CHECK(fx_fail == 0);
    model_controls();
    ct.n_cases = 0;
    for (i = 0; i < 20000; i++)
        run_case();
    if (getenv("FT_COUNTS") != NULL)
        fprintf(stderr, "80040E9C counts: cases %u sel %u %u %u %u %u %u %u %u dflt %u called %u equal-not-called(AC!=AD) %u\n", ct.n_cases, ct.sel[0], ct.sel[1], ct.sel[2], ct.sel[3],
                ct.sel[4], ct.sel[5], ct.sel[6], ct.sel[7], ct.dflt, ct.called, ct.equal_not_called);
    for (i = 0; i < 8; i++)
        FT_CHECK(ct.sel[i] > 500);
    FT_CHECK(ct.dflt > 2000 && ct.called > 3000 && ct.equal_not_called > 2000);
    memcpy(rec_at(0), saved, CH_LEN);
}
