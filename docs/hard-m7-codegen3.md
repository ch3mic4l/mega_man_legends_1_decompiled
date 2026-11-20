# m7-codegen3: census codegen rows, nearest first

BASE `60abe89a1f9d6f3ba38e10c6390b12ab3ab3d248` (step 0's `git merge --no-edit master` was a no-op: `decomp` already held master).
Pool: the 16 `codegen` rows of `docs/hard-m7-functriage4.md` nearest by figure. Figures are `tools/diff.py --nonmatching --unit U F`
(differing lines / score / current:target bytes) on this tree unless a linked `make check` is named.

## Rows

| Function | Start | Best measured | Result and reason |
|---|---|---|---|
| st05 `func_80115430`, `func_801157E4` (identical asm, 948 B each) | 38 / 900 | 0 lines: linked `make check` byte-identical (251 files) | **FAKEMATCH (parked-const, edited body)**. The farm permuter (job ocmi1quc) found the last line: `func_80115E98` returns a word (the steppers compare the returned register and keep its unextended copy), retyped in its own commit. Hand forms: a `-1` local reused for the squared distance (the parked constant, no loop), the link test through the route's row, the old direction read before the new one is stored, `STG_SET_BYTE_PAIR` for the state pair. Functest rows `st05_func_80115430` (copy 0) and `st05_func_801157E4` (copy 1), 2,331 checks each. |
| main `func_8002CBDC` | FUNCTIONAL | 0 lines: linked `make check` byte-identical (251 files) without the four `v[i].pad = 0;` stores (or with `PS1_RESIDUE`) | **FUNCTIONAL** (rule question). The pads are read only by LWC2 into VZ0..VZ2, whose upper halves the GTE drops. Dropping the stores is an unset member read, and the 11-16 unwritten-pad ruling covers only a callee's block copy of one member, so the form is not taken without a ruling. |
| st0a `func_8010B444` (family: st11 `func_80106D00`, st0c `func_801083C4`, st10 `func_801080E8`) | 6 / 30 | 6 / 30 | **FUNCTIONAL**. The tail stores go through a0 in the target, through s0 in every form. Four hand forms (pointer reload, temp order, split stores, re-read) gave no gain; the farm permuter (job oar5lr4w, 1,500 s, 78,935 iterations) found nothing under 30. st03 `func_8010B444` is a different function. |
| st1a `func_8011C080` | 36 / 445 | 17 / 325 (with a parked `1` for the shift and the return: a device); 23 / 375 with the honest early read of `D_80132ECC` alone | **FUNCTIONAL**. A t1/t2 swap of the choice against `weightSum` and where `D_80132ECC` is read. Declaration orders, if/else and ternary forms, the pair macro and sum-init forms gave no gain; the farm permuter (job od64ji3p, 1,500 s, 211,385 iterations) found the early read and the parked `1` (permuter score 120), which still leave 17 lines. |
| main `func_80027D94` | 31 / 1360 (464:484 B) | 25 / 1650 (456 B, an indexed `rec[i]` loop) | **FUNCTIONAL**. The target keeps three induction variables (the index cursor, `p`, `p + 4`) and places the frame first; no allowed form builds them. |
| main `func_80017734` | 38 / 4320 | not attempted | **FUNCTIONAL**. Hand-written assembler (retry31a): no C source builds it. |
| st02 `func_8010348C` (family: st02 `func_80102ADC`, st00 `func_8010C6B8`) | 46 / 3693 | 46 / 3693 | **FUNCTIONAL**. The best known form, 20 lines (swfix14), needs refused devices; far. |
| shl_0d `func_800D8D08` | 45 / 443 | 45 / 443 | **FUNCTIONAL**. A saved-register rotation (s0/s1/s2); declaration orders gave no gain, and the body's byte-offset casts leave no allowed form to try. |
| st1a `func_80121968` | 45 / 2325 | 45 / 2325 | **FUNCTIONAL**. The target forms `+0x88`, then adds 4: only a fabricated prefix view builds it (not allowed). |
| st06 `func_80103438` | 47 / 925 | 47 / 925 | **FUNCTIONAL**. The target mixes absolute `D_800B51B0 + 8 / + 9` stores with the s2 pointer to the same record, a form `plwork.h` refuses. |
| main `func_8005D39C`, `func_8005AB78`, `func_80051F08`, `func_8005CCF4` (`src/main/game_800485E4.c`) | n/a | n/a | **Excluded: branch-changed.** Lane 6 changes this file. |
| st1a `func_80103ECC` (`src/ovl/st1a/text_80103CB8.c`) | n/a | n/a | **Excluded: branch-changed.** Lane 6 changes this file. |
