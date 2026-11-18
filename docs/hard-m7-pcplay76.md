# m7-pcplay76: E6's lake key1 retired (no hit, saved at life 80, the same end place)

The brief: key1 (+30, life 50, save 12620): evidence for the end-place question (item 1) and any approach pcplay75 did not try
that keeps the exact end place (-5831, -769, -15627), yaw 1084 (item 2). Both are done. `card-lake-earned-mb-key1` is now saved at
13000 at 80 of 80 on that end place (row 13 of the chain table, E6 → E8). The census (`forge_census.py --chain
seg_lake_earned_mb_maingate_through --life-max 80`) gives "38 entries; 0 forge." with row 13 at "80 (pass 12996) -> 80 (+0)";
2 joins stay below life_max (rows 2 and 18). Every run uses `--cd-timing cpu`. The scratch files are in `build/pc/p76/`
(gitignored).

## What the old leg does (from pcplay75 and this task's traces)
- The kind-26 items s0..s5 wake within about 550 units and go dormant beyond about 2048. s4 homes at about 10 units a pass.
- In the original, s3 lands on the player at 11218 (80 → 60, saved flag 0x61B) and s0 crashes beside him at the x -2015 wall
  at 11352 (flag 0x618, no hit). s4's contact (11816, 60 → 50, flag 0x61C) pushes him to the end place, where the chest is
  opened (msg 1 at 11978, the item's msg 16 at 12042-12348).
- The kind-61 record f6 starts near (-4096, -14641). It dashes across the room when the player passes x about -4000. It
  attacks (48 a hit) if he comes back within about 700 of where it stops, or once it wakes later (13100 in one run).
- Walls near the chest: the chest face x -5841 (z about -15543 to -15700), z -16351 and z -14881 at that x, and x -2015.
- Turning: an m-step L1/R1 tap from rest turns 12(m+1)+8m(m+1) yaw units after a lag of about 4 passes, so any multiple of 4
  is reachable. The walker's TURN with tol 0 overshoots, so `build/pc/p76/lw.py` adds a planned turn (PTURN) and a per-leg
  `msgwalk`.

## Item 1: the evidence card at the nearest wall pose
- `build/pc/p76/E1.press` (scratch). g3's no-hit start (`build/pc/p75/k1g3.press`), the walk to the chest face at
  (-5841, -15543), and the chest opened from (-5841, -15619), yaw 1040. Then s4 is shot with the buster during msg 16 (a
  HUNT with `R2+SQUARE`; the default `R2+TRIANGLE` spends sp). Then the wall sync: DOWN to z -16351, UP to -15647, and a
  face slide at yaw 2128 to -15627. The end is the nearest wall pose, (-5841, -769, -15627) yaw 1084, at 12472 with life 80.
  Card `build/pc/p76/E1-key1.mcd`, saved at 12480.
- Evidence: build/pc/p76/E1rep/probe.log passes 11000-12478: hits=0 hp@12478=80 zenny_raw@12478=28
- s0 is left alive in E1, so its saved flag 0x618 is clear. That is a route difference, not an end-place one; the table
  separates the two.

| What is compared | E1 (x -5841, s0 alive) against the committed card | K1, the new card (exact end place) against the committed card |
|---|---|---|
| Saved image (`build/pc/p75/classify.py`) | life 0x32 → 0x50; play time; seals; saved x low byte +0x1C0 0x39 → 0x2F (-5831 → -5841); map visit +0x16ED, +0x16FD; `Sce_flag` 0x618 1 → 0 | 119 bytes: life 0x32 → 0x50; play time (+0x31..+0x37, +0x105..+0x108, +0x180/+0x181); seals; map visit +0x16ED FF → C7, +0x16FD E3 → F8; `Sce_flag` equal |
| key2 from it: state lines (5769 to pass 11537) | 3300 differ | 0 differ |
| key2: first difference | 4939 (the Continue's first line): x -5831 → -5841 (the saved place), flag618 1 → 0 | none |
| key2: place | x differs 1568 lines (4939-8073), z 17 lines (8041-8073, by 2); x, y, z and yaw the same from 8075, after a wall stop at (-5121, -15839) | equal |
| key2: after the wall stop (8075-11537) | 1732 state lines still differ (and the end line): flag618 and rand_calls on all of them, shot records (`shots`) on 1730, item/enemy records (`recs`, f7's place) on 1031, `lk` on 43 | equal |
| key2: rand_calls | +2 from 5115 (the room load spawns one more kind-26 item, s0, since 0x618 is clear) | equal |
| key2: Zenny, life, loadout, chapter, every flag field | equal (28, 80), except flag618 | equal |
| key2: end | (-5290, -769, -6416) yaw 1048, area 2, life 80, rand_calls 8825 against 8823 | equal, rand_calls 8823 |
| key2's card (`classify.py`) | not made | play time, seals, map visit +0x16FD; life and `Sce_flag` equal |
| key2-home from key2's card (4701 lines to 9401) | not run | 0 differ |

What it says: ending 10 units off the end place costs no lasting position: key2's own walk stops at a wall at 8075, and from
there the player's place and yaw match on every line. The state lines do not all match: flag618, rand_calls and the shot and
record state still differ to the end (pass 11537: rand_calls 8825 against 8823), all following from the uncrashed s0. So the
saved flag of a kill is the lasting difference, so a re-rooted key1 must consume s0, s3 and s4
exactly as the original does. The new card does (`Sce_flag` equal, `rand_calls` equal in key2).

## Item 2: the exact end place (committed)
- `config/pc_play_seg_lake_earned_mb_key1.press` (new; the old file stays with the survey chain,
  `card-lake-earned-life-key1-survey`). It is g3's presses to 11282, then livewalk routes (`build/pc/p76/e3a.json` to 11470,
  `e3g.json` after it):
  1. 13 UP steps along x -2015 and a 16-step wait: s0 crashes at 11346 (flag 0x618 set, as the original's 11352) without a
     hit. s4 crashes at 11468 beside the player at (-4575, -15137), without a hit (flag 0x61C, as the original's contact). s3 is consumed as in g3.
     s1, s2 and s5 stay, as in the original.
  2. West along z -15420 with a dodge for kind 26 and kind-61 records, then to (-5780, -15600), so f6 stays asleep. It is
     still asleep at the save: (-4517, -15827).
  3. The wall sync: PTURN 2048, LEFT ×6 to the face x -5841, DOWN ×20 to z -16351, UP ×10 to -15647, PTURN 2128 and LEFT
     (the face slide) to -15627.
  4. A face slide at yaw 2180 (+32 in z). Then DOWN at yaw 2028 (moves 160) and UP at yaw 2072 (moves 128). Their z parts
     cancel and their x parts add +10, so he ends at (-5831, -15627). Then PTURN 1084.
  5. The original's chest presses (CIRCLE, the CROSS taps, CIRCLE; msg 1 at 12226, msg 16 at 12288-12592), then rest. The
     check is at 12996 and the card at 13000, at 80 of 80.
- The x grid (`build/pc/p76/x/`, from E1's end pose): a = 16, 24, 32 give x -5834, -5830, -5827 (with z 32 short; the first
  held move goes 160, the second 128). 20/24 against 24/20 and slide yaws 2176/2180/2184 give z -15628/-15627/-15626.
  2180 with DOWN 2028 and UP 2072 (and 2180 with 2024/2068) give exactly (-5831, -15627).
- Evidence: build/pc/p76/cc/K1rep/probe.log passes 10600-13001: hits=0 hp@13001=80 zenny_raw@13001=28 sp_energy@13001=24
- Evidence: build/pc/p75/k1orig/probe.log passes 10600-12622: hits=2 hp@12616=50 zenny_raw@12616=28
- The check facts pass on the release harness's own command (`build/pc/p76/genc.py`), and the card is the same from two runs.

## What did not work
- Luring s4 away instead of shooting it (e1a, e1b): 48-point hits from kind 61, and s4 re-woke at about 554 units.
- s0's crash after the chest (s0b, a walk back east): s1 is consumed too, and s2 hits.
- A buster HUNT on s0 at the start (s0a): s0 is killed, but s2 goes too and s1 hits.
- s0 grid (`build/pc/p76/g/`): stand points at x -2080 with waits of 0-30 steps (12 runs), and UP 4-16 steps with waits of
  0-60 (20 runs). Only k13 with a wait of 15 or 30 consumes s0 alone, and only 15 has no hit before s4.
- After s4's crash (e3a-e3f): the walker's own chest legs reached the chest late, or went back near f6, and f6 hit for 48. A
  fine target at (-5850, -15543) cannot be reached and stalled the walk. Opening the chest before the sync, as E1 does, put
  the chest at 11860, after f6 woke. Syncing first, then opening (e3g), works.

## Release check after the re-root (m7-pcplay76fix)
The state-identity rule needs a green release check at the tested tip. All entries on the farm (`make release-check
RELEASE_ARGS='--farm'`, job m125mig8 on big-box) at 4de609ca65efd915d59b457cf092f4cccaf0fd81 (the re-rooted key1, this task's
two doc fixes): **372/372 PASS**, `build/pc/release-check/farm-20ynrqm5/results.json` (no uncommitted files). It includes
`card-lake-earned-mb-key1`, `-key2`, `-key2-home` and the chained endings through to the title (`seg_ch9_chained_mb_ending`,
`seg_ch9_clozer_mb_ending`, `seg_heal_stage8_ending`). The commit that adds this section changes only this file; the task's
report cites the run at its own tip. An earlier farm run at the same revision (job lzfl2qal on newfarm) failed in setup (exit 2;
its logs went with its cleaned folder) and proves nothing either way.
