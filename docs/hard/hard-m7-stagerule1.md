# m7-stagerule1 r1: stage family copies re-opened by the 2026-11-01/11-02 rulings

Step 0 census at merge `5c30a1b11` (master `461d1141e`), before any code change. Pool: every stage-overlay family
(`tools/families.py --json`) with at least one FUNCTIONAL copy, one row per FUNCTIONAL copy. Lines off: `tools/diff.py FUNC
--unit UNIT --nonmatching`, measured 2026-11-02; "0 (device form)" means the FUNCTIONAL C is byte-identical but was demoted
for a device (devicelint sweep), so it needs an honest form, or a ruling that now allows the device. Earlier rounds and
blockers come from `git grep FUNC -- docs/`. Overlays build at -G0 (this task changes no compiler setting).

Kept **IN** when: (a) a MATCHING sibling exists and no recorded blocker still holds, (b) a 2026-11-01/11-02 ruling now
allows the blocker (named), or (c) there is no record. **Excluded** when the blocker is a frame pad with no sibling-shared slot,
a D1 setting, a UB form, D7 (single-use pointer, the same field read twice), or register allocation with no form left.
Not in the pool (brief): main and LOGO, single-copy functions, the three m7-stagefam8 colour-fade families (200/236/340 B),
the st14 `func_8010D984`/`func_8010D9F8` pair; the 248 B frame family (F497) is listed but excluded.

Counts corrected in r2: **272 distinct FUNCTIONAL copies in 88 families**, reconciled by `(unit, function)` against
merge `5c30a1b11`. The nine F270/F337 placeholder rows duplicated named copies and are removed. The census member column
uses base-revision names (15 later aliases resolved through symbol addresses); family IDs retain the original census numbering.
The named base inventory and the 272 census keys agree exactly: no missing or additional keys.

Historical Step 0 selection: **IN 43 copies / 22 families** (28 under (a), 15 under (b), none under (c)); **OUT 229 copies**.
These are the original retry choices, not current permission to restore a form: the r2 dispositions below supersede F534/F730's
sibling assumptions. Recomputed, mutually exclusive OUT categories follow the reason cell in this order: D7, UB/arg-slot/scalar
extern/non-equivalent form, brief, frame, far, explicit regalloc/exhausted/no-form, then other device or spent-search reasons.
A row with several reasons belongs to the first applicable category; family counts overlap between categories.

| exclusion category | distinct copies | families |
|---|---:|---:|
| D7 | 86 | 24 |
| UB, scalar-array extern or non-equivalent form | 13 | 6 |
| excluded by brief | 3 | 1 |
| frame pad or frame/regalloc search exhausted | 11 | 3 |
| far off | 37 | 11 |
| explicit register allocation / exhausted search | 32 | 10 |
| other device forms or spent searches | 47 | 15 |
| total OUT | 229 |  |

Reproduction: read FUNCTIONAL definitions from `git show 5c30a1b11:src/ovl/st*/...`, restrict to multi-copy stage families
in `tools/families.py --json`, and map renamed members back through base/current symbol addresses. Deduplicate `(unit, function)`
before counting; classify only the final in/excluded cell, case-insensitively. For example, the far+UB arg-slot row counts as UB,
which explains why the follow-up's 38 far-mentioned concrete rows below become 37 exclusively far-classified rows.

Device notes from the census (for a later device review, not this task): the MATCHING spark-packet siblings of F223/F375
(st0d `func_801093C8`/`func_80109498`, st0a `func_80109364`, st17) read a field early; st0e `func_80100B38` (MATCHING)
keeps the same single-use +0x500 pointer as its excluded sibling st14 `func_8010E03C` (F935); the MATCHING siblings of
F22 and F472 carry the D7 device that keeps their FUNCTIONAL copies out.

## Census

Sorted by lines off, then size. "F<n>" is the family's index in `tools/families.py --json` at the merge.

