# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| decomp | m7-farmnode2 r1 (mml-m7-farmnode2-r1): merge of branch `farmnode1` (`tools/pc/pc_farm_build.py` `--where`, `tests/test_pc_farm_build.py`, `tools/pc/functest_farm.py`, `docs/commands.md`), `tools/orch/retro_queue.py` (retro on the Sol coder model), `tests/test_retro_queue.py`, `tools/orch/README.md` | in progress |
| farmnode1 | m7-farmnode1 r1-r2: `tools/pc/pc_farm_build.py --where any/nfs/local` (default any): the PC build may land on the node chris-box, staged in both copies with the same ownership protocol, from `ebaa3f6c8`, no master merge | released: merged into decomp by m7-farmnode2 r1 (2026-11-27): master's own `--where` from m7-tiptest1 kept, farmnode1's `probe_node(need_data=False)` ported; was: code done 2026-11-10: real runs on `b53e1bebc` (local and any on chris-box, nfs on aramis-farm, PASS, no folder left either side; node vs share programs identical but for the run-folder token in debug info); `tools/autodecomp_farm.py` default left at nfs; r2 2026-11-11: a node that fails after its check (mkdir, upload, ssh) is cleaned, then the share goes on with `--where nfs` (exit 2, no submit, when the node's cleanup is unconfirmed); real `--where any` run on `c46dfe2d3` PASS (node staged and cleaned; the farm placed it on aramis-farm, chris-box full) |
| None | m7-retrotool8 r1 (mml-m7-retrotool8-r1, branch `decomp`): retro 2026-11-27 #1/#3 regression pairs and task-state checks: `tests/test_namepreflight_manifest.py`, `tests/test_reportlint.py`, `tests/test_lint_baseline.py`, `tests/test_flowreport.py`, `tests/test_namepreflight_evidence.py`, `tests/test_claimslint.py`, `tools/namepreflight.py` (live states), `tools/claimslint.py` (archive sweep), `docs/lane-rules-naming.md` ([N2] rule line), `docs/commands.md` (the namepreflight row's live states and the claimslint row's `--archive` sentence only; the parked m7-farmnode2 r1 of this lane claims other rows) | released: committed on `decomp` (m7-retrotool8 r1), in review; farm test: lane tip (orchestrator) |

## Coordination point: `game_80037534.c`

`func_8003B140` (the root) and `func_8003BC44` are C already (FUNCTIONAL, decomp lane). Their three asm callees
`func_8003BD0C`, `func_8003BDC0` and `func_8003B420` were reserved for the card task T7 r2 (lane 3) because the save-data
packer `func_80065064` calls `func_8003B140` and so reaches them. Done 2026-10-07 (m7-card-t7 r2): all three are C in
`src/main/game_80037534.c`, MATCHING (byte-identical by `make check`), so the decomp lane has nothing left there. Nothing in
`game_80037534.c` is claimed any more.
