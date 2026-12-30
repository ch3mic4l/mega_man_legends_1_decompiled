#!/usr/bin/env python3
"""Compile and link the Windows PC port with MML_VK=1; run nothing on Windows (m7-wingate20a; `make pc-win-compile`,
the gate's step `windows build` and the merge check's `make pc-win-compile`).

    .venv/bin/python tools/pc/win/win_compile.py [-j N] [--keep] [--release-only]
    .venv/bin/python tools/pc/win/win_compile.py --needed BASE TIP [TIP...]

No other gate or merge check builds the Windows program (m7-rel20dry: a MinGW <io.h> `tell` clash broke Windows
since the 60 FPS work while Linux stayed green). In order:

  prereq    build/us/main.elf, objdiff.json and the pinned SDL3 source (bin/.sdl3-src.sha256, bin/sdl3-src) exist.
  kits      Vulkan kit (tools/pc/vk_compile.kit: existing folder, kept kit via MML_VK_KIT / $GAME_WORK/$MML_VK_KIT_NAME,
            or download & build; never a silent pass); MinGW-w64 kit (explicit MML_MINGW validated strictly, else
            bin/mingw-w64 from tools-bin, else cached install, else tools/pc/win/mingw_install.sh; missing or broken
            is FAIL, never a skip).
  build     MML_VK=1 tools/pc/win/configure_win.py (under vk_inputs.py to record every checkout file read), then
            ninja -f build/win/build.ninja all (or `libs build/win/release/pc_game.exe` with --release-only).
  verify    Every built program (release/pc_game.exe, pc_game.exe and pc_vkpresenttest.exe among them for `all`):
            non-empty PE x86-64 image (MinGW objdump -f), clean import table with kernel32.dll and only Windows
            system DLLs (never vulkan-1.dll or MinGW runtime DLLs), no .dll beside any program, and whole binary
            (`tools/pc/dist.py --check-whole`).
  inputs    Every checkout file read by configure_win.py, `ninja -t inputs` and `ninja -t deps` must be matched by
            this module's selection (`touched()`): any unguarded input FAILS.
  cleanup   Removes build/win unless `--keep` is set, so `merge_parts.py --products` sees no leftover Windows files.

`--needed BASE TIP...` answers for a merge: per TIP, what either side changed since `git merge-base BASE TIP`.
Exit 0 and the matching paths: needed; exit 10: not needed; exit 2: cannot tell (unreadable revision or tree).
Last line `win-compile: PASS (...)` (exit 0) or `win-compile: FAIL (N findings)` (exit 1); 2 on usage error.
"""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import jobs  # noqa: E402
import vk_compile  # noqa: E402
import vk_inputs  # noqa: E402

PY = ".venv/bin/python"
BUILD = "build/win"
TRIPLE = "x86_64-w64-mingw32"
REQUIRED_MINGW_TOOLS = ("gcc", "g++", "ar", "ranlib", "nm", "objdump", "objcopy", "ld", "windres")
SYSTEM_DLLS = frozenset({
    "advapi32", "dbghelp", "gdi32", "imm32", "kernel32", "msvcrt",
    "ole32", "oleaut32", "setupapi", "shell32", "user32", "version", "winmm",
})
REQUIRED_ALL_PROGRAMS = (
    f"{BUILD}/release/pc_game.exe",
    f"{BUILD}/pc_game.exe",
    f"{BUILD}/pc_vkpresenttest.exe",
)
RELEASE_PROGRAM = f"{BUILD}/release/pc_game.exe"

