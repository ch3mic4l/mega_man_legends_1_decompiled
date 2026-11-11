# m7-frc5 r1: frame-sibling batch C3 part 1 (lane6), functions that stay FUNCTIONAL

Lane6 (mml-coder6), base `5560ba043`, no master merge. Source: `.team/orch/frstudy1-report.md`, batch C3 (sub-patterns B1 and A2).
Figures from `tools/diff.py FUNC --nonmatching` on the lane tree, 2026-11-10. Permuter: `tools/permute_farm.py FUNC --cores 8 --time 25m
--deadline 1800` (default `--where any`), one job at a time. The st05/st06/st08 rows of C3 (F129, F438) wait for a later task.

| Family | Function (run) | Frame form | Before | After | Permuter job | Base / best score | Result |
|---|---|---|---|---|---|---|---|
| F129 (B1) | st0c `func_80109974` | st03's form: `s16 facing`, `s16 heading` (the asm's `lh`/`sh`), `St0cRoute` view of the route block at 0xCC | frame 0x30 / 0x48, 81 lines, 504/424 B, score 6004 | frame 0x48 (the original's), 24 lines, 428/424 B, score 1208 | `bpoikpmw` (big-box, 114 s queued, 1500 s search, 1642 s wall) | 1175 / 580 | miss |
| F351 (A2) | st0a `func_8010B548` (best member; st0c `func_801084C8`, st10 `func_801081EC` identical: 25 lines, score 240 each) | unchanged: the body already builds the 0x40 frame | 25 lines, 452/456 B, score 240 | unchanged | `bqodu46n` (chris-box, 0 s queued, 1500 s search, 1517 s wall) | 130 / 85 | miss |

## F129, st0c `func_80109974`
- Committed: the s16 form. It removes the old body's two `memcpy` SVECTOR copies (the asm passes `rec + 0x14` itself) and gives
  the original 0x48 frame with no pad. What is left is register allocation: the original keeps one value in a1 (facing first, then the
  reloaded heading for the arrival store) and copies the reloaded heading into it in each branch.
- Best permuter results (580, 590, 600, 680) all add a copy temp (`heading = (new_var = route->heading)`, `new_var = route->heading;
  heading = new_var;`) in the last branch: the carry/copy-temp device, refused (11-02). Not used.
- Manual (not committed): one reused local `s16 angle` (facing first, then `angle = route->heading` in each branch, `rec->f56 = angle`
  at arrival) gives 18 lines, 428/424 B, score 1365, frame 0x48. The 11-02 local-reuse ruling allows it; it is less clear than the family's
  form and scores worse, so st03's form stays. It may be the better base for a later permuter run. `s32`/`int`/`u16` for the local: 41 lines.

## F351, st0a `func_8010B548` (family st0c `func_801084C8`, st10 `func_801081EC`)
- Frame already the original's 0x40 (A2), so no frame change. The register numbers differ: the original keeps target/current in s3/s1
  in the first arm and current/target in s2+s3/s1 in the second; ours swaps them.
- Permuter base (not committed): a typed view `St0aPitch` of `r + 0x308` (fields at +0x20 pitch, +0x40 watched word, +0x60 target)
  instead of the raw `u8 *` pointer, which is held across the calls for the one store at +0x40 (the D7 note of `hard-m7-retry16d.md`), and
  `target = sub->target = func_80030D30(...) & 0xfff;`. Same codegen with the view (25 lines, 240); with the chained store 35 lines, 456/456 B,
  score 195. Reading `current` before `target` in the first arm: 35 lines, 235. `s16`/`s32`/`u32`/`int` for the locals: 64-75 lines.
- Best permuter results: 85 (a call under a new condition: behaviour change; or `current` replaced by a re-read of `sub->pitch` after the
  store: behaviour change), 95 (`do { } while (0)` around a call: refused 11-03, plus the operand swap `r->f80 == sub->watched`, which
  alone gives 37 lines, 205). None is honest. The body was put back to the committed form (no change for the family).
