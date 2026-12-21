# m7-solsw36 r1: FUNCTIONAL to MATCHING retry results

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`, branch `solsw36`.
Result: **0 promoted / 2 fresh misses / 14 not retried after the prior-attempt screen**.
All 16 pool functions were freshly measured. Conversion work ended at 22:46 PST
on 2026-11-03, before the next 00:30 cutoff. Every trial was restored; no source,
header, fixture, compiler setting, claim row or symbol changed.

## Measurement method

Generated the missing expected objects with `make expected`. Baselines used
`tools/diff.py FUNC --unit UNIT --nonmatching`, with each configured overlay's
unchanged **-G0 / -O2** pipeline. Sandbox compiler attempts failed in MASPSX with
`FileNotFoundError: '-G0'`; approved execution outside the sandbox produced the
actual measurements below. Those infrastructure failures are not source scores.

Trials used `--nonmatching --by-name` with a separate restored-source control.
By-name scores are compared only with that control, not the address-resolved
baseline. No by-name result was treated as a promotion. No permuter, farm test,
local PC test or foreign family port was run.

## Baselines and prior-attempt screen

The three priority functions were investigated first. A measured zero in a
refused form is still FUNCTIONAL. Times are approximate active audit/trial time;
the shared measurement pass was parallel.

| Unit | Function | Lines / score | C / target B | Result; minutes | Prior evidence and remaining issue |
|---|---|---:|---:|---|---|
| st19/sparks_and_particles | `func_8010FCD4` | 72 / 4021 | 384 / 436 | unchanged, not retried; 1 | `hard-m7-stageasm22.md`, `hard-m7-stageasm41.md`, `hard-m7-retry2a.md`: the output word includes an uninitialized stack halfword. Named constants do not make that output defined. |
| st19/sparks_and_particles | `func_80110630` | 1 / 200 | 148 / 148 | unchanged, not retried; 1 | `hard-m7-stageasm41.md`, `hard-m7-stagesingle3.md`: typed callback/table, read-and-pass pointer, split flow, sentinel switch and goto forms already tried. The target has a redundant callback-argument move in the jalr delay slot; closer searches used UB/devices. |
| st17/scene_text_groups | `func_8010787C` | 0 / 0 (device) | 116 / 116 | unchanged, not retried; 1 | `hard-m7-families18.md`, prior `hard-m7-solsw13.md`: +0x4E0 is an address passed once after calls. It is neither an early memory load nor a pointer with two distinct field uses. D7 still applies. |
| st00/scene_actors | `func_8010C6B8` | 40 / 3943 | 356 / 360 | unchanged, not retried; <1 | `hard-m7-stagefam6.md`, `hard-m7-stagerule1.md`, prior `hard-m7-solsw4.md`: typed cursor and no-call counter-pointer alternatives already tried; the old closest form also requires a volatile cursor. |
| st00/scene_actors | `func_8010D9A8` | 35 / 2764 | 316 / 312 | unchanged, not retried; <1 | `hard-m7-stagefam6.md`, prior `hard-m7-solsw4.md`: an immutable global counter pointer, fully consumed before the call, already ties this baseline. No repeat. |
| st00/scene_actors | `func_8010E6E0` | 35 / 2489 | 316 / 312 | unchanged, not retried; <1 | Same 312 B family and constraint as `func_8010D9A8`; no new matching form to port. |
| st00/scene_actors | `func_80110070` | 0 / 0 (device) | 244 / 244 | unchanged, not retried; <1 | `hard-m7-stagefam4.md`: the zero uses three position self-stores (D2). Independent-store permission does not allow self-stores. |
| st00/scene_actors | `func_8011085C` | 13 / 260 | 836 / 836 | unchanged, not retried; <1 | `hard-m7-stagefam4.md`, `hard-m7-stagebig1.md`, prior `hard-m7-solsw22.md`: honest position types, separate effect result, arm duplication and pointer/store orders already tried. Prologue pointer order still differs. |
| support/support_screen | `func_801D8490` | 8 / 250 | 148 / 148 | unchanged, not retried; <1 | `hard-m7-swfix15.md`, `hard-m7-leftover1.md`: base/index/head/tail/OT expressions and earlier searches already tried. No pointer/integer round trip or negated index introduced. |
| support/support_screen | `func_801D9388` | 0 / 0 (device) | 380 / 380 | unchanged, fresh miss; 2 | Fresh typed selection-state plus once-set scale trial below; the old matching body still has the early selection carry and cross-global indexing. |
| support/support_screen | `func_801D9C74` | 574 / 20384 | 2864 / 2920 | unchanged, not retried; <1 | `hard-m7-leftover1.md`, `hard-m7-stageasm54.md`, prior `hard-m7-solsw12.md`: screen-pointer/accessor/barrier alternatives already tried. Pool/state alias order must be preserved. |
| support/support_screen | `func_801DA7DC` | 196 / 11631 | 856 / 892 | unchanged, fresh miss; 1 | Fresh fully consumed local reuse below; no repeat of the earlier named-color/tag/CLUT or screen-pointer alternatives. |
| st06/path_movers_and_talkers | `func_80112C9C` | 0 / 0 (device) | 284 / 284 | unchanged, not retried; <1 | `hard-m7-devsweep2.md`, `hard-m7-retry2a.md`: overlapping word and halfword stores remain refused. Rewording the D10 comment would not remove them. |
| st06/path_movers_and_talkers | `func_80112F34` | 0 / 0 (device) | 280 / 280 | unchanged, not retried; <1 | Same refused overlapping-store form as `func_80112C9C`; independent-store ruling does not apply to overlapping bytes. |
| st1d/interactive_object | `func_80113238` | 3 / 15 | 1080 / 1080 | unchanged, not retried; <1 | `hard-m7-retry1a.md`, prior `hard-m7-solsw13.md`: typed two-field group plus carry-free stores was already measured at zero, but retains cancelling multiply/divide arithmetic. Removing that cancellation was already measured at 41 lines. |
| st1d/interactive_object | `func_80113788` | 21 / 693 | 344 / 352 | unchanged, not retried; <1 | `hard-m7-stagefam1.md`, `hard-m7-stageasm52.md`, prior `hard-m7-solsw13.md`: early +0x308 address only supplies one word store; no honest second field use. |

## Fresh misses

### support `func_801D9388`

The previous round tried the scale constant and real direction scalar. This
trial combined the once-set constant with the existing whole `SupScreen` view:
move that type before this function, expose its real direction halfword at
offset 0x92, and use a late `screen` pointer for the scroll reset, direction
reset and selection store. The selection lookup stays at its final store,
after both resets. `const s32 scale = 0x200` stands before the loop and is used
for all three scale-field stores, corresponding to the original saved constant
(11-01 named-constant ruling, extended 11-02). No early selection local remains.

Restored by-name control: **8 lines / score 40, 380 B** (address-resolved control
is MATCH). Candidate: **35 lines / score 1765, 388 / 380 B**. No improvement;
the function and temporary type movement/field addition were restored exactly.
No new layout declaration or scalar/array change is committed.

### support `func_801DA7DC`

Tested the 11-02 fully-consumed-local reuse ruling: one neutral `extent` local
holds the loaded scroll value, then its scale, then the wrapping product, then
the final width. The previous value is fully consumed at each assignment. All
primitive accesses, call order and existing alias barriers stay in place.

Restored by-name control: **196 lines / score 11626, 856 / 892 B**. Reuse with
ordinary signed division by 16: **225 / 12036, 856 / 892 B**. Reuse with the
original sign-adjusted shift spelling: **224 / 11921, 856 / 892 B**. Both miss;
the original body was restored exactly. These were scratch comparisons, not
new FUNCTIONAL implementations or PC equivalence claims.

## Exact-assembly families

Fresh `tools/families.py --json` inventory, keyed by both unit and function.
Other copies are outside the pool and untouched. No promotion means no port.

| Size B | Pool members | Other copies |
|---:|---|---|
| 116 | st17 `func_8010787C` | st06 `func_80115F34`; st0b `func_801028E8`, `func_80102F24`, `func_8010355C`; st17 `func_80109CA4` |
| 244 | st00 `func_80110070` | st05 `func_80122764`; st06 `func_8011DEA8`; st09 `func_80113878`; st0a `func_80112638`; st0b `func_80111558`; st13 `func_80102C7C`; st14 `func_801107AC`; shl_05 `func_800D935C` |
| 280 | st06 `func_80112F34` | st06 `func_8010C0F4`, `func_8010DD70`, `func_8010E234` |
| 312 | st00 `func_8010D9A8`, `func_8010E6E0` | none |
| 352 | st1d `func_80113788` | st00 `func_80107060`; st09 `func_8010A68C`; st0e `func_801019DC`; st13 `func_8010C0DC`; st14 `func_801087E0`; st1a `func_8010D124` |
| 360 | st00 `func_8010C6B8` | st02 `func_80102ADC` |
| 836 | st00 `func_8011085C` | st09 `func_80114A18` |
| 1080 | st1d `func_80113238` | st00 `func_80106B10`; st09 `func_8010A13C`; st14 `func_80108290`; st1a `func_8010CBD4` |

The other seven pool functions have no exact-assembly family in this inventory.
No new ruling question is raised. No naming pass or functest retirement is due:
all functions retain their existing FUNCTIONAL guards, names and proof fixtures.
