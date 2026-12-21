# m7-farmhits6 (r1): the farm's remaining HIT0 rows to honest C, then main FUNCTIONALs through the farm permuter

(Continues `docs/hard.md`; the earlier rows are in `docs/hard/hard-m7-farmhits5.md`.)

## The farm submission rule
`.team/swarm-next/permfarm.sh` (local, not in the repo) submitted its permuter jobs with `farm run -d ... -n mml-perm bash permjob.sh` and no
placement option, so since the farm node `chris-box` (no `mml/` toolchain folder on its disk) joined, a job could land there and exit 127
(m7-farmnode r2, finding at `c_start`). It now submits with `--where nfs`, as `tools/permute_farm.py` does. Evidence: with `--where nfs` the
farm refuses a job pinned to `chris-box` (`farm: machine 'chris-box' does not run your jobs with --where nfs`); eight small jobs in the shape
of `c_start` (from the toolchain folder, same options) all ran on `big-box`; without the option a job pinned to `chris-box` is accepted
(it was cancelled unrun). The fake `farm` of `.team/swarm-next/tests/` knows the option and `test_permfarm_cluster.py` asserts that every
`permjob.sh` submission carries `nfs`.

## The HIT0 rows still `INCLUDE_ASM` on master and the swarm tip, no queued patch
21 rows. Seven were logged before (farmhits5: `func_80100FC4`, `func_801041A4`, `func_80107B48`, `func_80101604`, `func_80102DD8`, `func_80107D40`;
`docs/hard/hard-m7-farmhits5.md`; `func_8010974C` is in `docs/hard-ptrorder.md`). The other 14 are below: six are now MATCHING (see `git log`),
eight stay `INCLUDE_ASM`: seven because the farm's hit matches only with a scheduling device and the honest form is a few lines off (the swarm's
near-miss line count in brackets), `st0e:func_80102104` for a declaration ruling (its honest form matches).

| function | result |
|---|---|
| `st05:St05_step_message_38_exit_to_stage8` (8) | **stays ASM**. The hit wraps case 2's whole body in `if (D_80098A58) { A } else { A }` with identical arms. |
| `st03:func_80101B70` (11) | **stays ASM**. The hit reads `timer` unset in `case 1` (`if (timer) { timer = &D_800C1B72; } else { timer = &D_800C1B72; }`) and jumps to a label inside case 2. |
| `st0a:Stg_actor_shadow_step` (5) | **stays ASM**. The hit wraps one `pos` store in `do { ... } while (0)` and duplicates a block as `if (flags) { A } else { A }`. |
| `st06:func_801067CC` (6; 5 lines and +4 B measured in the tree) | **stays ASM**. The permuter form is identical to the near-miss text except for the callee's prototype: `volatile long long Camera_init_scene_motion(s32, s32, s32)` (the tree's, true for every caller, is `void`). The loop's `move a0,s1` / `addiu s1,s1,0x14` placement is what it buys. |
| `st18:Stg_step_rising_type_0E_effect` (12; 14 lines measured) | **stays ASM**. The hit stores the identity matrix's first word through `sp10[new_var2 = 0] = 0x1000;` (a dead assignment in the index) after the other seven. Plain forms: a named `one = 0x1000` is 16 lines and +8 B, moving the `rsin` push after the matrix is 27 lines. |
| `st08:St08_step_trial_exit_request` (11) | **stays ASM**. The hit adds `D_800C356C++; D_800C356C--;` after the `+= 1` in case 2. A `u32`/`s32` state or no `state` local is the same 11 lines (a0 / v1 register choice for the switch value). |
| `st0e:func_80102104` (6) | **stays ASM**, though the honest form matches (the `f08 = 1` store before `f15E = 0x4210`, no device; it was converted, then backed out). It ends with a call to `func_801021D4(obj)`, one argument, a handler the table `D_801102E0` calls as `(StgRec *, s32, s32)` and that is defined right after it. The call needs a declaration for the PC build (`-Werror=implicit-function-declaration`). A full three-parameter prototype forces `obj, x, y` at the call (different bytes: the original sets only `a0`); `void func_801021D4();` is what the original had but `extentlint` rule 1 rejects it; narrowing the definition to `(StgRec *)` makes `tablecheck` report a mismatch against the table; a cast to a one-argument pointer type fails `-Wcast-function-type`. Ruling wanted: accept an empty-paren forward declaration for a handler the original called with fewer arguments than its table type (`void func_801021D4();` has precedent in `st0b/stage_start_step.c`)? |
| `st00:StgFx_step_particle_emitter` (10) | **stays ASM**. The hit adds an empty `do { } while (0)`, a `void 0` and two pointer temporaries. |

## Converted
| function | the honest form |
|---|---|
| `st08:func_8010876C` | the `f10` store before the `0x350` store (near-miss: after it). |
| `st0d:Stg_step_boat_shop_opening` | `pl->savedPos.z = -0x4AA;` after `pl->f09 = 1;`; formlint's plain casts and the `bd` width applied. |
| `st1c:func_801034C8` | `f0C` read into a local before the `f40` select (the hit's `new_var`, a used local, not an unset read). |
| `st00:St00_step_colour_fade_out` | the three shifted parts of the `f40` word as three named locals (the hit assigned one inside the expression). |
| `st06:St06_step_jitter_at_lead_actor` | the `f24` copy before the `f0F` toggle (the hit's `new_var` alias of `arg0` is not needed). |
| `st17:func_80114250` | `tile->b0 = tile->g0 = tile->r0 = lvl;` (`setRGB0(tile, lvl, lvl, lvl)` is 12 differing lines). A chained assignment is a plain C form, not on the device list; flagged for the reviewer. |

## Main FUNCTIONALs through the farm permuter (`tools/permute_farm.py --where nfs`)
The feeder has no main rows (`FUNCTIONAL` blocks are not its input), so the functions were measured with `fnmeasure.py` (228 main FUNCTIONALs) and the
ones no `docs/hard*.md` file mentions and `docs/claims.md` does not claim were taken smallest gap first. Almost every function with a gap under
300 is already in `docs/hard/hard-m7-farmperm4.md`, `docs/hard/hard-m7-swfix21.md` / `swfix22` or lane 6's / lane 4's rows, so those were not repeated.
Runs: 20 minutes on 8 cores (the first pair) and 15 minutes (the second), each from the tree's FUNCTIONAL form, all on `big-box`.

| function | size, lines, score before | best after | result |
|---|---|---|---|
| `Actor_texture_select_cells` | 204 B, 30 lines, 1108 | 235 | **stays FUNCTIONAL**. The best form calls the two blocks in the opposite order and writes `new_var = arg % 6` inside the expression (a scheduling alias; the call order changes what the callee sees first, so it is not the same function even if the bytes were right). The original keeps the `% 6` remainder and the multiply-high word in `a2`/`a3` across the call, which no honest C does. |
| `func_8002D320` | 228 B, 44 lines, 2025 | 790 | **stays FUNCTIONAL**: no form near a hit in 145,000 iterations. |
| `func_8001F3C8` | 440 B, 51 lines, 2005 | 705 | **stays FUNCTIONAL**. The best form needs an alias `new_var = p` used for one load and a zero local (`snd = 0`) reused as the compared constant and the stored `0`; the `skip` local split into an inline test. Both are scheduling devices. |
| `func_8001E968` | 384 B, 49 lines, 2293 | 1770 | **stays FUNCTIONAL**: no form near a hit. |
