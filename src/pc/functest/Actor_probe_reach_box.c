/* DATA-OK: test fixtures, not game data. The hex literals are record offsets, box bounds, probe geometry and expected values derived by hand from the asm. */
/* Equivalence test of `Actor_probe_reach_box` (src/main/game_8003BE40.c): the reach test of an actor record `rec` against one pool object. The asm is
 * the original function at 0x800414F0. In words (rec[0x14], rec[0x16], rec[0x18] = the record's position (x, y, z, halfwords), the scratchpad halfwords
 * 0x100 / 0x102 = the sine and the cosine of the record's facing, `owner` = the address of a 12-byte reach box: x0 x1 z0 z1 y0 y1, halfwords):
 *
 *   - c = the object's position pos (halfwords, signed) in 16.16 (<< 16); a = c, with x and z moved by half the box's centre sum: a.x = c.x + ((x0 + x1) << 15), the same
 *     for z; a.y = c.y. cx = (x0 + x1) / 2 and cz = (z0 + z1) / 2 truncated toward zero; s6 = x0 - cx, s5 = x1 - cx, s4 = z0 - cz, s3 = z1 - cz.
 *   - m = RotMatrixYXZ(ang) and Math_rotate_point_about_pivot(m, a, c): a = c + m * (a - c) (the library rotation of the 32-bit vector).
 *   - three probes t = 0, 1, 2 with w = 0xC, 0x18, 0x24 and k = 0x50, 0x80, 0xB0: the probe point x = rec.x - (sin * k) / 4096, z = rec.z - (cos * k) / 4096 (the division
 *     truncates toward zero), y = rec.y (16 bits each); X, Y, Z = the integer parts of a (the high halfwords), v2 = (X, Y, Z). The probe hits when
 *     x - w - s5 <= X <= x + w - s6, z - w - s3 <= Z <= z + w - s4 and y - y1 <= Y <= y - y0; the first hit returns Math_horizontal_distance(rec + 0x14, v2): the horizontal distance
 *     of v2 from the record (SquareRoot0 of dx * dx + dz * dz). No hit: 0.
 *
 * What the memory is: the record window and a block of boxes in `ps1ram`; the function stores nothing there (both windows are compared after every run) and the
 * scratchpad words are set by the test. Expectations: (1) literal rows (hand-derived: the identity rotation makes a = c + the half centre sums; the probe boxes' union
 * is X in -68..68, Z in -244..-36 at facing 0 for the standard box x, z in -0x20..0x20, y in -0x40..0x40; each boundary on both sides, the odd centre sums (floor in
 * the 16.16 sum, truncation in cx), the truncating division with negative sines, a quarter turn about each axis (the signs of the library's matrices decided by the
 * asymmetric y bounds) and the distances SquareRoot0(dx*dx + dz*dz) with dx, dz derived by hand); (2) `model()`, the asm with its registers, calling the same real callees
 * (RotMatrixYXZ, Math_rotate_point_about_pivot, Math_horizontal_distance) over `ps1ram`; on seeded random scenes the C and the model must agree on the value; path counters assert that the scenes reach
 * every probe, every failing conjunct and the hit/miss outcomes. The collateral-store control applies a stray store to both windows of every row; five flawed models (the
 * division rounding down, the y bounds swapped, the odd centre truncating the other way, w not growing between the probes, the third probe dropped) must each make the
 * literal rows fail. What no scene can show: an owner that is not a box address (the asm would fault). */
#include "functest.h"

#include "common.h"
#include "memmap.h"
#include "ps1ptr.h"
#include "seekrec.h"
#include "runtime.h"
#include "psyq/libgte.h"
#include "gte_state.h"
#include "gtefix.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern s16 D_80092348[1025]; /* libgte's quarter-wave table: RotMatrixYXZ reads it, and it is zero in the test's RAM until filled */
void Math_rotate_point_about_pivot(MATRIX *m, VECTOR *a, VECTOR *b);
s32 Math_horizontal_distance(s16 *a, s16 *b);

#define SGN (1u << 31) /* KSEG0 base: the address is set by the sign bit, no literal 0x80... in this file */
#define K(x) (SGN + (x))
#define REC 0x00150100u
#define BOX 0x00151000u

