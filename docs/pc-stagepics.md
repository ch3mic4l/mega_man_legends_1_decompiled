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
- **Acceptance rule (the pc-frame rule, `tools/pc/frame_run.py`, `config/pc_frame_acknowledged.yaml`).** Every pixel of the 320x240
  picture is compared exactly. **MATCH** = no pixel differs. **ACK** = the differing pixels are covered by a justified
  acknowledgement that names their cause and their exact count (a changed count is a difference). Anything else is **unexpected**.
  This task adds no acknowledgement, so every moment that is not a MATCH is unexpected; the classes below say what is known about it.
  The r1 percentages and the "differs by more than 24 in some channel" share are diagnostics only, never a tolerance.
- **Lag.** A difference that disappears when the PC picture is taken at the cd-anchored moment (or 2-4 passes later) is
  **lag-shaped**; the exact pixel counts at the same pass and at the cd-anchored moment are both in the table.
- **Attribution (review fix).** Every cd-anchored moment of every stage was split again with `tools/pc/redux_gpucap.py` on the
  current gpu_soft (with R15 and its lone-pixel rule): the PC's GPU words captured at the moment and replayed through gpu_soft and
  through Redux's GPU. "gpu_soft vs Redux's GPU on the same words" is the **renderer** part; "Redux's GPU on the words vs Redux's
  picture" is the part **above the GPU** (the game handed the GPUs different words or VRAM). A renderer residual is *demonstrated
  to be the renderer*, but that is not an attribution to an acknowledged R item: R9 (the 16.16 fit: edge pixels, a texel one off)
  and R11 (no dither on flat-modulated polygons) are the likely classes, and no pixel has been matched to one of them yet.

## Results

Summary (review fix): **no moment is ACK, and only stage 29 at +5,000 is a MATCH** (game over on both sides). Under the pc-frame rule
every other moment is unexpected. What is known: on 26 stages the whole cd-aligned difference is the **renderer** on identical
words at all three moments (redux_gpucap; 30 to 992 px, steady over the moments), and on stages 5 and 18 part of it is **above the
GPU**, from the CD lag (findings 2, 3). No state difference that is not the CD lag. One drawing fault (finding 1, R15) is fixed;
the renderer residuals are not attributed to R items and stay an open finding (finding 5).

| stage | cd lag | r1: same pass → cd-aligned, px | now, cd-aligned: PC vs Redux px | of it, gpu_soft vs Redux's GPU on the same words | Redux's GPU on the words vs Redux's picture | state (lag-aligned) | class under the rule |
|---|---|---|---|---|---|---|---|
| 0 | 3/3/3 | 1733 → 433 / 1738 → 434 / 1449 → 438 | 37 / 38 / 42 | 37 / 38 / 42 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 3 | 3/3/3 | 461 → 461 / 1371 → 465 / 1327 → 461 | 461 / 465 / 461 | 461 / 465 / 461 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 4 | 2/2/2 | 241 → 135 / 642 → 132 / 1071 → 133 | 135 / 132 / 133 | 135 / 132 / 133 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 5 | 4/14/14 | 1129 → 1157 / 3155 → 869 / 3161 → 2278 | 1157 / 869 / 2278 | 63 / 77 / 63 | 1098 / 792 / 2215 | equal | unexpected: renderer + **above the GPU** (finding 3, lag-caused) |
| 6 | 2/2/2 | 7228 → 559 / 1842 → 502 / 1683 → 551 | 249 / 248 / 251 | 249 / 248 / 251 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 8 | 2/2/2 | 2611 → 326 / 866 → 323 / 692 → 324 | 326 / 323 / 324 | 326 / 323 / 324 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 9 | 2/2/2 | 235 → 235 / 817 → 238 / 562 → 238 | 151 / 154 / 154 | 151 / 154 / 154 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 10 | 2/2/2 | 1557 → 340 / 415 → 341 / 998 → 342 | 340 / 341 / 342 | 340 / 341 / 342 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 11 | 3/3/3 | 981 → 267 / 2259 → 262 / 2199 → 265 | 267 / 262 / 265 | 267 / 262 / 265 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 12 | 2/2/2 | 401 → 401 / 547 → 398 / 952 → 403 | 401 / 398 / 403 | 401 / 398 / 403 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 13 | 2/2/2 | 744 → 145 / 248 → 139 / 139 → 139 | 145 / 139 / 139 | 145 / 139 / 139 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 14 | 2/2/2 | 444 → 57 / 55 → 55 / 94 → 55 | 55 / 53 / 53 | 55 / 53 / 53 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 15 | 2/2/2 | 137 → 86 / 222 → 80 / 772 → 79 | 86 / 80 / 79 | 86 / 80 / 79 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 16 | 2/2/2 | 1307 → 580 / 670 → 575 / 574 → 574 | 580 / 575 / 574 | 580 / 575 / 574 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 17 | 3/3/3 | 992 → 992 / 1815 → 990 / 1149 → 992 | 992 / 990 / 992 | 992 / 990 / 992 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 18 | 2/2/2 | 1674 → 839 / 4098 → 989 / 1369 → 1005 | 839 / 989 / 1005 | 821 / 806 / 818 | 18 / 183 / 187 | equal | unexpected: renderer + **above the GPU** (finding 2, lag-caused) |
| 19 | 2/2/2 | 192 → 192 / 189 → 184 / 834 → 188 | 190 / 182 / 186 | 190 / 182 / 186 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 20 | 2/2/2 | 382 → 125 / 874 → 126 / 132 → 132 | 39 / 40 / 46 | 39 / 40 / 46 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 21 | 2/2/2 | 616 → 53 / 422 → 52 / 56 → 56 | 53 / 52 / 56 | 53 / 52 / 56 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 22 | 2/2/2 | 2212 → 55 / 59 → 59 / 197 → 57 | 55 / 59 / 57 | 55 / 59 / 57 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 23 | 2/2/2 | 359 → 198 / 378 → 202 / 731 → 198 | 198 / 202 / 198 | 198 / 202 / 198 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 24 | 2/2/2 | 419 → 30 / 34 → 34 / 104 → 32 | 30 / 34 / 32 | 30 / 34 / 32 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 25 | 2/2/2 | 338 → 338 / 896 → 342 / 695 → 336 | 338 / 342 / 336 | 338 / 342 / 336 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 26 | 2/2/2 | 1113 → 570 / 565 → 565 / 565 → 565 | 474 / 469 / 469 | 474 / 469 / 469 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 27 | 2/2/2 | 1890 → 449 / 447 → 447 / 533 → 450 | 449 / 447 / 450 | 449 / 447 / 450 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 28 | 2/2/2 | 209 → 149 / 149 → 149 / 438 → 148 | 149 / 149 / 148 | 149 / 149 / 148 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |
| 29 | 2/2/4 | 797 → 150 / 9106 → 177 / 0 → 0 | 150 / 177 / 0 | 150 / 177 / 0 | 0 / 0 / 0 | =, =, hp (lag) | +300, +1,500 unexpected (renderer); +5,000 **MATCH** |
| 30 | 2/2/2 | 971 → 909 / 899 → 899 / 1263 → 894 | 909 / 899 / 894 | 909 / 899 / 894 | 0 / 0 / 0 | equal | unexpected: renderer only, not attributed |

