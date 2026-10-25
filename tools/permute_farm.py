#!/usr/bin/env python3
"""decomp-permuter for one function on the compute farm (docs/commands.md; the farm twin of `tools/permute.sh`).

  .venv/bin/python tools/permute_farm.py FUNC [--unit NAME] [--time 10m] [--cores 8] [--out DIR] [--deadline S] [--queue-wait S] [--remote USER@HOST] [--mem 1G] [--version us]

Use it where you would run `tools/permute.sh FUNC --unit U --time T`: the same preparation (`permute.prepare`: base.c, compile.sh, settings.toml, target.o in
`build/us/permute/FUNC/nonmatchings/FUNC/`), the search runs on the farm instead of this machine, and the answer lands in the same folder: `output-<score>-<n>/
{source.c,score.txt,diff.txt}` and the same last line, `permute: best result: .../source.c (permuter score N); then ...` (score 0 = a hit) or `permute: no
output written ...`. `--out DIR` puts the answer in DIR instead (default: the prepared folder). `make` and `make expected` must have run, as for permute.sh.

What goes where (user's decisions of 2026-10-23, as `functest_farm.py`): the run's files (the four package files, the job script) are in a folder of their own on
the container, `<runs dir>/pf-<token>/` (default /farm/home/chris/mml/runs), made for this run and deleted, with the check that it is gone, on every exit path
(success, error, Ctrl-C, SIGTERM). The compilers, maspsx, the permuter and its venv are the game-free toolchain folder `/farm/home/chris/mml` (built by
`.team/swarm-next/permfarm3.sh cluster-setup` / `permfarm.sh cluster-setup`); this tool compares the hashes of maspsx and the permuter with this tree's first and
refuses (exit 2) when they differ. Nothing is stored on the container's own disk. The package holds game code (target.o), so it lives only on the farm NFS.

One job: `farm run -d --key mml-pm-<token>-a1 -c CORES -m MEM -t ... --where WHERE` from the run folder, the permuter with `-j CORES --stop-on-zero` under `timeout --time`. No `--avx2` (nothing in the
toolchain needs it: static i386 compilers, Python packages that dispatch at run time; `--avx2` restores the Ryzen-only rule). `--where any` (the default) also lets the farm use the node chris-box,
which has its own copy of the farm folder: the run folder is put in both copies and the toolchain folder is copied once to the node's copy (again only when its files differ), as `functest_farm.py`
stages its runs; the answer is read from the side where the job ran. `--where nfs` = the lab machines only, `--where local` = the node only.
Waiting costs nothing (`farm wait ID --timeout 300` over ssh in a loop; a timeout is never a resubmit). A job that is `lost` or died of `out of memory` is
resubmitted ONCE (key `-a2`, memory x1.5, at most 6G). This run's job is the one whose cwd is its run folder and whose key starts with its token: the farm's
records decide, only that id is ever cancelled (`farm cancel --wait --timeout 60 ID`), never `--all`. Several runs (other lanes, `permfarm.sh`'s feeder,
`make pc-test-farm`) go at the same time: no lock, a token each.

Cores: the account has 32 cores and 64 jobs for ALL lanes. `--cores` defaults to 8 (at most 16, the farm's per-job limit). When the farm is full the job queues
(`farm ls` shows `queued`, `waiting 3m25s`): this tool keeps waiting, and the time in the queue does not count against the run: `--queue-wait` seconds at most in
the queue (default 6 h, then the job is cancelled and the exit is 2), then `--deadline` seconds from the job's recorded START (the farm's `started`, not the first poll that sees it; default time + 30 min: the permuter's own
`timeout` ends the search at `--time`, the deadline is only the safety net for a job that does not end; then the job is cancelled and the exit is 2). (Until
2026-10-25 the deadline counted from the submit: runs that queued for 30 to 35 minutes were cancelled with 30 minutes of their search left.) One budget per run: `--deadline` + `--queue-wait` (together at most 2 days) is counted once from the start of the run, and a resubmit after a lost or out-of-memory job gets what is left of it, never fresh time (no retry when less than `--time` is left). A search of 10 minutes on 8 cores is about 80 core-minutes of the quota: use a short `--time` and a few cores for a first look.

Exit 0 a result (or none better) came back, 2 a setup or farm error (no verdict; fall back to `tools/permute.sh`), 130 cancelled with the cleanup confirmed.
"""
import argparse
import hashlib
import io
import json
import os
import re
import secrets
import shlex
import signal
import subprocess
import sys
import tarfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import functest_farm as ff  # noqa: E402  (Remote, Signals, FarmError, Cancelled, make_tar, q: shared with the function tests)
import permute as pm  # noqa: E402

