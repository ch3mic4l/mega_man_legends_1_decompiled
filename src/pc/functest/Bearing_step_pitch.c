/* DATA-OK: synthetic vectors, residuals and limits; the expected steps are worked out by hand from the asm. */
/* Test of main `Bearing_step_pitch` (src/main/game_80031618.c, MATCHING; the pitch step, proposed `Bearing_step_pitch`), written for
 * m7-mainname15fix r1, where its two compares were rewritten on u32 (`(u32)(s32)lim << 1`, `(u32)(s32)step << 1`, extentlint).
 * The asm: d = (Math_pitch_between_positions(a, b) - base) & 0xFFF (the elevation, game_8002D004.c, called for real here: the test fixes a and b,
 * reads the elevation E once and picks base = E - d for each residual d); step = lim; d < 0x800 and d < (lim << 1) as an unsigned
 * word (sltu: a negative lim gives a huge bound): step = d; else d >= 0x800 and 0x1000 - d < (step << 1) unsigned: step = 0x1000 - d;
 * d < 0x801 returns step sign-extended from a halfword, else -step sign-extended from a halfword. Every residual at and around
 * the bounds (0, the limit, 0x800, 0x801, 0x1000 - the limit, 0xFFF) is crossed with positive, zero and negative limits; the
 * test calls the production function (the generated wrap forwards with ft_gen_hook NULL). */
#include "functest.h"
#include "psyq/libgte.h"

s32 Bearing_step_pitch(SVECTOR *a, SVECTOR *b, s16 base, s16 lim);
s32 Math_pitch_between_positions(void *from, void *to);

static s32 expect(u32 d, s16 lim) {
    s16 step = lim;
    u32 bound = (u32)((long long)lim * 2);
    if (d < 0x800 && d < bound) {
        step = (s16)d;
    } else if (d >= 0x800 && 0x1000 - d < (u32)((long long)step * 2)) {
        step = (s16)(0x1000 - d);
    }
    if (d < 0x801) return step;
    return (s16)-step;
}

void functest_Bearing_step_pitch(void) {
    static const s16 lims[] = {0, 1, 0x20, 0x40, 0x3FF, 0x400, 0x401, 0x7FF, 0x800, 0x7FFF, -1, -0x40, -0x8000};
    static const u32 fixed[] = {0, 1, 0x3F, 0x40, 0x41, 0x7F, 0x80, 0x81, 0x7FE, 0x7FF, 0x800, 0x801, 0x802, 0xBFF, 0xC00,
                                0xF7F, 0xF80, 0xF81, 0xFBF, 0xFC0, 0xFC1, 0xFFE, 0xFFF};
    SVECTOR a = {0x100, -0x80, 0x200, 0}, b = {-0x300, 0x500, 0x700, 0};
    s32 e = Math_pitch_between_positions(&a, &b);
    unsigned li, di, k;
    unsigned taken_d = 0, taken_rev = 0, kept = 0, negated = 0;
    for (li = 0; li < sizeof(lims) / sizeof(lims[0]); li++) {
        s16 lim = lims[li];
        u32 ds[sizeof(fixed) / sizeof(fixed[0]) + 6];
        unsigned nd = 0;
        for (di = 0; di < sizeof(fixed) / sizeof(fixed[0]); di++) ds[nd++] = fixed[di];
        /* the bounds of this limit: 2 * lim - 1, 2 * lim and 0x1000 - (2 * lim - 1), 0x1000 - 2 * lim, masked */
        for (k = 0; k < 2; k++) {
            ds[nd++] = (u32)(lim * 2 - (s32)k) & 0xFFF;
            ds[nd++] = (u32)(0x1000 - lim * 2 + (s32)k) & 0xFFF;
            ds[nd++] = (u32)(lim + (s32)k) & 0xFFF;
        }
        for (di = 0; di < nd; di++) {
            u32 d = ds[di];
            s16 base = (s16)(e - (s32)d);
            s32 want = expect(d, lim), got;
            FT_CHECK((u32)((e - base) & 0xFFF) == d);
            got = Bearing_step_pitch(&a, &b, base, lim);
            FT_CHECK(got == want);
            if (d < 0x800 && d < (u32)((long long)lim * 2)) taken_d++;
            else if (d >= 0x800 && 0x1000 - d < (u32)((long long)lim * 2)) taken_rev++;
            else kept++;
            if (d >= 0x801) negated++;
        }
    }
    /* the literal rows, by hand: lim 0x40 */
    FT_CHECK(expect(0x10, 0x40) == 0x10 && expect(0x7F, 0x40) == 0x7F && expect(0x80, 0x40) == 0x40);
    FT_CHECK(expect(0xFF0, 0x40) == -0x10 && expect(0xF81, 0x40) == -0x7F && expect(0xF80, 0x40) == -0x40);
    FT_CHECK(expect(0x800, 0x40) == 0x40 && expect(0x801, 0x40) == -0x40 && expect(0x7FF, -1) == 0x7FF);
    FT_CHECK(taken_d > 0 && taken_rev > 0 && kept > 0 && negated > 0);
}
