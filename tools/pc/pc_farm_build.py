#!/usr/bin/env python3
"""Build committed PC programs on MJS and fetch hash-verified outputs.

Dirty or unreachable checkouts stop without building. The explicit --local
and --win-check backends, or invocation inside MJS, build in the current
runtime root. Heavy builds must run in an MJS job. --collect recovers a
retained scheduler-backed result after the waiter disappears.
Historical farm helpers remain behind legacy_main for synthetic controls.
"""
import argparse
import hashlib
import json
import math
import os
import re
import secrets
import shlex
import shutil
import subprocess
import tarfile
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import functest_farm as ff                       # noqa: E402  (the farm plumbing: Remote, Signals, keys, the local window)
import build_rev                                # noqa: E402  (the link step's build-revision sidecars: the packed snapshot's provenance)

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
REPO_ROOT=$1 FORCE_FAIL=$2 JOBS=$3 PROV=${4:-none}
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
# MML_BUILD_REV: the packed snapshot's revision (it has no .git): the link step's build_rev.py sidecars record it
export UV_CACHE_DIR=$D/.uv UV_PYTHON_INSTALL_DIR=$D/.uvpy MML_CPP=cpp MML_SDL3_HEADLESS=1 PC_JOBS=$JOBS MML_BUILD_REV=$PROV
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
TMPDIR="$D" timeout 30 build/pc/pc_launcher_demo --test || fail "launcher demo (headless)"
TMPDIR="$D" timeout 30 build/pc-san/pc_launcher_demo --test || fail "launcher demo (sanitized headless)"
grep '^pc-launcher-demo: PASS' "$D/build.log" >&3
progs=$(find build/pc build/pc-san -maxdepth 1 -type f -name 'pc_*' -perm -u+x | sort)
[ -n "$progs" ] || fail "no programs built"
# each tree's syms.ld too: the disc checks (pc-cd, pc-gtelib) read it beside the program; ci_local runs them all with --no-build
for s in build/pc/syms.ld build/pc-san/syms.ld; do [ -f "$s" ] || fail "$s not built"; done
# the link step's build-revision sidecars (pc_functest.rev, tools/pc/build_rev.py) go back with their programs
revs=$(find build/pc build/pc-san -maxdepth 1 -type f -name 'pc_*.rev' | sort)
printf '%s\n' $progs $revs build/pc/syms.ld build/pc-san/syms.ld | tar -cf - -T - | zstd -q -3 -T"$JOBS" > ../out.tar.zst || fail "pack"
(cd .. && sha256sum out.tar.zst > out.sha256) || fail "sha256"
echo "== build/pc $(tail -n1 "$D/time.pc"), build/pc-san $(tail -n1 "$D/time.san") (wall user sys); peak $peak"
st ok "$(printf '%s\n' $progs | wc -l)" "$wall" "$peak" "$(tail -n1 "$D/time.pc" | tr ' ' ,)" "$(tail -n1 "$D/time.san" | tr ' ' ,)"
"""


class NoVerdict(ff.FarmError):
    """No verdict for a reason worth naming on its own (a job queued past --deadline); exit 2 like any FarmError."""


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


# `--win-check` (m7-wincfg1): the same run (pack, run folder, submit, wait, judge, fetch, cleanup) with this job instead: the Windows build
# from the packed tree alone (tools/pc/win/win_check.sh: configure_win.py, its generators and ninja; no Linux PC build) with the farm's
# MinGW-w64 (MINGW, job argument 5), then build/win/*.exe packed. The same status line as JOB_SH (`ok PROGRAMS WALL PEAK T T`).
WIN_MINGW = "/farm/home/chris/tools/mingw-w64"   # tools/pc/win/mingw_install.sh's prefix on the farm (docs/pc-windows.md, "Toolchain")
WIN_JOB_SH = r"""#!/bin/bash
# pc_farm_build.py --win-check's farm job (generated; see tools/pc/pc_farm_build.py): unpack the tree, cross-build build/win, pack the programs.
set -uo pipefail
REPO_ROOT=$1 FORCE_FAIL=$2 JOBS=$3 PROV=${4:-none} MINGW=$5
D=$(pwd -P)
exec 3>&1 >>"$D/build.log" 2>&1
st() { printf '%s\n' "$*" > "$D/status.tmp" && mv -f "$D/status.tmp" "$D/status"; }
fail() { echo "== FAILED: $*"; st "fail $*"; tail -n 40 "$D/build.log" >&3; exit 1; }
st running
gcc -dumpfullversion > "$D/gcc" 2>/dev/null || rm -f "$D/gcc"
echo "== $(hostname) $(date -Is) cpus=$(nproc)"
mkdir tree && cd tree || fail "mkdir tree"
zstd -dc ../src.tar.zst | tar --no-same-owner -xf - || fail "unpack"
export UV_CACHE_DIR=$D/.uv UV_PYTHON_INSTALL_DIR=$D/.uvpy MML_CPP=cpp PC_JOBS=$JOBS MML_BUILD_REV=$PROV MML_MINGW=$MINGW MML_WIN_REPO_ROOT=$REPO_ROOT
uv venv -q --python '>=3.12' .venv || fail "uv venv"
uv pip install -q --python .venv/bin/python @PIPS@ || fail "uv pip install"
export PATH=$PWD/.venv/bin:$PATH
command -v ninja >/dev/null || uv pip install -q --python .venv/bin/python ninja || fail "uv pip install ninja"
echo "== $(.venv/bin/python --version) $("$MINGW"/usr/bin/x86_64-w64-mingw32-gcc --version | head -n1) cmake $(cmake --version | head -n1) ninja $(ninja --version)"
if [ "$FORCE_FAIL" = 1 ]; then printf '\n#error "PC_FARM_BUILD_FORCE_FAIL=1"\n' >> @FORCE_FAIL_FILE@; fi
TIMEFORMAT='%R %U %S'
t0=$(date +%s)
{ time tools/pc/win/win_check.sh; } 2>"$D/time.pc" || { cat "$D/time.pc"; fail "win_check.sh"; }
wall=$(( $(date +%s) - t0 ))
peak=$(cat /sys/fs/cgroup/memory.peak 2>/dev/null || echo 0)
grep '^win-check: PASS' "$D/build.log" >&3
progs=$(find build/win -maxdepth 1 -type f -name 'pc_*.exe' | sort)
[ -n "$progs" ] || fail "no programs built"
printf '%s\n' $progs | tar -cf - -T - | zstd -q -3 -T"$JOBS" > ../out.tar.zst || fail "pack"
(cd .. && sha256sum out.tar.zst > out.sha256) || fail "sha256"
echo "== build/win $(tail -n1 "$D/time.pc") (wall user sys); peak $peak"
st ok "$(printf '%s\n' $progs | wc -l)" "$wall" "$peak" "$(tail -n1 "$D/time.pc" | tr ' ' ,)" -
"""


def job_script(win=False):
    if win:
        return WIN_JOB_SH.replace("@PIPS@", " ".join(ff.q(p) for p in PIPS)).replace("@FORCE_FAIL_FILE@", FORCE_FAIL_FILE)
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


# what GNU tar's --exclude-vcs leaves out of the pack (make_pack): a tracked file under one of these names is no packed input
VCS_NAMES = {"CVS", ".cvsignore", "RCS", "SCCS", ".git", ".gitignore", ".gitattributes", ".gitmodules", ".arch-ids", "{arch}", "=RELEASE-ID",
             "=meta-update", "=update", ".bzr", ".bzrignore", ".bzrtags", ".hg", ".hgignore", ".hgtags", "_darcs"}


# m7-checkhard4 #5: a submodule whose worktree keeps tracked patches applied (`ignore = dirty` in .gitmodules): its packed files are the
# pinned commit plus REV's patches under this directory, applied as tools/maspsx-patch.sh does (a throwaway index)
SUB_PATCHES = {"tools/maspsx": "tools/maspsx-patches/"}


def _vcs(name):
    return bool(VCS_NAMES.intersection(name.split("/")))


def _gitlink_blobs(root, rev, sub, oid):
    """{path: (is link, blob oid)} of the submodule at `sub` (relative to `root`) pinned at `oid`, with SUB_PATCHES' patches of REV
    applied, and the nested gitlinks [(path, oid)]; None when the submodule's repository or a patch cannot be read."""
    sub_dir = Path(root) / sub
    with tempfile.TemporaryDirectory(prefix="pc-farm-sub-") as tmp:
        env = dict(os.environ, GIT_INDEX_FILE=str(Path(tmp) / "index"))
        git = lambda *a, **k: subprocess.run(["git", "-C", str(sub_dir), *a], env=env, capture_output=True, **k)
        if git("read-tree", oid).returncode:
            return None
        pdir = SUB_PATCHES.get(sub)
        if pdir:
            names = subprocess.run(["git", "-C", str(root), "ls-tree", "--name-only", rev, pdir], capture_output=True, text=True)
            if names.returncode:
                return None
            for pp in sorted(n for n in names.stdout.splitlines() if n.endswith(".patch")):
                body = subprocess.run(["git", "-C", str(root), "show", f"{rev}:{pp}"], capture_output=True)
                if body.returncode or git("apply", "--cached", "-", input=body.stdout).returncode:
                    return None
        ls = git("ls-files", "-s", "-z")
        if ls.returncode:
            return None
    want, links = {}, []
    for ent in ls.stdout.split(b"\0"):
        if not ent:
            continue
        meta, path = ent.split(b"\t", 1)
        mode, oid2, _stage = meta.split()
        name = f"{sub}/{path.decode('utf-8', 'surrogateescape')}"
        if mode == b"160000":
            links.append((name, oid2.decode()))
        elif not _vcs(name):
            want[name] = (mode == b"120000", oid2.decode())
    return want, links


