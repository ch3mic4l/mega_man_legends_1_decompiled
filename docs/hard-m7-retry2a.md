# m7-retry2a: FUNCTIONAL retries in st06/st09/st0a/st08/st19, then st0f/st15/st16/st18/st1c/st1e (r1)

Step 0 on merge `ee12849b8` (master into swfix). The pool was every FUNCTIONAL function of st06, st09, st0a, st08 and st19, then
st0f, st15, st16, st18, st1c and st1e. A function was left out when its file is changed by another lane (farmhits, decomp, lane3,
lane4, lane6) or is on the brief's never-touch list (st06 `text_80107B94.c`, st08 `text_80102498.c`, st09 `text_801059D4.c`).
That left 30 functions (34 measured, minus 4 in the st08/st09 never-touch files); the other 54 pool entries sit in other lanes'
files.
Distances come from `tools/diff.py FUNC --nonmatching` after `make expected`, and count differing asm lines. Each verdict was
checked against the earlier rounds named below and the 11-01/11-02 rulings in `docs/lane-rules.md`. A form those rounds already
logged was not repeated. Result: no MATCH, no closer FUNCTIONAL body, and one ruling question (st08 `func_801082F0`).

| overlay | function | lines off | earlier rounds (`hard-m7-*.md`) | verdict |
|---|---|---|---|---|
| st19 | `func_80110630` | 1 | sweep86, smallasm1, stageasm4/22/39/41/47, stagesingle3 (farm jobs incl. yur2wcel) | unchanged: the jalr delay slot (`move a0,s0`); a goto form tried this round still gives 1 line; every closer farm hit is UB or a device |
| st09 | `func_8010DB84` | 1 | devsweep2, farmhits23, stageasm33/45/49/51/52/53/55, stagefam1, stagerule1 | unchanged: the last line needs `r + 0x348` held in s1 across `func_8004B414` for one use (D7; the 11-02 one-use pointer refusal) |
| st0a | `func_801029CC` | 3 | devsweep2, famport3, farmhits25, stageasm12/16/44/49/53/56, stagefam3, stagerule1 | unchanged: the 3 lines are relocations and jump targets only (`func_80101F80`, 644 B family F193, ahead of it in the unit is 640 vs 644 B); the C still holds a single-use `StgSub *` across calls (D7), as the devsweep2 ruling says; it is in the 388 B family of 6 (st05, st06, st0a, st0c, st10, st11), whose every matching path needs that single-use pointer (`docs/hard-m7-stagefam3.md:10`) |
| st08 | `func_80101604` | 3 | farmhits5/6, swarm31, stageasm10/25/33/49, smallasm2, stagesingle1 | unchanged: 0 only through `do { } while (0)` (device) |
| st08 | `func_801082F0` | 3 | sw29, sweep94, stageasm10/25/33/49, smallasm2, stagesingle1 | **question** (below): a named non-const `s32 lock_clear = ~2;` MATCHES; not committed |
| st08 | `func_8010A418` | 3 | families3, stagefam2, stageasm10/21/25/33/49/53, smallasm2, stagerule1, ptrorder | unchanged: the closest permuter output reads `pos.y` before writing it (UB) |
| st09 | `func_8010E94C` | 4 | devsweep2, farmhits23, functd7, stageasm33/49/52/53, stagefam2, stagerule1 | unchanged: D7 |
| st09 | `func_8010F8E8` | 4 | devsweep2, farmhits23, stageasm33/49/52/53, stagefam2, stagerule1 | unchanged: needs an early-read device |
| st09 | `func_8010D6EC` | 5 | devsweep2, ptrorder, farmhits23, functd7, stageasm11/33/45/49/53/55, stagerule1 | unchanged: D7 |
| st0a | `func_80101F80` | 7 | famport3, farmhits6, stageasm12/15/34/37/44/49/53/56, stagefam3, stagerule1, sweep100 | unchanged: 644 B family F193 (st05, st06, st0a, st0c, st10, st11; `docs/hard-m7-stagefam3.md:13`). The allowed defined-C form (typed `StgEffectStepTail`, shadow copy before its y subtraction) stands at 7 lines / 640 vs 644 B (`docs/hard-m7-stagerule1.md:399,409`): the gap is argument setup around the shadow-y update plus one missing nop. The only closer search outputs move the y subtraction across the overlapping shadow copy (a dependent store, not the 11-01 independent-store ruling) |
| st09 | `func_8010E248` | 8 | 18 earlier rounds (families3/18, stagefam1, stageasm1..55, nearmiss1, ...) | unchanged: the permuter's 0 needs `do { } while (0)` (device) |
| st16 | `func_80100A7C` | 14 | sw29, sweep86/92, smallasm1/2, stageasm20/29/46/51, stagesingle3 | unchanged: needs the player address held across `func_80100970` for one use (D7), plus the same parked-mask form as the question |
| st0f | `func_80101C4C` | 22 | devsweep2, famport3, functd7, stageasm26/46/49/51/53/55/56, stagerule1 | unchanged: D7 |
| st1c | `func_801010C0` | 22 | devsweep2, famport3, functd7, leftover1, stageasm26/46/49/51/53/54/55/56, stagerule1 | unchanged: D7 (twin of st0f `func_80101C4C`) |
| st0f | `func_80103A74` | 39 | devsweep1/2, stageasm26/46/51, stagesingle2 | unchanged: D7 |
| st08 | `func_8010B0A0` | 43 | families3, famport3, stageasm10/25/33/45/46/49/53/56, stagefam5, stagerule1, sweep100 | unchanged: register allocation; far from a match |
| st06 | `func_80103438` | 47 | devsweep2, farmhits17, stageasm6/27/39/41/47/48/50, stagesingle1 | unchanged: 708 vs 728 B; the closer forms need a mixed-view device |
| st08 | `func_801018CC` | 140 | farmhits24, ovlbig2, stageasm10/25/33/49/53, stagesingle1 | unchanged: far off |
| st19 | `func_8010FCD4` | 72 | farmhits14, smallasm2, stageasm4/22/39/41/47, stagesingle3, sweep94 | excluded: D4 plus an uninitialised output |
| st06 | `func_8010DD70`, `func_8010E234`, `func_80112F34` | MATCH with device | devsweep2, farmhits25, stageasm39/47, stagefam6, stagerule1 | unchanged: the committed FUNCTIONAL body MATCHES only through an overlapping-store device |
| st06 | `func_80112C9C` | MATCH with device | devsweep2, farmhits25, stageasm39/47, stagesingle1 | excluded: same device as above |
| st06 | `func_80105D20` | MATCH with device | devsweep2, stageasm39/47, stagesingle1 | excluded: needs a frame pad that no sibling covers (11-01 frame-gap ruling) |
| st09 | `func_8010A68C`, `func_8010BED8`, `func_80116104`, `func_801161E0` | MATCH with D7 | devsweep2, farmhits23, functd7, stageasm*, stagefam1/2/8, stagerule1 | unchanged: each MATCH needs D7 |
| st09 | `func_8011661C` | MATCH with D7 | devsweep2, farmhits23, functd7, stageasm33/49/53, stagerule1 | excluded: its sibling reads one field twice (still D7 under the 11-02 ruling) |
| st08 | `func_80108D18` | MATCH with device | devsweep2, famport3, farmhits1, stageasm*, stagefam5, stagerule1 | unchanged: needs a dead-init device |

