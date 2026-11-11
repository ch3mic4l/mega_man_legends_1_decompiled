#!/usr/bin/env python3
"""D9 S21 (snd-bgm1; docs/sound-d9-plan.md, S21): the long stage-music recording R5 against the native libsnd, the `make pc-libsnd` step
after tools/pc/libsnd_check.py's two default recordings.

    .venv/bin/python tools/pc/libsnd_bgm.py [--json build/pc/libsnd-bgm/libsnd.json] [--no-live]

R5 is local: `tools/pc/redux_libsnd.py --press-file config/pc_r5_bgm.press --until-pass 21000 --live-any-window --timeout 3000
--out build/pc/libsnd-bgm` (about 10 min, headless; docs/sound-d9-alloc.md, "R5 and S21"). With no recording this is
`pc-libsnd-bgm: SKIP (...)`, exit 0, before anything is built or run. With it:

1. the replay (tools/pc/libsnd_check.py --json R5 --acknowledged config/pc_libsnd_bgm_acknowledged.yaml --bank-diagnostic): the game's
   calls fed to the stubs, every return compared (the listed differences acknowledged with their exact counts), and the bank replay of
   the recorded ticks through the native sequencer, its figures informational (key ons on the recorded tick and voice, each loop rewind
   against the recorded key ons around it);
2. the live game (unless --no-live, or SKIP for that part when build/pc/pc_game is not built: `make pc`): `pc_game` plays the same press
   script headless (`tools/pc/game_run.py --press-file ... -- --trace-sound --audio-wav build/pc/libsnd-bgm/live.wav`, a sink for the
   sound clock) into build/pc/libsnd-bgm/live.log, and `tools/pc/libsnd_live.py --bgm` judges it against R5: every loop rewind on
   Redux's tick, the score's key ons on Redux's voice at least 65 %, the stage change's score and bank calls and the pause screen's calls
   equal (its last line `libsnd-live: bgm PASS|FAIL`).

Last line `pc-libsnd-bgm: PASS (...)`, `FAIL (...)` or `SKIP (...)`; exit 0 a pass or a SKIP, 1 a failure, 2 a setup error. PASS only
after a live comparison that passed (and the replay): with the recording but no live run (--no-live, or no build/pc/pc_game) the last
line is `pc-libsnd-bgm: SKIP (the live comparison did not run; ...)`, the replay's verdict inside it (a replay failure is still a FAIL).
Figures only: the recording, the live log and the WAV stay under build/.
"""
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
PY = sys.executable
R5 = "build/pc/libsnd-bgm/libsnd.json"
PRESSES = "config/pc_r5_bgm.press"
ACK = "config/pc_libsnd_bgm_acknowledged.yaml"
UNTIL_PASS = 21000                 # the recording's --until-pass: about 63 s into the reopened score


def last_line(text):
    lines = [ln for ln in text.splitlines() if ln.strip()]
    return lines[-1] if lines else ""


def run(cmd, timeout):
    print("$ " + " ".join(str(c) for c in cmd), flush=True)
    r = subprocess.run([str(c) for c in cmd], cwd=ROOT, capture_output=True, text=True, timeout=timeout)
    return r.returncode, r.stdout + r.stderr


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--json", default=R5, help=f"the R5 recording (default {R5})")
    ap.add_argument("--no-live", action="store_true", help="the replay only (no pc_game run)")
    a = ap.parse_args(argv)
    j = (ROOT / a.json).resolve()
    if not j.is_relative_to(ROOT / "build"):
        print(f"pc-libsnd-bgm: setup error: {a.json} is not under build/")
        return 2
    if not j.exists():
        print(f"pc-libsnd-bgm: SKIP (no R5 recording {a.json}: it is local, from tools/pc/redux_libsnd.py --press-file {PRESSES} "
              f"--until-pass {UNTIL_PASS} --live-any-window --out {Path(a.json).parent}, needs make redux)")
        return 0
    if not j.with_name("frame.log").is_file():
        print(f"pc-libsnd-bgm: setup error: {j.with_name('frame.log').relative_to(ROOT)} is missing (redux_libsnd.py keeps the frame "
              "probe's log beside the JSON since S21; record R5 again)")
        return 2
    out = j.parent
    results = []
    try:
        rc, text = run([PY, "tools/pc/libsnd_check.py", "--json", j.relative_to(ROOT), "--acknowledged", ACK, "--bank-diagnostic",
                        "--out", (out / "check").relative_to(ROOT)], timeout=1800)
        print("\n".join(ln for ln in text.splitlines() if ln.startswith(("bank replay", "pc-libsnd", "DIFF", "ACK"))))
        if rc == 2:
            print(f"pc-libsnd-bgm: setup error: the replay: {last_line(text)}")
            return 2
        results.append(("replay", rc == 0, last_line(text)))
        program = ROOT / "build/pc/pc_game"
        if a.no_live:
            results.append(("live", None, "not run (--no-live)"))
        elif not program.is_file():
            results.append(("live", None, "SKIP (build/pc/pc_game is not built: make pc)"))
        else:
            log, wav = out / "live.log", out / "live.wav"
            rc, text = run([PY, "tools/pc/game_run.py", "--frames", str(UNTIL_PASS), "--timeout", "1800", "--press-file", PRESSES,
                            "--trace-state", "--log", log.relative_to(ROOT), "--", "--trace-sound", "--audio-wav", wav.relative_to(ROOT)],
                           timeout=2000)
            if rc != 0 or "presses: all" not in text:
                print(text[-2000:])
                results.append(("live", False, f"pc_game did not play the route: {last_line(text)}"))
            else:
                rc, text = run([PY, "tools/pc/libsnd_live.py", "--bgm", log.relative_to(ROOT), j.relative_to(ROOT)], timeout=600)
                print(text, end="")
                if rc == 2:
                    print(f"pc-libsnd-bgm: setup error: the live comparison: {last_line(text)}")
                    return 2
                results.append(("live", rc == 0, last_line(text)))
    except subprocess.TimeoutExpired as e:
        print(f"pc-libsnd-bgm: FAIL ({e.cmd[1] if len(e.cmd) > 1 else e.cmd} timed out)")
        return 1
    summary = "; ".join(f"{what}: {line}" for what, _, line in results)
    if any(ok is False for _, ok, _ in results):
        print(f"pc-libsnd-bgm: FAIL ({summary})")
        return 1
    if any(ok is None for _, ok, _ in results):
        # the S21 acceptance is the live comparison: without it nothing was judged against R5's sound, so this is no PASS
        print(f"pc-libsnd-bgm: SKIP (the live comparison did not run; {summary})")
        return 0
    print(f"pc-libsnd-bgm: PASS ({summary})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
