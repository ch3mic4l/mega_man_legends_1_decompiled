# m7-solsw48 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`; branch `solsw48`.
Result: **0 promoted / 4 fresh misses / 12 without a fresh source form**.
All 16 pool functions were measured and history-screened. All remain FUNCTIONAL,
with their original source, declarations, guards, and fixture registrations intact.
No compiler settings, foreign source, claims, queues, or symbols changed.
No permuter, farm test, or local PC test ran. Conversion work ended at approximately
00:30 PST on 2026-11-04, before the 03:30 cutoff.

## Measurement method

The entry survey used `tools/diff.py FUNC --nonmatching --unit UNIT` at the
configured settings: overlays -G0; both assigned main files -G32. Expected
objects were generated with `make expected`. The sandboxed legacy compiler
produced no assembler input; successful measurements used the same configured
pipeline outside that sandbox. Those initial setup failures are not scores.

Fresh trials compiled an isolated scratch translation unit: only the selected
NON_MATCHING block became plain C, while other FUNCTIONAL blocks remained ASM.
The scratch source was compiled through `gprobe.compile_c` / `configure.cc_stages`
and compared with `diff.diff_function` against the expected object, by symbol
name. Each trial has its own baseline in the same mode. This removes unrelated
FUNCTIONAL-body relocation drift; no differing comparison modes are credited as
an improvement. Production source files were never edited.

## Fresh misses

### st13 func_80100CA0

Prior: `hard-m7-stagerule1.md` F786, `hard-m7-stageasm52.md`, and prior
`m7-solsw4-report.md`. The held +0x4E0 address and typed-pass mismatch were not
reintroduced. The 2026-11-02 complete-arm duplication ruling permits spelling
the result store in each arm of the f0C test, with no result local or early
sub-record pointer. This new form is closer but still lacks 12 bytes.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original | 18 | 764 | 304 / 316 |
| Result store in both complete arms | 15 | 359 | 304 / 316 |

Unchanged FUNCTIONAL; about one focused minute. The callee still takes `void *`;
the typed-pass ruling does not authorize a private conflicting prototype.

### st13 Stg_leaper_turn_back_step

Prior: `hard-m7-devsweep2.md`, `hard-m7-stagerule1.md` F534, and prior
`hard-m7-solsw16.md` / `hard-m7-solsw20.md`. Two reads of the heading remain one
distinct field. A fresh complete-arm form handles the moving path first and
calls func_80103A4C in the reached-target else arm. It introduces no pointer
local, dummy read, or extra field access.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original | 2 | 210 | 168 / 168 |
| Moving path followed by reached-target else | 10 | 635 | 164 / 168 |

Unchanged FUNCTIONAL; under one focused minute. No new exception to D7 requested.

### st13 func_8010103C

Prior: `hard-m7-devsweep2.md`, `hard-m7-stagefam1.md`, and
`hard-m7-stagerule1.md` F822. The original isolated zero still contains the
one-field held +0x4E0 pointer. The fresh form removes that pointer and returns
early when byte +0x74 disables ground handling; the initial zero store and
collision call keep their order, and the final flags update uses the record
base. This tests the complete early-exit structure rather than claiming the
old pointer's zero as an eligible promotion.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original, with D7 device | 0 | 0 | 248 / 248 |
| Ground-handling early exit, no held pointer | 11 | 449 | 240 / 248 |

Unchanged FUNCTIONAL; under one focused minute. The loads-only ruling of
2026-11-03 does not cover an early computed address.

### st1a func_8011C080

Prior: `hard-m7-swfixst1a.md`, `hard-m7-stageasm52.md`,
`hard-m7-stagesingle4.md`, and `hard-m7-solsw3.md`. Earlier bank/branch,
narrow-index, shared-index, and empty-loop/hoisted-address searches were not
replayed. Two fresh forms separate the history pointer assignment from initial
bank selection, or compute the immutable random remainder once before scanning
the original weights. Both preserve the original weights used for selection;
neither adds a parked table address or a scheduling barrier.

| Isolated form | Lines | Score | C / expected bytes |
| --- | ---: | ---: | ---: |
| Original | 24 | 245 | 480 / 480 |
| Bind history pointer after bank selection | 31 | 475 | 480 / 480 |
| Calculate the selection remainder once | 43 | 840 | 480 / 480 |

Unchanged FUNCTIONAL; about one focused minute. The genuine narrow-index
evidence and existing fixture remain unchanged.

## Complete configured NON_MATCHING survey

These are entry measurements, not promotion evidence. All results are unchanged
FUNCTIONAL at the base source revision. Common setup, ranking, and history work
took about six minutes; focused trial times above exclude that common work.

