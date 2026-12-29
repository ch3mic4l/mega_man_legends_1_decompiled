/* Psy-Q LIBGTE, natively (docs/pc-port/libgte-set-up-and-libsys.md, "libgte set-up and libsys"): the three set-up calls the game's start-up makes and the
 * sine and cosine table lookups. The set-up calls write the GTE control registers through the PC GTE's own register path
 * (include/gte.h -> src/pc/gte/); the lookups read the library's table in `ps1ram`, by its data symbol, the way the game's own
 * code does.
 *
 * Sources: the values the original library left in the control registers when ROCK_NEO.EXE called it, read back in PCSX-Redux
 * ([M]: the M7 study, .team/m7-design-r1-report.md C.3; registers and values only, no library code consulted), psx-spx for the
 * register numbers and layouts ("GTE Registers": OFX/OFY are 16.16 in the high half of the word, H is the projection plane
 * distance) and, for the lookup rule, the library's inputs and outputs against the table's bytes ([M]: rsin and rcos were run on
 * 20,000 random 32-bit angles, the extremes and every input in -9000..8999 and each result compared with the rule below; the library's
 * code is not copied, docs/legal.md). */
#include "psyq/libgte.h"

#include "gte.h"
#include "runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <math.h>

/* control register numbers (psx-spx, "GTE Registers") */
enum {
    CREG_RT = 0,        /* the rotation matrix: five words, RT11 | RT12 << 16 ... RT33 */
    CREG_TR = 5,        /* the translation vector, three words */
    CREG_LLM = 8,       /* the light matrix, same layout */
    CREG_RBK = 13,      /* the back colour, three words */
    CREG_LCM = 16,      /* the colour matrix, same layout */
    CREG_RFC = 21,      /* the far colour, three words */
    CREG_OFX = 24,
    CREG_OFY = 25,
    CREG_H = 26,
    CREG_DQA = 27,
    CREG_DQB = 28,
    CREG_ZSF3 = 29,
    CREG_ZSF4 = 30
};

/* data register numbers */
enum { DREG_VXY0 = 0, DREG_VZ0 = 1, DREG_IR1 = 9, DREG_MAC1 = 25, DREG_LZCS = 30, DREG_LZCR = 31, CREG_FLAG = 31 };

/* The library's quarter-wave table, a main data symbol (splat's name; the PC build's syms.ld places it in ps1ram at the PS1 offset).
 * 1,025 halfwords, entry i = round(4096 * sin(i * 2 pi / 4096)) for i = 0 .. 1024, so [1024] is 4096; 2 bytes of padding follow in the
 * original image. Not a C object of this project yet: the symbol (or its rename) moves with the data's conversion to C. */
extern s16 D_80092348[1025];

#define ANGLE_MASK 0xFFFu       /* 4096 steps per turn */
#define QUARTER 1024u

/* [M] 0 at the quarter points that are a zero crossing, +-4096 (the table's last entry) at the peaks; the angle is taken modulo 4096
 * as an unsigned value, so a negative or oversized angle wraps (measured for the whole 32-bit range, not only the +-8192 the game
 * passes). Quadrant symmetry: the table is read forward in the first, backward in the second (from the half turn), and negated in
 * the third and fourth. */
s32 rsin(s32 a) {
    u32 x = (u32)a & ANGLE_MASK;

    if (x <= QUARTER) {
        return D_80092348[x];
    }
    if (x <= 2 * QUARTER) {
        return D_80092348[2 * QUARTER - x];
    }
    if (x <= 3 * QUARTER) {
        return -D_80092348[x - 2 * QUARTER];
    }
    return -D_80092348[4 * QUARTER - x];
}

/* [M] cos(a) = sin(a + a quarter turn): the same lookup shifted by 1024 (the addition wraps as an unsigned value). */
s32 rcos(s32 a) {
    return rsin((s32)((u32)a + QUARTER));
}

/* [M] InitGeom: the original left OFX = OFY = 0, H = 0x3E8 (1000), DQA = 0xFFFFEF9E (-0x1062), DQB = 0x01400000, ZSF3 = 0x155,
 * ZSF4 = 0x100. In the first recording only OFX, OFY, H and DQA were seen to change; DQB, ZSF3 and ZSF4 were already at those values
 * (LOGO had called InitGeom before ROCK_NEO.EXE did). The cold-start probe (tools/pc/redux_kernel.py --poison-geom, d6aefd2; the M7
 * study's task 3, C.5 item 2) ran the original InitGeom after garbage was written to control registers 24..30 and found all seven
 * overwritten with these values and no other control register changed (verdict MATCH), so all seven are [M]. The original also sets
 * the CU2 bit of the CP0 status register; the PC has no CP0 and a GTE that is always enabled. */
void InitGeom(void) {
    gte_ctc2(CREG_OFX, 0u);
    gte_ctc2(CREG_OFY, 0u);
    gte_ctc2(CREG_H, 0x3E8u);
    gte_ctc2(CREG_DQA, 0xFFFFEF9Eu);      /* [M] seen to change */
    gte_ctc2(CREG_DQB, 0x01400000u);      /* [M] written by the original (poison probe) */
    gte_ctc2(CREG_ZSF3, 0x155u);          /* [M] */
    gte_ctc2(CREG_ZSF4, 0x100u);          /* [M] */
}

