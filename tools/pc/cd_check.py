#!/usr/bin/env python3
"""M6 exit test 3: ROCK_NEO.EXE read by LBA from the user's disc image through the CD layer's libcd HLE
(docs/pc-port/cd-layer.md, "CD layer"; `make pc-cd`; needs `make extract` and `make`, nothing else).

    .venv/bin/python tools/pc/cd_check.py [--cue FILE ...] [--program build/pc/pc_cdcheck] [--out build/pc/cd] [--no-build]

For each image (default: disks/us/MML.cue, and build/us/MML.cue when it exists) `build/pc/pc_cdcheck` opens the image read-only,
finds ROCK_NEO.EXE through the ISO 9660 directory (PVD at LBA 16, root directory; every sector read through CdInit / CdControl /
CdReadyCallback / CdGetSector), reads it with the game's own pattern (Setmode 0xA0, Setloc, ReadS, a ring of sector slots),
checks its SHA-1, copies its text segment into ps1ram at the header's load address and compares two main data symbols reached
through the generated syms.ld of the program's own tree (build/pc, or build/pc-san for the sanitizer run). Nothing of the game is stored in the repository: this wrapper derives the expected values
at run time (the SHA-1 and the cue paths from config/disc.us.yaml, the LBA from extract/us/disc.xml, the symbols' addresses from
build/us/main.elf and their bytes from extract/us/disc/ROCK_NEO.EXE) and hands them to the program on its command line; the bytes
are never printed. Then two negative runs: a wrong LBA and a wrong SHA-1 must make the program FAIL (exit 1), else the check proves
nothing. Everything written (the program's output) stays under build/ (an outside or symlinked --out is a setup error).

Last line `pc-cd: PASS (...)` / `pc-cd: FAIL (...)`; exit 0 / 1 a check failed (a run of the program that timed out counts) /
2 setup error (a missing input, an unusable output path, an unwritable log, a program that itself exits 2). The generated inputs
(the program, the syms.ld beside it) are checked after the build step, so the first run on a fresh `make pc` tree builds them.
"""
import argparse
import hashlib
import os
import re
import stat
import subprocess
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import compare_guard as guard
import psxexe  # noqa: E402

EXE_NAME = "ROCK_NEO.EXE"
SYMBOLS = ("Cd_file_table", "Cd_dispatch_routines")      # initialised data of the main EXE's text segment (no names of anything else)
SYM_BYTES = 32
NM = "mipsel-linux-gnu-nm"
CONFIG = "config/disc.us.yaml"
DISC_XML = "extract/us/disc.xml"
MAIN_ELF = "build/us/main.elf"
EXTRACTED_EXE = "extract/us/disc/ROCK_NEO.EXE"
SYMS_LD = "syms.ld"            # next to the program: each tree (build/pc, build/pc-san) has its own


class SetupError(Exception):
    pass


def under_build(path, root=None):
    """`path` (relative to `root`) as an absolute path that must lie under root/build **by its own spelling**: no `..` component and
    no symbolic link among the existing components from root/build down (`buildpath.under_build`, lstat before anything is resolved).
    root/build itself is accepted (`--out build` always was; its own link check stays)."""
    root = ROOT if root is None else root
    p = Path(path)
    p = p if p.is_absolute() else root / p
    return buildpath.under_build(p, None, build=root / "build", error=SetupError, allow_root=True)


def preflight(out, files=(), dirs=(), root=None):
    """Judges every output a wrapper will write under `out` (a path `under_build` returned) before it creates a directory, writes a
    file or starts a subprocess (the ninja build included): `files` are names of final files (a plain file with one hard link, or
    missing), `dirs` are `(name, pattern)` pairs, a derived directory (no link on the way) whose existing entries matching the
    fnmatch `pattern` are judged the same way. Returns nothing; SetupError otherwise."""
    for name in files:
        p = under_build(out / name, root)
        buildpath.check_output_file(p, name, SetupError)
    for name, pattern in dirs:
        p = under_build(out / name, root)
        if p.is_file():
            raise SetupError(f"{p} is a file, not a directory")
        buildpath.check_tree(p, name, SetupError, pattern)


def open_log(path, root=None):
    """The log, created or emptied, opened without following a symbolic link and only if it is a plain file with no other hard
    link: nothing outside build/ can be truncated or appended to through it. The handle is reused for every run."""
    under_build(path, root)
    try:
        fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_NOFOLLOW | os.O_APPEND, 0o644)
    except OSError as e:
        raise SetupError(f"{path}: cannot open the log ({e.strerror})")
    st = os.fstat(fd)
    if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1:
        os.close(fd)
        raise SetupError(f"{path}: the log is not a plain file with a single link")
    os.ftruncate(fd, 0)
    return os.fdopen(fd, "a")


