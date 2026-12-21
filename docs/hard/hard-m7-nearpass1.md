# Nearpass1: bounded linked retries

BASE: `5d1151e2a9ce5263d8c6d55fedfde3db684562a2`. Nine assigned FUNCTIONAL functions, 5,976 expected bytes. All nine were retried; none matched or was promoted. Production C and fixtures are unchanged. [Retained C diffs and individual commands/results](hard-m7-nearpass1-variants.md) contain 81 measured variants plus nine linked baselines. These are source trials, not a census or permuter result.

## Measurements and stopping points

The first baseline column is the brief's full `tools/diff.py FN --unit UNIT --nonmatching` measurement; the second and best columns use a normal link with only that target body enabled. Full-unit relocation noise is not counted as a target-only improvement. Every comparison exited 1. Expected bytes are from the brief. Trial labels link into the appendix by row/function/label heading.

| Row | Unit / function | Expected B | Full NON_MATCHING baseline lines | Target-only baseline → best lines | New variants | Tried; why it stops; next lever |
| --- | --- | ---: | ---: | --- | ---: | --- |
| F140 | st03/forest_dialog_lead / St03_step_idle | 28 | 1 | 1 → 1 | 5 | Literal state, reordered stores, switch, snapshot, early return; all retain the boundary extent issue or worsen code. Best baseline/explicit-else-return is 32 B. Next: resolve the joint F140/F141 boundary and dual-entry representation; see the subsequent [nearpass2 joint evidence](hard-m7-nearpass2.md#joint-f140f141-the-boundary-is-a-real-pair-of-entry-points). |
| F141 | st03/forest_dialog_lead / Stg_face_near_obj_step | 192 | 16 | 16 → 2 | 5 | Typed enclosing approach tail, position snapshot, state width/if/store order/return. Best tail-reproduction is 188 B versus 192 B with boundary/relocation differences; no target match. Next: resolve the joint F140/F141 boundary and dual-entry representation; nearpass2 subsequently measured the complete pair and retained both FUNCTIONAL. |
| F026 | main/world_draw / Map_draw_queued_tiles | 380 | 11 | 2 → 1 | 16 | Narrow input, PS1_RESIDUE pad, index widths/bit slices, flag source, draw order, branch split, pointer-add operand order, low-word shifts. Best narrow-input-reproduction is 380 B, score 10. Commuted address-add operand remains. Next: ordinary pointer/index scheduling; no integer-pointer roundtrip device. |
| F151 | st05/stage_objects / Stg_route_check_entry | 456 | 10 | 5 → 3 | 8 | Typed waypoint records; corner expression, byte/wide locals, direction lifetime, indexed record, direct result, unsigned step. Best corner-reproduction is 456 B, score 15. Direction load/consumer register differs. Next: compatible direction lifetime around corner computation. |
| F159 | st06/flyers_and_routes / Stg_route_check_entry | 456 | 5 | 5 → 3 | 8 | Same eight forms as F151, with the same 456 B/score 15 best and register mismatch. Next: one compatible direction-lifetime form applied to both copies. |
| F171 | st09/slam_and_throwables / Stg_jump_toward_player_step | 836 | 3 | 3 → 1 | 11 | Typed actor/player positions and fixed snapshot, coordinate ownership, heading width, assignment order, volatile-coordinate controls, subtraction forms. Best x-owner-reproduction is 836 B, score 10; equivalent actor-X load uses a different base register. Next: ordinary owner lifetime near that load. |
| F160 | st06/flyers_and_routes / St06_step_damage_and_death_fx | 760 | 4 | 4 → 4 | 13 | Signed wide random sample, z local/mask/division, member update, full-width random and narrowing combinations. No improvement over baseline 756 B/score 310. Required sign-extension/lifetimes resist compatible forms. Next: fresh defined random-sample lifetime form. |
| F148 | st05/stage_objects / Stg_landing_sequence_step | 792 | 20 | 20 → 4 | 9 | Owning cycle/segments, defined coordinate scaling, countdown/counter widths, split store and ordinary shared-height inline helper. Best shared-height-helper is 792 B, score 70; saved-register/load scheduling differs. Next: compatible height-helper parameter/lifetime scheduling. |
| F179 | st0b/scene_and_near_actors / Stg_update_multi_part_actor | 2076 | 6 | 4 → 2 | 6 | Held brightness constant, declaration/width, STG_SET_BYTE_PAIR, conditional toggle and snapshot. Best held-brightness-reproduction is 2076 B, score 10. Constant/register scheduling remains. Next: ordinary brightness lifetime preserving all nine part writes. |

No refused device was promoted, no wrapper remained enabled, no MATCHING/FAKEMATCH function was demoted. All nine remain FUNCTIONAL. Every retained variant has its own command and C patch in the appendix. The baseline outputs are local `.team/m7-nearpass1-r1-Fxxx-baseline.txt`; normal-link baselines use `-linked-baseline.txt`. Target-only differences supersede early full NON_MATCHING exploratory trial comparisons. No farm or local permuter was run.

One overlapping st06 experiment invalidated an apparent effects match. That measurement was discarded; the source was restored from HEAD and all affected effects variants were repeated in isolation. Only the isolated mismatches appear in the appendix. No promotion or semantic claim rests on the discarded result.

## Focused synthetic semantic control

The existing `src/pc/functest/st06_St06_step_damage_and_death_fx.c` was compiled freshly with GCC, together with an extracted effects body using `s32 rnd; rnd = (s16)rand();`. The unmodified fixture compares the complete actor record and hook/effect records against its model. A temporary binary linked those fresh objects with existing cached PC test dependencies, replacing the effects weak definition with the candidate. This is a synthetic-only control, not an exact-tip suite or proof that the candidate matches the PS1. The isolated linked candidate is 34 lines off, 752 versus 760 B, and was rejected.

Compile flags: `gcc -m64 -std=gnu17 -O2 -DVERSION_PC -DNON_MATCHING -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -ffunction-sections -fdata-sections -Iinclude -Isrc/pc -Isrc/pc/runtime -c SOURCE -o OBJECT`. Link arguments came from `ninja -f build/pc/build.ninja -t commands build/pc/pc_functest` (link command only, no build-revision stamp). `objcopy --redefine-sym st06__St06_step_damage_and_death_fx=nearpass_original_effects` renamed the cached weak symbol in a scratch copy, and the freshly compiled candidate and fixture replaced their corresponding objects. No production or fixture file was edited for this control.

Commands/results (scratch under `~/.cache/mml-tmp/nearpass1`):

- `candidate-ft --only st06_St06_step_damage_and_death_fx`: exit 0, `pc-functest: PASS (4992 checks, 1 function(s))`; output `.team/m7-nearpass1-r1-focused-candidate.txt`.
- `mutant-z-mask-ft --only st06_St06_step_damage_and_death_fx`: exit 1; rejected at fixture line 87, `memcmp(&effect,&wantfx,sizeof effect)==0`; output `.team/m7-nearpass1-r1-focused-mutant-z-mask.txt`.

Candidate C patch is appendix F160 / wide-sign-sample. The mutant changes only:

```diff
- ((rnd >> 6) & 0xF)
+ ((rnd >> 6) & 3)
```

No new fixture, production fix, shared-RAM promotion, or exact-tip sanitizer result is claimed. The task's final committed range changes documentation only; the brief's sanitizer trigger (any lasting C changed) and per-promotion MATCH/functest gates do not apply. The orchestrator owns the lane-tip farm suite.
