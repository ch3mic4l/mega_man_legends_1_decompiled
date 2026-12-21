# m7-retry17a: pool functions that stay FUNCTIONAL

Lane lane4 (mml-coder4), base `355b37269`, no master merge. Figures from `tools/diff.py FUNC --unit UNIT` on the lane tree,
measured on 2026-11-08. Pool: st13 `func_80111814`, st10 `func_8010D2AC`, st19 `func_8010DDB4`, st1a `func_80101AC0`,
st1e `func_80102E4C`. Promoted: st13 `func_80111814` (with its st00 twin `func_8010A68C`, already MATCHING, ported to the
shared `StgNear4E0` type) and st1e `func_80102E4C`.

## Skipped (file changed by another lane)

| Function | File | Branch that changes it |
|---|---|---|
| st10 `func_8010D2AC` | `src/ovl/st10/award_events.c` | swfix |
| st19 `func_8010DDB4` | `src/ovl/st19/awards_and_effects.c` | swfix |

## Stays FUNCTIONAL

| Function | Lines / B (form) | Form tried | Why it stays |
|---|---|---|---|
| st1a `func_80101AC0` | MATCH (kept C) | (a) no carry temp: `linked_record = PS1_P(StgRec, rec->f24)` read after the NULL test, then the `flag`/`kind`/`f3` stores, then `f0C = linked_record->f01; f0D = 0`: MATCH | The carry temp of the kept C is not needed, but form (a) still reads `rec->f24` early, across three stores with no call between: the 11-04 hoisted plain read (device). Plain forms miss: (b) read inlined at the `f0C` store, f0C first: 12 lines, 124 vs 120 B; (c) early pointer, f0D before f0C: 3 lines, 124 vs 120 B; (d) inlined, f0D first: 13 lines, 128 vs 120 B. devicelint does not flag (a). Question in the report. |

## Family copies

`tools/families.py`: st1a `func_80101AC0` and st1e `func_80102E4C` have no family. The st13 `func_80111814` family is the
st00 twin `func_8010A68C` only (ported in the same commit).