# True list of checkout files the Windows build reads (verified on every run by judge_inputs):
STATIC = re.compile(
    r"src/(?!logo/).+|include/.+|Makefile|configure\.py|tools/tools\.lock"
    r"|tools/pc/win/.+|tools/pc/(?:configure_pc|vk_sdk|vk_inputs|jobs|version20|pc_check"
    r"|build_libchdr|build_sdl3|closure|embed_file|gen_syms|ovl_link|redux_fncov|dist|vk_compile|fsr_kept|fsr_sdk)\.py"
    r"|tools/(?:ovl_symbols|progress|ninja_syntax|branches)\.py"
    r"|config/(?:compilers|overlays\.us|pc_version|splat\.us\.main|units\.us)\.yaml"
    r"|config/link_aliases\.us\.txt|config/symbols\.us\.(?!logo).+"
    r"|tests/pc_vkpresent\.c|docs/images/banner\.jpg"
    r"|tools/(?:imgui|libchdr)|\.gitmodules"
    r"|tools/mjs/(?:Containerfile|entry\.sh|game/entry\.sh|game_pins\.json)|requirements\.txt"
)
SUBMODULE = re.compile(r"(tools/(?:imgui|libchdr))/.+")
CANDIDATE = re.compile(r"(?:tests|tools|config)/(?:[^/]+/)*[^/]+(?<!\.md)|[^/]+\.py")
ARCHIVED = re.compile("|".join((*vk_inputs.TREES, "Makefile", r"[^/]+\.py")))
PYTHON_ROOTS = ("tools/pc/win/configure_win.py", "tools/pc/win/win_compile.py", "tools/pc/configure_pc.py")


class Findings:
    def __init__(self):
        self.items = []

    def add(self, text):
        self.items.append(text)
        print(f"win-compile: FAIL: {text}", flush=True)


class Unsure(Exception):
    """A revision or tree that cannot be read: whoever asks fails closed (runs the step or fails)."""


def say(text):
    print(f"win-compile: {text}", flush=True)


def tail(text, n=25):
    return "\n".join((text or "").strip().splitlines()[-n:])


def run(argv, findings, what, env=None, cwd=ROOT, quiet=True):
    """Run one child process; collect its exit status and report non-zero as a finding."""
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


# ---------------------------------------------------------------------------------------------------------------- needed

def git_out(args, cwd=ROOT):
    try:
        p = subprocess.run(["git", *args], cwd=cwd, capture_output=True, text=True)
    except OSError as e:
        raise Unsure(f"git could not be started ({e})")
    if p.returncode != 0:
        raise Unsure(f"git {' '.join(args[:3])} ended with exit status {p.returncode}: {p.stderr.strip()[:200]}")
    return p.stdout


def census_paths(root):
    """Checkout paths reached by configure_win.py / win_compile.py / configure_pc.py imports and tests/pc_vkpresent.c."""
    return vk_inputs.closure(root, ["tests/pc_vkpresent.c"], PYTHON_ROOTS)


def census_at(rev, cwd=ROOT):
    """census_paths of revision REV from `git archive` (both ends of the pipe checked)."""
    with tempfile.TemporaryDirectory(prefix="win-census-") as tmp:
        have = [n for n in git_out(["ls-tree", "--name-only", "-z", rev], cwd).split("\0") if ARCHIVED.fullmatch(n)]
        if "tools" not in have:
            raise Unsure(f"the tree of {rev} holds no tools/")
        try:
            archive = subprocess.Popen(
                ["git", "archive", "--format=tar", rev, "--", *have],
                cwd=cwd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            )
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


def touched(files, revs=(), cwd=ROOT, at=None):
    """The paths of FILES that require the Windows build (sorted; empty: not needed)."""
    files = sorted(set(files))
    hits = {p for p in files if STATIC.fullmatch(p)}
    maybe = [p for p in files if p not in hits and CANDIDATE.fullmatch(p)]
    if maybe:
        if not revs:
            raise Unsure(f"no revision given to check candidate path(s): {', '.join(maybe[:5])}")
        paths = set()
        for rev in dict.fromkeys(revs):
            try:
                paths |= (at or census_at)(rev, cwd)
            except vk_inputs.Opaque as e:
                print(f"win-compile: needed: the inputs at {rev[:12]} cannot be listed ({e}): every changed candidate counts",
                      file=sys.stderr)
                paths |= set(maybe)
        hits |= {p for p in maybe if p in paths}
    return sorted(hits)


