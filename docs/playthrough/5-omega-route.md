# 5 The Omega route: New Game to the title, census (m7-segroute105)

The release chain from New Game to the title through lane3's Power Raiser Omega branch (m7-segroute99 .. m7-segroute104):
every link of `config/release_milestones.yaml` from `new_game` to the title, in order, with what it leans on. Built 2026-11-17 by
walking each entry's `start` back from the last leg, and by reading life and life_max (Player_work +0x6E / +0xB0, card image
+0x1CC / +0x1CE, `tools/pc/story_card.py` `LIFE`, `LIFE_MAX`) out of each generated card of the release check's local run
`run-qwmxm0q5` (2026-11-17 02:25-02:57, `build/pc/cards/release-run-qwmxm0q5-*.mcd`) and, for the Machine Buster win's card, of
m7-segroute104's `build/pc/segroute104/mbwon.mcd`. Each card's life agrees with the entry's last `hp` check before its save, where it has one (`card-cityhall-unforged-heal` has none).

How to read it:
- Every card here is `generate: true` (a save by `pc_game --save-at` at a pass the route picks, not at a save point), and every
  later card is `chain: copy`. That is the one non-input step each link has: the save itself.
- Continue sets life from life_max (`func_8003BE6C`), so a card saved below life_max is a **join** that refills the difference.
- No card in the chain has a forge key (`stage`, `entry`, `pos`, `car`, `chapter`, `set_flags`, `clear_flags`, `equipment`,
  `player_bytes`) or any override; that is what `tools/pc/release_check.py` would apply.
- Press-file headers: the Uptown to street-3 legs' headers still name inherited forges ("the Woods 0x604 forge", and
  `pc_play_seg_heal_key1room_out.press` names `seg_lake_takeoff_join_card`'s). The chain no longer passes through those cards:
  since the earned Woods card (`card-earned-forest-604-survey`) it carries no forge key. Those headers are stale text, not forges.

## The links

The chain as of m7-segroute105 (after the retirement below). Life figures: card images as above.

