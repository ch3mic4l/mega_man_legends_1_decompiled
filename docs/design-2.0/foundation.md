# 2.0 design note: the foundation (merge-up, 1.0 mode check, record types per kind)

Study only: options and a recommendation, no code. Read at `mml1-2.0` `b3b1c228bb` and `mml1-1.0` `bbc1f28b21`
(2026-12-20). The user's fixed answers: [README](README.md) and the plan of 2026-12-01 with its additions of 12-02 and
12-06. Three items of the 2.0 plan had no design: F01 (bring `mml1-2.0` up to date with 1.0), F02 (the 1.0 mode check)
and F04 (record types per object kind). One section each.

**Decided 2026-12-20; this block overrides the text below where they differ** (the answers: [README](README.md), "Answers to the
foundation questions"). F01: one merge after 1.0.1, done 2026-12-21; no daily merge-up (R2 not taken): `mml1-1.0` is frozen, only outside
pull requests go in and are merged up on demand. **F02 is dropped** (user, FOUND-Q4): no all-off replay on merges, no switch, no "Set
everything to 1.0" entry; its four tasks are not queued, and proof steps below that rest on it (F01's third proof, F04's step 5) fall away
with it. F04: K2, and every "lands on `mml1-1.0`" below now means `mml1-2.0`.

## Summary

1. **F01.** `mml1-2.0` is 5,531 commits behind `mml1-1.0` and its 19 own commits hold only the six notes in
   `docs/design-2.0/`. A trial merge is clean, and its tree is exactly 1.0's tree plus those six files. So: one merge,
   now, by the orchestrator; nothing to stage and no conflict to prove safe today. The work is in the standing rule for
   later, when 2.0 has code.
2. **The standing rule.** Each path has one owner, so "which side wins" is never a judgement: shared game source is
   1.0's, 2.0 code lives in its own directory, and the only 2.0 lines in shared files are the `PC_HOOK()` lines. 1.0 is
   merged up once a day by a job, never by hand in the main checkout, and passes the same gate as any 2.0 tip.
3. **F02 (dropped 2026-12-20, FOUND-Q4).** "All off" should be one start-up switch that sets every option to its 1.0 value through one option table,
   not the option file's defaults (some defaults are already decided to be on). The check is the existing release
   replay with RAM hashes (`tools/pc/win/release_replay.py`), comparing the 2.0 build against the 1.0 build of the
   merged-in commit instead of Windows against Linux. It runs in MJS beside the merge check. The chain alone has taken
   40 to 95 minutes of 8 cores; with the RAM capture it has not been measured, so the first capture sets the budget.
4. **F04.** A large part of it has already happened under another name: the sub-record typing family (243 tasks,
   12-05 to 12-15) took the kind types from 85 to 147. Since the user's rule of 12-19 (strict renaming only; retypes
   need the user's go) it is stopped. Recommended: do not restart the sweep. Count what is left (one census task that
   changes no source), then type a record only where a 2.0 feature has to read it or where a deferred item is already
   written down, each batch on the user's go.
5. **Size.** F01: one merge and two MJS jobs. F02: four tasks, plus fixes for whatever the first comparison finds.
   F04: one census task, then batches of about 5 to 10 tasks as approved. No PS1 byte changes anywhere.

## F01: bring `mml1-2.0` up to date with 1.0

### How it stands

| Fact | Value | How read |
|---|---|---|
| `mml1-2.0` tip | `b3b1c228bb`, 2026-12-06 23:24, equal to `origin/mml1-2.0` | `git rev-parse` |
| Behind `mml1-1.0` | 5,531 commits (325 on the first-parent line, 646 merges), 14 days | `git rev-list --count` |
| Own commits | 19: 14 `[docs]` commits and 5 merges | `git log mml1-1.0..mml1-2.0` |
| Own content | `docs/design-2.0/` only: 6 files, 1,744 lines | `git diff` merge base to tip |
| Merge base | `ee942f38f0`, the last `master` before the cutover | `git merge-base` |
| 1.0 tags | `v1.0-linux` and `v1.0-windows` are both ancestors of `mml1-2.0` | `git rev-list` |
| `docs/design-2.0/` on `mml1-1.0` | does not exist | `git ls-tree` |
| Trial merge | clean; its tree differs from `mml1-1.0`'s only by the six added notes | `git merge-tree --write-tree` |
| Changed on 1.0 since the base | 1,835 files, most under `src/pc` (727), `src/ovl` (191) and `docs/hard` (190) | `git diff --stat` |

