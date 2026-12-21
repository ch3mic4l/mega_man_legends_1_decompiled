/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of symbols, record offsets and synthetic values. */
/* Equivalence test of `Stg_turn_z_variant_update` in its two copies with identical asm (tools/families.py; src/ovl/st0b/lake_encounter.c and
 * src/ovl/st0c/route_and_facing_actors.c; the C symbols of the PC build are st0b__ and st0c__Stg_turn_z_variant_update; m7-demfunc1). The copies differ only in the
 * handler table (st0b St0b_turn_z_variant_handlers, st0c St0c_turn_z_variant_handlers). The expectation comes from the original asm (Stg_turn_z_variant_update.s of the matching build's split,
 * 0x114 bytes), read instruction by instruction:
 *
 *   - byte +8 (lbu) zero: byte +0 |= 4 (lbu, ori, sb in the jal's delay slot), `Table_lookup_entry_stage(rec, rec + 3)` (the entry lookup; the test's entry table at
 *     ENTRY_TABLE_STAGE holds the one entry class 0x10, byte 1 = 5, byte 2 = the record's +3, so the lookup stores that entry's word +4 into the record's
 *     +0x88), then the halfword +0x10 = 0, the word +0x40 = 0x808080, byte +8 = (byte +8 loaded again after the call) + 1;
 *   - the handler: the word D_table[byte +3] (byte +3 loaded after that block) is called with the record (jalr);
 *   - after it: the words +0x18..+0x34 = 0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0 (the record's MATRIX: identity, t = 0), the scale vector {0x1000, 0x1000,
 *     0x1000} on the stack, `ScaleMatrix(rec + 0x18, &scale)`; a stack MATRIX m of words 0x1000, 0, 0x1000, 0, 0x1000 and t = 0 (identity);
 *     `RotMatrixZ(halfword +0xC loaded after the handler, signed (lh), &m)`; `MulMatrix(rec + 0x18, &m)`.
 *
 * The libgte calls run on the HLE in the model as in the C (Actor_pose_build's precedent; the HLE is `make pc-gtemat`'s to check against Redux, not this
 * test's); the model runs on ps1ram itself after the C's result is saved, so both read the same sine table. The handler is a stand-in reached through a
 * private R4 table (st00_Stg_actor_mode_update's precedent): table[byte +3] names it, every other entry names a decoy that counts as a wrong call; the
 * stand-in scribbles over the record's +0x18..+0x37 and sets the halfword +0xC (so the matrix stores must come after the call and the angle must be loaded
 * after it). Two independent expectations: literal rows (the bytes and words written out; the identity case with angle 0 and the quarter turn) and the model
 * over a seeded sweep; model-only controls (`g_wrong` 1..12) must each be rejected. ps1ram and the scratchpad are restored at the end and checked. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ovl/stgrec.h"
#include "ps1ptr.h"
#include "psyq/libgte.h"
#include "r4.h"
#include "runtime.h"

#include <stdio.h>
#include <string.h>

void st0b__Stg_turn_z_variant_update(void *rec);
void st0c__Stg_turn_z_variant_update(void *rec);
typedef void (*TurnFn)(void *);

#define REC 0x00170000u                    /* the record */
#define ENT (ENTRY_TABLE_STAGE & 0x1FFFFFu) /* the entry table: the count word, then 16-byte entries */
#define SINE 0x00092348u                   /* D_80092348: libgte's quarter-wave table (RotMatrixZ reads it) */
#define HADDR (PS1_KSEG0_BASE + 0x11000u)  /* the stand-in handler's PS1 address in the private R4 table */
#define DADDR (PS1_KSEG0_BASE + 0x11100u)  /* the decoy's */

static u8 base[PS1_RAM_SIZE], c_ram[PS1_RAM_SIZE], saved[PS1_RAM_SIZE];
static u8 sbase[PS1_SCRATCH_SIZE], c_scr[PS1_SCRATCH_SIZE], ssaved[PS1_SCRATCH_SIZE];
static u32 g_table;      /* the copy's handler table offset */
static u32 h_calls, d_calls;
static u32 h_rec;        /* the record the stand-in was given */
static int h_set_angle;  /* the stand-in sets +0xC */
static s16 h_angle;
static u32 h_seed;
static unsigned g_wrong; /* the model-only control: 0 = the faithful model */

