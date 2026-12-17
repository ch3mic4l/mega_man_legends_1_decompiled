# m7-mainninth1 r1: seven main FUNCTIONALs, device-free MATCH attempts (farmhits lane)

Figures are in-place measurements: the `#ifdef NON_MATCHING` guard kept, `ninja -j16`, `tools/diff.py FUNC --nonmatching`, then the
source restored. The range base is `2c8f27f63`. Size cells are the symbol sizes in `build/us/main.elf` (the original's).
No function reached MATCH without a device; no source changed in this task.

| Function | Unit | Size | Committed C | Best honest form | What blocks it |
|---|---|---|---|---|---|
| `func_80012BC4` | `game.c` | 188 B | 39 lines, 180 B | 13 lines, 184 B | best form E; the same register and ordering blockers as the earlier rows in `docs/hard*.md`, and no variant this task moved them |
| `func_800137D4` | `game.c` | 188 B | 28 lines, 184 B | 8 lines, 188 B (score 250) | the 2-D view `((u32 (*)[0x1000])Main_ordering_tables)[idx][0xFFF]` gives the right size and every instruction; only the a0/a1 swap of the `addPrims` arguments remains. A farm permuter run on that form (30 min, job `smxntmvt`) is inconclusive: its folder vanished before collection, so there is no final result. The partial observations (local base score 120, last observed score 125) are kept apart from the measured 8-line, score-250 form |
| `func_80042094` | `game_8003BE40.c` | 192 B | 29 lines, 184 B | 15 lines | variants a-g (held-value store placement, branch shape, `else` store) give 15 to 29 lines; the permuter's earlier 1-line form stores `held` in the else branch, a shape not tried as a committed form |
| `func_80015DB4` | `game_800155A4.c` | 308 B | 37 lines, 312 B | 18 lines (score 300) | the 2-D view with a `FrameBuf *db` local gives the right size; the same a0/a1 swap as `func_800137D4`, and the target loads `D_80098934` once into a2 where cc1 reloads it |
| `func_80039E50` | `game_80037534.c` | 348 B | 23 lines | 23 lines (score 220) | cc1's scheduler hoists the `CAMW(0xC)` load (`D_800A3964`) above the `li 0x200` and its stores, which swaps v0/v1 for the rest of the function; five variants this task leave it hoisted |
| `func_8001E968` | `game_8001DDE4.c` | 384 B | 26 lines | 20 lines (score 108) | every honest form ends at 20 lines; the only score-0 form wraps part of the body in a nested `do { } while (0)`, which is a device (not a real backward branch) |
| `func_8002196C` | `game_800203A8.c` | 424 B | 24 lines, 420 B | 23 lines, 424 B (score 810) | GTE function; the vector's pad is read and never written (an unset-local read in the asm's form: FUNCTIONAL), `D_80139F04`'s negative numeric offset as in `func_800221E0`, and the queue count `D_8009886C` read and written by absolute `lui`/`lw` at each use where cc1 keeps the `[]` extern's address (the `-G32` extern gap) |

## Notes

- **The 2-D view is the best lead and does not finish.** `func_800137D4` and `func_80015DB4` both reach the right size with
  `((u32 (*)[0x1000])Main_ordering_tables)[idx]`. `func_800137D4` then differs only in which of `a0`/`a1` holds the OT address and which the
  table row. `func_80015DB4` has that same swap and also an extra reload of `D_80098934` (the target loads it once into a2). Swapping
  the two `addPrims` arguments is not legal (`addPrims(ot, p0, p1)` is not symmetric). Both stay FUNCTIONAL.
- **`func_80039E50`'s earlier swfix21 row says 300 B**; the symbol in `build/us/main.elf` is 348 B (0x15C). The row is stale, not the
  function.
- **A stale build misleads:** `tools/diff.py FUNC --nonmatching` reported 45 lines for `func_80039E50` until `ninja -j16` ran after the last
  edit (23 lines after).
- Not reached: none. All seven were tried; none matched.
