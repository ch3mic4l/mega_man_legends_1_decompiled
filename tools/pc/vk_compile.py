#!/usr/bin/env python3
"""Compile everything only the Vulkan build compiles; run nothing (m7-gatevk20a; `make pc-vk-compile`, the gate's step `vk compile`).

    .venv/bin/python tools/pc/vk_compile.py [-j N] [--keep] [--list]
    .venv/bin/python tools/pc/vk_compile.py --needed BASE TIP [TIP...]

Without MML_VK=1 the files of src/pc/gpu/vk/ are empty translation units and every test that needs a Vulkan driver is
skipped, so a merge could break the whole renderer and stay green (mml1-2.0 at e1ccf0837a: a test program that did not
compile). This step needs no driver, no card and no disc data. In order:

  kit       the pinned kit (tools/pc/vk_sdk.py): the folder as it is when complete; else a kept kit (vk_sdk.py restore: the
            folder MML_VK_KIT names, or $GAME_WORK/$MML_VK_KIT_NAME in a job that had it staged; checked against the
            lock's pins and its own checksums); else download and build
            (`make pc-vk-sdk`). None of the three: FAIL in one sentence, never a skip.
  build     MML_VK=1 tools/pc/configure_pc.py, then ninja: build/pc/pc_game, pc_gpuvkcmp, libpcsdl.a, libpcrt.a and every
            shader header. Counted against the tree: each *.c of src/pc/gpu/vk/ and src/pc/gpuvk/ must be an input of what
            was built (`ninja -t inputs`), each file of src/pc/gpu/vk/shaders/ must have its header; one that is not FAILS
            (EXEMPT_SOURCES names the files another kit compiles, each with its reason).
  programs  the C programs of the Vulkan tests, each compiled by ITS TEST'S OWN build function (no second list of flags):
            pytest runs the test files under tools/pc/vk_compile_plugin.py, which starts compilers and nothing else. The
            programs of the shell scripts and of the Makefile are compiled by the script's own function (`build_scale`,
            `compile` with its `flags=`: the function's text is taken from the script and called) and by the recipe line
            `make -n pc-vk-test` prints.
  census    by which rule the programs are found, and how many (printed; --list prints it and stops):
              named   tests/pc_*.c and tests/vk_*.c named in the text of a tests/test_*.py that holds WITH_VULKAN or
                      MML_VK_TEST, of a tools/pc/vk_*.sh, or of the Makefile
              marked  every tests/*.c whose text uses the renderer (MARK: MML_VK, WITH_VULKAN, a Vulkan or renderer header)
                      and every tests/vk_*.c
              listed  the test files of rule `named` must be exactly TEST_FILES, a list written out in this file: a test
                      file that is gone, or lost its mark, FAILS (its programs would leave the census with it); so does a
                      new one that the list does not hold
            Each program of either rule must have been compiled, with exit status 0, as a source of a logged compiler
            command. A program one rule finds and nothing compiled FAILS: a new program is covered or the step is red.
  restore   build/pc is the ordinary build again (the tests after this step expect a build without Vulkan), at no compile:
            before the build the step moves build/pc and ninja's records aside (build/pc.vk-compile-aside), builds in an empty
            build/pc, removes that and moves the first back. A run that was cut leaves the folder aside: the next run puts it
            back first. `--keep` builds in build/pc as it is and leaves the Vulkan build there.

When the step is needed (the gate, tools/mjs/gate.py, and the merge check, tools/orch/mjs_checks.sh, ask; otherwise they
have no such step and spend no time): a changed path of the range is one of
  STATIC    src/pc/**, tools/pc/configure_pc.py, tools/pc/vk_*, tests/vk_*, the Makefile, tools/tools.lock
  census    a program of the census or a test file whose build function the step calls, at either end of the range (so a
            deleted program or test counts too). The census of a revision is taken from `git archive` of it.
`--needed BASE TIP...` answers for a merge: per TIP, what either side changed since `git merge-base BASE TIP`. Exit 0 and the
paths: needed; exit 10: not needed; a revision or tree that cannot be read: exit 2 (the merge check then fails; the gate,
which asks touched() itself, runs the step).

Every child process's exit status is collected. A status other than 0, a compiler nobody waited for, a test that failed
before its build, a collection error, a missing log, a script whose function is not found: each is a FAIL line. Last line
`vk-compile: PASS (...)`, exit 0; or `vk-compile: FAIL (N findings)`, exit 1; 2 on a usage error.
"""
import argparse
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent))
import jobs  # noqa: E402
import vk_sdk  # noqa: E402

