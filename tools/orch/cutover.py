#!/usr/bin/env python3
"""The branch cutover after the 1.0 tag (m7-cutprep1; procedure and the user's decisions: docs/cutover.md).

    cutover.py [--backup] [--local] [--remote] [--execute] --record FILE [options]

The integration branch's content moves to a new branch NEW (`mml1-1.0`, whole history); the old integration branch's name
(OLD, today `master`) becomes a documentation-only branch on a fresh history built from a draft branch (`mml1-docs-draft`).
Three phases, each chosen by its flag, run in this order (one run may name several):

  --backup  preflight, then the user's duty B backup: `git bundle create --all` outside the repository and every worktree,
            `git bundle verify`, a throwaway mirror clone of the bundle whose refs must equal the live ones (OLD, the 2.0
            branch and the 1.0 tags by name, then every ref), sha256; copy 1 and copy 2 (scp to chris-compiler, or
            --copy2-dir for a rehearsal) set read-only and their sha256 compared.
  --local   needs a passed backup in the record and OLD still at the backed-up commit. Creates NEW at OLD's tip, switches
            the integration checkout to NEW, commits config/branches.yaml (and Servbot's git.base, via tools/branches.py
            servbot-sync) set to NEW on NEW, notes each lane worktree's base for its next `git merge --no-ff NEW`, then
            points OLD at a parentless commit holding the draft's tree.
  --remote  needs a passed backup and a done --local in the record, and the remote OLD still at the backed-up commit.
            Pushes NEW and the 2.0 branch, makes NEW the default branch, deletes the remote OLD, pushes the new OLD, makes
            OLD the default again. No step force-pushes (golden rule 2).

Without --execute nothing changes: read-only checks (preflight) run, every other step is printed only. With --execute every
step is printed before it runs and the run stops at the first failure. The record (JSON, outside the repository and every
worktree) keeps each step's result and what a later phase needs (OLD, the backed-up commit ids, the orphan commit).

Rehearsal options (docs/cutover.md, "Rehearsal"): --copy2-dir DIR (copy 2 to a local folder, no ssh), --gh-stub BARE (the
default-branch calls set BARE's HEAD instead of calling GitHub), --servbot-json FILE (the task list instead of `servbot ls`).
Exit 0 = every chosen phase passed (or was printed), 1 = a step failed, 2 = usage.
"""
import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import gitrec  # noqa: E402
from branches import integration_branch  # noqa: E402

NEW = "mml1-1.0"
V2 = "mml1-2.0"
TAGS = ("v1.0-linux", "v1.0-windows")
DOCS_FROM = "mml1-docs-draft"
COPY2_HOST = "chris@192.168.0.108"          # chris-compiler (user 12-01 21:53: "yes use chris-compiler for the backup")
COPY2_PATH = "mml1-backups"                  # in chris's home there; never under /mjs (every MJS job mounts it)
DOCS_REQUIRED = ("README.md", "LICENSE")
DOCS_FORBIDDEN = ("src/", "include/", "tools/", "asm/", "config/", "assets/", "extract/", "disks/", "expected/", "bin/")


class StepFailed(Exception):
    pass


def git(repo, *args, check=True, input=None):
    p = subprocess.run(["git", "-C", str(repo), *args], capture_output=True, text=True, input=input,
                       stdin=None if input is not None else subprocess.DEVNULL)
    if check and p.returncode != 0:
        raise StepFailed(f"git {' '.join(args)}: exit {p.returncode}: {p.stderr.strip()[-400:]}")
    return p.stdout


def ref_sha(repo, ref):
    out = git(repo, "rev-parse", "-q", "--verify", f"{ref}^{{commit}}", check=False).strip()
    return out or None


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def inside(path, roots):
    p = Path(path).resolve()
    return next((r for r in roots if p == r or r in p.parents), None)


def worktrees(repo):
    """[{path, head, branch}] from `git worktree list --porcelain` (branch without refs/heads/, None when detached)."""
    out, cur = [], None
    for line in git(repo, "worktree", "list", "--porcelain").splitlines() + [""]:
        if line.startswith("worktree "):
            cur = {"path": line[9:], "head": None, "branch": None, "bare": False, "prunable": False}
        elif cur is not None and line.startswith("HEAD "):
            cur["head"] = line[5:]
        elif cur is not None and line.startswith("branch "):
            cur["branch"] = line[7:].removeprefix("refs/heads/")
        elif cur is not None and line == "bare":
            cur["bare"] = True
        elif cur is not None and line.startswith("prunable"):
            cur["prunable"] = True
        elif line == "" and cur is not None:
            out.append(cur)
            cur = None
    return out


