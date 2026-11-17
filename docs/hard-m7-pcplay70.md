# m7-pcplay70: E3 `card-lake-earned-mb-uptown-win` (+48) not retired

The brief's item 2 (at most 1.5 h). Both levers were tried on the Uptown boss leg of `card-lake-earned-mb-uptown-win`
(`config/pc_play_seg_lake_earned_mb_uptown_win.press`, from `card-lake-earned-mb-city-gauge`, life_max 96). Neither wins with no
hit or with one hit fewer. The join stays at life 48 of 96 (Continue +48).

## Baseline (the committed leg)
- One hit at 20712 (96 → 48). At 20700 the boss has 4904 left; it is gone at about 24781.
- The leg ends in stage 25 area 3 at (0, -1, 0), yaw 0. That place is set by the post-fight cutscene, so a detour after the fight
  cannot come back to it exactly. There is no heal in stage 25 after the fight. A Roll refill at stage 27 area 1 is in the next
  legs, not this one (not tried).

## What the fight's controls do (measured)
- In the fight a d-pad press keeps the yaw (the game's lock). RIGHT moves -x, LEFT moves (+x, -z) (camera-relative).
- The hit costs 4 rand calls (the run with the hit is at 32360 at 20740, a dodging run at 32356), so any dodge of that lob moves the
  boss's later choices: every run below diverges from the baseline after its dodge.

## Lever 1: pcplay67's dodge, then a live fighter
- k1, moves pressed from 20702 (RIGHT, UP+RIGHT, DOWN+RIGHT, RIGHT+CROSS jump): still hit at about 20712, and the runs die later.
- k2, RIGHT from 20686 (pcplay67's dodge): the first lob misses; hit at about 20760, dead by 22100 to 22800.
- k3, k4, LEFT and DOWN+LEFT to the knockback's end place (-671, 991) with yaw 694 (R1,10 turned +208): hit at about 20764 in
  every run, then dead.
- From pcplay67's climb tip `build/pc/p67/cu1/r5/P23046_v03` (no hit from the dodge until 23084, boss at 4176):
  - ORBIT and ORBIT with the new `lock` (livewalk, this task) from 23000, 12 candidates (far 1400 to 3000): the best (lock 0, far
    1900) takes the boss to 3496 and dies at 24624.
  - DODGE from 23000: the boss stays at 4176; every run dies at 23300 to 23532.

## Lever 2: ORBIT with a lock press between strafes
- From 19160 (before the first lob), 12 candidates (lock every 2 to 4 steps, far 1400 to 3000): every run dies by about 19750; the
  best leaves the boss at 7648.

## What is left
- A climb (`routesearch.py climb`) on the ORBIT+lock fighter from the cu1 tip, scored by the boss's life, with more steps than
  the 12 candidates here.
- Or accept E3 and spend the time on joins whose leg passes a support car after its hits (m7-pcplay70 retired three that way).
