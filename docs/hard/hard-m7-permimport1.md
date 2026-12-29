# m7-permimport1 — zero-score imported starts

BASE `7031ed99f8f8b6423bd59272b4346d781dfcab6f`, after merging master. The pinned permuter is `059609d4aec73eb0650726772954e1ad575825f8`.

## Cause and fix

For P035 and P163, both builds select `gcc-2.7.2-psx` at `-O2 -G0`. The pipeline is cpp-12 with `-undef -nostdinc -Iinclude -DVERSION_US`, cc1, maspsx 2.56 with `--expand-div -G0`, then the MIPS R3000 assembler with `-no-pad-sections -O1 -G0`. The import adds `-DPERMUTER` and its import macros, preprocesses with `NON_MATCHING`, and extracts the function and its dependencies through pycparser. The score uses the permuter's regenerated C, after a second AST round trip. `tools/diff.py --nonmatching` compiles the entire unit with `NON_MATCHING` and uses symbols from the current linked ELF and original symbol file.

The import target is the named function from the expected full disassembly, assembled on its own with the explicit MIPS prelude, including `.set noreorder`. The import copies any referenced jump tables and checks the assembled function against the expected object by instruction bits and relocation identities and addends. No rodata or prelude change accounts for the two discrepancies.

- **P035** (`st05/stage_objects:St05_step_ground_wave`). Current tier: FAKEMATCH (`6433b4f8c9`), 440 B, normal-unit linked MATCH. In the import trial, the only full-unit `NON_MATCHING` difference is the local `j` operand. Expected `2c30 → 2c58`, rebuilt `2c2c → 2c54`. Both jump forward `0x28`. The function moved by four bytes in the rebuilt unit. The standalone target and candidate assemble in their own section coordinates and can agree on that same relative hop even when branch targets are scored. The linked comparison retains the absolute jump operand and reports 1 line / score 5. Compiling only P035 as C in the normal unit restores the original operand and gives a linked MATCH.
- **P163** (`st1a/boss_and_shots:St1a_init_carrier_attachment`). The imported target reserves `0x40` bytes and saves `s0` and `ra` at `0x38(sp)` and `0x3c(sp)`. The imported C reserves `0x18` and saves at `0x10(sp)` and `0x14(sp)`. The epilogues mirror those differences. The stock scorer masks stack offsets, including frame reservation and release. The strict scorer returns 170. The full-unit comparison returns 12 lines / score 200. The imported object compared with the expected full object returns 13 / 205. The differences beyond the frame include section placement, resolution of `MainGate_set_matrix_from_velocity`, and an imported relocation for the upper half of `D_8013311C` where cc1 in the full unit can use a literal. The standalone scorer can waive operand differences on relocated instructions (pinned `src/scorer.py`).

Both wrappers enable `--stack-diffs --no-ignore-branch-targets` and use the same preflight. It scores the imported start in debug mode and prints two measurements using linked symbols. One builds the entire unit with `NON_MATCHING`. The other uses the normal unit with only the target function's C branch enabled. A zero import with a normal-unit mismatch is refused. A zero import with a normal-unit match ends with an already-matches message. Both exit 2. Missing linked evidence is an error. The standalone and linked scores have separate weights. The linked comparison remains the promotion gate.

## Audit

All ten logs were checked. Figures are differing lines / score. The imported linked figure uses the isolated C object against the expected full object and its linked symbols. Historical BASE is the full-unit comparison listed in the earlier run.

### Stack differences masked by the historical scorer

