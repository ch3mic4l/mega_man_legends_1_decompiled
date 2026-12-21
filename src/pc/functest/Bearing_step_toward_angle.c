/* DATA-OK: test fixtures, not game data. The hex literals are angle values (4096 = a full turn), halfword masks and offsets derived by hand from the asm. */
/* Equivalence test of the FAKEMATCH(narrow-latch) `Bearing_step_toward_angle` (src/main/game_80031618.c; m7-card-t9n, m7-of4latch1): the signed step from one angle to another, limited.
 * The asm (Bearing_step_toward_angle.s of the matching build's split), step by step, with a0 = target, a1 = current, a2 = limit (full 32-bit registers, no stack, no memory, no call):
 *   - v1 = a2; a0 = a0 - a1; v0 = a0 << 16; if v0 >= 0 (signed) a1 = a0, else a1 = a0 + 0x1000 [the delay slot of the bgez moves a0 into a1 on both paths];
 *   - a0 = (a1 << 16) >> 16 (arithmetic) [the difference as a signed halfword, t]; if t >= 0x800 goto B;
 *   - A (t < 0x800): v0 = (a2 << 16) >> 16; if !(t < v0) return a2 (v1 still holds a2); else v1 = a1 and return it;
 *   - B (t >= 0x800): v1 = (a2 << 16) >> 16; if (0x1000 - t) < v1 then v1 = a1 - 0x1000 (the delay slot of the bnez, taken or not, executes, but the fall-through overwrites it), else v1 = -a2 (full register);
 *   - the result is (v1 << 16) >> 16 (arithmetic), so a halfword sign-extended.
 * Nothing else is read or written. In the angle domain (the target and current angles 0..0xFFF, the limit 0..0x7FFF) this is: f = (target - current) mod 0x1000 (0..0xFFF); when f < 0x800 the
 * result is f if f is under the limit, else the limit; when f >= 0x800 the way back b = 0x1000 - f is used: the result is -b if b is under the limit, else -limit.
 *
 * Four independent expectations per call: (1) `asm_model()`, the instruction sequence above on 32-bit registers (every input, including values outside the angle domain: negative, above 16
 * bits); (2) `by_construction()`, the angle-domain description above written as a modular distance (no shifts, no halfword casts), used on the domain grid only; (3) a table of literal rows
 * with the results written by hand; (4) flawed models, each of which must be told apart from the real one by at least one case. The memory of the PS1 image is filled with a pattern before all
 * the sweeps and compared once after them (the function has no memory access; a control flips one byte and requires the compare to fail). The function under test is the real compiled C. */
#include "functest.h"

#include "common.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

#define SIGN_BIT (1u << 31) /* a 32-bit value, not an address */

s32 Bearing_step_toward_angle(s32 target, s32 current, s32 limit);

static u8 keep_ram[PS1_RAM_SIZE];

static u32 rng_state = 0x31D5Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

/* sll 16 then sra 16 on a 32-bit register */
static s32 sext16(u32 v) {
    u32 x = v << 16;
    return (s32)x >> 16; /* arithmetic on the signed copy, as sra does */
}

/* the asm on 32-bit registers */
static s32 asm_model(u32 a0, u32 a1, u32 a2) {
    u32 v0, v1, t;

    v1 = a2;
    a0 = a0 - a1;                  /* subu a0, a0, a1 */
    v0 = a0 << 16;                 /* sll v0, a0, 16 */
    if ((s32)v0 >= 0)              /* bgez v0 */
        a1 = a0;                   /* delay slot: addu a1, a0, zero */
    else
        a1 = a0 + 0x1000u;         /* addiu a1, a0, 0x1000 */
    t = (u32)sext16(a1);           /* sll v0, a1, 16; sra a0, v0, 16 */
    if ((s32)t < 0x800) {          /* slti v0, a0, 0x800; beqz v0 -> B */
        v0 = (u32)sext16(a2);      /* sll/sra v0, a2 */
        if ((s32)t < (s32)v0)      /* slt v0, a0, v0; beqz v0 -> end */
            v1 = a1;               /* j end; delay slot addu v1, a1, zero */
        /* else v1 is still a2 */
    } else {
        v1 = (u32)sext16(a2);      /* sll/sra v1, a2 */
        v0 = 0x1000u - t;          /* addiu v0, zero, 0x1000; subu v0, v0, a0 */
        if ((s32)v0 < (s32)v1)     /* slt v0, v0, v1; bnez v0 -> end */
            v1 = a1 - 0x1000u;     /* the bnez delay slot: addiu v1, a1, -0x1000 (kept when taken) */
        else
            v1 = 0u - a2;          /* negu v1, a2 */
    }
    return sext16(v1);             /* sll v0, v1, 16; sra v0, v0, 16 */
}