/* [M] OFX = x << 16, OFY = y << 16 (the screen offset in 16.16): SetGeomOffset(0xA0, 0x78) left 0x00A00000 and 0x00780000. */
void SetGeomOffset(s32 ofx, s32 ofy) {
    gte_ctc2(CREG_OFX, (u32)ofx << 16);
    gte_ctc2(CREG_OFY, (u32)ofy << 16);
}

/* [M] H = h: SetGeomScreen(0x180) left H = 0x180. */
void SetGeomScreen(s32 h) {
    gte_ctc2(CREG_H, (u32)h);
}

/* ---- the matrix and light calls (docs/pc-port/libgte-set-up-and-libsys.md, "libgte set-up and libsys", tools/pc/redux_gtemat.py) ------------------------
 * Each rule below was fitted to what the original library returned and left in the GTE registers for chosen inputs in PCSX-Redux
 * ([M]: tools/pc/gtemat_check.py compares this file with the recording, case by case, `make pc-gtemat`); the library's code was not
 * read. Pointers are host pointers (the game's C passes objects in ps1ram or its own); a matrix is a MATRIX, nine halfwords, the pad
 * halfword, the translation. */

/* the matrix as the five words a CTC2 sequence loads: RT11 | RT12 << 16, RT13 | RT21 << 16, RT22 | RT23 << 16, RT31 | RT32 << 16, RT33 */
static void load_matrix_ctrl(u32 first, const MATRIX *m) {
    gte_ctc2(first + 0, (u32)(u16)m->m[0][0] | ((u32)(u16)m->m[0][1] << 16));
    gte_ctc2(first + 1, (u32)(u16)m->m[0][2] | ((u32)(u16)m->m[1][0] << 16));
    gte_ctc2(first + 2, (u32)(u16)m->m[1][1] | ((u32)(u16)m->m[1][2] << 16));
    gte_ctc2(first + 3, (u32)(u16)m->m[2][0] | ((u32)(u16)m->m[2][1] << 16));
    gte_ctc2(first + 4, (u32)(s32)m->m[2][2]);
}

/* [M] BK = (r, g, b) << 4, one control register each (13 .. 15); nothing else is touched. */
void SetBackColor(s32 rbk, s32 gbk, s32 bbk) {
    gte_ctc2(CREG_RBK + 0, (u32)rbk << 4);
    gte_ctc2(CREG_RBK + 1, (u32)gbk << 4);
    gte_ctc2(CREG_RBK + 2, (u32)bbk << 4);
}

/* [M] FC = (r, g, b) << 4 (control registers 21 .. 23). */
void SetFarColor(s32 rfc, s32 gfc, s32 bfc) {
    gte_ctc2(CREG_RFC + 0, (u32)rfc << 4);
    gte_ctc2(CREG_RFC + 1, (u32)gfc << 4);
    gte_ctc2(CREG_RFC + 2, (u32)bfc << 4);
}

/* [M] the colour matrix goes to control registers 16 .. 20 and the light matrix to 8 .. 12, as the five words above (the pad and the
 * translation are not read). */
void SetColorMatrix(MATRIX *m) {
    load_matrix_ctrl(CREG_LCM, m);
}

void SetLightMatrix(MATRIX *m) {
    load_matrix_ctrl(CREG_LLM, m);
}

/* [M] DQB = 0x01400000 and DQA = -(320 * a) / h (a signed division truncating toward zero, the product wrapping in 32 bits), the
 * register keeping its low 16 bits. [A] h = 0: the original divides by zero and never comes back (a BREAK, measured as a hang);
 * the PC stops with a message instead. */
void SetFogNear(s32 a, s32 h) {
    s32 num = (s32)(0u - 320u * (u32)a);
    s32 dqa;

    if (h == 0) {
        ps1_fatal("SetFogNear(%d, 0): the original library divides by zero here", (int)a);
    }
    dqa = (h == -1) ? (s32)(0u - (u32)num) : num / h;
    gte_ctc2(CREG_DQA, (u32)dqa);
    gte_ctc2(CREG_DQB, 0x01400000u);
}

/* [M] sine and cosine of an angle (4096 per turn) as the matrix calls compute them, in 4.12: |a| is looked up, the sign of a given to the
 * sine afterwards. The reflection of the second and fourth quarter reads entry 1023 - i, not the 1024 - i rsin reads: the library's
 * own difference, measured for every angle in -4096 .. 4095 and a few hundred random 32-bit ones. */
static s32 lib_sin_pos(u32 x) {
    u32 q = (x >> 10) & 3u;
    u32 i = x & 0x3FFu;
    s32 v = (q & 1u) ? D_80092348[1023u - i] : D_80092348[i];

    return q >= 2u ? -v : v;
}

static void lib_sincos(s32 a, s32 *c, s32 *s) {
    u32 x = a < 0 ? 0u - (u32)a : (u32)a;
    s32 sn = lib_sin_pos(x);

    *c = lib_sin_pos(x + 1024u);
    *s = a < 0 ? -sn : sn;
}

#define FL12(p) ((s32)(p) >> 12)

/* The last element of a matrix and the halfword after it (the pad) are one word at byte 16 of the record: the library's stores of m[2][2] are
 * word stores (little-endian, like the host), so the pad receives the upper half of the value. PS1-layout. */
