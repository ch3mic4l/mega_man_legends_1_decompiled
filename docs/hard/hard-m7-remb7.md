# m7-remb7 r1: deferred B4 backlog

BASE: `7e1ff8d94d0d8ed057f5ab5f9af55d454c8259a4`; no master merge.
Outcome: **0 promoted, 0 missed, 12 skipped without a new hypothesis**.
All twelve FUNCTIONAL bodies and their fixtures remain unchanged. The brief's
fewer-than-three cutoff applies: lane1 moves to the 1.0 path next, for the
orchestrator to dispatch. No queue operation was performed.

## Procedure

Read CLAUDE.md, docs/legal.md, the current Coder rules and section-level skip
rule, the remstudy1 B4 class entries, and the remb1f/remb4f/remb5f/remh0/remh0b/
remb6 reports. Starting `make check` and `make pc-check` passed. After
`make expected`, measured every row with
`tools/diff.py FUNC --unit UNIT --nonmatching`, using the pinned compiler and
the current linked ELF's symbol addresses. None was a by-name comparison.
These are fresh baselines, not promotion evidence.

Ran `tools/branchclash.py --base BASE` separately for every row before its
final skip decision. All twelve runs exited zero, with no target-file
conflict; each ended `branchclash: OK (0 file(s) in 7e1ff8d94..HEAD)`.
The only conflicts reported as not counted were in docs/commands.md.
Merge-tree objects were written under /tmp, with the shared object store
read as an alternate; no foreign worktree was changed.

The first sandboxed baseline attempt failed in the legacy compiler pipeline
(MASPSX reported `-G0` as a missing input). The authorized compiler retry
succeeded for every row. Likewise, merge-tree initially could not write the
shared object store; using the temporary object directory resolved it.
Neither setup failure is counted as a function miss.

No new hypothesis survived the prior-search and ruling screen. Therefore no
source trial, permuter, farm job, function commit, naming commit or fixture
removal was made. This follows the brief's explicit instruction to skip a
row with no new hypothesis rather than count it as a miss. All screening
stayed within the per-function bound. Farm testing belongs to the
orchestrator's lane-tip run.

## Fresh baselines

Sizes are built/expected bytes; each result is an address-resolved
NON_MATCHING scratch compile of the unchanged production source.

| ID | Unit | Function | Differing lines | Bytes | Score | Outcome |
| --- | --- | --- | ---: | ---: | ---: | --- |
| 60 | st05/stage_objects | func_8011D1E0 | 73 | 920/928 | 2210 | skipped |
| 68 | st05/stage_objects | func_801214A0 | 59 | 716/720 | 2175 | skipped |
| 71 | st05/stage_objects | func_80123878 | 45 | 436/424 | 1957 | skipped |
| 74 | st05/stage_objects | func_80125880 | 72 | 960/980 | 1266 | skipped |
| 76 | st05/stage_objects | func_8012A16C | 25 | 572/572 | 355 | skipped |
| 102 | st06/flyers_and_routes | func_8011A59C | 22 | 572/572 | 340 | skipped |
| 104 | st06/flyers_and_routes | func_8011CBE4 | 59 | 716/720 | 2175 | skipped |
| 28 | st03/area_spawns_and_forest_scenes | func_80100BF8 | 37 | 728/724 | 1132 | skipped |
| 42 | st04/gate_tour_actors | func_80107264 | 71 | 740/744 | 2559 | skipped |
| 53 | st05/leashed_route_actors | func_80115430 | 38 | 944/948 | 900 | skipped |
| 54 | st05/leashed_route_actors | func_801157E4 | 38 | 944/948 | 900 | skipped |
| 77 | st05/trial_opening | func_8012B788 | 49 | 372/372 | 1485 | skipped |

## Per-row conditions and exclusions

All rows are study class REGALLOC. The existing typed-view, narrow-width and
frame rulings authorize only their stated conditions; they do not authorize
invented padding, alias views, carry devices or wrong call arguments.
Every row below has **commit: none**, remains FUNCTIONAL, and has the
per-row branchclash result quoted above.

### ID60: func_8011D1E0

