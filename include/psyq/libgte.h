#ifndef PSYQ_LIBGTE_H
#define PSYQ_LIBGTE_H

#include "common.h"

/* Psy-Q LIBGTE: the GTE set-up and the sine/cosine table calls. Written for this project from observed usage
 * (docs/legal.md; the names and addresses are in docs/psyq.md, the argument and result registers are read off the call
 * sites in func_80011F04); only what the C code calls is declared. The GTE itself is only ever reached through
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

/* the 32-bit vector (the pad word keeps it 16 bytes) */
typedef struct {
    s32 vx, vy, vz, pad;
} VECTOR;

void InitGeom(void);
void SetGeomOffset(s32 ofx, s32 ofy);
void SetGeomScreen(s32 h);
void SetFarColor(s32 rfc, s32 gfc, s32 bfc); /* the far (fog) colour */
void SetFogNear(s32 a, s32 h); /* a: the fog start distance, h: the projection distance */
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m); /* rotation matrix of the angles r (0x1000 is a full turn) into m */
MATRIX *RotMatrixY(s32 r, MATRIX *m);                /* rotation about Y by r (0x1000 is a full turn), as RotMatrix, into m */
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1); /* v1 = m * v0 (rotation part only), the 32-bit vector form; returns v1 */
s32 rsin(s32 a);
s32 rcos(s32 a);

#endif /* PSYQ_LIBGTE_H */
