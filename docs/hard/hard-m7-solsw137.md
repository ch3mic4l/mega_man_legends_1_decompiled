# m7-solsw137 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `960e701b6389819d53523704c39fe2bbc4871270`; branch `solsw137`.
Result: **0 promoted / 9 misses / 0 untried**. Here a miss includes a measured
function closed by an existing refusal or exhausted history; it does not imply
that a new C form was tried for every function. All nine were measured and
screened. Three functions received fresh variants; six were closed by the
specific history below. All production sources and existing fixtures remain
unchanged. No compiler configuration, shared header, ABI, symbol, claim row or
foreign worktree was changed. No permuter, farm test or local PC test ran.

## Measurements and ranking

`make expected` preceded the nine required `tools/diff.py FUNC --nonmatching`
measurements, with explicit unit selectors. All four pool translation units
use the configured overlay `-O2 -G0` pipeline, not main's `-G32` settings.
Every successful measurement used the current linked ELF and original-symbol
resolver, with no by-name fallback. An initial sandbox compiler failure
(`MASPSX ... FileNotFoundError: '-G0'`) was setup noise, not a score. The same
commands succeeded outside the sandbox without any configuration change.

Fresh handwritten variants were compiled from `/tmp/solsw137-*.c` through
`gprobe.compile_c`, resolving the settings from the original pool source, and
measured with `diff.diff_function` against its expected object and linked ELF.
Other FUNCTIONAL bodies remain under their original guards in the scratch
translation units. No source edit was needed to measure a candidate.
Seventeen variants compiled and were measured; a C89 declaration-placement
error in the initialized-point trial was corrected before its measurement.

| Unit / function | Baseline lines / score | Built / target B | Disposition |
| --- | ---: | ---: | --- |
| st09 `func_80107334` | 0 / 0 | 968 / 968 | unchanged FUNCTIONAL: refused cast word at +0x15C |
| st09 `func_80107D28` | 0 / 0 | 300 / 300 | unchanged FUNCTIONAL: refused word store, then halfword overwrite at +0x15E |
| st09 `func_80109FA0` | 0 / 0 | 412 / 412 | unchanged FUNCTIONAL: refused +0x15C word store and cast word at +0x30C |
| st1a `func_8011F3E0` | 0 / 0 | 252 / 252 | unchanged FUNCTIONAL: refused cast word at +0x15C |
| st1a `func_801206A0` | 0 / 0 | 256 / 256 | unchanged FUNCTIONAL: identical branch arms, D12; fresh forms below |
| st1a `func_80103CB8` | 30 / 948 | 564 / 532 | unchanged FUNCTIONAL: overlap-safe point snapshot; fresh best 26 / 548 |
| st0e `func_8010C968` | 100 / 4221 | 688 / 700 | unchanged FUNCTIONAL: history-only miss, persistent skip-latch allocation and dispatch layout |
| st0e `func_8010918C` | 105 / 3746 | 1216 / 1216 | unchanged FUNCTIONAL: fresh typed watch-state views give the same result |
| st0e `func_8010D448` | 151 / 6562 | 892 / 932 | unchanged FUNCTIONAL: history-only miss; frame/copy, parked value and pointer issues remain |

The five zeroes were screened first. They are byte measurements of refused
FUNCTIONAL forms, not MATCHING promotions. The remaining functions were
considered in the differing-line order above.

## Refusal-only misses

`docs/hard/hard-m7-cast15c.md` records all four +0x15C sites. The current original
assembly and C still have those accesses. `docs/hard/hard-m7-retry15c.md` also
explicitly closes `func_80107D28` and the `func_80109FA0` family. The 2026-11-04
cast-word refusal and the overlapping u32/u16-union refusal apply unchanged.
No cast, overlapping view, new layout or repeated halfword-store trial was
introduced. The mask-local, early-load, typed-pointer and independent-store
rulings do not authorize these word accesses.

## Fresh miss: st1a func_801206A0

Prior: `docs/hard/hard-m7-devsweep2.md`, `docs/hard/hard-m7-retry15b.md`.
The recorded branch deletion, narrow-height, single-y, inverted-condition and
typed-StgSubCC trials were not rerun. The existing identical arms remain D12.
Fresh candidates remove that split and vary real control flow or reuse a
consumed scalar for the final state increment (2026-11-02 local-reuse ruling).

| Fresh form | Lines / score | Built / target B |
| --- | ---: | ---: |
| Put the distance store in each height-clamp arm | 4 / 170 | 252 / 256 |
| Select the distance with a conditional expression before the clamp | 28 / 1449 | 236 / 256 |
| Explicit unclamped/finish labels | 4 / 170 | 252 / 256 |
| Reuse the height-limit scalar for the clamped height | 4 / 170 | 252 / 256 |
| Reuse consumed h, y or t for the final state increment (three trials) | 7 / 190 each | 252 / 256 |
| Reuse consumed lim for the final state increment | 4 / 170 | 252 / 256 |

The best fresh forms still coalesce the y value instead of making the target's
extra register copy, and put the fDE store in a different branch slot. No new
form matches. The inherited raw sub-record and frame comment are not new
promotion evidence; no claim is made that these near-misses independently
resolve every other layout/frame question. Source and fixture unchanged.