_Static_assert(sizeof(MATRIX) == 32 && offsetof(MATRIX, t) == 20, "MATRIX is nine halfwords, a pad halfword, three words");

void pc_hook_pose_matrix_init(void *m) {
    memset(m, 0, sizeof(MATRIX));
}

static void store_m22_word(MATRIX *m, u32 w) {
    memcpy((u8 *)m + 16, &w, 4);
}

/* [M] RotMatrix: r = (x, y, z) angles; the product of the three rotations, each product shifted right by 12 (floor) before the terms
 * are added, the results stored as halfwords; no GTE register is touched, the pad and the translation are left alone. Returns m. */
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m) {
    s32 cx, sx, cy, sy, cz, sz, n20, n21;

    lib_sincos(r->vx, &cx, &sx);
    lib_sincos(r->vy, &cy, &sy);
    lib_sincos(r->vz, &cz, &sz);
    n20 = FL12(-sy * cz);
    n21 = FL12(-sy * sz);
    m->m[0][0] = (s16)FL12(cy * cz);
    m->m[0][1] = (s16)FL12(-cy * sz);
    m->m[0][2] = (s16)sy;
    m->m[1][0] = (s16)(FL12(cx * sz) - FL12(sx * n20));
    m->m[1][1] = (s16)(FL12(cx * cz) + FL12(sx * n21));
    m->m[1][2] = (s16)FL12(-sx * cy);
    m->m[2][0] = (s16)(FL12(sx * sz) + FL12(cx * n20));
    m->m[2][1] = (s16)(FL12(sx * cz) - FL12(cx * n21));
    m->m[2][2] = (s16)FL12(cx * cy);
    return m;
}

/* [M] RotMatrixYXZ: the same for the order Y, X, Z (the camera's). Returns nothing the game uses. */
void RotMatrixYXZ(SVECTOR *r, MATRIX *m) {
    s32 cx, sx, cy, sy, cz, sz, a, b;

    lib_sincos(r->vx, &cx, &sx);
    lib_sincos(r->vy, &cy, &sy);
    lib_sincos(r->vz, &cz, &sz);
    a = FL12(sy * sx);
    b = FL12(cy * sx);
    m->m[0][0] = (s16)(FL12(cy * cz) + FL12(a * sz));
    m->m[0][1] = (s16)(-FL12(cy * sz) + FL12(a * cz));
    m->m[0][2] = (s16)FL12(sy * cx);
    m->m[1][0] = (s16)FL12(cx * sz);
    m->m[1][1] = (s16)FL12(cx * cz);
    m->m[1][2] = (s16)-sx;
    m->m[2][0] = (s16)(-FL12(sy * cz) + FL12(b * sz));
    m->m[2][1] = (s16)(FL12(sy * sz) + FL12(b * cz));
    m->m[2][2] = (s16)FL12(cy * cx);
}

/* [M] RotMatrixY: m is rotated about Y by r: rows 0 and 2 of every column are mixed with the library's own cosine and sine, shifted
 * right by 12 (floor) and stored as halfwords; row 1, the pad and the translation are left alone. Returns m. */
MATRIX *RotMatrixY(s32 r, MATRIX *m) {
    s32 c, s;
    int j;

    lib_sincos(r, &c, &s);
    for (j = 0; j < 3; j++) {
        s32 t0 = m->m[0][j];
        s32 t2 = m->m[2][j];

        m->m[0][j] = (s16)FL12(c * t0 + s * t2);
        m->m[2][j] = (s16)FL12(-s * t0 + c * t2);
    }
    return m;
}

/* [M] RotMatrixX / RotMatrixZ: m is rotated about X (Z) by r, as RotMatrixY does about Y: two rows of every column are mixed. */
MATRIX *RotMatrixX(s32 r, MATRIX *m) {
    s32 c, s;
    int j;

    lib_sincos(r, &c, &s);
    for (j = 0; j < 3; j++) {
        s32 t1 = m->m[1][j];
        s32 t2 = m->m[2][j];

        m->m[1][j] = (s16)FL12(c * t1 - s * t2);
        m->m[2][j] = (s16)FL12(s * t1 + c * t2);
    }
    return m;
}

MATRIX *RotMatrixZ(s32 r, MATRIX *m) {
    s32 c, s;
    int j;

    lib_sincos(r, &c, &s);
    for (j = 0; j < 3; j++) {
        s32 t0 = m->m[0][j];
        s32 t1 = m->m[1][j];

        m->m[0][j] = (s16)FL12(c * t0 - s * t1);
        m->m[1][j] = (s16)FL12(s * t0 + c * t1);
    }
    return m;
}

/* [M] TransposeMatrix: m1 = the transpose of m0 (the nine halfwords only; m1's pad and translation are left alone; m0 == m1 works).
 * Returns m1. */
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1) {
    s16 t[3][3];
    int i, j;

    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            t[i][j] = m0->m[j][i];
        }
    }
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            m1->m[i][j] = t[i][j];
        }
    }
    return m1;
}

