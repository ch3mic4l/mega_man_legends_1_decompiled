# m7-bytepair3 (lane 4, r1, 2026-11-17): the 20 devicelint hits of retrolint3 in MATCHING C

The 14 D16 word stores through a record-word pointer in st00 `text_80111718.c` and the 6 bare global cast reads (`*(T *)ARRAY`) found by m7-retrolint3
items 4 and 7 went to the pair macros (`include/ps1ops.h`), byte-identical and MATCHING, except the one row below.

| Function | Unit | Size | Site | Why no macro form | Tier | Lever |
|---|---|---|---|---|---|---|
| `func_80060DB8` | main `game_8005ECE0.c` | 0xAC B | `*(u16 *)Moji_scenario_short_list` (`lhu %lo(Moji_scenario_short_list)`) compared with the snapshot's halfword +8 | `Moji_scenario_short_list` is one 3-byte array (the scenario-flag list bytes `Moji_scenario_short_list..D_800B5602`); `PS1_GET_BYTE_PAIR_HALF(Moji_scenario_short_list[0], Moji_scenario_short_list[1])` builds byte-identical, but devicelint D16 accepts only `X` or `X[0]` of two adjacent byte objects (ruling 2026-11-10 question 31, `m7-rul31a`), and `D_800B5601` has no symbol of its own | FUNCTIONAL (`#ifdef NON_MATCHING`, the macro form as the PC body; `INCLUDE_ASM`; functest `src/pc/functest/func_80060DB8.c`) | a ruling that two adjacent constant-index elements of one byte array (`X[2k]`, `X[2k+1]`, inside its declared or known extent) are real byte fields for the read macro; then devicelint learns it and the function goes back to MATCHING unchanged |

The demotion adds the INCLUDE_ASM's two `%hi/%lo` references (`Moji_scenario_short_list`, `D_800B5602`) to the shift census: `config/shift_acknowledged.us.yaml`
`game_8005ECE0.c.o` abs-sym.bss 50 -> 52, set by hand (a full `tools/absrefs.py --update` would also lower unrelated entries).
