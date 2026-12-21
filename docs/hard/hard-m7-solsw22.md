# m7-solsw22 r1: bounded FUNCTIONAL to MATCHING retries

1 promoted / 0 fresh misses / 33 untried with a new form (34 measured and history-screened).
The 33 untried functions retain their FUNCTIONAL bodies. "Untried" counts fresh source forms, not measurements.
All measurements use the configured pipeline: overlays -G0; both assigned main files have explicit -G0 cuts.
No compiler settings, non-pool source, claims, fixtures, queues or farm jobs changed. No permuter or local pc-test ran.

## Promotion

`st06:St06_step_flyer_launch_child`, 516 B, is plain MATCHING C. Its old guarded body already measured zero but used a raw early
pointer and a counter preload carried over unrelated stores. A complete typed tail at +0x440 now names four real fields:
flags +0, timer +0xC, child PS1 address +0x84 and count +0x88. `PS1_LAYOUT` fixes its size at 0x8C. The pointer serves
four distinct fields, including after calls, under the typed-subrecord ruling. Initialization uses `tail->count++` as one
operation after the independent flag store: no counter temp, volatile, frame local or scheduling barrier remains.

Fresh compound-increment placements among the three other initialization stores measured:

| Placement | Differing lines | Score | Bytes |
| --- | ---: | ---: | ---: |
| Before state increment | 16 | 835 | 516 / 516 |
| After state increment | 7 | 235 | 516 / 516 |
| After animation store | 7 | 235 | 516 / 516 |
| After flag store, retained | 0 | 0 | 516 / 516 |

The prior stageasm39 typed-view attempt logged three scheduling lines with ordinary increment after its stores;
this complete tail and compound increment form removes the preload and matches in the normal PS1 build.
The narrow `s16 turn` is NEEDED: widening produces 8 differing lines and 508 / 516 B; its comment cites the asm's sll/sra pair.
No standalone fixture existed: the old comment cited exact original bytes as equivalence evidence. No fixture was retired.
`tools/families.py` found no exact normalized assembly family for this function, so there is no promotion to port.

Conversion `810b98f1561c807d3b78647d8d4111804bd5744c`; separate naming pass `f9555084bad9a66576fc5095aadc34fc7f0f99ec`. The symbol stays because the object identity is unknown.

## Pool measurements and history decisions

Figures were collected before editing, with `tools/diff.py FUNC --unit UNIT --nonmatching`; an entry MATCH can retain a device.
The table is closest-first by differing lines, then score. Shared initial measurement/history work took about six minutes;
per-function times below are approximate focused time, including the promotion naming pass.

