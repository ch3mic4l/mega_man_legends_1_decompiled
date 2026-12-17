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
| F058 | `Camera_scene_reset` (`game_80037534.c`) | 6 -> MATCH | 22 | 35 forms: the typed `CameraWork` fields for the byte offsets; the two byte quads at +4 and +8 cleared as words (through `PS1_SET_BYTE_QUAD_WORD`, R1) or as bytes; the order of the three word clears at +0x18..+0x20; the place of the 16-word table clear among the global stores; the order of the tuning words. | **FAKEMATCH(ps1-split, edited body)**, functest kept. Seven forms match; the one committed has the table clear ahead of the tuning words and those in address order ([M7]). The pad members at +0x0B and +0x18 became fields in a commit of their own ([P9]: the word clears prove them). The table clear keeps its line (15 words below `D_8009A598`, the form of `Game_display_setup`): FP8-Q4. *Fix round: the table has its own symbol and the clear is a plain array loop, see the last section.* |
| F115 | `Bearing_step_toward_angle` (`game_80031618.c`) | 8 -> 8 | 20 | 92 values: a grid of eight forms of the wrap (the first half of the body) by nine of the clamp (the second half), ten rewrites of the whole body, nine forms with `s16` parameters. | FUNCTIONAL, unchanged. Only the grid's own baseline cells reach 8 lines; every other form is 14 to 26 lines, most with another size (104, 108 or 116 B against 112). The best `s16`-parameter form is 9 lines at 108 B, and those are refused anyway (narrow parameters, [P5]). The residue is the result's register (a3 against v1). |
| F083 | `Contact_test_object` (`game_800485E4.c`) | 66 -> 46 | 30 | 39 values: nine forms of the release's two height arms, nine of the hold block (store order, the scratch bytes through locals or read again), six of the record pointers (locals, declaration order, the parameters used directly), four of the last block's height test. | FUNCTIONAL, **body improved** (score 939 -> 334, 1568 B as the original): the hold's bytes stored before its word, the height written in each arm. With the parameters used directly instead of the two record locals it is 43 lines (the prologue's copy order); not taken, it needs the prototype changed for every caller. The rest is the frame: 0xF8 bytes against our 0xF0 (see the notes on unused frame slots); no form found gives the second slot. |
| F072 | `func_80049C54` (`game_800485E4.c`) | 80 -> 80 (26 in a refused form) | 12 | Eleven values: the two 8-byte points copied directly instead of through a snapshot (26 lines, score 145, the original's 1036 B against our 1100); the entry pointer set by `?:`, by if/else, before or after the head pointer; the part and type locals at function or block scope, in both orders. | FUNCTIONAL, unchanged. Every form under 80 lines needs the direct copies, and those are the refused `overlap` form ([P5]): the functest passes scratchpad addresses that overlap the destination, and only the snapshot is right for them. FP8-Q1. |
| F038, F041 | `Model_split_quad`, `Model_split_quad_copy` (`game_800203A8.c`) | 15 -> 15, 17 -> 17 | 15 | 28 values on the first copy: the four texture bytes read in three orders; the centre from the stored midpoints or from the sums; nine forms of the primitive cursor's step (the address in one or two locals, the store before or after the pointer, `+=`). | FUNCTIONAL, unchanged. Each form is 15 lines or worse (23, 45, 98; 1336 or 1348 B against 1344, ours 1340). The residue is one missing instruction in the cursor step and the registers after it. The copy was measured at its baseline only: no form improved the first copy, so none was carried over. *Fix round: the copy's own pass is in the last section.* |
| F119 | `Player_start_hit_effect` (`game_8003545C.c`) | 17 -> MATCH | 40 | 95 values: the unused 16 frame bytes as a pad local (refused, kept out), as `do { } while (0)` boundaries, then without either; the counter step shared after the arms, or in each arm; the counter as an lvalue, through a row base, through a pointer, through a scalar row offset (function or block scope, four orders of the sum), through a typed view; `--`, `-= 1`, `= x - 1`; the test chain nested or flat. | **MATCHING**, functest kept. The original has the counter step in each arm ([M15]), and each step leaves 8 unused frame bytes of its own, which gives the 16 with no pad local. The committed body holds the slot's row offset in a local of each arm's block; see the row's paragraph below. |
| F028 | `Tile_draw_by_depth` (`game_800203A8.c`) | 22 -> 14 (MATCH in a form that needs rulings) | 22 | 60 values of four digits: the tile's copy (24 forms: `s32`, `u32`, `u16`, `s16`, set at four places, used for the height, the index, the sign test); the node table as words or as 8-byte records; the queue count as an array or a scalar; the pad store. | FUNCTIONAL, **body improved** (score 805 -> 525, the original's 424 B): the tile's low halfword in a `u16` local from the sign test on. A byte-identical form exists and needs four rulings: FP8-Q2. |
| F035, F036 | `Map_walk_models_mode01`, `Map_walk_models_mode23` (`game_800203A8.c`) | 22 -> 22 (20 in a form not taken), 22 -> 22 | 14 | 24 values on the first copy: the handler row as a pointer, as an index, as a row of four; the group end set before or inside the test; the model address and the packed word as one variable or two, declared in three orders. | FUNCTIONAL, unchanged. One variable for both the entry address and the packed word gives 20 lines (score 668 against 683); not taken, it makes the body harder to read for two lines. Everything else is 21 to 62. The residue is the order of the prologue's constant loads and one saved-register pair. The copy was measured at its baseline only. *Fix round: the copy's own pass is in the last section.* |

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
  **Answered and applied** (user 2026-12-02: the macro; m7-fp8form1): `PS1_COPY_OVERLAP`, 80 -> 26 lines, still FUNCTIONAL
  (`docs/hard/hard-m7-fp8form1.md`).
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
  **Answered and applied** (user 2026-12-02: (a), (b), (c) yes, (d) no; m7-fp8form1): the body is byte-identical under
  `NON_MATCHING` without (d) and stays FUNCTIONAL. Two statements of this question were wrong: a symbol does not close the line
  of (c) (only the fixed address does, and the symbol could not be linked for the PC build), and the tested register of (d) is
  reached by spelling the test as a shift. Both are in `docs/hard/hard-m7-fp8form1.md`, with the questions FP8F-Q1 to FP8F-Q3.
