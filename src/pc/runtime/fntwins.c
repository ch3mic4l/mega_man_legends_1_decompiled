/* The typed twins of Scene_idle_handler (docs/pc-port/closure.md, "Typed twins"): the empty filler of 95 handler tables in 23 overlays, which the three
 * dispatch types call as void(StgRec *) (51 tables), void(TitleCtl *) (38) and void(s32 *) (6). The PS1 passes whatever a0 holds and nothing
 * is read, so one function serves all of them there; on the PC a call through a type other than the callee's is undefined, so each type has a
 * definition of its own: Scene_idle_handler (src/main/scene_script.c) is the TitleCtl one, the twins below the other two, and PS1_FN picks by the
 * call type (include/ps1ptr.h, PS1_FN_KIND). tools/tablecheck.py reads the PS1_FN_TWIN lines and the twins' parameter types from this file.
 * The twins of overlay functions (st11's Stg_spawn_clozer_entry_flag_records, st09's and st0e's Stg_actor_update_fade) are keyed by their prefixed symbols.
 * The definitions come first and use nothing of the PC: tablecheck parses them as plain C; the table is PC only. */
#include "common.h"
#include "ovl/stgrec.h"
#include "ovl/titlectl.h"

void Scene_idle_handler(TitleCtl *ctl);
s32 st11__Stg_spawn_clozer_entry_flag_records(StgRec *h);
void st09__Stg_actor_update_fade(u8 *actor);
void st0e__Stg_actor_update_fade(u8 *actor);

void Scene_idle_handler_stg(StgRec *arg0) {
    (void)arg0;
}

void Scene_idle_handler_s32(s32 *arg0) {
    (void)arg0;
}

/* st11:Stg_spawn_clozer_entry_flag_records (src/ovl/st11/area_spawns_and_near_actors.c) returns s32 (a void body differs from the asm by 2 lines) and is reached through the StgFn table
 * St11_entry_scene_handlers, whose type returns void: the twin calls it and drops the result. It is an overlay function, so the table names its prefixed symbol. */
void St11_spawn_clozer_entry_flag_records_void(StgRec *h) {
    (void)st11__Stg_spawn_clozer_entry_flag_records(h);
}

/* Stg_actor_update_fade of st09 (src/ovl/st09/ground_objects.c) and st0e (src/ovl/st0e/ruins_actors.c) takes u8 * (its MATCHING signature;
 * its overlay's caller passes a cast record) and is also an entry of the StgFn tables D_8011E00C (st09) and D_80110308 (st0e), called as
 * void(StgRec *): each twin converts the object pointer and calls its overlay's prefixed entry point. */
void st09_Stg_actor_update_fade_stg(StgRec *rec) {
    st09__Stg_actor_update_fade((u8 *)rec);
}

void st0e_Stg_actor_update_fade_stg(StgRec *rec) {
    st0e__Stg_actor_update_fade((u8 *)rec);
}

#ifdef VERSION_PC

#include "ps1ptr.h"
#include "r4.h"
#include "fntwins.h"

const Ps1FnTwin pc_fn_twins[] = {
    PS1_FN_TWIN(Scene_idle_handler, Scene_idle_handler_stg),
    PS1_FN_TWIN(Scene_idle_handler, Scene_idle_handler_s32),
    PS1_FN_TWIN(st11__Stg_spawn_clozer_entry_flag_records, St11_spawn_clozer_entry_flag_records_void),
    PS1_FN_TWIN(st09__Stg_actor_update_fade, st09_Stg_actor_update_fade_stg),
    PS1_FN_TWIN(st0e__Stg_actor_update_fade, st0e_Stg_actor_update_fade_stg),
};
const u32 pc_fn_twins_count = sizeof(pc_fn_twins) / sizeof(pc_fn_twins[0]);

#endif
