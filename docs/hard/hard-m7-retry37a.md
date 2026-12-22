# m7-retry37a codegen retries

Range base `63f7e6bde2de5634ef25f016ca90e419bf60a8b9` (farmhits). The pool was the 20 smallest
eligible `refused-allowed-class-not-bi` rows from `functriage3.tsv`, screened against the open
branches at task time. These searches covered 7,912 target bytes. Each body stayed FUNCTIONAL
with its fixture. The four shortlist functions were already FAKEMATCH at the base.

## Measured farm searches

The first job used eight cores for 180 s. The other 19 used eight cores for 240 s each, one at a time.
Scores are from the permuter’s isolated object comparison. A seed score is the best measured score
when a search produces no candidate.

| Unit | Function | File | Bytes | Trial form | Farm job | Result (seed → best score) |
| --- | --- | --- | ---: | --- | --- | ---: |
| main | `func_80045FE4` | `src/main/stage_fx.c` | 36 | Reload block around the signed result | `me2bitor`, `mjy597y0` | 160 → 5, follow-up 5 → 5 |
| st16 | `func_80100A7C` | `src/ovl/st16/flight_scene_cues.c` | 168 | D7 early player flags field | `me6oelkn` | 110 → 60 |
| main | `func_80042094` | `src/main/actor_actions.c` | 192 | frame-pad two words for 0x28 target frame | `mefu80ao` | 780 → 215 |
| st15 | `func_801003A0` | `src/ovl/st15/epilogue.c` | 256 | D7 early f34 field with typed word read preserved | `mel930ty` | 1320 → 665 |
| st01 | `Stg_entry_setup` | `src/ovl/st01/title_screen.c` | 340 | carry-temp table value across scratchpad 0x4C and 0x48 stores | `meqtshc1` | 250 → 250 (tied seed) |
| st02 | `Stg_entry_setup` | `src/ovl/st02/opening_flight_scene.c` | 340 | carry-temp table value across scratchpad 0x4C and 0x48 stores | `mew84yk6` | 250 → 250 (no output) |
| st07 | `Stg_entry_setup` | `src/ovl/st07/attract_demo.c` | 348 | carry-temp table value across scratchpad 0x4C and 0x48 stores | `mf1lx2m0` | 250 → 250 (tied seed) |
| st02 | `func_8010348C` | `src/ovl/st02/opening_flight_scene.c` | 360 | addr-across-call early addresses for the elapsed counters | `mf6zvbtk` | 5765 → 3085 |
| st0a | `Stg_entry_setup` | `src/ovl/st0a/woods_scenes_and_hopper.c` | 360 | carry-temp table value across scratchpad 0x4C and 0x48 stores | `mfcq67q5` | 240 → 60 |
| st1d | `func_80102864` | `src/ovl/st1d/stage_entry_and_path_actor.c` | 400 | carry-temp next substate across flag store | `mfi5c0eh`, `ml10k1hy` | 1020 → 20, follow-up 20 → 0 (isolated, FUNCTIONAL) |
| st12 | `func_80106F28` | `src/ovl/st12/walker_route_actor.c` | 424 | frame-pad two words while retaining narrow heading locals | `mfo1d26p` | 1175 → 580 |
| st1b | `func_8010A380` | `src/ovl/st1b/route_actor.c` | 424 | frame-pad two words while retaining narrow heading locals | `mfti2ocf` | 1175 → 580 |
| st19 | `func_8010720C` | `src/ovl/st19/near_actors_and_gun_foes.c` | 440 | D7 early countdown field address for post-call decrement | `mfz594mr` | 375 → 45 |
| st0a | `func_8010B548` | `src/ovl/st0a/woods_boss.c` | 456 | frame-pad two words with the starting D7 pointer | `mg4p3deh` | 235 → 130 |
| st0c | `func_801084C8` | `src/ovl/st0c/turning_and_leashed_actors.c` | 456 | frame-pad two words with the starting D7 pointer | `mgaezip1` | 235 → 130 |
| st10 | `func_801081EC` | `src/ovl/st10/npcs_and_shooters.c` | 456 | frame-pad two words with the starting D7 pointer | `mgfzyllv` | 235 → 140 |
| st1d | `func_80102B54` | `src/ovl/st1d/stage_entry_and_path_actor.c` | 520 | carry-temp next state across case 2 flag store | `mglm5xs8` | 535 → 535 (no output) |
| shl_06 | `func_800D8854` | `src/ovl/shl_06/spread_shot.c` | 536 | existing same-file sibling frame locals | `mgr4cpmf` | 370 → 310 |
| main | `func_80033F04` | `src/main/actor_anim.c` | 696 | frame-pad two words before matrix calculation | `mgwk267t` | 4560 → 4205 |
| main | `func_80063C30` | `src/main/request_screen_fx.c` | 704 | frame-pad two words before request reads | `mh22n3tr` | 890 → 700 |

