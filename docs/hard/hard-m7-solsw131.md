# m7-solsw131 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `960e701b6389819d53523704c39fe2bbc4871270`; branch `solsw131`.
Date: 2026-11-06. All nine assigned functions were screened and measured;
zero promotions, nine misses, zero untried. Production source is unchanged.
No compiler settings, shared headers, fixtures, or out-of-pool functions changed.
No permuter, farm test, or local PC function test was run.

## Measurement and scope

`make expected` completed first. Every pool function was scored with
`.venv/bin/python tools/diff.py FUNC --unit UNIT --nonmatching`:
all nine baseline C bodies give address-resolved `MATCH` (0 lines / score 0).
These bodies retain refused devices; that result does not permit promotion.
All three files use overlays' configured `-O2 -G0` pipeline from
`config/compilers.yaml`; no override was supplied.

Candidates were full-file copies in `/tmp/m7-solsw131`, with only the named
function's body changed. `gprobe.compile_c` used the real source's
`m2ctx.unit_compiler` configuration and `-DNON_MATCHING`; `diff.diff_function`
compared the scratch object against the expected object using the current
normal ELF and original symbol map (`diff.diff_elf(..., refuse_stale=True)`).
All numbers below are scratch, address-resolved measurements, not normal
linked promotion evidence. Figures are **differing lines / score / built bytes**.
The candidate sources, diffs, scripts, and JSON measurements remain under
`/tmp/m7-solsw131`; no generated assembly or game data is committed.

The first sandboxed measurements failed: the legacy 32-bit `cc1` received
SIGSYS, causing MASPSX to see empty stdin and report FileNotFoundError for
`-G0`. Running the unchanged configured compiler outside the sandbox resolved
that setup error. Only successful measurements are recorded below.

History was screened through the pool functions' `docs/hard*.md` hits and
source history. Relevant earlier work: `hard-m7-retry15b.md` (family 303),
`hard-m7-cast15c.md` (D14 demotions), `hard-m7-devsweep1.md`,
`hard-m7-devsweep2.md`, and `hard-m7-sweep86.md`.
The new probes avoid the logged identical-arm, early-load, cast-word, and
union solutions. Where a new control-flow spelling produces the same score
as earlier work, it is recorded as another miss, not progress.

## st0e func_80106E9C

Result: unchanged FUNCTIONAL; baseline 0 / 0 / 256 with refused identical
if/else arms (D12). Ruling: identical arms do not become plain C by renaming
or deleting their device comment. The 2026-11-03 typed-subrecord rule permits
multiple real fields, but does not excuse D12 or change frame-gap requirements.

Earlier family-303 probes already covered plain arm collapse, signed-halfword
height, a single y local, inverted outer conditional, and the basic typed
subrecord form. They were not retried as standalone candidates.
New control-flow forms and their versions using the existing `StgSubCC`
fields `f12`, `f14`, `f16` instead of raw-offset accesses:

| Form | Existing raw subrecord | Typed subrecord |
|---|---|---|
| Default `d = t - h` before the clamp; overwrite d in the clamp arm | 18 / 1114 / 232 | 18 / 1114 / 232 |
| Default `d = 0x82`; assign the unclamped delta only in else | 10 / 775 / 252 | 10 / 785 / 252 |
| Clamp arm jumps to the common final-height store | 4 / 170 / 252 | 5 / 180 / 252 |
| Store final height separately in the two real clamp arms | 4 / 170 / 252 | 4 / 170 / 252 |
| Reuse the old y local for the clamped position, then store it | 6 / 180 / 252 | 7 / 190 / 252 |
| Complete the clamp arm's tail and return early | 18 / 679 / 236 | 18 / 679 / 236 |

Best new form: **4 / 170 / 252**, target 256 B. The original's extra y-register
copy is absent; no valid replacement matches. Inherited raw-pointer and
frame-pad comments are not endorsed as promotion evidence. No production edit.
Approximately 2 minutes including shared screening and inspection, below 45 min.

`tools/families.py --json /tmp/m7-solsw131/families.json` identifies family
303 (256 B). Only st0e is in the pool. Other members, untouched:
st03 `func_80112348` (`hoverers_tile_cubes`), st05 `func_801244DC`
(`stage_objects`), st14 `func_80111330` (`boss_and_lake_group`),
st1a `func_801206A0` (`boss_and_shots`), all FUNCTIONAL.
The other eight pool functions have no family entry when matched by BOTH
unit and function name; names shared with unrelated overlays are not copies.

## st17 St17_init_stage_actor_and_link

Result: unchanged FUNCTIONAL; baseline 0 / 0 / 820. Ruling: the
2026-11-04 cast-word refusal and the overlapping +0x15C union refusal (D14).
The 2026-11-01 independent-store-order rule and the typed-subrecord rule
permit the probes below, but do not permit an overlapping word view.

