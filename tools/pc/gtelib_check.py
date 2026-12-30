#!/usr/bin/env python3
"""The real-table check of `rsin`/`rcos` (docs/pc-port/libgte-set-up-and-libsys.md, "libgte set-up and libsys"; `make pc-gtelib`; needs `make extract` and `make`).

    .venv/bin/python tools/pc/gtelib_check.py [--program build/pc/pc_libgtetest] [--out build/pc/gtelib] [--no-build]

`build/pc/pc_libgtetest --real EXE OUT` loads the user's ROCK_NEO.EXE text into ps1ram (so the library's own quarter-wave table is
in place at its data symbol) and writes (angle, rsin, rcos) for 32,768 + 12 + 4,096 inputs: every angle in -16384..16383 (eight
turns, negative included: the game passes 0..8191), the 32-bit edges, and a fixed pseudo-random sequence of full 32-bit angles. This
wrapper derives the expected results at run time from the same EXE's table bytes (the table's address from `build/us/main.elf`, its
1,025 halfwords from `extract/us/disc/ROCK_NEO.EXE`) with a reference written apart from the C: a full 4,096-entry sine mirrored out of
the quarter table, cosine as the sine a quarter turn on. Nothing of the game is stored in the repository, the log or the output
of this script: the table bytes are held in memory only; the program's result file (derived values, as the program prints nothing of
them) stays under build/. Then three negative runs on mutated references (one table entry off by one, the third quadrant not
negated, the cosine a quarter turn less one step) must each differ from the program's results, else the comparison proves nothing.

Last line `pc-gtelib: PASS (...)` / `pc-gtelib: FAIL (...)`; exit 0 / 1 a check failed / 2 setup error (a missing input, an unusable
output path, a program that itself exits 2). The same output-path safety rules as `pc-cd` (tools/pc/cd_check.py).
"""
import argparse
import hashlib
import os
import struct
import subprocess
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import cd_check  # noqa: E402
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import compare_guard as guard
from cd_check import SetupError  # noqa: E402

TABLE_SYMBOL = "D_80092348"       # splat's name for the library's quarter-wave table (main data)
TABLE_ENTRIES = 1025              # entry i = round(4096 sin(i 2 pi / 4096)), i = 0..1024
RANGE = 16384
EDGES = [0x7FFFFFFF, -0x80000000, 0x7FFFFFFF - 1023, -0x80000000 + 1024, 0x12345, -0x12345, 0xFFFF, 0x10000, -0x10000, 0x7FFFF000,
         -0x7FFFF000, 0x40000000]
RANDOM = 4096
TIMEOUT = 120


def inputs():
    """The program's input list (src/pc/libgtetest/libgtetest.c, real_input), in its order."""
    out = list(range(-RANGE, RANGE)) + EDGES
    x = 1
    for _ in range(RANDOM):
        x = (x * 1664525 + 1013904223) & 0xFFFFFFFF
        out.append(x - (1 << 32) if x & 0x80000000 else x)
    return out


def full_table(quarter, third_quadrant_negated=True):
    """4,096 entries by mirroring: x <= 1024 forward, then backward to the half turn, the second half the first one negated."""
    if len(quarter) != TABLE_ENTRIES:
        raise ValueError(f"{len(quarter)} table entries, want {TABLE_ENTRIES}")
    full = [0] * 4096
    for x in range(2048):
        full[x] = quarter[x] if x <= 1024 else quarter[2048 - x]
    for x in range(2048):
        full[x + 2048] = -full[x] if (third_quadrant_negated or x >= 1024) else full[x]
    return full


def expected(quarter, angles, **kw):
    full = full_table(quarter, kw.get("third_quadrant_negated", True))
    off = kw.get("cos_offset", 1024)
    return [(full[a & 0xFFF], full[(a + off) & 0xFFF]) for a in angles]


def parse_results(data):
    """[(angle, sin, cos)] from the program's little-endian s32 triples."""
    if len(data) % 12 != 0:
        raise ValueError(f"the result file is {len(data)} bytes, not a whole number of records")
    return [struct.unpack_from("<iii", data, i) for i in range(0, len(data), 12)]


def table_from_exe(exe, addr):
    """The quarter table's 1,025 halfwords at RAM address `addr` according to the EXE's header (`symbol_bytes` refuses an all-zero range)."""
    raw = cd_check.symbol_bytes(exe, addr, 2 * TABLE_ENTRIES)
    return list(struct.unpack(f"<{TABLE_ENTRIES}h", raw))


def compare(results, angles, want, *, record=None, name="real table"):
    """(number of records that differ, the first few differences as text without table values)."""
    bad = []
    if len(want) != len(angles):
        raise ValueError("incomplete or extra reference rows")
    if [r[0] for r in results] != angles:
        return len(angles), ["the program's input list is not the wrapper's"]
    checked = 0
    for r, w in zip(results, want):
        checked += 1
        if (r[1], r[2]) != w:
            bad.append(f"angle {r[0]}: rsin {'ok' if r[1] == w[0] else 'differs'}, rcos {'ok' if r[2] == w[1] else 'differs'}")
    if record is not None:
        record.append((name, checked))
    return len(bad), bad[:5]


