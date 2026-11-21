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
| `Save_image_seal` | 1,828 | `game_80064060.c` | `master...farmhits` |

The comparisons used `git diff --name-only master...BRANCH` with master
at `f5a53a729`, decomp at `6c13cf231`, lane3 at `af86c7234`, and
farmhits at `b9583efbd`. Decomp's first-parent merge `5e494797b`
changed `game_800203A8.c`. The triple-dot comparison chose
`4efc13eb9` among multiple merge bases and lists the file. The direct
master-to-decomp tip comparison gives identical file contents.
Decomp also has committed changes to `game_80043F34.c` (`396b4b120`)
and `game_800485E4.c` (`93256b1eb`). Farmhits changed
`game_80064060.c` in `8076ed646`.


## m7-retry42mfix r1

Use both `git diff master BRANCH -- FILE` and
`git log --no-merges master..BRANCH -- FILE` for open-branch exclusions.
The six `game_800203A8.c` rows had empty direct diffs against every sampled branch.
The other four rows also qualified. For the three remaining files, every nonempty
tip diff had no branch-only non-merge commit for that file. The commits cited in the
old exclusions had become ancestors of master. This left all ten rows eligible and
zero exclusions. Master was `e6f59d925`, farmhits `f94da4724`, lane3 `af86c7234`,
decomp `2d530adea`, lane6 `1c9b77e4f` and swfix `24625296d`.

| Function | Disposition | Target bytes | Measured device form | By-name score (baseline → device) | Farm job | Best permuter score |
| --- | --- | ---: | --- | ---: | --- | ---: |
| main:func_8002A6E8 | FUNCTIONAL | 1,152 | Park packet lengths 7 and 9 | 3561 → 3432 | nahcvil0 | 26310 |
| main:func_8004441C | FUNCTIONAL | 1,296 | Direct f44/f46 fields and F1 block around the kind-2 counter update | 1300 → 5535 | nb3s4yl1 | 3375 |
| main:func_80029C18 | FUNCTIONAL | 1,344 | Initialized SVECTORs, unsigned shifts and parked packet length | 19571 → 18325 | nbq2vlej | 35815 |
| main:func_80052B04 | FUNCTIONAL | 1,620 | Early scratchpad current-Y pointer across calls | 1116 → 1812 | ncdmkego | 1030 |
| main:func_80020BB4 | FUNCTIONAL | 1,700 | Park tile-origin subtraction constant | 1787 → 3526 | nczv6o4k | 3195 |
| main:func_80021B14 | FUNCTIONAL | 1,740 | Specialize Tile_faces for the non-subdivision entry and park the tag shift | 39153 → 38610 | ndmghfym | 39545 |
| main:func_8002C0C4 | FUNCTIONAL | 1,744 | Park triangle and quad packet lengths | 7960 → 8207 | nea5mkrw | 25445 |
| main:func_8002B644 | FUNCTIONAL | 1,796 | Park triangle and quad packet lengths | 9390 → 9600 | nexq9bg7 | 31990 |
| main:func_8004B6AC | FUNCTIONAL | 1,820 | Early scratchpad current-Y pointer across calls in the movement path | 5268 → 6420 | nfnr4b3e | 4130 |
| main:Save_image_seal | FUNCTIONAL | 1,828 | Park the odd checksum footer mask | 210 → 845 | ngazuc3w | 180 |

All ten device seeds compiled and ran on the farm in size order, one scheduler-placed
8-core search at a time. Each reached the 1,020-second search budget (worker exit 124,
with best result returned). The local collector batch, j1485, exited 0. The by-name scores
compare isolated compiler output. The farm scores use the permuter's own scoring scale.
Every farm result had a nonzero score, so there was no exact candidate for an address-resolved
link comparison. The closest farm result was `Save_image_seal` at 180. The ten functions stay
FUNCTIONAL (16,040 B), with 0 MATCHING and 0 FAKEMATCH promotions.

The first `func_80021B14` seed still referenced the sub flag after specialization and failed
to compile. The corrected seed compiled, scored 38610 by name and was used in the farm run.
