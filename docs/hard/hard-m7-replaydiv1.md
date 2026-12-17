# m7-replaydiv1: why three chain legs split from Redux before any CD gap

Task m7-replaydiv1 r1 (lane3, 2026-11-19). The question came from m7-reduxchain2 (`docs/pc-reduxchain.md`). Three legs split
from Redux in position, and later in damage, with no CD-count gap before the split: City Hall Heal
(`card-cityhall-unforged-heal`), Main Gate Entry (`card-lake-earned-mb-maingate-entry`) and Main Gate Through
(`seg_lake_earned_mb_maingate_through`). m7-reduxchain3 and m7-padphase1 had already traced the first gameplay difference to
a pad sample that one side takes a pass before the other. This task compares RAM up to that pass and times the frame on
both sides, to find out why the pad lands on a different pass. m7-replaydiv1fix r1 (the review's four P2s) replaced the stage
timing with a revision-tagged run through the split pad read (j1509), measured the RNG draws, separated the first differences, and
bounded the RAM claim to the passes and regions that were compared. m7-replaydiv1fix2 r1 (that review's three P2s) derived each
side's wait from its reset and the vblanks, named the compared fields and each leg's endpoint, and bounded the RNG claim to the
split pass's loop top, all from j1509's kept summary with no new run.

## Result

All three legs split for **one shared reason, a vblank-phase difference at the loop top**. In the run of passes before the split,
one side's `Frame_vsync_count` (0x80098888) at the loop top is below the limit 2, so it waits one vblank before `Pads_update`.
The other side's count is 2 or more, so it does not wait. The scripted mask set at a loop top reaches the pad at the next vblank,
so the waiting side reads the new edge in that pass and the other side reads it one pass later. No game function, FUNCTIONAL
body, hook or HLE call gives a wrong value in the compared fields (below). On the stamped passes (split − 2 and split − 1), each
side's count follows from where its previous reset falls against the vblanks and from the work after that reset ("Frame timing").
In City Hall and Main Gate Through, the thread stage `func_80012C80` (the PC's CPU-time charge, `PC_HOOK(cpu_threads)`, against
Redux's `-interpreter` cycles) keeps the waiting side waiting: with the other side's thread time, it would overrun the two-vblank
budget. The other side's not waiting is set by its own overrun and, on three of those four passes, also by its phase alone. In
Main Gate Entry, the phase alone holds both sides on the stamped passes. On every leg, the pass where the sides entered their
regimes lies before the stamps, so that entry is consistent with the thread charge, not isolated.

### First differences, per leg (j1509, revision 5f08d32ae)

"Raw" is any difference in a compared state-line field or the loop-top counter. "Phase" is the loop-top `Frame_vsync_count`. A
"moved input" is a scripted edge on a pass where exactly one side waits. "Gameplay" is a compared state-line field other than
`win`. The compared fields are the 50 that both sides' j1509 state lines carry, listed exactly under "Compared fields" below.

| | City Hall Heal | Main Gate Entry | Main Gate Through |
|---|---|---|---|
| First raw difference | pass 1, `win` (0 / 0x80010260) | same | same |
| First phase difference | 4535 (a CD load; 365 / 396) | same | same |
| First pass where exactly one side waits (a count under 2) | 4568 | 4568 | 4568 |
| Run of phase differences that ends at the split | 8105–8110 (PC 1 / Redux 2–3) | 5730–5742 (1 / 2) | 16234–16239 and 16252–16254 (PC ≥ 2 / Redux 1) |
| First moved input (of the moved edges before the split) | 7348 (30 moved of 857 edges) | 5730 (5 of 126) | 16234 (10 of 6,290) |
| Split: moved edge that the player update acts on | 8110 (`RIGHT+DOWN` up, `RIGHT` down) | 5742 (`UP+R2+SQUARE` down, L1 held) | 16254 (`CROSS` down, UP+LEFT held) |
| Waiting side at the split (reads the edge there) | PC | PC | Redux |
| j1509 state lines compared | passes 1–8111 | passes 1–5743 | passes 1–16255 |
| Last pass with all 49 gameplay fields equal (j1509) | 8110 | 5743 (the endpoint; none differs) | 16254 |
| Fields that differ at the endpoint, split + 1 (j1509) | `win`, `x`, `z` | `win` only | `win`, `x`, `y`, `z` |
| First gameplay difference in m7-reduxchain3's older lines (revision 1203a3f62, 54 common fields) | 8111: `x`, `z` | 5743: `lock`, `fire` (two fields j1509's lines do not carry) | 16255: `x`, `y`, `z` |

The `win` residue at pass 1 is the stage window's word before any stage is loaded: 0 on the PC, a leftover value on Redux. It
differs on every compared pass of every leg. The earlier moved edges have no lasting effect: at 7348 (`UP+RIGHT` up, `RIGHT`
down), for example, the player walks a scripted path, and the mask is ignored.

#### Compared fields

The j1509 summary recorded the number of common fields (50) and the fields that differed, with their first pass; it did not
record the key list. The list below is the key set of `redux/route_state.lua` at 5f08d32ae plus the `rand_calls` field that
j1509's copy added; each key is also on the PC's state line, and the set has exactly the 50 keys the summary counts:
`win`, `stage`, `area`, `chapter`, `pending_chapter`, `gmode`, `mode`, `msg`, `wsel`, `x`, `y`, `z`, `yaw`, `hp`, `hp_max`,
`zenny_raw`, `sp_energy`, `boat_hp`, `boat_max`, `buster_attack`, `buster_energy`, `buster_range`, `buster_rapid`, `part0`,
`part1`, `part2`, `canteen`, `canteen_max`, `rand_calls`, and the 21 scenario flags `flag21`, `flag44`, `flag49`, `flag53`,
`flag68`, `flag521`, `flag523`, `flag534`, `flag535`, `flag536`, `flag537`, `flag538`, `flag539`, `flag53d`, `flag605`,
`flag606`, `flag607`, `flag608`, `flag609`, `flag618`, `flag7e1`. The 49 gameplay fields are these without `win`.

### Why the earlier phase differences did not split

A moved edge changes the game only when the player update acts on that pass's mask. In j1509, the 49 gameplay fields are equal
on every pass from 1 to the "last pass with all equal" row above, on each leg. So none of the moved edges before the split
changed one of those fields. This rests on j1509's summary (kept at the end of this doc), which is the retained evidence: the
paired j1509 captures were deleted. m7-reduxchain3's older pairs (lane4 `build/pc/reduxchain3-r1/<leg>/`) are kept and can be
compared again; the m7-replaydiv1fix review did so and found the first differences in the last table row, including Main Gate
Entry's `lock` and `fire` at 5743, which j1509 cannot show. Equality of fields that are not on the state line is bounded by
"RAM comparison" below.

## Frame timing (j1509, revision 5f08d32ae)

Stage entries for the passes split − 2 … split on both sides. On the PC, gdb breakpoints print `pc_cd_now()` (model ticks;
× 3,763.2 for Redux cycles, 150 ticks a vblank). Vblank k falls at tick 150 k (`src/pc/runtime/clock.h`). On Redux, Exec
breakpoints print `PCSX.getCPUCycles()`, a Write breakpoint on `Frame_vsync_count` gives each increment and each reset, and the
vsync listener gives the moment the scripted mask is applied. Times are kcycles from the pass's loop top. "Wait" is the loop
top to `Pads_update` (the vblank wait plus about 7 kcycles of libraries). "Threads" is `func_80012C80` to `func_8001A110`.
"Rest" is `func_8001A110` to the next loop top. The budget is two vblanks, 1,128.8 kcycles. PC / Redux:

| Leg, pass | fv at top | wait | threads | rest | top to next top | vblanks in the pass (from the top) |
|---|---|---|---|---|---|---|
| City Hall 8108 | 1 / 2 | 56 / 7 | 1,065 / 1,147 | 4 / 10 | 1,125 / 1,171 | 53, 617 / 93, 658 |
| City Hall 8109 | 1 / 2 | 60 / 7 | 1,091 / 1,189 | 8 / 12 | 1,159 / 1,214 | 56, 621 / 51, 615, 1,180 |
| City Hall 8110 (split) | 1 / 3 | 30 / 7 | 1,042 / 1,140 | 8 / – | 1,080 / – | 26, 591 / 530, 1,094; mask on Redux at 515 |
| Main Gate Entry 5740 | 1 / 2 | 124 / 7 | 1,020 / 1,098 | 8 / 13 | 1,152 / 1,124 | 124, 689 / 159, 724 |
| Main Gate Entry 5741 | 1 / 2 | 105 / 7 | 933 / 1,046 | 4 / 13 | 1,042 / 1,073 | 102, 666 / 164, 728 |
| Main Gate Entry 5742 (split) | 1 / 2 | 192 / 7 | 881 / 1,015 | 7 / – | 1,080 / – | 188, 753 / 220, 784; mask on Redux at 205 |
| Main Gate Through 16252 | 3 / 1 | 4 / 177 | 1,471 / 840 | 8 / 11 | 1,483 / 1,034 | 421, 986 / 158, 723 |
| Main Gate Through 16253 | 2 / 1 | 4 / 272 | 1,287 / 756 | 7 / 11 | 1,298 / 1,045 | 68, 632, 1,197 / 253, 817 |
| Main Gate Through 16254 (split) | 3 / 1 | 4 / 356 | 1,110 / 667 | 7 / – | 1,121 / – | 463, 1,027 / 337, 901; mask on Redux at 322 |

On the PC, the mask set at the loop top is handed over at the next vblank (`docs/pc-port.md`, "Clock and pad"). At City Hall 8110
and Main Gate Entry 5742, that vblank comes inside the PC's wait (26 and 188), so `Pads_update` (30, 192) reads the edge. Redux
does not wait, `Pads_update` runs at 7, and Redux applies the mask at 515 and 205, after the read. At Main Gate Through 16254,
Redux waits, applies the mask at 322, and reads at 356. The PC does not wait and reads at 4, before its next vblank (463).

What decides the count at the next top is where the counter reset falls against the vblanks, and the work after it. The count
is the number of vblanks between the reset and the next top. The summary does not keep the reset stamps themselves, but it
bounds each one: the reset falls after the vblank the side waited for (or after the top, on a side that does not wait) and
before `Pads_update`. The reset is therefore placed within 0–19 kcycles. No vblank falls inside that interval, so the counts
below are exact; the work and phase figures are given as ranges. Two cases follow from a vblank period of 564.4 kcycles:
- an **overrun**: the work after the reset is at least 1,128.8 kcycles, so the next top counts 2 or more whatever the phase;
- **phase**: the work is under 1,128.8, and the next top still counts 2 when the first vblank after the reset comes at most
  (work − 564.4) after the reset. A side that has just waited resets 545–565 kcycles before its next vblank, so it counts 2 only
  with an overrun. A side that does not wait resets wherever the top falls.

Per stamped pass, from the reset to the next top. The last column, "with the other side's threads", replaces this side's
thread time with the other side's, holds the rest of the pass and the vblank grid fixed, and recounts:

| Leg, pass, side | reset after top | work after reset | first vblank after reset | count at next top | case | with the other side's threads |
|---|---|---|---|---|---|---|
| City Hall 8108, PC | 53–56 | 1,069–1,072 | +561–564 | 1 | under | next top 1,207: 2 (overrun) |
| City Hall 8108, Redux | 0–7 | 1,164–1,171 | +86–93 | 2 | overrun | next top 1,089: 2 (phase) |
| City Hall 8109, PC | 56–60 | 1,099–1,103 | +561–565 | 1 | under | next top 1,257: 2 (overrun) |
| City Hall 8109, Redux | 0–7 | 1,207–1,214 | +44–51 | 3 | overrun | next top 1,116: 2 (phase) |
| Main Gate Entry 5740, PC | 124 | 1,028 | +565 | 1 | under | next top 1,230: 1 |
| Main Gate Entry 5740, Redux | 0–7 | 1,117–1,124 | +152–159 | 2 | phase | next top 1,046: 2 (phase) |
| Main Gate Entry 5741, PC | 102–105 | 937–940 | +561–564 | 1 | under | next top 1,155: 1 |
| Main Gate Entry 5741, Redux | 0–7 | 1,066–1,073 | +157–164 | 2 | phase | next top 960: 2 (phase) |
| Main Gate Through 16252, PC | 0–4 | 1,479–1,483 | +417–421 | 2 | overrun | next top 852: 1 |
| Main Gate Through 16252, Redux | 158–177 | 857–876 | +546–565 | 1 | under | next top 1,665: 2 (overrun) |
| Main Gate Through 16253, PC | 0–4 | 1,294–1,298 | +64–68 | 3 | overrun | next top 767: 2 (phase) |
| Main Gate Through 16253, Redux | 253–272 | 773–792 | +545–564 | 1 | under | next top 1,576: 2 (overrun) |

Each count equals the side's counter at the next top in the first table. So:
- **City Hall and Main Gate Through: the thread charge keeps the waiting side waiting.** The waiting side (the PC in City Hall,
  Redux in Main Gate Through) has just reset after a vblank, so it would need an overrun to count 2, and its work after the reset
  is under the budget on both stamped passes. With the other side's thread time, it would overrun on both. The side that does not
  wait overruns on both passes, which guarantees its count. But its phase alone would also give 2 with the other side's thread
  time on City Hall 8108 and 8109 (resets 44–93 kcycles before a vblank) and Main Gate Through 16253 (64–68): the cost is not
  needed there. Only on Main Gate Through 16252 is the PC's thread cost needed for its count of 2 at 16253. The other stages
  differ by at most about 10 kcycles a pass (Redux's 7 of libraries before `Pads_update` and 10–13 of rest, against the PC's 4–8).
  The sound tick `func_8001A110` is inside "rest" and is not charged on the PC.
- **Main Gate Entry: phase on the stamped passes.** The work after the reset is under the budget on both sides. Redux counts 2
  because its reset falls 152–164 kcycles before a vblank; the PC counts 1 because it has just waited. With the other side's
  thread time, neither count changes. The PC's thread stage is 78–134 kcycles shorter on each stamped pass, the only stage that
  differs by more than about 10 kcycles.
- **Entry into the regimes: consistent, not isolated, on all three legs.** The runs that end at the split begin at 8105, 5730
  and 16252. The work that set the tops of those passes (8104, 5729 and 16251) and the phases before them are not stamped. The
  stamps show what held each regime through the split, not which pass's work first put a side into it. Stage stamps at
  8102–8105, 5726–5730 and 16249–16252 (the reset, the vblanks and the thread stage on both sides) would isolate it.

The thread cost per pass therefore depends on the scene in a way that the PC's one-term fit (`PC_CPU_THREADS_PASS_DECICYCLES` plus
`PC_CPU_RTPT_DECICYCLES` per GTE RTPT, made on the tree route's passes 5000–6869 in m7-inphase2) does not capture. Relative to
Redux, the PC charges 7–13% less in the City Hall and Main Gate Entry fights and 66–75% more while the Main Gate opens. Which is
closer to a real PS1 is open: Redux's interpreter cycle counts are the project's only reference, not hardware.

Phase over the whole run (j1509): `Frame_vsync_count` at the loop top differs on 759 of 8,110 passes (City Hall), 29 of 5,742
(Main Gate Entry) and 3,551 of 16,254 (Main Gate Through). Most of these differences have both counts at 2 or more (no wait on
either side) or come during loads. The first is the same CD-load pass on every leg, 4535 (365 / 396).

## RNG (j1509)

Measured, not inferred. On Redux, each `rand` call (the stub at 0x8007FE50) is caught at entry with its return address, and the
returned `v0` is read at that return address (8, 14 and 29 call sites, taken from the lane4 m7-reduxchain3 traces; 0 calls were
missed). On the PC, `psyq_rand`'s state (`src/pc/psyq/libkernel.c`) is read at every loop top 1 … split + 1. At the split
pass's loop top, both sides had made the same number of calls: 15,404 / 15,404 (City Hall), 3,224 / 3,224 (Main Gate Entry) and
58,194 / 58,194 (Main Gate Through). Every Redux draw read (15,411, 3,231 and 58,199, to the end of the run) equals the sequence
x = x × 0x41C64E6D + 0x3039, out = (x >> 16) & 0x7FFF, from 0x00AFB97F. The PC's state at each of its loop tops equals that
recurrence applied `rand_calls` times to the same start. So both sides drew the same sequence **up to the split pass's loop top**,
the last point where the summary records both sides' counts. Within the split pass, Redux's further draws (7, 7 and 5) are on
the sequence, and so is the PC's state at split + 1, but the summary does not record the PC's call count at split + 1, so equal
draws inside the split pass are not claimed. That count on both sides at the split + 1 top would extend the claim.

## RAM comparison (j1496, the earlier run)

Raw 2 MiB `ps1ram` dumps were taken at the same loop top on both sides. j1496 ran on the working tree over 905da2576, with the
`--jev-ramdump` code later committed as 915637667. The PC used `pc_game --jev-ramdump LIST`, and Redux used a scratch
`route_state.lua` that writes `PCSX.getMemPtr()` at the same loop top. **The dumps were taken at these passes only:** every 500
from 500, split − 50, and split − 5 … split + 2. **The regions compared were only these:** `Player_work` (0x5F4), `Game_work`
(0x210), `Sce_flag`, `Scene_work`, `Frame_vsync_count`, the pool `D_8009F108` (16 × 0x3C0), the big-actor pool `Pool_class40_records`
(4 × 0x5A4), its in-use word and the lock target. At those passes, in those regions, the bytes were equal on all three legs up to
and including the split pass's loop top, except for the residues below. Nothing was compared between the dumped passes or outside
those regions. The dumps and their comparator were deleted at the end of m7-replaydiv1, so this claim rests on that task's run
and cannot be checked again from files. The state-line equality above rests on j1509's kept summary; the older
m7-reduxchain3 pairs are the lines that can still be compared again.

Residues at the dumped passes (none feeds a state-line field before the split):
- `Frame_vsync_count`: the cause above.
- `Game_work` +0x1E0..+0x20F, the array `D_800C1CF0[12]`. This is the sound voices' distance to the player, written by
  `func_8001A834` under `Sound_command_start_voices` (`src/main/game_80017618.c:1869`, found with a gdb watchpoint on the PC).
  The voice slots and the moments of the sound requests differ in the sound HLE. City Hall from 8000–8060: +0x208 0x1238 /
  0x0EB2. Main Gate Entry: +0x1FE, +0x202, +0x206. Main Gate Through: +0x208, +0x20A.
- `Scene_work` +0xA8..+0xB7: the table `D_800C4CF0` of four record addresses. The PC holds native pointers or zero (C2).
- Pool records +0x174..+0x17F (both pools): the translation `t[]` of the record's matrix at +0x160. `Actor_joint_pose_build`
  (`src/main/actor_anim.c:810`) copies the caller's `MATRIX`, and the callers `func_8003346C` / `func_800334C4` build it with
  `RotMatrix` / `RotMatrixYXZ`, which set only `m[][]`. `t[]` is therefore uninitialised stack on both sides, different bytes
  on each, and `ApplyMatrix` (rotation only) never reads it. Other kinds use the same words for PS1 code addresses, such as
  0x8002FEE0 and the `Player_work` address 0x800B51B0; the PC holds host addresses there, such as 0x00435795 (C2).
  `Player_work` +0x174 (its flags) matches on every dump.
- From the split onward, `Player_work`, the pools' positions (+0x14..+0x26, +0x80) and the rest follow the moved input.

RNG: the PC's `psyq_rand` state is native (`src/pc/psyq/libkernel.c`) and is not in the dump. The draws were measured in j1509
instead ("RNG" above): equal on both sides up to the split pass's loop top.

## Fix: none

No PC-side bug was found: in the compared fields, the game code runs the same on both sides. The difference is the vblank
phase. On the stamped passes, the CPU-time model's estimate of `func_80012C80` is what keeps the waiting side waiting in City
Hall and Main Gate Through; in Main Gate Entry the phase holds both sides, and on all three legs the entry into the regimes is
consistent with the estimate but not isolated. That estimate is an HLE timing approximation fitted to Redux on one route. Refitting it changes the timing of every `cpu`-mode
replay, including every recorded release leg, and Redux is not hardware either. That is the user's call (question below).
`make check` stays byte-identical; the only code change is the diagnostic `--jev-ramdump` option (`src/pc/game/jev_link.c`,
`pc_main.c`; test `tests/test_jev_ramdump.py`).

## Question for the user

**Q-RD1: these legs differ from Redux only in which pass a scripted pad edge reaches the game, decided by CPU-time
phase. What should the comparisons do about it?**
- **A (recommended): deliver scripted edges at the pad read in comparison runs on both sides.** The runner applies pass N's
  mask at `Pads_update`'s entry in pass N, whatever the vblank phase. This is gated by an option on both runners and changes
  no release recording. PC/Redux comparisons then test game logic, and CPU timing shows up only through CD and stage
  phases, which are already compared separately. m7-padphase1 proposed a version of this keyed to measured Redux sample
  points; this one needs no measurement.
- **B: refit `func_80012C80`'s charge.** For example, two terms (RTPT and primitives actually built, or NCLIP survivors),
  measured on these three scenes and the tree route. That brings the PC's phase nearer Redux's, but every `cpu`-mode release
  leg would need re-recording or re-checking, and each new scene can miss again.
- **C: leave it.** The release chain replays on the PC alone and stays deterministic; Redux comparisons keep this class as a
  known difference.

## Jobs and files

- **m7-replaydiv1fix (revision 5f08d32ae, `pc_game` sha256 9828ca08…):** `j1508` (Main Gate Entry, a probe check run without
  the counter on Redux's loop-top line) and `j1509` (all three legs, the run every figure above is from, except for the RAM
  comparison). Both exited 0, with BIOS SCPH-7001 (US) (502224b6). Each leg is one PC run under gdb (stage entries for
  split − 2 … split, and the counter and `psyq_rand`'s state at every loop top) and one Redux run (a copy of `redux/frame_probe.lua`
  with the stage, counter-write, mask and `rand` breakpoints, and `redux/route_state.lua` with `rand_calls` and the counter on
  each loop-top line). The run ends at split + 1. The summary below is the analysis script's output, kept here so that the
  figures can be checked after the raw captures (`build/pc/replaydiv1fix/<leg>/`, never committed) and the scripts (task scratch
  under `~/.cache/mml-tmp/replaydiv1fix`) were deleted.
- **m7-replaydiv1:** `j1496` (the RAM dumps, PC and Redux), `j1497` (Redux dumps at split ± 1, and the per-pass counter; its cycle
  stamps failed because `getCPUCycles` returns cdata) and `j1500` (the stamps rerun). Their stage figures were replaced by j1509's
  above, since that task deleted its captures and they could not be tied to a revision.
- Inputs: lane4 `build/pc/reduxchain-r1/<leg>-*/` (`start.mcd`, checked against `comparison.json`'s `start_sha256`, and the
  `.press` files), and the `rand` call sites from lane4 `build/pc/reduxchain3-r1/<leg>/redux.trace`. Read only.

j1509 summary (revision 5f08d32ae; kcycles; PC / Redux):
```
City Hall Heal (split 8110): fv differs on 759 of 8110 tops, first 4535, first one-side wait 4568, last run 8105-8110
  edges to split 857, moved 30 (first 7348); state lines 1-8111, 50 common fields: win from 1, x z from 8111
  rand: Redux 15411 draws read, 0 missed, 0 off the LCG; PC state = LCG^calls at every top; calls at 8110 top 15404 / 15404
  8108 fv 1/2 wait 56/7 thr 1065/1147 next 1125/1171 | 8109 fv 1/2 wait 60/7 thr 1091/1189 next 1159/1214
  8110 fv 1/3 wait 30/7 thr 1042/1140 | PC vblank +26, Pads +30 | Redux Pads +7, mask +515
Main Gate Entry (split 5742): fv differs on 29 of 5742 tops, first 4535, first one-side wait 4568, last run 5730-5742
  edges to split 126, moved 5 (first 5730); state lines 1-5743, 50 common fields: win from 1, none other
  rand: Redux 3231 draws read, 0 missed, 0 off the LCG; PC state = LCG^calls at every top; calls at 5742 top 3224 / 3224
  5740 fv 1/2 wait 124/7 thr 1020/1098 next 1152/1124 | 5741 fv 1/2 wait 105/7 thr 933/1046 next 1042/1073
  5742 fv 1/2 wait 192/7 thr 881/1015 | PC vblank +188, Pads +192 | Redux Pads +7, mask +205
Main Gate Through (split 16254): fv differs on 3551 of 16254 tops, first 4535, first one-side wait 4568, last run 16234-16254
  edges to split 6290, moved 10 (first 16234); state lines 1-16255, 50 common fields: win from 1, x y z from 16255
  rand: Redux 58199 draws read, 0 missed, 0 off the LCG; PC state = LCG^calls at every top; calls at 16254 top 58194 / 58194
  16252 fv 3/1 wait 4/177 thr 1471/840 next 1483/1034 | 16253 fv 2/1 wait 4/272 thr 1287/756 next 1298/1045
  16254 fv 3/1 wait 4/356 thr 1110/667 | PC Pads +4, next vblank +463 | Redux mask +322, Pads +356
```
The summary's "50 common fields" are the keys listed under "Compared fields" (the summary kept their number, not their names).
Its `calls at <split> top` figures are the last two-sided call counts; the PC's count at split + 1 was not printed.