| family (size x copies) | member | file | state | lines off (2026-11-02) | earlier rounds | blocker | re-opening ruling or sibling | permuter run | in/excluded |
|---|---|---|---|---|---|---|---|---|---|
| F246 (116 x6) | st17 St17_timed_paired_script_actor_update | scene_text_groups | FUNCTIONAL | 0 (device form) | devsweep2/3, repromote2, d7conv1, functd7, families18, farmhits25, stageasm47 | early single-use pointer (D7) | siblings use same device | y (score 0 = device) | OUT: D7; sibling form is the device |
| F935 (116 x2) | st14 Stg_title_controller_run | boss_and_lake_group | FUNCTIONAL | 0 (device form) | devsweep2, repromote2, d7conv1, farmhits23/25, stageasm45/51/55 | +0x500 ptr held, one pass only | st0e Stg_title_controller_run MATCHING but uses the same D7 form | y | OUT: D7 (flag st0e sibling for audit) |
| F312 (164 x5) | st0b func_8010AB6C | effects_and_shots | FUNCTIONAL | 0 (device form) | as st0a | early fE read + order | - | n | OUT: moved-read device |
| F312 (164 x5) | st0d func_80109324 | near_actors_and_awards | FUNCTIONAL | 0 (device form) | as st0a | early fE read + order | - | n | OUT: moved-read device |
| F312 (164 x5) | st17 func_801028D0 | spark_groups | FUNCTIONAL | 0 (device form) | as st0a | early fE read + order | - | n | OUT: moved-read device |
| F312 (164 x5) | st17 func_80106848 | glow_sparks | FUNCTIONAL | 0 (device form) | as st0a | early fE read + order | - | n | OUT: moved-read device |
| F534 (168 x3) | st09 Stg_leaper_turn_back_step | leapers | FUNCTIONAL | 0 (device form) | devsweep2, d7conv1, functd7, farmhits23, stageasm35/39/47/49/53 | D7 sub pointer | st13:Stg_leaper_turn_back_step MATCHING (typed StgSubCC *sub, 2+ fields) | y (140k/210k, best 10) | IN(a): typed sub-record form (10-26) |
| F228 (180 x6) | st09 Stg_actor_reaction_begin | ground_objects | FUNCTIONAL | 0 (device form) | devsweep2, functd7, stageasm18/37, farmhits23, stagefam1 | single-store +348 address held across call | - | y | OUT: D7 single-use pointer |
| F228 (180 x6) | st0e Stg_actor_reaction_begin | ruins_actors | FUNCTIONAL | 0 (device form) | as st09 | D7 | - | y | OUT: D7 single-use pointer |
| F228 (180 x6) | st1d Stg_actor_reaction_begin | gunner_and_patrol | FUNCTIONAL | 0 (device form) | as st09 | D7 | - | y | OUT: D7 single-use pointer |
| F228 (180 x6) | st1d Stg_actor_reaction_begin_alt | enemy_shots | FUNCTIONAL | 0 (device form) | as st09 | D7 | - | y | OUT: D7 single-use pointer |
| F223 (208 x6) | st0b func_8010AC10 | effects_and_shots | FUNCTIONAL | 0 (device form) | as st0a | early read + order | as st0a | n | OUT: as st0a |
| F510 (220 x3) | st09 Stg_start_hit_knockback | leapers | FUNCTIONAL | 0 (device form) | devsweep2, functd7, farmhits23, families6/7, stageasm18/39/47/49/53, stagefam2 | D7 single use rec+0xCC | - | n | OUT: D7 single use |
| F510 (220 x3) | st0e Stg_start_hit_knockback | ruins_actors | FUNCTIONAL | 0 (device form) | devsweep2, functd7, farmhits23, families6/7, stageasm18/39/47/49/53, stagefam2 | D7 single use rec+0xCC | - | n | OUT: D7 single use |
| F375 (228 x4) | st0b func_8010ACE0 | effects_and_shots | FUNCTIONAL | 0 (device form) | devsweep2 spark search, stageasm44/55, repromote1 | early fE read + store order | st0a:80109364, st0d:80109498, st17:80102A44 MATCHING (same form) | n | OUT: sibling C holds the moved-read device |
| F829 (236 x2) | st05 Stg_turn_relative_to_player | roamers_and_spawns | FUNCTIONAL | 0 (device form) | d7-study, devsweep2, d7conv1, stageasm26/33/45/51 | typed StgSub* one field access only | - (11-02 needs field + typed pass) | n | OUT: D7 single use |
| F114 (244 x9) | st00 func_80110070 | scene_actors | FUNCTIONAL | 0 (device form) | devsweep1, farmhits22/23, stageasm12/26/33/39-55, stagefam4 | D2 self-store device | - | y | OUT: zero is device; honest 38 lines/220 B |
| F114 (244 x9) | st05 func_80122764 | stage_objects | FUNCTIONAL | 0 (device form) | as st00 | D2 self-stores | - | y | OUT: device-only zero |
| F114 (244 x9) | st06 func_8011DEA8 | flyers_and_routes | FUNCTIONAL | 0 (device form) | as st00 | D2 self-stores | - | y | OUT: device-only zero |
| F114 (244 x9) | st09 func_80113878 | slam_and_throwables | FUNCTIONAL | 0 (device form) | as st00 | D2 self-stores | - | y | OUT: device-only zero |
| F114 (244 x9) | st0b func_80111558 | effects_and_shots | FUNCTIONAL | 0 (device form) | as st00 | D2 self-stores | - | y | OUT: device-only zero |
| F114 (244 x9) | st13 func_80102C7C | text | FUNCTIONAL | 0 (device form) | as st00 | D2 self-stores | - | y | OUT: device-only zero |
| F114 (244 x9) | st14 func_801107AC | boss_and_lake_group | FUNCTIONAL | 0 (device form) | as st00 | D2 self-stores | - | y | OUT: device-only zero |
| F301 (248 x5) | st00 Stg_watch_init | ruin_objects | FUNCTIONAL | 0 (device form) | devsweep2, repromote3, swfix14/16, stageasm38/40/41/47 | -1 parked in a local (D4) | 11-01 named const local; sibs st09/st0e/st1a/st1d MATCHING | n | IN(b): const local if asm holds it pre-loop; else port sibling C |
| F820 (252 x2) | st0e func_80100BAC | text | FUNCTIONAL | 0 (device form) | families2/10, sweep88, farmhits23, stageasm39/47, stagefam7 | sub = rec+0x500 held across 2 calls, 1 use (D7) | - | n | OUT: D7 single-use held pointer |
| F820 (252 x2) | st14 func_8010E0B0 | boss_and_lake_group | FUNCTIONAL | 0 (device form) | families2, farmhits23, stageasm45/51/55, stagefam7 | single-use held pointer (D7) | - | n | OUT: D7 |
| F298 (268 x5) | st09 func_8010BED8 | ground_objects | FUNCTIONAL | 0 (device form) | devsweep2, d7-study, functd7, farmhits23/25, stageasm42/49/52/53, stagefam1 | D7 single use; permuter 10 only via junk new_var | - | y | OUT: D7 single use; permuter exhausted |
| F298 (268 x5) | st0e func_80103710 | ruins_actors | FUNCTIONAL | 0 (device form) | devsweep2, d7-study, functd7, farmhits23/25, stageasm42/49/52/53, stagefam1 | D7 single use; permuter 10 only via junk new_var | - | y | OUT: D7 single use; permuter exhausted |
| F298 (268 x5) | st14 func_8010A02C | interactive_and_patrol_actors | FUNCTIONAL | 0 (device form) | devsweep2, d7-study, functd7, farmhits23/25, stageasm42/49/52/53, stagefam1 | D7 single use; permuter 10 only via junk new_var | - | y | OUT: D7 single use; permuter exhausted |
| F487 (268 x3) | st09 func_801161E0 | leapers | FUNCTIONAL | 0 (device form) | devsweep2, d7-study, farmhits23, stageasm33/39/47/49/53, stagefam2 | single-use blkCC = rec+0xCC across call (D7) | - | n | OUT: D7 single-use pointer |
| F487 (268 x3) | st0e func_8010645C | ruins_actors | FUNCTIONAL | 0 (device form) | devsweep2, d7-study, farmhits23, stageasm33-53, stagefam2 | single-use held pointer (D7) | - | n | OUT: D7 |
| F367 (280 x4) | st06 func_8010DD70 | contribution_talkers | FUNCTIONAL | 0 (device form) | same | same | - | y | OUT: overlap store device |
| F367 (280 x4) | st06 func_8010E234 | contribution_talkers | FUNCTIONAL | 0 (device form) | same | same | - | y | OUT: overlap store device |
| F367 (280 x4) | st06 func_80112F34 | path_movers_and_talkers | FUNCTIONAL | 0 (device form) | same | same | - | y | OUT: overlap store device |
| F479 (308 x3) | st13 Stg_obj_init_child | objects_and_actors | FUNCTIONAL | 0 (device form) | d7-study, devsweep2, stageasm33/39/45/47/49/53/55, stagefam4 | D7 raw u32* &obj->f2C single use | - | n | OUT: D7 raw ptr single use |
| F164 (352 x7) | st09 func_8010A68C | ground_objects | FUNCTIONAL | 0 (device form) | sw29, smallasm2, stageasm7/31/47/52, farmhits23, devsweep2, functd7 | D7 raw rec+0x308 single use | - | n | OUT: D7 raw byte ptr single use |
| F164 (352 x7) | st0e func_801019DC | ruins_actors | FUNCTIONAL | 0 (device form) | sw29, smallasm2, stageasm7/31/47/52, farmhits23, devsweep2, functd7 | D7 raw rec+0x308 single use | - | n | OUT: D7 raw byte ptr single use |
| F164 (352 x7) | st14 func_801087E0 | interactive_and_patrol_actors | FUNCTIONAL | 0 (device form) | sw29, smallasm2, stageasm7/31/47/52, farmhits23, devsweep2, functd7 | D7 raw rec+0x308 single use | - | n | OUT: D7 raw byte ptr single use |
| F164 (352 x7) | st1a func_8010D124 | ground_actors | FUNCTIONAL | 0 (device form) | sw29, smallasm2, stageasm7/31/47/52, farmhits23, devsweep2, functd7 | D7 raw rec+0x308 single use | - | n | OUT: D7 raw byte ptr single use |
| F354 (360 x4) | st0a func_8010037C | text | FUNCTIONAL | 0 (device form) | devsweep2, stageasm12/16/44, repromote2 | early read / register-steering local | st11 func_8010011C, st17/st1d Stg_entry_setup MATCHING | n | IN(a): port sibling form; risk rect-table symbol shape |
| F22 (364 x18) | st04 func_80102E34 | text | FUNCTIONAL | 0 (device form) | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F22 (364 x18) | st05 func_8010E0D8 | near_actors | FUNCTIONAL | 0 (device form) | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F22 (364 x18) | st08 func_8010386C | near_actors | FUNCTIONAL | 0 (device form) | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F22 (364 x18) | st0a func_801056F0 | near_actors | FUNCTIONAL | 0 (device form) | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F22 (364 x18) | st0b func_80107F78 | scene_and_near_actors | FUNCTIONAL | 0 (device form) | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F22 (364 x18) | st0d func_801060A4 | near_actors_and_awards | FUNCTIONAL | 0 (device form) | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F22 (364 x18) | st19 func_80101B4C | text | FUNCTIONAL | 0 (device form) | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F206 (388 x6) | st05 func_8010B438 | hoppers_and_offset_actors | FUNCTIONAL | 0 (device form) | devsweep2, farmhits25 | single-use sub-record ptr across call (one halfword) | - | y | OUT: D7 (11-02 needs 2 distinct uses) |
| F285 (408 x5) | st09 Stg_actor_variant_init | ground_objects | FUNCTIONAL | 0 (device form) | devsweep2, farmhits23, stageasm33-55, stagefam1 | D7 block ptr across call (one use); VariantBlock view type | - | n | OUT: D7 |
| F285 (408 x5) | st0e Stg_actor_variant_init | ruins_actors | FUNCTIONAL | 0 (device form) | same | D7 | - | n | OUT: D7 |
| F285 (408 x5) | st14 Stg_actor_variant_init | interactive_and_patrol_actors | FUNCTIONAL | 0 (device form) | same | D7 | - | n | OUT: D7 |
| F350 (428 x4) | st0b func_80109DF4 | scene_and_near_actors | FUNCTIONAL | 0 (device form) | devsweep2, stageasm17/44/47/55/56, famport3/4 | store order + repeated read | st0a:Stg_row_table_alloc MATCHING; 11-01 store order | n (j451 form rejected) | IN(a): port st0a C (u8 counters, rec[0],[2],[4],[3]) |
| F350 (428 x4) | st17 func_80101B58 | flyby_actors | FUNCTIONAL | 0 (device form) | devsweep2, stageasm17-56, famport3/4 | store order device | st0a:Stg_row_table_alloc MATCHING; 11-01 store order | n | IN(a): port st0a C |
| F62 (468 x17) | st05 func_8010E244 | near_actors | FUNCTIONAL | 0 (device form) | devsweep2, repromote2, stageasm49/53 | repeated read | 16 MATCHING siblings (e.g. st03 func_801089C8) | n | IN(a): port sibling form (goto retry 11-01 also allowed) |
| F201 (472 x6) | st08 func_80108D18 | walkers_and_painter | FUNCTIONAL | 0 (device form) | as st03 | dead-init device (devsweep2) | - | y | OUT: zero is the device; honest 50 |
| F68 (500 x16) | st08 Stg_anim_palette_step | puff_and_tile_fx | FUNCTIONAL | 0 (device form) | devsweep2/3, stageasm44-55, swfix14, farmhits7, dwaudit | intermediate store | siblings st00/02/07/0d/13/14/15/16/1a/1e MATCHING | n | IN(a): port sibling one-store C |
| F450 (536 x3) | st06 func_80119EFC | flyers_and_routes | FUNCTIONAL | 0 (device form) | families18, devsweep2, stageasm39/47, stagefam2 | prologue gw for one byte read | - | n | OUT: early-address device |
| F706 (576 x2) | st00 func_80105DEC | leaping_actors | FUNCTIONAL | 0 (device form) | devsweep2/3, userpath58/59, stageasm47, stagefam4 | to_origin=&origin held, one pass (D7, D10) | - | n | OUT: D7 (one pass only; 11-02 needs field use + pass) |
| F706 (576 x2) | st09 func_80109C94 | kind_actors | FUNCTIONAL | 0 (device form) | devsweep3, farmhits23, stageasm49/53 | same | - | n | OUT: D7 |
| F443 (628 x3) | st13 Stg_scene_flag_wait_and_shrink | objects_and_actors | FUNCTIONAL | 0 (device form) | devsweep2, families14, farmhits23, stageasm39-55, stagefam4, swfix15 | single-field ptr &rec->f2C (D7) | - | n | OUT: 0 only with D7 device |
| F268 (1080 x5) | st09 func_8010A13C | ground_objects | FUNCTIONAL | 0 (device form) | devsweep2, swfix7, sweep70/98, farmhits23, stageasm42/49/52/53 | early read/address + store order | st00:func_80106B10, st1d:func_80113238 MATCHING; 11-01, 11-02 | n | IN(a): sibling C; store order/read reorder now allowed |
| F268 (1080 x5) | st1a func_8010CBD4 | ground_actors | FUNCTIONAL | 0 (device form) | devsweep2, swfix7, sweep70/98, farmhits23, stageasm42-53 | early read/address + store order | st00/st1d MATCHING; 11-01, 11-02 | n | IN(a): sibling C |
| F228 (180 x6) | st14 Stg_actor_reaction_begin | interactive_and_patrol_actors | FUNCTIONAL | 1 | as st09 | D7 | - | y | OUT: D7 single-use pointer |
| F855 (192 x2) | st0b Stg_object_step_then_fill_packet | effects_and_shots | FUNCTIONAL | 1 | devsweep2, repromote1/2, farmhits25, stageasm44/55, stagesingle2 | packet[4]/[3] store order only | st0e:Stg_object_step_then_fill_packet MATCHING; 2026-11-01 store-order ruling | y | IN(a): port st0e C; check reads-at-use, PS1-layout casts |
| F509 (224 x3) | st0e Stg_init_and_set_tile_node | switches_and_objects | FUNCTIONAL | 1 | devsweep2, repromote1/2, farmhits23/25, stageasm39/45/47/51/55, stagefam4 | store order only | 11-01 independent store order | y | IN(b): store order allowed if no read/call between stores |
| F509 (224 x3) | st13 Stg_init_and_set_tile_node | objects_and_actors | FUNCTIONAL | 1 | devsweep2, repromote1/2, farmhits23/25, stageasm39/45/47/51/55, stagefam4 | store order only | 11-01 independent store order | n | IN(b): store order allowed if no read/call between stores |
| F509 (224 x3) | st14 Stg_init_and_set_tile_node | stage_objects | FUNCTIONAL | 1 | devsweep2, repromote1/2, farmhits23/25, stageasm39/45/47/51/55, stagefam4 | store order only | 11-01 independent store order | y | IN(b): store order allowed if no read/call between stores |
| F830 (236 x2) | st19 func_80113048 | script_actors | FUNCTIONAL | 1 | stageasm38/39/40/41/47, devsweep2/3, farmhits24 | early single-use +0x4E0 pointer (D7) | st19:func_80114CC0 MATCHING, but via same D7 ptr | n | OUT: sibling's C holds blk early (device; sweep90) |
| F496 (248 x3) | st09 func_8010DB84 | ground_objects | FUNCTIONAL | 1 | devsweep2, d7conv1, functd7, farmhits23, stageasm42-55, stagefam1 | single-use s1 = r+0x348 across call (D7) | - | n | OUT: D7 single-use held pointer |
| F496 (248 x3) | st14 func_8010BCD8 | interactive_and_patrol_actors | FUNCTIONAL | 1 | devsweep2, d7conv1, functd7, farmhits23, stageasm42-55, stagefam1 | single-use held pointer (D7) | - | n | OUT: D7 |
| F496 (248 x3) | st1a func_8010DDAC | ground_actors | FUNCTIONAL | 1 | devsweep2, d7conv1, functd7, farmhits23, stageasm42-55, stagefam1 | single-use held pointer (D7) | - | n | OUT: D7 |
| F822 (248 x2) | st13 func_8010103C | text | FUNCTIONAL | 1 | devsweep2, repromote2, d7conv1, stageasm18/33/49/53, stagefam1 | single-use +0x4E0 ptr across call | - | y | OUT: D7 |
| F822 (248 x2) | st1a func_80116C10 | actor_chaser | FUNCTIONAL | 1 | devsweep2, stageasm42/52, stagefam1 | same | - | n | OUT: D7 |
| F487 (268 x3) | st13 func_80103C20 | text | FUNCTIONAL | 1 | devsweep2, d7-study, farmhits23, stageasm33-53, stagefam2 | single-use held pointer (D7) | - | n | OUT: D7 |
| F534 (168 x3) | st0e Stg_leaper_turn_back_step | ruins_actors | FUNCTIONAL | 2 | devsweep2, d7conv1, functd7, farmhits23, stageasm35-53 | D7 sub pointer | st13:Stg_leaper_turn_back_step MATCHING (10-26 typed sub) | y | IN(a): typed sub-record form |
| F515 (208 x3) | st0e Stg_hit_switch_press | switches_and_objects | FUNCTIONAL | 2 | devsweep2, farmhits23/25, stageasm18/45/49/53/55, stagefam4 | D7 raw u32* f2C single use | - | y | OUT: D7 single use; permuter 195/205 |
| F515 (208 x3) | st14 Stg_hit_switch_press | stage_objects | FUNCTIONAL | 2 | devsweep2, farmhits23/25, stageasm18/45/49/53/55, stagefam4 | D7 raw u32* f2C single use | - | y | OUT: D7 single use; permuter 195/205 |
| F367 (280 x4) | st06 func_8010C0F4 | near_actors | FUNCTIONAL | 2 | devsweep2, repromote2, farmhits25, stageasm39/47, stagefam6 | overlapping word+halfword store at +0x15C | - | y | OUT: overlap store device (width, not order) |
| F478 (308 x3) | st05 func_80121770 | stage_objects | FUNCTIONAL | 3 | families3, smallasm2, stageasm6/21/25/49/53, stagefam2, walkstops1, sweep100 | 6-byte probe UB; defined 8-byte costs an insn | - | y | OUT: UB form needed |
| F478 (308 x3) | st08 func_8010A418 | walkers_and_painter | FUNCTIONAL | 3 | families3, smallasm2, stageasm6/21/25/49/53, stagefam2, walkstops1, sweep100 | 6-byte probe UB; defined 8-byte costs an insn | - | y | OUT: UB form needed |
| F675 (836 x2) | st09 func_80114A18 | slam_and_throwables | FUNCTIONAL | 3 | families13, stageasm13/33/49/53, stagefam4 | prologue addiu order | - | n | OUT: all 6 orders exhausted (families13); functest |
| F501 (232 x3) | st09 Stg_ground_obj_mode1_watch | ground_objects | FUNCTIONAL | 4 | devsweep2, farmhits23, functd7, stageasm33-53, stagefam2 | flags address held across a call | - | n | OUT: D7 single-use pointer |
| F501 (232 x3) | st1a Stg_ground_obj_mode1_watch | ground_actors | FUNCTIONAL | 4 | as st09 | D7 | - | n | OUT: D7 |
| F468 (384 x3) | st09 func_8010F8E8 | ground_objects | FUNCTIONAL | 4 | devsweep2, farmhits23, stageasm33-53, stagefam2 | early table reads + store order | - (early read not covered by store-order ruling) | n | OUT: early-read device remains |
| F468 (384 x3) | st13 func_8011043C | objects_and_actors | FUNCTIONAL | 4 | as st09 | early read + order | - | n | OUT: early-read device |
| F468 (384 x3) | st1a func_8010FB10 | ground_actors | FUNCTIONAL | 4 | as st09 | early read + order | - | n | OUT: early-read device |
| F206 (388 x6) | st06 func_80108F6C | near_actors | FUNCTIONAL | 4 | devsweep2, farmhits25 | D7 new_var only hits 0 | - | y | OUT: D7 |
| F206 (388 x6) | st0a func_801029CC | text | FUNCTIONAL | 4 | devsweep2, farmhits25 | D7 | - | y | OUT: D7 |
| F206 (388 x6) | st0c Stg_hopper_chase_player | text | FUNCTIONAL | 4 | devsweep2, farmhits25 | D7 | - | y | OUT: D7 |
| F206 (388 x6) | st11 func_80101218 | text | FUNCTIONAL | 4 | devsweep2, farmhits25 | D7 | - | y | OUT: D7 |
| F696 (628 x2) | st00 func_8010C35C | scene_actors | FUNCTIONAL | 4 | farmperm4, farmhits7/8, swfix14, stageasm47, hard.md:801 | swap / second D_8009884C use via local | st13 func_801134E4 MATCHING | y | IN(a): port sibling form; risk sibling's global-local may be a device |
| F501 (232 x3) | st13 Stg_ground_obj_mode1_watch | objects_and_actors | FUNCTIONAL | 5 | as st09 | D7 | - | n | OUT: D7 |
| F298 (268 x5) | st1d func_8010E278 | gunner_and_patrol | FUNCTIONAL | 5 | devsweep2, d7-study, functd7, farmhits23/25, stageasm42/49/52/53, stagefam1 | D7 single use; permuter 10 only via junk new_var | - | y | OUT: D7 single use; permuter exhausted |
| F472 (332 x3) | st09 func_8010D6EC | ground_objects | FUNCTIONAL | 5 | devsweep2, functd7, d7conv1, farmhits23, stageasm33/45/55 | D7 sub used once (call or flags) | - (st1a 8010D914 MATCHING carries same device) | n | OUT: D7 single use |
| F298 (268 x5) | st1d Stg_chase_player_timed_b | patrol_actors | FUNCTIONAL | 6 | devsweep2, d7-study, functd7, farmhits23/25, stageasm42/49/52/53, stagefam1 | D7 single use; permuter 10 only via junk new_var | - | y | OUT: D7 single use; permuter exhausted |
| F472 (332 x3) | st14 func_8010B840 | interactive_and_patrol_actors | FUNCTIONAL | 6 | farmhits23, stageasm45/51/55 | D7 byte ptr across mode-handler call | - (st1a sibling has same device) | n | OUT: D7 raw byte ptr |
| F465 (400 x3) | st09 func_8010E7BC | ground_objects | FUNCTIONAL | 6 | devsweep2, repromote2, farmhits23, stageasm33/42/52, stagefam2 | early table load + store order | 11-01 store order; 11-02 unobservable field reorder | n | IN(b): if the early load reads nothing the stores write |
| F465 (400 x3) | st13 func_8010F310 | objects_and_actors | FUNCTIONAL | 6 | devsweep2, repromote2, farmhits23, stageasm33/42/52, stagefam2 | early table load + store order | 11-01 store order; 11-02 unobservable field reorder | n | IN(b): if the early load reads nothing the stores write |
| F465 (400 x3) | st1a func_8010E9E4 | ground_actors | FUNCTIONAL | 6 | devsweep2, repromote2, farmhits23, stageasm33/42/52, stagefam2 | early table load + store order | 11-01 store order; 11-02 unobservable field reorder | n | IN(b): if the early load reads nothing the stores write |
| F193 (644 x6) | st05 func_8010A9EC | roamers_and_spawns | FUNCTIONAL | 6 | farmperm4, swfix15, farmhits7/25 | store order (permuter 240 by reorder) | 11-01 independent store order never a device | y | IN(b): apply the store reorder |
| F371 (260 x4) | st0a func_8010B444 | woods_boss | FUNCTIONAL | 7 | families10, stage rounds | regalloc a0 vs s0 | - | y | OUT: regalloc, permuter exhausted |
| F479 (308 x3) | st0e Stg_obj_init_child | switches_and_objects | FUNCTIONAL | 7 | d7-study, devsweep2, stageasm33/39/45/47/49/53/55, stagefam4 | D7 raw u32* &obj->f2C single use | - | n | OUT: D7 raw ptr single use |
| F479 (308 x3) | st14 Stg_obj_init_child | stage_objects | FUNCTIONAL | 7 | d7-study, devsweep2, stageasm33/39/45/47/49/53/55, stagefam4 | D7 raw u32* &obj->f2C single use | - | n | OUT: D7 raw ptr single use |
| F350 (428 x4) | st0d func_801085AC | near_actors_and_awards | FUNCTIONAL | 7 | devsweep2, stageasm17-56, famport3/4 | store order + repeated read | st0a:Stg_row_table_alloc MATCHING; 11-01 store order | n | IN(a): port st0a C; functest exists |
| F403 (88 x4) | st0a func_8010B710 | woods_boss | FUNCTIONAL | 8 | families3, dwaudit, stageasm12/15/44, famport3 (siblings) | shorter schedule of abs distance | st0c/st10/st11 Stg_step_angle_away MATCHING (famport3 unsigned magnitude) | n (job lost) | IN(a): port famport3 form; caveat twin 8010B768, name, functest |
| F404 (88 x4) | st0a func_8010B768 | woods_boss | FUNCTIONAL | 8 | families3, dwaudit, stageasm12/15/44, smallasm1 | schedule; dwaudit dead `d` store | st0c/st10/st11 Stg_step_angle_toward MATCHING (famport3) | n | IN(a): port sibling form; risk pair twin func_8010B710 shares functest |
| F559 (128 x3) | st09 Stg_actor_hit_hop_launch | ground_objects | FUNCTIONAL | 8 | families3/18, smallasm1, stageasm13/33, farmhits12, stagefam1 | cc1 hoists lbu; score 0 needs do{}while(0) | - | y | OUT: scheduling device only |
| F559 (128 x3) | st14 Stg_actor_hit_hop_launch | interactive_and_patrol_actors | FUNCTIONAL | 8 | stageasm24/34/45/51/55 | same | - | y | OUT: do{}while(0) device |
| F559 (128 x3) | st1a Stg_actor_hit_hop_launch | ground_actors | FUNCTIONAL | 8 | stageasm1/36/42/52 | same | - | y | OUT: do{}while(0) device |
| F228 (180 x6) | st13 Stg_actor_reaction_begin | objects_and_actors | FUNCTIONAL | 8 | as st09 | scheduling | - | y | OUT: honest 8, prior searches done |
| F304 (224 x5) | st06 func_8011C0CC | flyers_and_routes | FUNCTIONAL | 8 | smallasm1, stageasm2-56, families15, famport1/3, sweep91, stagefam6 | s2/s3 alloc of index and record ptr | - | y | OUT: regalloc; 301k-iter permuter only idx++/-- noise |
| F304 (224 x5) | st0b func_8010F3B8 | effects_and_shots | FUNCTIONAL | 8 | as st06 | s2/s3 alloc | - | y | OUT: regalloc, permuter noise |
| F304 (224 x5) | st17 func_801105F8 | point_actors_shots | FUNCTIONAL | 8 | as st06 | s2/s3 alloc | - | y | OUT: regalloc |
| F304 (224 x5) | st19 func_80109A38 | proximity_actor_shots | FUNCTIONAL | 8 | as st06 | s2/s3 alloc | - | y | OUT: regalloc |
| F738 (436 x2) | st1a func_80122DEC | boss_and_shots | FUNCTIONAL | 8 | families10, farmhits12, ovlbig3, smallasm2, stageasm24/42/52, swfixst1b | product result v0 vs t2 | - | y | OUT: regalloc; >270k iterations |
| F738 (436 x2) | st1a func_80122FA0 | boss_and_shots | FUNCTIONAL | 8 | as 80122DEC | as 80122DEC | - | y | OUT: regalloc, exhausted |
| F722 (512 x2) | st00 func_80114170 | ruin_objects | FUNCTIONAL | 9 | devsweep2, farmhits23/25, stageasm33-53, hard.md, stagefam4 | single-byte pointer hold | - | y | OUT: D7 |
| F722 (512 x2) | st09 func_80118DC0 | tile_triggers_and_shootables | FUNCTIONAL | 9 | as st00 | D7 | - | y | OUT: D7; st09 search failed review |
| F285 (408 x5) | st13 Stg_actor_variant_init | objects_and_actors | FUNCTIONAL | 10 | same | D7 | - | n | OUT: D7 |
| F285 (408 x5) | st1d Stg_actor_variant_init | patrol_actors | FUNCTIONAL | 10 | same | D7 | - | n | OUT: D7 |
| F68 (500 x16) | st0b Stg_anim_palette_step | effects_and_shots | FUNCTIONAL | 10 | devsweep2/3, stageasm44-55, swfix14, farmhits7, dwaudit | intermediate store | siblings MATCHING (one store + shared slot, 10-25) | n | IN(a): port sibling C |
| F246 (116 x6) | st06 St06_table_cue_actor_update | leashed_scene_actors | FUNCTIONAL | 11 | families18, stageasm35/39/47 | early single-use +0x4E0 pointer (D7) | st0b x3, st17:St17_group_0B_actor_update MATCHING, but via same D7 ptr | n | OUT: siblings match only with the D7 device (devicelint gap) |
| F68 (500 x16) | st05 func_8012D61C | timed_trial | FUNCTIONAL | 11 | devsweep2/3, stageasm44-55, swfix14, farmhits7, dwaudit | intermediate store; a1/a2 swap | siblings MATCHING | y | IN(a): sibling C first; swap may persist |
| F68 (500 x16) | st17 Stg_anim_palette_step | point_actors_shots | FUNCTIONAL | 11 | devsweep2/3, stageasm44-55, swfix14, farmhits7, dwaudit | intermediate store | siblings MATCHING (one store + shared slot, 10-25) | n | IN(a): port sibling C |
| F68 (500 x16) | st1d Stg_anim_palette_step | key_door | FUNCTIONAL | 11 | devsweep2/3, stageasm44-55, swfix14, farmhits7, dwaudit | intermediate store | siblings MATCHING (one store + shared slot, 10-25) | n | IN(a): port sibling C |
| F515 (208 x3) | st13 Stg_hit_switch_press | objects_and_actors | FUNCTIONAL | 12 | devsweep2, farmhits23/25, stageasm18/45/49/53/55, stagefam4 | D7 raw u32* f2C single use | - | y | OUT: D7 single use; permuter 195/205 |
| F304 (224 x5) | st10 func_8010A584 | walker_and_shots | FUNCTIONAL | 12 | as st06 | s2/s3 alloc | - | y | OUT: regalloc |
| F378 (212 x4) | st0a func_8010A350 | woods_boss | FUNCTIONAL | 13 | functd7, famport3 | D7 single use rec+0x2E8 | Stg_timed_retreat_step st0c/st10/st11 (famport3, typed StgSub2E8 2+ fields) | n | IN(a): sibling's typed sub-record form; check st0a field offsets |
| F675 (836 x2) | st00 func_8011085C | scene_actors | FUNCTIONAL | 13 | families13, stageasm19/47, stagefam4 | prologue addiu order (s4 before s1) | - | n | OUT: regalloc order; all 6 statement orders tried |
| F271 (776 x5) | st00 Stg_bounce_update | charging_actors | FUNCTIONAL | 14 | hard-st00, swfix, farmperm4, farmhits7/8/23, stageasm33-55, stagefam1 | cross-jump merges final negation | - | y | OUT: better forms negate twice/not equivalent |
| F271 (776 x5) | st09 Stg_bounce_update | ground_attacker | FUNCTIONAL | 14 | as st00 | cross-jump | - | y | OUT: no new angle |
| F271 (776 x5) | st14 Stg_bounce_update | actor_attacks | FUNCTIONAL | 14 | as st00 | cross-jump | - | y | OUT: no new angle |
| F271 (776 x5) | st1a Stg_bounce_update | near_actor_modes | FUNCTIONAL | 14 | as st00 | cross-jump | - | y | OUT: no new angle |
| F271 (776 x5) | st1d Stg_bounce_update | patrol_actors | FUNCTIONAL | 14 | as st00 | cross-jump | - | y | OUT: no new angle |
| F189 (1032 x6) | st0a func_801131C4 | shots_and_particles | FUNCTIONAL | 14 | devsweep2/3, famport3, farmhits25, stageasm44/47/56, sweep98 | store order (D10) | st05:Stg_shot_init, st0c:Stg_shot_init, st10:func_8010AF9C MATCHING; 11-01 | n | IN(a): port sibling C |
| F189 (1032 x6) | st11 func_801076F8 | npcs_and_shooters | FUNCTIONAL | 14 | devsweep2/3, famport3, farmhits25, stageasm44-56, sweep98 | store order | st05/st0c/st10 MATCHING; 11-01 store order | n | IN(a): port sibling C; functest exists |
| F189 (1032 x6) | st17 func_801128C4 | point_actors_shots | FUNCTIONAL | 14 | devsweep2/3, famport3, farmhits25, stageasm44-56, sweep98 | regalloc local + store order | st05/st0c/st10 MATCHING; 11-01 | n | IN(a): drop the local, use sibling C |
| F443 (628 x3) | st0e Stg_scene_flag_wait_and_shrink | switches_and_objects | FUNCTIONAL | 15 | devsweep2, families14, farmhits23, stageasm39-55, stagefam4, swfix15 | single-field ptr &rec->f2C (D7) + call per arm | - | n | OUT: D7 single-field pointer; direct read 12 lines |
| F443 (628 x3) | st14 Stg_scene_flag_wait_and_shrink | stage_objects | FUNCTIONAL | 15 | devsweep2, families14, farmhits23, stageasm39-55, stagefam4, swfix15 | single-field ptr (D7) | - | n | OUT: D7 device |
| F274 (724 x5) | st14 Stg_actor_knockback_step | interactive_and_patrol_actors | FUNCTIONAL | 15 | stageasm28/45/51/55, farmhits17 | stageasm28 refused duplicated shared store/call | st09 func_8010CDEC, st0e Stg_actor_knockback_step, st13, st1d MATCHING | y | IN(a): port sibling form; risk the duplicated-tail form must pass review |
| F371 (260 x4) | st11 func_80106D00 | npcs_and_shooters | FUNCTIONAL | 16 | stage rounds | regalloc a0 vs s0 | - | y | OUT: regalloc, permuter exhausted |
| F164 (352 x7) | st13 func_8010C0DC | objects_and_actors | FUNCTIONAL | 16 | sw29, smallasm2, stageasm7/31/47/52, farmhits23, devsweep2, functd7 | D7 raw rec+0x308 single use | - | n | OUT: D7 raw byte ptr single use |
| F22 (364 x18) | st11 func_801022CC | text | FUNCTIONAL | 16 | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F371 (260 x4) | st0c func_801083C4 | turning_and_leashed_actors | FUNCTIONAL | 17 | stage rounds | regalloc a0 vs s0 | - | y | OUT: regalloc, permuter exhausted |
| F371 (260 x4) | st10 func_801080E8 | npcs_and_shooters | FUNCTIONAL | 17 | stage rounds | regalloc a0 vs s0 | - | y | OUT: regalloc, permuter exhausted |
| F22 (364 x18) | st13 func_80109BEC | objects_and_actors | FUNCTIONAL | 17 | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F431 (820 x3) | st0e func_8010A2A4 | switches_and_objects | FUNCTIONAL | 17 | devsweep2, families10, farmhits23, stageasm33-55, sweep66/67/69, stagefam4 | raw single-field ptr across calls | - | n | OUT: D7; zero path reuses heading as scratch |
| F431 (820 x3) | st13 func_80105F14 | objects_and_actors | FUNCTIONAL | 17 | as st0e | D7 | - | n | OUT: D7 |
| F431 (820 x3) | st14 func_801023E4 | stage_objects | FUNCTIONAL | 17 | as st0e | D7 | - | n | OUT: D7 |
| F312 (164 x5) | st0a func_801091F0 | woods_boss | FUNCTIONAL | 19 | devsweep2 spark search, famport3/4, stageasm12-56, smallasm1, sw29, swfix27, stagefam6 | fE load hoisted ahead of unrelated stores | - (store-order ruling excludes moved reads) | n | OUT: moves a read, not pure store order |
| F786 (316 x2) | st13 func_80100CA0 | text | FUNCTIONAL | 19 | sweep82/83, stageasm18/24/42/49/52/53, farmhits24, walkstops1, stagefam2 | early rec+0x4E0 in s1 across call (D7) | - | y (MATCH used the device) | OUT: D7; functest exists |
| F510 (220 x3) | st13 func_80103B44 | text | FUNCTIONAL | 21 | devsweep2, functd7, farmhits23, families6/7, stageasm18/39/47/49/53, stagefam2 | D7 single use rec+0xCC | - | n | OUT: D7 single use |
| F478 (308 x3) | st06 func_8011CEB4 | flyers_and_routes | FUNCTIONAL | 21 | families3, smallasm2, stageasm6/21/25/49/53, stagefam2, walkstops1, sweep100 | 6-byte probe UB; defined 8-byte costs an insn | - | y | OUT: UB form needed |
| F786 (316 x2) | st1a func_80116874 | actor_chaser | FUNCTIONAL | 21 | sweep82/83, stageasm18-53, farmhits24, walkstops1, stagefam2 | early held pointer (D7) | - | y (device) | OUT: D7 |
| F164 (352 x7) | st00 func_80107060 | interactive_objects | FUNCTIONAL | 21 | sw29, smallasm2, stageasm7/31/47/52, farmhits23, devsweep2, functd7 | D7 raw rec+0x308 single use | - | n | OUT: D7 raw byte ptr single use |
| F164 (352 x7) | st1d func_80113788 | interactive_object | FUNCTIONAL | 21 | sw29, smallasm2, stageasm7/31/47/52, farmhits23, devsweep2, functd7 | D7 raw rec+0x308 single use | - | n | OUT: D7 raw byte ptr single use |
| F22 (364 x18) | st0f func_80101C4C | text | FUNCTIONAL | 22 | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F22 (364 x18) | st12 func_801027E0 | near_actor_modes | FUNCTIONAL | 22 | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F22 (364 x18) | st1c func_801010C0 | text | FUNCTIONAL | 22 | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F757 (372 x2) | st0d func_801042D0 | text | FUNCTIONAL | 22 | as st0b | as st0b | - | n | OUT: far, no ABI angle |
| F22 (364 x18) | st03 func_8010885C | near_actors | FUNCTIONAL | 23 | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F466 (396 x3) | st05 func_80121314 | stage_objects | FUNCTIONAL | 23 | stage rounds | regalloc + schedule | - | y | OUT: regalloc/schedule, no form left |
| F456 (456 x3) | st05 func_8012114C | stage_objects | FUNCTIONAL | 23 | families9/10, stageasm3/33/49/53, stagefam2 | x/z t0/a3 swap; typed StgSubCCCell used | - | n | OUT: register allocation, no form left |
| F450 (536 x3) | st05 func_80129ACC | stage_objects | FUNCTIONAL | 23 | stageasm33/49/53, stagefam2 | gw early address in prologue (families18) | - | n | OUT: early-address device, no new angle (stagefam2) |
| F482 (300 x3) | st09 Stg_actor_init | ground_objects | FUNCTIONAL | 24 | families3/10, stageasm5/45/49/52/53/55, sweep82, walkstops1, farmwalk1, stagefam1 | view types +0x348/+0x358 address-only | - | n | OUT: address-only views are D7 devices |
| F482 (300 x3) | st1a Stg_actor_init | ground_actors | FUNCTIONAL | 24 | families3/10, stageasm5/45/49/52/53/55, sweep82, walkstops1, farmwalk1, stagefam1 | view types +0x348/+0x358 address-only | - | n | OUT: address-only views are D7 devices |
| F360 (316 x4) | st0c func_80107C1C | turning_and_leashed_actors | FUNCTIONAL | 24 | as st0a | overlap views / parked value | - | y | OUT: far, honest-field angle spent |
| F482 (300 x3) | st14 Stg_actor_init | interactive_and_patrol_actors | FUNCTIONAL | 25 | families3/10, stageasm5/45/49/52/53/55, sweep82, walkstops1, farmwalk1, stagefam1 | view types +0x348/+0x358 address-only | - | n | OUT: address-only views are D7 devices |
| F757 (372 x2) | st0b func_80111E90 | effects_and_shots | FUNCTIONAL | 25 | families3, smallasm2, stageasm2/17/44, famport3/4, stagefam3 | outgoing stack words at Stg_rowtab_create; closest needs conflicting decl | - | n | OUT: far; true prototypes retried |
| F450 (536 x3) | st08 func_8010F024 | awards_and_trials | FUNCTIONAL | 25 | families18, stageasm10/33/49/53 | same | - | n | OUT: early-address device |
| F22 (364 x18) | st10 func_80103010 | text | FUNCTIONAL | 26 | devsweep2, functd7, d7-study, stageasm26/44/45/49/53/56, famport3, leftover1 | D7 single-use tail ptr +0x348 | - (MATCHING st06/0c/1a/1b carry same device) | n | OUT: D7 single use still a device |
| F360 (316 x4) | st10 func_80107940 | npcs_and_shooters | FUNCTIONAL | 27 | as st0a | as st0a | - | y | OUT: far |
| F360 (316 x4) | st11 func_80106558 | npcs_and_shooters | FUNCTIONAL | 27 | as st0a | as st0a | - | y | OUT: far |
| F129 (424 x8) | st03 func_8011137C | walkers | FUNCTIONAL | 28 | families3/10, famport2/3, farmhits14, smallasm2, stageasm17/33/45-56, sweep100, stagefam5 | diff register + final f44 update (RMW, not pure store order) | - (0x48 frame lifted by typed St03Route) | y | OUT: regalloc; 20-line variant was a reused-local device |
| F129 (424 x8) | st06 func_8011FC94 | flyers_and_routes | FUNCTIONAL | 30 | as st03, stageasm6 | diff register, f44 order | - | y | OUT: regalloc, far |
| F223 (208 x6) | st0a func_80109294 | woods_boss | FUNCTIONAL | 31 | devsweep2 spark search, stageasm12/44/55, repromote1 | early fE read + store order | st0d:801093C8, st17 x3 MATCHING (same early-read form) | n | OUT: sibling C holds the moved-read device; flag siblings |
| F499 (236 x3) | st03 func_80113DB8 | hoverers_tile_cubes | FUNCTIONAL | 31 | devsweep2, repromote1, stageasm26/45/51 | store order (arg0[8]++ placement) | st13 func_8011465C, st1b func_8010BEBC MATCHING | n | IN(a): port sibling C; ++ is a read, not pure store order |
| F787 (312 x2) | st00 func_8010D9A8 | scene_actors | FUNCTIONAL | 35 | families3/10, smallasm2, stageasm19/47/48/50, stagefam6 | early &counter local in a3 (refused) | - | n | OUT: early-address device |
| F787 (312 x2) | st00 func_8010E6E0 | scene_actors | FUNCTIONAL | 35 | same | same | - | n | OUT: early-address device |
| F756 (372 x2) | st00 func_80112568 | ruin_objects | FUNCTIONAL | 36 | ptrorder, swfix14, stageasm13/47/49/53, stagefam4, farmhits7/24 | best form needs scalar view of count array | - (10-28 refusal holds) | y | OUT: scalar extern for array refused |
| F756 (372 x2) | st09 func_80118704 | tile_triggers_and_shootables | FUNCTIONAL | 36 | ptrorder, swfix14, stageasm13/47/49/53, stagefam4, farmhits7/24 | best form needs scalar view of count array | - (10-28 refusal holds) | y | OUT: scalar extern for array refused |
| F114 (244 x9) | st0a func_80112638 | shots_and_particles | FUNCTIONAL | 38 | as st00 | D2 needed for zero | - | y | OUT: far, no new angle |
| F360 (316 x4) | st0a func_8010AC9C | woods_boss | FUNCTIONAL | 38 | families3, smallasm2, stageasm34/44, famport3/4, stagefam3 | 2-3 line drafts used overlapping word views | - | y | OUT: far; zero search parked a value (device) |
| F829 (236 x2) | st03 Stg_turn_relative_to_player | near_actors | FUNCTIONAL | 39 | d7-study, devsweep2, d7conv1, stageasm26/33/45/51 | typed StgSub* one field access only | - (11-02 needs field + typed pass) | n | OUT: D7 single use |
| F760 (360 x2) | st00 func_8010C6B8 | scene_actors | FUNCTIONAL | 40 | families3, smallasm2, stageasm19/45/47/51, swfix14, farmhits24, stagefam6 | fake overlapping view / volatile slot walker | 11-01 array-walking cursor (stagefam6 marked In) | n | IN(b): slot walker as typed array cursor |
| F445 (572 x3) | st05 func_8012A16C | stage_objects | FUNCTIONAL | 41 | families9/10/12, smallasm2, stageasm3-53, sweep100, stagefam2 | speed diff / flag lifetime | - (st06/st08 siblings ASM) | y | OUT: far, three farm searches |
| F687 (692 x2) | st00 func_80108220 | interactive_objects | FUNCTIONAL | 41 | families11, stageasm19/29/47 | load order / regalloc in patrol branches | st09 func_801106F0 MATCHING | n | IN(a): port sibling form; risk s16[4] rect table decls |
| F436 (700 x3) | st13 Stg_row_spawn_walk | objects_and_actors | FUNCTIONAL | 41 | as st0e | as st0e | - | y | OUT: far |
| F760 (360 x2) | st02 func_80102ADC | text | FUNCTIONAL | 42 | families3, smallasm2, stageasm19/45/47/51, swfix14, farmhits24, stagefam6 | fake overlapping view / volatile slot walker | 11-01 array-walking cursor (stagefam6 marked In) | n | IN(b): slot walker as typed array cursor |
| F193 (644 x6) | st0c func_80101E90 | text | FUNCTIONAL | 42 | stagefam3:75 | as st06 | 10-26 typed sub-record + 11-01 store order | n | IN(b): as st06 |
| F339 (920 x4) | st09 func_801174E0 | sprite_fx | FUNCTIONAL | 42 | stageasm49, stagefam5, farmhits24 | alloc/scheduling (shared packet tails) | - | y | OUT: search done, no device-free angle |
| F339 (920 x4) | st11 func_801090A8 | vram_strip_scroll | FUNCTIONAL | 42 | same | same | - | y | OUT: search done |
| F129 (424 x8) | st08 func_8010B0A0 | walkers_and_painter | FUNCTIONAL | 43 | as st03 | diff register, f44 order | - | y | OUT: regalloc, far |
| F18 (552 x18) | st03 Stg_wander_pick | near_actors | FUNCTIONAL | 43 | devsweep2, card-t9zw, sweep76 | u16 copy of z term + s16 depth | 17 MATCHING sibs (st12 via sweep76); narrow width 10-23 | n | IN(a): port sibling C; check its u16 copy is asm-shown width |
| F129 (424 x8) | st05 func_80123878 | stage_objects | FUNCTIONAL | 44 | as st03; families3 permuter best 2005 | diff register, f44 order | - | y | OUT: regalloc, far from 8 lines |
| F129 (424 x8) | st12 func_80106F28 | walker_route_actor | FUNCTIONAL | 44 | as st03 | diff register, f44 order | - | y | OUT: regalloc, far |
| F129 (424 x8) | st19 func_8010B64C | proximity_actor_shots | FUNCTIONAL | 44 | as st03 | diff register, f44 order | - | y | OUT: regalloc, far |
| F129 (424 x8) | st1b func_8010A380 | route_actor | FUNCTIONAL | 44 | as st03 | diff register, f44 order | - | y | OUT: regalloc, far |
| F201 (472 x6) | st03 Stg_intro_step | walkers | FUNCTIONAL | 50 | farmhits1, devsweep2, famport3, walkstops1, farmwalk1, sweep82, sw29 | only match is `s16 turn = 0` device | - | y | OUT: device-only zero; no new angle |
| F201 (472 x6) | st10 Stg_intro_step | walker_and_shots | FUNCTIONAL | 50 | as st03 | as st03 | - | y | OUT: no new angle |
| F201 (472 x6) | st12 func_80105DA0 | walker_route_actor | FUNCTIONAL | 50 | as st03 | as st03 | - | y | OUT: no new angle |
| F201 (472 x6) | st13 func_80110E1C | walker | FUNCTIONAL | 50 | as st03 | as st03 | - | y | OUT: no new angle |
| F201 (472 x6) | st1b Stg_intro_step | walker_talk_actor | FUNCTIONAL | 50 | as st03 | as st03 | - | y | OUT: no new angle |
| F206 (388 x6) | st10 func_80101F5C | text | FUNCTIONAL | 55 | devsweep2, farmhits25 | D7 + shape | - | y | OUT: D7 |
| F667 (948 x2) | st05 func_80115430 | leashed_route_actors | FUNCTIONAL | 57 | families9/10, stageasm33, sweep100, stagefam2 | route/state fallthrough | - | n | OUT: far |
| F667 (948 x2) | st05 func_801157E4 | leashed_route_actors | FUNCTIONAL | 57 | as 80115430 | as 80115430 | - | n | OUT: far |
| F435 (720 x3) | st05 func_801214A0 | stage_objects | FUNCTIONAL | 59 | sweep100, stageasm | alloc/scheduling; siblings st06/st08 ASM | - | y | OUT: search done (permuter best 2295), no sibling or ruling |
| F497 (248 x3) | st0e func_8010E2D4 | switches_and_objects | FUNCTIONAL | 64 | lane1 248 B frame family | - | - | - | OUT: excluded by the brief (248 B frame family) |
| F497 (248 x3) | st14 func_80105D28 | stage_objects | FUNCTIONAL | 64 | lane1 248 B frame family | - | - | - | OUT: excluded by the brief (248 B frame family) |
| F497 (248 x3) | st1a func_801292AC | effects | FUNCTIONAL | 64 | lane1 248 B frame family | - | - | - | OUT: excluded by the brief (248 B frame family) |
| F466 (396 x3) | st06 func_8011CA58 | flyers_and_routes | FUNCTIONAL | 66 | stageasm6, later rounds | regalloc + schedule | - | y | OUT: regalloc/schedule, no form left |
| F719 (520 x2) | st0b func_80115068 | effects_and_shots | FUNCTIONAL | 72 | stageasm2/23/44/55, farmhits12, families10, walkstops1 | frame 0x48 vs 0x40: frame pad, no sibling-shared slot (both copies FUNCTIONAL) | - | n | OUT: frame pad with no sibling-shared slot |
| F719 (520 x2) | st0e func_8010D9F8 | switches_and_objects | FUNCTIONAL | 72 | stageasm2/23/44/55, farmhits12, families10, walkstops1 | frame 0x48 vs 0x40: frame pad, no sibling-shared slot (both copies FUNCTIONAL) | - | n | OUT: frame pad with no sibling-shared slot |
| F730 (476 x2) | st00 func_80104A08 | charging_actors | FUNCTIONAL | 74 | ptrorder, stops9, sweep78/79, stagefam4 | layout of embedded effect state | st09 func_801088B0 MATCHING (stagefam4, typed Stg09Obj) | y | IN(a): port st09 C; st00 needs its own Stg09Obj-like view |
| F272 (772 x5) | st03 func_801125F8 | hoverers_tile_cubes | FUNCTIONAL | 75 | families4, sweep100, stageasm8/17/45/49/52, stagefam5 | frame 0x30/0x38 vs 0x58, dead 40 B local | - | n | OUT: frame pad, no sibling-shared slot |
| F272 (772 x5) | st0e Stg_hoverer_chase_player | ruins_actors | FUNCTIONAL | 75 | same | frame pad | - | n | OUT: frame pad |
| F272 (772 x5) | st14 Stg_hoverer_chase_player | boss_and_lake_group | FUNCTIONAL | 75 | same | frame pad | - | n | OUT: frame pad |
| F272 (772 x5) | st1a func_80120950 | boss_and_shots | FUNCTIONAL | 75 | same | frame pad | - | n | OUT: frame pad |
| F272 (772 x5) | st05 func_8012478C | stage_objects | FUNCTIONAL | 76 | same | frame pad | - | n | OUT: frame pad |
| F129 (424 x8) | st0c func_80109974 | turning_and_leashed_actors | FUNCTIONAL | 81 | as st03 | diff register, f44 order, size | - | y | OUT: far |
| F691 (660 x2) | st0d func_8010B6E8 | near_actors_and_awards | FUNCTIONAL | 82 | families11, famport1/3/4, stageasm17/44/55/56, stagefam3 | UB vector half + regalloc/stack schedule | - | n | OUT: UB + regalloc; functest exists |
| F68 (500 x16) | st03 func_801134F4 | hoverers_tile_cubes | FUNCTIONAL | 86 | devsweep2/3, stageasm44/45/49/52/53/55, swfix14, farmhits7, dwaudit | intermediate store | siblings st00/02/07/0d/13/14/15/16/1a/1e MATCHING (one store + shared frame slot) | n | IN(a): sibling form; caveat st03's own tries 19-23 lines |
| F193 (644 x6) | st06 Stg_actor_shadow_step | near_actors | FUNCTIONAL | 92 | stagefam3, sweep100 | regalloc; typed +0x348 tail reached 42 (st0c) | 10-26 typed sub-record (2+ fields) + 11-01 store order | n | IN(b): typed tail + store-order form from st05/st0a |
| F193 (644 x6) | st0a Stg_actor_shadow_step | text | FUNCTIONAL | 92 | sweep100, farmhits | store order (`p->y -= 0x28` move) | 11-01 independent store order never a device | y | IN(b): apply the store move |
| F193 (644 x6) | st10 Stg_actor_shadow_step | text | FUNCTIONAL | 92 | stagefam3 | as st06 | 10-26 typed sub-record + 11-01 store order | n | IN(b): as st06 |
| F193 (644 x6) | st11 func_801007CC | text | FUNCTIONAL | 92 | stagefam3 | as st06 | 10-26 typed sub-record + 11-01 store order | n | IN(b): as st06 |
| F436 (700 x3) | st0e Stg_row_spawn_walk | switches_and_objects | FUNCTIONAL | 100 | families4/5, farmhits7/23, stageasm33-55, sweep71-77, stagefam4 | dispatch/skip latch structure | - | y | OUT: far |
| F436 (700 x3) | st14 Stg_row_spawn_walk | stage_objects | FUNCTIONAL | 100 | as st0e | as st0e | - | y | OUT: far |
| F348 (456 x4) | st0c func_801084C8 | turning_and_leashed_actors | FUNCTIONAL | 101 | same | regalloc | - | y | OUT: regalloc, search done |
| F348 (456 x4) | st10 func_801081EC | npcs_and_shooters | FUNCTIONAL | 109 | same | regalloc | - | y | OUT: regalloc, search done |
| F348 (456 x4) | st11 func_80106E04 | npcs_and_shooters | FUNCTIONAL | 109 | same | regalloc | - | y | OUT: regalloc, search done |
| F348 (456 x4) | st0a func_8010B548 | woods_boss | FUNCTIONAL | 116 | families3, sweep100, stageasm34/44/56, famport3/4, stagefam3 | regalloc: a0 not reloaded per arm | - | y | OUT: regalloc, search done (best 885 needs new_var device) |
| F691 (660 x2) | st0b func_80115BCC | effects_and_shots | FUNCTIONAL | 118 | families11, stageasm2/17/23/44/55/56, stagefam3, stagesingle2 | reads unset pad half of stack VECTOR (UB) | - | n | OUT: UB form; defined form 176 B short |
| F339 (920 x4) | st0e func_8010E424 | switches_and_objects | FUNCTIONAL | 124 | stageasm49, stagefam5 | same; sibling 42-line pair form not ported | - (no MATCHING sibling) | y | OUT: no match path; port 42-line form only for a closer FUNCTIONAL |
| F339 (920 x4) | st14 func_80112868 | boss_and_lake_group | FUNCTIONAL | 124 | stageasm34/49, stagefam5 | same | - | y | OUT: as st0e |
| F428 (864 x3) | st14 func_801059A8 | stage_objects | FUNCTIONAL | 126 | stageasm8-55, stagefam1, farmhits24, ptrorder | unwritten arg-slot reads, frame, regalloc | - | n | OUT: UB + frame |
| F700 (620 x2) | st0d Stg_draw_slot_pair_spiral | near_actors_and_awards | FUNCTIONAL | 128 | famport1/3/4, farmhits16/17, stageasm17/44/56, stagefam3 | same | - | y | OUT: UB form + regalloc |
| F157 (1216 x7) | st00 func_80111810 | ruin_objects | FUNCTIONAL | 129 | families4/5, sweep73-75/99, stageasm42-55, stagefam1, nearmiss1, swfix4-6 | byte temp coalesced with bit (a0/a1) | - | y | OUT: regalloc, no form left; 97k+23k permuter never beat 10 |
| F157 (1216 x7) | st09 func_801179AC | tile_triggers_and_shootables | FUNCTIONAL | 129 | as st00 | same regalloc | - | y | OUT: regalloc, search exhausted |
| F157 (1216 x7) | st0e func_8010918C | switches_and_objects | FUNCTIONAL | 129 | as st00 | same regalloc | - | y | OUT: regalloc, search exhausted |
| F157 (1216 x7) | st13 func_80105088 | objects_and_actors | FUNCTIONAL | 129 | as st00 | same regalloc | - | y | OUT: regalloc, search exhausted |
| F157 (1216 x7) | st14 func_801012CC | stage_objects | FUNCTIONAL | 129 | as st00 | same regalloc | - | y | OUT: regalloc, search exhausted |
| F157 (1216 x7) | st1a func_80124158 | quad_actors_shutters | FUNCTIONAL | 129 | as st00 | same regalloc | - | y | OUT: regalloc, search exhausted |
| F157 (1216 x7) | st1d func_801109A4 | key_door | FUNCTIONAL | 129 | as st00 + hard.md swfix | same regalloc | - | y | OUT: regalloc, search exhausted |
| F428 (864 x3) | st1a func_80128F2C | effects | FUNCTIONAL | 134 | stageasm8-55, stagefam1, farmhits24, ptrorder | unwritten arg-slot reads, frame, regalloc | - | n | OUT: UB + frame |
| F344 (716 x4) | st10 func_80107D4C | npcs_and_shooters | FUNCTIONAL | 142 | families5/7, stageasm12/15/16/34/44/56, famport3/4, stagefam3, farmhits17, sweep100 | defined vector copies change frame; reg alloc | - | y | OUT: exhaustively searched, frame/regalloc |
| F344 (716 x4) | st11 func_80106964 | npcs_and_shooters | FUNCTIONAL | 142 | families5/7, stageasm12/15/16/34/44/56, famport3/4, stagefam3, farmhits17, sweep100 | defined vector copies change frame; reg alloc | - | y | OUT: exhaustively searched, frame/regalloc |
| F344 (716 x4) | st0a func_8010B0A8 | woods_boss | FUNCTIONAL | 143 | families5/7, stageasm12/15/16/34/44/56, famport3/4, stagefam3, farmhits17, sweep100 | defined vector copies change frame; reg alloc | - | y | OUT: exhaustively searched, frame/regalloc |
| F344 (716 x4) | st0c func_80108028 | turning_and_leashed_actors | FUNCTIONAL | 143 | families5/7, stageasm12/15/16/34/44/56, famport3/4, stagefam3, farmhits17, sweep100 | defined vector copies change frame; reg alloc | - | y | OUT: exhaustively searched, frame/regalloc |
| F700 (620 x2) | st0b func_80115780 | effects_and_shots | FUNCTIONAL | 145 | famport3/4, farmhits16/17, stageasm2/17/23/44/55/56, stagefam3 | unset stack-vector half (UB); regalloc/frame | - | y | OUT: UB form + regalloc, search done |
| F345 (668 x4) | st0a func_80110AC4 | shots_and_particles | FUNCTIONAL | 172 | farmhits16/17, stageasm34/37/44/48/50/55, stagefam7 | no device-free technique | - | y | OUT: far, permuter done |
| F345 (668 x4) | st0b func_801102A4 | effects_and_shots | FUNCTIONAL | 172 | as st0a | as st0a | - | y | OUT: far |
| F345 (668 x4) | st17 func_801114E4 | point_actors_shots | FUNCTIONAL | 172 | as st0a | as st0a | - | y | OUT: far |
| F345 (668 x4) | st19 func_8010A924 | proximity_actor_shots | FUNCTIONAL | 172 | as st0a | as st0a | - | y | OUT: far |
| F342 (764 x4) | st0a func_80110D60 | shots_and_particles | FUNCTIONAL | 175 | families2, stageasm34/37/44/47/48/50/55, stagefam7, farmhits24 | regalloc + loop | - | n | OUT: far off; 96-line form is a device |
| F342 (764 x4) | st0b func_80110540 | effects_and_shots | FUNCTIONAL | 175 | families2, stageasm34-55, stagefam7, farmhits24 | regalloc + loop | - | n | OUT: far off, no sibling |
| F342 (764 x4) | st17 func_80111780 | point_actors_shots | FUNCTIONAL | 175 | families2, stageasm34-55, stagefam7, farmhits24 | regalloc + loop | - | n | OUT: far off, no sibling |
| F342 (764 x4) | st19 func_8010ABC0 | proximity_actor_shots | FUNCTIONAL | 175 | families2, stageasm34-55, stagefam7, farmhits24 | regalloc + loop | - | n | OUT: far off, no sibling |
| F428 (864 x3) | st0e func_8010DF54 | switches_and_objects | FUNCTIONAL | 176 | stageasm8/34/36/37/42/45/52/55, stagefam1, farmhits24, ptrorder | unwritten arg-slot reads, frame, regalloc | - | n | OUT: UB arg-slot reads + far off |
| F337 (1328 x4) | st0c func_8010695C | turning_and_leashed_actors | FUNCTIONAL | 182 | families4/5/7, famport1-4 | far off (turn timers), no MATCHING copy | - | n | OUT: far off, no sibling and no ruling that applies |
| F337 (1328 x4) | st10 func_80106680 | npcs_and_shooters | FUNCTIONAL | 182 | families4/5/7, famport1-4 | far off (turn timers), no MATCHING copy | - | n | OUT: far off, no sibling and no ruling that applies |
| F337 (1328 x4) | st11 func_80105298 | npcs_and_shooters | FUNCTIONAL | 182 | families4/5/7, famport1-4 | far off (turn timers), no MATCHING copy | - | n | OUT: far off, no sibling and no ruling that applies |
| F270 (932 x5) | st1a func_80125E80 | quad_actors_shutters | FUNCTIONAL | 184 | families5, stagefam2, stageasm33/45/49/52/53/55, farmhits23, sweep71 | far off (control flow + regalloc), no MATCHING copy | - | n | OUT: far off, no sibling and no ruling that applies |
| F270 (932 x5) | st0e func_8010D448 | switches_and_objects | FUNCTIONAL | 185 | families5, stagefam2, stageasm33/45/49/52/53/55, farmhits23, sweep71 | far off (control flow + regalloc), no MATCHING copy | - | n | OUT: far off, no sibling and no ruling that applies |
| F270 (932 x5) | st14 func_80104B38 | stage_objects | FUNCTIONAL | 185 | families5, stagefam2, stageasm33/45/49/52/53/55, farmhits23, sweep71 | far off (control flow + regalloc), no MATCHING copy | - | n | OUT: far off, no sibling and no ruling that applies |
| F270 (932 x5) | st09 func_8011A09C | tile_triggers_and_shootables | FUNCTIONAL | 186 | families5, stagefam2, stageasm33/45/49/52/53/55, farmhits23, sweep71 | far off (control flow + regalloc), no MATCHING copy | - | n | OUT: far off, no sibling and no ruling that applies |
| F270 (932 x5) | st13 func_80108B70 | objects_and_actors | FUNCTIONAL | 186 | families5, stagefam2, stageasm33/45/49/52/53/55, farmhits23, sweep71 | far off (control flow + regalloc), no MATCHING copy | - | n | OUT: far off, no sibling and no ruling that applies |
| F340 (804 x4) | st0c func_80106FAC | turning_and_leashed_actors | FUNCTIONAL | 212 | same + stagefam3:76 | regalloc | as above | y | OUT: regalloc, no form left |
| F337 (1328 x4) | st0a func_801099DC | woods_boss | FUNCTIONAL | 239 | families4/5/7, famport1-4 | far off (turn timers), no MATCHING copy | - | n | OUT: far off, no sibling and no ruling that applies |
| F340 (804 x4) | st0a func_8010A02C | woods_boss | FUNCTIONAL | 255 | families5/6/7/14, stageasm34/44/56, famport3/4, stagefam3 | regalloc is the whole diff (hard.md:760) | prototypes-follow-callers clears func_80030628 arg5 only | y | OUT: regalloc, no form left |
| F340 (804 x4) | st10 func_80106CD0 | npcs_and_shooters | FUNCTIONAL | 255 | same | regalloc | as above | y | OUT: regalloc, no form left |
| F340 (804 x4) | st11 func_801058E8 | npcs_and_shooters | FUNCTIONAL | 255 | same | regalloc | as above | y | OUT: regalloc, no form left |

