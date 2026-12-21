# m7-ps1exact4: F243 `Stg_scroll_sprite_list` and F019 `Sound_stop_used_slots` as two-arm PS1-exact ([P21])

Task m7-ps1exact4 r1 (decomp lane, BASE `33faf2fced`). User ruling TAILCENSUS-Q1 (B), 2026-12-16 21:35: evaluate just these two
census rows (`docs/hard/tail-census.md`, F019 EXT and F243 BOUNDS) as two-arm PS1-exact candidates under the census's own
conditions. No permission for any other EXT or BOUNDS row. Model: the pilot's two-arm `Player_step_request`.

## Conditions and how each is met

| Condition | F243 `Stg_scroll_sprite_list` (st1e, 512 B) | F019 `Sound_stop_used_slots` (main, 168 B) |
|---|---|---|
| PS1 arm = the refused exact C | the unguarded `line_in_row = list[row - 1][3]; row--; ... } while (row >= 0);` of `hard-m7-scrollshape1.md` step 2 ("exact", 12 lines, all relocation names) | the 4caaedeafe body (`hard-m7-promo4.md`, `func_8001B33C` row), today's symbols: `&Sound_player_slots[0].acc` for `D_80098AF8`, `Sound_player_slot_sequence` for `D_80098AFC` (same addresses) |
| Every refusal labelled | `PS1EXACT(P5 bound-overrun)`: the row-0 read of `list[-1]` | `PS1EXACT(P5 bound-overrun/M1 D1)`: the sequence pointer walked to +0x24, past the 32-byte slot table, and read at `cur[-2]` (P5); the empty `do { } while (0)` before the sequence call, the scheduling device 05960c6752 demoted it for (M1; devicelint D1) |
| PC arm unchanged and safe | today's FUNCTIONAL inf_b body (8f433ab61b), not edited | today's FUNCTIONAL `SepSlot` body, not edited |
| Fixtures retained | `src/pc/functest/st1e_Stg_scroll_sprite_list.c` not edited (its row-0 cases cover the -1 read the PC arm leaves out) | `src/pc/functest/Sound_stop_used_slots.c` not edited (the slot-table walk to +0x24) |
| Separate counts | one PS1-exact function, 512 B | one PS1-exact function, 168 B |

## Evidence

All MJS jobs at committed revisions (fresh linked evidence: each job rebuilt the tree from the disc with `make` and `make expected`).

| Check | Revision | MJS ID | Result |
|---|---|---|---|
| commit gate (code parts of make check), F243 commit | `750076fd80` | `261216-213930-214f5b` | 1/1 PASS |
| commit gate, F019 commit | `a44dc4dd28` | `261216-214101-9bd0fc` | PASS (exit 0) |
| `tools/diff.py --unit st1e/sprite_scroll_textures Stg_scroll_sprite_list` | `a44dc4dd28` | `261216-214150-473ae7` | MATCH |
| `tools/diff.py --unit main/game_80017618 Sound_stop_used_slots` | `a44dc4dd28` | `261216-214150-473ae7` | MATCH |
| `fakematch.py --check` (marker placement) | `a44dc4dd28` | `261216-214150-473ae7` | 0 findings (61 baseline skipped) |
| `devicelint.py --range 33faf2fced` | `a44dc4dd28` | `261216-214150-473ae7` | 0 findings (the marked arms are PS1-exact, [P21]) |
| `formlint.py --range 33faf2fced` | `a44dc4dd28` | `261216-214150-473ae7` | clean |
| `tools/progress.py` | `a44dc4dd28` | `261216-214150-473ae7` | ps1exact main 2 (872 B), ovl-stage 5 (1844 B), total 7 (2716 B): the pilot's 5 plus these 2 |
| `make pc-check` | `a44dc4dd28` | `261216-214150-473ae7` | PASS |
| functest `Sound_stop_used_slots` | `a44dc4dd28` | `261216-214150-473ae7` | PASS, 106853 cases, 672744 checks |
| functest `st1e_Stg_scroll_sprite_list` | `a44dc4dd28` | `261216-214150-473ae7` | PASS, 630 checks |

The tip gate (make check whole, hygiene, mergetests-range) and pc-san-test run at the final tip; their IDs are in the task report.

## Counts

- F243 `Stg_scroll_sprite_list`: PS1-exact (two arms), 512 B. 1 function.
- F019 `Sound_stop_used_slots`: PS1-exact (two arms), 168 B. 1 function.
- Left FUNCTIONAL by this task: 0. No other EXT or BOUNDS row touched.
