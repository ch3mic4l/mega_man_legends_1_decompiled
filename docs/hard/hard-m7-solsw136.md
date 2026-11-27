# m7-solsw136 r1: bounded FUNCTIONAL-to-MATCHING retries

2026-11-06, branch `solsw136`, base `960e701b6`. Pool: nine functions in four
owned overlay files. Result: **one promotion, five fresh misses, three screened
without a new candidate**. No permuter, farm test or local PC test was run.
All scratch misses were restored; only st1a `func_80118440` changed in `src/`.
The configured overlay compiler is GCC 2.7.2-psx, `-O2 -G0`; settings unchanged.

## Measurements and promotion

`make expected` completed before the pool census. Every function was measured
with `tools/diff.py FUNC --unit UNIT --nonmatching`. Initial sandbox compiler
failures (`MASPSX` reporting `FileNotFoundError: '-G0'`) were setup failures,
not scores; the unchanged pipeline ran successfully outside the sandbox.

| Unit / function | Original differing lines / score | Original bytes built / expected | Disposition |
|---|---:|---:|---|
| st06 `func_80110CFC` | 0 / 0 | 292 / 292 | Fresh direct-halfword miss; unchanged FUNCTIONAL |
| st17 `func_80106B70` | 0 / 0 | 804 / 804 | Fresh direct-halfword miss; unchanged FUNCTIONAL |
| st1a `func_80118440` | 0 / 0 | 288 / 288 | **MATCHING**, typed block replaces the raw held pointer |
| st1a `func_80118560` | 0 / 0 | 216 / 216 | Fresh direct-halfword miss; unchanged FUNCTIONAL |
| st1a `func_80119320` | 0 / 0 | 1012 / 1012 | Fresh direct-halfword miss; unchanged FUNCTIONAL |
| st1a `func_8011C620` | 4 / 20 | 368 / 368 | Fresh direct-halfword miss; unchanged FUNCTIONAL |
| st1d `func_801109A4` | 105 / 3746 | 1216 / 1216 | Screened; earlier forms not repeated |
| st1d `func_801113A4` | 184 / 8848 | 860 / 936 | Screened; earlier forms not repeated |
| st1d `func_80111D78` | 144 / 4496 | 1220 / 1248 | Screened; earlier forms not repeated |

The original zeroes above include refused devices. They are measurements of
existing FUNCTIONAL code, not promotion evidence. Fresh misses below use
`--nonmatching --by-name`: edits invalidate the linked ELF, and scratch
comparison by symbol name is sufficient to reject these instruction mismatches.
Only the promotion received a normal linked, address-resolved MATCH.

### st1a MainGate_step_kind_13_sub_1_actor

The existing +0x4E0 block has a signed animation-entry halfword at +2 and a
byte at +0x12 gating the final update. `func_80118560` initializes those fields;
this step already read both, through separate expressions. A local
`StgAnimCursorBlock` view covers exactly the 0x14-byte `StgRec.f4E0` member.
The held pointer now supplies **both distinct fields**, while the table call
and `St1a_step_model_row_script_pair_rows_0D_0F` still receive that same block. No access was added to make
the pointer qualify. This applies the 2026-10-26 D7 typed-sub-record ruling.

The scratch form matched; after removing the NON_MATCHING/INCLUDE_ASM wrapper,
the normal linked `tools/diff.py` comparison also matched (288 B), and
`make check` proved full byte identity. Conversion: `c19124dcd`; separate
naming pass: `5baf46414`. The original behaviour comment is retained and locals
are `header`, `obj`, `anim_id`, `cursor_block`. The object kind is unidentified,
so the function, shared globals and shared fields keep their names.
The existing `st1a_MainGate_step_kind_13_sub_1_actor` fixture remains unchanged as regression
coverage. No family copy of this st1a function was found.

### Five direct-halfword misses

Prior screen: `docs/hard/hard-m7-cast15c.md` and the current 2026-11-04 D14 ruling.
For each function, replace only the refused word store at +0x15C with direct
`f15C = 0x200` and `f15E = 0` stores (`0x4210` for func_8011C620), preserving
all other statements and calls. The subsequent existing f15E stores remain.
No cast-word, overlapping union, helper, volatile or compiler-setting workaround
was tried. All five original FUNCTIONAL bodies were restored.

| Function | Direct fields: differing lines / score | Bytes built / expected |
|---|---:|---:|
| st06 `func_80110CFC` | 3 / 305 | 296 / 292 |
| st17 `func_80106B70` | 1 / 200 | 804 / 804 |
| st1a `func_80118560` | 5 / 315 | 220 / 216 |
| st1a `func_80119320` | 9 / 240 | 1012 / 1012 |
| st1a `func_8011C620` | 11 / 1035 | 368 / 368 |

The nearest legal replacement still emits a halfword store where the original
has a word store. The earlier zero-diff cast forms remain refused regardless of
score. For func_80119320, the older tint-loop problem was already solved in
`hard-m7-stagesingle4.md`; it does not resolve this later D14 blocker.

## Screened functions: no fresh candidate

- st1d `func_801109A4`: `hard-m7-stagefam1.md`, `hard-m7-stagerule1.md`,
  `hard.md` swfix4/5/6, `hard-m7-nearmiss1.md`, and solsw20/33/49/51/66/67
  already cover typed watch control, object-field forms, edge/bit source order,
  return-prototype trials, unsigned mask associations, and typed target/code
  cursors. Solsw66's typed cursor missed at 108 lines, 1220/1216 B. None of the
  newly opened rulings supplies an untried replacement for the remaining
  dispatch/loop allocation differences. No candidate or family port was made.
- st1d `func_801113A4`: `hard-m7-sweep67.md`, sweep69/70/71/72,
  `hard-m7-stageasm42.md` and stageasm52 cover the two-object spawn loop,
  map/row/tile views, loop/width forms and the discarded stack position copy.
  The current readable body remains 76 B short. No new same-overlay,
  single-sibling frame proof was identified, and no dead copy/pad was added.
- st1d `func_80111D78`: `hard-m7-sweep74.md`, sweep99, `hard.md` swfix6,
  `hard-m7-stageasm42.md`, stageasm52 and `hard-m7-stagesingle4.md` cover
  group-loop versus duplicated macro, typed IDX view, logical/byte match flags,
  unsigned bounds and indexed map scans. The current indexed-map form is still
  28 B short; no fresh ruling-covered approach was identified.

These three were scored and audited, but counted as **untried** for new source
forms rather than claiming a repeated old measurement as a fresh attempt.

## Family boundary and timing

`tools/families.py --json` identifies the exact 1216-byte watch family:
st00 `func_80111810`, st09 `func_801179AC`, st0e `func_8010918C`,
st13 `func_80105088`, st14 `func_801012CC`, st1a `func_80124158`,
st1d `func_801109A4`. Only the last is in this pool; every other member was
left untouched. Same-address function names in unrelated units were excluded
when interpreting family/history hits. The spawn passes have non-identical
relatives named in the prior logs, not another owned exact-family copy.

Approximately three focused minutes on the promotion and naming pass, less than
one minute per direct-field miss including its source/ASM review, and about one
minute per st1d history screen, with shared setup/check time separate. Every function remained
below the 45-minute cap. Fresh, covered approaches were exhausted before the
17:30 conversion cutoff; there are no unresolved ruling questions.