/* the angle-domain description as a modular distance: target and current in 0..0xFFF, limit in 0..0x7FFF */
static s32 by_construction(s32 target, s32 current, s32 limit) {
    s32 fwd = target - current;
    s32 back;

    while (fwd < 0)
        fwd += 0x1000;
    if (fwd < 0x800)
        return fwd < limit ? fwd : limit;
    back = 0x1000 - fwd;
    return back < limit ? -back : -limit;
}

/* the faults: each is a plausible slip in a rewrite of this function */
enum { F_NOWRAP, F_BACKPOS, F_FWDNEG, F_HALF7FF, F_NOLIMIT_FWD, F_BACK_UNLIMITED, F_SWAP, F_A2_WIDE, F_COUNT };

static s32 flawed(int f, s32 target, s32 current, s32 limit) {
    s32 d = target - current;
    s32 e = d;
    s32 t;
    s32 lim = sext16((u32)limit);

    if (f == F_SWAP) {
        d = current - target;
        e = d;
    }
    if (f != F_NOWRAP && sext16((u32)d) < 0)
        e = d + 0x1000;
    t = sext16((u32)e);
    if (f == F_A2_WIDE)
        lim = limit;
    if (t < (f == F_HALF7FF ? 0x7FF : 0x800)) {
        if (f == F_NOLIMIT_FWD)
            return sext16((u32)e);
        if (t < lim)
            return sext16((u32)e);
        return sext16((u32)(f == F_FWDNEG ? -limit : limit));
    }
    if (f == F_BACK_UNLIMITED)
        return sext16((u32)(e - 0x1000));
    if (0x1000 - t < lim)
        return sext16((u32)(e - 0x1000));
    return sext16((u32)(f == F_BACKPOS ? limit : -limit));
}

typedef struct {
    const char *name;
    s32 target, current, limit;
    s32 result;
} Row;

/* written by hand from the description in the header, not from the model or the C */
static const Row rows[] = {
    {"forward under the limit", 0x020, 0x000, 0x040, 0x020},
    {"forward over the limit", 0x100, 0x000, 0x040, 0x040},
    {"forward, exactly the limit", 0x040, 0x000, 0x040, 0x040},
    {"forward across zero", 0x010, 0xFF0, 0x100, 0x020},
    {"back under the limit", 0x000, 0x010, 0x040, -0x010},
    {"back over the limit", 0x000, 0x100, 0x040, -0x040},
    {"back across zero", 0xFF0, 0x010, 0x100, -0x020},
    {"equal angles", 0x555, 0x555, 0x040, 0x000},
    {"0x7FF forward, large limit", 0x7FF, 0x000, 0x1000, 0x7FF},
    {"0x800 is the way back", 0x800, 0x000, 0x100, -0x100},
    {"0x800, huge limit", 0x800, 0x000, 0x7FFF, -0x800},
    {"0x801 back 0x7FF", 0x801, 0x000, 0x7FFF, -0x7FF},
    {"0xFFF back 1", 0xFFF, 0x000, 0x010, -0x001},
    {"limit 0", 0x123, 0x000, 0x000, 0x000},
    {"limit 0 back", 0x000, 0x123, 0x000, 0x000},
    {"limit 1, forward", 0x400, 0x000, 0x001, 0x001},
    {"limit 1, back", 0x000, 0x400, 0x001, -0x001},
    {"mid angles", 0x900, 0x100, 0x200, -0x200},
    {"mid angles forward", 0xA00, 0x900, 0x200, 0x100},
};