Nothing was built or run for this note. The trial merge writes only git objects, no checkout.

### Options for the merge

- **M1. One merge now (recommended).** `git merge --no-ff mml1-1.0` on `mml1-2.0`, as the cutover did three times
  (`docs/cutover.md`, "Before", step 6). Clean today, whatever the size.
- **M2. Staged merges** (week by week, or gate by gate). This buys nothing: staging helps when conflicts have to be
  found and proved one at a time, and there are none because 2.0 has no code. It would cost one gate per stage.
- **M3. Re-create the branch** from `mml1-1.0` and pick the notes onto it. Refused: `mml1-2.0` is pushed, and replacing
  a pushed branch is a force-push (golden rule 2).

**When.** Now. Every day of waiting adds commits but no risk, since the merge stays clean while 2.0 holds only
documents. A second merge is due at the planned 1.0.1 tag (user 12-20: built at the final `mml1-1.0` tip once the
renaming is done): that tag's commit is the natural base for the first 2.0 code, because the release chain is run there
anyway and the renaming, the main source of conflicts with hook lines, is over.

### How the merge is proved

Today's merge needs no conflict proof, because there is no conflict and no 2.0 code. What it needs is small:

1. **Tree identity.** After the merge, `git diff --stat mml1-1.0 mml1-2.0` must list only `docs/design-2.0/`. Then
   every file a build or test reads is the 1.0 tip's file.
2. **One tip gate at the merge commit** in MJS (`tools/mjs/gate.py --kind tip`: `make check`, hygiene, `make pc-check`,
   the pytest set; limit 90 minutes). Golden rule 3 would exempt a documents-only difference, but this is the first gate
   ever run on a current `mml1-2.0`, and hygiene's layout rules read the documents too.
3. **A dry run of the push check** before the push: `tools/check_hygiene.py --pre-push` for
   `origin/mml1-2.0..<merge>`. The range is 5,532 commits that were pushed before under `mml1-1.0`, so it should pass;
   the cutover rehearsal stopped at exactly this check once, so it is run before the real push, not found by it.
4. **The first reference run for F02** (below), started at the same commit. It is not a condition of the merge.