| Form | Lines / score / built bytes |
|---|---|
| Actual `f15C` / `f15E` fields, preserving both halves of the initial word | 1 / 200 / 820 |
| Existing `StgScale` view: write `colour`, then `z` | 20 / 390 / 824 |
| Copy one initialized, complete eight-byte `StgScale` to +0x158 | 59 / 2509 / 872 |

Target: 820 B. Best tried: **1 / 200 / 820**.
The sole difference is the typed halfword `sh` in place of the original
word `sw` at +0x15C. The transient upper-half clear is removed before the
later colour assignment. No permitted form gives the original word store.
The aggregate-copy form adds loads/stores and frame work; it is not an
improvement. No new layout, union, word cast, early load, volatile access,
or compiler setting was introduced. No production edit; no family copy.
Approximately 1 minute including shared screening and inspection, below 45 min.

## st17 func_8010C6DC

Result: unchanged FUNCTIONAL; baseline 0 / 0 / 420. Ruling: the
2026-11-04 cast-word refusal and the overlapping +0x15C union refusal (D14).
The 2026-11-01 independent-store-order rule and the typed-subrecord rule
permit the probes below, but do not permit an overlapping word view.

| Form | Lines / score / built bytes |
|---|---|
| Actual `f15C` / `f15E` fields, preserving both halves of the initial word | 1 / 200 / 420 |
| Existing `StgScale` view: write `colour`, then `z` | 4 / 310 / 424 |
| Copy one initialized, complete eight-byte `StgScale` to +0x158 | 39 / 2282 / 472 |

Target: 420 B. Best tried: **1 / 200 / 420**.
The sole difference is the typed halfword `sh` in place of the original
word `sw` at +0x15C. The transient upper-half clear is removed before the
later colour assignment. No permitted form gives the original word store.
The aggregate-copy form adds loads/stores and frame work; it is not an
improvement. No new layout, union, word cast, early load, volatile access,
or compiler setting was introduced. No production edit; no family copy.
Approximately 1 minute including shared screening and inspection, below 45 min.

## st17 func_8010C994

Result: unchanged FUNCTIONAL; baseline 0 / 0 / 704. Ruling: the
2026-11-04 cast-word refusal and the overlapping +0x15C union refusal (D14).
The 2026-11-01 independent-store-order rule and the typed-subrecord rule
permit the probes below, but do not permit an overlapping word view.

| Form | Lines / score / built bytes |
|---|---|
| Actual `f15C` / `f15E` fields, preserving both halves of the initial word | 29 / 535 / 708 |
| Existing `StgScale` view: write `colour`, then `z` | 29 / 535 / 708 |
| Copy one initialized, complete eight-byte `StgScale` to +0x158 | 61 / 2309 / 756 |

Target: 704 B. Best tried: **29 / 535 / 708**.
This function does not immediately overwrite the upper half: its initial
word clear is kept as two typed halfword stores before later opaque calls.
The extra instruction also shifts local code and jump-table targets, all
counted by the diff. The existing comment already rules out two final-value
halfword stores; this probe preserves the initial zero colour instead.
The aggregate-copy form adds loads/stores and frame work; it is not an
improvement. No new layout, union, word cast, early load, volatile access,
or compiler setting was introduced. No production edit; no family copy.
Approximately 1 minute including shared screening and inspection, below 45 min.

## st17 St17_init_and_step_model_negative_z

Result: unchanged FUNCTIONAL; baseline 0 / 0 / 288. Ruling: the
2026-11-04 cast-word refusal and the overlapping +0x15C union refusal (D14).
The 2026-11-01 independent-store-order rule and the typed-subrecord rule
permit the probes below, but do not permit an overlapping word view.

| Form | Lines / score / built bytes |
|---|---|
| Actual `f15C` / `f15E` fields, preserving both halves of the initial word | 1 / 200 / 288 |
| Existing `StgScale` view: write `colour`, then `z` | 3 / 305 / 292 |
| Copy one initialized, complete eight-byte `StgScale` to +0x158 | 27 / 2277 / 340 |

Target: 288 B. Best tried: **1 / 200 / 288**.
The sole difference is the typed halfword `sh` in place of the original
word `sw` at +0x15C. The transient upper-half clear is removed before the
later colour assignment. No permitted form gives the original word store.
The aggregate-copy form adds loads/stores and frame work; it is not an
improvement. No new layout, union, word cast, early load, volatile access,
or compiler setting was introduced. No production edit; no family copy.
Approximately 1 minute including shared screening and inspection, below 45 min.

## st17 St17_init_scene_descender

