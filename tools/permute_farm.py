#!/usr/bin/env python3
"""Permute one committed function on MJS; collect retained results by job ID.

Historical filename retained. The submitting host always prepares the committed
revision in MJS before submitting a search with audited portable inputs.
The old protocol helpers below remain solely for synthetic regression tests.
"""
import argparse
import datetime
import hashlib
import io
import json
import math
import os
import posixpath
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
from mml_temp import scratch
import functest_farm as ff  # noqa: E402  (Remote, Signals, FarmError, Cancelled, make_tar, q: shared with the function tests)
import permute as pm  # noqa: E402

REMOTE = ff.REMOTE
RUNS_DIR = ff.RUNS_DIR
TOOL_DIR = "/farm/home/chris/mml"           # the game-free toolchain folder (permfarm.sh cluster-setup)
SSH_DEFAULT = os.environ.get("FARM_SSH", "ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30")
KEY_PREFIX = "mml-pm-"
FILES = ("base.c", "compile.sh", "settings.toml", "target.o")
MAXBYTES = 4 << 20
MAX_CORES = 16
WAIT_SECS = 300
FINAL_DELETABLE = frozenset(("cancelled", "failed", "lost"))      # the terminal states after which cleanup() may delete a rescued run's folders
STALE_RUN_SECS = 12 * 3600
RESULT_KEEP_SECS = 14 * 86400         # a run folder whose job has ended (pkg/job.txt) stays this long for `--collect`
JOB_RE = re.compile(r"^[0-9a-z]{6,12}$")
RESULT_RE = re.compile(r"(output-[0-9]+-[0-9]+/(source\.c|score\.txt|diff\.txt)|permuter\.log|job\.txt|settings\.toml|run\.txt)")
NOT_WRITTEN = ("settings.toml", "run.txt")      # read for the function's name and the job's id, never put in the permuter folder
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
timeout -s TERM -k 20 "$secs" "$tool/.venv/bin/python" tools/decomp-permuter/permuter.py "$pkg" -j "${MJS_CPUS:-${FARM_CPUS:-1}}" --stop-on-zero @SCORE_OPTIONS@ > "$out" 2>&1
rc=$?
kill "$sp" 2>/dev/null; wait "$sp" 2>/dev/null
tr '\r' '\n' < "$out" | awk '/base score/ && !b {print; b=1; next} /^iteration/ {last=$0; next} n < 40 {print; n++} END {if (last != "") print last}' > "$pkg/permuter.log"
pk=$(cat "$peak" 2>/dev/null); pk=${pk:-0}
echo "node=${MJS_NODE:-${FARM_NODE:-?}} cpus=${MJS_CPUS:-${FARM_CPUS:-1}} rc=$rc secs=$SECONDS peak_kb=$pk" > "$pkg/job.txt"
rm -f "$out" "$peak"
echo "pfjob rc=$rc node=${MJS_NODE:-${FARM_NODE:-?}} secs=$SECONDS peak_mb=$((pk / 1024))"
[ "$rc" = 124 ] && exit 0
exit "$rc"
'''.replace("@SCORE_OPTIONS@", shlex.join(pm.SCORE_OPTIONS))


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
    package's compile.sh names (every bin/gcc-*/cc1 when it names none), plus its absolute-extern wrapper when used."""
    root = Path(root)
    rels = set(SIGNED) | set(DATA_FILES)
    if b"tools/extern_absolute.py" in compile_sh:
        rels.add("tools/extern_absolute.py")
    for tree in PY_TREES:
        rels.update(str(f.relative_to(root)) for f in (root / tree).rglob("*.py") if f.is_file() and "__pycache__" not in f.parts and "tests" not in f.parts and "test" not in f.parts)
    named = CC1_RE.findall(compile_sh.decode(errors="replace"))
    rels.update(named if named else (str(f.relative_to(root)) for f in root.glob("bin/gcc-*/cc1")))
    return sorted(rels)


# The preprocessor word compile.sh starts its pipeline with: the host's configure.CPP (`mipsel-linux-gnu-cpp`, or `cpp-12` on a host
# without it, as Ubuntu 26.04). A farm node may have the other one (the 24.04 nodes have only mipsel-linux-gnu-cpp), so a farm job picks
# its own at run time, the same way configure.CPP does (MML_CPP first). Both give the same output with the build's `-undef -nostdinc`.
# The importer shlex-quotes every token, so the word may be quoted ('/opt/cpp tools/cpp-12'): FIRST_WORD_RE takes a line's whole first
# shell word (unquoted runs, '...' and "..." parts), and its decoded basename decides.
FIRST_WORD_RE = re.compile(r"""^(?:'[^']*'|"(?:[^"\\]|\\.)*"|\\.|[^\s'"\\])+(?=\s|$)""")
CPP_NAME_RE = re.compile(r"mipsel-linux-gnu-cpp|cpp-\d+")
FARM_CPP = '"${MML_CPP:-$(command -v mipsel-linux-gnu-cpp || command -v cpp-12 || echo mipsel-linux-gnu-cpp)}"'


def farm_compile_sh(data, tool_dir):
    """compile.sh with its `cd <this tree>` line replaced by the toolchain folder as a farm job sees it (the full absolute path,
    shell-quoted), and the host's preprocessor word replaced by a run-time choice on the node (FARM_CPP)."""
    lines = data.decode().split("\n")
    idx = [i for i, l in enumerate(lines) if l.startswith("cd ")]
    if len(idx) != 1:
        raise ff.FarmError("compile.sh has no single `cd` line: not sent")
    lines[idx[0]] = f"cd {shlex.quote(str(tool_dir))}"
    lines = [_farm_cpp_line(l) for l in lines]
    return "\n".join(lines).encode()


def _farm_cpp_line(line):
    """The line with its first shell word replaced by FARM_CPP when that word names a preprocessor (CPP_NAME_RE on its basename)."""
    m = FIRST_WORD_RE.match(line)
    if not m:
        return line
    try:
        words = shlex.split(m.group(0))
    except ValueError:
        return line
    if len(words) != 1 or not CPP_NAME_RE.fullmatch(posixpath.basename(words[0])):
        return line
    return FARM_CPP + line[m.end():]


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
        self.keep = False                   # the job ended but its results could not be fetched: the run folders stay for `--collect`
        self.job = None                     # the id of the job this run submitted last (rescue() after a signal)
        self.kept_done = False              # a signal came after that job ended `done` and its result could not be fetched: the folders stay
        self.pending = None                 # (key, attempt) of a `farm run` sent and not yet answered with its id (m7-checkhard2: resolved by its key after a signal)
        self.unconfirmed_key = None         # the key of a submit a signal cut short whose job could not be resolved: the folders stay, the exit names the key
        self.rescued = False                # rescue() ran (a signal) without fetching a result: cleanup() reads the job's final state again before it deletes anything
        self.where = a.where                # what the submit says (`any`, `nfs`, `local`); `any` becomes `nfs` when the node cannot be used
        self.node = None                    # the ff.Node whose copy of the folder this run uses (None: the lab machines only)
        self.node_cwd = self.node_tool = None
        self.job_tool = a.tool_dir          # the toolchain folder as the jobs see it: the container's own, or (a node run) the versioned copy this run verified
        self.created_node = False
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
                raise ff.FarmError(f"{rel} differs from the historical toolchain folder's copy (or is missing there); use the MJS client `tools/permute.sh` (docs/mjs.md). Low-level preparation is `tools/permute.py FUNC --prepare` inside MJS")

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
            new = f"{vtool}.new-{self.token}"
            with scratch("farm") as work:
                tmp = work / "toolchain.tar"
                tmp.write_bytes(blob)
                # `mv -T` onto a folder that is there already fails: a run that finished the same copy first wins, and same() below judges it
                rc, out, err = node.rem.text(f"rm -rf -- {ff.q(new)} && mkdir -p -- {ff.q(new)} && tar --no-same-owner -xf - -C {ff.q(new)} && {{ mv -T -- {ff.q(new)} {ff.q(vtool)} || [ -d {ff.q(vtool)} ]; }}; rc=$?; rm -rf -- {ff.q(new)}; exit $rc", stdin_path=tmp, timeout=600)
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
        with scratch("farm") as work:
            tmp = work / "stage.tar"
            tmp.write_bytes(blob)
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

    def job_key(self, attempt):
        return ff.tagged_key(self.prefix, attempt, self.tag)

    def submit(self, attempt, mem):
        a = self.a
        key = self.job_key(attempt)
        secs = self.seconds
        cmd = (f"run -d --key {ff.q(key)} -c {a.cores} -m {mem} -t {secs + 300}s --where {self.where}{' --avx2' if a.avx2 else ''} -n mml-pm -e PF_TOOL={ff.q(self.job_tool)} bash pfjob.sh {secs}")
        # the key goes out before the command (the sweep's ledger reads it): a signal that cuts the reply short leaves a job only its key names
        self.say(f"submitting attempt {attempt} as key {key} in {self.cwd}")
        self.pending = (key, attempt)
        self.submitting = True
        for k in range(4):
            rc, out, err = self.rem.farm(self.cwd, cmd, timeout=120)
            if rc > 0 and rc != 255:
                raise ff.FarmError(f"`farm run` was rejected (exit {rc}): {(err or out).strip()[:300]}")
            ids = re.findall(r"^[0-9a-z]{6,12}$", out, re.M)
            if rc == 0 and ids:
                self.pending = None         # the caller prints the id before its next remote call
                return ids[-1]
            self.say(f"doubtful reply to `farm run` (exit {rc}); sending the identical command again (same key {key})")
            time.sleep(0 if os.environ.get("PERMUTE_FARM_FAST") else min(2 ** k, 5))
        recs = self.rem.records(self.cwd, key)
        if len({r["id"] for r in recs}) != 1:
            if recs:
                self.keep = True            # a job under this key may hold a result: the folders stay
            raise ff.FarmError(f"submit not confirmed (the farm's records show {len(recs)} job(s) for key {key})")
        self.pending = None
        return recs[0]["id"]

    def resolve_pending(self):
        """After a signal cut a `farm run` short (pending): the job the farm accepted under its key, published like a normal submit (the sweep's
        ledger reads the line), or, when the farm's records do not name exactly one job under the key, the run folders kept and the key said."""
        key, attempt = self.pending
        try:
            recs = self.rem.records(self.cwd, key)
            ids = sorted({r.get("id") for r in recs if r.get("key") == key and r.get("id")})
            why = f"names {len(ids)} jobs in the farm's records"
        except ff.FarmError as e:
            ids, why = [], f"cannot be resolved (the farm's records cannot be read: {e})"
        if len(ids) == 1:
            self.pending, self.job = None, ids[0]
            if attempt == 1:
                self.say(f"job {self.job} submitted (found by its key {key} after a signal cut the reply short)")
            else:
                self.say(f"resubmitted once: job {self.job}, found by its key {key} after a signal cut the reply short")
            self.say(f"collect it later, even if this client is gone: {collect_line(self.a, self.job)}")
            return True
        self.keep = self.kept_done = True
        self.unconfirmed_key = key
        self.say(f"interrupted while submitting attempt {attempt}; key {key} {why}: the run folder {self.cwd} stays (a job under this key may "
                 "exist; it is never deleted unseen)")
        return False

    def note_job(self, job, attempt):
        """`job=ID attempt=N` appended to run.txt in the run folder (both copies): `--collect` finds the folder by it once the farm's records are gone. Not fatal."""
        line = shlex.quote(f"job={job} attempt={attempt}")
        for rem, cwd in [(self.rem, self.cwd)] + ([(self.node.rem, self.node_cwd)] if self.node else []):
            try:
                rem.text(f"printf '%s\\n' {line} >> {ff.q(cwd + '/run.txt')}", timeout=60)
            except ff.FarmError:
                pass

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
        for r in self.rem.records(self.cwd, self.prefix, ids=[job]):
            if r.get("id") == job:
                return r
        return {}

    def fetch(self, dest, node=False):
        """The permuter's output-*/ folders, permuter.log and job.txt of the run folder's pkg/ into `dest` (only those names, regular files, small), from the node's copy
        of the run folder when the job ran there, else from the container's."""
        rem, cwd = (self.node.rem, self.node_cwd) if node else (self.rem, self.cwd)
        got = fetch_pkg(rem, cwd, dest)
        if not got:
            raise ff.FarmError(f"cannot fetch the results: {cwd}/pkg is {'empty' if got == {} else 'gone'}")
        return got

    def rescue(self, dest):
        """After a signal (Cancelled): the result of a job that already ended `done` (the signal came while this client waited for its end or fetched it)
        is never deleted by cleanup(). Fetched into `dest` when it can be ({name: bytes} returned, the run then ends as a success); else the run folders
        are kept for `--collect` (`kept_done`) and the exit says so instead of `cancelled`. None for a job still active or ended another way (cancelled
        by cleanup() as before), and when no job was submitted."""
        remotes = [self.rem] + ([self.node.rem] if self.node else [])
        was = [r.cancellable for r in remotes]
        for r in remotes:
            r.cancellable = False
        try:
            if self.pending and not self.resolve_pending():
                return None
            if not self.job:
                return None
            self.rescued = True
            try:
                rec = self.record(self.job)
            except ff.FarmError as e:
                self.keep = self.kept_done = True       # unknown: it may have ended done; the folders stay (they expire after RESULT_KEEP_SECS)
                self.say(f"interrupted; job {self.job}'s record cannot be read ({e}): its run folder stays for `--collect`: {collect_line(self.a, self.job)}")
                return None
            if rec.get("state") != "done":
                return None
            try:
                got = self.fetch(dest, node=bool(self.node) and rec.get("node") == self.node.name)
            except ff.FarmError:
                got = {}
            if "job.txt" in got:
                self.rescued = False            # settled: the result is here, the run folders go as on any end
                self.say(f"interrupted after job {self.job} ended done: its result was fetched")
                return got
            self.keep = self.kept_done = True
            self.say(f"interrupted after job {self.job} ended done; its result could not be fetched: the run folder stays for `--collect`: {collect_line(self.a, self.job)}")
            return None
        finally:
            for r, c in zip(remotes, was):
                r.cancellable = c

    def final_state(self):
        """After a signal whose rescue() found the job still active (or ended another way): the job may have ended `done` since that read (it finished
        before cleanup()'s cancel reached it, so that cancel had nothing to do). Its state is read again here, after the cancel and before anything is
        deleted: `done`, a record that cannot be read, an active state or a job the records no longer show keep the run folders for `--collect` (`kept_done`); only a job
        the farm shows ended another way (cancelled, failed, lost: FINAL_DELETABLE) with no active flag lets cleanup() delete them; an unknown state keeps them too."""
        try:
            rec = self.record(self.job)
        except ff.FarmError as e:
            self.keep = self.kept_done = True
            self.say(f"interrupted; job {self.job}'s final state cannot be read ({e}): its run folder stays for `--collect`: {collect_line(self.a, self.job)}")
            return
        st = rec.get("state")
        if st in FINAL_DELETABLE and not rec.get("active"):
            return
        # anything else keeps the folders (m7-checkhard2, permsweep1fix3 P3): done, no record, an active state or flag, or a state this
        # client does not know (it proves nothing about the result's safety)
        self.keep = self.kept_done = True
        if st == "done":
            why = "ended done after the signal"
        elif not st:
            why = "is not in the farm's records"
        elif st in ff.FARM_ACTIVE:
            why = f"is still {st} by its record"
        else:
            why = f"has the state {st!r}{' (marked active)' if rec.get('active') else ''}, not a recognized terminal state"
        self.say(f"interrupted; job {self.job} {why}: its run folder stays for `--collect`: {collect_line(self.a, self.job)}")

    def cleanup(self):
        """Cancel this run's active job, delete the run folder, check it is gone. Returns a list of problems."""
        problems = []
        remotes = [self.rem] + ([self.node.rem] if self.node else [])      # after a signal the shared flag stays set: neither client may abort the cleanup
        was = [r.cancellable for r in remotes]
        for r in remotes:
            r.cancellable = False
        try:
            try:
                if self.unconfirmed_key:
                    # a submit a signal cut short whose job could not be resolved by its key (m7-checkhard2 r1 P1): the run owns no job this
                    # client can prove, so nothing is cancelled (a prefix-wide cancel could hit the unconfirmed job, whose result may be wanted);
                    # the folders (keep) and the version references stay
                    pass
                elif self.submitting:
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
            if self.rescued and not self.keep and not problems:
                self.final_state()
            if self.keep and not problems:
                pass
            elif self.created:
                if problems:
                    problems.append(f"run folder kept: {self.cwd}")
                else:
                    rc, out, err = self.rem.text(f"rm -rf -- {ff.q(self.cwd)}; test ! -e {ff.q(self.cwd)}", timeout=300)
                    if rc != 0:
                        problems.append(f"run folder {self.cwd} still exists (exit {rc})")
            if self.keep and not problems:
                pass
            elif self.created_node:
                if problems:
                    problems.append(f"run folder kept on {self.node.name}: {self.node_cwd}")
                else:
                    rc, out, err = self.node.rem.text(f"rm -rf -- {ff.q(self.node_cwd)}; test ! -e {ff.q(self.node_cwd)} && {{ rmdir -- {ff.q(self.node.runs_dir)} 2>/dev/null; true; }}", timeout=300)
                    if rc != 0:
                        problems.append(f"run folder {self.node_cwd} on {self.node.name} still exists (exit {rc})")
            if not problems and not self.unconfirmed_key:   # a job not confirmed cancelled (or not resolved) may still use its versions: its references stay (and stop counting after REF_LIVE_MINS)
                for rem, path in self.refs:
                    rem.text(f"rm -f -- {ff.q(path)}", timeout=60)
                self.refs = []
        finally:
            for r, c in zip(remotes, was):
                r.cancellable = c
        return problems

    def expire_stale(self):
        """Remove pf-* run folders that no job uses (a run killed with -9 leaves one), in the container's folder and in the node's copy. The two copies of a folder are
        judged together (their run.txt `job=` ids merged) and removed together: only when the folder is old on every side that has it (over 12 hours, or, once its last
        job has ended (pkg/job.txt on either copy), over RESULT_KEEP_SECS, so `--collect` can fetch what is left) and the farm's view (`farm ls -a --json` plus `farm
        status` of the recorded ids missing from it; ff.FarmView, shared with pc_farm_build) proves it free: pkg/job.txt (the last attempt's end marker: a retry
        removes it from both copies before it resubmits), or a list that is complete for the folder's age. Recorded ids that all ended never prove it free: run.txt is
        best effort, so an unrecorded retry may run past the `farm ls` cap. A folder the view cannot clear is kept and said; so is every folder when a side's listing
        or the farm cannot be read. The node's copy is listed whatever this run's placement: a run that does not use the node (`--where nfs`, or `any` after a node
        setup failure) finds it by the node's own config, and when that cannot be read every stale folder is kept, since its node copy may be young."""
        node = self.node or self.sweep_node()
        if not node:
            return
        sides = [(self.rem, self.a.runs_dir, ""), (node.rem, node.runs_dir, f" on {node.name}")]
        # per folder: name, pfjob.sh mtime (set when the package is unpacked, before the first submit; - unknown), 1 when pkg/job.txt says the last job ended,
        # 1 when it is old enough to sweep, the job ids
        listing = ("for d in pf-*; do [ -d \"$d\" ] || continue; if [ -f \"$d/pkg/job.txt\" ]; then f=\"$d/pkg/job.txt\"; m={keep}; e=1; else f=\"$d\"; m={stale}; e=0; fi; "
                   "o=0; [ -n \"$(find \"$f\" -maxdepth 0 -mmin +$m)\" ] && o=1; c=$(stat -c %Y \"$d/pfjob.sh\" 2>/dev/null) || c=-; "
                   "j=$(sed -n 's/^job=\\([0-9a-z]*\\) .*/\\1/p' \"$d/run.txt\" 2>/dev/null | tr '\\n' ,); echo \"$d ${{c:--}} $e $o ${{j:-,}}\"; done; true"
                   ).format(keep=RESULT_KEEP_SECS // 60, stale=STALE_RUN_SECS // 60)
        runs = {}                       # name -> {"sides": [(rem, runs_dir, where)], "old": all sides old, "created": earliest, "ended": any side, "ids": union}
        for side in sides:
            rem, runs_dir, where = side
            rc, out, err = rem.text(f"[ -d {ff.q(runs_dir)} ] || exit 0; cd {ff.q(runs_dir)} && {listing}")
            if rc != 0:                 # one copy unread: the other copy's folders cannot be judged alone
                self.say(f"cannot list the run folders{where} (exit {rc}): every stale run folder kept")
                return
            for line in out.splitlines():
                f = line.split()
                if len(f) != 5 or not RUN_RE.match(f[0]) or f[0] == self.name:
                    continue
                r = runs.setdefault(f[0], {"sides": [], "old": True, "created": None, "ended": False, "ids": []})
                r["sides"].append(side)
                r["old"] = r["old"] and f[3] == "1"
                if f[1].isdigit():
                    r["created"] = int(f[1]) if r["created"] is None else min(r["created"], int(f[1]))
                r["ended"] = r["ended"] or f[2] == "1"
                r["ids"] += [j for j in f[4].split(",") if JOB_RE.match(j) and j not in r["ids"]]
        old = {d: r for d, r in runs.items() if r["old"]}
        if not old:
            return
        try:                            # the farm's records are the container's, for both sides
            view = self.rem.view(self.a.runs_dir, [j for r in old.values() for j in r["ids"]])
        except ff.FarmError as e:
            self.say(f"cannot read the farm's jobs ({e}): {len(old)} stale run folder(s) kept")
            return
        for d, r in sorted(old.items()):
            v = view.verdict(f"{self.a.runs_dir}/{d}", created=r["created"], ids=r["ids"], ended=r["ended"])
            if v == "free":
                for rem, runs_dir, where in r["sides"]:
                    path = ff.q(runs_dir + "/" + d)
                    rem.text(f"rm -rf -- {path}; test ! -e {path}")
            elif v == "unknown":
                self.say(f"stale run folder {d} kept: cannot tell whether a farm job still uses it (its job may be past the `farm ls` cap)")

    def sweep_node(self):
        """The node whose copy expire_stale lists beside the container's when this run does not use it (its own config lookup, as setup_node's), or None (said)."""
        a = self.a
        try:
            return ff.probe_node(a, ff.Remote(a.ssh, a.node_host, self.rem.sig, None))
        except ff.NodeError as e:
            self.say(f"cannot inspect the node {a.node_name}'s copy of the run folders ({e}): every stale run folder kept")
            return None

    def execute(self, dest):
        a = self.a
        self.hard_end = time.monotonic() + a.deadline + a.queue_wait
        self.check_tools()
        self.setup_node()
        self.expire_stale()
        self.stage()
        mem = a.mem
        job = self.job = self.submit(1, mem)
        # the id goes out first (the sweep's ledger reads it from this line): note_job() is a remote call a signal can cut short
        self.say(f"job {job} submitted ({a.cores} cores, {mem}, {self.seconds} s); waiting")
        self.say(f"collect it later, even if this client is gone: {collect_line(a, job)}")
        self.note_job(job, 1)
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
                rc, out, err = rem.text(f"cd {ff.q(cwd + '/pkg')} && rm -rf -- output-* permuter.log job.txt && test ! -e job.txt")
                if rc != 0:             # an old job.txt left beside the retry would let a later sweep take the folder for ended
                    raise ff.FarmError(f"cannot clear {cwd}/pkg for the retry (exit {rc}: {(err or out).strip()[:120]}): no retry")
            if self.hard_end - time.monotonic() < self.seconds:
                raise ff.FarmError(f"job {job} {rec.get('state', 'ended')} ({reason[:100] or 'no reason'}) and the run budget has {max(0, int(self.hard_end - time.monotonic()))} s left, less than --time {self.seconds} s: no retry")
            job = self.job = self.submit(2, mem)
            self.say(f"resubmitted once: job {job}, {mem}; collect it later: {collect_line(a, job)}")
            self.note_job(job, 2)
            if self.wait(job) != 0:
                rec = self.record(job)
                raise ff.FarmError(f"job {job} {rec.get('state', 'failed')} again: {str(rec.get('reason') or '')[:200]}")
            rec = self.record(job)
        try:
            got = self.fetch(dest, node=bool(self.node) and rec.get("node") == self.node.name)
        except ff.FarmError:
            self.keep = True                # the job's results are in the run folder: leave them
            self.say(f"the results of job {job} could not be fetched; the run folder stays for {RESULT_KEEP_SECS // 86400} days: {collect_line(a, job)}")
            raise
        if "job.txt" not in got:
            raise ff.FarmError(f"job {job} left no job.txt (it did not run to its end)")
        self.say(f"job {job} on {rec.get('node', '?')}: {got['job.txt'].decode().strip()}")
        return got


def fetch_pkg(rem, cwd, dest=None):
    """The result files of the run folder `cwd` (pkg/output-*/{source.c,score.txt,diff.txt}, permuter.log, job.txt, settings.toml, and the run's run.txt) as {name: bytes}, only
    those names, regular files, small. With `dest` they are also written there (not settings.toml, run.txt). None: the folder is gone; {}: it holds none of them."""
    rc, blob, err = rem.run(f"cd {ff.q(cwd + '/pkg')} 2>/dev/null || exit 99; tar -cf - $(ls -d output-* 2>/dev/null) permuter.log job.txt settings.toml ../run.txt 2>/dev/null", timeout=300)
    if rc == 99:
        return None
    if rc not in (0, 2):
        raise ff.FarmError(f"cannot fetch the results (exit {rc}): {err.strip()[:200]}")
    got = {}
    if blob:
        try:
            with tarfile.open(fileobj=io.BytesIO(blob), mode="r") as tf:
                for m in tf:
                    name = m.name.lstrip("./")
                    if name.startswith("../"):
                        name = name[3:]
                    if not m.isreg() or m.size > 16 << 20 or not RESULT_RE.fullmatch(name):
                        continue
                    got[name] = tf.extractfile(m).read()
        except (tarfile.TarError, EOFError, OSError) as e:
            raise ff.FarmError(f"cannot read the result archive of {cwd}: {e}") from e
    if dest is not None:
        write_results_safely(got, dest)
    return got


def write_results_safely(got, dest, label=None):
    """`write_results`, but a local failure (full disk, unwritable folder, --out naming a file) is a FarmError: callers keep the remote results on it."""
    try:
        return write_results(got, dest, label)
    except OSError as e:
        raise ff.FarmError(f"cannot write the results to {dest}: {e}") from e


def write_results(got, dest, label=None):
    """The result files of `got` into `dest` (not settings.toml, run.txt). With `label` (a collected job) nothing already there is overwritten with other bytes: an output
    folder that differs is written as output-S-N.LABEL/, permuter.log and job.txt as permuter.LABEL.log and job.LABEL.txt. Returns the paths written."""
    dest, written = Path(dest), []
    clash = {}
    for name, data in got.items():
        if name in NOT_WRITTEN:
            continue
        top = name.split("/")[0]
        if label and top.startswith("output-") and top not in clash:
            old = dest / top / "source.c"
            clash[top] = old.exists() and old.read_bytes() != got.get(top + "/source.c")
        if label and clash.get(top):
            name = f"{top}.{label}/{name.split('/', 1)[1]}"
        elif label and name in ("permuter.log", "job.txt"):
            stem, ext = name.split(".")
            if (dest / name).exists() and (dest / name).read_bytes() != data:
                name = f"{stem}.{label}.{ext}"
        p = dest / name
        if p.exists() and p.read_bytes() == data:
            continue
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(data)
        written.append(p)
    return written


def collect_line(a, job):
    """The command that fetches `job`'s result later: the same farm, node, runs folders, ssh command, version and --out as this run (an option left at its default is not printed)."""
    opts = [("--remote", a.remote, REMOTE), ("--runs-dir", a.runs_dir, RUNS_DIR), ("--where", a.where, "any"), ("--node-host", a.node_host, ff.NODE_HOST),
            ("--node-name", a.node_name, ff.NODE_NAME), ("--node-config", a.node_config, ff.NODE_CONFIG), ("--node-runs-dir", a.node_runs_dir, None),
            ("--version", a.version, "us"), ("--ssh", shlex.join(a.ssh) if isinstance(a.ssh, list) else a.ssh, shlex.join(shlex.split(SSH_DEFAULT))), ("--out", a.out, None)]
    extra = "".join(f" {flag} {shlex.quote(v)}" for flag, v, default in opts if v and v != default)
    return f".venv/bin/python tools/permute_farm.py --collect {job}{extra}"


class Collector:
    """`--collect`: the result of a run whose client is gone, read from its run folder (`<runs dir>/pf-<token>/pkg`, the container's and the node's copy)."""

    def __init__(self, a, rem, root):
        self.a, self.rem, self.root = a, rem, root
        self.node = None                    # the node's ff.Node once probed (False: not usable)
        self._records = None
        self.errors = 0

    def say(self, msg):
        print(f"permute_farm: {msg}", file=sys.stderr, flush=True)

    def sides(self):
        """[(name, remote, runs dir)]: the container first, then the node's copy of the folder (when the node answers)."""
        out = [("container", self.rem, self.a.runs_dir)]
        if self.a.where != "nfs":
            if self.node is None:
                try:
                    self.node = ff.probe_node(self.a, ff.Remote(self.a.ssh, self.a.node_host, self.rem.sig, None))
                except ff.NodeError as e:
                    self.say(f"the node {self.a.node_name} is not searched ({e})")
                    self.errors += 1                # a result only the node holds would be missed
                    self.node = False
            if self.node:
                out.append((self.node.name, self.node.rem, self.node.runs_dir))
        return out

    def records(self):
        """This user's permuter jobs in the farm's records (they are kept only a few hours or days): [dict]. From `farm ls -a --json` (plain `ls` lists only the
        newest ~200 records); folder_of() asks `farm status` for a job past even that cap."""
        if self._records is None:
            recs = self.rem.ls_all("/")         # `ls` needs no folder; the runs folder may not exist yet
            self._records = [r for r in recs if self.ours(r)]
        return self._records

    @staticmethod
    def ours(r):
        return isinstance(r, dict) and str(r.get("key", "")).startswith(KEY_PREFIX) and bool(RUN_RE.match(Path(str(r.get("cwd", ""))).name))

    def folder_of(self, job):
        """The run folder's name for a job id: from the farm's records (`ls -a`, then `status ID`), else from the `job=ID` lines of the folders' run.txt. `pf-<token>` is the name itself. None: unknown."""
        if RUN_RE.match(job):
            return job
        for r in self.records():
            if r.get("id") == job:
                return Path(r["cwd"]).name
        if JOB_RE.match(job):                   # past the `farm ls -a` cap: the farm may still know it
            try:
                r = self.rem.statuses("/", [job]).get(job)
            except ff.FarmError:
                r = None                        # the run.txt search below still answers
            if r is not None and self.ours(r):
                return Path(str(r["cwd"])).name
        for _, rem, runs in self.sides():
            try:
                rc, out, err = rem.text(f"cd {ff.q(runs)} 2>/dev/null && grep -l -- {ff.q('^job=' + job + ' ')} pf-*/run.txt 2>/dev/null; true", timeout=120)
            except ff.FarmError:
                self.errors += 1
                continue
            names = [l.split("/")[0] for l in out.split() if RUN_RE.match(l.split("/")[0])]
            if names:
                return names[0]
        return None

    def read(self, name):
        """The result files of one run folder from the side that has the better copy (the finished one, else the one with more outputs): ({path: bytes}, side, complete)
        or None. `complete` is False when a side could not be searched or read, so a copy without job.txt may be only the untouched staging package."""
        best = None
        errors0 = self.errors
        sides = self.sides()
        for side, rem, runs in sides:
            try:
                got = fetch_pkg(rem, f"{runs}/{name}")
            except ff.FarmError as e:
                self.say(f"{side}: {e}")
                self.errors += 1
                continue
            if got is None:
                continue
            key = ("job.txt" in got, sum(1 for n in got if n.endswith("/source.c")))
            if best is None or key > best[0]:
                best = (key, got, side)
        complete = self.errors == errors0 and self.node is not False
        return None if best is None else (best[1], best[2], complete)

    def collect(self, ref, label=None):
        """Fetch one job (or folder) into the permuter folder of its function (or --out): prints `FUNC JOB score N`. Returns True when it was found."""
        a = self.a
        name = self.folder_of(ref)
        if name is None:
            self.say(f"job {ref}: unknown: the farm's records do not have it and no run folder names it (a finished run folder is kept {RESULT_KEEP_SECS // 86400} days)")
            return False
        errors0 = self.errors
        found = self.read(name)
        if found is None:
            if self.errors > errors0 or self.node is False:
                self.say(f"job {ref}: not found, but a side could not be searched: the run folder {name} may still exist")
                self.errors = max(self.errors, errors0 + 1)
            else:
                self.say(f"job {ref}: gone: the run folder {name} is not on the container or the node")
            return False
        got, side, complete = found
        if not complete and "job.txt" not in got:
            self.say(f"job {ref}: incomplete: a side of {name} could not be read, and the copy on {side} has no job.txt (it may be the untouched staging package); not collected")
            self.errors = max(self.errors, errors0 + 1)
            return False
        m = re.search(rb'^func_name\s*=\s*"([^"]+)"', got.get("settings.toml", b""), re.M)
        func = m.group(1).decode() if m else ""
        if not FUNC_RE.match(func):
            self.say(f"job {ref}: {name} on {side} has no usable settings.toml (function name {func[:40]!r})")
            self.errors += 1
            return False
        if label is None:
            ids = re.findall(r"^job=([0-9a-z]{6,12}) ", got.get("run.txt", b"").decode("utf-8", "replace"), re.M)
            label = ref if not RUN_RE.match(ref) else (ids[-1] if ids else ref)
        dest = Path(a.out) if a.out else pm.permute_root(self.root, func, a.version) / "nonmatchings" / func
        written = write_results_safely(got, dest, label)
        best = best_of(got)
        partial = "" if "job.txt" in got else " partial"
        print(f"{func} {label} score {best[0][0] if best else 'none'}{partial}", flush=True)
        shown = dest.relative_to(self.root) if dest.is_absolute() and dest.is_relative_to(self.root) else dest
        self.say(f"job {label} ({name} on {side}): {len(written)} file(s) written to {shown}" + (f"; best {best[1]}" if best else "") + (f"; {got['job.txt'].decode().strip()}" if "job.txt" in got else "; the job has not ended"))
        return True

    def since_names(self, since):
        """{folder name: job id or None} of the runs whose job ended since `since` (a datetime, local time): folders with pkg/job.txt (both sides) and the farm's records."""
        names = {}
        stamp = since.strftime("%Y-%m-%d %H:%M:%S")
        for side, rem, runs in self.sides():
            # no classification of messages: the parent must be searchable (`cd` fails: exit 4, an ancestor that cannot be searched), then an entry that
            # is missing from it is the clean empty result (exit 0); a `cd` that fails on an existing runs path is exit 3; `find` keeps its own status
            # (1 on a permission or I/O error, the partial list still printed): nothing is masked
            trimmed = runs.rstrip("/") or "/"
            parent, base = posixpath.split(trimmed)
            parent, base = parent or ".", base or "."
            cmd = (f"cd -- {ff.q(parent)} || exit 4; [ -e {ff.q(base)} ] || [ -L {ff.q(base)} ] || exit 0; "
                   f"cd -- {ff.q(base)} || exit 3; find . -maxdepth 3 -path './pf-*/pkg/job.txt' -newermt {ff.q(stamp)}")
            try:
                rc, out, err = rem.text(cmd, timeout=120)
            except ff.FarmError as e:
                self.say(f"{side}: {e}")
                self.errors += 1
                continue
            if rc != 0:
                self.say(f"{side}: listing the run folders in {runs} failed (exit {rc}): {err.strip()[:200] or 'no message'}")
                self.errors += 1
            for l in out.split():
                name = l[2:] if l.startswith("./") else l
                if RUN_RE.match(name.split("/")[0]):
                    names.setdefault(name.split("/")[0], None)
        epoch = since.timestamp()
        for r in self.records():
            if max(float(r.get("ended") or 0), float(r.get("submitted") or 0)) >= epoch:
                names[Path(r["cwd"]).name] = r.get("id") if JOB_RE.match(str(r.get("id", ""))) else None
        return names

    def collect_all(self, since):
        errors0 = self.errors
        names = self.since_names(since)
        ok = self.errors == errors0 and self.node is not False       # a failed search may have missed runs
        if not ok:
            self.say("the search for runs was incomplete (see above): the list below may miss some")
            self.errors = max(self.errors, errors0 + 1)
        if not names:
            if ok:
                self.say(f"no permuter run since {since:%Y-%m-%d %H:%M}")
            return ok
        for name, job in sorted(names.items()):
            ok = self.collect(name, job) and ok
        return ok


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
    ap.add_argument("func", nargs="?", help="the function to search for (not with --collect)")
    ap.add_argument("--collect", nargs="+", metavar="JOB", help="fetch the result of these farm jobs (or run folders `pf-<token>`) whose client is gone, into the function's permuter folder or --out")
    ap.add_argument("--collect-all", action="store_true", help="fetch every permuter run of this user that ended since --since")
    ap.add_argument("--since", help="with --collect-all: YYYY-MM-DD or YYYY-MM-DDTHH:MM (local time)")
    ap.add_argument("--unit", help="unit name from objdiff.json (needed if several units have FUNC)")
    ap.add_argument("--time", default="10m", help="how long the search runs on the farm (90s, 10m, 1h; default %(default)s)")
    ap.add_argument("--cores", type=int, default=8, help=f"cores of the job and permuter -j (default %(default)s, at most {MAX_CORES})")
    ap.add_argument("--mem", default="1G", help="memory cap of the job (default %(default)s, at most 6G)")
    ap.add_argument("--out", help="put the answer here instead of the prepared permuter folder")
    ap.add_argument("--workdir", help="prepare the permuter folder under this directory instead of build/<version>/permute/FUNC (one per run: two runs of one function, or one name in two units, never share it)")
    ap.add_argument("--version", default="us")
    ap.add_argument("--avx2", action="store_true", help="require AVX2 support (optional for the permuter toolchain)")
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
    ap.add_argument("--ssh", default=SSH_DEFAULT)
    ap.add_argument("--runs-dir", default=RUNS_DIR)
    ap.add_argument("--tool-dir", default=TOOL_DIR, help="the game-free toolchain folder on the container (default %(default)s)")
    a = ap.parse_args(argv)
    if not ff.HOST_RE.match(a.remote):
        ap.error(f"--remote {a.remote[:40]!r}: expected user@host")
    if not ff.HOST_RE.match(a.node_host):
        ap.error(f"--node-host {a.node_host[:40]!r}: expected user@host")
    if a.collect or a.collect_all:
        if a.func or (a.collect and a.collect_all):
            ap.error("--collect and --collect-all take no FUNC and exclude each other")
        if a.workdir:
            ap.error("--workdir goes with FUNC (a search), not with --collect / --collect-all (use --out)")
        for j in a.collect or ():
            if not (JOB_RE.match(j) or RUN_RE.match(j)):
                ap.error(f"--collect {j[:30]!r}: expected a farm job id or pf-<16 hex>")
        if a.collect_all != bool(a.since):
            ap.error("--collect-all needs --since DATE, and --since only goes with --collect-all")
        if a.since:
            try:
                a.since = datetime.datetime.fromisoformat(a.since)
            except ValueError:
                ap.error(f"--since {a.since[:30]!r}: expected YYYY-MM-DD or YYYY-MM-DDTHH:MM")
            if a.since.tzinfo is not None:
                ap.error("--since is local time: no time zone")
    elif a.since:
        ap.error("--since goes with --collect-all")
    elif not a.func or not FUNC_RE.match(a.func):
        ap.error("FUNC is required and must be an identifier (or use --collect / --collect-all)")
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


def collect_main(a, root):
    """Exit 0 every job was found, 1 some are gone or unknown, 2 a setup or farm error, 130 cancelled."""
    sig = ff.Signals()
    with sig:
        col = Collector(a, ff.Remote(a.ssh, a.remote, sig, None), root)
        try:
            if a.collect_all:
                ok = col.collect_all(a.since)
            else:
                ok = all([col.collect(j) for j in a.collect])      # every job, even after one that is gone
        except ff.Cancelled:
            print("permute_farm: cancelled", file=sys.stderr)
            return 130
        except ff.FarmError as e:
            print(f"permute_farm: {e}", file=sys.stderr)
            return 2
    if col.errors and not ok:
        return 2
    return 0 if ok else 1


def legacy_main(argv=None, root=ROOT):
    ff.farm_gate.require()
    a = parse(argv)
    if a.collect or a.collect_all:
        return collect_main(a, root)
    try:
        unit, d = pm.prepare(root, a.func, a.unit, a.version, workdir=os.path.abspath(a.workdir) if a.workdir else None)
        print(f"permute: {pm.check_start(root, unit, a.func, d)}", flush=True)
    except (pm.PermuteError, pm.diff.DiffError, pm.decompile.DecompError, pm.m2ctx.CtxError) as e:
        print(f"permute_farm: error: {e}", file=sys.stderr)
        return 2
    print(f"permute: {a.func} ({unit['name']}): permuter directory {d.relative_to(root) if Path(d).is_relative_to(Path(root)) else d}", flush=True)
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
            got = run.rescue(dest) or {}
            if got:
                code = 0                    # the job had ended done: its result is in `dest`, reported as a normal end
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
    if code == 130 and run.unconfirmed_key:
        print(f"permute_farm: interrupted; the submit of key {run.unconfirmed_key} is unconfirmed: its run folder is kept; not cancelled; exit 2", file=sys.stderr)
        return 2
    if code == 130 and run.kept_done:
        print(f"permute_farm: interrupted; job {run.job}'s run folder is kept for `--collect` (its job ended done, or its record could not be read): not cancelled; exit 2", file=sys.stderr)
        return 2
    if code == 130:
        print("permute_farm: cancelled", file=sys.stderr)
        return 130
    if code != 0:
        print("permute_farm: no result from the historical backend; use the MJS client `tools/permute.sh` (docs/mjs.md); low-level preparation is `tools/permute.py FUNC --prepare` inside MJS", file=sys.stderr)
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


sys.path.insert(0, str(ROOT / 'tools/mjs'))
import suite as mjs_suite  # noqa: E402
import submit as mjs_submit  # noqa: E402
from tip_test import status as mjs_status  # noqa: E402
import portable_permuter as portable_pm  # noqa: E402
import codesnap  # noqa: E402
import host as mjs_host  # noqa: E402
MJS_RUNS = Path('/mjs/runs/mml-permute')
MJS_JOBS = Path('/mjs/jobs')
MJS_JOB_RE = re.compile(mjs_suite.JOB)


def mjs_run_path(value):
    p = Path(value)
    if p.parent != MJS_RUNS or not RUN_RE.fullmatch(p.name) or p.is_symlink():
        raise ValueError('invalid MJS permuter run path')
    return p


SEED_RE = re.compile(r'[0-9a-f]{64}')


def seed_bytes(path):
    """A prepared permuter seed (a self-contained base.c, e.g. from a permsweep batch): a regular text file under MAXBYTES."""
    p = Path(path)
    if p.is_symlink() or not p.is_file():
        raise ValueError(f'seed {p}: not a regular file')
    data = p.read_bytes()
    if not data or len(data) > MAXBYTES or b'\0' in data:
        raise ValueError(f'seed {p}: empty, binary or over {MAXBYTES} bytes')
    return data


def stage_seed(run, data):
    """Retain the seed bytes and their provenance for either preparation path."""
    folder = run / 'seed'
    folder.mkdir(mode=0o755)
    (folder / 'base.c').write_bytes(data)
    (folder / 'base.c').chmod(0o644)
    folder.chmod(0o755)
    return hashlib.sha256(data).hexdigest()


def worker_seed(run, spec):
    """The staged seed's bytes, checked against the request's sha256; None for a job without a seed."""
    want = spec.get('seed_sha256')
    if want is None:
        return None
    if not SEED_RE.fullmatch(str(want)):
        raise ValueError('invalid seed hash in request')
    if (run / 'seed').is_symlink() or (run / 'seed' / 'base.c').is_symlink():
        raise ValueError('symlink seed')
    data = seed_bytes(run / 'seed' / 'base.c')
    if hashlib.sha256(data).hexdigest() != want:
        raise ValueError('seed hash mismatch')
    return data


def caller_missing(root, spec):
    """Only absent build inputs select the house fallback; bad preflight stays an error."""
    root = Path(root)
    code_only = bool(os.environ.get('MML_CODE_ONLY'))
    if code_only:
        codesnap.require_checkout(root)
    names = ('build/' + spec['version'], 'build.ninja', 'objdiff.json')
    for name in names if code_only else ('extract', *names):
        if not (root / name).exists():
            return name + ' missing'
    units = pm.diff.load_units(root)
    if spec['unit']:
        selected = [u for u in units if u['name'] == spec['unit']]
        if not selected:
            return None  # prepare() reports the unknown unit; never hide it as missing infrastructure.
        unit = selected[0]
    else:
        if not any((root / u['target']).is_file() for u in units):
            return 'expected unit objects missing'
        unit = pm.diff.resolve(root, spec['func'])
    elf = pm.diff.linked_elf_path(root, unit)
    if not (root / unit['target']).is_file() or elf is None or not Path(elf).is_file():
        return 'expected/linked objects missing for ' + unit['name']
    if not all(p.is_file() for p in pm.expected_paths(root, unit['name'])[:2]):
        return 'expected assembly missing for ' + unit['name']
    return None


def prepare_start(run, spec, root):
    """The same unit preparation, seed compilation and linked gates on both paths."""
    seed = worker_seed(run, spec)
    pm.build_missing(root, spec['func'], spec['unit'], spec['version'])
    if os.environ.get('MML_CODE_ONLY'):
        # Snapshots omit ninja's log: existing objects can still be dirty.
        # Refresh the comparison before the importer and stale-input gate.
        unit = pm.diff.resolve(root, spec['func'], spec['unit'])
        elf = pm.diff.linked_elf_path(root, unit)
        targets = [unit['target']]
        if elf is not None:
            targets.append(Path(elf).relative_to(root).as_posix())
        subprocess.run(['ninja', f'-j{pm.build_jobs()}', *targets], cwd=root, check=True)
    unit, directory = pm.prepare(root, spec['func'], spec['unit'], spec['version'], type_passes=bool(spec.get('type_passes')))
    if seed is not None:
        (directory / 'base.c').write_bytes(seed)
        # Never fingerprint the importer's object after replacing its source.
        (directory / 'base.o').unlink(missing_ok=True)
        subprocess.run(['bash', str(directory / 'compile.sh'), str(directory / 'base.c'),
                        '-o', str(directory / 'base.o')], cwd=root, check=True)
        if not (directory / 'base.o').is_file() or (directory / 'base.o').is_symlink():
            raise ValueError('seed compiler did not produce a regular base.o')
        print(f"permute: start is the prepared seed sha256 {spec['seed_sha256']}", flush=True)
    start = pm.check_start(root, unit, spec['func'], directory)
    print('permute: ' + start, flush=True)
    return unit, directory, start


def prepare_portable(run, spec, root, unit, directory, start):
    score = re.search(r'imported start score (\d+)', start)
    if not score:
        raise ValueError('linked preparation did not report its imported score')
    prepared_spec = dict(spec, unit=unit['name'], base_score=int(score[1]))
    _, stages = pm.unit_stages(unit['name'], unit['source'], spec['version'])
    outer = portable_pm.build(root, directory, stages, prepared_spec,
                              (directory.parent.parent / 'target-src.s').read_text(), pm.PRELUDE)
    stage = run / 'prepared.tmp'
    stage.mkdir()
    for name, body in outer.items():
        (stage / name).write_bytes(body)
    mjs_suite.readable_tree(stage)
    stage.rename(run / 'prepared')


def mjs_permute_worker(value, root=ROOT):
    import shutil
    run = mjs_run_path(value)
    spec = json.loads((run / 'request.json').read_text())
    seed = worker_seed(run, spec)
    actual = subprocess.check_output(['git','rev-parse','HEAD'], cwd=root, text=True).strip()
    if actual != spec['rev']:
        raise ValueError('worker revision mismatch')
    unit, directory, start = prepare_start(run, spec, root)
    if spec.get('portable'):
        prepare_portable(run, spec, root, unit, directory, start)
        print('mjs-permute: one-function bundle prepared; no search in the preparation job', flush=True)
        return 0
    rc = pm.run_permuter(root, directory, ['-j', os.environ.get('MJS_CPUS','1'), '--stop-on-zero'], spec['seconds'])
    if rc not in (0, -signal.SIGINT):
        raise ValueError('permuter/guard failed: ' + str(rc))
    # Publish only permitted regular package/result files, atomically as one folder.
    stage = run / 'result.tmp'
    stage.mkdir()
    for source in directory.rglob('*'):
        rel = source.relative_to(directory)
        if source.is_symlink() or not source.is_file():
            continue
        if len(rel.parts) == 1 and source.name in FILES:
            pass
        elif len(rel.parts) == 2 and re.fullmatch(r'output-\d+-\d+', rel.parts[0]) and rel.name in ('source.c','score.txt','diff.txt'):
            pass
        else:
            continue
        dest = stage / rel
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, dest)
    seed_note = f" seed={spec['seed_sha256']}" if seed is not None else ''
    (stage / 'job.txt').write_text(f"node={os.environ.get('MJS_NODE','?')} cpus={os.environ.get('MJS_CPUS','1')} rc={rc} rev={spec['rev']}{seed_note}\n")
    (stage / 'result.json').write_text(json.dumps(dict(rev=spec['rev'],func=spec['func'],unit=unit['name'],rc=0,
                                                       seed_sha256=spec.get('seed_sha256'))))
    mjs_suite.readable_tree(stage)
    stage.rename(run / 'result')
    print('mjs-permute: result ' + str(run / 'result'), flush=True)
    return 0


def mjs_job_run(record):
    if not str(record.get('key','')).startswith('mml-pm-'):
        raise ValueError('job is not an MML MJS permuter job')
    argv = record.get('argv') or []
    try:
        value = argv[argv.index('--mjs-worker')+1]
    except (ValueError, IndexError):
        raise ValueError('job has no retained run directory') from None
    return mjs_run_path(value)


def wait_job(job, seconds):
    """One bounded wait. Timeout never cancels or resubmits an active job."""
    try:
        subprocess.run(['mjs', 'wait', job, '--timeout', str(int(seconds))], timeout=seconds + 30, check=False)
    except subprocess.TimeoutExpired:
        raise ValueError('wait ended; job retained for --collect: ' + job) from None
    record = mjs_status(job)
    if record.get('active') or record.get('state') in ('queued', 'starting', 'running'):
        raise ValueError('wait ended; job retained for --collect: ' + job)
    print(subprocess.check_output(['mjs', 'logs', job], text=True, timeout=60)[-6000:], flush=True)
    return record


def portable_resume(run, spec, dest, root, detach=False):
    """Resume a completed house preparation, or reattach its single search ID.

    --collect of the preparation ID resumes the requested work. An exclusive
    submit marker prevents parallel collectors or an uncertain reply from
    launching a second search. The input receipt is retained through completion.
    """
    mjs_host.require_caller('tools/permute.sh')
    receipt = run / 'portable.json'
    if receipt.exists():
        if receipt.is_symlink():
            raise ValueError('symlink portable receipt')
        job = json.loads(receipt.read_text())['job']
    else:
        try:
            with (run / 'portable.submitting').open('x') as marker:
                marker.write(f'mml-pm-{spec["rev"]}-{spec["token"]}-search\n')
        except FileExistsError:
            raise ValueError('portable submit already attempted; reconcile retained search key before collecting') from None
        job, staged_name = portable_pm.submit(root, run / 'prepared', spec)
        receipt.write_text(json.dumps(dict(job=job)) + '\n')
        # Sweep reattachment matches both the key and an argv element. The
        # portable argv names its own input folder, never the house run share.
        key = f'mml-pm-{spec["rev"]}-{spec["token"]}-search'
        print(f'permute_farm: submitting attempt 1 as key {key} in {staged_name}', flush=True)
        print(f'permute_farm: job {job} submitted', flush=True)
    if not MJS_JOB_RE.fullmatch(job):
        raise ValueError('invalid portable receipt job')
    if detach:
        print(f'permute_farm: search retained; resume with --collect {job}', flush=True)
        return 0
    wait_job(job, spec['seconds'] + 120 + spec.get('queue_wait', 21600))
    return mjs_collect(job, dest, root)


def portable_result(record, job):
    argv = record.get('argv') or []
    if len(argv) < 5 or argv[-1] != 'permuter':
        raise ValueError('job has no portable permuter entry')
    name, digest = argv[-3:-1]
    if not re.fullmatch(r'permuter-[0-9a-f]{64}-[A-Za-z0-9_-]+', name) or argv[-4] != name + '/entry.sh':
        raise ValueError('invalid portable input identity')
    work = MJS_JOBS / job / 'work'
    for path in (MJS_JOBS / job, work, work / name, work / 'permuter-work', work / 'permuter-work/result'):
        if path.is_symlink():
            raise ValueError('symlink portable result path')
    manifest, _ = portable_pm.entry.verify(work / name, digest)
    spec = manifest['request']
    if record.get('key') != f'mml-pm-{spec["rev"]}-{spec["token"]}-search':
        raise ValueError('portable key/request mismatch')
    return spec, work / 'permuter-work/result'


def mjs_collect(job, dest=None, root=ROOT, detach=False):
    if not MJS_JOB_RE.fullmatch(job):
        raise ValueError('expected an MJS job ID')
    record = mjs_status(job)
    portable = (record.get('argv') or [])[-1:] == ['permuter']
    run = None if portable else mjs_job_run(record)
    if record.get('active') or record.get('state') in ('queued','starting','running'):
        print(f'{job} {run} score none partial', flush=True)
        return 2
    if record.get('state') != 'done' or record.get('exit') != 0:
        raise ValueError(f"{job}: {record.get('state')} exit {record.get('exit')} ({record.get('reason')})")
    if portable:
        spec, result = portable_result(record, job)
    else:
        spec = json.loads((run / 'request.json').read_text())
        if record.get('key') != f"mml-pm-{spec['rev']}-{run.name[3:]}":
            raise ValueError('scheduler key/request mismatch')
        if spec.get('portable'):
            return portable_resume(run, spec, dest, root, detach)
        result = run / 'result'
    if result.is_symlink():
        raise ValueError('symlink result directory')
    proof = json.loads((result / 'result.json').read_text())
    if (proof.get('rev') != spec['rev'] or proof.get('func') != spec['func'] or proof.get('rc') != 0
            or proof.get('seed_sha256') != spec.get('seed_sha256')):
        raise ValueError('result provenance mismatch')
    got = {}
    for source in result.rglob('*'):
        rel = source.relative_to(result)
        if source.is_symlink():
            raise ValueError('symlink in retained result')
        if not source.is_file():
            continue
        name = str(rel)
        if name in FILES + ('job.txt',) or re.fullmatch(r'output-\d+-\d+/(?:source\.c|score\.txt|diff\.txt)', name):
            if source.stat().st_size > MAXBYTES:
                raise ValueError('oversized retained result')
            got[name] = source.read_bytes()
    if not all(name in got for name in FILES):
        raise ValueError('incomplete package in result')
    dest = Path(dest) if dest else root / 'build' / spec['version'] / 'permute' / spec['func'] / ('mjs-' + job)
    write_results_safely(got, dest, label=job)
    best = best_of(got)
    # A portable preparation can finish long before the search is even
    # submitted. Only successful final collection may release the run.
    if 'sweep' in spec and re.fullmatch(r'[0-9a-f]{16}', spec.get('token', '')):
        folder = mjs_run_path(MJS_RUNS / ('pf-' + spec['token']))
        try:
            request = json.loads((folder / 'request.json').read_text())
            if all(request[k] == spec[k] for k in ('rev', 'token', 'func', 'sweep', 'portable')):
                with (folder / 'harvest.json').open('x') as receipt:
                    json.dump(dict(job=job, rev=spec['rev'], token=spec['token'], func=spec['func']), receipt)
        except FileExistsError:
            pass
        except (OSError, ValueError) as exc:
            print(f'permute: harvest receipt skipped: {exc}', file=sys.stderr)
    print(f"{job} {dest} score {best[0][0] if best else 'none'}", flush=True)
    if best:
        print(f"permute: best result: {dest / best[1]}/source.c (permuter score {best[0][0]}); then `ninja && tools/diff.py {spec['func']}`", flush=True)
    else:
        print(f'permute: no output written: nothing scored better than the start. Results go to {dest}/output-<score>-<n>/', flush=True)
    return 0


def mjs_parse(argv):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('func', nargs='?')
    ap.add_argument('--unit')
    ap.add_argument('--version', choices=['us'], default='us')
    ap.add_argument('--time', default='10m')
    ap.add_argument('--cores', type=int, default=8)
    ap.add_argument('--mem', default='12G', help='house preparation/build memory (or --non-portable search)')
    ap.add_argument('--search-mem', default='2G', help='portable search memory, at most 6G; independent of preparation')
    ap.add_argument('--non-portable', action='store_true', help='old house-only build/search path for comparison or unsupported closure')
    ap.add_argument('--detach', action='store_true', help='submit/resume once, print the retained ID and return; use --collect to continue')
    ap.add_argument('--deadline', type=float)
    ap.add_argument('--queue-wait', type=float, default=21600)
    ap.add_argument('--retries', type=int, choices=(0,1), default=1, help='one timeout/lost/137 retry within --deadline; 0 disables it')
    ap.add_argument('--out')
    ap.add_argument('--workdir')
    ap.add_argument('--seed', help='a prepared permuter start (self-contained base.c) used instead of the imported one; staged in the run folder, sha256-checked')
    ap.add_argument('--type-passes', action='store_true', help='keep the permuter passes that rewrite declared callee/extern types (off by default: m7-permtune1)')
    ap.add_argument('--collect', nargs='+')
    ap.add_argument('--mjs-worker', help=argparse.SUPPRESS)
    # Compatibility with the sweep's old argv; these never select a farm host.
    ap.add_argument('--where', choices=['any'], default='any', help=argparse.SUPPRESS)
    ap.add_argument('--remote', default=REMOTE, help=argparse.SUPPRESS)
    ap.add_argument('--ssh', default=SSH_DEFAULT, help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    try:
        a.seconds = int(parse_time(a.time))
    except (ValueError, OverflowError) as error:
        ap.error(str(error))
    if not 1 <= a.seconds <= 21600 or not 1 <= a.cores <= 16:
        ap.error('--time 1s..6h and --cores 1..16')
    if not ff.SIZE_RE.fullmatch(a.mem) or not 1 <= ff.mem_bytes(a.mem) <= 24 * (1 << 30):
        ap.error('--mem must be a size up to 24G')
    if not re.fullmatch(r'[1-9][0-9]*[KMG]', a.search_mem) or not 1 <= ff.mem_bytes(a.search_mem) <= 6 * (1 << 30):
        ap.error('--search-mem must be a size up to 6G')
    a.deadline = a.deadline or a.seconds + 1800
    if not math.isfinite(a.deadline) or not 0 < a.deadline <= 86400 or not math.isfinite(a.queue_wait) or not 0 < a.queue_wait <= 86400:
        ap.error('deadline/queue wait must be finite, positive and at most 1 day each')
    if not a.mjs_worker and not a.collect and (not a.func or not FUNC_RE.fullmatch(a.func)):
        ap.error('FUNC required, or --collect JOB')
    return a


def main(argv=None, root=ROOT):
    a = mjs_parse(argv)
    job = None
    try:
        if a.mjs_worker:
            return mjs_permute_worker(a.mjs_worker, root)
        mjs_host.require_caller('tools/permute.sh')
        if a.collect:
            if a.detach:
                return max(mjs_collect(j, a.out, root, detach=True) for j in a.collect)
            return max(mjs_collect(j, a.out, root) for j in a.collect)
        seed = seed_bytes(a.seed) if a.seed else None
        rev = mjs_suite.committed(root)
        if not mjs_suite.reachable():
            print('permute_farm: MJS unavailable; permuter runs are MJS jobs only '
                  '(user 2026-12-01 22:11); report it', file=sys.stderr)
            return 2
        dest = a.out or (str(Path(a.workdir) / 'results') if a.workdir else None)
        if dest:
            Path(dest).mkdir(parents=True, exist_ok=True)
        end = time.monotonic() + a.deadline
        for attempt in range(a.retries + 1):
            remaining = int(end - time.monotonic())
            if remaining < 1:
                raise ValueError('permuter deadline exhausted before retry')
            # Leave a retry budget, but give the first build at least search+600s.
            budget = min(remaining, max(a.seconds+600, remaining//2)) if attempt < a.retries else remaining
            token = secrets.token_hex(8)
            run = MJS_RUNS / ('pf-' + token)
            mjs_suite.shared_run(run)
            request = dict(rev=rev,func=a.func,unit=a.unit,version=a.version,seconds=a.seconds,sweep=bool(a.workdir),
                           portable=not a.non_portable,token=token,cores=a.cores,search_mem=a.search_mem,queue_wait=a.queue_wait)
            if a.type_passes:
                request['type_passes'] = True
            if seed is not None:
                request['seed_sha256'] = stage_seed(run, seed)
            (run / 'request.json').write_text(json.dumps(request))
            (run / 'request.json').chmod(0o644)
            key = f'mml-pm-{rev}-{token}'
            print(f"permute: {a.func} ({a.unit or 'auto'}): permuter directory {dest or run}", flush=True)
            # A fully built host tree is still only a submitting host. Unit
            # compilation, linked preflight, fingerprints and bundling run in
            # the pinned preparation job, which never invokes the scheduler.
            print(f'permute_farm: submitting attempt {attempt+1} as key {key} in {run}', flush=True)
            logo = codesnap.needs_home(a.func, a.unit, root)
            code_only = not logo and codesnap.code_only_available(rev, root)
            print('mjs-permute: code-only snapshot preparation' if code_only else
                  'mjs-permute: game-data preparation (LOGO pictures or snapshot missing)', flush=True)
            route = '--code-only' if code_only else '--game-data'
            args = [sys.executable,str(root / 'tools/mjs/run.py'),rev,route,'-d','-c',str(a.cores),
                    '-m',a.mem if attempt == 0 else '24G','-t',str(budget),
                    '-n','mml-permute','--key',key,'--','.venv/bin/python','tools/permute_farm.py','--mjs-worker',str(run)]
            reply = mjs_submit.submit(args, key)  # a timeout retries once with the same key (tools/mjs/submit.py)
            print(reply.stdout, end='', flush=True)
            ids = re.findall(r'^(' + mjs_suite.JOB + r')$', reply.stdout, re.M)
            if reply.returncode or len(ids) != 1:
                raise ValueError('submit unconfirmed; retain key/run directory for sweep reattachment')
            job = ids[0]
            print(f'permute_farm: job {job} submitted', flush=True)
            if a.detach:
                print(f'permute_farm: retained; resume with --collect {job} --detach (preparation) or --collect {job}', flush=True)
                return 0
            record = wait_job(job, remaining + a.queue_wait)
            if attempt < a.retries and mjs_suite.retryable(record):
                print(f"permute_farm: retry {job}: {record.get('reason') or record.get('exit')}",flush=True)
                continue
            return mjs_collect(job, dest, root)
    except KeyboardInterrupt:
        if job:
            # Retain scheduler identity and artifacts for the sweep/--collect.
            print(f'permute_farm: interrupted; job {job} run folder kept for --collect; not cancelled; exit 2', flush=True)
        return 2
    except (OSError, ValueError, ff.FarmError, pm.PermuteError, subprocess.SubprocessError) as error:
        print('permute_farm: MJS error: ' + str(error), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