Condition: "wanted-angle lifetime and compiler tail merge. Far/exhausted;
do not revive wrong permuter position-copy placement."
The angle rewrite already missed in remb4f; hard.md records the earlier
wanted-width, branch/tail and permuter searches. No new legal lifetime or
tail shape was identified. Skipped; no repeat of the wrong copy placement.

### ID68: func_801214A0

Condition: "speed/acceleration schedule. Previous farm best2295, exhausted;
defer." The honest StgSubCC field-view trial already left 59 lines in
remb4f. Stageasm3 records declaration ordering and alternate threshold-arm
layouts; stagefam2 records the unsupported unused 32-byte frame dead end.
The remaining threshold-control candidate did not supply a distinct legal
hypothesis beyond those searches. Skipped; no padding or repeat farm.

### ID71: func_80123878

Condition: "F129 narrow frame already explained, f44 RMW/register order.
Far/exhausted; defer." Remb4f already tried one conditional signed speed
delta followed by a single f44 store and made the result worse. The real
typed tail and explained narrow frame are already present. No new legal
RMW shape was identified. Skipped.

### ID74: func_80125880

Condition: "real coordinate/rotation/hit-status uses. Far/exhausted; no new
frame justification or legal source shape." Remb4f's signed saved-heading
trial was unchanged. The earlier self-assignment/frame work in swarm31
does not justify another slot or scheduling copy. No new same-file frame
evidence or legal shape was found. Skipped.

### ID76: func_8012A16C

Condition: "speed difference and flag lifetime; three prior farm searches.
Defer." Stagefam2 and solsw25 already cover signed flag widths, shared axis
locals, speed reuse and field/load schedules. Remb4f's later separation
reuse of an axis local was worse. No distinct legal hypothesis was found.
Skipped; no fourth farm search.

### ID102: func_8011A59C

Condition: "register rotation and extra move; twin of76, no duplicate farm."
Stageperm1 already measured this 22-line baseline. The same exhausted
allocation family and remb4f axis-reuse miss apply. No new representative
result exists to port. Skipped.

### ID104: func_8011CBE4

Condition: "St05 speed/acceleration body ported unchanged; same hard family
as68. Far/exhausted; defer." The consistent real-field view already missed
in remb4f. ID68 has no new accepted hypothesis or improved representative
result. Skipped rather than repeat the family search.

### ID28: func_80100BF8

Condition: "actor-slot reload, register allocation and delay slots; direct
literal calls. Defer until a new legal source shape." Stageasm45 already
tried the direct literal/actor-pointer form; solsw4/solsw58 identify the
refused extra argument to a no-argument callee and scalar alias. Neither
is a legal new hypothesis. No distinct call-preserving shape was found.
Skipped.

### ID42: func_80107264

Condition: "honest three-field tail, restore arm first; case0/case3
schedules. Far; defer." Solsw13/39/60 cover saved-byte widths, grouped
coordinates, restore-store orders, tail/player declaration order and
duplicated magnitude arms. No new real tail use or call-preserving schedule
was identified. Skipped.

### ID53: func_80115430

Condition: "real signed widths and whole same-file sibling slot already
documented; route/state fallthrough. Far; defer." The current baseline is
better than the study's historical 57/1663, but is still 38 lines and four
bytes short. Frc2/stagefam2 already cover the whole sibling slot, signed
selector, destination pointer, distance accumulation and row reload forms.
No new frame evidence or legal route/state shape was found. Skipped.

### ID54: func_801157E4

Condition: "Same 57/1663 F667 as 53; search representative once, port only
after normalized assembly check. Far; defer." Fresh baseline is the same
38/900 as ID53. There is no improved representative trial to normalize or
port. Skipped; no duplicate search.

### ID77: func_8012B788

Condition: "frame already correct (two8B narrow slots). Prior farm best625
is wrong counter reuse; no repeat." Frc4 already rejected that counter
reuse/inline-function result and measured signed/unsigned width variants.
The present frame supplies no gap to fill. No new legal cursor/width form
was found; a cursor walking beyond a standalone field would not provide an
array domain. Skipped.
