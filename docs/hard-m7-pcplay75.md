# m7-pcplay75: E6's chapter 4 retired (no hit, saved at life 80); key1 not retired

The brief: finish pcplay74's two E6 joins (review finding 1), `card-earned-cardon-chapter4-survey` (+34, life 46, save 32635) and
`card-lake-earned-mb-key1` (+30, life 50, save 12620). Chapter 4 is retired: its card is saved at 80 of 80 (row 8 of the chain
table, E6 → E8). Key1 is not. The census (`forge_census.py --chain seg_lake_earned_mb_maingate_through --life-max 80`) gives
"38 entries; 0 forge." with row 8 at "80 (pass 30544) -> 80 (+0)", so 4 joins stay below life_max (rows 1, 2, 13, 18).
Every run uses `--cd-timing cpu`; the scratch files are in `build/pc/p75/` (gitignored).

## `card-earned-cardon-chapter4-survey`: retired (46 → 80)
- The new press file is three parts, all from the clean arrival card
  `build/pc/cards/release-run-1jkfqblf-card-earned-cardon-arrival-survey.mcd`:
  1. pcplay74's live first area-1 visit and the key-2 wall re-sync (`build/pc/p74/S4.press`, offsets -2812 and -2586).
     pcplay74fix's windows, orig 14728-23892 at -2812 and orig 24570-27068 at -2586, belong to two different pcplay74 captures:
     the first matches in `p74/S3f_16/probe.log` (4583 compared, 0 differ), the second in `p74/S4f/probe.log` (1250 compared,
     0 differ). In the committed replay (`p75/C6f/probe.log` against `p73/c4/probe.log`) the contiguous matching windows are
     **orig 14728-23642 at -2812** (4458 poses; 125 differ from 23644 through 23892, the last at 23892: (x, z, yaw)
     (-5097, -33, 2048) original, (-4955, -61, 2176) new) and **orig 24570-27062 at -2586** (new 21984-24476; 1247 poses;
     27064, 27066 and 27068 differ).
  2. A live walk of area 2's last visit from new 24992 (`build/pc/p75/c4q_F1.json`; preamble `c4pre24992.press`), with these steps:
     - West along z -8862 to the msg-1 spot (-7714, -8525). The examine there is a question, answered 0 (a SEQ leg with
       `"sel": 0`; the walker otherwise picks choice 1 and the f1 item never moves).
     - 410 passes of waiting, then east to the key-3 corner (-592, -9560), with dodges against kind 26.
     - Buster fire in place (R2+SQUARE) until the key item lands and msg 16 shows. A HUNT there killed items whose zenny drops
       were walked over (38 → 43), so fire in place replaced it.
     - The original's way back: a TURN to yaw 1024 and its UP+CROSS climb at x -2015.
     - A HUNT (aim 0, R2's lock) for the kind-26 items that wake at the climb (slots 8 and 9).
     - The walk west and north to (-4866, -6900), then a HUNT for slot 5 near (-5200, -8500), within 300.
     - The door: a TURN to 2048 and CIRCLE.
  3. The area-1 arrival at new 27310 is the original's 29398 (a door pose: (-4864, -385, -6016), yaw 2048). From there the
     original's presses follow, moved by -2088 (`build/pc/p75/splice.py`).
- Matched poses (`build/pc/p75/cmpstate.py`, the original's capture `build/pc/p73/c4/probe.log` against `C6f`): from orig 29398
  through 32634 (new 27310 through 30546), 1619 sampled poses compared, 0 differ. At orig 32634 the state lines differ only in
  `hp` (46 → 80) and `rand_calls` (623221 → 624420). The live part from 24992 to 27310 has no counterpart in the original's
  poses, since the kind-26 items' paths follow rand.
- Evidence: build/pc/p75/C6f/probe.log passes 10800-30544: hits=0 hp@30544=80 zenny_raw@30544=38 sp_energy@30544=5
- Evidence: build/pc/p73/c4/probe.log passes 10890-32634: hits=4 hp@32634=46 zenny_raw@32634=38 sp_energy@32634=5
- **The kind-26 kills are saved flags.** The first candidate (`C5final.press`, without the last two HUNTs, saved at 30293) had no
  hit, but its card lacked three `Sce_flag` bits the old card holds: 0x622, 0x625 and 0x626. Forced saves from the original
  presses (`gen.py`, at 14000, 24000, 27050, 27700, 28000, 28950 and 29500) show these bits set in the last area-2 visit, one per
  kind-26 item gone from the pool:
  - s9 (gone at orig 27070) → 0x626;
  - s5 (27710) and s11 (27858) → 0x622 and 0x628;
  - s7, s10, s12 and s8 (28006 to 28060) → 0x624, 0x625, 0x627 and 0x629;
  - the run without s5, s8 and s9 lacks exactly 0x622, 0x625 and 0x626, so s8 → 0x625.
  The final route kills the same seven (s10 before 24992; s7, s12, s11 at the corner; s8, s9, s5 on the way back) and no others.
  Killing s4 or s6 (some of the sweeps did) would set bits the old card does not have.
- State identity, the saved images (`build/pc/p75/classify.py` on `p75-c4old.mcd`, byte-identical to `1jkfqblf`'s card, against
  `p75-c6.mcd`): 126 bytes differ, every one of a kind the brief allows:
  - life +0x1CC (0x2E → 0x50);
  - the play time (+0x31, +0x35, +0x37, +0x105, +0x107, +0x108);
  - the frame counter +0x180/+0x181 (0x8F10 → 0x86E8, -2088, the save's shift);
  - the six seal seed words and 88 seal bytes;
  - five map-visit bytes, +0x164D, +0x1671, +0x1672, +0x1675 and +0x167D (inside the record +0x1280..+0x1C7F).
  `Sce_flag` (+0x380..+0x47F) is equal, and so are the load counter +0x1D2 (0x29 on both), the place, Zenny (38), the
  inventory, the weapon, sp (5) and the chapter (3, pending 4).
- Children: `card-lake-earned-takeoff-survey` (16,749 state lines to pass 33497) and `card-lake-earned-range-takeoff-survey`
  (21,302 to 42603) each replay with 0 differing state lines (not even `rand_calls`) from the old and the new card
  (`build/pc/p75/cc`).
- What did not work:
  - Sweeps of the wait before the walk east (W = 330 to 490) with HUNTs at the items' rest points: chaotic. One to five hits, or
    the climb missed (the approach landed at z -9230 instead of -9081), or extra kills.
  - Variants A to E5 (HUNTs after the climb, at (-4826, -9001) or near the door, with or without dodges): 0 to 2 hits, and they
    missed slot 5, killed s4 or s6, or took a 10-zenny drop.
- Evidence: build/pc/p75/c4q_F1/probe.log passes 24992-27408: hits=0 hp@27408=80 zenny_raw@27408=38

## `card-lake-earned-mb-key1` (+30, life 50): not retired
- The original leg (`build/pc/p75/k1orig`, from the ruins card): two hits.
  - 11218, 80 → 60: the kind-26 item s3 lands on the player at the x -2015 wall, (-2015, -14369).
  - 11816, 60 → 50: s4 hits him at (-5692, -15592) and pushes him to (-5750, -15607).
  - After 11612 the original presses no direction, only L1 turns. The end place (-5831, -769, -15627), yaw 1084, is where s4's
    knockback stops him, not a wall stop.
- Evidence: build/pc/p75/k1orig/probe.log passes 10600-12622: hits=2 hp@12616=50 zenny_raw@12616=28
- All hits avoided, then a closed-loop landing on the end place: not found.
  - Variant g3 (DOWN at 11198 instead of the original's presses) takes no hit through 11282. But (-2015, -15169) is not a wall:
    the player walks through it to the z -15839 wall, so there is no re-sync there.
  - (-5548, -15584) is only a jump landing, free in all four directions.
  - Walls found near the end: x -2015, x -5841 (the chest face at z -15584), z -15839, x -6060 and z about -14968.
  - Walking moves 32 units a pass along an axis and (32, 20) on a diagonal. From the z -15839 wall to z -15627 is 212 units,
    which a mix of the two can span arithmetically (six axis steps of 32 plus one diagonal 20), so the step sizes alone do not
    exclude a landing; the end x also lies 10 units from the -5841 face. What was run and failed to land on the full end pose
    (-5831, -769, -15627), yaw 1084: k1d (8 x LEFT 6, then DOWN and DOWN+LEFT taps), k1e_DOWN/UP/RIGHT (single-axis taps of
    4), k1f_d (UP+RIGHT/UP+LEFT/UP taps of 4-6), k1f_t (L1/R1 turns of 4-8) and k1g1-k1g4 (DOWN runs at 11198: g1 at
    (-1893, -15071) with hp 80 at 11250, g2 hit to 60 by 11218, g4 hit to 70 by 11220; `k1g*.out`). A mixed axis/diagonal approach from the z -15839 wall was not tried; it stays open.
- Evidence: build/pc/p75/k1g3/probe.log passes 11198-11282: hits=0 hp@11282=80
- A heal before the save, inventory equal: not found.
  - A kind-26 kill drops +8 (seen at 11268). Before the hits it is wasted at the cap, and after the last knockback the player
    cannot move without leaving the end place.
  - The canteen would change the inventory.
- Other runs:
  - k1a, k1b and k1c (dodges and HUNTs): one or two hits, stuck at the ledge.
  - k1d, k1e and k1f: geometry probes.
  - k1g1 to k1g4: variants at 11198.
- Evidence: build/pc/p75/k1c/probe.log passes 11150-11420: hits=2 hp@11420=58
- Left: a press search for a hit-free way to s4's knockback (taking its 10-point hit and healing 10 after it is the other way, if
  a pickup lies within reach of the end place), or a ruling that a key1 card saved at another spot in the same room may stand.
