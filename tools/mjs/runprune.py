"""Submit one shared-storage housekeeping job. Only the submitter reads Git and MJS."""
import argparse
from collections import Counter
from contextlib import contextmanager
import fcntl
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import sqlite3
import stat
import subprocess
import sys
import time
import uuid

PREP_BASE = Path("/mjs/runs/mml-codeprep")
PERMUTE = Path("/mjs/runs/mml-permute")
KEY = re.compile(r"mml-codeprep-[0-9a-f]{12}-[0-9a-f]{20}")
CODE = re.compile(r"code-[0-9a-f]{64}")
TOOLS = re.compile(r"code-tools-[0-9a-f]{64}")
INDEX = re.compile(r"code-tools-index-[0-9a-f]{64}\.json")
PF = re.compile(r"pf-[0-9a-f]{16}")
REV = re.compile(r"[0-9a-f]{40}")
DAY = 86400


@contextmanager
def lock(base):
    fd = os.open(base / ".runprune.lock", os.O_CREAT | os.O_WRONLY | os.O_NOFOLLOW, 0o660)
    with os.fdopen(fd, "w") as handle:
        fcntl.flock(handle, fcntl.LOCK_EX)
        yield


def reserve(base, key):
    """Claim before prep submission, even for an old cache hit. Never reuse a deleted MJS key."""
    if not KEY.fullmatch(key) or base.is_symlink():
        raise ValueError("unsafe prep key or root")
    base.mkdir(parents=True, exist_ok=True)
    with lock(base):
        while (base / (".expired-" + key)).exists():
            key = key[:-20] + hashlib.sha256(key.encode()).hexdigest()[:20]
        out = base / key
        out.mkdir(exist_ok=True)
        if out.is_symlink():
            raise ValueError("symlink prep folder")
        os.utime(out, None)
        return key


def active_names(automatic=False):
    jobs = json.loads(subprocess.check_output(["mjs", "ls", "--json"], timeout=30))
    if not isinstance(jobs, list):
        raise ValueError("missing MJS inventory")
    names = set()
    for job in jobs:
        if job.get("active") is False and job["state"] in ("done", "failed", "cancelled", "lost"):
            continue
        if automatic and (job.get("key") or "").startswith("mml-runprune-auto-"):
            return None
        # The public CLI currently omits inputs. Read just this job's paths from
        # the same scheduler, read-only. A missing record/schema stops the submit.
        if "inputs" not in job:
            state = Path(os.environ.get("XDG_STATE_HOME") or Path.home() / ".local/state")
            db = Path(os.environ.get("MJS_DB") or state / "mjs/mjs.db")
            conn = sqlite3.connect(db.resolve().as_uri() + "?mode=ro", uri=True)
            try:
                paths, = conn.execute("SELECT inputs FROM jobs WHERE id=?", (job["id"],)).fetchone()
                job["inputs"] = json.loads(paths or "[]")
            finally:
                conn.close()
        # Only send identifiers, never job text or environment values.
        for value in (job.get("key"), job.get("cmd"), job.get("argv"), job.get("cwd"), job["inputs"]):
            names.update(re.findall(r"[0-9a-f]{64}|mml-codeprep-[0-9a-f]{12}-[0-9a-f]{20}|(?<![0-9a-f])[0-9a-f]{16}(?![0-9a-f])",
                                    json.dumps(value)))
    return sorted(names)


def inventory(path):
    """Capture identity and freshness of every descendant. Refuse links and special files."""
    st = path.lstat()
    if not (stat.S_ISREG(st.st_mode) or stat.S_ISDIR(st.st_mode)):
        raise ValueError("unsafe entry")
    yield path, st.st_dev, st.st_ino, st.st_mtime_ns, st.st_size, st.st_nlink, st.st_blocks
    if stat.S_ISDIR(st.st_mode):
        for child in sorted(path.iterdir()):
            yield from inventory(child)


def read(path):
    obj = json.loads(path.read_text())
    if not isinstance(obj, dict):
        raise ValueError("invalid metadata")
    return obj


def harvested(path):
    spec = read(path / "request.json")
    proof = read(path / "harvest.json")
    job = proof["job"]
    if not re.fullmatch(r"\d{6}-\d{6}-[0-9a-f]{6}", job):
        return False
    if not REV.fullmatch(spec["rev"]) or spec["token"] != path.name[3:]:
        return False
    if proof != dict(job=job, token=spec["token"], rev=spec["rev"], func=spec["func"]):
        return False
    if spec["portable"] and read(path / "portable.json")["job"] != job:
        return False
    return spec["sweep"] is False or (spec["sweep"] is True and
            (path / "sweep.done").read_text().strip() == spec["token"])


