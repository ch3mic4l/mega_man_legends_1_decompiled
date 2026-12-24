# Lane rules (the short sheet every coder and reviewer session reads)

This sheet replaces reading `docs/team.md` and `docs/compiler.md` whole. `CLAUDE.md` is always loaded and still applies. Search the long
docs (`grep -n`), never read them whole: the name rows (`grep -rn ADDRESS docs/naming/`), `docs/commands.md` and `docs/claims.md` are far
too big. Each rule below is one line tagged `[ID]`; its reason, date and full old wording are under `### ID` in
`docs/lane-rules-history.md` (not read by tasks). Task-type sheets: index `docs/lane-rules-functions.md`.

## Integration branch

`config/branches.yaml` holds `integration` (`mml1-2.0` since 1.0.1, 2026-12-21); Python tools use `from branches import integration_branch` with
`tools/` on the import path, and shell callers use `python3 tools/branches.py integration`. `MML_INTEGRATION_BRANCH` overrides it for
tests; this setting does not rename or move a branch.
**Branches (user 2026-12-20, FOUND-Q2, FOUND-Q3).** `mml1-2.0` is pushed after each green gate, never forced. `mml1-1.0` is frozen since
1.0.1 (2026-12-21): only outside pull requests go in, and they are then merged into 2.0 on demand. Merges go 1.0 -> 2.0 only.
Where these rules and the docs say `master` for the branch lanes merge ("a master merge", "master's rows"), read the configured
integration branch. A lane's first merge after a switch is `git merge --no-ff mml1-2.0` by name (its own `branches.yaml` still says
`mml1-1.0` until then), and Servbot's `git.base` follows via `tools/branches.py servbot-sync`. `release_1_0_tag` and `release_1_0_1_tags`
are metadata no tool reads. The 2026-12-06 cutover: `docs/cutover.md`.

## Coder rules

**Your task.**
- [C1] Work only in the worktree and branch the brief names; never touch the configured integration branch, never push; commit per `CLAUDE.md` with `make check`
  green; use only the `servbot` verbs on your own task that the prompt lists; never add, cancel or reprioritise tasks.
  A commit that changes only documents may skip its own `make check`; the next code commit and the tip must be green (RETRO-Q1, user
  2026-12-04). A path `covered()` in `tools/reportaudit.py` accepts is an input, never a document: `src/`, `include/`,
  `config/`, `tools/maspsx/`, `tools/maspsx-patches/`, `tools/asm/`, `tools/disc/` and the paths in its `BUILD_INPUTS` (`Makefile`, `configure.py`, ...).
  Submit each code commit's MJS `make check` (`tools/mjs/gate.py --task ID --kind commit`: the code-only commit gate, or the full home
  `make check` for a packer-input commit; GATECODE-Q1 (b), user 2026-12-09; the full `make check` runs at the tip gate) before your next code commit and keep
  working: never park or wait on it; collect them with `commitgate.py --collect-only` before the tip gate. A red result is fixed before anything else. A disclosed
  run of red commits is squashed with its repair into one commit by the orchestrator in a local rebuild of the lane before its tip
  merges (SR7-Q1 (b), user 2026-12-06); coders never rewrite history. A check submitted late (after the next code commit) that is green
  at its own SHA is an acknowledged deviation: disclose it in the report; no squash, no fix round (orchestrator 2026-12-07 16:4x, subrec25fix1;
  SR7-Q1 squashes only runs red at their own SHA). `tools/commitgate.py` checks it (reportlint [H6]); the pre-commit hook `tools/commitorder.py`
  refuses a code commit until the previous code commit's `make check` was submitted with `tools/mjs/run.py REV -d` from this worktree.
  A FINISHED RED gate on the previous code commit blocks the next code commit until a fix commit lands (directly on the red commit,
  or declared with `MML_COMMITORDER_REPAIR=<red SHA>`; m7-commitred1).
  Its override `MML_COMMITORDER_SKIP=<reason>` is the orchestrator's alone: coders never set it (and never `--no-verify`).
  The hook `tools/stagedlint.py` refuses a staged C or header line extentlint or xdeclcheck reports, and a new pc_game `--switch` without its row in `docs/commands/pc.md`.