## Results

Historical r1 Step 1 (2026-11-02, closest first, at most 30 min per family): the promotion claims below precede review.
The r2 dispositions supersede the F18/F354/F499 tier claims and settle F274. Other rows retain their r1 outcomes.

| family | copies now MATCHING | commit | how | functest |
|---|---|---|---|---|
| F855 | st0b Stg_object_step_then_fill_packet | 73242a742 | st0e Stg_object_step_then_fill_packet copy (record-order packet fill) | none existed |
| F509 | st0e Stg_init_and_set_tile_node, st13 Stg_init_and_set_tile_node, st14 Stg_init_and_set_tile_node | 9e05e465f | 11-01 store order | none existed |
| F696 | st00 func_8010C35C | 60b8a079c | st13 func_801134E4 body | kept, PASS |
| F465 | st09/st13/st1a `Stg_ground_obj_init` | b779ed844 | f35C stored right after f354.z, no temp (11-01); census "6 lines" was relocation-only | none existed |
| F189 | st0a/st11/st17 `Stg_shot_init` | adf02d851 | census 14 was relocation-only; D10 comments dropped (11-01) | st11 kept |
| F350 | st0b/st0d/st17 `Stg_row_table_alloc` | 72f9e2588 | st0a body (u8 counters, 11-01) | st0d kept, PASS |
| F68 | st08/st0b/st17/st1d, st03/st05 `Stg_anim_palette_step` | 1333ba190, 234f8a9cc | st00 one-store body, `StgAnim *` | st03/st05 kept |
| F403/F404 | st0a `Stg_step_angle_away/toward` | 2bee3f838 | st0c famport3 body | kept (one test, both) |
| F378 | st0a `Stg_timed_retreat_step` | 5aba8ad8c | famport3 typed `StgSub2E8` body | kept |
| F274 | st14 Stg_actor_knockback_step | ce75de925 | st09 func_8010CDEC body (duplicated arms; ruling question) | kept, PASS |
| F301 | st00 Stg_watch_init | 99929b9d6 | st09 Stg_watch_init body | kept, PASS |
| F354 | st0a `Stg_entry_setup` | 7043c7ca6 | st11 func_8010011C body | kept, PASS |
| F62 | st05 func_8010E244 | 990f18b99 | new form: if / else-if on `StgSubTail` f1A (36882a13a), no reload device | kept, PASS |
| F268 | st09 func_8010A13C, st1a func_8010CBD4 | 2fd58fe70 | st00 func_80106B10 body | none existed |
| F499 | st03 func_80113DB8 | 6fb07d54b | st13 func_8011465C body (`last` temp; ruling question) | kept, PASS |
| F687 | st00 func_80108220 | db962b56b | st09 func_801106F0 body | kept, PASS |
| F18 | st03 Stg_wander_pick | cec183b49 | st12 Stg_wander_pick body | kept, PASS |

