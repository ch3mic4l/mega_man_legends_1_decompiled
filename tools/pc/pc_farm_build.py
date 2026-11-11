#!/usr/bin/env python3
"""Build build/pc and build/pc-san as one farm job and fetch their programs (the farmtest's PC builds, off this host).

    .venv/bin/python tools/pc/pc_farm_build.py [--local-in-window] [--where any|nfs|local]    # from the tree whose build/us is built (`make`)

What it does, in this order (every farm command runs from inside /farm/home/chris, as the farm wants):
1. one `true` over the farm's ssh (unreachable: see the local window below); with `--where any` (the default) or `local`, the node (below);
2. packs the tree's sources: `git ls-files`, the PS1 build outputs configure_pc reads (build/us main.elf, the linker scripts and
   undefined-symbol files, build/us/ovl, objdiff.json), the splat inputs and outputs and the SDL3 source (bin/sdl3-src) into a tar.zst
   (~40 MB) in build/pc-farm/;
3. makes one run folder `<runs>/pcb-<rev12>-<token>`, owned before it is visible: one command, under the flock of `.pcb-<rev12>-<token>.lock`
   beside it, refuses a lock that is not empty or a staging folder or run folder of that name already there, records a per-invocation
   nonce (in no name) in the lock, makes `.pcb-<rev12>-<token>.stage`, records `made`, writes `.owner` = the nonce into it and renames it
   to the run folder in one step (`mv -T`); a `.lease` names this host, pid, time and Servbot task), uploads the pack and job.sh (the same
   in the node's copy when the node is used, below), and submits ONE `farm run -d --key mml-pcb-<token>-a1[@TASK] -c 16 -m 4G -t 45m
   --where WHERE --no-venv` (WHERE always said: `any`, `nfs` or `local`); a doubtful reply is settled by sending the identical command
   again (same key), then by the farm's records, never with a new key;
4. the job (job.sh, in the run folder of the copy it was placed on: the farm's /scratch is a tmpfs sized to -m) unpacks the tree, makes a uv venv with
   requirements.txt's pins, runs `configure_pc.py --repo-root <this tree>` and `--sanitize` (PC_REPO_ROOT names this tree, where the
   programs run), `ninja -j16` for build/pc (`pc` plus DISC_PROGRAMS, the disc checks' programs outside `pc`) and then
   build/pc-san (pc-san reuses build/pc's SDL3), records memory.peak and packs the top-level programs (build/pc/pc_*, build/pc-san/pc_*) and each tree's syms.ld into out.tar.zst with its sha256;
5. waits (`farm wait ID` in 300 s steps), judges the job by `farm status --json` and job.sh's status file, fetches out.tar.zst,
   checks its sha256 and unpacks it here: the status file, build.log, out.tar.zst and out.sha256 are read from the side the farm's
   record says the job ran on (its `node`: the node's copy for the node, the share for a lab machine; a record naming the node when
   its copy was not staged is a farm error, exit 2), never from the other;
6. on every exit path (PASS, FAIL, Ctrl-C/SIGTERM, deadline, a farm error) cancels only this run's own job and deletes the run folder
   and its lock on each side (said: `deleted the run folder D and its lock (the share)` / `... on NODE`); the intent to create it is recorded before the creation, so a lost or cancelled reply is reconciled under the same lock
   (waiting up to 120 s for a creation command still running there): an empty lock gets `closed` (a creation arriving later refuses),
   the staging folder is deleted when the lock records this nonce and `made`, the run folder when its `.owner` holds the nonce; a
   creation still holding the lock, a staging folder made but not yet recorded (cut off between its mkdir and `made`) or a path that
   will not go (the run folder, the stage or the lock: each removal counts only when its rm exits 0 and the path is gone afterwards) is
   a cleanup error (exit != 0, never PASS) and is kept, never reported deleted; foreign paths are kept and said. Not covered: SIGKILL
   of this command (its folder, lock or stage stays until a later run's sweep), and `mv -T` replacing an EMPTY foreign folder of the same
   random 16-hex name created between the check and the rename. Each run first deletes pcb- folders older than 12 h that no farm job
   uses, and `.pcb-*.lock`/`.stage` leftovers older than 12 h; "in use" is functest_farm's FarmView verdict over the whole `farm ls -a`
   list (the newest 2001 records; plain `ls`, `--active` too, gives only ~200) plus `farm status` of the folder's recorded job id (its
   `job` file, written after the submit): a folder whose status file says ok/fail, or whose job the farm reports ended or forgot, or that
   the list must cover, is swept; one it cannot tell about (its job may be past the cap) is kept and said, and a farm error keeps them
   all. "deleted" is said only when that rm exits 0 and the path is gone, else "cannot delete" (kept for a later run; the sweep never
   changes the exit code). The sweep covers the node's copy too (the farm is asked by the path the job sees, the same on both sides).

The node. `chris-box` (chris-compiler, `chris@192.168.0.108`) is a farm node with its OWN copy of the farm folder (MODE `local`:
`<home_root>/chris` there is `/farm/home/chris` in a job, home_root from its `~/.config/farm-node/node.json`); it takes a job only when
the job's folder exists in that copy, and only this user's jobs reach it. `--where any` (the default) and `local` look at it first
(functest_farm's probe_node over the node's own ssh, no data_root needed, plus `farm nodes`, which lists only the online machines) and
then stage the run folder in BOTH copies under the same name with the SAME protocol (step 3 run on the node over its ssh: its own
flock'd lock, staging folder, `.owner` nonce, `mv -T`, lease, reconcile; one nonce for both sides), so every ownership guarantee above
holds for the node's copy as it does for the share; the farm then places the one job (`any`: a lab machine or the node, whichever has
room first; `local`: the node only). A node that cannot be used (its ssh or config fails, no home_root, not MODE local, offline) is
said and the run goes on with `--where nfs`; with `--where local` that is exit 2 (no verdict). The same holds when the node passes
that check but staging its copy fails (its runs folder cannot be made or written, an upload or its ssh fails; the share is staged
first): with `any` its partial creation is removed or reconciled at once (as in step 6), and only once that is confirmed clean is the
fallback said and the already-staged share submitted with `--where nfs`; a path on the node it cannot resolve is kept and reported
(exit 2, no submit). A creation whose shell is known to have ended (an exit status, not a lost reply) without making the node's runs
folder made nothing there. `--where nfs` is the old behaviour (the lab machines only; the node is not looked at).

A failed farm build fails this command (exit 1) with the last 60 lines of the job's build.log on stderr.

The local window (`--local-in-window`, tools/local_window.py; the probe, the queued wait and the --farm-wait rules are functest_farm's
shared code): inside the window, a confirmed farm outage (the ssh probe retried as in functest_farm: every try a timeout or a network
error) or a job still queued after `--farm-wait` (at least 7200 s, the default; needs --local-in-window) cancels the job and builds here
instead (`nice make pc pc-san`), saying why. The window is looked at again after that cleanup: closed by then, no local build (exit 2).
Outside the window there is never a local build (unreachable or past --deadline: exit 2, "retry the farm"); any other ssh failure
(config, key, host key) is exit 2 at once, in or out of the window.

gcc line (stderr, every farm run that reaches its verdict): `pc_farm_build: gcc farm X.Y (NODE), here A.B` (the job's and this host's
`gcc -dumpfullversion` major.minor, `?` when unknown; read in the same ssh hop as the status file), plus a WARNING naming both when the
majors differ (never a failure: the fetched programs may behave unlike a local build, as ftcov1g's 14 fixtures did under 13.3 vs 15.2).

Output (stdout): one line `pc-farm-build: PASS (<rev12>: job ID on NODE, N programs, build W s wall, peak M MB, fetched F MB)` or
`pc-farm-build: LOCAL (<reason>)` or `pc-farm-build: FAIL (...)`. Exit 0 PASS/LOCAL pass, 1 build failure, 2 farm or setup error
(nothing was built here), 130 cancelled.

Test hooks: PC_FARM_BUILD_FORCE_FAIL=1 makes the farm job's build fail (an `#error` appended to src/pc/selftest/selftest.c in the
job's copy). TEST ONLY (never in production): PC_FARM_BUILD_TEST_FORCE_FULL=1 counts the job as queued for the whole --farm-wait;
PC_FARM_BUILD_TEST_CLOCK=S moves the queued wait's clock S seconds per look; PC_FARM_BUILD_FAST skips the pauses.
"""
import argparse
import hashlib
import json
import os
import re
import secrets
import shlex
import shutil
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import functest_farm as ff                       # noqa: E402  (the farm plumbing: Remote, Signals, keys, the local window)