REMOTE = ff.REMOTE
RUNS_DIR = ff.RUNS_DIR
TOOL_DIR = "/farm/home/chris/mml"           # the game-free toolchain folder (permfarm.sh cluster-setup)
KEY_PREFIX = "mml-pm-"
FILES = ("base.c", "compile.sh", "settings.toml", "target.o")
MAXBYTES = 4 << 20
MAX_CORES = 16
WAIT_SECS = 300
STALE_RUN_SECS = 12 * 3600
PRUNE_MINS = 2 * 24 * 60              # a toolchain version nobody has used for this long goes
RUN_RE = re.compile(r"^pf-[0-9a-f]{16}$")
MAX_WAIT = 2 * 86400              # s: the longest --deadline + --queue-wait together; one run (its retry included) ends inside this budget, well before its references count as dead (REF_LIVE_MINS)
REF_LIVE_MINS = 7 * 24 * 60       # a run's reference to a toolchain version counts this long (a run lasts hours; one killed with -9 leaves its reference, which then pins the version for no longer)
FUNC_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]{0,63}$")
SIGNED = ("tools/maspsx/maspsx.py", "tools/decomp-permuter/permuter.py")     # always compared with the toolchain folder's copies (see toolchain_manifest for the rest)
PY_TREES = ("tools/maspsx/maspsx", "tools/maspsx/aspsx", "tools/decomp-permuter/src", "tools/decomp-permuter/perm_pycparser")   # their modules decide the scores too
DATA_FILES = ("tools/decomp-permuter/default_weights.toml",)   # the only non-.py file either tool reads at run time (src/helpers.py: get_default_randomization_weights)
CC1_RE = re.compile(r"bin/[A-Za-z0-9._+-]+/cc1\b")


def refs_dir(parent, base):
    """The folder of the references to the versions `<parent>/<base>-v*`: hidden and not matching `<base>*`, so no version glob and no prune sees it."""
    return f"{parent}/.{base}-refs"


def ref_path(parent, base, vsuffix, run_name):
    return f"{refs_dir(parent, base)}/{vsuffix}.{run_name}"


def add_ref_cmd(parent, base, vsuffix, run_name):
    """Shell: record that run `run_name` uses version `<base><vsuffix>`, under the lock the prune takes (a prune that began first has finished, one that begins later sees the file)."""
    d, f = refs_dir(parent, base), ref_path(parent, base, vsuffix, run_name)
    return f"mkdir -p -- {ff.q(d)} && {{ flock 9 && touch -- {ff.q(f)}; }} 9>{ff.q(d + '/.lock')}"


def prune_cmd(parent, base, keep_suffix, links):
    """Shell: under the lock, remove the versions `<parent>/<base>-v*` (container side: the links) untouched for PRUNE_MINS that no live reference names (a file `-v<version>.pf-<token>` in
    refs_dir younger than REF_LIVE_MINS; `pf-*` for the permuter, `ad-*` for autodecomp), and the references of what it removed. Without `flock` nothing is removed."""
    d = refs_dir(parent, base)
    test = "[ -L \"$v\" ]" if links else "[ -e \"$v\" ] || [ -L \"$v\" ]"
    rm = "rm -f --" if links else "rm -rf --"
    return (f"command -v flock >/dev/null || exit 0; mkdir -p -- {ff.q(d)} && "
            f"( flock 9 || exit 0; for v in {ff.q(parent + '/' + base + '-v')}*; do {test} || continue; n=${{v##*/}}; s=${{n#{ff.q(base)}}}; "
            f"[ \"$s\" = {ff.q(keep_suffix)} ] && continue; "
            f"[ -n \"$(find \"$v\" -maxdepth 0 -mmin +{PRUNE_MINS})\" ] || continue; "
            f"[ -z \"$(find {ff.q(d)} -maxdepth 1 \\( -name \"$s.pf-*\" -o -name \"$s.ad-*\" \\) -mmin -{REF_LIVE_MINS} | head -n 1)\" ] || continue; "
            f"{rm} \"$v\"; find {ff.q(d)} -maxdepth 1 \\( -name \"$s.pf-*\" -o -name \"$s.ad-*\" \\) -delete; done; "
            f"find {ff.q(d)} -maxdepth 1 \\( -name '*.pf-*' -o -name '*.ad-*' \\) -mmin +{REF_LIVE_MINS} -delete ) 9>{ff.q(d + '/.lock')}; true")


PFJOB = r'''#!/bin/bash
# pfjob.sh SECS: the permuter on the package in this run folder (pkg/), under timeout; leaves pkg/permuter.log and pkg/job.txt. Nothing but the package is read.
set -u
run=$(cd "$(dirname "$(readlink -f "$0")")" && pwd -P)
secs=${1:-}; case $secs in ''|*[!0-9]*) echo "pfjob: bad time"; exit 3;; esac
tool=${PF_TOOL:?}; cd "$tool" || exit 3
pkg=$run/pkg; out=$run/permuter.raw; peak=$run/peak; echo 0 > "$peak"
( while :; do s=$(ps -eo rss= | awk '{s+=$1} END{print s+0}'); read -r m < "$peak"; [ "$s" -gt "$m" ] && echo "$s" > "$peak"; sleep 2; done ) &
sp=$!; SECONDS=0
timeout -s TERM -k 20 "$secs" "$tool/.venv/bin/python" tools/decomp-permuter/permuter.py "$pkg" -j "${FARM_CPUS:-1}" --stop-on-zero > "$out" 2>&1
rc=$?
kill "$sp" 2>/dev/null; wait "$sp" 2>/dev/null
tr '\r' '\n' < "$out" | awk '/base score/ && !b {print; b=1; next} /^iteration/ {last=$0; next} n < 40 {print; n++} END {if (last != "") print last}' > "$pkg/permuter.log"
pk=$(cat "$peak" 2>/dev/null); pk=${pk:-0}
echo "node=${FARM_NODE:-?} cpus=${FARM_CPUS:-1} rc=$rc secs=$SECONDS peak_kb=$pk" > "$pkg/job.txt"
rm -f "$out" "$peak"
echo "pfjob rc=$rc node=${FARM_NODE:-?} secs=$SECONDS peak_mb=$((pk / 1024))"
[ "$rc" = 124 ] && exit 0
exit "$rc"
'''


