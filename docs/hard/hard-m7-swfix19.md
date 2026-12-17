# hard.md continued: m7-swfix19

(`docs/hard.md` keeps later sections in `docs/hard-*.md` to stay under the 512 KB cap of `tools/check_hygiene.py`; this one continues it, as
`docs/hard/hard-m7-swfix18.md` does.)

## m7-swfix19 (swfix lane, r1): main FUNCTIONAL -> MATCHING, smallest gap first, the ones that did not match

Six main functions went from FUNCTIONAL to MATCHING in this task: `Fade_task` (was `func_80017ED0`, plain), `Load_screen_task` (was
`func_80018050`), `func_8001FB24`, `Moji_cmd_A4_wait_frames` (was `func_800557B8`), `Load_screen_end_step1` (was `func_800182D4`) and
`Boot_init_task`, the last five with new C (the codegen notes are at each
definition and in each commit; the names in `docs/naming.md`, "The m7-swfix19 conversions"). The pool was main's `NON_MATCHING` blocks
without the farm lanes' functions (the IMPROVED / HIT0 rows of m7-farmperm3/4 and what farmhits already made MATCHING) and without lane 6's
rows, ordered by the gap measured in place. "In place" means a temporary edit of the source (the `#ifdef NON_MATCHING` dropped, the body
swapped when a variant is named), `ninja`, then `tools/diff.py FUNC`, then the source restored; none of the figures below comes from a
committed form unless it says so.

### `func_800175D8` / `func_800175FC` (`game_800155A4.c`, 32 B / 24 B): not C

The two stack switches: `func_800175D8` saves `$sp` in `Stack_scratchpad_saved_sp` and moves the stack to the scratchpad (`0x1F800400`),
`func_800175FC` loads it back. Both are hand-written assembly (they write `$sp` directly, and the `lui`/`ori` pair of a full address
is not what cc1 emits for a global); no C form produces them. Plain C, in place: 6 lines, 8 vs 32 B and 4 lines, 8 vs 24 B (the FUNCTIONAL
bodies are no-ops on the PC side). They stay FUNCTIONAL; a MATCHING form would need inline assembly, which the project does not use.

### `game_80031618.c`: the unit has no `$gp` reference, the file is `-G32` (question for the orchestrator)

