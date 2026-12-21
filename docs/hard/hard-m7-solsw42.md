# m7-solsw42 r1: bounded FUNCTIONAL to MATCHING retries

**1 promoted / 5 fresh misses / 11 without a fresh form (17 measured).**
All other production bodies and tiers retain their base text. Work stayed in the assigned worktree;
only the pool file `src/ovl/st03/hoverers_tile_cubes.c` has a retained source change.
No compiler setting, shared header, fixture, claims row or queue changed.
No permuter, farm test or local pc-test ran. Conversion work ended before the 03:30 local cutoff.

Base: `6b31b34032b59a3e7bab76ccc7247f6f6418111e`. All pool units use the configured overlay `-G0` / `-O2` pipeline.
The main-only D1 measurement approvals do not apply: neither named main function is in this pool.

## Promotion

`st03:func_80113DB8` (236 B): conversion `384cd3f91`, naming `64adfd996`.
The last countdown assignment now precedes the step increment; the base placed it after
that increment. The historical carried-load temporary is not restored. The destination fields are distinct;
no call or volatile access is crossed. This applies the 11-01 independent-store and 11-02
independent-field-order rulings. The refused 11-02 carry temporary is absent.
This ports the successful st13 form recorded in prior solsw18 (`0bc6bb3f9`) to the owned st03 copy;
it does not repeat a failed target form. By-name scratch baseline: 12 lines / score 505, 240/236 B;
port: one relocation-display line / score 5, 236 B. Normal linked diff: MATCH.
Full `make check` passed before both commits. The NON_MATCHING/ASM alternative is removed.
The existing `st03_func_80113DB8` fixture and its runner registration remain unchanged.
Its symbol stays because the stage object kind and countdown table ownership are unknown.
The separate naming commit adds readable locals, a short comment and the required naming records.

## Fresh misses

All variants below use `--nonmatching --by-name --unit UNIT`; each is compared with a baseline
in the same mode. Each temporary source edit was restored in a finally block. A nonmatch is not
retained merely for a score gain. The 11-02 consumed-value reuse ruling covers each reuse:
the old value has no later read. The motion view uses the existing real position/fixed arrays.

| Function / variant | Result |
| --- | --- |
| `func_80110214` / by-name-baseline | MATCH |
| `func_80110214` / reuse-angle-for-count | 20 differing lines, size 308 vs 304 bytes (score 1155) |
| `func_80110214` / reuse-call-result-and-count | 20 differing lines, size 308 vs 304 bytes (score 1155) |
| `func_8011B534` / by-name-baseline | 27 differing lines (score 330) |
| `func_8011B534` / reuse-contact-for-turn | 117 differing lines, size 964 vs 956 bytes (score 1820) |
| `func_8011B534` / reuse-contact-through-blend | 131 differing lines, size 960 vs 956 bytes (score 2180) |
| `func_80111B1C` / by-name-baseline | 20 differing lines (score 1100) |
| `func_80111B1C` / reuse-flag-for-values | 18 differing lines (score 1080) |
| `func_80111B1C` / reuse-index-for-values | 18 differing lines (score 1080) |
| `func_8011B0B4` / by-name-baseline | 20 differing lines, size 788 vs 792 bytes (score 440) |
| `func_8011B0B4` / motion-array-and-no-parked-state | 32 differing lines, size 788 vs 792 bytes (score 725) |
| `func_8011B0B4` / motion-array-and-reuse-pitch | 32 differing lines, size 788 vs 792 bytes (score 725) |
| `func_8011B0B4` / reuse-pitch-for-segments | 32 differing lines, size 788 vs 792 bytes (score 725) |
| `func_8012A16C` / by-name-baseline | 25 differing lines (score 355) |
| `func_8012A16C` / reuse-axis-cell-for-separation | 49 differing lines (score 480) |
| `func_8012A16C` / reuse-both-differences | 52 differing lines (score 525) |
| `func_8012A16C` / reuse-speed-difference-for-separation | 44 differing lines (score 475) |

For the table-copy helper, the 18-line / 1080 by-name result is closer than its 20-line / 1100
by-name baseline but is still not MATCHING. No source change is retained.
For the landing-handler probes, the parked `counter = 1` / state copy was removed in every
fresh candidate before the real-array or pitch/counter changes were measured.
The countdown probes likewise remove the cancelling pointer steps in every fresh candidate.

## Full pool census and prior-attempt decisions

