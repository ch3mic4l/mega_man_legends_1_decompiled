# Orchestrator merge and gate scripts

Moved here from the untracked `.team/orch/` on 2026-11-15 (user: commit the tools worth keeping). They run in `~/MML1` on master.
Their state and logs stay in `.team/orch/` (gitignored): `pending-merges.txt`, `held-tips.txt`, `merge.log`, `mergetip.log`,
`followups.txt`, `pytest-times.tsv`, `gateN.log`. Index rows in `docs/commands.md`, detail in `docs/commands/orch.md`.

A merge holds the shared gate lock and the exclusive mergetip lock while MJS checks its detached
merge commit. During the wait the integration branch, index and submodule checkouts still hold the
original revision. On green, the controller installs the tested pins and maspsx patches and runs
`git merge --ff-only`. An incompatible local submodule edit stops publication and the exit trap
restores any pins moved during installation. For a hand merge, revert the old maspsx patches
before changing pins, then run `git submodule update --init --recursive --checkout` and
`tools/maspsx-patch.sh apply`. The gate also synchronizes a committed hand merge before submitting.

For a resolver refusal, inspect `git -C .team/orch/merge-conflict status` and the per-file messages.
The link names a private worktree with the other resolutions staged and both parents available.
Preserve any hand resolution in a commit before removing its worktree with `git worktree remove`.
A checked merge must use the actual integration parent. A stale merge is rebuilt and checked again.
A worker failure clears the candidate and records the job ID and failing step in `mergetip.log`.