- [C1a] **Every job through MJS** (user 2026-12-02 16:5x), with a named exception list of two entries that run in the pane
  (SESSLOG-Q1, user 2026-12-07 22:0x; CLAIMEDIT-Q1, 12-08 00:0x): **1.** the report lint `tools/reportlint.py`; **2.** the claim-row
  edit `tools/claimslint.py --add` / `--release` (it only edits `docs/claims.md`; in a job the edit would land in the job's clone).
  Every other job, every other claimslint mode (the plain check, `--range`, `--stale`, `--archive`) included, stays an MJS job.
  Size jobs honestly: a check or gate `-c 4`, a lint `-c 1`/`-c 2`, `-c 8` only for the long suites (queue wait median 0.7 min at
  `-c 4`, 7.3 min at `-c 8`; session review 2026-12-07). The standard gates: `tools/mjs/gate.py --task ID --base BASE --kind
  commit|tip|final` (`docs/mjs.md`, "Gate jobs"); a hand-built `tools/mjs/run.py` line only for what it does not cover.
  A gate job that ended failed, cancelled or lost for an infrastructure reason (a false timeout): report it, then resubmit with
  `gate.py ... --rerun-failed` (MJS F75); never hand-rekey (m7-rerunfail1).
  For tip/final gates use `--no-wait` and park on the printed `--finish PLAN` waiter, then its MJS job waiter, instead of waiting in the pane.
- [C2] Start with `git merge --no-ff "$(python3 tools/branches.py integration)"`, then run `git submodule update --init --recursive --checkout` before building
  (`make check` green). That merge is your BASE unless the brief says otherwise. Do a review's
  addendum fixes first. Never reset, amend or rebase commits that are parked, in review or merged. A branch with the old single
  naming files: see [N0] in the naming sheet.

**Your task type's sheet** [C5] (from `/home/chris/MML1/docs/`; index `docs/lane-rules-functions.md`): read the one(s) your task
needs, whole, once, before the first edit; their rules bind whether or not you read them. A tooling, test or docs task reads none.
- **Naming** (renames, naming pass, name rows, stale claims, naming preflight): `docs/lane-rules-naming.md`.
- **Promotion** (decompile, match, promote, FUNCTIONAL, FAKEMATCH, functests, or any edit to game C: `src/` outside `src/pc/`,
  `include/`): `docs/lane-rules-promotion.md`.
- **Route** (route, card, press file, release entry, release check, state identity, PC timing): `docs/lane-rules-route.md`.

**Merge conflicts with master** [C3]: resolve the routine ones yourself, never BLOCKED for them:
- `docs/claims.md`, `docs/naming/<unit>.md`, `docs/naming-log/<unit>.md` and other row lists: keep **both** sides' rows.
- `docs/claims.md` is one table: one line per row, exactly 3 cells (lane | scope | state), nothing else among the rows, an honest
  current state; `python3 tools/claimslint.py` must pass.
- claimslint says `a row docs/claims-archive.md already holds` (a master merge brought moved rows back): run
  `python3 tools/claimslint.py --archive` and commit both files (it drops only word-for-word copies of archived rows and moves
  `released` rows; a row of yours that is not released stays).
- A file your range did not change: take master's (`git checkout --theirs PATH`). The same lines in another order: master's order,
  one copy of each line.
- A line one side added must be in the result: never take a side whole in a file both changed. `tools/mergeloss.py` (in every tip gate, a
  merge's commit gate and the range lints) fails on a lost one. Kept is only the same line in the same file, or a plain list of file names (or Python imports) with both sides' elements: a line
  you wrote anew (a number, a comment, another wrapping) needs a reason too: `Merge-dropped: PATH: why` in the merge's message, or
  `Merge-dropped: MERGE_SHA PATH: why` in a later commit's; `PATH /REGEX/` names only the lines the pattern fits (prefer it;
  a reason that closes nothing produces a gate WARN, so read `--commit MERGE --table` before you write one).
- Then `make check` and `make pc-check` before the merge commit; list each resolution in the report. BLOCKED only when a function your
  own range changed conflicts: name it and the master commit.

**Gate warnings** [C4]: Report open-lane clashes with the file, lane and resolution. A clash with integration still
fails and requires a merge. A surplus reason alone warns. Any unexplained loss, invalid reason or crashed check fails.
The successful count includes warnings and the summary shows their count (`gate: 5/5 passed, 1 WARN`).
For open 2.0 lanes keep both additions or list extensions and raise a question on competing logic edits.

**Standalone skip rule** [C4] (subject to the open-lane ruling): after each function's commit run `.venv/bin/python tools/branchclash.py`. On `branchclash: CONFLICT <file> with
<branch>` for game code (`src/`, `include/`, not the functest registry), `git revert` that function's commits, skip it and name file and
branch in the report. "Not counted" conflicts are fine. Put the last `branchclash:` line in the report.

**Protected lines** [C4a]: a brief whose `Checks:` name `tools/protectlint.py` (typing sweeps) forbids changing a line that at BASE carries a codegen warning or a frozen symbol unless a `Protect-allow:` line of the brief unfreezes it; reportlint [X3] checks it; [X4] requires quoted subreclint summary, diagnostics, range and retained tip MJS evidence under the heading exactly `Checks` when the brief names subreclint.py (`docs/commands/reports.md`, [X4] row).

**Claims and naming preflight** [N1, N2]: renames follow the naming sheet (ruling 23: no **live** claim of another lane on the file
or section). Add your own claim row before the first edit and release it in the last commit; reportlint [X1] (`tools/claimslint.py
--range BASE..TIP --task ID`) checks every own commit's paths against the row as it stood before that commit. `docs/claims.md` holds the live rows only:
your released row stays there until the orchestrator's sweep (`tools/claimslint.py --archive`) moves it to the end of
`docs/claims-archive.md` (append-only, the rows that are over; never edit it by hand).


- A renaming task runs `make check`, including the overlay data-name guard (`tools/dataclash.py`).
- File rename tasks (`Scope: rename-only`) change source paths and build or config consumers only (`tools/rename.py file ... --no-docs`);
  `tools/renamedocs.py BASE..TIP --write` runs once, after the last rename set has landed, for the documents.

**Before the report.**
- [C6] Run `git diff --check BASE HEAD`, `make check`, `make pc-check`, `make hygiene` and the brief's `Checks:` (one job: `tools/mjs/gate.py
  --task ID --base BASE --kind tip [--also CMD]`); each result goes in the report. A range with code commits also collects its gate evidence on the host: `tools/commitgate.py --range BASE..TIP --task ID
  --collect-only` (MJS client calls only: it writes the job records, logs and records to `.team/commitgate-<stem>.txt` and prints no
  verdict); the evaluation is a job: reportlint [H6] does it in its MJS job, or `commitgate.py --range BASE..TIP --jobs FILE` in an MJS
  job with that file as input; that job's summary line goes in the report. A promotion task runs that sheet's longer list [P19] instead.
- [C7] A range touching `config/` or `tests/`: `make mergetests-range BASE=<BASE>` before STATUS; its last line in the report.
  reportlint checks it at the tip ([H7]), and a code range's tip `make check` ([H8]; no ack); a make-check gap note or a
  `make check | tail` without pipefail set before it ([H9]) and a check run in the pane without an `MJS GAP:` line ([H10]; not the two [C1a] exceptions) fail too (m7-retrotool22).
  A required check whose cited MJS job ended red, INCONCLUSIVE/timed out or is unfinished is an error, never a carried row ([H11]; no ack),
  and a brief step or required check marked carried / NOT THIS TASK needs an orchestrator ruling cited on its line ([H12]; m7-retrotool32).
- [C7a] **A tip gate red only by claimslint, branchclash or mergeloss** (m7-gatesteps20a): its passed steps count ([H7], [H8], [U1],
  [H11]); do not run `make check` or `make mergetests-range` again. For each red step put one line of its own in the report, outside a
  fence: `Gate ruling: MJS JOB step STEP: orchestrator YYYY-MM-DD HH:MM, "the words of the ruling"`
  (JOB the tip gate's MJS ID, the time as the ruling gives it, e.g. `19:2x`; the quotation at least 20 characters, copied from the
  ruling). It counts only for a one-job gate that `gate.py` started for exactly the tip and that ran to its `gate: N/M passed` line;
  any other red step (`make check`, `pc-check`, `hygiene`, `pytest`, `mergetests-range`, ...) is never accepted, whatever is quoted.
- [C8] List-scoped retries: the brief's `## Retry pool` (one `- unit:function` per row, `Allowed exclusions:`, `Retry evidence:
  required`) gets a `Retry dispositions` table with result, evidence, counts and expected bytes per disposition, pending and excluded too.
- [C9] A merge task or any stated state comparison: `.venv/bin/python tools/mergepreflight.py REPORT --brief BRIEF` (0 findings or each
  accounted for); quote `tools/statecmp.py` for every state-identity, field-count or checkpoint figure.
- [C10] One line of evidence per mandatory brief item (a figure, a commit or a check line); measured tries listed apart from triage
  and skips.
- **Obligation table.** Cite the final MJS job's tested SHA (or explain the tested descendant), evidence for each carried repair's named path or symbol, and each production experiment's own command and result in its row.
- [C11] Run each required check through `.venv/bin/python tools/checksummary.py run --task ID --check NAME [--label base|tip] --
  COMMAND` and paste `tools/checksummary.py summary --task ID --brief BRIEF` as printed. Never retype results; a failed run is stated as
  failed; a PASS needs the tip's passing run; a required farm check needs a farm run of the final tip; `unchecked` lines are not passes.
- [C12] Last, ONE foreground command (never end the turn between the `STATUS:` line and `servbot done`; m7-slpre1):
  `.venv/bin/python tools/reportlint.py REPORT --brief BRIEF --pre-review && servbot done ID --report REPORT`
  (in the pane: [C1a] exception 1, the Servbot pre-review's own mode, about 5 s; in this mode a report that lists commits needs its
  `Review range: BASE..TIP` line, a `Range:` line does not count: [Y1], m7-retrotool33; and every FAIL step of the tip gate you cite for the
  tip is a finding unless a line naming the step cites a ruling, an unreadable tip gate log a GAP: [H13], m7-retrotool34). Commit before any release check you cite. Its line
  `- reportlint: 0 findings (run last)` goes in the checks above `Tested:`; settle each finding (its `how to clear` line says how) or
  acknowledge it (`- reportlint ack [RULE] ...`), rerun. An item
  still open after the full time box: `STATUS: DONE` with the item named as not done (best result, lever); `STATUS: BLOCKED` only when
  the task cannot go on at all.
- Route and release-entry ranges also run [R1] (route sheet).

**Scratch** [C13]: task scratch in `~/.cache/mml-tmp/<task>` (never bare `/tmp` or the session scratchpad); point `--basetemp`/`TMPDIR`
there for big runs; delete it at the end and say so in the report.

**Keep your context small.**
- [C14] Pipe output through `| tail -n 20` or `| grep`; read files by line range; batch lookups: list your questions, answer three or
  more in one command.
- [C15] A hunt of more than about five searches goes to a helper: one script that does the whole hunt (a Claude lane may use an
  `Explore` subagent only where its brief allows subagents); only the answer enters your context.
- [C16] A lasting answer (format, address, table location) goes into the doc that owns it in the same task.
- [C17] Read earlier reports only where the brief says, and only their summary and the named part.
- [C18] Wait on a long non-MJS command with `run_in_background`; never `until ! pgrep -f NAME`. For MJS waits, follow [C28] (its Claude and Codex rules differ).
- [C19] Stop only your own processes: by a recorded pid, or a pattern with your worktree path after `pgrep -af` and a cwd check; never
  `pkill`/`killall` a bare tool name.
- [C20] Heavy or long jobs run in MJS at a named committed revision in its own clone; follow the MJS skill and dispatch prompt.
- [C20a] A task parked only on MJS jobs frees its pane for the next unbound task in the same worktree; any worktree-local job holds
  it. Later commits land above the parked task's, and a tip lists every task it holds. Resume, report and review use each task's own
  commits and named tested revision (fixes listed); mergetests run on the combined tip (`docs/team.md`, "Parking on the final tests").
- [C20b] Farm first (user FARMFIRST-1211, 2026-12-11): before any home (`--home-only`) submit, ask whether a tweak could put the
  job on the farm; `tools/mjs/run.py` refuses a home run that matches no row of its disc table while a code-only snapshot
  resolves, and prints the `--code-portable` line to use; `--home-reason TEXT` only for a disc need the table misses
  (`docs/mjs.md`, "Farm-first check").
- [C21] Never target a farm host.
- [C21a] **MJS tooling contract** (retro 2026-12-13 #1, m7-mjscontract1): a brief that touches `tools/mjs/run.py` or `tools/mjs/portable_code*`
  runs `tests/test_mjs_contract.py` (fake MJS, tmp dirs) and adds a case there for each new shared-state path (state two preparation jobs can meet).
- [C35] **Whole suites through the split targets** (m7-homeshrink1): a whole `make pc-test`, `pc-test-quick` or `pc-san-test` runs as
  `make pc-test-mjs` / `pc-test-quick-mjs` / `pc-san-test-mjs` on a clean committed HEAD, started so the task parks:
  `servbot job launch --kind local --task ID --cwd "$PWD" -- make pc-test-quick-mjs` (from your worktree: without `--cwd` it runs in `~/MML1`), then `servbot park ID --job jN` ([C28]); never as a raw
  `run.py --home-only -- bash -c 'make ... pc-test ...'` job. Where the split route cannot run (no code-only snapshot, not the clean
  HEAD) the target falls back to one home job by itself and its `mjstest: route: home (...)` line says why: take that run as it is.
  Cite the job IDs and the last `mjstest SHA: ...` line (`docs/mjs.md`, "Phase 4 adapters").

**Rule conflicts stop that part** [C22]: when a rule cannot be met, leave that part uncommitted, do the rest, and ask it in the
report's summary (which rule, what blocks it, the choices); name the part as not done. That `QUESTION:` line (with your recommendation)
is the one question channel, for every question: never a dialog tool (`request_user_input_async`, `send_message_to_user_async`: 3 of 24 answered).

- [C34] **Evidence-only findings** (SESSLOG-Q2, user 2026-12-07 22:0x): a review finding that asks for no change to a tracked file
  but the report or `docs/claims.md` (a late or missing check record, a check not at the tip, a check run in the pane) is not a fix
  round. The check must still be green: `tools/evidenceonly.py REVIEW --submit TIP --record REPORT` (the orchestrator's dispatch) runs
  or records it in MJS; a red result opens a normal fix round. A restored-BASE line that devicelint flags [D22] after a review asked for
  the restore is a P2 lint carry, not a [C22] question (orchestrator 2026-12-07, subrec32fix1/subrec33fix1).
- [C30] Hard logs: write task logs as `docs/hard/hard-m7-<task>.md`; `docs/hard.md` and non-m7 logs stay in place.
  Hygiene rejects `docs/hard-m7-*.md` at the old location; fix with `git mv docs/hard-m7-NAME.md docs/hard/`.
- [C31] No demotions unless named (user 2026-11-26 "Baseline them"): demote a MATCHING or FAKEMATCH function (`#ifdef NON_MATCHING`,
  FUNCTIONAL or `INCLUDE_ASM`) only when your brief names it (`Demote:` line, `docs/lane-rules-functions.md`). A lint finding on a function
  you did not otherwise change is inherited: leave it, list it "inherited, not demoted", do not count it; the lints skip the baseline
  (`config/lint_baseline/`) by themselves ([P20]). A finding your own edit introduced still fails. No rename justifies a demotion.
