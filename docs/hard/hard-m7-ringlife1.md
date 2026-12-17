# m7-ringlife1 r1: `Load_screen_close_ring` and `Load_screen_spin_step`, the packet-linking lifetime from `Load_screen_expand_ring`

Task m7-ringlife1 r1 (lane decomp, 2026-12-16/17). Lever 3 of m7-tailcensus1 (`docs/hard/tail-census.md` on lane7, "### 3. Borrow
the packet-linking lifetime from the expanding ring"; rows F017 and F018). Both functions are FUNCTIONAL with a functest
(`src/main/game_80017618.c`). Read first, not repeated: `hard-m7-clsring1.md` (the committed close-ring form, the
`PS1_RAM_REF(FadeCtl, Fade_ctl).b4` counter spelling that keeps PC bounds clean, and the inlined second `db` load, which cuts lines
but adds 16-28 bytes), `hard-m7-fnlmain10.md` (spin-step's phase in `a2`, 0x38 frame against 0x40). No asm, no bytes.

Figures are `tools/diff.py FUNC --nonmatching --unit main/game_80017618 --by-name` in MJS, run by a trial harness that applies each
form to the unit inside the job only (differing lines where printed, score; size equals the target unless stated). Project compiler
and flags (gate D1), no settings changed.

## Result

No match. `Load_screen_close_ring` gets a better FUNCTIONAL body at the exact size (committed, `df811e11b4`): 70 -> 34 differing
lines, score 1,200 -> 990, 1,624 bytes as the target. `Load_screen_spin_step` keeps its body: no trial reaches the size (the base is
812 against 796; the best placements 800, 804 or 812 B, table below) and the frame stays 0x38 against 0x40.

## Close-ring: what the donor does and the split

In `Load_screen_expand_ring` the loop's `db`, the buffer byte and the final `db` reload are separate values per state; in close-ring
one `db` and one `buf` served both sub-states, and sub-state 2 also used `buf` for its counter copy. The trials split them one at a
time (names as in the harness): `E1`/`E2` the final reload of sub-state 1/2 into its own pointer, `D` the sub-state 2 loop `db`,
`Bs` the sub-state 2 counter copy into its own `cnt`, `Bc` the sub-state 1 buffer byte into its own local; `x` = both final reloads
through one shared pointer. The counter load sites and the PC-safe counter alias stay as committed (census rule).

| MJS job | Form | Score | Note |
|---|---|---|---|
| `261217-002857-bc331e` / `261217-005147-8a507e` | base (committed `hard-m7-clsring1` form) | 1,200 (70 lines) | |
| (same) | E1 / E2 | 1,130 / 1,130 | |
| | E12 | 1,060 (46 lines) | masks and the reload pointer now in the target's registers |
| | E12x (one shared final pointer) | 1,200 | = base: the shared pointer keeps the old lifetime |
| | D / DE / DEx | 1,145 / 1,005 / 1,145 | |
| | Bs / Bc / Bsc | 1,285 / 1,325 / 1,285 | worse alone |
| | BsE / BscE | 1,045 / 1,045 | |
| | **BscDE (committed)** | **990 (34 lines)** | best; at size |
| | BscDEx | 1,130 | |

First differing decisions left in BscDE: (1) sub-state 1's counter decrement holds the counter's address (`Fade_ctl` + 4) in a
register for the load and the store, where the target forms `%hi/%lo(Fade_ctl_counter)` at each; this is the PC-safe alias the census
says to keep fixed, and the plain spellings are refuted in `hard-m7-clsring1.md` (PC bounds, or worse lines). (2) Sub-state 2's
`(s8)` sign extension of the counter is scheduled before the branch target's block instead of after it (`sll/sra` early, into `a0`),
and (3) the loop counter's `move s1,zero` lands after the `D_80098934` load instead of before it. The census stop rule applies:
the next step would duplicate a counter load or only replay the inlined second `db` load.

## Spin-step: the `db` local and its placement

The census asks to test only the shared packet-linking part: a `db` local for `PS1_P(ShadeDB, D_80098934[0])`, the `addPrim`
through it, and the load placed at each point of the body (`s_db_<anchor>`: before the named statement).

| MJS job | Form | Score | Differing lines | Size (B, target 796) |
|---|---|---|---|---|
| `261217-002857-bc331e` / `261217-005147-8a507e` | base | 6,403 | 140 | 812 |
| (same) | db at loop top (`setlen`) | 6,575 | 134 | 812 |
| | before `x0` (`s_db_clut`) | 6,168 | 138 | 800 |
| | before `x2` (`s_db_x2`) | 6,063 | 137 | 800 |
| | before `y2` (`s_db_y2`) | 5,988 | 134 | 800 |
| | before `x3` (`s_db_x3`) | 6,108 | 137 | 800 |
| | before the `addPrim` (`s_db_end`) | 6,343 | 138 | 804 |
| | before the loop | 6,295 | 140 | 812 |
| | before the page/colour choice (`if (pic == 1)`) | 5,835 | 125 | 812 |

Sizes (MJS `261217-005147-8a507e`; corrected by m7-cdcall1 after the m7-ringlife1 review): the four placements before a
corner coordinate are 800 B, the one before the `addPrim` 804 B, the other three 812 B like the base; none reaches 796 B. The best placement moves the `D_80098934` load to `s6` before the loop, but the frame stays 0x38 (the target's
0x40 holds the phase in a stack slot, `hard-m7-fnlmain10.md`), the step byte is loaded into `t0` instead of `a2`, and the
`Fade_ctl_substep` load comes before the quads base instead of after it. Mask placement against the four corner pointers is unchanged by
any placement. The census stop rule (grows nothing, but no trial reaches the size) ends it: no committed change.

## Jobs

- `261216-213218-eabf3c`: failed, my harness ran `ninja` before `configure` (no `build.ninja`); not a result.
- `261216-235125-6f106f`: ran, but the code-portable snapshot at `a65a774b4b` had no expected object for the unit (`run make
  expected`); not a result.
- `261217-002857-bc331e`: all 24 forms at `3a80481310` (scores above).
- `261217-005147-8a507e`: the same forms, printing the differing lines (the decisions above).
