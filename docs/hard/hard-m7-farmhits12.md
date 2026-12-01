# Hard functions from m7-farmhits12 (autodecomp drafts finished by hand)

Source: the 2026-10-25 autodecomp table, drafts with score <= 1500 for functions still `INCLUDE_ASM` on master and every lane branch.
Each row: the best plain-C form (no scheduling device), its `tools/diff.py` figures, what still differs. All stay `INCLUDE_ASM`.

| Function | Unit | Best plain form | What still differs |
|---|---|---|---|
| `func_80031E60` | main/game_80031618 | score 255, 10 lines | register choice and delay-slot fill |
| `func_80031F84` | main/game_80031618 | plain C 46; the farm score-0 hit reads a never-assigned local and duplicates a branch | device (UB read), so FUNCTIONAL only |
| `func_80045FE4`, `func_80046008` | main/game_80043F34 | score 260, 2 lines | also logged in `docs/hard/hard-m7-swfix9.md` and `docs/hard/hard-m7-swfix7.md` |
| `func_801069CC` | st06 | 850, 292 B vs 304 B | frame and loop shape |
| `func_8010D9F8` | st14 | not standalone | a tail fragment of the previous function |
| `func_8011E9E8` | st1a | 655, 124 B vs 108 B | three attempts (655 / 870 / 660), loop shape |
| `func_801071D0` | st0b | 666, 20 lines | `Stg_rowtab_create` prototype changes codegen |
| `func_8010E248` | st09 | 180, 7 lines (124 B vs 128 B) | the permuter's score 0 needs a `do { ... } while (0)` device |
| `func_80117B0C` | st1a | 5, 1 line | target loads `lbu v0,8(a0)` after `move a0,s0`; 95,000 permuter iterations found nothing |
| `func_80115068` | st0b | 330, 24 lines (516 B vs 520 B) | target frame is 0x48, ours 0x40 (8 more bytes of locals), and the target puts `andi` before `lw t0,0x10(sp)` in the loop tail; swapping the operands scored 340 |
| `func_80122DEC` | st1a | 160, 10 lines (after inlining `left`) | `mflo t2` against our `mflo v0` in four places, plus one delay-slot fill; the permuter's 120 uses a `volatile` return type on `Pool_defer_class60_free`, a device |
| `func_801067CC` | st06 | 220, 4 lines | the farm's score 0 (47 iterations) needs `do { rec += 0x14; } while (0);`, a device; the plain `rec += 0x14;` stays at 220 |
| `func_8012CA40` | st05 | 250, 11 lines; the permuter's best 40 (a reorder of two independent stores), 8 lines | the switch value must live in `a0` (ours `v1`, and `a1` for the copy at `e18`); 43,000 iterations, no fix |
| `func_80110A54` | st08 | 185, 13 lines; the permuter's best 250 | same allocation miss as `func_8012CA40` (switch value in `a0`); 44,000 iterations, no fix |
| `func_80119B78` | st06 | 395; the permuter's best 60 | the 60 duplicates the whole `if (o)` body into an `else` branch, a device; 50,000 iterations |
