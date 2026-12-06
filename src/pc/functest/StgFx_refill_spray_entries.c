/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, table contents made up for the test and expected values derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `StgFx_refill_spray_entries` (src/main/game_80043F34.c, 528 bytes, st00-SQUARE and UP-TRIANGLE path, m7-userpath40). The asm is StgFx_refill_spray_entries.s of the matching
 * build's split. With phase = the scratchpad halfword at +2 (zero-extended; the neighbours are not read):
 *
 *   - the word StgFx_cached_spray_phase = phase;
 *   - for type k = 0..3 and j = 0..4: the word j of the 0x14-byte entry k of Stage_pickup_spray_entries = word k * 0x20 + ((phase + 10 * j) & 0x1F) of StgFx_spray_phase_words;
 *   - for i = 0..5: the four words 4 * i .. 4 * i + 3 of Stage_pickup_spray_second_entry = the word i of D_8008A578 (the asm loads it again for every store).
 *
 * Expectations: the literal rows below (complete expected images of the whole RAM and the scratchpad: the entry image plus exactly the row's stores; the far-store controls), the model (the asm's
 * pointer walk: one entry pointer stepping 0x14, a source pointer stepping 4, a different shape than the C's loops) against the C on 3000 seeded cases (random phase including the high bit and
 * the wrap, random tables, the whole RAM and the scratchpad compared), and the flawed models, each of which must differ from the C on at least three runs. */
#include "fullmem.h"
#include "chain.h"

#include "memmap.h"

void StgFx_refill_spray_entries(void);

#define TAB 0x0008A378u  /* StgFx_spray_phase_words: four tables of 32 words */
#define SRC 0x0008A578u  /* D_8008A578: six words */
#define ENT 0x0009A6C0u  /* Stage_pickup_spray_entries: four entries of five words */
#define ENT2 0x0009A710u /* Stage_pickup_spray_second_entry: six entries of four words */
#define REM 0x000986D0u  /* StgFx_cached_spray_phase */

enum {
    F_NONE,
    F_STEP_9,        /* phase + 9 * j */
    F_MASK_0F,       /* & 0x0F */
    F_TABLE_STRIDE,  /* type tables 0x40 words apart */
    F_NOT_REMEMBERED,/* StgFx_cached_spray_phase not written */
    F_SIGNED,        /* the halfword is sign-extended */
    F_ENTRY_4,       /* entries 4 words apart */
    F_THREE_COPIES,  /* the fourth copy of each source word is missing */
    F_FIVE_ROWS,     /* five source words only */
    F_WRONG_HALF,    /* the halfword at +0 */
    F_PHASE_NOT_ADDED,/* the word index is the phase for every j */
    F_SRC_SHIFTED,   /* the source starts one word later */
    F_NFLAW
};
static const char *const flawname[F_NFLAW] = {NULL, "phase + 9 * j", "mask 0x0F", "table stride 0x40", "no StgFx_cached_spray_phase", "signed halfword", "entries 4 words", "three copies", "five source words", "halfword at +0", "phase not stepped", "source shifted"};

static FmImg im_base, im_entry, im_c, im_m, im_want, saved;
static unsigned fail, rej[F_NFLAW], runs[F_NFLAW], n_far, n_far_ok, n_cases, n_bad, cls[3];

static void put_w(FmImg *im, u32 off, u32 v) {
    memcpy(im->ram + off, &v, 4);
}
static u32 get_w(const FmImg *im, u32 off) {
    u32 v;

    memcpy(&v, im->ram + off, 4);
    return v;
}
static u32 geth(const FmImg *im, u32 off) {
    u16 v;

    memcpy(&v, im->scr + off, 2);
    return v;
}

/* the made-up tables of the rows: word n of table k is 0x01000000 * (k + 1) + 0x101 * n, source word i is 0xD0000000 + 0x111 * (i + 1) */
#define TV(k, n) (0x01000000u * ((k) + 1u) + 0x101u * (n))
#define SV(i) (0xD0000000u + 0x111u * ((i) + 1u))

static void install_rows_tables(void) {
    u32 k, n, i;

    for (k = 0; k < 4; k++)
        for (n = 0; n < 32; n++)
            put_w(&im_base, TAB + (k * 32 + n) * 4, TV(k, n));
    for (i = 0; i < 6; i++)
        put_w(&im_base, SRC + i * 4, SV(i));
}

static void setup_phase(u32 phase) {
    u16 h = (u16)phase;

    fm_load(&im_base);
    memcpy(g_scratch + 2, &h, 2);
}

/* the asm over the image `im` (a flawed variant with flaw != 0) */
static void model(FmImg *im, int flaw) {
    u32 phase = geth(im, flaw == F_WRONG_HALF ? 0 : 2);
    u32 ent = ENT, src = SRC, i, j, k, n;

    if (flaw == F_SIGNED)
        phase = (u32)(s32)(s16)phase;
    if (flaw != F_NOT_REMEMBERED)
        put_w(im, REM, phase);
    for (k = 0; k < 4; k++) {
        for (j = 0; j < 5; j++) {
            n = (flaw == F_PHASE_NOT_ADDED ? phase : phase + (flaw == F_STEP_9 ? 9u : 10u) * j) & (flaw == F_MASK_0F ? 0x0Fu : 0x1Fu);
            put_w(im, ent + j * 4, get_w(im, TAB + (k * (flaw == F_TABLE_STRIDE ? 0x40u : 0x20u) + n) * 4));
        }
        ent += flaw == F_ENTRY_4 ? 0x10u : 0x14u;
    }
    if (flaw == F_SRC_SHIFTED)
        src += 4;
    ent = ENT2;
    for (i = 0; i < (flaw == F_FIVE_ROWS ? 5u : 6u); i++) {
        for (j = 0; j < (flaw == F_THREE_COPIES ? 3u : 4u); j++)
            put_w(im, ent + j * 4, get_w(im, src));
        ent += 0x10;
        src += 4;
    }
}