PY = ".venv/bin/python"
BUILD = "build/pc"
TARGETS = [f"{BUILD}/pc_game", f"{BUILD}/pc_gpuvkcmp", f"{BUILD}/libpcsdl.a", f"{BUILD}/libpcrt.a"]
SOURCE_DIRS = ("src/pc/gpu/vk", "src/pc/gpuvk")
SHADER_DIR = "src/pc/gpu/vk/shaders"
# a *.c of SOURCE_DIRS that this build does not compile, and why (anything else that is not compiled FAILS)
EXEMPT_SOURCES = {
    "src/pc/gpu/vk/ffx_loader.c": "compiled only with MML_FSR=1, against AMD's kit (make pc-fsr-sdk; make pc-fsr-link-test)",
}
PROGRAM = re.compile(r"tests/((?:pc|vk)_\w+\.c)\b")
TEST_MARK = re.compile(r"\b(?:WITH_VULKAN|MML_VK_TEST)\b")
MARK = re.compile(r'\bMML_VK\b|\bWITH_VULKAN\b|#\s*include\s*[<"][^>"\n]*(?:vulkan/|gpu_vk|vk_device|vk_backend|present\.h|video_vk)')
ASIDE = f"{BUILD}.vk-compile-aside"     # where the ordinary build/pc waits while the step builds (set_aside, put_back)
NINJA_STATE = (".ninja_log", ".ninja_deps")
KIT_ENV = "MML_VK_KIT"              # a kept kit's folder
KIT_NAME_ENV = "MML_VK_KIT_NAME"    # its name, staged into the job's folder $GAME_WORK
# the shell scripts' own compile functions: (script, the lines that set what the function reads, the function, its call)
SCRIPTS = (
    ("tools/pc/vk_scale.sh", (), "build_scale", "build_scale"),
    ("tools/pc/vk_speed.sh", ("flags",), "compile", "compile src/pc/gpu/vk/gpu_vk.c vk-compile-speed"),
)
MAKE_PROGRAMS = (("pc-vk-test", "tests/vk_prim.c"),)
# The test files whose build functions the step calls, written out here: the rule `named` reads the tree, so a test file that
# is deleted (or loses its mark) would take its programs out of the census with it and the step would stay green. The files
# the rule finds must be exactly these: one more or one less FAILS (a new Vulkan test file gets its line here in its commit).
TEST_FILES = (
    "tests/test_pc_flickcap.py",
    "tests/test_pc_gpuselect.py",
    "tests/test_pc_overlay.py",
    "tests/test_pc_scaleplay.py",
    "tests/test_pc_smoothedges.py",
    "tests/test_pc_vkpresent.py",
)


class Findings:
    def __init__(self):
        self.items = []

    def add(self, text):
        self.items.append(text)
        print(f"vk-compile: FAIL: {text}", flush=True)


def say(text):
    print(f"vk-compile: {text}", flush=True)


def tail(text, n=25):
    return "\n".join((text or "").strip().splitlines()[-n:])