- **FP8-Q3: the player's slot rows.** The 0x100 bytes of `PL_WORK` from +0x4F4 (`PlTail`, `include/plwork.h`) are 32 rows of 8
  bytes indexed by a hit slot; `Player_start_hit_effect` steps a row's halfword at +6. `PlTail` declares the area as loose bytes
  (`words[8]`, `f4FC` to `f4FF`, pads, `attachment_level` at 0x53C). With the rows typed and the function's `u8 *rec` parameter a
  `PL_WORK *`, the counter is `pl->slot[hit_slot].count` and the body needs neither the block-local row offset nor a PS1-layout
  tag (scratch forms 285 and 295: MATCH). It needs the existing `PlTail` members renamed in every unit that uses them, main and
  overlays (this compiler has no anonymous unions to keep both spellings), and the function's prototype changed for its caller.
  Recommendation: yes, as a struct task of its own; until then the committed body stays as it is (MATCHING, form 2 above).
- **FP8-Q4: the 16-word table that `Camera_scene_reset` clears.** It has no symbol of its own: the body reaches it as 15 words
  below `D_8009A598`, its last word (the form `Game_display_setup` uses for `D_800C0C5C`). The 16 words start where the saved camera
  copy `Camera_saved_work` ends (0x8009A55C). A symbol there (`s32 D_8009A55C[16]`, in `config/symbols.us.main.txt`) would make the loop a
  plain array clear. Recommendation: add it in a naming task that also says what the table is; no caller of it is decompiled yet.
  **Done in the fix round** (orchestrator's ruling, 2026-12-02): symbol `D_8009A55C`, default name kept; see the last section.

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

## Fix round m7-fablepass8fix1 (2026-12-03)

The review of this pass asked for two things: the table clear of `Camera_scene_reset` without the address below a one-word symbol
(a bound overrun, [P5]), and the form passes on the two second copies that the table above only measured at baseline. BASE
`2796241337`; every build and comparison again in MJS on off-branch scratch commits (three batches that ran, and one that failed
at `make configure` on a second semicolon in the scratch symbol line's comment).

**F058 `Camera_scene_reset`: FP8-Q4 is done as symbol work** (the orchestrator's ruling for this round: allowed while `make check`
stays byte-identical). The 16 words have their own symbol at their start, `D_8009A55C` (`s32[16]`, size 0x40 in
`config/symbols.us.main.txt`); `D_8009A598`, the label on the last word, is gone, and the build stays byte-identical without it.
Four forms of the clear were measured on the new symbol, all MATCH: the ascending array loop `for (i = 0; i < 16; i++)
D_8009A55C[i] = 0;` (committed), the descending loop, the old address form written on the new symbol, and `do { } while`. The
compiler turns each into the original's countdown from the last word, so no form is needed for it. The tier stays
FAKEMATCH(ps1-split) for the two registered byte-quad stores (R1) alone; the functest is kept. What the table holds is still not
known (no other reference to it in main or the overlays), so the symbol keeps its default name.
The body of a promoted FAKEMATCH function is final for `tools/fakematch.py --check --range` (it reported the new table clear as a
change after the promotion of `8cb4a070a4`), so the function was promoted a second time: back behind its guard with the new body
(`41d1f4db64`), then FAKEMATCH(ps1-split, edited body) again with that body unchanged (`c831d512a9`). The other way to the same
tree is an entry in `config/lint_accepted.yaml`, which takes a ruling.

**The second copies.** Both pairs are one shape each, so the forms that helped went on both copies (one commit per pair); the
first copies were measured in the third batch. Nothing reaches a byte match: all four functions stay FUNCTIONAL, with nearer
bodies. Minutes are estimates (the three batches ran 10, 18 and 35 minutes; the rest is reading listings and writing forms).

| Row | Function | Lines off before -> best | Minutes | Values measured | Result |
|---|---|---|---|---|---|
| F041 (and F038) | `Model_split_quad_copy` (first copy `Model_split_quad`) | 17 -> 13 (first copy 15 -> 13) | 45 | 130 on the copy (40, 80, 10); the committed form on the first copy | FUNCTIONAL, **bodies improved** (score 305 and 200 -> 95; both now the original's 1344 B). Left: one register pair. |
| F036 (and F035) | `Map_walk_models_mode23` (first copy `Map_walk_models_mode01`) | 22 -> 12 (both copies) | 75 | 403 on the copy (70, 128, 205), 205 on the first copy | FUNCTIONAL, **bodies improved** (score 823 -> 430, 416 B as the original). Left: the order of the prologue's constant loads. |

**F041, what was measured.**
- *First batch (40 values):* the second loop as `for` or as the first copy's `do { } while`, by four places of the first loop's
  corner read, by five forms of the first loop's cursor step. `do { } while` alone gives the first copy's figures (15 lines, 1340
  B against 1344). The other two digits change nothing or cost lines (42 to 55): the first loop already matches.
- *Second batch (80 values):* eight forms of the second loop's cursor step, by five forms of the texture midpoints, by the two
  loop statements. The cursor step, with `do { } while` (and with `for`): the address in one local and copied to the second, the
  committed form before this round, 15 (17); the store ahead of the copy 23 (25); one local for the old and the new address 98
  (100); one local only, `last = *cursor; *cursor = last + 0x20;`, 15 (17); a block-local address 15 (17); the primitive pointer
  taken ahead of the store 23 (25); `new = *cursor + 0x20; *cursor = new; last = new - 0x20;` 96 (98); and `*cursor += 0x20; last
  = *cursor - 0x20;` **13 lines at the original's size** (15 lines and 1348 B with `for`). The midpoints as named locals, with the
  loads in the original's order, or with all eight loads first give the same verdict as the inline expressions; as `u8` locals they
  are 37 to 124 lines.
- *Third batch (10 values, on the 13-line form):* ten statement orders of the texture block (the original's load order with the v
  midpoint of AB stored first; the u bytes and stores before the v ones, and the reverse; all loads, then the stores in address
  order; the u midpoints finished before v2 and v3 are loaded; the store of 0x196 after 0x197; the AB pair first; named midpoints
  in the original's final order; named midpoints all computed, then stored). Two stay at 13 lines (the committed order, and the AB
  pair first); the others are 24 to 52.
- *What is left:* 13 lines, register names only. Through the midpoint block the texture byte u1 is in a3 and v1 in t0, where the
  original has t0 and a3; the instructions, their order and every other register are the original's. No statement order or local
  moved the pair. A register-only residue of this size is what the permuter is for; it was not run in this round.
- *Before any promotion:* the cursor step that matches reads as add-then-subtract. If the register pair is ever closed, that step
  needs a ruling first ([M1] names cancelling operations as a device; here the subtraction recovers the address that the cursor
  had, it is not a no-op, but nothing in the logic asks for that order).

**F036, what was measured.**
- *First batch (70 values):* the 24-bit mask as the literal, as a `const` local at three places, or as a plain local; the group
  end at block or function scope; the three-way choice of the packed word as the committed chain, as nested `else`, or with the
  tests reversed; the packed word declared before its pointer, the model address as an integer, the walk without the `tail`
  pointer. Every value with the committed chain is 22 lines; nested `else` 26, reversed tests 33.
- *Second batch (128 values):* one variable for the chosen word's address and the word itself, or two; eight orders of the set-up
  (four as declaration initialisers, four as statements); the mask as the literal, `const` first, plain local first or last; the
  group end's scope. One variable is nearer in every cell of the grid (20 against 22 with the committed set-up). The best value,
  13 lines, has one variable, the mask in a plain local set first, and the set-up as statements with the bitmap's `&=` after the
  record pointer and the callback row.
- *Third batch (205 values, both copies built together):* all 60 orders of the five set-up statements (the mask, the record
  pointer, the bitmap's `&=`, the callback row, the end pointer after the record pointer), each with one variable and two
  declaration orders and with two variables; and the 12 orders of the other four statements with the literal or a `const` mask.
  **12 lines (score 430)** for the seven orders that set the mask and the record pointer first (either order), then the `&=`, then
  the callback row (the end pointer anywhere after the record pointer); the committed body is one of them. 13 lines when the
  callback row comes between the mask and the `&=`; 14 (score 383, the lowest score) with the `&=` between the record pointer and
  the mask; 15 with two variables in the best orders; 18 at best with the literal or a `const` mask; 26 to 31 with the `&=` first.
  The declaration order changed nothing in any of the 60 orders, and the two copies gave the same verdict for every value.
- *What is left:* the prologue's set-up block only. The original loads 0x7FFFFFFF ahead of the mask, and the callback table's
  address ahead of the record pointer with the index shift after it; ours loads the mask first and the table's address after the
  record pointer. Registers, frame and everything after the prologue are the original's.
- *What would be tried next:* the callback row written address first (`Model_draw_mode_handlers + mode * 4`), which may put the
  table's address ahead of the shift; the permuter. A local that holds 0x7FFFFFFF ahead of the mask would be the obvious way to
  the original's first two loads, and is the refused parked constant ([P13]), so it was not measured.

Notes from this round:
- **A `const` local is the literal.** In all 12 orders the `const` mask gave the verdict of the literal mask, line count and
  score. To keep a constant in a register of its own across a loop the local must be plain (with its comment, [M10]).
- **A declaration with an initialiser is a statement at that place.** The same order written as initialisers or as assignments
  after bare declarations gave the same code (13 lines both ways in the control), and the declaration order alone moved nothing.
  The order of the set-up statements is what moves the prologue's loads.
- **Measure one copy of a byte-identical pair.** 205 values gave the same verdict on both model walks. The quad splits differed
  only because their bodies did (`for` against `do { } while`).
- **A cursor read back after `+=`.** `*cursor += K; old = *cursor - K;` gives a copy of the old value ahead of the add, where
  "read, copy, store" spellings let the compiler merge the copy and come out one instruction short.