| Script | What it does |
|---|---|
| `automerge.sh` | Loop over `pending-merges.txt` (`LANE SHA JOB MESSAGE`): when the lane-tip farm test JOB passes, merge with `mergetip.sh`. Exits after the first merge, failed merge (the merge is left open for the orchestrator) or failed tip test; a failure moves its line to `pending-merges-failed.txt` and writes the event to `am-MMDD-HHMM.log`, which the AUTOMERGE wake reports; `mergetip.sh`'s exit 3 keeps the line for the next poll (m7-mergeguard1). Start: `(bash tools/orch/automerge.sh > LOG 2>&1 &)`. |
| `mergetip.sh LANE SHA "text"` | Resolves and commits the lane tip in scratch. The keyed MJS job checks the demotion tripwire, registry and claims, configures the build, regenerates expected objects and runs `make check`, `make pc-check`, `make pc`, `mergetests.py --base FIRST_PARENT` and any release pytest. A green job fast-forwards integration and supplies the MJS ID for `merge.log`. Exit 0 also covers a contained tip. Exit 1 reports `MERGE CONFLICT`, `MERGE REFUSED (git: ...)`, a tripwire tool error, or `CHECK FAILED (STEP) in LANE (nothing merged; MJS ID[ key KEY]; ...)` (the key when the log names the job's submit; m7-splatrc1fix1). An unnamed demotion is held. Briefs supply the allowed names, with `MERGETIP_ALLOW_DEMOTE` for a manual override. Exit 2 is usage, exit 3 is a held lock or open merge. |
| `relmerge.py FILE` | During an open merge, resolve the append-only conflicts lanes cause in `config/release_milestones.yaml` (via `yamlunion.py`), `docs/commands/release.md` (the entry count; `docs/commands.md` before the split of 2026-12-07) and `tests/test_release_check.py` (new ids in id lists; since 2026-11-15 also the whole-config milestone-count asserts, set to the merged config's count). Refuses anything else. |
| `yamlunion.py` | The milestone YAML union for `relmerge.py`. |
| `relblock.py` | Block merge of the milestone YAML: HEAD's entries minus the ones the lane retired, plus the lane's. |
| `regmerge.py` | Resolve a conflicted function-test registry (`src/pc/functest/functest.h`, `main.c`, `wraps.c`). |
| `symmerge.py` | Resolve a conflicted symbols file (`config/symbols.us.*.txt`) on entries, not line pairing (m7-symunion1fix3): each side's removed and added entry lines taken against base, OURS minus THEIRS's removals plus THEIRS's additions; comments from the side that changed their text or place among the shared entries; an addition without a preceding anchor appended at the end; refused when both sides changed or moved the comments differently, when both removed one base entry while either side added any entry (no exemption, m7-orchharden1), when a side repeats an entry, or on one name twice or one address with two names from either side (m7-symunion1, fix rounds m7-symunion1fix, fix2, fix3). A missing merge stage (delete/modify) leaves the file unmerged (`mergetip.sh`). |
| `mergetests.py --base REV [--cap SECS] [--times TSV] [--failed FILE] [--dry-run]` | The pytest files a merge touches (m7-mergetests1, gate 155), run in the merge worker after `make pc`. BASE is the merge commit’s first parent: changed `tests/test_*.py` files (the gate's long suites too; `test_pc_shutdown.py` in a call of its own with the gate's `-k 'not san'`), and test files naming a changed path (repo path, its basename unless generic like `README.md`, or for a `.py` its module by import or quoted name; the gate's three long suites never by this rule). Capped at 1200 s (`MERGETESTS_CAP`, also the hard timeout of the run) on `.team/orch/pytest-times.tsv` (10 s a file without a time; 600/120 s for `test_team_sh.py`/`test_session_cycle.py`): run order is the changed files first, then the rest, each cheapest first; over the cap, taken in that order while they fit; no times file, the changed files only; each left out logged `mergetests: skipped FILE` (the gate covers it). Exit 0 passed or nothing to run, 1 a failure (ids on the last line and in FILE; a run past the cap fails too), 2 git error. `MERGETESTS_PYTEST` overrides the pytest command (tests). m7-parpytest1 (user 2026-11-24): each call runs with pytest-xdist, `-n 8 --dist loadgroup` (`MERGETESTS_WORKERS` overrides; `0` is the serial call as before: no `-n`, no cap, stored times as they are), under a memory cap (`MERGETESTS_MEMMAX`, default `16G`, `0`/`none` off): a `systemd-run --user --scope` with `MemoryMax` and no swap (no sudo; the command keeps its pid and group, so the cap/SIGINT/grace supervision is unchanged), else the worker’s cgroup memory limit or `prlimit --as`; when neither works the run stops before pytest with `mergetests: SETUP FAILED: no memory cap ...` (exit 2, so the merge stops; m7-parpytest1fix), and only an explicit `0`/`none` runs uncapped; the run prints `mergetests: N xdist workers ..., memory cap ...` and `mergetests: peak memory N MiB of the M MiB cap`. The plan divides a file's stored (serial) seconds by 5 at 8 workers (`PAR_SPEEDUP`), so the cap stays wall time. The `INCONCLUSIVE` line names every test that was running (one per worker). Needs `pytest-xdist` in `.venv` (`requirements.txt`). |
| `xdist_pathscan.py [FILE ...]` | m7-parpytest1fix: a source scan (no test runs) of `tests/test_*.py` for fixed paths under `build/`, `.team/`, `~/.cache` that two xdist run units may write at once: a parametrized test's cases, a module/class/session fixture (once per worker), two tests on one path, or tests of two files; units in an `xdist_group` and paths built with `tmp_path`/`PYTEST_XDIST_WORKER`/`mkdtemp`/`uuid` are left out. Prints `xdist_pathscan: FILE:LINE path=... users=... why=...` per candidate and a count line; exit 0 (report only). A heuristic: each candidate is triaged by hand (a refused argument, text in a fake tree, distinct names per case). |
| `parpy_accept.py MODE [--runs N] [--cap S] [--times TSV] [--cpus SET] [--burners N] [--log-dir D]` | m7-parpytest1fix: the acceptance runs of mergetests' parallel pytest on one real merge set (the 45 files of the lane3 1e68895df6 automerge, 2026-11-24 12:51, listed in the script), given to `mergetests.main` by replacing `changed_paths` and `select` (everything from `plan` on is the merge's). MODE `serial` (`MERGETESTS_WORKERS=0`), `parallel` (8 workers, 16G cap), `contention` (burners and nice-19 pytest pinned to one CPU set), `supervision` (adds a temporary `tests/test_zz_parpy_hang.py` hanging in a fixture, cap 90 s: INCONCLUSIVE must name it, its teardown run, no process left). One `parpy_accept: MODE run N: exit, wall, passed, failed, skipped, peak` line per run; logs under `~/.cache/mml-tmp/parpy-accept`. Runs the real suites: local run-window rules apply. |
| `renamemerge.py` | The last resolver step of `mergetip.sh` (m7-renamemerge1): a conflicted file no other resolver owns is merged on renamed texts (each side's `config/symbols.us.*.txt` rename map, merge base vs side, applied to the other side's text, both to the base; main names unprefixed or `main:`, overlay names `unit:`/`unit_` only). Refused, conflict left open, on a rename clash, a new name that names another address on the other side, two merge bases, a normalisation that changed more than whole renames, or a conflict left. |
| `msmerge.py report\|resolve` | Merge `config/release_milestones.yaml` entry by entry during an open merge: list the entries each side changed (both sides differently = the real conflicts), then write the file from whole entries. See "Merging the milestone YAML" below. |
| `gate.sh N` | Holds `.team/orch/gate.lock` exclusively through one MJS job on the tested revision. The worker builds, runs gate pytest, then `make pc-test` and `make pc-san-test`. A second gate or a gate under a merge exits 4 before touching the log. The controller writes the job ID and ends `.team/orch/gateN.log` with `GATE60 GREEN <sha>` only after the final HEAD and tracked-file checks. A failure ends it with `GATE60 FAILED`. The push consumer reads this line. |
| `gate_pytest.sh [LOG]` | Runs the gate’s Python shards on the allocated MJS worker using the retained pytest timings. A failing shard records its node IDs and retries once. A second failure fails the gate. |
| `gate_pytest_farm.py --out DIR FILE...` | Standalone MJS shard adapter for the tracked-file pytest selection. Its synthetic protocol tests cover retained shard results. The full gate uses its own worker for all shards. |
| `jevloop.py` | Keep the Jev player playing the PC build in `~/MML1-jev` (paid API: `--max-dollars`; run under `bash -ic`, the token is never printed). |

### Merging the milestone YAML

Use `msmerge.py` when `config/release_milestones.yaml` conflicts in a way `relmerge.py` refuses, above all when both sides changed
the same entry. Git cuts its hunks across entries: on 2026-11-17 (master `2f41fecd6`) one entry got three conflict hunks plus a
line git merged in silently from the other side, so taking one side per hunk gave an entry that was neither side's. Run it in the
checkout with the open merge (it reads `HEAD`, `MERGE_HEAD` and their merge base; `--base`/`--ours`/`--theirs` for a past merge):

    .venv/bin/python tools/orch/msmerge.py report      # one-sided, identical, CHANGED ON BOTH SIDES DIFFERENTLY, added, removed, moved, press files
    .venv/bin/python tools/orch/msmerge.py resolve --take theirs ID1 ID2 --take ours ID3
    .venv/bin/python tools/routelint.py --range HEAD && git add config/release_milestones.yaml

`resolve` takes one-sided changes, additions and removals as they are and each both-sided entry whole from the side `--take`
names (`@header` for the lines before the first entry); it writes nothing while one is undecided.
There is no default for both-sided entries, on purpose: each one needs its own `--take`. Entries keep their text byte for
byte, in the order of the side that is in `master` (`--order` overrides), the other side's additions after their nearest
preceding entry; an entry that lacks its final newline but must be followed by another is refused (add the newline on that
side first), never changed. `report` also names press files one side added or deleted that the other side's entries still use: settle
those files by hand. Exit codes: `report` 0 no conflict, 1 conflicts; `resolve` 0 written, 1 undecided; 2 an error.

Since 2026-11-15 the lists can live in Servbot instead: `servbot tip add --lane L --rev SHA --task T --test --title TEXT` records a lane tip, whose
status (waiting, held, failed, ready) is read off its test job and its tasks' reviews; `tools/orch_automerge.py` merges the ready ones with
`mergetip.sh` (in place of `automerge.sh` and `pending-merges.txt`), and `tools/orch_wake.py` is the wait that reads them (in place of `held-tips.txt`).
Since Servbot `sbgaps1` (m7-sbgaps1 r1) `tip add` also adds every other task whose unmerged commits the revision holds (report tip on that lane, or the
`(m7-NAME rN)` commit tag: `git:` in `config/servbot.yaml`) to the tip's `contained` list, and one not approved keeps the tip `held` with its name in
`why` (stderr lists them; `--only` skips the search). The dispatcher gives an unbound task to a pane of a clean lane when one is free, else notes
`lands on T's unreviewed commits` on the task. `servbot ls/show/tip ls/tip show/job show` open the store read-only (Codex sandboxes).


## Flow report

`tools/flowreport.py` (tasks flowreport1 and flowdb1, 2026-11-17) measures how work flows through the team on a timer with no model: the figures the user
once had to collect by hand from Servbot, git and these logs. It is read-only (no `git fetch`, no network) and writes two files here: `flow-report.md` (the report,
about 70 lines; atomic; agents read it, it never needs the database) and **`flow.db`**, one SQLite database (`tools/flowstore.py`, the only code that touches
`sqlite3`; no new dependency; mode 0600; default journal mode, so a reader needs no write access; busy timeout 30 s; `PRAGMA user_version` 2 (task flowdb2), a version above 2 is exit 2
and the file is never rewritten, a version 1 file is upgraded by the first writing run: see "Schema 2" below). `flow.db` replaced `flow-report.json`, `flow-alerts.log` and `flow-state.json`.

| table | columns |
|---|---|
| `runs` | `id`, `time` (epoch), `window_hours`, `figures` (the run's figures as one JSON text) |
| `metrics` | `run_id`, `time`, `key`, `value`: every numeric value of the figures under a dotted key (`lanes.LANE.tip.unmerged`, `reviews.last10.rate`, `latency.median`, `push_gate.hours_since_push`, `summary.unmerged_total`, ...); a list of lanes or tips is keyed by the lane or tip name (`latency.tips.TIPID.seconds`), never by position (`reviews.days.N.*`, N = days back, is the one list without names); a `.` in a name becomes `_`. Indexed by `(key, time)` |
| `alert_episodes` | `id`, `key`, `subject`, `text`, `first_seen`, `last_reported`, `cleared` (empty while it holds; one open episode per key and subject). What `flow-state.json` held |
| `alert_events` | `id`, `time`, `key`, `subject`, `kind` (`new`, `repeat` when reported again after its repeat interval, `cleared`), `text`. What `flow-alerts.log` held |
| `meta` | `key`, `value`: the day the history was last thinned; `retro_log_imported` once `retro-log.md` was imported |
| `retro_log` | (version 2) `id`, `time`, `retro_date` (the retro the row is about), `kind` (`applied`, `declined`, `reverted`, `alert`, `note`), `proposal` (a number; empty exactly for `alert` and `note`), `tier` (`A`, `B` or empty), `metric` (a key of `metrics`, or empty), `task` (an id, or empty), `text`. What `retro-log.md` held; written by `tools/orch/retro_log.py` |
| `retro_classes` | (version 2) `day`, `docs`, `lint`, `rule`, `code`, `process`: the `CLASSES:` line of the retro report of that date; written by `retro_queue.py` (insert or replace by date) |

Starved-coder alerts append the newest `retro_log` `alert` disposition naming the pane name, the pane's resolved model, a configured model alias, or its short name (for example Astra or Opus), case-insensitively. `thresholds.starved_disposition_hours` defaults to 6; only rows within that window and no later than the report time qualify. Whitespace is collapsed and the disposition text is capped at 160 characters (with an ellipsis appended when truncated). The suffix is `disposition HH:MM: TEXT`, or `no disposition logged since HH:MM` when none matches. This read-only lookup does not change the starvation threshold or repeat interval (retro 2026-11-30 #1).

One transaction per complete run: the figures are computed, the report is rendered, then the run, its metrics and the alert changes are staged, `flow-report.md` is written
atomically, and the transaction commits; only then are the new alert lines printed and `--notify-agent` is called. A failure before the commit (the database, the report
write, a crash) rolls the transaction back: nothing of the run is in the database, the exit is 2 and the next run reports the same alerts again. An incomplete run (when one or more Servbot queries fail or time out) opens `flow.db` read-only, writes `flow-report.md` (with `GAP` lines and any held in-force alerts shown as `not re-checked (<query> unread)`) and notifies on new alerts, but stores nothing so existing episodes are preserved. A crash after the
commit keeps the run; its alerts count as reported. Every `sqlite3.Error`, `OSError` and `ValueError` the storage class meets (a locked, unreadable, newer, damaged or
partly missing database, a directory in its place) is one `flowreport: error: database ...` line and exit 2.
**First run on the old files:** when the database is new and `flow-state.json` / `flow-alerts.log` exist, the same transaction imports the alerts in force (with their
last-reported times, so nothing is reported twice) and the log's lines as `new` events (a line that does not parse, or a state entry whose key cannot be stored, such as a lone surrogate, is skipped and counted in one stderr note); after the
commit the three old files are renamed to `NAME.imported` (never deleted). A malformed old file never stops the run. **Odd characters in live input:** everything `collect()` returns is made storable once before the figures are computed (a lone surrogate becomes its backslash escape such as `\ud800`, a NUL becomes `\x00`, and every real backslash is doubled so that two different names can never give the same text: a backslash in a title or a name shows doubled in the report), so one odd lane name, task id or review line never stops a run; the report, the database, the printed lines and the notification carry the same escaped text. **History is thinned:** `history_full_days`
(`config/flowreport.yaml`, default 30): runs older than that keep only the last run of each local day, with their metrics; at most once a day, inside the run's transaction;
alert episodes and events are never thinned.
**Schema 2** (task flowdb2): `retro_log` and `retro_classes` are new tables only. Every writer (`flowreport.py`, `retro_log.py add`, `retro_queue.py` without `--dry-run`) makes the schema current inside its own write transaction: it re-reads `user_version` under the lock, creates the two tables of a version 1 file and sets version 2 last, so a failed upgrade leaves version 1 as it was and no existing row changes. A reader
of a version 1 file (`--history`, `--alerts`, `--json`, the dry run) works as before; `retro_log.py ls` on one is exit 2 with one line saying a writing run upgrades it. Version 2 code never downgrades. `retro_log.py` and `retro_queue.py` never create `flow.db` (the flow report does, with the import of the old files).
**Reading it back** (read-only; exit 2 with one line when there is no database): `.venv/bin/python tools/flowreport.py --history KEY [--days N]` (`time value` lines,
oldest first; an unknown key lists the nearest known keys), `--alerts [--days N]` (the events, in the old log's line form; `CLEARED` for a cleared alert), `--json` (the
newest run's figures and the alerts in force; the old `--json PATH` option is gone). The report's section 7, Trend, shows six headline metrics at the end of each of
the last 7 local days that has a run; the daily retro judges whether a figure moved from it and from `--history`.
Run `.venv/bin/python tools/flowreport.py --dry-run` to see the report without writing. Exit 0 no new alert, 1 a new alert (including `servbot_unread` when a Servbot query fails or times out, leaving only its own sections unread), 2 an error with a
one-line message: a missing or failing `git`, an unreadable input, a malformed `config/flowreport.yaml` (an unknown key, a threshold,
`realert_hours` or `history_full_days` that is not a finite number >= 0, `branches` that is not a lane -> branch map, or an invalid
`realert_minutes` entry as described below), a write or database failure.
Exit 2 also covers an unexpected error, reported as `flowreport: internal error: TYPE: message`; a crash is never exit 1 (that would count as a new alert and as success for the service).

| figure | what it is |
|---|---|
| 1. Lanes | per coder lane (the `lane:` panes of `config/servbot.yaml`): age of its last merge into `master` (a first-parent `Merge <lane or branch> at ...`; lane1's merges read `farmhits`), its open tip (status, revision), that revision's commits not yet in `master` and the age of the oldest, and how many reviews in a row asked for changes (ended by an approval) |
| 2. Reviews | approve / changes counts and the changes rate for the last 10 finished reviews, for the window and per day for the last 3 days; findings by severity (`P0`..`P3`) and by `class=` tag (`untagged` without one) read from the window's review files; a missing file is counted, never an error |
| 3. Latency | for each tip merged in the window, from the finish of its last coder task (its `tasks` and `fixes`) to the merge commit; median and worst |
| 4. Idle lanes | One line for each lane with a coder task started in the window or currently parked. It shows the current state first (`a task is running`, `a task is parked on its jobs`, or `nothing running for N` with the queued and ready count), then the count, total and worst of the window's gaps between one coder task's finish and the next one's start. These gaps are clipped to the window and labeled `(include paused time)` because a lane the user paused shows the pause as a gap. Other lanes are `inactive`. When Herdr cannot be read, this section shows `Herdr unavailable: running-task pane idle check skipped.` Then one `free coder PANE (MODEL)` line for each coder pane with no running task while a ready task of its model waits (or `free coders: none ...`). Then (m7-flowalert1) each starved coder (`starved coder PANE (MODEL): no ready task of its model, free for N`), each model whose enabled coders are all on a task (`MODEL: every enabled coder on a task, N queued behind them`) and the orchestrator's context (`orchestrator context (mml-orchestrator): N tokens at TIME`, or `no usage record yet`; left out when Herdr cannot be read) |
| 5. Unprocessed events | tasks (not cancelled ones) and jobs that finished after `wake-state.json`'s `last_poll`: the count and the oldest, with its age; also the tips that are ready, and each open tip `orch_automerge.py` holds after a CHECK FAILED merge at its current revision (`checkfailed.json`), with the CHECK FAILED line as its reason (m7-demtrip1: the demotion tripwire's `CHECK FAILED (demotions no brief names: unit:name, ...)`) |
| 6. Push and gate | commits `master` is ahead of `origin/master`, hours since the last push (`git reflog show origin/master`, the newest "update by push"), the newest `gateN.log` (highest N; last line `GATE60 GREEN <sha>` or `GATE60 FAILED`, none yet = running) and how many gates in a row failed (counted back to the first GREEN, with no cap; a log still running is skipped); then MATCHING + FAKEMATCH functions in the last two rows of master's `docs/progress.csv` (`git show master:`), and the change (m7-demtrip1) |
| 7. Trend | six headline metrics (`reviews.last10.rate`, `latency.median`, `summary.unmerged_total`, `summary.lanes_idle_now`, `push_gate.hours_since_push`, `push_gate.gates_failed_in_a_row`) at the end of each of the last 7 local days that has a run (the value of that day's last run; `--` for none), the run being made counting as today. Read from the database, so it is the one part of the report that needs `flow.db`; without one it shows today only |

Alerts: each is one line `ALERT <key> <subject>: <text>`; thresholds are in `config/flowreport.yaml` (a missing key takes the default).

| key | default | trips when |
|---|---|---|
| `lane_unmerged_hours` | 12 | an open tip's oldest unmerged commit is older |
| `approved_unmerged_hours` | 6 | an approved review whose task commits (`base..tip`) are not yet in the integration branch (or `mml1-1.0`) is older; commits count as merged by direct ancestry, `(cherry picked from commit SHA)`, same subject + `git patch-id --stable`, `.team/orch/rebuild-map-*.txt` pairs/squashes whose target is merged, or `[docs]` claim-only commits (`docs/claims.md` alone); plain merges (empty `git show --remerge-diff`) are skipped, merges with resolution changes of their own stay in the missing set until that content lands (by merge, `cherry-pick -m 1` with `-x`/matching patch-id, or same-subject pick whose remerge-diff resolution content — exact blob at tip/since merge-base or every hunk's resolved text with neighbours and without removed lines — is provably present for every file in integration), and unreadable or octopus merges emit a GAP and are never counted as merged; tips in a live coder task's branch show as `via BRANCH` without alerting until that task ends; `.team/orch/unmerged-ack.txt` (`TASK SHA reason`) moves listed tips under `acknowledged` without alerting; unreadable reviews/maps/acks/merges are listed as GAP lines |
| `lane_changes_in_a_row` | 3 | that many reviews in a row asked for changes on one lane (a carried review is skipped here, in `changes_rate_last10` and in `review_changes_unhandled`: a `carried` row of `carried-findings.md` names its task, or a later brief has an `Also first (carried P3s from X's review` item; m7-harden3) |
| `coder_idle_minutes` | 20 | a coder pane (an enabled `config/servbot.yaml` pane with `Coder rules` or a `lane:`) runs no task while a code task of its model waits, queued or ready, unbound or bound to its lane, that Servbot would dispatch now (Servbot's own `core.blockers()`, imported from `$SERVBOT_SRC` or `~/servbot`, database opened read-only: dependencies done, no dependency review that asked for changes, no pre-review hold, no claim overlapping a running, parked or ready task's; m7-teamdocs1fix), for longer; counted from the later of the pane's last finish and the latest real transition out of a blocking state (m7-teamdocs1fix2, from Servbot's `events.log`, read-only: its `ready_at`, else its creation; its own return to the queue (`task-released`, `task-retry`, `task-back`); its dependencies' finish and pre-review pass; its last `servbot after`; the moment a task whose claims overlap stopped holding them: done, failed, cancelled or released while running, parked or ready, never a cancel from queued; a transition the log cannot show starts the clock late, at the row's `finished` or at now). Servbot unreadable: the check is skipped and section 4 says so. One shared queue (user 2026-11-26): a lane without a task is a figure in section 4, not an alert (it replaced `lane_idle_minutes`, m7-teamdocs1) |
| `coder_starved_minutes` | 10 | an enabled coder pane (as for `coder_idle_minutes`; `enabled: false` panes never count) that Servbot would dispatch to has had no ready task of its model for longer: no task running on it and its Herdr agent one the dispatcher would send to (`dispatchable()`, Servbot's `Dispatcher.consider()` rules, m7-flowalert1fix): an agent of the pane's name in a record Servbot's parser keeps, of the pane's agent kind, in one of its worktrees, not the orchestrator, with a terminal id, `idle` or `done` **and** `interactive_ready` true (false or not reported: not free); Herdr unreadable: the check is skipped, and the report's title line and section 4 say so), and no task `coder_idle_minutes` would count for it (the same `core.blockers()` reading; Servbot unreadable: skipped). The empty queue `coder_idle_minutes` leaves out (m7-flowalert1, user 2026-11-27: two Opus coders sat free for two hours with nothing queued and nothing alerted). A pane parked on any open job is reserved for resume and does not count as starved. After all its jobs close, the clock starts at the latest job finish; a delayed resume alerts with a `lost wake` reason. Without job records, counted from the pane's last finish or the park of its lane's parked task (`task-park` in `events.log`, else the task's start); a pane with no Servbot task on record alerts at once. Text: the pane (subject), its model, how long, `queue from .team/orch/backlog.md`; `disposition HH:MM: TEXT` (whitespace normalized, at most 160 characters plus `…`) or `no disposition logged since HH:MM`. Repeats every 120 minutes while it holds under the shipped config |
| `starved_disposition_hours` | 6 | look-back window for the newest retro alert naming the coder's own pane, resolved model, configured alias or short model word; appended to `coder_starved_minutes` text only, without changing alert firing or repeat timing |
| `coder_type_queue_below` | 1 | the early warning (m7-flowalert1): every enabled coder of a model runs a task and fewer than this many tasks of that model are queued behind them (subject: the model). A queued or ready code task counts when one of those coders could take it (unbound, or bound to one of their lanes) and it is ready (Servbot would dispatch it now) or waits only on reviews still to come (every dependency not done is a review task queued, ready, running or parked). 0 turns it off. Repeats every 30 minutes. Its text also lists parked-on-live-job coders separately (all models); the queue predicate and counts are unchanged |
| `orch_context_tokens` | 120000 | the orchestrator session's last request carried more (input + cache read + cache write of the newest main-thread `usage` record of its Claude Code log, read backwards from the end at zero tokens; m7-flowalert1, flow note 2026-11-27 item 4.3). The log is `~/.claude/projects/<cwd slug>/<session>.jsonl` with the session id Herdr reports for the pane named by `--notify-agent` (default `mml-orchestrator`; Herdr updates it on `/clear` and on a cycle), else that id in any project folder: never the newest file, which may be a reviewer's in the same folder. Text: cycle (`HANDOFF.md`, then `tools/session_cycle.py --pane "$HERDR_PANE_ID"`). Repeats every 30 minutes |
| `lane_parked_minutes` | 120 | a coder task has been parked on open jobs for longer (suppressed only when `mjs ls --json` succeeds, every open Servbot job of the task names >=1 known active MJS job or map group `g...`, at least one is `running` inside its own time limit, and none is past its limit, unknown to MJS, terminal, or queued/starting longer than `lane_parked_minutes`; for each `g...` group, `mjs ls --group <id> --json` is also queried within the same timeout budget and verified consistent with `mjs ls --json` — every active member present, no foreign group or ID collision — then the group must have at least one `running` member, `done` members are allowed, and every other member must be `running` within its time limit or `queued`/`starting` within `lane_parked_minutes`, so any `failed`, `cancelled`, `lost`, unknown, over-limit or over-queued member alarms; when MJS cannot be asked or returns malformed/inconsistent data, alarms as before) |
| `task_pane_idle_minutes` | 30 | a running task's pane has stayed idle or done for longer, with no open job at alert time. The clock starts at the first observation of the same running attempt, pane, terminal, session and `state_change_seq`. Skipped when Herdr is unavailable |
| `review_changes_unhandled` | 20 | the latest verdict for a target asked for changes more than this many minutes ago and has no unblocked follow-up (queue and claim waits count, chained `NAMEfixM` (`M > N`) matches `NAMEfixN`, and tasks that moved `queued`/`ready` -> `running`/`parked`/`done` between `servbot ls` and `servbot_runnable` stay eligible; failed, cancelled, missing or CHANGES dependencies disqualify queued and ready fixes). Only verdicts at most `review_changes_max_age_hours` old (default 24 hours) are eligible |
| `review_ready_minutes` | 30 | a queued or ready review task Servbot could dispatch has waited longer (0 = off). Uses the same readiness helper, blockers and transition clock as `coder_idle_minutes`, including the latest dependency finish; skipped when Servbot is unreadable. Text: `ALERT review_ready <task>: ready N min, M review pane(s) of its model enabled`. The count includes enabled `Reviewer rules` panes matching its model, labels, effort and lane, whether busy or free. One episode per task, with the usual `realert_hours` repeat and clearing rules |
| `changes_rate_last10` | 0.6 | the rate over the last 10 reviews is above it (needs 10 reviews) |
| `unprocessed_event_minutes` | 30 | the oldest unprocessed event is older |
| `tip_ready_minutes` | 30 | a tip has been `ready` and unmerged for longer (since its test job or newest review finished, whichever is later) |
| `origin_behind_hours` | 8 | `master` is ahead of `origin/master` and the last push is older |
| `gates_failed_in_a_row` | 2 | that many gates in a row failed |
| `progress_done_drop` | 0 | MATCHING + FAKEMATCH functions fell by more than this between the last two rows of master's `docs/progress.csv` (subject: the newer row's commit; m7-demtrip1: 9,490 -> 9,423 went unnoticed for a day on 2026-11-26). `tools/demotecheck.py` on each lane tip merged between the two rows names the functions |
| `tip_held` | (none) | an open tip is held by `orch_automerge.py` at its current revision after a CHECK FAILED merge (subject: the tip; text: the CHECK FAILED line, e.g. the demotion tripwire's list); in force until the tip's revision changes |
| `servbot_unread` | (none) | one of the three Servbot queries (`tasks`, `tips`, `jobs`) failed, timed out or returned malformed/duplicate rows; its own sections show `GAP` lines while independent sections still run and held in-force alerts stay listed as `not re-checked (<query> unread)` |
| `flow_stale` | 20m | on a `--notify-agent` run, the previous `flow-report.md` is missing (while `flow.db` exists), unreadable or older than 20 minutes |
| `flow_failed` | (none) | on a `--notify-agent` run, collection, config, database or write failed with an error (exit 2) |

The duration and rate limits trip only when the value is strictly above the limit (equal does not trip); the two count limits (`lane_changes_in_a_row`,
`gates_failed_in_a_row`) trip at the limit.

The parked alert names the task, lane and open job IDs. It measures from the current attempt's `task-park` entry in Servbot's `events.log`, beside
the database (`SERVBOT_DB` or `~/.local/share/servbot/servbot.db`). If that entry is unavailable, it estimates the wait from the oldest open job.

A review counts as handled if an open or merged tip created after the verdict lists the target under `tasks` or `fixes`, or if a coder task
with the same ID stem has a higher `-rN` attempt number in any state. A queued, ready, running, parked or done coder task also handles it if
it depends on the review, or if it was created after the verdict and depends on the target or names the review report in its brief path or text.
Follow-ups without one of these links are invisible to the check.

When every host in `mjs hosts` is disabled, `mjs_outage` groups parked tasks, idle or starved coders,
waiting ready tips and unhandled reviews. A new member triggers one fresh wake. The watchdog
still sees individual stalls and can escalate a stale poll during the outage. Overdue active merges and lost wakes after jobs close still alert separately.
An unreadable MJS query or a stopped daemon gives a GAP and leaves the ordinary alerts in place. An ancestor of `origin/mml1-1.0` counts as merged.

The report emits a **new** alert as soon as it first sees the episode. While the alert stays active, `realert_minutes` in
`config/flowreport.yaml` maps these keys to repeat intervals in positive whole minutes.

- `approved_unmerged_hours`, `changes_rate_last10`, `coder_idle_minutes`, `coder_starved_minutes`, `coder_type_queue_below`, `gates_failed_in_a_row`
- `lane_changes_in_a_row`, `lane_parked_minutes`, `lane_unmerged_hours`, `mjs_outage`, `orch_context_tokens`, `origin_behind_hours`
- `progress_done_drop`, `review_changes_unhandled`, `review_ready`, `task_pane_idle_minutes`, `tip_held`, `tip_ready_minutes`, `unprocessed_event_minutes`

An `alert` disposition in `retro_log` containing `ACCEPTED`, an alert key and its subject in the same clause (split on semicolons,
newlines, periods and plus signs)
holds the unchanged cause for `accepted_realert_hours` (default 6), overriding shorter repeat intervals. For starvation, `coderN starved
ACCEPTED` is also recognized. `NOT accepted` does not count. Starvation also retains the existing resolved-model, alias and short-name
matching (for example `Opus dry ACCEPTED`); naming a specific `coderN` restricts acceptance to that pane. The first pane accepts
`mml-coder` or `coder1`, never the prose word `coder`. A clause naming multiple panes must put the subject directly before
the alert key or `starved`, and `ACCEPTED` must follow it before any other pane is named (`mml-coder starved, coder3 ACCEPTED` does
not accept `mml-coder`); a pane named only inside a closed `( )` aside does not count, and `ACCEPTED` may instead lead the clause as a
label directly before the subject (`ACCEPTED: coder3 starved, coder2 waits` accepts only `coder3`). The acceptance binds
to the event and report figures visible at its timestamp. Elapsed ages, usage growth in one orchestrator session and disposition
suffixes do not change the cause. A different task/pane, a cleared and returning alert or a new reason ends acceptance; a changed
cause reports immediately and then follows normal timing until accepted again. Legacy stored starvation figures without `task`
have unknown task/reason, so comparison against them uses only model and since. Both dry-run and regular reports use this planner.
`tools/alertquiet_replay.py --flow-db PATH --servbot-db PATH --events PATH --date YYYY-MM-DD` reads historical alert emissions and
reports disjoint drop counts by key, using Servbot event/job lifetimes for parked reservations. It does not reconstruct unrecorded
alert candidates. Acceptance uses the same matcher as regular reports.

An unknown key causes exit 2 and the error lists the accepted keys. The shipped config uses
120 minutes for `coder_starved_minutes` and 30 for `coder_type_queue_below` and `orch_context_tokens`. When omitted from the
mapping, each of these three uses its built-in 30-minute interval. Other unlisted keys use `realert_hours` (default 6).
Per-key intervals longer than two minutes allow two minutes for timer drift. An alert that clears is reported again as a new
episode if it returns. `--notify-agent NAME` sends the new ones (at most 6 lines and the
report path) with one `herdr agent prompt`; without it nothing is sent. `--now EPOCH` replaces the clock, for tests and replays. Tests:
`tests/test_flowreport.py` (synthetic data; no Servbot or git).

### Wake watchdog

`tools/orch/orchwatch.py` (task m7-retrotool24, retro 2026-12-05 proposal 1: coders sat starved while the orchestrator had stopped polling
its wakes) runs at the end of every flow run that sends (`--notify-agent`) or is a `--dry-run`. A **stall** is a run where
`coder_starved_minutes`, `review_changes_unhandled` or `tip_ready_minutes` holds (new or not) and `wake-state.json` `last_poll` is older
than `poll_stale_minutes`. On the first run of a stall it sends one `herdr agent prompt AGENT` (which alerts hold, how old the poll is, and
"cycle first (tools/session_cycle.py)" when `orch_context_tokens` holds too) and records it in `watchdog-state.json` (`stall_poll`,
`prompted_at`, `notified_at`). The next run that still sees the same `last_poll` shows one `herdr notification show "MML orchestrator
stalled"` to the user (once per stall; never a second prompt). A new wake poll removes the state file. Herdr missing or failing is one
`orchwatch: warning:` line and nothing is recorded (the next run tries again); the flow run's exit code never changes. `--dry-run` prints
`orchwatch: dry run: would ...` and writes and sends nothing. No `wake-state.json` = nothing. Settings: the `watchdog:` section of
`config/flowreport.yaml` (`enabled`, `agent` (default `mml-orchestrator`), `poll_stale_minutes` (30), `notify_user`); an invalid section
is exit 2 like any config error. Tests: `tests/test_orchwatch.py` (injected clock, fake herdr runner) and the watchdog tests at the end of
`tests/test_flowreport.py`.

## Daily retro

`retro_queue.py` (task retro1, 2026-11-17) queues the daily retro: one Sol coder task `mml-retro-DATE` (`--model gpt-6.1-sol-high --role code`: since Servbot's pane roles, sbrole1 2026-11-27, the Codex panes take reviews only; m7-farmnode2) from `config/servbot-templates/retro.md`. It runs
`tools/flowreport.py` first (fresh figures), then adds the task with the window's changes-requested review files, the flow report, and the previous
`.team/retro-*.md` (the newest dated before `--date`) and tabulates the `CLASSES:` line of each retro report of the six days before `--date` (`no retro` / `no CLASSES line` for a gap; a malformed line is not an error) for the seven-day recurrence rule: both modes build the table from the report files, so a real run and a dry run render the same text for the same files; a real run also stores each valid line in the table `retro_classes` (insert or replace by date; a missing or malformed line stores nothing). A row stored for a date whose file is later missing or malformed stays in the table (history is not deleted) and is not rendered; nothing in `retro_queue.py` reads the table back (`retro_log.py` or a later report may); `--dry-run` stores nothing. The task also gets `applied` (task flowdb2): one line for each `applied` row of the retro log whose retro date is one of the 14 days before `--date`: the date and proposal number, the text, the metric key, the metric's value in the last run before the row was written and in the newest run (`n/a`: that run has no such key or there is no such run), or `(nothing was applied in the last 14 days)`; the reader judges keep, revert or too early from these lines and the Trend section. `.venv/bin/python tools/orch/retro_queue.py --dry-run` prints the `servbot add` command and adds nothing.
It is idempotent: a task `mml-retro-DATE` in any state ends the run with exit 0 and no change. Exit 2 is an error (one line), including an unexpected one, reported as `retro_queue: internal error: TYPE: message`; a crash is never exit 1. The reader writes
`.team/retro-DATE.md`: one bottleneck, at most three proposals, each Tier A (the orchestrator applies it and logs it with `retro_log.py add`) or Tier B (the
user decides, in one digest a day). Who may change what: `docs/team.md`, "Flow report, daily retro, and who may change what". Tests: `tests/test_retro_queue.py`.

**The retro log.** `tools/orch/retro_log.py` is the orchestrator's one way to write it (it replaced hand edits of `.team/orch/retro-log.md`):
`.venv/bin/python tools/orch/retro_log.py add --kind applied|declined|reverted|alert|note [--date YYYY-MM-DD] [--proposal N] [--tier A|B] [--metric KEY] [--task ID] --text TEXT`
writes one row (`applied`, `declined`, `reverted` need `--date` and `--proposal`; `applied` also `--metric` and `--task`, `--task none:REASON` before the task exists; `alert` and `note` take no `--proposal`; `--metric` must be a key the database has seen, else exit 2
with the nearest keys; text and task id go through `flowstore.safe_text`), and `retro_log.py ls [--days N] [--kind KIND]` lists the rows oldest first, one line each (`TIME RETRO-DATE KIND #N|- TIER METRIC TASK: TEXT`; `-` for none; a newline in a text is shown as `\n`). Example:
`retro_log.py add --kind applied --date 2026-11-16 --proposal 2 --tier A --metric reviews.last10.rate --task mml-x --text "review of lint findings before merge"`.
The first writing run, when `ORCH/retro-log.md` exists, imports each non-empty line as a `note` row (stamped with the file's time; bytes that are not UTF-8 are replaced, a NUL is escaped) in the same transaction and renames it to `retro-log.md.imported` after the commit (`.imported.N` when that is taken; never a delete or overwrite; a directory in its place is left alone with one note). Exit 0, or 2 with one line (`retro_log: error: ...`, or `retro_log: internal error: ...`). Tests: `tests/test_retro_log.py`.

## Timers

`systemd/` holds two user timers: `mml-flowreport` (every 15 minutes: `tools/flowreport.py --notify-agent mml-orchestrator`, `SuccessExitStatus=1` because exit 1 only
means a new alert) and `mml-retro` (daily 08:00 local: `retro_queue.py`; `Persistent=true`, so a missed 08:00 runs at the next start). Both are `Type=oneshot` with the
`PATH` and `HERDR_*` variables of `servbot-watch.service`, in `/home/chris/MML1`. The user runs `tools/orch/install_flow_units.sh` (copies the files to
`~/.config/systemd/user/`, reloads, enables both timers; `--uninstall` reverses it, `--dry-run` shows the steps). Look: `systemctl --user list-timers 'mml-*'`,
`journalctl --user -u mml-retro.service -n 20`. Checked with `systemd-analyze --user verify` and `systemd-analyze calendar`.

## Services (systemd user units, task m7-loopfix1)

`systemd/mml-orch-wake.service` runs `tools/orch_wake.py` again and again through `wakeloop.py`. Each event's full text goes to
`.team/orch/wake-unread.json` in arrival order and replaces `.team/orch/wake-latest.md`. The `mml-orchestrator` pane is prompted
with the first line, unread count and reader command, only while the pane is idle or done
(never into a running turn; a pane that never becomes idle within 4 h is logged as undelivered and the loop goes on), and never while its input line holds typed text, m7-sluser1). The limit, as for
the mjs skill's `mjswake.py --wake` (it replaced the farm skill's `farmwake.py`): **a pane waiting on its own background shell reports `working`**, so the orchestrator leaves no background shell
running and no longer starts its own `orch_wake.py` (the service holds `.team/orch/wake.lock`; a hand-started one exits 4).
`systemd/mml-orch-automerge.service` runs `tools/orch_automerge.py` the same way, with no prompt of its own: its
`.team/orch/am-MMDD-HHMM.log` is what the wake service reports as `AUTOMERGE`, so the orchestrator is prompted once. Its last event
is in `.team/orch/automerge-latest.md`. With `automerge: {push: true}` (`config/orch.yaml` overlay; default off, m7-sluser1) it
pushes the integration branch after each merge it makes and says so in the event line. A tip it holds after a CHECK FAILED merge (`checkfailed.json`) is
checked again only by `.venv/bin/python tools/orch_automerge.py --rerun TIP` (m7-splatrc1): deleting the hold by hand reruns nothing for an unchanged
merge sha (the same MJS key returns the cached failed job); `--rerun` makes the next poll drop the hold and submit under `...-rerunN`, a new N only once `mjs status` confirms the held job ended (a queued, running
or unconfirmed job keeps its key: the poll reattaches; m7-splatrc1fix1). Both run in `~/MML1` (master). No sudo: these are user units, like `servbot-watch`.

On a wake prompt, run `tools/orch/wakeread.py` from the main checkout and act on every printed block, oldest first. It prints
each event with its timestamp and clears the queue after flushing stdout. A shared `wake-unread.lock` serializes the writer
and reader, with atomic file replacement for each queue update. At most 200 events are kept per watcher. When the oldest unread
events are dropped to make room, the next read warns with the total dropped since the last drain. The no-pane automerge loop
has its own queue, readable with `tools/orch/wakeread.py --name automerge`.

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
After the unread queue change merges, restart `mml-orch-wake.service` and use the reader for new wake prompts. Tests:
`tests/test_orch_wakeloop.py` (fake watcher commands, fake herdr, queue cap and reader/writer race).
