# m7-solsw5 r1: FUNCTIONAL to MATCHING retries

Promoted **0** functions; **5** misses (the one promotion, st15 `func_801003A0`, was refused in the fix round); **45** untried beyond scoring/history screening (50 total).
A miss means a new source-form probe or new frame-eligibility investigation; it does not mean every unpromoted function was retried.
The four investigations and the refused matched form are below. All source bodies remain exactly at the base revision.
The pass finished before the 22:00 local conversion cutoff; no permuter, compiler-setting change, farm test or local PC test was run.

Base: `a945233aad0779534440ffa7ab14b4fd7b55d6a1` (`a945233aa`). All main pool files retain -G32; overlays retain -G0, resolved through `config/compilers.yaml`.

## Refused promotion (fix round m7-solsw5-fix)

- st15 `func_801003A0`, 256 B: miss. The typed `StgCompoundLinks` cast + reused mask + second pointer local matches (20 differing lines / score 1320 to exact scratch and normal-build MATCH; promotion `a04b8e181`, naming `af1f892d7`, `2260ac072`, `91fa310fd`), but the cast is the refused f38 union form (user ruling 2026-11-03); stays FUNCTIONAL.
- Attempt record: a file-local `StgCompoundLinks` with `PS1_LAYOUT(..., 0x3C)` gave +0x38 a `u32` child-address field, read through `((StgCompoundLinks *)rec)->child38`; a second pointer local `child` beside `obj`; the non-const `lock_clear = ~2` mask local. Reading the same word through a second layout type is the refused form, whatever the type is called.
- The fix round restored master's FUNCTIONAL form (`#ifdef NON_MATCHING` body with one `obj` local and `~2` written directly, `INCLUDE_ASM` on the PS1 side) and removed the type. The `st15_func_801003A0` functest passes as on master.

## New misses

- st0b `func_801048FC` (about 1 active minute): scoped fill `brightness = 0x4210`, const and non-const, under the 11-01 named-constant rule. Const: 10 differing lines, score 60; non-const: 8, score 40, both by-name scratch comparisons, 2076 B. The non-const form fixes the two brightness-initialization lines but still has the f09 toggle-register mismatch and six relocation-only lines. Baseline address-resolved comparison: 6 lines, score 40. Comparison modes differ, so these counts do not claim an eight-to-six improvement. Neither form is exact; original source restored. Prior toggle forms in hard.md:763 were not repeated.
- main `func_8003EEC0` (about 1 active minute): one `const s32 aim_mode = 2` shared by the two mode-2 calls, using the 11-02 no-loop named-constant extension. Still 6 lines, score 225, 712 B. The original call delay-slot choice remains different. Source restored; no prototype or ABI changed.
- st1a `func_80121ED4` (about 1 active minute): combined unsigned-halfword decrement, subsequent independent f09 increment and upper-then-lower clamp. The signed/unsigned corresponding-type access is defined; the independent-field order is covered by the 11-01/02 rulings. Result 31 lines, score 1458, 292/300 B versus baseline 22, score 1650, 300/300 B. Fewer weighted points do not make an exact match or a uniformly closer body. Source restored; prior isolated clamp and pointer-scope probes were not repeated.
- st06 `func_80114988` (about 2 active minutes, evidence only): original frame 0x48 has SVECTOR at +0x10, output VECTOR at +0x28 and unused +0x18..0x27. Examined original functions in its object and the same-overlay `func_8011EEBC` vector candidate. The latter passes +0x18 to Offset_rotate_y and then +0x18/+0x28 to func_80030150, but these accesses establish three words, not an independently proved 16-byte original object. Its fourth C array word cannot supply missing original-asm evidence. No one original sibling's full coverage was established; no frame-pad promotion or source change.

## Pool census

Distances are initial `tools/diff.py FUNC --unit UNIT --nonmatching` results, not new source-form attempts. Singular `1 differing line` results are included. Zero-line device bodies stay FUNCTIONAL. Active minutes are approximate and exclude common build/lint time; 0 means scoring/history screening only. Unchanged rows refer to base commit `a945233aa`.

