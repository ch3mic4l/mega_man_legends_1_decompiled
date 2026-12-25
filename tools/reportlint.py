#!/usr/bin/env python3
"""Report lint: what reviews kept finding by reading in a coder's report, checked against the tree and the brief instead.

  .venv/bin/python tools/reportlint.py REPORT [--brief BRIEF] [--tree DIR] [--rev SHA]
  .venv/bin/python tools/reportlint.py --brief BRIEF
  .venv/bin/python tools/reportlint.py --review-packet BRIEF REPORT [--tree DIR] [--review-rev REV]
  .venv/bin/python tools/reportlint.py REPORT --brief BRIEF --pre-review [--tree DIR]

--pre-review (m7-prereview1, Servbot's `pre_review` check before a review is dispatched): the same lint, but a finding counts only when the
report does not account for it. The report accounts for findings one by one (m7-prereview1fix), as the coder rules ask ("settle each line it
prints, or say in the report why it is wrong"): a line of its own per finding, `- reportlint ack [D1] `<words of its message>`: <why it is
wrong>`, whose tag is the finding's rule, whose quoted subject (backticks or double quotes, at least 8 characters) is a part of that
finding's message, and whose rationale has at least 3 words. Each ack line covers at most one finding, so a second finding of the same rule
needs its own; a raw pasted `reportlint: [D1] ...` diagnostic, or a tag named on the `- reportlint:` result line, acknowledges nothing. It
prints the findings not accounted for, any malformed or unmatched ack line, and one summary line `reportlint: pre-review: N not accounted
for (M accounted)`; exit 0 when N is 0, 1 otherwise, 2 usage.

--rev SHA pins revision checks and committed evidence (including T1/T2/U1/F1) to an explicit commit; by default use an ancestor tip named by the report, otherwise HEAD.

REPORT is the task's report (`.team/<task>-report.md`); the tree is the worktree it lies in unless --tree names one. One line per
finding, `reportlint: [RULE] REPORT:LINE: what and the fix`, then one `reportlint: how to clear [RULE]: ...` line per
code present (HOW_TO_CLEAR: U1, S1, T1, C1, O4, E1, H1, X1 first, m7-slpre1; then every other code, m7-slpre1fix1), then a summary; exit 0 clean, 1 findings, 2 usage.

  [S1] status line      The last line is exactly `STATUS: DONE` or `STATUS: BLOCKED`.
  [T1] tested revision  A line `Tested: <sha> (...)` whose sha is the tree's HEAD. A sha that is an ancestor of HEAD gets the commits made
                        after it listed: what was tested is not what is handed in.
                        Later tasks excused ([T1-info], no [T1]/[T2]; later_task_moves): every first-parent commit after the
                        sha is a Step 0 master merge, names another task id, lies in the sha review range of another task's
                        report of the same lane (`Worktree: PATH, branch NAME` first line; the report's folder, <tree>/.team or
                        the main worktree's .team) or, for a draft (or a task with a brief there and no report yet),
                        follows the commit adding its docs/claims.md row (lane cell = the branch); a commit before such a scope that touches no path the own claim row names counts too.
                        A commit naming the own task, or a docs/claims.md line naming it, is never excused (m7-prelint1).
                        When excused, [U1] and the other tip checks judge the report's own tip, not HEAD.
  [R1] release evidence Every `.../release-check/<run>/results.json` the report cites must exist, record the tested revision as its
                        `revision`, list no uncommitted files (`dirty`, written by tools/pc/release_check.py since 2026-11-15) and hold
                        the count the report claims beside "release check". The file must have release_check.py's shape: a JSON
                        object, a `revision` sha, a nonempty `results` list of objects; an empty run, JSON `null` or another shape
                        is a named finding, never a pass or a crash (m7-retrolint4fix2 review, finding 1). A report that claims a release check and cites no
                        results.json is a finding too. (Ten reviews in five days: segroute28, 50, 59, 88, 90; pcplay38, 43, 46, 49, 58.)
  [C1] checks named     With --brief: every command in backticks on the brief's `Checks:` and `Also:` lines appears in the report
                        (segroute7, segroute82 and rul111b reviews: a required check with no result line).
  [D1] done or not      `STATUS: DONE` while the summary says something was not done, reached, cleared, won or attempted: inside the
                        time box, more work; after it, the item named as not done with its best result and lever (BLOCKED, which
                        fails the task and dispatches no review, only when the task cannot go on). With --brief and
                        start/end times in the report, it says how much of the brief's time box was used. This one is a prompt to look,
                        not a proof (pcplay13, 14, 44, 50, 51, 52, 62; segroute50, 54, 58, 59 reviews).

  [T2] review range tip  The report's review range (`BASE..TIP` on its first line that says "review range", as tools/routelint.py
                        [R1] reads it) must end at the tree's HEAD, the revision handed in (pcplay68 review: lints and evidence of
                        an earlier revision than the tip under review). Later tasks' commits after it are excused as for [T1].
  [V1] evidence         Each `Evidence: PATH [passes A-B]: CLAIM ...` line (tools/evidence.py: life, hits, loadout, counts against a
                        retained probe log) in the report, and in every doc and press file the review range changed, read as
                        committed at HEAD, must agree with the log it names (segroute102 review: "phase 1's only hit" where the log
                        has two; segroute100: attack 5 declared, the fight log holds attack 3). Prose is not read.

  [N1] totals            A total next to a table is what the table's rows sum to (tools/tablesum.py: a bold `all`/`total` row, a total
                        line beside a table, `rows (5, 7, 8) ... N functions, M B` against a `#` table, and a summary count against
                        the function inventory under a heading with those words), in the report and in every doc the review range
                        changed (m7-bytepair1 r1: rollups that no longer summed; m7-retry33a r1: 20 / 11 / 10 against tables of 19 / 12 / 9).

  [Z8] evidence rows    RUN/PASS cite an ended job followed by double-quoted log text (12+ characters, entry and exit
                        for situations), or in a contract matrix a file.py::test_name or picture. PASS needs done/0.
                        RUN must disclose failure. READ cites file:line at Tested. Reasoned NOT RUN, unrecognised rows,
                        unavailable records/logs and missing clients are unchecked. Unknown IDs are findings.
                        Findings block unless another row is proven or a missing client prevents verification.

  [Y1] range field      --pre-review only (m7-retrotool33; retro 2026-12-17 #2): a report that lists commits (a list item or
                        table row that starts with a commit sha, or any sha line under a heading with the word `commit`;
                        letter-only and digit-only abbreviations count there: listed_commits) holds a
                        `Review range: BASE..TIP` field. A `Range:` line or a range named only in prose does not count: the
                        reviewer's range lints and the dispatcher's range-lint batch read the field (zerodiff1, dispatchresend1,
                        fieldtool1, closerows3: reports with commits and no field). An invalid field is [M1]'s finding, not this one.

  [M1] rename evidence  When the review range's own commits (first parent, no merges) hold a `[sym]` commit, the report pastes
                        tools/namepreflight.py's result over that range: its `## namepreflight BASE..TIP` heading (naming the
                        review range's ends), its table (or "No renames in the range.") and its last line `namepreflight: OK ...`
                        or `namepreflight: UNRELEASED ...`, plus a skipped-file owner list (namepreflight --skipped's "Skipped files"
                        section, or a line `Skipped files: none`). Each part is checked inside that block (up to the next `## `
                        heading), not anywhere in the report: table rows with their cells, skipped entries, the complete last line
                        with its counts, and a rename count that agrees with the table (m7-orchtool1fix). Then the paste is checked
                        against namepreflight's own run over the range (pasted `master`/`lane`, else master and the branch): the
                        same last line, every UNRELEASED row pasted (or its file in the skipped list), no row the run does not print;
                        a run that cannot be done is a finding (m7-orchtool1fix2). Five of seven CHANGES verdicts on 2026-11-21/22 (stgname6fix,
                        stgname8fix, stgsingle14, fnname5, stgpair3) were renames across an open claim or a report without its
                        preflight (m7-orchtool1). A range that holds no commit (`TIP..TIP`, a BASE past TIP) is a finding too
                        (m7-harden7, retro 2026-11-23 #2), like a blank, `HEAD` or one-revision `Review range:` field.
                        A pasted skipped entry for a file the range does not change is a finding unless the report's skipped
                        rows account for it by address: a deferral line covering the file names a function address (a row
                        skipped for a stated reason, live claim, lint or body difference, is not a deferred rename; lane1
                        stgapply35 had 11 such false findings; m7-extfam3)

  [E1-E4] naming       With --brief whose checks name tools/namepreflight.py (m7-harden7, retro 2026-11-23 #1): [E1] the report
          evidence     retains the `namepreflight --evidence` output (heading, per-file table, last line), pasted or attached as a
                        named `.team/` file, over the review range; [E2] a `lane refs` line names the lane refs by branch and sha;
                        [E3] formlint, devicelint, extentlint and claimslint each have their own result line; [E4] a stated
                        `fakematch` finding count equals the retained output's (its summary line, else its finding lines).
                        Advisory: claim authorization stays ruling 23 (namepreflight is advisory, ruling 22).

  [K1-K3] retained runs  For every `.team/` output the report names (tools/checksummary.py reads its record header, or an older
          (m7-retrotool2)  plain output): [K1] a lane-refs passage holds one retained run's shas (and the recorded refs of the output
                        it names); [K2] counts stated for BASE and tip are not the other run's; [K3] a stated count or exit status
                        agrees with the output on the same sentence (retro 2026-11-24 #2: stmatch2, harden7fix, stgapply41 reviews); one sentence naming
                        several outputs binds each `exit N` to the output named last before it (`both`/`all`/`each`: to every one).
  [K4] exits on their own  With --brief: every retained run of a required check that exited non-zero (or failed closed) has
          (m7-retrotool4)  its result stated on a line naming its file or tool: an exit status, a failure word, or a count > 0.
  [U1] unsupported PASS  A PASS claim (pass, green, clean, OK, 0 findings, byte-identical, ...) in the report, or in a docs/*.md line
                        the range added that names the task, for a check whose retained run of the tip (or of BASE, when the
                        claim says BASE) is non-zero, failed closed, or, for a check the brief requires, missing. A claim it
                        cannot check (no recorded runs, a check the brief does not require) is printed as unchecked.
                        An MJS job's record (`tools/checksummary.py record --mjs-job ID`, the same record header with `mjs job`
                        and `mjs state`) counts like a `run` record; one with no finished result, one in state `failed` (any exit
                        code, 0 included; m7-checksumjob1fix1), or at a revision the tip does not contain, is no pass
                        (m7-checksumjob1 r1).
  [U2] chronology       "A before/then/precedes/followed by/after/first B" about commits named by sha: checked by ancestry, else
                        commit date; a strong order claim it cannot tie to two commits is printed as unchecked.
  [F1] final-tip farm   With a brief that requires a farm check: a passing, non-dirty farm run of the tip (or of a commit with
                        the tip's tree), retained or quoted on the `Tested:` line. Brief-authorized lane-tip delegation is accepted.
                        An explicit waiver in the brief drops that farm item; a report alone cannot waive it, whatever the range changes.
                        Unchecked notes print as `reportlint: unchecked [RULE] ...` after the findings; they are never a pass
                        and never counted (retro 2026-11-25 #3).

  [G1] range merges     (m7-retrotool7 r1, retro 2026-11-26 #1) Every merge on the review range's first-parent chain is a Step 0
                        master merge: its merged parent is on master's first-parent history (a subject never suffices). Another
                        lane's branch, an own-task side branch or a forged `Merge branch 'master'` is a finding unless the task's
                        own brief has an exact, unfenced line `Authorized merge: <sha> (<reason>)` (one per merge). SHA must be
                        a full or unambiguous short commit SHA identifying the merged parent; branch names are not accepted
                        because their tips move. The report cannot authorize itself; acceptance notes name the brief line.
  [G2] rename-out       A rename in the range out of `config/`, `docs/claims.md` or the functest list (`src/pc/functest/`) without
                        the matching table update: docs/claims.md always; a config file whose old path (or quoted file name on a
                        line naming config) a tracked file outside docs/ still names at the tip; a fixture the registry still lists.
  [X1] claim coverage   (m7-retrotool16 r1, retro 2026-12-02 #1) Every path each own first-parent commit of the review range changes is
                        in the task's own docs/claims.md row as it stood at that commit's parent, in a live state (`tools/claimslint.py
                        --range BASE..TIP --task ID`: exact path, `dir/` prefix, glob or `a` to `b` span; docs/claims.md itself always
                        allowed; master merges skipped). An edit after the release commit, a path never claimed and a path claimed only
                        later are findings. A commit whose subject names another task id and not the own one is left out (C20a; info);
                        a bare name after the tag (`[docs] x: ...`) is task m7-x when docs/claims.md at its parent has a row of m7-x.
                        Interleaved tasks (m7-retrotool29): another task's commit (or a docs/claims.md-only commit changing only its
                        rows) that touches only paths its LIVE row claims is `other task (<name>)` (info); one naming a second m7-
                        task, or touching a path the own LIVE row claims, is a finding (`ambiguous attribution: ...`, fail closed).
                        A brief that says "no claim rows" (an instruction: `NO master merge, no claim rows`, `No claim row (...)`; not
                        quoted) waives the own edits of commits with no row of the task at their parent (info; m7-postsweep1).
  [X2] carried failures (m7-retrotool16 r1; fixed fields since m7-retrotool19, retro 2026-12-03 #2) A pytest or mergetests run
                        with failures at the tip needs a BASE run of the same files, and may not fail more there than at BASE (a
                        tip-only failure is the range's regression, fixed in the range, not carried). Runs are read from two
                        forms only, one run a line: a pasted `tools/checksummary.py summary` line, or
                        `pytest tests/test_a.py at BASE: 1 failed, 20 passed` (`at tip` or the sha likewise, before the colon or
                        after the counts). A sha must be the review range's BASE or tip. Any other line stating a test failure or a
                        BASE count, and a run at any other revision, is an `unparsed: <line>` note.
  [X4] subrec evidence  When brief Checks name subreclint.py, quote its exact summary, diagnostics, range and tip MJS ID in Checks;
                        retain the job record and dispose every finding by file:line (see HOW_TO_CLEAR).
  [X3] protected lines  (m7-retrotool23 r1, retro 2026-12-06 #3) With --brief whose `Checks:`/`Also:` lines name `tools/protectlint.py`:
                        every protected `src/**` line the review range's own commits change is a finding (codegen-warned lines
                        and frozen symbols, `config/protectlint.txt`); the brief's `Protect-allow: NAME[, NAME...]` lines unfreeze
                        those patterns. Changes a merge commit carries are info. An error is a note, not a pass.
  [A1] exact file set   With --brief: an `Exact files:` / `Files (exact):` / `Acceptance files:` / `Touch only these files:` line
                        lists what the range's own commits may change (paths, `dir/`, globs; docs/claims.md always); others are a
                        finding. An exact line it cannot parse, and a plain `Files:` list the range goes past, are unchecked notes.
  [K5] lane-ref snapshot A lane-refs passage naming no output gives the final tip's run's refs: refs only an earlier run recorded
                        are a finding (unless marked as the earlier run's); refs given as every record's must agree with each tip run.
  [O1-O9] obligations   (m7-retrotool9 r1, retro 2026-11-27 #2) The report's obligation table (a table under a heading with
                        "obligation", or whose first header cell says it) and its `## Carried` lines, against the brief (read paragraph
                        by paragraph without its `## Why` / `## The ruling` sections and the standing Obligation-table, No-demotions and
                        No-token-spending paragraphs) and the tree: [O1] the brief asks for the table and the report has none, or a
                        row's result is empty / pending / "triage"; [O2] each baseline census the brief asks for (`baseline census`,
                        `census of`, `run a census`, `baseline` with every/each/all findings) has a row per lint it names (the lint and
                        a measured word: census, baseline, measured, inherited, count, ...); [O3] each carried repair of the brief's
                        `Also first` line (split at `(1)`, `(2)`) has a row or Carried line naming what tells it apart (the cited
                        task, a file path, or `Item N` for a numbered item); [O4] a brief requiring naming rows / a naming pass gets a
                        naming row; [O5] (same briefs) each non-default name the range's commits add to config/symbols*.txt has a row
                        in docs/naming/ at the tip; [O6] each `## Do` item specifying an experiment (experiment, reference
                        run/trace/comparison, A/B, bisection, stage-by-stage comparison, probe run) has a row (`item N`/`Do N`/`#N`,
                        the experiment's noun, or half its bold label's words), and none closes a substitute run as PASS; [O7] a
                        tier the range lowers that no `Demote` line names (tools/demotecheck.py measure/judge/demote_names; without a
                        brief, a note); [O8] a row naming one measured function (and its unit when the row gives one) whose result
                        states another tier than the tip's; [O9] a FAKEMATCH marker the range adds citing a function in a unit or
                        file where it is not defined (or nowhere). The release-recipe checks [L1]/[L2] were taken out in
                        m7-retrotool9fix r4; their spec for a new design is docs/recipelint-spec.md. Not parsed: an obligation said
                        only in other words, and whether a row's evidence proves its result (the reviewer reads that); a carried
                        item naming no task or file is an unchecked note.
  [O10-O12] row evidence A final farm row cites its own clean tested revision (or an explained descendant); a carried repair
                        cites evidence for each named path or symbol; a production experiment quotes its own command and result.
  Class 1 (cited exits/PASS): a run whose exit is 0 but whose result line reports FAIL / NO VERDICT / CONFLICT / `N failed`, or
                        a finding count above 0, backs no PASS ([U1]) and no `exit 0` ([K3] on the output's line, else [K4]); so does
                        an exit-0 record that failed closed (an MJS job in state `failed`; m7-checksumjob1fix1).

  [L1-L2] recipes       For recipe-requesting briefs, import recipelint checks and retain its unchecked notes as notes.

  [P1-P5] retry pool    Reconcile IDs and exclusions, require measured evidence or an explicit pending reason and check subtotals
                        against expected function symbol sizes for briefs with `Retry evidence: required` (tools/retrypool.py).
  [B1-B2] brief only    Check the pool's syntax, known exclusion codes and evidence requirement.
  [H7-H10] tip gates   (m7-retrotool22 r1) [H7] a range changing config/ or tests/ needs a finished `make mergetests-range` run
                        of the tip (retro 2026-12-06 #1, [C7]; failures: [X2]; a pytest of single files never stands in); [H8] a range changing a
                        make-check input (reportaudit.covered) needs a passing `make check` of the tip (its SHA or tree; no earlier SHA,
                        not even before the claim release: STRICT, 2026-12-07; 12-06 #2);
                        [H9] a `Gap:` / `no per-commit job` note on a make-check row, or a cited check piped without pipefail
                        set before it (12-05 #2 b/c); [H10] a check row run "in the pane", "locally" or "direct" with no `MJS GAP` line
                        naming it (12-05 #3; not the pane exceptions reportlint, claimslint --add/--release: SESSLOG-Q1).
                        Document-only ranges (RETRO-Q1) need neither H7 nor H8. [H8] and [H9] accept no ack.
  [H11-H12] red or     (m7-retrotool32 r1, retro 2026-12-15 #3) With --brief, not for a BLOCKED report: [H11] a required check
          carried work  (checksummary.brief_required, without reportlint) whose cited MJS job (a report line naming the check and
                        a job ID) ended FAIL, INCONCLUSIVE or timed out, or is still queued/running, or whose retained run of the
                        tip failed, failed closed or has no finished result, while no run of it passed at the tip, is an error,
                        never a carried row; no ack accepted. [H12] a line marking a `## Do` step (`Do N`, `Step N`, `item N`) or
                        a required check carried / NOT THIS TASK / out of scope / deferred is a finding. Waivers kept, each a
                        ruling: a ruling cited on the line (an id like TC6-Q1 or SR7-Q1, `orchestrator|user YYYY-MM-DD`),
                        RETRO-Q1 (no make check for a documents-only range, no mergetests-range without config/ or tests/;
                        [C7]) and a brief's explicit farm waiver ([F1]). Words in backticks are quotations, not marks.
  [C7a] gate rulings    (m7-gatesteps20a) a retained record of a step that passed inside a tip gate red only by claimslint,
                        branchclash or mergeloss (its `# gate red steps:`; tools/checksummary.py gate_red_steps) is a pass for
                        [U1], [H7], [H8] and [H11] when the job ran at exactly the reviewed tip and the report quotes the ruling
                        for each red step of that job on a line of its own: `Gate ruling: MJS JOB step STEP: orchestrator
                        YYYY-MM-DD HH:MM, "the words of the ruling"`. No such line: nothing changes, and the finding names
                        the red step and the form. Any other red step is never accepted. docs/commands/reports.md, [C7a] row.
  [H13] tip gate FAIL   (m7-retrotool34 r1, retro 2026-12-18 #2; m7-h13docs20a) --pre-review only, not for a BLOCKED report: every FAIL step
                        (`gate: CHECK: FAIL`) in the log of the tip gate the report cites for the tip (MJS IDs on a line saying
                        `tip gate` / `final gate` / `--kind tip|final`; `mjs logs ID`; a job at another revision is skipped, a step
                        a later cited tip job passed counts as passed) is a finding unless a line naming the step cites a ruling
                        ([H12] form); no ack. Satisfied without a gate (emitting a `[H13-info]` note citing CLAUDE.md golden rule 3 /
                        RETRO-Q1) when no commit in `BASE..TIP` touches a path `reportaudit.covered()` accepts (any covered path in
                        any commit, even one reverted later, still needs a gate). GAP findings: an unreadable or unparsed log (no
                        revision, no step or total line), a report with a `Review range:` field that cannot be read or cites no tip
                        gate, cited tip gates none of which ran at the tip.
  [Q1-Q4] review packet Check the packet files, task names and Tested commit before running report lint at that revision.

Tests: tests/test_reportlint.py. The coder runs it last, before the STATUS line stays; reviewers take its output as findings.

The first output line says: "advisory: no finding is not proof; the reviewer and the gate decide".
"""
from branches import integration_branch
import argparse
import contextlib
import copy
import io
import itertools
import json
import os
import re
import shutil
import shlex
import subprocess
import sys
from collections import Counter
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import checksummary  # noqa: E402
import rowproof  # noqa: E402
import claimslint  # noqa: E402
import pathroot  # noqa: E402
from lint_accepted import SKIPPED_NOTE_RE  # noqa: E402
import evidence  # noqa: E402
import commitgate  # noqa: E402
import gitrec  # noqa: E402
import namepreflight  # noqa: E402
import protectlint  # noqa: E402
import recipelint  # noqa: E402
import retrypool  # noqa: E402
import reportaudit  # noqa: E402
from rangebase import comparison_base  # noqa: E402
import reporttime  # noqa: E402
import tablesum  # noqa: E402
from routelint import report_range  # noqa: E402

ADVISORY = "advisory: no finding is not proof; the reviewer and the gate decide"     # the first output line (m7-retrolint4fix3 brief)

STATUS_RE = re.compile(r"^STATUS: (DONE|BLOCKED)$")
TESTED_RE = re.compile(r"^Tested:\s*`?([0-9a-f]{7,40})`?\b")
RESULTS_RE = re.compile(r"([\w./~-]*release-check/[\w.-]+)(?:/results\.json)?")
COUNT_RE = re.compile(r"release[- ]check[^\n]{0,60}?\b(\d+)/(\d+)\b", re.I)
# m7-reportcarry1: a step replaced by another one, when the same line says what superseded it; the rest of the line is still read
AS_WRITTEN_RE = re.compile(r"\bnot done as written\b(?=.*\b(?:superseded|replaced)\b)", re.I)
UNDONE_RE = re.compile(r"\b(?:not|never|nothing) (?:\w+ ){0,2}?(?:done|reached|cleared|won|attempted|achieved|earned|destroyed|finished|completed|played)\b"
                       r"|\bunfinished\b|\bno attempt\b|\bnot attempted\b|\bnothing new\b", re.I)
TIME_RE = re.compile(r"\b([01]?\d|2[0-3]):([0-5]\d)\b")
RANGE_IN_RE = re.compile(r"[0-9A-Za-z_./^~-]+\.\.[0-9A-Za-z_./^~-]+")
BOX_RE = re.compile(r"\*\*Time box:\*\*\s*(\d+(?:\.\d+)?)\s*h", re.I)
TASK_RE = re.compile(r"\bm7-[A-Za-z0-9]+(?:-[A-Za-z0-9]+)*\b")
# The commit-attribution patterns live in claimslint (m7-gateclaims1: the tip gate's `claimslint --range` shares [X1]'s attribution)
TASK_ATTEMPT_RE = claimslint.TASK_ATTEMPT_RE
SUBJECT_TASK_RE = claimslint.SUBJECT_TASK_RE
BARE_SUBJECT_TASK_RE = claimslint.BARE_SUBJECT_TASK_RE
ATTEMPT_SUFFIX_RE = re.compile(r"-r\d+(?:fix\d*)?$")
NP_HEAD_RE = re.compile(r"^\W*## namepreflight (\S+)\.\.(\S+)")
NP_TABLE_HEAD = ("file", "rename", "claim row", "lane/task", "disposition")
NP_NONE_RE = re.compile(r"^\W*No renames in the range\.\s*$")
NP_RESULT_RE = re.compile(r"^\W*namepreflight: (?:OK \((\d+) rename\(s\) in \d+ file\(s\)\)"
                          r"|UNRELEASED (\d+) claim row\(s\) over renamed files \(\d+ file\(s\); \d+ of them reverted\))\W*$")
NP_LIKE_RE = re.compile(r"namepreflight\s*:", re.I)        # any result-like line (m7-orchtool1fix3)
NP_SKIPPED_HEAD_RE = re.compile(r"^\W*Skipped files \(from the report's deferrals\):\s*$")
NP_SKIPPED_NONE_RE = re.compile(r"^\W*skipped[- ]files?(?: owners?)?(?: list)?\W*:?\W*none\W*$", re.I)
NP_SKIPPED_ENTRY_RE = re.compile(r"^\s*- (?:none named|`[^`]+`: \S.*)\s*$")
NP_META_RE = re.compile(r"\(lane ([^,\s]+), master ([^)\s]+)\)")
NP_CORE_RE = re.compile(r"namepreflight: (?:OK \(\d+ rename\(s\) in \d+ file\(s\)\)"
                        r"|UNRELEASED \d+ claim row\(s\) over renamed files \(\d+ file\(s\); \d+ of them reverted\))")
NP_SKIPPED_FILE_RE = re.compile(r"^\s*- `([^`]+)`: \S")
RANGE_FULL_RE = re.compile(r"[0-9A-Za-z_./^~-]+\.\.[0-9A-Za-z_./^~-]+")
NP_OWNERLESS_RE = re.compile(r"^\s*- `[^`]+`: no open claim on ")   # namepreflight's entry for a file nobody claims
# m7-extfam3: a function address in a skipped row (`8010374C`, `0x8010374C`, `func_8010374C`), never a file name's own digits
NP_ROW_ADDR_RE = re.compile(r"(?<![0-9A-Fa-f])(?:0x)?8[0-9A-Fa-f]{7}(?![0-9A-Fa-f])")
NP_FILE_TOKEN_RE = re.compile(r"[\w./-]*\.(?:c|h|s|txt|md|py)\b")
REVIEW_RANGE_DECL_RE = re.compile(r"review range\b\s*(?:is\b|[:=])?\s*[*_]*(`[^`\n]*`|[^\s*_`]*\.\.[^\s*_`]*)?", re.I)
REVIEW_RANGE_FIELD_RE = re.compile(r"^\W*review range\s*[*_]*\s*[:=]\s*(.*)$", re.I)   # `Review range: VALUE` (a field)


def np_cells(line):
    """The cells of a pasted namepreflight table row (`\\|` is not a border), or None when LINE is not a row."""
    s = line.strip()
    if not (s.startswith("|") and s.endswith("|") and len(s) > 1):
        return None
    return [c.strip() for c in re.split(r"(?<!\\)\|", s[1:-1])]


def np_parse(block):
    """The parts of one pasted namepreflight result, read once (m7-orchtool1fix3, review P2 #1-#2): every result-like line (any
    `namepreflight:`), the body before the first one, the table rows (cells) under the table heading, the "No renames" line, and
    the entries of the "Skipped files" section only (a bullet anywhere else is no entry)."""
    likes = [i for i, x in enumerate(block) if NP_LIKE_RE.search(x)]
    end = likes[0] if likes else None
    body = block if end is None else block[:end]
    p = {"likes": likes, "end": end, "body": body, "table_head": False, "dash_ok": True, "rows": [], "bad_rows": [],
         "none_line": False, "skipped": False, "entries": []}
    for i, x in enumerate(body):
        cells = np_cells(x)
        if cells is not None and tuple(cells) == NP_TABLE_HEAD:
            p["table_head"] = True
            p["dash_ok"] = i + 1 < len(body) and re.fullmatch(r"\|(?:-+\|){5}", body[i + 1].strip()) is not None
            for y in body[i + 2:]:
                c = np_cells(y)
                if c is None:
                    break
                if len(c) != 5 or not all(c[k] for k in (0, 1, 2, 4)):
                    p["bad_rows"].append(y)
                else:
                    p["rows"].append(c)
            break
        if NP_NONE_RE.match(x):
            p["none_line"] = True
    for i, x in enumerate(body):
        if NP_SKIPPED_NONE_RE.match(x):
            p["skipped"] = True
        elif NP_SKIPPED_HEAD_RE.match(x):
            entries = []
            for y in body[i + 1:]:
                if not y.strip():
                    if entries:
                        break
                    continue
                if not NP_SKIPPED_ENTRY_RE.match(y):
                    break
                entries.append(y.strip())
            if entries:
                p["skipped"] = True
                p["entries"] += entries
            else:
                p["skipped"] = None
    return p


def np_block(block):
    """[M1] problems inside one pasted namepreflight result (the lines after its heading up to its result line), each found where
    it stands (m7-orchtool1fix, review P2 #5: an empty table, an empty skipped list and `namepreflight: OK (` passed)."""
    p = np_parse(block)
    problems, renames = [], None
    if len(p["likes"]) > 1:
        problems.append(f"the pasted namepreflight block holds {len(p['likes'])} result-like (`namepreflight:`) lines: paste the run's "
                        "one last line and no other")
    if p["end"] is None or not NP_RESULT_RE.match(block[p["end"]]):
        problems.append("the pasted namepreflight result has no complete last line (`namepreflight: OK (N rename(s) in M file(s))` or "
                        "`namepreflight: UNRELEASED N claim row(s) over renamed files (M file(s); K of them reverted)`): paste it whole")
    else:
        m = NP_RESULT_RE.match(block[p["end"]])
        renames = int(m.group(1)) if m.group(1) is not None else None
    if p["table_head"] and not p["dash_ok"]:
        problems.append("the pasted namepreflight table has no `|---|---|---|---|---|` line under its heading: paste it whole")
    for y in p["bad_rows"]:
        problems.append(f"a pasted namepreflight table row without its file, rename, claim row and disposition: {y.strip()[:80]}")
    table_head, none_line = p["table_head"], p["none_line"]
    if not table_head and not none_line:
        problems.append("the pasted namepreflight result has no table (`| file | rename | claim row | lane/task | disposition |` and "
                        "its rows, or \"No renames in the range.\"): paste it whole")
    elif table_head and not p["rows"]:
        problems.append("the pasted namepreflight table has no rows: paste them, or the result's \"No renames in the range.\"")
    if renames is not None and (renames == 0) != (not table_head) and (table_head or none_line):
        problems.append(f"the pasted result line says {renames} rename(s) but the paste "
                        f"{'has a table' if table_head else 'says no renames'}: paste the result of one run")
    if p["skipped"] is None:
        problems.append("the pasted \"Skipped files\" section has no entries (`- none named` or `` - `FILE`: owners ``): "
                        "paste it whole")
    elif p["skipped"] is False:
        problems.append("no skipped-file owner list in the pasted namepreflight result: run namepreflight with `--skipped REPORT` and "
                        "paste its \"Skipped files\" section, or write `Skipped files: none` above its last line")
    return problems


def rename_evidence(lines, tree, rbase, rtip, rline):
    """[M1] findings: a `[sym]` commit among BASE..TIP's own commits needs the pasted namepreflight result and a skipped-file list."""
    log = git(tree, "log", "--first-parent", "--no-merges", "--format=%h %s", f"{rbase}..{rtip}")
    if log is None:
        return [("M1", rline, "cannot list the review range's commits: its renames' preflight is unchecked; name a `BASE..TIP` whose ends are "
                                    "commits of this tree (`git log --oneline BASE..TIP` must list them)")]
    sym = [x for x in log.splitlines() if x.split(" ", 1)[1:2] and x.split(" ", 1)[1].startswith("[sym]")]
    if not sym:
        return []
    what = f"the review range holds {len(sym)} `[sym]` commit(s) ({'; '.join(x[:60] for x in sym[:2])}{'; ...' if len(sym) > 2 else ''})"
    out = []
    # the --evidence run's block is advisory, never the verdict block (m7-reportcarry1: namepass29fix1 pasted both)
    heads = [(i, m) for i, x in enumerate(lines, 1) if (m := NP_HEAD_RE.match(x)) and "-- advisory evidence" not in x]
    if not heads:
        out.append(("M1", rline, f"{what} and the report pastes no tools/namepreflight.py result: run `.venv/bin/python "
                    "tools/namepreflight.py BASE..TIP --skipped REPORT` over the review range and paste its heading, table and last line"))
        return out
    hl, m = heads[-1]
    a, b = (git(tree, "rev-parse", "--verify", "--quiet", r + "^{commit}") for r in m.groups())
    if a != rbase or b != rtip:
        out.append(("M1", hl, f"the pasted namepreflight ran over {m.group(1)}..{m.group(2)}, not the review range "
                    f"{rbase[:9]}..{rtip[:9]}: run it over the range handed in"))
    # the block: the heading's following lines up to the next `## ` heading (m7-orchtool1fix: each part checked inside it)
    after = lines[hl:]
    stop = next((i for i, x in enumerate(after) if x.startswith("## ")), len(after))
    block = after[:stop]
    out += [("M1", hl, p) for p in np_block(block)]
    out += [("M1", hl, p) for p in np_compare(block, tree, rbase, rtip, NP_META_RE.search(lines[hl - 1]), "\n".join(lines))]
    return out


def np_real(tree, rbase, rtip, lane, master, report_text=""):
    """tools/namepreflight.py's own output over RBASE..RTIP with the report's text as `--skipped` (read-only: it only reads git),
    or (None, why) when it cannot run."""
    args = [f"{rbase}..{rtip}", "--master", master, "--repo", str(tree)] + (["--lane", lane] if lane else [])
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf):
            code = namepreflight.main(args, skipped_text=report_text)
    except (Exception, SystemExit) as e:  # noqa: BLE001 - any failure to run is a finding, never a pass
        return None, f"{type(e).__name__}: {str(e)[:120]}"
    got = report_lines(buf.getvalue())
    if code not in (0, 1) or not got or not NP_CORE_RE.fullmatch(got[-1].strip()):
        return None, (got[-1].strip()[:160] if got else f"exit {code}, no output")
    return got, None


def skipped_by_address(report_text, path):
    """[M1] (m7-extfam3): True when the report's skipped rows account for PATH by address: one of its deferral lines (the lines
    namepreflight --skipped reads) covers PATH and names a function address outside the file names. Such a row was skipped for a
    stated reason, so namepreflight's entry for its file stands for no deferred rename, and an unchanged file is expected."""
    for line in namepreflight.deferral_lines(report_text or ""):
        if namepreflight.covers(namepreflight.row_patterns(line), path) and NP_ROW_ADDR_RE.search(NP_FILE_TOKEN_RE.sub(" ", line)):
            return True
    return False


def np_compare(block, tree, rbase, rtip, meta, report_text=""):
    """[M1] (m7-orchtool1fix2, review P2 #1; exact evidence since m7-orchtool1fix3): run namepreflight over the review range
    itself (the pasted heading's master and lane, else master and the tree's branch; the report as its `--skipped` input) and
    compare. The paste's one result line must equal the real one byte for byte; each pasted skipped entry must be an entry the
    real run prints, for a file the range changes (so its owners are the real ones); every real UNRELEASED row must be a pasted
    table row or have such an entry; every pasted table row must be one the run prints."""
    lane, master = (meta.group(1), meta.group(2)) if meta else (None, integration_branch())
    real, why = np_real(tree, rbase, rtip, lane, master, report_text)
    if real is None:
        return [f"cannot run tools/namepreflight.py over {rbase[:10]}..{rtip[:10]} (master {master}) to check the paste: {why}; "
                "the paste is unchecked, which is no pass; rerun the lint where both ends and the master ref resolve"]
    problems = []
    norm = lambda c: tuple(" ".join(x.split()) for x in c)  # noqa: E731
    p, rp_ = np_parse(block), np_parse(real[1:])
    pasted_rows = {norm(c) for c in p["rows"]}
    real_rows = [norm(c) for c in rp_["rows"]]
    # byte for byte (m7-orchtool2, review P2 #4): only the line delimiter is gone (splitlines), no whitespace is stripped
    real_end = real[-1]
    pasted_end = block[p["end"]] if p["end"] is not None else None
    if pasted_end != real_end:
        problems.append(f"the pasted result line is {('`' + pasted_end[:160] + '`') if pasted_end else 'missing'}, but namepreflight "
                        f"over the review range (master {master}) prints `{real_end}`: paste the real run's line, byte for byte")
    changed = set((git(tree, "diff", "--name-only", "--no-renames", comparison_base(tree, rbase, rtip), rtip) or "").splitlines())
    real_entries = set(rp_["entries"])
    covered, ownerless = set(), set()
    for e in p["entries"]:
        fm = NP_SKIPPED_FILE_RE.match(e)
        if e not in real_entries:
            problems.append(f"the pasted skipped entry `{e[:120]}` is not one namepreflight prints for this report's deferrals "
                            f"(master {master}): name the file under the report's deferrals and paste the real entry with its owners")
        elif fm and fm.group(1) not in changed:
            if skipped_by_address(report_text, fm.group(1)):
                continue                   # a skipped row with its address and reason (m7-extfam3), not a deferred rename
            problems.append(f"the pasted skipped entry for `{fm.group(1)}` names a file the review range does not change: "
                            "it stands for no row")
        elif fm and NP_OWNERLESS_RE.match(e):
            ownerless.add(fm.group(1))     # m7-orchtool2 (review P2 #1): no owner to defer to, so the file's rows stay required
        elif fm:
            covered.add(fm.group(1))
    missing = [r for r in real_rows if r[4].startswith("UNRELEASED") and r not in pasted_rows
               and r[0].split(" (from ")[0].strip("`") not in covered]
    for r in missing[:5]:
        f = r[0].split(" (from ")[0].strip("`")
        problems.append(f"namepreflight over the review range prints the UNRELEASED row `| {' | '.join(r)[:160]} |`, which the "
                        "paste and its skipped-file list leave out"
                        + (f" (the skipped entry for `{f}` names no owner, so it stands for no row: paste the row)" if f in ownerless else ""))
    if len(missing) > 5:
        problems.append(f"... and {len(missing) - 5} more UNRELEASED row(s) of the real run left out of the paste")
    extra = sorted(pasted_rows - set(real_rows))
    for r in extra[:3]:
        problems.append(f"the pasted table row `| {' | '.join(r)[:120]} |` is not one namepreflight prints over the review range "
                        f"(master {master}): a placeholder or another run")
    if len(extra) > 3:
        problems.append(f"... and {len(extra) - 3} more pasted row(s) the real run does not print")
    return problems


# m7-reportfill1 (user 2026-11-26 item 9.5): every finding says what to change. tablesum's and evidence.py's own messages state the
# mismatch; these say the change (an evidence message that already names one is left as it is).
N1_FIX = ": correct the total, or the rows, so that they agree"
V1_HAS_FIX = re.compile(r": (?:write|give|keep) |\bor drop the line\b")


V1_FIX = ": change the claim to what the log records, or cite the log that holds it"


def v1_fix(msg):
    return msg if V1_HAS_FIX.search(msg) else msg + V1_FIX


def field_token(value):
    """The revision token of a `Review range:` field's VALUE: its first backtick span, else its first word (bold, a sentence's
    full stop and a trailing comma dropped); "" when the field is empty."""
    v = value.strip().strip("*_").strip()
    span = re.match(r"`([^`\n]*)`", v)
    tok = span.group(1).strip() if span else (v.split()[0].rstrip(",;:)") if v.split() else "")
    return tok[:-1] if tok.endswith(".") and not tok.endswith("..") else tok

def range_declaration(lines):
    """[M1] (m7-orchtool2, review P2 #2): the first line that declares a review range (`review range` followed by a backtick span
    or a token holding `..`) must hold exactly `A..B`, two revisions; an empty or malformed endpoint (`..TIP`, `@{BOGUS}..TIP`,
    an empty span) is a finding before any other M1 check, never a report with no range."""
    state, tok, i = range_field(lines)
    if state == "invalid":                 # m7-harden2 (m7-orchtool2 review P2 #1): a field is a declaration whatever its value
        return [("M1", i, f"the review range field holds `{tok[:80]}`: the review range `{tok[:80]}` is not `BASE..TIP` "
                 "with two revisions: its renames' preflight and evidence are unchecked, which is no pass; name the real range")]
    if state == "valid":                   # m7-harden3 (m7-harden2 review P2 #1): the field decides, wherever it stands; an
        return []                          # earlier prose range never hides it
    for i, x in enumerate(lines, 1):
        m = REVIEW_RANGE_DECL_RE.search(x)
        if not m or m.group(1) is None:
            continue
        g = m.group(1)
        if g.startswith("`") and g != "``" and ".." not in g:
            continue                       # one revision in a span (`start of review range: `SHA``): no range declared here
        tok = g[1:-1].strip() if g.startswith("`") else g.rstrip(",;:)")
        if tok.endswith(".") and not tok.endswith(".."):
            tok = tok[:-1]                 # a sentence's full stop is not part of the revision (as report_range reads it)
        if set(tok) <= {"."} and not g.startswith("`"):
            continue                       # prose ellipsis ("the review range..."), no declaration
        if not RANGE_FULL_RE.fullmatch(tok):
            return [("M1", i, f"the review range `{tok[:80]}` is not `BASE..TIP` with two revisions: its renames' preflight and "
                     "evidence are unchecked, which is no pass; name the real range")]
        return []
    return []


COMMIT_HEADING_RE = re.compile(r"^\s{0,3}#{1,6}\s.*\bcommits?\b", re.I)
HEADING_RE = re.compile(r"^\s{0,3}#{1,6}\s")
ROW_START = r"^\s*(?:[-*+]\s+|\d+[.)]\s+|\|\s*)?"
COMMIT_ROW_RE = re.compile(ROW_START.rstrip("?") + r"[*_]*(`?)([0-9a-f]{7,40})`?[*_]*(?=[\s|:,.)]|$)")   # a list item or table row
COMMIT_LINE_RE = re.compile(ROW_START + r"[*_]*(`?)([0-9a-f]{7,40})`?[*_]*(?=[\s|:,.)]|$)")              # the same, or a bare line
RANGE_LABEL_RE = re.compile(r"^\W*range\s*[*_]*\s*:", re.I)


def mixed_sha(sha):
    """An unmarked token is taken for a sha only when it looks like one: a digit and a letter among its hex digits, or the
    full 40. Used ONLY where nothing else says the token is a commit (listed_commits, context 3)."""
    return len(sha) == 40 or bool(re.search(r"\d", sha) and re.search(r"[a-f]", sha))


def listed_commits(lines):
    """[(line, sha)] of the commits a report lists ([Y1]). In a commit context the sha's own digits decide nothing
    (m7-retrotool33fix1: git abbreviates to letters only, `dddeacbbfb`, or digits only, `7172167518`). Outside code fences:
    1. under a heading with the word `commit`, until the next heading: a list item, table row, bare or fenced line (a pasted
       `git log --oneline`) that starts with 7 to 40 hex digits, any of them (backticks and bold allowed);
    2. anywhere else: a list item or table row that starts with a BACKTICKED run of 7 to 40 hex digits, any of them;
    3. anywhere else, with no backticks: a list item or table row that starts with one counts only when the run looks like a
       sha (mixed_sha): nothing in the structure tells `- 1234567 a size`, `| 20261217 | rows |` or `- defaced` from a commit.
    A `Range:` line lists no commit, whatever its value: a report with only that line keeps its advisory warning and exit 0
    (m7-p3sweep5, test_range_label_warning_is_advisory); with a commit list beside it, the list decides."""
    out, fenced, section = [], False, False
    for i, x in enumerate(lines, 1):
        if x.lstrip().startswith(("```", "~~~")):
            fenced = not fenced
            continue
        if not fenced and HEADING_RE.match(x):
            section = bool(COMMIT_HEADING_RE.match(x))
            continue
        if section:
            m = COMMIT_LINE_RE.match(x)
            if m:
                out.append((i, m.group(2)))
                continue
        if fenced:
            continue
        m = None if section else COMMIT_ROW_RE.match(x)
        if m and (m.group(1) or mixed_sha(m.group(2))):
            out.append((i, m.group(2)))
    return out


EMPTY_RANGE_MARK = "(empty: report only)"
EMPTY_RANGE_MARK_RE = re.compile(r"\(\s*empty\s*:\s*report only\s*\)", re.I)   # the field's marker for a range of no commit


def missing_range_field(lines):
    """[Y1] (--pre-review; m7-retrotool33): the report holds no `Review range:` field. An invalid field is range_declaration's [M1],
    never a second finding here. m7-retrotool35 (retro 2026-12-19 #2): a report that lists no commit is no longer exempt (hand-written
    research and report-only reports dropped the field): it names its empty range `Review range: `BASE..BASE` (empty: report only)`,
    which tools/reportfill.py prints filled for a range of no commit."""
    if range_field(lines)[0] != "absent":
        return []
    commits = listed_commits(lines)
    label = next((i for i, x in enumerate(lines, 1) if RANGE_LABEL_RE.match(x)), None)
    has = (f"only a `Range:` line (line {label}), which no range lint reads" if label
           else "no `Review range:` line (a range named in prose is not the field)")
    if not commits:
        line = label or next((i for i, x in enumerate(lines, 1) if x.strip()), 1)
        return [("Y1", line, f"the report lists no commit and has {has}: a report-only or research report names its empty range in a "
                 f"line of its own `Review range: `BASE..BASE` {EMPTY_RANGE_MARK}` (tools/reportfill.py BASE prints it filled), "
                 "a report with commits `Review range: BASE..TIP`")]
    line, sha = commits[0]
    return [("Y1", line, f"the report lists {len(commits)} commit line(s) (the first: `{sha}`) and has {has}: add a line of its "
             "own `Review range: BASE..TIP` (two revisions) so the range lints can run")]


def empty_range_marked(lines):
    """True when the first `Review range:` field carries the report-only marker `(empty: report only)` (m7-retrotool35)."""
    for x in lines:
        f = REVIEW_RANGE_FIELD_RE.match(x)
        if f:
            return bool(EMPTY_RANGE_MARK_RE.search(f.group(1)))
    return False


def range_field(lines):
    """(state, token, line) of the first `Review range:` field, parsed once (m7-harden3, m7-harden2 review P2 #1): state is
    "valid" (the token is `A..B`), "invalid" (any other value, an empty one too) or "absent" (no field; token "", line None)."""
    for i, x in enumerate(lines, 1):
        f = REVIEW_RANGE_FIELD_RE.match(x)
        if f:
            tok = field_token(f.group(1))
            return ("valid" if RANGE_FULL_RE.fullmatch(tok) else "invalid"), tok, i
    return "absent", "", None


def field_range(lines):
    """((BASE, TIP), line) of the first `Review range:` field when it holds `A..B`, else None (m7-harden2, m7-orchtool2 review
    P2 #1: M1 uses the field's own endpoints and line, never a later prose mention)."""
    state, tok, i = range_field(lines)
    if state != "valid":
        return None
    a, b = tok.split("..", 1)
    return (a, b), i

def git(tree, *args):
    try:
        r = subprocess.run(["git", *args], cwd=tree, capture_output=True)
    except OSError:                                    # no such tree
        return None
    return r.stdout.decode("utf-8", errors="replace").strip() if r.returncode == 0 else None


def show_strict(tree, rev_path):
    """(text, None) of `git show REV:PATH`, or (None, reason) when git cannot show it or it is not UTF-8 (the caller lists only
    paths the revision holds, so a failed lookup is a read failure, never a deletion)."""
    try:
        r = subprocess.run(["git", "show", rev_path], cwd=tree, capture_output=True)
    except OSError as e:
        return None, e.strerror or str(e)
    if r.returncode:
        return None, r.stderr.decode("utf-8", errors="replace").strip() or "git show failed"
    try:
        return r.stdout.decode("utf-8"), None
    except UnicodeDecodeError as e:
        return None, f"not UTF-8: {e.reason} at byte {e.start}"


def _sha(v):
    return isinstance(v, str) and re.fullmatch(r"[0-9a-f]{7,40}", v) is not None


def _rows(v):
    return isinstance(v, list) and len(v) > 0


def _id(v):
    return isinstance(v, str) and v.strip() != ""


def _dirty(v):
    return v is None or (isinstance(v, list) and all(isinstance(x, str) and x for x in v))


# The accepted shape of a release check's results.json, written once (tools/pc/release_check.py writes it; m7-retrolint4fix3 review,
# finding 1): (field, required, test, what it must be). A run row must name its milestone and say whether it passed: `[{}]` is no
# result. Optional fields are checked only when present; `dirty` null is a packed run (release_check.py dirty()).
RESULTS_FIELDS = (
    ("revision", True, _sha, "a commit sha"),
    ("results", True, _rows, "a nonempty list (an empty run proves nothing)"),
    ("dirty", False, _dirty, "null or a list of path strings"),
)
ROW_FIELDS = (
    ("id", True, _id, "a nonempty milestone id"),
    ("pass", True, lambda v: isinstance(v, bool), "true or false"),
)


def _fields(obj, table, where):
    for name, required, ok, what in table:
        if name not in obj:
            if required:
                return f"{where}`{name}` is missing: it must be {what}"
        elif not ok(obj[name]):
            return f"{where}`{name}` is {obj[name]!r:.60}, not {what}"
    return None


def results_schema(res):
    """None when a release check's results.json has the shape RESULTS_FIELDS and ROW_FIELDS accept, else what is wrong (never an
    exception: every field is type-checked before a caller formats it)."""
    if not isinstance(res, dict):
        return f"a JSON {type(res).__name__}, not an object"
    bad = _fields(res, RESULTS_FIELDS, "")
    if bad:
        return bad
    for i, row in enumerate(res["results"]):
        if not isinstance(row, dict):
            return f"`results[{i}]` is a JSON {type(row).__name__}, not an object"
        bad = _fields(row, ROW_FIELDS, f"`results[{i}]`: ")
        if bad:
            return bad
    return None


def changed_names(tree, base, tip, at):
    """([paths], None) the range BASE..TIP changed that the revision AT still holds, NUL-delimited (`-z`: a name with a space or
    non-ASCII bytes is one unquoted path; m7-retrolint4fix2 review, finding 3), or ([], reason). A path AT does not hold was
    deleted: it is left out by the revision tree, never by a failed read."""
    out = []
    try:
        base = comparison_base(tree, base, tip)
    except (OSError, RuntimeError, subprocess.CalledProcessError) as e:
        return [], str(e)
    for args in (["diff", "-z", "--name-only", base, tip], ["ls-tree", "-r", "-z", "--name-only", "--full-tree", at]):
        try:
            r = subprocess.run(["git", *args], cwd=tree, capture_output=True)
        except OSError as e:
            return [], e.strerror or str(e)
        if r.returncode:
            return [], r.stderr.decode("utf-8", errors="replace").strip() or f"git {args[0]} failed"
        try:
            out.append([n for n in r.stdout.decode("utf-8").split("\0") if n])
        except UnicodeDecodeError as e:
            return [], f"a path is not UTF-8 ({e.reason} at byte {e.start})"
    held = set(out[1])
    return [n for n in out[0] if n in held], None


def find_tree(report):
    for d in Path(report).resolve().parents:
        if (d / ".git").exists():
            return d
    return None


def summary_lines(lines):
    """[(line number, text)] of the summary: under a `Summary` heading up to the next heading, else the first 8 non-empty lines."""
    start = next((i for i, x in enumerate(lines) if re.match(r"#+\s*Summary\b", x)), None)
    if start is None:
        return [(i + 1, x) for i, x in enumerate(lines) if x.strip() and not x.startswith("#")][:8]
    out = []
    for i in range(start + 1, len(lines)):
        if lines[i].startswith("#"):
            break
        if lines[i].strip():
            out.append((i + 1, lines[i]))
    return out


def brief_checks(brief_text):
    """The commands in backticks on the brief's `Checks:` and `Also:` lines, each as the words a report line must hold."""
    out = []
    for line in brief_text.splitlines():
        if not re.match(r"(Checks|Also):", line):
            continue
        for cmd in re.findall(r"`([^`]+)`", line):
            words = [w for w in cmd.split() if w not in (".venv/bin/python", "python3", "-m", "-q", "nice") and not w.startswith("--range")]
            words = [w for w in words if not re.fullmatch(r"BASE|HEAD|TIP|\.\.\.|[A-Z_]+", w)]
            if words and re.search(r"[a-z]", words[0]):
                key = words[:2] if words[0] in ("make", "git") else [Path(words[0]).name]      # a script is known by its file name
                out.append((cmd, key))
    return out



def result_line_for(lines, words):
    """True when a report line gives a brief script's result under its output name (m7-harden2, carried row 4: lanes write the
    tool's own prefix, `- reportlint: 0 findings (run last)`, not `tools/reportlint.py`): a line that starts, after a bullet and
    backticks, with the script's stem and a colon."""
    if not words[0].endswith(".py"):
        return False
    pat = re.compile(rf"^[\s>*_`-]*{re.escape(Path(words[0]).stem)}`?:(.*)$", re.I)
    # m7-harden3 (m7-harden2 review P3): the label alone is no result: a word (a result or the reason it was skipped) must follow
    return any((m := pat.match(x)) and re.search(r"\w", m.group(1)) for x in lines)

DIAG_PREFIX_RE = re.compile(r"^[\s>*_`-]*(?:\.venv/bin/python\s+)?(?:tools/)?reportlint(?:\.py)?`?")
DIAG_TAG_RE = re.compile(r"\[[A-Z][0-9]+\]")


def diagnostic_cut(line):
    """A report line without the reportlint diagnostics it quotes: an ack line (`- reportlint ack [C1] ...`) goes whole, a line that starts
    with reportlint (a pasted `reportlint: [C1] ...` finding, or a result line `- reportlint: 1 finding ([C1] ...)`) keeps only what comes
    before its first rule tag; any other line is kept as it is."""
    m = DIAG_PREFIX_RE.match(line)
    if not m:
        return line
    if re.match(r"\s+ack\b", line[m.end():]):
        return ""
    tag = DIAG_TAG_RE.search(line, m.end())
    return line[:tag.start()] if tag else line


def elapsed_hours(lines):
    """Hours between the first two clock times of the `Times` section (or of the first 12 lines); None when there are not two."""
    start = next((i for i, x in enumerate(lines) if re.match(r"#+\s*Times?\b", x)), None)
    span = lines[start:start + 6] if start is not None else lines[:12]
    found = [int(h) * 60 + int(m) for h, m in TIME_RE.findall("\n".join(span))]
    return ((found[1] - found[0]) % (24 * 60)) / 60 if len(found) >= 2 else None



# --- [E1]-[E4] naming evidence (m7-harden7 r1, retro 2026-11-23 #1) -----------------------------------------------------------
# Advisory like every rule here: claim authorization stays ruling 23 (namepreflight --evidence is advisory, ruling 22).
NP_EVID_HEAD_RE = re.compile(r"^## namepreflight (\S+?)\.\.(\S+?) \(lane ([^,)]*)[^)]*\) -- advisory evidence\b")
NP_EVID_TABLE = "| file (rename) | claim row | lane / task | verdict | citations |"
NP_EVID_END_RE = re.compile(r"^namepreflight: (?:OK evidence \((\d+) rename\(s\)|LIVE \d+ claim row\(s\))")
ATTACH_RE = re.compile(r"(?<![\w/.-])((?:~|/)?[\w./~-]*\.team/[\w./-]+\.(?:txt|md|log|out))")
NAMING_LINTS = ("formlint", "devicelint", "extentlint", "claimslint")
FM_SUMMARY_RE = re.compile(r"^fakematch --check: (\d+) finding\(s\)(?:" + SKIPPED_NOTE_RE + r")?\s*$")
FM_TOOL_RE = re.compile(r"fakematch(?:\.py\b| --check\b|`?:)")   # a line about the tool's run, not a `FAKEMATCH(D7)` marker
FM_STATED_RE = re.compile(r"(\d[\d,]*)\s+(?:FAKEMATCH\s+)?findings?\b|(\d[\d,]*)\s+finding\(s\)")
# m7-harden7fix r1 (harden7 review P2 #3): the footer's claim counts, `(... file(s); 2 historical, 1 own-lane)` or `no claim rows`
NP_EVID_COUNTS_RE = re.compile(r"; (no claim rows|\d+ [^;()]+)\)\s*$")
# m7-harden7fix r1 (harden7 review P2 #2): the brief asks for the --evidence output in prose (`Paste `tools/namepreflight.py
# --evidence` output per file as advisory (ruling 22)`), not on a `Checks:` line; a mere mention of the tool is no requirement
NP_EVID_SPAN = r"`[^`\n]*namepreflight\.py[^`\n]*--evidence[^`\n]*`"
NP_EVID_ASK_RE = re.compile(rf"\b(?:paste|retain|attach|include)\s+(?:the\s+|its\s+)?{NP_EVID_SPAN}|{NP_EVID_SPAN}"
                            r"(?:\s+output)?(?:\s+is\s+advisory(?:\s*\([^)\n]*\))?)?\s*[:;,]\s*paste\b", re.I)
# m7-harden7fix r1 (harden7 review P2 #4): the open lane branches the brief names (`on every open lane branch: `~/MML1-farmhits`, ...`)
OPEN_LANES_RE = re.compile(r"every open lane branch[^)\n]*", re.I)
# m7-harden7fix r1 (harden7 review P3, E3): a result that only holds a placeholder is none
E3_PLACEHOLDER_RE = re.compile(r"^[\s`*_.…?-]*(?:tbd|todo|tba|fixme|xxx|pending|n/?a|<[^>\n]*>|\.\.\.|…)?[\s`*_.…?-]*$", re.I)


# m7-harden8 r1 (harden7fix review P2 #3): a lane-refs passage of the reviewed run, or of an earlier one
E2_CURRENT_RE = re.compile(r"\b(?:this|current|reviewed|final|tip(?:['’]s)?)\s+(?:run|preflight|revision|tip)\b", re.I)
E2_NONE_RE = re.compile(r"\blane refs?`?\s*:\s*[`*]*none[`*]*\s*(?:[.;,(]|$)", re.I)
E2_EARLIER_RE = re.compile(r"\b(?:earlier|previous|prior|older|first|old|r\d+(?:['’]s)?)\s+(?:run|attempt|round|preflight)\b|"
                           r"\bbefore the fix\b", re.I)


# m7-harden8 r1 (harden7fix review P3 #4): the words that make a line a lint result (a count, an exit code, clean / green / fail)
E3_RESULT_RE = re.compile(r"\bexit(?:\s+code)?\s*:?\s*\d+|\b\d[\d,]*\s+(?:findings?|hits?|errors?|warnings?|functions?)\b|"
                          r"\b(?:finding|hit|error)\(s\)|\b(?:clean|green|red|passe[sd]|pass|fail(?:ed|s|ures?)?|ok|"
                          r"no (?:findings?|hits?|output|errors?))\b", re.I)


def naming_brief(brief):
    """True when the brief requires the naming preflight: its `Checks:`/`Also:` lines name tools/namepreflight.py, or its text
    asks for the `--evidence` output to be pasted (`Paste `tools/namepreflight.py --evidence` output per file as advisory`:
    m7-harden7fix r1, harden7 review P2 #2)."""
    return any(Path(w[0]).name == "namepreflight.py" for _c, w in brief_checks(brief or "")) or bool(
        NP_EVID_ASK_RE.search(re.sub(r"\s*\n\s*", " ", brief or "")))


def open_lanes(brief, tree):
    """The lane branches the brief's `every open lane branch: `~/MML1-x`, ...` list names (a worktree path maps to its branch
    through `git worktree list`, else `MML1-x` is branch `x`); an empty set when the brief lists none."""
    m = OPEN_LANES_RE.search(re.sub(r"\s*\n\s*", " ", brief or ""))
    if not m:
        return set()
    wt = {}
    for blk in (git(tree, "worktree", "list", "--porcelain") or "").split("\n\n") if tree else []:
        path = re.search(r"^worktree (.+)$", blk, re.M)
        br = re.search(r"^branch refs/heads/(.+)$", blk, re.M)
        if path and br:
            wt[Path(path.group(1)).name] = br.group(1)
    return {wt.get(f"MML1-{x}", x) for x in re.findall(r"MML1-([\w.-]+?)`", m.group(0))}


def lane_ref_passages(lines):
    """The report's lane-refs passages: from a line naming `lane refs` to the next blank line, bullet or heading (a wrapped
    sentence continues), or a `Lane refs` heading's section; each joined into one string, a table row kept on its own line."""
    out, i = [], 0
    while i < len(lines):
        x = lines[i]
        if not re.search(r"lane refs?\b", x, re.I):
            i += 1
            continue
        heading = re.match(r"\s*#+\s", x)
        j = i + 1
        while j < len(lines) and (heading and not re.match(r"\s*#+\s", lines[j]) or not heading and lines[j].strip()
                                  and not re.match(r"\s*(?:[-*]\s|#+\s|\d+\.\s|```)", lines[j])):
            j += 1
        prose = " ".join(y.strip() for y in lines[i:j] if not y.lstrip().startswith("|"))
        out.append((prose, [y for y in lines[i:j] if y.lstrip().startswith("|")]))
        i = j
    return out


def attachments(text, tree, paths=None):
    """{path as written: its text} for every `.team/...` file the text names that can be read (the tree's root, then the cwd);
    PATHS, a dict when given, gets {path as written: the file read} (--list-inputs)."""
    out = {}
    for m in ATTACH_RE.finditer(text):
        p = m.group(1).rstrip(".")
        cands = [pathroot.expand(p)] if p.startswith(("/", "~")) else [Path(tree) / p] if tree else []
        cands.append(Path.cwd() / p)
        for c in cands:
            try:
                out[p] = c.read_bytes().decode("utf-8", errors="replace")
                if paths is not None:
                    paths[p] = c
                break
            except OSError:
                continue
    return out


def evidence_blocks(text):
    """[(base, tip, block lines)] for each retained namepreflight --evidence output in TEXT: from its advisory heading to its last
    line (`namepreflight: OK evidence (...)` or `namepreflight: LIVE ...`); a block without that last line ends at the text's end."""
    lines, out = report_lines(text), []
    for i, x in enumerate(lines):
        m = NP_EVID_HEAD_RE.match(x)
        if not m:
            continue
        j = next((k for k in range(i + 1, len(lines)) if NP_EVID_END_RE.match(lines[k]) or NP_EVID_HEAD_RE.match(lines[k])),
                 len(lines))
        out.append((m.group(1), m.group(2), lines[i:j + 1] if j < len(lines) and NP_EVID_END_RE.match(lines[j]) else lines[i:j]))
    return out


def same_rev(tree, a, b):
    if tree:
        ra = git(tree, "rev-parse", "--verify", "--quiet", a + "^{commit}")
        rb = git(tree, "rev-parse", "--verify", "--quiet", b + "^{commit}")
        if ra and rb:
            return ra == rb
    a, b = a.lower(), b.lower()
    return len(min(a, b, key=len)) >= 7 and (a.startswith(b) or b.startswith(a))


def lint_result_lines(lines, name):
    """Line numbers of the report's result lines for NAME: a line that starts, after a bullet and backticks, with NAME, NAME.py or
    tools/NAME.py (`.venv/bin/python` before it; its arguments inside or after the backticks), an optional parenthesis, a colon
    and a word. Two lints on one line give the second none (m7-mainname14fix review P2 #2)."""
    pat = re.compile(rf"^[\s>*_-]*`?(?:\.venv/bin/python\s+|python3\s+)?(?:tools/)?{name}(?:\.py)?`?(?:\s+`?[^:`\n]*`?)?\s*"
                     r"(?:\([^)\n]*\)\s*)?:\s*\S", re.I)
    return [i for i, x in enumerate(lines, 1) if pat.match(x)]


FM_RUN = r"(?P<run>tip|head|base)(?![\w-])"


def fm_run(word):
    """`tip` or `base` for a run label (HEAD is the tip), None for none."""
    return None if not word else "tip" if word.lower() in ("tip", "head") else "base"


def fm_label(text):
    """The run a retained output's label names (an attachment path `.team/fm-tip.txt`, or the line above a fenced block
    `Tip (2):`): `tip`, `base`, or None when it names neither or both."""
    runs = {fm_run(w) for w in re.findall(r"(?<![a-z])(tip|head|base)(?![a-z])", text or "", re.I)}
    return runs.pop() if len(runs) == 1 else None


def fakematch_count(text):
    """FAKEMATCH findings in a retained `tools/fakematch.py --check` output: its `fakematch --check: N finding(s)` line, else the
    count of its finding lines (`path:line: ...`, `path: ...`; `ACCEPTED (...)` lines are not findings); None when TEXT holds none."""
    lines = report_lines(text)
    for x in lines:
        m = FM_SUMMARY_RE.match(x.strip())
        if m:
            return int(m.group(1))
    hits = [x for x in lines if re.match(r"^[\w./-]+\.(?:c|h|s|txt|yaml|py)(?::\d+)?: \S", x) and "FAKEMATCH" in x]
    return len(hits) or None


def run_labels(x, matches):
    """The run each count match on line X is stated for (`2 findings at tip`, `BASE: 3 findings`): `tip`, `base` or None
    (m7-harden8 r1, harden7fix review P3 #5; shared with [K2]/[K3] since m7-retrotool2 r1)."""
    labels = []
    for k, m in enumerate(matches):
        stop = matches[k + 1].start() if k + 1 < len(matches) else len(x)
        after = re.match(rf"[^;,.(]*?\b(?:at|on|for|in)\s+(?:the\s+)?{FM_RUN}", x[m.end():stop], re.I)
        before = re.search(rf"{FM_RUN}\s*[:=]\s*`?$", x[matches[k - 1].end() if k else 0:m.start()], re.I)
        labels.append(fm_run((after or before).group("run")) if after or before else None)
    return labels


def bind_counts(stated, labels, kept_l):
    """The stated counts no retained output of their own run holds: each output (count, run label) stands for one stated count;
    a labelled count needs an output of its label, a count with no label may take any (m7-harden8fix r1, harden8 review P3 #9)."""
    pool, bad = list(kept_l), []
    for c, lab in sorted(zip(stated, labels), key=lambda z: z[1] is None):
        same = [q for q in pool if q[1] == lab] if lab else pool
        hit = next((q for q in same if q[0] == c), None)
        if hit is not None:
            pool.remove(hit)
        else:
            bad.append(c)
    return bad


def att_label(path, body, tree, rng):
    """The run (`tip`, `base` or None) of an attached output: checksummary's record label, the revision it checked (record
    header, a sha in its file name) against the review range's ends, else the run word of its file name."""
    return checksummary.parse_output(path, body, tree, rng)["label"]


def fenced_blocks(lines):
    """[(first line number, text)] of the report's fenced (```) blocks."""
    out, start = [], None
    for i, x in enumerate(lines, 1):
        if x.lstrip().startswith("```"):
            if start is None:
                start = i
            else:
                out.append((start, "\n".join(lines[start:i - 1])))
                start = None
    return out


def naming_evidence(text, lines, brief, tree, rng):
    """[E1]-[E4] findings for a brief that requires the naming preflight (m7-harden7 r1, retro 2026-11-23 #1)."""
    if not naming_brief(brief):
        return []
    out, end = [], len(lines) or 1
    att = attachments(text, tree)
    blocks = [(b, t, blk, "the report") for b, t, blk in evidence_blocks(text)]
    blocks += [(b, t, blk, p) for p, body in att.items() for b, t, blk in evidence_blocks(body)]
    if not blocks:
        out.append(("E1", end, "the brief requires the naming preflight; the report retains no `tools/namepreflight.py BASE..TIP "
                    "--evidence --task ID` output (its `## namepreflight A..B (lane ...) -- advisory evidence` heading, per-file table "
                    "and last line): paste it, or attach the full output under `.team/` and name the file (docs/lane-rules.md, "
                    "\"Advisory evidence\"); the output stays advisory (ruling 22), claims are decided by ruling 23"))
    covered = rng is None or any(same_rev(tree, b, rng[0]) and same_rev(tree, t, rng[1]) for b, t, _blk, _w in blocks)
    for b, t, blk, where in blocks:
        last = NP_EVID_END_RE.match(blk[-1]) if blk else None
        cm = NP_EVID_COUNTS_RE.search(blk[-1]) if last else None
        footer = {} if cm is None or cm.group(1) == "no claim rows" else {
            v.strip().lower(): int(n) for n, v in re.findall(r"(\d+) ([^,]+)", cm.group(1))}
        claims = None if cm is None else sum(footer.values())
        rows = sum(x.startswith("| `") for x in blk)
        # m7-harden8 r1 (harden7fix review P2 #2): the footer's count per verdict is the verdict column's, not only the total
        # (`1 LIVE, 1 historical` over two historical rows)
        verdicts = {}
        for x in blk:
            if x.startswith("| `"):
                cells = [c.strip() for c in x.strip().strip("|").split("|")]
                v = cells[3].strip(" *`").lower() if len(cells) > 3 else ""
                verdicts[v] = verdicts.get(v, 0) + 1
        if not last:
            out.append(("E1", end, f"the namepreflight --evidence output in {where} ({b}..{t}) has no last line "
                        "`namepreflight: OK evidence (...)` or `namepreflight: LIVE ...`: retain the whole output"))
        elif claims is not None:
            # m7-harden7fix r1 (harden7 review P2 #3): the table holds exactly the footer's claim rows; an output with no claim
            # row and renames lists them as unclaimed files instead (tools/namepreflight.py prints no table then)
            renamed = last.group(1) is None or int(last.group(1)) > 0
            if claims and (NP_EVID_TABLE not in blk or rows != claims):
                out.append(("E1", end, f"the namepreflight --evidence output in {where} ({b}..{t}) counts {claims} claim row(s) "
                            f"in its last line but retains {rows} table row(s)" + ("" if NP_EVID_TABLE in blk else
                            f" and no `{NP_EVID_TABLE}` heading") + ": retain the whole output"))
            elif claims and verdicts != footer:
                show = lambda d: ", ".join(f"{n} {v}" for v, n in sorted(d.items())) or "none"
                out.append(("E1", end, f"the namepreflight --evidence output in {where} ({b}..{t}) counts {show(footer)} in its "
                            f"last line but its table's verdict column holds {show(verdicts)}: retain the whole output, unedited"))
            elif not claims and renamed and not any(x.startswith("Unclaimed renamed files") for x in blk):
                out.append(("E1", end, f"the namepreflight --evidence output in {where} ({b}..{t}) reports renames and no claim "
                            "rows but retains no `Unclaimed renamed files (...)` line: retain the whole output"))
        elif (last.group(1) is None or int(last.group(1)) > 0) and (NP_EVID_TABLE not in blk or not rows):
            out.append(("E1", end, f"the namepreflight --evidence output in {where} ({b}..{t}) reports renames but retains no "
                        f"per-file table (`{NP_EVID_TABLE}` and its rows): retain the whole output"))
        if not covered and not (same_rev(tree, b, rng[0]) and same_rev(tree, t, rng[1])):
            out.append(("E1", end, f"the namepreflight --evidence output in {where} covers {b}..{t}, not the review range "
                        f"{rng[0][:10]}..{rng[1][:10]}: run it over the review range"))
    if blocks:
        names = {x.strip() for x in (git(tree, "for-each-ref", "--format=%(refname:short)", "refs/heads") or "").split()} \
            if tree else set()
        names = {n for n in names if n != integration_branch()} | {"lane1", "lane3", "lane4", "lane6", "decomp", "swfix", "farmhits", "neon"}
        alt = "|".join(sorted((re.escape(n) for n in names), key=len, reverse=True))
        pair = re.compile(rf"(?<![\w/-])(?:{alt})(?:['’]s)?`?\s*(?:@|=|:|\bat\b)?\s*`?[0-9a-f]{{7,40}}\b")
        name_re = re.compile(rf"(?<![\w/.~-])({alt})(?![\w/-])")
        sha_re = re.compile(r"(?<![\w])[0-9a-f]{7,40}\b")
        # an attachment adds lane refs only when it holds an evidence output (the attached run); a cited review or brief that
        # quotes a probe list is no run's refs (the m7-harden7fix r1 report, m7-harden8 r1's sweep)
        # m7-harden8fix r1 (harden8 review P2 #7): and only when that output covers the review range: an older attachment's
        # refs (another range's run) never complete the reviewed run's list, whether or not it is labelled an earlier run
        def covers_range(body):
            return any(rng is None or (same_rev(tree, b, rng[0]) and same_rev(tree, t, rng[1]))
                       for b, t, _blk in evidence_blocks(body))
        passages = lane_ref_passages(lines) + [p for body in att.values() if covers_range(body)
                                               for p in lane_ref_passages(report_lines(body))]
        # m7-harden8 r1 (harden7fix review P2 #3): the lane refs are those of the run over the reviewed range. A passage that says
        # it is an earlier run's is set aside, and when a passage says it is the reviewed run's (`this run`, `current run`, or it
        # names the tip's sha) only those count; each passage's entries are checked on their own, so another run's sha never
        # completes the reviewed run's list
        tip_sha = rng[1] if rng else None
        per = []
        for prose, rows in passages:
            # a quoted multi-word span (`lane3 1234567, farmhits (sha omitted)`: a test string a report describes) is an example,
            # not the run's refs, unless the span is itself the list (`lane refs: lane3 1a2b3c4d5e, ...`)
            prose = re.sub(r"`([^`\n]*)`", lambda m: m.group(0) if not re.search(r"\s", m.group(1).strip())
                           or re.search(r"lane refs?\b", m.group(1), re.I) else " ", prose)
            pn, pd = set(), set()
            for m in name_re.finditer(prose):
                pn.add(m.group(1))
                if pair.match(prose, m.start()):
                    pd.add(m.group(1))
            for row in rows:
                cells = [c.strip(" `*") for c in row.strip().strip("|").split("|")]
                if cells and cells[0] in names:
                    pn.add(cells[0])
                    if any(sha_re.fullmatch(c) for c in cells[1:]):
                        pd.add(cells[0])
            shas = sha_re.findall(prose) + [c.strip(" `*") for r in rows for c in r.split("|") if sha_re.fullmatch(c.strip(" `*"))]
            current = bool(pn) and (bool(E2_CURRENT_RE.search(prose)) or bool(tip_sha) and any(same_rev(tree, x, tip_sha)
                                                                                               for x in shas))
            per.append((pn, pd, current, bool(E2_EARLIER_RE.search(prose)) and not current))
        chosen = [x for x in per if x[2]] or [x for x in per if not x[3]]
        named, done = set(), set()
        for pn, pd, _c, _e in chosen:
            named |= pn
            done |= pd
        own = {blk[0].split("(lane ", 1)[1].split(",")[0].split(")")[0].strip() for _b, _t, blk, _w in blocks if blk}
        need = open_lanes(brief, tree) - own
        # m7-reportcarry1: `lane refs: none` is complete when no run had a lane (an MJS clone has no lane branches), nothing was renamed
        # and the brief lists no open lane
        ran_none = (not need and not named and own == {""}
                    and all(x and NP_EVID_END_RE.match(x[-1]) and NP_EVID_END_RE.match(x[-1]).group(1) == "0" for _b, _t, x, _w in blocks)
                    and any(E2_NONE_RE.search(prose) and not E2_EARLIER_RE.search(prose) for prose, _rows in passages))
        if not done and not ran_none:
            out.append(("E2", end, "the report does not name the lane refs its namepreflight --evidence run used by branch and "
                        "sha (a line such as `lane refs: lane3 1a2b3c4d5e, lane4 6f7a8b9c0d, ...`, at the revision the "
                        "output was made)" + (" (its `lane refs` lines name none)" if passages else "")))
        else:
            # m7-harden7fix r1 (harden7 review P2 #4): every lane the refs name has its sha, and every open lane branch the brief
            # lists (this lane's own aside) is named
            missing = set().union(*(pn - pd for pn, pd, _c, _e in chosen))
            if missing:
                out.append(("E2", end, "the report's lane refs name " + ", ".join(sorted(missing)) + " without a sha: name "
                            "each lane ref by branch and sha (`lane4 6f7a8b9c0d`)"))
            if need - named:
                out.append(("E2", end, "the report's lane refs leave out the open lane branch(es) " + ", ".join(sorted(need - named))
                            + " that the brief lists: name every lane ref the run read by branch and sha"))
    for name in NAMING_LINTS:
        found = lint_result_lines(lines, name)
        # m7-harden7fix r1 (harden7 review P3, E3): a placeholder (`...`, `TBD`, `<result>`) is no result, and a lint has one
        real = [i for i in found if not E3_PLACEHOLDER_RE.match(lines[i - 1].split(":", 1)[1] if ":" in lines[i - 1] else "")]
        if not real:
            out.append(("E3", found[0] if found else end, f"the naming brief needs one result line for {name}: write `- {name}: "
                        "<its result>` (or say why it was not run)" + (", not a placeholder" if found else "") + "; one line "
                        "per lint, never two lints on one line"))
        # a bold label (`- **Formlint:** r1's lint output was not kept, ...`) heads prose: it is no second result line when a
        # plain one exists (m7-stgapply12fix r1 report, the false-positive sweep of m7-harden7fix r1). m7-harden8 r1 (harden7fix
        # review P3 #4): that is decided by the line's content, not its label: a bold line that states a result (`- **Formlint:**
        # 3 findings`) is a result line like any other
        elif len(dup := [i for i in found if not re.match(r"^[\s>_-]*\*\*", lines[i - 1])
                         or E3_RESULT_RE.search(lines[i - 1].split(":", 1)[1] if ":" in lines[i - 1] else "")] or found) > 1:
            out.append(("E3", dup[1], f"the report has {len(dup)} result lines for {name} (lines "
                        f"{', '.join(map(str, dup))}): keep exactly one, with its result or the reason it was not run"))
    fences = fenced_blocks(lines)
    for i, x in enumerate(lines, 1):
        if not FM_TOOL_RE.search(x) or FM_SUMMARY_RE.match(x.strip()) or any(s < i < s + body.count("\n") + 2
                                                                                 for s, body in fences):
            continue
        found_counts = list(FM_STATED_RE.finditer(x))
        stated = [int((m.group(1) or m.group(2)).replace(",", "")) for m in found_counts]
        if not stated:
            continue
        # m7-harden8 r1 (harden7fix review P3 #5): a count stated for a run (`2 findings at tip`, `BASE: 3 findings`) is matched
        # to the output labelled for that run (the attachment's name, or the line above the fenced block), never by count alone
        labels = run_labels(x, found_counts)
        near = "\n".join(lines[i - 1:i + 3])
        # m7-retrotool2 r1: an attachment's run is the one its record header or checked revision names against the review range
        # (`fakematch-head-<BASE sha>.txt` is BASE's run, not the tip's), else its file name's run word
        kept_l = [(c, att_label(p, body, tree, rng)) for p, body in att.items()
                  if p in near and (c := fakematch_count(body)) is not None]
        kept_l += [(c, fm_run(fm_label(next((y for y in reversed(lines[i:s - 1]) if y.strip()), ""))))
                   for s, body in fences if i < s <= i + 40 and (c := fakematch_count(body)) is not None]
        kept = [c for c, _l in kept_l]
        if not kept:
            out.append(("E4", i, f"the report states {stated[0]} FAKEMATCH finding(s) and retains no `tools/fakematch.py --check` "
                        "output to derive it from: paste the output in a fenced block below the line, or attach it under `.team/` "
                        "and name the file on the line"))
            continue
        # m7-harden7fix r1 (harden7 review P3, E4): every count on the line is bound to a retained output of its own (each
        # output stands for one stated count), not only the first
        bad = bind_counts(stated, labels, kept_l)
        if bad:
            out.append(("E4", i, f"the report states {', '.join(map(str, stated))} FAKEMATCH finding(s); its retained output(s) "
                        f"hold {', '.join(map(str, kept))}, none of them left for {', '.join(map(str, bad))}: state each count "
                        "the output of its own run gives, with that output retained"))
    return out


# --- [K1]-[K3] results against their retained run records (m7-retrotool2 r1, retro 2026-11-24 #2) ---------------------------
# The nouns a stated count of each check's result uses (`3 finding(s)`, `0 functions`, `2 hits`), as its own summary line does.
K_NOUN = {"fakematch": r"(?:FAKEMATCH\s+)?finding(?:\(s\)|s)?", "devicelint": r"finding(?:\(s\)|s)?",
          "formlint": r"functions?", "extentlint": r"hit(?:\(s\)|s)?", "xdeclcheck": r"mismatch(?:\(es\)|es)?",
          "tablecheck": r"mismatch(?:\(es\)|es)?", "reportlint": r"findings?|not accounted for",
          "namepreflight": r"rename(?:\(s\)|s)?", "namepreflight --evidence": r"rename(?:\(s\)|s)?",
          "make check": r"files", "farm": r"checks", "pytest": r"passed"}
K_SENTENCE_RE = re.compile(r"(?<=[\w)\]`'\"])\.\s+(?=[A-Z`(\[])")
K_EXIT_RE = re.compile(r"\bexit(?:\s+(?:code|status))?\s*[:=]?\s*(\d+)\b", re.I)


def k_tool(kind):
    """The word a report line uses for a check's tool: `make check`, `pc-functest FARM` (or farm), `fakematch`, ..."""
    return {"farm": r"farm|pc-functest", "make pc-check": r"pc-check", "make check": r"make check"}.get(
        kind, re.escape(kind.split()[0]))


def retained_results(text, lines, brief, tree, rng):
    """[K1]-[K3]: what a report line says about a run, against the retained output it names (tools/checksummary.py parses both
    the record header `checksummary run` writes and an older plain output).
      [K1] a lane-refs passage whose branch shas come from two different retained runs, none of which holds them all, or that
           differs from the recorded refs of the output it names;
      [K2] counts stated for BASE and tip that are the other run's (BASE and tip swapped);
      [K3] a stated count or exit status that its retained output contradicts (the output's summary line, its recorded exit).
    The fakematch count of a naming brief stays [E4]'s."""
    att = attachments(text, tree)
    parsed = {}
    for p, body in att.items():
        if p.endswith(".md"):
            continue
        o = checksummary.parse_output(p, body, tree, rng)
        if o["kind"]:
            parsed[p] = o
    if not parsed:
        return []
    out, fences = [], fenced_blocks(lines)
    in_fence = lambda i: any(st < i < st + body.count("\n") + 2 for st, body in fences)
    skip_fm = naming_brief(brief)
    for i, x in enumerate(lines, 1):
        if in_fence(i) or DIAG_PREFIX_RE.match(x) and re.search(r"reportlint(?:\.py)?`?\s*(?::\s*\[|\s+ack\b)", x):
            continue
        if not any(p in x for p in parsed):
            continue
        # a sentence is the unit: a count in another sentence of the line is about something else (the m7-stgsingle18fix2
        # report's "the same count as `.team/...txt` ... That is 59 renames": the sweep of m7-retrotool2 r1)
        for seg in K_SENTENCE_RE.split(x):
            out += k_segment(i, seg, parsed, skip_fm)
    return out + k_lane_refs(lines, parsed, in_fence)


def k_segment(i, x, parsed, skip_fm):
    """[K2]/[K3] findings of one sentence X of report line I."""
    out = []
    here = [(p, o) for p, o in parsed.items() if p in x]
    # the quoted command of a run is no result (`python3 -c "print('2 hit(s)')"`): its text is set aside before counting
    for _p, o in here:
        if o["command"]:
            x = x.replace(f"`{o['command']}`", "`command`")
    if here:
        for kind in dict.fromkeys(o["kind"] for _p, o in here):
            outs = [(p, o) for p, o in here if o["kind"] == kind]
            # m7-retrotool2fix r1 (retrotool2 review P2): the count noun is the kind's family (`pytest test_a test_b` counts
            # `passed`, as `pytest` does); a kind with no count noun (`make hygiene`, `git diff --check`) still has its recorded
            # exit status compared below, and a naming brief's fakematch count stays [E4]'s, its exit status not
            noun = K_NOUN.get("pytest" if kind.startswith("pytest ") else kind)
            if kind == "fakematch" and skip_fm:
                noun = None
            ms = list(re.finditer(rf"(?<![\w.])(\d[\d,]*)\s+(?:{noun})(?![\w(])", x)) if noun else []
            # the count inside a quoted summary line of the tool is the output's own text: it is compared like any other
            stated = [int(m.group(1).replace(",", "")) for m in ms]
            kept_l = [(o["count"], o["label"]) for _p, o in outs if o["count"] is not None]
            if stated and kept_l:
                labels = run_labels(x, ms)
                bad = bind_counts(stated, labels, kept_l)
                if bad:
                    swapped = {"base": "tip", "tip": "base"}
                    flip = [swapped.get(lab, lab) for lab in labels]
                    if any(labels) and not bind_counts(stated, flip, kept_l):
                        out.append(("K2", i, f"the line states {kind} counts " + ", ".join(
                            f"{c} at {lab or 'a run'}" for c, lab in zip(stated, labels)) + "; the retained outputs hold "
                            + ", ".join(f"{c} at {lab}" for c, lab in kept_l) + ": BASE and tip are swapped; state each "
                            "count its own run's output gives (paste `tools/checksummary.py summary`'s lines)"))
                    else:
                        out.append(("K3", i, f"the line states {', '.join(map(str, stated))} for {kind}; its retained output(s) "
                                    + ", ".join(f"`{p}` {o['count']}" for p, o in outs if o["count"] is not None)
                                    + f": none left for {', '.join(map(str, bad))}; state the count the output holds "
                                    "(paste `tools/checksummary.py summary`'s line)"))
            rec = [o for _p, o in outs if o["exit"] is not None]
            tool = re.search(rf"(?i)(?:{k_tool(kind)})", x)
            ex = [m for m in K_EXIT_RE.finditer(x) if tool and m.start() > tool.start()]
            if len(outs) == 1 and len(here) == 1 and rec and len(ex) == 1 and int(ex[0].group(1)) != rec[0]["exit"]:
                out.append(("K3", i, f"the line states exit {ex[0].group(1)} for {kind}; its retained output `{outs[0][0]}` "
                            f"recorded exit {rec[0]['exit']}: state the recorded exit status"))
            elif len(outs) == 1 and len(here) == 1 and rec and len(ex) == 1 and int(ex[0].group(1)) == 0 and \
                    exit0_failure(rec[0]):
                # m7-retrotool7 r1 (class 1): `exit 0` agrees with the record's exit, not with its result line (or, since
                # m7-checksumjob1fix1, with a record that failed closed)
                out.append(("K3", i, f"the line states exit 0 for {kind}; its retained output `{outs[0][0]}` recorded exit 0, "
                            f"but {exit0_failure(rec[0])}: state the result the output's line gives"))
    if len(here) > 1:
        # m7-retrotool4 r1 (retrotool2 review P2 #1): a sentence naming several outputs binds each stated exit status to the
        # output named last before it (`both`/`all`/`each exit N`: to every one), whatever their kinds and counts
        pos = sorted((m.start(), p, o) for p, o in here for m in re.finditer(re.escape(p), x))
        for m in K_EXIT_RE.finditer(x):
            every = re.search(r"\b(?:both|all|each)(?:\s+\w+)?\s+$", x[:m.start()], re.I)
            before = [t for t in pos if t[0] < m.start()]
            targets = list({p: o for _s, p, o in pos}.items()) if every else [(before[-1][1], before[-1][2])] if before else []
            for p, o in targets:
                if o["exit"] is not None and int(m.group(1)) != o["exit"]:
                    out.append(("K3", i, f"the line states exit {m.group(1)} for `{p}`; that retained output recorded exit "
                                f"{o['exit']}: state the recorded exit status"))
                elif int(m.group(1)) == 0 and exit0_failure(o):
                    # m7-retrotool7fix r1 (retrotool7 review P2): `exit 0` bound to one of several cited outputs agrees with
                    # that output's recorded exit, not with its result line (the single-output check above, for each target)
                    out.append(("K3", i, f"the line states exit 0 for `{p}`; that retained output recorded exit 0, but "
                                f"{exit0_failure(o)}: state the result the output's line gives"))
    return out


def k_lane_refs(lines, parsed, in_fence):
    """[K1]: each lane-refs passage of the report holds the refs of one retained run (and of the output it names)."""
    out = []
    runs = {p: o["lane_refs"] for p, o in parsed.items() if o["lane_refs"]}
    if runs:
        lanes = set().union(*runs.values())
        alt = "|".join(sorted((re.escape(n) for n in lanes), key=len, reverse=True))
        pair_re = re.compile(rf"(?<![\w/.~-])({alt})(?:['’]s)?`?\s*(?:@|=|:|\bat\b)?\s*`?([0-9a-f]{{7,40}})\b")
        agree = lambda a, b: len(min(a, b, key=len)) >= 7 and (a.startswith(b) or b.startswith(a))
        k = 0
        while k < len(lines):
            x = lines[k]
            if in_fence(k + 1) or not re.search(r"lane refs?\b", x, re.I):
                k += 1
                continue
            j = k + 1
            while j < len(lines) and lines[j].strip() and not re.match(r"\s*(?:[-*]\s|#+\s|\d+\.\s|```|\|)", lines[j]):
                j += 1
            passage = " ".join(y.strip() for y in lines[k:j])
            line_no, k = k + 1, j
            if E2_EARLIER_RE.search(passage) and not E2_CURRENT_RE.search(passage):
                continue
            pairs = {}
            for b, sha in pair_re.findall(re.sub(r"`([^`\n]*)`", lambda m: m.group(0) if not re.search(r"\s", m.group(1).strip())
                                                  or re.search(r"lane refs?\b", m.group(1), re.I) else " ", passage)):
                pairs.setdefault(b, sha)
            if not pairs:
                continue
            named = [p for p in runs if p in passage]
            for p in named:
                diff = [f"{b} {s[:10]} (recorded {runs[p][b][:10]})" for b, s in pairs.items() if b in runs[p]
                        and not agree(s, runs[p][b])]
                if diff:
                    out.append(("K1", line_no, f"the lane refs name {', '.join(diff)}, not the refs its output `{p}` recorded: "
                                "paste the refs of the run that output is (`tools/checksummary.py summary`)"))
            if named:
                continue
            held = {b: [p for p, r in runs.items() if b in r and agree(s, r[b])] for b, s in pairs.items()}
            known = {b: ps for b, ps in held.items() if any(b in r for r in runs.values())}
            if len(known) > 1 and all(known.values()) and not set.intersection(*(set(ps) for ps in known.values())):
                out.append(("K1", line_no, "the lane refs come from different runs: " + "; ".join(
                    f"{b} {pairs[b][:10]} is `{ps[0]}`'s" for b, ps in sorted(known.items())) + "; no one retained run "
                    "holds them all: name the refs of the one run the result is (`tools/checksummary.py summary`)"))
    return out


# --- [K4] [U1] [U2] [F1] unsupported results and claims (m7-retrotool4 r1, retro 2026-11-25 #3) -----------------------------
# K4: a retained run's non-zero exit (or failed-closed run) the report never states, with or without a count (retrotool2 review
# P2 #1); U1: a PASS claim for a check whose retained run at the tip is missing or did not pass, in the report and in the doc
# lines the range added that name the task (m7-stgfamsw1 r1 review P2 #1); U2: a commit chronology (`A precedes B`, `A, then B`,
# `A first`) that git's history contradicts (m7-mainname29 r1 review P3 #2); F1: a brief that requires a farm check, and no
# passing farm run of the tip (or of a commit with the tip's tree) in the evidence (m7-maincopy1 r1 review P2 #1). A memory cap
# that was not set is checksummary's `failed closed` (m7-parpytest1 r1 review P2 #2): no pass for K4 and U1. What these rules
# cannot check is returned as an unchecked note (printed `reportlint: unchecked [RULE] ...`), never as a pass.
U_KNOWN = ("make check", "make pc-check", "make hygiene", "git diff --check", "farm", "make pc-test-quick-farm",
           "make mergetests-range", "formlint", "devicelint", "extentlint", "xdeclcheck", "tablecheck", "claimslint",
           "branchclash", "fakematch")
U_BARE = [(re.compile(r"\bmake check\b"), "make check"),
          (re.compile(r"(?<![\w/.-])(?:make )?pc-check\b(?!-)"), "make pc-check"),
          (re.compile(r"(?<![\w/.-])(?:make )?hygiene\b(?!-)"), "make hygiene"),
          (re.compile(r"\bgit diff --check\b"), "git diff --check"),
          (re.compile(r"(?<![\w/.-])(?:make )?pc-(?:san-)?test-farm\b|\bfarm (?:test|run)s?\b|\bpc-functest FARM\b(?! QUICK)"), "farm"),
          (re.compile(r"(?<![\w/.-])(?:make )?mergetests(?:-range)?\b"), "make mergetests-range"),
          (re.compile(r"(?<![\w/.-])(?:tools/)?(formlint|devicelint|extentlint|xdeclcheck|tablecheck|claimslint|branchclash|fakematch)"
                      r"(?:\.py)?(?![\w-])"), None),
          (re.compile(r"(?<![\w/.-])(?:tests/)?(test_\w+)\.py\b"), "pytest")]
U_PASS_RE = re.compile(r"\b(?:PASS(?:ED|ES)?|[Pp]ass(?:es|ed)|[Gg]reen|[Cc]lean|OK)\b|(?<![\w.,])0 (?:findings?|finding\(s\)|hits?|"
                       r"hit\(s\)|mismatch(?:es|\(es\))?)(?![\w(])|\bbyte-identical\b|\bno diagnostics\b|\bno output\b")
U_NEG_RE = re.compile(r"\b(?:not|no|never|nor|without|isn't|wasn't|cannot)\s+(?:\w+\s+){0,2}$", re.I)
U_FAIL_RE = re.compile(r"\bFAIL(?:ED|S)?\b|\bfail(?:ed|s|ing)?\b|\bnon-zero\b|\brefus|\bfailed[- ]closed\b|\bFAILED CLOSED\b"
                       r"|\bNO VERDICT\b|\bUNRESOLVED\b|\bINCONCLUSIVE\b", re.I)
U_SPLIT_RE = re.compile(r"(?<=[\w)\]`'\"])\.\s+(?=[A-Z`(\[])|;\s+|\s\|\s|^\||\|$")
U_JOIN_RE = re.compile(r"^[\s,/&`*]*(?:(?:and|or|plus|then)\b)?[\s,/&`*]*$")
U_BASE_RE = re.compile(r"\bBASE\b|\bat base\b")


def u_run_label(near):
    """Range endpoints describe inputs, rather than the revision that ran a check."""
    near = re.sub(r"(--range`?\s+`?|\bfrom\s+`?)BASE\b", r"\1", near)
    near = re.sub(r"\bBASE=", " ", near)
    near = re.sub(r"`[^`\n]*`", " ", near)
    return "base" if U_BASE_RE.search(near) else "tip"


K4_FINDING_KINDS = ("fakematch", "devicelint", "extentlint", "xdeclcheck", "tablecheck", "reportlint")


def u_mentions(seg):
    """[(start, end, kind)] of the checks sentence SEG names: a backticked command (`tools/fakematch.py --check --range`), or
    a check's bare name (make check, pc-check, hygiene, the lints, a farm test, a test file). A backticked span that is a
    tool's own summary line is its result, not a mention."""
    out, blank = [], list(seg)
    for m in re.finditer(r"`([^`\n]+)`", seg):
        span = m.group(1).strip()
        for k in range(m.start(), m.end()):
            blank[k] = " "
        if checksummary.summary_lines(span):
            continue
        if not re.match(r"(?:\.venv/bin/python\s+|python3?\s+|nice\s+)?(?:make|git|tools/|tests/|pytest|\S+\.py\b)", span):
            continue
        try:
            kind = checksummary.check_name(checksummary.kind_of_command(span))
        except ValueError:
            continue
        if kind in U_KNOWN or (kind or "").startswith("pytest "):
            out.append((m.start(), m.end(), kind))
    text = "".join(blank)
    for pat, kind in U_BARE:
        for m in pat.finditer(text):
            k = kind or m.group(1)
            if kind == "pytest":
                k = f"pytest {m.group(1)}"
            if not any(a <= m.start() < b for a, b, _k in out):
                out.append((m.start(), m.end(), k))
    return sorted(out)


def u_pass_claims(seg):
    """[(kind, 'base'|'tip', the claim's words)] SEG makes: a pass word (PASS, passes, green, clean, OK, 0 findings,
    byte-identical, no output) after a check's mention (or a run of mentions joined by and / commas), before the next one,
    not negated and with no failure word before it."""
    ms, out = u_mentions(seg), []
    groups = []
    for a, b, k in ms:
        if groups and U_JOIN_RE.match(seg[groups[-1][1]:a]):
            groups[-1] = (groups[-1][0], b, groups[-1][2] + [k])
        else:
            groups.append((a, b, [k]))
    for gi, (a, b, kinds) in enumerate(groups):
        end = groups[gi + 1][0] if gi + 1 < len(groups) else len(seg)
        window = seg[b:min(end, b + 90)]
        m = U_PASS_RE.search(window)
        if not m or U_NEG_RE.search(window[:m.start()]) or U_FAIL_RE.search(window[:m.start()]):
            continue
        near = seg[b:b + m.end() + 25]
        label = u_run_label(near)
        for k in kinds:
            if k != "reportlint":
                out.append((k, label, seg[a:b + m.end()].strip()))
    return out


def task_stem_of(text, report_path):
    """The task's file stem (`m7-x-r1`): the report's file name (`<stem>-report.md`), else its heading (`# m7-x r1 ...`)."""
    if report_path and Path(report_path).name.endswith("-report.md"):
        return Path(report_path).name[:-len("-report.md")]
    m = re.search(r"^#\s+(?:Task\s+)?(m7-[A-Za-z0-9-]+?)(?:\s+\(attempt\s+|\s+|-)(r\d+)\b", text, re.M)
    return f"{m.group(1)}-{m.group(2)}" if m else None


def retained_gate(path, body, tree, rng):
    o = checksummary.parse_output(path, body, tree, rng)
    try:
        argv = shlex.split(o.get("command") or "")
    except ValueError:
        return o
    if "tools/ci_local.sh" not in argv or "--rev" not in argv:
        return o
    i = argv.index("--rev")
    asked = git(tree, "rev-parse", "--verify", "--quiet", argv[i + 1] + "^{commit}") if i + 1 < len(argv) else None
    last = next((x.strip() for x in reversed(body.splitlines()) if x.strip()), "")
    result = re.match(r"ci_local: ([0-9a-f]{7,40}): PASS \(([^)]+)\)", last)
    if asked and result and same_rev(tree, asked, result[1]) and "clean tree" in result[2] and o["exit"] == 0 and not o["failed_closed"]:
        o.update(rev=asked, rev_from="ci_local requested and passed revision", line=last)
        o["ci_farm"] = bool(re.search(r"\bpc-(?:san-)?test-farm\b", result[2]))
    return o


class Runs:
    """The task's retained runs (tools/checksummary.py: `.team/<stem>-*` and every `.team/` output the report names), parsed
    once, with the tip they are judged against."""

    def __init__(self, tree, stem, text, rng, head):
        self.tree, self.head, self.rng = tree, head, rng
        files = checksummary.retained_files(tree, stem, text) if tree and stem else []
        named = attachments(text, tree)
        seen, self.outs = set(), []
        for p in files:
            key = str(Path(p).resolve())
            if key not in seen:
                seen.add(key)
                o = retained_gate(p, Path(p).read_text(errors="replace"), tree, rng)
                if o["kind"]:
                    self.outs.append(o)
        for p, body in named.items():
            q = pathroot.expand(p) if p.startswith(("/", "~")) else Path(tree) / p if tree else Path(p)
            key = str(q.resolve()) if q.exists() else p
            if p.endswith(".md") or key in seen:
                continue
            seen.add(key)
            o = retained_gate(p, body, tree, rng)
            if o["kind"]:
                self.outs.append(o)
        # the retained-run rule (retro 2026-11-24 #2) holds for a task that keeps recorded runs: a PASS with no run is then a
        # finding; before it (no record header anywhere), unchecked
        self.recorded = any(o["recorded"] for o in self.outs)
        self._trees = {}
        self.gate_rulings(text)
        # m7-checksumjob1 r1: an MJS job record (`checksummary.py record`) backs a PASS like a `run` record, unless it ran at a
        # revision the tip does not contain (or names none): then it is no pass ([U1], [K4])
        for o in self.outs:
            why = checksummary.mjs_foreign(tree, o, head)
            if why:
                o["mjs_foreign"] = why
                o["failed_closed"] = o["failed_closed"] or why

    def gate_rulings(self, text):
        """m7-gatesteps20a: a retained record of a step that passed inside a tip gate red only by accepted steps (its
        `# gate red steps:`, written by checksummary after gate_red_steps proved the job) fails closed like every record of a
        failed job, unless the job ran at exactly the reviewed tip (the range's end, else HEAD; no ancestor, no equal tree) and
        the report quotes the orchestrator's ruling for EACH red step of THAT job in gateresult.RULING_FORM, on a line of
        its own outside fences. Then it is a pass for [U1], [H7], [H8] and [H11]. Without that it stays failed closed and its
        reason names the red steps still unruled, the form, and each `Gate ruling:` line that does not fit."""
        marked = [o for o in self.outs if o.get("gate_red")]
        if not marked:
            return
        lines = report_lines(text)
        fences = fenced_blocks(lines)
        fenced = lambda i: any(st < i < st + body.count("\n") + 2 for st, body in fences)
        good, bad = checksummary.gateresult.ruling_lines(["" if fenced(i) else x for i, x in enumerate(lines, 1)])
        tip = self.rng[1] if self.rng and self.rng[1] else self.head
        tip = (checksummary.resolve(self.tree, tip) or tip) if tip and self.tree else tip
        for o in marked:
            rev = (checksummary.resolve(self.tree, o["rev"]) or o["rev"]) if o.get("rev") and self.tree else o.get("rev")
            missing = [s for s in o["gate_red"] if (o["mjs_job"], s) not in good]
            if not tip or rev != tip:
                o["failed_closed"] += (f"; and the job ran at {str(rev)[:10]}, not exactly the reviewed tip {str(tip)[:10]}: "
                                       "no ruling counts it")
            elif missing:
                o["failed_closed"] += ("; not quoted for this job: " + ", ".join(f"step {s}" for s in missing)
                                       + "".join(f"; the `Gate ruling:` line {i} counts for nothing: {why}" for i, why in bad))
            else:
                o["gate_ruled"] = {s: good[(o["mjs_job"], s)] for s in o["gate_red"]}
                o["failed_closed"] = o.get("closed_else")

    def tree_of(self, rev):
        if rev not in self._trees:
            self._trees[rev] = git(self.tree, "rev-parse", "--verify", "--quiet", f"{rev}^{{tree}}") if self.tree else None
        return self._trees[rev]

    def at(self, o, label):
        """True when output O is a run of the tip (its revision, or a commit with the tip's tree), or of BASE for LABEL base."""
        if label == "base":
            return o["label"] == "base" or bool(self.rng and o["rev"] and same_rev(self.tree, o["rev"], self.rng[0]))
        if not o["rev"] or not self.head:
            return False
        if same_rev(self.tree, o["rev"], self.head):
            return True
        t = self.tree_of(o["rev"])
        return bool(t) and t == self.tree_of(self.head)

    def of(self, kind):
        return [o for o in self.outs if checksummary.covers(kind, o["kind"])]



# --- [H7]-[H10] tip gates and run notes (m7-retrotool22 r1: retro 2026-12-06 #1 #2, retro 2026-12-05 #2b/c #3) -------------
# [H8] and [H9] accept no `reportlint ack` (retro 2026-12-05 #2: a missing per-commit or tip `make check` is a hard failure).
NO_ACK_RULES = frozenset({"H8", "H9", "H11", "H13"})
MERGETESTS_INPUTS = ("config/", "tests/")          # docs/lane-rules.md [C7]


def _at_tip(runs, rev, tip):
    """True when a run at REV is a run of TIP: the same commit or a commit with its tree. No ancestor stands in, not even one
    whose difference to TIP is the claim release (orchestrator ruling 2026-12-07 03:3x, STRICT: CLAUDE.md rule 3 / RETRO-Q1
    exempt the documents-only commit, never the tip; m7-retrotool22fix1)."""
    return same_rev(runs.tree, rev, tip) or bool(runs.tree_of(rev) and runs.tree_of(rev) == runs.tree_of(tip))


def _finished(o):
    """A run that ended with an exit status: a failing run counts (its failures are [X2]'s), a failed-closed one does not,
    except a job MJS marked `failed` because it exited non-zero (that is its result, not a lost one)."""
    if o.get("exit") is None:
        return False
    why = o.get("failed_closed")
    return not why or (o["exit"] != 0 and bool(re.match(r"MJS job \S+ is failed \(recorded exit", str(why))))


def _clean_tip_runs(runs, kind, tip, passed=True):
    """The task's retained runs of KIND at TIP (its revision or a commit with its tree), clean, that passed; with PASSED false,
    every such run that finished with an exit status and did not fail closed (its failures are [X2]'s to weigh)."""
    def ok(o):
        if passed:
            return u_passed(o) is True
        return _finished(o)
    return [o for o in runs.of(kind) if ok(o) and o.get("dirty") in (None, "0") and o.get("rev") and _at_tip(runs, o["rev"], tip)]


H7_COUNTS_RE = re.compile(r"\b\d+ (?:passed|failed|test files? passed)\b|\bPASS(?:ED)?\b", re.I)
# a clause that says the run did not happen: `not run`, `skipped` (not pytest's `3 skipped`), `missing`, `pending`, an MJS GAP
H7_NOT_RUN_RE = re.compile(r"\bnot (?:yet )?(?:run|retained|finished|started|submitted|done)\b|\bdid(?:n't| not) run\b|\bno run\b"
                           r"|(?<!\d )\bskipped\b|\bmissing\b|\bpending\b|\bto be run\b|\bwill run\b|\bMJS GAP\b"
                           r"|\bTODO\b", re.I)
H7_CLAUSE_RE = re.compile(r";\s+|\s\|\s|(?<=[\w)\]`'\"])\.\s+(?=[A-Z`(\[])")
H7_RANGE_RE = re.compile(r"[0-9a-f]{7,40}\.\.[0-9a-f]{7,40}|\bBASE=`?[0-9a-f]{7,40}")      # inputs, not the run's revision


def _mergetests_line_revs(tree, lines):
    """The revisions report lines bind to an executed mergetests run ([H7]; a failing run counts as run, its failures are
    [X2]'s). A line is cut into clauses (`;`, ` | `, a sentence end); a clause counts when it names one SHA, mentions
    mergetests, and its result (counts or PASS) follows that mention before any other check's mention; a clause that says
    the run did not happen (`not run`, `skipped`, `missing`, an MJS GAP, ...) or negates the mention counts for nothing. So a
    pytest count on the same line never stands in (m7-retrotool22 r1 review P2 #2)."""
    found = set()
    for x in lines:
        if not re.search(r"\bmergetests\b", x):
            continue
        for clause in H7_CLAUSE_RE.split(x):
            ms = u_mentions(clause)
            for j, (a, b, k) in enumerate(ms):
                if k != "make mergetests-range" or U_NEG_RE.search(clause[max(0, a - 40):a]):
                    continue
                end = ms[j + 1][0] if j + 1 < len(ms) else len(clause)
                result = clause[b:end]
                if H7_NOT_RUN_RE.search(clause[:a] + " " + result) or not H7_COUNTS_RE.search(result):
                    continue
                shas = list(dict.fromkeys(reportaudit.SHA.findall(H7_RANGE_RE.sub(" ", clause))))
                if len(shas) == 1:
                    rev = checksummary.resolve(tree, shas[0])
                    if rev:
                        found.add(rev)
                break
    return found


def _seen(runs, kind, revs):
    shown = [f"`{u_name(runs.tree, o)}` at {(o['rev'] or 'no revision')[:10]}" for o in runs.of(kind)[:3]]
    shown += [f"a report line at {r[:10]}" for r in sorted(revs)[:3]]
    return ", ".join(shown) if shown else "none"


def tip_gates(tree, base, tip, lines, runs, line):
    """[H7] (retro 2026-12-06 #1, docs/lane-rules.md [C7]): a range that changes a path under `config/` or `tests/` needs a
    `make mergetests-range` run of the tip (finished, not failed closed: whether its failures are carried from BASE is [X2]'s
    check); a pytest run of single test files never stands in. [H8] (retro 2026-12-06
    #2): a range that changes a `make check` input (`reportaudit.covered`) needs a passing `make check` at the tip; a run of an
    earlier commit is no evidence for the tip. Both read the task's retained runs (tools/checksummary.py records and the `.team/`
    outputs the report names) and, as [H1] does, a report line binding one SHA to a result. A range of documents only
    (RETRO-Q1, user 2026-12-04: no path `covered()` accepts) changes neither set. LINES are the report lines with fences and
    quoted diagnostics blanked."""
    at = tip                     # the report's tip (its review range's); a HEAD moved past it is [T1]/[T2]'s finding
    paths = reportaudit.git(tree, "diff", "--name-only", comparison_base(tree, base, tip), tip).splitlines()
    out = []
    for rule, kind, passed, wanted, what, fix in (
            ("H7", "make mergetests-range", False, [p for p in paths if p.startswith(MERGETESTS_INPUTS)],
             "path(s) under config/ or tests/",
             "a pytest run of single test files never stands in (docs/lane-rules.md [C7]): run `make mergetests-range "
             "BASE=<BASE>` in MJS at the tip and retain it (`tools/checksummary.py record`)"),
            ("H8", "make check", True, [p for p in paths if reportaudit.covered(p)], "make-check input(s)",
             "a run of an earlier commit is no evidence for the tip: run `make check` in MJS at the tip and retain it "
             "(`tools/checksummary.py record`); no ack accepted")):
        if not wanted or _clean_tip_runs(runs, kind, at, passed):
            continue
        revs = reportaudit.evidence_revisions(tree, lines, kind) if passed else _mergetests_line_revs(tree, lines)
        if any(_at_tip(runs, r, at) for r in revs):
            continue
        # m7-gatesteps20a: a passed step of a gate red only by accepted steps: say which ruling line would count it
        ruled = next((f"; or `{u_name(runs.tree, o)}`: {o['failed_closed']}" for o in runs.of(kind)
                      if o.get("gate_red") and o.get("failed_closed")), "")
        out.append((rule, line, f"the range changes {len(wanted)} {what} (`{wanted[0]}`{', ...' if len(wanted) > 1 else ''}), "
                    f"but no {'passing' if passed else 'finished'} `{kind}` run is of the tip {at[:10]} (seen: "
                    f"{_seen(runs, kind, revs)}); {fix}{ruled}"))
    return out


H9_GAP_RE = re.compile(r"(?<!MJS )\bGap:|\bno per[- ]commit (?:`?make[- ]check`? )?(?:MJS )?(?:job|run|check)s?\b", re.I)
# Match the check, not a later pipeline after a command separator. Include
# project scripts even when a new lint has no checksummary alias yet.
H9_PIPE_RE = re.compile(
    r"\b(?P<check>make[ \t]+[\w.-]+|git diff --check|pytest|ninja|(?:tools/|tests/)[\w./-]+\.py"
    r"|[\w-]+(?:lint|check)(?:\.py)?|(?:branchclash|fakematch|namepreflight|mergepreflight|commitgate|statecmp|reportaudit)"
    r"(?:\.py)?|hygiene|mergetests(?:-range)?|pc-(?:san-)?test(?:-quick)?|(?:pc-)?functests?)\b"
    r"|(?<!\\)(?:&&|\|\||[;\n|])")
# a shell option that sets pipefail: `set -o pipefail`, `set -euo pipefail`, `bash -o pipefail`, `bash -eo pipefail -c`;
# `set +o pipefail` (or `+euo`) clears it again
H9_OPT_RE = re.compile(r"(?<![\w-])(?:set|bash|sh|zsh)\s+(?:-[A-Za-z]+\s+)*([-+])[A-Za-z]*o\s+pipefail\b")
# a PIPESTATUS read that passes the check's status on: `exit ${PIPESTATUS[0]}`, `(( PIPESTATUS[0] == 0 ))`,
# `[ "${PIPESTATUS[0]}" -eq 0 ]`, `test ${PIPESTATUS[0]} = 0`; only forms that fail when the check failed (no `!=`, `-ne`
# or leading `!`: they succeed exactly then; m7-retrotool22fix1 r1 review P2 #1), and the read must be the whole next command
H9_PIPESTATUS_RE = (r"^\s*(?:(?:\bexit|\breturn)\s+\"?\$\{{PIPESTATUS\[{n}\]\}}\"?"
                    r"|\(\(\s*\$?\{{?PIPESTATUS\[{n}\]\}}?\s*==\s*0\s*\)\)"
                    r"|(?:\[\[?|\btest)\s+\"?\$\{{PIPESTATUS\[{n}\]\}}\"?\s+(?:-eq|==?)\s+\"?0\"?(?:\s*\]\]?)?)\s*$")


def _quote_scopes(text):
    """For each position of TEXT, the stack of open quotes it sits in, as a tuple of their start positions: a quote of the
    other kind inside a quoted region opens a nested one (a shell started inside, e.g. `ssh h 'bash -c "..."'`), a backslash
    escapes the next character outside single quotes, a `#` comment outside quotes opens none. A position in one quoted region is in another shell than one outside
    it when that region is a `bash -c` script."""
    stack, kinds, out, i = [], [], [], 0
    while i < len(text):
        c = text[i]
        out.append(tuple(stack))
        if c == "\\" and (not kinds or kinds[-1] != "'") and i + 1 < len(text):
            out.append(tuple(stack))
            i += 2
            continue
        if c == "#" and not kinds and (i == 0 or text[i - 1] in " \t\n;"):   # a comment: `# don't` opens no quote
            end = text.find("\n", i)
            end = len(text) if end < 0 else end
            out.extend(tuple(stack) for _ in range(end - i - 1))
            i = end
            continue
        if c in "'\"":
            if kinds and kinds[-1] == c:
                stack.pop(), kinds.pop()
            else:
                stack.append(i), kinds.append(c)
        i += 1
    out.append(tuple(stack))
    return out


def _pipefail_on(text, pos, scopes=None):
    """Whether TEXT has pipefail set at POS: the last enabling (`-o`) or disabling (`+o`) option before POS that reaches POS's
    shell decides (m7-retrotool22fix1 r1 review P3 #2). A `set` option reaches only positions of its own shell (the same quote
    stack: a parent's option does not reach a `bash -c` script, nor a child script's option the parent); a `bash -o
    pipefail` option reaches only the script that shell runs, a quoted region opened in the same command right after it."""
    scopes = scopes or _quote_scopes(text)
    at = scopes[pos]
    state = False
    for m in H9_OPT_RE.finditer(text, 0, pos):
        own = scopes[m.start()]
        if m.group(0).startswith("set"):
            hit = own == at
        else:
            hit = (len(at) == len(own) + 1 and at[:-1] == own and at[-1] >= m.end()
                   and not re.search(r"[;\n&|]", text[m.end():at[-1]]))
        if hit:
            state = m.group(1) == "-"
    return state


def _unsafe_pipes(text):
    """The start and name of each check pipeline in TEXT (one shell span, or a fenced block read as one script) whose status is
    not the check's: pipefail is not set before it (an option after it, or one cleared again with `set +o pipefail`, does
    not count), and the next command does not pass `${PIPESTATUS[i]}` (i: the check's place in the pipeline) on
    (m7-retrotool22 r1 review P2 #3)."""
    out = []
    scopes = _quote_scopes(text)
    checks = {}
    for token in H9_PIPE_RE.finditer(text):
        scope = scopes[token.start()]
        if token["check"]:
            checks.setdefault(scope, token)
            continue
        # A quoted argument's pipe cannot consume its parent's check. A child
        # command can itself be piped in the parent (bash -c 'make check' | tail).
        candidates = [checks.pop(s) for s in list(checks) if s[:len(scope)] == scope]
        if token[0] != "|" or not candidates or _pipefail_on(text, token.start(), scopes):
            continue
        m = candidates[0]
        cmd_start = max(text.rfind(c, 0, m.start()) for c in (";", "\n", "&&", "||", "'", '"', "(", "{"))
        index = len(re.findall(r"(?<!\|)\|(?!\|)", text[cmd_start + 1:m.start()]))
        tail = text[token.end():]
        stop = re.search(r";|\n|&&|\|\||'|\"(?!\$)", tail)
        following = tail[stop.end():] if stop else ""
        parts = re.split(r"(;|\n|&&|\|\|)", following, maxsplit=1)
        nxt = parts[0]
        rescued = len(parts) > 1 and parts[1] == "||"    # `(( ... == 0 )) || true` succeeds whatever the check did
        if stop and not rescued and re.search(H9_PIPESTATUS_RE.format(n=index), nxt.rstrip("'\"")):
            continue
        out.append((m.start(), m["check"]))
    return out


def make_check_notes(lines, fences, in_fence):
    """[H9] (retro 2026-12-05 #2 (b) (c), no ack accepted): a make-check row that admits a gap (`Gap:`, `no per-commit job`),
    and a cited check command piped (`make check | tail`) without pipefail set before the pipeline (or a next command
    passing `${PIPESTATUS[i]}` on): the pipe's status is the last command's, so the result is no evidence. LINES are raw; a
    fenced block is read as one script (an option before the pipe covers it; a later `set +o pipefail` clears it)."""
    out = []
    for i, raw in enumerate(lines, 1):
        if in_fence(i):
            continue
        x = diagnostic_cut(raw)
        m = H9_GAP_RE.search(x) if re.search(r"\bmake check\b", x) else None
        if m:
            out.append(("H9", i, f"a `make check` row admits a gap (`{m.group(0)}`): a missing per-commit or tip `make check` "
                        "is a hard failure (retro 2026-12-05 #2, no ack accepted): run the missing check in MJS at that "
                        "commit's SHA and cite it, or stop with STATUS: BLOCKED"))
        for span in re.findall(r"`([^`\n]+)`", x):
            unsafe = _unsafe_pipes(span)
            if unsafe:
                out.append(("H9", i, f"the cited command `{span[:80]}` pipes `{unsafe[0][1]}` without `pipefail` set before the "
                            "pipeline: its status is the last command's, so a red check reads as exit 0 (retro 2026-12-05 "
                            "#2 (c), no ack accepted): run it with `set -o pipefail` first (or unpiped) and cite that run"))
                break
    for start, body in fences:
        for pos, check in _unsafe_pipes(body):
            k = start + 1 + body.count("\n", 0, pos)
            x = body.split("\n")[k - start - 1]
            out.append(("H9", k, f"the fenced command `{x.strip()[:80]}` pipes `{check}` without `pipefail` set before "
                        "it: its status is the last command's (retro 2026-12-05 #2 (c), no ack accepted): run it with "
                        "`set -o pipefail` first (or unpiped) and cite that run"))
    return out


H10_RE = re.compile(r"\bin (?:the|my|this|your|its) (?:own )?pane\b|\blocally\b|\blocal (?:run|process)\b"
                    r"|\bdirect(?:ly)?\b(?!\s+(?:casts?|calls?|access|reads?|writes?|pointers?|fields?|members?|loads?|stores?"
                    r"|index|jumps?|branch(?:es)?|children|parent|use)\b)", re.I)
H10_NEG_RE = re.compile(r"\b(?:not|never|no|nor|none|nothing|without|instead of|rather than|than)\s+(?:\w+\s+){0,2}$", re.I)
# what is shown in the pane is no run there: `the reply in the pane`, `output in the pane`
H10_SHOWN_RE = re.compile(r"\b(?:reply|replies|output|message|answer|note|line|result|text|prompt|printed|shown|pasted)\s+$", re.I)
# an MJS client call (a submit, a wait, `commitgate.py --collect-only`, `checksummary.py record`) belongs in the pane
H10_CLIENT_RE = re.compile(r"\bMJS client\b|--collect-only\b", re.I)
H10_TOOLS_RE = re.compile(r"(?<![\w/.-])(?:tools/)?(reportlint|namepreflight|branchclash|commitgate|mergepreflight)(?:\.py)?"
                          r"(?![\w-])")
H10_GAP_RE = re.compile(r"\bMJS GAP\b", re.I)
# SESSLOG-Q1 (user 2026-12-07 22:0x) + CLAIMEDIT-Q1 (12-08 00:0x): the named two-entry exception list to "every job through
# MJS" (docs/lane-rules.md "Pane exceptions"): the report lint, and the claim-row edit `claimslint --add` / `--release`. Every
# other claimslint mode (the plain check, `--range`, `--stale`, `--archive`, ...) and every other check stays an MJS job.
H10_PANE_OK = {"reportlint"}
H10_CLAIM_EDIT_RE = re.compile(r"(?<![\w-])--(?:add|release)\b")
H10_CLAIM_OTHER_RE = re.compile(r"(?<![\w-])--(?:range|stale|archive|staged(?:-coverage)?|ours|servbot)\b")


def _pane_exception(kind, row):
    """[H10] SESSLOG-Q1 / CLAIMEDIT-Q1: True when a pane run of check KIND on ROW is one of the two named exceptions."""
    k = kind.lower()
    if k in H10_PANE_OK:
        return True
    return k == "claimslint" and bool(H10_CLAIM_EDIT_RE.search(row)) and not H10_CLAIM_OTHER_RE.search(row)
# the suites a check row may name bare (m7-retrotool22 r1 review P2 #4): `pytest: 3 passed`, `make pc-test`, `pc-san-test`,
# `pc-test-quick`, a functest batch, `release-check`, the lints u_mentions has no bare name for
H10_SUITES_RE = re.compile(r"(?<![\w/.-])(?:make\s+)?(pytest|pc-(?:san-)?test(?:-quick)?|pc-functests?|functests?|release-check"
                           r"|routelint|statecmp|reportaudit|recipelint)(?:\.py)?(?![\w-])", re.I)


def _check_words(kind):
    """The words an `MJS GAP:` line may name check KIND by: its name, and its last word (`mergetests-range`, `test_x`)."""
    words = {kind.lower()}
    last = kind.split()[-1].lower()
    if not last.startswith("-"):
        words.add(last)
    return words


def pane_runs(lines, in_fence):
    """[H10] (retro 2026-12-05 #3): a check row that says the check ran "in the pane", "locally" or "direct(ly)" (not negated)
    while no `MJS GAP` line of the report names that check: every check runs as an MJS job (user 2026-12-02 16:5x); one MJS
    cannot run is reported on an `MJS GAP:` line, never run in the pane. The two named pane exceptions (SESSLOG-Q1, CLAIMEDIT-Q1:
    the report lint and `claimslint --add` / `--release`) are no finding."""
    rows = [diagnostic_cut(x) if not in_fence(i) else "" for i, x in enumerate(lines, 1)]
    gaps = " \n".join(x.lower() for x in rows if H10_GAP_RE.search(x))
    out = []
    for i, x in enumerate(rows, 1):
        if not x or H10_GAP_RE.search(x) or H10_CLIENT_RE.search(x):
            continue
        hit = next((m for m in H10_RE.finditer(x) if not H10_NEG_RE.search(x[max(0, m.start() - 60):m.start()])
                    and not H10_SHOWN_RE.search(x[max(0, m.start() - 30):m.start()])), None)
        if not hit:
            continue
        named = [k for _a, _b, k in u_mentions(x)]
        suites = [k.lower() for k in H10_SUITES_RE.findall(x)]
        # `pytest tests/test_x.py` is u_mentions' `pytest test_x`: the bare word adds nothing then
        suites = [k for k in suites if not (k == "pytest" and any(n.startswith("pytest ") for n in named))]
        kinds = list(dict.fromkeys(named + H10_TOOLS_RE.findall(x) + suites))
        # git itself (`git diff --check`) is no job (user 2026-12-02 16:5x): it runs in the pane
        # the SESSLOG-Q1 / CLAIMEDIT-Q1 pane exceptions (report lint, claim-row edit) need no `MJS GAP` line
        bare = [k for k in kinds if k and not k.startswith("git ") and not _pane_exception(k, x)
                and not any(w in gaps for w in _check_words(k))]
        if bare:
            out.append(("H10", i, f"the row says {', '.join(f'`{k}`' for k in bare[:3])} ran `{hit.group(0)}`, and no `MJS GAP` "
                        "line names it: every check but the two pane exceptions (reportlint; claimslint --add/--release) runs as an "
                        "MJS job (user 2026-12-02 16:5x, SESSLOG-Q1); run it in MJS and cite the job, "
                        "or add `MJS GAP: <check>: <what MJS would need>`"))
    return out



# --- [H11] [H12] red or unruled required work (m7-retrotool32 r1, retro 2026-12-15 #3) ----------------------------------------------
# [H11] accepts no `reportlint ack`: a red, timed-out or unfinished required check stops the submit; only a cited ruling waives it.
MJS_ID_RE = re.compile(r"(?<![\w-])\d{6}-\d{6}-[0-9a-f]{6}(?![\w-])")
H11_RED_RE = re.compile(r"\bFAIL(?:ED|S|URES?)?\b|\bfail(?:ed|s|ing|ures?)?\b|\bred\b|\bINCONCLUSIVE\b|\btimed[- ]?out\b"
                        r"|\btime[- ]?out\b|\b(?:still|is|was|stays?|left|state)\s+(?:queued|running|starting|pending|wedged|lost)\b"
                        r"|\bnot (?:yet )?(?:finished|completed?|done)\b|\bunfinished\b|\bno (?:result|verdict) yet\b"
                        r"|\bNO VERDICT\b|\bcancell?ed\b", re.I)
# not a red result: `0 failed`, `no failures`, `fail-before` / `fails at BASE` (the fail-before half of a fail-before/pass-after pair)
H11_NOT_RED_RE = re.compile(r"\b0 (?:failed|failures?)\b|\bfail(?:s|ed)?[- ](?:before|at base)\b|\bno (?:new )?failures?\b"
                            r"|\bwithout (?:a )?(?:failure|timeout)\b", re.I)
# a cited ruling: an id like `TC6-Q1`, `SR7-Q1 (b)`, `SESSLOG-Q2`, or `orchestrator 2026-12-07` / `user 2026-12-02` / `ruling ... 2026-12-07`
RULING_RE = re.compile(r"(?<![\w-])[A-Z][A-Z0-9]*(?:-[A-Z0-9]+)*-Q\d+[a-z]?(?![\w-])"
                       r"|(?i:\b(?:orchestrator|user)(?:'s)?(?:\s+ruling)?[\s:,(]+20\d\d-\d\d-\d\d\b)"
                       r"|(?i:\bruling\b[^.;|]{0,60}?\b20\d\d-\d\d-\d\d\b)")
H12_MARK_RE = re.compile(r"\bNOT (?:IN )?THIS TASK\b|\bout of (?:this task'?s? )?scope\b|\bleft for (?:a |the )?(?:later|next|follow-?up)\b"
                         r"|\bdeferred to\b|\bcarried\b(?!\s+(?:from|in|over from|forward from|into|failures?|findings?|repairs?|"
                         r"items?|rows?)\b)(?!\s*\)\s*:)"
                         # m7-retrotool32fix1 (review #2): `carried into the next task` defers the work, unlike inherited work `carried
                         # in from BASE` / `carried into this task`: a later, next, follow-up, future, new or other task, brief or round
                         r"|\bcarried\s+(?:in(?:\s*to)?|on(?:\s*to)?|forward\s+(?:in)?to|over\s+(?:in)?to)\s+(?:the\s+|a\s+|an\s+)?"
                         r"(?:lane'?s\s+)?(?:next|later|follow-?up|future|new|another|other|subsequent|separate)\b",
                         re.I)
H12_STEP_RE = re.compile(r"\b(?:Do|Step|item)\s*#?\s*(\d+)\b", re.I)


def _blank_ticks(x):
    """X with each backticked span blanked: a quoted word (`carried`, `FAIL`) is a quotation, not the report's statement."""
    return re.sub(r"`[^`\n]*`", lambda m: " " * len(m.group(0)), x)


def _required_kinds(brief, paths):
    """The brief's required checks (`checksummary.brief_required`) without reportlint (the last check, run after STATUS), and,
    for a range of known PATHS, without the checks RETRO-Q1 (user 2026-12-04) does not ask of it: `make check` for a range
    of documents only (no `reportaudit.covered` path), `make mergetests-range` for one that changes nothing under config/ or
    tests/ (docs/lane-rules.md [C7]); and without the farm check an explicit brief waiver drops ([F1], `brief_waives_farm`)."""
    out = []
    for k, _cmd in checksummary.brief_required(brief):
        if k == "reportlint":
            continue
        if paths is not None and k == "make check" and not any(reportaudit.covered(p) for p in paths):
            continue
        if paths is not None and k == "make mergetests-range" and not any(p.startswith(MERGETESTS_INPUTS) for p in paths):
            continue
        if k == "farm" and brief_waives_farm(brief):
            continue
        out.append(k)
    return out


H11_QUOTE_RE = re.compile(r"`(?:[^`\s]+|(?:\.venv/bin/python\s+|python3?\s+|nice\s+)?(?:make|git|tools/|tests/|pytest)\b[^`\n]*)`")
# what makes a backticked one-word span the cited job's RESULT (m7-retrotool32fix1, review #1: ``MJS X ended `FAIL` (exit 2)``): a result
# verb, a `:` / `=` / arrow, a dash after the check's words (em/en dash, ` - `, ` -- `), an MJS job id or a closing parenthesis right
# before it, or an exit code / `after N s` / the cited MJS job (`(MJS 261214-160456-16a18d)`, `(job ...)`) right after it
# (m7-retrotool32fix2, review m7-retrotool32fix1 #1: ``- make mergetests-range — `FAIL` (MJS X)``)
H11_RESULT_BEFORE_RE = re.compile(r"(?:\b(?:ended|ends|ending|finished|result(?:ed|s)?|returned|returns|exit(?:ed)?|state|status|verdict|"
                                  r"was|is|stays?|gave|came\s+back|with)|[:=]|->|\u2192|(?<=\S)\s*[\u2013\u2014]|(?<=\S)\s+-{1,2}|"
                                  r"(?<![\w-])\d{6}-\d{6}-[0-9a-f]{6}|\))\s*\(?\s*$", re.I)
H11_RESULT_AFTER_RE = re.compile(r"^\s*\(?\s*(?:exit|rc\b|after\s+\d|at\s+(?:the\s+)?tip\b|in\s+MJS\b|,\s*exit|"
                                 r"(?:MJS|job)\b(?:\s+(?:job\s+)?(?:id\s+)?(?<![\w-])\d{6}-\d{6}-[0-9a-f]{6})?\s*[),;]?)", re.I)
# ... unless it is a mention of the word: a list of quoted words (`FAIL` / `timeout`), `rows`, `word`, `says`, `like`, `such as`
H11_MENTION_BEFORE_RE = re.compile(r"(?:\b(?:says?|said|word|words|term|terms|like|such\s+as|e\.g\.|prints?|marks?|treats?|counts?|"
                                   r"flags?|calls?)|`\s*(?:/|,|and|or)|/)\s*\(?\s*$", re.I)
H11_MENTION_AFTER_RE = re.compile(r"^\s*(?:/|,\s*`|and\s+`|or\s+`|rows?\b|words?\b|lines?\b|marks?\b|results?\s+words?\b|is\s+(?:a|the)\s+"
                                  r"(?:red|result)\s+word)", re.I)


def _quoted_result(x, m):
    """True when the backticked one-word span M of X is a red or green result word (FAIL, timeout, PASS) stated as the cited job's
    result, not a mention of it (a kept `PASS` lets `_rerun_passed` see ``rerun Y — `PASS` ``; m7-retrotool32fix2)."""
    word = m.group(0)[1:-1]
    if not (re.fullmatch(H11_RED_RE.pattern, word, re.I) or re.fullmatch(r"PASS(?:ED)?", word)):
        return False
    before, after = x[:m.start()], x[m.end():]
    if H11_MENTION_BEFORE_RE.search(before) or H11_MENTION_AFTER_RE.match(after):
        return False
    return bool(H11_RESULT_BEFORE_RE.search(before) or H11_RESULT_AFTER_RE.match(after))


def _blank_quotes(x):
    """X with each backticked one-word span (`carried`, `FAIL`) and each backticked command blanked: those are quotations;
    a backticked result of several words (`mergetests: INCONCLUSIVE timeout after 1200.0 s`) is the job's result and stays, and so
    does a backticked red word stated as the result (``MJS X ended `FAIL` (exit 2)``, ``: `timeout` after 1200 s``; review
    m7-retrotool32 #1): only its backticks are blanked."""
    def sub(m):
        if _quoted_result(x, m):
            return " " + m.group(0)[1:-1] + " "
        return " " * len(m.group(0))
    return H11_QUOTE_RE.sub(sub, x)


def _red_in(seg):
    """The first red-result word of SEG (FAIL, INCONCLUSIVE, timed out, still queued, ...) that is not negated, not a
    `0 failed`-style count and not a BASE run's (the fail-before half); else None."""
    clean = H11_NOT_RED_RE.sub(lambda m: " " * len(m.group(0)), _blank_quotes(seg))
    for m in H11_RED_RE.finditer(clean):
        if U_NEG_RE.search(clean[max(0, m.start() - 40):m.start()]):
            continue
        if u_run_label(clean[max(0, m.start() - 60):m.end() + 25]) == "base":
            continue
        return m
    return None


def _rerun_passed(rest, later):
    """True when the words after a red result, REST, or a later segment of the same line before the next check's mention
    (LATER), claim a pass with no red word of its own: `first job X timed out (MJS GAP: stuck job); rerun Y PASS`."""
    for t in [rest] + [s for s in itertools.takewhile(lambda s: not u_mentions(s), later)]:
        clean = _blank_quotes(t)
        p = U_PASS_RE.search(clean)
        if p and not U_NEG_RE.search(clean[:p.start()]) and not _red_in(t):
            return True
    return False


def red_required(lines, runs, brief, in_fence, status, paths=None):
    """[H11] (retro 2026-12-15 #3; evidence m7-subrec240-r1-review.md:5, m7-promo1hits1fix1-r1-review.md:18,20): a check the brief
    requires whose cited MJS job ended FAIL, INCONCLUSIVE or timed out, or has not finished (queued, running, ...), while no run
    of it passed at the tip, is an ERROR, never a carried row: a report line naming the check and an MJS job ID with such a
    result, or a retained run of the tip (`tools/checksummary.py` record) that failed, failed closed or records no exit. A pass
    of the check at the tip (a retained passing run, or a report line claiming one; [U1] judges that claim) clears it. The
    waivers kept are rulings: a ruling cited on the line (`TC6-Q1 (a)`, `orchestrator 2026-12-07`; see RULING_RE), the
    RETRO-Q1 documents-only exemption and an explicit farm waiver of the brief (`_required_kinds`). A BLOCKED report is not
    judged (it stops for that reason). No ack accepted (NO_ACK_RULES)."""
    if brief is None or (status and status.group(1) == "BLOCKED"):
        return []
    required = _required_kinds(brief, paths)
    if not required:
        return []
    items = [(i, diagnostic_cut(x)) for i, x in logical_lines(lines, in_fence)]
    passed_text = set()
    for _i, x in items:
        for seg in u_segments(x):
            for kind, label, _w in u_pass_claims(seg):
                if label == "tip":
                    passed_text.add(kind)
    out = []
    for k in required:
        if any(checksummary.covers(k, p) for p in passed_text):
            continue
        if any(runs.at(o, "tip") and u_passed(o) is True for o in runs.of(k)):
            continue
        hit = None
        for i, x in items:
            ids = MJS_ID_RE.findall(x)
            if not ids or RULING_RE.search(x):
                continue
            segs = u_segments(x)
            for si, seg in enumerate(segs):
                if not any(checksummary.covers(k, kind) for _a, _b, kind in u_mentions(seg)):
                    continue
                m = _red_in(seg)
                if m and not _rerun_passed(seg[m.end():], segs[si + 1:]):
                    hit = (i, ids[0], m.group(0))
                    break
            if hit:
                break
        if hit:
            out.append(("H11", hit[0], f"the required check `{k}` is cited with MJS job {hit[1]} and the result `{hit[2]}`, "
                        "and no run of it passed at the tip: a red, timed-out or unfinished required check is no carried row "
                        "(retro 2026-12-15 #3, no ack accepted): fix the cause and rerun it at the tip in MJS, wait for the job "
                        "to finish, or cite the orchestrator's ruling on the line"))
            continue
        red = [o for o in runs.of(k) if runs.at(o, "tip") and o.get("label") != "base"
               and (u_passed(o) is False or (o.get("exit") is None and o.get("mjs_job")))]
        if red:
            o = red[0]
            at = next((i for i, x in items if any(checksummary.covers(k, kind) for _a, _b, kind in u_mentions(x))), None)
            if at is not None and any(RULING_RE.search(x) for i, x in items if i == at):
                continue
            why = u_why(o) if o.get("exit") is not None or o.get("failed_closed") else "records no finished result"
            out.append(("H11", at or 1, f"the required check `{k}` has a retained run of the tip, `{u_name(runs.tree, o)}`, "
                        f"that {why}, and no run of it passed at the tip (retro 2026-12-15 #3, no ack accepted): fix the cause "
                        "and rerun it at the tip in MJS, or cite the orchestrator's ruling on the line naming it"))
    return out


def _do_items(brief):
    """The numbers of the brief's `## Do` items."""
    out = set()
    for para, head in brief_paragraphs(brief):
        m = O_ITEM_RE.match(" ".join(para.splitlines()))
        if O_DO_HEAD_RE.match(head) and m:
            out.add(m.group(1))
    return out


def unruled_carries(lines, brief, in_fence, status, paths=None):
    """[H12] (retro 2026-12-15 #3; evidence m7-subrec240-r1-review.md:5, m7-farmtail1-r1-review.md:5): a report line that marks a
    step of the brief (`Do N`, `Step N`, `item N` of its `## Do` list) or a check it requires as carried, NOT THIS TASK, out of
    scope or deferred needs an orchestrator ruling cited on that line (RULING_RE); without one it is a finding. Not a carry:
    words in backticks (a quotation), a negated mark (`nothing carried`), `carried from BASE` / `carried in from BASE` / `carried into
    this task` / `carried failures` ([X2]'s), the brief's `Also first (carried)` input, and a BLOCKED report. Work `carried into the next
    task` (a later, follow-up, future, new or other task, brief or round) is a mark (m7-retrotool32fix1)."""
    if brief is None or (status and status.group(1) == "BLOCKED"):
        return []
    steps = _do_items(brief)
    required = _required_kinds(brief, paths)
    out = []
    for i, x in logical_lines(lines, in_fence):
        x = diagnostic_cut(x)
        if not x.strip() or O_ALSO_RE.match(x) or RULING_RE.search(x):
            continue
        bare = _blank_ticks(x)
        mark = next((m for m in H12_MARK_RE.finditer(bare) if not H10_NEG_RE.search(bare[max(0, m.start() - 40):m.start()])), None)
        if not mark:
            continue
        named = [f"Do {n}" for n in dict.fromkeys(H12_STEP_RE.findall(bare)) if n in steps]
        named += [f"`{k}`" for k in dict.fromkeys(kind for _a, _b, kind in u_mentions(x))
                  if any(checksummary.covers(r, k) for r in required)]
        if named:
            out.append(("H12", i, f"the line marks {', '.join(named[:3])} `{mark.group(0)}` with no ruling cited: a brief step or "
                        "required check is done in the task, or carried only on an orchestrator ruling the line cites "
                        "(retro 2026-12-15 #3): do it, or cite the ruling (`orchestrator YYYY-MM-DD ...`, an id like `TC6-Q1`)"))
    return out



# --- [H13] a FAIL step in the tip gate (m7-retrotool34 r1; retro 2026-12-18 #2) --------------------------------------------------
# Evidence: snapchain2fix1-r1-review.md:5, fieldname3-r1-review.md:4 (a red mergetests-range / branchclash step of the tip gate
# handed in as the tip). --pre-review only; no ack: only a ruling cited on a line that names the step waives it.
H13_GATE_RE = re.compile(r"\b(?:tip|final)[- ]gate\b|--kind\s+(?:tip|final)\b", re.I)
H13_PLAN_RE = re.compile(r"^gate: plan [0-9a-f]{12} task \S+ kind (\S+) rev ([0-9a-f]{40})\b", re.M)
H13_STEP_RE = checksummary.gateresult.STEP
H13_TOTAL_RE = checksummary.gateresult.TOTAL


def h13_gate_log(log, tree, tip):
    """(state, rev, steps) of one cited gate job's LOG: state "gap: <why>" (the log fails closed: unreadable, no revision, no step
    line, no `gate: N/M passed` total, a total that disagrees with its step lines), "other" (the job ran at another revision than
    TIP: an earlier gate the report cites, not the tip's), or "ok"; steps [(name, PASS|FAIL, exit)] in log order. The revision
    is the plan line's (`gate: plan ... rev SHA`), else the job's own `mjs-entry:` / `code-entry:` rev line; two different ones
    fail closed."""
    if log is None or not log.strip():
        return "gap: `mjs logs` gave no log (unreadable, unknown job or empty)", None, []
    revs = list(dict.fromkeys([m.group(2) for m in H13_PLAN_RE.finditer(log)] + checksummary.JOB_REV_RE.findall(log)))
    if len(revs) != 1:
        return ("gap: the log names no revision (no `gate: plan` or entry rev line)" if not revs else
                f"gap: the log names {len(revs)} revisions ({', '.join(r[:10] for r in revs)})"), None, []
    rev = revs[0]
    if tip and tree:
        full = checksummary.resolve(tree, rev) or rev
        if full != tip:
            return "other", rev, []
    steps = [(m.group(1), m.group(2), m.group(3)) for m in H13_STEP_RE.finditer(log)]
    if not steps:
        return "gap: the log has no `gate: CHECK: PASS|WARN|FAIL` line (unparsed, or the job ended before its first check)", rev, []
    totals = H13_TOTAL_RE.findall(log)
    if not totals:
        return "gap: the log has no `gate: N/M passed` line (the job is unfinished or was killed inside a check)", rev, steps
    if len(totals) != 1 or checksummary.gateresult.warning_count(log) is None:
        return "gap: invalid gate warnings or repeated total", rev, steps
    good, n = map(int, totals[-1][:2])
    if n != len(steps) or good != sum(w != "FAIL" for _n, w, _e in steps):
        return f"gap: the log's total `{good}/{n} passed` disagrees with its {len(steps)} step line(s)", rev, steps
    return "ok", rev, steps


def report_only_range(lines, tree, tok):
    """True when the `Review range:` field TOK (`A..B`) is a declared report-only range (m7-retrotool35, retro 2026-12-19 #2): it
    carries the `(empty: report only)` marker and its two ends are one revision: the same text, or, with a TREE, the same commit
    when both resolve. Anything else (no marker, two revisions, an end that does not resolve) is False: [H13] then wants a tip gate,
    and [M1] judges a marker on a range that is not one revision."""
    if not empty_range_marked(lines):
        return False
    a, b = tok.split("..", 1)
    if a == b:
        return True
    if not tree:
        return False
    ra = checksummary.resolve(tree, a)
    return bool(ra) and ra == checksummary.resolve(tree, b)


H13_HEX40_RE = re.compile(r"^[0-9a-f]{40}$")
H13_DOCS_ONLY_STATES = frozenset({"exempt", "covered", "unreadable"})


def _h13_git(tree, args, stdin=None):
    """Run git in TREE with strict exit-status collection for [H13]. Returns (returncode_or_None, stdout_bytes, stderr_str)."""
    try:
        run = subprocess.run(["git", *args], cwd=tree, input=stdin, capture_output=True, timeout=60)
    except (OSError, subprocess.TimeoutExpired) as error:
        return None, b"", str(error)
    return run.returncode, run.stdout, run.stderr.decode("utf-8", errors="replace").strip()


def h13_docs_only_range(tree, tok, tip=None):
    """(state, detail) for [H13] golden-rule-3 exemption (m7-h13docs20a): state is in H13_DOCS_ONLY_STATES
    ({"exempt", "covered", "unreadable"}).

    "exempt" ONLY when TREE is readable, TOK is a two-dot `BASE..TIP` range whose endpoints both resolve to commits
    (no leading `-`, no three-dot `...`), BASE is a strict ancestor of TIP (at least one commit in `BASE..TIP`), TIP
    matches the report's tested tip when TIP is provided, every git child process exits 0, and NO commit in
    `git rev-list BASE..TIP` touches any path accepted by `reportaudit.covered()` (checked per commit with
    `git diff-tree --stdin -m --first-parent --root --no-renames --no-commit-id --name-only -r -z`, so renames into
    or out of covered paths, merges bringing code in, and code changes reverted in a later commit all return "covered").
    Any unreadable, reversed, empty, mismatched or failing state fails closed as "unreadable"."""
    if not tree:
        return "unreadable", "no git tree to inspect the range"
    if not tok or "..." in tok or ".." not in tok:
        return "unreadable", f"invalid range syntax `{tok}`"
    a, b = tok.split("..", 1)
    if not a or not b or a.startswith("-") or b.startswith("-"):
        return "unreadable", f"invalid range endpoints `{tok}`"
    rc, out, err = _h13_git(tree, ["rev-parse", "--verify", "--quiet", f"{a}^{{commit}}"])
    if rc != 0:
        return "unreadable", f"cannot resolve BASE `{a}`" + (f" ({err[:100]})" if err else "")
    rbase = out.decode("utf-8", errors="replace").strip()
    if not H13_HEX40_RE.fullmatch(rbase):
        return "unreadable", f"unexpected BASE sha for `{a}`"
    rc, out, err = _h13_git(tree, ["rev-parse", "--verify", "--quiet", f"{b}^{{commit}}"])
    if rc != 0:
        return "unreadable", f"cannot resolve TIP `{b}`" + (f" ({err[:100]})" if err else "")
    rtip = out.decode("utf-8", errors="replace").strip()
    if not H13_HEX40_RE.fullmatch(rtip):
        return "unreadable", f"unexpected TIP sha for `{b}`"
    if tip:
        rc, out, err = _h13_git(tree, ["rev-parse", "--verify", "--quiet", f"{tip}^{{commit}}"])
        if rc != 0:
            return "unreadable", f"cannot resolve tested tip `{tip}`" + (f" ({err[:100]})" if err else "")
        full_tip = out.decode("utf-8", errors="replace").strip()
        if full_tip != rtip:
            return "unreadable", f"range tip {rtip[:10]} does not match tested tip {full_tip[:10]}"
    rc, _out, err = _h13_git(tree, ["merge-base", "--is-ancestor", rbase, rtip])
    if rc == 1:
        return "unreadable", f"BASE {rbase[:10]} is not an ancestor of TIP {rtip[:10]}"
    if rc != 0:
        return "unreadable", f"git merge-base failed (exit {rc}): {err[:120]}"
    if rbase == rtip:
        return "unreadable", f"range {rbase[:10]}..{rtip[:10]} holds 0 commits (use `(empty: report only)` for a report-only range)"
    rc, out, err = _h13_git(tree, ["rev-list", f"{rbase}..{rtip}"])
    if rc != 0:
        return "unreadable", f"git rev-list failed (exit {rc}): {err[:120]}"
    revs = [line.strip() for line in out.decode("utf-8", errors="replace").splitlines() if line.strip()]
    if not revs or any(not H13_HEX40_RE.fullmatch(r) for r in revs):
        return "unreadable", f"git rev-list returned no valid commits for {rbase[:10]}..{rtip[:10]}"
    rc, out, err = _h13_git(
        tree,
        ["diff-tree", "--stdin", "-m", "--first-parent", "--root", "--no-renames", "--no-commit-id", "--name-only", "-r", "-z"],
        stdin=("\n".join(revs) + "\n").encode("ascii"),
    )
    if rc != 0:
        return "unreadable", f"git diff-tree failed (exit {rc}): {err[:120]}"
    paths = [p for p in out.decode("utf-8", errors="surrogateescape").split("\0") if p]
    for path in paths:
        if reportaudit.covered(path):
            return "covered", path
    # Also check the net tree diff BASE..TIP: catches `git merge -s ours BASE` from a branch lacking a covered file BASE had.
    rc, out, err = _h13_git(tree, ["diff", "--no-renames", "--name-only", "-z", rbase, rtip])
    if rc != 0:
        return "unreadable", f"git diff failed (exit {rc}): {err[:120]}"
    for path in (p for p in out.decode("utf-8", errors="surrogateescape").split("\0") if p):
        if reportaudit.covered(path):
            return "covered", path
    return (
        "exempt",
        f"CLAUDE.md golden rule 3 (RETRO-Q1): no commit in {rbase[:10]}..{rtip[:10]} ({len(revs)} commit(s)) "
        "touches a reportaudit.covered() path; tip gate not required",
    )


def tip_gate_fails(lines, tree, tip, in_fence, status, fetch=None, submitted=None, infos=None):
    """[H13] (--pre-review; m7-retrotool34, retro 2026-12-18 #2; m7-h13docs20a): every FAIL step of the tip gate the report cites
    for the TIP is a finding unless a report line that names the step cites a ruling (RULING_RE, the [H12] form). The cited gate
    jobs are the MJS IDs on the lines that say `tip gate` / `final gate` / `--kind tip|final` (outside fences and pasted
    diagnostics); each one's log is read with FETCH (default `mjs logs ID` through checksummary's client: `$CHECKSUMMARY_MJS` in
    tests). A job at another revision than TIP is an earlier gate and is skipped; a step that FAILs in one tip job and PASSes in
    a cited tip job submitted later (a `--rerun-failed` of an infrastructure failure) counts as passed. "Later" is the real
    submission order: the job records' `submitted` times (SUBMITTED, default `mjs status ID --json` through checksummary.mjs_job),
    never the job ids (their 6-hex suffix is random, so two jobs of one second have no order by id; m7-retrotool34fix1). When the
    order cannot be told (a record or its time missing, or equal times) the FAIL stands (fail closed) and its finding says why.
    Fails closed: a log that cannot be read or parsed, a report with a `Review range:` that cannot be read or cites no tip gate
    job, and cited tip gates none of which ran at TIP are each a GAP finding. Not for a BLOCKED report. A documents-only range
    (h13_docs_only_range: no commit in BASE..TIP touches a reportaudit.covered() path; CLAUDE.md golden rule 3 / RETRO-Q1) needs
    no tip gate and emits a `[H13-info]` note in INFOS naming that rule. A report-only range (report_only_range: the marker and
    one revision; m7-retrotool35) holds no commit and needs no tip gate; a tip gate it does cite is still read."""
    if status and status.group(1) == "BLOCKED":
        return []
    fetch = fetch or (lambda jid: checksummary.mjs_out("logs", jid))
    submitted = submitted or (lambda jid: (checksummary.mjs_job(jid) or {}).get("submitted"))
    if tree and tip:
        tip = checksummary.resolve(tree, tip) or tip          # a short `Tested:` sha compares as the full one
    field = range_field(lines)
    if field[0] == "valid" and not empty_range_marked(lines):
        docs_state, docs_detail = h13_docs_only_range(tree, field[1], tip)
        if docs_state == "exempt":
            if infos is not None:
                infos.append(f"[H13-info] {docs_detail}")
            return []
    else:
        docs_state, docs_detail = None, ""
    cited = {}
    for i, x in logical_lines(lines, in_fence):
        x = diagnostic_cut(x)
        if H13_GATE_RE.search(x):
            for jid in MJS_ID_RE.findall(x):
                cited.setdefault(jid, i)
    if not cited:
        if field[0] == "valid" and report_only_range(lines, tree, field[1]):
            return []                     # m7-retrotool35: `BASE..BASE (empty: report only)` holds no commit, so it has no tip to gate
        if field[0] == "valid":
            extra = f" (range not exempt: {docs_detail})" if docs_state == "unreadable" and docs_detail else ""
            return [("H13", field[2], "GAP: the report cites no tip gate job (no line naming `tip gate` / `--kind tip` with an MJS "
                     f"ID), so the tip gate's steps cannot be read{extra}: cite the tip gate's MJS ID(s) on the line that reports it")]
        if field[0] == "invalid":
            return [("H13", field[2], f"GAP: the `Review range:` field (`{field[1]}`) cannot be read (missing BASE or TIP), "
                     "so [H13] cannot verify whether a tip gate is required: fix `Review range: BASE..TIP`")]
        return []
    out, at_tip = [], []
    for jid, i in sorted(cited.items()):
        state, rev, steps = h13_gate_log(fetch(jid), tree, tip)
        if state == "other":
            continue
        if state.startswith("gap: "):
            out.append(("H13", i, f"GAP: tip gate job {jid}: {state[5:]}: no result is read as clean; cite a finished tip gate "
                        "job of the tip whose log `mjs logs ID` can read"))
            if not steps:
                continue
        at_tip.append((jid, i, steps))
    if not at_tip and not out:
        return [("H13", min(cited.values()), f"GAP: none of the cited tip gate jobs ({', '.join(sorted(cited))}) ran at the tip "
                 f"{(tip or '?')[:10]}: cite the tip's own tip gate")]
    passed = {}
    for jid, _i, steps in at_tip:
        for name, word, _e in steps:
            if word in ("PASS", "WARN"):
                passed.setdefault(name, []).append(jid)
    report = [(i, diagnostic_cut(x)) for i, x in logical_lines(lines, in_fence)]
    times = {}

    def when(jid):
        if jid not in times:
            t = submitted(jid)
            times[jid] = float(t) if isinstance(t, (int, float)) and not isinstance(t, bool) else None
        return times[jid]

    for jid, i, steps in at_tip:
        for name, word, code in steps:
            if word != "FAIL":
                continue
            unordered = []
            for other in passed.get(name, ()):
                if other == jid:
                    continue
                t_fail, t_pass = when(jid), when(other)
                if t_fail is not None and t_pass is not None and t_pass > t_fail:
                    break
                if t_fail is None or t_pass is None or t_pass == t_fail:
                    unordered.append(other)
            else:
                ruled = next((n for n, x in report if name.lower() in x.lower() and RULING_RE.search(x)), None)
                if ruled:
                    continue
                why = (f" (its PASS in job(s) {', '.join(unordered)} cannot be ordered after this job: no MJS `submitted` time "
                       "or the same one, so the FAIL stands)" if unordered else "")
                out.append(("H13", i, f"tip gate job {jid}: step `{name}` FAILED (exit {code or '?'}) at the tip{why} and no "
                            "line naming it cites a ruling: a red tip-gate step is never handed in as the tip; fix it and rerun "
                            "the tip gate, or cite the orchestrator's ruling for that step on a line that names it"))
    return out

def u_name(tree, o):
    return checksummary.rel(tree, o["path"]) if tree else o["path"]


U_LINE_FAIL_RE = re.compile(r"\bFAIL(?:ED)?\b|\bNO VERDICT\b|\bCONFLICT\b|^=*\s*\d+ failed\b")


def line_failure(o):
    """The result line of output O when it reports a failure although O's recorded exit is 0 (a `| tail` pipeline, a wrapper that
    swallows the status): FAIL / NO VERDICT / CONFLICT / `N failed`, or a finding count above 0 for a lint whose count is its
    findings (m7-retrotool7 r1, class 1: a claim must agree with the cited output's exit code and its result line). Else None."""
    line = o.get("line")
    if not line and (o.get("last") or "").startswith("branchclash: CONFLICT"):
        line = o["last"]  # A mismatched check header cannot hide a conflict.
    if not line or o.get("exit") != 0:
        return None
    # Only the leading marker is advisory. Keep any additional failure visible.
    checked = line
    if o.get("kind") == "branchclash" and o.get("gate_result") == "WARN":
        checked = line.removeprefix("branchclash: CONFLICT ")
    if U_LINE_FAIL_RE.search(checked):
        return line
    if o.get("kind") in K4_FINDING_KINDS and (o.get("count") or 0) > 0:
        return line
    return None


def exit0_failure(o):
    """Why a recorded exit 0 of output O is no `exit 0` to claim: `its result line is ...` (`line_failure`), or `it failed closed
    (...)` (m7-checksumjob1fix1: an MJS job the scheduler marked `failed` records exit 0 and fails closed); else None."""
    bad = line_failure(o)
    if bad:
        return f"its result line is `{bad[:80]}`"
    if o.get("exit") == 0 and o.get("failed_closed"):
        return f"it failed closed ({o['failed_closed']})"
    return None


def u_passed(o):
    """checksummary.passed, and a recorded exit 0 whose result line reports a failure is no pass (`line_failure`)."""
    st = checksummary.passed(o)
    return False if st is True and line_failure(o) else st


def u_why(o):
    if o["failed_closed"]:
        return f"failed closed ({o['failed_closed']})"
    bad = line_failure(o)
    return f"recorded exit 0 but its result line is `{bad[:80]}`" if bad else f"recorded exit {o['exit']}"


def u_cited(runs, kind, line):
    """The retained runs of KIND whose output LINE names (its file name, as a whole name): the runs a claim on that line is
    about (m7-retrotool4fix r1, retrotool4 review P2 #2)."""
    out = []
    for o in runs.of(kind):
        name = Path(o["path"]).name
        if name and re.search(rf"(?<![\w-]){re.escape(name)}(?![\w-])", line):
            out.append(o)
    return out


def u_judge(runs, kind, label, where, words, required=None, cited=None):
    """(finding or None, unchecked note or None) for the claim WORDS that KIND passed at LABEL. A claim whose line names an
    output (CITED, from `u_cited`) is judged against those runs only: a cited run that did not pass is a finding whatever
    other run passed, a cited pass is one. Otherwise the runs of KIND at LABEL: a run that did not pass is a finding; runs
    that disagree (one passed, one did not) are an unchecked note, since the claim names none of them; a missing run is a
    finding for a check the brief requires (REQUIRED, the set of its kinds), else a note."""
    mine = runs.of(kind)
    rev = "BASE" if label == "base" else f"the tip {runs.head[:10]}" if runs.head else "the tip"
    if cited:
        # m7-retrotool4fix r1 (retrotool4 review P2 #2): the claim is about the output it names, not any run of the check
        sel = [o for o in cited if runs.at(o, label)] or cited
        states = [u_passed(o) for o in sel]
        bad = [o for o, st in zip(sel, states) if st is False]
        if bad and True in states:
            return None, (f"{where}says `{words[:90]}` and names outputs that disagree ("
                          + ", ".join(f"`{u_name(runs.tree, o)}` {'passed' if u_passed(o) else 'did not pass'}"
                                      for o in sel[:3]) + "): unchecked, not a pass; state each output's own result")
        if bad:
            o = bad[0]
            why = u_why(o)
            return (f"{where}says `{words[:90]}`, but the output it names, `{u_name(runs.tree, o)}`, {why}: state the "
                    "result that run recorded (paste `tools/checksummary.py summary`'s line), or rerun the check and cite "
                    "the new output"), None
        if True not in states:
            return None, (f"{where}says `{words[:90]}`; the output it names, `{u_name(runs.tree, sel[0])}`, records no exit "
                          "status: unchecked, not a pass")
        if not any(runs.at(o, label) for o in sel):
            return None, (f"{where}says `{words[:90]}`; the output it names, `{u_name(runs.tree, sel[0])}`, passed at "
                          f"{(sel[0]['rev'] or 'an unrecorded revision')[:10]}, not at {rev}: unchecked, not a pass")
        return None, None
    foreign = [o for o in mine if o.get("mjs_foreign") and not runs.at(o, label)]
    if foreign and label != "base":
        o = foreign[0]
        return (f"{where}says `{words[:90]}`, but its retained MJS job record `{u_name(runs.tree, o)}` is no evidence for "
                f"{rev}: {o['mjs_foreign']}; record a job that ran at the tip (`tools/checksummary.py record`)"), None
    here = [o for o in mine if runs.at(o, label)]
    good_runs = [o for o in here if u_passed(o)]
    bad = [o for o in here if u_passed(o) is False]
    if good_runs and bad:
        # m7-retrotool4fix r1: a passing run no longer masks a failed (or failed-closed) one the claim may be about
        o = bad[0]
        why = u_why(o)
        return None, (f"{where}says `{words[:90]}`; at {rev} the retained run `{u_name(runs.tree, good_runs[0])}` passed "
                      f"and `{u_name(runs.tree, o)}` {why}, and the line names neither: unchecked, not a pass; name the "
                      "output the claim is about")
    if good_runs:
        return None, None
    if bad:
        o = bad[0]
        why = u_why(o)
        return (f"{where}says `{words[:90]}`, but its retained run `{u_name(runs.tree, o)}` at {rev} {why}: state the "
                "result the run recorded (paste `tools/checksummary.py summary`'s line), or rerun the check and retain it"), None
    if here:
        return None, (f"{where}says `{words[:90]}`; its retained run `{u_name(runs.tree, here[0])}` records no exit status: "
                      "unchecked, not a pass")
    must = runs.recorded and required is not None and any(checksummary.covers(k, kind) for k in required)
    if mine:
        revs = ", ".join(f"`{u_name(runs.tree, o)}` at {(o['rev'] or 'an unrecorded revision')[:10]}" for o in mine[:3])
        if not must:
            return None, (f"{where}says `{words[:90]}`; no retained run of {kind} is of {rev} (retained: {revs}; not a check "
                          "the brief requires): unchecked, not a pass")
        return (f"{where}says `{words[:90]}`, but no retained run of {kind} is of {rev} (retained: {revs}): run it on "
                f"{rev} (`tools/checksummary.py run`) or say which revision passed"), None
    if must:
        return (f"{where}says `{words[:90]}`, and the task retains no run of {kind}, a check the brief requires: retain it "
                f"(`tools/checksummary.py run --check '{kind}' -- COMMAND`) or drop the claim"), None
    if runs.recorded:
        return None, (f"{where}says `{words[:90]}`; the task retains no run of {kind} (not a check the brief requires): "
                      "unchecked, not a pass")
    return None, "norecord"


def logical_lines(lines, in_fence):
    """[(line number, text)]: each report line outside fences and pasted reportlint diagnostics, with the indented lines that
    continue it (a wrapped bullet or paragraph: no bullet, heading, table or fence of their own) joined on."""
    out, k = [], 0
    skip = lambda i, x: in_fence(i) or DIAG_PREFIX_RE.match(x) and re.search(r"reportlint(?:\.py)?`?\s*(?::|\s+ack\b)", x)
    while k < len(lines):
        i, x = k + 1, lines[k]
        k += 1
        if skip(i, x):
            continue
        while (k < len(lines) and re.match(r"\s+\S", lines[k]) and not skip(k + 1, lines[k])
               and not re.match(r"\s*(?:[-*+]\s|#|\||```|\d+\.\s)", lines[k])):
            x += " " + lines[k].strip()
            k += 1
        out.append((i, x))
    return out


def u_segments(x):
    return [s for s in U_SPLIT_RE.split(x) if s and s.strip()]


def unsupported_passes(lines, runs, in_fence, doc_lines=(), brief=None):
    """[U1] findings and unchecked notes: PASS claims in the report (outside fences and pasted diagnostics) and in DOC_LINES
    [(path, line number, text)], each against the task's retained run of that check at the tip."""
    found, notes = [], []
    items = [(i, "", x) for i, x in logical_lines(lines, in_fence)]
    items += [(None, f"{p}:{n}: ", x) for p, n, x in doc_lines]
    unrecorded = []
    required = {k for k, _c in checksummary.brief_required(brief)} if brief is not None else None
    for i, where, x in items:
        for seg in u_segments(x):
            # Historical gates explicitly name their revision on the same line.
            # Keep judging their actual result; attribution never masks a failure.
            at = runs
            attributed_line = re.sub(r"\bBASE=`?[0-9a-f]{7,40}", "", x)
            revisions = {git(runs.tree, "rev-parse", "--verify", "--quiet", m + "^{commit}")
                         for m in re.findall(r"\b[0-9a-f]{7,40}\b", attributed_line)} if runs.tree else set()
            revisions.discard(None)
            historical = len(revisions) == 1 and runs.head and next(iter(revisions)) != runs.head and is_ancestor(runs.tree, next(iter(revisions)), runs.head)
            if historical:
                at = copy.copy(runs)
                at.head = next(iter(revisions))
            for kind, label, words in u_pass_claims(re.sub(r"\bBASE=`?[0-9a-f]{7,40}", "", seg)):
                f, note = u_judge(at, kind, label, where + ("the line " if not where else "the committed line "), words,
                                  None if historical else required, u_cited(runs, kind, x))
                line = i or len(lines) or 1
                if f:
                    found.append(("U1", line, f))
                elif note == "norecord":
                    unrecorded.append(f"{where}{line}" if where else str(line))
                elif note:
                    notes.append(("U1", line, note))
    if unrecorded:
        # one note for a task from before the retained-run rule: its PASS claims have no record to be checked against
        notes.append(("U1", int(unrecorded[0]) if unrecorded[0].isdigit() else len(lines) or 1, f"{len(unrecorded)} PASS "
                      f"claim(s) (line(s) {', '.join(dict.fromkeys(unrecorded[:8]))}{', ...' if len(unrecorded) > 8 else ''}) "
                      "and the task retains no recorded runs (`tools/checksummary.py run`): unchecked, not a pass; run each check through "
                      "`tools/checksummary.py run --task ID --check NAME -- COMMAND` and paste its `summary`"))
    return found, notes


def added_doc_lines(tree, rbase, rtip, changed, task):
    """[(path, line at TIP, text)] of the lines BASE..TIP added to the docs it changed that name TASK (`m7-x`, the bare task)."""
    out = []
    if not (tree and rbase and rtip and task):
        return out
    pat = re.compile(rf"(?<![\w-]){re.escape(task)}(?![\w-])")
    for f in changed:
        if not (f.startswith("docs/") and f.endswith(".md")):
            continue
        diff = git(tree, "diff", "-U0", "--no-color", rbase, rtip, "--", f) or ""
        n = 0
        for x in diff.splitlines():
            m = re.match(r"^@@ -\S+ \+(\d+)", x)
            if m:
                n = int(m.group(1))
                continue
            if x.startswith("+") and not x.startswith("+++"):
                if pat.search(x):
                    out.append((f, n, x[1:]))
                n += 1
    return out


def exit_states(lines, runs, brief, in_fence):
    """[K4]: a retained run that did not pass (a non-zero exit, or failed closed) whose result the report never states: no
    sentence naming its output or its check states its exit status, a failure, or a finding count above 0. The runs are the
    runs (named in the report or the task's own) of the checks the brief requires; without a brief, nothing."""
    if brief is None:
        return []
    req = {k for k, _c in checksummary.brief_required(brief)}
    text_lines = [(i, x) for i, x in enumerate(lines, 1) if not in_fence(i)]
    out = []
    for o in runs.outs:
        if checksummary.passed(o) is not False:
            continue
        name = Path(o["path"]).name
        named = [i for i, x in text_lines if name in x]
        if not any(checksummary.covers(k, o["kind"]) for k in req):
            continue
        if o["label"] == "base" or not named and not runs.at(o, "tip"):
            continue                                        # a BASE run (or an earlier run nobody names) states no result
        tool = re.compile(rf"(?i)(?:{k_tool(o['kind'])})")
        noun = K_NOUN.get("pytest" if o["kind"].startswith("pytest ") else o["kind"])
        stated = False
        for i, x in text_lines:
            for seg in K_SENTENCE_RE.split(x):
                if name not in seg and not tool.search(seg):
                    continue
                if o["failed_closed"]:
                    stated = bool(re.search(r"(?i)\bfail(?:ed)?[- ]closed\b|no memory cap|memory cap (?:could|was) not", seg))
                else:
                    # any stated exit status counts as stated: one that contradicts the record is [K3]'s
                    stated = bool(K_EXIT_RE.search(seg)) or bool(U_FAIL_RE.search(seg)) \
                        or bool(noun and o["kind"] in K4_FINDING_KINDS and any(
                            int(m.group(1).replace(",", "")) > 0 for m in re.finditer(rf"(?<![\w.])(\d[\d,]*)\s+(?:{noun})", seg)))
                if stated:
                    break
            if stated:
                break
        if not stated:
            why = f"failed closed ({o['failed_closed']})" if o["failed_closed"] else f"recorded exit {o['exit']}"
            out.append(("K4", named[0] if named else len(lines) or 1, f"the retained run `{u_name(runs.tree, o)}` of {o['kind']} "
                        f"{why}, and no line states it: paste `tools/checksummary.py summary`'s line for it (its exit status "
                        "counts on its own, with or without a count)"))
    return out


def u_exit_claims(seg):
    """[(kind, 'base'|'tip', the stated exit status, the claim's words)] SEG makes: an `exit N` (exit code / status N) after a
    check's mention (or a run of mentions joined by and / commas), before the next one, not negated."""
    ms, out, groups = u_mentions(seg), [], []
    for a, b, k in ms:
        if groups and U_JOIN_RE.match(seg[groups[-1][1]:a]):
            groups[-1] = (groups[-1][0], b, groups[-1][2] + [k])
        else:
            groups.append((a, b, [k]))
    for gi, (a, b, kinds) in enumerate(groups):
        end = groups[gi + 1][0] if gi + 1 < len(groups) else len(seg)
        window = seg[b:min(end, b + 90)]
        m = K_EXIT_RE.search(window)
        if not m or U_NEG_RE.search(window[:m.start()]):
            continue
        near = seg[a:b + m.end() + 25]
        label = u_run_label(near)
        for k in kinds:
            if k != "reportlint":
                out.append((k, label, int(m.group(1)), seg[a:b + m.end()].strip()))
    return out


def _logical_span(lines, i, in_fence):
    """Physical lines of the logical line starting at 1-based line I (same continuation rule as `logical_lines`)."""
    skip = lambda n, y: in_fence(n) or DIAG_PREFIX_RE.match(y) and re.search(r"reportlint(?:\.py)?`?\s*(?::|\s+ack\b)", y)
    phys, k = [lines[i - 1]], i
    while (k < len(lines) and re.match(r"\s+\S", lines[k]) and not skip(k + 1, lines[k])
           and not re.match(r"\s*(?:[-*+]\s|#|\||```|\d+\.\s)", lines[k])):
        phys.append(lines[k])
        k += 1
    return phys


def _k3_resolves_exit(phys, cited, words, tree):
    """True when K3 (`retained_results` / `k_segment`) already resolves this exit claim on a single physical line: an
    attachment path (`ATTACH_RE`) pointing to one of CITED sits in the same physical `K_SENTENCE_RE` segment as WORDS."""
    cited_paths = {Path(o["path"]).resolve() for o in cited}
    for pl in phys:
        for pseg in K_SENTENCE_RE.split(pl):
            wpos = pseg.find(words)
            if wpos < 0:
                continue
            atts = [(m.start(), m.group(1).rstrip(".")) for m in ATTACH_RE.finditer(pseg)]
            resolved = []
            for pos, p in atts:
                cands = [pathroot.expand(p)] if p.startswith(("/", "~")) else [Path(tree) / p] if tree else []
                cands.append(Path.cwd() / p)
                if any(c.is_file() and c.resolve() in cited_paths for c in cands):
                    resolved.append((pos, p))
            if not resolved:
                continue
            if len(atts) == 1:
                return True
            if any(pos < wpos + len(words) for pos, _p in resolved) or re.search(r"\b(?:both|all|each)\b", pseg[:wpos + len(words)], re.I):
                return True
    return False


def exit_claims(lines, runs, in_fence):
    """[K4] findings and unchecked notes (m7-retrotool4fix r1, retrotool4 review P2 #1; m7-lane4harden1 r1, retrotool4fix
    review P2 #1): a stated exit status for a check (`- make hygiene: exit 0`) is compared with the check's retained runs
    (the cited runs when the logical line names an output that K3 cannot resolve, e.g. on an indented continuation line or
    by basename; otherwise the runs of the revision the claim is about). A single-line attachment path K3 already resolves
    stays [K3]'s so the same line is not reported twice."""
    found, notes = [], []
    for i, x in logical_lines(lines, in_fence):
        phys = _logical_span(lines, i, in_fence)
        for seg in u_segments(x):
            for kind, label, n, words in u_exit_claims(seg):
                cited = u_cited(runs, kind, x)
                if cited and _k3_resolves_exit(phys, cited, words, runs.tree):
                    continue
                if cited:
                    here = [o for o in cited if o["exit"] is not None]
                else:
                    here = [o for o in runs.of(kind) if runs.at(o, label) and o["exit"] is not None]
                exits = sorted({o["exit"] for o in here})
                if exits == [n] == [0] and any(exit0_failure(o) for o in here):
                    # m7-retrotool7 r1 (class 1): the exit agrees, the output's result line (or its failed-closed record,
                    # m7-checksumjob1fix1) does not
                    o = next(o for o in here if exit0_failure(o))
                    found.append(("K4", i, f"the line says `{words[:90]}`; `{u_name(runs.tree, o)}` of {kind} recorded exit 0, "
                                  f"but {exit0_failure(o)}: state the result the output's line gives"))
                    continue
                if not exits or exits == [n]:
                    continue
                rev = "BASE" if label == "base" else f"the tip {runs.head[:10]}" if runs.head else "the tip"
                kept = ", ".join(f"`{u_name(runs.tree, o)}` exit {o['exit']}" for o in here[:3])
                if n in exits:
                    if cited:
                        notes.append(("K4", i, f"the line says `{words[:90]}`; the cited runs of {kind} recorded "
                                      f"different exits ({kept}): unchecked; state each output's own exit"))
                    else:
                        notes.append(("K4", i, f"the line says `{words[:90]}`; the retained runs of {kind} at {rev} recorded "
                                      f"different exits ({kept}) and the line names none of them: unchecked; name the output"))
                else:
                    if cited:
                        found.append(("K4", i, f"the line says `{words[:90]}`, but the cited run(s) of {kind} "
                                      f"recorded {kept}: state the exit status the run recorded (paste `tools/checksummary.py "
                                      "summary`'s line)"))
                    else:
                        found.append(("K4", i, f"the line says `{words[:90]}`, but the retained run(s) of {kind} at {rev} "
                                      f"recorded {kept}: state the exit status the run recorded (paste `tools/checksummary.py "
                                      "summary`'s line)"))
    return found, notes


# U2: the chronology words, as (pattern, which side is earlier). `A precedes B`, `A before B`, `A, then B`, `A followed by B`:
# the left side is earlier; `A follows B`, `A after B`, `A preceded by B`: the right side is.
U2_WORDS = [(re.compile(r"\bpreceded by\b|\bfollows?\b(?! by)|\bfollowed\b(?! by)|\bafter\b|\blater than\b", re.I), "right"),
            (re.compile(r"\bfollowed by\b|\bprecedes?\b|\bpreceded\b|\bbefore\b|\bearlier than\b|\bthen\b", re.I), "left")]
U2_FIRST_RE = re.compile(r"\bfirst\b(?![- ]parent)", re.I)
U2_TOPIC_RE = re.compile(r"\bcommits?\b|\bextensions?\b|\bextended\b|\bedits?\b|\bclaim(?:ed| row)?\b|\brename[sd]?\b", re.I)
# a clause with fewer than two commits is noted unchecked only for a verb that orders two things (not a bare before/after/then)
U2_STRONG_RE = re.compile(r"\bprecede[sd]?\b|\bfollow(?:s|ed)\b|\bcame (?:before|after|first)\b|\b(?:earlier|later) than\b", re.I)
SHA_TOKEN_RE = re.compile(r"(?<![\w./-])`?([0-9a-f]{7,40})`?(?![\w-])")


def chronology(lines, tree, in_fence):
    """[U2] findings and unchecked notes: in each clause of the report (outside fences), a chronology word between commits
    the tree knows is checked against their ancestry: `A precedes B` needs A to be an ancestor of B. Commits on two lines of
    history, a clause with one commit, or a chronology about commits with none named, are unchecked."""
    found, notes, cache = [], [], {}

    def commit(s):
        if s not in cache:
            cache[s] = git(tree, "rev-parse", "--verify", "--quiet", f"{s}^{{commit}}")
        return cache[s]

    def order(a, b):
        """('<' when A is earlier than B, '>' when later, None when neither or A is B; how): by ancestry, else (two lines of
        history) by commit date, git log's own order."""
        if a == b:
            return None, None
        for x, y, r in ((a, b, "<"), (b, a, ">")):
            try:
                if gitrec.is_ancestor(tree, x, y):
                    return r, "ancestry"
            except gitrec.GitRecordError as e:          # no answer: never settled by the dates
                return None, f"their order cannot be read ({e})"
        ta, tb = (git(tree, "log", "-1", "--format=%ct", c) for c in (a, b))
        if ta and tb and ta.isdigit() and tb.isdigit() and ta != tb:
            return ("<" if int(ta) < int(tb) else ">"), "commit date"
        return None, None

    for i, x in logical_lines(lines, in_fence):
        if not (any(p.search(x) for p, _s in U2_WORDS) or U2_FIRST_RE.search(x)):
            continue
        for clause in u_segments(x):
            # a backtick span holding a space is a quotation (a command, another report's words), not this report's claim
            clause = re.sub(r"`[^`]*`", lambda m: " " * len(m.group(0)) if re.search(r"\s", m.group(0)) else m.group(0), clause)
            shas = [(m.start(), m.group(1), commit(m.group(1)), m.end()) for m in SHA_TOKEN_RE.finditer(clause)]
            shas = [x for x in shas if x[2]]
            kws = sorted([(m.start(), m.end(), side) for pat, side in U2_WORDS for m in pat.finditer(clause)]
                         + [(m.start(), m.end(), "first") for m in U2_FIRST_RE.finditer(clause)])
            kws = [k for j, k in enumerate(kws) if not any(o[0] <= k[0] < o[1] for o in kws[:j])]   # `followed by` once
            if not kws:
                continue
            if len(shas) < 2:
                if U2_STRONG_RE.search(clause) and (shas or U2_TOPIC_RE.search(clause)):
                    notes.append(("U2", i, f"chronology `{clause.strip()[:100]}` names {len(shas)} commit(s): unchecked "
                                  "(name both commits by sha to have it checked)"))
                continue
            claims = []
            for j, (a, b, side) in enumerate(kws):
                lo = kws[j - 1][1] if j else 0
                hi = kws[j + 1][0] if j + 1 < len(kws) else len(clause)
                left = [s for s in shas if lo <= s[0] < a]
                right = [s for s in shas if b <= s[0] < hi]
                if side == "first":
                    # only `first abc123` or `abc123 (...) came/was/is first`: `which first listed` orders no commit
                    near = right[:1] if right and re.fullmatch(r"[\s`*]*", clause[b:right[0][0]]) else []
                    if not near and left:
                        gap = clause[left[-1][3]:a]
                        if re.fullmatch(r"\s*(?:\([^)]*\)\s*)?(?:came|comes|was|is|landed|went in)\s+", gap):
                            near = left[-1:]
                    claims += [(near[0], s) for s in shas if near and s[2] != near[0][2]]
                    continue
                pairs = [(l, r) for l in left for r in right]
                claims += pairs if side == "left" else [(r, l) for l, r in pairs]
            for early, late in {(e[2], l[2]): (e, l) for e, l in reversed(claims)}.values():   # a pair once per clause
                rel, how = order(early[2], late[2])
                if rel == ">":
                    why = f"{late[1]} is an ancestor of {early[1]}" if how == "ancestry" else \
                        f"two lines of history; {late[1]}'s commit date is earlier"
                    found.append(("U2", i, f"`{clause.strip()[:100]}` puts {early[1]} before {late[1]}, but git's history has "
                                  f"{late[1]} first ({why}): correct the order"))
                elif rel is None and early[2] != late[2]:
                    notes.append(("U2", i, f"`{clause.strip()[:100]}`: {early[1]} and {late[1]}: "
                                  f"{how or 'on two lines of history with the same commit date'}: unchecked; drop the order claim, or name a commit that is an ancestor of the other"))
    return found, notes


# A negation anywhere earlier in the same sentence ("Do not say the orchestrator tests the lane tip.", "... is not done: the
# orchestrator tests ...") cancels a waiver phrase; one word of lookbehind missed both (toolcarry1 review #1, m7-toolcarry2). A negative
# authorization ("No waiver: the orchestrator tests the lane tip only after merge.", "no farm exemption") cancels it too; the
# affirmative waiver `no farm suite` itself is no negation (toolcarry2 review #1, m7-decompprep1).
WAIVER_NEGATION = re.compile(r"\b(?:not|never|cannot|nor)\b|n't\b|\bno\s+(?:\w+\s+)?(?:waiver|exemption)s?\b", re.I)


def brief_affirms(pattern, text):
    """True when `pattern` matches with no negation before the match's end in its clause: the sentence back to the last `;`,
    without parentheses closed before the match ("(not the game or the PC build): no farm test" still waives)."""
    for sentence in re.split(r"(?<=[.!?])\s+", text):
        for m in re.finditer(pattern, sentence, re.I):
            before = sentence[:m.start()].rsplit(";", 1)[-1]
            while True:
                shorter = re.sub(r"\([^()]*\)", " ", before)
                if shorter == before:
                    break
                before = shorter
            if not WAIVER_NEGATION.search(before + m.group(0)):
                return True
    return False


def brief_waives_farm(brief):
    """Only the brief can explicitly drop a farm obligation; a waiver of one suite keeps the other required."""
    text = re.sub(r"[`*]", "", brief or "")
    text = re.sub(r"\s+", " ", text)
    if brief_affirms(r"\bNO FARM ITEM\b[^.]*?\bdrop that check\b", text):
        return True
    # Current brief templates delegate final suites after the farm's retirement.
    # Read authorization only from the brief, never from the report being judged.
    if brief_affirms(r"(?<!the )\b(?:the )?orchestrator tests (?:the |your )?lane tip\b", text):
        return True
    if brief_affirms(r"\bno farm (?:suite|test)(?: of your own)?(?=\s*(?:[.(;:]|$))", text):
        return True
    required = {m.group(0) for kind, cmd in checksummary.brief_required(brief) if kind == "farm"
                for m in re.finditer(r"make pc-(?:san-)?test-farm\b", cmd)}
    waived = set()
    for command in required:
        name = re.escape(command)
        if "san-test" in command and brief_affirms(r"\bNO FULL SAN-TEST in this round\b", text):
            waived.add(command)
        if (brief_affirms(r"\b(?:skip|drop|waive|omit)\s+(?:the\s+)?" + name + r"\s+(?:item|check|suite)\b", text)
                or re.search(name + r"\s+(?:check|item|suite)\s+is\s+not\s+(?:needed|required)\b", text, re.I)):
            waived.add(command)
    return bool(required) and required <= waived


STEP0_MASTER_MERGE_RE = re.compile(r"^Merge branch '(?:master|" + re.escape(integration_branch()) + r")'(?: into \S+)?$")


def own_task_id(text, report_path=None):
    """The report's own task id (`m7-<name> rN` when known, else bare `m7-<name>`, else None)."""
    stem = task_stem_of(text, report_path)
    if stem:
        m = TASK_ATTEMPT_RE.fullmatch(stem)
        if m:
            return f"{m.group(1)} {m.group(2)}"
    return task_name(text, report_path)


REPORT_NAME_RE = re.compile(r"^(m7-[A-Za-z0-9-]+?)-(r\d+)-report\.md$")
WORKTREE_LINE_RE = re.compile(r"^Worktree:\s*`?([^`,\s]+)`?,\s*branch\s+`?([^`,;\s]+?)`?(?=[,;.\s]|$)")
CLAIM_LANE_RE = re.compile(r"^\|\s*`?([^|`\s]+)`?\s*\|")
RANGE_SHA_RE = re.compile(r"[0-9a-f]{7,40}")


def _names_task(text, task):
    """True when TEXT names task id TASK (`m7-<name> rN`, also as `mml-m7-<name>-rN`; a bare `m7-<name>` matches any attempt)."""
    for m in TASK_ATTEMPT_RE.finditer(text or ""):
        if f"{m.group(1)} {m.group(2)}" == task or (" " not in task and m.group(1) == task):
            return True
    return False


def _main_worktree(tree):
    common = git(tree, "rev-parse", "--path-format=absolute", "--git-common-dir")
    return Path(common).resolve().parent if common else None


def _brief_names_lane(brief, tree, branch):
    try:
        text = brief.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return False
    t = pathroot.host(Path(tree).resolve())
    names = {str(t)} | ({"~/" + t.name} if t.parent == pathroot.host(Path.home().resolve()) else set())
    return any(n in text for n in names) or bool(branch and re.search(r"\bbranch\W{0,2}" + re.escape(branch) + r"\b", text))


def lane_reports(tree, report_path, own_task, out_dirs=None, out_paths=None):
    """(reports, branch): the other tasks' reports of TREE's lane as [(task id, text, done)], from `m7-<name>-rN-report.md`
    in the report's own folder, `<tree>/.team` and the main worktree's `.team`. A report is the lane's when its first line
    `Worktree: PATH, branch NAME, ...` names TREE or its branch; without that line, when it lies in a lane worktree's own
    `.team`, or when its brief `<stem>-task.md` beside it names the worktree or the branch. The own task (any attempt) is
    left out; DONE means the report has its `STATUS:` line (else it is a draft). OUT_PATHS, a list when given, gets each kept
    report's file and, when the brief beside it decided, that brief (--list-inputs); the other reports' first lines and briefs
    are read only to leave them out."""
    own_name = own_task.split()[0]
    out_dirs = [] if out_dirs is None else out_dirs
    out_paths = [] if out_paths is None else out_paths
    branch = git(tree, "rev-parse", "--abbrev-ref", "HEAD")
    t = Path(tree).resolve()
    main = _main_worktree(tree)
    lane_team = t / ".team"
    dirs = [Path(report_path).resolve().parent] if report_path else []
    dirs += [lane_team] + ([main / ".team"] if main else [])
    own_file = Path(report_path).resolve() if report_path else None
    seen, out = set(), []
    for d in dict.fromkeys(dirs):
        out_dirs.append(d)
        try:
            files = sorted(d.glob("m7-*-report.md"))
        except OSError:
            continue
        for f in files:
            m = REPORT_NAME_RE.match(f.name)
            if not m or m.group(1) == own_name or f.resolve() == own_file:
                continue
            try:
                with f.open(encoding="utf-8", errors="replace") as fh:
                    first = fh.readline().strip()
            except OSError:
                continue
            w = WORKTREE_LINE_RE.match(first)
            sibling = f.with_name(f.name[:-len("-report.md")] + "-task.md")
            if w:
                ours = pathroot.expand(w.group(1)).resolve() == t or w.group(2) == branch
            else:
                ours = (d == lane_team and t != main) or _brief_names_lane(sibling, tree, branch)
            if not ours:
                continue
            out_paths.append(f)
            if not w and sibling.is_file():
                out_paths.append(sibling)
            try:
                text = f.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            tid = f"{m.group(1)} {m.group(2)}"
            if (tid, text) in seen:
                continue
            seen.add((tid, text))
            out.append((tid, text, any(STATUS_RE.match(x.strip()) for x in text.splitlines())))
    return out, branch


def _claims_diffs(tree, tip, head):
    """{commit: [(sign, line)]}: the docs/claims.md lines each first-parent non-merge commit in TIP..HEAD added or removed."""
    raw = git(tree, "log", "--first-parent", "-p", "-U0", "--format=%x00%H", f"{tip}..{head}", "--", "docs/claims.md") or ""
    out, cur = {}, None
    for line in raw.splitlines():
        if line.startswith("\x00"):
            cur = line[1:].strip()
            out[cur] = []
        elif cur and line.startswith(("+", "-")) and not line.startswith(("+++", "---")):
            out[cur].append((line[0], line[1:]))
    return out


def _own_claim_paths(tree, rev, own_task):
    """The paths the own task's rows in docs/claims.md at REV name (backticked, holding a `/` or a `.`), less docs/claims.md."""
    body = git(tree, "show", f"{rev}:docs/claims.md") or ""
    paths = set()
    for line in body.splitlines():
        if line.startswith("|") and _names_task(line, own_task):
            for tok in re.findall(r"`([^`\s]+)`", line):
                if ("/" in tok or "." in tok) and tok != "docs/claims.md" and not tok.startswith(("m7-", "mml-")):
                    paths.add(tok.rstrip("/"))
    return paths


def briefed_claims(chain, claims, branch, own_task, dirs, known):
    """[(task id, "", False)] for each other task whose docs/claims.md row (lane cell = BRANCH) a commit of CHAIN adds, that has
    no report yet (not in KNOWN) and whose brief `m7-<name>-rN-task.md` lies in one of DIRS: a task under way, a draft."""
    out = []
    for c in chain:
        for sign, x in claims.get(c, ()):
            m = CLAIM_LANE_RE.match(x)
            if sign != "+" or not m or m.group(1) != branch:
                continue
            for t in TASK_ATTEMPT_RE.finditer(x):
                tid = f"{t.group(1)} {t.group(2)}"
                if tid in known or _names_task(tid, own_task) or t.group(1) == own_task.split()[0]:
                    continue
                known.add(tid)
                if any((d / f"{t.group(1)}-{t.group(2)}-task.md").is_file() for d in dirs):
                    out.append((tid, "", False))
    return out


def report_scopes(tree, chain, reports, branch, claims):
    """{commit: task id} for the commits of CHAIN (TIP..HEAD, first parent, oldest first) another task of the lane owns: a
    finished report's review range `BASE..TIP` (the field, else the first "review range" line, as [T2] and tools/routelint.py
    [R1] read it) when its TIP lies on CHAIN; for a draft (no STATUS line) or a report without such a range, CHAIN from the
    commit that adds its docs/claims.md row (lane cell = BRANCH) up to its `Tested:` commit when that lies on CHAIN, else HEAD.
    A range end that is not a sha (`BASE..HEAD`, a branch name) names no fixed scope and falls back to the claim commit."""
    pos = {c: i for i, c in enumerate(chain)}
    owner = {}
    for tid, text, done in reports:
        lines = report_lines(text)
        f = field_range(lines)
        rng = f[0] if f else report_range(text)
        if (done and rng and all(RANGE_SHA_RE.fullmatch(r) for r in rng)    # `BASE..HEAD` or a branch name moves: no scope
                and any(c.startswith(rng[1]) for c in chain)):
            rbase = git(tree, "rev-parse", "--verify", "--quiet", rng[0] + "^{commit}")
            rtip = git(tree, "rev-parse", "--verify", "--quiet", rng[1] + "^{commit}")
            if rbase and rtip in pos:
                inside = set((git(tree, "rev-list", "--first-parent", f"{rbase}..{rtip}") or "").split())
                for c in chain[:pos[rtip] + 1]:
                    if c in inside:
                        owner.setdefault(c, tid)
                continue
        opener = next((c for c in chain for sign, x in claims.get(c, ()) if sign == "+" and _names_task(x, tid)
                       and (m := CLAIM_LANE_RE.match(x)) and m.group(1) == branch), None)
        if opener is None:
            continue
        end = len(chain) - 1
        tested = [m.group(1) for x in lines if (m := TESTED_RE.match(x))]
        if tested:
            t = git(tree, "rev-parse", "--verify", "--quiet", tested[-1] + "^{commit}")
            if t in pos and pos[t] >= pos[opener]:
                end = pos[t]
        for c in chain[pos[opener]:end + 1]:
            owner.setdefault(c, tid)
    return owner


def _touches(tree, sha, paths):
    """True when commit SHA changes a file at or under one of PATHS."""
    if not paths:
        return False
    files = (git(tree, "show", "--name-only", "--format=", sha) or "").split()
    return any(f == p or f.startswith(p + "/") for f in files for p in paths)


def later_task_moves(tree, tip, head, own_task, report_path=None):
    """[T1]/[T2] (m7-retrotool5 r1, m7-retrotool5fix r1, m7-prelint1 r1): when TIP is an ancestor of HEAD on HEAD's
    first-parent chain and every commit on that chain in TIP..HEAD belongs to another task, return the ordered unique list
    of those task ids (or `['master merge']` when only Step 0 merges follow); otherwise None. A commit belongs to another
    task when it is a Step 0 master merge (its second parent on master's first-parent history, or git's own subject
    `Merge branch 'master' ...`), when its subject names another task id (`m7-<name> rN`), when another task of the same
    lane owns it (`report_scopes`: a finished report's sha review range; for a draft, a report without such a range, or a
    task with a brief and no report yet (`briefed_claims`), the chain from the commit adding its claim row on this lane),
    or when it is a non-merge commit that comes before a commit so owned and touches no path the own task's claim rows
    name (a gap before a later task's BASE). A commit whose subject names OWN_TASK, or that adds or removes a
    docs/claims.md line naming it, always gives None, as does any commit after the last owned one, and so does a commit
    that `report_scopes` would give another task but that touches a path the own task's claim rows name (m7-prelint1fix1
    r1: own-claimed paths are vetoed inside later report ranges and claim scopes too, not only in gaps)."""
    if not (tree and tip and head and tip != head):
        return None
    if not gitrec.known_ancestor(tree, tip, head, "reportlint"):
        return None
    try:
        rows = [(sha, parents.split(), subj) for sha, parents, subj in
                gitrec.log(tree, ("%H", "%P", "%s"), "--first-parent", f"{tip}..{head}")]
    except gitrec.GitRecordError:
        return None
    if not rows or not rows[-1][1] or rows[-1][1][0] != tip or not own_task:
        return None
    rows.reverse()
    chain = [r[0] for r in rows]
    claims = _claims_diffs(tree, tip, head)
    if any(_names_task(x, own_task) for c in chain for _s, x in claims.get(c, ())):
        return None
    owner = master_fp = own_paths = None
    ids, gaps, last_owned = [], [], -1
    for i, (sha, parents, subj) in enumerate(rows):
        if _names_task(subj, own_task):
            return None
        if len(parents) >= 2:
            is_step0 = bool(STEP0_MASTER_MERGE_RE.match(subj))
            if not is_step0 and len(parents) == 2:
                if master_fp is None:
                    raw_fp = git(tree, "rev-list", "--first-parent", integration_branch())
                    master_fp = set(raw_fp.splitlines()) if raw_fp else set()
                is_step0 = parents[1] in master_fp
            if is_step0:
                continue
        found = [f"{m.group(1)} {m.group(2)}" for m in TASK_ATTEMPT_RE.finditer(subj)]
        if not found:
            if owner is None:
                dirs = []
                reports, branch = lane_reports(tree, report_path, own_task, dirs)
                reports += briefed_claims(chain, claims, branch, own_task, dirs, {r[0] for r in reports})
                owner = report_scopes(tree, chain, reports, branch, claims) if reports else {}
            if sha in owner:
                # m7-prelint1fix1 r1: a commit touching a path the own task's claim rows name is the own task's work,
                # whatever later report range or claim scope it sits in: never excuse it as another task's.
                if own_paths is None:
                    own_paths = _own_claim_paths(tree, tip, own_task)
                if _touches(tree, sha, own_paths):
                    return None
                found = [owner[sha]]
        if found:
            for tid in found:
                if tid not in ids:
                    ids.append(tid)
            last_owned = i
            continue
        if len(parents) >= 2:
            return None
        gaps.append(i)
    if gaps:
        if max(gaps) > last_owned:
            return None
        if own_paths is None:
            own_paths = _own_claim_paths(tree, tip, own_task)
        if any(_touches(tree, chain[i], own_paths) for i in gaps):
            return None
    return ids or ["master merge"]


def farm_evidence(lines, runs, brief, tree, head, tested, rbase=None, rtip=None, in_fence=None):
    """[F1]: a brief that requires a farm check (`make pc-test-farm` or `make pc-san-test-farm` among its checks, or the
    `Tested: <sha> (group <id>, PASS ...)` form) needs a passing farm run of the tip, or of a commit with the tip's tree: a
    retained farm output, or a farm line on the `Tested:` line, whose tested revision (the farm line's `rev`) is that. A farm
    run of an earlier tip or a dirty tree is a finding. A lane-tip delegation or explicit waiver in the brief drops
    the waived farm item (m7-lintcarry1 r1). A report-only waiver never drops a brief obligation, even for a docs-only range."""
    if brief is None or not head or not any(k == "farm" for k, _c in checksummary.brief_required(brief)):
        return []
    if brief_waives_farm(brief):
        return []
    line = tested[-1][0] if tested else len(lines) or 1
    seen = []
    for o in runs.of("farm"):
        if o["kind"] != "farm":
            continue
        rev = o["rev"]
        ok = checksummary.passed(o) and o["line"] and "PASS" in o["line"] and not o["farm_dirty"]
        if ok and (runs.at(o, "tip") or rev and farm_revision_matches(tree, rev, head, lines)):
            return []
        seen.append(f"`{u_name(tree, o)}` at {(rev or 'an unrecorded revision')[:10]}"
                    + ("" if ok else " (not a PASS)" if not o["farm_dirty"] else " (+dirty)"))
    for i, x in ([(line, lines[line - 1])] if tested else []):
        for m in re.finditer(r"pc-functest FARM: PASS \([^\n]*", x):
            rev, _groups, dirty = checksummary.farm_identity(m.group(0))
            if rev and not dirty and (runs.at({"rev": rev, "label": None}, "tip") or farm_revision_matches(tree, rev, head, lines)):
                return []
            if rev:
                seen.append(f"the Tested line's farm line at {rev[:10]}" + (" (+dirty)" if dirty else ""))
    where = "; ".join(seen) if seen else "no retained farm output, and no farm line on the `Tested:` line"
    deleg = " (the report hands it to the lane-tip test, but this brief requires its own)" if tested and re.search(
        r"lane[- ]tip|orchestrator", lines[line - 1], re.I) else ""
    return [("F1", line, f"the brief requires a farm check on the final tip {head[:10]}; the farm evidence is {where}{deleg}: "
             "run the farm on the tip (or a commit with its tree), retain it, and quote its line on `Tested:`")]


# --- [G1] [G2] [A1] [K5] (m7-retrotool7 r1, retro 2026-11-26 #1): the range's merges, renames out of protected paths, a brief's
# exact file set and the final tip's lane refs, each with a regression pair in tests/test_reportlint.py ---------------------------
G2_PROTECTED = ("config/", "docs/claims.md", "docs/claims-archive.md", "src/pc/functest/")  # functest list: fixtures, registry
G2_TABLES = ("docs/claims.md", "docs/claims-archive.md")            # the claims tables: each is that file (m7-claimsarch1)
A1_EXACT_RE = re.compile(r"^[\s>*_-]*(?:exact files?|files? \(exact\)|acceptance files?|only these files|files you may touch|"
                         r"(?:touch|edit|change) only(?: these files)?)[*_]*\s*:[*_]*\s*(.*)$", re.I)
A1_FILES_RE = re.compile(r"^[\s>*_-]*files?[*_]*\s*:[*_]*\s*(.*)$", re.I)
A1_BARE_RE = re.compile(r"(?<![\w/.~-])(?:[\w.*-]+/)+[\w.*-]*|(?<![\w/.~-])[\w*-]+\.(?:py|c|h|s|md|yaml|yml|txt|json|sh|press|toml)\b")
# every task's own claim row (lane rules), whatever the list says; the archive too: the sweep a lane runs after a master merge
# brought moved rows back appends there (m7-claimsarch1)
A1_ALWAYS = ("docs/claims.md", "docs/claims-archive.md")
# the refs given as every record's (`the lane refs of every retained record above`, `all runs share these refs`); a passage that
# says each output records its own snapshot attributes nothing (m7-stgfam5plus6 r1 report:104, the false-positive run)
K5_EVERY_RE = re.compile(r"lane refs?\s+(?:of|for|from|in)\s+(?:the\s+)?(?:every|all|each)\b(?:\s+\w+){0,3}?\s+(?:records?|runs?|outputs?)\b"
                         r"|\b(?:every|all|each)\b(?:\s+\w+){0,3}?\s+(?:records?|runs?|outputs?)(?:\s+\w+){0,2}?\s+(?:share|shares|carry|"
                         r"carries|hold|holds|have|has)\s+(?:these|the same|this|one)\b", re.I)


AUTHORIZED_MERGE_RE = re.compile(r"^Authorized merge: ([0-9a-fA-F]{7,40}) \((\S(?:.*\S)?)\)$")


def authorized_merges(brief, tree):
    """Exact, unfenced task-brief lines only; resolve abbreviated commit IDs without trusting moving refs."""
    out, fence = {}, None
    for number, text in enumerate((brief or "").splitlines(), 1):
        marker = re.match(r"^\s*(`{3,}|~{3,})", text)
        if marker:
            run = marker.group(1)
            if fence is None:
                fence = run
            elif run[0] == fence[0] and len(run) >= len(fence):
                fence = None
            continue
        if fence is not None:
            continue
        match = AUTHORIZED_MERGE_RE.fullmatch(text)
        if match:
            # Resolve an object ID prefix, never a branch/tag with a hex name.
            objects = (git(tree, "rev-parse", "--disambiguate=" + match.group(1).lower()) or "").splitlines()
            commits = [oid for oid in objects if git(tree, "cat-file", "-t", oid) == "commit"]
            if len(commits) == 1:
                out.setdefault(commits[0], (number, text))
    return out


def range_merges(tree, rbase, rtip, line, brief=None, infos=None):
    """[G1]: every merge commit on TIP's first-parent chain in BASE..TIP is a Step 0 master merge: two parents, the merged one on
    master's first-parent history. Merging another lane's branch, an own-task side branch, or anything under a `Merge branch
    'master'` subject whose parent is not master's needs an exact authorization of that parent in the task brief.
    The subject alone never counts. No `master` ref: a note."""
    try:
        log = gitrec.log(tree, ("%H", "%P", "%s"), "--first-parent", "--merges", f"{rbase}..{rtip}")
    except gitrec.GitRecordError as e:
        return [], [("G1", line, f"the merges of the review range cannot be read ({e}): unchecked, not a pass")]
    if not log:
        return [], []
    raw = git(tree, "rev-list", "--first-parent", integration_branch())
    if not raw:
        return [], [("G1", line, "the review range holds merge commits and the tree has no `master` ref: whether each is a Step 0 "
                     "master merge is unchecked, not a pass; run reportlint in a worktree that has the `master` branch")]
    fp, out = set(raw.splitlines()), []
    authorized = authorized_merges(brief, tree)
    for sha, parents, subj in log:
        parents = parents.split()
        if len(parents) == 2 and parents[1] in fp:
            continue
        if len(parents) == 2 and parents[1] in authorized:
            number, text = authorized[parents[1]]
            if infos is not None:
                infos.append(f"[G1-info] merge {sha[:10]} accepted by brief line {number}: `{text}`")
            continue
        side = parents[1:] or ["?"]
        names = ", ".join(f"{p[:10]} ({git(tree, 'name-rev', '--name-only', '--refs=refs/heads/*', p) or 'no branch'})" for p in side)
        out.append(("G1", line, f"the merge {sha[:10]} `{subj[:70]}` in the review range is not a Step 0 master merge: its merged "
                    f"parent(s) {names} are not on master's first-parent history and have no matching authorization in the task brief. "
                    "Use an exact brief line `Authorized merge: <sha> (<reason>)` for the merged parent, "
                    "take the work through master, or revert the merge"))
    return out, []


def commit_task(tree, sha, subject, own_task):
    """The task (`m7-NAME rN`) a commit SUBJECT names, else OWN_TASK: `claimslint.commit_task` (moved there, m7-gateclaims1)."""
    return claimslint.commit_task(tree, sha, subject, own_task)


def claim_coverage(tree, rbase, rtip, line, own_task, infos=None, brief=None):
    """[X1] (m7-retrotool16 r1, retro 2026-12-02 #1): claimslint's --range claim coverage over the review range. Each commit is judged
    by claimslint.attributed_findings using its subject, claim-row change or unique same-lane parent coverage, then the reporting
    task as fallback. No attempt in the task id, or a git error: a note, no pass. A repo with no docs/claims.md at either end (a synthetic one)
    is not covered: info only. A BRIEF that says "no claim rows" (`claimslint.brief_exemption`; m7-postsweep1, rel10name1 review P3)
    waives the own task's edits in commits whose parent holds no row of it (info); other tasks' commits are judged as before."""
    if not own_task or " " not in own_task:
        return [], [("X1", line, "the report's own task attempt (`m7-NAME rN`) is unknown: its claim coverage is unchecked, not a pass")]
    has = lambda rev: subprocess.run(["git", "cat-file", "-e", f"{rev}:{claimslint.CLAIMS}"], cwd=tree,
                                     capture_output=True).returncode == 0
    if not (has(rbase) or has(rtip)):
        if infos is not None:
            infos.append(f"[X1-info] no {claimslint.CLAIMS} at BASE or TIP: claim coverage not run")
        return [], []
    try:
        exempt = claimslint.brief_exemption(brief) if brief else None
        found, counts, others = claimslint.attributed_findings(rbase, rtip, own_task, cwd=tree, exempt=bool(exempt))
    except (ValueError, subprocess.CalledProcessError, OSError) as error:
        return [], [("X1", line, f"claim coverage unchecked ({str(error)[:120]}): not a pass")]
    if exempt and infos is not None:
        infos.append(f"[X1-info] the brief exempts claim rows (\"{exempt[:100]}\"): {counts['waived']} path edit(s) of commits "
                     "with no row of the task waived")
    if others and infos is not None:
        infos.append(f"[X1-info] {len(others)} commit(s) judged against their own task's claim rows: "
                     f"{claimslint.describe_others(others, 5)}")
    out = [("X1", line, f"{x}; claim the path in a commit before the edit and keep the row live until the last commit "
                        "(`tools/claimslint.py --range BASE..TIP --task ID`)") for x in found[:40]]
    if len(found) > 40:
        out.append(("X1", line, f"... and {len(found) - 40} more uncovered path edit(s) (`tools/claimslint.py --range` lists them)"))
    return out, []


def protected_lines(tree, rbase, rtip, line, brief, infos=None):
    """[X3] (m7-retrotool23 r1, retro 2026-12-06 #3): tools/protectlint.py over the review range when the brief's checks name it, with
    the brief's `Protect-allow:` lines. -> (findings, unchecked notes)."""
    if not brief or not any(Path(w[0]).name == "protectlint.py" for _c, w in brief_checks(brief)):
        return [], []
    try:
        found, merged, stats = protectlint.range_findings(rbase, rtip, cwd=tree, allow=protectlint.brief_allows(brief))
    except (ValueError, subprocess.CalledProcessError, OSError) as error:
        return [], [("X3", line, f"protected lines unchecked ({str(error)[:120]}): not a pass")]
    if infos is not None:
        infos.append(f"[X3-info] protectlint: {len(found)} finding(s), {stats['protected']} protected BASE line(s) in "
                     f"{stats['files']} changed file(s)" + (f"; {len(merged)} changed by merge commits (not counted)" if merged else ""))
    out = [("X3", line, f"{protectlint.fmt(r)}: restore the BASE line (and its comment), or ask for a `Protect-allow:` line in the "
                        "brief") for r in found[:40]]
    if len(found) > 40:
        out.append(("X3", line, f"... and {len(found) - 40} more protected line(s) changed (`tools/protectlint.py --range` lists them)"))
    return out, []


SUBREC_SUMMARY_RE = re.compile(r"subreclint: (0|[1-9][0-9]*) finding\(s\)")
SUBREC_FINDING_RE = re.compile(r"(?P<site>[^\s:]+:[1-9][0-9]*) .+? \+(?:0x[0-9a-fA-F]+|\?) \S+ (?:M33|unproven|width|sign|cast-sign|rename|stride): .+")


def subrec_evidence(tree, base, tip, lines, brief, runs):
    """[X4] Quoted subreclint result, corroborated by the existing retained MJS record parser.

    Exactly one summary in Checks, a range and its job ID there, and every diagnostic
    quoted there. Positive counts require a separate explicit disposition per site.
    No build or scheduler query: Runs/checksummary already parse job identity and revision.
    """
    if not brief or not any(Path(w[0]).name == "subreclint.py" for _c, w in brief_checks(brief)):
        return []
    fail = lambda n, why: [("X4", n, "subreclint not proven at the tip: " + why)]
    if not (tree and base and tip):
        return fail(1, "review range BASE..tip not resolvable")
    checks, active, level = [], False, 0
    for n, text in enumerate(lines, 1):
        heading = re.match(r"^(#{1,6})\s+(.+?)\s*$", text)
        if heading:
            if active and len(heading[1]) <= level:
                active = False
            if heading[2].lower() == "checks":
                active, level = True, len(heading[1])
        elif active:
            checks.append((n, text.strip().strip("- >`")))
    summaries = [(n, int(m[1])) for n, x in checks if (m := SUBREC_SUMMARY_RE.fullmatch(x))]
    if len(summaries) != 1:
        return fail(1, "quote exactly one `subreclint: N finding(s)` summary in Checks")
    number, count = summaries[0]
    if any("subreclint:" in x and not SUBREC_SUMMARY_RE.fullmatch(x) for _, x in checks):
        return fail(number, "tool-error or unparsed subreclint result in Checks")
    quoted = "\n".join(x for _, x in checks)
    ranges = [tuple(x.split("..")) for x in H7_RANGE_RE.findall(quoted) if ".." in x]
    if not any(same_rev(tree, a, base) and same_rev(tree, b, tip) for a, b in ranges):
        return fail(number, "Checks must name the review range BASE..tip")
    def run_range(o):
        if o.get("range"):
            return o["range"]
        spans = [tuple(x.split("..")) for x in H7_RANGE_RE.findall(o.get("command") or "") if ".." in x]
        return spans[0] if len(set(spans)) == 1 else (None, None)

    candidates = [o for o in runs.of("subreclint") if o.get("mjs_job") and o.get("rev")
                  and same_rev(tree, o["rev"], tip) and _finished(o) and o.get("dirty") == "0"
                  and all(span := run_range(o))
                  and same_rev(tree, span[0], base) and same_rev(tree, span[1], tip)
                  and re.search(r"(?<![\w-])" + re.escape(o["mjs_job"]) + r"(?![\w-])", quoted)]
    for o in candidates:
        try:
            _, body = checksummary.read_header(Path(o["path"]).read_text(errors="replace"))
        except OSError:
            continue
        raw = [x for x in body.splitlines() if x.strip()]
        summary = f"subreclint: {count} finding(s)"
        summaries_at = [i for i, x in enumerate(raw) if x.startswith("subreclint:")]
        if len(summaries_at) != 1 or raw[summaries_at[0]] != summary:
            continue
        end = summaries_at[0]
        diagnostics = raw[max(0, end - count):end]
        # The retained exit belongs to the whole job: a batch may handle lint's 1.
        # The exact summary and diagnostic count below prove the lint result.
        if (o["exit"] not in (0, 1) or len(diagnostics) != count
                or not all(SUBREC_FINDING_RE.fullmatch(x) for x in diagnostics)
                or sum(bool(SUBREC_FINDING_RE.fullmatch(x)) for x in raw) != count):
            continue
        if any(x not in [q for _, q in checks] for x in diagnostics):
            continue
        sites = {SUBREC_FINDING_RE.fullmatch(x)["site"] for x in diagnostics}
        missing = []
        for site in sorted(sites):
            disposed = False
            for text in lines:
                m = re.fullmatch(r"[\s*-]*" + re.escape(site)
                                 + r": (?:kept raw: (?P<reason>\S.*)|fixed in (?P<rev>[0-9a-f]{7,40}): (?P<fix>\S.*))", text)
                if not m:
                    continue
                if m["reason"]:
                    disposed = True
                elif checksummary.resolve(tree, m["rev"]) and checksummary.is_ancestor(tree, m["rev"], tip) \
                        and checksummary.is_ancestor(tree, base, m["rev"]) and not same_rev(tree, m["rev"], base):
                    disposed = True
            if not disposed:
                missing.append(site)
        if missing:
            return fail(number, "no disposition for " + ", ".join(missing))
        return []
    return fail(number, "no matching finished MJS record, quoted diagnostics and exact summary for BASE..tip")


X2_COUNTS = (r"\d+ (?:failed|passed|skipped|errors?|deselected|xfailed|xpassed|warnings?)"
             r"(?:, \d+ (?:failed|passed|skipped|errors?|deselected|xfailed|xpassed|warnings?))*(?: in [\d.]+s(?: \([\d:]+\))?)?")
X2_AT = r"at (?:the )?(BASE|tip|HEAD|[0-9a-f]{7,40})"
X2_LINE_RE = re.compile(rf"(?P<cmd>\S.*?)(?: {X2_AT})?: (?P<counts>{X2_COUNTS})(?: {X2_AT})?(?: \(MJS [0-9a-f-]+\))?\.?")
X2_RECORD_RE = re.compile(rf"- [^:`]+: (?:no summary line; its last line )?`=*\s*(?P<counts>{X2_COUNTS})[^`]*`"
                          r"(?: at (?P<label>BASE|tip)(?: \(by its file name\))?)? "
                          r"\(exit \w+; `(?P<cmd>[^`]*)`; range \S+ at (?P<rev>[0-9a-f]{7,40})\b.*")
X2_FLAG_RE = re.compile(r"-[qvs]+|-r\w+|--(?:tb|basetemp|color)=\S+|--no-header")
X2_SUITE_RE = re.compile(r"mergetests|pytest|tests/test_\w+\.py", re.I)
X2_FAILED_RE = re.compile(r"\b[1-9]\d* (?:failed|failures?|errors?)\b", re.I)
X2_FAILWORD_RE = re.compile(r"\bfail(?:s|ed|ing|ures?)?\b", re.I)
X2_ZERO_RE = re.compile(r"\b0 (?:failed|failures?|errors?)\b", re.I)
X2_BASE_COUNT_RE = re.compile(r"\bBASE\b(?!=).*\b\d+ passed\b|\b\d+ passed\b.*\bBASE\b(?!=)")


def _x2_selection(cmd):
    """The files (or whole suite) a test command runs, as a frozenset; None for a command this does not model (a shell line, `-k`,
    `-x`, ...), whose selection or failure count would be a guess."""
    try:
        words = shlex.split(cmd)
    except ValueError:
        return None
    for name in ("mergetests", "mergetests-range"):
        if words in ([name], ["make", name]) or (words[:2] == ["make", name] and len(words) == 3 and words[2].startswith("BASE=")):
            return frozenset({name})
    if "pytest" in words:
        i = words.index("pytest")
        if not re.fullmatch(r"(?:timeout \d+ )?(?:nice )?(?:\S*python3? -m )?", "".join(w + " " for w in words[:i])):
            return None
        words = words[i + 1:]
        if not words:
            return frozenset({"pytest"})
    out, value = set(), False
    for w in words:
        if value:
            value = False
        elif w in ("-p", "-n", "--basetemp"):
            value = True
        elif re.fullmatch(r"tests/[\w/]+\.py(?:::\S+)?", w):
            out.add(w)
        elif not X2_FLAG_RE.fullmatch(w):
            return None
    return frozenset(out or {"pytest"})


def _x2_run(x, rbase=None, rtip=None):
    """("BASE" or "tip", selection, failure count, revision stated) of a report line in one of the two fixed forms, else None.
    A sha counts only as a prefix of RBASE or RTIP (full ids); any other revision is neither run."""
    m = X2_RECORD_RE.fullmatch(x.strip())
    if m:
        at = [m["rev"]]                    # the recorded revision, never the label
    else:
        m = X2_LINE_RE.fullmatch(re.sub(r"^\s*[-*]\s+|[`*]", "", x).strip())
        if not m:
            return None
        at = [g for g in (m[2], m[4]) if g]
    sel = _x2_selection(m["cmd"])
    if sel is None or len(at) > 1:
        return None
    rev = at[0] if at else "tip"
    if rev not in ("BASE", "tip", "HEAD"):
        rev = next((name for name, full in (("BASE", rbase), ("tip", rtip)) if full and full.startswith(rev)), None)
        if not rev:
            return None
    return "BASE" if rev == "BASE" else "tip", sel, sum(int(n) for n in re.findall(r"(\d+) (?:failed|errors?)", m["counts"])), bool(at)


def carried_failures(lines, rbase=None, rtip=None):
    """[X2] findings and unparsed notes. Facts come from `_x2_run` lines alone (retro 2026-12-03 #2); the last run listed for a
    revision and selection counts, but one that states no revision never lowers a count. Another line that states a test failure
    or a BASE count, or a run at a revision that is neither RBASE nor RTIP, is a note, no pass and no finding."""
    tips, bases, out, notes = {}, {}, [], []
    for i, x in enumerate(lines, 1):
        x = diagnostic_cut(x)
        run = _x2_run(x, rbase, rtip)
        if run:
            where, sel, n, stated = run
            into = bases if where == "BASE" else tips
            if stated or sel not in into or n >= into[sel][1]:
                into[sel] = (i, n)
            continue
        rest = X2_ZERO_RE.sub("", x)
        fixed = X2_RECORD_RE.fullmatch(x.strip()) or X2_LINE_RE.fullmatch(re.sub(r"^\s*[-*]\s+|[`*]", "", x).strip())
        other_rev = fixed and _x2_selection(fixed["cmd"]) is not None
        if other_rev or X2_FAILED_RE.search(rest) or (X2_SUITE_RE.search(x) and (X2_FAILWORD_RE.search(rest) or X2_BASE_COUNT_RE.search(x))):
            notes.append(("X2", i, f"unparsed: {x.strip()[:200]}"))
    for sel, (i, n) in sorted(tips.items(), key=lambda t: t[1]):
        if not n:
            continue
        what = f"{n} failure(s) at the tip in {', '.join(sorted(sel))}"
        wider = [v for s, v in bases.items() if all(f in s or f.split("::")[0] in s for f in sel)]
        if not wider:
            out.append(("X2", i, f"{what} and no BASE run of the same files: run them at BASE with the same command and give its line "
                                 "(`pytest tests/test_a.py at BASE: 1 failed, 20 passed`)"))
            continue
        at_base = bases[sel][1] if sel in bases else min(v[1] for v in wider)
        if n > at_base:
            out.append(("X2", i, f"{what}, {at_base} at BASE: a tip-only failure is the range's regression; fix it in the range, "
                                 "do not carry it"))
        elif sel not in bases:
            notes.append(("X2", i, f"{what}: the BASE run covers other files too, so its {at_base} failure(s) may be theirs"))
    return out, notes


def _g2_root(path):
    return next((r for r in G2_PROTECTED if path == r or r.endswith("/") and path.startswith(r)), None)


def rename_outs(tree, rbase, rtip, line):
    """[G2]: a rename in BASE..TIP moving a file out of a protected path (`config/`, `docs/claims.md`, the functest list under
    `src/pc/functest/`) without the matching table update: docs/claims.md always (the claims table is that file); a config
    file whose old path a tracked file outside docs/ still names at TIP; a functest fixture whose test the registry under
    src/pc/functest/ still lists (`functest_<stem>` or `"<stem>"`)."""
    try:
        changes = gitrec.changes(tree, "-M", rbase, rtip)
    except gitrec.GitRecordError:
        return [("G2", line, f"cannot list the renames of {rbase[:10]}..{rtip[:10]}: rename-outs are unchecked, which is no pass; "
                                    "name a review range whose ends are commits of this tree")]
    out = []
    for st, _score, old, new in changes:
        root = _g2_root(old) if st == "R" else None
        if not root or _g2_root(new) == root and root not in G2_TABLES:
            continue
        if root in G2_TABLES:
            why = "the claims table is that file (claimslint and every lane read it there)"
        elif root == "config/":
            # the old path whole, or its quoted file name on a line that names config (`ROOT / "config" / "foo.yaml"`)
            hits = git(tree, "grep", "-I", "-n", "-E", "-e", re.escape(old), "-e", f"[\"']{re.escape(Path(old).name)}[\"']", rtip,
                       "--", ".", ":(exclude)docs/", ":(exclude).team/")
            left = sorted({h.split(":")[1] for h in (hits or "").splitlines() if h.count(":") >= 3 and (
                old in h.split(":", 3)[3] or re.search(r"(?i)\bconfig\b", h.split(":", 3)[3]))})
            if not left:
                continue
            why = "tracked files still name the old path at the tip: " + ", ".join(left[:4])
        else:
            stem = Path(old).stem
            left = git(tree, "grep", "-l", "-E", "-e", rf"functest_{re.escape(stem)}\b|\"{re.escape(stem)}\"", rtip, "--",
                       "src/pc/functest/")
            if not left:
                continue
            why = "the functest registry still lists it at the tip: " + ", ".join(x.split(":", 1)[-1] for x in left.splitlines()[:4])
        out.append(("G2", line, f"the range renames `{old}` out of the protected path `{root}` (to `{new}`) without the matching "
                    f"table update: {why}. Update the table in the range, or move the file back"))
    return out


def _a1_paths(text):
    spans = re.findall(r"`([^`\n]+)`", text)
    if spans:
        return [x.strip().rstrip(".,;") for x in spans if re.fullmatch(r"[\w./*~-]+", x.strip()) and ("/" in x or "." in x.strip(".,;"))]
    return [m.group(0).rstrip(".,;") for m in A1_BARE_RE.finditer(re.sub(r"\([^)]*\)", " ", text))]


def _a1_covers(pats, f):
    import fnmatch
    return f in A1_ALWAYS or any(f == p or p.endswith("/") and f.startswith(p) or "*" in p and fnmatch.fnmatch(f, p) for p in pats)


def acceptance_files(brief, tree, rbase, rtip, line):
    """[A1]: a brief line naming the exact files the task may touch (`Exact files:`, `Files (exact):`, `Acceptance files:`,
    `Touch only these files:`): a file the range's own commits (first parent, no merges) change and the list does not cover
    (a path, a `dir/` prefix or a glob; docs/claims.md always) is a finding. An exact line with no path it can read, and a plain
    `Files:` line with paths (which may not be the whole set) that the range goes past, are unchecked notes."""
    if not brief:
        return [], []
    exact, plain, unread = [], [], []
    for x in brief.splitlines():
        m = A1_EXACT_RE.match(x)
        if m:
            got = _a1_paths(m.group(1))
            (exact.extend(got) if got else unread.append(x.strip()[:80]))
            continue
        m = A1_FILES_RE.match(x)
        if m:
            plain += _a1_paths(m.group(1))
    if not (exact or plain or unread):
        return [], []
    raw = git(tree, "log", "--first-parent", "--no-merges", "--no-renames", "--name-only", "--format=", f"{rbase}..{rtip}")
    files = sorted({f for f in (raw or "").splitlines() if f.strip()})
    found, notes = [], []
    if unread:
        notes.append(("A1", line, f"the brief's exact file list `{unread[0]}` cannot be parsed reliably (no path read from it): "
                      "the range's file set is unchecked against it, which is no pass; list the files the range changes in the report, "
                      "each with the brief item that allows it"))
    if exact:
        extra = [f for f in files if not _a1_covers(exact, f)]
        if extra:
            found.append(("A1", line, f"the brief names the exact files the task may touch ({', '.join(exact[:6])}); the range's own "
                          f"commits also change {', '.join(extra[:6])}{', ...' if len(extra) > 6 else ''}: revert those edits, or "
                          "say in the report which ruling allows them"))
    elif plain:
        extra = [f for f in files if not _a1_covers(plain, f)]
        if extra:
            notes.append(("A1", line, f"the brief's `Files:` line names {', '.join(plain[:6])}; the range's own commits also change "
                          f"{', '.join(extra[:6])}{', ...' if len(extra) > 6 else ''}: the list may not be the exact set (it "
                          "cannot be told), so this is unchecked, not a pass; say in the report which brief item allows each extra file"))
    return found, notes


def lane_ref_snapshots(lines, runs, in_fence):
    """[K5] (stgapply71 review P2, lane4harden1 review :5/:7): a lane-refs passage naming no output (those are [K1]'s) gives the
    final tip's refs: refs only an earlier run (BASE, an earlier tip) recorded, while runs of the tip recorded others, are a
    finding unless the passage says they are an earlier run's; a passage that gives its refs as every record's (`every
    retained record`, `all runs`) must agree with each run of the tip (else each run) on each branch it records."""
    outs = [o for o in runs.outs if o["lane_refs"]]
    if not outs:
        return []
    tip = [o for o in outs if o["label"] != "base" and runs.at(o, "tip")]
    lanes = set().union(*(o["lane_refs"] for o in outs))
    alt = "|".join(sorted((re.escape(n) for n in lanes), key=len, reverse=True))
    pair_re = re.compile(rf"(?<![\w/.~-])({alt})(?:['’]s)?`?\s*(?:@|=|:|\bat\b)?\s*`?([0-9a-f]{{7,40}})\b")
    agree = lambda a, b: len(min(a, b, key=len)) >= 7 and (a.startswith(b) or b.startswith(a))
    names = [Path(o["path"]).name for o in runs.outs]
    out, k = [], 0
    while k < len(lines):
        x = lines[k]
        if in_fence(k + 1) or not re.search(r"lane refs?\b", x, re.I):
            k += 1
            continue
        j = k + 1
        while j < len(lines) and lines[j].strip() and not re.match(r"\s*(?:[-*]\s|#+\s|\d+\.\s|```|\|)", lines[j]):
            j += 1
        passage = " ".join(y.strip() for y in lines[k:j])
        line_no, k = k + 1, j
        if DIAG_PREFIX_RE.match(x) and re.search(r"reportlint(?:\.py)?`?\s*(?::|\s+ack\b)", x):
            continue
        if E2_EARLIER_RE.search(passage) and not E2_CURRENT_RE.search(passage) or any(n and n in passage for n in names):
            continue
        pairs = {}
        for b, sha in pair_re.findall(passage):
            pairs.setdefault(b, sha)
        if not pairs:
            continue
        fits = lambda o: any(b in o["lane_refs"] for b in pairs) and all(
            agree(sv, o["lane_refs"][b]) for b, sv in pairs.items() if b in o["lane_refs"])
        if K5_EVERY_RE.search(passage):
            bad = [(o, b) for o in (tip or outs) for b, sv in pairs.items() if b in o["lane_refs"] and not agree(sv, o["lane_refs"][b])]
            if bad:
                out.append(("K5", line_no, "the lane refs are given as every record's, but the records disagree: " + "; ".join(
                    f"`{u_name(runs.tree, o)}` recorded {b} {o['lane_refs'][b][:10]} (stated {pairs[b][:10]})" for o, b in bad[:4])
                    + ": give each record's own refs, or group the records whose refs agree"))
            continue
        if not tip or any(fits(o) for o in tip):
            continue
        early = [o for o in outs if o not in tip and fits(o)]
        if early:
            o, t = early[0], tip[0]
            out.append(("K5", line_no, f"the lane refs ({', '.join(f'{b} {sv[:10]}' for b, sv in pairs.items())}) are the earlier run "
                        f"`{u_name(runs.tree, o)}`'s (at {(o['rev'] or 'an unrecorded revision')[:10]}), not the final tip's: "
                        f"`{u_name(runs.tree, t)}` recorded " + ", ".join(f"{b} {sv[:10]}" for b, sv in t["lane_refs"].items()
                                                                           if b in pairs)
                        + ": paste the tip run's refs (`tools/checksummary.py summary`), or say they are the earlier run's"))
    return out


# --- [O1]-[O9] obligation tables (m7-retrotool9 r1, retro 2026-11-27 #2) -------------------------------------------
# What reviews kept finding missing from a report's obligation table, read from the brief: a mandatory baseline census, each carried
# repair of "Also first", a naming row, each specified experiment; a demotion no `Demote` line names (tools/demotecheck.py does the
# measuring and the naming, nothing is duplicated here); a tier the report states that the tree does not have; a FAKEMATCH marker
# citing a sibling where it is not. (The release-recipe checks [L1]/[L2] were removed in m7-retrotool9fix r4: docs/recipelint-spec.md.)
# Each has a regression pair in tests/test_reportlint.py.
#
# How the brief is read: paragraph by paragraph, without its `## Why` / `## The ruling` sections (context, not work) and without the
# standing paragraphs every brief repeats (**Obligation table**, **No demotions**, **No token-spending waits**), whose words would
# otherwise make every task owe a census and a demotion row. What is not parsed: an obligation said only in prose outside those
# patterns (no census/baseline word, no "Also first" line, no naming-row phrase, no experiment noun), and whether a row's evidence
# really proves its result (the reviewer reads that).
O_SKIP_SECTION_RE = re.compile(r"^#{1,3}\s+(?:why\b|the ruling\b)", re.I)
O_BOILER_RE = re.compile(r"^\W*\*\*(?:obligation table|no demotions unless named|no token-spending waits)\b", re.I)
O_TABLE_ASK_RE = re.compile(r"^\W*\*\*obligation table\b", re.I | re.M)
O_OBL_HEAD_RE = re.compile(r"obligation", re.I)
O_RESULT_HEAD_RE = re.compile(r"^\W*(?:result|disposition|outcome|status|verdict)\b", re.I)
O_EMPTY_RE = re.compile(r"^(?:|-+|—|–|\?+|pending\b.*|tbd\b.*|todo\b.*|tba\b.*)$", re.I)
O_TRIAGE_RE = re.compile(r"^(?:closed as )?triag(?:e|ed)\b", re.I)
O_CARRIED_HEAD_RE = re.compile(r"^#{1,4}\s.*\bcarried\b", re.I)
O_CARRIED_LINE_RE = re.compile(r"^\W*\**carried\b", re.I)
O_UNRESOLVED_RE = re.compile(r"\b(?:unresolved|not done|carried|open|blocked|not run|deferred|left open|outstanding)\b", re.I)
# a census the brief asks for (`baseline census`, `census of`, `run a census`), not one it cites (`the census lists`: stgfam5plus6)
O_CENSUS_RE = re.compile(r"\b(?:baseline|full|complete|mandatory|required|fresh|new|own)\s+(?:\w+\s+)?census\b|\bcensus (?:of|for|over|at)\b"
                         r"|\b(?:run|do|take|make|generate|record|produce|write|add|repeat|redo)\s+(?:a |the |an? |its |one )?(?:\w+\s+)?census\b|\bbaseline\b[^.]{0,160}?\b(?:every|each|all)\b[^.]{0,80}?\bfindings?\b"
                         r"|\b(?:every|each|all)\b[^.]{0,80}?\bfindings?\b[^.]{0,160}?\bbaseline\b", re.I)
O_CENSUS_WORD_RE = re.compile(r"\b(?:census|baseline)\b", re.I)
O_CENSUS_ROW_RE = re.compile(r"\b(?:census|baseline|measur\w*|inherit\w*|findings?|finding\(s\)|entries|count\w*|clean)\b", re.I)
O_LINTS = ("formlint", "devicelint", "extentlint", "fakematch", "tablecheck", "claimslint", "wrappers", "namepreflight")
O_ALSO_RE = re.compile(r"^\W*(?:\d+[.)]\s*)?\**also first\b([^:]*):\**\s*(.*)$", re.I)
O_NONE_RE = re.compile(r"^\W*none\b", re.I)
O_FINDING_ID_RE = re.compile(r"\bP[0-4](?:\s*#\d+)?(?!\w)")
O_ITEM_SPLIT_RE = re.compile(r"(?:^|\s)\((\d+)\)\s")
O_REF_RE = re.compile(r"\bm7-([a-z0-9]+?)(?:-r\d+(?:-(?:review|report|task)(?:\.md)?)?\b|\s+r\d+\b)", re.I)
O_PATH_RE = re.compile(r"(?<![\w/.~-])((?:[\w.-]+/)+[\w.-]+\.(?:py|c|h|md|yaml|yml|sh|txt|json|press|lua))(?::\d+)?")
O_NAMING_RE = re.compile(r"\bnaming[- ]pass\b|\bnaming rows?\b|`?## Names`? rows?\b|\bname rows?\b", re.I)
O_NAMING_ROW_RE = re.compile(r"\bnam(?:e|es|ed|ing)\b|\brenam", re.I)
O_DO_HEAD_RE = re.compile(r"^#{1,3}\s+do\b", re.I)
O_ITEM_RE = re.compile(r"^\s*(\d+)[.)]\s+(.*)$")
O_EXPERIMENT_RE = re.compile(r"\bexperiments?\b|\breference (?:runs?|traces?|comparisons?)\b|\bA/B\b|\bablations?\b|\bbisect(?:ion)?\b"
                             r"|\bcompare (?:\w+ ){0,2}stage by stage\b|\b(?:probe|trial) runs?\b", re.I)
# a row's own item references: `Do 2`, `item 2`, `step 2`, `#2` (not a review finding's `P2 #1`), a leading `2.`
O_ROW_ITEM_RE = re.compile(r"\b(?:brief |Do )?(?:item|step|Do)\s*#?(\d+)\b|(?<!P\d )(?<!P\d)#(\d+)\b|^\W*\|?\s*\**(\d+)[.)\s]", re.I)
O_BOLD_LABEL_RE = re.compile(r"^\W*\*\*([^*]{3,60}?)[:.]?\*\*")
O_STOP = {"with", "from", "into", "each", "every", "their", "this", "that", "named", "next", "step", "steps", "item", "only"}
O_SUBST_RE = re.compile(r"\bsubstitut\w*|\binstead of\b|\bin place of\b|\breplaced (?:by|with)\b|\brather than\b", re.I)
O_PASS_RE = re.compile(r"\b(?:PASS(?:ED)?|done|complete[d]?)\b", re.I)
O_TIER_RE = re.compile(r"\b(MATCHING|FAKEMATCH|FUNCTIONAL|INCLUDE_ASM|ASM)\b")
O_TIER_NOT_RE = re.compile(r"\b(?:for|from|not|refused|than|of|no|nor|without|was|were|vs\.?|versus|against)\W+(?:\w+\W+){0,1}$", re.I)
O_TIER_ARROW_RE = re.compile(r"(?:->|→|=>)\s*`?(MATCHING|FAKEMATCH|FUNCTIONAL|INCLUDE_ASM|ASM)\b")
O_TIER = {"MATCHING": "matching", "FAKEMATCH": "fakematch", "FUNCTIONAL": "functional", "INCLUDE_ASM": "asm", "ASM": "asm"}
O_FUNC_CELL_RE = re.compile(r"`([A-Za-z_]\w*)`")
O_MARKER_ADD_RE = re.compile(r"^\+[ \t]*/\*[ \t]*FAKEMATCH\(([^)]*)\)[ \t]*:(.*?)\*/")
O_MARKER_LOC_RE = re.compile(r"\b(?:is|are|lives?|defined)?\s*in (another |other |a different )?(?:the )?([a-z][a-z0-9_]*(?:/[\w.]+)?)"
                             r"(?: (?:source )?files?)?\b")
O_IDENT_RE = re.compile(r"\b(?:[A-Z][A-Za-z0-9]*_[A-Za-z0-9_]+|func_[0-9A-Fa-f]{8})\b")
O_SYM_ADD_RE = re.compile(r"^\+\s*([A-Za-z_]\w*)\s*=\s*0x[0-9A-Fa-f]+\s*;")
O_DEFAULT_NAME_RE = re.compile(r"^(?:func|D|jtbl|sub|lbl|sp|var|temp)_[0-9A-Fa-f]")

def brief_paragraphs(brief):
    """[(paragraph text, section heading)] of BRIEF without its context sections and its standing paragraphs."""
    out, para, head, skip = [], [], "", False

    def flush():
        if para and not skip:
            text = "\n".join(para)
            if not O_BOILER_RE.match(text):
                out.append((text, head))
        para.clear()

    for x in (brief or "").splitlines():
        if x.startswith("#"):
            flush()
            head, skip = x, bool(O_SKIP_SECTION_RE.match(x))
            continue
        if not x.strip() or O_ITEM_RE.match(x) or O_BOILER_RE.match(x):
            flush()
            if not x.strip():
                continue
        para.append(x)
    flush()
    return out


def md_tables(lines):
    """[(heading, header cells, [(line number, cells, raw)])] of the Markdown tables in LINES (a header row, a `|---|` row, rows)."""
    out, head, i = [], "", 0
    cells = lambda x: [c.strip() for c in x.strip().strip("|").split("|")]
    while i < len(lines):
        x = lines[i]
        if x.startswith("#"):
            head = x
        if x.lstrip().startswith("|") and i + 1 < len(lines) and re.match(r"^\s*\|?\s*:?-{2,}", lines[i + 1]):
            hdr, rows, j = cells(x), [], i + 2
            while j < len(lines) and lines[j].lstrip().startswith("|"):
                rows.append((j + 1, cells(lines[j]), lines[j]))
                j += 1
            out.append((head, hdr, rows))
            i = j
            continue
        i += 1
    return out


class ObligationRow(NamedTuple):
    line: int
    cells: list[str]
    raw: str
    result: str
    evidence: str
    requirement: str


def obligation_rows(lines):
    """Parsed obligation rows and (line, text) entries from the report's Carried section."""
    rows = []
    for head, hdr, body in md_tables(lines):
        if not (O_OBL_HEAD_RE.search(head) or hdr and O_OBL_HEAD_RE.search(hdr[0])):
            continue
        res = max((k for k, c in enumerate(hdr) if O_RESULT_HEAD_RE.match(c)), default=len(hdr) - 1)
        ev = next((k for k, c in enumerate(hdr) if re.match(r"^\W*(?:evidence|proof)\b", c, re.I)), None)
        for n, c, raw in body:
            # The two supported layouts are Obligation | Evidence | Result and Obligation | Required | Evidence | Result.
            stop = ev if ev is not None else res
            rows.append(ObligationRow(n, c, raw, c[res] if res < len(c) else "",
                                      c[ev] if ev is not None and ev < len(c) else "",
                                      " ".join(c[:stop])))
    carried, inside = [], False
    for n, x in enumerate(lines, 1):
        if x.startswith("#"):
            inside = bool(O_CARRIED_HEAD_RE.match(x))
            continue
        if (inside or O_CARRIED_LINE_RE.match(x)) and x.strip():
            carried.append((n, x))
    return rows, carried


def o_line(rows):
    return rows[0][0] if rows else 1


def _covers(texts, keys):
    low = [t.lower() for t in texts]
    return any(any(k.lower() in t for k in keys) for t in low)


def o_rows(lines, brief):
    """[O1]: the brief asks for the obligation table; the report has none, or a row without a result, or one closed as triage."""
    if not brief or not O_TABLE_ASK_RE.search(brief):
        return []
    rows, _ = obligation_rows(lines)
    line = next((i for i, x in enumerate(lines, 1) if x.startswith("## ")), 1)
    if not rows:
        return [("O1", line, "the brief asks for an obligation table (one row per obligation: required, evidence, result) and the report "
                 "has none: add a table under a heading `## Obligation table` (columns Obligation | Required | Evidence | Result)")]
    out = []
    for n, c, raw, res, _, _ in rows:
        r = re.sub(r"[*_`]", "", res).strip()
        if O_EMPTY_RE.match(r):
            out.append(("O1", n, f"obligation row `{c[0][:60]}` has no result (`{res[:20]}`): write PASS, the attempt and its outcome, "
                        "or the authorized exclusion with its rule"))
        elif O_TRIAGE_RE.match(r):
            out.append(("O1", n, f"obligation row `{c[0][:60]}` is closed as triage: give its result, or list it under `## Carried` "
                        "as unresolved for the next brief"))
    return out


def o_census(lines, brief, rows, carried):
    """[O2]: each mandatory baseline census the brief names (a paragraph with `census`, or `baseline` with every/each/all findings)
    has a row (or a Carried line) naming the census, per lint the paragraph names."""
    out, texts = [], [row.raw for row in rows] + [x for _, x in carried]
    seen = set()
    for para, _ in brief_paragraphs(brief):
        if para.lstrip().lower().startswith("checks:") or not O_CENSUS_RE.search(para):
            continue
        lints = [l for l in O_LINTS if re.search(rf"\b{l}\b", para, re.I)] or [None]
        for l in lints:
            if l in seen:
                continue
            seen.add(l)
            # a row naming the lint with a measured word counts (m7-lintbase1fix r1: `P2 #3 tablecheck | measure; cover if inherited`)
            ok = any((re.search(rf"\b{l}\b", t, re.I) and O_CENSUS_ROW_RE.search(t)) if l else O_CENSUS_WORD_RE.search(t)
                     for t in texts)
            if not ok:
                what = f"the {l} census" if l else "the census"
                out.append(("O2", o_line(rows), f"the brief requires a baseline census (\"{para.strip()[:90]}\"); the obligation table has no row "
                            f"for {what}: add a row naming the census{' and ' + l if l else ''} with its count and result, or an "
                            "explicit unresolved disposition under `## Carried`"))
    return out


def also_first_items(brief):
    """[(label, [keys], disc)] per carried repair of the brief's `Also first` line(s); keys are the cited tasks' stems and file paths
    that tell the items apart. An item with no key is returned with []. Items whose keys are all shared with another item (two
    repairs from one review on one file: m7-retrotool9 r1 review P2 #2) keep their identity in DISC, a regex of their `(N)` number
    and review finding id that the covering row must also hold; DISC is None when the keys alone tell the item apart."""
    items = []
    for para, _ in brief_paragraphs(brief):
        m = O_ALSO_RE.match(para.splitlines()[0])
        if not m:
            continue
        num = re.match(r"^\W*(\d+)[.)]", para)           # `0. **Also first:** ...`: the report's `Item 0` row names it
        rest = (m.group(2) + "\n" + "\n".join(para.splitlines()[1:])).strip()
        if O_NONE_RE.match(rest.replace("*", "")):
            continue
        parts = O_ITEM_SPLIT_RE.split(rest)
        chunks = [(None, rest)] if len(parts) == 1 else [(parts[k], parts[k + 1]) for k in range(1, len(parts) - 1, 2)]
        label_refs = {r.lower() for r in O_REF_RE.findall(m.group(1))}
        for sub, ch in chunks:
            refs = {r.lower() for r in O_REF_RE.findall(ch)} | (label_refs if len(chunks) == 1 else set())
            paths = {p for p in O_PATH_RE.findall(ch)}
            fids = {re.sub(r"\s+", " ", f).upper() for f in O_FINDING_ID_RE.findall(ch)}
            items.append((ch.strip(), refs, paths, f"item {num.group(1)}" if num and len(chunks) == 1 else None, sub, fids))
    out = []
    for k, (label, refs, paths, item, sub, fids) in enumerate(items):
        rest_ = [it for j, it in enumerate(items) if j != k]
        others = set().union(*[r | p for _, r, p, *_ in rest_]) if rest_ else set()
        keys = [x for x in sorted(refs | paths) if x not in others]
        disc = None
        if not keys and refs | paths and rest_:
            keys = sorted(refs | paths)
            ofids = set().union(*[f for *_, f in rest_])
            alts = [rf"\({sub}\)", rf"\b(?:item|carried|repair|also first)\s*\(?#?{sub}\)?(?!\d)"] if sub else []
            alts += [rf"\b{re.escape(f).replace(r'\ ', r'\s*')}(?!\d)" for f in sorted(fids - ofids)]
            disc = re.compile("|".join(alts), re.I) if alts else re.compile(r"(?!)")
        out.append((label, keys + ([item] if item else []), disc))
    return out


def closed_obligation(row):
    return bool(O_PASS_RE.search(row.result) and not O_UNRESOLVED_RE.search(row.result))


def repair_refs(text):
    paths = {p for p in O_PATH_RE.findall(text) if not p.startswith(".team/")}
    # Capcom-style names, explicit function/symbol labels, and call notation.
    symbols = set(O_IDENT_RE.findall(text))
    symbols.update(re.findall(r"\b(?:function|symbol)\s+`([A-Za-z_]\w*)`", text, re.I))
    symbols.update(re.findall(r"`([A-Za-z_]\w*)\(\)`", text))
    return paths, symbols - O_TIER.keys()


def has_ref(text, ref):
    return re.search(rf"(?<![\w./-]){re.escape(ref)}(?![\w/-]|\.\w)", text) is not None


def o_repair_evidence(row, item, tree, tip):
    paths, symbols = repair_refs(item)
    # Only the repairing commit counts. A cited preimage (`sha^`) or an unrelated commit is not proof of the edit.
    patches = []
    if tree and tip:
        for m in SHA_TOKEN_RE.finditer(row.evidence):
            if m.end() < len(row.evidence) and row.evidence[m.end()] in "^~":
                continue
            rev = checksummary.resolve(tree, m.group(1))
            if rev and is_ancestor(tree, rev, tip):
                patch = git(tree, "show", "--format=", "--no-ext-diff", "--no-color", "--unified=0", rev, "--")
                patches.extend(re.split(r"(?m)^diff --git ", patch or "")[1:])
    cited_paths, cited_symbols = repair_refs(row.evidence)
    missing = []
    for path in sorted(paths):
        if path in cited_paths or any(has_ref(patch.splitlines()[0], f"b/{path}") or
                                      has_ref(patch.splitlines()[0], f"a/{path}") for patch in patches):
            continue
        # Historical rows sometimes cite a bare filename. Require an unambiguous basename in this obligation.
        name = Path(path).name
        if (not any(Path(other).name == name for other in cited_paths)
                and sum(Path(other).name == name for other in paths) == 1 and has_ref(row.evidence, name)):
            continue
        missing.append(path)
    for symbol in sorted(symbols):
        if symbol in cited_symbols or has_ref(row.evidence, symbol):
            continue
        if any(re.search(rf"\b{re.escape(symbol)}\b", patch.partition("\n")[2])
               for patch in patches
               if not paths or any(has_ref(patch.splitlines()[0], f"b/{path}") or
                                   has_ref(patch.splitlines()[0], f"a/{path}") for path in paths)):
            continue
        missing.append(symbol)
    if not missing:
        return []
    return [("O11", row.line, f"carried repair evidence is missing for {', '.join(f'`{r}`' for r in missing)}: "
             "cite the repairing commit or a check for each named path or symbol in this row's Evidence cell")]


def o_carried(brief, rows, carried, own, tree=None, tip=None):
    """[O3]: each carried repair of the brief's `Also first` has a row, or an explicit unresolved line under `## Carried`. Two
    repairs that share their task and file are told apart by their `(N)` number or review finding id; a row that names neither is
    proof of neither."""
    out, notes, matched = [], [], set()
    texts = [row.raw for row in rows] + [x for _, x in carried]
    for label, keys, disc in also_first_items(brief):
        keys = [k for k in keys if k != own]
        if not keys:
            notes.append(("O3", o_line(rows), f"the brief's carried item \"{label[:80]}\" names no task or file this lint can match: whether the "
                          "obligation table has its row is unchecked, not a pass; give it a row that quotes the item"))
            continue
        forms = [x for k in keys for x in ((k,) if k.startswith("item ") else (k, f"m7-{k}") if "/" not in k else (k, Path(k).name))]
        if disc is not None and disc.pattern == "(?!)":
            notes.append(("O3", o_line(rows), f"the brief's carried item \"{label}\" shares its task and file with another carried item "
                          "and has no number or finding id of its own: which row covers it is unchecked, not a pass; give each "
                          "its own row that quotes it"))
            continue
        def matches(t):
            return (disc is None or disc.search(t)) and _covers([t], forms)

        if not any(matches(t) for t in texts):
            what = " with its own `(N)` number or review finding id (it shares its task and file)" if disc is not None else ""
            out.append(("O3", o_line(rows), f"the brief carries \"{label[:80]}\" (Also first); no obligation row or `## Carried` line names it"
                        f"{what} ({' / '.join(keys[:3])}): add its row with the repair's evidence and result, or carry it as unresolved"))
        for row in rows:
            # Use the row's identity and the brief's targets, never a target cited only as evidence for another row.
            if closed_obligation(row) and matches(row.requirement):
                matched.add(row.line)
                out += o_repair_evidence(row, f"{label} {row.requirement}", tree, tip)
    for row in rows:
        if (row.line not in matched and closed_obligation(row)
                and re.search(r"\b(?:carried (?:repair|finding)|review (?:finding|P[0-4]))\b", row.requirement, re.I)):
            out += o_repair_evidence(row, row.requirement, tree, tip)
    return out, notes


def o_naming(brief, rows, carried):
    """[O4]: a brief that requires a naming pass or naming rows; the obligation table has no naming row."""
    hit = next((p for p, _ in brief_paragraphs(brief) if O_NAMING_RE.search(p)), None)
    if not hit:
        return []
    texts = [row.raw for row in rows] + [x for _, x in carried]
    if any(O_NAMING_ROW_RE.search(t) for t in texts):
        return []
    return [("O4", o_line(rows), f"the brief requires naming rows or a naming pass (\"{O_NAMING_RE.search(hit).group(0)}\"); the obligation "
             "table has no naming row: add one (the names, their `docs/naming/<unit>.md` rows, result), or carry it as unresolved")]


def o_symbol_rows(tree, rbase, rtip, line):
    """[O5] (a brief that requires naming rows or a naming pass): every non-default name the range's own commits add to `config/symbols*.txt` has a row in `docs/naming/` (or the old
    single `docs/naming.md`) at TIP: no name goes into the symbol files without a row (docs/naming.md rule)."""
    raw = git(tree, "log", "--first-parent", "--no-merges", "-p", "--format=", f"{rbase}..{rtip}", "--", "config/symbols*.txt")
    names = sorted({m.group(1) for x in (raw or "").splitlines() if (m := O_SYM_ADD_RE.match(x))
                    and not O_DEFAULT_NAME_RE.match(m.group(1))})
    if not names:
        return []
    r = subprocess.run(["git", "grep", "-h", "-o", "-w", "-F", *[a for n in names for a in ("-e", n)], rtip, "--", "docs/naming",
                        "docs/naming.md"], cwd=tree, capture_output=True, text=True)
    have = {x.split(":", 1)[-1] for x in r.stdout.splitlines()}
    miss = [n for n in names if n not in have]
    if not miss:
        return []
    return [("O5", line, f"{len(miss)} of {len(names)} name(s) the range adds to config/symbols*.txt have no row in docs/naming/ at the "
             f"tip ({', '.join(miss[:6])}{', ...' if len(miss) > 6 else ''}): add a `## Names` row per name (address, name, source) "
             "in its unit's docs/naming/<unit>.md")]


O_FARM_ROW_RE = re.compile(
    r"\b(?:pc-(?:san-)?test(?:-quick)?-farm|pc-functest FARM(?: QUICK)?|farm (?:check|test|run|result)|(?:full )?sanitizer (?:test suite|validation))\b",
    re.I,
)
O_FINAL_RE = re.compile(r"\b(?:final (?:tree|tip|SHA|revision)|(?:at|on) (?:the )?tip|exact[- ]tip)\b", re.I)
O_FARM_JOB_RE = re.compile(r"\b(?:jobs?\s+`?|jobs/)(j\d+)\b", re.I)
O_FARM_LINE_RE = re.compile(r"pc-functest FARM(?: QUICK)?: PASS \([^`\n]*")
O_DESC_REASON_RE = re.compile(
    r"\bdescendant\b.*\b(?:because|since|after|includes?|contains?|only)\b"
    r"|\b(?:this|the|report(?:ed)?|reviewed) tip\s*\+\s*\S", re.I,
)


def is_ancestor(tree, older, newer):
    return bool(tree and gitrec.known_ancestor(tree, older, newer, "reportlint"))


def farm_revision_matches(tree, rev, tip, lines):
    if same_rev(tree, rev, tip):
        return True
    if not is_ancestor(tree, tip, rev):
        return False
    # An explained descendant must be named in prose along with the reason it was used.
    return any(O_DESC_REASON_RE.search(line) and
               any(same_rev(tree, sha, rev) for sha in SHA_TOKEN_RE.findall(line))
               for line in lines if not line.lstrip().startswith("|") or "descendant" in line.lower())


def o_farm_rows(lines, brief, rows, runs, tip):
    if not tip or not checksummary.farm_gate.enabled():
        return []
    data = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share")
    required = {kind for kind, _ in checksummary.brief_required(brief or "")}
    out = []
    for row in rows:
        ask = row.requirement
        if not closed_obligation(row) or not O_FARM_ROW_RE.search(ask):
            continue
        # A fixture's isolated worker trial is distinct from the final full farm check.
        kind = "make pc-test-quick-farm" if re.search(r"test-quick-farm|FARM QUICK", ask, re.I) else "farm"
        if not O_FINAL_RE.search(ask) and not (kind in required and
                                               O_FARM_ROW_RE.search(row.cells[0])):
            continue
        ev = row.evidence
        paths = {Path(os.path.abspath(Path(runs.tree or ".") / pathroot.expand(path)))
                 for path in ATTACH_RE.findall(ev)}
        cited = [o for o in runs.of(kind)
                 if Path(os.path.abspath(Path(runs.tree or ".") / pathroot.expand(o["path"]))) in paths
                 or any(has_ref(ev, group) for group in o["groups"])]
        if kind == "farm" and any(o.get("ci_farm") and farm_revision_matches(runs.tree, o["rev"], tip, lines) for o in cited):
            continue
        for job in set(O_FARM_JOB_RE.findall(ev)):
            root = data / "servbot" / "jobs" / job
            try:
                status = (root / "exit").read_text().strip()
                log = (root / "out.log").read_text(errors="replace")
            except OSError:
                continue
            candidates = checksummary.summary_lines(log, kind)
            cited.append({"kind": kind, "line": candidates[-1][1] if candidates else "", "exit": status})
        farm_lines = [o["line"] for o in cited if o["kind"] == kind and o["exit"] in (None, 0, "0")
                      and o["line"] and not o.get("failed_closed")]
        if not cited:
            # A quoted farm line names its own group and revision even if the retained file has aged out.
            farm_lines = [m.group(0) for m in O_FARM_LINE_RE.finditer(ev)]
        revisions = []
        for line in farm_lines:
            if not O_FARM_LINE_RE.search(line) or ("FARM QUICK" in line) != (kind != "farm"):
                continue
            rev, groups, dirty = checksummary.farm_identity(line)
            if rev and groups and not dirty:
                revisions.append(rev)
        if any(farm_revision_matches(runs.tree, rev, tip, lines) for rev in revisions):
            continue
        got = ", ".join(dict.fromkeys(revisions)) or "no cited clean farm result with a tested revision"
        out.append(("O10", row.line, f"this row needs a farm result for {tip[:12]}; its evidence gives {got}: "
                    "cite the final job's retained output or quote its farm result here, and explain any descendant tested"))
    return out


O_PRODUCTION_RE = re.compile(
    r"\bproduction(?:[- ]path|\s+[\w-]+\s+path)\b|\b(?:replay|run) through (?:the )?production\b", re.I,
)
O_RUN_RE = re.compile(r"\b(?:experiment|replay|run|probe|comparison|ablation)s?\b", re.I)
O_EXPERIMENT_ROW_RULE_RE = re.compile(
    r"^(?:\*\*[^*]+\*\*\s*)?(?:an?|each|every)\s+(?:production[- ]path\s+)?experiment row\s+"
    r"(?:must|shall|needs? to)\b", re.I,
)
O_ALLOW_SUBSTITUTE_RE = re.compile(
    r"\b(?:may|can|allowed to)\s+(?:also\s+)?(?:use|run|substitute)\b"
    r"|\b(?:authorized|allowed|permitted)\s+(?:alternative|substitute|helper)\b", re.I,
)
O_QUOTE_RE = re.compile(r"`([^`\n]+)`")
O_COMMAND_LAUNCHERS = {"make", "python", "python3", "bash", "sh"}
O_LAUNCHER_VALUES = {
    "make": {"-C", "--directory", "-E", "--eval", "-f", "--file", "--makefile", "-I", "--include-dir",
             "-o", "--old-file", "--assume-old", "-W", "--what-if", "--new-file", "--assume-new"},
    "python": {"-W", "-X", "--check-hash-based-pycs"},
    "bash": {"-o", "+o", "-O", "+O", "--init-file", "--rcfile"},
    "sh": {"-o", "+o"},
}
O_LAUNCHER_MODES = {"python": {"-m", "-c"}, "bash": {"-c"}, "sh": {"-c"}}


O_WRAPPER_VALUES = {
    "timeout": {"-k", "--kill-after", "-s", "--signal"},
    "nice": {"-n", "--adjustment"},
    "env": {"-u", "--unset", "-C", "--chdir"},
    "stdbuf": {"-i", "--input", "-o", "--output", "-e", "--error"},
}
O_WRAPPER_FLAGS = {
    "timeout": {"--foreground", "--preserve-status", "-v", "--verbose"},
    "nice": set(),
    "env": {"-i", "--ignore-environment", "-0", "--null", "-v", "--debug", "-"},
    "stdbuf": set(),
}


def experiment_unwrap(words):
    """Read the operand after each recognized wrapper's options."""
    while words:
        wrapper = Path(words[0]).name
        script = int(wrapper in {"python", "python3"})
        if len(words) > script and Path(words[script]).name == "checksummary.py":
            if words[script + 1:script + 2] != ["run"] or "--" not in words[script + 2:]:
                return []
            words = words[words.index("--", script + 2) + 1:]
            continue
        if wrapper not in O_WRAPPER_VALUES:
            return words
        values = O_WRAPPER_VALUES[wrapper]
        i = 1
        while i < len(words) and words[i].startswith("-"):
            option = words[i]
            i += 1
            if option == "--":
                break
            if option in values:
                i += 1
            elif (option in O_WRAPPER_FLAGS[wrapper]
                  or ("=" in option and option.partition("=")[0] in values)
                  or (not option.startswith("--") and option[:2] in values)
                  or (wrapper == "nice" and re.fullmatch(r"-\d+", option))):
                continue
            else:
                return []
        if wrapper == "timeout":
            if i == len(words) or not re.fullmatch(r"(?:\d+(?:\.\d*)?|\.\d+)[smhd]?", words[i]):
                return []
            i += 1
        if wrapper == "env":
            while i < len(words) and re.match(r"^[A-Za-z_]\w*=", words[i]):
                i += 1
        words = words[i:]
    return []


def experiment_commands(text, tree):
    """Read quoted invocations without executing them. A filename in prose is not a command."""
    out = []
    for span in O_QUOTE_RE.findall(text):
        try:
            words = experiment_unwrap(shlex.split(span))
        except ValueError:
            continue
        if not words:
            continue
        invocation = words[0]
        path = Path(os.path.normpath(invocation))
        executable = path.name
        if executable in O_COMMAND_LAUNCHERS:
            if len(words) < 2:
                continue
            executable = "python" if executable == "python3" else executable
        else:
            if tree and path.is_absolute() and path.is_relative_to(tree):
                path = path.relative_to(tree)
                invocation = str(path)
            if not (invocation.startswith(("./", "build/")) or (invocation.startswith("tools/") and len(words) > 1)):
                continue
            executable = str(path)
        out.append((executable, *words[1:]))
    return out


def experiment_launcher_operand(command):
    """Locate a launcher's target, script or mode after leading options and make assignments."""
    launcher = command[0]
    values = O_LAUNCHER_VALUES[launcher]
    modes = O_LAUNCHER_MODES.get(launcher, ())
    i = 1
    while i < len(command):
        word = command[i]
        if word == "--":
            return i + 1
        if launcher == "make" and re.match(r"^[A-Za-z_][A-Za-z0-9_]*=", word):
            i += 1
            continue
        if word in modes or word == "-" or (not word.startswith("-") and word not in values):
            break
        i += 1
        if word in values:
            i += 1
        elif launcher == "make" and i < len(command):
            if word in {"-j", "--jobs"} and re.fullmatch(r"\d+", command[i]):
                i += 1
            elif word in {"-l", "--load-average", "--max-load"} and re.fullmatch(r"\d+(?:\.\d*)?|\.\d+", command[i]):
                i += 1
    return i


def experiment_command_matches(required, actual):
    if required[0] != actual[0]:
        return False
    required_start = actual_start = 1
    if required[0] in O_COMMAND_LAUNCHERS:
        required_start = experiment_launcher_operand(required)
        actual_start = experiment_launcher_operand(actual)
        if (required_start >= len(required) or actual_start >= len(actual)
                or required[required_start] != actual[actual_start]):
            return False
        options = iter(actual[1:actual_start])
        if not all(option in options for option in required[1:required_start]):
            return False
        required_start += 1
        actual_start += 1
    # Keep the brief's argument order while allowing additional options in the citation.
    remaining = iter(actual[actual_start:])
    return all(arg in remaining for arg in required[required_start:])


def experiment_result(command, quotes, body, runs):
    # A retained check can bind output with an unusual prefix to the exact command that printed it.
    for run in runs.outs:
        if run["command"] and command in experiment_commands(f"`{run['command']}`", runs.tree) and run["line"] in quotes:
            return True
    tool_index = experiment_launcher_operand(command) if command[0] in O_COMMAND_LAUNCHERS else 0
    if tool_index >= len(command):
        return False
    tool = Path(command[tool_index]).stem
    prefix = re.escape(tool).replace("_", "[-_]").replace(r"\-", "[-_]")
    expected = [q.split(":", 1)[0] for q in O_QUOTE_RE.findall(body) if re.match(r"^[\w.-]+:\s", q)]
    prefixes = "|".join([prefix, *map(re.escape, expected)])
    return any(re.match(rf"^(?:{prefixes}):\s+\S", quote, re.I) for quote in quotes)


def o_experiment_evidence(row, body, runs):
    if not O_PRODUCTION_RE.search(body) or not O_RUN_RE.search(body):
        return []
    if O_UNRESOLVED_RE.search(row.result) and not closed_obligation(row):
        return []
    ev = row.evidence
    specified = experiment_commands(body, runs.tree)
    alternatives = {
        cmd for clause in re.split(r"(?<=[.!?])\s+|;", body) if O_ALLOW_SUBSTITUTE_RE.search(clause)
        for cmd in experiment_commands(clause, runs.tree)
    }
    rationale = re.search(r"\b(?:because|since|reason:)\s+\S", ev + " " + row.result, re.I)
    commands = []
    for cmd in experiment_commands(ev, runs.tree):
        helper = any(re.search(r"(?:^|/)tests/|(?:^|/)(?:pytest|test_|[^/]*harness)", arg) for arg in cmd)
        authorized = any(experiment_command_matches(alt, cmd) for alt in alternatives)
        if authorized or helper:
            if rationale and authorized:
                commands.append(cmd)
        elif (not specified or any(experiment_command_matches(req, cmd) for req in specified)) and not O_SUBST_RE.search(
                ev + " " + row.result):
            commands.append(cmd)
    if not commands:
        msg = "quote this production experiment's command; a substitute needs brief authorization and a reason in the row"
    elif not any(experiment_result(cmd, O_QUOTE_RE.findall(ev), body, runs) for cmd in commands):
        msg = "quote the result line from this production experiment's command in the same Evidence cell"
    else:
        return []
    return [("O12", row.line, msg)]


def _kind(noun):
    """An experiment noun's kind (`Reference runs` and `reference run` are one kind)."""
    return re.sub(r"(?:e?s)\b", "", noun.lower())


def o_experiments(brief, rows, carried, runs=None):
    """[O6]: each `## Do` item that specifies an experiment (an experiment, reference run/trace/comparison, A/B, bisection, a
    stage-by-stage comparison, a probe run) has a row naming it (`item N`, `Do N`, `#N`, the item's bold label or the experiment's
    noun); a row that closes it as PASS while saying it ran a substitute is a finding too. Each experiment keeps its identity
    (m7-retrotool9 r1 review P2 #1): a row that names other item numbers only is not this item's row, and the noun alone names an
    item only when no other experiment item of the brief has the same kind."""
    out, items = [], []
    texts = [(row.raw, row.result, row.cells[0], row) for row in rows] + [(x, "", x, None) for _, x in carried]
    line = rows[0][0] if rows else 1
    for para, head in brief_paragraphs(brief):
        m = O_ITEM_RE.match(" ".join(para.splitlines()))
        if not O_DO_HEAD_RE.match(head) or not m:
            continue
        body = m.group(2)
        # A rule about how to report an experiment does not assign a run.
        if O_EXPERIMENT_ROW_RULE_RE.match(body):
            continue
        e = O_EXPERIMENT_RE.search(body) or (O_PRODUCTION_RE.search(body) and O_RUN_RE.search(body))
        if e:
            items.append((m.group(1), body, e))
    kinds = Counter(_kind(e.group(0)) for _, _, e in items)
    production = [n for n, body, _ in items if O_PRODUCTION_RE.search(body) and O_RUN_RE.search(body)]
    bound = set()
    refs = [{a or b or c for a, b, c in O_ROW_ITEM_RE.findall(t)} for t, _, _, _ in texts]
    for n, body, e in items:
        lab = O_BOLD_LABEL_RE.match(body)
        # the item's bold label's words (before any parenthesis), at least half of them in the row's first cell
        words = {w for w in re.findall(r"[a-z]{4,}", lab.group(1).split("(")[0].lower()) if w not in O_STOP} if lab else set()
        need = max(1, (len(words) + 1) // 2)
        noun = e.group(0).lower() if kinds[_kind(e.group(0))] == 1 else None
        hit = [(t, r, row) for (t, r, c0, row), rf in zip(texts, refs)
               if n in rf or not rf and (noun and noun in t.lower()
                   or words and len(words & set(re.findall(r"[a-z]{4,}", c0.lower()))) >= need
                   or production == [n] and row and O_PRODUCTION_RE.search(row.requirement)
                   and O_RUN_RE.search(row.requirement))]
        if not hit:
            same = f"; {kinds[_kind(e.group(0))]} items of the brief are a {e.group(0)}, so the row must name its item" \
                if not noun else ""
            out.append(("O6", line, f"the brief's item {n} specifies an experiment (\"{e.group(0)}\": \"{body.strip()[:70]}\"); no "
                        f"obligation row names it{same}: add a row (`Do {n}: ...`) with the run's evidence and result, or carry it as "
                        "unresolved"))
            continue
        for t, r, row in hit:
            if row and runs is not None and O_PRODUCTION_RE.search(body) and O_RUN_RE.search(body):
                bound.add(row.line)
                out += o_experiment_evidence(row, body, runs)
            elif r and O_PASS_RE.search(r) and O_SUBST_RE.search(t) and not O_UNRESOLVED_RE.search(r):
                out.append(("O6", line, f"the obligation row for item {n} (\"{e.group(0)}\") closes it as passed while saying a substitute "
                            f"was run (\"{O_SUBST_RE.search(t).group(0)}\"): run the specified experiment, or mark the row unresolved "
                            "and ask for an authorized alternative"))
                break
    if runs is not None:
        for row in rows:
            if row.line not in bound:
                out += o_experiment_evidence(row, row.requirement, runs)
    return out


def tier_pairs(tree, rbase, rtip):
    """tools/demotecheck.py's measured (link, base name, tip name, base tier, tip tier) pairs for the range (its own code: the
    preprocessor classifier and the per-revision unit index). Tests replace this function."""
    import demotecheck
    pairs, _ = demotecheck.measure(rtip, rbase, cwd=tree)
    return pairs


def _claimed_tier(res):
    m = list(O_TIER_ARROW_RE.finditer(res))
    if m:
        return O_TIER[m[-1].group(1)]
    for t in O_TIER_RE.finditer(res):
        if not O_TIER_NOT_RE.search(res[:t.start()]):
            return O_TIER[t.group(1)]
    return None


def o_tiers(tree, rbase, rtip, brief, rows, line):
    """[O7]: a function whose tier the range lowers and no `Demote` line of the brief names (demotecheck.judge with its
    demote_names); [O8]: an obligation row whose cells name one measured function and whose result states a tier the tip
    does not have. Without a brief, an unnamed demotion is a note (whether a brief names it cannot be told)."""
    try:
        import demotecheck
        pairs = tier_pairs(tree, rbase, rtip)
    except Exception as e:                       # a tree without the unit config (a test tree, an old revision): no pass
        return [], [("O7", line, f"tools/demotecheck.py could not measure {rbase[:10]}..{rtip[:10]} ({type(e).__name__}: "
                     f"{str(e)[:80]}): demotions and stated tiers are unchecked, not a pass; run `tools/demotecheck.py {rtip[:10]} "
                     f"--base {rbase[:10]} --brief BRIEF` and paste its summary line")]
    if not pairs:
        return [], []
    out, notes = [], []
    dem, _ = demotecheck.judge(pairs, demotecheck.demote_names(brief or ""))
    for link, b, t, f, to, how in dem:
        if how:
            continue
        msg = (f"{link}:{b}{' (now ' + t + ')' if t and t != b else ''} goes from {demotecheck.LABEL[f]} to {demotecheck.LABEL[to]} "
               "and no `Demote` line of the brief names it (user 2026-11-26 \"Baseline them\"): restore its tier, or ask for a "
               "brief line `Demote: <unit>:<name>`")
        (out if brief else notes).append(("O7", line, msg))
    tip, links = {}, {}
    for link, b, t, f, to in pairs:
        for n in {b, t} - {None}:
            tip[(link, n)] = to
            links.setdefault(n, set()).add(link)
    known = set((git(tree, "ls-tree", "--name-only", f"{rtip}:src/ovl") or "").split()) | {"main", "logo"}
    for n, c, raw, res, _, _ in rows:
        c0 = " | ".join(x for x in c if x is not res)       # every cell but the result (a table may lead with an ID column)
        fs = sorted({f for f in O_FUNC_CELL_RE.findall(c0) if f in links})
        if len(fs) != 1:
            continue
        # the row's unit (`st00:`Name``, `st00/stage_entry_and_intro_cues`): a stage name has a copy in many overlays, and only the range's are measured
        named = {u for u in re.findall(r"\b([a-z][a-z0-9_]*)\b", c0) if u in known}
        cand = named or links[fs[0]]
        if len(cand) != 1 or (next(iter(cand)), fs[0]) not in tip:
            continue
        want, got = _claimed_tier(res), tip[(next(iter(cand)), fs[0])]
        if want and got and want != got:
            out.append(("O8", n, f"the row for `{fs[0]}` states {demotecheck.LABEL[want]}; the tip measures {demotecheck.LABEL[got]} "
                        "(tools/demotecheck.py's classifier): correct the row's result, or the function's marker"))
    return out, notes


def _defs(tree, rev, names):
    """{name: {path}} of the C definitions (or INCLUDE_ASM entries) of NAMES under src/ (not src/pc/) at REV."""
    if not names:
        return {}
    r = subprocess.run(["git", "grep", "-n", "-w", "-E", *[a for n in names for a in ("-e", n)], rev, "--", "src/",
                        ":(exclude)src/pc/"], cwd=tree, capture_output=True, text=True)
    out = {}
    for x in r.stdout.splitlines():
        parts = x.split(":", 3)
        if len(parts) < 4:
            continue
        path, body = parts[1], parts[3]
        for n in names:
            if (re.match(rf"^[A-Za-z_][\w\s\*]*\b{n}\s*\([^;]*$", body) or re.search(rf"INCLUDE_ASM\([^)]*\b{n}\b", body)):
                out.setdefault(n, set()).add(path)
    return out


def _unit_of(path):
    p = path.split("/")
    return p[2] if len(p) > 2 and p[1] == "ovl" else p[1] if len(p) > 1 else ""


def o_markers(tree, rbase, rtip, line):
    """[O9]: a FAKEMATCH marker the range's own commits add that cites a function as being in a unit or file (`sibling X is in
    another st00 file`, `X ... in st00/ruin_objects.c`) where it is not defined, or that is defined nowhere under src/."""
    raw = git(tree, "log", "--first-parent", "--no-merges", "-p", "-U0", "--format=", f"{rbase}..{rtip}", "--", "src/",
              ":(exclude)src/pc/")
    if not raw:
        return []
    units = set((git(tree, "ls-tree", "--name-only", f"{rtip}:src/ovl") or "").split()) | {"main", "logo"}
    cites, cur = [], None
    for x in raw.splitlines():
        if x.startswith("+++ "):
            cur = x[6:] if x.startswith("+++ b/") else None
            continue
        m = O_MARKER_ADD_RE.match(x)
        if not (m and cur):
            continue
        text = m.group(2)
        for loc in O_MARKER_LOC_RE.finditer(text):
            where = loc.group(2)
            if where.split("/")[0] not in units:
                continue
            start = max(text.rfind(s, 0, loc.start()) for s in (";", "(", ". ", ":")) + 1
            for ident in O_IDENT_RE.findall(text[start:loc.start()]):
                cites.append((cur, ident, where, bool(loc.group(1)), text.strip()[:60]))
    defs = _defs(tree, rtip, sorted({c[1] for c in cites}))
    out, done = [], set()
    for path, ident, where, other, snippet in cites:
        if (path, ident) in done:
            continue
        done.add((path, ident))
        got = defs.get(ident, set())
        if not got:
            out.append(("O9", line, f"{path}: the FAKEMATCH marker (\"{snippet}\") cites `{ident}`, which is defined nowhere under src/ "
                        "at the tip: name the real sibling and where it is"))
            continue
        unit, file = where.split("/")[0], (where.split("/", 1)[1] if "/" in where else None)
        ok = [g for g in got if _unit_of(g) == unit and (not file or Path(g).name == file or Path(g).stem == Path(file).stem)
              and not (other and g == path)]
        if not ok:
            out.append(("O9", line, f"{path}: the FAKEMATCH marker (\"{snippet}\") says `{ident}` is in {'another ' if other else ''}"
                        f"{where}; it is defined in {', '.join(sorted(got))}: correct the marker's citation"))
    return out



def lane_briefs(tree, dirs):
    """The briefs `m7-<name>-rN-task.md` in DIRS of every task a docs/claims.md row of TREE's branch names in the last 400
    first-parent commits that changed the file: a superset of the briefs briefed_claims() tests for (--list-inputs)."""
    branch = git(tree, "rev-parse", "--abbrev-ref", "HEAD")
    raw = git(tree, "log", "--first-parent", "--no-merges", "-n", "400", "-p", "-U0", "--format=", "HEAD", "--",
              "docs/claims.md") or ""
    out = []
    for x in raw.splitlines():
        m = CLAIM_LANE_RE.match(x[1:]) if x.startswith("+") else None
        if not m or m.group(1) != branch:
            continue
        for t in TASK_ATTEMPT_RE.finditer(x):
            out += [d / f"{t.group(1)}-{t.group(2)}-task.md" for d in dirs]
    return out


def evidence_paths(text, tree, absolute_only=False):
    """[Path] every `Evidence:` line of TEXT names (evidence.check() reads a subset of them: the lines with a claim)."""
    out = []
    for x in text.splitlines():
        prefix = evidence.PREFIX_RE.match(x)
        log = evidence.LOG_RE.match(x, prefix.end()) if prefix else None
        if log:
            if absolute_only and not Path(log.group("path")).is_absolute():
                continue
            out.append(evidence.resolve(log.group("path"), tree))
    return out


def changed_doc_evidence(text, tree, report_path=None, revisions=(), absolute_only=False):
    """[Path] the `Evidence:` lines of the docs/** and .press files the report's review range changed name, read at every
    revision lint_text() may evaluate them at (HEAD, the submitted tip of the Worktree line, the Tested sha, the range's tip,
    and REVISIONS: --rev, a replay's --head): a superset of the logs its changed-file V1 pass hands evidence.check()
    (m7-reportmjs1fix1, review P2 #2)."""
    lines = report_lines(text)
    field = field_range(lines)
    rng = field[0] if field else None if range_field(lines)[0] == "invalid" else report_range(text)
    if not rng:
        return []
    rbase, rtip = (git(tree, "rev-parse", "--verify", "--quiet", r + "^{commit}") for r in rng)
    if not (rbase and rtip):
        return []
    named = re.search(r"^Worktree: .+, branch \S+, tip `?([0-9a-f]{7,40})", lines[0] if lines else "")
    shas = [rtip, "HEAD", named.group(1) if named else None, *(m.group(1) for x in lines if (m := TESTED_RE.match(x))),
            *revisions]
    ats = []
    for sha in shas:
        full = git(tree, "rev-parse", "--verify", "--quiet", sha + "^{commit}") if sha else None
        if full and full not in ats:
            ats.append(full)
    out = []
    for at in ats:
        changed, _ = changed_names(tree, rbase, rtip, at)
        for f in changed:
            if f.startswith("docs/") or f.endswith(".press"):
                body = show_strict(tree, f"{at}:{f}")[0]
                if body:
                    out += evidence_paths(body, tree, absolute_only=absolute_only)
    return out


def list_inputs(report_path, brief_path=None, tree=None, revisions=()):
    """[absolute Path] of every file outside git a lint of REPORT (with BRIEF, in TREE) reads for its result, found by the
    lint's own discovery code: the report, the brief, the `.team/` attachments and retained runs ([K1-K3]), the lane's other
    reports and briefs (lane_reports(), briefed_claims()), cited release-check results ([R1]), `Evidence:` logs named in the
    report and in the docs/** and .press files its review range changed (changed_doc_evidence(); REVISIONS: extra revisions
    the lint evaluates at) ([V1]) and, with MML_FARM=1 only, the Servbot job files a farm row cites. Files the lint opens only to rule them out
    (another lane's report's first line, its brief) are left out: absent, they are ruled out the same way. Only existing files."""
    text = Path(report_path).read_text(errors="replace")
    tree = Path(tree) if tree else find_tree(report_path)
    found = [Path(report_path)] + ([Path(brief_path)] if brief_path else [])
    att = {}
    attachments(text, tree, att)
    found += att.values()
    stem = task_stem_of(text, report_path)
    if tree and stem:
        found += checksummary.retained_files(tree, stem, text)
        found.append(commitgate.default_snapshot(tree, stem))     # [H6] snapshot
    own_task = own_task_id(text, report_path)
    if tree and own_task:
        dirs = []
        lane_reports(tree, report_path, own_task, dirs, found)
        found += lane_briefs(tree, dirs)
    for m in RESULTS_RE.finditer(text):
        run = m.group(1).rstrip("/.")
        if tree:
            found.append((pathroot.expand(run) if run.startswith(("/", "~")) else Path(tree) / run) / "results.json")
    if tree:
        found += evidence_paths(text, tree)
        found += changed_doc_evidence(text, tree, report_path, revisions)
    if checksummary.farm_gate.enabled():
        data = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share")
        for row in obligation_rows(report_lines(text))[0]:
            if O_FARM_ROW_RE.search(row.requirement):
                for job in O_FARM_JOB_RE.findall(row.evidence):
                    found += [data / "servbot" / "jobs" / job / "exit", data / "servbot" / "jobs" / job / "out.log"]
    out, seen = [], set()
    for p in found:
        q = Path(os.path.abspath(pathroot.expand(p)))
        if q not in seen and q.is_file():
            seen.add(q)
            out.append(q)
    return out


def lint(report_path, brief_path=None, tree=None):
    """-> [(rule, line number, text)]."""
    text = Path(report_path).read_text(errors="replace")
    brief = Path(brief_path).read_text(errors="replace") if brief_path else None
    return lint_text(text, brief, tree, report_path=report_path)


def report_lines(text):
    """TEXT's lines split on its real delimiters only (LF, CRLF): str.splitlines() also splits at a vertical tab, form feed or other
    separator, which then never reach the byte comparison (m7-harden2, m7-orchtool2 review P3 #4)."""
    lines = re.split(r"\r?\n", text)
    return lines[:-1] if lines and lines[-1] == "" else lines


def evidence_job(jid):
    """A successful JSON null means the scheduler has no such job."""
    try:
        record = json.loads(checksummary.mjs_out("status", jid, "--json") or "")
    except ValueError:
        return None
    return rowproof.UNKNOWN_JOB if record is None else record


def lint_text(text, brief, tree, revision=None, report_path=None, notes=None, infos=None, unchecked_evidence=(),
              pre_review=False, job_facts=None):
    """-> [(rule, line number, text)] findings; NOTES, a list when given, gets the unchecked claims ([U1]/[U2]) as the same
    tuples (they are no findings, and no pass either); INFOS, a list when given, gets informational lines ([T1-info]).
    UNCHECKED_EVIDENCE: host paths (as the host names them) an MJS submit left out on purpose (--unchecked-evidence).
    PRE_REVIEW (--pre-review) adds [Y1], the missing `Review range:` field of a report that lists commits, and [H13], a FAIL
    step of the cited tip gate (m7-retrotool34)."""
    notes = [] if notes is None else notes
    infos = [] if infos is None else infos
    lines = report_lines(text)
    out = [("N1", n, x + N1_FIX) for n, x in tablesum.check(text, summary=True, summary_rows=summary_lines(lines))]
    if recipelint.brief_triggers(brief):
        recipe_findings, recipe_notes = recipelint.lint_text(text, brief)
        out.extend(recipe_findings)
        notes.extend(recipe_notes)
    body = [(i + 1, x) for i, x in enumerate(lines) if x.strip()]
    status = STATUS_RE.match(body[-1][1]) if body else None
    if not status:
        out.append(("S1", body[-1][0] if body else 1, "the last line is not exactly `STATUS: DONE` or `STATUS: BLOCKED`: make it the "
                                                             "report's last line, alone (a BLOCKED reason goes on the line above)"))
    tested = [(i + 1, m.group(1)) for i, x in enumerate(lines) if (m := TESTED_RE.match(x))]
    own_task = own_task_id(text, report_path)
    head = revision or (git(tree, "rev-parse", "HEAD") if tree else None)
    if tree and revision is None and head:
        named = re.search(r"^Worktree: .+, branch \S+, tip `?([0-9a-f]{7,40})", lines[0] if lines else "")
        sha = named.group(1) if named else tested[-1][1] if tested else None
        submitted = git(tree, "rev-parse", "--verify", "--quiet", sha + "^{commit}") if sha else None
        if submitted and (submitted == head or later_task_moves(tree, submitted, head, own_task, report_path) is not None):
            if submitted != head:
                infos.append(f"[revision] judging submitted tip {submitted} (lane HEAD {head})")
            head = submitted
        elif named and not (submitted and is_ancestor(tree, submitted, head)):
            out.append(("T1", 1, f"Worktree tip {sha} is not an ancestor of lane HEAD {head}: name the submitted ancestor commit"))
    eval_head = head
    t1_info_ids = None
    full = None
    if not tested:
        out.append(("T1", len(lines) or 1, "no line `Tested: <full sha of HEAD> (...)`: add one above `STATUS:` "
                                       "(`git rev-parse HEAD`; the checks in the parentheses)"))
    elif tree:
        line, sha = tested[-1]
        full = git(tree, "rev-parse", "--verify", "--quiet", sha + "^{commit}")
        if full is None:
            out.append(("T1", line, f"`Tested: {sha}` names no commit of {tree}: name HEAD's full sha (`git rev-parse HEAD`)"))
        elif head and full != head:
            moved = later_task_moves(tree, full, head, own_task, report_path)
            if moved is not None:
                t1_info_ids = moved
                eval_head = full
            else:
                later = (git(tree, "log", "--oneline", f"{full}..{head}") or "").splitlines()
                what = f"{len(later)} commit(s) follow it ({'; '.join(x[:70] for x in later[:3])}{'; ...' if len(later) > 3 else ''})" if later \
                    else "it is not an ancestor of HEAD"
                out.append(("T1", line, f"`Tested: {sha}` is not the tree's HEAD {head[:9]}: {what}. Run the checks on the tip and name it"))
    def source(path):
        return show_strict(tree, f"{full}:{path}")[0] if tree and full else None

    def picture(path):
        p = pathroot.expand(path)
        return p.is_file() if p.is_absolute() else bool(tree and (Path(tree) / p).is_file())

    absent = ([], [])
    inventory = []
    if job_facts is not None:
        reader, log_reader = rowproof.snapshot_readers(job_facts)
    else:
        reader = evidence_job if shutil.which(checksummary.mjs_client()[0]) else None
        log_reader = lambda jid: checksummary.mjs_out("logs", jid)
    errors, gaps, verified = rowproof.check(lines, brief, source, picture, reader,
                                           log_reader,
                                           absent=absent, inventory=inventory)
    if errors or gaps or verified or any(absent):
        infos.append(f"[Z8] rows={len(inventory)} proven={verified} "
                     f"findings={len(errors)} could not look={len(gaps)}")
    defer = verified or any(reason == rowproof.NO_CLIENT for _, reason in gaps)
    errors.extend(absent[0])
    gaps.extend(absent[1])
    for n, reason in gaps:
        notes.append(("Z8", n, f"could not look: {reason}"))
    for n, reason in errors:
        if defer:
            infos.append(f"[Z8] class=docs evidence-only line {n}: {reason}")
        else:
            out.append(("Z8", n, f"no verified row: {reason}"))
    cited = {}
    for i, x in enumerate(lines, 1):
        for m in RESULTS_RE.finditer(x):
            cited.setdefault(m.group(1).rstrip("/."), i)
    claims = [(i, int(m.group(1)), int(m.group(2))) for i, x in enumerate(lines, 1) for m in COUNT_RE.finditer(x)]
    if claims and not cited:
        out.append(("R1", claims[0][0], f"a release check ({claims[0][1]}/{claims[0][2]}) is claimed and no `.../release-check/<run>/results.json` is cited: "
                    "name the run, so the revision it records can be read"))
    for run, line in cited.items():
        if not tree:
            break
        path = (pathroot.expand(run) if run.startswith(("/", "~")) else Path(tree) / run) / "results.json"
        try:
            res = json.loads(path.read_bytes().decode("utf-8"))
        except (OSError, ValueError):
            out.append(("R1", line, f"{run}/results.json is not there (or not readable UTF-8 JSON): the cited evidence must be "
                                      "kept; cite the run folder tools/pc/release_check.py printed, or run it again on the tip"))
            continue
        bad = results_schema(res)
        if bad:
            out.append(("R1", line, f"{run}/results.json is malformed ({bad}): it proves no release run; cite a complete run"))
            continue
        rev, n = res["revision"], len(res["results"])
        attributed = bool(full and rev and is_ancestor(tree, rev, full)) and any(git(tree, "rev-parse", "--verify", "--quiet", sha + "^{commit}") == rev
                         for sha in re.findall(r"\b[0-9a-f]{7,40}\b", lines[line - 1]))
        if full and rev != full and not attributed:
            between = (git(tree, "diff", "--name-only", rev, full) or "").splitlines() if rev else []
            out.append(("R1", line, f"{run}/results.json records revision {rev[:9] or '?'}, not the tested {full[:9]}"
                        + (f" ({len(between)} file(s) differ: {', '.join(between[:4])}{', ...' if len(between) > 4 else ''})" if between else "")
                        + ": run the release check on the committed tip, or say exactly which revision this run proves"))
        if res.get("dirty"):
            d = res["dirty"]
            out.append(("R1", line, f"{run}/results.json was made with uncommitted changes ({', '.join(d[:4])}{', ...' if len(d) > 4 else ''}): "
                        "it is evidence for no commit; commit, then run again"))
        for cl, a, b in claims:
            if b != n and abs(cl - line) <= 3:
                out.append(("R1", cl, f"the report says {a}/{b}, {run}/results.json holds {n} results: state the count "
                                          "the file holds"))
    logs = {}
    if tree:
        out += [("V1", n, v1_fix(x)) for n, x in evidence.check(text, tree, logs)]
    rng = report_range(text)
    rbase = rtip = None
    changed = []
    field = field_range(lines)
    if tree:
        out += range_declaration(lines)
    if pre_review:
        out += missing_range_field(lines)
    if field:
        rng = field[0]
    elif range_field(lines)[0] == "invalid":
        rng = None                         # m7-harden3 (m7-harden2 review P2 #1): an invalid field never falls back to prose
    else:
        for number, line in body:
            if re.match(r"^\W*range\s*[*_]*\s*:", line, re.I):
                infos.append(f"warning: line {number} uses `Range:`. Use `Review range: BASE..TIP` so the reviewer "
                             "can collect range lints.")
                break
    if tree and rng:
        rline = field[1] if field else next(i for i, x in enumerate(lines, 1)
                                            if re.search(r"review range", x, re.I) and RANGE_IN_RE.search(x.replace("`", " ")))
        rbase = git(tree, "rev-parse", "--verify", "--quiet", rng[0] + "^{commit}")
        rtip = git(tree, "rev-parse", "--verify", "--quiet", rng[1] + "^{commit}")
        out += reporttime.check(text, brief or "", tree, rbase, rtip, git)
        if rtip and head and rtip != head:
            moved = later_task_moves(tree, rtip, head, own_task, report_path)
            if moved is not None:
                if t1_info_ids is None:
                    t1_info_ids = moved
                if eval_head == head:
                    eval_head = rtip
            else:
                out.append(("T2", rline, f"the review range ends at {rng[1]} ({rtip[:9]}), the tree's HEAD is {head[:9]}: name the tip handed in, "
                            "and run the lints over that whole range"))
        if not (rbase and rtip):          # m7-orchtool1fix3 (review P2 #3): an unresolved end is a finding before any other M1 check
            bad = [r for r, v in zip(rng, (rbase, rtip)) if not v]
            out.append(("M1", rline, f"the review range {rng[0]}..{rng[1]} does not resolve ({', '.join(bad)}: not a commit in this "
                        "tree): its renames' preflight and evidence are unchecked, which is no pass"))
        marked = bool(field) and empty_range_marked(lines)
        count = (git(tree, "rev-list", "--count", f"{rbase}..{rtip}") or "").strip() if rbase and rtip else None
        if marked and rbase and rtip and not (rbase == rtip and count == "0"):
            # m7-retrotool35: the report-only marker is a claim that the range is one revision; any other range (commits, a BASE past
            # TIP, a count git did not give) is a finding, never a quiet pass
            out.append(("M1", rline, f"the review range field is marked `{EMPTY_RANGE_MARK}` but {rng[0][:12]}..{rng[1][:12]} is not one "
                        f"revision (BASE {rbase[:10]}, TIP {rtip[:10]}, commits {count or 'unknown'}): drop the marker and name "
                        "`BASE..TIP`, or name the base twice when the task made no commit"))
        elif rbase and rtip and count == "0" and not (marked and rbase == rtip):
            # m7-harden7 r1 (retro 2026-11-23 #2): `TIP..TIP` (or a BASE past TIP) holds no commit: M1 has nothing to check;
            # m7-retrotool35: a report-only range `BASE..BASE` says so with the marker and is no finding
            one = "one revision (BASE is TIP)" if rbase == rtip else "empty (BASE is not behind TIP)"
            out.append(("M1", rline, f"the review range {rng[0][:12]}..{rng[1][:12]} is {one}: it holds no commit, so its renames' "
                        "preflight and evidence are unchecked, which is no pass; name the real range `BASE..TIP` (a report-only "
                        f"task with no commit: `BASE..BASE {EMPTY_RANGE_MARK}`)"))
        if rbase and rtip:
            at = eval_head or rtip
            out += rename_evidence(lines, tree, rbase, rtip, rline)
            changed, why = changed_names(tree, rbase, rtip, at)
            if why:
                out.append(("V1", rline, f"cannot list the files {rng[0]}..{rng[1]} changed ({why}): their evidence claims are "
                                     "unchecked; name a review range whose ends are commits of this tree"))
            for f in changed:
                if not (f.startswith("docs/") or f.endswith(".press")):
                    continue
                body_at, bad = show_strict(tree, f"{at}:{f}")
                if bad:
                    out.append(("V1", rline, f"{f}: cannot read it at {(eval_head or rtip)[:9]} ({bad}): its evidence claims are "
                                         "unchecked; commit it as UTF-8 text at the tip"))
                if body_at:
                    # Host logs the MJS submit deliberately left out of the clone prove nothing. The submit lists them
                    # (job.json `unchecked_evidence`, passed as --unchecked-evidence), so a host run and a job run judge
                    # alike: no flag, no note, and a host lint never demotes a finding (m7-toolcarry9). Keep grammar/claim
                    # failures as findings; only the exact missing-log diagnostic of a listed path becomes an unchecked note.
                    omitted = {pathroot.job(Path(p)) for p in unchecked_evidence}
                    for n, x in evidence.check(body_at, tree, logs):
                        missing = any(x == f"evidence {pathroot.host(p)} is not there: keep the cited log (or name it by an absolute path in the tree that holds it)"
                                      for p in omitted)
                        if missing:
                            notes.append(("V1", rline, f"{f}:{n}: {x}; host evidence not staged, unchecked, not a pass"))
                        else:
                            out.append(("V1", rline, f"{f}:{n}: {v1_fix(x)}"))
                    if f.endswith(".md"):
                        out += [("N1", rline, f"{f}:{n}: {x}{N1_FIX}") for n, x in tablesum.check(body_at)]
    if t1_info_ids is not None:
        infos.append(f"[T1-info] HEAD moved by later task(s): {', '.join(t1_info_ids)}")
    read_at = (lambda path: show_strict(tree, f"{eval_head}:{path}")[0]) if eval_head else None
    read_base = (lambda path: show_strict(tree, f"{rbase}:{path}")[0]) if rbase else None
    out += retrypool.check_report(text, brief or "", summary_lines, tree, read_at, read_base, changed)
    out += naming_evidence(text, lines, brief, tree, rng)
    out += retained_results(text, lines, brief, tree, rng)
    # m7-retrotool4 r1 (retro 2026-11-25 #3): [K4] [U1] [U2] [F1]
    fences = fenced_blocks(lines)
    in_fence = lambda i: any(st < i < st + body.count("\n") + 2 for st, body in fences)
    stem = task_stem_of(text, report_path)
    runs = Runs(tree, stem, text, (rbase, rtip) if rbase and rtip else rng, eval_head)
    out += exit_states(lines, runs, brief, in_fence)
    found, unchecked = exit_claims(lines, runs, in_fence)
    out += found
    notes += unchecked
    diff_base = rbase
    if tree and rbase and rtip:
        try:
            diff_base = comparison_base(tree, rbase, rtip)
        except (OSError, RuntimeError, subprocess.CalledProcessError) as e:
            out.append(("G2", 1, f"cannot compare range trees: {e}"))
    docs = added_doc_lines(tree, diff_base, rtip, changed, re.sub(r"-r\d+$", "", stem)) if stem else []
    found, unchecked = unsupported_passes(lines, runs, in_fence, docs, brief)
    out += found
    notes += unchecked
    if tree:
        found, unchecked = chronology(lines, tree, in_fence)
        out += found
        notes += unchecked
    out += farm_evidence(lines, runs, brief, tree, eval_head, tested, rbase=rbase, rtip=rtip, in_fence=in_fence)
    # m7-retrotool7 r1 (retro 2026-11-26 #1): [G1] [G2] [A1] over the review range, [K5] the final tip's lane refs
    out += lane_ref_snapshots(lines, runs, in_fence)
    if tree and rbase and rtip:
        g_line = field[1] if field else next((i for i, x in enumerate(lines, 1) if re.search(r"review range", x, re.I)), 1)
        found, unchecked = range_merges(tree, rbase, rtip, g_line, brief, infos)
        out += found + rename_outs(tree, diff_base, rtip, g_line)
        notes += unchecked
        found, unchecked = acceptance_files(brief, tree, rbase, rtip, g_line)
        out += found
        notes += unchecked
        found, unchecked = claim_coverage(tree, rbase, rtip, g_line, own_task, infos, brief)
        out += found
        notes += unchecked
        found, unchecked = protected_lines(tree, rbase, rtip, g_line, brief, infos)
        out += found
        notes += unchecked
    out += subrec_evidence(tree, rbase, rtip or eval_head, lines, brief, runs)
    found, unchecked = carried_failures(lines, rbase, rtip or eval_head)
    out += found
    notes += unchecked
    # m7-retrotool9 r1 (retro 2026-11-27 #2): [O1]-[O9] the obligation table against the brief and the tree
    o_rows_, o_carried_ = obligation_rows(lines)
    named_tip = rtip or full or (tested[-1][1] if tested else None)
    audit_bounds = (rbase, rtip) if rbase and rtip else (
        reportaudit.legacy_bounds(tree, text, named_tip) if tree and range_field(lines)[0] != "invalid" else None)
    if tree and audit_bounds:
        audit_base, audit_tip = audit_bounds
        audit_lines = [diagnostic_cut(x) if not in_fence(i) else "" for i, x in enumerate(lines, 1)]
        for rule, check in (
            ("H1", lambda: reportaudit.per_commit(tree, audit_base, audit_tip, audit_lines, brief, runs.of("make check"), stem=stem)),
            ("H2", lambda: reportaudit.pre_rename(tree, audit_base, audit_tip, audit_lines, brief)),
            ("H6", lambda: reportaudit.commit_gate(tree, audit_base, audit_tip, audit_lines, brief, runs.of("make check"),
                                                   stem)),
            ("O12", lambda: reportaudit.item_rows(tree, audit_base, audit_tip, brief, o_rows_)),
            # m7-retrotool22 r1 (retro 2026-12-06 #1 #2): [H7] mergetests-range and [H8] make check at the tip
            ("H8", lambda: tip_gates(tree, audit_base, audit_tip, audit_lines, runs, field[1] if field else 1)),
        ):
            try:
                out += check()
            except Exception as error:
                out.append((rule, 1, f"evidence could not be checked: {error}"))
        try:
            audit_changed = reportaudit.git(tree, "diff", "--name-only", comparison_base(tree, audit_base, audit_tip), audit_tip).splitlines()
            found, unchecked = reportaudit.variants(tree, audit_base, audit_tip, text, audit_changed)
            out += found
            notes += unchecked
        except Exception as error:
            out.append(("H4", 1, f"variant evidence could not be checked: {error}"))
    # m7-retrotool22 r1 (retro 2026-12-05 #2 (b) (c), #3): [H9] gap notes and unpiped make check, [H10] checks run in the pane
    out += make_check_notes(lines, fences, in_fence)
    out += pane_runs(lines, in_fence)
    # m7-retrotool32 r1 (retro 2026-12-15 #3): [H11] red or unfinished required checks, [H12] steps carried with no ruling
    h_paths = None
    if tree and audit_bounds:
        try:
            h_paths = reportaudit.git(tree, "diff", "--name-only", comparison_base(tree, *audit_bounds), audit_bounds[1]).splitlines()
        except Exception:
            h_paths = None
    out += red_required(lines, runs, brief, in_fence, status, h_paths)
    out += unruled_carries(lines, brief, in_fence, status, h_paths)
    if pre_review:
        # m7-retrotool34 r1 (retro 2026-12-18 #2): [H13] a FAIL step in the tip gate the report cites for the tip
        try:
            out += tip_gate_fails(lines, tree, rtip or named_tip, in_fence, status, infos=infos)
        except Exception as error:
            out.append(("H13", 1, f"GAP: the tip gate's steps could not be checked: {type(error).__name__}: {error}"))
    out += o_farm_rows(lines, brief, o_rows_, runs, named_tip)
    if brief is not None:
        out += o_rows(lines, brief)
        out += o_census(lines, brief, o_rows_, o_carried_)
        stem_ = re.sub(r"^m7-|[\s-]r\d+$", "", own_task or "")
        found, unchecked = o_carried(brief, o_rows_, o_carried_, stem_, tree, named_tip)
        out += found
        notes += unchecked
        out += o_naming(brief, o_rows_, o_carried_)
        out += o_experiments(brief, o_rows_, o_carried_, runs)
    if tree and rbase and rtip:
        o_line = field[1] if field else next((i for i, x in enumerate(lines, 1) if re.search(r"review range", x, re.I)), 1)
        if brief and any(O_NAMING_RE.search(x) for x, _ in brief_paragraphs(brief)):
            out += o_symbol_rows(tree, rbase, rtip, o_line)
        found, unchecked = o_tiers(tree, rbase, rtip, brief, o_rows_, o_line)
        out += found
        notes += unchecked
        out += o_markers(tree, rbase, rtip, o_line)
    if brief is not None:
        # m7-prereview1fix: a pasted reportlint diagnostic or ack line quotes the check it names; it is no result line for it
        own = [diagnostic_cut(x) for x in lines]
        low = "\n".join(own).lower()
        for cmd, words in brief_checks(brief):
            if all(w.lower() in low for w in words) or result_line_for(own, words):
                continue
            stem = Path(words[0]).stem if words[0].endswith(".py") else None
            want = ("`- reportlint: 0 findings (run last)` (or its real findings) among the checks, above `Tested:` and the "
                    "STATUS line, then run it once more on the finished report" if stem == "reportlint" else
                    f"`- {stem}: <its result>`" if stem else f"`- {' '.join(words)}: <its result>`")
            out.append(("C1", len(lines) or 1, f"the brief's checks name `{cmd}`; the report has no line for it: write {want} "
                        "(or say why it was not run)"))
        if status and status.group(1) == "DONE":
            box, used = BOX_RE.search(brief), elapsed_hours(lines)
            for line, x in summary_lines(lines):
                m = UNDONE_RE.search(AS_WRITTEN_RE.sub("", x))
                if m:
                    left = f"; {used:.1f} h of the brief's {box.group(1)} h time box were used" if box and used is not None and used < float(box.group(1)) - 0.3 else ""
                    out.append(("D1", line, f'`STATUS: DONE`, but the summary says "{x.strip()[:110]}"{left}. Inside the time box, keep going; '
                                "after it, name the item as not done with its best result and lever (BLOCKED only if the task cannot go on)"))
                    break
    elif status and status.group(1) == "DONE":
        for line, x in summary_lines(lines):
            if UNDONE_RE.search(AS_WRITTEN_RE.sub("", x)):
                out.append(("D1", line, f'`STATUS: DONE`, but the summary says "{x.strip()[:110]}". Check the item is named as not done, '
                            "with its best result and lever (BLOCKED only if the task cannot go on)"))
                break
    return sorted(out, key=lambda f: (f[1], f[0]))


def task_name(text, report_path=None):
    heading = next((line for line in text.splitlines() if line.startswith("# ")), "")
    match = TASK_RE.search(heading)
    if not heading and report_path:
        # Some older reports begin with the summary. Their canonical filename supplies the task name.
        filename = Path(report_path).name
        stem = filename.removesuffix("-report.md")
        if stem != filename and ATTEMPT_SUFFIX_RE.search(stem):
            match = TASK_RE.fullmatch(stem)
    return ATTEMPT_SUFFIX_RE.sub("", match[0]) if match else None


def review_packet(brief, report, report_path, tree, tip, review_rev):
    """Validate the handoff against the tested commit, even when the lane has advanced."""
    brief_name = task_name(brief)
    report_name = task_name(report, report_path)
    if not brief_name or brief_name != report_name:
        return None, [("Q2", 1, f"report task {report_name or '(missing)'} does not match brief task {brief_name or '(missing)'}: "
                                    "pass this report's own brief, or name the brief's task in the report's title")]
    stamps = [(n, match[1]) for n, line in enumerate(report.splitlines(), 1) if (match := TESTED_RE.match(line))]
    if len(stamps) != 1:
        return None, [("Q3", 1, "review packet needs exactly one Tested commit: keep one `Tested: <sha> (...)` line")]
    number, sha = stamps[0]
    tested = git(tree, "rev-parse", "--verify", "--quiet", sha + "^{commit}")
    if not tested:
        return None, [("Q3", number, f"Tested commit {sha} does not exist in {tree}: name a commit of the lane branch")]
    if git(tree, "merge-base", tested, tip) != tested:
        return None, [("Q4", number, f"Tested commit {tested[:12]} is outside lane HEAD {tip[:12]}'s ancestry: name a "
                                         "commit of the lane branch (its HEAD when the task is done)")]
    if review_rev and git(tree, "rev-parse", "--verify", "--quiet", "--end-of-options", review_rev + "^{commit}") != tested:
        return None, [("Q4", number, f"requested review revision {review_rev} differs from Tested commit {tested[:12]}: "
                                         "review the Tested commit, or test the requested revision and name it")]
    if (bounds := report_range(report)) and not all(
        git(tree, "rev-parse", "--verify", "--quiet", "--end-of-options", rev + "^{commit}") for rev in bounds
    ):
        return None, [("Q4", number, f"review range {'..'.join(bounds)} contains an unresolved commit: name a range whose "
                                         "ends are commits of the lane tree")]
    return tested, []


ACK_RE = re.compile(r"^\s*(?:[-*]\s+)?reportlint ack \[([A-Z][0-9]+)(?:\s+line\s+([0-9]+))?\]\s+(?:`([^`\n]+)`|\"([^\"\n]+)\")\s*(?::|--|\u2014)\s*(.*?)\s*$")
ACK_MIN_SUBJECT = 8   # non-blank characters of the quoted subject: a short quote would match any finding of its rule
ACK_MIN_WORDS = 3     # words of the rationale


def acknowledgments(report):
    """The report's acknowledgment lines, one per finding: `- reportlint ack [D1] `<words of its message>`: <why it is wrong>`, or
    `[D1 line 42]` to name the finding by the line it reports as well. Returns (line, rule, finding line or None, subject, rationale)
    for each well-formed line and (line, problem) for each malformed one."""
    acks, bad = [], []
    for n, line in enumerate(report.splitlines(), 1):
        if not re.match(r"^\s*(?:[-*]\s+)?reportlint ack\b", line):
            continue
        m = ACK_RE.match(line)
        if not m:
            bad.append((n, "an ack line is `reportlint ack [RULE] `<words of the finding's message>`: <rationale>` "
                           "(or `[RULE line N]` to name the line the finding reports)"))
            continue
        rule, at, subject, rationale = m[1], int(m[2]) if m[2] else None, (m[3] or m[4]).strip(), m[5]
        if len(re.sub(r"\s", "", subject)) < ACK_MIN_SUBJECT:
            bad.append((n, f"the ack's quoted subject `{subject}` is shorter than {ACK_MIN_SUBJECT} characters: quote enough of the finding's message to name it"))
        elif len(re.findall(r"[A-Za-z]{2,}", rationale)) < ACK_MIN_WORDS:
            bad.append((n, f"the ack for [{rule}] gives no rationale (at least {ACK_MIN_WORDS} words after the quoted subject): say why the finding is wrong"))
        else:
            acks.append((n, rule, at, subject, rationale))
    return acks, bad


def account(found, report):
    """Split the findings into those the report acknowledges and those left. Each ack line is resolved against the **whole** finding set
    before any coverage counts (m7-prereview1fix2): the findings of its rule (at its line, when it names one) whose message holds the
    quoted subject must be exactly one finding identity (rule, line, message; the same diagnostic printed twice is one identity), and the
    ack covers that one. A subject that two different findings hold (shared boilerplate such as `the brief's checks name`) is
    ambiguous and acknowledges nothing; a second ack of the same finding stays on it and never moves on to another. A raw pasted
    `reportlint: [D1] ...` diagnostic or a tag named on a result line acknowledges nothing.
    Returns (left, number covered, malformed acks, notes): a note is (line, text) for an ack that covers nothing new."""
    acks, bad = acknowledgments(report)
    covered, by_identity, notes = set(), {}, []
    for n, rule, at, subject, _ in acks:
        if rule in NO_ACK_RULES:
            # m7-retrotool22 r1 (retro 2026-12-05 #2): a missing per-commit or tip `make check` is a hard failure
            notes.append((n, f"[{rule}] accepts no ack (retro 2026-12-05 #2): fix the evidence; the ack covers nothing"))
            continue
        hits = [i for i, f in enumerate(found) if f[0] == rule and (at is None or f[1] == at) and subject in f[2]]
        ids = sorted({found[i] for i in hits}, key=lambda f: (f[1], f[2]))
        tag = f"[{rule}{f' line {at}' if at is not None else ''}]"
        if not ids:
            notes.append((n, f"no {tag} finding whose message holds `{subject}`: it acknowledges nothing; quote words of a "
                             "printed finding of that rule, or delete the line"))
        elif len(ids) > 1:
            notes.append((n, f"{tag} `{subject}` is ambiguous: {len(ids)} findings hold it (lines "
                             f"{', '.join(str(f[1]) for f in ids)}); it acknowledges nothing. Quote words only one finding's message holds"
                             f"{'' if at is not None else ', or name its line: `[' + rule + ' line N]`'}"))
        elif ids[0] in by_identity:
            notes.append((n, f"{tag} `{subject}` repeats the ack on line {by_identity[ids[0]]}: it stays on that finding "
                             f"(line {ids[0][1]}) and covers no other"))
        else:
            by_identity[ids[0]] = n
            covered.update(hits)
    left = [f for i, f in enumerate(found) if i not in covered]
    return left, len(covered), bad, notes


# How to clear the codes reports fail on most (m7-slpre1, sesslog 2026-12-07 item 3: coders read this file's source in 182 sessions
# to learn what a finding wants). One line each, printed once per code present, these codes first in this order.
HOW_TO_CLEAR = {
    "U1": "record the check's run at the tip (`tools/checksummary.py run --task ID --check NAME -- CMD`, or for an MJS job "
          "`checksummary.py record --task ID --check NAME --mjs-job JOB`), then paste `tools/reportfill.py BASE --task ID`'s Checks "
          "lines; never type a PASS by hand",
    "S1": "make the last line exactly `STATUS: DONE` or `STATUS: BLOCKED`, written only after every check has its result",
    "T1": "commit everything, then paste `tools/reportfill.py BASE --task ID`'s `Tested:` line: its sha is the tree's HEAD",
    "C1": "give each backticked command of the brief's `Checks:`/`Also:` lines a report line with its result (`- NAME: ...`), "
          "or say why it was not run (`MJS GAP: ...`)",
    "O4": "add an obligation-table row for the naming pass / naming rows: the `docs/naming/<unit>.md` rows it added and their result",
    "E1": "retain `tools/namepreflight.py BASE..TIP --evidence`'s whole output (heading, table, last line) as a named `.team/` file "
          "the report cites, over the review range",
    "H1": "give each code commit its own green code-only commit gate (SHA, gate: N/N passed, exit 0), or full `make check` "
          "for packer inputs (`tools/mjs/run.py SHA -d ...` from this worktree, recorded with "
          "`checksummary.py record --mjs-job JOB`) and a report line binding that sha to its result; a red one is fixed in a new commit",
    "X1": "add the path to your LIVE `docs/claims.md` row in a commit BEFORE the commit that touches it (`tools/claimslint.py --range "
          "BASE..TIP --task ID` lists them); a committed range is not rewritten: acknowledge the ones already in it",
    # m7-slpre1fix1 (review of m7-slpre1 r1, finding 1): every other code reportlint can emit (its own findings and those of
    # retrypool, recipelint, reportaudit and reporttime it forwards), in code order. tests/test_reportlint_howto.py fails closed
    # when an emitted code has no line here.
    "A1": "touch only the files the brief's `Exact files:` line lists: revert the others in a new commit, or ask the "
          "orchestrator to widen the list",
    "B1": "fix the brief's `## Retry pool`: one `- unit:function` line per entry and one `Allowed exclusions:` line "
          "(`... none` when there are none); an orchestrator edit, not a coder's",
    "B2": "add `Retry evidence: required` to the brief's new `## Retry pool` section (an orchestrator edit of the brief)",
    "D1": "inside the time box, keep working on the item the summary names as not done; after it, name the item as not done "
          "with its best result and lever (STATUS: BLOCKED only when the task cannot go on)",
    "E2": "add a line `lane refs: <branch> <sha>, ...` naming each lane ref the `namepreflight --evidence` run used "
          "(`lane refs: none` when it had none)",
    "E3": "give formlint, devicelint, extentlint and claimslint one result line each (`- formlint: <result>`), or say why "
          "one was not run (`MJS GAP: ...`)",
    "E4": "retain `tools/fakematch.py --check --range BASE`'s output (a fenced paste or a named `.team/` file) and state the "
          "finding count it prints",
    "F1": "quote a passing, non-dirty farm/MJS run of the tip (or a commit with the tip's tree) on the `Tested:` line, or "
          "cite the brief's lane-tip delegation or waiver",
    "G1": f"merge only the integration branch at Step 0 (`git merge --no-edit {integration_branch()}`); another merge needs the brief's "
          "`Authorized merge: <sha> (<reason>)` line, so ask the orchestrator",
    "G2": "update the table the renamed file is listed in (docs/claims.md row, the config path still named outside docs/, "
          "or the functest registry) in a new commit",
    "H2": "for each rename commit, cite the pre-rename check (namepreflight / lint) run at its parent or an earlier "
          "ancestor, with that run's sha and result",
    "H3": "retain one `###` section per measured form in the hard-log appendix and make the log's stated form count equal "
          "the sections kept (or reduce the count and say where the rest went)",
    "H4": "make each appendix form reconstructable (its full C, unit and function named) so the lint can rebuild it, or "
          "drop the form from the appendix",
    "H5": "remove the whitespace errors `git diff --check BASE TIP` prints for the hard log and its appendix, in a new commit",
    "H6": "submit each code commit's `make check` (`tools/mjs/run.py SHA -d ...`) before your next code commit and collect "
          "the timed evidence with `tools/commitgate.py --range BASE..TIP --task ID --collect-only` on the host",
    "H7": "run `set -o pipefail; make mergetests-range BASE=<BASE>` in MJS at the tip (`tools/mjs/run.py TIP -d ...`) and "
          "record it (`checksummary.py record --mjs-job JOB`); single pytest files never stand in",
    "H8": "run `set -o pipefail; make check` in MJS at the tip sha (`tools/mjs/run.py TIP -d ...`), record it "
          "(`checksummary.py record --mjs-job JOB`) and cite it; an earlier sha never counts",
    "H9": "rerun the make check as `set -o pipefail; make check | tail ...` in MJS and replace the `Gap:` / no-per-commit-job "
          "note with that run's result",
    "H10": "run that check as an MJS job at the tip and cite its MJS ID, or add an `MJS GAP: <check> ...` line saying why it "
           "could not run in MJS (only reportlint and claimslint --add/--release may run in the pane: SESSLOG-Q1)",
    "H11": "fix the cause and rerun the required check at the tip in MJS until its job finishes green (cite that MJS ID), or "
           "cite the orchestrator's ruling on the line; a red, timed-out or unfinished required check is never a carried row",
    "H12": "do the brief step (or run the required check) in this task, or cite the orchestrator ruling that carries it on the "
           "same line (`orchestrator YYYY-MM-DD ...` or a ruling id such as `TC6-Q1`); quote a word in backticks to mention it",
    "H13": "fix the failing step and rerun the tip gate at the tip in MJS (cite its job ID on the `tip gate` line), or cite the "
           "orchestrator's ruling for that step on a line that names it; a GAP needs a readable, finished tip gate log of the tip",
    "K1": "copy the lane refs from one retained run's record (`tools/checksummary.py summary` prints them), not a mix of runs",
    "K2": "state each BASE and tip count from its own run's output: paste `tools/checksummary.py summary`'s lines",
    "K3": "make the count or exit status on that line the one the named output records: paste `tools/checksummary.py "
          "summary`'s line",
    "K4": "state the retained run's exit status, failure or finding count on a line naming its file or tool: paste "
          "`tools/checksummary.py summary`'s line",
    "K5": "give the final tip run's lane refs (`tools/checksummary.py summary`), or mark the refs as the earlier run's",
    "L1": "move the free-form commands of the recipe section into a ```recipe block so recipelint can read them",
    "L2": "assign each recipe variable before its first use and write paths without `..`, so the paths can be compared",
    "M1": "paste `tools/namepreflight.py BASE..TIP --skipped REPORT`'s heading, table, `Skipped files` section and last line "
          "over the exact review range, unedited",
    "N1": "make the stated total equal the sum of the table's rows (or fix the row that is wrong)",
    "O1": "add the obligation table the brief asks for (`## Obligations`, one row per obligation) and give each row a real "
          "result, not pending or triage",
    "O2": "add an obligation row per lint of the brief's baseline census, naming the lint and its measured count",
    "O3": "add an obligation row or `## Carried` line per carried repair of the brief's `Also first` line, naming its task, "
          "file or `Item N`",
    "O5": "add a `docs/naming/<unit>.md` row for each non-default name the range adds to config/symbols*.txt",
    "O6": "add an obligation row for each experiment of the brief's `## Do` items (`item N` and its result); a substitute "
          "run is no PASS",
    "O7": "restore the tier the range lowered (a new commit), or ask for a `Demote:` line naming the function in the brief",
    "O8": "make the row's tier the function's tier at the tip (`tools/demotecheck.py` measures it)",
    "O9": "make the FAKEMATCH marker cite a function defined in that unit or file (or drop the citation)",
    "O10": "give the farm/MJS row the final job's retained output or result for the tested revision, and explain any "
           "descendant tested",
    "O11": "cite in the row's Evidence cell the repairing commit or a check for each path or symbol the carried repair names",
    "O12": "give each brief item its own obligation row: name the item in the obligation cell, with its evidence and result",
    "P1": "add the `## Retry dispositions` table (`Function / Disposition / Exclusion`) with one row per pool entry, and "
          "`Retry evidence: required` in the brief",
    "P2": "cite measured evidence in the row's Evidence cell: a measured form and result, a hard-log row or a farm/MJS job",
    "P3": "end a pending row's evidence with `<br>Pending: <the outstanding work>`",
    "P4": "state each tier's subtotal once as `TIER: N functions, N B` in the summary",
    "P5": "build the expected objects in the lane (`make expected`, in MJS) so the function sizes can be read, or fix the "
          "subtotal to them",
    "P6": "cite a linked figure or linked `tools/diff.py` verdict for the row, as the brief requires",
    "P7": "fix the retry row the message names (its id, disposition or exclusion code) to match the brief's pool",
    "Q2": "pass the report's own brief to `--review-packet` (or name the brief's task in the report)",
    "Q3": "keep exactly one `Tested: <sha> (...)` line in the report",
    "Q4": "name a commit of the lane branch on the `Tested:` line (its HEAD when the task is done)",
    "R1": "cite each release check's `.../release-check/<run>/results.json` from a run of the tested revision with no dirty "
          "files, and the count it records",
    "T2": "make the review range end at the tree's HEAD (`BASE..<HEAD sha>`) and rerun the lints over that whole range",
    "U2": "make the order claim agree with git (`git merge-base --is-ancestor A B`), or name the two commits by sha",
    "V1": "make each `Evidence:` line agree with the log it names (rerun the probe and retain the log, or correct the claim)",
    "W1": "name the keep-going retry box's claim-to-record commit interval (its claim commit and record commit)",
    "W2": "count only permuter jobs that searched: a queue-only job is no search and no row minutes",
    "X2": "fix the tip-only test failures in the range (a new commit), and state each run as a `tools/checksummary.py "
          "summary` line or `pytest FILES at BASE|tip: N failed, M passed`",
    "X4": "quote the exact subreclint summary, diagnostics, BASE..tip range and MJS ID in Checks; retain its tip MJS "
          "record with checksummary.py record (job exit 0 or 1, exact log count required); use the heading `Checks` exactly; "
          "give each site a separate `file:line: kept raw: reason` or "
          "`file:line: fixed in SHA: reason` disposition",
    "X3": "restore the protected line as it was at BASE (with its comment), or ask for a `Protect-allow:` line in the brief",
    "Z8": "cite a completed job and log quotes, file.py::test, picture or READ file:line in each required table row",
    "Y1": "add a line of its own `Review range: BASE..TIP` (two revisions: the Step 0 merge and the tip); a report with no commit: "
          "`Review range: `BASE..BASE` (empty: report only)` (tools/reportfill.py BASE prints it); a `Range:` line or "
          "a range in prose is not read",
}


def print_how_to_clear(found):
    """One `reportlint: how to clear [RULE]: ...` line per code among `found`, HOW_TO_CLEAR's order (m7-slpre1fix1: every
    code; one the table lacks still gets a line, pointing at its docstring entry, never silence)."""
    codes = {rule for rule, _line, _message in found}
    for rule, text in HOW_TO_CLEAR.items():
        if rule in codes:
            print(f"reportlint: how to clear [{rule}]: {text}")
    for rule in sorted(codes - set(HOW_TO_CLEAR)):
        print(f"reportlint: how to clear [{rule}]: no guidance line yet: read the [{rule}] entry of `tools/reportlint.py`'s "
              "docstring and the finding's own message")


def print_pre_review(path, found, report, unchecked=(), infos=()):
    """--pre-review: print only the findings the report does not acknowledge one by one, then one summary line; 1 when any is left."""
    left, done, bad, notes = account(found, report)
    for msg in infos:
        print(f"reportlint: {msg}")
    for rule, line, message in left:
        print(f"reportlint: [{rule}] {path}:{line}: {message}")
    print_how_to_clear(left)
    for line, problem in bad:
        print(f"reportlint: ack {path}:{line}: {problem}")
    for line, text in notes:
        print(f"reportlint: ack {path}:{line}: {text}")
    print_unchecked(path, unchecked)
    print(f"reportlint: pre-review: {len(left)} not accounted for ({done} accounted)"
          + ("; fix each, or acknowledge it on a line of its own: `- reportlint ack [RULE] `<words only its message holds>`: <why it is wrong>`"
             if left else ""))
    return 1 if left else 0


def print_unchecked(path, notes):
    """The claims [U1]/[U2] could not check: printed as such after the findings, never counted as a finding or as a pass."""
    for rule, line, message in notes:
        print(f"reportlint: unchecked [{rule}] {path}:{line}: {message}")
    if notes:
        print(f"reportlint: {len(notes)} claim note(s) unchecked (no finding, and no pass)")


def print_findings(path, found, notes=(), infos=()):
    for msg in infos:
        print(f"reportlint: {msg}")
    for rule, line, message in found:
        print(f"reportlint: [{rule}] {path}:{line}: {message}")
    print_how_to_clear(found)
    print_unchecked(path, notes)
    print(f"reportlint: {len(found)} finding{'s' if len(found) != 1 else ''}")
    return 1 if found else 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0], epilog=ADVISORY)
    ap.add_argument("report", nargs="?")
    ap.add_argument("--brief")
    ap.add_argument("--tree", help="the worktree the report speaks of (default: the one the report lies in)")
    ap.add_argument("--rev", help="judge the submitted commit instead of the current lane HEAD")
    ap.add_argument("--review-packet", nargs=2, metavar=("BRIEF", "REPORT"))
    ap.add_argument("--review-rev", help="require this exact dispatch revision in --review-packet mode")
    ap.add_argument("--pre-review", action="store_true",
                    help="with REPORT: only findings the report does not acknowledge one by one (`reportlint ack [RULE] `<subject>`: <why>`) count; "
                         "short output, exit 0/1 (Servbot's pre_review check)")
    ap.add_argument("--path-root", help="the host's / is at this folder (an MJS job: tools/mjs/reportlint_job.py); paths the "
                    "report names resolve under it, nothing else changes")
    ap.add_argument("--unchecked-evidence", action="append", default=[], metavar="PATH",
                    help="repeatable: a host log a changed document cites that the MJS submit left out on purpose "
                         "(tools/mjs/reportlint_job.py's job.json `unchecked_evidence`); its missing-log [V1] becomes an "
                         "unchecked note, not a finding. Absent (every host run): no such note")
    ap.add_argument("--job-facts", metavar="PATH",
                    help="read-only JSON snapshot of MJS job records and log lines staged by tools/mjs/reportlint_job.py "
                         "(used by [Z8] in place of the live MJS client)")
    ap.add_argument("--list-inputs", action="store_true",
                    help="with REPORT: print the files outside git the lint would read (one absolute path a line), lint nothing")
    a = ap.parse_args(argv)
    pathroot.set_root(a.path_root)
    if a.list_inputs:
        if not a.report or a.review_packet or a.pre_review or a.rev:
            ap.error("--list-inputs takes REPORT [--brief BRIEF] [--tree DIR] only")
        for p in list_inputs(a.report, a.brief, a.tree):
            print(p)
        return 0
    if (a.rev and (not a.report or a.review_packet)
            or a.review_packet and (a.report or a.brief)
            or a.review_rev and not a.review_packet
            or not (a.report or a.brief or a.review_packet)
            or a.pre_review and (a.review_packet or not a.report)):
        ap.error("use REPORT [--brief BRIEF] [--pre-review], --brief BRIEF, or --review-packet BRIEF REPORT")
    if a.review_packet:
        a.brief, a.report = a.review_packet
    print(f"reportlint: {ADVISORY}")
    inputs = {}
    for kind, path in (("brief", a.brief), ("report", a.report)):
        if not path:
            continue
        try:
            inputs[kind] = Path(path).read_text(errors="replace")
        except OSError as error:
            print(f"reportlint: [Q1] {path}: cannot read {kind}: {error.strerror}", file=sys.stderr)
            return 2
    if not a.report:
        return print_findings(a.brief, retrypool.check_brief(inputs["brief"]))
    tree = Path(a.tree) if a.tree else find_tree(a.report)
    head = git(tree, "rev-parse", "HEAD") if tree else None
    if head is None:
        print(f"reportlint: no git tree for {a.report} (give --tree DIR)", file=sys.stderr)
        return 2
    revision = None
    if a.rev:
        revision = git(tree, "rev-parse", "--verify", f"{a.rev}^{{commit}}")
        if not revision:
            print(f"reportlint: --rev {a.rev!r} does not name a commit", file=sys.stderr)
            return 2
    if a.review_packet:
        revision, found = review_packet(inputs["brief"], inputs["report"], a.report, tree, head, a.review_rev)
        if found:
            return print_findings(a.report, found)
        print(f"reportlint: review packet Tested {revision}")
    job_facts = None
    if a.job_facts:
        try:
            job_facts = rowproof.load_snapshot(a.job_facts)
        except rowproof.SnapshotError as error:
            print(f"reportlint: [Z8] {a.job_facts}: cannot read job facts: {error}", file=sys.stderr)
            return 2
    notes, infos = [], []
    found = lint_text(inputs["report"], inputs.get("brief"), tree, revision, report_path=a.report, notes=notes, infos=infos,
                      unchecked_evidence=a.unchecked_evidence, pre_review=a.pre_review, job_facts=job_facts)
    if a.pre_review:
        return print_pre_review(a.report, found, inputs["report"], notes, infos)
    return print_findings(a.report, found, notes, infos)


if __name__ == "__main__":
    sys.exit(main())
