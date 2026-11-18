# m7-pcplay73: E6 joins not retired

The brief: retire E6's joins pcplay72 left, biggest first: `card-lake-earned-mb-boss-won` (+64) and
`card-earned-cardon-chapter4-survey` (+34) (area9 was retired by m7-pcplay72; key1 is farmhits'). Neither is retired. The
boss-won lever works but is held on a saved field, the same question that holds chapter 4.

## `card-lake-earned-mb-boss-won` (+64, life 16): works as a splice, held on the load counter +0x1D2
- **The lever:** no save after the boss. The boss-won presses and the takeoff presses run as one press run from
  `card-lake-earned-mb-gate` (`routesearch.py splice`, save 15998, ready 5110: +10888). takeoff then refills at the Uptown support
  car (Data's Energy Charge, m7-pcplay70), so life 16 lasts if nothing on the way hits.
- The plain splice dies: takeoff's one hit before the car (32, ruins area 0, its pass 11290, kind-3 records) kills at 22178.
- Evidence: build/pc/p73/sp1/probe.log passes 1-52600: hits=4 hp@22006=16 hp@22178=0 (two boss hits, the fall to 0 at 22178, then below 0)
- Dodges inserted before it (`routesearch.py sweep`, 66 candidates, cuts 20/60/120 passes back) live, but the open-loop presses
  after them miss the takeoff spot (`build/pc/p73/sp1c`).
- **What works:** from 22028 (takeoff's 11140) a closed-loop walk (`livewalk.py`) through area 0 with `"dodge": {"rec": [3]}`
  (radius 650; in the second group, around (-945, -25112), with `"jump": 300`) reaches the spot (270, -27343) with no hit at
  23648; an `L1,1` tap at 23656 (yaw 44), then takeoff's presses from 12196 on, shifted +11470. Two fixes the splice needed:
  the child's `cd:N` (N >= 20) become `cd:N+14`, not `+17` (the Continue's loads are not in the one run), and a cut with the dead
  run's game log had dropped 29 later `cd:` presses (restored).
- Evidence: build/pc/p73/aw/f51/probe.log passes 22000-53080: hits=0 hp@47866=16 hp@47868=80 hp@53076=80
- The end state line at 53076 equals takeoff's at 41606 (build/pc/p73/to/probe.log) but for `pass`, `cd` (43 → 57) and
  `rand_calls` (144560 → 156447); `recs` too is equal. The mid check (takeoff's 13762, now 25232) differs in more: `cd` 18 → 32,
  `rand_calls` 36205 → 48111, x 253 (was 268), yaw 4068 (4064), life 16 (48), and `recs` (the live kind-3 records' positions and modes).
- **Rebuilt on the clean gate card (m7-pcplay73fix):** the first build's parent (`build/pc/p73/newto/parent.mcd`) was the gate card of
  release run `xk25822d`, the dirty chapter 4 heal trial (gate/takeoff +0x1D2 0x45/0x4D). The same press file (input_sha256 unchanged)
  replays from the clean run `1jkfqblf`'s gate card (committed ancestry; gate/takeoff 0x43/0x4B) with both checks passing
  (`build/pc/p73/clean/to`); its state lines at 25232 and 53072 equal the first build's. Against `1jkfqblf`'s takeoff card the save image
  differs in 129 bytes: the play time and seal words, the map visit record +0x16AD..+0x16C2 (may differ), no `Sce_flag` byte, and
  **+0x1D2 0x4B → 0x4A**. The child `card-lake-earned-mb-clozer-area5` from the new card replays identically to `1jkfqblf`'s (its jev
  file byte-identical, 6,489 log lines equal; `build/pc/p73/clean/a5`); its own card differs from `1jkfqblf`'s in the same kinds of
  field, +0x1D2 0x4E → 0x4D.
- **Held:** +0x1D2 is the Continue/load counter: it counts stage loads, a Continue being one (on `1jkfqblf`'s cards gate 0x43,
  boss-won 0x44, takeoff 0x4B: the takeoff leg adds 7, its Continue and six stage loads). A splice always drops one; a detour adds loads
  in pairs, so the count cannot be matched. Not in the may-differ set (life, save pass, `rand_calls`): not committed. The press file and
  manifest patch are kept in `build/pc/p73/held/` (`NOTE.md` names the valid parent; input_sha256
  3df24f2bc34836479868b7b20c0f44c1ac50f2d6706604808f4f273d93791e00, frames 53080, card at 53078). Every descendant card would
  carry the -1, as on the 68 cards of m7-pcplay69's forest re-root (`docs/playthrough/3-clozer.md`, "Open (orchestrator)").
- A fight with fewer hits (no splice, no counter change): the boss (kind 23, 2048) cycles sub-mode 1 (about 100 passes), 2
  (the rush, 60) or 6 (the jump, 70); hit 1 lands in the s2 at 12916-12976, hit 2 in the s6 at 14498-14568. A live DODGE fighter
  from 12890 (boss at 1528; four variants of flee for s2 and s6 and a jump in s6) takes the 12956 hit in all four and dies by 14456.
- Evidence: build/pc/p73/bf/v3/probe.log passes 12890-14456: hits=4 hp@14456=0
- Eight more from 12650 and 12810 (sub-mode 1, before the rush; flee 1200 to 1500, a jump 5 passes into s2): all die by 13908,
  two or three hits each; the rush catches the player wherever it runs or jumps.
- Evidence: build/pc/p73/bf/w4-12810/probe.log passes 12810-13908: hits=4 hp@13908=0

## `card-earned-cardon-chapter4-survey` (+34, life 46): fewer hits throw off the leg
- The hits in stage 14: 11044 (16) and 11150 (16), kind-0x55 records (life 672); 14290 (8), kind-0x62; 27870 (10), a kind-0x81
  record; a pickup +16 at 27728. Retiring the join this way needs 34 HP of the four hits' 50 avoided (life 46 of 80): both
  16s and one more hit (40 or 42), or one 16 with the 8 and the 10 (34). Avoiding the first three gives 40, so the last hit
  (27870) is optional.
- Evidence: build/pc/p73/c4/probe.log passes 1-32636: hits=4 hp@32630=46
- A branch-before-each-hit climb (`build/pc/p73/c4c`, round 1: 22 moves at 20, 60 and 120 passes before each hit, 136 candidates
  run before it was stopped for its size): of those 136, every candidate with fewer hits ends away from the talk spot (656, 2848);
  the 23 that end on it keep all four hits (their press fell where it changed nothing). The 20,000 passes of open-loop presses after
  a branch go astray. This rules out only the tested candidates; a heal-free retirement likely needs the leg's walk redone closed-loop.
- The heal trial (m7-pcplay72) stays held: its two extra stage loads (14 → 12 → 14) put +0x1D2 at +2, and eleven `Sce_flag` bits
  differ.

## The question (for the user)
May a re-rooted card's Continue/load counter +0x1D2 differ when every other field matches or is allowed and the children replay
identically? The splice, rebuilt on the clean gate card (`1jkfqblf`, 0x43): the takeoff card 0x4B → 0x4A, area5's 0x4E → 0x4D, -1 on
every card below; the other differences are play time, seals and the map visit record, and area5 replays identically. If yes,
boss-won's +64 lands from the held patch (`build/pc/p73/held/`); chapter 4 still has its eleven `Sce_flag` bits.
