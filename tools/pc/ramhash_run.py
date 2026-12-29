#!/usr/bin/env python3
"""The PC side of the boot-rung RAM comparison, run and compared (`make pc-ramhash`; docs/pc-port/boot-rung-ram-comparison.md, "Boot-rung RAM comparison" and
docs/pc-port/pc-game-start-up.md, "pc_game start-up"; M7 task 10).

    .venv/bin/python tools/pc/ramhash_run.py [--program build/pc/pc_game] [--cue disks/us/MML.cue] [--timeout 60]
                                             [--out build/pc/ramhash] [--checkpoints N] [--margin N] [--excluded FILE] [--cd-timing off|cpu]

Runs `pc_game --ramhash <out>/pc.json` (`tools/pc/game_run.py`'s way: its own process group, no core dump, the
disc image and the EXE's SHA-1 from config/disc.us.yaml passed; its output in <out>/pc_game.log). Below 60 s, --timeout limits time without pass progress,
with a total cap of five times that interval. At 60 s or more it limits total wall time per run. Then compares `<out>/redux.json`
(`tools/pc/redux_ramhash.py`'s file; needs `make redux`) with `<out>/pc.json` by `ramhash_compare.py --common`: checkpoint by
checkpoint, only the numbers both sides reached. The PC run ends at a closure stub (`pc_missing_func: ...`), at its stop rule (exit 0,
all the checkpoints Redux has) or, if it hangs, at the timeout; each of the first two is a normal end. A stale pc.json is removed
before the run.

Line mode: when `<out>/redux.lines.json` exists (`redux_ramhash.py` writes it unless `--no-lines`), `pc_game` also gets `--ramlines
<out>/pc.lines.json` and the comparer `--lines-redux/--lines-pc` (and `--report <out>/lines.txt`): each differing page is narrowed to its
differing 64-byte lines with the symbols they overlap. Without that file the run is the page comparison alone (a note says so); once
the file exists, line mode is required: the PC's line file missing after a run that wrote pc.json, or a line file whose checkpoints are not
exactly its page file's, is a setup error (exit 2).

Word masks: when redux.json records a mask (`redux_ramhash.py` writes the mask file `<out>/rammask.txt` and hashes with it), `pc_game`
gets `--rammask <out>/rammask.txt` after the file's own SHA-1 is checked against the one in redux.json (a mismatch is exit 2); the comparer
requires both files, and the line files, to carry the SHA-1 of the list in use (docs/pc-port/word-masks.md, "Word masks"). A mask with guarded
(loader-leftover) words also needs the ownership record `<out>/ramowned.txt` (Redux's Write breakpoints: the guarded words a load wrote since
checkpoint 0, which are compared, not masked): its SHA-1 and mask must be the ones redux.json records, and `pc_game` gets `--ramowned`.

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
import ramhash_mask  # noqa: E402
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
    ap.add_argument("--timeout", type=float, default=60.0,
                    help="wall limit in seconds (default 60). Below 60, limit seconds without pass progress and cap total time at five times that value")
    ap.add_argument("--out", default=DEFAULT_OUT, help="the directory of redux.json, pc.json and pc_game.log (under build/)")
    ap.add_argument("--checkpoints", type=int, default=0, help="pc_game's --checkpoints (0: the title rule; must match redux.json's)")
    ap.add_argument("--margin", type=int, default=1, help="pc_game's --margin (must match redux.json's)")
    ap.add_argument("--excluded", default=str(ramhash_compare.EXCLUDED_FILE))
    ap.add_argument("--cd-timing", choices=("off", "cpu"), default=None,
                    help="pc_game's --cd-timing (m7-cdlag3: cpu = the CPU-time model and no Seek bit; default: pc_game's, cpu since 2026-11-11)")
    a = ap.parse_args(argv)
    program, out = ROOT / a.program, ROOT / a.out
    if not program.is_file():
        print(f"pc-ramhash: error: {a.program} not found: run `make pc-ramhash` (or `make pc`)", file=sys.stderr)
        return 2
    try:
        for name in ("redux.json", "pc.json", "pc_game.log", "redux.lines.json", "pc.lines.json", "lines.txt", "rammask.txt", "ramowned.txt"):      # under build/ by its own spelling, no symbolic link, not a directory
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
        extra = [*game_run.disc_args(a.cue, []), *game_run.card_args([], "pc_ramhash"), "--ramhash", str(pc_json.relative_to(ROOT)),
                 "--margin", str(a.margin)]
        if a.checkpoints:
            extra += ["--checkpoints", str(a.checkpoints)]
    except game_run.SetupError as e:
        print(f"pc-ramhash: {e}", file=sys.stderr)
        return 2
    mask_file = out / "rammask.txt"
    try:
        loaded = ramhash_compare.load_hashes(redux_json)
        recorded, recorded_owned = loaded["mask"], loaded["owned"]
    except ramhash_compare.SetupError as e:
        print(f"pc-ramhash: error: {e}", file=sys.stderr)
        return 2
    if recorded is not None:
        # redux.json was hashed with a mask: the PC reads the file redux_ramhash.py wrote beside it, and it must be that very mask
        try:
            mask_sha1, mask_runs = ramhash_mask.read_mask_runs(mask_file.read_text())
        except (OSError, ramhash_mask.MaskError) as e:
            print(f"pc-ramhash: error: {mask_file.relative_to(ROOT)}: {e} (redux_ramhash.py writes it beside redux.json)", file=sys.stderr)
            return 2
        if mask_sha1 != recorded["sha1"]:
            print(f"pc-ramhash: error: {mask_file.relative_to(ROOT)} (sha1 {mask_sha1}) is not the mask redux.json was hashed with "
                  f"({recorded['sha1']}): rerun redux_ramhash.py", file=sys.stderr)
            return 2
        extra += ["--rammask", str(mask_file.relative_to(ROOT))]
        owned_file = out / "ramowned.txt"
        if ramhash_mask.runs_have_guard(mask_runs):
            # the guarded (loader-leftover) words are masked only where no load has written them: Redux's record of that is the
            # ownership file beside redux.json, and it must be the very record redux.json carries
            try:
                owned_sha1, owned_mask, per_cp = ramhash_mask.read_owned_text(owned_file.read_text())
            except (OSError, ramhash_mask.MaskError) as e:
                print(f"pc-ramhash: error: {owned_file.relative_to(ROOT)}: {e} (redux_ramhash.py writes it beside redux.json)", file=sys.stderr)
                return 2
            if recorded_owned is None or owned_sha1 != recorded_owned["sha1"] or owned_mask != mask_sha1:
                print(f"pc-ramhash: error: {owned_file.relative_to(ROOT)} (sha1 {owned_sha1}, mask {owned_mask}) is not the ownership record "
                      f"redux.json was hashed with ({(recorded_owned or {}).get('sha1')}, mask {mask_sha1}): rerun redux_ramhash.py", file=sys.stderr)
                return 2
            extra += ["--ramowned", str(owned_file.relative_to(ROOT))]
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
        if a.cd_timing:
            extra += ["--cd-timing", a.cd_timing]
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
