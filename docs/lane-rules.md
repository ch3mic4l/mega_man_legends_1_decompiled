# Lane rules (the short sheet every coder and reviewer session reads)

This sheet replaces reading `docs/team.md` and `docs/compiler.md` whole (user 2026-10-24: lower token use). `CLAUDE.md` is always loaded and still
applies. Open the long docs only for the one section you need, and search them (`grep -n`) instead of reading them: the name rows
(`grep -rn ADDRESS docs/naming/`, one file per unit since 2026-11-27), `docs/commands.md` (175 KB) and `docs/claims.md` (137 KB) are far too big to read. The function rules (decompiling, matching, naming) are
a second sheet, `docs/lane-rules-functions.md`, read only by the tasks "Coder rules" sends there (split 2026-11-15).

## Coder rules

**Your task.** The prompt names the brief, the report path (absolute, under `/home/chris/MML1/.team/`) and your queue task id. Work only in the
worktree and branch the brief names. Never touch `master`, never push. Commit as `CLAUDE.md` says ("Commits"), with `make check` green before
every commit. Use only the `servbot` verbs on your own task that the prompt lists. Never add, cancel or reprioritise tasks.

**Start.** `git merge --no-ff master` (`make check` green). That merge commit is your range base, unless the brief says otherwise. A branch
that still has the old single naming files (below) uses `git merge --no-ff --no-commit master`, the naming resolver, then the commit. Fixes a review
asks for come as an addendum at the end of your brief. Do them first. Never reset, amend or rebase commits that are parked, in review or merged.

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

**Skip rule: sections, not files (user 2026-11-11; replaces the file-level rule in briefs).** You may edit a file that master or another open
branch also changed. After each function's commit, run `.venv/bin/python tools/branchclash.py` (it test-merges your branch with master
and every other open lane branch, touching no working tree). If it prints `branchclash: CONFLICT <file> with <branch>` for a game-code file
(`src/`, `include/`, not the functest registry), `git revert` your commit(s) for that function (never reset), skip the function and name the
file and branch in your report. Conflicts it lists as "not counted" (docs, registries, config lists) are fine: the orchestrator keeps both
sides at merge time. Put the last `branchclash:` line in your report. A brief that still says "skip a function whose file another branch
changed" means this rule.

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

**Per function: a second sheet (split 2026-11-15, lower token use).** The function rules (the refused-forms checklist, the MATCHING
rulings, FUNCTIONAL tests, the naming pass, the time box, the lints before each commit and before the report) are in
`/home/chris/MML1/docs/lane-rules-functions.md` (38 KB), read from the main checkout like this sheet.
- Your task decompiles, matches, promotes or names functions, or you are about to edit game C (`src/` outside `src/pc/`, or `include/`):
  read that file whole first, once. Its rules bind you exactly as they did inside this sheet; a refused form is a review finding
  whether or not you read it.
  - Alongside Q31 and Q34 in that sheet, user 2026-11-20 #17 allows `PS1_SET_BYTE_PAIR` over two documented `u8` globals at adjacent symbol addresses with an even first address, using one halfword store on PS1 and two byte stores on PC.
- A route, press-file, tooling, test or docs task (`tools/`, `tests/`, `config/`, `docs/`, `src/pc/`): do not read it.

**FAKEMATCH (user 2026-11-16).** Tiers: ASM → FUNCTIONAL → FAKEMATCH → MATCHING. A FAKEMATCH is byte-identical plain C kept through a
marked style device: a FUNCTIONAL body that **already builds byte-identical** through a refused device that is only style may leave its
`#ifdef NON_MATCHING` / `INCLUDE_ASM` wrapper, with the body unchanged and `/* FAKEMATCH(<class>): <what the device is, and the date of
the ruling that refused it> */` directly above the definition. It **keeps its registered functest** (an exception to the functest rule);
no naming pass is needed. `make check` must be green (an "in place" near-match that is not byte-identical stays FUNCTIONAL).
- **Edited bodies (user 2026-11-18):** A FUNCTIONAL body may be edited before promotion when its only devices are allowed classes.
  Use `/* FAKEMATCH(<class>, edited body): <device and ruling date> */` at promotion and keep the marker and registered functest.
  The report records a linked `tools/diff.py` MATCH and a green `make check`. The unchanged-body path still compares tokens.