/* the limit at both ends of s16 and one step outside each (the low halfword alone counts, so 0x8000 acts as -0x8000 and -0x8001 as 0x7FFF);
 * by hand from the steps in the header. The construction does not cover a negative or wide limit. */
static const Row limit_rows[] = {
    {"limit 0x7FFF, forward", 0x100, 0x000, 0x7FFF, 0x100},
    {"limit 0x7FFF, back", 0x000, 0x100, 0x7FFF, -0x100},
    {"limit -0x8000, forward", 0x100, 0x000, -0x8000, -0x8000},
    {"limit -0x8000, back (the negated limit wraps)", 0x000, 0x100, -0x8000, -0x8000},
    {"limit 0x8000, forward", 0x100, 0x000, 0x8000, -0x8000},
    {"limit 0x8000, back", 0x000, 0x100, 0x8000, -0x8000},
    {"limit -0x8001, forward", 0x100, 0x000, -0x8001, 0x100},
    {"limit -0x8001, back", 0x000, 0x100, -0x8001, -0x100},
};

static u32 grid_vals(u32 *v) {
    static const u32 edge[] = {0x000, 0x001, 0x002, 0x3FF, 0x400, 0x7FE, 0x7FF, 0x800, 0x801, 0x802, 0xBFF, 0xC00, 0xFFD, 0xFFE, 0xFFF};
    u32 n = 0, i;

    for (i = 0; i < sizeof edge / sizeof edge[0]; i++)
        v[n++] = edge[i];
    for (i = 0x0A7; i < 0x1000; i += 0x0F1)
        v[n++] = i;
    return n;
}

static void check_case(u32 a0, u32 a1, u32 a2, int in_domain) {
    s32 got = Bearing_step_toward_angle((s32)a0, (s32)a1, (s32)a2);
    s32 want = asm_model(a0, a1, a2);
    int ok = got == want;

    if (in_domain && ok)
        ok = want == by_construction((s32)a0, (s32)a1, (s32)a2);
    if (!ok)
        fprintf(stderr, "Bearing_step_toward_angle(0x%X, 0x%X, 0x%X): got %d, asm model %d%s\n", (unsigned)a0, (unsigned)a1, (unsigned)a2, (int)got, (int)want,
                in_domain ? " (and the construction)" : "");
    FT_CHECK(ok);
}

