# m7-solsw60 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `3c69430867bcdab6420bfcbf159948317a40d3cb`; branch `solsw60`.
Result: **0 promoted / 3 fresh misses / 13 without a fresh source form**.
All 16 pool functions were scored and their earlier attempts screened. All are
FUNCTIONAL in this checkout and retain their original source and fixtures.
Conversion work ended at about 01:42 PST on 2026-11-04, before the 03:35 cutoff.

## Measurement method

The entry survey used `tools/diff.py FUNC --unit UNIT --nonmatching` after
`make expected`. Both assigned main files use their configured -G32; overlays
use -G0. No compiler setting was changed. The sandboxed legacy compiler produced
no assembly and MASPSX reported missing `-G0`/`-G32` input files. Successful
measurements used the same compiler pipeline outside that sandbox; setup errors
are not scores.

Fresh trials used explicit, individually written C alternatives. Isolated trials
made only the selected FUNCTIONAL block plain C in a scratch translation unit,
compiled by `gprobe.compile_c` with `m2ctx.unit_compiler`, and compared it with
the expected object using `diff.diff_function`, by symbol name. Each has a
same-mode control. The initial st04 declaration-order probe also used
`diff.py --nonmatching --by-name`; its production file was then restored exactly.
No permuter or generated search ran. No source change was retained.

## Fresh misses

### st04 `func_80107264` — about 8 focused minutes

This was the first source trial, as requested. Prior: `hard-m7-stageasm21.md`,
`hard-m7-stagesingle1.md`, `hard-m7-solsw13.md`, and prior
`hard-m7-solsw39.md`. Earlier byte-width, position-store grouping, array-alias
and standalone restore-store probes were not replayed as new work.

The existing `StgSub64` tail has distinct fields at +0, +4 and +0x3E, so its
early address is covered by the 2026-10-26 typed-sub-record ruling. Declaring
that real tail before the player pointer fixes the saved-register order.
Combining that change with the previously documented independent restore-store
order recovers the target size, but still does not match. The last variant puts
the magnitude store in each complete sign arm (2026-11-02 arm duplication),
without an early one-use address or carried field value.

| Explicit isolated form | Lines | Score | C / target B |
|---|---:|---:|---:|
| Original control | 66 | 2409 | 740 / 744 |
| Existing typed tail declared before player | 60 | 2165 | 740 / 744 |
| Same, with tail flags restored before player flags | 46 | 1640 | 744 / 744 |
| Same, with magnitude stored in both sign arms | 49 | 1855 | 744 / 744 |

The first two figures also reproduce in the full NON_MATCHING by-name mode.
The entry survey, with address resolution, is 71 / 2559. Those modes are not
credited against one another. Remaining differences include case-0 load/store
scheduling and case-3 register allocation. Original FUNCTIONAL body restored;
fixture unchanged.

### main `StgFx_spray` — about 4 focused minutes

Prior: `hard-m7-mainbig2.md`, `hard-m7-mainrule1.md`, and prior
`hard-m7-solsw9.md`, `hard-m7-solsw15.md`, `hard-m7-solsw27.md`,
`hard-m7-solsw44.md`. Earlier clamp swaps, parameter-width changes,
decrementing counters and consumed selection/type locals were not replayed.

Three fresh isolated forms were measured: scope the readonly loaded step over
the random angle and loop; initialize the existing full-width probability
snapshot immediately before its loop; or perform the step-table load in each
complete count-clamp arm. The scope contains the actual step consumer and loop;
it is not an empty reload boundary. No parked constant or frame local was added.

| Explicit isolated form | Lines | Score | C / target B |
|---|---:|---:|---:|
| Original control | 4 | 46 | 764 / 764 |
| Readonly loaded step scoped over angle and loop | 4 | 46 | 764 / 764 |
| Probability snapshot initialized after angle draw | 28 | 316 | 768 / 764 |
| Step lookup in both complete count-clamp arms | 57 | 1746 | 776 / 764 |

The original control still differs only in the prologue's saved argument order.
The full NON_MATCHING survey is 25 / 151; its extra relocation/layout differences
are not a source improvement. No matching form; original body and fixture kept.

### main `Stage_effect_pickup_test` — about 3 focused minutes

Prior: `hard-m7-swfix24.md`, `hard-m7-mainnineteenth1.md`,
`hard-m7-mainold1.md`, and prior `hard-m7-solsw9.md`,
`hard-m7-solsw27.md`, `hard-m7-solsw44.md`. The earlier integer-address
round trip is expressly refused and was not repeated.

Fresh alternatives remove the assigned-in-argument `row16` device, keep native
table pointers, widen the loaded reach, and spell doubled bounds directly.
That is a control for two new forms: reuse the fully consumed x displacement
for z and then y (2026-11-02 reuse ruling), or use a short-circuit conjunction
for the three box checks. The conjunction preserves the x, z, y read order.

