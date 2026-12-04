/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, table values and grey levels derived by hand from the asm. */
/* Equivalence test of the FUNCTIONAL `Stage_fade_step` (src/main/game_80043F34.c): the per-frame step of the stage fade-effect record (the play path's stop after
 * StgFx_step_effect, m7-userpath21). The asm is Stage_fade_step.s of the matching build's split. With R the record (a0), c = (s8)R[0xD] * 8 (a byte offset into the
 * three 8-byte-entry tables A = D_8008A1A8, C = D_8008A1C8, E = D_8008A1E8, whose entries hold halfwords at +0, +2, +4 (A) or +0 and a byte at +2 (E)),
 * u = the halfword R+0x44, w = the halfword R+0x46, t = the halfword R+0x3E, the function
 *
 *   - jumps by k = R[3] & 0xF: 1, 2, 4, 5, 6 have their own code, every other value (0, 3, 7..15) is the "default" kind;
 *   - every kind starts alike: u = u + w, t = t + u (16-bit wraps, stored), then reads the signed halfwords S44 = u and S3E = t;
 *   - default: S44 > 0: level a = 0x80. Else: S3E < A[c+0] (signed): the END (below). Else w = 0, u = A[c+2] (unsigned), and a = 0x80 when A[c+4] < t (reloaded),
 *     else a = ((t - A[c+0]) << 7) / t (signed division toward zero; a zero divisor is the original's break trap, not run). A negative a becomes 0;
 *   - 1: S3E <= 0: END. Else with L = C[c+0]: a = 0x80 when S44 > 0 or L < S3E, else a = 0x60 - ((L - S3E) << 7) / L; a >= 0x100 becomes 0xFF, a < 0 becomes 0;
 *   - 2: S44 <= 0: END. Else a = 0x80; when E[c+0] < S3E: R[0xA] += E[c+2] (byte), a = 0x80 - R[0xA] when R[0xA] <= 0x80, else 0;
 *   - 4: a = 0x80. When S44 <= 0: S3E < 0x64: t = 0, R[8]++; then w = 0, u = -0x14, and a = (s16)t >> 3 when (s16)t <= 0x400, else 0x80 (no clamp);
 *   - 5: S44 < 0x82: R[0xA]++. R[0xA] >= 8: R[0xA] = 8, R[8]++. v = 8 - R[0xA]; the word R+0x40 = (v << 4) | (v << 12) | 0x02000000 | (v << 20) (no matrix change before);
 *   - 6: a = 0x80; S3E >= 0x801: R[0xA] += 0xA, a = 0x80 - R[0xA] when R[0xA] <= 0x80, else 0. The word R+0x40 is stored; a == 0: t = 0, R[8]++;
 *   - the kinds but 5 store the word R+0x40 = a | (a << 8) | 0x02000000 | (a << 16);
 *   - END (default, 1 and 2 only): t = 0, R[8]++, and nothing else (no colour, no matrix);
 *   - every other path ends the same way: R[0xB]++ (n), the words at +0x18, +0x20, +0x28 are 0x1000, those at +0x1C, +0x24, +0x2C, +0x30, +0x34 zero, then the
 *     halfwords at +0x28, +0x20, +0x18 are t, and RotMatrixY((n & 0xFF) << 7, R+0x18) rotates that matrix about Y.
 *
 * The one callee, RotMatrixY, runs for real (the libgte HLE, tested by pc-gtemat against Redux): the literal rows use counters whose angle is a multiple of 0x400, where
 * the result is exact whatever the sine table (a quarter turn exchanges the rows), so the expectation is literal; the random cases compare with the model, which calls
 * RotMatrixY with its own angle on its own matrix, so a wrong angle, matrix address or content in the C shows.
 *
 * Two independent expectations: (1) the literal rows `rows` and `qrows`: every field after the call as a number, the expected complete RAM image being the initial
 * image plus exactly those stores, compared byte for byte with the C's result and with the model's (all 2 MiB; a stray store in either is a difference, and
 * `fi_control` applies one to both and the literal comparison must reject it); (2) `model()`, the asm in its access order (the signed halfword reads, the table
 * reads after the stores), run on the same start image before the C: the whole image for the literal rows and for 6,000 seeded random cases (the record at random
 * words of RAM, also overlapping the tables it reads and the matrix it writes). Not run: a zero divisor of the default kind (the original traps). */
#include "functest.h"
#include "fullimg.h"
#include "fullmem.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "runtime.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct StgInitRec; /* defined in src/main/game_80043F34.c; the test passes its PS1 RAM address */
void Stage_fade_step(struct StgInitRec *fx);

#define TA 0x8A1A8u /* D_8008A1A8 */
#define TC 0x8A1C8u /* D_8008A1C8 */
#define TE 0x8A1E8u /* D_8008A1E8 */

/* The deliberately flawed asm-order models: each is the model with one access order or width changed the way a careless reading of the asm would; the equivalence checks must reject every one
 * (it must differ from the C, and from the literal image on the rows). F_NONE is the model itself. */
enum {
    F_NONE,
    F_S44_EARLY,      /* S44 read before the u + w store (the asm reads it after) */
    F_UNSIGNED_S3E,   /* kind 1: the S3E <= 0 test unsigned */
    F_TABLE_EARLY,    /* the table halfwords read before the record's stores (the asm reads them after, so a record overlapping a table changes what is read) */
    F_K4_STALE,       /* kind 4: the level after the reset uses the old t instead of the reloaded halfword */
    F_END_TAIL,       /* the END path also runs the matrix tail */
    F_NOCLAMP0,       /* the default kind: a negative level is not set to 0 */
    F_F0D_UNSIGNED,   /* the table index byte f0D read unsigned */
    F_K5_NOCLAMP,     /* kind 5: R[0xA] left as it is instead of set to 8 once it reaches 8 */
    F_NFLAW
};
static int flaw;
#define TSNAP_LO (TA - 0x400u)
#define TSNAP_LEN (0x40u + 0x800u)
static u8 tsnap[TSNAP_LEN];

