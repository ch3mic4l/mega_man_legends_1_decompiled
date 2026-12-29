/* Test of the libgte set-up calls, the libsys no-ops and the sine/cosine lookups (`make pc-test`; docs/pc-port/libgte-set-up-and-libsys.md, "libgte set-up and
 * libsys"). No game data: the sine table is built here and written to ps1ram through the library's own data symbol, which the PC
 * link places at the PS1 offset (syms.ld). Prints one summary line; exit 0 if every check passed, 1 otherwise.
 *
 * `pc_libgtetest --real EXE OUT` is the C side of `make pc-gtelib` (tools/pc/gtelib_check.py): it loads the user's ROCK_NEO.EXE text into
 * ps1ram, so the library's own table is the one in place, and writes (angle, rsin, rcos) as three little-endian s32 per input for the
 * wrapper to compare with a reference derived from the table bytes. The inputs are `real_input(i)`; the wrapper builds the same list.
 *
 * `pc_libgtetest --replay IN OUT [EXE]` is the C side of `make pc-gtemat` (tools/pc/gtemat_check.py): it reads the plan tools/pc/redux_gtemat.py
 * wrote (replay.in: per step a function, its four arguments, the registers to load, the memory to write and the memory to look at), runs each
 * step through the library calls in this build on the PC GTE and writes, in the format the probe's recording has, the return, all 64 GTE registers
 * and the memory looked at. With EXE the library's own sine table is the one in place (as `--real`), else the formula table. */
#include "gte.h"
#include "psyq/libapi.h"
#include "psyq/libgte.h"

#include "outpath.h"
#include "ps1ptr.h"
#include "runtime.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#ifndef _WIN32
#include <sys/resource.h>
#include <sys/wait.h>
#else
#include "../win/child_test_win.h"
#endif
#include <unistd.h>

/* the library's table (src/pc/psyq/libgte.c): 1,025 halfwords of the first quarter turn */
extern s16 D_80092348[1025];
extern s32 D_80092B64[12];   /* catan's arctangent words (the HLE reads them from ps1ram) */
extern s32 D_80092B4C[6];    /* ccos's */

#define TABLE_OFFSET 0x92348u       /* its place in ps1ram: the offset of the PS1 address in main.elf */

static int n_checks, n_failed;

static void check_eq(int64_t got, int64_t want, const char *what, int line) {
    n_checks++;
    if (got != want) {
        n_failed++;
        fprintf(stderr, "libgtetest.c:%d: FAILED: %s = %lld, want %lld\n", line, what, (long long)got, (long long)want);
    }
}

#define EQ(got, want) check_eq((int64_t)(got), (int64_t)(want), #got, __LINE__)
#define CREG(n) pc_gte_cfc2(n)

enum { OFX = 24, OFY = 25, HREG = 26, DQA = 27, DQB = 28, ZSF3 = 29, ZSF4 = 30, NCREGS = 32 };

/* ---- set-up calls -------------------------------------------------------------------------------------------- */

static void snapshot(u32 regs[NCREGS]) {
    int i;

    for (i = 0; i < NCREGS; i++) {
        regs[i] = CREG(i);
    }
}

/* every control register but the listed ones is as it was; the listed ones hold the given values */
static void expect_changed(const u32 before[NCREGS], const int *which, const u32 *values, int n, int line) {
    int i, k;

    for (i = 0; i < NCREGS; i++) {
        int listed = -1;

        for (k = 0; k < n; k++) {
            if (which[k] == i) {
                listed = k;
            }
        }
        check_eq(CREG(i), listed >= 0 ? values[listed] : before[i], listed >= 0 ? "a written control register" : "an untouched control register",
                 line);
    }
}

static void test_setup_calls(void) {
    u32 before[NCREGS];
    int i;
    static const int init_regs[7] = {OFX, OFY, HREG, DQA, DQB, ZSF3, ZSF4};
    static const u32 init_vals[7] = {0u, 0u, 0x3E8u, 0xFFFFEF9Eu, 0x01400000u, 0x155u, 0x100u};

    /* InitGeom from a state where every register it writes is garbage and every other register holds a distinct value */
    for (i = 0; i < 24; i++) {
        pc_gte_ctc2((u32)i, 0x00010001u * (u32)(i + 1));
    }
    for (i = 0; i < 7; i++) {
        pc_gte_ctc2((u32)init_regs[i], 0x0BAD0BADu);
    }
    snapshot(before);
    InitGeom();
    expect_changed(before, init_regs, init_vals, 7, __LINE__);
    /* a second call changes nothing more */
    snapshot(before);
    InitGeom();
    expect_changed(before, init_regs, init_vals, 7, __LINE__);

    /* SetGeomOffset(x, y): OFX = x << 16, OFY = y << 16 (the values the game passes first, then signs and the extremes) */
    {
        static const int offs[2] = {OFX, OFY};
        const struct { s32 x, y; u32 ofx, ofy; } c[] = {
            {0xA0, 0x78, 0x00A00000u, 0x00780000u}, {0, 0, 0u, 0u},   {-1, -2, 0xFFFF0000u, 0xFFFE0000u},
            {0x7FFF, -0x8000, 0x7FFF0000u, 1u << 31}, {0x12345, 3, 0x23450000u, 0x00030000u},
        };

        for (i = 0; i < (int)(sizeof(c) / sizeof(c[0])); i++) {
            u32 vals[2];

            snapshot(before);
            SetGeomOffset(c[i].x, c[i].y);
            vals[0] = c[i].ofx;
            vals[1] = c[i].ofy;
            expect_changed(before, offs, vals, 2, __LINE__);
        }
    }

    /* SetGeomScreen(h): H = h (the register reads back the 16-bit value, so only the values the game passes and the plain ones) */
    {
        static const int hreg[1] = {HREG};
        static const u32 hs[] = {0x180u, 0x3E8u, 0u, 1u, 0x7FFFu};

        for (i = 0; i < (int)(sizeof(hs) / sizeof(hs[0])); i++) {
            u32 vals[1];

            snapshot(before);
            SetGeomScreen((s32)hs[i]);
            vals[0] = hs[i];
            expect_changed(before, hreg, vals, 1, __LINE__);
        }
    }
}

/* ---- libsys: no-ops, with the declared signatures ---------------------------------------------------------------- */

static void test_libsys(void) {
    void (*main_hook)(void) = __main;
    void (*flush)(void) = FlushCache;
    s32 (*init_card)(s32) = InitCARD;
    s32 (*start_card)(void) = StartCARD;
    s32 (*bu_init)(void) = _bu_init;
    u32 before[NCREGS];

    snapshot(before);
    main_hook();
    flush();
    init_card(1);
    start_card();
    bu_init();
    {
        u32 after[NCREGS];
        int i, same = 1;

        snapshot(after);
        for (i = 0; i < NCREGS; i++) {
            same &= after[i] == before[i];
        }
        EQ(same, 1);
    }
}

/* ---- rsin / rcos ------------------------------------------------------------------------------------------------- */

/* The table, from a formula: round(4096 * sin(i * 2 pi / 4096)), which is what the library's table holds (the real-table check,
 * `make pc-gtelib`, compares the library's own bytes; here only a table to read exists). */
static void fill_formula_table(void) {
    int i;

    for (i = 0; i <= 1024; i++) {
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    }
}

/* a table that is no sine (a fixed pseudo-random sequence, in -4096..4096, entry 0 aside): the lookup must read the table, not compute
 * the sine */
static void fill_scrambled_table(void) {
    uint32_t x = 12345u;
    int i;

    for (i = 0; i <= 1024; i++) {
        x = x * 1664525u + 1013904223u;
        D_80092348[i] = (s16)(((x >> 16) % 8193u) - 4096);
    }
    D_80092348[0] = 0;      /* sin 0 = 0 in every real table; whether the half turn reads or negates entry 0 is then unobservable */
}

/* The reference, built differently from the lookup: a full 4,096-entry sine by mirroring the first half (sin(x) = sin(half - x)) and
 * negating it for the second half (sin(x + half) = -sin(x)), from the same quarter table. */
static s16 full[4096];

static void build_full(void) {
    int x;

    for (x = 0; x < 2048; x++) {
        full[x] = x <= 1024 ? D_80092348[x] : D_80092348[2048 - x];
        full[x + 2048] = (s16)-full[x];
    }
}

static int ref_sin(int64_t a) {
    return full[((a % 4096) + 4096) % 4096];
}

static int ref_cos(int64_t a) {
    return full[(((a + 1024) % 4096) + 4096) % 4096];
}