## Near-misses

The saved best outputs were recompiled against their original search targets. All five reproduced their
recorded scores.

- main, job `me2bitor` (5). The candidate retains the empty reload block, changes the result local
  to unsigned, adds an empty constant branch and returns through a `long long` temporary. The sole
  instruction difference is in the return delay slot, where the candidate moves zero into `v1`
  and the target copies `v0` into `v1`. The changed body needs a plain C expression for that
  register behavior to qualify for MATCHING.
- st1d, job `mfi5c0eh` (20). The candidate adds an alias for the record base used by the linked-record
  selection and moves the +0x426 doubling ahead of the fallback arm's substate/flag stores. The sole
  instruction-order difference is in that arm. The target stores +0x0B before +0x0C, and the candidate
  stores +0x0C before +0x0B. The seed's carry temp and the inherited cast halfword reads and writes
  need ruling-compliant forms for any promotion.
- st19, job `mfz594mr` (45). The candidate saves the masked table index in a `char` for the eight-byte
  copy. Its saved `s2` base is the countdown at +0x35E, while the target holds +0x2E8 and accesses
  the countdown at +0x76 from there. The unaligned table copy also differs in relocation spelling
  (`D_80117B86` plus addends versus separate target labels).
- st0a, job `mfcq67q5` (60). The candidate replaces the carried table value with an early entry
  pointer, loaded after the scratchpad +0x4C and +0x48 stores. That is the F354 scheduling device.
  The isolated score comes from the stage-table loads using absolute immediates where the target
  has relocations, plus `D_800B51B0+0x44E` versus `D_800B55FE` for the player flag store.
- st16, job `me6oelkn` (60). The candidate retains the early player flag pointer and introduces a
  temporary for the first child flag value, then reuses it for the second child's clear mask.
  The first and third child pointers still use `v1` instead of `a1`. The first child's flag value
  comes through `a0` and `v0` where the target uses `v1`.

## Longer follow-ups

Both jobs started from the saved best output, used eight cores and ran sequentially with a
1,800 s cap each. Main job `mjy597y0` exhausted the cap (worker exit 124) with no improvement
over 5. St1d job `ml10k1hy` found a zero in 3 s (worker exit 0). Both collectors exited 0.

The st1d zero reorders the fallback stores to +0x0B then +0x0C and takes an early address
of +0x0B in the linked-record arm. The candidate still reads and writes +0x426 and clears
+0x430 through halfword casts into declared byte arrays. Those accesses rule out both
promotion tiers. The candidate also changes the historical FUNCTIONAL body, which rules out
a FAKEMATCH marker for this version. The isolated recompilation reproduced 0. A scratch
trial with direct +0x0B field access, signed-field doubling at +0x44 and explicit byte
accesses at +0x426 and +0x430 scored 3,274. Promotion needs an evidenced layout for the two
halfwords and a compliant body that builds byte-identically.
