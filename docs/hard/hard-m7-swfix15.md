# hard.md continued: m7-swfix15

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues it, as
`docs/hard/hard-m7-swfix14.md` does.)

## m7-swfix15 (swfix lane, r1): overlay FUNCTIONAL -> MATCHING, the ones that did not match

Twelve overlay functions went from FUNCTIONAL to MATCHING in this task (st05 `func_80118DE0`, `func_801008F4`, `func_801126CC`,
`func_80103B10`, `func_8010301C`; st01 `func_8010049C`; support `func_801D81B0`, `func_801D99CC`, `func_801D8F68`, `func_801DAB58`,
`func_801D8824`, `func_801DB8F8`; the codegen notes are at each definition and in each commit, the times in the task's report). The functions
below were tried and stay FUNCTIONAL, each with its functest. Every figure is the plain `tools/diff.py` on the built tree; "in place" means a
temporary edit of the source, `ninja`, then `tools/diff.py FUNC` (without `--nonmatching`), then the source restored.

### What worked (for the next try at a FUNCTIONAL function)

- **Duplicated tails that cc1 joins and the original does not.** A shared `goto next; ... next: state += 1;` makes cc1 cross-jump the
  identical blocks in front of it into one tail; the original writes the increment in each case (st05 `func_8010301C`, 54 -> 5 lines).
  The reverse holds as well: where the original *does* share a tail (support camera-move steps 0 and 7/9/10), the two copies must schedule
  alike for cc1 to join them, and the register the step byte gets decides that. In `func_801D8F68`, `func_801DAB58`, `func_801D8824` and
  `func_801DB8F8` the step byte is counted up last with a post-increment (`D_801DC20B++`, `D_801DC209++`), after the three copies
  (`D_801DC240/244/248`) and before nothing else; `+= 1` in the same place, or the increment between two stores, leaves a v1/a0 difference
  that shows as anti-dependences in sched2 and the tails stay apart.
- **A register-held global address is a pointer local.** A `+=` on a global whose address the target keeps in a register is
  `s32 *w = &D_801DC270; *w += 0x100;`; a global read in s0 across a call is `s16 *sel = &D_801DC298;`; a byte counted up through a register
  is `u8 *step = &D_801DC209; *step += 1;` (`func_801D81B0`: `step = &D_801DC208[1]`, `(*step)++`). The PL_WORK record held in s1 for a
  whole function is `PL_WORK *pl` (`func_80103B10`).
- **A compare tree with `slti x,2`** comes from a switch with a `case 0:` (empty, or joined with the default) besides cases 1 and 2.
- **The order of the case bodies** follows the target's layout (`func_801DAB58`: 7 and 8 before 6 and 9).
- **Statement order inside a block** shows in which register a constant is built (st05 `func_8010301C` state 1: x first, as states 3 and 4).

### st05 `func_8010A9EC` (644 B): 6 differing lines, 640 B

`tools/diff.py func_8010A9EC --nonmatching` on the built tree: 6 differing lines, 640 vs 644 B (score 280). What is left: the original
leaves a load-delay `nop` before the call that sets up `a0 = s1 + 0xC`, `a1 = 0x28`, `a3 = 0x8000`; our C moves those three into the slot.
Tried, all in place: the sub-record's word +0xC copied through `P8`, the halfword +0xE as `s16`, a `volatile u16 *` for its `-= 0x28`,
`+= -0x28`: each the same 6 lines (the `volatile` form in place: 6 lines, 640 B, score 280).
The permuter (12 min, `-j 8`) went from 280 to 240 only by moving the `-= 0x28` store, which changes the store order the functest checks.

### support `func_801D8490` (148 B): 8 differing lines

`tools/diff.py func_801D8490 --nonmatching`: 8 differing lines, same size (score 250). The `addPrims` call's two ends are built with a0 and a1
swapped (the original puts `Main_ordering_tables` in a0, the scratchpad byte in a1, and adds them as `a1 + a0`). Every way of writing the two sums
(`Main_ordering_tables + 0xFFF + i`, `&Main_ordering_tables[i] + 0xFFF`, `&Main_ordering_tables[i + 0x1000] - 1`, byte arithmetic, operands swapped; seven forms) gives
the same 8 lines; the start in a local (`u32 *ot = Main_ordering_tables + i;` before or after the `db` load) gives 29 lines, 144 vs 148 B (in place).
`docs/hard/hard-m7-swfix13.md` records the same 8 lines; the idea new here (locals for the ends) is worse.

### support `func_801DA7DC` (892 B): FUNCTIONAL 213 differing lines; best natural C 129 lines

`tools/diff.py func_801DA7DC --nonmatching`: 213 differing lines, 632 vs 892 B (score 17232; the FUNCTIONAL C uses the `sup_*` helpers and
`SH` of `func_801D9C74`'s block, so it does not compile outside `NON_MATCHING` and has no in-place figure). The new idea was a rewrite in
natural C (the primitive's fields and the link written out without the helpers), measured in place:

- plain rewrite: 141 differing lines, 864 vs 892 B (score 4274);
- x read through an array view: 129 lines, 880 B (score 3249);
- `D_80098934` read as a scalar through a second declaration: 141 lines, 872 B (score 2265); not honest (every file declares it `u32 []`);
- the two bar quads as a loop: 784 B (`--nonmatching` scratch compile), further away.

The permuter (20 min, `-j 8`, from the plain rewrite) went from 4150 to 2865 only by reading `D_80098934` once; the original reads it again
for each link. What is left: the original keeps the constants 0x2C808080, 0x9000000 and 0xFFFFFF in s0..s2 across the two quads, uses a frame
of 0x10, reloads x through t2 and reads the tag word early. No source form that keeps three constants in saved registers was found.

### Not tried

- support `func_801D9C74` (2920 B; `tools/diff.py func_801D9C74 --nonmatching`: 640 differing lines, 2444 vs 2920 B): too large for what was
  left of the time box.
