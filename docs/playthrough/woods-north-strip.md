# The Woods boss's second phase won by inputs (m7-pcplay46)

The boss is the st0a stage-10 record at 0x800C3B24 (handler byte f09 = `fm & 0xFF`). These are PC live runs from the earned road
card (`card-road-stage10`) with the Woods gauge prefix `config/pc_play_woods_boss_gauge.press` (to pass 10078, HP 64 of 80).
**The boss is won by inputs**: boss life 0 at pass 35140 with player HP 33, flag 0x604 at 35152 (st0a `func_8010E254` state 3), on
the state line as `flag604` (`route-woods_after_boss`, `card-woods-boss-won`; see "The win" below). Lane3's hit-class study (P-S63, `docs/playthrough/woods-hit-classes.md`
on branch lane3) is the base this page builds on.

## The mechanic: the hatch Servbot turned back

The "carrier" is a Servbot record in the pool at 0x8009F108 (type byte 32, f09 = 2) that stands in the boss's hatch at y about
-740, over the front hull part. It cycles states 1..6 and throws bombs. A buster hit (class 0x08000020, damage 32) while its f328
has mask 8 adds 32 to f332, which reaches byte 0x29 of its descriptor (30): `func_8010490C` sets f09 = 1 and turns it by 0x800.
It carries the bomb back in. The boss then loses 32 two or three times, 6..12 passes apart: one interrupt is worth 64 or 96 of
the boss's 1536. Seen live: interrupts at 11614 and about 12550 (1536 -> 1408); two in one handler-3 window at 12112..12136
(1536 -> 1312 by 12136).

## Where it can be hit from

- **Ground, front or side:** shots die on the hull parts. The table at boss +0x88 has three parts (bottoms 205; tops -769, -529
  and -425); a shot inside a part's span (y at or below top - 0x20) is marked by `Contact_test_object`/`Contact_probe_floor` and
  killed by `func_80043A8C` a frame later. The hatch Servbot sits on the -769 part, so no rising line from the ground reaches it.
- **Ground, behind:** at 1250..1500 behind the boss the R2 lock takes the hatch Servbot and pulls the pitch to -290..-330. The
  locked shot then stops on a rear part at y about -640 (shot +0x7C = 0x804). At 1900 there is no lock.
- **The south shelf (-769, x -6464..-5696, z <= 4101):** reached by inputs (ground -> -193 -> -385 -> -577 -> -769, a jump each
  step; arrival 10684, HP 64). A Servbot standing at its north edge (record 0x800A0008, life 448) takes the lock and the shots at z
  4030..4130, and in handler 3 the hatch faces away from the shelf.
- **The north strip (-769, x -9728..-6784, z 8704..9600): this one works.** It is reached at the same height by the band at z
  1536..2432 and the west column (x -10752..-9728): from the south shelf, waypoints (-6100, 2000), (-10200, 2000), (-10200, 8200),
  (-9200, 8300), (-9000, 8900), (-7100, 8850). Arrival 11188, HP 64. From (-7070..-7155, 8838..8884), when the boss is near its
  north orbit point (about (-6630, 7930)) in handler 3, R2 locks the hatch Servbot and R2+SQUARE every 6..12 passes interrupts it.

## What kills

| Source | Hit word | Damage | Notes |
| --- | --- | --- | --- |
| Handler 1's homing missile (st0a `shots_and_particles.c`, the `0x49000000` registration) | 0x49000010 | 16 | Radius 0xC0. About 100 a frame, steering at the player's feet (`func_8011092C`) with a weak turn. One missile per handler 1, about 96 passes after it starts. Chosen while the player is high (height gap >= 0x200). |
| The hatch Servbot's bombs | 0x1000000A | 10 | On the strip. |
| Boss body contact | 0x04000005 | 5 | |
| Handlers 2 / 11 (front cone) and 4 (heavy, e.g. 64 -> 16) | | | Ground only. |

The missile is not a lock target, and level fire at the boss during handler 1 does not stop it. A timed east-west sidestep (start
72..84 passes into handler 1, not jumping) dodges the first missile. On the strip's south half it walks off the edge, and from
the strip's middle (z 9150) the boss's path changes so that no interrupt happened.

## Approaches tried (end of each run)

