# m7-stageasm48: main cleanup and near-miss retries

Base: `f4618d71b7393fb7a9d6061d56c0d94edb9769d4`, the merge of master `f73e56577` into lane1's `ca59e3ef2`. The merge passed `make check` and `make pc-check` before follow-up work.

## Step 0: merged-tree measurements

Measured through each real unit with `tools/diff.py FUNC --nonmatching`, overlay `-G0`, main `-G32`. No per-function flags changed. The pool has no copy in the excluded active overlays. The two ring pairs also have exact st17/st19 siblings; a retained family fix must cover all four copies. `tools/dupes.py --list` was checked before probing. All pool functions have existing functests.

| Overlay / function | Lines off | Built / expected B | Newest prior hard doc and approach |
|---|---:|---:|---|
| st0b `func_80117B14` | 7 | 316 / 316 | [stageasm44: typed six-byte rows and direct comparison branches; protected 30m search rejected all outputs](hard-m7-stageasm44.md) |
| st0b `func_801071D0` | 14 | 196 / 200 | [stageasm44: typed two-word initialization, marker slots 3..8; real three-argument row-table callee](hard-m7-stageasm44.md) |
| st0b `func_80114DAC` | 21 | 144 / 144 | [stageasm44: grouped RGB OR tree; typed scale view/counter preloads rejected](hard-m7-stageasm44.md) |
| st0b `func_80113324` | 36 | 248 / 236 | [stageasm44: typed quad sources; one-based/cursor loops rejected](hard-m7-stageasm44.md) |
| st0b `func_80116728` | 47 | 772 / 772 | [stageasm44: typed player/named pointer probes rejected](hard-m7-stageasm44.md) |
| st0b `func_801058E4` | 99 | 1248 / 1252 | [stageasm44: typed actor tail; inline views rejected](hard-m7-stageasm44.md) |
| st0b `func_801102A4` | 172 | 688 / 668 | [stageasm44: ring-row/counter probes worsened extent](hard-m7-stageasm44.md) |
| st0b `func_80110540` | 175 | 712 / 764 | [stageasm44: ring-row/counter probes worsened extent](hard-m7-stageasm44.md) |
| st0b `func_801048FC` | 276 | 1968 / 2076 | [stageasm44: typed-tail probes rejected](hard-m7-stageasm44.md) |
| st0a `func_80110AC4` | 172 | 688 / 668 | [stageasm44: ring-row/counter probes worsened extent](hard-m7-stageasm44.md) |
| st0a `func_80110D60` | 175 | 712 / 764 | [stageasm44: ring-row/counter probes worsened extent](hard-m7-stageasm44.md) |
| st0e `func_80104F10` | 20 | 400 / 400 | [stageasm47: nested unsigned lifetime gate unchanged](hard-m7-stageasm47.md) |
| st19 `func_80106238` | 26 | 612 / 616 | [stageasm47: masked-sector switch rejected](hard-m7-stageasm47.md) |
| st19 `func_8010601C` | 28 | 544 / 540 | [stageasm47: bounded side switch rejected](hard-m7-stageasm47.md) |
| st19 `func_80104124` | 140 | 888 / 912 | [stageasm47: measured; no new probe](hard-m7-stageasm47.md) |
| st17 `func_80111AB8` | 31 | 664 / 668 | [stageasm47: signed rand local rejected](hard-m7-stageasm47.md) |
| st17 `func_80115C24` | 32 | 1092 / 1096 | [stageasm47: typed fixed-position subrecord unchanged](hard-m7-stageasm47.md) |
| st06 `func_80103438` | 47 | 708 / 728 | [stageasm47: nested wait gate unchanged](hard-m7-stageasm47.md) |
| st06 `func_8011EEBC` | 65 | 740 / 760 | [stageasm47: measured; no new probe](hard-m7-stageasm47.md) |
| st00 `func_8010D9A8` | 73 | 392 / 312 | [stageasm47: measured; no new probe](hard-m7-stageasm47.md) |
| st00 `func_8010E6E0` | 75 | 392 / 312 | [stageasm47: measured; no new probe](hard-m7-stageasm47.md) |
| st00 `func_8011917C` | 79 | 544 / 540 | [stageasm47: measured; no new probe](hard-m7-stageasm47.md) |