def sha1_file(p):
    import hashlib
    return hashlib.sha1(Path(p).read_bytes()).hexdigest()


def read_package(d):
    """{name: bytes} of the four files of a prepared package: regular files, not links, at most 4 MB."""
    files = {}
    for name in FILES:
        p = Path(d) / name
        if p.is_symlink() or not p.is_file():
            raise ff.FarmError(f"{p} is not a regular file")
        if p.stat().st_size > MAXBYTES:
            raise ff.FarmError(f"{p} is over {MAXBYTES >> 20} MB: not sent")
        files[name] = p.read_bytes()
    return files


def toolchain_manifest(root, compile_sh):
    """Sorted tree-relative paths of the files whose bytes decide a score: the two launchers, the maspsx and permuter modules, and the compiler binaries the
    package's compile.sh names (every bin/gcc-*/cc1 when it names none)."""
    root = Path(root)
    rels = set(SIGNED) | set(DATA_FILES)
    for tree in PY_TREES:
        rels.update(str(f.relative_to(root)) for f in (root / tree).rglob("*.py") if f.is_file() and "__pycache__" not in f.parts and "tests" not in f.parts and "test" not in f.parts)
    named = CC1_RE.findall(compile_sh.decode(errors="replace"))
    rels.update(named if named else (str(f.relative_to(root)) for f in root.glob("bin/gcc-*/cc1")))
    return sorted(rels)


def farm_compile_sh(data, tool_dir):
    """compile.sh with its `cd <this tree>` line replaced by the toolchain folder as a farm job sees it: the full absolute path, shell-quoted."""
    lines = data.decode().split("\n")
    idx = [i for i, l in enumerate(lines) if l.startswith("cd ")]
    if len(idx) != 1:
        raise ff.FarmError("compile.sh has no single `cd` line: not sent")
    lines[idx[0]] = f"cd {shlex.quote(str(tool_dir))}"
    return "\n".join(lines).encode()


def parse_time(text):
    return pm.parse_time(text)


