# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| lane6 | m7-backlogplan6 r1 (mml-m7-backlogplan6-r1): `docs/claims.md` (own row); planning only, read elsewhere | released; planning only, no code change; local test: lane tip (orchestrator) |
| lane6 | m7-opusform6 r1 (mml-m7-opusform6-r1): `docs/claims.md` (own row), `docs/hard/hard-m7-opusform6.md`, `src/main/game_8002E3D0.c` (func_8002EE90 and func_8002EA50 only), `src/pc/functest/func_8002EE90.c`, `src/pc/functest/func_8002EA50.c`, `docs/naming/main-80010000.md`, `docs/naming-log/main-80010000.md` | released; both stay FUNCTIONAL pending OF6-Q1; local test: lane tip (orchestrator) |
| lane6 | m7-supgauge2 r1 (mml-m7-supgauge2-r1): `docs/claims.md` (own row), `src/ovl/support/text.c` (Support_draw_weapon_gauge, Support_draw_frame, Support_draw_weapon_list and the D_80098934 declaration only), `include/support.h` (the D_80098934 declaration), `config/xdecl_exceptions.yaml`, `docs/hard/hard-m7-supgauge1.md`, `docs/naming/support.md` (the gauge's row) | released; Support_draw_weapon_gauge FAKEMATCH(carry-temp); local test: lane tip (orchestrator) |
| lane6 | m7-of6apply1 r1 (mml-m7-of6apply1-r1): `docs/claims.md` (own row), `config/compilers.yaml`, `config/xdecl_exceptions.yaml`, `src/main/game_8002E3D0.c` (func_8002EA50, func_8002EE90 and the D_8009888C declaration only), `tests/test_compilers_config.py`, `docs/compiler.md`, `docs/hard/hard-m7-opusform6.md` | released; func_8002EA50 and func_8002EE90 MATCHING (OF6-Q1); local test: lane tip (orchestrator) |
| lane6 | m7-supgauge2fix1 r1 (mml-m7-supgauge2fix1-r1): `docs/claims.md` (own row), `src/ovl/support/text.c` (Support_draw_weapon_list, and the Support_draw_weapon_gauge marker comment), `src/pc/functest/support_Support_draw_weapon_gauge.c` (header comment), `docs/hard/hard-m7-supgauge1.md` | released; SUP2-Q1 (a) applied (extentlint 0), two P3 comment fixes; local test: lane tip (orchestrator) |
| lane6 | m7-retrotool21 r1 (mml-m7-retrotool21-r1): `docs/claims.md` (own row), `tools/mjs/namepreflight_job.py` (new), `tools/mjs/namepreflight_entry.py` (new), `tests/test_namepreflight_job.py` (new), `tools/namepreflight.py` (the --servbot-state snapshot reader only), `tests/test_namepreflight.py` (snapshot tests), `docs/mjs.md` (one new section), `docs/commands.md` (namepreflight rows only) | released; tools/mjs/namepreflight_job.py (namepreflight --evidence in MJS, real run on namepass34 identical to the pane run); local test: lane tip (orchestrator) |
| lane6 | m7-namepass43 r1 (mml-m7-namepass43-r1): `docs/claims.md` (own row), `src/ovl/st1a/text.c`, `src/ovl/st1a/text_80103CB8.c`, `src/ovl/st1a/text_80105278.c`, `src/ovl/st1a/text_80107D68.c`, `src/ovl/st1a/text_8010C530.c`, `src/ovl/st1a/text_80113460.c`, `src/ovl/st1a/text_80123C00.c`, `src/ovl/st1a/text_80124060.c`, `src/ovl/st1a/text_8012B97C.c` (not text_80117BCC.c, text_8011C870.c, text_80127AE4.c: fablepass11/12), `src/ovl/st00/*.c` (all 8 files), `include/ovl/st1a_decls.h`, `include/ovl/stgspawnpass.h`, `include/ovl/st00_handlers.h`, `include/ovl/st00_actorstep.h`, `config/symbols.us.ovl.st1a.txt`, `config/symbols.us.ovl.st00.txt`, `docs/naming/st1a.md`, `docs/naming/st00.md`, `docs/naming/notes.md`, `docs/naming-log/st1a.md`, `docs/naming-log/st00.md`, `src/pc/functest/func_8002EA50.c`, `src/pc/functest/func_8002EE90.c` (comment lines only); identifier-only data renames | live |
| lane6 | m7-namepass43 r1 (mml-m7-namepass43-r1), second row: the functests that declare renamed overlay data, identifiers only: `src/pc/functest/st03_Stg_near_mode2_pick.c`, `src/pc/functest/st14_Stg_actor_hops_forward.c`, `src/pc/functest/st00_Stg_throwable_fly.c`, `src/pc/functest/st00_Stg_step_launched_object_blink_out.c` | live |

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
