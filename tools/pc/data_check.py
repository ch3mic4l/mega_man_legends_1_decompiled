#!/usr/bin/env python3
"""M6 exit test 6: the chunk loader and the C walks against tools/pc/datawalk.py (docs/pc-data-model.md, "Data model", "The C walk";
`make pc-data`; needs `make extract` and `make`: configure_pc.py reads the matching build's build/us/main.elf and unit settings).

    .venv/bin/python tools/pc/data_check.py [--cue FILE ...] [--program build/pc/pc_datacheck] [--out build/pc/data]
                                            [--stage ST02.BIN] [--no-build]

For each image (default: disks/us/MML.cue, and build/us/MML.cue when it exists) `build/pc/pc_datacheck` reads archives of
CDDATA/DAT from the image by LBA through the libcd HLE, loads every type-0 chunk verbatim into ps1ram at its load address and runs
the C walks (`PS1_P` over the typed records) in three runs: one stage archive (default ST02.BIN: IDX, EBD, HED, STG and MDT chunks;
every walk its chunks allow), all 205 archives with `--all` (IDX and EBD over the 157 that have such a chunk) and all 205 archives
with all seven walks (HD2 and PBD included). This wrapper runs `datawalk.py` on the extracted archives for the same three sets and
compares line for line: per archive `MATCH`, or `DIFF <archive>:` with the differing lines; the `--all` run must also end with the
Python's `all-fnv1a32` and with the recorded one (EXPECTED_ALL).
Every chunk the C loaded is checked against the extracted archive (kind, load address, size, SHA-1 of the bytes), so "verbatim" is
the image's bytes, not only what the program says. Then four negative runs on the first image, each of which must be caught, else
the check proves nothing: a bad pointer planted into an IDX record and one into an EBD record (`--poke`, after the load: the walk
must differ from the Python's), a reached EBD node read through a wrong translation (`--skew-reached 0`: every reached node) and a wrong expected checksum.

Nothing of the game is stored: the extracted archives are read, only addresses, counts, sizes and hashes are printed. Everything
written (the program's output) stays under build/ (an outside or symlinked --out is a setup error).

Last line `pc-data: PASS (...)` / `pc-data: FAIL (...)`; exit 0 / 1 a check failed (a run or a Python reference that timed out counts) / 2 setup error.
"""
import argparse
import re
import subprocess
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import cd_check  # noqa: E402
import datawalk  # noqa: E402
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
from cd_check import SetupError, label_of, open_log, under_build  # noqa: E402

CONFIG = cd_check.CONFIG
DISC_XML = cd_check.DISC_XML
ARCHIVE_DIR = ROOT / "extract/us/disc/CDDATA/DAT"
DEFAULT_STAGE = "ST02.BIN"
EXPECTED_ALL = 0x5F5FB992      # `datawalk.py --all` (walks idx,ebd): the checksum over the 173 walk checksums, docs/pc-data-model.md, "The walk tool and the checksum"
CHUNK_RE = re.compile(r"^chunk (\S+) (\d+) ([A-Z0-9]+)@([0-9A-F]{8}) size=(\d+) sha1=([0-9a-f]{40})$")
SUMMARY_RE = re.compile(r"^datawalk: (\d+) archives, (\d+) walks, (\d+) nodes, (\d+) findings, all-fnv1a32=0x([0-9A-F]{8})$")
# bad pointers planted after the load: IDX record 0's STG-node word (+8) off every grid, EBD record 0's p0 (+8) null
SKEW_NODE = 0   # every reached EBD node from this one on is read 4 bytes off (make pc-data's negative)
POKES = (("IDX record 0 pointer", "0x8015C008", "0x8019FFF1"), ("EBD record 0 p0", "0x8016C008", "0"))


def archive_table(xml_text, archive_dir=ARCHIVE_DIR):
    """{name: (lba, size)} of the CDDATA/DAT files: the LBA dumpsxiso recorded, the size of the extracted file."""
    table = {}
    for m in re.finditer(r'<file\b[^>]*\bname="([^"]+)"[^>]*\bsource="disc/CDDATA/DAT/[^"]+"[^>]*\boffs="(\d+)"', xml_text):
        name = m.group(1)
        path = Path(archive_dir) / name
        if not path.is_file():
            raise SetupError(f"{path}: missing (make extract)")
        table[name] = (int(m.group(2)), path.stat().st_size)
    if not table:
        raise SetupError(f"{DISC_XML}: no CDDATA/DAT <file> elements with offs")
    return table


