# m7-retry16e r1: ASM leftovers and FUNCTIONAL -> MATCHING retries (lane6)

Base `f10e4c8cd`, branch `lane6`, 2026-11-07. Pool: FUNCTIONAL functions of `src/main` and `st05` in files no
other lane's branch changes (decomp, farmhits, lane3, lane4, swfix). Figures are `tools/diff.py FUNC --nonmatching`
(differing lines / score) unless the row says otherwise.

Result: 4 MATCHING (st05 `func_8011F660`; main `func_8001F070`, `func_8001F158`, `func_8002CA10`), 1 ASM -> FUNCTIONAL
(logo `func_80011DA8`). The rows below are the misses and the functions screened out without a new form.

## Part 0: ASM leftovers

| Function | Result | Why |
|---|---|---|
| `func_8001246C` (`src/main/game.c`) | stays ASM | Crash-screen exception handler that ends in an endless loop. A FUNCTIONAL needs a bounded functest built for it (a longjmp-style exit from the loop), which is a task of its own; left out this round and asked in the report. No -G0 cut was measured or kept. Priors: `hard-m7-solsw43.md`, `hard-m7-d1lane1.md`. |
| `func_80017820` | stays ASM, no honest C | Compares the stack pointer register: C would need a register read or inline asm. |
| `func_80017860` | stays ASM, no honest C | Trap stub: the body is the trap instruction itself, inline asm only. |
| logo `func_80011DA8` | FUNCTIONAL (aebe75437); equivalence test `src/pc/functest/func_80011DA8.c` (r2: test-only compile of the logo file) | Defined C with byte state stores; the only differences are the four byte stores (asm stores whole words over the byte pairs, the refused overlapping-view pun) and their order. |

## Misses

| Function | Before | After | Form tried | Why it misses |
|---|---|---|---|---|
| st05 `func_801090AC` (`roamers_and_spawns.c`) | MATCH, held FUNCTIONAL as D7 (one-use pointer local across a call) | 15 / 369 | inline `record->sub.flags`, no pointer local | the asm forms `addiu s1,s0,0x348` before the call and uses it after; without the local GCC recomputes the address after the call. Reverted, FUNCTIONAL unchanged. |

## Screened, no new covered form

| Function | Baseline | Blocker |
|---|---|---|
| st05 `func_8011DE74` (`stage_objects.c`) | 13 / 65 | D14: cast word store at +0x15C, refused 11-04 (f15C union refused too). |
| st05 `func_8011F720` | 19 / 95 | D14 as above; retry15b already logged the halfword form at 20 / 295. |
| st05 `func_8010FE4C` (`near_actors.c`) | 2 / 10 | D14 as above. |
| st05 `func_801244DC` | 3 / 15 | D12 duplicated arms; family st1a `func_801206A0` (`hard-m7-solsw137.md`). |
| st05 `func_8010CE38` | MATCH | D7: single-field saved tail pointer across a call; no ruling covers it. |
| st05 `func_8010B438` | MATCH | 388 B family; the halfword split into two byte-field tests is refused (11-03). |
| main `func_80038370` | 2 / 10 | D5 private frame pad; no single sibling covers the gap. |

## D15 copies in busy files

The carry-temp-dropped form that matched `func_8001F070`, `func_8001F158` and `func_8002CA10` (11-01 independent
stores) may apply to the D15 functions in `src/main/model_tables.c` and `src/main/collide_moji_hud.c`; both files are
changed by another lane's branch, so they were not touched.
