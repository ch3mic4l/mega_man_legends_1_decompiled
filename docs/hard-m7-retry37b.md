# m7-retry37b r1: 17 "allowed device, not byte-identical" rows (lane6)

Pool: class `refused-allowed-class-not-bi` of `functriage3.tsv` (70 rows), ranks 21-70 by asm size. Lane1's m7-retry37a takes the 20
smallest. Two readings of its 20 were dropped: the plain 20 smallest, and the 20 smallest whose files no open branch touches.
Rows whose source file holds one of those were dropped too, which leaves 17 rows. The open-branch skip follows `docs/lane-rules.md`:
the section rule with `tools/branchclash.py` after each commit. The file-level skip would leave only 4 rows.

"In place" means the stock FUNCTIONAL body compiled for the PS1 (`tools/diff.py FUNC --unit U --nonmatching`, linked ELF), given
as differing lines / score and built / original size. Farm permuter runs used `tools/permute_farm.py --time 25m --cores 8 --where
nfs`, one job at a time.

| rank | unit | function | device form (triage) | in place | measured forms / permuter | result |
|---:|---|---|---|---|---|---|
| 56 | main | `Effect_draw_radial_lines` | carry-temp (D9) | 22 / 131, 928 / 928 B (stack slots of `step` and the arm pointer swapped) | `amplitude` declared before `step`'s set: 16 / 101; `step` at function scope as well: only relocation names, byte-identical. Dropping the `jitter` temps: 205 (932 B) / 185. Permuter md78l1nc cancelled once the match was found | **MATCHING** (928 B), `6ca31004d`; functest retired |
| 61 | st1d | `func_80111D78` | one-use pointer (D7) | 25 / 275, 1252 / 1248 B: 3 real lines, group 1's `li s3,1` (i = 1) is not stolen into the `beq` delay slot | `for (i = 1; ...)` after match/off: 4 real lines, 1248 B (as m7-retry33b). Own counter `j` for group 1: ties. `u8`/`s16 i`: 60 / 82 lines. `u8` done flags: 9. `s32 match`: 13. Comma form in the test: 4 lines, 1252 B. Permuter mdet76pp: 1,500 s, 9,050 iterations, nothing better than the start | FUNCTIONAL: the delay-slot steal needs s3 to be dead on the `bne` to the x-loop tail, and no measured form gets that |
| 23 | st19 | `func_8010B64C` | frame-sibling | 25 / 1213, 428 / 424 B: `heading` is rematerialised from memory (`lhu 0xe4`) instead of being held in a1 | `s32` heading 1762 (404 B), `s32` facing 1428, `abs()` folded 1203, first read as its own local 1183, `(u16)` reads in each branch 1203. Permuter mebq9b1a: 1,501 s, 58,584 iterations, best 580 only with a `u32 new_var` copy of `route->heading` (a refused copy temp, as in m7-frc2) | FUNCTIONAL (1183 best honest form, not committed: no match) |
| 51 | st17 | `func_80111780` | frame-sibling (D9) | 86 / 2153 (764 B family) | Permuter mh9z4l70: 1,500 s, 29,351 iterations, best 975 only by carrying `v.vz` in the `red` local across the packet stores (`red = v.vz; ... packet[4] = red;`), the refused carry temp across a store (11-02) | FUNCTIONAL: register allocation of the walker and packet pointers (s3/s4, s0/s1) |
| 48 | st19 | `func_8010ABC0` | frame-sibling (D9) | 106 / 2315 | not permuted (time box); same family as `func_80111780` | FUNCTIONAL |
| 49 | st0b | `func_80110540` | frame-sibling (D9) | 110 / 2340 | not permuted (time box); same family | FUNCTIONAL |
| 50 | st0a | `func_80110D60` | frame-sibling (D9) | 110 / 2340 | not permuted (time box); same family | FUNCTIONAL |
| 39 | st17 | `func_801114E4` | frame-sibling (D9) | 94 / 3249, 676 / 668 B | not permuted (time box); register allocation and packet stores across the body | FUNCTIONAL |
| 36 | st19 | `func_8010A924` | frame-sibling (D9) | 94 / 3249, 676 / 668 B (identical asm to `func_801114E4`) | not permuted (time box) | FUNCTIONAL |
| 37 | st0b | `func_801102A4` | codegen | 164 / 11095, 656 / 668 B | not permuted (time box) | FUNCTIONAL |
| 38 | st0a | `func_80110AC4` | frame-sibling | 164 / 11095, 656 / 668 B | not permuted (time box) | FUNCTIONAL |
| 32 | main | `func_80061E0C` | frame-sibling | 90 / 3661, 552 / 540 B | not permuted (time box); frame 0x28 against 0x18 (m7-retry32a) | FUNCTIONAL |
| 58 | main | `func_8006430C` | frame-sibling | 120 / 3188, 1056 / 1040 B | not permuted (time box) | FUNCTIONAL |
| 55 | main | `func_80037FB4` | frame-sibling | 106 / 6176, 908 / 880 B | not permuted (time box) | FUNCTIONAL |
| 63 | main | `func_80034EB8` | frame-sibling (D5) | 173 / 7411, 1420 / 1444 B | not permuted (time box) | FUNCTIONAL |
| 52 | main | `func_8003A918` | codegen | 122 / 8694, 808 / 780 B | not permuted (time box) | FUNCTIONAL |
| 70 | support | `func_801D9C74` | frame-sibling (D10) | 574 / 20384, 2864 / 2920 B | not permuted (time box) | FUNCTIONAL |