static u32 rdhu(u32 off) {
    u16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
static s32 rdhs(u32 off) {
    s16 v;

    memcpy(&v, ps1ram + off, 2);
    return v;
}
/* the table reads of the model: the live image, or (F_TABLE_EARLY) the image snapshotted before the record's stores */
static u32 trd16u(u32 off) {
    u16 v;

    if (flaw == F_TABLE_EARLY && off >= TSNAP_LO && off + 2 <= TSNAP_LO + TSNAP_LEN) {
        memcpy(&v, tsnap + (off - TSNAP_LO), 2);
        return v;
    }
    return rdhu(off);
}
static s32 trd16s(u32 off) {
    return (s16)trd16u(off);
}
static u32 trd8(u32 off) {
    if (flaw == F_TABLE_EARLY && off >= TSNAP_LO && off < TSNAP_LO + TSNAP_LEN)
        return tsnap[off - TSNAP_LO];
    return ps1ram[off];
}
static void wr16(u32 off, u32 v) {
    u16 h = (u16)v;

    memcpy(ps1ram + off, &h, 2);
}
static void wr32(u32 off, u32 v) {
    memcpy(ps1ram + off, &v, 4);
}
static u32 rng_state = 0x4441Cu;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

typedef struct {
    unsigned n_cases, n_trap, n_kind[8], n_end, n_tail, n_ov, n_f0d_big, n_far, n_far_ok, n_untouched;
} Counts;
static Counts ct;


/* the colour word of the level a (the asm's sll/or sequence) */
static void model_color(u32 rec, s32 a2) {
    wr32(rec + 0x40, (u32)a2 | (((u32)a2 << 8) | 0x02000000u) | ((u32)a2 << 16));
}
static void model_tail(u32 rec) {
    u32 n = ps1ram[rec + 0xB], v;

    wr32(rec + 0x18, 0x1000);
    wr32(rec + 0x20, 0x1000);
    wr32(rec + 0x28, 0x1000);
    v = rdhu(rec + 0x3E);
    wr32(rec + 0x1C, 0);
    wr32(rec + 0x24, 0);
    wr32(rec + 0x2C, 0);
    wr32(rec + 0x30, 0);
    wr32(rec + 0x34, 0);
    n++;
    ps1ram[rec + 0xB] = (u8)n;
    wr16(rec + 0x28, v);
    wr16(rec + 0x20, v);
    wr16(rec + 0x18, v);
    RotMatrixY((s32)((n & 0xFF) << 7), (MATRIX *)(ps1ram + rec + 0x18));
}
static void model_end(u32 rec) {
    u32 v = ps1ram[rec + 8];

    wr16(rec + 0x3E, 0);
    ps1ram[rec + 8] = (u8)(v + 1);
}

/* Stage_fade_step.s: the asm in its order, on the image in ps1ram; returns 1 when the original would trap (zero divisor), then ps1ram is unspecified. `flaw` selects one of the flawed variants */
static int model(u32 rec) {
    u32 a0 = rec + 0x44, v0, v1, k = ps1ram[rec + 3] & 0xF;
    s32 s44, s3e, c, a2, lim;
    s32 s44_early = rdhs(a0);

    if (flaw == F_TABLE_EARLY)
        memcpy(tsnap, ps1ram + TSNAP_LO, TSNAP_LEN);
    v0 = (rdhu(a0) + rdhu(a0 + 2)) & 0xFFFF;
    wr16(a0, v0);
    v1 = (rdhu(rec + 0x3E) + v0) & 0xFFFF;
    wr16(rec + 0x3E, v1);
    s44 = flaw == F_S44_EARLY ? s44_early : rdhs(a0);
    s3e = (s16)v1;
    c = flaw == F_F0D_UNSIGNED ? (s32)ps1ram[rec + 0xD] * 8 : (s32)(s8)ps1ram[rec + 0xD] * 8;
    if (flaw == F_NONE)
        ct.n_kind[k < 7 && k != 3 ? k : 0]++;
    switch (k < 7 ? k : 0) {
    case 1: {
        if (flaw == F_UNSIGNED_S3E ? (u32)s3e == 0 : s3e <= 0)
            goto end;
        lim = trd16s(TC + c);
        if (rdhs(a0) > 0 || lim < s3e) {
            a2 = 0x80;
        } else {
            if (lim == 0)
                return 1; /* only a flawed variant gets here: the original would trap */
            a2 = 0x60 - (s32)(((u32)(lim - s3e)) << 7) / lim;
        }
        if (a2 >= 0x100)
            a2 = 0xFF;
        if (a2 < 0)
            a2 = 0;
        model_color(rec, a2);
        break;
    }
    case 2: {
        if (s44 <= 0)
            goto end;
        a2 = 0x80;
        if (trd16s(TE + c) < s3e) {
            v0 = ps1ram[rec + 0xA] + trd8(TE + 2 + c);
            ps1ram[rec + 0xA] = (u8)v0;
            v1 = v0 & 0xFF;
            a2 = v1 < 0x81 ? 0x80 - (s32)v1 : 0;
        }
        model_color(rec, a2);
        break;
    }
    case 4: {
        a2 = 0x80;
        if (s44 <= 0) {
            if (s3e < 0x64) {
                v0 = ps1ram[rec + 8];
                wr16(rec + 0x3E, 0);
                ps1ram[rec + 8] = (u8)(v0 + 1);
            }
            wr16(a0 + 2, 0);
            wr16(a0, (u32)-0x14);
            v1 = rdhu(rec + 0x3E);
            if (flaw == F_K4_STALE)
                v1 = (u32)(u16)s3e;
            a2 = (s16)v1 < 0x401 ? (s32)((s16)v1 >> 3) : 0x80;
        }
        model_color(rec, a2);
        break;
    }
    case 5: {
        if (s44 < 0x82)
            ps1ram[rec + 0xA] = (u8)(ps1ram[rec + 0xA] + 1);
        if (ps1ram[rec + 0xA] >= 8) {
            v0 = ps1ram[rec + 8];
            ps1ram[rec + 0xA] = flaw == F_K5_NOCLAMP ? ps1ram[rec + 0xA] : 8;
            ps1ram[rec + 8] = (u8)(v0 + 1);
        }
        v1 = 8 - ps1ram[rec + 0xA];
        v0 = (v1 << 12) | 0x02000000u;
        v0 |= v1 << 4;
        wr32(rec + 0x40, v0 | (v1 << 20));
        break;
    }
    case 6: {
        a2 = 0x80;
        if (s3e >= 0x801) {
            v0 = ps1ram[rec + 0xA] + 0xA;
            v1 = v0 & 0xFF;
            ps1ram[rec + 0xA] = (u8)v0;
            a2 = v1 < 0x81 ? 0x80 - (s32)v1 : 0;
        }
        model_color(rec, a2);
        if (a2 == 0) {
            v0 = ps1ram[rec + 8];
            wr16(rec + 0x3E, 0);
            ps1ram[rec + 8] = (u8)(v0 + 1);
        }
        break;
    }
    default: {
        a2 = 0x80;
        if (s44 <= 0) {
            lim = trd16s(TA + c);
            if (s3e < lim)
                goto end;
            wr16(a0 + 2, 0);
            wr16(a0, trd16u(TA + 2 + c));
            v1 = (u32)rdhs(rec + 0x3E);
            if (trd16s(TA + 4 + c) < (s32)v1) {
                a2 = 0x80;
            } else {
                if ((s32)v1 == 0)
                    return 1;
                a2 = (s32)(((u32)((s32)v1 - lim)) << 7) / (s32)v1;
            }
        }
        if (a2 < 0 && flaw != F_NOCLAMP0)
            a2 = 0;
        model_color(rec, a2);
        break;
    }
    }
    if (flaw == F_NONE)
        ct.n_tail++;
    model_tail(rec);
    return 0;
end:
    if (flaw == F_NONE)
        ct.n_end++;
    model_end(rec);
    if (flaw == F_END_TAIL)
        model_tail(rec);
    return 0;
}

/* the starting record and tables */
typedef struct {
    u8 f03, f08, f0A, f0B, f0D;
    u16 f3E, f44, f46;
    s16 a8;
    u16 aa;
    s16 ac, c8, e8;
    u8 ea;
} Start;

#define TABW 0x400

static void set_start(u32 rec, const Start *s, u32 fill_tables) {
    u32 i;
    s32 c = (s32)(s8)s->f0D * 8;

    if (fill_tables) {
        for (i = 0; i < 2 * TABW; i += 4)
            wr32(TA - TABW + i, rng());
    }
    for (i = 0; i < 0x48; i++)
        ps1ram[rec + i] = 0x5A;
    wr16(TA + c, (u32)s->a8);
    wr16(TA + 2 + c, s->aa);
    wr16(TA + 4 + c, (u32)s->ac);
    wr16(TC + c, (u32)s->c8);
    wr16(TE + c, (u32)s->e8);
    ps1ram[TE + 2 + c] = s->ea;
    ps1ram[rec + 3] = s->f03;
    ps1ram[rec + 8] = s->f08;
    ps1ram[rec + 0xA] = s->f0A;
    ps1ram[rec + 0xB] = s->f0B;
    ps1ram[rec + 0xD] = s->f0D;
    wr16(rec + 0x3E, s->f3E);
    wr32(rec + 0x40, 0x11223344u);
    wr16(rec + 0x44, s->f44);
    wr16(rec + 0x46, s->f46);
}

/* whole RAM and scratchpad: the base (pattern fill, the sine table), the entry image of a run, the results of the C and the model, the literal image, a flawed model's result */
static FmImg im_base, im_entry, im_c, im_m, im_want, im_f;
static unsigned fail_rows;
static unsigned rej[F_NFLAW], flawruns[F_NFLAW];

/* runs the model, then the C, from the entry image (the whole RAM and scratchpad, taken now); fills im_m and im_c (whole images); the entry image is put back after each run; returns 1 when
 * the model trapped */
static int run_both(u32 rec) {
    int trap;

    fm_save(&im_entry);
    flaw = F_NONE;
    trap = model(rec);
    fm_save(&im_m);
    fm_load(&im_entry);
    if (trap)
        return 1;
    Stage_fade_step((struct StgInitRec *)(ps1ram + rec));
    fm_save(&im_c);
    fm_load(&im_entry);
    return 0;
}

/* a flawed model on the entry image: counted as rejected when it traps or its whole result differs from the C's (im_c, filled by run_both); the entry image is put back */
static void run_flawed(u32 rec, int f) {
    int trap;

    flaw = f;
    trap = model(rec);
    flaw = F_NONE;
    fm_save(&im_f);
    fm_load(&im_entry);
    flawruns[f]++;
    if (trap || !fm_equal(&im_f, &im_c))
        rej[f]++;
}

/* the literal expectation of the untouched bytes: outside the record window [rec, rec + 0x48) the C image equals the entry image everywhere (RAM and scratchpad) */
static int untouched_ok(const FmImg *e, const FmImg *c, u32 rec) {
    if (memcmp(e->ram, c->ram, rec) != 0 || memcmp(e->ram + rec + 0x48, c->ram + rec + 0x48, PS1_RAM_SIZE - rec - 0x48) != 0)
        return 0;
    return memcmp(e->scr, c->scr, PS1_SCRATCH_SIZE) == 0;
}

/* a literal row: the start values, and the values after the call */
typedef struct {
    const char *name;
    u32 rec;
    Start s;
    u16 e3E, e44, e46;
    u8 e08, e0A;
    int has40;
    u32 e40;
    int tail; /* the matrix end ran (R[0xB] + 1 and the matrix) */
    int qk;   /* the quarter turns of the angle ((R[0xB] + 1) * 128 / 0x400, mod 4), when the row's counter is a multiple of 8 */
} Row;

#define T0 .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = 0, .ea = 0

static const Row rows[] = {
    /* default kind (k = 0, 3, 7..15) */
    {.name = "default: S44 > 0: level 0x80", .rec = 0x00120000, .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 31, .f0D = 1, .f3E = 10, .f44 = 5, .f46 = 3, T0},
     .e3E = 18, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "kind 3 is the default", .rec = 0x00120100, .s = {.f03 = 3, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 5, .f46 = 3, T0},
     .e3E = 18, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "kind 7 is the default", .rec = 0x00120200, .s = {.f03 = 7, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 5, .f46 = 3, T0},
     .e3E = 18, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "kind 0xFA (high nibble ignored, A is the default)", .rec = 0x00120300,
     .s = {.f03 = 0xFA, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 5, .f46 = 3, T0}, .e3E = 18, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1},
    {.name = "kind 0x13 (high nibble ignored: 3, the default)", .rec = 0x00120400,
     .s = {.f03 = 0x13, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 5, .f46 = 3, T0}, .e3E = 18, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1},
    {.name = "default: S44 <= 0, S3E 5 < limit 20: END", .rec = 0x00120500,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 0xFFFB, .f46 = 0, .a8 = 20, .aa = 0, .ac = 0, .c8 = 0, .e8 = 0, .ea = 0}, .e3E = 0,
     .e44 = 0xFFFB, .e46 = 0, .e08 = 4, .e0A = 9, .has40 = 0, .tail = 0},
    {.name = "default: restart, a = (27 - 20) * 128 / 27 = 33; f46 cleared, f44 = table", .rec = 0x00120600,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 30, .f44 = 0xFFFB, .f46 = 2, .a8 = 20, .aa = 7, .ac = 100, .c8 = 0, .e8 = 0, .ea = 0}, .e3E = 27,
     .e44 = 7, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02212121, .tail = 1},
    {.name = "default: upper bound 10 < 25: level 0x80", .rec = 0x00120700,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 30, .f44 = 0xFFFB, .f46 = 0, .a8 = 20, .aa = 7, .ac = 10, .c8 = 0, .e8 = 0, .ea = 0}, .e3E = 25,
     .e44 = 7, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "default: negative level (S3E -10, limit -50, quotient -512) is 0", .rec = 0x00120800,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 0xFFFB, .f44 = 0xFFFB, .f46 = 0, .a8 = -50, .aa = 9, .ac = 0, .c8 = 0, .e8 = 0, .ea = 0},
     .e3E = 0xFFF6, .e44 = 9, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02000000, .tail = 1},
    {.name = "default: level 256 is not clamped (0x03010100)", .rec = 0x00120900,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 105, .f44 = 0xFFFB, .f46 = 0, .a8 = -100, .aa = 0x1234, .ac = 300, .c8 = 0, .e8 = 0, .ea = 0},
     .e3E = 100, .e44 = 0x1234, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x03010100, .tail = 1},
    {.name = "default: S3E equals the limit: not END, level 0", .rec = 0x00120A00,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 25, .f44 = 0xFFFB, .f46 = 0, .a8 = 20, .aa = 0, .ac = 100, .c8 = 0, .e8 = 0, .ea = 0}, .e3E = 20,
     .e44 = 0, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02000000, .tail = 1},
    {.name = "default: f0D = -1 reads the entry 8 bytes before (tables at index -1)", .rec = 0x00120B00,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 0xFF, .f3E = 30, .f44 = 0xFFFB, .f46 = 2, .a8 = 20, .aa = 7, .ac = 100, .c8 = 0, .e8 = 0, .ea = 0}, .e3E = 27,
     .e44 = 7, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02212121, .tail = 1},
    {.name = "default: u + w = 0x8000 is negative: the table path (and S3E < limit: END)", .rec = 0x00120C00,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 30, .f44 = 0x7FFF, .f46 = 1, .a8 = 20, .aa = 7, .ac = 100, .c8 = 0, .e8 = 0, .ea = 0}, .e3E = 0,
     .e44 = 0x8000, .e46 = 1, .e08 = 4, .e0A = 9, .has40 = 0, .tail = 0},
    {.name = "default: S44 = 0 takes the table path: a = (30 - 20) * 128 / 30 = 42", .rec = 0x00120D00,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 30, .f44 = 0, .f46 = 0, .a8 = 20, .aa = 0x55, .ac = 100, .c8 = 0, .e8 = 0, .ea = 0}, .e3E = 30,
     .e44 = 0x55, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x022A2A2A, .tail = 1},
    /* kind 1 */
    {.name = "k1: S3E = 0: END", .rec = 0x00121000, .s = {.f03 = 1, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 0, .f44 = 0, .f46 = 0, T0}, .e3E = 0, .e44 = 0, .e46 = 0,
     .e08 = 4, .e0A = 9, .has40 = 0, .tail = 0},
    {.name = "k1: S3E negative: END", .rec = 0x00121100, .s = {.f03 = 1, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 0xFFF0, .f44 = 0xFFFF, .f46 = 0, T0}, .e3E = 0,
     .e44 = 0xFFFF, .e46 = 0, .e08 = 4, .e0A = 9, .has40 = 0, .tail = 0},
    {.name = "k1: S44 > 0: level 0x80", .rec = 0x00121200,
     .s = {.f03 = 1, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 1, .f46 = 1, .a8 = 0, .aa = 0, .ac = 0, .c8 = 50, .e8 = 0, .ea = 0}, .e3E = 12, .e44 = 2,
     .e46 = 1, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "k1: bound 10 < S3E 15: level 0x80", .rec = 0x00121300,
     .s = {.f03 = 1, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 20, .f44 = 0xFFFB, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 10, .e8 = 0, .ea = 0}, .e3E = 15,
     .e44 = 0xFFFB, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "k1: a = 0x60 - (50 - 20) * 128 / 50 = 20", .rec = 0x00121400,
     .s = {.f03 = 1, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 25, .f44 = 0xFFFB, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 50, .e8 = 0, .ea = 0}, .e3E = 20,
     .e44 = 0xFFFB, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02141414, .tail = 1},
    {.name = "k1: S44 = 0 takes the division too", .rec = 0x00121500,
     .s = {.f03 = 1, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 20, .f44 = 0, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 50, .e8 = 0, .ea = 0}, .e3E = 20, .e44 = 0,
     .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02141414, .tail = 1},
    {.name = "k1: negative level (96 - 126) is 0", .rec = 0x00121600,
     .s = {.f03 = 1, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 2, .f44 = 0xFFFF, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 100, .e8 = 0, .ea = 0}, .e3E = 1,
     .e44 = 0xFFFF, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02000000, .tail = 1},
    {.name = "k1: bound equals S3E (not less): a = 0x60", .rec = 0x00121700,
     .s = {.f03 = 1, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 21, .f44 = 0xFFFF, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 20, .e8 = 0, .ea = 0}, .e3E = 20,
     .e44 = 0xFFFF, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1, .e40 = 0x02606060, .tail = 1},
    /* kind 2 */
    {.name = "k2: S44 = 0: END", .rec = 0x00122000, .s = {.f03 = 2, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 0, .f46 = 0, T0}, .e3E = 0, .e44 = 0,
     .e46 = 0, .e08 = 4, .e0A = 9, .has40 = 0, .tail = 0},
    {.name = "k2: S44 negative: END", .rec = 0x00122100, .s = {.f03 = 2, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 0xFFFF, .f46 = 0, T0}, .e3E = 0,
     .e44 = 0xFFFF, .e46 = 0, .e08 = 4, .e0A = 9, .has40 = 0, .tail = 0},
    {.name = "k2: bound 10 >= S3E 8: level 0x80, f0A kept", .rec = 0x00122200,
     .s = {.f03 = 2, .f08 = 3, .f0A = 10, .f0B = 255, .f0D = 1, .f3E = 5, .f44 = 3, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = 10, .ea = 30}, .e3E = 8, .e44 = 3,
     .e46 = 0, .e08 = 3, .e0A = 10, .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "k2: bound 2 < 8: f0A 10 + 30 = 40, a = 88", .rec = 0x00122300,
     .s = {.f03 = 2, .f08 = 3, .f0A = 10, .f0B = 255, .f0D = 1, .f3E = 5, .f44 = 3, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = 2, .ea = 30}, .e3E = 8, .e44 = 3,
     .e46 = 0, .e08 = 3, .e0A = 40, .has40 = 1, .e40 = 0x02585858, .tail = 1},
    {.name = "k2: f0A 100 + 50 = 150 > 0x80: a = 0", .rec = 0x00122400,
     .s = {.f03 = 2, .f08 = 3, .f0A = 100, .f0B = 255, .f0D = 1, .f3E = 5, .f44 = 3, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = 2, .ea = 50}, .e3E = 8, .e44 = 3,
     .e46 = 0, .e08 = 3, .e0A = 150, .has40 = 1, .e40 = 0x02000000, .tail = 1},
    {.name = "k2: f0A 250 + 10 wraps to 4: a = 124", .rec = 0x00122500,
     .s = {.f03 = 2, .f08 = 3, .f0A = 250, .f0B = 255, .f0D = 1, .f3E = 5, .f44 = 3, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = 2, .ea = 10}, .e3E = 8, .e44 = 3,
     .e46 = 0, .e08 = 3, .e0A = 4, .has40 = 1, .e40 = 0x027C7C7C, .tail = 1},
    {.name = "k2: f0A 0x7F + 1 = 0x80: a = 0", .rec = 0x00122600,
     .s = {.f03 = 2, .f08 = 3, .f0A = 0x7F, .f0B = 255, .f0D = 1, .f3E = 5, .f44 = 3, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = 2, .ea = 1}, .e3E = 8, .e44 = 3,
     .e46 = 0, .e08 = 3, .e0A = 0x80, .has40 = 1, .e40 = 0x02000000, .tail = 1},
    {.name = "k2: f0A 0x7E + 1 = 0x7F: a = 1", .rec = 0x00122700,
     .s = {.f03 = 2, .f08 = 3, .f0A = 0x7E, .f0B = 255, .f0D = 1, .f3E = 5, .f44 = 3, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = 2, .ea = 1}, .e3E = 8, .e44 = 3,
     .e46 = 0, .e08 = 3, .e0A = 0x7F, .has40 = 1, .e40 = 0x02010101, .tail = 1},
    {.name = "k2: f0A 0x7F + 2 = 0x81: a = 0", .rec = 0x00122800,
     .s = {.f03 = 2, .f08 = 3, .f0A = 0x7F, .f0B = 255, .f0D = 1, .f3E = 5, .f44 = 3, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = 2, .ea = 2}, .e3E = 8, .e44 = 3,
     .e46 = 0, .e08 = 3, .e0A = 0x81, .has40 = 1, .e40 = 0x02000000, .tail = 1},
    {.name = "k2: bound equals S3E (not less): a = 0x80", .rec = 0x00122900,
     .s = {.f03 = 2, .f08 = 3, .f0A = 10, .f0B = 255, .f0D = 1, .f3E = 5, .f44 = 3, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = 8, .ea = 30}, .e3E = 8, .e44 = 3,
     .e46 = 0, .e08 = 3, .e0A = 10, .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "k2: signed bound -100 < S3E -13: f0A 0 + 5, a = 123", .rec = 0x00122A00,
     .s = {.f03 = 2, .f08 = 3, .f0A = 0, .f0B = 255, .f0D = 1, .f3E = 0xFFF0, .f44 = 3, .f46 = 0, .a8 = 0, .aa = 0, .ac = 0, .c8 = 0, .e8 = -100, .ea = 5}, .e3E = 0xFFF3,
     .e44 = 3, .e46 = 0, .e08 = 3, .e0A = 5, .has40 = 1, .e40 = 0x027B7B7B, .tail = 1},
    /* kind 4 */
    {.name = "k4: S44 > 0: level 0x80, nothing else", .rec = 0x00124000,
     .s = {.f03 = 4, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 2, .f46 = 2, T0}, .e3E = 14, .e44 = 4, .e46 = 2, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1},
    {.name = "k4: S3E 47 < 0x64: t = 0, f08 up, f44 = -0x14, a = 0", .rec = 0x00124100,
     .s = {.f03 = 4, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 50, .f44 = 0xFFFD, .f46 = 0, T0}, .e3E = 0, .e44 = 0xFFEC, .e46 = 0, .e08 = 4, .e0A = 9, .has40 = 1,
     .e40 = 0x02000000, .tail = 1},
    {.name = "k4: S3E 400: no reset, a = 400 >> 3 = 50", .rec = 0x00124200,
     .s = {.f03 = 4, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 403, .f44 = 0xFFFD, .f46 = 0, T0}, .e3E = 400, .e44 = 0xFFEC, .e46 = 0, .e08 = 3, .e0A = 9,
     .has40 = 1, .e40 = 0x02323232, .tail = 1},
    {.name = "k4: S3E 1023: a = 127", .rec = 0x00124300,
     .s = {.f03 = 4, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 1026, .f44 = 0xFFFD, .f46 = 0, T0}, .e3E = 1023, .e44 = 0xFFEC, .e46 = 0, .e08 = 3, .e0A = 9,
     .has40 = 1, .e40 = 0x027F7F7F, .tail = 1},
    {.name = "k4: S3E 1024 (0x400): a = 128", .rec = 0x00124400,
     .s = {.f03 = 4, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 1027, .f44 = 0xFFFD, .f46 = 0, T0}, .e3E = 1024, .e44 = 0xFFEC, .e46 = 0, .e08 = 3, .e0A = 9,
     .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "k4: S3E 1025 (>= 0x401): a = 0x80", .rec = 0x00124500,
     .s = {.f03 = 4, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 1028, .f44 = 0xFFFD, .f46 = 0, T0}, .e3E = 1025, .e44 = 0xFFEC, .e46 = 0, .e08 = 3, .e0A = 9,
     .has40 = 1, .e40 = 0x02808080, .tail = 1},
    {.name = "k4: S3E 100 (= 0x64): no reset, a = 12", .rec = 0x00124600,
     .s = {.f03 = 4, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 103, .f44 = 0xFFFD, .f46 = 0, T0}, .e3E = 100, .e44 = 0xFFEC, .e46 = 0, .e08 = 3, .e0A = 9,
     .has40 = 1, .e40 = 0x020C0C0C, .tail = 1},
    {.name = "k4: S3E 99 (< 0x64): reset", .rec = 0x00124700,
     .s = {.f03 = 4, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 102, .f44 = 0xFFFD, .f46 = 0, T0}, .e3E = 0, .e44 = 0xFFEC, .e46 = 0, .e08 = 4, .e0A = 9, .has40 = 1,
     .e40 = 0x02000000, .tail = 1},
    {.name = "k4: u + w = 2 > 0 (u = -3, w = 5): level 0x80, no restart", .rec = 0x00124800,
     .s = {.f03 = 4, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 10, .f44 = 0xFFFD, .f46 = 5, T0}, .e3E = 12, .e44 = 2, .e46 = 5, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1},
    /* kind 5 */
    {.name = "k5: S44 10 < 0x82: f0A 3 -> 4, v = 4", .rec = 0x00125000,
     .s = {.f03 = 5, .f08 = 3, .f0A = 3, .f0B = 255, .f0D = 1, .f3E = 1, .f44 = 10, .f46 = 0, T0}, .e3E = 11, .e44 = 10, .e46 = 0, .e08 = 3, .e0A = 4, .has40 = 1,
     .e40 = 0x02404040, .tail = 1},
    {.name = "k5: S44 = 0x82 (not less): f0A kept, v = 5", .rec = 0x00125100,
     .s = {.f03 = 5, .f08 = 3, .f0A = 3, .f0B = 255, .f0D = 1, .f3E = 1, .f44 = 0x82, .f46 = 0, T0}, .e3E = 0x83, .e44 = 0x82, .e46 = 0, .e08 = 3, .e0A = 3, .has40 = 1,
     .e40 = 0x02505050, .tail = 1},
    {.name = "k5: f0A 7 -> 8: f0A = 8, f08 up, v = 0", .rec = 0x00125200,
     .s = {.f03 = 5, .f08 = 3, .f0A = 7, .f0B = 255, .f0D = 1, .f3E = 1, .f44 = 10, .f46 = 0, T0}, .e3E = 11, .e44 = 10, .e46 = 0, .e08 = 4, .e0A = 8, .has40 = 1,
     .e40 = 0x02000000, .tail = 1},
    {.name = "k5: f0A 200 >= 8: f0A = 8, f08 up", .rec = 0x00125300,
     .s = {.f03 = 5, .f08 = 3, .f0A = 200, .f0B = 255, .f0D = 1, .f3E = 1, .f44 = 0x100, .f46 = 0, T0}, .e3E = 0x101, .e44 = 0x100, .e46 = 0, .e08 = 4, .e0A = 8,
     .has40 = 1, .e40 = 0x02000000, .tail = 1},
    {.name = "k5: S44 negative < 0x82 (signed): f0A up", .rec = 0x00125400,
     .s = {.f03 = 5, .f08 = 3, .f0A = 3, .f0B = 255, .f0D = 1, .f3E = 100, .f44 = 0xFFCE, .f46 = 0, T0}, .e3E = 50, .e44 = 0xFFCE, .e46 = 0, .e08 = 3, .e0A = 4, .has40 = 1,
     .e40 = 0x02404040, .tail = 1},
    {.name = "k5: S44 0x82, f0A 7 stays: v = 1", .rec = 0x00125500,
     .s = {.f03 = 5, .f08 = 3, .f0A = 7, .f0B = 255, .f0D = 1, .f3E = 1, .f44 = 0x82, .f46 = 0, T0}, .e3E = 0x83, .e44 = 0x82, .e46 = 0, .e08 = 3, .e0A = 7, .has40 = 1,
     .e40 = 0x02101010, .tail = 1},
    {.name = "k5: S44 0x81 < 0x82, f0A 0 -> 1: v = 7", .rec = 0x00125600,
     .s = {.f03 = 5, .f08 = 3, .f0A = 0, .f0B = 255, .f0D = 1, .f3E = 1, .f44 = 0x81, .f46 = 0, T0}, .e3E = 0x82, .e44 = 0x81, .e46 = 0, .e08 = 3, .e0A = 1, .has40 = 1,
     .e40 = 0x02707070, .tail = 1},
    /* kind 6 */
    {.name = "k6: S3E 102 <= 0x800: level 0x80", .rec = 0x00126000,
     .s = {.f03 = 6, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 100, .f44 = 1, .f46 = 1, T0}, .e3E = 102, .e44 = 2, .e46 = 1, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1},
    {.name = "k6: S3E 0x900: f0A 10 + 10 = 20, a = 108", .rec = 0x00126100,
     .s = {.f03 = 6, .f08 = 3, .f0A = 10, .f0B = 255, .f0D = 1, .f3E = 0x900, .f44 = 0, .f46 = 0, T0}, .e3E = 0x900, .e44 = 0, .e46 = 0, .e08 = 3, .e0A = 20, .has40 = 1,
     .e40 = 0x026C6C6C, .tail = 1},
    {.name = "k6: f0A 125 + 10 = 135: a = 0, the effect ends (t = 0, f08 up) but the matrix still runs", .rec = 0x00126200,
     .s = {.f03 = 6, .f08 = 3, .f0A = 125, .f0B = 255, .f0D = 1, .f3E = 0x900, .f44 = 0, .f46 = 0, T0}, .e3E = 0, .e44 = 0, .e46 = 0, .e08 = 4, .e0A = 135, .has40 = 1,
     .e40 = 0x02000000, .tail = 1},
    {.name = "k6: f0A 250 + 10 wraps to 4: a = 124", .rec = 0x00126300,
     .s = {.f03 = 6, .f08 = 3, .f0A = 250, .f0B = 255, .f0D = 1, .f3E = 0x900, .f44 = 0, .f46 = 0, T0}, .e3E = 0x900, .e44 = 0, .e46 = 0, .e08 = 3, .e0A = 4, .has40 = 1,
     .e40 = 0x027C7C7C, .tail = 1},
    {.name = "k6: S3E negative (0x8004): level 0x80", .rec = 0x00126400,
     .s = {.f03 = 6, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 0x7FFF, .f44 = 5, .f46 = 0, T0}, .e3E = 0x8004, .e44 = 5, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1},
    {.name = "k6: S3E 0x800 (not >= 0x801): level 0x80", .rec = 0x00126500,
     .s = {.f03 = 6, .f08 = 3, .f0A = 9, .f0B = 255, .f0D = 1, .f3E = 0x7FE, .f44 = 2, .f46 = 0, T0}, .e3E = 0x800, .e44 = 2, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1},
    {.name = "k6: S3E 0x801: f0A 0 -> 10, a = 118", .rec = 0x00126600,
     .s = {.f03 = 6, .f08 = 3, .f0A = 0, .f0B = 255, .f0D = 1, .f3E = 0x7FF, .f44 = 2, .f46 = 0, T0}, .e3E = 0x801, .e44 = 2, .e46 = 0, .e08 = 3, .e0A = 10, .has40 = 1,
     .e40 = 0x02767676, .tail = 1},
    {.name = "k6: f0A 0x76 + 10 = 0x80: a = 0 (ends)", .rec = 0x00126700,
     .s = {.f03 = 6, .f08 = 3, .f0A = 0x76, .f0B = 255, .f0D = 1, .f3E = 0x900, .f44 = 0, .f46 = 0, T0}, .e3E = 0, .e44 = 0, .e46 = 0, .e08 = 4, .e0A = 0x80, .has40 = 1,
     .e40 = 0x02000000, .tail = 1},
    /* the rotation: counters whose angle is a multiple of 0x400 (R[0xB] + 1 = 8, 16, 24, 40, 32, 64) */
    {.name = "matrix: counter 7 -> angle 0x400 (a quarter turn), t = 18", .rec = 0x00127000,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 7, .f0D = 1, .f3E = 10, .f44 = 5, .f46 = 3, T0}, .e3E = 18, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1, .qk = 1},
    {.name = "matrix: counter 15 -> angle 0x800 (half a turn)", .rec = 0x00127100,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 15, .f0D = 1, .f3E = 10, .f44 = 5, .f46 = 3, T0}, .e3E = 18, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1, .qk = 2},
    {.name = "matrix: counter 23 -> angle 0xC00 (three quarters)", .rec = 0x00127200,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 23, .f0D = 1, .f3E = 10, .f44 = 5, .f46 = 3, T0}, .e3E = 18, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1, .qk = 3},
    {.name = "matrix: counter 39 -> angle 0x1400 (a quarter turn past a full one)", .rec = 0x00127300,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 39, .f0D = 1, .f3E = 10, .f44 = 5, .f46 = 3, T0}, .e3E = 18, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1, .qk = 1},
    {.name = "matrix: a quarter turn of a negative scale t = -24", .rec = 0x00127400,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 7, .f0D = 1, .f3E = 0xFFE0, .f44 = 5, .f46 = 3, T0}, .e3E = 0xFFE8, .e44 = 8, .e46 = 3, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1, .qk = 1},
    {.name = "matrix: counter 31 -> angle 0x1000 (a full turn)", .rec = 0x00127500,
     .s = {.f03 = 0, .f08 = 3, .f0A = 9, .f0B = 31, .f0D = 1, .f3E = 0x8000, .f44 = 1, .f46 = 0, T0}, .e3E = 0x8001, .e44 = 1, .e46 = 0, .e08 = 3, .e0A = 9, .has40 = 1,
     .e40 = 0x02808080, .tail = 1, .qk = 0},
    {.name = "matrix: kind 6 ends (t = 0): a zero matrix, a quarter turn", .rec = 0x00127600,
     .s = {.f03 = 6, .f08 = 3, .f0A = 125, .f0B = 7, .f0D = 1, .f3E = 0x900, .f44 = 0, .f46 = 0, T0}, .e3E = 0, .e44 = 0, .e46 = 0, .e08 = 4, .e0A = 135, .has40 = 1,
     .e40 = 0x02000000, .tail = 1, .qk = 1},
};