def archive_args(table, names):
    argv = []
    for n in names:
        lba, size = table[n]
        argv += ["--archive", f"{n}={lba},{size}"]
    return argv


def split_output(text):
    """(chunk lines, walk lines, last `datawalk:` line or None, program verdict line) from the program's or datawalk.py's stdout.
    The walk lines include the `finding:` lines."""
    chunks, walk, summary, verdict = [], [], None, ""
    for line in text.splitlines():
        if line.startswith("chunk "):
            chunks.append(line)
        elif line.startswith("pc-datacheck:"):
            verdict = line
        elif line.startswith("datawalk: ") and SUMMARY_RE.match(line):
            summary = line
        elif line.strip():
            walk.append(line)
    return chunks, walk, summary, verdict


def line_archive(line):
    if line.startswith("finding: "):
        return line[len("finding: "):].split(" ", 1)[0].rstrip(":")
    return line.split(" ", 1)[0]


def compare_walks(c_lines, py_lines, summary_c=None, summary_py=None):
    """[(archive, message)] of the differences between the C output and the Python reference, line for line: a line only one side
    has, an order difference the sets do not show, a differing last line. Empty = identical."""
    diffs = []
    only_c = [ln for ln in c_lines if ln not in set(py_lines)]
    only_py = [ln for ln in py_lines if ln not in set(c_lines)]
    for ln in only_c:
        diffs.append((line_archive(ln), f"only in C: {ln}"))
    for ln in only_py:
        diffs.append((line_archive(ln), f"only in Python: {ln}"))
    if not diffs and c_lines != py_lines:
        diffs.append(("-", "same lines in a different order"))
    if summary_c != summary_py:
        diffs.append(("-", f"last line: C {summary_c!r}, Python {summary_py!r}"))
    return diffs


def expected_chunks(path):
    """The chunk lines the loader must print for one extracted archive: index, kind, load address, size and the SHA-1 of the
    `size` bytes at the start of the payload (what the C reads from the image)."""
    arch = datawalk.load_archive(path)
    out = []
    for ch in arch.chunks:
        digest = datawalk.hashlib.sha1(ch.data[:ch.size]).hexdigest()
        out.append(f"chunk {arch.name} {ch.index} {ch.kind}@{ch.base:08X} size={ch.size} sha1={digest}")
    return out


def check_chunks(c_chunk_lines, names, archive_dir=ARCHIVE_DIR):
    """[message] for every archive whose loaded chunks (kind, load address, size, hash) differ from the extracted file's."""
    want = {}
    for n in names:
        want[n] = expected_chunks(Path(archive_dir) / n)
    got = {}
    for ln in c_chunk_lines:
        m = CHUNK_RE.match(ln)
        if m is None:
            return [f"malformed chunk line: {ln}"]
        got.setdefault(m.group(1), []).append(ln)
    problems = []
    for n in names:
        if got.get(n, []) != want[n]:
            problems.append(f"{n}: the chunks loaded differ from the extracted archive's "
                            f"({len(got.get(n, []))} vs {len(want[n])} lines)")
    for n in got:
        if n not in want:
            problems.append(f"{n}: loaded but not asked for")
    return problems


def check_all_checksum(summary, python_summary, expected=EXPECTED_ALL):
    """None, or why the `--all` last line is not the one that is expected: the Python's and the recorded checksum."""
    m, p = SUMMARY_RE.match(summary or ""), SUMMARY_RE.match(python_summary or "")
    if m is None or p is None:
        return "no `datawalk:` last line"
    if m.group(5) != p.group(5):
        return f"all-fnv1a32 0x{m.group(5)} (C) != 0x{p.group(5)} (Python)"
    if int(m.group(5), 16) != expected:
        return f"all-fnv1a32 0x{m.group(5)} is not the recorded 0x{expected:08X}"
    return None


def run_capture(program, argv, log, label):
    """Run (nice, timeout), append the output to the open `log`, return (exit code or None, stdout). The output holds addresses,
    counts and hashes only."""
    try:
        r = subprocess.run(["nice", "-n", "10", str(program)] + argv, capture_output=True, text=True, timeout=cd_check.TIMEOUT)
    except subprocess.TimeoutExpired:
        log.write(f"== {label}: timed out after {cd_check.TIMEOUT} s\n")
        log.flush()
        return None, ""
    log.write(f"== {label}: exit {r.returncode}\n{r.stdout}{r.stderr}")
    log.flush()
    return r.returncode, r.stdout


