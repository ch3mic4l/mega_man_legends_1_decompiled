# m7-replaydiv1: why three chain legs split from Redux before any CD gap

Task m7-replaydiv1 r1 (lane3, 2026-11-19). The question came from m7-reduxchain2 (`docs/pc-reduxchain.md`). Three legs split
from Redux in position, and later in damage, with no CD-count gap before the split: City Hall Heal
(`card-cityhall-unforged-heal`), Main Gate Entry (`card-lake-earned-mb-maingate-entry`) and Main Gate Through
(`seg_lake_earned_mb_maingate_through`). m7-reduxchain3 and m7-padphase1 had already traced the first gameplay difference to
a pad sample that one side takes a pass before the other. This task compares RAM up to that pass and times the frame on
both sides, to find out why the pad lands on a different pass. m7-replaydiv1fix r1 (the review's four P2s) replaced the stage
timing with a revision-tagged run through the split pad read (j1509), measured the RNG draws, separated the first differences, and
bounded the RAM claim to the passes and regions that were compared.

## Result

All three legs split for **one shared reason, a vblank-phase difference at the loop top**. In the run of passes before the split,
one side's `Frame_vsync_count` (0x80098888) at the loop top is below the limit 2, so it waits one vblank before `Pads_update`.
The other side's count is 2 or more, so it does not wait. The scripted mask set at a loop top reaches the pad at the next vblank,
so the waiting side reads the new edge in that pass and the other side reads it one pass later. No game function, FUNCTIONAL
body, hook or HLE call gives a wrong value in the compared fields (below). In two legs, the measured thread stage
`func_80012C80` (the PC's CPU-time charge, `PC_HOOK(cpu_threads)`, against Redux's `-interpreter` cycles) puts the two sides on
opposite sides of the two-vblank budget on its own. In Main Gate Entry, it does not, and the attribution is qualified there (see
"Frame timing").

### First differences, per leg (j1509, revision 5f08d32ae)

"Raw" is any difference in a state-line field or the loop-top counter. "Phase" is the loop-top `Frame_vsync_count`. A "moved
input" is a scripted edge on a pass where exactly one side waits. "Gameplay" is a state-line field other than `win`.

| | City Hall Heal | Main Gate Entry | Main Gate Through |
|---|---|---|---|
| First raw difference | pass 1, `win` (0 / 0x80010260) | same | same |
| First phase difference | 4535 (a CD load; 365 / 396) | same | same |
| First pass where exactly one side waits (a count under 2) | 4568 | 4568 | 4568 |
| Run of phase differences that ends at the split | 8105–8110 (PC 1 / Redux 2–3) | 5730–5742 (1 / 2) | 16234–16239 and 16252–16254 (PC ≥ 2 / Redux 1) |
| First moved input (of the moved edges before the split) | 7348 (30 moved of 857 edges) | 5730 (5 of 126) | 16234 (10 of 6,290) |
| Split: moved edge that the player update acts on | 8110 (`RIGHT+DOWN` up, `RIGHT` down) | 5742 (`UP+R2+SQUARE` down, L1 held) | 16254 (`CROSS` down, UP+LEFT held) |
| Waiting side at the split (reads the edge there) | PC | PC | Redux |
| First gameplay difference on the state lines | 8111: `x`, `z` | 5743: `lock`, `fire` (m7-reduxchain3's lines, revision 1203a3f62; j1509's lines do not carry them and are equal through 5743) | 16255: `x`, `y`, `z` |

The `win` residue at pass 1 is the stage window's word before any stage is loaded: 0 on the PC, a leftover value on Redux. The
earlier moved edges have no lasting effect: at 7348 (`UP+RIGHT` up, `RIGHT` down), for example, the player walks a scripted path,
and the mask is ignored. The state lines stay equal until the gameplay row above.

### Why the earlier phase differences did not split

A moved edge changes the game only when the player update acts on that pass's mask. Up to the gameplay row, the 49 gameplay fields that both
sides' state lines carry (`area`, `chapter`, `gmode`, `hp`, `mode`, `stage`, `x`/`y`/`z`/`yaw`, `zenny_raw`, the parts, the
buster, the canteen, 18 scenario flags, `rand_calls`, ...) are equal on every pass on all three legs (j1509). So none of the moved edges before the split changed one of those fields. Equality of fields that are not on
the state line is bounded by "RAM comparison" below.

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

