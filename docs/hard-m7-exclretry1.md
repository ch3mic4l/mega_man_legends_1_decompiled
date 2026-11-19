# m7-exclretry1 r1 (lane3): rows today's census pools excluded as branch-changed

BASE `2a79558a4` (the `git merge --no-edit master` commit; `make check` green on it). Pool: the 27 rows of the brief's `## Retry pool`.
The brief also names `docs/hard-m7-framesib4.md` for the row log; no such file exists on BASE, so every row is logged here.

**Branch-change test** (the brief's, run on each file at BASE): `git diff master <b> -- FILE` non-empty and
`git log --no-merges master..<b> -- FILE` listing a commit, for `b` in decomp, lane4, lane6, swfix and farmhits (lane1's branch:
there is no branch named `lane1`; `~/MML1-farmhits` is lane1's worktree). farmhits changes none of the pool's files.

## Exclusions

| Function | File | Exclusion |
|---|---|---|
| main `func_80015DB4` | `src/main/game_800155A4.c` | not-functional: renamed `Game_step_frame`, MATCHING on BASE (plain C, no `NON_MATCHING` block) |
| main `func_8001DA8C` | `src/main/game_80017618.c` | not-functional: FAKEMATCH on BASE (`FAKEMATCH(parked-const, edited body)`) |
| main `func_800137D4` | `src/main/game.c` | branch-changed: lane4 |
| main `func_800177F8`, `func_800177E0` | `src/main/game_80017618.c` | branch-changed: decomp |
| main `func_8005382C`, `func_80049C54` | `src/main/game_800485E4.c` | branch-changed: decomp, lane6 |
| st00 `func_8010F9F4` | `src/ovl/st00/text_8010A9C8.c` | branch-changed: swfix |
| st05 `func_8010B438` | `src/ovl/st05/text_8010AECC.c` | branch-changed: swfix |
| st05 `func_8011B534`, `func_8012A16C`, `func_8012114C` | `src/ovl/st05/text_8011A194.c` | branch-changed: swfix |
| st06 `func_8011A59C`, `func_8011EEBC` | `src/ovl/st06/text_80117290.c` | branch-changed: swfix |
| st0a `func_80111680` | `src/ovl/st0a/text_8010F1F0.c` | branch-changed: swfix |
| st0b `func_8010B118`, `func_8011602C` | `src/ovl/st0b/text_8010A110.c` | branch-changed: swfix |
| st0d `func_8010BB48` | `src/ovl/st0d/text_80104C9C.c` | branch-changed: swfix |
| st13 `func_80103C20` | `src/ovl/st13/text.c` | branch-changed: swfix |
| st14 `func_8010A02C` | `src/ovl/st14/text_80108290.c` | branch-changed: swfix |
| st1d `func_8010965C` | `src/ovl/st1d/text_80105FB0.c` | branch-changed: swfix |

Free after the test (FUNCTIONAL on BASE, file changed by no branch): main `func_80031D5C`, support `func_801D8490`, st02
`func_80100524`, st00 `func_80114170`, st0c `func_801083C4`, st10 `func_801080E8`.

## Rows worked
