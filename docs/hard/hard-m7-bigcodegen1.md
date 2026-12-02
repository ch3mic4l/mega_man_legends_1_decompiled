# m7-bigcodegen1: main func_80038894 (2,616 B, FUNCTIONAL)

2026-11-19, lane farmhits (mml-coder), base `7b0ce73eb`. The scene camera's step in
`src/main/game_80037534.c`. Goal: fix the codegen outside the undefined fourth vector word.

**How we measured.** The function's `#ifdef NON_MATCHING` was switched to `#if 1` in the real
build, then `ninja` was run on the object, then `tools/diff.py func_80038894` (the linked diff,
by name). `--nonmatching` was not used: it reports false immediate diffs (208 lines at the
start, against 160 linked). Each row is the figure after that step, which keeps the steps
before it. The body is FUNCTIONAL throughout. Each figure has the `vec[3]` store except the
"vec[3] unset" rows.

| Step | Lines | Bytes (ours / asm) |
|---|---:|---:|
| start (`--nonmatching`, false immediates) | 208 | 2628 / 2616 |
| start (linked) | 160 | 2628 / 2616 |
| Camera_yaw_distance called with a second argument (+0x10 in a1, as the asm loads) | 162 | 2632 / 2616 |
| +0x10 stored in each arm of the follow | 176 | 2628 / 2616 |
| one variable for the speed and the yaw distance | 176 | 2628 / 2616 |
| the tail's six blended results as block locals | 122 | 2624 / 2616 |
| a block local for the blended yaw | 91 | 2624 / 2616 |
| the follow macro's stores through struct fields (`cam->home.w[i]`) | 61 | 2620 / 2616 |
| case 4's wrap (`goal - 0x1000`) as a block local | 35 | 2620 / 2616 |
| the short way round as Camera_yaw_distance's near/far pair (`near` before the branch) | 28 | 2620 / 2616 |
| the speed as `x >= 0 ? x : -x` (`move v1,v0` in the delay slot) | **26** | 2620 / 2616 |
| *vec[3] unset (measure only, UB on PC)* | 14 | 2616 / 2616 |
| *vec[3] unset + the whole block typed (CameraWork fields, `CAM_TARGET()` as `StgMove`)* | 14 | 2616 / 2616 |

Each 26-line state is the committed body. On PC and on PS1 `vec[3] = 0` stays.

## Tried and dropped (figure on the state named)

| Form | Lines |
|---|---:|
| a ternary / re-read / three other abs forms (61-line state) | 61 each |
| the goal word function-wide for the speed load (61-line state) | 70 |
| a block-local turn value (61-line state) | 61 |
| the short way's comparisons reversed (35-line state) | 35 (score 914 against 614) |
| abs forms retried on the 28-line state | 39 / 28 / 28 / 31 / 27 |
| the blend's fade and second weight both written at each use (14-line state) | 112 |
| the second weight in a temp at each use (14-line state) | 96 |
| the vector in the inner block / narrower locals (14-line state) | 14 |

## What is left: the frame (0x30 against 0x40) and vec[3]

Ours: `vars= 24` (the vector's 16 B and one 8 B slot), frame 0x30. Asm: frame 0x40, ra at
0x3C, s0 at 0x38, the vector at 0x10. That is 16 B more locals that no instruction reads or
writes.

- Isolated probes (an s8 `+=` on a struct byte, `++`, a sign-tested sum, two of them) do not
  add a slot. The greg dump shows no spill for an extra slot either: the `Spilling reg 12/65`
  lines are reload's MD/LO class needs for the multiply (insn 198) and an add (232).
- `s32 vec[8]` (measure only) gives the asm's frame. What is left are 8 relocation-name lines:
  the asm names D_800A395C/5E/5D where our struct access writes Camera_work+4/+6/+5. That is
  a frame-shaping device, and there is no frame sibling to back it. func_80037FB4 (the callee,
  frame 0x40) holds saved s0-s6/ra in 0x20..0x3C and its locals in 0x10..0x18. It has no dead
  16 B.
- An unused second aggregate (measure only): 12 lines.
- The brief allows the unset `vec[3]` only as the last difference. With the frame still
  differing, it is not the last, so no FAKEMATCH device was used.

## Farm permuter (m7-bigcodegen1fix r1, 2026-11-19)

The review asked for the runs (the permuter also mutates local declaration types). Five jobs
started at once with `tools/permute_farm.py func_80038894 --time 1500s --cores 8 --where any`,
each from its own start form. The permuter score is not the line count: the 26-line form scores
150 and the 14-line form (frame only) 40.

| Job | Start form | Base score | Best score | Iterations | What the best does |
|---|---|---:|---:|---:|---|
| ojhg6rkw | the committed 26-line form | 150 | 40 | 31,834 | moves `vec[3] = 0` after the `return` (dead: the unset-local form) |
| ojieie6s | the committed 26-line form (second seed) | 150 | 40 | 56,320 | the same as ojhg6rkw |
| ojix3xy3 | the 28-line form (speed as `if (speed < 0) speed = -speed`) | 370 | 180 | 55,925 | a copy of the speed through `total` |
| ojj6e3bw | measure only: no `vec[3]` store (14 lines, frame only) | 40 | none better | 31,654 | - |
| ojjfs0q0 | measure only: `s32 vec[8]` (8 relocation-name lines) | 40 | none better | 22,815 | - |

No job scored 0. The best scores, 40, are what you get by not writing `vec[3]` (refused as an
unset-local read, UB), and neither 40-score start got below 40: the frame (0x30 against 0x40)
is beyond what the permuter can reach from these forms. The function stays FUNCTIONAL.