- **PC macro swaps (user 2026-11-19):** A post-promotion body edit may swap PC-side macros when `tools/fakematch.py --check --range` proves identical PS1-preprocessed function tokens.
- Allowed classes (`tools/fakematch.py`): `D7` (a one-use pointer, or a pointer across calls), `countdown-row` (the countdown row
  pointer), `frame-pad` (frame-sibling pads), `reload-block` (a `do { } while (0)` reload boundary), `carry-temp`, `parked-const`,
  `F354` (the F354 early pointer), `addr-across-call` (an address across a call), `volatile` (a forcing `volatile`),
  `F1` (a one-statement `do { S; } while (0);` boundary), `D12` (F2 duplicate identical if/else arms), `ps1-varargs` and `ps1-split`
  (below). The 2026-11-18 ruling requires the corresponding marker for F1 and F2. Both forms stay out of plain MATCHING.
- `ps1-varargs` (user 2026-11-19) allows `(char *)&format + 4` for main `Debug_text_append` on PS1. The PC build uses `va_start` and `va_arg`.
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
- Never a FAKEMATCH, these stay FUNCTIONAL (a ruling calls them UB): any form above written by hand (cast word stores or reads over
  narrower fields `D14`, `D16`, `cast-read`; the StgRec +0x15C union `f15C-union`; an unset local `unset-local`: only `ps1-split`
  admits them, through a split macro); and, R3 (still refused 2026-11-19), a scalar extern for an array object (`scalar-extern`), an
  array bound overrun (`bound-overrun`), an overlapping view (`overlap`), extra arguments through an unprototyped declaration
  (`unprototyped-args`), a parameter narrower than the callers pass (`narrow-param`), a call through an incompatible type
  (`incompatible-call`) and the device-unruled codegen-only tricks.
- Lints: devicelint accepts in the marked function only the rules of its classes (D17 flags an excluded or unknown class), formlint
  still runs, and `tools/fakematch.py --check` checks the markers and that each FAKEMATCH function keeps its functest in both modes
  (`--check --range BASE`, and `make hygiene` without the range). The historical body comparison runs in **range mode only**.
  It checks either the FUNCTIONAL body's tokens or the body committed with the edited-body marker at promotion.
  Later changes still follow the existing naming and comment rules.
  A post-promotion edit may follow a shared-header rename in the same range, including replacing a one-element array's `[0]` use with a scalar at the same offset and width. Update every use and verify unchanged PS1 bytes (user 2026-11-19 ~20:10). Rename-only proof (user 2026-11-19 21:05; m7-renamefm1fix6): the header diff must be identifier pairs only, which give the map M (one new name per old name). `tools/fakematch.py` proves that the old unit's whole PS1-preprocessed token list, with M applied to every token, is the new one, so nothing else in the unit changed (a conditional, a macro, a member, a body token). Ruling 8's pad collapse is the only other edit (`x[1]` declared, `->x[0]` used, become `y`). It refuses a new name already used in the old unit, and an old name left in the new unit or in a changed header. One spelling shared by two records must therefore be renamed in both, or split first. A refused rename goes in its own commits. Since m7-renamefm1fix7 it also refuses a function body that is not exactly M applied to the old body (an edit PS1 erases in a macro argument counts). Since m7-renamefm1fix8 it proves **struct or union member renames only**: every changed header identifier must be a member declarator in a record body (or in a `#define`'s replacement text, never the macro's name, a parameter or a conditional), and every place of each old and new name in the preprocessed units must be a member declarator or a `.x`/`->x` access. An extern, typedef, macro, function, enum constant, tag or parenthesized declarator (`int (x);`, `int (*x)(int);`) is refused. In the marked body each renamed name must be a `.x`/`->x` access, as many times in the source as in the PS1-preprocessed body, so a member name a macro produces or takes as an argument is refused. A `[sym]` commit gets no other path: the default-name exception never covers a spelling that is a member, tag or typedef name anywhere in the expanded unit, even when it is also an ordinary name elsewhere. Since m7-checkhard2 every unit check runs under the PS1 build's preprocessor and the PC build's (a macro arm only one of them sees counts); each renamed pair must be a member declarator in both units in at least one of them (a changed macro text no unit expands into a member, such as an unused `#define`, is refused); every renamed token of the expanded body must come from its own source access (a macro the body expands whose text holds the name is refused, and a macro argument holding it must be used exactly once, as is); and the `[sym]` exception checks the new spelling in the new unit too (a macro that turns the renamed local into a member access).
  `make progress` counts the tier apart and credits it in the %.