class Run:
    def __init__(self, a, rem, files, seconds, tag=""):
        self.a, self.rem, self.files, self.seconds = a, rem, files, seconds
        self.tag = tag                      # the Servbot task (asked once, by main); "" = none
        self.token = secrets.token_hex(8)
        self.name = f"pf-{self.token}"
        self.cwd = f"{a.runs_dir}/{self.name}"
        self.prefix = ff.run_prefix(KEY_PREFIX, self.token, tag)
        self.created = False
        self.submitting = False
        self.where = a.where                # what the submit says (`any`, `nfs`, `local`); `any` becomes `nfs` when the node cannot be used
        self.node = None                    # the ff.Node whose copy of the folder this run uses (None: the lab machines only)
        self.node_cwd = self.node_tool = None
        self.job_tool = a.tool_dir          # the toolchain folder as the jobs see it: the container's own, or (a node run) the versioned copy this run verified
        self.created_node = False
        self.tmp_tool = None
        self.hard_end = None                # time.monotonic() when this run's one budget (--deadline + --queue-wait, fixed at the start of execute) is spent; every attempt waits inside it
        self.refs = []                      # (remote, path) of the reference files this run wrote for the toolchain versions it uses (removed in cleanup)

    def say(self, msg):
        print(f"permute_farm: {msg}", file=sys.stderr, flush=True)

    def check_tools(self):
        a, rem = self.a, self.rem
        tool = a.tool_dir
        rels = toolchain_manifest(ROOT, self.files["compile.sh"])
        listing = " ".join(ff.q(r) for r in rels)
        rc, out, err = rem.text(f"mkdir -p {ff.q(a.runs_dir)} && test -d {ff.q(tool + '/bin')} && test -x {ff.q(tool + '/.venv/bin/python')} && cd {ff.q(tool)} && {{ sha1sum -- {listing} 2>/dev/null || true; }}")
        if rc != 0:
            raise ff.FarmError(f"the toolchain folder {tool} on {a.remote} is missing or unreachable (exit {rc}): run `.team/swarm-next/permfarm.sh cluster-setup` ({err.strip()[:120]})")
        theirs = {l.split(None, 1)[1].strip().lstrip("*"): l.split()[0] for l in out.splitlines() if len(l.split(None, 1)) == 2}
        for rel in rels:
            if theirs.get(rel) != sha1_file(ROOT / rel):
                raise ff.FarmError(f"{rel} differs from the toolchain folder's copy (or is missing there): re-run `permfarm.sh cluster-setup` (or use tools/permute.sh)")

    def setup_node(self):
        """`any` and `local` use the node's own copy of the files: find its paths and put the toolchain there (once; again only when it differs from the container's, which
        check_tools has just compared with this tree). A node that cannot be used: `any` says so and goes on with `nfs`, `local` fails."""
        a = self.a
        if self.where == "nfs":
            return
        try:
            node = ff.probe_node(a, ff.Remote(a.ssh, a.node_host, self.rem.sig, None))
            tool = a.node_tool_dir
            if not tool:
                suffix = a.runs_dir.removeprefix("/farm/home")
                if not node.runs_dir.endswith(suffix):
                    raise ff.NodeError(f"cannot place the toolchain folder in the node's copy ({node.runs_dir} does not end with {suffix})")
                tool = node.runs_dir[:-len(suffix)] + a.tool_dir.removeprefix("/farm/home")
            vsuffix = self.ensure_node_tools(node, tool)
            self.pin_container(vsuffix)
        except ff.NodeError as e:
            if self.where == "local":
                raise ff.FarmError(f"--where local: {e}") from e
            self.say(f"the node {a.node_name} is not used for this run ({e}); going on with --where nfs (the lab machines)")
            self.where = "nfs"
            return
        self.node, self.node_tool = node, tool + vsuffix
        self.job_tool = a.tool_dir + vsuffix
        self.node_cwd = f"{node.runs_dir}/{self.name}"
        self.say(f"the node {node.name} takes jobs from its own copy ({node.runs_dir}, toolchain {self.node_tool}); --where {self.where}")

    def pin_container(self, vsuffix):
        """A job of an `any` run may land on a lab machine, which needs the pinned path too: a link to the container's folder (the one check_tools has compared)."""
        a = self.a
        pin = a.tool_dir + vsuffix
        cparent, cbase = a.tool_dir.rsplit("/", 1)
        self.refs.append((self.rem, ref_path(cparent, cbase, vsuffix, self.name)))
        rc, out, err = self.rem.text(add_ref_cmd(cparent, cbase, vsuffix, self.name) + f" && ln -sfn -- {ff.q(a.tool_dir)} {ff.q(pin)}")
        if rc != 0:
            raise ff.NodeError(f"cannot make {pin} on {a.remote} (exit {rc}): {err.strip()[:200]}")

    def ensure_node_tools(self, node, tool):
        """Returns the suffix `-v<version>` of the node's toolchain folder this run uses: `<tool>-v<version>`, a sibling of the node's toolchain folder, never a replacement of it
        (the run folders of other jobs live inside it by default, and a folder a running job uses is never swapped). <version> names the sha1 list of check_tools (the bytes that
        decide a score). That folder has those bytes and a venv; else the container's folder (already compared with this tree) is copied there whole, except the run folders,
        packages and ledger, unpacked beside it and moved in. Nothing is deleted but this run's own unpacking folder and the versions untouched for two days that no run began in the last week names (a reference file per run in a hidden folder beside the toolchain, written before the version is looked at and removed when the run ends; prune and reference writes take one lock)."""
        a, rem = self.a, self.rem
        rels = toolchain_manifest(ROOT, self.files["compile.sh"])
        listing = " ".join(ff.q(r) for r in rels)
        want = {r: sha1_file(ROOT / r) for r in rels}
        vsuffix = "-v" + hashlib.sha1("".join(f"{r} {want[r]}\n" for r in sorted(want)).encode()).hexdigest()[:12]
        vtool = tool + vsuffix
        parent, base = tool.rsplit("/", 1)
        self.refs.append((node.rem, ref_path(parent, base, vsuffix, self.name)))
        rc, out, err = node.rem.text(add_ref_cmd(parent, base, vsuffix, self.name), timeout=120)      # before anything else: from here on no other run's prune takes this version
        if rc != 0:
            raise ff.NodeError(f"cannot record this run's use of {vtool} on {node.name} (exit {rc}): {err.strip()[:200]}")

        def same():
            rc, out, err = node.rem.text(f"cd {ff.q(vtool)} && test -L .venv/bin/python && {{ sha1sum -- {listing} 2>/dev/null || true; }}", timeout=300)
            if rc != 0:
                return False
            theirs = {l.split(None, 1)[1].strip().lstrip("*"): l.split()[0] for l in out.splitlines() if len(l.split(None, 1)) == 2}
            return all(theirs.get(r) == h for r, h in want.items())

        if not same():
            self.say(f"copying the toolchain folder to {node.name} ({vtool}; once, until the toolchain changes)")
            rc, blob, err = rem.run(f"cd {ff.q(a.tool_dir)} && tar -cf - --exclude=./runs --exclude=./pkg --exclude=./ledger --exclude=__pycache__ .", timeout=600)
            if rc != 0 or not blob:
                raise ff.FarmError(f"cannot read the toolchain folder {a.tool_dir} (exit {rc}): {err.strip()[:200]}")
            tmp = Path(os.environ.get("TMPDIR", "/tmp")) / f"permute-farm-tool-{self.token}.tar"
            self.tmp_tool = tmp
            tmp.write_bytes(blob)
            new = f"{vtool}.new-{self.token}"
            try:
                # `mv -T` onto a folder that is there already fails: a run that finished the same copy first wins, and same() below judges it
                rc, out, err = node.rem.text(f"rm -rf -- {ff.q(new)} && mkdir -p -- {ff.q(new)} && tar --no-same-owner -xf - -C {ff.q(new)} && {{ mv -T -- {ff.q(new)} {ff.q(vtool)} || [ -d {ff.q(vtool)} ]; }}; rc=$?; rm -rf -- {ff.q(new)}; exit $rc", stdin_path=tmp, timeout=600)
            finally:
                tmp.unlink(missing_ok=True)
                self.tmp_tool = None
            if rc != 0:
                raise ff.NodeError(f"cannot copy the toolchain to {node.name} (exit {rc}): {err.strip()[:200]}")
            if not same():
                raise ff.NodeError(f"the toolchain copy {vtool} on {node.name} differs from this tree's after the copy")
        # in use now: the mtime says so, and this run's reference file; other versions go after two days unless a run that began less than a week ago names them (under the lock)
        node.rem.text(f"touch -- {ff.q(vtool)}; " + prune_cmd(parent, base, vsuffix, links=False), timeout=120)
        cparent, cbase = a.tool_dir.rsplit("/", 1)
        self.rem.text(prune_cmd(cparent, cbase, vsuffix, links=True), timeout=120)
        return vsuffix

    def stage(self):
        a = self.a
        files = {f"pkg/{n}": (d, 0o755 if n == "compile.sh" else 0o644) for n, d in self.files.items()}
        files["pkg/compile.sh"] = (farm_compile_sh(self.files["compile.sh"], self.job_tool), 0o755)
        files["pfjob.sh"] = (PFJOB.encode(), 0o755)
        blob = ff.make_tar(files)
        tmp = Path(os.environ.get("TMPDIR", "/tmp")) / f"permute-farm-{self.token}.tar"
        tmp.write_bytes(blob)
        try:
            self.created = True            # before the mkdir: a lost reply still gets its removal
            rc, out, err = self.rem.text(f"mkdir -p {ff.q(self.cwd)} && cd -- {ff.q(self.cwd)} && pwd -P")
            if rc != 0 or out.strip() != self.cwd:
                raise ff.FarmError(f"cannot make the run folder {self.cwd} (exit {rc}, canonical {out.strip()!r}): {err.strip()[:200]}")
            rc, out, err = self.rem.text(f"cd {ff.q(self.cwd)} && tar --no-same-owner -xf -", stdin_path=tmp)
            if rc != 0:
                raise ff.FarmError(f"cannot stage the package (exit {rc}): {err.strip()[:200]}")
            if self.node:                   # the same files at the same path in the node's copy: a job placed there finds its package and its script
                self.created_node = True
                rc, out, err = self.node.rem.text(f"mkdir -p {ff.q(self.node_cwd)} && cd -- {ff.q(self.node_cwd)} && pwd -P")
                if rc != 0 or out.strip() != self.node_cwd:
                    raise ff.FarmError(f"cannot make the run folder {self.node_cwd} on {self.node.name} (exit {rc}, canonical {out.strip()!r}): {err.strip()[:200]}")
                rc, out, err = self.node.rem.text(f"cd {ff.q(self.node_cwd)} && tar --no-same-owner -xf -", stdin_path=tmp)
                if rc != 0:
                    raise ff.FarmError(f"cannot stage the package on {self.node.name} (exit {rc}): {err.strip()[:200]}")
        finally:
            tmp.unlink(missing_ok=True)

    def job_key(self, attempt):
        return ff.tagged_key(self.prefix, attempt, self.tag)

    def submit(self, attempt, mem):
        a = self.a
        key = self.job_key(attempt)
        secs = self.seconds
        cmd = (f"run -d --key {ff.q(key)} -c {a.cores} -m {mem} -t {secs + 300}s --where {self.where}{' --avx2' if a.avx2 else ''}{f' --node {ff.q(a.machine)}' if a.machine else ''} -n mml-pm -e PF_TOOL={ff.q(self.job_tool)} bash pfjob.sh {secs}")
        self.submitting = True
        for k in range(4):
            rc, out, err = self.rem.farm(self.cwd, cmd, timeout=120)
            if rc > 0 and rc != 255:
                raise ff.FarmError(f"`farm run` was rejected (exit {rc}): {(err or out).strip()[:300]}")
            ids = re.findall(r"^[0-9a-z]{6,12}$", out, re.M)
            if rc == 0 and ids:
                return ids[-1]
            self.say(f"doubtful reply to `farm run` (exit {rc}); sending the identical command again (same key {key})")
            time.sleep(0 if os.environ.get("PERMUTE_FARM_FAST") else min(2 ** k, 5))
        recs = self.rem.records(self.cwd, key)
        if len({r["id"] for r in recs}) != 1:
            raise ff.FarmError(f"submit not confirmed (the farm's records show {len(recs)} job(s) for key {key})")
        return recs[0]["id"]

    def observe(self, job):
        """(record, readable): the farm's record of `job` when it has left the queue (running, or already ended), else None; readable is False when the records could not be read."""
        try:
            rec = self.record(job)
        except ff.FarmError as e:
            self.say(f"cannot read the job's record ({e}); still waiting")
            return None, False
        if rec.get("started") or rec.get("state") in ("running", "done", "failed", "lost"):
            return rec, True
        return None, True

    def wait(self, job):
        """Wait for `job`: at most --queue-wait seconds while it is queued, then at most --deadline seconds counted from the job's RECORDED start (`started` in the farm's
        record; the first poll that sees it running may come minutes later). Queue time is never run time. A poll while the job is not yet seen running lasts at most
        --deadline seconds too, and records that stay unreadable for --deadline seconds end the run (a running job must not keep the queue limit)."""
        a = self.a
        errors = 0
        submitted = time.monotonic()
        hard_end = self.hard_end if self.hard_end is not None else float("inf")
        queue_end, run_end, blind_since = min(submitted + a.queue_wait, hard_end), None, None
        while True:
            now = time.monotonic()
            limit_at = queue_end if run_end is None else run_end
            if now >= limit_at:
                if now >= hard_end:
                    raise ff.FarmError(f"run budget: {a.deadline + a.queue_wait:g} s (--deadline + --queue-wait) from the start of the run are spent, retry included (the job is cancelled)")
                if run_end is None:
                    raise ff.FarmError(f"queue limit: the job was still waiting for a node after {a.queue_wait:g} s (it is cancelled)")
                raise ff.FarmError(f"deadline: the job had not ended {a.deadline:g} s after it started (it is cancelled)")
            left = max(1, min(WAIT_SECS, int(limit_at - now)))
            if run_end is None:
                left = max(1, min(left, int(a.deadline)))
            rc, out, err = self.rem.farm(self.cwd, f"wait {ff.q(job)} --timeout {left}", timeout=left + 60)
            if rc in (0, 1):
                return rc
            if rc == 124:
                errors = 0
                if run_end is None:
                    rec, readable = self.observe(job)
                    now = time.monotonic()
                    if not readable:
                        blind_since = now if blind_since is None else blind_since
                        if now - blind_since >= a.deadline:
                            raise ff.FarmError(f"the farm's records of job {job} were unreadable for {a.deadline:g} s: no way to tell whether it runs (it is cancelled)")
                    else:
                        blind_since = None
                    if rec and rec.get("state") != "running":
                        self.say(f"job {job} is running on {rec.get('node', '?')} after {int(now - submitted)} s in the queue (ended already: no deadline)")
                        continue            # ended already: the next `farm wait` returns its exit at once, no deadline applies
                    if rec:
                        # elapsed run time from the farm's recorded start; never more than the time since this submit (a clock that differs from the farm's cannot grant or take more)
                        started = rec.get("started")
                        since_submit = now - submitted
                        ran = since_submit if not started else min(since_submit, max(0.0, time.time() - float(started)))
                        run_end = min(now + a.deadline - ran, hard_end)
                        queued = since_submit - ran
                        self.say(f"job {job} is running on {rec.get('node', '?')} after {int(queued)} s in the queue; deadline {a.deadline:g} s from its start, {max(0, int(a.deadline - ran))} s left")
                continue
            errors += 1
            self.say(f"`farm wait` gave exit {rc}: {(err or out).strip()[:120]} ({errors}/10)")
            if errors >= 10:
                raise ff.FarmError(f"`farm wait` failed {errors} times in a row (last exit {rc})")
            time.sleep(0 if os.environ.get("PERMUTE_FARM_FAST") else 5)

    def record(self, job):
        for r in self.rem.records(self.cwd, self.prefix):
            if r.get("id") == job:
                return r
        return {}

    def fetch(self, dest, node=False):
        """The permuter's output-*/ folders, permuter.log and job.txt of the run folder's pkg/ into `dest` (only those names, regular files, small), from the node's copy
        of the run folder when the job ran there, else from the container's."""
        rem, cwd = (self.node.rem, self.node_cwd) if node else (self.rem, self.cwd)
        rc, blob, err = rem.run(f"cd {ff.q(cwd + '/pkg')} && tar -cf - $(ls -d output-* 2>/dev/null) permuter.log job.txt 2>/dev/null", timeout=300)
        if rc not in (0, 2) or not blob:
            raise ff.FarmError(f"cannot fetch the results (exit {rc}): {err.strip()[:200]}")
        got = {}
        with tarfile.open(fileobj=io.BytesIO(blob), mode="r") as tf:
            for m in tf:
                name = m.name.lstrip("./")
                if not m.isreg() or m.size > 16 << 20:
                    continue
                if not re.fullmatch(r"(output-[0-9]+-[0-9]+/(source\.c|score\.txt|diff\.txt)|permuter\.log|job\.txt)", name):
                    continue
                got[name] = tf.extractfile(m).read()
        dest = Path(dest)
        for name, data in got.items():
            p = dest / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(data)
        return got

    def cleanup(self):
        """Cancel this run's active job, delete the run folder, check it is gone. Returns a list of problems."""
        problems = []
        remotes = [self.rem] + ([self.node.rem] if self.node else [])      # after a signal the shared flag stays set: neither client may abort the cleanup
        was = [r.cancellable for r in remotes]
        for r in remotes:
            r.cancellable = False
        try:
            try:
                if self.submitting:
                    left = []
                    for r in self.rem.records(self.cwd, self.prefix, active=True):
                        rc, out, err = self.rem.farm(self.cwd, f"cancel --wait --timeout 60 {ff.q(r['id'])}", timeout=100)
                        if rc != 0:
                            left.append(r["id"])
                    if left:
                        problems.append(f"job not confirmed cancelled: {', '.join(left)}")
                    still = [r["id"] for r in self.rem.records(self.cwd, self.prefix, active=True)]
                    if still:
                        problems.append(f"job still active: {', '.join(still)}")
            except ff.FarmError as e:
                problems.append(f"cannot list or cancel this run's job: {e}")
            if self.created:
                if problems:
                    problems.append(f"run folder kept: {self.cwd}")
                else:
                    rc, out, err = self.rem.text(f"rm -rf -- {ff.q(self.cwd)}; test ! -e {ff.q(self.cwd)}", timeout=300)
                    if rc != 0:
                        problems.append(f"run folder {self.cwd} still exists (exit {rc})")
            if self.created_node:
                if problems:
                    problems.append(f"run folder kept on {self.node.name}: {self.node_cwd}")
                else:
                    rc, out, err = self.node.rem.text(f"rm -rf -- {ff.q(self.node_cwd)}; test ! -e {ff.q(self.node_cwd)} && {{ rmdir -- {ff.q(self.node.runs_dir)} 2>/dev/null; true; }}", timeout=300)
                    if rc != 0:
                        problems.append(f"run folder {self.node_cwd} on {self.node.name} still exists (exit {rc})")
            if self.tmp_tool:
                self.tmp_tool.unlink(missing_ok=True)
            if not problems:                     # a job not confirmed cancelled may still use its versions: its references stay (and stop counting after REF_LIVE_MINS)
                for rem, path in self.refs:
                    rem.text(f"rm -f -- {ff.q(path)}", timeout=60)
                self.refs = []
        finally:
            for r, c in zip(remotes, was):
                r.cancellable = c
        return problems

    def expire_stale(self):
        """Remove pf-* run folders over 12 hours old that no active job uses (a run killed with -9 leaves one), in the container's folder and in the node's copy."""
        sides = [(self.rem, self.a.runs_dir, "")]
        if self.node:
            sides.append((self.node.rem, self.node.runs_dir, f" on {self.node.name}"))
        for rem, runs_dir, where in sides:
            rc, out, err = rem.text(f"cd {ff.q(runs_dir)} && for d in pf-*; do [ -d \"$d\" ] && [ -n \"$(find \"$d\" -maxdepth 0 -mmin +{STALE_RUN_SECS // 60})\" ] && echo \"$d\"; done; true")
            if rc != 0:
                continue
            old = [d for d in out.split() if RUN_RE.match(d) and d != self.name]
            if not old:
                continue
            rc, out, err = self.rem.farm(self.a.runs_dir, "ls --json --active")      # the farm's records are the container's, for both sides
            if rc != 0:
                continue
            try:
                busy = {str(r.get("cwd")) for r in json.loads(out)}
            except ValueError:
                continue
            for d in old:
                if f"{self.a.runs_dir}/{d}" not in busy:
                    path = ff.q(runs_dir + "/" + d)
                    rem.text(f"rm -rf -- {path}; test ! -e {path}")

    def execute(self, dest):
        a = self.a
        self.hard_end = time.monotonic() + a.deadline + a.queue_wait
        self.check_tools()
        self.setup_node()
        self.expire_stale()
        self.stage()
        mem = a.mem
        job = self.submit(1, mem)
        self.say(f"job {job} submitted ({a.cores} cores, {mem}, {self.seconds} s); waiting")
        rc = self.wait(job)
        rec = self.record(job)
        if rc != 0 or rec.get("state") not in ("done", None):
            reason = str(rec.get("reason") or "")
            retry = rec.get("state") == "lost" or "out of memory" in reason
            if not retry:
                raise ff.FarmError(f"job {job} {rec.get('state', 'ended')}: {reason[:200] or 'no reason in the records'}")
            if "out of memory" in reason:
                mem = f"{min(6144, int(ff.mem_bytes(mem) * 3 / 2) >> 20)}M"
            for rem, cwd in [(self.rem, self.cwd)] + ([(self.node.rem, self.node_cwd)] if self.node else []):
                rem.text(f"cd {ff.q(cwd + '/pkg')} && rm -rf -- output-* permuter.log job.txt")
            if self.hard_end - time.monotonic() < self.seconds:
                raise ff.FarmError(f"job {job} {rec.get('state', 'ended')} ({reason[:100] or 'no reason'}) and the run budget has {max(0, int(self.hard_end - time.monotonic()))} s left, less than --time {self.seconds} s: no retry")
            job = self.submit(2, mem)
            self.say(f"resubmitted once: job {job}, {mem}")
            if self.wait(job) != 0:
                rec = self.record(job)
                raise ff.FarmError(f"job {job} {rec.get('state', 'failed')} again: {str(rec.get('reason') or '')[:200]}")
            rec = self.record(job)
        got = self.fetch(dest, node=bool(self.node) and rec.get("node") == self.node.name)
        if "job.txt" not in got:
            raise ff.FarmError(f"job {job} left no job.txt (it did not run to its end)")
        self.say(f"job {job} on {rec.get('node', '?')}: {got['job.txt'].decode().strip()}")
        return got


