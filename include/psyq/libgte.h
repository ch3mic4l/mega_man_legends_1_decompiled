#ifndef PSYQ_LIBGTE_H
#define PSYQ_LIBGTE_H

#include "common.h"
#ifdef VERSION_PC
#include <stddef.h>
#endif

/* Psy-Q LIBGTE: the GTE set-up and the sine/cosine table calls. Written for this project from observed usage
 * (docs/legal.md; the names and addresses are in docs/psyq.md, the argument and result registers are read off the call
 * sites in Game_system_init); only what the C code calls is declared. The GTE itself is only ever reached through
 * include/gte.h. rsin/rcos take an angle where 0x1000 is a full turn and return a 4.12 fixed-point value. */

/* The two library types the rotation calls take (public layouts): a vector of three halfwords plus padding, and a 3x3
 * halfword rotation matrix with the translation vector. */
typedef struct {
    s16 vx, vy, vz, pad;
} SVECTOR;

typedef struct {
    s16 m[3][3];
    s32 t[3];
} MATRIX;

#ifdef VERSION_PC
/* The PC arm of include/ps1ops.h's PS1_SET_MATRIX_PAD_WORD: the padding's offset comes from the declared MATRIX layout at
 * compile time (m[2][2] at +0x10, its two padding bytes at +0x12, t at +0x14), and the word is evaluated once, before either
 * store (a word derived from m[2][2] itself sees its old value, as the PS1's one store does). */
#ifdef PS1_NO_GENERIC /* tools/pc/pc_check.py's parse pass: its C parser has no __builtin_offsetof; the compile pass checks the real form */
#define PS1_MATRIX_PAD_OFF_ 0x12
#else
#define PS1_MATRIX_PAD_OFF_ (offsetof(MATRIX, m[2][2]) + sizeof(s16))
STATIC_ASSERT(offsetof(MATRIX, m[2][2]) == 0x10, ps1ops_matrix_m22_at_0x10);
STATIC_ASSERT(offsetof(MATRIX, t) == 0x14, ps1ops_matrix_t_at_0x14);
STATIC_ASSERT(PS1_MATRIX_PAD_OFF_ + 2 == offsetof(MATRIX, t), ps1ops_matrix_pad_two_bytes);
#endif
static inline void ps1_set_matrix_pad_word_(MATRIX *mat, u32 word) {
    mat->m[2][2] = (s16)(u16)word;
    ((u8 *)mat)[PS1_MATRIX_PAD_OFF_] = (u8)(word >> 16);
    ((u8 *)mat)[PS1_MATRIX_PAD_OFF_ + 1] = (u8)(word >> 24);
}
/* The PC arm of include/ps1ops.h's PS1_SET_MATRIX_ROT_WORDS: words 0..3 give their halves (low half first, the PS1's
 * little-endian order) to the halfword pairs m[0][0]/m[0][1], m[0][2]/m[1][0], m[1][1]/m[1][2] and m[2][0]/m[2][1]; word 4
 * goes to m[2][2] and the padding through ps1_set_matrix_pad_word_. Every word is evaluated once, before the first store. */
static inline void ps1_set_matrix_rot_words_(MATRIX *mat, u32 w0, u32 w1, u32 w2, u32 w3, u32 w4) {
    mat->m[0][0] = (s16)(u16)w0;
    mat->m[0][1] = (s16)(u16)(w0 >> 16);
    mat->m[0][2] = (s16)(u16)w1;
    mat->m[1][0] = (s16)(u16)(w1 >> 16);
    mat->m[1][1] = (s16)(u16)w2;
    mat->m[1][2] = (s16)(u16)(w2 >> 16);
    mat->m[2][0] = (s16)(u16)w3;
    mat->m[2][1] = (s16)(u16)(w3 >> 16);
    ps1_set_matrix_pad_word_(mat, w4);
}
/* The PC arm of include/ps1ops.h's PS1_CALL_MATRIX_WORDS: a MATRIX object filled from the eight words a record declares where the
 * original keeps a matrix (words 0..4 the rotation part and the padding, as ps1_set_matrix_rot_words_ lays them; words 5..7 the
 * translation), and word n of that object read back after the call: the two halves of a halfword pair (low half first, the PS1's
 * little-endian order), m[2][2] with the two padding bytes after it (the byte view of the whole MATRIX object, as
 * ps1_set_matrix_pad_word_ writes them), or t[n - 5]. */
