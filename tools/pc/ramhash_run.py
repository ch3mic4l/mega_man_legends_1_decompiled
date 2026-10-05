#!/usr/bin/env python3
"""The PC side of the boot-rung RAM comparison, run and compared (`make pc-ramhash`; docs/pc-port.md, "Boot-rung RAM comparison" and
"pc_game start-up"; M7 task 10).

    .venv/bin/python tools/pc/ramhash_run.py [--program build/pc/pc_game] [--cue disks/us/MML.cue] [--timeout 60]
                                             [--out build/pc/ramhash] [--checkpoints N] [--margin N] [--excluded FILE]

Runs `pc_game --ramhash <out>/pc.json` (`tools/pc/game_run.py`'s way: its own process group, no core dump, a wall-clock timeout, the
disc image and the EXE's SHA-1 from config/disc.us.yaml passed; its output in <out>/pc_game.log), then compares `<out>/redux.json`
(`tools/pc/redux_ramhash.py`'s file; needs `make redux`) with `<out>/pc.json` by `ramhash_compare.py --common`: checkpoint by
checkpoint, only the numbers both sides reached. The PC run ends at a closure stub (`pc_missing_func: ...`), at its stop rule (exit 0,
all the checkpoints Redux has) or, if it hangs, at the timeout; each of the first two is a normal end. A stale pc.json is removed
before the run.

Line mode: when `<out>/redux.lines.json` exists (`redux_ramhash.py` writes it unless `--no-lines`), `pc_game` also gets `--ramlines
<out>/pc.lines.json` and the comparer `--lines-redux/--lines-pc` (and `--report <out>/lines.txt`): each differing page is narrowed to its
differing 64-byte lines with the symbols they overlap. Without that file the run is the page comparison alone (a note says so); once
the file exists, line mode is required: the PC's line file missing after a run that wrote pc.json, or a line file whose checkpoints are not
exactly its page file's, is a setup error (exit 2).

Output: the comparer's lines, then `pc-ramhash: PC reached K of N checkpoints (<how the run ended>)`, and a last line
`pc-ramhash: PASS (...)` or `pc-ramhash: FAIL (...)`.
Exit status:
  0  the run ended normally (a stop line or exit 0) and every checkpoint both sides reached matches (the PC may have reached fewer:
     the summary line says how many; a run that reached none is a FAIL)
  1  a checkpoint both sides reached differs; or the PC run failed (another abort, a signal, a hang past the timeout); or it reached no
     checkpoint (the comparer still prints what it can)
  2  setup error: no program, no disc image, no redux.json, a malformed file, an output outside build/, the program's own setup error
"""
import argparse
import contextlib
import io
import re
import signal
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import game_run  # noqa: E402
import ramhash_compare  # noqa: E402
import redux_otmap  # noqa: E402
import smoke  # noqa: E402

DEFAULT_OUT = "build/pc/ramhash"


def pc_checkpoints(path):
    """How many checkpoints the PC file holds, or None if it is missing; a malformed file is left to the comparer (its setup error)."""
    try:
        text = Path(path).read_text()
    except OSError:
        return None
    return len(re.findall(r'"n": \d+, "kind"', text))