def label_of(path, root=None):
    """A short name for a path: relative to the repository when it lies inside, else as given."""
    p = Path(path)
    try:
        return p.relative_to(ROOT if root is None else root).as_posix()
    except ValueError:
        return str(p)


def expected_lba(xml_text, name=EXE_NAME):
    """The LBA dumpsxiso recorded for `name` (the `offs` of its <file> element)."""
    m = re.search(rf'<file\b[^>]*\bname="{re.escape(name)}"[^>]*\boffs="(\d+)"', xml_text)
    if m is None:
        raise SetupError(f"{DISC_XML}: no <file> element with offs for {name}")
    return int(m.group(1))


def expected_sha1(config, name=EXE_NAME):
    try:
        sha = str(config["files"][name]).lower()
    except (KeyError, TypeError):
        raise SetupError(f"{CONFIG}: no files: {name}")
    if not re.fullmatch(r"[0-9a-f]{40}", sha):
        raise SetupError(f"{CONFIG}: files: {name} is not a SHA-1")
    return sha


def parse_nm(text, names):
    """{name: address} from `nm` output lines `ADDR T NAME` for the wanted names; a missing one is a setup error."""
    found = {}
    for line in text.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] in names:
            found[parts[2]] = int(parts[0], 16)
    missing = [n for n in names if n not in found]
    if missing:
        raise SetupError(f"{MAIN_ELF}: no symbol {', '.join(missing)}")
    return found


def symbol_bytes(exe, addr, n=SYM_BYTES):
    """The `n` bytes at RAM address `addr` according to the EXE's header and text segment; they must be non-zero somewhere
    (an all-zero expectation would also match the untouched RAM image)."""
    h = psxexe.parse_header(exe)
    off = addr - h["t_addr"]
    if off < 0 or off + n > h["t_size"]:
        raise SetupError(f"address {addr:#x} is not inside the EXE's text segment")
    data = exe[psxexe.HEADER_SIZE + off:psxexe.HEADER_SIZE + off + n]
    if not any(data):
        raise SetupError(f"the {n} bytes at {addr:#x} are all zero: not a usable check")
    return data


def program_args(cue, lba, sha1, syms):
    """argv (after the program) for one run; syms is [(name, addr, bytes)]."""
    argv = ["--cue", str(cue), "--name", EXE_NAME, "--lba", str(lba), "--sha1", sha1]
    for name, addr, data in syms:
        argv += ["--sym", f"{name}={addr:#x}:{data.hex()}"]
    return argv


def last_line(text):
    lines = [ln for ln in text.splitlines() if ln.strip()]
    return lines[-1] if lines else ""


TIMEOUT = 600


