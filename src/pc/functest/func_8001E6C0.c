/* Equivalence test of `func_8001E6C0` (MATCHING since m7-farmperm4) (src/main/game_8001DDE4.c): starts the scene's camera move. Title rung of
 * `build/pc/fncov/default.json` (its only callee, func_800398E0, is C and does nothing for the argument 0 it gets).
 * The expectation comes from the original asm, read instruction by instruction (func_8001E6C0.s of the matching build's split):
 *
 *   - the three arguments are shifted left by 16 (the whole register: the upper half of an argument is lost) and stored in the words D_800BC7D0, D_800BC7D4
 *     and D_800BC7D8 in that order of arguments; the byte D_800A395C is set to 3;
 *   - nine words are set to zero: D_800BC750, 754, 758 (a group), D_800BC780, 784, 788 and D_800BC7B0, 7B4, 7B8; and the BYTE D_800BC738 is set to zero (only
 *     that byte: a store byte, the three bytes behind it keep their value);
 *   - six words are copied from the current state, each shifted left by 16 after a mask where there is one: D_800BC740 = D_800A39A0 << 16, D_800BC744 =
 *     D_800A39A4 << 16, D_800BC748 = D_800A39A8 << 16, D_800BC774 = (D_800A396C & 0xFFF) << 16, D_800BC770 = (D_800A3968 & 0xFFF) << 16, D_800BC778 =
 *     (D_800A3964 & 0xFFF) << 16. The current values are loaded before the stores of the targets they feed; no input word is among the outputs;
 *   - the call func_800398E0(0) leaves D_800A395F alone (the callee stores only for a positive argument); nothing else is written.
 *
 * Two independent expectations per case: (1) by construction, a table of the output words (offset, expression of the inputs, written down from the statement above
 * and not from the C); (2) `asm_model()`, the asm's order of loads and stores on a shadow image. Neither calls the C. Synthetic data at the data symbols'
 * offsets in `ps1ram`; every neighbouring byte of the two windows is a random sentinel, so a store at a wrong offset or of the wrong width shows. The inputs
 * are random words and edges (the 12-bit masks at 0xFFF / 0x1000 / the sign), so a swap of two angles shows.
 *
 * The callers (a script over the asm tree: see the report): which values the arguments take at run time was not audited; the test uses every 32-bit value, so
 * no input is left out. */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"

#define SIGN_BIT (1u << 31)

#include <stdio.h>
#include <string.h>

void func_8001E6C0(s32 arg0, s32 arg1, s32 arg2);

#define O_MODE 0x000A395Cu /* D_800A395C (byte) */
#define O_FLAG 0x000A395Fu /* D_800A395F (byte), the callee's */
#define O_CX 0x000A39A0u   /* D_800A39A0, A4, A8 */
#define O_CY 0x000A39A4u
#define O_CZ 0x000A39A8u
#define O_A1 0x000A396Cu /* D_800A396C */
#define O_A2 0x000A3968u /* D_800A3968 */
#define O_A3 0x000A3964u /* D_800A3964 */
#define O_T0 0x000BC7D0u /* the target: D_800BC7D0, D4, D8 */
#define O_T1 0x000BC7D4u
#define O_T2 0x000BC7D8u
#define O_FLG 0x000BC738u /* D_800BC738 (byte) */
#define O_S0 0x000BC740u  /* the start values */
#define O_S1 0x000BC744u
#define O_S2 0x000BC748u
#define O_N1 0x000BC774u /* from D_800A396C */
#define O_N2 0x000BC770u /* from D_800A3968 */
#define O_N3 0x000BC778u /* from D_800A3964 */

#define WIN_IN_LO 0x000A3940u
#define WIN_IN_LEN 0x80u
#define WIN_OUT_LO 0x000BC720u
#define WIN_OUT_LEN 0xE0u

static u8 shadow[PS1_RAM_SIZE];
static u8 want[PS1_RAM_SIZE];

static u32 rng_state = 0x1E6C0u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u32 rd32(const u8 *img, u32 off) {
    u32 v;
    memcpy(&v, img + off, 4);
    return v;
}
static void wr32(u8 *img, u32 off, u32 v) {
    memcpy(img + off, &v, 4);
}

