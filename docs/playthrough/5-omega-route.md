# 5 The Omega route: New Game to the title, census (m7-segroute105, updated in m7-segroute106)

The release chain from New Game to the title through lane3's Power Raiser Omega branch (m7-segroute99 .. m7-segroute104):
every link of `config/release_milestones.yaml` from `new_game` to the title, in order, with what it leans on. Built 2026-11-17 by
walking each entry's `start` back from the last leg, and by reading life and life_max (Player_work +0x6E / +0xB0, card image
+0x1CC / +0x1CE, `tools/pc/story_card.py` `LIFE`, `LIFE_MAX`) out of each generated card of the release check's local run
`run-qwmxm0q5` (m7-segroute105; m7-segroute106 reads the manifest checks instead, see "The links") (2026-11-17 02:25-02:57, `build/pc/cards/release-run-qwmxm0q5-*.mcd`) and, for the Machine Buster win's card, of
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

The chain on master as of m7-segroute106 (master merged into lane3 at `c7e82888a`, 2026-11-17 11:07). Life figures: each leg's
last `hp` check at or before its card's save pass (the pass is in the column), which the release check asserts on every run; the
release check of this task's final tip (results.json in its report) passes them all. life_max: 80 up to the Clozer air fights,
96 from the city gauge on, 112 from the Omega gauge on (`hp_max` checks of those legs; the earlier ones read from card images in
m7-segroute105). Most checks are 2 to 20 passes before the save; `card-lake-earned-mb-street3-out`'s is 290 passes before (30500 /
30790), as in m7-segroute105, where its card image held the same 36.

