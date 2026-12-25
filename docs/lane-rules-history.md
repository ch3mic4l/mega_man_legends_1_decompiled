# Lane rules: history (not read by tasks; the reason and date behind each rule)

Not read by tasks; the reason and date behind each rule. Each `### ID` below is the **full old wording** of one rule, moved here
verbatim from `docs/lane-rules.md` ("Coder rules", `R`) or the old `docs/lane-rules-functions.md` (`F`) by m7-rulesplit1 r1
(2026-11-27, user speedup item 9.1). The task sheets carry each rule as a short line tagged with the same ID (`[C3]`, `[M23]`).
Where a short line is unclear, the wording here decides. Find a ruling by function or form: `grep -n NAME docs/lane-rules-history.md`.
Old line numbers are those at commit 892d4c09e2. A later dated ruling goes in the task sheet as a short line and here in full.

### H0: Lane-rules sheet header

(old: `docs/lane-rules.md` lines 3-6)

This sheet replaces reading `docs/team.md` and `docs/compiler.md` whole (user 2026-10-24: lower token use). `CLAUDE.md` is always loaded and still
applies. Open the long docs only for the one section you need, and search them (`grep -n`) instead of reading them: the name rows
(`grep -rn ADDRESS docs/naming/`, one file per unit since 2026-11-27), `docs/commands.md` (175 KB) and `docs/claims.md` (137 KB) are far too big to read. The function rules (decompiling, matching, naming) are
a second sheet, `docs/lane-rules-functions.md`, read only by the tasks "Coder rules" sends there (split 2026-11-15).

### C1: Your task

(old: `docs/lane-rules.md` lines 10-12)

**Your task.** The prompt names the brief, the report path (absolute, under `/home/chris/MML1/.team/`) and your queue task id. Work only in the
worktree and branch the brief names. Never touch `master`, never push. Commit as `CLAUDE.md` says ("Commits"), with `make check` green before
every commit. Use only the `servbot` verbs on your own task that the prompt lists. Never add, cancel or reprioritise tasks.

### C1a: Every job through MJS, two pane exceptions

(new 2026-12-08, m7-slmjs1; session-log review 2026-12-07 item 1, `.team/orch/sesslog-2026-12-07.md`.) The user's 12-02 16:5x
ruling put every job, however light, through MJS. The review measured the cost: the report lint took about 4 min as a job against
5 s in a pane; reviews with an MJS job took a median 6.9 min against 1.9 without; Claude coders were blocked on jobs 524 of 674 h.
SESSLOG-Q1 (user 12-07 22:0x) allowed the report lint in the pane as a named one-entry list ("never 'light jobs'"); CLAIMEDIT-Q1
(12-08 00:0x) added the claim-row edit (`claimslint --add` / `--release`) as the second entry. The sizing line cites the same
review: queue wait median 0.7 min at `-c 4` and 7.3 min at `-c 8`. [C1]'s "keep working, never park on the per-commit check"
answers the review's 53 h of waits on per-commit `make check` jobs in 116 sessions.

### C2: Start

(old: `docs/lane-rules.md` lines 14-16)

**Start.** `git merge --no-ff master` (`make check` green). That merge commit is your range base, unless the brief says otherwise. A branch
that still has the old single naming files (below) uses `git merge --no-ff --no-commit master`, the naming resolver, then the commit. Fixes a review
asks for come as an addendum at the end of your brief. Do them first. Never reset, amend or rebase commits that are parked, in review or merged.

### C3: Merge conflicts with master

(old: `docs/lane-rules.md` lines 18-38)

**Merge conflicts with master.** Resolve the routine ones yourself (user 2026-10-30); don't stop BLOCKED for them:
- `docs/claims.md`, `docs/naming/<unit>.md`, `docs/naming-log/<unit>.md` and other row lists: keep **both** sides' rows.
- Naming files (split per unit 2026-11-27, m7-namesplit1; a committed file must stay under 512 KiB): `docs/naming.md` holds the rules and an
  index only. A name row goes in **`docs/naming/<unit>.md`** (main: `main-80010000.md` below 0x80040000, `main-80040000.md` from there;
  `other.md` when the Address cell names no unit), under its task's `###` heading and table header (add both for a new task); its prose
  in `docs/naming/notes.md` under the same heading. A per-task naming section (`## m7-<task> r<N>`) goes at the end of
  **`docs/naming-log/<unit>.md`** of the unit the task changed most (`general.md` for none). A branch from before the split that still
  has the old single files: Step 0 is, in this order, `git merge --no-ff --no-commit master` (conflicted or not), then
  `.venv/bin/python tools/namingsplit.py merge "$(git merge-base HEAD master)" master`, then `git commit` (a merge already committed
  has both sides split, and the resolver then routes nothing: a clean `merge=union` log append would stay in the hub). It puts master's
  hubs back with your edits to their retained text (rules, File names rows, the log's head) merged in, and routes your branch's row
  and section changes into master's parts (exit 10: a part or a hub kept conflict markers and is unmerged; resolve them, keeping
  both sides' rows, and `git add` it).
  `tools/orch/mergetip.sh` does the same when master merges such a tip.
  - `docs/claims.md` is one table: one line per row, exactly 3 cells (lane | scope | state), no blank or other line among the rows. Write an
    honest current state; the orchestrator writes the final state at merge. `python3 tools/claimslint.py` must pass (`make hygiene` and the
    pre-commit hook run it).
- A file your lane's range did not change: take master's version (`git checkout --theirs PATH`).
- The same lines on both sides in a different order (e.g. `src/pc/functest/wraps.c`): keep master's order and **one** copy of each line.
Then `make check` and `make pc-check` on the merged tree before the merge commit. List each resolution in your report. Stop BLOCKED only
when a function your lane's own range changed conflicts with master, and name the function and the master commit.

### C4: Skip rule: sections, not files

(old: `docs/lane-rules.md` lines 40-46)

**Skip rule: sections, not files (user 2026-11-11; replaces the file-level rule in briefs).** You may edit a file that master or another open
branch also changed. After each function's commit, run `.venv/bin/python tools/branchclash.py` (it test-merges your branch with master
and every other open lane branch, touching no working tree). If it prints `branchclash: CONFLICT <file> with <branch>` for a game-code file
(`src/`, `include/`, not the functest registry), `git revert` your commit(s) for that function (never reset), skip the function and name the
file and branch in your report. Conflicts it lists as "not counted" (docs, registries, config lists) are fine: the orchestrator keeps both
sides at merge time. Put the last `branchclash:` line in your report. A brief that still says "skip a function whose file another branch
changed" means this rule.

### N1: Stale claims: when a claim row is released

(old: `docs/lane-rules.md` lines 48-63)

