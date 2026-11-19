# m7-settingprobe1: would a compiler setting match the six "setting" rows? (measurement only)

Lane 3, 2026-11-19 (r1; figures re-measured with the committed tool in m7-settingprobe1fix r1). Six FUNCTIONAL functions were triaged
`setting` (their allowed C differs from the asm only in a way a compiler setting might explain). Changing a unit's settings is gate D1
(`docs/compiler.md`, "Current settings"), so this page measures and changes nothing: no edit to `config/compilers.yaml`, `configure.py`
or any C file.

## Method (reproducible: `tools/settingprobe.py`)
Every figure below is printed by `.venv/bin/python tools/settingprobe.py FUNC [--body FILE] --pairs -j8` (row in `docs/commands.md`;
`--list` prints each variant's exact settings). The function's body (the tree's FUNCTIONAL body with `-DNON_MATCHING`, or a `--body`
file spliced over it in a scratch copy of the file) goes through the unit's own pipeline (`gprobe.compile_c`: cpp, cc1, maspsx, as,
with the file's `configure.unit_compiler` settings and one key changed) and is compared with the expected object as
`tools/diff.py --nonmatching` compares it (`diff.diff_function`, relocations resolved through the linked ELF; the tool's `cur` row
gives the same figure as `tools/diff.py --nonmatching`, e.g. 32 lines / 355 for `func_80027678`, 79 / 7797 for `func_80028DE0`).
"Lines" are asm-differ's differing lines; they include `i` lines, where the target shows an absolute immediate and the probe a
relocation to the same address (counted by `--nonmatching`'s comparison, see `func_80028DE0` below).

The matrix, 49 variants besides `cur` (the file's own settings):
- `G0 G4 G8 G16 G32 G64` (cc1 and maspsx `-G`; one of them repeats `cur`: `G0` for the overlays and `game_80017618.c`, `G32` for
  `game_800203A8.c`);
- `O1`, `O3` (instead of `-O2`); the two `-O2` combinations `O2+nosched` = `-O2 -fno-schedule-insns -fno-schedule-insns2` and
  `O2+nocse` = `-O2 -fno-gcse -fno-expensive-optimizations`;
- 20 single flags added to `-O2` (`f:<flag>`): `-fno-schedule-insns`, `-fno-schedule-insns2`, `-fno-expensive-optimizations`,
  `-fno-gcse`, `-fno-strength-reduce`, `-fno-cse-follow-jumps`, `-fno-rerun-cse-after-loop`, `-fno-caller-saves`, `-fno-force-mem`,
  `-fno-thread-jumps`, `-fno-defer-pop`, `-fno-cse-skip-blocks`, `-fno-peephole`, `-fno-function-cse`, `-fno-omit-frame-pointer`,
  `-fno-delayed-branch`, `-fno-force-addr`, `-fno-inline-functions`, `-fno-common`, `-fkeep-static-consts` (refused by cc1 2.7.2:
  "Invalid option");
- 12 alternate cc1s (`cc:<ver>/G<g>`): 2.6.3-psx, 2.7.2-cdk, 2.8.1-psx, each at `-G` 0, 8, 32 and 64;
- `schar` (`-fsigned-char`); 6 maspsx versions (`as:<v>`): `--aspsx-version` 2.21, 2.34, 2.67, 2.79, 2.81, 2.86.

6 + 2 + 2 + 20 + 12 + 1 + 6 = 49; built 48, refused 1 (`f:-fkeep-static-consts`).
`--pairs` adds every unordered pair of the 19 accepted flags (171) under each of the four cc1s at the file's `-G`: 684 pairs, of which
36 are refused (2.7.2-cdk and 2.8.1-psx refuse `-fno-gcse`: 18 pairs each), so **648 built**. With pairs: 733 variants, 696 built,
37 refused, for each of the five functions swept with pairs (all but `func_80018534`).

Collateral (`--collateral LABEL`): the whole file compiled without `-DNON_MATCHING` under that variant, every MATCHING function of the
file compared; "N / M broken". At `cur` every file gives 0 broken (the harness check: `game_800203A8.c` 0 / 31, `game_80017618.c`
0 / 89, st08 0 / 101, st06 0 / 108, st11 0 / 49). It depends on the file and the variant only, not on the probed body.

**Ranking criterion** ("closest"): fewest differing lines, then lowest score, then the smallest size gap. A variant tied with `cur`
on all three is "no better".

## Results

| Function | File (current setting) | Current | Matching setting | Closest settings (lines / score / built vs expected B) | Collateral, same file |
| --- | --- | --- | --- | --- | --- |
| main `func_80018534` | `src/main/game_80017618.c` (2.7.2-psx, `-O2`, `-G0` per-file) | 156 / 6773, 812 / 796 B | none | `O2+nocse` and `f:-fno-expensive-optimizations` tie: 133 / 6010, 828 B (size further off); then `f:-fno-strength-reduce` 140 / 8649, 804 B; `f:-fno-schedule-insns` 142 / 6440, 840 B | `O2+nocse` 78 / 89; `f:-fno-expensive-optimizations` 78 / 89; `f:-fno-schedule-insns` 78 / 89; `f:-fno-strength-reduce` not measured |
| main `func_80027678` | `src/main/game_800203A8.c` (2.7.2-psx, `-O2`, `-G32`) | 32 / 355, 500 / 500 B | none | `cc:2.6.3-psx/G0` 25 / 320; `f:-fno-schedule-insns` 25 / 420 (and the pairs that add a flag to it, 25 / 420); `f:-fno-force-mem` 27 / 330 | `cc:2.6.3-psx/G0` 28 / 31; `f:-fno-schedule-insns` 26 / 31; `p:2.7.2-psx:-fno-schedule-insns+-fno-gcse` 26 / 31; `f:-fno-force-mem` 9 / 31; the other tied pairs not measured |
| main `func_80028DE0`, tree body | same file | 79 / 7797, 364 / 432 B | none | `f:-fno-schedule-insns` 68 / 6935, 360 B; `cc:2.6.3-psx/G0` (and G8/G32/G64) 70 / 6790, 364 B | `f:-fno-schedule-insns` 26 / 31; `cc:2.6.3-psx/G0` 28 / 31; G8/G32/G64 not measured |
| main `func_80028DE0`, best allowed body | same file | 28 / 640, 432 / 432 B | none | `f:-fno-omit-frame-pointer` (and its pairs) 21 / 997, 448 B (size off) | `f:-fno-omit-frame-pointer` 31 / 31 |
| st08 `func_80105F1C` | `src/ovl/st08/text_80102498.c` (2.7.2-psx, `-O2`, `-G0`) | 3 / 305, 416 / 420 B (a1/a2 order) | none | none better: 129 variants tie with `cur` | - (no closer variant) |
| st06 `func_8011C890` | `src/ovl/st06/text_80117290.c` (2.7.2-psx, `-O2`, `-G0`) | 6 / 80, 456 / 456 B (v1/a0 for the f0C byte) | none | none better: 62 variants tie with `cur` | - (no closer variant) |
| st11 `func_80106E04` | `src/ovl/st11/text_801041A4.c` (2.7.2-psx, `-O2`, `-G0`) | 34 / 285, 452 / 456 B (the tree body; the 25-line figure of triage is the D7 form of `docs/hard-m7-retry28b.md`) | none | by lines `p:2.7.2-psx:-fno-rerun-cse-after-loop+-fno-force-mem` 31 / 480, 444 B (score and size further off); 52 others tie with `cur` | `p:2.7.2-psx:-fno-rerun-cse-after-loop+-fno-force-mem` 40 / 49 |

"Ties with `cur`" counts are the tool's "at cur's figure or better" count (the closer ones included): st08 129, st06 62, st11 53,
`func_80027678` 233, `func_80028DE0` best body 222 (of 696 built), `func_80018534` 29, `func_80028DE0` tree body 42 (of 48 built).

### `func_80028DE0`'s best allowed body (review finding 1)
The 4-line form of `docs/hard-m7-retry33b.md:37` is not in the tree; it was rebuilt in scratch from that row's description: two
down-counting loops `i = N; do { i--; obj = (s8 *)(pool + i * size); ... } while (i != 0);`, `s8 *obj` with `(u8)obj[6]` (an `lb` of +0
and an `lbu` of +6), the stage test outside and the flag test inside each arm (the 11-02 arm-duplication ruling), the timer as the
symbol `D_800D9BE4[0]` (no literal pointer). At `cur` it is 432 / 432 B and 28 differing lines / 640 under `--nonmatching`'s
comparison: 24 `i` lines (target immediate, probe relocation, same address) and the 4 lines of retry33b (score 520 there): the target's
`lui s0,0x800d; ori s0,s0,0x9be4` placed before `li a0,1; li s1,0x10`, where the probe gives `li a0,1; li s1,0x10; lui s0,%hi(D_800D9BE4);
addiu s0,s0,%lo(D_800D9BE4)`. The probe's frame, loops, register allocation and every other instruction equal the target. No variant
of the 733 matches; the only one with fewer lines (`-fno-omit-frame-pointer`, 21) adds a frame pointer (448 B) and breaks all 31
MATCHING functions of the file.

## The address pair (review finding 4)
What was emitted, and only that:
- **Target.** `func_80027678` and `func_80028DE0` load the pointer they hold in `s0` as `lui s0,0x800d` / `ori s0,s0,0x9be4`: an
  immediate pair with no relocation in the expected object. `func_80028DE0`'s two other accesses of the same word are `lui`/`sw` and
  `lui`/`lw` with `%hi`/`%lo(D_800D9BE4)`.
- **Probes.** In all 696 built variants of each of the two functions (every single and pair variant), the held pointer is
  `lui`/`addiu` with `%hi`/`%lo(D_800D9BE4)` relocations and no `ori` with 0x9be4 appears (checked on the disassembly of each probe
  object). "The `ori` stays" in r1 meant exactly this: the target's `ori` line remains a differing line in every variant.
- **Bound.** This shows that no setting of the matrix makes our symbol-based C emit the target's pair. It does not show how the
  original source or toolchain produced it (an integer constant, an absolute symbol, or another step); r1's "the original forms
  0x800D9BE4 as an integer constant" is withdrawn as an inference beyond the measurement. maspsx's own `li` expansion of a constant
  gives `lui`/`ori` (`docs/hard-m7-retry34c.md`; its `absolute_externs` path gives `lui`/`%lo`), which is why a `memmap.h` constant
  was tried there.
- **Ruling.** A `memmap.h` constant for this address was refused for `func_80027678` by name on 2026-11-04 (`docs/hard-m7-retry34c.md`);
  the form falls under that ruling. What this sweep adds to the evidence behind it: the alternative it left open, a compiler setting,
  is now measured (49 single variants and 648 built pairs on both functions, 0 give `ori`), and `func_80028DE0`'s best allowed body is
  measured to differ from the target only in that pair.

## Collateral (review finding 3)
By the ranking criterion above, every closest variant of a main function breaks MATCHING functions of its file: `game_800203A8.c`
26 / 31 (`-fno-schedule-insns`), 28 / 31 (`cc:2.6.3-psx/G0`), 31 / 31 (`-fno-omit-frame-pointer`), and the closer-scoring
`-fno-force-mem` (27 lines for `func_80027678`) breaks 9 / 31; `game_80017618.c` 78 / 89 (`O2+nocse`, `-fno-expensive-optimizations`, `-fno-schedule-insns`); st11 40 / 49 (its pair). Tied or closer variants whose whole file was
not built are "not measured" (listed in the table). None of the measured variants breaks 0, and none matches its own function, so no
variant trades a match for collateral.

## Outcome
- **D1:** no setting of the matrix (48 built single variants for seven bodies: the six functions, `func_80028DE0` twice; 648 built
  pairs for five of them) matches any body byte for byte, so no D1 amendment is proposed; every closer variant whose file was built
  breaks MATCHING functions of it (9 to 31 of 31, 78 of 89, 40 of 49), none 0.
- **Form question (under the 2026-11-04 ruling, not D1):** may `func_80027678` / `func_80028DE0` form `D_800D9BE4`'s held address
  as a `memmap.h` constant, given that no setting of the matrix emits the target's `lui`/`ori` and the best allowed `func_80028DE0`
  body differs from the target only in that pair?
- st08 `func_80105F1C`, st06 `func_8011C890`, st11 `func_80106E04`, main `func_80018534`: register order / allocation and scheduling
  differences that no variant of the matrix removes; they stay FUNCTIONAL (permuter or a form ruling, not D1).
