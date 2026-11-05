# m7-astrasw4 r1: typed +0x15C rematch attempts

2026-11-04, branch `astrasw4`, base `d351f59d9c8a7d9237ee474ba31d3d4be02ed1c9`.
Result: **0 promoted, 6 misses, 0 untried**. All six retain their original FUNCTIONAL
C and INCLUDE_ASM branches. All source probes were restored; no header, compiler
setting, fixture, or claim was changed. No permuter, farm test, or local PC test ran.

## Method and rulings

Read the refused-forms checklist and the 2026-11-04 f15C rulings in
`docs/lane-rules.md`. A cast word access or overlapping union is refused even at
score zero. No such replacement was attempted. `make expected` prepared the
reference objects. Baselines used `tools/diff.py FUNC --unit UNIT --nonmatching`.
Five cast-based baselines matched; st1e `func_80101CB8` had one relocation
difference (score 5) at its call to `func_80101E3C`, with size 64/64 bytes.
These baselines are not promotion candidates.

The six functions were then probed individually, starting with score-zero
baselines (shortest first), followed by the score-5 baseline. The other pool
functions were restored to their baseline for each measurement. Both affected
normal-build overlay ELFs were rebuilt before each scratch comparison, without
`--by-name`. An earlier simultaneous-probe pass displaced same-unit targets;
the isolated measurements below supersede that pass.

Forms, each discarded after measurement:

- **P: direct typed fields.** Replace the cast store with `f15C = 0x200` and
  `f15E = 0` (st16), or `f15E = 0x4210` (st1e). Preserve the later st16 colour
  store. Keep the existing typed `f158` word store. This is the required plain
  typed measurement, without changing the shared layout.
- **V: documented StgScale fields.** Write `z` and `colour` through the existing
  base-plus-0x158 view documented in `include/ovl/stgrec.h`, tagged PS1-layout.
  Also express the later colour assignment through that view. No pointer is
  held across a call. The result is identical to P in every function.
- **A: actual aggregate copy.** Initialise a local `StgScale` with x/y/z =
  0x200 and the appropriate colour; assign it to the documented record view,
  replacing the two original word initialisations. This is not a write through
  a pointer to the in-scope local. It nevertheless produces a constant-pool
  load, stack traffic and unaligned copies instead of the original stores.
  Its admissibility as a promotion form is left as a question, not assumed.
- **F: final typed values only (st16).** Omit the intermediate `f15E = 0`
  from P: no call, volatile access or read of colour intervenes before its
  final 0x4210 assignment. This removes only an unobservable overwritten value;
  no read is hoisted and no unrelated statement is moved. P already eliminates
  the adjacent overwritten store in the two larger functions. F leaves exactly
  one instruction difference in all four: a halfword store instead of a word
  store at +0x15C. The built size equals the expected size.

## Measurements

Cells are **differing lines / score / built bytes**, with expected bytes separate.
Scores include the relocation and rodata differences reported by the tool.
Aggregate copies move rodata and acquire additional table-comparison findings;
their scores do not represent only instruction changes.

| Unit / function | Expected bytes | Baseline lines / score | P | V | A | F | Best non-cast result |
|---|---:|---:|---|---|---|---|---|
| st16 `func_801010D4` | 224 | 0 / 0 | 7 / 325 / 228 | 7 / 325 / 228 | 37 / 2217 / 276 | 1 / 200 / 224 | 1 line, score 200 |
| st16 `func_801012A0` | 516 | 0 / 0 | 1 / 200 / 516 | 1 / 200 / 516 | 51 / 2278 / 568 | 1 / 200 / 516 | 1 line, score 200 |
| st16 `func_80101B88` | 196 | 0 / 0 | 4 / 310 / 200 | 4 / 310 / 200 | 29 / 2422 / 256 | 1 / 200 / 196 | 1 line, score 200 |
| st16 `func_80101D24` | 528 | 0 / 0 | 1 / 200 / 528 | 1 / 200 / 528 | 44 / 2243 / 580 | 1 / 200 / 528 | 1 line, score 200 |
| st1e `func_80101AF0` | 100 | 0 / 0 | 10 / 1035 / 104 | 10 / 1035 / 104 | 34 / 2497 / 148 | same as P | 10 lines, score 1035 |
| st1e `func_80101CB8` | 64 | 1 / 5 | 10 / 935 / 68 | 10 / 935 / 68 | 31 / 2623 / 116 | same as P | 10 lines, score 935 |

The st1e originals initialise the complete z/colour word to 0x42100200 without
a later halfword overwrite in these functions. P/V use two halfword stores and
different constant/register scheduling, growing each function by four bytes.
The remaining difference is substantive even after allowing for the baseline
call relocation in `func_80101CB8`.

## Prior attempts, families, timing and evidence

Searching `docs/hard*.md` for the six names found only incidental **st19**
`func_80101CB8` entries in hard-m7-devsweep2, hard-m7-stageasm49 and
hard-m7-stageasm53. That same-address function is not this st1e function. No
earlier logged form for these six unit-qualified functions was found.
`tools/families.py --json` found no family for any of the six; there are no
outside-pool family copies to list or port.

Work began around 17:30 PST; probes finished before 17:36 PST, well before the
20:00 conversion cutoff. Each function took less than one minute of compilation
and measurement; shared task/ruling/source/assembly review and setup took about
five minutes. The isolated P/V/A loops ran between 17:34:16 and 17:34:36 PST;
the four F measurements followed. This was a bounded negative result, not a
claim that each function consumed the twenty-minute allowance.

Local, ignored evidence: `.team/m7-astrasw4-scratch/`, including
`baseline-FUNC.log`, `isolated-{plain,view,aggregate,final}-FUNC.log`, per-probe
build logs, `time-FUNC.log`, `probe.py`, `measure.sh`, and `families.json`.
The initial sandbox MASPSX `FileNotFoundError: '-G0'` was an infrastructure
failure; successful measurements used the unchanged legacy compiler outside
the sandbox. Only this worktree was edited.

## Questions for the orchestrator

1. May the stale cast example in `include/ovl/stgrec.h`'s `f15C` comment be
   removed or described as a refused historical form? The comment still
   illustrates `*(u32 *)&r->f15C`, which the current ruling refuses. The shared
   header was not edited.
2. Is a real aggregate assignment to the documented StgScale view (A) covered
   by the existing view allowance? It is not the refused manufactured local
   pointer use, but no promotion relies on that interpretation and its measured
   code is much worse. No layout change is proposed: these experiments provide
   no matching evidence for an allowed replacement layout.

Final check results and the exact tested commit are in
`.team/m7-astrasw4-report.md`.