def run_program(program, argv, log, label, *, single=False):
    """Run, append the output to the open `log` (stdout and stderr; no game bytes in either), return (exit code, last line).
    A run that exceeds the timeout is exit code None."""
    try:
        r = subprocess.run(["nice", "-n", "10", str(program)] + argv, capture_output=True, text=True, timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        log.write(f"== {label}: timed out after {TIMEOUT} s\n")
        log.flush()
        return None, f"timed out after {TIMEOUT} s"
    log.write(f"== {label}: exit {r.returncode}\n{r.stdout}{r.stderr}")
    log.flush()
    if single and len(r.stdout.splitlines()) != 1:
        return r.returncode, "expected one result line"
    return r.returncode, last_line(r.stdout)


def describe(code):
    return "timed out" if code is None else f"exit {code}"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cue", action="append", help="an image to check (default: the config's cue, and the rebuilt one if present)")
    ap.add_argument("--program", default="build/pc/pc_cdcheck")
    ap.add_argument("--out", default="build/pc/cd")
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    args = ap.parse_args(argv)
    try:
        return check(args)
    except (SetupError, OSError, ValueError, yaml.YAMLError) as e:
        print(f"pc-cd: setup error: {e}")
        return 2


def check(args):
    out = under_build(args.out)
    program = under_build(args.program)
    preflight(out, ["cdcheck.log"])         # before the first subprocess; open_log judges the log again when it opens it
    log_path = out / "cdcheck.log"
    config = yaml.safe_load((ROOT / CONFIG).read_text())
    sha1 = expected_sha1(config)
    for needed in (DISC_XML, MAIN_ELF, EXTRACTED_EXE):
        if not (ROOT / needed).is_file():
            raise SetupError(f"{needed} is missing (make extract / make)")
    lba = expected_lba((ROOT / DISC_XML).read_text())
    cues = [ROOT / c for c in args.cue] if args.cue else [ROOT / config["cue"]]
    skipped = []
    if not args.cue:
        rebuilt = ROOT / "build/us/MML.cue"
        if rebuilt.is_file():
            cues.append(rebuilt)
        else:
            skipped.append("build/us/MML.cue not built, not checked")
    for c in cues:
        if not c.is_file():
            raise SetupError(f"{c}: no such image (make extract / make disc)")
    nm = subprocess.run([NM, str(ROOT / MAIN_ELF)], capture_output=True, text=True)
    if nm.returncode != 0:
        raise SetupError(f"{NM} failed: {nm.stderr.strip()}")
    addrs = parse_nm(nm.stdout, SYMBOLS)
    exe = (ROOT / EXTRACTED_EXE).read_bytes()
    if hashlib.sha1(exe).hexdigest() != sha1:
        raise SetupError(f"{EXTRACTED_EXE} does not match {CONFIG}")
    syms = [(n, addrs[n], symbol_bytes(exe, addrs[n])) for n in SYMBOLS]
    out.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        # builds syms.ld (a dependency of the program) too: it need not exist yet
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", str((program.parent / "build.ninja").relative_to(ROOT)), "-j", str(jobs.PC_JOBS),
                            str(program.relative_to(ROOT))], cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{program}: not built")
    syms_ld = program.parent / SYMS_LD
    if not syms_ld.is_file():
        raise SetupError(f"{label_of(syms_ld)} is missing (make pc, or make pc-san for the sanitizer tree)")

    failures = []
    # cdcheck.c checks eight conditions before the negative controls stop, then
    # one zero-before-load condition and two checks per requested symbol.
    images = [str(c.resolve()) for c in cues]
    children = [(name, 0) for name in images] + [("wrong LBA", 1), ("wrong SHA-1", 1)]
    requested = [(name, 9 + 2 * len(SYMBOLS)) for name in images] + [("wrong LBA", 8), ("wrong SHA-1", 8)]
    observed, exits = [], []
    with open_log(log_path) as log:
        for cue in cues:
            name = label_of(cue)
            code, line = run_program(program, program_args(cue, lba, sha1, syms), log, name, single=True)
            exits.append((str(cue.resolve()), code))
            print(f"{name}: {describe(code)}")
            if code == 2:
                raise SetupError(f"{name}: the program reports a setup error: {line}")
            match = re.fullmatch(
                rf"pc-cdcheck: PASS \((\d+) checks; {re.escape(EXE_NAME)} at LBA {lba}, [1-9]\d* bytes, SHA-1 matches; "
                rf"text segment [1-9]\d* bytes loaded at ps1ram\+0x[0-9A-F]+; {len(SYMBOLS)} symbols read through syms\.ld\)", line)
            if match:
                observed.append((str(cue.resolve()), int(match[1])))
            else:
                failures.append(f"{name} ({describe(code)})")
        # the negative runs, on the first image: a wrong LBA, then a wrong hash, must fail
        cue = cues[0]
        bad = ("0" if sha1[0] != "0" else "1") + sha1[1:]
        for what, argv in (("wrong LBA", program_args(cue, lba + 1, sha1, syms)), ("wrong SHA-1", program_args(cue, lba, bad, syms))):
            code, line = run_program(program, argv, log, what, single=True)
            exits.append((what, code))
            print(f"{what}: {describe(code)}")
            if code == 2:
                raise SetupError(f"{what}: the program reports a setup error: {line}")
            match = re.fullmatch(r"pc-cdcheck: FAIL \(1 of (\d+) checks failed\)", line)
            if match:
                observed.append((what, int(match[1])))
            else:
                failures.append(f"the {what} did not fail ({describe(code)})")
    if failures:
        print(f"pc-cd: FAIL ({'; '.join(failures)}; log {label_of(log_path)})")
        return 1
    note = f"; {'; '.join(skipped)}" if skipped else ""
    try:
        guard.verdict("pc-cd", requested, observed, children=children, exits=exits, began=None,
                      summary=f"({len(cues)} image(s), {EXE_NAME} at LBA {lba}, SHA-1 per {CONFIG}, {len(syms)} symbols, "
                              f"wrong LBA and wrong SHA-1 fail{note})")
    except guard.Refused as e:
        print(f"pc-cd: FAIL ({e})")
        return 1
    return 0

if __name__ == "__main__":
    sys.exit(main())