def run(argv, findings, what, env=None, cwd=ROOT, quiet=True):
    """One child process: its exit status is collected; non-zero is a finding with the end of its output. Returns the
    CompletedProcess, or None when it could not be started."""
    try:
        p = subprocess.run(argv, cwd=cwd, env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    except OSError as e:
        findings.add(f"{what}: {argv[0]} could not be started ({e})")
        return None
    if p.returncode != 0:
        findings.add(f"{what}: exit status {p.returncode}\n{tail(p.stdout)}")
    elif not quiet:
        print(tail(p.stdout, 8), flush=True)
    return p


# ---------------------------------------------------------------------------------------------------------------- census

def named_programs(root=ROOT):
    """{program: [the files that name it]} by the rule `named` (module text)."""
    root = Path(root)
    readers = [p for p in sorted((root / "tests").glob("test_*.py")) if TEST_MARK.search(p.read_text(errors="replace"))]
    readers += sorted((root / "tools/pc").glob("vk_*.sh")) + [root / "Makefile"]
    out = {}
    for reader in readers:
        for name in sorted(set(PROGRAM.findall(reader.read_text(errors="replace")))):
            out.setdefault(f"tests/{name}", []).append(reader.relative_to(root).as_posix())
    return out


def test_files(root=ROOT):
    """The test files whose build functions the step calls: those of rule `named` that name a program."""
    root = Path(root)
    return [p.relative_to(root).as_posix() for p in sorted((root / "tests").glob("test_*.py"))
            if TEST_MARK.search(p.read_text(errors="replace")) and PROGRAM.search(p.read_text(errors="replace"))]


def marked_programs(root=ROOT):
    """The programs of rule `marked`: found in tests/ itself, whatever names them."""
    root = Path(root)
    out = []
    for p in sorted((root / "tests").glob("*.c")):
        if p.name.startswith("vk_") or MARK.search(p.read_text(errors="replace")):
            out.append(p.relative_to(root).as_posix())
    return out


def judge_test_files(found, findings, table=TEST_FILES, root=ROOT):
    """The test files the rule finds are exactly the table's (module text at TEST_FILES)."""
    for name in sorted(set(table) - set(found)):
        why = "is no file" if not (Path(root) / name).is_file() else \
            "no longer holds WITH_VULKAN or MML_VK_TEST and a program's name (tests/pc_*.c, tests/vk_*.c)"
        findings.add(f"census: {name} {why}: the step calls its build function for its programs; bring it back, or take "
                     f"its line out of TEST_FILES (tools/pc/vk_compile.py) with its programs")
    for name in sorted(set(found) - set(table)):
        findings.add(f"census: {name} is a new Vulkan test file (WITH_VULKAN / MML_VK_TEST and a program's name) that "
                     f"TEST_FILES (tools/pc/vk_compile.py) does not list: add its line")
    if len(set(table)) != len(table):
        findings.add("census: TEST_FILES lists a file twice")


def census(root=ROOT):
    named = named_programs(root)
    marked = marked_programs(root)
    missing = sorted(n for n in named if not (Path(root) / n).is_file())
    return named, marked, missing


# ---------------------------------------------------------------------------------------------------------------- needed

STATIC = re.compile(r"src/pc/.+|tools/pc/configure_pc\.py|tools/pc/vk_[^/]+|tests/vk_[^/]+|Makefile|tools/tools\.lock")
# the only other paths a census can name: a C program or header of tests/, a test file
CANDIDATE = re.compile(r"tests/[^/]+\.(?:c|h|py)")
ARCHIVED = ("tests", "tools/pc", "Makefile")


class Unsure(Exception):
    """A revision or tree that cannot be read: whoever asks runs the step."""


def git_out(args, cwd=ROOT):
    try:
        p = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)
    except OSError as e:
        raise Unsure(f"git could not be started ({e})")
    if p.returncode != 0:
        raise Unsure(f"git {' '.join(args[:3])} ended with exit status {p.returncode}: {p.stderr.strip()[:200]}")
    return p.stdout


def census_paths(root):
    """Every path the census of the tree ROOT gives: its programs and the test files that build them."""
    named, marked, _missing = census(root)
    return set(named) | set(marked) | set(test_files(root))


def census_at(rev, cwd=ROOT):
    """census_paths of the revision REV, from `git archive` (both ends of the pipe have their status collected)."""
    with tempfile.TemporaryDirectory(prefix="vk-census-") as tmp:
        try:
            archive = subprocess.Popen(["git", "archive", "--format=tar", rev, "--", *ARCHIVED], cwd=cwd, stdout=subprocess.PIPE,
                                       stderr=subprocess.PIPE)
            unpack = subprocess.run(["tar", "-x", "-C", tmp], stdin=archive.stdout, capture_output=True)
            archive.stdout.close()
            err = archive.stderr.read().decode(errors="replace")
            status = archive.wait()
        except OSError as e:
            raise Unsure(f"git archive could not be started ({e})")
        if status != 0 or unpack.returncode != 0:
            raise Unsure(f"the tree of {rev} cannot be read (git archive {status}, tar {unpack.returncode}): {err.strip()[:200]}")
        if not (Path(tmp) / "tests").is_dir():
            raise Unsure(f"the tree of {rev} holds no tests/")
        return census_paths(tmp)


