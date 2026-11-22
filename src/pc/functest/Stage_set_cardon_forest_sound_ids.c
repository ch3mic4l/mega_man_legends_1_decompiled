/* Equivalence test of `Stage_set_cardon_forest_sound_ids` (MATCHING since m7-swfix23) (src/main/game_8001F23C.c): chooses the Cardon Forest bank and entry sound file IDs by the signed
 * Game_work byte at +0x52 (`D_800C1B62`). The expectation comes from the original asm, read instruction by instruction (Stage_set_cardon_forest_sound_ids.s of the
 * matching build's split):
 *
 *   - `lb` the byte (signed); equal to 1: `Stage_cardon_forest_bank_id` = 0x32, `Stage_cardon_forest_entry_2_sound_id`, `Stage_cardon_forest_entry_1_sound_id` and `Stage_cardon_forest_entry_0_sound_id` = 0x36 (the three stores in that order);
 *   - `slti 2` taken (the byte is 0 or negative): 0 calls `Sce_flag_test(0xC)` (bit 0x08 of the second byte of the scenario-flag array `Sce_flag`):
 *     set stores 0x32, clear 0x31 in `Stage_cardon_forest_bank_id` and returns with nothing else written; a negative byte goes on as "any other" below;
 *   - 2..5 (`slti 6`): `Stage_cardon_forest_bank_id` = 0x32, the three = 0x34; 6 and up and the negative bytes: `Stage_cardon_forest_bank_id` = 0x32, the three = 0x35.
 *
 * Expectations: (1) literal rows written from the above: (byte, flag array bytes) -> the halfwords the call changes; (2) `asm_model()`, the asm's
 * branch tree over an image of the whole RAM and scratchpad (fullmem.h: the entry image is patterned, so a stray store of a constant shows), swept
 * over every value of the byte with the flag byte at 0x00, 0xFF, 0x08 and 0xF7 and, for the byte 0, over every value of the flag byte and the
 * neighbouring flag bytes at 0x00/0xFF. The C is compared with the literal image: the entry image plus exactly the model's stores. Neither calls the
 * C. The flag test is the real `Sce_flag_test`. Controls: flawed models rejected by the rows, change-then-restore controls on the flag bits, far
 * stray-store controls of the whole-image comparison. */
#include "functest.h"
#include "fullmem.h"

#include "ps1ptr.h"

void Stage_set_cardon_forest_sound_ids(void);

#define X_OFF 0x000C1B62u    /* D_800C1B62 */
#define BC_OFF 0x000981BCu   /* Stage_cardon_forest_bank_id, BE, C0, C2: consecutive halfwords */
#define BE_OFF 0x000981BEu
#define C0_OFF 0x000981C0u
#define C2_OFF 0x000981C2u
#define FLAGS_OFF 0x000BE378u /* Sce_flag: scenario flags; flag n is bit (0x80 >> (n & 7)) of byte n >> 3 */

static FmImg entry, want, got, model_img, tmp, orig;

static void wr16(u8 *img, u32 off, u16 v) {
    memcpy(img + off, &v, 2);
}
static u16 rd16(const u8 *img, u32 off) {
    u16 v;
    memcpy(&v, img + off, 2);
    return v;
}

/* the flaws of the flawed models, each of which the rows must reject */
enum {
    F_NONE, F_ONE_35, F_LIMIT5, F_LIMIT7, F_FLAG_B, F_FLAG_D, F_FLAG_BYTE0, F_INVERT, F_NEG_34, F_ZERO_ALL, F_ZERO_BC32, F_NO_BE, F_NO_C0, F_NO_C2,
    F_NO_BC_HIGH, F_ONE_BC33, F_LE0, F_ONE_34, F_TWO_35, F_FIVE_35, F_SIX_34, F_NO_C2_ONE, F_BC31_HIGH, F_STORE_BYTE,
    F_COUNT
};

