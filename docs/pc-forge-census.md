# PC forge census of the release playthrough (m7-pcplay55, 2026-11-14)

Every `config/release_milestones.yaml` entry that still forges state, read on master `e74b6476e` and the open lane branches
lane3 `43b18c97b`, decomp `66e6ffada` and lane6 (this branch, before this commit). "Forge" means a generated card's
`stage`/`entry`/`pos`/`car` save override or its `chapter`/`set_flags`/`clear_flags`/`equipment`/`player_bytes` edit
(`tools/pc/release_check.py`, `tools/pc/story_card.py`). The press files themselves hold inputs only; RAM pokes and survey
hooks exist only in scratch work (for example pcplay54's Machine Buster bench) and in no entry.

68 entries forge: 35 lane6 (31 of them the stage-load cards), 27 lane3, 6 decomp. Loaders are "direct / all descendants"
on the branch named (they differ only where a branch moved a chain). **1.0** = the release playthrough needs it earned (or
retired from the chain); **fixture** = can stay a documented test fixture next to an earned chain.

| # | Entry (branches) | What it forges | Loaded by | Earned chain that replaces it | Owner | Blocker | 1.0 |
|---|---|---|---|---|---|---|---|
| 1 | `stage00-card` .. `stage30-card` (31; all) | stage N (stage18: entry 0) on a New Game save | one replay each (release row 15) | none needed: row 15 proves overlay loading, not story | lane6 | none | fixture |
| 2 | `support-card` (all) | entry 1, pos, car `3,1` | `support-save2` (1/2) | `route-car_heal_yass` (the car and Yass by inputs, P-S52) | lane6 | none | fixture |
| 3 | `card-attack-boss` (master, lane3, decomp; retired on lane6) | 11 flags (0x386, 0x38E, 0x52D, 0x605, 0x607-0x609, 0x60B, 0x60D, 0x610, 0x611) + `uptown` loadout | decomp 3/43 (root of decomp's `seg_ch9_chained_*` Main Gate line), master/lane3 3/34 | lane6 `card-attack-unforged-win` -> `card-road-stage10` (pcplay47) | lane6 | lane6 merge; decomp's chain then needs a new root (see plan) | 1.0 |
| 4 | `card-woods-boss-604` (master, lane3, decomp; retired on lane6) | flag 0x604 | 3/39 on decomp, 3/30 master | lane3 `card-earned-woods-license` (woods boss won by inputs) | lane6 | lane6 merge | 1.0 |
| 5 | `card-earned-road-604-survey` (master, lane6; retired on lane3) | flag 0x604 on the earned road survey | 1/31 (the whole earned-survey chain on master) | lane3 `card-earned-woods-license` | lane3 | lane3 merge | 1.0 |
| 6 | `card-forest-entrance` (all; forges only on lane6) | lane6: `uptown_nolife` loadout; elsewhere none, but it starts from row 4 | lane6 3/32, decomp 2/36 | lane3 `card-earned-forest-604-survey` (earned HP80 loadout, no forge) | lane6 | choice of release chain (lane3's passes it by) | fixture |
| 7 | `seg_forest_chapter2_card` (all) | stage 3, entry 2, pos, chapter 2, flags 0x2C, 0x52B | 19/19 (the `seg_cardon_*` survey legs) | lane3 `card-earned-forest-604-survey` -> `card-earned-cardon-arrival-survey` | lane3 | none | fixture |
| 8 | `seg_cardon_springs_owned_card`, `seg_cardon_springs_active_card` (all) | row 7's card + flag 0x521 / `jump-springs` | 0/0 | none needed | lane3 | none (retire candidates) | fixture |
| 9 | `seg_cardon_yellow_card` (all) | stage 14, chapter 3, flags 0x43, 0x1E, `maingate` loadout | 1/1 | lane3 `card-earned-cardon-chapter4-survey` | lane3 | none | fixture |
| 10 | `seg_lake_card`, `seg_lake_cardon_card`, `seg_lake_boatwin_card` (all) | stage 13, chapter 4, pos (+ flag 0x1E, + `lake_boat`) | 2/2 each | lane3 `card-lake-earned-takeoff-survey`, `card-lake-earned-boat1-won-survey` | lane3 | none | fixture |
| 11 | `seg_lake_takeoff_join_card` (all) | stage 13, chapter 4, pos, car `8,0`, flags 0x1E, 0x528, 0x53D, `lake_boat_jump_nolife` | lane6 8/28, others 4/25: **root of the heal chain to the ending** | lane3 `card-lake-earned-life-takeoff-survey` .. `card-lake-earned-life-clozer-city-heal-survey` | lane3 | the heal chain's ch9 legs re-recorded on lane3's ch8 card | **1.0** |
| 12 | `seg_lake_key_card`, `seg_lake_pickup1_card`, `_pickup2_`, `_pickup3_` (all) | stage 20, chapter 5, pos, flags 0x1E, 0x1F (+ 0x531..0x533) | 1/1 each | lane3 `card-lake-earned-life-ruins-survey` .. `-key3-survey` | lane3 | none | fixture |
| 13 | `seg_lake_boss_card`, `seg_lake_allkeys_card`, `seg_lake_bosskill_card`, `seg_lake_return_card` (all) | stage 20, chapter 6, pos, flags (+ `maingate` / `lake` loadout) | 1/1 each | lane3 `card-lake-earned-life-gate-survey`, `-boss-won-survey` | lane3 | none | fixture |
| 14 | `seg_lake_takeoff_card` (all) | stage 20, chapter 6, pos, car `8,0`, 8 flags, `maingate`, player bytes | 1/1 | lane3 `card-lake-earned-life-takeoff-survey` | lane3 | none | fixture |
| 15 | `seg_clozer_card`, `seg_clozer_jump_card` (all) | stage 10, chapter 6, pos (+ `jump-springs`) | 12/12, 1/1 | none: these walk the island in chapter 6; the earned chain flies from the Lake to Clozer (lane3 `-boss-won-survey` -> `-takeoff-survey`) | lane3 | none | fixture |
| 16 | `seg_air_battle_card` (all) | stage 23, chapter 7, `maingate` | 1/1 | lane3 `card-lake-earned-life-clozer-air-first-survey`, `-air-win-survey` | lane3 | none | fixture |
| 17 | `seg_clozer_gen_boss_join_card`, `seg_clozer_boss_join_card` (master, lane3, decomp; retired on lane6) | stage 19, entry 8, pos | 5/18 (on the heal chain on decomp), 2/3 | lane6 `seg_clozer_boss_card` (no forge); lane3 `card-lake-earned-life-clozer-boss-survey` | lane3 | lane6 merge | **1.0** |
| 18 | `seg_clozer_console_join_card`, `seg_clozer_gen_console_join_card` (all) | stage 19, entry 2, pos | 1/1, 2/2 (lane6 0/0) | lane3 `card-lake-earned-life-clozer-console-survey` | lane3 | none | fixture |
| 19 | `card-clozer-chained-gen-boss-join`, `card-clozer-chained-boss-join` (all) | stage 19, entry 8, pos | decomp 2/21 (on its `seg_ch9_chained_*` Main Gate line), lane6 2/12; 0/0 | lane3 `card-lake-earned-life-clozer-boss-survey` | lane3 | decomp's line re-rooted | 1.0 |
| 20 | `seg_ch9_heal_subcity1_card` (master, lane3, lane6; unforged on decomp) | stage 29, entry 0, pos | 3/6: the heal chain | decomp's own entry (no override) | decomp | decomp merge | **1.0** |
| 21 | `seg_heal_stage8_card` (master, lane3, lane6; unforged on decomp) | stage 8, entry 0, pos | 1/1: `seg_heal_stage8_ending` (Main Gate's two phases, stage 27, the ending, the epilogue, the title, by inputs) | decomp's own entry (no override) | decomp | decomp merge | **1.0** |
| 22 | `seg_maingate_front_card`, `seg_maingate_front2_card` (all) | stage 26, entry 9 / 0, pos, chapter 8 (+ flag 0x56), `maingate` | 1/1 each | `seg_heal_stage8_ending` (the front walked by inputs); decomp `seg_ch9_chained_maingate` | decomp | none | fixture |
| 23 | `seg_maingate_card`, `seg_maingate_eq_card` (all) | stage 26, entry 2, pos, chapter 8 (+ `maingate`) | 2/2, 3/3 (fight, win, phase 2 surveys) | `seg_heal_stage8_ending` (both phases won by inputs) | decomp | none | fixture |

Flags are the `story_card.py` flag numbers (decimal in the manifest; 1540 = 0x604). Row order follows the story: New Game,
the Downtown attack, the woods and Forest (chapter 2), Cardon (3), the Lake and Lake Ruins (4-6), Clozer and the air battle
(6-7), the chapter-8 heal and Sub-City (9), stage 8 and the Main Gate to the ending (10-11).

## Plan

- **The release chain.** lane3's earned chain (`card-attack` .. `seg-earned-ch9-uptown`, 33 entries) has no forge at all, New
  Game to chapter 9. The only chain that reaches the ending by inputs is the heal chain (`seg_ch8_heal_card` ..
  `seg_heal_stage8_ending`), rooted in the forged row 11 (and, on master, rows 17, 20, 21). 1.0 needs the two joined:
  the heal chain's chapter-9 legs (`seg_ch9_heal_subcity1_card`, `seg_heal_street2_card`, `seg_heal_street3_card`,
  `seg_heal_stage8_card`, `seg_heal_stage8_ending`) re-recorded on lane3's earned chapter-8 card
  (`card-lake-earned-life-clozer-city-heal-survey` or `card-earned-ch9-heal-terminal`), with decomp's unforged rows 20/21.
  Owners: lane3 the chain to the Sub-City door, decomp the Sub-City to the ending (it holds rows 20/21 unforged and
  `seg_heal_stage8_ending`'s Main Gate win). Blocker: none in code; the HP and loadout on lane3's card differ from the heal
  chain's, so the Main Gate fight may need re-walking (pcplay54: the buster alone leaves the boss at life 4,414).
- **Merge order.** lane6 retires rows 3, 4 and 17 (pcplay47, `seg_clozer_boss_card`); decomp's `seg_ch9_chained_*` Main Gate
  line still starts from row 3 (43 descendants on decomp) and is 57 commits behind master, so after lane6 merges that line
  needs either lane3's earned chapter-8/9 card as its root or retirement in favour of the joined heal chain.
- **Fixtures.** Rows 1, 2 and the segment surveys (rows 6-10, 12-16, 18, 22, 23) can stay as documented fixtures once the
  joined chain passes: each sits beside an earned entry that reaches the same place. Rows 8 and 19's `boss-join` have no
  loaders and can be retired.
- **1.0 must-earn list:** rows 3, 4, 5, 11, 17, 19, 20, 21 (each off the release chain, by the joins above).
