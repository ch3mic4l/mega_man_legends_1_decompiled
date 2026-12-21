# hard.md continued: m7-retry10a

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

m7-retry10a r1 (decomp lane) retried the FUNCTIONALs of the free pool files: main `camera.c` (18), `stage_choice_setup.c` (1),
`island_map_debug.c` (1). None of them has a family copy (`tools/families.py`: the pool names appear only as call targets).
Figures are `tools/diff.py FUNC --nonmatching`.

## Stage_choice_setup (`stage_choice_setup.c`, -G0, FUNCTIONAL, closer: 43 → 13 lines)

- Committed form: the answer dispatch of `func_8003B360` as the `goto` form of `func_8003B8B0`
  (`if (ans == 1) goto two; if (ans < 2) goto dflt; if (ans < 4) goto three; dflt: ...`), `i = 1` set ahead of the
  cursors, a `stage_byte` pointer per block (the stage 6 block declares its own), the second request byte as
  `((u8 *)Stage_downtown_setup_request)[1]` (PS1-layout), and the record's object word
  read by its fixed address, `(u8 *)MEMMAP_PTR(STAGE_IDX) + 8 + record_offset` (as `func_8003B360` and st1a do).
- **Clue for other functions:** a target `addu at,REG,at` (register second) is maspsx expanding a *numeric* operand
  above 0x7FFF; a symbol operand gives `addu at,at,REG`. So the original used a literal address there, which in C is
  `MEMMAP_PTR(<memmap.h define>)`. Here it took the loop from 15 lines to 8. No other function of the pool shows that
  mismatch.
- Steps: goto dispatch 39 lines; `i = 1` first 35; block-scoped `stage_byte` 15; scalar `Stage_city_hall_setup_request` 8; `STAGE_IDX` 6.
  The scalar `extern u8 Stage_city_hall_setup_request` overlaps scene.h's `s32 Stage_downtown_setup_request[]` (10-28 ruling; retry10b review P1): back to
  `((u8 *)Stage_downtown_setup_request)[1]`, 13 lines.
- The 13 lines left: the original reads and clears each request byte (Stage_downtown_setup_request, and Stage_city_hall_setup_request in stage 6) as a byte object of its own
  (`lbu v0,%lo(Stage_downtown_setup_request)(v0)`, then a new `lui at` for `sb zero`). The canonical `s32 Stage_downtown_setup_request[]` of `scene.h`
  keeps the byte's address in `v1` for both. Scalar `extern u8` bytes (with the `scene.h` declaration
  replaced locally) **match in full**, but they are scalar externs for an array object, which the 2026-10-28 ruling refuses.
  This goes to the report as a question.
- Functest `src/pc/functest/Stage_choice_setup.c` PASS (2,075 checks).

## Unchanged FUNCTIONAL (retried, no allowed form closer)

- `func_80039B80` (`camera.c`): 7 new plain forms (`v = 0; if (flag) v = word`, a `u8 flag` local, the
  `?:` form, an early `return 0`, `return v` with `v = 0`, if/else into `v`, an early `return word`). All stay 3 lines
  off (the flag lands in `v0`; the target uses `v1`). Only the refused parked constant matches.
- `func_80062CF0` (`island_map_debug.c`): the print loop as `for` and as `do`/`while`, the `Debug_text_page[0] = 0` store folded
  into the call by a comma expression, the row read as `*D_8008DBF4[i]` and as `D_8008DBF4[i][0]`. All stay at the
  5-line baseline.
- `Stage_choice_increment`, `Stage_choice_set`: the remaining lines are cc1's operand order in `addu a2,v1,v0` (row first; the target
  adds the index first). This is not the maspsx literal-address case, so the `MEMMAP_PTR` clue does not apply. The logged
  forms (docs/hard-ptrorder.md, hard-m7-lane4h.md) were not repeated.
- `func_80038370` (frame gap without a covering sibling), `Camera_move_start_scene_hold` (the `0xff` constant's
  placement), `Light_stage_models` (2 register lines), `Light_fixed_models`, `func_8003AD14`, `func_80039E50`, `func_8003A264`,
  `func_80039630` and the big ones (`func_80037CD8`, `func_80037FB4`, `func_80038648`, `func_80038894`, `func_800394AC`,
  `func_80039A60`, `func_8003A918`) were measured and scanned for the literal-address mismatch (none). No new allowed form
  in the box.
