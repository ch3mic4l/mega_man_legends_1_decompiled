# m7-sibdemote1: frame-gap sibling in another file

Task m7-sibdemote1 r1 (2026-11-08, lane decomp, base `f9f91d310`). The user ruled on 2026-11-07 that a frame gap may cite a
sibling only when the sibling is in the same source file (`docs/lane-rules.md`). Both functions below were MATCHING with a
dummy frame local whose only covering sibling, `func_8003EEC0`, is in `game_8003BE40.c`; they are FUNCTIONAL again. The C
keeps its form without the dummy local and differs from the asm only in the frame size. `Contact_move_target` (sibling
`func_8004BDC8`, same file) stays MATCHING.

| Function | File | Figures (`tools/diff.py --nonmatching`) | Reason | Functest |
|---|---|---|---|---|
| `func_800433FC` | `src/main/game_800426F8.c` | 8 lines, score 154; frame 0x20 (C) vs 0x38 (asm), unused slot sp+0x10..0x27 | frame-gap sibling `func_8003EEC0` in another file (game_8003BE40.c), user 2026-11-07 | `src/pc/functest/func_800433FC.c` (existing) |
| `func_80030D30` | `src/main/game_8002D004.c` | 17 lines, score 124; frame 0x38 (C) vs 0x40 (asm), unused slot sp+0x1C..0x27 | frame-gap sibling `func_8003EEC0` in another file (game_8003BE40.c), user 2026-11-07 | `src/pc/functest/func_80030D30.c` (existing) |
