# m7-solsw38 r1: bounded FUNCTIONAL to MATCHING retries

Base: `dd2602acd`. Branch: `solsw38`. All 16 assigned functions were scored with
`tools/diff.py FUNC --nonmatching --unit UNIT` and their configured compiler
(overlays: -G0). Expected objects were generated with `make expected`.
No compiler settings changed. No permuter, farm job or PC function test ran.

Result: **0 promoted, 5 misses with fresh scratch forms, 11 untried after
scoring and prior-form screening**. Every source file and fixture is unchanged.
The existing NON_MATCHING bodies include historical devices; a baseline MATCH
is not permission to promote one. All scratch trials used the configured
pipeline and the same expected objects and linked-symbol resolver as diff.py.
Figures below are differing lines / score / built:expected bytes. Equal sizes
are stated where relevant. Times are approximate active minutes, rounded;
shared census/setup time is not charged to each function.

## Fresh trials

### st08 func_80101604 (about 1 minute)

Baseline: 3 / 65 / 404:404. The final player lock-field load still precedes the
pad-mask store instead of following it.

- Mutually exclusive lower/upper coordinate-limit branches (`else if`):
  26 / 1590 / 368:404.
- Pad-mask pointers created after the possible allocation call, then used for
  the several read/modify/write operations: 27 / 1125 / 388:404.
- Exploratory reuse of the dead frame-counter local for the slot's constant-1
  initialization: 7 / 280 / 404:404. Discarded; local reuse does not justify
  parking a constant without the named-constant ruling's register evidence.

No source change. The old empty-do/while reload boundary and raw-offset
scheduler forms were not repeated. Prior: `hard-m7-stageasm25.md`,
`hard-m7-stageasm49.md`, `hard-m7-swarm31.md`, prior `hard-m7-solsw4.md` and
`hard-m7-solsw19.md`. Rules: ordinary control flow; 11-02 local reuse does not
supersede the refused-forms checklist.

### st06 Stg_actor_shadow_step (about 1 minute)

Baseline: 7 / 285 / 640:644. A fresh local `StgPos shadow` computes the lowered
snapshot before assigning the complete output sub-record; the effect still
receives the original tail's shadow and real two-word effect array.
Result: 26 / 1203 / 672:644. No source change.

This did not move the y subtraction before an overlapping snapshot store.
The old direct subtraction/cast variants were not repeated. Prior:
`hard-m7-stagerule1.md` (F193, including its bounded retries),
`hard-m7-stageasm37.md`, prior `hard-m7-solsw19.md`.
Rule: ordinary defined aggregate computation; the independent-store ruling
still does not cover the original dependent shadow-copy/y-update pair.

### st19 func_80106238 (about 4 minutes)

Baseline: 12 / 450 / 616:616. The byte selector remains a byte; the explicitly
refused signed-halfword selector was not measured again.

| Fresh form | Lines / score / bytes |
|---|---|
| Duplicate common speed/timer/mode setup in both first-lookup arms | 13 / 510 / 616:616 |
| Switch on the first-lookup sentinel | 12 / 450 / 616:616 |
| Complete found-selector return, with final stores in each path | 12 / 450 / 616:616 |
| Reuse the consumed direction local for collision flags | 60 / 911 / 624:616 |
| Name the multi-lookup direction table at its first use, after the bearing call | 26 / 825 / 604:616 |
| Combine table naming with direction/collision local reuse | 51 / 1362 / 612:616 |

No source change. Rules: 11-02 complete-arm duplication and disjoint local
reuse; ordinary table access with several lookups. Prior:
`hard-m7-stagesingle3.md` (including the explicit s16 refusal),
`hard-m7-stageasm48.md`, `hard-m7-stageasm50.md`, prior `hard-m7-solsw15.md`.
The best fresh forms tie the baseline, so there is no closer body to retain.

### st1a func_80129EC4 (about 1 minute)

Baseline: 60 / 3968 / 500:536. A texture-page local is declared in the actual
tail block, after the last trig call and before the product, rather than held
across the earlier calls. Both `const` and non-const forms, with high/middle/low
shade OR association, give 55 / 3298 / 496:536. The smaller numerical score
still misses the frame, scheduling and final scene branches. No source change.

Rule: 11-02 named constant without a loop, initialized once at declaration;
no early address or call-order change. Prior: `hard-ptrorder.md`,
`hard-m7-swfixst1b.md`, prior `hard-m7-solsw14.md` (top-of-function const form).
No claim is made that the non-const spelling independently passes the rule;
it provides no match and was not retained.

### st19 func_80104124 (about 1 minute)

Baseline: 140 / 4466 / 888:912. Limit the player-pointer local to the actual
spawn branch, and use direct player-position expressions in the later aim
calls: 145 / 4724 / 884:912. Also put the complete selected child-coordinate
store in each side arm: 141 / 4384 / 896:912. Neither matches. No source change.

The child-address reloads across potentially aliasing stores and calls remain,
and the turn callee keeps its actual narrow parameter type. The side-arm form
was measured only in combination with the new player lifetime; the historical
side-arm-only trial was not repeated. Rules: ordinary variable lifetime and
complete-arm duplication. Prior: `hard-ptrorder.md` (headers10),
`hard-m7-stageasm41.md`, `hard-m7-stageasm48.md`.

