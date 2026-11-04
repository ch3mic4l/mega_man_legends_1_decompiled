# m7-solsw25 r1: bounded FUNCTIONAL-to-MATCHING retries

Base: `dd2602acd7127e8f5c5a43c43ede1c70d640f485`, branch `solsw25`.
Only pool functions were considered. Compiler settings are unchanged: the owned
main unit `game_8003545C.c` is a configured -G0 cut; all overlay units use -G0.
No permuter, farm test or local PC test is used in this task.

All 17 initial measurements use `tools/diff.py FUNC --nonmatching` after
`make expected`. The sandboxed attempts failed at MASPSX stdin before producing
code and are excluded from the figures. Successful measurements and new probes
use the approved compiler execution path. New probes compile only the selected
FUNCTIONAL block as ordinary C in a scratch translation unit; other FUNCTIONAL
blocks retain their assembly. This avoids unrelated NON_MATCHING relocation
drift. No production source or existing fixture is changed by a missed probe.

## st05 func_8011B0B4: state-4 independent field orders

Earlier report and hard log: `.team/prior/m7-solsw17-report.md`,
`.team/prior/hard-m7-solsw17.md`; also `hard-m7-stagesingle1.md`,
`hard-m7-stageasm49.md`, `hard-m7-farmhits7.md`, `hard-m7-farmperm4.md`.
The prior complete-height tail, x-only-before-all-resets and x/z-before-all-resets
forms were not repeated. The typed-cycle and state-5 ordering searches were
also left alone.

New forms interleave state-4 fixed-coordinate assignments with independent
state/reset stores under the 11-01 independent-store and 11-02 field-read
reordering rulings. No moved statement reads a field another moved statement
writes, and no call or volatile access is crossed. Every new candidate also
replaces the refused state-5 `counter = 1; state = counter` pair with `state = 1`.

Here x/z mean assignments to f1C/f24 from pos.x/pos.z; state means f09 = 3,
and ad/heading mean fAD/f56 = 0. All other statements stay in place.

| Normal scratch form | Lines | Score | Built / target B |
| --- | ---: | ---: | ---: |
| Original body, ordinary PS1 context | 20 | 440 | 788 / 792 |
| x, state, z, ad, heading | 32 | 725 | 788 / 792 |
| x, state, ad, z, heading | 32 | 725 | 788 / 792 |
| x, ad, state, z, heading | 32 | 725 | 788 / 792 |

No improvement or match; original FUNCTIONAL body and fixture retained.
No exact family copy. Approximately 3 minutes of focused history/probe work.

## st05 func_8011B534: complete turning arms

Earlier: `.team/prior/m7-solsw17-report.md`,
`.team/prior/hard-m7-solsw17.md`, `hard-m7-stagesingle1.md` (case-1
load/store and cast trials), `hard-m7-stageasm49.md` (typed cycle),
`hard-m7-farmhits7.md` and `hard-m7-farmperm4.md` (completed searches).
Those typed-view, constant-temp and arithmetic spelling trials were not replayed.

New 11-02 complete-arm forms duplicate the counter assignment into both
contact-direction arms, then duplicate both the counter assignment and state
increment. Each arm computes its turn delta before those effects, as before;
no load is deliberately carried across a store, and no helper or barrier is added.

| Normal scratch form | Lines | Score | Built / target B |
| --- | ---: | ---: | ---: |
| Original body, ordinary PS1 context | 4 | 215 | 956 / 956 |
| Counter assignment in each arm | 35 | 632 | 948 / 956 |
| Counter and state increment in each arm | 50 | 1777 | 972 / 956 |

The initial whole-unit NON_MATCHING figure is 27 / 330, 956 / 956 B;
its relocation drift is not a promotion gain. The ordinary-context baseline
still hoists f56 above the direction-byte store in the negative-turn arm.
No improvement or match; original FUNCTIONAL body and fixture retained.
No exact family copy. Approximately 2 minutes of focused history/probe work.

## st00 func_8011917C: typed source-row and word cursors