def mutations(quarter):
    """The mutated references the real results must NOT equal: (name, kwargs for expected(), table)."""
    altered = list(quarter)
    altered[512] += 1
    return [("one table entry off by one", {}, altered),
            ("third quadrant not negated", {"third_quadrant_negated": False}, quarter),
            ("cosine a quarter turn less one step", {"cos_offset": 1023}, quarter)]


def prepare_output(path):
    """Remove a previous result file (a plain file with one link, else a setup error), so the program never writes through a link."""
    if os.path.lexists(path):
        st = os.lstat(path)
        if not os.path.isfile(path) or os.path.islink(path) or st.st_nlink != 1:
            raise SetupError(f"{cd_check.label_of(path)}: not a plain file with a single link")
        os.unlink(path)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--program", default="build/pc/pc_libgtetest")
    ap.add_argument("--out", default="build/pc/gtelib")
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    args = ap.parse_args(argv)
    try:
        return check(args)
    except (SetupError, OSError, ValueError, yaml.YAMLError) as e:
        print(f"pc-gtelib: setup error: {e}")
        return 2


def check(args):
    out = cd_check.under_build(args.out)
    program = cd_check.under_build(args.program)
    cd_check.preflight(out, ["gtelib.log", "real.bin"])     # before the first mkdir or subprocess
    config = yaml.safe_load((ROOT / cd_check.CONFIG).read_text())
    sha1 = cd_check.expected_sha1(config)
    for needed in (cd_check.MAIN_ELF, cd_check.EXTRACTED_EXE):
        if not (ROOT / needed).is_file():
            raise SetupError(f"{needed} is missing (make extract / make)")
    nm = subprocess.run([cd_check.NM, str(ROOT / cd_check.MAIN_ELF)], capture_output=True, text=True)
    if nm.returncode != 0:
        raise SetupError(f"{cd_check.NM} failed: {nm.stderr.strip()}")
    addr = cd_check.parse_nm(nm.stdout, (TABLE_SYMBOL,))[TABLE_SYMBOL]
    exe_path = ROOT / cd_check.EXTRACTED_EXE
    exe = exe_path.read_bytes()
    if hashlib.sha1(exe).hexdigest() != sha1:
        raise SetupError(f"{cd_check.EXTRACTED_EXE} does not match {cd_check.CONFIG}")
    quarter = table_from_exe(exe, addr)
    out.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", str((program.parent / "build.ninja").relative_to(ROOT)), "-j", str(jobs.PC_JOBS),
                            str(program.relative_to(ROOT))], cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{program}: not built")
    if not (program.parent / cd_check.SYMS_LD).is_file():
        raise SetupError(f"{cd_check.label_of(program.parent / cd_check.SYMS_LD)} is missing (make pc)")

    result = out / "real.bin"
    prepare_output(result)
    began = guard.Started(result)
    # Independent of mutations(): dropping a negative control must fail too.
    count = 32768 + 12 + 4096
    requested = [(name, count) for name in ("real table", "one table entry off by one",
                                           "third quadrant not negated", "cosine a quarter turn less one step")]
    failures = []
    with cd_check.open_log(out / "gtelib.log") as log:
        code, line = cd_check.run_program(program, ["--real", str(exe_path), str(result)], log, "real table", single=True)
        if line != f"pc-libgtetest: wrote {count} inputs":
            failures.append("missing or incorrect input total")
        if code == 2:
            raise SetupError(f"the program reports a setup error: {line}")
        if code != 0:
            print(f"pc-gtelib: FAIL (the program {cd_check.describe(code)}: {line}; log {cd_check.label_of(out / 'gtelib.log')})")
            return 1
        angles = inputs()
        results = parse_results(result.read_bytes())
        observed = []
        n_bad, notes = compare(results, angles, expected(quarter, angles), record=observed)
        log.write(f"== comparison: {len(angles)} inputs, {n_bad} differ\n")
        for note in notes:
            log.write(f"   {note}\n")
        print(f"{len(angles)} inputs (-{RANGE}..{RANGE - 1}, {len(EDGES)} edges, {RANDOM} pseudo-random): {n_bad} differ")
        for note in notes:
            print(f"  {note}")
        if n_bad:
            failures.append(f"{n_bad} of {len(angles)} inputs differ")
        for name, kw, table in mutations(quarter):
            m_bad, _ = compare(results, angles, expected(table, angles, **kw), record=observed, name=name)
            log.write(f"== negative: {name}: {m_bad} differ\n")
            print(f"negative ({name}): {m_bad} inputs differ")
            if m_bad == 0:
                failures.append(f"the mutated reference '{name}' did not differ")
    log_label = cd_check.label_of(out / "gtelib.log")
    if failures:
        print(f"pc-gtelib: FAIL ({'; '.join(failures)}; log {log_label})")
        return 1
    try:
        guard.verdict("pc-gtelib", requested, observed, children=[("real table", 0)], exits=[("real table", code)],
                      began=began, summary=f"({len(angles)} inputs, rsin and rcos equal the reference read from "
                                           f"{cd_check.EXTRACTED_EXE}'s table, 3 mutated references differ)")
    except guard.Refused as e:
        print(f"pc-gtelib: FAIL ({e})")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