/* [M] ScaleMatrix: column j of m is multiplied by v[j]: the low 32 bits of the product, shifted right by 12 (arithmetic), stored as a
 * halfword. The last element is stored as a word, so the pad halfword is overwritten with bits 16 .. 31 of that shifted value.
 * Returns m. */
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v) {
    s32 vv[3];
    int i, j;
    s32 last = 0;

    vv[0] = v->vx;
    vv[1] = v->vy;
    vv[2] = v->vz;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            s32 p = (s32)((u32)(s32)m->m[i][j] * (u32)vv[j]) >> 12;

            if (i == 2 && j == 2) {
                last = p;
            } else {
                m->m[i][j] = (s16)p;
            }
        }
    }
    store_m22_word(m, (u32)last);
    return m;
}

/* [M] ApplyMatrix: RT = m (control registers 0 .. 4), VXY0 / VZ0 = v0, one MVMVA (sf 1, RT * V0, no translation, lm 0); v1 = MAC1 .. MAC3
 * as words. Leaves RT, VXY0, VZ0, IR, MAC and FLAG as that command does. Returns v1. */
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1) {
    load_matrix_ctrl(CREG_RT, m);
    gte_mtc2(DREG_VXY0, (u32)(u16)v0->vx | ((u32)(u16)v0->vy << 16));
    gte_mtc2(DREG_VZ0, (u32)(s32)v0->vz);
    gte_mvmva(1, 0, 0, 3, 0);
    v1->vx = (s32)gte_mfc2(DREG_MAC1 + 0);
    v1->vy = (s32)gte_mfc2(DREG_MAC1 + 1);
    v1->vz = (s32)gte_mfc2(DREG_MAC1 + 2);
    return v1;
}

/* [M] ApplyMatrixSV: ApplyMatrix's computation with the halfword result: v1 = IR1 .. IR3 of the same MVMVA, stored as three halfwords (the
 * fourth halfword of v1 is not written). Returns v1. */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1) {
    load_matrix_ctrl(CREG_RT, m);
    gte_mtc2(DREG_VXY0, (u32)(u16)v0->vx | ((u32)(u16)v0->vy << 16));
    gte_mtc2(DREG_VZ0, (u32)(s32)v0->vz);
    gte_mvmva(1, 0, 0, 3, 0);
    v1->vx = (s16)gte_mfc2(DREG_IR1 + 0);
    v1->vy = (s16)gte_mfc2(DREG_IR1 + 1);
    v1->vz = (s16)gte_mfc2(DREG_IR1 + 2);
    return v1;
}

/* [M] ApplyMatrixLV: v1 = (m * v0) >> 12 for 32-bit components, in two GTE passes over the magnitude split of each component:
 * |v| = hi * 0x8000 + lo (lo 15 bits), both carrying v's sign, hi wrapped to 16 bits. Pass 1 loads IR1 .. IR3 = hi, MVMVA sf 0
 * (RT * IR); pass 2 loads IR = lo, MVMVA sf 1; v1 = (MAC of pass 1 << 3) + MAC of pass 2. Leaves RT, IR, MAC and FLAG of pass 2. Returns v1. */
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1) {
    const s32 v[3] = {v0->vx, v0->vy, v0->vz};
    s32 hi[3], lo[3], a[3];
    int j;

    for (j = 0; j < 3; j++) {
        u32 mag = v[j] < 0 ? 0u - (u32)v[j] : (u32)v[j];
        s32 h = (s32)(mag >> 15);
        s32 l = (s32)(mag & 0x7FFFu);

        hi[j] = (s32)(s16)(v[j] < 0 ? -h : h);     /* the sign first, then the wrap to 16 bits */
        lo[j] = v[j] < 0 ? -l : l;
    }
    load_matrix_ctrl(CREG_RT, m);
    for (j = 0; j < 3; j++) {
        gte_mtc2(DREG_IR1 + j, (u32)hi[j]);
    }
    gte_mvmva(0, 0, 3, 3, 0);
    for (j = 0; j < 3; j++) {
        a[j] = (s32)gte_mfc2(DREG_MAC1 + j);
    }
    for (j = 0; j < 3; j++) {
        gte_mtc2(DREG_IR1 + j, (u32)lo[j]);
    }
    gte_mvmva(1, 0, 3, 3, 0);
    v1->vx = (s32)(((u32)a[0] << 3) + gte_mfc2(DREG_MAC1 + 0));
    v1->vy = (s32)(((u32)a[1] << 3) + gte_mfc2(DREG_MAC1 + 1));
    v1->vz = (s32)(((u32)a[2] << 3) + gte_mfc2(DREG_MAC1 + 2));
    return v1;
}

/* [M] OuterProduct0: v2 = v0 x v1 with 32-bit results (the GTE's OP command, sf 0, lm 0): RT's diagonal is loaded with v0's low halfwords,
 * IR1 .. IR3 with v1's low halfwords (no saturation: the halfword wraps), the three MAC values are stored as words. RT is put back as it was
 * (measured: no control register differs after the call); IR, MAC and FLAG are left as the command leaves them. The fourth word of v2 is not
 * written. */
