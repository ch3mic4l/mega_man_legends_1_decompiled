# hard.md continued: m7-lastasm1

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## func_80062CF0 (`island_map_debug.c`, FUNCTIONAL since r1fix, 872 B)

History: lane 4k and m7-mainthirteenth1 (`docs/hard/hard-m7-lane4k.md`, `docs/hard/hard-m7-mainthirteenth1.md`: 13 lines, score 695) left it ASM.
m7-lastasm1 r1 committed it MATCHING with the row's flag word in a local (`u32 flags = D_8008DBF4[i][0]; Debug_text_page[0] = 0;
func_8001FE38(flags, ...)`). The r1 review (P2) refused that: a carry temp held across a store (ruling 2026-11-02). r1fix made it
FUNCTIONAL with the plain print loop; equivalence test `src/pc/functest/Mode_menu_step.c` (16 path counters, 6000 seeded cases,
11 model flaws; hand mutants killed: repeat threshold `0x10` -> `0x11`, `f44F = 1` -> `2`).

- Plain form (committed under `NON_MATCHING`): 5 differing lines, score 265, 872 B. The target loads the row's flag word
  (`lui/addu/lw a0`) before the `sb $zero` to `Debug_text_page`; cc1 schedules the store first. Only the carry temp gives that order.
- `*Debug_text_page = 0` instead of `Debug_text_page[0] = 0`: no change. A scalar `extern s8 Debug_text_page`: 13 lines (worse, reverted).
- A `-G0` cut does not help: the function has 5 `%gp_rel` references to `D_80098700` in the target, so it was built at `-G32`.
- Farm permuter on the plain form, 30 min (job `0gzc9u3y`, dl360, 81,446 iterations): best score 40, and only by the same
  refused carry temp (`new_var = D_8008DBF4[i][0]` before the store) plus a `(double)` cast on a condition (devices).
  The next best, 160 (16 outputs), is not a match either.
