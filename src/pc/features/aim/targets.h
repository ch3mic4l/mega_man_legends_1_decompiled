#ifndef PC_AIM_TARGETS_H
#define PC_AIM_TARGETS_H

#include "common.h"
#include "psyq/libgte.h"

/* What a shot can meet besides the map (docs/pc-port/clock-and-pad.md, "2.0 aim"). The game keeps it in two lists that live for one pass: the solid
 * objects' queue of Contact_run_queue and the hit spheres of Nearobj_collide_pairs. Both are empty again at the top of the next pass,
 * where the crosshair is traced, so two hooks of Game_step_frame copy them right before they are used. */
void pc_targets_keep_solids(void);
void pc_targets_keep_spheres(void);

/* The crosshair's trace of one shot. Between begin and end the scratchpad from 0x200 up and the game's Contact_probe_point are used as
 * work space: the caller restores the scratchpad, `end` the point and the GTE. */
void pc_targets_begin(int slot, const s32 *bounds);
/* The shot at `point` (its fixed point `pos`, 8 fraction bits), one update after `previous`: 1 when a target stops it there, with
 * point and pos unchanged. An object that only lifts the shot changes both, as it changes the shot's record. */
int pc_targets_stop(s32 pos[3], s16 point[4], const s16 previous[4]);
/* Weapons 1 and 8 steer to an enemy near the middle of the picture, without any lock-on. 1 when this shot, at `point` before its update
 * number `step` (1 the first), turns there: `way` (its direction, 4096 long) is then the new one. */
int pc_targets_steer(int step, const s16 point[4], SVECTOR *way);
void pc_targets_end(void);

#endif
