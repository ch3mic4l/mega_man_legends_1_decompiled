# m7-permimport1 — zero-score imported starts

BASE `7031ed99f8f8b6423bd59272b4346d781dfcab6f`, after merging master. The pinned permuter is `059609d4aec73eb0650726772954e1ad575825f8`.

## Cause and fix

For P035 and P163, both builds select `gcc-2.7.2-psx` at `-O2 -G0`. The pipeline is cpp-12 with `-undef -nostdinc -Iinclude -DVERSION_US`, cc1, maspsx 2.56 with `--expand-div -G0`, then the MIPS R3000 assembler with `-no-pad-sections -O1 -G0`. The import adds `-DPERMUTER` and its import macros, preprocesses with `NON_MATCHING`, and extracts the function and its dependencies through pycparser. The score uses the permuter's regenerated C, after a second AST round trip. `tools/diff.py --nonmatching` compiles the entire unit with `NON_MATCHING` and uses symbols from the current linked ELF and original symbol file.

The import target is the named function from the expected full disassembly, assembled on its own with the explicit MIPS prelude, including `.set noreorder`. The import copies any referenced jump tables and checks the assembled function against the expected object by instruction bits and relocation identities and addends. No rodata or prelude change accounts for the two discrepancies.

- **P035** (`st05/text_8011A194:St05_step_ground_wave`). The only full-unit difference is the local `j` operand. Expected `2c30 → 2c58`, rebuilt `2c2c → 2c54`. Both jump forward `0x28`. The function moved by four bytes in the rebuilt unit. The standalone target and candidate assemble in their own section coordinates and can agree on that same relative hop even when branch targets are scored. The linked comparison retains the absolute jump operand and reports 1 line / score 5.
- **P163** (`st1a/text_8011C870:St1a_init_carrier_attachment`). The imported target reserves `0x40` bytes and saves `s0` and `ra` at `0x38(sp)` and `0x3c(sp)`. The imported C reserves `0x18` and saves at `0x10(sp)` and `0x14(sp)`. The epilogues mirror those differences. The stock scorer masks stack offsets, including frame reservation and release. The strict scorer returns 170. The full-unit comparison returns 12 lines / score 200. The imported object compared with the expected full object returns 13 / 205. The differences beyond the frame include section placement, resolution of `MainGate_set_matrix_from_velocity`, and an imported relocation for the upper half of `D_8013311C` where cc1 in the full unit can use a literal. The standalone scorer can waive operand differences on relocated instructions (pinned `src/scorer.py`).

Both wrappers enable `--stack-diffs --no-ignore-branch-targets`. They score the actual imported start in debug mode and compare the full unit with linked symbols before allowing search. Missing linked evidence is an error. A zero start paired with a linked mismatch exits 2 and prints both figures. The standalone and linked scores have separate weights. The linked comparison remains the promotion gate.

## Audit

All ten logs were checked. Figures are differing lines / score. The imported linked figure uses the isolated C object against the expected full object and its linked symbols. Historical BASE is the full-unit comparison listed in the earlier run.

| Log row | Function | Historical BASE | Imported linked | Evidence of a zero start |
| --- | --- | ---: | ---: | --- |
| [stperm4 P035](hard-m7-stperm4.md#L11) | `St05_step_ground_wave` | 1 / 5 | 1 / 5 | Imported start scored 0, no improved output. Section-local jump placement. |
| [stperm4 P118](hard-m7-stperm4.md#L13) | `Stg_ground_obj_run` | 5 / 25 | 5 / 25 | Imported start scored 0, no improved output. Three local jump operands and two linked halfwords of `D_8011852C`. |
| [stperm4 P163](hard-m7-stperm4.md#L19) | `St1a_init_carrier_attachment` | 12 / 200 | 13 / 205 | Imported start scored 0 with stack differences masked. |
| [stperm4 P164](hard-m7-stperm4.md#L22) | `St1a_spawn_heading_effects_and_fade` | 20 / 254 | 25 / 279 | Imported start scored 0 with stack differences masked. |
| [stperm3 P181](hard-m7-stperm3.md#L17) | `Stg_init_object_with_children` | 1 / 5 | 1 / 5 | Imported start scored 0. The reported operand is a local jump with a `+0x14` hop in both objects, at `2900 → 2914` and `28c4 → 28d8`. |
| [stperm3 P143](hard-m7-stperm3.md#L19) | `St18_play_four_frame_uv_anim_once` | 6 / 42 | 9 / 57 | Imported start scored 0 with stack differences masked. |
| [mainperm2 pickup test](hard-m7-mainperm2.md#L33) | `Stage_effect_pickup_test` | 7 / 35 | 17 / 85 | Both historical seeds started at 0 with no output. Local jumps and linked absolute operands differ. The source's existing bounds refusal still applies. |

P028, P165/P166, the three refused zero-hit rows in mainperm1, and `func_80031F84` in mainperm2 produced real candidates. P145 in stperm3 promoted after normal linked verification. `Table_copy_row8` in mainperm1 had a zero start and a linked BASE MATCH. The stperm8 references to P035/P118/P163/P164 cover the same four stperm4 runs.

The orchestrator can carry the four stperm4 dispositions and the two stperm3 dispositions forward as zero-start exits. In stperm3 P181, the remaining operand is the absolute local jump shown above. Mainperm2 already identifies the zero start in the row and its summary. The stperm8 row and Carried corrections are included here. The nonzero P036 context discrepancy in stperm4 stays outside the zero-start pool.
