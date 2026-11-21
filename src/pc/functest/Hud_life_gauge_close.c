/* DATA-OK: synthetic byte images and literal assembly truth-table cases.
 * The 76-byte asm loads unsigned BBD87 and exits when it is 1. Otherwise it
 * subtracts 1 from unsigned BBD85, compares the result unsigned with 2, and
 * only on success stores byte 3 to BBD85, then byte 6 to BBD81. No calls.
 * Literal rows check the complete RAM/scratch image; all 256 x 256 control
 * byte pairs check a 64-byte window against a separate equality-based model.
 * The timeout byte is varied too, so a missing/wrong-width store is visible. */
#include "fullmem.h"
#include "actorhelpers.h"

#define BASE 0xBBD60u
#define N 64u
#define PHASE (0xBBD81u - BASE)
#define MODE (0xBBD85u - BASE)
#define GATE (0xBBD87u - BASE)

static FmImg entry, want, got, control;

static void model(u8 *p) {
    if (p[GATE] == 1)
        return;
    if (p[MODE] == 1 || p[MODE] == 2) {
        p[MODE] = 3;
        p[PHASE] = 6;
    }
}

void functest_Hud_life_gauge_close(void) {
    static const struct { u8 gate, mode, phase, out_mode, out_phase; } rows[] = {
        {1, 1, 0xA7, 1, 0xA7}, {1, 2, 0x5A, 2, 0x5A},
        {0, 0, 0xA7, 0, 0xA7}, {0, 1, 0xA7, 3, 6},
        {0, 2, 0x5A, 3, 6}, {0, 3, 0xA7, 3, 0xA7},
        {2, 1, 0x39, 3, 6}, {255, 2, 0x91, 3, 6},
        {255, 255, 0x47, 255, 0x47}
    };
    u8 expected[N];
    unsigned i, gate, mode, controls = 0;
    fm_save(&entry);
    fm_pattern();
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
        ps1ram[BASE + GATE] = rows[i].gate;
        ps1ram[BASE + MODE] = rows[i].mode;
        ps1ram[BASE + PHASE] = rows[i].phase;
        fm_save(&want);
        want.ram[BASE + MODE] = rows[i].out_mode;
        want.ram[BASE + PHASE] = rows[i].out_phase;
        memcpy(expected, ps1ram + BASE, N);
        model(expected);
        FT_CHECK(memcmp(expected, want.ram + BASE, N) == 0);
        Hud_life_gauge_close();
        fm_save(&got);
        FT_CHECK(fm_cmp("Hud_life_gauge_close", "literal", &want, &got) == 0);
        fm_copy(&control, &got);
        FT_CHECK(fm_far_controls(&want, &got, &control, &controls) == 2);
    }
    FT_CHECK(controls != 0);
    for (gate = 0; gate < 256; ++gate) {
        for (mode = 0; mode < 256; ++mode) {
            for (i = 0; i < N; ++i)
                ps1ram[BASE + i] = (u8)(i * 73 + gate * 11 + mode * 29);
            ps1ram[BASE + GATE] = (u8)gate;
            ps1ram[BASE + MODE] = (u8)mode;
            memcpy(expected, ps1ram + BASE, N);
            model(expected);
            Hud_life_gauge_close();
            if (memcmp(expected, ps1ram + BASE, N) != 0) {
                FT_CHECK(0);
                fm_load(&entry);
                return;
            }
            FT_CHECK(1);
        }
    }
    fm_load(&entry);
}