## Full pool census and screened exclusions

Each unchanged function retains its base implementation, `dd2602acd`.
Untried means no fresh source-form trial, not an unmeasured baseline.
Screened rows took less than one active minute each, excluding shared census.

| Unit/function | Baseline lines / score / bytes | Result and remaining reason |
|---|---|---|
| st06 func_8010C0F4 | 2 / 10 / 280:280 | Untried: overlapping word/halfword store device; `hard-m7-devsweep2.md`, `hard-m7-stagefam6.md`, prior solsw22/19 reports. Independent-store order does not cover overlapping bytes. |
| st06 Stg_hopper_chase_player | 3 / 15 / 388:388 | Untried: saved sub-record pointer accesses only one distinct halfword; D7. `hard-m7-retry7a.md`, `hard-m7-retry7b.md`, prior solsw5/19 reports. |
| st08 func_80101604 | 3 / 65 / 404:404 | Miss: fresh forms above; baseline kept. |
| st06 Stg_actor_shadow_step | 7 / 285 / 640:644 | Miss: fresh aggregate-output form above; baseline kept. |
| st19 func_80106238 | 12 / 450 / 616:616 | Miss: fresh plain forms above; s16 selector refusal unchanged. |
| st19 func_8010720C | 31 / 1158 / 412:440 | Untried: one-use early +0x2E8 address, repeated table scaling and saved-register gap. `hard-m7-stagesingle3.md`, `hard-m7-stageasm41.md`, prior `hard-m7-solsw3.md` already tried typed tails, a gap covered by one sibling, and local reuse. Loads-only ruling does not permit the early address. |
| st06 Stg_wander_pick | 38 / 714 / 540:552 | Untried: F18 pause-table address survives calls for one lookup. `hard-m7-stagerule1.md`, prior solsw19 report. The 11-03 loads-only rule explicitly leaves this pointer refused. |
| st1a func_80129714 | 44 / 3180 / 204:252 | Untried: original point word consumes an unwritten halfword. Prior `hard-m7-solsw14.md` already tried named constants with the point defined; `hard-m7-swfixst1a.md`, `hard-m7-stageasm24.md`. Do not restore an unassigned local read. |
| st1a func_80129EC4 | 60 / 3968 / 500:536 | Miss: fresh late texture-local forms above; baseline kept. |
| st1a func_80128F2C | 92 / 2726 / 828:864 | Untried: defined endpoint forms already tried, including cursor and goto in prior `hard-m7-solsw14.md`; `hard-m7-stageasm52.md`. No fresh allowed form identified. |
| st19 func_80104124 | 140 / 4466 / 888:912 | Miss: fresh lifetime/combined-arm forms above; baseline kept. |
| st08 func_801018CC | 140 / 6696 / 1720:1720 | Untried: large state-machine allocation and merge gap; typed and shared-phase forms already logged in `hard-m7-stageasm53.md`, `hard-m7-stagesingle1.md`, prior solsw19 report. No fresh allowed form identified. |
| st19 St19_fire_muzzle | 25 / 148 / 540:540 | Untried: prior `hard-m7-solsw15.md` already measured honest multi-field shot work and player-pointer lifetime/const forms. No fresh allowed form identified. |
| st03 func_8010AB8C | 18 / 839 / 364:368 | Untried: explicit D7 single-use early sub-record pointer refusal, 11-02; prior solsw5/22 reports and `hard-m7-stagesingle1.md`. |
| st03 func_8010AA28 | 32 / 1098 / 352:356 | Untried: same explicit D7 refusal; prior solsw5/22 reports and `hard-m7-stagesingle1.md`. |
| st05 func_80110214 | MATCH / 0 / 304:304 | Untried: cancelling pointer increments remain D2. `hard-m7-stageasm49.md`, `hard-m7-stagesingle1.md`, prior solsw4/20 reports already measured honest tail/countdown forms. Never promote the baseline device. |

## Exact families and scope

`tools/families.py` found these pool members with exact copies. No form was
ported because no promotion survived. Every copy outside the function pool
was left untouched, including copies in an assigned source file.

- 644 B: st06 `Stg_actor_shadow_step`; outside pool: st05 `func_8010A9EC`,
  st0a `Stg_actor_shadow_step`, st0c `func_80101E90`, st10 `Stg_actor_shadow_step`, st11 `func_801007CC`.
- 388 B: st06 `func_80108F6C`; outside pool: st05 `func_8010B438`,
  st0a `func_801029CC`, st0c `func_801028DC`, st10 `func_80101F5C`, st11 `func_80101218`.
- 552 B: st06 `func_8010A684`; outside pool: st03 `func_80108EC0`,
  st04 `func_80103498`, st05 `func_8010E73C`, st08 `func_80103ED0`, st12 `func_80102E44`.
- 280 B: st06 `func_8010C0F4`; outside pool: st06 `func_8010DD70`,
  `func_8010E234`, `func_80112F34`.
- 864 B: st1a `func_80128F2C`; outside pool: st0e `func_8010DF54`, st14 `func_801059A8`.

No new ruling question. Existing refusals were honored; no fixture was retired
and no naming pass was due. Sandbox compiler runs failed with MASPSX receiving
no assembly (`FileNotFoundError: '-G0'`); authorized outside-sandbox runs
produced all reported measurements. This was an environment failure, not a
source result.