static void compare_all(const char *which) {
    int64_t a;
    uint32_t x = 99u;
    int i;
    static const int32_t edges[] = {INT32_MAX, INT32_MIN, INT32_MAX - 1023, INT32_MAX - 1024, INT32_MIN + 1023, INT32_MIN + 1024, 0x12345,
                                    -0x12345, 0xFFFF, 0x10000, -0x10000, 0x7FFFF000, -0x7FFFF000};

    (void)which;
    for (a = -20000; a <= 20000; a++) {
        s32 s = rsin((s32)a), c = rcos((s32)a);

        if (s != ref_sin(a) || c != ref_cos(a)) {
            check_eq(s, ref_sin(a), "rsin", __LINE__);
            check_eq(c, ref_cos(a), "rcos", __LINE__);
            return;
        }
    }
    for (i = 0; i < (int)(sizeof(edges) / sizeof(edges[0])); i++) {
        EQ(rsin(edges[i]), ref_sin(edges[i]));
        EQ(rcos(edges[i]), ref_cos(edges[i]));
    }
    for (i = 0; i < 20000; i++) {
        int32_t v;

        x = x * 1664525u + 1013904223u;
        v = (int32_t)x;
        if (rsin(v) != ref_sin(v) || rcos(v) != ref_cos(v)) {
            EQ(rsin(v), ref_sin(v));
            EQ(rcos(v), ref_cos(v));
            return;
        }
    }
    n_checks++;
}

static void test_sin_cos(void) {
    int a;

    /* the symbol is where the generated link puts the table: ps1ram plus the PS1 offset */
    EQ((const u8 *)D_80092348 - ps1ram, TABLE_OFFSET);

    fill_formula_table();
    build_full();
    /* spot checks of the formula table by hand: the quadrant points and the first steps (the same round-to-nearest values the library has) */
    EQ(rsin(0), 0);
    EQ(rsin(1), 6);
    EQ(rsin(2), 13);
    EQ(rsin(1024), 4096);
    EQ(rsin(2048), 0);
    EQ(rsin(3072), -4096);
    EQ(rsin(4096), 0);
    EQ(rsin(-1024), -4096);
    EQ(rsin(-1), -6);
    EQ(rcos(0), 4096);
    EQ(rcos(1024), 0);
    EQ(rcos(2048), -4096);
    EQ(rcos(3072), 0);
    EQ(rcos(-1024), 0);
    EQ(rcos(1), 4096);                                  /* round(4096 * cos(2 pi / 4096)) = 4096 - 0.0048 */
    EQ(rsin(1023), 4096);                               /* round(4096 * sin(1023 steps)) = 4096 - 0.0048 */
    EQ(rsin(1025), 4096);
    EQ(rsin(1536), 2896);                               /* sin 135 degrees = 0.70710678 -> 2896.309 */
    EQ(rsin(2560), -2896);
    EQ(rsin(512), 2896);
    for (a = 0; a < 8192; a++) {                        /* every input of two turns: forwards, and the same plus a full turn */
        EQ(rsin(a), ref_sin(a));
        EQ(rcos(a), ref_cos(a));
    }
    compare_all("formula table");

    fill_scrambled_table();
    build_full();
    compare_all("scrambled table");
    for (a = 0; a < 4096; a++) {
        if (rsin(a) != ref_sin(a)) {
            EQ(rsin(a), ref_sin(a));
            break;
        }
    }
}

/* ---- --real: the library's table from the user's EXE --------------------------------------------------------------- */

#define REAL_RANGE 16384            /* every input in -REAL_RANGE .. REAL_RANGE - 1: eight turns, negative included */
#define REAL_EDGES 12
#define REAL_RANDOM 4096

static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static const int32_t real_edges[REAL_EDGES] = {INT32_MAX, INT32_MIN, INT32_MAX - 1023, INT32_MIN + 1024, 0x12345, -0x12345, 0xFFFF,
                                               0x10000, -0x10000, 0x7FFFF000, -0x7FFFF000, 0x40000000};

/* the i-th input: the range, then the edges, then a fixed pseudo-random sequence x -> 1664525 x + 1013904223 from 1 (the wrapper builds the same) */
static int32_t real_input(uint32_t i, uint32_t *rng) {
    if (i < 2u * REAL_RANGE) {
        return (int32_t)i - REAL_RANGE;
    }
    if (i < 2u * REAL_RANGE + REAL_EDGES) {
        return real_edges[i - 2u * REAL_RANGE];
    }
    *rng = *rng * 1664525u + 1013904223u;
    return (int32_t)*rng;
}

/* the EXE's text into ps1ram (the header: psx-spx, "PSX EXE Files"); 0 on success, else a message was printed and the result is the exit status */
static int load_exe_text(const char *exe_path) {
    FILE *f = fopen(exe_path, "rb");
    unsigned char *buf;
    long size;
    uint32_t t_addr, t_size;

    if (f == NULL) {
        fprintf(stderr, "pc-libgtetest: cannot open %s\n", exe_path);
        return 2;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size < 0x800) {
        fclose(f);
        fprintf(stderr, "pc-libgtetest: %s is too short for a PS-X EXE\n", exe_path);
        return 2;
    }
    buf = malloc((size_t)size);
    if (buf == NULL || fread(buf, 1, (size_t)size, f) != (size_t)size) {
        fclose(f);
        free(buf);
        fprintf(stderr, "pc-libgtetest: cannot read %s\n", exe_path);
        return 2;
    }
    fclose(f);
    /* the PS-X EXE header (psx-spx, "PSX EXE Files"): "PS-X EXE", text address at +18h, text size at +1Ch, the text at +800h */
    t_addr = le32(buf + 0x18);
    t_size = le32(buf + 0x1C);
    if (memcmp(buf, "PS-X EXE", 8) != 0 || t_size > (uint32_t)size - 0x800u || (t_addr & PS1_RAM_MASK) + (uint64_t)t_size > PS1_RAM_SIZE ||
        t_addr - PS1_KSEG0_BASE >= PS1_RAM_SIZE) {
        free(buf);
        fprintf(stderr, "pc-libgtetest: %s is not the PS-X EXE this check expects\n", exe_path);
        return 2;
    }
    memcpy(ps1_to_host(t_addr), buf + 0x800, t_size);
    free(buf);
    return 0;
}

static int run_real(const char *exe_path, const char *out_path) {
    FILE *out;
    uint32_t i, rng = 1u;
    const uint32_t total = 2u * REAL_RANGE + REAL_EDGES + REAL_RANDOM;
    char err[512];
    int rc = load_exe_text(exe_path);

    if (rc != 0) {
        return rc;
    }
    out = pc_out_open(out_path, err, sizeof(err));
    if (out == NULL) {
        fprintf(stderr, "pc-libgtetest: %s\n", err);
        return 2;
    }
    for (i = 0; i < total; i++) {
        int32_t rec[3];
        unsigned char bytes[12];
        int k;

        rec[0] = real_input(i, &rng);
        rec[1] = rsin(rec[0]);
        rec[2] = rcos(rec[0]);
        for (k = 0; k < 3; k++) {
            bytes[4 * k + 0] = (unsigned char)((uint32_t)rec[k] & 0xFFu);
            bytes[4 * k + 1] = (unsigned char)(((uint32_t)rec[k] >> 8) & 0xFFu);
            bytes[4 * k + 2] = (unsigned char)(((uint32_t)rec[k] >> 16) & 0xFFu);
            bytes[4 * k + 3] = (unsigned char)(((uint32_t)rec[k] >> 24) & 0xFFu);
        }
        if (fwrite(bytes, 1, sizeof(bytes), out) != sizeof(bytes)) {
            fclose(out);
            fprintf(stderr, "pc-libgtetest: write to %s failed\n", out_path);
            return 2;
        }
    }
    if (fclose(out) != 0) {
        fprintf(stderr, "pc-libgtetest: write to %s failed\n", out_path);
        return 2;
    }
    printf("pc-libgtetest: wrote %u inputs\n", (unsigned)total);
    return 0;
}

/* ---- the matrix and light calls: hand-derived cases (the measured comparison is `make pc-gtemat`) ---------------------------- */

static void set_matrix(MATRIX *m, const s16 v[9], s32 t0, s32 t1, s32 t2) {
    int i;

    for (i = 0; i < 9; i++) {
        m->m[i / 3][i % 3] = v[i];
    }
    m->t[0] = t0;
    m->t[1] = t1;
    m->t[2] = t2;
}

