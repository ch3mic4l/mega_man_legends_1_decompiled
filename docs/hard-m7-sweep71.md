# m7-sweep71 (decomp lane, r1): hard log

## st1a `func_8012C1C0` (104 B): register allocation, left ASM

A pure 104 B step that fills a four-field block through `StgBlob4` (the 4-byte rodata copy of `func_8012BB54`). The hand forms with the same loads and stores, in the same order, are 15 differing
lines (permuter score 395 on the plain form; every difference is a register choice or the position of one `sll`). The permuter (four runs of 10 to 25 min at `nice -j8`) best was score 120, and
that form is not an honest MATCHING one (it reads a local that is never set, or splits the expression into scheduling-only temporaries that formlint rejects). A FUNCTIONAL form would need a new
overlay functest for a 104 B leaf: not worth it while the function has no caller test. Left `INCLUDE_ASM`; the C stays in this log's reach: the 395 form is the near-miss to start from.

## The spawner trio: st13 `func_80108B70`, st14 `func_80104B38` (identical asm), st09 `func_801196C0` (the same function with `count` in `fp`)

932 B each (st09 differs in one register). Three hand drafts of the C, from the asm and the sibling spawner handlers (the `func_80108530` port of the previous sweep gave the data layout), come out at 872 to 976 B
and 167 to 181 differing lines against 932 B: the first third of the function (the loop over the free slots and the record set-up) matches, then the fixed-point angle step and its table reads
schedule the other way round; the pointer walk over the slot array is strength-reduced by the compiler into a second induction variable that no source form of the loop tried (index, pointer, `do`/`while`,
count down) reproduces. Over 100 differing lines is the point where the permuter cannot help (it ran on the 167 form for 20 min: best 140). The trio is one family of three (st13, st14 identical; st09 one register):
if one copy is ever matched, the other two follow by the same text. Left `INCLUDE_ASM`.

## Family stops left to the families lane (`m7-families1`, coder3)

`tools/families.py` lists these as copies of a function already converted or in progress there; not converted here: st09 `func_80119A5C`, st0e `func_8010CE08`, st1a `func_80125840`
(each the st13 `func_80108530` GTE step).

## main `func_8002DC84` (152 B): FUNCTIONAL

18 differing lines (148 vs 152 B) on register choices (the 0xFFFFFF mask lands in a2 where the original has it in a0; the table pointer in a0 where it has t0), with the same 16-byte stack record
and block copy as the original. The permuter (25 min at -j8) found nothing better that is not an unset local. FUNCTIONAL with `src/pc/functest/func_8002DC84.c` (412 checks; six hand mutants each fail it).