void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2) {
    u32 rt[5];
    int i;

    for (i = 0; i < 5; i++) {
        rt[i] = gte_cfc2(CREG_RT + i);
    }
    gte_ctc2(CREG_RT + 0, (u32)(u16)v0->vx);
    gte_ctc2(CREG_RT + 2, (u32)(u16)v0->vy);
    gte_ctc2(CREG_RT + 4, (u32)(u16)v0->vz);
    gte_mtc2(DREG_IR1 + 0, (u32)v1->vx);
    gte_mtc2(DREG_IR1 + 1, (u32)v1->vy);
    gte_mtc2(DREG_IR1 + 2, (u32)v1->vz);
    gte_op(0);
    v2->vx = (s32)gte_mfc2(DREG_MAC1 + 0);
    v2->vy = (s32)gte_mfc2(DREG_MAC1 + 1);
    v2->vz = (s32)gte_mfc2(DREG_MAC1 + 2);
    for (i = 0; i < 5; i++) {
        gte_ctc2(CREG_RT + i, rt[i]);
    }
}

/* [M] SetRotMatrix: RT (control registers 0 .. 4) = m's nine halfwords as the five words load_matrix_ctrl lays out; nothing else is touched (the
 * translation, the pad and the other registers keep their values). */
void SetRotMatrix(MATRIX *m) {
    load_matrix_ctrl(CREG_RT, m);
}

/* [M] SetTransMatrix: TR (control registers 5 .. 7) = m's translation words; nothing else is touched. */
void SetTransMatrix(MATRIX *m) {
    gte_ctc2(CREG_TR + 0, (u32)m->t[0]);
    gte_ctc2(CREG_TR + 1, (u32)m->t[1]);
    gte_ctc2(CREG_TR + 2, (u32)m->t[2]);
}

/* [M] RotTrans: v1 = (RT * v0 >> 12) + TR with 32-bit results, through one MVMVA (sf 1, RT * V0, TR, lm 0) on the registers as they stand;
 * v1 = MAC1 .. MAC3 as words (its fourth word is not written), *flag = the FLAG register and the same value is returned. Leaves VXY0 / VZ0 =
 * v0, IR, MAC and FLAG as the command leaves them; RT and TR are not touched. */
s32 RotTrans(SVECTOR *v0, VECTOR *v1, s32 *flag) {
    u32 f;

    gte_mtc2(DREG_VXY0, (u32)(u16)v0->vx | ((u32)(u16)v0->vy << 16));
    gte_mtc2(DREG_VZ0, (u32)(s32)v0->vz);
    gte_mvmva(1, 0, 0, 0, 0);
    v1->vx = (s32)gte_mfc2(DREG_MAC1 + 0);
    v1->vy = (s32)gte_mfc2(DREG_MAC1 + 1);
    v1->vz = (s32)gte_mfc2(DREG_MAC1 + 2);
    f = gte_cfc2(CREG_FLAG);
    *flag = (s32)f;
    return (s32)f;
}

/* [M] OuterProduct12: OuterProduct0's computation with the shifted form of the command (OP sf 1): v2 = (v0 x v1) >> 12 per component, the
 * halfword inputs as there. RT is put back as it was; IR, MAC and FLAG are the command's. */
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2) {
    u32 rt[5];
    int i;

    for (i = 0; i < 5; i++) {
        rt[i] = gte_cfc2(CREG_RT + i);
    }
    gte_ctc2(CREG_RT + 0, (u32)(u16)v0->vx);
    gte_ctc2(CREG_RT + 2, (u32)(u16)v0->vy);
    gte_ctc2(CREG_RT + 4, (u32)(u16)v0->vz);
    gte_mtc2(DREG_IR1 + 0, (u32)v1->vx);
    gte_mtc2(DREG_IR1 + 1, (u32)v1->vy);
    gte_mtc2(DREG_IR1 + 2, (u32)v1->vz);
    gte_op(1);
    v2->vx = (s32)gte_mfc2(DREG_MAC1 + 0);
    v2->vy = (s32)gte_mfc2(DREG_MAC1 + 1);
    v2->vz = (s32)gte_mfc2(DREG_MAC1 + 2);
    for (i = 0; i < 5; i++) {
        gte_ctc2(CREG_RT + i, rt[i]);
    }
}

/* [M] NormalColorCol: v2 = the colour v1 lit by the normal v0, through the GTE's NCCS command: V0 = v0, RGBC = v1 (its code byte too), the
 * result is the colour FIFO's newest entry (RGB2) stored as a word. Leaves VXY0, VZ0, RGBC, the FIFO, IR, MAC and FLAG as that command does. */
void NormalColorCol(SVECTOR *v0, CVECTOR *v1, CVECTOR *v2) {
    u32 rgbc;
    u32 out;

    memcpy(&rgbc, v1, 4);
    gte_mtc2(DREG_VXY0, (u32)(u16)v0->vx | ((u32)(u16)v0->vy << 16));
    gte_mtc2(DREG_VZ0, (u32)(s32)v0->vz);
    gte_mtc2(6, rgbc);
    gte_nccs();
    out = gte_mfc2(22);
    memcpy(v2, &out, 4);
}

