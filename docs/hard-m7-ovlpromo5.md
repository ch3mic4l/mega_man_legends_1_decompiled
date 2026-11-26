# m7-ovlpromo5 r1

BASE `e8c08a4fd27124e1c6642e2c06e731250d54d054` (Step 0 master merge), lane6, 2026-11-25.
The BASE census after `make expected` contains 86 FUNCTIONAL rows in st00-st0f. Full figures and newest-source pointers are retained in `.team/m7-ovlpromo5-r1-census.tsv`.

## Spawn family

st09 and st0e `Stg_spawn_pass`: 151 / 145 differing lines -> MATCHING (932 bytes each), with master's swfix form and `stgspawnpass.h`.
The map and turn tables are unsized typed extern arrays; the turn index is the masked low nibble (0..15). The IDX dead position copy uses master's `IdxTileView` union. Stores over adjacent halfwords use the existing pair macro. No shortened tables, incompatible word lvalues or new scheduling device.

st09's stage/entry loads must share an array base to match. All five st09 declarations now agree on `extern s8 Game_stage[]`; three existing MATCHING functions spell their unchanged stage-byte reads as `Game_stage[0]`. These are declaration dependencies, not body repairs. The existing `stg_spawn_pass` fixture supplies stage and entry as adjacent synthetic RAM bytes, exercises all seven overlay copies, and restores RAM and scratchpad. The three other functions retain byte-identical assembly; the fixture does not execute those three bodies.

st09 `Stg_spawn_pass_class21`: 180 -> MATCH in a scratch/in-place probe (924 bytes), **not promoted**. Its signed whole kind byte indexes before the turn-table symbol for negative values. A two-object typed turn array matches but does not establish a legal C array extent for those negative indices. Restored the FUNCTIONAL body; this is not the normal nibble-indexed shared form. No shared header change retained.

The section rule applies: file-level branch-change results are retained in `.team/m7-ovlpromo5-r1-branch-files.txt`; unrelated call renames do not exclude a row. After each family commit branchclash decides section conflicts. st0d `Stg_camera_scene_step` remains excluded while decomp's body rename is live; st00 `Stg_scaling_object_init` remains FUNCTIONAL by user instruction.

## Prior review P3

The complete inherited FAKEMATCH findings for the previous task are in `.team/m7-ovlpromo4-r1-fakematch.txt`; this includes the sites after st0c omitted by that report's prose list. The new report links the complete output.

## Extent audit

The two production turn tables are four 4-byte rows before the next dispatch-table symbol. A read-only ELF scan of all 39 map entries in each overlay reaches five unique spawn lists, 25 non-terminator rows each, with kind low nibbles exactly {0,1,2,3}; thus the production reads stay within those four rows. The retained scan script/output are `.team/m7-ovlpromo5-r1-spawn-extents.py` / `.txt`. The existing fixture deliberately supplies sixteen synthetic rows for all 0..15 low nibbles; those synthetic addresses and extents match that test's storage. This does not claim that an arbitrary altered production nibble >3 would stay in the production table. The class21 whole signed-byte access does not have this four-row guarantee and remains FUNCTIONAL. The shared header and prior master review use the unsized extern form; no `[4]` bound was introduced.

## Retry evidence and dispositions

Figures before are the linked BASE census. Figures after marked scratch are unapplied probes; they are not new production scores. The required watch and scroll historical improvements were by-name figures (70, 87), not linked figures (74, 100); both are recorded explicitly. The pool probes proceed in increasing BASE figure order after the mandated family and three retries. Logs: `.team/m7-ovlpromo5-r1-{track-probes-retry,near-probes-retry,small-probes,small2,damage-probes,launch3,countdown,gate,pool-probes,pool-probes-rest}.txt`. The pool extractor initially missed a u8 return type at the final gate row; it was corrected and that row completed. No legal 1–4-line near-miss emerged: such low figures retained devices, UB or entry-boundary issues, so no farm permuter job was submitted.

Measured tries are labeled separately from read-only refusal triage and prior-attempt threshold skips. All 86 BASE rows are below; 2 promoted (1,864 B), 84 retained FUNCTIONAL. No row was excluded as not-functional at BASE.

## Dispositions

