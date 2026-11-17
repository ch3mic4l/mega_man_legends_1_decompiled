# Orchestrator merge and gate scripts

Moved here from the untracked `.team/orch/` on 2026-11-15 (user: commit the tools worth keeping). They run in `~/MML1` on master.
Their state and logs stay in `.team/orch/` (gitignored): `pending-merges.txt`, `held-tips.txt`, `merge.log`, `mergetip.log`,
`followups.txt`, `pytest-times.tsv`, `gateN.log`. Rows in `docs/commands.md`.

| Script | What it does |
|---|---|
| `automerge.sh` | Loop over `pending-merges.txt` (`LANE SHA JOB MESSAGE`): when the lane-tip farm test JOB passes, merge with `mergetip.sh`. Exits after the first failed merge (the merge is left open for the orchestrator). Start: `(bash tools/orch/automerge.sh > LOG 2>&1 &)`. |
| `mergetip.sh LANE SHA "text"` | One lane tip into master (refused with exit 3 while a gate holds `.team/orch/gate.lock`; see `gate.sh N`): `git merge`, the known conflict resolvers below, `make check` + `make pc-check` on the merged tree, commit, a line in `merge.log`. No push (the full gate pushes). |
| `relmerge.py FILE` | During an open merge, resolve the append-only conflicts lanes cause in `config/release_milestones.yaml` (via `yamlunion.py`), `docs/commands.md` (the entry count) and `tests/test_release_check.py` (new ids in id lists; since 2026-11-15 also the whole-config milestone-count asserts, set to the merged config's count). Refuses anything else. |
| `yamlunion.py` | The milestone YAML union for `relmerge.py`. |
| `relblock.py` | Block merge of the milestone YAML: HEAD's entries minus the ones the lane retired, plus the lane's. |
| `regmerge.py` | Resolve a conflicted function-test registry (`src/pc/functest/functest.h`, `main.c`, `wraps.c`). |
| `gate.sh N` | The full gate on master (twice a day): build, `make check`, `make pc-check`, `make pc`, `gate_pytest.sh`, `make pc-test-farm` (local quick tier only in the local window), `make pc-san-test-farm`. Last line of `.team/orch/gateN.log`: `GATE60 GREEN <sha>` or `GATE60 FAILED`. **Gate lock** (m7-gatelock1, 2026-11-17): holds `.team/orch/gate.lock` exclusively (flock on fd 9) for its whole run, freed by the kernel on any exit, a crash too (children that outlive it hold it until they end); `N pid P started DATE` inside for humans. A second gate, or a gate under a running `mergetip.sh`, exits 4 and touches nothing (not even the log). `mergetip.sh` holds the lock shared while it merges and exits 3, touching nothing, while a gate runs; `orch_automerge.py` waits (no merge, `waiting for gate N` once on stdout); `orch_wake.py` wakes with `GATE N GREEN <sha>` / `GATE N FAILED` when the lock is free and the log ends. Probe: `tools/orch_gatelock.py`. `automerge.sh` (the old loop) does not look at the lock: stop it first. |
| `gate_pytest.sh [LOG]` | The gate's Python tests (every `tests/test_*.py` but the orchestration-script suites), with timings. 2026-11-16 (user: "load up the farm with tests first", task m7-gatefarm1): the files of class `farm` in `config/gate_pytest.tsv` run on the compute farm (`gate_pytest_farm.py`, shards `farmNN`); the `local` ones (game data, `build/`, `bin/` or submodules) and unclassified new files run here as before; no farm verdict: here inside the local window, else the farm retried every 30 min (6 tries). A failing shard (2026-11-17, m7-loopfix1) keeps its log and runs once more where it ran: `FLAKY: SHARD IDS failed once, passed on retry` (gate passes, the flaky test stays named) or `FLAKY: SHARD IDS FAILED twice (...)` (gate fails, the retry's log kept too). |
| `gate_pytest_farm.py --out DIR FILE...` | Uploads only a `git archive` of HEAD (tracked files: no game data), builds one venv in a setup job, runs the files in shards (`farm run --key`, `--where nfs`), resubmits a `lost` job once, fetches each shard's rc/log/junit and deletes its run folder on every exit path. Exit 0/1 a verdict, 2 none. |
| `jevloop.py` | Keep the Jev player playing the PC build in `~/MML1-jev` (paid API: `--max-dollars`; run under `bash -ic`, the token is never printed). |

Since 2026-11-15 the lists can live in Servbot instead: `servbot tip add --lane L --rev SHA --task T --test --title TEXT` records a lane tip, whose
status (waiting, held, failed, ready) is read off its test job and its tasks' reviews; `tools/orch_automerge.py` merges the ready ones with
`mergetip.sh` (in place of `automerge.sh` and `pending-merges.txt`), and `tools/orch_wake.py` is the wait that reads them (in place of `held-tips.txt`).


## Flow report

`tools/flowreport.py` (task flowreport1, 2026-11-17) measures how work flows through the team on a timer with no model: the figures the user
once had to collect by hand from Servbot, git and these logs. It is read-only (no `git fetch`, no network) and writes four files here, each
atomically: `flow-report.md` (the report, about 70 lines), `flow-report.json` (the same figures as numbers, plus the alerts), `flow-alerts.log`
(new alerts, one line each with a local timestamp, the old lines kept and the whole file replaced) and `flow-state.json` (the alerts in force
and when each was last reported). `flow-state.json` is written last: if any write fails the run exits 2 and the next run reports the same alerts
again. A damaged state file (a timestamp that is not a finite number) only loses those entries; they are reported again.
Run `.venv/bin/python tools/flowreport.py --dry-run` to see the report without writing. Exit 0 no new alert, 1 a new alert, 2 an error with a
one-line message: a missing or failing `servbot` / `git`, an unreadable input, a malformed `config/flowreport.yaml` (an unknown key, a threshold or
`realert_hours` that is not a finite number >= 0, `branches` that is not a lane -> branch map), a write failure.
Exit 2 also covers an unexpected error, reported as `flowreport: internal error: TYPE: message`; a crash is never exit 1 (that would count as a new alert and as success for the service).