Not matched:
- F193 st05 func_8010A9EC: 6 lines / 280 unchanged; 7 forms tried, all 280-290. The earlier permuter best (240) moves the `-= 0x28`
  above the copy, but +0xE lies inside the copied 8 bytes (a dependent store, not 11-01). Not re-run (same body already searched).
- F730 st00 func_80104A08: the st09 func_801088B0 body gives 6 lines / 130. The target loads `D_80098844` before the 0x35C/0x360
  stores, which only st09's scalar `extern u32 D_80098844;` gives; st00 and main declare it an array, and the 10-28 ruling refuses a
  scalar extern for an array object. Reverted; FUNCTIONAL kept (4 lines, `PS1_ORDER` device), functest kept.
- F534 (st09 Stg_leaper_turn_back_step, st0e Stg_leaper_turn_back_step): excluded on inspection; the MATCHING st13 Stg_leaper_turn_back_step reads `sub->f0A` twice
  through the typed pointer (11-02: still D7), so the sibling carries the device (audit flag).

Not reached (budget), ranked: F760 st00 func_8010C6B8 (40) and st02 func_80102ADC (42), slot-walker typed cursor (11-01 cursor
ruling); F193 st0c (42); F193 st06/st0a/st10/st11 (92).

## m7-stagerule1 r2 review dispositions (2026-11-02)

