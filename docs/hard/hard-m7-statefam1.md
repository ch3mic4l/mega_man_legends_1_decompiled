# hard.md continued: m7-statefam1

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-statefam1 (r1): four cursor-menu state machines in game_8006259C.c

`Dbg_menu_step_normal_weapon`, `Dbg_menu_step_headgear`, `Dbg_menu_step_pad_layout`, `func_800638D8` (720-732 B each) are one pattern: a record with a state byte, a cursor, a
selected-row copy and two format-string rows. All four were FUNCTIONAL in r1 (three MATCHING since r2; `Dbg_menu_step_headgear` FUNCTIONAL again since r3, see below) with one shared functest (`src/pc/functest/Dbg_menu_step.c`).

Why not MATCHING: the original was built with `-G0`. At the main unit's `-G32` the scalar externs (`Debug_text_page`, `Player_headgear_setting/B`, `D_800B5321/3`)
become `$gp`-relative, which does not link and does not match. Declaring them `[]` keeps `lui` addressing but leaves residue.

| Function | `-G32` plain (lines) | `-G0` via `tools/diff.py FUNC -G 0` | State |
|---|---|---|---|
| `Dbg_menu_step_normal_weapon` | 14 (with `[]` externs) | 8 lines, score 40 (shifts only) | FUNCTIONAL |
| `Dbg_menu_step_headgear` | not measured | 12 lines, score 315 (`li a0,2` / hold compare differ, unresolved) | FUNCTIONAL |
| `Dbg_menu_step_pad_layout` | not measured | 8 lines, score 40 (shifts only) | FUNCTIONAL |
| `func_800638D8` | not measured | 8 lines, score 40 (shifts only) | FUNCTIONAL |

Question for the user (D1 gate): approve a `-G0` cut for this block of `game_8006259C.c` (precedents: `game_80031618.c` 2026-10-26,
`func_80013FB8` 2026-10-27, `game_8001F23C.c` blocks). Three of four are then expected to be MATCHING from the same C (`Dbg_menu_step_headgear` stays FUNCTIONAL, see r3 below).

Cross-file declaration conflicts that predate this task (xdeclcheck, each global declared two ways in other units, so no choice here satisfies
all): `Debug_text_page` (scalar in `game_8001FE38.c` / `game_8002037C.c`, `s8[]` in `game_800485E4.c`), `Game_pad_mask_selection` (`u8[]` in `game.c` /
`game_80064060.c`, `s8[]` in `game_8003BE40.c` / `game_8005ECE0.c`). This task follows the majority and casts the signed reads.

## m7-statefam1 (r2): the -G0 cut (D1 amendment 2026-10-28, fifteenth)

`game_8006259C.c` is cut in three: `game_8006259C.c` (-G32, up to `func_80062CF0`), `game_80063058.c` (the four state machines, -G0) and
`game_80063BA8.c` (the rest, -G32). Only the four FUNCTIONALs move to -G0, so no MATCHING function changes unit settings. `make check` byte-identical.

Figures (`tools/diff.py FUNC --nonmatching`, differing lines), same C in all columns (`[]` externs as in r1):

| Function | before the cut, `-G32` | after the cut, `-G0` |
|---|---|---|
| `Dbg_menu_step_normal_weapon` | 19 | 18 |
| `Dbg_menu_step_headgear` | 26 | 45 |
| `Dbg_menu_step_pad_layout` | 13 | 29 |
| `func_800638D8` | 22 | 35 |

With `[]` externs the cut gains nothing (the `-G0` compiler keeps one address register across the accesses). With the originals' scalar
spellings in the `-G0` file (`Debug_text_page`, `Player_headgear_setting/B`, `D_800B5321/3`: each access gets its own `lui`, as in the original) it does:

| Function | `-G0`, scalar externs | State |
|---|---|---|
| `Dbg_menu_step_normal_weapon` | MATCH | MATCHING |
| `Dbg_menu_step_headgear` | 4 lines, score 275 | FUNCTIONAL (r2 matched it with the `(i = 2)` device; r3 reverted, below) |
| `Dbg_menu_step_pad_layout` | MATCH | MATCHING |
| `func_800638D8` | MATCH | MATCHING |

Declaration reconciliation (xdeclcheck `--range 7b85ab302 HEAD` clean): `Game_pad_mask_selection` is one `extern s8 Game_pad_mask_selection[];` in `include/scene.h`
(local copies removed, `make check` byte-identical). `Debug_text_page` and `Player_headgear_setting/B`, `D_800B5321` stay scalar in the `-G0` files only
(measured 18/45/29/35 lines with `[]`); `config/xdecl_exceptions.yaml` records each pair with that reason.

Farm permuter (`tools/permute_farm.py`, one run for the near-miss):

| Function | Job | Result |
|---|---|---|
| `Dbg_menu_step_headgear` | `s8dbmsut`, 3651 iterations, 27 s (r2) | best score 0 (MATCH) only as `rec->hold == (i = 2)`, a dead store parking the constant 2 in a local: a scheduling device, so not MATCHING (review P2, r3) |
| `Dbg_menu_step_headgear` | `sajes9p2`, 6478 iterations, 139 s, 8 cores (r3) | from the plain `rec->hold == 2` base: the only score-0 hit is `i = 2; if (rec->hold == i)`, the same device. Manual forms (`2 == rec->hold`, one-case `switch`, `hold - 2 == 0`) all stay at 4 lines, score 275 |

r3 ruling: no device-free matching form found, so `Dbg_menu_step_headgear` is FUNCTIONAL (plain C under `#ifdef NON_MATCHING`, `INCLUDE_ASM` otherwise; the original loads the constant 2 before the hold read). Its Dbg_menu_step functest row stays and is the equivalence test.

The three others matched without the permuter. formlint then asked for the `s8 sel;` local and the `(s8)` narrowings in all four (each site
carries a `NEEDED` comment with its figures). The Dbg_menu_step functest stays: it is the equivalence test of the FUNCTIONAL `Dbg_menu_step_headgear` and also covers the three MATCHING ones
on the PC build (its callee wraps are shared with `Actor_stage_reset`'s test).