| function | disposition | figure before -> after | note |
|---|---|---|---|
| st00 `Stg_entry_setup` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Carry/frame form refused; st07 also reads area 7 past its seven-word table into the next symbol; no new legal form. |
| st00 `Stg_slot_hit_reaction` | kept FUNCTIONAL (triage) | 1 -> 1 | D10/D16/D7 remain; byte match would not resolve the incompatible accesses and scheduling devices. |
| st00 `Stg_interactive_object_state` | kept FUNCTIONAL (triage) | 41 -> 41 | Cancelling arithmetic/device form remains; no device-free replacement found in triage. |
| st00 `Stg_step_sequences_ab` | kept FUNCTIONAL (measured) | 40 -> 40 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st00 `Stg_step_sprite_sequences` | kept FUNCTIONAL (measured) | 35 -> 35 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st00 `Stg_step_sprite_sequences_alt` | kept FUNCTIONAL (measured) | 35 -> 35 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st00 `Stg_jump_toward_player_step` | kept FUNCTIONAL (measured) | 13 -> 13 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st00 `Stg_watch_update` | kept FUNCTIONAL (triage) | 105 -> 105 | Prior promo4 retry at 105; threshold not met; unchanged. |
| st00 `Stg_tile_trigger_wait` | kept FUNCTIONAL (triage) | 26 -> 26 | Previously refused frame form; unchanged, no allowed replacement found. |
| st00 `Stg_scaling_object_init` | kept FUNCTIONAL (triage) | 6 -> 6 | Explicit user instruction: stays FUNCTIONAL; not edited. |
| st00 `St00_place_at_actor_point` | kept FUNCTIONAL (triage) | 1 -> 1 | Overlapping matrix/position record access at +0x18 still needs a real whole-kind layout; no pad-prefixed view. |
| st00 `Stg_breakable_tip_over` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Inherited matching device/overlap form; kept FUNCTIONAL. |
| st00 `St00_palette_anim_step` | kept FUNCTIONAL (measured) | 26 -> 26 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st02 `Stg_scene_phase_step` | kept FUNCTIONAL (triage) | 10 -> 10 | One-use pointer/frame device remains; no allowed replacement. |
| st02 `Stg_scene_step_start` | kept FUNCTIONAL (measured) | 42 -> 42 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st02 `Stg_step_sequences_ab` | kept FUNCTIONAL (measured) | 46 -> 46 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st02 `Stg_step_sequences_cd` | kept FUNCTIONAL (measured) | 46 -> 46 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st02 `Stg_init_sequence_actor_cd` | kept FUNCTIONAL (triage) | 2 -> 2 | Current 2-line form uses an incompatible three-argument call and a pad-prefixed +0x140 view; ordinary call is 4 lines but does not repair the view. No eligible farm near-miss. |
| st03 `St03_step_area_2_scene_select` | kept FUNCTIONAL (measured) | 37 -> 37 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st03 `func_8010D3E4` | kept FUNCTIONAL (triage) | 1 -> 1 | 28-byte target includes a shared next-entry/delay-slot boundary; C is 32 bytes. No semantic repair or legal farm input. |
| st03 `Stg_face_near_obj_step` | kept FUNCTIONAL (triage) | 16 -> 16 | Alias/entry-boundary issue remains; previously tried, no fresh lever. |
| st03 `Stg_route_turn_advance` | kept FUNCTIONAL (measured) | 24 -> 24 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st04 `St04_step_face_player_message` | kept FUNCTIONAL (triage) | 71 -> 71 | Prior promo3 retry; BASE not <=10 and not >5 better than prior figure; unchanged. |
| st05 `Stg_run_turn_countdown` | kept FUNCTIONAL (measured, refused) | MATCH -> MATCH original; 51 legal scratch | Original byte match uses D2 cancellation/empty case. Two-field turn-tail view without those devices measured 55 lines (F1 best 51); no promotion. |
| st05 `Stg_update_paired_actor` | kept FUNCTIONAL (triage) | 114 -> 114 | Prior promo4 retry; threshold not met; inherited D16 remains. |
| st05 `Stg_init_support_choice_actor` | kept FUNCTIONAL (measured) | 28 -> 28 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. The pre-existing direct position copy may overlap; no promotion. |
| st05 `St05_step_tossed_bounce` | kept FUNCTIONAL (measured) | 12 -> 12 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st05 `St05_init_landing_actor` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Matching form retains one-use pointer/raw +0x440 overlap; no legal replacement. |
| st05 `Stg_landing_sequence_step` | kept FUNCTIONAL (triage) | 20 -> 20 | D10/D9 remain; no device-free replacement found in triage. |
| st05 `St05_step_dash_to_point_face_player` | kept FUNCTIONAL (measured) | 27 -> 27 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st05 `St05_step_ground_wave` | kept FUNCTIONAL (triage) | 1 -> 1 | One-line form reaches null+0x24 and reuses a local as trig result/address; unsafe, no farm input. |
| st05 `Stg_spawn_player_orbit_shot` | kept FUNCTIONAL (triage) | 5 -> 5 | Refused frame/device form remains. |
| st05 `Stg_route_choose_move_state` | kept FUNCTIONAL (triage) | 73 -> 73 | Prior promo4 retry; threshold not met; no new body applied. |
| st05 `Stg_route_check_entry` | kept FUNCTIONAL (measured) | 10 -> 10 | Width, expression and actual-statement F1 retries: best 10 linked lines, unchanged. |
| st05 `Stg_track_place_record` | kept FUNCTIONAL (triage) | 23 -> 23 | Same 23-line family gap; st08 has refused self-store form; no new allowed body applied. |
| st05 `Stg_hit_spin_step` | kept FUNCTIONAL (triage) | 74 -> 74 | Prior promo4 retry; threshold not met; no new body applied. |
| st05 `St05_test_gate_crossed` | kept FUNCTIONAL (measured) | 49 -> 49 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. Newest swpromo1 nested-tail form was 38 lines; nested-type and multi-field tail-pointer reconstructions in this run both measured 49, so the documented prior 38 remains the best scratch figure (not reproduced). See the gate log. |
| st05 `St05_set_message_value_by_count` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Original byte match retains refused D8/R3 form; unchanged. |
| st05 `St05_step_message_35` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Original byte match retains refused D8/R3 form; unchanged. |
| st06 `St06_step_intro` | kept FUNCTIONAL (triage) | 47 -> 47 | D16 retained; newest swpromo1 direct-player form was 18 lines (not applied); no new safe form attempted. |
| st06 `Stg_path_mover_step` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Original byte match retains D6 frame gap; unchanged. |
| st06 `Stg_linked_slot_create` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Original byte match retains narrow copy/parameter form; unchanged. |
| st06 `Stg_route_check_entry` | kept FUNCTIONAL (measured) | 6 -> 6 | Width, expression and actual-statement F1 retries: best 6 linked lines, unchanged. |
| st06 `Stg_track_place_record` | kept FUNCTIONAL (measured) | 66 -> 23 scratch | Required promo4 two-field donor form: 23 lines; F1 variants 24–33; no production edit. |
| st06 `St06_step_damage_and_death_fx` | kept FUNCTIONAL (measured) | 6 -> 6 | Narrow/random shift, counter and F1 forms: best 6 lines (target sign-extension pair still differs). |
| st07 `Stg_entry_setup` | kept FUNCTIONAL (triage) | 9 -> 9 | Carry/frame form refused; st07 also reads area 7 past its seven-word table into the next symbol; no new legal form. |
| st08 `Stg_update_score_scene` | kept FUNCTIONAL (triage) | 140 -> 140 | Live other-branch body work; no edit (branch-changed). |
| st08 `Stg_update_bouncing_actor` | kept FUNCTIONAL (triage) | 3 -> 3 | D7 one-use pointer remains; no legal 1–4-line input. |
| st08 `Stg_route_check_entry` | kept FUNCTIONAL (measured) | 6 -> 6 | Width, expression and actual-statement F1 retries: best 6 linked lines, unchanged. |
| st08 `Stg_track_place_record` | kept FUNCTIONAL (triage) | 23 -> 23 | Same 23-line family gap; st08 has refused self-store form; no new allowed body applied. |
| st09 `St09_init_ground_offset_actor` | kept FUNCTIONAL (triage) | 6 -> 6 | Carry temp remains; no legal 1–4-line input. |
| st09 `Stg_init_actor_with_children` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Original byte match retains D16 word-over-halfwords; unchanged. |
| st09 `Stg_slot_hit_reaction` | kept FUNCTIONAL (triage) | 1 -> 1 | D10/D16/D7 remain; byte match would not resolve the incompatible accesses and scheduling devices. |
| st09 `Stg_interactive_object_state` | kept FUNCTIONAL (triage) | 41 -> 41 | Cancelling arithmetic/device form remains; no device-free replacement found in triage. |
| st09 `Stg_actor_init` | kept FUNCTIONAL (measured) | 25 -> 25 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. Inherited +0x378 word-over-halfwords also prevents promotion. |
| st09 `Stg_enemy_hit_step` | kept FUNCTIONAL (triage) | 4 -> 4 | Frame device plus inherited incompatible access remains; no legal 1–4-line input. |
| st09 `Stg_jump_toward_player_step` | kept FUNCTIONAL (triage) | 3 -> 3 | Three-line st09 form depends on cross-record effect view; no fake view introduced. st00 base/F1 retries do not improve 13. |
| st09 `Stg_watch_update` | kept FUNCTIONAL (triage) | 105 -> 105 | Prior promo4 retry at 105; threshold not met; unchanged. |
| st09 `Stg_tile_trigger_wait` | kept FUNCTIONAL (triage) | 26 -> 26 | Previously refused frame form; unchanged, no allowed replacement found. |
| st09 `Stg_spawn_pass_class21` | kept FUNCTIONAL (measured, refused) | 180 -> 0 scratch, refused | 924 B linked match not promoted: signed whole kind byte can index before turn-table symbol. Restored original body; stage-byte dependency fixed. |
| st09 `Stg_spawn_pass` | MATCHING | 151 -> 0 linked | 932 B; shared swfix form; typed map/turn rows, IDX union and defined halfword pair stores; fixture registered. |
| st0a `Stg_launch_from_third_point` | kept FUNCTIONAL (triage) | 6 -> 6 | st0a retains D16; st0c ordinary callee-name correction improves 7 -> 6 only in scratch; F1 alternatives worse. |
| st0a `Stg_track_player_pitch` | kept FUNCTIONAL (triage) | 17 -> 17 | D7 remains; no new legal form. |
| st0a `Stg_woods_boss_step_circle` | kept FUNCTIONAL (triage) | 4 -> 4 | D15 carry form remains; no legal 1–4-line input. |
| st0b `St0b_step_cued_jitter` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Original byte match retains D10 alias/device; unchanged. |
| st0b `Stg_update_multi_part_actor` | kept FUNCTIONAL (triage) | 6 -> 6 | D16 remains; no new legal form. |
| st0b `Stg_waypoint_component_step` | kept FUNCTIONAL (measured) | 27 -> 27 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st0b `St0b_step_turret_sweep_fire` | kept FUNCTIONAL (measured) | 23 -> 23 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st0b `Stg_aim_state_start` | kept FUNCTIONAL (measured) | 22 -> 22 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st0b `Stg_fx_spawn_radial_burst` | kept FUNCTIONAL (triage) | 72 -> 72 | Prior promo3 retry; threshold not met; unchanged. |
| st0b `Stg_draw_slot_pair_spiral` | kept FUNCTIONAL (triage) | 145 -> 145 | Prior promo3 retry; threshold not met; unchanged. |
| st0b `Stg_lake_trigger_row_reached` | kept FUNCTIONAL (triage) | 7 -> 7 | Refused frame form remains. |
| st0b `Stg_scroll_vram_strips` | kept FUNCTIONAL (measured) | 100 -> 100 linked / 87 by-name scratch | Required promo4 form; packet scope/store and height reload variants do not improve; no production edit. |
| st0c `Stg_launch_from_third_point` | kept FUNCTIONAL (measured) | 7 -> 6 scratch | st0a retains D16; st0c ordinary callee-name correction improves 7 -> 6 only in scratch; F1 alternatives worse. |
| st0c `Stg_track_player_pitch` | kept FUNCTIONAL (triage) | 17 -> 17 | D7 remains; no new legal form. |
| st0c `Stg_route_turn_advance` | kept FUNCTIONAL (measured) | 24 -> 24 | Current body and actual-store F1 alternatives measured; no lower linked figure retained; scratch only. |
| st0d `Stg_aim_state_start` | kept FUNCTIONAL (triage) | 22 -> 22 | No new allowed form found; inherited figure retained. |
| st0d `Stg_camera_scene_step` | kept FUNCTIONAL (triage) | 200 -> 200 | Explicit brief exclusion while decomp Fade_start_task body rename is live; branch-change evidence retained. |
| st0d `Stg_draw_slot_pair_spiral` | kept FUNCTIONAL (triage) | 128 -> 128 | Prior promo3 retry; threshold not met; unchanged. |
| st0e `Stg_title_controller_init` | kept FUNCTIONAL (triage) | MATCH -> MATCH | D14/D7 and bounded 24-entry lookup remain; no legal replacement. |
| st0e `Stg_watch_update` | kept FUNCTIONAL (measured) | 82 -> 74 linked / 70 by-name scratch | Required promo4 form; explicit edge expressions and narrow code variants worsen it; no production edit. |
| st0e `Stg_init_entry_object` | kept FUNCTIONAL (triage) | MATCH -> MATCH | D5/D7/narrow form remains; no legal replacement. |
| st0e `Stg_row_spawn_walk` | kept FUNCTIONAL (triage) | MATCH -> MATCH | Original byte match retains one-use narrow latch/copy; no legal replacement. |
| st0e `Stg_spawn_pass` | MATCHING | 145 -> 0 linked | 932 B; shared swfix form; typed map/turn rows, IDX union and defined halfword pair stores; fixture registered. |
| st0e `Stg_fx_spawn_radial_burst` | kept FUNCTIONAL (triage) | 133 -> 133 | Prior promo3 retry; threshold not met; unchanged. |
| st0e `Stg_fx_sparks_update` | kept FUNCTIONAL (triage) | 103 -> 103 | Prior promo4 triage and promo2fix refusal: by-value aggregate pads are not defined; no new allowed form. |
