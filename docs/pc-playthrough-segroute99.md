# P-S99: Power Raiser Ω by inputs on the earned chain, to the Machine Buster's door (m7-segroute99)

The lever named by m7-segroute97 for the Machine Buster fight was "the Blaster Unit (0x505, 3,400z at the Junk Shop; attack 4 with
0x50D)". On the Junk Shop's own screen (PC, `pc_game --dump-at`), 0x505 at 3,400z is **Power Raiser Ω** (ATK +3); "Blaster Unit Ω"
is 0x500 at 22,400z and "Blast Unit" is 0x508 at 960z. This file uses the screen's names.

## Where the zenny came from: the Junk Shop's Sell page

The chain reaches the Junk Shop (`card-lake-earned-mb-junkshop`'s leg, m7-pcplay64) with 3,180z and spends 1,650z there (Life Gauge
1,000z, Energy Canteen 650z). The shop's top menu is Buy / Sell / Refill canteen / Cancel. **Sell > Item**: "Doesn't look like you've
got anything to sell". **Sell > Parts** lists the four parts the chain owns:

| Part | Sells for | Note |
| --- | --- | --- |
| Sniper Unit (0x509) | 210z | equipped in slot 0 on the chain (`part0` 10): ENG +1, RNG +2 |
| Power Raiser α (0x50A) | 130z | equipped in slot 1 (`part1` 11): ATK +2 |
| Power Raiser (0x50D) | 50z | |
| Turbo Charger (0x50F) | 30z | |

The four sum to 420z, but they cannot pay for both Power Raiser Ω and the chain's other buys:
- At the shop: 3,180 + 420 = 3,600z. Ω (3,400) plus the canteen (650) needs 4,050z, plus the gauge 5,050z.
- At the door (2,980z on lane6's card, all buys made): selling all four gives exactly 3,400z, but Ω alone is then attack 3, today's
  value, and the shop is a walk back from the door. No zenny source on the way was found: the Ruins passage (stage 9 area 0, six
  kind-3 and nine kind-25 records) cost about 90 life in a live HUNT (`build/pc/segroute99/hunt2/`) and dropped nothing that was picked
  up.

So the leg sells **Sniper Unit and Turbo Charger (240z)**: 3,180 + 240 = 3,420z, buys **Power Raiser Ω (3,400z)**, 20z left, and keeps
both attack raisers. **Neither the Life Gauge nor the Energy Canteen is bought**: there is no money for either after Ω, so life is 96
of 96 and there is no canteen. Cost in passes: none; the menu presses fit the shop's existing window (cd:28+357..669, the leave
entry at cd:28+1273..1333 as before, DOWN twice because the menu has no "Refill canteen" line without a canteen).

At the Main Gate's entry, the START menu's Buster Parts page equips Ω in slot 0 (empty after the sale) beside Power Raiser α: **attack
5** (64 a shot, against 48 at attack 3; `docs/playthrough/4-maingate-ending.md`'s level table), energy 0, range 0. The equip is done
there, after the leg's last movement press, because the START menu loads from the CD (cd 28 -> 29 in the shop) and would move every
later `cd:N+K` press.

## The legs

| Entry (press file) | Start | End | Life | Zenny | Attack | Canteen |
| --- | --- | --- | --- | --- | --- | --- |
| `card-lake-earned-mb-maingate-entry-blaster` (`config/pc_play_seg_lake_earned_mb_maingate_entry_blaster.press`) | `card-lake-earned-mb-street3-out` | the Main Gate's entry, stage 26 area 9 (-768, 20960); card at 14150 | 96 / 96 | 20z | 5 | none |
| `card-lake-earned-mb-maingate-door-blaster` (`config/pc_play_seg_lake_earned_mb_maingate_door_blaster.press`) | `card-lake-earned-mb-maingate-entry-blaster` | the Machine Buster's door, stage 26 area 2 intro object (477, -817) at 29861; card at 29866 | 96 / 96 | 320z | 5 | none |

- The entry leg is m7-pcplay64's maingate-entry presses (as of master 1958262e8, from `card-lake-earned-mb-street3-out`) with only the
  shop's menu presses replaced and the equip appended. Lane6's m7-pcplay66 later re-rooted its own entry leg at `card-lake-earned-mb-street3`;
  this leg keeps the `street3-out` card, which is still `card-lake-earned-mb-junkshop`'s start.
- The door leg: m7-pcplay65's door presses unchanged to pass 19302 (area 1's key shutters). Lane6's area-1 guard fight does not carry
  over to this buster (range 0, energy 0): replayed unchanged, the player dies at 21546. Re-searched with pcplay65's own livewalk route
  (HUNT kind 0x57, dodging kind-1 shots) by `tools/pc/routesearch.py sweep` (16 random, then the best 3 to pass 24000): dodge r 749, hold
  12, side 0, jump 200, fire 1135, back 1000; the guard is gone at 21042 (lane6: 21360), area 2 at 23104 with life 72. Area 2: pcplay65's
  `cd:32+23..878` presses, then decomp's segroute84 `a2p6` route live (sweep, leg "*", 12 variants): dodge r 682, hold 12, side -1, jump
  150; life 72 -> 96 by the area's pickups.
