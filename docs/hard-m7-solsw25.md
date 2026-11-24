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

## Complete pool census and closure

Result: **0 promoted / 5 fresh misses / 12 untried new forms**. Every pool
function was measured and history-screened. Untried means no fresh conversion
form was compiled in this pass; it does not mean unmeasured. All 17 production
bodies and all existing fixtures/registrations remain unchanged from the base.
No name, compiler setting, claims row or symbol configuration changed.

These initial figures are whole-unit NON_MATCHING measurements; the five
ordinary-context baselines and new-form figures are given above. Zero is not
promotion authority for a refused form. Rows are ordered by initial line count.

| Function | Initial measurement | This pass | Boundary or fresh form |
| --- | --- | --- | --- |
| `func_80122764` | MATCH | untried; unchanged FUNCTIONAL | D2 position self-stores remain refused; hard-m7-stagefam4.md and prior solsw17. |
| `func_80035508` | MATCH | untried; unchanged FUNCTIONAL | Unused sxy[1] frame word lacks a single related original sibling; hard-m7-retry3a.md, prior solsw10/20. |
| `func_8011CC64` | 1 differing line (score 5) | untried; unchanged FUNCTIONAL | Existing typed-tail exact form still copies an unwritten halfword; inherited policy question in prior solsw3/17, not rerun. |
| `func_80121770` | 3 differing lines, size 312 vs 308 bytes (score 110) | untried; unchanged FUNCTIONAL | Fourth probe halfword is read by callee; dropping its initialization is undefined. Eight-byte copies already logged in hard-m7-stagefam2.md. |
| `func_8011CE1C` | 5 differing lines (score 25) | untried; unchanged FUNCTIONAL | Raw stores followed by shifted readbacks remain a device; direct typed form already searched, hard-m7-devsweep3.md and hard-m7-stageasm49.md. |
| `func_80035724` | 17 differing lines, size 432 vs 452 bytes (score 1000) | fresh miss; unchanged FUNCTIONAL | Complete side arms; no codegen improvement. Frame evidence not newly resolved. |
| `func_8011B0B4` | 20 differing lines, size 788 vs 792 bytes (score 440) | fresh miss; unchanged FUNCTIONAL | Three new independent state-4 field orders after removing the state-5 parked constant; all worse. |
| `func_801019EC` | 23 differing lines (score 313) | untried; unchanged FUNCTIONAL | Private sp+0x10..0x1F gap; no original sibling covers it. hard-m7-stagesingle2.md, prior solsw22. |
| `func_8012A16C` | 25 differing lines (score 355) | fresh miss; unchanged FUNCTIONAL | Disjoint speed/separation or speed/limit local reuse; both worse. |
| `func_8011B534` | 27 differing lines (score 330) | fresh miss; unchanged FUNCTIONAL | Complete counter/state turn arms; both worse. |
| `func_8011917C` | 27 differing lines, size 528 vs 540 bytes (score 1240) | fresh miss; unchanged FUNCTIONAL | Typed row and word cursors; both worse. |
| `func_80102E44` | 38 differing lines, size 540 vs 552 bytes (score 704) | untried; unchanged FUNCTIONAL | Wait-table address survives opaque calls for one use; 11-03 loads-only ruling excludes it. Prior solsw22 and hard-m7-stagerule1.md. |
| `func_80123878` | 45 differing lines, size 436 vs 424 bytes (score 1957) | untried; unchanged FUNCTIONAL | Typed route/heading/shared-tail forms already searched; no fresh ruling-supported form. hard-m7-stagefam5.md and prior solsw17. |
| `func_801214A0` | 59 differing lines, size 716 vs 720 bytes (score 2175) | untried; unchanged FUNCTIONAL | Prior direction/fixed-coordinate scheduling and frame dead end. hard-m7-stagefam2.md and prior solsw17. |
| `func_80125880` | 72 differing lines, size 960 vs 980 bytes (score 1266) | untried; unchanged FUNCTIONAL | Prior defined handler/call forms retain frame and register differences; no padding justification or new form. hard-m7-stagesingle1.md and prior solsw17. |
| `func_8011D1E0` | 73 differing lines, size 920 vs 928 bytes (score 2210) | untried; unchanged FUNCTIONAL | Angle-arm merge/register lifetime already searched; no new permitted form. hard-m7-stageasm53.md and prior solsw17. |
| `func_8012478C` | 76 differing lines, size 728 vs 772 bytes (score 4181) | untried; unchanged FUNCTIONAL | Frame-shaping local and large-handler schedule; no single related original sibling evidence. hard-m7-stagefam5.md, hard-m7-stagebig1.md and prior solsw17. |

## Exact families outside the pool

The five probed functions have no in-pool copies to port. Only func_8012A16C
has exact outside-pool copies among the five; they are listed in its section.
The fresh `tools/families.py --json` census identifies these complete external
memberships for all pool families. No external source was edited.

| Bytes | Pool member | Other members, untouched |
| ---: | --- | --- |
| 552 | `st12:Stg_wander_pick` | `st03:Stg_wander_pick`, `st04:Stg_wander_pick`, `st05:Stg_wander_pick`, `st06:Stg_wander_pick`, `st08:Stg_wander_pick`, `st0a:Stg_wander_pick`, `st0b:Stg_wander_pick`, `st0c:Stg_wander_pick`, `st0d:Stg_wander_pick`, `st0f:Stg_wander_pick`, `st10:Stg_wander_pick`, `st11:Stg_wander_pick`, `st13:Stg_wander_pick`, `st19:Stg_wander_pick`, `st1a:Stg_wander_pick`, `st1b:Stg_wander_pick`, `st1c:Stg_wander_pick` |
| 244 | `st05:func_80122764` | `st00:func_80110070`, `st06:func_8011DEA8`, `st09:func_80113878`, `st0a:func_80112638`, `st0b:func_80111558`, `st13:func_80102C7C`, `st14:func_801107AC`, `shl_05:func_800D935C` |
| 424 | `st05:func_80123878` | `st03:func_8011137C`, `st06:func_8011FC94`, `st08:func_8010B0A0`, `st0c:func_80109974`, `st12:func_80106F28`, `st19:func_8010B64C`, `st1b:func_8010A380` |
| 772 | `st05:func_8012478C` | `st03:func_801125F8`, `st0e:Stg_hoverer_chase_player`, `st14:Stg_hoverer_chase_player`, `st1a:func_80120950` |
| 720 | `st05:func_801214A0` | `st06:func_8011CBE4`, `st08:func_8010A148` |
| 572 | `st05:func_8012A16C` | `st06:func_8011A59C`, `st08:func_8010F6C4` |
| 308 | `st05:func_80121770` | `st06:func_8011CEB4`, `st08:func_8010A418` |

## Questions and naming

No new form question arose: all new candidates miss before promotion. The
inherited func_8011CC64 question remains unresolved: does PS1_RESIDUE permit
MATCHING when a whole position copy consumes an unwritten PS1 stack halfword?
The prior typed-tail match is not repeated or promoted pending a clear ruling.

No promotion triggers a naming pass, guard removal or fixture retirement.
The required `m7-solsw25 r1` closure entry is appended to docs/naming-log.md;
docs/naming.md needs no names-table row because no name is introduced.
Final checks, review range and tested SHA are in .team/m7-solsw25-report.md.
