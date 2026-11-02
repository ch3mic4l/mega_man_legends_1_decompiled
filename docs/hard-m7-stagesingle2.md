# m7-stagesingle2 r1: FUNCTIONAL singles in st0a, st0b, st0c, st0d, st0f, st10, st11, st12

Range base: `e531a588d` (master merged into `farmhits`; `make check` and `make pc-check` green on the merged tree).

## Step 0: census

Scope: every FUNCTIONAL (`#ifdef NON_MATCHING`) function in the eight overlays that is in no family of 2 or more
copies per `tools/families.py --json`. 38 FUNCTIONALs are in scope by overlay; 9 of them have a copy in another
overlay and are excluded as family members:

| st0b function | Its copy |
|---|---|
| `func_80115BCC` | st0d `func_8010B6E8` |
| `func_80115780` | st0d `func_8010B29C` |
| `func_80111E90` | st0d `func_801042D0` |
| `func_80115068` | st0e `func_8010D9F8` |
| `func_80115270` | st0e `func_8010DC00` |
| `func_80114E5C` | st0e `func_8010D7EC` (that copy is MATCHING: an easy family pickup for a family lane) |

(and their partners in st0d). st10 and st11 have no FUNCTIONAL singles. That leaves the 29 rows below.

Measurement: `tools/diff.py FUNC --unit UNIT --nonmatching` on the current source (the unit's own compiler,
`-G0`). "0 (with the device)" means the current FUNCTIONAL body matches only through a recorded device
(devicelint); the earlier-rounds cell gives the plain-form distance where one is recorded. Bytes are the target
symbol size from the asm header. A one-line distance on a `j` target alone is an artefact of the nonmatching
build's layout. Sorted by lines off, then size.

| # | Overlay | Function | Bytes | Lines off now | Earlier rounds | Permuter run | In / excluded |
|---:|---|---|---:|---|---|---|---|
| 1 | st0b | `func_80103858` | 104 | 0 (with the device) | devsweep2 D7, stageasm55: plain 10 lines, 92/104 B | n | **in**: same angle (typed sub-record, 2+ fields) |
| 2 | st0b | `func_80104364` | 160 | 0 (with the device) | devsweep2 D7, stageasm55: plain 10 lines, 148/160 B | n | **in**: same angle (typed sub-record, 2+ fields) |
| 3 | st0b | `func_8010179C` | 200 | 0 (with the device) | devsweep2, stageasm55: early one-field read; plain 14 lines, 196/200 B | n | **in**: same angle, a typed sub-record pointer for every field it reads |
| 4 | st0b | `func_8010295C` | 332 | 0 (with the device) | devsweep2 D7 (raw sub-record pointer across a call), stageasm55 | n | **in**: same angle (typed sub-record, 2+ fields) |
| 5 | st0b | `func_8010D118` | 368 | 0 (with the device) | devsweep2, stageasm55: early read / repeated expression, plain 4 lines | n | **in**: same angle (typed sub-record, 2+ fields) |
| 6 | st0c | `Stg_entry_setup` | 464 | 0 (with the device) | devsweep2 (rect_off reused for the entry word), famport3/4, stageasm56 (j450) | y | excluded: recorded device, searched j450, no usable gain; the st03 copy matched through `stgrect.h`, which this copy already went through in famport3/4 |
| 7 | st0b | `func_8010B6D8` | 508 | 0 (with the device) | devsweep2, stageasm55: early read, plain 5 lines | n | **in**: same angle (typed sub-record, 2+ fields) |
| 8 | st0b | `func_801045F8` | 772 | 0 (with the device) | devsweep1 D4 brightness constant, stageasm55: plain 2 lines | n | excluded: parked constant; every permuter score-0 for this device is the same device renamed (`docs/hard-m7-devsweep1.md`:85) |
| 9 | st0b | `func_80106E4C` | 288 | 1 (score 5) | devsweep2 (D7, 359cd9866), stageasm55 | n | **in**: new angle, every field of the +0x380 sub-record through one typed `StgSub380 *` (4 uses, not a single-use pointer); 1 line = only the `j` target of the nonmatching build |
| 10 | st0a | `func_8010CB1C` | 152 | 2 (score 60) | devsweep1 D4, stageasm12, stageasm44: plain 2 lines (`li a1,2` placement) | y | excluded: parked constant, the permuter score-0 is the same device (`docs/hard-m7-devsweep1.md`:55, 85) |
| 11 | st0a | `func_8010BECC` | 468 | 4 (score 30) | devsweep1 D4 (brightness-fill loop, same shape as func_80105118), stageasm12/16/44 | y (the func_80105118 run applies) | excluded: parked constant (`docs/hard-m7-devsweep1.md`:57, 85) |
| 12 | st0b | `func_80117B14` | 316 | 7 (score 255) | stageasm55, farm j422 (30 min): only devices | y | excluded: searched, only device results |
| 13 | st0b | `func_80112D10` | 520 | 7 (score 35) | stageasm55: D8 fake primitive view at +0x90 | n | excluded: the match needs the fake view; no real primitive type at +0x90 recorded |
| 14 | st0b | `func_80114A14` | 272 | 12 (score 315) | stageasm55: the permuter best duplicates the colour store | y | excluded: searched, only device results |
| 15 | st0b | `func_80105118` | 664 | 12 (score 60) | devsweep1 D4, stageasm55 | y | excluded: parked constant (`docs/hard-m7-devsweep1.md`:85) |
| 16 | st0b | `func_801071D0` | 200 | 13, size 196 vs 200 bytes (score 281) | stageasm55: dead end, 196/200 B | y | excluded: dead end with a named cause (stageasm55) |
| 17 | st0b | `func_80106278` | 728 | 20 (score 100) | devsweep2 D7, stageasm55: inline form 25 lines | n | **in** (low): the typed sub-record angle, as for func_80106E4C |
| 18 | st0b | `func_80114DAC` | 144 | 21 (score 350) | stageasm55: ~60k permuter iterations | y | excluded: searched |
| 19 | st0a | `func_8010E8A0` | 188 | 21, size 172 vs 188 bytes (score 1064) | stageasm12 (22 lines), devsweep2:242 D7 raw `u16 *` single use | n | **in**: typed sub-record angle; functest st0a_func_8010E164 |
| 20 | st0b | `func_801048FC` | 2076 | 22, size 2072 vs 2076 bytes (score 770) | stageasm55 r2 (276 -> 22 lines), farm j476; `docs/hard.md`:818 records a 6-line 2076 B form | y | **in** (low): recover the recorded 6-line form; no new permuter run |
| 21 | st12 | `func_801019EC` | 284 | 23 (score 677) | devsweep2 D5, stageasm26/46/54 (56 -> 23 lines, matrix union through eight words) | n | **in** (low): 23 lines, frame offsets and store order; no dead end named |
| 22 | st0a | `func_80111680` | 264 | 26 (score 1830) | stageasm12, devsweep1 D4 parked limit: plain cap `> 0x3200` gives `slti 0x3201`, 24 lines | n | excluded: parked constant (`docs/hard-m7-devsweep1.md`:85) |
| 23 | st0b | `func_80113324` | 236 | 32, size 248 vs 236 bytes (score 1124) | stageasm55: searched, 248/236 B | y | excluded: searched |
| 24 | st0f | `func_80103A74` | 436 | 39, size 452 vs 436 bytes (score 1618) | devsweep2:262 D7 (the inlined form not measured), stageasm26/46/51: 39 lines, 452/436 B | n | **in**: the inlined / typed form was never measured |
| 25 | st0b | `func_80116728` | 772 | 47 (score 1065) | stageasm55: searched | y | excluded: searched |
| 26 | st0b | `func_801058E4` | 1252 | 71, size 1244 vs 1252 bytes (score 1960) | stageasm55 r2 (98 -> 71 lines), farm j477; `docs/hard.md`:821 records an 11-line 1252 B form | y | **in** (low): recover the recorded 11-line form; no new permuter run |
| 27 | st0b | `func_80117F30` | 1228 | 120, size 1180 vs 1228 bytes (score 6131) | stageasm55: device, 1180/1228 B | n | excluded: device-only (stageasm55) |
| 28 | st0b | `func_80105DF4` | 748 | 141, size 712 vs 748 bytes (score 8265) | stageasm55: device, 712/748 B | n | excluded: device-only (stageasm55) |
| 29 | st0d | `func_80108040` | 1064 | 200, size 1000 vs 1064 bytes (score 12790) | sw29, stageasm17/26 (farm ujq0e6z1), devsweep2, famport2/3/4, stageasm56: 1000/1064 B | y | excluded: exhausted camera search, no fresh angle (stageasm56) |

