#ifndef ST00_ACTORSTEP_H
#define ST00_ACTORSTEP_H

#include "ovl/stgrec.h"

/* The three step helpers of the st00 actor-slot wrappers (src/ovl/st00/text_801053B8.c), called as plain functions (no table row points at them).
 * Each ends with `return 1` on every path and its callers (Stg_kind_actor_update, func_80106584) drop the value, so the type is the asm's: s32. */
s32 Stg_react_pick_weighted(StgRec *);
s32 Stg_slot_hit_reaction(StgRec *);
s32 func_80106800(StgRec *);

#endif