All figures are differing lines / score / generated:target bytes, with freshly linked overlay ELFs.
The eight demotions retain PS1 assembly through `NON_MATCHING` and use the defined C only in PC builds.

| Finding | Fix commit | Final disposition |
| --- | --- | --- |
| 1, F18 | `2fec100cf` | st03 `func_80108EC0` and st12 `func_80102E44`: MATCHING → FUNCTIONAL; direct final pause-table lookup, no held address. Each 40 / 724 / 540:552. Both have independent assembly-derived fixtures. |
| 2, F354 | `186de5df4` | st0a `Stg_entry_setup` and st11 `func_8010011C`: MATCHING → FUNCTIONAL; table read at the scratchpad 0x50 store. Each 6 / 460 / 360:360; st11 gets its own fixture. |
| 3, F274 | `55a472266` | st14 `func_8010AF40` remains MATCHING, 0 lines / 724:724. Complete duplicated arms are allowed by the 2026-11-02 ruling, recorded in `hard-m7-stageasm28.md`. |
| 4, F499 | `70b687ad6` | st03 `func_80113DB8` and st13 `func_8011465C`: MATCHING → FUNCTIONAL; final table load follows the increment, with no carry temp. st03 19 / 550 / 240:236; st13 14 / 520 / 240:236. Fixtures cover both. |
| 5a, F730 | `f12fb0b97` | st09 `func_801088B0`: MATCHING → FUNCTIONAL, 6 / 130 / 476:476. Its translation unit declares the real array; 24 independent zero-store orders found no device-free match. Existing assembly-derived fixture retained. |
| 5b, F534 | `d63668dcc` | st13 `func_8010405C`: MATCHING → FUNCTIONAL, 5 / 225 / 168:168. Direct field reads remove the one-field pointer; direct halfword and cached-value alternatives did not match. New signed-boundary fixture records calls and full actor state. |
| 6, census | this documentation change | Nine F270/F337 placeholders removed; 15 aliases resolved to base names. Exactly 272 unique base members in 88 families; 43 IN, 229 OUT, as counted above. |

