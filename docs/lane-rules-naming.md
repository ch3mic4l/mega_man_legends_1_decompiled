# Lane rules: naming (renames, the naming pass, name rows, claims for renames)

**Strict renaming only (user 2026-12-19, [P20c] in `docs/lane-rules-promotion.md`):** naming work changes identifiers and comments
only: no retype, struct split/merge, width/layout change, include swap or expression change, even if a plan row asks. List such items
as "Deferred (not naming)" for the user. Pure renames re-key FAKEMATCH/lint baselines without the per-body proof ([P20b]).

Read by a task that renames, names or writes name rows (index: `docs/lane-rules-functions.md`). `CLAUDE.md` and "Coder rules" in
`docs/lane-rules.md` still apply; a task that also edits game C reads `docs/lane-rules-promotion.md` too. Each rule is tagged `[ID]`; its
reason, date and full old wording are under `### ID` in `docs/lane-rules-history.md` (not read by tasks; where a line here is unclear,
that wording decides).

**Naming files** [N0] (old place: Coder rules [C2], [C3]):
- `docs/naming.md` holds the rules and an index only. A name row goes in `docs/naming/<unit>.md` (main: `main-80010000.md` below
  0x80040000, `main-80040000.md` to 0x8007FFFF, `main-80080000.md` from 0x80080000 (m7-namesplit2); `other.md` when the Address cell names no unit), under its task's `###` heading and table
  header (add both for a new task); its prose in `docs/naming/notes.md` under the same heading.
- A per-task naming section (`## m7-<task> r<N>`) goes at the end of `docs/naming-log/<unit>.md` of the unit the task changed most
  (`general.md` for none). Keep every committed file under 512 KiB.
- A branch that still has the old single naming files: Step 0 starts with `INTEGRATION=$(python3 tools/branches.py integration)` and `git merge --no-ff --no-commit "$INTEGRATION"`, then
  `.venv/bin/python tools/namingsplit.py merge "$(git merge-base HEAD "$INTEGRATION")" "$INTEGRATION"`, then `git commit`. On exit 10 resolve the
  conflict markers it left (keep both sides' rows) and `git add` the file. `tools/orch/mergetip.sh` does the same at the merge.

**Naming pass** [N4]: after a function is done (MATCHING, or FUNCTIONAL with its test): a short human comment (about 4 lines: what it
reads, writes and calls, and when it runs; no step-by-step narration; masks as `mask 0x08`), readable locals and parameters, and names
for the function, its globals and its fields when honest, in its own `[sym]` commit with a row in `docs/naming/<unit>.md`
(`docs/naming.md`, "Names").

**Renames and formlint** [N3]: a rename resolves the formlint findings **its own edit introduces** in its callers; when that reaches
another lane's files, the name stays a proposal in `docs/naming.md`. A finding the rename only exposes (a baseline finding, [P20]) is
no reason to demote or to drop the rename (user 2026-11-26 "Baseline them").

**When a rename is allowed: ruling 23** [N2] (`/home/chris/MML1/.team/orch/stale-claim-rule.md`, last two paragraphs):
- Allowed when no **live** claim of another lane covers its file or section. A row is live when its task (exact id and attempt) is
  `queued` or `running`, a fix task of it (`<task>fix*`) is `queued` or `running`, or its review said CHANGES and its work is not yet in
  master. A done task with no open fix round, or a task absent from `servbot ls --all` (before 2026-10-23), is historical; only a
  failing Servbot read counts as live. A row in `docs/claims-archive.md` is historical (the sweep moves only rows that are over);
  the live-claim test reads `docs/claims.md`.
- **Parked tasks stay live; overlap is judged per function** (retro 2026-11-27 #3): a `parked` task (running, waiting on a job) or a
  `ready` one (its job done, waiting to resume on its lane) is running, so its claim rows stay live until it is done, whatever their
  state cell says (a `released` written before then ends nothing; Servbot holds the claims the same way). A live row blocks a rename
  only in a function it covers: the functions it names, or every function of a file or section it claims whole.
- Apply it through three checks: **task** (each claim row's task, from `servbot ls --all --json`), **review** (any CHANGES verdict and
  whether its work is in master), **section** (`tools/branchclash.py` clean for the section on every open lane branch, and no rename
  hunk inside a function a live row claims). Also required: the range lint-clean at BASE (a `BASELINE` finding, [P20], does not count) and your own claim row before the first edit.
- **Advisory evidence:** at Tested, paste `.venv/bin/python tools/namepreflight.py BASE..<tip> --evidence --task <Servbot id>` (in MJS:
  `.venv/bin/python tools/mjs/run.py <tip> --servbot-snapshot -c 1 -m 2G -t 30m --key mml-<task>-evidence-<tip> -- .venv/bin/python
  tools/namepreflight.py BASE..<tip> --evidence --task <Servbot id> --master <sha> --lane <branch>`,
  which reads the Servbot snapshot taken at submit; the job's clone has no integration branch and a detached HEAD, so give both:
  `<sha>` is the full sha of the integration revision you merged at Step 0, an ancestor of `<tip>`, and `<branch>` your lane's branch;
  table and last line, or the full output attached under `.team/` and named), with the revision and lane refs it ran at (`lane refs: lane3
  1a2b3c4d5e, ...`). It is advisory: for each `LIVE` row state your ruling-23 classification and why.
- **`--skipped`:** also paste `.venv/bin/python tools/namepreflight.py BASE..<tip> --skipped <your report>` (table, skipped-file list,
  last line); give each `UNRELEASED` row its ruling-23 classification.
- `--rule base` (only for a brief that requires clause (iii) of [N1]): add `--rule base --late <Step 0 merge sha> --base <the same
  sha>` (your first master merge since the task started). Its verdicts are advisory too.
- `tools/reportlint.py --brief` checks the evidence, the lint result lines and a stated fakematch count ([E1]-[E4], advisory).

**Stale claims: release evidence** [N1] (only where a brief requires it; a historical row needs none under ruling 23):
- Base rule: a row is released when its task is `done` in Servbot (`servbot ls --all --json`), its bare name is a whole word in a
  master commit subject that records the work's landing (never a claim announcement or a commit from before the work reached master),
  and no fix round of it is open.
- (i) A row of this lane's own earlier task, `done` with no open fix round, does not block a rename on the same branch.
- (ii) A task from before the queue log (created before 2026-10-23): released when its name is in a master subject and the row says
  done, merged or released.
- (iii) A rename made while another lane's claim was live is reverted, unless at the fix round that task meets the base rule and the
  fix round's Step 0 merge brought its merge in with no conflict in those files (cite per file: row, done state, merge sha and subject,
  clean merge). A rename whose claiming task is not on master yet is reverted to a proposal.
- Never edit historical claim rows' text; never cite a preflight sha as release evidence.
