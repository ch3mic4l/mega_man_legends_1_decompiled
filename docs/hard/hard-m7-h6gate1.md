# m7-h6gate1: commitgate [H6] ties, CHECK line, timed records, exact-SHA retry

Task m7-h6gate1 r1 (2026-12-08, lane `farmhits`, BASE `ae8139d855`). Tool: `tools/commitgate.py`; rules in its docstring and in
`docs/commands/reports.md` (commitgate row). Tests: `tests/test_commitgate.py`, `tests/test_reportlint.py` (the [H1]/[H6] cases).

## What changed

1. **Ties.** Times compare at git's whole-second resolution. When a run's time falls in the same whole second as the descendant's
   committer time, the result is a `tie`: a `commitgate: note tie:` line that names both SHAs and both times. A tie is never
   a FAIL and never a pass, and the summary counts it as `T tie`. A run in a later second stays `late`.
2. **Self-attributing `make check`.** The `check` recipe's last line is `CHECK HEAD <full sha> exit <rc>` (the form `LOG_RE`
   already reads) when HEAD resolves and `git status --porcelain --untracked-files=no` is empty. Otherwise its last line is one of
   `make check: no CHECK line (no git HEAD | git status failed | tracked tree dirty)`. The exit status and the
   other output are unchanged. Explicit lines already won over a job's own status, so a batched job's `make check | tail -N`
   now attributes its entry SHA, whatever the steps around it do. It still has to sit at that SHA or name it; that rule is
   unchanged. When a batched job's other step fails, MJS marks the whole job `failed`. So the explicit lines of a `failed`
   job count too (`aff1cbf6db`); its exit status still never does.
3. **Record-named jobs.** `--collect-only` also keeps the job that each retained checksummary record names (`# mjs job:`),
   whatever that job's command is. The evaluation times the record from that job's `submitted`. A record that names a job the
   client does not list stays `untimed`.
4. **Exact-SHA retry.** A late green run becomes a `retry` note (never a FAIL, never a pass) only when all three hold:
   - an earlier job at the same SHA was submitted at or before the descendant's commit second (a tie counts);
   - an accepted proof shows that earlier job ended before its check started;
   - the later run at that SHA is green.

   Collection keeps the `failed` make-check jobs for this.
5. **Neutral `|| true`.** The status grammar accepts `|| true` after a list that has no check and no `cd`, as in
   `ninja >/dev/null 2>&1 || true; make check | tail` under `-e -o pipefail`. Such a list cannot end the script or skip the check.
6. **reportaudit.** [H6] (`commit_gate`) skips the `tie` and `retry` notes. `per_commit(..., stem=)` ([H1]) also counts a green
   run at the exact SHA from the task's commitgate snapshot. `tools/reportlint.py` does not pass `stem` yet: that is a carry,
   because lane4 holds unmerged edits to that file.

## Accepted retry proofs

| proof | holds when | negative controls (stay `late`) |
|---|---|---|
| `configure` | the job is `failed` (or `done` non-zero); it runs at one revision (`/opt/mml/entry.sh SHA`, with no `git checkout`/`switch`/`reset`/`worktree`); its command names `make check`; the last step line of its log (ignoring `mjs-entry:` and blank lines) is make's `make: *** [Makefile:N: configure] Error N`; and nowhere in the log is there a `make check:` line, a `CHECK` line, a `byte-identical` line or a ninja `[N/M]` line | the earlier job ran make check and went red; the build failed (ninja lines, a non-configure make error); configure's error is not the last step line; a CHECK line is present; the log has no step line at all; the earlier job was submitted after the descendant; the job was cancelled, exited 0, moves HEAD or is not a make-check job |

The rule behind the proof: `check` depends on `disc`, which depends on `configure`. Once configure failed, make cannot have
started the check. No other proof is accepted. A build error counts as a real red at that SHA, even when a later run at the
same SHA passes.

## Validation on real history

