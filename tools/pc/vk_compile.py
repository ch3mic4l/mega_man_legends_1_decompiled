#!/usr/bin/env python3
"""Compile everything only the Vulkan and FSR builds compile; run nothing (m7-gatevk20a, m7-gatevk20afix1; `make pc-vk-compile`,
the gate's step `vk compile`).

    .venv/bin/python tools/pc/vk_compile.py [-j N] [--keep] [--list]
    .venv/bin/python tools/pc/vk_compile.py --needed BASE TIP [TIP...]

Without MML_VK=1 the files of src/pc/gpu/vk/ are empty translation units and every test that needs a Vulkan driver is
skipped, so a merge could break the whole renderer and stay green (mml1-2.0 at e1ccf0837a: a test program that did not
compile). This step needs no driver, no card and no disc data. In order:

  kit       the pinned kit (tools/pc/vk_sdk.py): the folder as it is when complete; else a kept kit (vk_sdk.py restore: the
            folder MML_VK_KIT names, or $GAME_WORK/$MML_VK_KIT_NAME in a job that had it staged; checked against the
            lock's pins and its own checksums); else download and build
            (`make pc-vk-sdk`). None of the three: FAIL in one sentence, never a skip.
            Then AMD's FSR kit in the same way (tools/pc/fsr_sdk.py, tools/pc/fsr_kept.py; MML_FSR_KIT, MML_FSR_KIT_NAME).
  build     MML_VK=1 tools/pc/configure_pc.py, then ninja: build/pc/pc_game, pc_gpuvkcmp, libpcsdl.a, libpcrt.a and every
            shader header. Each file of src/pc/gpu/vk/shaders/ must have its header.
  programs  the C programs of the Vulkan tests, each compiled by ITS TEST'S OWN build function (no second list of flags):
            pytest runs the test files under tools/pc/vk_compile_plugin.py, which starts compilers and nothing else. The
            programs of the shell scripts and of the Makefile are compiled by the script's own function (`build_depth`, `build_reactive`, `build_scale`,
            `compile` with its `flags=`: the function's text is taken from the script and called) and by the recipe line
            `make -n pc-vk-test` prints.
  fsr       MML_VK=1 MML_FSR=1 tools/pc/configure_pc.py in the same build/pc, then the same targets and the kit's library for
            the link (tools/pc/fsr_link.py compares its Vulkan calls with ffx_loader.c's), and tools/pc/fsr_link_test.cpp by the
            Makefile's own line. The sources are counted here, over both builds, against the tree: each *.c of
            src/pc/gpu/vk/ and src/pc/gpuvk/, and each *.c of src/ whose text names Vulkan or MML_FSR, must be an input of
            what was built (`ninja -t inputs`) or stand in NOT_COMPILED, whose files are printed on every run and named in the
            result line; anything else FAILS, and so does an entry of NOT_COMPILED that is gone or compiled.
  inputs    every file of the checkout that the step's compilers and Python really read (gcc's own list, ninja's, the
            modules it loaded and files it opened) must be one whose change would bring the step; one that is not FAILS (tools/pc/vk_inputs.py).
  names     every external name `nm` finds in the renderer's objects and in AMD's archive must be one that the selection reads from the
            text (renderer_names, NAME_FAMILY): game C that takes such a name breaks this link and no other, so it brings the step.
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
            build/pc without a record, removes that and moves the first back. A run that was cut leaves the folder aside: the next run puts it
            back first. What a script's function compiles into build/ itself is removed too, unless it was there before.
            `--keep` builds in build/pc as it is and leaves the Vulkan build there.

When the step is needed (the gate, tools/mjs/gate.py, and the merge check, tools/orch/mjs_checks.sh, ask; otherwise they
have no such step and spend no time): a changed path of the range is one of
  STATIC    src/pc/**, tools/pc/configure_pc.py, tools/pc/vk_*, tools/pc/fsr_*, tools/pc/fsr/**, tests/vk_*, pytest.ini, the
            Makefile, tools/tools.lock, the tables under config/ that the configure step and the link read, the two submodules
            and the picture the game is built from
  census    at either end of the range (so a deleted file counts too): a program of the census or a test file whose build
            function the step calls; every file those programs, the renderer's sources and the sources the tests name
            include, however deep; every module those tests and the configure step import; every file that a test, a helper
            it imports, the configure step or this step names in a string (vk_inputs.closure); every file of the game's own C and
            headers and every config/symbols.* that holds an external name of the renderer (renderer_names). Where that cannot be listed
            (`#include MACRO`, a Python file that does not parse) every candidate path counts. The census
            of a revision is taken from `git archive` of it.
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
import fsr_kept  # noqa: E402
import fsr_sdk  # noqa: E402
import jobs  # noqa: E402
import vk_inputs  # noqa: E402
import vk_sdk  # noqa: E402

PY = ".venv/bin/python"
BUILD = "build/pc"
TARGETS = [f"{BUILD}/pc_game", f"{BUILD}/pc_gpuvkcmp", f"{BUILD}/libpcsdl.a", f"{BUILD}/libpcrt.a"]
SOURCE_DIRS = ("src/pc/gpu/vk", "src/pc/gpuvk")
SHADER_DIR = "src/pc/gpu/vk/shaders"
FSR_LIBRARY = f"{BUILD}/fsr/{fsr_sdk.LIB_NAME}"
NAMES_VULKAN = re.compile(r"vulkan|\bMML_FSR\b", re.I)      # a *.c of src/ with this in its text is the renderer's business
# a *.c of the renderer that this step does not compile, and why: printed on every run and in the result line
NOT_COMPILED = {
    "src/pc/win/vk_loader_win.c": "only the Windows build compiles it (the Windows gate's work)",
}
PROGRAM = re.compile(r"tests/((?:pc|vk)_\w+\.c)\b")
TEST_MARK = re.compile(r"\b(?:WITH_VULKAN|MML_VK_TEST)\b")
MARK = re.compile(r'\bMML_VK\b|\bWITH_VULKAN\b|#\s*include\s*[<"][^>"\n]*(?:vulkan/|gpu_vk|vk_device|vk_backend|present\.h|video_vk)')
ASIDE = f"{BUILD}.vk-compile-aside"     # where the ordinary build/pc waits while the step builds (set_aside, put_back)
NINJA_STATE = (".ninja_log", ".ninja_deps")
KIT_ENV = "MML_VK_KIT"              # a kept kit's folder
KIT_NAME_ENV = "MML_VK_KIT_NAME"    # its name, staged into the job's folder $GAME_WORK
FSR_KIT_ENV = "MML_FSR_KIT"         # the same for AMD's kit (tools/pc/fsr_kept.py)
FSR_KIT_NAME_ENV = "MML_FSR_KIT_NAME"
# the shell scripts' own compile functions: (script, the lines that set what the function reads, the function, its call)
SCRIPTS = (
    ("tools/pc/vk_scale.sh", (), "build_scale", "build_scale"),
    ("tools/pc/vk_speed.sh", ("flags",), "compile", "compile src/pc/gpu/vk/gpu_vk.c vk-compile-speed"),
    ("tools/pc/vk_depth.sh", (), "build_depth", "build_depth"),
    ("tools/pc/vk_velocity.sh", (), "build_velocity", "build_velocity"),
    ("tools/pc/vk_reactive.sh", (), "build_reactive", "build_reactive"),
)
MAKE_PROGRAMS = (("pc-vk-test", "tests/vk_prim.c"), ("pc-vk-jitter", "tests/vk_jitter.c"))
FSR_PROGRAMS = (("pc-fsr-link-test", "tools/pc/fsr_link_test.cpp"), ("pc-fsr-reactive", "tools/pc/reactive_upscale.cpp"),
                ("pc-fsr-jitter-replay", "tools/pc/jitter_replay.cpp"))     # linked against the MML_FSR=1 build
# The test files whose build functions the step calls, written out here: the rule `named` reads the tree, so a test file that
# is deleted (or loses its mark) would take its programs out of the census with it and the step would stay green. The files
# the rule finds must be exactly these: one more or one less FAILS (a new Vulkan test file gets its line here in its commit).
TEST_FILES = (
    "tests/test_gfx_rows_live.py",
    "tests/test_options_live.py",
    "tests/test_pc_backdrop.py",
    "tests/test_pc_between.py",
    "tests/test_pc_flickcap.py",
    "tests/test_pc_framelist.py",
    "tests/test_pc_motion.py",
    "tests/test_pc_glyph_draw.py",
    "tests/test_pc_gpuselect.py",
    "tests/test_pc_overlay.py",
    "tests/test_pc_precise.py",
    "tests/test_pc_scaleplay.py",
    "tests/test_pc_smoothedges.py",
    "tests/test_pc_steady.py",
    "tests/test_pc_vkpresent.py",
    "tests/test_renderall.py",
    "tests/test_title_mouse.py",
    "tests/test_vk_live_programs.py",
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
    readers += sorted((root / "tools/pc").glob("vk_*.sh")) + [p for p in [root / "Makefile"] if p.is_file()]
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

STATIC = re.compile(r"src/pc/.+|tools/pc/configure_pc\.py|tools/pc/(?:vk|fsr)_[^/]+|tools/pc/fsr/.+|tests/vk_[^/]+|pytest\.ini|Makefile"
                    r"|tools/tools\.lock|config/(?:compilers|overlays\.us|pc_version|splat\.us\.main|units\.us)\.yaml|config/link_aliases\.us\.txt"
                    r"|docs/images/banner\.jpg|tools/(?:imgui|libchdr)|\.gitmodules"
                    r"|tools/mjs/Containerfile|tools/mjs/entry\.sh|requirements\.txt")      # the job image: its compilers and Python packages
SUBMODULE = re.compile(r"(tools/(?:imgui|libchdr))/.+")         # a file of one is in a range only as its folder (the pin)
# The game's own C, unless the renderer's rules name it: both builds give it the same command as the ordinary build (the switches
# add flags to src/pc/gpu/vk/ and src/pc/gpuvk/ only), so `make pc` answers for it, in the merge check too.
GAME_C = re.compile(r"src/(?!pc/).+")
# An external name of the renderer: one of these families (made by a macro, the shader compiler or AMD's kit) or one that a line of
# its C defines. `main` is each program's own.
NAME_FAMILY = re.compile(r"mml_ffx_\w+|(?:g_)?ffx\w+|fsr[23]\w+|vk[A-Z]\w*|\w+_spv")
DEFINES = re.compile(r"^(?!(?:static|typedef|extern)\b)[A-Za-z_][\w \t*]*?\b(\w+)[ \t]*[(\[=;,]", re.M)
# the only other paths a census can name: what a C or Python file of these folders is or includes, and the game's symbol files
CANDIDATE = re.compile(r"(?:tests|tools|src|include|config)/(?:[^/]+/)*[^/]+(?<!\.md)|[^/]+\.py")
ARCHIVED = re.compile("|".join((*vk_inputs.TREES, "Makefile", r"[^/]+\.py")))         # the names at a revision's top that a census reads
# the Python the step runs, besides the test files: its imports count (the step itself, the configure step, pytest's conftest)
PYTHON_ROOTS = ("tests/conftest.py", "tools/pc/configure_pc.py", "tools/pc/vk_compile.py", "tools/pc/vk_compile_plugin.py")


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
    """Every path the census of the tree ROOT gives: its programs, the test files that build them, and all that those and the
    renderer's sources read (vk_inputs.closure). Raises vk_inputs.Opaque when that cannot be listed."""
    root = Path(root)
    named, marked, _missing = census(root)
    tests = test_files(root)
    readers = tests + [p.relative_to(root).as_posix() for p in sorted((root / "tools/pc").glob("vk_*.sh"))]
    sources = {s for r in readers for s in vk_inputs.FILE_NAME.findall((root / r).read_text(errors="replace"))}
    sources |= set(renderer_sources(root)) | {program for _target, program in FSR_PROGRAMS}
    programs = set(named) | set(marked)
    return programs | set(tests) | name_takers(root) | vk_inputs.closure(root, programs | sources, set(tests) | set(PYTHON_ROOTS))


