# P-S102: the Machine Buster won at attack 5, to stage 27 and chapter 11 (m7-segroute102)

m7-segroute100 reached the Machine Buster's door with life 112 of 112, canteen 3 of 3 and Power Raiser Ω (attack 5)
(`card-lake-earned-mb-maingate-door-omega`). It won phase 1 at life 16 and did not win phase 2, and both fights ran at attack 3: the
reused fight preamble's Buster Parts menu presses swapped Ω for β. This task keeps Ω equipped and wins both phases.

New entry: `seg_lake_earned_mb_maingate_omega_mb_won` (`config/pc_play_seg_lake_earned_mb_maingate_omega_mb_won.press`, 14,150
presses, frames 49,400, from `card-lake-earned-mb-maingate-door-omega`; no card, no override, no forge of its own).

| Pass | State |
| --- | --- |
| 9666 | the arena (stage 26 area 15), life 112 of 112, canteen 3 of 3, attack 5, part0 6 (Ω), part1 11 |
| 9772 | phase 1's first hit: 112 -> 64 |
| 19336 | phase 1's second hit: 64 -> 16 |
| 19486 | the canteen: 16 -> 64, canteen 3 -> 0 |
| 20190 | the phase-1 boss (kind 19) at 0, life 64 |
| 22354 | phase 2: a kind-22 record with life 16,384 |
| 40300 | the kind-22 record at 0, life 56 |
| 40436 | the record leaves the lists (R2+SQUARE from 40302) |
| 49012 | stage 27 area 1, chapter 11, life 56 (scenes in areas 13, 12, 15, 13, 12, 14, 15, 16, 2, 16 and 2 before it) |

## Lever 0: Ω kept

The fight preamble is decomp's m7-segroute97 `door3.press` (the door card's Continue and the walk into the arena) without its
presses at pass 5320 to 5660 (START, DOWN, DOWN, CROSS, CROSS, CROSS, RIGHT, CROSS, TRIANGLE x4: the Buster Parts menu). With them
removed the arena opens at attack 5, part0 6, part1 11, and every probe line through both phases shows the same loadout. A shot takes
64 (phase 1's 10,240 is 160 shots, phase 2's 16,384 is 256).

## Phase 1 at life 64 (lever 2)

Searches with `tools/pc/routesearch.py` (the door-gauge card's state; segroute100's DODGE leg, boss kind 19):

| Search | Best | Boss life at its lowest | Player |
| --- | --- | --- | --- |
| sw1, 48 random from 9666 | v004 | 8,512 | dead |
| cl1, a 15-round climb from sw1 | r14 | 832 | dead at 17452 (all four hits: 112 -> 64 -> 16 -> canteen 64 -> 16 -> dead) |
| cl2, wider backs from cl1 | r2 | 640 | dead |
| **bm2, a beam (400-pass slices, k 24, width 4) alive only at life 64 or more and in play (`gmode` 3), no heal** | s18866/b0_02 | 1,088 at 19266 | life 64, canteen 3 |
| **fin1, 40 random from bm2's best at 19266, heal on** | v004 | **0 at 20190** | **life 64** (two hits: 112 -> 64 at 9772 in bm2's prefix, then one more, 64 -> 16 at 19336; the canteen 16 -> 64 at 19486) |

The climb can only branch before the hits of its own live segment, so a run that spent its life early stays that way; the beam, which
rejects every branch below 64, keeps the life for the end. Five of fin1's 40 won phase 1 (three at life 64, two at 16).

**A beam slice must not cut a heal.** The first beam (bm1, alive "life 64 or more") converged on frozen runs: a slice that ended
inside the canteen's START-menu presses left the menu open (`gmode` 4, `msg` 14), the next slice's walker did not know the heal was
under way, and the paused game counted as alive at life 64. bm2 adds `last('gmode', 0) == 3` to alive and turns the heal off;
the heal is used only in the continuous finishing sweep.

## Phase 2 at life 56 (lever 3)

Idle from the phase-1 win: the scene (areas 2 and 11) and phase 2 at 22354 (a kind-22 record with life 0 is there from 21812, so a
search from 22316 scored a false win at once). Standing still, one attack takes the player from 64 to 0 at 22428 and the next kills.

| Search | Best | Boss life at its lowest | Player |
| --- | --- | --- | --- |
| sw2, 40 random from 22358 | v015 | 9,984 | dead 29138 |
| **cl1, 10 rounds** (backs 100, 300, 600, 1000; 12 random each) | **r10/P39348_v05** (hold 6, r 931, evade.6 922, jy -500) | **0 at 40300** | **life 56** |

**The record at 0 is not the end of the fight.** At attack 5 phase 2's 16,384 is exactly 256 shots, so the last shot leaves the
record at 0, not below. The boss then goes on attacking (it moves and fires for 350 more passes) and kills the player whatever the
d-pad does (16 movement variants: all dead by 40904). Firing on (R2+SQUARE every 4 passes from 40302) hits it again and the record
leaves at 40436 (all eight R2+SQUARE and R2+TRIANGLE variants and one of the four SQUARE-only ones; one SQUARE-only run died,
and two left no state lines). Decomp's attack-3 win (segroute7) overshot to 0 and saw
flag `6C` about 80 passes later. livewalk's DODGE leg ends at life 0 (`live_records` skips a record at 0), so the after-kill presses
are a SEQ leg here.

## Lever 1 (a refill or more life): not needed, and not what it seemed

Not played. The canteen heals 48 once, and a refill between the phases is not possible (no shop after area 1's one-way shutters).
A second Life Gauge (3,000z, max 128) survives the same three 48-hits as 112 (128 + 48 = 176 and 112 + 48 = 160 are both under
four hits of 48), so it would only have helped against phase 2's smaller hits. Keeping Ω and the beam did the work instead.

## Redux

See the m7-segroute102 report (`jev_play.py replay --backend redux --compare` against the PC replay of the new file).
