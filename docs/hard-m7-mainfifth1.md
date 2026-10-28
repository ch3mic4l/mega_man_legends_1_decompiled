# m7-mainfifth1 (lane 1, r1): six main FUNCTIONALs of 996-1,152 B

Figures: `tools/diff.py FUNC --nonmatching` (differing lines include reloc-only `i` lines). Size = the expected object's symbol size.

| Function | Unit | Size | Figures | Blocker |
|---|---|---|---|---|
| `func_80058F18` | `game_800485E4` | 996 B | 988 B built, 21 lines (was 940 B, 54 lines): the cursor byte read as `(s8)(u8)`, byte store before the repeat-counter store, edge branches store `b71` before `hBC = 0` | the original computes the `sll`/`sra` operand of the cursor compare at the end of each scroll path (delay slot of the edge jump; between the `sh` and the `sb` of the held path); the shared join of any C form puts it after the stores. No farm run (21 lines > 8). |
