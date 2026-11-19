# m7-retry36c r1 codegen retries

The 20 FUNCTIONAL bodies cover 15,104 target bytes. The merged baseline was
`4da81a3bdb5ed084b480e75956942bb3dd9234f4`. All 20 remain FUNCTIONAL with their fixtures.
The MATCHING and FAKEMATCH gains were both zero.

Each entry gives differing disassembly lines, diff score and candidate size in bytes.
The unchanged column gives candidate and original size and uses the normal address-resolved
PS1 link. Alternate figures use the unit's compiler flags and stock linked addresses unless
labelled as normal-link figures. Each row also has a normal-link alternative below.

| Unit | Function | Unchanged linked | Forms measured | Prior evidence and result |
|---|---|---:|---|---|
| main | `func_8004EF90` | 87 / 4895, 428 / 448 B | Caller halfword array, separate array updates, local widths from live bounds and split bounds checks tie stock. | `hard-m7-cgen1a.md:138`, `hard-m7-mainrule1.md:157`. The diamond test still differs in offset scheduling and register allocation. The R7 division ruling does not cover this residue. FUNCTIONAL. |
| main | `func_80035724` | 17 / 1000, 432 / 452 B | Signed HP 30 / 1003, 436 B. Exclusion switch 30 / 2235, 460 B. Grouped source coordinates 25 / 1765, 400 B. | `hard-m7-retry19b.md:25`, `hard-m7-solsw99.md:600`. The arm tails cross-jump. No qualifying same-file witness supports the unused frame slot, and the earlier volatile return type changes the callee's ABI. FUNCTIONAL. |
| st03 | `Stg_intro_step` | 50 / 1073, 440 / 472 B | Explicit first-player address, one flag read in the inner branch and reversed scene guard all tie stock. | `hard-m7-retry13a.md:55`, `hard-m7-solsw61.md:106`. The earlier score-zero family form adds a parked zero to the turn. The named loop constant rule does not cover that arithmetic. FUNCTIONAL. |
| st10 | `Stg_intro_step` | 50 / 1073, 440 / 472 B | The same three changes tie stock in this overlay. | `hard-m7-retry13a.md:55`, `hard-m7-solsw56.md:159`. Same refused parked zero. FUNCTIONAL. |
| st12 | `func_80105DA0` | 50 / 1073, 440 / 472 B | The same three changes tie stock in this overlay. | `hard-m7-retry16d.md:53`. Same refused parked zero in the heading arithmetic. FUNCTIONAL. |
| st1b | `Stg_intro_step` | 50 / 1073, 440 / 472 B | The same three changes tie stock in this overlay. | `hard-m7-retry16d.md:53`. Same refused parked zero in the heading arithmetic. FUNCTIONAL. |
| st17 | `func_80114060` | 62 / 3299, 472 / 496 B | Defined packed UV words 64 / 4479, 504 B. Direct scene test with those words 80 / 4989, 476 B. Advancing angle cursor with those words 76 / 5188, 496 B. | `hard-m7-retry8b.md:24`. `hard-m7-stagesingle3.md:116` records the D4 parked zero and the original's unwritten `pos.w`. The packet consumes that halfword, beyond the unused-padding exception. The defined zero was a codegen probe. FUNCTIONAL. |
| main | `func_800414F0` | 39 / 1742, 596 / 604 B | Defined unsigned shift setup, with and without explicit high-half extraction, 42 / 2342, 596 B. Sequential vector member assignments 42 / 2346, 596 B. | `hard-m7-solsw50.md:62,86`. Loop register allocation and load scheduling still differ. No permission to hoist independent loads solely for scheduling. FUNCTIONAL. |
| st11 | `func_801007CC` | 7 / 285, 640 / 644 B | Named shadow pointer and compound subtraction tie stock. Direct field via the generic actor 16 / 1012, 640 B. Adjusted separate local 26 / 1203, 672 B. Individual halfwords 17 / 1870, 636 B. An early return for the shadow guard, explicit halfword delta and named state read after the store tie stock. | `hard-m7-retry16d.md:39`, `hard-m7-retry13b.md:22`. The 11-03 ruling refuses the historical reload block around the shadow Y adjustment. Farm job `m4mniet5` ran on newfarm (8 cores, 30 min, 49,118 iterations). Its best score was 240. The three saved candidates at that score move the shadow Y write after the `func_800341BC` call, into the earlier animation branch, or before the shadow guard and copy. All change the write's behavior. FUNCTIONAL. |
| st1a | `func_8011BDD8` | 114 / 4665, 632 / 680 B | Unsigned sample-window test 118 / 5040, 628 B. Typed age read after allocation 116 / 5531, 620 B. Separate saturation branch 124 / 5948, 624 B. | `hard-m7-solsw66.md:104`. The allocator can change age, table and source. Keep the post-call reads and the full-width delta. FUNCTIONAL. |
| main | `func_80049470` | 104 / 3617, 768 / 764 B | Exact vector-helper prototype 104 / 3617, 768 B in the normal link. Direct flag mask 106 / 3627, 768 B. Callback index without the redundant high mask and a negative guard each 107 / 3832, 768 B. | `hard-m7-solsw1.md:114`, `hard-m7-retry11b.md:142`. The range guard still bounds the indirect table access; callback and result registers differ. FUNCTIONAL. |
| st05 | `func_8011B0B4` | 20 / 440, 788 / 792 B | Shared local for the state heights 16 / 710, 792 B in the normal link. Separate complete height cases 23 / 500, 800 B. Separate X/Z reads with post-branch height 16 / 900, 792 B. Caching the height across the no-impact path 26 / 1023, 792 B. Unsigned decrement ties stock. Direct state-5 assignment 32 / 725, 788 B. Fixed-point words from the just-assigned constants 48 / 2000, 776 B. Whole counter check 33 / 925, 788 B. Unsigned equality 36 / 1035, 784 B. | `hard-m7-solsw58.md:96`, `hard-m7-solsw42.md:69`. The state-5 parked constant remains outside the 11-01 named loop constant rule. FUNCTIONAL. |
| st19 | `func_80104124` | 140 / 4466, 888 / 912 B | Early countdown return 129 / 4729, 876 B. Ternary side 141 / 4676, 888 B. Shifted word-slot index and explicit child delay guard tie stock. | `hard-m7-solsw69.md:129`. Reload the child after stores or calls that can alias it. The alternative control flow still differs. FUNCTIONAL. |
| main | `func_800272D0` | 137 / 6085, 908 / 936 B | Unsigned UV limit 141 / 6115, 908 B. Shared texture-page calculation 159 / 8470, 896 B. Existing `POLY_FT4` fields 162 / 9140, 952 B at stock addresses and 158 / 9110, 952 B in the normal link. | `hard-m7-retry35b.md:11`. The display-buffer address word is already declared. Complete packet fields still miss on register allocation and the scheduling of stores before the UV rejection points. FUNCTIONAL. |
| main | `func_8002E3D0` | 214 / 14197, 992 / 984 B | Named corner indices 212 / 12887, 992 B. Separate projection loop epilogue 214 / 13258, 988 B. Prefix face counters tie stock. | `hard-m7-solsw97.md:144,176`. GTE setup and register scheduling differ. The indexed scratch regions overlap, so an invented array boundary would exclude live indices. FUNCTIONAL. |
| main | `func_80046B34` | 52 / 1790, 1032 / 1028 B | Ternary count caps 64 / 1855, 1032 B at stock addresses and 52 / 1790, 1032 B in the normal link (ties unchanged). Byte-sized spec fields 65 / 2554, 1028 B. Local random adjustment 192 / 4524, 1024 B. | `hard-m7-solsw97.md:104,188`. The count clamps and PRNG/trig register lifetimes still differ. Calls retain their order. FUNCTIONAL. |
| main | `func_8002EA50` | 64 / 2225, 1096 / 1088 B | Ternary player slot 67 / 2440, 1096 B. Loop increment in the header and zero-place guard each 66 / 2225, 1096 B at stock addresses. Loop increment in the header ties unchanged in the normal link (64 / 2225, 1096 B). | `hard-m7-retry19c.md:26`, `hard-m7-solsw97.md:205`. The spawn cases still differ in allocation-result and pose-store scheduling. No frame or record extent inferred from a register choice. FUNCTIONAL. |
| main | `func_800497CC` | 87 / 1097, 1120 / 1112 B | Exact vector-helper prototype 87 / 1097, 1120 B in the normal link. Typed cell, chain and box 87 / 1097, 1120 B. Direct mask 91 / 1587, 1120 B. Countdown in subscript 82 / 1925, 1112 B. | `hard-m7-solsw1.md:109`, `hard-m7-retry11b.md:136`. Complete collision records from the same file retain the original register mismatch. FUNCTIONAL. |
| main | `func_8004F44C` | 33 / 768, 1136 / 1136 B | Separate wall comparisons 69 / 1920, 1100 B. Named negative Z correction 47 / 1763, 1136 B. Ternary projection calls tie stock. | `hard-m7-solsw1.md:97`, `hard-m7-retry11b.md:117`. Shared X tail and correction-store scheduling differ with the original-sized body. No ruling for reordering independent stores just to match. FUNCTIONAL. |
| main | `func_800514FC` | 40 / 880, 1144 / 1140 B | Typed vector pointer with ordered component reads/stores 42 / 890, 1144 B at stock addresses and 40 / 880, 1144 B in the normal link (ties unchanged). Ordinary matrix initialization 47 / 2485, 1140 B. Countdown in subscript 53 / 1885, 1144 B. | `hard-m7-solsw1.md:90`, `hard-m7-retry11b.md:107`. The original omitted `a1` at a call whose callee reads it. The unprototyped-call R2 exception applies only when the callee leaves the absent argument unused. Keep the explicit component behavior. FUNCTIONAL. |