def renderer_names(root):
    """The names that the C of SOURCE_DIRS defines at the start of a line, `main` left out (judge_names proves them with nm)."""
    return {n for d in SOURCE_DIRS for q in (Path(root) / d).rglob("*.c") for n in DEFINES.findall(q.read_text(errors="replace"))} - {"main"}


def name_takers(root):
    """The files of the game's own C, headers and symbol files (src/ outside src/pc/, include/, config/symbols.*) that hold an
    external name of the renderer. Without MML_VK=1 most of those names are absent, so the ordinary build does not answer for such a
    file: tools/pc/closure.py refuses a game function or variable that libpcrt.a defines too."""
    root = Path(root)
    names, out = renderer_names(root), set()
    for top, form in (("src", "*"), ("include", "*"), ("config", "symbols.*")):
        for q in (root / top).rglob(form):
            rel = q.relative_to(root).as_posix()
            if rel.startswith("src/pc/") or not q.is_file():
                continue
            if any(w in names or NAME_FAMILY.fullmatch(w) for w in set(re.findall(r"\w+", q.read_text(errors="replace")))):
                out.add(rel)
    return out


def renderer_sources(root):
    """Every *.c of SOURCE_DIRS, and every *.c of src/ whose text names Vulkan or MML_FSR."""
    root = Path(root)
    out = {q for d in SOURCE_DIRS for q in (root / d).rglob("*.c")}
    out |= {q for q in (root / "src").rglob("*.c") if NAMES_VULKAN.search(q.read_text(errors="replace"))}
    return sorted(q.relative_to(root).as_posix() for q in out)


