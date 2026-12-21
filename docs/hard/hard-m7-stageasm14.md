# m7-stageasm14 r1: the last st17 `INCLUDE_ASM` functions (decomp lane, 2026-10-29)

Smallest first. Lines off = `tools/diff.py` differing lines; size = our device-free object vs the expected symbol size. All three have no device-free MATCH at the end of the time box and stand FUNCTIONAL (`#ifdef NON_MATCHING`, `INCLUDE_ASM` kept in the `#else`) with a functest that models the asm and kills hand mutants.

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_80114060` | `point_actors_shots.c` | 472 / 496 | 62 | FUNCTIONAL + functest (`st17_func_80114060`). The 12-quad sphere effect: the target schedules the quad stores and keeps the constants in different registers; 24 B shorter only because the device-free form folds the repeated halfword loads. |
| `func_80111AB8` | `point_actors_shots.c` | 664 / 668 | 27 | FUNCTIONAL + functest (`st17_func_80111AB8`, 38,880 checks, f0C 0..7 plus the out-of-range 8, 9, 0x80, 0xFF). The target keeps `rand()` in a0 for the walk arm and in a1 (a copy made before the switch) for the burst arm; gcc folds a second variable back into one register. |
| `func_80115C24` | `air_battle_timeline.c` | 1092 / 1096 | 32 | FUNCTIONAL + functest (`st17_func_80115C24`, models the two pool allocators, `func_8005D844` and `Hud_row_take` over byte images; three flaw mutants killed). Remaining diffs: CSE of the constant 1 into a3 against v1 plus a fresh `li v0,1` for fAC; the f03 `lbu` register and `lh 0x14` position; lh/sll register choice for the f1C/f24/f20 stores; fAC/fAD/f0C store order; pod-part lh order and f20/f24 store order. |

No farm permuter run: none was a near miss (<= 8 lines).

## Not reached

- `func_801105F8`, `func_801114E4`, `func_80111780`: still skipped by the overlap guard. Rechecked 2026-10-29: their copies `st06 func_8011C0CC`, `st0b func_8010F3B8`, `st0b func_801102A4`, `st0b func_80110540` are all still `INCLUDE_ASM`.

Naming passes: the three functions carry a comment and readable names for their locals, parameters and fields from their FUNCTIONAL commits (`docs/naming.md` rows added with the docs commit); no honest name for the functions themselves yet.