static void put16(u8 *img, u32 off, s32 v) {
    u16 h = (u16)v;

    memcpy(img + off, &h, 2);
}

/* libgte's quarter-wave table D_80092348 (1025 halfwords): zero in the test's RAM, the formula 4096 * sin(2 pi i / 4096) is written there (the table Actor_action_turn_in_place's former test also filled) */
#define TAB_OFF 0x00092348u
static void fill_sine(void) {
    u32 i;

    for (i = 0; i < 1025; i++) {
        s16 v = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));

        memcpy(ps1ram + TAB_OFF + 2 * i, &v, 2);
    }
}

/* the literal matrix after the rotation by qk quarter turns of the diagonal d (rows 0 and 2 exchanged as the library does) */
static void want_matrix(u8 *img, u32 rec, s32 d, int qk) {
    s32 m[3][3];
    int i, j;

    memset(m, 0, sizeof(m));
    m[0][0] = m[1][1] = m[2][2] = d;
    if (qk == 1) {
        m[0][0] = 0;
        m[0][2] = d;
        m[2][0] = -d;
        m[2][2] = 0;
    } else if (qk == 2) {
        m[0][0] = -d;
        m[2][2] = -d;
    } else if (qk == 3) {
        m[0][0] = 0;
        m[0][2] = -d;
        m[2][0] = d;
        m[2][2] = 0;
    }
    memset(img + rec + 0x18, 0, 0x20);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            put16(img, rec + 0x18 + 2 * (3 * i + j), m[i][j]);
}

