# Fable form pass 9 (m7-fablepass9 r1)

BASE `d2828532aaefe7645e0f2b62f8d9d7cbb9603489` (Step 0 merge of master). Claude Fable 5.2. Work ran from 16:21 to 18:45 PST on
2026-12-04 (stopped by the usage limit), and again from 21:27 to about 22:50 after the machine's reboot. Six FUNCTIONAL rows of `src/main/game_800203A8.c`, each seeded from what the Astra far-row logs describe (their scratch forms were
not kept): **F052 MATCHING; F049, F037, F042 and F040 FAKEMATCH; F032 stays FUNCTIONAL**. Every measurement ran in MJS on off-branch scratch commits, as `tools/diff.py FUNC --nonmatching` measures (the
unit's own compile with `-DNON_MATCHING` against the expected object), with one `-D` selector per form choice so that one job measures a grid.

"Forms" below counts measured selector combinations; some preprocess to the same text, so the count of distinct bodies is lower. The
minutes are form work only (reading the target, writing forms, reading listings), not the time jobs ran. F049's and F052's are from the first
session's own clock; the family's and F032's were not written down before that session stopped and are estimates from the batch submit times.

| Row | Function | Lines off before → best | Form work (min) | Forms tried and lines off | Result and stopping point |
|---|---|---|---:|---|---|
| F049 | `Model_draw_jointed_block` | 147 → 0 (astrafar1: 38) | 28 | 311 forms. One base for the scratchpad words 147, typed head with its counts in locals 108, the screen words through one pointer with the mask in a local 38, the three screen stores as one gte.h statement 17, the commands with their load delay as one statement 15, both and the three-vertex load as one statement 0. Controls: the mask as `const` 15, a second copy of the length local 15. | **FAKEMATCH(ps1-split, edited body)**. Committed as MATCHING at `4ffcd2ca5b`; `devicelint --range` then showed that body's ten hand cast word stores (kept from the FUNCTIONAL body) as D16, which is never MATCHING. The stores and the record's index read now go through the registered split macros, and the scratchpad and tag words too (the class allows no hand cast in the body); the bytes did not change. |
| F052 | `Mesh_draw_colour_attributes` | 151 → 0 (astrafar1: 73) | 22 | 1,160 forms. Committed body 151, list fields read in the asm's order with the vertex table in a local 79, the code word as a stack local below the two GTE results 63, the three-vertex load as one gte.h statement 0. Controls: six separate vertex loads 54, typed `SVECTOR` copies in place of `memcpy` 0 (not taken: see below), a `ModelHead`-style local for the list 4, the fourth screen store at offset 0x20 of the packet 2. | **MATCHING** (`b19702524f`, corrected after it: see "F052's cursor"). Stopped at the match. |
| F032 | `Backdrop_draw_layers` | 174 → 35 (1,324 of 1,320 B; 38 at the right size) | about 45 | 1,141 forms. Committed body 174, the display buffer pointer and the two layer words as scalar externs with the two-branch form of the height word 132, the tile row counter in the local the distance had 69, the SPRT colour word stored ahead of the size word 67, the head's loads in locals that the tile loop uses again (the column count, the row count, the first row's y) with the texture page word in a local of its own 41, the first position word in the column counter's local and loaded first 38, the row start in a local of its own copied to the row counter after the column start 35. Controls: the row start and the remainder in six other orders 43 or worse, the column start from the column number 41 (16 B short), the declaration order of the row count and the first column no change. | FUNCTIONAL, body unchanged (no form was committed: none matches, and the best ones rest on several reused locals). Stopping point below. |
| F037 | `Model_draw_entry_mode0` | 183 → 0 (astrafar6: 83) | about 40 for the family | 161 forms and the final text. The header words kept and reused, the frame's two empty words and no chain test in the PS1 text 82, the three-vertex load as one gte.h statement 58, the loop's step written again at the early skip 18, the cell origin's y scaled ahead of its z 8, then the final text 0 (its last edits, the three screen stores as single statements among them, were made by hand in one step and not measured apart). | **FAKEMATCH(frame-pad, edited body)**. |
| F042 | `Model_draw_entry_mode3` | 199 → 0 (astrafar6: 83) | (family) | 193 forms and the final text; mode0's form with this copy's own names: 114, 58, 8, 0. | **FAKEMATCH(frame-pad, edited body)**. |
| F040 | `Model_draw_entry_mode2` | 170 → 0 (astrafar6: 76) | (family) | 185 forms and the final text; mode0's form plus the tint's own statements: 88, 69, 21, 0. | **FAKEMATCH(frame-pad, edited body)**. |

