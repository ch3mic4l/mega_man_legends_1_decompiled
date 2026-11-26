/* DATA-OK: test fixtures, not game data. The hex literals are RAM offsets, scratchpad offsets and distances chosen by hand from the asm. */
/* Equivalence test of the MATCHING `Camera_set_shake_from_distance` (src/main/game_80037534.c): the distance-scaled camera shake. The asm (Camera_set_shake_from_distance of the matching
 * build's object), with P the power (a0), N near (a1), F far (a2) and pos (a3):
 *
 *   - P <= 0 (blez, signed): nothing is stored; else
 *   - for each axis the eye halfword at scratchpad +0x28/+0x2A/+0x2C minus pos[0]/[1]/[2] (both lh, sign-extended), stored to a stack slot and squared (mult,
 *     the low word); D = SquareRoot0(the three squares added, 32-bit wrap);
 *   - F < D (sltu, unsigned): nothing is stored; else (D < N only writes the third stack slot) the byte D_800A395F = ((F - D) * P) / (F - N), the product's
 *     low word divided UNSIGNED (divu), the low 8 bits stored.
 *
 * What the memory is: the shake byte with 0x10 bytes on each side (D_800A3950 .. D_800A396F) and the scratchpad words +0x20 .. +0x37; every other byte of
 * both windows must stay as it was. The scratchpad is reached through MEMMAP_PTR(SCRATCHPAD()), as the C does. Both windows and ft_hook_debris are saved
 * first and restored exactly at the end (checked), so the tests that run after this one see what they saw before.
 *
 * Two independent expectations: (1) literal rows `ROWS` (the arguments, the eye, pos and the complete expected window: written from the description above,
 * with distances whose SquareRoot0 is exact (powers of two and 0x500 = the 3-4-5 triangle 0x300, 0x400, 0), not from the C); (2) `model()`, the asm's
 * instructions over the same inputs; on seeded random scenes the C and the model must agree on both windows. The rows cover P = 0 and P < 0, D > F, D == F,
 * D == N, D between N and F, D < N, a negative difference, a product above 0xFF (the byte keeps the low 8 bits) and two that only the unsigned division
 * answers (F = 0xFFFFFFFF, and N > F: a signed division would store 0x02 and 0xE2). Counters assert that the random scenes reach every path.
 * What no scene can show: N == F (the asm's divu by zero runs `break 7`, a trap on the PS1) and a square sum above 0x7FFFFFFF (the PC SquareRoot0 stops on a
 * negative input whose table index the original never reads; the eye and the position are game coordinates within +-0x2D00 of each other here). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "runtime.h"
#include "wraps.h"

#include <stdio.h>
#include <string.h>

void Camera_set_shake_from_distance(s32 power, u32 near, u32 far, s16 *pos);
s32 SquareRoot0(s32 x);

#define SHAKE_OFF 0x000A395Fu /* D_800A395F */
#define WIN_BASE (SHAKE_OFF - 0x0Fu)
#define WIN_LEN 0x20u
#define SP_BASE 0x20u /* scratchpad window: +0x20 .. +0x37 */
#define SP_LEN 0x18u

typedef struct {
    u8 ram[WIN_LEN];
    u8 sp[SP_LEN];
} Img;

static u32 rng_state = 0x398F8u;
static u32 rng(void) {
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}

static u8 *sp_ptr(u32 off) {
    return (u8 *)MEMMAP_PTR(SCRATCHPAD(off));
}

static void take(Img *m) {
    memcpy(m->ram, ps1ram + WIN_BASE, WIN_LEN);
    memcpy(m->sp, sp_ptr(SP_BASE), SP_LEN);
}

static void put(const Img *m) {
    memcpy(ps1ram + WIN_BASE, m->ram, WIN_LEN);
    memcpy(sp_ptr(SP_BASE), m->sp, SP_LEN);
}

/* the eye halfwords at scratchpad +0x28, +0x2A, +0x2C of an image */
static void set_eye(Img *m, s16 ex, s16 ey, s16 ez) {
    memcpy(&m->sp[0x28 - SP_BASE], &ex, 2);
    memcpy(&m->sp[0x2A - SP_BASE], &ey, 2);
    memcpy(&m->sp[0x2C - SP_BASE], &ez, 2);
}

