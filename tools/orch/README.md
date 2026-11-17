# Orchestrator merge and gate scripts

Moved here from the untracked `.team/orch/` on 2026-11-15 (user: commit the tools worth keeping). They run in `~/MML1` on master.
Their state and logs stay in `.team/orch/` (gitignored): `pending-merges.txt`, `held-tips.txt`, `merge.log`, `mergetip.log`,
`followups.txt`, `pytest-times.tsv`, `gateN.log`. Rows in `docs/commands.md`.

| Script | What it does |
|---|---|
| `automerge.sh` | Loop over `pending-merges.txt` (`LANE SHA JOB MESSAGE`): when the lane-tip farm test JOB passes, merge with `mergetip.sh`. Exits after the first failed merge (the merge is left open for the orchestrator). Start: `(bash tools/orch/automerge.sh > LOG 2>&1 &)`. |
| `mergetip.sh LANE SHA "text"` | One lane tip into master: `git merge`, the known conflict resolvers below, `make check` + `make pc-check` on the merged tree, commit, a line in `merge.log`. No push (the full gate pushes). |
| `relmerge.py FILE` | During an open merge, resolve the append-only conflicts lanes cause in `config/release_milestones.yaml` (via `yamlunion.py`), `docs/commands.md` (the entry count) and `tests/test_release_check.py` (new ids in id lists; since 2026-11-15 also the whole-config milestone-count asserts, set to the merged config's count). Refuses anything else. |
| `yamlunion.py` | The milestone YAML union for `relmerge.py`. |
| `relblock.py` | Block merge of the milestone YAML: HEAD's entries minus the ones the lane retired, plus the lane's. |
| `regmerge.py` | Resolve a conflicted function-test registry (`src/pc/functest/functest.h`, `main.c`, `wraps.c`). |
| `gate.sh N` | The full gate on master (twice a day): build, `make check`, `make pc-check`, `make pc`, `gate_pytest.sh`, `make pc-test-farm` (local quick tier only in the local window), `make pc-san-test-farm`. Last line of `.team/orch/gateN.log`: `GATE60 GREEN <sha>` or `GATE60 FAILED`. Stop `automerge.sh` first. |
| `gate_pytest.sh [LOG]` | The gate's Python tests (every `tests/test_*.py` but the orchestration-script suites), with timings. 2026-11-16 (user: "load up the farm with tests first", task m7-gatefarm1): the files of class `farm` in `config/gate_pytest.tsv` run on the compute farm (`gate_pytest_farm.py`, shards `farmNN`); the `local` ones (game data, `build/`, `bin/` or submodules) and unclassified new files run here as before; no farm verdict: here inside the local window, else the farm retried every 30 min (6 tries). A failing shard (2026-11-17, m7-loopfix1) keeps its log and runs once more where it ran: `FLAKY: SHARD IDS failed once, passed on retry` (gate passes, the flaky test stays named) or `FLAKY: SHARD IDS FAILED twice (...)` (gate fails, the retry's log kept too). |
| `gate_pytest_farm.py --out DIR FILE...` | Uploads only a `git archive` of HEAD (tracked files: no game data), builds one venv in a setup job, runs the files in shards (`farm run --key`, `--where nfs`), resubmits a `lost` job once, fetches each shard's rc/log/junit and deletes its run folder on every exit path. Exit 0/1 a verdict, 2 none. |
| `jevloop.py` | Keep the Jev player playing the PC build in `~/MML1-jev` (paid API: `--max-dollars`; run under `bash -ic`, the token is never printed). |

Since 2026-11-15 the lists can live in Servbot instead: `servbot tip add --lane L --rev SHA --task T --test --title TEXT` records a lane tip, whose
status (waiting, held, failed, ready) is read off its test job and its tasks' reviews; `tools/orch_automerge.py` merges the ready ones with
`mergetip.sh` (in place of `automerge.sh` and `pending-merges.txt`), and `tools/orch_wake.py` is the wait that reads them (in place of `held-tips.txt`).

## Services (systemd user units, task m7-loopfix1)

`systemd/mml-orch-wake.service` runs `tools/orch_wake.py` again and again through `wakeloop.py`: each event's text goes to
`.team/orch/wake-latest.md`, and the `mml-orchestrator` pane is prompted with its first line, only while the pane is idle or done
(never into a running turn; a pane that never becomes idle within 4 h is logged as undelivered and the loop goes on). The limit, as for
`farmwake.py --wake`: **a pane waiting on its own background shell reports `working`**, so the orchestrator leaves no background shell
running and no longer starts its own `orch_wake.py` (the service holds `.team/orch/wake.lock`; a hand-started one exits 4).
`systemd/mml-orch-automerge.service` runs `tools/orch_automerge.py` the same way, with no prompt of its own: its
`.team/orch/am-MMDD-HHMM.log` is what the wake service reports as `AUTOMERGE`, so the orchestrator is prompted once. Its last event
is in `.team/orch/automerge-latest.md`. Both run in `~/MML1` (master). No sudo: these are user units, like `servbot-watch`.

Install (after the merge, from `~/MML1`):

    cp tools/orch/systemd/mml-orch-wake.service tools/orch/systemd/mml-orch-automerge.service ~/.config/systemd/user/
    systemctl --user daemon-reload
    systemctl --user enable --now mml-orch-wake.service mml-orch-automerge.service
    systemctl --user status mml-orch-wake.service mml-orch-automerge.service --no-pager | head -20
    journalctl --user -u mml-orch-wake.service -n 20 --no-pager      # the loop's lines: events, wakes, retries

Undo:

    systemctl --user disable --now mml-orch-wake.service mml-orch-automerge.service
    rm ~/.config/systemd/user/mml-orch-wake.service ~/.config/systemd/user/mml-orch-automerge.service
    systemctl --user daemon-reload

After a change to a unit file: copy it again, `systemctl --user daemon-reload`, `systemctl --user restart UNIT`. After a change to
`wakeloop.py`, `orch_wake.py` or `orch_automerge.py`: `systemctl --user restart UNIT` (a running loop keeps the old code until then).
Tests: `tests/test_orch_wakeloop.py` (fake herdr).