F730's declaration repair is bounded to `st09/kind_actors.c`; other reads in that unit explicitly use array element zero.
Changing all four st09 units' declarations also changed unrelated MATCHING `Stg_ground_obj_init` from 400 to 408 bytes / 14 lines,
so those other three units retain their legacy first-word declarations under an explicit `D_80098844` xdecl exception. No other
unit's scalar-address array indexing was repaired or certified here. Two pre-existing cross-field array views exposed by the
range check now calculate +0x15C/+0x30C from the enclosing actor instead, preserving their PS1 bytes.
F855 and F62 are unchanged; the sixteen excluded F62 siblings were not touched.

## m7-stagerule2 r1 follow-up (2026-11-02)

Started from `2163d8f77`, merged master in `75cd8ce75` without rewriting history. Twelve device-free FUNCTIONAL bodies
are closer; no promotion to MATCHING. The six pending-ruling functions, lane3's remaining ASM, main/LOGO and the brief's
other exclusions were left alone. All sizes below are generated / target bytes; figures are `--nonmatching` at -G0.

### Required unreached families

| Family / member | Entry lines / score / size | Retained lines / score / size | Result |
| --- | --- | --- | --- |
| F760 st00 `func_8010C6B8` | 40 / 3943 / 356:360 | unchanged | Typed cursor increment is 44 / 4063; width and increment variants unchanged. |
| F760 st02 `func_80102ADC` | 42 / 3953 / 356:360 | unchanged | Typed cursor increment is 46 / 4073; width and increment variants unchanged. |
| F193 st0c `func_80101E90` | 42 / 3483 / 612:644 | 7 / 285 / 640:644 | Typed effect tail and aggregate transform snapshots. |
| F193 st06 `Stg_actor_shadow_step` | 92 / 5230 / 684:644 | 7 / 285 / 640:644 | Same defined-C form, original signature retained. |
| F193 st0a `Stg_actor_shadow_step` | 92 / 5230 / 684:644 | 7 / 285 / 640:644 | Same form. |
| F193 st10 `Stg_actor_shadow_step` | 92 / 5230 / 684:644 | 7 / 285 / 640:644 | Same form. |
| F193 st11 `func_801007CC` | 92 / 5230 / 684:644 | 7 / 285 / 640:644 | Same form. |