From the first 2.0 code commit on, every merge to `mml1-2.0` (a lane tip or a merge-up) is proved by three things:
`make check` byte-identical (the PS1 side: a `PC_HOOK()` line compiles to nothing there), `make pc-check` and `make pc`
(the PC side: a 1.0 rename that a 2.0 file has not followed fails to compile here, so it fails closed), and the 1.0
mode check of F02 (the game's state).

### Which side wins where

One owner per path, so a conflict is settled by a rule and not by reading both sides.

| Path | Owner | In a conflict |
|---|---|---|
| `src/main`, `src/ovl`, `include`, symbol files, splat and compiler configs | 1.0 | take 1.0's text whole, then put each 2.0 `PC_HOOK()` line back at its place |
| the `PC_HOOK()` lines themselves, in those files | 2.0 | kept; if 1.0 renamed a name in the hook's arguments, the line follows the rename |
| `src/pc` as 1.0 has it, `tools/`, `tests/`, `config/` | 1.0 | take 1.0's; a 2.0 change to such a file is a small marked addition, re-applied |
| 2.0's own code directory under `src/pc/` (named by the first code task; never `mml2`) | 2.0 | none possible: 1.0 never has the path |
| `docs/design-2.0/` | 2.0 | none possible |
| the naming documents (`docs/naming/`, `docs/naming-log/`) | 1.0 | union, as `tools/orch/mergetip.sh` already does, checked by `tools/orch/docunion.py` |
| every other document (`docs/`, `CLAUDE.md`, the lane rules) | 1.0 | no tool resolves these: take 1.0's text and re-apply 2.0's addition, as a reviewed resolution; 2.0's rules go in files of their own, so this stays rare |
| the integration line of `config/branches.yaml` and Servbot's `git.base` | each branch its own | 2.0 keeps `mml1-2.0` |

Two guards make the table mechanical (one small tooling task, lands on `mml1-1.0`):

- **No 2.0 path on 1.0.** A layout rule in `tools/check_hygiene.py` refuses `docs/design-2.0/` and the 2.0 code
  directory on `mml1-1.0`.
- **No merge the wrong way.** `tools/orch/mergetip.sh` refuses, on `mml1-1.0`, a tip that has the first 2.0 commit
  `7b8067e1af` among its ancestors. Every 2.0 commit descends from it and no 1.0 commit does, so this one test enforces
  "merges go one way" for good.

### The standing rule: options

How often 1.0 is merged up, and by whom.

- **R1. After every 1.0 gate.** Smallest steps, but 1.0's first-parent line gained 325 commits in 14 days (23 a day),
  and each merge-up costs a merge check plus the 1.0 mode check: 40 to 95 minutes of 8 cores each time for the chain
  alone, more with the RAM capture (not measured, see F02).
- **R2. Once a day, by a job (recommended).** A timer job takes the pushed `origin/mml1-1.0` (pushed means
  gate-green: pushes follow gates), merges it into a scratch worktree of `mml1-2.0` and runs the 2.0 gate on that
  commit. Green: `mml1-2.0` fast-forwards. Also run on demand before a 2.0 release and when a 2.0 task needs a 1.0
  commit.
- **R3. Only when someone asks.** This is how the branch came to be 5,531 commits behind.

A merge-up that conflicts stops and wakes the orchestrator, nothing merged. The existing resolvers run first
(`tools/orch/renamemerge.py` for renames, `symmerge.py` for the symbol files, the union of the naming documents with
its `docunion.py` check, `msmerge.py` for the milestone list; whether they work with the sides this way round is for
the tooling task to prove). What they leave becomes a coder task on a
branch `mml1-2.0-mergeup-<date>`, resolved by the table above, reviewed by another provider like any diff, and merged
as an ordinary 2.0 tip. Nobody resolves a code conflict by hand in the main checkout.

2.0 lanes branch from `mml1-2.0` and their "Step 0" merges `mml1-2.0`, never `mml1-1.0` directly: 1.0 reaches a lane
only through the gated merge-up.

### Recommendation for F01

M1 now, proved by steps 1 to 4; the ownership table and the two guards; R2 from then on, with a merge-up at the 1.0.1
tag before any 2.0 code starts. Size: the merge itself is an orchestrator step with two MJS jobs; the guards are one
tooling task; the merge-up job is one tooling task (it is `mergetip.sh` with `mml1-1.0` as the "lane").

## F02: the 1.0 mode check (dropped by the user, 2026-12-20)

**Dropped (FOUND-Q4: "lets drop 1.0 mode then").** Kept as the record of the study; nothing in this section is to be built.

The plan's rule: every 2.0 feature is an option, and with all of them off `mml1-2.0` replays the 1.0 release chain (373
milestones) with the same state, checked on every merge to it.

### What exists today

| Piece | What it does | Source |
|---|---|---|
| `make release-check` (`tools/pc/release_check.py`) | replays the 373 entries of `config/release_milestones.yaml` headless and checks each entry's listed facts (stage, area, position within 16 units, HP, chapter, flags, zenny, parts) at listed passes; records the card each entry leaves (`card_sha256`) and the stages visited | `docs/commands/release.md` |
| `pc_game --ramhash FILE --checkpoints N` | writes a hash of each of the 512 pages of the game's RAM at start and at every finished CD request | `docs/pc-port.md`, "`--ramhash FILE`" |
| `tools/pc/win/release_replay.py linux`, `windows`, `compare` | runs the same 373 entries with `--checkpoints 1023 --ramhash`, then compares the two sides' hash files entry by entry, byte for byte, naming the first differing checkpoint | its source, `:61` to `:148` |
| `tools/statecmp.py` | compares state lines of two captures field by field | its header |