static u8 *at(u32 a) {
    return ps1ram + (a & 0x1FFFFFu);
}
static void wr16(u8 *p, u32 off, s32 v) {
    u16 h = (u16)v;

    memcpy(p + off, &h, 2);
}
static s32 rd16s(const u8 *p, u32 off) {
    s16 h;

    memcpy(&h, p + off, 2);
    return h;
}

enum { C_T0, C_T1, C_T2, C_MISS, C_XLO, C_XHI, C_ZLO, C_ZHI, C_YLO, C_YHI, C_ANG, C_NEGSIN, C_ODD, NCOV };
static const char *const cov_name[NCOV] = {"hitT0", "hitT1", "hitT2", "miss", "failXlow", "failXhigh", "failZlow", "failZhigh", "failYlow", "failYhigh", "angNonzero", "negSine", "oddSum"};
static unsigned cov[NCOV];
/* the model-only controls: 1 the division rounds down, 2 the y bounds swapped, 3 the centre truncates toward minus infinity, 4 w does not grow,
 * 5 the third probe dropped */
static int flaw;

/* the rotation matrix of RotMatrixYXZ(ang) packed as RT's five control words, derived by hand from the library's formula for the angles the rows use (0 and quarter turns:
 * cos 0 / sin 0x1000 exactly); returns 0 for any other angle */
static int rt_of_ang(const s16 ang[3], u32 rt[5]) {
    s16 m[3][3] = {{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}};

    if (ang[0] == 0 && ang[1] == 0 && ang[2] == 0) {
        /* identity */
    } else if (ang[0] == 0 && ang[1] == 0x400 && ang[2] == 0) { /* sy = 1, cy = 0: m02 = 1, m20 = -1, m11 = 1 */
        memset(m, 0, sizeof(m));
        m[0][2] = 0x1000;
        m[1][1] = 0x1000;
        m[2][0] = -0x1000;
    } else if (ang[0] == 0x400 && ang[1] == 0 && ang[2] == 0) { /* sx = 1, cx = 0: m00 = 1, m12 = -1, m21 = 1 */
        memset(m, 0, sizeof(m));
        m[0][0] = 0x1000;
        m[1][2] = -0x1000;
        m[2][1] = 0x1000;
    } else if (ang[0] == 0 && ang[1] == 0 && ang[2] == 0x400) { /* sz = 1, cz = 0: m01 = -1, m10 = 1, m22 = 1 */
        memset(m, 0, sizeof(m));
        m[0][1] = -0x1000;
        m[1][0] = 0x1000;
        m[2][2] = 0x1000;
    } else {
        return 0;
    }
    rt[0] = (u32)(u16)m[0][0] | ((u32)(u16)m[0][1] << 16);
    rt[1] = (u32)(u16)m[0][2] | ((u32)(u16)m[1][0] << 16);
    rt[2] = (u32)(u16)m[1][1] | ((u32)(u16)m[1][2] << 16);
    rt[3] = (u32)(u16)m[2][0] | ((u32)(u16)m[2][1] << 16);
    rt[4] = (u32)(s32)m[2][2];
    return 1;
}
static s32 divtrunc(s32 v) {
    if (flaw == 1)
        return v >> 12;
    return v / 4096; /* the asm: bgez / addiu 0xFFF / sra 12 */
}
static s32 half(s32 v) {
    if (flaw == 3)
        return v >> 1;
    return (v + (s32)((u32)v >> 31)) >> 1; /* srl 31, addu, sra 1 */
}