| # | Entry (card it saves) | Start | Card at | Life at the save / life_max | Join below life_max | Forge / override | Owner |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | `card-attack` | `new_game` | 90028 | 30 / 80 | yes, +50 | none | lane6 (m7-pcplay14) |
| 2 | `card-attack-unforged-win` | `card-attack` | 38201 | 11 / 80 | yes, +69 | none | lane3, earlier tasks (segroute52/65/67); outside this brief |
| 3 | `card-cityhall-unforged-heal` | `card-attack-unforged-win` | 53683 | 80 / 80 | no | none | lane6 (merged with its Clozer work) |
| 4 | `card-road-stage10` | `card-cityhall-unforged-heal` | 30352 | 32 / 80 | yes, +48 | none | lane6 (merged with its Clozer work) |
| 5 | `card-earned-woods-license` | `card-road-stage10` | 47516 | 33 / 80 | yes, +47 | none | lane3, earlier tasks (segroute52/65/67); outside this brief |
| 6 | `card-earned-forest-604-survey` | `card-earned-woods-license` | 6188 | 80 / 80 | no | none | lane3, earlier tasks (segroute52/65/67); outside this brief |
| 7 | `card-earned-cardon-arrival-survey` | `card-earned-forest-604-survey` | 25119 | 42 / 80 | yes, +38 | none | lane3, earlier tasks (segroute52/65/67); outside this brief |
| 8 | `card-earned-cardon-chapter4-survey` | `card-earned-cardon-arrival-survey` | 32635 | 46 / 80 | yes, +34 | none | lane3, earlier tasks (segroute52/65/67); outside this brief |
| 9 | `card-lake-earned-takeoff-survey` | `card-earned-cardon-chapter4-survey` | 34003 | 48 / 80 | yes, +32 | none | lane3, earlier tasks (segroute52/65/67); outside this brief |
| 10 | `card-lake-earned-boat1-won-survey` | `card-lake-earned-takeoff-survey` | 43811 | 80 / 80 | no | none | lane3, earlier tasks (segroute71); outside this brief |
| 11 | `card-lake-earned-machine-buster` | `card-lake-earned-boat1-won-survey` | 27698 | 56 / 80 | yes, +24 | none | farmhits (machine-buster..key3) |
| 12 | `card-lake-earned-mb-ruins` | `card-lake-earned-machine-buster` | 41698 | 80 / 80 | no | none | farmhits (machine-buster..key3) |
| 13 | `card-lake-earned-mb-key1` | `card-lake-earned-mb-ruins` | 12620 | 50 / 80 | yes, +30 | none | farmhits (machine-buster..key3) |
| 14 | `card-lake-earned-mb-key2` | `card-lake-earned-mb-key1` | 11790 | 32 / 80 | yes, +48 | none | farmhits (machine-buster..key3) |
| 15 | `card-lake-earned-mb-key2-home` | `card-lake-earned-mb-key2` | 9400 | 80 / 80 | no | none | farmhits (machine-buster..key3) |
| 16 | `card-lake-earned-mb-key3` | `card-lake-earned-mb-key2-home` | 11900 | 32 / 80 | yes, +48 | none | farmhits (machine-buster..key3) |
| 17 | `card-lake-earned-mb-gate` | `card-lake-earned-mb-key3` | 24114 | 80 / 80 | no | none | lane6 (m7-pcplay55-64, E6) |
| 18 | `card-lake-earned-mb-boss-won` | `card-lake-earned-mb-gate` | 15998 | 16 / 80 | yes, +64 | none | lane6 (m7-pcplay55-64, E6) |
| 19 | `card-lake-earned-mb-takeoff` | `card-lake-earned-mb-boss-won` | 40956 | 48 / 80 | yes, +32 | none | lane6 (m7-pcplay55-64, E6) |
| 20 | `card-lake-earned-mb-clozer-area5` | `card-lake-earned-mb-takeoff` | 26735 | 80 / 80 | no | none | lane6 (m7-pcplay55-64, E6) |
| 21 | `card-lake-earned-mb-clozer-area9` | `card-lake-earned-mb-clozer-area5` | 8279 | 40 / 80 | yes, +40 | none | lane6 (m7-pcplay55-64, E6) |
| 22 | `card-lake-earned-mb-clozer-key535` | `card-lake-earned-mb-clozer-area9` | 7872 | 80 / 80 | no | none | lane6 (m7-pcplay55-64, E6) |
| 23 | `card-lake-earned-mb-clozer-generator` | `card-lake-earned-mb-clozer-key535` | 7332 | 80 / 80 | no | none | lane6 (m7-pcplay55-64, E6) |
| 24 | `card-lake-earned-mb-clozer-guidance-flutter` | `card-lake-earned-mb-clozer-generator` | 14798 | 48 / 80 | yes, +32 | none | lane6 (m7-pcplay55-64, E6) |
| 25 | `card-lake-earned-mb-clozer-active-flutter` | `card-lake-earned-mb-clozer-guidance-flutter` | 7498 | 80 / 80 | no | none | lane6 (m7-pcplay55-64, E6) |
| 26 | `card-lake-earned-mb-clozer-key534` | `card-lake-earned-mb-clozer-active-flutter` | 9802 | 80 / 80 | no | none | lane6 (m7-pcplay55-64, E6) |
| 27 | `card-lake-earned-mb-clozer-roof` | `card-lake-earned-mb-clozer-key534` | 6476 | 80 / 80 | no | none | lane6 (m7-pcplay55-64, E6) |
| 28 | `card-lake-earned-mb-clozer-boss` | `card-lake-earned-mb-clozer-roof` | 11824 | 0 / 80 | yes, +80 | none | lane6 (m7-pcplay55-64, E6) |
| 29 | `card-lake-earned-mb-clozer-console-area4` | `card-lake-earned-mb-clozer-boss` | 7872 | 8 / 80 | yes, +72 | none | lane6 (m7-pcplay55-64, E6) |
| 30 | `card-lake-earned-mb-clozer-console` | `card-lake-earned-mb-clozer-console-area4` | 6534 | 80 / 80 | no | none | lane6 (m7-pcplay55-64, E6) |
| 31 | `card-lake-earned-mb-clozer-air-first` | `card-lake-earned-mb-clozer-console` | 23374 | 80 / 80 | no | none | lane6 (m7-pcplay55-64, E6) |
| 32 | `card-lake-earned-mb-clozer-air-win` | `card-lake-earned-mb-clozer-air-first` | 26002 | 51 / 80 | yes, +29 | none | lane6 (m7-pcplay55-64, E6) |
| 33 | `card-lake-earned-mb-city-gauge` | `card-lake-earned-mb-clozer-air-win` | 22700 | 96 / 96 | no | none | lane6 (m7-pcplay55-64, E6) |
| 34 | `card-lake-earned-mb-uptown-win` | `card-lake-earned-mb-city-gauge` | 26900 | 48 / 96 | yes, +48 | none | swfix (Uptown, E3 / sub-city 1) |
| 35 | `card-lake-earned-mb-subcity1` | `card-lake-earned-mb-uptown-win` | 13020 | 96 / 96 | no | none | swfix (Uptown, E3 / sub-city 1) |
| 36 | `card-lake-earned-mb-street2` | `card-lake-earned-mb-subcity1` | 27690 | 96 / 96 | no | none | lane6 (m7-pcplay55-64, E6) |
| 37 | `card-lake-earned-mb-street3` | `card-lake-earned-mb-street2` | 19210 | 96 / 96 | no | none | lane6 (m7-pcplay55-64, E6) |
| 38 | `card-lake-earned-mb-street3-out` | `card-lake-earned-mb-street3` | 30790 | 36 / 96 | yes, +60 | none | lane6 (m7-pcplay55-64, E6) |
| 39 | `card-lake-earned-mb-maingate-entry-blaster` | `card-lake-earned-mb-street3-out` | 14150 | 96 / 96 | no | none | lane3 (m7-segroute99); outside this brief |
| 40 | `card-lake-earned-mb-maingate-omega-gauge` | `card-lake-earned-mb-maingate-entry-blaster` | 18950 | 112 / 112 | no | none | lane3 (m7-segroute99/100); outside this brief |
| 41 | `card-lake-earned-mb-maingate-door-omega` | `card-lake-earned-mb-maingate-omega-gauge` | 29866 | 112 / 112 | no | none | lane3 (this brief) |
| 42 | `seg_lake_earned_mb_maingate_omega_through` | `card-lake-earned-mb-maingate-door-omega` | - | (no card: ends at the title, stage 1 at 72060; life 56 -> 112 by the game's own stage-27 load at 51330) | - | none | lane3 (this brief) |

`seg_lake_earned_mb_maingate_omega_mb_won` (m7-segroute102) stays in the manifest as the win's own milestone, with no card since
m7-segroute105; nothing Continues from it.

## Totals

| | Before m7-segroute105 | After |
| --- | --- | --- |
| Links (legs New Game -> title) | 43 (42 cards + the ending leg) | 42 (41 cards + the through leg) |
| Joins below life_max (Continue refills) | 21 | 20 |
| Forges (card forge keys) | 0 | 0 |
| Overrides (`stage`/`entry`/`pos`/`car`) | 0 | 0 |
| Non-input steps | the 42 saves at chosen passes | the 41 saves at chosen passes |

## The join retired here (m7-segroute105)

**Before:** `seg_lake_earned_mb_maingate_omega_mb_won` saved a card at 49390 (stage 27 area 1, chapter 11, life 56 of 112:
`build/pc/segroute104/mbwon.mcd`, image +0x1CC/+0x1CE); `seg_lake_earned_mb_maingate_omega_ending` Continued from it, and the Continue
set life 56 -> 112 (a join of +56).

**After:** one leg, `seg_lake_earned_mb_maingate_omega_through` (`config/pc_play_seg_lake_earned_mb_maingate_omega_through.press`,
14,168 presses, frames 72200), from the door-omega card to the title with no card between. Its first 14,150 presses and first five
checks are m7-segroute102's win leg, unchanged. The live run then idles in stage 27 area 1: the player does not move for presses
until the game loads stage 27 again at 51330 (a CD read). That load sets life 56 -> 112 with no input
(`build/pc/segroute105/try2/probe.log`, step 10: life 56 at pass 51320, 112 at 51330). m7-segroute104's 18 stage-27 presses follow,
moved by +46390 so that they start 460 passes after that load, as they started 460 passes after the Continue's (4940 -> 5400).
Figures (same log): Roll's message by 51820, her question by 51930, stage 30 at 52900, stage 21 at 66970, the title (stage 1, life 80)
at 72060. Life 112 from 51330 to the title, with no hit. The ending leg's press file is retired.

**First lever tried, and why it was not kept: the card moved after the load.** A card saved at 51500 holds life 112 of 112, and the
old ending leg passes all its checks from it. Its state line equals 49390's except life and `rand_calls` (and the CD counter), but
the card image also differs in two scene flags: 0x70 and 0x3C8, both set by the same 51330 load (cards saved at 50400 and 51200:
both clear, life 56; at 51332, 51340 and 51400: both set, life 112). The old route's Continue sets 0x70 too (a card saved by the old
ending leg at 5390: 0x70 set), but never 0x3C8 (clear at 5390, 6500 and 20700). A flag difference is not allowed for a re-rooted card
(state identity, user 2026-11-17), so the move was not committed; the one-run leg has no card to compare.