def census_at(rev, cwd=ROOT):
    """census_paths of the revision REV, from `git archive` (both ends of the pipe have their status collected)."""
    with tempfile.TemporaryDirectory(prefix="vk-census-") as tmp:
        have = [n for n in git_out(["ls-tree", "--name-only", "-z", rev], cwd).split("\0") if ARCHIVED.fullmatch(n)]
        if "tests" not in have:
            raise Unsure(f"the tree of {rev} holds no tests/")
        try:
            archive = subprocess.Popen(["git", "archive", "--format=tar", rev, "--", *have], cwd=cwd, stdout=subprocess.PIPE,
                                       stderr=subprocess.PIPE)
            unpack = subprocess.run(["tar", "-x", "-C", tmp], stdin=archive.stdout, capture_output=True)
            archive.stdout.close()
            err = archive.stderr.read().decode(errors="replace")
            status = archive.wait()
        except OSError as e:
            raise Unsure(f"git archive could not be started ({e})")
        if status != 0 or unpack.returncode != 0:
            raise Unsure(f"the tree of {rev} cannot be read (git archive {status}, tar {unpack.returncode}): {err.strip()[:200]}")
        try:
            return census_paths(tmp)
        except OSError as e:
            raise Unsure(f"the tree of {rev} cannot be read ({e})")