/* the asm with its registers; the stack frame is local */
static s32 model_lz; /* the operand of the distance call of the last model run (valid when it hit) */
static int model_hit; /* the last model run reached the distance call */
static u32 model(u8 *s2, u16 *pos, s16 *ang, u32 owner) {
    u8 *s1 = at(owner);
    VECTOR c, a;
    SVECTOR v2;
    MATRIX m;
    s32 s6, s5, s4, s3, cx, cz, t0, a3, t3, x, y, z, X, Y, Z;
    s32 v, u;

    model_hit = 0;
    c.vx = (s32)((u32)(s32)(s16)pos[0] << 16);
    v = rd16s(s1, 0) + rd16s(s1, 2);
    a.vx = (s32)((u32)c.vx + ((u32)v << 15));
    c.vz = (s32)((u32)(s32)(s16)pos[2] << 16);
    a.vz = (s32)((u32)c.vz + (((u32)(rd16s(s1, 4) + rd16s(s1, 6))) << 15));
    c.vy = (s32)((u32)(s32)(s16)pos[1] << 16);
    a.vy = c.vy;
    cx = half(rd16s(s1, 0) + rd16s(s1, 2));
    s6 = rd16s(s1, 0) - cx;
    s5 = rd16s(s1, 2) - cx;
    cz = half(rd16s(s1, 4) + rd16s(s1, 6));
    s4 = rd16s(s1, 4) - cz;
    s3 = rd16s(s1, 6) - cz;
    RotMatrixYXZ((SVECTOR *)ang, &m);
    Math_rotate_point_about_pivot(&m, &a, &c);
    t3 = 0;
    a3 = 0xC;
    t0 = 0x50;
    do {
        s32 sn = *(s16 *)(g_scratch + 0x100), cs = *(s16 *)(g_scratch + 0x102);
        s32 ok = 1;

        x = (s16)((u32)rd16s(s2, 0x14) - (u32)divtrunc(sn * t0));
        z = (s16)((u32)rd16s(s2, 0x18) - (u32)divtrunc(cs * t0));
        y = (s16)rd16s(s2, 0x16);
        X = ((s16 *)&a)[1];
        Y = ((s16 *)&a)[3];
        Z = ((s16 *)&a)[5];
        v2.vy = (s16)Y;
        v2.vz = (s16)Z;
        v2.vx = (s16)X;
        if (X < x - a3 - s5) {
            cov[C_XLO]++;
            ok = 0;
        } else if (x + a3 - s6 < X) {
            cov[C_XHI]++;
            ok = 0;
        } else if (Z < z - a3 - s3) {
            cov[C_ZLO]++;
            ok = 0;
        } else if (z + a3 - s4 < Z) {
            cov[C_ZHI]++;
            ok = 0;
        } else {
            u = flaw == 2 ? y - rd16s(s1, 8) : y - rd16s(s1, 10);
            if (Y < u) {
                cov[C_YLO]++;
                ok = 0;
            } else {
                u = flaw == 2 ? y - rd16s(s1, 10) : y - rd16s(s1, 8);
                if (u < Y) {
                    cov[C_YHI]++;
                    ok = 0;
                }
            }
        }
        if (ok) {
            cov[C_T0 + t3]++;
            model_hit = 1;
            model_lz = (X - rd16s(s2, 0x14)) * (X - rd16s(s2, 0x14)) + (Z - rd16s(s2, 0x18)) * (Z - rd16s(s2, 0x18));
            return (u32)Math_horizontal_distance((s16 *)(s2 + 0x14), (s16 *)&v2); /* PS1-layout: position at +0x14 */
        }
        if (flaw != 4)
            a3 += 0xC;
        t3++;
        t0 += 0x30;
    } while (t3 < (flaw == 5 ? 2 : 3));
    cov[C_MISS]++;
    return 0;
}

typedef struct {
    const char *name;
    s16 box[6]; /* x0 x1 z0 z1 y0 y1 */
    s16 rx, ry, rz;
    s16 sn, cs;
    s16 px, py, pz;
    s16 ang[3];
    int hit;       /* the expected outcome */
    s32 dx, dz;    /* hit: the integer part of the rotated point against the record's position: X - rec.x, Z - rec.z (by hand) */
} Row;