static void test_light_setup(void) {
    u32 before[NCREGS];
    int i;
    MATRIX m;
    static const s16 v[9] = {1, -2, 3, -4, 5, -6, 7, -8, -9};
    static const int back[3] = {13, 14, 15}, far_[3] = {21, 22, 23}, light[5] = {8, 9, 10, 11, 12}, colour[5] = {16, 17, 18, 19, 20};
    static const int fog[2] = {DQA, DQB};

    for (i = 0; i < NCREGS; i++) {
        pc_gte_ctc2((u32)i, 0x00030005u * (u32)(i + 1));
    }
    /* SetBackColor / SetFarColor: the register is the argument << 4 (a 24-bit colour in the register's 20.12 form) */
    {
        const u32 vals[3] = {0x10u, 0xFFFFFFE0u, 0x7FF0u};

        snapshot(before);
        SetBackColor(1, -2, 0x7FF);
        expect_changed(before, back, vals, 3, __LINE__);
        snapshot(before);
        SetFarColor(1, -2, 0x7FF);
        expect_changed(before, far_, vals, 3, __LINE__);
    }
    /* SetColorMatrix / SetLightMatrix: the nine halfwords in the control registers' packing; the translation is not used */
    {
        const u32 vals[5] = {0xFFFE0001u, 0xFFFC0003u, 0xFFFA0005u, 0xFFF80007u, 0xFFFFFFF7u};

        set_matrix(&m, v, 0x11111111, 0x22222222, 0x33333333);
        snapshot(before);
        SetColorMatrix(&m);
        expect_changed(before, colour, vals, 5, __LINE__);
        snapshot(before);
        SetLightMatrix(&m);
        expect_changed(before, light, vals, 5, __LINE__);
    }
    /* SetFogNear(a, h): DQB = 0x1400000 and DQA = -(320 a) / h, truncated toward zero */
    {
        const struct { s32 a, h; u32 dqa; } c[] = {{100, 1000, 0xFFFFFFE0u}, {1000, 1000, 0xFFFFFEC0u}, {-5, 200, 8u}, {1, 1000, 0u}, {100, -1000, 32u}};

        for (i = 0; i < (int)(sizeof(c) / sizeof(c[0])); i++) {
            const u32 vals[2] = {c[i].dqa, 0x01400000u};

            snapshot(before);
            SetFogNear(c[i].a, c[i].h);
            expect_changed(before, fog, vals, 2, __LINE__);
        }
    }
}

static void expect_matrix(const MATRIX *m, const s16 v[9], int line) {
    int i;

    for (i = 0; i < 9; i++) {
        check_eq(m->m[i / 3][i % 3], v[i], "a matrix element", line);
    }
}

