# Naming log: st0d

Part of `docs/naming-log.md` (split by tools/namingsplit.py, m7-namesplit1): the per-task `## ` sections that name st0d most (general: none), in the old order. A new section goes at the end of the part of the unit the task changed most.

## m7-copies1 r1

Spark packet store-order family (03deb3d60, naming pass e5346d711). No function, global or field names; no `docs/naming.md` rows.

- st0a `func_801091F0`, `func_80109294`; st17 `func_801028D0`, `func_80106848`; st0d `func_801093C8`: parameters `spark`
  (or `entry` with a local `StgSpark *spark` where the table passes another type) and `color`; locals `packet` (the
  `func_8002D464` packet, a `PS1-layout` word view) and `base` (the texture base from the stage table), the names
  st0d `func_80109324` got in m7-retry6a.
- Short comments: the 164 B copies fill a sprite packet (color minus step * 0x10101, position, fE and f8, constants);
  the 208 B copies add a texture base in words 3, 5, 7 and 9. The `(u16)` read of f8 carries a comment (zero-extended).

## m7-solsw11 r1

st0d `func_801060A4` retains its address name: the code shows a random action chooser, but does not identify the actor. Locals are `rec`, `tail`, `action` and `countdowns`. The short comment describes the state/animation changes, heading and second random countdown. The descriptor and countdown tables, and the uncertain f16 tail field, retain their names. The independent `st0d_func_801060A4` fixture remains registered and unchanged.

## m7-solsw127 r1

`st0d:func_80102068` is MATCHING with the typed init cursor supplying both the handler argument and `f02`. The existing behaviour comment stays; parameters and locals are now `obj`, `animation`, and `init`. The actor kind is not identified, so the function retains its address name; `D_8010D440`, the scene-work declaration, and shared member names retain their spellings. The identical st17 `func_80108A28` is outside the pool and was not edited. The existing `st0d_func_80102068` equivalence fixture is retained.

`st0d:func_80103828` is also MATCHING. It passes the actual `f4E0` aggregate directly to both typed callees; no init address local remains. Its parameter and local are `obj` and `animation`. The existing behaviour comment stays, and the actor kind remains unidentified, so the function and shared symbols retain their names. The existing `st0d_func_80103828` fixture is retained.

## m7-names27 r1

Naming-only pass in st0d, then st04, from `d99b150742b2f8fe18462725b7b17d185cca7d36` (BASE: the farmhits tip after m7-names24 r2; no master merge). The per-function identifier substitutions below, reversed in code tokens, restore every file's comment-stripped token stream at BASE (checked per file with a token-level reverse-mapping compare; a scope check found no new name that is a file-scope or header-level identifier or already used in the same function; `make check` byte-identical at each commit). No symbol names were applied. New comments: `St0d_scene_set_latch` and `St0d_scene_turn` (st0d/text_80104C9C.c), `func_801058CC` (st04/area_spawns_and_near_actors.c) and `func_8010A284` (st04/scene_child_messages.c); other header comments changed only where they named a renamed identifier. The tables list the completed names (59 functions, 96 identifiers); the deferred proposals follow under "Deferred proposals (r1)".
Naming-only pass in st0d, then st04, from `d99b150742b2f8fe18462725b7b17d185cca7d36` (BASE: the farmhits tip after m7-names24 r2; no master merge). The per-function identifier substitutions below, reversed in code tokens, restore every file's comment-stripped token stream at BASE (checked per file with a token-level reverse-mapping compare; a scope check found no new name that is a file-scope or header-level identifier or already used in the same function; `make check` byte-identical at each commit). No symbol names were applied. New comments: `St0d_scene_set_latch` and `St0d_scene_turn` (st0d/near_actors_and_awards.c), `func_801058CC` (st04/area_spawns_and_near_actors.c) and `func_8010A284` (st04/text_8010A044.c); other header comments changed only where they named a renamed identifier. The tables list the completed names (59 functions, 96 identifiers); the deferred proposals follow under "Deferred proposals (r1)".

### st0d/near_actors_and_awards.c