F760: the 11-01 typed-array cursor ruling was tried on both bodies. Raw cursor values still carry PS1 low-RAM/KSEG0/KSEG1
aliases, including zero; rebuilding them from a mapped pointer would change those values. The target keeps the counter address
in a register from entry. An early counter pointer or a volatile fake view would be a scheduling device. The st02 globals'
existing volatile declarations also serve its initializer siblings and were not altered. No aggregate array was invented over
separately declared globals. No new form within eight lines, so no new permuter run.

F193: `StgEffectStepTail` covers actor +0x348 through +0x37f, with asserted size/offsets. The effect argument is a real
`u32 effect_words[2]` array: `func_800341BC` consumes the second word as well. The shadow copy precedes its y subtraction;
state dispatch, animation, collision, countdown and release ordering remain observable in the shared assembly-derived fixture.
Remaining seven-line gap is argument setup around the shadow-y update and a missing nop, not a reason to reorder dependent stores.
The unchanged st05 sixth copy remains 6 / 280; its old 240-score candidate moves y subtraction across the overlapping shadow copy.

One new-body farm permuter run: `zs0jx3n5`, 30-minute budget, stopped on score zero after 248 seconds / 18,755 iterations
(339 compiler errors). Real prototypes stayed outside the mutation region. The zero-score candidate repeats the same subtraction
in both arms of a newly introduced flag test inside a `do` wrapper; it has no behavioral purpose and was rejected as a scheduler
device. Other candidates either move the dependent subtraction or add an empty wrapper. None was ported.

### Far-off remeasurement and bounded hand tries

The original, now-corrected headline said 48 copies / 17 families; that total was not reproducible. Before r2 removed duplicates,
43 rows mentioned far-off reasons,
five are unnamed F270 placeholders duplicating concrete rows, leaving 38 concrete copies / 12 families. To cover the stated
17-family scope conservatively, this pass measured those 38 plus 20 adjacent exhausted/register-allocation copies, including five additional
families: **58 concrete copies / 17 families**. Existing UB/frame exclusions were measured only; they were not treated as permission
to restore unsafe forms. The entry ranking below records every measured function, including the more distant siblings.

| Family | Hand retry and retained result |
| --- | --- |
| F757 | Closest st0d 22 / 548 (364:372), st0b 25 / 563 unchanged. Fifteen independent field-order / repeated-one store forms; best 17 lines scored worse (638). Target's extra argument spills cannot justify changing real three-argument allocator prototypes or adding a frame pad. |
| F360 | Closest st0c 24 / 2730 (352:316), unchanged. Whole-object memset and scalar-200 memcpy forms, including independent-store combinations, gave 27–38 lines. Target word accesses do not justify fake word overlays over narrow fields. |
| F129 | st03 `func_8011137C`: 28 / 1473 (420:424) to **25 / 1213 (428:424)** using `abs` for the initial heading gap. The difference of two s16 values fits s32, including its absolute value. Wider locals and alternate comparisons were worse. Seven other members unchanged; the st0c member's overlap-safe local SVECTOR is not replaced. |
| F114 | st0a 38 / 1605 (220:244), unchanged. Existing self-store / early-position-load blocker still applies; no self-store or scheduling helper introduced. |
| F436 | st13 `func_80108090`: 41 / 2346 (688:700) to **32 / 1696 (688:700)**. Keep raw flag-test truth value in the skip latch and store row z before the independent fixed-x store. Other two members unchanged (100 / 3661). |
| F445 | st05 `func_8012A16C`: 41 / 635 (572:572), unchanged. Increment, counter-width and unsigned-product forms gave the same or worse figures. |
| F339 | st0e `func_8010E424`: 124 / 6100 (740:920) to **47 / 1010 (892:920)**; st14 `func_80112868`: 124 / 6100 to **50 / 1025 (892:920)**. Use the closer siblings' indexed typed-row form; real table types and call order retained. st09/st11 remain 42 / 985. |
| F667 | st05 pair 57 / 1663 (940:948), unchanged. Unsigned distance locals and independent target/id/cleanup store orders traded score, lines or size; no jointly closer body retained. |
| F435 | st05 59 / 2175 (716:720), unchanged. Existing unmatched frame gap remains a blocker. ASM siblings belong to lane3 and were not touched. |
| F348 | st0a/st10/st11 pitch steps improve to **101 / 4669 (492:456)** by porting the existing st0c complete vector-copy form; st0a was 116 / 6709 (544:456), st10/st11 109 / 5614 (512:456). Real four-halfword local arrays satisfy the unchanged pitch callee contract. st0c remains unchanged. Earlier one-arm address devices and fake views were not restored. |

