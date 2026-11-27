# hard.md continued: m7-swfix16

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues it, as
`docs/hard/hard-m7-swfix15.md` does.)

## m7-swfix16 (swfix lane, r1): FUNCTIONAL -> MATCHING, overlays then main

Twelve functions went from FUNCTIONAL to MATCHING in this task: st00 `func_80111718`, `func_80116ED4`, `func_8010038C`, `func_801010C4`,
`func_80102FC0`, `func_80106B10`; st05 `func_80122C54`, `func_8011DA0C`; main `Hit_queues_reset` (was `func_80051B40`), `func_8003AC9C`,
`Stage_idx_damage` (was `func_8003777C`), `Model_table_entry`. The codegen notes are at each definition and in each commit, the times in the
task's report; the names in `docs/naming.md` ("The m7-swfix16 conversions"). Every figure below is the plain `tools/diff.py` on the built tree,
measured in place (a temporary edit of the source, `nice ninja -j16`, `tools/diff.py FUNC`, then the source restored).

Patterns that matched, for the next conversions:

- **Jump tables in the overlay's head (st00 `func_80111718`, `func_80102FC0`, `func_80106B10`).** The blocker these functions' FUNCTIONAL
  comments recorded is gone since m7-ovljtbl (the table is the object's `.rodata`); what was left were ordinary codegen differences.
- **Literal-address IDX records (main `func_8003AC9C`, `Stage_idx_damage`).** `((IdxRecord *)MEMMAP_PTR(STAGE_IDX))[n].node` assembles to the
  asm's `addu at,reg,at`; the symbol form `D_8015C008 + n * 12` gives `addu at,at,reg` (the form st00 `func_80115B64` matched with in
  m7-swfix14). `Stage_idx_damage` had stopped at that one line after a 15-minute permuter run.
- **An unused first read (main `Model_table_entry`).** As in its sibling `Model_table_entry_set`, a first, unmasked read of the row word whose value is not
  used puts the `& 0x3FC` after the row multiply, where the original has it.
- **A real member array (st05 `func_8011DA0C`).** Each brightness store indexes the record's 8-byte vectors with its own `i * 3 + n` through a
  file-local view (`StgDmgRows`, used through an inline cast): an ARRAY_REF keeps the original's `addiu; sll; addu; sh 0x186`, where pointer
  arithmetic or a shared index local lets cc1 fold `(k + n) * 8` into the offset. A local pointer to the view gave 57 differing lines, 1,008 B.
  The view has 14 rows because `StgRec.f180` (`SVECTOR[11]`) is shorter than the indices reach (13), which `-fsanitize=undefined` checks.

### main `func_800177CC` (20 B): not matched

The asm's branch goes to the function's own first instruction, which suggests a self-recursive tail call (a new idea against the earlier
attempts in `docs/hard.md`). About 15 minutes; the figures, `tools/diff.py func_800177CC` in place:

| Form | Differing lines | Size (asm 20 B) |
|---|---|---|
| `*(u32 *)first = 0; if (last != first) func_800177CC((u32 *)first + 1, last);` (also with `return`) | 8 | 40 B (cc1 2.7.2 keeps the `jal`: no tail-recursion elimination) |
| goto loop `loop: *p = 0; if (p != last) { p++; goto loop; }` (also `last` first, an end local, the `void *` parameter itself, a return/goto form) | 2 | 24 B (score 300: `beq` to the exit and `j` back) |
| `loop: *p = 0; if (p++ != last) goto loop;`, and `do { q = p; *q = 0; p = q + 1; } while (q != last);` | 2 | 24 B (score 110: the copy before the increment, as `docs/hard.md` says) |
| `while (*p = 0, p != last) p++;` and `for (;; p++)` | 4 | 28 B |
| `*++p` from `first - 1` | 4 | 24 B |

The prototype stays `(void *, void *)` (`include/gamehelpers.h`); a `u32 *` one conflicts with it. The source is unchanged.

### Not converted: the `[]` family in main (a question for the orchestrator)

`Hit_queues_reset` was FUNCTIONAL only because its C reaches two scalars through unsized `[]` externs (byte for byte it matched). Older
commits kept other functions FUNCTIONAL for the same reason, and `Camera_yaw_distance` / `Camera_yaw_limit`'s comments call it "not a MATCHING form",
but no doc states that ruling. `docs/compiler.md` prescribes incomplete array types for objects reached by absolute address whose extent is
unknown, and `func_800629F0` (c8465ed9) is MATCHING with `[]` scalars, so this task converted `Hit_queues_reset` and left the rest of the
family FUNCTIONAL until the question is answered: `Camera_distances_reset`, `func_8003697C`, `Nearobj_state_clear`, `func_80039820`, `Title_start_scene`,
`func_80015428`, `Light_reset_defaults`, `Title_menu_step`, `Camera_yaw_distance`, `Camera_yaw_limit`.

### Not tried

- The overlay `NON_MATCHING` blocks outside st03 that are left all have a record in `docs/hard-*.md` (the swfix13, swfix14 and swfix15 ones
  and the ptrorder file) and no new idea came up for them in this task.
- Main's other small blocks are structural (the stack switch, `-G0` or D1 placement), or in the `[]` family above.
- An idea outside this task: LOGO `func_800110EC` (plain asm, 1 differing line, the address operand order) might match with the literal-address
  form above (`LOGO_STRIP_BUF` in `include/memmap.h`).