**Stale claims: when a claim row is released (orchestrator 2026-11-22).** For a rename into a file a `docs/claims.md` row covers:
- **Base rule (10:40):** a claim row is released when its task is `done` in Servbot, its bare task name appears as a whole word in a
  master commit subject (merge titles count), and no fix round of it (`<task>fix*`) is open. Read Servbot with `servbot ls --all --json`
  (the fields of `servbot show` for every task, so fix rounds and reviews are found; the orchestrator accepted this, m7-claimevid1fix).
  "Open" is any state but `done`. The subject must record the work's landing: a claim announcement (`[docs] Claim ...`, `[docs] claims:
  ...`) or any commit from before the task's work reached master never counts.
- **(i) Own lane (12:22):** a row of this lane's own earlier task does not block a rename on the same branch once that task is `done` in
  Servbot with no open fix round (the work is already on the branch; claims guard against other lanes). Cite the task and its state.
- **(ii) Before the queue log (12:22):** a row of a task from before Servbot's queue log (created before 2026-10-23) counts as released
  when its bare name appears in a master commit subject and the row itself says done, merged or released. Cite the subject and the row line.
- **(iii) Late release (13:05):** a rename made while another lane's claim on its file was still live is reverted, unless at the fix
  round both hold: that claim's task now meets the base rule, and the fix round's own Step 0 master merge brought the claiming lane's merge
  in with no conflict in those files. Then the rename stays (it equals reverting and reapplying after release). Cite per file: the claim
  row, the task's done state, the master merge sha and subject, and the clean Step 0 merge. A rename whose claiming task is not yet on
  master is reverted to a proposal.
- Never edit the text of historical claim rows. Never cite a preflight sha as release evidence.

### N2: Naming tasks: preflight (ruling 23, advisory evidence, --skipped)

(old: `docs/lane-rules.md` lines 65-88)

**Naming tasks: preflight (retro 2026-11-21; ruling 23 since 2026-11-22 21:15, m7-fnname9fix).** Whether a rename is allowed is
decided by **ruling 23** (`/home/chris/MML1/.team/orch/stale-claim-rule.md`, its last two paragraphs), not by a tool: the rename is
allowed when no **live** claim of another lane covers its file or section. A row is live when its task (exact id and attempt) is `queued`
or `running` now, a fix task of it (`<task>fix*`) is `queued` or `running` now, or its review said CHANGES and its work is not yet
in master; a row of a done task with no open fix round, or of a task absent from `servbot ls --all` (before 2026-10-23), is historical and does not block; only a failing Servbot read counts as live. You
apply that test through its three checks: the **task** check (each claim row's task, read from `servbot ls --all --json`), the
**review** check (any CHANGES verdict of that task and whether its work is in master) and the **section** check (`tools/branchclash.py`
clean for the section on every open lane branch, and no hunk of the rename inside a function a live row claims). Still required as well:
the function's range lint-clean at BASE, and your own claim row before the first edit. A historical row needs no release evidence: the
"Stale claims" base rule and clauses (i)-(iii) above apply only where a brief expressly requires them.
- **Advisory evidence (ruling 22).** At Tested, paste `.venv/bin/python tools/namepreflight.py BASE..<tip> --evidence --task <your
  Servbot id>` for your range (its table and last line; attach the full output as a file under `.team/` when it is too long to paste, and
  name the revision and the lane refs it was run at, each by branch and sha: `lane refs: lane3 1a2b3c4d5e, ...`). `tools/reportlint.py --brief` checks this, the lint result lines and a stated fakematch count ([E1]-[E4], advisory). By default (`--rule 23`) each row reads `historical`, `own-lane` or `LIVE`. The
  output is **advisory**: it never allows a rename on its own, and a printed `LIVE` row is evidence to weigh against the three checks,
  never an automatic deferral (the tool prints `LIVE` for any row it cannot tie to a task, e.g. a row whose task name sits only in its
  state cell). For each `LIVE` row, state the ruling-23 classification you reached and why.
- **`--rule base` (only for a brief that expressly requires clause (iii)).** `.venv/bin/python tools/namepreflight.py BASE..<tip>
  --evidence --task <your Servbot id> --rule base --late <your Step 0 merge sha> --base <the same sha>` (your BASE, the first master
  merge since the task started; a later master merge never counts; `--late` or `--base` without `--rule base`, and `--late` without
  `--base`, exit 2). Its verdicts (`released`, `own-lane`, `pre-log`, `late-release`, `LIVE`) are advisory in the same way.
- **The `--skipped` run.** Also paste `.venv/bin/python tools/namepreflight.py BASE..<tip> --skipped <your report>` (its table,
  skipped-file list and last line), which `tools/reportlint.py` checks. It lists the claim rows by the claims table alone; for each
  `UNRELEASED` row, give the ruling-23 classification from the three checks above (the `--evidence` verdict for the same row is supporting
  evidence).

### C5: Per function: a second sheet

(old: `docs/lane-rules.md` lines 90-97)

**Per function: a second sheet (split 2026-11-15, lower token use).** The function rules (the refused-forms checklist, the MATCHING
rulings, FUNCTIONAL tests, the naming pass, the time box, the lints before each commit and before the report) are in
`/home/chris/MML1/docs/lane-rules-functions.md` (38 KB), read from the main checkout like this sheet.
- Your task decompiles, matches, promotes or names functions, or you are about to edit game C (`src/` outside `src/pc/`, or `include/`):
  read that file whole first, once. Its rules bind you exactly as they did inside this sheet; a refused form is a review finding
  whether or not you read it.
  - Alongside Q31 and Q34 in that sheet, user 2026-11-20 #17 allows `PS1_SET_BYTE_PAIR` over two documented `u8` globals at adjacent symbol addresses with an even first address, using one halfword store on PS1 and two byte stores on PC.
- A route, press-file, tooling, test or docs task (`tools/`, `tests/`, `config/`, `docs/`, `src/pc/`): do not read it.

### P1: FAKEMATCH tier and edited bodies

(old: `docs/lane-rules.md` lines 99-106)

**FAKEMATCH (user 2026-11-16).** Tiers: ASM → FUNCTIONAL → FAKEMATCH → MATCHING. A FAKEMATCH is byte-identical plain C kept through a
marked style device: a FUNCTIONAL body that **already builds byte-identical** through a refused device that is only style may leave its
`#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper, with the body unchanged and `/* FAKEMATCH(<class>): <what the device is, and the date of
the ruling that refused it> */` directly above the definition. It **keeps its registered functest** (an exception to the functest rule);
no naming pass is needed. `make check` must be green (an "in place" near-match that is not byte-identical stays FUNCTIONAL).
- **Edited bodies (user 2026-11-18):** A FUNCTIONAL body may be edited before promotion when its only devices are allowed classes.
  Use `/* FAKEMATCH(<class>, edited body): <device and ruling date> */` at promotion and keep the marker and registered functest.
  The report records a linked `tools/diff.py` MATCH and a green `make check`. The unchanged-body path still compares tokens.

### P2: Post-promotion PC macro edits

(old: `docs/lane-rules.md` lines 107-107)

- **PC macro swaps (user 2026-11-19):** A post-promotion body edit may swap PC-side macros when `tools/fakematch.py --check --range` proves identical PS1-preprocessed function tokens.
- **PC initialization (user 2026-11-28 H-Q1):** A promoted FAKEMATCH or MATCHING body may gain standalone
  `PS1_RESIDUE(lvalue);` statements with every other body token preserved. Prove identity of the complete function bytes from
  the normal PS1 links of the editing commit and its actual parent. A missing proof leaves the edit refused.
- **Macro expansion swaps (DE2ACC-Q1 (a), user 2026-12-07 20:4x; m7-macroproof1):** after the promotion an expression may be
  replaced by a macro call when `tools/fakematch.py --check --range` proves identical PS1 and PC preprocessed function tokens (one
  outer parenthesis pair allowed at a call argument, initializer or assignment right side); the body's lint baseline entries stand
  ([P2], [P20]).

### P3: FAKEMATCH: allowed classes, ps1-varargs

(old: `docs/lane-rules.md` lines 108-113)

- Allowed classes (`tools/fakematch.py`): `D7` (a one-use pointer, or a pointer across calls), `countdown-row` (the countdown row
  pointer), `frame-pad` (frame-sibling pads), `reload-block` (a `do { } while (0)` reload boundary), `carry-temp`, `parked-const`,
  `F354` (the F354 early pointer), `addr-across-call` (an address across a call), `volatile` (a forcing `volatile`),
  `F1` (a one-statement `do { S; } while (0);` boundary), `D12` (F2 duplicate identical if/else arms), `ps1-varargs` and `ps1-split`
  (below). The 2026-11-18 ruling requires the corresponding marker for F1 and F2. Both forms stay out of plain MATCHING.
- `ps1-varargs` (user 2026-11-19) allows `(char *)&format + 4` for main `Debug_text_append` on PS1. The PC build uses `va_start` and `va_arg`.

### P4: FAKEMATCH: ps1-split

(old: `docs/lane-rules.md` lines 114-135)

- **`ps1-split` (user 2026-11-19 ~21:25, R1/R2).** The access-width UB forms (`cast-read`, `wide-store` with the PL_WORK +0xC word
  store, the +0x15C cast or union `f15C-union`, `incompatible-view`, `matrix-padding`, `partial-field-store`) and `unset-local` may
  go FAKEMATCH through a **named split macro**, never by hand: the macro lives in the record's header (`include/ovl/stgrec.h`, ...)
  or in `include/ps1ops.h`, is registered there in a `ps1-split macros: NAME, ...` comment, and is defined twice. Its PS1 branch
  (also PERMUTER and M2CTX) is the exact access, with the cast only there, or for an unset local leaves the store out as the
  original does; its PC branch is defined field accesses, or sets the value the FUNCTIONAL body and functest use. Its comment names
  the ruling. One macro per access shape, reused, not one per function. A registered name is a function-like macro with its own PS1 and
  PC arms: no aliases, no call of another registered macro, and arms whose full expansions differ (fix3, 2026-11-20: the checks
  refuse what they cannot prove).
  The marker is `/* FAKEMATCH(ps1-split[, <other classes>], edited body): ... */`, the functest stays registered and passes (it runs
  the PC branch). The body holds **no hand cast**: no access through a pointer cast (`*(T *)&x`, `*(T *)(p + K)`, T not
  char/void; also through a named pointer local, `*(T *)p`), no scalar pointer cast of an address (`(u32 *)&x`, a width view), no
  D14/D16/`cast-read` site and no local, record member or constant-index element read before it is set (in text order, a set is a
  plain `=` store of the whole local or member, an address taken, or an initializer macro such as `PS1_RESIDUE` on the exact lvalue;
  a compound assignment or `++`/`--` is a read; a read macro's arguments are reads; a use the scan cannot classify, such as `w[i]`,
  is a finding), and calls at least one (devicelint D17, `tools/fakematch.py --check`). A typed sub-record view
  (`(StgSub *)((u8 *)r + K)`, `(SVECTOR *)&rec->pos`) is left to the view rulings. Macros so far (`include/ps1ops.h`):
  `PS1_GET_HALF_PAIR_WORD`, `PS1_GET_BYTE_QUAD_WORD`, `PS1_OR_HALF_PAIR_WORD`, `PS1_GET_WORD_HI_S16`, `PS1_GET_WORD_HI_U16`,
  `PS1_AND_WORD_LO_U16`, `PS1_OR_WORD_VIA` (an OR into a declared word through a base the original formed earlier: PC uses the
  declared field); an unset local uses the existing `PS1_RESIDUE` (`include/ps1ptr.h`, registered there). Reuse one before
  adding one. A pad lane a word store proves becomes a named field first (stored-lane ruling). The PC build never compiles the UB; `make check` proves the
  PS1 bytes. Other allowed classes combine with it (each named in the marker).

### P5: FAKEMATCH: never a FAKEMATCH

(old: `docs/lane-rules.md` lines 136-141)

- Never a FAKEMATCH, these stay FUNCTIONAL (a ruling calls them UB): any form above written by hand (cast word stores or reads over
  narrower fields `D14`, `D16`, `cast-read`; the StgRec +0x15C union `f15C-union`; an unset local `unset-local`: only `ps1-split`
  admits them, through a split macro); and, R3 (still refused 2026-11-19), a scalar extern for an array object (`scalar-extern`), an
  array bound overrun (`bound-overrun`), an overlapping view (`overlap`), extra arguments through an unprototyped declaration
  (`unprototyped-args`), a parameter narrower than the callers pass (`narrow-param`), a call through an incompatible type
  (`incompatible-call`) and the device-unruled codegen-only tricks.

2026-12-05, user 20:4x, F066-Q1 (a) (asked in m7-fablepass13's report; allow-list entry added in m7-swfixhyg1, 2026-12-06):
`PS1_COPY_OVERLAP` (FP8-Q1, MC-Q1) is admitted also for the two child-position copies of main `Effect_scale_start`
(`src/main/effect_scale_radial.c`). `tools/fakematch.py` (`SCOPED_SPLIT`) had not yet named it, so the swfix tip cabf520d54 failed
`make hygiene` (`fakematch --check: 1 finding`). [P5]'s `overlap` stays refused by hand and everywhere else.

2026-12-05, user 20:4x, F066-Q1 (a), second part (m7-f066fm1, 2026-12-06): the eight-word matrix reset of main
`Effect_scale_start` on its `u8 *` record is registered as `PS1_SET_BYTES_MATRIX(p, w0, ..., w7)` (`include/ps1ops.h`, in its
`ps1-split macros:` list): PS1 arm the eight word stores at p, PC arm a MATRIX object's members filled from the words and written
to p in the PS1 layout (`ps1_set_bytes_matrix_`, `include/psyq/libgte.h`). The function stays FUNCTIONAL: its other byte-offset
casts are outside [P4] (question F066FM-Q1, `docs/hard/hard-m7-f066fm1.md`).

### P6: FAKEMATCH: lints

(old: `docs/lane-rules.md` lines 142-146)

- Lints: devicelint accepts in the marked function only the rules of its classes (D17 flags an excluded or unknown class), formlint
  still runs, and `tools/fakematch.py --check` checks the markers and that each FAKEMATCH function keeps its functest in both modes
  (`--check --range BASE`, and `make hygiene` without the range). The historical body comparison runs in **range mode only**.
  It checks either the FUNCTIONAL body's tokens or the body committed with the edited-body marker at promotion.
  Later changes still follow the existing naming and comment rules.

### P7: FAKEMATCH: post-promotion renames, rename-only proof

(old: `docs/lane-rules.md` lines 147-147)

  A post-promotion edit may follow a shared-header rename in the same range, including replacing a one-element array's `[0]` use with a scalar at the same offset and width. Update every use and verify unchanged PS1 bytes (user 2026-11-19 ~20:10). Rename-only proof (user 2026-11-19 21:05; m7-renamefm1fix6): the header diff must be identifier pairs only, which give the map M (one new name per old name). `tools/fakematch.py` proves that the old unit's whole PS1-preprocessed token list, with M applied to every token, is the new one, so nothing else in the unit changed (a conditional, a macro, a member, a body token). Ruling 8's pad collapse is the only other edit (`x[1]` declared, `->x[0]` used, become `y`). It refuses a new name already used in the old unit, and an old name left in the new unit or in a changed header. One spelling shared by two records must therefore be renamed in both, or split first. A refused rename goes in its own commits. Since m7-renamefm1fix7 it also refuses a function body that is not exactly M applied to the old body (an edit PS1 erases in a macro argument counts). Since m7-renamefm1fix8 it proves **struct or union member renames only**: every changed header identifier must be a member declarator in a record body (or in a `#define`'s replacement text, never the macro's name, a parameter or a conditional), and every place of each old and new name in the preprocessed units must be a member declarator or a `.x`/`->x` access. An extern, typedef, macro, function, enum constant, tag or parenthesized declarator (`int (x);`, `int (*x)(int);`) is refused. In the marked body each renamed name must be a `.x`/`->x` access, as many times in the source as in the PS1-preprocessed body, so a member name a macro produces or takes as an argument is refused. A `[sym]` commit gets no other path: the default-name exception never covers a spelling that is a member, tag or typedef name anywhere in the expanded unit, even when it is also an ordinary name elsewhere. Since m7-checkhard2 every unit check runs under the PS1 build's preprocessor and the PC build's (a macro arm only one of them sees counts); each renamed pair must be a member declarator in both units in at least one of them (a changed macro text no unit expands into a member, such as an unused `#define`, is refused); every renamed token of the expanded body must come from its own source access (a macro the body expands whose text holds the name is refused, and a macro argument holding it must be used exactly once, as is); and the `[sym]` exception checks the new spelling in the new unit too (a macro that turns the renamed local into a member access).

### P8: FAKEMATCH: progress count

(old: `docs/lane-rules.md` lines 148-148)

  `make progress` counts the tier apart and credits it in the %.

### P9: Stored pad lanes

(old: `docs/lane-rules.md` lines 150-150)

**Stored pad lanes (user 2026-11-19).** A declared pad byte or halfword in a game record is a named field where a word clear or store proves its lane. Keep padding for lanes the store does not touch.

### P10: Unwritten pad

(old: `docs/lane-rules.md` lines 152-156)

**Unwritten pad (user 2026-11-16).** Allowed narrowly in MATCHING C: a local aggregate passed by address to a callee that copies it as
a block, with one member never written, **only when no code ever reads that member's value** (the callee copies it, and nothing reads
the copy's slot, in C or in the asm still `INCLUDE_ASM`). A comment at the site names the callee, the copy, and why the slot is never
read. It is not the refused unset-local read: that refusal stands for any value that is used. First cases: st05 `func_80121770`,
st08 `func_8010A418` (`probe[3]`; `func_8004920C` copies the 8 bytes to scratchpad 0xC0, and nothing reads 0xC6..0xC7 back).

### C6: Before the report (non-function tasks)

(old: `docs/lane-rules.md` lines 158-160)

**Before the report (a task the function sheet does not cover).** `git diff --check BASE HEAD`, `make check`, `make pc-check` and
`make hygiene`, plus what your brief's `Checks:` line names; each result goes in the report. A task under the function sheet runs that
sheet's longer "Before the report" list instead (it contains these four).

### C7: The merge's tests

(old: `docs/lane-rules.md` lines 161-162)

- **The merge's tests (m7-harden8 r1, t303):** when your range touches `config/` or `tests/`, run `make mergetests-range BASE=<your BASE>`
  before STATUS (the pytest selection `mergetip.sh` makes at the merge; the lane farm test does not run it) and put its last line in the report.

### C7a: The passed steps of a tip gate red only by an accepted step

(new 2026-12-24, m7-gatesteps20a; no old wording)

