# m7-stageasm39: FUNCTIONAL retries in st06, st0e and st19

Base: `abd5bb08d` (merge of master into lane4, above unreviewed stageasm37).
All 73 guarded C bodies were inventoried, searched across every `docs/hard*.md`, checked against `tools/dupes.py --list`, and freshly measured with `diff.py --nonmatching`.
Five typed-field/subrecord conversions are MATCHING; every other guard and existing passing test is retained.

## Figure convention

Start is the fresh whole-unit `--nonmatching` figure. Such a figure includes any old device and may include one relocated local jump after preceding guarded bodies change size; **zero is not a promotion verdict**.
End is the best tested plain candidate where one was tried, otherwise the unchanged guarded C benchmark. Production form is explicit.
Bytes are candidate / expected symbol bytes. Device-free probe figures do not imply the guarded production body was rewritten.
The five store-width candidates started from their historical 1-line independent-store form, reconfirmed here (their raw guarded figures were 0, or 2 for C0F4).

## Results and remaining eligible ranking

| Function | Start lines | End lines | Production form | Candidate / expected B | Difference / result |
|---|---:|---:|---|---:|---|
| `st06 func_80114DC4` | 0 | 0 | MATCHING | 288 / 288 | Three saved-position reads now use the typed saved-record pointer; narrow countdown is required (wide: 7 lines, 280 B). |
| `st06 func_8010C0F4` | 1 | 1 | FUNCTIONAL (unchanged) | 280 / 280 | Independent field stores leave one word-versus-halfword store at +0x15C. Overlapping-store guarded body retained; never promote that device. |
| `st06 func_8010DD70` | 1 | 1 | FUNCTIONAL (unchanged) | 280 / 280 | Independent field stores leave one word-versus-halfword store at +0x15C. Overlapping-store guarded body retained; never promote that device. |
| `st06 func_8010E234` | 1 | 1 | FUNCTIONAL (unchanged) | 280 / 280 | Independent field stores leave one word-versus-halfword store at +0x15C. Overlapping-store guarded body retained; never promote that device. |
| `st06 func_80112C9C` | 1 | 1 | FUNCTIONAL (unchanged) | 284 / 284 | Independent field stores leave one word-versus-halfword store at +0x15C. Overlapping-store guarded body retained; never promote that device. |
| `st06 func_80112F34` | 1 | 1 | FUNCTIONAL (unchanged) | 280 / 280 | Independent field stores leave one word-versus-halfword store at +0x15C. Overlapping-store guarded body retained; never promote that device. |
| `st0e func_80107C94` | 1 | 0 | MATCHING | 332 / 332 | Typed marker block accesses enable byte and hit word; pointer serves both fields. |
| `st0e func_801080AC` | 1 | 0 | MATCHING | 256 / 256 | Named marker flag; plain word spin and removed optional angle cast. |
| `st19 St19_track_target_and_turn` | 1 | 0 | MATCHING | 260 / 260 | Named high bytes; typed saved-position pointer formed after lookup. Halfword turn is required (wide: 3 lines, 256 B). |
| `st19 St19_run_scene_script` | 1 | 1 | FUNCTIONAL (unchanged) | 148 / 148 | One call delay slot: record argument move versus nop. |
| `st19 func_80113048` | 1 | 1 | FUNCTIONAL (unchanged) | 236 / 236 | Guarded body retains a single-use early +0x4E0 pointer; no promotion. |
| `st06 St06_step_flyer_launch_child` | 0 | 3 | FUNCTIONAL (unchanged) | 516 / 516 | Typed halfword flags/child/count/timer view matches only with an early counter preload; ordinary += has 3 scheduling lines. Guard retained. Farm input used byte flags (8 lines), before the halfword refinement. |
| `st06 func_80119B78` | 3 | 3 | FUNCTIONAL (unchanged) | 276 / 276 | Link-word store moves past record initialization; K&R narrow arguments remain. Not reached beyond measurement. |
| `st0e St0e_start_child_move_substate_3` | 3 | 0 | MATCHING | 196 / 196 | Typed motion block accesses active/kind/timer; plain word descriptor index. |
| `st06 func_801067CC` | 5 | 5 | FUNCTIONAL (unchanged) | 180 / 176 | Extra instruction and saved-position address scheduling around helper calls. |
| `st06 func_80120968` | 9 | 9 | FUNCTIONAL (unchanged) | 164 / 164 | Constant and kind-byte register allocation around the mode branches. |
| `st19 func_80111458` | 10 | 10 | FUNCTIONAL (unchanged) | 256 / 268 | Counter load/test scheduling; three fewer instructions. |
| `st06 func_80114988` | 0 | 11 | FUNCTIONAL (unchanged) | 352 / 352 | Removing the forbidden private pad leaves frame/register differences; production guard retained. |
| `st19 St19_step_actor_clip_06_script_cues` | 12 | 12 | FUNCTIONAL (unchanged) | 120 / 132 | Saved +0x4E0 pointer and helper argument scheduling; three fewer instructions. |
| `st06 func_80104344` | 13 | 13 | FUNCTIONAL (unchanged) | 176 / 176 | Constants and caller argument registers around record initialization. |
| `st06 func_80105234` | 14 | 14 | FUNCTIONAL (unchanged) | 180 / 180 | Constants and caller argument registers around record initialization. |
| `st06 func_80105D20` | 0 | 16 | FUNCTIONAL (unchanged) | 2296 / 2296 | Removing the forbidden private pad leaves frame/register differences; production guard retained. |
| `st19 func_801046A0` | 16 | 16 | FUNCTIONAL (unchanged) | 692 / 692 | Field-interior byte access and store ordering remain disallowed in guarded C; not retried. |
| `st0e func_80102104` | 17 | 17 | FUNCTIONAL (unchanged) | 216 / 208 | Zero argument and constant scheduling; two extra instructions. |
| `st0e func_80104F10` | 20 | 20 | FUNCTIONAL (unchanged) | 400 / 400 | Constant materialization and position-word argument register allocation. |
| `st19 func_80111B1C` | 23 | 23 | FUNCTIONAL (unchanged) | 236 / 236 | Stack-index and output-byte register allocation. |
| `st19 func_80106238` | 26 | 26 | FUNCTIONAL (unchanged) | 612 / 616 | Selector-byte and call argument register allocation. |
| `st19 St19_fire_muzzle` | 28 | 28 | FUNCTIONAL (unchanged) | 544 / 540 | Player address hoisting and helper/branch register allocation. |
| `st19 func_80114E60` | 29 | 29 | FUNCTIONAL (unchanged) | 344 / 356 | Saved +0x4E0 address and call argument scheduling; smaller frame/body. |
| `st19 func_8010720C` | 31 | 31 | FUNCTIONAL (unchanged) | 412 / 440 | Saved-register/frame allocation and call sequencing. |
| `st0e func_8010E8A0` | 33 | 33 | FUNCTIONAL (unchanged) | 376 / 372 | Signed selector register and branch/call scheduling. |
| `st0e func_801081AC` | 34 | 34 | FUNCTIONAL (unchanged) | 276 / 300 | Flag toggle, saved address and turn/branch code differ. |
| `st06 func_80103438` | 47 | 47 | FUNCTIONAL (unchanged) | 708 / 728 | Player byte-store addressing and state-machine register allocation. |
| `st06 func_8011EEBC` | 65 | 65 | FUNCTIONAL (unchanged) | 740 / 760 | Saved-register allocation and control flow in the event handler. |
| `st19 func_8010FCD4` | 72 | 72 | FUNCTIONAL (unchanged) | 384 / 436 | Saved-register pressure and effect call/control flow. |
| `st19 func_80104124` | 140 | 140 | FUNCTIONAL (unchanged) | 888 / 912 | Record/subrecord saved-register allocation and branch structure. |