**Stored pad lanes (user 2026-11-19).** A declared pad byte or halfword in a game record is a named field where a word clear or store proves its lane. Keep padding for lanes the store does not touch.

**Unwritten pad (user 2026-11-16).** Allowed narrowly in MATCHING C: a local aggregate passed by address to a callee that copies it as
a block, with one member never written, **only when no code ever reads that member's value** (the callee copies it, and nothing reads
the copy's slot, in C or in the asm still `INCLUDE_ASM`). A comment at the site names the callee, the copy, and why the slot is never
read. It is not the refused unset-local read: that refusal stands for any value that is used. First cases: st05 `func_80121770`,
st08 `func_8010A418` (`probe[3]`; `func_8004920C` copies the 8 bytes to scratchpad 0xC0, and nothing reads 0xC6..0xC7 back).

**Before the report (a task the function sheet does not cover).** `git diff --check BASE HEAD`, `make check`, `make pc-check` and
`make hygiene`, plus what your brief's `Checks:` line names; each result goes in the report. A task under the function sheet runs that
sheet's longer "Before the report" list instead (it contains these four).
- **The merge's tests (m7-harden8 r1, t303):** when your range touches `config/` or `tests/`, run `make mergetests-range BASE=<your BASE>`
  before STATUS (the pytest selection `mergetip.sh` makes at the merge; the lane farm test does not run it) and put its last line in the report.
- **List-scoped retries (including function-sheet tasks):** the brief writer puts a `## Retry pool` section before the section that
  names the checks. List one `- unit:function` entry per eligible function, one `Allowed exclusions:` line and `Retry evidence: required`.
  Record the result and evidence for each row in the report's `Retry dispositions` table. Give counts and expected bytes per disposition,
  including pending and excluded rows. The final `reportlint.py --brief` run reconciles the rows and subtotals. See [Commands](commands.md).
- **A range that adds or changes a release entry or a press file:** `.venv/bin/python tools/routelint.py --range BASE HEAD --report REPORT` until it
  prints no finding (`--fix` writes the `# Inherited forges:` header lines; the end check and the frames bound are yours to fix).
  The release-chain table in `docs/playthrough/README.md` is generated: after a change to a chain link, run
  `.venv/bin/python tools/pc/chain_table.py --write`. It never resolves a merge conflict: with any conflict delimiter in the README it
  exits 2 (`--check` 1) and changes nothing. Resolve the README by taking either side whole for the block (`git checkout --ours --
  docs/playthrough/README.md` or `--theirs`), put the other side's prose back by hand, then rerun `--write`. Owners of open and
  unknown joins are in `config/release_chain_table.yaml`.
- **A merge task (or any task whose report states a state comparison):** run `.venv/bin/python tools/mergepreflight.py REPORT --brief BRIEF`
  (0 findings, or each finding accounted for in the report) and quote `tools/statecmp.py` output for every state-identity, field-count
  or checkpoint figure instead of counting by hand ([Commands](commands.md)).
- **Every report (function-sheet tasks too): one line of evidence per mandatory brief item** (a figure, a commit or a check line), and
  measured tries (a form written and measured) listed apart from triage and skips; a part a rule conflict blocks stays uncommitted and
  is asked in the summary ("Rule conflicts stop that part" below).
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
- **Every report, last:** `.venv/bin/python tools/reportlint.py REPORT --brief BRIEF`. It checks what reviews kept sending back: the
  `Tested:` sha is your HEAD, each cited release-check `results.json` records that revision and no uncommitted files (so commit first,
  then run the release check), every check the brief names has a line, and `STATUS: DONE` does not stand over a summary that hides
  an item not done. An item still open after the full time box (a fight lost, a route not reached) stays `STATUS: DONE`, with the
  item named as not done in the summary, its best result and its lever; `STATUS: BLOCKED` only when the task cannot go on at all
  (a BLOCKED report fails the task and no review is dispatched). Settle each line it prints, or say in the report why it is wrong.
  Its own line goes in the checks before you run it, above `Tested:` and the STATUS line: `- reportlint: 0 findings (run last)`
  (replace it with the real findings if the run prints any, then run it once more).