Measured 2026-12-23: 33 tip gates in one day were red only by a step the standing rulings accept (a branchclash with another open
lane, a claimslint finding the orchestrator acknowledged), and the tools did not know the rulings: the retained records of the
passed steps failed closed on the failed job ([U1]), [H8] stayed open, and coders ran `make check` and `make mergetests-range`
again, a full build each (seen: MJS 261224-024415-ad1551, 9/10, claimslint; 261224-005347-2b4a33, 10/11, branchclash). Now
`tools/checksummary.py` (`gate_red_steps`) proves the job from its own command and log and names the red steps in each passed
step's record (`# gate red steps:`), and `tools/reportlint.py` counts such a record for the tip when the report quotes the ruling
for each red step as `Gate ruling: MJS JOB step STEP: orchestrator YYYY-MM-DD HH:MM, "the words of the ruling"`.
The accepted steps are a fixed list (`tools/gateresult.py` `ACCEPTED_RED`). Details: `docs/commands/reports.md`, the [C7a] row.

### C8: List-scoped retries

(old: `docs/lane-rules.md` lines 163-166)

- **List-scoped retries (including function-sheet tasks):** the brief writer puts a `## Retry pool` section before the section that
  names the checks. List one `- unit:function` entry per eligible function, one `Allowed exclusions:` line and `Retry evidence: required`.
  Record the result and evidence for each row in the report's `Retry dispositions` table. Give counts and expected bytes per disposition,
  including pending and excluded rows. The final `reportlint.py --brief` run reconciles the rows and subtotals. See [Commands](commands.md).

### R1: Release entry or press file: routelint, chain table

(old: `docs/lane-rules.md` lines 167-173)

- **A range that adds or changes a release entry or a press file:** `.venv/bin/python tools/routelint.py --range BASE HEAD --report REPORT` until it
  prints no finding (`--fix` writes the `# Inherited forges:` header lines; the end check and the frames bound are yours to fix).
  The release-chain table in `docs/playthrough/README.md` is generated: after a change to a chain link, run
  `.venv/bin/python tools/pc/chain_table.py --write`. It never resolves a merge conflict: with any conflict delimiter in the README it
  exits 2 (`--check` 1) and changes nothing. Resolve the README by taking either side whole for the block (`git checkout --ours --
  docs/playthrough/README.md` or `--theirs`), put the other side's prose back by hand, then rerun `--write`. Owners of open and
  unknown joins are in `config/release_chain_table.yaml`.

### C9: Merge task: mergepreflight, statecmp

(old: `docs/lane-rules.md` lines 174-176)

- **A merge task (or any task whose report states a state comparison):** run `.venv/bin/python tools/mergepreflight.py REPORT --brief BRIEF`
  (0 findings, or each finding accounted for in the report) and quote `tools/statecmp.py` output for every state-identity, field-count
  or checkpoint figure instead of counting by hand ([Commands](commands.md)).

### C10: Evidence per mandatory brief item

(old: `docs/lane-rules.md` lines 177-179)

- **Every report (function-sheet tasks too): one line of evidence per mandatory brief item** (a figure, a commit or a check line), and
  measured tries (a form written and measured) listed apart from triage and skips; a part a rule conflict blocks stays uncommitted and
  is asked in the summary ("Rule conflicts stop that part" below).

### C11: Check results through checksummary

(old: `docs/lane-rules.md` lines 180-189)

- **Check results: paste checksummary's lines; do not retype results (retro 2026-11-24 #2, m7-retrotool2 r1).** Run each required
  check through `.venv/bin/python tools/checksummary.py run --task <your Servbot id> --check NAME [--label base|tip] -- COMMAND`
  (it retains the output as `.team/<task>-<check>[-<label>].txt` with the command, exit status, revision, range and lane refs of
  that run), then paste `tools/checksummary.py summary --task <id> --brief BRIEF` into the report's checks, one line per check, as
  printed. A `MISSING` line stays until the check is run (or says why it was not). Lane refs, counts and exit statuses come from
  those lines, never from memory or another run; `tools/reportlint.py` [K1]-[K3] compares what a line states with the output it
  names ([Commands](commands.md)). A failed required run (non-zero exit, or `failed closed`: a memory cap that could not be set)
  is stated as failed, never as a pass, and a PASS in the report or in a doc line you commit needs the tip's passing run
  ([K4], [U1]); a commit order you state is checked against `git log` ([U2]); a required farm check needs a farm run of the
  final tip or its tree ([F1]). Lines it prints as `unchecked` are not passes: check them yourself (m7-retrotool4 r1).

### C12: reportlint last

(old: `docs/lane-rules.md` lines 190-197)

- **Every report, last:** `.venv/bin/python tools/reportlint.py REPORT --brief BRIEF`. It checks what reviews kept sending back: the
  `Tested:` sha is your HEAD, each cited release-check `results.json` records that revision and no uncommitted files (so commit first,
  then run the release check), every check the brief names has a line, and `STATUS: DONE` does not stand over a summary that hides
  an item not done. An item still open after the full time box (a fight lost, a route not reached) stays `STATUS: DONE`, with the
  item named as not done in the summary, its best result and its lever; `STATUS: BLOCKED` only when the task cannot go on at all
  (a BLOCKED report fails the task and no review is dispatched). Settle each line it prints, or say in the report why it is wrong.
  Its own line goes in the checks before you run it, above `Tested:` and the STATUS line: `- reportlint: 0 findings (run last)`
  (replace it with the real findings if the run prints any, then run it once more).

2026-12-08 (m7-slmjs1, SESSLOG-Q1): the last step's lint runs in the pane, `tools/reportlint.py REPORT --brief BRIEF
--pre-review && servbot done ...`, instead of `tools/mjs/reportlint_job.py ... --pre-review --wait` (m7-slpre1's form).

### C13: Task scratch

(old: `docs/lane-rules.md` lines 199-199)

Put task scratch in `~/.cache/mml-tmp/<task>` (home disk), never bare `/tmp` and never the session scratchpad (it sits on the `/tmp` tmpfs, whose inode cap fills; user 2026-11-18). Big pytest, capture or trace runs point `--basetemp` / `TMPDIR` there too. Delete all of it when the task is done, and say so in the report.

### C14: Keep your context small; batch lookups

(old: `docs/lane-rules.md` lines 201-208)

**Keep your context small.** Every turn re-reads the whole session, so a big context costs on every step after it.
- Pipe build and tool output through `| tail -n 20` or `| grep`. Never page through logs.
- Read files by line range (`sed -n A,Bp`, `Read` with offset and limit), not whole.
- **Batch your lookups** (2026-11-15 usage review: one lane session opened with about 60 single greps, each re-reading 100-145k of
  context to fetch a few hundred tokens). Every tool call re-reads your whole context, so the cost of a lookup is the call, not its
  output. Before you search, list every question you have, then answer them in **one** command: several `grep -n PATTERN FILE | head -5`
  joined by `echo ---`, or one short script that prints only the answers. Three or more questions per lookup call is the aim; a
  single-question call is for a real follow-up only.

### C15: A hunt goes to a helper

(old: `docs/lane-rules.md` lines 209-211)

- **A hunt goes to a helper.** When finding where something lives would take more than about five searches (which file holds a table,
  where a flag is set, what a record's format is), hand it over. A Claude lane starts an `Explore` subagent with the question and
  "answer with file:line only"; a Codex lane writes one script that does the whole hunt. Only the answer enters your context.

### C16: Write down what you found

(old: `docs/lane-rules.md` lines 212-214)

- **Write down what you found.** A lasting answer (a format, an address, where a table lives) goes into the doc that owns it
  (`docs/key-facts.md`, the stage's playthrough doc, `docs/formats/`) in the same task, so the next task greps the doc instead of
  hunting again.

### R2: Route searches use routesearch.py

(old: `docs/lane-rules.md` lines 215-221)

- **Route searches use `tools/pc/routesearch.py`, not a new script** (2026-11-15: the lanes held about 190 one-off sweep, climb, beam,
  score and cut scripts under `build/pc`, each written and debugged in a session's context). A sweep of leg parameters, the
  branch-before-each-hit climb, a beam over slices, ranking finished runs, listing a run's hits and cutting a press file are its
  subcommands; your part is one `SPEC.json` (the route or your own decider as the `cmd` runner, and the `score` expression). It prints
  one line per round and the best rows only; read `OUT/summary.tsv` with `head`, never whole. Its manual is its docstring
  (`sed -n 1,50p tools/pc/routesearch.py`). A search it cannot express: say which in your report, so the tool grows instead of the
  scratch pile.

### P11: Big functions

(old: `docs/lane-rules.md` lines 222-225)

- **Big functions** (user 2026-10-29): never print a whole asm file, a whole function or a whole `tools/decompile.py` or
  `tools/diff.py` output. Find the lines with `grep -n`, then read at most 120 lines at a time, one block after another. Keep notes on
  what each block does in a file under `~/.cache/mml-tmp/<task>` instead of keeping the listing in context. A raised autocompact limit does not help: a whole
  big function refills any limit (mainbig2 stalled this way on 2026-10-29).

### C17: Earlier reports

(old: `docs/lane-rules.md` lines 226-226)

- Read earlier reports only where your brief says, and only their summary and the part it names.

### C18: Waiting on a long job

(old: `docs/lane-rules.md` lines 227-227)

- To wait on a long job, use `run_in_background` and let it wake you. Never `until ! pgrep -f NAME`, since it matches itself.

### C19: Stop only your own processes

(old: `docs/lane-rules.md` lines 228-230)

- **Stop only your own processes** (2026-11-17: a lane's `pkill -f "[r]elease_check.py"` killed another lane's release check): kill by a
  pid you recorded when you started the run, or by a pattern that includes your own worktree path; run `pgrep -af PATTERN` first and
  check each pid's cwd (`readlink /proc/PID/cwd`). Never `pkill`/`killall` a bare tool name.

### C20: Farm first; local window

(old: `docs/lane-rules.md` lines 231-239)

- **Farm first** (user 2026-11-01: local function-test suites slow the host). Never run `make pc-test-quick`, a full `make pc-test`,
  `make pc-san-test` or `tools/pc/functest_par.py` in the pane, nor `tools/ci_remote.sh`. Iterate with `build/pc/pc_functest --only NAME`,
  one function at a time, only your range's functions. A wider check mid-task is `make pc-test-farm 2>&1 | tail -n 3` with
  `run_in_background` (the suite runs on the farm; slow is fine). The full verdict comes from the orchestrator's lane-tip farm test.
  **Local window** (user 2026-11-01, host local time): every day 23:00–24:00, Mon–Fri 00:00–06:00, Sat–Sun 00:00–07:00. Outside it,
  never run a suite locally, even with the farm down: wait and retry the farm. Inside it, you may run `make pc-test-quick` once, and
  only when the farm can't give a verdict (a `functest_farm:` error and no `pc-functest FARM:` line) or its wait is over 2 hours; say
  so in the report. `tools/local_window.py` checks the window (exit 0 inside, 1 outside); the `-farm` targets apply the rule themselves
  (`functest_farm.py --local-in-window`: a `pc-functest LOCAL:` line naming its reason).

- 2026-12-01 (user): local fallback may run at any hour; farm first and no suites in the pane remain; queued-wait fallback drops to 30 min (orchestrator).

### C21: Never target a farm host

(old: `docs/lane-rules.md` lines 241-241)

- Never target a farm host. The farm places jobs.

### C22: Rule conflicts stop that part

(old: `docs/lane-rules.md` lines 243-246)

**Rule conflicts stop that part (user 2026-11-17, speedup item 5).** When a brief rule or a user ruling cannot be met (two rules contradict,
or the work can be done only by breaking one), do not commit that part: leave it out, keep going with the rest, and ask it as a question in
the report's summary (which rule, what blocks it, the choices you see). `STATUS:` stays honest: the part is named as not done, never committed
"for now" against the rule.

### R3: Route rules: state identity

(old: `docs/lane-rules.md` lines 248-253)

**Route rules: state identity (user 2026-11-17).** A re-rooted card's state line may differ from the card it replaces in **life, the save pass
and `rand_calls`** (a per-process counter of `psyq_rand` calls, never saved: `src/pc/psyq/libkernel.c`; each leg is a new process), provided
every child leg replays identically (the release check green at the tested tip). Every other field (place, Zenny, items, weapon, flags,
chapter, ...) must match; a difference there is restored or asked about, never accepted in the report.
The live stage-piece wear `pieces` may differ too (user 2026-11-19), when the saved piece bytes match and every child card replays:
`tools/statecmp.py state ... --cards OLD.mcd NEW.mcd --children RESULTS.json --card ID` checks both and allows it only then.

### C23: Finishing a task: one farm test per lane tip

(old: `docs/lane-rules.md` lines 255-261)

**Finishing a task: one farm test per lane tip (user 2026-11-10).** A task no longer runs its own farm test and no longer parks on one.
Your lane's branch stacks its tasks, so the orchestrator runs one farm test (`pc-check,pc-test-farm`) on the lane's tip, which covers
every task under it, while the reviews run. When every commit is in and the checks above have results:
1. Write the report with every check result and a line `Tested: <full sha of HEAD> (make check, make pc-check; farm test: lane tip, orchestrator)`.
2. The claims row carries no farm figures: write `farm test: lane tip (orchestrator)` where the figures went.
3. End the report with `STATUS: DONE`, run `servbot done ID --report PATH`, reply one line in the pane and stop. The review starts at once.
   If the lane-tip farm test fails, the orchestrator queues a fix task on your lane with the failing lines.

### C24: Exception: a task that runs its own farm test

(old: `docs/lane-rules.md` lines 262-265)

- Exception: a brief that says "this task runs its own farm test" (tooling that changes how farm tests run) keeps the old steps: write
  the report without `STATUS:`, `servbot job launch --kind command --type farmtest --arg rev=$(git rev-parse HEAD) --arg
  steps=pc-check,pc-test-farm --task ID`, `servbot park ID --job jN`, and on RESUMED add the summary lines and `STATUS: DONE`. Codex lanes
  run that `servbot job launch` outside the sandbox (inside it `~/.cache` is read-only and the job dies at once).

### C25: Tested line citing a farm run

(old: `docs/lane-rules.md` lines 266-267)

- A `Tested:` line that cites a farm run quotes its farm line (`pc-functest FARM: PASS (...)`, whole: it carries the group ids and the
  tested `rev`, m7-farmid1), so a review needs no separate "farm group id".

### C26: servbot job add --kind farm: run folder

(old: `docs/lane-rules.md` lines 268-269)

- When recording an existing farm job with `servbot job add --kind farm`, use the exact run folder printed by the submit as the job's cwd. `servbot watch` reads
  `farm ls --json` in that folder. Stagecover2's j1396 recorded the parent folder and stayed parked for an hour after the farm job failed.

### C27: Task RESUMED from an old farm test

(old: `docs/lane-rules.md` lines 270-270)

- A task RESUMED from a farm test it started before this rule follows the resume note at the end of its brief.

### C28: Waiting on your own pc-san-test-farm

(old: `docs/lane-rules.md` lines 271-275)

- **Waiting on your own `make pc-san-test-farm` (or any local command that submits farm jobs):** park on the local command, never on its
  farm group. `functest_farm.py` removes its run folder at the end and reruns timeouts in new groups, so a farm-kind job on its group
  never closes (censusready1's j1514 and partstore1's j1522 stayed parked for 2 h after PASS, 2026-11-19). Recipe:
  `( nice make pc-san-test-farm > LOG 2>&1; echo $? > EXIT ) < /dev/null &` then
  `servbot job add --kind local --pid $! --exit-file EXIT --out-file LOG --task ID` and `servbot park ID --job jN`.

### C29: The report

(old: `docs/lane-rules.md` lines 277-279)

**The report.** Start it with a summary of at most 5 lines: what landed, what did not, any questions for the orchestrator. Then the details:
commits, figures, check results. End with `STATUS: DONE` or `STATUS: BLOCKED` (the reason on the line above), then reply one line in the pane.
Found more work? Say so in the report. The orchestrator queues it.

### C30: Hard logs in docs/hard/

(master, m7-hardmove1 r1; added to the split sheet at the m7-r4ref1fix r1 Step 0 merge)

**Hard logs:** write task logs as `docs/hard/hard-m7-<task>.md`; `docs/hard.md` and non-m7 logs stay in place. Hygiene rejects `docs/hard-m7-*.md` at the old location; fix with `git mv docs/hard-m7-NAME.md docs/hard/`.

### H1: Function-sheet header

(old: `docs/lane-rules-functions.md` lines 3-8)

Split out of `docs/lane-rules.md`, "Coder rules", on 2026-11-15 (lower token use: route, tooling, test and docs tasks never needed these
38 KB, and every turn of a session re-reads what it has loaded). Nothing below changed in the split. `CLAUDE.md` and the Coder rules
still apply.
- **Coders:** read this file whole, once, before your first edit to game C (`src/` outside `src/pc/`, or `include/`), or at the start
  when your brief says the task decompiles, matches, promotes or names functions.
- **Reviewers:** a range that promotes or changes game functions is judged by the rulings here: read it first. Other ranges skip it.

### P12: Per function: tiers

(old: `docs/lane-rules-functions.md` lines 10-11)

**Per function** (the loop in `CLAUDE.md`). Tiers: ASM → FUNCTIONAL (`#ifdef NON_MATCHING`, PC build only, with an equivalence test) → FAKEMATCH
(byte-identical C through a marked style device: `docs/lane-rules.md`, "Coder rules", user 2026-11-16) → MATCHING (plain C).

