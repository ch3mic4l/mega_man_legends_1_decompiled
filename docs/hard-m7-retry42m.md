# m7-retry42m r1 main retry pool

All ten functions (16,040 B) were FUNCTIONAL at lane4 base
`1ef7b3bad726366b34b4e990c644a1b79bdce7e1`, as classified by
`tools/progress.py`. The brief permits excluding rows whose files appear
in the named open-branch comparisons. Every row met that condition, so
there were zero measured forms, farm permuter jobs or tier changes.

| Function | Target bytes | Source file under `src/main/` | Exclusion evidence |
| --- | ---: | --- | --- |
| `func_8002A6E8` | 1,152 | `game_800203A8.c` | `master...decomp`, also `master...lane3` |
| `func_8004441C` | 1,296 | `game_80043F34.c` | `master...decomp` |
| `func_80029C18` | 1,344 | `game_800203A8.c` | `master...decomp`, also `master...lane3` |
| `func_80052B04` | 1,620 | `game_800485E4.c` | `master...decomp`, also `master...lane3` |
| `func_80020BB4` | 1,700 | `game_800203A8.c` | `master...decomp`, also `master...lane3` |
| `func_80021B14` | 1,740 | `game_800203A8.c` | `master...decomp`, also `master...lane3` |
| `func_8002C0C4` | 1,744 | `game_800203A8.c` | `master...decomp`, also `master...lane3` |
| `func_8002B644` | 1,796 | `game_800203A8.c` | `master...decomp`, also `master...lane3` |
| `func_8004B6AC` | 1,820 | `game_800485E4.c` | `master...decomp`, also `master...lane3` |
| `func_80065384` | 1,828 | `game_80064060.c` | `master...farmhits` |

The comparisons used `git diff --name-only master...BRANCH` with master
at `f5a53a729`, decomp at `6c13cf231`, lane3 at `af86c7234`, and
farmhits at `b9583efbd`. Decomp's first-parent merge `5e494797b`
changed `game_800203A8.c`. The triple-dot comparison chose
`4efc13eb9` among multiple merge bases and lists the file. The direct
master-to-decomp tip comparison gives identical file contents.
Decomp also has committed changes to `game_80043F34.c` (`396b4b120`)
and `game_800485E4.c` (`93256b1eb`). Farmhits changed
`game_80064060.c` in `8076ed646`.