25 functions; 36 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80104C9C` | `arg1` → `unused` |
| `func_80104F40` | `arg1` → `sub`, `sp10` → `scale`, `temp_s1` → `mtx` |
| `func_80105058` | `arg1` → `sub` |
| `func_80107BF4` | `arg0` → `kind` |
| `func_80107C94` | `arg0` → `kind` |
| `func_80107CA4` | `arg0` → `kind` |
| `func_80107CE4` | `arg1` → `mode` |
| `func_80107EF8` | `arg1` → `sub` |
| `func_80108758` | `arg1` → `value` |
| `func_80108764` | `arg0` → `rec` |
| `func_801087A0` | `arg1` → `sub` |
| `func_801088C8` | `arg1` → `sub` |
| `func_80108A8C` | `arg1` → `sub` |
| `func_80108D10` | `arg1` → `row`, `arg2` → `col` |
| `func_80108DBC` | `arg1` → `spark` |
| `func_80109114` | `arg1` → `spark` |
| `func_80109204` | `arg1` → `spark` |
| `func_80109498` | `arg0` → `spark`, `arg1` → `color`, `temp_v0` → `packet`, `temp_s0` → `uv`, `temp_a0` → `uv_right`, `temp_a1` → `spark_fe` |
| `func_8010964C` | `arg1` → `out` |
| `func_80109834` | `temp_a1` → `fac` |
| `func_8010A9CC` | `temp_v0` → `flag` |
| `func_8010AA54` | `var_s0` → `i`, `temp_v0` → `child` |
| `func_8010AF94` | `temp_a0` → `other` |
| `func_8010B6E8` | `arg1` → `angle`, `arg2` → `steps` |
| `func_8010BB48` | `arg1` → `angle`, `arg2` → `steps` |

### st0d/boat_shop_scenes.c

30 functions; 56 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80100BA4` | `arg0` → `mode` |
| `func_80100D54` | `arg0` → `value_356e`, `arg1` → `value_356f` |
| `func_80101034` | `temp_s1` → `phase_ptr`, `temp_v1` → `state` |
| `func_8010146C` | `temp_v1` → `flags` |
| `func_801014A8` | `temp_v1_2` → `flags2C`, `temp_v1` → `flags28` |
| `func_801014F0` | `temp_v1` → `flags` |
| `func_80101548` | `arg0` → `mode`, `arg1` → `req_b17` |
| `func_80101E04` | `arg0` → `value_356f` |
| `func_80102168` | `arg0` → `rec`, `arg1` → `scene`, `arg2` → `init` |
| `func_80102210` | `arg1` → `scene`, `arg2` → `init` |
| `func_80102628` | `arg1` → `scene`, `arg2` → `init` |
| `func_8010283C` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_80102864` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_801029D4` | `temp_a1` → `animation`, `temp_s0` → `init` |
| `func_80102AD4` | `arg1` → `unused`, `arg2` → `init` |
| `func_80102C00` | `arg1` → `scene`, `arg2` → `init` |
| `func_80102F88` | `arg1` → `scene`, `arg2` → `init` |
| `func_80103474` | `arg1` → `scene`, `arg2` → `init` |
| `func_80103690` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_801036B8` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_8010390C` | `arg1` → `scene`, `arg2` → `init` |
| `func_80103C90` | `arg0` → `unused`, `arg1` → `init`, `arg2` → `index` |
| `func_80103CB8` | `arg1` → `sub` |
| `func_80103DB0` | `arg1` → `sub`, `sp10` → `scale`, `temp_s1` → `mtx` |
| `func_80103EDC` | `arg1` → `sub` |
| `func_801042D0` | `arg1` → `sub` |
| `func_80104444` | `arg1` → `sub` |
| `func_80104800` | `arg1` → `aim` |
| `func_8010494C` | `arg1` → `sub_words` |
| `func_80104BE0` | `arg1` → `halves` |

### st04/area_spawns_and_near_actors.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_80101C1C` | `arg0` → `rec` |
| `func_801058CC` | `d` → `angle` |

### st04/gate_tour_actors.c

2 functions; 2 local/parameter identifiers.

| Function | Local/parameter substitutions |
| --- | --- |
| `func_801085EC` | `arg0` → `obj` |
| `func_801088BC` | `arg0` → `obj` |

### Deferred proposals (r1)

Each of these renames changed an extentlint result against BASE, so the function keeps its BASE names.

| File | Function | Proposal | Reason |
| --- | --- | --- | --- |
| `st0d/near_actors_and_awards` | `func_8010A670` | `temp_v0` → `child` | extentlint (reverted in `b293bec7f`) |
| `st0d/near_actors_and_awards` | `func_8010AB1C` | `arg0` → `rec` | extentlint (reverted in `b293bec7f`) |
| `st0d/boat_shop_scenes` | `func_80101BE8` | `arg0` → `rec` | extentlint: the access reaches PL_WORK `f00` |
| `st0d/boat_shop_scenes` | `func_80101C64` | `arg0` → `rec` | extentlint: the access reaches PL_WORK `f00` |
| `st0d/boat_shop_scenes` | `func_80101D3C` | `arg0` → `rec` | extentlint: the access reaches PL_WORK `f00` |
| `st0d/boat_shop_scenes` | `func_80104184` | locals | extentlint: untagged byte offsets |