def expected_members(root, rev):
    """({path: (is link, blob oid)} of every file make_pack packs from REV: the commit's blobs and, for each gitlink (tools/libchdr, ...),
    the blobs of its pinned commit (SUB_PATCHES applied), recursively; {gitlink path: pinned commit}) or None when one cannot be read."""
    ls = subprocess.run(["git", "-C", str(root), "ls-tree", "-r", "-z", rev], capture_output=True)
    if ls.returncode:
        return None
    want, links = {}, []
    for ent in ls.stdout.split(b"\0"):
        if not ent:
            continue
        meta, path = ent.split(b"\t", 1)
        mode, kind, oid = meta.split()
        name = path.decode("utf-8", "surrogateescape")
        if kind == b"commit":
            links.append((name, oid.decode()))
        elif kind == b"blob" and not _vcs(name):
            want[name] = (mode == b"120000", oid.decode())
    subs = {}
    while links:
        sub, oid = links.pop()
        got = _gitlink_blobs(root, rev, sub, oid)
        if got is None:
            return None
        want.update(got[0])
        links += got[1]
        subs[sub] = oid
    return want, subs


# m7-checkhard4fix #1: the generated and external inputs pack_list adds besides the claimed revision's files, named one by one (git
# ignore rules are no proof: a commit can force-track an ignored path, and a checkout race packs it): the PS1 build outputs configure_pc
# reads (build/us/main.elf, the linker scripts and splat's undefined-symbol lists, the overlay outputs), the splat inputs outside
# config/ and src/ (the disc extracts), objdiff.json and the SDL3 source with its hash. A path is matched whole (`[^/]+` never spans a
# directory); anything else is no inventory member.
GENERATED_INPUTS = [re.compile(x) for x in (
    r"build/us/main\.elf", r"build/us/[^/]+\.ld", r"build/us/[^/]+\.undefined_(funcs|syms)_auto\.txt", r"build/us/ovl/[^/]+",
    r"extract/us/disc/[^/]+", r"objdiff\.json", r"bin/\.sdl3-src\.sha256", r"bin/sdl3-src/.+")]
# m7-checkhard5 #1: an overlay extract is an input only when it is one of the splat configs' input paths of the claimed revision
# (splat_inputs_at(); a direct child of extract/us/ovl/ is no proof: a checkout race can pack a force-tracked extract/us/ovl/extra.c)
OVL_EXTRACTS = "extract/us/ovl/"
# configure's own unit and splat input logic, its yaml read from the claimed revision (`git show REV:path`), not the working tree
SPLAT_INPUTS_AT = (
    "import os, subprocess, sys, yaml\n"
    "root, rev = sys.argv[1], sys.argv[2]\n"
    "sys.path.insert(0, sys.argv[3])\n"
    "import configure\n"
    "def load(path):\n"
    "    r = subprocess.run(['git', '-C', root, 'show', f'{rev}:{os.fspath(path)}'], capture_output=True)\n"
    "    if r.returncode:\n"
    "        raise SystemExit(f'cannot read {path} at {rev}')\n"
    "    return yaml.safe_load(r.stdout)\n"
    "configure.load_yaml = load\n"
    "for name, u in configure.load_units('us').items():\n"
    "    for p in configure.splat_inputs(u['splat'])[0]:\n"
    "        print(os.path.relpath(p, configure.ROOT).replace(os.sep, '/'))\n")
# the cache files a gitlink's worktree holds that tar packs with it (a gitlink is one ls-files path, packed recursively): Python
# bytecode under __pycache__ (tools/decomp-permuter, tools/asm-differ, tools/maspsx run from their checkouts)
SUBMODULE_CACHE = re.compile(r"(.+/)?__pycache__/[^/]+\.pyc")


def splat_inputs_at(root, rev):
    """frozenset of the splat configs' input paths (repo-relative) at commit REV: config/units.us.yaml, its overlays and each splat yaml
    read from REV; empty when REV has no units config, None when one cannot be read or parsed."""
    if subprocess.run(["git", "-C", str(root), "cat-file", "-e", f"{rev}:config/units.us.yaml"], capture_output=True).returncode:
        return frozenset()
    r = subprocess.run([sys.executable, "-c", SPLAT_INPUTS_AT, str(root), rev, str(Path(__file__).resolve().parents[2])],
                       capture_output=True, text=True)
    return None if r.returncode else frozenset(l for l in r.stdout.splitlines() if l)


def inventory_member(name, subs, splat_inputs=frozenset()):
    """True when NAME, a packed file of no claimed-revision blob, is one of GENERATED_INPUTS, an overlay extract among `splat_inputs`
    (splat_inputs_at() of the claimed revision; exact path) or a SUBMODULE_CACHE file inside one of the gitlinks `subs` (the innermost
    one holding it); never a superproject source path, ignored or not."""
    if name.startswith(OVL_EXTRACTS):
        return name in splat_inputs
    if any(r.fullmatch(name) for r in GENERATED_INPUTS):
        return True
    sub = max((s for s in subs if name.startswith(s + "/")), key=len, default="")
    return bool(sub) and bool(SUBMODULE_CACHE.fullmatch(name[len(sub) + 1:]))


def matches_checkout(root, rev, subs, name, oid, data):
    """Compare a raw-blob mismatch with Git's checkout bytes for the pinned path."""
    sub = max((s for s in subs if name.startswith(s + "/")), key=len, default="")
    if sub:
        root = Path(root) / sub
        rev = subs[sub]
        name = name[len(sub) + 1:]
    # An individual response has no framing mixed with the filtered bytes. In
    # cat-file's batch mode the size in the header is the unfiltered blob size.
    result = subprocess.run(["git", "-C", str(root), f"--attr-source={rev}",
                             "cat-file", "--filters", f"--path={name}", oid], capture_output=True)
    return result.returncode == 0 and result.stdout == data


