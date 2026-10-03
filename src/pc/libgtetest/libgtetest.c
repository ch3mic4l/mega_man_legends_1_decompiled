/* Test of the libgte set-up calls, the libsys no-ops and the sine/cosine lookups (`make pc-test`; docs/pc-port.md, "libgte set-up and
 * libsys"). No game data: the sine table is built here and written to ps1ram through the library's own data symbol, which the PC
 * link places at the PS1 offset (syms.ld). Prints one summary line; exit 0 if every check passed, 1 otherwise.
 *
 * `pc_libgtetest --real EXE OUT` is the C side of `make pc-gtelib` (tools/pc/gtelib_check.py): it loads the user's ROCK_NEO.EXE text into
 * ps1ram, so the library's own table is the one in place, and writes (angle, rsin, rcos) as three little-endian s32 per input for the
 * wrapper to compare with a reference derived from the table bytes. The inputs are `real_input(i)`; the wrapper builds the same list. */
#include "gte.h"
#include "psyq/libapi.h"
#include "psyq/libgte.h"

#include "ps1ptr.h"
#include "runtime.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the library's table (src/pc/psyq/libgte.c): 1,025 halfwords of the first quarter turn */
extern s16 D_80092348[1025];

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
    void (*init_card)(s32) = InitCARD;
    void (*start_card)(void) = StartCARD;
    void (*bu_init)(void) = _bu_init;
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

static int run_real(const char *exe_path, const char *out_path) {
    FILE *f = fopen(exe_path, "rb");
    FILE *out;
    unsigned char *buf;
    long size;
    uint32_t t_addr, t_size, i, rng = 1u;
    const uint32_t total = 2u * REAL_RANGE + REAL_EDGES + REAL_RANDOM;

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
    out = fopen(out_path, "wb");
    if (out == NULL) {
        fprintf(stderr, "pc-libgtetest: cannot create %s\n", out_path);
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

int main(int argc, char **argv) {
    if (argc == 4 && strcmp(argv[1], "--real") == 0) {
        return run_real(argv[2], argv[3]);
    }
    if (argc != 1) {
        fprintf(stderr, "usage: pc_libgtetest [--real EXE OUT]\n");
        return 2;
    }
    test_setup_calls();
    test_libsys();
    test_sin_cos();
    if (n_failed != 0) {
        printf("pc-libgtetest: FAIL (%d of %d checks failed)\n", n_failed, n_checks);
        return 1;
    }
    printf("pc-libgtetest: PASS (%d checks)\n", n_checks);
    return 0;
}
