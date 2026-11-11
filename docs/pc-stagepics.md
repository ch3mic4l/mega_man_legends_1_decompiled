# PC port: every play stage from the same card, Redux vs the PC (m7-stagepic1)

Task m7-stagepic1 r1 (lane swfix, 2026-11-11). For each of the 26 play stages (0, 3, 4, 5, 6, 8..28) and the two others (29, 30): one save
card made by the PC at the stage's table start, then **Continue from that same card image** on PCSX-Redux (SCPH-7001) and on `pc_game`,
compared at three moments after the stage load: the picture and the state line. No game code or PC code was changed.

## Method

- **Cards.** Decomp's stagecard tools were not on master when the task started, so they were run from scratch copies (decomp tip
  40a32a895; the copy's repository root pointed at this worktree): `pc_game --save-stage N --save-entry A --save-pos ...` with the
  position from `tools/pc/stage_spawns.py` (docs/pc-stagecards.md on master now). One card per stage, under `build/` (game data,
  never committed).
- **Continue.** The same presses on both sides: `cd:9+400` START, `cd:9+700` DOWN, then CROSS at `cd:9+800/1100/1300/1500`. Every stage
  loads at pass 4948 on both sides.
- **Moments.** L = the load pass; targets L+300, L+1,500, L+5,000. Each target is taken two ways: `pass:T` (same loop-top count) and
  `cd:N+K` (the same count of tops after the same CD finish, which removes the PC's CD-finish lag: docs/emulator.md, cdlag1/cdlag2).
  The PC also gave pictures at T-4..T+4 (the "best offset" check).
- **Drivers.** Redux: a card run of `redux/frame_probe.lua` with a chained probe (state line every 250 passes, plus the state at each
  moment; `rand_calls` by a breakpoint on the BIOS rand wrapper, as `redux/jev_probe.lua` does). PC: `tools/pc/game_run.py` with
  `--dump-at` and `--jev-log --jev-step 1`. Every Redux run was repeated: all 168 pictures were pixel-identical to the first run.
- **Picture metric.** The pc-frame comparison (8-bit RGB): `a/b` = % of pixels that differ at all / % that differ by more than 24 in
  some channel. A difference that disappears when the PC picture is taken at the cd-anchored moment (or 2-4 passes later) is
  **lag-shaped**. What remains was split by `tools/pc/redux_gpucap.py` (the PC's captured GPU words replayed through Redux's GPU):
  "(b) vs Redux running the game: MATCH" means the words are the same and the rest is the renderer.

## Results

Summary: **no stage has a state difference that is not the CD lag.** On every stage the picture difference at the same pass is
lag-shaped; after alignment a small steady residual is left that is the known gpu_soft vs Redux renderer differences (R9 edges, R11
dither), except one real drawing difference (finding 1). Three stages show lag effects beyond a shifted picture (findings 2, 3, 4).

| stage | load | cd lag (passes) | +300 same → cd | +1,500 same → cd | +5,000 same → cd | state (lag-aligned) | verdict |
|---|---|---|---|---|---|---|---|
| 0 | 4948 | 3/3/3 | 2.26/0.55 → 0.56/0.55 | 2.26/0.86 → 0.57/0.55 | 1.89/1.62 → 0.57/0.55 | equal | lag + R9/R11 noise; **minimap tint (finding 1)** |
| 3 | 4948 | 3/3/3 | 0.6/0.13 → 0.6/0.13 | 1.79/1.18 → 0.61/0.13 | 1.73/1.18 → 0.6/0.12 | equal | lag + renderer noise |
| 4 | 4948 | 2/2/2 | 0.31/0.26 → 0.18/0.12 | 0.84/0.74 → 0.17/0.12 | 1.39/1.26 → 0.17/0.12 | equal | lag + renderer noise |
| 5 | 4948 | 4/14/14 | 1.47/1.44 → 1.51/1.49 | 4.11/3.98 → 1.13/0.76 | 4.12/3.7 → 2.97/2.15 | equal | lag (grows to 14 passes; scene's cars follow rand, finding 3) |
| 6 | 4948 | 2/2/2 | 9.41/5.48 → 0.73/0.12 | 2.4/1.43 → 0.65/0.11 | 2.19/1.31 → 0.72/0.12 | equal | lag + renderer noise |
| 8 | 4948 | 2/2/2 | 3.4/0.65 → 0.42/0.08 | 1.13/0.76 → 0.42/0.08 | 0.9/0.44 → 0.42/0.08 | equal | lag + renderer noise |
| 9 | 4948 | 2/2/2 | 0.31/0.21 → 0.31/0.21 | 1.06/0.83 → 0.31/0.21 | 0.73/0.51 → 0.31/0.21 | equal | lag + renderer noise |
| 10 | 4948 | 2/2/2 | 2.03/0.06 → 0.44/0.04 | 0.54/0.13 → 0.44/0.04 | 1.3/0.85 → 0.45/0.04 | equal | lag + renderer noise |
| 11 | 4948 | 3/3/3 | 1.28/0.12 → 0.35/0.1 | 2.94/0.53 → 0.34/0.1 | 2.86/0.15 → 0.35/0.1 | equal | lag + renderer noise |
| 12 | 4948 | 2/2/2 | 0.52/0.12 → 0.52/0.12 | 0.71/0.3 → 0.52/0.12 | 1.24/0.75 → 0.52/0.12 | equal | lag + renderer noise |
| 13 | 4948 | 2/2/2 | 0.97/0.84 → 0.19/0.17 | 0.32/0.3 → 0.18/0.16 | 0.18/0.16 → 0.18/0.16 | equal | lag + renderer noise |
| 14 | 4948 | 2/2/2 | 0.58/0.52 → 0.07/0.06 | 0.07/0.06 → 0.07/0.06 | 0.12/0.11 → 0.07/0.06 | equal | lag + renderer noise |
| 15 | 4948 | 2/2/2 | 0.18/0.11 → 0.11/0.05 | 0.29/0.22 → 0.1/0.05 | 1.01/0.88 → 0.1/0.05 | equal | lag + renderer noise |
| 16 | 4948 | 2/2/2 | 1.7/0.88 → 0.76/0.07 | 0.87/0.18 → 0.75/0.07 | 0.75/0.07 → 0.75/0.07 | equal | lag + renderer noise |
| 17 | 4948 | 3/3/3 | 1.29/0.04 → 1.29/0.04 | 2.36/1.04 → 1.29/0.04 | 1.5/0.23 → 1.29/0.04 | equal | lag + renderer noise |
| 18 | 4948 | 2/2/2 | 2.18/0.95 → 1.09/0.07 | 5.34/1.35 → 1.29/0.28 | 1.78/0.66 → 1.31/0.28 | equal | lag (NPC turn uses the frame counter, finding 2) |
| 19 | 4948 | 2/2/2 | 0.25/0.2 → 0.25/0.2 | 0.25/0.2 → 0.24/0.19 | 1.09/0.89 → 0.24/0.2 | equal | lag + renderer noise |
| 20 | 4948 | 2/2/2 | 0.5/0.38 → 0.16/0.15 | 1.14/1.07 → 0.16/0.15 | 0.17/0.16 → 0.17/0.16 | equal | lag + renderer noise |
| 21 | 4948 | 2/2/2 | 0.8/0.68 → 0.07/0.01 | 0.55/0.36 → 0.07/0.01 | 0.07/0.01 → 0.07/0.01 | equal | lag + renderer noise |
| 22 | 4948 | 2/2/2 | 2.88/0.14 → 0.07/0.01 | 0.08/0.01 → 0.08/0.01 | 0.26/0.17 → 0.07/0.01 | equal | lag + renderer noise |
| 23 | 4948 | 2/2/2 | 0.47/0.16 → 0.26/0.16 | 0.49/0.08 → 0.26/0.06 | 0.95/0.55 → 0.26/0.06 | equal | lag + renderer noise |
| 24 | 4948 | 2/2/2 | 0.55/0.42 → 0.04/0.02 | 0.04/0.03 → 0.04/0.03 | 0.14/0.11 → 0.04/0.02 | equal | lag + renderer noise |
| 25 | 4948 | 2/2/2 | 0.44/0.18 → 0.44/0.18 | 1.17/0.76 → 0.45/0.18 | 0.9/0.5 → 0.44/0.17 | equal | lag + renderer noise |
| 26 | 4948 | 2/2/2 | 1.45/0.86 → 0.74/0.18 | 0.74/0.18 → 0.74/0.18 | 0.74/0.18 → 0.74/0.18 | equal | lag + noise; map tint (finding 1, 87 px) |
| 27 | 4948 | 2/2/2 | 2.46/1.19 → 0.58/0.12 | 0.58/0.12 → 0.58/0.12 | 0.69/0.22 → 0.59/0.12 | equal | lag + renderer noise |
| 28 | 4948 | 2/2/2 | 0.27/0.16 → 0.19/0.1 | 0.19/0.1 → 0.19/0.1 | 0.57/0.33 → 0.19/0.1 | equal | lag + renderer noise |
| 29 | 4948 | 2/2/4 | 1.04/0.24 → 0.2/0.0 | 11.86/5.04 → 0.23/0.03 | 0.0/0.0 → 0.0/0.0 | =, =, hp (lag) | lag; game over at +5,000 three passes later on the PC |
| 30 | 4948 | 2/2/2 | 1.26/0.14 → 1.18/0.06 | 1.17/0.07 → 1.17/0.07 | 1.64/0.42 → 1.16/0.06 | equal | lag + renderer noise |

"cd lag" is the PC's pass minus Redux's pass at the cd-anchored moment. "state" is stage, window, player x/y/z, yaw, hp and gmode;
the 250-pass state samples are also equal from the load to the end on every stage. Lined up by CD event, `rand_calls` is equal too on
26 of the 28 stages; same-pass `rand_calls` differences (stages 4, 6, 9, 14, 15, 18, 20, 28, 29) are the lag. Stages 5 and 18 are the
two exceptions (findings 2, 3).

**Renderer residual, measured with redux_gpucap at +5,000:** stages 0 (438 px), 3 (461), 17 (992), 26 (565) and 30 (894): "(b) Redux's
GPU on the captured words vs Redux running the game: MATCH" on all five, so the words are identical and the pixels are gpu_soft vs
Redux: mostly textured quads (GP0 2Ch) one to three steps apart (R11's dither) plus polygon edge pixels (R9), both acknowledged in
docs/pc-redux.md.

## Findings

1. **Real drawing difference: semi-transparent modulated texels brighter than 1Fh (stage 0's minimap, stage 26's map).** Redux draws
   the minimap's rooms lavender (165,165,231), the PC grey (165,165,173): blue only, 396 px on stage 0, the same at all three moments
   (87 px on stage 26's map quads). The quads are GP0 2Eh (textured, semi-transparent, modulated), colour C0C0C0h, mode 0 (B/2+F/2),
   4-bit texture, texels with the STP bit and blue near the maximum (30). gpu_soft (`modulate()`, src/pc/gpu/gpu_soft.c) saturates
   the modulated F at 31 and then blends: (12 + 31) >> 1 = 21 → 173. Redux halves the unsaturated product and saturates only the sum:
   (12 >> 1) + (30 · 192 >> 8) = 6 + 22 = 28 → 231. A second pixel pair (background blue about 10) fits the same rule. This is not
   an existing R item. **Proposed task (size S):** a pc-vram probe scene for semi-transparent modulated texels whose product exceeds
   1Fh in each blend mode, then a ruling: psx-spx silent → copy Redux (R15, at most ~40 lines in gpu_soft.c plus the scene and acks),
   psx-spx contradicting → an acknowledged deviation.
   **Done (task gpusat1): R15** (`docs/pc-redux.md`, "What Redux does": psx-spx is silent on the order, Redux's rule copied into
   `gpu_soft`). The same cards and moments again (`redux_gpucap`, gpu_soft against Redux's GPU on the PC's captured words, Redux's
   GPU reproducing Redux's own picture): stage 0 at +5,000 438 → **42 px** (the minimap's 2Eh quads 396 → 0; the 42 are 2Ch R9/R11
   noise), stage 26 at +5,000 565 → **469 px** (the map's 2Eh quads 87 → 0, and 9 px of a 38h quad under them; 449 on 2Ch,
   19 on 24h, 1 on 2Ah left).
2. **Stage 18: the walking NPC's path follows the frame counter (lag-caused).** Lag-aligned (+2 passes) `rand_calls` are equal up to
   Redux pass 5376, then drift (+57 by 5500, +292 by 8500), and at +1,500/+5,000 the NPC stands at another place and pose (redux_gpucap:
   187 px, in the words, so game state). Cause: st12 `func_801063F8` sets the NPC's turn speed to
   `((rand() * the halfword at scratchpad +2) & 0xF) - 8) * 4`, and that halfword is the game's pass counter. At the same `rand()` call
   (the 13th, same rand value on both sides) Redux's counter is 5058 and the PC's 5060: the CD lag. So the NPC turns differently from
   its first step, collides elsewhere (`func_8004B414` returns 0x403 on the PC, 0 on Redux, at call 674), and the extra
   collision branches change the rand count. No separate fault; it goes away with the CD lag.
3. **Stage 5 (Continue lands in a scene): lag grows to 14 passes.** The lag grows from 4 to 14 passes by CD request 27 (the cdlag2
   late finishes). The sky follows the pass count and matches when pass-aligned; the Servbots at +300 match at PC +2; the cars at
   +5,000 differ (other vehicles and places) because the scene calls rand 4 times a pass and the PC has made 22 more calls by request
   27 (20-40 ahead after). Lag-caused; a re-run gives the same.
4. **Stage 29 at +5,000: game over on both sides, the PC 3 passes later** (Redux: stage 7, hp 0 at pass 9948; the PC reaches the same
   state with its cd lag of 4 at that moment). Lag-shaped.

Findings 2-4 need nothing beyond what the CD-finish timing work already proposes (docs/emulator.md, "what a timing model needs"):
the PC's late CD finishes are the single cause of every state difference seen here.