KEY_PREFIX = "mml-pcb-"
RUN_PREFIX = "pcb-"
RUN_RE = re.compile(r"^pcb-[0-9a-f]{12}-[0-9a-f]{16}$")
AUX_RE = re.compile(r"^\.pcb-[0-9a-f]{12}-[0-9a-f]{16}\.(lock|stage)$")    # a run's creation lock and staging folder, beside its folder
STALE_MIN = 720                                  # a pcb- folder older than 12 h that no active job uses is a dead run's (and so is an old .pcb- lock or stage)
PIPS = ("ninja_syntax==1.7.2", "pyelftools==0.33", "PyYAML==6.0.3")    # requirements.txt's pins (checked by tests)
WORK = "build/pc-farm"                           # the pack and the fetched programs, inside the tree's gitignored build/
FORCE_FAIL_FILE = "src/pc/selftest/selftest.c"
LOG_TAIL = 60
GCC_SEP = "--pcb-gcc--"                          # judge()'s one read: the status line, this, the job's gcc -dumpfullversion
# the disc checks' programs outside build/pc's default target `pc` (configure_pc.py builds them only on demand); the farm builds them
# too, so tools/ci_local.sh can run tools/pc/{cd,xa,data}_check.py --no-build on the fetched programs (pc_libgtetest is in `pc`)
JOB_FILE = "job"                    # in the run folder: the farm job id, written after the submit (expire_stale() asks the farm about it)
OWNER = ".owner"                    # in the run folder: this invocation's nonce (cleanup deletes a folder of a lost mkdir reply only when it matches)
DISC_PROGRAMS = ("build/pc/pc_cdcheck", "build/pc/pc_xacheck", "build/pc/pc_datacheck")

JOB_SH = r"""#!/bin/bash
# pc_farm_build.py's farm job (generated; see tools/pc/pc_farm_build.py): unpack the tree, build build/pc and build/pc-san, pack the programs.
set -uo pipefail
REPO_ROOT=$1 FORCE_FAIL=$2 JOBS=$3
D=$(pwd -P)
exec 3>&1 >>"$D/build.log" 2>&1
st() { printf '%s\n' "$*" > "$D/status.tmp" && mv -f "$D/status.tmp" "$D/status"; }
fail() { echo "== FAILED: $*"; st "fail $*"; tail -n 40 "$D/build.log" >&3; exit 1; }
st running
gcc -dumpfullversion > "$D/gcc" 2>/dev/null || rm -f "$D/gcc"    # pc_farm_build's gcc line (farm vs here)
echo "== $(hostname) $(date -Is) cpus=$(nproc)"
mkdir tree && cd tree || fail "mkdir tree"
zstd -dc ../src.tar.zst | tar --no-same-owner -xf - || fail "unpack"
# MML_SDL3_HEADLESS: the farm image has no X11/Wayland development packages (tools/pc/build_sdl3.py); PC_JOBS: its job cap
export UV_CACHE_DIR=$D/.uv UV_PYTHON_INSTALL_DIR=$D/.uvpy MML_CPP=cpp MML_SDL3_HEADLESS=1 PC_JOBS=$JOBS
uv venv -q --python '>=3.12' .venv || fail "uv venv"
uv pip install -q --python .venv/bin/python @PIPS@ || fail "uv pip install"
export PATH=$PWD/.venv/bin:$PATH
command -v ninja >/dev/null || uv pip install -q --python .venv/bin/python ninja || fail "uv pip install ninja"
echo "== $(.venv/bin/python --version) $(gcc --version | head -n1) cmake $(cmake --version | head -n1) ninja $(ninja --version)"
.venv/bin/python tools/pc/configure_pc.py --repo-root "$REPO_ROOT" || fail "configure_pc.py"
.venv/bin/python tools/pc/configure_pc.py --sanitize --repo-root "$REPO_ROOT" || fail "configure_pc.py --sanitize"
if [ "$FORCE_FAIL" = 1 ]; then printf '\n#error "PC_FARM_BUILD_FORCE_FAIL=1"\n' >> @FORCE_FAIL_FILE@; fi
TIMEFORMAT='%R %U %S'
t0=$(date +%s)
{ time nice -n 19 ninja -f build/pc/build.ninja -j"$JOBS" pc @DISC@; } 2>"$D/time.pc" || { cat "$D/time.pc"; fail "ninja build/pc"; }
{ time nice -n 19 ninja -f build/pc-san/build.ninja -j"$JOBS"; } 2>"$D/time.san" || { cat "$D/time.san"; fail "ninja build/pc-san"; }
wall=$(( $(date +%s) - t0 ))
peak=$(cat /sys/fs/cgroup/memory.peak 2>/dev/null || echo 0)
progs=$(find build/pc build/pc-san -maxdepth 1 -type f -name 'pc_*' -perm -u+x | sort)
[ -n "$progs" ] || fail "no programs built"
# each tree's syms.ld too: the disc checks (pc-cd, pc-gtelib) read it beside the program; ci_local runs them all with --no-build
for s in build/pc/syms.ld build/pc-san/syms.ld; do [ -f "$s" ] || fail "$s not built"; done
printf '%s\n' $progs build/pc/syms.ld build/pc-san/syms.ld | tar -cf - -T - | zstd -q -3 -T"$JOBS" > ../out.tar.zst || fail "pack"
(cd .. && sha256sum out.tar.zst > out.sha256) || fail "sha256"
echo "== build/pc $(tail -n1 "$D/time.pc"), build/pc-san $(tail -n1 "$D/time.san") (wall user sys); peak $peak"
st ok "$(printf '%s\n' $progs | wc -l)" "$wall" "$peak" "$(tail -n1 "$D/time.pc" | tr ' ' ,)" "$(tail -n1 "$D/time.san" | tr ' ' ,)"
"""


