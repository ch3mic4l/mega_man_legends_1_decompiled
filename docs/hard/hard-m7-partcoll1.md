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