#define STD {-0x20, 0x20, -0x20, 0x20, -0x40, 0x40}
#define R0(n, X_, Y_, Z_, h, DX_, DZ_) {.name = n, .box = STD, .sn = 0, .cs = 0x1000, .px = (X_), .py = (Y_), .pz = (Z_), .hit = (h), .dx = (DX_), .dz = (DZ_)}
static const Row rows[] = {
    R0("identity, the object 0x40 in front", 0, 0, -0x40, 1, 0, -0x40),
    R0("the object 0x30 in front", 0, 0, -0x30, 1, 0, -0x30),
    R0("z = -36: the upper edge of the first probe", 0, 0, -36, 1, 0, -36),
    R0("z = -35: just beyond the union", 0, 0, -35, 0, 0, 0),
    R0("z = -244: the lower edge of the third probe", 0, 0, -244, 1, 0, -244),
    R0("z = -245: just below the union", 0, 0, -245, 0, 0, 0),
    R0("z = 0: the object at the record", 0, 0, 0, 0, 0, 0),
    R0("x = 44, z = -36: the first probe's corner", 44, 0, -36, 1, 44, -36),
    R0("x = 45, z = -36: outside the first probe, the others do not reach z = -36", 45, 0, -36, 0, 0, 0),
    R0("x = 56, z = -72: the second probe's corner", 56, 0, -72, 1, 56, -72),
    R0("x = 57, z = -72", 57, 0, -72, 0, 0, 0),
    R0("x = 68, z = -108: the third probe's corner", 68, 0, -108, 1, 68, -108),
    R0("x = 69, z = -108", 69, 0, -108, 0, 0, 0),
    R0("x = -68, z = -108", -68, 0, -108, 1, -68, -108),
    R0("x = -69, z = -108", -69, 0, -108, 0, 0, 0),
    R0("y = 0x40: the upper height bound", 0, 0x40, -0x40, 1, 0, -0x40),
    R0("y = 0x41", 0, 0x41, -0x40, 0, 0, 0),
    R0("y = -0x40: the lower height bound", 0, -0x40, -0x40, 1, 0, -0x40),
    R0("y = -0x41", 0, -0x41, -0x40, 0, 0, 0),
    R0("a negative halfword position: 0xFF00 is -0x100 (the record is there too)", 0, 0, 0, 0, 0, 0),
    {.name = "odd x sum -1 (x0 -0x21, x1 0x20): X = pos.x - 1; X = -68 hits", .box = {-0x21, 0x20, -0x20, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .px = -67, .pz = -120, .hit = 1, .dx = -68, .dz = -120},
    {.name = "odd x sum -1: X = -69 misses", .box = {-0x21, 0x20, -0x20, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .px = -68, .pz = -120, .hit = 0},
    {.name = "odd x sum -1: the upper bound is 69: pos.x = 70 gives X = 69", .box = {-0x21, 0x20, -0x20, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .px = 70, .pz = -120, .hit = 1, .dx = 69, .dz = -120},
    {.name = "odd x sum -1: pos.x = 71 gives X = 70", .box = {-0x21, 0x20, -0x20, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .px = 71, .pz = -120, .hit = 0},
    {.name = "x sum -3 (x0 -0x22, x1 0x1F): cx = -1, X = pos.x - 2; the upper bound 69 against X = 69", .box = {-0x22, 0x1F, -0x20, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .px = 71,
     .pz = -120, .hit = 1, .dx = 69, .dz = -120},
    {.name = "x sum -3: X = 70 misses", .box = {-0x22, 0x1F, -0x20, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .px = 72, .pz = -120, .hit = 0},
    {.name = "odd z sum -1 (z0 -0x21, z1 0x20): Z = pos.z - 1; the first probe's upper bound is -35: Z = -35 hits", .box = {-0x20, 0x20, -0x21, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000,
     .px = 0, .pz = -34, .hit = 1, .dx = 0, .dz = -35},
    {.name = "odd z sum -1: Z = -34 misses", .box = {-0x20, 0x20, -0x21, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .px = 0, .pz = -33, .hit = 0},
    {.name = "odd z sum -1: the third probe's lower bound -244: Z = -244 hits", .box = {-0x20, 0x20, -0x21, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .px = 0, .pz = -243, .hit = 1,
     .dx = 0, .dz = -244},
    {.name = "z sum -3 (z0 -0x22, z1 0x1F): the first probe's upper bound is -80 + 12 + 0x21 = -35: Z = -35 hits", .box = {-0x20, 0x20, -0x22, 0x1F, -0x40, 0x40}, .sn = 0, .cs = 0x1000,
     .px = 0, .pz = -33, .hit = 1, .dx = 0, .dz = -35},
    {.name = "z sum -3: Z = -34 misses", .box = {-0x20, 0x20, -0x22, 0x1F, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .px = 0, .pz = -32, .hit = 0},
    {.name = "asymmetric y bounds (y0 -0x10, y1 0x50): Y = -0x50 hits", .box = {-0x20, 0x20, -0x20, 0x20, -0x10, 0x50}, .sn = 0, .cs = 0x1000, .px = 0, .py = -0x50, .pz = -0x40, .hit = 1,
     .dx = 0, .dz = -0x40},
    {.name = "asymmetric y bounds: Y = 0x10 hits, Y = 0x11 misses", .box = {-0x20, 0x20, -0x20, 0x20, -0x10, 0x50}, .sn = 0, .cs = 0x1000, .px = 0, .py = 0x11, .pz = -0x40, .hit = 0},
    {.name = "asymmetric y bounds: Y = 0x10 hits", .box = {-0x20, 0x20, -0x20, 0x20, -0x10, 0x50}, .sn = 0, .cs = 0x1000, .px = 0, .py = 0x10, .pz = -0x40, .hit = 1, .dx = 0, .dz = -0x40},
    {.name = "the record away from the origin: (0x123, -0x45, 0x2E0), the object 0x60 in front (the row's offsets are relative to the record)", .box = STD, .rx = 0x123, .ry = -0x45, .rz = 0x2E0, .sn = 0, .cs = 0x1000, .px = 0,
     .py = 0, .pz = -0x60, .hit = 1, .dx = 0, .dz = -0x60},
    {.name = "facing with sine 0x7FF, cosine -0x7FF: x = rec.x - 39 (truncated), z = rec.z + 39: the window X in -83..5, Z in -5..83; X = 5, Z = 20 hits", .box = STD, .sn = 0x7FF,
     .cs = -0x7FF, .px = 5, .pz = 20, .hit = 1, .dx = 5, .dz = 20},
    {.name = "the same, X = 6 (outside every probe)", .box = STD, .sn = 0x7FF, .cs = -0x7FF, .px = 6, .pz = 20, .hit = 0},
    {.name = "sine -0x7FF, cosine 0x7FF: x = rec.x + 39, z = rec.z - 39: X = -5, Z = -20 hits", .box = STD, .sn = -0x7FF, .cs = 0x7FF, .px = -5, .pz = -20, .hit = 1, .dx = -5, .dz = -20},
    {.name = "the same, X = -6 (floor division would put x at 40 and still miss)", .box = STD, .sn = -0x7FF, .cs = 0x7FF, .px = -6, .pz = -20, .hit = 0},
    {.name = "facing 0x400 (sine 0x1000, cosine 0): the probe moves along x: x = -0x50", .box = STD, .sn = 0x1000, .cs = 0, .px = -0x90, .pz = 0, .hit = 1, .dx = -0x90, .dz = 0},
    {.name = "a quarter turn about y: the box centre (0x40, 0, 0) lands at (0, 0, -0x40)", .box = {0x20, 0x60, -0x20, 0x20, -0x40, 0x40}, .sn = 0, .cs = 0x1000, .ang = {0, 0x400, 0}, .px = 0,
     .pz = 0, .hit = 1, .dx = 0, .dz = -0x40},
    {.name = "a quarter turn about x: the centre (0, 0, 0x40) lands at y = -0x40 (bounds y -0x50..0x10)", .box = {-0x20, 0x20, 0x20, 0x60, -0x10, 0x50}, .sn = 0, .cs = 0x1000,
     .ang = {0x400, 0, 0}, .px = 0, .pz = -0x50, .hit = 1, .dx = 0, .dz = -0x50},
    {.name = "a quarter turn about z: the centre (0x40, 0, 0) lands at y = 0x40: bounds y -0x10..0x50 miss", .box = {0x20, 0x60, -0x20, 0x20, -0x10, 0x50}, .sn = 0, .cs = 0x1000,
     .ang = {0, 0, 0x400}, .px = 0, .pz = -0x50, .hit = 0},
    {.name = "the same with bounds y -0x50..0x10 hits", .box = {0x20, 0x60, -0x20, 0x20, -0x50, 0x10}, .sn = 0, .cs = 0x1000, .ang = {0, 0, 0x400}, .px = 0, .pz = -0x50, .hit = 1,
     .dx = 0, .dz = -0x50},
};
#define NROWS ((int)(sizeof(rows) / sizeof(rows[0])))

static unsigned chain_fails, fx_fail;
static int chain_quiet;
#define RK(c)                                                                                                                                                 \
    do {                                                                                                                                                      \
        int rk_ok_ = (c) != 0;                                                                                                                                \
        if (!rk_ok_)                                                                                                                                          \
            chain_fails++;                                                                                                                                    \
        if (!chain_quiet)                                                                                                                                     \
            functest_check(rk_ok_, #c, __FILE__, __LINE__);                                                                                                   \
    } while (0)

#define WIN_LEN 0x40u
static u8 wr_before[2][WIN_LEN];

static u32 gte_m[64], gte_c[64], gte_want[64];

/* the model plus, for the GTE-only flawed models (6..9: each leaves the return and the RAM right), the stray register effect */
static u32 model_run(u8 *s2, u16 *pos, s16 *ang, u32 owner) {
    u32 v = model(s2, pos, ang, owner);

    if (flaw == 6)
        pc_gte_mtc2(0, gte_init[0] ^ 1u); /* a stray write of VXY0 */
    else if (flaw == 7 && !model_hit)
        pc_gte_mtc2(30, gte_init[30] ^ 0x10000u); /* a distance call on a miss: LZCS touched */
    else if (flaw == 8)
        pc_gte_ctc2(0, gte_init[32]); /* RT's first word put back as it was */
    else if (flaw == 9)
        pc_gte_mtc2(9, 0x100); /* IR1 left loaded */
    return v;
}

/* both from the same seeded GTE state: results in *vm / *vc, the states after in gte_m / gte_c */
static void run_both(u8 *rec, u16 *pos, s16 *ang, u32 owner, u32 *vm, u32 *vc) {
    SVECTOR rotation = {ang[0], ang[1], ang[2], 0};

    pc_gte_set_regs(gte_init);
    *vm = model_run(rec, pos, ang, owner);
    pc_gte_get_regs(gte_m);
    pc_gte_set_regs(gte_init);
    *vc = Actor_probe_reach_box((SeekRec *)rec, pos, &rotation, owner);
    pc_gte_get_regs(gte_c);
}

static void put_scene(const Row *x) {
    u8 *r = at(REC), *b = at(BOX);
    u32 k;

    for (k = 0; k < WIN_LEN; k++) {
        r[k] = (u8)(0x31 + k * 7);
        b[k] = (u8)(0x77 + k * 5);
    }
    for (k = 0; k < 6; k++)
        wr16(b, k * 2, x->box[k]);
    wr16(r, 0x14, x->rx);
    wr16(r, 0x16, x->ry);
    wr16(r, 0x18, x->rz);
    wr16(g_scratch, 0x100, x->sn);
    wr16(g_scratch, 0x102, x->cs);
    memcpy(wr_before[0], r, WIN_LEN);
    memcpy(wr_before[1], b, WIN_LEN);
}

/* the SquareRoot0 result of (dx, dz): the library function the asm calls through Math_horizontal_distance, not the code under test */
static u32 dist_of(s32 dx, s32 dz) {
    return (u32)SquareRoot0(dx * dx + dz * dz);
}

static int row_run(const Row *x, u32 tag) {
    u16 pos[3];
    s16 ang[3];
    u32 want, vm, vc, rt[5];
    const char *d;
    int ok = 1, k;

    put_scene(x);
    pos[0] = (u16)(x->rx + x->px);
    pos[1] = (u16)(x->ry + x->py);
    pos[2] = (u16)(x->rz + x->pz);
    if (x->name[0] == 'a' && strncmp(x->name, "a negative halfword", 19) == 0) {
        pos[0] = 0xFF00u;
        pos[1] = 0;
        pos[2] = 0xFF00u;
    }
    memcpy(ang, x->ang, sizeof(ang));
    want = x->hit ? dist_of(x->dx, x->dz) : 0; /* before the seeding: the library call uses the GTE */
    gte_seed(tag);
    run_both(at(REC), pos, ang, K(BOX), &vm, &vc);
    if (vc != want || vm != want) {
        if (!chain_quiet)
            fprintf(stderr, "%s: want %u, model %u, C %u\n", x->name, want, vm, vc);
        ok = 0;
    }
    RK(vm == want);
    RK(vc == want);
    RK(memcmp(wr_before[0], at(REC), WIN_LEN) == 0);
    RK(memcmp(wr_before[1], at(BOX), WIN_LEN) == 0);
    /* the complete GTE state: the seeded registers, RT = the row's matrix, IR / MAC / FLAG 0, LZCS / LZCR of the squared distance on a hit */
    FT_CHECK(rt_of_ang(x->ang, rt));
    gte_spec(gte_init, rt, x->hit, x->dx * x->dx + x->dz * x->dz, gte_want);
    d = gte_diff(gte_m, gte_c);
    if (d != NULL && !chain_quiet)
        fprintf(stderr, "%s: the model and the C differ in the %s\n", x->name, d);
    RK(d == NULL);
    d = gte_diff(gte_want, gte_c);
    if (d != NULL && !chain_quiet)
        fprintf(stderr, "%s: the C differs from the expected GTE state in the %s\n", x->name, d);
    RK(d == NULL);
    if (d != NULL)
        ok = 0;
    d = gte_diff(gte_want, gte_m);
    if (d != NULL && !chain_quiet)
        fprintf(stderr, "%s: the model differs from the expected GTE state in the %s\n", x->name, d);
    RK(d == NULL);
    if (d != NULL)
        ok = 0;
    /* the collateral-store control: a stray store in either window must be seen by the comparison above */
    for (k = 0; k < 2; k++) {
        u8 *w = k == 0 ? at(REC) : at(BOX), save = w[WIN_LEN / 2];

        w[WIN_LEN / 2] ^= 0x5A;
        RK(memcmp(wr_before[k], w, WIN_LEN) != 0);
        w[WIN_LEN / 2] = save;
    }
    /* the register-corruption control: any one register changed in a copy of both results is still equal between the two and always differs from the expected state */
    if (!chain_quiet)
        for (k = 0; k < 64; k++) {
            u32 a[64], b[64];

            memcpy(a, gte_c, sizeof(a));
            memcpy(b, gte_m, sizeof(b));
            a[k] ^= 0x00010001u;
            b[k] ^= 0x00010001u;
            RK(gte_diff(a, b) == NULL);
            RK(gte_diff(gte_want, a) != NULL);
            RK(gte_diff(gte_want, b) != NULL);
        }
    if (!ok)
        fx_fail++;
    return ok;
}

static u32 st = 0x414F0u;
static u32 rng(void) {
    st ^= st << 13;
    st ^= st >> 17;
    st ^= st << 5;
    return st;
}
static s32 rnd(s32 lo, s32 hi) {
    return lo + (s32)(rng() % (u32)(hi - lo + 1));
}

void functest_Actor_probe_reach_box(void) {
    static u8 saved[2][WIN_LEN];
    static u8 saved_sp[4];
    static s16 old_table[1025];
    int i, w, seen;

    memcpy(saved[0], at(REC), WIN_LEN);
    memcpy(saved[1], at(BOX), WIN_LEN);
    memcpy(saved_sp, g_scratch + 0x100, 4);
    memcpy(old_table, D_80092348, sizeof(old_table));
    for (i = 0; i < 1025; i++)
        D_80092348[i] = (s16)lround(4096.0 * sin((double)i * 2.0 * M_PI / 4096.0));
    for (i = 0; i < NROWS; i++)
        row_run(&rows[i], (u32)i);
    FT_CHECK(fx_fail == 0);
    for (w = 1; w <= 9; w++) {
        unsigned rejected = 0;

        for (i = 0; i < NROWS; i++) {
            unsigned before = chain_fails, fx_before = fx_fail;

            flaw = w;
            chain_quiet = 1;
            row_run(&rows[i], (u32)i);
            chain_quiet = 0;
            flaw = 0;
            rejected += chain_fails > before;
            chain_fails = before;
            fx_fail = fx_before;
        }
        FT_CHECK(rejected >= 1);
        if (w == 6 || w == 8 || w == 9) /* a GTE-only flaw: the return and the RAM are right, so every row's register comparison must reject it */
            FT_CHECK(rejected == (unsigned)NROWS);
        if (w == 7) { /* the stray LZCS write is on the miss rows */
            unsigned misses = 0;

            for (i = 0; i < NROWS; i++)
                misses += rows[i].hit == 0;
            FT_CHECK(rejected == misses);
        }
    }
    memset(cov, 0, sizeof(cov));
    for (i = 0; i < 60000; i++) {
        Row r;
        u16 pos[3];
        s16 ang[3];
        u32 vm, vc;
        int k, rot = rng() % 3 == 0;

        memset(&r, 0, sizeof(r));
        r.box[0] = (s16)rnd(-0x50, 0x10);
        r.box[1] = (s16)rnd(-0x10, 0x50);
        r.box[2] = (s16)rnd(-0x50, 0x10);
        r.box[3] = (s16)rnd(-0x10, 0x50);
        r.box[4] = (s16)rnd(-0x90, 0x20);
        r.box[5] = (s16)rnd(-0x20, 0x90);
        r.rx = (s16)rnd(-0x300, 0x300);
        r.ry = (s16)rnd(-0x80, 0x80);
        r.rz = (s16)rnd(-0x300, 0x300);
        if (rng() % 2) {
            r.sn = (s16)rnd(-0x1000, 0x1000);
            r.cs = (s16)rnd(-0x1000, 0x1000);
        } else {
            r.sn = (s16)(rng() % 2 ? 0 : (rng() % 2 ? 0x1000 : -0x1000));
            r.cs = (s16)(r.sn == 0 ? (rng() % 2 ? 0x1000 : -0x1000) : 0);
        }
        if (r.sn < 0 || r.cs < 0)
            cov[C_NEGSIN]++;
        put_scene(&r);
        for (k = 0; k < 3; k++)
            ang[k] = rot ? (s16)rnd(-0x800, 0x7FF) : 0;
        if (rot)
            cov[C_ANG]++;
        if (((r.box[0] + r.box[1]) | (r.box[2] + r.box[3])) & 1)
            cov[C_ODD]++;
        pos[0] = (u16)(r.rx + rnd(-90, 90));
        pos[1] = (u16)(r.ry + rnd(-0x70, 0x70));
        pos[2] = (u16)(r.rz + rnd(-280, 40));
        gte_seed(0x1000u + (u32)i);
        run_both(at(REC), pos, ang, K(BOX), &vm, &vc);
        if (vm != vc)
            fprintf(stderr, "random scene %d: the model %u and the C differ %u\n", i, vm, vc);
        FT_CHECK(vm == vc);
        /* the expected registers: RT = the library's RotMatrixYXZ of the angles (the callee, not the code under test), the rest by gte_spec; a hit is what the model's
         * asm walk says (the distance may be 0) */
        {
            MATRIX m;
            u32 rt[5];
            const char *d;

            RotMatrixYXZ((SVECTOR *)ang, &m);
            rt_of_matrix(&m, rt);
            gte_spec(gte_init, rt, model_hit, model_lz, gte_want);
            d = gte_diff(gte_want, gte_c);
            if (d != NULL)
                fprintf(stderr, "random scene %d: the C differs from the expected GTE state in the %s\n", i, d);
            FT_CHECK(d == NULL);
            d = gte_diff(gte_m, gte_c);
            if (d != NULL)
                fprintf(stderr, "random scene %d: the model and the C differ in the %s\n", i, d);
            FT_CHECK(d == NULL);
        }
        FT_CHECK(memcmp(wr_before[0], at(REC), WIN_LEN) == 0 && memcmp(wr_before[1], at(BOX), WIN_LEN) == 0);
    }
    seen = 0;
    for (i = 0; i < NCOV; i++) {
        if (getenv("FT_COUNTS") != NULL)
            fprintf(stderr, "800414F0 cov %s: %u\n", cov_name[i], cov[i]);
        if (cov[i] > 150)
            seen++;
        else
            fprintf(stderr, "Actor_probe_reach_box test: path %s reached only %u times\n", cov_name[i], cov[i]);
    }
    FT_CHECK(seen == NCOV);
    memcpy(at(REC), saved[0], WIN_LEN);
    memcpy(at(BOX), saved[1], WIN_LEN);
    memcpy(g_scratch + 0x100, saved_sp, 4);
    memcpy(D_80092348, old_table, sizeof(old_table));
}
