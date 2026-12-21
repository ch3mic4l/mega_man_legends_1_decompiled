# m7-scrollshape1: `Stg_scroll_sprite_list` (st1e/sprite_scroll_textures), shape trials

Task m7-scrollshape1 r1 (lane6, BASE `222a27c1aa`). FUNCTIONAL, 512 B, -G 0. Seeded by tailtool1's ranked trial 8
(`docs/hard/hard-m7-tailtool1.md`: project cell Pa/0u 130, Ca/0u 125 masked words, 524 / 512 B). Method of m7-clsring1.
The project compiler stays (gate D1); the cells are only shapes. No new externs.

Ruler: `tools/diff.py Stg_scroll_sprite_list --nonmatching --unit st1e/sprite_scroll_textures --by-name` (differing lines), in MJS
with a scratch harness that swaps the NON_MATCHING body and, for a cell, the cc1 path. Lines marked `i` (relocation names
only: the target's `D_8010563C`..`D_8010563F` are `St1e_scroll_sprite_data + 0x30C`..`0x30F`) count but are the same bytes.

## Step 1: the Ca/0u cell

Note: the legend of tailtool1 reads **C = cc1 2.7.2-cdk** (aspsx a = 2.56), not 2.6.3-psx as the brief says; the trials use 2.7.2-cdk.

| Form | Project cell (P) | Ca/0u |
|---|---|---|
| committed body (`if (row > 0)` guard) | 64, 524 B | 93, 512 B |
| exact (unguarded, refused) | 12, 512 B | 69, 500 B |
| brk0 | 38, 516 B | 90, 504 B |
| inf_a / inf_b | 43 / 36 | 92 / 88 |

MJS `261216-100442-35cad3` (at `d9eb632fba`) and `261216-103143-fbb896` (at `a019393a67`).

Under diff.py the Ca cell is worse on every form: it hoists the table address into `s7` and reads the bytes as
`lbu 0x30C(s1)`, where the original (and the project cell) uses `lui/addu/lbu %lo` per read. Its 512 B size is the only point
where it is closer, and that comes from the guard branch moving, not from an order or allocation the original has. Nothing in
its loop is a shape to copy; the lever came from the original itself (below).

## Step 2: hand forms (project compiler)

The original reads `list[row - 1][3]` **unconditionally** at the loop bottom, also at row 0 (index -1, a byte inside
`St1e_scroll_sprite_data.sprites`), then loops while `row >= 0`. That exact C (`exact`) is byte-identical: its 12 lines are all
`i` (relocation names). It is refused ([P5] bound-overrun on `list[-1]`); see "Question".

Rule-clean forms (the row-0 read removed), MJS `261216-103143-fbb896` and `261216-111837-b1a094` at `a019393a67`:

| Form | Loop bottom | Lines | Size |
|---|---|---|---|
| base (committed before) | `if (row > 0) h = list[row-1][3]; row--; y = row_y - 18; } while (row >= 0)` | 64 | 524 |
| brk0 | `if (row == 0) break; row--; h = list[row][3]; ...` `while (row >= 0)` | 38 | 516 |
| brk0b / brk0c / cond_a | `if (row == 0) break; h = list[row-1][3]; row--; ...` (do-while / while) | 44 | 516 |
| inf_a / inf_d / inf_f | as brk0b, `while (1)` (`== 0`, `<= 0`, `y` first) | 43 | 508 |
| **inf_b** | `if (row == 0) break; row--; h = list[row][3]; y = row_y - 18; } while (1)` | **36** | **512** |
| inf_g | `if (row == 0) break; h = list[--row][3]; ...` `while (1)` | 36 | 512 |
| inf_e | `if (--row < 0) break; ...` | 70 | 504 |
| inf_h | `if (row-- == 0) break; ...` | 72 | 508 |
| dec_obj | `row--; h = ((const u8 *)&data)[sizeof sprites + row * 4 + 3]` (in-object, no guard) | 54 | 512 |
| obj_a..obj_f | the -1 entry read through the containing object (6 spellings) | 54 | 492 |

inf_b's 36 lines: one extra `beqz s2` (the row-0 exit), a `j` for the original's `bgez`, and the loop's `y`/`row_y` registers
rotated (`v1`/`s0`/`s1` in the original, `s0`/`s3`/`s0` here) as a consequence. Any form without the row-0 read needs that
branch, so the residual is structural.

**Landed:** inf_b, commit `8f433ab61b` (64 -> 36 lines, 524 -> exact 512 B; same behaviour: the old body read nothing at
row 0 and then left the loop with `row = -1`; the new one leaves before the decrement; `row`, `line_in_row`, `y` are locals).

## Step 3: permuter

Two searches on the committed inf_b at `8f433ab61b` (`tools/permute_farm.py`, 1,800 s, 4 cores): preparations
`261216-113248-805598` (plain) and `261216-113250-3fe0d6` (`--type-passes`); searches `261216-114940-ac9974` and
`261216-114948-2a390e` (portable, 1,800 s each). Both: base score 820, no score below 820 in about 6,300 iterations each
(the closest variants 821 / 825 / 830). No permuter gain; inf_b stays. (Both search logs end in an `OSError: Directory not
empty` from the worker's scratch cleanup after the result was written; the jobs ended done.)

## Question

The exact C (unguarded `list[row - 1][3]` at row 0) is a byte-identical PS1 body. It fits [P21] PS1-exact (two-arm form:
the FUNCTIONAL inf_b under `NON_MATCHING`, the exact C in `#else` with `/* PS1EXACT(P5 bound-overrun): ... */`), but [P21]
is a 5-function pilot with no rollout without the user, so this task did not apply it.