def all_refs(repo):
    return dict(reversed(l.split(" ", 1)) for l in git(repo, "for-each-ref", "--format=%(objectname) %(refname)").splitlines())


def remote_heads(repo, remote):
    """{name: sha} of the remote's branches (git ls-remote: read-only)."""
    out = git(repo, "ls-remote", "--heads", remote)
    return {r.removeprefix("refs/heads/"): s for s, r in gitrec.remote_refs(out)}


class Cutover:
    def __init__(self, a):
        self.a = a
        self.execute = a.execute
        self.repo = Path(a.repo).resolve()
        self.record_path = Path(a.record).resolve() if a.record else None
        self.record = {"version": 1, "steps": []}
        if self.record_path and self.record_path.exists():
            self.record = json.loads(self.record_path.read_text())
        self.old = self.record.get("old") or a.old or integration_branch()
        self.record["old"] = self.old
        self.record.setdefault("repo", str(self.repo))

    # -- output and record --------------------------------------------------------------------------------------------
    def save(self):
        """Write the record; a write error (OSError) stops the run like a failed step (cutprep1 review P2 #2)."""
        if self.execute and self.record_path:
            tmp = self.record_path.with_suffix(".tmp")
            try:
                tmp.write_text(json.dumps(self.record, indent=2, sort_keys=True) + "\n")
                tmp.replace(self.record_path)
            except OSError as e:
                raise StepFailed(f"cannot write the record {self.record_path}: {e}")

    def prepare_record(self):
        """After check_outside: create the record's parent folder before the first recorded step (the documented first run
        names ~/mml1-backups/cutover-record.json before the backup step creates ~/mml1-backups; cutprep1 review P2 #2)."""
        if self.execute and self.record_path:
            try:
                self.record_path.parent.mkdir(parents=True, exist_ok=True)
            except OSError as e:
                raise StepFailed(f"cannot create the record folder {self.record_path.parent}: {e}")

    def step(self, phase, name, show, fn, mutating=True):
        """Print the step, then run it (a read-only step runs in a dry run too). fn() returns a short result text."""
        tag = "RUN " if (self.execute or not mutating) else "DRY "
        print(f"[{phase}] {tag}{name}: {show}", flush=True)
        if mutating and not self.execute:
            return None
        entry = {"phase": phase, "step": name, "show": show,
                 "time": datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds")}
        try:
            result = fn()
        except (StepFailed, OSError, subprocess.SubprocessError, ValueError, KeyError) as e:
            entry.update(ok=False, result=str(e))
            self.record["steps"].append(entry)
            self.save()
            print(f"[{phase}]      FAIL: {e}", flush=True)
            raise StepFailed(f"{phase}/{name}: {e}")
        entry.update(ok=True, result=result)
        self.record["steps"].append(entry)
        self.save()
        print(f"[{phase}]      ok: {result}", flush=True)
        return result

    def run(self, cwd, argv, input=None):
        """Run a non-git command; StepFailed on a non-zero exit. Returns stdout."""
        env = {k: v for k, v in os.environ.items() if k != "MML_INTEGRATION_BRANCH"}   # the checkout's own branches.yaml decides
        p = subprocess.run(argv, cwd=cwd, capture_output=True, text=True, input=input,
                           stdin=None if input is not None else subprocess.DEVNULL, env=env)
        if p.returncode != 0:
            raise StepFailed(f"{shlex.join(argv)}: exit {p.returncode}: {(p.stderr or p.stdout).strip()[-400:]}")
        return p.stdout

    # -- preflight ---------------------------------------------------------------------------------------------------------
    def wt_roots(self):
        return [Path(w["path"]).resolve() for w in worktrees(self.repo)]

    def check_outside(self, path, what):
        hit = inside(path, self.wt_roots())
        if hit:
            raise StepFailed(f"{what} {path} is inside the repository or worktree {hit}")

    def preflight_worktrees(self):
        bad = []
        for w in worktrees(self.repo):
            if w["bare"]:
                continue
            if w["prunable"] or not Path(w["path"]).is_dir():
                bad.append(f"{w['path']}: missing (git worktree prune?)")
                continue
            status = git(w["path"], "status", "--porcelain").splitlines()
            if status:
                bad.append(f"{w['path']} ({w['branch']}): not clean: {', '.join(s[3:] for s in status[:5])}"
                           + (f" (+{len(status) - 5})" if len(status) > 5 else ""))
            for marker in ("MERGE_HEAD", "REBASE_HEAD", "CHERRY_PICK_HEAD", "REVERT_HEAD", "rebase-merge", "rebase-apply"):
                if Path(git(w["path"], "rev-parse", "--path-format=absolute", "--git-path", marker).strip()).exists():
                    bad.append(f"{w['path']} ({w['branch']}): {marker} present")
        if bad:
            raise StepFailed("; ".join(bad))
        return f"{len(worktrees(self.repo))} worktree(s) committed and clean, no merge/rebase/cherry-pick open"

    def preflight_servbot(self):
        if self.a.servbot_json:
            tasks = json.loads(Path(self.a.servbot_json).read_text())
        else:
            tasks = json.loads(self.run(self.repo, ["servbot", "ls", "--json"]))
        busy = [f"{t.get('id')} ({t.get('state')})" for t in tasks
                if t.get("role") == "code" and t.get("state") in ("running", "parked")]
        if busy:
            raise StepFailed(f"Servbot code task(s) running or parked: {', '.join(busy)}")
        return f"no running or parked Servbot code task ({len(tasks)} listed)"

    def preflight_refs(self):
        old_sha = ref_sha(self.repo, f"refs/heads/{self.old}")
        if not old_sha:
            raise StepFailed(f"no local branch {self.old}")
        if self.old == NEW:
            raise StepFailed(f"the integration branch is already {NEW}")
        missing = [r for r in (f"refs/heads/{V2}", *(f"refs/tags/{t}" for t in TAGS)) if not ref_sha(self.repo, r)]
        if missing:
            raise StepFailed(f"missing: {', '.join(missing)}")
        new_sha = ref_sha(self.repo, f"refs/heads/{NEW}")
        if new_sha and new_sha != old_sha and not self.record.get("local", {}).get("new"):
            raise StepFailed(f"{NEW} already exists at {new_sha[:10]}, not at {self.old} {old_sha[:10]}")
        heads = remote_heads(self.repo, self.a.remote_name)
        if heads.get(self.old) != old_sha:
            raise StepFailed(f"{self.old} {old_sha[:10]} != {self.a.remote_name}/{self.old} {str(heads.get(self.old))[:10]} "
                             "(push or fetch first)")
        return f"{self.old} = {self.a.remote_name}/{self.old} = {old_sha[:10]}; {V2}, {', '.join(TAGS)} present; {NEW} free"

    def preflight_docs(self):
        sha = ref_sha(self.repo, self.a.docs_from)
        if not sha:
            raise StepFailed(f"no docs draft {self.a.docs_from}")
        files = git(self.repo, "ls-tree", "-r", "--name-only", sha).splitlines()
        missing = [f for f in DOCS_REQUIRED if f not in files]
        code = [f for f in files if f.startswith(DOCS_FORBIDDEN)]
        if missing or code:
            raise StepFailed(f"docs draft {self.a.docs_from}: missing {missing}, code paths {code[:5]}")
        return f"{self.a.docs_from} {sha[:10]}: {len(files)} file(s), {', '.join(DOCS_REQUIRED)} present, no code path"

    def preflight_push_hygiene(self, docs_sha=None, new_sha=None, v2_sha=None):
        """The repository's own pre-push hook (tools/check_hygiene.py --pre-push) on the pushes --remote will make, each as a
        new remote branch: content rules on every commit the remote lacks, layout rules on each tip. The rehearsal found
        mml1-2.0's tip tracking two .team/ files that master untracked after mml1-2.0 branched (pubaudit1, 6cb71b84dd)."""
        new = new_sha or ref_sha(self.repo, f"refs/heads/{NEW}") or ref_sha(self.repo, f"refs/heads/{self.old}")
        pushes = {NEW: new, V2: v2_sha or ref_sha(self.repo, f"refs/heads/{V2}"),
                  self.old: docs_sha or ref_sha(self.repo, self.a.docs_from)}
        lines = "".join(f"refs/heads/{b} {s} refs/heads/{b} {'0' * 40}\n" for b, s in pushes.items())
        try:
            self.run(self.repo, [sys.executable, "tools/check_hygiene.py", "--pre-push"], input=lines)
        except StepFailed as e:
            raise StepFailed(f"the pre-push hook would refuse ({', '.join(pushes)}): {e}. A tip tracking .team/ files: merge "
                             f"{self.old} (or {NEW}) into it first, it untracked them")
        return f"pre-push hygiene passes for {', '.join(f'{b} {str(s)[:10]}' for b, s in pushes.items())}"

    def preflight(self, phase):
        self.step(phase, "preflight worktrees", "git worktree list; git status --porcelain + merge markers in each",
                  self.preflight_worktrees, mutating=False)
        self.step(phase, "preflight servbot", self.a.servbot_json or "servbot ls --json (role code, running/parked)",
                  self.preflight_servbot, mutating=False)
        if phase == "backup":
            self.step(phase, "preflight refs", f"{self.old} == {self.a.remote_name}/{self.old} (ls-remote); {V2}, tags present",
                      self.preflight_refs, mutating=False)
            self.step(phase, "preflight docs draft", f"git ls-tree {self.a.docs_from}", self.preflight_docs, mutating=False)
            self.step(phase, "preflight push hygiene", f"tools/check_hygiene.py --pre-push for {NEW}, {V2}, {self.a.docs_from}",
                      self.preflight_push_hygiene, mutating=False)

    # -- phase (b): backup -------------------------------------------------------------------------------------------------
    def backup(self):
        self.preflight("backup")
        stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
        out_dir = Path(self.a.backup_dir).expanduser().resolve() / f"cutover-{stamp}"
        bundle = out_dir / f"mml1-{stamp}.bundle"
        info = {"dir": str(out_dir), "bundle": str(bundle), "time": stamp, "passed": False}

        def place():
            self.check_outside(out_dir, "copy 1")
            if self.record_path:
                self.check_outside(self.record_path, "record")
            out_dir.mkdir(parents=True)
            return str(out_dir)
        self.step("backup", "copy 1 folder", f"mkdir {out_dir} (outside the repository and every worktree)", place)

        def create():
            info["refs"] = all_refs(self.repo)
            git(self.repo, "bundle", "create", str(bundle), "--all")
            return f"{bundle} ({bundle.stat().st_size} bytes, {len(info['refs'])} refs)"
        self.step("backup", "bundle", f"git bundle create {bundle} --all", create)

        def verify():
            out = subprocess.run(["git", "-C", str(self.repo), "bundle", "verify", str(bundle)],
                                 capture_output=True, text=True, stdin=subprocess.DEVNULL)
            text = (out.stdout + out.stderr).strip()
            if out.returncode != 0 or "is okay" not in text:
                raise StepFailed(f"bundle verify: exit {out.returncode}: {text[-300:]}")
            info["verify"] = text.splitlines()[-1]
            return info["verify"]
        self.step("backup", "bundle verify", f"git bundle verify {bundle}", verify)

        def clone_check():
            with tempfile.TemporaryDirectory(dir=out_dir.parent, prefix=".cutover-clone-") as tmp:
                clone = Path(tmp) / "clone.git"
                subprocess.run(["git", "clone", "-q", "--mirror", str(bundle), str(clone)], check=True,
                               capture_output=True, stdin=subprocess.DEVNULL)
                got = all_refs(clone)
            want = info["refs"]
            named = {f"refs/heads/{self.old}", f"refs/heads/{V2}", *(f"refs/tags/{t}" for t in TAGS)}
            bad = sorted(r for r in named if got.get(r) != want.get(r) or r not in want)
            diff = sorted(r for r in set(want) | set(got) if got.get(r) != want.get(r))
            if bad or diff:
                raise StepFailed(f"clone refs differ: named {bad}, all {diff[:8]}")
            ids = {r: git(self.repo, "rev-parse", f"{want[r]}^{{commit}}").strip() for r in sorted(named)}
            info["checked"] = ids
            return "throwaway clone: " + ", ".join(f"{r.rsplit('/', 1)[1]}={s[:10]}" for r, s in ids.items()) + \
                f"; all {len(want)} refs equal"
        self.step("backup", "clone check", f"git clone --mirror {bundle} (throwaway); compare every ref", clone_check)

        def checksum():
            info["sha256"] = sha256(bundle)
            (out_dir / (bundle.name + ".sha256")).write_text(f"{info['sha256']}  {bundle.name}\n")
            (out_dir / "refs.json").write_text(json.dumps(info["refs"], indent=1, sort_keys=True) + "\n")
            for p in out_dir.iterdir():
                p.chmod(0o444)
            out_dir.chmod(0o555)
            return f"sha256 {info['sha256']}; copy 1 read-only"
        self.step("backup", "sha256 + copy 1 read-only", f"sha256sum {bundle.name}; chmod -R a-w {out_dir}", checksum)

        if self.a.copy2_dir:
            dest = Path(self.a.copy2_dir).expanduser().resolve() / out_dir.name

            def copy2():
                self.check_outside(dest, "copy 2")
                dest.mkdir(parents=True)
                for p in sorted(out_dir.iterdir()):
                    shutil.copy2(p, dest / p.name)
                got = sha256(dest / bundle.name)
                for p in dest.iterdir():
                    p.chmod(0o444)
                dest.chmod(0o555)
                if got != info["sha256"]:
                    raise StepFailed(f"copy 2 sha256 {got} != {info['sha256']}")
                info["copy2"] = str(dest)
                return f"{dest}: sha256 equal, read-only"
            self.step("backup", "copy 2 (local folder)", f"cp {out_dir}/* {dest}/; chmod -R a-w; sha256sum", copy2)
        else:
            host, rdir = self.a.copy2_host, f"{self.a.copy2_path}/{out_dir.name}"

            def copy2():
                self.run(None, ["ssh", host, f"mkdir -p {shlex.quote(rdir)}"])
                self.run(None, ["scp", "-q", *map(str, sorted(out_dir.iterdir())), f"{host}:{rdir}/"])
                out = self.run(None, ["ssh", host, f"chmod -R a-w {shlex.quote(rdir)} && "
                                                   f"sha256sum {shlex.quote(rdir + '/' + bundle.name)}"])
                got = out.split()[0] if out.split() else ""
                if got != info["sha256"]:
                    raise StepFailed(f"copy 2 sha256 on {host} {got!r} != {info['sha256']}")
                info["copy2"] = f"{host}:{rdir}"
                return f"{host}:{rdir}: sha256 equal there, read-only"
            self.step("backup", "copy 2 (chris-compiler)", f"ssh {host} mkdir -p {rdir}; scp; chmod -R a-w; sha256sum there",
                      copy2)
        if self.execute:
            info["passed"] = True
            self.record["backup"] = info
            self.save()
            print(f"[backup] PASSED: copy 1 {info['dir']}, copy 2 {info['copy2']}, sha256 {info['sha256']}")
            print("[backup] Stop here and show the user the locations, the checksum and the checked ids (docs/cutover.md).")

    def need_backup(self, phase):
        b = self.record.get("backup") or {}
        if not b.get("passed"):
            if self.execute:
                raise StepFailed(f"{phase}: no passed backup in the record (run --backup --execute first)")
            print(f"[{phase}] DRY no passed backup in the record: --execute would stop here; showing the steps anyway")
            return {"refs": all_refs(self.repo)}
        return b

    # -- phase (c) + (d): local ----------------------------------------------------------------------------------------------
    def integration_checkout(self, branch):
        hits = [w for w in worktrees(self.repo) if w["branch"] == branch]
        return Path(hits[0]["path"]) if len(hits) == 1 else None

    def local(self):
        b = self.need_backup("local")
        old_sha = b["refs"][f"refs/heads/{self.old}"]
        loc = self.record.setdefault("local", {}) if self.execute else dict(self.record.get("local", {}))
        self.preflight("local")

        def unchanged():
            now = ref_sha(self.repo, f"refs/heads/{self.old}")
            if now not in (old_sha, loc.get("orphan")):
                raise StepFailed(f"{self.old} moved since the backup: {old_sha[:10]} -> {str(now)[:10]}")
            return f"{self.old} at the backed-up {old_sha[:10]}" if now == old_sha else f"{self.old} already the docs commit"
        self.step("local", "backup still current", f"git rev-parse {self.old} == backup's {old_sha[:10]}", unchanged,
                  mutating=False)

        def create_new():
            have = ref_sha(self.repo, f"refs/heads/{NEW}")
            if have and have != old_sha and not loc.get("flip"):
                raise StepFailed(f"{NEW} exists at {have[:10]}")
            if not have:
                git(self.repo, "branch", NEW, old_sha)
            loc["new"] = old_sha
            if have and have != old_sha:
                return f"{NEW} already at {have[:10]} ({old_sha[:10]} + the flip)"
            return f"{NEW} at {old_sha[:10]}" + (" (already)" if have else "")
        self.step("local", f"create {NEW}", f"git branch {NEW} {old_sha[:10]}", create_new)

        checkout = self.integration_checkout(self.old) or self.integration_checkout(NEW)

        def switch():
            if checkout is None:
                raise StepFailed(f"no single worktree on {self.old} (the integration checkout)")
            if git(checkout, "symbolic-ref", "--short", "HEAD").strip() != NEW:
                git(checkout, "switch", "-q", NEW)
            loc["checkout"] = str(checkout)
            return f"{checkout} on {NEW}"
        self.step("local", "switch the integration checkout", f"git -C {checkout} switch {NEW}", switch)

        def flip():
            cfg = checkout / "config/branches.yaml"
            text = cfg.read_text()
            new_text, n = re.subn(r"^(integration:[ \t]*)[^#\n]*?([ \t]*(?:#.*)?)$", rf"\g<1>{NEW}\g<2>", text, flags=re.M)
            if n != 1:
                raise StepFailed(f"{cfg}: expected one integration line, found {n}")
            if new_text == text and loc.get("flip"):
                return f"already flipped in {loc['flip'][:10]}"
            cfg.write_text(new_text)
            self.run(checkout, [sys.executable, "tools/branches.py", "servbot-sync"])
            self.run(checkout, [sys.executable, "tools/branches.py", "servbot-check"])
            git(checkout, "add", "config/branches.yaml", "config/servbot.yaml")
            git(checkout, "commit", "-q", "-m", f"[tools] cutover: the integration branch is {NEW} (docs/cutover.md)\n\n"
                f"{self.old} becomes the documentation-only branch; config/branches.yaml and Servbot's git.base name {NEW}.")
            loc["flip"] = ref_sha(checkout, "HEAD")
            return f"commit {loc['flip'][:10]} on {NEW}: integration {NEW}, servbot git.base {NEW}"
        self.step("local", "flip the integration setting",
                  f"config/branches.yaml integration: {NEW}; tools/branches.py servbot-sync + servbot-check; commit on {NEW}",
                  flip)

        def lanes():
            notes = []
            for w in worktrees(self.repo):
                if w["bare"] or Path(w["path"]).resolve() == Path(checkout).resolve() or not w["branch"]:
                    continue
                base = git(self.repo, "merge-base", w["head"], NEW, check=False).strip()
                notes.append({"path": w["path"], "branch": w["branch"], "head": w["head"], "merge_base": base,
                              "next": f"git -C {w['path']} merge --no-ff {NEW}"})
            loc["lanes"] = notes
            return f"{len(notes)} lane worktree(s): next merge is `git merge --no-ff {NEW}` (its branches.yaml then says {NEW})"
        self.step("local", "note lane bases", f"git merge-base <lane HEAD> {NEW} for every other worktree", lanes)

        def orphan():
            if loc.get("orphan") and ref_sha(self.repo, f"refs/heads/{self.old}") == loc["orphan"]:
                return f"{self.old} already at the docs commit {loc['orphan'][:10]}"
            if any(w["branch"] == self.old for w in worktrees(self.repo)):
                raise StepFailed(f"{self.old} is still checked out in a worktree")
            self.preflight_docs()
            tree = git(self.repo, "rev-parse", f"{self.a.docs_from}^{{tree}}").strip()
            msg = (f"Mega Man Legends decompilation: documentation branch\n\nA fresh history (docs/cutover.md): the code and its "
                   f"whole history are on {NEW} (1.0) and {V2}.\n")
            sha = git(self.repo, "commit-tree", tree, input=msg).strip()
            git(self.repo, "update-ref", "-m", "cutover: docs-only branch", f"refs/heads/{self.old}", sha, old_sha)
            loc["orphan"] = sha
            if git(self.repo, "merge-base", sha, NEW, check=False).strip():
                raise StepFailed("the docs commit shares history with the code")
            return f"{self.old} = {sha[:10]} (no parent, tree {tree[:10]} from {self.a.docs_from}); was {old_sha[:10]}"
        self.step("local", f"docs-only {self.old}",
                  f"git commit-tree {self.a.docs_from}^{{tree}} (no parent); git update-ref refs/heads/{self.old} NEW {old_sha[:10]}",
                  orphan)
        if self.execute:
            loc["done"] = True
            self.save()
            print(f"[local] DONE. Next: make check in MJS at {NEW} {str(loc.get('flip'))[:10]}; lanes merge {NEW} once.")

    # -- phase (e): remote -------------------------------------------------------------------------------------------------
    def set_default(self, branch, orphan=None):
        if orphan and branch == NEW and remote_heads(self.repo, self.a.remote_name).get(self.old) == orphan:
            return f"skipped: {self.a.remote_name}/{self.old} is already the docs commit (a rerun)"
        if self.a.gh_stub:
            git(self.a.gh_stub, "symbolic-ref", "HEAD", f"refs/heads/{branch}")
            got = git(self.a.gh_stub, "symbolic-ref", "--short", "HEAD").strip()
        else:
            self.run(self.repo, ["gh", "api", "-X", "PATCH", "repos/{owner}/{repo}", "-f", f"default_branch={branch}"])
            got = self.run(self.repo, ["gh", "api", "repos/{owner}/{repo}", "--jq", ".default_branch"]).strip()
        if got != branch:
            raise StepFailed(f"default branch is {got!r}, wanted {branch!r}")
        return f"default branch {got}"

    def push(self, *args):
        argv = ["push", *args]
        if any(x.startswith(("-f", "--force", "+")) or x == "--mirror" for x in args):
            raise StepFailed(f"refused: a force push ({' '.join(argv)}); golden rule 2")
        git(self.repo, *argv)

    def remote(self):
        b = self.need_backup("remote")
        loc = self.record.get("local") or {}
        if not loc.get("done") and self.execute:
            raise StepFailed("remote: --local is not done in the record")
        old_sha, r = b["refs"][f"refs/heads/{self.old}"], self.a.remote_name
        orphan = loc.get("orphan", "<docs commit>")
        flip = loc.get("flip")
        v2_sha = ref_sha(self.repo, f"refs/heads/{V2}")             # resolved once here; every push and check uses these ids
        new_sha = flip or ref_sha(self.repo, f"refs/heads/{NEW}") or "<mml1-1.0>"
        stub = f" (stub: HEAD of {self.a.gh_stub})" if self.a.gh_stub else ""
        self.preflight("remote")

        def local_matches_record():
            """Before any remote change: the local branches must still be what --local recorded (cutprep1 review P2 #1:
            a local OLD moved back to the code tip would otherwise be pushed as the docs branch after the delete)."""
            if not loc.get("done"):
                return "--local not done in the record: --execute stops before this (dry run)"
            if not loc.get("orphan") or not flip:
                raise StepFailed("the record's local phase lacks the docs commit or the flip commit")
            bad = []
            now_old, now_new = ref_sha(self.repo, f"refs/heads/{self.old}"), ref_sha(self.repo, f"refs/heads/{NEW}")
            if now_old != loc["orphan"]:
                bad.append(f"local {self.old} is {str(now_old)[:10]}, not the recorded docs commit {loc['orphan'][:10]}")
            if now_new != flip:
                bad.append(f"local {NEW} is {str(now_new)[:10]}, not the recorded flip {flip[:10]}")
            if not v2_sha:
                bad.append(f"no local {V2}")
            if bad:
                raise StepFailed("; ".join(bad) + ": stop (nothing pushed); put the branches back or redo --local")
            return f"{self.old} = docs commit {loc['orphan'][:10]}, {NEW} = flip {flip[:10]}, {V2} = {v2_sha[:10]} (pushed by id)"
        self.step("remote", "local refs equal the record",
                  f"git rev-parse {self.old} {NEW} == the record's docs commit and flip", local_matches_record, mutating=False)

        def check_remote():
            heads = remote_heads(self.repo, r)
            if self.old in heads and heads[self.old] not in (old_sha, orphan):
                raise StepFailed(f"{r}/{self.old} is {heads[self.old][:10]}, not the backed-up {old_sha[:10]}: stop")
            return f"{r}/{self.old} = " + (heads.get(self.old, "(absent)")[:10]) + f" (backup {old_sha[:10]})"
        self.step("remote", "remote unchanged since the backup", f"git ls-remote --heads {r}", check_remote, mutating=False)
        self.step("remote", "push hygiene", f"tools/check_hygiene.py --pre-push for {NEW}, {V2}, {self.old}",
                  lambda: self.preflight_push_hygiene(loc.get("orphan"), flip, v2_sha), mutating=False)

        def track(*branches):
            for b in branches:
                git(self.repo, "branch", "-q", f"--set-upstream-to={r}/{b}", b, check=False)

        def push_branches():
            self.push(r, f"{new_sha}:refs/heads/{NEW}", f"{v2_sha}:refs/heads/{V2}")
            track(NEW, V2)
            return f"{NEW} {new_sha[:10]}, {V2} {str(v2_sha)[:10]} pushed"
        self.step("remote", f"push {NEW} and {V2}", f"git push {r} {new_sha[:10]}:{NEW} {str(v2_sha)[:10]}:{V2} (the "
                  "validated ids)", push_branches)
        self.step("remote", f"default -> {NEW}", f"gh api -X PATCH repos/{{owner}}/{{repo}} -f default_branch={NEW}{stub}",
                  lambda: self.set_default(NEW, loc.get("orphan")))

        def delete_old():
            heads = remote_heads(self.repo, r)
            if self.old not in heads or heads[self.old] == orphan:
                return f"{r}/{self.old} already gone or already the docs commit"
            if heads[self.old] != old_sha:
                raise StepFailed(f"{r}/{self.old} moved to {heads[self.old][:10]}: not deleting")
            self.push(r, "--delete", self.old)
            return f"{r}/{self.old} ({old_sha[:10]}, kept in the backup and as {NEW}) deleted"
        self.step("remote", f"delete {r}/{self.old}", f"git push {r} --delete {self.old}", delete_old)

        def push_docs():
            self.push(r, f"{orphan}:refs/heads/{self.old}")
            track(self.old)
            return f"{r}/{self.old} = {orphan[:10]} (the docs commit)"
        self.step("remote", f"push the new {self.old}", f"git push {r} {orphan[:10]}:{self.old} (the recorded docs commit)",
                  push_docs)
        self.step("remote", f"default -> {self.old}", f"gh api -X PATCH repos/{{owner}}/{{repo}} -f default_branch={self.old}{stub}",
                  lambda: self.set_default(self.old))

        def verify():
            heads = remote_heads(self.repo, r)
            want = {self.old: orphan, NEW: new_sha, V2: v2_sha}
            bad = {k: (heads.get(k), v) for k, v in want.items() if heads.get(k) != v}
            if bad:
                raise StepFailed(f"remote heads differ: {bad}")
            return ", ".join(f"{r}/{k}={v[:10]}" for k, v in want.items())
        self.step("remote", "verify", f"git ls-remote --heads {r}", verify, mutating=not self.execute)
        if self.execute:
            self.record["remote"] = {"done": True}
            self.save()
            print("[remote] DONE.")


def parse(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter, epilog=__doc__.split("\n\n", 1)[1])
    ap.add_argument("--backup", action="store_true", help="phase (b): preflight + duty B backup")
    ap.add_argument("--local", action="store_true", help=f"phases (c)+(d): {NEW}, the flip, the docs-only branch")
    ap.add_argument("--remote", action="store_true", help="phase (e): push, default branch, no force-push")
    ap.add_argument("--execute", action="store_true", help="really run (default: dry run)")
    ap.add_argument("--record", help="JSON record of every step (outside the repository; required with --execute)")
    ap.add_argument("--repo", default=None, help="the repository (default: the main worktree of this script's repository)")
    ap.add_argument("--old", default=None, help="the branch that becomes docs-only (default: config/branches.yaml integration)")
    ap.add_argument("--remote-name", dest="remote_name", default="origin")
    ap.add_argument("--docs-from", default=DOCS_FROM, help=f"the docs draft ref (default {DOCS_FROM})")
    ap.add_argument("--backup-dir", default="~/mml1-backups", help="copy 1's parent folder (default ~/mml1-backups)")
    ap.add_argument("--copy2-host", default=COPY2_HOST)
    ap.add_argument("--copy2-path", default=COPY2_PATH, help="copy 2's parent folder on the host, relative to its home")
    ap.add_argument("--copy2-dir", help="rehearsal: copy 2 to this local folder instead of ssh")
    ap.add_argument("--gh-stub", help="rehearsal: a bare repository whose HEAD stands for GitHub's default branch")
    ap.add_argument("--servbot-json", help="rehearsal/tests: a `servbot ls --json` file instead of servbot")
    a = ap.parse_args(argv)
    if not (a.backup or a.local or a.remote):
        ap.error("name a phase: --backup, --local and/or --remote")
    if a.execute and not a.record:
        ap.error("--execute needs --record FILE")
    if a.repo is None:
        common = subprocess.run(["git", "-C", str(Path(__file__).resolve().parent), "rev-parse", "--path-format=absolute",
                                 "--git-common-dir"], capture_output=True, text=True, check=True).stdout.strip()
        a.repo = str(Path(common).parent)
    return a


def main(argv=None):
    a = parse(sys.argv[1:] if argv is None else argv)
    try:
        c = Cutover(a)
    except (OSError, ValueError) as e:
        print(f"cutover: STOPPED: cannot read the record {a.record}: {e}", file=sys.stderr)
        return 1
    print(f"cutover: repo {c.repo}; {c.old} -> {NEW} (+ docs-only {c.old}); "
          f"{'EXECUTE' if a.execute else 'dry run (nothing changes; --execute to run)'}")
    try:
        if a.record:
            c.check_outside(a.record, "record")
            c.prepare_record()
        if a.backup:
            c.backup()
        if a.local:
            c.local()
        if a.remote:
            c.remote()
    except StepFailed as e:
        print(f"cutover: STOPPED: {e}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
