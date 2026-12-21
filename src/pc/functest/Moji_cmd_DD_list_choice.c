/* DATA-OK: test fixtures, not game data. The hex literals are RAM addresses, flag bits and expected values derived by hand from the asm. */
/* Equivalence test of `Moji_cmd_DD_list_choice` (MATCHING since m7-swfix21; src/main/collide_moji_hud.c, 120 bytes, a message command (a MojiCmdFn) of the START-CROSS path, m7-userpath39). The asm is Moji_cmd_DD_list_choice.s of the
 * matching build's split. With slot = the argument, an address in the Moji_work array Moji_work (0xC4 bytes per slot):
 *
 *   - i = (slot - Moji_work) / 0xC4 (the asm: the exact division by the multiplicative inverse 0x1A1F58D1 and an arithmetic shift of 2); b72 = the byte slot +0x72, flags = the word slot +0, w6C = the word slot +0x6C;
 *   - the halfword slot +0xBC = 0; slot +0 = flags | 0x402800; slot +0x6C = w6C + 5; slot +0x72 = b72 + 1 (the byte wraps); the byte Moji_answer_marked_index = 0xFF;
 *   - the word Moji_choice_word &= ~(0x20000 << (i & 31)); the result is 1.
 *
 * Expectations: the literal rows below (complete expected images of the whole RAM and the scratchpad: the entry image plus exactly the row's words; the far-store controls), the model against the C on 3000
 * seeded cases (slots 0 .. 31, random flags, b72 including 0xFF, w6C including the 32-bit wrap, random Moji_choice_word and Moji_answer_marked_index, the whole RAM and the scratchpad compared), and the flawed models, each of
 * which must differ from the C on at least three runs. */
#include "fullmem.h"
#include "chain.h"

#include "memmap.h"
#include "mojislot.h"

_Static_assert(FT_SAME_TYPE(Moji_cmd_DD_list_choice, MojiCmdFn), "Moji_cmd_DD_list_choice vs MojiCmdFn");

#define SLOT0 0x000BB6B8u
#define SLOTSZ 0xC4u
#define B30 0x00098B30u
#define B51 0x00098851u

typedef struct {
    u32 idx, flags, w6C, b30;
    u8 b72, b51;
    u16 hbc;
} Case;

enum {
    F_NONE,
    F_B72_PLUS2,   /* b72 + 2 */
    F_FLAGS_2000,  /* flags | 0x402000 */
    F_W6C_PLUS4,   /* w6C + 4 */
    F_B51_FE,      /* Moji_answer_marked_index = 0xFE */
    F_SHIFT_PLUS1, /* the bit of the next slot */
    F_HBC_KEPT,    /* hBC not cleared */
    F_BASE_10000,  /* bit 0x10000 << i */
    F_OR_B30,      /* Moji_choice_word |= the bit */
    F_RET_0,       /* returns 0 */
    F_B72_SAT,     /* b72 saturates at 0xFF */
    F_NFLAW
};
static const char *const flawname[F_NFLAW] = {NULL, "b72 + 2", "flags | 0x402000", "w6C + 4", "Moji_answer_marked_index = 0xFE", "the next slot's bit", "hBC kept", "bit 0x10000 << i", "Moji_choice_word |= bit", "result 0", "b72 saturates"};

static FmImg im_base, im_entry, im_c, im_m, im_want, saved;
static unsigned fail, rej[F_NFLAW], runs[F_NFLAW], n_far, n_far_ok, n_cases, n_bad, cls[3];

static u32 slot_off(u32 i) {
    return SLOT0 + i * SLOTSZ;
}
static void put(FmImg *im, u32 off, u32 size, u32 v) {
    memcpy(im->ram + off, &v, size);
}
static u32 get(const FmImg *im, u32 off, u32 size) {
    u32 v = 0;

    memcpy(&v, im->ram + off, size);
    return v;
}

static void setup(const Case *c) {
    u32 o = slot_off(c->idx);

    fm_load(&im_base);
    memcpy(ps1ram + o + 0, &c->flags, 4);
    memcpy(ps1ram + o + 0x6C, &c->w6C, 4);
    memcpy(ps1ram + o + 0x72, &c->b72, 1);
    memcpy(ps1ram + o + 0xBC, &c->hbc, 2);
    memcpy(ps1ram + B30, &c->b30, 4);
    memcpy(ps1ram + B51, &c->b51, 1);
}