def touched(files, revs, cwd=ROOT, at=None):
    """The paths of FILES that make the step needed (sorted; empty: not needed). REVS: the ends whose census counts; read
    only when a path of FILES could be in one. Unsure when one cannot be read."""
    files = sorted(set(files))
    hits = {p for p in files if STATIC.fullmatch(p)}
    maybe = [p for p in files if p not in hits and CANDIDATE.fullmatch(p)]
    if maybe:
        paths = set()
        for rev in dict.fromkeys(revs):
            paths |= (at or census_at)(rev, cwd)
        hits |= {p for p in maybe if p in paths}
    return sorted(hits)


def needed_for_merge(base, tips, cwd=ROOT):
    """touched() for a merge of TIPS onto BASE: per tip, what either side changed since the merge base."""
    files, revs = set(), [base]
    for tip in tips:
        fork = git_out(["merge-base", base, tip], cwd).strip()
        if not re.fullmatch(r"[0-9a-f]{40,64}", fork):
            raise Unsure(f"no merge base of {base} and {tip}")
        revs += [fork, tip]
        for end in (base, tip):
            files |= {p for p in git_out(["diff", "--no-renames", "--name-only", "-z", fork, end], cwd).split("\0") if p}
    return touched(files, revs, cwd)


# ------------------------------------------------------------------------------------------------------------------- kit

def kit(findings, njobs, env=None):
    """The kit's folder, complete for the lock, or None with ONE finding that says what was tried."""
    env = os.environ if env is None else env
    try:
        entries = vk_sdk.lock_entries(ROOT / "tools/tools.lock")
        dest = vk_sdk.sdk_dir(entries, env=env, root=ROOT)
    except vk_sdk.Problem as e:
        findings.add(f"kit: {e}")
        return None
    if not vk_sdk.missing(dest, entries):
        say(f"kit: complete in {dest}")
        return dest
    tried = []
    kept = env.get(KIT_ENV)
    if not kept and env.get(KIT_NAME_ENV):
        # a gate or merge job: the submit helper staged the kept kit into the job's folder under its name (tools/mjs/run.py --vk-kit)
        if vk_sdk.KEPT_NAME.fullmatch(env[KIT_NAME_ENV]) and env.get("GAME_WORK"):
            kept = str(Path(env["GAME_WORK"]) / env[KIT_NAME_ENV])
        else:
            tried.append(f"{KIT_NAME_ENV}={env[KIT_NAME_ENV]} names no kept kit of this job (GAME_WORK={env.get('GAME_WORK', '')})")
    if kept:
        try:
            vk_sdk.restore(Path(kept), dest, entries)
            say(f"kit: restored from the kept kit {kept}")
            return dest
        except vk_sdk.Problem as e:
            tried.append(f"the kept kit {kept} was refused ({e})")
    elif not tried:
        tried.append(f"no kept kit ({KIT_ENV} and {KIT_NAME_ENV} are not set)")
    start = time.monotonic()
    try:
        vk_sdk.fetch(dest, entries)
        vk_sdk.build(dest, njobs)
        vk_sdk.stamp(dest, entries)
    except (vk_sdk.Problem, subprocess.CalledProcessError, OSError) as e:
        tried.append(f"download and build failed ({str(e).splitlines()[0]})")
        findings.add("kit: no Vulkan kit: " + "; ".join(tried))
        return None
    lacks = vk_sdk.missing(dest, entries)
    if lacks:
        findings.add(f"kit: {dest} is incomplete after its build: {'; '.join(lacks)}")
        return None
    say(f"kit: downloaded and built in {time.monotonic() - start:.0f} s ({'; '.join(tried)})")
    return dest


