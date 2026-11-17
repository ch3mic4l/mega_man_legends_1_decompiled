# The PC playthrough: forge census

The release chain is the chain of `config/release_milestones.yaml` entries that `tools/pc/release_check.py` replays from New
Game to the title. Each entry's `start` names the card it Continues from. This page lists every forge, join card, position
override and forced flag that chain still uses (m7-segroute64, 2026-11-14). It is built from the YAML's `card:` keys and the
press files' headers, and gives facts only. The chapter files hold the routes: [1 Forest and Cardon](1-forest-cardon.md),
[2 the Lake](2-lake.md), [3 Clozer](3-clozer.md), [4 Main Gate to the ending](4-maingate-ending.md), and the census of the whole Omega route ([5](5-omega-route.md), m7-segroute105).

How a card forges (`tools/pc/release_check.py`, `command()`; `src/pc/game/pc_main.c`):
- A generated card is a save at an arbitrary pass (`card.at`).
- Any `stage`, `entry`, `pos` or `car` key is passed to pc_game as `--save-*` and written over the live value just before the
  packer runs. Without the key, the save holds the live value.
- `chapter`, `set_flags`, `clear_flags`, `equipment` and `player_bytes` are written into the saved card afterwards by
  `tools/pc/story_card.py`. The presets are its `EQUIPMENT` table.
- The next leg Continues from the card, and Continue sets life from life_max.

## The chain that reaches the title

The heal chain, start links in order:

`new_game` → `seg_lake_takeoff_join_card` → `seg_clozer_gen_boss_join_card` → `seg_ch8_heal_card` → `seg_ch9_heal_subcity1_card` →
`seg_heal_street2_card` → `seg_heal_street3_card` → `seg_heal_stage8_card` → `seg_heal_stage8_ending` (the title, checked at pass
76664).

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
decomp's m7-segroute97 works the Machine Buster fight from. `tools/pc/forge_census.py --chain card-lake-earned-mb-maingate-door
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
| E3 | `card-lake-earned-mb-uptown-win` | **Retired for life (m7-uptown2).** The Uptown fight is won with no hit: life 96 at 31972, saved at 31992, so the Continue gives +0. The fight also keeps stage window record 59 of group 3 (a piece the boss's lobs wear down; d 4 at the end, state 3 as on the old card; among the tested changes, restoring its state alone recovered all of sub-city 1's state lines), so `-subcity1` replays 6,510 of 6,510 state lines identically from the new card; the end state line differs from the old one only in life, pass and rand_calls. Before: life 48 of 96 at 26880, saved at 26900 (+48). m7-pcplay70 tried both levers again (a live fighter after pcplay67's dodge, and ORBIT with an R2 shot every K steps): no win, every run dies (`docs/hard-m7-pcplay70.md`). | [4](4-maingate-ending.md) | lane6 | The Uptown fight won with less lost. No heal lies between it and street 3: the "heal terminal" is chapter 8's story terminal, and the car is walled (pcplay58). Without the +48, street 3's 60 is fatal. m7-pcplay67 (not retired): the one hit is the kind-0x41 boss's lobbed kind-2 shot (48) at 20711. A RIGHT run of 48 passes at 20686 dodges it, and a press-edit climb (five rounds) moves the first later hit from 22197 to 23084. But the old presses then no longer reach the boss (its life stays 4176 from 21900 on), so no run wins. livewalk's DODGE leg with `mark` on the lobs dies by 21216. m7-uptown1 (won with no hit, not committed): `routesearch.py beam` from pass 20400 in 200-pass slices, a slice kept only with no life lost, scored by the boss's life: livewalk ORBIT to 25000 (the Machine Buster's 32 energy is gone by about 21300 in the old leg, so the rest is the buster), then ORBIT or DODGE (R2+SQUARE, `near`, `lob`) per slice. The boss is gone at 27584 with life 96; the end place, flags and Zenny are the old ones, 3,080 passes later. The stop: the saved image also differs at +0xA85..+0xA90, which is not the map-visit record: image +0x480..+0x127F is `D_800BD3B8`, the stage window records' 2-bit states (`func_8003B278` copies it back from `D_800B6230` = `Cd_sector_ring` +0x480, 0x70 units of 0x20 bytes), so bytes +0x605..+0x610 of it, records the two fights leave in other states; and the child leg (`-subcity1`) then replays 6,466 of 6,510 state lines identically: at its stage-25 area-3 pass its L1 turn differs from 12817, a load comes 2 passes later and its rand count ends 10 lower, same end place. The save pass (play time) is not the cause (six save passes, the same 6,466). Lever: find which records those bits are (`func_8003B360` reads them) and end the fight with the old states, or a ruling. Candidate press file and YAML patch: the m7-uptown1 report. m7-uptown2 (retired): restoring each changed record byte on resealed copies of m7-uptown1's card: restoring record 59's state alone recovered all 6,510 state lines among the tested changes (`sub-only9` loses 44 matches, `sub-fix9` restores all 6,510); the captures do not count reads of the other group-3 records (record 59: image +0xA8E bits 6-7); pc_game `--jev-wrec 3:59` puts its live strength on the state line, and `routesearch.py beam` with `min_of('wd3_59') != 0` in `alive` (and a back-off that leaves a lineage failing the same slice twice) found the win from 22800 on (boss gone at 29596). |
| E4 | `card-lake-earned-mb-street3-out`, `-clozer-air-win`, `-clozer-guidance-flutter` | **Off the chain (m7-pcplay66).** Their child legs run on in one press run (`routesearch.py splice`), and the leg's own refill absorbs the life: the Junk Shop gauge (36 → 112), Roll's SUPPORT talk (51 → 80) and the Flutter talk (48 → 80). The entries stay in the manifest, unused by this chain. | [3](3-clozer.md), [4](4-maingate-ending.md) | — | Done. |
| E5 | `card-lake-earned-mb-clozer-boss`, `-clozer-console-area4` | **Retired for life (m7-pcplay67).** The boss is won with no hit (five dodges put in by a routesearch climb; 0x53 at 9055) and saved at 11824 at 80 of 80, the right chest at the same place. The console leg sidesteps area 9's kind-0x43 body and walks the rest by livewalk: area 4 at 8358, card at 8360, 80 of 80. The Continues give +0. Both are still join cards. | [3](3-clozer.md) | lane6 Clozer | Nothing for life. |
| E6 | `card-lake-earned-mb-boss-won`, `-key1`, `-clozer-area9`, `card-earned-cardon-chapter4-survey` | Join cards below life_max, with max 80. The Continue gives +64 (boss-won, life 16), +30 (key1), +40 (area9) and +34 (cardon chapter 4). Screened by a splice in pcplay66, the next leg holds no refill: area9 → key535 and key1 → key2 die; takeoff-survey → boat1-won diverges. **m7-pcplay70 retired machine-buster (+24) and takeoff (+32):** both legs visit the Uptown support car after their hits, and Data's Energy Charge in that visit, the rest shifted, keeps the end place (E8). takeoff-survey's Uptown walk passes the same spot in chapter 4, where the car is not there. **m7-pcplay71 retired cardon arrival (+38) and takeoff-survey (+32)** (E8): the arrival leg gets Data's Energy Charge at the stage-12 support car before the save, the special energy spent back to 12 and the old presses shifted +9548; the takeoff-survey leg walks the stage-8 road at z -150, clear of the four traffic cars, to the same door spot (presses shifted -506). Both children replay identically. Chapter 4 stays: the car heal works (46 → 80), but the way back cannot stand on the talk spot's x 656 (the walk grid gives 655 or 687); area9 and boss-won were not reached in the time box (`docs/hard-m7-pcplay71.md`). **m7-pcplay68 (kept in the m7-pcplay68merge master merge) retired key2 and key3 (+48 each)** to E8; key1 and the key cards' parents are farmhits'. | [1](1-forest-cardon.md), [2](2-lake.md), [3](3-clozer.md) | lane6 Lake/Clozer | A pickup or a talk before the save, or less damage in the leg. A run-through only helps where the next leg refills life. |
| E7 | `card-attack`, `card-attack-unforged-win`, `card-road-stage10` | Join cards on the uptown attack and the road: life 30 (checked at 68355, saved at 90028), 11 and 32. The Continue gives +50, +69 and +48 on the New Game max of 80. Run through (pcplay66), `card-attack-unforged-win`'s life 11 does not last to the City Hall heal: the leg's first hits kill (a game over at 42938). | [1](1-forest-cardon.md) | lane3 / lane6 (shared with the other chain) | As E6: life kept on the uptown attack. |
| E8 | the other 27 cards (`card-cityhall-unforged-heal`, life 80 after the City Hall heal (its end check is new in pcplay66), `card-earned-woods-license` and `card-earned-forest-604-survey` (m7-pcplay70, E1), `card-earned-cardon-arrival-survey` and `card-lake-earned-takeoff-survey` (m7-pcplay71), `card-lake-earned-boat1-won-survey`, `card-lake-earned-machine-buster` (m7-pcplay70), `-ruins`, `-key2` and `-key3` (m7-pcplay68), `-key2-home`, `-gate`, `-takeoff` (m7-pcplay70), `-clozer-area5`, `-clozer-key535`, `-clozer-generator`, `-clozer-active-flutter`, `-clozer-key534`, `-clozer-roof`, `-clozer-console`, `-clozer-air-first`, `-city-gauge`, `-subcity1`, `-street2`, `-street3`, `-maingate-entry`, `-maingate-door`) | Join cards at full life: the Continue adds no life, and no key is written. **m7-pcplay68:** `-key2` (saved at 11536) and `-key3` (11964) walk Lake area 1 live past the charging kind-61 records with no hit (32 of 80 before). Replayed on master's pcplay70 chain in m7-pcplay68merge: against master's key2 and key3 (11790, 11900) the state lines at the last pass differ only in `hp` (32 to 80), `pass` and `rand_calls` (8828/8811, 7171/7170), and the children key2-home and gate give byte-identical state logs from either card (docs/pc-playthrough.md). key2 keeps segroute71's presses to 8342 because they set saved flag 0x61A. | all | — | Nothing for life. The saves themselves go only by one press run across each. |

The rows cover the retired forge (E1) and the join cards (E2, E3 and E5 to E8). Of the 37 links, 7 are below life_max (E6's
four and E7's three) and 30 are at it (E8's 27, which include E2's door, and E5's two, plus E3's Uptown win since m7-uptown2).
m7-pcplay70 brought the forest card, the Machine Buster card and the takeoff card to full life; m7-pcplay68 (kept in the merge) key2
and key3; m7-pcplay71 the cardon arrival and takeoff-survey cards; m7-uptown2 the Uptown win.
Three joins are off the chain (E4). m7-pcplay67 retired E5's two joins for life.

## Stale press headers

These headers still name forged starts that later work replaced. The YAML is right; only the comments are old:
- `config/pc_play_seg_ch9_heal_subcity1.press` and `config/pc_play_seg_ch8_car_heal.press` name `seg_clozer_air_join_card`. That
  entry no longer exists; `seg_clozer_gen_boss_join_card` replaced it.
- `config/pc_play_seg_subcity_street2.press` and `config/pc_play_seg_subcity_key2room.press` name older forged starts
  (`seg_street1_card`, the Main Gate recipe).
- `config/pc_play_seg_heal_key1room.press` and `config/pc_play_seg_heal_street3.press` name the forged street joins that
  m7-segroute58 retired.