## Fresh miss: st1a func_80103CB8

Prior: `docs/hard/hard-m7-smallasm2.md`, `docs/hard/hard-m7-stagesingle4.md`,
`docs/hard/hard-m7-retry9a.md`, `docs/hard/hard-m7-earlyload1.md`.
The early source-address load is already in the committed C and is allowed by
the 2026-11-03 opaque-call ruling. A direct point assignment is not retried:
partial source/destination overlap makes it undefined, as the corrected
retry9a/earlyload1 history explains. Every fresh form retains a complete
snapshot before either destination word is written.

| Fresh overlap-safe copy | Lines / score | Built / target B |
| --- | ---: | ---: |
| Register-qualified StgPos snapshot | 30 / 948 | 564 / 532 |
| Block-local initialized StgPos snapshot | 30 / 948 | 564 / 532 |
| memcpy into the StgPos snapshot, then struct assignment out | 30 / 948 | 564 / 532 |
| Struct snapshot in, memcpy out | 26 / 548 | 548 / 532 |
| memcpy in and out through the StgPos snapshot | 26 / 548 | 548 / 532 |
| memcpy in and out through an unsigned-long-long snapshot | 26 / 548 | 548 / 532 |
| Eight-byte snapshot and restore loops | 49 / 3093 | 572 / 532 |

The best candidates still copy through stack storage and exceed the original
by 16 bytes. No fake word view, overlap assumption or register-steering pair
of loads/stores was introduced. No candidate retained; fixture unchanged.

## Fresh miss: st0e func_8010918C

Prior: `docs/hard.md` (swfix4/5/6), `docs/hard/hard-m7-stagefam1.md`,
`docs/hard/hard-m7-stagebig1.md` (stagebig2), and the family/sweep rows indexed by
the function name. Their edge-before-bit rewrite, typed entry iterator,
delta order/types, prototype changes and searches were not repeated.

Two fresh variants give the record's actual watch-state area at +0x14 an
explicit 12-byte local type: the stored list address, selected address and
signed key byte. The pointer has three distinct real field uses, which is
the typed-sub-record ruling's intended case; the stored PS1 address remains
a u32, preserving KSEG0/KSEG1 identity. Immediate versus later initialization
of the entry pointer both give **105 lines / score 3746 / 1216 B**, identical
to the baseline. This tests the state record, not the previously logged
entry-iterator rewrite. No new view or source change retained.

## History-only misses

- st0e `func_8010C968`: `docs/hard/hard-m7-families4.md`,
  `docs/hard/hard-m7-families5.md`, `docs/hard/hard-m7-stagefam4.md` and the sweep/farm
  rows cover dispatch switches, loop/latch forms, a typed flag view and
  sharing the actor-copy tail. The latch must survive consecutive kind-0x20
  rows and reset on every other kind. Earlier searches that dropped its
  guard were semantic changes. No new 2026-11-01..04 ruling removes the
  allocation/layout mismatch; those forms were not repeated. The shared
  helper header and all copies remain untouched.
- st0e `func_8010D448`: `docs/hard-ptrorder.md`,
  `docs/hard/hard-m7-stagefam2.md`, `docs/hard/hard-m7-stagebig1.md` (stagebig2) and the
  family/sweep rows already cover map/row/tile views, loop orders and base
  pointer placements. The original's dead stack position copy, parked rows
  value and one-use index pointer are not opened by the current rulings.
  A typed pointer must have honest distinct uses; an unused frame area needs
  one same-overlay sibling covering it. No new such proof was found, and
  the logged forms were not repeated. No new candidate or source change.

## Families and scope

`tools/families.py --json` freshly found 1,102 families. Every listed member
below is currently FUNCTIONAL. None of the other members is in this pool;
there is no legal MATCHING donor to port, and no foreign copy was edited.

| Pool function | Other exact-family members |
| --- | --- |
| st09 `func_80107334` | st1d `func_80107AF0` |
| st09 `func_80107D28` | none |
| st09 `func_80109FA0` | st00 `func_80106974`; st0e `func_801012F0`; st13 `func_8010B9F0`; st14 `func_801080F4`; st1a `func_8010CA38`; st1d `func_8011309C` |
| st0e `func_8010918C` | st00 `func_80111810`; st09 `func_801179AC`; st13 `func_80105088`; st14 `func_801012CC`; st1a `func_80124158`; st1d `func_801109A4` |
| st0e `func_8010C968` | st13 `func_80108090`; st14 `func_80104058` |
| st0e `func_8010D448` | st09 `func_8011A09C`; st13 `func_80108B70`; st14 `func_80104B38`; st1a `func_80125E80` |
| st1a `func_80103CB8` | none |
| st1a `func_8011F3E0` | none |
| st1a `func_801206A0` | st03 `func_80112348`; st05 `func_801244DC`; st0e `func_80106E9C`; st14 `func_80111330` |

No new ruling question or naming proposal. The task report records the final
revision, approximate per-function time and mandatory check results.