Unreached for new hand bodies, ranked by the closest measured member: F428 (126; UB argument-slot/frame blocker retained), F344 (142), F345 (172), F342 (175), F337 (182; unsafe/frame forms excluded), F270 (184), F340 (212). Remaining unchanged siblings of the tried families are listed individually below. No new-body permuter was eligible beyond F193.

Individual entry ranking (all 58 measurements, current linked ELF; before retained changes in this follow-up):

| Family | Member / unit | Lines / score at retry entry |
| --- | --- | --- |
| F757 | `func_801042D0` / `st0d/boat_shop_scenes` | 22 / 548 |
| F360 | `func_80107C1C` / `st0c/turning_and_leashed_actors` | 24 / 2730 |
| F757 | `func_80111E90` / `st0b/effects_and_shots` | 25 / 563 |
| F360 | `func_80107940` / `st10/npcs_and_shooters` | 27 / 2745 |
| F360 | `func_80106558` / `st11/npcs_and_shooters` | 27 / 2745 |
| F129 | `func_8011137C` / `st03/walkers` | 28 / 1473 |
| F129 | `func_8011FC94` / `st06/flyers_and_routes` | 30 / 1493 |
| F114 | `func_80112638` / `st0a/shots_and_particles` | 38 / 1605 |
| F360 | `func_8010AC9C` / `st0a/woods_boss` | 38 / 3595 |
| F436 | `func_80108090` / `st13/objects_and_actors` | 41 / 2346 |
| F445 | `func_8012A16C` / `st05/stage_objects` | 41 / 635 |
| F339 | `func_801174E0` / `st09/sprite_fx` | 42 / 985 |
| F339 | `func_801090A8` / `st11/vram_strip_scroll` | 42 / 985 |
| F129 | `func_8010B0A0` / `st08/walkers_and_painter` | 43 / 1947 |
| F129 | `func_80123878` / `st05/stage_objects` | 44 / 1952 |
| F129 | `func_80106F28` / `st12/walker_route_actor` | 44 / 1952 |
| F129 | `func_8010B64C` / `st19/proximity_actor_shots` | 44 / 1952 |
| F129 | `func_8010A380` / `st1b/route_actor` | 44 / 1952 |
| F667 | `func_80115430` / `st05/leashed_route_actors` | 57 / 1663 |
| F667 | `func_801157E4` / `st05/leashed_route_actors` | 57 / 1663 |
| F435 | `func_801214A0` / `st05/stage_objects` | 59 / 2175 |
| F129 | `func_80109974` / `st0c/turning_and_leashed_actors` | 81 / 6004 |
| F436 | `func_8010C968` / `st0e/switches_and_objects` | 100 / 3661 |
| F436 | `func_80104058` / `st14/stage_objects` | 100 / 3661 |
| F348 | `func_801084C8` / `st0c/turning_and_leashed_actors` | 101 / 4669 |
| F348 | `func_801081EC` / `st10/npcs_and_shooters` | 109 / 5614 |
| F348 | `func_80106E04` / `st11/npcs_and_shooters` | 109 / 5614 |
| F348 | `func_8010B548` / `st0a/woods_boss` | 116 / 6709 |
| F339 | `func_8010E424` / `st0e/switches_and_objects` | 124 / 6100 |
| F339 | `func_80112868` / `st14/boss_and_lake_group` | 124 / 6100 |
| F428 | `func_801059A8` / `st14/stage_objects` | 126 / 5243 |
| F428 | `func_80128F2C` / `st1a/effects` | 134 / 6528 |
| F344 | `func_80107D4C` / `st10/npcs_and_shooters` | 142 / 9755 |
| F344 | `func_80106964` / `st11/npcs_and_shooters` | 142 / 9755 |
| F344 | `func_8010B0A8` / `st0a/woods_boss` | 143 / 9765 |
| F344 | `func_80108028` / `st0c/turning_and_leashed_actors` | 143 / 9755 |
| F345 | `func_80110AC4` / `st0a/shots_and_particles` | 172 / 12825 |
| F345 | `func_801102A4` / `st0b/effects_and_shots` | 172 / 12825 |
| F345 | `func_801114E4` / `st17/point_actors_shots` | 172 / 12825 |
| F345 | `func_8010A924` / `st19/proximity_actor_shots` | 172 / 12825 |
| F342 | `func_80110D60` / `st0a/shots_and_particles` | 175 / 12246 |
| F342 | `func_80110540` / `st0b/effects_and_shots` | 175 / 12246 |
| F342 | `func_80111780` / `st17/point_actors_shots` | 175 / 12246 |
| F342 | `func_8010ABC0` / `st19/proximity_actor_shots` | 175 / 12246 |
| F428 | `func_8010DF54` / `st0e/switches_and_objects` | 176 / 12689 |
| F337 | `func_8010695C` / `st0c/turning_and_leashed_actors` | 182 / 5299 |
| F337 | `func_80106680` / `st10/npcs_and_shooters` | 182 / 5299 |
| F337 | `func_80105298` / `st11/npcs_and_shooters` | 182 / 5299 |
| F270 | `func_80125E80` / `st1a/quad_actors_shutters` | 184 / 9123 |
| F270 | `func_8010D448` / `st0e/switches_and_objects` | 185 / 9138 |
| F270 | `func_80104B38` / `st14/stage_objects` | 185 / 9138 |
| F270 | `func_8011A09C` / `st09/tile_triggers_and_shootables` | 186 / 9143 |
| F270 | `func_80108B70` / `st13/objects_and_actors` | 186 / 9133 |
| F340 | `func_80106FAC` / `st0c/turning_and_leashed_actors` | 212 / 12219 |
| F337 | `func_801099DC` / `st0a/woods_boss` | 239 / 10841 |
| F340 | `func_8010A02C` / `st0a/woods_boss` | 255 / 16340 |
| F340 | `func_80106CD0` / `st10/npcs_and_shooters` | 255 / 16340 |
| F340 | `func_801058E8` / `st11/npcs_and_shooters` | 255 / 16340 |

### Equivalence evidence

- F193: expanded shared fixture `st0a_Stg_actor_shadow_step` exercises all five changed copies, state/flag combinations, countdown and release edges, transform snapshots, real effect argument extent and full call order. PASS 578,233 checks. Moving the shadow-y subtraction before the overlapping shadow copy was killed; restored fixture PASS.
- F129: existing independent assembly-register model and call log retained. `st03_func_8011137C` PASS 1,217 checks. Disabling the absolute heading gap was killed; restored fixture PASS.
- F436: existing whole-RAM assembly model, literal scenes, query order and seeded cases for all three members retained. `st13_Stg_row_spawn_walk` PASS 1,219 checks. Copying row y into spawn z was killed; restored fixture PASS.
- F339: extended `st14_func_80112868` over four copies, row indices 0/1/3, modes 0/1/2/3/255, both directions, enabled/disabled flag and boundary phases. Expected GPU packet bytes, links, cursor, ordering table and flag query remain independently specified. PASS 10,801 checks. Shortening the first strip height by one was killed; restored fixture PASS.
- F348: existing assembly-derived helper-store and record/player model retained across all four copies and angle boundaries. The test compares complete actor/player state using real pitch and angle callees; it is not a separate full call trace. The target-store-zero mutant was killed; restored fixture PASS (6,913 checks).

All changed bodies remain FUNCTIONAL. Naming proposals are in separate `[sym]` commits; no cross-lane callers or shared ABI were renamed. Final exact-revision normal and sanitizer farm outcomes belong in the lane report after the `farmtest` job finishes.

## m7-stagerule3 r1c (2026-11-03)

Merged master `ee12849b8` in `0bb172f93`. The seven remaining early-address sites are now device-free FUNCTIONAL C;
none promoted to MATCHING. The ownership audit of `master...decomp`, `lane3`, `lane4`, `swfix` and `lane6` found no changes
inside the assigned functions or their leading comments. No excluded function was edited.

### Entry setup and idle-choice device sweep

The brief's F354 label denotes the related entry-setup forms. A fresh `tools/families.py --json` census identifies the
strict st01/st02 pair as F775 (340 B x 2); st07 is a 348 B singleton with the same device and an additional tail call.
The st0a reference belongs to current F357 (the former F354, 360 B x 4). All three use the reference's direct table read
at scratchpad +0x50. st01/st02 omit st0a's player-flag store and tail call; st07 omits its player-flag store.
The shared st0a fixture covers these differences, signed place arguments, index reloads after calls, all scratchpad stores,
call snapshots and a full-RAM guard. Each new copy also rejects the wrong-final-table model control in all 500 cases.

| Brief family / copy | Before tier, lines / score | Retained tier, lines / score / generated:target bytes |
| --- | --- | --- |
| F354-related st01 `Stg_entry_setup` | MATCHING, 0 / 0 | FUNCTIONAL, 9 / 480 / 340:340 |
| F354-related st02 `Stg_entry_setup` | MATCHING, 0 / 0 | FUNCTIONAL, 9 / 480 / 340:340 |
| F354-related st07 `Stg_entry_setup` | MATCHING, 0 / 0 | FUNCTIONAL, 9 / 480 / 348:348 |
| F18 st04 `func_80103498` | MATCHING, 0 / 0 | FUNCTIONAL, 38 / 704 / 540:552 |
| F18 st05 `func_8010E73C` | MATCHING, 0 / 0 | FUNCTIONAL, 38 / 704 / 540:552 |
| F18 st06 `func_8010A684` | MATCHING, 0 / 0 | FUNCTIONAL, 38 / 714 / 540:552 |
| F18 st08 `func_80103ED0` | MATCHING, 0 / 0 | FUNCTIONAL, 38 / 704 / 540:552 |

F18 is still F18 (552 B x 18). Each copy uses st03's body with its own symbols: no saved `wait` address, a fresh final
random draw and a direct pause-table lookup. The shared fixture runs 480 cases per copy (st03 plus the four demotions):
six kinds, five action bytes including 0xFF, short-circuit flags, both failed box comparisons, negative/zero dimensions,
state-byte wrap, full-record comparison and draw order/count. The reused-action-draw model mutant differs in all 2,400 cases.
The animation/speed helpers run for real; only `rand` is replaced. The original assembly remains the normal PS1 build for
all seven demotions; `make check` includes rodata and all 251 payload/archive/EXE identities.

### F760 and F193 bounded retries

Master already contains the stagerule2 work on every member requested here. Fresh normal-link, `--nonmatching` figures:

| Brief family / member | Retained lines / score / generated:target bytes |
| --- | --- |
| F760 (current F763) st00 `func_8010C6B8` | 40 / 3943 / 356:360 |
| F760 (current F763) st02 `func_80102ADC` | 46 / 3693 / 356:360 |
| F193 st0c `func_80101E90` | 7 / 285 / 640:644 |
| F193 st06 `Stg_actor_shadow_step` | 7 / 285 / 640:644 |
| F193 st0a `Stg_actor_shadow_step` | 7 / 285 / 640:644 |
| F193 st10 `Stg_actor_shadow_step` | 7 / 285 / 640:644 |
| F193 st11 `func_801007CC` | 7 / 285 / 640:644 |

F760: four scratch variants per copy leave its figure unchanged: increment the typed cursor before reading its next id
while separately adding `sizeof(*p)` to the raw PS1 address; prefix cursor increment at the id read; widen the tick local;
widen the incremented counter while retaining the signed-halfword comparison. Each preserves the stored address's alias,
including zero. Reconstructing it from the mapped pointer would lose low-RAM/KSEG0/KSEG1 aliases; early counter-address
and volatile scheduling devices remain rejected. Both copies are outside eight lines; no permuter run.

F193: compound shadow-y subtraction and a cast of the complete subtraction were tried in scratch for all five copies;
both remain 7 / 285 / 640:644. The shadow snapshot still precedes its overlapping y update, and the effect argument
remains the real two-word array consumed by the callee. The current body was already searched by stagerule2 farm run
`zs0jx3n5` (18,755 iterations, stopped at score zero); its duplicated subtraction/new flag arms and empty wrapper were
rejected as devices. No repeat search of that body, no source change and no naming pass. No new ruling requested.
There is no unmeasured required member; remaining matching work ranks F193 (7 lines) before F760 (40/46 lines).
