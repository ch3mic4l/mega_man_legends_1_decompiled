# m7-stageasm50: new-technique stage retries

Merge base: `b4b26c0da`; master merged without source conflicts. `make check` and `make pc-check` passed before follow-up work. The claims conflict keeps both sides and master's newer mainbig6 farm result.

## Step 0: merged-tree measurements and planned new techniques

Measured before production edits with `tools/diff.py` APIs: each real source unit compiled once using `compile_at_g(..., None, nonmatching=True)`, the unit's configured compiler, linked-ELF relocation resolution and expected symbol extent. All overlays use their configured -G0; no flags or signatures changed. All 22 primary entries reproduce stageasm48's end figures. `tools/dupes.py --list` finds only the owned st00 pair and the four-copy owned ring families; no newly excluded foreign copy. Existing functests remain present. The four additional ring siblings are measured below too.

Prior rounds: st0a/st0b stageasm44+48; st00/st06/st0e/st17/st19 stageasm47+48 (earlier histories remain linked there). Plans below were recorded before probes; an entry without a new idea is left unchanged.

| Overlay / function | Lines off | Built / expected B | Recent rounds | New technique / initial disposition |
|---|---:|---:|---|---|
| st0b `func_801071D0` | 13 | 196 / 200 | 44, 48 | Typed four-byte marker rows and a cursor over slots 3..8; preserve the real three-argument callee. |
| st0b `func_80114DAC` | 21 | 144 / 144 | 44, 48 | Build the RGB word through progressively accumulated channel bits, rather than the already-tried multiply or grouped expression. |
| st0b `func_80113324` | 32 | 248 / 236 | 44, 48 | Advance a texture-byte index by two alongside the packet count, instead of recomputing next=count+1. |
| st0b `func_80116728` | 46 | 772 / 772 | 44, 48 | Flatten the two flag-selection branches into an else-if chain while retaining call order and post-call player reads. |
| st0b `func_801058E4` | 98 | 1248 / 1252 | 44, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st0b `func_801102A4` | 172 | 688 / 668 | 44, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st0b `func_80110540` | 175 | 712 / 764 | 44, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st0b `func_801048FC` | 276 | 1968 / 2076 | 44, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st0b `func_80117B14` | 7 | 316 / 316 | 44, 48 | SKIP: no new device-free idea beyond typed rows, signed differences, lazy gates and the prior protected search. |
| st19 `func_80106238` | 18 | 616 / 616 | 47, 48 | Unsigned sentinel-controlled fallback loop with an explicit exhausted/found condition, instead of the signed for/break loop. |
| st19 `func_8010601C` | 28 | 544 / 540 | 47, 48 | Use one multi-access typed source-position pointer for the selected f180 row and its three components/callee argument. |
| st19 `func_80104124` | 140 | 888 / 912 | 47, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st19 `func_8010A924` | 172 | 688 / 668 | 47, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st19 `func_8010ABC0` | 175 | 712 / 764 | 47, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st0e `func_80104F10` | 20 | 400 / 400 | 47, 48 | Proposed four-word snapshot sub-record; history follow-up identifies an already-tried block-copy device, so reject it and retain the current body. |
| st17 `func_80111AB8` | 27 | 664 / 668 | 47, 48 | Factor the bounded horizontal speed magnitude and negate the sum, instead of subtracting a mask from a negative base. |
| st17 `func_80115C24` | 32 | 1092 / 1096 | 47, 48 | Reuse one live spawned-record local for sequential pool/camera/pod allocation lifetimes. |
| st17 `func_801114E4` | 172 | 688 / 668 | 47, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st17 `func_80111780` | 175 | 712 / 764 | 47, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st06 `func_80103438` | 47 | 708 / 728 | 47, 48 | Express state advancement with local case exits and a shared completion path; preserve wait-call short circuiting. |
| st06 `func_8011EEBC` | 65 | 740 / 760 | 47, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st00 `func_8010D9A8` | 73 | 392 / 312 | 47, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st00 `func_8010E6E0` | 75 | 392 / 312 | 47, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st00 `func_8011917C` | 77 | 544 / 540 | 47, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st0a `func_80110AC4` | 172 | 688 / 668 | 44, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |
| st0a `func_80110D60` | 175 | 712 / 764 | 44, 48 | Skipped after the closest-first pass: no further new device-free idea; retain the measured FUNCTIONAL body. |