static void test_matrix_math(void) {
    MATRIX a, b, out;
    VECTOR vec, res;
    SVECTOR sv;
    int i;
    static const s16 seq[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    static const s16 seq_t[9] = {1, 4, 7, 2, 5, 8, 3, 6, 9};
    static const s16 diag[9] = {0x2000, 0, 0, 0, 0x1000, 0, 0, 0, 0x800};
    static const s16 ones[9] = {0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000, 0x1000};
    static const s16 rows[9] = {0x2000, 0x2000, 0x2000, 0x1000, 0x1000, 0x1000, 0x800, 0x800, 0x800};
    static const s16 max[9] = {0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF};
    static const s16 ident[9] = {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000};
    u32 before[NCREGS];

    /* TransposeMatrix(m, out): the nine halfwords swapped across the diagonal, the translation and pad left alone, in place allowed, returns out */
    set_matrix(&a, seq, 10, 20, 30);
    set_matrix(&out, ident, 7, 8, 9);
    EQ(TransposeMatrix(&a, &out) == &out, 1);
    expect_matrix(&out, seq_t, __LINE__);
    EQ(out.t[1], 8);
    expect_matrix(&a, seq, __LINE__);
    EQ(TransposeMatrix(&a, &a) == &a, 1);
    expect_matrix(&a, seq_t, __LINE__);
    EQ(a.t[2], 30);

    /* ScaleMatrix(m, v): column j times v[j] / 4096, rounded toward minus infinity, wrapped to 16 bits */
    set_matrix(&a, ones, 1, 2, 3);
    vec = (VECTOR){0x800, 0x1000, 0x2000, 0};
    EQ(ScaleMatrix(&a, &vec) == &a, 1);
    {
        static const s16 want[9] = {0x800, 0x1000, 0x2000, 0x800, 0x1000, 0x2000, 0x800, 0x1000, 0x2000};

        expect_matrix(&a, want, __LINE__);
    }
    set_matrix(&a, seq, 1, 2, 3);
    a.m[0][0] = -1;
    vec = (VECTOR){0x800, 0x1000, 0x1000, 0};
    ScaleMatrix(&a, &vec);
    EQ(a.m[0][0], -1);          /* -2048 >> 12 */
    EQ(a.m[1][0], 2);           /* 4 * 0x800 >> 12 */
    EQ(a.m[2][2], 9);

    /* MulMatrix0(a, b, out): out = a b with each element's sum >> 12, saturated to 16 bits; the translation of out is left alone */
    set_matrix(&a, diag, 1, 2, 3);
    set_matrix(&b, ones, 4, 5, 6);
    set_matrix(&out, seq, 77, 88, 99);
    EQ(MulMatrix0(&a, &b, &out) == &out, 1);
    expect_matrix(&out, rows, __LINE__);
    EQ(out.t[0], 77);
    set_matrix(&a, max, 0, 0, 0);
    set_matrix(&b, max, 0, 0, 0);
    MulMatrix0(&a, &b, &out);
    expect_matrix(&out, max, __LINE__);
    set_matrix(&a, ident, 0, 0, 0);
    set_matrix(&b, seq, 0, 0, 0);
    MulMatrix0(&a, &b, &b);     /* the output may be an input */
    expect_matrix(&b, seq, __LINE__);

    /* ApplyMatrix(m, v, out): out = m v >> 12 as three words, no saturation, translation not added; returns out */
    set_matrix(&a, diag, 1000, 1000, 1000);
    sv = (SVECTOR){100, 200, 300, 0};
    EQ(ApplyMatrix(&a, &sv, &res) == &res, 1);
    EQ(res.vx, 200);
    EQ(res.vy, 200);
    EQ(res.vz, 150);
    set_matrix(&a, max, 0, 0, 0);
    sv = (SVECTOR){0x7FFF, 0x7FFF, -0x8000, 0};
    ApplyMatrix(&a, &sv, &res);
    EQ(res.vx, res.vy);
    EQ(res.vy, res.vz);
    EQ(res.vx, (0x7FFF * 0x7FFF * 2 - 0x7FFF * 0x8000) >> 12);

    /* ApplyMatrixLV(m, v, out): the same for 32-bit vectors: out = m v >> 12 without losing the high bits */
    set_matrix(&a, diag, 0, 0, 0);
    vec = (VECTOR){0x100000, -0x100000, 0x1234567, 0};
    EQ(ApplyMatrixLV(&a, &vec, &res) == &res, 1);
    EQ(res.vx, 0x200000);
    EQ(res.vy, -0x100000);
    EQ(res.vz, 0x1234567 / 2);
    set_matrix(&a, ident, 0, 0, 0);
    vec = (VECTOR){0x12345678, -0x12345678, 0, 0};
    ApplyMatrixLV(&a, &vec, &res);
    EQ(res.vx, 0x12345678);
    EQ(res.vy, -0x12345678);
    EQ(res.vz, 0);

    /* ApplyMatrixSV(m, v, out): the same product as ApplyMatrix, stored as three halfwords saturated to 16 bits (IR1 .. IR3); the pad halfword of out is
     * not written; the translation is not added; returns out; out may be v */
    {
        SVECTOR so = {-1, -1, -1, 0x1234};

        set_matrix(&a, diag, 1000, 1000, 1000);
        sv = (SVECTOR){100, 200, 300, 0};
        EQ(ApplyMatrixSV(&a, &sv, &so) == &so, 1);
        EQ(so.vx, 200);
        EQ(so.vy, 200);
        EQ(so.vz, 150);
        EQ(so.pad, 0x1234);
        set_matrix(&a, max, 0, 0, 0);
        sv = (SVECTOR){0x7FFF, 0x7FFF, 0x7FFF, 0};
        ApplyMatrixSV(&a, &sv, &so);
        EQ(so.vx, 0x7FFF);          /* the sum 3 * 0x7FFF * 0x7FFF >> 12 does not fit: saturated, not wrapped */
        EQ(so.vz, 0x7FFF);
        sv = (SVECTOR){-0x8000, -0x8000, -0x8000, 0};
        ApplyMatrixSV(&a, &sv, &so);
        EQ(so.vy, -0x8000);
        set_matrix(&a, diag, 0, 0, 0);
        sv = (SVECTOR){0x1000, -0x1000, 0x1000, 0};
        ApplyMatrixSV(&a, &sv, &sv);
        EQ(sv.vx, 0x2000);
        EQ(sv.vy, -0x1000);
        EQ(sv.vz, 0x800);
    }

    /* MulMatrix(m0, m1): m0 = m0 m1 (MulMatrix0's product into m0), m1 and m0's translation left alone; returns m0 */
    set_matrix(&a, diag, 1, 2, 3);
    set_matrix(&b, ones, 4, 5, 6);
    EQ(MulMatrix(&a, &b) == &a, 1);
    expect_matrix(&a, rows, __LINE__);
    expect_matrix(&b, ones, __LINE__);
    EQ(a.t[0], 1);
    EQ(a.t[2], 3);
    set_matrix(&a, ident, 0, 0, 0);
    set_matrix(&b, seq, 0, 0, 0);
    MulMatrix(&a, &b);
    expect_matrix(&a, seq, __LINE__);

    /* the register state the matrix calls leave: the rotation matrix of ApplyMatrix and MulMatrix0 is loaded, the pure-math ones touch none */
    for (i = 0; i < NCREGS; i++) {
        pc_gte_ctc2((u32)i, 0x00070003u * (u32)(i + 1));
    }
    snapshot(before);
    set_matrix(&a, seq, 0, 0, 0);
    TransposeMatrix(&a, &a);
    ScaleMatrix(&a, &vec);
    {
        SVECTOR rot = {1, 2, 3, 0};

        RotMatrix(&rot, &a);
        RotMatrixYXZ(&rot, &a);
        RotMatrixY(0x123, &a);
        RotMatrixX(0x123, &a);
        RotMatrixZ(0x123, &a);
    }
    for (i = 0; i < NCREGS; i++) {
        EQ(CREG(i), before[i]);
    }
    set_matrix(&a, seq, 0, 0, 0);
    ApplyMatrix(&a, &sv, &res);
    EQ(CREG(0), 0x00020001u);   /* RT11 RT12 */
    EQ(CREG(4), 9u);            /* RT33 */
}

static void test_rotations_and_numbers(void) {
    MATRIX m;
    SVECTOR r;
    static const s16 ident[9] = {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000};
    int i, j;

    fill_formula_table();
    /* the zero rotation is the unit matrix */
    r = (SVECTOR){0, 0, 0, 0};
    EQ(RotMatrix(&r, &m) == &m, 1);
    expect_matrix(&m, ident, __LINE__);
    RotMatrixYXZ(&r, &m);
    expect_matrix(&m, ident, __LINE__);
    set_matrix(&m, ident, 5, 6, 7);
    EQ(RotMatrixY(0, &m) == &m, 1);
    expect_matrix(&m, ident, __LINE__);
    /* a quarter turn about one axis is a signed permutation with 4096 as the one entry in each row and column (4096 is 1.0) */
    for (j = 0; j < 3; j++) {
        r = (SVECTOR){0, 0, 0, 0};
        (j == 0 ? &r.vx : j == 1 ? &r.vy : &r.vz)[0] = 0x400;
        RotMatrix(&r, &m);
        for (i = 0; i < 9; i++) {
            int e = m.m[i / 3][i % 3];

            EQ(e == 0 || e == 0x1000 || e == -0x1000, 1);
        }
        EQ(m.m[j][j], 0x1000);
    }
    /* a half turn about Y (0x800) negates x and z */
    r = (SVECTOR){0, 0x800, 0, 0};
    RotMatrix(&r, &m);
    EQ(m.m[0][0], -0x1000);
    EQ(m.m[1][1], 0x1000);
    EQ(m.m[2][2], -0x1000);
    /* RotMatrixY(a, m) on the unit matrix is the Y rotation RotMatrix gives for the same angle */
    {
        MATRIX y;

        set_matrix(&y, ident, 0, 0, 0);
        RotMatrixY(0x155, &y);
        r = (SVECTOR){0, 0x155, 0, 0};
        RotMatrix(&r, &m);
        for (i = 0; i < 9; i++) {
            EQ(y.m[i / 3][i % 3], m.m[i / 3][i % 3]);
        }
        RotMatrixYXZ(&r, &m);
        for (i = 0; i < 9; i++) {
            EQ(y.m[i / 3][i % 3], m.m[i / 3][i % 3]);
        }
    }

    /* RotMatrixX / RotMatrixZ(a, m) on the unit matrix are the X and Z rotations RotMatrix gives for the same angle; the translation is left alone, returns m;
     * a quarter turn about X takes y to z (m[2][1] = 1.0, m[1][2] = -1.0) */
    {
        MATRIX x;
        static const s16 qx[9] = {0x1000, 0, 0, 0, 0, -0x1000, 0, 0x1000, 0};

        set_matrix(&x, ident, 5, 6, 7);
        EQ(RotMatrixX(0x400, &x) == &x, 1);
        expect_matrix(&x, qx, __LINE__);
        EQ(x.t[1], 6);
        for (j = 0; j < 2; j++) {
            set_matrix(&x, ident, 0, 0, 0);
            r = (SVECTOR){0, 0, 0, 0};
            if (j == 0) {
                EQ(RotMatrixX(0x155, &x) == &x, 1);
                r.vx = 0x155;
            } else {
                EQ(RotMatrixZ(-0x155, &x) == &x, 1);
                r.vz = -0x155;
            }
            RotMatrix(&r, &m);
            for (i = 0; i < 9; i++) {
                EQ(x.m[i / 3][i % 3], m.m[i / 3][i % 3]);
            }
        }
    }

    /* SquareRoot0: the integer square root, exact on the powers of 4 and the small squares */
    {
        static const s32 sq[][2] = {{0, 0}, {1, 1}, {4, 2}, {16, 4}, {100, 10}, {1024, 32}, {65536, 256}, {0x40000000, 0x8000},
                                      {1000000, 999} /* [M] the library's root is a table approximation, not exact: measured */};

        for (i = 0; i < (int)(sizeof(sq) / sizeof(sq[0])); i++) {
            EQ(SquareRoot0(sq[i][0]), sq[i][1]);
        }
    }
    /* SquareRoot0 of a negative input: one halfword of D_80092348 at entry 750 + i, shifted as for a positive input; the values are what
     * the original returned in Redux (the table here is the formula's, which equals the library's) */
    {
        static const s32 neg[][2] = {{-1, 0}, {-2, 0}, {-4, 0}, {-5, 1}, {-9, 1}, {-17, 3}, {-257, 15}, {-1000000, 470}, {-5241024, 2025},
                                      {INT32_MIN, 31952}, {INT32_MIN + 1, 31952}, {-2130706432, 31960}, {-1073741824, 14956},
                                      {-1073741823, 14956}, {-1073741825, 32504}, {-16777216, 1869}, {-16777217, 4063}};

        fill_formula_table();
        for (i = 0; i < (int)(sizeof(neg) / sizeof(neg[0])); i++) {
            EQ(SquareRoot0(neg[i][0]), neg[i][1]);
        }
        D_80092348[878] = 1234;     /* the entry INT_MIN reads: the result follows the table, it is not computed */
        EQ(SquareRoot0(INT32_MIN), 1234 << 3);
        fill_formula_table();
    }
    /* ratan2(y, x): the angle in 4096ths of a turn: the axes, the diagonal, the quadrants */
    EQ(ratan2(0, 1), 0);
    EQ(ratan2(1, 0), 0x400);
    EQ(ratan2(0, -1), 0x800);
    EQ(ratan2(-1, 0), -0x400);
    EQ(ratan2(1, 1), 0x200);
    EQ(ratan2(1, -1), 0x600);
    EQ(ratan2(-1, 1), -0x200);
    EQ(ratan2(-1, -1), -0x600);
    EQ(ratan2(1000, 1000), 0x200);
    EQ(ratan2(0, 5000), 0);
    EQ(ratan2(0, 0), 0);   /* [M] returns 0 (the title scene calls it with a still camera) */
}

/* catan / ccos: the two CORDIC functions (src/pc/psyq/libgte.c). They read their arctangent tables from ps1ram, at the library's data symbols
 * D_80092B64 (catan, 12 words, ten used) and D_80092B4C (ccos, 6 words), as rsin/rcos read D_80092348; the repository holds no copy of the real words, so this test
 * places SYNTHETIC tables there (a made-up one for the hand-traced rows, a formula one for the properties) and `make pc-gtemat` compares with the real library.
 * Hand-derived rows on the made-up tables T = 1000 500 250 125 60 30 15 8 4 2 (words 10 and 11 are 7, never read) and C = 1000 500 250 125 60 30:
 * catan(0): vector (X, Y) = (4096, 0), z = 0; step i: Y >= 0: X += Y >> i, Y -= X_old >> i, z += T[i], else the mirror (X -= Y >> i, Y += X_old >> i, z -= T[i]):
 * i=0: X 4096, Y -4096, z 1000; i=1: X 6144, Y -2048, z 500; i=2: X 6656, Y -512, z 250; i=3: X 6720, Y 320, z 125; i=4: X 6740, Y -100, z 185;
 * i=5: X 6744, Y 110, z 155; i=6: X 6745, Y 5, z 170; i=7: X 6745, Y -47, z 178; i=8: X 6746, Y -21, z 174; i=9: X 6747, Y -8, z 172: catan(0) = 172.
 * ccos(0): q = 0, l = 0, C(0): vector (2487, 0), z = 0; z >= 0: X -= Y >> i, Y += X_old >> i, z -= C[i], else the mirror:
 * i=0: X 2487, Y 2487, z -1000; i=1: X 3730, Y 1244, z -500; i=2: X 4041, Y 312, z -250; i=3: X 4080, Y -193, z -125; i=4: X 4067, Y -448, z -65;
 * i=5: X 4053, Y -575, z -35; result X - ((Y * z) >> 12) = 4053 - (20125 >> 12) = 4053 - 4 = 4049. The other rows are traced the same way. */
static void fill_cordic_tables(const s32 *t12, const s32 *t6) {
    int i;

    for (i = 0; i < 12; i++) {
        D_80092B64[i] = t12[i];
    }
    for (i = 0; i < 6; i++) {
        D_80092B4C[i] = t6[i];
    }
}

static void test_cordic(void) {
    static const s32 tcat[12] = {1000, 500, 250, 125, 60, 30, 15, 8, 4, 2, 7, 7};
    static const s32 tcos[6] = {1000, 500, 250, 125, 60, 30};
    static const s32 at[][2] = {{0, 172},     {1, 172},        {-1, -172},     {100, 194},     {2048, 646},
                                {4096, 1034}, {-4096, -966},   {32767, 1698},  {-32768, -1698}};
    static const s32 cc[][2] = {{0, 4049},    {100, 4082},     {1023, 2901},   {1024, -2901},  {2048, -4049},
                                {3000, -2908}, {4095, 4049},   {5000, 3073},   {-1, 4049},     {-100, 4082}};
    double tf[12], sum = 0.0;
    s32 formula[12], formula6[6];
    int i;
    s32 a;

    fill_cordic_tables(tcat, tcos);
    for (i = 0; i < (int)(sizeof(at) / sizeof(at[0])); i++) {
        EQ(catan(at[i][0]), at[i][1]);
    }
    for (i = 0; i < (int)(sizeof(cc) / sizeof(cc[0])); i++) {
        EQ(ccos(cc[i][0]), cc[i][1]);
    }
    /* the tables are read at the call, not copied once: a different table gives different results at once; and only ten (six) words are used */
    {
        static const s32 t2[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 99, 99};
        static const s32 c2[6] = {0, 0, 0, 0, 0, 0};

        fill_cordic_tables(t2, c2);
        EQ(catan(0), 0);
        EQ(catan(-5000), 0);
        EQ(ccos(0), -575);   /* z stays 0, so every step turns counter-clockwise: X 2487, 2487-... after six steps X = -575, Y = 4053; the correction term is 0 */
    }
    /* the made-up table again after a change: catan reads D_80092B64[0..9] only */
    fill_cordic_tables(tcat, tcos);
    EQ(catan(0), 172);
    D_80092B64[10] = -12345;
    D_80092B64[11] = 54321;
    EQ(catan(0), 172);

    /* properties on a table from the formula round(4096 / (2 pi) * atan(2^-i)) (computed here, an independent derivation): the result is within the sum
     * of the ten entries, and for |x| <= 4096 within 7 of the real arctangent (the residual after ten steps is atan(2^-9), 1.3 units, plus the rounding of ten entries) */
    for (i = 0; i < 12; i++) {
        tf[i] = lround(4096.0 / (2.0 * 3.14159265358979323846) * atan(pow(2.0, -(double)i)));
        formula[i] = (s32)tf[i];
    }
    for (i = 0; i < 10; i++) {
        sum += tf[i];
    }
    for (i = 0; i < 6; i++) {
        formula6[i] = formula[i];
    }
    fill_cordic_tables(formula, formula6);
    for (a = -70000; a <= 70000; a++) {
        s32 r = catan(a);

        if (r > (s32)sum || r < -(s32)sum) {
            EQ(r, 0);
        }
        if (a >= -4096 && a <= 4096) {
            double ref = atan((double)a / 4096.0) * 4096.0 / (2.0 * 3.14159265358979323846);

            if (fabs((double)r - ref) > 7.0) {
                EQ(r, (s32)ref);
            }
        }
    }
    /* ccos: within 130 of the real cosine over the whole turn, periodic with 4096 for a >= 0, even (the angle is made non-negative first, so the negative side is the mirror, not the shifted one) */
    for (a = 0; a < 4096; a++) {
        double ref = cos((double)a * 2.0 * 3.14159265358979323846 / 4096.0) * 4096.0;

        if (fabs((double)ccos(a) - ref) > 130.0) {
            EQ(ccos(a), (s32)ref);
        }
        EQ(ccos(a + 4096), ccos(a));
        EQ(ccos(-(a + 4096 * 3)), ccos(a));
        EQ(ccos(-a), ccos(a));
    }
}

/* SetRotMatrix / SetTransMatrix / RotTrans / OuterProduct12, the calls the play path adds (docs/pc-port/libgte-set-up-and-libsys.md, "libgte set-up and libsys"): hand-derived
 * cases; the recording comparison is `make pc-gtemat` */
static void test_play_calls(void) {
    u32 before[NCREGS];
    int i;
    MATRIX m, id;
    SVECTOR sv;
    VECTOR a, b, out;
    s32 flag;
    static const s16 v[9] = {1, -2, 3, -4, 5, -6, 7, -8, -9};
    static const s16 ident[9] = {0x1000, 0, 0, 0, 0x1000, 0, 0, 0, 0x1000};
    static const int rot[5] = {0, 1, 2, 3, 4}, trans[3] = {5, 6, 7};

    for (i = 0; i < NCREGS; i++) {
        pc_gte_ctc2((u32)i, 0x00030005u * (u32)(i + 1));
    }
    /* SetRotMatrix: the nine halfwords in RT's packing (control registers 0 .. 4); the translation is not used and nothing else changes */
    {
        const u32 vals[5] = {0xFFFE0001u, 0xFFFC0003u, 0xFFFA0005u, 0xFFF80007u, 0xFFFFFFF7u};

        set_matrix(&m, v, 0x11111111, 0x22222222, 0x33333333);
        snapshot(before);
        SetRotMatrix(&m);
        expect_changed(before, rot, vals, 5, __LINE__);
    }
    /* SetTransMatrix: the three translation words in control registers 5 .. 7; the rotation part is not used */
    {
        const u32 vals[3] = {0x11111111u, 0x22222222u, 0xFFFFFFFDu};

        set_matrix(&m, v, 0x11111111, 0x22222222, -3);
        snapshot(before);
        SetTransMatrix(&m);
        expect_changed(before, trans, vals, 3, __LINE__);
    }
    /* RotTrans(v0, v1, flag): v1 = RT * v0 >> 12 + TR (32-bit words), *flag and the result = FLAG; v1's fourth word is not written */
    set_matrix(&id, ident, -100, 200, -300);
    SetRotMatrix(&id);
    SetTransMatrix(&id);
    sv = (SVECTOR){1, 2, 3, 0};
    out = (VECTOR){7, 7, 7, 0x55};
    flag = 99;
    EQ(RotTrans(&sv, &out, &flag), 0);
    EQ(out.vx, -99);
    EQ(out.vy, 202);
    EQ(out.vz, -297);
    EQ(out.pad, 0x55);
    EQ(flag, 0);
    EQ(pc_gte_mfc2(9), 0xFFFFFF9Du);        /* IR1 .. IR3 = the results (they fit 16 bits) */
    EQ(pc_gte_mfc2(10), 0xCAu);
    EQ(pc_gte_mfc2(11), 0xFFFFFED7u);
    EQ(pc_gte_mfc2(0), 0x00020001u);        /* VXY0 / VZ0 = v0 */
    EQ(pc_gte_mfc2(1), 3u);
    EQ(CREG(0), 0x1000u);                   /* RT and TR are not touched */
    EQ(CREG(5), 0xFFFFFF9Cu);
    sv = (SVECTOR){-1, -2, -3, 0};          /* the RT * v0 term is floored: -4096 >> 12 = -1 */
    RotTrans(&sv, &out, &flag);
    EQ(out.vx, -101);
    EQ(out.vy, 198);
    EQ(out.vz, -303);
    /* a result beyond 16 bits saturates IR (FLAG bits 24 .. 22 for IR1 .. IR3) while MAC and v1 keep the 32-bit value; the error bit 31 is the OR */
    set_matrix(&m, ident, 0x7FFFFFFF, 0x7FFFFFFF, 0x7FFFFFFF);
    SetTransMatrix(&m);
    sv = (SVECTOR){-1, -2, -3, 0};
    EQ((u32)RotTrans(&sv, &out, &flag), 0x81C00000u);
    EQ(out.vx, 0x7FFFFFFE);
    EQ(out.vy, 0x7FFFFFFD);
    EQ(out.vz, 0x7FFFFFFC);
    EQ((u32)flag, 0x81C00000u);
    EQ(pc_gte_mfc2(9), 0x7FFFu);
    EQ(CREG(31), 0x81C00000u);

    /* OuterProduct12(v0, v1, v2): the cross product shifted right by 12 (floor); RT is put back, FLAG is the command's */
    for (i = 0; i < NCREGS; i++) {
        pc_gte_ctc2((u32)i, 0x00050003u * (u32)(i + 1));
    }
    snapshot(before);
    a = (VECTOR){0x2000, 0x3000, 0x4000, 0};
    b = (VECTOR){5, 6, 7, 0};
    out = (VECTOR){7, 7, 7, 0x55};
    OuterProduct12(&a, &b, &out);
    EQ(out.vx, 3 * 7 - 4 * 6);
    EQ(out.vy, 4 * 5 - 2 * 7);
    EQ(out.vz, 2 * 6 - 3 * 5);
    EQ(out.pad, 0x55);
    for (i = 0; i < NCREGS; i++) {
        if (i != 31) {
            EQ(CREG(i), before[i]);
        }
    }
    a = (VECTOR){1, 0, 0, 0};               /* 1 * -1 >> 12 = -1: an arithmetic shift, not a division */
    b = (VECTOR){0, -1, 0, 0};
    OuterProduct12(&a, &b, &out);
    EQ(out.vx, 0);
    EQ(out.vy, 0);
    EQ(out.vz, -1);
    b = (VECTOR){0, 1, 0, 0};
    OuterProduct12(&a, &b, &out);
    EQ(out.vz, 0);
    a = (VECTOR){0x7FFF, 0x7FFF, 0x7FFF, 0};    /* the products are 32 bit: 0x7FFF * 0x7FFF - 0x7FFF * -0x8000 = 0x7FFF * 0xFFFF, shifted */
    b = (VECTOR){0x7FFF, -0x8000, 0x7FFF, 0};
    OuterProduct12(&a, &b, &out);
    EQ(out.vx, (0x7FFF * 0x7FFF - 0x7FFF * -0x8000) >> 12);
    EQ(out.vy, 0);
    EQ(out.vz, (0x7FFF * -0x8000 - 0x7FFF * 0x7FFF) >> 12);
}

static void test_stage_calls(void) {
    VECTOR a, b, out;
    SVECTOR sn, so;
    CVECTOR in, col;
    MATRIX m;
    u32 before[NCREGS];
    int i;
    static const s16 zero[9] = {0};

    /* OuterProduct0(v0, v1, v2): v2 = v0 x v1, 32-bit results; RT and the rest of the control registers come back as they were; v2's fourth word is not written */
    for (i = 0; i < NCREGS; i++) {
        pc_gte_ctc2((u32)i, 0x00050003u * (u32)(i + 1));
    }
    snapshot(before);
    a = (VECTOR){1, 0, 0, 0};
    b = (VECTOR){0, 1, 0, 0};
    out = (VECTOR){7, 7, 7, 0x55};
    OuterProduct0(&a, &b, &out);
    EQ(out.vx, 0);
    EQ(out.vy, 0);
    EQ(out.vz, 1);
    EQ(out.pad, 0x55);
    for (i = 0; i < NCREGS; i++) {
        if (i != 31) {          /* FLAG is the command's */
            EQ(CREG(i), before[i]);
        }
    }
    a = (VECTOR){2, 3, 4, 0};
    b = (VECTOR){5, 6, 7, 0};
    OuterProduct0(&a, &b, &out);
    EQ(out.vx, 3 * 7 - 4 * 6);
    EQ(out.vy, 4 * 5 - 2 * 7);
    EQ(out.vz, 2 * 6 - 3 * 5);
    a = (VECTOR){0x7FFF, 0x7FFF, 0x7FFF, 0};        /* the products are not shifted or clamped: 32-bit results */
    b = (VECTOR){0x7FFF, -0x8000, 0x7FFF, 0};
    OuterProduct0(&a, &b, &out);
    EQ(out.vx, 0x7FFF * 0x7FFF - 0x7FFF * -0x8000);
    EQ(out.vy, 0);
    EQ(out.vz, 0x7FFF * -0x8000 - 0x7FFF * 0x7FFF);

    /* VectorNormal(v0, v1): v1 = v0 * 4096 / |v0| by the library's table, returns the sum of squares (a zero vector or a sum of 2^31 and more never returns) */
    a = (VECTOR){1, 0, 0, 0};
    EQ(VectorNormal(&a, &out), 1);
    EQ(out.vx, 4096);
    EQ(out.vy, 0);
    a = (VECTOR){0, 0, -2, 0};
    EQ(VectorNormal(&a, &out), 4);
    EQ(out.vz, -4096);
    a = (VECTOR){3, 4, 0, 0};
    EQ(VectorNormal(&a, &out), 25);
    EQ(out.vx, 2457);           /* idx 100, IR0 = 3276, shift (31 - 27) >> 1 = 2: 3 * 3276 >> 2 */
    EQ(out.vy, 3276);
    EQ(pc_gte_mfc2(30), 25u);   /* LZCS = the sum, LZCR its count of leading zeros */
    EQ(pc_gte_mfc2(31), 27u);
    a = (VECTOR){0x10001, 0, 0, 0};                 /* the halfword wraps: this is (1, 0, 0) */
    EQ(VectorNormal(&a, &out), 1);
    EQ(out.vx, 4096);
    a = (VECTOR){-32768, 0, 0, 0};
    EQ(VectorNormal(&a, &out), 0x40000000);
    EQ(out.vx, -4096);
    /* VectorNormalS(v0, v1): the same with halfwords; the fourth halfword is left alone */
    a = (VECTOR){3, 4, 0, 0};
    so = (SVECTOR){9, 9, 9, 0x1234};
    VectorNormalS(&a, &so);
    EQ(so.vx, 2457);
    EQ(so.vy, 3276);
    EQ(so.vz, 0);
    EQ(so.pad, 0x1234);

    /* NormalColorCol(v0, v1, v2): the NCCS command on the light, colour and back-colour registers. With no light and a back colour of 1.0 (SetBackColor(256, ...) is
     * 0x1000) the colour comes back unchanged with its code byte; with a back colour of 0 it is black with the code */
    set_matrix(&m, zero, 0, 0, 0);
    SetLightMatrix(&m);
    SetColorMatrix(&m);
    sn = (SVECTOR){0, 0x1000, 0, 0};
    in = (CVECTOR){10, 100, 200, 0x34};
    col = (CVECTOR){1, 2, 3, 4};
    SetBackColor(256, 256, 256);
    NormalColorCol(&sn, &in, &col);
    EQ(col.r, 10);
    EQ(col.g, 100);
    EQ(col.b, 200);
    EQ(col.cd, 0x34);
    SetBackColor(0, 0, 0);
    NormalColorCol(&sn, &in, &col);
    EQ(col.r, 0);
    EQ(col.g, 0);
    EQ(col.b, 0);
    EQ(col.cd, 0x34);
    SetBackColor(128, 128, 128);    /* half: about half the colour (the FIFO value is floor(RGB * 2048 / 4096 / ...)) */
    NormalColorCol(&sn, &in, &col);
    EQ(col.r, 5);
    EQ(col.g, 50);
    EQ(col.b, 100);
}

/* ---- the calls that stop the program (the original traps or reads outside its table) ----------------------------------------- */

/* runs call number `which` in a child (stderr into a pipe, no core dump): it must die by SIGABRT with `needle` in what it printed */
static void fatal_case(int which, const char *needle) {
#ifdef _WIN32
    char args[64], output[2048];
    uint32_t code;
    int timed_out;
    snprintf(args, sizeof(args), "--test-child %d", which);
    EQ(pc_test_child_run(args, 20000, &code, output, sizeof(output), &timed_out), 1);
    EQ(!timed_out && code == PC_TEST_ABORT, 1);
    EQ(strstr(output, needle) != NULL, 1);
#else
    int fds[2];
    pid_t pid;
    char buf[512] = "";
    int status = 0;
    ssize_t n = 0;

    if (pipe(fds) != 0) {
        EQ(0, 1);
        return;
    }
    pid = fork();
    if (pid == 0) {
        struct rlimit no_core = {0, 0};
        VECTOR v = {0, 0, 0, 0}, o;

        setrlimit(RLIMIT_CORE, &no_core);
        close(fds[0]);
        dup2(fds[1], 2);
        switch (which) {
        case 0: SetFogNear(5, 0); break;
        case 1: ratan2(0, INT32_MIN); break;
        case 2: ratan2(INT32_MIN, 0); break;
        case 5: v = (VECTOR){32767, 32767, 32767, 0}; VectorNormal(&v, &o); break;
        default: break;
        }
        _exit(0);   /* not reached */
    }
    close(fds[1]);
    if (pid > 0) {
        n = read(fds[0], buf, sizeof(buf) - 1);
        waitpid(pid, &status, 0);
    }
    close(fds[0]);
    EQ(pid > 0, 1);
    EQ(WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT, 1);
    EQ(n > 0 && strstr(buf, needle) != NULL, 1);
#endif
}

/* a zero sum of squares: the original returns (Redux, tools/pc/redux_gtemat.py): S = 0, v1 = 0 (VectorNormalS leaves the fourth halfword alone) */
static void test_vnorm_zero(void) {
    VECTOR v = {0, 0, 0, 0}, o = {5, 6, 7, 8};
    VECTOR w = {0x10000, 0x20000, 0, 0};
    SVECTOR so = {5, 6, 7, 8};

    EQ(VectorNormal(&v, &o), 0);
    EQ(o.vx, 0);
    EQ(o.vy, 0);
    EQ(o.vz, 0);
    EQ(o.pad, 8);
    VectorNormalS(&w, &so);
    EQ(so.vx, 0);
    EQ(so.vy, 0);
    EQ(so.vz, 0);
    EQ(so.pad, 8);
}

static void test_fatal_paths(void) {
    fatal_case(0, "SetFogNear(5, 0)");
    fatal_case(1, "ratan2(0, -2147483648)");
    fatal_case(2, "ratan2(-2147483648, 0)");
    fatal_case(5, "overflows 31 bits");
}

/* ---- --replay: the matrix and light calls against the recording ------------------------------------------------------- */

typedef struct {
    const char *name;
    int nargs;
    unsigned ptr_args;          /* bit k: argument k is a PS1 address, passed as a host pointer */
    char ret;                   /* 'p' a pointer (written as its PS1 address), 'i' an integer, 'v' nothing (written as 0) */
    u32 (*call)(u32 a0, u32 a1, u32 a2, u32 a3);
} ReplayFn;

#define H(T, a) ((T *)ps1_to_host(a))

static u32 rp_SetBackColor(u32 a, u32 b, u32 c, u32 d) { (void)d; SetBackColor((s32)a, (s32)b, (s32)c); return 0; }
static u32 rp_SetFarColor(u32 a, u32 b, u32 c, u32 d) { (void)d; SetFarColor((s32)a, (s32)b, (s32)c); return 0; }
static u32 rp_SetColorMatrix(u32 a, u32 b, u32 c, u32 d) { (void)b; (void)c; (void)d; SetColorMatrix(H(MATRIX, a)); return 0; }
static u32 rp_SetLightMatrix(u32 a, u32 b, u32 c, u32 d) { (void)b; (void)c; (void)d; SetLightMatrix(H(MATRIX, a)); return 0; }
static u32 rp_SetFogNear(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; SetFogNear((s32)a, (s32)b); return 0; }
static u32 rp_RotMatrix(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return ps1_from_host(RotMatrix(H(SVECTOR, a), H(MATRIX, b))); }
static u32 rp_RotMatrixYXZ(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; RotMatrixYXZ(H(SVECTOR, a), H(MATRIX, b)); return 0; }
static u32 rp_RotMatrixY(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return ps1_from_host(RotMatrixY((s32)a, H(MATRIX, b))); }
static u32 rp_TransposeMatrix(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return ps1_from_host(TransposeMatrix(H(MATRIX, a), H(MATRIX, b))); }
static u32 rp_MulMatrix0(u32 a, u32 b, u32 c, u32 d) { (void)d; return ps1_from_host(MulMatrix0(H(MATRIX, a), H(MATRIX, b), H(MATRIX, c))); }
static u32 rp_ApplyMatrix(u32 a, u32 b, u32 c, u32 d) { (void)d; return ps1_from_host(ApplyMatrix(H(MATRIX, a), H(SVECTOR, b), H(VECTOR, c))); }
static u32 rp_ApplyMatrixSV(u32 a, u32 b, u32 c, u32 d) { (void)d; return ps1_from_host(ApplyMatrixSV(H(MATRIX, a), H(SVECTOR, b), H(SVECTOR, c))); }
static u32 rp_RotMatrixX(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return ps1_from_host(RotMatrixX((s32)a, H(MATRIX, b))); }
static u32 rp_RotMatrixZ(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return ps1_from_host(RotMatrixZ((s32)a, H(MATRIX, b))); }
static u32 rp_MulMatrix(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return ps1_from_host(MulMatrix(H(MATRIX, a), H(MATRIX, b))); }
static u32 rp_MulMatrix2(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return ps1_from_host(MulMatrix2(H(MATRIX, a), H(MATRIX, b))); }
static u32 rp_ApplyMatrixLV(u32 a, u32 b, u32 c, u32 d) { (void)d; return ps1_from_host(ApplyMatrixLV(H(MATRIX, a), H(VECTOR, b), H(VECTOR, c))); }
static u32 rp_ScaleMatrix(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return ps1_from_host(ScaleMatrix(H(MATRIX, a), H(VECTOR, b))); }
static u32 rp_OuterProduct0(u32 a, u32 b, u32 c, u32 d) { (void)d; OuterProduct0(H(VECTOR, a), H(VECTOR, b), H(VECTOR, c)); return 0; }
static u32 rp_OuterProduct12(u32 a, u32 b, u32 c, u32 d) { (void)d; OuterProduct12(H(VECTOR, a), H(VECTOR, b), H(VECTOR, c)); return 0; }
static u32 rp_SetRotMatrix(u32 a, u32 b, u32 c, u32 d) { (void)b; (void)c; (void)d; SetRotMatrix(H(MATRIX, a)); return 0; }
static u32 rp_SetTransMatrix(u32 a, u32 b, u32 c, u32 d) { (void)b; (void)c; (void)d; SetTransMatrix(H(MATRIX, a)); return 0; }
static u32 rp_RotTrans(u32 a, u32 b, u32 c, u32 d) { (void)d; return (u32)RotTrans(H(SVECTOR, a), H(VECTOR, b), H(s32, c)); }
static u32 rp_NormalColorCol(u32 a, u32 b, u32 c, u32 d) { (void)d; NormalColorCol(H(SVECTOR, a), H(CVECTOR, b), H(CVECTOR, c)); return 0; }
static u32 rp_VectorNormal(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return (u32)VectorNormal(H(VECTOR, a), H(VECTOR, b)); }
static u32 rp_VectorNormalS(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; VectorNormalS(H(VECTOR, a), H(SVECTOR, b)); return 0; }
static u32 rp_SquareRoot0(u32 a, u32 b, u32 c, u32 d) { (void)b; (void)c; (void)d; return (u32)SquareRoot0((s32)a); }
static u32 rp_ratan2(u32 a, u32 b, u32 c, u32 d) { (void)c; (void)d; return (u32)ratan2((s32)a, (s32)b); }
static u32 rp_catan(u32 a, u32 b, u32 c, u32 d) { (void)b; (void)c; (void)d; return (u32)catan((s32)a); }
static u32 rp_ccos(u32 a, u32 b, u32 c, u32 d) { (void)b; (void)c; (void)d; return (u32)ccos((s32)a); }

static const ReplayFn replay_fns[] = {
    {"SetBackColor", 3, 0, 'v', rp_SetBackColor},         {"SetFarColor", 3, 0, 'v', rp_SetFarColor},
    {"SetColorMatrix", 1, 1, 'v', rp_SetColorMatrix},     {"SetLightMatrix", 1, 1, 'v', rp_SetLightMatrix},
    {"SetFogNear", 2, 0, 'v', rp_SetFogNear},             {"RotMatrix", 2, 3, 'p', rp_RotMatrix},
    {"RotMatrixYXZ", 2, 3, 'v', rp_RotMatrixYXZ},         {"RotMatrixY", 2, 2, 'p', rp_RotMatrixY},
    {"TransposeMatrix", 2, 3, 'p', rp_TransposeMatrix},   {"MulMatrix0", 3, 7, 'p', rp_MulMatrix0},
    {"ApplyMatrixSV", 3, 7, 'p', rp_ApplyMatrixSV},       {"RotMatrixX", 2, 2, 'p', rp_RotMatrixX},
    {"RotMatrixZ", 2, 2, 'p', rp_RotMatrixZ},             {"MulMatrix", 2, 3, 'p', rp_MulMatrix},
    {"MulMatrix2", 2, 3, 'p', rp_MulMatrix2},
    {"ApplyMatrix", 3, 7, 'p', rp_ApplyMatrix},           {"ApplyMatrixLV", 3, 7, 'p', rp_ApplyMatrixLV},
    {"ScaleMatrix", 2, 3, 'p', rp_ScaleMatrix},           {"SquareRoot0", 1, 0, 'i', rp_SquareRoot0},
    {"ratan2", 2, 0, 'i', rp_ratan2},                     {"catan", 1, 0, 'i', rp_catan},
    {"ccos", 1, 0, 'i', rp_ccos},
    {"OuterProduct0", 3, 7, 'v', rp_OuterProduct0},
    {"OuterProduct12", 3, 7, 'v', rp_OuterProduct12},
    {"SetRotMatrix", 1, 1, 'v', rp_SetRotMatrix},
    {"SetTransMatrix", 1, 1, 'v', rp_SetTransMatrix},
    {"RotTrans", 3, 7, 'i', rp_RotTrans},
    {"NormalColorCol", 3, 7, 'v', rp_NormalColorCol},
    {"VectorNormal", 2, 3, 'i', rp_VectorNormal},
    {"VectorNormalS", 2, 3, 'v', rp_VectorNormalS},
};

/* the value register i (0 .. 63) is loaded with unless a step overrides it: the formula redux/gtemat_probe.lua uses */
static u32 fingerprint(unsigned i) {
    return i * 0x9E3779B1u + 0x7F4A7C15u;
}

/* the load the probe's stub does (tools/pc/redux/gtemat_stub.S): data 0 .. 14, 16 .. 27, 30, then control 0 .. 31; data 15, 28, 29 and 31 are not plain stores */
static void load_registers(const u32 pre[64]) {
    unsigned i;

    for (i = 0; i < 32; i++) {
        if (i != 15 && i != 28 && i != 29 && i != 31) {
            pc_gte_mtc2(i, pre[i]);
        }
    }
    for (i = 0; i < 32; i++) {
        pc_gte_ctc2(i, pre[32 + i]);
    }
}

static int hexval(int c) {
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

static int run_replay(const char *in_path, const char *out_path, const char *exe_path) {
    FILE *in = fopen(in_path, "r");
    FILE *out;
    char *line = NULL;
    size_t cap = 0;
    char case_name[256] = "";
    char tag[256] = "";
    const ReplayFn *fn = NULL;
    u32 args[4] = {0}, pre[64];
    struct { char tag[64]; u32 addr, len; } looks[16];
    int nlooks = 0, in_step = 0, steps = 0, rc = 0;
    char err[512];
    unsigned i;

    if (in == NULL) {
        fprintf(stderr, "pc-libgtetest: cannot open %s\n", in_path);
        return 2;
    }
    if (exe_path != NULL) {
        rc = load_exe_text(exe_path);
        if (rc != 0) {
            fclose(in);
            return rc;
        }
    } else {
        fill_formula_table();
    }
    out = pc_out_open(out_path, err, sizeof(err));
    if (out == NULL) {
        fclose(in);
        fprintf(stderr, "pc-libgtetest: %s\n", err);
        return 2;
    }
    while (getline(&line, &cap, in) > 0) {
        char *p = line, *tok;
        char *save = NULL;

        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == '#' || line[0] == 0) {
            continue;
        }
        tok = strtok_r(p, " ", &save);
        if (strcmp(tok, "case") == 0) {
            snprintf(case_name, sizeof(case_name), "%s", save ? save : "");
        } else if (strcmp(tok, "step") == 0) {
            char *name;
            unsigned k;

            snprintf(tag, sizeof(tag), "%s", strtok_r(NULL, " ", &save));
            name = strtok_r(NULL, " ", &save);
            fn = NULL;
            for (k = 0; k < sizeof(replay_fns) / sizeof(replay_fns[0]); k++) {
                if (strcmp(replay_fns[k].name, name) == 0) {
                    fn = &replay_fns[k];
                }
            }
            if (fn == NULL) {
                fprintf(stderr, "pc-libgtetest: no function %s in the replay table\n", name);
                rc = 2;
                break;
            }
            for (k = 0; k < 4; k++) {
                args[k] = (u32)strtoul(strtok_r(NULL, " ", &save), NULL, 16);
            }
            for (k = 0; k < 64; k++) {
                pre[k] = fingerprint(k);
            }
            nlooks = 0;
            in_step = 1;
        } else if (!in_step) {
            fprintf(stderr, "pc-libgtetest: %s outside a step\n", tok);
            rc = 2;
            break;
        } else if (strcmp(tok, "pre") == 0) {
            char *a;

            while ((a = strtok_r(NULL, " ", &save)) != NULL) {
                unsigned idx = (unsigned)strtoul(a, &a, 10);

                if (*a != '=' || idx >= 64) {
                    fprintf(stderr, "pc-libgtetest: bad pre entry\n");
                    rc = 2;
                    break;
                }
                pre[idx] = (u32)strtoul(a + 1, NULL, 16);
            }
        } else if (strcmp(tok, "mem") == 0) {
            u32 addr = (u32)strtoul(strtok_r(NULL, " ", &save), NULL, 16);
            const char *hex = strtok_r(NULL, " ", &save);
            u8 *dst = ps1_to_host(addr);
            size_t n = hex ? strlen(hex) / 2 : 0, k;

            for (k = 0; k < n; k++) {
                dst[k] = (u8)(hexval(hex[2 * k]) * 16 + hexval(hex[2 * k + 1]));
            }
        } else if (strcmp(tok, "look") == 0) {
            if (nlooks >= 16) {
                fprintf(stderr, "pc-libgtetest: too many look areas\n");
                rc = 2;
                break;
            }
            snprintf(looks[nlooks].tag, sizeof(looks[nlooks].tag), "%s", strtok_r(NULL, " ", &save));
            looks[nlooks].addr = (u32)strtoul(strtok_r(NULL, " ", &save), NULL, 16);
            looks[nlooks].len = (u32)strtoul(strtok_r(NULL, " ", &save), NULL, 10);
            nlooks++;
        } else if (strcmp(tok, "end") == 0) {
            u32 ret, k;

            load_registers(pre);
            ret = fn->call(fn->nargs > 0 ? args[0] : 0, fn->nargs > 1 ? args[1] : 0, fn->nargs > 2 ? args[2] : 0, fn->nargs > 3 ? args[3] : 0);
            fprintf(out, "step %s %s\nret %08x\npost", case_name, tag, fn->ret == 'v' ? 0u : ret);
            for (i = 0; i < 32; i++) {
                fprintf(out, " %08x", pc_gte_mfc2(i));
            }
            for (i = 0; i < 32; i++) {
                fprintf(out, " %08x", pc_gte_cfc2(i));
            }
            fputc('\n', out);
            for (k = 0; k < (u32)nlooks; k++) {
                const u8 *src = ps1_to_host(looks[k].addr);
                u32 b;

                fprintf(out, "mem %s %08x ", looks[k].tag, looks[k].addr);
                for (b = 0; b < looks[k].len; b++) {
                    fprintf(out, "%02x", src[b]);
                }
                fputc('\n', out);
            }
            fputs("end\n", out);
            steps++;
            in_step = 0;
        } else {
            fprintf(stderr, "pc-libgtetest: unknown replay line: %s\n", tok);
            rc = 2;
            break;
        }
    }
    free(line);
    fclose(in);
    if (fclose(out) != 0 && rc == 0) {
        fprintf(stderr, "pc-libgtetest: write to %s failed\n", out_path);
        rc = 2;
    }
    if (rc == 0) {
        printf("pc-libgtetest: replayed %d steps\n", steps);
    }
    return rc;
}

int main(int argc, char **argv) {
#ifdef _WIN32
    if (argc == 3 && strcmp(argv[1], "--test-child") == 0) {
        VECTOR v = {32767, 32767, 32767, 0}, o;
        pc_test_child_init();
        if (strcmp(argv[2], "0") == 0) SetFogNear(5, 0);
        else if (strcmp(argv[2], "1") == 0) ratan2(0, INT32_MIN);
        else if (strcmp(argv[2], "2") == 0) ratan2(INT32_MIN, 0);
        else if (strcmp(argv[2], "5") == 0) VectorNormal(&v, &o);
        return 10;
    }
#endif
    if (argc == 4 && strcmp(argv[1], "--real") == 0) {
        return run_real(argv[2], argv[3]);
    }
    if ((argc == 4 || argc == 5) && strcmp(argv[1], "--replay") == 0) {
        return run_replay(argv[2], argv[3], argc == 5 ? argv[4] : NULL);
    }
    if (argc != 1) {
        fprintf(stderr, "usage: pc_libgtetest [--real EXE OUT | --replay IN OUT [EXE]]\n");
        return 2;
    }
    test_setup_calls();
    test_libsys();
    test_sin_cos();
    test_light_setup();
    test_matrix_math();
    test_rotations_and_numbers();
    test_stage_calls();
    test_play_calls();
    test_cordic();
    test_vnorm_zero();
    test_fatal_paths();
    if (n_failed != 0) {
        printf("pc-libgtetest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-libgtetest: PASS (%d checks)\n", n_checks);
    return 0;
}