- [C33] A lint or census takes its facts from a fixed table, a record file or a tool's own output; text it cannot parse prints as
  `unparsed`, never as a pass, a hold or a figure (retro 2026-12-03 #2).

**Finishing a task** [C23]: no final suite of your own: the orchestrator tests the lane tip (in MJS). Write the report with every check result
and `Tested: <full sha of HEAD> (make check, make pc-check; local test: lane tip, orchestrator)`; the claim row says `local test: lane tip
(orchestrator)`; end with `STATUS: DONE`, run `servbot done ID --report PATH`, reply one line and stop.
- [C24] A brief that says "this task runs its own final tests": report without `STATUS:`, submit them to MJS on the committed HEAD
  (`make pc-test-mjs`, or `tools/mjs/run.py`; no local fallback), then park on them as [C28] says; on RESUMED add the summary and
  `STATUS: DONE`.
- [C25] A `Tested:` line citing a farm run quotes its whole `pc-functest FARM: ...` line.
- [C26] `servbot job add --kind farm` takes the exact run folder the submit printed as its cwd.
- [C27] A task RESUMED from a farm test it started before [C23] follows its brief's resume note.
- [C28] **Park on every MJS job you wait on** (orchestrator 2026-12-09, m7-lanerules1: four in-pane waits in one day). Your own
  `make pc-san-test` runs in MJS on the committed HEAD (`make pc-san-test-mjs`, or `tools/mjs/run.py`; no local fallback), and so does
  every other job. In a Claude pane, EVERY MJS job whose result you wait for (tip gate, final gate, a commit gate you stop to collect,
  trial, objdump, debug job, suite) parks the task on its waiter: `servbot job launch --kind local --task ID -- python3
  /home/chris/mega_job_scheduler/contrib/skills/mjs/scripts/mjswake.py MJS_ID`, then `servbot park ID --job jN` with the returned job
  id, and end your turn. Submit the jobs you need together and batch them into as few parks as possible. Never a foreground
  `mjswake`/`mjs wait`, a `run_in_background` wait shell, or a `sleep`/`mjs ls` loop on an MJS job. A commit gate you keep working
  past ([C1]) is not a wait. Codex panes keep their present rule: their own `make pc-san-test` and a brief's final tests ([C24]) park as
  above, the launch run outside the sandbox; any other MJS job they wait on in the foreground until the sandbox launch fix lands. Servbot keeps the waiter's log at `<Servbot data dir>/jobs/jN/out.log` and its exit file at
  `<Servbot data dir>/jobs/jN/exit` (normally `~/.local/share/servbot/jobs/jN/`); the result is `mjs logs MJS_ID`.

**The report** [C29]: a summary of at most 5 lines first (landed, not landed, questions), then commits, figures and check results;
end with `STATUS: DONE` or `STATUS: BLOCKED` (reason on the line above); reply one line in the pane. More work found: say so in the report.
  Paste the mechanical parts from `.venv/bin/python tools/reportfill.py BASE --task ID --brief BRIEF` (range, commits, tier moves and
  progress, check lines, `Tested:`; `docs/commands.md`) and write only the prose.

**Moved sections** (old names that tools and older docs still cite): "Stale claims", "Naming tasks: preflight", "Advisory evidence" →
`docs/lane-rules-naming.md`; "FAKEMATCH", "Stored pad lanes", "Unwritten pad", "Big functions" → `docs/lane-rules-promotion.md`;
"Route rules: state identity", "Route searches" → `docs/lane-rules-route.md`.

### Sound experiments

- [C32] Rerun each sound experiment from a clean checkout with the documented local inputs and only committed, project-authored
  hooks and analysis tools. Record the exact command used for the rerun, including the reference it compares against. In the
  results row, identify the reference as hardware or emulator, cite any applicable timing ruling (for S20, the R-Q5 reference
  time scale of 2026-11-29), and give the recommended variant's measured residuals against that reference (retro 2026-11-29 #3).

## Reviewer rules

Read `CLAUDE.md` and `docs/legal.md` first, then the brief. The brief gives the review tree (a scratch tree), the range, and what to check.
- Report only actionable findings, most severe first. Each one has a `file:line`, the problem and a concrete fix.
- Each finding's heading carries its severity and a class: `1. **[P2] class=rule ...`. The class is one of `docs`, `lint`, `rule`, `code`, `process`. One class per finding. `lint`: the finding is a line that one of the required lints printed, reported as it stands; it takes precedence over every other class. Otherwise the first of these that fits: `rule` (work committed against a brief rule or a ruling of the user), `code` (a defect in the change, tools and tests included), `docs` (a doc, comment or report says something wrong), `process` (queueing, dispatch, waiting, handoff).
  `tools/flowreport.py` counts the tag; the daily retro (`docs/team.md`) acts on a class seen three times in seven days.
- The review file the brief names is your only write. End it with `VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`, then `REVIEW: DONE`.
- **Verdict (user 2026-11-24, amended user 2026-11-26).** Except for docs-only and evidence-only findings below, `VERDICT: CHANGES REQUESTED` only when a finding is P1, or P2 of class `code`, `rule`, `docs` or `process`. A review whose findings are all P3, or P2 of class `lint`, ends `VERDICT: APPROVE`: list those findings as usual, and the orchestrator carries them into the lane's next brief ("Also first").
- **Docs-only findings (user 2026-11-26).** A review whose findings are all of class `docs` ends `VERDICT: APPROVE`, with no fix round: the orchestrator carries the findings into the first commit of that lane's next task and tracks them in `.team/orch/carried-findings.md`. A figure or statement that changes a verdict (a tier, a test result, a claim), and anything of class `code` or `rule`, is not docs-only. No Codex review is used for a docs-only fix; the orchestrator checks it with the lints and says so at the merge (see `docs/team.md`, "Reviewer brief").
- **Docs-only commits (RETRO-Q1, user 2026-12-04).** No finding for a docs-only commit ([C1]) without its own `make check` when the next
  code commit and the tip are green. A commit that touches a make-check input still needs its own green run: a missing one is a finding.
- **Evidence-only findings (SESSLOG-Q2, user 2026-12-07 22:0x; [C34]).** A finding that asks for no change to a tracked file but the
  report or `docs/claims.md` never makes CHANGES: write it with `evidence-only` after its class and the exact check to run; the
  orchestrator's `tools/evidenceonly.py` runs or records that check in MJS, and only a red result opens a fix round. The daily retro
  keeps counting these findings. A late submission of a check green at its own SHA is a disclosed deviation ([C1]), never a squash.
- **Severity and class of recurring issues** (from 571 findings of 12-02 to 12-07, `.team/orch/sesslog-2026-12-07/`). Use the row; a
  case the table does not name follows the verdict rule above.

  | Issue | Severity, class | Verdict |
  |---|---|---|
  | Per-commit check submitted late, green at its own SHA ([H6], [C1]) | P3 lint, evidence-only | APPROVE |
  | Check red at its own SHA, repaired later and disclosed (SR7-Q1) | P3 lint (orchestrator squashes) | APPROVE |
  | Red result of a required check, or a red run not disclosed | P2 rule (P2 code if the change is wrong) | CHANGES |
  | Check record missing or not at the tip (`make check`, mergetests-range [H7], [T1]), not red | P3 lint, evidence-only | APPROVE |
  | Check run in the pane outside the SESSLOG-Q1 list, result disclosed ([H10]) | P3 rule, evidence-only | APPROVE |
  | Claim row misses a file the task touched ([X1]); a line for another task's commit is no finding | P3 lint, evidence-only | APPROVE |
  | Report wording or a stale report line | P3 docs, evidence-only | APPROVE |
  | Restored-BASE text flagged by devicelint [D22] after a review asked for the restore | P2 lint, carried | APPROVE |
  | Lint line inherited from BASE or already acknowledged ([C31]) | no finding | - |
  | New lint line from the change itself (extentlint, xdeclcheck, devicelint) | P2 lint, carried | APPROVE |
  | Doc or comment statement wrong in a tracked document | P3 docs, carried | APPROVE |
  | Defect in `tools/` or `tests/` | P2 code | CHANGES |
  | Refused or undeclared promotion device; field typing without evidence or on a protected site ([M33]) | P2 rule | CHANGES |
  | Required brief item left unfinished | P2 rule | CHANGES |
- Never edit other files, commit, or run destructive commands.

**Lean reviews.** A review is a reading of the diff plus the lints.
- No PC test suites, no builds of your own. The brief's verdict line covers `make check`, hygiene and `pc-check`, and the orchestrator's formlint
  result where given: cite them and do not rerun them.
- For a finding that needs evidence, run that one test (`build/pc/pc_functest --only NAME`) and nothing more.
- In the review tree you may run `make expected` and `make pc` for one probe. No source mutants: say what one would show.
- **Range lints, collected** (m7-revlintbatch1, RETRO1216-Q1 (a), user 2026-12-16; at the coder's `servbot done` since m7-retrotool34, retro
  2026-12-18 #3): on its first pass after the coder's `servbot done` (else at dispatch) Servbot runs the batch below over the report's
  review range (a fix round: its own range) as ONE MJS job and collects it into `<Servbot data dir>/reviewlint/<review>.rangelint.txt`
  (normally `~/.local/share/servbot/reviewlint/`; your prompt and brief name it). Read that file: per lint its exit code, verdict and
  last lines (PENDING with the job id while the job runs: wait once with the ONE `mjswake.py --out /dev/null` waiter your prompt names — `review_rangelint_wait` / `review_lint_wait` in `config/servbot.yaml`; `--out /dev/null` avoids the read-only `~/.cache/mjswake` in the Codex reviewer sandbox, leaves no file behind, and keeps the wait's exit status: 0 done, 1 failed/lost/unknown; coders' own waits keep the default path — never a polling loop;
  no job id, or still PENDING after the waiter: an `MJS GAP:` for the batch, and you run the lints). Run a lint yourself only
  when the file shows an `MJS GAP:` line for it or for the whole batch; that run is then your evidence as before. The batch is the range lints of the next two bullets (extentlint, xdeclcheck,
  devicelint, tablecheck, `git diff --check`, routelint) and mergeloss (m7-mergeguard20a); the report lint keeps its own job.
- Lints: `.venv/bin/python tools/extentlint.py --range BASE HEAD`, `tools/xdeclcheck.py --base BASE --head HEAD`, `tools/devicelint.py --range BASE HEAD` and `git diff --check` over the range, plus `tools/tablecheck.py --range BASE HEAD`. A new `LINT`, `XDECL` or devicelint `[Dn ...]` line is a finding; xdeclcheck lines labeled `inherited` retain their BASE declaration shapes through namepreflight's rename mapping and do not fail ([C31]/[P20]).
- Route and report lints (2026-11-15): `.venv/bin/python tools/routelint.py --range BASE HEAD` (MJS) and `.venv/bin/python tools/reportlint.py
  REPORT --brief BRIEF --tree TREE` (the coder's tree; in the pane, [C1a]); when your prompt names a report-lint job the dispatcher
  submitted, read that job's result (`mjs logs ID | tail -60`) instead; where `mjs logs` fails in your sandbox (`Bad owner or permissions on /etc/ssh/...`), `.venv/bin/python tools/mjslog.py ID --tail 60` reads the same log from the share. Each line they print is a finding as it stands; do not spend reading on what they check (forge disclosure in press
  headers, a route's end check, presses past the frames, the tested revision, release evidence's recorded revision, checks without a
  result line). A `[D1]` line is a prompt: judge it against the brief.
- **Fix-round report lint.** Run `tools/reportlint.py REPORT --brief BRIEF` (pane, [C1a]) only on the fix round's report, with the fix round's brief.
  The earlier report's review range, `Tested:` SHA and summary describe its own tip and are outside the fix-round findings.
  If a factual error in the earlier report still matters, record the correction in the fix report.
- MATCHING forms are judged by the rulings in `/home/chris/MML1/docs/lane-rules-promotion.md` (renames: `docs/lane-rules-naming.md`;
  routes: `docs/lane-rules-route.md`; index `docs/lane-rules-functions.md`).
- A FAKEMATCH (user 2026-11-16, `docs/lane-rules-promotion.md` [P1]-[P8]): check that the marker names the real device, that its class is on the allowed list (no
  excluded UB form anywhere in the body), that the body is the FUNCTIONAL one unchanged, and that the functest is kept
  (`tools/fakematch.py --check --range BASE`). A wrong or missing class is a finding. A `ps1-split` marker (user 2026-11-19): the
  split macro is registered in the record's header or `include/ps1ops.h`, its PS1 branch is the exact access (or the left-out
  store), its PC branch defined field accesses (or the functest's value), and no hand cast or unset local is left in the body.
  A range that promotes or changes game functions: read that file first. Any other range: skip it.
- **The time box is a note (user 2026-11-17, speedup item 7).** A coder who closes a few minutes inside the brief's time box is recorded in
  the review (one line), not a finding by itself and never the reason for CHANGES REQUESTED. A required item left unfinished still is a
  finding. The state-identity rule ([R3], `docs/lane-rules-route.md`) binds reviews too: life, the save pass and `rand_calls` alone are not a finding.
- `nice -n 19`, at most 4 jobs, output through `| tail`. Reply in the pane with the review path and one line.
