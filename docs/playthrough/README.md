# The PC playthrough: forge census

The release chain is the chain of `config/release_milestones.yaml` entries that `tools/pc/release_check.py` replays from New
Game to the title. Each entry's `start` names the card it Continues from. Since m7-segroute109 (2026-11-17) that is the earned chain, with no forge
(below); this page also keeps the historical heal chain's forges, join cards, position overrides and forced flags (m7-segroute64, 2026-11-14). It is built from the YAML's `card:` keys and the
press files' headers, and gives facts only. The chapter files hold the routes: [1 Forest and Cardon](1-forest-cardon.md),
[2 the Lake](2-lake.md), [3 Clozer](3-clozer.md), [4 Main Gate to the ending](4-maingate-ending.md), and the census of the whole Omega route ([5](5-omega-route.md), m7-segroute105).

## 1.0 release status

| Criterion | Status | Evidence |
| --- | --- | --- |
| M10 Linux route from New Game through the ending to the title | Routed on PC in 38 links, zero forges or overrides | [Earned chain](#the-chain-that-reaches-the-title-the-release-chain-m7-segroute109), through leg `seg_lake_earned_mb_maingate_through` |
| P3 stage coverage | Closed. All 24 gameplay stages take live input on unmodified routes and seven overlays are covered by scripted scenes | [Stage census](../pc-playthrough.md#p3-play-coverage-by-stage), including `museum-open-earned` (`7ba4aa381`) |
| Continue life joins | Open. This tree still has rows 2, 8, 13, 18 and 21. Lane6's `803873be1` leaves rows 2 and 18. Lane3 `m7-segroute114` owns row 2. Row 18 awaits the user's `+0x1D2` ruling | [Chain rows](#the-chain-that-reaches-the-title-the-release-chain-m7-segroute109) and [load-counter evidence](3-clozer.md#p-67-the-clozer-boss-and-the-consoles-area-4-split-with-no-hit-m7-pcplay67) |
| P4/P9 pictures and PC/Redux replay | P9 near-camera cases closed. The merged gate has 28 matched moments, and lane4 recorded 61 then 74 at `d900db855` and `8936e8bc9`. Chain replay and CD phase are open (lane4 `m7-reduxchain1`, lane6 `m7-cdphase1`) | [Frame manifest](../../config/pc_frame_moments.yaml), [picture and phase comparisons](../pc-p9.md) |
| Linux first run, listening and tag checks | Open at the release revision. Headless first-run evidence and four user-approved listening samples are recorded. Desktop first run and release listening still need the user, with Redux reverb open | [First-run evidence and desktop steps](../building-from-your-disc.md#first-run-check), [listening list](../pc-port.md#listening-list-d9-s23), [tag checklist](../building-from-your-disc.md#release-checklist) |
| M11 Windows 10/11 x64 | On hold until M10 is done | [M10, M11 and Release 1.0](../PLAN.md#part-3-incremental-execution) |

How a card forges (`tools/pc/release_check.py`, `command()`; `src/pc/game/pc_main.c`):
- A generated card is a save at an arbitrary pass (`card.at`).
- Any `stage`, `entry`, `pos` or `car` key is passed to pc_game as `--save-*` and written over the live value just before the
  packer runs. Without the key, the save holds the live value.
- `chapter`, `set_flags`, `clear_flags`, `equipment` and `player_bytes` are written into the saved card afterwards by
  `tools/pc/story_card.py`. The presets are its `EQUIPMENT` table.
- The next leg Continues from the card, and Continue sets life from life_max.

## The chain that reaches the title (the release chain, m7-segroute109)

Since m7-segroute109 (2026-11-17) the release chain is the **earned chain**: 38 start links from New Game to the title (39 until m7-segroute110 ran the win and the ending in one leg), every one
played by inputs, with **no forge key and no override** on any link (`tools/pc/forge_census.py --chain
seg_lake_earned_mb_maingate_through --life-max 80`: "38 entries; 0 forge"; `tests/test_release_check.py`,
`test_segroute109_release_chain_new_game_to_the_title_has_no_forge`, walks the same links and asserts it). Lane6's earned chain
to the Machine Buster's door (below, "Earned chain"), then decomp's fight and ending legs:

State identity of a re-rooted card (user 2026-11-17; `docs/lane-rules.md`, "Route rules"): only life, the save pass and `rand_calls` may differ from the card it replaces, every child replaying; the live `pieces` wear may differ too when the saved piece bytes match and every child replays (user 2026-11-19; `tools/statecmp.py` checks it with `--cards`, `--children`, `--card`).

`new_game` → `card-attack` → … (the earned chain below) → `card-lake-earned-mb-maingate-door` → `seg_lake_earned_mb_maingate_through`
(the Machine Buster won at attack 3, m7-segroute103's presses, then chapter 11, the ending and the title at pass 77220 in the same run, with
no card between; m7-segroute110, [4](4-maingate-ending.md) P-S110; it replaced m7-segroute108's win card and ending leg).

Its one non-input step per link is the save itself (`generate: true` at a pass the route picks, `chain: copy` after
`card-attack`). The Omega route ([5](5-omega-route.md), lane3's Power Raiser Ω branch, 40 links) shares links 1 to 35 and also
reaches the title with 0 forges.

Life figures: the manifest's last `hp` check at or before each save (life_max 80 up to the city gauge, 96 from
`card-lake-earned-mb-city-gauge`, 112 from the Junk Shop's second gauge in `card-lake-earned-mb-maingate-entry`'s leg). The Omega
census read the shared cards' images and found them equal to those checks ([5](5-omega-route.md), "The links").

<!-- chain-table:begin (generated by tools/pc/chain_table.py --write; owners in config/release_chain_table.yaml) -->
| # | Entry | Start | Card at | Life at the save / life_max | Join below life_max | Forge / override | Owner of the join |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | `card-attack` | `new_game` | 87281 | 80 / 80 (check at 87279) | no | none | - |
| 2 | `card-attack-unforged-win` | `card-attack` | 38201 | 80 / 80 (check at 38200) | no | none | - |
| 3 | `card-cityhall-unforged-heal` | `card-attack-unforged-win` | 53683 | 80 / 80 (check at 53682) | no | none | - |
| 4 | `card-road-stage10` | `card-cityhall-unforged-heal` | 30476 | 80 / 80 (check at 30474) | no | none | - |
| 5 | `card-earned-woods-license` | `card-road-stage10` | 55524 | 80 / 80 (check at 55518) | no | none | - |
| 6 | `card-earned-forest-604-survey` | `card-earned-woods-license` | 6188 | 80 / 80 (check at 6184) | no | none | - |
| 7 | `card-earned-cardon-arrival-survey` | `card-earned-forest-604-survey` | 34667 | 80 / 80 (check at 34664) | no | none | - |
| 8 | `card-earned-cardon-chapter4-survey` | `card-earned-cardon-arrival-survey` | 30547 | 80 / 80 (check at 30544) | no | none | - |
| 9 | `card-lake-earned-takeoff-survey` | `card-earned-cardon-chapter4-survey` | 33497 | 80 / 80 (check at 33494) | no | none | - |
| 10 | `card-lake-earned-boat1-won-survey` | `card-lake-earned-takeoff-survey` | 43811 | 80 / 80 (check at 43810) | no | none | - |
| 11 | `card-lake-earned-machine-buster` | `card-lake-earned-boat1-won-survey` | 28346 | 80 / 80 (check at 28344) | no | none | - |
| 12 | `card-lake-earned-mb-ruins` | `card-lake-earned-machine-buster` | 41698 | 80 / 80 (check at 41690) | no | none | - |
| 13 | `card-lake-earned-mb-key1` | `card-lake-earned-mb-ruins` | 13000 | 80 / 80 (check at 12996) | no | none | - |
| 14 | `card-lake-earned-mb-key2` | `card-lake-earned-mb-key1` | 11536 | 80 / 80 (check at 11534) | no | none | - |
| 15 | `card-lake-earned-mb-key2-home` | `card-lake-earned-mb-key2` | 9400 | 80 / 80 (check at 9396) | no | none | - |
| 16 | `card-lake-earned-mb-key3` | `card-lake-earned-mb-key2-home` | 11964 | 80 / 80 (check at 11960) | no | none | - |
| 17 | `card-lake-earned-mb-gate` | `card-lake-earned-mb-key3` | 24114 | 80 / 80 (check at 24112) | no | none | - |
| 18 | `card-lake-earned-mb-boss-won` | `card-lake-earned-mb-gate` | 22000 | 80 / 80 (check at 21998) | no | none | - |
| 19 | `card-lake-earned-mb-takeoff` | `card-lake-earned-mb-boss-won` | 41608 | 80 / 80 (check at 41602) | no | none | - |
| 20 | `card-lake-earned-mb-clozer-area5` | `card-lake-earned-mb-takeoff` | 26735 | 80 / 80 (check at 26732) | no | none | - |
| 21 | `card-lake-earned-mb-clozer-area9` | `card-lake-earned-mb-clozer-area5` | 8293 | 80 / 80 (check at 8290) | no | none | - |
| 22 | `card-lake-earned-mb-clozer-key535` | `card-lake-earned-mb-clozer-area9` | 7872 | 80 / 80 (check at 7868) | no | none | - |
| 23 | `card-lake-earned-mb-clozer-generator` | `card-lake-earned-mb-clozer-key535` | 7332 | 80 / 80 (check at 7328) | no | none | - |
| 24 | `card-lake-earned-mb-clozer-active-flutter` | `card-lake-earned-mb-clozer-generator` | 17233 | 80 / 80 (check at 17230) | no | none | - |
| 25 | `card-lake-earned-mb-clozer-key534` | `card-lake-earned-mb-clozer-active-flutter` | 9802 | 80 / 80 (check at 9800) | no | none | - |
| 26 | `card-lake-earned-mb-clozer-roof` | `card-lake-earned-mb-clozer-key534` | 6476 | 80 / 80 (check at 6474) | no | none | - |
| 27 | `card-lake-earned-mb-clozer-boss` | `card-lake-earned-mb-clozer-roof` | 11824 | 80 / 80 (check at 11820) | no | none | - |
| 28 | `card-lake-earned-mb-clozer-console-area4` | `card-lake-earned-mb-clozer-boss` | 8360 | 80 / 80 (check at 8358) | no | none | - |
| 29 | `card-lake-earned-mb-clozer-console` | `card-lake-earned-mb-clozer-console-area4` | 6534 | 80 / 80 (check at 6530) | no | none | - |
| 30 | `card-lake-earned-mb-clozer-air-first` | `card-lake-earned-mb-clozer-console` | 23374 | 80 / 80 (check at 23372) | no | none | - |
| 31 | `card-lake-earned-mb-city-gauge` | `card-lake-earned-mb-clozer-air-first` | 43529 | 96 / 96 (check at 43526) | no | none | - |
| 32 | `card-lake-earned-mb-uptown-win` | `card-lake-earned-mb-city-gauge` | 31992 | 96 / 96 (check at 31972) | no | none | - |
| 33 | `card-lake-earned-mb-subcity1` | `card-lake-earned-mb-uptown-win` | 13020 | 96 / 96 (check at 13000) | no | none | - |
| 34 | `card-lake-earned-mb-street2` | `card-lake-earned-mb-subcity1` | 27690 | 96 / 96 (check at 27680) | no | none | - |
| 35 | `card-lake-earned-mb-street3` | `card-lake-earned-mb-street2` | 19210 | 96 / 96 (check at 19200) | no | none | - |
| 36 | `card-lake-earned-mb-maingate-entry` | `card-lake-earned-mb-street3` | 39592 | 112 / 112 (check at 39582) | no | none | - |
| 37 | `card-lake-earned-mb-maingate-door` | `card-lake-earned-mb-maingate-entry` | 26356 | 112 / 112 (check at 26330) | no | none | - |
| 38 | `seg_lake_earned_mb_maingate_through` | `card-lake-earned-mb-maingate-door` | - | no card: ends at the title (stage 1, chapter 0 at the last check, pass 77300) | - | none | - |

Totals: 38 links (37 cards + 1 card-less leg); **0 forges (0 of them overrides)**; **0 joins below life_max**.
<!-- chain-table:end -->

The table and its totals are generated (m7-chaintable1): `.venv/bin/python tools/pc/chain_table.py --write` from the manifest;
only the owners are hand-kept, in `config/release_chain_table.yaml` (an owner on a row that is no open join, or an open join with
no owner, is an error). `make hygiene` and `tests/test_chain_table.py` run `--check`. A merge conflict in the block is resolved by
running `--write` on the merged tree. Two joins left the chain since m7-segroute109: m7-segroute108's win card (54590, life 56 of
112, +56), retired by m7-segroute110 (one run from the door through the win to the title with no card, as lane3's m7-segroute105
did on the Omega branch, so the refill on row 38 is the game's own stage-27 load at 56490, life 56 -> 112, not a Continue's;
[4](4-maingate-ending.md) P-S110), and row 32's Uptown win (+48), retired by swfix's m7-uptown2 (life 96 at 31972, saved at
31992; E3 below).

Retired joins (history, kept from master at the m7-chaintable1 merge): row 2 by m7-e7retire1 (the attack win card saved at life 80, P-S117), row 13 by m7-pcplay76 (lake key1 saved at life 80 at the same end place, [hard-m7-pcplay76](../hard-m7-pcplay76.md)), row 8 by m7-pcplay75 (cardon chapter 4 saved at life 80, [hard-m7-pcplay75](../hard-m7-pcplay75.md)), row 21 by m7-pcplay72 (the Clozer area 9 card saved at life 80), row 4 by m7-segroute107 (the road card saved at life 80), row 1 by m7-segroute111 (stage 9 live-walked with no hit, the attack card saved at 80), row 32 by m7-uptown2 (the Uptown fight won with no hit), and m7-segroute108's win card (54590, life 56 of 112, +56) by m7-segroute110: one run from the door through the win to the title with no card, as lane3's m7-segroute105 did on the Omega branch, so the refill is the game's own stage-27 load, not a Continue's ([4](4-maingate-ending.md) P-S110). E7 (row 2) retired by lane3's m7-e7retire1 (the attack win saved at 80 of 80 under the 2026-11-19 pieces ruling; its owner removed from `config/release_chain_table.yaml`); E6 (row 18) retired by lane3's m7-segroute118 (its owner removed from `config/release_chain_table.yaml` in m7-segroute118fix; `chain_table.py --check`: "chain_table: ok: the release-chain table matches the manifest").

Live totals at this tip (the manifest, m7-e7retire1): 38 links, 0 forges, **37 of 37 cards at full life, no join below life_max** (`forge_census.py --chain seg_lake_earned_mb_maingate_through --life-max 80`: "38 entries; 0 forge.", every card row +0): row 2 saves at 80 of 80 (62, +18, until m7-e7retire1); row 18 (boss-won) at 80 of 80 (16 of 80, +64, until m7-segroute118). Historical two-refill census (m7-pcplay76, before m7-segroute112 raised row 2 to 62): `forge_census.py --chain seg_lake_earned_mb_maingate_through --life-max 80` gave "38 entries; 0 forge."; refills on rows 2 (+69, then) and 18 (+64) only; row 13 read "80 (pass 12996) -> 80 (+0)".

### The heal chain (historical; no longer the release chain)

Until m7-segroute109 this page named the heal chain as the chain that reaches the title. Its entries stay in
`config/release_milestones.yaml` and the release check still replays them; retiring them is a later decision. Its start links
in order (corrected in m7-segroute109: the Clozer link is `seg_clozer_boss_card`; `seg_clozer_gen_boss_join_card`, rows 4 and 4a
below, is no longer in the manifest):

`new_game` → `seg_lake_takeoff_join_card` → `seg_clozer_boss_card` → `seg_ch8_heal_card` → `seg_ch9_heal_subcity1_card` →
`seg_heal_street2_card` → `seg_heal_street3_card` → `seg_heal_stage8_card` → `seg_heal_stage8_ending` (the title, checked at pass
76664). `forge_census.py --chain seg_heal_stage8_ending` gives "8 entries; 1 forge: `seg_lake_takeoff_join_card`".

**Redundant once the earned chain is the release chain:** every entry that descends from the forged `seg_lake_takeoff_join_card`,
29 in all (itself included), none on the earned chain or the Omega route: `seg_lake_takeoff_join_card`, `seg_clozer_two_keys`,
`seg_clozer_boss`, `seg_clozer_boss_card`, `seg_clozer_console_join_card`, `seg_clozer_console_keys`, `seg_clozer_generator`,
`seg_clozer_gen_flutter`, `seg_clozer_flutter_buster`, `seg_clozer_down_panel`, `seg_clozer_ledge_lift`,
`seg_clozer_gen_console_join_card`, `seg_clozer_way_back`, `seg_clozer_way_back_air_win`, `seg_clozer_flutter_return`,
`seg_clozer_air_battle_win`, `seg_ch8_city_walk`, `seg_ch8_heal_card`, `seg_ch8_heal_terminal`, `seg_ch9_heal_uptown`,
`seg_ch9_heal_uptown_win`, `seg_ch9_heal_subcity1`, `seg_ch9_heal_subcity1_card`, `seg_heal_street1_big`,
`seg_heal_street1_roofs`, `seg_heal_street2_card`, `seg_heal_street3_card`, `seg_heal_stage8_card`, `seg_heal_stage8_ending`.
Their press files would go with them only where no other entry names the file (not checked here).

The heal chain's forge table as it stood (m7-segroute64; text unchanged):

| # | Milestone id | What is forged | Chapter file | Owner | What retiring it needs |
|---|---|---|---|---|---|
| 1 | `seg_lake_takeoff_join_card` | Chapter 4, and flags 0x1E, 0x528 and 0x53D (`set_flags` 30, 1320, 1341). 0x528 is the yellow refractor (Cardon's reward); Roll's SUPPORT branch needs 0x53D. | [2](2-lake.md) | nobody (lane1's chapter-4 Lake recipe plus lane3's takeoff prerequisites; lane1 paused 2026-11-11) | A start card made by inputs. Lane3's chain below reaches chapter 4 by inputs (`card-cardon-chapter4`: 0x1E and 0x528 set live) and runs on through the Lake (`card-lake-chained-chapter7`) to chapter 8 (`card-ch8-chained-heal`). |
| 2 | `seg_lake_takeoff_join_card` | Items: `equipment: lake_boat_jump_nolife`. That preset inherits `lake_boat_jump` → `lake_boat` → `maingate` (`tools/pc/story_card.py`, `EQUIPMENT`): `lake_boat` replaces the `maingate` parts with 0x505, 0x512, 0x514; the rest is the `maingate` loadout (third slot, damage cut 0x53A..0x53C, **special weapon slot 13 (Shining Laser) at levels 3/3/3/0, armed**) plus jump springs (`lake_boat_jump`), with no life-gauge item (`_nolife` drops it). Every later fight on this chain uses it: the arena's sequences fire TRIANGLE. | [2](2-lake.md) | nobody (as row 1) | The same start by inputs. Lane3's chapter-8 card holds the Splash Mine (slot 11, owned since `card-attack`) in place of the laser (card image byte +0x1DA: 11, not 13). From that card, `config/pc_play_seg_ch9_heal_subcity1.press` follows the heal run area by area to Uptown's area 0 (pass 18600, HP 96), then loses the life-8128 fight with the mine (HP 0 at 21120). Every fight from chapter 9 to the title would be walked again with that loadout. m7-segroute64 did Uptown with the buster (`seg_ch9_chained_subcity1_card`, sub-city 1 at 30920, HP 36). m7-segroute66 walked sub-city 1 and stage 8 with the buster (roof C by jump shots from the raised strip) and the Main Gate to the arena: `seg_ch9_chained_maingate`, phase 1's start at 37982, HP 65. m7-segroute68 bought the Junk Shop's Life Gauge (max 112) and Energy Canteen on the way (`seg_ch9_chained_maingate` re-recorded: phase 1's start at 38146, HP 108) and won phase 1 with the buster and the canteen (`seg_ch9_chained_phase1`: phase 2's start at 44950, HP 72). The stop: phase 2 (life 16384) is not won with the buster (the boss keeps 10354 or more in 84 variants). The chain does not reach the title, so no join-card entry is made redundant yet ([4](4-maingate-ending.md), P-S66, P-S68). |
| 3 | `seg_lake_takeoff_join_card` | Position: stage 13, entry 0, (-1280, -129, 1280), angle 0; the support car parked at stage 8 area 0 (`car: 8,0`). The card is saved at pass 8000 of an inline New Game press run. | [2](2-lake.md) | nobody (as row 1) | Retired along with rows 1 and 2. |
| 4 | `seg_clozer_gen_boss_join_card` | Position: stage 19, entry 8, (-1280, -769, -1344), angle 2048, area 8's raised boss walk (m7-pcplay38). A disclosed join: the walk is not reached by inputs. No stage flag or item is written. | [3](3-clozer.md) | lane6 Clozer | An input route onto area 8's raised walk. The springs do not bridge the measured height and no lift has been found (m7-pcplay38, segroute53). Lane3's chain has the same position join (`card-clozer-chained-gen-boss-join`). |
| 4a | `seg_clozer_gen_boss_join_card` | HP: the card is a save at pass 114800 of a press run, Continued by the next leg, so Continue sets life from life_max. The YAML's check reads HP 21 at 114700 and the release run's capture HP 21 at 114799, just before the save; life_max is 80 on this loadout (no life item), so the Continue adds 59. | [3](3-clozer.md) | lane6 Clozer | One continuous press run across the save (no Continue), or the boss fight walked with HP 21 at its start. Reaching the raised walk by inputs (row 4) alone does not retire it. |
| 5 | `seg_ch8_heal_card`, `seg_ch9_heal_subcity1_card`, `seg_heal_street2_card`, `seg_heal_street3_card`, `seg_heal_stage8_card` | Join cards: each is a save at a pass the route picks (64814, 28164, 17830, 9870, 10260), Continued by the next leg. HP: Continue sets life from life_max. No stage, entry, position, flag or item is written. | [3](3-clozer.md), [4](4-maingate-ending.md) | decomp heal chain | For the HP: no life lost before the two short joins. The last checks before each save show HP 96 at chapter 8, sub-city 1 and street 2 (life_max 96, so the refill adds nothing), but **52 at street 3's card** (pass 9864) and **66 at stage 8's card** (10250); Continue raises both to 96. For the joins themselves: one continuous press run across them, or saves only where the game saves. |
| — | `seg_ch9_heal_subcity1_card`, `seg_heal_stage8_card` | **Retired by m7-segroute64:** the stage 29 / entry 0 / (512, -1, 8960, 0) and stage 8 / entry 0 / (6784, -1, 768, 3072) overrides. | [4](4-maingate-ending.md) | decomp heal chain | Done: generated without them, both cards are byte-identical to the release run's cards. |

Rows: 6 live (3 on the first card, 2 on the Clozer card), plus 1 retired. Owned: 3 (rows 4, 4a and 5). Unowned: 3 (rows 1 to 3, all on the first card).

## The other chain (lane3's and lane6's; to the title since m7-segroute86)

Lane3's and lane6's chain reaches the title since m7-segroute86 (2026-11-15). It is listed because it is what would replace rows 1 to 3 above:

`new_game` → `card-attack` → `card-attack-unforged-win` → `card-cityhall-unforged-heal` → `card-road-stage10` → `card-forest-entrance` → `card-cardon-chapter4` →
`card-lake-chained-chapter7` → … → `card-clozer-chained-gen-boss-join` → … → `card-ch8-chained-heal` → `seg_ch9_chained_subcity1_card` → `seg_ch9_chained_street2_card` → `seg_ch9_chained_street3_card` → `seg_ch9_chained_stage8_card` → `seg_ch9_chained_maingate` (the Main Gate arena, phase 1's start; m7-segroute66, re-recorded m7-segroute68) → `seg_ch9_chained_phase1` (phase 1 won, phase 2's start; m7-segroute68); beside them, with the sale loadout (life max 160): `seg_ch9_chained_sale_maingate` → `seg_ch9_chained_sale_phase1` (phase 2's start at HP 32; m7-segroute78); with the Machine Buster by inputs, from `seg_ch9_chained_stage8_card`: `seg_ch9_chained_mb_dodge_phase1` (phase 2's start at life 104; m7-segroute84) and `seg_ch9_chained_mb_ending` (phase 2 won, chapter 11, the ending and the title at pass 99400; m7-segroute86). Since m7-segroute88 the chain starts on master's earned road (above), not on `card-attack-boss` and `card-woods-boss-604`; the Machine Buster line and `seg_ch9_chained_sale_maingate` were recorded again on it, `seg_ch9_chained_sale_phase1` and `seg_ch9_chained_sale_phase1b` fail on it (P-S88).

Until m7-segroute86 it stopped at the arena's phase 2 (phase 1 won, m7-segroute68; the Shining Laser at 3/3 that wins it is out of the chain's reach, m7-segroute70; the buster parts surveyed in phase 2 from forged-ownership cards (m7-segroute72) all lost; that bounds those loadouts and legs only; m7-segroute74 bought the Turbo Charger by inputs too, and a jump over the boss's landing ring brought the best leg to the boss at 5,494 of 16,384; m7-segroute76 stood still in its sub-mode 5 and fired in windows: 4,504, the rest lost in sub-mode 6 below half life; the sale loadout (life max 160) needs the Main Gate walked again from area 5), so it did not reach the title. m7-segroute86 won phase 2 with the buster (P-S86: livewalk's `mark` rule against sub-mode 6's falling missiles, a hill climb from segroute84's best leg) and walked on to the title.

**Census row (m7-segroute86): heal-chain entries made redundant, none retired.** As a way to the title, `seg_ch9_chained_mb_ending` makes these redundant: `seg_lake_takeoff_join_card` (rows 1 to 3), the join cards `seg_ch8_heal_card`, `seg_ch9_heal_subcity1_card`, `seg_heal_street2_card`, `seg_heal_street3_card`, `seg_heal_stage8_card` (row 5) and `seg_heal_stage8_ending`. It does not lower the forge count by itself: in rows 1 to 3's place it carries `card-attack-boss` and `card-woods-boss-604` (table below). `card-clozer-chained-gen-boss-join` is row 4's position again, so row 4 is on both chains.

| Milestone id | What is forged | Chapter file | Owner | What retiring it needs |
|---|---|---|---|---|
| `card-attack-boss` | Flags 0x386, 0x38E, 0x52D, 0x605, 0x607..0x609, 0x60B, 0x60D, 0x610, 0x611 (the item route's flags at its boss start, except 9, 0x620 and 0x621). Items: `equipment: uptown` (the `maingate` parts, life item and damage cut, no special weapon). | [1](1-forest-cardon.md) | nobody | That item route by inputs to the uptown attack's boss. With the New Game loadout the boss is reached with HP 24 and lost (m7-pcplay15). |
| `card-woods-boss-604` | Flag 0x604, the woods boss's defeat (st0a `func_8010E254` state 3 sets only 0x604). | [1](1-forest-cardon.md) | lane3 Woods/Cardon | The woods boss won by inputs. Lane3's segroute53 reports "0x604 gap remains". |
| `card-clozer-chained-gen-boss-join` | Position only, as row 4 above. | [3](3-clozer.md) | lane6 Clozer / lane3 | As row 4. |
| `seg_ch9_chained_subcity1_card`, `seg_ch9_chained_street2_card`, `seg_ch9_chained_street3_card`, `seg_ch9_chained_stage8_card` | Join cards, as row 5: each is a save at a pass the route picks (30954, 17512, 13926, 17760), Continued by the next leg, so life is set from life_max (36, 88, 39 and 11 -> 96). No stage, entry, position, flag or item is written (`chain: copy`). | [4](4-maingate-ending.md) | decomp (m7-segroute64/66) | One press run from chapter 8 to the end of the chain, with no save between. |

**Census row (m7-segroute88): re-rooted, two forges left.** The master merge put `seg_ch9_chained_mb_ending`'s ancestry on master's earned `card-forest-entrance` chain, so the m7-segroute86 row's `card-attack-boss` and `card-woods-boss-604` are gone from it. Its 20 entries have two forges: `card-forest-entrance`'s `equipment: uptown_nolife` and `card-clozer-chained-gen-boss-join`'s raised boss-entrance position (row 4). Lane6's earned raised walk (`pcplay_chained_clozer_boss_card`) would retire row 4 from this chain, but only with the legs below it recorded again (P-S88). None retired here.

**Census row (m7-segroute90): a second road to the Main Gate with one forge.** Seven new entries re-root lane3's
Clozer-to-Main-Gate chain on lane6's earned `pcplay_chained_clozer_boss_card` by inputs (P-S90): `seg_clozer_boss_console_card` →
`seg_ch8_clozer_heal_card` → `seg_ch9_clozer_subcity1_card` → `seg_ch9_clozer_street2_card` → `seg_ch9_clozer_street3_card` →
`seg_ch9_clozer_stage8_card` → `seg_ch9_clozer_mb_maingate_card` (the Main Gate's entry, HP 160). Its 18 entries have one forge,
`card-forest-entrance`'s `equipment: uptown_nolife`. `seg_ch9_chained_mb_ending` is still on lane3's chain with two (row 4 stays)
until the new chain's ending is recorded. `seg_ch9_chained_sale_phase1` and `_phase1b` retired.

**Census row (m7-segroute92): the new chain to phase 1 won, no new forge.** `seg_ch9_clozer_mb_dodge_phase1` (start
`seg_ch9_clozer_stage8_card`, one continuous run through the Main Gate, no card) wins phase 1 at life 64 (P-S92). Its 19 entries
have the same one forge, `card-forest-entrance`'s `equipment: uptown_nolife`. Phase 2 is not won on it yet (best: the boss at
5,314), so `seg_ch9_chained_mb_ending` (two forges) stays the road to the title. The Main Gate's areas were not carded: a card
saved below full life and Continued would be a new HP-join row (rows 4a and 5).

**Census row (m7-segroute94): the re-rooted chain to the title, no new forge.** `seg_ch9_clozer_mb_ending` (start
`seg_ch9_clozer_stage8_card`, one continuous run, no card, no save) crosses the Main Gate with no life lost, wins phase 1 at life 64
and phase 2 at life 4, then reaches chapter 11, the ending, the epilogue and the title (P-S94). Its ancestry has the same one forge,
`card-forest-entrance`'s `equipment: uptown_nolife`, so the title is now reached with one forge (lane3's `seg_ch9_chained_mb_ending`
has two).

**Census row (m7-segroute96, rewritten at the m7-segroute96merge merge): an earned chain to chapter 9 with no forge; the title still needs one.**
Master's road (`card-road-stage10` → `card-earned-woods-license` → `card-earned-forest-604-survey`, P-S75; row E1, 0 forges) carries
lane3's earned chain (`card-earned-cardon-arrival-survey` and its dependants). The chain from New Game to chapter 8
(`card-lake-earned-life-clozer-city-heal-survey`) and on to Uptown's life-8128 fight (`seg_ch9_earned_uptown`) has **no forge**. It does
not reach the title: that fight is lost on the earned loadout (best: the record at 7,516, P-S96). Master's Machine Buster branch
(lane6's `card-lake-earned-machine-buster` .. `card-lake-earned-mb-street3`, which wins Uptown) runs on it from New Game to street 3 of
sub-city 1 with no forge. `seg_ch9_clozer_mb_ending` stays the road to the title with one forge, `card-forest-entrance`'s
`equipment: uptown_nolife`.
Historical: P-S96 re-rooted this chain on decomp's `seg_forest_earned80_card` (a second earned Forest card from `card-road-stage10`);
the m7-segroute96merge merge (2026-11-17) dropped that entry and its press file, so master's route is the only root.

## Earned chain (New Game to the Machine Buster's door)

Lane6's earned chain (m7-pcplay57 to m7-pcplay66) runs by inputs from New Game to `card-lake-earned-mb-maingate-door`, the card
decomp's m7-segroute97 works the Machine Buster fight from. Since m7-segroute108 decomp's legs carry it on to the title (one leg since m7-segroute110), and
since m7-segroute109 that whole chain is the release chain (above, 38 links since m7-segroute110). `tools/pc/forge_census.py --chain card-lake-earned-mb-maingate-door
--life-max 80` prints the full per-card table: forged keys, the join's save pass, and the life the Continue gives. It has 37 start
links since the m7-pcplay70 master merge put lane3's `card-earned-woods-license` between the road and the forest card (36 after
m7-pcplay69 took the road survey off the chain, 40 before m7-pcplay66 ran three joins through). New Game first:

`new_game` → `card-attack` → `card-attack-unforged-win` → `card-cityhall-unforged-heal` → `card-road-stage10` →
`card-earned-woods-license` → `card-earned-forest-604-survey` → `card-earned-cardon-arrival-survey` →
`card-earned-cardon-chapter4-survey` → `card-lake-earned-takeoff-survey` → `card-lake-earned-boat1-won-survey` →
`card-lake-earned-machine-buster` → `card-lake-earned-mb-ruins` → `-key1` → `-key2` → `-key2-home` → `-key3` → `-gate` →
`-boss-won` → `-takeoff` → `-clozer-area5` → `-clozer-area9` → `-clozer-key535` → `-clozer-generator` →
`-clozer-active-flutter` → `-clozer-key534` → `-clozer-roof` → `-clozer-boss` → `-clozer-console-area4` → `-clozer-console` →
`-clozer-air-first` → `-city-gauge` → `-uptown-win` → `-subcity1` → `-street2` → `-street3` → `-maingate-entry` →
`-maingate-door` (the `-` ids are `card-lake-earned-mb-...`).

- **Forged keys:** none since m7-pcplay69 (E1). None of the 37 has a `set_flags`, `stage`, `entry`, `pos`, `car`, `chapter`,
  `clear_flags`, `equipment` or `player_bytes` key.
- **Join cards:** every link is one: a save at a pass the route picks, `chain: copy` from `card-attack-unforged-win` on, then a
  Continue by the next leg.
- **What a Continue does:**
  - It sets life to life_max: 80 up to `card-lake-earned-mb-city-gauge` (no life item; pcplay57), 96 from there, and 112 from
    the Junk Shop's second gauge in `card-lake-earned-mb-maingate-entry`'s leg.
  - It refills the special weapon's energy (`sp_energy`).
  - It resets the rand count to 0.
- **The life column** is the last check at or before the save.

| # | Milestone id | What is forged | Chapter file | Owner | What retiring it needs |
|---|---|---|---|---|---|
| E1 | `card-earned-road-604-survey` | **Retired (m7-pcplay69): 0 forges.** On master's route the forest card starts from lane3's `card-earned-woods-license` (P-S75, the Woods won by inputs; `config/pc_play_seg_forest_earned_entrance.press`, card at 6188); the forged survey is off the chain. lane6's m7-pcplay69 retired it by a second route (from `card-road-stage10`, card at 47124); master's merge of lane6 at 402f4e009 kept master's route and dropped that one (`config/pc_play_forest_entrance_earned.press`). **The +47 retired (m7-pcplay70):** the woods-license leg heals at Data's support car at stage 6 (544, -769, 1408) before the save, so woods-license and the forest card are both at 80 of 80 (E8). Evidence texts that say "inherited Woods 0x604" are history. | [1](1-forest-cardon.md) | lane3 / lane6 | Nothing. |
| E2 | `card-lake-earned-mb-maingate-door` | **Retired for life (m7-pcplay66).** The door is saved at 26356 at 112 of 112 (the area-1 guard and area 2 with no hit), so the Continue gives +0. It is still a join card: it is the fight's start. | [4](4-maingate-ending.md) | decomp (the fight) | Nothing for life. The save itself goes only if the fight runs on from `-maingate-entry` with no card at the door. The fight from it is won by inputs at attack 3 (m7-segroute103, `seg_lake_earned_mb_maingate_mb_won`: phase 2 at life 56, on to chapter 11). |
| E3 | `card-lake-earned-mb-uptown-win` | **Retired for life (m7-uptown2).** The Uptown fight is won with no hit: life 96 at 31972, saved at 31992, so the Continue gives +0. The fight also keeps stage window record 59 of group 3 (a piece the boss's lobs wear down; d 4 at the end, state 3 as on the old card; among the tested changes, restoring its state alone recovered all of sub-city 1's state lines), so `-subcity1` replays 6,510 of 6,510 state lines identically from the new card; the end state line differs from the old one only in life, pass and rand_calls. Before: life 48 of 96 at 26880, saved at 26900 (+48). m7-pcplay70 tried both levers again (a live fighter after pcplay67's dodge, and ORBIT with an R2 shot every K steps): no win, every run dies (`docs/hard-m7-pcplay70.md`). | [4](4-maingate-ending.md) | lane6 | The Uptown fight won with less lost. No heal lies between it and street 3: the "heal terminal" is chapter 8's story terminal, and the car is walled (pcplay58). Without the +48, street 3's 60 is fatal. m7-pcplay67 (not retired): the one hit is the kind-0x41 boss's lobbed kind-2 shot (48) at 20711. A RIGHT run of 48 passes at 20686 dodges it, and a press-edit climb (five rounds) moves the first later hit from 22197 to 23084. But the old presses then no longer reach the boss (its life stays 4176 from 21900 on), so no run wins. livewalk's DODGE leg with `mark` on the lobs dies by 21216. m7-uptown1 (won with no hit, not committed): `routesearch.py beam` from pass 20400 in 200-pass slices, a slice kept only with no life lost, scored by the boss's life: livewalk ORBIT to 25000 (the Machine Buster's 32 energy is gone by about 21300 in the old leg, so the rest is the buster), then ORBIT or DODGE (R2+SQUARE, `near`, `lob`) per slice. The boss is gone at 27584 with life 96; the end place, flags and Zenny are the old ones, 3,080 passes later. The stop: the saved image also differs at +0xA85..+0xA90, which is not the map-visit record: image +0x480..+0x127F is `D_800BD3B8`, the stage window records' 2-bit states (`func_8003B278` copies it back from `D_800B6230` = `Cd_sector_ring` +0x480, 0x70 units of 0x20 bytes), so bytes +0x605..+0x610 of it, records the two fights leave in other states; and the child leg (`-subcity1`) then replays 6,466 of 6,510 state lines identically: at its stage-25 area-3 pass its L1 turn differs from 12817, a load comes 2 passes later and its rand count ends 10 lower, same end place. The save pass (play time) is not the cause (six save passes, the same 6,466). Lever: find which records those bits are (`Stage_choice_get` reads them) and end the fight with the old states, or a ruling. Candidate press file and YAML patch: the m7-uptown1 report. m7-uptown2 (retired): restoring each changed record byte on resealed copies of m7-uptown1's card: restoring record 59's state alone recovered all 6,510 state lines among the tested changes (`sub-only9` loses 44 matches, `sub-fix9` restores all 6,510); the captures do not count reads of the other group-3 records (record 59: image +0xA8E bits 6-7); pc_game `--jev-wrec 3:59` puts its live strength on the state line, and `routesearch.py beam` with `min_of('wd3_59') != 0` in `alive` (and a back-off that leaves a lineage failing the same slice twice) found the win from 22800 on (boss gone at 29596). |
| E4 | `card-lake-earned-mb-street3-out`, `-clozer-air-win`, `-clozer-guidance-flutter` | **Off the chain (m7-pcplay66).** Their child legs run on in one press run (`routesearch.py splice`), and the leg's own refill absorbs the life: the Junk Shop gauge (36 → 112), Roll's SUPPORT talk (51 → 80) and the Flutter talk (48 → 80). The entries stay in the manifest, unused by this chain. | [3](3-clozer.md), [4](4-maingate-ending.md) | — | Done. |
| E5 | `card-lake-earned-mb-clozer-boss`, `-clozer-console-area4` | **Retired for life (m7-pcplay67).** The boss is won with no hit (five dodges put in by a routesearch climb; 0x53 at 9055) and saved at 11824 at 80 of 80, the right chest at the same place. The console leg sidesteps area 9's kind-0x43 body and walks the rest by livewalk: area 4 at 8358, card at 8360, 80 of 80. The Continues give +0. Both are still join cards. | [3](3-clozer.md) | lane6 Clozer | Nothing for life. |
| E6 | `card-lake-earned-mb-boss-won` | **Retired for life (m7-segroute118, [2](2-lake.md) P-S118):** boss-won saves at 22000 at 80 of 80 (was 16; the Continue gives +0, was +64) on its own press file: m7-segroute115fix's no-hit fight, then four air-tapped jumps from the corner sync re-land the old end place (-123, -1, -8376) yaw 2384 (statecmp: only pass, hp and rand_calls differ); the 69-entry chain release check passes. Closed on the merged tree (m7-segroute118fix): E6's owner removed from `config/release_chain_table.yaml`; `chain_table.py --check`: "chain_table: ok: the release-chain table matches the manifest". History: **m7-pcplay76 retired key1 (+30)** to E8 (`docs/hard-m7-pcplay76.md`): from g3's no-hit start, s0 is let crash at 11346 (its saved flag 0x618, as in the original) and s4 at 11468 without a hit, the kind-61 record f6 left asleep, then the chest-face sync (the z -16351 and -15647 wall stops, a face slide at yaw 2180, DOWN at yaw 2028 and UP at 2072) lands on the end place (-5831, -769, -15627), yaw 1084, and the chest is opened with the original's presses; saved at 13000 at 80 of 80. Its card differs from the old one only in life, play time, seals and two map-visit bytes (`Sce_flag` equal), and key2 and key2-home replay with 0 differing state lines. **m7-pcplay75 retired cardon chapter 4 (+34)** to E8 (`docs/hard-m7-pcplay75.md`): pcplay74's live area-1 visit and key-2 re-sync, then area 2's last visit walked live (the msg-1 question answered 0, the key-3 item met at the corner, and the seven kind-26 items the original kills shot too, since each kill is a saved `Sce_flag` bit, 0x622 and 0x624..0x629), re-synced at the area-1 door (orig 29398 = new 27310; 1619 sampled poses to the save, 0 differ); no hit, saved at 30547 at 80 of 80. Its card differs from the old one only in life, play time, seals and five map-visit bytes (`Sce_flag` and +0x1D2 equal), and takeoff-survey and range-takeoff-survey replay identically from it. (History, m7-pcplay75: key1's end place, s4's knockback stop, was not reached by axis walks from a wall; pcplay76's two angled moves reach it.) **m7-pcplay72 retired area9 (+40)** to E8: a dodge, the kill and a closed-loop walk over the three 25-zenny shards ([3](3-clozer.md), P-72); the other three (history): `docs/hard-m7-pcplay72.md` (chapter 4 works but is held: its card differs in eleven `Sce_flag` bits 0x60C..0x629 and the load counter +0x1D2, a question for the user, m7-pcplay72fix). **m7-segroute115** ([2](2-lake.md), P-S115): boss-won not retired; 2,202 press-edit executions (1,315 distinct scripts; the first climb repeats the second's first four sweeps), none wins with fewer than two hits (each hit can be dodged, but the open-loop rest then misses the boss or takes new hits: in the first three rounds 2, 7 and 2 keep two hits without a win, the rest take three or four; best, round 3's no-hit chain: no hit to 16000, the boss at 1048 of 2048), and the end place is a jump's landing, so a changed fight must re-land it; the lever is a closed-loop fight plus a re-landing. **m7-segroute115fix** (P-S115): the closed-loop fight (a DODGE beam, no R2, a RIGHT+L1 strafe with jump-apex shots) kills the boss at 21374 with no hit, life 80 (1,118 executions, 1,077 distinct), and replays open-loop; the re-landing (780 executions, 773 distinct) syncs the corner (-33, -8399) at yaw 2384 but gets no nearer than (-112, -8371) (x 11, z 5 off, 16 by the search's score; `build/pc/s115f/move2/v120/cand.json`), with (-123, -8399) the exact-x landing (z 23 off): no card change. **m7-pcplay73** (`docs/hard-m7-pcplay73.md`): boss-won works as a splice, held on the same counter: the boss and takeoff in one run from the gate card, a closed-loop walk through ruins area 0 with no hit, Data's Energy Charge at the Uptown car (16 → 80); the takeoff card's end state equals the old one's but for pass, cd and rand_calls and clozer-area5 replays identically, but +0x1D2 is one lower (a splice drops a Continue, which counts as a stage load; rebuilt on the clean gate card in m7-pcplay73fix: takeoff 0x4B → 0x4A). Chapter 4 needs all four of its hits avoided (the +16 pickup at 27728 comes before the last hit, so with the first three avoided it is wasted at the cap; m7-pcplay74); none of the 136 press-edit candidates tried does it (those with fewer hits go astray in the open-loop rest; the 23 that reach the talk spot keep all four hits). **m7-pcplay74** (`docs/hard-m7-pcplay74.md`): chapter 4's first area-1 visit is solved live (no hit, Zenny and sp as before; the sampled poses of the open-loop rest match the original contiguously from orig 14728 through 23892 at offset -2812, while 64 between 14554 and 23894 differ, among them the area-2 arrival, Z -6272 vs -6208, and 23894, (-5097, -33) yaw 2048 vs (-5129, -39) yaw 1920), the fourth visit's kind-62 push during the message is undone by a wall re-sync, and after it the sampled poses match from orig 24570 through 27068, until the last area-2 visit, where the moving kind-26 items follow rand; key1 was not attempted. Screened by a splice in pcplay66, the next leg holds no refill: area9 → key535 and key1 → key2 die; takeoff-survey → boat1-won diverges. **m7-pcplay70 retired machine-buster (+24) and takeoff (+32):** both legs visit the Uptown support car after their hits, and Data's Energy Charge in that visit, the rest shifted, keeps the end place (E8). takeoff-survey's Uptown walk passes the same spot in chapter 4, where the car is not there. **m7-pcplay71 retired cardon arrival (+38) and takeoff-survey (+32)** (E8): the arrival leg gets Data's Energy Charge at the stage-12 support car before the save, the special energy spent back to 12 and the old presses shifted +9548; the takeoff-survey leg walks the stage-8 road at z -150, clear of the four traffic cars, to the same door spot (presses shifted -506). Both children replay identically. (History, m7-pcplay71: the way back then could not stand on the talk spot's x 656, and area9 and boss-won were not reached in that time box, `docs/hard-m7-pcplay71.md`; m7-pcplay72's diagonal blend reaches x 656 and retired area9.) **m7-pcplay68 (kept in the m7-pcplay68merge master merge) retired key2 and key3 (+48 each)** to E8; key1 and the key cards' parents are farmhits'. | [1](1-forest-cardon.md), [2](2-lake.md), [3](3-clozer.md) | lane6 Lake/Clozer | A pickup or a talk before the save, or less damage in the leg. A run-through only helps where the next leg refills life. |
| E7 | `card-attack-unforged-win` (`card-road-stage10` retired for life, m7-segroute107; `card-attack` m7-segroute111) | **Retired for life (m7-e7retire1, [1](1-forest-cardon.md) P-S117):** the card saves at 38201 at 80 of 80 (was 62; the Continue gives +0, was +18) on m7-segroute117's no-hit boss route, its own press file `config/pc_play_attack_unforged_win.press` (m7-e7retire1fix; the presses of its twin `route-attack_unforged`'s `config/pc_play_attack_unforged.press`, byte for byte). Its state differs from the 62 card's only in life, `rand_calls` and the live `pieces` wear, which the user's 2026-11-19 ruling allows because the saved piece bytes are equal and every child replays (`tools/statecmp.py state ... --cards --children --card`). History: m7-segroute117/117fix had found the route and held it under the 2026-11-17 rule. Before: life 62 at the save (11 before m7-segroute112), +18 (+69 before that). Run through (pcplay66), its life 11 does not last to the City Hall heal: the leg's first hits kill (a game over at 42938). m7-segroute107: a boss-fight wait (16 passes at 35522) gives 43 at the win's save, but the run across the save still dies in the raid (hits from 41578, dead at 41834): without the Continue the raid's foes act differently. m7-segroute111: robot 1 costs 35 (80 -> 45, its cube +16: 61 at the boss) and the boss 50, so a save at 80 needs both near zero; 36 live KITE legs on the boss from 31790 (near 400/600/800, far 900..1100, turn 150..350) end at best at 11 and most die (the recorded leg's own parameters die when walked live). **`card-attack`: 80 of 80 (m7-segroute111, P-S111 in [1](1-forest-cardon.md))**: stage 9 live-walked with no hit, saved at 87281; **`card-road-stage10`: 80 of 80 (m7-segroute107, P-S107)**. Both Continues give +0. m7-segroute112 (P-S112 in [1](1-forest-cardon.md)): robot 0's second cube despawns before robot 1 is down, but leaving it moves robot 1's ambush: 5 lost (was 35), and robot 1's cube walked from (400, 5900) clear of its Zenny drops gives 80 at the boss; the boss leg (KITE with the Splash Mine plus climbed one-press jumps) takes three hits, 80 -> 62. | [1](1-forest-cardon.md) | lane3 | Nothing for life (retired). History: the boss's three hits (32021, 32076, 32123; 18 in all) were the lever. |
| E8 | the other 32 cards (`card-attack` (m7-segroute111, E7), `card-lake-earned-mb-key1` (m7-pcplay76), `card-earned-cardon-chapter4-survey` (m7-pcplay75), `card-lake-earned-mb-clozer-area9` (m7-pcplay72), `card-road-stage10` (m7-segroute107, E7), `card-cityhall-unforged-heal`, life 80 after the City Hall heal (its end check is new in pcplay66), `card-earned-woods-license` and `card-earned-forest-604-survey` (m7-pcplay70, E1), `card-earned-cardon-arrival-survey` and `card-lake-earned-takeoff-survey` (m7-pcplay71), `card-lake-earned-boat1-won-survey`, `card-lake-earned-machine-buster` (m7-pcplay70), `-ruins`, `-key2` and `-key3` (m7-pcplay68), `-key2-home`, `-gate`, `-takeoff` (m7-pcplay70), `-clozer-area5`, `-clozer-key535`, `-clozer-generator`, `-clozer-active-flutter`, `-clozer-key534`, `-clozer-roof`, `-clozer-console`, `-clozer-air-first`, `-city-gauge`, `-subcity1`, `-street2`, `-street3`, `-maingate-entry`, `-maingate-door`) | Join cards at full life: the Continue adds no life, and no key is written. **m7-pcplay68:** `-key2` (saved at 11536) and `-key3` (11964) walk Lake area 1 live past the charging kind-61 records with no hit (32 of 80 before). Replayed on master's pcplay70 chain in m7-pcplay68merge: against master's key2 and key3 (11790, 11900) the state lines at the last pass differ only in `hp` (32 to 80), `pass` and `rand_calls` (8828/8811, 7171/7170), and the children key2-home and gate give byte-identical state logs from either card (docs/pc-playthrough.md). key2 keeps segroute71's presses to 8342 because they set saved flag 0x61A. | all | — | Nothing for life. The saves themselves go only by one press run across each. |

The rows cover the retired forge (E1) and the join cards (E2, E3 and E5 to E8). Of the 37 cards, none is below life_max and all 37 are at it (E8's 32, which include E2's door, plus E5's two, E3's Uptown win since m7-uptown2, E6's boss-won since m7-segroute118 and E7's attack win since m7-e7retire1, +0). Before m7-e7retire1 the count was 1 below (E7's, +18) and 36 at it; before m7-segroute118, 2 below (E6's boss-won, +64, and E7's) and 35 at it (historical).
m7-pcplay70 brought the forest card, the Machine Buster card and the takeoff card to full life; m7-pcplay68 (kept in the merge) key2
and key3; m7-pcplay71 the cardon arrival and takeoff-survey cards; m7-pcplay72 the Clozer area 9 card; m7-uptown2 the Uptown win;
m7-segroute107 `card-road-stage10`; m7-pcplay75 the cardon chapter 4 card; m7-segroute111 `card-attack`; m7-pcplay76 lake key1. Recounted in m7-pcplay76 (`forge_census.py --chain seg_lake_earned_mb_maingate_through
--life-max 80`: "38 entries; 0 forge.", 2 joins below +0: rows 2, 18).
Three joins are off the chain (E4). m7-pcplay67 retired E5's two joins for life.

## Stale press headers

These headers still name forged starts that later work replaced. The YAML is right; only the comments are old:
- `config/pc_play_seg_ch9_heal_subcity1.press` and `config/pc_play_seg_ch8_car_heal.press` name `seg_clozer_air_join_card`. That
  entry no longer exists; `seg_clozer_gen_boss_join_card` replaced it.
- `config/pc_play_seg_subcity_street2.press` and `config/pc_play_seg_subcity_key2room.press` name older forged starts
  (`seg_street1_card`, the Main Gate recipe).
- `config/pc_play_seg_heal_key1room.press` and `config/pc_play_seg_heal_street3.press` name the forged street joins that
  m7-segroute58 retired.
