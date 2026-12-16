# m7-stgfxshape1 r1: `StgFx_step_effect`, hand forms seeded from the cc1 2.6.3 Ea/32u shape

Task m7-stgfxshape1 r1 (lane decomp, 2026-12-16). Seed: tailtool1's compiler matrix (`docs/hard/hard-m7-tailtool1.md`,
ranked trial 6: cell Ea/32u, cc1 2.6.3-psx, 126 -> 112 lines by its equal-offset metric). Method: `docs/hard/hard-m7-clsring1.md`.
Earlier forms: `grep -l StgFx_step_effect docs/hard/hard-m7-*.md` (not repeated here). No asm, no bytes.

Figures are `tools/diff.py StgFx_step_effect --nonmatching --unit main/game_80043F34 --by-name` in MJS
(differing lines, built / expected bytes 592, score). "[pa]" is the project compiler (the real setting), "[ea]" the same
source built with the Ea/32u cell. Each form is the body with one or more text replacements.

## Result

Best form, committed as `a21f5c5af4`: **7 lines at the exact 592 B, score 235** (the body at BASE `617e4507e5`:
37 lines, 576 B, score 1,295). No match; the function stays FUNCTIONAL (its native test `src/pc/functest/StgFx_step_effect.c`
is unchanged: the body's behaviour is the same, only its spelling). What is left: the first `D_800B5338` update (the target
reads and writes it by symbol, which this file's -G32 gives only as a scalar: FP5-Q4) and one register of the halving.

## Step 1: the Ea/32u cell is not a closer shape by diff.py

| Job (MJS) | Body | [pa] | [ea] |
|---|---|---|---|
| `261216-092131-3700da` | BASE body | 37 lines, 576 B, 1,295 | 66 lines, 568 B, 2,960 |
| `261216-093119-46a4e4` | best form s7 (below) | 7 lines, 592 B, 235 | 40 lines, 580 B, 2,415 |

Like clsring1's Da/0u, tailtool1's -14 is an artifact of its equal-offset metric, not a closer allocation: by diff.py the
2.6.3 output is farther at both bodies and never reaches the exact size. What was taken from it is the spelling of the
distance block (a reused temporary for the player coordinate, the halving in place), which the project compiler then
schedules like the original.

## Step 2: hand forms for the project compiler

All [pa]. "sw" = the inner `switch (f0F)` in the order case 1/default, 3, 2 (fall-through last) instead of 2, 3, default;
"cast" = the record read through `((StgInitRec *)rec)->` at every use instead of the typed copy `fx`.

| Job (MJS) | Form | Lines | Size (B) | Score |
|---|---|---|---|---|
| `261216-092131-3700da` | base (BASE body, typed copy `fx`) | 37 | 576 | 1,295 |
| | sw | 47 | 616 | 1,289 |
| | sw_d: sw + `px` temporary in the distance block | 36 | 616 | 1,154 |
| | sw_d_p2 / sw_d_w2 / sw_d_p2w / sw_d_u1w: pointer or word temporaries for the `D_800B5338` updates | 36 | 616 | 1,154 |
| | sw_d_p2u1 | 46 | 608 | 1,394 |
| `261216-093119-46a4e4` | **s7**: cast + sw_d + `u32 sum` + radius halved and squared in place + explicit `case 2: break;` | **7** | **592** | **235** |
| | s7_r0: the BASE radius test (casts in the compare) | 12 | 592 | 270 |
| | s7_r2: `radius = w / 2` | 15 | 592 | 310 |
| | s7_r3: square in the compare | 12 | 592 | 270 |
| | s7_d0: the BASE distance block | 18 | 592 | 370 |
| | s7_noc2: no `case 2` | 19 | 584 | 925 |
| | s7_u1t: `x = x \| bit` for the first update | 7 | 592 | 235 |
| | s7_u2s: the second update's operands swapped | 17 | 592 | 675 |
| `261216-093628-f4f324` | s7fx: s7 with the typed copy `fx` (a second register for the record) | 31 | 616 | 1,119 |
| | s7_d1 / s7_d2: `dx`, `dy` straight from `px` | 11 | 592 | 310 |
| | s7_d3: `dz` through `px` too | 13 | 592 | 280 |
| | s7_i1: no `case 1:` label | 14 | 584 | 460 |
| `261216-095121-2fa70c` (at `a21f5c5af4`) | ra: `radius = radius / 2` | 7 | 592 | 235 |
| | rc / rf / rj: the halving through `px` or `dz` | 11 / 12 / 12 | 592 | 265 / 265 / 460 |
| | rd / re: the square into `px` | 8 / 7 | 592 | 250 / 240 |
| | rg: signed compare | 7 | 592 | 235 |
| | rh / ri: the radius through `dx` | 20 / 24 | 592 | 435 / 465 |
| | rk: the sum in two statements | 7 | 592 | 235 |
| | rl: the square inside the compare | 7 | 592 | 235 |
| | rm: a comma no-op before the halving | 7 | 592 | 235 |

Commit gate of `a21f5c5af4`: MJS `261216-095110-8942ae`, make check PASS.

## Step 3: permuter

Preparation MJS `261216-095126-cf3a20` (at `a21f5c5af4`): start score 235 (7 lines), single-function and full-unit linked alike.
Search MJS `261216-101253-df0cd4` (portable, 1,800 s, exit 0): nothing scored better than the start (235); no output.
Second search (m7-stgfxshape1fix1, review P2: the brief's step 2 asked for two): preparation MJS `261216-134627-c51f2f`
(at `4949083dbf`, the same s7 body): start score 235, compiler output identical to the first preparation. Search MJS
`261216-143503-a1c9cb` (portable, 1,800 s, 8 cores, exit 0): 93,910 iterations, lowest score 235 (the start; next 240),
no output. Its seeds are independent of the first search's: `src/perm/eval.py` draws them from the unseeded `random`
module (OS entropy per run) and neither run passed `--seed`.
The function stays FUNCTIONAL at the s7 form.