class BuildFailed(Exception):
    """The farm build failed (exit 1); the message is the FAIL line's reason."""


def say(msg):
    print(f"pc_farm_build: {msg}", file=sys.stderr, flush=True)


def major_minor(v):
    """"13.3.0" -> "13.3" (a bare major stays as it is); anything else -> None."""
    m = re.fullmatch(r"(\d+)(?:\.(\d+))?(?:\.\d+)*", v or "")
    return None if not m else m.group(1) if m.group(2) is None else f"{m.group(1)}.{m.group(2)}"


def local_gcc():
    """This host's `gcc -dumpfullversion` (configure_pc.py builds with plain `gcc`), or "" when it cannot be run."""
    try:
        return subprocess.run(["gcc", "-dumpfullversion"], capture_output=True, text=True, timeout=30).stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return ""


def gcc_line(farm, node):
    """The run's gcc line on stderr (`gcc farm X.Y (NODE), here A.B`), and a warning (never a failure) when the majors differ: programs
    built with another compiler may behave unlike this host's own build (ftcov1g: 14 fixtures passed here and failed on the farm)."""
    there, here = major_minor(farm), major_minor(local_gcc())
    say(f"gcc farm {there or '?'} ({node or '?'}), here {here or '?'}")
    if there and here and there.split(".")[0] != here.split(".")[0]:
        say(f"WARNING: gcc major differs: farm gcc {there} ({node or '?'}), here gcc {here}; the fetched programs may behave unlike a local build")


def find_zstd():
    """The zstd binary: PATH, else Homebrew's (this host has it only there)."""
    for p in (shutil.which("zstd"), "/home/linuxbrew/.linuxbrew/bin/zstd"):
        if p and os.access(p, os.X_OK):
            return p
    return None


def job_script():
    return (JOB_SH.replace("@PIPS@", " ".join(ff.q(p) for p in PIPS)).replace("@FORCE_FAIL_FILE@", FORCE_FAIL_FILE)
            .replace("@DISC@", " ".join(DISC_PROGRAMS)))


def pack_list(root):
    """The files the farm job needs, relative to `root`: the tracked files, the PS1 build outputs configure_pc reads, the splat
    inputs and outputs outside config/ and src/ (asm, the disc files' extracts the configure step names), and the SDL3 source."""
    root = Path(root)
    out = set(subprocess.run(["git", "ls-files", "-z"], cwd=root, check=True, capture_output=True).stdout.decode().split("\0"))
    us = root / "build/us"
    for pat in ("main.elf", "*.ld", "*.undefined_funcs_auto.txt", "*.undefined_syms_auto.txt", "ovl/*"):
        out.update(p.relative_to(root).as_posix() for p in us.glob(pat) if p.is_file())
    for p in ("objdiff.json", "bin/.sdl3-src.sha256"):
        if (root / p).is_file():
            out.add(p)
    if (root / "bin/sdl3-src").is_dir():
        out.update(p.relative_to(root).as_posix() for p in (root / "bin/sdl3-src").rglob("*") if p.is_file() or p.is_symlink())
    code = ("import configure, os\n"
            "for name, u in configure.load_units('us').items():\n"
            "    inputs, base, opts = configure.splat_inputs(u['splat'])\n"
            "    asm_dir, ld, extras = configure.splat_outputs(base, opts)\n"
            "    for p in [*inputs, ld, *extras]:\n"
            "        r = os.path.relpath(p, configure.ROOT)\n"
            "        if not r.startswith(('config/', 'src/')): print(r)\n")
    r = subprocess.run([sys.executable, "-c", code], cwd=root, capture_output=True, text=True)
    if r.returncode:
        raise ff.FarmError(f"cannot list the splat inputs and outputs: {r.stderr.strip()[-300:]}")
    out.update(l for l in r.stdout.splitlines() if l)
    missing = [p for p in ("build/us/main.elf", "objdiff.json") if p not in out]
    if missing:
        raise ff.FarmError(f"{', '.join(missing)} missing: run `make` first (the PC build reads the PS1 build's outputs)")
    return sorted(p for p in out if p and ((root / p).exists() or (root / p).is_symlink()))


def make_pack(root, dest, zstd):
    """tar.zst of pack_list(root) at `dest`; -> (files, bytes)."""
    files = pack_list(root)
    lst = dest.with_suffix(".list")
    lst.write_text("\n".join(files) + "\n")
    with open(dest, "wb") as f:
        tar = subprocess.Popen(["tar", "-cf", "-", "--exclude-vcs", "-T", str(lst)], cwd=root, stdout=subprocess.PIPE)
        z = subprocess.run([zstd, "-q", "-3", "-T8"], stdin=tar.stdout, stdout=f)
        tar.stdout.close()
        trc = tar.wait()
    lst.unlink()
    if trc or z.returncode:
        raise ff.FarmError(f"packing the tree failed (tar exit {trc}, zstd exit {z.returncode})")
    return len(files), dest.stat().st_size


class Side:
    """One copy of the farm folder that holds this run's folder: the container's NFS share (`on` = "") or the node's own copy (`on` = " on NODE",
    reached over the node's own ssh). Each side gets the same creation protocol (lock, stage, OWNER nonce, mv -T, lease, reconcile) and the
    same checked removal; `dir` is where the files are on that side, the job always sees them at the NFS path."""

    def __init__(self, rem, runs, name, on=""):
        self.rem, self.runs, self.on = rem, runs, on
        self.dir = f"{runs}/{name}"
        self.lock = f"{runs}/.{name}.lock"     # the creation's flock, and its record: line 1 = nonce (or `closed`), then `made`
        self.staging = f"{runs}/.{name}.stage"   # made, given OWNER, then renamed to self.dir in one step
        self.creating = self.created = False
        self.ended = False      # the creation command's shell is known to have exited (a definite exit status, not a lost or timed-out reply)


