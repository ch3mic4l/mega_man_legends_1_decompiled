#!/usr/bin/env python3
"""Run committed class-farm pytest shards through MJS (historical filename).

The CLI accepts only clean HEAD and at most four shards, publishes per-shard
revision/list/rc/log/JUnit evidence, and retries timeout/lost/137 once. No farm,
SSH, archive upload or node copies are used. --plan-only stays read-only except
for local shard lists. An unavailable scheduler gives no verdict (exit 2);
report the MJS gap. Heavy pytest shards are MJS jobs only. The gate shell's
legacy routing needs a separate MJS repair. Legacy protocol helpers below are kept
for synthetic controls, with an explicit legacy_main test entry.
"""
import argparse
import json
import math
import os
import re
import secrets
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/pc"))
import functest_farm as ff          # noqa: E402  (Remote, probe, keys, FarmView: one copy of the farm machinery)

import mml_temp

KEY_PREFIX = "mml-gpt-"
RUN_PREFIX = "gpt-"
RUN_RE = re.compile(r"^gpt-[0-9a-f]{12}-[0-9a-f]{12}$")
OWNER = ".owner"
JOBS_FILE = "jobs"                  # the run folder's job ids, one per line (expire_stale() asks the farm about them)
STALE_MIN = 720
TARGET = 90.0                       # seconds of (local, loaded) test time per shard
MAX_SHARDS = 16
DEFAULT_SECS = 10.0                 # a file with no time in the times file
LOST_TRIES = 2
SHARD_OUTPUTS = ("status", "status.tmp", "rev", "rc", "pytest.log", "junit.xml", "job.log", "tree")

JOB_SH = r"""#!/bin/bash
# gate_pytest_farm.py's farm job (generated; see tools/orch/gate_pytest_farm.py). `setup PYVER`: the run's venv; `shard NAME TIMEOUT`: one shard.
set -uo pipefail
D=$(pwd -P) MODE=$1 S=${2:-}
[ "$MODE" = setup ] && W=$D/w/setup || W=$D/w/$S
mkdir -p "$W" || exit 3
exec 3>&1 >"$W/job.log" 2>&1
st() { printf '%s\n' "$*" > "$W/status.tmp" && mv -f "$W/status.tmp" "$W/status"; }
fail() { echo "== FAILED: $*"; st "fail $*"; tail -n 20 "$W/job.log" >&3; exit 1; }
export UV_CACHE_DIR=$D/.uv UV_PYTHON_INSTALL_DIR=$D/.uvpy TMPDIR=/tmp
echo "== $(hostname) $(date -Is) cpus=$(nproc) $MODE $S"
if [ "$MODE" = setup ]; then
  zstd -dc "$D/src.tar.zst" | tar --no-same-owner -xf - -C "$W" requirements.txt || fail "unpack requirements.txt"
  rm -rf "$D/.venv"
  uv venv -q --python "$S" "$D/.venv" || fail "uv venv $S"
  uv pip install -q --python "$D/.venv/bin/python" -r "$W/requirements.txt" || fail "uv pip install"
  echo "== $("$D/.venv/bin/python" --version)"
  st ok; echo "setup ok" >&3; exit 0
fi
TMO=$3
TREE=$(mktemp -d /scratch/gpt-tree.XXXXXX 2>/dev/null || mktemp -d /tmp/gpt-tree.XXXXXX) || fail "mkdir tree"
export MML_TMPDIR="$TREE/tmp"
cleanup_tree() {
  if [ -n "${pytest_pid:-}" ]; then
    kill -TERM "$pytest_pid" 2>/dev/null
    wait "$pytest_pid"
  fi
  cd "$D" && rm -rf -- "$TREE"
}
trap cleanup_tree EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
exec 4>"$TREE/.lease" && flock -x 4 || fail "lock tree"
mkdir "$TREE/tree" && cd "$TREE/tree" || fail "mkdir checkout"   # the job's /scratch: NFS made unpack + git init ~2 min
# Read the commit embedded in the tar header. get-tar-commit-id closes the stream after the header.
rev=$(git get-tar-commit-id < <(zstd -dc "$D/src.tar.zst" 2>/dev/null)) || fail "read archive revision"
zstd -dc "$D/src.tar.zst" | tar --no-same-owner -xf - || fail "unpack"
printf '%s\n' "$rev" > "$W/rev" || fail "record archive revision"
git init -q && git add -A && git -c user.name=gate -c user.email=gate@localhost commit -q -m tree || fail "git init"
ln -s "$D/.venv" .venv || fail "venv link"
t0=$(date +%s)
.venv/bin/python "$D/mml_temp.py" run --timeout "$TMO" pytest nice .venv/bin/python -m pytest -q -p no:cacheprovider -rs --junitxml="$W/junit.xml" $(cat "$D/shards/$S") > "$W/pytest.log" 2>&1 &
pytest_pid=$!
wait "$pytest_pid"
rc=$?
pytest_pid=
echo $rc > "$W/rc"
peak=$(cat /sys/fs/cgroup/memory.peak 2>/dev/null || echo 0)
st ok "$rc" "$(( $(date +%s) - t0 ))" "$peak"
echo "$S rc $rc: $(tail -n 1 "$W/pytest.log")" >&3
"""