def pack_matches_head(root, pack, zstd, rev):
    """True when `pack` holds exactly what make_pack packs from commit REV (m7-checkhard4 #5: every member checked): each file of REV and of
    its gitlink trees (pinned commits, SUB_PATCHES applied) with its blob or Git's checkout bytes for its pinned path, and any other file member one of
    the named generated inputs an overlay extract the revision's splat configs name or a gitlink's bytecode cache (inventory_member(); m7-checkhard4fix #1,
    m7-checkhard5 #1), so a clean provenance claim names what was packed even when the tree changed and changed back while
    tar read it (a commit that adds a file, or moves a submodule). False on any difference, on a hard-link or special member, or when git
    or the archive cannot be read."""
    exp = expected_members(root, rev)
    if exp is None:
        return False
    want, subs = exp
    z = subprocess.Popen([zstd, "-dc", str(pack)], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    seen, extra, ok = set(), [], True
    try:
        with tarfile.open(fileobj=z.stdout, mode="r|") as t:
            for m in t:
                name = m.name.removeprefix("./").rstrip("/")
                if m.isdir():
                    continue
                if name not in want:
                    if m.isfile() or m.issym():
                        extra.append(name)
                        continue
                    ok = False
                    break
                link, oid = want[name]
                if m.issym() == link and (m.issym() or m.isfile()):
                    data = os.fsencode(m.linkname) if link else t.extractfile(m).read()
                    raw_matches = hashlib.sha1(b"blob %d\0" % len(data) + data).hexdigest() == oid
                    if raw_matches or (not link and matches_checkout(root, rev, subs, name, oid, data)):
                        seen.add(name)
                        continue
                ok = False
                break
    except (tarfile.TarError, OSError):
        ok = False
    finally:
        z.stdout.close()
        z.kill()
        rc = z.wait()
    if not (ok and (rc == 0 or rc == -9) and seen == set(want)):
        return False
    splat = splat_inputs_at(root, rev) if any(n.startswith(OVL_EXTRACTS) for n in extra) else frozenset()
    return splat is not None and all(inventory_member(n, subs, splat) for n in extra)


def snapshot_prov(root, pack, zstd, before):
    """MML_BUILD_REV for the job (m7-farmid1fix3): BEFORE (git_state() just before make_pack) only when the checkout is still in that state
    after the pack (same HEAD, same dirty flag) and, for a clean claim, the pack holds HEAD's files; otherwise `none`."""
    rev, dirty = before
    if not rev or build_rev.git_state(root) != before:
        return "none"
    if not dirty and not pack_matches_head(root, pack, zstd, rev):
        return "none"
    return build_rev.prov_text(rev, dirty)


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
        self.rev = self.git_rev()
        self.prov = "none"                              # MML_BUILD_REV for the job (job.sh's 4th argument): set by run() when it packs the snapshot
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
        self.submit_at = None                           # time.monotonic() of the current attempt's submit
        self.jobs = []                                  # every job id this run submitted (JOBS_FILE)
        self.where = getattr(a, "where", "nfs")         # what the submit says; `any` becomes `nfs` when the node cannot be used (release_farm: nfs)
        self.node = None                                # the ff.Node whose copy holds this run's folder too (None: the NFS share only)
        self.node_dir = self.node_was = None            # node_was: the node the copy went to (kept after no_node() for its cleanup)
        self.node_creating = False                      # the node's copy of the run folder may exist (cleanup removes it)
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
        self.setup_node()

    # --- the node (chris-box: its own copy of the farm folder) ----------------------------------------------------------------

    def setup_node(self):
        """`any` and `local`: find the node's copy (ff.probe_node) and sweep its stale run folders. A node that cannot be used: `any` says
        so and goes on with `nfs`, `local` fails (FarmError)."""
        if self.where == "nfs":
            return
        a = self.a
        try:
            node = ff.probe_node(a, ff.Remote(self.rem.ssh, a.node_host, self.rem.sig, None), need_data=False)   # m7-farmnode1: no /farm/data needed
        except ff.NodeError as e:
            self.no_node(e)
            return
        self.node, self.node_dir = node, f"{node.runs_dir}/{self.name}"
        say(f"the node {node.name} may take the job from its own copy ({node.runs_dir}); --where {self.where}")
        self.expire_node()

    def no_node(self, why):
        if self.where == "local":
            raise ff.FarmError(f"--where local: {why}")
        say(f"the node {self.a.node_name} is not used for this run ({why}); going on with --where nfs (the lab machines)")
        self.where, self.node = "nfs", None

    def expire_node(self):
        """Best effort: delete the node's pcb- run folders over STALE_MIN minutes old whose NFS folder is gone. The NFS folder is removed
        only after its run's jobs ended or were cancelled (cleanup(), expire_stale()), so a node folder without one has no job."""
        n = self.node
        rc, out, err = n.rem.text(f"cd -- {ff.q(n.runs_dir)} 2>/dev/null || exit 0; find . -mindepth 1 -maxdepth 1 -type d -name '{RUN_PREFIX}*' "
                                  f"-mmin +{STALE_MIN} -printf '%f\\n'", timeout=60)
        old = [x for x in out.split() if RUN_RE.match(x)] if rc == 0 else []
        if not old:
            return
        # absence is only established inside the NFS runs folder: a cd that fails (mount, permissions) is exit 7, and nothing is deleted
        rc, out, err = self.rem.text(f"cd -- {ff.q(self.runs)} 2>/dev/null || exit 7; for d in {' '.join(old)}; do [ ! -e \"$d\" ] || echo \"$d\"; done",
                                     timeout=60)
        if rc != 0:
            say(f"cannot list the NFS run folders (exit {rc}{', cannot enter ' + self.runs if rc == 7 else ''}): {len(old)} stale node folder(s) kept")
            return
        live = set(out.split())
        for x in old:
            if x in live:
                continue
            d = f"{n.runs_dir}/{x}"
            rc, out, err = n.rem.text(f"rm -rf -- {ff.q(d)} && test ! -e {ff.q(d)}", timeout=300)
            say(f"deleted a stale node run folder {d}" if rc == 0 else f"cannot delete a stale node run folder {d} (exit {rc}): kept, a later run tries again")

    def stage_node(self, pack, jobsh):
        """The same run folder in the node's copy (made only when absent, .owner = this run's nonce). A failure: drop_node()."""
        n, d = self.node, self.node_dir
        self.node_creating = True
        rc, out, err = n.rem.text(f"mkdir -p -- {ff.q(n.runs_dir)} && cd -- {ff.q(n.runs_dir)} && [ ! -e {ff.q(self.name)} ] && mkdir -- {ff.q(self.name)}"
                                  f" && printf '%s\\n' {self.nonce} > {ff.q(self.name)}/{OWNER} && cd -- {ff.q(self.name)} && pwd -P", timeout=60)
        if rc != 0 or out.strip() != d:
            # node_creating stays set: a lost reply may still have made it, and exit 0 with another canonical path made it (.owner = our
            # nonce); remove_node_run() deletes only a folder whose .owner is ours or empty, and confirms the path is gone
            return self.drop_node(f"cannot make {d} on {n.name} (exit {rc}): {(err or out).strip()[:160]}")
        lease = json.dumps({"host": os.uname().nodename, "pid": os.getpid(), "time": int(time.time()), "task": self.tag, "rev": self.rev})
        for name, src, data in ((".lease", None, lease), ("job.sh", jobsh, None), ("src.tar.zst", pack, None)):
            cmd = (f"cd -- {ff.q(d)} && printf '%s\\n' {ff.q(data)} > {name}" if data is not None
                   else f"cd -- {ff.q(d)} && cat > {name}.part && mv -f {name}.part {name}")
            rc, out, err = n.rem.text(cmd, stdin_path=src, timeout=900)
            if rc != 0:
                return self.drop_node(f"cannot copy {name} to {n.name} (exit {rc}): {(err or out).strip()[:160]}")
        say(f"copied the run folder to {n.name} ({d})")

    def drop_node(self, why):
        """The node passed setup_node() but staging its copy failed (m7-farmnode1 r2's guarantee, m7-farmnode2fix): `local` is a farm
        error (exit 2). `any` removes the node's partial creation now (remove_node_run(): only an .owner of ours or none, then the path
        must be gone, which also settles a lost creation reply) and only when that is confirmed goes on with `--where nfs` from the
        share's copy, already staged. A path on the node it cannot confirm removed (its ssh is gone, rm fails, a foreign .owner) is exit 2
        with nothing submitted: node_creating stays set, so cleanup() tries it again and reports it. A signal here is Cancelled as anywhere."""
        if self.where == "local":
            raise ff.FarmError(f"--where local: {why}")
        problems = self.remove_node_run() if self.node_creating else []
        if problems:
            msg = (f"the node {self.a.node_name} failed after its check ({why}), and its partial run folder is not confirmed cleaned "
                   f"({'; '.join(problems)}): not going on with --where nfs while a path on it is unresolved")
            say(msg)                                    # finish()'s cleanup error replaces this one as the NO VERDICT line
            raise ff.FarmError(msg)
        self.node_creating = False
        say(f"the node {self.a.node_name} is not used for this run ({why}); its partial copy is confirmed removed; "
            f"going on with --where nfs (the lab machines)")
        self.where, self.node = "nfs", None

    def remove_node_run(self, rem=None, d=None, nonce=None, name=None):
        """The node's copy of the run folder, only when its .owner holds this run's nonce (or it never got one). -> problems. The
        arguments default to this run's node; retry_deletions() passes a receipt's (its node's ssh, folder, nonce and node name)."""
        n = self.node or self.node_was
        rem, d, nonce, name = rem or n.rem, d or self.node_dir, nonce or self.nonce, name or n.name
        q = ff.q(d)
        try:
            rc, out, err = rem.text(f"[ ! -L {q} ] || exit 3; if [ -e {q} ]; then o=$(cat -- {q}/{OWNER} 2>/dev/null); "
                                    f"[ -z \"$o\" ] || [ \"$o\" = {nonce} ] || exit 3; rm -rf -- {q}; fi; [ ! -e {q} ] && [ ! -L {q} ]",
                                    timeout=CLEANUP_TIMEOUT)
        except OSError as e:
            return [f"the node's run folder {name}:{d} not confirmed removed ({e})"]
        if rc != 0:
            return [f"the node's run folder {name}:{d} not confirmed removed (exit {rc}: {(err or out).strip()[:120]})"]
        return []

    def side(self, rec=None):
        """(remote, run folder) of the copy the job `rec` ran in: the node's when the farm placed it there, else the NFS share."""
        if rec is not None and self.node is not None and rec.get("node") == self.node.name:
            return self.node.rem, self.node_dir
        return self.rem, self.dir

    def retry_deletions(self):
        """Retry directories whose jobs already stopped. Expire each receipt after confirming the paths are gone.
        A receipt (named after the run folder) holds the run's nonce, then what is still to delete: `share` (the share's folder and lock,
        remove_run()) and/or `node HOST NAME PATH` (the node's copy, remove_node_run() over HOST's ssh; m7-farmclean2). A receipt of the
        nonce alone (written before m7-farmclean2) is `share`. A part that goes is dropped from the receipt; the receipt goes with the last."""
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
                nonce, share, node = self.read_receipt(entry)
                problems = []
                if share:
                    problems = self.remove_run(entry.name, nonce)
                    share = bool(problems)
                if node:
                    host, name, path = node
                    found = self.remove_node_run(ff.Remote(self.rem.ssh, host, self.rem.sig, None), path, nonce, name)
                    problems += found
                    node = node if found else None
                if problems:
                    say(f"warning: pending deletion {entry.name}: " + "; ".join(problems))
                    if entry.read_text() != self.receipt_text(nonce, share, node):
                        self.write_receipt(entry.name, nonce, share, node)    # the parts that went are dropped
                    continue
                entry.unlink(missing_ok=True)
                say(f"confirmed pending deletion of {entry.name}")
            except FileNotFoundError:
                continue  # another client completed this receipt
            except (OSError, ValueError) as e:
                say(f"warning: pending deletion {entry.name}: {e}")

    @staticmethod
    def read_receipt(entry):
        """-> (nonce, share pending, (host, node name, path) or None). ValueError on anything else."""
        lines = entry.read_text().splitlines()
        nonce, rest = (lines[0].strip() if lines else ""), lines[1:]
        if not re.fullmatch(r"[0-9a-f]{32}", nonce):
            raise ValueError("invalid owner nonce")
        if not rest:
            return nonce, True, None                    # the old form: the share's folder only
        share, node = False, None
        for line in rest:
            f = line.split("\t")
            if f == ["share"] and not share:
                share = True
            elif (len(f) == 4 and f[0] == "node" and node is None and re.fullmatch(r"[A-Za-z0-9_.@-]{1,200}", f[1])
                  and re.fullmatch(r"[A-Za-z0-9_.-]{1,64}", f[2]) and ff.PATH_RE.match(f[3]) and ".." not in f[3].split("/")
                  and os.path.basename(f[3]) == entry.name):
                node = (f[1], f[2], f[3])
            else:
                raise ValueError(f"invalid receipt line {line[:80]!r}")
        if not share and node is None:
            raise ValueError("receipt names nothing to delete")
        return nonce, share, node

    @staticmethod
    def receipt_text(nonce, share, node):
        text = nonce + "\n"
        if node is None:
            return text if share else None              # share only: the old form, which older clients read too
        return text + ("share\n" if share else "") + "node\t" + "\t".join(node) + "\n"

    def record_deletion(self, share=True, node=False):
        """The receipt of this run's paths whose removal was not confirmed: the share's folder (`share`) and/or the node's copy (`node`)."""
        n = self.node or self.node_was
        self.write_receipt(self.name, self.nonce, share, (self.a.node_host, n.name, self.node_dir) if node else None)

    def write_receipt(self, name, nonce, share, node):
        self.pending.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(mode="w", dir=self.pending, delete=False) as receipt:
            temp = Path(receipt.name)
            try:
                receipt.write(self.receipt_text(nonce, share, node))
                receipt.flush()
                temp.replace(self.pending / name)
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
        if self.node is not None:
            self.node_was = self.node
            self.stage_node(pack, jobsh)

    def submit(self, post=None):
        force = "1" if os.environ.get("PC_FARM_BUILD_FORCE_FAIL") == "1" else "0"
        post_arg = f" --post {ff.q(post)}" if post else ""
        cmd = (f"run -d --key {ff.q(self.key)} -c {self.cpus} -m {self.a.mem} -t {self.time} --where {self.where}{post_arg} --no-venv -n mml-pcb"
               f" bash job.sh {ff.q(self.a.repo_root)} {force} {self.cpus} {ff.q(self.prov)}"
               + (f" {ff.q(self.a.mingw)}" if getattr(self.a, "win_check", False) else ""))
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
        """resubmit_time_limit() and resubmit_lost(): write RETRY_FILE (the next attempt's key) and remove JOB_FILE in one command, then delete the
        job's outputs (the upload stays); a failure ends the run (FarmError), no resubmit. -> the next attempt's key."""
        names = " ".join(JOB_OUTPUTS)
        key = ff.tagged_key(self.prefix, self.attempt + 1, self.tag)
        rc, out, err = self.rem.text(f"cd -- {ff.q(self.dir)} && printf '%s\\n' {ff.q(key)} > {RETRY_FILE} && rm -f -- {JOB_FILE}"
                                     f" && [ -s {RETRY_FILE} ] && [ ! -e {JOB_FILE} ]"
                                     f" && rm -rf -- {names} && for f in {names}; do [ ! -e \"$f\" ] || exit 1; done", timeout=300)
        if rc != 0:
            raise ff.FarmError(f"{why}; cannot mark the resubmit or clear its outputs (exit {rc}: {(err or out).strip()[:120]})")
        if self.node is not None:                        # the job may have run in the node's copy: its outputs go there too
            rc, out, err = self.node.rem.text(f"cd -- {ff.q(self.node_dir)} && rm -rf -- {names} && for f in {names}; do [ ! -e \"$f\" ] || exit 1; done",
                                              timeout=300)
            if rc != 0:
                raise ff.FarmError(f"{why}; cannot clear its outputs in the node's copy (exit {rc}: {(err or out).strip()[:120]})")
        return key

    def resubmit_time_limit(self):
        """After the wait: a job the farm ended by its time limit gets one
        more attempt. Its outputs in the run folder are deleted first (the upload stays) and the key moves to the next
        attempt. Before that submit can reach the farm, RETRY_FILE is written and the first job's id (JOB_FILE) removed in the same command
        (a failure ends the run, no resubmit): a lost submit reply or a failed record_job() must never leave the ended first job as the
        folder's only id, which a later sweep would call free while the retry still runs (m7-ftslow1 review). -> True when it resubmits;
        a second time limit (or any other end) returns False and judge() fails the run."""
        rec = self.status()
        if rec.get("state") != "failed" or "time limit" not in str(rec.get("reason") or ""):
            return False
        why = f"job {self.job} hit the farm's time limit ({self.time}) on {rec.get('node') or '?'} (reason {rec.get('reason')!r})"
        if self.retries() >= LOST_TRIES:
            say(f"{why}: on attempt {self.attempt}, no more resubmits")
            return False
        key = self.mark_resubmit(why)
        self.attempt += 1
        self.key = key
        say(f"{why}: resubmitting once (attempt {self.attempt}, key {self.key})")
        return True

    def retries(self):
        """The attempt number for the one-resubmit budget of 5b: the core fallback's attempt, and the resubmit of a job its cancel caught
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
        if self.fell_back or self.attempt != 1 or self.cpus <= FALLBACK_CPUS:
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
                try:                                    # this attempt's record (self.started is run-wide: an earlier attempt may have started)
                    rec = self.status()
                    queued = rec.get("state") == "queued" and not ff.job_started(rec)
                except ff.FarmError:
                    queued = False
                if queued:
                    secs = time.monotonic() - (self.submit_at or self.first_submit_at or deadline_at - self.a.deadline)
                    raise NoVerdict(f"queued {secs:.0f} s (job {self.job} never started before the {self.a.deadline:g} s deadline, --where {self.where}; it is cancelled)")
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
        say(f"{why}: resubmitting once (attempt {self.attempt}, key {self.key})")
        return True

    def read(self, name, timeout=60, rec=None):
        rem, d = self.side(rec)
        rc, out, err = rem.text(f"cat -- {ff.q(d + '/' + name)}", timeout=timeout)
        return out if rc == 0 else ""

    def judge(self):
        """-> (status fields, record) of a job that ended OK; BuildFailed with the build log's tail otherwise."""
        rec = self.status()
        rem, d = self.side(rec)
        rc, out, err = rem.text(f"cd -- {ff.q(d)} && {{ head -n1 -- status; echo; echo {GCC_SEP}; head -n1 -- gcc; }} 2>/dev/null; true",
                                     timeout=60)
        status, _, gcc = (out if rc == 0 else "").partition(GCC_SEP)
        st = status.split()
        gcc_line(gcc.strip(), rec.get("node"))
        ended_ok = rec.get("state") == "done" and not ff.job_active(rec) and rec.get("exit") in (0, None)
        where = f"{rec.get('node') or '?'}:{d}"
        if ended_ok and rc != 0:                        # the job says it built: an unreadable result is no verdict, never a FAIL
            raise NoVerdict(f"job {self.job} ended OK, but its result on {where} cannot be read (exit {rc}: {(err or out).strip()[:120]})")
        if ended_ok and (not st or st[0] not in ("ok", "fail")):
            raise NoVerdict(f"job {self.job} ended OK, but {where} holds no usable status record ({status.strip()[:60]!r})")
        if not ended_ok or st[0] != "ok":               # a failed job, or a recorded `fail` status: the build failed
            self.show_failure(rec)
            why = " ".join(st[1:]) if st and st[0] == "fail" else f"job {rec.get('state')}, exit {rec.get('exit')}"
            raise BuildFailed(f"{self.rev[:12]}: job {self.job} on {rec.get('node') or '?'}: {why}")
        nums = ok_record(st)                            # parsed here, before the fetch: run() uses these numbers, never st again
        if nums is None:                                # a truncated or garbled success record: no verdict, never an index or value error
            raise NoVerdict(f"job {self.job} ended OK, but {where} holds an incomplete `ok` status record ({status.strip()[:80]!r})")
        return st, rec, nums

    def show_failure(self, rec):
        """stderr: the job's first FAILED: block (failed_block) and the last LOG_TAIL lines of its build.log."""
        log = self.read("build.log", timeout=120, rec=rec)
        block = failed_block(log)
        head = (f"first FAILED: block of build.log:\n" + "\n".join(block) + "\n---\n") if block else "no FAILED: block in build.log\n---\n"
        tail = "\n".join(log.splitlines()[-LOG_TAIL:])
        print(f"--- farm job {self.job} ({rec.get('node') or '?'}): state {rec.get('state')}, exit {rec.get('exit')}, reason {rec.get('reason')!r}; "
              f"{head}last {LOG_TAIL} lines of build.log:\n{tail}\n---", file=sys.stderr, flush=True)

    def fetch(self, zstd, rec=None):
        """out.tar.zst -> build/pc-farm/, its sha256 checked, unpacked into the tree (build/pc/pc_*, build/pc-san/pc_*, their .rev sidecars,
        both syms.ld). Every old local sidecar is deleted first: one the archive does not bring back must not vouch for a fetched binary."""
        for tree in (() if getattr(self.a, "win_check", False) else ("build/pc", "build/pc-san")):
            for old in (self.root / tree).glob("pc_*.rev"):
                old.unlink(missing_ok=True)
        work = self.root / WORK
        dest = work / "out.tar.zst"
        want = self.read("out.sha256", rec=rec).split()
        rem, d = self.side(rec)
        rc, blob, err = rem.run(f"cat -- {ff.q(d + '/out.tar.zst')}", timeout=900)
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
        if self.node_was is not None:
            self.node_was.rem.cancellable = False        # after a signal the shared flag stays set: the node's cleanup must not abort either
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
            # m7-farmclean2: once no job may still use them, both copies are removed independently (a failure on one side does not
            # keep the other), and each removal not confirmed goes into the pending-deletion receipt that retry_deletions() of a later
            # run retries. A job not confirmed stopped keeps both copies with no receipt (the retry does not look at jobs): expire_stale()
            # and expire_node() remove them once the farm says they are free.
            jobs_left = bool(problems)
            share = node = False
            if self.created:
                if jobs_left:
                    problems.append(f"run folder kept: {self.dir}")
                else:
                    found = self.remove_run(self.name, self.nonce)
                    problems += found
                    share = bool(found)
            elif self.creating:
                found, outcome = self.reconcile()
                problems += found
                share = outcome == "stuck"              # a confirmed-owned path that would not go (m7-farmclean2fix); an unresolved
                                                        # ownership is no receipt: expire_stale() settles it after STALE_MIN
            if self.node_creating:
                if jobs_left:
                    problems.append(f"the node's run folder kept: {self.node_dir}")
                else:
                    found = self.remove_node_run()
                    problems += found
                    node = bool(found)
            if share or node:
                try:
                    self.record_deletion(share, node)
                except OSError as e:
                    problems.append(f"could not record pending deletion: {e}")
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
        """Unlink release inputs first so a slow recursive delete does not retain the disc. With the nonce (this run's or a receipt's), a
        staging folder the lock records this run made (`made`; one reconcile() could not remove) goes too, and the lock only after it;
        a staging folder the lock does not record is kept and is a problem (expire_stale() settles it). -> problems."""
        path, lock, stage = f"{self.runs}/{name}", f"{self.runs}/.{name}.lock", f"{self.runs}/.{name}.stage"
        d, lk, sg = ff.q(path), ff.q(lock), ff.q(stage)
        inputs = " ".join(ff.q(f"{path}/{file}") for file in RELEASE_INPUTS)
        gone = "{ [ ! -e %s ] && [ ! -L %s ]; }"
        script = f"[ ! -L {d} ] && [ ! -L {lk} ] || exit 3\n"
        if nonce:
            script += (f"if [ -e {d}/{OWNER} ]; then [ \"$(cat -- {d}/{OWNER})\" = {nonce} ] || exit 3; fi\n"
                       f"if [ -e {lk} ] || {{ [ -e {d} ] && [ ! -e {d}/{OWNER} ]; }}; then "
                       f"[ \"$(head -n 1 -- {lk} 2>/dev/null)\" = {nonce} ] || exit 3; fi\n")
        script += (f"rm -f -- {inputs}\n"
                   f"if rm -rf -- {d} && {gone % (d, d)}; then r=removed; else r=stuck; fi\n"
                   f"s=absent\n")
        if nonce:
            script += (f"if ! {gone % (sg, sg)}; then "
                       f"if [ \"$(head -n 1 -- {lk} 2>/dev/null)\" = {nonce} ] && grep -qx made -- {lk}; then "
                       f"if rm -rf -- {sg} && {gone % (sg, sg)}; then s=removed; else s=stuck; fi; else s=kept; fi; fi\n")
        script += (
                   f"l=kept; if [ \"$r\" = removed ] && {{ [ \"$s\" = absent ] || [ \"$s\" = removed ]; }}; then "
                   f"if rm -f -- {lk} && {gone % (lk, lk)}; then l=removed; else l=stuck; fi; fi\n"
                   f"echo \"stage=$s dir=$r lock=$l\"\n")
        try:
            rc, out, err = self.rem.text(script, timeout=CLEANUP_TIMEOUT)
        except OSError as e:
            return [f"cannot remove run folder {path}: {e}"]
        m = re.fullmatch(r"stage=(absent|removed|stuck|kept) dir=(removed|stuck) lock=(removed|stuck|kept)", out.strip())
        if rc != 0 or not m:
            return [f"run folder {path} and its lock not confirmed removed (exit {rc}: {(err or out).strip()[:120]})"]
        st, dr, lck = m.groups()
        problems = []
        if st == "stuck":
            problems.append(f"staging folder {stage} still exists after rm -rf")
        elif st == "kept":
            problems.append(f"staging folder {stage} kept: its lock does not record this run making it")
        if dr == "stuck":
            problems.append(f"run folder {path} still exists after rm -rf")
        elif lck == "stuck":
            problems.append(f"lock {lock} still exists after rm -f")
        return problems

    LOCK_WAIT = 120                     # reconcile(): how long a still-running creation command may hold the lock (tests lower it)

    def reconcile(self):
        """The creation's reply was lost or cancelled (its command may still run there): settle it, then reconcile every path it may have
        made. Under the run's lock (waiting LOCK_WAIT s for a creation still running) it reads the record: a lock without the nonce gets
        `closed`, so a creation that starts later refuses; the staging folder is deleted when the record says this run made it (`made`), is
        an unresolved ownership when the record has the nonce but not `made` (cut off between the mkdir and recording it), and is foreign
        otherwise; the run folder is deleted only when its OWNER holds this run's nonce. Removed and foreign paths are said; a creation that
        still holds the lock, an unresolved ownership or a path that would not go is a cleanup problem (kept; expire_stale() of a later run
        deletes the leftovers after STALE_MIN minutes). The lock goes once the nonce's creation is settled and nothing is left; a lock whose
        rm fails or that is still there afterwards is a cleanup problem too. -> (problems, outcome): "settled" (each path of this run's is
        removed; foreign and absent ones are left), "stuck" (a path confirmed this run's would not go: cleanup() records the pending-deletion
        receipt, whose retry is remove_run() with the nonce; m7-farmclean2fix) or "unresolved" (a creation still holding the lock, a reply
        that cannot be read, or an unresolved staging folder: no receipt, expire_stale() settles it)."""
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
                    f"(whatever it makes is kept; expire_stale() deletes it after {STALE_MIN} min)"], "unresolved"
        m = re.fullmatch(r"stage=(absent|removed|stuck|unresolved|foreign) dir=(absent|removed|stuck|foreign) lock=(kept|removed|stuck)", what)
        if rc != 0 or not m:
            return [f"run folder {self.dir} not reconciled after a lost mkdir reply (exit {rc}: {(err or what).strip()[:120]})"], "unresolved"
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
        if st == "unresolved":
            return problems, "unresolved"
        return problems, "stuck" if "stuck" in (st, dr, lock) else "settled"

    def run(self, zstd):
        deadline_at = time.monotonic() + self.a.deadline
        work = self.root / WORK
        work.mkdir(parents=True, exist_ok=True)
        verified = False
        try:
            self.prepare()
            pack, jobsh = work / "src.tar.zst", work / "job.sh"
            before = build_rev.git_state(self.root)     # the checkout's own state (git, never an inherited MML_BUILD_REV), read just before packing
            nfiles, nbytes = make_pack(self.root, pack, zstd)
            self.prov = snapshot_prov(self.root, pack, zstd, before)    # `none` unless the pack is provably that state
            jobsh.write_text(job_script(getattr(self.a, "win_check", False)))
            say(f"{self.rev[:12]}: packed {nfiles} files ({nbytes / 1e6:.1f} MB); uploading to {self.dir}")
            self.stage(pack, jobsh)
            pack.unlink()
            while True:
                left = deadline_at - time.monotonic()
                if self.attempt > 1 and left < FALLBACK_RUN_MIN:
                    raise ff.FarmError(f"deadline: before replacement submit, {max(0.0, left):.0f} s left, less than a build "
                                       f"({FALLBACK_RUN_MIN:g} s): no resubmit")
                jid = self.submit()
                self.submit_at = time.monotonic()       # this attempt's submit: the queue diagnosis at the deadline counts from it
                if self.first_submit_at is None:
                    self.first_submit_at = self.submit_at
                say(f"job {jid} submitted (key {self.key}, -c {self.cpus} -m {self.a.mem} -t {self.time}); waiting")
                if self.fallback(deadline_at):
                    continue
                if self.a.local_in_window:
                    self.wait_started(deadline_at)
                self.wait(deadline_at)
                if not (self.resubmit_time_limit() or self.resubmit_lost()):
                    break
            st, rec, (nprog, wall, peak_b) = self.judge()
            fetched = self.fetch(zstd, rec)
            verified = True
            peak = peak_b // (1 << 20)
            if getattr(self.a, "win_check", False):
                say(f"build/win {st[4]} (wall,user,sys s on the farm)")
            else:
                say(f"build/pc {st[4]}, build/pc-san {st[5]} (wall,user,sys s on the farm)")
            cores = f"-c {self.cpus}" + (f" after a fallback from -c {self.a.cpus} (job {self.fell_back} cancelled)" if self.fell_back else "")
            if self.restarted:
                cores += f" (job {self.restarted} cancelled after its start: resubmitted on the original rule)"
            what = "win-check: " if getattr(self.a, "win_check", False) else ""
            return f"PASS ({what}{self.rev[:12]}: job {self.job} on {rec.get('node') or '?'}, {cores}, {nprog} programs, build {wall} s wall, peak {peak} MB, fetched {fetched / 1e6:.1f} MB)"
        finally:
            self.finish(verified)