static u32 rd32(const u8 *p) {
    u32 v;
    memcpy(&v, p, 4);
    return v;
}
static void wr32(u8 *p, u32 v) {
    memcpy(p, &v, 4);
}
static void wr16(u8 *p, u16 v) {
    memcpy(p, &v, 2);
}

static void handler(void *r) {
    u32 k, x = h_seed;
    u8 *p = r;

    h_calls++;
    h_rec = (u32)(p - ps1ram);
    for (k = 0x18; k < 0x38; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(p + k, x);
    }
    /* PS1-layout: record bytes at the asm's offsets (+0xC) */
    if (h_set_angle)
        wr16(p + 0xC, (u16)h_angle);
}
static void decoy(void *r) {
    (void)r;
    d_calls++;
}

static const Ps1FnEntry r4_e[] = {{HADDR, (void (*)(void))handler}, {DADDR, (void (*)(void))decoy}};
static const char *const r4_n[] = {"handler", "decoy"};
static const Ps1FnTable r4_t = {r4_e, r4_n, 2, NULL, 0};

/* the asm over ps1ram (the C's result already saved): the record at REC */
static void model(void) {
    u8 *r = ps1ram + REC;
    MATRIX m;
    VECTOR scale;
    u32 k;
    s32 angle = 0;
    static const u32 W[8] = {0x1000, 0, 0x1000, 0, 0x1000, 0, 0, 0};

    /* PS1-layout: record bytes at the asm's offsets (+0x88, +0x10, +0x40) */
    if (r[8] == 0 || g_wrong == 5) {
        /* PS1-layout: record bytes at the asm's offsets (+0x88, +0x10, +0x40) */
        if (g_wrong != 1)
            r[0] |= g_wrong == 2 ? 6 : 4;
        if (r[8] == 0)
            wr32(r + 0x88, rd32(ps1ram + ENT + 8)); /* the lookup's hit (the entry's word +4) */
        if (g_wrong != 3)
            wr16(r + 0x10, 0);
        wr32(r + 0x40, g_wrong == 4 ? 0x808081u : 0x808080u);
        r[8] = (u8)(r[8] + 1);
    }
    /* PS1-layout: record bytes at the asm's offsets (+0xC, +0xD, +0x18) */
    if (g_wrong == 7)
        angle = (s16)(r[0xC] | (u32)r[0xD] << 8); /* the angle loaded before the handler */
    if (g_wrong == 8)
        for (k = 0; k < 8; k++)
            wr32(r + 0x18 + 4 * k, W[k]);
    {
        /* PS1-layout: record and window bytes at the asm's offsets (r[8], r[3]) */
        u32 fn = rd32(ps1ram + g_table + 4 * (g_wrong == 6 ? r[8] : r[3]));

        if (fn == HADDR)
            handler(r);
        else
            decoy(r);
    }
    /* PS1-layout: record bytes at the asm's offsets (+0x18, +0xC, +0xD) */
    if (g_wrong != 8)
        for (k = 0; k < 8; k++)
            wr32(r + 0x18 + 4 * k, g_wrong == 9 && k == 7 ? rd32(r + 0x18 + 4 * k) : W[k]);
    scale.vx = scale.vy = scale.vz = 0x1000;
    ScaleMatrix((MATRIX *)(r + 0x18), &scale);
    memset(&m, 0, sizeof m);
    m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1000;
    if (g_wrong != 7)
        angle = (s16)(r[0xC] | (u32)r[0xD] << 8);
    if (g_wrong == 10)
        angle = (u16)angle; /* lhu */
    if (g_wrong == 11)
        RotMatrixY(angle, &m);
    else
        RotMatrixZ(angle, &m);
    if (g_wrong == 12)
        MulMatrix(&m, (MATRIX *)(r + 0x18));
    else
        MulMatrix((MATRIX *)(r + 0x18), &m);
}

