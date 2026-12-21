# m7-stageasm19 r1: st00 / st02 `INCLUDE_ASM` give-ups and FUNCTIONAL-without-functest (decomp lane, 2026-10-29)

Best device-free form per function. Lines off = `tools/diff.py FUNC --unit UNIT --nonmatching` differing lines; size = our object vs the expected symbol size
(only given when it differs). No function here reached a device-free MATCH at the end of the 45-min box except where marked MATCHING; the rest stand FUNCTIONAL
(`#ifdef NON_MATCHING`, `INCLUDE_ASM` kept in the `#else`, so `make check` is unchanged) with a functest that models the asm and rejects every declared flaw.

| Function | Unit | Lines off / size | Result |
|---|---|---|---|
| `func_801129D4` | st00/`ruin_objects` | 8 (score 90), same size | FUNCTIONAL + functest `st00_func_801129D4`. Near miss: one farm permuter run (job u0jmjjal, 8 cores, 30 min: best score 30 from 90, not a match; the gain only moves the `f08` store earlier and the `z` declaration, i.e. an early store for a saved register, a scheduling device, so it is not taken). |
| `func_80108C18` | st00 | not converted | Guard: the identical copy st09 `func_801110E8` is still `INCLUDE_ASM`. |
| `func_8010D9A8` | st00/`scene_actors` | 73 (score 4559), 392 / 312 B | FUNCTIONAL + functest `st00_func_8010D9A8`. |
| `func_8010E6E0` | st00/`scene_actors` | 75 (score 4579), 392 / 312 B | FUNCTIONAL + functest `st00_func_8010E6E0`. |
| `func_80107060` | st00 | not converted | Guard: copies st09 `func_8010A68C` and st13 `func_8010C0DC` are still `INCLUDE_ASM`. The prior honest figure (`hard-m7-sw29.md`): address inlined at its use, 21 lines, 344 / 352 B. |
| `func_80117D80`, st02 `func_80104AB8` | st00, st02 | 0 | MATCHING, carried over from st16 `func_801024B8` (the form already C there); naming pass in its own `[sym]` commit. |
| `func_8011917C` | st00/`sprite_palette_anim` | 51 (score 2439), 528 / 540 B | FUNCTIONAL + functest `st00_func_8011917C`. |
| `func_80108220` | st00 | not converted | Guard: st09 `func_801106F0` is still `INCLUDE_ASM`. |
| `func_8011085C` | st00/`scene_actors` | 19 (score 290), same size | FUNCTIONAL + functest `st00_func_8011085C`. |
| `func_80100F88` | st02 | 35, 328 / 332 B | FUNCTIONAL + functest `st02_Stg_scene_effect_step`. |
| `func_80100524` | st02 | 38, expected 360 B | FUNCTIONAL + functest `st02_func_80100524`. |
| `func_80102ADC` | st02 | 65, 396 / 360 B with the `volatile` kept; 47, 336 B without it; earlier forms 48 (340 B) and 40 (356 B) | FUNCTIONAL + functest `st02_func_80102ADC`. |
| `func_8010348C` | st02 | 69, 396 B; 47, 336 B without `volatile`; an earlier form 33 | FUNCTIONAL + functest `st02_func_8010348C`. |
| `func_8010469C` | st02 | honest order 9 (score 590); variant E 7 (score 300), 468 / 468 B | FUNCTIONAL + functest `st02_func_8010469C`. The target loads the display-buffer pointer and the prim tag before the clut/tpage stores; the farm job `txzkkcx5` reached 0 only through an early-read device. Earlier records: `hard-m7-sw29.md:30`, `hard-m7-smallasm2.md:31`, `hard-m7-sweep94.md:46`. |
| `func_80100694` | st02 | 15 (score 395) with the field read; 12 (score 275) with the raw f30 read | FUNCTIONAL + functest `st02_func_80100694`. The target loads 3 into a register before the branch (a D4 local). |
| `func_801018DC` | st02 | 14 (score 70), 4 B longer (the literal ~2 form); the `&= ~2` form 23 lines, 260 / 256 B (score 1198); the `*obj &= w` form 16 lines, 4 B longer | FUNCTIONAL + functest `st02_func_801018DC`. The D4 local `w = -3` form matches byte for byte. |
| `func_8010592C` | st02 | 0, 0x11C B | MATCHING (was FUNCTIONAL). The earlier 26 lines (score 1310) was the u-read-after-v-stores order; the matching order reads u after the y stores, then stores u, then v. |
| `func_80114460` | st00 | 0 | MATCHING (was FUNCTIONAL): the `StgStateHw` halfword view for the state/f0B clear removed the extentlint demotion. The `s16` row counter is NEEDED (`s32` gives 25 differing lines, 164 / 152 B). |
| `func_80112F70` | st00/`ruin_objects` | 14 (score 601), same instruction count (0xA0 B) | FUNCTIONAL + functest `st00_func_80112F70` (144 checks, 24 flaws rejected). The target frame is 0x80 (0x48 B of unused locals above `ang`, 0x10 below); the device-free form's is 0x28. Only unused locals (D5) reproduce it. |

## Unreached
None of the task's list. The three guard skips (`func_80108C18`, `func_80107060`, `func_80108220`) wait for the st09 / st13 copies to be converted first.
