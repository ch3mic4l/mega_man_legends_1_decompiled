# m7-stageasm10 r1: st08 `INCLUDE_ASM` give-ups (lane 4, 2026-10-29)

The st08 give-ups, smallest first. Lines off = `tools/diff.py --nonmatching` differing lines; size = our object vs the expected symbol size. Overlay build, -G0. Farm permuter runs were made only for the near misses (8 lines or fewer).

Skipped by the overlap guard (identical copy in st06, still `INCLUDE_ASM`; st06 belongs to lane 3): `func_8010A418` (st06 `func_8011CEB4`), `func_80109FBC` (`func_8011CA58`), `func_8010A54C` (`func_8011CFE8`), `func_8010B0A0` (`func_8011FC94`), `func_80109DF4` (`func_8011C890`), `func_80109BF8` (`func_8011C694`), `func_8010A148` (`func_8011CBE4`), `func_8010F6C4` (`func_8011A59C`). Already FUNCTIONAL before this task: `func_8010F32C`, `func_80108040`, `func_8010386C`, `func_80105D54`, `func_80106254`, `func_80108D18`, `func_8010BECC`, `func_8010F024`. Not reached: `func_801018CC` (1,720 B).

| Function | Unit | Size (ours / expected) | Lines off | Result |
|---|---|---|---|---|
| `func_80101604` | `text` | 404 / 404 | 15 | FUNCTIONAL (`st08_func_80101604`). `D_800C4C54` is the honest scalar `s32` (as in the main file; r2 fix, the `s32[]` form matched better but declares a scalar object as an array, UB). The target forms its address in a register (`lui`/`addiu`, `lw 0(v0)`); ours uses `lui at` with `%lo(...)(at)`. The `lhu f12E` read also lands after the store to `D_800C0C26` in ours, before it in the target. The permuter reached 0 earlier only through a `do { } while (0)` wrapper (a device, refused). |
| `func_80105F1C` | `near_actors` | 416 / 420 | 9 | FUNCTIONAL (`st08_func_80105F1C`). `a2` hoist, a ±0x50 register choice, `lbu` placement and a 4-byte branch offset differ. Earlier permuter run (farmhits15) found no hit. |
| `func_801082F0` | `walkers_and_painter` | 464 / 464 | 3 | FUNCTIONAL (`st08_func_801082F0`). `nop; andi 0xFD` where the target has `li -3; and`, at the three `& ~2` sites. The permuter reached 0 only with a parked constant `new_var = ~2` (D4 device, refused). |
| `func_80108F00` | `walkers_and_painter` | 552 / 556 | 32 | FUNCTIONAL (`st08_func_80108F00`). Frame 0x20 vs 0x30; the damper register and load order and one delay-slot copy differ. Belongs to the 556 B x6 family (`hard-m7-families10:51`). |
| `func_8010C784` | `awards_and_trials` | 916 / 928 | 36 | FUNCTIONAL (`st08_func_8010C784`). Frame 0x28 matches. Differences: `arg1` in `s0` and the bearing in `s2` (swapped), scheduling of the `f03` / `f0C*4+3` block, placement of the aim-pointer `a0`/`a1` setup, a hoisted `s0 = &pos` in the `0x08000000` path, the motion tail, and a 12 B gap. No permuter run (more than 8 lines off). |

Notes: `StgSteerSub` in `include/ovl/stgsteer.h` gained `s16 f1C` (size stays 0x2C). A scratchpad word read in PC-buildable C needs `MEMMAP_PTR(SCRATCHPAD(off))`; a bare `SCRATCHPAD(off)` is only an integer address.
