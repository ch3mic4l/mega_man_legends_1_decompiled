# Swarm tooling (archive)

The Haiku/Sonnet/Sol swarm machinery as last used (waves to 2026-11-06), copied unchanged from the untracked `.team/swarm/` on
2026-11-15 so it survives (user: commit the tools worth keeping). The header comments still say "not committed"; that was true when
they were written. Swarms are on hold (a new wave needs the user's go).

The scripts keep their old layout: `SWARM_S` (default `~/MML1/.team/swarm`) is both the helper-script directory and the state
(queue, work, logs); worker trees are `~/MML1-sww/wNN` (`mktrees.sh`, deleted after each wave), the integration tree `~/MML1-swarm`.
To run a wave again, copy these into `.team/swarm/` (or point `SWARM_S` at a state directory beside a copy) and use the tracked
`tools/extentlint.py` and `tools/xdeclcheck.py`, which are newer than the swarm-time copies. Notes on how waves went:
`docs/model-routing.md`; the worker brief and wave plans stay in `.team/swarm/` (local).

| Script | Role |
|---|---|
| `swarm.sh` | Worker helper: one unit file per worker, start / finish with the guards below. |
| `fam.sh`, `famapply.py`, `famtable.sh`, `famverify.sh` | Family mode: one function's C applied to its identical-asm copies, checked. |
| `daemon.sh`, `daemon-batch.sh` | Integration daemons: apply queued patches, `make check` + `make pc-check`, commit or reject. |
| `mktrees.sh`, `synctrees.sh`, `treemtime.py` | Per-worker git worktrees and their build-state mtimes. |
| `splice.py` | Integrate a patch into a file that moved since the worker started. |
| `payloadcheck.sh`, `privelf.sh`, `jtdiff.py`, `defgone.py`, `changedc.py`, `declcheck.py`, `cleangate.py`, `ftselect.py` | Finish guards and checks (private link + checksum, jump tables, definitions kept, changed functions, prototypes, permuter-hint cleanliness, function-test selection). |
| `permfarm.sh`, `pkgcheck.py`, `jobpool.py` | The near-miss permuter farm, its upload allow-list, the machine's job budget. |