Measured times for the whole chain: 2,190 s in MJS at the 1.0 rehearsal (job `261202-080247-8d053f`, with `make check`
in front), and between 1,539 s and 5,649 s in other recorded runs, depending on load. Since the tag the two manifest
files and six press files changed by one line each, all in comments and evidence text (renamed symbols); no input
changed.

Two things the records show and the design must allow for:

- The Windows-against-Linux comparison of the full chain has never passed whole: 299 of 300 entries differed until
  m7-winparity1 found host stack bytes copied into game RAM, and the rerun after that fix was not made
  (`docs/pc-windows.md`, row 8). So raw RAM equality between two different programs is not yet a proven baseline.
- I found no record of a full chain run on `mml1-1.0` after the tag (the notes were searched, not every job log). The
  1.0.1 plan includes one.

### What "all off" is: options

- **A. The option file's defaults.** A fresh install is 1.0. Refused: defaults are already decided that are not 1.0
  ("Fix flicker" on with either renderer, FLICKER-Q1; the 2.0 scheme is meant to be used), and a later change of a default
  would silently change what the check proves.
- **B. A player's "1.0 mode" setting** stored in the option file, overriding the others. It works for the check, but
  it adds a second layer of state for the player (an option can show "on" and be off), and the user's list has no such
  entry.
- **C. One option table and one start-up switch (recommended).** Every 2.0 option is declared once in one table in
  the 2.0 code: its name, its values, its default and its **1.0 value**. The menu, the option file and the tests all
  read that table. A start-up switch (working name `--options-1.0`) sets every option to its 1.0 value and ignores the
  option file's option section. Three rules make it hold:
  1. A self-test walks the table and fails when an option has no 1.0 value, and a lint refuses 2.0 code that reads a
     setting from anywhere but the table. So a feature cannot exist outside the switch.
  2. The switch does not skip the hooks. Each hook runs and takes its own "option off" path, the same path a player
     gets by turning that option off. A switch that removed the 2.0 layer would prove less.
  3. Developer runs (headless, `release_check.py`, the function tests) start with the switch on unless options are
     given on the command line (`--option NAME=VALUE`). This matches today's split, where developer runs do not read
     the player's settings (`docs/playing.md:50`), and it gives each feature's own replay test its handle.

Things that are not options also have to be at their 1.0 value under the switch: the software renderer (the replay is
headless on it already), no overlay drawing, and the save extension. SAVE-Q1 makes the 2.0 build keep its own card with
2.0 data in each block's spare bytes; under the switch the check either writes no extension or compares cards with
those bytes left out. The save task picks one; the RAM comparison is not affected either way, because 2.0 keeps its
state outside the game's RAM.

### What state is compared: options

- **L1. The facts only:** `make release-check` passes 373 of 373 on `mml1-2.0` with the switch. No new tool. Weak: a
  fact list is about ten fields at chosen passes; a hook that draws one extra random number passes it.
- **L2. L1, and each entry's card and stage visits equal the 1.0 run's.** The card holds the flags, items, zenny and
  position, so this catches every saved difference. A small comparison of two `results.json` files.
- **L3. L2, and the RAM hashes equal at every checkpoint (recommended).** This is `release_replay.py` with the sides
  "1.0" and "2.0" in place of "linux" and "windows": 512 page hashes at every finished CD request of every entry. It
  is the strongest statement of "the same state" the project can already capture, and it names the first differing
  checkpoint, which is what a coder needs to find a leak.