static void check_row(const Row *w) {
    u32 rec = w->rec;
    int ok;

    set_start(rec, &w->s, 0);
    FT_CHECK(!run_both(rec));
    fm_copy(&im_want, &im_entry);
    put16(im_want.ram, rec + 0x3E, w->e3E);
    put16(im_want.ram, rec + 0x44, w->e44);
    put16(im_want.ram, rec + 0x46, w->e46);
    im_want.ram[rec + 8] = w->e08;
    im_want.ram[rec + 0xA] = w->e0A;
    if (w->has40)
        memcpy(im_want.ram + rec + 0x40, &w->e40, 4);
    if (w->tail) {
        im_want.ram[rec + 0xB] = (u8)(w->s.f0B + 1);
        want_matrix(im_want.ram, rec, (s16)w->e3E, w->qk);
        FT_CHECK(w->qk != 0 || ((w->s.f0B + 1) & 0x1F) == 0 || (w->s.f0B + 1) % 256 == 0);
        FT_CHECK(w->qk == 0 || (((w->s.f0B + 1) & 7) == 0 && (((w->s.f0B + 1) >> 3) & 3) == w->qk));
    }
    /* the whole RAM and the whole scratchpad against the literal image (the entry image plus exactly those stores), for the C and for the model */
    ok = !fm_cmp(w->name, "the C", &im_want, &im_c) && !fm_cmp(w->name, "the model", &im_want, &im_m);
    if (!ok)
        fail_rows++;
    FT_CHECK(ok);
    /* the collateral-store controls: on the record's window, and far away (RAM +0x1F0010, scratchpad +0x1F00); the literal comparison must reject each */
    FT_CHECK(fi_control(im_want.ram + rec, im_c.ram + rec, im_m.ram + rec, 0x48));
    ct.n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &ct.n_far);
    {
        int f;

        for (f = F_NONE + 1; f < F_NFLAW; f++)
            run_flawed(rec, f);
    }
}

