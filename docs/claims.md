# Claims

Who works on what, so two lanes do not take the same function. One line per claim: lane, scope, state. Update it in the
same commit that finishes or drops a claim. This file keeps the live rows only: open claims, and released ones until the next sweep (`tools/claimslint.py --archive`) moves them to the end of `docs/claims-archive.md` (append-only, every row that is over; m7-claimsarch1, 2026-11-27). Lane 3 is the PC port (`~/MML1-lane3`, branch `lane3`), the decomp lane is
`~/MML1-decomp` (branch `decomp`). The match lane (`~/MML1-match`, branch `match`) converts overlay functions (every overlay except st00) to byte-matching C, easiest first. Lane 4 is `~/MML1-lane4` (branch `lane4`): main, MATCHING only, easiest first. Lane 5 is `~/MML1-lane5` (branch `lane5`): the SHL overlays and SUPPORT (all their functions, a family whose copies are all there), then single functions of `st10`-`st17` (no copy in another stage overlay), MATCHING only, easiest first. Lane 6 is `~/MML1-lane6` (branch `lane6`): the overlays st18 to st1e, single functions only (no copies in other overlays), MATCHING only, easiest first.

| lane | scope | state |
|---|---|---|
| lane4 | m7-r4latch1 r1 (mml-m7-r4latch1-r1): R4a reverb send latched at key-on ([R], user ruling 2026-11-27): `src/pc/spu/{mix.c,voice.c,spu.h}`, `src/pc/sputest/sputest.c`, `tools/pc/r4_send.py` and its test, `tests/test_native_sound_probe.py` (its mixer stub, found by mergetests-range), `docs/sound-d9-reverb.md`, `docs/sound-d9-plan.md` S20 row, `docs/playthrough/README.md` blocker line, the hybrid-rule list; live running/parked tasks (cdphase5, mainpromo7, farmnode2) name none of these | released: send latched at the key on's sample ([R]); Redux capture replays exactly through it; S20 still FAIL 15/122 (retimed 122/167), next divergence named in docs/sound-d9-reverb.md; farm test: lane tip (orchestrator) |
| lane4 | m7-flowalert1 r1 (mml-m7-flowalert1-r1): flow-report alerts `coder_starved_minutes`, early warning, context size, per-key realert; `tools/flowreport.py`, `tests/test_flowreport.py`, `tools/session_cycle.py`, `tests/test_session_cycle.py`, `tools/orch/README.md`, `config/flowreport.yaml` (its defaults table), `docs/team.md` (flow-report section only) | released: coder_starved_minutes, coder_type_queue_below, orch_context_tokens with a 30-min repeat; session_cycle accepts `auto-compact next`; farm test: lane tip (orchestrator) |
| lane4 | m7-retrotool9 r1 (mml-m7-retrotool9-r1): obligation-table lint checks [O1]-[O9], [L1]-[L2] (retro 2026-11-27 #2); `tools/reportlint.py`, `tests/test_reportlint.py`, `docs/commands.md` (the reportlint rows only) | released: [O1]-[O9], [L1]-[L2] in tools/reportlint.py with 9 regression pairs; farm test: lane tip (orchestrator) |
| lane4 | m7-flowalert1fix r1 (mml-m7-flowalert1fix-r1): the starvation alert uses Servbot's dispatchability rules (identity, terminal, idle/done and `interactive_ready`; Herdr unreadable: skipped); `tools/flowreport.py`, `tests/test_flowreport.py`, `tools/orch/README.md` | released: coder_starved_minutes counts only panes Servbot would dispatch to (interactive_ready True, identity, terminal); Herdr unreadable skips it; farm test: lane tip (orchestrator) |
| lane4 | m7-flowalert1fix r2 (mml-m7-flowalert1fix-r2): agent_states() keeps only what Servbot's `herdr.parse_agent` keeps (pane/terminal ids `\S+`, `agent_session`); `tools/flowreport.py`, `tests/test_flowreport.py` | released: agent_states() parses with Servbot's own herdr.parse_agent (exact mirror only when it cannot be imported); farm test: lane tip (orchestrator) |
| lane4 | m7-retrotool9fix r1 (mml-m7-retrotool9fix-r1): O6 per-experiment identity, distinct carried-repair keys, L1/L2 real recipe commands; `tools/reportlint.py`, `tests/test_reportlint.py` | running |

## Coordination point: `game_80037534.c`

`func_8003B140` (the root) and `func_8003BC44` are C already (FUNCTIONAL, decomp lane). Their three asm callees
`func_8003BD0C`, `func_8003BDC0` and `func_8003B420` were reserved for the card task T7 r2 (lane 3) because the save-data
packer `func_80065064` calls `func_8003B140` and so reaches them. Done 2026-10-07 (m7-card-t7 r2): all three are C in
`src/main/game_80037534.c`, MATCHING (byte-identical by `make check`), so the decomp lane has nothing left there. Nothing in
`game_80037534.c` is claimed any more.