void functest_Bearing_step_toward_angle(void) {
    static const u32 lims[] = {0x000, 0x001, 0x002, 0x010, 0x040, 0x100, 0x7FE, 0x7FF, 0x800, 0x801, 0xFFF, 0x1000, 0x1001, 0x7FFF};
    u32 vals[64], n, i, j, k;
    int detected[F_COUNT] = {0};
    u32 r;

    for (i = 0; i < PS1_RAM_SIZE; i++)
        ps1ram[i] = (u8)((i * 131u + 11u) >> 4);
    memcpy(keep_ram, ps1ram, PS1_RAM_SIZE);

    /* (3) the literal rows: the by-hand result against the C, the asm model and the construction */
    for (r = 0; r < sizeof rows / sizeof rows[0]; r++) {
        s32 got = Bearing_step_toward_angle(rows[r].target, rows[r].current, rows[r].limit);
        int ok = got == rows[r].result && asm_model((u32)rows[r].target, (u32)rows[r].current, (u32)rows[r].limit) == rows[r].result &&
                 by_construction(rows[r].target, rows[r].current, rows[r].limit) == rows[r].result;

        if (!ok)
            fprintf(stderr, "Bearing_step_toward_angle row \"%s\": got %d want %d\n", rows[r].name, (int)got, (int)rows[r].result);
        FT_CHECK(ok);
    }

    for (r = 0; r < sizeof limit_rows / sizeof limit_rows[0]; r++) {
        const Row *row = &limit_rows[r];
        s32 got = Bearing_step_toward_angle(row->target, row->current, row->limit);

        if (got != row->result)
            fprintf(stderr, "Bearing_step_toward_angle row \"%s\": got %d want %d\n", row->name, (int)got, (int)row->result);
        FT_CHECK(got == row->result && asm_model((u32)row->target, (u32)row->current, (u32)row->limit) == row->result);
    }

    /* the angle domain: a grid of targets x currents x limits, the C against the asm model and the construction; the flawed models are run on the same cases */
    n = grid_vals(vals);
    for (i = 0; i < n; i++)
        for (j = 0; j < n; j++)
            for (k = 0; k < sizeof lims / sizeof lims[0]; k++) {
                int f;

                check_case(vals[i], vals[j], lims[k], 1);
                for (f = 0; f < F_COUNT; f++)
                    if (flawed(f, (s32)vals[i], (s32)vals[j], (s32)lims[k]) != asm_model(vals[i], vals[j], lims[k]))
                        detected[f] = 1;
            }
    /* every target-current pair of a dense scan with one limit that is neither small nor large */
    for (i = 0; i < 0x1000; i += 7)
        for (j = 0; j < 0x1000; j += 11)
            check_case(i, j, 0x123, 1);

    /* outside the domain (the registers are 32 bits): negative angles, angles above 16 bits, negative and wide limits; the C against the asm model only */
    {
        static const u32 odd[] = {0x8000u, 0x7FFFu, 0xFFFF8000u, 0xFFFFFFFFu, 0xFFFFF000u, 0x10000u, 0x10800u, 0x1FFFFu, SIGN_BIT, 0x7FFFFFFFu, 0x00018000u, 0xFFFE0000u, 0x1000u, 0x1800u, 0x2000u};
        u32 oi, oj, ok2;

        for (oi = 0; oi < sizeof odd / sizeof odd[0]; oi++)
            for (oj = 0; oj < sizeof odd / sizeof odd[0]; oj++)
                for (ok2 = 0; ok2 < sizeof odd / sizeof odd[0]; ok2++) {
                    int f;

                    check_case(odd[oi], odd[oj], odd[ok2], 0);
                    for (f = 0; f < F_COUNT; f++)
                        if (flawed(f, (s32)odd[oi], (s32)odd[oj], (s32)odd[ok2]) != asm_model(odd[oi], odd[oj], odd[ok2]))
                            detected[f] = 1;
                }
    }
    for (i = 0; i < 200000; i++) {
        u32 a0 = rng(), a1 = rng(), a2 = rng();

        if (i % 4 == 1) {
            a0 &= 0xFFF;
            a1 &= 0xFFF;
            a2 &= 0x7FFF;
        } else if (i % 4 == 2) {
            a0 &= 0x1FFFF;
            a1 &= 0x1FFFF;
            a2 &= 0x1FFFF;
        } else if (i % 4 == 3) {
            a2 = (u32)sext16(a2); /* a signed halfword limit, negative half of the time */
        }
        check_case(a0, a1, a2, 0);
    }

    /* (4) every fault was told apart from the real result by at least one case above */
    for (i = 0; i < F_COUNT; i++) {
        if (!detected[i])
            fprintf(stderr, "Bearing_step_toward_angle: flawed model %u not told apart from the real one\n", (unsigned)i);
        FT_CHECK(detected[i]);
    }

    /* no memory access: the image is as it was; a control: one byte flipped must make the compare fail, flipped back it passes */
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);
    ps1ram[PS1_RAM_SIZE / 2] ^= 1;
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) != 0);
    ps1ram[PS1_RAM_SIZE / 2] ^= 1;
    FT_CHECK(memcmp(ps1ram, keep_ram, PS1_RAM_SIZE) == 0);
    memset(ps1ram, 0, PS1_RAM_SIZE);
}
