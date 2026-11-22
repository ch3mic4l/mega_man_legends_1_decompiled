# P-S100: the Life Gauge and an Energy Canteen by the Main Gate's Zenny, to the Machine Buster (m7-segroute100)

m7-segroute99 reached the Machine Buster's door with Power Raiser Ω (attack 5) but no money left for the Life Gauge or the Energy
Canteen (life 96 of 96, no canteen), and lost phase 1 to two hits of 48. This task funds both from Zenny earned by inputs, keeps
every leg rooted at `card-lake-earned-mb-street3-out` (through segroute99's `card-lake-earned-mb-maingate-entry-blaster`), and
fights phase 1 again.

## Where the Zenny came from: the Main Gate's kind-67 foes

segroute99's area-1 guard run never picked up the guard's drop (its 250z came from a crate). The Main Gate's areas 9 to 3, before
area 1's key shutters, hold kind-67 foes (life 640): one in area 9, one in area 8, three in area 6, two in area 5, one in area 4 and two
in area 3. They drop Zenny and do not come back when the player walks 9 -> 8 -> 9; they do come back on a stage reload. Area 1's key
shutters are one-way (blocked from the far side at z 1329; CIRCLE does nothing there), and the door card's Continue loads straight
into the arena, so the shop is reached only from the near side of the shutters.

The leg (`config/pc_play_seg_lake_earned_mb_maingate_omega_gauge.press`, from the entry-blaster card, 20z):

| Pass | Where | Zenny | Life |
| --- | --- | --- | --- |
| 5000 | area 9, segroute99's door presses to here | 20 | 96 / 96 |
| 6840 | area 9's foe HUNTed live, then a walking leg over its drops (`kill`, below) | 1,270 | 56 |
| 7834 | area 8's foe the same way | 2,270 | 56 |
| 8006 | back in area 9 (see "area 8" below) | 2,270 | 56 |
| 15856 | the Junk Shop, by area 9's corridor, stage 18, stage 25, stage 5 and the Market | 2,270 | 56 |
| 16740 | Buy > Item > Life Gauge (1,000z; life 112 of 112), then Buy > Item > Energy Canteen (650z), out to the Market | 620 | 112 / 112, canteen 3 of 3 |
| 18840 | the Main Gate's entry (stage 26 area 9), the same walk back | 620 | 112 / 112, canteen 3 of 3 |

The card is saved at 18950 (`card-lake-earned-mb-maingate-omega-gauge`, `chain: copy`). The shop's Buy list after the gauge shows
the next Life Gauge at 3,000z; the canteen is "Used to restore Life Gauge -- Can be refilled at junk shop".

Then `config/pc_play_seg_lake_earned_mb_maingate_door_omega.press` (`card-lake-earned-mb-maingate-door-omega`) is segroute99's door
leg **with its presses unchanged**: the new card's Continue loads the same entry (stage 26 area 9, (-768, 20960)) with the same
rand calls, and the leg replays as before: area 1 at 7210, life 112 -> 104 (19940) -> 88 (22420), the guard's drop 620 -> 870z
(22970), area 2 at 23110, life 112 and 920z at 28910, the door's intro object (477, -817) at 29892. **Door card state line (29864):
stage 26, area 2, (477, -193, -817), life 112 of 112, canteen 3 of 3, 920z (`zenny_raw` 92), attack 5, energy 0, range 0.**

Route notes:
- Stage 25's ramp: the forward walk climbs a ramp at x -2849..-2289, z 1111..2852 (y -53 -> -705); the way back runs down the same
  line, and the fence beside it is crossed at x -3200..-3600 (z 1500 -> 2400) where its north side is at ground level.
- Stage 18's door corner needs the point (2015, -3580) before turning north, and each door's CIRCLE needs a `fine` approach (an
  overshoot of 170 units missed one).
- Area 9's corridor (z 14881..15327): the way back keeps to its north side (z 15290) and crosses to the north part at x 760..965; the
  corner at (-2144, 19105) is passed on the north line (-2370, 19780) -> (-1750, 19660), as the first walk found it.
- **Area 8 and area 9 after area 8's foe**: until pass 13080 the player is carried toward +x / -z whatever the d-pad says (the
  walker's presses and its detours change nothing; y bounces by about 200), which takes him out of area 8 to area 9 by itself at
  8006 and holds him at area 9's corridor until 13080. A control run (UP, L1, UP, DOWN, LEFT from 9232) moves exactly as the
  d-pad steers on the corridor's north side, so this is not the d-pad mapping. The area-8 legs were walked with the new `yawoff`
  (below) before that was clear; their presses are part of the leg as played. Not explained further; it costs about 5,000 passes.

## Phase 1

From `card-lake-earned-mb-maingate-door-omega` (life 112 of 112, canteen 3 of 3, attack 5 on the card), with decomp's m7-segroute97 setup
(`door3.press`, the Continue and the walk into the arena, live from 9666; segroute94's DODGE route; segroute97's score) and the
canteen heal on.

**The fights ran at attack 3, not 5 (correction, m7-segroute100fix).** The door card holds Power Raiser Ω (part0 6, part1 11:
attack 5), but the reused fight script's opening presses (`pass:5320` START through `pass:5660` TRIANGLE: the Buster Parts menu,
from segroute97's setup, which fitted decomp's card) swap part0 to 14 (Power Raiser β): `cont/probe.log` has attack 5 / part0 6 at
4940 and attack 3 / part0 14 / part1 11 at 5540. Every searched fight below, phase 1 and phase 2 (159 of the 163 probe logs under
`p1/` and `p2/`; the other four are the phase-2 card diagnostics of the last section, which reach the fight at no point), shows
`buster_attack=3 part0=14 part1=11` and no other loadout, e.g. `p1/wonfull` at 9600 and at the kill (19164) and `p2/cl1/r5/P31302_v08`
through phase 2. At attack 3 a shot takes 48 (kind 19: 9,328 -> 9,280 -> 9,232; kind 22: 9,136 -> 9,088 -> 9,040), so phase 1's
10,240 is 214 shots and phase 2's 16,384 is 342 (at attack 5, 64 a shot (segroute99): 160 and 256). No fight with Ω equipped in the
arena was played in this task.