static s32 eye_h(const Img *m, u32 off) {
    s16 h;
    memcpy(&h, &m->sp[off - SP_BASE], 2);
    return h;
}

/* the asm on an image: blez, three lh/lh/subu/mult, SquareRoot0, sltu, mult, divu, sb */
static int model(Img *m, s32 power, u32 near, u32 far, const s16 *pos) {
    u32 a, b, c, d, q;

    if (power <= 0) {
        return 0;
    }
    a = (u32)(eye_h(m, 0x28) - (s32)pos[0]);
    b = (u32)(eye_h(m, 0x2A) - (s32)pos[1]);
    c = (u32)(eye_h(m, 0x2C) - (s32)pos[2]);
    d = (u32)SquareRoot0((s32)(a * a + b * b + c * c));
    if (far < d) {
        return 1;
    }
    q = ((far - d) * (u32)power) / (far - near);
    m->ram[SHAKE_OFF - WIN_BASE] = (u8)q;
    return 2 + (d < near);
}

static void fill(Img *m, u32 tag) {
    u32 i;
    for (i = 0; i < WIN_LEN; i++)
        m->ram[i] = (u8)(((i * 0x2F + tag * 0x51) & 0x3F) | 0x40);
    for (i = 0; i < SP_LEN; i++)
        m->sp[i] = (u8)(((i * 0x1D + tag * 0x33) & 0x3F) | 0x80);
}

/* runs the C on `start` and returns its image in `out` */
static void run_c(const Img *start, Img *out, s32 power, u32 near, u32 far, const s16 *pos) {
    s16 p[3];
    memcpy(p, pos, sizeof(p));
    put(start);
    Camera_set_shake_from_distance(power, near, far, p);
    take(out);
    FT_CHECK(memcmp(p, pos, sizeof(p)) == 0); /* the position is read only */
}

static const struct {
    s32 power;
    u32 near, far;
    s16 eye[3], pos[3];
    int store; /* 0: the window stays as it was */
    u8 byte;
} ROWS[] = {
    {0, 0x100u, 0x800u, {0x100, 0, 0}, {0, 0, 0}, 0, 0},                       /* P = 0 */
    {-5, 0x100u, 0x800u, {0x100, 0, 0}, {0, 0, 0}, 0, 0},                      /* P < 0 */
    {0x1E, 0x100u, 1000u, {0x400, 0, 0}, {0, 0, 0}, 0, 0},                     /* D = 1024 > F */
    {0x1E, 0x100u, 0x400u, {0x400, 0, 0}, {0, 0, 0}, 1, 0x00},                 /* D == F: 0 */
    {0x10, 0x400u, 0x800u, {0, 0x400, 0}, {0, 0, 0}, 1, 0x10},                 /* D == N: 1024 * 16 / 1024 */
    {0x1E, 0x400u, 0x800u, {0x300, 0x400, 0}, {0, 0, 0}, 1, 0x16},             /* D = 0x500: 768 * 30 / 1024 = 22 */
    {0x1E, 0x400u, 0x2800u, {0, 0, 0x100}, {0, 0, 0}, 1, 0x20},                /* D = 256 < N: 9984 * 30 / 9216 = 32 */
    {0x1E, 0x400u, 0x800u, {-0x200, 0x10, 0x20}, {0x200, 0x10, 0x20}, 1, 0x1E}, /* a negative difference: D = 1024 */
    {0x100, 0x64u, 0xFA0u, {0x40, -0x20, 0x7}, {0x40, -0x20, 0x7}, 1, 0x06},   /* D = 0: 4000 * 256 / 3900 = 262 = 0x106 */
    {2, 0u, 0xFFFFFFFFu, {0, 0x100, 0}, {0, 0, 0}, 1, 0x00},                   /* unsigned: 0xFFFFFDFE / 0xFFFFFFFF = 0 */
    {10, 0x900u, 0x800u, {0x300, 0, 0}, {0, -0x400, 0}, 1, 0x00},              /* N > F: 7680 / 0xFFFFFF00 = 0 */
};

