# FUNCTIONAL ruling census and one-function queue

Inventory BASE: `482af0b8bab725bc05b893ece5b48e946deb3d39` (Step 0, master already merged). Worktree `MML1-swfix`, branch `swfix`. This is a read-only census of recorded comparisons, not a conversion retry. No game C, fixture, compiler setting or promotion was changed.

`tools/progress.py` supplies **248 FUNCTIONAL rows / 200,060 expected bytes**. Identity is unit plus function, never a stage-family name alone. The fix-round audit searched all 248 rows as complete identifiers using the current name, the address-based `func_XXXXXXXX` name from the unit symbol file, and earlier function names in `docs/naming/` (503 distinct per-row identifier searches), in every `docs/hard/*.md` except this census and in `docs/fakematch-census.md`. Naming-row parameter/local names are excluded. Every positive family hit was checked for its actual unit. The search script and all hits are retained in `.team/m7-fnlcensus1fix1-r1-alias-audit.py` and `.team/m7-fnlcensus1fix1-r1-alias-audit.json`. Existing linked figures are transcribed, not rerun. A matching size, a low standalone score, or a match in another family unit is insufficient evidence of a linked match. The full coverage ledger below records every disposition, including negative searches.

Rule labels retain their source context: compiler D1 and rotation D1 are different rulings; fnlmain8 R1/R2/R3 are proposals, not admissions. Each census row has one primary grouping below so totals are additive; its other blockers remain in the rule cell. One admitted device does not resolve bounds, undefined behavior, caller contracts or fixture obligations.

## Recorded refused exact forms

Historical exact forms remain useful ruling evidence even where a newer compatible attempt is nonzero. A positive row means the log records byte identity or linked MATCH, never that the body is safe or promotable. The primary group selects one summary bucket; every blocker in the rule cell still applies. M1 includes the interactive family's historical cast/store/carry devices; admitting cancellation alone would not close those rows.

