#!/usr/bin/env python3
"""Build build/pc and build/pc-san as one farm job and fetch their programs (the farmtest's PC builds, off this host).

    .venv/bin/python tools/pc/pc_farm_build.py [--local-in-window]     # from the tree whose build/us is built (`make`)

What it does, in this order (every farm command runs from inside /farm/home/chris, as the farm wants):
1. one `true` over the farm's ssh (unreachable: see the local window below);
2. packs the tree's sources: `git ls-files`, the PS1 build outputs configure_pc reads (build/us main.elf, the linker scripts and
   undefined-symbol files, build/us/ovl, objdiff.json), the splat inputs and outputs and the SDL3 source (bin/sdl3-src) into a tar.zst
   (~40 MB) in build/pc-farm/;
3. makes one run folder `<runs>/pcb-<rev12>-<token>`, owned before it is visible: one command, under the flock of `.pcb-<rev12>-<token>.lock`
   beside it, refuses a lock that is not empty or a staging folder or run folder of that name already there, records a per-invocation
   nonce (in no name) in the lock, makes `.pcb-<rev12>-<token>.stage`, records `made`, writes `.owner` = the nonce into it and renames it
   to the run folder in one step (`mv -T`); a `.lease` names this host, pid, time and Servbot task), uploads the pack and job.sh, and submits ONE `farm run -d --key mml-pcb-<token>-a1[@TASK] -c 16 -m 4G
   -t 45m --where nfs --no-venv`; a doubtful reply is settled by sending the identical command again (same key), then by the farm's
   records, never with a new key;
4. the job (job.sh, in the run folder on the NFS: the farm's /scratch is a tmpfs sized to -m) unpacks the tree, makes a uv venv with
   requirements.txt's pins, runs `configure_pc.py --repo-root <this tree>` and `--sanitize` (PC_REPO_ROOT names this tree, where the
   programs run), `ninja -j16` for build/pc (`pc` plus DISC_PROGRAMS, the disc checks' programs outside `pc`) and then
   build/pc-san (pc-san reuses build/pc's SDL3), records memory.peak and packs the top-level programs (build/pc/pc_*, build/pc-san/pc_*) and each tree's syms.ld into out.tar.zst with its sha256;
5. waits (`farm wait ID` in 300 s steps), judges the job by `farm status --json` and job.sh's status file, fetches out.tar.zst,
   checks its sha256 and unpacks it here;
5b. a job the farm ended by its time limit (`failed`, reason `time limit (...) reached`) is resubmitted ONCE, pinned with `--node big-box`
   (SLOW_PIN: `farm` has no exclude option; since 2026-11-16 newfarm takes jobs first and crawls on them, j1351's build hit its 45 min
   limit there, m7-ftslow1), with the next attempt's key (`...-a2[@TASK]`) after the run folder's job outputs are deleted (the upload is
   kept); a second time limit fails the run like any failed build;
5c. a job the farm reports `lost` (an infrastructure loss, e.g. `farm agent restarted - please resubmit`, exit 143: j1342/j1343 on
   2026-11-16, or its node went offline: j1361 on newfarm) is resubmitted ONCE, pinned with `--node big-box` (m7-ftslow2), with the next
   attempt's key after the run folder's job outputs are deleted (the farm guide);
5a. core fallback (m7-farmfit1, user 2026-11-17): a first job of more than FALLBACK_CPUS cores still `queued` FALLBACK_WAIT seconds
   after its submit (`--fallback-wait`; no machine had 16 free cores) is cancelled (`farm cancel --wait`; an exit other than 0, or a
   record still active afterwards, is an error, never a resubmit; a job that started is left alone) and resubmitted ONCE at `-c 8`
   (`ninja -j8`), the same memory, -t scaled by cpus/8 (45m -> 90m), under the next attempt's key (the command differs); the run folder's
   `job.all` lists every job id it had (the cancelled one too). It does not use 5b-5d's one resubmit: a fallen-back job still gets that
   (as attempt 3). The farm cannot cancel only a queued job (m7-farmfit1fix): the record after the cancel decides. Ended `done`/`failed`
   = judged as it is; `cancelled` with a `started` time = the job began before the cancel took effect, a lost attempt: resubmitted once
   on the original rule (the same -c and -t, the next attempt's key; not the fallback, and not 5b-5d's resubmit either); `cancelled`
   without one = the fallback. No fallback when --deadline leaves less than FALLBACK_COST (a cancel and an 8-core build), no
   replacement submit when less than FALLBACK_RUN_MIN remains after output cleanup; the polls never sleep past the deadline. The --local-in-window
   wait's clock starts at the first submit and runs through the fallback. A confirmed start on any attempt rules out the local move;
5d. a build that FAILED on a node of the slow/unstable set (functest_farm.SLOW_NODES: newfarm; j1365's gcc 13.3 `ninja build/pc-san`,
   m7-ftslow2) is resubmitted ONCE the same way, pinned to big-box, after its first FAILED: block and log tail are printed; a second
   failure is real; 5b, 5c and 5d share job.retry's marking and one budget: a run gets at most one resubmit (attempt 2 is the last;
   attempt 3 after 5a's fallback or its started-then-cancelled resubmit, which are not counted);
6. on every exit path (PASS, FAIL, Ctrl-C/SIGTERM, deadline, a farm error) cancels only this run's own job and deletes the run folder
   and its lock; the intent to create it is recorded before the creation, so a lost or cancelled reply is reconciled under the same lock
   (waiting up to 120 s for a creation command still running there): an empty lock gets `closed` (a creation arriving later refuses),
   the staging folder is deleted when the lock records this nonce and `made`, the run folder when its `.owner` holds the nonce; a
   creation still holding the lock, a staging folder made but not yet recorded (cut off between its mkdir and `made`) or a path that
   will not go is reported as a cleanup problem. After the programs are fetched and verified the verdict survives with one warning.
   A deletion failure is recorded by run name and owner nonce in the local cache, scoped to this farm host and runs directory.
   The next start retries these deletions first and expires their records once both paths are confirmed gone.
   A cleanup failure before verification is an error. Foreign paths are kept and said. SIGKILL leaves cleanup to a later start.
   Both the build and release clients check pcb- folders and creation leftovers older than six hours. "In use" is
   functest_farm's FarmView verdict over the whole `farm ls -a`
   list (the newest 2001 records; plain `ls`, `--active` too, gives only ~200) plus `farm status` of the folder's recorded job id (its
   `job` file, written after the submit): a folder whose status file says ok/fail, or whose job the farm reports ended or forgot, or that
   the list must cover, is swept; one it cannot tell about (its job may be past the cap) is kept and said, and a farm error keeps them
   all. "deleted" is said only when that rm exits 0 and the path is gone, else "cannot delete" (kept for a later run; the sweep never
   changes the exit code).

A failed farm build fails this command (exit 1) with the job's first ninja `FAILED:` block (the target, its command and its errors: 40
lines, then only the error lines past them) and the last 60 lines of its build.log on stderr.

The local window (`--local-in-window`, tools/local_window.py; the probe, the queued wait and the --farm-wait rules are functest_farm's
shared code): inside the window, a confirmed farm outage (the ssh probe retried as in functest_farm: every try a timeout or a network
error) or a job still queued after `--farm-wait` (at least 7200 s, the default; needs --local-in-window) cancels the job and builds here
instead (`nice make pc pc-san`), saying why. The window is looked at again after that cleanup: closed by then, no local build (exit 2).
Outside the window there is never a local build (unreachable or past --deadline: exit 2, "retry the farm"); any other ssh failure
(config, key, host key) is exit 2 at once, in or out of the window.

gcc line (stderr, every farm run that reaches its verdict): `pc_farm_build: gcc farm X.Y (NODE), here A.B` (the job's and this host's
`gcc -dumpfullversion` major.minor, `?` when unknown; read in the same ssh hop as the status file), plus a WARNING naming both when the
majors differ (never a failure: the fetched programs may behave unlike a local build, as ftcov1g's 14 fixtures did under 13.3 vs 15.2).

Output (stdout): one line `pc-farm-build: PASS (<rev12>: job ID on NODE, -c C[ after a fallback from -c 16 (job ID0 cancelled)], N programs, build W s wall, peak M MB, fetched F MB)` or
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
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import functest_farm as ff                       # noqa: E402  (the farm plumbing: Remote, Signals, keys, the local window)

KEY_PREFIX = "mml-pcb-"
RUN_PREFIX = "pcb-"
RUN_RE = re.compile(r"^pcb-[0-9a-f]{12}-[0-9a-f]{16}$")
AUX_RE = re.compile(r"^\.pcb-[0-9a-f]{12}-[0-9a-f]{16}\.(lock|stage)$")    # a run's creation lock and staging folder, beside its folder
STALE_MIN = 360                                  # allow for the default 4 h wait and staging; check farm activity before deleting
CLEANUP_TIMEOUT = 900                            # a loaded farm's removal took over 7 minutes (2026-11-18)
RELEASE_INPUTS = ("MML.chd", "MML.cue", "MML.bin", "ROCK_NEO.EXE")
PIPS = ("ninja_syntax==1.7.2", "pyelftools==0.33", "PyYAML==6.0.3")    # requirements.txt's pins (checked by tests)
WORK = "build/pc-farm"                           # the pack and the fetched programs, inside the tree's gitignored build/
FORCE_FAIL_FILE = "src/pc/selftest/selftest.c"
LOG_TAIL = 60
FAILED_BLOCK_MAX = 40                            # the first ninja `FAILED:` block's lines printed whole; past this only its error lines (m7-ftslow2)
FAILED_END_RE = re.compile(r"^(?:\[\d+/\d+\] |ninja: build stopped|FAILED: |== )")    # what ends a FAILED: block: the next step, ninja's stop, job.sh
ERROR_RE = re.compile(r"\berror\b|\bError\b|undefined reference|fatal", re.I)
GCC_SEP = "--pcb-gcc--"                          # judge()'s one read: the status line, this, the job's gcc -dumpfullversion
# the disc checks' programs outside build/pc's default target `pc` (configure_pc.py builds them only on demand); the farm builds them
# too, so tools/ci_local.sh can run tools/pc/{cd,xa,data}_check.py --no-build on the fetched programs (pc_libgtetest is in `pc`)
JOB_OUTPUTS = ("tree", "status", "status.tmp", "build.log", "gcc", "time.pc", "time.san", "out.tar.zst", "out.sha256")   # what job.sh writes
SLOW_PIN = "big-box"                # a time-limit, `lost` or slow-node build-failure resubmit goes here (the fastest lab machine, 16 cores: a 16-cpu build fits nowhere else as well; m7-ftslow1)
LOST_TRIES = 2                      # a resubmit (time limit or `lost`) happens once per run: attempt 2 is the last (the core fallback's attempt not counted: 3 then)
FALLBACK_WAIT = 300.0               # m7-farmfit1: a first job still queued this long falls back to FALLBACK_CPUS (a 16-core build takes 230-300 s on big-box,
                                    # 580-650 s on dl360/aramis-farm: once it waited a build's length, 8 cores now beat 16 later)
FALLBACK_CPUS = 8                   # the fallback's -c and ninja -j (white-box has 8 cores; a 16-core machine with 8 free takes it too)
FALLBACK_POLL = 30.0                # seconds between two `farm status` looks before the fallback
CANCEL_SECS = 100.0                 # what one `farm cancel --wait --timeout 60` call may take (its ssh timeout)
FALLBACK_RUN_MIN = 650.0            # the least the replacement build needs (an 8-core build is no faster than the slowest 16-core one measured, 650 s)
FALLBACK_COST = CANCEL_SECS + FALLBACK_RUN_MIN   # m7-farmfit1fix: no fallback when --deadline leaves less than this
JOBS_FILE = "job.all"               # in the run folder: every job id this run submitted, one per line (the fallback's cancelled one too)
JOB_FILE = "job"                    # in the run folder: the farm job id, written after the submit (expire_stale() asks the farm about it)
RETRY_FILE = "job.retry"            # in the run folder: a resubmit is pending (its key); written, and JOB_FILE removed, before the retry's
                                    # submit, removed only once its job id is in JOB_FILE (m7-ftslow1fix: the sweep never trusts the old id)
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


def failed_block(log):
    """The first ninja `FAILED:` block of a build log (the failing target, its command and its compiler output, up to the next step, ninja's
    stop line or job.sh's `== FAILED`): at most FAILED_BLOCK_MAX lines, then only the error lines past them (20 at most); [] when there is none.
    m7-ftslow2: j1365's log tail held only libchdr's sub-build, not the command that failed."""
    lines = log.splitlines()
    for i, line in enumerate(lines):
        if line.startswith("FAILED: "):
            j = i + 1
            while j < len(lines) and not FAILED_END_RE.match(lines[j]):
                j += 1
            block = lines[i:j]
            shown = block[:FAILED_BLOCK_MAX]
            extra = [x for x in block[FAILED_BLOCK_MAX:] if ERROR_RE.search(x)][:20]
            if len(block) > FAILED_BLOCK_MAX:
                shown.append(f"... ({len(block) - FAILED_BLOCK_MAX} more lines of the block; {len(extra)} error line(s) among them follow)")
            return shown + extra
    return []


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


class Build:
    def __init__(self, a, rem, root):
        self.a, self.rem, self.root = a, rem, Path(root)
        self.runs = a.runs_dir
        self.token = secrets.token_hex(8)
        self.nonce = secrets.token_hex(16)              # OWNER's content: this invocation's own, independent of the folder name's token
        self.tag = ff.servbot_tag() if a.tag is None else a.tag
        self.prefix = ff.run_prefix(KEY_PREFIX, self.token, self.tag)
        self.attempt = 1
        self.key = ff.tagged_key(self.prefix, 1, self.tag)
        self.pin = None                                 # --node of a time-limit resubmit (SLOW_PIN), None for the first attempt
        self.rev = self.git_rev()
        self.name = f"{RUN_PREFIX}{self.rev[:12]}-{self.token}"
        self.dir = f"{self.runs}/{self.name}"
        self.lock = f"{self.runs}/.{self.name}.lock"     # the creation's flock, and its record: line 1 = nonce (or `closed`), then `made`
        self.staging = f"{self.runs}/.{self.name}.stage"   # made, given OWNER, then renamed to self.dir in one step
        self.creating = self.created = self.submitting = False
        self.job = None
        self.cpus, self.time = a.cpus, a.time           # the job's -c / ninja -j and -t: FALLBACK_CPUS and a scaled -t after the core fallback
        self.fell_back = None                           # the cancelled first job's id after the core fallback
        self.restarted = None                           # m7-farmfit1fix: a first job that started before its fallback cancel took effect
        self.first_submit_at = None                     # time.monotonic() of the first submit: the --local-in-window clock starts there
        self.started = False                            # any confirmed start rules out a local move for the rest of the run
        self.jobs = []                                  # every job id this run submitted (JOBS_FILE)
        cache = Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache")
        endpoint = hashlib.sha256(f"{a.remote}\n{self.runs}".encode()).hexdigest()
        self.pending = cache / "mml-pc-farm-cleanup" / endpoint

    def git_rev(self):
        r = subprocess.run(["git", "rev-parse", "HEAD"], cwd=self.root, capture_output=True, text=True)
        rev = r.stdout.strip()
        return rev if re.fullmatch(r"[0-9a-f]{40}", rev) else "0" * 40

    # --- the remote side -----------------------------------------------------------------------------------------------------

    def check_reachable(self):
        """functest_farm's probe_farm: retried, and only a confirmed outage inside the window with --local-in-window builds here."""
        ff.probe_farm(self.rem, say, bool(os.environ.get("PC_FARM_BUILD_FAST")), self.a.local_in_window)

    def prepare(self):
        self.check_reachable()
        self.retry_deletions()
        self.expire_stale()

    def retry_deletions(self):
        """Retry directories whose jobs already stopped. Expire each receipt after confirming the paths are gone."""
        try:
            entries = sorted(self.pending.iterdir())
        except FileNotFoundError:
            return
        except OSError as e:
            say(f"warning: cannot read pending deletions: {e}")
            return
        for entry in entries:
            if not RUN_RE.fullmatch(entry.name):
                continue
            try:
                nonce = entry.read_text().strip()
                if not re.fullmatch(r"[0-9a-f]{32}", nonce):
                    raise ValueError("invalid owner nonce")
                problems = self.remove_run(entry.name, nonce)
                if problems:
                    say(f"warning: pending deletion {entry.name}: " + "; ".join(problems))
                    continue
                entry.unlink(missing_ok=True)
                say(f"confirmed pending deletion of {entry.name}")
            except FileNotFoundError:
                continue  # another client completed this receipt
            except (OSError, ValueError) as e:
                say(f"warning: pending deletion {entry.name}: {e}")

    def record_deletion(self):
        self.pending.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(mode="w", dir=self.pending, delete=False) as receipt:
            temp = Path(receipt.name)
            try:
                receipt.write(self.nonce + "\n")
                receipt.flush()
                temp.replace(self.pending / self.name)
            finally:
                temp.unlink(missing_ok=True)

    def expire_stale(self):
        """Delete old .pcb- creation locks and staging folders (no job ever runs in them), and old pcb- folders
        that no farm job uses (a run killed with SIGKILL leaves one). Which run folders are in use is ff.FarmView's verdict over the
        whole `farm ls -a` list plus `farm status` of each folder's recorded job id (its `job` file): a folder whose job may have fallen
        past the list's cap is kept and said ("cannot tell"), never swept; a farm error keeps them all. A folder with RETRY_FILE (a
        resubmit whose job id was never recorded) is judged by the list alone: no recorded id proves it free."""
        rc, out, err = self.rem.text(f"cd {ff.q(self.runs)} 2>/dev/null || exit 0; for d in {RUN_PREFIX}* .{RUN_PREFIX}*; do [ -e \"$d\" ] && "
                                     f"[ ! -L \"$d\" ] && [ -n \"$(find \"$d\" -maxdepth 0 -mmin +{STALE_MIN})\" ] || continue; "
                                     f"case \"$d\" in .pcb-*.lock|.pcb-*.stage) "
                                     f"n=\"${{d#.}}\"; [ ! -e \"${{n%.*}}\" ] || continue;; esac; "
                                     f"o=$(stat -c %Y -- \"$d/{OWNER}\" 2>/dev/null); j=$(head -c 64 -- \"$d/{JOB_FILE}\" 2>/dev/null | tr -cd 0-9a-z); "
                                     f"s=$(head -n1 -- \"$d/status\" 2>/dev/null | cut -d' ' -f1 | tr -cd a-z); "
                                     f"r=-; [ ! -e \"$d/{RETRY_FILE}\" ] || r=retry; "
                                     f"echo \"$d ${{o:--}} ${{j:--}} ${{s:--}} $r\"; done; true", timeout=60)
        found = [f for f in (l.split() for l in (out.splitlines() if rc == 0 else [])) if len(f) == 5]
        for n in (f[0] for f in found if AUX_RE.match(f[0])):
            self.sweep(f"{self.runs}/{n}", "stale creation leftover")
        runs = [f for f in found if RUN_RE.match(f[0])]
        if not runs:
            return
        try:
            view = self.rem.view(self.runs, [j for _, _, j, _, r in runs if j != "-" and r == "-"])
        except ff.FarmError as e:
            say(f"cannot read the farm's jobs ({e}): {len(runs)} stale run folder(s) kept")
            return
        for n, owner, job, word, retry in runs:
            d = f"{self.runs}/{n}"
            # its job id is its only job unless a resubmit is pending (RETRY_FILE): then the retry's id is unknown and only the list can tell
            pending = retry != "-"
            known = view.byid.get(job, view.found.get(job))
            ids = [] if job == "-" or pending else [job]
            # A foreign record can protect a folder in use, but cannot prove that our job ended.
            if known is not None:
                key = str(known.get("key") or "")
                tag = key.partition("@")[2]
                if tag and (not ff.TAG_RE.fullmatch(tag) or ff.tag_room(KEY_PREFIX, tag) < 4):
                    tag = ""
                prefix = ff.run_prefix(KEY_PREFIX, n.rsplit("-", 1)[1], tag)
                if known.get("cwd") != d or not key.startswith(prefix):
                    if known.get("cwd") == d and ff.job_active(known):
                        continue
                    ids = []
            v = view.verdict(d, created=float(owner) if owner.isdigit() else None, ids=ids,
                             ended=word in ("ok", "fail"), ids_complete=not pending)
            if v == "free":
                problems = self.remove_run(n)
                if problems:
                    say(f"cannot delete a stale run folder {d}: " + "; ".join(problems))
                else:
                    say(f"deleted a stale run folder {d}")
            elif v == "unknown":
                say(f"stale run folder {d} kept: cannot tell whether a farm job still uses it (its job is past the `farm ls` cap)")

    def sweep(self, path, what):
        """expire_stale()'s removal: "deleted" only when rm succeeded and the path is gone, else the failure is said (the sweep is best
        effort: a later run tries again)."""
        rc, out, err = self.rem.text(f"rm -rf -- {ff.q(path)} && test ! -e {ff.q(path)} && test ! -L {ff.q(path)}", timeout=300)
        if rc == 0:
            say(f"deleted a {what} {path}")
        else:
            say(f"cannot delete a {what} {path} (exit {rc}: {err.strip()[:120]}): kept, a later run tries again")

    def stage(self, pack, jobsh):
        # the intent first: a lost or cancelled reply may still have made the folder, so cleanup() reconciles it. Ownership exists before the
        # folder is visible: under the run's lock the command records the nonce, makes the staging folder (records `made`), writes OWNER =
        # the nonce into it and renames it to the run folder in one step (mv -T: rename(2)). A lock that is not empty (reconcile()'s `closed`,
        # or a name collision) or a stage or folder of that name already there refuses the creation before anything is made.
        self.creating = True
        lk, sg, d = (ff.q(os.path.basename(x)) for x in (self.lock, self.staging, self.dir))
        rc, out, err = self.rem.text(f"mkdir -p -- {ff.q(self.runs)} && cd -- {ff.q(self.runs)} && exec 9>>{lk} && flock -w 30 9"
                                     f" && [ ! -s {lk} ] && [ ! -e {sg} ] && [ ! -e {d} ] && echo {self.nonce} >&9 && mkdir -- {sg} && echo made >&9"
                                     f" && printf '%s\\n' {self.nonce} > {sg}/{OWNER} && mv -T -- {sg} {d} && cd -- {d}"
                                     f" && [ \"$(cat -- {OWNER})\" = {self.nonce} ] && pwd -P", timeout=60)
        if rc != 0 or out.strip() != self.dir:
            raise ff.FarmError(f"cannot create the run folder {self.dir} (exit {rc}): {(err or out).strip()[:200]}")
        self.created = True
        lease = json.dumps({"host": os.uname().nodename, "pid": os.getpid(), "time": int(time.time()), "task": self.tag, "rev": self.rev})
        for name, src, data in ((".lease", None, lease), ("job.sh", jobsh, None), ("src.tar.zst", pack, None)):
            if data is not None:
                cmd = f"cd -- {ff.q(self.dir)} && printf '%s\\n' {ff.q(data)} > {name}"
            else:
                cmd = f"cd -- {ff.q(self.dir)} && cat > {name}.part && mv -f {name}.part {name}"
            rc, out, err = self.rem.text(cmd, stdin_path=src, timeout=900)
            if rc != 0:
                raise ff.FarmError(f"cannot upload {name} (exit {rc}): {(err or out).strip()[:200]}")

    def submit(self, post=None):
        force = "1" if os.environ.get("PC_FARM_BUILD_FORCE_FAIL") == "1" else "0"
        pin = f" --node {ff.q(self.pin)}" if self.pin else ""
        post_arg = f" --post {ff.q(post)}" if post else ""
        cmd = (f"run -d --key {ff.q(self.key)} -c {self.cpus} -m {self.a.mem} -t {self.time} --where nfs{pin}{post_arg} --no-venv -n mml-pcb"
               f" bash job.sh {ff.q(self.a.repo_root)} {force} {self.cpus}")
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
        """The job id into the run folder's JOB_FILE, so a later run's expire_stale() can ask the farm about this folder by id (a folder
        without one is kept while the farm cannot tell), and appends it to JOBS_FILE. Best effort: a failure is said, never fatal."""
        if self.job not in self.jobs:
            self.jobs.append(self.job)
        rc, out, err = self.rem.text(f"cd -- {ff.q(self.dir)} && printf '%s\\n' {ff.q(self.job)} > {JOB_FILE}.part && mv -f -- {JOB_FILE}.part {JOB_FILE}"
                                     f" && printf '%s\\n' {' '.join(ff.q(j) for j in self.jobs)} > {JOBS_FILE}.part && mv -f -- {JOBS_FILE}.part {JOBS_FILE}"
                                     f" && rm -f -- {RETRY_FILE} && [ ! -e {RETRY_FILE} ]", timeout=60)
        if rc != 0:
            say(f"cannot record the job id in {self.dir}/{JOB_FILE} (exit {rc}: {(err or out).strip()[:120]}): a later sweep may keep the folder")

    def status(self):
        rc, out, err = self.rem.farm(self.dir, f"status --json {ff.q(self.job)}", timeout=60)
        if rc != 0:
            raise ff.FarmError(f"`farm status --json {self.job}` failed (exit {rc}): {(err or out).strip()[:200]}")
        try:
            rec = json.loads(out)
        except ValueError as e:
            raise ff.FarmError(f"`farm status --json` gave unparsable output: {e}") from e
        rec = rec[0] if isinstance(rec, list) and rec else rec
        self.started |= ff.job_started(rec)
        return rec

    def mark_resubmit(self, why):
        """resubmit_slow() and resubmit_lost(): write RETRY_FILE (the next attempt's key) and remove JOB_FILE in one command, then delete the
        job's outputs (the upload stays); a failure ends the run (FarmError), no resubmit. -> the next attempt's key."""
        names = " ".join(JOB_OUTPUTS)
        key = ff.tagged_key(self.prefix, self.attempt + 1, self.tag)
        rc, out, err = self.rem.text(f"cd -- {ff.q(self.dir)} && printf '%s\\n' {ff.q(key)} > {RETRY_FILE} && rm -f -- {JOB_FILE}"
                                     f" && [ -s {RETRY_FILE} ] && [ ! -e {JOB_FILE} ]"
                                     f" && rm -rf -- {names} && for f in {names}; do [ ! -e \"$f\" ] || exit 1; done", timeout=300)
        if rc != 0:
            raise ff.FarmError(f"{why}; cannot mark the resubmit or clear its outputs (exit {rc}: {(err or out).strip()[:120]})")
        return key

    def resubmit_slow(self):
        """After the wait: a job the farm ended by its time limit (a slow or crowded machine, not the build: newfarm since 2026-11-16) gets one
        more attempt pinned to SLOW_PIN. Its outputs in the run folder are deleted first (the upload stays) and the key moves to the next
        attempt. Before that submit can reach the farm, RETRY_FILE is written and the first job's id (JOB_FILE) removed in the same command
        (a failure ends the run, no resubmit): a lost submit reply or a failed record_job() must never leave the ended first job as the
        folder's only id, which a later sweep would call free while the retry still runs (m7-ftslow1 review). -> True when it resubmits;
        a second time limit (or any other end) returns False and judge() fails the run."""
        rec = self.status()
        if rec.get("state") != "failed" or "time limit" not in str(rec.get("reason") or ""):
            return False
        why = f"job {self.job} hit the farm's time limit ({self.time}) on {rec.get('node') or '?'} (reason {rec.get('reason')!r})"
        if self.pin or self.retries() >= LOST_TRIES:
            say(f"{why}: on attempt {self.attempt}{' (pinned to ' + self.pin + ')' if self.pin else ''}, no more resubmits")
            return False
        key = self.mark_resubmit(why)
        self.attempt += 1
        self.key = key
        self.pin = SLOW_PIN
        say(f"{why}: resubmitting once with --node {self.pin} (attempt {self.attempt}, key {self.key})")
        return True

    def retries(self):
        """The attempt number for the one-resubmit budget of 5b-5d: the core fallback's attempt, and the resubmit of a job its cancel caught
        after the start, are not retries."""
        return self.attempt - (1 if self.fell_back else 0) - (1 if self.restarted else 0)

    def fallback(self, deadline_at):
        """5a, the core fallback (m7-farmfit1): only for the first job and more than FALLBACK_CPUS cores. Looks at the job (`farm status`) every
        FALLBACK_POLL s until --fallback-wait has passed since the submit; a job that left `queued` by then is never touched (-> False). Still
        queued: `farm cancel --wait` (exit != 0, or a record still active afterwards: FarmError, no resubmit), and when the farm says `cancelled`
        the job goes once more at FALLBACK_CPUS cores, -t scaled, the next attempt's key (mark_resubmit) -> True; a job that ended otherwise
        before its cancel is judged as it is (-> False). A `cancelled` record with a `started` time (the job began between the last look and
        the cancel, m7-farmfit1fix) is a lost attempt: resubmitted once at the same -c and -t, not the fallback -> True. Less than FALLBACK_COST
        before the deadline: no fallback (-> False; wait() reports the deadline); less than FALLBACK_RUN_MIN after the cancel: FarmError."""
        if self.fell_back or self.attempt != 1 or self.pin or self.cpus <= FALLBACK_CPUS:
            return False
        fast = bool(os.environ.get("PC_FARM_BUILD_FAST"))
        until = time.monotonic() + self.a.fallback_wait
        while True:
            if self.status().get("state") != "queued":
                return False
            now = time.monotonic()
            if deadline_at - now <= FALLBACK_COST:
                say(f"core fallback: none (--deadline leaves {max(0.0, deadline_at - now):.0f} s, less than a cancel and an 8-core build, {FALLBACK_COST:g} s)")
                return False
            if now >= until:
                break
            time.sleep(0 if fast else max(0.0, min(FALLBACK_POLL, until - now, deadline_at - FALLBACK_COST - now)))
            if self.rem.cancellable and self.rem.sig.num:
                raise ff.Cancelled()
        first = self.job
        rc, out, err = self.rem.farm(self.dir, f"cancel --wait --timeout 60 {ff.q(first)}", timeout=100)
        if rc != 0:
            say(f"core fallback: the cancel of job {first} was not confirmed (exit {rc}); no resubmit")
            raise ff.FarmError(f"core fallback: the cancel of job {first} (queued {self.a.fallback_wait:g} s at -c {self.cpus}) was not confirmed "
                               f"(exit {rc}: {(err or out).strip()[:120]}); no resubmit")
        rec = self.status()
        if ff.job_active(rec):
            raise ff.FarmError(f"core fallback: job {first} is still {rec.get('state')} after its cancel; no resubmit")
        if rec.get("state") != "cancelled":
            say(f"core fallback: job {first} ended {rec.get('state')} before its cancel: judged as it is")
            return False
        left = deadline_at - time.monotonic()
        if left < FALLBACK_RUN_MIN:
            raise ff.FarmError(f"deadline: the cancel of job {first} left {max(0.0, left):.0f} s, less than a build ({FALLBACK_RUN_MIN:g} s): no resubmit")
        if rec.get("started"):
            why = (f"job {first} started on {rec.get('node') or '?'} before its cancel took effect (cancelled after the start): a lost attempt, "
                   f"not the fallback")
            key = self.mark_resubmit(why)
            self.attempt += 1
            self.key = key
            self.restarted = first
            say(f"{why}; resubmitting once on the original rule at -c {self.cpus} -j {self.cpus}, -t {self.time} (attempt {self.attempt}, key {self.key})")
            return True
        why = f"job {first} still queued at -c {self.cpus} after {self.a.fallback_wait:g} s (cancelled)"
        key = self.mark_resubmit(why)
        self.attempt += 1
        self.key = key
        self.fell_back = first
        old = self.cpus
        self.cpus = FALLBACK_CPUS
        self.time = scale_time(self.a.time, old, FALLBACK_CPUS)
        say(f"{why}: resubmitting once at -c {self.cpus} -j {self.cpus}, -t {self.time} (attempt {self.attempt}, key {self.key})")
        return True

    def wait_started(self, deadline_at):
        """--local-in-window: functest_farm's wait_queued on this job (PC_FARM_BUILD_TEST_FORCE_FULL / _TEST_CLOCK, TEST ONLY). Past the deadline
        wait() reports it. Its clock starts at the first submit (m7-farmfit1fix: the core fallback does not restart it)."""
        if self.started:
            return
        ff.wait_queued(lambda: self.status().get("state") == "queued" and not self.started, self.a.farm_wait, deadline_at, say, "the job was", "PC_FARM_BUILD",
                       bool(os.environ.get("PC_FARM_BUILD_FAST")), self.first_submit_at)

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

    def resubmit_lost(self):
        """After the wait: a job the farm reports `lost` (infrastructure, not the build: the farm guide says resubmit unchanged) gets one
        more attempt. Its outputs in the run folder are deleted first (job.sh starts with `mkdir tree`; the upload stays) and the key moves
        to the next attempt (`...-a2[@TASK]`: a new key, since the lost job keeps the first). -> True when it resubmits; a second loss
        returns False and judge() fails the run."""
        rec = self.status()
        if rec.get("state") != "lost":
            return False
        why = f"job {self.job} lost on {rec.get('node') or '?'} (exit {rec.get('exit')}, reason {rec.get('reason')!r})"
        if self.retries() >= LOST_TRIES:
            say(f"{why}: lost again on attempt {self.attempt}, no more resubmits")
            return False
        key = self.mark_resubmit(why)
        self.attempt += 1
        self.key = key
        self.pin = SLOW_PIN                             # m7-ftslow2: a loss is a node's (j1361: newfarm went offline), so the retry goes off it
        say(f"{why}: resubmitting once with --node {self.pin} (attempt {self.attempt}, key {self.key})")
        return True

    def resubmit_unstable(self):
        """After the wait: a build that FAILED on a node of the slow/unstable set (functest_farm.SLOW_NODES: newfarm, whose gcc 13.3 build/pc-san
        failed in j1365 with no command in the log's tail, m7-ftslow2) gets one more attempt pinned to SLOW_PIN, after its first FAILED: block
        and log tail are printed (the resubmit deletes the log). The same budget as resubmit_slow/_lost: attempt 2 is the last, and a second
        failure (on SLOW_PIN) is real: judge() fails the run. -> True when it resubmits."""
        rec = self.status()
        node = rec.get("node")
        if rec.get("state") not in ("done", "failed") or node not in ff.SLOW_NODES or "time limit" in str(rec.get("reason") or ""):
            return False
        st = self.read("status").split()
        if rec.get("state") == "done" and rec.get("exit") in (0, None) and st and st[0] == "ok":
            return False
        what = " ".join(st[1:]) if st and st[0] == "fail" else f"job {rec.get('state')}, exit {rec.get('exit')}"
        why = f"job {self.job} failed on {node} ({what}), a node of the slow/unstable set {', '.join(ff.SLOW_NODES)}"
        if self.pin or self.retries() >= LOST_TRIES:
            say(f"{why}: on attempt {self.attempt}, no more resubmits")
            return False
        self.show_failure(rec)
        key = self.mark_resubmit(why)
        self.attempt += 1
        self.key = key
        self.pin = SLOW_PIN
        say(f"{why}: resubmitting once with --node {self.pin} (attempt {self.attempt}, key {self.key}); a second failure is real")
        return True

    def read(self, name, timeout=60):
        rc, out, err = self.rem.text(f"cat -- {ff.q(self.dir + '/' + name)}", timeout=timeout)
        return out if rc == 0 else ""

    def judge(self):
        """-> (status fields, record) of a job that ended OK; BuildFailed with the build log's tail otherwise."""
        rec = self.status()
        rc, out, err = self.rem.text(f"cd -- {ff.q(self.dir)} && {{ head -n1 -- status; echo; echo {GCC_SEP}; head -n1 -- gcc; }} 2>/dev/null; true",
                                     timeout=60)
        status, _, gcc = (out if rc == 0 else "").partition(GCC_SEP)
        st = status.split()
        gcc_line(gcc.strip(), rec.get("node"))
        if rec.get("state") != "done" or ff.job_active(rec) or rec.get("exit") not in (0, None) or not st or st[0] != "ok":
            self.show_failure(rec)
            why = " ".join(st[1:]) if st and st[0] == "fail" else f"job {rec.get('state')}, exit {rec.get('exit')}"
            raise BuildFailed(f"{self.rev[:12]}: job {self.job} on {rec.get('node') or '?'}: {why}")
        return st, rec

    def show_failure(self, rec):
        """stderr: the job's first FAILED: block (failed_block) and the last LOG_TAIL lines of its build.log."""
        log = self.read("build.log", timeout=120)
        block = failed_block(log)
        head = (f"first FAILED: block of build.log:\n" + "\n".join(block) + "\n---\n") if block else "no FAILED: block in build.log\n---\n"
        tail = "\n".join(log.splitlines()[-LOG_TAIL:])
        print(f"--- farm job {self.job} ({rec.get('node') or '?'}): state {rec.get('state')}, exit {rec.get('exit')}, reason {rec.get('reason')!r}; "
              f"{head}last {LOG_TAIL} lines of build.log:\n{tail}\n---", file=sys.stderr, flush=True)

    def fetch(self, zstd):
        """out.tar.zst -> build/pc-farm/, its sha256 checked, unpacked into the tree (build/pc/pc_*, build/pc-san/pc_*, both syms.ld)."""
        work = self.root / WORK
        dest = work / "out.tar.zst"
        want = self.read("out.sha256").split()
        rc, blob, err = self.rem.run(f"cat -- {ff.q(self.dir + '/out.tar.zst')}", timeout=900)
        if rc != 0 or not want:
            raise ff.FarmError(f"cannot fetch the programs (exit {rc}): {err.strip()[:200]}")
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

    def cleanup(self, verified=False):
        """Stop unfinished jobs, remove this run's folder and lock, or reconcile a lost creation reply."""
        self.rem.cancellable = False
        problems = []
        try:
            # A verified result requires a terminal job. Earlier attempts ended before their replacements were submitted.
            if self.submitting and not verified:
                try:
                    records = lambda: self.rem.records(self.dir, self.prefix, ids=self.jobs)
                    for r in filter(ff.job_active, records()):
                        rc, out, err = self.rem.farm(self.dir, f"cancel --wait --timeout 60 {ff.q(r['id'])}", timeout=100)
                        if rc != 0:
                            problems.append(f"job not confirmed cancelled: {r['id']} (exit {rc})")
                    left = list(filter(ff.job_active, records()))
                    if left:
                        problems.append("jobs still active: " + " ".join(r["id"] for r in left))
                except ff.FarmError as e:
                    problems.append(f"cannot list or cancel this run's job: {e}")
            if self.created:
                if problems:
                    problems.append(f"run folder kept: {self.dir}")
                else:
                    problems += self.remove_run(self.name, self.nonce)
                    if problems:
                        try:
                            self.record_deletion()
                        except OSError as e:
                            problems.append(f"could not record pending deletion: {e}")
            elif self.creating:
                problems += self.reconcile()
        finally:
            self.rem.cancellable = True
        return problems

    def finish(self, verified):
        problems = self.cleanup(verified)
        if problems:
            message = "cleanup: " + "; ".join(problems)
            if not verified:
                for problem in problems:
                    say(problem)
                raise ff.FarmError(message)
            say("warning: " + message)

    def remove_run(self, name, nonce=None):
        """Unlink release inputs first so a slow recursive delete does not retain the disc."""
        path, lock = f"{self.runs}/{name}", f"{self.runs}/.{name}.lock"
        d, lk = ff.q(path), ff.q(lock)
        inputs = " ".join(ff.q(f"{path}/{file}") for file in RELEASE_INPUTS)
        gone = "{ [ ! -e %s ] && [ ! -L %s ]; }"
        script = f"[ ! -L {d} ] && [ ! -L {lk} ] || exit 3\n"
        if nonce:
            script += (f"if [ -e {d}/{OWNER} ]; then [ \"$(cat -- {d}/{OWNER})\" = {nonce} ] || exit 3; fi\n"
                       f"if [ -e {lk} ] || {{ [ -e {d} ] && [ ! -e {d}/{OWNER} ]; }}; then "
                       f"[ \"$(head -n 1 -- {lk} 2>/dev/null)\" = {nonce} ] || exit 3; fi\n")
        script += (f"rm -f -- {inputs}\n"
                   f"if rm -rf -- {d} && {gone % (d, d)}; then r=removed; else r=stuck; fi\n"
                   f"l=kept; if [ \"$r\" = removed ]; then "
                   f"if rm -f -- {lk} && {gone % (lk, lk)}; then l=removed; else l=stuck; fi; fi\n"
                   f"echo \"dir=$r lock=$l\"\n")
        try:
            rc, out, err = self.rem.text(script, timeout=CLEANUP_TIMEOUT)
        except OSError as e:
            return [f"cannot remove run folder {path}: {e}"]
        m = re.fullmatch(r"dir=(removed|stuck) lock=(removed|stuck|kept)", out.strip())
        if rc != 0 or not m:
            return [f"run folder {path} and its lock not confirmed removed (exit {rc}: {(err or out).strip()[:120]})"]
        if m.group(1) == "stuck":
            return [f"run folder {path} still exists after rm -rf"]
        if m.group(2) == "stuck":
            return [f"lock {lock} still exists after rm -f"]
        return []

    LOCK_WAIT = 120                     # reconcile(): how long a still-running creation command may hold the lock (tests lower it)

    def reconcile(self):
        """The creation's reply was lost or cancelled (its command may still run there): settle it, then reconcile every path it may have
        made. Under the run's lock (waiting LOCK_WAIT s for a creation still running) it reads the record: a lock without the nonce gets
        `closed`, so a creation that starts later refuses; the staging folder is deleted when the record says this run made it (`made`), is
        an unresolved ownership when the record has the nonce but not `made` (cut off between the mkdir and recording it), and is foreign
        otherwise; the run folder is deleted only when its OWNER holds this run's nonce. Removed and foreign paths are said; a creation that
        still holds the lock, an unresolved ownership or a path that would not go is a cleanup problem (kept; expire_stale() of a later run
        deletes the leftovers after STALE_MIN minutes). The lock goes once the nonce's creation is settled and nothing is left; a lock whose
        rm fails or that is still there afterwards is a cleanup problem too. -> problems."""
        lk, sg, d = (ff.q(os.path.basename(x)) for x in (self.lock, self.staging, self.dir))
        n = self.nonce
        script = (f"mkdir -p -- {ff.q(self.runs)} && cd -- {ff.q(self.runs)} || exit 3\n"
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
        rc, out, err = self.rem.text(script, timeout=self.LOCK_WAIT + 300)
        what = out.strip()
        if rc == 0 and what == "busy":
            return [f"run folder {self.dir}: ownership unresolved: its creation command still held {self.lock} after {self.LOCK_WAIT} s "
                    f"(whatever it makes is kept; expire_stale() deletes it after {STALE_MIN} min)"]
        m = re.fullmatch(r"stage=(absent|removed|stuck|unresolved|foreign) dir=(absent|removed|stuck|foreign) lock=(kept|removed|stuck)", what)
        if rc != 0 or not m:
            return [f"run folder {self.dir} not reconciled after a lost mkdir reply (exit {rc}: {(err or what).strip()[:120]})"]
        st, dr, lock = m.groups()
        problems = []
        if st == "removed":
            say(f"the mkdir reply was lost, but the staging folder was made: deleted {self.staging}")
        elif st == "foreign":
            say(f"staging folder {self.staging} kept: this run's lock does not record making it (not made by this run)")
        elif st == "unresolved":
            problems.append(f"staging folder {self.staging} kept: ownership unresolved (the creation was cut off between its mkdir and "
                            f"recording it; expire_stale() deletes it after {STALE_MIN} min)")
        elif st == "stuck":
            problems.append(f"staging folder {self.staging} still exists after rm -rf")
        if dr == "removed":
            say(f"the mkdir reply was lost, but the run folder was made: deleted {self.dir}")
        elif dr == "foreign":
            say(f"run folder {self.dir} kept: it does not hold this run's {OWNER} (not made by this run)")
        elif dr == "stuck":
            problems.append(f"run folder {self.dir} still exists after rm -rf")
        if lock == "stuck":
            problems.append(f"lock {self.lock} still exists after rm -f")
        return problems

    def run(self, zstd):
        deadline_at = time.monotonic() + self.a.deadline
        work = self.root / WORK
        work.mkdir(parents=True, exist_ok=True)
        verified = False
        try:
            self.prepare()
            pack, jobsh = work / "src.tar.zst", work / "job.sh"
            nfiles, nbytes = make_pack(self.root, pack, zstd)
            jobsh.write_text(job_script())
            say(f"{self.rev[:12]}: packed {nfiles} files ({nbytes / 1e6:.1f} MB); uploading to {self.dir}")
            self.stage(pack, jobsh)
            pack.unlink()
            while True:
                left = deadline_at - time.monotonic()
                if self.attempt > 1 and left < FALLBACK_RUN_MIN:
                    raise ff.FarmError(f"deadline: before replacement submit, {max(0.0, left):.0f} s left, less than a build "
                                       f"({FALLBACK_RUN_MIN:g} s): no resubmit")
                jid = self.submit()
                if self.first_submit_at is None:
                    self.first_submit_at = time.monotonic()
                say(f"job {jid} submitted (key {self.key}, -c {self.cpus} -m {self.a.mem} -t {self.time}"
                    f"{', --node ' + self.pin if self.pin else ''}); waiting")
                if self.fallback(deadline_at):
                    continue
                if self.a.local_in_window:
                    self.wait_started(deadline_at)
                self.wait(deadline_at)
                if not (self.resubmit_slow() or self.resubmit_lost() or self.resubmit_unstable()):
                    break
            st, rec = self.judge()
            fetched = self.fetch(zstd)
            verified = True
            nprog, wall, peak = st[1], st[2], int(st[3]) // (1 << 20)
            say(f"build/pc {st[4]}, build/pc-san {st[5]} (wall,user,sys s on the farm)")
            cores = f"-c {self.cpus}" + (f" after a fallback from -c {self.a.cpus} (job {self.fell_back} cancelled)" if self.fell_back else "")
            if self.restarted:
                cores += f" (job {self.restarted} cancelled after its start: resubmitted on the original rule)"
            return f"PASS ({self.rev[:12]}: job {self.job} on {rec.get('node') or '?'}, {cores}, {nprog} programs, build {wall} s wall, peak {peak} MB, fetched {fetched / 1e6:.1f} MB)"
        finally:
            self.finish(verified)


def scale_time(t, cpus, to):
    """-t for `to` cores from -t `t` at `cpus` cores (the build's work is the same: time x cpus/to), in whole minutes when it divides."""
    m = re.fullmatch(r"([1-9][0-9]*)([smh]?)", t)
    secs = int(m.group(1)) * {"": 1, "s": 1, "m": 60, "h": 3600}[m.group(2)]
    out = -(-secs * cpus // to)
    return f"{out // 60}m" if out % 60 == 0 else f"{out}s"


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
    ap.add_argument("--cpus", type=int, default=16, help="-c of the job and ninja's -j (1..16, default 16)")
    ap.add_argument("--mem", default="4G", help="-m of the job (default 4G: measured peak 2.3 GB with -c 16, x1.5)")
    ap.add_argument("--time", default="45m", help="-t of the job (default 45m)")
    ap.add_argument("--fallback-wait", type=float, default=FALLBACK_WAIT, metavar="S", help="seconds a first job of more than "
                    f"{FALLBACK_CPUS} cores may stay queued before it is cancelled and resubmitted once at -c {FALLBACK_CPUS} (default %(default)g)")
    ap.add_argument("--deadline", type=float, default=4 * 3600, help="seconds from the submit until the run gives up (exit 2; default 4 h)")
    ap.add_argument("--local-in-window", action="store_true", help="inside the local window, build here when the farm is unreachable or the job queued for --farm-wait")
    ap.add_argument("--farm-wait", type=float, default=ff.FARM_WAIT, help="with --local-in-window: seconds queued before it builds here, at least the default (%(default)g)")
    ap.add_argument("--tag", default=None, help=argparse.SUPPRESS)       # tests: the Servbot task (default `servbot current`)
    a = ap.parse_args(argv)
    ff.check_farm_wait(ap, a, "PC_FARM_BUILD")
    if a.fallback_wait < 0:
        print("pc_farm_build: error: --fallback-wait must not be negative", file=sys.stderr)
        return 2
    if not 1 <= a.cpus <= 16 or not ff.SIZE_RE.match(a.mem) or not re.fullmatch(r"[1-9][0-9]*[smh]?", a.time) or not os.path.isabs(a.repo_root):
        print("pc_farm_build: error: --cpus 1..16, --mem like 6G, --time like 45m and an absolute --repo-root", file=sys.stderr)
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