**The canteen heals 48 and empties** (life 16 -> 64, canteen 3 -> 0), the same at heal.below 50 or 60 with 96
life (48 -> 96, canteen 3 -> 0): it is worth exactly one hit of 48. With the Life Gauge the player survives three hits
(112 -> 64 -> 16, heal -> 64 -> 16) and dies on the fourth; without it, two.

Searches (`tools/pc/routesearch.py`, the door-omega card's state as `build/pc/segroute100/cards/door-gauge.mcd`; score
`(100000 + 1000*hp if foe_dead(19) else 0) + 2*(10240 - foe_min(19)) + 10*hp`):

| Search | From | Best | Boss life at its lowest | Player |
| --- | --- | --- | --- | --- |
| sw2, grid in the arena | 9666 | v001 | 8,944 | dead 12346 |
| sw3, segroute99's cl1 parameters | 14004 (segroute99's seed press to there) | v000 | 3,808 | dead 17846 |
| sw4 / sw5, 32 random each | 14004 / 9666 | v004 / v014 | 3,856 / 8,416 | dead |
| cl4, 8 rounds from sw3/v000 | 14494 .. 17698 | r7/P17696 | 1,312 | life 16, held in the START menu (below) |
| fx1: cl4's best again with the fixed walker | 17696 | | 880 | dead 19058 |
| **cl5, 3 rounds from fx1** | 17698, 18394, 18736 | **r3/P18736_v01** | **0 at 19164** | **life 16** |

**Phase 1 is won** by `build/pc/segroute100/p1/cl5/r3/P18736_v01/script.txt` (the door card's Continue, the walk into the arena
and the fight, 4,599 lines; parameters hold 4, r 1487, evade.1 913, jy -500, heal.below 30). A replay of it from the card
(`p1/wonfull`) gives the same: life 112 -> 64 (9892) -> 16 (14792) -> 64 by the canteen (14942, canteen 3 -> 0) -> 16 (17796), the
boss (kind 19) at 0 at 19164, the player at life 16 in area 15. Three hits of 48; the fourth would have ended it.

**The searches before cl5 were held back by the walker.** A search branch starts a new walker at its branch pass; a branch after
the canteen had been used did not know it was empty, played the heal presses again at the next low life, and with an empty canteen
START opens a menu the presses do not close: the game stays paused, and the branch scores "alive at the cap with life 16" (cl4's
rounds 2 to 8). The state line the walker reads live has no `canteen` (jev_link.c appends the PC route facts to the log line only),
so the gate on it (67646a22e) needed the facts taken from the run's own probe log (620a61a2f). With both, cl4's best (boss 1,312
when it froze) fights on to 880, and cl5 wins in three rounds. sw3, sw4 and cl3 branched after the heal too; their figures are
lower bounds.

## Phase 2

After the kill comes a scene (areas 2 and 11) and phase 2 begins at 21286: a boss record of kind 22 with life 16,384 (a record of
kind 22 with life 0 is there from before 21280, so a search must start after it: one that started at 21280 scored a "win" at once).
**The player enters phase 2 with life 16 and an empty canteen: one hit of 48 ends it.** With no input the player dies at 21364.

Phase 2 is searched as decomp's m7-segroute97 did: the phase-1 win as the preamble from the door card, decomp's phase-2 DODGE leg
(`p2leg.json`, boss kind 22) live from 21290, score `(100000 + 1000*hp if foe_dead(22) else 0) + 2*(16384 - foe_min(22)) + 10*hp`.