| Unit / function | Lines / score; C / expected bytes | History or disposition |
| --- | --- | --- |
| st13 func_80100CA0 | 19 / 769; 304 / 316 | Fresh result-arm miss above. |
| st13 func_8010103C | 1 / 5; 248 / 248 | Fresh early-exit miss above; entry retains D7. |
| st13 func_80102C7C | MATCH; 244 / 244 | Position self-stores remain D2; independent-store permission does not authorize them. `hard-m7-stagefam4.md`, prior solsw20/22. |
| st13 func_80103B44 | 21 / 1305; 212 / 220 | One +0xD4 access through +0xCC. Prior solsw4's extended reaction view was reverted at review; solsw16/32 also withhold the wider bearing view. Not repeated. |
| st13 func_80103C20 | 1 / 5; 268 / 268 | +0xCC pointer serves only flags at +0xEC, despite repeated accesses. `hard-m7-stagerule1.md` F487, prior solsw16/20/32. |
| st13 Stg_leaper_turn_back_step | 5 / 225; 168 / 168 | Fresh complete-arm miss above. |
| st1a func_8011BDD8 | 114 / 4665; 632 / 680 | Allocator may change age/table/source; retain full-width delta and post-call reads. Band/coordinate/width/shade forms already logged in swfixst1b/stageasm52. No new form. |
| st1a func_8011C080 | 36 / 445; 480 / 480 | Two fresh misses above. |
| main func_80035C90 | 226 / 18654; 584 / 988 | Expanded target/frame gap remains; no invented local or unrelated frame donor. `hard-m7-mainrule1.md`, `hard-m7-retry10c.md`, prior solsw10/17/30. |
| main func_8003606C | 78 / 3795; 452 / 552 | Typed cursor and two-cursor do/while variants already logged; no replay. `hard-m7-mainretry4.md`, `hard-m7-solsw30.md`. |
| main func_80037440 | 44 / 2560; 240 / 244 | Mixed byte/word small-data ownership and failed structural cut remain; no D1 setting change. `hard-m7-retry10c.md`, prior solsw10/17/30. |
| main Player_post_request | 5 / 125; 100 / 104 | Independent absolute active-byte store differs; exact negative subscript is UB. `hard-m7-mainseventh1.md`, `hard-m7-retry11b.md`, prior solsw4/21. |
| main func_80063C30 | 31 / 823; 704 / 704 | Active-byte load/base sharing and frame/register allocation remain; no negative subscript. Same prior logs as Player_post_request. |
| st06 func_80112C9C | MATCH; 284 / 284 | Overlapping word +0x15C / halfword +0x15E stores are not independent fields. `hard-m7-devsweep2.md`, prior solsw2/17; no comment-only promotion. |
| st06 func_80112F34 | MATCH; 280 / 280 | Same overlapping-store issue, F367. `hard-m7-stagefam6.md`, `hard-m7-stagerule1.md`, prior solsw2/22. |
| st09 func_801088B0 | 6 / 130; 476 / 476 | Real array declaration retained; 24 zero-store orders already failed. `hard-m7-stagerule1.md` F730/r2, `hard-m7-retry2a.md`, prior solsw2/21. |

## Exact assembly families

No promotion needed a port. `tools/families.py --json` identifies these pool
members and their other copies; every other copy is untouched:

| Bytes | Pool member | Other members |
| ---: | --- | --- |
| 244 | st13 func_80102C7C | st00 func_80110070; st05 func_80122764; st06 func_8011DEA8; st09 func_80113878; st0a func_80112638; st0b func_80111558; st14 func_801107AC; shl_05 func_800D935C |
| 280 | st06 func_80112F34 | st06 func_8010C0F4; st06 func_8010DD70; st06 func_8010E234 |
| 268 | st13 func_80103C20 | st09 func_801161E0; st0e func_8010645C |
| 220 | st13 func_80103B44 | st09 Stg_start_hit_knockback; st0e Stg_start_hit_knockback |
| 168 | st13 Stg_leaper_turn_back_step | st09 Stg_leaper_turn_back_step; st0e Stg_leaper_turn_back_step |
| 476 | st09 func_801088B0 | st00 func_80104A08 |
| 316 | st13 func_80100CA0 | st1a func_80116874 |
| 248 | st13 func_8010103C | st1a func_80116C10 |

No exact family was reported for the other eight pool functions. The task's
measure-first D1 examples func_80018534 and func_8001246C are outside this pool
and were not measured or edited. Questions: none. Final exact-tip validation is
recorded in `.team/m7-solsw48-report.md`.