Two gaps in L3, both for the tooling task: the comparison refuses two runs of different revisions (`compare`, `:110`),
so it needs a mode for two revisions whose replay inputs are the same; and the capture has only two kinds of
checkpoint, the start and a finished CD request (`src/pc/runtime/ramhash.h:30`), at most 1,023 an entry, so a
difference after the last CD read is seen only by L1 and L2 unless an end checkpoint is added.

**The reference** is the 1.0 build of the `mml1-1.0` commit that was merged in, not the tagged 1.0 program:
`mml1-1.0` is a living branch and a 1.0 fix may change behaviour on purpose. Its capture is made once per merged 1.0
commit and reused for every 2.0 merge until the next merge-up. Whether `mml1-1.0` still equals the tag is 1.0's own
question; the same tool answers it (two revisions of 1.0), and the first run at the 1.0.1 tag would settle it.

**Before the first 2.0 code**, the comparison must be shown to pass between two different programs built from the same
1.0 source (the normal build against the sanitizer build `build/pc-san/pc_game`, or another optimisation level). Each
difference it finds is undefined host data reaching game RAM, a 1.0 bug fixed on `mml1-1.0` as m7-winparity1 was.
Without this step the first 2.0 hook would be blamed for differences it did not cause.

### Cost and where it runs

- **One run:** the chain on the 2.0 side, 8 cores, 16 GB, a game-data job (`--game-data`). The baseline is the chain
  alone, 40 to 95 minutes in the recorded runs; none of those made the RAM capture. The capture writes its whole result
  file again, flushed and synced, at every checkpoint (`src/pc/runtime/ramhash.c:777` to `:821`), so the job with it
  is slower by an amount nobody has measured. The first capture (the proof run, task 2 below) measures it, and the
  per-merge and daily cost is fixed only then; until then request `-c 8 -m 16G -t 4h` as a limit, not as an estimate.
  The reference side costs the same once a day at most.
- **Where:** in the merge gate of `mml1-2.0`, as a second MJS job on the same candidate commit, beside the usual merge
  check (`make check`, `make pc-check`, `make pc`, the selected tests; `tools/orch/mergetip.sh`). Both green: the
  branch fast-forwards. Running the two side by side keeps the wait at the longer of the two; the merge check's own
  limit of 90 minutes stays as it is.
- **Which merges:** every lane tip and every merge-up. Batching already puts up to four ready tips behind one check
  (`automerge.batch`), so the cost is per batch. Two exemptions worth asking for: a merge whose range changes documents
  only (the test golden rule 3 uses, `covered()` in `tools/reportaudit.py`), and Windows, which is compared before a
  2.0 release and not per merge.
- **Who merges:** a second instance of the automerge service, run from a main checkout of `mml1-2.0` whose
  `config/branches.yaml` says `integration: mml1-2.0`, with its own Servbot queue. The scripts read the integration
  branch from the checkout (`tools/branches.py`), so they should need no change beyond the extra job; that is to be
  proved by the task, and until it is, the orchestrator merges 2.0 tips by the hand-merge recipe with the same two
  jobs. The push follows the 2.0 full gate, as on 1.0.

### Recommendation for F02 (not taken)

Option C for "all off", level L3 against the merged-in 1.0 commit, in the `mml1-2.0` merge gate as a second job, with
the two exemptions. Size, in tasks with a review each:

1. Tool (lands on `mml1-1.0`, changes no game behaviour): the two-revision comparison, the end checkpoint, results
   kept in the MJS job folder.
2. The different-build proof run on 1.0, which also measures the chain's time with the RAM capture on, and one fix
   task per difference found (count unknown; one is on record).
3. The option table, the switch and its self-test: the first 2.0 code, with no option in it yet.
4. The gate: the 2.0 main checkout, its queue and automerge unit, the second job, the rows in `docs/commands.md`.

## F04: record types per object kind

### What it means