Result: unchanged FUNCTIONAL; baseline 0 / 0 / 184. Ruling: the
2026-11-04 cast-word refusal and the overlapping +0x15C union refusal (D14).
The 2026-11-01 independent-store-order rule and the typed-subrecord rule
permit the probes below, but do not permit an overlapping word view.

| Form | Lines / score / built bytes |
|---|---|
| Actual `f15C` / `f15E` fields, preserving both halves of the initial word | 1 / 200 / 184 |
| Existing `StgScale` view: write `colour`, then `z` | 2 / 300 / 188 |
| Copy one initialized, complete eight-byte `StgScale` to +0x158 | 29 / 2298 / 236 |

Target: 184 B. Best tried: **1 / 200 / 184**.
The sole difference is the typed halfword `sh` in place of the original
word `sw` at +0x15C. The transient upper-half clear is removed before the
later colour assignment. No permitted form gives the original word store.
The aggregate-copy form adds loads/stores and frame work; it is not an
improvement. No new layout, union, word cast, early load, volatile access,
or compiler setting was introduced. No production edit; no family copy.
Approximately 1 minute including shared screening and inspection, below 45 min.

## st17 func_8010F7DC

Result: unchanged FUNCTIONAL; baseline 0 / 0 / 360. Ruling: the
2026-11-04 cast-word refusal and the overlapping +0x15C union refusal (D14).
The 2026-11-01 independent-store-order rule and the typed-subrecord rule
permit the probes below, but do not permit an overlapping word view.

| Form | Lines / score / built bytes |
|---|---|
| Actual `f15C` / `f15E` fields, preserving both halves of the initial word | 1 / 200 / 360 |
| Existing `StgScale` view: write `colour`, then `z` | 2 / 300 / 364 |
| Copy one initialized, complete eight-byte `StgScale` to +0x158 | 28 / 2282 / 412 |

Target: 360 B. Best tried: **1 / 200 / 360**.
The sole difference is the typed halfword `sh` in place of the original
word `sw` at +0x15C. The transient upper-half clear is removed before the
later colour assignment. No permitted form gives the original word store.
The aggregate-copy form adds loads/stores and frame work; it is not an
improvement. No new layout, union, word cast, early load, volatile access,
or compiler setting was introduced. No production edit; no family copy.
Approximately 1 minute including shared screening and inspection, below 45 min.

## st1a func_8010C1C8

Result: unchanged FUNCTIONAL; baseline 0 / 0 / 140. Ruling: the
2026-11-04 cast-word refusal and the overlapping +0x15C union refusal (D14).
The 2026-11-01 independent-store-order rule and the typed-subrecord rule
permit the probes below, but do not permit an overlapping word view.

| Form | Lines / score / built bytes |
|---|---|
| Actual `f15C` / `f15E` fields, preserving both halves of the initial word | 8 / 925 / 144 |
| Existing `StgScale` view: write `colour`, then `z` | 8 / 925 / 144 |
| Copy one initialized, complete eight-byte `StgScale` to +0x158 | 27 / 2268 / 188 |

Target: 140 B. Best tried: **8 / 925 / 144**.
The original writes the complete 0x42100200 constant in one word store;
the typed fields require separate halfword stores and change scheduling.
The upper-first field order gives the same nonzero score.
The aggregate-copy form adds loads/stores and frame work; it is not an
improvement. No new layout, union, word cast, early load, volatile access,
or compiler setting was introduced. No production edit; no family copy.
Approximately 1 minute including shared screening and inspection, below 45 min.

## st1a func_8010C3CC

Result: unchanged FUNCTIONAL; baseline 0 / 0 / 184. Ruling: the
2026-11-04 cast-word refusal and the overlapping +0x15C union refusal (D14).
The 2026-11-01 independent-store-order rule and the typed-subrecord rule
permit the probes below, but do not permit an overlapping word view.

| Form | Lines / score / built bytes |
|---|---|
| Actual `f15C` / `f15E` fields, preserving both halves of the initial word | 10 / 925 / 188 |
| Existing `StgScale` view: write `colour`, then `z` | 10 / 925 / 188 |
| Copy one initialized, complete eight-byte `StgScale` to +0x158 | 33 / 2608 / 232 |

Target: 184 B. Best tried: **10 / 925 / 188**.
The original writes the complete 0x42100200 constant in one word store;
the typed fields require separate halfword stores and change scheduling.
The upper-first field order gives the same nonzero score.
The aggregate-copy form adds loads/stores and frame work; it is not an
improvement. No new layout, union, word cast, early load, volatile access,
or compiler setting was introduced. No production edit; no family copy.
Approximately 1 minute including shared screening and inspection, below 45 min.