class NoVerdict(Exception):
    """The farm gave no verdict (exit 2); the caller retries the farm or runs the files here at any hour."""


def say(msg):
    print(f"gate_pytest_farm: {msg}", file=sys.stderr, flush=True)


def fast():
    return bool(os.environ.get("GATE_PYTEST_FARM_FAST"))


def load_times(path):
    out = {}
    try:
        for line in Path(path).read_text().splitlines():
            f = line.split("\t")
            if len(f) >= 2:
                try:
                    out[f[1]] = float(f[0])
                except ValueError:
                    pass
    except OSError:
        pass
    return out


def plan(files, times, shards=None, target=TARGET, max_shards=MAX_SHARDS):
    """Greedy longest-first into N shards (N = total seconds / target, 1..max_shards, at most one per file) -> [[file, ...], ...]."""
    est = {f: times.get(f, DEFAULT_SECS) for f in files}
    n = shards or max(1, min(max_shards, len(files), math.ceil(sum(est.values()) / target)))
    n = max(1, min(n, len(files)))
    load, out = [0.0] * n, [[] for _ in range(n)]
    for f in sorted(files, key=lambda f: (-est[f], f)):
        i = min(range(n), key=lambda i: load[i])
        load[i] += est[f]
        out[i].append(f)
    return [sorted(s) for s in out if s]


def shard_lists(args):
    return {f"farm{i:02d}": files for i, files in enumerate(plan(args.files, load_times(args.times), args.shards))}