def needed_for_merge(base, tips, cwd=ROOT):
    """touched() for a merge of TIPS onto BASE: per tip, what either side changed since the merge base."""
    if not tips:
        raise Unsure("no tip given")
    files, revs = set(), [base]
    for tip in tips:
        fork = git_out(["merge-base", base, tip], cwd).strip()
        if not re.fullmatch(r"[0-9a-f]{40,64}", fork):
            raise Unsure(f"no merge base of {base} and {tip}")
        revs += [fork, tip]
        for end in (base, tip):
            files |= {p for p in git_out(["diff", "--no-renames", "--name-only", "-z", fork, end], cwd).split("\0") if p}
    return touched(files, revs, cwd)


# ------------------------------------------------------------------------------------------------------------------ kits

def mingw_cache_dir(env=None):
    env = os.environ if env is None else env
    base = env.get("XDG_CACHE_HOME") or str(Path.home() / ".cache")
    return Path(base) / "mml1" / "mingw-w64"


def check_mingw_prefix(prefix):
    """Return [] when PREFIX holds a working MinGW-w64 toolchain, else a list of problems."""
    prefix = Path(prefix)
    problems = []
    if not prefix.is_dir():
        return [f"{prefix} is not a directory"]
    sysroot = prefix / "usr" / TRIPLE
    if not sysroot.is_dir():
        problems.append(f"missing {sysroot}")
    bindir = prefix / "usr" / "bin"
    for tool in REQUIRED_MINGW_TOOLS:
        p = bindir / f"{TRIPLE}-{tool}"
        if not (p.is_file() and os.access(p, os.X_OK)):
            problems.append(f"missing or non-executable {TRIPLE}-{tool}")
    if problems:
        return problems
    gcc = bindir / f"{TRIPLE}-gcc"
    try:
        p = subprocess.run([str(gcc), "--version"], capture_output=True, text=True, timeout=30)
    except (OSError, subprocess.SubprocessError) as e:
        return [f"{gcc} --version failed ({e})"]
    if p.returncode != 0:
        return [f"{gcc} --version exited {p.returncode}: {tail(p.stderr or p.stdout, 5)}"]
    return []


