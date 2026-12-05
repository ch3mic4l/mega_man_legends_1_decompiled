# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| decomp | m7-namepass46 r1 (mml-m7-namepass46-r1): `docs/claims.md` (own row), `src/ovl/support/text.c`, `src/pc/functest/support_Support_draw_weapon_gauge.c`, `src/pc/functest/support_Support_roll_enhance_choice.c`, `src/pc/functest/support_Support_open_step.c`, `src/pc/functest/support_Support_roll_enhance_weapon.c`, `src/pc/functest/support_Support_draw_frame.c`, `src/pc/functest/support_Support_data_talk_step.c`, `src/pc/functest/support_Support_draw_weapon_list.c`, `src/pc/functest/support_Support_roll_change_weapon.c`, `src/pc/functest/support_Support_roll_talk_step.c`, `config/symbols.us.ovl.support.txt`, `docs/naming/support.md`, `docs/naming-log/support.md`, `src/ovl/st1d/text_801108AC.c` (Stg_watch_update's four previous-mask words only), `config/symbols.us.ovl.st1d.txt`, `docs/naming/st1d.md`, `docs/naming-log/st1d.md`, `docs/pc-playthrough.md`, `docs/pc-card-t9.md`, `docs/hard-ptrorder.md` (leftover support/st1d D_ data names; identifier-only) | released; support 19 + st1d 4 data names; local test: lane tip (orchestrator) |
| decomp | m7-decompsync1 r1 (mml-m7-decompsync1-r1): `docs/claims.md` (own row); `config/symbols.us.main.txt` and `docs/naming/main-80040000.md` (one copy of the 0x800C0C48 `Display_buffers` row, only if the master merge doubled it) | released 2026-12-05: master merge `45924b965a` (`tools/pc/closure.py` and `tests/test_closure.py` taken from master: m7-closurenamed2's fix replaces this lane's `d34d348c37`); master holds no 0x800C0C48 row yet (m7-namepass31 not merged), so the symbols file and docs/naming/main-80040000.md were not edited; MJS 261205-124403-43c799 at `bd27c9cb59`: make check, make pc, the four gamedb1 functests, make pc-check, make hygiene all exit 0; local test: lane tip (orchestrator) |

## Coordination point: `game_80037534.c`

`func_8003B140` (the root) and `func_8003BC44` are C already (FUNCTIONAL, decomp lane). Their three asm callees
`func_8003BD0C`, `func_8003BDC0` and `func_8003B420` were reserved for the card task T7 r2 (lane 3) because the save-data
packer `func_80065064` calls `func_8003B140` and so reaches them. Done 2026-10-07 (m7-card-t7 r2): all three are C in
`src/main/game_80037534.c`, MATCHING (byte-identical by `make check`), so the decomp lane has nothing left there. Nothing in
`game_80037534.c` is claimed any more.

## Coordination point: M11 Windows shared files (2026-12-01)

The user lifted the M11 hold on 2026-12-01; several Windows tasks run at once on different lanes, all on top of m7-winspike1
(farmhits `73a9832057`). Three files are shared by every M11 task and are not claimed exclusively by any of them:
`tools/pc/win/configure_win.py`, `tools/pc/win/run_remote.py` and `docs/pc-windows.md`. Each M11 task lists them in its own claim row
with the note `shared M11`, and edits them additively: a new program, test or option goes in as its own block next to the existing
ones; no reformatting, renaming or moving of code another task may be editing. Only m7-wincfg1 restructures `configure_win.py` (its
standalone configure); the program table keeps its shape so the others' blocks merge. In `docs/pc-windows.md` each task updates its
own rows of the dependency table and the task list, nothing else. Each task uses its own folder on the Windows PC, under `C:\MML1` (user 2026-12-01: `--dir C:\MML1\mml-<task>`; nothing new at the top of C:).
