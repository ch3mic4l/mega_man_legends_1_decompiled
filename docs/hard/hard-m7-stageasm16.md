# hard.md continued: m7-stageasm16

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-stageasm16 (the st0a remainder, smallest first; mml-coder, r1)

Each function got the 45 min box toward a device-free MATCH. Figures: best device-free form, differing lines (`tools/diff.py`), bytes against
the expected symbol size. The ones that did not match are FUNCTIONAL (`#ifdef NON_MATCHING`, `INCLUDE_ASM` in the `#else`) with a passing functest.

| Function (unit) | State | Figure | What differs |
|---|---|---|---|
| `func_80104740` (st0a/near_actors) | MATCHING | 460 B, 0 lines | farm permuter score 0 on the device-free form |
| `func_80108478` (st0a/roaming_npcs) | MATCHING (was FUNCTIONAL, device form) | 428 B, 0 lines | `u8` counters and the row-byte store written `*(table + row_idx + 4)`. r2 (review): the permuter-found `(long)` index cast is a device and is gone; the plain pointer-sum form matches without it (`table[row_idx + 4]` swaps the two `addu` operands, 1 line off; `u32` counters were 27 and 9 lines off). devicelint is clean on it |
| `func_8010BECC` (st0a/woods_boss) | FUNCTIONAL + functest | 468 B, 2 lines | the brightness-fill loop family (`docs/hard/hard-m7-devsweep1.md`, same shape as `func_80105118`): the constant is loaded after the counter; **MATCH in m7-stagesingle2 r4** (named constant local, user ruling 2026-11-01) |
| `func_8010037C` (st0a/woods_scenes_and_hopper) | MATCHING (m7-stagerule1 F354, the st11 func_8010011C body), functest kept | 360 B, 0 lines (was: device-free forms 6 / 19 lines off) | the device form is byte-identical (360 B); every device-free form leaves 6 or more lines (earlier forms 18-42) |
| `func_801056F0` (st0a/roaming_npcs) | FUNCTIONAL + functest | 352 B vs 364 B, 18 lines | the plain form; the pointer-local form matches but is a D7 single-use device |
| `func_801029CC` (st0a/woods_scenes_and_hopper) | FUNCTIONAL + functest | 376 B vs 388 B, 10 lines | the inlined form misses the `s2` saved register (same as its twin `func_801028DC` in st0c, `docs/hard/hard-m7-devsweep2.md`) |

Skipped by the overlap guard (an identical copy is still `INCLUDE_ASM` in an overlay another lane is converting; not converted here):
`func_8010AC9C` (316 B), `func_8010B548` (456 B), `func_8010B0A8` (716 B), `func_8010A02C` (804 B). Their st10 copies are `func_80107940`,
`func_801081EC`, `func_80106CD0`, `func_80107D4C`.