def main(argv=None):
    ap = argparse.ArgumentParser(description="Run pc_game --ramhash and compare it with the Redux hashes.")
    ap.add_argument("--program", default="build/pc/pc_game")
    ap.add_argument("--cue", default=game_run.DEFAULT_CUE)
    ap.add_argument("--timeout", type=float, default=60.0, help="wall-clock seconds for the PC run (default 60)")
    ap.add_argument("--out", default=DEFAULT_OUT, help="the directory of redux.json, pc.json and pc_game.log (under build/)")
    ap.add_argument("--checkpoints", type=int, default=0, help="pc_game's --checkpoints (0: the title rule; must match redux.json's)")
    ap.add_argument("--margin", type=int, default=1, help="pc_game's --margin (must match redux.json's)")
    ap.add_argument("--excluded", default=str(ramhash_compare.EXCLUDED_FILE))
    a = ap.parse_args(argv)
    program, out = ROOT / a.program, ROOT / a.out
    if not program.is_file():
        print(f"pc-ramhash: error: {a.program} not found: run `make pc-ramhash` (or `make pc`)", file=sys.stderr)
        return 2
    try:
        for name in ("redux.json", "pc.json", "pc_game.log", "redux.lines.json", "pc.lines.json", "lines.txt"):      # under build/ by its own spelling, no symbolic link, not a directory
            ramhash_compare.rr.checked_destination(out / name, name)      # also: an existing file is plain with one hard link
    except redux_otmap.SetupError as e:
        print(f"pc-ramhash: error: {e}", file=sys.stderr)
        return 2
    out = out.resolve()
    redux_json, pc_json, log = out / "redux.json", out / "pc.json", out / "pc_game.log"
    redux_lines, pc_lines, report = out / "redux.lines.json", out / "pc.lines.json", out / "lines.txt"
    if not redux_json.is_file():
        print(f"pc-ramhash: error: {redux_json.relative_to(ROOT)} not found: run `.venv/bin/python tools/pc/redux_ramhash.py` first "
              f"(needs `make`, `make disc`, `make redux`)", file=sys.stderr)
        return 2
    out.mkdir(parents=True, exist_ok=True)
    try:
        extra = [*game_run.disc_args(a.cue, []), "--ramhash", str(pc_json.relative_to(ROOT)), "--margin", str(a.margin)]
        if a.checkpoints:
            extra += ["--checkpoints", str(a.checkpoints)]
    except game_run.SetupError as e:
        print(f"pc-ramhash: {e}", file=sys.stderr)
        return 2
    use_lines = redux_lines.is_file()
    if use_lines:
        extra += ["--ramlines", str(pc_lines.relative_to(ROOT))]
    else:
        print(f"pc-ramhash: note: no {redux_lines.relative_to(ROOT)} (redux_ramhash.py without --no-lines writes it): pages only, no line narrowing")
    for f in (pc_json, pc_lines):
        f.unlink(missing_ok=True)
        f.with_name(f.name + ".tmp").unlink(missing_ok=True)
    report.unlink(missing_ok=True)
    try:
        ok, msg = game_run.run(program, a.timeout, log, extra)
    except smoke.Terminated as e:
        print(f"pc-ramhash: interrupted by {signal.Signals(e.signum).name}: the program's process group was stopped", file=sys.stderr)
        return 128 + e.signum
    print(msg)
    if msg.startswith("pc-game: setup error:"):
        return 2
    got = pc_checkpoints(pc_json)
    ended = msg.removeprefix("pc-game: ")
    if ended.startswith("FAIL (") and ended.endswith(")"):
        ended = ended[len("FAIL ("):-1]                       # "FAIL (no exit within 5 s: hang)" -> the reason alone
    if got is None:
        print(f"pc-ramhash: FAIL (the PC run wrote no result file: it ended before checkpoint 0: {ended}; see {log.relative_to(ROOT)})")
        return 1
    if use_lines and not pc_lines.is_file():
        # line mode was selected (redux.lines.json exists and --ramlines was passed): a PC run that wrote pc.json but no line file
        # must not quietly fall back to pages only
        print(f"pc-ramhash: error: line mode is on ({redux_lines.relative_to(ROOT)} exists) but the PC run wrote no "
              f"{pc_lines.relative_to(ROOT)}; see {log.relative_to(ROOT)}", file=sys.stderr)
        return 2
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        cargs = [str(redux_json), str(pc_json), "--excluded", a.excluded, "--common"]
        if use_lines:
            cargs += ["--lines-redux", str(redux_lines), "--lines-pc", str(pc_lines), "--report", str(report)]
        code = ramhash_compare.main(cargs)
    print(buf.getvalue(), end="")
    if code == 2:
        return 2
    summary = buf.getvalue().strip().splitlines()[-1] if buf.getvalue().strip() else ""
    m = re.search(r"first file has (\d+), second (\d+)\)", summary)
    total = int(m.group(1)) if m else None
    print(f"pc-ramhash: PC reached {got} of {total if total is not None else '?'} checkpoints ({ended})")
    if not ok:
        print(f"pc-ramhash: FAIL (the PC run failed: {ended})")
        return 1
    if code != 0:
        print("pc-ramhash: FAIL (a checkpoint both sides reached differs)")
        return 1
    print(f"pc-ramhash: PASS ({got} of {total} checkpoints compared, all match; Redux's hashes: "
          f"{ramhash_compare.recorded_bios(ramhash_compare.load_hashes(redux_json))})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