## Retry results

One closer FUNCTIONAL body is retained, no promotion. All existing functests remain. Nine fresh techniques were probed; st0e's proposed snapshot was rejected after the deeper history check found the same block-copy device. The other twelve primary entries have no further new idea and are explicitly skipped. No function got worse in the retained tree.

No protected permuter run is due: the only retained function within eight lines is st0b `func_80117B14`, already searched in stageasm44 (j422). The rejected st0e copy is also historically searched, and is not eligible for another run.

| Overlay / function | Start → end lines | Form | End built / expected B | Result / remaining difference |
|---|---:|---|---:|---|
| st0b `func_801071D0` | 13 → 13 | FUNCTIONAL unchanged | 196 / 200 | Typed marker cursor worsens to 20 lines; typed index stays 13. Frame and extra outgoing stack store differ; real three-argument callee retained. |
| st0b `func_80114DAC` | 21 → 21 | FUNCTIONAL unchanged | 144 / 144 | Progressive RGB accumulation gives 23–24 lines and 148 B, rejected. Color/store register allocation remains. |
| st0b `func_80113324` | 32 → 32 | FUNCTIONAL unchanged | 248 / 236 | Independent texture-byte index gives 38 lines and 224 B, rejected. Loop/frame/packet-store scheduling remains. |
| st0b `func_80116728` | 46 → 46 | FUNCTIONAL unchanged | 772 / 772 | Flattened flag chain gives 54 lines and 784 B, rejected. Call order and post-call player reads retained. |
| st0b `func_801058E4` | 98 → 98 | FUNCTIONAL unchanged | 1248 / 1252 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Existing frame/control-flow mismatch remains. |
| st0b `func_801102A4` | 172 → 172 | FUNCTIONAL unchanged | 688 / 668 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Family loop/register allocation remains; all four owned copies unchanged. |
| st0b `func_80110540` | 175 → 175 | FUNCTIONAL unchanged | 712 / 764 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Family loop/register allocation remains; all four owned copies unchanged. |
| st0b `func_801048FC` | 276 → 276 | FUNCTIONAL unchanged | 1968 / 2076 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Existing frame/control-flow mismatch remains. |
| st0b `func_80117B14` | 7 → 7 | FUNCTIONAL unchanged | 316 / 316 | Skipped: no new device-free idea; prior protected 30m search j422 already rejected device results. Comparison scheduling remains. |
| st19 `func_80106238` | 18 → 14 | FUNCTIONAL improved | 616 / 616 | Retained found-or-exhausted do-loop, matching the asm search termination at 80106420–8010645C. Score 1065→465, exact extent. Initial unsigned loop stays 18; short-circuit form gives 16 but 612 B; explicit terminal bound gives 14/616. Selector/collision registers and branches remain. |
| st19 `func_8010601C` | 28 → 28 | FUNCTIONAL unchanged | 544 / 540 | Multi-access selected-position pointer gives 39 lines, 544 B, rejected. Saved-register allocation remains. |
| st19 `func_80104124` | 140 → 140 | FUNCTIONAL unchanged | 888 / 912 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Existing frame/control-flow mismatch remains. |
| st19 `func_8010A924` | 172 → 172 | FUNCTIONAL unchanged | 688 / 668 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Family loop/register allocation remains; all four owned copies unchanged. |
| st19 `func_8010ABC0` | 175 → 175 | FUNCTIONAL unchanged | 712 / 764 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Family loop/register allocation remains; all four owned copies unchanged. |
| st0e `func_80104F10` | 20 → 20 | FUNCTIONAL unchanged | 400 / 400 | Proposed snapshot yields 6 apparent differing lines at 400 B, but repeats the fix→fix2 block-copy device recorded in hard-dwaudit and whole-copy probes in stageasm41/47. Rejected in scratch, no promotion or second search (stageasm27 vd6i1oln already searched). Keep field copies and 20 lines. |
| st17 `func_80111AB8` | 27 → 27 | FUNCTIONAL unchanged | 664 / 668 | Negated bounded horizontal magnitude gives 31 lines / 660 B; factoring all negative magnitudes gives 41 / 652. Both rejected. Existing single RNG draw retained. |
| st17 `func_80115C24` | 32 → 32 | FUNCTIONAL unchanged | 1092 / 1096 | Reusing a spawned-record local across three allocation lifetimes gives 120 lines / 1092 B, rejected. Constant/register allocation remains. |
| st17 `func_801114E4` | 172 → 172 | FUNCTIONAL unchanged | 688 / 668 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Family loop/register allocation remains; all four owned copies unchanged. |
| st17 `func_80111780` | 175 → 175 | FUNCTIONAL unchanged | 712 / 764 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Family loop/register allocation remains; all four owned copies unchanged. |
| st06 `func_80103438` | 47 → 47 | FUNCTIONAL unchanged | 708 / 728 | Shared completion path across cases 0/1/2/4 gives 53 lines / 712 B, rejected. Case 3/5 increments must precede their later calls; existing short-circuit gates retained. |
| st06 `func_8011EEBC` | 65 → 65 | FUNCTIONAL unchanged | 740 / 760 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Existing frame/control-flow mismatch remains. |
| st00 `func_8010D9A8` | 73 → 73 | FUNCTIONAL unchanged | 392 / 312 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Existing frame/control-flow mismatch remains. |
| st00 `func_8010E6E0` | 75 → 75 | FUNCTIONAL unchanged | 392 / 312 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Existing frame/control-flow mismatch remains. |
| st00 `func_8011917C` | 77 → 77 | FUNCTIONAL unchanged | 544 / 540 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Existing frame/control-flow mismatch remains. |
| st0a `func_80110AC4` | 172 → 172 | FUNCTIONAL unchanged | 688 / 668 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Family loop/register allocation remains; all four owned copies unchanged. |
| st0a `func_80110D60` | 175 → 175 | FUNCTIONAL unchanged | 712 / 764 | Skipped: no further fresh device-free technique after reading the prior rounds; measured body retained. Family loop/register allocation remains; all four owned copies unchanged. |