## Skipped families and explicit exclusions

Foreign overlay membership is treated conservatively: any family member outside st06/st0e/st19 excludes the target, including a member that has already become C. This avoids changes in another active lane's family. The complete foreign-family lines are listed below; all skipped guarded bodies remain unchanged. The two prior 180-byte retries have no new distinct idea and were not retried. The prohibited st14 pair and 248-byte frame family were never touched.

| Function | Fresh guarded lines | Bytes / expected | Reason and family |
|---|---:|---:|---|
| `st06 Stg_actor_shadow_step` | 92 | 684 / 644 | st05; st0a; st0c; st10; st11 |
| `st06 func_80108F6C` | 4 | 388 / 388 | st05; st0a; st0c; st10; st11 |
| `st06 St06_table_cue_actor_update` | 11 | 108 / 116 | st0b; st17 |
| `st06 func_80119EFC` | 0 | 536 / 536 | st05; st08 |
| `st06 func_8011C0CC` | 20 | 224 / 224 | st0b; st10; st17 |
| `st06 func_8011CA58` | 66 | 300 / 396 | st05; st08 |
| `st06 func_8011CEB4` | 21 | 304 / 308 | st05; st08 |
| `st06 func_8011DEA8` | 0 | 244 / 244 | shl_05; st00; st05; st09; st0a; st0b; st13; st14 |
| `st06 func_8011FC94` | 30 | 420 / 424 | st03; st05; st08; st0c; st12; st1b |
| `st0e Stg_obj_init_child` | 7 | 308 / 308 | st13; st14 |
| `st0e func_80100BAC` | 0 | 252 / 252 | st14 |
| `st0e func_801019DC` | 0 | 352 / 352 | st00; st09; st13; st14; st1a; st1d |
| `st0e Stg_actor_variant_init` | 10 | 408 / 408 | st09; st13; st14; st1d |
| `st0e func_80103710` | 6 | 268 / 268 | st09; st14; st1d |
| `st0e Stg_actor_reaction_begin` | 1 | 180 / 180 | st09; st13; st14; st1d |
| `st0e Stg_start_hit_knockback` | 1 | 220 / 220 | st09; st13 |
| `st0e func_8010645C` | 1 | 268 / 268 | st09; st13 |
| `st0e Stg_leaper_turn_back_step` | 5 | 168 / 168 | st09; st13 |
| `st0e Stg_hoverer_chase_player` | 76 | 728 / 772 | st03; st05; st14; st1a |
| `st0e func_8010918C` | 129 | 1228 / 1216 | st00; st09; st13; st14; st1a; st1d |
| `st0e func_8010A2A4` | 17 | 820 / 820 | st13; st14 |
| `st0e Stg_init_and_set_tile_node` | 1 | 224 / 224 | st13; st14 |
| `st0e Stg_hit_switch_press` | 2 | 208 / 208 | st13; st14 |
| `st0e Stg_scene_flag_wait_and_shrink` | 15 | 628 / 628 | st13; st14 |
| `st0e Stg_row_spawn_walk` | 100 | 688 / 700 | st13; st14 |
| `st0e func_8010D448` | 185 | 860 / 932 | st09; st13; st14; st1a |
| `st0e func_8010D9F8` | 72 | 540 / 520 | st0b |
| `st0e func_8010DC00` | 74 | 540 / 520 | st0b |
| `st0e func_8010DF54` | 177 | 888 / 864 | st14; st1a |
| `st0e func_8010E2D4` | 64 | 264 / 248 | st14; st1a |
| `st0e func_8010E424` | 124 | 740 / 920 | st09; st11; st14 |
| `st19 func_80101B4C` | 0 | 364 / 364 | st03; st04; st05; st08; st0a; st0b; st0c; st0d; st0f; st10; st11; st12; st13; st1a; st1b; st1c |
| `st19 func_80109A38` | 31 | 224 / 224 | st0b; st10; st17 |
| `st19 func_8010A924` | 172 | 688 / 668 | st0a; st0b; st17 |
| `st19 func_8010ABC0` | 175 | 712 / 764 | st0a; st0b; st17 |
| `st19 func_8010B64C` | 44 | 436 / 424 | st03; st05; st08; st0c; st12; st1b |
| `st19 St19_step_actor_clip_01_slide_z` | 1 | 180 / 180 | explicit skip |

