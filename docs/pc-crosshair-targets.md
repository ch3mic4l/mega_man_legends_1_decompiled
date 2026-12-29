# The targets of the 2.0 crosshair

The 2.0 crosshair (`docs/pc-port/clock-and-pad.md`, "2.0 aim") also stops at what the shot would
hit (`src/pc/features/aim/targets.c`). The game holds that in two lists that live for one pass and are
empty again at frame top: the solid objects of `Contact_run_queue` and the hit
spheres of `Nearobj_collide_pairs`. Two hooks in `Game_step_frame`
(`solids_queued`, `spheres_queued`) copy them right before they are used, into
host memory. At each step of the flight the shot's own spheres (weapon by
weapon the radius its launch routine registers) go through the game's pair
walk with its class masks, and its box through the game's own object test on a
record in the scratchpad, which is restored. A sphere whose value would not end
the shot (no bit in the top byte) lets the sight through, as it does the shot.
Weapons 1 and 8 steer by themselves, without any lock-on, to the enemy nearest
to the middle column of the picture (`Nearobj_pick_screen_centre`,
`Projectile_step_homing`, `Shl08_update_homing_shot`). The sight makes the
same choice from the copied spheres and bends its path as the shot's, so the mark
lies where the bent shot ends. `Math_steer_direction`'s work objects in game
memory are put back. A steering shot that comes down on an object's top reads that
object's address as the target's z in its next step, and the pass then empties the
word, so leaving the top does not end it; the sight does both.
The aim does not change: no lock, no pull, no other colour.
The copy belongs to the pass whose picture the mark is drawn on. The shot meets
the target its flight time later, so at a target that walks the mark shows
where the shot would meet it if it stood still. A copy counts only at the frame
top right after its pass.

## The check
`tools/pc/crosshair_foes.py` measures it with real shots. It shares no code with
`targets.c`: it follows the pair walk from the game's own table of every pass
(merge bits, `8 >> merge` weights, signed division), holds that walk against the
mark the game left on each shot, and lets the game's own routines fly the shot at the target
as it stood at the launch; that flight must equal the real one while the target stands.
Every row belongs to one launch, and the launches are counted against the weapon
charge the game keeps.

The replay's probe ends each pass with a `ROWS` row: how many rows of each name it wrote since the last one, and their
fields. A log is refused when a row is missing, doubled, not of its form or of an unknown name, or when a stream's
passes go backwards; the order inside one pass is the game's and free. The only other lines a log may hold are the game's
own (`pc_game: ...` and its title line): anything else is a piece of a torn row and refused. Where another stream says which rows there must
be, the message names the shot, slot and pass: every step of a shot that steers has one `AIMS` row, `1 x y z` with a
home and `0` without. A kept log without `ROWS` is of an older probe and a GAP. With `OLD` set by hand such a log is
judged by what its rows prove of each other; weapons 1 and 8 are refused even then, for their steps without a home left no row.

- `--weapons N,...` takes only the cases of these weapons.
- `--part K/N` runs an independent part of the cases; `--random SEED` turns the look at random.
- `--keep DIR` keeps the logs, `--judge DIR` judges kept logs again without the game.
- `--tops` puts the stage's own object under steering shots at several heights, with and without the two rules of a top in the sight.
- `--survey` prints shots without a verdict.
- `--routes` plays recorded routes with and without the sight and compares the RAM of every pass.
- `--sheet FILE` makes a picture of enemies that walk through the line (game output, never committed).
- `--chain` / `--compare` hold the RAM of two revisions with the option off against each other.

## Measured (2026-12-24)
Distance in PS1 pixels from the mark to where the real shot ended (at an enemy that
walked during the flight: to where that flight meets it as it stood at the launch;
weapons 2 and 8: the launch without its random turn). The limit is 4, the walls' own.

| Target | Weapons | Largest |
| --- | --- | --- |
| entry object of stage 14 | 1, 2, 10 | 0.8 |
| other solid objects (stages 20, 29) | 1, 2, 10 | 1.4 |
| standing enemy of the first ruin | 2, 8, 10 | 1.4 |
| small enemies that cross (stages 19, 29) | 1, 2, 10 | 1.4 |
| boss of the first ruin | 1, 2, 8, 10 | 1.4 |
| breakable object (stage 13) | 2, 10 | 0.9 |
| enemy behind a wall, mark on the wall | 1, 2 | 1.3 |
| enemy beside the line, mark on the wall | 2, 10 | 1.4 |

At an enemy that walks, the real end was up to 40 pixels from the mark in these cases
(92 in the random runs): the mark does not lead the target.

Limits: weapon 5's mark is its first bounce. A target does not stop weapon 13,
whose beam goes on to the wall. Weapon 9 has no mark, at walls neither.
When enemies cross a standing aim the mark goes near and then far again; it stayed
near for 2 to 59 passes in stage 19.
