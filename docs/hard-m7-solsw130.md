# m7-solsw130 r1: bounded FUNCTIONAL-to-MATCHING retry

2026-11-06, branch `solsw130`, base `960e701b6389819d53523704c39fe2bbc4871270`.
**0 promoted / 4 misses / 5 untried new forms.** All nine functions were
baseline-scored and reviewed; the five untried entries below were screened out
because the relevant forms were already logged. All nine remain FUNCTIONAL.
No source, header, compiler configuration, fixture, or claim change is retained.

## Baselines and history screening

`make expected` completed before measurement. Each pool function was measured
with `.venv/bin/python tools/diff.py FUNC --unit UNIT --nonmatching`, without
`--by-name`. All nine existing bodies report MATCH (score 0), but each has the
refused cast word store at +0x15C. These are measurements of existing FUNCTIONAL
code, not promotion evidence. The pool units use the configured overlay `-O2
-G0` pipeline; no compiler setting changed.

All scores tie, so review used increasing target size: st18 `func_801019CC`
(108 B); the st16 pair and st18 `func_80101644` (116 B); st16
`func_80101B88` (196 B), `func_801010D4` (224 B); st0e `func_801012F0`
(412 B); st16 `func_801012A0` (516 B), `func_80101D24` (528 B).
New source probes started with the 116 B candidates because the 108 B
candidate's typed forms were already logged.

Searching `docs/hard*.md` for every pool name found:

- `hard-m7-astrasw3.md`: st18 `func_801019CC` already tried direct/reversed
  halfword stores and the documented StgScale view, each 10 lines / score 720,
  built 112 B versus 108 B. Those forms were not repeated.
- `hard-m7-astrasw4.md`: st16 `func_801010D4`, `func_801012A0`,
  `func_80101B88`, `func_80101D24` already tried direct fields, StgScale,
  aggregate copies and final-value-only stores. Best was one differing line /
  score 200 each, with `sh` in place of `sw` at +0x15C. None was repeated.
- `hard-m7-retry15c.md`: st0e `func_801012F0` was screened by asm, including
  the separate refused word store at +0x30C. This retry measured a combined
  typed replacement for both pairs, rather than another cast or union.
- `hard-m7-retry15d.md`: st16 `func_8010211C` was screened by asm only.
  `hard-m7-families3.md` records older cast-based ordering/constant/block
  attempts for the st18 `func_80101644` family. Neither log records the new
  typed forms below. `hard-m7-cast15c.md` records the demotions/census for all
  nine. Same-address functions in other overlays were not treated as this pool.

## Fresh probes

Each probe changed only its named pool function, rebuilt its normal overlay
ELF before the scratch comparison, then restored the exact original source
and rebuilt that ELF again. Other functions in the same file stayed at base.
Every source restoration was verified by the final empty `git diff -- src/`.

| Unit / function | Form measured | Differing lines / score | Built / target bytes | Outcome |
|---|---|---:|---:|---|
| st16 `func_8010163C` | final typed `f15C = 0x200`, existing `f15E = 0x4210`; remove early `u8 next`, use `f08++` at its final store site | 1 / 200 | 116 / 116 | miss |
| st16 `func_8010211C` | same family form, with its own callee unchanged | 1 / 200 | 116 / 116 | miss |
| st18 `func_80101644` | actual word member `f158`; direct `f15C = 0x200`, `f15E = 0x4210` | 9 / 1020 | 116 / 116 | miss |
| st18 `func_80101644` | reverse only the two independent typed halfword stores | 9 / 1020 | 116 / 116 | miss |
| st0e `func_801012F0` | final typed `f15C = 0x200`, existing `f15E`; replace +0x30C word with `f30C = 0`, `f30E = 0x0888` | 5 / 705 | 416 / 412 | miss |

The st16 pair needs no early-byte local to get the original load schedule:
the ordinary final `f08++` still produces the target's early `lbu`. Its only
remaining instruction difference is the typed halfword store versus the
target word store at +0x15C. The temporary removes both the refused cast and
the explicit early read; the existing FUNCTIONAL body is nevertheless restored
because no allowed MATCH was found.

The st18 typed forms retain separate halfword stores and change constant/load
scheduling, with no size difference. The st0e form replaces two target word
stores with typed halfword stores, growing the function by four bytes. No
address holder, fake view, overlapping union, frame slot, helper, volatile
access, or parked constant was introduced.

The final-value typed spelling omits the unobserved intermediate zero in
f15E: the original word store clears it and the later halfword store overwrites
it, with no intervening read, call or volatile access. The 2026-11-01 rule
covers the reversed independent stores. The 2026-11-04 refusal of a hoisted
read without an intervening opaque call covers the st16 early-byte local;
the 2026-11-03 early-load ruling does not authorize that local. The cast-word
and overlapping +0x15C-union refusals of 2026-11-04 still prohibit promotion.

## Families and scope

`tools/families.py --json` found three families involving the pool (family
numbers below are this run's one-based JSON positions, not stable IDs):

- 412 B family 163: in-pool st0e `func_801012F0`; outside-pool st00
  `func_80106974`, st09 `func_80109FA0`, st13 `func_8010B9F0`, st14
  `func_801080F4`, st1a `func_8010CA38`, st1d `func_8011309C`.
- 116 B family 400: in-pool st18 `func_80101644`; outside-pool st15
  `func_80100FF0`, st1e `func_8010227C` and `func_80102A88`.
- 116 B family 944: both st16 `func_8010163C` and `func_8010211C` are in
  the pool, and both received the same isolated probe. No other members.

All outside-pool members are FUNCTIONAL in this census. The other five pool
functions have no family in the tool's output. No outside-pool source was
edited or measured, and no family form was ported because none matched legally.

## Timing, evidence and questions

Work began around 12:13 PST. Fresh probes ran 12:16:13 through 12:16:53 PST,
well before the 17:30 conversion cutoff. Per-function compiler/build/restore
elapsed time was 1.487 s (`func_8010163C`), 1.625 s (`func_8010211C`), 3.178 s
(both `func_80101644` probes), and 1.966 s (`func_801012F0`). Each function
used less than one minute of direct measurement; history-only entries used
less than one minute each of focused review. Shared setup, ruling/history
review and documentation are separate from those measurements. No function
approached its 45-minute limit.

Ignored evidence under `.team/`: `m7-solsw130-baseline-FUNC.log`,
`m7-solsw130-{typed-late-state,typed,typed-reverse,typed-both-pairs}-FUNC.log`,
their build/restore logs and source snapshots, `m7-solsw130-probes.jsonl`,
`m7-solsw130-probe.py`, `m7-solsw130-families.json` and the expected-build log.
The sandbox's initial MASPSX `FileNotFoundError: '-G0'` was infrastructure;
successful measurements used the unchanged compiler outside the sandbox.
The probe selector initially encountered a declaration for st18 `func_80101644`;
its guard stopped before any source edit, and definition-only selection fixed it.

No new ruling question: the existing refusals decide every remaining blocker.
No naming pass or symbol proposal is created for these unchanged functions.
No permuter, farm test, local PC test or Servbot action ran. Final checks and
the exact tested commit are recorded in `.team/m7-solsw130-report.md`.
