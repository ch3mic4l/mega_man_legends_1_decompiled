# m7-fnlstage1 r1: stage FUNCTIONAL hand retries

BASE `d2a164bd1d4dd3f44bc5b6abbb5e5adf6fe99b54`. The build preprocessor census covered the 189 fnltriage2 rows. At BASE 155 were FUNCTIONAL, 32 FAKEMATCH and two MATCHING.

## Source trials

BASE comparisons below use `tools/diff.py FUNC --unit UNIT --nonmatching`. Promoted comparisons use the same command without `--nonmatching` against the normal link. All sizes are bytes.

| Row | Function | Unit | BASE | Trial and result |
|---|---|---|---|---|
| P061 | `Stg_actor_reaction_run` | `st09/ground_objects` | 1 line, score 5 | `PS1_SET_HALF_VIA` on the declared `f380` store. Linked MATCH, 184 B. FAKEMATCH(D7, ps1-split). |
| P092 | `Stg_actor_reaction_run` | `st0e/ruins_actors` | MATCH, 184 B, through the old tail view | Replace the cast tail view with `PS1_SET_HALF_VIA`. Linked MATCH, 184 B. FAKEMATCH(D7, ps1-split). |
| P117 | `Stg_actor_reaction_run` | `st13/objects_and_actors` | 10 lines, score 494, 176 vs 184 B | `PS1_SET_HALF_VIA`. Linked MATCH, 184 B. FAKEMATCH(D7, ps1-split). |
| P127 | `Stg_actor_reaction_run` | `st14/interactive_and_patrol_actors` | 10 lines, score 494, 176 vs 184 B | `PS1_SET_HALF_VIA`. Linked MATCH, 184 B. FAKEMATCH(D7, ps1-split). |
| P143 | `St18_play_four_frame_uv_anim_once` | `st18/takeoff` | 6 lines, score 42, 172 B | Keep the four-word callee buffer and reserve two frame words after it. Linked MATCH, 172 B. FAKEMATCH(frame-pad). |
| P179 | `Stg_actor_reaction_run` | `st1d/gunner_and_patrol` | 10 lines, score 494, 176 vs 184 B | `PS1_SET_HALF_VIA`. Linked MATCH, 184 B. FAKEMATCH(D7, ps1-split). |
| P182 | `Subcity_step_actor_choose_turn` | `st1d/enemy_shots` | 10 lines, score 494, 176 vs 184 B | Same halfword store with the existing `0x480000` distance limit. Linked MATCH, 184 B. FAKEMATCH(D7, ps1-split). |
| P091 | `Stg_title_controller_init` | `st0e/stage_entry_and_cutscene` | MATCH, 252 B | `STG_SET_SCALEZ_COLOUR` also matches in the `--nonmatching` comparison. The 24 stride-8 halfword stores span `0x186..0x23E` and the raw `+0x500` sub-record remains live across two calls. The title controller's containing layout and sub-record need independent proof. Retain FUNCTIONAL. |
| P156 | `St1a_actor_init_with_owner` | `st1a/actor_chaser` | 1 line, score 5, 76 B | An explicit byte-width update, `rec->f08 = (u8)(rec->f08 + 1u)`, still uses `s0` for the `lbu` where the original uses `a0`. `--nonmatching`: 1 line, score 5. Retain FUNCTIONAL. |
| P181 | `Stg_init_object_with_children` | `st1d/gunner_and_patrol` | 1 line, score 5, 404 B | Form the source through `parent->f180[1 + child_index]` with `PS1_COPY_BYTES8_VIEW`. Normal linked comparison: 1 line, score 10, 404 B. The first operand of an `addu` is still different. Retain FUNCTIONAL. |

`StgRec.sub` starts at `0x348`, and `f380` is at `0x380`. The PS1 arm of the existing `PS1_SET_HALF_VIA` keeps the base live across animation and emits the halfword store at `sub + 0x38`. The PC arm assigns the declared `f380` member after reloading `f56`. The fixture asserts both offsets and models the two branches, callback order, and memory before and after the callback. Each variant runs 9,800 synthetic cases and restores the shared RAM window and both hooks.

For P143, the original frame is `0x30` bytes and `Stage_node_pair_read` fills only the four words at `sp+0x10..0x1F`. `Stg_build_object_matrix` in the same source file has actual rotation stores `sw v0,0x20(sp)` and `sw zero,0x24(sp)` in its original frame, covering the entire `sp+0x20..0x27` gap. The fixture still models the four-frame lifetime, UV copy, and release.

## Measurements without source trials

- P008 `Stg_watch_update` (`st00/ruin_objects`, 1,216 B): 105 lines, score 3746. The seven-member family has no concrete admitted rewrite proposed here. Retain FUNCTIONAL.
- P035 belongs to live task `mml-m7-p035fake1-r1`. P010 is a named user exclusion, P012 and P072 are D1 and D2 refusals, and the explicit interactive-object refusal covers P153 and P187. No source trials were run on these rows.