### P13: Refused forms checklist

(old: `docs/lane-rules-functions.md` lines 12-21)

- **Refused forms checklist (read this first; GPT Sol lanes and swarm workers especially).** Reviews keep finding these in
  promotions. Each one makes the function FUNCTIONAL, however well it matches (full rulings below):
  - a one-use pointer (typed or raw) that only survives a call, or a sub-record view whose layout is not honest (D7, 10-26 and 11-02);
  - a frame-gap local, unless one named sibling function's frame covers the gap. Not a union of several siblings, and not a function
    picked only for its frame (11-02, 11-03);
  - a global's address held across a call for one read-modify-write, or an address taken early only for a saved register (11-02, 11-03);
  - an integer round trip through `PS1_A`/`PS1_P` to flip operand order (that is not C1), a negated index, a dummy read with no reason,
    a constant parked in a local, a narrow copy, or a carry temp across a store (11-01, 11-02);
  - `do {} while (0)` or another empty block used as a reload boundary, unused pad locals, `volatile` for the scheduler (11-03);
  - a scalar extern for an array object, an index past an inner array bound, a never-assigned local read (UB; 10-28, 11-01).

### P14: Lint evidence before review

(old: `docs/lane-rules-functions.md` lines 22-24)

  - **Lint evidence before review:** a MATCHING promotion's report pastes the `devicelint --range BASE HEAD` and `formlint --range BASE`
    output lines for each promoted function (or "no findings"). The orchestrator re-runs both before queuing the review, and a finding
    left open sends the task back. Reviews always go to a model from another provider than the coder's (user 2026-11-03).

### M1: MATCHING means plain C: scheduling devices

(old: `docs/lane-rules-functions.md` lines 25-29)

- **MATCHING means plain C.** The rulings (`docs/compiler.md` section 7; the user rules any new case):
  - Not MATCHING: scheduling devices. That means operations that cancel (`x++; x--;`), an empty `do {} while (0)`, unused pad locals, a constant
    parked in a local, a statement order nothing in the logic explains, an address taken early only to get a saved register, an overlapping or
    fake record view used only for its address, `volatile` only to steer the scheduler, and a local only to shape the stack frame. A read of a
    never-assigned local is UB, so it is FUNCTIONAL.

### M2: Deleting a device comment

(old: `docs/lane-rules-functions.md` lines 30-31)

  - Deleting or rewording a comment that names a device does not remove the device (`devicelint` D10 only sees the comment). A FUNCTIONAL
    function goes back to MATCHING only when its code changed to a device-free form (repromote1/2 reviews, 2026-10-26).

### M3: Allowed basics (unused read, externs, reused dead variable, narrow counter, shared frame slot)

(old: `docs/lane-rules-functions.md` lines 32-35)

  - Allowed: a defined but unused memory read, with its reason in a comment; unsized `[]` externs, and externs with their real type; a dead
    variable reused as a loop counter (NEEDED comment); a narrow counter when the asm shows the width (sign-extension pairs), with that evidence
    in the comment; an unused frame slot that sibling functions' frames share (a dead local in the original source), with the siblings named in
    the comment (a pad local only one function has is still a device).

### M4: Typed sub-record pointer, 2+ field accesses (10-26)

(old: `docs/lane-rules-functions.md` lines 36-38)

  - A named, typed pointer to a sub-record used for two or more field accesses (`StgSub *sub = &obj->sub; ... call(); sub->x = ...`), also
    across a call (user 2026-10-26, D7 study). A raw `(u8 *)obj + K` pointer must first become a typed sub-record; a pointer used once, only
    to survive a call, is still the D7 device.

### M5: F354 early pointer (11-03)

(old: `docs/lane-rules-functions.md` lines 39-41)

  - Not allowed: a global table's entry taken into a pointer local before an unrelated store and dereferenced once after it
    (`extra = &D_x[D_y[0]]; *(u32 *)SCRATCHPAD(0x48) = off; ... = *extra;`, the F354 early pointer, refused 2026-11-03; st0a and st17
    `Stg_entry_setup` are FUNCTIONAL). devicelint D13 flags it.

### M6: Scalar extern for an array (10-28)

(old: `docs/lane-rules-functions.md` lines 42-43)

  - Not allowed: a scalar extern for an array object indexed by its address (`extern s32 D_x; ... (&D_x)[i]`) is UB, so the function stays
    FUNCTIONAL if only that form matches (user 2026-10-28, `Pool_flush_pending_frees`).

### M7: User 2026-11-01, stagesingle1/4 r1

(old: `docs/lane-rules-functions.md` lines 44-54)

  - User 2026-11-01 (stagesingle1/4 r1 questions):
    - Allowed: any order of independent stores to distinct fields with no read or call between them. The order alone is never a device
      (it reverses the m7-farmhits20 ruling on `func_8012AD08`); the "statement order" device above covers orders that move reads or calls.
    - Allowed: a call with fewer arguments than the callee's parameters through an empty-paren (unprototyped) declaration, only when the
      callee provably never reads the missing parameters (name them in the comment; st0e `func_80102104` calling `func_801021D4`).
    - Allowed: a scaled table value `table[i] * K >> S` with a constant amplitude (st1a `func_8011BA74`, `func_80119B18`).
    - Allowed: `PS1_SLLV(x, n)` (`include/ps1ops.h`) for a shift whose count comes from data: `x << n` on the PS1, `x << (n & 31)` on the PC.
    - Not allowed: an index past an inner array bound (`[][7]` overrun, UB); unused frame locals with no known source (`func_80122268`);
      a helper that only exists to shape codegen (`Stg_flags_clear`).
    - Retyping a shared field (for example `PL_WORK.f00` / `StgRec.f00` to `s8`) is struct work: its own commit, kept only if `make check`
      stays green with no other function changed.

### M8: User 2026-11-01, stagesingle1 r2

(old: `docs/lane-rules-functions.md` lines 55-58)

  - User 2026-11-01 (stagesingle1 r2 questions):
    - Allowed: an array-walking pointer cursor (`p = arr; ... p++`) over a typed array, when the asm walks it that way (D7 ruling;
      st08 `func_80105D54`, `func_8010BECC`).
    - Per-function `-fno-schedule-insns` for st05 `func_80125F34` is approved measure-first: keep it only if it gains (D1 amendment).

### M9: User 2026-11-01, stagesingle4 r3

(old: `docs/lane-rules-functions.md` lines 59-63)

  - User 2026-11-01 (stagesingle4 r3 questions):
    - Allowed: `PS1_SRAV(x, n)` (`include/ps1ops.h`), the right-shift twin of `PS1_SLLV`: `x >> n` on the PS1, `x >> (n & 31)` on the PC
      (st0e `func_8010E8A0`).
    - Allowed: a `goto` retry loop in place of a structured loop when the structured form shapes codegen differently (st1a `func_8011CB80`);
      valid C, no UB. A short comment says why the loop is a `goto`.

### M10: User 2026-11-01, stagesingle2 r3 (named constant local)

(old: `docs/lane-rules-functions.md` lines 64-69)

  - User 2026-11-01 (stagesingle2 r3 question):
    - Allowed, with limits: a named constant local (`s32 step = 0x40;`) when the asm keeps that constant in its own register ahead of
      the loop. The local has a real name, is set once at its declaration, is never reassigned, and stands where the asm uses that
      register. Declare it `const` (devicelint D4 accepts that); if `const` breaks the match, a short comment says what the
      constant means. Any other parked constant stays a device. Raised for st0b `func_80105118`, `func_801045F8`, st0a `func_8010BECC`,
      `func_80111680`.

### M11: User 2026-11-01, stagesingle2 r1/r2 (frame gaps, prototypes)

