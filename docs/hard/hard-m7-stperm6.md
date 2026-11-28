# m7-stperm6 r1: stage wider-miss farm eligibility

BASE: `0897a87cc151bc6ab85549e242207e3b45b062d4` (Step 0 `git merge --no-edit master`: already up to date).
Worktree `/home/chris/MML1-lane3`, branch `lane3`. No game source edited, no promotion (0 B).

## Measured pool and authorized exclusions

Fresh linked `tools/diff.py FUNC --unit UNIT --nonmatching` figures at BASE:

| Row / function | Bytes | BASE linked figure | Prior farm best | Outcome / new class |
| --- | ---: | --- | --- | --- |
| P045 st06 `St06_step_intro` | 728 | 47 differing lines, 708 vs 728 B, score 950 | `sntc4s2v`, score 680; best lines not recorded | FUNCTIONAL, C; excluded under brief Do 2: same-body farm run since 2026-11-19 |
| P151 st19 `St19_sparks_step_draw` | 436 | 72 differing lines, 384 vs 436 B, score 4021 | `smx8y9gn`, score 2910; best lines not recorded | FUNCTIONAL, C; excluded under brief Do 2: same-body farm run since 2026-11-19 |

Prior evidence: `docs/hard/hard-m7-ovlretry2.md:3,14-20,64,111`: dated 2026-11-22, 25-minute searches,
`--where any`, deadline 1800 s, four cores for these wider misses. Those are historical results, not new runs.
No new farm jobs were submitted: every pool row meets the brief's explicit same-body exclusion.

Body verification: extract the balanced function definitions at ovlretry2 BASE `4de8a0433f` and this BASE,
tokenize with `\w+|[^\s]`, compare token positions. Both have identical token counts and differ only by
consistent callee identifier substitutions. st06 substitutions: `func_8010338C` -> `St06_setup_intro_scene_cues`,
`func_8001EAE8` -> `Scene_spawn_record`, `func_8001D878` -> `Cd_is_reading`, `func_8005D7C0` -> `Hud_rows_clear`,
`func_8001DE84` -> `Scene_check_skip_request`, `func_80017C30` -> `Fade_start_task`,
`func_801033F8` -> `Stg_run_row_handler`, `func_8001EC0C` -> `Camera_step_scene_script`,
`func_8001F070` -> `Scene_step_script_record`, `func_80039820` -> `Camera_reset_to_player`,
`func_8001E3F0` -> `Scene_add_fade_step`. st19: `func_8002D464` -> `Effect_take_sprite_primitive`.
No body expression, statement, local, field or constant changed. This is same-body evidence modulo landed names,
not an assertion that the entire translation unit or compiler context is unchanged.

Initial sandboxed measurements failed (maspsx received no assembly); reruns outside the sandbox returned the
linked nonmatch figures above (diff exit 1 means nonmatch). BASE make check passed, all 251 files byte-identical.
Live-claim read: `servbot ls` plus `docs/claims.md`: no other live task covers either target file; the parked
mml-m7-stperm1-r1 row claims different st06 code. Own LIVE claim committed separately before this log.

## Carried

Both code-generation misses remain unresolved; the exclusions do not close their semantic or promotion blockers.
st06 still has hand word accesses over record halfwords; st19 still has hand halfword/word reads and stack-residue
handling. Any future hit must pass the refused-form checklist and use the ruled split treatment where required.
For st06, `docs/hard/hard-m7-swpromo1.md:29` additionally records a distinct direct-player 18-line candidate
(2026-11-25) whose farm job `whx6gl8u` reached score 260 through a refused new_var device, not a legal hit.
No measured form from those prior tasks was applied. fnltriage2 stays unchanged; carry P045 C/47 and P151 C/72.
