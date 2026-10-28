# m7-mainfifth1 (lane 1, r1): six main FUNCTIONALs of 996-1,152 B

Figures: `tools/diff.py FUNC --nonmatching` (differing lines include reloc-only `i` lines). Size = the expected object's symbol size.

| Function | Unit | Size | Figures | Blocker |
|---|---|---|---|---|
| `func_80058F18` | `game_800485E4` | 996 B | 988 B built, 21 lines (was 940 B, 54 lines): the cursor byte read as `(s8)(u8)`, byte store before the repeat-counter store, edge branches store `b71` before `hBC = 0` | the original computes the `sll`/`sra` operand of the cursor compare at the end of each scroll path (delay slot of the edge jump; between the `sh` and the `sb` of the held path); the shared join of any C form puts it after the stores. No farm run (21 lines > 8). |
| `func_8003AD14` | `game_80037534` | 1068 B | 1068 B built, 57 lines (score 312); best pairing in `hard-m7-lane6.md` is 47 lines (score 262). This round: reading `Game_stage[0]` into `grp` before `stage` gave 1060 B, 63 lines (score 729), worse | the original keeps `stage` in the slot at sp+0x58 and `grp` at sp+0x50, and the table loop's key pointer in s2 with `k` in s3; every C order of the two locals gives the reverse slots and swaps s2/s3, and the walk's outer counter lands in s5 instead of s3. No farm run (57 lines > 8; two earlier runs found nothing usable). |
