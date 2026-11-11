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
  picture" is the part **above the GPU** (the game handed the GPUs different words or VRAM). Task rendres1 then attributed every
  renderer pixel: **all of them are R9** (the texture coordinate Redux samples at ties), none R11 (section "Renderer attribution").
  Task r9rule1 derived and applied R9's rule: 25,810 → 40 px, all R16 (section "The R9 rule").

## Results

**Re-run after R9's rule (task gpuquad1): 64 of the 84 moments MATCH, 14 differ only by R16 (35 px), stages 5 and 18 by the
CD lag (+5 R16 px); section "The table re-run with R9's rule".** The table below is the r1 / rendres1 measurement.

Summary (review fix): **no moment is ACK, and only stage 29 at +5,000 is a MATCH** (game over on both sides). Under the pc-frame rule
every other moment is unexpected. What is known: on 26 stages the whole cd-aligned difference is the **renderer** on identical
words at all three moments (redux_gpucap; 30 to 992 px, steady over the moments), and on stages 5 and 18 part of it is **above the
GPU**, from the CD lag (findings 2, 3). No state difference that is not the CD lag. One drawing fault (finding 1, R15) is fixed;
the renderer residuals are now attributed, every pixel to R9 (finding 5, task rendres1); no acknowledgement is written yet, so the
class stays "unexpected" under the rule until one is.

| stage | cd lag | r1: same pass → cd-aligned, px | now, cd-aligned: PC vs Redux px | of it, gpu_soft vs Redux's GPU on the same words | Redux's GPU on the words vs Redux's picture | state (lag-aligned) | class under the rule |
|---|---|---|---|---|---|---|---|
| 0 | 3/3/3 | 1733 → 433 / 1738 → 434 / 1449 → 438 | 37 / 38 / 42 | 37 / 38 / 42 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 3 | 3/3/3 | 461 → 461 / 1371 → 465 / 1327 → 461 | 461 / 465 / 461 | 461 / 465 / 461 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 4 | 2/2/2 | 241 → 135 / 642 → 132 / 1071 → 133 | 135 / 132 / 133 | 135 / 132 / 133 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 5 | 4/14/14 | 1129 → 1157 / 3155 → 869 / 3161 → 2278 | 1157 / 869 / 2278 | 63 / 77 / 63 | 1098 / 792 / 2215 | equal | unexpected: renderer (all R9) + **above the GPU** (finding 3, lag-caused) |
| 6 | 2/2/2 | 7228 → 559 / 1842 → 502 / 1683 → 551 | 249 / 248 / 251 | 249 / 248 / 251 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 8 | 2/2/2 | 2611 → 326 / 866 → 323 / 692 → 324 | 326 / 323 / 324 | 326 / 323 / 324 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 9 | 2/2/2 | 235 → 235 / 817 → 238 / 562 → 238 | 151 / 154 / 154 | 151 / 154 / 154 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 10 | 2/2/2 | 1557 → 340 / 415 → 341 / 998 → 342 | 340 / 341 / 342 | 340 / 341 / 342 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 11 | 3/3/3 | 981 → 267 / 2259 → 262 / 2199 → 265 | 267 / 262 / 265 | 267 / 262 / 265 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 12 | 2/2/2 | 401 → 401 / 547 → 398 / 952 → 403 | 401 / 398 / 403 | 401 / 398 / 403 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 13 | 2/2/2 | 744 → 145 / 248 → 139 / 139 → 139 | 145 / 139 / 139 | 145 / 139 / 139 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 14 | 2/2/2 | 444 → 57 / 55 → 55 / 94 → 55 | 55 / 53 / 53 | 55 / 53 / 53 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 15 | 2/2/2 | 137 → 86 / 222 → 80 / 772 → 79 | 86 / 80 / 79 | 86 / 80 / 79 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 16 | 2/2/2 | 1307 → 580 / 670 → 575 / 574 → 574 | 580 / 575 / 574 | 580 / 575 / 574 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 17 | 3/3/3 | 992 → 992 / 1815 → 990 / 1149 → 992 | 992 / 990 / 992 | 992 / 990 / 992 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 18 | 2/2/2 | 1674 → 839 / 4098 → 989 / 1369 → 1005 | 839 / 989 / 1005 | 821 / 806 / 818 | 18 / 183 / 187 | equal | unexpected: renderer (all R9) + **above the GPU** (finding 2, lag-caused) |
| 19 | 2/2/2 | 192 → 192 / 189 → 184 / 834 → 188 | 190 / 182 / 186 | 190 / 182 / 186 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 20 | 2/2/2 | 382 → 125 / 874 → 126 / 132 → 132 | 39 / 40 / 46 | 39 / 40 / 46 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 21 | 2/2/2 | 616 → 53 / 422 → 52 / 56 → 56 | 53 / 52 / 56 | 53 / 52 / 56 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 22 | 2/2/2 | 2212 → 55 / 59 → 59 / 197 → 57 | 55 / 59 / 57 | 55 / 59 / 57 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 23 | 2/2/2 | 359 → 198 / 378 → 202 / 731 → 198 | 198 / 202 / 198 | 198 / 202 / 198 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 24 | 2/2/2 | 419 → 30 / 34 → 34 / 104 → 32 | 30 / 34 / 32 | 30 / 34 / 32 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 25 | 2/2/2 | 338 → 338 / 896 → 342 / 695 → 336 | 338 / 342 / 336 | 338 / 342 / 336 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 26 | 2/2/2 | 1113 → 570 / 565 → 565 / 565 → 565 | 474 / 469 / 469 | 474 / 469 / 469 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 27 | 2/2/2 | 1890 → 449 / 447 → 447 / 533 → 450 | 449 / 447 / 450 | 449 / 447 / 450 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 28 | 2/2/2 | 209 → 149 / 149 → 149 / 438 → 148 | 149 / 149 / 148 | 149 / 149 / 148 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |
| 29 | 2/2/4 | 797 → 150 / 9106 → 177 / 0 → 0 | 150 / 177 / 0 | 150 / 177 / 0 | 0 / 0 / 0 | =, =, hp (lag) | +300, +1,500 unexpected (renderer, all R9); +5,000 **MATCH** |
| 30 | 2/2/2 | 971 → 909 / 899 → 899 / 1263 → 894 | 909 / 899 / 894 | 909 / 899 / 894 | 0 / 0 / 0 | equal | unexpected: renderer only, all R9 |