| Unit / function | Entry measurement | Result / commit | Ruling or skip reason | Prior logs | Minutes |
| --- | --- | --- | --- | --- | --- |
| `st06/flyers_and_routes:func_80117BF0` | MATCH | MATCHING; `810b98f1561c807d3b78647d8d4111804bd5744c` | 10-26 typed sub-record with 2+ distinct fields; 11-01 independent stores | hard-m7-stageasm39.md; hard-m7-devsweep2.md | ~5 |
| `st06/flyers_and_routes:func_8011DEA8` | MATCH | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | D2 position self-stores; no new plain form | hard-m7-stagefam4.md | <1 |
| `st00/scene_actors:func_80110070` | MATCH | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | D2 position self-stores; no new plain form | hard-m7-stagefam4.md | <1 |
| `support/support_screen:func_801D9388` | MATCH | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Parked scale, early selection read and cross-object direction alias; new load ruling covers opaque calls | hard-m7-leftover1.md; hard-m7-stageasm54.md | <1 |
| `st06/contribution_talkers:func_8010DD70` | MATCH | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Overlapping word and halfword stores; independent-store ruling does not cover overlapping fields | hard-m7-stagefam6.md | <1 |
| `st06/contribution_talkers:func_8010E234` | MATCH | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Overlapping word and halfword stores; independent-store ruling does not cover overlapping fields | hard-m7-stagefam6.md | <1 |
| `st09/slam_and_throwables:func_80113878` | MATCH | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | D2 position self-stores; no new plain form | hard-m7-stagefam4.md | <1 |
| `st11/area_spawns_and_near_actors:func_80101218` | 3 differing lines (score 15) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | D7: only one distinct tail field; typed-pointer exception does not apply | hard-m7-stagefam3.md; hard-m7-devsweep2.md | <1 |
| `st09/slam_and_throwables:func_80114A18` | 3 differing lines (score 210) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Position-pointer order and allocation; honest typed-pointer forms already tried | hard-m7-stagefam4.md; hard-m7-families13.md | <1 |
| `main/debug_menu_items:Dbg_menu_step_headgear` | 4 differing lines (score 275) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Hold constant placement: const/non-const scopes already tried; dead loop-counter store still refused | hard-m7-retry11a.md; hard-m7-statefam1.md | <1 |
| `st06/flyers_and_routes:func_8011EEBC` | 6 differing lines, size 756 vs 760 bytes (score 320) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Signed random shift/register choice; parked 0xF has no target-held-register evidence | hard-m7-retry7b.md; hard-m7-stagesingle1.md | <1 |
| `st11/area_spawns_and_near_actors:func_8010011C` | 6 differing lines (score 460) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | F354 early table address explicitly refused 11-03 | hard-m7-stagerule1.md | <1 |
| `st11/area_spawns_and_near_actors:func_801007CC` | 7 differing lines, size 640 vs 644 bytes (score 285) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Shadow snapshot and y update order; typed pointers, arithmetic and memcpy forms already tried | hard-m7-solsw2.md; hard-m7-stagerule1.md | <1 |
| `st06/flyers_and_routes:func_8011C0CC` | 8 differing lines (score 50) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Index/object saved-register allocation; indexed, walking and two-word typed forms already tried | hard-m7-stagefam6.md; hard-m7-families15.md | <1 |
| `support/support_screen:func_801D8490` | 8 differing lines (score 250) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Ordering-table operand allocation; inline/index/head-tail forms already tried | hard-m7-leftover1.md; hard-ptrorder.md | <1 |
| `st00/scene_actors:func_8011085C` | 13 differing lines (score 260) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Position-pointer order and allocation; honest typed-pointer forms already tried | hard-m7-stagefam4.md; hard-m7-stagebig1.md | <1 |
| `shl_05/landing_shot:func_800D8928` | 15 differing lines, size 608 vs 616 bytes (score 270) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Remaining cancelling flag operation D2; independent store placements already tried | hard-m7-leftover1.md | <1 |
| `st03/forest_script_dialog:func_8010AB8C` | 18 differing lines, size 364 vs 368 bytes (score 839) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Explicit 11-02 D7 single-use pointer refusal | hard-m7-stagesingle1.md; hard-m7-retry11b.md | <1 |
| `st06/flyers_and_routes:func_8011CEB4` | 21 differing lines, size 304 vs 308 bytes (score 780) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Probe padding and height-result allocation; eight-byte copy forms already tried, six-byte probe insufficient | hard-m7-stagefam2.md; hard-m7-stageasm6.md | <1 |
| `st12/near_actor_modes:func_801019EC` | 23 differing lines (score 313) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Frame gap has no single original sibling covering the full slot | hard-m7-stagesingle2.md | <1 |
| `main/title_menu_draw:Title_menu_tabs_draw` | 25 differing lines, size 1360 vs 1364 bytes (score 1115) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Tab branch sense, signed arithmetic and independent store forms already tried | hard-m7-maintwelfth1.md; hard-m7-mainbig5.md | <1 |
| `st06/flyers_and_routes:func_8011FC94` | 30 differing lines, size 420 vs 424 bytes (score 1493) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Narrow heading, typed route, reload and shared-tail forms already tried | hard-m7-stagefam5.md; hard-m7-stageasm6.md | <1 |
| `st03/forest_script_dialog:func_8010AA28` | 32 differing lines, size 352 vs 356 bytes (score 1098) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Explicit 11-02 D7 single-use pointer refusal | hard-m7-stagesingle1.md; hard-m7-retry11b.md | <1 |
| `st00/scene_actors:func_8010E6E0` | 35 differing lines, size 316 vs 312 bytes (score 2489) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Cursor/counter-address scheduling; stored-address, alias-preserving and counter forms already tried | hard-m7-stagefam6.md; hard-m7-stageasm48.md | <1 |
| `st00/scene_actors:func_8010D9A8` | 35 differing lines, size 316 vs 312 bytes (score 2764) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Cursor/counter-address scheduling; stored-address, alias-preserving and counter forms already tried | hard-m7-stagefam6.md; hard-m7-stageasm48.md | <1 |
| `st03/area_spawns_and_forest_scenes:func_80100BF8` | 37 differing lines, size 728 vs 724 bytes (score 1132) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Extra argument to void callee explicitly refused; scalar-array alias workaround refused | hard-m7-stagesingle1.md | <1 |
| `st12/near_actor_modes:func_80102E44` | 38 differing lines, size 540 vs 552 bytes (score 704) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Held wait-table address survives calls for one use: D7; 11-03 loads-only clarification excludes it | hard-m7-stagerule1.md; hard-m7-solsw2.md | <1 |
| `shl_05/landing_shot:func_800D935C` | 38 differing lines, size 220 vs 244 bytes (score 1605) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Self-store-free velocity form remains short; adding D2 self-stores refused | hard-m7-stagefam4.md; hard-m7-devsweep1.md | <1 |
| `st0f/area_spawns_and_near_actors:func_80103A74` | 40 differing lines, size 452 vs 436 bytes (score 1623) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | D7: one tail field, explicit single-use-pointer refusal | hard-m7-stagesingle2.md; hard-m7-retry5a.md | <1 |
| `st00/scene_actors:func_8010C6B8` | 40 differing lines, size 356 vs 360 bytes (score 3943) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Counter address and volatile cursor devices; real-address and typed entry forms already tried | hard-m7-stagefam6.md; hard-m7-swfix14.md | <1 |
| `st1b/route_actor:func_8010A380` | 44 differing lines, size 436 vs 424 bytes (score 1952) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Typed route/narrow heading/shared-tail family forms already tried; no new frame justification needed for narrow form | hard-m7-stagefam5.md; hard-m7-retry10b.md | <1 |
| `st05/trial_opening:func_8012B788` | 60 differing lines, size 368 vs 372 bytes (score 1810) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Shared hit gate already retained; counter and control-flow forms exhausted | hard-m7-stagesingle1.md; hard-m7-retry4a.md | <1 |
| `support/support_screen:func_801DA7DC` | 196 differing lines, size 856 vs 892 bytes (score 11631) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Primitive aliases, reloads and allocation; explicit quad and helper/barrier forms already tried | hard-m7-leftover1.md; hard-m7-stageasm54.md | <1 |
| `support/support_screen:func_801D9C74` | 574 differing lines, size 2864 vs 2920 bytes (score 20384) | unchanged; `89ed4096a3799e4428f0490726b41e1be27de4b2` | Large alias-sensitive primitive draw; record/accessor/barrier forms already tried | hard-m7-leftover1.md; hard-ptrorder.md | <1 |

