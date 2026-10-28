# hard.md continued: m7-statefam1

(`docs/hard-*.md` continue `docs/hard.md` to stay under the 512 KB cap of `tools/check_hygiene.py`.)

## m7-statefam1 (r1): four cursor-menu state machines in game_8006259C.c

`func_80063058`, `func_80063334`, `func_80063604`, `func_800638D8` (720-732 B each) are one pattern: a record with a state byte, a cursor, a
selected-row copy and two format-string rows. All four are FUNCTIONAL with one shared functest (`src/pc/functest/Dbg_menu_step.c`).

Why not MATCHING: the original was built with `-G0`. At the main unit's `-G32` the scalar externs (`D_800987D4`, `D_800B531A/B`, `D_800B5321/3`)
become `$gp`-relative, which does not link and does not match. Declaring them `[]` keeps `lui` addressing but leaves residue.

| Function | `-G32` plain (lines) | `-G0` via `tools/diff.py FUNC -G 0` | State |
|---|---|---|---|
| `func_80063058` | 14 (with `[]` externs) | 8 lines, score 40 (shifts only) | FUNCTIONAL |
| `func_80063334` | not measured | 12 lines, score 315 (`li a0,2` / hold compare differ, unresolved) | FUNCTIONAL |
| `func_80063604` | not measured | 8 lines, score 40 (shifts only) | FUNCTIONAL |
| `func_800638D8` | not measured | 8 lines, score 40 (shifts only) | FUNCTIONAL |

Question for the user (D1 gate): approve a `-G0` cut for this block of `game_8006259C.c` (precedents: `game_80031618.c` 2026-10-26,
`func_80013FB8` 2026-10-27, `game_8001F23C.c` blocks). Three of four are then expected to be MATCHING from the same C.

Cross-file declaration conflicts that predate this task (xdeclcheck, each global declared two ways in other units, so no choice here satisfies
all): `D_800987D4` (scalar in `game_8001FE38.c` / `game_8002037C.c`, `s8[]` in `game_800485E4.c`), `D_800C1B64` (`u8[]` in `game.c` /
`game_80064060.c`, `s8[]` in `game_8003BE40.c` / `game_8005ECE0.c`). This task follows the majority and casts the signed reads.

## m7-statefam1 (r2): the -G0 cut (D1 amendment 2026-10-28, fifteenth)

`game_8006259C.c` is cut in three: `game_8006259C.c` (-G32, up to `func_80062CF0`), `game_80063058.c` (the four state machines, -G0) and
`game_80063BA8.c` (the rest, -G32). Only the four FUNCTIONALs move to -G0, so no MATCHING function changes unit settings. `make check` byte-identical.

Figures (`tools/diff.py FUNC --nonmatching`, differing lines), same C in all columns (`[]` externs as in r1):

| Function | before the cut, `-G32` | after the cut, `-G0` |
|---|---|---|
| `func_80063058` | 19 | 18 |
| `func_80063334` | 26 | 45 |
| `func_80063604` | 13 | 29 |
| `func_800638D8` | 22 | 35 |