/* [M] VectorNormal / VectorNormalS: v1 = v0 scaled to length 0x1000 by the library's own sequence, which the registers show:
 * IR1 .. IR3 = the low halfwords of v0's components (a component beyond 16 bits wraps, and the wrapped value is what is normalised); SQR (sf 0);
 * S = MAC1 + MAC2 + MAC3 in 32 bits, **a signed add: S >= 2^31 stops the CPU in an overflow trap**; LZCS = S, n = LZCR (the library sets the registers,
 * so LZCS and LZCR are left as S and its count); idx = (S << (n & ~1)) >> 24 (64 .. 255), IR0 = vnorm_table[idx - 64]; IR1 .. IR3 reloaded with the
 * halfwords; GPF (sf 0): MAC = IR * IR0, IR and the colour FIFO as that command leaves them; v1 = MAC >> ((31 - n) >> 1) (arithmetic), as words
 * (VectorNormal) or as halfwords (VectorNormalS: the fourth halfword is not written). VectorNormal returns S; VectorNormalS's result is not used.
 * S = 0 (a zero vector, or components that are multiples of 0x10000): n = 32, the table index is -0x40 (the library reads a halfword before its table
 * into IR0), GPF of the zero IR gives MAC = 0 whatever IR0 is, and the shift count (31 - 32) >> 1 is -1 (srav takes its low five bits): v1 = 0, 0, 0 and the
 * return value is 0 (measured on Redux, tools/pc/redux_gtemat.py with a zero vector: ret 0, o all zero; sweep72), and IR0 reads 0x1C6C after the call (the same
 * for every zero vector: that halfword is what the library holds before its table). [A] The overflow trap (S >= 2^31) stops the PC with a message. */
/* The two lookup tables are computed on first use (no array of the library's results is kept in the repository, docs/legal.md): VectorNormal's
 * scale for the index idx (64 .. 255) is floor(32768 / sqrt(idx)) = isqrt(2^30 / idx) (integer arithmetic, [M] all 192 indices); ratan2's
 * entry i (0 .. 1024) is floor(atan((i + 0.367) / 1024) * 2048 / pi + 0.505) [M] (all 1,025 ratios, the probe plan's `(i, 1024)`; the closest
 * value to an integer before the floor is about 0.0005 away, so the host libm's rounding cannot change one). */
static u16 vnorm_table[192];
static u16 ratan_table[1025];
static int tables_ready;

static u32 isqrt32(u32 v);

static void init_tables(void) {
    u32 idx, i;

    if (tables_ready) {
        return;
    }
    for (idx = 64; idx < 256; idx++) {
        vnorm_table[idx - 64] = (u16)isqrt32((1u << 30) / idx);
    }
    for (i = 0; i <= 1024; i++) {
        ratan_table[i] = (u16)floor(atan(((double)i + 0.367) / 1024.0) * 2048.0 / 3.14159265358979323846 + 0.505);
    }
    tables_ready = 1;
}

static s32 vector_normal(const VECTOR *v0, s32 out[3]) {
    s32 ir[3] = {(s16)v0->vx, (s16)v0->vy, (s16)v0->vz};
    s32 sum[3];
    int64_t total;
    u32 n, idx;
    int i;

    for (i = 0; i < 3; i++) {
        gte_mtc2(DREG_IR1 + i, (u32)ir[i]);
    }
    gte_sqr(0);
    for (i = 0; i < 3; i++) {
        sum[i] = (s32)gte_mfc2(DREG_MAC1 + i);
    }
    total = (int64_t)sum[0] + sum[1] + sum[2];
    if (total >= ((int64_t)1 << 31)) {
        ps1_fatal("VectorNormal: the sum of squares 0x%llx overflows 31 bits (the original takes an overflow trap)", (unsigned long long)total);
    }
    if (total == 0) {
        gte_mtc2(DREG_LZCS, 0);
        gte_mtc2(8, 0x1C6Cu); /* IR0: the halfword the library reads at table index -0x40 */
        gte_gpf(0);
        for (i = 0; i < 3; i++) {
            out[i] = (s32)gte_mfc2(DREG_MAC1 + i);
        }
        return 0;
    }
    init_tables();
    gte_mtc2(DREG_LZCS, (u32)total);
    n = gte_mfc2(DREG_LZCR);
    idx = ((u32)total << (n & ~1u)) >> 24;
    gte_mtc2(8, vnorm_table[idx - 64]);
    for (i = 0; i < 3; i++) {
        gte_mtc2(DREG_IR1 + i, (u32)ir[i]);
    }
    gte_gpf(0);
    for (i = 0; i < 3; i++) {
        out[i] = (s32)gte_mfc2(DREG_MAC1 + i) >> ((31u - n) >> 1);
    }
    return (s32)total;
}

s32 VectorNormal(VECTOR *v0, VECTOR *v1) {
    s32 out[3];
    s32 sum = vector_normal(v0, out);

    v1->vx = out[0];
    v1->vy = out[1];
    v1->vz = out[2];
    return sum;
}

void VectorNormalS(VECTOR *v0, SVECTOR *v1) {
    s32 out[3];

    vector_normal(v0, out);
    v1->vx = (s16)out[0];
    v1->vy = (s16)out[1];
    v1->vz = (s16)out[2];
}