| Search | From | Best | Boss life at its lowest | Player |
| --- | --- | --- | --- | --- |
| sw2, decomp's cl_p2b parameters (hold 6, r 1300, evade.6 1000, jy -500) | 21290 | v000 | 15,760 | dead 22724 (one hit) |
| cl1 round 1 | 22424 | r1/P22424_v04 | 13,840 | dead 25336 |
| cl1 round 2 | 24604 | r2/P24604_v04 | 11,968 | dead 29276 |
| cl1 round 3 | 27446 | r3/P27446_v00 | 9,760 | dead 30922 |
| cl1 round 4 | 29456 | r4/P29456_v01 | 8,560 | dead 32578 |
| **cl1 rounds 5 and 6** | 31302, 33120 | **r5/P31302_v08** | **7,984** | dead 33888 |

The climb (`--backs 100,300,600,1000 --random 12`) gained in every round and was stopped in round 6 at 01:07 for the checks: the
time box, not a dead end. Its best: boss 7,984 of 16,384 (51 % done), each round ending at the one hit of 16 or more.

**A card at phase 2's start is not usable.** A `--save-at pass:21280` card (pc_game saved the game there) continues into stage 26
area 11, the scene's area, with life 112 and canteen 0, not into the fight; the door presses' TRIANGLE there fires the homing shot,
whose entry lookup (Table_lookup_entry) misses and stores to its trap address 0x87654321. The PC stops (`ps1_to_host`, SIGABRT at pass
5668) and **Redux stops the same way** ("CPU exception: StoreAddressError from 0x8002fbcc", inside Table_lookup_entry) on the same card
and presses: the PS1's own fault on a save the game never makes, not a PC difference. Phase 2 is reached by the phase-1 presses
instead.

## Redux

Black box, `jev_play.py replay --backend redux --compare` against a PC replay of the same card and file, CPU CD timing:

| File | Result |
| --- | --- |
| `pc_play_seg_lake_earned_mb_maingate_omega_gauge.press` from `card-lake-earned-mb-maingate-entry-blaster` | Same to pass 13560: both HUNTs, their drops and life match (life 56 at 6336, stage 18 at 13428). DIFFERENT from 13566 (stage 18: x PC 520 vs Redux 508, z -1216 vs -1248), 848 of 3,163 state lines; Redux ends in stage 25 at (-6111, -510), life 54, at 18980, where the PC reaches the Main Gate's entry. A walking drift of 12 units, the class lane6 and segroute99 recorded for these streets. |

Note: `build/pc/segroute100/redux-gauge/` (local, gitignored).

## PC fixes

None needed: the one stop (phase 2's forged card, above) is the PS1's own fault, which Redux shows too. Tool changes, each with a
test in `tests/test_livewalk.py`:
- `tools/pc/livewalk.py`: a `kill` walking leg (the last HUNT kill's point plus an offset: the drops); a leg `yawoff` (an offset
  to the yaw a leg steers from); a DODGE leg's heal waits for a canteen (`canteen` 0 on the state line: no heal).
- `tools/pc/jev_pcrun.py` `run_pc(decide_log=True)` calls `decide(state, probe_log_path)`, and `livewalk.py walk` fills the PC route
  facts (`canteen`, `canteen_max`, `hp_max`, `zenny_raw`) the live FIFO line lacks from that pass's probe-log line
  (`livewalk.log_facts`), which jev_link.c writes and flushes before it sends the pass.

## Blocker and next lever

Phase 2 is not won. **Blocker: life.** Phase 1 is won with three of the four hits the player can take (112 life, one canteen of 48),
so phase 2 starts at life 16 with the canteen empty, and phase 2's 16,384 life is 342 shots at the attack 3 the fights actually ran
(48 a shot; the best climb left 7,984: 167 more shots) with no hit of 16 or more (decomp's phase-2 win, below, took one of 8).
Levers, in order:
1. **Keep Power Raiser Ω equipped.** Drop the Buster Parts menu presses (5320 to 5660) from the fight preamble, or fix them to leave
   part0 at 6, and check `buster_attack=5 part0=6` in the arena before searching. About a quarter fewer shots for both phases (phase 1 160,
   phase 2 256; 7,984 is 125 shots, not 167), so less time under fire for the same life. Not yet played: segroute102 does the fight.
2. **A refill.** The canteen is "Can be refilled at junk shop". The Main Gate's other kind-67 foes (areas 6, 5, 4, 3: eight more,
   segroute100 took only areas 9 and 8) drop Zenny; a refill or a second canteen before the door gives phase 2 a hit, and a
   second Life Gauge (3,000z) two.
3. **A phase-1 win with fewer hits.** The score pays 1,000 a life point at the kill; a climb from before 9892 (`--after 9666`)
   that dodges the first hit would leave 64 for phase 2.
4. More phase-2 climbing from the best above (decomp's m7-segroute97 cl_p2b won phase 2 from life 32, ending at 24).