- Area 1's guard gave 250z here (2 -> 27 raw) where lane6's run got 1,250z: fewer pickups were collected. Not needed by this route.
- Both legs: button timings only, no override, no damage cut, no new forge (`tools/routelint.py --entry`: 0 findings, `Inherited
  forges: none`).

## Phase 1 from the blaster door card

From `card-lake-earned-mb-maingate-door-blaster`'s card (life 96 of 96, attack 5, no canteen), with decomp's m7-segroute97 setup:
its `door3.press` (the Continue and the walk into the arena, live from pass 9666), segroute94's DODGE route
(`s47041_h4_r1300.json`) and segroute97's score, the canteen heal removed (`"heal": null`; there is no canteen). Not won.

| Search | Candidates | Best | Boss (kind 19) life at the end | Player |
| --- | --- | --- | --- | --- |
| sweep, hold 4/8 × r 900/1300 × evade.1 900/1600 | 8 | hold 4, r 900, evade.1 1600 | 9,424 of 10,240 | dead at 11166 (two hits of 48) |
| climb from it, backs 40/100/200, 8 random a branch (hold, r, evade.1, jy) | 192 in 7 rounds | r6/P14004_v02: hold 8, r 988, evade.1 1329, jy -300 | **4,768** | dead at 15496 |
| climb from that, backs 40..400, 10 random a branch | 41 in 1 round | no improvement | 4,768 | dead |

So this loadout deals 5,472 damage in about 5,800 passes and dies. Decomp's best (life 112 of 112 and the canteen, attack 3) reached 4,240
at its 32,000-pass cap with the player alive. Attack 5 gives 64 a shot against 48 (+33 %), but this card has 16 less life and no
canteen (3 × 48 healed), so two hits of 48 kill.

**Blocker and next lever.** The deficit is life, not damage. The money for Ω, the Life Gauge and the canteen together is 5,050z at the
shop against 3,180z + 420z of sales. Levers: (1) zenny before the shop (the chain's Main Gate earned 1,250z from area 1's guard and
200z in area 2 on lane6's run; a route that takes the Main Gate first and returns to the shop could fund Ω + the canteen: 3,180 + 240 +
1,450 = 4,870z ≥ 4,050z); (2) a canteen refill: the shop also refills a canteen ("Refill canteen" on its top menu), so a canteen bought
on a later visit is worth more; (3) climb on with the current card from the 4,768 run (`build/pc/segroute99/p1/cl1/`). No fight legs
are registered (phase 1 not won).

## Redux

Black box, `jev_play.py replay --backend redux --compare` against a PC replay of the same card and file, CPU CD timing:

| File | Result |
| --- | --- |
| `pc_play_seg_lake_earned_mb_maingate_entry_blaster.press` from `card-lake-earned-mb-street3-out` | DIFFERENT from pass 5106 (same to 5100): x PC 6912 vs Redux 6880, z 688 vs 708, in stage 8 just after the Continue and before any of this file's own presses; Redux ends in the Market. The same class lane6 recorded for its stage-8 legs (`docs/pc-playthrough.md`, the Machine Buster branch: "first difference at pass 5100 ... in stage 8 just after the Continue") and P-S90's `seg_ch9_clozer_mb_maingate_card` (5110). The shop, sales and equip are checked on the PC only. |
| `pc_play_seg_lake_earned_mb_maingate_door_blaster.press` from the entry-blaster card | Redux reaches the same end: stage 26 area 2, the door's intro object (477, -817), life 96, at pass 29896. 17 of 4,982 state lines differ, the first at 23460 (area 2: x PC 3951 vs Redux 3916, z -3385 vs -3398), a position drift that closes again. |

Evidence: `build/pc/segroute99/redux-entry/`, `build/pc/segroute99/redux-door/` (local, gitignored).

## PC fixes

None. No PC stop or wrong behaviour was seen.