## Representative alternatives in the normal link

Each representative alternative was linked in its original unit with the other functions on their usual paths.

| Unit | Function | Alternative | Linked result |
|---|---|---|---:|
| main | `func_8004EF90` | Caller halfword array | 87 / 4895, 428 B |
| main | `func_80035724` | Signed HP | 30 / 1003, 436 B |
| st03 | `Stg_intro_step` | Explicit first-player address | 50 / 1073, 440 B |
| st10 | `Stg_intro_step` | Explicit first-player address | 50 / 1073, 440 B |
| st12 | `func_80105DA0` | Explicit first-player address | 50 / 1073, 440 B |
| st1b | `Stg_intro_step` | Explicit first-player address | 50 / 1073, 440 B |
| st17 | `func_80114060` | Defined packed UV words | 64 / 4479, 504 B |
| main | `func_800414F0` | Defined unsigned shift setup | 42 / 2342, 596 B |
| st11 | `func_801007CC` | Early shadow guard | 7 / 285, 640 B |
| st1a | `func_8011BDD8` | Unsigned sample window | 118 / 5040, 628 B |
| main | `func_80049470` | Exact vector-helper prototype | 104 / 3617, 768 B |
| st05 | `func_8011B0B4` | Shared state heights | 16 / 710, 792 B |
| st19 | `func_80104124` | Early countdown return | 129 / 4729, 876 B |
| main | `func_800272D0` | Existing `POLY_FT4` fields | 158 / 9110, 952 B |
| main | `func_8002E3D0` | Named corner indices | 212 / 12887, 992 B |
| main | `func_80046B34` | Ternary count caps | 52 / 1790, 1032 B |
| main | `func_8002EA50` | Loop increment in the header | 64 / 2225, 1096 B |
| main | `func_800497CC` | Exact vector-helper prototype | 87 / 1097, 1120 B |
| main | `func_8004F44C` | Ternary projection calls | 33 / 768, 1136 B |
| main | `func_800514FC` | Typed vector pointer with ordered component reads/stores | 40 / 880, 1144 B |
