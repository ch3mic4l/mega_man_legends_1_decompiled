# m7-solsw129 r1: FUNCTIONAL to MATCHING retries

2026-11-06, branch `solsw129`, base `960e701b6389819d53523704c39fe2bbc4871270`.
One promotion, nine misses, zero untried functions. Three misses were screened
against prior measurements rather than repeating logged forms. All nine stage
bodies remain unchanged and FUNCTIONAL. No shared layout or compiler setting
changed. No permuter, farm test or local PC test ran.

## Method and ordering

Ran `make expected`, then `.venv/bin/python tools/diff.py FUNC --unit UNIT
--nonmatching` for all ten pool entries. All units use the configured overlay
`-G0`. The sandboxed legacy compiler produced no assembly (MASPSX then reported
`FileNotFoundError: '-G0'`); the unchanged pipeline succeeded outside the sandbox.
This setup failure was not scored. Measurements used current linked ELFs and
address resolution, without `--by-name`.

The seven baseline MATCHes were considered first, then the one-line st15
`func_80101B94`, then the three-line `func_80100FF0` / `func_80101524`. Every
baseline still contained the refused cast word store at +0x15C; baseline MATCH
alone was not a promotion.

New stage probes replaced that word store with actual `StgRec.f15C` and `f15E`
halfword assignments, then reversed those independent assignments (11-01
independent-store ruling). For st06 `func_80117160` and st17 `func_801050C8`,
the immediately overwritten zero upper half was omitted: there is no intervening
read or call before the final colour store. Other statements and calls stayed
in their original order. Probes were compiled in scratch files using
`formlint.compile_variant` and judged by `diff.diff_function`, with the unit's
configured pipeline and current linked ELF. No stage source file was edited.

## Measurements

Each score is differing lines / asm-differ score. Sizes are built / target bytes.
The two store orders produced the same result except where shown.

| Unit / function | Existing refused baseline | Fresh legal typed fields | Reversed fields | Best legal size | Disposition |
|---|---|---|---|---|---|
| st15 `func_801019D0` | MATCH | 8 / 915 | 8 / 915 | 84 / 80 | unchanged; separate halfword stores and constant allocation |
| st15 `func_80101C40` | MATCH | 8 / 915 | 8 / 915 | 84 / 80 | unchanged; same in-pool family form |
| st06 `func_80117160` | MATCH | 1 / 200 | 4 / 215 | 304 / 304 | unchanged; `sh` at +0x15C versus the target's `sw` |
| st17 `func_80104F98` | MATCH | 16 / 1220 | 16 / 1220 | 308 / 304 | unchanged; split stores and scheduling |
| st17 `func_801050C8` | MATCH | 1 / 200 | 4 / 215 | 420 / 420 | unchanged; `sh` at +0x15C versus `sw` |
| st15 `func_80100FF0` | 3 / 15 | 10 / 1025 | 10 / 1025 | 116 / 116 | unchanged; split stores, allocation and literal/symbol rendering |
| st15 `func_80101B94` | 1 / 5 | not repeated | not repeated | prior: 176 / 172 | unchanged; prior legal best 12 / 1045 |
| st15 `func_80101524` | 3 / 15 | not repeated | not repeated | prior: 128 / 124 | unchanged; prior legal best 13 / 735 |
| st15 `func_80101DF8` | MATCH | not repeated | not repeated | prior: 140 / 136 | unchanged; prior legal best 2 / 300 |

The last three legal figures are explicitly prior results from
`hard-m7-astrasw3.md`, not new measurements. That pass already tried direct
typed halfwords, reversed halfwords and the documented `StgScale` view. Its
st15 loop and brightness work also references `hard-m7-devsweep1.md`,
`hard-m7-stageasm26.md`, `hard-m7-stageasm46.md`, `hard-m7-stageasm51.md`,
`hard-m7-stagesingle3.md` and `hard-m7-retry10b.md`; the now-approved brightness
local is already present. Those forms were not repeated. The one-pass block
and constant-order attempts for `func_80100FF0` in `hard-m7-families3.md` and
`hard-dwaudit.md` were also not repeated. `hard-m7-cast15c.md` records the
underlying D14 refusal for all ten pool entries.

## SUPPORT promotion

`func_801D8704` uses the existing `SupCmd` record from `include/support.h`
throughout, replacing its mixed `StgMove` / `StgRec` views. This is the actual
SUPPORT command/model record: `Support_call_handler_b` passes the second buffer,
`Support_draw_models` draws it, and sibling `func_801D85D4` already initializes
the first buffer through the same `SupCmd` type. Its position, previous
position, fixed-point position, rotation, state byte and two control words
are already named in that header. No type or field was added or retyped.

All field accesses now use one existing, honest record type. In particular,
`cmd->f15C` is already a `u32` member of `SupCmd`; there is no cast across
`StgRec` halfwords, union, overlapping upper-half write or substitute stage
layout. The public `void *` handler signature remains the table's `SupCmdFn`
signature. This uses the real-type rule and does not rely on a D14 exception.

The scratch form and normal linked build both match, 200 / 200 bytes. The
plain-form audit found one removable `(u8)` cast on the state increment; it
was removed, and the function still matches with zero remaining variants.
The existing equivalence fixture stays registered and unchanged for the
orchestrator's tests. The separate naming pass proposes `Support_model_b_init`
without renaming its out-of-pool fixture.

## Families, timing and remaining question

`tools/families.py --json` found two exact pool families: the 80-byte pair
`st15:func_801019D0` / `st15:func_80101C40`, both measured, and the 116-byte
family rooted at `st15:func_80100FF0`, whose out-of-pool members are
`st18:func_80101644`, `st1e:func_8010227C` and `st1e:func_80102A88`. These three
copies were not touched. No other exact pool entry has a family in that census.

Focused compiler probing took under one minute per stage function; the three
history-only screens took under one minute each, excluding shared setup.
SUPPORT's record review, promotion and naming took approximately ten minutes,
including checks (a rounded estimate). All work remained below the 45-minute per-function cap.

The remaining stage cases need an approved canonical representation of their
scale/colour fields before a word-store route can be considered. The existing
SUPPORT-specific record is not evidence for retyping stage actors. No new
union, word overlay, frame assumption or compiler-setting question is proposed.