| figure | what it is |
|---|---|
| 1. Lanes | per coder lane (the `lane:` panes of `config/servbot.yaml`): age of its last merge into `master` (a first-parent `Merge <lane or branch> at ...`; lane1's merges read `farmhits`), its open tip (status, revision), that revision's commits not yet in `master` and the age of the oldest, and how many reviews in a row asked for changes (ended by an approval) |
| 2. Reviews | approve / changes counts and the changes rate for the last 10 finished reviews, for the window and per day for the last 3 days; findings by severity (`P0`..`P3`) and by `class=` tag (`untagged` without one) read from the window's review files; a missing file is counted, never an error |
| 3. Latency | for each tip merged in the window, from the finish of its last coder task (its `tasks` and `fixes`) to the merge commit; median and worst |
| 4. Idle lanes | for a lane that started a coder task in the window, one line, the current state first (`a task is running`, or `nothing running for N` with the queued count), then the window's gaps between one coder task's finish and the next one's start (clipped to the window): their count, total and worst, labelled `(include paused time)` because a lane the user paused shows the pause as a gap; a lane with no task in the window is `inactive` and never alerted |
| 5. Unprocessed events | tasks (not cancelled ones) and jobs that finished after `wake-state.json`'s `last_poll`: the count and the oldest, with its age; also the tips that are ready |
| 6. Push and gate | commits `master` is ahead of `origin/master`, hours since the last push (`git reflog show origin/master`, the newest "update by push"), the newest `gateN.log` (highest N; last line `GATE60 GREEN <sha>` or `GATE60 FAILED`, none yet = running) and how many gates in a row failed (counted back to the first GREEN, with no cap; a log still running is skipped) |

Alerts: each is one line `ALERT <key> <subject>: <text>`; thresholds are in `config/flowreport.yaml` (a missing key takes the default).

| key | default | trips when |
|---|---|---|
| `lane_unmerged_hours` | 12 | an open tip's oldest unmerged commit is older |
| `lane_changes_in_a_row` | 3 | that many reviews in a row asked for changes on one lane |
| `lane_idle_minutes` | 20 | an active lane has had no running coder task for longer |
| `changes_rate_last10` | 0.6 | the rate over the last 10 reviews is above it (needs 10 reviews) |
| `unprocessed_event_minutes` | 30 | the oldest unprocessed event is older |
| `tip_ready_minutes` | 30 | a tip has been `ready` and unmerged for longer (since its test job or newest review finished, whichever is later) |
| `origin_behind_hours` | 8 | `master` is ahead of `origin/master` and the last push is older |
| `gates_failed_in_a_row` | 2 | that many gates in a row failed |

The duration and rate limits trip only when the value is strictly above the limit (equal does not trip); the two count limits (`lane_changes_in_a_row`,
`gates_failed_in_a_row`) trip at the limit.

An alert is **new** when it was not in force at the last run, or was last reported more than `realert_hours` (default 6) ago; an alert that stops
holding is dropped from `flow-state.json` and is reported again if it returns. `--notify-agent NAME` sends the new ones (at most 6 lines and the
report path) with one `herdr agent prompt`; without it nothing is sent. `--now EPOCH` replaces the clock, for tests and replays. Tests:
`tests/test_flowreport.py` (synthetic data; no Servbot or git).

## Daily retro

`retro_queue.py` (task retro1, 2026-11-17) queues the daily retro: one Codex task `mml-retro-DATE` from `config/servbot-templates/retro.md`. It runs
`tools/flowreport.py` first (fresh figures), then adds the task with the window's changes-requested review files, the flow report and its JSON, and the previous
`.team/retro-*.md` (the newest dated before `--date`) and tabulates the `CLASSES:` line of each retro report of the six days before `--date` (`no retro` / `no CLASSES line` for a gap; a malformed line is not an error) for the seven-day recurrence rule. `.venv/bin/python tools/orch/retro_queue.py --dry-run` prints the `servbot add` command and adds nothing.
It is idempotent: a task `mml-retro-DATE` in any state ends the run with exit 0 and no change. Exit 2 is an error (one line), including an unexpected one, reported as `retro_queue: internal error: TYPE: message`; a crash is never exit 1. The reader writes
`.team/retro-DATE.md`: one bottleneck, at most three proposals, each Tier A (the orchestrator applies it and logs it in `.team/orch/retro-log.md`) or Tier B (the
user decides, in one digest a day). Who may change what: `docs/team.md`, "Flow report, daily retro, and who may change what". Tests: `tests/test_retro_queue.py`.

## Timers

`systemd/` holds two user timers: `mml-flowreport` (every 15 minutes: `tools/flowreport.py --notify-agent mml-orchestrator`, `SuccessExitStatus=1` because exit 1 only
means a new alert) and `mml-retro` (daily 08:00 local: `retro_queue.py`; `Persistent=true`, so a missed 08:00 runs at the next start). Both are `Type=oneshot` with the
`PATH` and `HERDR_*` variables of `servbot-watch.service`, in `/home/chris/MML1`. The user runs `tools/orch/install_flow_units.sh` (copies the files to
`~/.config/systemd/user/`, reloads, enables both timers; `--uninstall` reverses it, `--dry-run` shows the steps). Look: `systemctl --user list-timers 'mml-*'`,
`journalctl --user -u mml-retro.service -n 20`. Checked with `systemd-analyze --user verify` and `systemd-analyze calendar`.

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
