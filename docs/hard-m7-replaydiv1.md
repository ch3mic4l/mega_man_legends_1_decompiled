# m7-replaydiv1: why three chain legs split from Redux before any CD gap

Task m7-replaydiv1 r1 (lane3, 2026-11-19). The question came from m7-reduxchain2 (`docs/pc-reduxchain.md`). Three legs split
from Redux in position, and later in damage, with no CD-count gap before the split: City Hall Heal
(`card-cityhall-unforged-heal`), Main Gate Entry (`card-lake-earned-mb-maingate-entry`) and Main Gate Through
(`seg_lake_earned_mb_maingate_through`). m7-reduxchain3 and m7-padphase1 had already traced the first gameplay difference to
a pad sample that one side takes a pass before the other. This task compares RAM up to that pass and times the frame on
both sides, to find out why the pad lands on a different pass.

## Result

All three legs have **one shared cause, a CPU-time phase difference**. On the passes before each split, the PC's CPU-time model
(`src/pc/runtime/cpu_time.h`, `--cd-timing cpu`) charges the frame's work a different length than Redux's `-interpreter`
measures. The frame lands on the other side of the two-vblank budget, and `Frame_vsync_count` (0x80098888) at the loop
top differs. The side that is still under budget waits one vblank at the loop head, and that vblank hands over the scripted
pad mask before `Pads_update` reads it. The other side reads the old mask, and the edge reaches it one pass later. No game
function, FUNCTIONAL body, hook or HLE call gives a wrong value. Up to and including the loop top of the pass whose pad sample
differs, every gameplay record matches (the residues listed below excepted).

| Leg | First differing pad sample (pass) | `Frame_vsync_count` at that loop top, PC / Redux | Frame work, PC / Redux (kcycles, the 6 passes before) | Direction |
|---|---|---|---|---|
| City Hall Heal | 8110 (`RIGHT+DOWN` up, `RIGHT` down) | 1 / 3 (1 / 2 from 8105) | 1,042–1,099 / 1,148–1,208 | PC shorter: PC waits and reads the edge at 8110, Redux at 8111 |
| Main Gate Entry | 5742 (`UP+R2+SQUARE` down, L1 held) | 1 / 2 (from 5730) | 892–1,095 / 1,067–1,201 | PC shorter: PC reads at 5742, Redux at 5743 |
| Main Gate Through | 16254 (`CROSS` down, UP+LEFT held) | 3 / 1 (PC ≥ 2 from 16234) | 1,818–2,536 / 1,129–1,386 | PC longer: Redux waits and reads at 16254, PC at 16255 |

Two vblanks are 1,128,808 Redux cycles (564,404 cycles a vblank, `docs/pc-port.md`, "Timing"). City Hall and Main Gate
Entry are fights whose frames sit right at that line on both sides. Redux is a few percent over it, and the PC model 7–15%
under. In Main Gate Through, the PC model charges about 1.8 times Redux's time, about 4.5 vblanks against Redux's 2.

**The stage that differs is `func_80012C80`**, the game threads, `PC_HOOK(cpu_threads)` in `src/main/game.c`. Its PC charge is
`PC_CPU_THREADS_PASS_DECICYCLES` plus `PC_CPU_RTPT_DECICYCLES` per GTE RTPT. That is a least-squares fit, 0.7 tick plus 684
cycles per RTPT, made on the tree route's passes 5000–6869 (m7-inphase2). The table below gives the per-stage times. The
loop-head libraries and the other stages agree to within about 15 kcycles. The sound tick `func_8001A110` costs Redux 8–31
kcycles and is not charged on the PC, which is too small to flip the phase alone. In kcycles, PC / Redux:

| Pass | `func_80012C80` | `func_8001A110` | rest of the work | `Frame_vsync_count` at top |
|---|---|---|---|---|
| City Hall 8105 | 1,061 / 1,135 | 0 / 8 | 8 / 10 | 1 / 2 |
| City Hall 8110 | 1,042 / 1,189 | 0 / 9 | 8 / 10 | 1 / 3 |
| Main Gate Entry 5737 | 1,031 / 1,166 | 0 / 10 | 8 / 11 | 1 / 2 |
| Main Gate Entry 5742 | 881 / 1,046 | 0 / 10 | 11 / 11 | 1 / 2 |
| Main Gate Through 16245 | 2,529 / 1,324 | 0 / 8 | 7 / 11 | 4 / 2 |
| Main Gate Through 16254 | 1,110 / 756 | 0 / 8 | 8 / 11 | 3 / 1 |