static s32 rnd_edge16(void) {
    static const s16 e[] = {0, 1, -1, 2, -2, 0x63, 0x64, 0x65, 0x400, 0x401, 0x7FF, 0x800, 0x801, 0x7FFF, -32768, -32767, 0x81, 0x82, 0x83, -20, -21};
    u32 r = rng() % 5;

    if (r < 2)
        return (s32)(rng() % 61) - 30;
    if (r == 2)
        return e[rng() % (sizeof(e) / sizeof(e[0]))];
    if (r == 3)
        return (s32)(rng() % 600) - 100;
    return (s16)(rng() & 0xFFFF);
}

static int run_case(void) {
    Start s;
    u32 rec;
    int ov = (int)(rng() % 12), trap;
    static const u8 kinds[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 0xF, 1, 2, 4, 5, 6, 0, 0x10, 0x21, 0x32, 0x46, 0x55, 0xE6};

    s.f03 = kinds[rng() % sizeof(kinds)];
    s.f08 = (u8)(rng() % 3 == 0 ? rng() : rng() % 6);
    s.f0A = (u8)(rng() % 3 == 0 ? rng() : (u8)(0x70 + rng() % 0x20));
    s.f0B = (u8)(rng() % 4 == 0 ? rng() : rng() % 8 == 0 ? 7 : (u8)(rng() % 64));
    s.f0D = (u8)(rng() % 12 == 0 ? rng() : (u8)((s32)(rng() % 7) - 3));
    s.f3E = (u16)rnd_edge16();
    s.f44 = (u16)(rng() % 3 == 0 ? rnd_edge16() : (s32)(rng() % 41) - 20);
    s.f46 = (u16)(rng() % 3 == 0 ? rnd_edge16() : (s32)(rng() % 9) - 4);
    s.a8 = (s16)(rng() % 3 == 0 ? rnd_edge16() : (s32)(rng() % 120) - 60);
    s.aa = (u16)rnd_edge16();
    s.ac = (s16)(rng() % 3 == 0 ? rnd_edge16() : (s32)(rng() % 260) - 60);
    s.c8 = (s16)(rng() % 3 == 0 ? rnd_edge16() : (s32)(rng() % 260) - 60);
    s.e8 = (s16)(rng() % 3 == 0 ? rnd_edge16() : (s32)(rng() % 260) - 60);
    s.ea = (u8)(rng() % 3 == 0 ? rng() : rng() % 40);
    if ((s8)s.f0D < -3 || (s8)s.f0D > 3)
        ct.n_f0d_big++;
    rec = 0x00100000u + (rng() % 0xB0000u);
    rec &= ~3u; /* records are word aligned (the asm loads and stores words at +0x18..+0x34) */
    /* the overlapping placements: the record's bytes over the tables it reads, or the table over the matrix it writes */
    if (ov == 0)
        rec = TA - 0x44 + (rng() % 8) * 4;
    else if (ov == 1)
        rec = TA - 0x48 + (rng() % 8) * 4;
    else if (ov == 2)
        rec = TC - 0x18 + (rng() % 8) * 4;
    else if (ov == 3)
        rec = TE - 0x44 + (rng() % 8) * 4;
    else if (ov == 4)
        rec = TA - 0x3C + (rng() % 8) * 4;
    if (ov <= 4)
        ct.n_ov++;
    set_start(rec, &s, 1);
    trap = run_both(rec);
    if (trap) {
        ct.n_trap++;
        return 0;
    }
    {
        int ok = fm_equal(&im_c, &im_m);
        char what[40];

        if (!ok) {
            snprintf(what, sizeof(what), "random case %u", ct.n_cases);
            (void)fm_cmp(what, "the C", &im_m, &im_c);
        }
        FT_CHECK(ok);
        /* the untouched bytes against the entry image, literally: nothing outside the record changed, in RAM or in the scratchpad */
        ok = untouched_ok(&im_entry, &im_c, rec) && untouched_ok(&im_entry, &im_m, rec);
        ct.n_untouched += ok;
        FT_CHECK(ok);
        if (ct.n_cases % 8 == 0) {
            fm_copy(&im_want, &im_m); /* the model's image as the reference: the same far stray stores in both results must differ from it */
            ct.n_far_ok += (unsigned)fm_far_controls(&im_want, &im_c, &im_m, &ct.n_far);
        }
        if (ct.n_cases < 1600) {
            int f;

            for (f = F_NONE + 1; f < F_NFLAW; f++)
                run_flawed(rec, f);
        }
    }
    ct.n_cases++;
    return 1;
}