class Run:
    def __init__(self, a, rem, root):
        self.a, self.rem, self.root = a, rem, Path(root)
        self.rev = self.git_rev(a.rev)
        self.tag = ff.servbot_tag() if a.tag is None else a.tag
        room = ff.tag_room(KEY_PREFIX + "setup-", self.tag)
        if self.tag and room < 4:
            raise ff.FarmError(f"the Servbot task id {self.tag!r} is too long for a farm key")
        self.token = secrets.token_hex(6)
        self.prefix = f"{KEY_PREFIX}{self.token[:max(4, room)]}-"
        self.nonce = secrets.token_hex(16)
        self.name = f"{RUN_PREFIX}{self.rev[:12]}-{self.token}"
        self.dir = f"{a.runs_dir}/{self.name}"
        self.creating = self.created = self.submitting = False
        self.pending = None             # the key of a `farm run` sent but not yet answered with an id
        self.jobs = {}                  # item -> [job ids, oldest first]
        self.attempts = {}              # item -> attempt number

    def git_rev(self, rev):
        r = subprocess.run(["git", "rev-parse", "--verify", f"{rev}^{{commit}}"], cwd=self.root, capture_output=True, text=True)
        if r.returncode or not re.fullmatch(r"[0-9a-f]{40}", r.stdout.strip()):
            raise ff.FarmError(f"not a commit: {rev!r}")
        return r.stdout.strip()

    # --- the remote side -----------------------------------------------------------------------------------------------------

    def expire_stale(self):
        """gpt- folders over STALE_MIN minutes old that no farm job uses (FarmView over `farm ls -a` and the folder's job ids) are deleted;
        one the farm cannot tell about is kept and said; a farm error keeps them all."""
        runs = self.a.runs_dir
        rc, out, err = self.rem.text(f"cd {ff.q(runs)} 2>/dev/null || exit 0; for d in {RUN_PREFIX}*; do [ -d \"$d\" ] && "
                                     f"[ -n \"$(find \"$d\" -maxdepth 0 -mmin +{STALE_MIN})\" ] || continue; "
                                     f"o=$(stat -c %Y -- \"$d/{OWNER}\" 2>/dev/null); j=$(head -c 2000 -- \"$d/{JOBS_FILE}\" 2>/dev/null | tr -cs 0-9a-z ,); "
                                     f"echo \"$d ${{o:--}} ${{j:--}}\"; done; true", timeout=60)
        found = [f for f in (l.split() for l in (out.splitlines() if rc == 0 else [])) if len(f) == 3 and RUN_RE.match(f[0])]
        if not found:
            return
        try:
            view = self.rem.view(runs, [j for _, _, js in found for j in js.split(",") if j and j != "-"])
        except ff.FarmError as e:
            say(f"cannot read the farm's jobs ({e}): {len(found)} stale run folder(s) kept")
            return
        for n, owner, js in found:
            d = f"{runs}/{n}"
            ids = [j for j in js.split(",") if j and j != "-"]
            v = view.verdict(d, created=float(owner) if owner.isdigit() else None, ids=ids)
            if v == "free":
                rc, out, err = self.rem.text(f"rm -rf -- {ff.q(d)} && test ! -e {ff.q(d)}", timeout=300)
                say(f"deleted a stale run folder {d}" if rc == 0 else f"cannot delete a stale run folder {d} (exit {rc}): kept")
            elif v == "unknown":
                say(f"stale run folder {d} kept: cannot tell whether a farm job still uses it")

    def stage(self, pack, ctl):
        self.creating = True
        d = ff.q(self.dir)
        rc, out, err = self.rem.text(f"mkdir -p -- {ff.q(self.a.runs_dir)} && mkdir -- {d} && printf '%s\\n' {self.nonce} > {d}/{OWNER}"
                                     f" && cd -- {d} && pwd -P", timeout=60)
        if rc != 0 or out.strip() != self.dir:
            raise ff.FarmError(f"cannot create the run folder {self.dir} (exit {rc}): {(err or out).strip()[:200]}")
        self.created = True
        lease = json.dumps({"host": os.uname().nodename, "pid": os.getpid(), "time": int(time.time()), "task": self.tag, "rev": self.rev})
        for name, src, cmd in (("src.tar.zst", pack, "cat > src.tar.zst.part && mv -f src.tar.zst.part src.tar.zst"),
                               ("ctl.tar", ctl, f"tar --no-same-owner -xf - && printf '%s\\n' {ff.q(lease)} > .lease")):
            rc, out, err = self.rem.text(f"cd -- {d} && {cmd}", stdin_path=src, timeout=900)
            if rc != 0:
                raise ff.FarmError(f"cannot upload {name} (exit {rc}): {(err or out).strip()[:200]}")

    def key(self, item):
        return ff.tagged_key(f"{self.prefix}{item}-", self.attempts[item], self.tag)

    def submit(self, item, cpus, mem, tmo, args):
        """One keyed `farm run -d`; a doubtful reply is settled by the identical command (same key), then by the farm's records."""
        key = self.key(item)
        cmd = (f"run -d --key {ff.q(key)} -c {cpus} -m {mem} -t {tmo} --where nfs --no-venv -n mml-gpt"
               f" bash job.sh {' '.join(ff.q(x) for x in args)}")
        self.submitting = True
        self.pending = key
        jid = None
        for k in range(4):
            rc, out, err = self.rem.farm(self.dir, cmd, timeout=120)
            if rc > 0 and rc != 255:
                raise ff.FarmError(f"`farm run` was rejected (exit {rc}): {(err or out).strip()[:300]}")
            lines = out.strip().splitlines()
            if rc == 0 and lines and re.match(r"^[0-9a-z]{6,12}$", lines[0].strip()):
                jid = lines[0].strip()
                break
            say(f"doubtful reply to `farm run` (exit {rc}); sending the identical command again (same key {key})")
            time.sleep(0 if fast() else min(2 ** k, 5))
        if jid is None:
            recs = [r for r in self.rem.records(self.dir, self.prefix) if r.get("key") == key]
            if len(recs) != 1:
                raise ff.FarmError(f"submit not confirmed (the farm's records show {len(recs)} job(s) for key {key})")
            jid = recs[0]["id"]
        self.jobs.setdefault(item, []).append(jid)
        self.pending = None
        rc, out, err = self.rem.text(f"cd -- {ff.q(self.dir)} && printf '%s\\n' {ff.q(jid)} >> {JOBS_FILE}", timeout=60)
        if rc != 0:
            say(f"cannot record job {jid} in {self.dir}/{JOBS_FILE} (exit {rc}): a later sweep may keep the folder")
        return jid

    def wait(self, ids, deadline_at):
        errors = 0
        while True:
            if time.monotonic() > deadline_at:
                raise NoVerdict(f"deadline: jobs not ended after {self.a.deadline:g} s (cancelled)")
            left = max(1, min(ff.WAIT_SECS, int(deadline_at - time.monotonic())))
            rc, out, err = self.rem.farm(self.dir, f"wait {' '.join(ff.q(j) for j in ids)} --timeout {left}", timeout=left + 60)
            if rc in (0, 1):
                return
            if rc == 124:
                errors = 0
                continue
            errors += 1
            say(f"`farm wait` gave exit {rc}: {(err or out).strip()[:120]} ({errors}/10)")
            if errors >= 10:
                raise ff.FarmError(f"`farm wait` failed {errors} times in a row (last exit {rc})")
            time.sleep(0 if fast() else 5)

    def statuses(self, items):
        recs = self.rem.statuses(self.dir, [self.jobs[i][-1] for i in items])
        out = {}
        for i in items:
            r = recs.get(self.jobs[i][-1])
            if not isinstance(r, dict):
                raise ff.FarmError(f"the farm has no record of job {self.jobs[i][-1]} ({i})")
            out[i] = r
        return out

    def read(self, path, timeout=60):
        rc, out, err = self.rem.text(f"cat -- {ff.q(self.dir + '/' + path)} 2>/dev/null", timeout=timeout)
        return out if rc == 0 else ""

    def run_jobs(self, items, cpus, mem, tmo, args_of, deadline_at):
        """Submit `items`, wait, resubmit the `lost` ones once (outputs cleared, the next key) -> {item: final record}."""
        for i in items:
            self.attempts[i] = 1
            self.submit(i, cpus, mem, tmo, args_of(i))
        todo, recs = list(items), {}
        while todo:
            self.wait([self.jobs[i][-1] for i in todo], deadline_at)
            st = self.statuses(todo)
            recs.update(st)
            lost = [i for i in todo if st[i].get("state") == "lost"]
            for i in lost:
                r = st[i]
                why = f"job {self.jobs[i][-1]} ({i}) lost on {r.get('node') or '?'} (exit {r.get('exit')}, reason {r.get('reason')!r})"
                if self.attempts[i] >= LOST_TRIES:
                    raise NoVerdict(f"{why}: lost again on attempt {self.attempts[i]}")
                w = ff.q(f"{self.dir}/w/{i}")
                rc, out, err = self.rem.text(f"cd -- {w} 2>/dev/null || exit 0; rm -rf -- {' '.join(SHARD_OUTPUTS)}", timeout=300)
                if rc != 0:
                    raise NoVerdict(f"{why}; cannot clear its outputs (exit {rc})")
                self.attempts[i] += 1
                say(f"{why}: resubmitting once (attempt {self.attempts[i]}, key {self.key(i)})")
                self.submit(i, cpus, mem, tmo, args_of(i))
            todo = lost
        return recs

    def fetch(self, shards, recs, out):
        """Fetch the shard verdicts with the revision each job read from its archive."""
        rc, blob, err = self.rem.run(f"cd -- {ff.q(self.dir)} && tar -cf - --ignore-failed-read "
                                     + " ".join(f"w/{n}/{f}" for n in shards for f in ("rev", "rc", "pytest.log", "junit.xml", "status")) + " 2>/dev/null; true",
                                     timeout=900)
        tmp = Path(tempfile.mkdtemp(prefix="gpt-fetch-", dir=out))
        try:
            subprocess.run(["tar", "-xf", "-"], cwd=tmp, input=blob, capture_output=True)
            failed = 0
            for n, files in shards.items():
                (out / n).write_text("\n".join(files) + "\n")
                src, r = tmp / "w" / n, recs[n]
                log = (src / "pytest.log").read_text(errors="replace") if (src / "pytest.log").exists() else ""
                code = (src / "rc").read_text().strip() if (src / "rc").exists() else ""
                rev = (src / "rev").read_text().strip() if (src / "rev").exists() else ""
                if (rev or code.isdigit()) and rev != self.rev:
                    raise NoVerdict(f"{n}: archive revision {rev or '(missing)'} != {self.rev}")
                if not code.isdigit():
                    jl = self.read(f"w/{n}/job.log")[-3000:]
                    log += (f"\n--- farm job {self.jobs[n][-1]} on {r.get('node') or '?'}: state {r.get('state')}, exit {r.get('exit')}, "
                            f"reason {r.get('reason')!r}; no pytest exit code; job.log tail:\n{jl}\n"
                            f"farm job {self.jobs[n][-1]} {r.get('state')}: {r.get('reason') or 'no rc'}\n")
                    code = "1"
                    rev = self.rev  # runner-generated failure for this run's assigned job
                (out / f"{n}.rev").write_text(rev + "\n")
                (out / f"{n}.log").write_text(log)
                (out / f"{n}.rc").write_text(code + "\n")
                if (src / "junit.xml").exists():
                    shutil.copyfile(src / "junit.xml", out / f"{n}.xml")
                failed += code != "0"
            return failed
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    def own_active(self):
        """This run's active jobs -> ({id: record}, problems). Every id it submitted is asked for by `farm status ID` (review m7-gatefarm1
        P1 #2: `farm ls -a --active` filters after its 2,001-record cap, so a busy farm can hide a running job of ours); the listing adds
        any job of our key prefix and exact cwd it shows. A submit still unanswered (`self.pending`) whose key the full listing does not
        show, while that listing is at its cap, is ambiguous: a problem (the folder is kept, the stale sweep removes it later)."""
        own = [j for ids in self.jobs.values() for j in ids]
        recs = self.rem.statuses(self.dir, own)
        problems = []                   # a job the farm has forgotten (None) ended long ago: not active
        act = {j: r for j, r in recs.items() if isinstance(r, dict) and ff.job_active(r)}
        listed = self.rem.ls_all(self.dir)
        for r in listed:
            if r.get("cwd") == self.dir and str(r.get("key") or "").startswith(self.prefix) and ff.job_active(r) and r.get("id"):
                act.setdefault(r["id"], r)
        if self.pending and not any(r.get("key") == self.pending and r.get("cwd") == self.dir for r in listed) and len(listed) >= ff.LS_ALL_CAP:
            problems.append(f"submit of key {self.pending} unanswered and not in the farm's capped listing: cannot rule out a running job")
        return act, problems

    def cancel_own(self):
        """Cancel this run's active jobs, then confirm every one of them ended -> problems (any = keep the run folder)."""
        act, problems = self.own_active()
        for j in sorted(act):
            rc, out, err = self.rem.farm(self.dir, f"cancel --wait --timeout 60 {ff.q(j)}", timeout=100)
            if rc != 0:
                problems.append(f"job not confirmed cancelled: {j} (exit {rc})")
        if act:
            left, more = self.own_active()
            problems += [p for p in more if p not in problems]
            if left:
                problems.append("jobs still active: " + " ".join(sorted(left)))
        return problems

    def cleanup(self):
        """Every exit path: cancel this run's own active jobs (key prefix + exact cwd), delete the run folder (only when .owner holds our
        nonce). -> problems."""
        self.rem.cancellable = False
        problems = []
        try:
            if self.submitting:
                try:
                    problems += self.cancel_own()
                except ff.FarmError as e:
                    problems.append(f"cannot list or cancel this run's jobs: {e}")
            if self.creating and not problems:
                d = ff.q(self.dir)
                rc, out, err = self.rem.text(f"if [ ! -e {d} ]; then echo absent; elif [ \"$(cat -- {d}/{OWNER} 2>/dev/null)\" = {self.nonce} ]; then "
                                             f"rm -rf -- {d}; [ ! -e {d} ] && echo removed || echo stuck; else echo foreign; fi", timeout=600)
                what = out.strip()
                if rc != 0 or what not in ("absent", "removed", "foreign"):
                    problems.append(f"run folder {self.dir} not confirmed removed (exit {rc}: {(err or what).strip()[:120]})")
                elif what == "foreign":
                    say(f"run folder {self.dir} kept: its {OWNER} is not this run's")
            elif self.creating:
                problems.append(f"run folder kept: {self.dir}")
        finally:
            self.rem.cancellable = True
        return problems

    def run(self, shards, out):
        t0 = time.monotonic()
        deadline_at = t0 + self.a.deadline
        try:
            with mml_temp.scratch("farm") as work:
                ff.probe_farm(self.rem, say, fast(), local=False)
                zstd = shutil.which("zstd") or "/home/linuxbrew/.linuxbrew/bin/zstd"
                pack = work / "src.tar.zst"
                with open(pack, "wb") as f:
                    ga = subprocess.Popen(["git", "archive", "--format=tar", self.rev], cwd=self.root, stdout=subprocess.PIPE)
                    z = subprocess.run([zstd, "-q", "-3", "-T4"], stdin=ga.stdout, stdout=f)
                    ga.stdout.close()
                    if ga.wait() or z.returncode:
                        raise ff.FarmError(f"git archive | zstd failed (exit {ga.returncode}, {z.returncode})")
                (work / "ctl").mkdir()
                (work / "ctl/job.sh").write_text(JOB_SH)
                shutil.copyfile(mml_temp.__file__, work / "ctl/mml_temp.py")
                (work / "ctl/shards").mkdir()
                for n, s in shards.items():
                    (work / "ctl/shards" / n).write_text(" ".join(s) + "\n")
                ctl = work / "ctl.tar"
                subprocess.run(["tar", "-cf", str(ctl), "-C", str(work / "ctl"), "job.sh", "mml_temp.py", "shards"], check=True)
                say(f"{self.rev[:12]}: {len(self.a.files)} files in {len(shards)} shards; archive {pack.stat().st_size / 1e6:.1f} MB to {self.dir}")
                self.expire_stale()
                self.stage(pack, ctl)
                pyver = f"{sys.version_info.major}.{sys.version_info.minor}"
                st = self.run_jobs(["setup"], 4, "3G", "20m", lambda i: ["setup", pyver], deadline_at)["setup"]
                if st.get("state") != "done" or self.read("w/setup/status").split()[:1] != ["ok"]:
                    tail = "\n".join(self.read("w/setup/job.log").splitlines()[-30:])
                    print(f"--- setup job {self.jobs['setup'][-1]}: state {st.get('state')}, reason {st.get('reason')!r}; job.log tail:\n{tail}\n---",
                          file=sys.stderr, flush=True)
                    raise NoVerdict(f"the setup job (venv) failed: {st.get('state')} {st.get('reason') or ''}".strip())
                tmo = int(self.a.shard_timeout)
                recs = self.run_jobs(list(shards), self.a.cpus, self.a.mem, f"{tmo // 60 + 10}m", lambda i: ["shard", i, str(tmo)], deadline_at)
                failed = self.fetch(shards, recs, Path(out))
                ids = " ".join(j for i in ["setup", *shards] for j in self.jobs[i])
                nodes = ",".join(sorted({r.get("node") or "?" for r in recs.values()}))
                word = "FAIL" if failed else "PASS"
                return (1 if failed else 0), (f"{word} ({self.rev[:12]}: {len(shards)} shards, {failed} failed, jobs {ids} on {nodes}, "
                                              f"{time.monotonic() - t0:.0f} s wall)")
        finally:
            problems = self.cleanup()
            for p in problems:
                say(p)
            if problems:
                raise NoVerdict("cleanup: " + "; ".join(problems))


