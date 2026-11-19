# m7-cgen2a r1

The eight codegen rows started FUNCTIONAL at `39b7339af6a613d4db8f50b026e420c208b3367e`. The brief's two-part branch check found no qualifying change to a pool file on `decomp`, `lane3`, `lane6` or `swfix`. The `lane1` ref was absent locally.

Scratch measurements use the unit's normal PS1 compiler flags and compare its address-resolved function with the expected object. The figures are differing lines / score and compiled / target bytes. The frame step additionally passed the normal linked comparison after both the promotion and the rename.

| Unit and function | Starting figure | New form and result | Disposition |
| --- | --- | --- | --- |
| main `func_80015DB4` | 18 / 300, 308 / 308 B | Read the byte selector once after the frame callbacks, hold its value in a `u32` local and form the last word by subtracting one from the flat array's bank-end pointer. Scratch showed 10 / 50, 308 / 308 B, from same-unit call offsets. The full `GameDB` layout and flat word array gave a linked MATCH on the final `Game_step_frame` form. | MATCHING, 308 B |
| main `func_80062028` | 60 / 3495, 252 / 240 B | Skip before the packet writes on the invisible path, 54 / 4855, 244 / 240 B. An F1 block at the packet length store gave 61 / 2950, 256 / 240 B. Setting the tag with the next pointer and storing the texture before the dimensions gave 64 / 2755, 256 / 240 B. The constants and digit-loop register pressure still differ. | FUNCTIONAL |
| main `func_8002C794` | 64 / 2170, 304 / 312 B | Moving the height store into the choice arms gave 26 / 930, 312 / 312 B with the inherited count view. Using the real count and reading its representation through character bytes gave 70 / 3270, 316 / 312 B. Using the actual queue member stores with the latter read gave 70 / 4679, 268 / 312 B. The near probe retained the overlapping count view. | FUNCTIONAL |
| main `func_8002C8CC` | 47 / 1858, 320 / 324 B | One F1 block at the post-probe height store gave 28 / 1010, 324 / 324 B with the inherited count view. The real count with a character-byte read gave 52 / 2603, 332 / 324 B. A signed floor comparison gave 44 / 1988, 328 / 324 B. The earlier scalar-only near seed in [m7-retry35b](hard-m7-retry35b.md) changes the fixture's overlap behavior. | FUNCTIONAL |
| main `func_80067E6C` | 76 / 3285, 372 / 396 B | Direct `Rec16` member stores with independent ROM and destination indices gave 91 / 3840, 388 / 396 B. A pair counter gave 88 / 3355, 388 / 396 B. Independently advancing the source pair pointers gave 93 / 5745, 356 / 396 B. Per-slot aggregate initialization widened the gap to 118 / 10946, 504 / 396 B. | FUNCTIONAL |
| main `func_80061A2C` | 111 / 7778, 528 / 548 B | Reusing computed corner coordinates gave 116 / 6993, 528 / 548 B. A common UV base gave 118 / 7013, 524 / 548 B. Saving the last packet before advancing the cursor gave 108 / 8049, 548 / 548 B. The compiler still folds packet addresses into fixed offsets where the target advances a live cursor. | FUNCTIONAL |
| st05 `func_80116A2C` | 25 / 1351, 356 / 324 B | Four typed volatile reads before the four typed writes gave 23 / 1510, 336 / 324 B while preserving the snapshot. A two-block typed snapshot gave 29 / 1805, 332 / 324 B. Using the existing `StgRec` fields for the snapshot and support area and storing the scale directly gave 54 / 2585, 340 / 324 B. The earlier direct aggregate assignment in [m7-retry39a](hard-m7-retry39a.md) has partially overlapping source and destination at the fixture placement. | FUNCTIONAL |
| st09 `func_80114A18` | 3 / 65, 836 / 836 B | Delaying the own-position setup until after the init stores gave 3 / 210, 836 / 836 B. One F1 around the player position setup gave 9 / 195, 836 / 836 B. The initial address setup order still differs. | FUNCTIONAL |

## Farm searches

The searches use the permuter's own score. The scheduler places the eight-core workers. Each search has a 600-second worker cap and a 1,800-second client deadline. Both queue functions' nearest probes use the inherited overlapping view. Their measured scalar forms that preserve the overlap are outside the near-seed window.

| Function | Job | Permuter seed → best | Result |
| --- | --- | ---: | --- |
| `func_80114A18` | `nk2wng5c` | 70 → 70 | The stock body remained the best seed after the new scratch trials. The worker reached the cap at 29,114 iterations. |
| `func_80116A2C` | `nkmlqlba` | 805 → 410 | The worker reached the cap at 9,612 iterations. The best output wrapped the tail from the snapshot reads through the final calls in one F1 block and retained the inherited support view. Its instructions still differed. |