## Equivalence evidence

The new fixtures model raw offsets and arithmetic independently of the production expressions, compare complete records, and preserve all hooks and RAM windows. They verify ordered callee observations and late reads by mutating fields inside callbacks.

- st06 `func_80114DC4`: 31,220 checks; negative/positive signed-byte gates, counter 0/1/wrap, signed fixed-point velocity and halfword wrapping. Real occupancy helper runs for counters 0..61 (the helper's existing signed shift excludes bit 31). Mutant zero-test changed to one-test: 84 failures.
- st19 `func_80104548`: 76,032 checks; all 256 flag bytes, signed/truncated turn boundaries, target states 4/5/6 and full copy/callee ordering. Mask F7 changed to FB: 768 failures.
- st0e `func_801080AC`: 268,800 checks; all flag bytes, angle/velocity boundaries and late heading reads. Clear-byte mutant: 79,872 failures.
- st0e `func_80105228`: 196,608 checks; all descriptor indices, representative descriptor bytes, signed active gates and mode branches. Timer mutant: 65,536 failures.
- st0e `func_80107C94`: 129,024 checks; all flag bytes, heading boundaries, matrix and registration ordering, and callee-mutated late heading. Final hit-word clear changed to one: 9,216 failures.

## Permuter searches

Each submitted NFS search runs 30 minutes on four cores. The first six are recorded as servbot job `j395`: C0F4 `w6gwwl27`, DD70 `w6gyi58i`, E234 `w6h0s6bi`, 12C9C `w6h2hqru`, 12F34 `w6h3t5zz`, st19 10630 `w6h58ful`.
The typed st06 17BF0 search is job `j396`, farm `w6td5c96`; an initial setup exited before submission because its new typedef was omitted, then preparation was corrected. That submitted input used byte flags; the later halfword refinement is separately measured above and was not sent to a second farm run.
Search output is evidence only: a zero-score result containing a padding local, early single-use address, overlapping store or incompatible callee prototype is rejected.

Final farm search outcomes and candidate review are recorded in `.team/m7-stageasm39-r1-report.md` after collection; no search result is adopted automatically.