/* [M] MulMatrix0: m2 = m0 * m1 (the rotation parts; m2's translation is left alone). RT = m0; each column of m1 goes through VXY0 / VZ0 and
 * one MVMVA (sf 1, RT * V0, no translation, lm 0) and IR1 .. IR3 are stored as the column of m2, halfwords, the last one as a word (so the
 * pad takes the sign of the element). Leaves RT, VXY0 / VZ0 (the last column), IR, MAC and FLAG. m2 may be m0 or m1. Returns m2. */
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2) {
    int j;

    load_matrix_ctrl(CREG_RT, m0);
    for (j = 0; j < 3; j++) {
        gte_mtc2(DREG_VXY0, (u32)(u16)m1->m[0][j] | ((u32)(u16)m1->m[1][j] << 16));
        gte_mtc2(DREG_VZ0, (u32)(s32)m1->m[2][j]);
        gte_mvmva(1, 0, 0, 3, 0);
        m2->m[0][j] = (s16)gte_mfc2(DREG_IR1 + 0);
        m2->m[1][j] = (s16)gte_mfc2(DREG_IR1 + 1);
        if (j == 2) {
            store_m22_word(m2, gte_mfc2(DREG_IR1 + 2));
        } else {
            m2->m[2][j] = (s16)gte_mfc2(DREG_IR1 + 2);
        }
    }
    return m2;
}

/* [M] SquareRoot0: the library's integer square root is the root of the input cut to its top eight bits at an even position: with n the
 * leading-sign-bit count the GTE reports in LZCR (LZCS = the input is left in the GTE: data registers 30 and 31 are the only ones the
 * call changes), e = n rounded down to even, y = x << e, i = y >> 24 and the result is isqrt(i << 18) shifted by 3 - e / 2 (left when
 * positive, else right). Measured for 0, every input below 300, the powers of 4 and their neighbours, every i at every e of a
 * non-negative input, and ~400 random ones.
 * A negative input takes the same i (0 .. 191 when n < 32) and the same shift, but the root is one halfword read from the library's
 * quarter-wave table D_80092348, entry 750 + i, instead of isqrt(i << 18). x = 0 and x = -1 (n = 32) read nothing and return 0.
 * Derived from 1,071 observations in Redux (tools/pc/redux_gtemat.py, 412 of them negative: -1 .. INT_MIN, the powers of two and
 * their neighbours, random): a Read breakpoint over RAM during each call saw one halfword read per call, at 0x80092924 + 2 * i (the
 * positive cases read at 0x80092B24 + 2 * i, the table the formula above replaces), and every result equals that halfword shifted
 * as above. */
#define SQRT_NEG_BASE 750u      /* entry of D_80092348 at 0x80092924: the first halfword a negative input reads */