## Question: st08 `func_801082F0` (case 0), a parked mask reused for a second record

The target loads the mask once (`li a0,-3`) and uses it in two `and`s, one on the player record (s1) and one on the stage
record (s0). The second `and` sits in the delay slot of the `j` to the shared exit. The FUNCTIONAL C clears the bit with
`pl->f00 &= ~2; rec->f00 &= ~2;`, which compiles to `andi 0xfd` twice (3 lines). These forms were tried:

- `s32 lock_clear = ~2;`, set once and never reassigned, used for both clears: **MATCH**.
- `const s32 lock_clear = ~2;`: GCC folds it back to `andi`, still 3 lines.

The 11-01 rule allows a named constant local the asm keeps in its own register ahead of a loop. If `const` breaks the match, a
comment says what the constant means. The 11-02 rule extends this to a value kept across a later test. Here the register
serves two stores, with no loop and no test. sw29, stageasm10, smallasm2 and stageasm25/33 refused the parked `~2` as D4, but
those rounds came before 11-01. Is a named non-const local with a comment allowed when the asm reuses the constant register for
a second store? The same form appears in st16 `func_80100A7C`, which still needs D7 anyway.

## Left

All 30 functions above stay FUNCTIONAL. `func_801082F0` waits on the ruling. The 54 pool entries in other lanes' files were not
examined (st06 `text_80106618.c`, `text_801142A8.c`, `text_80117290.c`; st08 `text_8010B248.c`; st09 `text_80111650.c`,
`text_801178B4.c`; st0a `text_80103168.c`, `text_80108794.c`, `text_8010F1F0.c`; st15 `text.c`; st18 `text.c`; st19 `text.c`,
`text_80107898.c`, `text_801106C4.c`, `text_80112D00.c`; st1e `text.c`, `text_80102AFC.c`; plus the never-touch files st06
`text_80107B94.c`, st08 `text_80102498.c` (`func_8010386C`, `func_80105F1C`) and st09 `text_801059D4.c` (`func_801088B0`,
`func_80109C94`)).