def touched(files, revs, cwd=ROOT, at=None):
    """The paths of FILES that make the step needed (sorted; empty: not needed). REVS: the ends whose census counts; read
    only when a path of FILES could be in one. Unsure when one cannot be read."""
    files = sorted(set(files))
    hits = {p for p in files if STATIC.fullmatch(p)}
    maybe = [p for p in files if p not in hits and CANDIDATE.fullmatch(p)]
    if maybe:
        paths = set()
        for rev in dict.fromkeys(revs):
            try:
                paths |= (at or census_at)(rev, cwd)
            except vk_inputs.Opaque as e:
                print(f"vk-compile: needed: the inputs at {rev[:12]} cannot be listed ({e}): every changed source counts",
                      file=sys.stderr)
                paths |= set(maybe)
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

def kept_folder(env, folder_env, name_env, form, tried):
    """The kept kit the environment names: a folder, or a name that tools/mjs/run.py (--vk-kit, --fsr-kit) staged into the job's
    folder; None, with the reason in TRIED when a name fits no kit of this job."""
    if env.get(folder_env):
        return env[folder_env]
    name = env.get(name_env)
    if name and form.fullmatch(name) and env.get("GAME_WORK"):
        return str(Path(env["GAME_WORK"]) / name)
    if name:
        tried.append(f"{name_env}={name} names no kept kit of this job (GAME_WORK={env.get('GAME_WORK', '')})")
    return None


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
    kept = kept_folder(env, KIT_ENV, KIT_NAME_ENV, vk_sdk.KEPT_NAME, tried)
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