void functest_Stage_fade_step(void) {
    static FmImg saved;
    u32 i, n = 0;
    unsigned row_far = 0, row_far_ok = 0;
    int f;

    fm_save(&saved);
    fm_pattern();
    fill_sine();
    fm_save(&im_base);
    for (i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
        check_row(&rows[i]);
        fm_load(&im_base);
    }
    FT_CHECK(fail_rows == 0);
    row_far = ct.n_far;
    row_far_ok = ct.n_far_ok;
    FT_CHECK(row_far == 2 * (sizeof(rows) / sizeof(rows[0])) && row_far_ok == row_far);
    memset(&ct, 0, sizeof(ct));
    while (n < 6000) {
        n += (u32)run_case();
        fm_load(&im_base);
    }
    FT_CHECK(ct.n_kind[0] > 1000 && ct.n_kind[1] > 300 && ct.n_kind[2] > 300 && ct.n_kind[4] > 200 && ct.n_kind[5] > 300 && ct.n_kind[6] > 300);
    FT_CHECK(ct.n_end > 500 && ct.n_tail > 3000 && ct.n_ov > 1000 && ct.n_f0d_big > 200);
    FT_CHECK(ct.n_untouched == ct.n_cases && ct.n_far > 700 && ct.n_far_ok == ct.n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++) {
        if (rej[f] < 3)
            fprintf(stderr, "Stage_fade_step: the flawed model %d was rejected only %u times in %u runs\n", f, rej[f], flawruns[f]);
        FT_CHECK(rej[f] >= 3);
    }
    printf("Stage_fade_step: %u rows + %u cases; %u far-store controls (all rejected); flawed models rejected:", (unsigned)(sizeof(rows) / sizeof(rows[0])), ct.n_cases, row_far + ct.n_far);
    for (f = F_NONE + 1; f < F_NFLAW; f++)
        printf(" %u/%u", rej[f], flawruns[f]);
    printf("\n");
    fm_load(&saved);
}