"cd lag" is the PC's pass minus Redux's pass at the cd-anchored moment. "r1" are the exact counts of the r1 run (gpu_soft before
R15): the same pass, then the cd-anchored moment. "now" is the cd-anchored moment again with the current gpu_soft (redux_gpucap's
own game run on the same card and presses; its PC picture equals the replay). The three columns of "now" are not additive (a pixel
can be in both parts). "state" is stage, window, player x/y/z, yaw, hp and gmode; the 250-pass state samples are also equal from
the load to the end on every stage. Lined up by CD event, `rand_calls` is equal too on 26 of the 28 stages; same-pass `rand_calls`
differences (stages 4, 6, 9, 14, 15, 18, 20, 28, 29) are the lag. Stages 5 and 18 are the two exceptions (findings 2, 3).

**What the renderer residuals are made of** (redux_gpucap's primitive list for the differing pixels, all moments): textured quads
(GP0 2Ch) on every stage, textured triangles (24h) on 22, the semi-transparent textured quads (2Eh) on stages 11, 23, 28 and 29
(after R15), and one Gouraud textured quad (38h) on stage 5. The steps are not all R11-sized: at +5,000 between 6 and 134 px per
stage differ by more than 4 steps in some channel (maximum channel difference 247, stages 4 and 28), which fits a texel one off (R9's
class) but is not shown to be it.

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
   GPU reproducing Redux's own picture): stage 0 at +5,000 438 → **42 px** (the minimap's 2Eh quads 396 → 0; the 42 are on 2Ch quads, renderer,
   not attributed), stage 26 at +5,000 565 → **469 px** (the map's 2Eh quads 87 → 0, and 9 px of a 38h quad under them; 449 on 2Ch,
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

5. **Unresolved: the renderer residuals are not attributed (review fix).** On every stage but 29 at +5,000 the cd-aligned picture
   differs by 30 to 992 px that redux_gpucap shows to be gpu_soft against Redux's GPU on the same words (table). Under the pc-frame
   rule they stay unexpected until each pixel is matched to an acknowledged R item (then an acknowledgement with its exact count) or
   becomes a new R item. **Proposed task (size M):** for the 84 captured scenes (`build/pc/sp1/gcap2/`, game data, local), replay the
   words through gpu_soft variants that each switch one acknowledged rule to Redux's behaviour (R9's fit, R11's dither on
   flat-modulated polygons) and count the pixels each variant removes; the rest (first suspects: the >4-step pixels on 2Ch/24h, the
   2Eh pixels of stages 11, 23, 28, 29) gets a probe scene and a ruling, as R15 did.

Findings 2-4 need nothing beyond what the CD-finish timing work already proposes (docs/emulator.md, "what a timing model needs"):
the PC's late CD finishes are the single cause of every state difference seen here.
