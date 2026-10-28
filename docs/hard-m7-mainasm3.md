# m7-mainasm3: main ASM functions in game_8005ECE0 / game_8002D004 / game_80047318 (2026-10-28)

Brief: convert six `INCLUDE_ASM` functions of `src/main` toward C, smallest first within each unit, 45 min each toward a device-free
MATCH; no match but complete C becomes FUNCTIONAL with a functest modelled from the asm. Base `7a6aaeff5`.

| Function | Unit | Size | Best device-free figure | Why it stays |
|---|---|---|---|---|
| `func_80062118` | game_8005ECE0 | 356 B | 57 differing lines, 340 B (iterations 73, 59, 77 lines) | gcc merges the chain start and the first packet pointer into one register and folds the sprite offsets into the base; the target keeps a second pointer (`addiu` +0x14 / +0x28 re-derived from the slot) and writes the first tag in two stores. FUNCTIONAL with `src/pc/functest/func_80062118.c` (callees `func_8006227C`, `func_80037604` through the `--wrap` hook) |