| ID | Unit:function | Bytes | Primary group | Refusing rule | Form | Recorded evidence |
|---|---|---:|---|---|---|---|
| F001 | `logo/main_80011A64:Logo_fade_setup` | 480 | M34 | M34/M27/P5 | Word stores across separately declared scene/step bytes; missing high-byte ownership. | [hard-m7-fnltriage1.md:67](hard-m7-fnltriage1.md#pool) |
| F003 | `main/game:Boot_start_title_task` | 64 | D1 compiler | D1 (compiler gate) | Per-symbol absolute_extern compiler setting; full-image match does not admit a setting change. | [hard-m7-fnlmain5.md:30](hard-m7-fnlmain5.md#linked-base-inventory-and-root-causes) |
| F019 | `main/cd_loader:Sound_stop_used_slots` | 168 | P5 | P5; fnlmain8 R3 bounds | Empty do-while form walks the sequence pointer to +0x24 past its 32-byte table. | [hard-m7-promo4.md:32](hard-m7-promo4.md#stay-functional-item-1-files-no-branch-changes) |
| F025 | `main/cd_loader:Cd_supervise` | 336 | M6 | M6; compiler D1 ruling | Scalar extern in place of the real array extent. | [hard-m7-fnlmain4.md:72](hard-m7-fnlmain4.md#findings-in-inventory-order) |
| F043 | `main/world_draw:Actor_draw_all` | 500 | M27 | M27/RB3 | Numeric timer address substituted for the symbolic extern. | [hard-m7-fnlmain3.md:14](hard-m7-fnlmain3.md#main-renderer-functional-retry-m7-fnlmain3-r1) |
| F057 | `main/camera:Camera_build_orbit_matrix` | 880 | R1 aliases | fnlmain8 R1; M6/P5 | Assembly-symbol alias views of three-halfword globals as complete vectors. | [hard-m7-fnlmain8.md:50](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F059 | `main/camera:Camera_scene_step` | 2616 | R2 residue | fnlmain8 R2; P5/P10 | PS1_RESIDUE on the fourth probe-input word plus a half-pair read; the real callee reads that word. | [hard-m7-fnlmain8.md:33](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F065 | `main/stage_fx:Stage_effect_pickup_test` | 296 | P5 | P5 | Read across Pickup_reach and the next separately declared table object. | [hard-m7-fnlmain8.md:28](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F073 | `main/collide_moji_hud:Map_probe_trigger_part` | 696 | RB3 snapshot | RB3/P5; fnlmain9 proposal | Overlap-safe PC snapshot macro plus unadmitted one-iteration multi-statement reload boundary. | [hard-m7-fnlmain9.md:28](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F077 | `main/collide_moji_hud:Map_wall_resolve_diagonal` | 724 | M1 | M1/P13 | Cancelled dx increment/decrement changes scheduling. | [hard-m7-fnlmain6.md:11](hard-m7-fnlmain6.md#main-functional-pass-6) |
| F087 | `main/collide_moji_hud:Moji_cmd_call_selected` | 112 | P5 call | P5/M11 incompatible callee | Scratch whole-build match changes all 53 declarations and the real void definition to s32; caller never consumes a defined return. | [hard-m7-retry22e.md:15](hard-m7-retry22e.md#m7-retry22e-r1-main-functional-retries-smallest-first-farmhits); [hard-m7-calleetype1.md:7](hard-m7-calleetype1.md#m7-calleetype1--callee-prototypes-in-near-matches) |
| F100 | `main/memcard_save:Score_records_init` | 396 | M34 | M34; cast-word ruling | Typed a/zero fields mixed with flat u32 indices over b/c across Rec16 objects; whole-build byte identity does not admit that view. | [hard-m7-cgen1b.md:19](hard-m7-cgen1b.md#m7-cgen1b-r1-codegen-census-retries-functriage1-blocker-class-codegen--codegenptrorder); [hard-m7-cgen1b.md:53](hard-m7-cgen1b.md#m7-cgen1b-r2-review-fixes) |
| F103 | `main/shadow:func_8002C8CC` | 324 | P5 | P5/M6 (object bounds/alias) | Scalar count extern permits GCC 12/13 to reorder a store across the overlapping actor halfword read. | [hard-m7-mainpromo3.md:12](hard-m7-mainpromo3.md#pool-7-rows) |
| F106 | `main/model_tables:Table_copy_row8` | 76 | D10 frame | D10; M14/M39/P3 | Refused frame-sibling form of the eight-byte row copy. | [hard-m7-fnlmain8.md:16](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F113 | `main/model_tables:Table_lookup_entry` | 444 | M27 | M27; fnlmain8 R3 | Absolute ENTRY_NOT_FOUND_TRAP word store; addr-across-call itself is already admitted. | [hard-m7-fnlmain8.md:27](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F114 | `main/pool_bearing:Pool_flush_pending_frees` | 328 | R1 aliases | fnlmain8 R1; M6/P5 | Scalar assembly-symbol aliases replace an owning array view. | [hard-m7-fnlmain8.md:51](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F121 | `main/fog_chase:Actor_test_pool_room` | 244 | R1 aliases | fnlmain8 R1; P5/M6 | Typed pool alias plus four word aliases over byte counters. | [hard-m7-fnlmain8.md:53](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F122 | `main/request_screen_fx:Player_step_request` | 704 | P5 | P5 (bound-overrun) | Unchecked request byte indexes a 16-byte hold-off table. | [hard-m7-fnlmain8.md:17](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F123 | `st00/stage_entry_and_intro_cues:Stg_entry_setup` | 524 | M27 | M27/P5 | Absolute rectangle access and hand word read bypass the real extern. | [hard-m7-fnlstage6.md:9](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F124 | `st00/interactive_objects:Stg_interactive_object_state` | 1080 | M1 | M1/D10/M34; interactive-family devices | Historical st00 donor was MATCHING; cast word store over PL_WORK bytes and carried state temp were refused. Family cancellation is an additional blocker, not sole proof of identity. | [hard-m7-stagerule1.md:113](hard-m7-stagerule1.md#census); [hard-m7-fakematch3.md:21](hard-m7-fakematch3.md#m7-fakematch3-the-unwritten-pad-ruling-and-the-matching-siblings-that-hold-forms-refused-since-swfix-2026-11-16) |
| F131 | `st00/ruin_objects:Stg_scaling_object_init` | 224 | M26 | M26/M33; named retention ruling | Plain field read moved above independent stores without an intervening call. | [hard-m7-neonmatch1.md:7](hard-m7-neonmatch1.md#st00-stg_scaling_object_init-the-neon-statement-order-m7-neonmatch1) |
| F132 | `st00/ruin_objects:Stg_breakable_tip_over` | 432 | D1 rotation | D1 (rotation-only MATRIX); P5 | Rotation-only MATRIX view extends into live translation storage. | [hard-m7-fnlstage6.md:10](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F138 | `st02/opening_flight_scene:Stg_init_sequence_actor_cd` | 132 | P5 call | P5/M11/M16 | Extra callback argument through an incompatible declaration of the real two-argument callee. | [hard-m7-fnlstage3.md:26](hard-m7-fnlstage3.md#stage-functional-retry-3-st00-through-st07) |
| F142 | `st04/area_spawns_and_near_actors:St04_step_player_message_scene` | 548 | P5 call | P5/M11/M34 | Incompatible UI callback type and hand cue-word read. | [hard-m7-fnlstage6.md:11](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F144 | `st05/vertical_scene_actors:Stg_run_turn_countdown` | 304 | M1 | M1; D2 (countdown ruling) | Cancelled countdown-pointer motion, including an intermediate pointer outside the object. | [hard-m7-fnlstage6.md:12](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F146 | `st05/leashed_route_actors:Stg_init_support_choice_actor` | 324 | P5 | P5 (partial-overlap UB) | Direct struct assignment where the fixture witnesses partial source/destination overlap. | [hard-m7-fnlstage3.md:43](hard-m7-fnlstage3.md#stage-functional-retry-3-st00-through-st07) |
| F150 | `st05/stage_objects:Stg_spawn_player_orbit_shot` | 368 | D10 stores | D10/M1 | Unconsumed transient unscaled vertex writes before replacing them with scaled values. | [hard-m7-fnlstage6.md:21](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F154 | `st05/trial_opening:St05_set_message_value_by_count` | 204 | P5 | P5/M31/M26 | Unrestricted signed price indices and a frame gap justified only by another unit. | [hard-m7-fnlstage6.md:14](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F155 | `st05/timed_trial:St05_step_message_35` | 432 | P5 | P5/M6 | Mid-record extern or indexing outside the 15-record C array. | [hard-m7-fnlstage6.md:15](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F157 | `st06/path_movers_and_talkers:Stg_path_mover_step` | 1232 | D6 | D6/P5 | Write-only local plus an unchecked goal index. | [hard-m7-fnlstage6.md:16](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F158 | `st06/flyers_and_routes:Stg_linked_slot_create` | 276 | P13 | P13/M27 | Narrowed entry parameters lack complete caller proof; old peer view also unresolved. | [hard-m7-fnlstage6.md:17](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F161 | `st07/attract_demo:Stg_entry_setup` | 348 | P5 | P5 (bound-overrun) | Area seven reads word seven of a seven-word backdrop table. | [hard-m7-framesib2.md:12](hard-m7-framesib2.md#m7-framesib2-r1-lane6-frame-sibling-and-carry-temp-rows-allowed-devices-edited-bodies) |
| F165 | `st09/ground_attacker:St09_init_ground_offset_actor` | 356 | M34 | P5/M34 | Effect word aliases lack an owning allocation and signed-address range proof. | [hard-m7-fnlstage7.md:27](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F166 | `st09/kind_actors:Stg_init_actor_with_children` | 968 | M34 | RB3/P5; packed-copy ruling | Packed four-byte stores and negative-index allocation need honest ownership. | [hard-m7-fnlstage7.md:9](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F167 | `st09/kind_actors:Stg_slot_hit_reaction` | 576 | P5 call | RB3/P5/M11 | Old overlapping vector aliases do not establish complete callee inputs. | [hard-m7-fnlstage4.md:32](hard-m7-fnlstage4.md#stage-functional-hand-pass-st08st13) |
| F168 | `st09/ground_objects:Stg_interactive_object_state` | 1080 | M1 | M1/D10; interactive-family devices | Historical MATCHING st00 donor copy, demoted for early read/address and scheduling stores; newer production comment records cancelling arithmetic and carried state. | [hard-m7-devsweep2.md:372](hard-m7-devsweep2.md#table-every-function-changed-by-a-code-commit); [hard-m7-farmhits23.md:47](hard-m7-farmhits23.md#m7-farmhits23-farmhits-lane-r1-st09-st0e-st14); [hard-m7-fnlstage7.md:47](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F169 | `st09/ground_objects:Stg_actor_init` | 300 | M34 | M34/P5 | Private full-word overlays over real halfword/byte fields. | [hard-m7-fnlstage7.md:43](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F170 | `st09/ground_objects:Stg_enemy_hit_step` | 384 | P5 call | RB3/P5/M11 | Hit-tail match needs complete vectors including pad read by the callee. | [hard-m7-fnlstage7.md:20](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F174 | `st09/tile_triggers_and_shootables:Stg_spawn_pass_class21` | 924 | P5 | P5/M6 | Scratch/in-place MATCH uses a two-object typed turn array with negative kind indices outside its legal extent. | [hard-m7-ovlpromo5.md:13](hard-m7-ovlpromo5.md#spawn-family) |
| F177 | `st0a/woods_boss:Stg_woods_boss_step_circle` | 1092 | P5 call | RB2/P5 | Private fourth-word call/record layout has no complete caller proof. | [hard-m7-fnlstage7.md:22](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F178 | `st0b/scene_and_near_actors:St0b_step_cued_jitter` | 200 | M34 | D2 (scalar-word alias); P5/M34 | Scalar word alias over the jitter fields. | [hard-m7-fnlstage7.md:10](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F182 | `st0b/effects_and_shots:Stg_aim_state_start` | 372 | M37 R2 | M37 R2; 2026-11-29 retention ruling | Duplicate position-address stack stores exceed the admitted aggregate-local chain. | [hard-m7-fnlstage7.md:36](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F183 | `st0b/effects_and_shots:Stg_fx_spawn_radial_burst` | 520 | D17 | D17 (ps1-split dominance) | Union row pointer assigned in disjoint arms has no dominating whole set recognized by the split rule. | [hard-m7-ovlpromo3.md:73](hard-m7-ovlpromo3.md#kept-functional) |
| F185 | `st0b/lake_encounter:Stg_lake_trigger_row_reached` | 316 | P13 narrow local | P13; narrow-local ruling | Player-first comparisons plus s16 hit give linked MATCH and whole-build byte identity; asm provides no width evidence for this Boolean local. | [hard-m7-censusnear2.md:35](hard-m7-censusnear2.md#rows-worked); [hard-m7-exclretry1.md:60](hard-m7-exclretry1.md#carried-correction-st0b-func_80117b14-linked-comparison) |
| F189 | `st0d/boat_shop_scenes:Stg_aim_state_start` | 372 | M37 R2 | M37 R2; 2026-11-29 retention ruling | Duplicate position-address stack stores exceed the admitted aggregate-local chain. | [hard-m7-fnlstage7.md:37](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F192 | `st0e/switches_and_objects:Stg_init_entry_object` | 1084 | D1 rotation | P5/D1/P13/M31 | Narrow copy, frame/layout dependency and overlapping rotation-only MATRIX output. | [hard-m7-fnlstage11.md:14](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F193 | `st0e/switches_and_objects:Stg_fx_spawn_radial_burst` | 520 | D17 | D17 (ps1-split dominance) | Union row pointer assigned in disjoint arms has no dominating whole set recognized by the split rule. | [hard-m7-ovlpromo3.md:73](hard-m7-ovlpromo3.md#kept-functional) |
| F194 | `st0e/switches_and_objects:Stg_fx_sparks_update` | 864 | D17 | P2/D17 | By-value SVECTOR pads are unwritten; PS1_RESIDUE member writes do not provide a whole dominating set (hand scratchpad cast also refused). | [hard-m7-ovlpromo2.md:88](hard-m7-ovlpromo2.md#fix-round-m7-ovlpromo2fix-r1) |
| F200 | `st13/objects_and_actors:Stg_init_entry_object` | 1084 | D1 rotation | P5/D1/P13/M31 | Narrow copy, frame/layout dependency and overlapping rotation-only MATRIX output. | [hard-m7-fnlstage11.md:15](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F203 | `st13/objects_and_actors:Stg_actor_variant_step` | 2324 | P5 call | P5/RB3/M11 | Private variant match requires complete bearing/pad layout and callee/caller contracts. | [hard-m7-fnlstage7.md:38](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F205 | `st13/objects_and_actors:Stg_enemy_hit_step` | 384 | P5 call | P5/RB3/M11 | Private paired-vector match omits proof of the callee pad read. | [hard-m7-fnlstage11.md:18](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F207 | `st14/stage_objects:Stg_init_entry_object` | 1084 | D1 rotation | P5/D1/P13/M31 | Narrow copy, frame/layout dependency and overlapping rotation-only MATRIX output. | [hard-m7-fnlstage11.md:16](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F208 | `st14/stage_objects:Stg_fx_sparks_update` | 864 | D17 | P2/D17 | By-value SVECTOR pads are unwritten; PS1_RESIDUE member writes do not provide a whole dominating set (hand scratchpad cast also refused). | [hard-m7-ovlpromo2.md:88](hard-m7-ovlpromo2.md#fix-round-m7-ovlpromo2fix-r1) |
| F209 | `st14/interactive_and_patrol_actors:Stg_actor_init` | 300 | M34 | M34 (computed word with literal zero) | Earlier computed-word macro combines real computed fields with a literal zero; newer ordinary aligned aggregates await validation. | [hard-m7-fnlstage8.md:30](hard-m7-fnlstage8.md#stage-functional-pass-8) |
| F214 | `st17/point_actors_shots:St17_init_random_drift_motion` | 668 | P13 | P13/P5; P-Q1 signed-copy coverage | Earlier exact signed copy uses hand width-changing stores; newer named-field exact form still needs source-extreme and negative tests. | [hard-m7-fnlstage11.md:77](hard-m7-fnlstage11.md#ruling-proposals-and-private-matches) |
| F218 | `st19/near_actors_and_gun_foes:St19_step_point_fx_then_flag` | 440 | M34 | M33/M34/M35 | Kind-owned byte selector view hides the high byte of an actual halfword rand store at +0x360. | [hard-m7-fnlstage11.md:81](hard-m7-fnlstage11.md#ruling-proposals-and-private-matches) |
| F220 | `st1a/title_sequence:Stg_transition_step` | 532 | P5 | P5/RB3 | Slot-zero free assumes an authored non-null invariant not established by synthetic samples. | [hard-m7-fnlstage11.md:11](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F221 | `st1a/ground_actors:Stg_interactive_object_state` | 1080 | M1 | M1/D10; interactive-family devices | Historical MATCHING st00 donor copy, demoted for early read/address and scheduling stores; carried next-state byte also has an explicit refusal. | [hard-m7-devsweep2.md:436](hard-m7-devsweep2.md#table-every-function-changed-by-a-code-commit); [hard-m7-retry1a.md:21](hard-m7-retry1a.md#retried-still-functional) |
| F222 | `st1a/ground_actors:Stg_actor_init` | 300 | M34 | M34 (computed word with literal zero) | Earlier computed-word macro combines real computed fields with a literal zero; newer ordinary aligned aggregates await validation. | [hard-m7-fnlstage8.md:33](hard-m7-fnlstage8.md#stage-functional-pass-8) |
| F229 | `st1a/boss_and_shots:Stg_colour_fade_step` | 436 | P5 call | P5/M11 | Changes a real void callee to an integer-return declaration. | [hard-m7-stperm4.md:40](hard-m7-stperm4.md#candidate-decisions-and-linked-evidence) |
| F230 | `st1a/boss_and_shots:Stg_colour_fade_step_alt` | 436 | P5 call | P5/M11 | Changes a real void callee to an integer-return declaration. | [hard-m7-stperm4.md:41](hard-m7-stperm4.md#candidate-decisions-and-linked-evidence) |
| F232 | `st1a/effects:Stg_fx_sparks_update` | 864 | D17 | P2/D17 | By-value SVECTOR pads are unwritten; PS1_RESIDUE member writes do not provide a whole dominating set (hand scratchpad cast also refused). | [hard-m7-ovlpromo2.md:88](hard-m7-ovlpromo2.md#fix-round-m7-ovlpromo2fix-r1) |
| F236 | `st1d/stage_entry_and_path_actor:Stg_entry_setup` | 360 | M27 | RB3/M27/P5 | Absolute rectangle table and hand word read. | [hard-m7-fnlstage11.md:9](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F238 | `st1d/stage_entry_and_path_actor:St1d_step_burst_then_fade` | 520 | P5 | P5/RB3 | Native eleven-byte f180 array indexed by the unrestricted byte selector. | [hard-m7-fnlstage11.md:48](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F239 | `st1d/gunner_and_patrol:Stg_init_object_with_children` | 404 | D7 | RB3/D7 | Raw record displacement; exact full-unit baseline does not admit it. | [hard-m7-fnlstage11.md:10](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F242 | `st1d/interactive_object:Stg_interactive_object_state` | 1080 | M1 | M1/P13; cancelling-arithmetic ruling | Split multiply-by-ten then divide-by-ten exists solely to preserve the target schedule. | [hard-m7-stgfamsw4.md:30](hard-m7-stgfamsw4.md#m7-stgfamsw4-r1-functional-rows-of-29-60-census-lines-swfix) |
| F243 | `st1e/sprite_scroll_textures:Stg_scroll_sprite_list` | 512 | P5 | RB3/P5 | Unguarded stride-after list traversal permits a negative row-zero index. | [hard-m7-fnlstage11.md:51](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F244 | `shl_05/landing_shot:Shl05_initialize_shot` | 616 | P5 | D3/D4/P5 | Signed equipment selector at +0x51E can exceed the seven-entry table; authored range remains unproved. | [hard-m7-fnlstage11.md:12](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F245 | `shl_09/attached_effect:Shl09_update_attachment_matrix` | 732 | P5 | D3/D4/P5 | Signed equipment selector at +0x53C can exceed the seven-entry table; authored range remains unproved. | [hard-m7-fnlstage11.md:13](hard-m7-fnlstage11.md#stage-functional-pass-11) |

## Ruling summary

FC-Q1, user 2026-11-30: **NO to all 18 groups; keep the rules.** The decision snapshot was 65 rows / 36,696 B, all to stay FUNCTIONAL. The expanded inventory below has 69 rows / 40,764 B; those later additions do not change that refusal or grant an exception.

| Primary rule group | Rows | Bytes | What the user would be admitting |
|---|---:|---:|---|
| D1 compiler | 1 | 64 | Admit the named per-symbol compiler setting; this is distinct from the stage rotation ruling also called D1. |
| D1 rotation | 4 | 3,684 | Admit a rotation-only MATRIX overlapping live translation, together with any remaining copy/frame restrictions. |
| D10 frame | 1 | 76 | Admit the named refused frame-sibling copy form, with a valid same-file frame witness. |
| D10 stores | 1 | 368 | Admit unconsumed transient stores as a scheduling device. |
| D17 | 5 | 3,632 | Extend split whole-set/dominance or by-value pad rules; native initialization and semantic coverage remain necessary. |
| D6 | 1 | 1,232 | Admit a write-only local, while separately resolving the unchecked goal index. |
| D7 | 1 | 404 | Admit this raw record displacement with a proved native owning layout. |
| M1 | 6 | 5,348 | Admit cancellation operations inserted for scheduling, with all intermediate C operations still defined. F124/F168/F221 (the 3,240 B interactive family within this group) additionally require the cast word store, D10 store order and carry temporary; cancellation alone does not describe their refused forms. |
| M26 | 1 | 224 | Admit moving this plain read above independent stores, superseding its named retention ruling. |
| M27 | 4 | 1,828 | Admit the named absolute game address or cross-object word access instead of the declared object. |
| M34 | 9 | 3,740 | Admit the particular word or byte view over real fields, with ownership, alignment and writer proof still required. |
| M37 R2 | 2 | 744 | Admit these duplicate stack-address chains, beyond the narrowly admitted aggregate-local form. |
| M6 | 1 | 336 | Admit a scalar extern replacing an indexed array extent; bounds/alias behavior would still need repair. |
| P13 | 2 | 944 | Admit the specific narrow copy/parameter form once caller ranges and signed source coverage are proved. |
| P5 | 14 | 6,636 | Admit the specific bounds/overlap/alias assumption; these rows still require defined native behavior and actual bounds proof. |
| P5 call | 10 | 6,424 | Admit each incompatible or incomplete vector/callee contract; an unsafe ABI or unread pad cannot be waived into defined C. |
| R1 aliases | 3 | 1,452 | Admit the fnlmain8 assembly-symbol alias proposal with complete owning-object extents. |
| R2 residue | 1 | 2,616 | Admit the probe-input residue proposal despite a consumed fourth word; a defined PC value is still required. |
| RB3 snapshot | 1 | 696 | Admit the exact snapshot split and one-iteration reload wrapper; preserve partial-overlap snapshot semantics. |
| P13 narrow local | 1 | 316 | Admit an unsupported narrow Boolean local used solely for register choice; preserve semantic coverage. |
| Total (distinct inventory rows) | 69 | 40,764 | No ruling is assumed; every row retains FUNCTIONAL. |


## Near-miss queue

Newest measured pass means the most recent numbered FUNCTIONAL pass for that unit, including its freshly linked BASE and its compiled trials; its best is the minimum of those current-pass figures. Earlier private matches are in the ruling table, not substituted for a newer measured baseline. The pass header establishes linked context. `0` is included mathematically but is a hold, not a ready promotion. Whole-link MATCH for the two main8 rows is identified explicitly. Sorting is linked lines, then expected bytes, then identity. No score-to-line conversion is used.

Claim snapshot: 2026-11-30, read-only `servbot ls`, task briefs, and `docs/claims.md` on master/decomp/farmhits/lane3/lane4/lane6/swfix. master `56660513bc`, decomp `1209d9339e`, farmhits `b8b9ddb0b0`, lane3 `36a873f326`, lane4 `d30d474bdd`, lane6 `2e7cc188b4`; only lane6 had another LIVE row (cdcharge1). Own swfix claim covers census/tooling/docs, not game bodies. fnlmain10 is ready with its all-main-except-485E4/203A8 pool reserved; fnlstage10fix1 is parked (Stg_linked_slot_create, st08 Stg_track_place_record, st0b Stg_lake_trigger_row_reached; reviewed repair scope); fnlstage11fix1 is parked (P146); ftcover3 and cdcharge1 are running. Ready/parked work is conservatively marked even if its table row was released. A blank overlap result is a snapshot, not authorization: dispatcher must refresh claims before assigning.

| ID | Unit:function | Lines | Bytes | Measurement | Gate and live coverage |
|---|---|---:|---:|---|---|
| F106 | `main/model_tables:Table_copy_row8` | 0 | 76 | [hard-m7-fnlmain8.md:16](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Ruling hold: D10; M14/M39/P3; fnlmain10 ready (pool reservation) |
| F178 | `st0b/scene_and_near_actors:St0b_step_cued_jitter` | 0 | 200 | [hard-m7-fnlstage7.md:10](hard-m7-fnlstage7.md#stage-functional-pass-7) | Ruling hold: D2 (scalar-word alias); P5/M34; No overlapping live claim found |
| F154 | `st05/trial_opening:St05_set_message_value_by_count` | 0 | 204 | [hard-m7-fnlstage6.md:14](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Ruling hold: P5/M31/M26; No overlapping live claim found |
| F121 | `main/fog_chase:Actor_test_pool_room` | 0 | 244 | [hard-m7-fnlmain8.md:53](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Ruling hold: fnlmain8 R1; P5/M6; fnlmain10 ready (pool reservation) |
| F158 | `st06/flyers_and_routes:Stg_linked_slot_create` | 0 | 276 | [hard-m7-fnlstage6.md:17](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Ruling hold: P13/M27; fnlstage10fix1 parked (named review repair) |
| F065 | `main/stage_fx:Stage_effect_pickup_test` | 0 | 296 | [hard-m7-fnlmain8.md:28](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) (whole-link MATCH; local BASE 7/35) | Ruling hold: P5; fnlmain10 ready (pool reservation) |
| F169 | `st09/ground_objects:Stg_actor_init` | 0 | 300 | [hard-m7-fnlstage7.md:43](hard-m7-fnlstage7.md#stage-functional-pass-7) | Ruling hold: M34/P5; No overlapping live claim found |
| F209 | `st14/interactive_and_patrol_actors:Stg_actor_init` | 0 | 300 | [hard-m7-fnlstage11.md:37](hard-m7-fnlstage11.md#stage-functional-pass-11) | Validation hold: new ordinary form needs alignment/fixtures or signed extremes; historical refused form is separate; No overlapping live claim found |
| F222 | `st1a/ground_actors:Stg_actor_init` | 0 | 300 | [hard-m7-fnlstage11.md:39](hard-m7-fnlstage11.md#stage-functional-pass-11) | Validation hold: new ordinary form needs alignment/fixtures or signed extremes; historical refused form is separate; No overlapping live claim found |
| F144 | `st05/vertical_scene_actors:Stg_run_turn_countdown` | 0 | 304 | [hard-m7-fnlstage6.md:12](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Ruling hold: M1; D2 (countdown ruling); No overlapping live claim found |
| F114 | `main/pool_bearing:Pool_flush_pending_frees` | 0 | 328 | [hard-m7-fnlmain8.md:51](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Ruling hold: fnlmain8 R1; M6/P5; fnlmain10 ready (pool reservation) |
| F165 | `st09/ground_attacker:St09_init_ground_offset_actor` | 0 | 356 | [hard-m7-fnlstage7.md:27](hard-m7-fnlstage7.md#stage-functional-pass-7) | Ruling hold: P5/M34; No overlapping live claim found |
| F236 | `st1d/stage_entry_and_path_actor:Stg_entry_setup` | 0 | 360 | [hard-m7-fnlstage11.md:9](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: RB3/M27/P5; No overlapping live claim found |
| F182 | `st0b/effects_and_shots:Stg_aim_state_start` | 0 | 372 | [hard-m7-fnlstage7.md:36](hard-m7-fnlstage7.md#stage-functional-pass-7) | Ruling hold: M37 R2; 2026-11-29 retention ruling; No overlapping live claim found |
| F170 | `st09/ground_objects:Stg_enemy_hit_step` | 0 | 384 | [hard-m7-fnlstage7.md:20](hard-m7-fnlstage7.md#stage-functional-pass-7) | Ruling hold: RB3/P5/M11; No overlapping live claim found |
| F239 | `st1d/gunner_and_patrol:Stg_init_object_with_children` | 0 | 404 | [hard-m7-fnlstage11.md:10](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: RB3/D7; No overlapping live claim found |
| F132 | `st00/ruin_objects:Stg_breakable_tip_over` | 0 | 432 | [hard-m7-fnlstage6.md:10](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Ruling hold: D1 (rotation-only MATRIX); P5; No overlapping live claim found |
| F155 | `st05/timed_trial:St05_step_message_35` | 0 | 432 | [hard-m7-fnlstage6.md:15](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Ruling hold: P5/M6; No overlapping live claim found |
| F218 | `st19/near_actors_and_gun_foes:St19_step_point_fx_then_flag` | 0 | 440 | [hard-m7-fnlstage11.md:41](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: M33/M34/M35; fnlstage11fix1 parked (P146 repair) |
| F113 | `main/model_tables:Table_lookup_entry` | 0 | 444 | [hard-m7-fnlmain8.md:27](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) (whole-link MATCH; local BASE 7/35) | Ruling hold: M27; fnlmain8 R3; fnlmain10 ready (pool reservation) |
| F123 | `st00/stage_entry_and_intro_cues:Stg_entry_setup` | 0 | 524 | [hard-m7-fnlstage6.md:9](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Ruling hold: M27/P5; No overlapping live claim found |
| F220 | `st1a/title_sequence:Stg_transition_step` | 0 | 532 | [hard-m7-fnlstage11.md:11](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: P5/RB3; No overlapping live claim found |
| F142 | `st04/area_spawns_and_near_actors:St04_step_player_message_scene` | 0 | 548 | [hard-m7-fnlstage6.md:11](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Ruling hold: P5/M11/M34; ftcover3 running (fixture scope) |
| F244 | `shl_05/landing_shot:Shl05_initialize_shot` | 0 | 616 | [hard-m7-fnlstage11.md:12](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: D3/D4/P5; No overlapping live claim found |
| F214 | `st17/point_actors_shots:St17_init_random_drift_motion` | 0 | 668 | [hard-m7-fnlstage11.md:36](hard-m7-fnlstage11.md#stage-functional-pass-11) | Validation hold: new ordinary form needs alignment/fixtures or signed extremes; historical refused form is separate; No overlapping live claim found |
| F073 | `main/collide_moji_hud:Map_probe_trigger_part` | 0 | 696 | [hard-m7-fnlmain9.md:28](hard-m7-fnlmain9.md#main-functional-pass-9) | Ruling hold: RB3/P5; fnlmain9 proposal; No overlapping live claim found |
| F122 | `main/request_screen_fx:Player_step_request` | 0 | 704 | [hard-m7-fnlmain8.md:17](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Ruling hold: P5 (bound-overrun); fnlmain10 ready (pool reservation) |
| F245 | `shl_09/attached_effect:Shl09_update_attachment_matrix` | 0 | 732 | [hard-m7-fnlstage11.md:13](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: D3/D4/P5; No overlapping live claim found |
| F057 | `main/camera:Camera_build_orbit_matrix` | 0 | 880 | [hard-m7-fnlmain8.md:50](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Ruling hold: fnlmain8 R1; M6/P5; fnlmain10 ready (pool reservation); cdcharge1 running (PC_HOOK sites only) |
| F166 | `st09/kind_actors:Stg_init_actor_with_children` | 0 | 968 | [hard-m7-fnlstage7.md:9](hard-m7-fnlstage7.md#stage-functional-pass-7) | Ruling hold: RB3/P5; packed-copy ruling; No overlapping live claim found |
| F192 | `st0e/switches_and_objects:Stg_init_entry_object` | 0 | 1084 | [hard-m7-fnlstage11.md:14](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: P5/D1/P13/M31; No overlapping live claim found |
| F200 | `st13/objects_and_actors:Stg_init_entry_object` | 0 | 1084 | [hard-m7-fnlstage11.md:15](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: P5/D1/P13/M31; No overlapping live claim found |
| F207 | `st14/stage_objects:Stg_init_entry_object` | 0 | 1084 | [hard-m7-fnlstage11.md:16](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: P5/D1/P13/M31; No overlapping live claim found |
| F177 | `st0a/woods_boss:Stg_woods_boss_step_circle` | 0 | 1092 | [hard-m7-fnlstage7.md:22](hard-m7-fnlstage7.md#stage-functional-pass-7) | Ruling hold: RB2/P5; No overlapping live claim found |
| F157 | `st06/path_movers_and_talkers:Stg_path_mover_step` | 0 | 1232 | [hard-m7-fnlstage6.md:16](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Ruling hold: D6/P5; No overlapping live claim found |
| F059 | `main/camera:Camera_scene_step` | 0 | 2616 | [hard-m7-fnlmain8.md:33](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Ruling hold: fnlmain8 R2; P5/P10; fnlmain10 ready (pool reservation); cdcharge1 running (PC_HOOK sites only) |
| F140 | `st03/forest_dialog_lead:St03_step_idle` | 1 | 28 | [hard-m7-fnlstage6.md:18](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F223 | `st1a/actor_chaser:St1a_actor_init_with_owner` | 1 | 76 | [hard-m7-fnlstage11.md:17](hard-m7-fnlstage11.md#stage-functional-pass-11) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F141 | `st03/forest_dialog_lead:Stg_face_near_obj_step` | 1 | 192 | [hard-m7-fnlstage6.md:30](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F026 | `main/world_draw:Map_draw_queued_tiles` | 1 | 380 | [hard-m7-fnlmain9.md:11](hard-m7-fnlmain9.md#main-functional-pass-9) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F238 | `st1d/stage_entry_and_path_actor:St1d_step_burst_then_fade` | 1 | 520 | [hard-m7-fnlstage11.md:48](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: P5/RB3; No overlapping live claim found |
| F167 | `st09/kind_actors:Stg_slot_hit_reaction` | 1 | 576 | [hard-m7-fnlstage7.md:17](hard-m7-fnlstage7.md#stage-functional-pass-7) | Ruling hold: RB3/P5/M11; No overlapping live claim found |
| F077 | `main/collide_moji_hud:Map_wall_resolve_diagonal` | 1 | 724 | [hard-m7-fnlmain9.md:12](hard-m7-fnlmain9.md#main-functional-pass-9) | Ruling hold: M1/P13; No overlapping live claim found |
| F171 | `st09/slam_and_throwables:Stg_jump_toward_player_step` | 1 | 836 | [hard-m7-fnlstage7.md:18](hard-m7-fnlstage7.md#stage-functional-pass-7) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F168 | `st09/ground_objects:Stg_interactive_object_state` | 1 | 1080 | [hard-m7-fnlstage7.md:47](hard-m7-fnlstage7.md#stage-functional-pass-7) | Ruling hold: M1/D10 interactive-family devices; fresh compatible source and semantic validation required; No overlapping live claim found |
| F012 | `main/cd_loader:Memory_range_zero` | 2 | 20 | [hard-m7-fnlmain8.md:19](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Fresh compatible source and semantic validation required; fnlmain10 ready (pool reservation); cdcharge1 running (PC_HOOK sites only) |
| F138 | `st02/opening_flight_scene:Stg_init_sequence_actor_cd` | 2 | 132 | [hard-m7-fnlstage6.md:20](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Ruling hold: P5/M11/M16; No overlapping live claim found |
| F237 | `st1d/stage_entry_and_path_actor:St1d_step_damage_dispatch` | 2 | 1304 | [hard-m7-fnlstage11.md:63](hard-m7-fnlstage11.md#stage-functional-pass-11) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F179 | `st0b/scene_and_near_actors:Stg_update_multi_part_actor` | 2 | 2076 | [hard-m7-fnlstage7.md:25](hard-m7-fnlstage7.md#stage-functional-pass-7) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F014 | `main/cd_loader:Memory_range_is_clear` | 3 | 40 | [hard-m7-fnlmain8.md:20](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Fresh compatible source and semantic validation required; fnlmain10 ready (pool reservation); cdcharge1 running (PC_HOOK sites only) |
| F151 | `st05/stage_objects:Stg_route_check_entry` | 3 | 456 | [hard-m7-fnlstage6.md:26](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F159 | `st06/flyers_and_routes:Stg_route_check_entry` | 3 | 456 | [hard-m7-fnlstage6.md:23](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F005 | `main/game_states:Stack_restore_scratchpad` | 4 | 24 | [hard-m7-fnlmain8.md:22](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Fresh compatible source and semantic validation required; fnlmain10 ready (pool reservation) |
| F013 | `main/cd_loader:Memory_range_clear` | 4 | 24 | [hard-m7-fnlmain8.md:21](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Fresh compatible source and semantic validation required; fnlmain10 ready (pool reservation); cdcharge1 running (PC_HOOK sites only) |
| F009 | `main/cd_loader:Stack_restore_high` | 4 | 24 | [hard-m7-fnlmain8.md:23](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) | Fresh compatible source and semantic validation required; fnlmain10 ready (pool reservation); cdcharge1 running (PC_HOOK sites only) |
| F087 | `main/collide_moji_hud:Moji_cmd_call_selected` | 4 | 112 | [hard-m7-fnlmain9.md:10](hard-m7-fnlmain9.md#main-functional-pass-9) | Ruling hold: P5/M11 incompatible callee; fresh compatible source and semantic validation required; No overlapping live claim found |
| F205 | `st13/objects_and_actors:Stg_enemy_hit_step` | 4 | 384 | [hard-m7-fnlstage11.md:18](hard-m7-fnlstage11.md#stage-functional-pass-11) | Ruling hold: P5/RB3/M11; No overlapping live claim found |
| F160 | `st06/flyers_and_routes:St06_step_damage_and_death_fx` | 4 | 760 | [hard-m7-fnlstage6.md:24](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F246 | `shl_0d/segmented_beam:Shl_append_beam_segments` | 4 | 776 | [hard-m7-fnlstage11.md:20](hard-m7-fnlstage11.md#stage-functional-pass-11) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F148 | `st05/stage_objects:Stg_landing_sequence_step` | 4 | 792 | [hard-m7-fnlstage6.md:31](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) | Fresh compatible source and semantic validation required; No overlapping live claim found |
| F210 | `st14/boss_and_lake_group:St14_step_walk_and_turn` | 4 | 1076 | [hard-m7-fnlstage11.md:19](hard-m7-fnlstage11.md#stage-functional-pass-11) | Fresh compatible source and semantic validation required; No overlapping live claim found |

## Near-miss summary

| Linked lines | Rows | Bytes |
|---:|---:|---:|
| 0 | 36 | 21,512 |
| 1 | 9 | 4,412 |
| 2 | 4 | 3,532 |
| 3 | 3 | 952 |
| 4 | 9 | 3,972 |
| Total | 61 | 34,380 |

16 near-miss rows have a live/ready/parked overlap or conservative pool reservation; 45 have none in this snapshot. 36 zero-line rows are held. The three new ordinary forms for P128/P154/P139 have validation work rather than an assumed new device admission ([fnlstage11:77–79](hard-m7-fnlstage11.md#ruling-proposals-and-private-matches)). Their historical refused forms remain counted above.

F182 (st0b) retains its newest pass's zero trial; F189 (st0d) retains fnlstage11's 22-line best because that newer pass did not run the refused trial.

## Evidence exclusions and carried work

- `Moji_cmd_call_selected`: standalone zero seeds alone are not linked identity proof, but retry22e:15 explicitly records a scratch whole-build byte-identical s32-return variant. F087 now counts that refused incompatible-return form under P5 call. Its newest compatible linked best remains four lines (fnlmain9:10).
- `St14_step_walk_and_turn`: ovlretry1:32 and later logs record a zero farm score only through a changed callee return type; no linked-zero claim is inferred. Newest linked best is four lines (fnlstage11:19).
- `st1a:St1a_actor_init_with_owner`: framesib4:350 has a generic historical “MATCH as written” list without its form or refusing rule. Newer measured logs consistently give one line (fnlstage11:17). That unspecific label is carried for provenance recovery, excluded from the actionable rule-group totals.
- New aligned-aggregate actor-init forms (st14/st1a, P128/P154) require native pool alignment and both assembly fixtures; the signed random-copy form (P139) needs 0/32767 and negative synthetic draws. This census does not close them.
- Every positive ruling row and every nonzero queue row retains its substantive blocker. No inherited function was demoted. No fixture was added or modeled in this task.

The alias audit added F124/F168/F221 via their historical func_ addresses (stagerule1/devsweep2/fakematch3); F174 was recovered by the current-name search in ovlpromo5. It also recovered F019 (promo4), F087 (retry22e), F100 (cgen1b/ps1split1) and F185 (censusnear2/exclretry1). All other S rows remain negative after the expanded search: sibling-unit matches, callees mentioned in another function's row, ASM-only zeros, nonzero refused trials and standalone permuter zeros do not qualify.

## Full inventory coverage

`R` = exact refused form recorded above; `N` = newest linked best <=4 (also in the queue); `S` = all requested logs searched, no qualifying exact refused form found. R and N overlap. A negative search does not assert that no unknown historical form exists. Bytes are expected object extents, not current C size. The final citation anchors the newest measured pass, including rows outside the queue.

| ID | Unit:function | Bytes | Disposition | Newest linked best | Citation |
|---|---|---:|---|---:|---|
| F001 | `logo/main_80011A64:Logo_fade_setup` | 480 | R | 11 | [hard-m7-fnlstage11.md:27](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F002 | `main/game:Debug_draw_crash_screen` | 1228 | S | 196 | [hard-m7-fnlmain8.md:79](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F003 | `main/game:Boot_start_title_task` | 64 | R | 9 | [hard-m7-fnlmain8.md:32](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F004 | `main/game_states:Stack_switch_scratchpad` | 32 | S | 6 | [hard-m7-fnlmain8.md:26](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F005 | `main/game_states:Stack_restore_scratchpad` | 24 | S; N | 4 | [hard-m7-fnlmain8.md:22](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F006 | `main/game_states:Screen_curtain_draw` | 324 | S | 74 | [hard-m7-fnlmain8.md:67](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F007 | `main/cd_loader:Stack_switch_high` | 80 | S | 20 | [hard-m7-fnlmain8.md:39](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F008 | `main/cd_loader:func_800176DC` | 88 | S | 28 | [hard-m7-fnlmain8.md:44](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F009 | `main/cd_loader:Stack_restore_high` | 24 | S; N | 4 | [hard-m7-fnlmain8.md:23](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F010 | `main/cd_loader:Memory_copy_blocks16` | 56 | S | 18 | [hard-m7-fnlmain8.md:36](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F011 | `main/cd_loader:Cd_flush_marked_image_pages` | 152 | S | 38 | [hard-m7-fnlmain8.md:49](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F012 | `main/cd_loader:Memory_range_zero` | 20 | S; N | 2 | [hard-m7-fnlmain8.md:19](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F013 | `main/cd_loader:Memory_range_clear` | 24 | S; N | 4 | [hard-m7-fnlmain8.md:21](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F014 | `main/cd_loader:Memory_range_is_clear` | 40 | S; N | 3 | [hard-m7-fnlmain8.md:20](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F015 | `main/cd_loader:Memory_clear_mask_bits` | 52 | S | 7 | [hard-m7-fnlmain8.md:29](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F016 | `main/cd_loader:Fade_draw_overlay` | 268 | S | 21 | [hard-m7-fnlmain8.md:41](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F017 | `main/cd_loader:Load_screen_spin_step` | 796 | S | 151 | [hard-m7-fnlmain8.md:75](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F018 | `main/cd_loader:Load_screen_close_ring` | 1624 | S | 170 | [hard-m7-fnlmain8.md:77](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F019 | `main/cd_loader:Sound_stop_used_slots` | 168 | R | 19 | [hard-m7-fnlmain8.md:37](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F020 | `main/cd_loader:Sound_init` | 436 | S | 38 | [hard-m7-fnlmain8.md:48](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F021 | `main/cd_loader:Sound_mixer_step` | 1024 | S | 48 | [hard-m7-fnlmain8.md:54](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F022 | `main/cd_loader:Cd_read_buffer_start` | 228 | S | 22 | [hard-m7-fnlmain8.md:45](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F023 | `main/cd_loader:Cd_state_read_range` | 688 | S | 62 | [hard-m7-fnlmain8.md:61](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F024 | `main/cd_loader:Cd_state_read_chunks` | 3236 | S | 237 | [hard-m7-fnlmain8.md:81](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F025 | `main/cd_loader:Cd_supervise` | 336 | R | 22 | [hard-m7-fnlmain8.md:47](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F026 | `main/world_draw:Map_draw_queued_tiles` | 380 | S; N | 1 | [hard-m7-fnlmain9.md:11](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F027 | `main/world_draw:Map_draw_tiles` | 1700 | S | 106 | [hard-m7-fnlmain9.md:43](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F028 | `main/world_draw:Tile_draw_by_depth` | 424 | S | 19 | [hard-m7-fnlmain9.md:18](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F029 | `main/world_draw:Tile_draw` | 1740 | S | 425 | [hard-m7-fnlmain9.md:65](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F030 | `main/world_draw:Tile_draw_subdivided` | 1848 | S | 431 | [hard-m7-fnlmain9.md:66](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F031 | `main/world_draw:Tile_split_quad` | 1344 | S | 284 | [hard-m7-fnlmain9.md:62](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F032 | `main/world_draw:Backdrop_draw_layers` | 1320 | S | 171 | [hard-m7-fnlmain9.md:56](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F033 | `main/world_draw:Scene_draw_step` | 852 | S | 107 | [hard-m7-fnlmain9.md:42](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F034 | `main/world_draw:Effect_draw_radial_mesh` | 936 | S | 131 | [hard-m7-fnlmain9.md:50](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F035 | `main/world_draw:Map_walk_models_mode01` | 416 | S | 20 | [hard-m7-fnlmain9.md:17](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F036 | `main/world_draw:Map_walk_models_mode23` | 416 | S | 20 | [hard-m7-fnlmain9.md:16](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F037 | `main/world_draw:Model_draw_entry_mode0` | 1988 | S | 177 | [hard-m7-fnlmain9.md:57](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F038 | `main/world_draw:Model_split_quad` | 1344 | S | 15 | [hard-m7-fnlmain9.md:13](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F039 | `main/world_draw:Model_draw_entry_mode1` | 2072 | S | 151 | [hard-m7-fnlmain9.md:53](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F040 | `main/world_draw:Model_draw_entry_mode2` | 2412 | S | 166 | [hard-m7-fnlmain9.md:55](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F041 | `main/world_draw:Model_split_quad_copy` | 1344 | S | 17 | [hard-m7-fnlmain9.md:14](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F042 | `main/world_draw:Model_draw_entry_mode3` | 1988 | S | 195 | [hard-m7-fnlmain9.md:58](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F043 | `main/world_draw:Actor_draw_all` | 500 | R | 32 | [hard-m7-fnlmain9.md:22](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F044 | `main/world_draw:Player_draw_prepare` | 932 | S | 112 | [hard-m7-fnlmain9.md:44](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F045 | `main/world_draw:Mesh_draw_gouraud_tris` | 436 | S | 49 | [hard-m7-fnlmain9.md:26](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F046 | `main/world_draw:Mesh_draw_gouraud_quads` | 484 | S | 31 | [hard-m7-fnlmain9.md:21](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F047 | `main/world_draw:Model_draw_block_bounded` | 1088 | S | 133 | [hard-m7-fnlmain9.md:47](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F048 | `main/world_draw:Model_draw_jointed_pools` | 432 | S | 79 | [hard-m7-fnlmain9.md:37](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F049 | `main/world_draw:Model_draw_jointed_block` | 1072 | S | 147 | [hard-m7-fnlmain9.md:51](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F050 | `main/world_draw:Model_draw_billboard` | 1344 | S | 209 | [hard-m7-fnlmain9.md:60](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F051 | `main/world_draw:Mesh_draw_textured` | 1152 | S | 135 | [hard-m7-fnlmain9.md:48](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F052 | `main/world_draw:Mesh_draw_colour_attributes` | 996 | S | 151 | [hard-m7-fnlmain9.md:52](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F053 | `main/world_draw:Mesh_draw_indexed_colours` | 1796 | S | 297 | [hard-m7-fnlmain9.md:64](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F054 | `main/world_draw:Mesh_draw_sequential_colours` | 1744 | S | 279 | [hard-m7-fnlmain9.md:61](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F055 | `main/actor_anim:Actor_anim_decode_frames` | 1996 | S | 471 | [hard-m7-fnlmain8.md:83](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F056 | `main/actor_anim:Math_steer_direction` | 696 | S | 99 | [hard-m7-fnlmain8.md:70](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F057 | `main/camera:Camera_build_orbit_matrix` | 880 | R; N | 0 | [hard-m7-fnlmain8.md:50](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F058 | `main/camera:Camera_scene_reset` | 588 | S | 8 | [hard-m7-fnlmain8.md:31](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F059 | `main/camera:Camera_scene_step` | 2616 | R; N | 0 | [hard-m7-fnlmain8.md:33](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F060 | `main/camera:Stage_idx_apply_choices` | 1068 | S | 52 | [hard-m7-fnlmain8.md:56](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F061 | `main/actor_actions:Actor_aim_turn_step` | 192 | S | 23 | [hard-m7-fnlmain8.md:42](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F062 | `main/stage_fx:StgFx_step_effect` | 592 | S | 43 | [hard-m7-fnlmain8.md:52](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F063 | `main/stage_fx:Stage_fade_step` | 1296 | S | 115 | [hard-m7-fnlmain8.md:71](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F064 | `main/stage_fx:StgFx_spray` | 764 | S | 24 | [hard-m7-fnlmain8.md:40](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F065 | `main/stage_fx:Stage_effect_pickup_test` | 296 | R; N | 0 | [hard-m7-fnlmain8.md:28](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F066 | `main/effect_scale_radial:Effect_scale_start` | 848 | S | 71 | [hard-m7-fnlmain8.md:65](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F067 | `main/collide_moji_hud:func_80048EA4` | 872 | S | 20 | [hard-m7-fnlmain9.md:33](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F068 | `main/collide_moji_hud:Map_part_slope_height` | 3116 | S | 292 | [hard-m7-fnlmain9.md:63](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F069 | `main/collide_moji_hud:Map_ground_height` | 572 | S | 28 | [hard-m7-fnlmain9.md:30](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F070 | `main/collide_moji_hud:Map_probe_ceiling` | 764 | S | 72 | [hard-m7-fnlmain9.md:41](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F071 | `main/collide_moji_hud:Map_wall_probe` | 1112 | S | 87 | [hard-m7-fnlmain9.md:45](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F072 | `main/collide_moji_hud:func_80049C54` | 1036 | S | 15 | [hard-m7-fnlmain9.md:38](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F073 | `main/collide_moji_hud:Map_probe_trigger_part` | 696 | R; N | 0 | [hard-m7-fnlmain9.md:28](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F074 | `main/collide_moji_hud:Map_collide_move` | 1820 | S | 116 | [hard-m7-fnlmain9.md:46](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F075 | `main/collide_moji_hud:Map_part_collide` | 9532 | S | 1707 | [hard-m7-fnlmain9.md:67](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F076 | `main/collide_moji_hud:Map_edge_move` | 1136 | S | 57 | [hard-m7-fnlmain9.md:29](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F077 | `main/collide_moji_hud:Map_wall_resolve_diagonal` | 724 | R; N | 1 | [hard-m7-fnlmain9.md:12](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F078 | `main/collide_moji_hud:Map_clip_diamond` | 448 | S | 87 | [hard-m7-fnlmain9.md:39](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F079 | `main/collide_moji_hud:Map_clip_octagon` | 764 | S | 138 | [hard-m7-fnlmain9.md:49](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F080 | `main/collide_moji_hud:Map_edge_move_nearer` | 1032 | S | 22 | [hard-m7-fnlmain9.md:15](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F081 | `main/collide_moji_hud:Stage_trigger_test` | 2256 | S | 204 | [hard-m7-fnlmain9.md:59](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F082 | `main/collide_moji_hud:Map_trigger_lookup` | 1140 | S | 40 | [hard-m7-fnlmain9.md:24](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F083 | `main/collide_moji_hud:Contact_test_object` | 1568 | S | 11 | [hard-m7-fnlmain9.md:32](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F084 | `main/collide_moji_hud:Contact_push_out` | 1620 | S | 69 | [hard-m7-fnlmain9.md:36](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F085 | `main/collide_moji_hud:Moji_run_windows` | 1980 | S | 46 | [hard-m7-fnlmain9.md:34](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F086 | `main/collide_moji_hud:Moji_cmd_B8_answer_list_build` | 928 | S | 69 | [hard-m7-fnlmain9.md:35](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F087 | `main/collide_moji_hud:Moji_cmd_call_selected` | 112 | R; N | 4 | [hard-m7-fnlmain9.md:10](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F088 | `main/collide_moji_hud:Moji_cmd_CE_name_entry` | 1316 | S | 35 | [hard-m7-fnlmain9.md:25](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F089 | `main/collide_moji_hud:Moji_cmd_E4_answer_swap` | 636 | S | 22 | [hard-m7-fnlmain9.md:23](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F090 | `main/collide_moji_hud:Moji_cmd_E9_number_entry` | 1828 | S | 151 | [hard-m7-fnlmain9.md:54](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F091 | `main/collide_moji_hud:Moji_build_window_prims` | 556 | S | 51 | [hard-m7-fnlmain9.md:27](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F092 | `main/collide_moji_hud:Moji_frame_step` | 304 | S | 24 | [hard-m7-fnlmain9.md:20](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F093 | `main/collide_moji_hud:Hud_step` | 1128 | S | 104 | [hard-m7-fnlmain9.md:40](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F094 | `main/collide_moji_hud:Hud_draw_weapon_gauge` | 520 | S | 26 | [hard-m7-fnlmain9.md:31](hard-m7-fnlmain9.md#main-functional-pass-9) |
| F095 | `main/start_menu:Start_bar_draw` | 548 | S | 20 | [hard-m7-fnlmain8.md:38](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F096 | `main/start_menu:Start_down_menu_step` | 1256 | S | 21 | [hard-m7-fnlmain8.md:43](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F097 | `main/start_menu:Start_strip_digits_draw` | 240 | S | 60 | [hard-m7-fnlmain8.md:59](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F098 | `main/start_menu:Start_pair_digits_draw` | 236 | S | 53 | [hard-m7-fnlmain8.md:57](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F099 | `main/memcard_save:Fx_grid_draw` | 1040 | S | 120 | [hard-m7-fnlmain8.md:73](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F100 | `main/memcard_save:Score_records_init` | 396 | R | 34 | [hard-m7-fnlmain8.md:69](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F101 | `main/scene_script:Camera_build_eye` | 368 | S | 63 | [hard-m7-fnlmain8.md:62](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F102 | `main/shadow:Shadow_queue_actor_unclamped` | 312 | S | 51 | [hard-m7-fnlmain8.md:63](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F103 | `main/shadow:func_8002C8CC` | 324 | R | 42 | [hard-m7-fnlmain8.md:60](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F104 | `main/model_tables:Effect_draw_queued_sprites` | 1172 | S | 44 | [hard-m7-fnlmain8.md:68](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F105 | `main/model_tables:Effect_draw_queued_squares` | 740 | S | 125 | [hard-m7-fnlmain8.md:74](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F106 | `main/model_tables:Table_copy_row8` | 76 | R; N | 0 | [hard-m7-fnlmain8.md:16](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F107 | `main/model_tables:Model_draw_jointed_pools_unflagged` | 144 | S | 12 | [hard-m7-fnlmain8.md:34](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F108 | `main/model_tables:Model_draw_jointed_unflagged` | 1252 | S | 6 | [hard-m7-fnlmain8.md:25](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F109 | `main/model_tables:Model_block_draw` | 984 | S | 214 | [hard-m7-fnlmain8.md:80](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F110 | `main/model_tables:Pool_reset_actor_pools` | 680 | S | 107 | [hard-m7-fnlmain8.md:72](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F111 | `main/model_tables:func_8002EA50` | 1088 | S | 68 | [hard-m7-fnlmain8.md:64](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F112 | `main/model_tables:func_8002EE90` | 1304 | S | 152 | [hard-m7-fnlmain8.md:76](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F113 | `main/model_tables:Table_lookup_entry` | 444 | R; N | 0 | [hard-m7-fnlmain8.md:27](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F114 | `main/pool_bearing:Pool_flush_pending_frees` | 328 | R; N | 0 | [hard-m7-fnlmain8.md:51](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F115 | `main/pool_bearing:func_80031D5C` | 112 | S | 8 | [hard-m7-fnlmain8.md:30](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F116 | `main/nearobj_collide:Nearobj_collide_pairs` | 416 | S | 51 | [hard-m7-fnlmain8.md:55](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F117 | `main/nearobj_collide:Nearobj_pick_screen_centre` | 1444 | S | 173 | [hard-m7-fnlmain8.md:78](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F118 | `main/nearobj_collide:Nearobj_pair_collide` | 2060 | S | 363 | [hard-m7-fnlmain8.md:82](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F119 | `main/nearobj_slots:Player_start_hit_effect` | 452 | S | 17 | [hard-m7-fnlmain8.md:35](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F120 | `main/fog_chase:Actor_pools_update_distances` | 552 | S | 58 | [hard-m7-fnlmain8.md:58](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F121 | `main/fog_chase:Actor_test_pool_room` | 244 | R; N | 0 | [hard-m7-fnlmain8.md:53](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F122 | `main/request_screen_fx:Player_step_request` | 704 | R; N | 0 | [hard-m7-fnlmain8.md:17](hard-m7-fnlmain8.md#main-functional-pass-8-m7-fnlmain8-second-attempt-after-fnlmain7) |
| F123 | `st00/stage_entry_and_intro_cues:Stg_entry_setup` | 524 | R; N | 0 | [hard-m7-fnlstage6.md:9](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F124 | `st00/interactive_objects:Stg_interactive_object_state` | 1080 | R | 41 | [hard-m7-fnlstage6.md:42](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F125 | `st00/scene_actors:Stg_step_sequences_ab` | 360 | S | 40 | [hard-m7-fnlstage6.md:41](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F126 | `st00/scene_actors:Stg_step_sprite_sequences` | 312 | S | 35 | [hard-m7-fnlstage6.md:39](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F127 | `st00/scene_actors:Stg_step_sprite_sequences_alt` | 312 | S | 35 | [hard-m7-fnlstage6.md:38](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F128 | `st00/scene_actors:Stg_jump_toward_player_step` | 836 | S | 13 | [hard-m7-fnlstage6.md:29](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F129 | `st00/ruin_objects:Stg_watch_update` | 1216 | S | 105 | [hard-m7-fnlstage6.md:52](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F130 | `st00/ruin_objects:Stg_tile_trigger_wait` | 372 | S | 22 | [hard-m7-fnlstage6.md:35](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F131 | `st00/ruin_objects:Stg_scaling_object_init` | 224 | R | 6 | [hard-m7-fnlstage6.md:22](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F132 | `st00/ruin_objects:Stg_breakable_tip_over` | 432 | R; N | 0 | [hard-m7-fnlstage6.md:10](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F133 | `st00/sprite_palette_anim:St00_palette_anim_step` | 540 | S | 26 | [hard-m7-fnlstage6.md:34](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F134 | `st02/opening_flight_scene:Stg_scene_phase_step` | 360 | S | 10 | [hard-m7-fnlstage6.md:27](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F135 | `st02/opening_flight_scene:Stg_scene_step_start` | 792 | S | 13 | [hard-m7-fnlstage6.md:43](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F136 | `st02/opening_flight_scene:Stg_step_sequences_ab` | 360 | S | 46 | [hard-m7-fnlstage6.md:44](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F137 | `st02/opening_flight_scene:Stg_step_sequences_cd` | 360 | S | 46 | [hard-m7-fnlstage6.md:45](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F138 | `st02/opening_flight_scene:Stg_init_sequence_actor_cd` | 132 | R; N | 2 | [hard-m7-fnlstage6.md:20](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F139 | `st03/area_spawns_and_forest_scenes:St03_step_area_2_scene_select` | 724 | S | 37 | [hard-m7-fnlstage6.md:40](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F140 | `st03/forest_dialog_lead:St03_step_idle` | 28 | S; N | 1 | [hard-m7-fnlstage6.md:18](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F141 | `st03/forest_dialog_lead:Stg_face_near_obj_step` | 192 | S; N | 1 | [hard-m7-fnlstage6.md:30](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F142 | `st04/area_spawns_and_near_actors:St04_step_player_message_scene` | 548 | R; N | 0 | [hard-m7-fnlstage6.md:11](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F143 | `st04/gate_tour_actors:St04_step_face_player_message` | 744 | S | 71 | [hard-m7-fnlstage6.md:49](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F144 | `st05/vertical_scene_actors:Stg_run_turn_countdown` | 304 | R; N | 0 | [hard-m7-fnlstage6.md:12](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F145 | `st05/leashed_route_actors:Stg_update_paired_actor` | 1388 | S | 114 | [hard-m7-fnlstage6.md:53](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F146 | `st05/leashed_route_actors:Stg_init_support_choice_actor` | 324 | R | 17 | [hard-m7-fnlstage6.md:37](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F147 | `st05/stage_objects:Stg_route_choose_move_state` | 928 | S | 73 | [hard-m7-fnlstage6.md:50](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F148 | `st05/stage_objects:Stg_landing_sequence_step` | 792 | S; N | 4 | [hard-m7-fnlstage6.md:31](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F149 | `st05/stage_objects:St05_step_dash_to_point_face_player` | 956 | S | 5 | [hard-m7-fnlstage6.md:36](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F150 | `st05/stage_objects:Stg_spawn_player_orbit_shot` | 368 | R | 5 | [hard-m7-fnlstage6.md:21](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F151 | `st05/stage_objects:Stg_route_check_entry` | 456 | S; N | 3 | [hard-m7-fnlstage6.md:26](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F152 | `st05/stage_objects:Stg_hit_spin_step` | 980 | S | 74 | [hard-m7-fnlstage6.md:51](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F153 | `st05/trial_opening:St05_test_gate_crossed` | 372 | S | 49 | [hard-m7-fnlstage6.md:47](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F154 | `st05/trial_opening:St05_set_message_value_by_count` | 204 | R; N | 0 | [hard-m7-fnlstage6.md:14](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F155 | `st05/timed_trial:St05_step_message_35` | 432 | R; N | 0 | [hard-m7-fnlstage6.md:15](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F156 | `st06/intro_cue_steps:St06_step_intro` | 728 | S | 47 | [hard-m7-fnlstage6.md:46](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F157 | `st06/path_movers_and_talkers:Stg_path_mover_step` | 1232 | R; N | 0 | [hard-m7-fnlstage6.md:16](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F158 | `st06/flyers_and_routes:Stg_linked_slot_create` | 276 | R; N | 0 | [hard-m7-fnlstage6.md:17](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F159 | `st06/flyers_and_routes:Stg_route_check_entry` | 456 | S; N | 3 | [hard-m7-fnlstage6.md:23](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F160 | `st06/flyers_and_routes:St06_step_damage_and_death_fx` | 760 | S; N | 4 | [hard-m7-fnlstage6.md:24](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F161 | `st07/attract_demo:Stg_entry_setup` | 348 | R | 9 | [hard-m7-fnlstage6.md:25](hard-m7-fnlstage6.md#stage-functional-pass-6-st00-through-st07) |
| F162 | `st08/area_spawns_and_score_scene:Stg_update_score_scene` | 1720 | S | 112 | [hard-m7-fnlstage7.md:56](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F163 | `st08/walkers_and_painter:Stg_route_check_entry` | 456 | S | 6 | [hard-m7-fnlstage7.md:26](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F164 | `st08/walkers_and_painter:Stg_track_place_record` | 396 | S | 20 | [hard-m7-fnlstage7.md:40](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F165 | `st09/ground_attacker:St09_init_ground_offset_actor` | 356 | R; N | 0 | [hard-m7-fnlstage7.md:27](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F166 | `st09/kind_actors:Stg_init_actor_with_children` | 968 | R; N | 0 | [hard-m7-fnlstage7.md:9](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F167 | `st09/kind_actors:Stg_slot_hit_reaction` | 576 | R; N | 1 | [hard-m7-fnlstage7.md:17](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F168 | `st09/ground_objects:Stg_interactive_object_state` | 1080 | R; N | 1 | [hard-m7-fnlstage7.md:47](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F169 | `st09/ground_objects:Stg_actor_init` | 300 | R; N | 0 | [hard-m7-fnlstage7.md:43](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F170 | `st09/ground_objects:Stg_enemy_hit_step` | 384 | R; N | 0 | [hard-m7-fnlstage7.md:20](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F171 | `st09/slam_and_throwables:Stg_jump_toward_player_step` | 836 | S; N | 1 | [hard-m7-fnlstage7.md:18](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F172 | `st09/tile_triggers_and_shootables:Stg_watch_update` | 1216 | S | 105 | [hard-m7-fnlstage7.md:52](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F173 | `st09/tile_triggers_and_shootables:Stg_tile_trigger_wait` | 372 | S | 22 | [hard-m7-fnlstage7.md:44](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F174 | `st09/tile_triggers_and_shootables:Stg_spawn_pass_class21` | 924 | R | 162 | [hard-m7-fnlstage7.md:59](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F175 | `st0a/woods_boss:Stg_track_player_pitch` | 456 | S | 17 | [hard-m7-fnlstage7.md:32](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F176 | `st0a/woods_boss:Stg_launch_from_third_point` | 260 | S | 6 | [hard-m7-fnlstage7.md:23](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F177 | `st0a/woods_boss:Stg_woods_boss_step_circle` | 1092 | R; N | 0 | [hard-m7-fnlstage7.md:22](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F178 | `st0b/scene_and_near_actors:St0b_step_cued_jitter` | 200 | R; N | 0 | [hard-m7-fnlstage7.md:10](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F179 | `st0b/scene_and_near_actors:Stg_update_multi_part_actor` | 2076 | S; N | 2 | [hard-m7-fnlstage7.md:25](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F180 | `st0b/scene_and_near_actors:Stg_waypoint_component_step` | 1252 | S | 27 | [hard-m7-fnlstage7.md:45](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F181 | `st0b/scene_and_near_actors:St0b_step_turret_sweep_fire` | 748 | S | 23 | [hard-m7-fnlstage7.md:39](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F182 | `st0b/effects_and_shots:Stg_aim_state_start` | 372 | R; N | 0 | [hard-m7-fnlstage7.md:36](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F183 | `st0b/effects_and_shots:Stg_fx_spawn_radial_burst` | 520 | R | 72 | [hard-m7-fnlstage7.md:48](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F184 | `st0b/effects_and_shots:Stg_draw_slot_pair_spiral` | 620 | S | 122 | [hard-m7-fnlstage7.md:58](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F185 | `st0b/lake_encounter:Stg_lake_trigger_row_reached` | 316 | R | 5 | [hard-m7-fnlstage7.md:30](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F186 | `st0b/lake_encounter:Stg_scroll_vram_strips` | 1228 | S | 92 | [hard-m7-fnlstage7.md:50](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F187 | `st0c/turning_and_leashed_actors:Stg_track_player_pitch` | 456 | S | 17 | [hard-m7-fnlstage7.md:33](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F188 | `st0c/turning_and_leashed_actors:Stg_launch_from_third_point` | 260 | S | 6 | [hard-m7-fnlstage7.md:28](hard-m7-fnlstage7.md#stage-functional-pass-7) |
| F189 | `st0d/boat_shop_scenes:Stg_aim_state_start` | 372 | R | 22 | [hard-m7-fnlstage11.md:33](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F190 | `st0d/near_actors_and_awards:Stg_draw_slot_pair_spiral` | 620 | S | 128 | [hard-m7-fnlstage11.md:64](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F191 | `st0e/switches_and_objects:Stg_watch_update` | 1216 | S | 78 | [hard-m7-fnlstage11.md:54](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F192 | `st0e/switches_and_objects:Stg_init_entry_object` | 1084 | R; N | 0 | [hard-m7-fnlstage11.md:14](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F193 | `st0e/switches_and_objects:Stg_fx_spawn_radial_burst` | 520 | R | 133 | [hard-m7-fnlstage11.md:65](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F194 | `st0e/switches_and_objects:Stg_fx_sparks_update` | 864 | R | 92 | [hard-m7-fnlstage11.md:56](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F195 | `st10/npcs_and_shooters:Stg_track_player_pitch` | 456 | S | 17 | [hard-m7-fnlstage11.md:30](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F196 | `st10/npcs_and_shooters:Stg_launch_from_third_point` | 260 | S | 7 | [hard-m7-fnlstage11.md:23](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F197 | `st11/npcs_and_shooters:Stg_track_player_pitch` | 456 | S | 34 | [hard-m7-fnlstage11.md:42](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F198 | `st11/npcs_and_shooters:Stg_launch_from_third_point` | 260 | S | 6 | [hard-m7-fnlstage11.md:22](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F199 | `st13/objects_and_actors:Stg_watch_update` | 1216 | S | 101 | [hard-m7-fnlstage11.md:59](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F200 | `st13/objects_and_actors:Stg_init_entry_object` | 1084 | R; N | 0 | [hard-m7-fnlstage11.md:15](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F201 | `st13/objects_and_actors:func_8010D9F8` | 60 | S | 13 | [hard-m7-fnlstage11.md:29](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F202 | `st13/objects_and_actors:Stg_spawn_pass` | 932 | S | 145 | [hard-m7-fnlstage11.md:67](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F203 | `st13/objects_and_actors:Stg_actor_variant_step` | 2324 | R | 23 | [hard-m7-fnlstage11.md:35](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F204 | `st13/objects_and_actors:Stg_chase_player_timed` | 208 | S | 21 | [hard-m7-fnlstage11.md:32](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F205 | `st13/objects_and_actors:Stg_enemy_hit_step` | 384 | R; N | 4 | [hard-m7-fnlstage11.md:18](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F206 | `st14/stage_objects:Stg_watch_update` | 1216 | S | 78 | [hard-m7-fnlstage11.md:55](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F207 | `st14/stage_objects:Stg_init_entry_object` | 1084 | R; N | 0 | [hard-m7-fnlstage11.md:16](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F208 | `st14/stage_objects:Stg_fx_sparks_update` | 864 | R | 92 | [hard-m7-fnlstage11.md:58](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F209 | `st14/interactive_and_patrol_actors:Stg_actor_init` | 300 | R; N | 0 | [hard-m7-fnlstage11.md:37](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F210 | `st14/boss_and_lake_group:St14_step_walk_and_turn` | 1076 | S; N | 4 | [hard-m7-fnlstage11.md:19](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F211 | `st14/boss_and_lake_group:St14_spawn_crossing_fx` | 112 | S | 27 | [hard-m7-fnlstage11.md:40](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F212 | `st14/boss_and_lake_group:St14_stop_at_crossing_fx_tail` | 56 | S | 12 | [hard-m7-fnlstage11.md:28](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F213 | `st17/orbit_actor:St17_cursor_effect_start` | 280 | S | 9 | [hard-m7-fnlstage11.md:26](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F214 | `st17/point_actors_shots:St17_init_random_drift_motion` | 668 | R; N | 0 | [hard-m7-fnlstage11.md:36](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F215 | `st17/point_actors_shots:St17_draw_sphere_quads` | 496 | S | 41 | [hard-m7-fnlstage11.md:52](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F216 | `st17/air_battle_timeline:Stg_spawn_linked_records` | 1096 | S | 25 | [hard-m7-fnlstage11.md:38](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F217 | `st19/near_actors_and_gun_foes:St19_step_aim_release_child` | 912 | S | 140 | [hard-m7-fnlstage11.md:66](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F218 | `st19/near_actors_and_gun_foes:St19_step_point_fx_then_flag` | 440 | R; N | 0 | [hard-m7-fnlstage11.md:41](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F219 | `st19/sparks_and_particles:St19_sparks_step_draw` | 436 | S | 72 | [hard-m7-fnlstage11.md:53](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F220 | `st1a/title_sequence:Stg_transition_step` | 532 | R; N | 0 | [hard-m7-fnlstage11.md:11](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F221 | `st1a/ground_actors:Stg_interactive_object_state` | 1080 | R | 41 | [hard-m7-fnlstage11.md:44](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F222 | `st1a/ground_actors:Stg_actor_init` | 300 | R; N | 0 | [hard-m7-fnlstage11.md:39](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F223 | `st1a/actor_chaser:St1a_actor_init_with_owner` | 76 | S; N | 1 | [hard-m7-fnlstage11.md:17](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F224 | `st1a/foe_combat:St1a_choose_next_state` | 480 | S | 24 | [hard-m7-fnlstage11.md:43](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F225 | `st1a/foe_combat:Stg_draw_radial_bands` | 680 | S | 108 | [hard-m7-fnlstage11.md:62](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F226 | `st1a/boss_and_shots:Stg_init_scaled_motion` | 684 | S | 45 | [hard-m7-fnlstage11.md:47](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F227 | `st1a/boss_and_shots:Stg_step_scaled_motion` | 704 | S | 47 | [hard-m7-fnlstage11.md:49](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F228 | `st1a/boss_and_shots:St1a_step_spinning_fade` | 300 | S | 22 | [hard-m7-fnlstage11.md:34](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F229 | `st1a/boss_and_shots:Stg_colour_fade_step` | 436 | R | 8 | [hard-m7-fnlstage11.md:24](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F230 | `st1a/boss_and_shots:Stg_colour_fade_step_alt` | 436 | R | 8 | [hard-m7-fnlstage11.md:25](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F231 | `st1a/quad_actors_shutters:Stg_watch_update` | 1216 | S | 101 | [hard-m7-fnlstage11.md:60](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F232 | `st1a/effects:Stg_fx_sparks_update` | 864 | R | 92 | [hard-m7-fnlstage11.md:57](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F233 | `st1a/effects:St1a_draw_packet_row` | 252 | S | 42 | [hard-m7-fnlstage11.md:46](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F234 | `st1a/effects:Stg_place_owner_orbit_sprite` | 536 | S | 48 | [hard-m7-fnlstage11.md:50](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F235 | `st1a/terminal_messages:Stg_player_in_box` | 104 | S | 15 | [hard-m7-fnlstage11.md:31](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F236 | `st1d/stage_entry_and_path_actor:Stg_entry_setup` | 360 | R; N | 0 | [hard-m7-fnlstage11.md:9](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F237 | `st1d/stage_entry_and_path_actor:St1d_step_damage_dispatch` | 1304 | S; N | 2 | [hard-m7-fnlstage11.md:63](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F238 | `st1d/stage_entry_and_path_actor:St1d_step_burst_then_fade` | 520 | R; N | 1 | [hard-m7-fnlstage11.md:48](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F239 | `st1d/gunner_and_patrol:Stg_init_object_with_children` | 404 | R; N | 0 | [hard-m7-fnlstage11.md:10](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F240 | `st1d/key_door:Stg_watch_update` | 1216 | S | 101 | [hard-m7-fnlstage11.md:61](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F241 | `st1d/key_door:Stg_spawn_pass_nodes` | 1248 | S | 5 | [hard-m7-fnlstage11.md:21](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F242 | `st1d/interactive_object:Stg_interactive_object_state` | 1080 | R | 41 | [hard-m7-fnlstage11.md:45](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F243 | `st1e/sprite_scroll_textures:Stg_scroll_sprite_list` | 512 | R | 62 | [hard-m7-fnlstage11.md:51](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F244 | `shl_05/landing_shot:Shl05_initialize_shot` | 616 | R; N | 0 | [hard-m7-fnlstage11.md:12](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F245 | `shl_09/attached_effect:Shl09_update_attachment_matrix` | 732 | R; N | 0 | [hard-m7-fnlstage11.md:13](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F246 | `shl_0d/segmented_beam:Shl_append_beam_segments` | 776 | S; N | 4 | [hard-m7-fnlstage11.md:20](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F247 | `support/support_screen:Support_draw_weapon_list` | 2920 | S | 574 | [hard-m7-fnlstage11.md:69](hard-m7-fnlstage11.md#stage-functional-pass-11) |
| F248 | `support/support_screen:Support_draw_weapon_gauge` | 892 | S | 187 | [hard-m7-fnlstage11.md:68](hard-m7-fnlstage11.md#stage-functional-pass-11) |

Coverage: 248 distinct unit:function rows; 200,060 B; 69 R rows; 179 S rows; 61 N rows (overlap allowed). No comparisons were rerun.