## Findings

- **One statement, one instruction, one reference.** cc1 counts an `asm` statement as one instruction and each register operand of it as
  one reference, whatever the number of instructions inside. A GTE sequence written as six `gte_lwc2` statements gives the base register six
  references and six instructions of loop body; `gte_ldv3` gives one of each. The register order (priority = references over life length)
  and what the loop pass hoists both follow from that count. F049, F052 and the mode family each needed the single-statement macros of
  `include/gte.h` (`gte_ldv3`, `gte_rtpt_wait`, `gte_nclip_wait`, `gte_avsz3_wait`, `gte_swc2_sxy3_at`) exactly where the original has them, and
  the split forms (`gte_ld_wait(); gte_avsz4();`) where it does not. `gte.h` has no single statement for AVSZ4, RTPS or DPCS with their wait;
  the split form matched each time, so none was added.
- **The register order can be read from the reference counts.** A dump of cc1's own allocation order for two mode0 forms (job
  `261204-174915-2475b5`) confirmed the model: priority is floor(log2(refs)) x refs / life length, a reference inside a loop counts twice,
  equal priorities go to the lower pseudo (the earlier declaration), and pseudos that live across a call take s0..s7 and fp in that order.
  Counting the target's uses of each saved register then says how many references the source must have had.
- **A second copy of the loop step.** In the mode family the target's order (the record pointer above the chain head above the colour
  pointer) needs two more references of each pointer than one copy of `rec += 4; col += 2;` gives. Written out a second time before the
  `continue` of the early skip, the step is merged back into one copy by cc1's cross-jumping after the registers are chosen: 58 → 18 lines in
  mode0 (8 with the origin's y ahead of its z). The form is plain C and no device class names it; it is recorded here and in the comment above each function so a reviewer sees it.
- **The header words are reused.** The entry's two header words stay in their registers: the face list word's register then holds the
  clut / tpage word and, ahead of the loop, the link mask; the colour list word's register then holds the tag's length byte ([M14]). The
  already committed `Tile_draw` writes the same reuse.
- **The frame gap.** The mode family's frames leave sp+0x10 and sp+0x14 empty. `Model_split_quad` in the same file has both words live in its
  own frame at those offsets (three references each in its asm).
- **The PC guard.** The FUNCTIONAL bodies tested the chain head against its start value 1 in plain C; the original has no such test (it would
  link through address 1). The test is PC-only code, so it leaves the PS1 text: `PC_HOOK(model_chain_no_head, head)` at the two sites of each copy (`include/pc_hooks.h`, `docs/pc-port.md`); the three functests pass unchanged.
- **F052's vertex copies.** Typed `SVECTOR` struct copies match too, but the functest places its vertex table at an odd address, which a
  typed copy may not read on the PC; the `memcpy` form is the one committed.

- **F052's cursor.** The form committed at `b19702524f` wrote the primitive cursor back as `PS1_A(packet) + size`. On the PC that turns a
  KSEG1 cursor into a KSEG0 one, and the functest's KSEG1 cases failed (770 of 4,962 checks; job `261204-181846-048a98`, read only after the
  reboot: the commit had been checked with `make check` alone). The cursor is now advanced in place (`+= size`), which is the same PS1 code
  (cc1 merges the second read) and passes all 4,962 checks. A local holding the address was measured too: 8 B short, not taken.
- **F049 is not MATCHING.** The same late job showed the cast stores. With the split macros the function is byte-identical and its functest
  passes; plain field stores were not tried (four byte stores for one `sw` cannot match).

## F032, where it stopped

Best form: 35 differing lines at 1,324 B (job `261204-214551-c81b51`, batch 13; batch 14 found nothing better), 38 at 1,320 B. What is left at
35 is one place: the row start. The target computes the quotient `hv7 / 32` into v0, copies it to the row counter's saved register in the
delay slot of the column division's branch, and then multiplies v0, not the copy, back by 32 for the first row's y. Every form tried either
merges the quotient into the saved register (38 lines) or keeps both but multiplies the copy (35 lines, one instruction more): cse makes the
longer-lived register the canonical one after a copy. Lever for a next pass: a source order in which the remainder is expanded before the
row counter is set and the scheduler still moves the copy up (the six orders of batch 14 did not give it), or a row counter that is not the
longer-lived of the two at that point. The forms up to 41 lines also rest on locals reused for a second value ([M14]) in five places; a
match found this way needs a reviewer's eye on each reuse before it is called MATCHING.