**State identity of the one-run leg** (no card is re-rooted; for the record; corrected in m7-segroute105fix). Every field of the
state line at pass 51340 against the old Continue's at pass 5100, with only these differing: the CD counter (33 / 12),
`rand_calls` (106918 / 0) and **`step` (2 / 0)**. `step` is `Game_work` byte 1 (`src/pc/game/jev_link.c`, the sub-step of the game
mode `gmode`, byte 0): the old Continue is still loading at 5100 (gmode 1 step 0 at 5000, gmode 2 step 1 at 5090, gmode 3 step 0
at 5100, step 1 at 5120, step 2 at 5140), while the through leg's refill load leaves step 2 from 51300 on. Every other field is
equal: place (-3648, -135), yaw 2048, chapter 11 / pending 11, 920z, attack 5, part0 6, part1 11, wsel 8, canteen 0 of 3, life
112 of 112 and all the flag columns. Later lines, aligned by the input shift (+46390): equal from 51530 / 5140 on except at the
loads, where the through leg runs 20 to 30 passes ahead (stage 30 at 52900 / 6540+46390, stage 21 at 66970 / 20600+46390, the
ending text at 70410, chapter 0 at 71970, the title at 72060 / 25700+46390), each time with the same settled state after the load;
the walk to Roll ends at the same point, (-3408, 441); the last lines (72300 / 25800) are equal except pass, CD and `rand_calls`
(the title: stage 1, life 80, chapter 0), with flag 0x3C8 set on the way, as the game sets it when the win is played on without a
save. Evidence: ignored `build/pc/segroute105/try2/probe.log` (the through leg) against `build/pc/segroute104/full/probe.log`
(the old ending leg), `S pass=` lines.

