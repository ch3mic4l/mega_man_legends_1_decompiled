# m7-retry35a r1 — swfix linked retries

Base after the master merge: `fb396d5def8343139a85f8664a6f3c9dffa7adde`. Each baseline temporarily enabled the current FUNCTIONAL body in its original translation unit. Each candidate used the same PS1 build flags and the normal linked, address-resolved `tools/diff.py` comparison. Results below are built/target bytes, differing lines and score. The original wrappers and fixtures were restored after the trials.

| Function | Baseline (B / B, lines, score) | Candidate and result | Reason to keep FUNCTIONAL |
| --- | --- | --- | --- |
| st08 `func_80109DF4` | 456 / 456, 5, 75 | Reversed the parity branch and used a compound add in the odd arm: 456 / 456, 13, 615. Computed the Z base directly: 460 / 456, 18, 375. Grouped the turn bias with the turn bit: 452 / 456, 15, 765. | The direction reload uses a0 rather than v1, and the odd-arm offset is scheduled later. A forced reload or a one-use scheduling local needs a ruling. Prior: `hard-m7-remb6.md`, `hard-m7-regperm2.md`. |
| main `func_80060618` | 1252 / 1256, 24, 220 | Added the nonzero comparison to the bounded choice value: 1260 / 1256, 52, 953. | The target splits the choice byte across two registers and the baseline is one instruction short. The historical narrow copy and uninitialized pointer are refused. Prior: `hard-m7-retry30a.md`, `hard-m7-regperm2.md`. |
| main `func_8005DE28` | 276 / 276, 40, 2095 | Chained the independent rectangle halfword stores: 276 / 276, 42, 2099. A compound literal failed PS1 linking because it emitted discarded `.sdata`. | The register assignment and `Map_view_cell_size` store placement differ. Preserve the actual rectangle extent and field widths. Prior: `hard-m7-mainfix1.md`, `hard-m7-solsw1.md`. |
| main `func_8002C794` | 304 / 312, 59, 2145 | Used unsigned shifts and returned early at the cap: 304 / 312, 59, 2145. | The stride/update block still differs. Keep alias-observable reads and stores in order and avoid signed left-shift UB. Prior: `hard-m7-retry32a.md`. |
| main `func_80031AA4` | 328 / 328, 42, 1510 | Moved the complement into the initial mask loads: 328 / 328, 42, 1510. | The array declarations are required. The historical scalar extern exact form is UB and excluded from FAKEMATCH. Prior: `hard-m7-solsw96.md`. |
| st05 `func_8012B788` | 372 / 372, 49, 1485 | Expressed the low-half angle as a signed halfword at assignment: 372 / 372, 59, 1530. | Narrowing at the real use point is supported by the comparison and multiply, but this placement worsens register allocation. Prior: `hard-m7-retry33b.md`. |
| main `func_8003450C` | 416 / 416, 50, 2888 | Combined the two independent guards into one condition: 416 / 416, 50, 2888. Adding aggregate zero-initialization emitted discarded `.sdata` and failed linking. | The explicit third argument and initial zero preserve used values. The original two-argument call depends on stale frame contents and falls outside the extra-argument ruling. Prior: `hard-m7-cgen1e.md`, `hard-m7-mainfix1.md`. |
| main `func_800501E8` | 532 / 536, 88, 3209 | Switched on the low edge bits with a guard for scratch bounds: 456 / 536, 105, 6814. | The compact control flow diverges from the target. Retain the bounded scratchpad addressing and avoid assumed adjacent objects. Prior: `hard-m7-cgen1a.md`. |
| main `func_8005BCE4` | 552 / 556, 50, 2965 | Walked consecutive gradient records with a byte cursor and kept the primitive pointer rereads: 500 / 556, 109, 4790. | The cursor changes the loop shape substantially. Retain the verified fields and pointer reads. Prior: `hard-m7-retry31a.md`. |
| main `func_800414F0` | 596 / 604, 39, 1742 | Used unsigned fixed-point shifts and explicit signed high-half extraction: 596 / 604, 42, 2342. | The defined arithmetic still misses. D6 does not justify unproven pointer overlays for the extraction. Prior: `hard-m7-solsw50.md`. |
| main `Moji_cmd_B8_answer_list_build` | 928 / 928, 69, 2518 | Shared the entry tail between zero-count and counted paths: 884 / 928, 80, 2973. | The target rematerializes the literal 1 inside the loop. Any exact form would also need a justified table extent and address path. Prior: `hard-m7-retry32a.md`. |
| main `func_8004F44C` | 1136 / 1136, 33, 768 | Shared the Z movement tail with a local label: 1136 / 1136, 43, 1413. | The tail still has different instruction and store placement. The original callback and state writes stay under their existing fixture. Prior: `hard-m7-solsw1.md`. |
| main `func_80051F08` | 1568 / 1568, 47, 844 | Expressed the release-height bias with one conditional in the unsigned calculation: 1556 / 1568, 65, 1864. | The older frame-pad improvement has no qualifying single sibling for the full gap and cannot be promoted. Prior: `hard-m7-retry33a.md`, `hard-m7-solsw1.md`. |
| main `func_80052B04` | 1620 / 1620, 63, 1046 | Cleared twelve consecutive scratchpad halfwords in a bounded loop: 1556 / 1620, 102, 3981. | The loop changes the contact-clear sequence's codegen. Keep the typed box/part data and real scratchpad bounds. Prior: `hard-m7-solsw1.md`. |
| st08 `func_801018CC` | 1720 / 1720, 140, 6696 | Used an early break in the first-motion branch (case 2): 1720 / 1720, 140, 6696. | The differing base registers point to shared `Game_work` and `Player_work` layouts. Establishing those layouts is outside the lane scope. Prior: `hard-m7-cgen1h.md`. |
| main `func_80053B40` | 1976 / 1980, 68, 2515 | Combined the active-window flags into one OR mask: 1976 / 1980, 68, 2515. | Register allocation and store scheduling still differ. The earlier permuter improvement depended on a narrow temporary that the ruling refuses. Prior: `hard-m7-retry33b.md`. |

## Farm permuter follow-up (m7-retry35afix r1)

Each search ran for 1800 seconds on 8 cores. Both reached the time limit and returned a best candidate. These are permuter scores. Both functions remain FUNCTIONAL.

| Function | Servbot job | Farm job | Best permuter score |
| --- | --- | --- | --- |
| st08 `func_80109DF4` | `j1408` | `m13lr2mp` | 15 |
| main `func_80060618` | `j1410` | `m28a0h6o` | 110 |
