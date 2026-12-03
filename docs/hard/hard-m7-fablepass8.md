# Fable pass 8 (m7-fablepass8): ten main FUNCTIONAL rows at 6-20 lines off

BASE `73c79cd6d7` (the lane tip: Step 0 found master already merged). Coder: Claude Fable 5.2, 2026-12-02, 16:51 to about 21:00
(form work until 20:05, then checks and the report). "Lines off" is the `tools/diff.py --nonmatching` count of the body linked in
its unit. Every build and comparison ran in MJS (user 2026-12-02 16:5x: no local jobs), on off-branch scratch commits that hold all
forms of a row behind one selector (`#define FP8_<row> N`) and a scratch driver that sets the selector, links `main.elf` and prints
the verdict; nothing of that tree is on the branch. Nine batches (the eighth failed to compile on a scratch typedef of mine and ran
again as the ninth), so the minutes per row are estimates: the wall time of the batches a row was in, shared out by the forms and
the reading each row took. Four rows stayed under the brief's 25 minutes (F108, F072, F038/F041, F035/F036); every row has more
than five measured forms. The permuter was not run (see the notes).

The baselines measured at BASE differ from the brief's figures for five rows: F058 6 lines (brief 8), F083 66 (11), F072 80 (15),
F028 22 (19), F035/F036 22 (20); the brief holds an earlier best form, not the committed FUNCTIONAL body.

Eleven functions in nine shapes. Two promoted (F119 MATCHING, F058 FAKEMATCH, both with their functests kept), two FUNCTIONAL
bodies brought closer (F083 66 -> 46, F028 22 -> 14), seven functions stopped as they were. F028 and F072 have forms that are
byte-identical or near it but need rulings (FP8-Q2, FP8-Q1). No live claim of another task covered a row; permsweep3 promoted none
of them and left no seeds.

| Row | Function | Lines off before -> best | Minutes | What was tried | Result, and why it stops |
|---|---|---|---|---|---|
| F108 | `Model_draw_jointed_unflagged` (`game_8002D004.c`) | 6 -> 6 | 12 | Six forms of the fog-table read: the table address in a local (7 lines), the index in a local (10), the byte in a local (10), the address as a number plus the index in both orders and as pointer arithmetic (6, 6, 6). | FUNCTIONAL, unchanged. The residue is the one ruled a dead end (user 2026-11-27, Q2): the original adds the index to a `lui`/`ori` literal address and reads through `$at`, which no C spelling of an extern gives; 1248 B against 1252. |
| F058 | `Camera_scene_reset` (`game_80037534.c`) | 6 -> MATCH | 22 | 35 forms: the typed `CameraWork` fields for the byte offsets; the two byte quads at +4 and +8 cleared as words (through `PS1_SET_BYTE_QUAD_WORD`, R1) or as bytes; the order of the three word clears at +0x18..+0x20; the place of the 16-word table clear among the global stores; the order of the tuning words. | **FAKEMATCH(ps1-split, edited body)**, functest kept. Seven forms match; the one committed has the table clear ahead of the tuning words and those in address order ([M7]). The pad members at +0x0B and +0x18 became fields in a commit of their own ([P9]: the word clears prove them). The table clear keeps its line (15 words below `D_8009A598`, the form of `Game_display_setup`): FP8-Q4. |
| F115 | `func_80031D5C` (`game_80031618.c`) | 8 -> 8 | 20 | 92 values: a grid of eight forms of the wrap (the first half of the body) by nine of the clamp (the second half), ten rewrites of the whole body, nine forms with `s16` parameters. | FUNCTIONAL, unchanged. Only the grid's own baseline cells reach 8 lines; every other form is 14 to 26 lines, most with another size (104, 108 or 116 B against 112). The best `s16`-parameter form is 9 lines at 108 B, and those are refused anyway (narrow parameters, [P5]). The residue is the result's register (a3 against v1). |
| F083 | `Contact_test_object` (`game_800485E4.c`) | 66 -> 46 | 30 | 39 values: nine forms of the release's two height arms, nine of the hold block (store order, the scratch bytes through locals or read again), six of the record pointers (locals, declaration order, the parameters used directly), four of the last block's height test. | FUNCTIONAL, **body improved** (score 939 -> 334, 1568 B as the original): the hold's bytes stored before its word, the height written in each arm. With the parameters used directly instead of the two record locals it is 43 lines (the prologue's copy order); not taken, it needs the prototype changed for every caller. The rest is the frame: 0xF8 bytes against our 0xF0 (see the notes on unused frame slots); no form found gives the second slot. |
| F072 | `func_80049C54` (`game_800485E4.c`) | 80 -> 80 (26 in a refused form) | 12 | Eleven values: the two 8-byte points copied directly instead of through a snapshot (26 lines, score 145, the original's 1036 B against our 1100); the entry pointer set by `?:`, by if/else, before or after the head pointer; the part and type locals at function or block scope, in both orders. | FUNCTIONAL, unchanged. Every form under 80 lines needs the direct copies, and those are the refused `overlap` form ([P5]): the functest passes scratchpad addresses that overlap the destination, and only the snapshot is right for them. FP8-Q1. |
| F038, F041 | `Model_split_quad`, `Model_split_quad_copy` (`game_800203A8.c`) | 15 -> 15, 17 -> 17 | 15 | 28 values on the first copy: the four texture bytes read in three orders; the centre from the stored midpoints or from the sums; nine forms of the primitive cursor's step (the address in one or two locals, the store before or after the pointer, `+=`). | FUNCTIONAL, unchanged. Each form is 15 lines or worse (23, 45, 98; 1336 or 1348 B against 1344, ours 1340). The residue is one missing instruction in the cursor step and the registers after it. The copy was measured at its baseline only: no form improved the first copy, so none was carried over. |
| F119 | `Player_start_hit_effect` (`game_8003545C.c`) | 17 -> MATCH | 40 | 95 values: the unused 16 frame bytes as a pad local (refused, kept out), as `do { } while (0)` boundaries, then without either; the counter step shared after the arms, or in each arm; the counter as an lvalue, through a row base, through a pointer, through a scalar row offset (function or block scope, four orders of the sum), through a typed view; `--`, `-= 1`, `= x - 1`; the test chain nested or flat. | **MATCHING**, functest kept. The original has the counter step in each arm ([M15]), and each step leaves 8 unused frame bytes of its own, which gives the 16 with no pad local. The committed body holds the slot's row offset in a local of each arm's block; see the row's paragraph below. |
| F028 | `Tile_draw_by_depth` (`game_800203A8.c`) | 22 -> 14 (MATCH in a form that needs rulings) | 22 | 60 values of four digits: the tile's copy (24 forms: `s32`, `u32`, `u16`, `s16`, set at four places, used for the height, the index, the sign test); the node table as words or as 8-byte records; the queue count as an array or a scalar; the pad store. | FUNCTIONAL, **body improved** (score 805 -> 525, the original's 424 B): the tile's low halfword in a `u16` local from the sign test on. A byte-identical form exists and needs four rulings: FP8-Q2. |
| F035, F036 | `Map_walk_models_mode01`, `Map_walk_models_mode23` (`game_800203A8.c`) | 22 -> 22 (20 in a form not taken), 22 -> 22 | 14 | 24 values on the first copy: the handler row as a pointer, as an index, as a row of four; the group end set before or inside the test; the model address and the packed word as one variable or two, declared in three orders. | FUNCTIONAL, unchanged. One variable for both the entry address and the packed word gives 20 lines (score 668 against 683); not taken, it makes the body harder to read for two lines. Everything else is 21 to 62. The residue is the order of the prologue's constant loads and one saved-register pair. The copy was measured at its baseline only. |

