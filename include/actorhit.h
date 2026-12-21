#ifndef ACTORHIT_H
#define ACTORHIT_H

#include "psyq/libgte.h"
#include "stgpos.h"

/* The contact test of the actor records (src/main/collide_moji_hud.c): the record `target` is moved by the collision probes against the object `obj`; `obj` and `target` are PS1
 * addresses of 0x5F4-byte-class records read from queue words, so they are u32 (conventions C1); `obj2` is the id stored in the target's +0xC0 when it is the one that stopped
 * it, `val` the word added into +0x188, `flag` 0 or 1 (the kind of test). The vectors are the caller's native stack arrays. The helpers below are asm. */
s32 Contact_test_object(u32 obj, u32 target, u32 obj2, s32 part_index, u32 val, s32 flag);
s32 Contact_probe_floor(u32 target, u32 obj, s32 *vec, s32 flag, u32 flip);
s32 Contact_push_out(u32 obj, s32 *object_pos, s32 *cur, s32 *sav, s32 flag, u32 mode);
void Contact_carry_position(u32 obj, u32 target, s32 *object_pos, s32 *object_prev, s32 *cur, s32 *sav);
void Contact_read_part_positions(u32 obj, s32 *object_pos, s32 *object_prev, s32 part_index);

/* The collision of the working position (scratchpad 0xC0..) with one box part (src/main/collide_moji_hud.c, FUNCTIONAL): `box` holds the halfwords x0 x1 z0 z1 and the part's heights ya yb, `type` is the part's type
 * halfword, `res` the result of the box test for it; the correction goes to the scratchpad (0x100.., 0x10C..) and the result is nonzero when the part moved something. One declaration for the definition, its
 * callers Map_collide_move and Contact_push_out and the tests. */
s32 Map_part_collide(s16 *box, u32 type, s32 res);

/* Cuts the box (halfwords x0, x1, z0, z1, and the two heights box[4], box[5]) by the part type arg1 and the probe point (scratchpad 0xC0..); the result is in box[4], box[5]. */
void Map_part_slope_height(s16 *box, u16 part_type);

/* The ground height under a point (src/main/collide_moji_hud.c): `p` addresses 8 bytes (the halfwords x, y, z and one more) that the function copies to scratchpad 0xC0; the result is the height of the
 * highest part below the point, 0x7FFF when there is none, or ~((tile & 0x1F00) >> 1) over a flat floor. One declaration for the definition, the callers in stage_fx.c and the test. */
s32 Map_ground_height(s16 *p);

/* The collision move of a stage effect record (src/main/collide_moji_hud.c): `tab` is the table entry (three words, the vector Map_set_probe_vector keeps for the box tests) of the record's kind and entry, `src` the old and `dst`
 * the new position (the answer replaces coordinates of `dst` with the corrected ones); the result is Map_collide_move's (0 when nothing was hit, the bits 0x300 / 0xC00 / 0x3000 for the corrected x, z, y). */
s32 Contact_move_effect(StgPos *dst, StgPos *src, s32 mode, void *tab);

/* Moves the point a by the rotation of (a - b): a = b + m * (a - b) (m's rotation part, the 32-bit vector form). */
void Math_rotate_point_about_pivot(MATRIX *m, VECTOR *a, VECTOR *b);

#endif