class ReferenceTimeout(Exception):
    """A datawalk.py reference run exceeded the timeout: a FAIL verdict, not a setup error."""


def negative_verdict(code, text, ref, allowed):
    """(caught, why) for a negative run: only a completed run counts. The run must have exited with one of `allowed`
    (None = timeout, negative = a signal: both fail), printed a parsed `datawalk:` summary and the program's verdict line, and its
    walk lines or checksum must then actually differ from the reference's."""
    if code is None:
        return False, "timed out"
    if code not in allowed:
        return False, f"exit {code} (a crash or signal, not one of {sorted(allowed)})"
    _, walk, summary, verdict = split_output(text)
    if summary is None:
        return False, "no parsed `datawalk:` summary"
    if not verdict.startswith("pc-datacheck:"):
        return False, "no program verdict line"
    if not compare_walks(walk, ref[1], summary, ref[2]):
        return False, "the walk equals the reference's"
    return True, verdict


def run_reference(argv):
    try:
        r = subprocess.run([sys.executable, str(ROOT / "tools/pc/datawalk.py")] + argv, capture_output=True, text=True,
                           timeout=cd_check.TIMEOUT)
    except subprocess.TimeoutExpired:
        what = " ".join(argv) if len(argv) < 3 else f"{argv[0]} ... ({len(argv)} archives)"
        raise ReferenceTimeout(f"the Python reference datawalk.py {what} timed out after {cd_check.TIMEOUT} s")
    if r.returncode not in (0, 1):
        raise SetupError(f"datawalk.py {' '.join(argv)}: exit {r.returncode}: {r.stderr.strip()}")
    return r.stdout


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--cue", action="append", help="an image to check (default: the config's cue, and the rebuilt one if present)")
    ap.add_argument("--program", default="build/pc/pc_datacheck")
    ap.add_argument("--out", default="build/pc/data")
    ap.add_argument("--stage", default=DEFAULT_STAGE, help="the stage archive checked with all seven walks")
    ap.add_argument("--no-build", action="store_true", help="do not run ninja for the program first")
    args = ap.parse_args(argv)
    try:
        return check(args)
    except ReferenceTimeout as e:
        print(f"pc-data: FAIL ({e})")
        return 1
    except (SetupError, OSError, ValueError, yaml.YAMLError) as e:
        print(f"pc-data: setup error: {e}")
        return 2


def check(args):
    out = under_build(args.out)
    program = under_build(args.program)
    cd_check.preflight(out, ["datacheck.log"])      # before the first mkdir or subprocess
    config = yaml.safe_load((ROOT / CONFIG).read_text())
    if not (ROOT / DISC_XML).is_file():
        raise SetupError(f"{DISC_XML} is missing (make extract)")
    table = archive_table((ROOT / DISC_XML).read_text())
    if args.stage not in table:
        raise SetupError(f"--stage {args.stage}: not a CDDATA/DAT archive")
    names = sorted(table)       # datawalk.py --all sorts the file names
    cues = [ROOT / c for c in args.cue] if args.cue else [ROOT / config["cue"]]
    if not args.cue and (ROOT / "build/us/MML.cue").is_file():
        cues.append(ROOT / "build/us/MML.cue")
    for c in cues:
        if not c.is_file():
            raise SetupError(f"{c}: no such image (make extract / make disc)")
    out.mkdir(parents=True, exist_ok=True)
    if not args.no_build:
        r = subprocess.run(["nice", "-n", "19", "ninja", "-f", "build/pc/build.ninja", "-j", str(jobs.PC_JOBS), str(program.relative_to(ROOT))],
                           cwd=ROOT)
        if r.returncode != 0:
            raise SetupError("building the program failed")
    if not program.is_file():
        raise SetupError(f"{program}: not built (tools/pc/configure_pc.py first)")

    ref_stage = split_output(run_reference([args.stage]))
    ref_all = split_output(run_reference(["--all"]))
    ref_full = split_output(run_reference(names))
    if ref_stage[2] is None or ref_all[2] is None or ref_full[2] is None:
        raise SetupError("datawalk.py printed no `datawalk:` last line")

    log_path = out / "datacheck.log"
    failures = []
    walks_all = archives_all = walks_full = 0
    with open_log(log_path) as log:
        for cue in cues:
            image = label_of(cue)
            for what, sel, ref, extra in (("stage", [args.stage], ref_stage, []), ("--all", names, ref_all, ["--all"]),
                                     ("full", names, ref_full, [])):
                code, text = run_capture(program, ["--cue", str(cue)] + extra + archive_args(table, sel), log, f"{image} {what}")
                if code == 2:
                    raise SetupError(f"{image} {what}: the program reports a setup error: {split_output(text)[3]}")
                chunks, walk, summary, verdict = split_output(text)
                label = f"{image} {what}"
                if code is None:
                    failures.append(f"{label} timed out")
                    print(f"{label}: timed out")
                    continue
                if code != 0 or not verdict.startswith("pc-datacheck: PASS"):
                    failures.append(f"{label}: {verdict or 'exit ' + str(code)}")
                diffs = compare_walks(walk, ref[1], summary, ref[2])
                bad = {a for a, _ in diffs}
                touched = sorted({line_archive(ln) for ln in ref[1] if not ln.startswith("finding: ")})
                if what == "stage":
                    print(f"{label}: " + (f"MATCH {args.stage} ({len(ref[1])} walk lines)" if not diffs else "DIFF " + args.stage))
                else:
                    ok = [a for a in touched if a not in bad]
                    print(f"{label}: {len(ok)} of {len(touched)} archives MATCH, {len(bad - {'-'})} DIFF")
                    n = len([ln for ln in ref[1] if not ln.startswith("finding: ")])
                    if what == "--all":
                        walks_all, archives_all = n, len(touched)
                    else:
                        walks_full = n
                for a, msg in diffs:
                    print(f"DIFF {a}: {msg}")
                    failures.append(f"{label}: DIFF {a}")
                if what == "--all":
                    why = check_all_checksum(summary, ref[2])
                    if why is not None:
                        print(f"{label}: {why}")
                        failures.append(f"{label}: {why}")
                problems = check_chunks(chunks, sel)
                for p in problems:
                    print(f"{label}: {p}")
                    failures.append(f"{label}: {p}")
                if not problems:
                    print(f"{label}: {len(chunks)} chunks loaded verbatim (kind, address, size, SHA-1 of the bytes as extracted)")
        # the negative runs, on the first image: each must be caught
        cue = cues[0]
        for what, addr, value in POKES:
            code, text = run_capture(program, ["--cue", str(cue), "--poke", f"{args.stage}:{addr}:{value}"] +
                                     archive_args(table, [args.stage]), log, f"poke {what}")
            if code == 2:
                raise SetupError(f"poke {what}: the program reports a setup error")
            caught, why = negative_verdict(code, text, ref_stage, {1})
            print(f"planted bad pointer ({what}): {'caught' if caught else 'NOT CAUGHT'} ({why})")
            if not caught:
                failures.append(f"the planted bad pointer ({what}) was not caught")
        # the translation negative: every reached EBD node read through a wrong PS1 address must change the walk
        code, text = run_capture(program, ["--cue", str(cue), "--skew-reached", str(SKEW_NODE)] + archive_args(table, [args.stage]),
                                 log, "skew reached-node translation")
        if code == 2:
            raise SetupError("skew: the program reports a setup error")
        caught, why = negative_verdict(code, text, ref_stage, {0, 1})
        print(f"wrong reached-node translation (node {SKEW_NODE}): {'caught' if caught else 'NOT CAUGHT'} ({why})")
        if not caught:
            failures.append("a wrong reached-node translation was not caught")
        wrong = (EXPECTED_ALL ^ 1)
        caught = check_all_checksum(ref_all[2], ref_all[2], wrong) is not None
        print(f"wrong expected checksum 0x{wrong:08X}: {'caught' if caught else 'NOT CAUGHT'}")
        if not caught:
            failures.append("a wrong expected checksum was not caught")
    if failures:
        print(f"pc-data: FAIL ({'; '.join(failures[:6])}{'; ...' if len(failures) > 6 else ''}; log {label_of(log_path)})")
        return 1
    print(f"pc-data: PASS ({len(cues)} image(s), {args.stage}, {archives_all} archives / {walks_all} walks with --all "
          f"(all-fnv1a32 0x{EXPECTED_ALL:08X}) and all {len(table)} archives / {walks_full} walks with all seven walks equal to "
          f"datawalk.py line for line, chunks loaded verbatim, 2 planted bad pointers, a wrong reached-node translation and a wrong checksum caught)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
