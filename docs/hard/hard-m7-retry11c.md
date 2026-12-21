# m7-retry11c r1: shl and main FUNCTIONAL retries (2026-11-03)

Base: `4a818fffcf4e820d835cc231e5361e4b17bb4145`; no master merge, as directed.
All 14 assigned bodies remain unchanged FUNCTIONAL. No score-only source, compiler
setting, fixture change or naming change is retained. Earlier shl attempts exist
in `hard-m7-leftover1.md`, `hard-m7-stageasm26.md` and the device-sweep logs;
the brief's description of those files as untried does not reopen their old forms.

## New evidence and bounded probes

- shl_04 `func_800D8AE4`: baseline 37 lines, score 793, 352/352 B. Its original
  frame is 0x90; the entire unused interval is sp+0x20..0x37, between the output
  vector at +0x10 and offset vector at +0x38. A six-word unused local after `out`
  gives a scratch NON_MATCHING **0 lines, score 0, 352/352 B**. This is **not a
  promotion**: no same-unit sibling covers the interval. Across the original shl
  frames, shl_06 `func_800D8854` alone covers it: frame 0x60, only a halfword at
  +0x18 and saved registers at +0x50..0x5F, no formed stack address or frame-pointer
  alias; every call has at most three arguments. It leaves +0x1A..0x4F unused.
  The 2026-11-02 original-frame ruling and whole-gap restriction establish the
  offsets, but do these different helpers in different overlays count as siblings?
  shl_04 transforms an object matrix/offset; shl_06 initializes a burst of shots.
  This broader sibling relationship is unresolved, so the scratch pad is not kept.
  No union of gaps or padded C supplies the evidence.
- shl_0d `func_800D8D08`: the 2026-11-02 independent-field-read ruling permits
  reordering the three direction-component reads into `d` (no intervening call,
  volatile access or dependent write). The five new non-baseline orders give
  47/461, 47/461, 48/474, 48/474 and 47/469 (lines/score), all 768/776 B;
  baseline is 45/443. All dropped. Counter types, point declaration orders,
  fake/overlapping cursors and prior hazard-nop attempts are not repeated.
- main `StgFx_spray`: the 2026-11-01 independent-store ruling permits the six
  orders of the final +0x32/+0x36 zero and +0x34 five halfword stores. The five
  non-baseline orders give 25/151, 27/161, 27/161, 25/151 and 27/161, all
  764/764 B, against baseline 25/151. All dropped. These stores are distinct and
  have no read or call between them. Prologue save/copy order remains; prior
  radius, clamp, parameter-type, odds-local and permuter forms are not repeated.
- main `StgFx_refill_spray_entries`: the newer independent-store ruling does not remove its
  logged D1 `-G` boundary, or authorize moving table reads among stores under the
  store-only exception. Its earlier unrolled forms are not repeated. Likewise,
  named mask locals and distinct-field pointer rulings do not cover the other
  logged main register-allocation, redundant-branch or one-use-pointer devices.

Measurements use the unit's configured compiler and a current normal linked ELF;
internal call/branch relocation drift can contribute lines in scratch comparisons.
The legacy compiler cannot run in this sandbox (MASPSX reports a missing `-G0` or
`-G32` executable after cc1 fails); all successful measurements were rerun outside
the sandbox. No permuter job: the remaining near misses were already searched,
and no new permitted near-match form qualified for another search.

## Complete pool census

Figures are scratch `--nonmatching` lines/score and built/expected bytes. Every
row is **unchanged FUNCTIONAL**; no rejected candidate is the committed form.

| Unit | Function | Lines / score | Bytes | Result / ruling boundary |
|---|---|---|---|---|
| shl_0d/segmented_beam | `func_800D8988` | 19 / 684 | 212 / 228 | 11-02 explicitly refuses the +0xBC pointer: two reads of one field count once. Logged saturation/early-return forms skipped. |
| shl_0d/segmented_beam | `func_800D8D08` | 45 / 443 | 768 / 776 | New independent-component orders lose; saved-register rotation, hazard nops and final-clear base remain. |
| shl_05/landing_shot | `func_800D8928` | 15 / 270 | 608 / 616 | Cancelling flag operations remain refused; earlier independent flag/reset store orders skipped. |
| shl_05/landing_shot | `func_800D935C` | 38 / 1605 | 220 / 244 | Nine-copy family still needs refused D2 position self-stores; no new ruling opens it. |
| shl_06/spread_shot | `func_800D8854` | 50 / 2836 | 544 / 536 | Earlier word aim, split RNG and aggregate/frame-shaping attempts skipped; no new form for this body. |
| shl_04/follow_effect | `func_800D8AE4` | 37 / 793 | 352 / 352 | New cross-overlay frame probe matches, but sibling relationship awaits a ruling; source unchanged. |
| main/stage_fx | `func_80045FE4` | 2 / 260 | 36 / 36 | Dead-result copy/return scheduling; known match uses refused redundant branch. |
| main/stage_fx | `func_80046008` | 2 / 260 | 36 / 36 | Same 36 B family and refused branch boundary. |
| main/stage_fx | `StgFx_spray` | 25 / 151 | 764 / 764 | New independent final-store orders do not improve prologue residue. |
| main/stage_fx | `Stage_effect_pickup_test` | 22 / 810 | 296 / 296 | Honest table-row forms already tried; assignment-in-argument device remains refused. |
| main/stage_fx | `func_800441CC` | 65 / 2925 | 572 / 592 | Kind branches, direct-symbol addressing and tails; newer rulings do not open a form. |
| main/stage_fx | `func_80046B34` | 65 / 1875 | 1032 / 1028 | Product/register allocation; earlier typed scale/narrow-counter forms skipped. |
| main/stage_fx | `func_8004441C` | 115 / 1360 | 1308 / 1296 | Field-pointer register selection and delay slots; no newly permitted form. |
| main/stage_fx | `StgFx_refill_spray_entries` | 131 / 12525 | 208 / 528 | Loop versus unrolled target and D1 `-G` boundary; no old unrolled form repeated. |

## Families, ownership and naming

`tools/families.py --json` finds no identical-body family for the shl_04 candidate
or either other newly probed function. The tiny main wrappers form one 36 B pair.
The 244 B shl_05 family has five free members: shl_05 `func_800D935C`, st00
`func_80110070`, st09 `func_80113878`, st13 `func_80102C7C`, st14 `func_801107AC`.
Four members' files are busy in lane4: st05 `func_80122764`, st06 `func_8011DEA8`,
st0a `func_80112638`, st0b `func_80111558`. No family form was promoted or ported.

All five assigned source files were free against `master...decomp`, `lane3`,
`lane4`, `lane6` and `swfix`, rechecked before the documentation commit. There are
no source changes, so no fixture is retired, no naming-table row or `[sym]` commit
is warranted, and all protected/excluded bodies stay untouched. The per-task
naming-log entry records that outcome. Local checks and the final exact-SHA farm
job/results are recorded in `.team/m7-retry11c-report.md`.