class Build:
    def __init__(self, a, rem, root):
        self.a, self.rem, self.root = a, rem, Path(root)
        self.runs = a.runs_dir
        self.token = secrets.token_hex(8)
        self.nonce = secrets.token_hex(16)              # OWNER's content: this invocation's own, independent of the folder name's token
        self.tag = ff.servbot_tag() if a.tag is None else a.tag
        self.prefix = ff.run_prefix(KEY_PREFIX, self.token, self.tag)
        self.key = ff.tagged_key(self.prefix, 1, self.tag)
        self.rev = self.git_rev()
        self.name = f"{RUN_PREFIX}{self.rev[:12]}-{self.token}"
        self.nfs = Side(rem, self.runs, self.name)      # the container's share: every farm command runs in its run folder
        self.node = None                                # the node's Side (setup_node()), None: `nfs` only
        self.where = a.where                            # what the submit says; `any` becomes `nfs` when the node cannot be used
        self.dir, self.lock, self.staging = self.nfs.dir, self.nfs.lock, self.nfs.staging    # the job's view of its folder (the farm's records' cwd)
        self.submitting = False
        self.job = None

    def sides(self):
        return [self.nfs] + ([self.node] if self.node else [])

    def git_rev(self):
        r = subprocess.run(["git", "rev-parse", "HEAD"], cwd=self.root, capture_output=True, text=True)
        rev = r.stdout.strip()
        return rev if re.fullmatch(r"[0-9a-f]{40}", rev) else "0" * 40

    # --- the remote side -----------------------------------------------------------------------------------------------------

    def check_reachable(self):
        """functest_farm's probe_farm: retried, and only a confirmed outage inside the window with --local-in-window builds here."""
        ff.probe_farm(self.rem, say, bool(os.environ.get("PC_FARM_BUILD_FAST")), self.a.local_in_window)

    def node_online(self):
        """Whether `farm nodes` (which lists only the online machines) lists the node as a local-copy machine. -> (online, why not)."""
        rc, out, err = self.rem.farm(os.path.dirname(self.runs), "nodes", timeout=60)
        if rc != 0:
            return False, f"`farm nodes` gave exit {rc}: {(err or out).strip()[:120]}"
        for line in out.splitlines():
            f = line.split()
            if f and f[0] == self.a.node_name:
                return ("local" in f[1:]), f"`farm nodes` lists {self.a.node_name} without MODE local"
        return False, f"{self.a.node_name} is offline (`farm nodes` does not list it)"

    def setup_node(self):
        """`any` and `local` also put the run folder in the node's own copy of the farm folder (functest_farm's probe_node: its home_root from
        its own config, over its own ssh; no data_root needed). A node that cannot be used (its ssh or config fails, no home_root, offline):
        `any` says so and goes on with `nfs`, `local` fails (exit 2)."""
        if self.where == "nfs":
            return
        try:
            node = ff.probe_node(self.a, ff.Remote(shlex.split(self.a.ssh), self.a.node_host, self.rem.sig, None), need_data=False)
            online, why = self.node_online()
            if not online:
                raise ff.NodeError(why)
        except ff.NodeError as e:
            if self.where == "local":
                raise ff.FarmError(f"--where local: the node {self.a.node_name} cannot be used: {e}") from e
            say(f"the node {self.a.node_name} is not used for this run ({e}); going on with --where nfs (the lab machines)")
            self.where = "nfs"
            return
        self.node = Side(node.rem, node.runs_dir, self.name, f" on {node.name}")
        say(f"the node {node.name} takes the job from its own copy ({node.runs_dir}); the run folder goes to both copies; --where {self.where}")

    def drop_node(self, e):
        """The node passed setup_node() but staging its copy failed (its runs folder cannot be made or written, an upload or its ssh failed):
        FarmError `e`. `local` keeps that a farm error (exit 2). `any` settles the node's partial creation now (remove_created() of a made
        folder, reconcile() of a lost or failed creation) and, only when that is confirmed clean, forgets the node's copy and goes on with
        `--where nfs` from the share's copy (already staged). A path on the node it cannot resolve keeps the node's Side as it is (cleanup()
        tries it again and reports it: never PASS) and is exit 2, saying why. A signal during this cleanup is Cancelled as anywhere else."""
        if self.where == "local":
            raise e
        node = self.node
        problems = self.remove_created(node) if node.created else self.reconcile(node) if node.creating else []
        if problems:
            raise ff.FarmError(f"the node {self.a.node_name} failed after its check ({e}), and its partial run folder is not confirmed "
                               f"cleaned ({'; '.join(problems)}): not going on with --where nfs while a path on it is unresolved") from e
        node.creating = node.created = False
        self.node = None
        self.where = "nfs"
        say(f"the node {self.a.node_name} cannot take this run after all ({e}); its copy is cleaned; going on with --where nfs "
            f"(the lab machines) from the share's copy")

    def expire_stale(self):
        """Delete .pcb- creation locks and staging folders older than 12 h (no job ever runs in them), and pcb- folders older than 12 h
        that no farm job uses (a run killed with SIGKILL leaves one), in the container's share and in the node's copy. Which run folders are
        in use is ff.FarmView's verdict over the whole `farm ls -a` list plus `farm status` of each folder's recorded job id (its `job` file),
        asked of the farm once for both sides by the path the job sees (the NFS path: a node folder's job has the same cwd): a folder whose
        job may have fallen past the list's cap is kept and said ("cannot tell"), never swept; a farm error keeps them all."""
        runs = []
        for side in self.sides():
            rc, out, err = side.rem.text(f"cd {ff.q(side.runs)} 2>/dev/null || exit 0; for d in {RUN_PREFIX}* .{RUN_PREFIX}*; do [ -e \"$d\" ] && "
                                         f"[ -n \"$(find \"$d\" -maxdepth 0 -mmin +{STALE_MIN})\" ] || continue; "
                                         f"o=$(stat -c %Y -- \"$d/{OWNER}\" 2>/dev/null); j=$(head -c 64 -- \"$d/{JOB_FILE}\" 2>/dev/null | tr -cd 0-9a-z); "
                                         f"s=$(head -n1 -- \"$d/status\" 2>/dev/null | cut -d' ' -f1 | tr -cd a-z); "
                                         f"echo \"$d ${{o:--}} ${{j:--}} ${{s:--}}\"; done; true", timeout=60)
            found = [f for f in (l.split() for l in (out.splitlines() if rc == 0 else [])) if len(f) == 4]
            for n in (f[0] for f in found if AUX_RE.match(f[0])):
                self.sweep(side, f"{side.runs}/{n}", "stale creation leftover")
            runs += [(side, *f) for f in found if RUN_RE.match(f[0])]
        if not runs:
            return
        try:
            view = self.rem.view(self.runs, [j for _, _, _, j, _ in runs if j != "-"])
        except ff.FarmError as e:
            say(f"cannot read the farm's jobs ({e}): {len(runs)} stale run folder(s) kept")
            return
        for side, n, owner, job, word in runs:
            d = f"{side.runs}/{n}"
            v = view.verdict(f"{self.runs}/{n}", created=float(owner) if owner.isdigit() else None, ids=[] if job == "-" else [job],
                             ended=word in ("ok", "fail"), ids_complete=True)   # one keyed submit per folder: its job id is its only job
            if v == "free":
                self.sweep(side, d, "stale run folder")
            elif v == "unknown":
                say(f"stale run folder {d}{side.on} kept: cannot tell whether a farm job still uses it (its job is past the `farm ls` cap)")

    def sweep(self, side, path, what):
        """expire_stale()'s removal: "deleted" only when rm succeeded and the path is gone, else the failure is said (the sweep is best
        effort: a later run tries again)."""
        rc, out, err = side.rem.text(f"rm -rf -- {ff.q(path)} && test ! -e {ff.q(path)} && test ! -L {ff.q(path)}", timeout=300)
        if rc == 0:
            say(f"deleted a {what} {path}{side.on}")
        else:
            say(f"cannot delete a {what} {path}{side.on} (exit {rc}: {err.strip()[:120]}): kept, a later run tries again")

    def stage(self, side, pack, jobsh):
        # the intent first: a lost or cancelled reply may still have made the folder, so cleanup() reconciles it. Ownership exists before the
        # folder is visible: under the run's lock the command records the nonce, makes the staging folder (records `made`), writes OWNER =
        # the nonce into it and renames it to the run folder in one step (mv -T: rename(2)). A lock that is not empty (reconcile()'s `closed`,
        # or a name collision) or a stage or folder of that name already there refuses the creation before anything is made. The same
        # command on each side (the share, then the node's copy over its own ssh), each with its own lock.
        side.creating = True
        lk, sg, d = (ff.q(os.path.basename(x)) for x in (side.lock, side.staging, side.dir))
        rc, out, err = side.rem.text(f"mkdir -p -- {ff.q(side.runs)} && cd -- {ff.q(side.runs)} && exec 9>>{lk} && flock -w 30 9"
                                     f" && [ ! -s {lk} ] && [ ! -e {sg} ] && [ ! -e {d} ] && echo {self.nonce} >&9 && mkdir -- {sg} && echo made >&9"
                                     f" && printf '%s\\n' {self.nonce} > {sg}/{OWNER} && mv -T -- {sg} {d} && cd -- {d}"
                                     f" && [ \"$(cat -- {OWNER})\" = {self.nonce} ] && pwd -P", timeout=60)
        side.ended = rc not in (-1, 255)           # ssh gave the command's own exit status: nothing of it still runs there
        if rc != 0 or out.strip() != side.dir:
            raise ff.FarmError(f"cannot create the run folder {side.dir}{side.on} (exit {rc}): {(err or out).strip()[:200]}")
        side.created = True
        lease = json.dumps({"host": os.uname().nodename, "pid": os.getpid(), "time": int(time.time()), "task": self.tag, "rev": self.rev})
        for name, src, data in ((".lease", None, lease), ("job.sh", jobsh, None), ("src.tar.zst", pack, None)):
            if data is not None:
                cmd = f"cd -- {ff.q(side.dir)} && printf '%s\\n' {ff.q(data)} > {name}"
            else:
                cmd = f"cd -- {ff.q(side.dir)} && cat > {name}.part && mv -f {name}.part {name}"
            rc, out, err = side.rem.text(cmd, stdin_path=src, timeout=900)
            if rc != 0:
                raise ff.FarmError(f"cannot upload {name}{side.on} (exit {rc}): {(err or out).strip()[:200]}")

    def submit(self):
        force = "1" if os.environ.get("PC_FARM_BUILD_FORCE_FAIL") == "1" else "0"
        cmd = (f"run -d --key {ff.q(self.key)} -c {self.a.cpus} -m {self.a.mem} -t {self.a.time} --where {self.where} --no-venv -n mml-pcb"
               f" bash job.sh {ff.q(self.a.repo_root)} {force} {self.a.cpus}")
        self.submitting = True
        for k in range(4):
            rc, out, err = self.rem.farm(self.dir, cmd, timeout=120)
            if rc > 0 and rc != 255:
                raise ff.FarmError(f"`farm run` was rejected (exit {rc}): {(err or out).strip()[:300]}")
            lines = out.strip().splitlines()
            if rc == 0 and lines and re.match(r"^[0-9a-z]{6,12}$", lines[0].strip()):
                self.job = lines[0].strip()
                self.record_job()
                return self.job
            say(f"doubtful reply to `farm run` (exit {rc}); sending the identical command again (same key {self.key})")
            time.sleep(min(2 ** k, 5) * (0 if os.environ.get("PC_FARM_BUILD_FAST") else 1))
        recs = self.rem.records(self.dir, self.key)
        if len(recs) != 1:
            raise ff.FarmError(f"submit not confirmed (the farm's records show {len(recs)} job(s) for key {self.key})")
        self.job = recs[0]["id"]
        self.record_job()
        return self.job

    def record_job(self):
        """The job id into the run folder's JOB_FILE on each side, so a later run's expire_stale() can ask the farm about this folder by id (a
        folder without one is kept while the farm cannot tell). Best effort: a failure is said, never fatal."""
        for side in self.sides():
            rc, out, err = side.rem.text(f"cd -- {ff.q(side.dir)} && printf '%s\\n' {ff.q(self.job)} > {JOB_FILE}", timeout=60)
            if rc != 0:
                say(f"cannot record the job id in {side.dir}/{JOB_FILE}{side.on} (exit {rc}: {(err or out).strip()[:120]}): a later sweep may keep the folder")

    def status(self):
        rc, out, err = self.rem.farm(self.dir, f"status --json {ff.q(self.job)}", timeout=60)
        if rc != 0:
            raise ff.FarmError(f"`farm status --json {self.job}` failed (exit {rc}): {(err or out).strip()[:200]}")
        try:
            rec = json.loads(out)
        except ValueError as e:
            raise ff.FarmError(f"`farm status --json` gave unparsable output: {e}") from e
        return rec[0] if isinstance(rec, list) and rec else rec

    def side_of(self, rec):
        """The Side whose copy the job used, from the farm's record (`node`): the node's copy when it ran on the node, the share otherwise;
        None when the record names no machine (it never reached one: nothing was written anywhere). A record naming the node when this run
        did not stage its copy, or a machine that is not a name, is a farm error: the results are never read from a side the job did not use."""
        node = rec.get("node")
        if node is None or node == "":
            return None
        if not isinstance(node, str):
            raise ff.FarmError(f"the farm's record of job {self.job} names an unknown machine ({node!r})")
        if node == self.a.node_name:
            if not self.node:
                raise ff.FarmError(f"the farm's record says job {self.job} ran on {node}, whose copy this run did not stage")
            return self.node
        return self.nfs

    def wait_started(self, deadline_at):
        """--local-in-window: functest_farm's wait_queued on this job (PC_FARM_BUILD_TEST_FORCE_FULL / _TEST_CLOCK, TEST ONLY). Past the deadline
        wait() reports it."""
        ff.wait_queued(lambda: self.status().get("state") == "queued", self.a.farm_wait, deadline_at, say, "the job was", "PC_FARM_BUILD",
                       bool(os.environ.get("PC_FARM_BUILD_FAST")))

    def wait(self, deadline_at):
        errors = 0
        while True:
            if time.monotonic() > deadline_at:
                raise ff.FarmError(f"deadline: the job had not ended after {self.a.deadline:g} s (it is cancelled)")
            left = max(1, min(ff.WAIT_SECS, int(deadline_at - time.monotonic())))
            rc, out, err = self.rem.farm(self.dir, f"wait {ff.q(self.job)} --timeout {left}", timeout=left + 60)
            if rc in (0, 1):
                return
            if rc == 124:
                errors = 0
                continue
            errors += 1
            say(f"`farm wait` gave exit {rc}: {(err or out).strip()[:120]} ({errors}/10)")
            if errors >= 10:
                raise ff.FarmError(f"`farm wait` failed {errors} times in a row (last exit {rc})")
            time.sleep(0 if os.environ.get("PC_FARM_BUILD_FAST") else 5)

    def read(self, side, name, timeout=60):
        rc, out, err = side.rem.text(f"cat -- {ff.q(side.dir + '/' + name)}", timeout=timeout)
        return out if rc == 0 else ""

    def judge(self):
        """-> (status fields, record, side) of a job that ended OK, read from the side the farm's record says it ran on; BuildFailed with the
        build log's tail otherwise."""
        rec = self.status()
        side = self.side_of(rec)
        if side is None and rec.get("state") == "done":
            raise ff.FarmError(f"the farm's record of job {self.job} says done but names no machine: its results cannot be found")
        out = ""
        if side is not None:
            say(f"job {self.job} ran on {rec.get('node')}: its results are read from {side.dir}{side.on or ' (the share)'}")
            rc, out, err = side.rem.text(f"cd -- {ff.q(side.dir)} && {{ head -n1 -- status; echo; echo {GCC_SEP}; head -n1 -- gcc; }} 2>/dev/null; true",
                                         timeout=60)
            out = out if rc == 0 else ""
        status, _, gcc = out.partition(GCC_SEP)
        st = status.split()
        gcc_line(gcc.strip(), rec.get("node"))
        if rec.get("state") != "done" or rec.get("exit") not in (0, None) or not st or st[0] != "ok":
            tail = "\n".join(self.read(side, "build.log", timeout=120).splitlines()[-LOG_TAIL:]) if side else "(the job reached no machine: no build.log)"
            print(f"--- farm job {self.job} ({rec.get('node') or '?'}): state {rec.get('state')}, exit {rec.get('exit')}, "
                  f"reason {rec.get('reason')!r}; last {LOG_TAIL} lines of build.log:\n{tail}\n---", file=sys.stderr, flush=True)
            why = " ".join(st[1:]) if st and st[0] == "fail" else f"job {rec.get('state')}, exit {rec.get('exit')}"
            raise BuildFailed(f"{self.rev[:12]}: job {self.job} on {rec.get('node') or '?'}: {why}")
        return st, rec, side

    def fetch(self, side, zstd):
        """out.tar.zst and out.sha256 from `side` (the one judge() found the job ran on) -> build/pc-farm/, its sha256 checked, unpacked into the
        tree (build/pc/pc_*, build/pc-san/pc_*, both syms.ld)."""
        work = self.root / WORK
        dest = work / "out.tar.zst"
        want = self.read(side, "out.sha256").split()
        rc, blob, err = side.rem.run(f"cat -- {ff.q(side.dir + '/out.tar.zst')}", timeout=900)
        if rc != 0 or not want:
            raise ff.FarmError(f"cannot fetch the programs{side.on} (exit {rc}): {err.strip()[:200]}")
        if hashlib.sha256(blob).hexdigest() != want[0]:
            raise ff.FarmError("the fetched programs' sha256 does not match the job's (a broken transfer)")
        dest.write_bytes(blob)
        z = subprocess.Popen([zstd, "-dc", str(dest)], stdout=subprocess.PIPE)
        t = subprocess.run(["tar", "-xf", "-"], cwd=self.root, stdin=z.stdout)
        z.stdout.close()
        if z.wait() or t.returncode:
            raise ff.FarmError(f"unpacking the programs failed (zstd exit {z.returncode}, tar exit {t.returncode})")
        dest.unlink()
        return len(blob)

    def cleanup(self):
        """Every exit path: cancel this run's own job (by its key), then on each side (the share, the node's copy) delete the run folder and its
        lock (remove_created(): both removals checked, the removal said) or reconcile() a creation whose reply was lost. A job not confirmed
        cancelled keeps both folders (it may still use one). -> problems (empty: all clean)."""
        remotes = [s.rem for s in self.sides()]
        was = [r.cancellable for r in remotes]
        for r in remotes:                   # after a signal the shared flag stays set: neither client may abort the cleanup
            r.cancellable = False
        problems = []
        try:
            if self.submitting:
                try:
                    for r in self.rem.records(self.dir, self.prefix, active=True):
                        rc, out, err = self.rem.farm(self.dir, f"cancel --wait --timeout 60 {ff.q(r['id'])}", timeout=100)
                        if rc != 0:
                            problems.append(f"job not confirmed cancelled: {r['id']} (exit {rc})")
                    left = self.rem.records(self.dir, self.prefix, active=True)
                    if left:
                        problems.append("jobs still active: " + " ".join(r["id"] for r in left))
                except ff.FarmError as e:
                    problems.append(f"cannot list or cancel this run's job: {e}")
            busy = bool(problems)
            for side in self.sides():
                if side.created:
                    if busy:
                        problems.append(f"run folder kept: {side.dir}{side.on}")
                    else:
                        problems += self.remove_created(side)
                elif side.creating:
                    problems += self.reconcile(side)
        finally:
            for r, c in zip(remotes, was):
                r.cancellable = c
        return problems

    def remove_created(self, side):
        """cleanup() of a run folder this run made on `side`: delete it, then its lock; each removal counts only when its rm succeeded and the
        path is gone afterwards (a lock that will not go is a cleanup problem like the folder); a clean removal is said. -> problems."""
        d, lk = ff.q(side.dir), ff.q(side.lock)
        gone = "{ [ ! -e %s ] && [ ! -L %s ]; }"
        script = (f"if rm -rf -- {d} && {gone % (d, d)}; then r=removed; else r=stuck; fi\n"
                  f"if rm -f -- {lk} && {gone % (lk, lk)}; then l=removed; else l=stuck; fi\n"
                  f"echo \"dir=$r lock=$l\"\n")
        rc, out, err = side.rem.text(script, timeout=300)
        m = re.fullmatch(r"dir=(removed|stuck) lock=(removed|stuck)", out.strip())
        if rc != 0 or not m:
            return [f"run folder {side.dir}{side.on} and its lock not confirmed removed (exit {rc}: {(err or out).strip()[:120]})"]
        problems = []
        if m.group(1) == "stuck":
            problems.append(f"run folder {side.dir}{side.on} still exists after rm -rf")
        if m.group(2) == "stuck":
            problems.append(f"lock {side.lock}{side.on} still exists after rm -f")
        if not problems:
            say(f"deleted the run folder {side.dir} and its lock{side.on or ' (the share)'}")
        return problems

    LOCK_WAIT = 120                     # reconcile(): how long a still-running creation command may hold the lock (tests lower it)

    def reconcile(self, side):
        """The creation's reply on `side` was lost or cancelled (its command may still run there): settle it, then reconcile every path it may
        have made. Under the run's lock (waiting LOCK_WAIT s for a creation still running) it reads the record: a lock without the nonce gets
        `closed`, so a creation that starts later refuses; the staging folder is deleted when the record says this run made it (`made`), is
        an unresolved ownership when the record has the nonce but not `made` (cut off between the mkdir and recording it), and is foreign
        otherwise; the run folder is deleted only when its OWNER holds this run's nonce. Removed and foreign paths are said; a creation that
        still holds the lock, an unresolved ownership or a path that would not go is a cleanup problem (kept; expire_stale() of a later run
        deletes the leftovers after STALE_MIN minutes). The lock goes once the nonce's creation is settled and nothing is left; a lock whose
        rm fails or that is still there afterwards is a cleanup problem too. A creation known to have ended (`ended`) whose parent folder does
        not exist made nothing: said, no problem (the parent is not made just to close a lock no creation can reach). -> problems."""
        lk, sg, d = (ff.q(os.path.basename(x)) for x in (side.lock, side.staging, side.dir))
        n, on = self.nonce, side.on
        rd = ff.q(side.runs)
        script = ((f"if [ ! -e {rd} ] && [ ! -L {rd} ]; then echo nodir; exit 0; fi\n" if side.ended else "")
                  + f"mkdir -p -- {rd} && cd -- {rd} || exit 3\n"
                  f"exec 9>>{lk} || exit 3\n"
                  f"flock -w {self.LOCK_WAIT} 9 || {{ echo busy; exit 0; }}\n"
                  f"first=$(head -n 1 -- {lk}); made=\n"
                  f"[ -z \"$first\" ] && echo closed >&9\n"
                  f"[ \"$first\" = {n} ] && grep -qx made -- {lk} && made=1\n"
                  f"if [ ! -e {sg} ] && [ ! -L {sg} ]; then s=absent\n"
                  f"elif [ -n \"$made\" ]; then if rm -rf -- {sg} && [ ! -e {sg} ] && [ ! -L {sg} ]; then s=removed; else s=stuck; fi\n"
                  f"elif [ \"$first\" = {n} ]; then s=unresolved\n"
                  f"else s=foreign; fi\n"
                  f"if [ ! -e {d} ] && [ ! -L {d} ]; then r=absent\n"
                  f"elif [ ! -L {d} ] && [ \"$(cat -- {d}/{OWNER} 2>/dev/null)\" = {n} ]; then if rm -rf -- {d} && [ ! -e {d} ] && [ ! -L {d} ]; then r=removed; else r=stuck; fi\n"
                  f"else r=foreign; fi\n"
                  f"l=kept; if [ \"$first\" = {n} ] && [ \"$s\" != unresolved ] && [ \"$s\" != stuck ] && [ \"$r\" != stuck ]; then\n"
                  f"  if rm -f -- {lk} && [ ! -e {lk} ] && [ ! -L {lk} ]; then l=removed; else l=stuck; fi; fi\n"
                  f"echo \"stage=$s dir=$r lock=$l\"\n")
        rc, out, err = side.rem.text(script, timeout=self.LOCK_WAIT + 300)
        what = out.strip()
        if rc == 0 and what == "nodir":
            say(f"the creation of {side.dir}{on} ended without making {side.runs}: nothing of it to delete")
            return []
        if rc == 0 and what == "busy":
            return [f"run folder {side.dir}{on}: ownership unresolved: its creation command still held {side.lock} after {self.LOCK_WAIT} s "
                    f"(whatever it makes is kept; expire_stale() deletes it after {STALE_MIN} min)"]
        m = re.fullmatch(r"stage=(absent|removed|stuck|unresolved|foreign) dir=(absent|removed|stuck|foreign) lock=(kept|removed|stuck)", what)
        if rc != 0 or not m:
            return [f"run folder {side.dir}{on} not reconciled after a lost mkdir reply (exit {rc}: {(err or what).strip()[:120]})"]
        st, dr, lock = m.groups()
        problems = []
        if st == "removed":
            say(f"the mkdir reply was lost, but the staging folder was made: deleted {side.staging}{on}")
        elif st == "foreign":
            say(f"staging folder {side.staging}{on} kept: this run's lock does not record making it (not made by this run)")
        elif st == "unresolved":
            problems.append(f"staging folder {side.staging}{on} kept: ownership unresolved (the creation was cut off between its mkdir and "
                            f"recording it; expire_stale() deletes it after {STALE_MIN} min)")
        elif st == "stuck":
            problems.append(f"staging folder {side.staging}{on} still exists after rm -rf")
        if dr == "removed":
            say(f"the mkdir reply was lost, but the run folder was made: deleted {side.dir}{on}")
        elif dr == "foreign":
            say(f"run folder {side.dir}{on} kept: it does not hold this run's {OWNER} (not made by this run)")
        elif dr == "stuck":
            problems.append(f"run folder {side.dir}{on} still exists after rm -rf")
        if lock == "stuck":
            problems.append(f"lock {side.lock}{on} still exists after rm -f")
        return problems

    def run(self, zstd):
        deadline_at = time.monotonic() + self.a.deadline
        first = None
        work = self.root / WORK
        work.mkdir(parents=True, exist_ok=True)
        try:
            self.check_reachable()
            self.setup_node()
            pack, jobsh = work / "src.tar.zst", work / "job.sh"
            nfiles, nbytes = make_pack(self.root, pack, zstd)
            jobsh.write_text(job_script())
            say(f"{self.rev[:12]}: packed {nfiles} files ({nbytes / 1e6:.1f} MB); uploading to {self.dir}" + (f" and {self.node.dir}{self.node.on}" if self.node else ""))
            self.expire_stale()
            self.stage(self.nfs, pack, jobsh)
            if self.node:
                try:
                    self.stage(self.node, pack, jobsh)
                except ff.FarmError as e:
                    self.drop_node(e)
            pack.unlink()
            say(f"job {self.submit()} submitted (key {self.key}, -c {self.a.cpus} -m {self.a.mem} -t {self.a.time} --where {self.where}); waiting")
            if self.a.local_in_window:
                self.wait_started(deadline_at)
            self.wait(deadline_at)
            st, rec, side = self.judge()
            fetched = self.fetch(side, zstd)
            nprog, wall, peak = st[1], st[2], int(st[3]) // (1 << 20)
            say(f"build/pc {st[4]}, build/pc-san {st[5]} (wall,user,sys s on the farm)")
            return f"PASS ({self.rev[:12]}: job {self.job} on {rec.get('node') or '?'}, {nprog} programs, build {wall} s wall, peak {peak} MB, fetched {fetched / 1e6:.1f} MB)"
        except ff.FarmError as e:
            first = e                       # a cleanup error below would replace it: its message keeps this one
            raise
        finally:
            problems = self.cleanup()
            for p in problems:
                say(p)
            if problems:
                raise ff.FarmError((f"{first}; then " if first else "") + "cleanup: " + "; ".join(problems))