def best_of(got):
    best = None
    for name in got:
        m = re.fullmatch(r"output-([0-9]+)-([0-9]+)/source\.c", name)
        if m:
            key = (int(m.group(1)), int(m.group(2)))
            if best is None or key < best[0]:
                best = (key, name.rsplit("/", 1)[0])
    return best


def parse(argv):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("func")
    ap.add_argument("--unit", help="unit name from objdiff.json (needed if several units have FUNC)")
    ap.add_argument("--time", default="10m", help="how long the search runs on the farm (90s, 10m, 1h; default %(default)s)")
    ap.add_argument("--cores", type=int, default=8, help=f"cores of the job and permuter -j (default %(default)s, at most {MAX_CORES})")
    ap.add_argument("--mem", default="1G", help="memory cap of the job (default %(default)s, at most 6G)")
    ap.add_argument("--out", help="put the answer here instead of the prepared permuter folder")
    ap.add_argument("--version", default="us")
    ap.add_argument("--avx2", action="store_true", help="only the machines with AVX2 (the farm's --avx2: no dl360, no aramis-farm); nothing in the permuter's toolchain needs it (default: any machine)")
    ap.add_argument("--machine", default=None, help="force one machine of the farm (`farm nodes`, e.g. dl360; for measurements; `farm run --node`)")
    ap.add_argument("--where", choices=ff.WHERE, default="any", help="which copy of the files the job uses: any = the lab machines and the node chris-box (default; the run folder is put in both copies, the "
                    "toolchain is copied once to the node's), nfs = the lab machines only, local = the node only (default %(default)s)")
    ap.add_argument("--node-host", default=ff.NODE_HOST, help="user@host of the farm node, reached from this machine (default $FARM_NODE_HOST or %(default)s)")
    ap.add_argument("--node-name", default=ff.NODE_NAME, help="the node's id in the farm (default %(default)s)")
    ap.add_argument("--node-config", default=ff.NODE_CONFIG, help="the node's own config on the node (default %(default)s)")
    ap.add_argument("--node-runs-dir", default=None, help="the run folders' parent in the node's copy (default: home_root + the --runs-dir path below /farm/home)")
    ap.add_argument("--node-tool-dir", default=None, help="the toolchain folder in the node's copy (default: home_root + the --tool-dir path below /farm/home)")
    ap.set_defaults(data_dir=ff.DATA_DIR, node_data_dir=None)
    ap.add_argument("--deadline", type=float, default=None, help="seconds the job may run, counted from its start (default --time + 30 min); then it is cancelled, exit 2")
    ap.add_argument("--queue-wait", type=float, default=6 * 3600, help="seconds the job may wait in the farm's queue (default %(default)s); then it is cancelled, exit 2")
    ap.add_argument("--remote", default=REMOTE, help="user@host of the container that has `farm` (default $FARM_REMOTE or %(default)s)")
    ap.add_argument("--ssh", default=os.environ.get("FARM_SSH", "ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30"))
    ap.add_argument("--runs-dir", default=RUNS_DIR)
    ap.add_argument("--tool-dir", default=TOOL_DIR, help="the game-free toolchain folder on the container (default %(default)s)")
    a = ap.parse_args(argv)
    if not ff.HOST_RE.match(a.remote):
        ap.error(f"--remote {a.remote[:40]!r}: expected user@host")
    if a.machine is not None and not ff.NAME_RE.match(a.machine.replace("-", "_")):
        ap.error("--machine: a machine name of `farm nodes`")
    if not ff.HOST_RE.match(a.node_host):
        ap.error(f"--node-host {a.node_host[:40]!r}: expected user@host")
    if not FUNC_RE.match(a.func):
        ap.error("FUNC is not an identifier")
    for opt in ("runs_dir", "tool_dir", "node_runs_dir", "node_tool_dir"):
        v = getattr(a, opt)
        if v is None:
            continue
        if not ff.PATH_RE.match(v) or ".." in v or v.endswith("/") or "//" in v:
            ap.error(f"--{opt.replace('_', '-')} {v[:40]!r}: expected an absolute path of plain names")
    if not 1 <= a.cores <= MAX_CORES:
        ap.error(f"--cores: 1..{MAX_CORES}")
    if not ff.SIZE_RE.match(a.mem) or ff.mem_bytes(a.mem) > ff.mem_bytes("6G"):
        ap.error("--mem: a size such as 1G, at most 6G")
    try:
        a.seconds = parse_time(a.time)
    except Exception as e:  # noqa: BLE001
        ap.error(f"--time {a.time[:20]!r}: {e}")
    a.seconds = int(a.seconds)
    if a.seconds < 1 or a.seconds > 6 * 3600:
        ap.error("--time: 1 s .. 6 h")
    a.deadline = a.deadline or a.seconds + 1800
    if not 0 < a.deadline or not 0 < a.queue_wait or a.deadline + a.queue_wait > MAX_WAIT:
        ap.error(f"--deadline, --queue-wait: each more than 0, together at most {MAX_WAIT} seconds (2 days; one budget for the whole run, the retry included)")
    a.ssh = shlex.split(a.ssh)
    return a


