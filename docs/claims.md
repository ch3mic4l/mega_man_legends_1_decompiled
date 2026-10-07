# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`).

| lane | scope | state |
|---|---|---|
| 3 | `src/main/game_80064060.c`, the card layer, Group A (`docs/pc-card.md` 8.1): `func_8006491C`, `func_80064984`, `func_800649EC`, `func_80064A34`, `func_80064A7C`, `func_80064B60`, `func_80064C08`, `func_80064CB8`, `func_80064D74`, `func_80064EA4`, `func_80064F8C` (11 functions) | done 2026-10-07 (m7-card-t7 r1-r4): nine MATCHING, `func_80064A7C` and `func_80064C08` FUNCTIONAL with tests |
| 3 | the card-file pair of Group B: `func_80065064` (the save-data packer) and `func_80067D10` | done 2026-10-07 (m7-card-t7 r2): both MATCHING in `src/main/game_80064060.c` |
| 3 | `func_80064BB4`, `func_80064FF0` | not claimed: dead (no static reference), they stay asm (user decision) |
| decomp | `src/ovl/st00/text.c` (the stage path) | in progress |

## Coordination point: `game_80037534.c`

`func_8003B140` (the root) and `func_8003BC44` are C already (FUNCTIONAL, decomp lane). Their three asm callees
`func_8003BD0C`, `func_8003BDC0` and `func_8003B420` were reserved for the card task T7 r2 (lane 3) because the save-data
packer `func_80065064` calls `func_8003B140` and so reaches them. Done 2026-10-07 (m7-card-t7 r2): all three are C in
`src/main/game_80037534.c`, MATCHING (byte-identical by `make check`), so the decomp lane has nothing left there. Nothing in
`game_80037534.c` is claimed any more.
