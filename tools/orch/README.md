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
