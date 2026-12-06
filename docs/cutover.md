# The branch cutover after 1.0

After the 1.0 tags (`v1.0-linux`, `v1.0-windows`, released 2026-12-05), `master`'s content moves to a new branch `mml1-1.0`
and `master` becomes a documentation-only branch. The tool is `tools/orch/cutover.py` (`docs/commands.md` has its row); this
page is the procedure. Prepared by m7-cutprep1; the orchestrator runs it, the user runs the remote phase's go.

## The user's decisions (2026-12-01, 20:45 to 21:42 PST, and 12-05 23:1x)

| Decision | What it means here |
|---|---|
| The move happens right after the 1.0 tag | planned for 2026-12-06, after m7-cutprep1 merges |
| `mml1-1.0` holds everything `master` holds, with its whole history, and stays a living branch | created at master's tip, same commit ids; the 1.0 tags sit on it |
| `master` gets a fresh history: README (the project, each release, a branch table), the license, the legal note | a parentless commit of the draft branch's tree; git refuses an accidental merge with a code branch |
| `mml1-2.0` is the only 2.0 branch; merges go one way, `mml1-1.0` into `mml1-2.0` | pushed as is; no OS branches |
| No force-push (golden rule 2) | the remote route: push `mml1-1.0`, make it GitHub's default, delete the remote `master`, push the new `master`, make it the default again |
| **Hard precondition:** no branch is renamed, replaced, deleted or pushed until a whole-repository backup exists in two places and has been checked | `--local` and `--remote` refuse without the record's passed backup |
| Backup copy 2 on chris-compiler, in chris's home over `ssh chris@192.168.0.108`, not `/mjs` | `--copy2-host`, `--copy2-path` (default `~/mml1-backups`); `chmod -R a-w` and sha256 compared there |
| "Go with your recommendations on the cut over prep" (CUT-Q1, 12-05 23:1x) | this tool, this page and the draft |

A git backup does not hold what git does not track: `.team/`, `HANDOFF.md`, `config/local/`, the disc and extracted data. The
cutover touches none of them; every lane must be committed and clean so nothing lives only in a worktree.

## Before

1. Every lane task finished or parked off its worktree; every lane worktree committed and clean (`git status --porcelain` empty,
   untracked files too), no merge, rebase or cherry-pick open. The preflight checks this and names each offender.
2. No running or parked Servbot code task (`servbot ls --json`, role `code`); stop the dispatcher's new work.
3. Stop the orchestrator's merge services for the duration (automerge, wake timers, the gate) so `master` does not move.
4. `master` pushed: equal to the remote's (`git ls-remote`). The preflight refuses otherwise.
5. The draft `mml1-docs-draft` reviewed (README, LICENSE, LEGAL.md, banner). The preflight checks it holds `README.md` and
   `LICENSE` and no code path (`src/`, `tools/`, `config/`, `asm/`, ...).
6. **`mml1-2.0` merged up from `master`** (`git merge --no-ff master` on `mml1-2.0`, the usual one-way merge). Its base predates
   pubaudit1 (`6cb71b84dd`, 2026-12-02), so its tip still tracks `.team/m7-stgfam5plus5fix-r1-report.md` and
   `.team/m7-stgfam5plus5fix-r1-old-name-grep-after.txt`, and the pre-push hook refuses to push it (the rehearsal stopped there).
   The preflight runs the repository's own `tools/check_hygiene.py --pre-push` on the three pushes the remote phase makes
   (`mml1-1.0`, `mml1-2.0`, the docs draft, each as a new remote branch) and names any file it would refuse.
7. Run every phase once as a dry run (no `--execute`): read-only checks run, the rest is printed.

## Phase 1: backup (`--backup`)

```sh
cd ~/MML1
python3 tools/orch/cutover.py --backup --record ~/mml1-backups/cutover-record.json            # dry run
python3 tools/orch/cutover.py --backup --record ~/mml1-backups/cutover-record.json --execute
```

`git bundle create --all` into `~/mml1-backups/cutover-STAMP/` (outside the repository and every worktree), `git bundle verify`,
a throwaway `git clone --mirror` of the bundle whose every ref equals the live repository's (`master`, `mml1-2.0` and both tags
by name, then all refs), sha256 (`.sha256` file and `refs.json` beside the bundle), copy 1 read-only, then copy 2 to
chris-compiler by `ssh`/`scp`, `chmod -R a-w` and sha256 compared there. The record keeps the paths, the sha256 and the checked
ids.

**Then stop and show the user** the two locations, the sha256 and the checked ids, with the remaining steps (plan section 3.4).

## Phase 2: local (`--local`)

```sh
python3 tools/orch/cutover.py --local --record ~/mml1-backups/cutover-record.json --execute
```

1. `master` must still be the backed-up commit.
2. `git branch mml1-1.0 <master>`; the integration checkout (`~/MML1`) switches to it (same commit, nothing changes on disk).
3. On `mml1-1.0`, one commit: `config/branches.yaml` `integration: mml1-1.0`, then `tools/branches.py servbot-sync` sets
   Servbot's `git.base` (and `servbot-check` passes). Hooks run; nothing is bypassed.