| # | Entry (card it saves) | Start | Card at | Life at the save / life_max | Join below life_max | Forge / override | Owner |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | `card-attack` | `new_game` | 90028 | 30 / 80 (check at 90026) | yes, +50 | none | lane6 (m7-pcplay14) |
| 2 | `card-attack-unforged-win` | `card-attack` | 38201 | 11 / 80 (check at 38200) | yes, +69 | none | lane3, earlier tasks (segroute52/65/67); outside this brief |
| 3 | `card-cityhall-unforged-heal` | `card-attack-unforged-win` | 53683 | 80 / 80 (check at 53682) | no | none | lane6 (merged with its Clozer work) |
| 4 | `card-road-stage10` | `card-cityhall-unforged-heal` | 30352 | 32 / 80 (check at 30346) | yes, +48 | none | lane6 (merged with its Clozer work) |
| 5 | `card-earned-woods-license` | `card-road-stage10` | 55524 | 80 / 80 (check at 55518) | no | none | lane6 (m7-pcplay70: heal at the support car, was 33) |
| 6 | `card-earned-forest-604-survey` | `card-earned-woods-license` | 6188 | 80 / 80 (check at 6184) | no | none | lane3, earlier tasks (segroute52/65/67); outside this brief |
| 7 | `card-earned-cardon-arrival-survey` | `card-earned-forest-604-survey` | 25119 | 42 / 80 (check at 25116) | yes, +38 | none | lane3, earlier tasks; 80 at the save in lane6 tip t47 (m7-pcplay71): pending t47 |
| 8 | `card-earned-cardon-chapter4-survey` | `card-earned-cardon-arrival-survey` | 32635 | 46 / 80 (check at 32632) | yes, +34 | none | lane3, earlier tasks (segroute52/65/67); outside this brief |
| 9 | `card-lake-earned-takeoff-survey` | `card-earned-cardon-chapter4-survey` | 34003 | 48 / 80 (check at 34000) | yes, +32 | none | lane3, earlier tasks; 80 at the save in lane6 tip t47 (m7-pcplay71): pending t47 |
| 10 | `card-lake-earned-boat1-won-survey` | `card-lake-earned-takeoff-survey` | 43811 | 80 / 80 (check at 43810) | no | none | lane3, earlier tasks (segroute71); outside this brief |
| 11 | `card-lake-earned-machine-buster` | `card-lake-earned-boat1-won-survey` | 28346 | 80 / 80 (check at 28344) | no | none | farmhits (m7-pcplay68, no hit; was 56) |
| 12 | `card-lake-earned-mb-ruins` | `card-lake-earned-machine-buster` | 41698 | 80 / 80 (check at 41690) | no | none | farmhits (machine-buster..key3) |
| 13 | `card-lake-earned-mb-key1` | `card-lake-earned-mb-ruins` | 12620 | 50 / 80 (check at 12616) | yes, +30 | none | farmhits (machine-buster..key3) |
| 14 | `card-lake-earned-mb-key2` | `card-lake-earned-mb-key1` | 11536 | 80 / 80 (check at 11534) | no | none | farmhits (m7-pcplay68, no hit; was 32) |
| 15 | `card-lake-earned-mb-key2-home` | `card-lake-earned-mb-key2` | 9400 | 80 / 80 (check at 9396) | no | none | farmhits (machine-buster..key3) |
| 16 | `card-lake-earned-mb-key3` | `card-lake-earned-mb-key2-home` | 11964 | 80 / 80 (check at 11960) | no | none | farmhits (m7-pcplay68, no hit; was 32) |
| 17 | `card-lake-earned-mb-gate` | `card-lake-earned-mb-key3` | 24114 | 80 / 80 (check at 24112) | no | none | lane6 (m7-pcplay55-64, E6) |
| 18 | `card-lake-earned-mb-boss-won` | `card-lake-earned-mb-gate` | 15998 | 16 / 80 (check at 15996) | yes, +64 | none | lane6 (m7-pcplay55-64, E6) |
| 19 | `card-lake-earned-mb-takeoff` | `card-lake-earned-mb-boss-won` | 41608 | 80 / 80 (check at 41602) | no | none | lane6 (m7-pcplay70: heal at the support car, was 48) |
| 20 | `card-lake-earned-mb-clozer-area5` | `card-lake-earned-mb-takeoff` | 26735 | 80 / 80 (check at 26732) | no | none | lane6 (m7-pcplay55-64, E6) |
| 21 | `card-lake-earned-mb-clozer-area9` | `card-lake-earned-mb-clozer-area5` | 8279 | 40 / 80 (check at 8276) | yes, +40 | none | lane6 (m7-pcplay55-64, E6) |
| 22 | `card-lake-earned-mb-clozer-key535` | `card-lake-earned-mb-clozer-area9` | 7872 | 80 / 80 (check at 7868) | no | none | lane6 (m7-pcplay55-64, E6) |
| 23 | `card-lake-earned-mb-clozer-generator` | `card-lake-earned-mb-clozer-key535` | 7332 | 80 / 80 (check at 7328) | no | none | lane6 (m7-pcplay55-64, E6) |
| 24 | `card-lake-earned-mb-clozer-active-flutter` | `card-lake-earned-mb-clozer-generator` | 17233 | 80 / 80 (check at 17230) | no | none | lane6 (m7-pcplay66: re-rooted on the generator card, guidance-flutter off the chain) |
| 25 | `card-lake-earned-mb-clozer-key534` | `card-lake-earned-mb-clozer-active-flutter` | 9802 | 80 / 80 (check at 9800) | no | none | lane6 (m7-pcplay55-64, E6) |
| 26 | `card-lake-earned-mb-clozer-roof` | `card-lake-earned-mb-clozer-key534` | 6476 | 80 / 80 (check at 6474) | no | none | lane6 (m7-pcplay55-64, E6) |
| 27 | `card-lake-earned-mb-clozer-boss` | `card-lake-earned-mb-clozer-roof` | 11824 | 80 / 80 (check at 11820) | no | none | lane6 (m7-pcplay67, no hit; was 0) |
| 28 | `card-lake-earned-mb-clozer-console-area4` | `card-lake-earned-mb-clozer-boss` | 8360 | 80 / 80 (check at 8358) | no | none | lane6 (m7-pcplay67, no hit; was 8) |
| 29 | `card-lake-earned-mb-clozer-console` | `card-lake-earned-mb-clozer-console-area4` | 6534 | 80 / 80 (check at 6530) | no | none | lane6 (m7-pcplay55-64, E6) |
| 30 | `card-lake-earned-mb-clozer-air-first` | `card-lake-earned-mb-clozer-console` | 23374 | 80 / 80 (check at 23372) | no | none | lane6 (m7-pcplay55-64, E6) |
| 31 | `card-lake-earned-mb-city-gauge` | `card-lake-earned-mb-clozer-air-first` | 43529 | 96 / 96 (check at 43526) | no | none | lane6 (m7-pcplay66: re-rooted on the air-first card, air-win off the chain) |
| 32 | `card-lake-earned-mb-uptown-win` | `card-lake-earned-mb-city-gauge` | 26900 | 48 / 96 (check at 26880) | yes, +48 | none | swfix (Uptown, E3 / sub-city 1) |
| 33 | `card-lake-earned-mb-subcity1` | `card-lake-earned-mb-uptown-win` | 13020 | 96 / 96 (check at 13000) | no | none | swfix (Uptown, E3 / sub-city 1) |
| 34 | `card-lake-earned-mb-street2` | `card-lake-earned-mb-subcity1` | 27690 | 96 / 96 (check at 27680) | no | none | lane6 (m7-pcplay55-64, E6) |
| 35 | `card-lake-earned-mb-street3` | `card-lake-earned-mb-street2` | 19210 | 96 / 96 (check at 19200) | no | none | lane6 (m7-pcplay55-64, E6) |
| 36 | `card-lake-earned-mb-street3-out` | `card-lake-earned-mb-street3` | 30790 | 36 / 96 (check at 30500) | yes, +60 | none | lane6 (m7-pcplay55-64, E6) |
| 37 | `card-lake-earned-mb-maingate-entry-blaster` | `card-lake-earned-mb-street3-out` | 14150 | 96 / 96 (check at 14140) | no | none | lane3 (m7-segroute99); outside this brief |
| 38 | `card-lake-earned-mb-maingate-omega-gauge` | `card-lake-earned-mb-maingate-entry-blaster` | 18950 | 112 / 112 (check at 18940) | no | none | lane3 (m7-segroute99/100); outside this brief |
| 39 | `card-lake-earned-mb-maingate-door-omega` | `card-lake-earned-mb-maingate-omega-gauge` | 29866 | 112 / 112 (check at 29864) | no | none | lane3 (m7-segroute105) |
| 40 | `seg_lake_earned_mb_maingate_omega_through` | `card-lake-earned-mb-maingate-door-omega` | - | (no card: ends at the title, stage 1 at 72060; life 56 -> 112 by the game's own stage-27 load at 51330) | - | none | lane3 (m7-segroute105) |

`seg_lake_earned_mb_maingate_omega_mb_won` (m7-segroute102) stays in the manifest as the win's own milestone, with no card since
m7-segroute105; nothing Continues from it.

## Totals

| | Before m7-segroute105 | After m7-segroute105 (its old base) | m7-segroute106 (master merged) | With lane6 tip t47 (pending) |
| --- | --- | --- | --- | --- |
| Links (legs New Game -> title) | 43 (42 cards + the ending leg) | 42 (41 cards + the through leg) | 40 (39 cards + the through leg) | 40 |
| Joins below life_max (Continue refills) | 21 | 20 | 11 | 9 |
| Forges (card forge keys) | 0 | 0 | 0 | 0 |
| Overrides (`stage`/`entry`/`pos`/`car`) | 0 | 0 | 0 | 0 |
| Non-input steps | the 42 saves at chosen passes | the 41 saves at chosen passes | the 39 saves at chosen passes | the 39 saves |

What master changed since m7-segroute105's base: two links off the chain by one-run splices (m7-pcplay66: guidance-flutter and
air-win), and nine joins retired: woods-license (+47), machine-buster (+24) and mb-takeoff (+32) by Data's heal at the support car
(m7-pcplay70); machine-buster, key2 (+48) and key3 (+48) with no hit (farmhits m7-pcplay68); clozer-boss (+80) and console-area4
(+72) with no hit (m7-pcplay67); and the two removed links' joins (guidance-flutter +32, air-win +29). Lane6's tip t47 (m7-pcplay71,
not on master yet) also brings cardon-arrival (+38) and takeoff-survey (+32) to life 80 at the save: "pending t47" above.