`expected/us/main/src/main/game_80031618.c.o` (the original's instructions for 0x80031618..0x800320B8) has **no** `R_MIPS_GPREL16`
relocation; every global the unit reaches is addressed by `lui`/`lw`, `lui at`/`sw` per access. The file is compiled at the provisional
`-G32`, where a sized scalar `extern` is `$gp`-relative and an unsized `[]` extern builds the address once in a register (the 2026-10-11 D1
amendment in `docs/compiler.md` already says the functions after the four allocators "have no `$gp` access at all" and leaves them at
`-G32`: "it was not measured at `-G0`"). Measured now, every `NON_MATCHING` block of the file dropped at once, the C unchanged (a scratch script; for the `-G0` column a temporary
`{g: 0}` line for the file in `config/compilers.yaml`; both restored):

| Function | `-G32` (as now) | `-G0` |
|---|---|---|
| `func_80031618` | 28 lines | 28 lines |
| `func_800316BC` | 27 lines, 116 vs 120 B | 26 lines, 124 vs 120 B |
| `func_80031734` | 27 lines, 116 vs 120 B | 26 lines, 124 vs 120 B |
| `func_800317AC` | 5 lines, 112 vs 120 B | **1 line** (score 5) |
| `func_80031824` | 8 lines, 72 vs 88 B | **MATCH** |
| `func_8003187C` | 8 lines, 76 vs 92 B | **MATCH** |
| `func_800318D8` | 9 lines, 76 vs 88 B | 1 line, 92 vs 88 B |
| `func_80031930` | 9 lines, 76 vs 88 B | 1 line, 92 vs 88 B |
| `Pool_defer_classC0_free` | 8 lines, 72 vs 88 B | **MATCH** |
| `func_80031A4C` | 8 lines, 72 vs 88 B | **MATCH** |
| `func_80031AA4` | 67 lines, 216 vs 328 B | 38 lines |
| `Bearing_step_toward_angle` | 9 lines | 9 lines |
| `func_80031DCC` / `func_80031EF0` | 10 lines each | 10 lines each |

With only the `config/compilers.yaml` line (no C change), `make check` stays green: all 251 files byte-identical, the shift census
5,065 sites, all acknowledged. So the whole unit at `-G0` would be a clean D1 amendment that turns four FUNCTIONALs MATCHING with
the C as it is and brings three more to 1 line. It is a decision gate (`-G` changes are the user's), so nothing was changed. The same
measure on the other `-G32` main units whose expected object has no `$gp` relocation: `game_8002D004.c` (`func_8002FBF4` 19 -> 9 lines, but it is lane 6's
(m7-lane6big2 matched it at `-G32` on its branch); `func_8002EE90` 141 -> 129, `func_8002F420` 83 -> 71; nothing else moves by more than one line), `game_8003BE40.c` (nothing
changes by more than one line), `game_80014AC0.c` (its one block, `func_80014BCC`, no change); `game_80047318.c`, `game_800426F8.c`, `game_8003B8B0.c`,
`game_envelope.c` have no `NON_MATCHING` block.

### `Moji_cmd_EC_swap_answers` (`game_800485E4.c`, 548 B): 3 differing lines (score 20), in place

The answer-list MojiCmdFn with the swap. The committed C is 3 lines off: the unmarked path's sum `+0x71 + Moji_list_scroll` stored in
`Moji_answer_marked_index` is formed in `a0`/`v1` (the original: `v0`). The original loads the byte into `v0` there; ours keeps `v0` free of it. Tried, in
place (each with the rest of the C unchanged):

| Form of the sum (in the unmarked path) | Result |
|---|---|
| committed: `old = (u8)slot->b71; Moji_answer_marked_index = old + Moji_list_scroll;` | 3 lines (score 20) |
| `Moji_answer_marked_index = Moji_list_scroll + (u8)slot->b71;` | 4 lines |
| `old = slot->b71 + Moji_list_scroll; Moji_answer_marked_index = old;` | 3 lines |
| the byte in `other` instead of `old` | 15 lines |
| the byte in `fx` instead of `old` | 3 lines |
| `fx = (u8)slot->b71 + Moji_list_scroll; Moji_answer_marked_index = fx;` | 3 lines |
| `Moji_answer_marked_index = *(u8 *)&slot->b71 + Moji_list_scroll;` | 4 lines |
| the byte through the pointer local `entry` | 8 lines |

The farm permuter's earlier run (m7-farmperm3) stopped at the same score (NOCHANGE 20). Not tried: restructuring the swap path that
shares `a0` with this one.

### `Contact_probe_floor` (`game_800485E4.c`, 764 B): 28 differing lines (score 775) in place; a permuter lead at 15

A 15-min farm permuter run (83,499 iterations, permuter score 3190 -> 535) found one change that halves the gap: the entry step at the end of
the outer `do` loop written twice, `if (best) { ent += 0x10; } else { ent += 0x10; }`, which gives **15 differing lines** (score 545, 760 vs
764 B) in place. That is the permuter's branch-duplication trick, not a form to commit; it says the original has a branch (or a second copy of
the add) at the loop's end that the committed C folds away. Not followed further in this task.

### `Offset_rotate_y` (`game_8002D004.c`, 248 B): 31 -> 12 by hand, 1 line with a permuter form

The committed C narrows the arguments to halfwords at entry (`s16 ang = ang_in;` ...), which the original never does: it keeps them in
words and narrows only through the `<< 16` shifts, and tests the sign as `(s16)a2_in < 0`. With the word arguments and the identity stored as
`((s32 *)&m)[k]` (no `w` pointer, which took an s-register of its own) it is **12 differing lines** (244 vs 248 B) in place. A 15-min farm
permuter run from that form (122,140 iterations, permuter score 710 -> 5) reached **1 differing line** (score 5): inside the `a2 < 0` branch it
adds a dead `if (x) { z = -a2_in; } else { z = -a2_in; }` before the three updates (that gives the original's 248 B and register order); the
last line is the sign test, which reads the copy `z` (`s2`) where the original reads the argument register `a2`. The duplicated `if` is not a
form to commit, so it stays FUNCTIONAL; the 12-line form and the permuter's are the next round's starting point (an `else`, or a second
test of `x`, that the source really had).

### Skipped in the pool

- `func_8001C95C` (19 lines in place): its note says it matches only under `-fno-expensive-optimizations` (a flag, not a C form).
- `func_80019210` (26 lines, score 155): the permuter had 37 minutes on it already (best 90; `docs/hard-ptrorder.md`).
- `Load_screen_step_grey_overlay` (78 lines, 600 vs 476 B) and `func_80017C30` (109 lines): their jump-table notes may be stale, as `func_800180D4`'s
  (m7-swfix18) and `Load_screen_end_step1`'s (this task) were, but the C itself is far off.
- `func_800317AC`, `func_80031824`, `func_8003187C`: the `-G` question above (at `-G32` the `[]` form shares the address in a register).

### For the next round

In-place gaps (bulk, every block of a file dropped at once) of the pool's next functions: `Contact_probe_floor` 30 lines (score 785),
`func_8004AC8C` 31 (1645), `func_8002CB18` 33, `Player_hit_react` 33, `Moji_start_slot_message` 34,
`func_800598C8` 34, `Weapon_refill_normal_row_one` 35, `func_8001A968` 36, `Light_fixed_models` 36, `Actor_try_weapon_request` 36 (score 336). `game_800203A8.c` and
`game_80064060.c` did not build with every block dropped at once, so their blocks were not measured this way.
