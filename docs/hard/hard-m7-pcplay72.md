# m7-pcplay72: E6 joins not retired

The brief: retire E6's join cards (area9, cardon chapter 4, key1, boss-won, in that order) and E7's three. m7-pcplay72 retired
area9 (+40; `docs/playthrough/3-clozer.md`, P-72). The orchestrator moved E7 (`card-attack`, `card-attack-unforged-win`,
`card-road-stage10`) to lane3 during the task: no E7 file was changed here (the census probes are in `build/pc/p72/att`, `rs10`,
`rs10f`). These three stay:

## `card-earned-cardon-chapter4-survey` (+34, life 46): works, held on a state field
- The way back to x 656 that P-71 lacked: from the c4i preamble cut at 42500, `pass:42520 DOWN+RIGHT,1`, `pass:42530 LEFT,1`
  and `pass:42540 UP,41` (a 1-pass diagonal blend moves the 32-unit grid) stand at (656, -481, 2848) at 42581. Then L1 taps
  (`pass:42590 L1,2`, `42596 L1,1`, `42600 L1,1`) turn to yaw 3052, `pass:42610 CIRCLE,4` talks, and the old presses from 30426
  on follow, shifted by +12208. Save at 44843 (frames 44844, last check 44840 at life 80).
- Evidence: build/pc/p72/ev/ch4/probe.log passes 1-44844: hits=4 hp@44843=80 zenny_raw@44843=38
- The state line at the save against the old one (pass 32635): only life (46 → 80), `rand_calls` and `cd` differ.
- **Held:** the card's Continue/load counter +0x1D2 (GW+0x62) goes 0x28 (the arrival card, the same in runs `1jkfqblf`,
  `xk25822d` and `l6tpmdz4`) → 0x2B on the new card, against 0x29 on the old: the heal's way to the car and back is two stage
  loads more (14 → 12 → 14). That field is not in the brief's may-differ set and is the open question at P-70's end
  (`docs/playthrough/3-clozer.md`), so the change is not committed. The press file and manifest change are kept in
  `build/pc/p72/ch4-new.press` and `build/pc/p72/ch4-press.patch` (input_sha256 6c38f8be2aabde49321dda2cade97e58c10da6835b255082d9a2b01055bd2469).
  The live state lines agree outside pass, life, `cd` and `rand_calls`, but the saved images do not (m7-pcplay72fix, the
  review's P2; `build/pc/p72fix/savediff.py` on the chapter-4 cards of `1jkfqblf`, old, and `xk25822d`, the heal trial, 302
  bytes, `build/pc/p72fix/ch4-diff.txt`):
  - **`Sce_flag` (image +0x380..+0x47F): eleven bits set on the old card and clear on the trial card:** 0x60C, 0x60F, 0x611,
    0x612, 0x622, 0x624, 0x625, 0x626, 0x627, 0x628, 0x629 (bytes +0x441, +0x442, +0x444, +0x445). Their meaning is not named
    here; the trip to the car and back (stages 14 → 12 → 14) is the only route change, so its stage loads are the likely cause.
  - The Continue/load counter +0x1D2: 0x29 → 0x2B (+2).
  - The map visit record (2026-11-17 ruling: may differ): +0x1600 (0xE1 → 0xC3) and +0x1610 (0xFF → 0xC3), stage 14 area 0's map.
  - May differ by the state-identity rule: life +0x1CC (0x2E → 0x50); the play time (+0x2F..+0x37, +0x104..+0x108,
    +0x180/+0x181); the seal words (111 bytes).
  - Bytes `Save_image_build` never writes (stale CD-ring content): +0x1D24..+0x1D2F (11 bytes) and +0x1E30..+0x1EDF (162).
  - Carried down: the two cards' area 5 descendants still differ in +0x1D2 (0x4E / 0x50) and +0x1600/+0x1610, but not in
    `Sce_flag`: both area 5 cards hold the same bytes there (+0x441, +0x442, +0x444, +0x445 = 00 00 70 00 on both; the old
    route's bits were cleared on the way).
  - Children: `card-lake-earned-takeoff-survey` (16,749 state lines) and `card-lake-earned-range-takeoff-survey` (21,302), the
    chapter-4 card's two direct children, each replay with 0 differing state lines from the old and the trial card (m7-pcplay72,
    `build/pc/p72/cc`).
  Question (for the user): may a re-rooted chapter-4 card differ in those eleven `Sce_flag` bits and in +0x1D2 (+2) when every
  other field matches or is allowed, the flag bytes agree again by area 5, and both children replay identically? Until then the
  trial stays held.

## `card-lake-earned-mb-key1` (+30, life 50)
- Three hits: 11217 and 11219 (80 → 60) walking LEFT near (-2015, -14369) among kind-61 records, and 11815 (60 → 50) at the chest
  corner (-5548, -15584). The last one's knockback is what carries the player to the end place (-5831, -769, -15627): x -5773,
  -5808, -5827, -5831 at 11817 to 11823, a decaying push, not a wall.
- Evidence: build/pc/p72/k1/probe.log passes 1-12621: hits=3 hp@12621=50 zenny_raw@12621=28
- A climb (`build/pc/p72/k1c1`, 84 candidates, backs 20/60/120 before the first hit, waits, holds and dodges, shifted or not):
  every candidate with no hit (life 80) ends at (-943, -15456) or nearby, not at the chest; every candidate at the end place has
  all three hits (life 50).
- Left: a closed-loop walk to the corner (-5831, -15627) at yaw 1084 with no hit; that spot is not a wall stop, so a walk must land
  it on the movement grid exactly (or accept the last 10-point hit and keep its knockback: life 70 at best).

## `card-lake-earned-mb-boss-won` (+64, life 16)
- The kind-23 boss (life 2048) appears at 10855. Two 32-point hits: 12957 (its sub-mode 2 rush lands on the player at
  (172, -7613)) and 14565 (sub-mode 6, the player in the air at about (-681, -6172)). It dies at about 15535 (sub-mode 5); the scene
  after sets the end place (-123, -1, -8376), yaw 2384, so a win with fewer hits keeps it.
- Evidence: build/pc/p72/bw/probe.log passes 1-16000: hits=2 hp@15999=16 zenny_raw@15999=28
- A live DODGE fighter from 10862 (`livewalk.py`; boss [23], jump [2], four variants of fire, lock, radius and flee) dies in all
  four: four hits (11004, 11098 and 11254 among them) and life 0 at about 11830.
- Evidence: build/pc/p72/bwl/a2/probe.log passes 10862-11830: hits=4 hp@11830=0 zenny_raw@11830=28
- Left: a fighter tuned to this boss's sub-modes (2 and 6 above), or the scripted fight with a dodge only at 12930 to 12957 and
  14529 to 14565 and the boss's later life still reaching 0 (pcplay70's climb found none; `build/pc/pcplay70/bw`).