/* the asm over a RAM image: loads early, stores in the asm's order */
static void asm_model(u8 *img, u32 a0, u32 a1, u32 a2) {
    u32 v0, v1, a0r;
    static const u32 ZEROS[] = {0x000BC758u, 0x000BC754u, 0x000BC750u, 0x000BC788u, 0x000BC784u, 0x000BC780u, 0x000BC7B8u, 0x000BC7B4u, 0x000BC7B0u};
    u32 i;

    a0 <<= 16;
    img[O_MODE] = 3;
    v0 = rd32(img, O_CX);
    v1 = rd32(img, O_CY);
    a1 <<= 16;
    wr32(img, O_T0, a0);
    a0r = rd32(img, O_A1);
    a2 <<= 16;
    wr32(img, O_T1, a1);
    wr32(img, O_T2, a2);
    for (i = 0; i < 9; i++)
        wr32(img, ZEROS[i], 0);
    img[O_FLG] = 0;
    v0 <<= 16;
    v1 <<= 16;
    a0r &= 0xFFFu;
    wr32(img, O_S0, v0);
    v0 = rd32(img, O_CZ);
    a0r <<= 16;
    wr32(img, O_N1, a0r);
    wr32(img, O_S1, v1);
    v1 = rd32(img, O_A2);
    v0 <<= 16;
    v1 &= 0xFFFu;
    wr32(img, O_S2, v0);
    v0 = rd32(img, O_A3);
    v1 <<= 16;
    wr32(img, O_N2, v1);
    v0 &= 0xFFFu;
    v0 <<= 16;
    wr32(img, O_N3, v0);
    /* func_800398E0(0): nothing */
}

typedef struct {
    u32 off, val;
} W32;

/* by construction: the table of output words from the statement above */
static int construct(u8 *img, u32 a0, u32 a1, u32 a2) {
    u32 cx = rd32(img, O_CX), cy = rd32(img, O_CY), cz = rd32(img, O_CZ);
    u32 q1 = rd32(img, O_A1), q2 = rd32(img, O_A2), q3 = rd32(img, O_A3);
    W32 t[] = {
        {O_T0, (a0 & 0xFFFFu) * 65536u},
        {O_T1, (a1 & 0xFFFFu) * 65536u},
        {O_T2, (a2 & 0xFFFFu) * 65536u},
        {0x000BC750u, 0},
        {0x000BC754u, 0},
        {0x000BC758u, 0},
        {0x000BC780u, 0},
        {0x000BC784u, 0},
        {0x000BC788u, 0},
        {0x000BC7B0u, 0},
        {0x000BC7B4u, 0},
        {0x000BC7B8u, 0},
        {O_S0, (cx & 0xFFFFu) * 65536u},
        {O_S1, (cy & 0xFFFFu) * 65536u},
        {O_S2, (cz & 0xFFFFu) * 65536u},
        {O_N1, (q1 & 0xFFFu) * 65536u},
        {O_N2, (q2 & 0xFFFu) * 65536u},
        {O_N3, (q3 & 0xFFFu) * 65536u},
    };
    u32 i;

    for (i = 0; i < sizeof(t) / sizeof(t[0]); i++)
        wr32(img, t[i].off, t[i].val);
    img[O_MODE] = 3;
    img[O_FLG] = 0;
    return (int)(sizeof(t) / sizeof(t[0]));
}

static int ncases;

static void copy_windows(u8 *to, const u8 *from) {
    memcpy(to + WIN_IN_LO, from + WIN_IN_LO, WIN_IN_LEN);
    memcpy(to + WIN_OUT_LO, from + WIN_OUT_LO, WIN_OUT_LEN);
}

static void run_case(u32 a0, u32 a1, u32 a2, const u32 *in6) {
    u32 i, bad = 0;
    int ok;

    for (i = 0; i < WIN_IN_LEN; i += 4)
        wr32(ps1ram, WIN_IN_LO + i, rng());
    for (i = 0; i < WIN_OUT_LEN; i += 4)
        wr32(ps1ram, WIN_OUT_LO + i, rng());
    if (in6 != NULL) {
        wr32(ps1ram, O_CX, in6[0]);
        wr32(ps1ram, O_CY, in6[1]);
        wr32(ps1ram, O_CZ, in6[2]);
        wr32(ps1ram, O_A1, in6[3]);
        wr32(ps1ram, O_A2, in6[4]);
        wr32(ps1ram, O_A3, in6[5]);
    }
    copy_windows(shadow, ps1ram);
    copy_windows(want, ps1ram);
    asm_model(shadow, a0, a1, a2);
    construct(want, a0, a1, a2);
    FT_CHECK(memcmp(shadow + WIN_IN_LO, want + WIN_IN_LO, WIN_IN_LEN) == 0 && memcmp(shadow + WIN_OUT_LO, want + WIN_OUT_LO, WIN_OUT_LEN) == 0);

    func_8001E6C0((s32)a0, (s32)a1, (s32)a2);
    ncases++;

    ok = memcmp(ps1ram + WIN_IN_LO, shadow + WIN_IN_LO, WIN_IN_LEN) == 0 && memcmp(ps1ram + WIN_OUT_LO, shadow + WIN_OUT_LO, WIN_OUT_LEN) == 0;
    if (!ok) {
        for (i = 0; i < WIN_OUT_LEN; i++)
            if (ps1ram[WIN_OUT_LO + i] != shadow[WIN_OUT_LO + i]) {
                bad = i;
                break;
            }
        fprintf(stderr, "func_8001E6C0: args 0x%X 0x%X 0x%X: output window +0x%X (0x%X) got 0x%02X want 0x%02X\n", a0, a1, a2, bad, WIN_OUT_LO + bad, ps1ram[WIN_OUT_LO + bad],
                shadow[WIN_OUT_LO + bad]);
    }
    FT_CHECK(ok);
}