| Explicit isolated form | Lines | Score | C / target B |
|---|---:|---:|---:|
| Original control, including historical row16 device | 10 | 470 | 296 / 296 |
| Native pointers, word reach, plain reward arguments | 8 | 410 | 296 / 296 |
| Same, with consumed displacement reused across axes | 46 | 1680 | 300 / 296 |
| Same, with short-circuit box gate | 8 | 410 | 296 / 296 |

No exact result. Original FUNCTIONAL code and its equivalence fixture remain;
the old device is not promoted or presented as plain C.

## Measured pool and screened exclusions

Entry figures are the fresh configured NON_MATCHING survey: lines / score,
built / expected bytes. Untried means no fresh source form after history review,
not an omitted measurement. Shared survey/history time is excluded from the
focused trial estimates above.

| Function | Unit | Entry lines / score; bytes | Result and reason |
|---|---|---:|---|
| `func_80107264` | st04/text_801061D8 | 71 / 2559; 740 / 744 | Fresh miss above. |
| `func_800441CC` | main/game_80043F34 | 65 / 2925; 572 / 592 | Untried: kind dispatch, shared draw tails, mask local and genuine player fields already measured; mainsecond2/mainretry4/5, prior solsw9/44. Reloads after the opaque callback must remain after it. |
| `func_8004441C` | main/game_80043F34 | 115 / 1360; 1308 / 1296 | Untried: real velocity/acceleration pair and two honest field uses already measured; mainfifteenth1/mainbig5, prior solsw9/27. No new frame or allocation form. |
| `StgFx_spray` | main/game_80043F34 | 25 / 151; 764 / 764 | Fresh miss above. |
| `func_80045FE4` | main/game_80043F34 | 2 / 260; 36 / 36 | Untried: dead result copy and return-delay schedule; redundant-branch/width/temp forms already logged, mainbig4/mainrule1/retry3a, prior solsw27/44. |
| `func_80046008` | main/game_80043F34 | 2 / 260; 36 / 36 | Untried: exact in-pool twin of preceding wrapper, same blocker. |
| `Stage_effect_pickup_test` | main/game_80043F34 | 22 / 810; 296 / 296 | Fresh miss above. |
| `func_80046B34` | main/game_80043F34 | 65 / 1875; 1032 / 1028 | Untried: real spray/scale records, counters, decoded rows and consumed-row reuse already measured; maintwentyfirst1/mainbig5, prior solsw9/27/44. |
| `StgFx_refill_spray_entries` | main/game_80043F34 | 131 / 12525; 208 / 528 | Untried: unrolled stores, real sample-index array and typed replication cursors already tried; mainseventh1/hard-ptrorder, prior solsw9/27. No qualifying new frame evidence. |
| `func_80063BC8` | main/game_80063BA8 | 5 / 125; 100 / 104 | Untried: independent absolute active-byte store remains different; exact negative subscript is UB, mainseventh1/retry11b, prior solsw4/21/48. |
| `func_80063C30` | main/game_80063BA8 | 31 / 823; 704 / 704 | Untried: active-byte load/base sharing remains; the same negative-array-subscript workaround is refused, same prior records. |
| `func_8010D3E4` | st03/text_8010CD68 | 1 / 100; 32 / 28 | Untried: return-delay instruction overlaps the following entry, retry7c, prior solsw4/53. No boundary or ABI change. |
| `func_8010D400` | st03/text_8010CD68 | 16 / 494; 176 / 192 | Untried: same overlapping-entry contract, including the +4 alias, same prior records. |
| `func_8010FCD4` | st19/sparks_and_particles | 72 / 4021; 384 / 436 | Untried: older closer form has parked constants and an unwritten output halfword, retry2a, prior solsw4/36/54. No new defined matching form. |
| `func_80110630` | st19/sparks_and_particles | 1 / 200; 148 / 148 | Untried: callback argument delay slot; typed callbacks/record, split flow and goto already tried, stagesingle3/stageasm22/41/retry2a, prior solsw36/54. |
| `func_8012C1C0` | st1a/terminal_messages | 17 / 405; 104 / 104 | Untried: width, corner/cell/result, bounds and consumed-local forms exhausted, stageasm42/52/singlerule1/retry2a, prior solsw20/24/39. |

## Family and scope boundary

`tools/families.py --json` finds one family involving this pool: the two 36-byte
main wrappers `func_80045FE4` and `func_80046008`, both in pool. No foreign copy
needs a port. Other pool functions have no family entry in that census.

No promotions, naming changes, declarations, fixtures, compiler settings or
claims rows changed. The D1 measure-first approvals for `func_80018534` and
`func_8001246C` were not exercised: neither is in this pool. No new ruling is
requested. No farm test or local PC test ran, per the brief.