def fsr_kit(findings, njobs, sdk, env=None):
    """AMD's kit folder, complete for this checkout, or None with ONE finding that says what was tried. SDK: the Vulkan kit's."""
    env = os.environ if env is None else env
    try:
        ident = fsr_kept.this_identity()
        dest = fsr_sdk.sdk_dir(ident["key"], env=env, root=ROOT)
        if not fsr_sdk.missing(dest, ident, fsr_kept.TARGET):
            say(f"fsr kit: complete in {dest}")
            return dest
    except (vk_sdk.Problem, OSError) as e:
        findings.add(f"fsr kit: {e}")
        return None
    tried = []
    kept = kept_folder(env, FSR_KIT_ENV, FSR_KIT_NAME_ENV, fsr_kept.NAME, tried)
    if kept:
        try:
            fsr_kept.restore(Path(kept), dest, ident)
            say(f"fsr kit: restored from the kept kit {kept}")
            return dest
        except (vk_sdk.Problem, OSError) as e:
            tried.append(f"the kept kit {kept} was refused ({e})")
    elif not tried:
        tried.append(f"no kept kit ({FSR_KIT_ENV} and {FSR_KIT_NAME_ENV} are not set)")
    start = time.monotonic()
    try:
        fsr_kept.build(dest, sdk, ident, njobs)
        lacks = fsr_sdk.missing(dest, ident, fsr_kept.TARGET)
    except (vk_sdk.Problem, OSError) as e:
        text = str(e).splitlines()
        tried.append(f"download and build failed ({text[0]})")
        findings.add("fsr kit: no FSR kit: " + "; ".join(tried) + "".join("\n" + line for line in text[1:][-20:]))
        return None
    if lacks:
        findings.add(f"fsr kit: {dest} is incomplete after its build: {'; '.join(lacks)}")
        return None
    say(f"fsr kit: downloaded and built in {time.monotonic() - start:.0f} s ({'; '.join(tried)})")
    return dest


# ----------------------------------------------------------------------------------------------------------------- build

def ninja(args, findings, what, njobs=None):
    argv = ["ninja", "-f", f"{BUILD}/build.ninja"] + ([f"-j{njobs}"] if njobs else []) + list(args)
    return run(argv, findings, what)


def configured(findings, what, env, read):
    """tools/pc/configure_pc.py, under vk_inputs.py: the files of the checkout it loads and opens go into READ. False with a finding."""
    with tempfile.TemporaryDirectory(prefix="vk-configure-") as tmp:
        listed = Path(tmp) / "read.json"
        p = run([PY, "tools/pc/vk_inputs.py", str(listed), "tools/pc/configure_pc.py"], findings, what, env=env)
        if p is None or p.returncode != 0:
            return False
        try:
            files = json.loads(listed.read_text())
        except (OSError, ValueError) as e:
            findings.add(f"inputs: the list of what the configure step read cannot be read ({e})")
            return False
    mine = [rel for f in files if (rel := vk_inputs.in_checkout(f, ROOT))]
    if "tools/pc/configure_pc.py" not in mine:
        findings.add("inputs: the list of what the configure step read does not name the script itself")
        return False
    read.update(dict.fromkeys(mine, what))
    return True


