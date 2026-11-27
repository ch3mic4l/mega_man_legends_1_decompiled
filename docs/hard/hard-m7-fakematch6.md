# m7-fakematch6: the remaining style-only FAKEMATCH rows (swfix, 2026-11-17)

Re-measured with `tools/functriage.py --measure -j 12` on the merged tree (570 FUNCTIONAL, 98 MATCH as written). Every MATCH row
outside the D7 class (left to m7-fakematch5 on farmhits) was read for UB-class casts and for its device. The F354 and carry-temp
estimates of m7-fakematch1 item 5 were mostly taken by m7-fakematch2/3 (the Stg_entry_setup F354 family x10; the carry-temp rows
there hold UB-class forms); the rows below are what was left, with the D10-comment set. A promotion keeps the body as it was (the
`#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper dropped, the marker added, a D10 comment reworded); `make check` green; functest kept.

| unit | function | B | result | device / reason |
|---|---|---:|---|---|
| st0c | `Stg_entry_setup` | 464 | FUNCTIONAL (back from FAKEMATCH, m7-fakematch6fix r1) | the F354 early pointer, plus the never-used `entry` local of the FUNCTIONAL body: kept unchanged as the rule asks, devicelint flags it D5 (unused-local), which the F354 marker does not accept and no FAKEMATCH class covers; open question: may a FAKEMATCH drop an unused local that emits no code? |
| st17 | `func_80108040` | 748 | FAKEMATCH (m7-fakematch6), `addr-across-call` | the scene record's address held across the calls to its f09/f10 reads (refused 11-09, st19 `func_80113548`) |
| st17 | `func_80109334` | 1000 | FAKEMATCH (m7-fakematch6), `addr-across-call` | as st17 `func_80108040` |
| st06 | `func_80114988` | 352 | FAKEMATCH (m7-fakematch6), `frame-pad` | `pad[4]` between the SVECTOR and the VECTOR, no same-file sibling (11-07) |
| st05 | `func_80110214` | 304 | FUNCTIONAL | `countdown++` then `--` (D2, cancelling operations): no FAKEMATCH class |
| st00 | `func_801164A8` | 432 | FUNCTIONAL | UB class: the MATRIX at +0x18 set by `u32` word stores over its `s16` halfwords (as st02 `func_80105AB8`), besides `pad[8]` |
| st06 | `func_80105D20` | 2296 | FUNCTIONAL | UB class: `*(u32 *)&rec->f38`, a word read over the StgPos halfwords (cast-read), besides `pad[4]` |
| st0b | `func_8010179C` | 200 | FUNCTIONAL | UB class: the cast word read of +0x24 (m7-fakematch3 D10 list) |
| main | `func_8002DD1C` | 76 | FUNCTIONAL | the local-pair record copy (refused 11-02): no FAKEMATCH class |
| main | `func_80037CD8` | 648 | FUNCTIONAL | the in-loop `roff` temp (Frame R3, refused 11-11): no FAKEMATCH class |