4. Each other worktree's branch, HEAD and merge base with `mml1-1.0` go into the record. A lane's next Step 0 is
   `git merge --no-ff mml1-1.0` **by name**: its own `config/branches.yaml` says `master` until that merge brings the flip.
5. `master` is pointed (`git update-ref`, with the old value as a guard) at a new parentless commit holding `mml1-docs-draft`'s
   tree. Nothing is lost: the old `master` commit is `mml1-1.0~1` and is in the backup.

Afterwards: `make check` in MJS at the new `mml1-1.0` tip before anything merges; restart the services. Servbot picks up the new
`git.base` on its next config read.

## Phase 3: remote (`--remote`, the user's go)

```sh
python3 tools/orch/cutover.py --remote --record ~/mml1-backups/cutover-record.json            # dry run, show the user
python3 tools/orch/cutover.py --remote --record ~/mml1-backups/cutover-record.json --execute  # on the user's word
```

Refuses unless the record holds a passed backup and a done `--local`, unless `origin/master` is still the backed-up commit,
and unless the local `master` is still the recorded docs commit and the local `mml1-1.0` still the recorded flip commit (a
branch moved since `--local` stops the run before any push, delete or default-branch change). Every push sends those
validated commit ids, never a branch name resolved later: `git push origin FLIP:refs/heads/mml1-1.0 V2:refs/heads/mml1-2.0`
(upstreams then set); default branch `mml1-1.0` (`gh api -X PATCH repos/{owner}/{repo} -f default_branch=mml1-1.0`; GitHub
refuses to delete the default branch); `git push origin --delete master`; `git push origin DOCS:refs/heads/master` (the
docs commit, a new branch on the remote, so no force); default back to `master`; `git ls-remote` shows the three branches at
those ids. The record's folder is created on the first `--execute` (a write error stops the run like a failed step). Any force-push refspec is refused in code. GitHub releases hang on tags, which do not move. Before
the go, check GitHub for branch protection on `master` and open pull requests against it (deleting the branch closes them).

## Rerunning and stopping

Every step prints before it runs, stops the run at the first failure and is written to the record with its result. A rerun of
a phase sees the steps already done (e.g. `mml1-1.0` at the right commit, `master` already the docs commit, the remote already
holding a branch) and goes on; `--backup` always takes a new, separate backup.

## Rollback

From the bundle (copy 1, or copy 2 after checking its sha256 against the `.sha256` file):

```sh
git bundle verify ~/mml1-backups/cutover-STAMP/mml1-STAMP.bundle
git fetch ~/mml1-backups/cutover-STAMP/mml1-STAMP.bundle 'refs/heads/*:refs/restore/*'   # look before you move anything
git update-ref refs/heads/master refs/restore/master                                     # local master back
git -C ~/MML1 switch master                                                               # then the integration checkout
```

`refs.json` beside the bundle lists every ref's id at backup time. On the remote, the old `master` is restored by pushing it
again as a new branch after deleting the docs one (the same no-force route: default to `mml1-1.0`, delete, push, default
back). Delete `refs/restore/*` when done.

## Rehearsal

m7-cutprep1 ran the whole tool against copies: a mirror clone of the repository (with the task's tip as `master`), a local bare
repository as `origin`, `--gh-stub` standing for GitHub's default branch, `--copy2-dir` for chris-compiler and
`--servbot-json` with an empty task list. Its transcript is in the task report. `tests/test_cutover.py` repeats it on invented
repositories (and the refusals: a dirty worktree, an open merge, a parked code task, an unpushed `master`, a draft with code,
no backup, a moved remote `master`, a force-push refspec, a branch tip the pre-push hook refuses).

## Files that still say `master` (inventory, m7-cutprep1)

Every tracked tool reads the branch from `config/branches.yaml` (`tests/test_branches.py` fails on an operational `master`
literal in `tools/`; `tests/test_branches_servbot.py` on a Servbot `git.base` that differs). What remains:

- **Prose** in `CLAUDE.md` (golden rule 2: "`master` tracks `origin/master`", "on master only"), `docs/lane-rules*.md`,
  `docs/team.md`, `docs/mjs.md`, comments and docstrings: they mean the integration branch (`docs/lane-rules.md`, "Integration
  branch"). CLAUDE.md's golden rule 2 and the session start line should name `mml1-1.0` in a docs commit right after the flip.
- **The orchestrator's local scripts** (`.team/orch/`, untracked): `cycle.sh` (`git log ... master --grep teamintact1`),
  `jevloop.py` (`git rev-parse --short master`), `mergetip.sh` (old copy; the tracked `tools/orch/mergetip.sh` reads the setting)
  and the `.md` notes. The orchestrator changes those.
- **Servbot itself** (`~/servbot`) needs no change: `lanegit.base_ref` uses `git.base`, which the flip sets.
