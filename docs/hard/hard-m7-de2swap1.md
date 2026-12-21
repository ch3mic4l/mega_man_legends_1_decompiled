# m7-de2swap1: the ten D17 `(SVECTOR *)D_800B51C4` sites become `PLAYER_POS_SVECTOR()` (DE2ACC-Q1 (a))

User ruling DE2ACC-Q1 (a), 2026-12-07 20:4x. m7-de2acc1 added `PLAYER_POS_SVECTOR()` (`include/playerpos.h`); m7-macroproof1 taught
`tools/fakematch.py --check` and the lint baseline the macro expansion swap proof (`docs/hard/hard-m7-macroproof1.md`). This task
makes the swap it trialled in MJS.

## The edit

Two `func_80031BEC` call arguments in each of the five copies (the same two lines st13's copy already has as `PLAYER_POS_SVECTOR()`):

| unit | file | function |
|---|---|---|
| st09 | `src/ovl/st09/text_8010A13C.c` | `Stg_chase_player_timed` |
| st0e | `src/ovl/st0e/text_8010148C.c` | `Stg_chase_player_timed` |
| st14 | `src/ovl/st14/interactive_and_patrol_actors.c` | `Stg_chase_player_timed` |
| st1d | `src/ovl/st1d/patrol_actors.c` | `Stg_chase_player_timed_b` |
| st1d | `src/ovl/st1d/gunner_and_patrol.c` | `Stg_chase_player_timed` |

Every file already included `playerpos.h` (`#include "playerpos.h"`), so no include line changed. No other token of the five bodies
changed; markers stay (the accessor is not a device). The other `(SVECTOR *)D_800B51C4` sites in `src/` were out of scope and stay.

## Baseline

The ten D17 `hand pointer cast outside a registered split accessor: ( SVECTOR * ) D_800B51C4` entries of these functions in
`config/lint_baseline/devicelint.ovl.{st09,st0e,st14,st1d}.yaml` match nothing after the swap and were removed in their own commit.
The three D7 `tail` entries (st09, st0e, st1d `gunner_and_patrol.c`) stay, carried across the swap by the proof.

Results and MJS job IDs: the task report.