def legacy_main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description="Run the gate's farm-safe pytest files on the compute farm.")
    ap.add_argument("files", nargs="+", help="the test files (repo-relative), all class `farm` in config/gate_pytest.tsv")
    ap.add_argument("--out", required=True, help="local folder for farmNN, farmNN.rev, farmNN.rc, farmNN.log, farmNN.xml")
    ap.add_argument("--plan-only", action="store_true", help="write only the shard lists to --out")
    ap.add_argument("--rev", default="HEAD", help="the commit whose `git archive` is uploaded (default HEAD)")
    ap.add_argument("--times", default=str(root / ".team/orch/pytest-times.tsv"), help="seconds<TAB>file per line (shard balance)")
    ap.add_argument("--shards", type=int, default=None, help=f"shard count (default total seconds / {TARGET:g}, at most {MAX_SHARDS})")
    ap.add_argument("--cpus", type=int, default=2, help="-c per shard job (default 2: pytest plus the subprocesses it starts)")
    ap.add_argument("--mem", default="3G", help="-m per shard job (default 3G)")
    ap.add_argument("--shard-timeout", type=float, default=2400, help="pytest's `timeout` per shard, seconds (default 2400, as locally)")
    ap.add_argument("--deadline", type=float, default=3 * 3600, help="seconds until the run gives up (no verdict; default 3 h)")
    ap.add_argument("--remote", default=ff.REMOTE)
    ap.add_argument("--ssh", default=os.environ.get("FARM_SSH", "ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30"))
    ap.add_argument("--runs-dir", default=ff.RUNS_DIR)
    ap.add_argument("--tag", default=None, help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    if not a.plan_only:
        ff.farm_gate.require()
    bad = [f for f in a.files if not re.fullmatch(r"tests/test_[A-Za-z0-9_]+\.py", f) or not (Path(root) / f).is_file()]
    if bad or not 1 <= a.cpus <= 16 or not ff.SIZE_RE.match(a.mem) or (a.shards is not None and not 1 <= a.shards <= MAX_SHARDS):
        print(f"gate_pytest_farm: error: bad arguments{': ' + ' '.join(bad[:5]) if bad else ''}", file=sys.stderr)
        return 2
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    shards = shard_lists(a)
    if a.plan_only:
        for name, files in shards.items():
            (out / name).write_text("\n".join(files) + "\n")
        return 0
    with ff.Signals() as sig:
        rem = ff.Remote(shlex.split(a.ssh), a.remote, sig, say)
        try:
            rc, line = Run(a, rem, root).run(shards, out)
            print(f"gate-pytest-farm: {line}", flush=True)
            return rc
        except ff.Cancelled:
            say("cancelled (this run's jobs are cancelled and its folder deleted)")
            return 130
        except (NoVerdict, ff.FarmError, ff.FarmFull) as e:
            say(f"error: {e}")
            print(f"gate-pytest-farm: no verdict ({str(e)[:200]})", flush=True)
            return 2
        except Exception as e:      # an uncaught crash would exit 1, which reads as a verdict (review m7-gatefarm1 P1)
            say(f"error: crashed: {type(e).__name__}: {e}")
            print(f"gate-pytest-farm: no verdict (crashed: {type(e).__name__}: {str(e)[:160]})", flush=True)
            return 2


# MJS production entry; legacy archive/SSH controls remain callable only by tests.
sys.path.insert(0, str(ROOT / 'tools/mjs'))
import suite as mjs_suite
import tip_policy

MJS_RUNS = Path('/mjs/runs/mml-mjswire1-pytest')


def allowed_files(files, root):
    allowed = set()
    for line in (Path(root) / 'config/gate_pytest.tsv').read_text().splitlines():
        fields = line.split('\t')
        if len(fields) > 1 and fields[1] == 'farm':
            allowed.add(fields[0])
    if not files or len(files) != len(set(files)) or any(
            not re.fullmatch(r'tests/test_[A-Za-z0-9_]+\.py', f) or f not in allowed
            or not (Path(root) / f).is_file() for f in files):
        raise ValueError('only distinct committed class-farm test files are allowed')


def mjs_shard_worker(payload, root=ROOT):
    import base64
    spec = json.loads(base64.urlsafe_b64decode(payload))
    if not re.fullmatch(r'[0-9a-f]{16}', spec['token']) or not re.fullmatch(r'farm\d{2}-a[01]', spec['shard']):
        raise ValueError('bad shard identity')
    actual = subprocess.check_output(['git','rev-parse','HEAD'], cwd=root, text=True).strip()
    if actual != spec['rev']:
        raise ValueError('shard revision mismatch')
    allowed_files(spec['files'], root)
    out = MJS_RUNS / spec['token'] / spec['shard']
    stage = out.with_name(out.name + '.tmp')
    stage.mkdir(parents=True)
    log = stage / 'pytest.log'
    with log.open('w') as stream:
        p = subprocess.run(['nice',sys.executable,'-m','pytest','-q','-p','no:cacheprovider','-rs',
            '--junitxml=' + str(stage / 'junit.xml'), '--basetemp=' + str(Path(os.environ['TMPDIR']) / spec['shard']),
            *spec['files']], cwd=root, stdout=stream, stderr=subprocess.STDOUT, timeout=spec['timeout'])
    if p.returncode not in (0, 1):
        raise ValueError('pytest provided no test verdict: ' + str(p.returncode))
    if not (stage / 'junit.xml').is_file():
        raise ValueError('pytest did not produce JUnit evidence')
    (stage / 'result.json').write_text(json.dumps(dict(rev=actual, files=spec['files'], rc=p.returncode)))
    mjs_suite.readable_tree(stage)
    stage.rename(out)
    print('mjs-pytest: ' + json.dumps(dict(shard=spec['shard'], rc=p.returncode, rev=actual)), flush=True)
    print('\n'.join((out / 'pytest.log').read_text().splitlines()[-5:]), flush=True)
    return 0


def mjs_shards(a, shards, root):
    import base64
    rev = mjs_suite.committed(root)
    selected = subprocess.check_output(['git','rev-parse','--verify',a.rev+'^{commit}'], cwd=root, text=True).strip()
    if rev != selected:
        raise ValueError('MJS pytest requires clean HEAD matching --rev')
    allowed_files(a.files, root)
    if not mjs_suite.reachable():
        raise ValueError('MJS unavailable; pytest shards are MJS jobs only '
                         '(user 2026-12-01 22:11); report the MJS gap')
    token = secrets.token_hex(8)
    mjs_suite.shared_run(MJS_RUNS / token)
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    # Remove stale verdicts before any submission; list/revision/rc/log/xml form one obligation.
    for name, files in shards.items():
        for suffix in ('', '.rev', '.rc', '.log', '.xml'):
            path = out / (name + suffix)
            if path.exists() or path.is_symlink(): path.unlink()
        (out / name).write_text('\n'.join(files) + '\n')
    pending = dict(shards)
    groups, failed = [], 0
    deadline = tip_policy.Budget(a.deadline, getattr(a, 'queue_wait_cap', None))
    for attempt in range(2):
        specs = [dict(token=token, shard=name+'-a'+str(attempt), files=files,
                      rev=rev, timeout=a.shard_timeout) for name, files in pending.items()]
        payloads = [base64.urlsafe_b64encode(json.dumps(s).encode()).decode() for s in specs]
        budget = int(deadline.run)
        if budget < 1: raise ValueError('pytest deadline exhausted')
        group = mjs_suite.submit_map(rev, ['.venv/bin/python','tools/orch/gate_pytest_farm.py','--mjs-worker','{}'],
                payloads, cpus=a.cpus, memory=a.mem if attempt == 0 else '24G',
                timeout=min(int(a.shard_timeout)+300, max(1,budget//2) if attempt == 0 else budget),
                key=f'mml-mjswire1-pytest-{rev}-{token}-a{attempt}', name='pytest', priority=getattr(a, 'priority', None))
        groups.append(group)
        result = mjs_suite.wait_group(group, deadline)
        jobs = result['jobs']
        if len(jobs) != len(payloads) or sorted(j.get('item','') for j in jobs) != sorted(payloads):
            raise ValueError('missing or duplicate pytest shard coverage')
        retry = {}
        for job in jobs:
            spec = specs[payloads.index(job['item'])]
            name = spec['shard'].rsplit('-a', 1)[0]
            if attempt == 0 and mjs_suite.retryable(job):
                retry[name] = spec['files']
                continue
            if job.get('state') != 'done' or job.get('exit') != 0:
                raise ValueError('shard did not publish a verdict: ' + job['id'])
            src = MJS_RUNS / token / spec['shard']
            if src.is_symlink() or any((src / f).is_symlink() for f in ('result.json','pytest.log','junit.xml')):
                raise ValueError('symlink in shard output')
            proof = json.loads((src / 'result.json').read_text())
            if proof.get('rev') != rev or proof.get('files') != spec['files'] or type(proof.get('rc')) is not int or proof['rc'] not in (0,1):
                raise ValueError('shard proof mismatch')
            # Publish rc last: readers never accept a partially fetched shard.
            (out / (name+'.rev')).write_text(rev+'\n')
            shutil.copyfile(src / 'pytest.log', out / (name+'.log'))
            shutil.copyfile(src / 'junit.xml', out / (name+'.xml'))
            (out / (name+'.rc')).write_text(str(proof['rc'])+'\n')
            failed += proof['rc']
        pending = retry
        if not pending: break
    if pending: raise ValueError('pytest retry exhausted')
    print(f"gate-pytest-farm: {'FAIL' if failed else 'PASS'} ({rev}: {len(shards)} shards, {failed} failed, groups {','.join(groups)})", flush=True)
    return 1 if failed else 0


def main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description='Run committed class-farm pytest shards on MJS (historical filename).')
    ap.add_argument('files', nargs='*')
    ap.add_argument('--out')
    ap.add_argument('--rev', default='HEAD')
    ap.add_argument('--times', default=str(Path(root) / '.team/orch/pytest-times.tsv'))
    ap.add_argument('--shards', type=int, default=None)
    ap.add_argument('--cpus', type=int, default=2)
    ap.add_argument('--mem', default='12G')
    ap.add_argument('--shard-timeout', type=float, default=2400)
    ap.add_argument('--deadline', type=float, default=10800)
    tip_policy.options(ap)
    ap.add_argument('--plan-only', action='store_true')
    ap.add_argument('--mjs-worker', help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    try:
        if a.mjs_worker: return mjs_shard_worker(a.mjs_worker, root)
        if not a.out or not a.files or (a.shards is not None and not 1 <= a.shards <= 4) or not 1 <= a.cpus <= 16 or not ff.SIZE_RE.fullmatch(a.mem) or not 0 < ff.mem_bytes(a.mem) <= 24*(1<<30):
            raise ValueError('--out and files required; --shards 1..4, --cpus 1..16, --mem SIZE')
        if not all(math.isfinite(v) and 1 <= v <= 14400 for v in (a.deadline,a.shard_timeout)):
            raise ValueError('timeouts must be finite and 1..14400 seconds')
        allowed_files(a.files, root)
        shards = {f'farm{i:02d}': files for i, files in enumerate(plan(a.files, load_times(a.times), a.shards, max_shards=4))}
        if a.plan_only:
            Path(a.out).mkdir(parents=True, exist_ok=True)
            for name, files in shards.items(): (Path(a.out)/name).write_text('\n'.join(files)+'\n')
            return 0
        return mjs_shards(a, shards, root)
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        print('gate-pytest-farm: no verdict (MJS): ' + str(error), flush=True)
        return 2


if __name__ == "__main__":
    sys.exit(main())
