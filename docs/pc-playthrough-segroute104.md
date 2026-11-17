# P-S104: chapter 11 to the title from the Machine Buster win (m7-segroute104)

Lane3's Power Raiser Ω branch, after `seg_lake_earned_mb_maingate_omega_mb_won` (m7-segroute102, `docs/pc-playthrough-segroute102.md`).
Chapter 11 is short: stage 27 area 1 (scene `48`), Roll's question, the ending (stage 30), the epilogue (stage 21) and the title
(`docs/playthrough/4-maingate-ending.md`, "Stage 27 in chapter 11"). No save point is reachable in it: Roll's first choice starts the
ending at once.

**Retired (m7-segroute105):** the card below and the `seg_lake_earned_mb_maingate_omega_ending` leg are replaced by one leg,
`seg_lake_earned_mb_maingate_omega_through`, from the door-omega card to the title with no card between (the game's own stage-27 load
at 51330 sets life 56 -> 112); see `docs/playthrough/5-omega-route.md`. This page stays as the record of the earlier shape.

## The card

`seg_lake_earned_mb_maingate_omega_mb_won` now saves a card at its own end (`card: generate, at 49390, chain: copy`): stage 27 area 1,
in scene `48`'s hand-over. The game has no save point there, so the card is the live state of that pass, saved by `pc_game --save-at`
like the door cards before it (no stage, entry or position override).

State line at 49390 (`build/pc/segroute104/idle/probe.log`, the leg's presses idle on to 60000; `build/pc/segroute104/gen.log`:
`saved BASLUS-00603-DASH00 on card 1 at pass=49390 ... result 0`): stage 27 area 1, (-3648, -1, -135), yaw 2048, life 56 of 112,
chapter 11 (pending 11), 920z (`zenny_raw` 92), attack 5 (part0 6, part1 11, part2 0), canteen 0 of 3, special-weapon energy 0.

## The leg

`config/pc_play_seg_lake_earned_mb_maingate_omega_ending.press` (24 presses; release entry `seg_lake_earned_mb_maingate_omega_ending`):
the card's Continue (segroute102's six title presses), then decomp's m7-segroute47 stage-27 presses from pass 5400 (UP+RIGHT, UP,
UP+RIGHT, R1, CIRCLE, eleven CROSS, two CIRCLE; the last at 5562).

| Pass | State (`build/pc/segroute104/full/probe.log`, step 10, unless named) |
| --- | --- |
| 4940 | stage 27 area 1 (the Continue), life 112 of 112 (the card holds 56), chapter 11, 920z, attack 5 |
| 5100 | in play (`gmode` 3) at (-3648, -135) |
| 5420 | in front of Roll at (-3408, 441) |
| 5428 / 5538 | her message / her question (`build/pc/segroute104/roll/probe.log`, step 2); `sel` 0, the first choice |
| 6540 | stage 30 (the ending), areas 3, 1, 2, 1, 5, 3 (6670 .. 10190) |
| 20600 | stage 21 (the epilogue) |
| 25610 | chapter 0 |
| 25700 | the title (stage 1), life 80 (the title's own) |

Without input the title's demo then loads stage 7 at 29910 (`build/pc/segroute104/end/probe.log`). Life is 112 from 4940 to 25610:
no hit is taken in chapter 11.

## State identity

The new leg starts from a card saved on this branch (not a re-rooted card). Against the win leg's end the Continue changes only life
(56 -> 112 at 4940); place, Zenny, weapon, parts, canteen and chapter are those of 49390.

## Redux

See the m7-segroute104 report (`jev_play.py replay --backend redux --compare` against `build/pc/segroute104/full/probe.log`).