Skipped, with PLAIN or NEEDED formlint findings at BASE: st0d `func_80100DF0`, `func_8010288C`, `func_801036E0`; st04/area_spawns_and_near_actors.c `func_8010276C`, `func_80102B38`, `func_801040C8`, `func_8010446C`, `func_80104CB8`; st04/gate_tour_actors.c `func_80106E84`. Also skipped: st0d `func_8010A010` (reads its parameter through a file-local `ORB` macro).

## m7-names52 r1

Naming pass on st0d, then st14, then st0b, from BASE `6446a43bf` (branch swfix; no master merge). Every MATCHING and FUNCTIONAL
function in the files this task could touch already had a comment, so none was added, and no function, global or field was
renamed. Locals and parameters still named `argN` / `temp_*` / `spNN` were renamed in 19 functions. Each file's comment-stripped
tokens match BASE except for the renamed identifiers, `make check` is byte-identical, and no file's extentlint result changed
except for the `/* PS1-layout */` tags extentlint asked for on the touched lines.

| Overlay | Function | Renames |
| --- | --- | --- |
| `st0d` | `func_80100DF0` | `arg0` → `rec`, `temp_v1` → `phase` |
| `st0d` | `func_80101110`, `func_801011BC`, `func_801011C4`, `func_80101BE0`, `func_80101BE8`, `func_80101C64`, `func_80101D3C` | `arg0` → `rec` |
| `st0d` | `func_8010288C` | `arg0` → `obj`, `arg1` → `scripts` |
| `st0d` | `func_801036E0` | `arg0` → `rec`, `arg1` → `cur` |
| `st0d` | `func_80104184` | `arg0` → `rec`, `arg1` → `unused`, `sp10` → `scale`, `temp_s1` → `mtx`, `temp_s2` → `sub` |
| `st14` | `func_8010178C`, `func_80105FC4`, `func_801061B4`, `func_80106568` | `arg0` → `rec` |
| `st14` | `func_801035A8` | `arg0` → `rec`, `temp_v0` → `angle` |
| `st14` | `func_80100A54` | `arg0` → `rec`, `temp_v1` → `phase` |
| `st14` | `func_80100B88` | `arg0` → `rec` |
| `st14` | `func_801010A8` | `arg0` → `rec`, `temp_a0` → `obj` |

Skipped: st0d `near_actors_and_awards.c`; the lane4 functions in st0d `text.c` (`func_80102168`, `func_80102B14`, `func_80103474`,
`func_8010390C`; the comments of the first and last still mention `arg` names); st14 `actor_attacks.c`, `interactive_and_patrol_actors.c`,
`boss_and_lake_group.c` (decomp); all of st0b (`lake_encounter.c` decomp; `text.c`, `scene_and_near_actors.c`, `effects_and_shots.c`,
`stage_start_step.c` lane4). Six extentlint hits on the touched st0d lines predate this task and need a code change (a typed view
or a `PL_WORK *` local), so they are left for a code task: `func_80100DF0` and `func_80104184` (word views past `f0C` / `fBC`),
and `D_800B51B0[0]` in `func_80100DF0`, `func_80101BE8`, `func_80101C64`, `func_80101D3C`.

## m7-names46 r1

Naming-only pass over st09 (not `ground_attacker.c`, `ground_objects.c`), then st0d, from `27c306c51`, with no master merge.
Every function in both overlays already had a human comment, so step 1 found nothing. No function, global or field was renamed:
none of the leftover `func_` bodies made a role certain without guessing.

| File | Commented | Functions with renamed locals/parameters | Names given |
| --- | --- | --- | --- |
| st09 (all files in scope) | 0 | 0 | 0 |
| `st0d/near_actors_and_awards.c` | 0 | 2 | 0 |

Renames, st0d `near_actors_and_awards.c`: `func_801050E8` `sp10` → `scale` (the `ScaleMatrix` vector), `temp_s0` → `mat` (the
matrix at +0x8C); `func_80107DDC` local `arg0` → `rec` (its comment already said `rec`; the two `(u8 *)rec + 0x348`
arguments got the `/* PS1-layout */` tag extentlint asked for).

### Deferred proposals (r1)

Each of these renames changed an extentlint result against BASE (touching the function re-reports its existing untagged
byte offsets or past-field reads), so the function keeps its BASE names.