def main(argv=None, root=ROOT):
    a = parse(argv)
    try:
        unit, d = pm.prepare(root, a.func, a.unit, a.version)
    except (pm.PermuteError, pm.diff.DiffError, pm.decompile.DecompError, pm.m2ctx.CtxError) as e:
        print(f"permute_farm: error: {e}", file=sys.stderr)
        return 2
    print(f"permute: {a.func} ({unit['name']}): permuter directory {d.relative_to(root)}", flush=True)
    dest = Path(a.out) if a.out else d
    code, problems, got = 2, [], {}
    sig = ff.Signals()
    with sig:
        rem = ff.Remote(a.ssh, a.remote, sig, None)
        try:
            tag = ff.servbot_tag()
            ff.check_tag(KEY_PREFIX, tag)
            run = Run(a, rem, read_package(d), a.seconds, tag=tag)
        except ff.FarmError as e:
            print(f"permute_farm: {e}", file=sys.stderr)
            return 2
        try:
            got = run.execute(dest)
            code = 0
        except ff.Cancelled:
            code = 130
        except ff.FarmError as e:
            print(f"permute_farm: {e}", file=sys.stderr)
        finally:
            problems = run.cleanup()
    for p in problems:
        print(f"permute_farm: cleanup: {p}", file=sys.stderr)
    if problems:
        if code == 130:
            print("permute_farm: interrupted, and NOT everything was cleaned up (see above); exit 2", file=sys.stderr)
        return 2
    if code == 130:
        print("permute_farm: cancelled", file=sys.stderr)
        return 130
    if code != 0:
        print("permute_farm: no result; fall back to `tools/permute.sh`", file=sys.stderr)
        return 2
    log = got.get("permuter.log", b"").decode("utf-8", "replace").strip()
    if log:
        print(log.splitlines()[-1][:200])
    best = best_of(got)
    shown = lambda p: (dest / p).relative_to(root) if Path(dest).is_absolute() and Path(dest).is_relative_to(Path(root)) else (dest / p)  # noqa: E731
    if best:
        print(f"permute: best result: {shown(best[1])}/source.c (permuter score {best[0][0]}); then `ninja && tools/diff.py {a.func}`")
    else:
        print(f"permute: no output written: nothing scored better than the start. Results go to {shown('output-<score>-<n>')}/")
    return 0


if __name__ == "__main__":
    sys.exit(main())
