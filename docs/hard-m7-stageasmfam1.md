# m7-stageasmfam1: four st05/st06/st08 families (lane3)

Range base: `c04ab21d4`. Figures are `tools/diff.py --nonmatching` on the base tree after `make expected` (differing lines, built/expected size,
score). ASM means no committed C to measure. Rulings: the 2026-11-01/11-02 matching-form rulings in `docs/lane-rules.md`.

## Step 0: census

| Family | Members and base figures | Earlier rounds (best line, forms, permuter) | Named blocker | Does an 11-01/11-02 ruling allow it? |
|---|---|---|---|---|
| 396 B | st05 `func_80121314` FUNCTIONAL 23 lines, 388/396 B (score 910); st06 `func_8011CA58` FUNCTIONAL 66 lines, 300/396 B (score 5548); st08 `func_80109FBC` ASM | families3:41 (if/else-if chain on `dir`, 20 lines, 392/396 B, permuter 12 min best 395 only with a `do {} while (0)` and an `s8` sign copy: devices); stagefam2 (typed `StgSubCCCell`, 27→23 lines) | the target keeps `sin << 13` in one register and loads `f24` before `f1C` in the `dir == 0` arm; 8 B short | Possibly: "unobservable reordering of field reads" (11-02) covers the `f24`/`f1C` load order if the C order can follow the asm. |
| 456 B | st05 `func_8012114C` FUNCTIONAL 23 lines, 452/456 B (score 460); st06 `func_8011C890` ASM; st08 `func_80109DF4` ASM | families9:45 (16-line draft, two 20-min farm runs: 455 and 130 via device temps); sweep95 (st06 copy 26 lines, 10-min farm best 380); stagefam2 (widening/parity variants 26–42 lines) | register choice of `x`/`z` and of the `dir` reload; position of `z - 0x41` in the f18 arm; 4 B short (tail) | Yes for the forms tried here: a single return value (`ret`), typed sub-record pointer with many field uses (10-26/11-02), no new device needed. |
| 572 B | st05 `func_8012A16C` FUNCTIONAL 41 lines, 572/572 B (score 635); st06 `func_8011A59C` ASM; st08 `func_8010F6C4` ASM | families12:29 (34-line draft, register naming and two load orders; `m`/`ca` as `s16`); families9, stageasm3; three earlier farm searches | register allocation (`ax`, `ca`, `cb`, `m`, `sub`) and two `mflo`/`lh` load orders | Partly: 11-02 "unobservable field reorder" for the `lh 0x10`/`lh 0x44` order; the register allocation has no ruling. |
| 720 B | st05 `func_801214A0` FUNCTIONAL 59 lines, 716/720 B (score 2175); st06 `func_8011CBE4` ASM; st08 `func_8010A148` ASM | families9:42 (119 lines, 700/720 B, 30-min farm 2295); sweep100:52; stagefam2 excluded it (frame dead end) | an unused 32-byte frame; the parameter copied to `a2` and the record read through it | No: 11-01 allows a frame gap only through a sibling-shared slot, and this function has no sibling to share it with. |

Order of work (smallest gap first): 456 B (23), 396 B (23, but 8 B short), 572 B (41), 720 B (59).
