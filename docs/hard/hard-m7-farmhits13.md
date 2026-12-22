# Hard functions from m7-farmhits13 (overlay asm, 400-800 B, by hand)

Source: overlay functions of 400-800 B still `INCLUDE_ASM` on master and every lane branch (2026-10-25), smallest first; swarms paused.
Each row: the best plain-C form (no scheduling device), its `tools/diff.py` figures, what still differs. All stay `INCLUDE_ASM`.

| Function | Unit | Best plain form | What still differs |
|---|---|---|---|
| `func_80102864` | st1d/stage_entry_and_path_actor | 1270 (first draft) -> 475 -> farm permuter 305 (62,280 iterations) | the permuter's best only moves an `h->f0B = h->f0B + 1;` statement; the register choice around it is not reached by plain C |
| `func_80118090` | st05/paprika_and_talkers | 1624 -> 1513 -> 675 (18 differing lines, size equal) | farm permuter 59,128 iterations: 2060 -> 220, but its base differs from the tree's C and moving the `D_800C4C49 = 0xFF;` store after `func_800322A8` gives 545 (20 lines) in the tree; the target keeps the first call's result in `s0` across the second call and stores 0xFF early, plain C does neither |
| `func_80100A90` | st1e/ending_scene | 45, only the last 0x30-object block differs | the target holds the pointer in v1 and the flag in a0 (mine a0/v1); the 45 needs an `(s8)` cast and duplicated expressions, a device, so no; farm permuter 47,837 iterations found nothing better than its start (1365) |
| `func_80123A64` | st1a/boss_and_shots | 1100 at 412 B -> 810 at 416 B (14 differing lines) | case 2's countdown loads `0x4e` before `0xc0` in the target (mine adds a nop and a load, +4 B); the target reads the owner's `f0F` with `lb`, mine `lbu`; `v0`/`v1` swapped in the last block; gcc folds `y - (r + 0x20)` unless split into a temp; farm permuter 61,174 iterations: 790 -> 220 only through a no-op `blk->wait++; blk->wait--;` pair, a device, so not used |
