# m7-solsw66 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `3c6943086`. Result: **0 promoted / 4 fresh misses / 12 untried**.
All 16 entries were measured and history-screened; all are FUNCTIONAL at the
base. Untried means no fresh source-form trial, rather than no measurement.
Production source, guards, fixtures, declarations, names and compiler settings
remain exactly at the base. No permuter, farm test or local PC test ran.
Conversion work ended at approximately 01:44 PST on 2026-11-04, before 03:35.

## Measurement method

`make expected` generated the initially missing expected objects. Initial scores
use `tools/diff.py FUNC --unit UNIT --nonmatching` with current linked ELFs:
main/game_80037534 uses configured -G32; every overlay uses -G0, all at -O2.
The sandboxed legacy compiler failed before producing assembly; the authorized
outside-sandbox execution path supplied the successful measurements without
changing the pipeline. Setup failures are not scores.

Fresh trials compiled an isolated scratch translation unit with only the chosen
FUNCTIONAL block enabled as plain C. Neighboring guarded functions stayed ASM.
The configured `gprobe.compile_c` pipeline and `diff.diff_function` used the
current linked ELF and original-symbol resolver. Compare a variant to its own
isolated control below: whole-unit NON_MATCHING relocations and neighboring
function extents can change line counts and scores. No scratch source entered
the worktree. Sizes below are generated / expected bytes.

## Fresh misses

### st1a func_8011C080

Prior: hard-m7-swfixst1a, hard-m7-stageasm42/52, hard-m7-stagesingle4,
hard-m7-sweep95/100 and prior hard-m7-solsw48. The previous bank-selection,
index-width/reuse, hoisted-address and empty-loop attempts were not replayed.

The new complete filtering arms spell out the accepted weight update separately
when the previous state differs and when the repeat count is below two. This is
the 11-02 complete-arm-duplication form. A separate variant sums the just-written
filtered-output byte instead of rereading the selected, distinct input bank.
Qualifying the input-bank access as read-only was also measured. The second loop
still selects from the original weights, as the ASM does.

| Isolated form | Lines | Score | Bytes |
| --- | ---: | ---: | ---: |
| Control | 24 | 525 | 480 / 480 |
| Complete filtering arms | 69 | 1940 | 464 / 480 |
| Sum the filtered output byte | 24 | 525 | 480 / 480 |
| Read-only input-bank pointer | 24 | 525 | 480 / 480 |

No match. Bank-load scheduling and the history-pointer/total register swap
remain. Existing narrow-index evidence and fixture are unchanged. About three
focused minutes, including the source/ASM audit and scratch harness setup.

### st09 func_801179AC

Prior: hard-m7-solsw12, hard-m7-stagefam1, hard-m7-stagerule1 F157 and prior
hard-m7-solsw51. Earlier typed controller and edge-mask arithmetic trials were
not repeated. The fresh typed cursor walks the actual two-byte target/code
entries instead of maintaining separate byte cursors. It preserves encoded
watch addresses and every callback-visible target/code reload. This uses the
11-01 typed-array-cursor ruling; no integer address reconstruction was added.

| Isolated form | Lines | Score | Bytes |
| --- | ---: | ---: | ---: |
| Control | 105 | 3746 | 1216 / 1216 |
| Typed target/code pair cursor | 108 | 3091 | 1220 / 1216 |

Still differs in loop/dispatch allocation and size. No form retained or ported.
About two focused minutes.

### st09 func_801196C0 and func_8011A09C

Prior: hard-m7-solsw12, hard-m7-stagebig1, hard-m7-sweep71 and prior
hard-m7-solsw51. Earlier tile/position views, allocation-loop forms, dead copies
and parked initializers were not replayed. The fresh variant loads the window's
y origin before the independent global spawn count, with no intervening call,
store or volatile access. This is an ordinary independent-read reorder under
the 11-02 ruling. The 924-byte ASM has that load order; the 932-byte twin uses
the opposite order. Both controls and both variants were measured.

| Function / isolated form | Lines | Score | Bytes |
| --- | ---: | ---: | ---: |
| 196C0 control | 179 | 8782 | 880 / 924 |
| 196C0 origin before count | 179 | 8782 | 880 / 924 |
| 1A09C control | 145 | 6532 | 892 / 932 |
| 1A09C origin before count | 145 | 6532 | 892 / 932 |

No gain. Dead position copies, parked row initializers, frame/register
differences and callback-sensitive node/row loads remain. Neither source form
was retained. About one focused minute each, excluding shared history screening.

## Complete initial census and dispositions