| Unit | Function | Proposal | Reason |
| --- | --- | --- | --- |
| st09 `text.c` | `func_801035F4` | `arg0` → `rec` | extentlint: 21 untagged byte offsets |
| st0d `near_actors_and_awards.c` | `func_801059DC`, `func_80105DA8` | `arg0` → `rec` | extentlint: `(StgSubTail *)&rec->sub` reads past `sub` |
| st0d `near_actors_and_awards.c` | `func_80107338`, `func_801076DC` | `arg0` → `rec` | extentlint: `pl[0x14]` should be the `PL_WORK` pos field |
| st0d `near_actors_and_awards.c` | `func_8010A7D4` | `temp_s0`/`temp_s0_2` → `mat`/`mat2`, `temp_a0` → `y`, `temp_v1` → `limit` | extentlint: past-field reads at f44/f4C/f48/f0C, untagged `(u8 *)obj + 3` |

Left on purpose: st0d `func_8010A010` `arg0` (the `ORB` macro uses the name); `func_80107DDC` `temp_a1` (named by its
BASE formlint finding); the `sp10` frame-slot arrays in st09 `slam_and_throwables.c` (`func_80112C84`, `func_80112E7C`,
`func_801130F0`, `func_801131FC`, `func_80113490`), which are real stack arrays, not placeholders.

## m7-retry22c r1

| function | unit | comment | locals | new names |
| --- | --- | --- | --- | --- |
| `func_8010964C` | `st0d/near_actors_and_awards.c` | kept (the +0x15C store as fields) | none | none |
| `func_80109834` | `st0d/near_actors_and_awards.c` | kept | `fac` to `animation` | none |
| `func_80107EF8` | `st0d/near_actors_and_awards.c` | shortened | `t` to `words` | none |
| `Stg_near_actor_init` | `st0d/near_actors_and_awards.c` | family's form (st10 copy) | none | none |
| `func_801029D4` | `st0d/boat_shop_scenes.c` | kept (+0x4E2 as StgInitA f02) | none | none |
| `func_8010E800` | `st14/boss_and_lake_group.c` | kept | `r` to `rec` | none |
| `func_80102104` | `st0e/ruins_actors.c` | kept | none | none |
| `Stg_near_actor_init` | `st13/objects_and_actors.c` | family's form (st10 copy) | none | none |

## m7-remb1f r1 st0d naming (2026-11-11)

`func_80104C9C`: register locals become `player`, `sound_id`, `set_flag_id`, `test_flag_id` and `camera_entry`. The long behaviour comment is preserved with those token names. `func_8010A670` already uses `rec` and `child`; both function names and their unknown globals/fields remain until actor identity is established. No member spelling or body form changes.

## m7-remh0 r1 st0d naming (2026-11-11)

`func_8010390C` becomes `Stg_step_scene_animation` through symbols, declarations, callers and the existing fixture wrapper/double configuration. `v`, `p`, `sel` become `fixed_step`, `position_step`, `scene_tick`. The single summary describes behaviour; body forms and declaration types stay. Script and actor identities remain unknown.

## m7-names57 r1

Added summaries for the st0d row-step handler and five empty callbacks in
three dispatch tables. The five st09 frame arrays already had comments
recording their unused slots.

| Overlay | Function | Local and parameter names |
| --- | --- | --- |
| st0d | `func_801053C4` | `arg0` → `hdr` |
| st0d | `func_80107DDC` | `temp_a1` → `anim` |
| st0d | `func_80108C48` | `arg0` → `rec`, `arg1` → `row_words`, `i` → `row`, `j` → `col`, `n` → `entry_count` |
| st0d | `func_8010A7D4` | `arg0` → `rec`, `temp_s2` → `linked_rec`, `temp_s0` → `linked_matrix_bytes`, `temp_s0_2` → `matrix_bytes`, `temp_a0` → `height`, `temp_v1` → `reset_height` |
| st09 | `func_80112C84`, `func_80112E7C`, `func_801130F0`, `func_801131FC`, `func_80113490` | `sp10` → `unused_frame_words` |

The two inherited form repairs use existing record-wide loads and
`STG_SET_HALF_PAIR_WORD` stores. The st0d front-box and row-step names and
the st09 tint-step name wait for their family files to clear.

## m7-partstore1 r1

- st0d `func_80109944` → `St0d_animation_preview_init`. Kind 0x55 dispatches this stage setup handler. It initializes and starts preview animation 0, which the update handler cycles on input. The existing PC fixture follows the renamed overlay symbol.

## m7-stgapply19 r1