/* the asm over the image `im` (a flawed variant with flaw != 0) */
static s32 model(FmImg *im, const Case *c, int flaw) {
    u32 o = slot_off(c->idx);
    u32 b72 = get(im, o + 0x72, 1), flags = get(im, o, 4), w6C = get(im, o + 0x6C, 4), b30, bit;

    put(im, o + 0xBC, 2, flaw == F_HBC_KEPT ? get(im, o + 0xBC, 2) : 0);
    put(im, o, 4, flags | (flaw == F_FLAGS_2000 ? 0x402000u : 0x402800u));
    put(im, o + 0x6C, 4, w6C + (flaw == F_W6C_PLUS4 ? 4u : 5u));
    put(im, o + 0x72, 1, flaw == F_B72_PLUS2 ? b72 + 2 : flaw == F_B72_SAT ? (b72 == 0xFF ? 0xFF : b72 + 1) : b72 + 1);
    put(im, B51, 1, flaw == F_B51_FE ? 0xFE : 0xFF);
    bit = (flaw == F_BASE_10000 ? 0x10000u : 0x20000u) << ((c->idx + (flaw == F_SHIFT_PLUS1 ? 1u : 0u)) & 31);
    b30 = get(im, B30, 4);
    put(im, B30, 4, flaw == F_OR_B30 ? (b30 | bit) : (b30 & ~bit));
    return flaw == F_RET_0 ? 0 : 1;
}

/* the cases of the literal rows */
typedef struct {
    const char *name;
    Case c;
    struct {
        u32 off, size, val;
    } w[6];
} Row;

#define A(i) (SLOT0 + (i) * SLOTSZ)
static const Row rows[] = {
    {"slot 0", {0, 0x00000001u, 0x000C0100u, 0xFFFFFFFFu, 0x7F, 0x11, 0x1234}, {{A(0) + 0xBC, 2, 0}, {A(0), 4, 0x00402801u}, {A(0) + 0x6C, 4, 0x000C0105u}, {A(0) + 0x72, 1, 0x80}, {B51, 1, 0xFF}, {B30, 4, 0xFFFDFFFFu}}},
    {"slot 1, b72 wraps, w6C wraps", {1, 0x00402800u, 0xFFFFFFFDu, 0xFFFFFFFFu, 0xFF, 0xFF, 0xFFFF}, {{A(1) + 0xBC, 2, 0}, {A(1), 4, 0x00402800u}, {A(1) + 0x6C, 4, 0x00000002u}, {A(1) + 0x72, 1, 0x00}, {B51, 1, 0xFF}, {B30, 4, 0xFFFBFFFFu}}},
    {"slot 4", {4, (1u << 31), 0x00000010u, 0x00FF00FFu, 0x00, 0x00, 0x0001}, {{A(4) + 0xBC, 2, 0}, {A(4), 4, ((1u << 31) | 0x00402800u)}, {A(4) + 0x6C, 4, 0x00000015u}, {A(4) + 0x72, 1, 0x01}, {B51, 1, 0xFF}, {B30, 4, 0x00DF00FFu}}},
    {"slot 14: bit 31", {14, 0x00000000u, 0x7FFFFFFDu, 0xAAAAAAAAu, 0x42, 0x00, 0x00FF}, {{A(14) + 0xBC, 2, 0}, {A(14), 4, 0x00402800u}, {A(14) + 0x6C, 4, (0x7FFFFFFFu + 3u)}, {A(14) + 0x72, 1, 0x43}, {B51, 1, 0xFF}, {B30, 4, 0x2AAAAAAAu}}},
    {"slot 15: the bit shifts out", {15, 0x12345678u, 0x00000000u, 0xAAAAAAAAu, 0x10, 0x20, 0x7777}, {{A(15) + 0xBC, 2, 0}, {A(15), 4, 0x12747E78u}, {A(15) + 0x6C, 4, 0x00000005u}, {A(15) + 0x72, 1, 0x11}, {B51, 1, 0xFF}}},
    {"slot 31", {31, 0x00000000u, 0x00000001u, 0x55555555u, 0xFE, 0xFF, 0x8000}, {{A(31) + 0xBC, 2, 0}, {A(31), 4, 0x00402800u}, {A(31) + 0x6C, 4, 0x00000006u}, {A(31) + 0x72, 1, 0xFF}, {B51, 1, 0xFF}}},
};

