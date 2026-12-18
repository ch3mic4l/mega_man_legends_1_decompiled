#ifndef PC_GAME_JEV_SHOTS_H
#define PC_GAME_JEV_SHOTS_H

/* m7-segroute62: the two pools of 0x10C records --jev-recs lists as shots= (Pool_class60_records, 32 records, in-use bits Pool_class60_in_use, Pool_take_class60_actor;
 * Pool_child_effect_records, 16 records, Pool_child_effect_in_use, Pool_take_child_effect_slot): the arena boss's shots (selector 0x30) and Main Gate's turret shots (0x09) are
 * records of the first. Their head is jev_foe.h's JevFoe head (both allocators clear it as Pool_take_class20_actor does). */
#define JEV_SHOT_POOL_RECORDS 32
#define JEV_SHOT_POOL2_RECORDS 16
#define JEV_SHOT_POOL_STRIDE 0x10C

#endif