A baseline MATCH can still contain a refused device. Zero minutes means measured and history-screened
without a fresh C variant; it does not mean the entry was skipped in the census.
Dedicated minutes are approximate and exclude shared setup, history reads and final checks.

| Unit / function | Initial comparison | Result | Minutes | Ruling / disposition; earlier logs |
| --- | --- | --- | ---: | --- |
| `st1d/text_8010F180:Stg_actor_reaction_begin_alt` | MATCH | untried | 0 | D7 one-use reaction address; prior solsw16 already measured the exact typed heading/hold tail on this same function. No replay of that logged form. Earlier: hard-m7-stagerule1.md F228; prior hard-m7-solsw16.md. |
| `st05/stage_objects:func_8011B0B4` | 20 differing lines, size 788 vs 792 bytes (score 440) | miss | 2 | Fresh real-array motion view and disjoint pitch/segment reuse; no match. Existing parked state-5 value is not promoted. Earlier: hard-m7-stagesingle1.md; prior hard-m7-solsw17.md. |
| `st05/stage_objects:func_8011B534` | 27 differing lines (score 330) | miss | 2 | Fresh completed-contact/blend value reuse; no match. Direction-byte versus heading-load scheduling remains. Earlier: hard-m7-stagesingle1.md; hard-m7-stageasmfam1.md. |
| `st05/stage_objects:func_8011CC64` | 1 differing line (score 5) | untried | 0 | Previously matched two-field tail still copies the unwritten position.w halfword through PS1_RESIDUE. No current plain-C ruling resolves that; do not replay. Earlier: prior hard-m7-solsw3.md; prior hard-m7-solsw17.md. |
| `st05/stage_objects:func_8011CE1C` | 5 differing lines (score 25) | untried | 0 | Raw coordinate stores followed by shifted readbacks remain a refused device; genuine typed motion form already measured at 24 lines. Earlier: hard-m7-devsweep3.md; hard-m7-stagesingle1.md. |
| `st05/stage_objects:func_8011D1E0` | 73 differing lines, size 920 vs 928 bytes (score 2210) | untried | 0 | Original angle-copy and duplicated-angle-tail allocation still differs; s16 copy, alternate-angle, nested branches and tail duplication already logged. Earlier: hard.md, st05 func_8011D1E0; hard-m7-stageasm53.md. |
| `st05/stage_objects:func_801214A0` | 59 differing lines, size 716 vs 720 bytes (score 2175) | untried | 0 | Unused 32-byte original frame has no established single original sibling covering it; no pad or compiler change. Earlier: hard-m7-stageasmfam1.md; hard-m7-stagefam2.md. |
| `st05/stage_objects:func_80121770` | 3 differing lines, size 312 vs 308 bytes (score 110) | untried | 0 | Fourth probe halfword must be initialized because the real callee consumes eight bytes; its extra store prevents a match. Whole eight-byte copies and original-fourth-halfword copy already tried. Earlier: hard-m7-stagefam2.md; hard-m7-stageasm53.md. |
| `st05/stage_objects:func_80122764` | MATCH | untried | 0 | Score-zero body contains position self-stores, expressly refused as D2; no new allowed form. Earlier: hard-m7-devsweep1.md; hard-m7-stagefam4.md. |
| `st05/stage_objects:func_80123878` | 45 differing lines, size 436 vs 424 bytes (score 1957) | untried | 0 | Typed-route, narrow-heading, post-store reload and shared-tail forms already tried; original frame remains 0x48 versus current 0x28. No new single-sibling evidence. Earlier: hard-m7-stagefam5.md; prior hard-m7-solsw17.md. |
| `st05/stage_objects:func_8012478C` | 76 differing lines, size 728 vs 772 bytes (score 4181) | untried | 0 | F272 missing frame region (original 0x58, current 0x30); no one original relevant sibling documented covering it. Earlier: hard-m7-stagebig1.md; prior hard-m7-solsw16.md. |
| `st05/stage_objects:func_8012A16C` | 25 differing lines (score 355) | miss | 2 | Fresh disjoint-lifetime speed/separation and axis-cell/separation reuse; no match. Sub-pointer and arithmetic result allocation remain. Earlier: hard-m7-stageasmfam1.md; hard-m7-stagefam2.md. |
| `st03/hoverers_tile_cubes:func_801125F8` | 75 differing lines, size 728 vs 772 bytes (score 4176) | untried | 0 | Same F272 missing frame region as st05 func_8012478C; no manufactured frame local or union of siblings. Earlier: hard-m7-stagebig1.md; prior hard-m7-solsw19.md. |
| `st03/hoverers_tile_cubes:func_80113DB8` | 19 differing lines, size 240 vs 236 bytes (score 550) | MATCHING | 4 | Direct countdown assignment before independent step increment (11-01 independent stores; 11-02 independent field-read order). Port of the successful st13 sibling, without the refused carried load. Earlier: hard-m7-stagerule1.md F499; prior hard-m7-solsw18.md. |
| `st19/text_801106C4:func_80111458` | 10 differing lines, size 256 vs 268 bytes (score 725) | untried | 0 | Field reload is hoisted over the global store; raw-offset second view and redundant range-test forms remain refused. Complete switch-arm tail duplication already missed. Earlier: hard-m7-stageasm41.md; prior hard-m7-solsw13.md; hard-m7-solsw24.md. |
| `st19/text_801106C4:func_80111B1C` | 23 differing lines (score 1115) | miss | 2 | Fresh index/flag reuse for each table value gives a small score gain but no match; serial load/store scheduling still differs. Earlier: hard-m7-stageasm4.md; prior hard-m7-solsw13.md; hard-m7-solsw24.md. |
| `st05/vertical_scene_actors:func_80110214` | MATCH | miss | 2 | Fresh angle/countdown and call-result reuse after removing cancelling pointer steps; no match. D2 pair remains only in unchanged FUNCTIONAL source. Earlier: hard-m7-stageasm49.md; hard-m7-stagesingle1.md. |

