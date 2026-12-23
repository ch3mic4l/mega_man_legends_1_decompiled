# The targets of the 2.0 crosshair

The 2.0 crosshair (`docs/pc-port.md`, "2.0 aim") also stops at what the shot would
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
memory are put back.
The aim does not change: no lock, no pull, no other colour.
The copy belongs to the pass whose picture the mark is drawn on. The shot meets
the target its flight time later, so at a target that walks the mark shows
where the shot would meet it if it stood still. A copy counts only at the frame
top right after its pass.
`tools/pc/crosshair_foes.py` measures it with real shots; `--part K/N` runs an
independent part of the cases, `--survey` prints shots without a verdict,
`--routes` plays recorded routes to their end with and without the sight and
compares the RAM of every pass, `--sheet FILE` makes a picture of enemies that
walk through the line (game output, never committed), and
`--chain` / `--compare` hold the RAM of two revisions with the option off
against each other.
