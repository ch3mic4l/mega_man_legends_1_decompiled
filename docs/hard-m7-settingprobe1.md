# m7-settingprobe1 r1: would a compiler setting match the six "setting" rows? (measurement only)

Lane 3, 2026-11-19. Six FUNCTIONAL functions were triaged `setting` (their allowed C differs from the asm only in a way a compiler
setting might explain). Changing a unit's settings is gate D1 (`docs/compiler.md`, "Current settings"), so this page measures and
changes nothing: no edit to `config/compilers.yaml`, `configure.py` or any C file.

## Method
Each function's FUNCTIONAL body as it stands in the tree, compiled in scratch with `-DNON_MATCHING` through the unit's own pipeline
(`gprobe.compile_c` with the file's `configure.unit_compiler` settings, one key changed) and diffed against the expected object with
`tools/diff.py`'s `diff_function` (lines = asm-differ's differing lines, score = its score; jal/`%hi`/`%lo` lines that only differ by
placement count as lines too). Variants per function (49, one of which cc1 refuses):
- `-G` 0, 4, 8, 16, 32, 64; `-O1`, `-O3`; `-O2` plus each of 20 single flags (`-fno-schedule-insns`, `-fno-schedule-insns2`,
  `-fno-expensive-optimizations`, `-fno-gcse`, `-fno-strength-reduce`, `-fno-cse-follow-jumps`, `-fno-rerun-cse-after-loop`,
  `-fno-caller-saves`, `-fno-force-mem`, `-fno-thread-jumps`, `-fno-defer-pop`, `-fno-cse-skip-blocks`, `-fno-peephole`,
  `-fno-function-cse`, `-fno-omit-frame-pointer`, `-fno-delayed-branch`, `-fno-force-addr`, `-fno-inline-functions`, `-fno-common`,
  `-fkeep-static-consts` (refused by cc1 2.7.2: "Invalid option")) and two combinations;
- cc1 2.6.3-psx, 2.7.2-cdk, 2.8.1-psx, each at the file's `-G` and at 0/8/32/64; signed char; maspsx `--aspsx-version` 2.21, 2.34,
  2.67, 2.79, 2.81, 2.86.
- For the four nearest (st08, st06, st11, main `func_80027678`): every pair of the 19 accepted flags under each of the four cc1s
  (648 compiles per function).
- Collateral: for the closest variant of each main function, the whole file compiled without `-DNON_MATCHING` under that variant and
  every MATCHING function of the file diffed (at the current setting all of them match, 0 broken: the harness check).

## Results

| Function | File (current setting) | Current (tree body) | Matching setting | Closest setting | Collateral of the closest, same file |
| --- | --- | --- | --- | --- | --- |
| main `func_80018534` | `src/main/game_80017618.c` (2.7.2-psx, `-O2`, `-G0` per-file) | 156 lines, 812 / 796 B | none | `-fno-expensive-optimizations`: 133 lines but 828 / 796 B (size further off); `-fno-schedule-insns` 142, 840 B | 78 of 89 MATCHING functions break (either flag) |
| main `func_80027678` | `src/main/game_800203A8.c` (2.7.2-psx, `-O2`, `-G32`) | 32 lines, 500 / 500 B; the one real difference is `lui`/`ori` for `D_800D9BE4`'s address (ours `lui`/`addiu %lo`), the rest placement lines | none: the `ori` stays in every variant and pair | by score: 2.6.3-psx `-G0` 25 lines, `-fno-force-mem` 27 (reorders; the `ori` line stays) | 28 / 31 and 9 / 31 broken |
| main `func_80028DE0` | `src/main/game_800203A8.c` (2.7.2-psx, `-O2`, `-G32`) | 79 lines, 364 / 432 B (the tree body; the hard log's best, 4 lines at 432 B in `docs/hard-m7-retry33b.md`, is not in the tree) | none | 2.6.3-psx 70 lines, `-fno-schedule-insns` 68 (size 364 / 360 vs 432); the best body's leftover is the same `D_800D9BE4` `lui`/`ori` that no setting gives (row above) | 27 / 31 and 26 / 31 broken |
| st08 `func_80105F1C` | `src/ovl/st08/text_80102498.c` (2.7.2-psx, `-O2`, `-G0`) | 3 lines, 416 / 420 B (a1/a2 order: the asm forms +0x348 before `&pos`) | none | none better: 19 single variants and the best pairs tie at 3 lines | - |
| st06 `func_8011C890` | `src/ovl/st06/text_80117290.c` (2.7.2-psx, `-O2`, `-G0`) | 6 lines, 456 / 456 B (v1/a0 for the f0C byte) | none | none better: `-O3` and 16 single variants tie at 6 | - |
| st11 `func_80106E04` | `src/ovl/st11/text_801041A4.c` (2.7.2-psx, `-O2`, `-G0`) | 34 lines, 452 / 456 B (the tree body; the 25-line figure in triage is the D7 form of `docs/hard-m7-retry28b.md`) | none | none better: 16 single variants tie at 34 | - |

Single-variant counts at the current line figure or better / total that built: st08 19 / 48, st06 17 / 48, st11 16 / 48 (every other
variant is worse). The pair sweep's best equals the single-flag best for st08 (3), st06 (6) and st11 (34); for `func_80027678` it
reaches 26 lines (`-fno-rerun-cse-after-loop -fno-force-mem`; 2.6.3-psx `-fno-strength-reduce -fno-caller-saves`), still with the `ori`.

Why `ori`: maspsx expands `li` of a constant below -0x8000 to `lui`/`ori`; a symbol's address is `la`, expanded to `lui`/`addiu`
with `%hi`/`%lo` relocations whatever the aspsx version (2.21/2.34 make the function worse, 41-42 lines). So the original forms
0x800D9BE4 as an integer constant, a source form (the `memmap.h` constant refused for this function 2026-11-04), not a compiler
setting. This agrees with `docs/hard-m7-retry34c.md` (`absolute_externs` gives `lui`/`%lo`).

## Proposal for gate D1
No setting matches any of the six byte for byte, and every closer-scoring variant of a main function breaks most of its file's
MATCHING functions (78 / 89, 26-28 / 31), so **no D1 amendment is proposed**. The `setting` triage of these rows is not borne out:
- st08 `func_80105F1C`, st06 `func_8011C890`, st11 `func_80106E04`, main `func_80018534`: register order / allocation and scheduling
  differences that no flag, pair, `-O`, `-G` or cc1 version moves; they stay FUNCTIONAL (permuter or a form ruling, not D1).
- main `func_80027678` and `func_80028DE0` (best form): the address constant. The open question is a form ruling, not D1:
  **"may `func_80027678` / `func_80028DE0` form `D_800D9BE4`'s address as a `memmap.h` constant (refused 2026-11-04), given that no
  compiler setting produces the target's `lui`/`ori`?"**