**`card-earned-woods-license` (m7-segroute106 item 2):** retired on master already, by lane6's m7-pcplay70 (`25c0ebf4d`: Data's
Energy Charge at the support car before the save, life 33 -> 80, the old presses shifted +8008, card at 55524, `hp: 80` at 55518).
m7-segroute106 adds no route of its own for it: a second re-root would only duplicate that one.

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

Ruled (orchestrator 11-17 11:10): the state-identity rule is about a re-rooted card whose children replay identically; the through
leg re-roots no card, so `step` 2 / 0 at 51340 (the old Continue's own load phase) and the 20-30 pass load-timing lead with equal
settled states and an equal last line are accepted.

## The joins left (for the orchestrator)

Biggest deficit first, on master's chain (m7-segroute106). Levers as in the README's rows 4a and 5: a heal or pickup before the
save, less damage (a routesearch climb), or one press run across the save where the game itself refills or nothing needs the life.
None is on lane3's Omega branch (links 37 to 40 are all at life_max), so m7-segroute106's item 3 had nothing to splice.

| Card | Life / max | Deficit | Owner |
| --- | --- | --- | --- |
| `card-attack-unforged-win` | 11 / 80 | 69 | lane3, earlier tasks (segroute52); open, not in m7-segroute106's brief |
| `card-lake-earned-mb-boss-won` | 16 / 80 | 64 | lane6 (E6) |
| `card-lake-earned-mb-street3-out` | 36 / 96 | 60 | lane6 (m7-pcplay63) |
| `card-attack` | 30 / 80 | 50 | lane6 (m7-pcplay14) |
| `card-road-stage10` | 32 / 80 | 48 | lane6 |
| `card-lake-earned-mb-uptown-win` | 48 / 96 | 48 | swfix (Uptown, E3) |
| `card-lake-earned-mb-clozer-area9` | 40 / 80 | 40 | lane6 (E6) |
| `card-earned-cardon-arrival-survey` | 42 / 80 | 38 | pending t47 (lane6 m7-pcplay71: 80) |
| `card-earned-cardon-chapter4-survey` | 46 / 80 | 34 | lane6 (m7-pcplay71/72 work) |
| `card-lake-earned-takeoff-survey` | 48 / 80 | 32 | pending t47 (lane6 m7-pcplay71: 80) |
| `card-lake-earned-mb-key1` | 50 / 80 | 30 | farmhits (machine-buster..key3) |