| Unit/file | Function | Initial lines | Result | Code commit | Active min | Ruling / disposition |
|---|---|---:|---|---|---:|---|
| `src/ovl/st1d/enemy_shots.c` | `Stg_actor_reaction_begin_alt` | 0 | unchanged; untried | `a945233aa` | 0 | D7: single-use reaction address remains refused |
| `src/ovl/st0b/scene_and_near_actors.c` | `func_8010179C` | 0 | unchanged; untried | `a945233aa` | 0 | D10: overlapping link-load spelling remains refused |
| `src/ovl/st0b/scene_and_near_actors.c` | `func_8010295C` | 0 | unchanged; untried | `a945233aa` | 0 | D7: one sub-record pass across calls |
| `src/ovl/st0b/scene_and_near_actors.c` | `func_80103858` | 0 | unchanged; untried | `a945233aa` | 0 | D7: one sub-record pass across a call |
| `src/ovl/st0b/scene_and_near_actors.c` | `func_80104364` | 0 | unchanged; untried | `a945233aa` | 0 | D7: one sub-record pass across calls |
| `src/ovl/st05/roamers_and_spawns.c` | `func_801090AC` | 0 | unchanged; untried | `a945233aa` | 0 | D7: one distinct sub-record field |
| `src/ovl/st05/hoppers_and_offset_actors.c` | `func_8010B438` | 0 | unchanged; untried | `a945233aa` | 0 | D7: one distinct sub-record field |
| `src/ovl/st09/slam_and_throwables.c` | `func_80113878` | 0 | unchanged; untried | `a945233aa` | 0 | D2: position self-stores remain refused |
| `src/ovl/st06/leashed_scene_actors.c` | `func_80114988` | 0 | unchanged; miss | `a945233aa` | 2 | D5: whole-gap sibling coverage not proved |
| `src/ovl/st19/script_actors.c` | `func_80113048` | 1 | unchanged; untried | `a945233aa` | 0 | D7: one sub-record pass across calls |
| `src/ovl/st19/script_actors.c` | `func_80113930` | 1 | unchanged; untried | `a945233aa` | 0 | D7: one sub-record pass across a call |
| `src/ovl/st06/near_actors.c` | `func_8010C0F4` | 2 | unchanged; untried | `a945233aa` | 0 | Overlapping stores are outside independent-store ruling |
| `src/ovl/st06/near_actors.c` | `func_80108F6C` | 3 | unchanged; untried | `a945233aa` | 0 | D7: one distinct sub-record field |
| `src/ovl/st09/slam_and_throwables.c` | `func_80114A18` | 3 | unchanged; untried | `a945233aa` | 0 | Real position views already tried; no oversized-view promotion |
| `src/main/actor_actions.c` | `Actor_stage_reset` | 5 | unchanged; untried | `a945233aa` | 0 | D5: historical zero needs dead copy |
| `src/main/island_map_debug.c` | `func_80062CF0` | 5 | unchanged; untried | `a945233aa` | 0 | Carry-load across unrelated store remains refused |
| `src/main/actor_actions.c` | `func_8003EEC0` | 6 | unchanged; miss | `a945233aa` | 1 | 11-02 named const local: aim_mode probe did not match |
| `src/ovl/st0b/scene_and_near_actors.c` | `func_801048FC` | 6 | unchanged; miss | `a945233aa` | 1 | 11-01 named brightness constant: probe did not match |
| `src/ovl/st05/roamers_and_spawns.c` | `func_8010A9EC` | 6 | unchanged; untried | `a945233aa` | 0 | Real typed shadow already tried; no new form |
| `src/ovl/st06/near_actors.c` | `Stg_actor_shadow_step` | 7 | unchanged; untried | `a945233aa` | 0 | Real typed shadow already tried; no new form |
| `src/ovl/st1a/boss_and_shots.c` | `func_80122DEC` | 8 | unchanged; untried | `a945233aa` | 0 | Keep real callee ABI; prior zero uses devices |
| `src/ovl/st1a/boss_and_shots.c` | `func_80122FA0` | 8 | unchanged; untried | `a945233aa` | 0 | Keep real callee ABI; prior zero uses devices |
| `src/ovl/st0b/scene_and_near_actors.c` | `func_801071D0` | 11 | unchanged; untried | `a945233aa` | 0 | Keep real three-argument row-creator ABI |
| `src/ovl/st06/leashed_scene_actors.c` | `func_80115F34` | 11 | unchanged; untried | `a945233aa` | 0 | D7: early single pass still refused |
| `src/ovl/st19/script_actors.c` | `func_80113460` | 12 | unchanged; untried | `a945233aa` | 0 | D7: early single pass still refused |
| `src/ovl/st1a/boss_and_shots.c` | `func_80122268` | 13 | unchanged; untried | `a945233aa` | 0 | D5: union of sibling slots expressly refused |
| `src/ovl/st03/forest_script_dialog.c` | `func_8010AB8C` | 18 | unchanged; untried | `a945233aa` | 0 | D7: early single-use address still refused |
| `src/ovl/st15/epilogue.c` | `func_801003A0` | 20 | unchanged; miss (refused) | `a945233aa` | 3 | Matching `StgCompoundLinks` cast is the refused f38 union form (11-03); stays FUNCTIONAL |
| `src/ovl/st1a/boss_and_shots.c` | `func_80121ED4` | 22 | unchanged; miss | `a945233aa` | 1 | 11-01/02 independent counter order plus unsigned decrement: no match |
| `src/ovl/st0b/scene_and_near_actors.c` | `func_80105DF4` | 23 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st0b/scene_and_near_actors.c` | `func_801058E4` | 27 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st00/sprite_palette_anim.c` | `func_8011917C` | 27 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/main/actor_actions.c` | `func_80042094` | 29 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st1a/boss_and_shots.c` | `func_80122A24` | 31 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st03/forest_script_dialog.c` | `func_8010AA28` | 32 | unchanged; untried | `a945233aa` | 0 | D7: early single-use address still refused |
| `src/ovl/st06/near_actors.c` | `func_8010A684` | 38 | unchanged; untried | `a945233aa` | 0 | D7: held wait-table address still refused |
| `src/main/actor_actions.c` | `func_800414F0` | 39 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st12/walker_route_actor.c` | `func_80106F28` | 44 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st06/intro_cue_steps.c` | `func_80103438` | 47 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st12/walker_route_actor.c` | `func_80105DA0` | 50 | unchanged; untried | `a945233aa` | 0 | D4: arithmetic zero is outside named-constant allowance |
| `src/ovl/st1a/boss_and_shots.c` | `func_80121968` | 52 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/main/actor_actions.c` | `Actor_seek_target` | 56 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st1a/boss_and_shots.c` | `func_80121C14` | 56 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st1e/sprite_scroll_textures.c` | `func_80102FD8` | 62 | unchanged; untried | `a945233aa` | 0 | Inner-array negative index remains undefined |
| `src/ovl/st1a/boss_and_shots.c` | `func_80120950` | 75 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/main/effect_scale_radial.c` | `Effect_draw_radial_lines` | 79 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/main/effect_scale_radial.c` | `func_800477A0` | 88 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/ovl/st1a/boss_and_shots.c` | `func_801226E4` | 91 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/main/actor_actions.c` | `func_80040818` | 125 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |
| `src/main/effect_scale_radial.c` | `func_80047354` | 153 | unchanged; untried | `a945233aa` | 0 | No new source form selected; existing FUNCTIONAL retained |

## Family copies outside the pool

The census matches both overlay and symbol, avoiding same-address names in unrelated overlays. All listed copies are untouched, including other functions in a pool file. No form was ported for an unmatched member. The promoted st15 member has no family copies.

| Bytes | Pool members | Other members, untouched |
|---:|---|---|
| 552 | `st06:Stg_wander_pick` | `st03:Stg_wander_pick`, `st04:Stg_wander_pick`, `st05:Stg_wander_pick`, `st08:Stg_wander_pick`, `st0a:Stg_wander_pick`, `st0b:Stg_wander_pick`, `st0c:Stg_wander_pick`, `st0d:Stg_wander_pick`, `st0f:Stg_wander_pick`, `st10:Stg_wander_pick`, `st11:Stg_wander_pick`, `st12:Stg_wander_pick`, `st13:Stg_wander_pick`, `st19:Stg_wander_pick`, `st1a:Stg_wander_pick`, `st1b:Stg_wander_pick`, `st1c:Stg_wander_pick` |
| 244 | `st09:func_80113878` | `st00:func_80110070`, `st05:func_80122764`, `st06:func_8011DEA8`, `st0a:func_80112638`, `st0b:func_80111558`, `st13:func_80102C7C`, `st14:func_801107AC`, `shl_05:func_800D935C` |
| 424 | `st12:func_80106F28` | `st03:func_8011137C`, `st05:func_80123878`, `st06:func_8011FC94`, `st08:func_8010B0A0`, `st0c:func_80109974`, `st19:func_8010B64C`, `st1b:func_8010A380` |
| 644 | `st05:func_8010A9EC`, `st06:Stg_actor_shadow_step` | `st0a:Stg_actor_shadow_step`, `st0c:func_80101E90`, `st10:Stg_actor_shadow_step`, `st11:func_801007CC` |
| 472 | `st12:func_80105DA0` | `st03:Stg_intro_step`, `st08:func_80108D18`, `st10:Stg_intro_step`, `st13:func_80110E1C`, `st1b:Stg_intro_step` |
| 388 | `st05:func_8010B438`, `st06:func_80108F6C` | `st0a:func_801029CC`, `st0c:Stg_hopper_chase_player`, `st10:func_80101F5C`, `st11:func_80101218` |
| 180 | `st1d:Stg_actor_reaction_begin_alt` | `st09:Stg_actor_reaction_begin`, `st0e:Stg_actor_reaction_begin`, `st13:Stg_actor_reaction_begin`, `st14:Stg_actor_reaction_begin`, `st1d:Stg_actor_reaction_begin` |
| 116 | `st06:St06_table_cue_actor_update` | `st0b:St0b_variant_script_actor_update`, `st0b:St0b_script_actor_A570_update`, `st0b:St0b_lake_cued_actor_update`, `st17:St17_timed_paired_script_actor_update`, `st17:St17_group_0B_actor_update` |
| 772 | `st1a:func_80120950` | `st03:func_801125F8`, `st05:func_8012478C`, `st0e:Stg_hoverer_chase_player`, `st14:Stg_hoverer_chase_player` |
| 280 | `st06:func_8010C0F4` | `st06:func_8010DD70`, `st06:func_8010E234`, `st06:func_80112F34` |
| 836 | `st09:func_80114A18` | `st00:func_8011085C` |
| 436 | `st1a:func_80122DEC`, `st1a:func_80122FA0` | none |
| 236 | `st05:Stg_turn_relative_to_player` | `st03:Stg_turn_relative_to_player` |
| 236 | `st19:func_80113048` | `st19:func_80114CC0` |

## Questions

None. No form outside a clear ruling was committed as MATCHING. The frame investigation above remains an evidence shortfall, not an asserted exception.