static u32 isqrt32(u32 v) {
    u32 r = 0, bit = 1u << 30;

    while (bit > v) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

s32 SquareRoot0(s32 x) {
    u32 n, e, y, idx, t;
    s32 sh;

    gte_mtc2(DREG_LZCS, (u32)x);
    n = gte_mfc2(DREG_LZCR);
    e = n & ~1u;
    y = (u32)x << (e & 31u);
    idx = y >> 24;
    if (x < 0) {
        if (n == 32u) {
            return 0;
        }
        if (idx > 191u) {
            ps1_fatal("SquareRoot0(%d): table index %u outside what the original reads", (int)x, (unsigned)idx);
        }
        t = (u32)(u16)D_80092348[SQRT_NEG_BASE + idx];
    } else {
        t = isqrt32(idx << 18);
    }
    sh = 3 - (s32)(e / 2u);
    return (s32)(sh >= 0 ? t << sh : t >> -sh);
}

/* [M] ratan2(y, x): the angle of (x, y), 4096 per turn, in -2048 .. 2048 (negative for a negative y; 512 for 45 degrees). With ay = |y|
 * and ax = |x| (32-bit, so |INT_MIN| stays negative), the larger is the divisor: when ay >= ax (signed) the pair is swapped,
 * i = floor(min * 1024 / max) indexes ratan_table, the angle is that entry, 1024 minus it when swapped, 2048 minus the result for a negative
 * x, negated for a negative y. A negative min (only INT_MIN) makes i 0. max = 0 (both zero, or INT_MIN with 0), observed on the game's library
 * in PCSX-Redux with the BIOS Redux loaded (probably SCPH-7001, not recorded) (not a console): [M] (0, 0) returns 0, seen passively in the game's own calls (the title scene's
 * scroll update calls it every frame while the camera stands still) and actively by the probe stub calling the EXE's library; [M] (0, INT_MIN)
 * and (INT_MIN, 0) did not return in the probe stub (the runs timed out). The mechanism inside the library is not known (black box), and the
 * PC stops with a message for those two. */
s32 ratan2(s32 y, s32 x) {
    s32 ay = y < 0 ? (s32)(0u - (u32)y) : y;
    s32 ax = x < 0 ? (s32)(0u - (u32)x) : x;
    s32 mn, mx, a;
    int swap = ay >= ax;
    u32 idx;

    mn = swap ? ax : ay;
    mx = swap ? ay : ax;
    if (mx == 0) {
        if (mn != 0) {
            ps1_fatal("ratan2(%d, %d): the original library did not return here (probe timeout in Redux/OpenBIOS)", (int)y, (int)x);
        }
        return 0;
    }
    /* the ratio: min * 1024 / max, but from min = 2^21 up (where min << 10 stops fitting a signed 32-bit word) it is min / (max >> 10)
     * [M] (the two differ in the last step for max near 2^22: measured on 6,612 cases, 24 of which tell the rules apart) */
    if (mn < 0) {
        idx = 0u;
    } else if (mn >= 0x200000) {
        idx = (u32)mn / ((u32)mx >> 10);
    } else {
        idx = ((u32)mn << 10) / (u32)mx;
    }
    init_tables();
    a = ratan_table[idx];
    if (swap) {
        a = 1024 - a;
    }
    if (x < 0) {
        a = 2048 - a;
    }
    return y < 0 ? -a : a;
}

/* [M] catan and ccos are CORDIC loops (shift-and-add rotations) over arctangent tables, atan(2^-i) in 4096ths of a turn, which the
 * library reads as 32-bit words from its own data: catan twelve words at D_80092B64 (ten are used), ccos six at D_80092B4C (found
 * in PCSX-Redux with a Read breakpoint over the data section while the probe stub called the functions; no other data was read).
 * Like rsin/rcos and D_80092348, the HLE reads those words from ps1ram at run time (the loaded EXE's data; the repository holds no copy
 * of them: docs/legal.md). The native tests place a synthetic table at the symbols; `make pc-gtemat` compares with the real one.
 * The GTE is not touched (all 64 registers after the call equal the ones before). The loops were fitted to the results, not read
 * from the library: see the two functions. */
extern s32 D_80092B64[12];
extern s32 D_80092B4C[6];

/* [M] catan(x): the arctangent of the 4.12 ratio x as an angle, 4096ths of a turn. The vector (X, Y) = (4096, x) is rotated towards Y = 0
 * for ten steps i = 0 .. 9: with Y >= 0 (zero included) it turns clockwise (X += Y >> i, Y -= X >> i, angle += table[i]), else the other
 * way (angle -= table[i]); all in wrapping 32-bit arithmetic with arithmetic right shifts. The result is the sum of ten signed table
 * entries, so with the library's table it is always odd and lies within +-1133 (the sum of the ten entries); a large |x| saturates, and an
 * input so large that X or Y wraps gives whatever the wrapped arithmetic gives. Measured on Redux's copy of the library: `make pc-gtemat`
 * runs every 16-bit input, the 32-bit extremes and random values of every bit length (bit for bit). */
s32 catan(s32 x) {
    u32 X = 4096u, Y = (u32)x;
    s32 z = 0;
    int i;

    for (i = 0; i < 10; i++) {
        u32 xs = (u32)((s32)X >> i), ys = (u32)((s32)Y >> i);

        if ((s32)Y >= 0) {
            X += ys;
            Y -= xs;
            z += D_80092B64[i];
        } else {
            X -= ys;
            Y += xs;
            z -= D_80092B64[i];
        }
    }
    return z;
}

/* One cosine of a first-quadrant angle 0 .. 1023 (4096ths of a turn): six CORDIC steps from (X, Y) = (2487, 0), 2487 = floor(4096 / the
 * steps' gain), the gain being the product of sqrt(1 + 2^(-2i)) for i = 0 .. 5, 1.6468, the angle z = a rotated away with the table's
 * six entries (z >= 0: counter-clockwise, X -= Y >> i, Y += X >> i, z -= table[i]; else the other way), then the leftover angle z (|z| <= 20 or so) is applied as a small-angle correction,
 * X - ((Y * z) >> 12). The angle 1023 or so is the end of what six steps reach. */
static s32 cordic_cos_quadrant(s32 a) {
    s32 X = 2487, Y = 0, z = a;
    int i;

    for (i = 0; i < 6; i++) {
        s32 xs = X >> i, ys = Y >> i;

        if (z >= 0) {
            X -= ys;
            Y += xs;
            z -= D_80092B4C[i];
        } else {
            X += ys;
            Y -= xs;
            z += D_80092B4C[i];
        }
    }
    return X - ((Y * z) >> 12);
}

/* [M] ccos(a): the integer cosine of the angle a (4096ths of a turn, result 4096 = 1.0), the library's second cosine and a coarser one than
 * rcos: it is within 122 of 4096 * cos(a) (a few near the peaks, up to 121 near the zero crossings; rcos is exact to a rounding).
 * The angle is first made non-negative (|a|; the 32-bit absolute value, so -2147483648 stays at 2^31) and cut to
 * 12 bits, s; the quadrant q = s >> 10 and the rest l = s & 1023 give q 0: C(l), 1: -C(1023 - l), 2: -C(l), 3: C(1023 - l) with C
 * cordic_cos_quadrant. Measured on Redux's copy of the library: `make pc-gtemat` runs three turns of angles, the 32-bit
 * extremes and random angles of every bit length (bit for bit). */
s32 ccos(s32 a) {
    u32 s = (a < 0 ? 0u - (u32)a : (u32)a) & 0xFFFu;
    u32 q = s >> 10, l = s & 1023u;

    switch (q) {
    case 0:
        return cordic_cos_quadrant((s32)l);
    case 1:
        return -cordic_cos_quadrant((s32)(1023u - l));
    case 2:
        return -cordic_cos_quadrant((s32)l);
    default:
        return cordic_cos_quadrant((s32)(1023u - l));
    }
}

/* [M] MulMatrix: m0 = m0 * m1 */
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1) {
    return MulMatrix0(m0, m1, m0);
}

/* [M] MulMatrix2: m1 = m0 * m1 (MulMatrix's code with the product stored over m1; returns m1) */
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1) {
    return MulMatrix0(m0, m1, m1);
}
