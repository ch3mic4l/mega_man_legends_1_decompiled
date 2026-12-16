# m7-spawnpass1 r1: `Stg_spawn_pass_nodes` (F241), column advance after the cell read

Task m7-spawnpass1 r1 (lane decomp, 2026-12-15/16). Seed: tailtriage3 ranked paragraph 3 (`docs/hard/hard-m7-tailtriage3.md`):
keep both group tests with their `i`, `match` and `off` assignments, set `x = x0` per row, and in `while (x < x1)` read
the cell with the old x, then advance x once before the `cell > 0` test. Earlier forms: `hardhand4`, `passnodes1`,
`opusform3` (none repeated here). No asm, no bytes.

Figures are `tools/diff.py` on `Stg_spawn_pass_nodes` (unit `st1d/text_801108AC`) in MJS on a scratch copy of the file
(differing lines, built / expected bytes, score). Each form is the committed body with one text replacement.

## Result

The committed FUNCTIONAL body stays the best: 5 lines, 1,252 / 1,248 B (score 175). Every form of the seed lever is
worse. The function stays FUNCTIONAL.

| Form | Change | Lines | Size (B) | Score |
|---|---|---|---|---|
| v00-base | committed body (`for (x = x0; x < x1; x++)`, cell read, `if (cell > 0)`) | 5 | 1,252 | 175 |
| w1-while | the seed: `x = x0; while (x < x1) { cell = ...; x++; if (cell > 0) ...` | 13 | 1,256 | 365 |
| w2-for-noinc | `for (x = x0; x < x1;)`, `x++` after the read | 13 | 1,256 | 365 |
| w3-postinc-index | `while`, the advance inside the index (`x++ - x0`) | 13 | 1,256 | 365 |
| w4-plus1 | w1 with `x += 1` | 13 | 1,256 | 365 |
| w1-pre-x1 | the same text as w1 (a repeat, control) | 13 | 1,256 | 365 |
| w1-cont / w2-cont / w3-cont | w1/w2/w3 with `if (cell <= 0) continue;` | 13 | 1,256 | 365 |
| w1+g1v14 | w1, group 1: `match`, `off`, then `i = 1` | 12 | 1,252 | 315 |
| w1+g1v20 | w1, group 1: `match`, `i = 1`, `off` | 12 | 1,252 | 315 |
| w1+g1init | w1, group 1: `i = 1` in the `for` head | 12 | 1,252 | 315 |
| w2+g1v14, w3+g1v14, w1-cont+g1v14 | as named | 12 | 1,252 | 315 |
| w1+g0v14+g1v14 | w1, both groups' `i` after `match`/`off` | 22 | 1,252 | 770 |

Moving the advance ahead of the test costs 4 bytes in every spelling; moving group 1's `i = 1` gets the 4 bytes back but leaves 12 lines. No form reached the committed body's
5 lines, so the odd index in the head-test delay slot (the seed's inspection point) was not reached by this lever.

## Permuter

- Search on the committed body: preparation MJS `261215-234048-99c932` (rev `9280f10066`; imported start score 300,
  linked 5 lines, score 175), portable search MJS `261216-000503-e370b9` (1,800 s, 60,774 iterations): best 300,
  no gain (4 outputs at the start score).
- A second start, the committed body with group 1's `i = 1` after `match`/`off` (start score 390): prepared,
  MJS `261216-000534-c4898b` (rev `d8905d2df7`); its search was not submitted (time box spent; its start is worse
  than the first search's).

## MJS jobs

- `261215-211229-d062c4` (trials1): failed, the job ran a bare `ninja` without `make` (no `build.ninja`); a script fault.
- `261215-214820-718502` (trials2): failed, an unrelated `st05` build error at that revision (`D_800C1BA0` undeclared in
  `St05_set_message_value_by_count`, since repaired on the branch).
- `261215-230837-50204f` (trials3): the code-portable snapshot had no expected objects (`diff: no expected objects`).
- `261215-233018-3a7fcb` (trials4, rev `0f60ea42f7`): the figures above.

## Next

The lever is exhausted for this body. Remaining blockers from tailtriage3 stand: the kind pointer, the matrix cast and the
pair store still need review even at zero.