## Remaining eligible ranking

All remain FUNCTIONAL. Figures use the real unit, linked-ELF relocation resolution and expected symbol extent. The st0e row remains eligible only for a different, device-free technique.

| Overlay / function | Lines off | Built / expected B |
|---|---:|---:|
| st0b `func_80117B14` | 7 | 316 / 316 |
| st0b `func_801071D0` | 13 | 196 / 200 |
| st19 `func_80106238` | 14 | 616 / 616 |
| st0e `func_80104F10` | 20 | 400 / 400 |
| st0b `func_80114DAC` | 21 | 144 / 144 |
| st17 `func_80111AB8` | 27 | 664 / 668 |
| st19 `func_8010601C` | 28 | 544 / 540 |
| st0b `func_80113324` | 32 | 248 / 236 |
| st17 `func_80115C24` | 32 | 1092 / 1096 |
| st0b `func_80116728` | 46 | 772 / 772 |
| st06 `func_80103438` | 47 | 708 / 728 |
| st06 `func_8011EEBC` | 65 | 740 / 760 |
| st00 `func_8010D9A8` | 73 | 392 / 312 |
| st00 `func_8010E6E0` | 75 | 392 / 312 |
| st00 `func_8011917C` | 77 | 544 / 540 |
| st0b `func_801058E4` | 98 | 1248 / 1252 |
| st19 `func_80104124` | 140 | 888 / 912 |
| st0b `func_801102A4` | 172 | 688 / 668 |
| st19 `func_8010A924` | 172 | 688 / 668 |
| st17 `func_801114E4` | 172 | 688 / 668 |
| st0a `func_80110AC4` | 172 | 688 / 668 |
| st0b `func_80110540` | 175 | 712 / 764 |
| st19 `func_8010ABC0` | 175 | 712 / 764 |
| st17 `func_80111780` | 175 | 712 / 764 |
| st0a `func_80110D60` | 175 | 712 / 764 |
| st0b `func_801048FC` | 276 | 1968 / 2076 |

No naming pass is due because no function changed tier. No family body was changed. The twelve primary entries not retried and the four ring siblings are explicitly shown in both tables. Final normal/sanitizer farm evidence belongs to the exact-SHA task report.