## Exact families in the unchanged pool

No member below was edited. These are exact unit/name memberships, not same-address names in other overlays.

| Bytes | Pool members | Other members (untouched) |
| ---: | --- | --- |
| 552 | `st12:Stg_wander_pick` | `st03:Stg_wander_pick`, `st04:Stg_wander_pick`, `st05:Stg_wander_pick`, `st06:Stg_wander_pick`, `st08:Stg_wander_pick`, `st0a:Stg_wander_pick`, `st0b:Stg_wander_pick`, `st0c:Stg_wander_pick`, `st0d:Stg_wander_pick`, `st0f:Stg_wander_pick`, `st10:Stg_wander_pick`, `st11:Stg_wander_pick`, `st13:Stg_wander_pick`, `st19:Stg_wander_pick`, `st1a:Stg_wander_pick`, `st1b:Stg_wander_pick`, `st1c:Stg_wander_pick` |
| 244 | `st00:func_80110070`, `st06:func_8011DEA8`, `st09:func_80113878`, `shl_05:func_800D935C` | `st05:func_80122764`, `st0a:func_80112638`, `st0b:func_80111558`, `st13:func_80102C7C`, `st14:func_801107AC` |
| 424 | `st06:func_8011FC94`, `st1b:func_8010A380` | `st03:func_8011137C`, `st05:func_80123878`, `st08:func_8010B0A0`, `st0c:func_80109974`, `st12:func_80106F28`, `st19:func_8010B64C` |
| 644 | `st11:func_801007CC` | `st05:func_8010A9EC`, `st06:Stg_actor_shadow_step`, `st0a:Stg_actor_shadow_step`, `st0c:func_80101E90`, `st10:Stg_actor_shadow_step` |
| 388 | `st11:func_80101218` | `st05:func_8010B438`, `st06:func_80108F6C`, `st0a:func_801029CC`, `st0c:Stg_hopper_chase_player`, `st10:func_80101F5C` |
| 224 | `st06:func_8011C0CC` | `st0b:func_8010F3B8`, `st10:func_8010A584`, `st17:func_801105F8`, `st19:func_80109A38` |
| 360 | `st11:func_8010011C` | `st0a:Stg_entry_setup`, `st17:Stg_entry_setup`, `st1d:Stg_entry_setup` |
| 280 | `st06:func_8010DD70`, `st06:func_8010E234` | `st06:func_8010C0F4`, `st06:func_80112F34` |
| 308 | `st06:func_8011CEB4` | `st05:func_80121770`, `st08:func_8010A418` |
| 836 | `st00:func_8011085C`, `st09:func_80114A18` | none |
| 360 | `st00:func_8010C6B8` | `st02:func_80102ADC` |
| 312 | `st00:func_8010D9A8`, `st00:func_8010E6E0` | none |

## Questions

None. No form outside the published rulings is claimed as MATCHING.