/* the cases of the literal rows: the phase and the table word index hand-derived for j = 0..4 */
typedef struct {
    const char *name;
    u32 phase;
    u32 n[5];
} Row;

static const Row rows[] = {
    {"phase 0", 0, {0, 10, 20, 30, 8}},
    {"phase 5", 5, {5, 15, 25, 3, 13}},
    {"phase 0x17: the wrap at j = 1", 0x17, {23, 1, 11, 21, 31}},
    {"phase 0x1F", 0x1F, {31, 9, 19, 29, 7}},
    {"phase 0x20 = 0", 0x20, {0, 10, 20, 30, 8}},
    {"phase 0x7B", 0x7B, {27, 5, 15, 25, 3}},
    {"phase 0xFFFF: high bit, zero-extended", 0xFFFF, {31, 9, 19, 29, 7}},
};

static int run_row(const Row *r, unsigned idx) {
    u32 k, j, i;
    int ok;

    setup_phase(r->phase);
    fm_save(&im_entry);
    StgFx_refill_spray_entries();
    fm_save(&im_c);
    fm_copy(&im_want, &im_entry);
    put_w(&im_want, REM, r->phase);
    for (k = 0; k < 4; k++)
        for (j = 0; j < 5; j++)
            put_w(&im_want, ENT + (k * 5 + j) * 4, TV(k, r->n[j]));
    for (i = 0; i < 6; i++)
        for (j = 0; j < 4; j++)
            put_w(&im_want, ENT2 + (i * 4 + j) * 4, SV(i));
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c);
    if (!ok) {
        fail++;
        fprintf(stderr, "StgFx_refill_spray_entries: row %u (%s) failed\n", idx + 1, r->name);
    }
    FT_CHECK(ok);
    fm_copy(&im_m, &im_entry);
    model(&im_m, F_NONE);
    FT_CHECK(!fm_cmp(r->name, "the model", &im_want, &im_m));
    n_far_ok += (unsigned)(fm_far_controls(&im_want, &im_c, &im_m, &n_far) == 2);
    return ok;
}

static void run_case(void) {
    static FmImg mm, fl;
    u32 phase = rng() % 3 == 0 ? 0x8000u | (rng() & 0x7FFFu) : rng() & 0xFFFFu;
    u32 n;
    int ok_flaw;
    int f, ok;

    fm_load(&im_base);
    for (n = 0; n < 128 + 6; n++) {
        u32 v = rng();

        memcpy(ps1ram + TAB + n * 4, &v, 4);
    }
    {
        u16 h = (u16)phase, other = (u16)rng();

        memcpy(g_scratch + 2, &h, 2);
        memcpy(g_scratch, &other, 2); /* the halfword at +0 and +4 differ (the random neighbour) */
        other = (u16)rng();
        memcpy(g_scratch + 4, &other, 2);
    }
    fm_save(&im_entry);
    StgFx_refill_spray_entries();
    fm_save(&im_c);
    fm_load(&im_entry);
    fm_copy(&mm, &im_entry);
    model(&mm, F_NONE);
    ok = fm_equal(&mm, &im_c);
    if (!ok) {
        fprintf(stderr, "StgFx_refill_spray_entries: random case %u (phase 0x%X) differs from the model\n", n_cases, phase);
        n_bad++;
    }
    FT_CHECK(ok);
    cls[0] += (phase >= 0x8000u);
    cls[1] += ((phase & 0x1F) >= 22);
    cls[2] += ((phase & 0x1F) == 0);
    for (f = 1; f < F_NFLAW; f++) {
        fm_copy(&fl, &im_entry);
        runs[f]++;
        model(&fl, f);
        ok_flaw = !fm_equal(&fl, &im_c);
        rej[f] += ok_flaw;
    }
    n_cases++;
    fm_load(&im_entry);
}

void functest_StgFx_refill_spray_entries(void) {
    unsigned i;
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    install_rows_tables();
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        (void)run_row(&rows[i], i);
    FT_CHECK(fail == 0);
    FT_CHECK(n_far == 2 * (sizeof(rows) / sizeof(rows[0])) && n_far_ok == sizeof(rows) / sizeof(rows[0]));
    fm_save(&im_base);
    ch_seed(0x46F38u);
    for (i = 0; i < 3000; i++)
        run_case();
    FT_CHECK(n_bad == 0);
    FT_CHECK(cls[0] > 800 && cls[1] > 500 && cls[2] > 30);
    for (f = 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "StgFx_refill_spray_entries: the flawed model %d (%s) was rejected only %u times in %u runs\n", f, flawname[f], rej[f], runs[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("StgFx_refill_spray_entries: %zu rows + %u cases; %u far-store controls; flawed models rejected:", sizeof(rows) / sizeof(rows[0]), n_cases, n_far);
    for (f = 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], runs[f]);
    printf("\n");
    fm_load(&saved);
}