Put task scratch in `~/.cache/mml-tmp/<task>` (home disk), never bare `/tmp` and never the session scratchpad (it sits on the `/tmp` tmpfs, whose inode cap fills; user 2026-11-18). Big pytest, capture or trace runs point `--basetemp` / `TMPDIR` there too. Delete all of it when the task is done, and say so in the report.

**Keep your context small.** Every turn re-reads the whole session, so a big context costs on every step after it.
- Pipe build and tool output through `| tail -n 20` or `| grep`. Never page through logs.
- Read files by line range (`sed -n A,Bp`, `Read` with offset and limit), not whole.
- **Batch your lookups** (2026-11-15 usage review: one lane session opened with about 60 single greps, each re-reading 100-145k of
  context to fetch a few hundred tokens). Every tool call re-reads your whole context, so the cost of a lookup is the call, not its
  output. Before you search, list every question you have, then answer them in **one** command: several `grep -n PATTERN FILE | head -5`
  joined by `echo ---`, or one short script that prints only the answers. Three or more questions per lookup call is the aim; a
  single-question call is for a real follow-up only.
- **A hunt goes to a helper.** When finding where something lives would take more than about five searches (which file holds a table,
  where a flag is set, what a record's format is), hand it over. A Claude lane starts an `Explore` subagent with the question and
  "answer with file:line only"; a Codex lane writes one script that does the whole hunt. Only the answer enters your context.
- **Write down what you found.** A lasting answer (a format, an address, where a table lives) goes into the doc that owns it
  (`docs/key-facts.md`, the stage's playthrough doc, `docs/formats/`) in the same task, so the next task greps the doc instead of
  hunting again.
- **Route searches use `tools/pc/routesearch.py`, not a new script** (2026-11-15: the lanes held about 190 one-off sweep, climb, beam,
  score and cut scripts under `build/pc`, each written and debugged in a session's context). A sweep of leg parameters, the
  branch-before-each-hit climb, a beam over slices, ranking finished runs, listing a run's hits and cutting a press file are its
  subcommands; your part is one `SPEC.json` (the route or your own decider as the `cmd` runner, and the `score` expression). It prints
  one line per round and the best rows only; read `OUT/summary.tsv` with `head`, never whole. Its manual is its docstring
  (`sed -n 1,50p tools/pc/routesearch.py`). A search it cannot express: say which in your report, so the tool grows instead of the
  scratch pile.
- **Big functions** (user 2026-10-29): never print a whole asm file, a whole function or a whole `tools/decompile.py` or
  `tools/diff.py` output. Find the lines with `grep -n`, then read at most 120 lines at a time, one block after another. Keep notes on
  what each block does in a file under `~/.cache/mml-tmp/<task>` instead of keeping the listing in context. A raised autocompact limit does not help: a whole
  big function refills any limit (mainbig2 stalled this way on 2026-10-29).
- Read earlier reports only where your brief says, and only their summary and the part it names.
- To wait on a long job, use `run_in_background` and let it wake you. Never `until ! pgrep -f NAME`, since it matches itself.
- **Stop only your own processes** (2026-11-17: a lane's `pkill -f "[r]elease_check.py"` killed another lane's release check): kill by a
  pid you recorded when you started the run, or by a pattern that includes your own worktree path; run `pgrep -af PATTERN` first and
  check each pid's cwd (`readlink /proc/PID/cwd`). Never `pkill`/`killall` a bare tool name.
- **Farm first** (user 2026-11-01: local function-test suites slow the host). Never run `make pc-test-quick`, a full `make pc-test`,
  `make pc-san-test` or `tools/pc/functest_par.py` in the pane, nor `tools/ci_remote.sh`. Iterate with `build/pc/pc_functest --only NAME`,
  one function at a time, only your range's functions. A wider check mid-task is `make pc-test-farm 2>&1 | tail -n 3` with
  `run_in_background` (the suite runs on the farm; slow is fine). The full verdict comes from the orchestrator's lane-tip farm test.
  **Local window** (user 2026-11-01, host local time): every day 23:00–24:00, Mon–Fri 00:00–06:00, Sat–Sun 00:00–07:00. Outside it,
  never run a suite locally, even with the farm down: wait and retry the farm. Inside it, you may run `make pc-test-quick` once, and
  only when the farm can't give a verdict (a `functest_farm:` error and no `pc-functest FARM:` line) or its wait is over 2 hours; say
  so in the report. `tools/local_window.py` checks the window (exit 0 inside, 1 outside); the `-farm` targets apply the rule themselves
  (`functest_farm.py --local-in-window`: a `pc-functest LOCAL:` line naming its reason).

- Never target a farm host. The farm places jobs.

**Rule conflicts stop that part (user 2026-11-17, speedup item 5).** When a brief rule or a user ruling cannot be met (two rules contradict,
or the work can be done only by breaking one), do not commit that part: leave it out, keep going with the rest, and ask it as a question in
the report's summary (which rule, what blocks it, the choices you see). `STATUS:` stays honest: the part is named as not done, never committed
"for now" against the rule.

**Route rules: state identity (user 2026-11-17).** A re-rooted card's state line may differ from the card it replaces in **life, the save pass
and `rand_calls`** (a per-process counter of `psyq_rand` calls, never saved: `src/pc/psyq/libkernel.c`; each leg is a new process), provided
every child leg replays identically (the release check green at the tested tip). Every other field (place, Zenny, items, weapon, flags,
chapter, ...) must match; a difference there is restored or asked about, never accepted in the report.
The live stage-piece wear `pieces` may differ too (user 2026-11-19), when the saved piece bytes match and every child card replays:
`tools/statecmp.py state ... --cards OLD.mcd NEW.mcd --children RESULTS.json --card ID` checks both and allows it only then.

**Finishing a task: one farm test per lane tip (user 2026-11-10).** A task no longer runs its own farm test and no longer parks on one.
Your lane's branch stacks its tasks, so the orchestrator runs one farm test (`pc-check,pc-test-farm`) on the lane's tip, which covers
every task under it, while the reviews run. When every commit is in and the checks above have results:
1. Write the report with every check result and a line `Tested: <full sha of HEAD> (make check, make pc-check; farm test: lane tip, orchestrator)`.
2. The claims row carries no farm figures: write `farm test: lane tip (orchestrator)` where the figures went.
3. End the report with `STATUS: DONE`, run `servbot done ID --report PATH`, reply one line in the pane and stop. The review starts at once.
   If the lane-tip farm test fails, the orchestrator queues a fix task on your lane with the failing lines.
- Exception: a brief that says "this task runs its own farm test" (tooling that changes how farm tests run) keeps the old steps: write
  the report without `STATUS:`, `servbot job launch --kind command --type farmtest --arg rev=$(git rev-parse HEAD) --arg
  steps=pc-check,pc-test-farm --task ID`, `servbot park ID --job jN`, and on RESUMED add the summary lines and `STATUS: DONE`. Codex lanes
  run that `servbot job launch` outside the sandbox (inside it `~/.cache` is read-only and the job dies at once).
- A `Tested:` line that cites a farm run quotes its farm line (`pc-functest FARM: PASS (...)`, whole: it carries the group ids and the
  tested `rev`, m7-farmid1), so a review needs no separate "farm group id".
- When recording an existing farm job with `servbot job add --kind farm`, use the exact run folder printed by the submit as the job's cwd. `servbot watch` reads
  `farm ls --json` in that folder. Stagecover2's j1396 recorded the parent folder and stayed parked for an hour after the farm job failed.
- A task RESUMED from a farm test it started before this rule follows the resume note at the end of its brief.
- **Waiting on your own `make pc-san-test-farm` (or any local command that submits farm jobs):** park on the local command, never on its
  farm group. `functest_farm.py` removes its run folder at the end and reruns timeouts in new groups, so a farm-kind job on its group
  never closes (censusready1's j1514 and partstore1's j1522 stayed parked for 2 h after PASS, 2026-11-19). Recipe:
  `( nice make pc-san-test-farm > LOG 2>&1; echo $? > EXIT ) < /dev/null &` then
  `servbot job add --kind local --pid $! --exit-file EXIT --out-file LOG --task ID` and `servbot park ID --job jN`.

**The report.** Start it with a summary of at most 5 lines: what landed, what did not, any questions for the orchestrator. Then the details:
commits, figures, check results. End with `STATUS: DONE` or `STATUS: BLOCKED` (the reason on the line above), then reply one line in the pane.
Found more work? Say so in the report. The orchestrator queues it.

## Reviewer rules

Read `CLAUDE.md` and `docs/legal.md` first, then the brief. The brief gives the review tree (a scratch tree), the range, and what to check.
- Report only actionable findings, most severe first. Each one has a `file:line`, the problem and a concrete fix.
- Each finding's heading carries its severity and a class: `1. **[P2] class=rule ...`. The class is one of `docs`, `lint`, `rule`, `code`, `process`. One class per finding. `lint`: the finding is a line that one of the required lints printed, reported as it stands; it takes precedence over every other class. Otherwise the first of these that fits: `rule` (work committed against a brief rule or a ruling of the user), `code` (a defect in the change, tools and tests included), `docs` (a doc, comment or report says something wrong), `process` (queueing, dispatch, waiting, handoff).
  `tools/flowreport.py` counts the tag; the daily retro (`docs/team.md`) acts on a class seen three times in seven days.
- The review file the brief names is your only write. End it with `VERDICT: APPROVE` or `VERDICT: CHANGES REQUESTED`, then `REVIEW: DONE`.
- **Verdict (user 2026-11-24).** `VERDICT: CHANGES REQUESTED` only when a finding is P1, or P2 of class `code`, `rule`, `docs` or `process`. A review whose findings are all P3, or P2 of class `lint`, ends `VERDICT: APPROVE`: list those findings as usual, and the orchestrator carries them into the lane's next brief ("Also first").
- Never edit other files, commit, or run destructive commands.

**Lean reviews.** A review is a reading of the diff plus the lints.
- No PC test suites, no builds of your own. The brief's verdict line covers `make check`, hygiene and `pc-check`, and the orchestrator's formlint
  result where given: cite them and do not rerun them.
- For a finding that needs evidence, run that one test (`build/pc/pc_functest --only NAME`) and nothing more.
- In the review tree you may run `make expected` and `make pc` for one probe. No source mutants: say what one would show.
- Lints: `.venv/bin/python tools/extentlint.py`, `tools/xdeclcheck.py`, `tools/devicelint.py --range BASE HEAD` and `git diff --check` over the range, plus `tools/tablecheck.py --range BASE HEAD`. A `LINT`, `XDECL` or devicelint `[Dn ...]` line is a finding.
- Route and report lints (2026-11-15): `.venv/bin/python tools/routelint.py --range BASE HEAD` and `tools/reportlint.py REPORT --brief BRIEF`
  in the coder's tree. Each line they print is a finding as it stands; do not spend reading on what they check (forge disclosure in press
  headers, a route's end check, presses past the frames, the tested revision, release evidence's recorded revision, checks without a
  result line). A `[D1]` line is a prompt: judge it against the brief.
- **Fix-round report lint.** Run `tools/reportlint.py REPORT --brief BRIEF` only on the fix round's report, with the fix round's brief.
  The earlier report's review range, `Tested:` SHA and summary describe its own tip and are outside the fix-round findings.
  If a factual error in the earlier report still matters, record the correction in the fix report.
- MATCHING forms are judged by the rulings in `/home/chris/MML1/docs/lane-rules-functions.md` (moved out of "Coder rules" on 2026-11-15).
- A FAKEMATCH (user 2026-11-16, "Coder rules"): check that the marker names the real device, that its class is on the allowed list (no
  excluded UB form anywhere in the body), that the body is the FUNCTIONAL one unchanged, and that the functest is kept
  (`tools/fakematch.py --check --range BASE`). A wrong or missing class is a finding. A `ps1-split` marker (user 2026-11-19): the
  split macro is registered in the record's header or `include/ps1ops.h`, its PS1 branch is the exact access (or the left-out
  store), its PC branch defined field accesses (or the functest's value), and no hand cast or unset local is left in the body.
  A range that promotes or changes game functions: read that file first. Any other range: skip it.
- **The time box is a note (user 2026-11-17, speedup item 7).** A coder who closes a few minutes inside the brief's time box is recorded in
  the review (one line), not a finding by itself and never the reason for CHANGES REQUESTED. A required item left unfinished still is a
  finding. The state-identity rule above ("Route rules") binds reviews too: life, the save pass and `rand_calls` alone are not a finding.
- `nice -n 19`, at most 4 jobs, output through `| tail`. Reply in the pane with the review path and one line.