The user, 2026-12-01 21:19, after the item was explained: "You can add the record type per object kind to the 2.0
plan." The item itself is `docs/PLAN.md`'s "After 1.0, do not forget" (user 2026-11-10 and 12-01): different object
kinds use the same bytes of the shared stage record (`StgRec`) differently, so casts, byte-offset accesses and
split-access macros stand in for real types. The work gives each kind its own record type, kind by kind as each is
understood, and replaces those sites with plain field accesses. It changes no PS1 byte, so it lands on `mml1-1.0` and
reaches 2.0 by the merge. The design is `docs/record-kinds.md`: a kind is the record's byte `f02`; a kind type is built
from the same region macros as `StgRec` with the kind's own fields in place of a generic region; a handler keeps its
table's `StgRec *` and casts at the access ("form 2", user 2026-11-18).

### How it stands

Counted with `git grep` at the tag and at today's `mml1-1.0`. These are text counts, not a census.

| Measure | At `v1.0-linux` | At `mml1-1.0` `bbc1f28b21` |
|---|---:|---:|
| Record types `St*Rec` with a size assertion (`PS1_LAYOUT`) | 85 | 147 (22 in shared headers, the rest in overlay files) |
| Accesses through a cast to such a type | 647 | 1,881 |
| Lines tagged `/* PS1-layout */` in game C (`src/ovl`, `src/main`) | 15,123 | 9,249 (7,576 overlay, 1,673 main; 213 files) |
| Calls of the access macros (`PS1_SET_*`, `PS1_GET_*`, `PS1_COPY_*`) | not counted | 626 in 76 files (77 of them scratchpad accesses) |

So a large part of the struct work the plan expected has been done since the tag, as the sub-record typing family:
243 task ids and 48 fix rounds in the commit subjects, merged 12-05 to 12-17, with its own lint
(`tools/subreclint.py`) and a list of the sites that need a shared-header member
(`docs/hard/subrec-shared-carries.md`). The largest remainders by overlay are st05 (641 lines), st00 (561), st09 (537),
st0b (527), st1a (507) and st1d (506).

What the counts do not say: how many kinds there are, and how many of the 9,249 lines are a kind's own fields. Many are
not: a word read over two head fields, `PL_WORK`, another record's bytes or a script's bytes are outside what a kind
type can fix (`docs/record-kinds.md`, "Reach"). The existing census tool `tools/recviews.py` counts only FUNCTIONAL
bodies, and those are settled now, so no tool counts the remainder by kind.

### The rule since 2026-12-19

`docs/lane-rules-promotion.md` [P20c], the user: "I want a strict renaming only policy from here on out. We have
already settled the code." Naming work changes identifiers and comments only; a retype, a struct split or merge, a
width or layout change needs the user's go, and such items are listed as "Deferred (not naming)". Three are on record
in the field-rename reports: the `StgScriptCurB` split, the `TitleCtl` and `SceneRec` merge, and the eight transform
words of st1a.

So F04 is not naming work and cannot ride on it. It is its own retype project, and it starts only on the user's word.

### Options

- **K1. Close it as done.** The types that exist stay; the remaining tagged sites stay as they are, each already
  marked and byte-identical. Costs nothing. The 2.0 features that read records do so through whatever exists.
- **K2. Typed on demand, after a census (recommended).** One census task first (below). Then a record is typed only
  when (a) a 2.0 feature's design names it as something the feature must read (the interpolated drawing of GPU-Q5
  reads positions and bones; the save refusal list may read boss records; run-and-shoot reads the player's), or (b) it is
  one of the deferred items already written down. Each batch is a short list the user approves.
- **K3. Finish the sweep:** every kind in every overlay. At the family's own rate (5,874 lines in 243 tasks, about 24
  a task) the 9,249 lines are a ceiling of about 380 tasks; the real number is lower by however many lines are not
  kind fields. Every one of those commits touches shared game C that 2.0 hook lines also sit in, so the sweep would be
  the main source of merge-up conflicts for as long as it ran.

### Proof for each step

Every step of K2 or K3 is one kind in one overlay file, or one shared-header member with all its users, and carries:

1. `make check` byte-identical at each commit (the commit gate), and `make pc-check`.
2. `tools/subreclint.py --range` on the built object: each new field's sign and width agree with the load and store
   opcodes, a replaced raw view keeps its signedness, and a new field has loads in two distinct functions.
3. The kind's evidence in `docs/record-kinds.md`, as the kinds there have it: the table entry that dispatches it, every
   handler of the kind read, and the pool slot size against the type's extent. `PS1_LAYOUT` and offset assertions in
   the header. `tools/tablecheck.py` clean (handlers keep `StgRec *`).
4. The full [P7]/[P20] check for a FAKEMATCH or baseline body it touches; the rename shortcut of [P20b] does not apply
   to a retype. Function tests kept.
5. Per batch: the PC game's state unchanged, shown by F02's two-revision comparison run on `mml1-1.0` before and after
   the batch. `make check` proves the PS1 side only; this is the PC side's proof and it reuses the F02 tool.

### Order and size

1. **Census** (one task, a tool and a document, no source change, so it needs no retype go): per overlay and kind, the
   handlers, the remaining tagged and macro sites, and for each site whether it is a kind field, a shared-head pair,
   another record or a script. It runs in MJS because resolving kinds reads the built overlays.
2. **The deferred items** (3 known; about 3 to 5 tasks): they are already analysed.
3. **Shared-header members** from `docs/hard/subrec-shared-carries.md`: one coder at a time owns
   `include/ovl/stgrec.h`, since every overlay includes it.
4. **Records a 2.0 feature reads,** in the order the features are built. Each feature's first task names them.
5. Overlay-only kinds beyond that only under K3: one overlay file per task, in parallel, largest remainder first.

Under K2 the size is the census, then batches of roughly 5 to 10 tasks; the total is known after the census and the
feature designs, and I would expect tens of tasks, not hundreds.

### Recommendation for F04

K2. The reason to type a record now is that 2.0 code must read it by name; the reason not to sweep is that every
function already has its final tier, the user has said the code is settled, and a sweep would collide with 2.0's hook
lines on every merge-up. The dashboard should show F04 as "partly done, stopped 12-19, waiting for the user's go", not
as planned work with no design.

## Recommendation, in order

1. Merge `mml1-1.0` into `mml1-2.0` now (F01, M1) and run the tip gate and the push dry run.
2. Queue the two F01 tooling tasks (guards; the daily merge-up) and F02 task 1 (the comparison tool), all on
   `mml1-1.0`.
3. At the 1.0.1 tag: merge up again, make the first reference capture, and run the different-build proof (F02 task 2).
4. Then the option table and switch (F02 task 3) as the first 2.0 code, and the 2.0 gate (task 4). No feature code
   merges before the gate exists.
5. F04: the census task when a coder is free; nothing else until the user answers FOUND-Q7.

## Evidence

Read-only, in a worktree at `mml1-2.0` `b3b1c228bb`, with `mml1-1.0` at `bbc1f28b21` read through git. No build, test
or MJS job was run; every number is a git or text count, or is quoted from a project record.

- F01: `git rev-list --count mml1-2.0..mml1-1.0` (5,531; `--first-parent` 325; `--merges` 646) and the reverse (19);
  `git log mml1-1.0..mml1-2.0`; `git merge-base`; `git diff --stat ee942f38f0 mml1-2.0` (6 files, 1,744 lines);
  `git merge-tree --write-tree mml1-2.0 mml1-1.0` (clean, tree `5363878e71`) and that tree against `mml1-1.0`'s (six
  files added, nothing else); `git rev-list --count mml1-2.0..v1.0-linux` (0); `docs/cutover.md`;
  `tools/orch/mergetip.sh` (head), `tools/orch/renamemerge.py` (header), `config/branches.yaml`, `config/orch.yaml`,
  `docs/mjs.md` ("Merges and gates").
