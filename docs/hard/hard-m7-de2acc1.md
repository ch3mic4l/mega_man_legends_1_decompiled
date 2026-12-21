# m7-de2acc1: the player position's SVECTOR accessor, and st13 `Stg_chase_player_timed` (DE2)

Task m7-de2acc1 r1 (2026-12-07, lane `swfix`, BASE `5ea1f67eb7`). User ruling DE2-Q1 (b) (2026-12-01).

**Result.** The accessor is in `include/playerpos.h`. st13 `Stg_chase_player_timed` is FAKEMATCH with it and its split tail
`func_8010D9F8` is a `PS1_ENTRY_ALIAS` line, with nothing added to a lint baseline. The ten baselined D17 sites in the five
sibling copies are **not** changed: `tools/fakematch.py --check` refuses the edit to an already-promoted body (below).

## The accessor

`PLAYER_POS_SVECTOR()` is `((SVECTOR *)D_800B51C4)`, the same in the PS1 and the PC build. `D_800B51C4`, `D_800B51C6`,
`D_800B51C8` and the pad halfword after them are Player_work + 0x14..0x1B, the eight bytes of one SVECTOR, and the original
passes that address as it is. The macro changes no byte (the cast is the one the bodies wrote by hand) and holds no address
(C5). It is not a ps1-split macro, because its two builds do not differ ([P4] wants arms that differ), so it is not in a
`ps1-split macros:` list; devicelint D17 reads the body's own text and finds no hand cast there.

A split form was weighed and left: a PC arm that copies the four halfwords into a temporary SVECTOR (as
`PS1_STGPOS_VECTOR_ARG` does) changes the address the callee receives, which the five sibling functests check
(`(void *)b == D_800B51C4`), for no gain: the four halfwords are adjacent in both builds.

## st13 `Stg_chase_player_timed` (0x8010D928, 268 B with its tail)

- Body: st14's (`src/ovl/st14/interactive_and_patrol_actors.c`), with `PLAYER_POS_SVECTOR()` at the two `func_80031BEC` calls. Marker
  `FAKEMATCH(ps1-split, D7, edited body)` as in st14: the mode word through `PS1_GET_BYTE_QUAD_WORD`, the tail pointer formed at
  the top.
- `PS1_ENTRY_ALIAS(func_8010D9F8, Stg_chase_player_timed, 208, 60, STOP)` replaces the tail's `INCLUDE_ASM` and its FUNCTIONAL
  stop body ([M42], DE2).
- Measured at `b866f35a84` (MJS `261207-173049-273bc7`): `make check: all 251 files byte-identical`; `dualentry: DE2 st13
  func_8010D9F8: live: ... form (i) inside, bounds hold`, `3 site(s) (1 live, 2 pending), 1 PS1_ENTRY_ALIAS line(s), 0
  failure(s)`; `make pc-check` clean; functests `st13_Stg_chase_player_timed` (8035 checks), `st13_func_8010D9F8` and
  `st14_St14_stop_at_crossing_fx_tail` (21 each) PASS; `devicelint --range: 0 finding(s), 0 baseline finding(s) skipped`;
  `fakematch --check: 0 finding(s)` with the one new marked function judged.

## The ten baselined sites: not changed

Sites at BASE (file:function, two `(SVECTOR *)D_800B51C4` each, one baseline entry per site):

| File | Function | Baseline file |
| --- | --- | --- |
| `src/ovl/st09/text_8010A13C.c` | `Stg_chase_player_timed` | `config/lint_baseline/devicelint.ovl.st09.yaml` |
| `src/ovl/st0e/text_8010148C.c` | `Stg_chase_player_timed` | `config/lint_baseline/devicelint.ovl.st0e.yaml` |
| `src/ovl/st14/interactive_and_patrol_actors.c` | `Stg_chase_player_timed` | `config/lint_baseline/devicelint.ovl.st14.yaml` |
| `src/ovl/st1d/patrol_actors.c` | `Stg_chase_player_timed_b` | `config/lint_baseline/devicelint.ovl.st1d.yaml` |
| `src/ovl/st1d/gunner_and_patrol.c` | `Stg_chase_player_timed` | `config/lint_baseline/devicelint.ovl.st1d.yaml` |

The edit was tried inside an MJS job only (the ten sites replaced by `sed` in the job's own clone and committed there, never on
the branch; MJS `261207-173218-730418` at `b866f35a84`). Result:

- `fakematch --check: 5 finding(s)`: one per function, `FAKEMATCH body differs from the body promoted in <commit>:
  `-> pos , ( SVECTOR * )` -> `-> pos , PLAYER_POS_SVECTOR ( ) ,`; after the promotion only comments, verified PC macro swaps,
  shared-header renames and [sym] default-name renames may change`. The tool's macro-swap proof (`macro_swap`) takes one
  function-like macro name for another with the token count unchanged, or one whole `#ifdef VERSION_PC` block for one split
  macro statement; an expression replaced by a macro call is neither.
- `devicelint --range: 3 finding(s)`: the D7 `tail` pointer of st09, st0e and st1d `gunner_and_patrol.c`, baselined today, counts
  again once the body's tokens change ([P20]).

So the edit cannot land without one of: a new proof in `tools/fakematch.py` (an expression replaced by a macro whose PS1
expansion gives the same tokens; the macro's outer parentheses would have to go or be ignored by the comparison), reviewed
`config/lint_accepted.yaml` entries, or a ruling. That is a rule decision, not this task's: question DE2ACC-Q1 in the report.
Nothing of the trial is on the branch, and the ten baseline entries stand.

Other `(SVECTOR *)D_800B51C4` sites: 273 in `src/` at BASE, 271 at the tip (st13's two gone). Out of
scope here; the accessor is there for them.
