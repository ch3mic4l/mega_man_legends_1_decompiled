# m7-retry14b r1: device-demotion retries

Base: master merge `567e0ff039ceb28b59a030a06f8e01a97fa66dff` (master
`cf9cbcda58d77a06522f9693590237cea6197f36`). No promotions or source changes.
All seven functions remain FUNCTIONAL. Eight fresh scratch forms were compiled;
the other barriers were screened against the existing attempts and rulings.

## Method and ownership

Read each function's rows in `docs/hard*.md` before probing, including the retry,
solsw and devsweep rows. `tools/families.py` reported no family containing these
exact main/st06 members; there was no copy to port. The four pool files were free
against farmhits, decomp, lane3, lane6 and swfix at the start and before the docs
commit; the brief's devsweep2/cast15c1 reservations do not include them.

Ran `tools/diff.py FUNC --nonmatching` for the seven baselines. Also compiled each
body alone with the unit's normal compiler/G settings, leaving other FUNCTIONAL
bodies as asm, against the current linked ELF and expected object. This avoids
attributing another FUNCTIONAL body's section movement to the selected candidate.
The isolated baselines still contain their refused devices; zero is not a
promotion. Figures below are differing lines / score / built bytes; target size
is shown separately. No scratch source, object, disassembly or game bytes landed.

| function | whole-NON_MATCHING baseline | isolated baseline | target bytes | retained result |
|---|---|---|---|---|
| main `func_80067D10` | 10 / 50 / 264 | 0 / 0 / 264 | 264 | unchanged FUNCTIONAL |
| main `func_80038370` | 2 / 10 / 308 | 0 / 0 / 308 | 308 | unchanged FUNCTIONAL |
| main `func_80037CD8` | 0 / 0 / 648 | 0 / 0 / 648 | 648 | unchanged FUNCTIONAL |
| main `func_80039B80` | 4 / 20 / 36 | 0 / 0 / 36 | 36 | unchanged FUNCTIONAL |
| main `Camera_move_start_scene_hold` | 6 / 30 / 80 | 0 / 0 / 80 | 80 | unchanged FUNCTIONAL |
| main `func_80028DE0` | 79 / 7797 / 364 | 76 / 7362 / 364 | 432 | unchanged FUNCTIONAL; closer scratch only |
| st06 `func_80105D20` | 0 / 0 / 2296 | 0 / 0 / 2296 | 2296 | unchanged FUNCTIONAL |

## Screens and attempts

- `func_80067D10`: `mainsecond2`, `retry3a`, `retry10c`, `solsw53` already tried
  removing/resizing the unused pad. Its original 0x30 frame has no established
  main sibling covering the unused bytes. The 11-01/11-03 single-sibling rule
  does not permit the pad; no new permitted frame hypothesis, no repeated probe.
- `func_80038370`: `maineighth1`, `mainsecond2`, `retry10c` already establish the
  0x60 unused area at sp+0x10..0x6F inside the 0x88 frame. The smaller camera
  siblings do not cover it, nor does one original main sibling cover the whole
  interval. No new frame hypothesis under the same-overlay/single-sibling rule.
- `func_80037CD8`: removed the unused pad and the parked per-iteration `rec*12`
  local together, then used genuine signed-byte cursors through the two offset
  arrays (11-01 typed-cursor ruling). Counted cursors: **86 / 3502 / 660**;
  one-past-end cursor termination: **88 / 4616 / 668**. Both are misses, with
  different register pressure, array addressing and frames. Prior typed IDX
  record-pointer forms (`solsw41`) and simple pad/product removals were not
  repeated. The old main frame siblings do not excuse the separately refused
  per-iteration invariant recomputation (11-02).
- `func_80039B80`: replaced the parked `one = 1` with a `while (flag)` that
  immediately returns the value: **3 / 20 / 36**. A result initialized to zero,
  assigned in the loop and returned after `break`: **7 / 240 / 36**. The former
  still reads the flag into v0 rather than v1; neither matches. No parked named
  constant was introduced. Prior if/ternary/switch forms were not repeated.
- `Camera_move_start_scene_hold`: `solsw15`, `solsw41`, `solsw57` already cover
  direct constants, a real two-byte view, reading both flags before stores, and
  storing saved flags directly. Its parked zero/0xFF locals do not satisfy the
  11-04 const-with-loop rule. No new permitted hypothesis; unchanged.
- `func_80028DE0`: goto counted loops (11-01) with the original shared flag test:
  **69 / 6018 / 396**. Combining goto with signed byte +0 reads and duplicated
  stage arms (11-02): **50 / 2628 / 452**. Using a separate byte-offset induction
  variable for the actual record stride: **22 / 1070 / 428**. Distinct offset
  variables for the two differently sized pools: **11 / 845 / 428**. The best
  form gets the first pool's loop but still differs in timer address formation,
  middle instruction order and the second loop's final offset compensation.
  This is closer scratch, not retained C or a promotion. No farm permuter was
  run: the surviving literal-global-address obstacle is already refused (11-04,
  C5), and `farmhits26` already exhausted 415,919 iterations with only a refused
  empty do/while wrapper as its best change. No literal pointer, empty wrapper,
  or dead offset compensation was added.
- st06 `func_80105D20` (optional last screen): `solsw4`, `solsw30`, `retry13c`
  already cover pad removal/direct global access. Its unused sp+0x10..0x1F area
  in a 0x40 frame lacks one st06 sibling covering the gap; an unrelated-overlay
  donor is expressly refused (11-03/11-04). Its one-use pointer held across a
  call is not justified by the two-field pointer ruling. No replay or promotion.

## Disposition

No new ruling question. The retained device-bearing PC bodies, ASM defaults and
existing equivalence evidence/fixtures are unchanged. No naming or table change
is justified; the task's naming-log section records that disposition. Final
range checks and exact-revision farm results belong to the lane report.