New stage families of 2 or 3 copies with no proposal before this pass (ruling 23, live claims only; section level for the claim rows
that list functions by file), proposed and applied in one pass. Each family's copies match the full-ELF-extent masked hash
(`dupes.mask_function` over every function symbol above 16 B): no extra copy anywhere. Copies in one unit take `_a`/`_b`/`_c` in
address order, or the caller's message number (`St06_talk_npc_13/14_*`) or the table-slot suffix of their neighbours
(`St03_spawn_actor_lists_13_25_4F7C_1` / `_4FA0_1`).
- **Applied (18 families, 38 functions, 5,308 B; 5,260 B before the m7-stgapply19fix r1 correction):** st06 11 families (22 functions: the scene-cue pairs of `intro_cue_steps.c`, whose
  second copies no table or call refers to, `St06_start_scene_1A_or_spawn_pair_once_a/_b` and the talk-NPC helpers
  `St06_talk_npc_13/14_wait_select`, `_setup`, `_init_mode`); st08 `St08_spawn_area_list_then_clear_lock_4_a/_b/_c`; st0d
  `St0d_spawn_area_list_and_boat_shop_mode_0_once_a/_b`; st03 `St03_spawn_actor_lists_13_25_4F7C_1/_4FA0_1`; st00
  `St00_step_y_shake_countdown_a/_b`, `St00_scroll_back_16_and_advance_a/_b`, `St00_start_anim_10_without_fAC_a/_b`,
  `St00_round_pos_from_fix_a/_b/_c`.
- **Reverted to proposals (section skip rule):** `St00_start_anim_16_once_a/_b` (a5a088e4a4) and `St06_actor_append_near_object_a/_b`
  (a157152e2f): branchclash CONFLICT with farmhits (m7-stgapply17 renamed the adjacent declarations `func_8010CE40` and
  `func_80111CF8`).
- st0d `Stg_hover_bob_frame_update`: its comment and naming rows now say `func_80051B68 (1, -1, 0)` queues a hit test only when bit
  0 or 1 of the object's first byte is set (stgapply15 review P3 #4; 0062b2cfbc, f8fa6c4da5).

## m7-stgapply24 r1

BASE 79b62aac4b (Step 0 master merge). Stage families of 4+ copies under ruling 23 (live claims only); `tools/families.py --min-copies 4` lists 149 families with an unnamed stage copy. No rename stays at the tip.
- **Renamed, then reverted (branchclash):** the three st0d Boat Shop families of the m7-stgname15 r1 proposals (`St0d_spawn_list_and_set_flags_7E1_7E3_*` x4, `St0d_spawn_list_and_tile_mode_3_*` x5, `St0d_spawn_list_once_*` x5; 14 functions in `src/ovl/st0d/boat_shop_scenes.c`). Each was byte-identical, but `tools/branchclash.py` then reported a CONFLICT in `src/ovl/st0d/boat_shop_scenes.c` with decomp: m7-mainname17 r1 (running) renames the main callee `func_8001DF10` to `Scene_spawn_list` inside these bodies. The three commits are reverted; the proposal rows are back as they were.
- **New proposal:** `Stg_run_state_clear_f48` (family 328, 76 B, st05/st08/st0c/st10/st11): the st0c copy's hand cast word store at +0x48 is an inherited finding, and every copy's file is under a live claim (m7-stgapply25 r1, m7-stgapply26 r1).
- **Skipped (live claims):** the other 145 families. Their files are under m7-stgapply25 r1 (lane1, running), m7-stgapply26 r1 (lane3, running), m7-stmatch1 r1 (lane4, running), m7-mainname17 r1 (decomp, running), and the CHANGES-reviewed, unmerged m7-stgapply22 r1 (lane3), m7-stgapply23 r1 (lane4) and m7-d16sweep5 r1 / m7-d16sweep5fix r1 (swfix). 105 of them also have two or more copies in one overlay (a name per copy needed).
- **Still proposals:** `Stg_throwable_fly` (st09, st13: the registry `src/pc/functest/main.c` is under d16sweep5); stgapply16's item 1 (`Stg_actor_wait_or_wake`, `Stg_actor_wander_walk`: st00 under m7-stgapply25, st09 `text.c` and the registry under m7-d16sweep5); row 8040's spawn-list setters (the family is renamed whole or not at all; its st0a and st1b symbol files are under m7-stgapply22, st08/st0c/st0f/st10/st13 under m7-stgapply26, st0b under m7-stgapply25; st19 has no live claim); the 96 B st03/st1b flag-set (m7-stgapply22); `Stg_interactive_object_state` (family 270: m7-d16sweep5, m7-stgapply26, m7-stmatch1).