The threads' cost per pass therefore depends on the scene in a way the one-term RTPT fit does not capture. Relative to the PC's
charge, Redux spends about 8–14% more in the City Hall and Main Gate Entry fights and about 45% less while the Main Gate opens.
Which is closer to a real PS1 is open: Redux's interpreter cycle counts are the project's only reference, not hardware.

### Why the earlier phase differences did not split

The loop-top phase differs on more passes than the split pass alone. City Hall has 101 such passes (with the limit
`scratchpad[1]` = 2 on every pass, read on the PC), in runs from 7345 on, the last from 8105. Main Gate Entry has 13,
at 5730–5742. Main Gate Through has 9, at 16234–16239 and 16252–16254. A scripted edge falls on 30, 5 and 10 of them,
respectively. Each moves one pass, but the earlier ones have no lasting effect. At 7348 (`UP+RIGHT` up, `RIGHT` down), for
example, the player is walking a scripted path (x = 0, z +32 a pass, yaw 2048), so the mask is ignored. The coarse dumps at
7500 and 8000 still have equal gameplay records. The split pass is the first moved edge that the player update acts on.

## RAM comparison

Raw 2 MiB `ps1ram` dumps at the same loop top on both sides: the PC with the new `pc_game --jev-ramdump LIST` (this task;
`docs/commands.md`), Redux with a scratch copy of `redux/route_state.lua` that writes `PCSX.getMemPtr()` at its sample point (the
same loop top as `pc_jev_top`). Every 500 passes from 500, at split − 50, and at split − 5 … split + 2. Each PC replay matched
reduxchain-r1's state lines field for field (`run.py`'s check, 0 rows differing), and each Redux replay passed its probe
(`all moments taken`). Compared regions: `Player_work` (0x5F4), `Game_work` (0x210), `Sce_flag`, `Scene_work`,
`Frame_vsync_count`, the pool `D_8009F108` (16 × 0x3C0), the big-actor pool `D_800C3580` (4 × 0x5A4), its in-use word and the
lock target.

At every dumped loop top up to and including the pad-split pass, these regions are equal on all three legs, except for these
residues (none feeds gameplay before the split):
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

## Frame timing

Per pass, on both sides, the entry of each main-loop stage: the loop top, `func_80017734`, `Pads_update`, `func_80012C80`,
`func_8001A110`, `Cd_supervise`, `func_800203A8`, `func_80053B40`, `func_80064060`, `func_80017B24` and `func_800178FC`.
On the PC, gdb breakpoints print `pc_cd_now()` (model ticks × 3,763.2 cycles). On Redux, a scratch copy of
`redux/frame_probe.lua` adds Exec breakpoints that print `PCSX.getCPUCycles()` for split − 40 … split + 1, and
`route_state.lua` adds `Frame_vsync_count` at every loop top (`redux.fv`). On the PC, `Frame_vsync_count` and `scratchpad[1]`
come from gdb at `pc_hook_frame` on every pass.

`Frame_vsync_count` at the loop top agrees on 7,351 of 8,110 passes (City Hall), 5,713 of 5,742 (Main Gate Entry) and 12,703 of
16,254 (Main Gate Through). Most differences have both counts ≥ 2 (no wait on either side) or come during loads. The first
difference on every leg is the same CD-load pass, 4535, with counts 365 / 396.

## Fix: none

No PC-side bug: the game code runs the same on both sides. The difference is the CPU-time model's estimate of
`func_80012C80`, an HLE timing approximation fitted to Redux on one route. Refitting it changes the timing of every `cpu`-mode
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

- `j1496`: the three legs, PC and Redux dumps. `j1497`: Redux dumps at split − 1 …
  split + 1 and `redux.fv`. In j1497 the cycle stamps failed: `getCPUCycles` returns cdata, so no 'K' lines were written.
  `j1500`: the same rerun with the stamps fixed. All three exited 0, with BIOS SCPH-7001 (US) (502224b6).
- Outputs (game RAM, never committed): `build/pc/replaydiv1/<leg>/` in lane3. That holds `pc.jev`, `pc.jev.<P>.ram`,
  `redux.<P>.ram`, `redux.trace`, `redux.fv` and `redux.cyc`. The scripts (`run.py`, `cmp.py`, `focus.py`, `stages.py`, the gdb
  files) were task scratch under `~/.cache/mml-tmp/replaydiv1` and were deleted at the end. Their method is described above.
- Inputs: lane4 `build/pc/reduxchain-r1/<leg>-*/` (`start.mcd`, checked against `comparison.json`'s `start_sha256`, and the
  `.press` files), read only.
