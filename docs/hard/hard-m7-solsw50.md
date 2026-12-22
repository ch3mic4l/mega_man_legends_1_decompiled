# m7-solsw50 r1: bounded matching retries

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`. Result: **1 promoted / 5 misses / 10 untried** (16 functions).
Untried means measured and history-screened without a fresh source variant. All misses were restored exactly.
Only main `Actor_stage_reset` changes production code. No compiler settings, ABI, fixtures, shared headers,
claims, foreign source files, farm jobs or local PC tests changed. No permuter ran.

## Measurement context

`make expected` supplied missing expected objects. Sandboxed legacy cc1 produced no assembly; successful
measurements and make check used the approved execution path outside that sandbox, within this worktree.
Every initial score used `tools/diff.py FUNC --nonmatching --unit UNIT` with configured settings:
main/actor_actions -G32, main/scene_script -G0, all overlays -G0; all use the existing -O2.
Scratch forms used the same whole-unit NON_MATCHING context with --by-name while the ELF was stale.
By-name aliases and changed local-function offsets are not source-form gains. The promotion was verified
by the actual normal build, address-resolved diff and full byte-identity check.

## Promotion: Actor_stage_reset (528 B)

Conversion: `b321ffc51cd8cb755d2717a8a69e56978b462762`; naming: `a807bcf750d042fd54909ca8891fd45a008a8f86`.
Initial NM: 5 lines / score 51. Comparable by-name baseline: 7 / 61. Remove the redundant ActorInit
pointer local and access the same fields through casts of the existing actor parameter: 3 / 15, all
remaining lines relocation spellings. Normal plain-C build: **MATCH**, 528 B. No memory operation,
field type, store order, call order or signature changes. This is plain C; no special ruling exception,
new saved-address local, dead parameter copy, frame local or scheduling barrier is needed.
The older mainsecond1/mainretry3/solsw32 trials kept an actor alias or changed its initialization;
this form removes that alias entirely. A read-only SaveStage view control was 92 / 4293, 488/528 B,
and was discarded. About 8 active minutes including promotion and naming validation.
Existing assembly-derived Actor_stage_reset fixture remains registered and byte-for-byte unchanged;
it covers the default path, including the inclusive clear endpoints. No new test-execution claim.
Actor_reset_stage is a naming proposal because completing its rename reaches PC fixtures outside
our source pool. Reversing restore_save/save_image and stripping comments proves naming token identity.
The family census reports no copy for this function.

## Fresh misses

### func_8001E4C4 (about 2 active minutes)

Prior: mainsmall1, maineighteenth1, mainretry3, prior solsw10/19. Named const skip, loop/goto/cursor
forms and independent increment order were already tried; none was repeated as a new trial.
By-name baseline: 6 / 38, 140/140 B. Named non-const skip_entry = 0xFF before the counter:
11 / 344, same size; declared after the counter: 6 / 38. Unsigned full-width counter: 6 / 233.
11-01/02 named-constant rule applies to the original held sentinel; ordinary counter signedness
was also measured. No form matches. Counter/second-pointer saved registers still exchange roles.

### func_8003EEC0 (about 2 active minutes)

Prior: swfix21..25, maintwentythird1, mainretry3, solsw32, prior solsw5/15. Named const/non-const
aim_mode and typed aim records were already tried. By-name baseline: 6 / 225, 712/712 B.
Duplicate the complete fallback arm for the three failure gates: 39 / 2020, 784/712 B.
The same complete fallback duplication with early returns: 39 / 2020, 784/712 B.
The 11-02 complete-arm-duplication ruling covers these forms; neither solves the call delay slot.

### func_8001E968 (about 1 active minute)

Prior: mainninth1, swfix27, mainretry3, prior solsw10/19. Helpers, typed extra block and table-store
ordering were tried before. By-name baseline: 25 / 133, 384/384 B. Remove the redundant zero/result
local and return the allocated pointer directly, returning zero in the default case:
27 / 717, 368/384 B. Ordinary return-path simplification; no empty loop wrapper or ABI change.
The saved source/result register problem remains.

### func_800414F0 (about 1 active minute)

Prior: mainuntried2, mainretry3, solsw32. Dead-vector, high-half, defined-shift and field-order
forms were already tried. By-name baseline: 39 / 1742, 596/604 B. Remove the ReachBox alias
and access the same owner fields directly through PS1_P(ReachBox, owner): unchanged 39 / 1742.
This is an ordinary view-expression simplification under C1; it does not close the loop/register gap.

### func_801018CC (about 1 active minute)

Prior: stageasm53, stagesingle1, retry2a, prior solsw4/19. Initial NM: 140 / 6696, 1720/1720 B.
Comparable by-name baseline: 111 / 6526. Remove the redundant controller alias, using the same
StgRec casts of its record parameter: unchanged 111 / 6526, same size. Plain C, no new ruling.
No source variant retained. The broad state-machine/register differences remain.

## Full initial census and disposition

Every unchanged row stays at the base SHA above. Active triage per untried row was under one minute,
excluding shared measurement/history-reading setup. A zero baseline is never itself a promotion.

| Unit / function | Initial NM result | Result |
| --- | --- | --- |
| `main/actor_actions:Actor_stage_reset` | 5 differing lines (score 51) | MATCHING; promotion above |
| `main/actor_actions:func_8003EEC0` | 6 differing lines (score 225) | miss; unchanged FUNCTIONAL |
| `main/actor_actions:func_80040818` | 125 differing lines, size 760 vs 724 bytes (score 4169) | untried; Point/store scheduling and an extra saved register. Earlier complete snapshots, typed records, scalar displacement and independent point-store order were tried (mainretry4/5, lane6gap1, solsw32). |
| `main/actor_actions:func_800414F0` | 39 differing lines, size 596 vs 604 bytes (score 1742) | miss; unchanged FUNCTIONAL |
| `main/actor_actions:func_80042094` | 29 differing lines, size 184 vs 192 bytes (score 762) | untried; The correct else-path zero loses the saved held-input register and 0x28 frame. The historical one-line body stores the wrong held input (mainninth1, swfix24, solsw32). |
| `main/scene_script:func_8001E4C4` | 6 differing lines (score 38) | miss; unchanged FUNCTIONAL |
| `main/scene_script:func_8001E550` | 63 differing lines, size 364 vs 368 bytes (score 2503) | untried; The original reads an unassigned fourth stack word; retain the deliberate defined zero (mainsecond4, functd7, prior solsw19). |
| `main/scene_script:func_8001E968` | 26 differing lines (score 143) | miss; unchanged FUNCTIONAL |
| `st14/boss_and_lake_group:func_8010E03C` | MATCH | untried; One +0x500 address held across calls for one typed pass remains D7; the early-load ruling covers memory loads, not address arithmetic (retry7b, farmhits25). |
| `st14/boss_and_lake_group:func_8010E0B0` | MATCH | untried; One +0x500 address held across animation calls for one pass remains D7 (stagefam7, retry7b, prior solsw20). |
| `st14/boss_and_lake_group:func_801107AC` | MATCH | untried; Zero still uses three position self-stores; plain forms are shorter. D2 is not reopened (stagefam4, retry7b). |
| `st08/area_spawns_and_score_scene:func_80101604` | 3 differing lines (score 65) | untried; Final f12E reload precedes the mask store in generated code. Raw alias and empty do/while reload boundaries were refused; pointer/equality/else-if forms already tried (stageasm25/49, stagesingle1, retry2a). |
| `st08/area_spawns_and_score_scene:func_801018CC` | 140 differing lines (score 6696) | miss; unchanged FUNCTIONAL |
| `st1d/patrol_actors:Stg_actor_variant_init` | MATCH | untried; D7: one real tail store through the saved address. Current hard-m7-solsw16 supersedes its earlier unmerged success report: rerouted base-field accesses manufactured the second use and were reverted. The allowed descriptor-store reorder alone does not cure D7. |
| `st1d/patrol_actors:func_8010965C` | MATCH | untried; The saved +0x348 tail address reads only f382. Repeating that field is one distinct use; no extra use is manufactured (stagerule1 F298, solsw16). |
| `st0d/boat_shop_scenes:func_801042D0` | 22 differing lines, size 364 vs 372 bytes (score 548) | untried; The original extra outgoing stack words do not authorize changing the real three-argument Stg_rowtab_create ABI; frame and effect-store differences remain (stagefam3, stageasm56, prior solsw20). |

## Family boundaries

No exact family was found for the promoted function. All outside-pool copies remain untouched:

- `st14:func_801107AC` (244 B): `st00:func_80110070`, `st05:func_80122764`, `st06:func_8011DEA8`, `st09:func_80113878`, `st0a:func_80112638`, `st0b:func_80111558`, `st13:func_80102C7C`, `shl_05:func_800D935C`.
- `st1d:Stg_actor_variant_init` (408 B): `st09:Stg_actor_variant_init`, `st0e:Stg_actor_variant_init`, `st13:Stg_actor_variant_init`, `st14:Stg_actor_variant_init`.
- `st1d:Stg_chase_player_timed_b` (268 B): `st09:func_8010BED8`, `st0e:func_80103710`, `st14:func_8010A02C`, `st1d:func_8010E278`.
- `st0d:func_801042D0` (372 B): `st0b:func_80111E90`.
- `st14:func_8010E0B0` (252 B): `st0e:func_80100BAC`.
- `st14:Stg_title_controller_run` (116 B): `st0e:Stg_title_controller_run`.

## Questions

None. No candidate needing an additional ruling was promoted. Existing D7/D2, residue and callee-ABI
limits remain in force. The two named measure-first D1 functions in the brief are outside this pool;
no compiler-setting experiment was applicable. Conversion work ended before the 03:30 local cutoff.