/* three draws in a fixed order (the order of a call's arguments is open in C) */
static void run_rand(u32 pin_arg, int pin, const u32 *in6) {
    u32 r0 = rng(), r1 = rng(), r2 = rng();

    run_case(pin == 0 ? pin_arg : r0, pin == 1 ? pin_arg : r1, pin == 2 ? pin_arg : r2, in6);
}

void functest_func_8001E6C0(void) {
    static const u32 EDGE[] = {0u, 1u, 0xFFFFFFFFu, 0x7FFFu, 0x8000u, 0xFFFFu, 0x10000u, 0x7FFFFFFFu, SIGN_BIT, 0xFFFF8000u, 0xFFF0u, 0x12345678u, 0xFFFu, 0x1000u, 0x1FFFu};
    static const u32 MASKE[] = {0u, 0xFFFu, 0x1000u, 0xFFFFF000u, 0xFFFFFFFFu, 0x800u, 0x7FFu, 0x12345u};
    enum { NE = sizeof(EDGE) / sizeof(EDGE[0]), NM = sizeof(MASKE) / sizeof(MASKE[0]) };
    u32 in6[6], i, j, k;

    /* the arguments at their edges: each alone with the others random, and all three equal */
    for (i = 0; i < NE; i++) {
        for (j = 0; j < 6; j++)
            in6[j] = rng();
        run_rand(EDGE[i], 0, in6);
        run_rand(EDGE[i], 1, in6);
        run_rand(EDGE[i], 2, in6);
        run_case(EDGE[i], EDGE[i], EDGE[i], in6);
        run_case(EDGE[i], EDGE[(i + 1) % NE], EDGE[(i + 2) % NE], in6);
    }
    /* the six state words at their edges (each alone; the masks 0xFFF where there is one) */
    for (k = 0; k < 6; k++)
        for (i = 0; i < NE; i++) {
            for (j = 0; j < 6; j++)
                in6[j] = rng();
            in6[k] = EDGE[i];
            run_rand(0, 3, in6);
            in6[k] = MASKE[i % NM];
            run_case(1, 2, 3, in6);
        }
    /* distinct small values: a swap of two sources or two targets shows */
    in6[0] = 0x11;
    in6[1] = 0x22;
    in6[2] = 0x33;
    in6[3] = 0x4A44;
    in6[4] = 0x5B55;
    in6[5] = 0x6C66;
    run_case(0xA, 0xB, 0xC, in6);
    /* the pin: written down by hand from the statement */
    FT_CHECK(rd32(ps1ram, O_T0) == 0x000A0000u && rd32(ps1ram, O_T1) == 0x000B0000u && rd32(ps1ram, O_T2) == 0x000C0000u);
    FT_CHECK(rd32(ps1ram, O_S0) == 0x00110000u && rd32(ps1ram, O_S1) == 0x00220000u && rd32(ps1ram, O_S2) == 0x00330000u);
    FT_CHECK(rd32(ps1ram, O_N1) == 0x0A440000u && rd32(ps1ram, O_N2) == 0x0B550000u && rd32(ps1ram, O_N3) == 0x0C660000u);
    FT_CHECK(ps1ram[O_MODE] == 3 && ps1ram[O_FLG] == 0);
    /* random */
    for (i = 0; i < 6000; i++) {
        for (j = 0; j < 6; j++)
            in6[j] = rng();
        run_rand(0, 3, in6);
    }
    FT_CHECK(ncases > 6000);
}