"cd lag" is the PC's pass minus Redux's pass at the cd-anchored moment. "r1" are the exact counts of the r1 run (gpu_soft before
R15): the same pass, then the cd-anchored moment. "now" is the cd-anchored moment again with the current gpu_soft (redux_gpucap's
own game run on the same card and presses; its PC picture equals the replay). The three columns of "now" are not additive (a pixel
can be in both parts). "state" is stage, window, player x/y/z, yaw, hp and gmode; the 250-pass state samples are also equal from
the load to the end on every stage. Lined up by CD event, `rand_calls` is equal too on 26 of the 28 stages; same-pass `rand_calls`
differences (stages 4, 6, 9, 14, 15, 18, 20, 28, 29) are the lag. Stages 5 and 18 are the two exceptions (findings 2, 3).

**What the renderer residuals are made of** (redux_gpucap's primitive list for the differing pixels, all moments): textured quads
(GP0 2Ch) on every stage, textured triangles (24h) on 22, the semi-transparent textured quads (2Eh) on stages 11, 23, 28 and 29
(after R15), and one Gouraud textured quad (38h) on stage 5. The steps are not all R11-sized: at +5,000 between 6 and 134 px per
stage differ by more than 4 steps in some channel (maximum channel difference 247, stages 4 and 28). Task rendres1 showed that every
one of them, the large steps and the 2Eh pixels included, comes from a texel one off: R9 (next section).

## Renderer attribution (task rendres1)

Task m7-rendres1 r1 (lane swfix, 2026-11-11) took the 84 captured scenes of the table (`build/pc/sp1/gcap2/`) and lane3's four P9
GPU captures (p9pics1: boss, flight, tree, scene 2; copied to `build/pc/rendres1/p9/`; game data, never committed) and replayed
each through gpu_soft and variants of it, comparing the displayed 320x240 area in 15-bit colour against Redux's GPU on the same
words. The harness compiles `gpu_soft.c` with probes (scratch, not committed); `gpu_soft` itself is unchanged by this task.

- **R11 variant** (no dither on flat-modulated polygons, Redux's behaviour): removes **0 px** on all 88. No differing pixel belongs
  to a flat polygon with dither on.
- **Coverage**: every primitive recoloured with a colour of its own (uploads zeroed, fills white, dither off) and drawn on both GPUs:
  the primitive-ID pictures are identical on all 88 scenes over the whole VRAM. Every pixel is drawn by the same primitive on both
  sides (P9 tree's command 1311, raw vertices (-243,740), (74,589), (-328,1023), (156,1023), included: draw offset and signed wrap
  agree).
- **R9 oracle** (Redux's texture coordinates): each textured primitive that touches a differing pixel was drawn alone on Redux, raw
  and opaque, with its own E2-E5 and vertices, over a 15-bit texture whose texel at (u,v) is `u | v<<8`, so Redux's VRAM records the
  (u,v) it sampled at each pixel (157 + 20 + 9 + 12 batch scenes). The replay then gives each of those primitives Redux's (u,v)
  instead of its own and keeps everything else of gpu_soft (texel and CLUT fetch, modulation, blend, mask, dither). With the drawing
  primitives alone: 25,810 → 760 px; adding the layers under them (a blended 2Eh/2Ah over a texel that was itself one off): 70;
  adding the later textured primitives whose transparent texel (0000h) lets the pixel through on one side only: 24; with every
  textured primitive that visits the pixel: **0 on all 88**. Every renderer pixel is R9.
- **The ">4-step" and 2Eh suspects** are R9: a texel one off in a 4-bit texture can be any other colour (up to 247 in a channel); the
  2Eh pixels of stages 11, 23, 28, 29 and the 2Ah pixels of P9 scene 2 are a blend over a background whose texel was one off, or a
  semi-transparent texel one off itself. P9 boss's 26h pixels are the same.

| stage | before: gpu_soft vs Redux's GPU, px (+300 / +1,500 / +5,000) | R11 variant | R9 oracle, drawing primitive only | R9 oracle, every layer | GP0 command of the differing pixels (+300) |
|---|---|---|---|---|---|
| 0 | 37 / 38 / 42 | 37 / 38 / 42 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 36, 24h 1 |
| 3 | 461 / 465 / 461 | 461 / 465 / 461 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 459, 24h 2 |
| 4 | 135 / 132 / 133 | 135 / 132 / 133 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 133, 24h 2 |
| 5 | 63 / 77 / 63 | 63 / 77 / 63 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 63 |
| 6 | 249 / 248 / 251 | 249 / 248 / 251 | 2 / 1 / 1 | 0 / 0 / 0 | 2Ch 247, 2Eh 2 |
| 8 | 326 / 323 / 324 | 326 / 323 / 324 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 325, 24h 1 |
| 9 | 151 / 154 / 154 | 151 / 154 / 154 | 1 / 1 / 1 | 0 / 0 / 0 | 2Ch 148, 24h 2, 2Ah 1 |
| 10 | 340 / 341 / 342 | 340 / 341 / 342 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 338, 24h 2 |
| 11 | 267 / 262 / 265 | 267 / 262 / 265 | 65 / 60 / 63 | 0 / 0 / 0 | 2Ch 195, 2Eh 72 |
| 12 | 401 / 398 / 403 | 401 / 398 / 403 | 2 / 2 / 2 | 0 / 0 / 0 | 2Ch 401 |
| 13 | 145 / 139 / 139 | 145 / 139 / 139 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 141, 64h 2, 24h 2 |
| 14 | 55 / 53 / 53 | 55 / 53 / 53 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 55 |
| 15 | 86 / 80 / 79 | 86 / 80 / 79 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 85, 24h 1 |
| 16 | 580 / 575 / 574 | 580 / 575 / 574 | 1 / 1 / 1 | 0 / 0 / 0 | 2Ch 579, 24h 1 |
| 17 | 992 / 990 / 992 | 992 / 990 / 992 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 992 |
| 18 | 821 / 806 / 818 | 821 / 806 / 818 | 1 / 1 / 1 | 0 / 0 / 0 | 2Ch 821 |
| 19 | 190 / 182 / 186 | 190 / 182 / 186 | 1 / 1 / 1 | 0 / 0 / 0 | 2Ch 189, 2Ah 1 |
| 20 | 39 / 40 / 46 | 39 / 40 / 46 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 39 |
| 21 | 53 / 52 / 56 | 53 / 52 / 56 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 50, 24h 2, 2Eh 1 |
| 22 | 55 / 59 / 57 | 55 / 59 / 57 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 55 |
| 23 | 198 / 202 / 198 | 198 / 202 / 198 | 65 / 69 / 65 | 0 / 0 / 0 | 2Eh 105, 2Ch 92, 24h 1 |
| 24 | 30 / 34 / 32 | 30 / 34 / 32 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 30 |
| 25 | 338 / 342 / 336 | 338 / 342 / 336 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 337, 24h 1 |
| 26 | 474 / 469 / 469 | 474 / 469 / 469 | 1 / 1 / 1 | 0 / 0 / 0 | 2Ch 472, 2Ah 1, 24h 1 |
| 27 | 449 / 447 / 450 | 449 / 447 / 450 | 0 / 0 / 0 | 0 / 0 / 0 | 2Ch 447, 24h 2 |
| 28 | 149 / 149 / 148 | 149 / 149 / 148 | 19 / 21 / 21 | 0 / 0 / 0 | 2Ch 139, 2Eh 10 |
| 29 | 150 / 177 / 0 | 150 / 177 / 0 | 150 / 123 / 0 | 0 / 0 / 0 | 2Eh 150 |
| 30 | 909 / 899 / 894 | 909 / 899 / 894 | 1 / 1 / 1 | 0 / 0 / 0 | 2Ch 909 |
| P9 boss | 20 | 20 | 10 | 0 | 26h 11, 2Ch 7, 24h 2 |
| P9 flight | 4 | 4 | 0 | 0 | 2Ch 4 |
| P9 tree | 571 | 571 | 1 | 0 | 2Ch 571 |
| P9 scene 2 | 974 | 974 | 0 | 0 | 2Ch 914, 2Ah 60 |
| **total (88)** | **25810** | 25810 | 760 | **0** | |

"before" is the renderer column of the table above (redux_gpucap) plus the four P9 captures (lane3's counts: 20, 4, 571, 974); they
are gpu_soft's counts today, since no rule changed. P9 rows are single moments.

**Ruling.** psx-spx: "The GPU supports only linear interpolations for rendering" and "Quads are internally processed as two
triangles, the first consisting of vertices 1,2,3, and the second of vertices 2,3,4"; it says nothing on the precision or rounding of
u/v. Silent, so Redux's rule is to be copied (R9), but no rule found reproduces it (`docs/pc-redux.md`, R9: the probes of this task
and what they rule out). The 25,810 px stay **acknowledged under R9** with the exact counts above.

## The R9 rule (task r9rule1)

Task m7-r9rule1 r1 (lane swfix, 2026-11-11) derived Redux's interpolation rule from Redux's output alone (UV-ID and Gouraud probe
scenes; the closed form is in `docs/pc-redux.md`, R9) and applied it in `gpu_soft`. The same 88 scenes, replayed through
`pc_gpusoft --play-scenes` against the same Redux pictures: **25,810 → 40 px**. Every one of the 40 is **R16**, Redux drawing a quad's
triangle 1-2-3 before 0-1-2 where the two overlap (psx-spx gives the other order; kept, `docs/pc-redux.md` R16): with Redux's order
all 88 are 0 px. rendres1's UV-ID replays of the stage primitives agree (49 px in psx-spx's order, 0 in Redux's). Three stage-21
pixels (one per moment) came from a sliver triangle; they led to the ±1000h floor of R9's `longest` (`docs/pc-redux.md`, R9).



## The table re-run with R9's rule (task gpuquad1)

Task m7-gpuquad1 r1 (lane swfix, 2026-11-11) re-ran the cd-aligned table with the current `gpu_soft` (R9's rule, and the
whole-quad size rule of the same task, which changes none of these pictures). The game code is unchanged and every capture is exact
(the replay's VRAM hash equals the game run's), so the PC's picture at each moment is the capture replayed through
`pc_gpusoft --play-scenes`; it is compared with Redux's picture of the same card, presses and cd-anchored moment (the
`--redux-picture` of the table above) and with Redux's GPU on the same words. A scratch build with Redux's quad triangle order
(R16 reversed, never committed) splits the renderer part. Exact px of the 320×240 display area:

| stage | PC vs Redux, cd-aligned px (+300 / +1,500 / +5,000) | of it gpu_soft vs Redux's GPU (all R16) | Redux's GPU on the words vs Redux's picture | in Redux's quad order | class under the rule |
|---|---|---|---|---|---|
| 0 | 0 / 0 / 3 | 0 / 0 / 3 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH / MATCH / R16 |
| 3 | 0 / 3 / 0 | 0 / 3 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH / R16 / MATCH |
| 4 | 0 / 1 / 0 | 0 / 1 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH / R16 / MATCH |
| 5 | 1098 / 797 / 2215 | 0 / 5 / 0 | 1098 / 792 / 2215 | 1098 / 792 / 2215 | lag / lag+R16 / lag |
| 6 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 8 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 9 | 0 / 3 / 0 | 0 / 3 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH / R16 / MATCH |
| 10 | 1 / 1 / 4 | 1 / 1 / 4 | 0 / 0 / 0 | 0 / 0 / 0 | R16 / R16 / R16 |
| 11 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 12 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 13 | 3 / 0 / 0 | 3 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | R16 / MATCH / MATCH |
| 14 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 15 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 16 | 3 / 0 / 0 | 3 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | R16 / MATCH / MATCH |
| 17 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 18 | 18 / 183 / 187 | 0 / 0 / 0 | 18 / 183 / 187 | 18 / 183 / 187 | lag / lag / lag |
| 19 | 0 / 0 / 3 | 0 / 0 / 3 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH / MATCH / R16 |
| 20 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 21 | 1 / 0 / 0 | 1 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | R16 / MATCH / MATCH |
| 22 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 23 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 24 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 25 | 0 / 3 / 0 | 0 / 3 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH / R16 / MATCH |
| 26 | 3 / 0 / 0 | 3 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | R16 / MATCH / MATCH |
| 27 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 28 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| 29 | 3 / 0 / 0 | 3 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | R16 / MATCH / MATCH |
| 30 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | MATCH (all three) |
| P9 boss | - | 0 | - | - | renderer MATCH |
| P9 flight | - | 0 | - | - | renderer MATCH |
| P9 tree | - | 0 | - | - | renderer MATCH |
| P9 scene 2 | - | 0 | - | - | renderer MATCH |
| **total (84 / 4)** | **4533** | **40** | 4493 | 4493 | 64 MATCH, 14 R16 only |

**64 of the 84 moments MATCH** (r1: 1, stage 29 at +5,000). **14 differ only by R16** (1 to 4 px each, 35 px; 0 in Redux's quad
order). Stages **5 and 18** keep their part above the GPU (findings 2 and 3, the CD lag: 4,493 px, the same counts as before), and
stage 5 at +1,500 has 5 R16 px on top. No other residual: every renderer pixel is R16, every other pixel is the lag. The four P9
captures are 0 px against Redux's GPU in either order.

Acknowledgements: these 84 moments are not `make pc-frame` moments (`config/pc_frame_moments.yaml` holds the 13 boot moments), so
`config/pc_frame_acknowledged.yaml` has no entry for them to change; `make pc-frame` after this task gives the same 13 results
(8 match, 5 acknowledged, unchanged counts). Writing the 20 non-MATCH moments as acknowledgements (14 under R16, 6 under timing)
needs them to become pc-frame moments first (card + presses per stage), a separate task.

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
   R9 since rendres1), stage 26 at +5,000 565 → **469 px** (the map's 2Eh quads 87 → 0, and 9 px of a 38h quad under them; 449 on 2Ch,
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

5. **The renderer residuals (review fix; attributed by task rendres1: all R9, section "Renderer attribution").** On every stage but 29 at +5,000 the cd-aligned picture
   differs by 30 to 992 px that redux_gpucap shows to be gpu_soft against Redux's GPU on the same words (table). Under the pc-frame
   rule they stay unexpected until each pixel is matched to an acknowledged R item (then an acknowledgement with its exact count) or
   becomes a new R item. **Proposed task (size M):** for the 84 captured scenes (`build/pc/sp1/gcap2/`, game data, local), replay the
   words through gpu_soft variants that each switch one acknowledged rule to Redux's behaviour (R9's fit, R11's dither on
   flat-modulated polygons) and count the pixels each variant removes; the rest (first suspects: the >4-step pixels on 2Ch/24h, the
   2Eh pixels of stages 11, 23, 28, 29) gets a probe scene and a ruling, as R15 did.
   **Done (rendres1):** R11 removes 0 px; Redux's own (u,v) removes all 25,810 (the four P9 captures included). Two tasks are
   proposed: **R9 row start (M)**: derive the per-row start of Redux's u/v (with our x step 8,847 of 8,857 probe rows admit one
   start; the start is what differs), copy it, re-run these 88 scenes and the R9 pc-vram scenes; **frame acks (S)**: once R9's counts
   are final, acknowledgements in `config/pc_frame_acknowledged.yaml` with the exact counts, so these moments become ACK.
   **Done (r9rule1):** R9's rule is derived and applied: 25,810 → 40 px, all R16 (quad triangle order, psx-spx kept); section
   "The R9 rule". The frame acks (S) now carry R16 counts of 0 to 5 px a moment instead of R9's.
   **Re-run (gpuquad1):** the cd-aligned table with R9's rule: 64 of 84 moments MATCH, 14 R16 only, stages 5 and 18 the lag
   (section "The table re-run with R9's rule").

Findings 2-4 need nothing beyond what the CD-finish timing work already proposes (docs/emulator.md, "what a timing model needs"):
the PC's late CD finishes are the single cause of every state difference seen here.
