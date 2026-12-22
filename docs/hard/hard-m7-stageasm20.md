# hard.md continued: m7-stageasm20

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm20 (st18, st16 and st07 `INCLUDE_ASM`, smallest first; mml-coder, r1)

Each function got the 45 min box toward a device-free MATCH. Figures: best device-free form, differing lines (`tools/diff.py --nonmatching`), bytes against
the expected symbol size. The ones that did not match are FUNCTIONAL (`#ifdef NON_MATCHING`, `INCLUDE_ASM` in the `#else`) with a passing functest.

| Function (unit) | State | Figure | What differs |
|---|---|---|---|
| `func_80100AE8` (st18/takeoff) | FUNCTIONAL + functest | 140 B, 2 lines (score 20) | the init handler's two stores swap places |
| `func_80100A7C` (st16/flight_scene_cues) | FUNCTIONAL + functest | 168 B, 17 lines (score 125) | the record-pair close handler: the pointers loaded from f24/f28/f2C take `a0`/`v1` where the asm uses `a1`/`v0`/`v1`, and the `-3` mask register differs |
| `func_80101CE8` (st18/takeoff) | MATCHING | 172 B, 0 lines | the unused `sp20` slot is the frame slot of the st1e/st17/st02 siblings |
| `func_80100ED0` (st07/attract_demo) | FUNCTIONAL + functest | 180 B vs 188 B, 24 lines (score 2200) | the title-record mask run: the asm addresses the five records with `lui` + `lbu`/`sb` offsets; the C hoists the record addresses into `a1`/`a2` (8 B longer in the asm) |
| `func_80101810` (st07/attract_demo) | FUNCTIONAL + functest | 180 B vs 188 B, 25 lines (score 2210) | the twin of `func_80100ED0` (callee `func_80101678`), same difference |
| `func_801003D8` (st16/flight_scene_cues) | MATCHING | 76 B, 0 lines | the masked byte in a local (`cleared`); the value is reused for the second store, as in the asm |
| `func_801006A8` (st16/flight_scene_cues) | FUNCTIONAL + functest | 704 B vs 712 B, 59 lines (score 1534); the closest farm-permuter form (sw29) 20 lines | matching needs an early-address device (the address taken early only to get a saved register); the jump table lands 4 B early |
| `func_801047E0` (st07/attract_demo) | FUNCTIONAL + functest | 292 B, 32 lines (score 1035) | the f0E store position and the `/3` and `/6` register allocation; the MATCHING form (27 lines in the plain shape, matched with the 1 parked in a local) is a D4 device (`docs/hard/hard-m7-devsweep2.md`) |

Correction: `docs/hard/hard-m7-farmhits17.md` says st16 `func_801006A8` has an identical copy in st01. The st01 `func_801006A8` is a different 356 B function.
Separately, st07 `func_801047E0` has no `INCLUDE_ASM` copy in the overlays the overlap guard lists.

Not reached: none (every function of the task list got its box).
