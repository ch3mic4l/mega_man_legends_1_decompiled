# m7-pcplay74: E6's chapter 4 and key1 by a closed-loop walk (not retired)

The brief: retire two E6 joins, `card-earned-cardon-chapter4-survey` (+34, life 46, save 32635) and `card-lake-earned-mb-key1`
(+30, life 50, save 12620), by a closed-loop walk with `tools/pc/livewalk.py` (HUNT and dodges, re-synced to the open-loop
inputs at a pose check), as lane3's segroute107 did. Neither is retired; the manifest, the press files and the cards are unchanged.
The census is unchanged: `forge_census.py --chain card-lake-earned-mb-maingate-door --life-max 80`: "37 entries; 0 forge."
All runs start from the clean gate card `build/pc/cards/release-run-1jkfqblf-card-earned-cardon-arrival-survey.mcd` (chapter 4)
with `--cd-timing cpu`; the scratch files are in `build/pc/p74/` (gitignored).

## `card-earned-cardon-chapter4-survey` (+34, life 46)
- The original leg: four hits, 11044 and 11150 (16 each, a kind-55 record in area 1), 14290 (8, a kind-62 record) and 27870
  (10, the kind-26 hazard item on a jump landing near (-1511, -8916) in area 2), and one pickup (+16 at 27728). The pickup comes
  before the last hit, so with the first three avoided it is wasted at the cap (80) and the last hit leaves 70: **all four have to
  be avoided** (pcplay73's note "the first three give 40, so the last is optional" forgot the cap).
- Evidence: build/pc/p73/c4/probe.log passes 10890-32634: hits=4 hp@32634=46 zenny_raw@32634=38 sp_energy@32634=5
- Area 1, first visit, solved: a livewalk leg from 10890 (`build/pc/p74/r15_48.json`) kills the kind-55 record with mines
  (HUNT, dodge rec 55), walks south first (the kill drops zenny near (-4130, -2173); walking through it changes Zenny), takes the
  ledge jump by a TURN to yaw 1077 and a fixed UP / UP+CROSS sequence, and lays four mines by the door at (-4824, -5567) (sp 12 →
  8; mines cap at 4 alive and buster shots don't detonate them). The live part ends at the area-2 arrival at
  11742 (the original's 14554, delta -2812); the original's inputs after 14488 follow, shifted by -2812, with three more mines
  between 11830 and 11870 (sp 8 → 5, as in the original; TRIANGLE only, since R2 turns the player) turned away from the path by
  R1 / L1 (yaw back to exactly 0).
  `build/pc/p74/S3_16.press` (capture `S3f_16`, offset -2812) matches the original's sampled poses (stage, area, x, z, yaw)
  contiguously from orig 14728 through orig 23892 only (corrected in m7-pcplay74fix, review finding 3): 64 sampled poses between
  orig 14554 and 23894 differ, among them the area-2 arrival (Z -6272 in the original, -6208 in the candidate) and orig 23894
  (original (-5097, -33) yaw 2048, candidate (-5129, -39) yaw 1920). The no-hit result stands: 0 hits, Zenny 38, sp 5.
- Evidence: build/pc/p74/S3f_16/probe.log passes 10890-21080: hits=0 hp@21080=80 zenny_raw@21080=38 sp_energy@21080=5
- The first blocker: area 1, fourth visit (orig 22910, new 20098). A kind-62 record spawned by the kind-30 spawner s4 (-4267, -385,
  -322) next to the key-2 spot comes down on the player during the key-2 message (msg 16, which auto-walks him north to the corner
  (-5097, -33), yaw 2048) and pushes him to (-5238, -61), yaw 1920; the open-loop rest goes astray from there. In the original no
  kind-62 record exists in that visit at all; the visible spawner state (s3, s4, s5) is the same in both runs at the visit's
  start and at the stand (-5088, -1093), so the difference is internal (timer or rand_calls, after the changed first visit).
- Tried (the first four don't get past the message on the exact pose; the wall re-sync after it does):
  - Delays at the visit's standing gap (the inputs after new 20435 shifted by K = ±40..160): negative K goes astray on the walk
    at x -9472 (orig 23300); positive K is still pushed at orig 23894 (the record tracks the player).
  - Buster bursts (R2+SQUARE, 6 or 12) at the stand: no lock at that range, and the shots fly straight on, wide of it.
  - Killing it live at the stand (HUNT kind 62 with spot (-5088, -1093), fire 1200, R2's lock lifts the shot): it dies at 20886,
    the jump is taken and the message starts on the original's line (x -5096) at 20966, but s4 has a new one out within about 80
    passes, which pushes him during the message to (-4955, -61), yaw 2176.
  - Evidence: build/pc/p74/v7_1200/probe.log passes 20830-21236: hits=0 hp@21236=80 zenny_raw@21236=38
  - Four such hunts in a row (waits 60 or 120 passes): s4 keeps spawning while the player stands there (two and three kills), and
    a periodic hit (about every 270 passes) starts: three hits, life 56.
  - Evidence: build/pc/p74/v8_60/probe.log passes 20830-22000: hits=3 hp@22000=56 zenny_raw@22000=38
  - A re-sync after the message works (`build/pc/p74/v11_13.json`, from 21210 on the run above): HUNT kills the second record
    (21258), a walk to (-5000, -120) and a TURN to 2048, UP into the wall (z -33 is a wall stop), a LEFT 4 tap (exactly -160
    in x: 64 + 64 + 32), an UP+LEFT 4 tap (-78 or -79), then 13 UP 4 presses, which slide x by +1 about every 4 passes along
    the wall: (-5097, -385, -33) exactly. Yaw is 2054, not 2048 (an L1 / R1 4 turns 40); the next presses are camera-relative.
  - Evidence: build/pc/p74/v11_13/probe.log passes 21210-21416: hits=0 hp@21416=80 x@21416=-5097 z@21416=-33 yaw@21416=2054
  - The original's inputs after 24000 spliced on at 21418 (`build/pc/p74/S4.press`, delta -2586): the first walk differs by a
    few units, but the sampled poses match from the area-2 arrival (orig 24570) through orig 27068 (new 24482), 0 hits.
    There the original is knocked +x by a kind-26 item (stun 1, no damage, (-1475, -9102) to (-872, -9058)) and walks back; in
    mine the kind-26 items are elsewhere (their paths follow rand), nothing knocks him, and the same UP+CROSS presses jump him
    the other way. Three hits follow (life 52 at new 30050).
  - Evidence: build/pc/p74/S4f/probe.log passes 21000-24484: hits=0 hp@24484=80 zenny_raw@24484=38
  - Evidence: build/pc/p74/S4f/probe.log passes 21000-30050: hits=3 hp@30050=52
  - The rest of that area-2 visit in the original: west along z -9100 with jumps to the msg-1 spot (-7714, -8545) (27522 to
    27568), the +16 pickup at 27728, back east to the key-3 corner (-553, -9527) at 28000, where it fires R2+SQUARE with
    jump-shots (R2+CROSS+SQUARE) until the moving kind-26 items are gone; the key-3 message (msg 16) comes at 28774 and the
    area-1 arrival (29398) is a door pose. Walking from the split straight to the corner and copying that fire pattern takes a
    20-point hit on the way and brings no message in 1,000 passes.
  - Evidence: build/pc/p74/a3/probe.log passes 24476-25530: hits=1 hp@25530=60
  - In the first visit the original also destroys the kind-28 nest s0 (-2816, -3096) (life 1 → -31 at 12124, one locked buster
    shot rising from (-3064, -3018)); mine leaves it. Plain and jump shots from there pass below or beside it (shot y -267 at
    best, the nest at -360 and up), so its kill could not be copied; it comes back on the next visit in both runs anyway.
- Left: with the fourth visit solved as above, area 2's last visit from orig 27068 is a live walk through the moving kind-26
  items: west with the original's jumps to the msg-1 spot, back to the key-3 corner, the fight there until the key-3 message,
  and a re-sync at the area-1 arrival door (orig 29398). Then the 27870 hit is gone with it, and the card and its children
  (takeoff-survey and on) would be re-rooted and checked.

## `card-lake-earned-mb-key1` (+30, life 50)
- Not attempted in this time box (chapter 4 took it). pcplay72's notes stand (`docs/hard/hard-m7-pcplay72.md`): the last hit's
  knockback is what carries the player to the end place, so a retirement needs all three hits avoided and a closed-loop walk that
  lands exactly on (-5831, -15627), yaw 1084, which is not a wall stop, or a heal of 10 or more before the save.