## m7-stgunblock8 r1 family 328

Stg_step_model_row_script_pair_7E from m7-stgpair6 r1: 328 B per copy; advances paired row 0x10/0x12 model scripts, 0x7E stops and 0x7F rewinds, with the 0x2A/0x33/6 delta decoder. Full ELF extents were masked against all 10,017 function symbols above 16 B, including main; exactly these two copies. No body form or member token changed.

- `st0d func_8010288C` -> `Stg_step_model_row_script_pair_7E`.
- `st1a func_801144C8` -> `Stg_step_model_row_script_pair_7E`.

## m7-stgfam5plus5 r1: st0d

- `st0d:func_8010B27C` -> `St0d_defer_record_48_free_B27C`: sole direct callee `func_80031988` establishes the pool release; identifier-only rename and complete consumers.

## m7-namepass1 r1

| Address | Name | Evidence |
|---|---|---|
| `0x80107C94` | `Stg_near_stand_anim` | Behaviour (m7-namepass1 r1). Near-actor stand and idle handlers store the result in fAC. Returns animation index 1 for low-byte kind 0x11 and 0 otherwise. All 13 in-scope copies have the same 16 linked bytes. |
| `0x8010B97C` | `St0d_dispatch_single_slot_emitter` | Behaviour (m7-namepass1 r1). The linked `D_801124E4` table selects the handler by `f08`. The handlers initialize the emitter, run the single-slot step and defer release. |

## m7-namepass6 r1