Priority reaction entry: the prior solsw16 report already contains the exact same-function typed
heading/hold-tail promotion (`139ee48aa` / `2322e812d`), while this base retains the old D7 body.
That history was read first; the brief says not to repeat a logged form, so this pass records the
provenance and leaves that body unchanged rather than claiming the old form as fresh work.

## Measurement setup

`make expected` supplied initially absent expected objects. The sandbox kills the 32-bit cc1
with SIGSYS, which manifests downstream as MASPSX receiving no input. Successful compiler probes
and rebuilds used the authorized outside-sandbox execution path; no compiler or host setting changed.
The duplicate `func_801125F8` name was measured with explicit unit `st03/hoverers_tile_cubes`.
Baseline comparisons used fresh linked ELFs. Edited-source probes used the explicit by-name mode
because their ELFs are stale. Final promotion proof uses normal linked comparison and full-disc identity.

## Families outside the pool

The fresh `tools/families.py` inventory reports the following exact families; no foreign copy was edited.
The historical F499 node-initializer siblings are st13 `func_8011465C` and st1b `func_8010BEBC`;
the current normalized census does not group F499. Both siblings are outside the pool.

| Bytes | Owned member(s) | Other members, untouched |
| ---: | --- | --- |
| 244 | `st05:func_80122764` | `st00:func_80110070`, `st06:func_8011DEA8`, `st09:func_80113878`, `st0a:func_80112638`, `st0b:func_80111558`, `st13:func_80102C7C`, `st14:func_801107AC`, `shl_05:func_800D935C` |
| 424 | `st05:func_80123878` | `st03:func_8011137C`, `st06:func_8011FC94`, `st08:func_8010B0A0`, `st0c:func_80109974`, `st12:func_80106F28`, `st19:func_8010B64C`, `st1b:func_8010A380` |
| 180 | `st1d:Stg_actor_reaction_begin_alt` | `st09:Stg_actor_reaction_begin`, `st0e:Stg_actor_reaction_begin`, `st13:Stg_actor_reaction_begin`, `st14:Stg_actor_reaction_begin`, `st1d:Stg_actor_reaction_begin` |
| 772 | `st03:func_801125F8`, `st05:func_8012478C` | `st0e:Stg_hoverer_chase_player`, `st14:Stg_hoverer_chase_player`, `st1a:func_80120950` |
| 720 | `st05:func_801214A0` | `st06:func_8011CBE4`, `st08:func_8010A148` |
| 572 | `st05:func_8012A16C` | `st06:func_8011A59C`, `st08:func_8010F6C4` |
| 308 | `st05:func_80121770` | `st06:func_8011CEB4`, `st08:func_8010A418` |

## Questions

No new ruling is requested and no questionable form is committed as MATCHING. The already logged
PS1_RESIDUE question for `func_8011CC64` remains unresolved by this task.

The task report records the final tested SHA, review range and required check results.