def ok_record(st):
    """job.sh's success line split: `ok PROGRAMS WALL PEAK TIME_PC TIME_SAN` -> (programs, wall, peak bytes) as ints, or None when it is
    short, not `ok`, or a number field is not a whole number >= 0 by int() itself (the conversion run() uses: `isdigit()` also accepts
    `²`, which int() refuses; m7-orchharden1)."""
    if len(st) < 6 or st[0] != "ok":
        return None
    try:
        nums = tuple(int(x) for x in st[1:4])
    except ValueError:
        return None
    return nums if all(n >= 0 for n in nums) else None


def no_verdict(why):
    """The exit-2 line (ci_local.sh and the farmtest check read `NO VERDICT`; one line, at most 300 characters of `why`)."""
    why = " ".join(str(why).split())
    return f"pc-farm-build: NO VERDICT: {why[:300]} (nothing was built here; retry the farm)"


def scale_time(t, cpus, to):
    """-t for `to` cores from -t `t` at `cpus` cores (the build's work is the same: time x cpus/to), in whole minutes when it divides."""
    m = re.fullmatch(r"([1-9][0-9]*)([smh]?)", t)
    secs = int(m.group(1)) * {"": 1, "s": 1, "m": 60, "h": 3600}[m.group(2)]
    out = -(-secs * cpus // to)
    return f"{out // 60}m" if out % 60 == 0 else f"{out}s"


LOCAL_TARGETS = ["pc", "pc-san"]                # local_build's make targets (`--win-check`: win-check)


def local_build(root, reason):
    say(f"building here ({reason}): nice make {' '.join(LOCAL_TARGETS)}")
    r = subprocess.run(["nice", "make", *LOCAL_TARGETS], cwd=root)
    return r.returncode


def legacy_main(argv=None, root=ROOT):
    ff.farm_gate.require()
    ap = argparse.ArgumentParser(description="Build build/pc and build/pc-san as one farm job and fetch their programs.")
    ap.add_argument("--remote", default=ff.REMOTE, help="the farm's container (default $FARM_REMOTE or chris@chris)")
    ap.add_argument("--ssh", default=os.environ.get("FARM_SSH", "ssh -o BatchMode=yes -o ConnectTimeout=20 -o ServerAliveInterval=30"))
    ap.add_argument("--runs-dir", default=ff.RUNS_DIR, help="the farm folder that holds the run folders (default %(default)s)")
    ap.add_argument("--repo-root", default=None, help="PC_REPO_ROOT of the programs: the tree they run in (default this tree)")
    ap.add_argument("--cpus", type=int, default=16, help="-c of the job and ninja's -j (1..16, default 16)")
    ap.add_argument("--mem", default="4G", help="-m of the job (default 4G: measured peak 2.3 GB with -c 16, x1.5)")
    ap.add_argument("--time", default="45m", help="-t of the job (default 45m)")
    ap.add_argument("--fallback-wait", type=float, default=FALLBACK_WAIT, metavar="S", help="seconds a first job of more than "
                    f"{FALLBACK_CPUS} cores may stay queued before it is cancelled and resubmitted once at -c {FALLBACK_CPUS} (default %(default)g)")
    ap.add_argument("--deadline", type=float, default=4 * 3600, help="seconds from the submit until the run gives up (exit 2; default 4 h)")
    ap.add_argument("--local-in-window", action="store_true", help="at any hour (user 2026-12-01), build here when the farm is unreachable or the job queued for --farm-wait")
    ap.add_argument("--farm-wait", type=float, default=ff.FARM_WAIT, help="with --local-in-window: seconds queued before it builds here, at least the default (%(default)g)")
    ap.add_argument("--where", choices=ff.WHERE, default=None, help="which copy of the files the job uses: any = the lab machines and the node "
                    f"{ff.NODE_NAME} (default; the run folder is put in both copies), nfs = the lab machines only, local = the node only")
    ap.add_argument("--node-host", default=ff.NODE_HOST, help="user@host of the farm node, reached from this machine (default %(default)s)")
    ap.add_argument("--node-name", default=ff.NODE_NAME, help="the node's id in the farm (default %(default)s)")
    ap.add_argument("--node-config", default=ff.NODE_CONFIG, help="the node's own config on the node (default %(default)s)")
    ap.add_argument("--node-runs-dir", default=None, help="the run folders' parent in the node's copy (default: home_root + --runs-dir below /farm/home)")
    ap.add_argument("--win-check", action="store_true", help="the Windows build instead (m7-wincfg1): tools/pc/win/win_check.sh with the farm's "
                    "MinGW-w64, build/win/*.exe fetched; --where defaults to nfs (the toolchain is on the farm's NFS share), --repo-root to "
                    "configure_win's /MML1/mml")
    ap.add_argument("--mingw", default=WIN_MINGW, help="--win-check: the MinGW-w64 prefix on the farm (default %(default)s)")
    ap.add_argument("--tag", default=None, help=argparse.SUPPRESS)       # tests: the Servbot task (default `servbot current`)
    a = ap.parse_args(argv)
    if a.repo_root is None:
        a.repo_root = "/MML1/mml" if a.win_check else str(root)
    if a.where is None:
        a.where = "nfs" if a.win_check else "any"
    LOCAL_TARGETS[:] = ["win-check"] if a.win_check else ["pc", "pc-san"]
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
                print(no_verdict(f"{e}, the local window closed ({reason})"), flush=True)
                return 2
            rc = local_build(root, str(e))
            print(f"pc-farm-build: LOCAL {'PASS' if rc == 0 else 'FAIL'} ({e})", flush=True)
            return 0 if rc == 0 else 1
        except ff.Cancelled:
            say("cancelled (the job is cancelled and its folder deleted)")
            return 130
        except ff.FarmError as e:
            say(f"error: {e}")
            print(no_verdict(str(e)), flush=True)
            return 2


from tip_test import status as mjs_status


MJS_RUNS = Path('/mjs/runs/mml-mjswire1-build')


def mjs_build_run(value):
    path = Path(value)
    if path.parent != MJS_RUNS or not re.fullmatch(r'pcb-[0-9a-f]{16}', path.name) or path.is_symlink():
        raise ValueError('invalid MJS build run directory')
    return path


def mjs_build_provenance(binary, rev):
    rec = json.loads(build_rev.sidecar(binary).read_text())
    return rec.get('rev') == rev and rec.get('dirty') is False and rec.get('sha256') == build_rev.sha256_file(binary)


def mjs_build_worker(value, root=ROOT):
    run = mjs_build_run(value)
    spec = json.loads((run/'request.json').read_text())
    actual = subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip()
    if actual != spec['rev'] or not os.path.isabs(spec['repo_root']):
        raise ValueError('worker revision/root mismatch')
    cpus = max(1,min(16,int(os.environ.get('MJS_CPUS','1'))))
    env = dict(os.environ, PC_JOBS=str(cpus))
    subprocess.run(['nice','make','all'],cwd=root,env=env,check=True)
    for mode in ('pc','pc-san'):
        cmd = [sys.executable,'tools/pc/configure_pc.py','--repo-root',spec['repo_root']]
        if mode == 'pc-san': cmd.append('--sanitize')
        subprocess.run(cmd,cwd=root,env=env,check=True)
        targets = ['pc',*DISC_PROGRAMS] if mode == 'pc' else ['pc']
        subprocess.run(['nice','ninja','-f',f'build/{mode}/build.ninja','-j',str(cpus),*targets],cwd=root,env=env,check=True)
    stage = run/'result.tmp'
    stage.mkdir()
    files = {}
    for mode in ('pc','pc-san'):
        base = root/'build'/mode
        candidates = [*base.glob('pc_*'),base/'syms.ld']
        for src in candidates:
            if src.is_symlink(): raise ValueError('symlink build output')
            if not src.is_file(): continue
            rel = str(src.relative_to(root))
            if not re.fullmatch(r'build/(?:pc|pc-san)/(?:pc_[A-Za-z0-9_]+(?:\.rev)?|syms\.ld)',rel):
                continue
            dest = stage/rel
            dest.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(src,dest)
            dest.chmod(0o644 if src.suffix in ('.rev','.ld') else 0o755)
            files[rel] = build_rev.sha256_file(dest)
    for mode in ('pc','pc-san'):
        binary = stage/'build'/mode/'pc_functest'
        if not mjs_build_provenance(binary,spec['rev']):
            raise ValueError('missing or dirty build provenance')
    (stage/'manifest.json').write_text(json.dumps(dict(rev=spec['rev'],repo_root=spec['repo_root'],files=files)))
    ff.mjs_suite.readable_tree(stage)
    stage.rename(run/'result')
    print('mjs-pc-build: published '+str(run/'result'),flush=True)
    return 0


def mjs_build_collect(job,root=ROOT):
    record = mjs_status(job)
    run = mjs_build_run(record['argv'][record['argv'].index('--mjs-worker')+1])
    spec = json.loads((run/'request.json').read_text())
    if record.get('key') != f"mml-mjswire1-pcb-{spec['rev']}-{run.name[4:]}":
        raise ValueError('scheduler key/request mismatch')
    if record.get('state') != 'done' or record.get('exit') != 0:
        raise ValueError('build has no successful terminal verdict')
    result = run/'result'
    if result.is_symlink() or (result/'build').is_symlink():
        raise ValueError('symlink result directory')
    manifest = json.loads((result/'manifest.json').read_text())
    if manifest.get('rev') != spec['rev'] or manifest.get('repo_root') != spec['repo_root']:
        raise ValueError('build manifest provenance mismatch')
    files = manifest['files']
    required = {f'build/{m}/{n}' for m in ('pc','pc-san') for n in ('pc_functest','pc_functest.rev','syms.ld')} | set(DISC_PROGRAMS)
    if not required <= files.keys(): raise ValueError('incomplete build manifest')
    for rel,digest in files.items():
        if not re.fullmatch(r'build/(?:pc|pc-san)/(?:pc_[A-Za-z0-9_]+(?:\.rev)?|syms\.ld)',rel):
            raise ValueError('unsafe build output path')
        src = result/rel
        if src.is_symlink() or src.parent.is_symlink() or not src.is_file() or build_rev.sha256_file(src) != digest:
            raise ValueError('build output checksum or type mismatch')
    if (root/'build').is_symlink(): raise ValueError('symlink build destination')
    for mode in ('pc','pc-san'):
        if not mjs_build_provenance(result/'build'/mode/'pc_functest',spec['rev']):
            raise ValueError('missing or dirty build provenance')
        dest = root/'build'/mode
        if dest.is_symlink(): raise ValueError('symlink build destination')
        dest.mkdir(parents=True,exist_ok=True)
    for rel in files:
        dest = root/rel
        temp = dest.with_name(dest.name+'.mjs.tmp')
        if dest.is_symlink() or temp.exists() or temp.is_symlink():
            raise ValueError('occupied or symlink output destination')
    # All outputs are verified before replacing any local program. A missing
    # sidecar can never vouch for a binary retained from an older build.
    for mode in ('pc','pc-san'):
        for old in (root/'build'/mode).glob('pc_*.rev'): old.unlink()
    for rel in files:
        dest = root/rel
        if dest.is_symlink(): raise ValueError('symlink output destination')
        temp = dest.with_name(dest.name+'.mjs.tmp')
        if temp.exists() or temp.is_symlink(): raise ValueError('occupied output staging path')
        shutil.copyfile(result/rel,temp)
        temp.chmod(0o644 if dest.suffix in ('.rev','.ld') else 0o755)
        temp.replace(dest)
    print(f"pc-farm-build: PASS (MJS job {job}; rev {spec['rev']}; {len(files)} verified outputs)",flush=True)
    return 0


def main(argv=None,root=ROOT):
    ap = argparse.ArgumentParser(description='Build committed PC programs on MJS and fetch hash-verified outputs; no automatic outage fallback.')
    ap.add_argument('--repo-root')
    ap.add_argument('--cpus',type=int,default=8)
    ap.add_argument('--mem',default='12G')
    ap.add_argument('--time',default='45m')
    ap.add_argument('--deadline',type=float,default=14400)
    ap.add_argument('--local',action='store_true',help='explicit build backend for an MJS job')
    ap.add_argument('--local-in-window',action='store_true',help=argparse.SUPPRESS)
    ap.add_argument('--win-check',action='store_true',help='explicit Windows cross-build backend; invoke in an MJS job with MinGW')
    ap.add_argument('--collect')
    ap.add_argument('--mjs-worker',help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    job = None
    try:
        if a.mjs_worker: return mjs_build_worker(a.mjs_worker,root)
        if a.collect: return mjs_build_collect(a.collect,root)
        if not 1 <= a.cpus <= 16 or not ff.SIZE_RE.fullmatch(a.mem) or not 0 < ff.mem_bytes(a.mem) <= 24*(1<<30):
            raise ValueError('--cpus 1..16 and --mem up to 24G required')
        if not re.fullmatch(r'[1-9][0-9]*[smh]?',a.time) or not math.isfinite(a.deadline) or not 1 <= a.deadline <= 14400:
            raise ValueError('invalid time/deadline')
        if a.repo_root and not os.path.isabs(a.repo_root): raise ValueError('--repo-root must be absolute')
        reason = 'requested' if a.local else 'Windows build' if a.win_check else 'inside MJS' if os.environ.get('MJS_NODE') else None
        if not reason:
            rev = ff.mjs_suite.committed(root)
            if not ff.mjs_suite.reachable():
                print('pc-farm-build: NO VERDICT: MJS unavailable; PC builds are MJS jobs only '
                      '(user 2026-12-01 22:11); report it',flush=True)
                return 2
        if reason:
            if a.repo_root and a.repo_root != str(root):
                raise ValueError('explicit backend requires the current runtime root')
            targets = ['win-check'] if a.win_check else ['pc','pc-san']
            print('pc-farm-build: local backend: '+reason,flush=True)
            rc = subprocess.run(['nice','make',f'PC_JOBS={a.cpus}',*targets],cwd=root,timeout=a.deadline).returncode
            print(f"pc-farm-build: LOCAL {'PASS' if rc==0 else 'FAIL'}",flush=True)
            return 0 if rc==0 else 1
        duration = int(a.time.rstrip('smh')) * {'s':1,'m':60,'h':3600}.get(a.time[-1],1)
        end = time.monotonic()+a.deadline
        for attempt in range(2):
            remaining = int(end-time.monotonic())
            if remaining < 1: raise ValueError('build deadline exhausted')
            run = MJS_RUNS/('pcb-'+secrets.token_hex(8))
            ff.mjs_suite.shared_run(run)
            (run/'request.json').write_text(json.dumps(dict(rev=rev,repo_root=a.repo_root or str(root))))
            (run/'request.json').chmod(0o644)
            key = f'mml-mjswire1-pcb-{rev}-{run.name[4:]}'
            print('pc-farm-build: submitting key '+key+' run '+str(run),flush=True)
            budget = min(duration,max(1,remaining//2) if attempt==0 else remaining)
            args = [sys.executable,str(root/'tools/mjs/run.py'),rev,'-d','-c',str(a.cpus),'-m',a.mem if attempt==0 else '24G',
                    '-t',str(budget),'-n','mml-mjswire1-build','--key',key,'--','.venv/bin/python','tools/pc/pc_farm_build.py','--mjs-worker',str(run)]
            reply = subprocess.check_output(args,cwd=root,text=True,timeout=300)
            print(reply,end='',flush=True)
            ids = re.findall(r'^('+ff.mjs_suite.JOB+r')$',reply,re.M)
            if len(ids)!=1: raise ValueError('submit unconfirmed; retain key/run for reattachment')
            job = ids[0]
            subprocess.run(['mjs','wait',job,'--timeout',str(remaining)],timeout=remaining+30,check=False)
            rec = mjs_status(job)
            if rec.get('active') or rec.get('state') in ('queued','starting','running'):
                subprocess.run(['mjs','cancel','--wait','--timeout','60',job],timeout=90,check=True)
                raise ValueError('build wait deadline expired')
            print(subprocess.check_output(['mjs','logs',job],text=True,timeout=60)[-12000:],flush=True)
            if attempt==0 and ff.mjs_suite.retryable(rec): continue
            return mjs_build_collect(job,root)
    except (KeyboardInterrupt,subprocess.TimeoutExpired):
        if job: subprocess.run(['mjs','cancel','--wait','--timeout','60',job],timeout=90,check=False)
        print('pc-farm-build: NO VERDICT: interrupted or deadline expired',flush=True)
        return 2
    except (OSError,ValueError,KeyError,subprocess.SubprocessError) as error:
        print('pc-farm-build: NO VERDICT: MJS: '+str(error),flush=True)
        return 2


if __name__ == "__main__":
    sys.exit(main())