Naming pass round 2 (queue task mml-m7-namepass6-r1, branch farmhits); rows in `docs/naming/st0d.md` under `### m7-namepass6 r1`.
- `st0d:func_80101110` -> `St0d_step_boat_shop_entry_cue_00_idle`: D_8010CEEC word 1; empty; identifier-only rename and comment.
- `st0d:func_801011BC` -> `St0d_step_boat_shop_entry_cue_02_idle`: D_8010CEEC word 5; empty.
- `st0d:func_801011C4` -> `St0d_step_boat_shop_entry_cue_03_idle`: D_8010CEEC word 7; empty.
- `st0d:func_80101BE0` -> `St0d_step_boat_shop_first_visit_cue_00_idle`: D_8010D258 word 1, the f0B == 0 (flag 0x12 first set) table; empty.
- `st0d:func_801053C4` -> `St0d_step_kind_25_idle`: kind table entry 0x25 (the table's other handlers: Stg_variant_dispatch at 0x12, Stg_circle_around_start_point at 0x14); empty.

## m7-namepass12 r1
- `Stg_near_actor_run` uses `St0d_near_actor_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_near_actor_init, [1] Stg_near_actor_step, [2] Stg_near_actor_release.
- `Stg_idle_run` uses `St0d_idle_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_idle_wait_start, [1] Stg_idle_wait, [2] Stg_idle_action_end, [3] Stg_idle_anim_wait.
- `Stg_near_mode1_run` uses `St0d_near_mode1_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode1_begin, [1] Stg_near_mode1_pick, [2] Stg_near_mode1_walk, [3] Stg_near_mode1_wait.
- `Stg_near_mode2_run` uses `St0d_near_mode2_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_near_mode2_begin, [1] Stg_near_mode2_pick, [2] Stg_near_mode2_walk, [3] Stg_turn_step.
- `Stg_wander_run` uses `St0d_wander_state_handlers`. The state selector dispatches the actor. Named slots include [0] Stg_wander_init, [1] Stg_wander_pick, [2] Stg_wander_walk, [3] Stg_wander_wait.
- `Stg_near_mode4_run` uses `St0d_near_mode4_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode4_face_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode5_run` uses `St0d_near_mode5_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode5_face_begin, [1] Stg_near_mode5_face_track, [2] Stg_near_mode5_face_end.
- `Stg_near_mode6_run` uses `St0d_near_mode6_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode6_begin, [1] Stg_near_mode4_face_track, [2] Stg_near_mode4_face_anim_wait, [3] Stg_near_mode4_face_end.
- `Stg_near_mode7_run` uses `St0d_near_mode7_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode7_camera_begin, [1] Stg_near_mode7_request_post, [2] Stg_near_mode7_face_track, [3] Stg_near_mode7_play_wait.
- `Stg_near_mode8_run` uses `St0d_near_mode8_step_handlers`. The sub.cnt selector dispatches the actor. Named slots include [0] Stg_near_mode8_face_begin, [1] Stg_near_mode8_face_track, [2] Stg_near_mode8_face_end.
- `Stg_anim_run` uses `St0d_anim_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_anim_start, [1] Stg_anim_update.
- `Stg_award_a_run` uses `St0d_award_a_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_award_a_init, [1] Stg_award_a_update, [2] Stg_award_a_end.
- `Stg_award_a_update` uses `St0d_award_a_subtype_handlers`. The f03 selector dispatches the actor. Named slots include [0] Stg_award_a_state_run, [1] Stg_award_a_part_pose, [2] Stg_award_a_part_move.
- `Stg_award_a_state_run` uses `St0d_award_a_mode_handlers`. The f09 selector dispatches the actor. Named slots include [0] Stg_award_a_wait, [1] Stg_award_a_give, [2] Stg_award_a_turn.
- `Stg_award_b_update` uses `St0d_award_b_handlers`. The f08 selector dispatches the actor. Named slots include [0] Stg_award_b_init, [1] Stg_award_b_wait, [2] Stg_award_b_give, [3] Stg_award_b_end.
- `St0d_animation_preview_handlers`: `St0d_dispatch_animation_preview` at `src/ovl/st0d/near_actors_and_awards.c:2851`. The f08 selector dispatches to [0] St0d_animation_preview_init, [1] St0d_animation_preview_step.
- `St0d_spiral_emitter_handlers`: `St0d_dispatch_spiral_emitter` at `src/ovl/st0d/near_actors_and_awards.c:3573`. The f08 selector dispatches to [0] Stg_slot_emitter_init, [1] Stg_slot_emitter_spiral_step, [2] St0d_defer_record_48_free_B27C.
- `St0d_spread_emitter_handlers`: `St0d_dispatch_spread_emitter` at `src/ovl/st0d/near_actors_and_awards.c:3732`. The f08 selector dispatches to [0] Stg_slot_emitter_init, [1] Stg_slot_emitter_spread_step, [2] St0d_defer_record_48_free_B27C.
- `St0d_single_emitter_handlers`: `St0d_dispatch_single_slot_emitter` at `src/ovl/st0d/near_actors_and_awards.c:3846`. The f08 selector dispatches to [0] Stg_slot_emitter_init, [1] Stg_slot_emitter_single_step, [2] St0d_defer_record_48_free_B27C.

## m7-namepass12fix1 r1

Unit-prefix 18 family data names for the shared PC symbol set. Function names and body forms are preserved.
- `0x8010E7A4`: `St0d_anim_handlers` mirrors `Stg_anim_handlers` (family).
- `0x8011244C`: `St0d_award_a_handlers` mirrors `Stg_award_a_handlers` (family).
- `0x80112464`: `St0d_award_a_mode_handlers` mirrors `Stg_award_a_mode_handlers` (family).
- `0x80112458`: `St0d_award_a_subtype_handlers` mirrors `Stg_award_a_subtype_handlers` (family).
- `0x8011248C`: `St0d_award_b_handlers` mirrors `Stg_award_b_handlers` (family).
- `0x8010E214`: `St0d_idle_state_handlers` mirrors `Stg_idle_state_handlers` (family).
- `0x8010E1E4`: `St0d_near_actor_handlers` mirrors `Stg_near_actor_handlers` (family).
- `0x8010E264`: `St0d_near_mode1_state_handlers` mirrors `Stg_near_mode1_state_handlers` (family).
- `0x8010E300`: `St0d_near_mode2_state_handlers` mirrors `Stg_near_mode2_state_handlers` (family).
- `0x8010E3C8`: `St0d_near_mode4_step_handlers` mirrors `Stg_near_mode4_step_handlers` (family).
- `0x8010E3D8`: `St0d_near_mode5_step_handlers` mirrors `Stg_near_mode5_step_handlers` (family).
- `0x8010E3E4`: `St0d_near_mode6_step_handlers` mirrors `Stg_near_mode6_step_handlers` (family).
- `0x8010E3FC`: `St0d_near_mode7_step_handlers` mirrors `Stg_near_mode7_step_handlers` (family).
- `0x8010E410`: `St0d_near_mode8_step_handlers` mirrors `Stg_near_mode8_step_handlers` (family).
- `0x801124E4`: `St0d_single_emitter_handlers` mirrors `Stg_single_emitter_handlers` (family).
- `0x801124CC`: `St0d_spiral_emitter_handlers` mirrors `Stg_spiral_emitter_handlers` (family).
- `0x801124D8`: `St0d_spread_emitter_handlers` mirrors `Stg_spread_emitter_handlers` (family).
- `0x8010E35C`: `St0d_wander_state_handlers` mirrors `Stg_wander_state_handlers` (family).

## m7-namepass15 r1

One name stem per stage-shared role across st00..st1e (data `St<NN>_<stem>`). Rows: [docs/naming/st0d.md](../naming/st0d.md#m7-namepass15-r1).

- `D_8010E168` -> `St0d_near_walk_speeds` (role `near_walk_speeds`; identifier-only).
- `D_8010E224` -> `St0d_idle_wait_delays` (role `idle_wait_delays`; identifier-only).
- `D_8010E1F0` -> `St0d_near_actor_mode_handlers` (role `near_actor_mode_handlers`; identifier-only).
- `D_8010E694` -> `St0d_anim_scripts` (role `anim_scripts`; identifier-only).
- `D_8010C3FC` -> `St0d_area_handler_rows` (role `area_handler_rows`; identifier-only).

## m7-lane8carry3 r1

Named the spark group's handler table, the aged spark's texture U table and the award actor's roll angles from their indexed readers.

## m7-gname9 r1

Renamed all 49 code-referenced overlay-own `D_801` globals in `src/ovl/st0d/` (`text.c` and `near_actors_and_awards.c`) across 5 `[sym]` commits (10, 10, 10, 8, 11 globals) via `tools/rename.py data`, reusing sibling overlay stems (`st0b`, `st04`, `st12`, `st1a`) for all shared-family data tables and reach boxes. Four comment-only `D_801` mentions (`D_8010BC90`, `D_8010BC94`, and `st05`-copied `D_80137674`/`D_801376B4`) were left untouched.

## m7-frenb1 r1 (row P2)

Retype row P2 of `.team/m7-renameplan2-r1-report.md` (the StgTabRec split): `StgOscTab` for src/ovl/st0d/near_actors_and_awards.c (Stg_step_oscillating_actor and its caller). StgTabRec stays the script-pair cursor view. Members keep their offset names; the St19Ent names for the script-pair view (+8) are not in this commit. No PS1 byte changes.

## m7-frenb3 r1 (row S)

Field rename batch 3, row S of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 1 member(s) of `St0dModelRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st0d.md`). No PS1 byte changes.

## m7-frenb3 r1 (row R4)

Field rename batch 3, row R4 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 8 member(s) of `StgScriptCur` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st0d.md`). No PS1 byte changes.