## Results (r1, 2026-11-01)

MATCHING (device-free, functest kept, `make check` green), each with a `[stage]` and a `[sym]` commit:

| # | Function | How |
|---:|---|---|
| 5 | st0b `func_8010D118` | typed sub-record pointer with 2+ field uses replaces the early read |
| 7 | st0b `func_8010B6D8` | same angle |
| 9 | st0b `func_80106E4C` | every +0x380 field through one typed `StgSub380 *` |
| 17 | st0b `func_80106278` | typed `StgSpawnSeq` sub-record |
| 19 | st0a `func_8010E8A0` | typed +0x440 sub-record (`StgF440Blk`) |

Closer FUNCTIONAL bodies (device-free, functest passes):

| # | Function | Before | Now | What is left |
|---:|---|---|---|---|
| 20 | st0b `func_801048FC` | 22 lines, 2072/2076 B (score 770) | 10 lines, 2076/2076 B (score 60) | parts-loop `li` order, `f09` toggle register; already permuted (j476) |
| 21 | st12 `func_801019EC` | 23 lines (score 677) | 23 lines (score 313) | only frame offsets: the target frame is 0x10 larger (sp+0x10..0x1F unused); only an unused frame local (a device) gives it. **Ruling asked.** |
| 26 | st0b `func_801058E4` | 71 lines, 1244/1252 B (score 1960) | 37 lines, 1252/1252 B (score 680) | waypoint address sum order, speed clamp register, compare block, loop add order (`docs/hard.md`) |

Tried, unchanged (no honest device-free form found):

| # | Function | Finding |
|---:|---|---|
| 1, 2 | st0b `func_80103858`, `func_80104364` | the rec+0x4E0 pointer is used once, in a delay slot; a typed sub-record has no second field use |
| 3 | st0b `func_8010179C` | needs a typed 0x800BC7xx struct in main (out of scope) |
| 4 | st0b `func_8010295C` | `sub_rec = rec->f4E0` held across a call is the device; the plain form is worse (devicelint misses it: array-decay recall gap) |
| 24 | st0f `func_80103A74` | matches only with a single-use `&rec->sub` pointer; the inlined form is worse. **Ruling asked** (is a single-use typed sub-record pointer acceptable here?) |
