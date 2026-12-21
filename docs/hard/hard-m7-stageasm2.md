# m7-stageasm2 r1 (figures), r2 (results), r3 (figures reconciled): st0b `INCLUDE_ASM` functions, smallest first (coder3, 2026-10-29)

The 11 st0b functions below were all hard-logged before. In r1 nothing landed as MATCHING; in r2 all eleven became FUNCTIONAL with a functest
(`src/pc/functest/st0b_<func>.c`). The figures in the table are those of the **landed form** (the best defined, device-free form: no pad local,
no read of an unset local), measured in r3 with `tools/diff.py FUNC --unit UNIT --nonmatching` against the expected object. "Lines" is the
number of differing lines, "ours / expected" the function sizes in bytes (expected: 224 B for `func_8010F3B8`, 272 B for `func_80114A14`, the
sizes of the built form being equal there). Forms that were refused (a pad local, a read of an unset local, a call with extra arguments) are in
the historical notes below the table, never in it.

| Function | Unit | Lines off | Ours / expected (B) | What differs (landed form) |
|---|---|---|---|---|
| `func_80114DAC` | st0b/effects_and_shots | 22 | 148 / 144 | the `fx` copy lands in a2 (target a1), the counter in a1/a2 (target a0); the jal delay slot is a `nop` (target `move a0,a1`); the f18 store is `sw` (target `sh`); f09 is reloaded twice (target once) |
| `func_801071D0` | st0b/scene_and_near_actors | 20 | 192 / 200 | the target passes a 5th stack word to the 3-parameter `Stg_rowtab_create` (frame 0x30 vs ours 0x20): UB, so the 3-argument form cannot MATCH; swapped counter/pointer registers, `li`/`addiu` order, `sb 0xd` against the jal |
| `func_8010F3B8` | st0b/effects_and_shots | 20 | 224 / 224 | textured-quad family (`func_80109A38`, `8010A584`, `801105F8`, `8011C0CC`, `80113324`): register allocation and store order of the packet words |
| `func_80113324` | st0b/effects_and_shots | 41 | 248 / 236 | same family; the earlier sweep's plain form was 36 lines and its permuter best 480 (`docs/hard/hard-m7-sweep91.md`) |
| `func_80114A14` | st0b/effects_and_shots | 12 | 272 / 272 | the target loads f0B into v0 and masks into v1 and orders the `lbu f09`, the `sw zero` stores and the `lhu 4(a2)` differently from ours |
| `func_80117B14` | st0b/lake_encounter | 56 | 296 / 316 | the target shares tail blocks by jumping into the if arms (`<` block after the `kind == 1` test, `>` block after the `f1 == 5` fall-through); no structured C produces that order |
| `func_80111E90` | st0b/effects_and_shots | 22 | 364 / 372 | the target passes 5 words to the 3-parameter `Stg_rowtab_create` (UB), so the device-free call has 3 arguments and cannot MATCH; its st0d copy `func_801042D0` is 17 lines off (`docs/hard.md:791`) |
| `func_80115068` | st0b/effects_and_shots | 72 | 540 / 520 | typed-row C: frame 0x50 against the target's 0x48 (the spill slot sits at 0x18, the target's at 0x10), so every later stack offset differs |
| `func_80115270` | st0b/effects_and_shots | 74 | 540 / 520 | the same function as `func_80115068` with the first and end angle passed in: same frame difference, 0x50 against 0x48 |
| `func_80115780` | st0b/effects_and_shots | 145 | 408 / 620 | the asm builds word 4 of each packet from a stack vector whose high half is never written; the defined form stores that half explicitly and is 212 B shorter (`docs/hard/hard-m7-farmhits17.md`) |
| `func_80115BCC` | st0b/effects_and_shots | 118 | 484 / 660 | same unset-half motif as `func_80115780` (`docs/hard/hard-m7-families11.md:30`); the defined form stores 0 there and is 176 B shorter |

All eleven are FUNCTIONAL with a functest (r2); none reached MATCH within the box. No per-function compiler flag was tried; none seems to apply
(frame and block-order differences, not `-G`).

## Historical notes (forms that were measured and not landed)

- `func_80115270`: with an `s32 pad[2]` local the spill slot moves to 0x10(sp) and the function is **2 lines off, score 16, 520 B**
  (`docs/hard/hard-m7-swfix7.md`). The pad is a scheduling device and the permuter's scorer ignores stack offsets, so the form was refused; it is not
  the landed form, and its figure does not belong in the table. (r1 wrongly listed it as the primary figure and said a FUNCTIONAL landing was
  not attempted; r2 landed the pad-free form with the functest `st0b_func_80115270`.)
- `func_80115068`: an earlier measurement, 24 lines, 516 vs 520 B, frame 0x48 vs ours 0x40 (`docs/hard/hard-m7-farmhits12.md`), came from a
  different form than the one landed; it is not reproduced by the landed C.
- `func_80115780` and `func_80115BCC`: the matching-shaped candidates read the unset pad half of a stack vector (UB, so not MATCHING); the
  landed forms define that half. `func_80115780` was in the 744 B family of `docs/hard/hard-m7-farmhits17.md`.
- r1 figures of other forms (not landed): `func_80114DAC` 17 lines, 152 vs 144 B; `func_801071D0` 18 lines, 196 vs 200 B; `func_8010F3B8`
  26 lines, 228 vs 224 B (single-array form 28 lines; index form 43 lines, 236 B); `func_80113324` 37 lines, 248 vs 236 B; `func_80114A14`
  18 lines, 280 vs 272 B (a typed variant 47 lines; the earlier 30 min permuter best, score 110, stores f40 twice, a D7 device);
  `func_80117B14` earlier plain forms scored 2775-3190 (332 vs 316 B) and a goto form 30 lines, 320 B.