def configure_and_build(findings, njobs, what, extra, read, **switches):
    """Configure with the SWITCHES, build TARGETS, every shader header and EXTRA. Returns (the inputs of all that, how many
    shaders), or None with a finding. What was read goes into READ ({file: who read it})."""
    env = {k: v for k, v in os.environ.items() if k not in ("MML_VK", "MML_FSR")} | switches
    given = " ".join(f"{k}={v}" for k, v in switches.items())
    if not configured(findings, f"configure ({given})", env, read):
        return None
    p = ninja(["-t", "targets", "all"], findings, "ninja -t targets")
    if p is None or p.returncode != 0:
        return None
    headers = sorted(m.group(1) for m in re.finditer(rf"^({re.escape(BUILD)}/vk/[^:\s]+\.spv\.h):", p.stdout, re.M))
    shaders = sorted(q.name for q in (ROOT / SHADER_DIR).iterdir() if q.is_file())
    want = {f"{BUILD}/vk/{s.replace('.', '_')}.spv.h": s for s in shaders}
    for h, s in sorted(want.items()):
        if h not in headers:
            findings.add(f"shader {SHADER_DIR}/{s} has no build edge ({h}): tools/pc/configure_pc.py does not compile it")
    if not shaders:
        findings.add(f"no shader in {SHADER_DIR}")
    targets = TARGETS + list(extra)
    p = ninja(["-k", "0"] + targets + headers, findings, f"ninja ({what})", njobs)
    if p is None or p.returncode != 0:
        return None
    p = ninja(["-t", "inputs"] + targets, findings, "ninja -t inputs")
    if p is None or p.returncode != 0:
        return None
    for t in targets + sorted(want):
        if not (ROOT / t).is_file():
            findings.add(f"{t} is missing after the build")
    inputs = set(p.stdout.split())
    read.update({rel: what for f in inputs if (rel := vk_inputs.in_checkout(f, ROOT)) and (ROOT / rel).is_file()})
    return inputs, len(shaders)


def build(findings, njobs, read):
    """The MML_VK=1 build: its inputs and how many shaders, or None."""
    return configure_and_build(findings, njobs, "the Vulkan build", (), read, MML_VK="1")


def build_fsr(findings, njobs, read):
    """The MML_VK=1 MML_FSR=1 build, in the same folder: only what those switches change is compiled again."""
    return configure_and_build(findings, njobs, "the FSR build", (FSR_LIBRARY,), read, MML_VK="1", MML_FSR="1")


def judge_sources(findings, built):
    """Every source of the renderer is an input of what was built, or stands in NOT_COMPILED. Returns how many were compiled."""
    sources = renderer_sources(ROOT)
    if not any(s.startswith(d + "/") for s in sources for d in SOURCE_DIRS):
        findings.add(f"no source in {' or '.join(SOURCE_DIRS)}")
    for s in sources:
        if s not in built and s not in NOT_COMPILED:
            findings.add(f"source {s} is no input of the Vulkan or the FSR build: the step does not compile it")
    for s, why in NOT_COMPILED.items():
        if s in built or not (ROOT / s).is_file():
            findings.add(f"NOT_COMPILED names {s}, which is {'compiled' if s in built else 'gone'}: remove the entry")
        else:
            say(f"NOT compiled: {s}: {why}")
    return sum(1 for s in sources if s in built)


# --------------------------------------------------------------------------------------------------------------- inputs

def renderer_deps(findings, read, whole=True):
    """Adds to READ ({file: who read it}) what ninja recorded for the renderer's objects. WHOLE (after both builds): each source of
    the renderer must have a record. A stale record of the renderer is a finding; one of an object this step does not build (left
    by an earlier build, with --keep) is nobody's. Returns the objects of SOURCE_DIRS."""
    p = ninja(["-t", "deps"], findings, "ninja -t deps")
    if p is None or p.returncode != 0:
        return []
    try:
        deps, stale = vk_inputs.ninja_deps(p.stdout)
    except ValueError as e:
        findings.add(f"inputs: `ninja -t deps` cannot be read ({e})")
        return []
    renderer = renderer_sources(ROOT)
    for o, inputs in stale.items():
        if inputs[:1] and inputs[0] in renderer:
            findings.add(f"inputs: ninja's record of {o} ({inputs[0]}) is stale")
    for source in renderer:
        objects = [o for o, inputs in deps.items() if source in inputs[:1]]
        if whole and not objects and source not in NOT_COMPILED:
            findings.add(f"inputs: ninja has no record of what {source} includes")
        for o in objects:
            read.update({rel: source for path in deps[o] if (rel := vk_inputs.in_checkout(path, ROOT))})
    return sorted(o for o, inputs in deps.items() if inputs and inputs[0].startswith(tuple(d + "/" for d in SOURCE_DIRS)))