**F119, the counter's address.** The decrement reads and writes the halfword at `rec + slot * 8 + 0x4FA`. Written as an lvalue twice,
the address is formed with the product as the add's first operand and two lines differ; the original has the record first. The record
comes first when the product is a value of its own before the sum. Three forms give that, all byte-identical:
(1) a pointer local to the counter, the first committed form (`156b7667dd`); it is a one-field pointer built from the byte record,
which [M4]/[M13] refuse, so it was replaced;
(2) the row offset in a scalar local of the arm's block (`s32 row = hit_slot * 8;`, then `rec + row + 0x4FA` written out in the test
and in the decrement), the committed form (`3bbc61f684`). The local must be the arm's own: one function-scope local set in both
arms gives 11 lines and 436 B against 452, because the two steps then share registers and the unused frame bytes go.
`row + rec + 0x4FA` also matches; `rec + 0x4FA + row` is 2 lines off;
(3) a typed view of the rows (8-byte records from +0x4F4, the counter a halfword member at +6): `view->row[hit_slot].count` matches
with no local at all. That is the form the body should end in once the rows are typed in `PL_WORK` (FP8-Q3); as a private cast
view it is refused (C7), so it was only measured.

## Questions for the user

- **FP8-Q1: `func_80049C54`, the two point copies.** The original copies each 8-byte point straight from the argument to the
  scratchpad. Our body copies through a snapshot because the functest calls it with scratchpad addresses that overlap the
  destination, where a direct struct assignment is undefined ([P5] `overlap`). The direct form is 26 lines against 80. Either an
  overlap-safe registered copy macro (PS1 arm the assignment, PC arm `memmove`) is allowed here, or the row stays at 80.
  Recommendation: the macro; the remaining 26 lines are register choice and would still leave it FUNCTIONAL for now.
