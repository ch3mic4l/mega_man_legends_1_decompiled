# The Woods boss's second phase by inputs: what works and what is missing (m7-pcplay46)

The boss is the st0a stage-10 record at 0x800C3B24 (handler byte f09 = `fm & 0xFF`). These are PC live runs from the earned road
card (`card-road-stage10`) with the Woods gauge prefix `config/pc_play_woods_boss_gauge.press` (to pass 10078, HP 64 of 80).
The flag 0x604 was **not** earned, and `card-woods-boss-604` stays as it is. Lane3's hit-class study (P-S63, `docs/playthrough/woods-hit-classes.md`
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
  and -425); a shot inside a part's span (y at or below top - 0x20) is marked by `func_80051F08`/`Contact_probe_floor` and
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
| Handler 1's homing missile (st0a `text_8010F1F0.c`, the `0x49000000` registration) | 0x49000010 | 16 | Radius 0xC0. About 100 a frame, steering at the player's feet (`func_8011092C`) with a weak turn. One missile per handler 1, about 96 passes after it starts. Chosen while the player is high (height gap >= 0x200). |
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

## What is missing

Life. 1536 needs 16..24 interrupts. The best rate seen is 224 damage in about 2,000 passes on the strip, while the missile takes 16
every 500..700 passes and the bombs take 10. The save arrives with 64 of 80, which lasts about 2,000..3,000 passes there. A win at
that rate needs roughly four to five times the life, or a dodge of the missile that holds every time while keeping the stance.
Where the game offers life: the Junk Shop's Life Gauges and the Energy Canteen (st04, shop item 0x24; see
[the Main Gate notes](4-maingate-ending.md)). Whether they are on sale and affordable before Cardon is not checked here.
