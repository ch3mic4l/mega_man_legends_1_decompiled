#ifndef ACTORANIM_H
#define ACTORANIM_H

#include "common.h"

/* The animation tick of an actor record (src/main/actor_anim.c; the records are PS1-layout, callers pass a StgRec, a SeekRec or
 * a bare byte pointer, so the parameter is `void *`). */
void Actor_anim_tick_b(void *rec);

/* The same tick without the second pose reload (Actor_pose_build_yaw). */
void Actor_anim_step_pose(void *rec);

/* Starts animation arg1 (entry arg2) of an actor record, and the phase-stepped variant (src/main/actor_anim.c; `void *` and the unsigned/signed
 * argument types are the definitions'). */
void Actor_anim_start(void *rec, u32 anim_id, s32 entry_idx);
void Actor_anim_select(void *rec, s32 unused, u32 anim_id, s32 entry_idx);

#endif