- **FP8-Q2: `Tile_draw_by_depth`, four items that together give a byte-identical body.** Measured one by one on top of the
  committed body (14 lines):
  (a) *The pad store.* The original never writes the vector's pad halfword, which the second `lwc2` loads; our body stores 0. Leaving
  the store out (it would be `PS1_RESIDUE(v.pad)` on PC) gives 16 lines and 420 B alone; the size comes back with (b).
  (b) *The queue count.* `Map_tile_queue_count` as a scalar `extern u32` addressed absolutely (the file's `absolute_externs` list,
  the Q35 measure-first rule) removes the shared address register: with (a), 1 line is left when (c) and (d) are in. The scratch
  build did not run `make check`, so "every neighbour byte-identical" is not proven yet.
  (c) *The node table.* The original indexes 8-byte records from 0x80139F00 and reads the word at +4; our `D_80139F04[]` of words
  gives the other operand order in one `addu` (1 line, score 10). It needs either a symbol at 0x80139F00 with a two-word record
  type, or the address as a number (refused: [M27], C5).
  (d) *The sign test.* The original tests the sign of the tile's low byte on the first copy of the tile while everything after
  uses the second; in C that needs a byte local between them (`s8 kind = t; if (kind < 0)`), a narrow copy whose source does not
  fit its type ([P13]; P-Q1 admits only a source that fits). Without it 1 line differs (the tested register).
  Recommendation: (c) as a new symbol and record type and (a) through `PS1_RESIDUE`, both plain; (b) is the same kind of entry as
  the file's two existing ones; (d) is the one real device, so the row would be FAKEMATCH(narrow-latch) at best, or stay FUNCTIONAL
  at 1 line.
- **FP8-Q3: the player's slot rows.** The 0x100 bytes of `PL_WORK` from +0x4F4 (`PlTail`, `include/plwork.h`) are 32 rows of 8
  bytes indexed by a hit slot; `Player_start_hit_effect` steps a row's halfword at +6. `PlTail` declares the area as loose bytes
  (`words[8]`, `f4FC` to `f4FF`, pads, `attachment_level` at 0x53C). With the rows typed and the function's `u8 *rec` parameter a
  `PL_WORK *`, the counter is `pl->slot[hit_slot].count` and the body needs neither the block-local row offset nor a PS1-layout
  tag (scratch forms 285 and 295: MATCH). It needs the existing `PlTail` members renamed in every unit that uses them, main and
  overlays (this compiler has no anonymous unions to keep both spellings), and the function's prototype changed for its caller.
  Recommendation: yes, as a struct task of its own; until then the committed body stays as it is (MATCHING, form 2 above).
- **FP8-Q4: the 16-word table that `Camera_scene_reset` clears.** It has no symbol of its own: the body reaches it as 15 words
  below `D_8009A598`, its last word (the form `Game_display_setup` uses for `D_800C0C5C`). The 16 words start where the saved camera
  copy `D_8009A478` ends (0x8009A55C). A symbol there (`s32 D_8009A55C[16]`, in `config/symbols.us.main.txt`) would make the loop a
  plain array clear. Recommendation: add it in a naming task that also says what the table is; no caller of it is decompiled yet.

## Notes for later passes

- **Unused frame bytes without a pad local.** When combine merges an instruction across a label and cannot place the register's
  death note, it leaves a `use` of that register; the register then counts as live without ever being set, gets no hard register, and
  reload gives it an 8-byte stack slot nothing reads. A halfword `(*p)--` after a chain of `&&` tests does this once per statement.
  `Player_start_hit_effect` has two such statements, hence 16 unused bytes; a frame that is 8 or 16 bytes too large in the original
  is a hint that a read-modify-write statement stands in each arm of a branch instead of once after it. `Contact_test_object`'s
  original frame has two such slots and ours one; the statement that makes the second was not found.
- **A narrow local breaks a register merge.** cse replaces a register widened from a halfword copy by the register it was copied
  from, so both names end up as one register. A local of another width between them (a byte) keeps the two apart. This is the
  whole difference between 1 line and MATCH in `Tile_draw_by_depth`.
- **Narrow arithmetic is reassociated.** `h = h - 0x200 + v` on a halfword lvalue becomes `h + (v + 0xFE00)`; the same sum
  through a word local keeps its order. In `Contact_test_object` the arm `x = h + (v - 0x200); h = x;` gave the original's code.
- **Parameter copies set the prologue's order.** A record pointer copied from a parameter at its declaration is moved to its saved
  register where the copy stands; the parameter used directly keeps the argument order (a0, a1, a2).
- **Address operands put the product first.** An address written inside the dereference (`*(T *)(base + i * 8 + K)`) is built with
  the multiplication first. With the product in a scalar local (`row = i * 8; ... base + row + K`), or the element reached as a
  typed array member, the base comes first. No pointer local is needed for it.
- **The order of independent stores decides which constant registers are shared.** In `Camera_scene_reset` the match came from
  moving one loop ahead of nine stores and writing those in address order, not from any change of expression.
- **Submitting takes minutes.** `tools/mjs/run.py` holds a lock shared by all lanes while it pushes; with other lanes submitting, one
  submit took 3 to 12 minutes. Batch many forms into one job and never wait on a single form.
- The permuter was not run: no row was left at a small register-only residue that a rule-clean form could close (F028's last line
  is a rule question, F108's a ruled dead end), and a permuter job in MJS needs the target assembly staged, which this branch's
  `run.py` does not do.
- The scratch driver took the last output line of `tools/diff.py` as the verdict. After a compile error that line was an assembler
  warning, which hid the error of a whole batch: read the block under a verdict that is neither a count nor MATCH.