void functest_Camera_set_shake_from_distance(void) {
    unsigned r, k;
    u32 tag = 1;
    unsigned reach[5] = {0};

    Img saved, after;
    FtGenHook *saved_hook = ft_hook_debris;

    take(&saved); /* the shared RAM and scratchpad windows, restored exactly at the end */
    ft_hook_debris = NULL; /* the wraps.c double forwards to the production body */

    for (r = 0; r < sizeof(ROWS) / sizeof(ROWS[0]); r++, tag++) {
        Img start, want, mod, got;
        fill(&start, tag);
        set_eye(&start, ROWS[r].eye[0], ROWS[r].eye[1], ROWS[r].eye[2]);
        want = start;
        if (ROWS[r].store) {
            want.ram[SHAKE_OFF - WIN_BASE] = ROWS[r].byte;
        }
        mod = start;
        model(&mod, ROWS[r].power, ROWS[r].near, ROWS[r].far, ROWS[r].pos);
        run_c(&start, &got, ROWS[r].power, ROWS[r].near, ROWS[r].far, ROWS[r].pos);
        if (memcmp(&want, &mod, sizeof(Img)) != 0 || memcmp(&want, &got, sizeof(Img)) != 0) {
            fprintf(stderr, "Camera_set_shake_from_distance test: row %u: want 0x%02X, model 0x%02X, C 0x%02X\n", r, want.ram[SHAKE_OFF - WIN_BASE],
                    mod.ram[SHAKE_OFF - WIN_BASE], got.ram[SHAKE_OFF - WIN_BASE]);
        }
        FT_CHECK(memcmp(&want, &mod, sizeof(Img)) == 0);
        FT_CHECK(memcmp(&want, &got, sizeof(Img)) == 0);
    }

    /* the literal image rejects a stray store next to the byte (the comparison covers the whole window) */
    {
        Img a, b;
        fill(&a, 99);
        b = a;
        b.ram[SHAKE_OFF - WIN_BASE + 1] ^= 1;
        FT_CHECK(memcmp(&a, &b, sizeof(Img)) != 0);
    }

    /* random scenes */
    for (k = 0; k < 20000; k++, tag++) {
        Img start, mod, got;
        s16 pos[3], e[3];
        s32 power;
        u32 near, far, sel = rng(), i;
        int path;

        for (i = 0; i < 3; i++) {
            e[i] = (s16)((s32)(rng() % 0x2D01u) - 0x1680);
            pos[i] = (s16)((s32)(rng() % 0x2D01u) - 0x1680);
        }
        if ((sel & 3) == 0) { /* near the eye: the in-range paths */
            for (i = 0; i < 3; i++)
                pos[i] = (s16)(e[i] + (s16)((s32)(rng() % 0x801u) - 0x400));
        }
        power = (sel & 0x30) == 0 ? -(s32)(rng() & 0xFF) : (s32)(rng() & ((sel & 0x40) ? 0x7FFF : 0x3F));
        near = (sel & 0x80) ? rng() : rng() % 0x1000u;
        far = (sel & 0x100) ? rng() : rng() % 0x3000u;
        if (far == near) {
            far++;
        }
        fill(&start, tag);
        set_eye(&start, e[0], e[1], e[2]);
        mod = start;
        path = model(&mod, power, near, far, pos);
        run_c(&start, &got, power, near, far, pos);
        reach[path]++;
        if (memcmp(&mod, &got, sizeof(Img)) != 0) {
            fprintf(stderr, "Camera_set_shake_from_distance test: scene %u: model 0x%02X, C 0x%02X\n", k, mod.ram[SHAKE_OFF - WIN_BASE], got.ram[SHAKE_OFF - WIN_BASE]);
        }
        FT_CHECK(memcmp(&mod, &got, sizeof(Img)) == 0);
    }
    /* every path: P <= 0, D > F, a store with D >= N, a store with D < N */
    FT_CHECK(reach[0] > 100 && reach[1] > 100 && reach[2] > 100 && reach[3] > 100);

    put(&saved);
    ft_hook_debris = saved_hook;
    take(&after);
    FT_CHECK(memcmp(&after, &saved, sizeof(Img)) == 0 && ft_hook_debris == saved_hook);
}