| Log row | Function | Historical BASE | Imported linked | Evidence |
| --- | --- | ---: | ---: | --- |
| [stperm4 P163](hard-m7-stperm4.md#m7-stperm4-r1-stage-permuter-sweep) | `St1a_init_carrier_attachment` | 12 / 200 | 13 / 205 | Imported start scored 0 with stack differences masked. |
| [stperm4 P164](hard-m7-stperm4.md#m7-stperm4-r1-stage-permuter-sweep) | `St1a_spawn_heading_effects_and_fade` | 20 / 254 | 25 / 279 | Imported start scored 0 with stack differences masked. |
| [stperm3 P143](hard-m7-stperm3.md#inventory-and-eligibility) | `St18_play_four_frame_uv_anim_once` | 6 / 42 | 9 / 57 | Imported start scored 0 with stack differences masked. |

### Normal-unit linked matches in refused forms

| Log row | Function | Historical BASE | Imported linked | Normal-unit result and form blocker |
| --- | --- | ---: | ---: | --- |
| [stperm4 P035](hard-m7-stperm4.md#m7-stperm4-r1-stage-permuter-sweep) | `St05_step_ground_wave` | 1 / 5 | 1 / 5 | MATCH. Early flag address, raw view and residue copy. |
| [stperm4 P118](hard-m7-stperm4.md#m7-stperm4-r1-stage-permuter-sweep) | `Stg_ground_obj_run` | 5 / 25 | 5 / 25 | MATCH. Overlapping tail word stores and incompatible whole-position copy (P5). |
| [stperm3 P181](hard-m7-stperm3.md#inventory-and-eligibility) | `Stg_init_object_with_children` | 1 / 5 | 1 / 5 | MATCH. Raw offset and incompatible StgPos lvalue (P5). The absolute jump operands represent the same `+0x14` hop. |
| [mainperm2 pickup test](hard-m7-mainperm2.md#pool-dispositions) | `Stage_effect_pickup_test` | 7 / 35 | 17 / 85 | MATCH. Existing bounds refusal (P5). |

P028, P165/P166, the three refused zero-hit rows in mainperm1, and `func_80031F84` in mainperm2 produced real candidates. P145 in stperm3 promoted after normal linked verification. `Table_copy_row8` in mainperm1 had a zero start and a linked BASE MATCH. The stperm8 references to P035/P118/P163/P164 cover the same four stperm4 runs.

Mainperm2 already identifies the pickup test's zero start in the row and its summary. The nonzero P036 context discrepancy in stperm4 stays outside the zero-start pool.

## Replay

Servbot local job `j2480` exited 0. The sweep used `--where any`, three seeds per function, a 1500 s search limit and an 1800 s job deadline. It submitted nine farm searches. The other twelve attempts exited 2 in local preflight before submission. Candidate figures below come from substituting each candidate into a scratch copy of its full unit, compiling with the normal unit flags and comparing with expected using `tools/diff.py`'s linked symbol resolution. The st18 comparison restores the source's `PS1_P` spelling. For preflight refusals, the same normal-unit control measured each current C body with the other functions in their normal build forms.

| Row | Linked BASE (lines / score) | Start score | Seeds 1–3 / farm job IDs | Best farm score | Linked candidate (lines / score) | Outcome |
| --- | ---: | ---: | --- | ---: | --- | --- |
| P035 | 1 / 5 | 0 | 3 preflight refusals | — | MATCH (then-current body, normal unit) | FAKEMATCH in `6433b4f8c9`. This trial retained the early flag pointer, unresolved low-RAM path and residue copy. Later legalform1 fixes supplied split accesses and allocation-failure fixture coverage. |
| P118 | 5 / 25 | 0 | 3 preflight refusals | — | MATCH (current body, normal unit) | FUNCTIONAL. Overlapping tail word stores and incompatible whole-position copy (P5). |
| P163 | 12 / 200 | 170 | `10nsrrso`, `10nw67bv`, `10nw0lll` | 138 | 6 / 138 on all three | FUNCTIONAL. Linked improvement, no exact match. |
| P164 | 20 / 254 | 234 | `10nvxq1n`, `10oazs21`, `10ob1pd3` | 122 | 16 / 122 on all three | FUNCTIONAL. Linked improvement, no exact match. |
| P181 | 1 / 5 | 0 | 3 preflight refusals | — | MATCH (current body, normal unit) | FUNCTIONAL. Raw offset steers operand order and reads an SVECTOR through an incompatible StgPos lvalue (P5). |
| P143 | 6 / 42 | 42 | `10oczifs`, `10ogusz1`, `10oozeqs` | 0 | MATCH on all three | FUNCTIONAL. Each candidate introduces unused volatile frame padding without an eligible same-file sibling (P13, M7, M31). Deleting the pad returned all three to 6 lines / score 42. |
| Main pickup test | 7 / 35 | 0 | 3 preflight refusals | — | MATCH (current body, normal unit) | FUNCTIONAL. Existing bounds ruling (P5) applies. |

## Carried

P035, P118, P181 and the main pickup test each need a legal form. Their current bodies already match linked in the normal unit. The full-unit `NON_MATCHING` differences come from placement drift when other FUNCTIONAL bodies build as C. The two st1a rows have lower linked scores to work from. P143 still needs an allowed way to recover its frame.

Historical log corrections for the orchestrator:

| File and line | Old wording | Replacement disposition |
| --- | --- | --- |
| [hard-m7-stperm4.md:11](hard-m7-stperm4.md#m7-stperm4-r1-stage-permuter-sweep) | P035: imported start 0, linked 1 line | The body already matches linked in the normal unit and needs a legal form. The full-unit difference is placement drift. |
| [hard-m7-stperm4.md:13](hard-m7-stperm4.md#m7-stperm4-r1-stage-permuter-sweep) | P118: imported start 0, linked 5 lines | The body already matches linked in the normal unit and needs a legal form. The full-unit differences are placement drift. |
| [hard-m7-stperm4.md:19](hard-m7-stperm4.md#m7-stperm4-r1-stage-permuter-sweep) | P163: imported start 0, linked 13 lines | The historical start was zero because the scorer masked stack differences. Strict scoring starts at 170. |
| [hard-m7-stperm4.md:22](hard-m7-stperm4.md#m7-stperm4-r1-stage-permuter-sweep) | P164: imported start 0, linked 25 lines, no improved output | The historical start was zero because the scorer masked stack differences. Strict scoring starts at 234. |
| [hard-m7-stperm4.md:105](hard-m7-stperm4.md#carried) | Four zero starts grouped as linked near misses needing full-unit scoring | P035/P118 are normal-unit linked matches needing legal forms. P163/P164 are masked stack starts addressed by strict scoring. P036 retains its separate context discrepancy. |
| [hard-m7-stperm3.md:17](hard-m7-stperm3.md#inventory-and-eligibility) | P181: full-unit BASE misses an operand-order line | The body already matches linked in the normal unit and needs a legal form. The entire full-unit difference is an absolute jump operand changed by placement drift. |
| [hard-m7-stperm3.md:19](hard-m7-stperm3.md#inventory-and-eligibility) | P143: farm best 0, start ignored stack differences | The historical score was zero at the masked start. Strict scoring starts at 42, and the later zero candidate needs a legal frame form. |
| [hard-m7-stperm3.md:32](hard-m7-stperm3.md#farm-results-and-measurement-limits) | P181/P143 grouped as early zero-score exits | P181's current body already matches linked in the normal unit. P143's historical start was zero because the scorer masked stack differences. |

## Legal form retries (m7-legalform1 r1)

Trials rebuilt the normal linked unit with only the named FUNCTIONAL body enabled and used
`tools/diff.py FUNCTION --unit UNIT`. Figures are differing lines / score. The retained
FUNCTIONAL controls match only in their refused forms.

| Row and unit | Disposition | Evidence and governing rule |
| --- | --- | --- |
| P035 `st05/stage_objects:St05_step_ground_wave` | FAKEMATCH | `6433b4f8c9` restores the D7 address-across-call and ps1-split marker. It promotes the unchanged legalform1fix1 body with `PS1_COPY_BYTES8`, no alias, and the retained fixture. D17 coverage in `6907e50d8e` proves the whole-local read. Normal-unit linked MATCH, 440 B. |
| P118 `st13/objects_and_actors:Stg_ground_obj_run` | MATCHING | Overlapping tail word lvalues and an incompatible whole-vector lvalue (P5) replaced by split stores into the real effect slots, an owned SVECTOR field, and a typed word in the bounded eight-entry chase row. MATCH, 828 B, `eecf1fb5b9`. |
| P181 `st1d/gunner_and_patrol:Stg_init_object_with_children` | FUNCTIONAL | The review returned the function to `NON_MATCHING` with its fixture. Typed array-element and copy-view forms miss by 1 differing line / score 10. The matching form still steers operand order with a byte offset (M2/M4/M39), even when it names `f180[1]`. The kept copy spans all eight bytes of each selected vector in `f180[1..2]`. |
| Pickup `main/stage_fx:Stage_effect_pickup_test` | FUNCTIONAL | P5 bounds refusal for the reach and amount rows. The typed guarded form with observed adjacent objects scored 75 / 5470. Even that extent cannot cover all signed modes: mode -2 forms a negative amount index. Need proven ROM ownership and reachable input ranges before choosing a representation or adding bounds. |
| P163 `st1a/boss_and_shots:St1a_init_carrier_attachment` | FAKEMATCH | Typed fog, saved direction and carrier attachment owners plus split stores. The P19 retry caches the unchanged entry-kind byte and documents the reload costs. The unused ten words reserve sp+0x10–0x37 in the 0x40-byte frame. No eligible same-file unused slot supported MATCHING under P13/M31. P1/P3 frame-pad and edited body, MATCH, 480 B, `ed0c15986a`. |
| P164 `st1a/boss_and_shots:St1a_spawn_heading_effects_and_fade` | FAKEMATCH | Four unused words reserve sp+0x18–0x27 in the 0x48-byte frame. No eligible same-file unused slot supported MATCHING under P13/M31. P1/P3 frame-pad and edited body, MATCH, 420 B, `759ae54ba1`. |

P035: the earlier D17 whole-read finding was a false positive for PC initialization. On the allocation-success path,
`position_storage.x`, `.y` and `.z` are assigned before the copy, and `PS1_RESIDUE(position_storage.w)` sets `.w` to zero on PC.
Those four halfwords cover the entire `StgPos`. The earlier D17 check consulted member sets only for a member read. The coverage fix also checks those sets for a whole read of a known padding-free record.

Servbot wrapper `j2483` exited 0. All six requested replay searches ran to their 600 s
limit and yielded candidates. P163 seeds `12p2ak1q`, `12p1xlg2`, `12p1q31n` each reached
strict 138 from 170 and normal linked 6 / 138. P164 seeds `12p27kc8`, `12p299v9`,
`12ppcgyq` each reached strict 122 from 234 and normal linked 16 / 122.
Reapplying each distinct best delta in the normal unit reproduced those figures. The
hand edits filled the full frame gaps. The same-file placement sibling used its slots
for live MATRIX/VECTOR data, so it did not establish either unused region.

### Measured trial ledger

| Row | Rewrite | Normal linked result |
| --- | --- | --- |
| P035 | baseline | MATCH |
| P035 | direct sample address | 38 differing lines, size 444 vs 440 bytes (score 1288) |
| P035 | low macro only | MATCH |
| P035 | low split threshold direct flags | 38 differing lines, size 436 vs 440 bytes (score 321) |
| P035 | low split threshold typed local | 38 / 416 |
| P035 | low split threshold | MATCH |
| P035 | member address relative to ram probe | 45 differing lines, size 448 vs 440 bytes (score 449) |
| P035 | neutral sample owned position | MATCH |
| P035 | neutral sample value | MATCH |
| P035 | owned threshold and flags | 18 differing lines, size 452 vs 440 bytes (score 383) |
| P035 | signed address and cosine | 45 differing lines, size 448 vs 440 bytes (score 449) |
| P035 | split cosine and address | 45 differing lines, size 448 vs 440 bytes (score 449) |
| P035 | typed address assigned in branch | 38 differing lines, size 444 vs 440 bytes (score 1288) |
| P035 | typed effect or low ram position | 42 differing lines, size 448 vs 440 bytes (score 1611) |
| P035 | typed flag and low | 38 differing lines, size 436 vs 440 bytes (score 321) |
| P035 | typed flag only | 38 differing lines, size 436 vs 440 bytes (score 321) |
| P035 | typed low explicit w | 49 differing lines, size 444 vs 440 bytes (score 595) |
| P035 | typed low split stores | 46 differing lines, size 408 vs 440 bytes (score 1231) |
| P035 | unsigned address and cosine | 45 differing lines, size 448 vs 440 bytes (score 449) |
| P035 | aligned position memcpy | 9 differing lines, size 424 vs 440 bytes (score 1205) |
| P035 | eight-byte view with direct local source | MATCH; D17 sees a whole-local read after member stores |
| P035 | eight-byte view with typed source pointer | MATCH; D17 clean, PS1 residue retained and PC initializes the fourth halfword |
| P118 | baseline | MATCH |
| P118 | owned vector chase | MATCH |
| P118 | owned vector typed fields | 11 differing lines, size 832 vs 828 bytes (score 255) |
| P118 | owned vector | MATCH |
| P118 | tail split copy view | MATCH |
| P118 | tail typed address | MATCH |
| P118 | tail vector copy | MATCH |
| P118 | typed memcpy pairs | 10 differing lines, size 812 vs 828 bytes (score 1220) |
| P118 | typed split pairs | 16 / 1980 |
| P118 | typed view pairs | 2 / 20 |
| P118 | typed view split heads | 7 differing lines, size 840 vs 828 bytes (score 710) |
| P181 | baseline | MATCH |
| P181 | array byte index explicit shift | 1 / 10 |
| P181 | array byte offset reverse | 1 / 10 |
| P181 | array byte offset | 1 / 10 |
| P181 | array element index view | 1 / 10 |
| P181 | declared member offset and element size | 1 / 10 |
| P181 | declared member offset and shift | MATCH |
| P181 | declared member offset summed with index | 1 / 10 |
| P181 | element offset | 1 / 10 |
| P181 | object byte declared offset | 1 / 10 |
| P181 | object byte original expression | MATCH |
| P181 | sibling memcpy | 1 / 10 |
| P181 | typed array reverse | 1 / 10 |
| P181 | typed array step | 1 / 10 |
| P181 | typed child position width | 6 / 35 |
| P181 | typed child ptr index in bytes | 1 / 10 |
| P181 | typed copy base | 1 / 10 |
| P181 | typed copy view | 1 / 10 |
| P181 | typed fields block | 24 differing lines, size 408 vs 404 bytes (score 2810) |
| P181 | typed fields | Scratch build failed before linked comparison |
| P181 | typed local vector | 16 differing lines, size 420 vs 404 bytes (score 498) |
| P181 | typed signed index | 1 / 10 |
| P181 | typed two child rows | 13 differing lines, size 416 vs 404 bytes (score 422) |
| pickup | baseline | MATCH |
| pickup | bounds probe | 59 differing lines, size 348 vs 296 bytes (score 4000) |
| pickup | one constant and real object fallback | 66 differing lines, size 380 vs 296 bytes (score 4230) |
| pickup | typed bounds and adjacent objects | 75 differing lines, size 412 vs 296 bytes (score 5470) |
| P163 | baseline | 6 / 170 |
| P163 | frame and spanning stores split | MATCH |
| P163 | one frame array | MATCH |
| P163 | owned direction and attachment | MATCH |
| P163 | owned direction only | MATCH |
| P163 | replayed best | 6 / 138 |
| P163 | spanning stores split | 6 / 170 |
| P164 | baseline | 16 / 234 |
| P164 | one frame array | MATCH |
| P164 | replayed best | 16 / 122 |