def judge_names(findings, objects):
    """Each external name that nm finds in OBJECTS and in AMD's archive is one name_takers() looks for (C++ names, `_Z...`, cannot be
    game C's). Returns how many there are."""
    names, known = set(), renderer_names(ROOT)
    for path in [*objects, FSR_LIBRARY]:
        p = run(["nm", "-g", "--defined-only", "--format=just-symbols", path], findings, f"names: nm {path}")
        if p is None or p.returncode != 0:
            return 0
        names |= {w for line in p.stdout.splitlines() if (w := line.strip()) and re.fullmatch(r"\w+", w) and not w.startswith("_Z")}
    if not objects or not names:
        findings.add("names: no object or no external name of the renderer was found")
    for n in sorted(names - known - {"main"}):
        if not NAME_FAMILY.fullmatch(n):
            findings.add(f"names: the renderer defines {n}, and game C that took the name would not bring this step: add its form to "
                         f"NAME_FAMILY or DEFINES (tools/pc/vk_compile.py)")
    return len(names)


def program_deps(findings, path, programs, read):
    """Adds to READ what the compilers of the programs wrote to PATH (DEPENDENCIES_OUTPUT); each of PROGRAMS must be in it."""
    try:
        rules = vk_inputs.make_rules(Path(path).read_text())
    except (OSError, ValueError) as e:
        findings.add(f"inputs: the compilers' list {path} cannot be read ({e})")
        return
    firsts = set()
    for _target, inputs in rules:
        source = vk_inputs.in_checkout(inputs[0], ROOT) if inputs else None
        firsts.add(source)
        read.update({rel: source or inputs[0] for p in inputs if (rel := vk_inputs.in_checkout(p, ROOT))})
    for name in sorted(set(programs) - firsts):
        findings.add(f"inputs: the compilers' list has no entry of {name}, which was compiled")


def judge_inputs(findings, read):
    """Every file READ names brings the step when it changes (touched() for this tree). Returns how many there are."""
    if not read:
        findings.add("inputs: no input was recorded")
    try:
        paths = census_paths(ROOT)
    except vk_inputs.Opaque as e:
        say(f"inputs: {e}: every changed source brings the step")
        return len(read)
    renderer = set(renderer_sources(ROOT))

    def selects(f):
        f = m.group(1) if (m := SUBMODULE.fullmatch(f)) else f
        return STATIC.fullmatch(f) or (CANDIDATE.fullmatch(f) and f in paths) or (GAME_C.fullmatch(f) and f not in renderer)
    for f, who in vk_inputs.unselected(read, selects).items():
        findings.add(f"inputs: {f} was read for {who}, and a change of it would not bring this step: the selection "
                     f"(tools/pc/vk_compile.py census_paths, tools/pc/vk_inputs.py) misses it")
    return len(read)


# -------------------------------------------------------------------------------------------------------------- programs

def read_log(path, findings):
    """The plugin's records, or [] with a finding when the log is missing, cut or unreadable."""
    try:
        records = [json.loads(line) for line in Path(path).read_text().splitlines() if line.strip()]
    except (OSError, ValueError) as e:
        findings.add(f"programs: the compile log {path} cannot be read ({e})")
        return []
    for r in records:
        if not isinstance(r, dict) or r.get("kind") not in ("compile", "variant", "other", "collect-error", "test-failed", "modules", "opened", "end"):
            findings.add(f"programs: a record of {path} is of no known kind: {str(r)[:200]}")
            return []
    if not records or records[-1]["kind"] != "end":
        findings.add(f"programs: the compile log {path} has no end record: pytest did not finish")
        return []
    return records


def pytest_programs(findings, work, tests, read):
    """Runs the Vulkan test files under the plugin. Returns the compile records (kind compile); the modules Python loaded go into READ."""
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
    modules = [m for r in records if r["kind"] == "modules" for m in r["argv"]]
    if not modules:
        findings.add("inputs: the plugin recorded no loaded module")
    opened = [m for r in records if r["kind"] == "opened" for m in r["argv"]]
    read.update({rel: "the tests' Python" for m in modules + opened if (rel := vk_inputs.in_checkout(m, ROOT))})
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
    build = Path(root) / "build"
    before = set(os.listdir(build)) if build.is_dir() else set()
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
            words = line.split()
            records.append({"kind": "compile", "argv": ["cc", *words], "cwd": str(root), "test": script,
                            "rc": p.returncode, "err": ""})
            # beside build/pc nothing stays: the merge check takes what lies in build/ for products (tools/orch/merge_parts.py)
            for out in (Path(root) / b for a, b in zip(words, words[1:]) if a == "-o"):
                if out.parent == build and out.name not in before:
                    out.unlink(missing_ok=True)
    return records