/* the asm's branch tree, over an image */
static void model(u8 *ram, int flaw) {
    s32 x = (s8)ram[X_OFF];
    u16 v;
    int flag;

    if (x == 1) {
        wr16(ram, BC_OFF, flaw == F_ONE_BC33 ? 0x33 : 0x32);
        v = flaw == F_ONE_35 ? 0x35 : flaw == F_ONE_34 ? 0x34 : 0x36;
    } else if (flaw == F_LE0 ? x <= 0 && x != -1 : x < 2) {
        if (x == 0 || (flaw == F_LE0 && x < 0)) {
            if (flaw == F_FLAG_B) {
                flag = (ram[FLAGS_OFF + 1] & 0x10) != 0;
            } else if (flaw == F_FLAG_D) {
                flag = (ram[FLAGS_OFF + 1] & 0x04) != 0;
            } else if (flaw == F_FLAG_BYTE0) {
                flag = (ram[FLAGS_OFF + 0] & 0x08) != 0;
            } else {
                flag = (ram[FLAGS_OFF + 1] & 0x08) != 0;
            }
            if (flaw == F_INVERT) {
                flag = !flag;
            }
            wr16(ram, BC_OFF, flag ? 0x32 : (flaw == F_ZERO_BC32 ? 0x32 : 0x31));
            if (flaw == F_ZERO_ALL) {
                wr16(ram, C2_OFF, 0x31);
                wr16(ram, C0_OFF, 0x31);
                wr16(ram, BE_OFF, 0x31);
            }
            return;
        }
        wr16(ram, BC_OFF, 0x32);
        v = flaw == F_NEG_34 ? 0x34 : 0x35;
    } else if (x < (flaw == F_LIMIT5 ? 5 : flaw == F_LIMIT7 ? 7 : 6)) {
        wr16(ram, BC_OFF, flaw == F_NO_BC_HIGH ? rd16(ram, BC_OFF) : 0x32);
        v = x == 2 && flaw == F_TWO_35 ? 0x35 : 0x34;
        if (x == 5 && flaw == F_FIVE_35) {
            v = 0x35;
        }
    } else {
        wr16(ram, BC_OFF, flaw == F_BC31_HIGH ? 0x31 : 0x32);
        v = flaw == F_SIX_34 && x == 6 ? 0x34 : 0x35;
    }
    if (flaw == F_STORE_BYTE) {
        ram[C2_OFF] = (u8)v;
        ram[C0_OFF] = (u8)v;
        ram[BE_OFF] = (u8)v;
        return;
    }
    wr16(ram, C2_OFF, flaw == F_NO_C2 || (flaw == F_NO_C2_ONE && x == 1) ? rd16(ram, C2_OFF) : v);
    wr16(ram, C0_OFF, flaw == F_NO_C0 ? rd16(ram, C0_OFF) : v);
    wr16(ram, BE_OFF, flaw == F_NO_BE ? rd16(ram, BE_OFF) : v);
}

/* the literal rows: byte, the flag bytes 0..2, then what the call stores (a halfword of 0xFFFF = left alone) */
static const struct {
    s8 x;
    u8 f0, f1, f2;
    u16 bc, be, c0, c2;
} ROWS[] = {
    {0, 0x00, 0x00, 0x00, 0x31, 0xFFFF, 0xFFFF, 0xFFFF}, /* flag 0xC clear: 0x31, the other three left alone */
    {0, 0x00, 0x08, 0x00, 0x32, 0xFFFF, 0xFFFF, 0xFFFF}, /* only flag 0xC set */
    {0, 0xFF, 0xF7, 0xFF, 0x31, 0xFFFF, 0xFFFF, 0xFFFF}, /* every other flag set, 0xC clear: the flag number, not "any flag" */
    {0, 0x00, 0x10, 0x00, 0x31, 0xFFFF, 0xFFFF, 0xFFFF}, /* flag 0xB only */
    {0, 0x00, 0x04, 0x00, 0x31, 0xFFFF, 0xFFFF, 0xFFFF}, /* flag 0xD only */
    {0, 0x08, 0x00, 0x00, 0x31, 0xFFFF, 0xFFFF, 0xFFFF}, /* flag 4 only (byte 0, the same bit) */
    {0, 0xFF, 0xFF, 0xFF, 0x32, 0xFFFF, 0xFFFF, 0xFFFF},
    {1, 0x00, 0x00, 0x00, 0x32, 0x36, 0x36, 0x36},
    {1, 0xFF, 0xFF, 0xFF, 0x32, 0x36, 0x36, 0x36},
    {2, 0x00, 0x00, 0x00, 0x32, 0x34, 0x34, 0x34},
    {3, 0xFF, 0xFF, 0xFF, 0x32, 0x34, 0x34, 0x34},
    {4, 0x00, 0x08, 0x00, 0x32, 0x34, 0x34, 0x34},
    {5, 0x00, 0x00, 0x00, 0x32, 0x34, 0x34, 0x34},
    {6, 0x00, 0x00, 0x00, 0x32, 0x35, 0x35, 0x35},
    {7, 0xFF, 0xFF, 0xFF, 0x32, 0x35, 0x35, 0x35},
    {127, 0x00, 0x00, 0x00, 0x32, 0x35, 0x35, 0x35},
    {-1, 0x00, 0x00, 0x00, 0x32, 0x35, 0x35, 0x35},  /* negative: "any other", not the flag path */
    {-1, 0x00, 0x08, 0x00, 0x32, 0x35, 0x35, 0x35},
    {-2, 0x00, 0x00, 0x00, 0x32, 0x35, 0x35, 0x35},
    {-128, 0x00, 0x00, 0x00, 0x32, 0x35, 0x35, 0x35},
};
#define NROWS ((int)(sizeof(ROWS) / sizeof(ROWS[0])))

/* the entry image of a case: the pattern, the byte and the flag bytes installed */
static void make_entry(s8 x, u8 f0, u8 f1, u8 f2) {
    fm_pattern();
    ps1ram[X_OFF] = (u8)x;
    ps1ram[FLAGS_OFF] = f0;
    ps1ram[FLAGS_OFF + 1] = f1;
    ps1ram[FLAGS_OFF + 2] = f2;
    fm_save(&entry);
}