static inline void ps1_matrix_set_words_(MATRIX *mat, u32 w0, u32 w1, u32 w2, u32 w3, u32 w4, u32 w5, u32 w6, u32 w7) {
    ps1_set_matrix_rot_words_(mat, w0, w1, w2, w3, w4);
    mat->t[0] = (s32)w5;
    mat->t[1] = (s32)w6;
    mat->t[2] = (s32)w7;
}
static inline u32 ps1_matrix_get_word_(const MATRIX *mat, u32 n) {
    if (n >= 5) {
        return (u32)mat->t[n - 5];
    }
    if (n == 4) {
        return (u32)(u16)mat->m[2][2] | (u32)((const u8 *)mat)[PS1_MATRIX_PAD_OFF_] << 16 |
               (u32)((const u8 *)mat)[PS1_MATRIX_PAD_OFF_ + 1] << 24;
    }
    return (u32)(u16)mat->m[(2 * n) / 3][(2 * n) % 3] | (u32)(u16)mat->m[(2 * n + 1) / 3][(2 * n + 1) % 3] << 16;
}
/* The PC arm of include/ps1ops.h's PS1_GET_BYTES_SVECTOR: the SVECTOR held in eight bytes of a byte array, each halfword from
 * its two bytes in the PS1's little-endian order (vx at +0, vy +2, vz +4, pad +6: the public layout above). */
static inline SVECTOR ps1_get_bytes_svector_(const u8 *p) {
    SVECTOR v;
    v.vx = (s16)(u16)((u32)p[0] | (u32)p[1] << 8);
    v.vy = (s16)(u16)((u32)p[2] | (u32)p[3] << 8);
    v.vz = (s16)(u16)((u32)p[4] | (u32)p[5] << 8);
    v.pad = (s16)(u16)((u32)p[6] | (u32)p[7] << 8);
    return v;
}
/* The PC arm of include/ps1ops.h's PS1_SET_BYTES_MATRIX: a MATRIX object's members filled from the eight words
 * (ps1_matrix_set_words_: words 0..4 the rotation halfword pairs, m[2][2] and the padding, 5..7 the translation), then its 32
 * bytes written to the byte array in the PS1 layout, each word read back from the members (ps1_matrix_get_word_) and stored
 * low byte first. Every word is evaluated once, before the first store. */
static inline void ps1_set_bytes_matrix_(u8 *p, u32 w0, u32 w1, u32 w2, u32 w3, u32 w4, u32 w5, u32 w6, u32 w7) {
    MATRIX mat;
    u32 n, word;

    ps1_matrix_set_words_(&mat, w0, w1, w2, w3, w4, w5, w6, w7);
    for (n = 0; n < 8; n++) {
        word = ps1_matrix_get_word_(&mat, n);
        p[4 * n] = (u8)word;
        p[4 * n + 1] = (u8)(word >> 8);
        p[4 * n + 2] = (u8)(word >> 16);
        p[4 * n + 3] = (u8)(word >> 24);
    }
}
#endif

/* a colour with its code byte */
typedef struct {
    u8 r, g, b, cd;
} CVECTOR;

/* the 32-bit vector (the pad word keeps it 16 bytes) */
typedef struct {
    s32 vx, vy, vz, pad;
} VECTOR;