| Run | Approach | Player HP | Boss life |
| --- | --- | --- | --- |
| d1..d6 | ground: evade, flee, hatch stance under R2 | best 36 at 14000 (d6), 22 (d3) | 1536 |
| s1, s2 | south shelf, fire at the hatch in handler 3 | 32 at 13000 | 1536 |
| s3..s5 | south shelf: clear the shelf Servbot (448 -> 288), east stance, lock fire | 0 | 1536 |
| b1..b3 | ground behind the boss (1250), with and without R2 fire | 48 / 59 / 55 at 14000 | 1536 |
| b5, b6 | ground behind, 1900 (no lock) and 1500 (locked, rear part) | 0 | 1536 |
| n1 | north strip (turn sign wrong) | 0 | 1536 |
| n2 | north strip, sidestep in handler 1 | 0 (by 14116) | 1408 |
| n3 | north strip, oscillating sidestep, refire 6 | 0 at 14080 | **1312** |
| n4, n5 | north strip, shoot the missile (lock / level fire) | 0 | 1536 / 1440 |
| f, g | north strip, timed sidesteps | 0 | 1536 |
| k | north strip, oscillating sidestep 500 / 250, aim 100, refire 6, level fire at the body | 0 at 15250 | 1184 |
| m | as k, sidestep 650 with the missile window 84..106 passes into handler 1 | 33 held 12214..22000 | 768 (20416) |
| win1 | m to 36000 | 0 at 26776 | 672 |
| q, r | win1 with the stance following the boss east (follow, fofs 300, sx -6900) from 22606 | 0 by 30328 | 480 best |
| beam1 | 4 variants a 3,000-pass round from 22606, the best kept (sidestep 550..700, dz 200..300, follow, refire 6 / 8) | 3 | 480 |
| beam2 | as beam1 with R2+SQUARE on the thrown records in handler 4, 4,000-pass rounds from 25594 | **33** | **0 at 35140** |

## The win

Two things were missing from win1: the stance follows the boss east once its orbit drifts to x about -5879 (the hatch line is lost
from (-7100, 8850)), and the bombs of handler 4 hit the player standing still (25414: 33 -> 13). With R2 held, the lock takes the
thrown records in handler 4 (target types 96..99), and R2+SQUARE every 6 passes destroys them: in the same window from 25594 HP
stays 33, where without it it falls to 3. A beam of four parameter variants per round (each round replayed from the best round's
end) then took the boss 576 -> 384 (25594..29578), 384 -> 96 (..33562) and 96 -> 0 (35140) with HP 33 throughout. The winning
variant of the last round: sidestep 650, dz 200, refire 6, no follow. The post-defeat scene follows as on the forged card: the
player at (-4736, -1, 7808) from 35200, the boss record gone, one message (36622..36706).

The run is `config/pc_play_woods_after_boss.press` (the gauge press to 10078, then the driver's presses). The driver was a scratch
script; its two decisions that are not a plain walk are in `tools/pc/doorroute.py`: `aim_turn` (with R2 held, RIGHT raises the yaw)
and `dodge_point` (the east-west sidestep on the strip).

## What is built on it

- `route-woods_after_boss` (36926) and `card-woods-boss-won` (saved at 36920 at the scene's spot, 13 Zenny, maximum HP 80; no
  forge) start from `card-road-stage10`.
- `route-woods_exit_license` (43716) is the same presses, then m7-pcplay27's presses after 8490 shifted by +28216: out of the pit,
  the Bonnes' scene, City Hall area 4, chapter 1 pending 2, HP 33. Ids and end places are kept; only HP differs (33, was 96).
- **m7-pcplay47: `card-woods-boss-604` is now retired** (with `card-attack-boss` and its recipes): the chain below needs the whole
  `uptown` loadout, not only maximum HP 96, so `card-forest-entrance` is re-placed onto this won chain with that loadout forged at its
  save (`docs/pc-playthrough.md`, "Retiring card-attack-boss"). m7-pcplay46's record, kept as history:
- **`card-woods-boss-604` was not retired (m7-pcplay46).** `card-forest-entrance` and the Cardon / Lake / Clozer chain on it (lane3's
  `card-cardon-chapter4`, `card-lake-chained-chapter7` and their 26 dependants) were built on its forged loadout, maximum HP 96. On
  the won chain the Forest entrance is reached the same way (doorroute walk with m7-pcplay28's route, the Forest at 46944, yaw 2136
  at (6144, -1, 24576) by 47210; a card saved at 47276), and a Continue there refills HP to 80, not 96. On that card:
  - `forest-chained-chapter3` (lane3's presses): the same state at 8400 and 18014 (x -2850, z -21279, yaw 2085, mode 11, chapter 2)
    except hp 80 (was 96).
  - `card-cardon-chapter4` (lane3's P-S46 chain): stage 12 by 20000 with HP 80, then HP 2 at 24000 and the title (stage 0) by 32000;
    its checks at 34876 (hp 16), 39760 and 47060 (hp 14) are not reached alive. The chain needs the 16 more HP of the forged loadout;
    the Junk Shop's Life Gauge (50 Zenny, stage 4, on this way) is out of reach with 13.

## On Redux

`config/pc_play_woods_after_boss.press` replayed on Redux from the same card to 14000 (step 20; 700 state lines each side): the
same up to 5100, then first different at 5120 (x -1938 on the PC, -1933 on Redux), in the gauge prefix's Continue walk from the
card's spot, before any of this task's presses. Redux then falls behind in the gauge fight (hp 76 at 7620 against 80) and is on
the title (stage 0) at 14000.
