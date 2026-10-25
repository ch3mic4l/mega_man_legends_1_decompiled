/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets of the globals and expected values read off the asm and its doc comment. */
/* Equivalence test of the FUNCTIONAL `func_8005D8C4` (src/main/game_800485E4.c; FUNCTIONAL since m7-dwaudit2, the C without the `do { } while (0)` scheduling
 * device that the match needed: it differs from the asm by 5 lines of block layout only). The asm: s16 g94 = D_800BBD94 > 0: return 0; u8 s = D_800BBD85;
 * s != 0 and s != 3: return 1; force == 0: return 0; else func_8005D4F8() (sets D_800BBD85 = 2 and D_800BBD81 = 0x1C when D_800BBD85 is 0, else nothing),
 * D_800BBD82 = 0, D_800BBD83 = 0, the halfword D_800BBD90 = 0, return 1.
 * Expectations: (1) the literal rows (every path: g94 positive / zero / negative / extreme, s in 0, 1, 2, 3, 4, 0xFF, force 0, 1, -1, 0x100) give the stated result and
 * the stated changes to a 64-byte window around the globals, every other byte unchanged; (2) `model()` written differently (a table walk) gives the same on the
 * complete cross product of the inputs, seeded junk in the window; (3) control: two flawed models (the sign of g94 tested as zero-or-more, state 3 treated like 0)
 * must disagree with the C on some row. Hand mutations of the C under test that this test fails are listed in the commit. */
#include "functest.h"

#include "common.h"
#include "runtime.h"

#include <string.h>

s32 func_8005D8C4(s32 force);

#define WIN 0xBBD80u
#define WLEN 0x40u
#define G81 (0xBBD81u - WIN)
#define G82 (0xBBD82u - WIN)
#define G83 (0xBBD83u - WIN)
#define G85 (0xBBD85u - WIN)
#define G90 (0xBBD90u - WIN)
#define G94 (0xBBD94u - WIN)

typedef struct {
    u8 b[WLEN];
} Win;

static void load(Win *w) {
    memcpy(w->b, ps1ram + WIN, WLEN);
}
static void store(const Win *w) {
    memcpy(ps1ram + WIN, w->b, WLEN);
}
static s16 g94(const Win *w) {
    return (s16)(w->b[G94] | ((u32)w->b[G94 + 1] << 8));
}

/* the doc comment, the second way: the outcome picked from a table of (positive?, state class, force?) */
static s32 model(Win *w, s32 force, int flaw) {
    static const int act[2][3][2] = {
        /* g94 <= 0: state 0|3 (force 0, force != 0), other state, (unused) */ {{0, 2}, {1, 1}, {0, 0}},
        /* g94 > 0 */ {{0, 0}, {0, 0}, {0, 0}},
    };
    int pos = flaw == 1 ? g94(w) >= 0 : g94(w) > 0;
    int cls = (w->b[G85] == 0 || (w->b[G85] == 3 && flaw != 2)) ? 0 : 1;
    int a = act[pos][cls][force != 0];

    if (a == 2) {
        if (w->b[G85] == 0) {
            w->b[G85] = 2;
            w->b[G81] = 0x1C;
        }
        w->b[G82] = 0;
        w->b[G83] = 0;
        w->b[G90] = 0;
        w->b[G90 + 1] = 0;
    }
    return a != 0 ? 1 : 0;
}

typedef struct {
    s16 g94;
    u8 s;
    s32 force;
    s32 ret;
    int changed; /* the callee path ran: the halfword D_800BBD90 and the bytes 82, 83 are cleared, 85 -> 2 and 81 -> 0x1C when s was 0 */
} Row;

static const Row rows[] = {
    {1, 0, 0, 0, 0},       {1, 0, 1, 0, 0},      {0x7FFF, 1, 1, 0, 0},  {1, 3, 1, 0, 0},       /* g94 > 0: 0, nothing stored */
    {0, 1, 0, 1, 0},       {-1, 2, 1, 1, 0},     {0, 4, 0, 1, 0},       {-0x8000, 0xFF, 1, 1, 0}, /* state not 0 or 3: 1 */
    {0, 0, 0, 0, 0},       {-1, 3, 0, 0, 0},                                                       /* state 0 or 3, force 0: 0 */
    {0, 0, 1, 1, 1},       {-1, 0, -1, 1, 1},    {-0x8000, 3, 1, 1, 1}, {0, 3, 0x100, 1, 1},     /* the callee path */
};

static u32 seed = 12345;
static u32 rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return seed >> 8;
}

static void junk(Win *w) {
    unsigned i;

    for (i = 0; i < WLEN; i++)
        w->b[i] = (u8)rnd();
}

void functest_func_8005D8C4(void) {
    static const s32 forces[] = {0, 1, -1, 0x100, 0x7FFFFFFF};
    static const s16 g94s[] = {-0x8000, -1, 0, 1, 0x7FFF, 0x100, -0x100};
    static const u8 states[] = {0, 1, 2, 3, 4, 0x80, 0xFF};
    unsigned i, a, b, c, flawed1 = 0, flawed2 = 0;
    Win saved, w, e;

    load(&saved);
    for (i = 0; i < sizeof rows / sizeof rows[0]; i++) {
        Win ref;
        s32 r;

        junk(&w);
        w.b[G94] = (u8)rows[i].g94;
        w.b[G94 + 1] = (u8)((u16)rows[i].g94 >> 8);
        w.b[G85] = rows[i].s;
        ref = w;
        if (rows[i].changed) {
            if (ref.b[G85] == 0) {
                ref.b[G85] = 2;
                ref.b[G81] = 0x1C;
            }
            ref.b[G82] = ref.b[G83] = ref.b[G90] = ref.b[G90 + 1] = 0;
        }
        store(&w);
        r = func_8005D8C4(rows[i].force);
        load(&e);
        FT_CHECK(r == rows[i].ret);
        FT_CHECK(memcmp(e.b, ref.b, WLEN) == 0);
    }
    for (a = 0; a < sizeof g94s / sizeof g94s[0]; a++)
        for (b = 0; b < sizeof states; b++)
            for (c = 0; c < sizeof forces / sizeof forces[0]; c++) {
                Win m, f1, f2;
                s32 r, rm;

                junk(&w);
                w.b[G94] = (u8)g94s[a];
                w.b[G94 + 1] = (u8)((u16)g94s[a] >> 8);
                w.b[G85] = states[b];
                m = f1 = f2 = w;
                rm = model(&m, forces[c], 0);
                flawed1 += model(&f1, forces[c], 1) != rm || memcmp(f1.b, m.b, WLEN) != 0;
                flawed2 += model(&f2, forces[c], 2) != rm || memcmp(f2.b, m.b, WLEN) != 0;
                store(&w);
                r = func_8005D8C4(forces[c]);
                load(&e);
                FT_CHECK(r == rm);
                FT_CHECK(memcmp(e.b, m.b, WLEN) == 0);
            }
    FT_CHECK(flawed1 > 0 && flawed2 > 0); /* the controls: both flawed models are told apart from the right one */
    store(&saved);
}