# ----------------------------------------------------------------------------------------------------------------- build

def ninja(args, findings, what, njobs=None):
    argv = ["ninja", "-f", f"{BUILD}/build.ninja"] + ([f"-j{njobs}"] if njobs else []) + list(args)
    return run(argv, findings, what)


def build(findings, njobs):
    """Configure with MML_VK=1 and build TARGETS and the shader headers; then count sources and shaders against the tree."""
    env = dict(os.environ, MML_VK="1")
    env.pop("MML_FSR", None)
    if run([PY, "tools/pc/configure_pc.py"], findings, "configure (MML_VK=1)", env=env) is None or findings.items:
        return 0, 0
    p = ninja(["-t", "targets", "all"], findings, "ninja -t targets")
    if p is None or p.returncode != 0:
        return 0, 0
    headers = sorted(m.group(1) for m in re.finditer(rf"^({re.escape(BUILD)}/vk/[^:\s]+\.spv\.h):", p.stdout, re.M))
    shaders = sorted(q.name for q in (ROOT / SHADER_DIR).iterdir() if q.is_file())
    want = {f"{BUILD}/vk/{s.replace('.', '_')}.spv.h": s for s in shaders}
    for h, s in sorted(want.items()):
        if h not in headers:
            findings.add(f"shader {SHADER_DIR}/{s} has no build edge ({h}): tools/pc/configure_pc.py does not compile it")
    if not shaders:
        findings.add(f"no shader in {SHADER_DIR}")
    p = ninja(["-k", "0"] + TARGETS + headers, findings, "ninja (the Vulkan build)", njobs)
    if p is None or p.returncode != 0:
        return 0, len(shaders)
    p = ninja(["-t", "inputs"] + TARGETS, findings, "ninja -t inputs")
    if p is None or p.returncode != 0:
        return 0, len(shaders)
    built = set(p.stdout.split())
    sources = sorted(q.relative_to(ROOT).as_posix() for d in SOURCE_DIRS for q in (ROOT / d).rglob("*.c"))
    if not sources:
        findings.add(f"no source in {' or '.join(SOURCE_DIRS)}")
    compiled = 0
    for s in sources:
        if s in built:
            compiled += 1
        elif s in EXEMPT_SOURCES:
            say(f"build: {s} is not compiled here: {EXEMPT_SOURCES[s]}")
        else:
            findings.add(f"source {s} is no input of {', '.join(TARGETS)}: the Vulkan build does not compile it")
    for s in EXEMPT_SOURCES:
        if s in built or not (ROOT / s).is_file():
            findings.add(f"EXEMPT_SOURCES names {s}, which is {'compiled' if s in built else 'gone'}: remove the entry")
    for t in TARGETS + sorted(want):
        if not (ROOT / t).is_file():
            findings.add(f"{t} is missing after the build")
    return compiled, len(shaders)


# -------------------------------------------------------------------------------------------------------------- programs

def read_log(path, findings):
    """The plugin's records, or [] with a finding when the log is missing, cut or unreadable."""
    try:
        records = [json.loads(line) for line in Path(path).read_text().splitlines() if line.strip()]
    except (OSError, ValueError) as e:
        findings.add(f"programs: the compile log {path} cannot be read ({e})")
        return []
    for r in records:
        if not isinstance(r, dict) or r.get("kind") not in ("compile", "variant", "other", "collect-error", "test-failed", "end"):
            findings.add(f"programs: a record of {path} is of no known kind: {str(r)[:200]}")
            return []
    if not records or records[-1]["kind"] != "end":
        findings.add(f"programs: the compile log {path} has no end record: pytest did not finish")
        return []
    return records