Snapshots were collected on the host with this tool (`--collect-only`). They were evaluated in MJS job `261208-094028-8627d4`
(an image job: snapshots as `--input`, git history read from `/mjs/repos/mml.git`), once with the tools at `cb99307d7b` and
once with the BASE tools (`ae8139d855`).

| range (lane) | SHA | expected | BASE tools | new tools |
|---|---|---|---|---|
| subrec46 `b9807f9ee1..a60b20388f` (lane3) | e50f2884d6 | tie note | late | note tie (14:55:45.7 vs 14:55:45) |
| | d844b963e2 | tie note | late | note tie (14:55:51.2 vs 14:55:51) |
| | e5c28c73a8 | tie note | late | note tie (14:57:06.2 vs 14:57:06) |
| | 271a448960 | retry note | late | note retry (261208-065642-0f9697 died in configure, in time; 261208-072329-c0cf01 green) |
| | summary | exit 0 | 7 pass, 4 fail | 7 pass, 0 fail, 3 tie, 1 retry (exit 0) |
| subrec35fix1 `246124d6d8..b6bdcac3d7` (decomp) | 5aea4862a8 | timed, pass | missing (job unattributed) | pass (261207-160405-ee0305, via the neutral `ninja ... \|\| true`) |
| | summary | exit 0 | 1 pass, 1 fail | 2 pass, 0 fail (exit 0) |
| subrec34 `993a68150c..3048825b50` (swfix) | 92a2e1f5a6 | tie note | late | note tie (06:50:07.7 vs 06:50:07) |
| | eda6afc667 | tie note | late | note tie (06:50:59.4 vs 06:50:59) |
| | summary | exit 0 | 3 pass, 2 fail | 3 pass, 0 fail, 2 tie (exit 0) |
| subrec47 `4cf04943af..604e0350f2` (decomp; its range also holds subrec48 and subrec52) | a845e8596a, 89f28e205f, dbfd50d0a9 (47); 919fc1f69f, 99a58844cb, 96ec017b13, cc6ff4c710 (48); 6df501dc65 (52) | stay late | late x8 | late x8 (exit 1) |
| | summary | 8 findings stay | 6 pass, 8 fail | 6 pass, 8 fail, 0 tie, 0 retry |

The subrec47, subrec48 and subrec52 rows stay findings because their jobs ran before the CHECK line existed: their logs carry
no `CHECK` line, and `make check | tail` without pipefail proves nothing. Their acks remain recorded deviations.

The brief's description of cause 3 does not match the facts. The snapshot did carry 5aea4862a8's job, 261207-160405-ee0305. Its
script `set -o pipefail; ninja -C . >/dev/null 2>&1 || true; make check 2>&1 | tail -25` failed the allowlist on its `|| true`, so
the job was unattributed. The only evidence left was the report text, which has no time, so [H6] read it as `untimed`. Item 5
(neutral `|| true`) fixes that case. Item 3 (record-named jobs) covers the case the brief describes and has its own fixture test.

Item 4's [H1] finding came from the report text. Its line `make check at 271a448960: PASS exit=0 (... failed in configure ...)`
holds `failed` in the same clause, so `evidence_revisions` skips it. `per_commit(stem=)` now reads the snapshot's green run at
the exact SHA. This takes effect once reportlint passes `stem` (see the carry).

## Fresh batched job (step 5)

MJS `261208-095403-56e317` ran at `b049c54473` with the command `bash -c 'make check | tail -3; .venv/bin/python -c "raise
SystemExit(3)"'`. It ended in state `failed`, exit 3, and `propagates()` is False for it. Its log's last check line was `CHECK
HEAD b049c54473262d8a400411835e063e9cbecc04c0 exit 0`. In MJS `261208-100727-e88372`, `commitgate.job_runs` (tools at
`aff1cbf6db`) gave one run: `b049c54473 exit 0 via log line`, with no notes. The same job rerun of the four ranges with those
tools returned the same verdicts as the table above. The only change is that subrec47 now cites 14 MJS jobs instead of 13,
because a failed job's log lines are read; its 8 findings are the same.
