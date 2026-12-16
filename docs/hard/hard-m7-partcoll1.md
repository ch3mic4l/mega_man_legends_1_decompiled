# m7-partcoll1: F075 main `Map_part_collide`, one narrow diagonal edge input (stays FUNCTIONAL)

Seed: tailtriage3 ranked task 4 (`docs/hard/hard-m7-tailtriage3.md`, seed paragraph 4), a bounded diagnostic on
`docs/hard/hard-m7-fableswarm1.md` (section "F075", forms `D5-LO` and `all16-1`). BASE `4bdfdb7637`. No source change landed:
the FUNCTIONAL body and its functest `src/pc/functest/Map_part_collide.c` are unchanged.

## Forms

All forms were built from fableswarm1's published `all16-1` body by a script that only rewrites text. `D5-LO` is that body with
the three changes the fableswarm1 log lists: the per-case declaration is `p1, p2; s16 xe, ze;`, `p1` / `p2` replace `e1` / `e2`
and the type prologue is `sw = type & 0xFF; type &= 0xFF;` + `switch (sw)`. The lever applies only in the `case 0x18: case 0x24:`
block:

- `X16`: the X maximum later copied into `xe` is an `s16` local (`xmax16`). The Z minimum stays a full-width `p2`. Both
  `s16 xe, ze` copies are kept.
- `Z16` (control): the reverse. The Z minimum is an `s16` (`zmin16`), and the X maximum stays a full-width `p1`.

Measured with `tools/diff.py Map_part_collide --nonmatching --by-name` in MJS on revision `21c186cc00`. The metrics come
from `objdump` of each form's object.

| Form | Diff lines | Size (B, target 9532) | Score | Frame | Saved regs | `lui 0x1f80` |
|---|---:|---:|---:|---:|---|---:|
| `all16-1` (fableswarm1 best, reproduced) | 778 | 9536 | 15020 | (0x168 in log) | - | - |
| `D5-LO` (reproduced) | 830 | 9452 | 10880 | 240 | ra, s0-s5 | 284 |
| `X16` | 860 | 9544 | 12660 | 248 | ra, s0-s5 | 285 |
| `Z16` (control) | 856 | 9544 | 12445 | 248 | ra, s0-s5 | 285 |

## What the measurements say

- Neither narrow input helps. Both are worse than `D5-LO` by about 30 lines and 92 B. The frame grows by 8 and each adds one
  scratchpad address load, so the narrowed value gets a stack slot instead of a register. The saved-register set (six callee-saved +
  ra) does not change, so the paragraph's "count saved registers" check fails for both. Open 2 of fableswarm1 (the target saves
  four) stays open.
- Apart from that slot, the object diff `D5-LO` -> `X16` / `Z16` is almost entirely shifted branch and jump targets. The rest of
  the code does not move, so the narrow type affects only the one block, and only for the worse.
- X and Z behave the same (860 vs 856), so the control does not single out one input.
- As the paragraph says, I did not extend the lever to the other diagonals. I did not run the permuter: the best form is still
  `D5-LO` / `all16-1`, both fableswarm1's, with 778-830 differing lines of mostly register-only differences. That is not a
  near-match (CLAUDE.md: permuter for near-matches only), and the lever had no form that improved on it.
  m7-partcoll1fix1 ran it afterwards, as the brief required (section "Permuter (m7-partcoll1fix1)").

## Permuter (m7-partcoll1fix1)

The m7-partcoll1 review ([P2] class=rule) asked for the permuter run that this task's brief had required. Two portable MJS
permuter jobs (`tools/permute_farm.py`, 8 CPUs, search capped at 1800 s, job timeout 1920 s with set-up) ran at the same
time, one per form, each seeded from a scratch commit of the form (not merged). The permuter score is its own metric. Each
best output was then rebuilt in the tree and measured with `tools/diff.py Map_part_collide --nonmatching` in MJS, the same
measure as the table above.

| Form | Seed rev | Search job | Base score | Best score | Outputs | Best change | diff.py lines (seed) | Size (B, target 9532) | Measure job |
|---|---|---|---:|---:|---:|---|---:|---:|---|
| `all16-1` | `2429721601` | `261216-031338-6c4ffb` (1871 s wall) | 14688 | 12004 | 198 | some `W_*->z` reads go through a one-line `inline s16` reader | 882 (778) | 9464 | `261216-040710-2ed77f` |
| `D5-LO` | `e63f8119cd` | `261216-031345-156aa5` (1842 s wall) | 9719 | 7749 | 117 | dead `lo++; lo--;` in `case 0x35`'s last `if (n > 0)` | 654 (830) | 9456 | `261216-040713-e11b5a` |

- `all16-1`: the permuter's best is worse by `tools/diff.py` (882 vs 778 lines). The score fell, but its weights differ from
  diff.py's line count.
- `D5-LO`: the best is 654 lines, 124 below the old best (778) and 176 below its seed. The only change is a dead
  `lo++; lo--;`: it adds uses of `lo`, so register allocation changes across the whole function. This is a style device
  (FAKEMATCH class at best, `docs/lane-rules-promotion.md`), not a hint at the original source. The function stays 76 B short
  (9456 vs 9532) and far from a match: the old opens (type mask, callee-saved count, frame pad) are unchanged.
- Hand try (brief step 2, reading only, well under the 30 min cap): I read the device and the variables around it to find a natural form with the same
  effect on `lo`. `lo` is the box bottom. Every case already reads it in its `W_POS->y - lo < 0x20` test, so no plain use in
  `case 0x35` stands in for the dead pair, and I measured no further form. **Result: no match, F075 stays FUNCTIONAL, source
  unchanged.** If anyone retries, start from `D5-LO` + the pair (654) and do the `-da` dump of the first block (below) before
  more permuter time.
- Failed measure attempts (the trees lacked a build; set-up faults, no measurement lost): `261216-034858-71e60e` and
  `261216-034900-17846b` (no `build.ninja`), `261216-035905-800728` and `261216-035908-c33b92` (exit 2: the build failed with its errors hidden, so the measure jobs above reran it with them shown). The first
  prep pair `261216-025939-7b667e` and `261216-025954-608f2d` failed on a wrong `--unit`. The prep pair that worked was
  `261216-030807-7383ea` and `261216-030812-25957e`. In the measure jobs, the `PT_LOAD segments are not contiguous` error is the
  EXE link failing because the function size differs. diff.py still measures the object.

## Still open (unchanged from fableswarm1)

The type mask idiom (Open 1), the callee-saved count (Open 2), the `s16` diagonal copies (Open 3, now also tested one input
at a time: no gain), the cross-jumped 0x1C-0x1F tail (Open 4) and the frame pad ([P3]). The next useful step remains
fableswarm1's: a `-da` dump of the first block to solve Open 1 before any further diagonal work.

## MJS

- `261216-020136-e41ad6`: reproduces `all16-1` 778 and `D5-LO` 830.
- `261216-021954-398a4a`: `D5-LO` / `X16` / `Z16` with the object diff.
- Earlier attempts that measured nothing (route or set-up faults, see the report): `261216-013004-6102d3` (code-only snapshot
  prep: read-only `/mjs/runs`), `261216-013504-8fcf85` (no `build/`), `261216-014230-efdea3` (no `build.ninja`),
  `261216-015322-11a7b8` (no expected objects), `261216-021215-f60f5d` (name clash in the script).