static u32 rng_state;
static u32 rnd(void) { /* xorshift32 */
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

typedef struct {
    u8 f00, f03, f08;
    s16 angle;    /* the record's +0xC before */
    int set;      /* the stand-in sets +0xC */
    s16 hangle;   /* to this */
    u32 seed;     /* the stand-in's scribble */
    int sine;     /* 0: the sine table random; 1: the real quarter wave by formula */
} Case;

static void fill(u32 seed) {
    u32 k, x = seed * 2654435761u + 3;

    for (k = 0; k < PS1_RAM_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(base + k, x);
    }
    for (k = 0; k < PS1_SCRATCH_SIZE; k += 4) {
        x = x * 1664525u + 1013904223u;
        wr32(sbase + k, x);
    }
}

static void setup(const Case *c) {
    u32 k;

    base[REC] = c->f00;
    base[REC + 1] = 0x10; /* class 0x10 for the lookup */
    base[REC + 2] = 5;
    base[REC + 3] = c->f03;
    base[REC + 8] = c->f08;
    wr16(base + REC + 0xC, (u16)c->angle);
    wr32(base + ENT, 1);
    base[ENT + 4] = 0x10;
    base[ENT + 5] = 5;
    base[ENT + 6] = c->f03;
    for (k = 0; k < 256; k++)
        wr32(base + g_table + 4 * k, k == c->f03 ? HADDR : DADDR);
    if (c->sine)
        for (k = 0; k <= 1024; k++) {
            /* a piecewise-linear quarter wave with the exact ends 0 and 4096 (any table serves the equivalence; this one gives true quarter turns) */
            static const u16 q[5] = {0, 1567, 2896, 3784, 4096}; /* sin of 0, 22.5, 45, 67.5, 90 degrees in 4.12 */
            u32 lo = k / 256, f = k % 256;
            u16 v = (u16)(k >= 1023 ? 4096 : q[lo] + ((q[lo + 1] - q[lo]) * f) / 256); /* 1023 too: the matrix calls read entry 1023 - i in the odd quarters */

            wr16(base + SINE + 2 * k, v);
        }
    h_set_angle = c->set;
    h_angle = c->hangle;
    h_seed = c->seed;
}

/* runs the C (into c_ram / c_scr) and then the model on ps1ram; returns whether they agree */
static int run_case(TurnFn fn, int count_calls) {
    u32 hc, dc, hr;

    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    h_calls = d_calls = 0;
    h_rec = 0;
    fn(ps1ram + REC);
    hc = h_calls;
    dc = d_calls;
    hr = h_rec;
    memcpy(c_ram, ps1ram, PS1_RAM_SIZE);
    memcpy(c_scr, g_scratch, PS1_SCRATCH_SIZE);
    memcpy(ps1ram, base, PS1_RAM_SIZE);
    memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
    model();
    if (count_calls && (hc != 1 || dc != 0 || hr != REC))
        return 0;
    return memcmp(ps1ram, c_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, c_scr, PS1_SCRATCH_SIZE) == 0;
}

static void report(const char *unit, const char *what) {
    u32 k;

    for (k = 0; k < PS1_RAM_SIZE; k++)
        if (ps1ram[k] != c_ram[k]) {
            fprintf(stderr, "%s Stg_turn_z_variant_update(%s): RAM byte 0x%X: C 0x%02X model 0x%02X\n", unit, what, (unsigned)k, c_ram[k], ps1ram[k]);
            return;
        }
}

static void run_copy(const char *unit, u32 table, TurnFn fn) {
    u32 k, w, bad = 0;
    static Case cs[2000];

    g_table = table;
    memcpy(saved, ps1ram, PS1_RAM_SIZE);
    memcpy(ssaved, g_scratch, PS1_SCRATCH_SIZE);
    pc_r4_install(&r4_t);

    /* 1. literal rows (the real quarter wave): f08 == 0 with angle 0 gives the identity; f08 == 3 with the stand-in setting a quarter turn (0x400) gives
     * the rotation about z: m00 = cos = 0, m01 = -sin = -0x1000, m10 = sin = 0x1000, m11 = 0, m22 = 0x1000 (the words 0xF0000000, 0x10000000, 0, 0, 0x1000); the words below written out */
    {
        static const struct {
            Case c;
            u32 w[8]; /* the record's words +0x18..+0x34 after */
            u8 f00, f08;
            int lookup;
        } rows[] = {
            {{0x01, 7, 0, 0, 0, 0, 11, 1}, {0x00001000, 0, 0x00001000, 0, 0x00001000, 0, 0, 0}, 0x05, 1, 1},
            {{0x80, 9, 3, 0x123, 1, 0x400, 12, 1}, {0xF0000000u, 0x10000000u, 0, 0, 0x00001000, 0, 0, 0}, 0x80, 3, 0},
            {{0x04, 0xFF, 0xFF, 0x400, 0, 0, 13, 1}, {0xF0000000u, 0x10000000u, 0, 0, 0x00001000, 0, 0, 0}, 0x04, 0xFF, 0},
        };

        for (k = 0; k < sizeof rows / sizeof rows[0]; k++) {
            int ok;

            fill(k + 1);
            setup(&rows[k].c);
            memcpy(ps1ram, base, PS1_RAM_SIZE);
            memcpy(g_scratch, sbase, PS1_SCRATCH_SIZE);
            h_calls = d_calls = 0;
            fn(ps1ram + REC);
            memcpy(c_ram, base, PS1_RAM_SIZE);
            for (w = 0; w < 8; w++)
                wr32(c_ram + REC + 0x18 + 4 * w, rows[k].w[w]);
            c_ram[REC] = rows[k].f00;
            c_ram[REC + 8] = rows[k].f08;
            if (rows[k].lookup) {
                wr16(c_ram + REC + 0x10, 0);
                wr32(c_ram + REC + 0x40, 0x808080);
                wr32(c_ram + REC + 0x88, rd32(base + ENT + 8));
            }
            if (rows[k].c.set)
                wr16(c_ram + REC + 0xC, (u16)rows[k].c.hangle);
            ok = memcmp(ps1ram, c_ram, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, sbase, PS1_SCRATCH_SIZE) == 0 && h_calls == 1 && d_calls == 0;
            if (!ok) {
                u32 j;

                for (j = 0; j < PS1_RAM_SIZE; j++)
                    if (ps1ram[j] != c_ram[j]) {
                        fprintf(stderr, "%s Stg_turn_z_variant_update row %u: RAM byte 0x%X: got 0x%02X want 0x%02X\n", unit, (unsigned)k, (unsigned)j, ps1ram[j], c_ram[j]);
                        break;
                    }
            }
            FT_CHECK(ok);
            FT_CHECK(run_case(fn, 1));
        }
    }

    /* 2. the seeded sweep against the model */
    rng_state = 0x2F9C4u;
    for (k = 0; k < sizeof cs / sizeof cs[0]; k++) {
        u32 x = rnd();

        cs[k].f00 = (u8)x;
        cs[k].f03 = (u8)(x >> 8);
        cs[k].f08 = (x >> 16) & 1 ? 0 : (u8)(x >> 17);
        x = rnd();
        cs[k].angle = (s16)x;
        cs[k].set = (x >> 16) & 1;
        cs[k].hangle = (s16)(rnd() >> 5);
        cs[k].seed = rnd();
        cs[k].sine = (rnd() & 3) == 0;
    }
    for (k = 0; k < sizeof cs / sizeof cs[0]; k++) {
        fill(100 + k);
        setup(&cs[k]);
        if (!run_case(fn, 1)) {
            report(unit, "sweep");
            bad++;
        }
    }
    FT_CHECK(bad == 0);

    /* 3. the model-only controls */
    for (w = 1; w <= 12; w++) {
        unsigned rejected = 0;

        for (k = 0; k < 200; k++) {
            fill(100 + k);
            setup(&cs[k]);
            g_wrong = w;
            if (!run_case(fn, 0))
                rejected++;
            g_wrong = 0;
        }
        if (rejected == 0)
            fprintf(stderr, "%s Stg_turn_z_variant_update: the wrong model %u is not rejected\n", unit, (unsigned)w);
        FT_CHECK(rejected > 0);
    }

    pc_r4_install(NULL);
    memcpy(ps1ram, saved, PS1_RAM_SIZE);
    memcpy(g_scratch, ssaved, PS1_SCRATCH_SIZE);
    FT_CHECK(memcmp(ps1ram, saved, PS1_RAM_SIZE) == 0 && memcmp(g_scratch, ssaved, PS1_SCRATCH_SIZE) == 0);
}

void functest_st0b_Stg_turn_z_variant_update(void) {
    run_copy("st0b", 0x0011C42Cu, st0b__Stg_turn_z_variant_update); /* D_8011C42C */
}
void functest_st0c_Stg_turn_z_variant_update(void) {
    run_copy("st0c", 0x0010D83Cu, st0c__Stg_turn_z_variant_update); /* D_8010D83C */
}