void InitGeom(void);
void SetGeomOffset(s32 ofx, s32 ofy);
void SetGeomScreen(s32 h);
void SetBackColor(s32 rbk, s32 gbk, s32 bbk); /* the back colour added by the light calculations */
void SetColorMatrix(MATRIX *m); /* the colour matrix (its rows are the three light colours); the translation part is not used */
void SetLightMatrix(MATRIX *m); /* the light matrix (its rows are the three light directions); the translation part is not used */
void SetFarColor(s32 rfc, s32 gfc, s32 bfc); /* the far (fog) colour */
void SetFogNear(s32 a, s32 h); /* a: the fog start distance, h: the projection distance */
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m); /* rotation matrix of the angles r (0x1000 is a full turn) into m */
MATRIX *RotMatrixY(s32 r, MATRIX *m);                /* rotation about Y by r (0x1000 is a full turn), as RotMatrix, into m */
void RotMatrixYXZ(SVECTOR *r, MATRIX *m);            /* rotation matrix of the angles r in the order Y, X, Z (the camera's), into m */
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);     /* m1 = the transpose of m0; returns m1 */
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2); /* m2 = m0 * m1 (rotation parts); returns m2 */
MATRIX *ScaleMatrix(MATRIX *m, VECTOR *v);          /* column j of m times v[j] (4.12); returns m */
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1); /* v1 = m * v0 (rotation part only), the halfword vector form; returns v1 */
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1); /* v1 = m * v0 (rotation part only), the halfword vector form; returns v1 */
MATRIX *RotMatrixX(s32 r, MATRIX *m);                /* rotation about X by r (0x1000 is a full turn), as RotMatrixY, into m */
MATRIX *RotMatrixZ(s32 r, MATRIX *m);                /* rotation about Z by r, as RotMatrixY, into m */
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);           /* m0 = m0 * m1 (rotation parts); returns m0 */
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);          /* m1 = m0 * m1 (rotation parts); returns m1 */
s32 SquareRoot0(s32 x);                              /* the integer square root (an approximation: the input is cut to eight bits) */
s32 ratan2(s32 y, s32 x);                            /* the angle of (x, y), 0x1000 a full turn, in -0x800 .. 0x800 */
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1); /* v1 = m * v0 (rotation part only), the 32-bit vector form; returns v1 */
void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2); /* v2 = v0 x v1 (cross product, 32-bit components) */
void OuterProduct12(VECTOR *v0, VECTOR *v1, VECTOR *v2); /* v2 = (v0 x v1) >> 12 (the shifted form) */
void SetRotMatrix(MATRIX *m); /* the rotation matrix of later GTE commands = m's rotation part */
void SetTransMatrix(MATRIX *m); /* the translation vector of later GTE commands = m's translation */
s32 RotTrans(SVECTOR *v0, VECTOR *v1, s32 *flag); /* v1 = RT * v0 + TR (rotation and translation); *flag and the result: the GTE flag word */
s32 VectorNormal(VECTOR *v0, VECTOR *v1); /* v1 = v0 scaled to length 0x1000 */
void VectorNormalS(VECTOR *v0, SVECTOR *v1); /* the same with a halfword result */
void NormalColorCol(SVECTOR *v0, CVECTOR *v1, CVECTOR *v2); /* v2 = the colour v1 lit by the normal v0 (light matrix, colour matrix, back colour) */
s32 rsin(s32 a);
s32 rcos(s32 a);
/* The library's other cosine, same 4.12 angle and result. Its name is the libm complex cosine's, which the host would link a call
 * to: under VERSION_PC the game calls the native name psyq_ccos (the game source keeps ccos), and tools/pc/closure.py knows that
 * name as the library function's alias (its PS1 address; a stub that stops the program until an HLE defines it). The same holds for
 * the arctangent catan (libm's is the complex one): the argument is the ratio x as a 4.12 number, the result an angle (0x1000 a full turn). */
#ifdef VERSION_PC
#define ccos psyq_ccos
#define catan psyq_catan
#endif
s32 ccos(s32 a);
s32 catan(s32 x);

#endif /* PSYQ_LIBGTE_H */