The current `func_80116728` is 47 lines off (the prior document records 46); all other pool figures reproduce the prior end figures. The unmodified ring siblings measure 172 lines, 688/668 B (`st17 func_801114E4`, `st19 func_8010A924`) and 175 lines, 712/764 B (`st17 func_80111780`, `st19 func_8010ABC0`).

## Mainbig5 carried cleanup

`func_800477A0`: 136 to 88 lines, 1072/1064 to 1064/1064 B. Two diagonal assignments and the RotMatrixY argument use the real matrix member. Packed word clears also initialize padding, and the first diagonal remains a byte view: typing it too worsens to 157 lines. The all-halfword typed rewrite is 175 lines at 1108 B and is rejected. The angle tag and redundant offset header are removed.

`func_8001FE38`: 1 to 1 line, 1348/1348 B. Only the two string-indexing tags are removed. Both remain FUNCTIONAL. Existing tests pass: scale/fade 5675 cases, 22759 checks; formatter 49 rows plus sweeps, 200692 checks. Extentlint's two byte-view warnings on `digit + 1` and `digit[1]` are the string exception explicitly identified by the task; neither accesses a record.

## Retry results

All 22 pool functions received a new bounded probe after reading the prior attempt. Seven closer FUNCTIONAL forms are retained; no promotion or naming pass. No new protected search is due: only `st0b func_80117B14` is within eight lines, and stageasm44 already searched it for 30 minutes (j422). Its rejected device forms are not revived.