Every result below is unchanged FUNCTIONAL at `3c6943086`; no zero is a promotion.
Screened entries took under one focused minute each, excluding shared scoring,
expected-object generation and history lookup (about six minutes in total).

| Unit / function | NM lines / score | Bytes | Disposition and prior evidence |
| --- | ---: | ---: | --- |
| st09 func_801179AC | 105 / 3746 | 1216 / 1216 | Fresh cursor miss above. |
| st09 func_80118704 | 32 / 1322 | 376 / 372 | Untried: original consumes an unwritten vector halfword; keep the defined zero. hard-m7-solsw12, hard-ptrorder, prior solsw51. |
| st09 func_80118DC0 | 6 / 30 | 512 / 512 | Untried: the typed flag-pair promotion was explicitly reverted in solsw12 review; the +0x2C address has one late use. Do not manufacture a second use on an exclusive path (D7). |
| st09 func_801196C0 | 180 / 8777 | 880 / 924 | Fresh independent-read miss above. |
| st09 func_8011A09C | 151 / 6557 | 892 / 932 | Fresh independent-read miss above. |
| st1a func_8011BDD8 | 114 / 4665 | 632 / 680 | Untried: allocator can change age/table/source; narrowing delta or hoisting reads is invalid. Coordinate/width/shade/loop forms already logged in hard-m7-swfixst1b, stageasm42/52 and prior solsw48. |
| st1a func_8011C080 | 36 / 445 | 480 / 480 | Fresh filtering/read-only misses above. |
| main func_8003AD14 | 50 / 277 | 1068 / 1068 | Untried: prior solsw37/49 already measured constants, stage/group snapshots, legal row cursors and loop/declaration forms; register/spill differences remain. |
| main Stage_choice_increment | 6 / 35 | 132 / 132 | Untried: word-address operand order; PS1_A/PS1_P round trip and negated-index matches were refused. Prior solsw2/37/49; row/snapshot/positive-guard forms already tried. |
| main Stage_choice_set | 10 / 60 | 116 / 116 | Untried: same address-order issue; compound updates, real rows, snapshots and positive guards already logged in prior solsw37/49. No unmasked-state semantics change. |
| shl_05 func_800D8928 | 15 / 270 | 608 / 616 | Untried: original flags self-store remains D2. hard-m7-devsweep1 and prior solsw14/37/49. |
| shl_05 func_800D935C | 38 / 1605 | 220 / 244 | Untried: position self-stores remain D2; the self-store-free body is short. hard-m7-stagefam4 and prior solsw14/22/49. |
| st06 func_80112C9C | 0 / 0 | 284 / 284 | Untried: overlapping word +0x15C and halfword +0x15E stores are dependent; independent-store permission does not legalize the historical form. hard-m7-devsweep2 and prior solsw48. |
| st06 func_80112F34 | 0 / 0 | 280 / 280 | Untried: same overlapping-store issue, F367. hard-m7-stagefam6, hard-m7-stagerule1 and prior solsw48. |
| st06 func_80103438 | 47 / 950 | 708 / 728 | Untried: closer forms mix Player_work views; keep the single honest PL_WORK view. Shared completion paths also miss. hard-m7-stagesingle1, hard-m7-retry2a, hard-m7-stageasm50, prior solsw45. |
| st1e func_80102FD8 | 62 / 847 | 524 / 512 | Untried: negative previous-row access needs the containing object; legal byte/union/interior-pointer/typed-row forms already miss in prior solsw31/45. Do not restore the inner-array overrun. |

## Exact family boundaries

`tools/families.py --json` found the following copies. No form matched, so no copy
was ported; every member outside the pool remains untouched.

- 1216 B, pool st09 func_801179AC: st00 func_80111810, st0e func_8010918C,
  st13 func_80105088, st14 func_801012CC, st1a func_80124158, st1d func_801109A4.
- 932 B, pool st09 func_8011A09C: st0e func_8010D448, st13 func_80108B70,
  st14 func_80104B38, st1a func_80125E80.
- 512 B, pool st09 func_80118DC0: st00 func_80114170.
- 372 B, pool st09 func_80118704: st00 func_80112568.
- 280 B, pool st06 func_80112F34: st06 func_8010C0F4, func_8010DD70,
  func_8010E234 (same file ownership does not put these functions in the pool).
- 244 B, pool shl_05 func_800D935C: st00 func_80110070, st05 func_80122764,
  st06 func_8011DEA8, st09 func_80113878, st0a func_80112638,
  st0b func_80111558, st13 func_80102C7C, st14 func_801107AC.

No exact family was reported for the other ten pool functions. The two optional
measure-first D1 functions are outside this pool and were not measured.
Questions: none; no new form is offered as an exception to a refused ruling.