def plan(base, permute, active, tips, cutoff):
    candidates, newest, keep, dependencies = {}, {}, set(), {}
    for parent in (base, permute):
        if parent.resolve(strict=True) != parent:
            raise ValueError(f"unsafe root {parent}")
        for p in sorted(parent.iterdir()):
            n = p.name
            if not (PF.fullmatch(n) if parent == permute else
                    any(pattern.fullmatch(n) for pattern in (KEY, CODE, TOOLS, INDEX))):
                continue
            try:
                if p.is_symlink() or not (p.is_file() if INDEX.fullmatch(n) else p.is_dir()):
                    continue
                if parent == permute and not (p / "harvest.json").is_file():
                    continue
                files = list(inventory(p))
                stamp = max(f[3] for f in files)
                if parent == permute:
                    if not harvested(p):
                        continue
                elif KEY.fullmatch(n) and not any(f[0] == p / "record.json" for f in files):
                    # A reservation can outlive a failed prep. Only age and active names apply.
                    pass
                elif KEY.fullmatch(n) or CODE.fullmatch(n):
                    record = read(p / ("record.json" if KEY.fullmatch(n) else "manifest.json"))
                    rev = record["rev"]
                    if not REV.fullmatch(rev):
                        continue
                    if KEY.fullmatch(n):
                        if record["key"] != n or rev[:12] != n.split("-")[2]:
                            continue
                    else:
                        tool = record["tools"]["folder"]
                        if not TOOLS.fullmatch(tool):
                            raise ValueError("bad tools folder")
                        dependencies[p] = base / tool
                    if rev in tips:
                        group = (rev, bool(KEY.fullmatch(n)))
                        newest[group] = max(newest.get(group, (0, p)), (stamp, p))
                elif INDEX.fullmatch(n):
                    target = "code-tools-" + read(p)["sha256"]
                    if not TOOLS.fullmatch(target):
                        continue
                    dependencies[p] = base / target
                if stamp >= cutoff or any(name in part.name for part, *_ in files for name in active):
                    keep.add(p)
                candidates[p] = files
            except (OSError, ValueError, KeyError, TypeError) as exc:
                print(f"keep {p}: {exc}")
                if CODE.fullmatch(n):
                    # Unknown legacy dependency: retain the shared closures.
                    keep.update(base.glob("code-tools-*"))
    keep.update(p for _, p in newest.values())
    keep.update(target for p, target in dependencies.items() if p in keep)
    keep.update(p for p, target in dependencies.items() if INDEX.fullmatch(p.name) and target in keep)
    return {p: files for p, files in candidates.items() if p not in keep}


def require_fresh(when):
    if time.time() - when > 1800:
        raise ValueError("expired scheduler snapshot")


def prune(base, permute, active, tips, when, days=2, apply=False):
    if days < 1 or not tips or not all(REV.fullmatch(t) for t in tips):
        raise ValueError("need positive age and open tips")
    if apply:
        require_fresh(when)
    chosen = plan(base, permute, active, tips, int((when - days * DAY) * 1e9))
    links, sizes = Counter(), {}
    for path, files in chosen.items():
        if apply:
            with lock(base):
                require_fresh(when)
                if not path.exists() or list(inventory(path)) != files:
                    print("keep changed", path)
                    continue
                trash = path.with_name(".pruning-" + uuid.uuid4().hex)
                if KEY.fullmatch(path.name):
                    (base / (".expired-" + path.name)).touch()
                path.rename(trash)
            if trash.is_dir():
                shutil.rmtree(trash)
            else:
                trash.unlink()
        print("deleted" if apply else "would delete", path, sum(f[4] for f in files), "logical bytes")
        for p, dev, ino, _, size, count, blocks in files:
            links[dev, ino] += 1
            sizes[dev, ino] = (count, blocks * 512)
    total = sum(size for key, (count, size) in sizes.items() if links[key] >= count)
    print("freed" if apply else "would free", total, "allocated file bytes (excludes directory overhead)")
    return total


def submit(days, apply, automatic=False):
    from host import require_caller
    require_caller("runprune")
    root = Path(__file__).resolve().parents[2]

    def git(*args):
        return subprocess.check_output(["git", *args], cwd=root, text=True).strip()

    if automatic:
        sys.path.insert(0, str(root / "tools"))   # here, not at the top: the worker runs this source alone (python3 -c)
        from branches import integration_branch
    rev = git("rev-parse", integration_branch() if automatic else "HEAD")
    source = git("show", rev + ":tools/mjs/runprune.py")
    if source != Path(__file__).read_text().strip():
        raise ValueError("use the committed runprune client")
    when = int(time.time())
    tips = git("for-each-ref", "--format=%(objectname)", "refs/heads").splitlines()
    active = active_names(automatic)
    if active is None:
        return  # An automatic job is already queued or running.
    payload = json.dumps([active, tips, when, days, apply])
    # A retry has a fresh snapshot, so it cannot reuse the failed job's key.
    key = "mml-runprune-" + ("auto" if automatic else rev) + "-" + uuid.uuid4().hex
    priority = ["--priority", "60"] if automatic else []
    # Nonportable shared-storage worker. No disc, checkout, scheduler client or copied inputs.
    import run
    subprocess.run(["mjs", "run", "--image", run.image_tag(), "-d", "-c", "1", "-m", "1G", "-t", "15m", "-n", "mml-runprune",
                    *priority, "--key", key, "--", "python3", "-c", source, payload], check=True, timeout=60,
                   stdout=sys.stderr if automatic else None)


def automatic():
    marker = PREP_BASE / ".runprune-enabled"
    if marker.is_file() and time.time() - marker.stat().st_mtime >= DAY:
        with lock(PREP_BASE):
            if time.time() - marker.stat().st_mtime >= DAY:
                submit(2, True, automatic=True)


def worker(args):
    active, tips, when, days, apply = args
    prune(PREP_BASE, PERMUTE, active, tips, when, days, apply)
    if apply:
        (PREP_BASE / ".runprune-enabled").touch()


if __name__ == "__main__":
    if sys.argv[0] == "-c":
        worker(json.loads(sys.argv[1]))
    else:
        parser = argparse.ArgumentParser(description=__doc__)
        parser.add_argument("--days", type=int, default=2)
        mode = parser.add_mutually_exclusive_group()
        mode.add_argument("--apply", action="store_true")
        mode.add_argument("--dry-run", action="store_true")
        options = parser.parse_args()
        if options.days < 1:
            parser.error("--days must be positive")
        submit(options.days, options.apply)