Earlier: `.team/prior/m7-solsw21-report.md`,
`.team/prior/hard-m7-solsw21.md`, `hard-m7-sweep96.md`,
`hard-m7-sweep100.md`, `hard-m7-stageasm19.md`, `hard-m7-stageasm47.md`,
`hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`,
`hard-m7-stagesingle1.md`, `hard-m7-retry5a.md`,
`hard-m7-retry11a.md`, `hard-m7-retry11b.md` and `hard-m7-plain11.md`.
The previous outer-counter/index spelling and permuter searches were not repeated.
The existing defined union byte/word entry buffer remains intact.

New forms use the 11-01 typed-array cursor ruling: a pointer to the actual
16-word source row advances once per image set. Within each row either one
word cursor reads a pair and advances by two, or even/odd word cursors each
advance by two. Each accessed element stays within the source row. No pointer
is carried over a call, and no loop-invariant offset is recomputed as a device.

| Normal scratch form | Lines | Score | Built / target B |
| --- | ---: | ---: | ---: |
| Original body | 27 | 1240 | 528 / 540 |
| Row cursor plus paired-word cursor | 35 | 1560 | 520 / 540 |
| Row cursor plus even/odd word cursors | 37 | 1990 | 524 / 540 |

No improvement or match; original FUNCTIONAL body and fixture retained.
No exact family copy. Approximately 3 minutes of focused history/probe work.

## st05 func_8012A16C: reuse a consumed speed difference

Earlier: `.team/prior/m7-solsw17-report.md`,
`.team/prior/hard-m7-solsw17.md`, `hard-m7-stageasm53.md`,
`hard-m7-stageasm6.md`, `hard-m7-stagefam2.md` and `hard-m7-retry7a.md`.
The prior flag-width, typed axis-cell, cached-speed, comparison and cell-width
forms were not repeated. Three earlier family searches are already logged.

New forms apply the 11-02 disjoint-value-reuse ruling. First, the signed speed
difference occupies the local later used for signed position separation;
its speed value is completely consumed in the braking-limit expression before
that local receives the position value. Second, the speed difference occupies
the distance-limit local, which is then replaced by its computed limit. Both
forms preserve every memory access and arithmetic operation.

| Normal scratch form | Lines | Score | Built / target B |
| --- | ---: | ---: | ---: |
| Original body | 22 | 340 | 572 / 572 |
| Speed difference, then signed position separation | 41 | 460 | 572 / 572 |
| Speed difference, then computed distance limit | 29 | 385 | 572 / 572 |

Initial whole-unit NON_MATCHING: 25 / 355, 572 / 572 B. No improvement or
match; original FUNCTIONAL body and fixture retained. Its exact copies
`st06:func_8011A59C` and `st08:func_8010F6C4` are outside this pool and untouched.
Approximately 2 minutes of focused history/probe work.

## main func_80035724: complete side arms

Earlier: `.team/prior/m7-solsw10-report.md`,
`.team/prior/hard-m7-solsw10.md`, `.team/prior/m7-solsw20-report.md`,
`.team/prior/hard-m7-solsw20.md`, `hard-m7-mainsecond4.md`,
`hard-m7-swfix24.md`, `hard-m7-mainrule1.md` and `hard-ptrorder.md`.
The earlier typed position sub-records, slot address spellings, reversed arms
and completed permuter runs were not repeated.

New 11-02 complete-arm forms put the slot-decrement calculation and condition
in both side arms. A second form also places all final effect-field assignments
in each arm. Each arm preserves the original memory-effect order. No early
read, volatile, new local or compiler-setting change is introduced.

| Normal scratch form | Lines | Score | Built / target B |
| --- | ---: | ---: | ---: |
| Original body | 17 | 1000 | 432 / 452 |
| Slot decrement in each side arm | 17 | 1000 | 432 / 452 |
| Complete side arms through effect finalization | 17 | 1000 | 432 / 452 |

The compiler shares the tails again; neither form improves the match.
Original FUNCTIONAL body and fixture retained. The existing unused frame area
is not newly justified: an old same-frame citation alone is not proof of a
semantically related original sibling covering the entire same-offset gap.
No exact family copy. Approximately 2 minutes of focused history/probe work.