def local_build(root, reason):
    say(f"building here ({reason}): nice make pc pc-san")
    r = subprocess.run(["nice", "make", "pc", "pc-san"], cwd=root)
    return r.returncode


def main(argv=None, root=ROOT):
    ap = argparse.ArgumentParser(description="Build build/pc and build/pc-san as one farm job and fetch their programs.")
    ap.add_argument("--remote", default=ff.REMOTE, help="the farm's container (default $FARM_REMOTE or chris@chris)")
    ap.add_argument("--ssh", default=os.environ.get("FARM_SSH", "ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30"))
    ap.add_argument("--runs-dir", default=ff.RUNS_DIR, help="the farm folder that holds the run folders (default %(default)s)")
    ap.add_argument("--repo-root", default=str(root), help="PC_REPO_ROOT of the programs: the tree they run in (default this tree)")
    ap.add_argument("--where", choices=ff.WHERE, default="any", help="which copy of the files the job may use, said in the submit: any = the lab machines "
                    "and the node (the run folder goes to both copies; default), nfs = the lab machines only (the share), local = the node only")
    ap.add_argument("--node-host", default=ff.NODE_HOST, help="user@host of the farm node, reached from this machine (default $FARM_NODE_HOST or %(default)s)")
    ap.add_argument("--node-name", default=ff.NODE_NAME, help="the node's id in the farm (default %(default)s)")
    ap.add_argument("--node-config", default=ff.NODE_CONFIG, help="the node's own config on the node, for its home_root (default %(default)s)")
    ap.add_argument("--node-runs-dir", default=None, help="the run folders' parent in the node's copy (default: home_root + the --runs-dir path below /farm/home)")
    ap.add_argument("--cpus", type=int, default=16, help="-c of the job and ninja's -j (1..16, default 16)")
    ap.add_argument("--mem", default="4G", help="-m of the job (default 4G: measured peak 2.3 GB with -c 16, x1.5)")
    ap.add_argument("--time", default="45m", help="-t of the job (default 45m)")
    ap.add_argument("--deadline", type=float, default=4 * 3600, help="seconds from the submit until the run gives up (exit 2; default 4 h)")
    ap.add_argument("--local-in-window", action="store_true", help="inside the local window, build here when the farm is unreachable or the job queued for --farm-wait")
    ap.add_argument("--farm-wait", type=float, default=ff.FARM_WAIT, help="with --local-in-window: seconds queued before it builds here, at least the default (%(default)g)")
    ap.add_argument("--tag", default=None, help=argparse.SUPPRESS)       # tests: the Servbot task (default `servbot current`)
    a = ap.parse_args(argv)
    ff.check_farm_wait(ap, a, "PC_FARM_BUILD")
    if not 1 <= a.cpus <= 16 or not ff.SIZE_RE.match(a.mem) or not re.fullmatch(r"[1-9][0-9]*[smh]?", a.time) or not os.path.isabs(a.repo_root):
        print("pc_farm_build: error: --cpus 1..16, --mem like 6G, --time like 45m and an absolute --repo-root", file=sys.stderr)
        return 2
    nr = a.node_runs_dir
    if not ff.HOST_RE.match(a.node_host) or (nr is not None and (not ff.PATH_RE.match(nr) or ".." in nr or nr.endswith("/") or "//" in nr)):
        print("pc_farm_build: error: --node-host like user@host and --node-runs-dir an absolute path of plain names", file=sys.stderr)
        return 2
    zstd = find_zstd()
    if not zstd:
        print("pc_farm_build: error: no zstd (PATH or /home/linuxbrew/.linuxbrew/bin/zstd)", file=sys.stderr)
        return 2
    with ff.Signals() as sig:
        rem = ff.Remote(shlex.split(a.ssh), a.remote, sig, say)
        b = None
        try:
            b = Build(a, rem, root)
            line = b.run(zstd)
            print(f"pc-farm-build: {line}", flush=True)
            return 0
        except BuildFailed as e:
            print(f"pc-farm-build: FAIL ({e})", flush=True)
            return 1
        except ff.FarmFull as e:
            try:                                      # the job's cleanup took its time: the window may have closed since
                inside, reason = ff.window()
            except ff.FarmError as w:
                inside, reason = False, str(w)
            if not inside:
                say(f"{e}, but the window closed before the local build ({reason}): no local build")
                print("pc-farm-build: no verdict (nothing was built here; retry the farm)", flush=True)
                return 2
            rc = local_build(root, str(e))
            print(f"pc-farm-build: LOCAL {'PASS' if rc == 0 else 'FAIL'} ({e})", flush=True)
            return 0 if rc == 0 else 1
        except ff.Cancelled:
            say("cancelled (the job is cancelled and its folder deleted)")
            return 130
        except ff.FarmError as e:
            say(f"error: {e}")
            print("pc-farm-build: no verdict (nothing was built here; retry the farm)", flush=True)
            return 2


if __name__ == "__main__":
    sys.exit(main())
