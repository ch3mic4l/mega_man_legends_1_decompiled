# m7-sweep71 (decomp lane, r1): hard log

## st1a `func_8012C1C0` (104 B): register allocation, left `INCLUDE_ASM`

A pure 104 B step that fills a four-field block (the 4-byte rodata copy `StgBlob4` of `func_8012BB54` and a prototype are the only declarations it needs). The best hand form is 15 differing lines
(permuter score 395): register choices only. Four permuter runs (10 to 25 min, `nice`, -j8) reached a best score of 120 with a form that is not an honest MATCHING one (formlint would not accept it),
so no zero. A FUNCTIONAL form needs an overlay functest for a 104 B leaf; not made. The 395-score form is the place to start.

## The spawner trio: st13 `func_80108B70`, st14 `func_80104B38` (identical asm), st09 `func_801196C0` (the same pass with `count` in `fp`, but NOT the same stores: class 0x21, `f03 = k`, `f0C` the whole kind byte, the table at `4 * f03 + 8 * (s8)f0C`; corrected in m7-sweep73)

932 B each. Three hand drafts of the C, from the asm and the data layout of the `func_80108530` port, are 872 to 976 B and 167 to 181 differing lines against 932 B. Far past the point where the
permuter helps (it was not run on them); a new idea for the loop's shape is needed first. If one copy matches, the other two follow by the same text. Left `INCLUDE_ASM`.

## Family stops left to the families lane (`m7-families1`, coder3)

Copies of the st13 `func_80108530` GTE step: st09 `func_80119A5C`, st0e `func_8010CE08`, st1a `func_80125840`. Not converted here.

## main `func_8002DC84` (152 B): FUNCTIONAL

18 differing lines (148 vs 152 B), register choices only, with the original's 16-byte stack record and block copy; the function returns `arg0` (`move v0,a0`). The permuter (25 min, -j8) found
nothing better that is not a local read before it is set. FUNCTIONAL with `src/pc/functest/func_8002DC84.c` (412 checks, `v0` included; six hand mutants each fail it).

## Re-sweep (`ssweep.sh N`, 20,000 frames after the conversions below)

| stage | result |
|---|---|
| 2, 16 | none (frames 20000 reached) |
| 6 | SIGABRT `VectorNormal: the sum of squares is zero` (not a missing function) |
| 18 | SIGABRT `pc_ps1_fn: R4: 0x20001300 is not a function entry` |
| 8 | `main:func_8002DD1C` (76 B; done by lane 4 (master), my copy dropped in the r2 merge); then none (frames 20000 reached) |
| 9 | `st09:func_801196C0` (924 B, the spawner trio, above) |
| 14 | `main:func_80048D08` (164 B; done by lane 4 (master), my copy dropped in the r2 merge); then `st0e:Stg_row_spawn_walk` (700 B): a **family** of three (st0e `func_8010C968`, st13 `func_80108090`, st14 `func_80104058`, all still `INCLUDE_ASM`), left to coder3's `m7-families1` |
| 19, 20 | `st13:func_80108B70`, `st14:func_80104B38` (932 B, the spawner trio) |
| 26 | `st1a:func_8012C1C0` (104 B, above) |
| 29 | `st1d:func_801113A4` (936 B; hard since sweep70, 56 differing lines) |

`main:func_8002DD1C` and `main:func_80048D08` were the re-sweep's new stops; lane 4 converted both too (master `631386a7`, reviewed), so master's versions stand and my copies were dropped in the r2 merge.