static int run_row(const Row *r, unsigned idx) {
    unsigned k;
    s32 ret;
    int ok;

    setup(&r->c);
    fm_save(&im_entry);
    ret = Moji_cmd_DD_list_choice((MojiSlot *)(ps1ram + slot_off(r->c.idx)));
    fm_save(&im_c);
    fm_copy(&im_want, &im_entry);
    for (k = 0; k < 6; k++)
        if (r->w[k].size != 0)
            put(&im_want, r->w[k].off, r->w[k].size, r->w[k].val);
    ok = !fm_cmp(r->name, "the C", &im_want, &im_c) && ret == 1;
    if (!ok) {
        fail++;
        fprintf(stderr, "Moji_cmd_DD_list_choice: row %u (%s) failed (result %d)\n", idx + 1, r->name, ret);
    }
    FT_CHECK(ok);
    fm_copy(&im_m, &im_entry);
    FT_CHECK(model(&im_m, &r->c, F_NONE) == 1);
    FT_CHECK(!fm_cmp(r->name, "the model", &im_want, &im_m));
    n_far_ok += (unsigned)(fm_far_controls(&im_want, &im_c, &im_m, &n_far) == 2);
    return ok;
}

static void run_case(void) {
    static FmImg mm, fl;
    Case c;
    s32 ret;
    int f, ok;

    memset(&c, 0, sizeof(c));
    c.idx = rng() % 3 == 0 ? (u32)rnd(0, 4) : rng() % 32;
    c.flags = rng() % 4 == 0 ? 0x402800u | (rng() & 0x00F0F0F0u) : rng();
    c.w6C = rng() % 5 == 0 ? 0xFFFFFFFBu + (rng() % 8) : rng();
    c.b72 = rng() % 4 == 0 ? 0xFF : (u8)rng();
    c.b30 = rng() % 6 == 0 ? 0xFFFFFFFFu : rng();
    c.b51 = (u8)rng();
    c.hbc = (u16)rng();
    setup(&c);
    fm_save(&im_entry);
    ret = Moji_cmd_DD_list_choice((MojiSlot *)(ps1ram + slot_off(c.idx)));
    fm_save(&im_c);
    fm_load(&im_entry);
    fm_copy(&mm, &im_entry);
    FT_CHECK(model(&mm, &c, F_NONE) == 1);
    ok = fm_equal(&mm, &im_c) && ret == 1;
    if (!ok) {
        fprintf(stderr, "Moji_cmd_DD_list_choice: random case %u (slot %u) differs from the model\n", n_cases, c.idx);
        n_bad++;
    }
    FT_CHECK(ok);
    cls[0] += (c.b72 == 0xFF);
    cls[1] += (c.idx >= 15);
    cls[2] += ((c.flags & 0x402800u) == 0x402800u);
    for (f = 1; f < F_NFLAW; f++) {
        fm_copy(&fl, &im_entry);
        runs[f]++;
        rej[f] += (unsigned)(model(&fl, &c, f) != ret || !fm_equal(&fl, &im_c));
    }
    n_cases++;
}

void functest_Moji_cmd_DD_list_choice(void) {
    unsigned i;
    int f;

    fm_save(&saved);
    fm_pattern();
    fm_save(&im_base);
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
        (void)run_row(&rows[i], i);
    FT_CHECK(fail == 0);
    FT_CHECK(n_far == 2 * (sizeof(rows) / sizeof(rows[0])) && n_far_ok == sizeof(rows) / sizeof(rows[0]));
    ch_seed(0x58EA0u);
    for (i = 0; i < 3000; i++)
        run_case();
    FT_CHECK(n_bad == 0);
    FT_CHECK(cls[0] > 300 && cls[1] > 1000 && cls[2] > 300);
    for (f = 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Moji_cmd_DD_list_choice: the flawed model %d (%s) was rejected only %u times in %u runs\n", f, flawname[f], rej[f], runs[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Moji_cmd_DD_list_choice: %zu rows + %u cases; %u far-store controls; flawed models rejected:", sizeof(rows) / sizeof(rows[0]), n_cases, n_far);
    for (f = 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], runs[f]);
    printf("\n");
    fm_load(&saved);
}