What decides the wait is the work after the previous pass's counter reset:
- **City Hall and Main Gate Through: the thread stage alone.** At 8108–8110, Redux's threads (1,140–1,189) are over the budget by
  themselves, and the PC's (1,042–1,091, plus at most 8 of rest) are under it. So Redux never waits and the PC always waits. At
  16252 and 16253, the two passes before the split, the PC's threads (1,471 and 1,287) are over the budget by themselves, and
  Redux's (840 and 756) are well under it. The other stages
  differ by at most about 10 kcycles a pass (Redux's 7 of libraries before `Pads_update` and 10–13 of rest, against the PC's 4–8).
  The sound tick `func_8001A110` is inside "rest" and is not charged on the PC.
- **Main Gate Entry: phase, not one pass's charge.** At 5740–5742, the work after the reset is under the budget on both sides
  (PC 888–1,028 at 5740–5742, Redux 1,066–1,117 at 5740–5741). Redux still counts 2 at the top because its reset falls 159–220
  kcycles before a vblank. The
  PC's falls just after one, since it waited. The regimes split at 5730, outside the stamped passes. The stamps here cannot show
  which earlier pass's work first put the PC into the wait regime. The thread stage is the only stage that differs by more than
  about 10 kcycles on the stamped passes, and the PC's is 78–134 kcycles shorter on each. That is consistent with a thread-charge
  cause, but this leg does not isolate it. Stamps at 5726–5730 would.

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
missed). Every draw from the first call to the split pass's loop top (15,404, 3,224 and 58,194 calls, the same counts as the PC)
equals the sequence x = x × 0x41C64E6D + 0x3039, out = (x >> 16) & 0x7FFF, from 0x00AFB97F. On the PC, `psyq_rand`'s state
(`src/pc/psyq/libkernel.c`) at every loop top 1 … split + 1 equals that recurrence applied `rand_calls` times to the same start.
So both sides drew the same sequence through the split pass.

## RAM comparison (j1496, the earlier run)

Raw 2 MiB `ps1ram` dumps were taken at the same loop top on both sides. j1496 ran on the working tree over 905da2576, with the
`--jev-ramdump` code later committed as 915637667. The PC used `pc_game --jev-ramdump LIST`, and Redux used a scratch
`route_state.lua` that writes `PCSX.getMemPtr()` at the same loop top. **The dumps were taken at these passes only:** every 500
from 500, split − 50, and split − 5 … split + 2. **The regions compared were only these:** `Player_work` (0x5F4), `Game_work`
(0x210), `Sce_flag`, `Scene_work`, `Frame_vsync_count`, the pool `D_8009F108` (16 × 0x3C0), the big-actor pool `D_800C3580`
(4 × 0x5A4), its in-use word and the lock target. At those passes, in those regions, the bytes were equal on all three legs up to
and including the split pass's loop top, except for the residues below. Nothing was compared between the dumped passes or outside
those regions. The dumps and their comparator were deleted at the end of m7-replaydiv1, so this claim rests on that task's run
and cannot be checked again from files. The pass-by-pass state-line equality above (j1509) is the claim that can be checked now.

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

RNG: `rand_calls` is equal through 8110 / 5742 / 16254 (state lines, as m7-reduxchain3 found). The PC's `psyq_rand` seed is
native (`src/pc/psyq/libkernel.c`) and is not in the dump. Equal call counts with equal gameplay give equal draws.

## Fix: none

No PC-side bug was found: in the compared fields, the game code runs the same on both sides. The difference is the vblank
phase, and the CPU-time model's estimate of `func_80012C80` decides it in City Hall and Main Gate Through (in Main Gate Entry it is
consistent with it, but not isolated). That estimate is an HLE timing approximation fitted to Redux on one route. Refitting it changes the timing of every `cpu`-mode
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