## Joins on other lanes' cards (for the orchestrator; not touched here)

Biggest deficit first. Levers as in the README's rows 4a and 5: a heal or pickup before the save, less damage (a routesearch climb),
or one press run across the save where the game itself refills or nothing needs the life.

| Card | Life / max | Deficit | Owner |
| --- | --- | --- | --- |
| `card-lake-earned-mb-clozer-boss` | 0 / 80 | 80 | lane6 (E6) |
| `card-lake-earned-mb-clozer-console-area4` | 8 / 80 | 72 | lane6 (E6) |
| `card-attack-unforged-win` | 11 / 80 | 69 | lane3, earlier tasks (segroute52); outside this brief |
| `card-lake-earned-mb-boss-won` | 16 / 80 | 64 | lane6 (E6) |
| `card-lake-earned-mb-street3-out` | 36 / 96 | 60 | lane6 (m7-pcplay63) |
| `card-attack` | 30 / 80 | 50 | lane6 (m7-pcplay14) |
| `card-road-stage10` | 32 / 80 | 48 | lane6 |
| `card-lake-earned-mb-key2` | 32 / 80 | 48 | farmhits (machine-buster..key3) |
| `card-lake-earned-mb-key3` | 32 / 80 | 48 | farmhits (machine-buster..key3) |
| `card-lake-earned-mb-uptown-win` | 48 / 96 | 48 | swfix (Uptown, E3) |
| `card-earned-woods-license` | 33 / 80 | 47 | lane3, earlier tasks; outside this brief |
| `card-lake-earned-mb-clozer-area9` | 40 / 80 | 40 | lane6 (E6) |
| `card-earned-cardon-arrival-survey` | 42 / 80 | 38 | lane3, earlier tasks (segroute65/67); outside this brief |
| `card-earned-cardon-chapter4-survey` | 46 / 80 | 34 | lane3, earlier tasks (segroute65/67); outside this brief |
| `card-lake-earned-takeoff-survey` | 48 / 80 | 32 | lane3, earlier tasks (segroute65/67); outside this brief |
| `card-lake-earned-mb-takeoff` | 48 / 80 | 32 | lane6 (E6) |
| `card-lake-earned-mb-clozer-guidance-flutter` | 48 / 80 | 32 | lane6 (E6) |
| `card-lake-earned-mb-key1` | 50 / 80 | 30 | farmhits (machine-buster..key3) |
| `card-lake-earned-mb-clozer-air-win` | 51 / 80 | 29 | lane6 (E6) |
| `card-lake-earned-machine-buster` | 56 / 80 | 24 | farmhits (machine-buster..key3) |

`card-lake-earned-mb-clozer-boss` is saved at life 0: its leg's last check (11820) reads hp 0, and the card's Continue gives 80.