/* the literal image of a row: the entry plus the row's stores */
static void row_image(int r, FmImg *out) {
    fm_copy(out, &entry);
    if (ROWS[r].bc != 0xFFFF) wr16(out->ram, BC_OFF, ROWS[r].bc);
    if (ROWS[r].be != 0xFFFF) wr16(out->ram, BE_OFF, ROWS[r].be);
    if (ROWS[r].c0 != 0xFFFF) wr16(out->ram, C0_OFF, ROWS[r].c0);
    if (ROWS[r].c2 != 0xFFFF) wr16(out->ram, C2_OFF, ROWS[r].c2);
}

static unsigned n_far_run, n_far_rejected;

/* one case: the C against the model's image (entry + model's stores); the rows are compared by `row_image` separately */
static void run_case(const char *what) {
    fm_copy(&want, &entry);
    model(want.ram, F_NONE);
    fm_load(&entry);
    Stage_set_cardon_forest_sound_ids();
    fm_save(&got);
    FT_CHECK(fm_cmp(what, "the C", &want, &got) == 0);
    fm_copy(&model_img, &want);
    n_far_rejected += (unsigned)fm_far_controls(&want, &got, &model_img, &n_far_run);
    fm_load(&entry);
}

void functest_Stage_set_cardon_forest_sound_ids(void) {
    FmImg *saved = &orig; /* its own image: tmp is scratch below and would leave the last change in the RAM for the next test */
    int r, flaw, f, v;
    int rejected[F_COUNT] = {0};

    fm_save(saved);

    /* literal rows: the C and the model against the row's literal image */
    for (r = 0; r < NROWS; r++) {
        static FmImg lit;

        make_entry(ROWS[r].x, ROWS[r].f0, ROWS[r].f1, ROWS[r].f2);
        row_image(r, &lit);
        fm_copy(&want, &entry);
        model(want.ram, F_NONE);
        FT_CHECK(fm_cmp("row vs model", "the model", &lit, &want) == 0);
        fm_load(&entry);
        Stage_set_cardon_forest_sound_ids();
        fm_save(&got);
        FT_CHECK(fm_cmp("row", "the C", &lit, &got) == 0);
        /* each flawed model must differ from the literal image of at least one row */
        for (flaw = 1; flaw < F_COUNT; flaw++) {
            fm_copy(&tmp, &entry);
            model(tmp.ram, flaw);
            if (!fm_equal(&tmp, &lit)) {
                rejected[flaw] = 1;
            }
        }
    }
    for (flaw = 1; flaw < F_COUNT; flaw++) {
        if (!rejected[flaw]) {
            fprintf(stderr, "Stage_set_cardon_forest_sound_ids: flawed model %d is not rejected by the rows\n", flaw);
        }
        FT_CHECK(rejected[flaw]);
    }

    /* the sweep: every value of the byte, four flag bytes */
    for (v = 0; v < 256; v++) {
        static const u8 FB[] = {0x00, 0xFF, 0x08, 0xF7};

        for (f = 0; f < 4; f++) {
            make_entry((s8)v, FB[f] == 0x08 ? 0 : FB[f], FB[f], FB[f] == 0x08 ? 0xFF : FB[f]);
            run_case("sweep");
        }
    }
    /* the byte 0: every value of the flag byte with the neighbours at 0x00 and 0xFF */
    for (f = 0; f < 256; f++) {
        make_entry(0, 0x00, (u8)f, 0x00);
        run_case("flag byte, neighbours 0");
        make_entry(0, 0xFF, (u8)f, 0xFF);
        run_case("flag byte, neighbours FF");
    }
    /* change-then-restore controls: for the byte 0, flipping bit 3 of the second flag byte changes the result, flipping any other bit of the three
     * flag bytes does not */
    for (f = 0; f < 24; f++) {
        FmImg a, b;

        make_entry(0, 0x00, 0x00, 0x00);
        fm_load(&entry);
        Stage_set_cardon_forest_sound_ids();
        fm_save(&a);
        make_entry(0, 0x00, 0x00, 0x00);
        ps1ram[FLAGS_OFF + (f >> 3)] ^= (u8)(0x80 >> (f & 7));
        fm_save(&tmp);
        fm_load(&tmp);
        Stage_set_cardon_forest_sound_ids();
        fm_save(&b);
        /* the stored value in BC differs exactly when the bit is flag 0xC (byte 1, bit 4 from the top) */
        FT_CHECK((rd16(a.ram, BC_OFF) != rd16(b.ram, BC_OFF)) == (f == 12));
    }
    fm_load(&entry);

    FT_CHECK(n_far_run == 2u * (256u * 4u + 512u));
    FT_CHECK(n_far_rejected == n_far_run);
    fm_load(saved);
}