## m7-frenb3 r1 (row R4F+)

Field rename batch 3, row R4F+ of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 10 member(s) of `StgInit` (StgInitA/B are its typedef aliases) renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 4ebcb55756; name rows in `docs/naming/st0d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSTG)

Field rename batch 4, row hSTG of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 4 member(s) of `StgSpark` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hFX)

Field rename batch 4, row hFX of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 3 member(s) of `StgFx` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hTAIL)

Field rename batch 4, row hTAIL of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 2 member(s) of `StgSubTail` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row C)

Field rename batch 4, row C of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 5 member(s) of `St05Orb` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row R2)

Field rename batch 4, row R2 of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 7 member(s) of `StgChoiceTail`, `StgSub348`, `StgSubBox` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0d.md`). No PS1 byte changes.

## m7-frenb4 r1 (row hSR)

Field rename batch 4, row hSR of the approved plans (`.team/m7-renameplan1fix1-r1-report.md`, `.team/m7-renameplan2-r1-report.md`: "Rename rows"; merged dispatch order of plan 2): 4 member(s) of `SceneRec` renamed with the NAMEABLE map only (sites from a scoped `rename_field` resolver dry run per type copy at 292b2109b9; name rows in `docs/naming/st0d.md`). No PS1 byte changes.

## m7-filenames2 r1 (2026-12-20): file renames

Every address-named source file of st0d gets a descriptive name (user 2026-12-20; docs/naming.md "File names"), with `tools/rename.py file`; renaming only ([P20c]).

| Old | New | Why |
|---|---|---|
| `src/ovl/st0d/text_80104C9C.c` | `src/ovl/st0d/near_actors_and_awards.c` | the near-mode actor states and the award objects with their sparks and emitters | <!-- rename:keep -->

## m7-textnames1 r1 (file name, 2.0)

The first source file of st0d renamed (`docs/naming.md` "File names"; `tools/rename.py file`, path-only). A bare `text.c` in an older row of this
file or of `docs/naming/st0d.md` is this file:

| Old | New | Why |
|---|---|---|
| `src/ovl/st0d/text.c` | `src/ovl/st0d/boat_shop_scenes.c` | the Boat Shop's repair, opening and departure scenes and their script actors |