| Overlay / function | Start → end lines | Form | End built / expected B | Retained change or rejected fresh probe; remaining difference |
|---|---:|---|---:|---|
| st0b `func_80117B14` | 7 → 7 | FUNCTIONAL unchanged | 316 / 316 | Signed bounded halfword differences give 10–18 lines; lazy axis gates 21. Comparison scheduling remains. |
| st0b `func_801071D0` | 14 → 13 | FUNCTIONAL improved | 196 / 200 | Signed absent-marker bytes. Signed/descending loop probes give 14/19. Target has a larger frame and an extra outgoing argument store; keep the real three-argument callee. |
| st0b `func_80114DAC` | 21 → 21 | FUNCTIONAL unchanged | 144 / 144 | RGB multiply gives 23/148 B; age/decrement/early-return forms stay 21. Register and store scheduling remain. |
| st0b `func_80113324` | 36 → 32 | FUNCTIONAL improved | 248 / 236 | Share the right and bottom texture coordinates across the quad corners. Packed-add/group variants give 36–37. Loop, frame and packet-store scheduling remain. |
| st0b `func_80116728` | 47 → 46 | FUNCTIONAL improved | 772 / 772 | Signed player sentinel; unsigned state view also 46, component copies 98/748 rejected. Saved registers and store scheduling remain. |
| st0b `func_801058E4` | 99 → 98 | FUNCTIONAL improved | 1248 / 1252 | Signed component-status sentinels; combined flags and typed waypoint lookahead stay 99. Branch/register scheduling remains. |
| st0b `func_801102A4`, st0a `func_80110AC4` | 172 → 172 each | FUNCTIONAL unchanged | 688 / 668 each | Byte channel locals unchanged; packed addition gives 168 lines but worsens score 12825→13305 and remains oversized, rejected. Loop/register allocation remains. |
| st0b `func_80110540`, st0a `func_80110D60` | 175 → 175 each | FUNCTIONAL unchanged | 712 / 764 each | Byte channel/packed-add forms stay 175; no family edit. Loop, frame and allocation differ. |
| st0b `func_801048FC` | 276 → 276 | FUNCTIONAL unchanged | 1968 / 2076 | Bounded fixed-point multiplication and flag-mask spelling unchanged; unsigned phase gives 294/1948, rejected. Multipart actor control flow/frame remain. |
| st0e `func_80104F10` | 20 → 20 | FUNCTIONAL unchanged | 400 / 400 | Typed position copy and named movement view unchanged. Branch/register scheduling remains. |
| st19 `func_80106238` | 26 → 18 | FUNCTIONAL improved | 616 / 616 | Direct indexing of the real byte array replaces address round-trips. Actual table extent is 44 B (11 direction rows); no fake array or signature. Branches/register allocation remain. |
| st19 `func_8010601C` | 28 → 28 | FUNCTIONAL unchanged | 544 / 540 | Six-byte position copy gives 30/536, rejected; bounded fixed multiplication unchanged. Saved-register/allocation scheduling remains. |
| st17 `func_80111AB8` | 31 → 27 | FUNCTIONAL improved | 664 / 668 | Convert bounded random masks to signed values for negative velocity subtraction. One rand draw retained; no parked random copies. Registers/store scheduling remain. |
| st17 `func_80115C24` | 32 → 32 | FUNCTIONAL unchanged | 1092 / 1096 | Bounded fixed-coordinate multiplication unchanged. Constant reuse and register scheduling remain. |
| st06 `func_80103438` | 47 → 47 | FUNCTIONAL unchanged | 708 / 728 | Direct script-array argument unchanged. Intro switch/frame allocation remains. |
| st06 `func_8011EEBC` | 65 → 65 | FUNCTIONAL unchanged | 740 / 760 | Signed bounded random offset unchanged; reversed hit gate gives 73/744, rejected. Effect allocation/register scheduling remains. |
| st00 `func_8010D9A8` | 73 → 73 | FUNCTIONAL unchanged | 392 / 312 | Word counter result gives 74/388, rejected; direct counter increment unchanged. Keep cursor-zero RAM mapping and real signatures; frame/cursor scheduling remains. |
| st00 `func_8010E6E0` | 75 → 75 | FUNCTIONAL unchanged | 392 / 312 | Word counter result worsens score 4579→5101 at 75/388; direct increment unchanged. Same cursor-zero/frame constraint. |
| st00 `func_8011917C` | 79 → 77 | FUNCTIONAL improved | 544 / 540 | Plain byte UV increments; count-threshold simplification gives 82/540, rejected. Outer-loop strength reduction and register allocation remain. |
| st19 `func_80104124` | 140 → 140 | FUNCTIONAL unchanged | 888 / 912 | Bounded fixed-coordinate multiplication and explicit side branch unchanged. Preserve child-address reloads across aliasing stores and calls, and actual narrow turn-callee prototype. |

The unchanged ring siblings remain 172 lines / 688/668 B (`st17 func_801114E4`, `st19 func_8010A924`) and 175 / 712/764 B (`st17 func_80111780`, `st19 func_8010ABC0`). No family copy was edited.

## Remaining eligible ranking

No pool function was unreached. All remain FUNCTIONAL; next retry order by current distance: st0b 17B14 (7, already searched), st0b 71D0 (13), st19 6238 (18), st0e 4F10 (20), st0b 14DAC (21), st17 11AB8 (27), st19 601C (28), st0b 13324 and st17 15C24 (32), st0b 16728 (46), st06 3438 (47), st06 1EEBC (65), st00 D9A8 (73), st00 E6E0 (75), st00 1917C (77), st0b 58E4 (98), st19 4124 (140), ring668 family (172), ring764 family (175), st0b 48FC (276). The result table supplies the symbol sizes.


## Validation evidence

All seven retained pool changes pass their existing targeted functests: st0b 71D0 (10 checks), 13324 (617), 16728 (130), 58E4 (7777); st17 11AB8 (38880); st19 6238 (7303); st00 1917C (762, 370 cases and 22 flawed models rejected). Both main cleanup tests pass as recorded above. Required range/build checks and exact final-SHA farm evidence belong to `.team/m7-stageasm48-r1-report.md`; no normal or sanitizer farm verdict is claimed here before the handoff.