- F02: `docs/commands/release.md` (the `make release-check` and `release_replay.py` rows);
  `tools/pc/win/release_replay.py` read in full; `tools/statecmp.py` (header); `src/pc/game/pc_main.c:836` to `:870`
  (the hash options) and its three `take_checkpoint` sites; `src/pc/runtime/ramhash.h:27` to `:32`; `docs/pc-port/pc-game-start-up.md`
  ("`--ramhash FILE`"); `docs/pc-windows.md` row 8; `docs/playing.md:50`, `:122`
  to `:174`; the key census of `config/release_milestones.yaml` (373 entries) and `config/release_charged.yaml` (66);
  the recorded `release-check: PASS (373/373 ...; N s wall)` lines in `docs/` and the task reports;
  `docs/release-audit-1.0.md:172`; `git diff --stat v1.0-linux mml1-1.0` on the manifest and press files.
- F04: the plan file's section "Added by the user, about 21:35 [real time 21:19]"; `docs/PLAN.md:426`;
  `docs/record-kinds.md` read in full; `docs/lane-rules-promotion.md` [P20] to [P20c]; the user's answers of 12-19
  (RENAMEFM-Q1, RETYPE-Q1); `git grep` counts at `v1.0-linux` and `mml1-1.0` for `PS1_LAYOUT(St*Rec`, casts to those
  types, `PS1-layout` lines by directory and overlay, and `PS1_SET_`/`PS1_GET_` calls; the sub-record task ids in
  `git log --since=2026-12-01` subjects; `tools/subreclint.py` and `tools/recviews.py` (headers);
  `docs/hard/subrec-shared-carries.md` (head); the "Deferred (not naming)" sections of the field-rename reports.
- Not checked: how many object kinds exist and how the remaining sites split by kind (needs the census); how long the
  chain takes with the RAM capture on; whether the merge resolvers and the automerge service run unchanged from a 2.0
  checkout; whether the chain is green on today's `mml1-1.0`; whether a card's bytes are the same from run to run of
  one program (the comparison of level L2 assumes it); the rate of first reviews that asked for changes in the
  sub-record family (the 48 fix rounds are from commit subjects only).

## Questions for the user (all answered 2026-12-20: README, "Answers to the foundation questions")

1. **FOUND-Q1 (F01): merge 1.0 into `mml1-2.0` now, in one merge, and again at the 1.0.1 tag?** Recommended: yes. The
   merge is clean and the result is 1.0's tree plus the six notes.
2. **FOUND-Q2 (F01): may `mml1-2.0` be pushed after each of its green gates, as `mml1-1.0` is?** Golden rule 2 names
   only `mml1-1.0`. Recommended: yes, the same rule for both; never forced.
3. **FOUND-Q3 (F01): how often is 1.0 merged up?** Recommended: once a day by a job, and on demand; a conflict stops
   it and becomes a reviewed task. (The other choices: after every 1.0 gate, about 23 a day; or only when asked.)
4. **FOUND-Q4 (F02): what is "all off"?** Recommended: one start-up switch that sets every option to its 1.0 value
   from one option table, used by every check; not the option file's defaults. Also asked: do you want a menu entry
   "Set everything to 1.0" for players? Recommended: yes, as an action that changes the visible options, not as a
   hidden mode.
5. **FOUND-Q5 (F02): how strict is "the same state"?** Recommended: the strictest the project can already capture:
   the release facts, each entry's card, and the RAM hashes at every CD read, against the 1.0 build of the commit that
   was merged in.
6. **FOUND-Q6 (F02): two exemptions from "every merge".** A merge that changes documents only skips the check, and
   Windows is compared before a 2.0 release, not per merge. Recommended: yes to both.
7. **FOUND-Q7 (F04): record types per kind after your renaming-only rule.** Much of it is done (85 to 147 kind types
   since the tag) and it is stopped. Choose: (a) a census now, then type a record only where a 2.0 feature must read
   it or a deferred item is already written down, each batch on your go; (b) close it as done; (c) restart the full
   sweep (a ceiling of about 380 tasks). Recommended: (a).
