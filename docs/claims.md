# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| lane4 | m7-waitlimit3 r1 (mml-m7-waitlimit3-r1): `docs/claims.md` (own row), `tools/orch_wake.py`, `tests/test_orch_wake.py` | released 2026-12-04 (done; local test: lane tip, orchestrator) |
| lane4 | m7-retrodocs2 r1 (mml-m7-retrodocs2-r1): `docs/claims.md` (own row), `CLAUDE.md`, `docs/PLAN.md`, `docs/team.md`, `docs/lane-rules.md` | released: last stale `make check` wording fixed (RETRO-Q1 follow-up); local test: lane tip (orchestrator) |
| decomp | m7-waitlimit2 r1: `tools/orch_wake.py`, `tests/test_orch_wake.py`, `docs/commands.md` | released 2026-12-04 (done; local test: lane tip, orchestrator) |
| lane4 | m7-namepass31 r1 (mml-m7-namepass31-r1), main-only data identifiers and their references only, names only, byte-identical: `docs/claims.md` (own row), `src/main/game.c`, `src/main/game_800155A4.c`, `src/main/game_80017618.c`, `src/main/game_8001DDE4.c`, `src/main/game_8001F23C.c`, `src/main/game_800358F0.c`, `src/main/game_80037534.c`, `src/main/game_8003B5B4.c`, `src/main/game_8003B8B0.c`, `src/main/game_8003BE40.c`, `src/main/game_800426F8.c`, `src/main/game_80043F34.c`, `src/main/game_80047318.c`, `src/main/game_800485E4.c`, `src/main/game_8005ECE0.c`, `src/main/game_8006259C.c`, `src/main/game_80063BA8.c`, `src/main/game_80064060.c` (outside the functions a live task holds: Actor_pools_update_distances, Fx_grid_draw, Screen_curtain_draw, Effect_scale_start, Stage_fade_step, the Map_* collision functions of mapcoll2), `include/*.h` (declarations of the renamed data), `src/pc/functest/*` and `src/pc/game/*` (references), `config/symbols.us.main.txt`, `config/*.yaml` and `config/lint_baseline/extentlint.main.*.yaml` (keys of renamed symbols), `src/main/game_800203A8.c` (Player_draw_mesh_parts and its declarations only), `src/main/game_8001FE38.c`, `src/main/game_8002E3D0.c`, `src/main/game_80031618.c`, `redux/jev_probe.lua` (one comment), `src/main/game_8003450C.c`, `src/main/game_8003545C.c`, `docs/*.md`, `docs/hard/*.md`, `docs/playthrough/*.md`, `docs/naming/notes.md` and `tools/statecmp.py` (mentions tools/rename.py rewrites), `docs/naming/main-80010000.md`, `docs/naming/main-80040000.md`, `docs/naming-log/main-80010000.md`, `docs/naming-log/main-80040000.md` | released 2026-12-04: done, pending merge (report `.team/m7-namepass31-r1-report.md`) |
| lane6 | m7-backlogplan6 r1 (mml-m7-backlogplan6-r1): `docs/claims.md` (own row); planning only, read elsewhere | released; planning only, no code change; local test: lane tip (orchestrator) |
| lane6 | m7-opusform6 r1 (mml-m7-opusform6-r1): `docs/claims.md` (own row), `docs/hard/hard-m7-opusform6.md`, `src/main/game_8002E3D0.c` (func_8002EE90 and func_8002EA50 only), `src/pc/functest/func_8002EE90.c`, `src/pc/functest/func_8002EA50.c`, `docs/naming/main-80010000.md`, `docs/naming-log/main-80010000.md` | released; both stay FUNCTIONAL pending OF6-Q1; local test: lane tip (orchestrator) |
| lane6 | m7-supgauge2 r1 (mml-m7-supgauge2-r1): `docs/claims.md` (own row), `src/ovl/support/text.c` (Support_draw_weapon_gauge, Support_draw_frame, Support_draw_weapon_list and the D_80098934 declaration only), `include/support.h` (the D_80098934 declaration), `config/xdecl_exceptions.yaml`, `docs/hard/hard-m7-supgauge1.md`, `docs/naming/support.md` (the gauge's row) | released; Support_draw_weapon_gauge FAKEMATCH(carry-temp); local test: lane tip (orchestrator) |
| lane6 | m7-of6apply1 r1 (mml-m7-of6apply1-r1): `docs/claims.md` (own row), `config/compilers.yaml`, `config/xdecl_exceptions.yaml`, `src/main/game_8002E3D0.c` (func_8002EA50, func_8002EE90 and the D_8009888C declaration only), `tests/test_compilers_config.py`, `docs/compiler.md`, `docs/hard/hard-m7-opusform6.md` | released; func_8002EA50 and func_8002EE90 MATCHING (OF6-Q1); local test: lane tip (orchestrator) |
| lane6 | m7-supgauge2fix1 r1 (mml-m7-supgauge2fix1-r1): `docs/claims.md` (own row), `src/ovl/support/text.c` (Support_draw_weapon_list, and the Support_draw_weapon_gauge marker comment), `src/pc/functest/support_Support_draw_weapon_gauge.c` (header comment), `docs/hard/hard-m7-supgauge1.md` | released; SUP2-Q1 (a) applied (extentlint 0), two P3 comment fixes; local test: lane tip (orchestrator) |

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