(old: `docs/lane-rules-functions.md` lines 70-76)

  - User 2026-11-01 (stagesingle2 r1/r2 questions; the orchestrator's recommendations, user-approved):
    - Frame gaps: no known per-function compiler setting adds unused frame space, so an unused frame area stays under the rule above. It is
      allowed only as a slot that sibling functions' frames share at the same offsets (siblings named in the comment); a gap only one
      function has stays FUNCTIONAL. Raised for st12 `func_801019EC` (0x10 unused at sp+0x10..0x1F) and st0b `func_80112D10` (0x28 against 0x18).
    - Prototypes follow the callers' asm: when every caller passes an argument the same way (`lbu` with no sign extension) and the callee
      matches either way, the shared prototype takes that type. `func_8005D844`'s third parameter is now `u8` in main and in both
      callers' declarations (st0b `func_80116728`, st17 `func_80115C24`). Overlays keep the shared prototype, never a private one.

### M12: User 2026-11-02, stagesingle1 r4

(old: `docs/lane-rules-functions.md` lines 77-84)

  - User 2026-11-02 (stagesingle1 r4 questions; the orchestrator's recommendations, user-approved):
    - Allowed: a named typed pointer (sub-record or whole record) used for one field access plus one pass as an argument to a callee whose
      parameter has that type: two honest uses. A cast at the pass means the types disagree, so it is not covered: retype the callee's
      parameter (prototypes follow the callers) or keep the old form. Raised for st08 `func_80105D54` (`StgSubHit`), st05 `func_80101420`.
    - Allowed: reordering statements that read fields (field order), when no moved statement reads a field another moved statement writes
      and no call or volatile access lies between them, so the order cannot be observed. Raised for st05 `func_8011B0B4` case 5.
    - Unchanged (orchestrator, existing rule): a pointer used once, only to survive a call, stays the D7 device (st03 `func_8010AA28`,
      `func_8010AB8C`).

### M13: User 2026-11-02, leftover1 r1

(old: `docs/lane-rules-functions.md` lines 85-88)

  - User 2026-11-02 (leftover1 r1 questions): a typed pointer that reads one field twice is one use, not two: the 2+ field-accesses rule
    counts distinct fields (or one field plus one typed pass); shl_0d `func_800D8988` stays FUNCTIONAL. Logo `func_80011940`: a per-function
    compiler setting (no gcse / `-fno-cse-follow-jumps` or similar) may be measured; keep it only on an exact MATCH with `make check` green
    and no other logo function changed (D1 amendment, measure first).

### M14: User 2026-11-02, mainrule1 r1

(old: `docs/lane-rules-functions.md` lines 89-98)

  - User 2026-11-02 (mainrule1 r1 questions; the orchestrator's recommendations, user-approved):
    - Allowed: reusing a local for a second value when the first value is fully used before the reassignment (no read of the old value
      after it). The local gets a neutral honest name. Raised for main `func_8002CB18` (+6, then +8).
    - Allowed, under the named-constant-local limits above: a one-use pointer local set once at the top from a global when the asm holds
      that address in its own register from there, with no call between the set and the use; a real name, never reassigned. A pointer that
      survives a call stays the D7 device. Raised for main `func_800664BC` (`Stage_request`, used at `[0x15]`).
    - Frame gaps: a sibling counts by its original asm, whatever its tier; the slot must sit at the same offsets in the sibling's asm frame,
      and the comment names the sibling. Raised for main `func_8002786C` (sibling `Contact_carry_position`, FUNCTIONAL).
    - Refused: copying a record through a pair of locals (two loads into two locals, then two stores) only to steer registers; main
      `func_8002DD1C` stays FUNCTIONAL (devsweep2 local-pair copy).

### M15: User 2026-11-02, stagerule1 r1

(old: `docs/lane-rules-functions.md` lines 99-107)

  - User 2026-11-02 (stagerule1 r1 questions; the orchestrator's recommendations, user-approved):
    - Allowed: the same statements written in each arm of an if/else (each arm complete, constants per arm, for example
      `fAC = 9; anim(9);` / `fAC = 0xB; anim(0xB);`, or the same reset store in both arms) instead of one shared copy after the branch:
      plain C with the same behaviour. Raised for st14 `func_8010AF40` (sibling st09 `func_8010CDEC`).
    - Refused: a temp that carries one read across an unrelated store only to put the load first (`last = tbl[i]; b[8]++; b[0x15] = last;`).
      It is the statement-order device; st03 `func_80113DB8` stays FUNCTIONAL and its sibling st13 `func_8011465C` is demoted.
    - Unchanged (orchestrator, existing rules): independent field-read reorder covers st0b F855 (f20/f34); an if / else-if on `StgSubTail`
      f1A is plain C (F62); the scalar extern for `D_80098844` stays refused, so st09 `func_801088B0` is demoted (10-28 rule); a sibling
      that reads one field twice through a pointer is one use, so st13 `func_8010405C` is demoted (F534).

### M16: User 2026-11-02, stagesingle1 r6 and lane3

(old: `docs/lane-rules-functions.md` lines 108-113)

  - User 2026-11-02 (stagesingle1 r6 and lane3 questions; the orchestrator's recommendations, user-approved):
    - Refused: passing an argument to a function that takes none through an unprototyped declaration (`void Stg_run_queued_obj_handlers();` called
      as `Stg_run_queued_obj_handlers(0)`), even when the asm sets a0 before the call. It is undefined behaviour and hides the real prototype;
      stagesingle1 row 43 stays FUNCTIONAL (or keeps its earlier closest form).
    - Refused: recomputing a loop-invariant value inside the loop body (`roff = rec * 12` on every pass) to steer the allocation, even when
      the asm recomputes it. It is a steering device; main `Stage_idx_break_cell_step` stays FUNCTIONAL.

### M17: User 2026-11-02, stagebig1 r1

(old: `docs/lane-rules-functions.md` lines 114-121)

  - User 2026-11-02 (stagebig1 r1 questions; the orchestrator's recommendations, user-approved):
    - Allowed: the named const local of the 11-01 rule without a loop. The asm keeps the value in its own register across a later test,
      set once, never reassigned, declared `const`, real name (st05 `func_80115430` / `func_801157E4` `no_link`; still FUNCTIONAL).
    - Refused: a one-use pointer local into a record (`obj + 0x2C`) set in the prologue and read once after a call, where no honest
      sub-record type exists. A pointer that survives a call stays the D7 device; st0e `func_8010A2A4` (st13 `func_80105F14`, st14
      `func_801023E4`) stays FUNCTIONAL.
    - Unchanged (orchestrator, existing rules): the `old_dir` temp carried across the `route->direction` store stays refused (11-02
      carry-temp rule).

### M18: User 2026-11-02, singlerule1 r1

(old: `docs/lane-rules-functions.md` lines 122-125)

  - User 2026-11-02 (singlerule1 r1 question; the orchestrator's recommendation, user-approved):
    - Refused: justifying a frame gap with the union of several siblings' slots. One sibling must cover the whole gap at the same offsets;
      st1a `func_80122268` (40 B gap, covered only by `func_80122448` sp+0x10..0x27 and `func_801226E4` sp+0x18..0x37 together) stays
      FUNCTIONAL.

### M19: User 2026-11-03, lastasm1 r1

(old: `docs/lane-rules-functions.md` lines 126-131)

  - User 2026-11-03 (lastasm1 r1 questions; the orchestrator's recommendations, user-approved):
    - Refused: a `do { } while (0)` block boundary placed only to force a reload (the f1C/f24 reloads in st05 `func_80121314`). It is a
      device; the 396 B family (st05 `func_80121314`, st06 `func_8011CA58`, st08 `func_80109FBC`) stays FUNCTIONAL.
    - Allowed, measure first: a per-function compiler setting (gate D1) for st05 `func_8012114C` (a0 vs v1 register choice; 456 B family
      with st06 `func_8011C890`, st08 `func_80109DF4`). Keep it only if the function then matches and nothing else changes; report the
      figures.

### M20: User 2026-11-03, retry2a r1 and F354

(old: `docs/lane-rules-functions.md` lines 132-137)

  - User 2026-11-03 (retry2a r1 and F354 questions; the orchestrator's recommendations, user-approved):
    - Allowed: a named non-const mask local set once (`s32 lock_clear = ~2;`, with a comment) when the asm holds the value in its own
      register and reuses it for several masked stores; the `const` form folds to `andi` and does not match. st08 `func_801082F0` may
      go MATCHING; st1a `func_8010693C` / `func_80105DD8` may follow. st16 `func_80100A7C` still needs D7 and stays FUNCTIONAL.
    - Refused: the F354 early pointer (`u32 *extra = &table[D_800C1B61[0]];` taken before the 0x48 store, read at the 0x50 store). It
      is the early-address device; st17 / st1d `Stg_entry_setup` go FUNCTIONAL like st0a / st11, and devicelint learns the pattern.

### M21: User 2026-11-03, retry9a (load before an opaque call)

(old: `docs/lane-rules-functions.md` lines 138-142)

  - User 2026-11-03 (retry9a question; the orchestrator's recommendation, user-approved):
    - Allowed: a plain memory load the asm makes before an opaque call stays before it in C (`source_address = record->f24;` before
      `func_80031618()`), even when the value is used once after the call: no compiler moves a load across an opaque call, so the order
      is the asm's own. Loads only: early address arithmetic held across a call stays the D7 / F354 device. st1a `func_80103CB8` goes
      MATCHING.

### M22: User 2026-11-03, retry10b (two pointer locals)

(old: `docs/lane-rules-functions.md` lines 143-147)

  - User 2026-11-03 (retry10b question; the orchestrator's recommendation, user-approved):
    - Allowed: two pointer locals into one record when each names a real sub-object the asm addresses through its own register
      (st15 `func_801003A0`: `child` for the f34/f2C/f38/f30 children, `obj` for f24/f28), with the 11-03 non-const mask local. A
      word read through a cast (`*(u32 *)&rec->f38`) is not part of the ruling: type the field honestly (a `u32` field or a union)
      and read it as such. st15 `func_801003A0` may go MATCHING.

### M23: Orchestrator 2026-11-03 retry7c; superseded 2026-11-10 (F552)

(old: `docs/lane-rules-functions.md` lines 148-156)

  - Orchestrator 2026-11-03 (retry7c question; existing rules): the same table-address assignment in both arms of an if/else
    (`wait = D_80116FFC;`) is allowed as arm duplication, but the address it holds still survives opaque calls to one use, and that
    stays the D7 / F354 device (11-02 one-use pointer, 11-03 "loads only"). st03 `func_80108EC0` stays FUNCTIONAL.
    **Superseded by the user 2026-11-10 (sma1 question; the orchestrator's recommendation, user-approved):** the F552 form is
    allowed, narrowly: a table-address local set **once in each arm** of an if/else, whose two loads cc1 cross-jumps to the join
    before the call, may be held across opaque calls to its one use, with a comment that says so (st0a `func_80105D54`'s comment).
    It does not cover a pointer set once before an if or before a call without the two arms. The 12 MATCHING F552 copies stay, and
    the six FUNCTIONAL copies (st03 `func_80108EC0`, st04 `func_80103498`, st05 `func_8010E73C`, st06 `func_8010A684`, st08
    `func_80103ED0`, st12 `func_80102E44`) may go MATCHING (m7-sma1).

### M24: User 2026-11-03, solsw34

(old: `docs/lane-rules-functions.md` lines 157-160)

  - User 2026-11-03 (solsw34 question; the orchestrator's recommendation, user-approved):
    - Refused: splitting one masked halfword read (`lhu +2; andi 0x1FF`, a halfword the dispatcher seeds with one `rand()`) into two
      byte-field tests (`s2->f2 == 0 && (s2->cnt & 1) == 0`) to reach "two distinct field uses". It is still one read, so the early
      `StgSub *` pointer stays the D7 device. st05 `func_8010B438` and its 388 B family (st06/st0a/st0c/st10/st11) stay FUNCTIONAL.

### M25: User 2026-11-03, solsw33

(old: `docs/lane-rules-functions.md` lines 161-164)

  - User 2026-11-03 (solsw33 question; the orchestrator's recommendation, user-approved):
    - Refused: turning a local's initializer into a whole-record write through a pointer to that same in-scope local
      (`*to_origin = zero_origin;`) so that the pointer gets "a use plus a typed pass". The local is right there, so the write is a
      manufactured use and the early pointer stays the D7 device. st00 `func_80105DEC` and its st09 twin `func_80109C94` stay FUNCTIONAL.

### M26: User 2026-11-04, earlyload1, retry11c, retry8d-r1fix

(old: `docs/lane-rules-functions.md` lines 165-172)

  - User 2026-11-04 (earlyload1, retry11c and retry8d-r1fix questions; the orchestrator's recommendations, user-approved):
    - Refused: a plain field or global read moved above independent stores with no call between. The 11-03 retry9a ruling covers
      only loads the asm makes before an opaque call; with no call, the order is a scheduling device. sup `func_801D9388`, st02
      `func_8010469C` and st04 `func_801061D8` stay FUNCTIONAL.
    - Refused: a frame gap covered by a sibling in another overlay (shl_06 `func_800D8854` for shl_04 `func_800D8AE4`). The sibling
      must be in the same overlay (or both in main). shl_04 `func_800D8AE4` stays FUNCTIONAL.
    - The 11-01 named const local needs a loop (the asm holds it in its own register before the loop). Without one it is a device;
      st00 `func_80111718` stays FUNCTIONAL.

### M27: 2026-11-04, retry10d

(old: `docs/lane-rules-functions.md` lines 173-179)

  - 2026-11-04, retry10d questions (user on the first; orchestrator calls from earlier rulings on the rest):
    - Refused (user): a game variable reached through a `memmap.h` fixed-address constant instead of its extern. `memmap.h` is for
      hardware and system addresses. main `func_80027678` stays FUNCTIONAL.
      Exception FP6S-Q1 (user 2026-12-03 09:3x, option (a), "go with A"; m7-fp6sa1): one word only, the draw timer's last reading
      `Draw_timer_last`, through the registered ps1-split macro `PS1_DRAW_TIMER_LAST()` alone (PS1 arm the fixed address through the
      `memmap.h` constant `DRAW_TIMER_LAST`, PC arm the extern `Draw_timer_last[0]`). Raised for main `Scene_draw_step`, `Actor_draw_all`
      (the `func_80027678` of this ruling) and `Model_draw_jointed_pools`, whose targets hold that address as a numeric `lui`/`ori`
      constant in a saved register; the question and the measurements are in `docs/hard/hard-m7-fablepass6.md` (FP6S-Q1). Any other
      game variable through a fixed address stays refused.
    - Refused: a narrower parameter type than the callers pass (`u16 flag` when every caller passes a full word). Prototypes follow
      the callers' asm (11-01). main `func_80031F84` stays FUNCTIONAL.
    - Refused: a cast word store over typed fields (`*(u32 *)&rec->tag = ...`), as with the 11-03 cast word read. main
      `func_80027BE0` and `func_80027D94` stay FUNCTIONAL.

### M28: User 2026-11-04, retry13c (f15C union)

(old: `docs/lane-rules-functions.md` lines 180-185)

  - User 2026-11-04 (retry13c question; the orchestrator's recommendation, user-approved):
    - Refused: a union at an overlapping offset (StgRec +0x15C as a `u32` word or a `u16` pair) used to write a word and then a
      halfword over its upper half. It builds the same code as the refused cast word store and is the same device. The f15C group
      (st06 `func_8010DD70`, `func_8010E234`, `func_80112C9C`, `func_80112F34`, copies st06 `func_8010C0F4` and st05
      `func_80116A2C`) stays FUNCTIONAL. A MATCHING function that still uses the cast word store at +0x15C is demoted by a later sweep. devicelint D14 flags a cast
      word store or read at +0x15C (`*(u32 *)((u8 *)X + 0x15C)`, `*(u32 *)&X->f15C`).

### M29: User 2026-11-07, asm pair

(old: `docs/lane-rules-functions.md` lines 186-189)

  - User 2026-11-07 (asm-pair question; the orchestrator's option 1, user-approved):
    - Allowed, for main `func_80017820` (`$sp` below a limit) and `func_80017860` (a `break` trap) only: a named PS1 asm macro in
      `include/ps1ops.h`, inline asm under `!VERSION_PC && !PERMUTER && !M2CTX` like `include/gte.h`, native C on PC. Both are
      architectural (a stack-pointer read, a trap); no C form exists. Inline asm stays forbidden everywhere else.
  - User 2026-12-15 (TAIL-Q2, 20:12; m7-hasm1): FM8-R R4 (user 2026-11-30: the cd_loader block 0x80017618-0x8001785C is
    hand-written assembly, its nine functions FUNCTIONAL for good, outside every promotion pool) is lifted, so those nine may be
    tried for a match again. [M29] extends to `Stack_switch_high` and `Stack_restore_high`, which move `$sp`: an M29-style named
    macro for that one operation (PS1 inline asm under `!VERSION_PC && !PERMUTER && !M2CTX`, native C on PC), the rest of the body C.
  - User 2026-12-15 (TAIL-Q2b, 23:39; m7-hasmtier1): TAIL-Q2's lift is undone. The block is hand-written assembly; only
    `Memory_range_is_clear` reached a match under the lift and devicelint D4 refused it (m7-hasm1), so all nine stay out of
    every pool as their own "hand-written assembly" tier (TAIL-Q2 (a)): INCLUDE_ASM on the PS1, the PC C and functests kept, R4
    restored, the [M29] extension to `Stack_switch_high`/`Stack_restore_high` withdrawn.
  - User 2026-12-17 (TAILPLAN-Q2c, 00:43; m7-hasmtier2): main `Stack_switch_scratchpad` and `Stack_restore_scratchpad`
    (game_states, F004/F005) join the hand-written assembly tier as its tenth and eleventh functions; no attempt, and the
    withdrawn inline-asm macro is not revived.

### M30: User 2026-11-07, retry16d (STG_SET_SCALEZ_COLOUR)

(old: `docs/lane-rules-functions.md` lines 190-197)

  - User 2026-11-07 (retry16d questions; the orchestrator's recommendations, user-approved):
    - Allowed (narrow reopening of the 11-04 D14 refusal): the one named macro `STG_SET_SCALEZ_COLOUR(rec, z, colour)` in
      `include/ovl/stgrec.h`, which sets f15C (scale z) and f15E (colour) together. PS1: one word store (the cast lives only in the
      macro); PC: two plain u16 stores. A hand-written cast word store or a union at +0x15C stays refused (devicelint D14), and the
      planned demotion sweep of MATCHING +0x15C casts becomes a conversion to the macro.
    - Unchanged: the 11-03 early-LOAD allowance does not extend to an address kept across a call (a one-use row pointer formed before
      `rand()`). The 6 countdowns (st0a `func_801056F0`, st0f `func_80101C4C`, st1c `func_801010C0`, st04 `func_80102E34`, st12
      `func_801027E0`, st11 `func_801022CC`) stay FUNCTIONAL.

### M31: User 2026-11-07, frame sibling same file

(old: `docs/lane-rules-functions.md` lines 198-201)

  - User 2026-11-07 (frame-sibling question; the orchestrator's recommendation, user-approved):
    - A frame gap may cite a sibling only when the sibling is in the same source file (11-01/11-02 rulings narrowed). Kept MATCHING:
      `Contact_move_target` (sibling `func_8004BDC8`, same file collide_moji_hud.c). Demoted to FUNCTIONAL: `func_800433FC`
      (weapon_attacks.c) and `func_80030D30` (model_tables.c), whose sibling `Actor_action_aim_target` is in actor_actions.c.

### User 2026-11-27 Q1: demrestore1 held functions (no rule relaxation)

The user accepted the recommendation for the 35 functions held by m7-demrestore1, under the existing rules only:
- The 23 D5 frame-gap functions (audit IDs 3, 4, 5, 8, 11, 21, 22, 28, 31, 32, 36, 37, 39, 40, 41, 42, 43, 45, 47, 49, 50, 54, 55;
  9,984 B) may become FAKEMATCH(frame-pad), with their FUNCTIONAL bodies token-identical (P1/P3).
- The eight D7 early-address functions (IDs 13, 19, 20, 23, 26, 29, 35, 46; 3,720 B) may become FAKEMATCH(D7) unchanged (P1/P3),
  including sites with two or more intervening calls. This does not make them plain MATCHING.
- The four cast-wide functions (IDs 6, 7, 27, 30; 2,348 B) first try existing named pair/four-field macros under M32/M34 for MATCHING;
  otherwise a named split macro under P4 may yield FAKEMATCH(ps1-split, edited body). An unsupported form stays FUNCTIONAL.
- Load_screen_bands_close (692 B, src/main/cd_loader.c) receives only the exact lint_accepted.yaml entry proposed in
  m7-demrestore1's report, with ruling: "user 2026-11-27 (Q1): accepts only this exact inline VERSION_PC to setTagLen conversion;
  no general macro proof relaxation". No other entry value changes.

No rule relaxation: P1/P3/P4 and M31/M32/M34 retain their existing limits. Each promotion still needs the linked MATCH, retained
functest and byte-identical rebuild; an excluded body or refused marker stays FUNCTIONAL.

### M32: User 2026-11-08, retry18/pairstudy1/retry20c

(old: `docs/lane-rules-functions.md` lines 202-210)

  - User 2026-11-08 (retry18/pairstudy1/retry20c questions; the orchestrator's recommendations, user-approved):
    - Allowed: a typed sub-record pointer computed once and passed unchanged to **at least two** calls. The pointer has a real type and
      goes without a cast to a parameter of that type. A single call stays refused (FUNCTIONAL), and so does any field access through it
      that the other rulings do not cover.
    - Allowed: the named macros `STG_SET_HALF_PAIR` and `STG_SET_BYTE_PAIR` (`include/ovl/stgrec.h`), built like
      `STG_SET_SCALEZ_COLOUR`: one store on PS1 with the cast only in the macro, two plain stores on PC. Both fields on the same base,
      adjacent, the pair aligned, no negative low half. Refused: a `STG_CLEAR_WORD` macro, and every hand-written cast store (devicelint D14).
    - Allowed, for the `func_800D935C` family only (9 copies, 244 B): one named macro for the original's three halfword self-stores of
      `pos.x/y/z`. The bare `x = x;` stays refused (devicelint D2).

### M33: User 2026-11-09

(old: `docs/lane-rules-functions.md` lines 211-220)

  - User 2026-11-09 (the orchestrator's recommendations, user-approved):
    - Allowed: a store whose right-hand side is a load, written as the plain store statement, when the asm loads first and stores last
      (the order is the compiler's). Independent stores still may not be reordered to match.
    - Allowed: a typed view of a record tail with honest fields, under the 10-26 rule (2+ field uses), for st19 `func_80107724`. Its word
      read of `D_800C1B88` needs a real type too; without one the function stays FUNCTIONAL.
    - Refused, stay FUNCTIONAL: `func_8002FA38` (`table += 4;` before a call and used after it, with `MEMMAP_PTR(ENTRY_NOT_FOUND_TRAP)`);
      one word store of a pointer over two halfword fields (st0d `func_8010A670`, st04 `func_8010967C`, st10 `func_8010D2AC`, st19
      `func_8010DDB4`; superseded 2026-11-10 for a store written with the named computed-pair macro below, classes E and
      C-wide-computed: such a store is allowed, a raw word store stays refused); a local word/halfword union for a 16.16 value (shl_09 `Shl09_spawn_forward_effect`); a global's address held in
      a saved register for two reads across a call (st19 `func_80113548`, `func_8011327C`).

### M34: User 2026-11-10 (pair macros, four-field, computed pair, views)

(old: `docs/lane-rules-functions.md` lines 221-236)

  - User 2026-11-10 (the orchestrator's recommendations, user-approved):
    - The pair macros (`PS1_SET_HALF_PAIR` / `PS1_SET_BYTE_PAIR`, `STG_` aliases) are the honest form for class A2 too (the offset is
      one word for another object kind): all A2 sites are swept. The low half may now be negative in a signed field (class A-neg); the
      stored bytes must equal the original word.
    - Allowed: a named four-field macro for a constant word over 3 or 4 fields, built like the pair macros (real named fields, same
      base, adjacent, aligned; one store on PS1, plain stores on PC). `STG_CLEAR_WORD` stays refused (it names no fields).
    - Allowed: a named macro that stores a computed 32-bit value over a pair of fields (classes E and C-wide-computed): the two fields
      and the value as arguments; one word store on PS1, two plain stores of the halves on PC. The real fix, record types per object
      kind, is post-1.0 work (`docs/PLAN.md`, M12 note); word reads stay as they are until then.
    - `StgRec` +0x370 is one `u32 f370` (no `f372`).
    - Allowed: a typed view of a record area in a function that uses at least two of its fields (10-26 rule), so `St08Words70` where
      both words are used and `StgEnt18` (st0d `func_80102B14`) on the same condition; with one field used, FUNCTIONAL.
    - "At least two calls" (11-08 rule) counts the C calls: calls the compiler merged into one `jal` are still several calls.
    - Refused, stay FUNCTIONAL: a store into `MATRIX` padding (shl_09 `func_800D8F50`, st17 `func_8010F600`); a table-word copy macro
      (st09 `func_80107334` and its st1d twin `func_80107AF0`); a one-field word view (st00 `func_8010648C`, +0x384); a `u16` view
      at +0x34A over two byte fields (the computed pair macro covers such stores).

### X1: 2026-11-10 process line

(old: `docs/lane-rules-functions.md` lines 237-238)

    - Process: the sanitizer suite runs at the merge gate only; a lane's farm test is `--arg steps=pc-check,pc-test-farm`. If Codex is
      out of usage, Opus reviewers review. Decomp work may go to any lane.

### M35: User 2026-11-10, questions 21-29

(old: `docs/lane-rules-functions.md` lines 239-253)

    - Later the same day (questions 21-28):
      - Allowed: a named computed-word macro over three fields, on the computed-pair terms (every covered field is a real field used
        on its own elsewhere). The named self-store macro also covers the flags byte at +0, for shl_05 `func_800D8928`, st05
        `func_80110214` and st17 `func_8010B7A4` only. A NULL guard `p != NULL ? p : PS1_P_LOW(StgRec, 0)` in MATCHING code, through
        one named macro, when PS1 codegen is unchanged.
      - A byte the game only ever writes as part of a word clear is a real named field when it sits in the game's own record (the
        logo state record of `func_80011DA8`; `StgRec` +0x70..+0x77 as eight byte fields, `f74` stays `u8`). `MATRIX` padding stays
        refused. No st19 byte view that overlaps a sub-record.
      - `StgRec` +0x36E is two byte fields plus the computed-pair macro (no `u16` with byte views).
      - st06 `talk_npc_13.c` and `text_80113EA0.c` may be merged for same-file frame siblings only if there is no alignment padding
        at their boundary (measure first).
      - Refused, stay FUNCTIONAL until the post-1.0 per-kind record types: a whole `StgPos` copy to +0x364 through a view.
      - Question 29: `D_80098844` (one word in main RAM holding the per-kind table's address) is a scalar `u32` in every unit
        (main measured first; kept only if no MATCHING function is lost). The 10-28 refusal of a scalar extern for an array object
        still holds for real arrays.

### M36: User 2026-11-10 evening, questions 31-35; 2026-11-24 D16 class E

(old: `docs/lane-rules-functions.md` lines 254-268)

    - Evening (questions 31-35, the orchestrator's recommendations, user-approved):
      - Allowed: one named read macro for a halfword read over two real byte fields, the read twin of `PS1_SET_BYTE_PAIR_HALF`
        (`PS1_GET_BYTE_PAIR_HALF(lo, hi)`: one `u16` load on PS1, `lo | hi << 8` on PC), on the pair-macro terms (adjacent, same
        base, aligned, both real fields). It covers `Game_stage`/`D_800C1B61` (st10 `func_8010619C`, the F356 family, st16
        `func_801010D4`) and the st04/st05 `rand()` seed reads of `StgRec` +0x36A, which becomes two byte fields like +0x36E.
      - User 2026-11-24 (10:30, D16 class E): a compound halfword store over two adjacent real byte fields may be written `STG_SET_BYTE_PAIR_HALF(lo, hi, STG_GET_BYTE_PAIR_HALF(lo, hi) +- K)` (`PS1_` outside the stages): the 11-10 computed-pair store composed with the question-31 pair read; byte-identical build, and a functest covering both bytes and the carry/borrow. Other compound stores stay by hand (devicelint `--classify`).
      - `StgRec` gets the majority-layout fields of m7-padstudy1's H1 (`s16 f52`, `u8 fD8`/`fD9`, `s16 fE2`, the `s8` slot flags
        `f103`..`f14F`, `u8 f109`/`f10A`/`f118`/`f128`/`f3B4`, `u16 f56C`, `s16 f56E`); minority kinds keep their views and casts.
        The 0x108/0x10A halfwords, the 0xE0 and 0xFC/0x100 words and the slot area as an array wait for the per-kind types.
      - `SVECTOR.pad` is a real field for the pair macros (an `SVECTOR` member, not padding; `StgRec.f320.pad` holds data).
        `MATRIX` padding stays refused.
      - `Stage_downtown_setup_request` and `Stage_city_hall_setup_request` are two `u8` objects (splat's separate bss labels), not a word array.
      - D1 (measure first, kept only on a MATCH with every neighbour): per-symbol `absolute_externs` for `world_draw.c`
        [`Debug_text_page_shown`, `Debug_text_queue_end`], `model_tables.c` [the symbols of 8002E7A8/8002EE90/8002D50C], `load_stream.c`
        [`Load_stream_cursor`] and `collide_moji_hud.c` [`D_80098934`].

### M37: User 2026-11-11 (D7 R1/R2, carry Q1/Q2, frame R1-R3, small Q1-Q5)

(old: `docs/lane-rules-functions.md` lines 269-297)

  - User 2026-11-11 (the orchestrator's recommendations, user-approved; studies `.team/orch/d7study1-report.md`, `ctstudy1-report.md`,
    `frstudy1-report.md`, `smstudy1-report.md`):
    - D7 R1, allowed: the 11-02 one-use pointer (set once at the top, held in its own register, no call between the set and the use)
      may hold a **typed** sub-area or field address of the record parameter, not only a global's address; never a raw `u8 *` + K;
      the comment cites the early `addiu`.
    - D7 R2, allowed narrowly: a pointer of a **real member's own declared type** (`StgSub *sub = &rec->sub;`, `u32 *p = &rec->f2C;`),
      set once at its declaration and used once after a call, when the asm forms that address before the call in a saved register.
      Real members only (no casts, no views); this narrows the 11-08 one-call refusal for real members only.
    - Carry Q1, allowed: the 11-09 load-then-store form covers a store written ahead of independent stores that the asm makes first,
      when the asm loads its value before those stores and that load cannot move above them (a may-alias read by the cc1 rule). The
      order is then the original's.
    - Carry Q2, allowed narrowly: a named one-use temp for a value read through one base before a store through another base that may
      alias it (or a call result, or a byte field against a global), only when no temp-free statement order matches; the comment names
      the two bases. The 11-02 refusal of a carry temp across a store stands for everything else.
    - Frame R1, allowed: a frame built by cc1's 8 B slot for each signed narrow value that is tested and stored back narrow, from plain C
      with the widths the asm's `lh`/`lb` show (no pad, no unused local); such a function, counted by its asm, may be the same-file
      frame sibling of another (11-07 rule).
    - Frame R2, allowed narrowly: a typed, named aggregate local where the asm stores a live value into a stack slot nothing reads
      (st0b `func_801071D0`); only when the asm has the store (a value, not a gap); a comment cites the store. No pad words.
    - Frame R3, refused: an in-loop scheduling temp (main `Stage_idx_break_cell_step`'s `int roff = rec * 12`); it stays FUNCTIONAL.
    - Small Q1 (D1 amendment): `Frame_vsync_count` is `extern volatile s32` (a scalar: the vsync interrupt counter) and joins game.c's
      `absolute_externs` (with `Boot_task_state`); `Frame_vsync_cb` MATCHING.
    - Small Q2 (Q35 covers it, measure first, kept on a MATCH with every neighbour): `Effect_sprite_queue_count` as `extern s32` +
      `model_tables.c` `absolute_externs: [Effect_sprite_queue_count]` (8002D4B8, 8002D464).
    - Small Q3, allowed narrowly: an if/else whose arms are the same statement when the asm keeps the test (a real branch with each
      arm's own code, main `func_8003D6DC`). D12 (11-02) still refuses arms cc1 could merge or a test it could drop.
    - Small Q4, refused: a cast store at a real field's own offset and type chosen for its alias class (st0b `func_801045F8`), as 11-04.
    - Small Q5, allowed: a typed sub-record pointer used for one pass plus one field store (F303 x5, `StgSubCC *sub`), the 11-02
      read-and-pass pattern.

### M38: User 2026-11-11 11:25 (D7 R2 scope, frame loop)

(old: `docs/lane-rules-functions.md` lines 298-304)

  - User 2026-11-11 11:25 (the orchestrator's recommendations, user-approved):
    - D7 R2 scope: **exactly one call** between the set and the use, as written above. A site with 2 or more calls between them is
      not covered: it goes FUNCTIONAL, keeping its C (the device-C rule, no new functest). The six from the devr2 triage: st09
      `func_8010E94C`, st03 `func_8010AA28`/`func_8010AB8C`, st1a `func_8010EB74`, st0e `func_8010B6D0`, st14 `func_80103810`.
    - Frame loop `func_80011C90` (m7-frloop1): Q-F1 allowed (D1 amendment: game.c `absolute_externs` + scalar `D_80098934`,
      measured byte-identical); Q-F2 allowed (`PS1_BREAK(1, 0)` for its `break 1,0`). The last delay-slot choice has no honest form
      (a volatile `Draw_sync_last` is refused, written only here, never read), so it stays FUNCTIONAL.

### R4: PC timing and route stability (2026-11-11)

(old: `docs/lane-rules-functions.md` lines 305-321)

    - PC timing: `pc_game --cd-timing cpu` becomes the default once m7-inphase3 is approved (with its hidden Seek bit). The vblank
      period stays 150 ticks (Redux 149.978 and psx-spx 150.43 disagree); Clozer's one-pass-late CD finish 11 is an acknowledged
      deviation until a real-console measurement exists.
    - Orchestrator 2026-11-11 12:25, applying that vblank decision (m7-cdflip1 question 1): CD finish 24 of cdlag2's script (PC pass
      6136, Redux 6137) has the same measured cause as Clozer's finish 11 (76 vblanks at 150 instead of 149.978 ticks, m7-inphase3)
      and is the same acknowledged deviation. The RTPT charge stays; no runtime deferral.
    - Orchestrator 2026-11-11 17:00, applying the same decision (m7-inphase5 question): the Redux-measured `VSync(1)` (65 cycles)
      and loop-head library charges land (swfix, m7-inphase6). They close scene 2 (0 of 7,134 passes differ, was 1,114 from 6021).
      A2 pass 82 (`Game_work` +0x1B8/+0x1B9 one pass early on all four cards) is the CD-edge family of the finishes above: the
      drive's time is whole ticks on the PC, and BASE matched that pass only by a 38-cycle margin (Redux's is 2.6 ticks). It is an
      acknowledged deviation until the drive's time is fractional (sized M in m7-inphase5, not scheduled before 1.0). No other row
      may get worse.
    - Orchestrator 2026-11-11 17:05, route stability (m7-pcplay11 P21: lane6's cpu routes after uptown stopped replaying once
      m7-inphase4's CD copy charges merged): once m7-inphase6 is on master, the `--cd-timing cpu` model is **frozen for the 1.0
      routes**. A later change to it needs the orchestrator's go, and the lane making it runs `make release-check` and names every
      route that moved. Every committed route press file (`config/pc_play_*.press`) gets a release-check milestone at its end, so
      that a break shows there instead of being found later. Routes are re-recorded once, after the freeze.

### M39: 2026-11-08, retry16b

(old: `docs/lane-rules-functions.md` lines 322-327)

  - 2026-11-08, retry16b questions (orchestrator calls from the user's 11-07 "all to C" and earlier rulings):
    - The st13/st14 `func_8010D9F8` tails (entered only through stale jals in copies of st0e spark-ring code): a FUNCTIONAL
      `#ifdef NON_MATCHING` body per symbol that stops on PC through the existing stop path; the PS1 side keeps `INCLUDE_ASM`.
    - Refused, as earlier: a carry temp across a store (11-02; st17 `func_8010D908` demoted to FUNCTIONAL), a byte-offset cast read
      (11-03; st17 `func_80117AA4`, st19 `func_80111C08` stay FUNCTIONAL), and a two-word copy through `(u32 *)&p` (st0b
      `func_8011602C` stays FUNCTIONAL).

### M40: User 2026-11-27 ~14:00, mainq1 Q2 (Hud_draw_sprite_coloured)

(added lines only; no old wording replaced; m7-mainq1fix r1)

  - User 2026-11-27 ~14:00, mainq1 Q2 "Keep FAKEMATCH": main `Hud_draw_sprite_coloured` (`src/main/collide_moji_hud.c`) stays
    FAKEMATCH(ps1-split, edited body), like its sibling `Hud_draw_sprite`. Its colour word and u/v/clut word stores go through the
    registered split macros ([P4]); there is no plain-MATCHING ruling on those word stores, so a brief that asks for this function
    "MATCHING in plain C" is met by this FAKEMATCH. The m7-mainq1 r1 review's [P2] class=rule (C22: the promotion landed without a
    ruling) is settled by this ruling; the promotion is kept, not demoted.

### M41: User 2026-12-01 ~00:40, fablepass1 Q1/Q2 (orchestrator's recommendations)

(added lines only; no old wording replaced)

  - Q1: forward `goto`s to shared tails are an admitted MATCHING form when the structured condition makes cc1 merge branches the
    original keeps apart (post-reload cross-jump); the tests keep the original's order and sense and a comment says why. [M9] named only
    backward retry loops; forward `goto`s were already in MATCHING code (e.g. `src/main/collide_moji_hud.c` `goto done` / `goto inside` /
    `goto found`). First case: main `Map_edge_move_nearer` (m7-fablepass1, `8eef2eeffa`).
  - Q2: no build-defined mid-function symbol for one function. st13 `Stg_chase_player_timed` (F204) stays FUNCTIONAL; its tail
    `func_8010D9F8` stays under [M39]. Same class as the open dual-entry rows (nearpass2 F140/F141, fnlstage3 P020); one later survey task
    proposes a single dual-entry strategy for the user.

### M42: User 2026-12-01, DE-Q1 (a) (dual entries, `PS1_ENTRY_ALIAS`)

(added lines only; [M39]'s stale-tail sentence and [M41] Q2 get a pointer to it; m7-dualentry2 r1)

  - Question DE-Q1 (`docs/dualentry-survey.md`, m7-dualentry1 and its fix round): one strategy for every dual-entry row, after [M41] Q2
    refused a one-off "func + N" symbol. Choices: (a) S1, one `PS1_ENTRY_ALIAS(alias, owner, offset, size, STOP | FORWARD(target))`
    line per site (a sized `.set` alias on PS1, a stop or a forwarder on PC); (b) S2, the same contract as a linker-script list; (c)
    S5, leave the six symbols FUNCTIONAL. **The user chose (a), S1 with the survey's [M42] text** (2026-12-01).
  - The rule's wording in `docs/lane-rules-promotion.md` is the survey's proposed text, as approved; the one addition is the allowlist's
    path (`config/dualentry.us.yaml`).
  - Rows it covers (the survey's inventory): DE1 st03 `Stg_face_near_obj_step` (D400, form (ii), `FORWARD` to the face body at D404),
    DE2 st13 `func_8010D9F8` (`Stg_chase_player_timed` + 208, 60 B, form (i), `STOP`), DE3 st14 `St14_stop_at_crossing_fx_tail`
    (`St14_spawn_crossing_fx` + 116, 56 B, form (i), `STOP`). Measured byte-identical with a `.set` alias: DE2 and DE1 (scratch
    experiments in the survey). DE3 waits for its host's codegen (172 B).
  - Supersedes, for those rows only and as each promotion lands: [M39]'s "a FUNCTIONAL body per symbol that stops on PC; PS1 keeps
    `INCLUDE_ASM`" and [M41] Q2's refusal. Until a row's promotion adds its line the row is "pending" on the allowlist and its
    symbols keep their present tiers. Any other build-defined symbol inside a function stays refused.
  - Tooling: m7-dualentry2 (`include/entryalias.h`, `tools/dualentry.py` in `make check`, the tools that count functions learn the
    macro).

### N3: A rename resolves its exposed formlint findings

(old: `docs/lane-rules-functions.md` lines 328-329)

  - A rename resolves the formlint findings it exposes in its callers. If that reaches another lane's files, the name stays a proposal in
    `docs/naming.md`.

### P15: FUNCTIONAL needs a functest

(old: `docs/lane-rules-functions.md` lines 330-332)

- **FUNCTIONAL** needs a functest (`src/pc/functest/`) that models the asm's behaviour, not the C's. Kill at least one hand mutant. The fixture exercises
  every branch check of the asm and verifies the order of its calls; the report claims only what the test proves. Big path stops
  (over 1,000 B) go FUNCTIONAL first.

### P16: untested_functional.py

(old: `docs/lane-rules-functions.md` lines 333-333)

- `.venv/bin/python tools/pc/untested_functional.py --untested` lists the FUNCTIONAL functions no functest covers yet (largest first).

### N4: Naming pass

(old: `docs/lane-rules-functions.md` lines 334-336)

- **Naming pass** after a function is done: a human comment, readable locals and parameters, and names for the function, its globals and its
  fields when honest. It goes in its own `[sym]` commit with a row in `docs/naming/<unit>.md` (`docs/naming.md`, "Names"). The comment is **short** (about 4 lines: what it reads,
  writes and calls, and when it runs; no step-by-step narration; masks as `mask 0x08`; user 2026-10-27, `docs/naming.md`).

### P17: Time box and farm permuter

(old: `docs/lane-rules-functions.md` lines 337-338)

- **Time box:** 45 min plus the permuter, then FUNCTIONAL or a row in your hard doc. The farm permuter is `tools/permute_farm.py --where any` (`any` includes the node chris-box; `nfs` leaves it out). The farm has no core or job limit (user 2026-11-19): start several jobs at once (different seeds or start forms), each at most 1800 s.
  The farm is shared and slow is fine: give it a generous deadline and do other work meanwhile.

### P18: Before each commit

(old: `docs/lane-rules-functions.md` lines 339-342)

- **Before each commit:** `.venv/bin/python tools/extentlint.py --range BASE HEAD` and `tools/xdeclcheck.py --base BASE --head HEAD`. A function the
  table calls, and a function that calls through a table (a dispatcher), also gets `tools/tablecheck.py --range BASE HEAD` (every function
  of the range; `--unit UNIT` for one unit): no `[call in F]` or handler line may name a function of your range (a handler typed unlike its
  table's call is UB on the PC side).

### P19: Before the report (function tasks)

(old: `docs/lane-rules-functions.md` lines 343-346)

- **Before the report:** `tools/formlint.py --range BASE`. Apply each `PLAIN MATCHES`; each `NEEDED` site gets a comment with its figures.
  Then run `extentlint`, `tools/xdeclcheck.py --base BASE --head HEAD`, `tools/tablecheck.py --range BASE HEAD`, `.venv/bin/python tools/devicelint.py --range BASE HEAD` (scheduling devices: a finding is fixed, or the function goes
  back to FUNCTIONAL / `INCLUDE_ASM`; a flagged site that a ruling allows needs its reason in the comment), `git diff --check BASE HEAD`, `make check`,
  `make pc-check` and `make hygiene`. Each result goes in the report.

### C31: No demotions unless named

(2026-11-26, user ruling "Baseline them"; m7-lintbase1 wording on the decomp branch, `docs/lane-rules.md`; ported into the split sheets
in m7-demtrip1 r1's Step 0 merge. The `Demote:` brief line and the demotion tripwire `tools/demotecheck.py`: m7-demtrip1.)

**No demotions unless named (user 2026-11-26 "Baseline them").** A task demotes a MATCHING or FAKEMATCH function (wraps it in
`#ifdef NON_MATCHING`, or returns it to FUNCTIONAL or `INCLUDE_ASM`) only when its brief names that function. A lint finding
(formlint, devicelint, fakematch history, extentlint) on a function the task did not otherwise change is inherited: leave the function,
list it in the report ("inherited, not demoted") and do not count it against the range; the lints skip the findings of the baseline
(`config/lint_baseline/`) on rename-only commits by themselves (`docs/lane-rules-functions.md`, "Inherited findings"). A finding your own
edit introduced still fails. No rename justifies a demotion.

### P20: Inherited findings: the baseline

(2026-11-26, user ruling "Baseline them"; m7-lintbase1 / m7-lintbase1fix wording in the old `docs/lane-rules-functions.md`, ported in
m7-demtrip1 r1's Step 0 merge)

- **Inherited findings: the baseline, and no demotion unless named (user 2026-11-26 "Baseline them").** The findings the gating lints
  (formlint, devicelint, `fakematch --check` history, extentlint) report on master at one revision are an accepted baseline,
  `config/lint_baseline/` (`tools/lint_accepted.py --baseline`, "the baseline" in its docstring). In a range the lints print such a
  finding as `BASELINE (<id>): ...` and do not count it, and their summary line gives the count skipped, when every commit since that
  revision that changed the function's body tokens is proved rename-only on its own by fakematch's whole proof (`fakematch.body_change`:
  the shared-header member rename proof, or a `[sym]` commit's default-name renames that touch no member, tag or typedef name; the
  11-19 rulings), for fakematch history its causal commits are the baseline's plus only those (m7-lintbase1fix), and `make check` is
  byte-identical. A finding your own edit introduces (a new function, a changed body, an unproven rename, an edit later restored)
  still fails.
  - A task demotes a MATCHING or FAKEMATCH function (wraps it in `#ifdef NON_MATCHING`, or returns it to FUNCTIONAL or `INCLUDE_ASM`)
    **only when its brief names that function**. Otherwise a lint finding on a function the task did not otherwise change is an
    inherited finding: leave the function as it is, list it in the report ("inherited, not demoted") and do not count it against the
    range. A rename never justifies a demotion (this replaces the orchestrator's 2026-11-26 01:20 "a main caller may be demoted for a
    rename"). A later sweep clears the baseline class by class with the user's rulings.

### C3, N2: the claims archive (m7-claimsarch1, 2026-11-27)

(added lines only; no old wording replaced)

`docs/claims.md` had grown to 1.46 MB (2,347 rows, a handful live): every merge touched it, and m7-mainname37's pre-review failed on
984 historical rows in a 21,727-line paste. The rows that were over moved to `docs/claims-archive.md` (append-only), and the sheet
gained: [C3] the fix when a master merge brings archived rows back (`tools/claimslint.py --archive`, both files committed); the
coder rules' claims line: a released row stays in `docs/claims.md` until the orchestrator's sweep moves it (the simpler of the two
choices the brief offered: a task's last commit keeps releasing its row in place, no extra step); the naming sheet [N2]: an
archived row is historical, the live-claim test reads `docs/claims.md`.

### R3a

2026-11-27, user ~17:10: "Accept the new end state" (m7-cdphase7; tag added in
m7-cdphase8). The charged train reference is cdphase6's engine-window1/v023 ->
post1/v001 -> key1/v000 -> exit2/v000 continuation, including its recorded saved-state
differences. This specific acceptance waives no PC/Redux comparison, child replay,
milestone fact or tolerance; R4 changes only with the complete passing charged chain.

2026-12-01: user retired the compute farm; C20 now requires local suites (nice, at most -j16, any hour) until MJS; farm entry points require `MML_FARM=1`.

2026-12-01: MJS phase 4 wires committed long suites and tip checks to MJS; C20 permits MJS on committed revisions, otherwise local nice, at most -j16, at any hour. The compute farm remains retired.

### R3b

2026-12-01, user 20:2x, CC4-Q1 (a) (asked in m7-cdcharge4's report; rule added in m7-cdcharge5): "accept `cd`, `msg` and `txt` as
live, never-replayed fields on this card" (the charged `card-lake-earned-mb-street3-clear`; same class as the 11-17 `rand_calls`
ruling). The re-rooted card stands at the committed place (x, z, yaw 5188, -1787, 3894), but the committed card was saved during the
stage-clear message box (`msg` 16, `txt` 1388983) and one CD request later (`cd` 14 -> 15), which no save at that place can catch.
Nothing starts from the card. It unblocked the charge flip (CC2-Q1 (b), at 373/373).

2026-12-02, user 22:4x, OF3-Q1 (a) (asked in m7-opusform3's report; rule added in m7-of3arg1): an unused trailing parameter is an
admitted MATCHING form under four conditions (callee never reads the register; each caller passes its own named value that its asm
holds there; one shared prototype; a comment names the evidence): [M43], the reverse of [M7]'s fewer arguments. First use:
st1a `St1a_init_record_eighth_scale(record, owner)`.

2026-12-03, user 15:0x, F090-Q1 (b) (asked in m7-mojicmd1fix1's report): a byte value tested for zero through `(u32)x << 24` is an
admitted MATCHING form when the target shows `lbu` + `sll 24` with no `sra` (width evidence, in the spirit of the 2026-10-24
narrow-counter ruling) and a comment cites the asm: [M44]. First use: main `Moji_cmd_E9_number_entry`.

2026-12-04, user 14:3x, RETRO-Q1 yes (retro 2026-12-04 proposal 2; rule added in m7-retrodocs1): a commit that changes only documents
(`docs/` files, nothing that is a `make check` input) may skip its own `make check`, as long as the next code commit and the tip are
green: [C1], golden rule 3 and the Reviewer rules. reportlint [H1] already worked that way (`covered()` in `tools/reportaudit.py` decides
which paths are inputs); the written rules still said "before every commit", so reviews of m7-of3arg1, m7-fp7symview1 and
m7-lane6carry1 raised P2s for such commits.

2026-12-06, user 10:2x, SR7-Q1 (b) ("Go with your recommendations"; rule and tool added in m7-commitgate1): 4 of the last 5 Opus
subrec tasks broke the per-commit gate (subrec7: 40 commits that do not build, subrec8: 3 red, subrec9: 24 red, each repaired later;
subrec11: every commit green but checked in batches after descendants existed). [C1] now says: submit each code commit's MJS
`make check` before the next code commit; a red result is fixed first; the orchestrator squashes a disclosed red run with its repair in
a local rebuild of the lane before its tip merges (no push, no force-push); coders never rewrite history. `tools/commitgate.py` checks
the timing (earliest green check's MJS submission at or before the first code descendant's committer time) and reportlint [H6] runs it
from the saved snapshot when a brief or report asks for per-commit `make check`.
m7-commitgate1fix1 (review commitgate1 r1): evidence collection and evaluation split. On the host only `--collect-only` (MJS client
calls: job records, logs, the task's records into the snapshot; no verdict); classifying commits and the verdict run as a job
(`--jobs FILE` in MJS, or reportlint [H6] in its MJS job; every computation is a job, user 2026-12-02). A job's exit status counts as
its `make check` result only when the command propagates the check's own status (the check alone, or a top-level step of an
errexit script, the script's last `&&`-chain, or a chain ending `|| { ...; exit N; }`); otherwise only a `CHECK SHA exit N` log line
counts, and a failing line always wins over the job's status.

2026-12-06, user 10:2x, SBSS-Q1 (a) ("Go with your recommendations"; asked in m7-sbss857c1's report, rule added in m7-sbsscut1): unread
file statics that hold an original `.sbss` layout are MATCHING (comment required): [M45]. Each is a plain file static named `D_<addr>`
at its place in address order, with the comment "no reader in this build; holds the original .sbss layout". First use: main
`Math_steer_direction` (`src/main/actor_anim.c`, `D_8009859C`, `D_800985BC`, `D_800985DC`, `D_8009862C`; design
`docs/hard/hard-m7-sbss857c.md`).