def pytest_programs(findings, work, tests):
    """Runs the Vulkan test files under the plugin. Returns the compile records (kind compile)."""
    log = work / "compile-log.jsonl"
    log.unlink(missing_ok=True)
    env = dict(os.environ, MML_VK_TEST="1", MML_VK_COMPILE_LOG=str(log),
               PYTHONPATH=os.pathsep.join(filter(None, [str(ROOT / "tools/pc"), os.environ.get("PYTHONPATH")])))
    for name in ("MML_VK_VALIDATION", "MML_VK_LAYER", "MML_FSR"):
        env.pop(name, None)
    argv = [PY, "-m", "pytest", "-q", "-p", "vk_compile_plugin", "-p", "no:cacheprovider", "-n0",
            "--basetemp", str(work / "tmp"), *tests]
    try:
        p = subprocess.run(argv, cwd=ROOT, env=env, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    except OSError as e:
        findings.add(f"programs: pytest could not be started ({e})")
        return []
    records = read_log(log, findings)
    # pytest: 0 all passed, 1 some failed (each is a test-failed record, judged below); anything else is no result
    if p.returncode not in (0, 1) or not records or records[-1]["rc"] != p.returncode:
        findings.add(f"programs: pytest ended with exit status {p.returncode}\n{tail(p.stdout)}")
        return []
    for r in records:
        if r["kind"] == "collect-error":
            findings.add(f"programs: {r['test']} could not be collected\n{tail(r['err'], 12)}")
        elif r["kind"] == "test-failed":
            findings.add(f"programs: {r['test']} failed before or beside its build\n{tail(r['err'], 12)}")
        elif r["kind"] == "compile" and r["rc"] != 0:
            status = "was never waited for" if r["rc"] is None else f"exit status {r['rc']}"
            findings.add(f"programs: {r['test']}: {' '.join(r['argv'][:1])} {status}: "
                         f"{' '.join(a for a in r['argv'] if a.endswith(('.c', '.frag', '.vert')))}\n{tail(r['err'], 20)}")
    counts = {k: sum(1 for r in records if r["kind"] == k) for k in ("compile", "variant", "other")}
    say(f"programs: pytest on {len(tests)} test files: {counts['compile']} compiler commands, {counts['variant']} changed "
        f"copies not compiled, {counts['other']} runs not started")
    return [r for r in records if r["kind"] == "compile"]


def shell_function(text, name):
    """The text of the function NAME of a bash script (`NAME() {` at the start of a line to the first line `}`), or None."""
    m = re.search(rf"^{re.escape(name)}\(\) \{{\n.*?^\}}\n", text, re.M | re.S)
    return m.group(0) if m else None


def shell_assignment(text, name):
    """The text of the array assignment `NAME=(...)` at the start of a line (it may run over lines), or None."""
    m = re.search(rf"^{re.escape(name)}=\(.*?\)\n", text, re.M | re.S)
    return m.group(0) if m else None


def script_programs(findings, sdk, root=ROOT):
    """Compiles the shell scripts' programs with the scripts' own functions. Returns the records, as the plugin writes them."""
    records = []
    for script, variables, function, call in SCRIPTS:
        path = Path(root) / script
        try:
            text = path.read_text()
        except OSError as e:
            findings.add(f"programs: {script} cannot be read ({e})")
            continue
        parts = [shell_assignment(text, v) for v in variables] + [shell_function(text, function)]
        if any(part is None for part in parts):
            lines = "".join(f" or no `{v}=(` line" for v in variables)
            findings.add(f"programs: {script} has no `{function}() {{` function{lines} any more: "
                         f"tools/pc/vk_compile.py (SCRIPTS) takes its compile lines from them")
            continue
        body = "set -euo pipefail\nmkdir -p build\ncc() { echo \"vk-compile-cc: $*\"; command cc \"$@\"; }\n" \
               f"sdk={shlex.quote(str(sdk))}\n" + "".join(parts) + call + "\n"
        try:
            p = subprocess.run(["bash", "-c", body], cwd=root, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        except OSError as e:
            findings.add(f"programs: bash could not be started for {script} ({e})")
            continue
        lines = [line[len("vk-compile-cc: "):] for line in p.stdout.splitlines() if line.startswith("vk-compile-cc: ")]
        if p.returncode != 0:
            findings.add(f"programs: {script}: `{call}` ended with exit status {p.returncode}\n{tail(p.stdout)}")
        elif not lines:
            findings.add(f"programs: {script}: `{call}` started no compiler")
        for line in lines:
            records.append({"kind": "compile", "argv": ["cc", *line.split()], "cwd": str(root), "test": script,
                            "rc": p.returncode, "err": ""})
    return records


def make_programs(findings, root=ROOT):
    """Compiles the Makefile's programs with the recipe lines `make -n TARGET` prints."""
    records = []
    for target, program in MAKE_PROGRAMS:
        try:
            p = subprocess.run(["make", "-n", "--no-print-directory", target], cwd=root, text=True,
                               env=dict(os.environ, MAKEFLAGS=""), stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        except OSError as e:
            findings.add(f"programs: make could not be started ({e})")
            continue
        if p.returncode != 0:
            findings.add(f"programs: `make -n {target}` ended with exit status {p.returncode}\n{tail(p.stderr)}")
            continue
        text = p.stdout.replace("\\\n", " ")
        lines = [line.strip() for line in text.splitlines() if program in line.split()]
        if len(lines) != 1:
            findings.add(f"programs: `make -n {target}` prints {len(lines)} lines that compile {program}, expected 1")
            continue
        try:
            q = subprocess.run(["bash", "-c", "set -euo pipefail\n" + lines[0]], cwd=root, text=True, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT)
        except OSError as e:
            findings.add(f"programs: bash could not be started for the Makefile's {program} ({e})")
            continue
        if q.returncode != 0:
            findings.add(f"programs: Makefile ({target}): {program} exit status {q.returncode}\n{tail(q.stdout)}")
        records.append({"kind": "compile", "argv": lines[0].split(), "cwd": str(root), "test": f"Makefile:{target}",
                        "rc": q.returncode, "err": ""})
    return records


def compiled_programs(records, root=ROOT):
    """The programs of tests/ that a compiler command with exit status 0 has as a source."""
    out = set()
    for r in records:
        if r.get("kind") != "compile" or r.get("rc") != 0:
            continue
        for word in r["argv"][1:]:
            if word.endswith(".c") and not word.startswith("-"):
                path = (Path(r["cwd"]) / word).resolve()
                try:
                    out.add(path.relative_to(Path(root).resolve()).as_posix())
                except ValueError:
                    pass
    return out


def judge(named, marked, missing, records, findings, root=ROOT):
    """Each program of either rule was compiled; returns how many were."""
    done = compiled_programs(records, root)
    for name in missing:
        findings.add(f"census: {name} is named by {', '.join(named[name])} and is no file")
    wanted = sorted(set(named) | set(marked))
    for name in wanted:
        if name in missing or name in done:
            continue
        by = ("named by " + ", ".join(named[name])) if name in named else "it uses the renderer (rule `marked`) and nothing names it"
        findings.add(f"census: {name} was not compiled ({by}): no build function of a Vulkan test, script or Makefile line "
                     f"compiles it as it is; add it to its test's build, or the step cannot answer for it")
    return sum(1 for name in wanted if name in done)


# --------------------------------------------------------------------------------------------------------------- restore

def set_aside(findings):
    """build/pc and ninja's records (ROOT/.ninja_log, .ninja_deps: build/pc/build.ninja has no builddir) go aside, so the
    Vulkan build starts in an empty build/pc and put_back() costs no compile. False with a finding when that cannot be done."""
    aside = ROOT / ASIDE
    if aside.exists():
        say(f"restore: {ASIDE} is there: an earlier run was cut before its restore; putting its build back first")
        if not put_back(findings):
            return False
    try:
        aside.mkdir(parents=True)
        for name in NINJA_STATE:
            if (ROOT / name).is_file():
                shutil.copy2(ROOT / name, aside / name)
        if (ROOT / BUILD).exists():
            os.rename(ROOT / BUILD, aside / "pc")
        (aside / "moved").write_text("build/pc is the step's from here on\n")
    except OSError as e:
        findings.add(f"restore: build/pc could not be set aside in {ASIDE} ({e})")
        return False
    return True


def put_back(findings):
    """The step's build/pc is removed and what set_aside() took is back: the ordinary build, file for file, and ninja's
    records of it. An aside folder without its `moved` mark (cut inside set_aside) took nothing that is not still in place."""
    aside = ROOT / ASIDE
    try:
        if (aside / "moved").is_file():
            if (ROOT / BUILD).exists():
                shutil.rmtree(ROOT / BUILD)
            if (aside / "pc").exists():
                os.rename(aside / "pc", ROOT / BUILD)
            for name in NINJA_STATE:
                if (aside / name).is_file():
                    os.replace(aside / name, ROOT / name)
                else:
                    (ROOT / name).unlink(missing_ok=True)
        elif (aside / "pc").exists():
            raise OSError(f"{ASIDE}/pc without the mark `moved`")
        shutil.rmtree(aside)
    except OSError as e:
        findings.add(f"restore: build/pc could not be put back from {ASIDE} ({e}): move {ASIDE}/pc to build/pc by hand, "
                     f"or delete both and build again")
        return False
    return True


# ------------------------------------------------------------------------------------------------------------------ main

def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-j", type=int, default=jobs.PC_JOBS, help=f"parallel jobs (at most {jobs.PC_JOBS})")
    ap.add_argument("--keep", action="store_true", help="leave build/pc as the Vulkan build (no restore)")
    ap.add_argument("--list", action="store_true", help="print the census of programs and stop")
    ap.add_argument("--needed", nargs="+", metavar="REV", help="BASE TIP [TIP...]: is the step needed for this merge? (exit 0 / 10)")
    a = ap.parse_args(argv)
    if a.needed:
        if len(a.needed) < 2:
            ap.error("--needed takes BASE and at least one TIP")
        try:
            hits = needed_for_merge(a.needed[0], a.needed[1:])
        except Unsure as e:
            say(f"needed: cannot tell ({e})")
            return 2
        if not hits:
            say("needed: no (the range touches nothing the Vulkan build or its test programs compile)")
            return 10
        say(f"needed: yes ({len(hits)} paths: {', '.join(hits[:6])}{' ...' if len(hits) > 6 else ''})")
        return 0
    njobs = max(1, min(a.j, jobs.PC_JOBS))
    start = time.monotonic()
    findings = Findings()
    named, marked, missing = census()
    tests = test_files()
    say(f"census: {len(named)} programs named by {len(tests)} test files with WITH_VULKAN / MML_VK_TEST, tools/pc/vk_*.sh and "
        f"the Makefile; {len(marked)} programs in tests/ use the renderer; {len(set(named) | set(marked))} in all")
    if a.list:
        for name in sorted(set(named) | set(marked)):
            print(f"  {name}: {', '.join(named.get(name, ['(marked only)']))}")
        return 0
    if not tests or not named:
        findings.add("census: no Vulkan test file or no program found: the rule reads nothing")
    judge_test_files(tests, findings)
    times = {}
    sdk = kit(findings, njobs) if not findings.items else None      # a census finding: red before any kit or build
    times["kit"] = time.monotonic() - start
    compiled = shaders = done = 0
    if sdk is not None and not findings.items and (a.keep or set_aside(findings)):
        t0 = time.monotonic()
        run([PY, "tools/pc/functest_mjs.py", "--prepare-checkout"], findings, "prepare-checkout")
        if not findings.items:
            compiled, shaders = build(findings, njobs)
        times["build"] = time.monotonic() - t0
        if not findings.items:
            t0 = time.monotonic()
            work = ROOT / BUILD / "vk-compile"
            shutil.rmtree(work, ignore_errors=True)
            work.mkdir(parents=True)
            records = pytest_programs(findings, work, tests)
            records += script_programs(findings, sdk)
            records += make_programs(findings)
            done = judge(named, marked, missing, records, findings)
            times["programs"] = time.monotonic() - t0
        if not a.keep:
            t0 = time.monotonic()
            put_back(findings)
            times["restore"] = time.monotonic() - t0
    spent = ", ".join(f"{k} {v:.0f} s" for k, v in times.items())
    if findings.items:
        say(f"FAIL ({len(findings.items)} findings; {spent})")
        return 1
    say(f"PASS ({done} programs, {compiled} sources, {shaders} shaders; {spent}; {time.monotonic() - start:.0f} s in all)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