def mingw_kit(findings, env=None, root=ROOT):
    """Locate or install the MinGW-w64 kit. Explicit MML_MINGW fails closed if broken; never skips."""
    env = os.environ if env is None else env
    root = Path(root)
    explicit = env.get("MML_MINGW", "").strip()
    if explicit:
        p = Path(explicit) if Path(explicit).is_absolute() else (root / explicit)
        problems = check_mingw_prefix(p)
        if problems:
            findings.add(f"kit: MinGW-w64 at MML_MINGW={explicit} is missing or broken: {'; '.join(problems)}")
            return None
        say(f"kit: MinGW-w64 complete in {p} (MML_MINGW)")
        return p

    tried = []
    default = root / "bin/mingw-w64"
    problems = check_mingw_prefix(default)
    if not problems:
        say(f"kit: MinGW-w64 complete in {default}")
        return default
    tried.append(f"bin/mingw-w64 unusable ({problems[0]})")

    cached = mingw_cache_dir(env)
    problems = check_mingw_prefix(cached)
    if not problems:
        say(f"kit: MinGW-w64 complete in cache {cached}")
        return cached
    tried.append(f"cache {cached} unusable ({problems[0]})")

    if env.get("MML_WIN_NO_DOWNLOAD") == "1":
        findings.add("kit: MJS GAP: no MinGW-w64 kit: " + "; ".join(tried) + "; download disabled (MML_WIN_NO_DOWNLOAD=1)")
        return None

    installer = root / "tools/pc/win/mingw_install.sh"
    if not installer.is_file():
        findings.add(f"kit: MJS GAP: no MinGW-w64 kit: {'; '.join(tried)}; {installer} missing")
        return None
    start = time.monotonic()
    try:
        p = subprocess.run(["sh", str(installer), str(cached)], cwd=root, env=env, text=True,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    except OSError as e:
        findings.add(f"kit: MJS GAP: no MinGW-w64 kit: {'; '.join(tried)}; installer could not start ({e})")
        return None
    if p.returncode != 0:
        findings.add(f"kit: MJS GAP: no MinGW-w64 kit: {'; '.join(tried)}; mingw_install.sh exited {p.returncode}\n{tail(p.stdout, 15)}")
        return None
    problems = check_mingw_prefix(cached)
    if problems:
        findings.add(f"kit: MinGW-w64 at {cached} incomplete after install: {'; '.join(problems)}")
        return None
    say(f"kit: MinGW-w64 installed into {cached} in {time.monotonic() - start:.0f}s")
    return cached


def check_prereqs(findings, root=ROOT):
    root = Path(root)
    ok = True
    for rel in ("build/us/main.elf", "objdiff.json", "bin/.sdl3-src.sha256"):
        p = root / rel
        if not (p.is_file() and p.stat().st_size > 0):
            findings.add(f"prereq: {rel} missing or empty")
            ok = False
    if not (root / "bin/sdl3-src").is_dir():
        findings.add("prereq: bin/sdl3-src directory missing")
        ok = False
    return ok


# ------------------------------------------------------------------------------------------------------- build & verify

def parse_query_all(text):
    """Parse `ninja -t query all` input lines; raises ValueError if missing or truncated (no `outputs:` terminator)."""
    progs, in_inputs, whole = [], False, False
    for line in text.splitlines():
        if line.startswith("  input:"):
            in_inputs = True
            continue
        if line.startswith("  outputs:"):
            in_inputs = False
            whole = True
            continue
        if in_inputs:
            tok = line.strip().split()
            if tok:
                progs.append(tok[0])
    if not whole:
        raise ValueError("ninja -t query all output is truncated (missing `outputs:` terminator)")
    if not progs:
        raise ValueError("ninja -t query all lists no programs")
    return progs


def parse_dll_imports(text):
    """Return lowercased DLL names from `objdump -p` output."""
    out = []
    for line in text.splitlines():
        m = re.match(r"^\s*DLL Name:\s*(\S+)", line)
        if m:
            out.append(m.group(1).strip().lower())
    return out


def verify_programs(findings, progs, tc_prefix, root=ROOT, release_only=False):
    """Check PE x86-64 format, system-only DLL imports, no beside DLLs, required targets, and whole PE images."""
    root = Path(root)
    required = (RELEASE_PROGRAM,) if release_only else REQUIRED_ALL_PROGRAMS
    for req in required:
        if req not in progs:
            findings.add(f"verify: required program {req} is not in the built target list")

    objdump = f"{tc_prefix}objdump"
    seen_dirs = {}
    for rel in progs:
        p = root / rel
        if not (p.is_file() and p.stat().st_size > 0):
            findings.add(f"verify: {rel} is missing or empty")
            continue
        try:
            fmt = subprocess.run([objdump, "-f", str(p)], capture_output=True, text=True)
        except OSError as e:
            findings.add(f"verify: {objdump} -f {rel} could not be started ({e})")
            continue
        if fmt.returncode != 0 or "file format pei-x86-64" not in fmt.stdout:
            findings.add(f"verify: {rel} is not a PE x86-64 image (exit {fmt.returncode})")
            continue

        try:
            imp = subprocess.run([objdump, "-p", str(p)], capture_output=True, text=True)
        except OSError as e:
            findings.add(f"verify: {objdump} -p {rel} could not be started ({e})")
            continue
        if imp.returncode != 0 or imp.stderr.strip():
            findings.add(f"verify: {rel}: import table unreadable or warned (exit {imp.returncode}: {tail(imp.stderr, 5)})")
            continue
        dlls = parse_dll_imports(imp.stdout)
        if "kernel32.dll" not in dlls:
            findings.add(f"verify: {rel}: import table missing kernel32.dll (unparsed or incomplete)")
            continue
        bad_dlls = [d for d in dlls if d.removesuffix(".dll") not in SYSTEM_DLLS]
        if bad_dlls:
            findings.add(f"verify: {rel}: imports non-system DLL(s): {', '.join(bad_dlls)}")

        parent = p.parent
        if parent not in seen_dirs:
            try:
                seen_dirs[parent] = sorted(entry.name for entry in parent.iterdir())
            except OSError as e:
                findings.add(f"verify: cannot list directory {parent} ({e})")
                seen_dirs[parent] = None
        names = seen_dirs[parent]
        if names is not None:
            if p.name not in names:
                findings.add(f"verify: {rel} missing from directory listing of {parent}")
            for name in names:
                if name.lower().endswith(".dll"):
                    findings.add(f"verify: unexpected DLL beside programs: {parent.relative_to(root).as_posix()}/{name}")

    if progs and not findings.items:
        run([PY, "tools/pc/dist.py", "--check-whole", *progs], findings, "verify: dist.py --check-whole", cwd=root)


def configure_win(findings, mingw, env, read, root=ROOT, build_dir=BUILD):
    """Run configure_win.py under vk_inputs.py with MML_VK=1 and record every checkout file it reads."""
    with tempfile.TemporaryDirectory(prefix="win-configure-") as tmp:
        listed = Path(tmp) / "read.json"
        p = run(
            [PY, "tools/pc/vk_inputs.py", str(listed), "tools/pc/win/configure_win.py",
             "--mingw", str(mingw), "--build-dir", build_dir],
            findings, "configure (MML_VK=1)", env=env, cwd=root,
        )
        if p is None or p.returncode != 0:
            return False
        try:
            files = json.loads(listed.read_text())
        except (OSError, ValueError) as e:
            findings.add(f"inputs: configure_win read list cannot be read ({e})")
            return False
    mine = [rel for f in files if (rel := vk_inputs.in_checkout(f, root))]
    if "tools/pc/win/configure_win.py" not in mine:
        findings.add("inputs: configure_win read list does not name configure_win.py itself")
        return False
    read.update(dict.fromkeys(mine, "configure_win.py"))
    return True


def collect_ninja_inputs(findings, targets, read, root=ROOT, build_dir=BUILD):
    """Collect checkout files from `ninja -t inputs` and `ninja -t deps`, failing closed on stale/unparsed records."""
    p = run(["ninja", "-f", f"{build_dir}/build.ninja", "-t", "inputs", *targets], findings, "ninja -t inputs", cwd=root)
    if p is None or p.returncode != 0:
        return False
    for tok in p.stdout.split():
        rel = vk_inputs.in_checkout(tok, root)
        if rel and (Path(root) / rel).is_file():
            read.setdefault(rel, "ninja -t inputs")

    p = run(["ninja", "-f", f"{build_dir}/build.ninja", "-t", "deps"], findings, "ninja -t deps", cwd=root)
    if p is None or p.returncode != 0:
        return False
    try:
        deps, stale = vk_inputs.ninja_deps(p.stdout)
    except ValueError as e:
        findings.add(f"inputs: `ninja -t deps` cannot be read ({e})")
        return False
    if stale:
        findings.add(f"inputs: ninja has {len(stale)} stale dep record(s) (e.g. {next(iter(stale))})")
    for obj, inputs in deps.items():
        who = inputs[0] if inputs else obj
        for path in inputs:
            rel = vk_inputs.in_checkout(path, root)
            if rel:
                read.setdefault(rel, who)
    return True


def judge_inputs(findings, read, root=ROOT):
    """Every checkout file READ by the Windows build must be selected by touched()."""
    if not read:
        findings.add("inputs: no input was recorded")
        return 0
    try:
        paths = census_paths(root)
    except vk_inputs.Opaque as e:
        say(f"inputs: {e}: every changed candidate brings the step")
        return len(read)

    def selects(f):
        f = m.group(1) if (m := SUBMODULE.fullmatch(f)) else f
        return bool(STATIC.fullmatch(f) or (CANDIDATE.fullmatch(f) and f in paths))

    for f, who in vk_inputs.unselected(read, selects).items():
        findings.add(
            f"inputs: {f} was read for {who}, and a change to it would not trigger windows build: "
            f"add it to STATIC (tools/pc/win/win_compile.py)"
        )
    return len(read)


def main(argv=None):
    ap = argparse.ArgumentParser(description="Compile and verify the Windows build (MML_VK=1); run nothing on Windows.")
    ap.add_argument("-j", type=int, default=jobs.PC_JOBS)
    ap.add_argument("--keep", action="store_true", help="keep build/win after the run")
    ap.add_argument("--release-only", action="store_true", help="build only libs and build/win/release/pc_game.exe")
    ap.add_argument("--needed", nargs="+", metavar=("BASE", "TIP"),
                    help="exit 0 with paths if merging TIP... onto BASE needs windows build, 10 if not, 2 if unsure")
    args = ap.parse_args(argv)

    if args.needed is not None:
        if len(args.needed) < 2:
            print("win-compile: --needed requires BASE and at least one TIP", file=sys.stderr)
            return 2
        try:
            hits = needed_for_merge(args.needed[0], args.needed[1:], ROOT)
        except Unsure as e:
            print(f"win-compile: needed: {e}", file=sys.stderr)
            return 2
        if not hits:
            return 10
        print("\n".join(hits))
        return 0

    start = time.monotonic()
    njobs = max(1, min(args.j, jobs.PC_JOBS))
    findings = Findings()
    if not check_prereqs(findings, ROOT):
        print(f"win-compile: FAIL ({len(findings.items)} findings)")
        return 1

    sdk = vk_compile.kit(findings, njobs)
    mingw = mingw_kit(findings)
    if findings.items or sdk is None or mingw is None:
        print(f"win-compile: FAIL ({len(findings.items)} findings)")
        return 1

    env = {k: v for k, v in os.environ.items() if k not in ("MML_VK", "MML_FSR")}
    env["MML_VK"] = "1"
    read = {}
    progs = []
    n_inputs = 0
    targets = ["libs", RELEASE_PROGRAM] if args.release_only else ["all"]
    try:
        if configure_win(findings, mingw, env, read, ROOT, BUILD):
            p = run(["ninja", "-f", f"{BUILD}/build.ninja", f"-j{njobs}", *targets], findings, "ninja (Windows MML_VK=1)")
            if p is not None and p.returncode == 0:
                if args.release_only:
                    progs = [RELEASE_PROGRAM]
                else:
                    q = run(["ninja", "-f", f"{BUILD}/build.ninja", "-t", "query", "all"], findings, "ninja -t query all")
                    if q is not None and q.returncode == 0:
                        try:
                            progs = parse_query_all(q.stdout)
                        except ValueError as e:
                            findings.add(f"verify: {e}")
                if progs:
                    tc_prefix = str(Path(mingw) / "usr" / "bin" / f"{TRIPLE}-")
                    verify_programs(findings, progs, tc_prefix, ROOT, release_only=args.release_only)
                if collect_ninja_inputs(findings, targets, read, ROOT, BUILD):
                    n_inputs = judge_inputs(findings, read, ROOT)
    finally:
        if not args.keep and (ROOT / BUILD).exists():
            try:
                shutil.rmtree(ROOT / BUILD)
            except OSError as e:
                findings.add(f"cleanup: could not remove {BUILD} ({e})")

    elapsed = time.monotonic() - start
    if findings.items:
        print(f"win-compile: FAIL ({len(findings.items)} findings)")
        return 1
    mode = "release only" if args.release_only else f"{len(progs)} programs, release pc_game.exe"
    print(f"win-compile: PASS ({mode}, {n_inputs} inputs, {elapsed:.1f}s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
