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
  Question: may +0x1D2 differ when every other field matches and the children replay identically?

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
