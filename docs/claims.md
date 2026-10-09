# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`).

| lane | scope | state |
|---|---|---|
| 3 | `src/main/game_80064060.c`, the card layer, Group A (`docs/pc-card.md` 8.1): `func_8006491C`, `func_80064984`, `func_800649EC`, `func_80064A34`, `func_80064A7C`, `func_80064B60`, `func_80064C08`, `func_80064CB8`, `func_80064D74`, `func_80064EA4`, `func_80064F8C` (11 functions) | done 2026-10-07 (m7-card-t7 r1-r4): nine MATCHING, `func_80064A7C` and `func_80064C08` FUNCTIONAL with tests |
| 3 | the card-file pair of Group B: `func_80065064` (the save-data packer) and `func_80067D10` | done 2026-10-07 (m7-card-t7 r2): both MATCHING in `src/main/game_80064060.c` |
| 3 | `func_80064BB4`, `func_80064FF0` | not claimed: dead (no static reference), they stay asm (user decision) |
| 3 | the card screens, Group C (`docs/pc-card.md` 8.1; m7-card-t8): `func_80065384`, `func_80065E08`, `func_80067884` (in `src/main/game_80064060.c`), `func_8006689C`, `func_80066F40`, `func_80067174`, `func_800665FC`, `func_80066664`, `func_800666D8`, `func_80066714`, `func_80066764`, `func_80066D60`, `func_80066E48`, `func_8006779C` and the draw helper `func_8005382C` (`src/main/game_800485E4.c`) (15 functions, 9,052 bytes) | done 2026-10-07 (m7-card-t8 r1): 9 MATCHING, 6 FUNCTIONAL (`func_8005382C`, `func_80066764`, `func_8006689C`, `func_80065384`, `func_80065E08`, `func_80067174`) with `pc_functest` tests |
| 3 | `func_80013CA0` (`src/main/game.c`, the title's Continue object, the caller of the card screens) | done 2026-10-07 (m7-card-t8 r1): MATCHING. The Continue path now stops at `func_80062368` (296 bytes, not Group C; called from `func_80013CA0`, `func_80013E0C`, `func_8005EC34`), not claimed |
| 3 | `func_80062368` (296 B, the Continue path's stop; callers `func_80013CA0`, `func_80013E0C`, `func_8005EC34`) and the non-Group-C asm functions on the path past the card choice (load/save screens, at most 5; m7-card-t8f), `func_80065AA8` if it is on that path | done 2026-10-08 (m7-card-t8f r1): `func_80062368`, `func_800546B0`, `func_80054798`, `func_80054ADC`, `func_80054B4C` MATCHING, `func_8005AB78` FUNCTIONAL (`src/main/game_800485E4.c`); `func_80065AA8` is not on the path. The path now stops at `func_800555F4` (the message-window engine: 16 asm functions, 6,568 B, are left on the card screens' path, listed in `docs/pc-card.md` "T8 follow-up"), not claimed |
| 3 | the message-window engine on the card screens' path, round 2 (m7-card-t8g; at most 8 functions, in the path table's order, callers first; `src/main/game_800485E4.c`): `func_800555F4`, `func_8005ACA8` (1,964 B, FUNCTIONAL-first), `func_8005BC90`, `func_8005BCE4`, `func_80056128`, `func_80054BB4`, `func_80054BEC`, `func_8005457C`. Left for a later round: `func_8005459C`, `func_80054E54` (1,200 B, FUNCTIONAL-first, now the Continue path's stop), `func_80056148`, `func_8005A858`, `func_80055304`, `func_80054700`, `func_80055688`, `func_8001FE38` (1,348 B, FUNCTIONAL-first, `src/main/game_8001F23C.c`) | done 2026-10-08 (m7-card-t8g r1): `func_800555F4`, `func_8005BC90`, `func_80056128`, `func_80054BB4`, `func_80054BEC`, `func_8005457C` MATCHING, `func_8005BCE4` and `func_8005ACA8` FUNCTIONAL with tests |
| 3 | the rest of the card screens' path (m7-card-t8h; at most 8 functions, in the path table's order): `func_80054E54` (1,200 B, FUNCTIONAL-first, the Continue path's stop), `func_8005459C`, `func_80056148`, `func_8005A858` (`src/main/game_800485E4.c`), then the load screen's `func_80055304`, `func_80054700`, `func_80055688` (`src/main/game_800485E4.c`) and `func_8001FE38` (1,348 B, FUNCTIONAL-first, `src/main/game_8001F23C.c`) | done 2026-10-08 (m7-card-t8h r1): `func_8005459C`, `func_80056148`, `func_8005A858`, `func_80055304`, `func_80054700`, `func_80055688` MATCHING; `func_80054E54`, `func_8001FE38` FUNCTIONAL with tests |
| decomp | `src/ovl/st00/text.c` (the stage path) | in progress |

## Coordination point: `game_80037534.c`

`func_8003B140` (the root) and `func_8003BC44` are C already (FUNCTIONAL, decomp lane). Their three asm callees
`func_8003BD0C`, `func_8003BDC0` and `func_8003B420` were reserved for the card task T7 r2 (lane 3) because the save-data
packer `func_80065064` calls `func_8003B140` and so reaches them. Done 2026-10-07 (m7-card-t7 r2): all three are C in
`src/main/game_80037534.c`, MATCHING (byte-identical by `make check`), so the decomp lane has nothing left there. Nothing in
`game_80037534.c` is claimed any more.