def make_programs(findings, root=ROOT, programs=MAKE_PROGRAMS):
    """Compiles the Makefile's programs with the recipe lines `make -n TARGET` prints."""
    records = []
    for target, program in programs:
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
        for name in NINJA_STATE:        # after the mark, so a cut finds them in ASIDE: the ordinary build's records name
            (ROOT / name).unlink(missing_ok=True)       # objects that are not there now, which ninja calls stale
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
    if sdk is not None:
        fsr_kit(findings, njobs, sdk)
    times["kits"] = time.monotonic() - start
    compiled = shaders = done = inputs = 0
    if sdk is not None and not findings.items and (a.keep or set_aside(findings)):
        try:
            compiled, shaders, done, inputs = compile_all(findings, njobs, sdk, (named, marked, missing), tests, times)
        finally:
            if not a.keep:
                t0 = time.monotonic()
                put_back(findings)
                times["restore"] = time.monotonic() - t0
    spent = ", ".join(f"{k} {v:.0f} s" for k, v in times.items())
    left = "NOT compiled: " + ", ".join(sorted(NOT_COMPILED))
    if findings.items:
        say(f"FAIL ({len(findings.items)} findings; {spent}; {left})")
        return 1
    say(f"PASS ({done} programs, {compiled} sources, {shaders} shaders, {inputs} inputs; {spent}; "
        f"{time.monotonic() - start:.0f} s in all; {left})")
    return 0


def compile_all(findings, njobs, sdk, found, tests, times):
    """Everything between set_aside and put_back: the Vulkan build, its programs, the FSR build, the counts. A part with a
    finding ends it. Returns (sources, shaders, programs, inputs)."""
    named, marked, missing = found
    read = {}
    t0 = time.monotonic()
    run([PY, "tools/pc/functest_mjs.py", "--prepare-checkout"], findings, "prepare-checkout")
    vk = build(findings, njobs, read) if not findings.items else None
    if vk is not None:
        renderer_deps(findings, read, whole=False)      # the second build replaces the records of what it compiles again
    times["build"] = time.monotonic() - t0
    if vk is None or findings.items:
        return 0, 0, 0, 0
    t0 = time.monotonic()
    work = ROOT / BUILD / "vk-compile"
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    deps = work / "deps.txt"
    os.environ["DEPENDENCIES_OUTPUT"] = str(deps)       # gcc adds each program's own list to it, whatever flags its test gives
    try:
        records = pytest_programs(findings, work, tests, read) + script_programs(findings, sdk) + make_programs(findings)
        done = judge(named, marked, missing, records, findings)
        times["programs"] = time.monotonic() - t0
        if findings.items:
            return 0, vk[1], done, 0
        t0 = time.monotonic()
        del os.environ["DEPENDENCIES_OUTPUT"]           # ninja's own edges have their depfiles
        fsr = build_fsr(findings, njobs, read)
        if fsr is not None:
            os.environ["DEPENDENCIES_OUTPUT"] = str(deps)
            make_programs(findings, programs=FSR_PROGRAMS)
    finally:
        os.environ.pop("DEPENDENCIES_OUTPUT", None)
    times["fsr"] = time.monotonic() - t0
    if fsr is None or findings.items:
        return 0, vk[1], done, 0
    compiled = judge_sources(findings, vk[0] | fsr[0])
    judge_names(findings, renderer_deps(findings, read))
    program_deps(findings, deps, {*named, *marked, *(program for _target, program in FSR_PROGRAMS)}, read)
    return compiled, vk[1], done, judge_inputs(findings, read)


if __name__ == "__main__":
    sys.exit(main())
